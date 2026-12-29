#include "AstraEstudioOptico.h"
#include "AstraTejidoOptico.h"
#include "AstraPanelParalelo.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "HAL/PlatformApplicationMisc.h"
#include "IImageWrapperModule.h"
#include "ImageCore.h"
#include "Math/RotationMatrix.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"

namespace AstraRegistro {
using V=FVector;
using J=FAstraParalelo::J;
// Cada archivo contiene los cuadros íntegros de un único registro.
// Se decodifica a demanda para desplazar el cursor en cualquier dirección.
struct FRecorte{
    FUpdateTextureRegion2D Region;
    FImage Imagen;
    FRecorte(int x,int y):Region(0,0,0,0,x,y){}
};
static bool NombreSeguro(const FString& s){
    if(s.Len()<3||s.Len()>90)return false;
    for(auto c:s)if(!(FChar::IsLower(c)||FChar::IsDigit(c)||c==TCHAR('_')))return false;
    return !s.Contains(TEXT(".."));
}
}
struct FAstraEstudioOptico::FRegistro{
    FString Clave;
    TArray<uint8> Datos;
    TArray<uint32> Offset;
    TStrongObjectPtr<UTexture2D> Textura;
    FSlateBrush Marco;
    IImageWrapperModule* Lector=nullptr;
    int An=0,Al=0,N=0,Actual=-1;
    double Duracion=0.;
    bool Abrir(const FString& s){
        Clave=s;
        if(!AstraRegistro::NombreSeguro(s))return false;
        FString path=AstraDatos::Ruta(TEXT("origenes/diag_")+s+TEXT(".bin"));
        const int64 tam=IFileManager::Get().FileSize(*path);
        if(tam<58||tam>60*1024*1024||!FFileHelper::LoadFileToArray(Datos,*path)||Datos.Num()!=tam)return false;
        if(FMemory::Memcmp(Datos.GetData(),"ASTOPT01",8))return false;
        uint32 h[6];FMemory::Memcpy(h,Datos.GetData()+8,sizeof(h));
        if(h[0]!=1||!h[1]||h[1]>4096||!h[2]||h[2]>4096||!h[3]||h[3]>155||h[5]!=tam)return false;
        An=h[1];Al=h[2];N=h[3];Duracion=h[4]*1.e-6;
        if((N>1&&Duracion<.02)||(N==1&&Duracion>.0001))return false;
        if(32+4*(N+1)>=tam)return false;
        Offset.SetNum(N+1);
        FMemory::Memcpy(Offset.GetData(),Datos.GetData()+32,(N+1)*4);
        if(Offset[0]!=32u+4u*(N+1u)||Offset[N]!=tam)return false;
        for(int i=1;i<=N;i++)if(Offset[i-1]>=Offset[i]||Offset[i]-Offset[i-1]<8)return false;
        Lector=FModuleManager::LoadModulePtr<IImageWrapperModule>(TEXT("ImageWrapper"));
        return Lector!=nullptr;
    }
    bool Ir(double t){
        if(!Lector||!N)return false;
        int i=N==1?0:FMath::Clamp(FMath::FloorToInt(FMath::Frac(FMath::Max(0.,t)/Duracion)*N),0,N-1);
        if(i==Actual)return Textura.IsValid();
        Actual=-1;
        const int a=Offset[i],bytes=Offset[i+1]-a;
        auto cargar=MakeShared<AstraRegistro::FRecorte,ESPMode::ThreadSafe>(An,Al);
        auto& pix=cargar->Imagen;
        if(!Lector->DecompressImage(Datos.GetData()+a,bytes,pix)||pix.NumSlices!=1||pix.SizeX!=An||pix.SizeY!=Al)return false;
        if(pix.Format!=ERawImageFormat::BGRA8||pix.GammaSpace!=EGammaSpace::sRGB)
            pix.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        if(pix.RawData.Num()!=int64(An)*Al*4)return false;
        // Se mantiene el fondo de la figura. Si el PNG trae transparencia,
        // se compone sobre papel blanco para conservar las letras oscuras.
        if(N==1)for(int k=0;k<An*Al*4;k+=4){
            uint8* ptr=pix.RawData.GetData()+k;
            if(ptr[3]==255)continue;
            int op=ptr[3];
            for(int j=0;j<3;j++)ptr[j]=(op*ptr[j]+(255-op)*255+127)/255;
            ptr[3]=255;
        }
        if(Textura.IsValid()){
            Textura->UpdateTextureRegions(0,1,&cargar->Region,An*4,4,pix.RawData.GetData(),
                [cargar](uint8*,const FUpdateTextureRegion2D*){});
        }else{
            UTexture2D* m=UTexture2D::CreateTransient(An,Al,PF_B8G8R8A8,NAME_None,TConstArrayView64<uint8>(pix.RawData.GetData(),pix.RawData.Num()));
            if(!m)return false;
            Textura.Reset(m);
            m->SRGB=true;m->NeverStream=true;m->UpdateResource();
            Marco.SetResourceObject(m);Marco.DrawAs=ESlateBrushDrawType::Image;
        }
        Actual=i;return true;
    }
};


