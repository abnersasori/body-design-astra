#include "AstraAtlas.h"
#include "Rendering/Texture2DResource.h"

// Dos secuencias y las etiquetas del mismo estudio de OpenNeuro, ds007045 v3.
// Guiones/resonancia_atlas.py verifica la afín y conserva los ejes LAS originales.
// X va de derecha a izquierda anatómica, Y hacia anterior y Z hacia superior.
namespace AstraRMCerebral
{
constexpr uint32 Agua = 0x7DEBDD;
constexpr uint32 Coral = 0xFF907E;
constexpr uint32 Oro = 0xFFCF72;
constexpr int32 Lado = 208;
constexpr int32 NX = 182;
constexpr int32 NY = 218;
constexpr int32 NXY = NX * NY;

struct FSuperficie
{
    TArray<FVector> V, N;
    TArray<int32> I;

    bool Leer(const TArray<uint8>& Bytes, int32& Inicio)
    {
        if (Bytes.Num()-Inicio < 8) return false;
        int32 Tam[2];
        FMemory::Memcpy(Tam,Bytes.GetData()+Inicio,8);
        Inicio += 8;
        const int32 NV=Tam[0], NT=Tam[1];
        if (NV<3 || NV>40000 || NT<1 || NT>60000 || Bytes.Num()-Inicio<12*(NV+NT)) return false;
        V.Reserve(NV);
        N.AddZeroed(NV);
        for (int32 j=0;j<NV;++j)
        {
            float P[3];
            FMemory::Memcpy(P,Bytes.GetData()+Inicio,12);
            Inicio+=12;
            if (!(P[0]>=0 && P[0]<NX && P[1]>=0 && P[1]<NY && P[2]>=0 && P[2]<182)) return false;
            V.Emplace(P[0],P[1],P[2]);
        }
        I.SetNumUninitialized(NT*3);
        FMemory::Memcpy(I.GetData(),Bytes.GetData()+Inicio,NT*12);
        Inicio+=NT*12;
        for (int32 k=0;k<I.Num();k+=3)
        {
            const int32 A=I[k],B=I[k+1],C=I[k+2];
            if (!V.IsValidIndex(A) || !V.IsValidIndex(B) || !V.IsValidIndex(C)) return false;
            const FVector Normal=(V[B]-V[A])^(V[C]-V[A]);
            N[A]+=Normal; N[B]+=Normal; N[C]+=Normal;
        }
        for (FVector& Normal:N)
            if (!Normal.Normalize()) Normal=FVector::UpVector;
        return true;
    }
};

struct FSerie
{
    TArray<uint8> Bin;
    FSuperficie Cerebro, Region, Ampliacion;
    int32 Desde=0, Hasta=0, Cuenta=0, Dilatada=0, Foco=0, Cero=0;
    bool Valida=false;

