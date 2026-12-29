#include "AstraDorso.h"
#include "AstraDorsal.h"
#include "AstraPantalla.h"
#include "AstraPaseos.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/StaticMeshActor.h"

namespace DorsoAstra {
using V=FVector;
using V2=FVector2D;
constexpr int32 Corte[11]={0,432,722,1356,1759,1903,2182,2224,2230,2247,2248};
static bool Trap(int i){return (i>=266&&i<=269)||i==326||i==327;}
static bool Hombro(int i){return i==710||i==606;}
static FString Nombre(int i){
    FString n;
    switch(i){
        case 266:case 267:n=TEXT("Trapecio inferior");break;
        case 268:case 269:n=TEXT("Trapecio superior");break;
        case 326:case 327:n=TEXT("Trapecio medio");break;
        case 254:case 255:n=TEXT("Deltoides posterior");break;
        case 228:case 229:n=TEXT("Infraespinoso");break;
        case 242:case 243:n=TEXT("Redondo mayor");break;
        case 290:case 291:n=TEXT("Romboides mayor");break;
        case 292:case 293:n=TEXT("Romboides menor");break;
        case 2248:case 2249:n=TEXT("Dorsal ancho");break;
        case 710:return TEXT("Escápula derecha");
        case 606:return TEXT("Escápula izquierda");
        default:return FString();
    }
    return n+(i%2?TEXT(" izq."):TEXT(" der."));
}
static FString Guion(int capa,int i){
    if(capa==5)return TEXT("Dorsal ancho de BodyParts3D 3.0 adaptado a 4.0 en reposo. Es un complemento aproximado. Hay pequeños huecos junto a los huesos y las inserciones no se han validado.");
    if(Trap(i)){
        if(i==268||i==269)return TEXT("Seguí las fibras superiores desde la nuca hacia la clavícula. El trapecio cubre parte de la cara posterior del cuello y del hombro.");
        if(i==326||i==327)return TEXT("Las fibras medias cruzan hacia la espina de la escápula y el acromion. Probá retirar el trapecio sin mover la vista.");
        return TEXT("Las fibras inferiores ascienden desde la columna hacia la espina de la escápula. Cambiá a «Soporte» para ubicar ese relieve óseo.");
    }
    if(i==290||i==291)return TEXT("Por debajo del trapecio, el romboides mayor une la columna con el borde medial de la escápula. Alterná las capas y seguí el mismo borde.");
    if(i==292||i==293)return TEXT("El romboides menor está profundo al trapecio, por encima del romboides mayor y junto a la raíz de la espina de la escápula.");
    if(i==254||i==255)return TEXT("La porción posterior del deltoides se extiende desde la espina de la escápula hasta el húmero. Buscá el hueso bajo su borde superior.");
    if(i==228||i==229)return TEXT("El infraespinoso ocupa la fosa bajo la espina de la escápula. Sus fibras convergen hacia la cabeza del húmero.");
    if(i==242||i==243)return TEXT("El redondo mayor parte del ángulo inferior de la escápula y se dirige al húmero. El infraespinoso queda por encima.");
    if(Hombro(i))return TEXT("El relieve oblicuo de la cara posterior es la espina de la escápula. Más afuera se prolonga en el acromion, junto al hombro.");
    if(capa==1)return TEXT("El trapecio se extiende desde la nuca y la columna hasta la clavícula y la escápula. El hueso se conserva como referencia.");
    if(capa==2)return TEXT("Se retiraron las seis piezas del trapecio. Seguí desde la columna hacia las escápulas y localizá los romboides.");
    if(capa==3)return TEXT("Buscá la columna en el centro y una escápula a cada lado, sobre las costillas. Volvé a «Superficie» sin perder esta posición.");
    if(capa==4)return TEXT("El atlas conserva 432 piezas musculares. Elegí un nombre para acercarte a esa parte. Usá la rueda para regular el aumento.");
    return TEXT("Buscá el trapecio desde la nuca hasta los hombros. Alterná los acabados A y B con la misma cámara, o retirá el trapecio para explorar la capa profunda.");
}
}
bool FAstraAtlas::AcabadoMuscular(bool nuevo){
    if(!S[0].IsValid()||!Mats[0].IsValid())return false;
    if(nuevo&&!FibrasMusculo.IsValid())FibrasMusculo.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Astra/M_AtlasMusculo_m.M_AtlasMusculo_m")));
    const bool actual=nuevo&&FibrasMusculo.IsValid();
    UMaterialInterface* m=actual?FibrasMusculo.Get():Mats[0].Get();
    if(S[0]->GetMaterial(0)!=m)S[0]->SetMaterial(0,m);
    FibrasActivas=actual;
    return actual;
}
bool FAstraDorso::Comando(A& a,const FString& q){
    if(q!=TEXT("espalda")&&q!=TEXT("trapecio")&&q!=TEXT("dorso")&&q!=TEXT("espalda antes")&&q!=TEXT("espalda fibras"))return false;
    if(a.Grabador||!a.Indice.Contains(TEXT("m_paso")))return false;
    if(a.Vista&&a.Vista->Libro&&a.Vista->Libro->Dorso){
        auto& d=*a.Vista;
        if(q==TEXT("espalda antes")||q==TEXT("espalda fibras"))d.Libro->Dorso->Actual=a.AcabadoMuscular(q==TEXT("espalda fibras"));
        d.Libro->Dorso->Centrar(d);
        return true;
    }
    if(!a.InicioListo)a.Ver(0);
    if(a.Panel==TEXT("buscar")){a.Consulta.Reset();a.Tocar(TEXT("atras"));}
    if(a.Vista)AstraPerspectiva::Cerrar(a,false);
    bool prev=a.Silenciar;a.Silenciar=true;a.Ver(a.Indice.FindRef(TEXT("m_paso")));a.Silenciar=prev;a.Pausa=true;
    AstraPerspectiva::Orden(a,TEXT("ver.ubicacion"));
    if(!a.Vista)return false;
    if(!Abrir(a,*a.Vista,q==TEXT("espalda antes")))return false;
    if(q==TEXT("espalda fibras"))a.Vista->Libro->Dorso->Actual=a.AcabadoMuscular(true);
    return true;
}
bool FAstraDorso::Abrir(A& a,D& d,bool antes){
    if(!d.Libro){
        auto f=MakeShared<FAstraLibroFocal>();
        f->Zona=TEXT("musculo");d.Libro=f;
    }
    if(d.Relato)AstraPaseos::Cancelar(a);
    auto s=MakeShared<FAstraDorso>();
    if(d.Libro->Dorso)d.Libro->Dorso->Limpiar(a);
    d.Libro->Dorso=s;d.Libro->Visible=true;d.Libro->Libre=true;d.Libro->Nombre=true;d.Libro->Referir=false;
    d.Libro->Objeto.Reset();d.Libro->Nivel=d.Libro->Objetivo=1.;
    s->Actual=a.AcabadoMuscular(!antes&&a.FibrasActivas);s->Abierto=true;
    auto t=AstraDatos::Leer(TEXT("origenes/espalda_puntos.json"));
    if(t)for(const auto& it:t->Values){
        const int i=FCString::Atoi(*it.Key);
        if(!DorsoAstra::Nombre(i).IsEmpty())s->Puntos.Add(i,AstraDatos::Vector(t,*it.Key));
    }
    if(AstraDorsal::Disponible()){s->Puntos.Add(2248,AstraDorsal::Ancla(false));s->Puntos.Add(2249,AstraDorsal::Ancla(true));}
    d.Giro=d.Elevacion=0.;d.Reproduce=false;d.Contexto=true;d.IdPieza=268;
    d.Pos=d.Destino=1.;d.Periodo=-1;
    return true;
}
void FAstraDorso::Limpiar(A& a){
    if(Abierto&&a.Cam.IsValid()&&FOVAnterior>0.)a.Cam->GetCameraComponent()->SetFieldOfView(float(FOVAnterior));
    Abierto=false;FOVAnterior=-1.;Antes=-2;
    a.UltimaCapa.Reset();a.UltimaCapa.Add(-3);
}
void FAstraDorso::Centrar(D& d){
    d.Giro=d.Elevacion=0.;Tocado=-1;Enfocar=false;Acercamiento=1.;Marco=false;d.Libro->Objeto.Reset();
}
void FAstraDorso::Marcar(D& d,int32 parte){
    if(Tocado==parte)parte=-1;
    Tocado=parte;Enfocar=Tocado>0;Acercamiento=1.;
    d.Libro->Objeto=DorsoAstra::Nombre(parte);
    if(parte>0&&parte<2248)d.IdPieza=parte;
}
void FAstraDorso::Visibilidad(A& a,D& d){
    using namespace DorsoAstra;
    const int piel=FMath::Clamp(FMath::RoundToInt32(Piel*2.55),0,255);
    const int estado=(Plano*260+piel)*2300+(Tocado+1);
    if(Antes==estado)return;
    Antes=estado;
    TArray<FColor> c;c.Init(FColor(0,0,0,255),a.NumeroDePiezasFoco());
    for(int k=0;k<10;++k){
        bool solido=false,halo=false;
        for(int i=Corte[k];i<Corte[k+1]&&i<c.Num();++i){
            if(k==9){
                if(piel>0&&(Plano==0||Plano==2)){c[i]=FColor(0,piel,0,255);halo=true;}
                continue;
            }
            bool ver=Plano==0||Plano==5||(Plano==1&&Trap(i))||(Plano==2&&!Trap(i))||(Plano==3&&k==1)||(Plano==4&&k==0);
            if(ver){
                c[i]=FColor(255,0,i==Tocado?68:0,255);solido=true;
            }else if(Plano==1&&k==1){c[i]=FColor(0,95,0,255);halo=true;}
        }
        if(a.S[k].IsValid())a.S[k]->SetVisibility(solido);
        if(a.G[k].IsValid())a.G[k]->SetVisibility(halo);
    }
    a.ActualizarPiezasFoco(MoveTemp(c));
    d.Periodo=estado;d.Libro->AnteriorGrupo=-99;
}


