#include "AstraCalculoParalelo.h"
#include "AstraPantalla.h"
#include "AstraVolumen.h"

namespace AstraCalculoVista
{
    using FObjeto=AstraDatos::FObjeto;
    using FValores=TArray<TSharedPtr<FJsonValue>>;
    static bool Numero(const FObjeto& Objeto,const TCHAR* Campo,int32& Valor)
    {
        double N=0.;
        if(!Objeto.IsValid()||!Objeto->TryGetNumberField(Campo,N)||!FMath::IsFinite(N)||N<0.||N>9999.)return false;
        Valor=static_cast<int32>(N);
        return N==double(Valor);
    }
    static FObjeto ObjetoEn(const FValores& Lista,int32 Indice)
    {
        const auto& Dato=Lista[Indice];
        if(!Dato.IsValid()||Dato->Type!=EJson::Object)return FObjeto();
        return Dato->AsObject();
    }
    static int32 BuscarExacto(const TArray<FString>& Claves,const FString& Clave)
    {
        // El alvéolo p.PAO2 y la arteria p.PaO2 son dos variables diferentes.
        for(int32 I=0;I<Claves.Num();++I)
            if(Claves[I].Equals(Clave,ESearchCase::CaseSensitive))return I;
        return INDEX_NONE;
    }
    static FString CodigoNumero(const TCHAR* Prefijo,int32 Valor)
    {
        return FString(Prefijo)+FString::FromInt(Valor);
    }
    static bool Dentro(const FAstraPintor& P,double X,double Y,double Ancho,double Alto)
    {
        return P.Cursor.X>=X&&P.Cursor.Y>=Y&&P.Cursor.X<X+Ancho&&P.Cursor.Y<Y+Alto;
    }
}

