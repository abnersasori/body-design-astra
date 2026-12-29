#include "AstraMapa.h"
#include "AstraAtlas.h"

// El centro didáctico cae dentro de la máscara s0667, vóxel (205,162,380).
// Las vías pequeñas, los sacos y los capilares son explicativos. El corte
// de Yale Rosen pertenece a otra muestra. El cambio de fuente es explícito.
namespace AstraVisitaPulmon {
using V=FVector;
using D=FAstraDibujo;
constexpr double Pi=UE_DOUBLE_PI;
static double S(double a,double b,double u){return FMath::SmoothStep(a,b,u);}
static TArray<V> Arco(V C,V A,V B,int32 n,double a=0.,double b=1.){
    TArray<V> pts;pts.Reserve(n+1);
    for(int32 i=0;i<=n;i++){
        double t=(a+(b-a)*double(i)/n)*2.*Pi;
        pts.Add(C+A*FMath::Cos(t)+B*FMath::Sin(t));
    }
    return pts;
}
static void Bisel(D& e,V c,double r,double op){
    for(int32 k=0;k<4;k++)e.Tubo(Arco(c,V(r,0,0),V(0,0,r),14,k*.25+.025,k*.25+.181),.035+op*.018,0x7CDDC8,7);
}
static void Red(D& e,V a,V b,double radio,int32 n,double U,int32 semilla,bool Principal){
    V n0=(b-a).GetSafeNormal();
    V X=FVector::CrossProduct(n0,V(.13,.97,.16)).GetSafeNormal();
    V Y=FVector::CrossProduct(n0,X);
    e.Tubo({a,b},radio,Principal?0xD59879:0xBD7D71,n>=2?16:8);
    if(Principal&&n>=2)for(int j=1;j<6;j++){
        V C=FMath::Lerp(a,b,j/6.);
        e.Tubo(Arco(C,X*radio,Y*radio,18,.04,.84),.052*radio,0xEABB93,6);
    }
    if(Principal){
        for(int32 j=0;j<5;++j){
            double u=FMath::Frac(2.+U+j*.2);
            V C=FMath::Lerp(a,b,u)+Y*.90*radio;
            e.Bola(C,V(FMath::Max(.026,radio*.13)),0x93DCF2,FRotator::ZeroRotator,6);
        }
    }
    if(n<=0){
        for(int j=0;j<4;j++){
            double q=j*Pi*.5+semilla;
            V C=b+(X*FMath::Sin(q)+Y*FMath::Cos(q))*.23+n0*.14;
            e.Bola(C,V(.32,.31,.34),j%2?0xD08573:0xCD7061,FRotator::ZeroRotator,7);
        }
        return;
    }
    double psi=semilla*2.39996;
    V lateral=X*FMath::Cos(psi)+Y*FMath::Sin(psi);
    double longitud=FVector::Distance(a,b)*.70;
    for(int32 k:{-1,1}){
        V d=(n0+lateral*k*.82+V(0,.085,-.12)).GetSafeNormal();
        Red(e,b,b+d*longitud,radio*.73,n-1,U+.13,semilla*2+(k>0?1:0),false);
    }
}
static void Celdas(D& e,double u){
    double volver=1.+.09*e.Flujo.Volumen;
    // Paredes cóncavas alrededor de orificios hexagonales. Cada capilar
    // atraviesa más de una cara del saco en un plano distinto.
    auto punto=[&](V c,double ang,double d,double sem){
        double r=2.16*volver*(1.+.045*FMath::Sin(3.*ang+sem)+.025*FMath::Sin(5.*ang+sem*.71));
        double borde=r*.87/FMath::Cos(FMath::Fmod(ang+Pi/6.+Pi*4.,Pi/3.)-Pi/6.);
        double radio=borde*(.985+.13*FMath::Sin(d*Pi)-.92*d*d*d);
        return c+V(radio*FMath::Cos(ang),.14*FMath::Sin(2.*ang+sem)-d*(2.42+.36*FMath::Sin(sem)),radio*FMath::Sin(ang));
    };
    for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++){
        if(FMath::Abs(i)+FMath::Abs(j)>3)continue;
        double sem=17.9*i+8.7*j;
        V C(i*3.19+i*.025*FMath::Sin(j*9.),.4*FMath::Sin(sem)-.17*(i*i+j*j),(j+(i%2!=0?.5:0.))*3.68);
        C*=volver;
        const int32 div=(FMath::Abs(i)+FMath::Abs(j)<2)?42:24;
        const int32 fondo=9;
        TArray<V> pts,orilla;TArray<int32> indices;
        for(int h=0;h<=fondo;h++)for(int k=0;k<div;k++){
            V p=punto(C,2*Pi*k/div,h/double(fondo),sem);pts.Add(p);
            if(!h)orilla.Add(p);
            else{
                int m=h*div+k,n=h*div+(k+1)%div;
                indices.Append({m-div,m,n,n,n-div,m-div});
            }
        }
        orilla.Add(V(orilla[0]));
        e.Malla(pts,indices,(i+j)%2?0xB96658:0xCB7B6B);
        e.Tubo(orilla,.097,0xE2A18A,7);
        if(FMath::Abs(i)+FMath::Abs(j)<2){
            for(int k=0;k<12;k++){
                double a=Pi*k/6.;
                V pos=punto(C,a,.23+.27*(1+FMath::Sin(a)),sem);
                e.Bola(pos,V(.131,.064,.084),0x915579,FRotator(0,0,a*57.),7);
            }
            for(int y:{1,-1}){
                TArray<V> tray;
                for(int k=0;k<29;k++){
                    double a=Pi*k/28.+(y>0?Pi:0.);
                    V q=punto(C,a,.052+.036*FMath::Sin(6.*a),sem)+V(0,.22,0);
                    tray.Add(q);
                }
                e.Tubo(tray,.088,y>0?0x943348:0xAE4740,8);
                for(int k=0;k<7;k++){
                    double z=FMath::Frac(e.T*.158+k/7.)*28.;
                    int m=FMath::Min(27,int(z));
                    V hem=FMath::Lerp(tray[m],tray[m+1],z-m)+V(0,.074,0);
                    e.Hematie(hem,.071,.77+.21*k/7.,FRotator(18.,35.,e.T*34.));
                }
            }
        }
    }
    if(u>4.14){
        e.Capa=1;
        e.Caja(V(0,.25-.6*S(4.12,4.54,u),0),V(7.25,.013,5.1),0x49C8BC,FRotator(0.,(1.-S(4.14,4.72,u))*50.,0));
        e.Capa=0;
    }
    e.Rotulo(V(0,-1.06,0),TEXT("Espacio aéreo"),-1,3.,0x8CDAEB);
    e.Rotulo(V(1.92,.0,.36),TEXT("Tabique"),1,3.6);
    e.Rotulo(V(-.05,.14,-1.81),TEXT("Capilar"),1,-2.6,0xF78B76);
    if(u>4.4)e.Rotulo(V(-3.21,-.34,-2.4),TEXT("Plano de corte"),-1,-2.);
    double paso=S(3.54,5.,u);
    e.Camara(V(0,0,0),37.-16.*paso,-114.+24.*paso,28.*(1.-paso));
}
}
void AstraViaPulmon(FAstraAtlas& A,double u){
    using namespace AstraVisitaPulmon;
    auto& e=A.E;
    if(u>=3.54){Celdas(e,u);return;}
    if(u<2.18){
        const V foco(-87.,22.50,230.25);
        V C=FMath::Lerp(V(0.,8.,144.),V(-64.,0.,183.),S(.00,.97,u));
        C=FMath::Lerp(C,foco,S(.83,1.92,u));
        double m=.031*FMath::Pow(2.13,S(.0,1.03,u))*FMath::Pow(1.98,S(1.,2.18,u));
        auto pieza=[&](const TCHAR* clave,uint32 color,int32 capa=0){
            e.Capa=capa;A.TC.Dibujar(e,clave,C,V(m),color);e.Capa=0;
        };
        if(u<.79){
            for(int i=1;i<=9;i++){
                pieza(*FString::Printf(TEXT("rib_left_%d"),i),0xBBAF9B,1);
                pieza(*FString::Printf(TEXT("rib_right_%d"),i),0xBBAF9B,1);
            }
            pieza(TEXT("sternum"),0xCDB7A2,1);
        }
        if(u<1.28){
            pieza(TEXT("heart"),0xA83240,u>.9);
            pieza(TEXT("lung_upper_lobe_left"),0xBC655F,1);
            pieza(TEXT("lung_lower_lobe_left"),0xA75950,1);
            pieza(TEXT("trachea"),0xE8B19A);
        }
        if(u<1.8){
            pieza(TEXT("lung_middle_lobe_right"),0xBF675D,u>1.29);
            pieza(TEXT("lung_lower_lobe_right"),0xA24D4D,u>1.29);
        }
        pieza(TEXT("lung_upper_lobe_right"),0xE7896B,u>1.61);
        V destino=(foco-C)*m;
        Bisel(e,destino+V(0,m*16.,0),m*13.5,.5+.5*FMath::Cos(e.T*2.3));
        e.Bola(destino+V(0.,m*16.,0),V(.12),0xFFDA83,FRotator::ZeroRotator,10);
        if(u<.74){
            e.Rotulo((V(-102,37,179)-C)*m,TEXT("Pulmón derecho"),-1,4.);
            e.Rotulo((V(7,63,129)-C)*m,TEXT("Corazón"),1,-2.,0xFFAA90);
        }else{
            e.Rotulo(destino+V(0,m*16,0),TEXT("Región de referencia"),-1,3.4,0xFFE191);
            if(u<1.63)e.Rotulo((V(-89,11,170)-C)*m,TEXT("Lóbulo medio"),1,-2.);
        }
        if(u>1.61){
            V ini=destino+V(46.,-15.,-21.)*m;
            V fin=destino+V(1.2,-.8,-.4)*m;
            Red(e,ini,fin,.28,2,e.Flujo.Volumen,8,true);
            e.Rotulo(ini,TEXT("Rama ilustrativa"),1,-3.8);
        }
        e.Camara(V::ZeroVector,46.-5.*S(.1,1.6,u)-9.*S(1.72,2.18,u),-86.-14.*S(.07,1.45,u)+13.*S(1.52,2.18,u),3.+7.*S(.66,2.,u));return;
    }
    const double etapa=S(2.18,3.54,u);
    V fila(-.3,.05,0.);
    V b(1.,.06,1.8),a(6.,-1.,5.);
    Red(e,a,b,.54,3,e.Flujo.Volumen*1.95,8,true);
    Red(e,b,fila,.32,2,e.Flujo.Volumen*1.95+.1,5,true);
    for(int k=0;k<15;k++){
        const double t=k*2.39996,z=1.-2.*(k+.5)/15.,rr=FMath::Sqrt(1.-z*z);
        const V o=fila+V(rr*FMath::Cos(t)*1.59,rr*FMath::Sin(t)*1.39,z*1.6);
        e.Bola(o,V(.79,.71,.84),k%2?0xC57268:0xD8846A,FRotator::ZeroRotator,16);
        if(o.Y>0.){
            e.Tubo(Arco(o+V(0,.56,0),V(.49,0,0),V(0,0,.51),18),.055,0xE7A08C,8);
            e.Tubo(Arco(o+V(0,.49,0),V(.57,.11,0),V(0,0,.57),15,.13,.82),.043,0x9F2D36,7);
        }
    }
    if(etapa<.72)e.Rotulo(b,TEXT("Bronquiolo"),1,4.);
    e.Rotulo(fila+V(-1.03,.58,.15),TEXT("Grupo de alvéolos"),-1,-2.);
    e.Camara(fila+V(1.2*(1.-etapa),.8*etapa,.8*(1.-etapa)),39.-28.*etapa,-88.-26.*etapa,7.+21.*etapa);
}
