#include "AstraPepsina.h"

// Las viñetas de química usan topología y escala de dibujo. Sólo las escenas de
// AstraCintasDigestivas muestran distancias de los cristales en angstroms.
namespace AstraTransformacion {
using D=FAstraProteinas;
using V=FVector;
using E=FAstraDibujo;
constexpr uint32 C=0xA7B5CD,N=0x537DF5,O=0xF85B56,H=0xEDFAFF,
    Oro=0xF7B859,Mar=0x38BFAF,Violeta=0xAA79D9,Azul=0x508CCA,Rosa=0xEB7396;
static V P(double x,double z,double y=0.){return V(x,y,z);}
static void Rotular(D& d,V p,const TCHAR* t,uint32 c,int lado=0){d.Notas.Add({p,t,c,lado});}
static void At(E& e,const V& p,double r,uint32 col){e.Bola(p,V(r),col,FRotator::ZeroRotator,14);}
static void Palo(E& e,V a,V b,double r,uint32 c){if(!a.Equals(b,.002))e.Tubo({a,b},r,c,11);}
static void Enlace(E& e,V a,V b,uint32 i,uint32 j,double r=.109){
    const V centro=(a+b)*.5;
    Palo(e,a,centro,r,i);Palo(e,centro,b,r,j);
}
static void Doble(E& e,V a,V b,uint32 i,uint32 j,double sep=.126){
    V v=V::CrossProduct(b-a,V::RightVector).GetSafeNormal()*sep;
    Enlace(e,a+v,b+v,i,j,.071);Enlace(e,a-v,b-v,i,j,.071);
}
static void Cerca(E& e,V a,V b,uint32 c,double r=.063,int n=7){
    for(int i=1;i<n;i++)At(e,FMath::Lerp(a,b,double(i)/n),r,c);
}
static double Suave(double f,double a=.15,double b=.81){return FMath::SmoothStep(a,b,f);}
static void Vista(D& d,double r,double z=0.,double x=0.,double giro=0.,double pendiente=.07){
    d.Vista.Centro=P(x,z);d.Vista.Ojo=V(giro,1.,pendiente).GetSafeNormal();
    d.Vista.Arriba=V::UpVector;d.Vista.R=r;
}
// R–COO− y R–COOH. Las dos uniones C–O deslocalizadas del carboxilato
// se dibujan equivalentes. Se alternan estados, sin sugerir medio protón.
static void Carga(D& d,E& e){
    const FString& k=d.PasoActual().Id;
    const double f=d.Fase;
    const bool neutra=d.PH<4.||(FMath::Abs(d.PH-4.)<.001&&f>.55);
    const bool vecina=k==TEXT("negativo")||k==TEXT("proton")||k==TEXT("contexto");
    const double u=vecina?(k==TEXT("negativo")?Suave(f,0.,.44):1.):0.;
    Vista(d,3.72,.13,-.55,(.5-f)*.28,.158);
    const V cc=P(-1.55,.3),r=cc+P(-1.5,.03,.16);
    const V oa=cc+P(.64,1.08,.12),ob=cc+P(.64,-1.08,-.12);
    const V h=ob+P(.969,.146,.06);
    const V a=r+P(-.66,-.98,-.86),b=a+P(-1.35,.08,-.45);
    Enlace(e,a,b,C,Mar);Enlace(e,r,a,Mar,C);Enlace(e,r,cc,C,C);
    At(e,b,.49,Mar);At(e,a,.396,C);At(e,r,.38,C);At(e,cc,.39,C);
    if(neutra){
        Doble(e,cc,oa,C,O);Enlace(e,cc,ob,C,O);
        At(e,h,.254,H);Enlace(e,ob,h,O,H,.088);
    }else{
        Enlace(e,cc,oa,C,O);Enlace(e,cc,ob,C,O);
        Cerca(e,cc+P(-.214,.122),oa+P(-.214,.122),C,.06,7);
        Cerca(e,cc+P(-.214,-.122),ob+P(-.214,-.122),C,.06,7);
    }
    At(e,oa,.39,O);At(e,ob,.39,O);
    Rotular(d,r,TEXT("Cadena lateral"),Mar,-1);
    Rotular(d,cc,neutra?TEXT("COOH  ·  neutro"):TEXT("COO−  ·  negativo"),0xFF9174,-1);
    if(neutra)Rotular(d,h,TEXT("H unido al oxígeno"),H,1);
    if(vecina){
        const V nn=P(4.9-2.66*u,.67,.41);
        const V lado=nn+P(1.34,.45,.32);
        Enlace(e,nn,lado,N,C);
        At(e,nn,.434,N);At(e,lado,.4,C);
        const V dir=(lado-nn).GetSafeNormal();
        const V base=(oa-nn)-dir*((oa-nn)|dir);
        for(int i=0;i<3;i++){
            const V hid=nn-dir/3.+.943*base.GetSafeNormal().RotateAngleAxis(120.*i,dir);
            Enlace(e,nn,hid,N,H,.085);At(e,hid,.218,H);
        }
        if(!neutra)Cerca(e,oa,nn,Oro,.055,15);
        Rotular(d,nn,TEXT("Amonio  ·  positivo"),0x8AB5FF,1);
        if(k==TEXT("contexto")){
            for(int i=0;i<6;i++){
                const double t=2.*PI*i/6.+.35*f;
                const V p=P(4.15*FMath::Cos(t),2.87*FMath::Sin(t),-2.+.45*FMath::Sin(t*3.-f));
                At(e,p,.276,0xC06571);
                for(int j=-1;j<=1;j+=2){
                    const V auxiliar=p+P(.54*j,.41,.1).RotateAngleAxis(t*53.,V::RightVector);
                    At(e,auxiliar,.16,0xBCD7DC);Palo(e,p,auxiliar,.07,0x8AA5C5);
                }
                if(i==1)Rotular(d,p,TEXT("Agua"),0xB6DCF4,1);
            }
        }
    }else Rotular(d,oa,TEXT("Oxígeno"),0xFF8176,1);
}


// El péptido de activación oculta la hendidura. La ilustración no toma
// el precursor de otra especie ni lo registra como si fuera el cristal humano.
static void Activar(D& d,E& e){
    const double f=d.Fase,u=Suave(f,.14,.61),v=Suave(f,.55,.94);
    Vista(d,4.38,.38,0.,-.21+.34*f,.318);
    for(int lado:{-1,1}){
        const uint32 cara=lado<0?Mar:Azul;
        for(int i=0;i<36;i++){
            const double t=i*2.39996;
            const double z=1.-(2.*i+1.)/36.,rho=FMath::Sqrt(1.-z*z);
            const V q=P(lado*(2.67+.71*z)+1.85*rho*FMath::Cos(t),-.46+2.0*z,1.85*rho*FMath::Sin(t));
            e.Bola(q,V(.73+.09*FMath::Cos(2.*t),.72,.78),i%4?cara:(lado<0?0x309688:0x466C9C),FRotator::ZeroRotator,11);
        }
    }
    e.Bola(P(0.,-1.97,-.34),V(2.77,1.62,1.09),0x3D7999);
    for(int lado:{-1,1}){
        V base=P(1.36*lado,-1.,.41);
        V ox=P(.84*lado,-.21,.31);
        At(e,base,.385,C);Enlace(e,base,ox,C,O);At(e,ox,.378,O);
    }
    const V p0=P(-3.2,-.18,2.04);
    TArray<V> tapa;
    for(int i=0;i<=18;i++){
        const double t=i/18.;
        const V p=P(-2.78+6.*t,.63+1.05*FMath::Sin(t*PI)+.36*FMath::Sin(4.*PI*t),1.69-.99*FMath::Sin(PI*t)+.48*FMath::Cos(t*6.*PI));
        V q=p0+(p-p0).RotateAngleAxis(-21.*u,V::RightVector)+P(-2.09*v,2.13*v,v);
        tapa.Add(q);
        At(e,q,.329+.043*FMath::Cos(5.*i),i%3?Oro:0xE9A365);
    }
    if(v<.05)Palo(e,p0,tapa[0],.207,Oro);
    e.Tubo(tapa,.284,0xD58337,12);
    Rotular(d,tapa[7],v<.1?TEXT("Segmento de activación"):TEXT("Segmento separado"),Oro,-1);
    Rotular(d,P(.84,-.21,.31),v<.1?TEXT("Sitio de corte de sustratos"):TEXT("Sitio accesible"),0xFF9593,1);
    Rotular(d,P(3.36,-1.45,1.9),v<.1?TEXT("Pepsinógeno"):TEXT("Pepsina"),0x8EBBFF,1);
}
// Un segmento de la cadena se mueve como un cuerpo rígido respecto de otro.
// La bisagra conserva todas las longitudes de trazo hasta la escisión.
static void Cadenas(D& d,E& e){
    const auto& k=d.PasoActual().Id;
    const bool parcial=d.PasoActual().Modo==TEXT("plegado");
    const bool corte=k==TEXT("corte");
    double f=d.Fase;
    const double abrir=parcial?(k==TEXT("estructura")?Suave(f):k==TEXT("separar")?1.:0.):
        corte?1.:k==TEXT("desplegar")?.11+.89*Suave(f):.11*Suave(f,.46,.94);
    const double separar=corte?Suave(f,.42,.85):0.;
    Vista(d,4.64+.66*abrir,.12-.72*abrir,0.,-.20+.43*f,.25-.12*f);
    const V a=P(0.,-2.2);
    TArray<V> iz,der;
    for(int i=0;i<46;i++){
        double t=i/45.,s=t*PI*5.4;
        double x=2.5+1.18*FMath::Sin(s);
        double y=1.26*FMath::Cos(s);
        double z=-1.63+4.61*t;
        V q=P(-x,z,y);
        if(i<4)q=FMath::Lerp(a,q,i*.25);
        iz.Add(q-P(separar*1.56,0.));
        V r=P(x,z,-y);
        if(i<4)r=FMath::Lerp(a,r,i*.25);
        if(parcial){
            // Recorremos la cadena conservando la longitud de cada segmento.
            if(i==0)r=a;
            else{
                V anterior=P(-iz[i-1].X,iz[i-1].Z,-iz[i-1].Y);
                V salto=r-anterior;
                V orient=FMath::Lerp(salto.GetSafeNormal(),P(1.,.63*FMath::Sin(i*.32),.33*FMath::Cos(i*.22)).GetSafeNormal(),.245*abrir).GetSafeNormal();
                r=der.Last()+orient*salto.Size();
            }
        }else r=a+(r-a).RotateAngleAxis(46.*abrir,V::RightVector)+P(1.56*separar,0.);
        der.Add(r);
    }
    auto tubo=[&](const TArray<V>& camino,uint32 col){
        e.Tubo(camino,.19,col,11);
        for(int i=1;i<camino.Num();++i){
            const V v=camino[i];
            At(e,v,.255,col);
            if(i%2){
                const V rama=v+P(.58*FMath::Sin(i*1.93),.46*FMath::Cos(i*.64),.71*FMath::Cos(i*1.93));
                Enlace(e,v,rama,col,i%5?col:0xB67EC4,.105);
                At(e,rama,i%3?.251:.315,i%5?col:0xB67EC4);
            }
        }
    };
    tubo(iz,Mar);tubo(der,Azul);
    if(parcial){
        Rotular(d,iz[28],TEXT("Región más estructurada"),Mar,-1);
        Rotular(d,der[35],abrir>.55?TEXT("Mayor despliegue"):TEXT("Segunda región"),0x85BEFA,1);
        return;
    }
    const V aa=iz[29],bb=der[29];
    const V ac=aa+P(.78,.1,.01);
    const V bc=bb+P(-.78,.1,.01).RotateAngleAxis(46.*abrir,V::RightVector);
    Enlace(e,aa,ac,Mar,O);Enlace(e,bb,bc,Azul,N);At(e,ac,.387,O);At(e,bc,.39,N);
    if(abrir<.046)Cerca(e,ac,bc,Oro,.076);
    else {
        const V h=ac+P(.456,.19);
        Enlace(e,ac,h,O,H,.082);At(e,h,.187,H);
    }
    if(corte){
        At(e,iz[0],.33,Oro);At(e,der[0],.33,Oro);
        if(separar>.054){
            Rotular(d,iz[0],TEXT("Extremo nuevo"),Oro,-1);Rotular(d,der[0],TEXT("Extremo nuevo"),Oro,1);
        }else Rotular(d,iz[0],TEXT("Enlace por cortar"),Oro,-1);
    }else{
        Rotular(d,ac,abrir>.046?TEXT("Grupo neutro"):TEXT("Carga negativa"),0xFA9D85,-1);
        Rotular(d,bc,TEXT("Carga positiva"),0x92A9FE,1);
        Rotular(d,iz[0],TEXT("Cadena continua"),Oro,-1);
    }
    Rotular(d,iz.Last(),TEXT("Un extremo"),Mar,-1);Rotular(d,der.Last(),TEXT("Otro extremo"),0x92B6F8,1);
}

// Balance ilustrado de una hidrólisis. El grupo que proviene del agua
// termina en el extremo carboxilo. Los H sólo representan el balance global,
// sin asignar a un protón una trayectoria medida ni una identidad isotópica.
static void Hidrolizar(D& d,E& e){
    const auto& k=d.PasoActual().Id;
    double f=d.Fase;
    bool entrada=k==TEXT("sustrato"),paso=k==TEXT("reaccion"),salida=k==TEXT("salida");
    double acercar=entrada?1.-Suave(f,0.,.65):0.;
    double ataque=entrada?0.:paso?Suave(f,.13,.78):1.;
    double romper=entrada||paso?0.:salida?1.:Suave(f,.07,.51);
    double liberar=salida?Suave(f):0.;
    double u=entrada?Suave(f):paso?1.:salida?.62*(1.-liberar):1.-.38*romper;
    Vista(d,5.03-1.54*u,.04+1.27*liberar,.02,.11-.21*u,.24-.28*u);
    const V caida=P(0.,acercar*2.33,-acercar*.9);
    V iz=caida+P(-1.43*romper-1.59*liberar,.43*romper+2.72*liberar,-.73*liberar);
    V de=caida+P(1.43*romper+1.59*liberar,.43*romper+2.72*liberar,.77*liberar);
    // R–C(=O)–NH–R' y una configuración tetraédrica esquemática.
    double inter=ataque*(1.-romper);
    const V cc=P(-.67,.46,.05)+iz+P(.0,-.06*inter,.21*inter);
    const V o=cc+P(-.58-.04*inter,1.094+.06*inter,-.24*inter);
    const V ri=cc+P(-.93,-1.16+.29*inter,-.17-.74*inter);
    const V nn=P(.67,.46,.05)+de+P(.041*inter,.023,-.14*inter);
    const V rd=nn+P(.79,1.23,-.29);
    const V hn=nn+P(.52,-.84,.15);
    const V agu=P(-.28,-1.99,1.5);
    const V oh=FMath::Lerp(agu,cc+P(.17+.62*romper,-.84-.25*romper,1.16-.91*romper),ataque);
    const V hh=oh+P(.58,-.67,.396);
    const V h2=FMath::Lerp(oh+P(-.86,-.44,-.04),nn+P(-.83,-.11,.56),romper);
    if(inter<.35)Doble(e,cc,o,C,O);else Enlace(e,cc,o,C,O);
    Enlace(e,cc,ri,C,Mar);Enlace(e,nn,rd,N,Azul);Enlace(e,nn,hn,N,H,.096);
    if(romper<.07)Enlace(e,cc,nn,C,N,.134);
    else if(romper<.54)Cerca(e,cc,nn,Oro,.062,10);
    if(ataque>.86)Enlace(e,cc,oh,C,O);
    else if(ataque>.02||(!entrada&&paso))Cerca(e,cc,oh,Oro,.064,10);
    Enlace(e,oh,hh,O,H,.094);
    if(romper<.04)Enlace(e,oh,h2,O,H,.094);
    else if(romper>.82)Enlace(e,nn,h2,N,H,.094);
    else Cerca(e,h2,nn,H,.054,6);
    At(e,cc,.376,C);At(e,nn,.381,N);At(e,hn,.243,H);
    At(e,o,.409,O);At(e,oh,.421,O);At(e,hh,.231,H);At(e,h2,.23,H);
    for(int signo:{-1,1}){
        const V r=signo<0?ri:rd;
        const uint32 color=signo<0?Mar:Azul;
        TArray<V> cadena{r};
        for(int j=0;j<4;j++){
            V fin=cadena.Last()+P(signo*1.18,-signo*((j%2)?.52:-.64),.52*FMath::Cos(j*2.3));
            Enlace(e,cadena.Last(),fin,color,color,.185);At(e,fin,.435,color);
            cadena.Add(fin);
        }
        At(e,r,.449,color);
        const V b=P(signo*3.,-3.28,.22),c=P(signo*2.2,-2.29,.35),ox=P(signo*1.18,-2.53,.84);
        const V ox2=P(signo*2.54,-1.13,.24);
        At(e,b,.412,color);At(e,c,.381,C);At(e,ox,.39,O);At(e,ox2,.39,O);
        Enlace(e,b,c,color,C);Enlace(e,c,ox,C,O);Enlace(e,c,ox2,C,O);
        if(ataque<.9&&!salida)Cerca(e,ox,oh,0xF5915F,.047,7);
        if(!paso&&romper<.1&&entrada)Rotular(d,c,TEXT("Aspartato"),signo<0?Mar:0x8AB4FF,signo);
        const V l=P(signo*4.63,-3.51,-.34);
        e.Bola(l,V(2.66,1.25,1.53),signo<0?0x2B7174:0x375782,FRotator(-17.,0.,0.));
        for(int j=0;j<6;++j){
            const V sitio=P(signo*(3.4+.51*j),-3.19-.31*FMath::Sin(j*1.33),.36*FMath::Cos(j*1.33)-.25);
            At(e,sitio,.65,signo<0?0x399493:0x3D729D);
        }
    }
    if(entrada){
        Rotular(d,(nn+cc)*.5,TEXT("Enlace C–N"),Oro,-1);
        Rotular(d,oh,TEXT("Agua"),0x8ADFF6,1);
    }else if(paso){
        Rotular(d,cc,TEXT("Carbono del enlace"),0xDEE6FF,-1);
        Rotular(d,oh,TEXT("Oxígeno del agua"),0xFFA181,1);
        Rotular(d,nn,TEXT("Nitrógeno"),0x90ADFF,1);
    }else{
        Rotular(d,cc,romper>.25?TEXT("Extremo carboxilo"):TEXT("Carbono"),Mar,-1);
        Rotular(d,nn,romper>.25?TEXT("Extremo amino"):TEXT("Nitrógeno"),0x9EAFFF,1);
        if(salida)Rotular(d,P(-2.2,-2.29,.35),TEXT("Sitio catalítico"),Oro,-1);
    }
}
}
void FAstraPepsina::Reaccion(L& d,FAstraDibujo& e){
    using namespace AstraTransformacion;
    const FString& m=d.PasoActual().Modo;
    if(m==TEXT("hidro"))Hidrolizar(d,e);
    else if(m==TEXT("carga"))Carga(d,e);
    else if(m==TEXT("pared"))Activar(d,e);
    else Cadenas(d,e);
}