struct FAstraEstudioOptico::FEndoscopio{
    using V=FVector;
    static constexpr double Relacion=16./10.;
    const V Mundo=V(0.,0.,3160.);
    FString Nombre;
    TArray<V> Camino,Mirada;
    V Pos=V::ZeroVector,Adelante=V::ForwardVector;
    TWeakObjectPtr<UProceduralMeshComponent> Conducto;
    TWeakObjectPtr<USceneCaptureComponent2D> Camara;
    TStrongObjectPtr<UMaterialInstanceDynamic> Tejido;
    TArray<TStrongObjectPtr<UTexture2D>> Mapas;
    TStrongObjectPtr<UTextureRenderTarget2D> Imagen;
    FSlateBrush Marco;
    double Anterior=-1.,Giro=0.,Alt=0.,Zoom=0.,Fase=0.;
    int Calentar=19;
    bool Lista=false;
    ~FEndoscopio(){
        if(Camara.IsValid()){Camara->TextureTarget=nullptr;Camara->DestroyComponent();}
        if(Conducto.IsValid()){Conducto->SetVisibility(false);Conducto->DestroyComponent();}
    }
    bool Abrir(FAstraAtlas& a,const FString& fase){
        using namespace AstraSuperficie;
        Nombre=fase;
        if(!a.A||!AstraRegistro::NombreSeguro(Nombre))return false;
        TArray<uint8> f;
        if(!FFileHelper::LoadFileToArray(f,*AstraDatos::Ruta(TEXT("origenes/luz_")+Nombre+TEXT(".bin")))||f.Num()<4516)return false;
        FMemoryReader ar(f,true);char firma[8];uint32 version,n;
        ar.Serialize(firma,8);ar<<version<<n;
        if(FMemory::Memcmp(firma,"LUMENS01",8)||version!=1||n!=301||int64(16+24*n)>ar.TotalSize())return false;
        for(uint32 i=0;i<n;++i){
            float t[6];ar.Serialize(t,24);
            V p(t[0],t[1],t[2]),q(t[3],t[4],t[5]);
            if(p.ContainsNaN()||q.ContainsNaN()||p.GetAbsMax()>560.||q.GetAbsMax()>560.||(p-q).Size()<.4)return false;
            Camino.Add(p);Mirada.Add(q);
        }
        FParte u;
        if(!u.Leer(ar)||!ar.AtEnd()||u.Nombre!=Nombre||u.Familia<12||u.Familia>14)return false;
        auto* base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Astra/M_AstraOptica.M_AstraOptica"));
        if(!base)return false;
        Tejido.Reset(UMaterialInstanceDynamic::Create(base,a.A));
        if(!Tejido.IsValid())return false;
        const TCHAR* mapas[]={TEXT("pleura"),TEXT("epicardio"),TEXT("relieve")};
        const TCHAR* campos[]={TEXT("Trama"),TEXT("Epi"),TEXT("Relieve")};
        for(int k=0;k<3;k++){
            auto* m=LeeMapa(mapas[k]);if(!m)return false;
            Mapas.Emplace(m);Tejido->SetTextureParameterValue(campos[k],m);
        }
        // LDR dentro de una segunda cámara de escena. No cambia el nivel,
        // la ventana ni la posición del observador en el modelo de la izquierda.
        Tejido->SetScalarParameterValue(TEXT("Luz"),.095f);
        UProceduralMeshComponent* m=NewObject<UProceduralMeshComponent>(a.A);
        m->SetCanEverAffectNavigation(false);
        m->SetMobility(EComponentMobility::Movable);m->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        m->SetCastShadow(false);m->SetVisibleInSceneCaptureOnly(true);
        m->RegisterComponent();
        m->SetWorldTransform(FTransform(FRotator::ZeroRotator,Mundo));
        Conducto=m;m->SetMaterial(0,Tejido.Get());
        m->CreateMeshSection(0,u.P,u.I,u.N,u.U0,u.U1,u.U2,u.U3,u.Color,u.Tangente,false);
        Imagen.Reset(NewObject<UTextureRenderTarget2D>(a.A));
        auto* im=Imagen.Get();
        im->ClearColor=FLinearColor(.0005f,.0f,.0f);
        im->TargetGamma=2.2f;im->bAutoGenerateMips=false;
        im->InitCustomFormat(1280,800,PF_B8G8R8A8,false);
        im->UpdateResourceImmediate(true);
        auto* cam=NewObject<USceneCaptureComponent2D>(a.A);
        cam->bCaptureEveryFrame=false;cam->bCaptureOnMovement=false;
        cam->bAlwaysPersistRenderingState=true;cam->CaptureSource=SCS_FinalColorLDR;
        cam->bOverride_CustomNearClippingPlane=true;cam->CustomNearClippingPlane=.08f;
        cam->TextureTarget=im;cam->FOVAngle=96.;
        cam->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
        cam->ShowOnlyComponent(m);
        cam->ShowFlags.SetFog(false);
        cam->ShowFlags.SetAtmosphere(false);
        cam->ShowFlags.SetBloom(false);
        cam->ShowFlags.SetMotionBlur(false);
        cam->ShowFlags.SetTemporalAA(false);
        cam->ShowFlags.SetEyeAdaptation(false);
        cam->ShowFlags.SetScreenSpaceReflections(false);
        auto& pp=cam->PostProcessSettings;
        pp.bOverride_AutoExposureMethod=true;pp.AutoExposureMethod=AEM_Manual;
        pp.bOverride_AutoExposureBias=true;pp.AutoExposureBias=0.f;
        pp.bOverride_AutoExposureApplyPhysicalCameraExposure=true;pp.AutoExposureApplyPhysicalCameraExposure=false;
        pp.bOverride_VignetteIntensity=true;pp.VignetteIntensity=.55f;
        pp.bOverride_MotionBlurAmount=true;pp.MotionBlurAmount=0.;
        cam->RegisterComponent();Camara=cam;
        Marco.SetResourceObject(im);Marco.DrawAs=ESlateBrushDrawType::Image;
        Lista=true;return true;
    }
    void Desplazar(double x,double yaw,double pitch,double zoom){
        if(!Lista||!Camara.IsValid()||!Conducto.IsValid())return;
        double t=FMath::Clamp(x,.0,1.);
        if(Calentar<=0&&FMath::IsNearlyEqual(t,Anterior,1.e-8)&&yaw==Giro&&pitch==Alt&&zoom==Zoom)return;
        if(Calentar>0)Calentar--;
        Fase=Anterior=t;Giro=yaw;Alt=pitch;Zoom=zoom;
        double q=t*(Camino.Num()-1);int k=FMath::Clamp(FMath::FloorToInt(q),0,Camino.Num()-2);
        Pos=FMath::Lerp(Camino[k],Camino[k+1],q-k);
        V mirar=FMath::Lerp(Mirada[k],Mirada[k+1],q-k);
        const V recta=(mirar-Pos).GetSafeNormal();
        const bool aire=Nombre==TEXT("broncoscopia");
        V arriba=aire?V(0.,1.,-.22):V(0.,0.,1.);
        FQuat cam=FRotationMatrix::MakeFromXZ(recta,arriba).ToQuat();
        cam=cam*FRotator(pitch,yaw,aire?.0:2.3*FMath::Sin(t*3.4)).Quaternion();
        Adelante=cam.GetForwardVector();
        Camara->SetWorldLocationAndRotation(Mundo+Pos,cam);
        Camara->FOVAngle=FMath::Clamp((aire?102.f:99.f)/float(zoom),38.f,118.f);
        Tejido->SetScalarParameterValue(TEXT("FaroX"),float(Pos.X));
        Tejido->SetScalarParameterValue(TEXT("FaroY"),float(Pos.Y));
        Tejido->SetScalarParameterValue(TEXT("FaroZ"),float(Pos.Z));
        Camara->CaptureScene();
    }
};
bool FAstraEstudioOptico::TieneMedio()const{return Registro&&Registro->Actual>=0;}
bool FAstraEstudioOptico::TieneLente()const{return Lente&&Lente->Lista;}
void FAstraEstudioOptico::Actualizar(FAstraAtlas& a,FAstraParalelo& d){
    using namespace AstraDatos;
    const auto& f=d.Fichas[d.N];
    const FString modo=d.Texto(TEXT("modo")),fase=d.Texto(TEXT("tecnica")),medio=d.Texto(TEXT("medio"));
    const bool cambio=d.N!=Paso;
    if(cambio){
        Paso=d.N;
        FaseLocal=-1.;
        if((!Registro&&medio.Len())||(Registro&&medio!=Registro->Clave)||Tipo!=fase){
            Ampliacion=1.;Recorte=FVector2D::ZeroVector;Yaw=Pitch=0.;Fov=1.;AutoZoom=true;
        }
        Tipo=fase;
    }
    const double instante=a.Vista->Relato->T;
    const double ini=f->GetNumberField(TEXT("desdeGrupo")),fin=f->GetNumberField(TEXT("hastaGrupo"));
    // La orientación anatómica previa comparte el mismo instrumento.
    // Inicializar la captura en ese plano permite ver la mucosa desde
    // el primer instante al pasar a la vista del endoscopio.
    if(modo==TEXT("modelo")&&d.Fichas.IsValidIndex(d.N+1)&&
        AstraDatos::Cadena(d.Fichas[d.N+1],TEXT("modo"))==TEXT("recreacion")&&
        AstraDatos::Cadena(d.Fichas[d.N+1],TEXT("tecnica"))==fase){
        if(!Preparada||Preparada->Nombre!=fase){
            Preparada=MakeShared<FEndoscopio>();Preparada->Abrir(a,fase);
        }
        Preparada->Desplazar(0.,0.,0.,1.);
    }else if(modo!=TEXT("recreacion"))Preparada.Reset();
    if(modo==TEXT("recreacion")){
        if(!Lente||Lente->Nombre!=fase){
            if(Preparada&&Preparada->Lista&&Preparada->Nombre==fase)Lente=MoveTemp(Preparada);
            else{Lente=MakeShared<FEndoscopio>();Lente->Abrir(a,fase);}
            Preparada.Reset();UltimoModelo=-1;
        }
        const double u=FMath::Clamp((instante-ini)/FMath::Max(.001,fin-ini),0.,1.);
        // El primer y último instante de cada frase coinciden con la posición de su ancla.
        const double seg=FMath::Clamp(d.Fase,0.,1.);
        const double suave=(d.Valor(TEXT("numeroGrupo"))+seg*.77+.23*FMath::SmoothStep(0.,1.,seg))/3.;
        Lente->Desplazar(FaseLocal>=0.?FaseLocal:.98*suave+.02*u,Yaw,Pitch,Fov);
    }else if(Lente){Lente.Reset();UltimoModelo=-1;}
    if(medio.Len()){
        if(!Registro||Registro->Clave!=medio){Registro=MakeShared<FRegistro>();Registro->Abrir(medio);}
        Registro->Ir(FaseLocal>=0.?FaseLocal*FMath::Max(0.,Registro->Duracion-.0001):instante-ini);
    }else Registro.Reset();
    Modelo(a,d);
}

