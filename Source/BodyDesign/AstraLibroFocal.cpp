#include "AstraLibroFocal.h"
#include "AstraDorso.h"
#include "AstraEstudioCorazon.h"
#include "AstraRinonFocal.h"
#include "AstraOvilloFocal.h"
#include "AstraOjoFocal.h"
#include "AstraFocosAtlas.h"
#include "AstraPantalla.h"
#include "AstraRelato.h"
#include "AstraPaseos.h"
#include "AstraReferencias3D.h"
#include "Materials/MaterialInterface.h"
#include "Camera/CameraComponent.h"
#include "Circulacion.h"

namespace FocoGeom {
using V=FVector;
using V2=FVector2D;
static double Mezclar(double a,double b,double t){return FMath::Lerp(a,b,t);}
static double S(double l,double a,double b){return FMath::SmoothStep(a,b,l);}
using D=FAstraLibroFocal::FDestino;
// El punto elegido se queda a la vista. Con un cambio de escala de varios
// órdenes de magnitud una interpolación lineal de centros lo perdería de inmediato.
static D Hacia(const D& x,const D& y,double t){
    if(t<=0.)return x;
    if(t>=1.)return y;
    const double h=x.Alto*FMath::Pow(y.Alto/x.Alto,t);
    return {y.Punto+(x.Punto-y.Punto)*((1.-t)*h/x.Alto),h,x.Giro+t*FMath::FindDeltaAngleDegrees(x.Giro,y.Giro),
            Mezclar(x.Elev,y.Elev,t)};
}
static void Subir(FAstraPiel& m,UProceduralMeshComponent* mesh,bool especial,const V& ancla,const V& centro,double esc,double alto,int capa,const TArray<FVector>* reposo=nullptr){
    if(m.V.IsEmpty()||m.I.IsEmpty()){
        mesh->ClearMeshSection(capa);m.Anterior=0;return;
    }
    const bool local=capa==0&&especial;
    if(!local){
        if(esc!=1.)for(V& q:m.V)q=(q-centro)*esc;
        m.Subir(mesh,capa);
        return;
    }
    TArray<V2> A0,A1,A2,A3;
    const int num=m.V.Num();
    A0.SetNumUninitialized(num);A1.SetNumUninitialized(num);A2.SetNumUninitialized(num);A3.SetNumUninitialized(num);
    // El patrón se mantiene sujeto al tejido aunque cambie la distancia.
    // En las representaciones subcelulares no se inventa rugosidad milimétrica.
    const double mm=alto>1.?10.:alto>.04?175.:alto>.00045?3000.:0.;
    const int neutro=alto<.00045;
    for(int j=0;j<num;j++){
        V p=m.V[j],v=((reposo&&reposo->IsValidIndex(j)?(*reposo)[j]:p)-ancla)*mm;
        const bool miocito=reposo&&reposo->IsValidIndex(j)&&m.C[j].A>=228&&m.C[j].A<=230;
        if(miocito)v=(*reposo)[j];
        if(esc!=1.)m.V[j]=(p-centro)*esc;
        const V n=m.N[j];
        A0[j]=V2(v.X,v.Y);A1[j]=V2(v.Z,neutro&&!miocito?255.:double(m.C[j].A));
        A2[j]=V2(n.X,n.Y);A3[j]=V2(n.Z,1.);
    }
    const uint32 h=FCrc::MemCrc32(m.I.GetData(),m.I.Num()*sizeof(int32));
    const FProcMeshSection* b=mesh->GetProcMeshSection(capa);
    if(b&&m.Anterior==num&&b->ProcVertexBuffer.Num()==num&&h==m.Suma)
        mesh->UpdateMeshSection(capa,m.V,m.N,A0,A1,A2,A3,m.C,{});
    else mesh->CreateMeshSection(capa,m.V,m.I,m.N,A0,A1,A2,A3,m.C,{},false);
    m.Suma=h;m.Anterior=num;
}
}
using FLibro=FAstraLibroFocal;
void FLibro::Transferir(FAstraPiel& m,UProceduralMeshComponent* mesh,bool especial,const FVector& ancla,const FVector& centro,double esc,double alto,int capa,const TArray<FVector>* reposo){
    FocoGeom::Subir(m,mesh,especial,ancla,centro,esc,alto,capa,reposo);
}
void FLibro::Iniciar(D& d,double posicion){
    using namespace AstraDatos;
    if(d.Libro||!d.Ficha||!d.Zona||d.Paralelos||d.Comparando)return;
    auto f=MakeShared<FLibro>();f->Zona=Cadena(d.Ficha,TEXT("zona"));
    f->Rinon=f->Zona==TEXT("renal");f->Ojo=f->Zona==TEXT("ojo");
    if(f->Rinon?!AstraRinonFocal::Listo():f->Ojo?!AstraOjoFocal::Preparado():!AstraFocosAtlas::Disponible(f->Zona))return;
    f->Max=f->Rinon?8.:f->Ojo?(AstraOjoFocal::RodopsinaLista()?7.:6.):3.;
    f->Base=Leer(TEXT("origenes/libro_vecinos.json"));
    if(f->Base&&f->Base->HasField(f->Zona)){
        f->Contexto=f->Base->GetObjectField(f->Zona);
        for(auto& q:f->Contexto->GetArrayField(TEXT("agregar_antes_de_aislar")))f->Adyacentes.Add(int(q->AsNumber()));
    }
    f->Citas=Leer(TEXT("origenes/libro_detalles.json"));
    f->Id=d.IdPieza;
    f->Nivel=f->Objetivo=posicion>=0.?posicion:(f->Rinon?1.:f->Ojo?1.1:.82);
    d.Pos=d.Destino=f->Normal(f->Nivel);
    d.Libro=f;
}
bool FLibro::Activo(const D& d)const{return Visible&&!d.Paralelos&&!d.Comparando&&(!d.Relato||!d.Relato->Ejercicio);}
double FLibro::Region()const{return Rinon?1.62:Ojo?2.:1.;}
double FLibro::Normal(double q)const{return FMath::Clamp(q/Region(),0.,1.);}
FLibro::FDestino FLibro::Central(const D& d,double l)const{
    using namespace FocoGeom;
    FDestino inicial={V(0.,0.,4.),221.,-90.,0.};
    auto base=[&](int i)->FDestino{
        if(i==0)return inicial;
        if(Rinon)return {AstraRinonFocal::Centro(Izq,i),AstraRinonFocal::Alto(i),AstraRinonFocal::Giro(i),AstraRinonFocal::Elevacion(i)};
        if(Ojo)return {AstraOjoFocal::Centro(i),AstraOjoFocal::Alto(i),AstraOjoFocal::Giro(i),AstraOjoFocal::Elevacion(i)};
        if(i==1){
            V ext=.5*AstraDatos::Vector(d.Zona,TEXT("tam")),p=AstraDatos::Vector(d.Zona,TEXT("centro"));
            if(d.Referencias)d.Referencias->Enfoque(p,ext);
            double h=FMath::Max3(3.1*ext.Z,1.87*FMath::Max(ext.X,ext.Y),2.82);
            return {p,h,d.Zona->GetNumberField(TEXT("giro")),d.Zona->GetNumberField(TEXT("altura"))};
        }
        return {AstraFocosAtlas::Centro(Zona,i),AstraFocosAtlas::Alto(Zona,i),AstraFocosAtlas::Giro(Zona,i),AstraFocosAtlas::Elevacion(Zona,i)};
    };
    if(Ojo&&Quiasma)return base(-1);
    if(l<1.){
        FDestino s=base(1);
        if(Ojo){
            FDestino cara={V(1.09,1.76,73.5),28.,-88.,2.};
            if(l<.54)return Hacia(inicial,cara,l/.54);
            return Hacia(cara,s,(l-.54)/.46);
        }
        return Hacia(inicial,s,l);
    }
    if(Rinon){
        if(l<2.){
            auto b=base(2);
            const double k=(l-1.);
            b.Giro=Izq?-77.:-103.;
            auto r=Hacia(base(1),b,k);
            r.Giro+=FMath::Sin(k*UE_DOUBLE_PI)*7.*(Izq?1.:-1.);
            return r;
        }
        if(l<3.){
            auto a=base(2);a.Giro=Izq?-77.:-103.;
            FDestino corte={a.Punto+V(Izq?.59:-.59,-.38,-.09),15.79,-90.,.6};
            if(l<2.61)return Hacia(a,corte,(l-2.)/.61);
            return Hacia(corte,base(3),(l-2.61)/.39);
        }
        if(l>=7.){
            const FDestino centro={AstraRinonFocal::Polo(Izq)+AstraOvilloFocal::CentroMalla()*.0001,.0000115,-90.,72.};
            return l<7.58?Hacia(base(7),centro,(l-7.)/.58):Hacia(centro,base(8),(l-7.58)/.42);
        }
    }
    if(Ojo&&l>=7.-.00001&&Max>6.){
        auto vista=base(7);
        vista.Punto=AstraOjoFocal::CentroFase(RelojLocal);vista.Alto=AstraOjoFocal::AltoFase(RelojLocal);
        return vista;
    }
    const int k=FMath::Clamp(int(l),1,int(Max)-1);
    return Hacia(base(k),base(k+1),l-k);
}
void FLibro::Retirar(A& a,D& d){
    if(Dorso)Dorso->Limpiar(a);
    if(Corazon){Corazon->Busqueda.Cancelar();a.UltimaCapa.Reset();a.UltimaCapa.Add(-3);}
    if(a.Malla.IsValid()&&Inicial.IsValid()){
        a.Malla->SetMaterial(0,Inicial.Get());
        a.Malla->ClearAllMeshSections();
        for(auto& p:a.E.Piel)p.Anterior=0;
        a.Malla->SetWorldTransform(FTransform::Identity);
        a.Malla->SetVisibility(false);
        Inicial.Reset();Material.Reset();
    }
    if(d.Referencias)d.Referencias->Preparada=false;
    d.Periodo=-1;AnteriorGrupo=-99;ActualizarCapa=true;
}
void FLibro::Limpiar(A& a,D& d){if(d.Libro)d.Libro->Retirar(a,d);}
int32 FAstraAtlas::NumeroDePiezasFoco()const{return A->Org.Num();}
void FAstraAtlas::ActualizarPiezasFoco(TArray<FColor>&& Colores){A->CapaAstra(MoveTemp(Colores));}
void FLibro::Capas(A& a,D& d,bool puntos){
    const bool natural=!Rinon&&!Ojo;
    const double limite=Ojo?1.47:Rinon?.935:.82;
    const int op=d.Contexto?FMath::Clamp(FMath::RoundToInt32((1.-FocoGeom::S(Nivel,limite*.71,limite))*11.),0,11):0;
    const int vecinos=(d.Contexto&&natural&&!puntos)?FMath::RoundToInt32(10.*FocoGeom::S(Nivel,.27,.76)*(1.-FocoGeom::S(Nivel,1.01,1.37))):0;
    const int actual=op+vecinos*16+(puntos?256:0);
    d.Periodo=op;
    if(actual==AnteriorGrupo&&!ActualizarCapa)return;
    ActualizarCapa=false;AnteriorGrupo=actual;
    TArray<FColor> C;C.Init(FColor(0,0,0,255),a.NumeroDePiezasFoco());
    bool M[10]={},Fantasma[10]={};
    static constexpr int32 Off[]={0,432,722,1356,1759,1903,2182,2224,2230,2247,2248};
    auto encender=[&](int i,bool claro,int peso){
        if(!C.IsValidIndex(i))return;
        C[i]=claro?FColor(255,0,26,255):FColor(0,peso*7,6,255);
        for(int j=0;j<10;++j)if(i>=Off[j]&&i<Off[j+1]){
            if(claro)M[j]=true;else Fantasma[j]=true;
            break;
        }
    };
    if(op)for(int i=432;i<722;++i)if(!Ojo||i<460||i>478)encender(i,false,op);
    if(vecinos)for(int i:Adyacentes)encender(i,false,vecinos);
    if(natural&&!puntos){
        for(int i:d.Solidos){
            if(d.Referencias&&d.Referencias->Mallas.ContainsByPredicate([i](const auto& m){return m.Id==i;}))continue;
            encender(i,true,255);
        }
    }
    a.ActualizarPiezasFoco(MoveTemp(C));
    for(int i=0;i<10;++i){
        if(a.S[i].IsValid())a.S[i]->SetVisibility(M[i]);
        if(a.G[i].IsValid())a.G[i]->SetVisibility(Fantasma[i]);
    }
}