    FSerie()
    {
        if (!FFileHelper::LoadFileToArray(Bin,*AstraDatos::Ruta(TEXT("rm/resonancia.bin"))) || Bin.Num()<40) return;
        int32 Cab[10];
        FMemory::Memcpy(Cab,Bin.GetData(),40);
        if (Cab[0]!=0x41524D31 || Cab[1]!=NX || Cab[2]!=NY || Cab[3]!=182) return;
        Desde=Cab[4]; Hasta=Cab[5]; Cuenta=Cab[6]; Dilatada=Cab[7]; Foco=Cab[8]; Cero=Cab[9];
        if (Desde!=9 || Hasta!=153 || Cuenta!=76549 || Dilatada!=86525 || Foco!=95 || Cero!=72) return;
        int32 Pos=40+3*NXY*(Hasta-Desde+1);
        Valida=Cerebro.Leer(Bin,Pos) && Region.Leer(Bin,Pos) && Ampliacion.Leer(Bin,Pos) && Pos==Bin.Num();
    }
    const uint8* Corte(int32 Z) const { return Bin.GetData()+40+3*NXY*(Z-Desde); }
};

// Posiciones compartidas por el plano en 3D, el panel 2D y los indicadores.
// La primera frase de la segunda escena conserva el contraste y el nivel de la anterior.
static int32 Nivel(const FAstraDibujo& Mundo,const FSerie& Serie,int32 Manual,bool Prueba)
{
    if (Manual>=0)
        return Serie.Desde+FMath::RoundToInt((Serie.Hasta-Serie.Desde)*FMath::Clamp(Manual,0,100)*.01);
    static constexpr int32 Viaje[]={95,84,63,42,83,100,110,95,95,67,104,95};
    static constexpr int32 Ensayo[]={95,95,95,112,82,95,70,95,95,95,95,95};
    const int32 K=FMath::Clamp(Mundo.Frase,0,10);
    const int32* Ruta=Prueba?Ensayo:Viaje;
    const double F=FMath::Clamp(Mundo.Fase,0.,1.);
    return FMath::RoundToInt(Ruta[K]+(Ruta[K+1]-Ruta[K])*F*F*(3.-2.*F));
}

// El tercer octeto conserva por separado la marca original, el halo del
// ensayo digital y el borde de cuatro vecinos de la marca en este corte.
static FColor Pixel(uint8 Gris,uint8 Marca,bool Pintar,bool Ensayo)
{
    if (Pintar)
    {
        if (Ensayo && (Marca & 2)) return FColor(255,211,96);
        if (Marca & 4) return FColor(255,138,115);
        if (Marca & 1) return FColor(uint8(Gris*3/4+63),uint8(Gris*3/4+14),uint8(Gris*3/4+12));
    }
    return FColor(Gris,Gris,Gris);
}

static void Textura(FAstraAtlas& Atlas,const uint8* Plano,int32 Altura,bool Flair,bool Ensayo)
{
    const TCHAR* Estado=Atlas.MascaraRM?(Ensayo?TEXT("Borde ampliado"):TEXT("Máscara")):TEXT("Señal");
    const FString Leyenda=FString::Printf(TEXT("%s   ·   z %d mm   ·   %s"),
        Flair?TEXT("FLAIR"):TEXT("T1 + C"),Altura,Estado);
    if (Atlas.TexturaRM.IsValid() && Leyenda==Atlas.LeyendaRM) return;
    if (!Atlas.TexturaRM.IsValid())
    {
        Atlas.TexturaRM.Reset(UTexture2D::CreateTransient(Lado,Lado,PF_B8G8R8A8));
        if (!Atlas.TexturaRM.IsValid()) return;
        Atlas.TexturaRM->NeverStream=true;
        Atlas.TexturaRM->SRGB=true;
    }
    TArray<FColor> Pixels;
    Pixels.Init(FColor::Black,Lado*Lado);
    // No se estira la matriz. Solo se recorta el fondo negro y se añaden márgenes.
    for (int32 Fila=0;Fila<Lado;++Fila)
    {
        const uint8* F=Plano+(NY/2+Lado/2-1-Fila)*NX*3;
        for (int32 X=0;X<NX;++X)
        {
            const uint8* V=F+3*X;
            Pixels[Fila*Lado+X+(Lado-NX)/2]=Pixel(V[Flair?1:0],V[2],Atlas.MascaraRM,Ensayo);
        }
    }
    const FColor Tinta(145,232,218);
    auto Trazo=[&](int32 X,int32 Y,int32 W,int32 H)
    {
        for (int32 j=Y;j<Y+H;++j)
            for (int32 i=X;i<X+W;++i) Pixels[j*Lado+i]=Tinta;
    };
    // D e I corresponden a la persona. Una unidad horizontal equivale a un milímetro.
    Trazo(7,99,2,11); Trazo(9,99,4,2); Trazo(9,108,4,2); Trazo(13,101,2,7);
    Trazo(193,99,8,2); Trazo(193,108,8,2); Trazo(196,101,2,7);
    Trazo(10,195,21,2); Trazo(10,192,1,8); Trazo(30,192,1,8);
    // Escala de 20 mm, rotulada en el mismo plano de la imagen.
    Trazo(36,192,6,1); Trazo(41,193,1,3); Trazo(36,196,6,1); Trazo(36,197,1,3); Trazo(36,200,6,1);
    Trazo(44,192,6,1); Trazo(44,200,6,1); Trazo(44,193,1,7); Trazo(49,193,1,7);
    for (int32 X:{54,63})
    {
        Trazo(X,195,7,1); Trazo(X,195,1,6); Trazo(X+3,195,1,6); Trazo(X+6,195,1,6);
    }
    auto& Datos=Atlas.TexturaRM->GetPlatformData()->Mips[0].BulkData;
    void* Destino=Datos.Lock(LOCK_READ_WRITE);
    FMemory::Memcpy(Destino,Pixels.GetData(),Pixels.Num()*sizeof(FColor));
    Datos.Unlock();
    Atlas.TexturaRM->UpdateResource();
    Atlas.PincelRM.SetResourceObject(Atlas.TexturaRM.Get());
    Atlas.PincelRM.DrawAs=ESlateBrushDrawType::Image;
    Atlas.LeyendaRM=Leyenda;
}

struct FPosicion
{
    FRotator Ang;
    FQuat Q;
    FVector Delta;
    double S;
    FPosicion(double T,bool Prueba)
    {
        const double Peso=Prueba?FMath::Square(FMath::Sin(UE_DOUBLE_PI*T)):0.;
        Ang=FRotator(0.,-12.+18.*FMath::Sin(T*UE_DOUBLE_PI),-31.-8.*Peso);
        Q=Ang.Quaternion();
        S=.0545+.009*Peso;
        const FVector Centro(90.+13.*Peso,110.,84.+3.*Peso);
        Delta=FVector(-4.15,0.,.35)-Q.RotateVector(Centro*S);
    }
    FVector En(const FVector& P) const {return Delta+Q.RotateVector(P*S);}
};

// Recorta el volumen en el plano móvil de la resonancia. La sección de la
// envolvente se obtiene de los triángulos que atraviesan la altura seleccionada.
static FVector Envoltura(FAstraDibujo& Mundo,const FSuperficie& M,const FPosicion& P,
                         int32 Z,bool Transparente)
{
    auto& Opaca=Mundo.Piel[0];
    auto& Velo=Mundo.Piel[1];
    const int32 B=Opaca.V.Num(), D=Velo.V.Num();
    const FColor Solido=AstraColor(0xB6CFE2).ToFColor(false);
    const FColor Vidrio=AstraColor(0x6692AD).ToFColor(false);
    const FColor Borde=AstraColor(Agua).ToFColor(false);
    const FVector Alto=P.Q.RotateVector(FVector(0.,0.,P.S*.76));
    for (int32 i=0;i<M.V.Num();++i)
    {
        const FVector Loc=P.En(M.V[i]), Normal=P.Q.RotateVector(M.N[i]);
        if (!Transparente) Opaca.Vertice(Loc,Normal,Solido);
        Velo.Vertice(Loc,Normal,Vidrio);
    }
    FVector Marca(1.e6,0.,0.);
    for (int32 j=0;j<M.I.Num();j+=3)
    {
        const int32* Ind=M.I.GetData()+j;
        const int32 a=Ind[0],b=Ind[1],c=Ind[2];
        const int32 Suben=int32(M.V[a].Z>=Z)+int32(M.V[b].Z>=Z)+int32(M.V[c].Z>=Z);
        if (Transparente || Suben==0) Velo.Cara(D+a,D+b,D+c);
        if (!Transparente && Suben==3) Opaca.Cara(B+a,B+b,B+c);
        if (Suben==0 || Suben==3) continue;
        FVector Corte[2];
        int32 Pol[4]{},Resto[4]{},NumPol=0,NumResto=0,NC=0;
        for (int32 k=0;k<3;++k)
        {
            const int32 I=Ind[k],J=Ind[(k+1)%3];
            const bool Dentro=M.V[I].Z>=Z;
            if (!Transparente)
            {
                if (Dentro) Pol[NumPol++]=B+I;
                else Resto[NumResto++]=D+I;
            }
            if (Dentro==(M.V[J].Z>=Z)) continue;
            const double Peso=(Z-M.V[I].Z)/(M.V[J].Z-M.V[I].Z);
            const FVector V=P.En(FMath::Lerp(M.V[I],M.V[J],Peso));
            Corte[NC++]=V;
            if (V.X<Marca.X) Marca=V;
            if (!Transparente)
            {
                const FVector Normal=P.Q.RotateVector(FMath::Lerp(M.N[I],M.N[J],Peso).GetSafeNormal());
                Pol[NumPol++]=Opaca.V.Num(); Resto[NumResto++]=Velo.V.Num();
                Opaca.Vertice(V,Normal,Solido); Velo.Vertice(V,Normal,Vidrio);
            }
        }
        for (int32 k=2;k<NumPol;++k) Opaca.Cara(Pol[0],Pol[k-1],Pol[k]);
        for (int32 k=2;k<NumResto;++k) Velo.Cara(Resto[0],Resto[k-1],Resto[k]);
        if (NC==2)
        {
            const int32 Ini=Opaca.V.Num();
            const FVector Normal=(Corte[1]-Corte[0])^Alto;
            const FVector N=Normal.GetSafeNormal();
            Opaca.Vertice(Corte[0]-Alto,N,Borde); Opaca.Vertice(Corte[1]-Alto,N,Borde);
            Opaca.Vertice(Corte[1]+Alto,N,Borde); Opaca.Vertice(Corte[0]+Alto,N,Borde);
            Opaca.Cara(Ini,Ini+1,Ini+2); Opaca.Cara(Ini,Ini+2,Ini+3);
        }
    }
    return Marca.X<1.e5?Marca:P.En(FVector(90.,110.,Z));
}

// La superficie del corte usa la luminancia real de cada muestra. En la vista
// de la región completa se hace translúcida y se muestrea cada dos milímetros.
static void Plano3D(FAstraDibujo& Mundo,const FPosicion& P,const uint8* Plano,
                    int32 Z,bool Flair,bool VerMascara,bool Ensayo,int32 Paso)
{
    // La segunda pasada añade luz a la cara inferior, que queda en sombra al
    // mirar desde los pies. Separa las superficies una décima de vóxel.
    auto& G=Mundo.Piel[Paso>1?1:0];
    const FVector O=P.En(FVector(0.,0.,double(Z)-(Paso==3?.1:0.)));
    const FVector X=P.Q.RotateVector(FVector(P.S,0.,0.));
    const FVector Y=P.Q.RotateVector(FVector(0.,P.S,0.));
    const FVector N=P.Q.RotateVector(FVector(0.,0.,-1.));
    int32 Fila[2][NX]{};
    for (int32 y=0;y<NY;y+=Paso)
    {
        const int32 T=(y/Paso)&1;
        int32* Actual=Fila[T];
        const int32* Previa=Fila[1-T];
        const FVector Base=O+Y*y;
        for (int32 x=0;x<NX;x+=Paso)
        {
            const uint8* V=Plano+3*(x+NX*y);
            Actual[x]=INDEX_NONE;
            if (!V[0]) continue;
            Actual[x]=G.V.Num();
            const FColor Color=Pixel(V[Flair?1:0],V[2],VerMascara,Ensayo);
            G.Vertice(Base+X*x,N,Color);
            if (x==0 || y==0) continue;
            const int32 A=Previa[x-Paso],B=Previa[x],C=Actual[x],D=Actual[x-Paso];
            if (A!=INDEX_NONE && B!=INDEX_NONE) G.Cara(A,C,B);
            if (A!=INDEX_NONE && D!=INDEX_NONE) G.Cara(A,D,C);
            if (A==INDEX_NONE && B!=INDEX_NONE && D!=INDEX_NONE) G.Cara(B,D,C);
        }
    }
}

static FString Ml(int32 Cuenta)
{
    return FString::Printf(TEXT("%.3f ml"),Cuenta*.001).Replace(TEXT("."),TEXT(","));
}
}

