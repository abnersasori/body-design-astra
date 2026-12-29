#include "AstraFormas.h"
#include "AstraPantalla.h"
#include "Camera/CameraComponent.h"

// Dos superficies independientes. Los datos de adquisición y los del atlas
// conservan sus propios ejes. Sólo la órbita de la cámara cambia de dirección.
namespace AstraFormas
{
using FP = FAstraPintor;
constexpr uint32 TintaAtlas = 0xF2AD77;
constexpr uint32 TintaTC = 0x50DEC6;
constexpr double Izquierda = 354.;
constexpr double RadioUE = 9.;
constexpr double Inclinacion = 6.;

static double Derecha(double Ancho)
{
    return FMath::Clamp(Ancho*.30,405.,505.);
}
static int32 Filas(double Alto)
{
    return FMath::Max(6,int32((Alto-328.)/44.));
}
static FString Numero(double Valor,int32 Cifras=2)
{
    FString T;
    switch(Cifras){
        case 0: T=FString::Printf(TEXT("%.0f"),Valor);break;
        case 1: T=FString::Printf(TEXT("%.1f"),Valor);break;
        case 3: T=FString::Printf(TEXT("%.3f"),Valor);break;
        case 4: T=FString::Printf(TEXT("%.4f"),Valor);break;
        case 5: T=FString::Printf(TEXT("%.5f"),Valor);break;
        case 7: T=FString::Printf(TEXT("%.7f"),Valor);break;
        default:T=FString::Printf(TEXT("%.2f"),Valor);break;
    }
    return T.Replace(TEXT("."),TEXT(","));
}
static FString IdPieza(int32 Id)
{
    return FString::Printf(TEXT("%04d"),Id);
}

struct FPar
{
    int32 Id=INDEX_NONE;
    FString Clave,Nombre,Nota,Buscar;
    int32 Tipo=2;
    double AtlasMl=0.,MallaMl=0.,MascaraMl=0.,Diferencia=0.,Dice=0.,P95TC=0.;
    double Media[2]={},P95[2]={};
    bool Excluida()const{return Tipo==2;}
};
struct FLista
{
    TMap<int32,FPar> PorId;
    TMap<FString,int32> PorTC;
    TArray<int32> Orden;
    FLista()
    {
        const auto Json=AstraDatos::Leer(TEXT("formas.json"));
        if(!Json)return;
        for(const auto& Par:Json->Values){
            if(!FString(*Par.Key).IsNumeric()||!Par.Value.IsValid()||Par.Value->Type!=EJson::Object)continue;
            const auto J=Par.Value->AsObject();
            if(!J)continue;
            FPar P;
            P.Id=FCString::Atoi(*Par.Key);
            P.Clave=AstraDatos::Cadena(J,TEXT("tc"));
            P.Nombre=AstraDatos::Cadena(J,TEXT("estructura"));
            P.Nota=AstraDatos::Cadena(J,TEXT("nota"));
            const FString Estado=AstraDatos::Cadena(J,TEXT("estado"));
            if(P.Id<0||P.Clave.IsEmpty()||P.Nombre.IsEmpty()||PorTC.Contains(P.Clave)||PorId.Contains(P.Id))continue;
            P.Tipo=Estado==TEXT("principal")?0:Estado==TEXT("descriptiva")?1:2;
            bool Parcial=false;
            if(!J->TryGetBoolField(TEXT("parcial"),Parcial)||Parcial)P.Tipo=2;
            P.Buscar=AstraNormaliza(P.Nombre+TEXT(" ")+P.Clave.Replace(TEXT("_"),TEXT(" "))+TEXT(" ")+Estado+TEXT(" ")+IdPieza(P.Id));
            if(P.Clave.StartsWith(TEXT("lung_")))P.Buscar+=TEXT(" pulmon pulmones");
            if(P.Clave.StartsWith(TEXT("kidney_")))P.Buscar+=TEXT(" renal rinones");
            if(!P.Excluida()){
                auto Valor=[&](const TCHAR* Campo,double& D){
                    return J->TryGetNumberField(Campo,D)&&FMath::IsFinite(D);
                };
                const bool Bien=Valor(TEXT("atlas_ml"),P.AtlasMl)&&Valor(TEXT("tc_ml"),P.MallaMl)
                    &&Valor(TEXT("mascara_ml"),P.MascaraMl)&&Valor(TEXT("dif_pct"),P.Diferencia)
                    &&Valor(TEXT("dice_tc"),P.Dice)&&Valor(TEXT("p95_tc_mm"),P.P95TC)
                    &&Valor(TEXT("media_mm"),P.Media[0])&&Valor(TEXT("p95_mm"),P.P95[0])
                    &&Valor(TEXT("media_igual_mm"),P.Media[1])&&Valor(TEXT("p95_igual_mm"),P.P95[1]);
                if(!Bien||P.AtlasMl<=0.||P.MallaMl<=0.||P.MascaraMl<=0.||P.Dice<0.||P.Dice>1.){
                    P.Tipo=2;
                    P.Nota=TEXT("Faltan mediciones verificadas para este par.");
                }
            }
            const int32 K=P.Id;
            PorTC.Add(P.Clave,K);
            PorId.Add(K,MoveTemp(P));
            Orden.Add(K);
        }
        Orden.Sort([this](int32 X,int32 Y){
            const auto& P=PorId.FindChecked(X);
            const auto& Q=PorId.FindChecked(Y);
            if(P.Tipo!=Q.Tipo)return P.Tipo<Q.Tipo;
            if(P.Tipo==0)return (X>=2242?X-2242:X-2167)<(Y>=2242?Y-2242:Y-2167);
            return P.Nombre.Compare(Q.Nombre,ESearchCase::IgnoreCase)<0;
        });
    }
};
static const FLista& Lista()
{
    static const FLista Tabla;
    return Tabla;
}
bool Tiene(int32 Id)
{
    return Lista().PorId.Contains(Id);
}

struct FGeometria
{
    // El productor conserva el orden matemático de las caras y centros en mm.
    struct FRegistro
    {
        uint32 Id,Inicio,NV,NT,IndiceTC,NVTC,NTTC,Reservado;
        double X,Y,Z,Factor;
    };
    static_assert(sizeof(FRegistro)==64,"ASFORM01 requiere registros de 64 bytes");
    TArray<uint8> Archivo;
    TArray<FVector> V,N;
    TArray<int32> I;
    FVector CentroTC=FVector::ZeroVector;
    FVector TamAtlas=FVector::ZeroVector,TamTC=FVector::ZeroVector;
    double Factor=1.,Escala=1.;
    double TopeXY=1.,PasoZ=1.;
    int32 Primero=-1,Ultimo=1;
    bool Preparada=false;

