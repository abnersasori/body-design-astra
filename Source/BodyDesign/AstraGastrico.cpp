#include "AstraPantalla.h"
#include "Serialization/MemoryReader.h"

// Película y laboratorio de digestión. Misma secuencia en los dos modos.
// Las superficies del órgano, la molécula y los resúmenes del ensayo proceden
// de observaciones distintas. Las trayectorias de los iones son ilustrativas.
namespace AstraEstomago {
using V=FVector;
using D=FAstraDibujo;
using A=FAstraAtlas;
constexpr uint32 H=0xFFBC54,K=0xA68AF7,Agua=0x72CCF4,Cl=0x6BCD91,Tej=0xBD5D5D,Malva=0xAD6F91,Crema=0xF6CCA0,Tur=0x63DFCE,Rojo=0xE36958;
double s(double l,double r,double f){return FMath::SmoothStep(l,r,f);}
double cyc(double a){return a-FMath::FloorToDouble(a);}
V mix(V p,V q,double f){return FMath::Lerp(p,q,f);}
// Del marco diestro de PDB al marco zurdo de Unreal. Convertimos al
// salir de la rotación molecular para no reflejar dos veces los residuos.
V aUE(const V& d){return V(-d.X,d.Y,d.Z);}
void marco(D& e,V p,double r,uint32 color,double t){
    TArray<V> pts;
    for(int j=0;j<=50;j++){double a=UE_DOUBLE_PI*j/25.;pts.Add(p+V(FMath::Cos(a),0,FMath::Sin(a))*r*(1.+.07*FMath::Sin(t*2.6)));}
    e.Tubo(pts,.034,color,7);
}
void bol(D& e,V p,double r,uint32 c,int n=9){e.Bola(p,V(r),c,FRotator::ZeroRotator,n);}
void flecha(D& e,V p,V q,double f,uint32 c,double r=.13){
    V v=(q-p).GetSafeNormal(),u=V::CrossProduct(v,V::RightVector).GetSafeNormal();
    e.Tubo({p,q},.024,c,6);
    e.Tubo({q-v*.38+u*.16,q,q-v*.38-u*.16},.047,c,7);
    bol(e,mix(p,q,cyc(f)),r,c,12);
}
struct FPunto{V p;uint16 id;uint8 tipo,une;};
struct FModelos {
    TArray<FPunto> Forma[3];
    V P[17];bool ok=false;
    FModelos(){
        TArray<uint8> bin;
        if(!FFileHelper::LoadFileToArray(bin,*AstraDatos::Ruta(TEXT("gastrico.astra")))||bin.Num()!=25424||FMemory::Memcmp(bin.GetData(),"ASTGAS01",8))return;
        FMemoryReader ar(bin,true);ar.Seek(8);
        auto lee=[&](){float x,y,z;ar<<x<<y<<z;return V(x,y,z);};
        for(int i=0;i<3;i++){
            int32 n;ar<<n;if(n!=(i==0?987:i==1?262:326))return;
            for(int j=0;j<n;j++){
                FPunto b;ar<<b.id<<b.tipo<<b.une;b.p=lee();if(b.p.ContainsNaN())return;
                Forma[i].Add(b);
            }
        }
        for(auto& a:P)a=lee();
        ok=ar.Tell()==ar.TotalSize()&&!ar.IsError();
    }
};
const FModelos& datos(){static const FModelos m;return m;}
bool dibujaCadena(D& e,int grupo,V origen,V destino,double escala,FRotator giro,bool abre=false){
    auto& m=datos();if(!m.ok)return false;
    const auto& cadena=m.Forma[grupo];
    const FQuat rot=giro.Quaternion();
    auto trans=[&](V p)->V{return destino+aUE(rot.RotateVector((p-origen)*escala));};
    TArray<V> puntos;
    uint32 color=0;int ant=-1;
    auto cierra=[&](){
        if(puntos.Num()>1)e.Tubo(puntos,escala*(ant==1?1.19:ant==2?1.38:.88),color,7);
        puntos.Reset();
    };
    for(int i=0;i<cadena.Num();i++){
        const auto& a=cadena[i];
        const auto& b=cadena[FMath::Max(0,i-1)];
        V p=trans(a.p);
        if(abre&&FMath::Abs(a.p.X-36.)<10.&&a.p.Y>-34.&&FMath::Abs(a.p.Z+67.)<13.){cierra();continue;}
        uint32 ahora=grupo==2?(a.id>174?0x648FBF:0x60BBC0):grupo==1?0x9975AD:a.id>730?0x36B6A6:a.id>369?0x6F9ECE:0x488AAB;
        if(a.tipo==1&&grupo==0&&a.p.Z<-35.)ahora=0x4AB9A8;
        if(!a.une||ant!=a.tipo||ahora!=color){
            bool conecta=a.une&&!puntos.IsEmpty();
            if(conecta)puntos.Add(mix(trans(b.p),p,.50));
            cierra();
            if(conecta)puntos.Add(mix(trans(b.p),p,.50));
        }
        ant=a.tipo;color=ahora;puntos.Add(p);
    }
    cierra();return true;
}
void lipidos(D& e,V o,double longitud,double r,double profundidad,double corte){
    for(int i=0;i<=int(longitud/(2.25*r));i++)for(int j=0;j<=int(profundidad/(2.34*r));j++){
        double x=o.X+i*2.25*r-longitud*.5,y=o.Y-j*2.34*r;
        if(FMath::Abs(x-o.X)<corte&&y>o.Y-2.8)continue;
        double z=o.Z+.048*FMath::Sin(x*.92);
        for(int signo:{-1,1}){
            V p(x,y,z+signo*r*4.45);
            bol(e,p,r,signo>0?0xC18664:0xAC6758,7);
            for(int k:{-1,1})e.Tubo({p+V(.39*k,0.,0.)*r,p+V(.46*k,0.,-signo*3.9)*r},.206*r,0xA36A52,4);
        }
    }
}
void bomba(D& e,double f,bool captar,bool bloquear){
    const auto& m=datos();
    if(!m.ok){e.Dato(TEXT("Recurso"),TEXT("Falta la estructura 6JXH"),Rojo);return;}
    const double t=e.T;
    const double foco=bloquear?s(5.8,6.63,f)*(1.-s(7.26,8.,f)):captar?s(4.06,4.75,f):.0;
    const double L=.055;
    const V base(38,-34,-40);
    const V off(0.,0.,.33);
    auto p=[&](V a){return off+aUE(L*(a-base));};
    auto cardinal=[&](int i){return p(m.P[i]);};
    lipidos(e,V(.0,.82,-.79),15.8,.154,2.76,2.22);
    dibujaCadena(e,0,base,off,L,FRotator::ZeroRotator,foco>.88);
    dibujaCadena(e,1,base,off,L,FRotator::ZeroRotator);
    bol(e,cardinal(0),.151,K,14);
    V cs=cardinal(3),cs2=cardinal(6);
    for(int ell:{1,4}){
        e.Tubo({cardinal(ell),cardinal(ell+1),cardinal(ell+2)},.047,Crema,7);
        bol(e,cardinal(ell+2),.100,H,15);
    }
    // El inhibidor no se depositó en 6JXH. Marcador abstracto del sitio,
    // no un acoplamiento calculado, una ruta ni una afinidad de unión.
    double activa=bloquear?s(5.2,6.,f):.0, ligado=bloquear?s(6.,6.8,f):.0;
    V lig=V(-2.5,1.94,-4.33);
    if(bloquear){
        double paso=s(5.,5.54,f);
        lig=mix(V(-6.,2.,3.),lig,paso)+V(-1.62,0,0)*FMath::Sin(paso*UE_DOUBLE_PI);
        lig=mix(lig,cs+V(.04,.27,-.27),ligado);
        for(int i=0;i<5;i++){
            double u=2.*UE_DOUBLE_PI*i/5.+(1.-ligado)*t;
            bol(e,lig+V(.123*FMath::Sin(u),.021,.123*FMath::Cos(u)),.083,activa>.6?0xECB3ED:0xB5B7D5,10);
        }
        if(ligado>.94)e.Tubo({lig,cs},.046,0xECB3ED,8);
        if(f>6.06){
            marco(e,cs+V(0,.23,0),.48,Crema,t);
            e.Rotulo(cs,TEXT("Cys813   ·   azufre"),-1,2.1,H);
            e.Rotulo(cs2,TEXT("Cys892"),-1,-2.4,H);
        }
        e.Rotulo(lig,f<5.76?TEXT("Omeprazol   ·   símbolo"):TEXT("Forma activada   ·   esquema"),1,-2.33,0xECB3ED);
    }
    if(f<6.5||!bloquear){
        if(ligado<.55){
            flecha(e,V(-3.1,1.6,1.03),V(-3.1,1.6,-2.56),t*.42,H,.157);
            flecha(e,V(3.4,1.6,-2.56),V(3.4,1.6,1.03),t*.42,K,.154);
            e.Rotulo(V(-3.1,1.6,-1.89),TEXT("H⁺ hacia la luz"),-1,-2.,H);
            e.Rotulo(V(3.4,1.6,.92),TEXT("K⁺ hacia la célula"),1,1.1,K);
        }
        e.Rotulo(p(V(48,-27,-1)),TEXT("Cara del citoplasma"),-1,3.76,Tur);
        if(!bloquear)e.Rotulo(p(V(28,-28,-97)),TEXT("Subunidad β"),1,-3.6,0xD0ACDF);
    }else e.Rotulo(p(V(34.,-38.,-60.)),TEXT("Bomba inhibida"),1,2.66,Tur);
    e.Dato(TEXT("Rayos X    ·    2,5 Å"),TEXT("6JXH   ·   variante porcina"),Tur);
    e.Dato(TEXT("H⁺ / K⁺ ATPasa"),ligado>.8?TEXT("Menor secreción de H⁺"):TEXT("Energía del ATP"),H);
    e.Dato(TEXT("Interpretación"),bloquear?TEXT("Unión ilustrativa"):TEXT("Transporte ilustrativo"),Crema);
    V centro=mix(off,cs,foco);
    e.Camara(centro,42.-(bloquear?27.:11.)*foco,-90.+(1.-foco)*31.*FMath::Sin(.50*t)+8.*foco,7.+14.*FMath::Cos(.22*t));
}
void glandula(D& e,double f,bool barrera){
    double t=e.T;
    // Epitelio invaginado. Los perfiles laterales se doblan hacia la luz glandular.
    for(int fila=0;fila<3;fila++)for(int side:{-1,1}){
        for(int i=0;i<9;i++){
            double x=(1.35+.21*FMath::Sin(i*.66)+2.43*s(6.,8.46,i))*side;
            double z=-4.15+.80*i,y=-.93*fila;
            bool par=i==5&&side==1,principal=i<3;
            uint32 col=par?0xDE8168:principal?0x855580:0xAB5360;
            V a(x,y,z);
            e.Bola(a,V(.73,.57,.535),col,FRotator(0,0.,side*3.),12);
            bol(e,a+V(side*.11,.47,-.05),.207,0x632E59);
            if(fila==0)for(int j=0;j<4;j++)bol(e,a+V(-side*.51,.39,-.28+j*.179),.072,par?H:principal?Agua:Crema,7);
        }
        for(int j=0;j<6;j++){
            V p((3.35+.83*j)*side,-.93*fila,2.26+.145*FMath::Sin(.88*j));
            e.Bola(p,V(.52,.56,.83),0xAD6070,FRotator::ZeroRotator,12);
            bol(e,p+V(.01,.425,-.18),.175,0x623454,8);
            if(barrera||f>1.4)bol(e,p+V(.0,.34,.71),.38,0x6FB9AC,10);
        }
    }
    for(int i=0;i<63;i++){
        double a=i*2.4+t*.13;
        V p(FMath::Cos(a)*.54,FMath::Sin(a)*.68,6.9*cyc(t*.17+i*.319)-3.67);
        bol(e,p,.058+(i%4)*.013,(i%4)==0?Agua:H,7);
    }
    for(int j=0;j<36;j++){
        double x=-9.+.51*j,z=3.64+.12*FMath::Cos(x),y=.37*FMath::Sin(j*.87);
        if(barrera)bol(e,V(x,y,z),.13,Tur);
        bol(e,V(x+.2,y,4.6+.26*FMath::Sin(x+2.*t)),.075,H);
    }
    V foco(1.32,.6,-.15);
    if(barrera){
        e.Rotulo(V(4.,.12,4.55),TEXT("Contenido gástrico"),1,4.0,H);
        e.Rotulo(V(5.,.16,3.62),TEXT("Moco y bicarbonato"),1,.8,Tur);
        e.Rotulo(V(-5.,.37,2.3),TEXT("Epitelio"),-1,1.,Crema);
        e.Dato(TEXT("Gradiente local"),TEXT("Superficie menos ácida"));
        e.Camara(V(2.,0.,2.46),30.,-76.+9.*FMath::Sin(t*.44),15.5);
    }else{
        marco(e,foco,.92,H,t);
        e.Rotulo(foco,TEXT("Célula parietal"),1,2.1,H);
        e.Rotulo(V(-1.52,.26,-2.85),TEXT("Células principales"),-1,-3.,Agua);
        e.Rotulo(V(.0,.42,1.74),TEXT("Luz de la glándula"),-1,3.5,Tur);
        double v=s(1.46,2.,f);
        e.Camara(mix(V(0,0,.0),foco,v),44.-29.*v,-111.+v*22.,21.-21.*v);
        e.Dato(TEXT("Pared gástrica"),TEXT("Glándula   ·   esquema"));
    }
}

void secrecion(D& e,double f,bool refl){
    double t=e.T;
    // Parietal en corte. Mismo código de colores en todos los niveles.
    e.Bola(V(.0,-2.2,.02),V(6.1,1.98,3.41),0x974E54,FRotator::ZeroRotator,32);
    e.Bola(V(-3.12,-.13,-1.38),V(1.13,.62,.87),0x693865,FRotator(14,0,0),20);
    for(int i=0;i<18;i++){
        const double a=.11+i*.33;
        V p(4.59*FMath::Cos(a),-.52,2.54*FMath::Sin(a));
        e.Bola(p,V(.44,.29,.22),0xDA8545,FRotator(i*73.,12.,0.),10);
        e.Tubo({p+V(-.21,.25,-.05),p+V(-.09,.24,.06),p+V(.02,.24,-.06),p+V(.2,.23,.06)},.043,0x8B392B,5);
    }
    // Canalículo abierto hacia arriba. El capilar queda al lado opuesto.
    TArray<V> v;
    for(int j=0;j<74;j++){
        double x=-7.3+j*.20,z=2.43-.68*FMath::Exp(-x*x*.21)+.059*FMath::Sin(x*3.);
        V p(x,.36,z);v.Add(p);
        V punta=p+V(.12*FMath::Cos(1.7*x),0.,.48+.18*FMath::Sin(.2*j));
        e.Tubo({p,punta},.095,0xB5675B,6);
    }
    e.Tubo(v,.164,Tej,11);
    e.Tubo({V(-8,.28,-3.),V(-3.,.28,-2.85),V(3,.28,-3.1),V(8,.28,-3.12)},.147,Tej,13);
    e.Capa=1;e.Tubo({V(-8.,0,-4.21),V(8.,0,-4.21)},.67,0x852926,15);e.Capa=0;
    for(int i=0;i<8;i++)e.Hematie(V(16.*cyc(t*.157+i*.125)-8.,.14,-4.21),.48,.91,FRotator(i*32.,18.,23.));
    V o(0.,.94,1.84);
    if(datos().ok){
        for(int i:{0,1})dibujaCadena(e,i,V(35,-38,-57),o,.013,FRotator(0.,0.,180.));
    }else e.Bola(o,V(.65,.46,.91),Tur);
    for(int sign:{-1,1})for(int j=0;j<3;j++){
        double x=sign*3.7+.13*j;
        e.Bola(V(x,.95,2.39),V(.156,.2,.58),sign<0?Cl:K,FRotator(14.*j-15.,0.,12.),10);
    }
    for(double x:{.36,.81,1.26})e.Bola(V(x,.92,-3.03),V(.23,.26,.52),0x628590,FRotator::ZeroRotator,12);
    bool mueve=f>=3.||refl;
    V centro(-.22,.99,-.45);
    if(mueve){
        flecha(e,centro+V(-.96,0,-.15),o+V(-.56,.29,1.98),.28*t,H);
        flecha(e,o+V(.54,.30,1.94),centro+V(1.95,0,.8),.28*t,K);
        if(f>=5.&&!refl){
            flecha(e,V(3.84,1.36,.67),V(3.84,1.36,4.34),t*.32,K);
            flecha(e,V(1.16,1.36,-1.48),V(1.16,1.36,-4.12),t*.31,Agua);
            flecha(e,V(.38,1.36,-4.),V(.38,1.36,-1.47),t*.31,Cl);
            flecha(e,V(-3.46,1.36,.68),V(-3.46,1.36,4.33),t*.31,Cl);
        }
    }
    for(int i=0;i<50;i++){
        double x=14.6*cyc(.08*t+i*.577)-7.3;
        bol(e,V(x,1.-cyc(i*.916),3.59+1.17*cyc(i*.819+t*.13)),.073,i%2==0?H:Cl,7);
    }
    if(f>=3.&&f<4.&&!refl){
        for(int i=0;i<3;i++)bol(e,centro+V(-.64+i*.32,.1,-.24),.17,i==1?0x727D8B:0xE15A43,11);
        e.Rotulo(centro,TEXT("Anhidrasa carbónica"),-1,1.33,Tur);
        e.Dato(TEXT("En la célula parietal"),TEXT("CO₂ + H₂O ⇄ H⁺ + HCO₃⁻"),Agua);
    }else if(f>=5.&&f<6.&&!refl){
        e.Rotulo(V(1.19,1.33,-2.89),TEXT("Salida de HCO₃⁻"),1,-3.24,Agua);
        e.Rotulo(V(-3.46,1.3,2.6),TEXT("Salida de Cl⁻"),-1,2.,Cl);
        e.Rotulo(V(3.84,1.3,2.64),TEXT("Reciclaje de K⁺"),1,2.21,K);
        e.Dato(TEXT("Secreción"),TEXT("H⁺ y Cl⁻ hacia la luz"),H);
    }else if(f>=6.&&f<7.&&!refl){
        for(int j=0;j<4;j++){
            V p(-5.+j*2.97,1.46,-2.88);
            bol(e,p,.28,Crema);
            bol(e,p+V(.04,.25,-1.39*(1.-cyc(t*.39+j*.25))),.135,j==3?Rojo:Tur);
        }
        e.Rotulo(V(-2.,1.7,-2.94),TEXT("Señales estimulantes"),-1,-3.,Tur);
        e.Rotulo(V(3.91,1.7,-2.94),TEXT("Somatostatina"),1,-3.,Rojo);
        e.Dato(TEXT("Estimulan el sistema"),TEXT("Histamina   ·   gastrina   ·   ACh"));
    }else{
        e.Rotulo(V(2.17,.63,3.91),TEXT("Canalículo secretor"),1,3.8,H);
        e.Rotulo(V(-4.43,.36,-4.),TEXT("Capilar"),-1,-3.22,Rojo);
        e.Dato(TEXT("Célula parietal"),TEXT("Representación en corte"));
    }
    e.Rotulo(o,TEXT("Bomba de protones"),-1,3.42,Tur);
    if(f<3.&&!refl)e.Rotulo(V(-3.2,.36,-1.3),TEXT("Núcleo"),-1,-.3,Malva);
    double acerca=refl?s(3.53,4.,f):s(3.6,4.,f)*(1.-s(4.,5.,f));
    e.Camara(mix(V(0,0.,0.),o,acerca),42.-32.*acerca,-90.+13.8*FMath::Sin(t*.29),14.6*FMath::Cos(t*.21));
}
void sustrato(D& e,double f){
    double t=e.T;
    const auto& m=datos();
    double abre=s(8.83,10.27,f),llega=s(10.1,10.76,f),corta=s(11.26,11.88,f),sale=s(12.,12.78,f);
    V dis(0.,0.,0.);
    const V asp(10.35,21.76,11.58);
    if(m.ok&&llega>0.){
        // Cámara hacia la hendidura. Las dos cadenas laterales se dibujan por
        // separado y conservan sus coordenadas atómicas depositadas.
        auto q=FRotator(-11.,34.,-18.);
        dis=V(.0,-.61,-.19-5.5*(1.-llega+sale));
        double L=.152;
        dibujaCadena(e,2,asp,dis,L,q);
        for(int lado:{7,12}){
            TArray<V> brazo;
            for(int i=0;i<5;i++)brazo.Add(dis+aUE(q.RotateVector(m.P[lado+i]-asp))*L);
            e.Tubo({brazo[0],brazo[1],brazo[2],brazo[3]},.129,Crema,9);e.Tubo({brazo[2],brazo[4]},.12,Crema,9);
            for(int j:{3,4})bol(e,brazo[j],.192,Rojo,11);
            if(f>10.61&&f<11.85)e.Rotulo(brazo[3],lado==7?TEXT("Asp32"):TEXT("Asp215"),lado==7?1:-1,-2.56,Rojo);
        }
        e.Dato(TEXT("Pepsina humana · rayos X"),TEXT("1PSN    ·    2,2 Å"),Tur);
    }
    TArray<V> cade;
    V a{},b{};
    for(int i=0;i<76;i++){
        double u=(i-37.5)/37.5;
        double ang=i*1.73;
        V p(1.83*FMath::Sin(u*8.78)+.44*FMath::Cos(ang),1.89*FMath::Cos(u*8.78)+.45*FMath::Sin(ang),2.46*u+.22*FMath::Cos(ang));
        p=FRotator(8.,t*11.,13.).RotateVector(p)*1.27;
        V r(6.97*u,1.36+.56*FMath::Cos(i*.43+t*.61),.89*FMath::Sin(u*9.1)+.16*FMath::Sin(i*1.06+t));
        p=mix(p,r,abre);
        p.Z+=1.25*sale+corta*FMath::Abs(.45*FMath::Sin(i*.14));
        if(i<38)p.X-=corta*1.7;else p.X+=corta*1.7;
        if(i==38&&corta>0.){e.Tubo(cade,.091,0xB9745C,8);cade.Reset();}
        cade.Add(p);
        uint32 col=i%9==3?0x7D99F3:i%9==7?0xEF6357:0xE8AA74;
        if((i==16||i==39||i==52)&&f>8.4)col=H;
        bol(e,p,.158+.02*FMath::Sin(i*1.8),col,9);
        if(i==16)a=p;if(i==39)b=p;
        if(i==37&&f>10.44&&f<11.79)marco(e,p+V(.08,.36,.02),.54,Crema,t);
    }
    e.Tubo(cade,.091,0xC58A60,8);
    if(f<10.55){
        for(int i=0;i<53;i++){
            double u=i*7.3+t*.23;double radio=3.7+FMath::Sin(i*6.75+t*.56);
            V p(1.36*radio*FMath::Cos(u),2.4*FMath::Sin(i*.72+t*.66),radio*FMath::Sin(u));
            if(i==7)p=mix(p,b+V(0,.12,.2),s(8.23,8.89,f));
            bol(e,p,.084,H,8);
        }
        e.Rotulo(a,TEXT("Cadena de aminoácidos"),-1,-1.94,Crema);
        e.Rotulo(b,f<8.9?TEXT("Grupo ionizable"):TEXT("Grupo protonado"),1,2.68,H);
        e.Dato(TEXT("Desnaturalización"),abre>.58?TEXT("Se pierden contactos"):TEXT("La forma importa"),H);
        e.Dato(TEXT("Enlace peptídico"),TEXT("Cadena aún intacta"),Tur);
    }else{
        e.Rotulo(cade[17],corta>.43?TEXT("Fragmento peptídico"):TEXT("Sustrato ilustrativo"),1,2.83,Crema);
        if(corta>.43)e.Rotulo(a,TEXT("Fragmento peptídico"),-1,2.,Crema);
        if(f>10.9&&f<11.65){
            V w=V(.0,1.66,3.5-3.14*s(10.9,11.44,f));
            bol(e,w,.159,Rojo);for(int i:{-1,1})bol(e,w+V(i*.167,.111,.13),.092,0xC5E5EF);
            e.Rotulo(w,TEXT("Agua"),-1,3.21,Agua);
        }
        e.Dato(TEXT("Hidrólisis ilustrativa"),corta<.1?TEXT("Un enlace por cortar"):TEXT("Fragmentos más cortos"),Crema);
    }
    double zoom=s(10.47,11.14,f)*(1.-s(11.5,12.,f));
    e.Camara(V(.0,0.,-.12),39.-16.*zoom,-85.+18.*FMath::Sin(.13*t),15.+22.*zoom);
}

V recorrido(double u){
    // s0667, 1,5 mm. Ver trazado_gastrico.py para generar y auditar la guía.
    static const V puntos[81]={
V(4.5000,11.9526,270.5182),
V(4.5000,8.8051,268.2315),
V(4.5000,6.5716,265.0178),
V(4.5000,4.6807,261.5785),
V(4.5000,2.6305,258.2321),
V(4.5000,0.4696,254.9555),
V(4.5000,-1.7079,251.6898),
V(4.5000,-3.9039,248.4366),
V(4.5000,-6.1906,245.2468),
V(4.5000,-8.5227,242.0898),
V(4.5000,-10.7082,238.8304),
V(4.5000,-12.5802,235.3849),
V(4.5000,-13.9976,231.7269),
V(4.5001,-15.2477,228.0062),
V(4.5098,-16.4893,224.2827),
V(4.7090,-17.7454,220.5719),
V(5.4014,-19.1284,216.9684),
V(6.2470,-20.7091,213.4769),
V(7.0781,-22.0018,209.8728),
V(7.6158,-22.6142,206.0385),
V(8.3056,-23.3056,202.2403),
V(8.8928,-23.8928,198.4123),
V(9.0055,-24.0055,194.4919),
V(9.2068,-24.2122,190.5826),
V(9.8989,-25.0237,186.8131),
V(10.4099,-26.2137,183.1124),
V(10.4863,-27.4531,179.3898),
V(10.2046,-28.6892,175.6821),
V(8.8091,-29.8392,172.2327),
V(6.4540,-30.8286,169.2612),
V(3.9688,-31.7703,166.3744),
V(1.9968,-32.7094,163.1293),
V(0.5832,-33.5880,159.5757),
V(-0.8381,-34.2835,155.9899),
V(-1.4525,-34.4907,152.1353),
V(-1.4992,-34.4999,148.2107),
V(-1.5000,-34.5000,144.2856),
V(-1.5002,-34.5000,140.3606),
V(-1.5255,-34.4989,136.4357),
V(-1.7957,-34.4464,132.5228),
V(-2.1058,-33.9794,128.6486),
V(-1.7263,-33.0832,124.8492),
V(-1.5140,-32.1323,121.0489),
V(-1.4312,-31.1295,117.2558),
V(-0.9751,-29.8160,113.5919),
V(-0.2233,-28.4033,110.0082),
V(0.4338,-26.8915,106.4478),
V(1.1713,-25.0758,103.0491),
V(1.7728,-23.0057,99.7696),
V(2.6107,-20.9126,96.5585),
V(3.7687,-18.9938,93.3386),
V(5.2107,-17.2467,90.1343),
V(6.7937,-15.3557,87.0833),
V(8.5947,-13.3195,84.2560),
V(10.7759,-11.4271,81.6016),
V(13.2035,-9.6776,79.0617),
V(15.6431,-7.8649,76.5789),
V(17.9567,-5.8909,74.0994),
V(19.9919,-3.8821,71.4147),
V(21.8653,-2.4106,68.3101),
V(24.3271,-2.2525,65.2908),
V(27.5179,-2.7617,63.1035),
V(31.2742,-2.9855,62.0332),
V(35.0688,-2.9989,61.0365),
V(38.8191,-2.9523,59.8799),
V(42.4802,-2.3259,58.6764),
V(45.4936,-0.6213,56.8786),
V(47.9697,1.5267,54.7236),
V(50.2470,3.7869,52.4631),
V(52.4041,6.1049,50.1451),
V(54.1706,8.5791,47.6709),
V(55.1680,11.2530,44.9970),
V(55.4614,14.0179,42.2321),
V(55.4983,16.7932,39.4568),
V(55.5000,19.5686,36.6814),
V(55.5000,22.3440,33.9060),
V(55.5000,25.1194,31.1304),
V(55.5000,27.8909,28.3511),
V(55.5000,30.6132,25.5241),
V(55.5000,33.0311,22.4428),
V(55.5000,34.4354,18.8094)
    };
    double a=FMath::Clamp(u*80.,0.,80.);int i=FMath::Min(79,int(a));
    return mix(puntos[i],puntos[i+1],a-i);
}
// Recorte didáctico. Conservamos el contorno real de la TC y abrimos
// una ventana en la cara anterior para seguir el trayecto. El borde del
// recorte no representa el grosor ni la textura histológica de la pared.
struct FPared {
    TArray<V> v,n,reborde;
    TArray<int32> i;
    void preparar(const TArray<V>& vertices,const TArray<V>& normales,const TArray<int32>& indices){
        if(i.Num()||vertices.IsEmpty())return;
        TArray<double> dist;
        for(V p:vertices){
            double d=1.e10;
            for(int j=0;j<80;j++){
                V a=recorrido(j/80.),b=recorrido((j+1)/80.);
                V u=b-a;u.Y=0;
                double t=FMath::Clamp(V::DotProduct(p-a,u)/FMath::Max(.001,u.SizeSquared()),0.,1.);
                V q=mix(a,b,t);
                V w=p-q;
                double radio=7.4+13.8*s(56.,71.,j+t);
                double x=FMath::Sqrt(w.X*w.X+w.Z*w.Z)-radio;
                d=FMath::Min(d,FMath::Max(x,-w.Y-.45));
            }
            dist.Add(d);
        }
        for(int k=0;k+2<indices.Num();k+=3){
            int b=v.Num();
            for(int j=0;j<3;j++){
                int ia=indices[k+j],ib=indices[k+(j+1)%3];
                double x=dist[ia],y=dist[ib];
                if(x>=0){v.Add(vertices[ia]);n.Add(normales[ia]);}
                if((x>=0)!=(y>=0)){
                    double u=x/(x-y);
                    V cruce=mix(vertices[ia],vertices[ib],u);
                    v.Add(cruce);reborde.Add(cruce);
                    n.Add(mix(normales[ia],normales[ib],u).GetSafeNormal());
                }
            }
            for(int j=b+2;j<v.Num();j++){
                i.Add(b);i.Add(j-1);i.Add(j);
                i.Add(b);i.Add(j);i.Add(j-1);
            }
        }
    }
};
void ventana(A& a,V origen,double L){
    static FPared pared[2];
    auto& e=a.E;
    for(int j=0;j<2;j++){
        const TCHAR* id=j?TEXT("stomach"):TEXT("esophagus");
        if(auto* o=a.TC.Busca(id)){
            auto& m=pared[j];m.preparar(o->V,o->N,o->I);
            e.Superficie(m.v,m.n,m.i,j?0xC76251:0xA76154,-origen*L,V(L));
            const auto& borde=m.reborde;
            for(int k=0;k+1<borde.Num();k+=2){
                V x=(borde[k]-origen)*L,y=(borde[k+1]-origen)*L;
                if((x-y).Size()>.0001)e.Tubo({x,y},.37*L,0xE99B74,6);
            }
        }
    }
}
void anatomia(A& a,double f,bool refl,bool sondaje){
    auto& e=a.E;const V cardias=recorrido(.73475);
    double paso=s(.1,.85,f),t=e.T;
    V origen=refl?cardias:sondaje?V(23.,10.,89.):V(26.,4.,114.);
    double L=refl?.087:.034;
    auto p=[&](V q){return (q-origen)*L;};
    auto v=[&](double u){return p(recorrido(u));};
    if(!refl&&!sondaje&&f<.41){
        e.Capa=1;
        for(auto id:{TEXT("spleen"),TEXT("liver"),TEXT("aorta")})a.TC.Dibujar(e,id,origen,V(L),0x636D8A);
        e.Capa=0;
    }
    ventana(a,origen,L);
    V foco=V::ZeroVector;
    double avance=s(.40,1.,f);
    double dist=48.,yaw=-119.+37.*paso;
    if(sondaje){
        TArray<V> guia;
        double pos=.53+.47*s(.23,1.,f);
        for(int j=0;j<82;j++)guia.Add(v(pos*j/81.));
        e.Tubo(guia,.043,0x8FAFA8,10);bol(e,v(pos),.124,H,14);
        if(f<1.95){
            e.Rotulo(v(pos),pos<.73475?TEXT("Paso por el esófago"):TEXT("Sensor gástrico"),-1,.96,H);
            e.Rotulo(v(.73475),TEXT("Unión gastroesofágica"),1,1.87,Tur);
        }
        marco(e,v(pos),.31,H,t);
        e.Dato(TEXT("Registro de pH"),TEXT("Ubicación ilustrativa"),H);
        foco=V(4.89,0.,-1.25);dist=41.;yaw=-85.+5.*FMath::Sin(t*.21);
    }else if(refl){
        const double q=refl&&f>=8.?f-7.:f;
        const double onda=cyc(q*.79);
        double libre=s(.7,1.,q)*s(.03,.21,onda)*(1.-s(.6,.85,onda));
        V u=v(.73475);
        // Banda muscular ilustrativa y función antirreflujo sobre la unión de la TC.
        for(int k=0;k<3;k++){
            TArray<V> anillo;
            for(int j=0;j<=42;j++){
                double ang=UE_DOUBLE_PI*j/21.;
                anillo.Add(u+V((.83+.37*libre)*FMath::Cos(ang),(.67+.38*libre)*FMath::Sin(ang),.12*k+.24*FMath::Cos(ang)));
            }
            e.Tubo(anillo,.074,0xB66A68,7);
        }
        if(q>.71){
            for(int j=0;j<27;j++){
                double w=cyc(onda-j*.0085);
                if(w>.73)continue;
                const double n=.943-.41*s(.02,.61,w)*s(.71,.91,q);
                V b=v(n)+V(.15*FMath::Sin(2.6*j),.16*FMath::Cos(2.21*j),0.);
                bol(e,b,.136,f>=8.?Agua:H,9);
            }
        }
        e.Rotulo(u,TEXT("Barrera antirreflujo"),-1,-1.66,Crema);
        e.Rotulo(v(.606),TEXT("Esófago"),-1,3.56,0xE8B182);
        e.Rotulo(v(.93),TEXT("Estómago"),1,-2.67,0xF7AA92);
        e.Dato(TEXT("TC   ·   s0667"),TEXT("Unión gastroesofágica"));
        e.Dato(TEXT("Movimiento recreado"),f>=8.?TEXT("Puede persistir"):q>.7?TEXT("Reflujo"):TEXT("Barrera cerrada"),f>=8.?Agua:H);
        if(f>=8.)e.Dato(TEXT("Tras inhibir la bomba"),TEXT("Contenido menos ácido"),Agua);
        foco=V(.41,.0,.5+1.16*s(.88,1.44,q));dist=39.-8.5*s(.6,1.87,q)+7.*s(2.,2.93,q);
        yaw=-84.+FMath::Sin(t*.21)*20.;
    }else{
        const double u=.04+.96*paso;
        for(int j=0;j<17;j++)bol(e,v(FMath::Max(.0,u-j*.0046)),.056+.12*FMath::Sin(.19*j),H,9);
        V punto=v(u);marco(e,punto,.396,H,t);
        e.Rotulo(punto,TEXT("Alimento   ·   trayecto ilustrativo"),-1,1.1,H);
        if(f<.73)e.Rotulo(v(.42),TEXT("Esófago"),1,3.37,Crema);
        e.Rotulo(p(V(66.,60.,37.)),TEXT("Estómago"),1,-3.7,0xF7A588);
        e.Dato(TEXT("Tomografía   ·   s0667"),TEXT("Ventana ilustrativa"));
        foco=mix(V(0.,0.,0.),v(.95),avance);dist=48.-36.2*avance;
    }
    e.Camara(foco,dist,yaw,9.*FMath::Sin(.47*t));
}
void regular(A& a,double f){
    auto& e=a.E;const double t=e.T;
    // Pulmones, riñones y estómago en el mismo espacio de referencia.
    const V origen(0.,0.,104.);const double L=.026;
    auto p=[&](V x){return (x-origen)*L;};
    for(auto id:{TEXT("lung_upper_lobe_right"),TEXT("lung_lower_lobe_right"),TEXT("lung_middle_lobe_right"),TEXT("lung_lower_lobe_left"),TEXT("lung_upper_lobe_left")})
        a.TC.Dibujar(e,id,origen,V(L),f>=15.&&f<16.?0xC97673:0x905866);
    for(auto id:{TEXT("kidney_left"),TEXT("kidney_right")})a.TC.Dibujar(e,id,origen,V(L),f>=16.?0xDD7157:0x923C42);
    a.TC.Dibujar(e,TEXT("stomach"),origen,V(L),0xDE9567);
    a.TC.Dibujar(e,TEXT("aorta"),origen,V(L),0xB13635);
    TArray<V> cap={V(-4.1,2.8,.3),V(-5.4,3.1,-.62),V(-5.6,2.9,-2.6),V(-4.9,2.8,-3.45),V(-3.6,2.7,-3.85)};
    e.Capa=1;e.Tubo(cap,.47,0x9F4B4B,13);e.Capa=0;
    for(int j=0;j<10;j++){
        double u=cyc(t*.202+j*.1)*4.;int i=FMath::Min(3,int(u));
        V v=mix(cap[i],cap[i+1],u-i);
        if(j%2==0)e.Hematie(v,.34,.97,FRotator(9.,j*21.,24.));
        else bol(e,v+V(.18,.15,0.),.107,Agua,9);
    }
    e.Rotulo(cap[2],TEXT("Sangre   ·   ampliación"),-1,-1.91,Agua);
    e.Rotulo(p(V(62.,54.,24.)),TEXT("Estómago"),1,-2.24,H);
    if(f<16.){
        e.Rotulo(p(V(-73.,41.,203.)),TEXT("Eliminación de CO₂"),-1,3.59,Tur);
        if(f>15.)for(int j=0;j<18;j++){
            double w=cyc(t*.33+j*.174);
            bol(e,p(V(-81.,22.,176.))+V(1.84*w,1.03,2.41*w)+V(.16*FMath::Sin(j*.6),0.,0.),.066,Tur);
        }
    }else{
        if(auto* lado=a.TC.Busca(TEXT("kidney_right")))e.Rotulo(p(lado->Centro),TEXT("Riñón   ·   manejo de ácido"),-1,-3.45,Crema);
    }
    e.Dato(TEXT("pH arterial   ·   modelo"),FString::Printf(TEXT("%.2f"),e.Flujo.PH),Agua);
    e.Dato(TEXT("CO₂ arterial   ·   modelo"),FString::Printf(TEXT("%.1f mmHg"),e.Flujo.PCO2),Tur);
    e.Dato(TEXT("Amortiguador"),TEXT("CO₂ / HCO₃⁻"),Crema);
    const double z=s(15.55,16.59,f);e.Camara(V(-.08,0.,.18-1.14*z),45.-7.*z,-101.+21.*FMath::Sin(.21*t),10.);
}
}
void AstraGastrico(FAstraAtlas& a){
    using namespace AstraEstomago;
    auto& e=a.E;double f=e.Frase+e.Fase;
    if(e.Id==TEXT("v_digestivo_ph")){
        if(f<9.)anatomia(a,f,false,true);
        else bomba(e,6.9,false,true);
        return;
    }
    if(e.Id==TEXT("v_digestivo_reflujo")){
        if(f<3.||f>=8.)anatomia(a,f,true,false);
        else if(f<4.)secrecion(e,f,true);
        else bomba(e,f,false,f>=5.);
        return;
    }
    if(f<1.)anatomia(a,f,false,false);
    else if(f<2.)glandula(e,f,false);
    else if(f>=4.&&f<5.)bomba(e,f,true,false);
    else if(f<8.)secrecion(e,f,false);
    else if(f<13.)sustrato(e,f);
    else if(f<14.)glandula(e,f,true);
    else regular(a,f);
}

