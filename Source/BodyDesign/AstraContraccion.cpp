// Modelos de alta resolución, mallas locales y ejercicios de la película de oxígeno.
// La vista existe solo mientras está seleccionado uno de los 43 pasos de músculo.
#include "AstraContraccion.h"
#include "AstraContraccionModelo.h"
#include "AstraPantalla.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Camera/CameraComponent.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Crc.h"
#include "ProceduralMeshComponent.h"

bool AstraMotorMiosina(FAstraDibujo& E);

namespace AstraContraccionLocal
{
using namespace AstraFibraFisica;
using V=FVector;
using XY=FVector2D;
using Pincel=FAstraPintor;
using Comp=UProceduralMeshComponent;
using FPieza3D=TWeakObjectPtr<Comp>;
constexpr double PiA=Tau*.5;
constexpr uint32 Noche=0x061622,Mar=0x0D2534,Borde=0x294454,Agua=0x73E1C3,Dorado=0xFFCA72,
    Azul=0x7CCFF3,Rosa=0xFD917B,Lila=0xBDA8ED,Claro=0xF0F6F9,Gris=0xB2C9D5,Tenue=0x86A7B8,Oscuro=0x091D2B;
constexpr uint32
    O2=0x64EEF2,Ion=0xA7DAFF,ADP=0x83D9C3,Fos=0xFFE36F,Ven=0x4B96D6,Art=0xF15348,
    Banda=0xBD5F53,Mio=0xEDB264,Fina=0x79C7DA;
inline V LX(double c){return V(c,0.,0.);}
inline V LY(double c){return V(0.,c,0.);}
inline V LZ(double c){return V(0.,0.,c);}
inline V Mez(V a,V b,double f){return a+(b-a)*f;}
inline V Arco(V a,V b,V c,double t){return Mez(Mez(a,b,t),Mez(b,c,t),t);}
inline V Arco(V a,V b,V c,V d,double t){return Mez(Arco(a,b,c,t),Arco(b,c,d,t),t);}
inline double Ond(double t){return .5-.5*std::cos(Tau*t);}
inline double Azar(int i){return Frac(3817.4342*std::sin(137.852*i+32.04));}
inline double Ver(double t){return Ventana(t,0.,.073,.917,1.);}
inline FColor Tinta(uint32 c,double k=1.)
{
    FLinearColor L0=AstraColor(c);L0.R*=float(k);L0.G*=float(k);L0.B*=float(k);return L0.ToFColor(false);
}
static FString Num(double x,int d=1)
{
    if(FMath::Abs(x)<.000001)x=0.;
    FString t=d==3?FString::Printf(TEXT("%.3f"),x):d==2?FString::Printf(TEXT("%.2f"),x):
        d==1?FString::Printf(TEXT("%.1f"),x):FString::Printf(TEXT("%.0f"),x);
    return t.Replace(TEXT("."),TEXT(",")).Replace(TEXT("-"),TEXT("−"));
}
static FString Entero(int n){return FString::FromInt(n);}
static FString Porc(double f,int d=1){return Num(f*100.,d)+TEXT(" %");}
static uint32 U32(const uint8* s){return uint32(s[0])|(uint32(s[1])<<8)|(uint32(s[2])<<16)|(uint32(s[3])<<24);}
static int U16(const uint8* s){return int(s[0])+(int(s[1])<<8);}
static double F32(const uint8* s){float a=0.f;FMemory::Memcpy(&a,s,4);return double(a);}
static V Triple(const uint8* s){return V(F32(s),F32(s+4),F32(s+8));}
static void Destruir(FPieza3D& c)
{
    if(auto* m=c.Get()){m->SetVisibility(false);m->DestroyComponent();}
    c.Reset();
}
struct FDatos
{
    int32 Inicio=0,NV=0,NF=0;
    V Centro=V::ZeroVector;
    double K=1.;
    TArray<V> Marcas;
    FPieza3D Malla;
    bool SeUsa=false,Velada=false;
};
struct FMarca
{
    V P;
    FString Nombre;
    uint32 Color;
    int Lado;
    double Alto;
};
struct FCamara
{
    V Ojo=V::ZeroVector,Frente=V::ForwardVector,Derecha=V::RightVector,Arriba=V::UpVector;
    double W=1600.,H=900.,Ancho=904.,Base=708.,Focal=1300.,Px=15.;
    double Altura=30.,Mm=0.;
    V Centro=V::ZeroVector;
    double Giro=-90.,Elevacion=6.,Roll=0.;
    FTransform AlMundo=FTransform::Identity;
    // No se cambia la óptica del visor general. Las unidades locales cambian con cada escala.
    void Definir(V c,double alto,double giro,double eleva,double mm,double roll=0.)
    {
        Centro=c;Altura=FMath::Max(.000001,alto);Giro=giro;Elevacion=eleva;Mm=mm;Roll=roll;
    }
    void Avanzar(FAstraAtlas& a,double alfa,double beta,double zoom)
    {
        W=a.Ancho;H=a.Alto;Ancho=.565*W;Base=H-192.;
        const double alto=FMath::Min(Base-134.-96.,(Ancho-18.)*.548);
        const double fov=Lim(double(a.Cam->GetCameraComponent()->FieldOfView),10.,135.);
        Focal=.5*W/std::tan(fov*PiA/360.);
        Px=FMath::Max(1.,alto)*Lim(zoom,.45,3.5)/30.;
        const double x=(Ancho+17.)*.5,y=(134.+Base)*.5+2.;
        const V r(1.,(x-W*.5)/Focal,(H*.5-y)/Focal);
        const FQuat q1=FRotator(-Lim(Elevacion+beta,-84.,84.),Giro+alfa,Roll).Quaternion();
        const FQuat q=(q1*FQuat::FindBetweenNormals(r.GetSafeNormal(),V::ForwardVector)).GetNormalized();
        Frente=q.GetAxisX();Derecha=q.GetAxisY();Arriba=q.GetAxisZ();
        Ojo=-q.RotateVector(r)*(Focal/Px);
        const double k=30./Altura;
        AlMundo=FTransform(FQuat::Identity,-Centro*k,V(k));
        a.Cam->SetActorLocationAndRotation(Ojo,q);
    }
    bool Proyectar(V punto,XY& uv)const
    {
        const V dif=AlMundo.TransformPosition(punto)-Ojo;
        const double z=dif|Frente;
        if(z<=.5)return false;
        uv=XY(W*.5+(dif|Derecha)*Focal/z,H*.5-(dif|Arriba)*Focal/z);
        return uv.X>34.&&uv.X<Ancho-22.&&uv.Y>178.&&uv.Y<Base-50.;
    }
};
enum class EPlano : uint8 { Atlas,Haz,Capilar,Azucar,Placa,Triada,Regulacion,Sarco,Motor,Reserva,Cadena,Lactato,Estructura };

struct FVisor
{
    TWeakObjectPtr<AActor> Propietario;
    TWeakObjectPtr<UMaterialInterface> Material[2];
    FPieza3D Movimiento;
    TArray<uint8> Bin;
    TMap<int32,FDatos> Partes;
    TStrongObjectPtr<UTexture2D> Foto;
    mutable FSlateBrush PincelFoto;
    bool Leido=false,Valido=false,Datos=false,FotoLeida=false,Video=false,MotorDisponible=false;
    TArray<FMarca> Anclas;
    FAstraDibujo D;
    FCamara Cam;
    FAjustes Ajustes;
    FValores M;
    FString Fase,Ruta,Nombre,Detalle,Procedencia;
    EPlano Plano=EPlano::Capilar;
    // Cortes controlados del mapa, en coordenadas de BodyParts3D (centímetros).
    V Pivote=V(5.3,-7.1,-48.);
    int P()const{return M.Paso;}
    double U()const{return M.Punto;}
    double Z()const{return M.Foco;}
    double T()const{return M.Mov;}
    bool Primario()const{return Ajustes.Foco<0.;}
    bool Preparar(FAstraAtlas& a);
    bool Leer();
    void FotoMusculo();
    Comp* Nueva(bool dos=false);
    bool Activar(int id,bool transparente=false);
    V Marca(int id,int j)const;
    void Liberar();
    ~FVisor(){Liberar();}
    void Mostrar(FAstraAtlas& a,double giro,double eleva,double zoom);
    bool Orden(const FString& codigo,double frac);
    void Rotulo(V p,const FString& s,uint32 color,int lado,double altura)
    {
        if(!p.ContainsNaN()&&Anclas.Num()<7)Anclas.Add({p,s,color,lado,altura});
    }
    void NombrePlano(const TCHAR* t,const TCHAR* leyenda,const TCHAR* origen)
    {
        Nombre=t;Detalle=leyenda;Procedencia=origen;
    }
    void Bola(V p,double r,uint32 c,int n=8)
    {
        if(r>.00002)D.Bola(p,V(r),c,FRotator::ZeroRotator,n);
    }
    void Linea(V a,V b,double r,uint32 c,int n=7)
    {
        if(r>.00002&&(a-b).SizeSquared()>.00000001)D.Tubo({a,b},r,c,n);
    }
    void Halo(V p,double r,uint32 c)
    {
        const int k=D.Capa;D.Capa=1;Bola(p,r,c,10);D.Capa=k;
    }
    void Gas(V p,double radio,double q)
    {
        const V v=V(std::cos(q),.24*std::sin(q*2.),std::sin(q))*radio*.80;
        Bola(p+v,radio,O2);Bola(p-v,radio,0x77D8F4);
    }
    void Ruta3(V a,V b,V c,V d,double r,uint32 color,int n=18);
    void Circulo(V p,V e1,V e2,double r,double grosor,uint32 c,double paso=1.);
    void Mito(V p,double k,double fase);
    void Bicapa(V p,double largo,double r,int n=2);
    void AnilloAzucar(V p,double k,double t,bool fosfato=false);
    void Fosforilo(V p,double k,double t);
    void Nucleotido(V p,double k,double t,double ultimo);
    void Cinta(V p,double r,double z,double semi,uint32 c,int n=12,int filas=30,double corte=0.);
    void Eritrocito(V p,double r,double sat,double angulo,double inclinacion);
    void Escoger();
    void Atlas();
    void Fasciculos();
    void Lecho(double alto,double f);
    void Estria(V p,double r,double semi,int n);
    void Micro();
    void Azucar();
    void Sinapsis();
    void Triada();
    void Regulacion();
    void Sarcomero();
    void Motor();
    void Reserva();
    void Cadena();
    void Lactato();
    void Estructura();
    void Pintar(Pincel& p,double x,double y,double w,double h)const;
    void PintarIzquierda(Pincel& p)const;
    void Grafico(Pincel& p,double x,double y,double w,double h)const;
    void VerMuestra(Pincel& p,double x,double y,double w,double h)const;
};
void FVisor::Liberar()
{
    for(auto& x:Partes)Destruir(x.Value.Malla);
    Partes.Empty();Bin.Empty();Destruir(Movimiento);
    Foto.Reset();Valido=false;Datos=false;
}
Comp* FVisor::Nueva(bool dos)
{
    AActor* a=Propietario.Get();
    if(!a||!Material[0].IsValid()||!Material[1].IsValid())return nullptr;
    Comp* m=NewObject<Comp>(a,NAME_None,RF_Transient);
    if(!m)return nullptr;
    m->SetMobility(EComponentMobility::Movable);
    m->SetCanEverAffectNavigation(false);
    m->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    m->SetCastShadow(!dos);m->SetVisibility(false);
    m->SetMaterial(0,Material[0].Get());
    if(dos)m->SetMaterial(1,Material[1].Get());
    m->RegisterComponent();
    m->SetWorldTransform(FTransform::Identity);
    return m;
}
bool FVisor::Preparar(FAstraAtlas& a)
{
    if(Leido)return Valido;
    if(!a.Malla.IsValid()||!a.Malla->GetOwner())return false;
    Leido=true;
    Propietario=a.Malla->GetOwner();
    for(int j=0;j<2;j++)Material[j]=a.Malla->GetMaterial(j);
    Movimiento=Nueva(true);
    Valido=Movimiento.IsValid();
    Datos=Valido&&Leer();
    if(!Datos){Bin.Empty();Partes.Empty();}
    return Valido;
}
bool FVisor::Leer()
{
    const FString f=AstraDatos::Ruta(TEXT("origenes/contraccion_3d.bin"));
    if(!FFileHelper::LoadFileToArray(Bin,*f)||Bin.Num()!=8117452)return false;
    const auto* b=Bin.GetData();
    if(FMemory::Memcmp(b,"ASTRACON",8)||U32(b+8)!=1u||U32(b+12)!=38u||U32(b+16)!=uint32(Bin.Num()-24)||
       U32(b+20)!=0x6A3D8A70u||FCrc::MemCrc32(b+24,Bin.Num()-24)!=0x6A3D8A70u)return false;
    int32 x=24;
    for(int j=0;j<38;j++){
        if(x>Bin.Num()-32)return false;
        const int32 id=int32(U32(b+x)),nv=int32(U32(b+x+4)),nf=int32(U32(b+x+8)),nm=int32(U32(b+x+12));
        if(id<=0||id>309||Partes.Contains(id)||nv<1||nv>65535||nf<1||nf>135000||nm<0||nm>64)return false;
        const int32 fin=x+32+12*nv+6*nf+12*nm;
        if(fin>Bin.Num())return false;
        FDatos& m=Partes.Add(id);m.Inicio=x+32;m.NV=nv;m.NF=nf;
        m.Centro=Triple(b+x+16);m.K=F32(b+x+28);
        if(m.Centro.ContainsNaN()||!std::isfinite(m.K)||m.K<=0.)return false;
        for(int i=0;i<nm;++i)m.Marcas.Add(Triple(b+fin-(nm-i)*12));
        x=fin;
    }
    if(Partes.Contains(4)&&Partes[4].Marcas.Num()==5)Pivote=Partes[4].Marcas[4];
    return x==Bin.Num();
}
V FVisor::Marca(int id,int j)const
{
    const auto* p=Partes.Find(id);
    return p&&p->Marcas.IsValidIndex(j)?p->Marcas[j]:V::ZeroVector;
}
bool FVisor::Activar(int id,bool transparente)
{
    FDatos* t=Partes.Find(id);
    if(!t)return false;
    if(!t->Malla.IsValid()){
        const uint8* s=Bin.GetData()+t->Inicio;
        FAstraPiel g;
        g.V.Reserve(t->NV);g.N.Reserve(t->NV);g.C.Reserve(t->NV);g.I.Reserve(3*t->NF);
        for(int j=0;j<t->NV;j++,s+=12){
            const V p=t->Centro+V(int16(U16(s)),int16(U16(s+2)),int16(U16(s+4)))*t->K;
            const V n=V(int8(s[6]),int8(s[7]),int8(s[8])).GetSafeNormal();
            const auto c=FLinearColor::FromSRGBColor(FColor(s[9],s[10],s[11])).ToFColor(false);
            g.Vertice(p,n,c);
        }
        for(int j=0;j<t->NF;j++,s+=6){
            const int i=U16(s),k=U16(s+2),l=U16(s+4);
            if(i>=t->NV||k>=t->NV||l>=t->NV)return false;
            g.Cara(i,k,l);
        }
        Comp* m=Nueva();
        if(!m)return false;
        t->Malla=m;
        g.Subir(m,0);
    }
    t->SeUsa=true;
    if(t->Velada!=transparente){
        t->Velada=transparente;
        t->Malla->SetCastShadow(!transparente);
        t->Malla->SetMaterial(0,Material[transparente?1:0].Get());
    }
    return true;
}
void FVisor::FotoMusculo()
{
    if(FotoLeida)return;
    FotoLeida=true;
    TArray<uint8> foto;
    if(!FFileHelper::LoadFileToArray(foto,*AstraDatos::Ruta(TEXT("placas/ev_sarcomero.jpg")))||
       foto.Num()!=203183||FCrc::MemCrc32(foto.GetData(),foto.Num())!=0xb2231832u)return;
    Foto.Reset(FImageUtils::ImportBufferAsTexture2D(foto));
    if(!Foto.IsValid()||Foto->GetSizeX()!=1617||Foto->GetSizeY()!=1049){Foto.Reset();return;}
    PincelFoto.SetResourceObject(Foto.Get());PincelFoto.DrawAs=ESlateBrushDrawType::Image;
}
void FVisor::Mostrar(FAstraAtlas& a,double giro,double eleva,double zoom)
{
    for(auto& x:Partes)x.Value.SeUsa=false;
    D.Inicia();D.Id=TEXT("m_paso");D.T=M.Reloj;D.U=M.U;D.Fase=U();D.Frase=P()-1;
    D.Flujo=FAstraFlujo();Anclas.Reset();MotorDisponible=false;
    if(EsMuestra(P()))FotoMusculo();
    Escoger();
    Cam.Avanzar(a,giro,eleva,zoom);
    for(auto& x:Partes)if(Comp* m=x.Value.Malla.Get()){
        if(x.Value.SeUsa)m->SetWorldTransform(Cam.AlMundo);
        if(m->IsVisible()!=x.Value.SeUsa)m->SetVisibility(x.Value.SeUsa);
    }
    if(auto* m=Movimiento.Get()){
        m->SetWorldTransform(Cam.AlMundo);
        for(int k=0;k<2;++k)D.Piel[k].Subir(m,k);
        m->SetVisibility(D.Piel[0].V.Num()+D.Piel[1].V.Num()>0);
    }
}

#include "AstraContraccionFormas.inl"
#include "AstraContraccionViaje.inl"
#include "AstraContraccionMusculo.inl"
#include "AstraContraccionEnergia.inl"
#include "AstraContraccionLectura.inl"
#include "AstraContraccionPanel.inl"
}
struct FAstraContraccion::FEstado final : AstraContraccionLocal::FVisor {};
FAstraContraccion::~FAstraContraccion()=default;

