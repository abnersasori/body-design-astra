#include "AstraRelajacion.h"
#include "AstraDibujo.h"
#include "AstraVolumen.h"
#include "Serialization/MemoryReader.h"

namespace AstraRelajacion {
using V=FVector;
using D=FAstraDibujo;
using Cam=FAstraLibroFocal::FDestino;
static constexpr uint32 Verde=0xCAFF6D,Dorado=0xFFBF48,Sodio=0xA6DBFF,Azul=0x80B6F0,Salmon=0xFFAA89,Blanco=0xDFEBE9,Gris=0xB3C3D2;
static double Rampa(double a,double b,double x){return FMath::SmoothStep(a,b,x);}
static V Punto(FMemoryReader& f){
    float x,y,z;f<<x<<y<<z;return V(x,y,z);
}
struct Proteina {
    TArray<V> X,Norm,Traza,Ca,Lig,Lipido;
    TArray<int32> Caras,Corte,Uniones;
    V Media=V::ZeroVector;
    bool Leer(FMemoryReader& f,bool sr){
        int32 nv=0,nf=0,nt=0,nc=0,na=0,ne=0,nl=0;
        f<<nv<<nf<<nt<<nc<<na<<ne<<nl;
        if(f.IsError()||nv<3000||nv>48000||nf<6000||nf>98000||nt<400||nt>1400||
            nc!=(sr?3:6)||na!=(sr?31:0)||ne!=(sr?33:0)||nl<1||nl>1200)return false;
        if(f.TotalSize()-f.Tell()<24*nv+12*nf+16*nt+12*(nc+na)+8*(ne+nl))return false;
        X.Reserve(nv);Norm.Reserve(nv);
        for(int i=0;i<nv;++i){X.Add(Punto(f));Norm.Add(Punto(f));}
        Caras.SetNumUninitialized(3*nf);f.Serialize(Caras.GetData(),nf*12);
        for(auto k:Caras)if(k<0||k>=nv)return false;
        for(int i=0;i<nt;++i){
            Traza.Add(Punto(f));float c;f<<c;
            if(c>.5f)Corte.Add(i);
        }
        Corte.Add(nt);
        for(int i=0;i<nc;++i)Ca.Add(Punto(f));
        for(int i=0;i<na;++i){auto v=Punto(f);Lig.Add(v);Media+=v/double(na);}
        if(ne){
            Uniones.SetNumUninitialized(2*ne);f.Serialize(Uniones.GetData(),ne*8);
            for(auto k:Uniones)if(k<0||k>=na)return false;
        }
        for(int i=0;i<nl;++i){float x,y;f<<x<<y;Lipido.Add(V(x,y,0.));}
        return !f.IsError();
    }
};
struct Deposito {
    Proteina Bomba,Cambiador;
    bool Bien=false;
    Deposito(){
        TArray<uint8> bytes;
        if(FFileHelper::LoadFileToArray(bytes,*AstraDatos::Ruta(TEXT("origenes/relajacion.bin")))&&
           bytes.Num()>=64&&!FMemory::Memcmp(bytes.GetData(),"RCM1",4)){
            FMemoryReader f(bytes,true);f.Seek(4);
            Bien=Bomba.Leer(f,true)&&Cambiador.Leer(f,false)&&f.Tell()==bytes.Num();
        }
        if(!Bien)UE_LOG(LogTemp,Error,TEXT("ASTRA recaptación. Faltan las dos estructuras completas."));
    }
};
static FColor Color(uint32 a){return AstraColor(a).ToFColor(false);}
static FColor Mezcla(uint32 a,uint32 b,double u){
    return FMath::Lerp(AstraColor(a),AstraColor(b),float(u)).ToFColor(false);
}
static void Esfera(D& e,V p,double r,uint32 col,int n=12){
    e.Bola(.001*p,V(.001*r),col,FRotator::ZeroRotator,n);
}
static void Linea(D& e,V a,V b,double r,uint32 col,int n=7){
    e.Tubo({.001*a,.001*b},.001*r,col,n);
}
static void Nombre(D& e,V p,const TCHAR* nombre,int lado,uint32 col=Blanco){
    e.Rotulo(.001*p,nombre,lado,0.,col);
}
static void Membrana(D& e,const Proteina& p,V o,bool sr,double alto,double centro){
    // Bicapa con cabezas hidrófilas en las dos caras. Cada trazo es esquemático.
    const double ancho=FMath::Min(26.7,alto*1.32+2.);
    const int n=alto<12.?14:8;
    const int fin=alto>28.?1:alto>17.?2:4;
    for(int i=0;i<p.Lipido.Num();++i){
        const V v=p.Lipido[i];
        if(FMath::Abs(v.X+o.X-centro)>ancho||v.Y>fin)continue;
        // La vista anterior mira desde +Y. Cortar los lípidos solo del lado del observador.
        if(v.Y>-.5&&FMath::Abs(v.X-(sr?0.:1.2))<(sr?2.79:3.78)+.27*v.Y)continue;
        const double h=(sr?1.82:1.93)+.08*FMath::Sin(v.X*.76+v.Y*.41);
        // Atenuar las caras traseras ayuda a leer el plano de corte.
        const bool proximo=v.Y>.2;
        const uint32 cola=sr?(proximo?0x724442:0x5C3539):(proximo?0x385472:0x324462);
        const uint32 col=sr?(proximo?(i%4?0xBC7866:0xCA8770):0x8A574D):(proximo?(i%4?0x5683A6:0x7196B1):0x466987);
        for(int j:{-1,1}){
            const V q=o+v+V(0.,0.,h*j);
            const double d=.127*FMath::Sin(i*.765+1.5*j);
            Esfera(e,q,.321,col,n);
            // Los extremos de cadena se ven sobre todo en el borde anterior.
            if(v.Y<.85||alto>24.){Linea(e,q,o+v+V(d,0.,j*.035),.193,cola,5);continue;}
            for(int k:{-1,1}){
                const V bx=v+o+V(.177*k,0.,0.);
                const V a=q+V(.136*k,0.,-.13*j);
                e.Tubo({a*.001,(bx+V(.096+d,.02,j*.86))*.001,(bx+V(d,.09,j*.064))*.001},.000104,cola,6);
            }
        }
    }
}
static void Modelo(D& e,const Proteina& p,V o,bool sr,double corte,double enfasis){
    auto& m=e.Piel[0];const int b=m.V.Num(),n=p.X.Num();
    const uint32 nuc=sr?0x73DBCF:0xBE99D8,dom=sr?0x7CACD9:0x74ACDC;
    // Interpolación de color por posición. La cromía no mide afinidad.
    m.V.Reserve(b+n);m.C.Reserve(b+n);m.N.Reserve(b+n);
    for(int i=0;i<n;++i){
        V q=p.X[i];
        double vis=sr?Rampa(2.,4.6,q.Z):Rampa(-2.25,-.4,q.Z);
        double u=sr?Rampa(-3.3,1.5,q.X):Rampa(4.5,7.,q.X);
        FColor c=Mezcla(dom,nuc,1.-vis);
        if(sr&&vis>.48)c=Mezcla(0x5E89CE,0x86DDEA,.16+.78*u);
        if(!sr&&vis<.55)c=Mezcla(0x987BC5,0xDB9BCE,u);
        if(enfasis>.01){
            const double w=sr?Rampa(1.9,5.8,q.Z):Rampa(-2.85,-.6,q.Z);
            double r=1.+enfasis*(.60*w-.20);
            c.R=uint8(FMath::Clamp(int(c.R*r),0,255));
            c.G=uint8(FMath::Clamp(int(c.G*r),0,255));
            c.B=uint8(FMath::Clamp(int(c.B*r),0,255));
        }
        m.Vertice(.001*(q+o),p.Norm[i],c);
    }
    m.I.Reserve(m.I.Num()+p.Caras.Num());
    const double frente=5.65-6.34*corte;
    auto pared=[&](double z){return frente+corte*1.077*Rampa(2.12,5.14,z);};
    for(int i=0;i<p.Caras.Num();i+=3){
        int a=p.Caras[i],j=p.Caras[i+1],k=p.Caras[i+2];
        if(corte>0.&&p.X[a].Y+p.X[j].Y+p.X[k].Y>3.*pared((p.X[a].Z+p.X[j].Z+p.X[k].Z)/3.))continue;
        m.Cara(b+a,b+j,b+k);
    }
    if(!sr||corte<.001)return;
    // Recorte conjunto de la cubierta y de la traza. Los tramos resueltos permanecen separados.
    TArray<V> tramo;
    auto soltar=[&](uint32 col){
        if(tramo.Num()>3){
            TArray<V> suave;
            suave.Reserve(3*tramo.Num());
            for(int i=0;i+1<tramo.Num();++i){
                V a=tramo[FMath::Max(i-1,0)],b0=tramo[i],c=tramo[i+1],d=tramo[FMath::Min(i+2,tramo.Num()-1)];
                for(int j=0;j<3;++j){
                    double u=j/3.;
                    suave.Add(b0+.5*u*((c-a)+u*((2.*a-5.*b0+4.*c-d)+u*(3.*(b0-c)+d-a))));
                }
            }
            suave.Add(tramo.Last());
            e.Tubo(suave,.000080,col,10);
        }
        tramo.Reset();
    };
    for(int k=0;k+1<p.Corte.Num();++k){
        uint32 col=0;
        for(int j=p.Corte[k];j<p.Corte[k+1];++j){
            const V q=p.Traza[j];
            const uint32 c=q.Z>3.1?0x8FC8F0:0x80DCD2;
            const double y=pared(q.Z);
            if(q.Y>y+.56||q.Y<y-1.4){soltar(col);continue;}
            if(c!=col&&!tramo.IsEmpty()){
                auto ant=tramo.Last();soltar(col);tramo.Add(ant);
            }
            col=c;tramo.Add(.001*(o+q));
        }
        soltar(col);
    }
    if(corte>.44){
        const double r=.162*Rampa(.44,.92,corte);
        for(int i=0;i<2;++i)Esfera(e,o+p.Ca[i],r,Verde,20);
        for(auto q:p.Lig)Esfera(e,o+q,.53*r,Dorado,10);
        for(int j=0;j<p.Uniones.Num();j+=2)Linea(e,o+p.Lig[p.Uniones[j]],o+p.Lig[p.Uniones[j+1]],.044,Dorado,8);
    }
}


// La flecha queda delante de la bicapa. El grupo de esferas representa una cuenta,
// no un conjunto de iones que atraviesan una proteína cerrada.
static void Balance(D& e,V centro,int signo,int cantidad,uint32 tinta,double reloj,bool inverso=false){
    const V z(0.,0.,signo*3.71);
    const V a=centro-z,b=centro+z;
    Linea(e,a,b,.053,tinta);
    for(int k:{-1,1})Linea(e,b,b+V(.43*k,0.,-.754*signo),.082,tinta);
    const double t=FMath::Fmod(reloj*.32,1.);
    const V p=centro+z*(.78*FMath::Sin((t-.5)*UE_DOUBLE_PI));
    for(int i=0;i<cantidad;++i){
        const double d=(i-.5*(cantidad-1))*.675;
        Esfera(e,p+V(d,.32,0.),.271,tinta,14);
    }
    if(inverso){
        for(int k:{-1,1})Linea(e,a,a+V(.43*k,0.,.754*signo),.082,Gris);
    }
}
static Cam Encuadre(V p,double h,double a,double b){
    return {.001*p,.001*h,-90.+a,b};
}
static Cam Mover(const Cam& a,const Cam& b,double u){
    return {FMath::Lerp(a.Punto,b.Punto,u),FMath::Exp(FMath::Lerp(FMath::Loge(a.Alto),FMath::Loge(b.Alto),u)),FMath::Lerp(a.Giro,b.Giro,u),FMath::Lerp(a.Elev,b.Elev,u)};
}
static bool En(double t){return t>=14.&&t<34.;}
FString Titulo(double t){
    if(!En(t))return {};
    if(t<15.||t>=32.)return TEXT("El calcio al final del latido");
    if(t<18.85)return TEXT("SERCA2a   ·   El retículo");
    if(t<21.)return TEXT("6HXB   ·   Sitios de unión");
    if(t<24.)return TEXT("SERCA2a   ·   Transporte activo");
    if(t<27.)return TEXT("NCX1   ·   La membrana celular");
    if(t<28.)return TEXT("8SGT   ·   Dos regiones");
    if(t<30.)return TEXT("NCX1   ·   Intercambio de iones");
    return TEXT("De dónde sale el gradiente");
}
FString Explicar(double t){
    if(!En(t))return {};
    if(t<15.||t>=32.)return TEXT("Entre ambas membranas queda el citosol. La bomba lo separa de la reserva y el intercambiador, del exterior. Se muestran dos muestras distintas a la misma escala. La separación es ilustrativa.");
    if(t<18.85)return TEXT("El retículo sarcoplásmico almacena calcio. La cabeza de SERCA2a queda hacia el citosol. La estructura de corazón porcino se resolvió mediante difracción de rayos X a 4 Å.");
    if(t<21.)return TEXT("Dentro de las hélices hay dos Ca²⁺. En la cabeza se ve AMPPCP, un análogo del ATP que ayuda a estabilizar una de las posiciones de la bomba. El corte deja visible la traza de la cadena.");
    if(t<24.)return TEXT("Con buen acoplamiento, la hidrólisis de un ATP permite transferir dos Ca²⁺ al interior del retículo. La flecha cuenta los iones por ciclo. El cristal registra una conformación.");
    if(t<27.)return TEXT("NCX1 cruza la membrana de la célula. Se estudió la proteína humana por criomicroscopía electrónica. La reconstrucción de esta conformación tiene una resolución de 3,6 Å.");
    if(t<28.)return TEXT("Una misma cadena de NCX1 atraviesa la membrana y se extiende al citosol. La separación aparente se debe a tramos sin resolver en el mapa.");
    if(t<30.)return TEXT("El modo directo intercambia tres Na⁺ que entran por un Ca²⁺ que sale. La carga neta equivale a una carga positiva hacia el interior. El sentido depende del voltaje y de los gradientes.");
    return TEXT("La bomba de sodio y potasio mantiene el gradiente que utiliza NCX1. Son proteínas diferentes. El intercambiador aprovecha esa diferencia de energía sin hidrolizar ATP.");
}
bool Escena(D& e,Cam& cam,double t,double reloj){
    if(!En(t))return false;
    static const Deposito datos;
    if(!datos.Bien)return false;
    const auto& sr=datos.Bomba;
    const auto& nc=datos.Cambiador;
    const V a(-5.25,0.,-19.5),b(1.75,0.,0.);
    const double abrir=Rampa(18.67,19.38,t)*(1.-Rampa(20.81,21.47,t));
    const Cam conjunto=Encuadre(V(.25,0.,-9.5),32.5,-3.5,3.);
    const Cam bomba=Encuadre(a+V(-.85,0.,2.67),16.76,2.1,3.75);
    const Cam nucleo=Encuadre(a+V(-.19,0.,.33),3.52,1.7,.25);
    const Cam arriba=Encuadre(a+sr.Media,3.67,2.5,2.3);
    const Cam ncx=Encuadre(b+V(2.1,0.,-3.33),17.82,-3.3,-3.1);
    cam=Mover(conjunto,bomba,Rampa(14.45,15.32,t));
    if(t>=15.32&&t<=18.67)cam.Giro+=6.7*FMath::Sin(UE_DOUBLE_PI*(t-15.32)/3.35);
    cam=Mover(cam,nucleo,Rampa(18.68,19.53,t));
    if(t>19.68){
        Cam puente=Encuadre(a+V(-.52,0.,3.1),9.34,.3,1.5);
        cam=Mover(cam,puente,Rampa(19.68,19.99,t));
        cam=Mover(cam,arriba,Rampa(19.99,20.34,t));
    }
    cam=Mover(cam,bomba,Rampa(20.72,21.35,t));
    cam=Mover(cam,conjunto,Rampa(23.55,24.01,t));
    cam=Mover(cam,ncx,Rampa(24.01,24.71,t));
    if(t>24.8&&t<31.45)cam.Giro+=6.2*FMath::Sin((t-24.8)*UE_DOUBLE_PI/6.65);
    cam=Mover(cam,conjunto,Rampa(31.45,32.27,t));
    if(t>32.27)cam.Giro+=6.*Rampa(32.27,33.96,t);
    const bool todo=(t<14.98||t>=23.82&&t<=24.35||t>=31.98);
    const bool verSR=t<15.36||t>=23.3&&t<24.87||t>=31.37;
    const bool verNC=t<15.36||t>=23.3;
    const double alto=cam.Alto*1.e3,centro=cam.Punto.X*1.e3;
    if(verSR||t<24.87){
        Modelo(e,sr,a,true,abrir,Rampa(16.79,17.38,t)*(1.-Rampa(17.62,18.24,t)));
        Membrana(e,sr,a,true,alto,centro);
    }
    if(verNC){
        Modelo(e,nc,b,false,0.,Rampa(26.77,27.25,t)*(1.-Rampa(27.35,27.78,t)));
        Membrana(e,nc,b,false,alto,centro);
    }
    const bool flujo=t>=21.55&&t<24.04;
    const bool modo=t>=27.89&&t<=31.68;
    const V posS=a+V(4.83,3.93,.76);
    const V posNa=b+V(-4.68,3.98,0.),posCa=b+V(4.78,3.98,0.);
    if(flujo||t>=32.1)Balance(e,posS,-1,2,Verde,reloj);
    if(modo||t>=32.1){
        Balance(e,posNa,-1,3,Sodio,reloj,t>=29.1&&t<=29.87);
        Balance(e,posCa,1,1,Verde,reloj,t>=29.1&&t<=29.87);
    }
    if(todo){
        Nombre(e,a+V(-2.39,1.61,6.11),TEXT("SERCA2a"),-1,Salmon);
        Nombre(e,b+V(1.55,1.,-1.16),TEXT("NCX1"),1,Azul);
        Nombre(e,V(-7.8,1.,-6.57),TEXT("Citosol"),-1);
        Nombre(e,V(-7.8,1.,3.93),TEXT("Exterior celular"),-1,Azul);
        Nombre(e,a+V(6.72,.86,-3.73),TEXT("Interior del retículo"),1,Salmon);
        if(t>=32.12)Nombre(e,posCa+V(0.,0.,3.71),TEXT("Sale Ca²⁺"),1,Verde);
    }else if(t<24.){
        if(abrir>.7){
            Nombre(e,a+sr.Media,TEXT("Análogo de ATP"),1,Dorado);
            Nombre(e,a+sr.Ca[0],TEXT("Ca²⁺   ·   sitio I"),1,Verde);
            Nombre(e,a+sr.Ca[1],TEXT("Ca²⁺   ·   sitio II"),-1,Verde);
            if(t<19.99){
                V pos(-1.56,0.,1.29);
                double d=1.e6;
                for(const V& q:sr.Traza)if(q.Y<-.132&&q.Y>-.69){
                    const double valor=V::DistSquared(q,V(-1.56,-.3,1.29));
                    if(valor<d){pos=q;d=valor;}
                }
                Nombre(e,a+pos,TEXT("Hélices"),-1,0x94DBE3);
            }
        }else{
            Nombre(e,a+V(-2.26,1.22,6.62),TEXT("SERCA2a"),-1,0x86D1DD);
            Nombre(e,a+V(-6.77,1.16,3.12),TEXT("Citosol"),-1);
            Nombre(e,a+V(-5.97,1.8,-1.88),TEXT("Membrana del retículo"),-1,Salmon);
            if(flujo){
                Nombre(e,posS+V(0.,0.,3.71),TEXT("1 ATP"),1,Dorado);
                Nombre(e,posS-V(0.,0.,3.71),TEXT("2 Ca²⁺ por ciclo"),1,Verde);
            }else Nombre(e,a+V(3.27,1.13,-4.18),TEXT("Interior del retículo"),1,Salmon);
        }
    }else{
        Nombre(e,b+V(-1.63,.46,1.12),TEXT("NCX1"),-1,Azul);
        Nombre(e,b+V(7.28,.48,-6.58),TEXT("Región reguladora"),1,0xDEADEA);
        Nombre(e,b+V(-3.47,.62,-6.22),TEXT("Citosol"),-1);
        if(t>=26.63&&t<27.89)Nombre(e,b+V(3.74,.47,-2.08),TEXT("Tramo sin resolver"),-1,Dorado);
        if(modo){
            Nombre(e,posNa-V(0.,0.,3.71),TEXT("Entran 3 Na⁺"),-1,Sodio);
            Nombre(e,posCa+V(0.,0.,3.71),TEXT("Sale 1 Ca²⁺"),1,Verde);
        }else{
            Nombre(e,b+V(-3.38,.92,4.48),TEXT("Exterior celular"),-1,Azul);
            Nombre(e,b+V(6.67,1.88,1.89),TEXT("Membrana celular"),1,Azul);
        }
    }
    return true;
}
}