void AstraPanelPH(FAstraPintor& p,double iz,double t,double an,double b){
    auto& a=p.A;double q=a.E.Frase+a.E.Fase;
    bool estudio=a.Cap().Id==TEXT("v_digestivo_ph");
    bool escala=(a.Cap().Id==TEXT("v_digestivo_acido")&&a.E.Frase==7);
    if((!estudio&&!escala)||!a.Panel.IsEmpty()||!a.VerCapas)return;
    const bool cine=a.VistaLimpia;
    if(escala){
        double w=FMath::Min(652.,an*.64),x=iz+(an-w)*.5,y=t+(cine?108.:60.);
        double f=a.SondaPH>=0.?a.SondaPH:3.-FMath::SmoothStep(7.36,7.76,q);
        double ratio=FMath::Pow(10.,3.-f);
        p.Caja(x,y,w,122,p.Fondo,.96f);
        p.Txt(x+18,y+12,FString::Printf(TEXT("pH    %.1f"),f),16,p.Oro,true,110);
        FString r=ratio<.1?FString::Printf(TEXT("%.3f"),ratio):FString::Printf(TEXT("%.2f"),ratio);
        p.Txt(x+145,y+14,TEXT("Actividad de H⁺ respecto a pH 3     ")+r+TEXT(" ×"),13,p.Blanco,true,w-175,2);
        p.Caja(x+25,y+59,w-50,4,p.Linea);p.Caja(x+25,y+59,(f-1.)*(w-50)/5.,4,p.Oro);
        for(int j=0;j<6;j++){
            double xx=x+25+j*(w-50)/5.;
            p.Caja(xx-1,y+54,2,13,p.Gris);
            p.Txt(xx-15,y+69,FString::FromInt(j+1),11,p.Gris,true,30,1);
        }
        p.Caja(x+21+(f-1.)*(w-50)/5.,y+49,8,23,p.Blanco);
        p.Txt(x+17,y+94,cine?TEXT("Cada unidad de pH equivale a un factor de diez."):TEXT("Arrastrá sobre la escala para comparar la acidez."),11,p.Menta,true,w-134);
        if(!cine){
            p.Hit(x+25,y+41,w-50,46,TEXT("ph.nivel"));
            p.Boton(x+w-116,y+88,102,29,TEXT("Automático"),TEXT("ph.auto"),a.SondaPH<0,10);
        }
        return;
    }
    if(q>=9.)return;
    double w=FMath::Min(725.,an*.497),x=iz+an-w-41.,y=t+(cine?125.:65.);
    double ht=FMath::Min(503.,b-y-82.);
    double k=ht/465.;
    auto Y=[&](double i){return y+i*k;};
    p.Caja(x,y,w,ht,p.Fondo,.974f);
    p.Caja(x,y,4,ht,p.Menta);
    p.Txt(x+26,Y(17),TEXT("ESTÓMAGO     /     ENSAYO EN VOLUNTARIOS SANOS"),11,p.Menta,true,w-49);
    p.Txt(x+25,Y(47),q<3.?TEXT("Cada seis segundos, durante un día"):q<6.?TEXT("El valor central de las lecturas"):TEXT("Tiempo con pH inferior a cuatro"),20,p.Blanco,true,w-51);
    const double x0=x+37.,xr=x+w-37.,dx=xr-x0;
    if(q<3.){
        p.Parrafo(x+26,Y(104),w-52,q<1.?TEXT("Un sensor situado en el estómago registra acidez gástrica. Para estudiar el ascenso del contenido hay que observar el esófago."):TEXT("Participaron 16 personas distribuidas en dos grupos. El registro de cada día cubrió 24 horas."),14,p.Gris,3);
        bool dia=q>=2.;
        for(int i=0;i<=(dia?24:10);i++){
            double u=double(i)/(dia?24.:10.),xx=x0+dx*u;
            p.Caja(xx-1,Y(223),2,k*24,p.Linea);
            if(!dia||i%4==0)p.Txt(xx-22,Y(255),FString::FromInt(i*(dia?1:6)),11,p.Gris,true,44,1);
        }
        p.Caja(x0,Y(234),dx,2,p.Gris);
        double pos=FMath::Fractional(a.Tiempo*.105);
        p.Caja(x0+dx*pos-3,Y(212),6,k*45,p.Menta);
        p.Txt(x0,Y(285),dia?TEXT("Horas  ·  cada intervalo contiene 600 lecturas"):TEXT("Segundos  ·  diez intervalos de seis segundos"),12,p.Blanco,true,dx);
        p.Txt(x0,Y(329),dia?TEXT("86.400 s  ÷  6 s  =  14.400 lecturas"):TEXT("Reloj de muestreo"),17,p.Oro,true,dx);
        p.Txt(x0,Y(375),TEXT("Rejilla de tiempos calculada. No se dispone de la serie original."),11,p.Gris,false,dx);
    }else if(q<4.){
        p.Parrafo(x+26,Y(103),w-52,TEXT("Ordenamos las mediciones de menor a mayor. Si hay dos lugares centrales, promediamos los valores que ocupan esos lugares."),14,p.Gris,3);
        const double uu=FMath::SmoothStep(3.12,3.52,q);
        const int orden[8]={4,1,6,3,7,0,5,2};
        for(int i=0;i<8;i++){
            double X=x0+dx*(.5+FMath::Lerp(double(orden[i]),double(i),uu))/8.;
            bool central=i==3||i==4;
            p.Caja(X-12,Y(318-11*i),24,(16.+11*i)*k,central?p.Oro:0x52778C);
            if(central)p.Txt(X-24,Y(344),FString::FromInt(i+1),13,p.Oro,true,48,1);
        }
        p.Txt(x0,Y(377),TEXT("Ejemplo con ocho posiciones. Los lugares 4 y 5 quedan en el centro."),11,p.Gris,true,dx);
    }else{
        bool tiempo=q>=6.;
        bool segundo=(q>=(tiempo?7.34:4.58)||(!cine&&a.SondaPH>=0.))&&a.CompararPH;
        const int n=tiempo?5:7;
        double valor[]={tiempo?.89:1.7/7.,tiempo?.35:4.6/7.};
        p.Txt(x+26,Y(97),tiempo?TEXT("Porcentaje medio del día con pH < 4"):TEXT("Mediana de pH intragástrico en 24 horas"),13,p.Gris,true,w-58);
        for(int j=0;j<2;j++){
            double yy=Y(173+j*87);
            if(j&&!segundo)continue;
            uint32 col=j?p.Menta:p.Oro;
            p.Txt(x0,yy-34*k,j?TEXT("Día 7   /   omeprazol"):TEXT("Día 0   /   antes"),12,p.Blanco,true,dx*.67);
            p.Txt(x0+dx*.71,yy-37*k,tiempo?(j?TEXT("35 %"):TEXT("89 %")):(j?TEXT("4,6"):TEXT("1,7")),15,col,true,dx*.29,2);
            p.Caja(x0,yy,dx,tiempo?16:4,p.Linea);
            p.Caja(x0,yy,dx*valor[j],tiempo?16:4,col);
            if(!tiempo)p.Caja(x0+dx*valor[j]-4,yy-9,8,22,col);
        }
        for(int i=0;i<=n;i++){
            double xx=x0+dx*i/n;
            p.Caja(xx,Y(283),1,8,p.Gris);
            p.Txt(xx-23,Y(296),FString::FromInt(i*(tiempo?20:1)),11,p.Gris,false,46,1);
        }
        p.Txt(x0,Y(335),segundo?(tiempo?TEXT("54 puntos porcentuales menos"):TEXT("La mediana aumentó 2,9 unidades de pH")):TEXT("Grupo de menor dosis del ensayo"),16,p.Blanco,true,dx);
        p.Txt(x0,Y(377),TEXT("Resumen del grupo de menor dosis. No predice la respuesta individual."),11,p.Gris,true,dx);
        if(!cine)p.Boton(xr-163,Y(413),160,34,segundo?TEXT("Ocultar día 7"):TEXT("Comparar día 7"),TEXT("ph.compara"),segundo,10);
    }
    p.Caja(x+20,Y(401),w-42,1,p.Linea);
    p.Txt(x+26,Y(421),TEXT("Referencia   ·   PMID 9305485"),11,p.Menta,true,w-220);
}

