#include "AstraEnParalelo.h"
#include "AstraCineTorax.h"
#include "AstraDetalleO2.h"
#include "AstraViajeOxigeno.h"
#include "AstraEstudioOptico.h"
#include "AstraReferencias3D.h"
#include "AstraAntebrazo.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"

namespace AstraCuerpoParalelo {
using V=FVector;
using F=FAstraParalelo;
using M=F::FMarco;
using A=FAstraAtlas;
static M Zona(A& a,const FString& id){
    const auto& z=a.Orientacion->GetObjectField(TEXT("zonas"))->GetObjectField(id);
    M m;
    m.Centro=AstraDatos::Vector(z,TEXT("centro"));
    m.Radio=AstraDatos::Vector(z,TEXT("tam"))*.5;
    m.Giro=z->GetNumberField(TEXT("giro"));
    m.Altura=z->GetNumberField(TEXT("altura"));
    if(id==TEXT("piel")||id==TEXT("linfa"))m.Radio=V(6.2,6.2,13.4);
    if(id==TEXT("pulmonar")){m.Centro=V(1.05,.4,48.01);m.Radio=V(8.38,6.15,5.47);}
    return m;
}
}
void FAstraAtlas::MostrarZonaParalela(FAstraPerspectiva& region,int esqueleto){
    auto& a=*this;
    auto* mundo=a.A;
    if(!mundo||region.Periodo==esqueleto)return;
    TArray<FColor> c;c.Init(FColor(0,0,0,255),mundo->Org.Num());
    if(esqueleto)for(int i=432;i<722&&i<c.Num();i++)c[i]=FColor(0,esqueleto*5,6,255);
    for(int i:region.Solidos)if(c.IsValidIndex(i)&&(!region.Referencias||!region.Referencias->Reemplaza(i)))c[i]=FColor(255,0,30,255);
    mundo->CapaAstra(MoveTemp(c));
    static constexpr int grupo[]={0,432,722,1356,1759,1903,2182,2224,2230,2247,2248};
    for(int i=0;i<10;++i){
        bool seleccionado=false;
        for(int k:region.Solidos)if(k>=grupo[i]&&k<grupo[i+1]){seleccionado=true;break;}
        if(a.S[i].IsValid())a.S[i]->SetVisibility(seleccionado);
        if(a.G[i].IsValid())a.G[i]->SetVisibility(i==1&&esqueleto>0);
    }
    region.Periodo=esqueleto;
}
namespace AstraCuerpoParalelo {
static void RegionNueva(F& f,A& a,const FString& nombre){
    using namespace AstraDatos;
    auto& v=*a.Vista;
    if(!v.Preparado){
        v.CapaPrevia=a.Malla.IsValid()&&a.Malla->IsVisible();
        v.Preparado=true;
    }
    if(a.Malla.IsValid())a.Malla->SetVisibility(false);
    f.Region=MakeShared<FAstraPerspectiva>();
    f.Puntos.Reset();f.VistaId=nombre;
    auto& rr=*f.Region;
    TArray<FString> grupos;nombre.ParseIntoArray(grupos,TEXT("+"));
    rr.Zonas=a.Orientacion->GetObjectField(TEXT("zonas"));
    rr.Zona=rr.Zonas->GetObjectField(grupos[0]);
    rr.Ficha=MakeShared<FJsonObject>();
    rr.Ficha->SetStringField(TEXT("zona"),grupos[0]);
    rr.Pos=rr.Destino=1.;rr.Preparado=true;rr.Relato=v.Relato;
    for(const auto& id:grupos){
        const auto& zona=rr.Zonas->GetObjectField(id);
        for(auto& p:zona->GetArrayField(TEXT("ids")))rr.Solidos.AddUnique(int32(p->AsNumber()));
    }
    if(grupos.Num()==1){
        FAstraReferencias3D::Cargar(a,rr);
        if(rr.Referencias){
            int n=0;
            for(auto& s:rr.Referencias->Senales){
                if(n++>=4)break;
                f.Puntos.Add({s.Nombre,s.P,s.Tinte});
            }
        }
        if(grupos[0]==TEXT("piel")||grupos[0]==TEXT("linfa")){
            if(grupos[0]==TEXT("linfa"))f.Puntos.Add({TEXT("Drenaje ilustrado"),V(23.83,1.67,15.1),0x76D7AB});
            f.Puntos.Add({TEXT("Antebrazo izquierdo"),Zona(a,grupos[0]).Centro,0xFFBD91});
        }
    }else{
        // En una vista compuesta las referencias proceden de las mismas piezas
        // del atlas y sus vértices. No se sobreponen mapas de otra persona.
        auto loc=a.Orientacion->HasField(TEXT("_rotulos_locales"))?
            a.Orientacion->GetObjectField(TEXT("_rotulos_locales")):Leer(TEXT("proteinas/regiones.json"));
        if(loc)a.Orientacion->SetObjectField(TEXT("_rotulos_locales"),loc);
        for(const auto& id:grupos){
            if(!loc||!loc->HasField(id))continue;
            const auto& grupo=loc->GetObjectField(id);
            const auto& lista=grupo->GetArrayField(TEXT("puntos"));
            int indice=0;
            if(id==TEXT("pulmon"))indice=1;
            if(id==TEXT("corazon"))indice=2;
            if(id==TEXT("riego"))indice=2;
            if(!lista.IsValidIndex(indice))continue;
            const auto& pt=lista[indice]->AsObject();
            if(!rr.Solidos.Contains(int32(pt->GetIntegerField(TEXT("id")))))continue;
            FString etiqueta=Cadena(pt,TEXT("nombre"));
            if(id==TEXT("pulmon"))etiqueta=TEXT("Pulmón derecho");
            f.Puntos.Add({etiqueta,AstraDatos::Vector(pt,TEXT("p")),uint32(pt->GetIntegerField(TEXT("color")))});
        }
    }
}
}
FAstraParalelo::FMarco FAstraParalelo::Encaje(FAstraAtlas& a,const FString& zona){
    using namespace AstraCuerpoParalelo;
    TArray<FString> z;zona.ParseIntoArray(z,TEXT("+"));
    if(z.IsEmpty())return FMarco{};
    auto marco=Zona(a,z[0]);
    if(z.Num()>1){
        FBox total(ForceInit);
        for(auto& id:z){
            auto b=Zona(a,id);
            total+=b.Centro-b.Radio;total+=b.Centro+b.Radio;
        }
        marco.Centro=total.GetCenter();marco.Radio=total.GetExtent();
        marco.Giro=-82.;marco.Altura=zona.Contains(TEXT("riego"))?1.3:5.;
    }
    return marco;
}
void FAstraParalelo::Colocar(FAstraAtlas& a,double dt){
    using namespace AstraCuerpoParalelo;
    if(!a.Cam.IsValid()||!a.A||!Fichas.IsValidIndex(N))return;
    if(Curso==4){
        if(!Torax)Torax=MakeShared<FAstraCineTorax>();
        Torax->Mostrar(a,*this);return;
    }
    int32 wi=0,hi=0;
    if(auto* pc=a.A->GetWorld()->GetFirstPlayerController())pc->GetViewportSize(wi,hi);
    if(wi<=0||hi<=0)return;
    const double escala=FMath::Min(wi/1480.,hi/900.);
    a.Ancho=wi/escala;a.Alto=hi/escala;a.A->Modo=0;
    if(Curso==3){
        if(!Optica)Optica=MakeShared<FAstraEstudioOptico>();
        XMax=Corte(a.Ancho);Optica->Actualizar(a,*this);return;
    }
    if(Curso==2||Curso==5||Curso>=6){
        if(!DetalleO2)DetalleO2=MakeShared<FAstraDetalleO2>();
        if(DetalleO2->Actualizar(a,*this))return;
        if(!Viaje)Viaje=MakeShared<FAstraViajeOxigeno>();
        Viaje->Actualizar(a,*this);return;
    }
    DetalleO2.Reset();Viaje.Reset();
    const double w=a.Ancho,h=a.Alto,l=Corte(w);
    XMax=l;
    const FString z=Texto(TEXT("zona"));
    if(!Region||VistaId!=z)RegionNueva(*this,a,z);
    auto& region=*Region;
    const auto& relato=*a.Vista->Relato;
    double reloj=relato.T;
    if(region.Referencias)region.Referencias->Preparar(a,region,dt);
    const bool conjunto=z.Contains(TEXT("+"));
    FTejidoAstra::Actualizar(a,region,dt);
    int ant=N;
    while(ant>0&&AstraDatos::Cadena(Fichas[ant-1],TEXT("zona"))==z)--ant;
    const double t=ant==0?reloj:FMath::Max(.0,reloj-relato.Inicio[ant]);
    const double x=FMath::SmoothStep(.0,ant?3.15:6.8,t);
    const int hueso=conjunto?4:FMath::RoundToInt(8.*(1.-FMath::SmoothStep(.08,.91,x)));
    a.MostrarZonaParalela(region,hueso);
    FMarco m=Encaje(a,z);
    const bool distante=m.Radio.GetMax()>58.;
    FMarco inicio;
    if(ant>0){
        const auto previa=Encaje(a,AstraDatos::Cadena(Fichas[ant-1],TEXT("zona")));
        // Un cambio de territorio se abre siempre en un plano que contiene al
        // siguiente órgano. En la misma región se conserva el centro de interés.
        const double distancia=V::Dist(previa.Centro,m.Centro);
        if(distancia<35.){
            inicio.Centro=(previa.Centro+m.Centro)*.5;
            inicio.Radio=previa.Radio.ComponentMax(m.Radio)+.5*(previa.Centro-m.Centro).GetAbs();
            inicio.Giro=previa.Giro;inicio.Altura=previa.Altura;
        }
    }
    if(m.Giro>55.&&inicio.Giro<0.)inicio.Giro=90.;
    if(distante)inicio.Giro=-67.;
    double paneo=(distante?7.:13.)*FMath::Sin(t*.216);
    const double angulo=inicio.Giro+FMath::FindDeltaAngleDegrees(inicio.Giro,m.Giro)*x+paneo+Giro;
    const double altura=FMath::Clamp(FMath::Lerp(inicio.Altura,m.Altura,x)+Eleva,-78.,78.);
    const FRotator rot(-altura,angulo,0.);
    const FRotationMatrix matriz(rot);
    Frente=rot.Vector();Derecha=matriz.GetScaledAxis(EAxis::Y);Arriba=matriz.GetScaledAxis(EAxis::Z);
    Focal=w*.5/FMath::Tan(FMath::DegreesToRadians(a.Cam->GetCameraComponent()->FieldOfView*.5));
    const double dx=(l*.5-w*.5)/Focal,dy=(h*.5-(h-43.)*.5)/Focal;
    const double ax=.416*l,ay=.435*(h-384.);
    auto ajustar=[&](V ext){
        double real=0.;
        for(int i=0;i<8;i++){
            V q((i&1)?ext.X:-ext.X,(i&2)?ext.Y:-ext.Y,(i&4)?ext.Z:-ext.Z);
            const double f=q|Frente;
            const double px=FMath::Abs((q|Derecha)-dx*f),py=FMath::Abs((q|Arriba)-dy*f);
            real=FMath::Max(real,Focal*FMath::Max(px/ax,py/ay)-f);
        }
        return FMath::Max(6.,real);
    };
    const double a0=ajustar(inicio.Radio),a1=ajustar(m.Radio);
    const double dist=a0*FMath::Pow(a1/a0,x);
    const V centro=m.Centro+(inicio.Centro-m.Centro)*((1.-x)*dist/a0);
    const double acercar=distante?.982:1.-.075*FMath::SmoothStep(3.2,12.,t);
    Pos=centro-(Frente+Derecha*dx+Arriba*dy)*(dist*acercar/Zoom);
    a.Cam->SetActorLocationAndRotation(Pos,rot);
}
