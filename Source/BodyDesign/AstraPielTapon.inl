#pragma once

// Arteriola de la dermis en un corte longitudinal de lectura. La cara anterior
// omitida para ver la luz es distinta de la lesión focal de la pared superior.
// Unidades locales en µm, salida al atlas en cm. Tiempo docente y colores
// convencionales. Se separan procesos que se superponen durante la hemostasia.
// https://www.nhlbi.nih.gov/es/salud/trastornos-de-la-coagulacion-sanguinea/como-se-forman
// https://pmc.ncbi.nlm.nih.gov/articles/PMC7787005/
// https://www.ncbi.nlm.nih.gov/books/NBK263/

namespace AstraPielTapon {
namespace Dermis {
using V = FVector;
constexpr double Cm = .0001, Pi = UE_DOUBLE_PI, Largo = 54.;
constexpr double Inicio = -.206, FondoHerida = .455, Final = Pi+.187;
constexpr uint8 Celula = 221, Tejido = 231, Fibra = 223;

inline double S(double a, double b, double x)
{
    const double q=FMath::Clamp((x-a)/(b-a),0.,1.);
    return q*q*(3.-2.*q);
}
inline double Sen(double x){return FMath::Sin(x);}
inline double Cos(double x){return FMath::Cos(x);}
inline double Mezcla(double a,double b,double s){return a+(b-a)*s;}
inline V Punto(V a,V b,double s){return a+(b-a)*s;}
inline V Arco(V a,V b,V c,V d,double s)
{
    const double q=1.-s;
    return a*(q*q*q)+b*(3.*s*q*q)+c*(3.*q*s*s)+d*(s*s*s);
}
inline FColor Tinta(uint32 rgb,uint8 mat)
{
    FColor c=AstraColor(rgb).ToFColor(false);
    c.A=mat;
    return c;
}
inline FColor Luz(FColor c,double f)
{
    auto l=[f](uint8 a){return uint8(FMath::Clamp(a*f+.5,0.,255.));};
    return FColor(l(c.R),l(c.G),l(c.B),c.A);
}
inline FColor Tono(FColor a,FColor b,double s)
{
    auto l=[s](uint8 x,uint8 y){return uint8(Mezcla(x,y,s)+.5);};
    return FColor(l(a.R,b.R),l(a.G,b.G),l(a.B,b.B),a.A);
}

struct FMicro {
    FAstraDibujo& E;
    FAstraPiel& G;
    const double F,Tiempo,Abre,Contraccion;
    double Campo=0.;
    explicit FMicro(FAstraDibujo& e,double f,double reloj)
        : E(e),G(e.Piel[0]),F(f),Tiempo(reloj),Abre(S(.22,.45,F)),Contraccion(S(.37,.87,F)) {}

