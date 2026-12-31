// Sección local situada por PielTorax en la pieza 2247. El atlas no resuelve
// histología. La topología microscópica y la lesión son una reconstrucción.
// Coordenadas de trabajo en mm (x, profundidad positiva, distancia al plano).
// La cara de observación mira hacia +Y. La piel continúa hacia -Y.
namespace AstraCortePiel {
using namespace AstraBarrera;
using V=FVector;
constexpr double pi=UE_DOUBLE_PI,mm=.1;
constexpr uint32 Rosa=0xFFB1A0,Crema=0xFFDEAF,Miel=0xFEC969,Rio=0x9DCBFF,Agua=0x77E7D2,Rojo=0xFF8885,Blanco=0xE2F4FA;
inline double S(double a){return FMath::Sin(a);}
inline double C(double a){return FMath::Cos(a);}
inline double Ab(double a){return FMath::Abs(a);}
inline double Exp(double a){return FMath::Exp(a);}
inline double R(double a){return FMath::Sqrt(a);}
inline double Cuad(double x){return x*x;}
inline double Frac(double a){return a-FMath::FloorToDouble(a);}
inline double Azar(int32 j,int32 i=0){
    uint32 n=uint32(j)*2246822519u+uint32(i)*3266489917u+2654435769u;
    n=(n^(n>>16))*2246822519u;n=(n^(n>>13))*3266489917u;
    return double((n^(n>>16))&65535u)/65535.;
}
inline FColor Mat(uint32 rgb,uint8 mat=231){
    FColor color=AstraColor(rgb).ToFColor(false);color.A=mat;return color;
}
inline FColor Luz(FColor z,double v){
    auto canal=[v](uint8 h){return uint8(FMath::Clamp(double(h)*v+.5,0.,255.));};
    return FColor(canal(z.R),canal(z.G),canal(z.B),z.A);
}
inline FColor Mezcla(FColor a,FColor b,double v){
    const double f=Recorta(v);
    return FColor(uint8(Interp(a.R,b.R,f)),uint8(Interp(a.G,b.G,f)),uint8(Interp(a.B,b.B,f)),a.A);
}
struct Trozo
{
    FAstraDibujo& E;
    FAstraPiel& G;
    const Ensayo Ens;
    const Perfil& Z;
    const Muestra M;
    const int32 Plano;
    const double U,Tiempo;
    double Campo=4.65,Prof=1.41,Inclinacion=10.,Giro=-84.,Lateral=0.;
    double Ancho=3.18,Fondo=1.35;
    bool Macro=false,Ampliado=false,EnCampo=false;
    static constexpr double Paso=.184;
    Trozo(FAstraDibujo& e,int32 n,double u,double segundos,const Ensayo& ens)
        :E(e),G(e.Piel[0]),Ens(ens),Z(Ens.Zona),M(Resolver(Ens)),Plano(n),U(Recorta(u)),Tiempo(segundos){}
    // Mantener una referencia óptica incluso al pasar a la vista celular.
    void Camara(V& centro,double& alto,double& giro,double& eleva){
        double y=0.;
        auto plano=[&](double h,double d,double arriba,double azimut,double x=0.){Campo=h;Prof=d;Inclinacion=arriba;Giro=azimut;Lateral=x;};
        auto transicion=[&](double h,double d,double elev,double az,double k){
            Campo=Exp(Interp(FMath::Loge(Campo),FMath::Loge(h),k));
            Prof=Interp(Prof,d,k);Inclinacion=Interp(Inclinacion,elev,k);Giro=Interp(Giro,az,k);
        };
        if(Plano==3){
            const double k=Suave(0.,.52,U);
            plano(Interp(5.4,4.42,k),Interp(1.12,1.55,k),Interp(28.,9.,k),Interp(-72.,-86.,k));y=-.35*(1.-k);
        }else if(Plano==4){
            plano(.68,.232,6.,-86.);
            transicion(.257,.085,3.2,-90.,Suave(.0,.54,U));
        }else if(Plano==5){
            plano(.317,.157,3.,-89.);
            transicion(.563,.245,2.,-91.,Suave(.6,.98,U));
        }else if(Plano==6){
            plano(3.90,1.565,3.,-89.);
            // Un mismo borde en las dos imágenes. Antes de bajar a la dermis
            // nos detenemos junto a la epidermis para poder reconocerla.
            transicion(1.36,.47,1.8,-90.,Suave(.02,.41,U));
            transicion(2.24,.89,1.8,-90.,Suave(.68,.95,U));
        }else if(Plano==7){
            const double k=Suave(.02,.53,U);
            plano(Interp(3.55,2.32,k),Interp(1.60,2.50,k),Interp(2.,-2.,k),Interp(-89.,-95.,k),-.42*k);
        }else if(Plano==8)plano(4.24,1.51,6.,-88.);
        else if(Plano==9)plano(.369,.096,7.,-87.);
        else if(Plano==10){
            plano(.369,.096,7.,-87.);
            transicion(.624,.202,5.,-90.,Suave(.04,.58,U));
        }else if(Plano==11){
            const double k=Suave(.0,.38,U);
            plano(Interp(.624,.99,k),Interp(.202,.302,k),Interp(5.,3.,k),Interp(-90.,-93.,k));
        }else if(Plano==12){
            const double k=Suave(.0,.91,U);
            plano(Interp(.99,.85,k),Interp(.302,.268,k),Interp(3.,4.,k),Interp(-93.,-89.,k));
        }else if(Plano>=16)plano(1.29,.222,4.,-88.);
        Ampliado=Campo<1.7;
        Macro=Campo<.76;
        if(Ampliado){Ancho=FMath::Max(.67,Campo*1.36);Fondo=.74;}
        centro=V(Lateral,y,-Prof)*mm;alto=Campo*mm;giro=Giro;eleva=Inclinacion;
    }
    // Cada superficie aporta relieve físico, color y normales de sus dos tangentes.
    template<class Fn>void Superficie(int nx,int ny,bool invertir,Fn punto){
        const int b=G.V.Num(),paso=nx+1;
        for(int j=0;j<=ny;++j)for(int i=0;i<=nx;++i){
            FColor col(0,0,0,231);
            const V v=punto(double(i)/nx,double(j)/ny,col);
            G.Vertice(v*mm,V::ZeroVector,col);
        }
        for(int j=0;j<=ny;++j)for(int i=0;i<=nx;++i){
            const int z=b+i+paso*j;
            const V dx=G.V[z+(i<nx)]-G.V[z-(i>0)];
            const V dy=G.V[z+(j<ny?paso:0)]-G.V[z-(j>0?paso:0)];
            G.N[z]=(invertir?(dy^dx):(dx^dy)).GetSafeNormal(1.e-28);
            if(i==nx||j==ny)continue;
            const int a=z+1,c=z+paso,d=c+1;
            if(invertir){G.Cara(z,d,a);G.Cara(z,c,d);}else{G.Cara(z,a,d);G.Cara(z,d,c);}
        }
    }
    void Grano(V p,V r,uint32 c,double grados=0.,int N=8){
        E.Bola(p*mm,r*mm,c,FRotator(grados,0.,0.),N);
    }
    void Tubo(const TArray<V>& v,double r,uint32 color,int caras=7){
        TArray<V> cm;cm.Reserve(v.Num());
        for(const V& pt:v)cm.Add(pt*mm);
        E.Tubo(cm,r*mm,color,caras);
    }
    void Marca(V punto,const TCHAR* txt,int lado,double altura,uint32 color){
        E.Rotulo(punto*mm,txt,lado,altura,color);
    }
    double Ciclo(double x,double y=0.)const{
        return 2.*pi*x/Paso+.18*S(7.*x)+.23*S(21.*y+.27*S(8.*x));
    }
    double Basal(double x,double y=0.)const{
        return Z.Epidermis*(1.-.253*C(Ciclo(x,y))-.043*C(2.*Ciclo(x,y))+.049*S(19.*x+5.*y));
    }
    double Grasa(double x,double y=0.)const{
        return Z.Base()+.065*S(7.*x+5.*y)+.059*S(2.5*x-4.*y)+.046*C(14.*x+7.*y);
    }
    double Super(double x,double y)const{
        const double grano=.00125*(S(88.*x+32.*y)*C(69.*y)+.57*C(163.*x+71.*y));
        return .007*S(9.*x+6.*y)+.003*S(33.*x-17.*y)+grano;
    }
    double Hueco(double d)const{
        if(M.Profundidad<1.e-5||d>=M.Profundidad)return 0.;
        if(EnCampo){
            // Paredes elásticas de la sección. El fondo queda redondeado.
            // El campo anterior conserva su representación y su reloj.
            const double h=Recorta(d/M.Profundidad),h2=h*h,h4=h2*h2;
            const double base=.210+.064*Suave(.04,.299,M.Profundidad);
            const double perfil=(1.-.17*h+.025*S(7.1*h)+.012*S(21.*h))*R(1.-h4*h2);
            return base*M.Profundidad*perfil*(1.-.74*M.Contacto-.38*M.Cierre+.28*M.Contacto*M.Cierre);
        }
        return M.Profundidad*(.195+.134*Suave(.04,.3,M.Profundidad))*
            FMath::Pow(1.-Recorta(d/M.Profundidad),.61)*(1.-.74*M.Contacto-.38*M.Cierre+.28*M.Contacto*M.Cierre);
    }
    double CambioZ(double x,double d)const{
        return -M.Contacto*.042*Exp(-Cuad(x/.282)-Cuad(d/.38));
    }
    V P(double x,double d,double y=0.,int lateral=0)const{
        const double lado=lateral!=0?double(lateral):(x<0.?-1.:1.);
        const double px=x+lado*Hueco(d)*Exp(-Ab(x)/.36);
        return V(px,y,Super(x,y)-d+CambioZ(px,d));
    }
    // Presentación por capas. El plano de corte sólo existe hasta la profundidad
    // de la lesión. Lo que se ve por debajo permanece continuo.
    double Borde(int k,double x,double y)const{
        if(k==0)return 0.;
        if(k==1)return Z.Epidermis*.147*(1.+.11*C(x*49.+y*24.));
        if(k==2)return Basal(x,y);
        if(k==3)return Z.Epidermis+Z.Dermis*.114+.010*S(11.*x+y);
        if(k==4)return Grasa(x,y);
        return Z.Fondo();
    }
    FColor Sustrato(int k,double a,double x,double y,double d)const{
        const double vari=.91+.067*C(46.*x+13.*d+8.*y)*S(37.*d-5.*x)+
            .038*S(102.*x+61.*d+95.*y)+.024*S(7.*x-16.*d+53.*y);
        FColor c;
        if(k==0)c=Mezcla(Mat(0xEAB586),Mat(0xF5D5A4),.35+.4*C(4.*pi*a));
        else if(k==1)c=Mezcla(Mat(0xD17E71),Mat(0x954651),a*a);
        else if(k==2)c=Mezcla(Mat(0xFFC0A6),Mat(0xD98475),a*.76);
        else if(k==3)c=Mezcla(Mat(0xDF8A78),Mat(0xC66E61),.48-.3*C(33.*d+6.*x+3.*S(x*7.)));
        else c=Mat(0xAF6536);
        const double sombra=1.-.13*Suave(.73,.99,a)-.084*(1.-Suave(.01,.16,a));
        return Luz(c,vari*sombra);
    }
    void Paredes(){
        const int nx=Macro?119:Ampliado?142:162;
        for(int lado:{-1,1}){
            const int alturas[]={3,8,9,Ampliado?26:49,14};
            for(int k=0;k<5;++k){
                Superficie(nx,alturas[k],lado<0,[&](double i,double j,FColor& color){
                    const double x=lado*i*Ancho;
                    const double d=Interp(Borde(k,x,0.),Borde(k+1,x,0.),j);
                    color=Sustrato(k,j,x,0.,d);
                    V v=P(x,d,0.,lado);
                    v.Y+=.0014*S(71.*d+45.*x)*S(39.*d-105.*x)*S(pi*j);
                    return v;
                });
                Superficie(14,alturas[k],lado<0,[&](double i,double j,FColor& color){
                    const double x=lado*Ancho,y=-Fondo*i;
                    const double d=Interp(Borde(k,x,y),Borde(k+1,x,y),j);
                    color=Sustrato(k,j,x,y,d);return P(x,d,y,lado);
                });
                Superficie(nx/2,alturas[k],lado>0,[&](double i,double j,FColor& color){
                    const double x=lado*i*Ancho,y=-Fondo;
                    const double d=Interp(Borde(k,x,y),Borde(k+1,x,y),j);
                    color=Sustrato(k,j,x,y,d);return P(x,d,y,lado);
                });
            }
            Superficie(nx,34,lado>0,[&](double i,double j,FColor& color){
                const double x=lado*Ancho*i,y=-j*Fondo;
                const double cic=26.*x+38.*y+1.4*S(19.*y+8.*x);
                const double estria=.053*FMath::Pow(.5+.5*C(cic),8.)+.09*FMath::Pow(.5+.5*C(59.*x-23.*y),6.);
                color=Luz(Mezcla(Mat(0xC78058),Mat(0xF4C795),.56+.1*C(8.*x+3.*y)),1.+.068*S(77.*x-27.*y)-estria);
                V v=P(x,0.,y,lado);v.Z-=estria*.015;return v;
            });
            Superficie(14,3,lado<0,[&](double i,double j,FColor& color){
                color=Mat(0xB06134);return P(lado*Ancho*i,Z.Fondo(),-j*Fondo,lado);});
            if(M.Profundidad>.0002)Superficie(20,27,lado>0,[&](double i,double j,FColor& color){
                const double y=-Fondo*i,d=M.Profundidad*j;
                // Las caras profundas de la lesión conservan estratos y textura.
                // Un campo despejado no debe seguir pareciendo una columna roja.
                const double base=Basal(0.,y);
                const double relieve=.0034*S(86.*d+15.*y)*S(31.*y-7.*d)*S(pi*j);
                color=d<.016?Mat(0xFED9A4):d<base?Mat(0xD99B80):
                    Mezcla(Mat(0xF0B496),Mat(0xC38F6F),.48+.30*C(108.*d+12.*S(11.*y)));
                color=Luz(color,(.98-.21*j-.135*i)*(1.+.067*C(189.*d+109.*y)));
                V p=P(0.,d,y,lado);p.X+=relieve*lado;
                return p;
            });
        }
    }

