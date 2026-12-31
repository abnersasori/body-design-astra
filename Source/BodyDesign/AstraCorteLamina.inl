// Modelo conceptual de la obtención de un corte. La cuchilla permanece fija.
// No se infieren ni tipo de micrótomo, ni técnica de inclusión, ni región de
// la muestra publicada a partir de su fotografía.
namespace AstraCorteLamina {
using namespace AstraInstantePiel;
using V=FVector;
inline void Mostrar(FAstraDibujo& e,double t,V& centro,double& alto,double& yaw,double& pitch){
    const int prev=e.Capa;e.Capa=0;
    const double corte=Suave(.147,.536,t),vuelta=Suave(.609,.926,t);
    const double disco=360.*(corte+vuelta)*.5;
    const uint32 goma=0x2C4353,azul=0x437595,metal=0xB4C8D3,plata=0xDBE7F0;
    const V z(0.,0.,1.);
    auto ang=[](double a){return FRotator(a,0.,0.);};
    auto caja=[&](V o,V r,uint32 col,double giro=0.){e.Caja(o,r,col,ang(giro));};
    auto tubo=[&](V x,V y,double r,uint32 col){e.Tubo({x,y},r,col,29);};
    // Bancada, columna y carro. Los detalles del bloque están magnificados.
    caja(V(0.,.1,-3.61),V(6.9,4.09,.227),goma);
    caja(V(0.,.2,-3.24),V(6.78,4.18,.176),azul);
    caja(V(-2.9,-1.35,.38),V(3.6,1.25,3.62),0x6C929E);
    caja(V(-2.9,.036,.38),V(3.26,.13,3.37),goma);
    for(int i:{-1,1}){
        const V base(-2.8+i*1.39,.37,-2.74);
        tubo(base,base+6.11*z,.122,metal);
        caja(base+z*6.1,V(.27,.23,.16),azul);
        caja(base,V(.28,.24,.12),azul);
    }
    const V eje(-6.37,-.72,.21);
    tubo(eje,eje+V(-1.,0.,0.),.417,plata);
    TArray<V> aro;
    for(int j=0;j<=56;j++){
        const double a=6.283185307179586*j/56.;
        aro.Add(eje+V(-.77,2.77*FMath::Sin(a),2.77*FMath::Cos(a)));
    }
    e.Tubo(aro,.214,0x86AABA,14);
    for(int j=0;j<3;j++){
        const double a=FMath::DegreesToRadians(disco+j*120.);
        const V fin=eje+V(-.77,2.77*FMath::Sin(a),2.77*FMath::Cos(a));
        tubo(eje+V(-.77,0.,0.),fin,.107,metal);
        if(!j)tubo(fin,fin+V(-1.18,0.,0.),.204,goma);
    }
    const V base=V(-2.8,.64,1.806-2.93*corte+2.23*vuelta);
    caja(base,V(1.727,.26,1.01),azul);
    caja(base+V(0.,.43,0.),V(1.44,.24,.84),metal);
    for(int i:{-1,1}){
        const V ancla=base+V(1.166*i,.676,0.);
        caja(ancla,V(.192,.392,.697),goma);
        tubo(ancla+V(.11*i,.05,0.),ancla+V(.58*i,.05,0.),.18,metal);
    }
    const V bloque=base+V(0.,1.,0.);
    caja(bloque,V(.964,.43,.811),0xF5E0AB);
    caja(bloque+V(.0,.43,0.),V(.635,.031,.539),0xBE7C59);
    caja(bloque+V(.0,.464,.481),V(.635,.018,.068),0xD8A685);
    for(int i=-4;i<=4;i++)e.Bola(bloque+V(.124*i,.453,-.37+.035*FMath::Sin(6.9*i)),V(.098,.027,.131),0xDFAD78,FRotator::ZeroRotator,9);
    // La cara anterior del bloque roza el filo. El carro es la pieza que se desplaza.
    const V filo(-2.8,2.117,.159);
    caja(filo+V(0.,.39,-1.826),V(2.32,.376,1.39),goma);
    caja(filo+V(0.,.55,-.624),V(2.17,.53,.261),azul);
    e.Caja(filo+V(0.,.471,-.181),V(2.121,.477,.064),metal,FRotator(0.,0.,20.));
    tubo(filo-V(2.14,0.,0.),filo+V(2.14,0.,0.),.026,0xFAFFFF);
    // Portaobjetos. El traslado de la cinta hasta el vidrio es una elipsis gráfica.
    const V vidrio(3.42,1.22,-1.683);
    caja(vidrio-V(0.,0.,.77),V(2.92,1.961,.64),azul);
    caja(vidrio-V(0.,0.,.085),V(2.87,1.858,.04),0x345568);
    caja(vidrio,V(2.8,1.275,.021),0xB2E2E7);
    for(double extremo:{-1.,1.})tubo(vidrio+V(-2.8,extremo*1.266,.033),vidrio+V(2.8,extremo*1.266,.033),.016,plata);
    caja(vidrio+V(2.18,0.,.038),V(.51,1.269,.012),0xD4E6E8);
    const double trecho=Suave(.228,.79,corte),tenido=Suave(.829,.98,t);
    auto tono=[](uint32 a,uint32 b,double f){const FColor c=FMath::Lerp(AstraColor(a),AstraColor(b),float(f)).ToFColor(true);return (uint32(c.R)<<16)|(uint32(c.G)<<8)|c.B;};
    if(trecho>.003){
        auto p=[&](double i,double j){
            const double a=j*trecho;
            return FMath::Lerp(filo+V(i,1.485*a,.076+.85*FMath::Sin(2.53*a)),vidrio+V(i-.18,1.59*(j-.5),.085),vuelta)
                      +V(0.,.0,1.983*FMath::Sin(3.141592653589793*vuelta));
        };
        auto& g=e.Piel[0];
        const int b=g.V.Num();
        for(int j=0;j<=39;++j)for(int i=0;i<=28;++i){
            const double x=(i-14.)/16.,y=j/39.,a=y+.023*FMath::Cos(22.*x);
            const V n=((p(x+.001,y)-p(x,y))^(p(x,y+.001)-p(x,y))).GetSafeNormal(1.e-28);
            const bool muestra=FMath::Abs(x)<.664&&y>.12&&y<.86;
            const uint32 col=!muestra?0xF6EBCF:tono(0xCA947C,a<.204?0x803474:(a<.712?0xD97E9D:0xFFE2B9),tenido);
            g.Vertice(p(x,y),n,AstraColor(col).ToFColor(false));
            if(i&&j){
                const int v=b+j*29+i;
                g.Cara(v-30,v-29,v);g.Cara(v-30,v,v-1);
            }
        }
        if(t>.37)e.Rotulo(p(.07,.74),vuelta>.94?TEXT("Corte en vidrio"):TEXT("Lámina fina"),1,.563,0xFCE5AF);
    }
    if(t<.69){
        e.Rotulo(bloque+V(0.,.49,.58),TEXT("Muestra en bloque"),-1,.88,0xFEEAC3);
        e.Rotulo(filo+V(-1.33,0.,.026),TEXT("Cuchilla"),-1,-.78,0xBCDBF6);
    }
    if(t>.55)e.Rotulo(vidrio+V(1.62,.89,.038),TEXT("Portaobjetos"),1,-.37,0x8CEADB);
    centro=FMath::Lerp(V(-2.33,1.63,.49),vidrio,vuelta);
    alto=Interp(10.83,6.44,Suave(0.,.327,t))+.87*FMath::Sin(3.141592653589793*vuelta)-1.32*vuelta;
    yaw=Interp(-65.,-87.,vuelta);pitch=Interp(19.,66.,vuelta);
    e.Capa=prev;
}
}