    bool Cargar(const FPar& P,const AstraDatos::FPiezaTC& Tomo)
    {
        Preparada=false;
        V.Reset();I.Reset();N.Reset();
        if(P.Excluida()||Tomo.Caso!=TEXT("s0667")||Tomo.Id!=P.Clave||Tomo.Parcial)return false;
        if(Archivo.IsEmpty()&&!FFileHelper::LoadFileToArray(Archivo,*AstraDatos::Ruta(TEXT("formas.astra"))))return false;
        const uint8* Inicio=Archivo.GetData();
        if(Archivo.Num()<16||FMemory::Memcmp(Inicio,"ASFORM01",8)!=0)return false;
        uint32 Cuenta=0,Paso=0;
        FMemory::Memcpy(&Cuenta,Inicio+8,4);
        FMemory::Memcpy(&Paso,Inicio+12,4);
        const int64 Tabla=16+int64(Cuenta)*Paso;
        if(Paso!=sizeof(FRegistro)||Cuenta!=57||Tabla>Archivo.Num())return false;
        FRegistro R{};
        bool Encontrada=false;
        for(uint32 J=0;J<Cuenta;++J){
            FMemory::Memcpy(&R,Inicio+16+J*Paso,sizeof(R));
            if(R.Id==uint32(P.Id)){Encontrada=true;break;}
        }
        if(!Encontrada||R.Reservado!=0||R.NV<3||!R.NT||R.Inicio<Tabla||R.Inicio%4!=0||
           int64(R.Inicio)+12*(int64(R.NV)+R.NT)>Archivo.Num())return false;
        if(R.IndiceTC!=uint32(Tomo.Indice)||R.NVTC!=uint32(Tomo.V.Num())||
           3ll*R.NTTC!=Tomo.I.Num()||Tomo.N.Num()!=Tomo.V.Num())return false;
        if(FMath::Abs(Tomo.MallaMl-P.MallaMl)>.002||FMath::Abs(Tomo.Ml-P.MascaraMl)>.002)return false;
        CentroTC=FVector(R.X,R.Y,R.Z);
        Factor=R.Factor;
        if(CentroTC.ContainsNaN()||!FMath::IsFinite(Factor)||Factor<=0.||
           FMath::Abs(P.AtlasMl*Factor*Factor*Factor-P.MallaMl)>.004)return false;
        const float* Pos=reinterpret_cast<const float*>(Inicio+R.Inicio);
        V.Reserve(int32(R.NV));
        N.AddZeroed(int32(R.NV));
        I.SetNumUninitialized(int32(R.NT)*3);
        FMemory::Memcpy(I.GetData(),Inicio+R.Inicio+12ll*R.NV,12ll*R.NT);
        FBox CajaA(ForceInit),CajaT(ForceInit);
        double MaxA=0.,MaxT=0.;
        for(uint32 J=0;J<R.NV;++J){
            const FVector Q(Pos[3*J],Pos[3*J+1],Pos[3*J+2]);
            if(Q.ContainsNaN())return false;
            V.Add(Q);CajaA+=Q;MaxA=FMath::Max(MaxA,Q.Size());
        }
        for(int32 J=0;J<I.Num();J+=3){
            const int32 X=I[J],Y=I[J+1],Z=I[J+2];
            if(!V.IsValidIndex(X)||!V.IsValidIndex(Y)||!V.IsValidIndex(Z))return false;
            const FVector M=(V[Y]-V[X])^(V[Z]-V[X]);
            N[X]+=M;N[Y]+=M;N[Z]+=M;
        }
        for(auto& Normal:N)if(!Normal.Normalize())Normal=FVector::UpVector;
        for(const FVector& Q:Tomo.V){
            CajaT+=Q;
            MaxT=FMath::Max(MaxT,(Q-CentroTC).Size());
        }
        if(MaxA<=0.||MaxT<=0.)return false;
        TamAtlas=CajaA.GetSize();TamTC=CajaT.GetSize();
        // La misma conversión a unidades de escena se conserva al alternar capas y escalas.
        Escala=RadioUE/FMath::Max(MaxT,MaxA*FMath::Max(1.,Factor));
        FBox Extremos=CajaA;
        Extremos+=CajaT.Min-CentroTC;Extremos+=CajaT.Max-CentroTC;
        Extremos+=CajaA.Max*Factor;Extremos+=CajaA.Min*Factor;
        TopeXY=FMath::Max(FMath::Max(Extremos.Max.X,Extremos.Max.Y),FMath::Max(-Extremos.Min.X,-Extremos.Min.Y));
        PasoZ=FMath::Max(1,FMath::CeilToInt(10.*Extremos.GetSize().Z/36.))*.1;
        Primero=FMath::CeilToInt(Extremos.Min.Z/PasoZ+1.e-7);
        Ultimo=FMath::FloorToInt(Extremos.Max.Z/PasoZ-1.e-7);
        Preparada=true;
        return true;
    }
};

struct FCamara
{
    double Zoom=1.,Giro=0.,Elevacion=0.;
    void Guardar(const FAstraAtlas& A){Zoom=A.Zoom;Giro=A.Giro;Elevacion=A.Elevacion;}
    void Restaurar(FAstraAtlas& A)const{
        A.Zoom=Zoom;A.Giro=Giro;A.Elevacion=Elevacion;A.DistActual=0.;A.Arrastre=false;
    }
};
struct FCorte
{
    int32 Indice=INDEX_NONE,Plano=0,Pos=0,Ventana=0,Inicio=0;
    bool Mascara=false,Contexto=false,PlanoVisible=false;
    void Guardar(const FAstraAtlas& A)
    {
        const auto& T=A.TC;
        Indice=T.Activo;Plano=T.Plano;Pos=T.Pos;Ventana=T.Ventana;Inicio=A.InicioTC;
        Mascara=T.Mascara;Contexto=T.Contexto;PlanoVisible=A.VerCapas;
    }
    void Restaurar(FAstraAtlas& A)const
    {
        auto& T=A.TC;
        T.Plano=Plano;T.Mascara=Mascara;T.Contexto=Contexto;T.Ventana=Ventana;
        A.VerCapas=PlanoVisible;A.InicioTC=Inicio;
        if(T.Lista.IsValidIndex(Indice)&&Pos>=0){
            T.Eligir(Indice);T.Pos=Pos;T.Actualizar();
        }
    }
};
enum class ECapa:uint8 {Ambas,Atlas,Tomografia};

// Cada arista que cruza el plano tiene el mismo identificador en ambas caras.
// Se enlazan segmentos dirigidos para conservar el signo de los huecos.
struct FPerfil
{
    struct FNodo
    {
        FVector2D Punto;
        uint64 Siguiente;
        bool Visitado;
    };
    TArray<TArray<FVector2D>> Lazos;
    double Area=0.;
    bool Valido=false;

    void Crear(const TArray<FVector>& V,const TArray<int32>& I,FVector Centro,double Factor,double Altura)
    {
        Valido=false;Lazos.Reset();Area=0.;
        TMap<uint64,FNodo> Nodos;
        for(int32 J=0;J<I.Num();J+=3){
            const int32* T=I.GetData()+J;
            const double D[3]={(V[T[0]].Z-Centro.Z)*Factor-Altura,
                               (V[T[1]].Z-Centro.Z)*Factor-Altura,
                               (V[T[2]].Z-Centro.Z)*Factor-Altura};
            if((D[0]<0.)==(D[1]<0.)&&(D[0]<0.)==(D[2]<0.))continue;
            uint64 Entrada=0,Salida=0;
            FVector2D P=FVector2D::ZeroVector;
            for(int32 K=0;K<3;++K){
                const int32 L=(K+1)%3;
                if((D[K]<0.)==(D[L]<0.))continue;
                const int32 A=T[K],B=T[L];
                const uint64 Clave=(uint64(FMath::Min(A,B))<<32)|uint64(FMath::Max(A,B));
                if(D[K]<0.){
                    Entrada=Clave;
                    const FVector Q=(FMath::Lerp(V[A],V[B],D[K]/(D[K]-D[L]))-Centro)*Factor;
                    P=FVector2D(Q.X,Q.Y);
                }else Salida=Clave;
            }
            if(!Entrada||!Salida||Nodos.Contains(Entrada))return;
            Nodos.Add(Entrada,FNodo{P,Salida,false});
        }
        for(const auto& Par:Nodos){
            if(Par.Value.Visitado)continue;
            uint64 K=Par.Key;
            TArray<FVector2D> Borde;
            do{
                FNodo* Nodo=Nodos.Find(K);
                if(!Nodo||Nodo->Visitado)return;
                Nodo->Visitado=true;
                Borde.Add(Nodo->Punto);K=Nodo->Siguiente;
            }while(K!=Par.Key);
            if(Borde.Num()<3)continue;
            const auto Primero=Borde[0];Borde.Add(Primero);
            double Doble=0.;
            for(int32 J=1;J<Borde.Num();++J){
                const auto& U=Borde[J-1];
                const auto& W=Borde[J];
                Doble+=U.X*W.Y-W.X*U.Y;
            }
            if(FMath::Abs(Doble)>1.e-8){
                Area+=Doble*.5;
                Lazos.Add(MoveTemp(Borde));
            }
        }
        Area=FMath::Abs(Area);
        Valido=FMath::IsFinite(Area);
    }

