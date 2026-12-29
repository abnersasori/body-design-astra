#include "AstraPantalla.h"
#include "AstraFormas.h"
#include "HAL/PlatformApplicationMisc.h"

struct FAstraInventario
{
    using FObjeto=AstraDatos::FObjeto;
    AstraFormas::FEstado Formas;
    TArray<FObjeto> Elementos;
    TArray<FString> Nombres,Texto;
    TArray<int32> Hallados;
    int32 Activa=2172,Relacion=-1,Primera=0,EnlaceInicial=0;
    bool Regreso=false,VerInterior=true;
    void Cargar()
    {
        if(Elementos.Num()>0)return;
        const auto R=AstraDatos::Leer(TEXT("inventario.json"));
        if(!R||!R->HasField(TEXT("piezas")))return;
        for(const auto& Q:R->GetArrayField(TEXT("piezas")))
        {
            auto D=Q->AsObject();
            if(!D||D->GetIntegerField(TEXT("id"))!=Elementos.Num()){Elementos.Reset();Nombres.Reset();Texto.Reset();return;}
            auto T=[&](const TCHAR* Clave){return AstraDatos::Cadena(D,Clave);};
            Elementos.Add(D);
            Nombres.Add(AstraNormaliza(T(TEXT("titulo"))));
            Texto.Add(AstraNormaliza(T(TEXT("titulo"))+TEXT(" ")+T(TEXT("grupo"))+TEXT(" ")+T(TEXT("en"))));
        }
    }
    int32 Comienzo(int32 Tope)const
    {
        return FMath::Clamp(Primera,0,FMath::Max(0,Hallados.Num()-Tope));
    }
    FObjeto Pieza()const{return Elementos.IsValidIndex(Activa)?Elementos[Activa]:FObjeto();}
    FObjeto Enlace()const
    {
        if(Relacion<0||!Pieza())return {};
        auto& E=Pieza()->GetArrayField(TEXT("vinculos"));
        return E.IsValidIndex(Relacion)?E[Relacion]->AsObject():FObjeto();
    }
    int32 Ligada()const{return Enlace()?Enlace()->GetIntegerField(TEXT("otra")):-1;}
    void Buscar(const FString& TextoEntrada)
    {
        const FString Peticion=AstraNormaliza(TextoEntrada);
        TArray<FString> Terminos;
        Peticion.ParseIntoArrayWS(Terminos);
        Hallados.Reset();Primera=0;Relacion=-1;EnlaceInicial=0;
        const bool Numerica=Peticion.Len()&&Peticion.IsNumeric();
        TArray<int32> Otros;
        for(int32 Id=0;Id<Elementos.Num();++Id)
        {
            if(Peticion.IsEmpty()){Hallados.Add(Id);continue;}
            if(Numerica)
            {
                if(Id==FCString::Atoi(*Peticion))Hallados.Insert(Id,0);
                else if(FString::FromInt(Id).StartsWith(Peticion))Otros.Add(Id);
                continue;
            }
            bool Bien=true;
            for(const auto& Clave:Terminos)if(!Texto[Id].Contains(Clave)){Bien=false;break;}
            if(!Bien)continue;
            if(Nombres[Id]==Peticion)Hallados.Insert(Id,0);
            else if(Nombres[Id].StartsWith(Peticion))Hallados.Add(Id);
            else Otros.Add(Id);
        }
        Hallados.Append(Otros);
        if(Peticion.IsEmpty()&&Hallados.IsValidIndex(Activa))Primera=FMath::Max(0,Activa-4);
        else if(Hallados.Num())Activa=Hallados[0];else Activa=-1;
    }
};
// Cuando dos superficies se solapan, atenuar la de mayor volumen envolvente.
int32 AstraAtenuada(const FAstraAtlas& A)
{
    if(A.Panel!=TEXT("piezas")||!A.Inventario||!A.Inventario->VerInterior||A.E.Organos.Num()!=2)return INDEX_NONE;
    const auto& I=*A.Inventario;
    auto Vol=[&](int32 K){const FVector D=AstraDatos::Vector(I.Elementos[K],TEXT("tam"));return D.X*D.Y*D.Z;};
    const int32 P=A.E.Organos[0],Q=A.E.Organos[1];
    return Vol(P)>=Vol(Q)?P:Q;
}
void FAstraAtlas::FiltrarPiezas()
{
    if(!Inventario)Inventario=MakeShared<FAstraInventario>();
    Inventario->Cargar();
    if(Inventario->Formas.Filtrar(*this))return;
    Inventario->Buscar(FiltroPieza);
    Zoom=1.;Giro=Elevacion=0.;DistActual=0;Estado.Reset();
}
void FAstraAtlas::AbrirPiezas(const FString& Entrada)
{
    if(Inventario)Inventario->Formas.Cancelar(*this);
    if(Panel.IsEmpty())Restaurando=!Pausa;
    if(!Pausa)CambiarPausa();
    VistaLimpia=false;Panel=TEXT("piezas");FiltroPieza=Entrada.Left(80);
    FiltrarPiezas();
    Inventario->Regreso=false;
}
bool FAstraAtlas::MandoPieza(const FString& Codigo)
{
    if(!Inventario&&Codigo.StartsWith(TEXT("formas."))){
        Inventario=MakeShared<FAstraInventario>();
        Inventario->Cargar();Inventario->Buscar(FiltroPieza);
    }
    if(Inventario&&Inventario->Formas.Mando(*this,Codigo,Inventario->Activa))return true;
    if(Codigo==TEXT("piezas")){
        if(Panel==TEXT("piezas"))Tocar(TEXT("atras"));
        else AbrirPiezas(FiltroPieza);
        return true;
    }
    if(!Inventario)return false;
    auto& B=*Inventario;
    if(Panel==TEXT("tc")&&B.Regreso&&Codigo==TEXT("atras")){
        Panel=TEXT("piezas");B.Regreso=false;Estado.Reset();Giro=Elevacion=0.;DistActual=0;Zoom=1.;return true;
    }
    if(Panel!=TEXT("piezas")){if(Panel!=TEXT("tc"))B.Regreso=false;return false;}
    auto EvitarSalto=[&](){DistActual=0;Zoom=1;Giro=Elevacion=0.;Estado.Reset();};
    if(Codigo==TEXT("limpiafiltro")){FiltroPieza.Reset();FiltrarPiezas();return true;}
    if(Codigo==TEXT("edita"))return true;
    if(Codigo==TEXT("interior")){B.VerInterior=!B.VerInterior;UltimaCapa.Reset();UltimaCapa.Add(-3);return true;}
    if(Codigo==TEXT("arriba")||Codigo==TEXT("abajo")){
        const int32 Tope=FMath::Max(7,int32((Alto-324.)/45.));
        B.Primera=FMath::Clamp(B.Comienzo(Tope)+(Codigo==TEXT("arriba")?-1:1)*Tope,0,FMath::Max(0,B.Hallados.Num()-Tope));
        return true;
    }
    if(Codigo==TEXT("menospieza")||Codigo==TEXT("maspieza")){
        if(!B.Hallados.Num())return true;
        int32 J=FMath::Clamp(B.Hallados.Find(B.Activa)+(Codigo==TEXT("maspieza")?1:-1),0,B.Hallados.Num()-1);
        const int32 Tope=FMath::Max(7,int32((Alto-324.)/45.));
        if(J<B.Primera)B.Primera=J;
        if(J>=B.Primera+Tope)B.Primera=J-Tope+1;
        B.Activa=B.Hallados[J];B.Relacion=-1;B.EnlaceInicial=0;EvitarSalto();return true;
    }
    if(Codigo.StartsWith(TEXT("pieza."))){
        int32 J=FCString::Atoi(*Codigo.Mid(6));
        if(B.Elementos.IsValidIndex(J)){
            const int32 IndiceLista=B.Hallados.Find(J);
            const int32 N=FMath::Max(7,int32((Alto-324.)/45.));
            if(IndiceLista>=0&&(IndiceLista<B.Comienzo(N)||IndiceLista>=B.Comienzo(N)+N))B.Primera=FMath::Max(0,IndiceLista-4);
            B.Activa=J;B.Relacion=-1;B.EnlaceInicial=0;EvitarSalto();
        }
        return true;
    }
    auto P=B.Pieza();if(!P)return false;
    const auto& V=P->GetArrayField(TEXT("vinculos"));
    if(Codigo.StartsWith(TEXT("enlace."))){
        int32 J=FCString::Atoi(*Codigo.Mid(7));
        if(V.IsValidIndex(J))B.Relacion=B.Relacion==J?-1:J;
        EvitarSalto();return true;
    }
    if(Codigo==TEXT("vmas")||Codigo==TEXT("vmenos")){
        B.EnlaceInicial=FMath::Clamp(B.EnlaceInicial+(Codigo==TEXT("vmas")?3:-3),0,FMath::Max(0,3*((V.Num()-1)/3)));
        B.Relacion=-1;EvitarSalto();return true;
    }
    if(Codigo==TEXT("verasociada")&&B.Ligada()>=0){
        int32 N=B.Ligada();FiltroPieza.Reset();FiltrarPiezas();B.Activa=N;B.Primera=FMath::Max(0,N-4);
        EvitarSalto();return true;
    }
    if(Codigo==TEXT("veroriginal")||Codigo==TEXT("verconexion")){
        auto O=Codigo==TEXT("veroriginal")?P:B.Enlace();
        if(O){
            auto Fuente=AstraDatos::Cadena(O,TEXT("url"));
            if(Fuente.StartsWith(TEXT("https://"))||Fuente.StartsWith(TEXT("http://"))){
                FPlatformApplicationMisc::ClipboardCopy(*Fuente);
                Estado=TEXT("Se copió el enlace de la fuente");
            }
        }
        return true;
    }
    if(Codigo==TEXT("vertc")){
        const int32* K=TC.PorId.Find(AstraDatos::Cadena(P,TEXT("tc")));
        if(K){
            int32 Ind=*K;
            Tocar(TEXT("tc"));TC.Eligir(Ind);InicioTC=FMath::Max(0,Ind-4);
            B.Regreso=true;EvitarSalto();
        }
        return true;
    }
    if(Codigo==TEXT("verrelato")){
        Ir(AstraDatos::Cadena(P,TEXT("cap")));return true;
    }
    return false;
}
void FAstraAtlas::Pieza3D()
{
    if(Inventario&&Inventario->Formas.Escena(*this))return;
    if(!Inventario||!Inventario->Pieza())return;
    auto& B=*Inventario;
    FBox Limites(ForceInit);
    TArray<int32> Visible;
    const int32 Segundo=B.Ligada();
    for(int32 Id:{B.Activa,Segundo}){
        if(!B.Elementos.IsValidIndex(Id)||Id==2247)continue;
        const FVector Centro=AstraDatos::Vector(B.Elementos[Id],TEXT("centro"));
        const FVector Radio=AstraDatos::Vector(B.Elementos[Id],TEXT("tam"))*.5;
        Limites+=Centro+Radio;Limites+=Centro-Radio;
        Visible.AddUnique(Id);
    }
    if(B.Activa==2247&&Visible.IsEmpty()){
        // Corte epidérmico de referencia al consultar el tegumento.
        FAstraDibujo& M=E;
        const FString IdAnt=M.Id;const int32 FraseAnt=M.Frase;
        M.Id=TEXT("n_piel_barrera");M.Frase=2;
        AstraNeuro(M);M.Id=IdAnt;M.Frase=FraseAnt;
        M.Camara(FVector(0.),34.,-82.,8.);
        return;
    }
    if(!Limites.IsValid)return;
    const FVector Tam=Limites.GetSize();
    const double D=FMath::Max(3.5,FMath::Max3(2.12*Tam.X,2.25*Tam.Z,1.65*Tam.Y)+Tam.Y*.44);
    E.Anatomia(Visible,Limites.GetCenter(),D,-83.,7.,0);
}