void FAstraContraccion::Actualizar(FAstraAtlas& A,const FString& Fase,const FString& Ruta,int32 Paso,
    double Segundo,double Progreso,double Giro,double Eleva,double Zoom)
{
    if(!AstraFibraFisica::Disponible(Paso)||!A.Cam.IsValid()||!A.Malla.IsValid()||!A.Malla->GetOwner()){
        Estado.Reset();return;
    }
    if(Estado&&Estado->Leido&&(!Estado->Movimiento.IsValid()||Estado->Propietario.Get()!=A.Malla->GetOwner()))Estado.Reset();
    if(!Estado)Estado=MakeShared<FEstado>();
    auto& s=*Estado;
    if(!s.Preparar(A))return;
    s.Video=A.Grabador.IsValid();
    if(s.Ajustes.Paso!=Paso||s.Fase!=Fase||s.Ruta!=Ruta||s.Video)s.Ajustes.Reponer(Paso);
    s.Fase=Fase;s.Ruta=Ruta;
    s.M.Evaluar(Paso,Progreso,Segundo,s.Ajustes);
    s.Mostrar(A,Giro,Eleva,Zoom);
}
bool FAstraContraccion::Lista()const
{
    return Estado&&Estado->Valido&&Estado->Datos&&Estado->Movimiento.IsValid();
}
void FAstraContraccion::Pintar(FAstraPintor& P,double X,double Y,double An,double Al)
{
    if(Estado&&Estado->Valido){Estado->Pintar(P,X,Y,An,Al);return;}
    P.Caja(X,Y,An,Al,FAstraPintor::Fondo);
    P.Txt(X+24.,Y+25.,TEXT("El visor de músculo requiere materiales de tejido y membrana."),16.,FAstraPintor::Rojo,true,An-48.);
}
bool FAstraContraccion::Orden(const FString& O,double Frac)
{
    return Estado&&Estado->Valido&&!Estado->Video&&O.StartsWith(TEXT("ver.con."))&&Estado->Orden(O,AstraFibraFisica::Lim(Frac));
}