    void Dibujar3D(FAstraDibujo& E,double Z,double Escala,uint32 Color)const
    {
        if(!Valido)return;
        for(const auto& Borde:Lazos){
            TArray<FVector> Curva;
            Curva.Reserve(Borde.Num());
            for(const auto& Q:Borde)Curva.Emplace(Q.X*Escala,Q.Y*Escala,Z);
            E.Tubo(Curva,.038,Color,6);
        }
    }
    void Dibujar2D(FP& P,double X,double Y,double Escala,uint32 Color)const
    {
        if(!Valido)return;
        for(const auto& Borde:Lazos){
            TArray<FVector2D> Curva;
            Curva.Reserve(Borde.Num());
            for(const auto& Q:Borde)Curva.Emplace((X+Q.X*Escala)*P.S,(Y-Q.Y*Escala)*P.S);
            FSlateDrawElement::MakeLines(P.L,++P.Z,P.G.ToPaintGeometry(),Curva,
                ESlateDrawEffect::None,AstraColor(Color),true,float(2.15*P.S));
        }
    }
    FString Medida()const
    {
        if(!Valido)return TEXT("Sin medida");
        if(!Lazos.Num())return TEXT("No cruza");
        if(Area<1.)return TEXT("< 1 mm²");
        return Numero(Area,0)+TEXT(" mm²");
    }
};

struct FSeccion
{
    FPerfil Atlas,TC;
    int32 Nivel=0;
    bool Activa=false;
    double Altura=0.;
    FCamara Previa;
    void Actualizar(const FGeometria& G,const AstraDatos::FPiezaTC& T,bool Igual)
    {
        Nivel=FMath::Clamp(Nivel,G.Primero,G.Ultimo);
        Altura=Nivel*G.PasoZ;
        Atlas.Crear(G.V,G.I,FVector::ZeroVector,Igual?G.Factor:1.,Altura);
        TC.Crear(T.V,T.I,G.CentroTC,1.,Altura);
    }