void FAstraPintor::ListaPiezas()
{
    if(!A.Inventario)return;
    auto& I=*A.Inventario;
    if(I.Formas.Pintar(*this))return;
    constexpr double Izq=354.;
    const double Der=FMath::Clamp(W*.30,405.,505.),X=W-Der,CentroW=X-Izq;
    auto Valor=[](const AstraDatos::FObjeto& J,const TCHAR* K){return AstraDatos::Cadena(J,K);};
    auto IdTexto=[](int32 Id){return FString::Printf(TEXT("%04d"),Id);};
    Caja(0,65,Izq,H-65,Fondo,.998f);Caja(Izq-1,65,1,H-65,Linea);
    Caja(X,65,Der,H-65,Fondo,.998f);Caja(X,65,1,H-65,Linea);
    Txt(19,84,TEXT("INVENTARIO"),12,Menta,true,147.);
    Boton(179,77,154,30,TEXT("Catálogo de formas"),TEXT("formas.lista"),false,11,Menta);
    Txt(19,111,TEXT("Piezas del cuerpo"),20,Blanco,true,310);
    Caja(17,159,319,44,Clara);Caja(17,202,319,2,Menta);
    FString Entrada=A.FiltroPieza;
    while(Entrada.Len()>1&&Mide(Entrada,13)>254.)Entrada.RightChopInline(1);
    Txt(29,170,Entrada.Len()?Entrada+TEXT("▏"):TEXT("Nombre, sistema o ID…"),13,Entrada.Len()?Blanco:Gris,false,256);
    Hit(17,159,319,44,TEXT("edita"));
    Boton(297,164,33,32,TEXT("×"),TEXT("limpiafiltro"),false,14);
    const int32 Tope=FMath::Max(7,int32((H-324.)/45.)),Ini=I.Comienzo(Tope);
    const int32 Fin=FMath::Min(Ini+Tope,I.Hallados.Num());
    Txt(20,217,FString::Printf(TEXT("%d resultados    /    %d piezas"),I.Hallados.Num(),I.Elementos.Num()),11,Tenue,true,306);
    for(int32 j=Ini;j<Fin;++j){
        int32 Id=I.Hallados[j];double Y=248.+(j-Ini)*45;
        bool Sel=Id==I.Activa;
        bool Sobre=Cursor.X<352.&&Cursor.Y>=Y&&Cursor.Y<Y+44;
        if(Sel||Sobre)Caja(9,Y,335,44,Sel?0x16403E:Clara);
        if(Sel)Caja(9,Y,3,44,Menta);
        Txt(20,Y+13,IdTexto(Id),10,Sel?Menta:Tenue,true,43);
        FString Nombre=Valor(I.Elementos[Id],TEXT("titulo"));
        const bool Doble=Mide(Nombre,11,Sel)>263.;
        Parrafo(69,Y+(Doble?4.:11.),263,Nombre,11,Sel?Blanco:Gris,2,false,Sel);
        Hit(9,Y,335,44,TEXT("pieza.")+FString::FromInt(Id));
    }
    Boton(19,H-58,48,33,TEXT("‹"),TEXT("arriba"),false,16);
    Txt(75,H-52,FString::Printf(TEXT("%d – %d de %d"),I.Hallados.Num()?Ini+1:0,Fin,I.Hallados.Num()),11,Gris,false,201,1);
    Boton(285,H-58,48,33,TEXT("›"),TEXT("abajo"),false,16);
    Boton(W-138,81,117,32,TEXT("Cerrar   ×"),TEXT("atras"),false,11);
    auto P=I.Pieza();
    if(!P){
        Txt(Izq,H*.43,TEXT("No hay piezas con este nombre"),17,Blanco,true,CentroW,1);
        Txt(Izq,H*.43+40,TEXT("Probá con un órgano, un lado o un número"),13,Gris,false,CentroW,1);
        Boton(Izq+CentroW*.5-93,H*.43+94,186,37,TEXT("Ver el inventario"),TEXT("limpiafiltro"),true,12);
        return;
    }
    const double X0=X+22,An=Der-44.;
    Txt(X0,87,TEXT("FICHA   /   ")+IdTexto(I.Activa),11,Menta,true,An-140.);
    double Y=120.;
    FString Titulo=Valor(P,TEXT("titulo"));
    const double Font=Mide(Titulo,18,true)>An*1.8?15.:18.;
    Y=Parrafo(X0,Y,An,Titulo,Font,Blanco,3,false,true)+6.;
    Txt(X0,Y,Valor(P,TEXT("grupo")),11,Gris,true,An);
    Y+=32.;Caja(X0,Y,An,1,Linea);Y+=15.;
    Txt(X0,Y,TEXT("CONTRASTE POR IMAGEN"),10,Tenue,true,An);
    Y=Parrafo(X0,Y+23.,An,Valor(P,TEXT("tecnica")),13,Menta,2,false,true)+5.;
    Y=Parrafo(X0,Y,An,Valor(P,TEXT("uso")),11,Blanco,3)+5.;
    Y=Parrafo(X0,Y,An,Valor(P,TEXT("limite")),11,Gris,4)+9.;
    Boton(X0,Y,An,32,TEXT("Copiar referencia   ↗"),TEXT("veroriginal"),false,11);
    Y+=49.;
    int32 R=P->GetIntegerField(TEXT("relacion"));
    const TCHAR* Tipos[]={TEXT(""),TEXT("Coincidencia por nombre"),TEXT("TC recortada en el límite"),TEXT("Parte de un conjunto"),TEXT("Referencia regional"),TEXT("Sin segmentación propia")};
    Txt(X0,Y,TEXT("TOMOGRAFÍA   /   ")+FString(Tipos[FMath::Clamp(R,1,5)]).ToUpper(),10,R==1?Menta:Oro,true,An);
    Y=Parrafo(X0,Y+22.,An,Valor(P,TEXT("nota")),11,Gris,4)+10.;
    if(R<5){
        if(AstraFormas::Tiene(I.Activa)){
            Boton(X0,Y,An*.39-4.,33,TEXT("Ver TC"),TEXT("vertc"),false,11,Menta);
            Boton(X0+An*.39+4.,Y,An*.61-4.,33,TEXT("Comparar formas"),TEXT("formas.ver"),false,11,Menta);
        }else Boton(X0,Y,An,33,TEXT("Ver TC   ·   ")+Valor(P,TEXT("nom_tc")),TEXT("vertc"),false,11,Menta);
        Y+=42.;
    }
    const auto& V=P->GetArrayField(TEXT("vinculos"));
    const double InicioY=FMath::Min(H-272.,FMath::Max(Y+15.,H-300.));
    Y=InicioY;
    Caja(X0,Y,An,1,Linea);
    Txt(X0,Y+10.,FString::Printf(TEXT("RELACIONES   /   %d"),V.Num()),11,Tenue,true,An-95.);
    if(V.Num()>3){
        Boton(X+Der-109,Y+6.,36,25,TEXT("‹"),TEXT("vmenos"),false,13);
        Boton(X+Der-63,Y+6.,36,25,TEXT("›"),TEXT("vmas"),false,13);
    }
    if(V.Num()==0)Parrafo(X0,Y+52.,An,TEXT("Sin vínculo directo documentado entre las piezas de esta colección."),12,Gris,3);
    const auto Final=FMath::Min(I.EnlaceInicial+3,V.Num());
    for(int32 j=I.EnlaceInicial;j<Final;++j){
        auto D=V[j]->AsObject();
        const bool Entra=Valor(D,TEXT("direccion"))==TEXT("entra");
        const int32 Otro=D->GetIntegerField(TEXT("otra"));
        const bool Act=I.Relacion==j;
        const double Q=Y+38.+(j-I.EnlaceInicial)*50.;
        Caja(X0,Q,An,47,Act?0x16403E:Tarjeta);
        Txt(X0+10,Q+3.,(Entra?TEXT("←   "):TEXT("→   "))+Valor(D,TEXT("accion")),10,Entra?Menta:Oro,true,An-20.);
        Txt(X0+10,Q+23.,Valor(I.Elementos[Otro],TEXT("titulo")),11,Blanco,false,An-20.);
        Hit(X0,Q,An,47,TEXT("enlace.")+FString::FromInt(j));
    }
    if(I.Enlace()){
        Boton(X0,Y+194.,An*.5-4.,28,TEXT("Ir a la otra pieza"),TEXT("verasociada"),false,10);
        Boton(X0+An*.5+4.,Y+194.,An*.5-4.,28,TEXT("Copiar fuente"),TEXT("verconexion"),false,10);
    }
    Boton(X0,H-49.,An,33,TEXT("Explorar el sistema"),TEXT("verrelato"),true,12);

    const FVector Tam=AstraDatos::Vector(P,TEXT("tam"));
    Caja(Izq+16,83,CentroW-32.,75,Fondo,.88f);
    Txt(Izq+30,94,I.Activa==2247?TEXT("ESQUEMA   /   CORTE DE PIEL"):TEXT("ATLAS 3D   /   ENVOLVENTE EN MM"),10,Gris,true,CentroW-70.);
    auto Dim=FString::Printf(TEXT("%.1f  ×  %.1f  ×  %.1f mm"),Tam.X*10.,Tam.Y*10.,Tam.Z*10.).Replace(TEXT("."),TEXT(","));
    Txt(Izq+30,117,Dim,16,Blanco,true,CentroW-(I.Enlace()?222.:78.));
    if(I.Enlace()&&A.E.Organos.Num()==2)Boton(X-192.,101.,155.,38.,TEXT("Transparencia"),TEXT("interior"),I.VerInterior,11);
    FString Observacion=Valor(P,TEXT("aviso"));
    FString Leyenda=FString::Printf(TEXT("%d triángulos   ·   dimensiones X, Y, Z del atlas"),P->GetIntegerField(TEXT("tri")));
    if(Observacion.Len())Leyenda=TEXT("Revisar   ·   ")+Observacion;
    if(I.Enlace()){
        const bool Entra=Valor(I.Enlace(),TEXT("direccion"))==TEXT("entra");
        const int32 Otro=I.Ligada();
        const auto OtroTitulo=Valor(I.Elementos[Otro],TEXT("titulo"));
        Leyenda=(Entra?OtroTitulo:Titulo)+TEXT("   →   ")+Valor(I.Enlace(),TEXT("accion"))+TEXT("   →   ")+(Entra?Titulo:OtroTitulo);
        if(I.Enlace()->GetBoolField(TEXT("grupo")))Leyenda+=TEXT("   ·   vínculo del conjunto");
    }
    if(A.Estado.Len())Leyenda=A.Estado;
    Caja(Izq+14,H-146.,CentroW-28.,71,Fondo,.9f);
    Parrafo(Izq+28,H-131.,CentroW-56.,Leyenda,12,Observacion.Len()?Oro:Menta,3,true,true);
    const double C=Izq+CentroW*.5;
    Boton(C-145,H-58,50,32,TEXT("−"),TEXT("zoom-"),false,15);
    Boton(C-87,H-58,174,32,TEXT("Centrar vista"),TEXT("reiniciacam"),false,11);
    Boton(C+95,H-58,50,32,TEXT("+"),TEXT("zoom+"),false,15);
}


AstraFormas::FCorteActual AstraFormas::Leer(const FAstraAtlas& Atlas)
{
    return Atlas.Inventario?Atlas.Inventario->Formas.Corte():FCorteActual{};
}

#include "AstraEnlaceInventario.inl"