bool FLibro::Actualizar(A& a,D& d,double dt,double w,double h){
    if(!d.Libro)return false;
    auto& s=*d.Libro;
    if(!s.Activo(d)){
        if(s.Inicial.IsValid())s.Retirar(a,d);
        return false;
    }
    if(!a.Malla.IsValid()||!a.Cam.IsValid())return false;
    s.Camara(a,d,dt,w,h);return true;
}
void FLibro::Camara(A& a,D& d,double dt,double w,double h){
    if(Dorso){Dorso->Camara(a,d,dt,w,h);return;}
    using namespace FocoGeom;
    auto* m=a.Malla.Get();
    if(!Inicial.IsValid()){
        Inicial.Reset(m->GetMaterial(0));
        Material.Reset(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Astra/M_AstraFoco.M_AstraFoco")));
        if(Material.IsValid())m->SetMaterial(0,Material.Get());
        m->ClearAllMeshSections();m->SetWorldTransform(FTransform::Identity);
        for(auto& s:a.E.Piel)s.Anterior=0;
        ActualizarCapa=true;
    }
    if(Corazon){Corazon->Camara(a,d,dt,w,h);return;}
    const double delta=FMath::Clamp(dt,0.,.13);
    if(!d.Relato||Libre){
        if(Anterior>=0.&&FMath::Abs(d.Destino-Anterior)>.001&&FMath::Abs(Normal(Objetivo)-d.Destino)>.001){
            Objetivo=FMath::Clamp(d.Destino*Region(),0.,Max);
            if(FMath::IsNearlyEqual(d.Pos,d.Destino,.0001))Nivel=Objetivo;
        }
        const double dif=Objetivo-Nivel;
        // La vista manual se detiene en la coordenada solicitada, sin rebote.
        const double rapidez=FMath::Clamp(FMath::Abs(dif)*2.8,1.55,4.1);
        double avance=FMath::Clamp(dif*(1.-FMath::Exp(-11.5*delta)),-delta*rapidez,delta*rapidez);
        Nivel+=FMath::Abs(dif)<.0008?dif:avance;
        if(!Congelado)T+=delta;
        if(Ojo&&!Congelado&&Nivel>6.9998)RelojLocal+=delta;
        Dano+=(double(Lesion)-Dano)*(1.-FMath::Exp(-4.1*delta));
        d.Pos=Normal(Nivel);d.Destino=Normal(Objetivo);
    }
    Anterior=d.Destino;
    const bool puntos=Nivel>2.05;
    Capas(a,d,puntos);
    FDestino f=Central(d,Nivel);
    auto& e=a.E;e.Inicia();e.T=T;
    if(Rinon)AstraRinonFocal::Construir(e,Izq,Nivel,T,Plano,Dano);
    else if(Ojo)AstraOjoFocal::Construir(e,Quiasma?-1.:Nivel,Nivel>=6.99999?RelojLocal:(Nivel>=6.01?0.:T));
    else{
        if(d.Referencias&&!puntos){
            for(const auto& s:d.Referencias->Mallas)e.Superficie(s.V,s.N,s.I,s.Color,V::ZeroVector,V(1.,1.,1.));
            if(Nivel>=.76&&Nivel<1.5){
                int j=0;
                for(auto& s:d.Referencias->Senales){
                    const int k=j++;
                    e.Rotulo(s.P,s.Nombre,s.P.X<f.Punto.X?-1:1,3.15-1.46*k,s.Tinte);
                    if(k==4)break;
                }
            }
        }
        if(Nivel>=1.)AstraFocosAtlas::Construir(e,Zona,Nivel,T);
    }
    // Los vértices de alta resolución se recentran antes de ir a GPU. El
    // origen físico se conserva, incluso a distancias de pocos nanómetros.
    const double anim=1.-FMath::Exp(-9.*delta);
    Foco+=(double(!Objeto.IsEmpty())-Foco)*anim;
    Aumento+=(ZoomExtra-Aumento)*anim;
    if(Foco>.001){
        f.Punto=FMath::Lerp(f.Punto,Mirar,Foco);
        f.Alto*=FMath::Pow(.56,Foco);
    }
    f.Alto=FMath::Max(1.e-7,f.Alto/FMath::Clamp(Aumento,.7,2.62));
    f.Giro+=d.Giro;
    f.Elev=FMath::Clamp(f.Elev+d.Elevacion,-85.,85.);
    Campo=f.Alto;Centro=f.Punto;
    const FRotator rot(-f.Elev,f.Giro,0.);
    const FRotationMatrix base(rot);
    const V frente=rot.Vector(),derecha=base.GetScaledAxis(EAxis::Y),arriba=base.GetScaledAxis(EAxis::Z);
    const double focal=.5*w/FMath::Tan(FMath::DegreesToRadians(a.Cam->GetCameraComponent()->FieldOfView*.5));
    const double extra=Referir&&!a.Grabador?.116*w:0.;
    const double px=.5*w-extra,py=h*(a.Grabador?.474:.449);
    const double dist=Campo*focal/h;
    const V cam=f.Punto-(frente+derecha*((px-.5*w)/focal)+arriba*((.5*h-py)/focal))*dist;
    const double es=(Rinon||Ojo||puntos)&&Campo<6.?17./Campo:1.;
    const V origen=Rinon?AstraRinonFocal::Polo(Izq):Ojo?AstraOjoFocal::Retina():AstraFocosAtlas::Centro(Zona,2);
    Subir(e.Piel[0],m,Material.IsValid(),origen,f.Punto,es,Campo,0);
    Subir(e.Piel[1],m,false,origen,f.Punto,es,Campo,1);
    m->SetVisibility(!e.Piel[0].V.IsEmpty()||!e.Piel[1].V.IsEmpty());
    a.Cam->SetActorLocationAndRotation(es==1.?cam:(cam-f.Punto)*es,rot);
    auto proj=[&](V p){
        V v=p-cam;const double z=v|frente;
        if(z<dist*.034)return V2(-1.e6,-1.e6);
        return V2(w*.5+(v|derecha)*focal/z,h*.5-(v|arriba)*focal/z);
    };
    Pixel=h/Campo;
    d.Eje=V2(px,py);d.Objetivo=proj(f.Punto);d.Radio=h*.19;
    Aim=Rinon?AstraRinonFocal::Polo(Izq):Ojo?AstraOjoFocal::Retina():AstraFocosAtlas::Centro(Zona,2);
    if(Rinon&&Nivel<1.85)Aim=AstraRinonFocal::Centro(Izq,2);
    if(Ojo&&Nivel<2.)Aim=AstraOjoFocal::Centro(2);
    if(Rinon&&Nivel>=4.94&&Nivel<7.)Aim=Central(d,double(int(Nivel)+1)).Punto;
    Diana=proj(Aim);
    Pantalla.Reset();Anclas=e.Rotulos;
    for(const auto& r:Anclas)Pantalla.Add(proj(r.Ancla));
    if(d.Referencias)for(auto& s:d.Referencias->Senales){
        s.En=proj(s.P);s.Delante=s.En.X>0.&&s.En.Y>0.;
    }
}