    // Malla de dos parámetros. Normales en el espacio local antes de
    // reducir la escala. La orientación se conserva al girar la cámara.
    template<class Func>
    void Parche(int32 nx,int32 ny,bool invertir,Func muestra)
    {
        const int32 k=G.V.Num(),paso=nx+1;
        for(int32 j=0;j<=ny;++j)for(int32 i=0;i<=nx;++i) {
            FColor color(0,0,0,Tejido);
            const V p=muestra(double(i)/nx,double(j)/ny,color);
            G.Vertice(p,V::ZeroVector,color);
        }
        for(int32 j=0;j<=ny;++j)for(int32 i=0;i<=nx;++i) {
            const int32 a=k+i+j*paso;
            const V dx=G.V[a+(i<nx)]-G.V[a-(i>0)];
            const V dy=G.V[a+(j<ny?paso:0)]-G.V[a-(j>0?paso:0)];
            const V normal=invertir?(dy^dx):(dx^dy);
            G.N[a]=normal.GetSafeNormal(1.e-21,V::UpVector);
            if(i==nx||j==ny)continue;
            const int32 b=a+(invertir?paso:1),c=a+(invertir?1:paso),d=a+paso+1;
            G.Cara(a,b,d);G.Cara(a,d,c);
        }
    }
    void MaterialDesde(int32 base,uint8 clase)
    {
        for(int32 j=base;j<G.C.Num();++j)G.C[j].A=clase;
    }
    void Hebra(V a,V b,V c,V d,double radio,uint32 rgb,int32 n=9,double fin=1.)
    {
        if(fin<.012||radio<.002)return;
        TArray<V> linea;linea.Reserve(n+1);
        for(int32 j=0;j<=n;++j)linea.Add(Arco(a,b,c,d,fin*j/n));
        const int32 k=G.V.Num();
        E.Tubo(linea,radio,rgb,7);
        MaterialDesde(k,Fibra);
    }
    void Rot(V p,const TCHAR* texto,int32 lado,double h,uint32 rgb)
    {
        E.Rotulo(p*Cm,texto,lado,h*Campo*Cm,rgb);
    }
    static double Eje(double x){return .55*Sen(x*.098)+.23*Sen(.14*x);}
    double Radio(double x)const
    {
        const double local=FMath::Exp(-.0046*x*x);
        return 10.45+.11*Sen(.22*x)-1.35*local*Contraccion;
    }
    static double Angulo(double s)
    {
        // Doce intervalos sobre la brecha, con la misma costura al fondo.
        if(s<=.25)return Mezcla(Inicio,FondoHerida,1.-Cos(2.*Pi*s));
        return Mezcla(FondoHerida,Final,(s-.25)/.75);
    }
    double Labio(double lado,double ang)const
    {
        const double q=(ang+.028)/(.028+FondoHerida);
        const double mitad=5.12*FMath::Sqrt(FMath::Max(0.,1.-q*q));
        return lado*Abre*mitad*(1.+.039*Sen(27.*ang+lado)+.026*Cos(49.*ang-lado));
    }
    double Abscisa(double lado,double s,double ang)const
    {
        return Mezcla(Labio(lado,ang),lado*Largo,s*(.57+.43*s));
    }
    V Pared(double x,double a,double h)const
    {
        const double r=Radio(x)+h*(3.08+.24*Contraccion*FMath::Exp(-.0046*x*x))
                    +.071*Sen(x*.94+2.7*a)*Cos(7.4*a-.17*x)+.034*Sen(16.2*a+1.6*x);
        return V(x,-r*Sen(a),Eje(x)+r*Cos(a));
    }
    void Arteriola()
    {
        const FColor fondo=Tinta(0x602638,Tejido),zona=Tinta(0xAE4A51,Tejido);
        const FColor externa=Tinta(0xA65856,Tejido),musculo=Tinta(0xB85C5B,Tejido);
        const FColor borde=Tinta(0xEFAC88,Tejido),banda=Tinta(0x823848,Tejido);
        auto corte=[&](double x,double a,double h) {
            const double v=Sen(1.4*x+.36*Cos(5.*h)+a);
            const double nivel=.84+.12*v+.055*Cos(4.8*x-5.*h);
            const FColor c=Tono(borde,musculo,S(.10,.26,h));
            const FColor capa=Tono(c,banda,.49*S(.58,.78,h));
            return Luz(Tono(capa,borde,.57*S(.81,1.,h)),nivel);
        };
        for(int32 lado:{-1,1}) {
            for(int32 ext=0;ext<2;++ext) {
                Parche(81,48,ext?lado>0:lado<0,[&](double s,double t,FColor& c) {
                    const double a=Angulo(t),x=Abscisa(lado,s,a);
                    const double v=Sen(.22*x+6.8*a+.42*Sen(x*.26))*.074+.039*Cos(16.*a-1.26*x);
                    const double l=.42+.43*(1.-FMath::Abs(Sen(a)))+.14*Cos(2.*a);
                    c=Luz(ext?externa:Tono(fondo,zona,l),.94+v);
                    return Pared(x,a,double(ext));
                });
            }
            for(int32 inferior=0;inferior<2;++inferior) {
                const double a=inferior?Final:Inicio;
                Parche(81,14,inferior?lado<0:lado>0,[&](double s,double h,FColor& c) {
                    const double x=Abscisa(lado,s,a);
                    c=corte(x,a,h);
                    return Pared(x,a,h);
                });
            }
            // El hueco atraviesa todo el espesor. La cara expuesta de cada
            // labio se suelda a los vértices interior y exterior del cilindro.
            if(Abre>.00001) {
                Parche(12,14,lado<0,[&](double s,double h,FColor& c) {
                    const double a=Angulo(.25*s),x=Labio(lado,a);
                    c=Tono(corte(x,a,h),borde,.23+.09*Cos(31.*s));
                    return Pared(x,a,h);
                });
            }
            Parche(48,14,lado>0,[&](double t,double h,FColor& c) {
                const double a=Angulo(t);
                c=corte(lado*Largo,a,h);
                return Pared(lado*Largo,a,h);
            });
        }
        // El relieve del endotelio sigue el eje del vaso. El patrón de la
        // capa muscular que lo rodea cambia de radio junto con la pared.
        const int32 desde=G.V.Num();
        for(int32 j=0;j<5;++j) {
            const double ang=.49+.585*j;
            for(int32 k=-2;k<=2;++k) {
                const double x=18.*k+4.3*Sen(j*1.61+k*.9);
                if(ang<.6&&FMath::Abs(x)<7.)continue;
                const double a=ang+.067*Cos(.74*k+1.36*j);
                const V normal(0.,-Sen(a),Cos(a));
                E.Bola(Pared(x,a,0.)-normal*.09,V(3.8+.42*Cos(j+k),1.05,.36),
                    0x974957,FRotator(3.*Cos(.1*x),0.,-a*180./Pi),16);
            }
        }
        MaterialDesde(desde,Tejido);
        // Hebras subendoteliales visibles solamente al exponerse el borde.
        if(Abre<.05)return;
        for(int32 lado:{-1,1})for(int32 j=0;j<9;++j) {
            const double a=Inicio+.058*j,h=.14+.13*Cos(1.53*j);
            const V p=Pared(Labio(lado,a),a,h);
            const V v(-lado*Abre*(.48+.27*Cos(4.2*j)),.14*Sen(j*1.3),.42*Sen(j*2.1));
            Hebra(p-v*.18,p+v*.27+V(0.,.07,.21),p+.63*v,p+v,.073*Abre,0xEBA781,5);
        }
    }