    void Dibujar(FAstraDibujo& E,const FGeometria& G,ECapa Capa)const
    {
        const double Z=Altura*G.Escala;
        const double Radio=FMath::Sqrt(FMath::Max(0.,FMath::Square(RadioUE*1.01)-Z*Z));
        if(Radio<=0.)return;
        TArray<FVector> Disco;
        TArray<int32> Tris;
        Disco.Emplace(0.,0.,Z);
        constexpr int32 Lados=72;
        for(int32 K=0;K<Lados;++K){
            const double Ang=UE_DOUBLE_PI*2.*K/Lados;
            Disco.Emplace(Radio*FMath::Cos(Ang),Radio*FMath::Sin(Ang),Z);
            Tris.Add(0);Tris.Add(K+1);Tris.Add((K+1)%Lados+1);
        }
        E.Capa=1;
        E.Malla(Disco,Tris,0x6CA9F2);
        E.Capa=0;
        TArray<FVector> Borde;
        Borde.Append(Disco.GetData()+1,Lados);Borde.Add(Disco[1]);
        E.Tubo(Borde,.03,0x98C9FF,6);
        if(Capa!=ECapa::Tomografia)Atlas.Dibujar3D(E,Z,G.Escala,TintaAtlas);
        if(Capa!=ECapa::Atlas)TC.Dibujar3D(E,Z,G.Escala,TintaTC);
    }
};
struct FMesa
{
    FGeometria Geo;
    FSeccion Plano;
    TArray<int32> Hallados;
    int32 Actual=INDEX_NONE,Primera=0;
    bool Visible=false,LeyendoTC=false,Igual=false,TranslucidaTC=true,Explicacion=false;
    ECapa Capa=ECapa::Ambas;
    FString PanelAntes,FiltroAntes,MensajeAntes;
    bool LimpiaAntes=false,PausaAntes=false,RestaurandoAntes=false;
    FCamara Antes,AntesTC;
    FCorte CortePrevio;
    const FPar* Par()const{return Lista().PorId.Find(Actual);}
    void Centrar(FAstraAtlas& A,double Giro=0.)const
    {
        A.Zoom=1.;A.Giro=Giro;A.Elevacion=-Inclinacion;A.DistActual=0.;A.Arrastre=false;
    }
    void Cambiar(FAstraAtlas& A,int32 Id)
    {
        Actual=Id;
        Plano.Activa=false;Plano.Nivel=0;
        Igual=false;TranslucidaTC=true;Capa=ECapa::Ambas;
        Geo.Preparada=false;
        Centrar(A);
        const auto* P=Par();
        if(!P||P->Excluida())return;
        TranslucidaTC=P->MallaMl>=P->AtlasMl;
        if(const auto* T=A.TC.Busca(P->Clave))Geo.Cargar(*P,*T);
    }
    void Seccionar(FAstraAtlas& A)
    {
        if(!Plano.Activa||!Geo.Preparada||!Par())return;
        if(const auto* T=A.TC.Busca(Par()->Clave))Plano.Actualizar(Geo,*T,Igual);
    }
    void Buscar(FAstraAtlas& A,int32 Inicial=INDEX_NONE)
    {
        Hallados.Reset();
        const FString Entrada=AstraNormaliza(A.FiltroPieza).Replace(TEXT("_"),TEXT(" "));
        TArray<FString> Partes;
        Entrada.ParseIntoArrayWS(Partes);
        for(int32 K:Lista().Orden){
            const auto& P=Lista().PorId.FindChecked(K);
            if(Entrada.IsNumeric()&&Entrada.Len()){
                if(K==FCString::Atoi(*Entrada))Hallados.Insert(K,0);
                else if(FString::FromInt(K).StartsWith(Entrada)||IdPieza(K).StartsWith(Entrada))Hallados.Add(K);
                continue;
            }
            bool Incluir=true;
            for(const auto& Termino:Partes)if(!P.Buscar.Contains(Termino)){Incluir=false;break;}
            if(Incluir)Hallados.Add(K);
        }
        const int32 Elegida=Hallados.Contains(Inicial)?Inicial:(Hallados.Num()?Hallados[0]:INDEX_NONE);
        const int32 N=Filas(A.Alto);
        Primera=FMath::Clamp(Hallados.Find(Elegida)/N*N,0,FMath::Max(0,Hallados.Num()-N));
        if(Actual!=Elegida||Inicial!=INDEX_NONE)Cambiar(A,Elegida);
    }
    void Abrir(FAstraAtlas& A,int32 Id,const FString& Entrada)
    {
        if(!Visible){
            Antes.Guardar(A);CortePrevio.Guardar(A);
            PanelAntes=A.Panel;FiltroAntes=A.FiltroPieza;MensajeAntes=A.Estado;
            LimpiaAntes=A.VistaLimpia;PausaAntes=A.Pausa;RestaurandoAntes=A.Restaurando;
            Actual=INDEX_NONE;
        }
        if(A.Panel.IsEmpty())A.Restaurando=!A.Pausa;
        if(!A.Pausa)A.CambiarPausa();
        A.VistaLimpia=false;A.Panel=TEXT("piezas");A.FiltroPieza=Entrada.Left(80);A.Estado.Reset();
        Visible=true;LeyendoTC=false;Explicacion=false;
        Buscar(A,Id);
    }
    void Salir(FAstraAtlas& A,bool Regresar)
    {
        if(!Visible)return;
        A.FiltroPieza=FiltroAntes;A.VerCapas=CortePrevio.PlanoVisible;
        if(Regresar){
            A.Panel=PanelAntes;A.Estado=MensajeAntes;A.VistaLimpia=LimpiaAntes;A.Restaurando=RestaurandoAntes;
            Antes.Restaurar(A);
            if(PanelAntes==TEXT("tc"))CortePrevio.Restaurar(A);
            if(A.Pausa!=PausaAntes)A.CambiarPausa();
        }
        Visible=false;LeyendoTC=false;
    }
    void AbrirTC(FAstraAtlas& A)
    {
        const auto* P=Par();
        if(!P)return;
        const int32* K=A.TC.PorId.Find(P->Clave);
        if(!K)return;
        AntesTC.Guardar(A);
        A.Panel=TEXT("tc");A.Estado.Reset();A.TC.Contexto=false;
        A.TC.Mascara=true;A.TC.Plano=0;A.TC.Ventana=0;A.TC.Eligir(*K);
        A.InicioTC=FMath::Max(0,*K-4);
        A.Zoom=1.;A.Giro=A.Elevacion=A.DistActual=0.;
        LeyendoTC=true;
    }
};

static const FPar* ActualTC(const FAstraAtlas& A)
{
    if(!A.TC.Lista.IsValidIndex(A.TC.Activo))return nullptr;
    const auto& T=A.TC.Lista[A.TC.Activo];
    const int32* K=Lista().PorTC.Find(T.Id);
    return K&&T.Caso==TEXT("s0667")?Lista().PorId.Find(*K):nullptr;
}
static bool SaleDePanel(const FString& Codigo)
{
    return Codigo==TEXT("indice")||Codigo==TEXT("grafo")||Codigo==TEXT("fuentes")||
           Codigo==TEXT("buscar")||Codigo==TEXT("volvercap")||Codigo==TEXT("salir")||
           Codigo==TEXT("ficha")||Codigo==TEXT("explica");
}
void FEstado::Cancelar(FAstraAtlas& Atlas)
{
    if(Mesa)Mesa->Salir(Atlas,false);
}
FCorteActual FEstado::Corte() const
{
    FCorteActual Resultado;
    if(!Mesa||!Mesa->Visible||Mesa->LeyendoTC)return Resultado;
    const auto& M=*Mesa;
    Resultado.Id=M.Actual;
    Resultado.Valida=M.Geo.Preparada;
    Resultado.Igual=M.Igual;
    if(M.Geo.Preparada&&M.Plano.Activa){
        Resultado.Seccion=true;
        Resultado.Altura=M.Plano.Altura;
        Resultado.AreaAtlas=M.Plano.Atlas.Area;
        Resultado.AreaTC=M.Plano.TC.Area;
    }
    return Resultado;
}

bool FEstado::Mando(FAstraAtlas& Atlas,const FString& Codigo,int32 Pieza)
{
    if(Codigo==TEXT("formas.descartar")){Cancelar(Atlas);return true;}
    const bool Solicitud=Codigo.StartsWith(TEXT("formas.ir."));
    const bool DesdeTC=Codigo==TEXT("formas.actualtc");
    if(Codigo==TEXT("formas.ver")||Codigo==TEXT("formas.lista")||DesdeTC||Solicitud){
        if(!Mesa)Mesa=MakeShared<FMesa>();
        int32 Inicio=(Codigo==TEXT("formas.lista")&&!Tiene(Pieza))?2242:Pieza;
        FString Texto;
        if(DesdeTC){
            const FPar* P=ActualTC(Atlas);
            if(!P)return true;
            if(Mesa->Visible&&Mesa->LeyendoTC&&P->Id==Mesa->Actual){
                Atlas.Panel=TEXT("piezas");Mesa->LeyendoTC=false;
                Mesa->AntesTC.Restaurar(Atlas);
                return true;
            }
            Inicio=P->Id;
        }else if(Solicitud){
            Texto=Codigo.Mid(10).TrimStartAndEnd();
            if(Texto.IsEmpty()){
                const auto* P=Atlas.Panel==TEXT("tc")?ActualTC(Atlas):nullptr;
                if(P)Inicio=P->Id;
                else if(Atlas.Panel!=TEXT("piezas")||!Tiene(Inicio))Inicio=2242;
            }else if(Texto.IsNumeric()&&Tiene(FCString::Atoi(*Texto))){
                Inicio=FCString::Atoi(*Texto);Texto.Reset();
            }else Inicio=INDEX_NONE;
        }
        Mesa->Abrir(Atlas,Inicio,Texto);
        return true;
    }
    if(!Mesa||!Mesa->Visible)return false;
    auto& M=*Mesa;
    const bool Regreso=Codigo==TEXT("atras")||Codigo==TEXT("piezas");
    if(M.LeyendoTC&&Atlas.Panel==TEXT("tc")){
        if(Regreso||Codigo==TEXT("tc")){
            Atlas.Panel=TEXT("piezas");M.LeyendoTC=false;
            M.AntesTC.Restaurar(Atlas);
            return true;
        }
        if(SaleDePanel(Codigo))Cancelar(Atlas);
        return false;
    }
    if(Atlas.Panel!=TEXT("piezas")){Cancelar(Atlas);return false;}
    if(Regreso||Codigo==TEXT("formas.volver")){M.Salir(Atlas,true);return true;}
    if(SaleDePanel(Codigo)){Cancelar(Atlas);return false;}
    if(Codigo==TEXT("formas.tc")||Codigo==TEXT("tc")){
        if(!M.Par()){Cancelar(Atlas);return false;}
        M.AbrirTC(Atlas);return true;
    }
    if(Codigo==TEXT("formas.limpiar")){Atlas.FiltroPieza.Reset();M.Buscar(Atlas,M.Actual);return true;}
    if(Codigo==TEXT("formas.filtro"))return true;
    if(Codigo==TEXT("formas.seccion")||(M.Plano.Activa&&Codigo==TEXT("formas.ayuda"))){
        if(!M.Geo.Preparada)return true;
        if(M.Plano.Activa){
            M.Plano.Activa=false;M.Plano.Previa.Restaurar(Atlas);
        }else{
            M.Explicacion=false;M.Plano.Activa=true;M.Plano.Previa.Guardar(Atlas);
            M.Centrar(Atlas,-25.);Atlas.Elevacion=18.;
            M.Seccionar(Atlas);
        }
        return true;
    }
    if(Codigo.StartsWith(TEXT("formas.z."))&&M.Plano.Activa){
        M.Plano.Nivel=FCString::Atoi(*Codigo.Mid(9));
        M.Seccionar(Atlas);return true;
    }
    if(Codigo==TEXT("formas.ayuda")){M.Explicacion=!M.Explicacion;return true;}
    if(Codigo==TEXT("formas.ambas")){M.Capa=ECapa::Ambas;return true;}
    if(Codigo==TEXT("formas.atlas")){M.Capa=ECapa::Atlas;return true;}
    if(Codigo==TEXT("formas.tomografia")){M.Capa=ECapa::Tomografia;return true;}
    if(Codigo==TEXT("formas.invertir")){M.TranslucidaTC=!M.TranslucidaTC;M.Capa=ECapa::Ambas;return true;}
    if(Codigo==TEXT("formas.original")||Codigo==TEXT("formas.igual")){
        M.Igual=Codigo==TEXT("formas.igual");
        if(M.Capa==ECapa::Tomografia)M.Capa=ECapa::Ambas;
        M.Seccionar(Atlas);
        return true;
    }
    if(Codigo==TEXT("reiniciacam")){M.Centrar(Atlas);return true;}
    if(Codigo==TEXT("formas.lateral")){M.Centrar(Atlas,90.);return true;}
    if(Codigo==TEXT("formas.posterior")){M.Centrar(Atlas,180.);return true;}
    if(Codigo==TEXT("zoom+")||Codigo==TEXT("zoom-")){
        Atlas.Zoom=FMath::Clamp(Atlas.Zoom*(Codigo==TEXT("zoom+")?1.14:1./1.14),.6,2.4);
        return true;
    }
    const int32 N=Filas(Atlas.Alto);
    if(Codigo==TEXT("arriba")||Codigo==TEXT("abajo")){
        M.Primera=FMath::Clamp(M.Primera+(Codigo==TEXT("arriba")?-N:N),0,FMath::Max(0,M.Hallados.Num()-N));
        return true;
    }
    if(Codigo==TEXT("menospieza")||Codigo==TEXT("maspieza")||Codigo.StartsWith(TEXT("formas.id."))){
        if(M.Hallados.IsEmpty())return true;
        const int32 J=Codigo.StartsWith(TEXT("formas.id."))?
            M.Hallados.Find(FCString::Atoi(*Codigo.Mid(10))):
            FMath::Clamp(M.Hallados.Find(M.Actual)+(Codigo==TEXT("maspieza")?1:-1),0,M.Hallados.Num()-1);
        if(M.Hallados.IsValidIndex(J)){
            if(J<M.Primera)M.Primera=J;
            if(J>=M.Primera+N)M.Primera=J-N+1;
            if(M.Actual!=M.Hallados[J])M.Cambiar(Atlas,M.Hallados[J]);
        }
        return true;
    }
    return false;
}
bool FEstado::Filtrar(FAstraAtlas& Atlas)
{
    if(!Mesa||!Mesa->Visible||Atlas.Panel!=TEXT("piezas"))return false;
    Mesa->Buscar(Atlas);
    return true;
}
bool Atajo(FAstraAtlas& Atlas,const FString& Texto)
{
    const FString Clave=AstraNormaliza(Texto);
    const FString Prefijo=TEXT("comparar formas");
    if(Clave!=Prefijo&&!Clave.StartsWith(Prefijo+TEXT(" ")))return false;
    if(!Atlas.InicioListo)Atlas.Ver(0);
    return Atlas.MandoPieza(TEXT("formas.ir.")+Clave.Mid(Prefijo.Len()).TrimStartAndEnd());
}

static double Focal(const FAstraAtlas& A,double W)
{
    double Angulo=50.8;
    if(A.Cam.IsValid())if(const UCameraComponent* C=A.Cam->GetCameraComponent())Angulo=C->FieldOfView;
    return W/(2.*FMath::Tan(FMath::DegreesToRadians(Angulo*.5)));
}
bool FEstado::Escena(FAstraAtlas& Atlas)
{
    if(!Mesa||!Mesa->Visible||Mesa->LeyendoTC)return false;
    const auto& M=*Mesa;
    const auto* P=M.Par();
    const auto& G=M.Geo;
    auto& E=Atlas.E;
    if(!P||P->Excluida()||!G.Preparada)return true;
    const auto* T=Atlas.TC.Busca(P->Clave);
    if(!T)return true;
    const bool Ambas=M.Capa==ECapa::Ambas;
    if(Ambas||M.Capa==ECapa::Atlas){
        E.Capa=Ambas&&!M.TranslucidaTC?1:0;
        E.Superficie(G.V,G.N,G.I,TintaAtlas,FVector::ZeroVector,FVector(G.Escala*(M.Igual?G.Factor:1.)));
    }
    if(Ambas||M.Capa==ECapa::Tomografia){
        E.Capa=Ambas&&M.TranslucidaTC?1:0;
        E.Superficie(T->V,T->N,T->I,TintaTC,-G.CentroTC*G.Escala,FVector(G.Escala));
    }
    E.Capa=0;
    if(M.Plano.Activa)M.Plano.Dibujar(E,G,M.Capa);
    // Proyectar() centra el espacio útil entre 354 y el margen derecho.
    // La esfera envolvente cubre las dos mallas en los dos estados.
    const double W=Atlas.Ancho,H=Atlas.Alto,Disponible=W-Izquierda-Derecha(W);
    const double Radio=FMath::Max(112.,FMath::Min(.435*Disponible,H*.5-193.));
    const double Ajuste=FMath::Max(W/Disponible*.765,W/(H-310.)*.358);
    const double D=RadioUE*FMath::Sqrt(1.+FMath::Square(Focal(Atlas,W)/Radio));
    E.Camara(FVector::ZeroVector,D/Ajuste,-90.,Inclinacion);
    return true;
}
void TituloTC(FP& Pintor,const FString& Clave,const FString& Nombre,double Iz,double An)
{
    const int32* K=Lista().PorTC.Find(Clave);
    const bool Ver=K&&ActualTC(Pintor.A)!=nullptr;
    Pintor.Txt(Iz,92,Nombre,21,FP::Blanco,true,An-(Ver?182.:0.));
    if(Ver)Pintor.Boton(Iz+An-170.,88.,170.,38.,TEXT("Comparar formas"),TEXT("formas.actualtc"),false,11,FP::Menta);
}

// Mismas coordenadas lógicas que el inspector. Las marcas no dependen
// del tamaño de la pantalla y se recalculan al modificar el ancho del panel.
bool Foco(FP& P,const FString& Clave,FVector2D& Posicion,FVector2D& Lado)
{
    if(!Clave.StartsWith(TEXT("dato.")))return false;
    const double Der=P.W-Derecha(P.W),X=Der+21.,An=P.W-X-21.;
    const FString Id=Clave.Mid(5);
    auto Caja=[&](double Iz,double Y,double W,double H){
        Posicion=FVector2D(Iz+W*.5,Y+H*.5);Lado=FVector2D(W,H);return true;};
    if(Id==TEXT("pieza"))return Caja(X-6.,109.,An+12.,42.);
    if(Id==TEXT("atlas"))return Caja(X-6.,207.,An+12.,40.);
    if(Id==TEXT("mascara"))return Caja(X-6.,287.,An+12.,42.);
    if(Id==TEXT("volumenes"))return Caja(X-6.,246.,An+12.,83.);
    if(Id==TEXT("fidelidad"))return Caja(X-6.,587.,An+12.,58.);
    if(Id==TEXT("distancia"))return Caja(X-5.,432.,(An+9.)*.5,79.);
    if(Id==TEXT("tamano"))return Caja(366.,P.H-182.,Der-377.,54.);
    if(Id==TEXT("perfil"))return Caja(X-5.,207.,An+10.,298.);
    if(Id==TEXT("orientacion"))return Caja(X-11.,339.,38.,35.);
    if(Id==TEXT("anterior"))return Caja(X+An*.5-16.,202.,32.,32.);
    if(Id==TEXT("areas"))return Caja(X-5.,507.,An+10.,50.);
    if(Id==TEXT("nota"))return Caja(X-6.,741.,An+12.,88.);
    return false;
}
static void Selector(FP& P,const FMesa& M)
{
    P.Caja(0,65,Izquierda,P.H-65,FP::Fondo,.998f);
    P.Caja(Izquierda-1,65,1,P.H-65,FP::Linea);
    P.Txt(19,84,TEXT("INVENTARIO   /   COMPARACIÓN"),11,FP::Menta,true,312.);
    P.Txt(19,108,TEXT("Formas anatómicas"),20,FP::Blanco,true,313.);
    P.Caja(17,156,319,42,FP::Clara);P.Caja(17,197,319,2,FP::Menta);
    FString Entrada=P.A.FiltroPieza;
    while(Entrada.Len()>1&&P.Mide(Entrada,13)>244.)Entrada.RightChopInline(1);
    P.Txt(29,167,Entrada.Len()?Entrada+TEXT("▏"):TEXT("Nombre, lado o ID…"),13,Entrada.Len()?FP::Blanco:FP::Gris,false,250.);
    P.Hit(17,156,319,42,TEXT("formas.filtro"));
    P.Boton(297,160,33,33,TEXT("×"),TEXT("formas.limpiar"),false,14);
    P.Txt(20,210,FString::Printf(TEXT("%d de %d piezas con estudio asociado"),M.Hallados.Num(),Lista().Orden.Num()),11,FP::Blanco,true,306.);
    P.Txt(20,232,TEXT("P   Principal      D   Descriptiva      ×   Excluida"),10,FP::Gris,false,312.);
    const int32 N=Filas(P.H);
    const int32 Ini=FMath::Clamp(M.Primera,0,FMath::Max(0,M.Hallados.Num()-N));
    const int32 Fin=FMath::Min(Ini+N,M.Hallados.Num());
    for(int32 J=Ini;J<Fin;++J){
        const auto& F=Lista().PorId.FindChecked(M.Hallados[J]);
        const double Y=256.+44.*(J-Ini);
        const bool Activa=F.Id==M.Actual;
        const bool Sobre=P.Cursor.X<Izquierda&&P.Cursor.Y>=Y&&P.Cursor.Y<Y+43.;
        if(Activa||Sobre)P.Caja(9,Y,335,43,Activa?0x16403E:FP::Clara);
        if(Activa)P.Caja(9,Y,3,43,FP::Menta);
        P.Txt(19,Y+12,IdPieza(F.Id),10,Activa?FP::Menta:FP::Tenue,true,43);
        P.Txt(67,Y+11,F.Nombre,11,Activa?FP::Blanco:FP::Gris,Activa,235.);
        const uint32 Tinta=F.Tipo==0?FP::Menta:F.Tipo==1?FP::Azul:FP::Oro;
        P.Txt(310,Y+10,F.Tipo==0?TEXT("P"):F.Tipo==1?TEXT("D"):TEXT("×"),12,Tinta,true,23,1);
        P.Hit(9,Y,335,43,TEXT("formas.id.")+FString::FromInt(F.Id));
    }
    P.Boton(19,P.H-58,48,33,TEXT("‹"),TEXT("arriba"),false,16);
    P.Txt(74,P.H-52,FString::Printf(TEXT("%d – %d de %d"),M.Hallados.IsEmpty()?0:Ini+1,Fin,M.Hallados.Num()),11,FP::Gris,false,205.,1);
    P.Boton(285,P.H-58,48,33,TEXT("›"),TEXT("abajo"),false,16);
}
static FString Tamano(const FVector& V)
{
    return Numero(V.X,1)+TEXT(" × ")+Numero(V.Y,1)+TEXT(" × ")+Numero(V.Z,1)+TEXT(" mm");
}
static void Regla(FP& P,const FMesa& M,double X,double Y,double An)
{
    if(P.A.DistActual<=0.)return;
    const double Px=M.Geo.Escala*Focal(P.A,P.W)/P.A.DistActual;
    double Unidad=.1;
    for(int32 K=0;K<7&&10.*Unidad*Px<An-6.;++K)Unidad*=10.;
    if(5.*Unidad*Px<An-6.)Unidad*=5.;
    else if(2.*Unidad*Px<An-6.)Unidad*=2.;
    const double Largo=Unidad*Px,Inicio=X+(An-Largo)*.5;
    if(Largo>An||Largo<1.)return;
    P.Linea2(Inicio,Y,Inicio+Largo,Y,FP::Blanco,2.);
    for(int32 K=0;K<=4;++K){
        const double U=Inicio+Largo*K*.25,H=(K==0||K==4)?5.:3.;
        P.Linea2(U,Y-H,U,Y+H,FP::Blanco,1.3);
    }
    P.Txt(X,Y+9,Numero(Unidad,Unidad<1.?1:0)+TEXT(" mm en el centro"),10,FP::Gris,false,An,1);
}
static void Controles(FP& P,const FMesa& M,double X,double An)
{
    const auto& G=M.Geo;
    const double B=(An-18.)*.25;
    P.Caja(X-7,78,An+14,73,FP::Fondo,.94f);
    P.Boton(X,82,B,34,TEXT("Superponer"),TEXT("formas.ambas"),M.Capa==ECapa::Ambas,11);
    P.Boton(X+B+6,82,B,34,TEXT("Solo atlas"),TEXT("formas.atlas"),M.Capa==ECapa::Atlas,11,TintaAtlas);
    P.Boton(X+2*(B+6),82,B,34,TEXT("Solo TC"),TEXT("formas.tomografia"),M.Capa==ECapa::Tomografia,11,TintaTC);
    P.Boton(X+3*(B+6),82,B,34,TEXT("Invertir transparencia"),TEXT("formas.invertir"),false,10);
    const FString Atributo=M.Capa==ECapa::Ambas?
        (M.TranslucidaTC?TEXT("TC translúcida"):TEXT("Atlas translúcido")):
        (M.Capa==ECapa::Atlas?TEXT("Atlas aislado"):TEXT("TC aislada"));
    P.Caja(X+4,131,9,9,TintaAtlas);P.Txt(X+21,125,TEXT("Atlas genérico"),11,TintaAtlas,true,An*.30-23.);
    P.Caja(X+An*.30,131,9,9,TintaTC);
    P.Txt(X+An*.30+18,125,TEXT("TC individual  ·  s0667"),11,TintaTC,true,An*.38-20.);
    P.Txt(X+An*.68,125,Atributo,11,FP::Gris,false,An*.32-4.,2);

    const double Y=P.H-178.;
    P.Caja(X-7,Y-4,An+14,170,FP::Fondo,.96f);
    P.Txt(X,Y+1,M.Igual?TEXT("Atlas ajustado"):TEXT("Atlas original"),11,TintaAtlas,true,128.);
    P.Txt(X,Y+25,TEXT("Malla de TC"),11,TintaTC,true,128.);
    P.Txt(X+131,Y+1,Tamano(G.TamAtlas*(M.Igual?G.Factor:1.)),11,FP::Blanco,true,An-315.);
    P.Txt(X+131,Y+25,Tamano(G.TamTC),11,FP::Blanco,true,An-315.);
    Regla(P,M,X+An-161.,Y+14.,156.);
    P.Caja(X,Y+51,An,1,FP::Linea);
    const double AnModo=FMath::Min(158.,An*.235);
    P.Boton(X,Y+62,AnModo,35,TEXT("Escala original"),TEXT("formas.original"),!M.Igual,11);
    P.Boton(X+AnModo+6,Y+62,AnModo,35,TEXT("Igualar volumen"),TEXT("formas.igual"),M.Igual,11);
    const FString Ayuda=M.Igual?
        TEXT("Atlas × ")+Numero(G.Factor,5)+TEXT(" en cada eje para igualar el volumen de la malla de TC."):
        FString(TEXT("Centros de superficie alineados. Ambas formas conservan su orientación."));
    P.Parrafo(X+2.*AnModo+18,Y+61,An-2.*AnModo-20,Ayuda,10.5,FP::Gris,2);
    const double AY=Y+111.;
    P.Boton(X,AY,38,34,TEXT("−"),TEXT("zoom-"),false,15);
    P.Boton(X+43,AY,38,34,TEXT("+"),TEXT("zoom+"),false,15);
    P.Boton(X+88,AY,95,34,TEXT("Frontal"),TEXT("reiniciacam"),false,11);
    P.Boton(X+190,AY,95,34,TEXT("Lateral D"),TEXT("formas.lateral"),false,11);
    P.Boton(X+292,AY,100,34,TEXT("Posterior"),TEXT("formas.posterior"),false,11);
    P.Boton(X+400,AY,An-400.,34,M.Plano.Activa?TEXT("Cerrar sección"):TEXT("Sección transversal"),
            TEXT("formas.seccion"),M.Plano.Activa,11,FP::Azul);
    P.Txt(X,Y+149,TEXT("Arrastrá para girar  ·  rueda para acercar  ·  medidas de ancho, profundidad y altura"),9.5,FP::Gris,false,An,1);
}
static void LineaVolumen(FP& P,double X,double Y,double An,const FString& Nombre,double Valor,double Maximo,uint32 Color)
{
    P.Txt(X,Y,Nombre,11,Color,true,An-124.);
    P.Txt(X+An-122.,Y-1,Numero(Valor,3)+TEXT(" ml"),12,FP::Blanco,true,122.,2);
    P.Caja(X,Y+23.,An,4.,FP::Linea);
    P.Caja(X,Y+23.,An*FMath::Clamp(Valor/Maximo,0.,1.),4.,Color);
}
static void Metricas(FP& P,const FMesa& M,const FPar& F,double X,double An)
{
    const double Mayor=FMath::Max3(F.AtlasMl,F.MallaMl,F.MascaraMl);
    P.Txt(X,188,TEXT("VOLÚMENES ORIGINALES"),10,FP::Tenue,true,An);
    LineaVolumen(P,X,213,An,TEXT("Atlas genérico"),F.AtlasMl,Mayor,TintaAtlas);
    LineaVolumen(P,X,254,An,TEXT("Malla de TC"),F.MallaMl,Mayor,TintaTC);
    LineaVolumen(P,X,295,An,TEXT("Máscara de TC"),F.MascaraMl,Mayor,FP::Azul);
    P.Txt(X,335,TEXT("Atlas frente a la máscara de TC"),11,FP::Gris,false,An-96.);
    const FString Dif=(F.Diferencia>0.?FString(TEXT("+")):FString())+Numero(F.Diferencia)+TEXT(" %");
    P.Txt(X+An-94.,333,Dif,13,FP::Blanco,true,94.,2);
    P.Caja(X,369,An,1.,FP::Linea);
    P.Txt(X,383,TEXT("DISTANCIA ENTRE LAS DOS MALLAS"),10,FP::Tenue,true,An);
    P.Txt(X,405,M.Igual?TEXT("Atlas ajustado a igual volumen"):TEXT("Escala original de ambas mallas"),12,FP::Blanco,true,An);
    const double Mitad=(An-10.)*.5;
    const int32 R=M.Igual?1:0;
    for(int32 K=0;K<2;++K){
        const double U=X+K*(Mitad+10.);
        P.Caja(U,437,Mitad,68,FP::Tarjeta);
        P.Txt(U+12,445,K==0?TEXT("Distancia media"):TEXT("Percentil 95"),10,FP::Gris,false,Mitad-24.);
        P.Txt(U+12,465,Numero(K==0?F.Media[R]:F.P95[R])+TEXT(" mm"),16,FP::Blanco,true,Mitad-24.);
    }
    P.Parrafo(X,515,An,TEXT("Se mide en ambos sentidos. Se muestra la media de los dos promedios y el mayor percentil 95."),10.5,FP::Gris,3);
    P.Caja(X,583,An,1,FP::Linea);
    P.Txt(X,596,TEXT("FIDELIDAD   /   MISMA TC"),10,FP::Menta,true,An);
    P.Txt(X,622,TEXT("Coincidencia Dice"),11,FP::Blanco,false,An-132.);
    P.Txt(X+An-128.,620,Numero(F.Dice,7),12,FP::Blanco,true,128.,2);
    P.Txt(X,648,TEXT("P95 a triángulos"),11,FP::Blanco,false,An-130.);
    P.Txt(X+An-128.,646,Numero(F.P95TC,4)+TEXT(" mm"),12,FP::Blanco,true,128.,2);
    P.Parrafo(X,676,An,TEXT("La malla de TC se compara con su propia máscara. Aquí se mide a triángulos. En Cortes TC se mide a vértices."),10.5,FP::Gris,3);
}
static void Lectura(FP& P,double X,double An)
{
    const TCHAR* Titulos[]={
        TEXT("DOS ORÍGENES"),
        TEXT("QUÉ SE MUEVE"),
        TEXT("DISTANCIA ENTRE FORMAS"),
        TEXT("FIDELIDAD DEL MISMO ESTUDIO"),
        TEXT("LÍMITES DE LA COMPARACIÓN")
    };
    const TCHAR* Textos[]={
        TEXT("El atlas es una referencia genérica. La máscara identifica los vóxeles de una sola TC. De esa máscara se deriva la malla que ves en verde."),
        TEXT("Al centrar se pondera cada triángulo por su área. Igualar volumen cambia por igual los tres ejes del atlas. La TC queda fija. La regla corresponde al plano central."),
        TEXT("Desde cada superficie se mide al triángulo más cercano de la otra. En ambos sentidos, al menos el 95 % de las distancias queda por debajo del mayor percentil 95 o lo iguala."),
        TEXT("Dice mide cuánto coinciden los vóxeles. Uno indica coincidencia completa en la retícula. El segundo percentil compara la malla de TC con la superficie de su máscara."),
        TEXT("Las barras muestran volúmenes originales por pieza y no se suman. Las medidas dependen de los límites de la estructura y de la postura. No permiten diagnosticar.")
    };
    for(int32 K=0;K<5;++K){
        const double Y=185.+K*111.;
        P.Txt(X,Y,Titulos[K],10,FP::Menta,true,An);
        P.Parrafo(X,Y+21.,An,Textos[K],10.5,FP::Blanco,4);
    }
}

static FString NivelPlano(int32 Nivel)
{
    return TEXT("formas.z.")+FString::FromInt(Nivel);
}
static void Seccion(FP& P,const FMesa& M,double X,double An)
{
    const auto& Z=M.Plano;
    const auto& G=M.Geo;
    const FString Altura=(Z.Altura>0.?FString(TEXT("+")):FString())+Numero(Z.Altura,1)+TEXT(" mm");
    P.Txt(X,184,TEXT("PLANO AZUL   /   ALTURA RELATIVA"),10,FP::Azul,true,An-102.);
    P.Txt(X+An-100.,181,Altura,13,FP::Blanco,true,100.,2);
    const double Y=210.,H=293.,CX=X+An*.5,CY=Y+H*.5;
    P.Caja(X,Y,An,H,0x06111D);
    const double Escala=(FMath::Min(H,An)*.5-28.)/FMath::Max(.01,G.TopeXY);
    double Paso=.1;
    for(int32 K=0;K<7&&10.*Paso*Escala<=53.;++K)Paso*=10.;
    if(5.*Paso*Escala<=53.)Paso*=5.;
    else if(2.*Paso*Escala<=53.)Paso*=2.;
    const double Alt=Escala*Paso;
    const int32 NX=FMath::FloorToInt((An*.5-16.)/Alt),NY=FMath::FloorToInt((H*.5-17.)/Alt);
    for(int32 J=-NX;J<=NX;++J)P.Linea2(CX+J*Alt,Y+16.,CX+J*Alt,Y+H-16.,J==0?0x38546A:0x152939,1.);
    for(int32 J=-NY;J<=NY;++J)P.Linea2(X+15.,CY+J*Alt,X+An-15.,CY+J*Alt,J==0?0x38546A:0x152939,1.);
    if(M.Capa!=ECapa::Tomografia)Z.Atlas.Dibujar2D(P,CX,CY,Escala,TintaAtlas);
    if(M.Capa!=ECapa::Atlas)Z.TC.Dibujar2D(P,CX,CY,Escala,TintaTC);
    P.Txt(CX-10.,Y+1.,TEXT("A"),10,FP::Gris,true,20.,1);
    P.Txt(CX-10.,Y+H-18.,TEXT("P"),10,FP::Gris,true,20.,1);
    P.Txt(X+1.,CY-9.,TEXT("D"),10,FP::Gris,true,14.,1);
    P.Txt(X+An-15.,CY-9.,TEXT("I"),10,FP::Gris,true,14.,1);
    P.Txt(X+9.,Y+H-19.,TEXT("Cuadrícula  ")+Numero(Paso,Paso<1.?1:0)+TEXT(" mm"),9,FP::Gris,false,An*.45);
    P.Txt(X,514,TEXT("ÁREA EN EL PLANO"),10,FP::Tenue,true,An*.38);
    P.Txt(X+An*.39,513,M.Igual?TEXT("Atlas ajustado"):TEXT("Atlas"),10,TintaAtlas,true,An*.32,1);
    P.Txt(X+An*.72,513,TEXT("TC"),10,TintaTC,true,An*.28,1);
    P.Txt(X,535,TEXT("Mallas centradas"),10,FP::Gris,false,An*.38);
    P.Txt(X+An*.39,533,Z.Atlas.Medida(),12,FP::Blanco,true,An*.32,1);
    P.Txt(X+An*.72,533,Z.TC.Medida(),12,FP::Blanco,true,An*.28,1);
    const double Salto=An/FMath::Max(1,G.Ultimo-G.Primero+1);
    P.Txt(X,565,TEXT("Inferior"),10,FP::Gris,false,90.);
    P.Txt(X+An-92.,565,TEXT("Superior"),10,FP::Gris,false,92.,2);
    P.Txt(X+90.,565,TEXT("Elegí una altura"),10,FP::Azul,true,An-180.,1);
    P.Caja(X,599,An,2,FP::Linea);
    for(int32 J=G.Primero;J<=G.Ultimo;++J){
        const double U=X+(J-G.Primero)*Salto;
        const bool Activo=Z.Nivel==J;
        const bool Hover=P.Cursor.X>=U&&P.Cursor.X<U+Salto&&P.Cursor.Y>=584.&&P.Cursor.Y<617.;
        const double Largo=Activo?26.:J==0?20.:12.;
        P.Caja(U+Salto*.5-(Activo?2.:1.),600.-Largo*.5,Activo?4.:2.,Largo,
               Activo?FP::Azul:Hover?FP::Blanco:J==0?FP::Gris:0x455F76);
        P.Hit(U,584.,Salto,33.,NivelPlano(J));
    }
    const double B=(An-12.)/3.;
    const FString PasoTexto=Numero(G.PasoZ,1)+TEXT(" mm");
    P.Boton(X,625,B,33,TEXT("− ")+PasoTexto,NivelPlano(Z.Nivel-1),false,11);
    P.Boton(X+B+6.,625,B,33,TEXT("Centro"),NivelPlano(0),Z.Nivel==0,11);
    P.Boton(X+2.*(B+6.),625,B,33,TEXT("+ ")+PasoTexto,NivelPlano(Z.Nivel+1),false,11);
    P.Parrafo(X,671.,An,TEXT("Se corta cada malla a la misma altura respecto de su centro de superficie. Los contornos son geométricos. El botón inferior abre la imagen de TC."),10.5,FP::Gris,3);
}
bool FEstado::Pintar(FP& Pintor)
{
    if(!Mesa||!Mesa->Visible||Mesa->LeyendoTC)return false;
    auto& P=Pintor;
    const auto& M=*Mesa;
    Selector(P,M);
    const auto* F=M.Par();
    const double AnDer=Derecha(P.W),Der=P.W-AnDer;
    const double X=Der+21.,An=AnDer-42.;
    const double Centro=Izquierda+18.,Espacio=Der-Izquierda-36.;
    P.Caja(Der,65,AnDer,P.H-65,FP::Fondo,.998f);
    P.Caja(Der,65,1,P.H-65,FP::Linea);
    const FString Volver=M.PanelAntes==TEXT("tc")?TEXT("Volver al corte"):
        M.PanelAntes==TEXT("piezas")?TEXT("Volver a la ficha"):
        M.PanelAntes==TEXT("buscar")?TEXT("Volver a buscar"):TEXT("Volver");
    P.Boton(X+An-148.,81.,148.,33.,TEXT("‹  ")+Volver,TEXT("formas.volver"),false,11);
    if(!F){
        P.Txt(X,88,TEXT("COMPARACIÓN"),11,FP::Menta,true,An-158.);
        P.Txt(Centro,P.H*.42,TEXT("No hay pares para esta búsqueda"),18,FP::Blanco,true,Espacio,1);
        P.Parrafo(Centro+30.,P.H*.42+45.,Espacio-60.,TEXT("Solo se listan piezas con una referencia identificada en la TC individual."),13,FP::Gris,2,true);
        P.Boton(Centro+Espacio*.5-101.,P.H*.42+115.,202.,37.,TEXT("Ver todas las piezas"),TEXT("formas.limpiar"),true,12);
        return true;
    }
    P.Txt(X,88,TEXT("PIEZA   /   ")+IdPieza(F->Id),11,FP::Menta,true,An-156.);
    P.Txt(X,117,F->Nombre,17,FP::Blanco,true,An);
    const bool Bloqueada=F->Excluida()||!M.Geo.Preparada;
    P.Txt(X,151,Bloqueada?TEXT("SIN SUPERPOSICIÓN"):
        F->Tipo==0?TEXT("COMPARACIÓN PRINCIPAL"):TEXT("COMPARACIÓN DESCRIPTIVA"),
        10,Bloqueada?FP::Oro:FP::Gris,true,An-(Bloqueada?0.:131.));
    if(Bloqueada){
        P.Caja(Centro,65,Espacio,P.H-65,FP::Fondo,.98f);
        const double Margen=FMath::Max(22.,(Espacio-560.)*.5);
        const double AnTexto=Espacio-2.*Margen;
        const double Y=P.H*.36;
        P.Txt(Centro+Margen,Y,TEXT("Por qué se excluye esta comparación"),18,FP::Oro,true,AnTexto,1);
        const FString Motivo=F->Excluida()?F->Nota:FString(TEXT("No se pudo verificar la pareja de mallas. Las formas permanecen separadas."));
        P.Parrafo(Centro+Margen,Y+61.,AnTexto,Motivo,14,FP::Blanco,4,true);
        if(P.A.TC.PorId.Contains(F->Clave))
            P.Boton(Centro+Espacio*.5-122.,Y+185.,244.,40.,TEXT("Ver la TC individual   ›"),TEXT("formas.tc"),true,12);
        P.Parrafo(X,204.,An,TEXT("La ficha conserva el acceso a los cortes de s0667. Se omiten las distancias entre las formas y el ajuste del atlas."),12,FP::Gris,4);
        return true;
    }
    Controles(P,M,Centro,Espacio);
    P.Boton(X+An-125.,145.,125.,29.,M.Explicacion||M.Plano.Activa?TEXT("Ver medidas"):TEXT("Cómo leerlas"),TEXT("formas.ayuda"),M.Explicacion,10);
    if(M.Plano.Activa)Seccion(P,M,X,An);
    else if(M.Explicacion)Lectura(P,X,An);
    else Metricas(P,M,*F,X,An);
    P.Caja(X,738.,An,1.,FP::Linea);
    P.Txt(X,750.,TEXT("PARA ESTA PIEZA"),10,FP::Oro,true,An);
    P.Parrafo(X,773.,An,F->Nota,11,FP::Blanco,3);
    P.Boton(X,P.H-59.,An,37.,TEXT("Ver cortes de la misma TC   ·   s0667   ›"),TEXT("formas.tc"),false,12,FP::Menta);
    return true;
}
} // namespace AstraFormas

