// Anatomy Astra · ATP sintasa. Este visor pertenece a una presentación y no cambia la simulación general.
// Estructuras wwPDB y métodos en procedencia.json. Los indicadores y el reloj son explicativos.
#include "AstraTurbina.h"
#include "AstraTurbinaFisica.h"
#include "AstraPantalla.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "ProceduralMeshComponent.h"

namespace AstraMotorMolecular
{
namespace Et=AstraEnergiaTurbina;
using V=FVector;
using UV=FVector2D;
using Malla=UProceduralMeshComponent;
using Puntero=TWeakObjectPtr<Malla>;
static constexpr double Pi=3.14159265358979323846;
static constexpr uint32 Celeste=0x83D7F3,Verde=0x78E5CC,Coral=0xFF977B,Dorado=0xFFC971,
    Mora=0xCCAEFB,Marfil=0xEFF7FC,Gris=0xA9C2D4,GrisSuave=0x86A8BF,Proton=0xFFD07B,
    Fondo=0x0A1622,Fila=0x102434,Regla=0x284052,Acento=0x153849;
static constexpr uint32 Pigmentos[36]={
    0x538CBC,0x4B9ABF,0x5F9CCF,0xA185CD,0xB397E4,0x9479CA,0xF6AD47,0xBE865A,
    0x36A695,0x99FFE1,0x49C6AC,0x299E97,0x41C6AD,0x2B9893,0x4DC4AB,0x269388,
    0xD78038,0xF8C75C,0xDB7259,0xC88650,0xDEA174,0xAA6C4D,0x995538,0xE99D69,
    0xAD7456,0x915D45,0xBD835D,
    0x4C9CB9,0x559DC8,0x68A4CF,0xA283CE,0xBB99E5,0x9A76CB,0xEFAF51,0xB367CF,0x4A8CDB
};
struct FRigido
{
    double X,Y,Z,W,DX,DY,DZ;
    FQuat Q() const{return FQuat(X,Y,Z,W).GetNormalized();}
    V D() const{return V(DX,DY,DZ);}
};
struct FNucleo {V Punto; char Elemento; int Grupo;};
#include "AstraTurbinaGeo.inl"

static V XY(double a){return V(FMath::Cos(a),FMath::Sin(a),0.);}
static V Z(double v){return V(0.,0.,v);}
static V Interp(V a,V b,double q){return a+(b-a)*q;}
static V Arco(V a,V b,V c,double q){return Interp(Interp(a,b,q),Interp(b,c,q),q);}
static double Valor(double a,double b,double q){return a+(b-a)*q;}
static V Radio(V p){return V(p.X,p.Y,0.).GetSafeNormal();}
static double Radianes(double a){return a*(Pi/180.);}
static double Fase(double a){return Et::Fraccion(a);}
static double Suave(double t,double a,double b){return Et::Curva(t,a,b);}
static double Pulso(double q,double borde=.085){return Suave(q,.0,borde)*(1.-Suave(q,1.-borde,1.));}
static FString Numero(double n,bool signo=false,int digitos=2)
{
    if(FMath::Abs(n)<(digitos==2?.005:digitos==1?.05:.5))n=0.;
    FString t=digitos==2?FString::Printf(TEXT("%.2f"),n):digitos==1?FString::Printf(TEXT("%.1f"),n):FString::Printf(TEXT("%.0f"),n);
    t.ReplaceInline(TEXT("."),TEXT(","));
    t.ReplaceInline(TEXT("-"),TEXT("−"));
    return signo&&n>0.?FString(TEXT("+"))+t:t;
}

struct FFragmento
{
    int32 Inicio=0,Nv=0,Nt=0;
    Puntero M;
};
struct FRutaCamara
{
    V Pos=V::ZeroVector,Frente=V::ForwardVector,Derecha=V::RightVector,Arriba=V::UpVector;
    double W=1600.,H=900.,Foco=1.,Escala=1.,Iz=15.,Der=904.,Techo=134.,Pie=708.;
    double CentroX() const{return .5*(Iz+Der);}
    double CentroY() const{return .5*(Techo+Pie);}
    void Situar(FAstraAtlas& a,const Et::FToma& toma,double giro,double eleva,double zoom,bool axial)
    {
        W=FMath::Max(800.,a.Ancho); H=FMath::Max(600.,a.Alto);
        Der=.565*W; Pie=H-192.;
        const double campo=FMath::Clamp(double(a.Cam->GetCameraComponent()->FieldOfView),10.,135.);
        Foco=.5*W/FMath::Tan(Radianes(campo*.5));
        const double h=FMath::Min(Pie-Techo-50.,(Der-Iz)*.626);
        Escala=FMath::Max(1.,h*FMath::Clamp(zoom,.48,3.4)/toma.Alto);
        const double elevacion=FMath::Clamp(toma.Eleva+eleva,axial?8.:-82.,89.);
        const FRotator rot(-elevacion,toma.Yaw+giro,0.);
        const double dx=(CentroX()-.5*W)/Foco,dy=(.5*H-CentroY())/Foco;
        // El rayo del panel izquierdo se dirige al centro de interés. No se altera el FOV del mundo.
        const V rayo(1.,dx,dy);
        const FQuat compensacion=FQuat::FindBetweenNormals(rayo.GetSafeNormal(),V::ForwardVector);
        const FQuat q=(rot.Quaternion()*compensacion).GetNormalized();
        Frente=q.GetAxisX(); Derecha=q.GetAxisY(); Arriba=q.GetAxisZ();
        Pos=V(toma.X,toma.Y,toma.Z)-q.RotateVector(rayo)*(Foco/Escala);
        a.Cam->SetActorLocationAndRotation(Pos,q);
    }
    bool Proyectar(V punto,UV& pixel,double margen=7.)const
    {
        const V d=punto-Pos;
        const double w=d|Frente;
        if(w<=.35)return false;
        pixel=UV(W*.5+(d|Derecha)*Foco/w,H*.5-(d|Arriba)*Foco/w);
        return pixel.X>Iz+margen&&pixel.X<Der-margen&&pixel.Y>Techo+margen&&pixel.Y<Pie-margen;
    }
};
struct FGuia
{
    V Punto;
    FString Texto;
    uint32 Color;
    int Lado;
    double Alto;
};
struct FVisor
{
    TWeakObjectPtr<AActor> Propietario;
    TWeakObjectPtr<UMaterialInterface> Opaco,Velado;
    TArray<uint8> Datos;
    FFragmento Fragmentos[36][2];
    Puntero Bicapa,Extremo,Fosforo,BaseF1,Carga,Difuso;
    FRutaCamara Vista;
    FAstraDibujo Dibujo;
    TArray<FGuia> Guias;
    FTransform Matriz[36];
    bool Visible[36]={};
    bool UsaCinta[36]={};
    bool Intentado=false,Valido=false,Grabando=false;
    bool ManualAngulo=false,ManualEnergia=false,ManualLuz=false,LuzElegida=true;
    int Paso=0,Tramo=0,Modo=0,Explotado=0;
    FString Ruta,FaseTexto;
    double Tiempo=0.,U=0.,Rotacion=0.,AnguloManual=0.,Separacion=0.,Brillo=0.;
    Et::FGradiente Grad;
    FVisor(){Guias.Reserve(12);}
    ~FVisor(){Liberar();}
    FVisor(const FVisor&)=delete;
    FVisor& operator=(const FVisor&)=delete;
    bool EsBacteria()const{return Et::Bacteriana(Paso);}
    bool Inverso()const{return Et::Hidrolisis(Paso);}
    bool EsLuz()const{return Et::Luz(Paso);}
    bool EsCabeza()const{return Et::Cabeza(Paso);}
    bool EsAcercamiento()const{return Et::Acercamiento(Paso);}
    bool EsGradiente()const{return Et::Gradiente(Paso);}
    bool EsEnsamble()const{return Et::Ensamble(Paso);}
    bool EsCanal()const{return Paso>=117&&Paso<=121;}
    bool EsTransporte()const{return Paso==134||Paso==135;}
    bool EsAxial()const{return Paso>=122&&Paso<=133;}
    bool ConControlAngular()const{return Paso>=117&&Paso<=133;}
    double Angulo() const{return ManualAngulo?AnguloManual:Et::Grados(Rotacion);}
    bool Encendida()const{return Brillo>.5;}
    bool CabezaReducida()const{return EsCabeza()||EsBacteria();}
    bool MostrarActividad() const{return (Paso==99&&Encendida())||Paso>=126;}
    bool ExplicandoCorte() const{return EsCanal()||EsCabeza()||Paso==122||Paso==124||EsTransporte();}
    void Guia(V p,const FString& t,uint32 c,int lado,double altura){Guias.Add({p,t,c,lado,altura});}
    bool Preparar(FAstraAtlas& a);
    void Liberar();
    Malla* Crear(bool transparente=false,bool sombras=true);
    Malla* PrepararCadena(int id,int tipo);
    void Reponer();
    void Evaluar();
    void Mostrar();
    void ConstruirMembrana();
    void ConstruirBase();
    void ActualizarEfectos();
    void Particulas();
    void Canales();
    void MarcaAngular();
    void Catalisis();
    void Nucleotido(V p,V eje,V vertical,double escala,double separacion,bool unido,bool fluorescente=false);
    void Indicador();
    void Transportador();
    void Fotones();
    void Anotar();
    void Pintar(FAstraPintor& p,double x,double y,double w,double h) const;
    void PintarModelo(FAstraPintor& p) const;
    bool Orden(const FString& orden,double frac);
    void Bola(V p,double r,uint32 color,int n=10)
    {
        if(r>.0001)Dibujo.Bola(p,V(r),color,FRotator::ZeroRotator,n);
    }
    void Halo(V p,double r,uint32 color)
    {
        if(r<=.0001)return;
        Dibujo.Capa=1;Bola(p,r,color,10);Dibujo.Capa=0;
    }
    void Ion(V p,double r,bool senal=false)
    {
        Bola(p,r,senal?0xFFEEB7:Proton,14); Halo(p,r*1.46,senal?0xFFE5B0:0xFF992D);
    }
    V Mover(int id,V punto) const{return Matriz[id].TransformPosition(punto);}
};
static void Destruir(Puntero& p)
{
    if(Malla* c=p.Get())c->DestroyComponent();
    p.Reset();
}
void FVisor::Liberar()
{
    for(auto& pieza:Fragmentos)for(auto& l:pieza)Destruir(l.M);
    Destruir(Bicapa);Destruir(Extremo);Destruir(Fosforo);Destruir(BaseF1);Destruir(Carga);Destruir(Difuso);
    Datos.Empty(); Valido=false;
}
Malla* FVisor::Crear(bool transparente,bool sombras)
{
    AActor* actor=Propietario.Get();
    UMaterialInterface* mat=transparente?Velado.Get():Opaco.Get();
    if(!actor||!mat)return nullptr;
    Malla* m=NewObject<Malla>(actor,NAME_None,RF_Transient);
    if(!m)return nullptr;
    m->SetMobility(EComponentMobility::Movable);
    m->SetCanEverAffectNavigation(false);
    m->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    m->SetCastShadow(sombras&&!transparente);
    m->SetMaterial(0,mat);
    m->SetVisibility(false);
    m->RegisterComponent();
    m->SetWorldTransform(FTransform::Identity);
    return m;
}
static uint16 U16(const uint8* s){return uint16(uint16(s[0])|uint16(s[1])<<8);}
static uint32 U32(const uint8* s){return uint32(U16(s))|(uint32(U16(s+2))<<16);}
bool FVisor::Preparar(FAstraAtlas& a)
{
    if(Intentado)return Valido;
    if(!a.Cam.IsValid()||!a.Malla.IsValid()||!a.Malla->GetOwner())return false;
    Intentado=true;
    Propietario=a.Malla->GetOwner();
    Opaco=a.Malla->GetMaterial(0);
    Velado=a.Malla->GetMaterial(1);
    if(!Opaco.IsValid()||!Velado.IsValid())return false;
    const FString ruta=AstraDatos::Ruta(TEXT("origenes/turbina_3d.bin"));
    if(!FFileHelper::LoadFileToArray(Datos,*ruta)||Datos.Num()!=TamanoBin)return false;
    uint32 suma=2166136261u;
    for(uint8 b:Datos)suma=(suma^uint32(b))*16777619u;
    const uint8* base=Datos.GetData();
    if(suma!=FirmaBin||U32(base)!=0x44335441u||U32(base+4)!=2||U32(base+8)!=36||U32(base+12)!=2)return false;
    int32 indice=16;
    for(int id=0;id<36;++id)for(int j=0;j<2;++j)
    {
        if(indice+12>TamanoBin)return false;
        const uint8* cab=base+indice;
        if(U16(cab)!=id||U16(cab+2)!=j)return false;
        FFragmento& f=Fragmentos[id][j];
        f.Nv=int32(U32(cab+4));f.Nt=int32(U32(cab+8));
        if(f.Nv<3||f.Nv>65000||f.Nt<1||f.Nt>130000)return false;
        indice+=12; f.Inicio=indice;
        indice+=f.Nv*10+f.Nt*6;
        if(indice>TamanoBin)return false;
    }
    if(indice!=TamanoBin)return false;
    Carga=Crear(false,false);Difuso=Crear(true,false);
    Valido=Carga.IsValid()&&Difuso.IsValid();
    return Valido;
}
Malla* FVisor::PrepararCadena(int id,int tipo)
{
    FFragmento& f=Fragmentos[id][tipo];
    if(Malla* lista=f.M.Get())return lista;
    const uint8* b=Datos.GetData()+f.Inicio;
    TArray<V> p,n;
    TArray<int32> t;
    TArray<FColor> c;
    p.Reserve(f.Nv);n.Reserve(f.Nv);t.Reserve(3*f.Nt);c.Reserve(f.Nv);
    const FLinearColor base=AstraColor(Pigmentos[id]);
    for(int i=0;i<f.Nv;++i,b+=10)
    {
        p.Emplace(double(int16(U16(b)))*.001,double(int16(U16(b+2)))*.001,double(int16(U16(b+4)))*.001);
        n.Add(V(double(int8(b[6])),double(int8(b[7])),double(int8(b[8]))).GetSafeNormal());
        const float grado=float(b[9])*(tipo?.00430f:.00392f);
        FLinearColor luz=base*grado;luz.A=1.f;
        c.Add(luz.ToFColor(false));
    }
    for(int i=0;i<f.Nt;++i,b+=6)
    {
        const int a=U16(b),d=U16(b+2),e=U16(b+4);
        if(!p.IsValidIndex(a)||!p.IsValidIndex(d)||!p.IsValidIndex(e))return nullptr;
        if(tipo&&id==18)
        {
            // Ventana gráfica en la subunidad a. Dejamos el costado que mira al anillo y la Arg159.
            const V q=(p[a]+p[d]+p[e])/3.;
            if(q.X>2.12&&FMath::Abs(q.Y)<2.33&&FMath::Abs(q.Z)<2.88)continue;
        }
        if(tipo&&id==35)
        {
            const V q=(p[a]+p[d]+p[e])/3.;
            if(q.Y>.47&&FMath::Abs(q.X)<1.32)continue;
        }
        t.Add(a);t.Add(d);t.Add(e);
    }
    Malla* m=Crear(false,!tipo);
    if(!m)return nullptr;
    m->CreateMeshSection(0,p,t,n,{},c,{},false);f.M=m;
    return m;
}
void FVisor::Reponer()
{
    ManualAngulo=false;ManualEnergia=false;ManualLuz=false;LuzElegida=true;
    AnguloManual=0.;Modo=0;Explotado=0;
    Grad.Caso(Paso);
}
void FVisor::Evaluar()
{
    if(!ManualEnergia)Grad.Caso(Paso);
    Brillo=ManualLuz?(LuzElegida?1.:0.):Paso==98?Suave(U,.30,.57):1.;
    Separacion=EsEnsamble()?(Explotado==1?1.:Explotado==2?0.:
        Paso==114?.63+.37*Suave(U,.00,.5):Paso==115?1.-.32*Suave(U,.17,.85):.68*(1.-Suave(U,.0,.47))):0.;
    Rotacion=ManualAngulo?AnguloManual/360.:Et::Vueltas(Paso,U,Estados);
    if(EsLuz()&&!Encendida())Rotacion=0.;
    const double angulo=Et::Grados(Rotacion);
    Tramo=0;
    while(Tramo<3&&angulo>=Estados[Tramo+1])++Tramo;
    const double a=(angulo-Estados[Tramo])/(Estados[Tramo+1]-Estados[Tramo]);
    auto mover=[&](int i)
    {
        const auto& p=Orientaciones[i][Tramo];
        const auto& q=Orientaciones[i][Tramo+1];
        return FTransform(FQuat::Slerp(p.Q(),q.Q(),a).GetNormalized(),Interp(p.D(),q.D(),a));
    };
    const FTransform anillo=mover(6),eje=mover(7);
    for(int j=0;j<36;++j)
    {
        const bool aro=j>=8&&j<=15;
        const bool transmision=j==6||j==16||j==17;
        const bool soporte=j==7||j>=19;
        FTransform tf=FTransform::Identity;
        if(j<6)tf=mover(j);
        if(aro)tf=anillo;
        if(transmision)tf=eje;
        if(j==33)tf.SetRotation(FQuat(V::UpVector,Et::Tau*Rotacion));
        if(j==34||j==35)tf.SetTranslation(V(-8.2,0.,.33));
        if(Separacion>.0001&&j<27)
        {
            const V des=aro?V(-3.,0.,3.8):j<6||j==7?V(-1.1,0.,-2.7):
                transmision?V(-2.,0.,-.25):j==18||j==23?V(4.,1.,2.7):V(4.3,-.4,.0);
            tf.AddToTranslation(des*Separacion);
        }
        Matriz[j]=tf;
        bool ver=j<27;
        if(EsBacteria())ver=j>=27&&j<34;
        else if(EsCabeza())ver=j<=6;
        else if(EsCanal())ver=j<19;
        else if(j==34)ver=EsLuz();
        else if(j==35)ver=EsTransporte();
        Visible[j]=ver;
        const bool verVia=EsCanal();
        const bool corte=(verVia&&(j==18||aro))||j==35;
        const bool desplegar=(verVia&&j==6)||(EsCabeza()&&j<3)||(Paso==123&&j==1)||
            (Paso==130&&soporte&&j<=26)||(Paso==128&&(j==27||j==28||j==29));
        UsaCinta[j]=Modo==1||corte||(Modo==0&&desplegar);
    }
}
void FVisor::Mostrar()
{
    for(int i=0;i<36;++i)
    {
        for(int tipo=0;tipo<2;++tipo)
        {
            const bool activo=Visible[i]&&(UsaCinta[i]==(tipo!=0));
            Malla* m=activo?PrepararCadena(i,tipo):Fragmentos[i][tipo].M.Get();
            if(!m){if(activo)Valido=false;continue;}
            if(activo&&!m->GetComponentTransform().Equals(Matriz[i],1.e-7))m->SetWorldTransform(Matriz[i]);
            if(m->IsVisible()!=activo)m->SetVisibility(activo);
        }
    }
    // Desde el costado de a, una bicapa opaca taparía el grupo que se está leyendo.
    const bool sinBicapa=EsCanal()||(Paso==122&&U<.27);
    const bool mostrar=!CabezaReducida()&&!EsEnsamble()&&!sinBicapa;
    if(mostrar&&!Bicapa.IsValid())ConstruirMembrana();
    if(Bicapa.IsValid())Bicapa->SetVisibility(mostrar);
    if(Extremo.IsValid())Extremo->SetVisibility(mostrar&&!EsLuz()&&!EsTransporte());
    if(Fosforo.IsValid())Fosforo->SetVisibility(mostrar&&!EsTransporte());
    if(EsBacteria()&&!BaseF1.IsValid())ConstruirBase();
    if(BaseF1.IsValid())BaseF1->SetVisibility(EsBacteria());
}
#include "AstraTurbinaEscena.inl"
#include "AstraTurbinaPanel.inl"
}