bool FAstraCalculoParalelo::Cargar()
{
    using namespace AstraCalculoVista;
    using AstraDatos::Cadena;
    const FObjeto Raiz=AstraDatos::Leer(TEXT("origenes/calculo_paralelo.json"));
    int32 Version=0,PasoMs=0;
    if(!Numero(Raiz,TEXT("version"),Version)||Version!=1||!Numero(Raiz,TEXT("pasoMs"),PasoMs)||PasoMs!=10)return false;
    const FValores* ListaGrupos=nullptr;
    const FValores* ListaNodos=nullptr;
    const FValores* ListaAristas=nullptr;
    if(!Raiz->TryGetArrayField(TEXT("grupos"),ListaGrupos)||!ListaGrupos||ListaGrupos->Num()!=15||
       !Raiz->TryGetArrayField(TEXT("variables"),ListaNodos)||!ListaNodos||ListaNodos->Num()!=106||
       !Raiz->TryGetArrayField(TEXT("enlaces"),ListaAristas)||!ListaAristas||ListaAristas->Num()!=177)return false;

    TArray<FBloque> NuevosGrupos;
    TArray<FVariable> NuevosNodos;
    TArray<FConexion> NuevasAristas;
    TArray<FString> Claves;
    NuevosGrupos.SetNum(ListaGrupos->Num());
    NuevosNodos.SetNum(ListaNodos->Num());
    NuevasAristas.SetNum(ListaAristas->Num());
    Claves.Reserve(NuevosNodos.Num());
    for(int32 I=0;I<NuevosGrupos.Num();++I)
    {
        FString Titulo=Cadena(ObjetoEn(*ListaGrupos,I),TEXT("titulo"));
        if(Titulo.IsEmpty())return false;
        NuevosGrupos[I].Titulo=MoveTemp(Titulo);
    }
    for(int32 I=0;I<NuevosNodos.Num();++I)
    {
        const FObjeto J=ObjetoEn(*ListaNodos,I);
        auto& V=NuevosNodos[I];
        if(!Numero(J,TEXT("grupo"),V.Grupo)||!NuevosGrupos.IsValidIndex(V.Grupo)||!Numero(J,TEXT("orden"),V.Nivel))return false;
        V.Clave=Cadena(J,TEXT("pin"));
        V.Nombre=Cadena(J,TEXT("nombre"));
        V.Breve=Cadena(J,TEXT("breve"));
        V.Lectura=Cadena(J,TEXT("lectura"));
        V.Unidad=Cadena(J,TEXT("unidad"));
        V.Medida=Cadena(J,TEXT("medida"));
        V.Tipo=Cadena(J,TEXT("tipo"));
        V.Regla=Cadena(J,TEXT("regla"));
        V.Memoria=Cadena(J,TEXT("memoria"));
        V.Lineas=Cadena(J,TEXT("lineas"));
        V.Destino=Cadena(J,TEXT("ruta"));
        V.Clase=Cadena(J,TEXT("clase"));
        V.Apoyo=Cadena(J,TEXT("apoyo"));
        if(V.Clave.IsEmpty()||V.Nombre.IsEmpty()||V.Breve.IsEmpty()||V.Lectura.IsEmpty()||V.Tipo.IsEmpty()||
           V.Unidad.IsEmpty()||V.Medida.IsEmpty()||V.Regla.IsEmpty()||V.Lineas.IsEmpty()||V.Apoyo.IsEmpty()||
           V.Clase.IsEmpty()||!V.Destino.Contains(TEXT("@"))||V.Destino.Contains(TEXT(" "))||
           BuscarExacto(Claves,V.Clave)!=INDEX_NONE)return false;
        NuevosGrupos[V.Grupo].Miembros.Add(I);
        Claves.Add(V.Clave);
    }
    for(const auto& G:NuevosGrupos)if(G.Miembros.IsEmpty()||G.Miembros.Num()>17)return false;
    int32 Previas=0,Propias=0;
    for(int32 I=0;I<NuevasAristas.Num();++I)
    {
        const FObjeto J=ObjetoEn(*ListaAristas,I);
        auto& E=NuevasAristas[I];
        int32 Demora=0;
        if(!Numero(J,TEXT("ms"),Demora)||(Demora!=0&&Demora!=PasoMs))return false;
        E.Id=Cadena(J,TEXT("id"));
        E.Lectura=Cadena(J,TEXT("lectura"));
        if(E.Lectura.IsEmpty())return false;
        E.Previa=Demora==PasoMs;
        E.Desde=BuscarExacto(Claves,Cadena(J,TEXT("desde")));
        E.Hasta=BuscarExacto(Claves,Cadena(J,TEXT("hasta")));
        if(E.Id!=FString::Printf(TEXT("C%03d"),I+1)||!NuevosNodos.IsValidIndex(E.Desde)||!NuevosNodos.IsValidIndex(E.Hasta))return false;
        auto& Fuente=NuevosNodos[E.Desde];
        auto& Meta=NuevosNodos[E.Hasta];
        if(!E.Previa&&Fuente.Nivel>=Meta.Nivel)return false;
        // Conservar dos lecturas del mismo origen cuando corresponden a tiempos distintos.
        for(int32 K:Fuente.Salen)
            if(NuevasAristas[K].Hasta==E.Hasta&&NuevasAristas[K].Previa==E.Previa)return false;
        Fuente.Salen.Add(I);
        Meta.Entran.Add(I);
        if(E.Previa)++Previas;
        if(E.Desde==E.Hasta)++Propias;
    }
    if(Previas!=19||Propias!=11)return false;
    for(int32 I=0;I<NuevosNodos.Num();++I)
    {
        const auto& V=NuevosNodos[I];
        if(V.Entran.Num()>6||V.Salen.Num()>8||(V.Entran.IsEmpty()&&V.Salen.IsEmpty()))return false;
        const int32 Apoyo=BuscarExacto(Claves,V.Apoyo);
        if(!NuevosNodos.IsValidIndex(Apoyo)||V.Destino!=NuevosNodos[Apoyo].Destino)return false;
        if(Apoyo!=I)
        {
            bool Encontrado=false;
            for(int32 K:V.Salen)if(NuevasAristas[K].Hasta==Apoyo)Encontrado=true;
            if(!Encontrado)return false;
        }
    }
    Grupos=MoveTemp(NuevosGrupos);
    Nodos=MoveTemp(NuevosNodos);
    Aristas=MoveTemp(NuevasAristas);
    return true;
}

int32 FAstraCalculoParalelo::Buscar(const FString& Clave)const
{
    for(int32 I=0;I<Nodos.Num();++I)
        if(Nodos[I].Clave.Equals(Clave,ESearchCase::CaseSensitive))return I;
    return INDEX_NONE;
}

FString FAstraCalculoParalelo::Pin()const
{
    return Nodos.IsValidIndex(Actual.Nodo)?Nodos[Actual.Nodo].Clave:FString();
}

