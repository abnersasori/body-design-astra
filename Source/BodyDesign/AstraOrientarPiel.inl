// La referencia dorada se traslada al borde anterior de la ampliación.
// Sobre el pecho mide 2 x 0,318 cm. En la sección mide 2 x 3,18 mm.
// Las medidas internas de los vasos son esquemáticas.
inline void GirarMuestra(AstraCortePiel::Trozo& c,const Momento& m){
    using namespace AstraCortePiel;
    const double r=2.04,extremo=3.18,fondo=1.35;
    const double g=m.Giro;
    const double despeje=Suave(.412,.646,m.U);
    const double soltar=Suave(.41,.61,m.U);
    const double guia=1.-Suave(.754,.911,m.U);
    if(guia<.005)return;
    // Retiro virtual del contexto. Al principio rodea completamente a la pieza.
    // Los cuatro márgenes se desplazan hacia fuera mientras bascula la cámara.
    if(despeje<.997){
        for(int sector=0;sector<4;++sector){
            c.Superficie(62,51,false,[&](double i,double j,FColor& color){
                const double x=sector<2?Interp(-9.6,9.6,i):sector==2?Interp(-9.6,-extremo,i):Interp(extremo,9.6,i);
                const double y=sector==0?Interp(0.,7.1,j):sector==1?Interp(-7.1,-fondo,j):Interp(-fondo,0.,j);
                const double retiro=(sector==2?-1.:sector==3?1.:0.)*15.*despeje;
                const double aparte=(sector==0?1.:sector==1?-1.:0.)*11.*despeje;
                const double l=1.0-.55*despeje+.013*S(6.*x+1.73*y)+.022*C(3.*x-2.91*y);
                color=Luz(Mezcla(Mat(0xC9896C),Mat(0xDEA98C),.28+.118*S(3.84*x+y)),l);
                return V(x+retiro,y+aparte,c.Super(x,y)-.022-4.57*despeje);
            });
        }
    }
    if(soltar<.998){
        // Misma línea discontinua de la superficie antes de la apertura.
        c.Tubo({V(-.12,-1.70,.043),V(-.12,1.90,.043)},.41*(1.-soltar),0xF8DFAC,13);
        for(int k=0;k<4;++k){
            TArray<V> puntos;
            for(int j=0;j<=20;j++){
                const double theta=(k+.08+.84*j/20.)*pi*.5;
                const double x=r*C(theta),y=-r*S(theta);
                puntos.Add(V(x,y,.491-.210*soltar));
            }
            c.Tubo(puntos,.09*(1.-soltar),0x63F8DA,9);
        }
    }
    const double z=Interp(.523,.045,soltar);
    const double y=Interp(.0,.057,g);
    for(int lado:{-1,1}){
        TArray<V> p;
        for(int j=0;j<=36;j++){
            const double x=lado*Interp(.209*(1.-soltar),extremo,j/36.);
            p.Add(V(x,y,c.Super(x,.0)+z));
        }
        c.Tubo(p,guia*Interp(.089,.022,soltar),0xFFD166,10);
        c.Grano(p.Last(),V(1.,1.,1.)*guia*Interp(.179,.06,soltar),0xFFF0B2,0.,12);
    }
}
// El aumento de la pared se sitúa en la rama dañada, no en un vaso vecino.
inline void AnclarRama(AstraCortePiel::Trozo& c,const Momento& m){
    const V a=c.Vaso(0.,false,-1);
    const double f=.074+.004*FMath::Sin(6.28318*m.U);
    for(int k=0;k<4;++k){
        TArray<V> ps;
        for(int j=0;j<=15;++j){
            const double t=(k+.08+.84*j/15.)*1.5707963267948966;
            ps.Add(a+V(f*FMath::Cos(t),.041,f*FMath::Sin(t)));
        }
        c.Tubo(ps,.0057,0x70FFDE,8);
    }
}

