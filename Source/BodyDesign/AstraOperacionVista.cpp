#include "AstraOperacion.h"
#include "AstraAbdomenRespira.h"
#include "AstraSensorACT.h"
#include "AstraAntitrombina.h"
#include "AstraPantalla.h"
#include "Circulacion.h"
#include "AstraLibroFocal.h"
#include "AstraAccesoTorax.h"
#include "AstraViaETE.h"
#include "AstraInjerto.h"
#include "AstraOrganosBypass.h"
#include "AstraTonoVascular.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

using OP=FAstraOperacion;
void OP::Capas(A& a,bool mixto){
    // El atlas tiene dos pases de material por nivel. No se inventa un cuerpo para la apertura.
    static constexpr int32 Off[]={0,432,722,1356,1759,1903,2182,2224,2230,2247,2248};
    const bool cuerpo=Enlace<0&&Es(TEXT("cuerpo"));
    const double pelar=cuerpo?FMath::SmoothStep(1.56,2.57,Local):0.;
    const double acercar=cuerpo?FMath::SmoothStep(3.11,4.75,Local):0.;
    const int32 velo=FMath::RoundToInt32((1.-pelar)*9.),fugas=FMath::RoundToInt32((1.-acercar)*14.);
    TArray<int32> nueva=a.E.Organos;
    nueva.Add(-100-(mixto?500:0)-(Portada()?400:0)-velo*16-fugas);
    if(a.UltimaCapa==nueva)return;
    a.UltimaCapa=MoveTemp(nueva);
    TArray<FColor> col;col.Init(FColor(0,0,0,255),a.NumeroDePiezasFoco());
    bool opaco[10]={},eco[10]={};
    auto capa=[&](int32 id,bool firme,int32 transmision,int32 enfasis=0){
        if(!col.IsValidIndex(id)||(!firme&&!transmision))return;
        col[id]=firme?FColor(255,0,enfasis,255):FColor(0,transmision,enfasis,255);
        for(int32 j=0;j<10;j++)if(id>=Off[j]&&id<Off[j+1]){
            if(firme)opaco[j]=true;else eco[j]=true;break;
        }
    };
    for(int32 id:a.E.Organos)capa(id,!(mixto&&id>=2242&&id<=2246),78,mixto?15:2);
    if(Portada()||cuerpo){
        if(velo==9){
            for(int32 i=0;i<2247;i++)capa(i,true,0);
        }else if(velo>0){
            for(int32 j=0;j<432;j++)capa(j,false,velo*21);
            for(int32 i=432;i<2247;i++)capa(i,true,0);
        }else if(fugas>0){
            for(int32 i=432;i<722;i++)capa(i,false,fugas*5);
            for(int32 i=722;i<1759;i++)capa(i,fugas==14,fugas*12,7);
            for(int32 i=2242;i<=2246;i++)capa(i,false,fugas*9);
            for(int32 i:{2054,1963,2052})capa(i,fugas==14,fugas*14);
        }
        if(velo)capa(2247,false,velo*3);
    }
    a.ActualizarPiezasFoco(MoveTemp(col));
    for(int32 i=0;i<10;i++){
        if(a.S[i].IsValid())a.S[i]->SetVisibility(opaco[i]);
        if(a.G[i].IsValid())a.G[i]->SetVisibility(eco[i]);
    }
}
void OP::Geometria(A& a){
    if(!a.A||!a.Cam.IsValid()||!a.Malla.IsValid())return;
    int32 w=0,h=0;
    if(auto* pc=a.A->GetWorld()->GetFirstPlayerController())pc->GetViewportSize(w,h);
    if(w>0&&h>0){
        const double sc=FMath::Min(w/1480.,h/900.);
        An=a.Ancho=w/sc;Al=a.Alto=h/sc;
    }
    const bool cine=a.Grabador&&a.VistaLimpia;
    auto& e=a.E;
    const auto& paso=N();
    const bool portada=Portada();
    const bool cortina=Enlace>=0?Enlace==2:paso.Modelo==TEXT("organos")&&!paso.Fase;
    PW=An*(portada?.461: .546);PH=Al-(portada?94.:cine?157.:251.);
    PX=PW*.5;PY=PH*.5+(portada?43.:cine?69.:92.);
    FVector centro(0.,0.,2.);
    double alto=202.,giro=-90.,eleva=0.;
    if(Lector.Activa()){
        if(GrupoEstudio()){
            const auto avance=Estudio.Viaje();
            AstraInjerto::Caudal(e,Estudio.Sonda?4:3,.49,Estudio.RelojModelo(),avance.Injerto,avance.Nativa,avance.Distal,centro,alto,giro,eleva,AstraCircuitoPuente::Contraccion(Estudio.RelojModelo()));
        }else if(Lector.Gong){
            // Las trazas tienen su propio eje horizontal sin segundos. El latido del modelo es independiente.
            AstraInjerto::Construir(e,Lector.Resultado()?9:8,Lector.Resultado()?.427:.375,Lector.Reloj,centro,alto,giro,eleva);
        }else if(!Lector.Angio()){
            AstraInjerto::Construir(e,16,.62,Lector.Reloj,centro,alto,giro,eleva);
        }else if(Lector.Pared){
            AstraTonoVascular::Construir(e,3,1.-Lector.Tono(),Lector.Reloj,centro,alto,giro,eleva);
        }else AstraInjerto::Calibre(e,Lector.Tono(),Lector.Reloj,centro,alto,giro,eleva);
    }else if(ClaseAbdomen){
        const auto& vista=Abdomen.Vista;
        AstraAbdomenRespira::Construir(e,vista.Plano,vista.Vista,vista.Carga,vista.Fase().Expansion,centro,alto,giro,eleva);
    }else if(Enlace>=0){
        const double pulsoVivo=Vivo.U.Acoplar?AstraOrganosEnRed::Pulso(ResultadoCiclo,Reloj):
            AstraCircuitoPuente::Contraccion(Reloj)*FMath::Clamp(Vivo.U.Sistole/70.,0.,1.);
        if(CorteRed&&Enlace==2&&Vivo.U.Acoplar){
            // Mismo plano y mismas referencias que en la comparación ecográfica.
            // Se usa la fase del circuito, sin sustituirla por el vídeo de otra persona.
            AstraInjerto::Caudal(e,10,.5,Reloj,Viaje.X,Viaje.Y,Viaje.Z,centro,alto,giro,eleva,pulsoVivo);
        }else if(Enlace==0||Enlace==5){
            const bool sensor=Enlace==5;
            double u=.49;
            // En la primera frase se sigue la rama hasta la sonda. Las dos cámaras
            // comparten la misma pose en u=1 de la unión y u=0 de la sonda.
            if((Demostracion||MantenerEncuadre)&&!ClaseLatido&&Frase==0){
                u=sensor?.49*FMath::SmoothStep(3.83,4.99,a.Tiempo):
                    .49+.51*FMath::SmoothStep(2.63,3.83,a.Tiempo);
            }
            AstraInjerto::Caudal(e,sensor?4:3,u,Reloj,Viaje.X,Viaje.Y,Viaje.Z,centro,alto,giro,eleva,pulsoVivo);
        }
        else if(Enlace==1)AstraInjerto::Calibre(e,Vivo.U.Tono,Reloj,centro,alto,giro,eleva);
        else{
            AstraOrganosBypass::Construir(e,Enlace-2,.92,Reloj,centro,alto,giro,eleva,Vivo.U.Aorta,Vivo.U.Venosa,Vivo.U.Auricula,pulsoVivo,true);
        }
    }else if(portada){
        giro+=8.5*FMath::Sin(Reloj*.18);
    }else if(paso.Modelo==TEXT("cuerpo")){
        const double z1=FMath::SmoothStep(1.42,2.74,Local),z2=FMath::SmoothStep(3.0,5.04,Local);
        const FVector torax(0.,1.1,44.85);
        FVector hasta(2.12,2.85,45.32);
        double campo=16.7,rotacion=-113.,ang=12.;
        if(Local>=1.72){
            AstraInjerto::Construir(e,0,0.,Reloj,hasta,campo,rotacion,ang);
            if(Local<4.54)e.Rotulos.Reset();
        }
        if(Local<1.72){
            e.Rotulo(FVector(17.,6.,53.),TEXT("Izquierda del paciente"),1,.0,0x82E6CC);
            e.Rotulo(FVector(-17.,6.,53.),TEXT("Derecha"),-1,.0,0xAECAEC);
        }else if(Local<4.54){
            if(Local<3.49){
                e.Rotulo(FVector(-8.,6.,49.),TEXT("Pulmón derecho"),-1,.0,0x9CC3ED);
                e.Rotulo(FVector(.12,10.55,50.),TEXT("Esternón"),1,.0,0xF4CB97);
            }
            e.Rotulo(FVector(2.7,5.2,43.98),TEXT("Corazón"),1,0.,0xF59384);
        }
        centro=FMath::Lerp(FMath::Lerp(centro,torax,z1),hasta,z2);
        alto=202.*FMath::Pow(36./202.,z1)*FMath::Pow((campo*1.128)/36.,z2);
        giro=FMath::Lerp(-90.,rotacion,z2);eleva=z2*ang;
    }else if(paso.Modelo==TEXT("torax")){
        AstraAccesoTorax::Construir(e,paso.Fase,U,Reloj,centro,alto,giro,eleva);
    }else if(paso.Modelo==TEXT("via")){
        AstraViaETE::Construir(e,paso.Fase,U,Reloj,centro,alto,giro,eleva);
    }else if(paso.Modelo==TEXT("organos")){
        AstraOrganosBypass::Construir(e,paso.Fase,U,Reloj,centro,alto,giro,eleva,-1.,-1.,-1.,
            AstraCircuitoPuente::Contraccion(Reloj)*(Es(TEXT("aporte"))?1.-EstadoOrgano*26./70.:1.),true);
    }else if(paso.Modelo==TEXT("tono")){
        AstraTonoVascular::Construir(e,paso.Fase,U,Reloj,centro,alto,giro,eleva);
    }else if(Es(TEXT("heparina"))&&AstraSensorACT::Grupo(Local)==1){
        if(!AstraAntitrombina::Construir(e,Local,Reloj,centro,alto,giro,eleva)){
            // Nunca presentar otra estructura ni una geometría sustituta como si fuera el cristal.
            centro=FVector::ZeroVector;alto=1.2e-6;
        }
    }else if(Es(TEXT("heparina"))&&AstraSensorACT::Grupo(Local)==2){
        AstraSensorACT::Construir(e,Local,centro,alto,giro,eleva);
    }else if(GrupoEstudio()){
        const auto dv=Narrado.Viaje();
        const double dur=Narrado.RelojModelo();
        AstraInjerto::Caudal(e,Narrado.Sonda?4:3,.49,dur,dv.Injerto,dv.Nativa,dv.Distal,centro,alto,giro,eleva,AstraCircuitoPuente::Contraccion(dur));
    }else if(paso.Modelo==TEXT("injerto")){
        int32 modo=paso.Fase;
        if(Es(TEXT("segmento")))modo=Evaluacion>.46?11:10;
        if(Es(TEXT("reevaluacion")))modo=16;
        // Comparar el mismo corte de la unión. Solo varían el reloj y las tres corrientes.
        if(Caso==3)modo=3;
        const double cuadro=Caso||Es(TEXT("registro"))?.49:U;
        if(modo==3||modo==4)AstraInjerto::Caudal(e,modo,cuadro,Reloj,Viaje.X,Viaje.Y,Viaje.Z,centro,alto,giro,eleva);
        else AstraInjerto::Construir(e,modo,U,Reloj,centro,alto,giro,eleva);
        if((modo==6||modo==7||modo==10||modo==11)&&Parte>=0){
            FocoCM=AstraInjerto::ReferenciaETE(Parte,Reloj);
            centro=FMath::Lerp(centro,FocoCM,.42);
            alto*=.885;
        }
    }
    if(Enlace<0&&Es(TEXT("territorio")))alto*=1.+.128*(1.-FMath::SmoothStep(.10,.48,U));
    if(Enlace<0&&Es(TEXT("plano"))){
        const int indice=Parte>=0?Parte:Frase<4?0:Frase==4?1:Frase==5?2:3;
        if(indice>=2){
            for(auto& r:e.Rotulos)if(r.Texto==TEXT("Aurícula izquierda")){
                r.Texto=indice==2?TEXT("Válvula mitral"):TEXT("Ventrículo izquierdo");
                r.Ancla=AstraInjerto::ReferenciaETE(indice,Reloj);r.Color=0xFFCA86;
            }
        }
    }
    Capas(a,cortina);
    if(Foco>.0001){
        for(const auto& r:e.Rotulos)if(r.Texto==NombreParte){FocoCM=r.Ancla;break;}
        centro=FMath::Lerp(centro,FocoCM,Foco);alto*=FMath::Pow(.575,Foco);
    }
    // Compensar la cámara descentrada con la matriz de proyección real del motor.
    const double focal=.5*An/FMath::Tan(FMath::DegreesToRadians(a.Cam->GetCameraComponent()->FieldOfView*.5));
    const FRotator rot(-FMath::Clamp(eleva+a.Elevacion,-89.99,89.99),giro+a.Giro,0.);
    const FRotationMatrix ejes(rot);
    const FVector frente=rot.Vector(),der=ejes.GetScaledAxis(EAxis::Y),arr=ejes.GetScaledAxis(EAxis::Z);
    AltoCM=FMath::Max(1.e-9,alto/Acercar)*FMath::Max(1.,PH*1.04/PW);
    const double distancia=focal*AltoCM/PH;
    const FVector ojo=centro-(frente+der*((PX-.5*An)/focal)+arr*((.5*Al-PY)/focal))*distancia;
    const double esc=e.Organos.IsEmpty()&&!portada&&!Es(TEXT("cuerpo"))&&AltoCM<18.?31./AltoCM:1.;
    auto* mesh=a.Malla.Get();
    FAstraLibroFocal::Transferir(e.Piel[0],mesh,Material.IsValid(),centro,centro,esc,AltoCM,0);
    FAstraLibroFocal::Transferir(e.Piel[1],mesh,false,centro,centro,esc,AltoCM,1);
    mesh->SetVisibility(!e.Piel[0].V.IsEmpty()||!e.Piel[1].V.IsEmpty());
    a.Cam->SetActorLocationAndRotation(esc==1.?ojo:(ojo-centro)*esc,rot);
    auto proyectar=[&](const FVector& punto){
        const FVector v=punto-ojo;const double z=v|frente;
        if(z<=0.)return FVector2D(-1.,-1.);
        return FVector2D(.5*An+focal*(v|der)/z,.5*Al-focal*(v|arr)/z);
    };
    Anclas.Reset();
    for(const auto& r:e.Rotulos)Anclas.Add(proyectar(r.Ancla));
    if(Enlace<0&&paso.Modelo==TEXT("injerto")&&(paso.Fase==6||paso.Fase==7||paso.Fase==10||paso.Fase==11))
        for(int i=0;i<=5;i++)Anclas.Add(proyectar(AstraInjerto::ReferenciaETE(i,Reloj)));
    if(portada)Anclas.Add(proyectar(FVector(2.55,10.,44.6)));
}