FString FAstraCalculoParalelo::Ruta()const
{
    return Nodos.IsValidIndex(Actual.Nodo)?Nodos[Actual.Nodo].Destino:FString();
}

bool FAstraCalculoParalelo::Abrir(const FString& PinInicial)
{
    if(Nodos.IsEmpty()&&!Cargar())return false;
    const FString Entrada=PinInicial.TrimStartAndEnd();
    const int32 Elegido=Buscar(Entrada.IsEmpty()?FString(TEXT("s.arterial")):Entrada);
    if(!Nodos.IsValidIndex(Elegido))return false;
    Pasado.Reset();
    Futuro.Reset();
    Actual=FVisita();
    Origen=Elegido;
    Visitar(Elegido);
    VerGrupos=true;
    return true;
}

void FAstraCalculoParalelo::Visitar(int32 Nodo,int32 Nexo,bool ComoEntrada)
{
    if(!Nodos.IsValidIndex(Nodo))return;
    const auto& V=Nodos[Nodo];
    if(!Aristas.IsValidIndex(Nexo))
    {
        // Priorizar la primera lectura de otro origen. Las entradas externas muestran una salida.
        ComoEntrada=!V.Entran.IsEmpty();
        const auto& Lista=ComoEntrada?V.Entran:V.Salen;
        Nexo=Lista[0];
        for(int32 K:Lista)
            if(Aristas[K].Desde!=Aristas[K].Hasta){Nexo=K;break;}
    }
    const auto& E=Aristas[Nexo];
    if((ComoEntrada?E.Hasta:E.Desde)!=Nodo)return;
    GrupoVisible=V.Grupo;
    VerGrupos=false;
    if(Actual.Nodo==Nodo&&Actual.Nexo==Nexo&&Actual.ComoEntrada==ComoEntrada)return;
    if(Nodos.IsValidIndex(Actual.Nodo))
    {
        if(Pasado.Num()>=128)Pasado.RemoveAt(0);
        Pasado.Add(Actual);
    }
    Futuro.Reset();
    Actual={Nodo,Nexo,ComoEntrada};
    EsperarMovimiento=true;
}

void FAstraCalculoParalelo::Recorrer(bool Adelante)
{
    auto& De=Adelante?Futuro:Pasado;
    auto& A=Adelante?Pasado:Futuro;
    if(De.IsEmpty())return;
    A.Add(Actual);
    Actual=De.Pop(EAllowShrinking::No);
    EsperarMovimiento=true;
    GrupoVisible=Nodos[Actual.Nodo].Grupo;
    VerGrupos=false;
}

void FAstraCalculoParalelo::Desplazar(int32 Sentido)
{
    if(!Nodos.IsValidIndex(Actual.Nodo)||!Grupos.IsValidIndex(GrupoVisible))return;
    const auto& Lista=Grupos[GrupoVisible].Miembros;
    int32 I=Lista.Find(Actual.Nodo);
    if(I==INDEX_NONE)I=Sentido>0?0:Lista.Num()-1;
    else I=(I+Sentido+Lista.Num())%Lista.Num();
    Visitar(Lista[I]);
}

void FAstraCalculoParalelo::Rueda(double Delta)
{
    if(Delta>0.)Desplazar(-1);
    if(Delta<0.)Desplazar(1);
}