    void Conectivo()
    {
        // Haces que rodean la arteriola a distinta profundidad. Dejar libre
        // el volumen en que se reúnen los hematíes extravasados.
        for(int32 j=0;j<13;++j) {
            const double z=j<8?13.+2.21*j:-14.9-2.53*(j-8);
            const double y=-8.9-1.7*(j%5);
            const double inclinacion=.21*Sen(j*2.85+.74);
            for(int32 k=0;k<3;++k) {
                TArray<V> camino;camino.Reserve(41);
                for(int32 i=0;i<=40;++i) {
                    const double x=2.8*(i-20),onda=x*.20+j*1.23;
                    const double h=z+inclinacion*x+1.25*Cos(onda)+.39*Sen(onda*1.9+.19*k)+.62*k;
                    camino.Add(V(x,y+.98*Sen(onda*1.25)+.38*k,h));
                }
                const int32 b=G.V.Num();
                E.Tubo(camino,k==0?.73:.30+.054*(j%3),j%3==1?0x663F4A:0x80534F,8);
                for(int32 n=b;n<G.C.Num();++n) {
                    const V p=G.V[n];
                    G.C[n]=Luz(G.C[n],.55+.026*(p.Y+14.)+.075*Cos(.29*p.X+j));
                    G.C[n].A=Tejido;
                }
            }
        }
    }
    void Hematie(V p,double r,double rot,double sesgo,double luz)
    {
        // Reusar el perfil bicóncavo de AstraDibujo en detalle alto. La
        // razón axial y el tono de ilustración no codifican una medición.
        const int32 b=G.V.Num();
        E.Hematie(V::ZeroVector,r,.92);
        const FQuat q=FRotator(0.,sesgo,rot).Quaternion();
        const FColor rojo=Tinta(0xDC302F,Celula),surco=Tinta(0xA01D32,Celula);
        for(int32 i=b;i<G.V.Num();++i) {
            V d=G.V[i],n=G.N[i];
            const double s=(d.X*d.X+d.Y*d.Y)/(r*r);
            d.Z*=.76;n.Z/=.76;
            G.V[i]=p+q.RotateVector(d);
            G.N[i]=q.RotateVector(n.GetSafeNormal());
            G.C[i]=Luz(Tono(surco,rojo,S(.05,.62,s)),luz*(1.-.21*S(.87,1.,s)));
        }
    }
    void Flujo()
    {
        // Dos hileras de referencia para seguir el movimiento entre planos.
        // Las células sólo se reciclan fuera del campo. El reloj global
        // mantiene la misma fase al pausar, volver y cambiar de plano.
        const double pulso=Tiempo+.018*Sen(7.7*Tiempo);
        for(int32 fila=0;fila<2;++fila) {
            const double salto=fila?12.4:14.9;
            const double d=pulso*(fila?8.6:10.65)+fila*5.6;
            const int32 centro=FMath::FloorToInt32(-d/salto);
            for(int32 i=centro-5;i<=centro+5;++i) {
                const double semilla=i*2.14+fila*1.67;
                const double x=d+i*salto+1.21*Cos(semilla);
                if(FMath::Abs(x)>Largo-4.)continue;
                const double f=semilla+.69*Tiempo;
                const double y=(fila?-4.82:.19)+.22*Sen(f);
                const double h=(fila?.83:-3.31)+.46*Cos(.15*x+semilla);
                const double z=Eje(x)+h*Radio(x)/10.45;
                Hematie(V(x,y,z),3.67+.12*Sen(semilla*2.2),83.+21.*Sen(f),17.*Cos(f*.87),fila?.79:1.);
            }
        }
    }
    V Desvio(int32 i)const
    {
        // Entrada desde el interior, curvatura junto al defecto y depósito
        // entre las fibras. El último hematíe cruza antes del primer anclaje.
        const double t=F-(.48+.238*i);
        const V a(-4.85,-.68,4.39),b(.12,-.68,14.3);
        if(t<-.09) {
            const double x=a.X+76.*(t+.09);
            return V(x,a.Y,a.Z+Eje(x)-Eje(a.X));
        }
        if(t<.12)return Arco(a,V(.47,-.68,4.39),V(.14,-.68,10.04),b,(t+.09)/.21);
        const V destino(i==0?7.62:i==1?-7.35:.18,i==0?-.21:i==1?-1.08:-1.94,
                        i==0?18.25:i==1?17.87:19.58);
        const double s=FMath::Clamp((t-.12)/.245,0.,1.);
        return Arco(b,b+V(0.,0.,4.98),destino,destino,s);
    }
    void Sangrado()
    {
        // El material translúcido delimita el volumen ya extravasado.
        // Se conserva al cerrarse la fuga, sin borrar células.
        const double entrada=S(.37,.64,F),mancha=S(.56,.95,F);
        if(entrada>.015) {
            E.Capa=1;
            FAstraPiel& fluido=E.Piel[1];
            const int32 k=fluido.V.Num();
            const V p(.19+1.26*Sen(Pi*mancha),-1.23,11.18+6.31*entrada);
            E.Bola(V::ZeroVector,V(1.,1.,1.),0xAC2135,FRotator::ZeroRotator,46);
            const V r(entrada*(4.21+7.5*mancha),entrada*4.1,entrada*(4.72+1.52*mancha));
            for(int32 i=k;i<fluido.V.Num();++i) {
                const V d=fluido.V[i];
                const double s=1.+.089*Sen(5.4*d.X+2.*d.Z)*Cos(4.6*d.Y)+.044*Cos(9.*d.X-4.5*d.Z);
                V q=d*r*s;
                // Las extensiones laterales descansan fuera de la pared.
                q.Z+=1.34*d.X*d.X*mancha;
                fluido.V[i]=p+q;
                fluido.N[i]=(d/r).GetSafeNormal();
            }
            // El cuello de la pérdida se angosta al ocupar las plaquetas
            // el defecto. La mancha exterior permanece al sellarse la pared.
            const double paso=S(.39,.56,F)*(1.-S(1.22,1.78,F));
            if(paso>.01) {
                const double radio=2.46*paso;
                TArray<V> columna;
                for(int32 j=0;j<=11;++j) {
                    const double s=j/11.;
                    columna.Add(V(.19*Sen(3.8*s+Tiempo),-1.47-.21*s,
                                  Mezcla(Radio(0.)-.66,p.Z+.28,s)));
                }
                E.Tubo(columna,radio,0xBC283E,20);
            }
            E.Capa=0;
        }
        for(int32 j=0;j<3;++j) {
            const V p=Desvio(j);
            if(p.X<-Largo+4.)continue;
            const double q=S(13.9,18.,p.Z);
            Hematie(p,3.61+.09*Cos(2.5*j),87.+q*29.*Cos(2.8*j),4.+q*18.*Sen(3.74*j),.98-.18*q);
        }
    }

