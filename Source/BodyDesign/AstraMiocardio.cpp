#include "AstraMiocardio.h"
#include "AstraCanalCardiaco.h"
#include "AstraCorazonCorte.h"

namespace AstraMiocardio {
namespace Local {
using M=FAstraPiel;
using C=FColor;
using V=FVector;
using Cam=FAstraLibroFocal::FDestino;
static constexpr double Pi=3.14159265359;
static double Sin(double x){return FMath::Sin(x);}
static double Cos(double x){return FMath::Cos(x);}
static double S(double a,double b,double v){return FMath::SmoothStep(a,b,v);}
static C Color(uint32 rgb,double luz=1.){
    const FLinearColor tono=AstraColor(rgb)*float(luz);
    const auto z=tono.ToFColor(false);
    return C(z.R,z.G,z.B,255);
}
static void Cara(M& m,int a,int b,int c){
    const V n=((m.V[b]-m.V[a])^(m.V[c]-m.V[a]));
    if((n|(m.N[a]+m.N[b]+m.N[c]))>0.)m.Cara(a,b,c);else m.Cara(a,c,b);
}
static void Unir(M& m,int a,int b,int pasos,bool cerrar){
    for(int i=0;i<pasos;++i){
        const int j=cerrar?(i+1)%pasos:i+1;
        Cara(m,a+i,b+i,b+j);Cara(m,a+i,b+j,a+j);
    }
}
// Las hileras siguen una curvatura común. Se ramifican en los márgenes de la muestra.
// Las fibras junto al disco central comparten sus dos extremos con el modelo contráctil.
static V Eje(int fila,int piso,double x){
    const double a=fila*17.79+piso*4.3;
    const double lejos=S(37.,153.,FMath::Abs(x));
    const double peso=fila||piso?1.:S(43.,114.,FMath::Abs(x));
    const double z=fila*22.37+piso*10.7;
    const double abanico=(.17*x+7.3*Sin(x*.026+z*.012)+3.44*Sin(x*.033-z*.037))*lejos;
    const double curva=(1.64*Cos(.04*x+a)+.521*Sin(.133*x-fila))*peso;
    const double cita=FMath::Abs(z);
    const double ajuste=FMath::Min(1.,cita/84.);
    const double onda=ajuste*(9.87*Sin(.013*x+z*.027)+2.42*Sin(.042*x-z*.018));
    return V(x,-piso*19.31+peso*(2.51*Sin(a+.038*x)+1.95*Cos(fila+.056*x))-cita*.051+
        4.8*Sin(.033*z+.0152*x)*ajuste,
        z+abanico+curva+onda+ajuste*.051*x*Sin(z*.019));
}
// Forma cilíndrica irregular, surcos en Z y discos escalonados.
// En el centro queda exactamente el hueco ocupado por el miocito del módulo CaV1.2.
static void Miocito(M& m,int f,int p,int j){
    const bool central=!f&&!p;
    if(central&&j==0)return;
    const double a=f*2.424+j*3.9971+p*6.32;
    auto borde=[&](int i){
        if(central&&(i==0||i==1))return i*80.-40.;
        return (i-.5)*87.+31.4*Sin(f*4.181+p*3.)+17.7*Cos(f*2.424+p*6.32+5.87*i);
    };
    double x0=borde(j),x1=borde(j+1);
    const bool detalle=FMath::Abs(f)<=3&&FMath::Abs(j)<=1&&!p;
    const bool medio=FMath::Abs(f)<=6&&FMath::Abs(j)<=2;
    const int lados=detalle?14:medio?10:6;
    const int tramos=detalle?int(x1-x0)*2:medio?19:7;
    const double k=(p?.33:central?.77:.69)*(.85+.131*Cos(a)+.058*Sin(f));
    const double radio=8.65+.852*Cos(a);
    int ant=-1;
    for(int i=0;i<=tramos;i++){
        const double u=double(i)/tramos;
        const double x=FMath::Lerp(x0,x1,u);
        const V eje=Eje(f,p,x);
        const double peso=Sin(Pi*u);
        const double z=detalle?FMath::Pow(FMath::Max(0.,Cos(x*Pi+a)),4.):0.;
        const int base=m.V.Num();
        for(int l=0;l<lados;l++){
            const double g=2.*Pi*l/lados;
            const double feston=u<.5?j:j+1.;
            const double escalon=.651*Sin(g*3.+feston+f)+.421*Sin(g*5.+feston*.54);
            const double r=radio+.31*peso-.72*(1.-S(0.,.14,peso))+.34*Sin(3.*g+x*.22+a)+.33*Sin(4.*g-x*.094)-.156*z;
            const double ax=peso<.21?(u<.5?-1.:1.)*(1.-S(.0,.21,peso)):.0;
            const V n(.42*ax+.13*z*Sin(Pi*x+a),Cos(g),Sin(g));
            const V v=eje+V(escalon*(1.-S(0.,.22,peso)),r*n.Y,r*n.Z*(1.+.048*Sin(x*.21+g)));
            double luz=(.92+.257*n.Y+.099*n.Z-.381*z+.066*Sin(g*13.+.29*x+a))*(.35+.65*S(0.,.22,peso));
            m.Vertice(v,n.GetSafeNormal(),Color(i==0||i==tramos?0x6F3441:0xC35C50,k*luz));
        }
        if(ant>=0)Unir(m,ant,base,lados,true);
        ant=base;
    }
}
// Capilar paralelo a las fibras. Se retira parte de la cara anterior para ver el paso de eritrocitos.
static V Capilar(double x,double j=0.){
    const V a=Eje(int(j),0,x),b=Eje(int(j)+1,0,x);
    const double d=j==0.?0.:1.;
    const double u=.509+.031*Sin(.058*x+1.34*j)+d*.054*Cos(.043*x-1.57*j);
    V v=FMath::Lerp(a,b,u);
    const double s=S(47.,122.,FMath::Abs(x));
    v.Y=FMath::Lerp(7.66+.48*Cos(.152*x+1.861*j),v.Y+.76+3.17*Sin(.053*x+j),d*.76+s*(1.-.76*d));
    v.Z+=.514+.093*Cos(.093*x+j);
    return v;
}
static void Vasos(M& m){
    for(int j=-5;j<=5;++j){
        if(j==-4||j==-1||j==2||j==4)continue;
        const bool centro=j==0;
        const int lados=centro?21:9;
        const double alfa=centro?.92:.49;
        for(int interior=0;interior<(centro?2:1);++interior){
            int ant=-1;
            for(int h=0;h<=196;++h){
                const double x=-274.4+h*2.8;
                const V eje=Capilar(x,j);
                const double corte=centro?1.106*(1.-S(36.,55.,FMath::Abs(x+1.))):0.;
                const int base=m.V.Num();
                for(int i=0;i<=lados;i++){
                    double g=corte+(Pi*2.-2.*corte)*i/lados;
                    const V n(0.,Cos(g),Sin(g));
                    double rad=(interior?3.38:3.75)+.025*Sin(x*.61+g*3.)+.052*Cos(x*.21+g*2.);
                    C tono=Color(interior?0xA23E39:0xD58475,alfa*(.83+.245*n.Z+.16*Sin(.13*x+g)));
                    if(centro&&(!i||i==lados))tono=Color(0xE5AD86,alfa);
                    m.Vertice(eje+rad*n,interior?-n:n,tono);
                }
                if(ant>=0)Unir(m,ant,base,lados,false);
                ant=base;
            }
        }
    }
}
static void Andamiaje(M& m){
    // Fibras de sostén en la matriz. Rodean la pared externa del vaso.
    // La zona que se retira para mostrar los eritrocitos queda libre de fibras superpuestas.
    for(int i=-7;i<=6;++i)for(int h=0;h<5;h++){
        const double a=.812*i+2.602*h;
        const double r=.076+.025*h;
        int ant=-1;
        for(int l=0;l<=156;++l){
            double x=-234.+3.*l;
            const auto d=Capilar(x,i);
            double arco=(h%2==0?1.46:-1.52)+.31*Cos(.073*x+a)+.21*Sin(.161*x+a);
            if(i==0&&arco<0.)arco+=-.33;
            const double rd=4.11+.43*Sin(x*.18+a)+.115*h;
            const V p=d+V(0.,rd*Cos(arco),rd*Sin(arco));
            int b=m.V.Num();
            for(int k=0;k<4;++k){
                double g=k*Pi*.5+.023*x;
                const V n(0.,Cos(g),Sin(g));
                m.Vertice(p+n*r,n,Color(0xECC49F,.322+.196*Sin(a+x*.12)));
            }
            if(ant>=0)Unir(m,ant,b,4,true);
            ant=b;
        }
    }
}
// Ramas laterales que se reúnen con las células adyacentes. Los dos extremos
// se introducen en los relieves de las células colindantes, no flotan en el corte.
static void Ramas(M& m){
    for(int f=-11;f<=10;f++)for(int h=-3;h<=3;h++){
        const double a=7.41*f+3.552*h;
        if(!h&&FMath::Abs(f)<=1)continue;
        if(Cos(a)>.44)continue;
        const double x0=84.*h+19.*Sin(a*.572),largo=32.+11.*Cos(a);
        const double signo=Sin(a)>0.?1.:-1.;
        const int n=FMath::Abs(f)<4?34:11;
        for(int i=0;i<=n;i++){
            const double t=double(i)/n;
            const double x=x0+signo*(t-.52)*largo;
            const double u=S(0.,1.,t);
            const V p=FMath::Lerp(Eje(f,0,x),Eje(f+1,0,x),u)+V(0.,2.3*Sin(Pi*t)+.516*Sin(6.*t+a),.43*Cos(8.*t+a));
            const int b=m.V.Num();
            const double r=(6.67-1.21*Sin(Pi*t))*(1.+.062*Sin(x*1.93));
            for(int k=0;k<8;k++){
                const double q=Pi*k*.25;
                const V normal=V(-.777*Sin(Pi*t)*Sin(q)*signo,Cos(q),Sin(q)).GetSafeNormal();
                const C tono=Color(0xAF504A,.55-.181*S(.39,.46,t)*(1.-S(.46,.53,t)));
                m.Vertice(p+normal*r,normal,tono);
            }
            if(i>0)Unir(m,b-8,b,8,true);
        }
    }
}
static const M& Vecinos(){
    static const M capa=[](){
        M m;
        m.V.Reserve(96000);m.I.Reserve(540000);
        for(int p=0;p<=1;++p)for(int f=-13;f<=13;f++)for(int j=-5;j<=5;j++)Miocito(m,f,p,j);
        for(auto& c:m.C)c.A=229;
        const int cap=m.C.Num();
        Vasos(m);Andamiaje(m);
        for(int i=cap;i<m.C.Num();i++)m.C[i].A=230;
        const int ram=m.C.Num();
        Ramas(m);
        for(int i=ram;i<m.C.Num();i++)m.C[i].A=229;
        return m;
    }();
    return capa;
}
// Perfil bicóncavo de Evans y Fung en reposo. La compresión transversal se
// compensa en el eje largo para esta representación. El flujo y la flexión
// se ralentizan y no corresponden a una medición de la muestra óptica.
static void Hematie(M& m,double x,int i){
    constexpr int L=16,N=16;
    const double R=3.91,esc=2.981/R;
    const double tilt=.44+.21*Sin(.09*x+i*1.724);
    const double ct=Cos(tilt),st=Sin(tilt);
    const double giro=.28*Cos(i*2.43+x*.086);
    const double cg=Cos(giro),sg=Sin(giro);
    auto gira=[&](double u,double v,double w){
        const double h=st*u+ct*v;
        return V(ct*u-st*v,cg*h-sg*w,sg*h+cg*w);
    };
    const V d=(Capilar(x+.22)-Capilar(x-.22))/.44;
    const double cuenco=.087+.052*Sin(i*2.156+x*.114);
    const int base=m.V.Num();
    for(int k=0;k<=N;k++){
        const double a=.00022+(Pi-.00044)*k/N;
        const double r=Sin(a),c=Cos(a),z=r*r,f=.207+2.003*z-1.123*z*z;
        const double g=.5*R/(esc*esc);
        const double u=g*c*f+cuenco*R*z;
        const double du=g*(-r*f+2.*c*c*r*(2.003-2.246*z))+cuenco*R*2.*r*c;
        const double h=R*esc*r,dh=R*esc*c;
        for(int j=0;j<L;j++){
            double b=2.*Pi*j/L;
            V q=gira(u,h*Cos(b),h*Sin(b));
            V n=gira(dh,-du*Cos(b),-du*Sin(b));
            const V p=Capilar(x+q.X)+V(0.,q.Y,q.Z);
            n.X-=n.Y*d.Y+n.Z*d.Z;
            const double luz=(.65+.32*z+.066*Cos(5.*b+.6*i))*(.91-.18*S(-30.,39.,x));
            m.Vertice(p,n.GetSafeNormal(),Color(0xC92A22,luz));
        }
        if(k)Unir(m,base+(k-1)*L,base+k*L,L,true);
    }
}
static void Sangre(FAstraDibujo& e,double t,bool intercambio){
    for(int i=0;i<15;++i){
        const double x=FMath::Fmod(13.4*t+9.6*i+1.24*Cos(i*.91)+193.,144.)-72.;
        Hematie(e.Piel[e.Capa],x,i);
    }
    if(intercambio){
        for(int k=0;k<25;++k){
            const double z=FMath::Frac(.285*t+k*.613);
            const double x=11.51*Sin(k*8.761)+.73*Cos(t*3.517+k);
            const V a=Capilar(x);
            const double l=k%5?z:1.-z;
            const V p=a+V(.691*Cos(t*3.71+k),1.37+.47*Sin(t*3.771+k),-1.89-5.89*l+.52*Sin(t*4.9+2.*k));
            const double r=.188*(.34+Sin(Pi*z));
            e.Bola(p,V(r),0x7AEBE7,FRotator::ZeroRotator,6);
            e.Bola(p+V(1.5*r,0.,.25*r),V(r),0x4EC9D1,FRotator::ZeroRotator,6);
        }
    }
}
static void Red(FAstraDibujo& e,double t,double opacidad,bool capilar,int estado,TArray<V>& reposo){
    if(opacidad<=.001)return;
    auto& m=e.Piel[e.Capa];
    const auto& vecinos=Vecinos();
    const int base=m.V.Num();
    const double s=AstraCanalCardiaco::Escala(t*.33,estado);
    const V esc(s,1./FMath::Sqrt(s),1./FMath::Sqrt(s));
    m.V.Reserve(base+vecinos.V.Num());
    m.I.Reserve(m.I.Num()+vecinos.I.Num());
    if(base==reposo.Num())reposo.Append(vecinos.V);
    for(auto v:vecinos.V)m.V.Add(v*esc);
    m.N.Append(vecinos.N);
    if(opacidad>=.999)m.C.Append(vecinos.C);
    else for(auto q:vecinos.C)m.C.Add(FColor(uint8(q.R*opacidad),uint8(q.G*opacidad),uint8(q.B*opacidad),q.A));
    for(int32 id:vecinos.I)m.I.Add(base+id);
    const int v0=m.V.Num();
    Sangre(e,t,capilar);
    for(int i=v0;i<m.V.Num();++i){
        m.V[i]*=esc;
        if(opacidad<.999){auto& c=m.C[i];c.R=uint8(c.R*opacidad);c.G=uint8(c.G*opacidad);c.B=uint8(c.B*opacidad);}
    }
}
static Cam Viaje(const Cam& a,const Cam& b,double u){
    if(u<=0.)return a;if(u>=1.)return b;
    const double h=a.Alto*FMath::Pow(b.Alto/a.Alto,u);
    return {b.Punto+(a.Punto-b.Punto)*((1.-u)*h/FMath::Max(h,a.Alto)),h,
        a.Giro+u*FMath::FindDeltaAngleDegrees(a.Giro,b.Giro),FMath::Lerp(a.Elev,b.Elev,u)};
}
}
// Los puntos y las normales se transforman desde µm al mismo atlas en cm.
// La referencia es un vértice de la sección de pared libre, no una biopsia del atlas.
void Pared(FAstraDibujo& e,FAstraCorazonCorte& corte,FAstraLibroFocal::FDestino& cam,double tiempo,double fase){
    using namespace Local;
    const V zona=corte.RotuloReal(11945,FAstraCorazonCorte::PuntoAnatomico(11945));
    const V punto=corte.Actual(zona);
    const auto orienta=FRotator(-55.5,-130.,0.).Quaternion()*FRotator(0.,-90.,0.).Quaternion().Inverse();
    const V sit=punto+orienta.RotateVector(V(0.,.00355,0.));
    if(fase<=3.18)return;
    const double abrir=S(3.19,5.88,fase);
    const double delimita=S(5.87,6.86,fase);
    const double cerca=S(7.05,7.55,fase);
    const double vuelve=S(7.68,8.64,fase);
    const double ancho=FMath::Lerp(FMath::Lerp(246.,73.,delimita),38.,cerca);
    const V foco=V(0.,0.,9.3)*delimita;
    const double rodear=delimita*(1.-vuelve);
    const Cam fin={sit+orienta.RotateVector(foco*(1.-vuelve)*.0001),FMath::Lerp(ancho,70.,vuelve)*.0001,-130.-14.3*rodear,55.5+5.18*rodear};
    cam=Viaje(cam,fin,abrir);
    if(cam.Alto>.714)return;
    e.Rotulos.Reset();
    if(cam.Alto>.382){
        e.Rotulo(punto,TEXT("Muestra de miocardio"),1,.08,0xFFE0A8);
        return;
    }
    auto& m=e.Piel[0];
    if(cam.Alto<.0131){
        // Tras ocupar el campo, liberar los triángulos fuera del volumen local.
        m.Inicia();corte.Reposo.Reset();
    }
    const int off=m.V.Num();
    const double t=tiempo;
    AstraCanalCardiaco::Construir(e,t*.33,0,1.2,.0001,1,&corte.Reposo);e.Rotulos.Reset();
    Red(e,t,1.,fase>6.65&&fase<8.34,1,corte.Reposo);
    if(cam.Alto>.067)e.Rotulo(V(0.,8.,0.),TEXT("Miocardio  ·  modelo celular"),1,0.,0xF8D4AA);
    else{
    e.Rotulo(V(-10.,7.,-2.),TEXT("Cardiomiocito"),-1,1.,0xFEC6A8);
    e.Rotulo(V(13.,8.15,11.36),TEXT("Capilar"),1,3.,0xFFA38F);
    e.Rotulo(V(-27.,7.2,-10.7),TEXT("Tejido de sostén"),-1,-1.1,0xE1BC91);
    e.Rotulo(V(7.,6.,-21.6),TEXT("Célula vecina"),1,-3.,0xD3A28D);
    if(fase>6.65&&fase<8.34)e.Rotulo(V(2.,8.,6.68),TEXT("O₂  ·  esquema"),1,-.55,0x84DCCF);
    }
    // Integrar el campo de interés con la pared. El límite, festoneado, se
    // oculta por debajo de la superficie del corte al alejarse la cámara.
    const double emerge=1.-S(.11,.383,cam.Alto);
    const double umbral=FMath::Lerp(-.46,.705,emerge);
    for(int j=off;j<m.V.Num();++j){
        V v=m.V[j];
        if(off>0){
            const V q=corte.Reposo.IsValidIndex(j)?corte.Reposo[j]:v;
            const double r2=q.X*q.X/132496.+q.Z*q.Z/76176.;
            if(r2>.1||emerge<.995){
                const double forma=.056*Sin(q.X*.057+q.Z*.071)+.042*Cos(.106*q.Z-.012*q.X);
                const double borde=S(umbral-.144,umbral+.33,r2+forma);
                v.Y-=borde*177.;
            }
        }
        m.V[j]=sit+orienta.RotateVector(v*.0001);
        m.N[j]=orienta.RotateVector(m.N[j]);
    }
    for(auto& r:e.Rotulos)r.Ancla=sit+orienta.RotateVector(r.Ancla*.0001);
}
void Celula(FAstraDibujo& e,FAstraLibroFocal::FDestino& cam,double t,double frase,bool mostrar,int estado,TArray<FVector>& reposo){
    using namespace Local;
    if(frase<0.){
        if(mostrar){Red(e,t,.52,false,estado,reposo);cam.Alto=84.;}
        else cam.Alto=61.;
        return;
    }
    const double soltar=S(.18,1.53,frase);
    const double brillo=1.-.67*soltar;
    if(frase<3.76)Red(e,t,brillo,false,estado,reposo);
    cam.Giro=-90.-18.*soltar;cam.Elev=13.5*soltar;
    cam.Alto=70.-9.*soltar;
    if(frase<3.)return;
    const Cam abierta=cam;
    const Cam nucleo={V(-7.4,5.5,.85),24.,-97.,4.};
    const Cam fibras={V(9.,6.13,-1.64),13.,-99.,6.};
    const Cam acercar={V(8.95,6.3,-1.72),6.15,-89.,5.};
    const Cam mito={V(9.,6.,-4.58),8.6,-93.,3.6};
    const Cam entrada={V(0.,8.85,.01),4.01,-96.,5.};
    if(frase<3.81)cam=Viaje(abierta,nucleo,S(3.,3.63,frase));
    else if(frase<4.84)cam=Viaje(nucleo,fibras,S(3.81,4.63,frase));
    else if(frase<9.62)cam=Viaje(fibras,acercar,S(4.84,5.81,frase));
    else if(frase<11.32)cam=Viaje(acercar,mito,S(9.62,10.28,frase));
    else cam=Viaje(mito,entrada,S(11.32,12.94,frase));
    // La banda A conserva longitud. Las dos líneas Z se mueven con la misma función que el cilindro.
    if(frase>=11.56){
        const double u=S(11.56,12.93,frase);
        cam.Punto=AstraCanalCardiaco::Deformar(cam.Punto,t*.33,estado);
        if(u>.38){
            e.Rotulos.Reset();
            e.Rotulo(AstraCanalCardiaco::Deformar(V(0.,9.,0.),t*.33,estado),TEXT("Túbulo T"),-1,0.,0xA1D3D7);
        }
    }
    if(frase>=3.89&&frase<11.56){
        const double s=AstraCanalCardiaco::Escala(t*.33,estado);
        cam.Punto=AstraCanalCardiaco::Deformar(cam.Punto,t*.33,estado);
        e.Rotulos.Reset();
        if(frase<9.95){
            e.Rotulo(V(8.*s,6.311,-1.765),TEXT("Línea Z izquierda"),-1,1.,0xE9DE9D);
            e.Rotulo(V(10.*s,6.311,-1.765),TEXT("Línea Z derecha"),1,-2.,0xE9DE9D);
            e.Rotulo(V(9.*s,6.401,-1.987),TEXT("Sarcómero"),1,2.8,0xFABC83);
        }else{
            e.Rotulo(V(9.2*s,6.4,-4.29),TEXT("Mitocondria"),-1,.13,0xF5CB82);
            e.Rotulo(V(10.8*s,5.9,-5.51),TEXT("Miofibrilla"),1,-2.,0xE39174);
        }
    }
}
}
