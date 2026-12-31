// Geometría nativa. Todos los objetos comparten las mismas coordenadas, también al girar la cámara.
namespace AstraQuirofano {
using V=FVector;using M=FAstraPiel;using D=FAstraDibujo;
using Puntos=TArray<V>;
constexpr double Tau=UE_DOUBLE_PI*2.;
constexpr uint32 Verde=0x75EDCF,Azul=0x8CC8F8,Oro=0xFFC17D,Perla=0xEDF7FA,Coral=0xFF9281;
static const V X(1.,0.,0.),Y(0.,1.,0.),Z(0.,0.,1.),O(0.,0.,0.);
static double S(double u,double a=0.,double b=1.){return Sim::Rampa(u,a,b);}
static double L(double x,double y,double t){return x+(y-x)*t;}
static V L(V x,V y,double t){return x+(y-x)*t;}
static double Frac(double t){return t-std::floor(t);}
static double H(int i){uint32 v=uint32(i)*0x9E3779B9U;v=(v^(v>>16))*0x21f0aaadU;v=(v^(v>>15))*0x735a2d97U;return double(v^(v>>15))/4294967296.;}
static double G(double t){return std::exp(-t*t);}
static uint8 Byte(double t){return uint8(FMath::Clamp(t+.5,0.,255.));}
static FColor C(uint32 c){return AstraColor(c).ToFColor(false);}
static FColor Ton(FColor c,double f){return FColor(Byte(c.R*f),Byte(c.G*f),Byte(c.B*f),c.A);}
static FColor Mez(FColor a,FColor b,double f){return FColor(Byte(L(a.R,b.R,f)),Byte(L(a.G,b.G,f)),Byte(L(a.B,b.B,f)),a.A);}
struct Cam{
    V Centro;double Alto,Giro,Eleva;
};
static Cam Via(Cam a,Cam b,double f){
    if(f<=0.)return a;if(f>=1.)return b;
    const double h=a.Alto*std::pow(b.Alto/a.Alto,f);
    const double r=(1.-f)*h/((1.-f)*h+f*a.Alto);
    return {L(b.Centro,a.Centro,r),h,a.Giro+FMath::FindDeltaAngleDegrees(a.Giro,b.Giro)*f,L(a.Eleva,b.Eleva,f)};
}
struct Base {
    V o,ex,ey,ez;
    explicit Base(V v=O,V a=X,V b=Z){
        o=v;ex=a.GetSafeNormal();ey=(b^ex).GetSafeNormal();
        if(ey.IsNearlyZero())ey=(Y^ex).GetSafeNormal();
        ez=ex^ey;
    }
    V Dir(V v)const{return ex*v.X+ey*v.Y+ez*v.Z;}
    V operator()(double x,double y=0.,double z=0.)const{return o+ex*x+ey*y+ez*z;}
    V operator()(V v)const{return o+Dir(v);}
};
static V Bezier(V a,V b,V c,V d,double u){const double r=1.-u;return a*(r*r*r)+b*(3.*r*r*u)+c*(3.*r*u*u)+d*(u*u*u);}
static Puntos Cable(V a,V b,V c,V d,int n=24){
    Puntos v;v.Reserve(n+1);for(int i=0;i<=n;i++)v.Add(Bezier(a,b,c,d,double(i)/n));return v;
}
static Puntos Curva(const Puntos& p,int pasos=7){
    if(p.Num()<2)return p;
    Puntos z;z.Reserve(p.Num()*pasos);
    for(int i=0;i+1<p.Num();i++){
        const V a=p[i],b=p[i+1],c=a+(b-p[FMath::Max(i-1,0)])*(1./6.),d=b-(p[FMath::Min(i+2,p.Num()-1)]-a)*(1./6.);
        for(int j=0;j<pasos;++j)z.Add(Bezier(a,c,d,b,double(j)/pasos));
    }
    z.Add(p.Last());return z;
}
static V En(const Puntos& p,double u){
    if(!p.Num())return O;if(p.Num()<2)return p[0];
    const double x=FMath::Clamp(u,0.,1.)*(p.Num()-1);
    const int32 j=FMath::Min(int32(x),p.Num()-2);return L(p[j],p[j+1],x-j);
}
static void Giro(M& g,int i,const Base& frame){
    for(int j=i;j<g.V.Num();j++){g.V[j]=frame(g.V[j]);g.N[j]=frame.Dir(g.N[j]);}
}
static void Unir(M& g,int a,int b,int c,int d,bool inv=false){
    if(inv){g.Cara(a,c,b);g.Cara(b,c,d);}else{g.Cara(a,b,c);g.Cara(c,b,d);}
}
// Superficie regular. La normal calculada con las dos tangentes mantiene la curvatura en los pliegues.
template<class F,class Color>
static void Tela(M& g,int nx,int ny,F pos,Color color,bool inv=false){
    const int inicio=g.V.Num(),paso=nx+1;
    g.V.Reserve(inicio+paso*(ny+1));g.N.Reserve(inicio+paso*(ny+1));g.C.Reserve(inicio+paso*(ny+1));
    for(int j=0;j<=ny;j++)for(int i=0;i<=nx;i++){
        const double u=double(i)/nx,v=double(j)/ny;const V p=pos(u,v);
        g.Vertice(p,Z,color(u,v,p));
    }
    for(int j=0;j<=ny;j++)for(int i=0;i<=nx;i++){
        const int k=inicio+j*paso+i;
        const V da=g.V[k+(i<nx?1:0)]-g.V[k-(i?1:0)],db=g.V[k+(j<ny?paso:0)]-g.V[k-(j?paso:0)];
        V n=(da^db).GetSafeNormal(1.e-24);if(n.IsNearlyZero())n=j?g.N[k-paso]:Z;else if(inv)n=-n;
        g.N[k]=n;
        if(i<nx&&j<ny)Unir(g,k,k+1,k+paso,k+paso+1,inv);
    }
}
// Anillos y sólidos de superficie curva, con tapa real y muescas para bridas y válvulas.
static void Disco(M& g,V p,V eje,double r,uint32 rgb,int n=22,double ri=0.,double ini=0.,double fin=Tau){
    Base b(p,eje);const FColor color=C(rgb);const int i0=g.V.Num();
    for(int j=0;j<=n;++j){
        const double a=L(ini,fin,double(j)/n);const V d=b.ey*std::cos(a)+b.ez*std::sin(a);
        g.Vertice(p+d*r,b.ex,color);g.Vertice(p+d*ri,b.ex,Ton(color,ri>0.?.73:1.));
        if(j>0){const int k=i0+2*j;g.Cara(k-2,k,k-1);if(ri>0.)g.Cara(k-1,k,k+1);}
    }
}
static void Lado(M& g,V p,V q,double r,double rf,uint32 rgb,int n=18,double ini=0.,double fin=Tau,bool dentro=false){
    if((q-p).IsNearlyZero())return;
    Base b(p,q-p);const FColor color=C(rgb);const int k0=g.V.Num();
    const double dr=(r-rf)/(q-p).Size();
    for(int j=0;j<=n;++j){
        const double t=L(ini,fin,double(j)/n);
        const V d=b.ey*std::cos(t)+b.ez*std::sin(t);
        const V normal=(d+b.ex*dr).GetSafeNormal()*(dentro?-1.:1.);
        g.Vertice(p+d*r,normal,color);g.Vertice(q+d*rf,normal,color);
        if(j){const int k=k0+2*j;Unir(g,k-2,k,k-1,k+1,dentro);}
    }
}
static void Eje(D& e,V a,V b,double r,uint32 rgb,int n=18,double fin=-1.,bool tapar=true){
    if(r<=1.e-6||(b-a).SizeSquared()<1.e-12)return;
    const double rf=fin>0.?fin:r;
    auto& g=e.Piel[e.Capa];Lado(g,a,b,r,rf,rgb,n);
    if(tapar){Disco(g,a,a-b,r,rgb,n);Disco(g,b,b-a,rf,rgb,n);}
}
static void Aro3(D& e,V p,V eje,double r,double tubo,uint32 c,int n=32,int m=7,double inicio=0.,double fin=Tau){
    Base b(p,eje);Puntos pts;pts.Reserve(n+1);
    for(int j=0;j<=n;j++){const double a=L(inicio,fin,double(j)/n);pts.Add(b(0.,r*std::cos(a),r*std::sin(a)));}
    e.Tubo(pts,tubo,c,m);
}
static void Barril(D& e,V a,V b,double r,uint32 c,int n=24){
    Eje(e,a,b,r,c,n);
    const V eje=(b-a).GetSafeNormal();
    Aro3(e,a+eje*(r*.03),eje,r*.966,r*.048,c,n,5);Aro3(e,b-eje*(r*.03),eje,r*.966,r*.048,c,n,5);
}


// Redondeo de carcasa con caras planas, biseles y esquinas esféricas.
static void Bisel(D& e,V centro,V mitad,double radio,uint32 color,int pasos=2){
    auto& g=e.Piel[e.Capa];
    const double r=FMath::Min(mitad.GetMin()*.96,radio);
    if(r<1.e-5){e.Caja(centro,mitad,color);return;}
    const V base=mitad-V(r,r,r);const FColor tono=C(color);
    const int nx=2*pasos+1;
    auto m=[&](int i,double h){return i<=pasos?-h+r*i/pasos:h-r*(nx-i)/pasos;};
    for(int face=0;face<3;face++){
        for(int s:{-1,1}){
            const int u=(face+1)%3,v=(face+2)%3;
            const int k0=g.V.Num();
            for(int j=0;j<=nx;j++){
                for(int i=0;i<=nx;i++){
                    V z,wv;z[face]=s*mitad[face];z[u]=m(i,mitad[u]);z[v]=m(j,mitad[v]);
                    for(int q=0;q<3;q++)wv[q]=FMath::Clamp(z[q],-base[q],base[q]);
                    const V nor=(z-wv).GetSafeNormal();
                    g.Vertice(centro+wv+nor*r,nor,tono);
                    if(i&&j){const int k=k0+j*(nx+1)+i;Unir(g,k-nx-2,k-nx-1,k-1,k,s<0);}
                }
            }
        }
    }
}
static void Flechas(D& e,const Puntos& p,double u,double r,uint32 c,int k=4,double min=0.,double max=1.){
    for(int i=0;i<k;i++){
        const double f=L(min,max,Frac(u+double(i)/k));const V o=En(p,f),eje=(En(p,f+.013)-En(p,f-.013)).GetSafeNormal();
        if(eje.IsNearlyZero())continue;
        Eje(e,o-eje*(1.65*r),o+eje*(.37*r),.41*r,c,8);
        Eje(e,o+eje*(.37*r),o+eje*(2.4*r),r,c,12,.035*r);
    }
}
static void Marcador(D& e,V p,V eje,double r,double t,uint32 c){
    const double f=Frac(t*.59);
    Aro3(e,p,eje,r*(.92+.16*f),r*(.033-.012*f),c,40);
    if(r>.4)Aro3(e,p,eje,r*(.82+.1*f),r*.009,c,34);
}
static void Torneado(D& e,const Base& b,const TArray<FVector2D>& perfil,uint32 c,int n=24){
    for(int j=1;j<perfil.Num();++j){
        const auto p=perfil[j-1],q=perfil[j];
        if(FMath::Abs(p.X-q.X)<.00001)Disco(e.Piel[e.Capa],b(p.X),b.ex*(p.Y>q.Y?1.:-1.),FMath::Max(p.Y,q.Y),c,n,FMath::Min(p.Y,q.Y));
        else Lado(e.Piel[e.Capa],b(p.X),b(q.X),p.Y,q.Y,c,n);
    }
}
}