    struct FAnclaje {double X,Y,Z,Fin;};
    // Primero los labios. Otras plaquetas hacen contacto con las adheridas
    // desde el lado de la luz. Los sitios posteriores dan espesor al tapón.
    static constexpr FAnclaje Sitios[]={
        {-4.79, 1.24, 8.12,1.18},{ 4.86, 1.18, 9.12,1.31},
        {-4.60,-1.23, 8.28,1.34},{ 4.68,-1.25, 9.24,1.40},
        {-2.48, 1.16, 9.17,1.42},{ 2.37, 1.23, 9.76,1.51},
        {-2.34,-1.12, 9.33,1.48},{ 2.42,-1.16, 9.74,1.56},
        { -.16, 1.16, 9.52,1.63},{  .19,-1.15, 9.62,1.69},
        {-2.88,-3.14, 8.55,1.54},{ 2.76,-3.08, 8.86,1.63},
        { -.03,-3.09, 9.04,1.73},{-3.15,  .08, 7.31,1.76},
        { 3.20,  .22, 7.85,1.80},{ -.99, -.45, 7.69,1.86},
        { 1.10,  .98, 7.71,1.93}
    };
    static V Sitio(int32 j){const auto& s=Sitios[j];return V(s.X,s.Y,s.Z);}
    V Posicion(int32 j)const
    {
        const auto& a=Sitios[j];
        const double t=FMath::Max(0.,a.Fin-F);
        const double d=t<.07?705.*t*t:98.7*(t-.035);
        const double x=a.X-d;
        const double y=a.Y+.31*Sen(.17*x+3.8*j);
        const double z=Eje(x)+Radio(x)-4.20+.36*Cos(1.67*j+.21*x);
        const double s=S(.058,0.,t);
        return V(x,Mezcla(y,a.Y,s),Mezcla(z,a.Z,s));
    }
    void Plaqueta(int32 j)
    {
        const V p=Posicion(j);
        if(p.X<-Largo+2.)return;
        const double fase=j*1.781+1.24;
        const double act=S(Sitios[j].Fin-.025,Sitios[j].Fin+.093,F);
        const double balanceo=Sen(.39*p.X+fase)*(1.-act);
        const FQuat q=FRotator(0.,18.*Cos(fase)+11.*balanceo,68.+32.*Sen(fase)+24.*balanceo).Quaternion();
        const V escala=V(1.42-.13*act,1.43-.29*act,.55+.40*act)*(1.+.043*Sen(fase));
        const FColor base=Tinta(j%3==0?0xF4BA62:0xEB9E50,Celula);
        const FColor claro=Tinta(0xFFD989,Celula);
        // Disco sin núcleo. El relieve y su normal varían juntos al activarse.
        const V va(5.21,2.78,1.14),vb(-3.47,4.86,5.75),vc(8.02,-2.93,7.18);
        const double amp=.013+.069*act;
        const int32 k=G.V.Num();
        E.Bola(V::ZeroVector,V(1.,1.,1.),0xEDB672,FRotator::ZeroRotator,26);
        for(int32 i=k;i<G.V.Num();++i) {
            const V d=G.V[i];
            const double a=(va|d)+fase,b=(vb|d)-.37*fase,c=(vc|d)+fase;
            const double r=1.+amp*(Sen(a)*Cos(b)+.54*Sen(c));
            const V grad=(va*(Cos(a)*Cos(b))-vb*(Sen(a)*Sen(b))+vc*(.54*Cos(c)))*amp;
            const V n=(d*(r+(grad|d))-grad)/escala;
            G.V[i]=p+q.RotateVector(d*escala*r);
            G.N[i]=q.RotateVector(n.GetSafeNormal());
            const double detalle=Sen(14.*d.X+3.*d.Y)*Cos(11.*d.Z-4.*d.X);
            G.C[i]=Luz(Tono(base,claro,.23+.17*Sen(b)),.92+.094*detalle+.84*(r-1.));
        }
        if(act<.062)return;
        for(int32 i=0;i<7;++i) {
            const double a=fase+.8976*i+.14*Sen(3.53*i+fase);
            const V d(Cos(a),Sen(a),.31*Cos(2.14*i+fase));
            const V radial=q.RotateVector(d.GetSafeNormal()*escala);
            const V lat=q.RotateVector(V(-Sen(a),Cos(a),.31*Sen(fase+i)));
            const V baseBrazo=p+radial*.78;
            const V punta=p+radial*(.95+act*(.48+.25*Cos(i*3.54+fase)))+lat*(.19*act);
            Hebra(baseBrazo,baseBrazo+radial*.38+lat*(.15*act),punta-radial*.17-lat*(.11*act),
                  punta,.093*act,0xFFD280,5);
        }
    }