struct FAstraTurbina::FEstado final : AstraMotorMolecular::FVisor {};
FAstraTurbina::~FAstraTurbina()=default;

void FAstraTurbina::Actualizar(FAstraAtlas& A,const FString& Fase,const FString& Ruta,int32 Paso,
    double Segundo,double Progreso,double Giro,double Eleva,double Zoom)
{
    if(!AstraEnergiaTurbina::Disponible(Paso)||!A.Cam.IsValid()||
       (Fase!=TEXT("rotor")&&Fase!=TEXT("gradiente")&&Fase!=TEXT("ensamble")&&Fase!=TEXT("atp")))
    {
        Estado.Reset();return;
    }
    if(Estado&&Estado->Valido&&(!Estado->Propietario.IsValid()||!A.Malla.IsValid()||
       Estado->Propietario.Get()!=A.Malla->GetOwner()))Estado.Reset();
    if(!Estado)Estado=MakeShared<FEstado>();
    FEstado& s=*Estado;
    if(!s.Preparar(A))return;
    const bool cambio=s.Paso!=Paso||s.Ruta!=Ruta||s.FaseTexto!=Fase;
    s.Paso=Paso;s.Ruta=Ruta;s.FaseTexto=Fase;s.Grabando=A.Grabador.IsValid();
    s.U=FMath::Clamp(Progreso,0.,1.);s.Tiempo=FMath::Max(0.,Segundo);
    if(cambio||s.Grabando)s.Reponer();
    s.Evaluar();
    s.Vista.Situar(A,AstraEnergiaTurbina::Camara(Paso,s.U),Giro,Eleva,Zoom,s.EsAxial());
    s.Mostrar();
    if(!s.Valido){s.Liberar();return;}
    s.ActualizarEfectos();
}
bool FAstraTurbina::Lista() const
{
    return Estado&&Estado->Valido&&Estado->Carga.IsValid()&&Estado->Difuso.IsValid();
}
void FAstraTurbina::Pintar(FAstraPintor& P,double X,double Y,double An,double Al)
{
    if(Lista())Estado->Pintar(P,X,Y,An,Al);
    else
    {
        P.Caja(X,Y,An,Al,FAstraPintor::Fondo);
        P.Txt(X+24,Y+26,TEXT("Vista molecular no disponible"),18,FAstraPintor::Rojo,true,An-48);
        P.Parrafo(X+24,Y+74,An-48,TEXT("Revisá el archivo de geometría turbina_3d.bin, sus materiales y la versión del visor."),14,FAstraPintor::Gris,3);
    }
}
bool FAstraTurbina::Orden(const FString& O,double Frac)
{
    return Lista()&&!Estado->Grabando&&O.StartsWith(TEXT("ver.tur."))&&Estado->Orden(O,FMath::Clamp(Frac,0.,1.));
}