bool FAstraCalculoParalelo::Orden(const FString& Codigo,double /*Frac*/)
{
    using namespace AstraCalculoVista;
    if(!Nodos.IsValidIndex(Actual.Nodo)||!Codigo.StartsWith(TEXT("ver.cal.")))return false;
    if(Codigo==TEXT("ver.cal.atras")){Recorrer(false);return true;}
    if(Codigo==TEXT("ver.cal.adelante")){Recorrer(true);return true;}
    if(Codigo==TEXT("ver.cal.inicio")){Visitar(Origen);return true;}
    if(Codigo==TEXT("ver.cal.anterior")){Desplazar(-1);return true;}
    if(Codigo==TEXT("ver.cal.siguiente")){Desplazar(1);return true;}
    if(Codigo==TEXT("ver.cal.grupos")){VerGrupos=true;GrupoVisible=Nodos[Actual.Nodo].Grupo;return true;}
    if(Codigo==TEXT("ver.cal.variables")){VerGrupos=false;GrupoVisible=Nodos[Actual.Nodo].Grupo;return true;}
    if(Codigo.StartsWith(TEXT("ver.cal.grupo.")))
    {
        for(int32 I=0;I<Grupos.Num();++I)
            if(Codigo==CodigoNumero(TEXT("ver.cal.grupo."),I))
            {
                GrupoVisible=I;
                VerGrupos=false;
                return true;
            }
        return false;
    }
    if(Codigo.StartsWith(TEXT("ver.cal.pin.")))
    {
        const int32 I=Buscar(Codigo.Mid(12));
        if(!Nodos.IsValidIndex(I))return false;
        Visitar(I);
        return true;
    }
    const bool Entrada=Codigo.StartsWith(TEXT("ver.cal.e."));
    const bool Salida=Codigo.StartsWith(TEXT("ver.cal.s."));
    const bool Directa=Codigo.StartsWith(TEXT("ver.cal.enlace."));
    if(!Entrada&&!Salida&&!Directa)return false;
    const FString Id=Codigo.Mid(Directa?15:10);
    for(int32 I=0;I<Aristas.Num();++I)
    {
        const auto& E=Aristas[I];
        if(E.Id!=Id)continue;
        if(Directa){Visitar(E.Hasta,I,true);return true;}
        if((Entrada?E.Hasta:E.Desde)!=Actual.Nodo)return false;
        if(E.Desde==E.Hasta)Visitar(Actual.Nodo,I,Entrada);
        else
        {
            // Al volver, conservar la lectura que se eligió antes de saltar.
            Actual.Nexo=I;
            Actual.ComoEntrada=Entrada;
            Visitar(Entrada?E.Desde:E.Hasta,I,!Entrada);
        }
        return true;
    }
    return false;
}


namespace AstraCalculoVista
{
    static constexpr uint32 Base=0x07131E,Lateral=0x0C1D2A,Suave=0x102532,Plano=0x0E202E;
    static constexpr uint32 Regla=0x294553,Verde=0x7EE2CA,Antes=0xF3BE79,Claro=0xF1F7F9;
    static constexpr uint32 Gris=0xB2C8D5,Secundario=0x91ACBF,Borde=0x315266;
    static constexpr uint32 Activo=0x134039,ActivoPrevio=0x3C3023;
    static constexpr double AltoCentro=454.;
    static double AltoFila(int32 N)
    {
        return N<=4?74.:(N<=6?66.:54.);
    }
    static double PrimeraFila(double Y,int32 N)
    {
        return Y+32.+(432.-AltoFila(N)*N)*.5;
    }
    static int32 FilaEn(const FAstraPintor& P,double X,double Y,double Ancho,int32 N)
    {
        const double Alto=AltoFila(N);
        const double Inicio=PrimeraFila(Y,N);
        for(int32 J=0;J<N;++J)if(Dentro(P,X,Inicio+J*Alto,Ancho,Alto-5.))return J;
        return INDEX_NONE;
    }
    static void Flecha(FAstraPintor& P,double X,double Y,double FinX,double FinY,bool Previa,bool Elegida)
    {
        // La dirección siempre apunta a la derecha. Una línea interrumpida lee el estado guardado.
        const uint32 Tinta=Previa?Antes:Verde;
        const float Fuerza=Elegida?1.f:.57f;
        const double Grueso=Elegida?2.7:1.45;
        const double D=FinX-X;
        const double Medio=X+D*.5;
        auto Tramo=[&](double A,double B,double C,double Dst)
        {
            P.Linea2(A,B,C,Dst,Tinta,Grueso,Fuerza);
        };
        Tramo(X,Y,X+6.,Y);
        const double Pendiente=FinY-Y;
        if(Previa)
        {
            const double Longitud=FMath::Sqrt((D-16.)*(D-16.)+Pendiente*Pendiente);
            const int32 N=FMath::Max(2,FMath::CeilToInt32(Longitud/11.));
            for(int32 I=0;I<N;++I)
            {
                const double T=double(I)/N,U=(I+.6)/N;
                Tramo(X+6.+(D-16.)*T,Y+Pendiente*T,X+6.+(D-16.)*U,Y+Pendiente*U);
            }
        }
        else
        {
            Tramo(X+6.,Y,Medio-2.,Y+Pendiente*.5);
            Tramo(Medio-2.,Y+Pendiente*.5,FinX-10.,FinY);
        }
        Tramo(FinX-10.,FinY,FinX-1.,FinY);
        Tramo(FinX-6.,FinY-4.,FinX-1.,FinY);
        Tramo(FinX-6.,FinY+4.,FinX-1.,FinY);
    }
    static void BotonHistoria(FAstraPintor& P,double X,double Y,double Ancho,const FString& Etiqueta,const TCHAR* Codigo,bool Disponible)
    {
        if(Disponible)P.Boton(X,Y,Ancho,38.,Etiqueta,Codigo,false,12.);
        else
        {
            P.Caja(X,Y,Ancho,38.,Plano);
            P.Txt(X+6.,Y+9.,Etiqueta,12.,0x6E8797,false,Ancho-12.,1);
        }
    }
}