    static V Nudo(int32 i,int32 j,int32 capa)
    {
        const double s=5.13*i+2.42*j+.97*capa;
        const double x=-5.22+1.74*i+.31*Cos(s);
        const double y=2.15-2.47*capa+.37*Sen(s*1.42)+.14*Cos(1.72*j);
        const double z=7.14+.97*j+.29*Sen(s)+.051*x+.029*x*x;
        return V(x,y,z);
    }
    void Fibrina()
    {
        if(F<=2.07)return;
        // Crecimiento determinista desde la pared hacia el centro. Los dos
        // planos de nudos comparten puentes oblicuos. El calibre de las hebras
        // está realzado para seguirlas a resolución de pantalla.
        for(int32 capa=0;capa<2;++capa)for(int32 i=0;i<=6;++i)for(int32 j=0;j<=4;++j) {
            const V a=Nudo(i,j,capa);
            const double semilla=2.67*i+5.34*j+.62*capa;
            const double paso=2.07+.136*FMath::Min(i,6-i)+.038*FMath::Abs(j-2)+.058*capa;
            auto unir=[&](V b,double clave) {
                const double h=semilla+clave;
                const double t=paso+.041*(.5+.5*Sen(h));
                const double largo=S(t,t+.17,F);
                if(largo<.018)return;
                const V panza(.16*Sen(2.1*h),.15*Cos(h),.19*Sen(h+.76));
                const double radio=(.082+.014*Sen(h))*S(0.,.36,largo);
                Hebra(a,Punto(a,b,.37)+panza,Punto(a,b,.72)+panza*.66,b,
                      radio,capa?0xDDBD99:0xFFF0CF,6,largo);
            };
            if(i!=3)unir(Nudo(i+(i<3?1:-1),j,capa),1.);
            if(j<4)unir(Nudo(i,j+1,capa),2.);
            if(j<4&&i!=3&&((j+2*i+capa)%3!=0))
                unir(Nudo(i+(i<3?1:-1),j+1,capa),3.);
            if(!capa&&(i+j)%3==1)unir(Nudo(i,j,1),4.);
        }
    }

