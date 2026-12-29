#include "AstraCoronariaOCT.h"
#include "AstraVolumen.h"
#include <cmath>
#if !defined(ASTRA_CORONARIA_PRUEBA)
#include "Engine/Texture2D.h"
#include "Misc/FileHelper.h"
#include "Modules/ModuleManager.h"
#include "IImageWrapperModule.h"
#include "ImageCore.h"
#include "UObject/StrongObjectPtr.h"
#include "RHITypes.h"
#endif

namespace AstraCoronariaFocal
{
namespace Optica
{
// La ilustración óptica parte del contorno transversal de la misma lesión del nivel 3.
// Las intensidades, la ganancia, el grano y la posición de la sonda son parámetros docentes.
constexpr int32 Lado=512,Direcciones=512,Distancias=512;
constexpr double DosPi=6.2831853071795864769;
constexpr double DiametroCampo=3500.;
constexpr double Paso=DiametroCampo/Lado;
inline double MinD(double A,double B){return A<B?A:B;}
inline double MaxD(double A,double B){return A>B?A:B;}
inline double Clip(double X){return MinD(1.,MaxD(0.,X));}
inline int32 Entera(double I){return std::isfinite(I)?int32(Clip(I)*100.+.5):0;}
inline int32 PlanoValido(int32 Z){return Z<0?-1:Z>0?1:0;}
inline uint8 Canal(double X){return uint8(255.*Clip(X)+.5);}
inline double Rampa(double X){const double F=Clip(X);return F*F*(3.-2.*F);}
inline double Azar(uint32 A)
{
    A^=A>>16;A*=0x7feb352du;A^=A>>15;A*=0x846ca68bu;A^=A>>16;
    return (double(A>>8)+.5)/16777216.;
}
inline double MezclaD(double A,double B,double K){return A+(B-A)*K;}
inline double ColorLocal(double X,double Y)
{
    const double Xi=std::floor(X),Yi=std::floor(Y);
    const double T=Rampa(X-Xi),S=Rampa(Y-Yi);
    const uint32 P=uint32(int32(Xi))*22123u+uint32(int32(Yi))*70937u;
    return MezclaD(MezclaD(Azar(P),Azar(P+22123u),T),MezclaD(Azar(P+70937u),Azar(P+93060u),T),S);
}
inline double Fila(const double* P,double A)
{
    const int32 J=int32(MinD(255.,A));
    return MezclaD(P[J],P[J+1],A-J);
}
inline double RadioExterno(const FSeccionOCT& S,double X,double Y)
{
    double D=std::atan2(Y,X)*(192./DosPi);
    if (D<0.)D+=192.;
    const int32 K=int32(D)%192;
    return MezclaD(S.Exterior[K],S.Exterior[(K+1)%192],D-std::floor(D));
}
enum class ERegion:uint8 {Luz,Intima,Media,Externa,Lipido,Capa,Trombo,Fondo};
struct FConsulta
{
    ERegion C;
    double Profundidad;
};
static FConsulta Leer(const FSeccionOCT& S,double X,double Y)
{
    const double R=std::sqrt(X*X+Y*Y);
    if(R>=S.Radio)
    {
        const double D=RadioExterno(S,X,Y);
        const double Q=(R-S.Radio)/(D-S.Radio);
        if (Q>1.) return {ERegion::Fondo,R-D};
        if (Q>.65) return {ERegion::Externa,Q};
        if (Q>.14) return {ERegion::Media,Q};
        return {ERegion::Intima,Q};
    }
    const double A=std::abs(Y)*256./S.Radio;
    const double M=Fila(S.Pared,A);
    const double L=Fila(S.Libre,A);
    if (X<M)
    {
        const double Cap=Fila(S.Casquete,A);
        if (X<Cap) return {ERegion::Lipido,Cap-X};
        return {ERegion::Capa,M-X};
    }
    if (X<L) return {ERegion::Trombo,L-X};
    return {ERegion::Luz,X-L};
}
inline void RGB(TArray<uint8>& D,int32 K,uint8 R,uint8 G,uint8 B)
{
    D[K*4]=B;D[K*4+1]=G;D[K*4+2]=R;D[K*4+3]=255;
}
static void AnatomiaTransversal(TArray<uint8>& Imagen,const FSeccionOCT& S)
{
    Imagen.SetNumUninitialized(Lado*Lado*4);
    for(int32 J=0;J<Lado;++J)
    {
        const double Y=(.5*Lado-J-.5)*Paso;
        for (int32 I=0;I<Lado;++I)
        {
            const double X=(I+.5-.5*Lado)*Paso;
            const auto M=Leer(S,X,Y);
            const double R=std::sqrt(X*X+Y*Y);
            const double Radio=std::sqrt((X-S.CentroSonda)*(X-S.CentroSonda)+Y*Y);
            const double Grano=ColorLocal(X*.0148,Y*.0148);
            const double Liso=ColorLocal(X*.0041,Y*.0041);
            const double Fino=ColorLocal(X*.053,Y*.053);
            double A=.89+.12*Grano+.10*Liso+.05*Fino+.06*(Y-X)*.0006;
            uint32 C=0x151A21;
            switch(M.C)
            {
                case ERegion::Intima:C=0xEAB990;break;
                case ERegion::Media:C=0xB65F56;A+=.09*std::sin(M.Profundidad*27.+Grano*1.15);break;
                case ERegion::Externa:C=0xCD8F7B;A+=.105*std::sin(M.Profundidad*37.+Fino*1.6);break;
                case ERegion::Lipido:C=0xDE9C46;A+=.23*(Grano-.5)+.22*(Liso-.5)+.21*(Fino-.5);break;
                case ERegion::Capa:C=0xEECBA9;A+=.064*std::cos(M.Profundidad*.165+Fino);break;
                case ERegion::Trombo:
                {
                    const double K=Rampa((.47*Grano+.22*Liso+.31*Fino-.21)/.59);
                    C=(uint32(128.+105.*K)<<16)|(uint32(31.+153.*K)<<8)|uint32(43.+106.*K);
                    A+=.12*(Grano-.5);break;
                }
                case ERegion::Luz:
                {
                    C=0xA31F30;
                    const double D=MinD(M.Profundidad,S.Radio-R);
                    A*=.56+.44*Rampa(D/214.);
                    if (S.Cabe && std::abs(Radio-S.RadioSonda)<5.6 && std::sin(22.*std::atan2(Y,X-S.CentroSonda))>-.06)
                    {
                        C=0xFBE8C2;A=.92;
                    }
                    break;
                }
                case ERegion::Fondo:C=0x151B24;A*=.62+.38*(1.-Rampa(M.Profundidad/430.));break;
            }
            RGB(Imagen,J*Lado+I,Canal(((C>>16)&255)*A/255.),Canal(((C>>8)&255)*A/255.),Canal((C&255)*A/255.));
        }
    }
}
struct FOpticaLocal
{
    double Retro,Mu;
};
static FOpticaLocal Propiedad(ERegion R0,double D,double X,double Y)
{
    // Retrodispersión relativa y atenuación ilustrativa en mm^-1. El término exp(-2 mu dr)
    // representa el doble recorrido. Los parámetros no se invierten para estimar composición.
    switch(R0)
    {
        case ERegion::Intima:return {.98,3.1};
        case ERegion::Media:return {.26,3.3};
        case ERegion::Externa:return {.77,3.9};
        case ERegion::Lipido:return {.24,12.};
        case ERegion::Capa:return {.92,3.5};
        case ERegion::Trombo:
        {
            const double K=ColorLocal(X*.015,Y*.017);
            return {.61+.35*K,10.+9.*K};
        }
        case ERegion::Luz:return {0.,0.};
        case ERegion::Fondo:return D>980.?FOpticaLocal{0.,0.}:FOpticaLocal{.27,5.45};
    }
    return {0.,0.};
}
static double Muestra(const TArray<float>& P,double A,double R0)
{
    const int32 I=int32(A)%Direcciones;
    const int32 J=int32(R0);
    if (J<0 || J>=Distancias-1) return 0.;
    const int32 K=I*Distancias+J,L=((I+1)%Direcciones)*Distancias+J;
    return MezclaD(MezclaD(P[K],P[K+1],R0-J),MezclaD(P[L],P[L+1],R0-J),A-std::floor(A));
}
static bool Tomografia(TArray<uint8>& Imagen,const FSeccionOCT& S)
{
    Imagen.Reset();
    if(!S.Cabe)return false;
    Imagen.SetNumUninitialized(Lado*Lado*4);
    TArray<float> Datos;
    Datos.SetNumUninitialized(Direcciones*Distancias);
    for(int32 I=0;I<Direcciones;++I)
    {
        const double A=DosPi*I/Direcciones,X=std::cos(A),Y=std::sin(A);
        double PasoDoble=1.;
        ERegion Anterior=ERegion::Luz;
        const double Desvio=A-5.47;
        const bool Sombra=std::abs(Desvio)<.135;
        float Linea[Distancias]{};
        for(int32 J=0;J<Distancias;++J)
        {
            const double R0=J*Paso,DX=R0*X,DY=R0*Y;
            const double PX=S.CentroSonda+DX;
            const double Eco=Azar(uint32(J*5729+I*18043));
            double Luz=.0;
            if(R0<=S.RadioSonda)
            {
                const double Borde=std::abs(R0-418.);
                const double Anillo=std::abs(R0-186.);
                Luz=.002+.071*(R0>225.&&R0<336.?1.:.0)*Eco;
                if (Borde<13.)Luz+=.71*(1.-Borde/13.);
                if (Anillo<14.)Luz+=.49*(1.-Anillo/14.);
                if (std::abs(R0-365.)<5.)Luz+=.18;
            }
            else if (Sombra)
            {
                // Sombra geométrica esquemática de una guía, separada de la sombra tisular.
                const double F=(R0-488.)/33.;
                if(std::abs(F)<1.) Luz=1.24*(1.-F*F);
            }
            else if (PasoDoble>1.e-6)
            {
                const auto M=Leer(S,PX,DY);
                const auto F=Propiedad(M.C,M.Profundidad,PX,DY);
                const double EcoBorde=(Anterior==ERegion::Luz&&M.C!=ERegion::Luz)?1.36:1.;
                const double Instrumento=1./(1.+R0*R0/6000000.);
                const double Multiplicador=.55+.87*ColorLocal(PX*.017,DY*.017);
                Luz=EcoBorde*F.Retro*PasoDoble*Instrumento*Multiplicador;
                PasoDoble*=std::exp(-2.*F.Mu*Paso*.001);
                Anterior=M.C;
            }
            Linea[J]=float(Luz*(-std::log(Eco)));
        }
        for(int32 J=0;J<Distancias;++J)
        {
            const int32 P=J>0?J-1:J;
            const int32 Q=J<Distancias-1?J+1:J;
            Datos[I*Distancias+J]=.25f*(Linea[P]+2.f*Linea[J]+Linea[Q]);
        }
    }
    for(int32 J=0;J<Lado;++J)
    {
        const double Y=(.5*Lado-J-.5)*Paso;
        for (int32 I=0;I<Lado;++I)
        {
            const double X=(I+.5-.5*Lado)*Paso-S.CentroSonda;
            const double R0=std::sqrt(X*X+Y*Y)/Paso;
            double A=std::atan2(Y,X)*Direcciones/DosPi;if (A<0.)A+=Direcciones;
            const double F=Azar(uint32(I*61+J*1757));
            const double Intensidad=Muestra(Datos,A,R0);
            const double Ganancia=Clip(.213*std::log(1.+66.*Intensidad)+.024*F);
            const double Variacion=.89+.19*Azar(uint32(I*11073+J*391));
            const double V=Ganancia*Variacion;
            RGB(Imagen,J*Lado+I,Canal(1.27*V),Canal(.84*V*V+.038*V),Canal(.44*V*V*V*V));
        }
    }
    return true;
}
} // Optica

bool OCTLegible(double Isquemia,int32 Plano)
{
    FSeccionOCT Datos;
    return SeccionOCT(.01*Optica::Entera(Isquemia),Optica::PlanoValido(Plano),Datos) && Datos.Cabe;
}

#if !defined(ASTRA_CORONARIA_PRUEBA)
namespace Optica
{
struct FActualizacion
{
    FUpdateTextureRegion2D Region{0,0,0,0,Lado,Lado};
    TArray<uint8> Pixeles;
};
struct FVista
{
    TStrongObjectPtr<UTexture2D> Textura;
    int32 Clave=-1;
    bool Disponible=false;
    UTexture2D* Pintar(double I,int32 Plano,bool EsImagen)
    {
        const int32 Etapa=Entera(I),Nivel=PlanoValido(Plano);
        const int32 Id=Etapa+(Nivel+1)*101;
        if(Id==Clave)return Disponible?Textura.Get():nullptr;
        FSeccionOCT Seccion;
        if(!SeccionOCT(.01*Etapa,Nivel,Seccion))return nullptr;
        if(EsImagen && !Seccion.Cabe)
        {
            Clave=Id;
            Disponible=false;
            return nullptr;
        }
        auto Envio=MakeShared<FActualizacion,ESPMode::ThreadSafe>();
        if(EsImagen)
        {
            if(!Tomografia(Envio->Pixeles,Seccion))return nullptr;
        }
        else AnatomiaTransversal(Envio->Pixeles,Seccion);
        if(!Textura.IsValid())
        {
            const TConstArrayView64<uint8> Pix(Envio->Pixeles.GetData(),Envio->Pixeles.Num());
            UTexture2D* T=UTexture2D::CreateTransient(Lado,Lado,PF_B8G8R8A8,NAME_None,Pix);
            if(!T)return nullptr;
            Textura.Reset(T);T->SRGB=true;T->NeverStream=true;T->UpdateResource();
        }
        else
        {
            Textura->UpdateTextureRegions(0,1,&Envio->Region,Lado*4,4,Envio->Pixeles.GetData(),
                [Envio](uint8*,const FUpdateTextureRegion2D*){});
        }
        Clave=Id;
        Disponible=true;
        return Textura.Get();
    }
};
}
UTexture2D* OCTAnatomia(double Isquemia,int32 Plano)
{
    static Optica::FVista Vista;
    return Vista.Pintar(Isquemia,Plano,false);
}
UTexture2D* OCTModelo(double Isquemia,int32 Plano)
{
    static Optica::FVista Vista;
    return Vista.Pintar(Isquemia,Plano,true);
}
UTexture2D* OCTReferencia()
{
    // Sheng, Zhou, Liu et al. Cardiovascular Diabetology 18, 136 (2019), figura 1.
    // Imagen completa sin alterar, CC BY 4.0. DOI 10.1186/s12933-019-0944-8.
    static TStrongObjectPtr<UTexture2D> Foto;
    if(Foto.IsValid())return Foto.Get();
    TArray<uint8> JPEG;
    if(!FFileHelper::LoadFileToArray(JPEG,*AstraDatos::Ruta(TEXT("origenes/oct_sheng_fig1.jpg"))) || JPEG.Num()!=194685)return nullptr;
    auto* Modulo=FModuleManager::LoadModulePtr<IImageWrapperModule>(TEXT("ImageWrapper"));
    if(!Modulo)return nullptr;
    FImage Pix;
    if(!Modulo->DecompressImage(JPEG.GetData(),JPEG.Num(),Pix) || Pix.NumSlices!=1 || Pix.SizeX!=1594 || Pix.SizeY!=791)return nullptr;
    if(Pix.Format!=ERawImageFormat::BGRA8 || Pix.GammaSpace!=EGammaSpace::sRGB)
        Pix.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    if(Pix.RawData.Num()!=int64(1594)*791*4)return nullptr;
    UTexture2D* T=UTexture2D::CreateTransient(1594,791,PF_B8G8R8A8,NAME_None,TConstArrayView64<uint8>(Pix.RawData.GetData(),Pix.RawData.Num()));
    if(!T)return nullptr;
    Foto.Reset(T);T->SRGB=true;T->NeverStream=true;T->UpdateResource();
    return T;
}
#endif
} // AstraCoronariaFocal
