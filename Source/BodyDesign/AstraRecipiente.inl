// Recipiente convencional visto en corte. Este esquema se presenta al lado del
// campo y en otra escala. La salida a vacío evacua aire. El líquido permanece
// en el frasco. No se está representando un recuperador intraoperatorio.
namespace Aspiracion {
using namespace MarcoPiel;
using V=FVector;
constexpr double FraccionCaja=.373;
static void Aparato(FAstraDibujo& e,const Momento& m,Lente& c){
    auto& g=e.Piel[0];
    const auto ensayo=m.Muestra();
    const auto z=AstraBarrera::Resolver(ensayo);
    const double fase=ensayo.T*22.3;
    const double h=-2.87+3.66*AstraBarrera::Recorta(z.Aspirada/1.1);
    c.Alto=10.9;c.Eleva=8.;c.Giro=-90.;c.Centro=V(0.,0.,-.04);
    auto cinta=[&](double a,double b,double r1,double r2,uint32 tinta,double hasta,double desde=.0,int n=45,double luz=1.){
        const int k=g.V.Num();
        const double tau=6.283185307179586;
        for(int i=0;i<=n;i++){
            const double u=double(i)/n;
            const double ang=tau*AstraBarrera::Interp(desde,hasta,u);
            const double x=FMath::Cos(ang),y=FMath::Sin(ang);
            const V norm=V(x*(b-a),y*(b-a),r1-r2).GetSafeNormal();
            const double brillo=.77+.15*FMath::Sin(ang*2.+1.)+.35*FMath::Pow(.5+.5*FMath::Cos(ang-1.89),14.);
            const FColor color=AstraCortePiel::Luz(AstraCortePiel::Mat(tinta,218),luz*brillo);
            g.Vertice(V(x*r1,y*r1,a),norm,color);
            g.Vertice(V(x*r2,y*r2,b),norm,color);
            if(i==0)continue;
            const int p=k+2*i;
            g.Cara(p-2,p,p+1);g.Cara(p-2,p+1,p-1);
        }
    };
    auto barra=[&](V a,V b,double r,uint32 color){e.Tubo({a,b},r,color,16);};
    // La ménsula, el soporte y el anillo de encastre permanecen visibles.
    barra(V(-.24,-1.94,-4.13),V(-.24,-1.94,3.12),.187,0x557580);
    cinta(-3.32,-3.06,1.62,1.81,0x568396,1.);
    cinta(-3.06,-2.94,1.81,1.78,0xAFC9D0,1.);
    cinta(-3.03,-2.95,.002,1.78,0x87AAB7,1.);
    cinta(-2.94,1.91,1.72,1.88,0x416677,.99,.51,42,.84);
    cinta(1.84,2.16,1.906,1.96,0xBEDCE0,1.);
    cinta(2.14,2.51,2.031,2.057,0x318594,1.);
    cinta(2.51,2.62,2.057,1.906,0x73D0D3,1.);
    cinta(2.62,2.62,1.906,.002,0x8FC8C5,1.);
    for(int i=0;i<29;i++){
        const double a=i*.11;
        barra(V(2.061*FMath::Cos(a),2.061*FMath::Sin(a),2.18),V(2.061*FMath::Cos(a),2.061*FMath::Sin(a),2.457),.022,0x65A8AB);
    }
    for(int lado:{-1,1}){
        barra(V(1.708*lado,.154,-2.932),V(1.873*lado,.154,1.96),.069,0xACD8D8);
        barra(V(1.653*lado,.157,-2.932),V(1.818*lado,.157,1.96),.023,0xECFCE5);
        const double x=.84*lado;
        barra(V(x,.0,2.548),V(x,.0,2.99),.219,0xAAC4CD);
        barra(V(x,.0,2.86),V(x,.0,3.14),.194,0x739BAB);
        if(lado<0)barra(V(x,.0,1.55),V(x,.0,2.20),.35,0xEADCC5);
        // Dos luces separadas. El color sigue los dos recorridos, sin
        // insinuar que la sangre viaja hasta la fuente de vacío.
        TArray<V> tubo;
        for(int i=0;i<=46;i++){
            const double u=i/46.;
            const double ancho=FMath::Min(1.,3.7*u);
            tubo.Add(V(x+lado*3.74*(u*u*(1.-u)+u*u*u),0.,
                3.067+.946*AstraBarrera::Suave(0.,1.,ancho)-1.43*AstraBarrera::Suave(.30,.91,u)));
        }
        e.Tubo(tubo,.158,lado>0?0xA5B7B9:0x5BB6C8,14);
        for(int i=0;i<6;++i){
            const double u=FMath::Frac(fase*.098+double(i)/6.);
            const double v=lado>0?1.-u:u;
            const double polo=v*(tubo.Num()-1.);
            const int j=FMath::Min(tubo.Num()-2,FMath::FloorToInt(polo));
            const V q=FMath::Lerp(tubo[j],tubo[j+1],polo-j)+V(0.,.146,.0);
            if(z.Aspirador>.05&&(lado<0||z.FlujoAspirado>.001))
                e.Bola(q,V(.112,.084,.131),lado>0?0xDB3946:0xC0FFFA,FRotator::ZeroRotator,8);
        }
    }
    barra(V(.84,.0,1.57),V(.84,.0,2.17),.189,0xCADCE0);
    if(z.Aspirada>.0001){
        const double radio=1.65+.029*(h+2.87);
        cinta(-2.91,h,1.65,radio,0x941327,1.);
        cinta(h,h,radio,.0002,0xC11A2B,1.);
        cinta(h-.053,h,radio+.021,radio+.014,0xE57365,1.);
    }
    if(z.FlujoAspirado>.0001){
        const double f=FMath::Sqrt(FMath::Min(1.,z.FlujoAspirado/3.4));
        barra(V(.84,.0,1.617),V(.84,.0,h),.072*f,0xB81A29);
        for(int i=0;i<4;++i){
            const double k=FMath::Frac(.26*fase+i*.25);
            e.Bola(V(.84+.024*FMath::Sin(11.*k),.0,AstraBarrera::Interp(1.577,h+.055,k)),
                   V(.124,.12,.209)*f,0xDA263D,FRotator::ZeroRotator,9);
        }
    }
    for(int i=0;i<=10;i++){
        const double iz=-1.492-.011*i;
        barra(V(iz,1.08,-2.47+.377*i),V(iz+(i%2?.166:.327),1.08,-2.47+.377*i),.024,0xB1D2D9);
    }
}
} // Aspiracion

