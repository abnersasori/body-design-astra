// Vista histórica de Anatomy Astra. El aparato ilustra el tipo de microscopio,
// no la identidad del instrumento de Malpighi. Las cifras geométricas solo
// pertenecen a la composición, se conserva la conexión del modelo de tejido.py.
#include "AstraPantalla.h"
#include "Serialization/MemoryReader.h"

namespace AstraCapilares {
using V=FVector;
using D=FAstraDibujo;
using Ruta=TArray<V>;
constexpr double pie=UE_DOUBLE_PI;
constexpr uint32 oscuro=0x452B27,oro=0xC78947,perfil=0xEEB86D,hierro=0x52505B,hoja=0xB2CDB0,carmin=0xC54F42,azul=0x7EDADA;
double s(double a,double b,double x){return FMath::SmoothStep(a,b,x);}
double cy(double a){return a-FMath::FloorToDouble(a);}
V dir(double ang){return V(FMath::Cos(ang),FMath::Sin(ang),0.);}
V pos(V origen,double a,double r,double z){return origen+dir(a)*r+V(0.,0.,z);}
static void torno(D& e,V centro,double R,double z,double hasta,uint32 tinta,int L=52){
    e.Tubo({centro+V(0,0,z),centro+V(0,0,hasta)},R,tinta,L);
}
static void aro(D& e,V centro,double R,double Z,double grosor,uint32 color){
    Ruta v;
    for(int i=0;i<=46;i++)v.Add(pos(centro,i*pie/23.,R,Z));
    e.Tubo(v,grosor,color,7);
}
static void marca(D& e,V p,double r,uint32 col,double ancho){
    Ruta v;for(int i=0;i<=46;i++)v.Add(p+V(FMath::Cos(i*pie/23.),0.,FMath::Sin(i*pie/23.))*r);
    e.Tubo(v,ancho,col,8);
}
static void mesa(D& e,double q){
    // Modelo de época de tres lentes. Perfilería en madera, pergamino, metal y cuero.
    const V o(0.);
    double t=e.T;
    e.Caja(V(0.,0.,-4.93),V(10.25,6.38,.32),0x412721);
    for(int j=-4;j<=4;j++){
        double y=j*1.39;
        e.Caja(V(0.,y,-4.62),V(10.24,.689,.087),j%2?0x653E2C:0x744831);
        for(int l=0;l<4;l++){
            Ruta x;
            for(int k=0;k<24;k++)x.Emplace(-10.+.87*k,y-.52+.293*l+.044*FMath::Sin(.38*k+j+2.9*l),-4.53);
            e.Tubo(x,.008,0x553729,4);
        }
    }
    for(int i=0;i<2;i++){
        double d=i?1.:-1.;
        // Libros cerrados sin rótulos anacrónicos.
        V p(6.25*d,-1.9,-3.69);
        FRotator giro(0.,d*15.,0.);
        e.Caja(p,V(2.21,2.98,.63),0xCBAB76,giro);
        for(double j:{-1.,1.})e.Caja(p+V(0.,0.,j*.68),V(2.31,3.09,.095),i?0x723926:0x284635,giro);
        for(int h=0;h<17;h++)e.Caja(p+V(0.,0.,-.57+.071*h),V(2.217,2.987,.009),h%3?0xB59363:0x8C6F4B,giro);
        V l=p+giro.RotateVector(V(2.09*d,0.,0.));
        e.Tubo({l-giro.RotateVector(V(0.,3.1,0.)),l+giro.RotateVector(V(0.,3.1,0.))},.734,i?0x623621:0x153D34,32);
    }
    torno(e,o,3.46,-4.49,-4.18,oscuro);
    aro(e,o,3.43,-4.25,.071,oro);
    torno(e,o,3.32,-4.19,-3.93,0x583D33);
    torno(e,o,2.83,-3.92,-3.79,0x855435);
    torno(e,o,1.71,-3.81,-3.62,hierro);
    torno(e,o,1.52,-3.61,-3.53,hoja);
    e.Bola(V(.0,.0,-3.435),V(1.21,.71,.085),0xCA8A74,FRotator(0.,25.,0.),23);
    for(int i=0;i<6;i++)e.Tubo({V(-.61,-.19,-3.366),V(-.04,.1,-3.351),V(.74,.1*(i-2.),-3.381)},.013,0xB96152,5);
    for(int i=0;i<3;i++){
        double a=i*2.*pie/3.-.94;
        Ruta soporte;
        for(int j=0;j<=33;j++){
            double u=j/33.;
            soporte.Add(pos(o,a+.075*FMath::Sin(u*2.*pie),2.98-1.81*u+.355*FMath::Sin(2.*pie*u),-3.93+u*4.33));
        }
        e.Tubo(soporte,.109,hierro,14);
        V base=pos(o,a,2.98,0.);
        torno(e,base,.264,-3.96,-3.76,oro,16);
        torno(e,base,.166,-3.78,-3.54,hierro,14);
        for(int j:{3,4,27,28})e.Bola(soporte[j],V(.146),oro,FRotator::ZeroRotator,10);
        V k=pos(o,a,1.28,.39);
        e.Tubo({k,k+dir(a)*.37},.103,oro,14);
        e.Bola(k+dir(a)*.39,V(.155),perfil);
    }
    torno(e,o,1.22,-.12,3.151,0x286051);
    torno(e,o,1.35,.08,.47,0x995E33);
    for(double z:{-.12,.08,.465,.76,2.65,3.08,3.2})aro(e,o,z>.05&&z<.49?1.35:1.235,z,.057,oro);
    for(int j=0;j<26;j++){
        Ruta rama;
        double a=2.*pie*j/26.;
        for(int n=0;n<=20;n++)rama.Add(pos(o,a+.095*FMath::Sin(2.*pie*n/20.),1.226,.89+1.67*n/20.));
        e.Tubo(rama,.012,0xB98542,4);
        e.Bola(pos(o,a,1.23,1.727),V(.046,.047,.084),perfil,FRotator::ZeroRotator,7);
    }
    const V eje(0.,0.,.235*FMath::Sin(t*.35));
    torno(e,eje,1.091,2.,4.76,0xBE925C);
    for(int j=0;j<9;j++)aro(e,eje,1.091,3.475+.133*j,.018,0x693B28);
    torno(e,eje,1.263,4.6,4.95,oscuro);
    torno(e,eje,1.14,4.955,5.055,oro);
    torno(e,eje,.806,5.045,5.216,oscuro);
    e.Bola(eje+V(.0,.0,5.188),V(.528,.528,.163),0x558880);
    aro(e,eje,.579,5.221,.082,oro);
    torno(e,o,.962,-1.64,.075,0xB58459);
    for(int k=0;k<5;k++)aro(e,o,.968,-.41-.18*k,.025,0x734C35);
    torno(e,o,1.06,-1.833,-1.54,0x5A3729);
    aro(e,o,1.07,-1.682,.067,oro);
    torno(e,o,.76,-2.224,-1.81,0xA76B32);
    torno(e,o,.56,-2.474,-2.214,oscuro);
    aro(e,o,.56,-2.461,.056,perfil);
    e.Bola(V(.0,.0,-2.46),V(.438,.438,.129),0x73AF9B);
    double uv=s(.18,1.64,q),sube=s(1.68,2.,q);
    V foco=FMath::Lerp(V(0.,0.,.21),V(0.,0.,-2.81),uv);
    e.Camara(FMath::Lerp(foco,eje+V(0.,0.,5.18),sube),47.-31.18*uv-5.*sube,-58.-49.*s(.0,1.65,q),20.-16.*uv+63.*sube);
    if(q<1.67){
        if(q<.93)e.Rotulo(eje+V(.0,.36,5.22),TEXT("Ocular"),1,3.73,perfil);
        if(q<.77)e.Rotulo(V(1.08,.69,1.08),TEXT("Tubo óptico"),1,-.85,hoja);
        e.Rotulo(V(.0,.33,-2.42),TEXT("Objetivo"),-1,.9,perfil);
        e.Rotulo(V(.0,.01,-3.38),TEXT("Muestra"),1,-3.37,hoja);
    }
    e.Dato(TEXT("Siglo XVII"),TEXT("Modelo de época"),perfil);
    e.Dato(TEXT("Referencia"),TEXT("Museo Galileo"));
}
struct FEnlace {int32 a,b;float r,flujo;};
struct FCamino {
    Ruta puntos;
    TArray<double> distancia;
    V Punto(double u)const{
        const int n=distancia.Num();if(n<2)return V::ZeroVector;
        double d=FMath::Clamp(u,.0,1.)*distancia.Last();
        int j=1;while(j<n-1&&d>distancia[j])j++;
        return FMath::Lerp(puntos[j-1],puntos[j],(d-distancia[j-1])/(distancia[j]-distancia[j-1]));
    }
};
struct FRed {
    Ruta v;TArray<float> presion;TArray<FEnlace> tramos;TArray<FCamino> rutas;
    bool ok=false;
    FRed(){
        TArray<uint8> bytes;
        if(!FFileHelper::LoadFileToArray(bytes,*AstraDatos::Ruta(TEXT("red_rana.astra")))||bytes.Num()!=5036||FMemory::Memcmp(bytes.GetData(),"ASTRED01",8))return;
        FMemoryReader r(bytes,true);r.Seek(8);int32 a,b,c,ent,sal;r<<a<<b<<c<<ent<<sal;
        if(a!=101||b!=141||c!=12)return;
        for(int32 i=0;i<a;i++){
            float x,y,z,p;r<<x<<y<<z<<p;
            if(!FMath::IsFinite(x+y+z+p)||FMath::Abs(x)+FMath::Abs(y)+FMath::Abs(z)>13.)return;
            v.Emplace(x,y,z);presion.Add(p);
        }
        for(int32 i=0;i<b;i++){
            FEnlace t;r<<t.a<<t.b<<t.r<<t.flujo;
            if(!v.IsValidIndex(t.a)||!v.IsValidIndex(t.b)||!(t.r>.1f&&t.r<.5f)||!(t.flujo>=0.))return;
            tramos.Add(t);
        }
        for(int32 i=0;i<c;i++){
            FCamino& p=rutas.AddDefaulted_GetRef();int32 n;r<<n;
            if(n<2||n>a)return;
            for(int j=0;j<n;j++){
                int32 k;r<<k;if(!v.IsValidIndex(k)||(j==0&&k!=ent)||(j==n-1&&k!=sal))return;
                double d=j?V::Dist(p.puntos.Last(),v[k])+p.distancia.Last():0.;
                if(j&&d<=p.distancia.Last())return;
                p.puntos.Add(v[k]);p.distancia.Add(d);
            }
        }
        ok=!r.IsError()&&r.Tell()==r.TotalSize();
    }
};
static const FRed& red(){static const FRed R;return R;}
static void eritrocito(D& e,V p,V direccion,double radio,bool guia,double d){
    FRotator g=direccion.Rotation();g.Roll=12.*FMath::Sin(d);
    e.Bola(p,V(.159,.053,.104)*radio,guia?0xE3533D:0xB43730,g,guia?26:11);
    e.Bola(p+V(0.,.044*radio,0.),V(.075,.035,.048)*radio,guia?0x702247:0x692539,g,guia?21:10);
}
static double camber(double x,double z){
    return -.026*x*x-.032*z*z+.095*FMath::Sin(x*.89+z*1.247)+.051*FMath::Sin(z-.926*x);
}
static void campo(D& e,double q){
    const auto& d=red();if(!d.ok)return;
    const double t=e.T;
    const auto& ruta=d.rutas[0];
    double travesia=.091+.821*s(7.77,9.48,q);
    V p=ruta.Punto(travesia);
    p.Y+=.226;
    double a=s(6.20,7.71,q)*(1.-s(7.90,8.14,q));
    double b=s(7.91,8.27,q)*(1.-s(9.15,9.71,q));
    double c=s(9.88,10.48,q)*(1.-s(10.71,11.20,q));
    double centro=.507+.042*FMath::Sin(.63*t);
    V gl=ruta.Punto(centro)+V(0.,.198,0.);
    V mira=FMath::Lerp(V(0.),ruta.puntos[1]+V(1.38,.0,-.24),a);
    mira=FMath::Lerp(mira,p,b);mira=FMath::Lerp(mira,gl,c);
    double dist=56.-31.*a-42.*b-52.11*c;
    double az=-90.+14.*a-12.*b+23.*c;
    double el=9.*FMath::Sin(t*.22)*(a+b+c);
    double lupa=s(15.,15.77,q);dist+=8.*lupa;
    e.Camara(mira,dist,az,el);
    V o(0.);
    // Superficie curvada, con una malla distinta de los vasos. El relieve
    // sirve para orientar, no para suplir una calibración que no existe.
    Ruta vs;TArray<int32> f;
    for(int j=0;j<=24;j++)for(int i=0;i<88;i++){
        double r=.0001+6.37*j/24.;
        double x=r*FMath::Cos(i*pie/44.),z=r*FMath::Sin(i*pie/44.);
        vs.Emplace(x,camber(x,z)-.27,z);
        if(j){
            int l=(j-1)*88+i,m=(j-1)*88+(i+1)%88;
            f.Append({l,m,l+88,m,m+88,l+88});
        }
    }
    e.Malla(vs,f,0xE0AD83);
    for(int i=0;i<285;i++){
        double r=6.2*FMath::Sqrt((i+.1)/285.),x=r*FMath::Cos(i*2.397),z=r*FMath::Sin(i*2.397);
        V u(x,camber(x,z),z);
        double ri=.26+.11*cy(9.45*i);
        e.Bola(u-V(0,.235,0),V(.48,.071,ri),i%3==0?0xE1A37E:i%3==1?0xF0C192:0xDB9B78,FRotator(137.*i,0.,0.),(c>.12&&V::Dist(gl,u)<2.15)?18:10);
        if(i%3!=2)e.Bola(u-V(0.,.166,0.),V(.091,.023,.045),0xAB6563,FRotator(i*31.,0.,0.),(c>.12&&V::Dist(gl,u)<2.15)?15:7);
    }
    // Bordes de los canales, de peor a mejor contraste bajo la lupa.
    for(auto T:d.tramos){
        V x=d.v[T.a],y=d.v[T.b];
        V u=V::CrossProduct((y-x),V(0.,1.,0.)).GetSafeNormal()*T.r*.87;
        uint32 color=d.presion[T.a]>.657?0x984637:d.presion[T.a]>.35?0xB35640:0x95504B;
        auto limitar=[](V z){
            const double r=FMath::Sqrt(z.X*z.X+z.Z*z.Z);
            if(r>6.43){z.X*=6.43/r;z.Z*=6.43/r;z.Y=camber(z.X,z.Z);}
            return z;
        };
        x=limitar(x);y=limitar(y);
        e.Tubo({x-V(0.,T.r*.36,0.),y-V(0.,T.r*.36,0.)},T.r,color,14);
        V z(0.,T.r*.31,0.);
        for(V delta:{u,-u}){
            e.Tubo({x+delta+z,y+delta+z},.021,0xD07857,6);
        }
    }
    for(int j=0;j<d.v.Num();j++){
        V v=d.v[j];if(v.X*v.X+v.Z*v.Z>41.34)continue;
        e.Bola(v-V(0.,.078,0.),V(.186,.178,.189),0xAC5340,FRotator::ZeroRotator,10);
    }
    for(int i=0;i<d.rutas.Num();i++){
        const auto& camino=d.rutas[i];
        for(int j=0;j<8;j++){
            double k=cy((j+.22*FMath::Sin(1.4*i))/8.+t*(.038+.0043*cy(i*.29))+.241425*i);
            V u=camino.Punto(k);
            if(u.X*u.X+u.Z*u.Z>39.||V::Dist(u,gl)<.38||V::Dist(u,p)<.38)continue;
            V dirLocal=camino.Punto(k+.002)-camino.Punto(k-.002);
            double mezcla=FMath::SmoothStep(3.2,5.4,FMath::Abs(u.X));
            u+=V(0.,.158+.132*mezcla,0.)+V::CrossProduct(dirLocal.GetSafeNormal(),V(0.,1.,0.))*(.137*mezcla*FMath::Sin(i*7.));
            eritrocito(e,u,dirLocal,.77,false,i+j+t);
        }
    }
    if(q>=7.74&&q<9.67){
        eritrocito(e,p,ruta.Punto(travesia+.003)-ruta.Punto(travesia-.003),1.,true,t);
        if(travesia>.093&&travesia<.913){
            Ruta luz;
            for(int i=0;i<=48;i++)luz.Add(ruta.Punto(FMath::Lerp(.091,travesia,i/48.))+V(0.,.272,0.));
            e.Tubo(luz,.019,0xFFD16A,6);
            marca(e,p+V(0.,.1,0.),.264,0xFFDB82,.017);
            e.Rotulo(p,TEXT("Trayecto ilustrativo"),1,2.83,perfil);
        }
    }
    eritrocito(e,gl,ruta.Punto(centro+.005)-ruta.Punto(centro-.005),1.,true,t);
    V anillo(.0,-.21,.0);
    marca(e,anillo,6.48,oscuro,.41);
    marca(e,anillo+V(.0,.31,0),6.45,oro,.102);
    marca(e,anillo+V(.0,.27,0),6.693,perfil,.051);
    if(c>.31){
        e.Rotulo(gl+V(.0,.075,0.),TEXT("Núcleo"),1,1.47,0xF3C48C);
        e.Rotulo(gl+V(-.113,.023,.024),TEXT("Eritrocito de rana"),-1,-2.21,azul);
        e.Dato(TEXT("Detalle moderno"),TEXT("Célula ovalada"));
    }else{
        if(b<.45&&a<.78){
            e.Rotulo(d.v[82],TEXT("Entrada arterial"),-1,2.61,perfil);
            e.Rotulo(d.v[92],TEXT("Salida venosa"),1,2.61,perfil);
            if(q<7.68||q>9.67)e.Rotulo(ruta.puntos[11],TEXT("Red capilar"),1,-2.67,azul);
        }else if(a>=.78){
            e.Rotulo(ruta.puntos[2],TEXT("División de la rama"),-1,2.32,perfil);
            e.Rotulo(ruta.puntos[5],TEXT("Vaso más fino"),1,-2.2,azul);
        }
        e.Dato(TEXT("Pulmón de rana"),TEXT("Reconstrucción"));
    }
    e.Dato(TEXT("Campo virtual"),TEXT("Escala ilustrativa"),perfil);
}
}
bool AstraMalpighi(FAstraAtlas& a){
    using namespace AstraCapilares;
    auto& e=a.E;
    const int j=e.Frase;
    const double q=j+e.Fase;
    const bool dibujo=j>=3&&j<6,celulas=j>=11&&j<15;
    a.CargarImagen(dibujo?TEXT("malpighi1661"):celulas?TEXT("eritrocitos"):TEXT(""));
    if((dibujo||celulas)&&a.Foto.IsValid()){
        e.Camara(V::ZeroVector,42.,-90.,.0);
        return true;
    }
    if(j<3)mesa(e,q*2./3.);
    else if(red().ok)campo(e,q);
    else return false;
    return true;
}
void AstraLaminaMalpighi(FAstraPintor& p,double iz,double alto,double ancho,double b){
    using namespace AstraCapilares;
    auto& a=p.A;
    const bool doc=a.IdFoto==TEXT("malpighi1661");
    const bool marcas=a.VerCapas;
    const double q=a.E.Frase+a.E.Fase;
    double t=alto+(a.VistaLimpia?106.:53.);
    const double x=iz+21.,w=marcas?ancho*.72-21.:ancho-42.,h=b-t-53.;
    p.Caja(iz,alto,ancho,b-alto,0x071018);
    const double ra=double(a.Foto->GetSizeX())/a.Foto->GetSizeY();
    double k=1.,cx=.5,cy0=.5;
    if(marcas&&doc){
        const double I=s(3.28,4.16,q),II=s(4.88,5.42,q);
        k+=.842*I+.62*II;
        cy0-=.189*I;cy0+=.418*II;
        cx-=.08*s(4.14,4.38,q)*(1.-s(4.44,4.72,q));
    }else if(marcas){
        double I=s(11.43,12.06,q),II=s(12.91,13.46,q),regresa=s(13.86,14.51,q);
        k+=1.33*I*(1.-regresa);
        cy0+=(.52*II-.255*I)*(1.-regresa);
    }
    double W=FMath::Min(w,h*ra)*k*a.Zoom,H=W/ra;
    double px=FMath::Clamp((.5-cx)*W+a.MoverFoto.X,-FMath::Max(.0,(W-w)*.5),FMath::Max(.0,(W-w)*.5));
    double py=FMath::Clamp((.5-cy0)*H+a.MoverFoto.Y,-FMath::Max(.0,(H-h)*.5),FMath::Max(.0,(H-h)*.5));
    double x0=x+(w-W)*.5+px,y0=t+(h-H)*.5+py;
    p.Imagen(a.PincelFoto,x,t,w,h,ra,k*a.Zoom,FVector2D(px,py));
    auto punto=[&](double u,double v,double r,const TCHAR* n,bool arriba){
        double U=x0+u*W,V0=y0+v*H;
        if(U<x+8||U>x+w-8||V0<t+8||V0>t+h-8)return;
        double sig=U<x+w*.5?-1.:1.;
        double R=FMath::Clamp(r*W,15.,69.);
        double A0=FMath::Clamp(U+sig*(R+63.),x+7.,x+w-135.);
        double B0=FMath::Clamp(V0+(arriba?-1.:1.)*(R+66.),t+5.,t+h-41.);
        if(sig<0)A0=FMath::Max(x+5.,A0-109.);
        p.Linea2(A0+65.,B0+17.,U,V0,0x183744,1.95);
        TArray<FVector2D> anillo;
        for(int i=0;i<=48;i++){
            double ang=i*pie/24.;
            anillo.Emplace(p.S*(U+R*FMath::Cos(ang)),p.S*(V0+R*FMath::Sin(ang)));
        }
        FSlateDrawElement::MakeLines(p.L,++p.Z,p.G.ToPaintGeometry(),anillo,ESlateDrawEffect::None,AstraColor(0x1A484C),true,float(p.S*2.1));
        p.Caja(A0,B0,130.,34.,p.Fondo,.968f);p.Txt(A0+5,B0+7,n,12,p.Blanco,true,120,1);
    };
    if(marcas){
        int j=a.E.Frase-(doc?3:11);
        if(doc){
            if(j==1&&q>4.16){punto(.332,.195,.031,TEXT("D   ·   Exterior"),false);punto(.645,.203,.031,TEXT("G   ·   Interior"),false);}
            if(j==2&&q>5.34)punto(.42,.708,.066,TEXT("Red dibujada"),true);
        }else{
            if(j==1){punto(296./685.,121./796.,.029,TEXT("Núcleo"),true);punto(444./685.,295./796.,.032,TEXT("Otro ejemplo"),false);}
            if(j==2&&q>13.42){punto(416./685.,501./796.,.0321,TEXT("Eritrocito"),true);punto(304./685.,547./796.,.0312,TEXT("Centro claro"),false);}
        }
        const TCHAR* tit[]={TEXT("Dos vistas del pulmón"),TEXT("Leé las letras"),TEXT("Seguí los canales"),TEXT(""),TEXT("Comparar células"),TEXT("Arriba    /    Rana"),TEXT("Abajo    /    Humano"),TEXT("Dos preguntas")};
        const TCHAR* guia[]={
            TEXT("Arriba está el órgano. Abajo, un detalle de su pared. Es un dibujo publicado en 1661."),
            TEXT("La letra D identifica la superficie exterior. G señala la cara interna de la pared."),
            TEXT("Las ramas mayores llegan a una trama de conductos pequeños. Es la figura II de la lámina."),
            TEXT(""),
            TEXT("Dos preparaciones teñidas. Buscá una forma oscura en el centro de las células de la primera fila."),
            TEXT("Los óvalos rojos tienen un centro teñido de violeta. Es el núcleo del eritrocito de la rana."),
            TEXT("El centro más claro del disco corresponde a la zona de menor espesor. Los eritrocitos humanos maduros carecen de núcleo."),
            TEXT("Las imágenes muestran forma y contraste. Para distinguir el sentido de la circulación hace falta seguir el movimiento.")};
        double xr=x+w+21,wr=iz+ancho-xr-23;
        p.Caja(xr,t,wr,h,0x10212F);
        p.Txt(xr+20,t+19,doc?TEXT("MALPIGHI     /     1661"):TEXT("FROTIS     /     LECTURA ACTUAL"),10,p.Menta,true,wr-36);
        p.Parrafo(xr+20,t+57,wr-41,tit[j+(doc?0:4)],18,p.Blanco,2,false,true);
        p.Parrafo(xr+20,t+134,wr-41,guia[j+(doc?0:4)],15,p.Blanco,7);
        p.Caja(xr+20,t+h-140,wr-40,1,p.Linea);
        p.Txt(xr+20,t+h-122,TEXT("LÍMITE DE LA IMAGEN"),10,p.Oro,true,wr-40);
        p.Parrafo(xr+20,t+h-91,wr-40,doc?TEXT("El grabado interpreta la observación del autor. No proporciona una velocidad."):TEXT("Compará los núcleos y las formas. Las fotos tienen escalas independientes."),12,p.Gris,4);
    }
    p.Txt(x,b-40,doc?TEXT("M. Malpighi, De pulmonibus    ·    Biblioteca Nazionale Centrale di Roma    /    Dominio público"):TEXT("C. Martyniuk, Y. Kovalova y D. Marchuk    ·    Wikimedia Commons    /    CC BY-SA 4.0    ·    Encuadre y marcas añadidos"),11,p.Gris,false,ancho-52);
}