void FAstraCalculoParalelo::Indice(FAstraPintor& P,double X,double Y,double Ancho)
{
    using namespace AstraCalculoVista;
    const auto& V=Nodos[Actual.Nodo];
    const auto& Bloque=Grupos[GrupoVisible];
    const double W=Ancho-40.;
    X+=20.;
    P.Txt(X+3.,Y+21.,TEXT("ANATOMY    /    ASTRA"),11.5,Verde,true,W-6.);
    P.Txt(X+3.,Y+44.,TEXT("Sistemas en paralelo"),18.5,Claro,true,W-6.);
    P.Caja(X,Y+87.,W,1.,Regla);
    const double Medio=(W-6.)*.5;
    P.Boton(X,Y+106.,Medio,38.,TEXT("Grupos"),TEXT("ver.cal.grupos"),VerGrupos,12.5);
    P.Boton(X+Medio+6.,Y+106.,Medio,38.,TEXT("Variables"),TEXT("ver.cal.variables"),!VerGrupos,12.5);
    if(VerGrupos)P.Txt(X+4.,Y+163.,TEXT("ELEGÍ UN GRUPO"),11.,Gris,true,W-10.);
    else P.Txt(X+4.,Y+161.,Bloque.Titulo,13.,Verde,true,W-10.);
    const int32 N=VerGrupos?Grupos.Num():Bloque.Miembros.Num();
    const double Alto=FMath::Min(49.,602./N);
    for(int32 I=0;I<N;++I)
    {
        const int32 J=VerGrupos?I:Bloque.Miembros[I];
        const bool Elegido=VerGrupos?J==V.Grupo:J==Actual.Nodo;
        const double T=Y+195.+I*Alto,H=Alto-3.;
        const bool Sobre=Dentro(P,X,T,W,H);
        if(Sobre||Elegido)P.Caja(X,T,W,H,Elegido?Activo:0x173442);
        if(Elegido)P.Caja(X,T,3.,H,Verde);
        const double Tama=VerGrupos?12.5:12.;
        const auto& Rotulo=VerGrupos?Grupos[J].Titulo:Nodos[J].Breve;
        P.Txt(X+13.,T+(H-1.65*Tama)*.5,Rotulo,Tama,Elegido?Verde:Claro,Elegido,W-(VerGrupos?60.:24.));
        if(VerGrupos)
            P.Txt(X+W-48.,T+(H-18.)*.5,FString::FromInt(Grupos[J].Miembros.Num()),11.,Elegido?Verde:Secundario,true,34.,2);
        const FString OrdenFila=VerGrupos?CodigoNumero(TEXT("ver.cal.grupo."),J):FString(TEXT("ver.cal.pin."))+Nodos[J].Clave;
        P.Hit(X,T,W,H,OrdenFila);
    }
    P.Caja(X,Y+806.,W,1.,Regla);
    if(VerGrupos)
    {
        P.Parrafo(X+4.,Y+820.,W-8.,TEXT("Abrí un grupo y elegí la variable que querés seguir."),12.,Gris,3);
    }
    else
    {
        P.Boton(X,Y+817.,Medio,34.,TEXT("‹  Anterior"),TEXT("ver.cal.anterior"),false,11.5);
        P.Boton(X+Medio+6.,Y+817.,Medio,34.,TEXT("Siguiente  ›"),TEXT("ver.cal.siguiente"),false,11.5);
        P.Txt(X+3.,Y+862.,TEXT("Rueda del ratón  ·  cambiar variable"),10.7,Secundario,false,W-6.,1);
    }
}