    void Camara(V& centro,double& alto,double& giro,double& eleva)
    {
        const double acerca=S(.41,1.40,F),detalle=S(1.46,2.30,F),vuelve=S(2.61,2.99,F);
        Campo=48.-13.*acerca-9.*detalle+11.*vuelve;
        centro=V(0.,0.,2.4+4.5*acerca+2.2*detalle-3.3*vuelve)*Cm;
        alto=Campo*Cm;
        giro=-98.+6.*acerca+6.*detalle-7.*vuelve;
        eleva=5.+3.5*acerca-5.*detalle+2.*vuelve;
    }
    void Rotulos(int32 plano)
    {
        constexpr uint32 claro=0xF3DDBF,rojo=0xFFA497,miel=0xFFD17A,agua=0x8AE2DD;
        if(plano==0) {
            Rot(Pared(-13.,Inicio,.48),TEXT("Pared del vaso"),-1,.086,claro);
            Rot(V(-10.7,0.,.33),TEXT("Interior del vaso"),-1,-.092,agua);
            if(F>.32&&F<.565)Rot(Pared(Labio(1.,Inicio),Inicio,.35),TEXT("Abertura"),1,.092,rojo);
            if(F>=.565)Rot(Desvio(0),TEXT("Sangre en la dermis"),1,.062,rojo);
            if(F>.59)Rot(Pared(1.62,Final,.16),TEXT("Pared contraída"),1,-.031,claro);
        } else if(plano==1) {
            Rot(Posicion(0),F<1.18?TEXT("Plaqueta"):TEXT("Plaqueta adherida"),-1,.128,miel);
            Rot(V(-7.8,0.,1.2),TEXT("Interior del vaso"),-1,-.065,agua);
            if(F<1.56)Rot(Pared(Labio(1.,Inicio),Inicio,.45),TEXT("Borde de la lesión"),1,.098,claro);
            else Rot(Sitio(5),TEXT("Plaquetas unidas"),1,.099,miel);
        } else {
            Rot(Sitio(4),TEXT("Tapón de plaquetas"),-1,.145,miel);
            if(F>2.25)Rot(Nudo(5,2,0),TEXT("Red de fibrina"),1,.142,0xFFF0CF);
            Rot(V(6.37,0.,1.5),TEXT("Paso abierto"),1,-.044,agua);
        }
    }
};
} // namespace Dermis

inline void Mostrar(FAstraDibujo& e,int32 plano,double u,double segundos,
                    FVector& centro,double& alto,double& giro,double& eleva)
{
    // No limpiar el dibujo anfitrión ni transformar otras piezas ya emitidas.
    const int32 capa=e.Capa;
    const int32 base[2]={e.Piel[0].V.Num(),e.Piel[1].V.Num()};
    const int32 fase=FMath::Clamp(plano,0,2);
    const double f=fase+FMath::Clamp(u,0.,1.);
    e.Capa=0;
    Dermis::FMicro micro(e,f,segundos);
    micro.Camara(centro,alto,giro,eleva);
    micro.Conectivo();
    micro.Arteriola();
    micro.Flujo();
    micro.Sangrado();
    for(int32 j=0;j<int32(UE_ARRAY_COUNT(Dermis::FMicro::Sitios));++j)micro.Plaqueta(j);
    micro.Fibrina();
    micro.Rotulos(fase);
    for(int32 c=0;c<2;++c) {
        auto& puntos=e.Piel[c].V;
        for(int32 i=base[c];i<puntos.Num();++i)puntos[i]*=Dermis::Cm;
    }
    e.Capa=capa;
}
} // namespace AstraPielTapon
