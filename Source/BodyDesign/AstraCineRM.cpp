#include "AstraCineRM.h"
#include "AstraPantalla.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "RHITypes.h"

// Schilling, Uecker y Unterberg-Buchwald. Cine CMR, Zenodo 10639392, CC BY 4.0.
// Procesado, convención de ejes, citas y derivación en Datos/Astra/cineRM/LICENCIA.txt.
// Misma adquisición de eje corto en ambas ventanas. El cine local recorre las
// fases almacenadas. No utiliza el reloj del modelo ni interpola los contornos.
namespace AstraCineRM
{
    constexpr int32 Ancho=128, Alto=128, Niveles=24, Fases=25, Lado=5;
    constexpr int32 Guarda=1, PasoX=Ancho+2*Guarda, PasoY=Alto+2*Guarda;
    constexpr int32 TexX=PasoX*Lado, TexY=PasoY*Lado;
    constexpr uint32 FD=0x70E4CC, FS=0xF8BD79, Pared=0xA4BAFF,
                     Texto=0xF1F6FB, Suave=0xAFC4D7, Fondo=0x07121D,
                     Panel=0x0F1E2C, Oscuro=0x050B11, Linea=0x2A4153, Foco=0x183345;
    static_assert(Lado*Lado==Fases && sizeof(double)==8 && sizeof(int32)==4);

    FString Decimal(double X,int32 Cifras=1)
    {
        return FString::Printf(TEXT("%.*f"),Cifras,X).Replace(TEXT("."),TEXT(","));
    }
    FString Numero(int32 X){return FString::Printf(TEXT("%02d"),X);}
    using Poligono=TArray<FVector2D>;

    struct FContorno
    {
        Poligono Interno,Externo;
        int32 Pixeles=0;
    };
    struct FCorte
    {
        FContorno Instante[2];
        int32 Inicio=0,Longitud=0;
    };
    struct FBloque
    {
        FUpdateTextureRegion2D Zona{0,0,0,0,TexX,TexY};
        TArray<uint8> BGRA;
    };
    struct FLector
    {
        const TArray<uint8>& Datos;
        int32 Pos=0;
        bool Cabe(int32 N)const{return N>=0 && Pos>=0 && Pos<=Datos.Num()-N;}
        bool Leer(void* Destino,int32 N)
        {
            if(!Cabe(N))return false;
            FMemory::Memcpy(Destino,Datos.GetData()+Pos,N);
            Pos+=N;
            return true;
        }
        bool Puntos(Poligono& Pol,int32 N)
        {
            if(N==0)return true;
            if(N<3 || N>2048 || !Cabe(16*N))return false;
            Pol.Reserve(N);
            for(int32 I=0;I<N;++I)
            {
                double XY[2];
                if(!Leer(XY,16) || !FMath::IsFinite(XY[0]) || !FMath::IsFinite(XY[1]) ||
                   XY[0]<=0. || XY[0]>=Ancho || XY[1]<=0. || XY[1]>=Alto)return false;
                Pol.Emplace(XY[0],XY[1]);
            }
            return true;
        }
    };
    // Barrido independiente del conversor. Intersecciones en cada fila de
    // centros de píxel. Un vértice compartido solo se cuenta una vez.
    int32 Contar(const Poligono& Borde)
    {
        if(Borde.Num()<3)return 0;
        int32 N=0;
        TArray<double,TInlineAllocator<16>> Cruces;
        for(int32 Fila=0;Fila<Alto;++Fila)
        {
            Cruces.Reset();
            const double Y=Fila+.5;
            FVector2D B=Borde.Last();
            for(const FVector2D& A:Borde)
            {
                if((B.Y>Y)!=(A.Y>Y))
                    Cruces.Add(B.X+(Y-B.Y)*(A.X-B.X)/(A.Y-B.Y));
                B=A;
            }
            if((Cruces.Num()&1)!=0)return -1;
            Cruces.Sort();
            for(int32 I=0;I<Cruces.Num();I+=2)
                N+=FMath::CeilToInt32(Cruces[I+1]-.5)-FMath::CeilToInt32(Cruces[I]-.5);
        }
        return N;
    }

