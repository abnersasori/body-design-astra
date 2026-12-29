// Anatomy Astra · De la glucólisis a la cadena respiratoria. Modelo local integrado en el visor.
// El reloj del relato elige el paso. Las coordenadas provienen de wwPDB, las animaciones son
// explicativas. Las posiciones interpoladas de las moléculas no se usan para calcular energía.
#include "AstraMatriz.h"
#include "AstraPantalla.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Camera/CameraComponent.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInterface.h"
#include "Serialization/Archive.h"
#include "ProceduralMeshComponent.h"

namespace AstraMatrizCelular
{
using V=FVector;
using UV=FVector2D;
using Malla=UProceduralMeshComponent;
using Puntero=TWeakObjectPtr<Malla>;
static constexpr double Pi=3.14159265358979323846,Tau=6.28318530717958647693;
static constexpr uint32 Fondo=0x0A1622,Oscuro=0x081422,Fila=0x102435,Panel=0x132C3F,Regla=0x294352,
    Gris=0xB2CADB,Tenue=0x8EACBF,Blanco=0xEEF7FF,Menta=0x7AE6C8,Azul=0x7DCBF6,Lila=0xD1B6FB,
    Coral=0xFFA389,Oro=0xFFCD7C,Oxi=0xEF5949,Nitro=0x507DFA,Azufre=0xFFCD40,Fosforo=0xE98835,
    Carbono=0x76CAEF,Acetilo=0xFFB64B,Traza=0xB8F778,Enlace=0x91A7B8,Hidrogeno=0xF0FAFF,
    Proton=0xFFCD61,Electron=0x5DFBE6,Metal=0xEF8165,Hierro=0xDC653A,Agua=0x6CC7FF;
static double Lim(double x){return FMath::Clamp(x,0.,1.);}
static double Mix(double a,double b,double t){return a+(b-a)*t;}
static V Mix(V a,V b,double t){return a+(b-a)*t;}
static V Arco(V a,V b,V c,double t){return Mix(Mix(a,b,t),Mix(b,c,t),t);}
static double Liso(double u,double a=0.,double b=1.)
{
    const double t=Lim((u-a)/(b-a));return t*t*(3.-2.*t);
}
static double Entre(double u,double a,double b,double c,double d){return Liso(u,a,b)*(1.-Liso(u,c,d));}
static double Frac(double a){return a-double(FMath::FloorToInt(a));}
static double Seno(double a){return FMath::Sin(a);}
static double Coseno(double a){return FMath::Cos(a);}
static double Rad(double a){return a*Pi/180.;}
static V X(double x){return V(x,0.,0.);}
static V Y(double y){return V(0.,y,0.);}
static V Z(double z){return V(0.,0.,z);}
static V Girar(V v,double a){return V(v.X*Coseno(a)-v.Z*Seno(a),v.Y,v.Z*Coseno(a)+v.X*Seno(a));}
static uint32 Matiz(uint32 a,uint32 b,double t)
{
    auto c=[&](int s){return uint32(FMath::RoundToInt(Mix(double((a>>s)&255),double((b>>s)&255),Lim(t))))<<s;};
    return c(16)|c(8)|c(0);
}
static FString Numero(double v,int decimales=0)
{
    FString t=decimales==2?FString::Printf(TEXT("%.2f"),v):decimales==1?FString::Printf(TEXT("%.1f"),v):FString::Printf(TEXT("%.0f"),v);
    t.ReplaceInline(TEXT("."),TEXT(","));return t;
}
struct FReferencia
{
    const TCHAR *Codigo,*Nombre,*Especie,*Metodo,*Motivo,*Lectura;
    int Parte,NCadenas,Sitio,NSeg,NReal;
    V Mini,Maxi,Centro,Foco;
    double Radio;
};
struct FPuntoSitio
{
    const TCHAR *Nombre,*Cadena;
    int Atomo,NAtom,Enlace0,NEnl;
    V Centro;
};
struct FColocacion
{
    double X,Y,Z,W;V P;
    FQuat Rot()const{return FQuat(X,Y,Z,W).GetNormalized();}
};
#include "AstraMatrizGeo.inl"
struct FRelatoAstra
{
    int Paso,Modelo;
    const TCHAR *Titulo,*Mirar,*Entrada,*Salida,*Proceso,*Idea,*Fuente;
};
#include "AstraMatrizTexto.inl"
struct FAtomoAux{V P;int Z,Terminal;};
struct FMoleculaAux{const FAtomoAux* P;const uint8 (*E)[2];int N,K;};
#include "AstraMatrizLigandos.inl"

static const FPuntoSitio& Sitio(int modelo,int k){return Sitios[Registros[modelo].Sitio+k];}
static V PuntoReal(int modelo,int k){return Sitio(modelo,k).Centro;}
static bool Disponible(int p){return p>=9&&p<=91;}
static bool EsCadena(int p){return p>=74&&p<=89;}
static bool EsKrebs(int p){return p>=43&&p<=69;}
static int Estacion(int p)
{
    if(p<43||p>=64)return -1;
    return p<=45?0:p<=50?1:p<=52?2:p<=54?3:p<=58?4:p<=60?5:p==61?6:p==62?7:0;
}
struct FFragmento{int Inicio=0,Nv=0,Nt=0;};
struct FAtomoReal{V Pos;int Elemento,Marca,Grupo;};
struct FEnlaceReal{int I,J,Orden;};
struct FSoporte
{
    Puntero Comp,Detalle;
    int Id=-1,Plano=-2,Modo=-1,DetalleId=-1;
    FTransform Tf=FTransform::Identity;
    bool Usa=false;
};
struct FToma
{
    V Objetivo=V::ZeroVector;
    double Alto=10.,Yaw=-90.,Eleva=7.;
};
struct FRutaCamara
{
    V Pos=V::ZeroVector,Frente=V::ForwardVector,Derecha=V::RightVector,Arriba=V::UpVector;
    double W=1600.,H=900.,Foco=1.,Escala=1.,Iz=12.,Der=904.,Techo=134.,Pie=708.;
    double CentroX()const{return .5*(Iz+Der);}
    double CentroY()const{return .5*(Techo+Pie);}
    void Situar(FAstraAtlas& a,const FToma& toma,double giro,double eleva,double zoom)
    {
        W=FMath::Max(800.,a.Ancho);H=FMath::Max(600.,a.Alto);
        Der=.565*W;Pie=H-192.;
        const double campo=FMath::Clamp(double(a.Cam->GetCameraComponent()->FieldOfView),10.,135.);
        Foco=.5*W/FMath::Tan(Rad(campo*.5));
        const double alto=FMath::Min(Pie-Techo-76.,(Der-Iz)*.57);
        Escala=FMath::Max(1.,alto*FMath::Clamp(zoom,.48,3.4)/toma.Alto);
        const FRotator rot(-FMath::Clamp(toma.Eleva+eleva,-83.,86.),toma.Yaw+giro,0.);
        const double dx=(CentroX()-.5*W)/Foco,dy=(.5*H-CentroY())/Foco;
        const V rayo(1.,dx,dy);
        const FQuat ajuste=FQuat::FindBetweenNormals(rayo.GetSafeNormal(),V::ForwardVector);
        const FQuat q=(rot.Quaternion()*ajuste).GetNormalized();
        Frente=q.GetAxisX();Derecha=q.GetAxisY();Arriba=q.GetAxisZ();
        Pos=toma.Objetivo-q.RotateVector(rayo)*(Foco/Escala);
        a.Cam->SetActorLocationAndRotation(Pos,q);
    }
    bool Proyectar(V punto,UV& xy,double margen=6.)const
    {
        const V delta=punto-Pos;const double z=delta|Frente;
        if(z<=.32)return false;
        xy=UV(W*.5+(delta|Derecha)*Foco/z,H*.5-(delta|Arriba)*Foco/z);
        return xy.X>Iz+margen&&xy.X<Der-margen&&xy.Y>Techo+margen&&xy.Y<Pie-margen;
    }
};
struct FGuia{V Pt;FString Texto;uint32 Color;int Lado;double YDeseada;};
struct FEtiqueta{V Pt;FString Texto;uint32 Color;int Estilo;double Desp;};
struct FVisor
{
    TWeakObjectPtr<AActor> Propietario;
    TWeakObjectPtr<UMaterialInterface> Opaco,Velado;
    Puntero Carga,Difuso,Bicapa;
    TUniquePtr<FArchive> Archivo;
    FFragmento Bloques[NPartes][2];
    TArray<FAtomoReal> Atomos;
    TArray<FEnlaceReal> Enlaces;
    FSoporte Esculturas[4];
    int TipoBicapa=-1;
    bool UsarBicapa=false;
    FAstraDibujo D;
    TArray<FGuia> Guias;
    TArray<FEtiqueta> Etiquetas;
    FRutaCamara Vista;
    FToma Toma;
    FString Ruta,FaseTexto;
    bool Intentado=false,Valido=false,Grabando=false;
    int Paso=0,Registro=-1,Modo=0,Forma=0,Marca=0,Perfil=0;
    bool ManualTiempo=false,ManualCorte=false,MostrarGuias=true;
    double U=0.,Reloj=0.,ManualU=0.,Corte=0.,CorteFijo=0.;
    int IdDetalle=-1;
    V CentroQuimico=V::ZeroVector;
    double EscalaQuimica=1.;
    bool Doble=false;
    FVisor(){Guias.Reserve(12);Etiquetas.Reserve(32);}
    ~FVisor(){Liberar();}
    FVisor(const FVisor&)=delete;
    FVisor& operator=(const FVisor&)=delete;
    const FRelatoAstra& Ficha()const{return Textos[Paso-9];}
    bool HayModelo()const{return Registro>=0&&Registro<NModelos;}
    bool EsInserto()const;
    bool SoloEstudio()const;
    bool EsVentana()const{return Paso==48||Paso==57;}
    bool EsMPC()const{return Paso==26||Paso==27;}
    bool EsComparacion()const{return Paso==27||Paso==49||Paso==57;}
    bool EsMembrana()const{return EsMPC()||EsCadena(Paso)||Paso==59;}
    bool EsCinta()const{return Forma==1||(Forma==0&&(Perfil==2||Perfil==3));}
    void Guia(V p,const FString& t,uint32 c,int lado,double altura){Guias.Add({p,t,c,lado,altura});}
    void Etiqueta(V p,const FString& t,uint32 c,int estilo=0,double desp=0.){Etiquetas.Add({p,t,c,estilo,desp});}
    void Bola(V p,double r,uint32 c,int n=12){if(r>.0001)D.Bola(p,V(r),c,FRotator::ZeroRotator,n);}
    void Nube(V p,double r,uint32 c,int n=10){if(r<=.0001)return;D.Capa=1;Bola(p,r,c,n);D.Capa=0;}
    void Tubo(V a,V b,double r,uint32 c,int n=9)
    {
        if(r>.0001&&(b-a).Length()>.0008)D.Tubo({a,b},r,c,n);
    }
    void Puente(V a,V b,double r,uint32 ca,uint32 cb,int n=10);
    void Aro(V p,double radio,double ancho,uint32 c,double inicio=0.,double tramo=Tau,double giro=0.);
    void Flecha(V a,V b,double rad,uint32 c);
    void Camino(V a,V b,V c,double ancho,uint32 color,int segmentos=24);
    void MarcaCurso(V a,V b,V c,double q,double r,uint32 color,bool guiar=true);
    void CargaElectrica(V p,double r,uint32 c,bool ion=false);
    void Agua3D(V p,double r,double angulo=0.,bool especial=false);
    void Fosfato(V p,double r,double angulo=0.,bool letras=true);
    void Cofactor(int id,V p,double k,double angulo,uint32 color,V desviacion=V::ZeroVector,double completo=1.);
    void Nucleotido(V p,V destino,double u,double k,double angulo,bool cede=false,bool gtp=false);
    void AzufreCoA(V p,V direccion,double r,double q,bool texto=true);
    void ParNAD(V p,V destino,double q,bool reducir,double k=1.,bool flavina=false);
    void DesprendeCO2(V p,V destino,double q,double k,int indice,bool id=false);
    void Carbon(V p,double r,uint32 c,const FString& nombre,int indice=0);
    void DobleEnlace(V a,V b,double rad,uint32 ca,uint32 cb,double u=1.);
    void Acido(V p,V eje,double tam,bool amida=false,double fract=1.);
    void Alcohol(V p,V vector,double tam,double u=1.,bool h=true);
    void Estela(V p,V direccion,uint32 c,double tam);
    void Activar(FAstraAtlas& a,double giro,double eleva,double zoom);
    bool Preparar(FAstraAtlas& a);
    bool Leer(int32 posicion,void* destino,int32 tamano);
    Malla* Crear(bool transparente=false,bool sombras=true);
    void Liberar();
    void Reiniciar();
    void Seleccionar();
    void Encuadrar();
    void MostrarRegistro();
    void Laboratorio();
    void CargarCadena(FSoporte& s,int id,int plano,int estilo);
    void Detallar(FSoporte& s,int id,int estilo);
    void Montar(int slot,int id,V lugar,double escala,FQuat rot,int estilo,int plano,int detalle);
    void Membrana(int tipo);
    void DibujarLamina(int tipo);
    void Soluble();
    void Glucolisis();
    void PuentePiruvato();
    void Grasas();
    void Krebs();
    void Rastro();
    void Espectro();
    void EstudioLactato();
    void Relevo();
    void Transportador();
    void Complejos();
    void ComplejoI();
    void ComplejoII();
    void ComplejoIII();
    void ComplejoIV();
    void RedETF();
    void DepositoQ();
    void Manometro();
    void FlechasCiclo();
    void OxigenoMarcado();
    void LecturaActiva();
    void Pintar(FAstraPintor& p,double x,double y,double w,double h)const;
    void PintarModelo(FAstraPintor& p)const;
    bool Orden(const FString& o,double frac);
};
#include "AstraMatrizBase.inl"
#include "AstraMatrizAtomo.inl"
#include "AstraMatrizAntes.inl"
#include "AstraMatrizCiclo.inl"
#include "AstraMatrizMembrana.inl"
#include "AstraMatrizMedidas.inl"
#include "AstraMatrizPanel.inl"
#include "AstraMatrizLectura.inl"
}

