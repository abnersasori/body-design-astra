#include "AstraPaseos.h"
#include "AstraParalelos.h"
#include "AstraPerspectiva.h"
#include "AstraLibroFocal.h"
#include "AstraPantalla.h"
#include "AstraTaller.h"
#include "Circulacion.h"
#include "Kismet/GameplayStatics.h"

#include "AstraRelato.h"

namespace AstraPaseos {
using namespace AstraDatos;
using Mundo=FAstraAtlas;
using Texto=FAstraRelato;
using Vista=FAstraPerspectiva;
static FString Clave(const Vista& D){
    return D.Comparando?FString(TEXT("ensayo_"))+AstraContraste::Caso(D.Caso).Clave:
        TEXT("zona_")+Cadena(D.Ficha,TEXT("zona"));
}
void Cancelar(Mundo& A){
    if(A.Vista&&A.Vista->Relato){
        A.Vista->Relato->Parar();
        A.Vista->Relato.Reset();
    }
}
static void Aplicar(Vista& D,Texto& R,double T){
    R.T=FMath::Clamp(T,0.,R.Total);
    R.Frase=0;
    for(int32 j=1;j<R.Inicio.Num()&&R.Inicio[j]<=R.T;j++)R.Frase=j;
    auto Fr=[&](int32 N){return R.Inicio.IsValidIndex(N)?R.Inicio[N]:R.Total-.45;};
    const int32 K=R.Frase;
    auto U=[&](int32 a,int32 b){return FMath::Clamp((R.T-Fr(a))/(Fr(b)-Fr(a)),0.,1.);};
    if(D.Paralelos){return;}
    if(D.Comparando){
        constexpr double Marcador[]={0.,0.,12.,30.,60.,60.,60.,60.};
        D.Tiempo=FMath::Lerp(Marcador[K],Marcador[K+1],U(K,K+1));
        D.Medida=FMath::Clamp(K-4,0,2);
    }else{
        // La cámara mantiene una referencia espacial y se acerca sin cortes.
        const FString Zona=Cadena(D.Ficha,TEXT("zona"));
        const double GiroFinal=Zona==TEXT("riego")?25.:Zona==TEXT("pulmonar")?-12.:Zona==TEXT("renal")?13.:22.;
        D.Pos=D.Destino=U(1,3);
        D.Giro=GiroFinal*FMath::SmoothStep(.0,1.,U(2,4));
        D.Elevacion=4.*FMath::Sin(UE_DOUBLE_PI*U(1,5));
    }
    if(D.Libro&&!D.Comparando)D.Libro->Aplicar(D,R);
    if(R.T>=R.Total){R.Fin=R.Pausa=true;R.Parar();}
}
static bool Abrir(Mundo& A){
    if(!A.Vista)return false;
    auto& D=*A.Vista;Cancelar(A);
    auto R=MakeShared<Texto>();
    R->Nombre=Clave(D);
    const FString F=TEXT("origenes/")+R->Nombre;
    const auto J=Leer(F+TEXT(".json"));
    if(!J||!J->HasField(TEXT("frases"))||!J->HasField(TEXT("inicio")))return false;
    for(const auto& Q:J->GetArrayField(TEXT("frases")))R->Frases.Add(Q->AsString());
    for(const auto& Q:J->GetArrayField(TEXT("inicio")))R->Inicio.Add(Q->AsNumber());
    R->Total=J->GetNumberField(TEXT("duracion"));
    if(R->Inicio.Num()!=(D.Comparando?7:5)||R->Frases.Num()!=R->Inicio.Num()||R->Total<R->Inicio.Last()+.7)return false;
    if(!A.Grabador&&!FFileHelper::LoadFileToArray(R->PCM,*Ruta(F+TEXT(".pcm"))))return false;
    if(D.Comparando)D.Ensayo(D.Caso);
    D.Reproduce=false;D.Avanza=false;D.Contexto=true;
    D.Relato=R;R->Voz=A.Voz;Aplicar(D,*R,0.);R->Sonar(A);
    return true;
}
void Avanzar(Mundo& A,double Dt){
    if(!A.Vista||!A.Vista->Relato||A.Grabador)return;
    auto& D=*A.Vista;auto& R=*D.Relato;
    if(R.Pausa||R.Fin)return;
    double Nueva=R.T+FMath::Clamp(Dt,0.,.28);
    if(R.Audio.IsValid()&&R.Audio->IsPlaying()&&R.Onda.IsValid()){
        const double Leido=R.Leido();
        Nueva=FMath::Clamp(Nueva,Leido-.30,Leido+.24);
    }
    Aplicar(D,R,Nueva);
}
bool Orden(Mundo& A,const FString& Codigo){
    if(!A.Vista)return false;
    auto& D=*A.Vista;
    if(Codigo==TEXT("paseo.aprender")){
        if(!D.Relato||D.Relato->Fin)return Abrir(A);
        auto& R=*D.Relato;
        R.Pausa=!R.Pausa;
        if(R.Audio.IsValid())R.Audio->SetPaused(R.Pausa);
        return true;
    }
    if(!D.Relato)return false;
    auto& R=*D.Relato;
    if(Codigo==TEXT("paseo.voz")){
        R.Voz=!R.Voz;R.Sonar(A);return true;
    }
    if(Codigo==TEXT("paseo.mas")||Codigo==TEXT("paseo.menos")){
        const int32 N=FMath::Clamp(R.Frase+(Codigo==TEXT("paseo.mas")?1:-1),0,R.Inicio.Num()-1);
        R.Pausa=R.Fin=false;Aplicar(D,R,R.Inicio[N]+.001);R.Sonar(A);return true;
    }
    if(Codigo==TEXT("paseo.libre")){Cancelar(A);return true;}
    if(Codigo!=TEXT("ver.girar"))Cancelar(A);
    return false;
}
FString Etiqueta(const Vista& D){
    if(!D.Relato)return D.Comparando?TEXT("Cómo leerlo"):TEXT("Viaje guiado");
    if(D.Relato->Fin)return TEXT("Repetir guía");
    return D.Relato->Pausa?TEXT("Seguir guía"):TEXT("Pausar guía");
}


void Narrar(FAstraPintor& P,bool Panel,double X,double Y,double An){
    const auto& D=*P.A.Vista;
    if(!D.Relato)return;
    auto& R=*D.Relato;
    const bool Filma=P.A.Grabador.IsValid();
    const double Ancho=Panel?An:An-48.,Iz=Panel?X:X+24.;
    const double Arr=Panel?Y+8.:Y-16.;
    const double Alto=Panel?41.:27.;
    P.Caja(Iz,Arr-3.,Ancho,3.,P.Linea);
    P.Caja(Iz,Arr-3.,Ancho*R.T/R.Total,3.,P.Menta);
    P.Txt(Iz+3.,Arr+(Alto-19.)*.5,FString::Printf(TEXT("GUÍA    /    %02d   ·   %02d"),R.Frase+1,R.Frases.Num()),10.7,P.Menta,true,222.);
    if(!Filma){
        P.Boton(Iz+Ancho-472,Arr+2,104,Alto-2.,TEXT("Practicar"),TEXT("reto.abrir"),false,10.6,P.Oro);
        P.Boton(Iz+Ancho-359,Arr+2,42,Alto-2.,TEXT("‹"),TEXT("paseo.menos"),false,14);
        P.Boton(Iz+Ancho-311,Arr+2,42,Alto-2.,TEXT("›"),TEXT("paseo.mas"),false,14);
        P.Boton(Iz+Ancho-263,Arr+2,99,Alto-2.,R.Voz?TEXT("Voz activa"):TEXT("Sin voz"),TEXT("paseo.voz"),false,10,R.Voz?P.Menta:P.Gris);
        P.Boton(Iz+Ancho-158,Arr+2,158,Alto-2.,TEXT("Explorar libremente"),TEXT("paseo.libre"),false,10.4,P.Oro);
    }
    const double T=Panel?14.:12.6;
    P.Parrafo(Iz,Panel?Y+57.:Y+69.,Ancho,R.Frases[R.Frase],T,P.Blanco,2,false);
}
#if !UE_BUILD_SHIPPING
bool Filmar(Mundo& A,const FString& Nombre,double Marca){
    if(Nombre.StartsWith(TEXT("libro_")))return FAstraLibroFocal::Filmar(A,Nombre,Marca);
    if(Nombre.StartsWith(TEXT("sintesis_")))return AstraParalelos::Filmar(A,Nombre,Marca);
    if(!A.Grabador||Nombre.IsEmpty()||!A.Capitulos.IsValidIndex(A.Actual))return false;
    if(!A.Vista){
        auto D=MakeShared<Vista>();
        if(!D->Mostrar(A,A.Cap().Id,0))return false;
        if(Nombre.StartsWith(TEXT("ensayo_"))){
            D->Comparando=true;
            for(int i=0;i<AstraContraste::NCasos;i++)if(Nombre==FString(TEXT("ensayo_"))+AstraContraste::Caso(i).Clave){D->Caso=i;break;}
        }
        if(Clave(*D)!=Nombre)return false;
        if(!D->Comparando)FAstraLibroFocal::Iniciar(*D);
        A.Vista=D;
        if(!Abrir(A)){A.Vista.Reset();return false;}
    }
    if(!A.Vista->Relato||A.Vista->Relato->Nombre!=Nombre)return false;
    Aplicar(*A.Vista,*A.Vista->Relato,Marca);
    return true;
}
#endif
} // namespace AstraPaseos

void AstraFraseDeUbicacion(FAstraAtlas& A,double Tiempo){
    if(A.Vista&&A.Vista->Relato)AstraPaseos::Aplicar(*A.Vista,*A.Vista->Relato,Tiempo);
}