    struct FRegistro
    {
        FCorte Cortes[Niveles];
        int32 Marco[2]={},NumAros[2]={};
        double Dx=0.,Dy=0.,Espesor=0.,Hueco=0.,Vol[2]={},AreaMax=0.;
        TArray<uint8> Datos;
        double Paso()const{return Espesor+Hueco;}
        double Area(int32 Z,int32 J)const{return Cortes[Z].Instante[J].Pixeles*Dx*Dy;}
        double Aporte(int32 Z,int32 J)const{return Area(Z,J)*Paso()/1000.;}
        double Eyectado()const{return Vol[0]-Vol[1];}
        double Fraccion()const{return 100.*Eyectado()/Vol[0];}
        bool Leer()
        {
            const FString Ruta=AstraDatos::Ruta(TEXT("cineRM/ventriculo.astra"));
            const int64 Tam=IFileManager::Get().FileSize(*Ruta);
            if(Tam<68 || Tam>24*1024*1024 || !FFileHelper::LoadFileToArray(Datos,*Ruta))return false;
            FLector L{Datos,0};
            int32 C[9];
            double G[4];
            if(!L.Leer(C,36) || !L.Leer(G,32) || C[0]!=0x314D5643 ||
                C[1]!=Ancho || C[2]!=Alto || C[3]!=Niveles || C[4]!=Fases ||
                C[5]<0 || C[5]>=Fases || C[6]<0 || C[6]>=Fases || C[5]==C[6] ||
                C[7]!=12 || C[8]!=70)return false;
            for(double V:G)if(!FMath::IsFinite(V))return false;
            if(FMath::Abs(G[0]-1.328125)>2.e-6 || FMath::Abs(G[1]-1.328125)>2.e-6 ||
               FMath::Abs(G[2]-6.)>2.e-6 || FMath::Abs(G[3]-.6)>2.e-6)return false;
            Dx=G[0]; Dy=G[1]; Espesor=G[2]; Hueco=G[3]; Marco[0]=C[5]; Marco[1]=C[6];
            for(int32 Z=0;Z<Niveles;++Z)
            {
                FCorte& K=Cortes[Z];
                for(int32 J=0;J<2;++J)
                {
                    FContorno& M=K.Instante[J];
                    int32 Info[3];
                    if(!L.Leer(Info,12) || !L.Puntos(M.Interno,Info[1]) ||
                       !L.Puntos(M.Externo,Info[2]))return false;
                    M.Pixeles=Contar(M.Interno);
                    if(M.Pixeles<0 || M.Pixeles!=Info[0] || (M.Pixeles==0)!=M.Interno.IsEmpty())return false;
                    if(M.Pixeles>0)++NumAros[J];
                    Vol[J]+=Aporte(Z,J);
                    AreaMax=FMath::Max(AreaMax,Area(Z,J));
                }
                if(!L.Leer(&K.Longitud,4) || K.Longitud<32 || K.Longitud>Ancho*Alto*Fases+65536 ||
                   !L.Cabe(K.Longitud))return false;
                K.Inicio=L.Pos;
                L.Pos+=K.Longitud;
            }
            // Comprobación con la tabla S5 (vol. 14, cine). No se emplean los
            // valores de la tabla para dibujar ni calcular los resultados.
            return L.Pos==Datos.Num() && Vol[0]>Vol[1] && Vol[1]>0. &&
                   FMath::RoundToInt32(10.*Vol[0])==1343 &&
                   FMath::RoundToInt32(10.*Vol[1])==535 &&
                   FMath::RoundToInt32(10.*Fraccion())==602;
        }
    };

    struct FImagen
    {
        TStrongObjectPtr<UTexture2D> Textura;
        FSlateBrush Ficha[Fases];
        bool Cargar(const FRegistro& R,int32 Corte)
        {
            if(Corte<0 || Corte>=Niveles)return false;
            const FCorte& D=R.Cortes[Corte];
            TArray<uint8> Gris;
            Gris.SetNumUninitialized(Ancho*Alto*Fases);
            if(!FCompression::UncompressMemory(NAME_Zlib,Gris.GetData(),Gris.Num(),
                R.Datos.GetData()+D.Inicio,D.Longitud))return false;
            // Una textura para las 25 fases. Los bordes duplicados evitan que el
            // filtrado lineal mezcle el extremo de una fase con la vecina.
            auto Bloque=MakeShared<FBloque,ESPMode::ThreadSafe>();
            Bloque->BGRA.SetNumUninitialized(TexX*TexY*4);
            for(int32 F=0;F<Fases;++F)
            {
                const int32 Iz=(F%Lado)*PasoX, Arr=(F/Lado)*PasoY;
                for(int32 Y=0;Y<PasoY;++Y)
                {
                    const uint8* Src=Gris.GetData()+(F*Alto+FMath::Clamp(Y-Guarda,0,Alto-1))*Ancho;
                    uint8* Dst=Bloque->BGRA.GetData()+((Arr+Y)*TexX+Iz)*4;
                    for(int32 X=0;X<PasoX;++X,Dst+=4)
                    {
                        const uint8 V=Src[FMath::Clamp(X-Guarda,0,Ancho-1)];
                        Dst[0]=V;Dst[1]=V;Dst[2]=V;Dst[3]=255;
                    }
                }
            }
            UTexture2D* T=Textura.Get();
            if(T && T->GetResource())
            {
                T->UpdateTextureRegions(0,1,&Bloque->Zona,TexX*4,4,Bloque->BGRA.GetData(),
                    [Bloque](uint8*,const FUpdateTextureRegion2D*){(void)Bloque;});
                return true;
            }
            T=UTexture2D::CreateTransient(TexX,TexY,PF_B8G8R8A8,NAME_None,
                TConstArrayView64<uint8>(Bloque->BGRA.GetData(),Bloque->BGRA.Num()));
            if(!T)return false;
            Textura.Reset(T);
            T->SRGB=true;
            T->NeverStream=true;
            T->UpdateResource();
            for(int32 F=0;F<Fases;++F)
            {
                const int32 X=(F%Lado)*PasoX+Guarda,Y=(F/Lado)*PasoY+Guarda;
                FSlateBrush& B=Ficha[F];
                B.SetResourceObject(T);
                B.DrawAs=ESlateBrushDrawType::Image;
                B.SetUVRegion(FBox2f(FVector2f(float(X)/TexX,float(Y)/TexY),
                                     FVector2f(float(X+Ancho)/TexX,float(Y+Alto)/TexY)));
            }
            return true;
        }
    };
}

