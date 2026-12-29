#include "AstraViaETE.h"
#include "AstraDibujo.h"
#include "AstraInjerto.h"

namespace AstraViaETE
{
namespace Sagital
{
using V=FVector;
using M=FAstraPiel;
constexpr double DosPi=6.2831853071795864769;
constexpr uint32 Cian=0x92E7DB, Foco=0xFFD194, Marfil=0xEEDAB6, Azul=0xAADBE6;
static double S(double a,double b,double t) { return FMath::SmoothStep(a,b,t); }
static double L(double a,double b,double t) { return a+(b-a)*t; }
static V Mez(V a,V b,double t) { return a+(b-a)*t; }
static FColor T(uint32 c,uint8 alpha=255)
{
    FColor k=AstraColor(c).ToFColor(false);k.A=alpha;return k;
}
static FColor Luz(FColor c,double v)
{
    auto canal=[&](uint8 a){return uint8(FMath::Clamp(a*v+.5,0.,255.));};
    return FColor(canal(c.R),canal(c.G),canal(c.B),c.A);
}
static double Pot(double t,double p)
{
    return FMath::Sign(t)*FMath::Pow(FMath::Abs(t),p);
}

// Perfiles del mismo atlas en centímetros. La comparación con los originales
// está en verificar_ete.py. Se utilizan sin leer otro conjunto de mallas en UE.
// 2247 en X=-.06 y Z 36..79. 2056 y 2054 dan Z, X, Y, Rx, Ry con Z creciente.
// 2128 da Y, X, Z, Rx, Rz. Los cambios de postura oral son ilustrativos.
static constexpr double Contorno[87][2] = {
  {-10.704,11.637},  {-10.817,11.561},  {-10.930,11.433},
  {-11.043,11.317},  {-11.156,11.221},  {-11.269,11.192},
  {-11.358,11.207},  {-11.440,11.219},  {-11.521,11.215},
  {-11.601,11.209},  {-11.660,11.220},  {-11.719,11.230},
  {-11.777,11.250},  {-11.835,11.237},  {-11.893,11.200},
  {-11.936,11.112},  {-11.976,11.002},  {-12.005,10.881},
  {-12.014,10.708},  {-11.996,10.516},  {-11.982,10.257},
  {-11.935,9.978},  {-11.872,9.704},  {-11.808,9.429},
  {-11.766,9.223},  {-11.736,9.099},  {-11.707,8.989},
  {-11.679,8.854},  {-11.647,8.663},  {-11.680,8.383},
  {-11.717,8.069},  {-11.749,7.716},  {-11.778,7.362},
  {-11.799,7.011},  {-11.807,6.591},  {-11.808,6.147},
  {-11.798,5.693},  {-11.770,5.165},  {-11.751,4.690},
  {-11.710,4.233},  {-11.633,3.785},  {-11.506,3.418},
  {-11.364,3.150},  {-11.171,2.982},  {-10.937,2.839},
  {-10.709,2.760},  {-10.480,2.731},  {-10.251,2.719},
  {-10.023,2.759},  {-9.804,2.812},  {-9.585,2.896},
  {-9.343,3.068},  {-9.103,3.251},  {-8.859,3.579},
  {-8.617,4.254},  {-8.497,7.781},  {-8.438,8.253},
  {-8.396,8.465},  {-8.355,8.456},  {-8.371,8.328},
  {-8.389,8.268},  {-8.408,8.490},  {-8.427,8.754},
  {-8.506,8.734},  {-8.579,8.935},  {-8.723,9.137},
  {-8.892,9.067},  {-9.129,9.239},  {-9.382,9.843},
  {-9.701,10.398},  {-10.036,10.503},  {-10.359,10.334},
  {-10.656,10.080},  {-10.943,9.730},  {-11.231,9.453},
  {-11.518,9.161},  {-11.724,8.888},  {-11.879,8.633},
  {-12.019,8.375},  {-12.159,8.248},  {-12.319,8.271},
  {-12.408,8.315},  {-12.440,8.355},  {-12.441,8.341},
  {-12.365,8.294},  {-12.271,8.222},  {-12.155,8.091},
};
static constexpr double Esofago[11][5] = {
  {56.000,0.033,-1.510,0.870,0.493},  {56.500,0.026,-1.413,0.872,0.490},  {57.000,0.021,-1.317,0.872,0.487},
  {57.500,0.017,-1.221,0.871,0.484},  {58.000,0.012,-1.126,0.871,0.479},  {58.500,0.007,-1.036,0.870,0.470},
  {59.000,0.003,-0.947,0.870,0.460},  {59.500,-0.002,-0.858,0.870,0.450},  {60.000,-0.006,-0.769,0.869,0.439},
  {60.500,-0.011,-0.680,0.869,0.429},  {60.750,-0.010,-0.635,0.865,0.424},
};
static constexpr double Traquea[11][5] = {
  {56.000,-0.075,-0.574,1.043,0.718},  {56.500,-0.072,-0.474,1.039,0.731},  {57.000,-0.068,-0.378,1.039,0.740},
  {57.500,-0.063,-0.291,1.022,0.742},  {58.000,-0.072,-0.214,0.998,0.751},  {58.500,-0.073,-0.141,0.987,0.758},
  {59.000,-0.064,-0.079,1.014,0.750},  {59.500,-0.070,-0.014,1.046,0.741},  {60.000,-0.073,0.063,1.045,0.750},
  {60.500,-0.073,0.154,1.049,0.767},  {60.750,-0.067,0.158,1.032,0.742},
};
static constexpr double Lengua[20][5] = {
  {1.200,-0.057,66.109,0.895,0.951},  {1.500,-0.067,66.322,1.256,1.223},  {1.800,-0.061,66.484,1.482,1.342},
  {2.100,-0.053,66.634,1.630,1.402},  {2.400,-0.047,66.868,1.773,1.377},  {2.700,-0.053,67.120,1.904,1.302},
  {3.000,-0.050,67.232,1.928,1.335},  {3.300,-0.067,67.295,1.928,1.382},  {3.600,-0.066,67.283,1.896,1.418},
  {3.900,-0.065,67.251,1.863,1.476},  {4.200,-0.065,67.178,1.832,1.513},  {4.500,-0.065,67.120,1.803,1.522},
  {4.800,-0.066,67.122,1.774,1.473},  {5.100,-0.080,67.167,1.716,1.379},  {5.400,-0.083,67.281,1.641,1.201},
  {5.700,-0.081,67.381,1.561,0.990},  {6.000,-0.050,67.426,1.452,0.802},  {6.300,-0.044,67.462,1.320,0.624},
  {6.600,-0.065,67.498,1.112,0.445},  {6.900,-0.076,67.543,0.705,0.202},
};


template<int N,int K>
static double Valor(const double (&tabla)[N][K],double pos,int col)
{
    const double x=FMath::Clamp(pos,0.,double(N-1));
    const int i=FMath::Min(int(x),N-2);
    const double u=x-i,a=tabla[i][col],b=tabla[i+1][col];
    const double m=.5*(b-tabla[FMath::Max(0,i-1)][col]);
    const double n=.5*(tabla[FMath::Min(N-1,i+2)][col]-a);
    return a+u*(m+u*(3.*(b-a)-2.*m-n+u*(2.*(a-b)+m+n)));
}

struct PielPunto
{
    V P;
    FColor Color;
};
template<typename F>
static void Manta(M& g,int n,int m,int signo,const F& f,bool cerrado=false)
{
    const int b=g.V.Num(),paso=cerrado?n:n+1;
    const int total=paso*(m+1);
    g.V.AddUninitialized(total);g.C.AddUninitialized(total);g.N.AddUninitialized(total);
    for(int j=0;j<=m;j++)for(int i=0;i<paso;i++){
        const auto p=f(double(i)/n,double(j)/m);
        const int a=b+paso*j+i;
        g.V[a]=p.P;g.C[a]=p.Color;
    }
    for(int j=0;j<=m;j++)for(int i=0;i<paso;i++){
        const int a=b+j*paso+i,p=i==0?(cerrado?a+paso-1:a):a-1;
        const int q=i+1==paso?(cerrado?a-paso+1:a):a+1;
        V normal=((g.V[q]-g.V[p])^(g.V[j==m?a:a+paso]-g.V[j==0?a:a-paso]))*double(signo);
        if(!normal.Normalize())normal=V(1.,0.,0.);
        g.N[a]=normal;
        if(j==m||i==n)continue;
        if(signo>0){g.Cara(a,q,q+paso);g.Cara(a,q+paso,a+paso);}
        else {g.Cara(a,q+paso,q);g.Cara(a,a+paso,q+paso);}
    }
}
static void Forma(M& g,V centro,V a,V n,V t,V tam,uint32 rgb,double exp,int detalle=20)
{
    // Superelipsoide con normales analíticas. exp=.33 conserva el bisel de la
    // sonda de AstraInjerto. No se cambian sus dimensiones al llegar al corazón.
    const FColor color=T(rgb);
    const int nv=12,b=g.V.Num();
    for(int j=0;j<=nv;j++)for(int k=0;k<detalle;k++){
        const double l=.5*DosPi*(double(j)/nv-.5),v=DosPi*k/detalle;
        const double x=FMath::Cos(v)*FMath::Cos(l),y=FMath::Sin(v)*FMath::Cos(l),z=FMath::Sin(l);
        const V p=a*(tam.X*Pot(x,exp))+n*(tam.Y*Pot(y,exp))+t*(tam.Z*Pot(z,exp));
        const V normal=(a*(Pot(x,2.-exp)/tam.X)+n*(Pot(y,2.-exp)/tam.Y)+t*(Pot(z,2.-exp)/tam.Z)).GetSafeNormal();
        g.Vertice(centro+p,normal,color);
        if(j>0){
            const int i=b+(j-1)*detalle+k,q=b+(j-1)*detalle+(k+1)%detalle;
            if(j>1)g.Cara(i,q,q+detalle);
            if(j<nv)g.Cara(i,q+detalle,i+detalle);
        }
    }
}
static void Bulto(M& g,V p,V r,uint32 c,double a=0.,double exp=.68)
{
    const V y(0.,FMath::Cos(a),FMath::Sin(a)),z(0.,-y.Z,y.Y);
    Forma(g,p,V(1.,0.,0.),y,z,r,c,exp,16);
}

static double Frente(double z)
{
    // La mandíbula de reposo cerraba la boca. Para esta sección se representa
    // una postura abierta también en el mentón y el labio inferior.
    const double base=z+1.36*S(59.7,63.17,z)*(1.-S(65.96,67.34,z));
    return Valor(Contorno,(base-36.)*2.,1)-.32*S(61.5,63.7,z)*(1.-S(65.98,67.2,z));
}
static double Dorso(double z){return Valor(Contorno,(z-36.)*2.,0);}
static double SiluetaX(double z){return -1.29-3.63*(1.-S(51.9,59.8,z));}

// Pared del corte y capas periféricas. Se conserva la curvatura del perfil
// externo. El fondo más oscuro da profundidad al espacio de la faringe.
static void ContornoSagital(M& g,double inferior)
{
    const FColor plano=T(0x8F5049),musculo=T(0xAE6A5A),grasa=T(0xD7AE74);
    const FColor piel=T(0xD09A7F),luz=T(0x572F36);
    Manta(g,69,166,1,[&](double u,double v)->PielPunto{
        const double z=L(inferior,79.,v),ant=Frente(z),pos=Dorso(z);
        const double y=L(pos,ant,u);
        const double mucosa=S(-1.5,-.62,y)*(1.-S(7.3,9.,y))*S(60.3,63.,z)*(1.-S(71.3,72.8,z));
        const double relieve=.079*FMath::Cos(2.01*z+1.2*y)+.072*FMath::Sin(3.13*y-.56*z);
        const double x=SiluetaX(z)+relieve-.62*mucosa;
        const double mediastino=(1.-S(52.,58.,z))*S(-7.3,-3.8,y)*(1.-S(3.9,8.1,y));
        const double l=.94+.06*FMath::Sin(16.*y-5.8*z)+.045*FMath::Cos(y*7.33+16.*z)
                      -.23*mediastino+.052*mediastino*FMath::Sin(4.5*y-.91*z);
        return {V(x,y,z),Luz(mucosa>.64?luz:plano,l*(.88+.12*S(.17,.49,u)))};
    });
    auto lateral=[&](bool anterior,double abajo,double arriba){
        if(abajo>=arriba-.001)return;
        const int sentido=anterior?1:-1;
        Manta(g,22,117,sentido,[&](double u,double v)->PielPunto{
            const double z=L(abajo,arriba,v),borde=anterior?Frente(z):Dorso(z);
            const double ancho=anterior?.87+.98*S(61.,64.,z)*(1.-S(64.5,66.,z))+.76*S(70.,74.,z)
                                      :2.28+.55*S(62.,69.,z);
            const double r=FMath::Sin(.5*DosPi*u);
            const double y=borde-sentido*ancho*(1.-u)+.03*r*FMath::Sin(3.38*z+3.1*u);
            const double x=L(SiluetaX(z)-.12,.13,S(.0,.42,u))+.07*r-.99*S(.89,1.,u);
            const double grano=.96+.057*FMath::Cos(z*7.18+u*19.)+.022*FMath::Cos(18.3*z-u*13.);
            return {V(x,y,z),Luz(u>.83?piel:u>.65?grasa:musculo,grano)};
        });
    };
    lateral(false,inferior,79.);
    lateral(true,inferior,66.08);
    lateral(true,67.45,79.);
    // Base del cráneo y límite del campo. La región encefálica se mantiene
    // fuera de la ventana de estudio de las vías aérea y digestiva.
    const FColor base=T(0xCDA87E),profunda=T(0x986658);
    Manta(g,55,22,1,[&](double u,double v)->PielPunto{
        const double y=L(-9.31,7.4,u),z=L(71.14+.9*FMath::Sin(4.66*u)+.083*y,79.,v);
        return {V(-.21+.064*FMath::Cos(y*3.+z),y,z),Luz(v<.12?base:profunda,.8+.18*FMath::Sin(7.*u+2.34*v))};
    });
}

// Cuerpos vertebrales guiados por los cortes sagitales de 504, 505,
// 489/492/495/498/500, 486/488/491/494/497/499. Las apófisis son esquemáticas.
static void Columna(FAstraDibujo& e,M& g,double borde)
{
    struct FVertebra{double y,z,ry,rz,espina;};
    static const FVertebra niveles[]={
        {-1.63,69.20,.34,.53,-5.04},{-2.28,67.50,.81,.81,-5.52},
        {-2.07,65.77,.73,.53,-5.62},{-1.98,64.27,.72,.54,-5.39},
        {-1.99,62.65,.71,.54,-5.42},{-2.02,60.96,.76,.57,-6.12},
        {-2.26,59.43,.77,.56,-6.54},{-2.69,57.78,.91,.66,-7.15},
        {-3.15,55.93,.98,.69,-7.93},{-3.72,53.82,1.04,.76,-8.71},
        {-4.50,51.64,1.19,.83,-8.98},{-4.97,49.22,1.26,.92,-9.26},
        {-5.06,46.75,1.33,.91,-9.25},{-5.02,44.02,1.28,1.03,-9.13},
        {-4.71,41.34,1.24,1.03,-8.90},{-4.19,38.90,1.21,.94,-8.52}
    };
    TArray<V> cordon;
    for(int j=0;j<int(UE_ARRAY_COUNT(niveles));j++){
        const FVertebra& r=niveles[j];
        const double a=S(borde-.21,borde+.82,r.z);
        if(a<.01)continue;
        const double ang=j<7?.19:.085;
        const V p(-.50,r.y,r.z);
        Bulto(g,p,V(.83,r.ry,r.rz)*a,0xD7BA92,ang,.41);
        Bulto(g,p+V(.819*a,.0,.0),V(.046,r.ry*.84,r.rz*.79)*a,0xB18A67,ang,.52);
        const double profundidad=r.y-r.ry-1.48;
        const V aleta(-.64,(profundidad+r.espina)*.5,r.z-(j<7?.64:1.03));
        const double l=FMath::Max(.51,(profundidad-r.espina)*.55);
        Bulto(g,aleta,V(.90,l,.31)*a,0xCAB18C,.41,.74);
        Bulto(g,V(-.86,profundidad,r.z+.003),V(.89,.31,.52)*a,0xCAB18C,.36,.56);
        if(j==1)Bulto(g,p+V(.0,-.02,.95),V(.68,.37,.94),0xD5BD98,-.15,.60);
        if(j>1){
            const FVertebra& ant=niveles[j-1];
            Bulto(g,V(-.54,(ant.y+r.y)*.5,(ant.z+r.z)*.5),
                V(.81,r.ry*.92,FMath::Max(.14,.55*(ant.z-r.z-ant.rz-r.rz)))*a,0x96A1A0,ang,.44);
        }
        cordon.Add(V(-.55,profundidad+.739,r.z));
    }
    if(cordon.Num()>1)e.Tubo(cordon,.357,0xCFAF78,14);
}

static void Boca(FAstraDibujo& e,M& g)
{
    const FColor lengua=T(0xB95C59),masa=T(0xA95F52),velo=T(0xC97B6F);
    // Mandíbula descendida. La oclusión dentaria original se conserva sólo
    // como registro del atlas, ya que cerrada impediría representar la vía.
    Bulto(g,V(-.29,6.28,63.91),V(.71,.68,1.26),0xD5BB93,-.17,.56);
    Bulto(g,V(-.51,4.91,63.65),V(.76,1.72,.59),0xBB895D,.17,.75);
    Bulto(g,V(-.47,6.67,64.94),V(.72,.65,.42),0xBE7667,-.1,.78);
    Bulto(g,V(-.23,6.97,65.16),V(.44,.32,.64),0xEDE1C4,-.39,.50);
    Bulto(g,V(-.54,7.48,68.85),V(.90,.57,.81),0xDBC293,.30,.69);
    Bulto(g,V(-.38,7.60,68.31),V(.64,.57,.39),0xCD806D,.28,.81);
    Bulto(g,V(-.19,7.99,67.93),V(.46,.289,.651),0xF2E4C4,.30,.48);
    Bulto(g,V(-.21,8.34,65.79),V(.59,.67,.333),0xAB554E,.08,.88);
    Bulto(g,V(-.21,8.72,67.95),V(.59,.59,.402),0xB05F57,.06,.87);
    // Base muscular y lengua, conservando las secciones Y de la pieza 2128.
    Bulto(g,V(-.73,3.77,64.33),V(.91,2.64,.84),0xA2584C,-.088,.79);
    Manta(g,33,56,-1,[&](double u,double v)->PielPunto{
        const double ang=DosPi*u,ind=v*19.,y=Valor(Lengua,ind,0);
        const double centroX=Valor(Lengua,ind,1),centroZ=Valor(Lengua,ind,2);
        const double x=centroX+Valor(Lengua,ind,3)*FMath::Cos(ang)*.49;
        const double baja=1.45+.28*S(3.,6.95,y);
        const double z=centroZ-baja+Valor(Lengua,ind,4)*FMath::Sin(ang);
        const double fibra=1.+.046*FMath::Cos(39.6*u-34.*y)+.029*FMath::Sin(y*17.85);
        return {V(x,y,z),Luz(FMath::Sin(ang)>.16?lengua:masa,fibra)};
    },true);
    for(int j=0;j<2;j++){
        const double y=j==0?1.20:6.90;
        Bulto(g,V(-.06,y,j==0?64.65:65.81),V(j?.35:.45,.12,j?.116:.47),0xAE5652);
    }
    // Paladar duro y velo. El fondo de la fosa nasal se diferencia de la boca.
    Bulto(g,V(-.77,4.97,70.59),V(.61,3.63,1.57),0x613335,.057,.62);
    Bulto(g,V(-.42,5.58,68.95),V(.70,2.30,.264),0xDBC09C,-.115,.69);
    Bulto(g,V(-.38,5.31,68.65),V(.66,2.61,.151),0xBE7568,-.092,.67);
    Manta(g,21,29,-1,[&](double u,double v)->PielPunto{
        const double a=u*DosPi,y=.24+3.48*v,z=68.69+.29*FMath::Sin(2.64*v);
        const double r=.12+.143*FMath::Sin(.41+v*2.46);
        return {V(-.12+.37*FMath::Cos(a),y,z+r*FMath::Sin(a)),velo};
    },true);
    Bulto(g,V(-.16,.32,68.56),V(.25,.19,.36),0xC07669,.22,.89);
    for(int j=0;j<3;j++){
        const double y=4.51+.33*j,z=69.72+.81*j;
        Bulto(g,V(-.40,y,z),V(.33,2.30-.34*j,.226),0xBF876D,-.042+.028*j,.79);
        Bulto(g,V(-.18,y-1.88+.34*j,z-.10),V(.24,.38,.26),0xD5917A,.16,.81);
    }
    Bulto(g,V(-.25,8.58,70.77),V(.49,1.05,.213),0x6F413D,-.35,.69);
    Bulto(g,V(-.43,8.47,72.62),V(.59,.235,1.84),0xD6B48C,.48,.75);
    // Rafe faríngeo 2126. Sección continua hasta el inicio del esófago.
    const FColor mucosa=T(0xCB8268);
    Manta(g,17,53,1,[&](double u,double v)->PielPunto{
        const double z=L(60.75,71.53,v);
        const double y=-1.242+.819*S(60.68,68.30,z)+.24*u;
        const double x=L(-.89,.19,u)+.124*FMath::Sin(.5*DosPi*u);
        return {V(x,y,z),Luz(mucosa,.90+.08*FMath::Cos(12.4*u+1.85*z))};
    });
    // Hioides y epiglotis, delimitando la vía respiratoria anterior.
    Bulto(g,V(-.18,2.53,64.23),V(.63,.22,.39),0xE1C99F,-.42,.58);
    Bulto(g,V(-.16,1.227,64.31),V(.48,.103,1.434),0xD6AB7E,.19,.66);
    Bulto(g,V(-.24,1.073,65.21),V(.52,.10,.49),0xD4B488,.28,.88);
    const TArray<V> pliegue={V(.13,1.41,63.06),V(.18,1.77,63.38),V(.19,2.21,63.59)};
    e.Tubo(pliegue,.096,0xBB8174,10);
}

struct FEje
{
    double x,y,rx,ry;
};
static FEje Cervical(bool aereo,double z)
{
    const double pos=z<60.5?(z-56.)*2.:9.+4.*(z-60.5);
    auto k=[&](int j){return aereo?Valor(Traquea,pos,j):Valor(Esofago,pos,j);};
    return {k(1),k(2),k(3),k(4)};
}
static V BordeVia(bool aire,double z,double a,double k)
{
    const FEje r=Cervical(aire,z);
    const double relieve=aire?0.:.015*FMath::Sin(11.*a+.26*z)*k;
    const double ancho=r.rx-.15*k+relieve;
    const double alto=r.ry-(aire?.15:.102)*k+relieve;
    const double x=r.x+ancho*FMath::Cos(a);
    double y=r.y+alto*FMath::Sin(a);
    if(aire){
        // La cara posterior traqueal es membranosa. Se aplana para no
        // interpenetrar la luz digestiva en este corte de dos mallas discretas.
        const FEje vecino=Cervical(false,z);
        const double borde=vecino.y+vecino.ry+.028+k*.072;
        y=FMath::Max(y,borde);
    }
    return V(x,y,z);
}
static void Conductos(FAstraDibujo& e,M& g)
{
    // En Z=56 las dos superficies se continúan con PlanoETE.
    for(int k=0;k<2;k++){
        const bool aire=k==1;
        for(int j=0;j<2;j++){
            const FColor color=T(aire?(j?0x4C4241:0xB48F7E):(j?0x843B43:0xBF7365),233);
            Manta(g,32,47,j?-1:1,[&](double u,double v)->PielPunto{
                const double z=L(56.,60.75,v),a=aire?DosPi*u:L(1.41,DosPi-1.41,u);
                return {BordeVia(aire,z,a,j),Luz(color,.94+.056*FMath::Sin(17.*a+.68*z)+.03*FMath::Cos(3.7*z))};
            },aire);
        }
    }
    const FColor borde=T(0xF6B789,233);
    for(int j=0;j<2;j++){
        Manta(g,3,47,j?1:-1,[&](double u,double v)->PielPunto{
            const double z=L(56.,60.75,v),a=j?DosPi-1.41:1.41;
            return {BordeVia(false,z,a,u),borde};
        });
    }
    // Anillos abiertos hacia la membrana posterior, continuidad del patrón
    // cartilaginoso de la tráquea presente en la escena del transductor.
    for(int i=0;i<11;i++){
        const double z=56.07+.449*i;
        TArray<V> anillo;
        for(int j=0;j<=28;j++){
            const double a=L(-.38,.50*DosPi+.38,j/28.);
            anillo.Add(BordeVia(true,z,a,0.));
        }
        e.Tubo(anillo,.107,0xD8CCB2,9);
    }
    // Aire y cartílagos laríngeos (2198, 2223). La sonda discurre por detrás.
    Bulto(g,V(-.43,.739,62.01),V(.58,.753,1.56),0x704840,-.18,.58);
    Bulto(g,V(-.21,.16,61.69),V(.42,.151,.829),0xC7B99D,-.15,.53);
    Bulto(g,V(-.15,1.18,61.44),V(.66,.246,.564),0xDDC8A6,-.31,.63);
    Bulto(g,V(-.18,1.853,62.98),V(.64,.237,1.34),0xC4BAA4,-.255,.66);
    Bulto(g,V(-.14,1.06,62.74),V(.37,.622,.135),0xDAA383,.13,.85);
}

// AstraInjerto comparte los centros de dos elipses completas. En la vista
// sagital sus caras posteriores y anteriores llegarían a solaparse. Solo se
// aplana la membrana posterior de las dos hojas traqueales en este dibujo.
// Los centros del tramo torácico y el eje de la sonda conservan su registro.
static void MembranaPosterior(M& g,int inicio)
{
    const FColor externa=T(0xB48F7E,233),interna=T(0x4C4241,233);
    // Y anterior del esófago a Z 51..56, de las elipses de PlanoETE.
    static constexpr double anterior[]={-2.143,-1.902,-1.661,-1.419,-1.203,-1.018};
    for(int i=inicio;i<g.V.Num();++i){
        V& p=g.V[i];
        if(p.Z<51.349||p.Z>56.001||g.C[i].A!=233)continue;
        const FColor c=g.C[i];
        auto coincide=[&](FColor ref){
            return FMath::Abs(int(c.R)-int(ref.R))<=1&&FMath::Abs(int(c.G)-int(ref.G))<=1
                &&FMath::Abs(int(c.B)-int(ref.B))<=1;
        };
        const bool luz=coincide(interna);
        if(!luz&&!coincide(externa))continue;
        const int j=FMath::Clamp(int(p.Z-51.),0,4);
        const double minimo=L(anterior[j],anterior[j+1],p.Z-51.-j)+(luz?.100:.028);
        if(p.Y>=minimo)continue;
        p.Y=minimo;
        g.N[i]=V(0.,-1.,anterior[j+1]-anterior[j]).GetSafeNormal()*(luz?-1.:1.);
    }
}

// La tráquea común de AstraInjerto termina en Z 51,35. Se continúa en la
// bifurcación y el origen de los bronquios. El plano sagital deja una ventana
// oblicua en el izquierdo, para seguir viendo el esófago por detrás.
// Referencia anatómica https://www.ncbi.nlm.nih.gov/books/NBK448070/
static void Bifurcacion(M& g)
{
    const FColor pared=T(0xB48F7E,233),luz=T(0x4C4241,233),cartilago=T(0xD7C3A4,233);
    // Relación con el esófago de AstraInjerto. Desde el borde de unión
    // se adapta la membrana blanda a la cara anterior de la vía digestiva.
    auto anterior=[](double x,double y,double z){
        if(z<48.)return y;
        static constexpr double vecino[][4]={
            {.040,-2.862,.870,.492},{.042,-2.849,.870,.486},
            {.051,-2.772,.864,.501},{.060,-2.626,.858,.483},
            {.061,-2.391,.859,.489}
        };
        const int i=FMath::Clamp(int(z-48.),0,3);
        auto perfil=[&](int k){return L(vecino[i][k],vecino[i+1][k],z-48.-i);};
        const double t=(x-perfil(0))/perfil(2);
        const double plano=S(51.11,51.35,z);
        if(FMath::Abs(t)>=1.&&plano<=.0)return y;
        const double radio=FMath::Sqrt(FMath::Max(.0,1.-t*t));
        const double minimo=perfil(1)+perfil(3)*L(radio,1.,plano);
        return FMath::Max(y,minimo+.028);
    };
    // Centros y semiejes aproximados de 2054 y el tramo proximal de 2052.
    // La última porción se pierde detrás del plano de estudio.
    static constexpr double via[][5]={
        {51.35,.051,-1.480,1.037,.740},{51.16,-.073,-1.543,1.007,.715},
        {50.97,-.339,-1.597,1.022,.709},{50.70,-.761,-1.684,1.041,.709},
        {50.40,-1.143,-1.775,.978,.716},{49.80,-1.667,-1.861,.938,.710},
        {49.25,-2.012,-1.944,.983,.691},{48.50,-2.301,-2.089,.782,.667},
        {47.50,-2.787,-2.211,.730,.715},{46.25,-3.515,-2.326,.735,.693},
        {44.25,-4.413,-2.451,.665,.626},{43.12,-5.57,-2.537,.537,.508}
    };
    Manta(g,32,44,1,[&](double u,double v)->PielPunto{
        const double pos=(1.-v)*(UE_ARRAY_COUNT(via)-1),a=DosPi*u;
        const double x=Valor(via,pos,1)+Valor(via,pos,3)*FMath::Cos(a);
        const double y=Valor(via,pos,2)+Valor(via,pos,4)*FMath::Sin(a);
        const double z=Valor(via,pos,0);
        const double anillo=S(-.12,.45,FMath::Sin(a))*
            S(.04,.87,FMath::Cos(13.7*(z-51.07)+.76*FMath::Cos(a)));
        return {V(x,anterior(x,y,z),z),Luz(anillo>.35?cartilago:pared,.29+.63*S(.13,1.,v))};
    },true);
    // Perfil del bronquio principal izquierdo 1963 cerca de X 1,1. El
    // cartílago redondea el borde del corte y el sombreado continúa en su luz.
    Manta(g,36,19,1,[&](double u,double v)->PielPunto{
        const double a=DosPi*u,seno=FMath::Sin(a),coseno=FMath::Cos(a);
        const double t=FMath::Clamp(v*1.6,.0,1.);
        const double vuelta=S(.592,.842,v);
        const double x=L(.147,1.157,t)+.214*coseno*t+.042*FMath::Sin(3.72*v);
        const double ry=L(.719,.765,t)-.137*vuelta;
        const double rz=L(.40,1.062,t)-.181*vuelta;
        const double y=L(-1.576,-1.776,t)+ry*coseno;
        const double z=L(50.933,50.531,t)+rz*seno;
        const double profundo=S(.789,1.,v);
        const double exposicion=.65+.19*FMath::Cos(a)+.08*FMath::Sin(7.*a);
        const FColor c=v<.585?pared:v<.794?cartilago:luz;
        const double plano=x-.246*profundo;
        return {V(plano,anterior(plano,y,z),z),Luz(c,exposicion-.33*profundo)};
    },true);
    // Fondo de la luz en el plano oblicuo, tras el reborde cartilaginoso.
    Manta(g,36,6,1,[&](double u,double v)->PielPunto{
        const double a=DosPi*u,r=1.008*(1.-v),c=r*FMath::Cos(a);
        const double x=.888+.214*c-.049*v,z=50.531+.881*r*FMath::Sin(a);
        return {V(x,anterior(x,-1.776+.628*c,z),z),Luz(luz,.52-.26*v)};
    },true);
}

static void EsofagoInferior(M& g)
{
    // 2056, continuación de la sección común de AstraInjerto por debajo de
    // Z 38. El extremo inferior queda fuera de la ventana de la sonda.
    static constexpr double distal[][4]={
        {.875,.592,.875,.673},{.757,.259,.842,.642},{.662,-.056,.829,.630},
        {.567,-.370,.817,.619},{.487,-.627,.819,.610}
    };
    const FColor pared=T(0xBF7365,233);
    Manta(g,32,16,1,[&](double u,double v)->PielPunto{
        const double z=L(36.,38.,v),a=DosPi*u;
        const double x=Valor(distal,v*4.,0)+Valor(distal,v*4.,2)*FMath::Cos(a);
        const double y=Valor(distal,v*4.,1)+Valor(distal,v*4.,3)*FMath::Sin(a);
        return {V(x,y,z),Luz(pared,.54+.40*S(.0,.84,v)+.061*FMath::Sin(17.*a+.68*z)+.03*FMath::Cos(3.7*z))};
    },true);
}

// El eje oral no se confunde con la morfología luminal de un paciente.
// A partir de la unión faringoesofágica sigue los centros medidos en 2056.
static const V Entrada[]={
    {-.060,28.00,66.73},{-.060,16.40,66.73},{-.060,12.45,66.73},
    {-.060,10.20,66.73},{-.060,8.25,66.79},{-.060,6.48,67.05},
    {-.060,4.58,67.60},{-.060,3.05,67.67},{-.060,1.85,67.40},
    {-.058,.91,66.89},{-.053,.31,66.13},{-.046,-.010,65.23},
    {-.035,-.279,63.52},{-.020,-.522,61.84}
};
// Tramo común de registro con el esófago torácico de AstraInjerto.
static const V Torax[]={
    {.057,-1.702,55.},{.062,-1.921,54.},{.062,-2.156,53.},{.061,-2.391,52.},
    {.060,-2.626,51.},{.051,-2.772,50.},{.042,-2.849,49.},{.040,-2.862,48.},
    {.049,-2.850,47.},{.050,-2.820,46.60}
};
struct FGuia
{
    TArray<V> Punto;
    TArray<double> Acumulado;
    double Inicio=0.,Largo=0.;
    FGuia()
    {
        TArray<V> nodos;
        for(const V& p:Entrada)nodos.Add(p);
        for(int j=10;j>=0;j--)nodos.Add(V(Esofago[j][1],Esofago[j][2],Esofago[j][0]));
        for(const V& p:Torax)nodos.Add(p);
        Punto.Add(nodos[0]);Acumulado.Add(0.);
        for(int i=0;i+1<nodos.Num();i++){
            const V p=nodos[FMath::Max(i-1,0)],a=nodos[i],b=nodos[i+1],q=nodos[FMath::Min(i+2,nodos.Num()-1)];
            const double h=(b-a).Size();
            const V m=(b-p).GetSafeNormal()*h,n=(q-a).GetSafeNormal()*h;
            for(int j=1;j<=18;j++){
                const double t=j/18.;
                const V s=Mez(a,b,t*t*(3.-2.*t))+m*(t*(1.-t)*(1.-t))-n*(t*t*(1.-t));
                Largo+=(s-Punto.Last()).Size();
                Punto.Add(s);Acumulado.Add(Largo);
            }
            if(i==1)Inicio=Largo;
        }
    }
    V Leer(double d)const
    {
        if(d<=0.)return Punto[0];
        if(d>=Largo)return Punto.Last();
        int lo=0,hi=Punto.Num()-1;
        while(lo+1<hi){
            const int k=(lo+hi)/2;
            if(d<Acumulado[k])hi=k;else lo=k;
        }
        return Mez(Punto[lo],Punto[hi],(d-Acumulado[lo])/(Acumulado[hi]-Acumulado[lo]));
    }
};

struct FEquipo
{
    V Centro,Arriba,Normal,Lado;
    double Avance;
};
static FEquipo Sonda(FAstraDibujo& e,M& g,double u,double segundos)
{
    static const FGuia guia;
    const double fraccion=S(.012,.913,u);
    const double d=L(guia.Inicio,guia.Largo,fraccion);
    const V c=guia.Leer(d);
    const V t=Mez((guia.Leer(d-.112)-guia.Leer(d+.112)).GetSafeNormal(),
                 V(0.,0.,1.),S(.91,1.,fraccion)).GetSafeNormal();
    const V n=(t^V(1.,0.,0.)).GetSafeNormal(),a=n^t;
    TArray<V> puntos;
    for(int j=0;j<=180;j++)puntos.Add(guia.Leer((d-.39)*j/180.));
    e.Tubo(puntos,.275,0x2B4556,20);
    // Geometría del mismo emisor que aparece a continuación en la ecografía.
    Forma(g,c,a,n,t,V(.455,.273,.790),0x263B44,.33);
    Forma(g,c+t*.627,a,n,t,V(.39,.275,.071),0x96AFB9,.33);
    Forma(g,c+t*.402,a,n,t,V(.447,.279,.059),0x567986,.33);
    Forma(g,c+n*.247,a,n,t,V(.401,.043,.308),0x80B4BE,.33);
    Forma(g,c+n*.281,a,n,t,V(.353,.017,.262),0x1DC9B7,.33);
    Forma(g,c+a*.446-t*.034,a,n,t,V(.013,.062,.22),0x8AD3C8,.33);
    // Indicador ligado al modelo. El anillo acompaña al extremo, sin graduación
    // de profundidad ni referencia de esfuerzo, velocidad o maniobra clínica.
    const double visible=1.-S(.873,.956,u);
    if(visible>.004){
        const double brillo=.5+.5*FMath::Cos(3.33*segundos);
        const V o=guia.Leer(d-.976);
        const V eje=(guia.Leer(d-1.11)-guia.Leer(d-.86)).GetSafeNormal();
        const V plano=(eje^V(1.,0.,0.)).GetSafeNormal();
        Forma(g,o,plano^eje,plano,eje,V(.324,.324,.095*visible),0x75E0D6,.94,20);
        e.Bola(c+a*.462,V(.085,.075,.075)*((1.+.27*brillo)*visible),0xF1D287,FRotator::ZeroRotator,12);
    }
    return {c,t,n,a,fraccion};
}

struct FCamara
{
    V Centro;
    double Alto,Giro,Elev;
};
static FCamara Plano(int fase,double u)
{
    const FCamara cuello={V(.0,2.16,64.18),23.56,178.2,1.4};
    const FCamara general={V(.0,.43,58.10),38.20,171.5,3.9};
    const FCamara eco={V(1.14,1.527,46.82),18.74,167.,12.};
    const FCamara& a=fase==0?general:cuello;
    const FCamara& b=fase==0?cuello:eco;
    const double t=fase==0?S(.04,1.,u):S(.23,.92,u);
    return {Mez(a.Centro,b.Centro,t),L(a.Alto,b.Alto,t),L(a.Giro,b.Giro,t),L(a.Elev,b.Elev,t)};
}
static void Anclas(FAstraDibujo& e,int fase,double u,const FEquipo& q,V corazon)
{
    auto esofago=[&](double z){
        const FEje r=Cervical(false,z);
        e.Rotulo(V(r.x+.142,r.y-r.ry+.063,z),TEXT("Esófago"),1,-.5,Foco);
    };
    auto traquea=[&](double z){
        const FEje r=Cervical(true,z);
        e.Rotulo(V(r.x+r.rx+.10,r.y,z),TEXT("Tráquea"),-1,-.4,Azul);
    };
    auto boca=[&](){e.Rotulo(V(.26,8.79,67.91),TEXT("Boca"),-1,.6,Marfil);};
    auto faringe=[&](){e.Rotulo(V(.16,-1.242+.819*S(60.68,68.30,64.85)+.23,64.85),TEXT("Faringe"),1,.8,Marfil);};
    if(fase==0){
        boca();esofago(57.41);
        if(u<.30)e.Rotulo(corazon,TEXT("Corazón"),-1,-.7,Cian);
        else {faringe();traquea(59.21);}
        return;
    }
    e.Rotulo(q.Centro+q.Lado*.457,q.Avance>.89?TEXT("Sonda ETE"):TEXT("Cabezal"),q.Avance<.28?-1:1,.35,Cian);
    if(u<.37){
        faringe();traquea(59.21);
    }else if(u<.66){
        traquea(59.21);
        if(q.Centro.Z>60.25)esofago(57.18);
        else e.Rotulo(V(.18,-3.017,51.20),TEXT("Esófago"),1,-.45,Foco);
    }else{
        const double z=L(56.58,49.18,S(.61,.91,u));
        const double y=z>56.?Cervical(false,z).y:
            z>54.?L(-1.921,-1.510,(z-54.)*.5):
            z>51.?L(-2.626,-1.921,(z-51.)/3.):L(-2.849,-2.626,(z-49.)*.5);
        e.Rotulo(V(.18,y-.41,z),TEXT("Esófago"),1,.45,Foco);
        e.Rotulo(corazon,TEXT("Corazón"),-1,-.85,Marfil);
    }
}
} // Sagital

void Construir(FAstraDibujo& E,int32 Fase,double U,double Segundos,
               FVector& CentroCM,double& AltoCM,double& GiroGrados,double& ElevGrados)
{
    using namespace Sagital;
    const int fase=FMath::Clamp(Fase,0,1);
    const double u=FMath::IsFinite(U)?FMath::Clamp(U,.0,1.):.0;
    const double t=FMath::IsFinite(Segundos)?Segundos:.0;
    const FCamara cam=Plano(fase,u);
    CentroCM=cam.Centro;AltoCM=cam.Alto;GiroGrados=cam.Giro;ElevGrados=cam.Elev;
    const int activa=E.Capa;
    E.Capa=0;
    M& g=E.Piel[0];
    const int inicio=g.V.Num();
    AstraInjerto::PlanoETE(E,t);
    MembranaPosterior(g,inicio);
    E.Capa=0;
    // ACORON03, punto 17288. Misma superficie en cada fotograma, incluso
    // durante el pulso. Es exterior y visible desde este perfil sagital.
    constexpr int punto=17288;
    const V pared=g.V.IsValidIndex(inicio+punto)?g.V[inicio+punto]:V(6.030,1.255,47.088);
    g.V.Reserve(g.V.Num()+62100);g.N.Reserve(g.N.Num()+62100);
    g.C.Reserve(g.C.Num()+62100);g.I.Reserve(g.I.Num()+357000);
    const double recorrido=fase==1?u:0.;
    // El tórax y la columna permanecen detrás del esófago durante todo el
    // viaje. Desciende su luz local al pasar al primer plano, sin desplazar
    // el corte a través de la tráquea ni alterar el eje de la cámara.
    const int fondo=g.V.Num();
    ContornoSagital(g,35.24);
    const int huesos=g.V.Num();
    Columna(E,g,35.24);
    const double foco=S(.49,.91,recorrido);
    if(foco>.0){
        for(int i=fondo;i<g.V.Num();++i){
            const V& p=g.V[i];
            const double nivel=foco*(1.-S(55.8,62.4,p.Z));
            const double valor=(i<huesos?.62:.79)+.072*S(-6.,-2.46,p.Y);
            g.C[i]=Luz(g.C[i],1.-nivel*valor);
        }
    }
    Boca(E,g);
    Conductos(E,g);
    Bifurcacion(g);
    EsofagoInferior(g);
    const FEquipo equipo=Sonda(E,g,recorrido,t);
    Anclas(E,fase,u,equipo,pared);
    E.Capa=activa;
}
}
