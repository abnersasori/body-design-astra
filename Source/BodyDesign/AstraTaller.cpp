#include "AstraTaller.h"
#include "AstraRetornoCardio.h"
#include "AstraSitio.h"
#include "AstraFormas.h"
#include "AstraBuscaTalleres.h"
#include "AstraArbol.h"
#include "AstraRealidad.h"
#include "AstraPantalla.h"
#include "Circulacion.h"
#include "AudioDevice.h"
#include "Kismet/GameplayStatics.h"

bool AstraAnclaEstudio(FAstraPintor&,const FString&,FVector2D&,FVector2D&);
// La película y la guía interactiva leen el mismo reloj de frases y llaman
// los mismos mandos que el ratón. El taller se dibuja en tiempo real.
struct FAstraTaller {
    struct FEvento {
        FString Control,Objetivo;
        double Instante=0.,Frac=.5,X=0.,Y=0.,An=0.,Al=0.,Mantener=3.65;
        bool Punto=false;
    };
    FString Id,Panel,Titulo;
    TArray<FString> Voz;
    TArray<double> Inicio;
    TArray<FEvento> Eventos;
    TArray<uint8> PCM;
    int32 Proximo=0,Frase=0;
    double T=0.,Duracion=0.;
    bool Pausa=false,Final=false;
};