struct FAstraCineRM
{
    AstraCineRM::FRegistro Datos;
    AstraCineRM::FImagen Imagen;
    int32 Nivel=10,TiempoBase=0,Tab=0,Giro=0;
    double Fijo=-1.;
    double Inicio=0.,CopiadoHasta=0.;
    bool Valido=false,Contornos=true,Exterior=false,Ampliado=false,EnCine=false,Reproduce=false;
    void UsarReloj(double Nuevo)
    {
        // La guía usa segundos del relato y la exploración libre, de la plataforma.
        // Cambiar el origen una sola vez sin redondear a un cuadro de la secuencia.
        if(EnCine&&Reproduce&&((Fijo>=0.)!=(Nuevo>=0.))){
            const double Ahora=FPlatformTime::Seconds();
            const double Antes=Fijo>=0.?Fijo:Ahora;
            const double Despues=Nuevo>=0.?Nuevo:Ahora;
            Inicio=Despues-FMath::Max(0.,Antes-Inicio);
        }
        Fijo=Nuevo;
    }
    int32 Fase()const
    {
        if(!EnCine)return Datos.Marco[1];
        if(!Reproduce)return TiempoBase;
        const double T=FMath::Max(0.,(Fijo>=0.?Fijo:FPlatformTime::Seconds())-Inicio);
        const int32 Avance=FMath::FloorToInt32(FMath::Fmod(T*6.,double(AstraCineRM::Fases)));
        return (TiempoBase+Avance)%AstraCineRM::Fases;
    }
    void Mostrar(int32 F,bool Corre)
    {
        TiempoBase=(F+AstraCineRM::Fases)%AstraCineRM::Fases;
        Inicio=Fijo>=0.?Fijo:FPlatformTime::Seconds();
        EnCine=true;
        Reproduce=Corre;
    }
    void Corte(int32 Z)
    {
        Z=FMath::Clamp(Z,0,AstraCineRM::Niveles-1);
        if(Valido && Nivel==Z)return;
        Valido=Imagen.Cargar(Datos,Z);
        if(Valido)Nivel=Z;
    }
};

namespace AstraCineRM
{
    void Abrir(FAstraAtlas& Atlas)
    {
        Atlas.CineRM=MakeShared<FAstraCineRM>();
        FAstraCineRM& M=*Atlas.CineRM;M.UsarReloj(Atlas.RelojMesa);
        if(M.Datos.Leer())M.Corte(M.Nivel);
    }

#if !UE_BUILD_SHIPPING
    int32 FaseDePrueba(FAstraAtlas& Atlas)
    {
        if(!Atlas.CineRM||!Atlas.CineRM->Valido||!Atlas.CineRM->EnCine)return INDEX_NONE;
        Atlas.CineRM->UsarReloj(Atlas.RelojMesa);
        return Atlas.CineRM->Fase();
    }
#endif