void FAstraDorso::Camara(A& a,D& d,double dt,double w,double h){
    using namespace DorsoAstra;
    auto& f=*d.Libro;
    if(!Abierto){Abierto=true;Antes=-2;}
    Visibilidad(a,d);
    if(a.Malla.IsValid())a.Malla->SetVisibility(Plano==5&&Puntos.Contains(2248));
    auto* c=a.Cam->GetCameraComponent();
    if(FOVAnterior<=0.)FOVAnterior=c->FieldOfView;
    const double tang=FMath::Tan(FMath::DegreesToRadians(15.));
    c->SetFieldOfView(float(FMath::RadiansToDegrees(2.*FMath::Atan((w/h)*tang))));
    const double k=a.Grabador?1.:1.-FMath::Exp(-9.*FMath::Clamp(dt,0.,.1));
    f.T+=dt;
    f.Foco+=((Enfocar?1.:0.)-f.Foco)*k;
    f.Aumento+=(Acercamiento-f.Aumento)*k;
    const V referencia=Plano==5?V(7.36,-112.34,40.24):V(25.57,-100.49,70.19);
    V centro=Plano==5?V(0.,-7.,31.):V(0.,-8.,55.5);
    const double dist0=(referencia-centro).Length();
    const FRotator mira=(centro-referencia).Rotation();
    const FRotator rot((Marco?-9.174:mira.Pitch)-d.Elevacion,(Marco?94.113:mira.Yaw)+d.Giro,0.);
    const FRotationMatrix base(rot);
    const V dir=rot.Vector(),der=base.GetScaledAxis(EAxis::Y),arr=base.GetScaledAxis(EAxis::Z);
    if(Marco)centro=referencia+FRotator(-9.174,94.113,0.).Vector()*dist0;
    if(Enfocar&&Puntos.Contains(Tocado))f.Mirar=Puntos.FindRef(Tocado);
    if(f.Foco>.001)centro=FMath::Lerp(centro,f.Mirar,f.Foco);
    const double focal=h/(2.*tang);
    const double dist=dist0*FMath::Pow(.56,f.Foco)/FMath::Max(.454,f.Aumento);
    const V cam=centro-dir*dist;
    a.Cam->SetActorLocationAndRotation(cam,rot);
    f.Centro=centro;f.Campo=2.*dist*tang;f.Pixel=focal/dist;f.Diana=V2(-99.,-99.);
    d.Eje=d.Objetivo=V2(.5*w,.5*h);d.Radio=h*.19;
    f.Pantalla.Reset();f.Anclas.Reset();IDs.Reset();f.Nombre=Rotulos;
    auto& e=a.E;e.Inicia();e.T=f.T;
    if(Plano==5&&Puntos.Contains(2248)&&a.Malla.IsValid()){
        auto* m=a.Malla.Get();
        if(!f.Inicial.IsValid()){
            f.Inicial.Reset(m->GetMaterial(0));
            f.Material.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Astra/M_AstraFoco.M_AstraFoco")));
            if(f.Material.IsValid())m->SetMaterial(0,f.Material.Get());
            m->ClearAllMeshSections();m->SetWorldTransform(FTransform::Identity);
            for(auto& p:e.Piel)p.Anterior=0;
            AstraDorsal::Construir(e,true,true);
            F::Transferir(e.Piel[0],m,f.Material.IsValid(),V::ZeroVector,V::ZeroVector,1.,50.,0);
        }
    }
    auto ancla=[&](int i,uint32 color){
        if(!Puntos.Contains(i))return;
        const V p=Puntos.FindRef(i);
        const V v=p-cam;const double z=(v|dir);
        if(z<=.08*dist)return;
        const V2 q(w*.5+(v|der)*focal/z,h*.5-(v|arr)*focal/z);
        f.Pantalla.Add(q);
        IDs.Add(i);
        e.Rotulo(p,Nombre(i),q.X<w*.5?-1:1,0.,color);
    };
    if(FMath::Abs(FMath::UnwindDegrees(d.Giro))<24.&&FMath::Abs(d.Elevacion)<26.&&(Plano==1||Plano==3||Plano==4||Plano==5||Piel<48.)){
        if(Plano==5){ancla(2248,P::Menta);ancla(2249,P::Menta);ancla(267,P::Oro);ancla(242,P::Azul);}
        else if(Plano==0||Plano==4||Plano==1){
            ancla(269,P::Oro);ancla(326,P::Menta);ancla(267,P::Oro);
            if(Plano==1){ancla(268,P::Menta);ancla(327,P::Oro);ancla(266,P::Menta);}
            else{ancla(254,P::Azul);ancla(229,P::Azul);ancla(242,P::Menta);}
        }else if(Plano==2){
            ancla(290,P::Oro);ancla(291,P::Oro);ancla(229,P::Azul);ancla(254,P::Azul);ancla(242,P::Menta);ancla(293,P::Menta);
        }else{ancla(606,P::Oro);ancla(710,P::Azul);}
    }
    f.Anclas=e.Rotulos;
}
void FAstraDorso::Dibujar(P& p,D& d){
    const bool film=p.A.Grabador.IsValid()&&!Cuadro;
    using namespace DorsoAstra;
    if(film&&!Rotulos)return;
    const double w=p.W,h=p.H;
    auto& f=*d.Libro;
    const TCHAR* nombres[]={TEXT("Superficie"),TEXT("Trapecio"),TEXT("Sin trapecio"),TEXT("Soporte"),TEXT("Músculos"),TEXT("Dorsal 3.0")};
    if(!film){
        p.Hit(0.,69.,w,h-201.,TEXT("ver.girar"));
        p.Caja(0.,0.,w,72.,0x071320,.977f);
        p.Caja(0.,71.,w,1.,P::Linea);
        p.Txt(28.,10.,TEXT("ANATOMY   /   ASTRA      ·      ATLAS MUSCULAR"),10.2,P::Menta,true,427.);
        p.Txt(28.,30.,Tocado>0?Nombre(Tocado):FString(TEXT("Espalda y hombros")),19.,P::Blanco,true,432.);
        const double x=w-908.;
        for(int j=0;j<(Puntos.Contains(2248)?6:5);++j)p.Boton(x+120.*j,16.,114.,39.,nombres[j],TEXT("ver.dorso.capa.")+FString::FromInt(j),Plano==j,11.8);
        p.Boton(w-161.,16.,133.,39.,TEXT("Cerrar    Esc"),TEXT("ver.cerrar"),false,11.8,P::Gris);
        if(FMath::Abs(FMath::UnwindDegrees(d.Giro))<27.&&FMath::Abs(d.Elevacion)<28.){
        p.Caja(26.,93.,208.,42.,0x071420,.84f);
        p.Txt(36.,104.,TEXT("IZQUIERDA  ·  POSTERIOR"),10.7,P::Gris,true,191.,1);
        p.Caja(w-235.,93.,209.,42.,0x071420,.84f);
        p.Txt(w-225.,104.,TEXT("POSTERIOR  ·  DERECHA"),10.7,P::Gris,true,190.,1);
        }
    }
    if(Rotulos)f.MostrarPuntos(p,d,film);
    const double lx=w-58.,ly=h-(film?72.:170.);
    const int cm=f.Pixel>31.?2:5;
    const double ancho=cm*f.Pixel;
    p.Caja(lx-ancho-9.,ly-38.,ancho+18.,51.,0x071420,.71f);
    p.Txt(lx-ancho,ly-33.,FString::FromInt(cm)+TEXT(" cm"),11.6,P::Blanco,true,ancho,1);
    p.Linea2(lx-ancho,ly,lx,ly,P::Blanco,1.6);
    for(int i=0;i<2;i++)p.Linea2(lx-i*ancho,ly,lx-i*ancho,ly-7.,P::Blanco,1.6);
    if(film)return;
    p.Caja(0.,h-138.,w,138.,0x071320,.978f);p.Caja(0.,h-138.,w,1.,P::Linea);
    p.Txt(27.,h-121.,TEXT("ACABADO  ·  MISMA MALLA"),10.6,P::Menta,true,305.);
    p.Boton(27.,h-94.,140.,38.,TEXT("A    Clásico"),TEXT("ver.dorso.a"),!Actual,12.);
    p.Boton(174.,h-94.,140.,38.,TEXT("B    Fibras"),TEXT("ver.dorso.b"),Actual,12.);
    p.Txt(27.,h-43.,TEXT("BodyParts3D   ·   CC BY 4.0"),10.6,P::Tenue,false,286.);
    const bool piel=Plano==0||Plano==2;
    p.Txt(349.,h-121.,piel?TEXT("OPACIDAD DE LA PIEL"):TEXT("PIEL OCULTA EN ESTA CAPA"),10.6,piel?P::Menta:P::Tenue,true,266.);
    const double xb=352.+1.95*Piel;
    p.Caja(352.,h-78.,195.,4.,P::Linea);
    if(piel){
        p.Caja(352.,h-78.,1.95*Piel,4.,P::Menta);
        p.Caja(xb-4.,h-86.,8.,20.,P::Menta);p.Hit(352.,h-96.,195.,39.,TEXT("ver.dorso.piel"));
    }
    p.Txt(554.,h-88.,FString::FromInt(piel?FMath::RoundToInt32(Piel):0)+TEXT(" %"),12.4,P::Gris,true,72.,1);
    p.Txt(350.,h-43.,TEXT("Arrastrá para girar    ·    Rueda para acercar"),10.5,P::Tenue,false,286.);
    p.Caja(646.,h-115.,1.,94.,P::Linea);
    p.Parrafo(675.,h-117.,w-1110.,Guion(Plano,Tocado),12.9,P::Blanco,4);
    p.Boton(w-401.,h-114.,116.,36.,TEXT("Rótulos   N"),TEXT("ver.nombres"),Rotulos,11.6);
    p.Boton(w-276.,h-114.,120.,36.,TEXT("Centrar   R"),TEXT("ver.libro.centro"),false,11.6);
    p.Boton(w-146.,h-114.,50.,36.,TEXT("−"),TEXT("ver.libro.lejos"),false,15.);
    p.Boton(w-87.,h-114.,54.,36.,TEXT("+"),TEXT("ver.libro.zoom"),false,15.);
    if(Plano!=5)p.Boton(w-401.,h-67.,178.,36.,TEXT("Encuadre original"),TEXT("ver.dorso.marco"),Marco,11.2,P::Azul);
    if(Plano!=5)p.Boton(w-214.,h-67.,181.,36.,TEXT("Piel del ejemplo   12 %"),TEXT("ver.dorso.inicio"),false,11.2,P::Gris);
}
bool FAstraDorso::Orden(A& a,D& d,const FString& k,double u){
    if(k==TEXT("ver.cerrar")||k==TEXT("atras"))return false;
    if(k==TEXT("ver.dorso.a")||k==TEXT("ver.dorso.b"))Actual=a.AcabadoMuscular(k==TEXT("ver.dorso.b"));
    else if(k==TEXT("ver.dorso.marco")){bool m=!Marco;Centrar(d);Marco=m;}
    else if(k==TEXT("ver.dorso.inicio")){Piel=12.;Plano=0;}
    else if(k==TEXT("ver.dorso.piel"))Piel=FMath::Clamp(100.*u,0.,100.);
    else if(k.StartsWith(TEXT("ver.dorso.capa."))){
        Plano=FMath::Clamp(FCString::Atoi(*k.Mid(15)),0,Puntos.Contains(2248)?5:4);
        Centrar(d);
        if(Tocado>0){Tocado=-1;d.Libro->Objeto.Reset();}
    }
    else if(k.StartsWith(TEXT("ver.libro.id."))){
        const int i=FCString::Atoi(*k.Mid(13));if(IDs.IsValidIndex(i))Marcar(d,IDs[i]);
    }
    else if(k==TEXT("ver.libro.centro"))Centrar(d);
    else if(k==TEXT("ver.libro.zoom")||k==TEXT("ver.doble"))Rueda(1.);
    else if(k==TEXT("ver.libro.lejos"))Rueda(-1.);
    else if(k==TEXT("ver.nombres"))Rotulos=!Rotulos;
    return true;
}
bool FAstraDorso::Tecla(A& a,D& d,const FKey& k){
    if(k==EKeys::Escape){
        if(Enfocar){Centrar(d);return true;}
        return false;
    }
    if(k==EKeys::R)Centrar(d);
    else if(k==EKeys::N)Rotulos=!Rotulos;
    else if(k==EKeys::Up||k==EKeys::Down)Rueda(k==EKeys::Up?1.:-1.);
    else if(k==EKeys::Tab)Actual=a.AcabadoMuscular(!Actual);
    else if(k==EKeys::Left||k==EKeys::Right)Orden(a,d,TEXT("ver.dorso.capa.")+FString::FromInt((Plano+(k==EKeys::Right?1:Puntos.Contains(2248)?5:4))%(Puntos.Contains(2248)?6:5)),0.);
    else return k!=EKeys::B;
    return true;
}
bool FAstraDorso::Rueda(double delta){
    Acercamiento=FMath::Clamp(Acercamiento*FMath::Pow(1.185,delta),.46,Enfocar?2.7:3.5);return true;
}
#if !UE_BUILD_SHIPPING
void FAstraDorso::Prueba(A& a,D& d,int n){
    Marco=(n&2)!=0;
    Rotulos=(n&4)!=0;Cuadro=(n&8)!=0;
    Plano=FMath::Clamp((n>>4)&7,0,Puntos.Contains(2248)?5:4);
    Piel=n&128?0.:12.;
    Acercamiento=n&256?1.7:1.;
    Actual=a.AcabadoMuscular((n&1)!=0);
    if(!(n&512)){Tocado=-1;Enfocar=false;d.Libro->Objeto.Reset();}
    if(n&512)Marcar(d,Tocado>0?-1:269);
}
bool FAstraDorso::Filmar(A& a,const FString& ruta,double t){
    if(!a.Grabador||!a.Capitulos.IsValidIndex(a.Actual)||ruta!=TEXT("libro_espalda"))return false;
    if(!a.Vista){
        auto d=MakeShared<D>();
        if(!d->Mostrar(a,a.Cap().Id,0))return false;
        F::Iniciar(*d);if(!Abrir(a,*d))return false;
        a.Vista=d;
    }
    if(!a.Vista->Libro||!a.Vista->Libro->Dorso)return false;
    auto s=a.Vista->Libro->Dorso;int n=FMath::RoundToInt32(t);
    if(s->Tejido!=n){s->Prueba(a,*a.Vista,n);s->Tejido=n;}
    return true;
}
#endif
