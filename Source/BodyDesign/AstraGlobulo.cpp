// Anatomy Astra · Hemoglobina. Este visor pertenece a una presentación y no cambia la simulación general.
// Estructuras wwPDB y métodos en procedencia.json. Los indicadores y el reloj son explicativos.
#include "AstraGlobulo.h"
#include "AstraBohr.h"
#include "AstraPantalla.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "ProceduralMeshComponent.h"

namespace AstraHemoHumano
{

using V=FVector;
using UV=FVector2D;
using Malla=UProceduralMeshComponent;
using Puntero=TWeakObjectPtr<Malla>;
static constexpr double Pi=3.14159265358979323846;
static constexpr uint32 Celeste=0x83D7F3,Verde=0x78E5CC,Coral=0xFF977B,Dorado=0xFFC971,
    Mora=0xCCAEFB,Marfil=0xEFF7FC,Gris=0xA9C2D4,GrisSuave=0x86A8BF,Proton=0xFFD07B,
    Fondo=0x0A1622,Fila=0x102434,Regla=0x284052,Acento=0x153849;

static constexpr uint32 Hierro=0xFFAB38,Oxigeno=0x61E8EB,Nitrogeno=0x82A3FF,Carbono=0xD99B6E,
    ColorAlfa=0xF8896F,ColorBeta=0x619AD4,ColorGamma=0x61D5A6;
static constexpr double EscenaUE=4.;
struct FAtomo { V T,R; char Elemento; };
struct FTramo { int I,J; };
struct FReflejo {int H,K;double F;};
#include "AstraGlobuloGeo.inl"

static V XY(double a){return V(FMath::Cos(a),FMath::Sin(a),0.);}
static V Z(double v){return V(0.,0.,v);}
static V Interp(V a,V b,double q){return a+(b-a)*q;}
static V Arco(V a,V b,V c,double q){return Interp(Interp(a,b,q),Interp(b,c,q),q);}
static double Valor(double a,double b,double q){return a+(b-a)*q;}

static V Xp(double v){return V(v,0.,0.);}
static V Yp(double v){return V(0.,v,0.);}
static const V Cero(0.,0.,0.);
static double Radianes(double a){return a*(Pi/180.);}
static double Fase(double a){return a-std::floor(a);}
static double Suave(double t,double a,double b)
{
    const double k=FMath::Clamp((t-a)/(b-a),0.,1.);
    return k*k*(3.-2.*k);
}
static double Escalon(double a,double b,double q){return a*std::pow(b/a,q);}
static double Semilla(int i){return Fase(FMath::Sin(i*33.7441+7.6271)*7415.117);}
static FString Numero(double n,bool signo=false,int digitos=2)
{
    if(FMath::Abs(n)<(digitos==3?.0005:digitos==2?.005:digitos==1?.05:.5))n=0.;
    FString t=digitos==3?FString::Printf(TEXT("%.3f"),n):digitos==2?FString::Printf(TEXT("%.2f"),n):digitos==1?FString::Printf(TEXT("%.1f"),n):FString::Printf(TEXT("%.0f"),n);
    t.ReplaceInline(TEXT("."),TEXT(","));
    t.ReplaceInline(TEXT("-"),TEXT("−"));
    return signo&&n>0.?FString(TEXT("+"))+t:t;
}

struct FFragmento
{
    int32 Inicio=0,Nv=0,Nt=0,Tipo=0;
    bool Visible=false;
    Puntero M;
};

struct FToma
{
    V Centro=Cero;
    double Alto=10.,Yaw=-90.,Eleva=9.;
    FToma Hacia(const FToma& f,double q)const
    {
        return {Interp(Centro,f.Centro,q),Escalon(Alto,f.Alto,q),Valor(Yaw,f.Yaw,q),Valor(Eleva,f.Eleva,q)};
    }
};
struct FRutaCamara
{
    V Pos=V::ZeroVector,Frente=V::ForwardVector,Derecha=V::RightVector,Arriba=V::UpVector;
    double W=1600.,H=900.,Foco=1.,Escala=1.,Iz=15.,Der=904.,Techo=134.,Pie=708.;
    double CentroX() const{return .5*(Iz+Der);}
    double CentroY() const{return .5*(Techo+Pie);}
    void Situar(FAstraAtlas& a,const FToma& toma,double giro,double eleva,double zoom)
    {
        W=FMath::Max(800.,a.Ancho); H=FMath::Max(600.,a.Alto);
        Der=.565*W; Pie=H-192.;
        const double campo=FMath::Clamp(double(a.Cam->GetCameraComponent()->FieldOfView),10.,135.);
        Foco=.5*W/FMath::Tan(Radianes(campo*.5));
        const double h=FMath::Min(Pie-Techo-50.,(Der-Iz)*.626);
        Escala=FMath::Max(1.,h*FMath::Clamp(zoom,.48,3.4)/toma.Alto);
        Escala=FMath::Min(Escala,Foco*EscenaUE/.50); // La cámara conserva margen sobre el plano de recorte.
        const double elevacion=FMath::Clamp(toma.Eleva+eleva,-82.,89.);
        const FRotator rot(-elevacion,toma.Yaw+giro,0.);
        const double dx=(CentroX()-.5*W)/Foco,dy=(.5*H-CentroY())/Foco;
        // El rayo del panel izquierdo se dirige al centro de interés. No se altera el FOV del mundo.
        const V rayo(1.,dx,dy);
        const FQuat compensacion=FQuat::FindBetweenNormals(rayo.GetSafeNormal(),V::ForwardVector);
        const FQuat q=(rot.Quaternion()*compensacion).GetNormalized();
        Frente=q.GetAxisX(); Derecha=q.GetAxisY(); Arriba=q.GetAxisZ();
        Pos=toma.Centro-q.RotateVector(rayo)*(Foco/Escala);
        a.Cam->SetActorLocationAndRotation(Pos*EscenaUE,q);
    }
    bool Proyectar(V punto,UV& pixel,double margen=7.)const
    {
        const V d=punto-Pos;
        const double w=d|Frente;
        if(w<=.35/EscenaUE)return false;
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

struct FCapitulo
{
    const TCHAR* Titulo;
    const TCHAR* Lectura;
    const TCHAR* A;
    const TCHAR* B;
    const TCHAR* C;
    double U0,U1,U2;
};
static FCapitulo Capitulo(int paso);
struct FVisor
{
    TWeakObjectPtr<AActor> Propietario;
    TWeakObjectPtr<UMaterialInterface> Opaco,Velado;
    TArray<uint8> Datos;
    FFragmento Fragmentos[TotalPartes];
    Puntero Carga,Difuso;
    FRutaCamara Vista;
    FToma Camara;
    FAstraDibujo Dibujo;
    TArray<FGuia> Guias;
    int Paso=0;
    bool Valido=false,Intentado=false,Grabando=false,Manual=false,RespiraManual=false;
    double Tiempo=0.,U=0.,Elegido=0.,Presion=0.,Ph=7.24,ModeloR=0.,Unidad=1.;
    FString Ruta,FaseTexto,Objeto,Metodo,Nota,Escala;
    FVisor(){Guias.Reserve(10);}
    ~FVisor(){Liberar();}
    FVisor(const FVisor&)=delete;
    FVisor& operator=(const FVisor&)=delete;
    void Guia(V p,const FString& t,uint32 c,int lado,double altura){Guias.Add({p,t,c,lado,altura});}
    void Rotular(const TCHAR* que,const TCHAR* origen,const TCHAR* valor,const TCHAR* unidad=TEXT("nm"),double conversion=1.)
    {
        Objeto=que;Metodo=origen;Nota=valor;Escala=unidad;Unidad=conversion;
    }
    double Satin() const{return AstraBohr::Saturacion(Presion,Ph);}
    double Media() const{return AstraBohr::P50(Ph);}
    bool Curva()const{return Paso>=44&&Paso<=46;}
    bool Preparar(FAstraAtlas& a);
    void Liberar();
    Malla* Crear(bool transparente=false,bool sombras=true);
    Malla* PrepararParte(int id);
    void Pieza(int id,V d=Cero,double escala=1.,FRotator giro=FRotator::ZeroRotator);
    void MezclarCinta(int id,double fraccion);
    void Reponer(){Manual=false;RespiraManual=false;}
    void Evaluar();
    void Escenificar();
    void Pintar(FAstraPintor& p,double x,double y,double w,double h)const;
    void PintarModelo(FAstraPintor& p)const;
    bool Orden(const FString& orden,double frac);
    void Bola(V p,double r,uint32 color,int n=10)
    {
        if(r>.0001)Dibujo.Bola(p,V(r),color,FRotator::ZeroRotator,n);
    }
    void Halo(V p,double r,uint32 color)
    {
        if(r<=.0001)return;
        Dibujo.Capa=1;Bola(p,r,color,12);Dibujo.Capa=0;
    }
    void Trazo(V a,V b,double r,uint32 color,int n=8)
    {
        if((b-a).Length()>.0001)Dibujo.Tubo({a,b},r,color,n);
    }
    void Anillo(V p,V a,V b,double r,uint32 color,double espesor,int n=40);
    void Corte(V p,V radio,uint32 fuera,uint32 dentro,double apertura,int pasos=40);
    void Globulo(V p,double r,double palidez,FRotator giro,bool granulado=false,double madurez=1.);
    void EnSangre(V p,double avance,double vuelco);
    void Mitocondria(V p,double r,FRotator giro=FRotator::ZeroRotator);
    void Isla(double u,bool mostrarOtras);
    void Origen();
    void Transcripcion();
    void Traduccion();
    void Plegamiento();
    void Enzima();
    void Proteccion();
    void Montaje();
    void Madurar();
    void Mapa();
    void Planos();
    void Acoplamiento();
    void CienSitios();
    void Bohr();
    void Filamentos();
    void Movilidad();
    void Fetal();
    void Cohorte();
    bool Fabrica()const{return Paso>=109&&Paso<=113;}
    void DosADN();
    void Polimerasa();
    void Citoplasma();
    void Importacion();
    void ADNmitocondrial();
    void RodarMotor(double separacion,double desplegar,V d=Cero,double escala=1.);
    void Acordeon(V centro,double ancho);
    void Citologia(bool toda=true);
    void Bicapa(V centro,double ancho,double fondo,double hueco,bool canalDoble=false,double escala=1.);
    void PoroHumano(double h);
    void DepositoADN(bool corte);
    void RibosomaMito(double t);
    template<int N>void Acido(const V(&traza)[N],const V(&bases)[N],uint32 color,double radio,int corte=-1);
    void DobleHelice(V a,V b,double radio,double vueltas,double fase);
    void Precursor(const TArray<V>& v,double radio,bool enviar);
    void Tetramero(double r,double separar,bool superficie);
    void Hemo(int sitio,double r,V d=Cero,double radio=1.,bool ligando=true,bool contactos=false);
    void Aparato(V p,double avance,uint32 color);
    void Pareja(V p,double r,V eje);
    template<int N,int K>
    void Atomos(const FAtomo(&a)[N],const FTramo(&b)[K],double q,V d=Cero,double radio=1.,
        uint32 carbono=Carbono,V deltaFe=Cero,bool conFe=true);
};
static void Destruir(Puntero& p)
{
    if(Malla* c=p.Get())c->DestroyComponent();
    p.Reset();
}
void FVisor::Liberar()
{
    for(auto& f:Fragmentos)Destruir(f.M);
    Destruir(Carga);Destruir(Difuso);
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
    m->SetWorldTransform(FTransform(FRotator::ZeroRotator.Quaternion(),Cero,V(EscenaUE)));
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
    const FString ruta=AstraDatos::Ruta(TEXT("origenes/globulo_3d.bin"));
    if(!FFileHelper::LoadFileToArray(Datos,*ruta)||Datos.Num()!=TamanoBin)return false;
    uint32 suma=2166136261u;
    for(uint8 b:Datos)suma=(suma^uint32(b))*16777619u;
    const uint8* base=Datos.GetData();
    if(suma!=FirmaBin||U32(base)!=0x44334741u||U32(base+4)!=1||U32(base+8)!=TotalPartes||U32(base+12)!=1)return false;
    int32 indice=16;
    for(int id=0;id<TotalPartes;++id)
    {
        if(indice+12>TamanoBin)return false;
        const uint8* cab=base+indice;
        if(U16(cab)!=id||U16(cab+2)>2)return false;
        FFragmento& f=Fragmentos[id];f.Tipo=U16(cab+2);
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
Malla* FVisor::PrepararParte(int id)
{
    FFragmento& f=Fragmentos[id];
    const int tipo=f.Tipo;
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
        t.Add(a);t.Add(d);t.Add(e);
    }
    Malla* m=Crear(tipo==2,tipo==0);
    if(!m)return nullptr;
    m->CreateMeshSection(0,p,t,n,{},c,{},false);f.M=m;
    return m;
}

void FVisor::Pieza(int id,V d,double escala,FRotator giro)
{
    if(!Valido||id<0||id>=TotalPartes||escala<=.00001)return;
    Malla* m=PrepararParte(id);
    if(!m){Valido=false;return;}
    const FTransform tr(giro.Quaternion(),d*EscenaUE,V(escala*EscenaUE));
    if(!m->GetComponentTransform().Equals(tr,.000001))m->SetWorldTransform(tr);
    Fragmentos[id].Visible=true;
}
static V LeerPosicion(const uint8* b)
{
    return V(double(int16(U16(b)))*.001,double(int16(U16(b+2)))*.001,double(int16(U16(b+4)))*.001);
}
static V LeerNormal(const uint8* b){return V(double(int8(b[6])),double(int8(b[7])),double(int8(b[8])));}
void FVisor::MezclarCinta(int id,double fraccion)
{
    // Sólo se emparejan carbonos alfa presentes en los dos cristales. Las posiciones
    // intermedias sirven para seguir los contactos. No son fotogramas de un ensayo.
    if(fraccion<=.0001){Pieza(id);return;}
    if(fraccion>=.9999){Pieza(id+1);return;}
    const FFragmento& a=Fragmentos[id];
    const FFragmento& b=Fragmentos[id+1];
    auto& piel=Dibujo.Piel[0];
    const int ini=piel.V.Num();
    const uint8* ua=Datos.GetData()+a.Inicio;
    const uint8* ub=Datos.GetData()+b.Inicio;
    if(a.Nv!=b.Nv){Valido=false;return;}
    const FLinearColor tono=AstraColor(Pigmentos[id]);
    for(int i=0;i<a.Nv;++i,ua+=10,ub+=10)
    {
        V normal=Interp(LeerNormal(ua),LeerNormal(ub),fraccion);
        if(!normal.Normalize())normal=LeerNormal(ua).GetSafeNormal();
        FLinearColor c=tono*float(.00430*Valor(ua[9],ub[9],fraccion));c.A=1.f;
        piel.Vertice(Interp(LeerPosicion(ua),LeerPosicion(ub),fraccion),normal,c.ToFColor(false));
    }
    for(int i=0;i<a.Nt;++i,ua+=6)
    {
        piel.I.Add(ini+U16(ua));piel.I.Add(ini+U16(ua+2));piel.I.Add(ini+U16(ua+4));
    }
}
void FVisor::Evaluar()
{
    if(Manual)U=Elegido;
    if(!RespiraManual)
    {
        Ph=7.24;
        Presion=40.;
        if(Paso==44)Presion=120.*Suave(U,.02,.97);
        else if(Paso==45)
        {
            Ph=Valor(7.24,7.04,Suave(U,.59,.90));
            Presion=Valor(120.,Media(),Suave(U,.03,.44));
        }
        else if(Paso==46)Ph=Valor(7.24,7.04,Suave(U,.08,.74));
        Ph=FMath::Clamp(Ph,AstraBohr::PHMin,AstraBohr::PHMax);
        Presion=FMath::Clamp(Presion,AstraBohr::PO2Min,AstraBohr::PO2Max);
    }
    ModeloR=Paso==42?Suave(U,.27,.66):Paso==43?Suave(U,.14,.33)*(1.-Suave(U,.43,.57))+Suave(U,.67,.86):0.;
}
bool FVisor::Orden(const FString& orden,double frac)
{
    if(Grabando||!orden.StartsWith(TEXT("ver.hb3."))||!std::isfinite(frac))return false;
    const FString op=orden.Mid(8);
    if(op==TEXT("guia")){Reponer();return true;}
    if(Curva())
    {
        if(op==TEXT("ph"))Ph=FMath::Clamp(Valor(AstraBohr::PHMin,AstraBohr::PHMax,frac),AstraBohr::PHMin,AstraBohr::PHMax);
        else if(op==TEXT("po2"))Presion=Valor(AstraBohr::PO2Min,AstraBohr::PO2Max,frac);
        else if(op==TEXT("p50"))Presion=Media();
        else if(op==TEXT("basal")){Ph=7.24;Presion=40.;}
        else if(op==TEXT("acido")){Ph=7.04;Presion=40.;}
        else return false;
        RespiraManual=true;return true;
    }
    const FCapitulo c=Capitulo(Paso);
    if(op==TEXT("fase"))Elegido=frac;
    else if(op==TEXT("a"))Elegido=c.U0;
    else if(op==TEXT("b"))Elegido=c.U1;
    else if(op==TEXT("c"))Elegido=c.U2;
    else return false;
    Manual=true;return true;
}

#include "AstraGlobuloFormas.inl"
#include "AstraGlobuloOrigen.inl"
#include "AstraGlobuloCambio.inl"
#include "AstraGlobuloPruebas.inl"
#include "AstraGlobuloCelula.inl"

void FVisor::Escenificar()
{
    for(auto& f:Fragmentos)f.Visible=false;
    Dibujo.Inicia();Guias.Reset();
    Camara=FToma();
    switch(Paso)
    {
        case 31:Origen();break;
        case 32:Transcripcion();break;
        case 33:Traduccion();break;
        case 34:Plegamiento();break;
        case 35:Enzima();break;
        case 36:case 37:Proteccion();break;
        case 38:Montaje();break;
        case 39:Madurar();break;
        case 40:case 41:Mapa();break;
        case 42:Planos();break;
        case 43:Acoplamiento();break;
        case 44:case 45:CienSitios();break;
        case 46:Bohr();break;
        case 47:Filamentos();break;
        case 48:Movilidad();break;
        case 49:Fetal();break;
        case 50:Cohorte();break;
        case 109:DosADN();break;
        case 110:Polimerasa();break;
        case 111:Citoplasma();break;
        case 112:Importacion();break;
        case 113:ADNmitocondrial();break;
        default:Valido=false;return;
    }
    for(auto& f:Fragmentos)if(Malla* m=f.M.Get())m->SetVisibility(f.Visible);
    if(!Carga.IsValid()||!Difuso.IsValid()){Valido=false;return;}
    Dibujo.Piel[0].Subir(Carga.Get(),0);
    Dibujo.Piel[1].Subir(Difuso.Get(),0);
    Carga->SetVisibility(Dibujo.Piel[0].V.Num()>0);
    Difuso->SetVisibility(Dibujo.Piel[1].V.Num()>0);
}
#include "AstraGlobuloPanel.inl"
}

struct FAstraGlobulo::FEstado final : AstraHemoHumano::FVisor {};
FAstraGlobulo::~FAstraGlobulo()=default;
void FAstraGlobulo::Actualizar(FAstraAtlas& A,const FString& Fase,const FString& Ruta,int32 Paso,
    double Segundo,double Progreso,double Giro,double Eleva,double Zoom)
{
    const bool modulo=(Paso>=31&&Paso<=50)||(Paso>=109&&Paso<=113&&Fase==TEXT("traduccion"));
    if(!modulo||!A.Cam.IsValid()||!std::isfinite(Progreso)||!std::isfinite(Giro)||
       !std::isfinite(Eleva)||!std::isfinite(Zoom)){Estado.Reset();return;}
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
    s.Escenificar();
    if(!s.Valido){s.Liberar();return;}
    s.Vista.Situar(A,s.Camara,Giro,Eleva,Zoom);
}
bool FAstraGlobulo::Lista()const
{
    return Estado&&Estado->Valido&&Estado->Carga.IsValid()&&Estado->Difuso.IsValid();
}
void FAstraGlobulo::Pintar(FAstraPintor& P,double X,double Y,double An,double Al)
{
    if(Lista())Estado->Pintar(P,X,Y,An,Al);
    else
    {
        P.Caja(X,Y,An,Al,FAstraPintor::Fondo);
        P.Txt(X+24,Y+26,TEXT("Vista molecular no disponible"),18,FAstraPintor::Rojo,true,An-48);
        P.Parrafo(X+24,Y+74,An-48,TEXT("Revisá el archivo globulo_3d.bin, los materiales y la versión del visor."),14,FAstraPintor::Gris,3);
    }
}
bool FAstraGlobulo::Orden(const FString& O,double Frac)
{
    return Lista()&&!Estado->Grabando&&std::isfinite(Frac)&&Estado->Orden(O,FMath::Clamp(Frac,0.,1.));
}