    void Epidermis(){
        // Células basales en empalizada, suprabasales cada vez más aplanadas
        // y láminas de corneocitos sin núcleo. Dibujo histológico esquemático.
        const double semiancho=FMath::Min(Ancho,Campo*.91);
        if(!Ampliado)return;
        const int filas=Macro?7:5;
        for(int fila=0;fila<filas;++fila){
            const double p=(fila+.5)/filas;
            const bool basal=fila==0;
            const double paso=Interp(.011,.021,p);
            const int n=FMath::FloorToInt(semiancho/paso);
            for(int j=-n;j<n;++j){
                const int h=j+fila*101;
                const double x=(j+.5+.19*(fila%2)+.17*(Azar(h,9)-.5))*paso;
                const double sup=Z.Epidermis*.147;
                const double base=Basal(x),d=Interp(base,sup,p+.023*(Azar(h,3)-.5));
                const double r=(base-sup)*.50/filas;
                const double w=paso*(.479+.049*Azar(h,2)),angulo=FMath::RadiansToDegrees(FMath::Atan((Basal(x-.003)-Basal(x+.003))*(1.-p)/.006));
                const V v=P(x,d,.0008);
                const uint32 col=basal?(h%3?0xA95662:0xB96062):
                    p>.76?(h%3?0xDD9480:0xE69D86):(h%3?0xCB716F:0xD47E74);
                Grano(v,V(w,.0032,r*1.09),col,angulo,8);
                if(Macro||basal||h%2==0){
                    const V nucleo=v+V(.00075*(Azar(h,10)-.5),.0029,.0006*(Azar(h,6)-.5));
                    Grano(nucleo,V(w*.43,.00136,r*(basal?.63:.49)),basal?0x622F52:0x8E4159,angulo,6);
                }
            }
        }
        for(int f=0;f<(Macro?4:2);++f){
            const double paso=.031+.003*(f%2);
            const int n=FMath::FloorToInt(semiancho/paso);
            for(int j=-n;j<n;++j){
                const double x=(j+.35+.26*(f%2))*paso,d=Z.Epidermis*.144*((f+.55)/(Macro?4.:2.));
                Grano(P(x,d,.0016),V(.52*paso,.0028,Macro?.00164:.0031),
                    j%3==1?0xEDC28D:0xF6D1A3,5.*S(63.*x+f),8);
            }
        }
    }
    void Conjuntivo(){
        // Haces entretejidos, algo más finos en la dermis papilar. Se interrumpen
        // en el mismo borde desplazado que la superficie y los vasos.
        for(int lado:{-1,1}){
            const double limite=Ampliado?FMath::Min(Ancho,.91*Campo+.22):Ancho;
            const double maxD=Ampliado?FMath::Min(1.38,Prof+Campo*.73+.26):Z.Base();
            const int total=Ampliado?(Macro?156:235):312;
            for(int j=0;j<total;j++){
                const int i=j+1538*lado;
                const double x=limite*Azar(i,13),d=Interp(.108,maxD,Azar(i,14));
                const double fina=Suave(.21,.69,d);
                const double espesor=(.00165+.00183*Azar(i,4))*(1.+fina*2.35);
                const double longitud=(.057+.21*Azar(i,1))*(1.+fina*1.8);
                const double ang=(.94-.41*fina)*(Azar(i,2)*2.-1.)+.25*S(d*10.+x*5.);
                const double fase=Azar(i,7)*2.*pi,y=Azar(i,3)*.0011+.0009;
                TArray<V> pts;pts.Reserve(10);
                for(int k=0;k<=9;k++){
                    const double r=k/9.-.5,xx=x+r*longitud*C(ang);
                    if(xx<=.0002||xx>Ancho)continue;
                    const double z=d+r*longitud*S(ang)+espesor*1.08*S(fase+r*10.);
                    if(z<Basal(xx*lado)+.003||z>Grasa(xx*lado)-.002){if(!pts.IsEmpty())break;continue;}
                    pts.Add(P(xx*lado,z,y+espesor*S(r*6.+fase)*.33,lado));
                }
                if(pts.Num()<2)continue;
                const uint32 paleta[]={0xF2A389,0xE49483,0xC9756C,0xF0AC94,0xCD7A6E,0xE69886};
                Tubo(pts,espesor,paleta[j%6],5);
                if(j%6==2){
                    const V q=pts[pts.Num()/2]+V(0.,espesor,0.);
                    Grano(q,V(.011+.011*fina,.0032+.003*fina,.0028+.0022*fina),0x884154,-anguloSeguro(ang,lado),7);
                }
            }
        }
    }
    static double anguloSeguro(double ang,int lado){return FMath::RadiansToDegrees(ang)*lado;}
    // Células grasas de tamaño variable en pequeños lóbulos. Los septos
    // penetran el tejido y acompañan a las ramas que llegan desde abajo.
    void Adiposo(){
        if(Ampliado)return;
        const double sep=.665;
        for(int g=-5;g<=5;++g){
            const double centro=g*sep+.012;
            for(int j=0;j<13;++j)for(int i=-3;i<=3;++i){
                const int id=g*570+j*9+i;
                const double d=Z.Base()-.18+.115*j+.054*(Azar(id,4)-.5)+.034*S(1.8*i+1.7*g+.46*j);
                const double x=centro+(i+.48*(j%2))*.103+.035*S(5.*d+g)+.041*(Azar(id,6)-.5)+.012*C(1.75*j+i);
                if(Ab(x)>Ancho-.038||d<Grasa(x)+.02||d>Z.Fondo()-.022||Ab(x-centro-.035*S(5.*d+g))>.314)continue;
                const double w=.044+.031*Azar(id,8),r=.049+.028*Azar(id,9);
                const uint32 col[]={0xF5C56D,0xF1B24F,0xF3B957,0xDA9743,0xF2BE62,0xE8A854};
                const V v=P(x,d,.001+.032*Azar(id,11));
                Grano(v,V(w,.031+.031*Azar(id,12),r),col[(id+4002)%6],91.*(Azar(id)-.5),10);
                if(Plano==7&&i==0&&g==-1&&j==6)Marca(v+V(0.,.049,0.),TEXT("Adipocitos"),-1,-.12,Miel);
                if(id%3==0)Grano(v+V(w*.66,.036,r*.38),V(.012,.005,.0048),0x9A5347,-37.,7);
            }
            const double base=centro+.5*sep;
            if(Ab(base)>Ancho-.06)continue;
            TArray<V> tabique;
            for(int j=0;j<=18;++j){
                const double d=Interp(Grasa(base)-.025,Z.Fondo(),j/18.);
                tabique.Add(P(base+.036*S(5.*d+g),d,.048));
            }
            Tubo(tabique,.0164,0xF5C492,8);
            if(g%2==0){
                for(auto& v:tabique)v+=V(.018,.001,0.);
                Tubo(tabique,.0134,0xA53736,8);
            }
        }
    }
    double AlturaVaso(double x,bool salida)const{
        return (salida?Z.Retorno():Z.Rama())+(.021*S(10.*x)+.008*S(17.*x))*(salida?.69:1.);
    }
    double CotaVaso(bool salida)const{return salida?.038:.059;}
    V Vaso(double x,bool salida,int lado)const{return P(x,AlturaVaso(x,salida),CotaVaso(salida),lado);}
    V Asa(int j,double t,int mitad=0)const{
        const double x=j*Paso,amplitud=.023+.002*S(j*7.);
        const double k=Suave(0.,.42,Ab(t-.5)),w=FMath::Min(1.,Ab(t-.5)/.124);
        const double r=.5*pi*w;
        const int lado=t==.5&&mitad?mitad:(t<.5?-1:1);
        const double a=x+lado*amplitud*S(r)*(.92+.31*Cuad(k))+.003*S(9.*t+j)*k;
        const double cima=Z.Asa()+.006*S(2.*j);
        const double d=cima+.036*(1.-C(r))+Cuad(w)*Interp(0.,AlturaVaso(a,lado>0)-cima-.036,Recorta((Ab(t-.5)-.124)/.376));
        const double y=Interp(.023,CotaVaso(lado>0),k);
        return P(a,d,y,j==0?lado:0);
    }
    void Red(){
        const int n=FMath::FloorToInt((Ancho-.038)/Paso);
        for(int lado:{-1,1}){
            for(bool salida:{false,true}){
                TArray<V> linea;linea.Reserve(74);
                for(int i=0;i<=72;i++)linea.Add(Vaso(lado*Ancho*i/72.,salida,lado));
                Tubo(linea,salida?.016:.014,salida?0x595687:0xBA3336,11);
                if(!salida&&M.Rama>0.)Grano(linea[0]+V(0.,.002,0.),V(.011,.014,.014),0x7F1324,0.,11);
            }
            if(Ampliado)continue;
            for(bool salida:{false,true}){
                auto profundo=[&](double x){return P(x,Z.Base()-(salida?.106:.211)+.049*C(7.*x),salida?.068:.083);};
                TArray<V> larga;
                for(int i=0;i<=64;i++)larga.Add(profundo(lado*Ancho*i/64.));
                Tubo(larga,salida?.038:.033,salida?0x575883:0xAC3535,10);
                for(int i=0;i<4;i++){
                    const double x=lado*(.427+.735*i+(salida?.105:0.));
                    const V a=profundo(x),b=Vaso(x+lado*.096,salida,lado);
                    TArray<V> camino;
                    for(int j=0;j<=30;j++){
                        const double u=j/30.;
                        V pt=FMath::Lerp(a,b,u);
                        pt.X+=(.050*S(10.*u+.7*i)+.012*S(22.*u))*S(pi*u);
                        pt.Y+=.036*S(4.*u+i)*S(pi*u);
                        camino.Add(pt);
                    }
                    Tubo(camino,salida?.021:.018,salida?0x5D588C:0xB94243,8);
                    for(int j=1;j<=2;j++){
                        TArray<V> ramita;
                        for(int v=0;v<=12;v++){
                            const double r=v/12.;
                            V q=camino[8*j];
                            q.X+=(j==1?-1.:1.)*.246*r;q.Z+=.19*r+.025*S(10.*r);
                            q.Y=Interp(q.Y,-.042,r*r);
                            ramita.Add(q);
                        }
                        Tubo(ramita,.0076,salida?0x725175:0xA84A46,6);
                    }
                }
            }
        }
        for(int j=-n;j<=n;j++){
            for(int lado:{-1,1}){
                TArray<V> ruta;const int k=Ampliado?24:13;
                for(int i=0;i<=k;++i)ruta.Add(Asa(j,.5+.5*lado*i/k,lado));
                Tubo(ruta,Ampliado?.0067:.0075,lado<0?0xC5333B:0x89425A,Ampliado?10:6);
            }
            if(!Ampliado||Ab(j*Paso)>Campo*.89)continue;
            for(int i=0;i<8;++i){
                const double r=Frac(i*.125+Tiempo*.135+.14*j);
                if(j==0&&M.Asa>.001&&r>.5)continue;
                const V a=Asa(j,r);
                if(Plano==5&&j==0&&i==0)continue;
                Grano(a+V(0.,.0059,0.),V(.0042,.0025,.0037),r<.5?0xFE6751:0xCC576C,0.,7);
            }
        }
        if(Plano==5){
            // Un hematie de referencia hace el trayecto completo sin cruzar la basal.
            const double k=Suave(.03,.577,U);
            const V q=Asa(0,Interp(.23,.86,k));
            Grano(q+V(0.,.0071,0.),V(.0075,.0039,.0079),0xFF6544,0.,16);
            Grano(q+V(0.,.01085,0.),V(.0037,.0007,.0038),0xD12C2E,0.,12);
            if(U>.55){
                for(int i=0;i<9;++i){
                    const double p=Frac(i*.351+Tiempo*.34);
                    V u=Asa(0,.45+.10*Azar(i,25));
                    const double x=.022*S(i*7.3)+.006*S(Tiempo+i);
                    V v=P(x,Basal(x)*.76,.023);
                    const double paso=Suave(.55,.66,U);
                    Grano(FMath::Lerp(u,v,p)+V(.004*S(i+21.*p),.007,0.),V(.00238)*paso,0x98FFF0,0.,9);
                }
            }
        }
    }
    void Anexos(){
        if(Ampliado)return;
        // Conducto y ovillo de una glándula ecrina. La salida cruza la epidermis,
        // los capilares adyacentes permanecen por debajo de la membrana basal.
        for(double x:{-1.88,1.229}){
            TArray<V> conducto;
            for(int i=0;i<=100;++i){
                const double d=i*.0161;
                const double r=d<.112?.014:.021;
                conducto.Add(P(x+r*S(d<.112?203.*d:36.*d),d,.024+.016*C(25.*d)));
            }
            Tubo(conducto,.0124,0xF0B9A0,7);
            TArray<V> ovillo;
            for(int i=0;i<=190;i++){
                const double k=i*.267;
                ovillo.Add(P(x+.076*S(k*.85)+.045*S(.33*k),1.650+.103*C(k*.61)*S(.126*k),.065+.045*C(k)));
            }
            ovillo.Insert(conducto.Last(),0);
            Tubo(ovillo,.020,0xF3C8A3,8);
        }
    }
    double NivelLiquido()const{
        const double reserva=Visible(Ens,M);
        // Una sección ilustrativa del depósito. No convertir la altura en mL.
        return M.Profundidad*(1.-.965*FMath::Pow(reserva,.49));
    }
    #include "AstraMenisco.inl"
    void Sangre(){
        if(M.Profundidad<=0.||(!M.Asa&&!M.Rama))return;
        const double nivel=NivelLiquido(),lleno=Visible(Ens,M);
        if(EnCampo&&lleno>.00005){
            Liquido(nivel,lleno);
        }else if(lleno>.00005){
            Superficie(20,24,false,[&](double i,double j,FColor& c){
                const double d=Interp(nivel,M.Profundidad,j);
                const double x=Hueco(d)*(i*2.-1.);
                const double panza=.004+.021*R(lleno)*S(pi*i)*(1.-j);
                c=Mezcla(Mat(0xC4102D,221),Mat(0x670D26,221),.75*j+.13*S(17.*i+j));
                c=Luz(c,.89+.13*S(pi*i)+.43*Exp(-Cuad((i-.135)/.058)));
                if(j<.063)c=Mezcla(c,Mat(0xFFD7B5,221),.61*Exp(-Cuad((i-.366)/.23))*Cuad(1.-j/.063));
                return V(x,panza,Super(0.,0.)-d+CambioZ(x,d));
            });
            Superficie(17,16,true,[&](double i,double j,FColor& c){
                const double x=Hueco(nivel)*(i*2.-1.);
                const double y=Interp(.004+.021*R(lleno)*S(pi*i),-.325,j);
                c=Luz(Mat(0xBA1A2F,221),.77+.15*S(i*pi)+.19*S(12.*j+7.*i));
                return V(x,y,Super(0.,FMath::Min(0.,y))-nivel+CambioZ(x,nivel)-.0025*S(pi*i));
            });
        }
        for(int rama=0;rama<=1;++rama){
            const double q=(rama?M.Rama:M.Asa)*(1.-M.Cierre)*(1.-.83*M.Contacto);
            if(q<.0001)continue;
            const double d=rama?Z.Rama():Z.Asa();
            V origen=rama?Vaso(0.,false,-1):Asa(0,.5,-1);
            const double escala=rama?.020:.009;
            const double r=escala*(.41+.62*R(q/(rama?.78:.22)));
            const double pulso=.95+.16*C(Tiempo*5.7);
            const V inicio=origen+V(.29*r,0.,0.);
            Grano(inicio,V(r*1.31,r*1.096,r*1.33)*pulso,0xBE1728,0.,14);
            if(EnCampo&&q>.0005)Mecha(rama,inicio,r,nivel,d,q);
            if(EnCampo||nivel<=d||q<.006)continue;
            const V fin(0.,.012,Super(0.,0.)-nivel+CambioZ(0.,nivel));
            for(int j=0;j<4;++j){
                const double k=Frac(Tiempo*(rama?.78:.68)+j*.25);
                const double sz=(.64+.28*S(k*pi))*r;
                V centro=FMath::Lerp(inicio,fin,R(k));
                centro.Z+=.009*S(pi*k);
                Grano(centro,V(sz,sz,.014*S(pi*k)+sz),rama?0xAB1628:0xD12331,0.,10);
            }
        }
        if(M.Cierre>.5){
            const V origen=Vaso(0.,false,-1);
            for(int j=0;j<12;++j)Grano(origen+V(.013*Azar(j),.007*S(3.*j),.019*C(2.*j)),V(.007,.008,.006)*M.Cierre,0x81313C,0.,7);
        }
    }
    V Boquilla()const{
        const double x=.005+.42*(1.-M.Punta),z=Interp(.691,-.013,M.Punta);
        return V(x,-.024,z);
    }
    V Paquete()const{
        const bool doble=Ens.Modo==Caso::Control;
        const double factor=doble?Suave(.098,.239,M.T)*(1.-Suave(.489,.62,M.T)):Suave(.04,.26,M.T)*(1.-Suave(.833,.97,M.T));
        const double x=doble?-.204:-.038;
        return V(x-.33*(1.-factor),-.093,Interp(.730,.092,factor)-(doble?.048:.070)*M.Contacto);
    }
    void Instrumentos(){
        if(Ens.Modo==Caso::Presion||Ens.Modo==Caso::Control){
            const bool doble=Ens.Modo==Caso::Control;
            const V centro=Paquete();
            auto telar=[&](double i,double j){
                const double rx=doble?.166:.31;
                V u=centro+V(rx*i,.237*j,0.);
                u.Z=centro.Z-.095+.029*Cuad(i)+.008*C(4.*j)+.024*M.Contacto*(1.-Cuad(i));
                u.Z+=.002*C(42.*i)*S(45.*j);
                u.Y+=.005*C(i*21.);
                return u;
            };
            // Mordazas de la pinza. Ambos extremos arrancan en el mismo tejido
            // que se deforma en pantalla y salen del campo hacia la mano.
            const V unionPinza=centro+V(-.329,-.10,.565);
            for(int lado:{-1,1}){
                const V punto=telar(-.16,.5*lado)+V(0.,0.,.142);
                TArray<V> camino;
                for(int j=0;j<=16;++j){
                    const double v=j/16.;
                    V q=FMath::Lerp(punto,unionPinza,v);
                    q.X+=.065*S(pi*v);
                    q.Y+=.022*lado*S(pi*v);
                    camino.Add(q);
                }
                Tubo(camino,.019,0xB4BBC3,12);
                Grano(punto,V(.021,.019,.027),0xD5DADF,33.,10);
            }
            Tubo({unionPinza,unionPinza+V(-.52,-.039,.57)},.034,0x9EB8C6,11);
            auto color=[&](double i,double j,double z){
                const double mancha=Exp(-Cuad((i-(doble?.58:.1))/.45)-Cuad((j-.38)/1.04)-Cuad(z/.57));
                return Luz(Mezcla(Mat(0xE7DED3,231),Mat(0x90212A,231),Recorta(M.Retirada*(doble?.49:1.7))*mancha),.91+.057*S(81.*i)*S(77.*j));
            };
            Superficie(40,24,true,[&](double i,double j,FColor& c){
                const double x=2.*i-1.,y=2.*j-1.;
                c=color(x,y,0.);return telar(x,y);});
            for(int k=0;k<4;++k){
                Superficie(48,13,k==1||k==2,[&](double i,double j,FColor& c){
                    const double x=k<2?i*2.-1.:k==2?-1.:1.,y=k>=2?i*2.-1.:k==0?1.:-1.;
                    V p=telar(x,y);p.Z+=.149*j;p.Y+=.007*S(5.*j*pi);
                    c=Luz(color(x,y,j),.9+.083*S(6.*j*pi));return p;
                });
            }
            Superficie(26,10,false,[&](double i,double j,FColor& c){
                const double x=i*2.-1.,y=j*2.-1.;c=color(x,y,1.);
                return telar(x,y)+V(0.,0.,.149);});
            for(int j=0;j<=29;++j){
                const double v=2.*j/29.-1.;
                TArray<V> g;
                for(int i=0;i<=16;++i){
                    const double h=i/16.;
                    V p=telar(v,1.);p.Y+=.007*S(5.*h*pi)+.0025*C(9.*h*pi+j*pi);p.Z+=h*.149;
                    g.Add(p);
                }
                Tubo(g,.00189,0xF0E6DF,5);
            }
        }
        if(Ens.Modo==Caso::Aspirar||Ens.Modo==Caso::Control){
            // Extremo cortado, pared y luz de aspiración a la vista. El extremo
            // apunta al líquido, sin formar parte de la rama que controla el vaso.
            const V p=Boquilla(),eje=V(.58,-.26,.78).GetSafeNormal();
            V a,b;eje.FindBestAxisVectors(a,b);
            for(int capa=0;capa<3;capa++)
                Superficie(27,13,capa==1,[&](double i,double j,FColor& c){
                    const double w=i*2.*pi;
                    const double r=capa==2?Interp(.031,.044,j):capa==0?.044:.031;
                    const double avance=capa==2?0.:j*1.3;
                    c=Luz(Mat(capa==1?0x51444A:capa==2?0xD6E1E9:0x98B2C1,220),.85+.32*Cuad(C(2.*w+.7))+.58*FMath::Pow(.5+.5*S(3.*w),13.));
                    return p+(a*C(w)+b*S(w))*r+eje*avance;
                });
            if(M.Aspirador>.05&&M.Escape>.012){
                const V origen=Visible(Ens,M)>.04?V(0.,-.005,-NivelLiquido()):P(-.009,Z.Asa(),.007);
                if(EnCampo){
                    // Continuidad entre el líquido libre y el orificio del aspirador.
                    const V entrada=p+eje*.021;
                    TArray<V> reflujo;
                    for(int j=0;j<17;++j){
                        const double k=j/16.;
                        V pt=FMath::Lerp(origen,entrada,k);
                        pt.X+=.0035*S(pi*k)*S(1.41*Tiempo+2.*k);
                        pt.Y+=.018*S(pi*k);
                        reflujo.Add(pt);
                    }
                    Tubo(reflujo,(.004+.006*Visible(Ens,M))*R(M.Aspirador),0x911524,9);
                }
                for(int j=0;j<6;++j){
                    const double k=Frac(1.06*Tiempo+j/6.);
                    const V centro=FMath::Lerp(origen,p,k);
                    Grano(centro,V(.0068,.0068,.021)*R(M.Aspirador),0x9F1931,0.,8);
                }
            }
        }
    }
    void Nombres(){
        if(Plano==6){
            Marca(P(-.215,.048,.014),TEXT("Epidermis"),-1,.78,Crema);
            Marca(P(.273,.187,.018),TEXT("Dermis papilar"),1,.15,Rosa);
            Marca(P(-.341,.836,.018),TEXT("Dermis reticular"),-1,-.17,Rosa);
            if(U<.16)Marca(P(.634,2.52,.066),TEXT("Hipodermis"),1,-.5,Miel);
        }else if(Plano==3||Plano==8){
            Marca(P(-.86,.044),TEXT("Epidermis"),-1,.77,Crema);
            Marca(P(.62,.88),TEXT("Dermis"),1,.35,Rosa);
            Marca(P(-.73,2.69,.052),TEXT("Hipodermis"),-1,-.52,Miel);
            if(Plano==3&&U>.36)Marca(P(.81,1.86,.082),TEXT("Vasos profundos"),1,-.25,Rojo);
        }else if(Plano==4){
            Marca(P(-.033,.008,.004),TEXT("Capa córnea"),-1,.74,Crema);
            Marca(P(.082,.054,.004),TEXT("Queratinocitos"),1,.39,Rosa);
            Marca(P(-.082,Basal(-.082)*.925,.006),TEXT("Capa basal"),-1,-.25,Agua);
            Marca(Asa(0,.5),TEXT("Capilar dérmico"),1,-.51,Rojo);
        }else if(Plano==5){
            Marca(P(-.072,.052,.004),TEXT("Epidermis"),-1,.78,Crema);
            Marca(Asa(0,.50),TEXT("Asa capilar"),1,.28,Rojo);
            Marca(P(.0001,.103,.003),TEXT("Papila dérmica"),-1,.09,Rosa);
            if(U<.59)Marca(Asa(0,Interp(.23,.86,Suave(.03,.577,U))),TEXT("Glóbulo rojo"),1,-.55,Blanco);
            else Marca(P(.028,.084,.018),TEXT("Difusión"),1,.78,Agua);
        }else if(Plano==7){
            Marca(P(.345,2.41,.052),TEXT("Tabique"),1,-.17,Crema);
            Marca(P(-1.13,1.79,.081),TEXT("Vasos"),-1,.66,Rojo);
            Marca(P(.413,1.51,.012),TEXT("Dermis"),1,.74,Rosa);
        }else if(Plano==9){
            Marca(P(-.094,.034,.006),TEXT("Epidermis"),-1,.70,Crema);
            Marca(Asa(0,.5),TEXT("Asa intacta"),-1,-.33,Rojo);
            if(M.Profundidad>.003)Marca(P(0.,M.Profundidad),TEXT("Abertura"),1,.47,Agua);
            Marca(P(.11,.19),TEXT("Dermis"),1,-.60,Rosa);
        }else if(Plano>=10&&Plano<=12){
            Marca(P(-.10,.042,.006),TEXT("Epidermis"),-1,.72,Crema);
            Marca(Asa(0,.5,-1),M.Asa>0.?TEXT("Asa lesionada"):TEXT("Asa capilar"),-1,.13,Rojo);
            if(M.Asa>0.)Marca(V(0.,.018,-NivelLiquido()),TEXT("Sangre visible"),1,.28,Rojo);
            if(Plano>10&&U+Plano-11.>.09)Marca(Vaso(-.074,false,-1),TEXT("Arteriola"),-1,-.61,Rojo);
        }else{
            if(M.Profundidad<Z.Asa()){
                Marca(Asa(0,.50),TEXT("Capilar intacto"),1,-.14,Agua);
                Marca(P(-.30,.041,.003),TEXT("Epidermis"),-1,.30,Crema);
            }else{
                const bool rama=M.Rama>0.;
                Marca(rama?Vaso(-.086,false,-1):Asa(0,.46),rama?TEXT("Arteriola"):TEXT("Capilar"),-1,-.50,Rojo);
                if(M.Reserva>.012)Marca(V(0.,.019,-NivelLiquido()),TEXT("Acumulación"),1,-.12,Rojo);
                else Marca(rama?Vaso(0.,false,-1):Asa(0,.5,-1),M.Cierre>.91?TEXT("Menor salida"):TEXT("Fuente activa"),1,-.48,Agua);
            }
            if(M.Punta>.02)Marca(Boquilla()+V(.045,.001,.062),TEXT("Aspirador"),1,.69,Blanco);
            if((Ens.Modo==Caso::Presion||Ens.Modo==Caso::Control)&&Paquete().Z<.359)
                Marca(Paquete()+V(0.,.225,0.),M.Contacto>.68?TEXT("Compresión"):TEXT("Gasa"),-1,.71,Crema);
            else Marca(P(-.32,.232),TEXT("Dermis"),-1,.17,Rosa);
        }
    }
    void Generar(V& centro,double& alto,double& giro,double& eleva){
        const int anterior=E.Capa;E.Capa=0;
        Camara(centro,alto,giro,eleva);
        Paredes();Epidermis();Conjuntivo();Adiposo();Anexos();Red();Sangre();Instrumentos();Nombres();
        E.Capa=anterior;
    }
};
}