    bool Tocar(FAstraAtlas& Atlas,const FString& Codigo,double Frac)
    {
        if(Atlas.Panel!=TEXT("lupa_cardio") || !Codigo.StartsWith(TEXT("lcrm_")))return false;
        if(!Atlas.CineRM || !Atlas.CineRM->Valido)return true;
        FAstraCineRM& M=*Atlas.CineRM;M.UsarReloj(Atlas.RelojMesa);
        const double U=FMath::IsFinite(Frac)?FMath::Clamp(Frac,0.,1.):0.;
        if(Codigo==TEXT("lcrm_nivel"))M.Corte(FMath::FloorToInt32(U*Niveles));
        else if(Codigo==TEXT("lcrm_previo"))M.Corte(M.Nivel-1);
        else if(Codigo==TEXT("lcrm_siguiente"))M.Corte(M.Nivel+1);
        else if(Codigo==TEXT("lcrm_centro"))M.Corte(10);
        else if(Codigo==TEXT("lcrm_contorno"))
        {
            M.Contornos=!M.Contornos;
            if(!M.Contornos)M.Exterior=false;
        }
        else if(Codigo==TEXT("lcrm_pared"))
        {
            M.Exterior=!M.Exterior;
            if(M.Exterior)M.Contornos=true;
        }
        else if(Codigo==TEXT("lcrm_zoom"))M.Ampliado=!M.Ampliado;
        else if(Codigo==TEXT("lcrm_cine"))
        {
            if(!M.EnCine)M.Mostrar(M.Datos.Marco[0],true);
            else {M.EnCine=false;M.Reproduce=false;}
        }
        else if(Codigo==TEXT("lcrm_play"))M.Mostrar(M.Fase(),!M.Reproduce);
        else if(Codigo==TEXT("lcrm_tiempo"))M.Mostrar(FMath::Min(Fases-1,FMath::FloorToInt32(U*Fases)),false);
        else if(Codigo==TEXT("lcrm_menos"))M.Mostrar(M.Fase()-1,false);
        else if(Codigo==TEXT("lcrm_mas"))M.Mostrar(M.Fase()+1,false);
        else if(Codigo==TEXT("lcrm_fd"))M.Mostrar(M.Datos.Marco[0],false);
        else if(Codigo==TEXT("lcrm_fs"))M.Mostrar(M.Datos.Marco[1],false);
        else if(Codigo==TEXT("lcrm_areas"))M.Tab=0;
        else if(Codigo==TEXT("lcrm_pila"))M.Tab=1;
        else if(Codigo==TEXT("lcrm_metodo"))M.Tab=2;
        else if(Codigo==TEXT("lcrm_izq"))M.Giro=(M.Giro+23)%24;
        else if(Codigo==TEXT("lcrm_der"))M.Giro=(M.Giro+1)%24;
        else if(Codigo==TEXT("lcrm_frente"))M.Giro=0;
        else if(Codigo.StartsWith(TEXT("lcrm_doi_")))
        {
            const TCHAR* Url=nullptr;
            if(Codigo==TEXT("lcrm_doi_datos"))Url=TEXT("https://doi.org/10.5281/zenodo.10639392");
            if(Codigo==TEXT("lcrm_doi_estudio"))Url=TEXT("https://doi.org/10.1038/s41598-024-54164-z");
            if(Codigo==TEXT("lcrm_doi_guia"))Url=TEXT("https://doi.org/10.1186/s12968-020-00610-6");
            if(Codigo==TEXT("lcrm_doi_licencia"))Url=TEXT("https://creativecommons.org/licenses/by/4.0/");
            if(Url)
            {
                FPlatformApplicationMisc::ClipboardCopy(Url);
                M.CopiadoHasta=FPlatformTime::Seconds()+2.5;
            }
        }
        return true;
    }

    using Pintor=FAstraPintor;

    void CerrarTrazo(Pintor& P,TArray<FVector2D>& Pantalla,uint32 Color,double Grosor,float Alfa)
    {
        if(Pantalla.Num()<3)return;
        const FVector2D Prim=Pantalla[0];
        Pantalla.Add(Prim);
        FSlateDrawElement::MakeLines(P.L,++P.Z,P.G.ToPaintGeometry(),Pantalla,
            ESlateDrawEffect::None,AstraColor(Color,Alfa),true,float(Grosor*P.S));
        Pantalla.Pop(EAllowShrinking::No);
    }

