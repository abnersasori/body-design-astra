// Anatomy Astra. De las dos líneas Z de la fibra seleccionada a los filamentos.
// Unidades públicas en micras. Las coordenadas moleculares locales están en nm.
// Los datos de depósito, ajustes y límites figuran en fuentes.json y registro.json.
#include "AstraSarcomeroCorazon.h"
#include "AstraCanalCardiaco.h"

namespace AstraSarcomeroCorazon {
namespace Local {
namespace PDB {
#include "AstraSarcomeroDatos.inl"
}
using V=FVector;
using M=FAstraPiel;
using C=FColor;
using E=FAstraDibujo;
using Cam=FAstraLibroFocal::FDestino;
namespace Ca=AstraCanalCardiaco;
static constexpr double Pi=3.14159265358979323846;
static constexpr double Nanometro=.001;
static constexpr uint32 Fino=0x4CD3C4,Grueso=0xEE8358,TM=0xFFD260,TC=0xC698F2,Cal=0xE2FFA6;
static double S(double a,double b,double v){return FMath::SmoothStep(a,b,v);}
static double Sin(double a){return FMath::Sin(a);}
static double Cos(double a){return FMath::Cos(a);}
static V Normal(V p){return p.GetSafeNormal(1.e-25);}
static V Mezcla(V a,V b,double u){return a+(b-a)*u;}
static uint8 Canal(double x){return uint8(FMath::Clamp(x+.5,0.,255.));}
static C Color(uint32 rgb,double luz=1.){
    const C q=AstraColor(rgb).ToFColor(false);
    return C(Canal(q.R*luz),Canal(q.G*luz),Canal(q.B*luz),255);
}
static C Tono(C q,double k){
    return C(Canal(k*q.R),Canal(k*q.G),Canal(k*q.B),q.A);
}
static void Cara(M& m,int i,int j,int k){
    const V n=(m.V[j]-m.V[i])^(m.V[k]-m.V[i]);
    if((n|(m.N[i]+m.N[j]+m.N[k]))>=0.)m.Cara(i,j,k);
    else m.Cara(i,k,j);
}
static void Unir(M& m,int anterior,int inicio,int lados){
    for(int i=0;i<lados;i++){
        const int j=(i+1)%lados;
        Cara(m,anterior+i,inicio+i,inicio+j);
        Cara(m,anterior+i,inicio+j,anterior+j);
    }
}
static void Aro(M& m,V p,V u,V v,double radio,C color,int lados){
    for(int k=0;k<lados;k++){
        const double g=2.*Pi*k/lados;const V n=u*Cos(g)+v*Sin(g);
        m.Vertice(p+n*radio,n,Tono(color,.883+.121*n.Z+.076*n.Y));
    }
}
// Geometría directa para estructuras por debajo de una micra. En esta escala,
// el umbral por defecto de algunas primitivas descartaría segmentos enteros.
static void Cilindro(M& m,V a,V b,double r,C color,int l=6,double rFin=0.){
    const V t=Normal(b-a);
    if(t.IsNearlyZero())return;
    const V u=Normal(t^(FMath::Abs(t.Z)<.8?V(0.,0.,1.):V(0.,1.,0.)));
    const V v=t^u;
    const int n=m.V.Num();
    Aro(m,a,u,v,r,color,l);Aro(m,b,u,v,rFin>0.?rFin:r,color,l);
    Unir(m,n,n+l,l);
}
static void Esfera(M& m,V p,V r,C color,int l=8){
    const int h=FMath::Max(3,l/2);
    const int sur=m.V.Num();
    m.Vertice(p-V(0.,0.,r.Z),V(0.,0.,-1.),Tono(color,.75));
    for(int i=1;i<h;i++){
        const double t=Pi*(double(i)/h-.5);
        const int b=m.V.Num();
        for(int j=0;j<l;j++){
            const double a=2.*Pi*j/l;const V n(Cos(a)*Cos(t),Sin(a)*Cos(t),Sin(t));
            m.Vertice(p+n*r,Normal(V(n.X/r.X,n.Y/r.Y,n.Z/r.Z)),Tono(color,.9+.17*n.Z+.06*n.Y));
        }
        if(i>1)Unir(m,b-l,b,l);
        else for(int j=0;j<l;j++)Cara(m,sur,b+j,b+(j+1)%l);
    }
    const int norte=m.V.Num();
    m.Vertice(p+V(0.,0.,r.Z),V(0.,0.,1.),Tono(color,1.1));
    for(int j=0;j<l;j++)Cara(m,norte,norte-l+j,norte-l+(j+1)%l);
}
static Cam Viaje(const Cam& a,const Cam& b,double u){
    if(u<=0.)return a;
    if(u>=1.)return b;
    if(b.Alto>a.Alto)return Viaje(b,a,1.-u);
    const double h=a.Alto*FMath::Pow(b.Alto/a.Alto,u);
    return {b.Punto+(a.Punto-b.Punto)*((1.-u)*h/a.Alto),h,
        a.Giro+u*FMath::FindDeltaAngleDegrees(a.Giro,b.Giro),FMath::Lerp(a.Elev,b.Elev,u)};
}
static V EjeDeLaFibra(double x){
    return V(x,5.55+.104*Sin(.58*x-1.77),-1.77+.138*Sin(.36*x+5.55));
}
static bool FibraElegida(const M& m,const TArray<V>& origen,int i){
    if(m.C[i].A!=228)return false;
    const V q=origen[i];
    if(q.X<7.999998||q.X>10.000002)return false;
    const double d2=(q-EjeDeLaFibra(q.X)).SizeSquared();
    return d2>.54&&d2<.62;
}
// Conservar las copias en reposo y las normales interpoladas. Se abre la
// superficie de la misma miofibrilla que dibujó el capítulo anterior. La sección
// sustituye sólo triángulos de la cara que mira al observador.
static void Ventana(M& m,TArray<V>& origen,double apertura){
    if(apertura<=.00001||origen.Num()!=m.V.Num())return;
    const double corte=1.-.813*apertura;
    auto punto=[&](int i,int j,double u){
        const V p=Mezcla(m.V[i],m.V[j],u);
        const V n=Normal(Mezcla(m.N[i],m.N[j],u));
        C c;
        c.R=Canal(m.C[i].R*(1.-u)+m.C[j].R*u);c.G=Canal(m.C[i].G*(1.-u)+m.C[j].G*u);
        c.B=Canal(m.C[i].B*(1.-u)+m.C[j].B*u);c.A=228;
        int k=m.V.Num();
        origen.Add(Mezcla(origen[i],origen[j],u));m.Vertice(p,n,c);
        return k;
    };
    // Atenuar el dibujo de los discos en el reverso para que no parezcan Z adicionales.
    const int originales=m.V.Num();
    for(int i=0;i<originales;i++)if(FibraElegida(m,origen,i)&&m.N[i].Y<.18){
        const C fondo=Color(0xA07679,.94+.16*m.N[i].Z);
        const double k=.74*apertura;
        C& c=m.C[i];c.R=Canal(k*fondo.R+(1.-k)*c.R);
        c.G=Canal(k*fondo.G+(1.-k)*c.G);c.B=Canal(k*fondo.B+(1.-k)*c.B);
    }
    const int cantidad=m.I.Num();
    int escritura=0;
    for(int k=0;k<cantidad;k+=3){
        const int t[]={m.I[k],m.I[k+1],m.I[k+2]};
        if(!FibraElegida(m,origen,t[0])||!FibraElegida(m,origen,t[1])||!FibraElegida(m,origen,t[2])){
            for(const int i:t)m.I[escritura++]=i;
            continue;
        }
        int pol[6],n=0;
        for(int a=0;a<3;++a){
            const int i=t[a],j=t[(a+1)%3];
            const double d=m.N[i].Y-corte,u=m.N[j].Y-corte;
            if(d<=0.)pol[n++]=i;
            if((d>0.)!=(u>0.))pol[n++]=punto(i,j,d/(d-u));
        }
        if(n>=3)for(int j=0;j<3;j++)m.I[escritura++]=pol[j];
        if(n==4){m.I.Add(pol[0]);m.I.Add(pol[2]);m.I.Add(pol[3]);}
    }
    for(int k=cantidad;k<m.I.Num();k++)m.I[escritura++]=m.I[k];
    m.I.SetNum(escritura,EAllowShrinking::No);
}
struct FSarcomero {
    double Izq,Der,Centro,Y,Z,Transversal;
    V Nivel;
    FSarcomero(double reloj,int estado){
        const double t=reloj*.33;
        const V p=Ca::Deformar(EjeDeLaFibra(9.),t,estado,true);
        Izq=Ca::Deformar(V(8.,0.,0.),t,estado,true).X;
        Der=Ca::Deformar(V(10.,0.,0.),t,estado,true).X;
        Centro=.5*(Izq+Der);
        Transversal=1./FMath::Sqrt(Ca::Escala(t,estado,9.));
        // Sección longitudinal en la cara anterior. Se distingue la cabeza
        // del motor por debajo del filamento fino anclado a la Z izquierda.
        Y=p.Y+.314*Transversal;Z=p.Z;
        Nivel=V(Izq+.531,Y,Z);
    }
    V P(double x,double dy,double dz)const{return V(x,Y+dy,Z+dz);}
};


// Sección de una red hexagonal, con planos de miosina a 72 nm de distancia
// vertical en la imagen de corte, escalonados 36 nm y 20,78 nm en profundidad.
// Una pareja destacada se conserva al bajar a la escala de las proteínas.
static void Filamentos(M& m,const FSarcomero& a,double h,double luz,double t){
    const bool lejos=h>.24,medio=h>.12;
    const int filas=FMath::Clamp(int(h/.108)+2,2,9);
    const double v=.024;
    const double x=a.Nivel.X;
    const int l=lejos?6:10;
    const double solape=FMath::Clamp(.99-(a.Der-a.Izq)*.5,.0,.17);
    // La longitud de la banda A no depende de la distancia entre las líneas Z.
    const double p=a.Centro-.78,q=a.Centro+.78;
    for(int plano=0;plano<3;plano++)for(int k=-filas;k<=filas;k++){
        const double z=k*.072+(plano==1?.036:0.);
        if(FMath::Abs(z-.024)>.549)continue;
        // Sección óptica progresiva. En el detalle del motor salen del
        // plano de lectura las capas de filamentos situadas detrás.
        const double seccion=plano?S(.083,.173,h):1.;
        if(seccion<.003)continue;
        const double y=-plano*.02078461;
        const bool especial=k==0&&!plano;
        const double alfa=(plano==0?1.:plano==1?.61:.49)*(especial?1.19:.89-.23*luz);
        const C miel=Color(especial?0xFF965C:0xF3A072,alfa),cian=Color(especial?0x63F5D9:0x76CFD1,alfa);
        const double cz=z-v;
        Cilindro(m,a.P(p,y,cz),a.P(q,y,cz),.0073*seccion,miel,l);
        if(!especial||lejos){
            Cilindro(m,a.P(a.Izq,y,z),a.P(a.Izq+.99,y,z),.0042*seccion,cian,l);
        }else{
            // El esquema se afina dentro de los extremos de la doble hélice.
            Cilindro(m,a.P(a.Izq,y,z),a.P(x-.057,y,z),.0042,cian,l);
            Cilindro(m,a.P(x-.057,y,z),a.P(x-.045,y,z),.0042,cian,l,.00127);
            Cilindro(m,a.P(x+.045,y,z),a.P(x+.057,y,z),.00127,cian,l,.0042);
            Cilindro(m,a.P(x+.057,y,z),a.P(a.Izq+.99,y,z),.0042,cian,l);
        }
        Cilindro(m,a.P(a.Der-.99,y,cz-v),a.P(a.Der,y,cz-v),.0042*seccion,cian,l);
        if(plano!=0)continue;
        if(medio){
            const C elastico=Color(0xD5A48E,alfa*.72);
            Cilindro(m,a.P(a.Izq,y,cz),a.P(p,y,cz),.00184,elastico,4);
            Cilindro(m,a.P(q,y,cz),a.P(a.Der,y,cz),.00184,elastico,4);
            if(k<filas&&z+.063<.584){
                Cilindro(m,a.P(a.Centro,y,cz),a.P(a.Centro,y,cz+.072),.00235,Color(0xD9A089,alfa),5);
                // Estructura de sostén en Z, en el mismo corte.
                for(int s=0;s<2;s++){
                    const double xb=s?a.Der:a.Izq;
                    const C color=Color(0xE5BC8D,alfa);
                    Cilindro(m,a.P(xb-.011,y,z),a.P(xb+.011,y,z+.063),.0029,color,5);
                    Cilindro(m,a.P(xb+.011,y,z),a.P(xb-.011,y,z+.063),.0029,color,5);
                }
            }
        }
        // Selección de cabezas sobre la cara de corte. En cada dirección se
        // representa una de las coronas del período de 42,9 nm para no ocultar
        // el recorrido de la actina. La región central queda sin cabezas.
        for(int s=-1;s<=1;s+=2)for(int j=0;j<17;j++){
            const double d=.079+j*.0429+.0027*(k%3);
            if(d>.771)continue;
            const double xp=a.Centro+s*d;
            if(luz>.2&&FMath::Abs(xp-x)>1.6*h+.056)continue;
            if(especial&&s<0&&!lejos&&FMath::Abs(xp-x)<.033)continue;
            const double desfase=.5+.5*Cos(t*3.1+1.306*j+.738*k);
            const double altura=FMath::Min(.0192,.0121+.0023*desfase+solape*.062);
            const V inicio=a.P(xp,y+.001,cz-s*.0056);
            const V fin=a.P(xp+s*(.007+.004*desfase),y+.001,cz-s*altura);
            const bool resolver=h<.82&&FMath::Abs(xp-x)<1.3*h+.046;
            Cilindro(m,inicio,fin,resolver?.00135:.00213,Color(0xFFC67D,alfa),resolver?7:5,resolver?.00212:.00353);
            if(resolver){
                Esfera(m,Mezcla(inicio,fin,.48),V(.00258,.0023,.00246),Color(0xF9BE7D,alfa),6);
                Esfera(m,fin,V(.00448,.00321,.00396),Color(0xFE9664,alfa),8);
            }
        }
    }
    if(medio){
        for(int s=-1;s<=1;s+=2){
            const double xa=s<0?a.Izq:a.Der;
            const V p0=a.P(xa,-.011,-.579),p1=a.P(xa,-.011,.579);
            Cilindro(m,p0,p1,.025,Color(0x713847),10);
            // El relieve pálido continúa por ambos lados del disco oscuro.
            for(int g=-1;g<=1;g+=2)Cilindro(m,p0+V(.028*g,.003,0.),p1+V(.028*g,.003,0.),.0052,Color(0xD98962),6);
        }
        const C banda=Color(0x643A41,.71);
        Cilindro(m,a.P(a.Centro,-.062,-.567),a.P(a.Centro,-.062,.567),.021,banda,8);
    }
}
static V Leerp(const int16* p){return V(p[0],p[1],p[2])*.002;}
static V Leern(const int16* p){return V(p[0],p[1],p[2])/30000.;}
static V Rota(const int16* r,V p){
    return (V(r[0],r[1],r[2])*p.X+V(r[3],r[4],r[5])*p.Y+V(r[6],r[7],r[8])*p.Z)/30000.;
}
static void Indices(M& m,int base,const uint16* f,int n){
    for(int j=0;j<n;j+=3)m.Cara(base+f[j],base+f[j+1],base+f[j+2]);
}
// Extensión visual del tramo medido. El paso se ajustó sobre los pares
// vecinos de 6KN8. Conservar el registro original en los 15 protómeros.
static V Vuelta(V q,int n,bool punto){
    if(!n)return q;
    constexpr double c=.99436;
    const double s=.10604*n;
    return V(q.X+(punto?35.573*n:0.),c*q.Y-s*q.Z,s*q.Y+c*q.Z);
}
static void HazActina(M& m,V origen,double acceso,double unionF){
    using namespace PDB;
    for(int k0=-13;k0<28;k0++){
        const int vuelta=k0<0?-1:k0>=15?1:0;
        const int j=k0-vuelta*13;
        const int16* r=PDB::Actina+12*j;
        const V p=Leerp(r+9);
        const int base=m.V.Num();
        const C tinta=Color(k0%2?0x479FAC:0x54DFCF,1.03);
        for(int k=0;k<int(sizeof(ActV)/sizeof(int16));k+=6){
            const V v=Vuelta(p+Rota(r,Leerp(ActV+k)),vuelta,true);
            const V n=Vuelta(Rota(r,Leern(ActV+k+3)),vuelta,false);
            const double zona=FMath::Square((v.X+4.6)/3.28)+FMath::Square((v.Z+2.67)/1.61)+FMath::Square((v.Y-1.91)/2.58);
            const double foco=acceso*(1.-.58*unionF)*(1.-S(.1,1.2,zona));
            const C c=Tono(tinta,(.935+.14*n.Y+.09*n.Z)*(1.+1.12*foco));
            m.Vertice(origen+v*Nanometro,n,c);
        }
        Indices(m,base,ActI,int(sizeof(ActI)/sizeof(uint16)));
    }
}
// Posiciones entre dos o tres estados de la estructura. Un único juego de
// índices mantiene la correspondencia de la superficie durante la explicación.
template<int Estados,int Num,int Ni>
static void Forma(M& m,V origen,const int16 (&v)[Num],const uint16 (&f)[Ni],double etapa,C tono){
    static_assert(Num%(6*Estados)==0&&Ni%3==0);
    const int base=m.V.Num();
    const int j=Estados==3&&etapa>=1.?1:0;
    const double u=FMath::Clamp(etapa-j,0.,1.);
    for(int k=0;k<Num;k+=6*Estados){
        const int16* z=v+k+6*j;
        const V p=Mezcla(Leerp(z),Leerp(z+6),u);
        const V n=Normal(Mezcla(Leern(z+3),Leern(z+9),u));
        m.Vertice(origen+p*Nanometro,n,Tono(tono,.90+.16*n.Y+.11*n.Z));
    }
    Indices(m,base,f,Ni);
}
template<int Estados,int N>
static V Traza(const int16 (&r)[N],int i,double etapa){
    static_assert(N%(3*Estados)==0);
    const int estado=Estados==3&&etapa>=1.?1:0;
    const int k=i*3*Estados+3*estado;
    return Mezcla(Leerp(r+k),Leerp(r+k+3),FMath::Clamp(etapa-estado,0.,1.));
}
// La línea central se filtra en una ventana de 5 Cα contiguos para dejar
// legible la superhélice de tropomiosina. Los huecos de cadena se mantienen.
template<int Estados,int N>
static V Punto(const int16 (&r)[N],int i,double etapa){
    constexpr int num=N/(Estados*3);
    i=FMath::Clamp(i,0,num-1);
    const auto pos=[&](int k){return Traza<Estados>(r,FMath::Clamp(k,0,num-1),etapa);};
    return (pos(i-2)+4.*pos(i-1)+6.*pos(i)+4.*pos(i+1)+pos(i+2))*(1./16.);
}
// Una unidad reguladora equivale a siete protómeros en una de las dos
// hebras. La extensión de contexto sigue catorce pasos de la hélice medida.
static V UnidadReguladora(V p,int dir){
    if(!dir)return p;
    constexpr double c=-.98971;
    const double s=.14309*dir;
    return V(p.X+38.34*dir,c*p.Y-s*p.Z,s*p.Y+c*p.Z);
}
template<int Estados,int N>
static void Cordon(M& m,V origen,const int16 (&r)[N],double etapa,double radio,C tinta,int salto=2,int l=7,int dir=0){
    constexpr int num=N/(Estados*3);
    V u(0.,0.,1.);
    int ant=-1;
    for(int i=0;i<num;i=FMath::Min(num-1,i+salto)){
        const V p=UnidadReguladora(Punto<Estados>(r,i,etapa),dir);
        const V t=Normal(UnidadReguladora(Punto<Estados>(r,i+1,etapa),dir)-UnidadReguladora(Punto<Estados>(r,i-1,etapa),dir));
        if(FMath::Abs(t|u)>.93)u=FMath::Abs(t.Y)>.7?V(1.,0.,0.):V(0.,1.,0.);
        u=Normal(u-t*(t|u));
        const V v=t^u;
        const int b=m.V.Num();
        Aro(m,origen+p*Nanometro,u,v,radio*Nanometro,Tono(tinta,.94+.052*Cos(.57*i)),l);
        if(ant>=0)Unir(m,ant,b,l);
        ant=b;
        if(i+1==num)break;
    }
}

template<int N>
static void Tropomiosina(M& m,V origen,const int16 (&r)[N],double etapa,double radio,C tinta,int l){
    Cordon<3>(m,origen,r,etapa,radio,tinta,2,l);
    constexpr int fin=N/9-1;
    for(int dir=-1;dir<=1;dir+=2){
        Cordon<3>(m,origen,r,etapa,radio,tinta,3,6,dir);
        // Enlace gráfico entre unidades, fuera de la zona de estudio.
        const V a=Punto<3>(r,dir<0?fin:0,etapa);
        const V b=UnidadReguladora(Punto<3>(r,dir<0?0:fin,etapa),dir);
        Cilindro(m,origen+a*Nanometro,origen+b*Nanometro,radio*Nanometro,tinta,7);
    }
}
static V MgATP(M& m,V p,double llegada){
    // La traslación hacia la cavidad es una indicación de unión. La forma y
    // los enlaces internos se mantienen con las coordenadas del cristal 1FMW.
    const V trans=V(6.52,4.2,-4.17)*(1.-llegada);
    const V origen=p+trans*Nanometro;
    constexpr int n=int(sizeof(PDB::MgATP)/sizeof(int16))/4;
    constexpr uint32 tintes[]={0xB1BDCF,0x467CE9,0xFF5252,0xFFD536,0x89EF8C};
    constexpr double radio[]={.117,.118,.122,.155,.188};
    static_assert(n==32);
    V pos[n];
    for(int i=0;i<n;i++){
        const int16* a=PDB::MgATP+4*i;
        const int el=a[3];
        pos[i]=origen+Leerp(a)*Nanometro;
        Esfera(m,pos[i],V(radio[el]*Nanometro),Color(tintes[el],1.32),10);
    }
    for(int j=0;j<int(sizeof(PDB::Lazos)/sizeof(int16));j+=2)
        Cilindro(m,pos[PDB::Lazos[j]],pos[PDB::Lazos[j+1]],.054*Nanometro,Color(0xDECAB9),7);
    return origen+V(-4.995,3.063,-7.312)*Nanometro;
}
struct FActividad {
    // Registros y palanca en el marco del filamento fino. Las abscisas de las
    // tres conformaciones proceden de la misma región de la palanca. Su
    // diferencia distribuye el recorrido para que el apoyo permanezca estable.
    double CaTn=0.,Acople=0.,Paso=0.,ATP=0.,Libre=0.;
    bool Regulacion=false;
    V Act=V::ZeroVector,Motor=V::ZeroVector;
    FActividad(const FSarcomero& a,double f,bool regulacion):Regulacion(regulacion){
        if(Regulacion){
            CaTn=S(12.29,12.85,f);
            Acople=S(13.17,13.84,f);
            Libre=1.-Acople;
        }else{
            CaTn=1.;
            const double llegada=S(8.64,8.79,f);
            const double suelta=S(9.183,9.319,f);
            Acople=llegada*(1.-suelta);
            Libre=1.-llegada+suelta;
            Paso=S(8.775,8.974,f)+S(8.98,9.082,f);
            ATP=S(8.997,9.182,f);
        }
        const double x0=Punto<3>(PDB::Palanca,31,0.).X;
        const double dx=x0-Punto<3>(PDB::Palanca,31,Paso).X;
        // La vista está ligada al tramo escogido de la actina. Un solo
        // golpe de fuerza se ve ampliado y con reloj propio, sin sumar otra
        // contracción a la anchura calculada del sarcómero.
        Act=a.Nivel+V((dx-2.8)*Nanometro,0.,0.);
        Motor=Act+V(-.75,.33,-4.128)*(Libre*Nanometro);
    }
};
static void Complejo(E& e,const FSarcomero& a,double f,double h,double luz,bool regulacion){
    auto& m=e.Piel[e.Capa];
    const FActividad u(a,f,regulacion);
    const double estado=u.CaTn+u.Acople;
    const V act=u.Act,centro=u.Motor;
    HazActina(m,act,u.CaTn,u.Acople);
    // Las dos hebras de tropomiosina son pares de cadenas en hélice.
    Tropomiosina(m,act,PDB::TmP,estado,.384,Color(TM),8);
    Tropomiosina(m,act,PDB::TmQ,estado,.363,Color(0xF5B358),8);
    Tropomiosina(m,act,PDB::TmW,estado,.371,Color(0xD18B4E,.9),7);
    Tropomiosina(m,act,PDB::TmX,estado,.364,Color(0xEEB264,.93),7);
    Cordon<2>(m,act,PDB::TroI0,u.CaTn,.322,Color(0xC682BA),2,7);
    Cordon<2>(m,act,PDB::TroT0,u.CaTn,.379,Color(0xAE86B4),2,7);
    Cordon<2>(m,act,PDB::TroT1,u.CaTn,.379,Color(0xAE86B4),2,7);
    Cordon<2>(m,act,PDB::TroBI0,u.CaTn,.314,Color(0x89547D),2,6);
    Cordon<2>(m,act,PDB::TroBT0,u.CaTn,.35,Color(0x916795),2,6);
    Cordon<2>(m,act,PDB::TroBT1,u.CaTn,.35,Color(0x916795),2,6);
    Forma<2>(m,act,PDB::TroV,PDB::TroI,u.CaTn,Color(TC,1.06+.165*u.CaTn));
    Forma<2>(m,act,PDB::TroBV,PDB::TroBI,u.CaTn,Color(0xBF95D2,.89));
    Forma<3>(m,centro,PDB::MotorV,PDB::MotorI,u.Paso,Color(0xEF835D,.91+.12*u.Acople));
    Forma<3>(m,centro,PDB::LigeraV,PDB::LigeraI,u.Paso,Color(0xEFB171));
    Cordon<3>(m,centro,PDB::Palanca,u.Paso,.502,Color(0xFFD69D),1,10);
    const V palanca=centro+Punto<3>(PDB::Palanca,31,u.Paso)*Nanometro;
    const V ancla=a.Nivel+V(1.68,0.,-18.)*Nanometro;
    Cilindro(m,palanca,ancla,.00069,Color(0xDF9B69),9,.00123);
    // El ion regulador se ancla al sitio II de 1J1E. El aumento de su
    // radio permite verlo. Se etiqueta de modo distinto de la estructura.
    const double entra=regulacion?S(11.84,12.285,f):1.;
    const V sitio=act+Traza<2>(PDB::Calcio,0,u.CaTn)*Nanometro;
    const V ion=sitio+V(5.83,2.619,-4.74)*((1.-entra)*Nanometro);
    Esfera(m,ion,V((regulacion?.494:.347)*Nanometro),Color(Cal,1.2),14);
    V atp=V::ZeroVector;
    if(!regulacion&&f>8.966)atp=MgATP(m,centro,u.ATP);
    if(luz<.65||h>.073)return;
    e.Rotulos.Reset();
    const V pAct=act+(regulacion?V(-6.56,1.89,.77):V(-7.47,2.34,-1.6))*Nanometro;
    const V pMio=centro+V(-6.1,4.01,-5.816)*Nanometro;
    if(regulacion){
        const V cordon=act+Punto<3>(PDB::TmP,197,estado)*Nanometro;
        e.Rotulo(pAct,TEXT("Actina"),-1,2.,Fino);
        e.Rotulo(cordon,TEXT("Tropomiosina"),-1,.7,TM);
        e.Rotulo(pMio,TEXT("Miosina"),-1,-2.,Grueso);
        e.Rotulo(sitio+V(-2.51,.12,.51)*Nanometro,TEXT("Troponina C"),1,-.1,TC);
        if(f<13.09)e.Rotulo(ion,TEXT("Ca²⁺  ·  esquema"),1,-2.,Cal);
        else e.Rotulo(act+V(-3.89,1.55,-3.27)*Nanometro,TEXT("Sitio de unión"),1,1.75,Fino);
    }else{
        e.Rotulo(pAct,TEXT("Actina"),-1,2.,Fino);
        e.Rotulo(pMio,TEXT("Miosina"),-1,-1.,Grueso);
        if(f<=8.966)e.Rotulo(palanca,TEXT("Palanca"),1,-2.,0xFDCE97);
        else e.Rotulo(atp,TEXT("ATP  ·  esquema"),1,-2.,TM);
        if(f>9.18&&h<.039)e.Rotulo(act+V(-3.89,1.55,-3.27)*Nanometro,TEXT("Sitio de unión"),1,2.,Fino);
    }
}
static void Orientar(E& e,const FSarcomero& a,double f,double inicio,double h,bool reg){
    const double s=a.Transversal;
    const double alto=FMath::Lerp(.699,.032,inicio)*s;
    const V izquierda=a.P(a.Izq,alto-.27*s,0.);
    const V derecha=a.P(a.Der,alto-.27*s,0.);
    const V medio=a.P(a.Centro,alto-.24*s,-.18*s);
    if(!reg&&h>1.725){
        e.Rotulo(izquierda,TEXT("Línea Z izquierda"),-1,1.,0xE9DE9D);
        e.Rotulo(derecha,TEXT("Línea Z derecha"),1,-2.,0xE9DE9D);
        if(f<7.92||f>9.43)e.Rotulo(medio,TEXT("Sarcómero"),1,2.8,0xFABC83);
    }
    if(reg||((f>7.804||h<1.725)&&f<9.463)){
        const double k=FMath::Min(.228,.21*h);
        e.Rotulo(a.Nivel+V(-k,.004,0.),TEXT("Actina"),-1,1.8,Fino);
        e.Rotulo(a.Nivel+V(k,.006,-.024),TEXT("Miosina"),1,-.84,Grueso);
    }
}
static Cam Enfoque(const FSarcomero& a,double f,double t,int estado,bool reg,double& abrir){
    if(reg){
        abrir=1.;
        const Cam ref={a.P(a.Centro,0.,0.),1.951,-91.,3.3};
        const Cam nivel={a.Nivel+V(.0,.0012,-.002619),.029,-91.,-2.};
        const Cam tn={a.Nivel+V(-.00232,.0013,-.00333),.0234,-87.4,-4.8};
        const Cam puente={a.Nivel+V(-.004,.0007,-.00458),.0258,-89.,-3.2};
        if(f<11.943)return Viaje(ref,nivel,S(11.045,11.933,f));
        if(f<12.827)return Viaje(nivel,tn,S(11.945,12.318,f));
        return Viaje(tn,puente,S(12.826,13.48,f));
    }
    const Cam fibras={V(9.,6.13,-1.64),13.,-99.,6.};
    const Cam anterior={V(8.95,6.3,-1.72),6.15,-89.,5.};
    Cam base=Viaje(fibras,anterior,S(4.84,5.81,f));
    base.Punto=Ca::Deformar(base.Punto,t*.33,estado);
    const Cam detalle={a.P(a.Centro,.079,0.),2.064,-95.,4.6};
    const Cam nivel={a.Nivel+V(-.005,.00027,-.004391),.0295,-94.,1.48};
    const Cam motor={a.Nivel+V(-.0016,.0012,-.00666),.0184,-88.,1.3};
    abrir=S(6.072,6.93,f)*(1.-S(9.511,9.616,f));
    if(f<7.85)return Viaje(base,detalle,S(5.67,6.61,f));
    if(f<8.814)return Viaje(detalle,nivel,S(8.097,8.802,f));
    if(f<9.292)return Viaje(nivel,motor,S(8.867,9.141,f));
    if(f<9.537)return Viaje(motor,detalle,S(9.292,9.537,f));
    return Viaje(detalle,base,S(9.537,9.62,f));
}
}
bool Escena(FAstraDibujo& e,FAstraLibroFocal::FDestino& cam,int tema,double frase,double reloj,int estado,TArray<FVector>* reposo){
    using namespace Local;
    const bool reg=tema==29;
    if(!FMath::IsFinite(frase)||!FMath::IsFinite(reloj))return false;
    if(!(tema==27&&frase>=5.&&frase<9.62)&&!(reg&&frase>=11.&&frase<14.))return false;
    if(e.Capa<0||e.Capa>1||!e.Piel[e.Capa].V.IsEmpty()||!e.Rotulos.IsEmpty()||(reposo&&!reposo->IsEmpty()))return false;
    const FSarcomero s(reloj,estado);
    double abrir=0.;
    cam=Enfoque(s,frase,reloj,estado,reg,abrir);
    auto& m=e.Piel[e.Capa];
    const double alto=cam.Alto;
    if(alto>.157){
        TArray<FVector> propio;
        auto& copia=reposo?*reposo:propio;
        Ca::Construir(e,reloj*.33,0,1.2,.0001,estado,&copia);
        e.Rotulos.Reset();
        Ventana(m,copia,abrir);
    }
    const double luz=1.-S(.155,.687,alto);
    Orientar(e,s,frase,abrir,alto,reg);
    if(abrir>.00001){
        Filamentos(m,s,alto,luz,reloj);
        if(alto<=.24)Complejo(e,s,frase,alto,luz,reg);
    }
    return true;
}
bool Escena(FAstraDibujo& e,FAstraLibroFocal::FDestino& cam,int tema,double frase,double reloj,int estado){
    return Escena(e,cam,tema,frase,reloj,estado,nullptr);
}
}