void FAstraCalculoParalelo::Ficha(FAstraPintor& P,double X,double Y,double Ancho)
{
    using namespace AstraCalculoVista;
    const auto& V=Nodos[Actual.Nodo];
    const double W=Ancho-40.;
    P.Caja(X,Y,Ancho,AltoCentro,Suave);
    P.Caja(X,Y,Ancho,3.,Verde);
    X+=20.;
    P.Txt(X,Y+17.,TEXT("QUÉ REPRESENTA"),11.,Verde,true,W);
    P.Parrafo(X,Y+42.,W,V.Lectura,13.,Claro,4);
    P.Caja(X,Y+139.,W,1.,Regla);
    P.Txt(X,Y+151.,V.Unidad,13.5,P.Azul,true,W);
    P.Parrafo(X,Y+178.,W,V.Medida,11.8,Gris,2);
    P.Caja(X,Y+230.,W,1.,Regla);
    const TCHAR* Titulo=V.Tipo==TEXT("Entrada")?TEXT("AJUSTE DE PARTIDA"):
        V.Tipo==TEXT("Constante")?TEXT("VALOR FIJO DEL MODELO"):TEXT("CÓMO SE CALCULA");
    P.Txt(X,Y+244.,Titulo,11.,Verde,true,W);
    P.Parrafo(X,Y+269.,W,V.Regla,12.2,Claro,4);
    if(!V.Memoria.IsEmpty())
    {
        P.Caja(X,Y+372.,W,32.,ActivoPrevio);
        P.Txt(X+10.,Y+378.,TEXT("Memoria  ·  ")+V.Memoria,11.1,Antes,true,W-20.);
    }
    P.Caja(X,Y+413.,W,1.,Regla);
    P.Txt(X,Y+424.,V.Clave,10.5,Gris,true,W*.52);
    P.Txt(X+W*.54,Y+424.,TEXT("AstraModelo.h  ·  ")+V.Lineas,10.,Secundario,false,W*.46,2);
}

void FAstraCalculoParalelo::Ramal(FAstraPintor& P,double X,double Y,double Ancho,bool Entradas,FVisita& Destacada)
{
    using namespace AstraCalculoVista;
    const auto& Central=Nodos[Actual.Nodo];
    const auto& Lista=Entradas?Central.Entran:Central.Salen;
    const int32 N=Lista.Num();
    P.Txt(X,Y,Entradas?TEXT("ENTRADAS"):TEXT("SALIDAS"),11.3,Gris,true,Ancho-50.);
    P.Txt(X+Ancho-47.,Y,FString::FromInt(N),11.3,Gris,true,43.,2);
    if(!N)
    {
        const double T=Y+181.;
        P.Caja(X,T,Ancho,126.,Plano);
        P.Caja(X,T,2.,126.,Borde);
        const bool Fijo=Central.Tipo==TEXT("Constante");
        const TCHAR* Titulo=Entradas?(Fijo?TEXT("Valor fijo"):TEXT("Dato de partida")):TEXT("Fin de esta rama");
        const TCHAR* Descripcion=Entradas?
            (Fijo?TEXT("El modelo fija esta cantidad para todos los escenarios."):TEXT("Este valor llega desde el escenario o la circulación de partida.")):
            TEXT("Podés leer este resultado. Ningún otro cálculo de este mapa depende de él.");
        P.Txt(X+16.,T+13.,Titulo,13.,Claro,true,Ancho-32.);
        P.Parrafo(X+16.,T+42.,Ancho-32.,Descripcion,11.7,Gris,3);
        return;
    }
    const double Alto=AltoFila(N),H=Alto-5.,Inicio=PrimeraFila(Y,N);
    for(int32 J=0;J<N;++J)
    {
        const int32 I=Lista[J];
        const auto& E=Aristas[I];
        const auto& Vecina=Nodos[Entradas?E.Desde:E.Hasta];
        const double T=Inicio+J*Alto;
        const bool Activa=Destacada.Nexo==I&&Destacada.ComoEntrada==Entradas;
        const bool Sobre=Dentro(P,X,T,Ancho,H);
        const uint32 Tinta=E.Previa?Antes:Verde;
        const double Centro=T+H*.5;
        const double Puerto=Y+245.+(J-(N-1)*.5)*15.;
        if(Entradas)Flecha(P,X+Ancho+1.,Centro,X+Ancho+39.,Puerto,E.Previa,Activa);
        else Flecha(P,X-39.,Puerto,X-1.,Centro,E.Previa,Activa);
        P.Caja(X,T,Ancho,H,Activa?(E.Previa?ActivoPrevio:Activo):(Sobre?0x183645:Plano));
        P.Caja(Entradas?X+Ancho-3.:X,T,3.,H,Tinta,Activa?1.f:.63f);
        const double L=X+13.,W=Ancho-26.;
        const bool Propia=E.Desde==E.Hasta;
        const FString& Texto=Vecina.Breve;
        P.Txt(L,Centro-21.,Texto,12.,Activa?Tinta:Claro,true,W);
        const TCHAR* Marca=E.Previa?
            (Entradas?(Propia?TEXT("Memoria  −10 ms"):TEXT("Hace 10 ms")):
                      (Propia?TEXT("Memoria  +10 ms"):TEXT("En 10 ms"))):TEXT("Mismo paso");
        P.Txt(L,Centro+2.,Vecina.Unidad,10.6,Gris,false,W*.52);
        P.Txt(L+W*.52,Centro+2.,Marca,10.2,Tinta,true,W*.48,2);
        if(Sobre)P.Caja(X+3.,T+H-1.,Ancho-6.,1.,Tinta);
        P.Hit(X,T,Ancho,H,FString(Entradas?TEXT("ver.cal.e."):TEXT("ver.cal.s."))+E.Id);
    }
}