    void ImagenDeFase(Pintor& P,FAstraCineRM& M,int32 F,double X,double Y,double W,double H)
    {
        const FRegistro& R=M.Datos;
        const int32 J=F==R.Marco[0]?0:F==R.Marco[1]?1:-1;
        const uint32 Color=J<0?Texto:J?FS:FD;
        const FContorno* B=J<0?nullptr:&R.Cortes[M.Nivel].Instante[J];
        const TCHAR* Titulo=J==0?TEXT("Fin de diástole"):J==1?TEXT("Fin de sístole"):TEXT("Cine del mismo corte");

        P.Caja(X,Y,W,H,Panel);
        P.Caja(X,Y,4.,44.,Color);
        P.Txt(X+17.,Y+9.,Titulo,15.,Color,true,W-152.);
        P.Txt(X+W-140.,Y+12.,TEXT("Fase ")+Numero(F+1)+TEXT(" / 25"),11.,Suave,true,123.,2);
        const double Q=FMath::Min(W-18.,H-125.);
        const double Iz=X+(W-Q)*.5,Arr=Y+48.+(H-125.-Q)*.5;
        P.Caja(X+8.,Y+48.,W-16.,H-125.,Oscuro);
        const double Esc=M.Ampliado?1.6:1.;
        const double Tam=Q*Esc, IzFoto=Iz+(Q-Tam)*.5, ArrFoto=Arr+(Q-Tam)*.5;
        P.L.PushClip(FSlateClippingZone(P.Geo(Iz,Arr,Q,Q)));
        FSlateDrawElement::MakeBox(P.L,++P.Z,P.Geo(IzFoto,ArrFoto,Tam,Tam),&M.Imagen.Ficha[F],
                                   ESlateDrawEffect::None,FLinearColor::White);
        if(B && M.Contornos)
        {
            auto Interfaz=[&](const Poligono& Curva,uint32 Tinte,double Grosor)
            {
                if(Curva.Num()<3)return;
                TArray<FVector2D> T;
                T.Reserve(Curva.Num()+1);
                for(const FVector2D& V:Curva)
                    T.Emplace(P.S*(IzFoto+Tam*V.X/Ancho),P.S*(ArrFoto+Tam*V.Y/Alto));
                CerrarTrazo(P,T,Oscuro,Grosor+1.85,.8f);
                CerrarTrazo(P,T,Tinte,Grosor,1.f);
            };
            if(M.Exterior)Interfaz(B->Externo,Pared,1.5);
            Interfaz(B->Interno,Color,2.1);
        }
        P.L.PopClip();

        // La barra usa el paso físico del registro y el tamaño actual de imagen.
        const double Longitud=20.*Tam/(Ancho*R.Dx), XBar=Iz+16.,YBar=Arr+Q-20.;
        P.Caja(XBar-7.,YBar-14.,Longitud+75.,28.,Oscuro,.82f);
        P.Linea2(XBar,YBar,XBar+Longitud,YBar,Texto,2.);
        P.Linea2(XBar,YBar-4.,XBar,YBar+4.,Texto,1.5);
        P.Linea2(XBar+Longitud,YBar-4.,XBar+Longitud,YBar+4.,Texto,1.5);
        P.Txt(XBar+Longitud+7.,YBar-8.,TEXT("20 mm"),10.,Texto,true,58.);
        if(J>=0 && M.Exterior && B && !B->Externo.IsEmpty())
        {
            P.Caja(Iz+Q-107.,YBar-14.,98.,28.,Oscuro,.82f);
            P.Txt(Iz+Q-102.,YBar-8.,TEXT("Epicardio"),10.,Pared,true,88.,1);
        }
        if(!B || B->Pixeles==0)
        {
            P.Txt(X+18.,Y+H-61.,!B?TEXT("Fase sin trazado"):TEXT("Corte sin contorno de cavidad"),13.,Texto,true,W-36.);
            P.Txt(X+18.,Y+H-34.,!B?TEXT("Solo se delinearon los dos extremos del ciclo."):
                  TEXT("Este nivel queda fuera de la suma para esta fase."),11.,Suave,false,W-36.);
            return;
        }
        P.Txt(X+18.,Y+H-63.,TEXT("Área de la cavidad"),11.,Suave,false,W*.46);
        P.Txt(X+18.,Y+H-41.,Decimal(R.Area(M.Nivel,J)/100.,2)+TEXT(" cm²"),16.,Color,true,W*.36);
        P.Txt(X+W*.33,Y+H-36.,TEXT("× ")+Decimal(R.Paso()/10.,2)+TEXT(" cm"),11.,Suave,false,W*.31,1);
        P.Txt(X+W*.64,Y+H-63.,TEXT("Aporte del corte"),11.,Suave,false,W*.36-18.,2);
        P.Txt(X+W*.64,Y+H-41.,Decimal(R.Aporte(M.Nivel,J),2)+TEXT(" ml"),16.,Color,true,W*.36-18.,2);
    }

    void Perfil(Pintor& P,const FAstraCineRM& M,double X,double Y,double W,double H)
    {
        const FRegistro& R=M.Datos;
        P.Txt(X,Y,TEXT("Área de cavidad en cada nivel"),14.,Texto,true,W);
        P.Caja(X,Y+35.,10.,10.,FD);
        P.Txt(X+16.,Y+31.,TEXT("Diástole"),11.,FD,true,89.);
        P.Caja(X+117.,Y+35.,10.,10.,FS);
        P.Txt(X+133.,Y+31.,TEXT("Sístole"),11.,FS,true,86.);
        P.Txt(X+W-90.,Y+31.,TEXT("cm²"),11.,Suave,false,90.,2);

        const double Iz=X+33.,Arr=Y+75.,An=W-33.,Al=H-171.,Paso=An/Niveles;
        const double Techo=FMath::CeilToDouble(R.AreaMax/400.)*4.;
        P.Caja(Iz+Paso*M.Nivel,Arr-7.,Paso,Al+33.,Foco);
        for(int32 K=0;K<=4;++K)
        {
            const double Y0=Arr+(4.-K)*Al/4.;
            P.Linea2(Iz,Y0,Iz+An,Y0,Linea,1.);
            P.Txt(X,Y0-9.,Decimal(Techo*K/4.,0),10.,Suave,false,25.,2);
        }
        for(int32 I=0;I<Niveles;++I)
        {
            const double X0=Iz+Paso*I;
            for(int32 J=0;J<2;++J)
            {
                const double A=R.Area(I,J)*Al/(100.*Techo);
                if(A>.01)
                    P.Caja(X0+Paso*(J?.53:.1),Arr+Al-A,.37*Paso,A,J?FS:FD,I==M.Nivel?1.f:.8f);
            }
            if(I==M.Nivel || ((I==0 || ((I+1)%4)==0) && FMath::Abs(I-M.Nivel)>1))
                P.Txt(X0+Paso*.5-13.,Arr+Al+6.,Numero(I+1),10.,
                      I==M.Nivel?Texto:Suave,I==M.Nivel,26.,1);
        }
        P.Hit(Iz,Arr-8.,An,Al+34.,TEXT("lcrm_nivel"));
        P.Parrafo(X,Y+H-55.,W,TEXT("Elegí una columna para ver el corte. La suma usa el área de cada nivel y los 6,6 mm entre centros."),11.5,Suave,3);
    }