void FAstraAtlas::Resonancia()
{
    using namespace AstraRMCerebral;
    static const AstraRMCerebral::FSerie Datos;
    if (!Datos.Valida)
    {
        E.Dato(TEXT("Resonancia"),TEXT("Faltan datos válidos"),Coral);
        return;
    }
    const bool Prueba=E.Id==TEXT("rm_mascara");
    const bool Flair=Prueba && E.Frase>=1;
    const bool Ensayo=Prueba && E.Frase>=7 && E.Frase<=9;
    const bool Entera=Prueba && MascaraRM && E.Frase>=3;
    const int32 Z=Nivel(E,Datos,CorteRM,Prueba);
    const uint8* Plano=Datos.Corte(Z);
    Textura(*this,Plano,Z-Datos.Cero,Flair,Ensayo);

    const FPosicion P(E.U,Prueba);
    const FVector Marca=Envoltura(E,Datos.Cerebro,P,Z,Entera);
    Plano3D(E,P,Plano,Z,Flair,MascaraRM,Ensayo,Entera?2:1);
    if (!Entera) Plano3D(E,P,Plano,Z,Flair,MascaraRM,Ensayo,3);
    if (Entera)
    {
        const auto& M=Datos.Region;
        E.Superficie(M.V,M.N,M.I,0xFF7768,P.Delta,FVector(P.S),P.Ang);
        if (Ensayo)
        {
            const auto& D=Datos.Ampliacion;
            E.Capa=1;
            E.Superficie(D.V,D.N,D.I,0xFFBF4D,P.Delta,FVector(P.S),P.Ang);
            E.Capa=0;
        }
    }

    E.Rotulo(Marca,TEXT("Plano axial"),-1,4.05,Agua);
    if (Entera)
    {
        // El conector debe terminar en la superficie visible, incluso al añadir la capa.
        const auto& Puntos=Ensayo?Datos.Ampliacion.V:Datos.Region.V;
        FVector Ancla=P.En(Puntos[0]);
        for (const FVector& V:Puntos)
        {
            const FVector Lugar=P.En(V);
            if (Lugar.Y>Ancla.Y) Ancla=Lugar;
        }
        E.Rotulo(Ancla,Ensayo?TEXT("Capa añadida"):TEXT("Región marcada"),
                 -1,-4.3,Ensayo?Oro:Coral);
    }
    if (Prueba && MascaraRM && E.Frase>=6)
    {
        E.Dato(TEXT("Máscara en MNI152"),Ml(Datos.Cuenta),Coral);
        if (Ensayo)
        {
            E.Dato(TEXT("Borde ampliado"),Ml(Datos.Dilatada),Oro);
            E.Dato(TEXT("Variación del volumen"),FString::Printf(TEXT("+%.2f %%"),
                100.*(Datos.Dilatada-Datos.Cuenta)/Datos.Cuenta).Replace(TEXT("."),TEXT(",")),Oro);
        }
        else
        {
            E.Dato(TEXT("Vóxeles marcados"),FString::FromInt(Datos.Cuenta));
            E.Dato(TEXT("Volumen por vóxel"),TEXT("1 mm³"));
        }
    }
    else
    {
        E.Dato(TEXT("Secuencia de resonancia"),Flair?TEXT("FLAIR"):TEXT("T1 con contraste"));
        E.Dato(TEXT("Espaciado en MNI152"),TEXT("1 × 1 × 1 mm"));
        if (MascaraRM)
        {
            int32 Area=0;
            for (int32 j=0;j<NXY;++j) Area+=(Plano[j*3+2]&1);
            E.Dato(TEXT("Área marcada en el corte"),FString::Printf(TEXT("%d mm²"),Area),Coral);
        }
        else
            E.Dato(TEXT("Vista desde los pies"),TEXT("D = derecha   /   I = izquierda"));
    }
}