void FAstraCalculoParalelo::Tiempo(FAstraPintor& P,double X,double Y,double Ancho,const FVisita& Destacada)
{
    using namespace AstraCalculoVista;
    const auto& E=Aristas[Destacada.Nexo];
    const auto& Fuente=Nodos[E.Desde];
    const auto& Meta=Nodos[E.Hasta];
    const bool LeeAntes=E.Previa&&Destacada.ComoEntrada;
    const bool Guarda=E.Previa&&!Destacada.ComoEntrada;
    const uint32 Tinta=E.Previa?Antes:Verde;
    const double Corte=FMath::Clamp(Ancho*.286,315.,360.);
    P.Caja(X,Y,Ancho,180.,Plano);
    P.Caja(X,Y,Ancho,2.,Tinta,.85f);
    P.Caja(X+Corte,Y+16.,1.,148.,Regla);
    const double A=X+18.,B=Corte-36.,Medio=A+B*.5;
    const TCHAR* Titulo=LeeAntes?TEXT("LEE EL PASO ANTERIOR"):
        (Guarda?TEXT("SE USA EN EL PASO SIGUIENTE"):TEXT("SE USA EN EL MISMO PASO"));
    P.Txt(A,Y+17.,Titulo,11.,Tinta,true,B);
    P.Txt(A,Y+47.,LeeAntes?TEXT("Hace 10 ms"):TEXT("Ahora"),13.,Claro,true,B*.39,1);
    P.Txt(Medio+B*.11,Y+47.,Guarda?TEXT("En 10 ms"):TEXT("Ahora"),13.,Claro,true,B*.39,1);
    Flecha(P,Medio-B*.10,Y+58.,Medio+B*.10,Y+58.,E.Previa,true);
    P.Parrafo(A,Y+87.,B,TEXT("El modelo avanza de a 10 ms, una centésima de segundo. El órgano puede responder a otro ritmo."),11.6,Gris,4);

    const double L=X+Corte+22.,W=Ancho-Corte-44.;
    FString Tipo=Destacada.ComoEntrada?TEXT("ENTRADA"):TEXT("SALIDA");
    if(E.Desde==E.Hasta)Tipo+=TEXT("    /    MEMORIA DE LA MISMA VARIABLE");
    P.Txt(L,Y+17.,E.Id+TEXT("    /    ")+Tipo,11.,Tinta,true,W);
    P.Txt(L,Y+43.,Fuente.Breve+TEXT("  →  ")+Meta.Breve,15.,Claro,true,W);
    P.Parrafo(L,Y+77.,W,E.Lectura,12.7,Claro,3);
    P.Txt(L,Y+148.,TEXT("Señalá una tarjeta para leer la conexión. Hacé clic para seguirla."),11.2,Secundario,false,W);
}