    void Pila(Pintor& P,const FAstraCineRM& M,double X,double Y,double W,double H)
    {
        const FRegistro& R=M.Datos;
        P.Txt(X,Y,TEXT("Contornos a escala común"),14.,Texto,true,W);
        const double Ang=M.Giro*UE_DOUBLE_PI/12.,Coseno=FMath::Cos(Ang),Seno=FMath::Sin(Ang);
        // Proyección oblicua del espacio físico (mm). La pila conserva los
        // desniveles y las posiciones en plano. No se unen puntos entre cortes.
        auto Proyectar=[&](const FVector2D& Q,int32 Z)
        {
            const double U=(Q.X-Ancho*.5)*R.Dx,V=(Q.Y-Alto*.5)*R.Dy;
            const double Xr=U*Coseno-V*Seno,Yr=U*Seno+V*Coseno;
            return FVector2D(Xr,.5*Yr-.8660254037844386*R.Paso()*Z);
        };
        double XMin=10000.,XMax=-10000.,YMin=10000.,YMax=-10000.;
        for(int32 Z=0;Z<Niveles;++Z)for(int32 J=0;J<2;++J)
            for(const auto& Q:R.Cortes[Z].Instante[J].Interno)
            {
                const FVector2D V=Proyectar(Q,Z);
                XMin=FMath::Min(XMin,V.X);XMax=FMath::Max(XMax,V.X);
                YMin=FMath::Min(YMin,V.Y);YMax=FMath::Max(YMax,V.Y);
            }
        const double Arr=Y+57.,Al=H-174.;
        const double Escala=FMath::Min((.5*W-18.)/FMath::Max(1.,XMax-XMin),(Al-12.)/FMath::Max(1.,YMax-YMin));
        P.Caja(X,Arr,W,Al,Oscuro);
        P.Linea2(X+W*.5,Arr,X+W*.5,Arr+Al,Linea,1.);
        bool Seleccion=false;
        for(int32 J=0;J<2;++J)
        {
            const uint32 Color=J?FS:FD;
            const double X0=X+W*(J?.75:.25);
            P.Txt(X0-W*.24,Y+31.,J?TEXT("Sístole"):TEXT("Diástole"),11.,Color,true,W*.48,1);
            for(int32 Pasada=0;Pasada<2;++Pasada)
            {
                for(int32 Z=0;Z<Niveles;++Z)
                {
                    const bool Actual=Z==M.Nivel;
                    if(Actual!=(Pasada!=0))continue;
                    const auto& Curva=R.Cortes[Z].Instante[J].Interno;
                    if(Curva.Num()<3)continue;
                    Seleccion|=Actual;
                    TArray<FVector2D> T;
                    T.Reserve(Curva.Num()+1);
                    for(const auto& B:Curva)
                    {
                        const FVector2D V=Proyectar(B,Z);
                        T.Emplace(P.S*(X0+(V.X-(XMin+XMax)*.5)*Escala),
                                  P.S*(Arr+Al*.5+(V.Y-(YMin+YMax)*.5)*Escala));
                    }
                    if(Actual)CerrarTrazo(P,T,Oscuro,4.,1.f);
                    CerrarTrazo(P,T,Actual?Texto:Color,Actual?2.3:1.25,Actual?1.f:.69f);
                }
            }
        }
        P.Boton(X,Y+H-104.,W*.28,31.,TEXT("−15°"),TEXT("lcrm_izq"),false,11.);
        P.Boton(X+W*.3,Y+H-104.,W*.4,31.,TEXT("Vista inicial"),TEXT("lcrm_frente"),false,11.);
        P.Boton(X+W*.72,Y+H-104.,W*.28,31.,TEXT("+15°"),TEXT("lcrm_der"),false,11.);
        P.Parrafo(X,Y+H-56.,W,Seleccion?
            TEXT("El blanco marca tu corte. Cada anillo sigue el borde interno revisado. Los espacios entre planos quedan abiertos."):
            TEXT("Aquí faltan contornos de cavidad en ambas fases. Elegí otro nivel para localizarlo en las dos pilas."),11.5,Suave,3);
    }