namespace AstraTaller {
using A=FAstraAtlas;
using P=FAstraPintor;
using R=FAstraTaller;
using namespace AstraDatos;
static FString Para(const FString& panel){
    if(panel==TEXT("aumentada"))return TEXT("taller_mesa");
    if(panel==TEXT("lupa_molecula"))return TEXT("taller_molecula_");
    if(panel==TEXT("piezas"))return TEXT("taller_formas");
    if(panel==TEXT("lupa_arbol"))return TEXT("taller_arbol");
    if(panel==TEXT("lupa_aire"))return TEXT("taller_aire");
    if(panel==TEXT("aula.publicacion"))return TEXT("taller_estudio_");
    if(panel==TEXT("lupa_cardio"))return TEXT("taller_cardio");
    if(panel==TEXT("lupa_musculo"))return TEXT("taller_musculo");
    if(panel==TEXT("lupa_renal"))return TEXT("taller_renal");
    return {};
}
static bool Leer(R& D){
    FString S;TSharedPtr<FJsonObject> j;
    if(!FFileHelper::LoadFileToString(S,*Ruta(D.Id+TEXT(".json")))||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S),j))return false;
    D.Titulo=Cadena(j,TEXT("titulo"));D.Panel=Cadena(j,TEXT("panel"));
    if(D.Panel==TEXT("lupa_molecula")){
        if(!D.Id.StartsWith(TEXT("taller_molecula_")))return false;
    }else if(D.Panel==TEXT("aula.publicacion")){
        if(!D.Id.StartsWith(TEXT("taller_estudio_")))return false;
    }else if(Para(D.Panel)!=D.Id)return false;
    D.Duracion=j->GetNumberField(TEXT("duracion"));
    for(auto& i:j->GetArrayField(TEXT("frases")))D.Voz.Add(i->AsString());
    for(auto& i:j->GetArrayField(TEXT("inicio")))D.Inicio.Add(i->AsNumber());
    for(auto& i:j->GetArrayField(TEXT("eventos"))){
        const auto& d=i->AsObject();
        R::FEvento& e=D.Eventos.AddDefaulted_GetRef();
        e.Instante=d->GetNumberField(TEXT("t"));
        e.Control=Cadena(d,TEXT("c"));
        e.Objetivo=Cadena(d,TEXT("d"),e.Control);
        d->TryGetNumberField(TEXT("f"),e.Frac);
        d->TryGetNumberField(TEXT("m"),e.Mantener);
        e.Punto=d->TryGetNumberField(TEXT("x"),e.X)&&d->TryGetNumberField(TEXT("y"),e.Y);
        d->TryGetNumberField(TEXT("w"),e.An);d->TryGetNumberField(TEXT("h"),e.Al);
    }
    if(!D.Inicio.Num()||D.Inicio.Num()!=D.Voz.Num()||D.Duracion<=0.)return false;
    FFileHelper::LoadFileToArray(D.PCM,*Ruta(D.Id+TEXT(".pcm")));
    return true;
}
static void Sonar(A& a,R& d){
    a.PararVoz();
    if(!a.Voz||a.Silenciar||a.Grabador||d.Pausa||d.Final)return;
    const int32 desde=2*FMath::RoundToInt32(d.T*22050.);
    if(!d.PCM.IsValidIndex(desde))return;
    a.Onda.Reset(NewObject<USoundWaveProcedural>(a.A));
    a.Onda->SetSampleRate(22050);a.Onda->NumChannels=1;a.Onda->Duration=float(d.Duracion-d.T)+.15f;
    a.Onda->bLooping=false;a.Onda->SoundGroup=SOUNDGROUP_Voice;
    a.Onda->QueueAudio(d.PCM.GetData()+desde,d.PCM.Num()-desde);
    a.Sonido.Reset(UGameplayStatics::CreateSound2D(a.A,a.Onda.Get(),1.f,1.f,0.f,nullptr,false,false));
    if(a.Sonido.IsValid()){a.Sonido->bIsUISound=true;a.Sonido->Play();}
}
static void Aplicar(A& a,R& d,double t){
    d.T=FMath::Clamp(t,0.,d.Duracion);
    while(d.Proximo<d.Eventos.Num()&&d.Eventos[d.Proximo].Instante<=d.T){
        const auto& e=d.Eventos[d.Proximo++];
        a.RelojMesa=e.Instante;
        if(d.Panel==TEXT("lupa_molecula")&&e.Control.StartsWith(TEXT("mol.")))
            AstraSitio::Tocar(a,e.Control,e.Frac);
        if(d.Panel==TEXT("piezas")){
            if(e.Control==TEXT("formas.orbita"))a.Giro=FMath::Clamp(e.Frac,0.,1.)*360.-180.;
            else if(e.Control.StartsWith(TEXT("formas.")))a.MandoPieza(e.Control);
        }
        if(d.Panel==TEXT("aula.publicacion")&&(e.Control==TEXT("publicacion.a")||e.Control==TEXT("publicacion.b")))
            a.Explorar(e.Control,e.Frac);
        if(d.Panel==TEXT("aumentada")&&e.Control.StartsWith(TEXT("ra."))&&e.Control!=TEXT("ra.camara")&&e.Control!=TEXT("ra.confirmar"))
            AstraRealidad::Tocar(a,e.Control,e.Frac);
        else if(e.Control.StartsWith(TEXT("arbol."))||e.Control.StartsWith(TEXT("mus."))||e.Control.StartsWith(TEXT("aire."))||
            e.Control.StartsWith(TEXT("lupa."))||e.Control.StartsWith(TEXT("lcrm_")))
            a.Explorar(e.Control,e.Frac);
    }
    a.RelojMesa=d.T;
    while(d.Frase+1<d.Inicio.Num()&&d.T>=d.Inicio[d.Frase+1])++d.Frase;
    if(d.T>=d.Duracion){d.Final=d.Pausa=true;a.PararVoz();}
}
static void Empezar(A& a,R& d,double t){
    FString volver=a.ContextoPrevio;
    a.RelojMesa=0.;
    if(d.Panel==TEXT("lupa_musculo"))a.LupaMusculo.Reset();
    if(d.Panel==TEXT("lupa_aire"))a.LupaAire.Reset();
    if(d.Panel==TEXT("lupa_renal"))a.LupaRenal.Reset();
    if(d.Panel==TEXT("piezas"))a.MandoPieza(TEXT("formas.ir.2242"));
    else if(d.Panel==TEXT("aumentada"))AstraRealidad::PrepararGuia(a);
    else a.Explorar(d.Panel,.5);
    a.ContextoPrevio=volver;
    d.Proximo=d.Frase=0;d.Pausa=d.Final=false;
    Aplicar(a,d,t);
    Sonar(a,d);
}
bool Iniciar(A& a,const FString& id,int32 InicioFrase){
    FString k=Para(a.Panel);
    if(a.Panel==TEXT("lupa_molecula"))k+=AstraSitio::Clave(a);
    if(a.Panel==TEXT("aula.publicacion"))k+=a.Vinculo(TEXT("alteracion"));
    if(!k.Len()||(id.Len()&&id!=k))return false;
    auto d=MakeShared<R>();d->Id=k;
    if(!Leer(*d))return false;
    if(InicioFrase>=0&&!d->Inicio.IsValidIndex(InicioFrase))return false;
    a.Taller=d;
    Empezar(a,*d,InicioFrase>=0?d->Inicio[InicioFrase]+.0001:0.);
    return true;
}
void Cerrar(A& a){
    if(!a.Taller)return;
    a.SigueTaller=false;a.PararVoz();a.Taller.Reset();a.RelojMesa=-1.;
}
bool Terminado(const A& a){return a.Taller&&a.Taller->Final;}
bool EnMarcha(const A& a){return a.Taller&&a.Taller->Panel==a.Panel&&!a.Taller->Pausa;}
FString Posicion(const A& a,int32& frase){
    frase=-1;
    if(a.Taller&&a.Taller->Panel==a.Panel){frase=a.Taller->Frase;return a.Taller->Id;}
    return a.Cap().Id;
}
bool Tocar(A& a,const FString& orden){
    if(orden==TEXT("tutor.iniciar"))return Iniciar(a);
    if(!a.Taller)return false;
    R& d=*a.Taller;
    if(orden==TEXT("tutor.libre")){Cerrar(a);return true;}
    if(orden==TEXT("tutor.pausa")||orden==TEXT("pausa")){
        if(d.Final){Empezar(a,d,0.);return true;}
        d.Pausa=!d.Pausa;
        a.RelojSonoro=-1.;
        if(a.Sonido.IsValid())a.Sonido->SetPaused(d.Pausa);else if(!d.Pausa)Sonar(a,d);
        return true;
    }
    if(orden==TEXT("tutor.sig")||orden==TEXT("tutor.ant")||orden==TEXT("posfrase")||orden==TEXT("prevfrase")){
        int32 i=d.Frase+((orden==TEXT("tutor.sig")||orden==TEXT("posfrase"))?1:-1);
        Empezar(a,d,d.Inicio[FMath::Clamp(i,0,d.Inicio.Num()-1)]+.0001);
        return true;
    }
    if(orden==TEXT("voz")){a.Voz=!a.Voz;Sonar(a,d);return true;}
    // Un clic en cualquier mando ordinario entrega el control al estudiante.
    Cerrar(a);
    return false;
}
void Paso(A& a,double dt,double cine){
    if(!a.Taller)return;
    auto& d=*a.Taller;
    if(a.Panel!=d.Panel){Cerrar(a);return;}
    if(cine>=0.){Aplicar(a,d,cine);return;}
    if(d.Pausa||a.Grabador)return;
    double delta=FMath::Clamp(dt,0.,.35);
    if(a.Sonido.IsValid()&&a.Sonido->IsPlaying()&&a.Onda.IsValid()){
        if(auto* disp=a.A->GetWorld()->GetAudioDeviceRaw()){
            double now=disp->GetInterpolatedAudioClock();
            if(a.RelojSonoro>=0.&&now>a.RelojSonoro)delta=FMath::Min(.35,now-a.RelojSonoro);
            a.RelojSonoro=now;
        }
        const double leido=(d.PCM.Num()-a.Onda->GetAvailableAudioByteCount())/44100.;
        if(leido>d.T+delta+.56)delta=FMath::Max(delta,leido-.18-d.T);
        if(d.T+delta>leido+.38)delta=FMath::Max(0.,leido+.38-d.T);
    }
    Aplicar(a,d,d.T+delta);
}
static void Senalar(P& p,const R& d){
    if(d.Proximo<1)return;
    using V=FVector2D;
    const auto& e=d.Eventos[d.Proximo-1];
    const double x=d.T-e.Instante;
    if(x<0.||x>e.Mantener)return;
    V cen(-1.,-1.),lado(.0);
    if(d.Panel==TEXT("aula.publicacion")){
        if(!AstraAnclaEstudio(p,e.Objetivo,cen,lado))return;
    }else if(d.Panel==TEXT("lupa_arbol")&&AstraArbol::Foco(p,e.Objetivo,cen,lado)){
        // Los puntos se recalculan en coordenadas de Slate al cambiar el encuadre.
    }else if(d.Panel==TEXT("lupa_molecula")&&AstraSitio::Foco(p,e.Objetivo,cen,lado)){
        // El recuento de centros se vuelve a situar al cambiar la resolución.
    }else if(d.Panel==TEXT("piezas")&&AstraFormas::Foco(p,e.Objetivo,cen,lado)){
        // Anclajes del inspector de volúmenes y de la sección.
    }else if(e.Punto){
        // Coordenadas normalizadas respecto de la mesa, sin la cabecera.
        cen=V(e.X*p.W/1600.,65.+(e.Y-65.)*(p.H-65.)/835.);
        lado=V(e.An*p.W/1600.,e.Al*(p.H-65.)/835.);
    }else{
        for(auto& r:p.A.Areas)if(r.Codigo==e.Objetivo){
            const auto& b=r.Caja;
            double an=b.Right-b.Left;
            cen=V(b.Left+an*(an>250.?e.Frac:.5),.5*(b.Top+b.Bottom));
            lado=an>250.?V(0.,0.):V(an+9.,b.Bottom-b.Top+8.);
        }
    }
    if(cen.X<0.||cen.Y<66.)return;
    double f=FMath::SmoothStep(0.,.22,x)*(1.-FMath::SmoothStep(e.Mantener-.51,e.Mantener,x));
    const double pulso=.5-.5*FMath::Cos(UE_DOUBLE_PI*1.26*x);
    const uint32 tinta=0xFFCA7E;
    if(lado.X>0.){
        for(int a:{-1,1})for(int b:{-1,1}){
            V z=cen+(.5+.015*(1.-f))*V(lado.X*a,lado.Y*b);
            double largo=FMath::Min(24.,lado.GetMin()*.36);
            p.Linea2(z.X,z.Y,z.X-a*largo,z.Y,tinta,2.45,float(f));
            p.Linea2(z.X,z.Y,z.X,z.Y-b*largo,tinta,2.45,float(f));
        }
        return;
    }
    for(int i=0;i<2;i++){
        TArray<V> linea;
        const double rad=(i?16.+7.*pulso:11.)+(1.-f)*4.;
        for(int j=0;j<=42;j++){
            double ang=UE_DOUBLE_PI*j/21.;
            linea.Add((cen+V(FMath::Cos(ang),FMath::Sin(ang))*rad)*p.S);
        }
        FSlateDrawElement::MakeLines(p.L,++p.Z,p.G.ToPaintGeometry(),linea,ESlateDrawEffect::None,AstraColor(tinta,float(f*(i?.8-.43*pulso:1.))),true,float((i?1.6:2.15)*p.S));
    }
}
void Dibujar(P& p){
    auto& a=p.A;
    if(!a.Taller)return;
    auto& d=*a.Taller;
    Senalar(p,d);
    a.Areas.RemoveAll([](const FAstraPick& b){return b.Caja.Top<65.;});
    p.Caja(0.,0.,p.W,65.,0x081824);
    const bool peli=a.Grabador.IsValid();
    double W=p.W-(peli?26.:496.);
    if(!AstraBuscaTalleres::RotuloRegreso(p)){
        p.Txt(25,8,FString::Printf(TEXT("ASTRA     /     GUÍA    %02d · %02d"),d.Frase+1,d.Voz.Num()),10,p.Menta,true,210);
        if(!AstraRetornoCardio::Boton(p,true))p.Txt(24,29,d.Titulo,13,p.Blanco,true,205);
    }
    p.Caja(247,11,1,41,0x314D5E);
    const FString& texto=d.Voz[d.Frase];
    int tam=peli?16:14;
    bool dos=p.Mide(texto,tam)>W-274;
    p.Parrafo(267,dos?3.:17.,W-274,texto,tam,p.Blanco,2,true);
    if(!peli){
        p.Boton(p.W-488,13,87,37,TEXT("Mapa   M"),TEXT("ver.ubicacion"),false,11,p.Menta);
        p.Boton(p.W-394,13,47,37,TEXT("‹"),TEXT("tutor.ant"),false,16);
        p.Boton(p.W-340,13,98,37,d.Final?TEXT("Repetir"):d.Pausa?TEXT("Seguir"):TEXT("Pausa"),TEXT("tutor.pausa"),true,11);
        p.Boton(p.W-235,13,47,37,TEXT("›"),TEXT("tutor.sig"),false,16);
        p.Boton(p.W-181,13,156,37,TEXT("Explorar libremente"),TEXT("tutor.libre"),false,11,p.Menta);
    }
    p.Caja(0.,61.,p.W,4.,0x183543);
    p.Caja(0.,61.,p.W*d.T/d.Duracion,3.,p.Menta);
}
}