void FAstraCalculoParalelo::Pintar(FAstraPintor& P)
{
    using namespace AstraCalculoVista;
    const double Total=FMath::Min(P.W,1820.);
    const double X0=(P.W-Total)*.5,Y=FMath::Max(0.,(P.H-900.)*.5);
    const double Menu=FMath::Clamp(Total*.214,314.,350.);
    const double X=X0+Menu+26.,W=Total-Menu-52.,D=X+W;
    P.A.Areas.Reset();
    P.Caja(0.,0.,P.W,P.H,Base);
    if(!Nodos.IsValidIndex(Actual.Nodo)||!Aristas.IsValidIndex(Actual.Nexo))
    {
        P.Txt(X0+36.,Y+44.,TEXT("No se pudo abrir el mapa de cálculo."),19.,Claro,true,Total-340.);
        P.Txt(X0+36.,Y+96.,TEXT("Revisá el archivo Datos/Astra/origenes/calculo_paralelo.json."),13.,Gris,false,Total-340.);
        P.Boton(D-205.,Y+42.,205.,40.,TEXT("Volver a sistemas    Esc"),TEXT("ver.cal.cerrar"),false,12.);
        return;
    }
    const auto& V=Nodos[Actual.Nodo];
    P.Caja(0.,0.,X0+Menu,P.H,Lateral);
    P.Caja(X0+Menu,0.,1.,P.H,Regla);
    Indice(P,X0,Y,Menu);
    P.Txt(X,Y+15.,TEXT("Cómo se calcula"),21.,Claro,true,W-555.);
    P.Txt(X,Y+55.,FString::Printf(TEXT("%d variables    ·    %d conexiones"),Variables(),Enlaces()),11.6,Gris,false,W-555.);
    BotonHistoria(P,D-532.,Y+26.,95.,TEXT("‹  Atrás"),TEXT("ver.cal.atras"),!Pasado.IsEmpty());
    BotonHistoria(P,D-429.,Y+26.,114.,TEXT("Adelante  ›"),TEXT("ver.cal.adelante"),!Futuro.IsEmpty());
    P.Boton(D-307.,Y+26.,104.,38.,TEXT("Inicio"),TEXT("ver.cal.inicio"),false,12.);
    P.Boton(D-195.,Y+26.,195.,38.,TEXT("Volver a sistemas    Esc"),TEXT("ver.cal.cerrar"),false,11.8);
    P.Caja(X,Y+87.,W,1.,Regla);

    const bool Indirecta=!V.Apoyo.Equals(V.Clave,ESearchCase::CaseSensitive);
    P.Txt(X,Y+104.,Grupos[V.Grupo].Titulo.ToUpper()+TEXT("    /    ")+V.Tipo.ToUpper(),11.4,Verde,true,W-350.);
    P.Txt(X,Y+129.,V.Nombre,21.,Claro,true,W-350.);
    P.Boton(D-286.,Y+102.,286.,37.,Indirecta?TEXT("Red  ·  clase de una salida"):TEXT("Abrir clase en la Red"),TEXT("ver.cal.red"),false,12.,P.Azul);
    int32 Arroba=INDEX_NONE;
    V.Destino.FindLastChar(TEXT('@'),Arroba);
    P.Txt(D-330.,Y+150.,V.Clase+TEXT("  ·  paso ")+V.Destino.Mid(Arroba+1),11.1,Gris,false,330.,2);
    P.Caja(X,Y+187.,W,1.,Regla);

    // El foco de lectura cambia al pasar el ratón, sin agregar pasos al historial.
    // Al navegar, una tarjeta que aparece debajo del puntero espera a que se mueva.
    const double Cima=Y+207.,Rama=FMath::Clamp(W*.27,289.,345.);
    const double Derecha=D-Rama;
    FVisita Destacada=Actual;
    if(EsperarMovimiento)
    {
        UltimoCursor=P.Cursor;
        EsperarMovimiento=false;
    }
    if(!P.Cursor.Equals(UltimoCursor,1.))
    {
        const int32 I=FilaEn(P,X,Cima,Rama,V.Entran.Num());
        const int32 J=FilaEn(P,Derecha,Cima,Rama,V.Salen.Num());
        if(I!=INDEX_NONE)Destacada={Actual.Nodo,V.Entran[I],true};
        if(J!=INDEX_NONE)Destacada={Actual.Nodo,V.Salen[J],false};
        UltimoCursor=FVector2D(-1000.,-1000.);
    }
    Ficha(P,X+Rama+40.,Cima+16.,W-2.*Rama-80.);
    Ramal(P,X,Cima,Rama,true,Destacada);
    Ramal(P,Derecha,Cima,Rama,false,Destacada);
    Tiempo(P,X,Y+699.,W,Destacada);
}