    void Metodo(Pintor& P,const FAstraCineRM& M,double X,double Y,double W,double H)
    {
        P.Txt(X,Y,TEXT("Cómo se obtuvo la medida"),14.,Texto,true,W);
        const double Salto=(H-122.)/4.;
        const TCHAR* Mensaje[4]={
            TEXT("RM de eje corto en reposo. El electrocardiograma permite agrupar imágenes de varios latidos en 25 fases."),
            TEXT("Un lector corrigió los trazos automáticos. Aquí los músculos papilares se incluyen en la cavidad del ventrículo izquierdo."),
            TEXT("El píxel mide 1,328 mm de lado. Multiplicamos la suma de áreas por 6,6 mm, el espesor de 6 mm más 0,6 mm de intervalo."),
            TEXT("El cambio de volumen se divide por el volumen inicial. Esta medición de una persona no establece un diagnóstico.")
        };
        for(int32 I=0;I<4;++I)
        {
            const double T=Y+32.+Salto*I;
            P.Txt(X,T,Numero(I+1),10.,FD,true,27.);
            P.Parrafo(X+30.,T,W-30.,Mensaje[I],11.,Suave,3);
        }
        P.Txt(X,Y+H-86.,FPlatformTime::Seconds()<M.CopiadoHasta?
            TEXT("Enlace copiado al portapapeles"):TEXT("Copiar enlace   /   referencias y licencia"),11.,FD,true,W);
        const TCHAR* Etiquetas[]={TEXT("Datos"),TEXT("Artículo"),TEXT("Guía SCMR"),TEXT("CC BY 4.0")};
        const TCHAR* Codigos[]={TEXT("lcrm_doi_datos"),TEXT("lcrm_doi_estudio"),TEXT("lcrm_doi_guia"),TEXT("lcrm_doi_licencia")};
        for(int32 I=0;I<4;++I)
            P.Boton(X+I*(W+5.)*.25,Y+H-56.,(W+5.)*.25-5.,33.,Etiquetas[I],Codigos[I],false,10.5);
        P.Txt(X,Y+H-18.,TEXT("Schilling y cols.   ·   Tabla S5   ·   vol 14   ·   cine"),10.,Suave,false,W);
    }
    void Graficas(Pintor& P,const FAstraCineRM& M,double X,double Y,double W,double H)
    {
        P.Caja(X,Y,W,H,Panel);
        const double An=(W-32.)/3.;
        P.Boton(X+11.,Y+11.,An,34.,TEXT("Áreas"),TEXT("lcrm_areas"),M.Tab==0);
        P.Boton(X+16.+An,Y+11.,An,34.,TEXT("Pila 3D"),TEXT("lcrm_pila"),M.Tab==1);
        P.Boton(X+21.+An*2.,Y+11.,An,34.,TEXT("Método"),TEXT("lcrm_metodo"),M.Tab==2);
        const double T=Y+61.;
        if(M.Tab==0)Perfil(P,M,X+17.,T,W-34.,H-73.);
        else if(M.Tab==1)Pila(P,M,X+17.,T,W-34.,H-73.);
        else Metodo(P,M,X+17.,T,W-34.,H-73.);
    }

    void Mandos(Pintor& P,const FAstraCineRM& M,int32 F,double X,double Y,double W)
    {
        const FRegistro& R=M.Datos;
        P.Txt(X,Y+7.,TEXT("Corte ")+Numero(M.Nivel+1)+TEXT(" / 24"),12.,Texto,true,139.);
        P.Boton(X+145.,Y,42.,35.,TEXT("−"),TEXT("lcrm_previo"),false,15.);
        const double Iz=X+196.,An=W-397.,Paso=An/Niveles;
        for(int32 I=0;I<Niveles;++I)
        {
            const double Xi=Iz+I*Paso;
            const bool Actual=I==M.Nivel;
            const bool Uno=R.Area(I,0)>0.,Dos=R.Area(I,1)>0.;
            P.Caja(Xi,Y,Paso-3.,35.,Actual?Foco:Panel);
            if(Actual)P.Caja(Xi,Y,Paso-3.,2.,Texto);
            P.Txt(Xi,Y+6.,Numero(I+1),11.,Actual?Texto:Uno||Dos?Suave:0x708397,Actual,Paso-3.,1);
            if(Uno)P.Caja(Xi,Y+31.,(Paso-4.)*.5,3.,FD);
            if(Dos)P.Caja(Xi+(Paso-4.)*.5+1.,Y+31.,(Paso-4.)*.5,3.,FS);
        }
        P.Hit(Iz,Y,An,35.,TEXT("lcrm_nivel"));
        P.Boton(X+W-195.,Y,42.,35.,TEXT("+"),TEXT("lcrm_siguiente"),false,15.);
        P.Boton(X+W-145.,Y,145.,35.,TEXT("Corte central"),TEXT("lcrm_centro"),false,11.);
        const double B=Y+46.;
        if(!M.EnCine)
        {
            P.Txt(X,B+5.,TEXT("Las marcas bajo cada nivel indican si hay un contorno de cavidad en diástole o en sístole."),12.,Suave,false,W*.71);
            P.Txt(X+W*.73,B+5.,TEXT("25 fases del mismo estudio   ·   Eje corto"),11.,Suave,true,W*.27,2);
            return;
        }
        P.Boton(X,B,132.,33.,M.Reproduce?TEXT("Pausar cine"):TEXT("Continuar"),TEXT("lcrm_play"),false,11.5);
        P.Boton(X+140.,B,47.,33.,TEXT("−1"),TEXT("lcrm_menos"),false,12.);
        const double PasoF=An/Fases;
        for(int32 I=0;I<Fases;++I)
        {
            const bool Actual=F==I;
            const uint32 Color=I==R.Marco[0]?FD:I==R.Marco[1]?FS:Linea;
            P.Caja(Iz+I*PasoF,B+5.,PasoF-3.,23.,Actual?Texto:Color);
            if(Actual || I==R.Marco[0] || I==R.Marco[1])
                P.Txt(Iz+I*PasoF,B+8.,Numero(I+1),10.,Fondo,true,PasoF-3.,1);
        }
        P.Hit(Iz,B,An,33.,TEXT("lcrm_tiempo"));
        P.Boton(X+W-195.,B,42.,33.,TEXT("+1"),TEXT("lcrm_mas"),false,12.);
        P.Boton(X+W-145.,B,68.,33.,TEXT("Diástole"),TEXT("lcrm_fd"),false,10.,FD);
        P.Boton(X+W-72.,B,72.,33.,TEXT("Sístole"),TEXT("lcrm_fs"),false,10.,FS);
    }