#include "AstraCamaraDeEstudio.h"
void FAstraEstudioOptico::Modelo(FAstraAtlas& a,FAstraParalelo& d){
    using namespace AstraEncuadre;
    using namespace AstraLienzoParalelo;
    Iniciar(a);
    const bool bron=Tipo==TEXT("broncoscopia")||Tipo==TEXT("inicio");
    const bool pulmon=Tipo==TEXT("eco_pulmon")||Tipo==TEXT("toracoscopia");
    const bool dia=Tipo==TEXT("eco_diafragma")||Tipo==TEXT("laparoscopia")||Tipo==TEXT("toracoscopia");
    const FString id=d.Texto(TEXT("tc"));
    if(!a.TC.Abrir()){d.Focal=0.;Cargada=false;return;}
    const auto* ref=a.TC.Busca(id);
    if(!ref){d.Focal=0.;Cargada=false;return;}
    Cargada=true;
    const double s=.107;
    const bool aire=bron&&TieneLente();
    if(UltimoModelo!=d.N){
        UltimoModelo=d.N;
        a.E.Inicia();
        d.Puntos.Reset();
        auto pintar=[&](const TCHAR* nom,uint32 c,bool sombra=false){
            a.E.Capa=sombra?1:0;
            a.TC.Dibujar(a.E,nom,V::ZeroVector,V(s),c);
        };
        auto marcar=[&](const TCHAR* tx,const TCHAR* nom,V pos,uint32 c){
            auto* obj=a.TC.Busca(nom);if(!obj||obj->V.Num()==0)return;
            V ver=obj->V[0];double min=DBL_MAX;
            for(const auto& v:obj->V){
                double q=V::DistSquared(v,pos);
                if(q<min){ver=v;min=q;}
            }
            d.Puntos.Add({tx,ver*s,c});
        };
        if(bron){
            pintar(TEXT("trachea"),0xE49E7A,aire);
            if(!aire){
                for(auto k:{TEXT("lung_upper_lobe_right"),TEXT("lung_upper_lobe_left"),TEXT("lung_lower_lobe_left"),
                            TEXT("lung_middle_lobe_right"),TEXT("lung_lower_lobe_right")})pintar(k,0xB17077,true);
            }else{
                a.E.Capa=0;
                TArray<V> paso;
                for(int i=0;i<=300;i+=3)paso.Add(Lente->Camino[i]*s);
                a.E.Tubo(paso,.064,0x3CB3AB,9);
            }
            marcar(TEXT("Tráquea"),TEXT("trachea"),V(-9,50,278),Celeste);
            marcar(TEXT("Carina"),TEXT("trachea"),V(-5,-6,219),Ambar);
            marcar(TEXT("Bronquio D"),TEXT("trachea"),V(-28,-18,205),Menta);
        }else if(pulmon||dia){
            pintar(TEXT("lung_lower_lobe_right"),0xCB776B,dia&&!pulmon);
            pintar(TEXT("liver"),0xA94940,!dia);
            pintar(TEXT("lung_upper_lobe_right"),0xCD8676,true);
            pintar(TEXT("lung_middle_lobe_right"),0xDC9982,true);
            marcar(TEXT("Lóbulo inferior"),TEXT("lung_lower_lobe_right"),V(-116,28,130),Celeste);
            // El músculo no tiene máscara en este estudio. Solo se señalan
            // las dos superficies contiguas que sí están segmentadas.
            marcar(TEXT("Base pulmonar"),TEXT("lung_lower_lobe_right"),V(-93,1,69),Ambar);
            marcar(TEXT("Hígado"),TEXT("liver"),V(-78,81,41),Menta);
        }else if(id==TEXT("heart")){
            pintar(TEXT("heart"),0xBD574A);
            pintar(TEXT("aorta"),0xE38466);
            pintar(TEXT("pulmonary_vein"),0x957FC1);
            pintar(TEXT("superior_vena_cava"),0x5688BC);
            marcar(TEXT("Corazón"),TEXT("heart"),V(62,69,118),Ambar);
            marcar(TEXT("Aorta"),TEXT("aorta"),V(-9,38,217),Coral);
            marcar(TEXT("Venas pulm."),TEXT("pulmonary_vein"),V(-40,-16,174),Celeste);
        }else if(id==TEXT("stomach")){
            pintar(TEXT("stomach"),0xE4987A);
            pintar(TEXT("esophagus"),0xB46158);
            marcar(TEXT("Estómago"),TEXT("stomach"),V(71,76,35),Ambar);
            marcar(TEXT("Esófago"),TEXT("esophagus"),V(19,15,111),Celeste);
        }else{
            pintar(TEXT("colon"),0xD7917F);
            marcar(TEXT("Colon"),TEXT("colon"),V(-92,80,-91),Ambar);
        }
        a.E.Capa=0;
        Subir(a);
    }
    V centro=ref->CentroVista;
    double ancho=ref->TamVista.X*1.34,alto=ref->TamVista.Z*1.22;
    double az=-90.,alt=7.;
    if(bron){
        centro=aire?V(-7.,14.,237.):V(-2.,9.,195.);
        ancho=aire?139.:311.;alto=aire?141.:282.;
        if(!aire&&Tipo!=TEXT("inicio")){centro=V(0.,11.,233.);ancho=216.;alto=183.;}
        if(aire){centro+=.33*(Lente->Pos-centro);az=-80.;}
    }else if(pulmon||dia){centro=V(-62,-9,106.);ancho=277.;alto=285.;az=-111.;alt=3.;}
    else if(id==TEXT("heart")){centro=V(12,7,142.);ancho=227.;alto=265.;}
    else if(id==TEXT("stomach")){centro=V(30,16,75);ancho=235.;alto=312.;}
    const double t=a.Vista->Relato->T-d.Fichas[d.N]->GetNumberField(TEXT("desdeGrupo"));
    az+=7.*FMath::Sin(t*.081);
    const double k=1.-.077*FMath::SmoothStep(.0,8.,t);
    Apuntar(a,d,d.Corte(a.Ancho),centro*s,ancho*s*k,alto*s*k,az,alt);
}
namespace AstraRegistro {
using namespace AstraLienzoParalelo;
static void Mirilla(P& p,double x,double y,double radio,uint32 c){
    for(int g=0;g<4;g++)for(int j=0;j<10;j++){
        const double a=g*UE_DOUBLE_PI*.5+.225+j*.112,b=a+.112;
        for(int k:{0,1}){
            double r=radio+(k?0.:.4);
            p.Linea2(x+r*FMath::Cos(a),y+r*FMath::Sin(a),x+r*FMath::Cos(b),y+r*FMath::Sin(b),
                k?c:0x0A1020,k?2.2:4.8,k?1.f:.75f);
        }
    }
}
static void LeerModelo(D& d,P& p,double x,double y,double w,double h){
    const double y0=y+69.,paso=(h-195.)/3.;
    const TCHAR* letras[]={TEXT("01   ENTRADA"),TEXT("02   OBSERVACIÓN"),TEXT("03   RESULTADO")};
    const TCHAR* claves[]={TEXT("entrada"),TEXT("proceso"),TEXT("salida")};
    for(int k=0;k<3;++k){
        const double yy=y0+k*paso;
        const double pos=x+26.,bajo=yy+paso*.424;
        if(k<2)p.Linea2(pos,bajo,pos,bajo+paso,Trazo,2.);
        Punto(p,pos,bajo,11.,Hoja2);Punto(p,pos,bajo,4.5,Tintas[k]);
        p.Caja(x+56.,yy,w-63.,paso-12.,Hoja2);
        p.Caja(x+56.,yy,3.,paso-12.,Tintas[k]);
        p.Txt(x+80.,yy+paso*.419-10.,letras[k],12.2,Tintas[k],true,179.);
        p.Txt(x+270.,yy+paso*.419-15.,d.Texto(claves[k]),18.5,Blanco,true,w-294.);
    }
    p.Parrafo(x+14.,y+h-116.,w-36.,d.Texto(TEXT("idea")),16.5,Blanco,2,false,true);
    p.Parrafo(x+14.,y+h-56.,w-36.,d.Texto(TEXT("limite")),14.5,Texto2,2);
}
}
void FAstraEstudioOptico::Mostrar(FAstraParalelo& d,FAstraPintor& p,double x,double y,double w,double h){
    using namespace AstraRegistro;
    const auto& f=d.Fichas[d.N];
    bool video=p.A.Grabador.IsValid();
    const bool virtual3=TieneLente(),real=TieneMedio(),secuencia=real&&Registro->N>1;
    const bool dibujo=d.Texto(TEXT("modo"))==TEXT("modelo");
    const bool ocupar=Llenar&&!video&&!dibujo;
    if(ocupar){
        p.Caja(0.,134.,p.W,p.H-326.,Base);x=25.;w=p.W-50.;
    }
    if(!ocupar&&!Cargada)p.Txt(35.,y+132.,TEXT("TC de referencia no disponible"),15.,Coral,true,x-98.);
    if(!ocupar&&virtual3&&Tipo==TEXT("broncoscopia")&&Cargada){
        const auto cen=AstraEncuadre::Proyectar(d,p,Lente->Pos*.107);
        if(cen.X>39.&&cen.X<x-56.&&cen.Y>198.&&cen.Y<y+h-66.){
            Mirilla(p,cen.X,cen.Y,10.,Ambar);
            Punto(p,cen.X,cen.Y,3.7,Ambar);
            auto mirar=AstraEncuadre::Proyectar(d,p,(Lente->Pos+Lente->Adelante*11.)*.107);
            if((mirar-cen).Size()>=7.&&(mirar-cen).Size()<56.)Enlace(p,cen.X,cen.Y,mirar.X,mirar.Y,Ambar,1.45);
        }
    }
    const FString placa=real?(secuencia?TEXT("VÍDEO CLÍNICO"):TEXT("IMAGEN CLÍNICA")):
        virtual3?TEXT("RECREACIÓN 3D"):TEXT("LECTURA GUIADA");
    Titulo(p,x,y,w,d.Texto(TEXT("senal")),placa,real?Celeste:virtual3?Ambar:Menta);
    if(dibujo){LeerModelo(d,p,x,y,w,h);return;}
    const double y1=y+51.,al=h-(video?95.:138.);
    p.Caja(x,y1,w,al,0x030B10);
    if(!virtual3&&!real){
        p.Txt(x+34.,y1+al*.40,TEXT("No se pudo cargar el registro. Consultá la publicación en Fuentes."),14.,Coral,true,w-68.,1);return;
    }
    double t=0.;
    bool conFoco=false;
    if(virtual3){
        p.Imagen(Lente->Marco,x,y1,w,al,FEndoscopio::Relacion);t=Lente->Fase;
    }else{
        const double ratio=double(Registro->An)/Registro->Al;
        if(secuencia)t=double(Registro->Actual)/(Registro->N-1);
        const double focoX=f->GetNumberField(TEXT("focoX")),focoY=f->GetNumberField(TEXT("focoY"));
        conFoco=focoX>=0.&&focoY>=0.;
        const double segundos=p.A.Vista->Relato->T-p.A.Vista->Relato->Inicio[d.N];
        const double k=AutoZoom&&conFoco&&!secuencia?FMath::SmoothStep(.4,4.5,segundos):.0;
        double z=FMath::Lerp(1.,ratio>1.84?1.85:1.32,k);
        Centro=conFoco?FVector2D(focoX,focoY):FVector2D(.5,.5);
        if(AutoZoom&&conFoco&&!secuencia&&d.Valor(TEXT("numeroGrupo"))>0&&d.N>0){
            const auto& ant=d.Fichas[d.N-1];
            const FVector2D anterior(ant->GetNumberField(TEXT("focoX")),ant->GetNumberField(TEXT("focoY")));
            if(anterior.X>=0.&&anterior.Y>=0.){
                Centro=FMath::Lerp(anterior,Centro,FMath::SmoothStep(.0,2.5,segundos));
                z=ratio>1.84?1.85:1.32;
            }
        }
        Escala=FMath::Clamp(z*Ampliacion,1.,5.);
        const double ancho=FMath::Min(w,al*ratio)*Escala,alto=ancho/ratio;
        FVector2D pan=Recorte;
        if(AutoZoom)pan+=FVector2D((.5-Centro.X)*ancho,(.5-Centro.Y)*alto);
        const double dx=FMath::Max(.0,(ancho-w)*.5),dy=FMath::Max(.0,(alto-al)*.5);
        pan.X=FMath::Clamp(pan.X,-dx,dx);pan.Y=FMath::Clamp(pan.Y,-dy,dy);
        PanActual=pan;
        if(!AutoZoom)Recorte=pan;
        p.Imagen(Registro->Marco,x,y1,w,al,ratio,Escala,pan);
        if(Guia&&conFoco&&segundos>.65){
            const auto xx=x+.5*w+pan.X+ancho*(focoX-.5);
            const auto yy=y1+.5*al+pan.Y+alto*(focoY-.5);
            const auto radio=FMath::Min(20.+1.85*FMath::Cos(segundos*2.6),FMath::Min(FMath::Min(xx-x,x+w-xx),FMath::Min(yy-y1,y1+al-yy))-3.);
            if(radio>=8.)Mirilla(p,xx,yy,radio,Ambar);
        }
    }
    const double yb=y1+al+10.;
    const FString pie=real?d.Texto(TEXT("credito")):Tipo==TEXT("broncoscopia")?
        TEXT("Vía aérea según la TC s0667   ·   Textura ilustrada"):TEXT("Trayecto y superficie ilustrativos   ·   Otra anatomía de referencia en la TC");
    if(virtual3||secuencia){
        const double ww=FMath::Min(261.,w*.267);
        const double xx=x+w-ww-11.;
        p.Caja(xx,yb+8.,ww,3.,Trazo);
        p.Caja(xx,yb+8.,ww*t,3.,Menta);
        Punto(p,xx+ww*t,yb+10.,5.,Menta);
        if(!video)p.Hit(xx,yb-6.,ww,32.,TEXT("ver.opt.camara"));
        p.Txt(x+w-ww-120.,yb-1.,virtual3?Num(t*100.)+TEXT(" %"):Num(t*Registro->Duracion,2)+TEXT(" s"),12.,Menta,true,87.,2);
        p.Txt(x,yb-1.,pie,11.8,Texto2,false,w-ww-135.);
    }else p.Txt(x,yb-1.,pie,12.,Texto2,false,w);
    if(video)return;
    const double yb2=y+h-36.;
    p.Boton(x,yb2,41.,35.,TEXT("−"),TEXT("ver.opt.menos"),false,15.);
    p.Boton(x+47.,yb2,41.,35.,TEXT("+"),TEXT("ver.opt.mas"),false,15.);
    p.Boton(x+95.,yb2,108.,35.,TEXT("Restablecer"),TEXT("ver.opt.centro"),false,11.5);
    if(real&&conFoco)p.Boton(x+210.,yb2,93.,35.,Guia?TEXT("Con guía"):TEXT("Sin guía"),TEXT("ver.opt.guia"),Guia,11.5);
    if(real)p.Boton(x+310.,yb2,106.,35.,TEXT("Original"),TEXT("ver.opt.entera"),!AutoZoom&&Escala==1.,11.5);
    if(virtual3||secuencia)p.Boton(x+w-252.,yb2,105.,35.,TEXT("Automático"),TEXT("ver.opt.auto"),FaseLocal<0.,11.3);
    p.Boton(x+w-138.,yb2,138.,35.,ocupar?TEXT("Ver anatomía"):TEXT("Ampliar vista"),TEXT("ver.opt.llena"),ocupar,11.6);
    const double inicio=x+(virtual3?220.:431.);
    p.Txt(inicio,yb2+7.,virtual3?TEXT("Arrastrá para orientar la cámara"):TEXT("Arrastrá con zoom"),12.,Texto2,false,x+w-inicio-(virtual3||secuencia?259.:141.));
    p.Hit(x,y1,w,al,TEXT("ver.opt.mover"));
}