struct FAstraMatriz::FEstado final : AstraMatrizCelular::FVisor {};
FAstraMatriz::~FAstraMatriz()=default;
void FAstraMatriz::Actualizar(FAstraAtlas& A,const FString& Fase,const FString& Ruta,int32 Paso,
    double Segundo,double Progreso,double Giro,double Eleva,double Zoom)
{
    if(!AstraMatrizCelular::Disponible(Paso)||!A.Cam.IsValid()){Estado.Reset();return;}
    if(Estado&&Estado->Valido&&(!Estado->Propietario.IsValid()||!A.Malla.IsValid()||
       Estado->Propietario.Get()!=A.Malla->GetOwner()))Estado.Reset();
    if(!Estado)Estado=MakeShared<FEstado>();
    FEstado& s=*Estado;
    if(!s.Preparar(A))return;
    const bool cambia=s.Paso!=Paso||s.Ruta!=Ruta||s.FaseTexto!=Fase;
    s.Paso=Paso;s.Ruta=Ruta;s.FaseTexto=Fase;s.Grabando=A.Grabador.IsValid();
    if(cambia||s.Grabando)s.Reiniciar();
    if(s.ManualTiempo&&FMath::Abs(s.Reloj-Segundo)>.001)s.ManualTiempo=false;
    s.U=s.ManualTiempo?s.ManualU:AstraMatrizCelular::Lim(Progreso);
    s.Reloj=FMath::Max(0.,Segundo);
    s.Activar(A,Giro,Eleva,Zoom);
}
bool FAstraMatriz::Lista()const
{
    return Estado&&Estado->Valido&&Estado->Carga.IsValid()&&Estado->Difuso.IsValid();
}
void FAstraMatriz::Pintar(FAstraPintor& P,double X,double Y,double An,double Al)
{
    if(Lista())Estado->Pintar(P,X,Y,An,Al);
    else
    {
        P.Caja(X,Y,An,Al,FAstraPintor::Fondo);
        P.Txt(X+24,Y+26,TEXT("Falta la geometría del metabolismo"),18,FAstraPintor::Rojo,true,An-48);
        P.Parrafo(X+24,Y+74,An-48,TEXT("Revisá el archivo matriz_3d.bin, sus materiales y la versión del visor."),14,FAstraPintor::Gris,3);
    }
}
bool FAstraMatriz::Orden(const FString& O,double Frac)
{
    return Lista()&&!Estado->Grabando&&O.StartsWith(TEXT("ver.mat."))&&Estado->Orden(O,FMath::Clamp(Frac,0.,1.));
}