    void Resumen(Pintor& P,const FAstraCineRM& M,double X,double Y,double W)
    {
        const FRegistro& R=M.Datos;
        const double D=(W+9.)*.25;
        const FString Rotulo[]={
            TEXT("Fin de diástole   ·   ")+FString::FromInt(R.NumAros[0])+TEXT(" cortes"),
            TEXT("Fin de sístole   ·   ")+FString::FromInt(R.NumAros[1])+TEXT(" cortes"),
            TEXT("Volumen sistólico   ·   diferencia"),
            TEXT("Fracción de eyección   ·   diferencia / inicial")
        };
        const double Valor[4]={R.Vol[0],R.Vol[1],R.Eyectado(),R.Fraccion()};
        const uint32 Color[4]={FD,FS,Texto,Texto};
        for(int32 I=0;I<4;++I)
        {
            const double Iz=X+D*I;
            P.Caja(Iz,Y,D-9.,75.,Panel);
            P.Caja(Iz,Y,3.,75.,Color[I]);
            P.Txt(Iz+16.,Y+9.,Rotulo[I],11.,Suave,false,D-40.);
            P.Txt(Iz+16.,Y+29.,Decimal(Valor[I])+(I==3?TEXT(" %"):TEXT(" ml")),19.,Color[I],true,D-40.);
        }
    }

    void Pintar(FAstraPintor& P)
    {
        // El atlas conserva su cabecera y sus acciones globales en y < 65.
        const double X=26.,W=P.W-2.*X;
        P.Caja(0.,65.,P.W,P.H-65.,Fondo);
        P.Txt(X,76.,TEXT("IMAGEN MEDIDA   /   RESONANCIA MAGNÉTICA CARDÍACA"),11.,FD,true,W-698.);
        P.Txt(X,99.,TEXT("Cuánto expulsa el ventrículo izquierdo"),20.,Texto,true,W-698.);
        const double Fin=X+W;
        P.Boton(Fin-96.,88.,96.,39.,TEXT("Cerrar"),TEXT("atras"),false,12.);
        if(!P.A.CineRM || !P.A.CineRM->Valido)
        {
            P.Parrafo(X,178.,W-65.,TEXT("No fue posible verificar las imágenes y sus contornos. Cerrá la medición para volver al atlas."),16.,Suave,3);
            return;
        }
        FAstraCineRM& M=*P.A.CineRM;M.UsarReloj(P.A.RelojMesa);
        const int32 F=M.Fase();
        P.Boton(Fin-659.,88.,118.,39.,TEXT("Contornos"),TEXT("lcrm_contorno"),M.Contornos,12.);
        P.Boton(Fin-533.,88.,116.,39.,TEXT("Epicardio"),TEXT("lcrm_pared"),M.Exterior,12.,Pared);
        P.Boton(Fin-409.,88.,107.,39.,M.Ampliado?TEXT("Alejar"):TEXT("Ampliar"),TEXT("lcrm_zoom"),M.Ampliado,12.);
        P.Boton(Fin-294.,88.,190.,39.,M.EnCine?TEXT("Comparar extremos"):TEXT("Reproducir cine"),TEXT("lcrm_cine"),M.EnCine,12.);
        const double Y=150.,H=P.H-386.;
        const double Aux=FMath::Clamp(W*.31,424.,574.),An=(W-Aux-28.)*.5;
        ImagenDeFase(P,M,M.Datos.Marco[0],X,Y,An,H);
        ImagenDeFase(P,M,F,X+An+14.,Y,An,H);
        Graficas(P,M,X+W-Aux,Y,Aux,H);
        Mandos(P,M,F,X,P.H-221.,W);
        Resumen(P,M,X,P.H-129.,W);
        P.Txt(X,P.H-39.,TEXT("Schilling, Uecker y Unterberg-Buchwald   ·   Zenodo 10639392   ·   CC BY 4.0   ·   Recorte, ventana y superposición de trazos"),10.5,Suave,false,W*.69);
        P.Txt(X+.7*W,P.H-39.,M.EnCine?TEXT("Reproducción lenta a 6 fases/s   ·   Valores de los extremos"):
            TEXT("Estudio en reposo   ·   Sincronizado con ECG   ·   Uso educativo"),10.5,Suave,true,.3*W,2);
    }
}

