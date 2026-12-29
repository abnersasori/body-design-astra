#include "AstraRealidad.h"
#include "AstraRealidadPrivada.h"
#include "AstraPantalla.h"
#include "AstraTaller.h"
#include "Rendering/Texture2DResource.h"

void FAstraMesaRA::Enviar(){
    if(W<=0||H<=0||Compuesta.Num()!=W*H)return;
    if(!Textura.IsValid()||Textura->GetSizeX()!=W||Textura->GetSizeY()!=H){
        Pincel.SetResourceObject(nullptr);
        Textura.Reset(UTexture2D::CreateTransient(W,H,PF_B8G8R8A8));if(!Textura.IsValid())return;
        Textura->SRGB=true;Textura->NeverStream=true;
        Textura->Filter=TF_Bilinear;
        auto& bytes=Textura->GetPlatformData()->Mips[0].BulkData;
        void* ptr=bytes.Lock(LOCK_READ_WRITE);
        FMemory::Memcpy(ptr,Compuesta.GetData(),W*H*4);
        bytes.Unlock();Textura->UpdateResource();
        Pincel.DrawAs=ESlateBrushDrawType::Image;
        Pincel.SetResourceObject(Textura.Get());Pincel.SetImageSize(FVector2D(W,H));
    }else{
        auto* datos=static_cast<uint8*>(FMemory::Malloc(W*H*4));
        FMemory::Memcpy(datos,Compuesta.GetData(),W*H*4);
        auto* caja=new FUpdateTextureRegion2D(0,0,0,0,W,H);
        Textura->UpdateTextureRegions(0,1,caja,W*4,4,datos,[](uint8* t,const FUpdateTextureRegion2D* r){FMemory::Free(t);delete r;});
    }
}
void FAstraMesaRA::Regresar(FAstraAtlas& A,bool saltar){
    A.TC.Pos=Corte;A.TC.Plano=0;
    A.InicioTC=FMath::Max(0,ID-4);
    A.Panel=saltar?TEXT("tc"):Previo;
    if(A.Panel==TEXT("tc"))A.TC.Actualizar();
    if(saltar&&Previo.IsEmpty())A.Restaurando=!EnPausa;
    A.Pausa=EnPausa||!A.Panel.IsEmpty();
    A.DistActual=0.;
    if(!A.Pausa)A.IniciarVoz();
}
namespace AstraRealidad {
using M=FAstraMesaRA;
static void Reiniciar(M& e){
    e.Origen.Reset();
    e.Fondo.Empty();e.Compuesta.Empty();
    e.Textura.Reset();e.Pincel.SetResourceObject(nullptr);
    e.Renovar=true;e.Estado=0;e.Localizado=false;e.Pedir=false;
    e.Detenido=false;e.Reloj=0.;e.Acumulado=0.;e.Marco={};
}
void Fin(FAstraAtlas& a){
    if(!a.MesaRA)return;
    a.MesaRA->Origen.Reset();
    a.MesaRA.Reset();
}
bool Atajo(FAstraAtlas& a,const FString& orden){
    int pre=0;
    for(const auto* clave:{TEXT("realidad aumentada"),TEXT("ra"),TEXT("mesa 3d")}){
        if(orden==clave||orden.StartsWith(FString(clave)+TEXT(" "))){pre=FCString::Strlen(clave);break;}
    }
    if(!pre||!a.TC.Lista.Num())return false;
    FString nombre=orden.Mid(pre).TrimStartAndEnd();
    const bool ambas=nombre==TEXT("pulmones")||nombre==TEXT("torax")||nombre==TEXT("rinones");
    static const TMap<FString,FString> faciles={
        {TEXT("pulmon"),TEXT("lung_lower_lobe_right")},{TEXT("pulmones"),TEXT("lung_lower_lobe_left")},
        {TEXT("torax"),TEXT("trachea")},{TEXT("pulmon derecho"),TEXT("lung_lower_lobe_right")},
        {TEXT("pulmon izquierdo"),TEXT("lung_lower_lobe_left")},{TEXT("corazon"),TEXT("heart")},
        {TEXT("rinon"),TEXT("kidney_left")},{TEXT("rinones"),TEXT("kidney_left")},{TEXT("cerebro"),TEXT("brain")},
        {TEXT("pierna"),TEXT("femur_left")},{TEXT("musculo"),TEXT("iliopsoas_left")}};
    if(const auto* q=faciles.Find(nombre))nombre=*q;
    if(!a.InicioListo){
        FString cap=TEXT("p_aire");
        if(nombre==TEXT("heart")||nombre==TEXT("aorta"))cap=TEXT("c_venas");
        else if(nombre.StartsWith(TEXT("kidney"))||nombre.StartsWith(TEXT("rinon")))cap=TEXT("r_filtro");
        else if(nombre==TEXT("estomago"))cap=TEXT("v_digestivo_acido");
        else if(nombre==TEXT("brain"))cap=TEXT("n_nervio_corteza");
        a.Ver(a.Indice.FindRef(cap));
    }
    int id=a.TC.Activo;bool encontrado=nombre.IsEmpty();
    if(!nombre.IsEmpty()){
        for(int paso=0;paso<2&&!encontrado;paso++)
            for(int n=0;n<a.TC.Lista.Num();n++){
                const auto& p=a.TC.Lista[n];
                if(nombre==p.Id||(!paso?AstraNormaliza(p.Nombre)==nombre:AstraNormaliza(p.Nombre).Contains(nombre))){
                    id=n;encontrado=true;break;
                }
            }
    }
    if(a.MesaRA)Fin(a);
    a.MesaRA=MakeShared<M>();
    auto& e=*a.MesaRA;
    e.Previo=a.Panel==TEXT("tc")?a.Panel:FString();
    e.EnPausa=a.Pausa;e.Entorno=ambas;
    a.PararVoz();a.Pausa=true;a.Arrastre=false;a.Panel=TEXT("aumentada");
    if(!encontrado)e.Aviso=TEXT("No encontré esa pieza. Elegí otra con las flechas o en Cortes TC.");
    e.Elegir(a,id);
    return true;
}
void PrepararGuia(FAstraAtlas& a){
    if(!a.MesaRA)return;
    auto& e=*a.MesaRA;
    Reiniciar(e);e.Aviso.Reset();e.Entorno=false;e.Seccion=false;e.Mostrar=true;
    e.Rotulos=true;e.Campo=62.;
    e.Elegir(a,a.TC.PorId.FindRef(TEXT("lung_lower_lobe_right")));
}
void AlPulsarCamara(FAstraAtlas& a){
    // Única entrada física. No se expone la cámara al intérprete de comandos
    // ni a las listas de capturas del documental.
    if(!a.MesaRA||a.Panel!=TEXT("aumentada")||a.Grabador||!a.MesaRA->Pedir)return;
    auto& e=*a.MesaRA;
    Reiniciar(e);e.Aviso.Reset();e.Origen=MakeUnique<FAstraCamaraLocal>();
    if(!e.Origen->Iniciar()){
        Reiniciar(e);e.Aviso=TEXT("No se pudo iniciar la cámara. Continúa el ensayo local.");
    }
}
bool Tocar(FAstraAtlas& a,const FString& k,double u){
    if(k==TEXT("aumentada")&&!a.MesaRA)return Atajo(a,TEXT("ra pulmon"));
    if(k==TEXT("ra.abrir")&&a.Panel==TEXT("tc"))return Atajo(a,TEXT("ra"));
    if(!a.MesaRA||k.StartsWith(TEXT("tutor.")))return false;
    auto& e=*a.MesaRA;
    if(k==TEXT("atras")||k==TEXT("ra.tc")){
        if(e.Pedir){e.Pedir=false;return true;}
        if(a.Taller)AstraTaller::Cerrar(a);
        e.Regresar(a,k==TEXT("ra.tc"));Fin(a);return true;
    }
    if(k==TEXT("ra.cancelar")){e.Pedir=false;return true;}
    if(e.Pedir)return true;
    if(k==TEXT("ra.camara")){
        if(e.Origen){Reiniciar(e);e.Aviso=TEXT("Cámara apagada. Volviste al ensayo local.");}
        else e.Pedir=true;
        return true;
    }
    if(k==TEXT("ra.sola"))e.Entorno=false;
    else if(k==TEXT("ra.entorno"))e.Entorno=true;
    else if(k==TEXT("ra.corte")){e.Seccion=!e.Seccion;e.Cabeceo=e.Seccion?41.:6.;}
    else if(k==TEXT("ra.cara")){e.Giro=0.;e.Cabeceo=e.Seccion?41.:0.;e.Zoom=1.;}
    else if(k==TEXT("ra.gira"))e.Giro+=90.;
    else if(k==TEXT("ra.angulo"))e.Giro=360.*(u-.5);
    else if(k==TEXT("ra.marcas"))e.Rotulos=!e.Rotulos;
    else if(k==TEXT("ra.limpia"))e.Mostrar=!e.Mostrar;
    else if(k==TEXT("ra.espera")&&!e.Origen)e.Detenido=!e.Detenido;
    else if(k==TEXT("ra.nivel"))e.Corte=FMath::RoundToInt(FMath::Lerp(double(e.Primero),double(e.Ultimo),FMath::Clamp(u,0.,1.)));
    else if(k==TEXT("ra.anterior")||k==TEXT("ra.siguiente")){
        e.Aviso.Reset();e.Elegir(a,(e.ID+(k==TEXT("ra.anterior")?-1:1)+a.TC.Lista.Num())%a.TC.Lista.Num());
    }else if(k.StartsWith(TEXT("ra.id."))){
        const auto clave=k.Mid(6);
        if(auto* id=a.TC.PorId.Find(clave)){e.Aviso.Reset();e.Elegir(a,*id);}
    }else if(k==TEXT("ra.campo"))e.Campo=FMath::Clamp(35.+u*63.,35.,98.);
    else if(k==TEXT("ra.escala"))e.Zoom=FMath::Clamp(.45+u*1.35,.45,1.80);
    else if(k==TEXT("zoom+")||k==TEXT("zoom-"))e.Zoom=FMath::Clamp(e.Zoom*(k==TEXT("zoom+")?1.076:1./1.076),.45,1.80);
    else return true;
    e.Limites(a);
    return true;
}
bool Arrastrar(FAstraAtlas& a,FVector2D delta){
    if(!a.MesaRA||a.MesaRA->Pedir)return false;
    auto& e=*a.MesaRA;
    e.Giro=FMath::Fmod(e.Giro+delta.X*.33,360.);
    e.Cabeceo=FMath::Clamp(e.Cabeceo+delta.Y*.28,-85.,85.);
    e.Renovar=true;return true;
}
bool Tecla(FAstraAtlas& a,const FKey& k){
    if(!a.MesaRA)return false;
    if(a.Taller&&k==EKeys::SpaceBar){AstraTaller::Tocar(a,TEXT("tutor.pausa"));return true;}
    if(a.Taller)AstraTaller::Cerrar(a);
    if(k==EKeys::Escape)Tocar(a,TEXT("atras"),0.);
    if(k==EKeys::Left)Tocar(a,TEXT("ra.anterior"),0.);
    if(k==EKeys::Right)Tocar(a,TEXT("ra.siguiente"),0.);
    if(k==EKeys::SpaceBar)Tocar(a,TEXT("ra.espera"),0.);
    if(k==EKeys::Up||k==EKeys::Down){
        auto& e=*a.MesaRA;
        if(e.Seccion){
            e.Corte=FMath::Clamp(e.Corte+(k==EKeys::Up?1:-1),e.Primero,e.Ultimo);
            e.Renovar=true;
        }else Tocar(a,k==EKeys::Up?TEXT("zoom+"):TEXT("zoom-"),.5);
    }
    return true;
}
void Actualizar(FAstraAtlas& a,double dt){
    if(!a.MesaRA)return;
    if(a.Panel!=TEXT("aumentada")||a.Salir){Fin(a);return;}
    auto& e=*a.MesaRA;
    e.Acumulado+=dt;
    bool cine=a.Grabador.IsValid();
    if(!e.Renovar&&!cine&&e.Acumulado<1./24.)return;
    if(e.Origen){
        const int r=e.Origen->Leer(e.Fondo,e.W,e.H);
        if(r<0){Reiniciar(e);e.Aviso=TEXT("Cámara no disponible. Verificá el permiso de Windows o cerrá otra app que la esté usando.");}
        else if(r==0){e.Estado=0;e.Acumulado=0.;return;}
        else if(r==2){
            if(e.Acumulado>.92){e.Estado=2;e.Localizado=false;}
            if(e.Acumulado>4.){Reiniciar(e);e.Aviso=TEXT("Se interrumpió la imagen. Cámara apagada.");return;}
            if(!e.Renovar||!e.Localizado)return;
        }
    }
    if(!e.Origen){
        if(e.Detenido&&!e.Renovar)return;
        e.W=1280;e.H=720;e.Fondo.SetNumUninitialized(e.W*e.H);
        if(!e.Detenido)e.Reloj=a.Taller?a.RelojMesa:cine?a.Tiempo:e.Reloj+FMath::Min(.145,e.Acumulado);
    }
    e.Focal=e.W*.5/FMath::Tan(e.Campo*UE_DOUBLE_PI/360.);
    e.Acumulado=0.;e.Renovar=false;e.Estado=1;
    if(e.Fondo.Num()!=e.W*e.H)return;
    if(!e.Origen)AstraEnsayo(reinterpret_cast<unsigned char*>(e.Fondo.GetData()),e.W,e.H,e.Focal,e.Reloj);
    e.Localizado=AstraLocalizar(reinterpret_cast<const unsigned char*>(e.Fondo.GetData()),e.W,e.H,e.Focal,e.Marco);
    e.Compuesta=e.Fondo;
    e.Pixeles=e.PixCorte=0;
    if(e.Localizado&&e.Mostrar)e.PintarModelo(a);
    e.Enviar();
}
bool AutoPrueba(const FAstraAtlas& a,bool conCorte){
    if(!a.MesaRA)return false;
    const auto& e=*a.MesaRA;
    const bool cuentas=a.TC.Lista.IsValidIndex(e.ID)&&FMath::Abs(e.IndiceCPU*.003375-a.TC.Lista[e.ID].Ml)<.0006;
    return cuentas&&!e.Origen&&e.Localizado&&e.Textura.IsValid()&&e.Marco.Error<2.5
        &&e.Pixeles>1700&&e.Seccion==conCorte&&(!conCorte||e.PixCorte>1000);
}
}