bool FAstraEstudioOptico::Orden(FAstraAtlas& a,FAstraParalelo& d,const FString& o,double frac){
    if(!o.StartsWith(TEXT("ver.opt.")))return false;
    if(o==TEXT("ver.opt.medio")){
        auto dir=d.Texto(TEXT("urlMedio"));
        if(dir.StartsWith(TEXT("https://"))){
            FPlatformApplicationMisc::ClipboardCopy(*dir);
            d.Aviso=TEXT("Enlace de la imagen copiado");
        }
    }else if(o==TEXT("ver.opt.guia"))Guia=!Guia;
    else if(o==TEXT("ver.opt.llena"))Llenar=!Llenar;
    else if(o==TEXT("ver.opt.auto"))FaseLocal=-1.;
    else if(o==TEXT("ver.opt.camara")){
        d.Pausar(a,true);FaseLocal=FMath::Clamp(frac,0.,1.);
    }else if(o==TEXT("ver.opt.mas")||o==TEXT("ver.opt.menos")){
        const double z=o==TEXT("ver.opt.mas")?1.29:1./1.29;
        if(TieneLente())Fov=FMath::Clamp(Fov*z,.875,2.55);
        else{
            AutoZoom=false;
            Ampliacion=FMath::Clamp(Escala*z,1.,5.);
            Recorte=PanActual*(Ampliacion/Escala);
        }
    }else if(o==TEXT("ver.opt.entera")||o==TEXT("ver.opt.centro")){
        AutoZoom=o==TEXT("ver.opt.centro");
        Fov=Ampliacion=1.;Yaw=Pitch=0.;Recorte=FVector2D::ZeroVector;
        FaseLocal=-1.;Guia=AutoZoom;
    }
    return true;
}
void FAstraEstudioOptico::Arrastrar(FAstraAtlas& a,FAstraParalelo& d,FVector2D v){
    if(TieneLente()){
        d.Pausar(a,true);
        Yaw=FMath::Clamp(Yaw+v.X*.165/Fov,-92.,92.);
        Pitch=FMath::Clamp(Pitch-v.Y*.165/Fov,-75.,75.);
    }else if(TieneMedio()){
        if(AutoZoom){Recorte=PanActual;Ampliacion=Escala;AutoZoom=false;}
        Recorte+=v;
    }
}