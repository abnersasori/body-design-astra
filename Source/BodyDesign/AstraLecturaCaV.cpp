#include "AstraLecturaCaV.h"
#include "AstraLecturaCaVDatos.inl"

namespace AstraLecturaCaV {
namespace LecturaInterna {
using namespace Deposito;
using V=FVector;
using E=FAstraDibujo;
using M=FAstraPiel;
using D=FAstraLibroFocal::FDestino;
using C=FColor;
constexpr double PIc=3.141592653589793;
constexpr uint32 Agua=0x78DAEB,Ambar=0xFAC16F,Coral=0xE69377,Menta=0x7EDBBF,Plata=0xA5BED0;
static double S(double x){return FMath::Sin(x);}
static double K(double x){return FMath::Cos(x);}
static double Abs(double x){return FMath::Abs(x);}
static double Paso(double a,double b,double x){
    const double q=FMath::Clamp((x-a)/(b-a),0.,1.);
    return q*q*(3.-2.*q);
}
template<class T> static T Entre(T a,T b,double t){return a+(b-a)*t;}
static V Bezier(V a,V b,V c,V d,double t){
    return Entre(Entre(Entre(a,b,t),Entre(b,c,t),t),Entre(Entre(b,c,t),Entre(c,d,t),t),t);
}
static D Transicion(const D& a,const D& b,double t){
    const double h=a.Alto*FMath::Pow(b.Alto/a.Alto,t);
    const double u=Abs(a.Alto-b.Alto)<.0001?t:(h-a.Alto)/(b.Alto-a.Alto);
    return {Entre(a.Punto,b.Punto,u),h,Entre(a.Giro,b.Giro,t),Entre(a.Elev,b.Elev,t)};
}
static C Tinte(uint32 rgb){return AstraColor(rgb).ToFColor(false);}
static C Modula(C c,double valor){
    auto canal=[&](uint8 a){return uint8(FMath::Clamp(a*valor+.5,0.,255.));};
    return C(canal(c.R),canal(c.G),canal(c.B),255);
}
static V U(V n){return n.SizeSquared()>1.e-17?n/FMath::Sqrt(n.SizeSquared()):V(0.,0.,1.);}
template<class T> static V Punto(const T& p){return V(p.X,p.Y,p.Z)*.001;}
static V Normal(const FVertice& p){return U(V(p.Nx,p.Ny,p.Nz));}
static void Cara(M& m,int a,int b,int c){
    if(a==b||b==c||a==c)return;
    const V vec=(m.V[b]-m.V[a])^(m.V[c]-m.V[a]);
    if(vec.SizeSquared()<1.e-21)return;
    if(FVector::DotProduct(vec,m.N[a]+m.N[b]+m.N[c])>0.)m.Cara(a,b,c);
    else m.Cara(a,c,b);
}
static void Tira(M& m,int a,int b,int n,bool cerrar=true){
    const int pasos=cerrar?n:n-1;
    for(int i=0;i<pasos;i++){
        const int j=(i+1)%n;
        Cara(m,a+i,a+j,b+j);Cara(m,a+i,b+j,b+i);
    }
}
static void Bola(M& m,V p,double r,C color,int lados=8){
    if(r<=.0001)return;
    const int n=lados/2;
    const int sur=m.V.Num();
    m.Vertice(p+V(0.,0.,-r),V(0.,0.,-1.),color);
    for(int h=1;h<n;++h){
        const double q=PIc*(double(h)/n-.5);
        const int b=m.V.Num();
        for(int j=0;j<lados;++j){
            const double g=2.*PIc*j/lados;
            const V w(K(q)*K(g),K(q)*S(g),S(q));
            m.Vertice(p+r*w,w,color);
        }
        if(h==1){for(int j=0;j<lados;++j)Cara(m,sur,b+(j+1)%lados,b+j);}
        else Tira(m,b-lados,b,lados);
    }
    const int norte=m.V.Num();
    m.Vertice(p+V(0.,0.,r),V(0.,0.,1.),color);
    for(int j=0;j<lados;++j)Cara(m,norte,norte-lados+j,norte-lados+(j+1)%lados);
}
static void Union(M& m,V p,V q,double r,C color,int lados=7){
    const V d=q-p;
    if(d.SizeSquared()<1.e-11||r<1.e-5)return;
    const V eje=U(d);
    const V a=U(eje^(Abs(eje.Z)>.81?V(1.,0.,0.):V(0.,0.,1.))),b=eje^a;
    const int z=m.V.Num();
    for(int h=0;h<=1;++h)for(int j=0;j<lados;++j){
        const double g=2.*PIc*j/lados;
        const V n=K(g)*a+S(g)*b;
        m.Vertice((h?q:p)+r*n,n,color);
    }
    Tira(m,z,z+lados,lados);
}
// Una sección no puede vaciar el ribosoma. La paridad en cada franja
// separa los bordes exteriores de los huecos internos de la misma malla.
struct FAristaCorte {
    V A,B;
    V En(double z)const{return Entre(A,B,(z-A.Z)/(B.Z-A.Z));}
};
struct FRangoCorte {V A,B;};
template<class FCorte> static void Cerrar(M& m,const TArray<FAristaCorte>& lineas,C color,FCorte dentro){
    if(!lineas.Num())return;
    TArray<double> alturas;
    alturas.Reserve(2*lineas.Num());
    for(const auto& r:lineas){alturas.Add(r.A.Z);alturas.Add(r.B.Z);}
    alturas.Sort();
    TArray<FRangoCorte> fila;
    fila.Reserve(42);
    const V dx(.18,0.,0.),dz(0.,0.,.18);
    for(int k=1;k<alturas.Num();++k){
        const double a=alturas[k-1],b=alturas[k];
        if(b-a<1.e-7)continue;
        fila.Reset();
        const double medio=(a+b)*.5;
        for(const auto& r:lineas)if(r.A.Z<medio&&r.B.Z>=medio)fila.Add({r.En(a),r.En(b)});
        if(fila.Num()%2)continue;
        fila.Sort([](const FRangoCorte& p,const FRangoCorte& q){return p.A.X+p.B.X<q.A.X+q.B.X;});
        for(int j=0;j<fila.Num();j+=2){
            const auto& l=fila[j];const auto& r=fila[j+1];
            const double d1=(l.A-r.A).Size(),d2=(l.B-r.B).Size();
            const int n=FMath::Clamp(1+int(FMath::Max(d1,d2)/1.04),1,24);
            const int origen=m.V.Num();
            for(int h=0;h<=n;++h){
                const double u=double(h)/n;
                for(V p:{Entre(l.A,r.A,u),Entre(l.B,r.B,u)}){
                    const double x=p.X,z=p.Z;
                    if(h>0&&h<n)p.Y+=dentro(p);
                    const double ag=1.52*x+2.17*z+K(3.01*x),bg=1.68*x-.97*z+S(z*.81);
                    const double brillo=.53+.121*K(ag)*S(bg)+.095*S(6.*x+z)*K(.77*z);
                    const V nrm=U(V(dentro(p-dx)-dentro(p+dx)+.063*S(ag),.36,
                        dentro(p-dz)-dentro(p+dz)+.055*K(bg)));
                    m.Vertice(p,nrm,Modula(color,brillo));
                }
                if(h){const int i=origen+2*h-2;Cara(m,i,i+2,i+1);Cara(m,i+1,i+2,i+3);}
            }
        }
    }
}
// Superficies del PDB y EMDB. Cortes por la cámara de lectura, sin deformar
// vértices experimentales para simular movimiento de una estructura inmóvil.
template<int N,int L,class FPos,class FNormal,class FCorte>
static void Muestra(M& m,const FVertice(&vertices)[N],const FTriangulo(&caras)[L],C color,
        FPos mover,FNormal orientar,FCorte dentro,double borde=.26){
    TArray<FAristaCorte> lineas;
    const int off=m.V.Num();
    m.V.Reserve(off+N+1200);m.N.Reserve(off+N+1200);m.C.Reserve(off+N+1200);
    m.I.Reserve(m.I.Num()+L*3+3500);
    TArray<float> distancia;distancia.Reserve(N);
    for(auto& r:vertices){
        const V a=Punto(r),p=mover(a),n=orientar(Normal(r));
        const double h=dentro(p);
        distancia.Add(float(h));
        const double matiz=1.+.082*K(5.7*a.X+a.Y)*S(2.56*a.Z)+.069*S(a.X-3.*a.Y)+.098*n.Z;
        m.Vertice(p,n,Modula(color,matiz*(1.+.28*(1.-Paso(0.,borde,Abs(h))))));
    }
    for(auto& tr:caras){
        const int i[]={tr.A,tr.B,tr.C};
        const int cuenta=int(distancia[i[0]]>=0.)+int(distancia[i[1]]>=0.)+int(distancia[i[2]]>=0.);
        if(cuenta==0)continue;
        if(cuenta==3){Cara(m,off+tr.A,off+tr.B,off+tr.C);continue;}
        const int primero=m.V.Num();
        int ind[4]={};int n=0;
        for(int j=0;j<3;++j){
            const int a=i[j],b=i[(j+1)%3];
            const double da=distancia[a],db=distancia[b];
            if(da>=0.)ind[n++]=off+a;
            if((da>=0.)!=(db>=0.)){
                const double u=da/(da-db);
                const V p=Entre(m.V[off+a],m.V[off+b],u);
                const V normal=U(Entre(m.N[off+a],m.N[off+b],u));
                ind[n++]=m.V.Num();m.Vertice(p,normal,Modula(color,1.33));
            }
        }
        Cara(m,ind[0],ind[1],ind[2]);if(n==4)Cara(m,ind[0],ind[2],ind[3]);
        if(m.V.Num()==primero+2){
            const V a=m.V[primero],b=m.V[primero+1];
            if(a.Z<b.Z)lineas.Add({a,b});
            else if(a.Z>b.Z)lineas.Add({b,a});
        }
    }
    Cerrar(m,lineas,color,dentro);
}
static V Igual(V p){return p;}
static double Completa(V){return 1.;}
static V Atomo(int residuo){
    for(const auto& a:Alfa)if(a.Residuo==residuo)return Punto(a);
    return V(0.);
}
static constexpr uint32 Dominio[]={0x43C0E1,0x39BFAF,0x9885EF,0xE49475};
static int Filtro(int i){constexpr int ids[]={363,706,1135,1464};return ids[i];}
// Cα en los tramos resueltos de la subunidad principal. Los huecos en el
// depósito son interrupciones, nunca aristas que crucen regiones ausentes.
template<class FPos> static void Cadena(M& m,FPos mover,double r,double reparar,double resaltar=0.,double corte=0.){
    V previo(0.);double anterior=1.;
    for(const auto& a:Alfa){
        const V p=mover(Punto(a));
        const bool senal=a.Residuo==Filtro(a.Dominio);
        const bool s6=resaltar>.12&&a.Residuo>=381&&a.Residuo<=417;
        const C base=Tinte(senal?0xFFD481:s6?0xF39463:Dominio[a.Dominio]);
        const double brillo=s6?1.16:1.-resaltar*(a.Dominio==0?.58:.81);
        const C tono=Modula(base,brillo*reparar);
        // Recorte local de la cara citosólica. La posición de cada átomo se conserva.
        double queda=1.;
        if(corte>0.&&!senal){
            const V q=Punto(a);
            const double radio=(1.08+.21*FMath::Max(0.,1.-q.Z))*corte;
            const double rho=FMath::Sqrt(q.X*q.X+q.Y*q.Y);
            queda=1.-(1.-Paso(.98,1.13,q.Z))*(1.-Paso(radio-.092,radio+.116,rho));
        }
        if(corte>.88)queda=Paso(.31,.81,queda);
        const double tam=senal?Entre(1.65,.705,corte):queda*1.02;
        const int detalle=corte>.18&&Abs(a.X)<2300&&Abs(a.Y)<2100?12:6;
        const double enlace=FMath::Min(tam,anterior);
        if(a.Enlazado&&enlace>.23)Union(m,previo,p,r*enlace,tono,detalle);
        if(tam>.23)Bola(m,p,r*tam,tono,senal?12:detalle);
        previo=p;anterior=tam;
    }
    if(corte>.005){
        // CB, CG, CD, OE1 y OE2 de cada glutamato. Ambos oxígenos nacen de CD.
        for(int i=0;i<4;++i){
            const C dorado=Tinte(0xFFCE52),oxy=Tinte(0xFF7555);
            for(int j=0;j<5;++j){
                const V q=mover(Punto(Glutamatos[5*i+j]));
                const V a=mover(j==0?Atomo(Filtro(i)):Punto(Glutamatos[5*i+FMath::Min(2,j-1)]));
                Union(m,a,q,.032*corte,dorado,8);
                Bola(m,q,(j<3?.055:.062)*corte,j<3?dorado:oxy,12);
            }
        }
    }
}
// Bicapa con recorte frontal. Las colas se interrumpen alrededor del canal.
static void Membrana(M& m,double centro,double hueco,double ancho,double yFrente,uint32 tono){
    const C cabeza=Tinte(tono);
    const C cadena=Tinte(0xB28564);
    const int n=int(ancho/.79);
    for(int i=-n;i<=n;i++)for(int j=0;j<7;++j){
        const double a=.874*i+2.97*j;
        const double x=i*.79+.21*(j%2)+.067*S(3.71*a),y=yFrente-j*.765+.066*K(1.14*a);
        if(x*x+y*y<hueco*hueco)continue;
        const double u=centro+.094*S(.64*x+.551*y)+.044*K(.74*x-.312*y);
        double factor=(1.-.071*j)*(.91+.148*K(a));
        for(int s:{-1,1}){
            const V p(x,y,u+s*(1.873+.054*K(2.*a+s)));
            Bola(m,p,.335,Modula(cabeza,factor),8);
            for(int b:{-1,1}){
                const V q=p+V(.125*b,.046*K(a+b),-.91*s);
                const V e=V(x+.17*b+.058*K(a+s),y+.062*S(a),u+s*.08);
                Union(m,p,q,.093,Modula(cadena,.93*factor),5);
                Union(m,q,e,.093,Modula(cadena,.77*factor),5);
            }
        }
    }
}
// Vista práctica del aparato de traducción. La abertura deja ver el ARNm y
// el contacto con los dos ARNt. El conducto Sec61 se trata por separado.
static void Ribosoma(E& e,D& cam,double f){
    auto& m=e.Piel[e.Capa];
    const D general={V(-2.,2.,11.66),37.9,-104.,9.};
    const D arn={V(-6.1,2.1,15.03),17.1,-97.,2.};
    const D grande={V(-3.45,1.1,9.66),26.9,-94.,3.};
    const D insertar={V(1.64,1.,1.8),13.1,-96.,5.};
    const D helice={V(4.51,1.05,.35),8.35,-87.,1.6};
    if(f<5.)cam=Transicion(general,arn,Paso(4.09,4.93,f));
    else if(f<5.77)cam=Transicion(arn,grande,Paso(5.03,5.7,f));
    else if(f<6.86)cam=Transicion(grande,insertar,Paso(5.77,6.77,f));
    else cam=Transicion(insertar,helice,Paso(6.92,7.76,f));
    const double abrir=Paso(4.02,4.49,f);
    auto limite=[&](V p){
        const double mancha=(p.X+3.1)*(p.X+3.1)*.008+(p.Z-12.)*(p.Z-12.)*.003;
        const double despejar=1.-Paso(.12,1.28,mancha);
        const double tunel=1.-Paso(.05,2.92,Abs(p.X+.36*p.Z-1.58));
        return Entre(19.,.12+FMath::Min(4.9,mancha)+.081*p.Z-2.82*despejar-1.12*tunel,abrir)-p.Y;
    };
    Muestra(m,Grande,TriGrande,Tinte(0x7899CC),Igual,Igual,limite);
    Muestra(m,Chica,TriChica,Tinte(0x957CC4),Igual,Igual,[&](V p){return limite(p)+.23*abrir;});
    Muestra(m,Transfiere,TriTransfiere,Tinte(0x52E7CD),Igual,Igual,Completa);
    Muestra(m,Salida,TriSalida,Tinte(0xAB6791),Igual,Igual,[](V p){return 5.03-p.Y;});
    Muestra(m,Canal,TriCanal,Tinte(0x68C8D7),Igual,Igual,[&](V p){return 3.-2.78*Paso(5.86,6.52,f)-p.Y;});
    Membrana(m,-.112,3.37,22.,.17,0xB5785A);
    const V principio=Punto(ARN[0]),fin=Punto(ARN[8]);
    V ultimo(0.);
    for(int i=-17;i<26;++i){
        V p;
        if(i<0)p=Bezier(principio,principio+V(1.,3.2,-.58),V(-1.,10.,9.),V(7.,11.,14.),-i/17.);
        else if(i>8)p=Bezier(fin,fin+V(-2.55,.57,.84),V(-17.,7.,14.),V(-20.,4.5,19.5),(i-8.)/17.);
        else p=Punto(ARN[i]);
        const double impulso=1.-Paso(.37,1.28,Abs(i-8.4*Paso(4.18,5.14,f)));
        C hilo=Modula(Tinte(0xFFD46B),.89+.56*impulso);
        if(i>-17)Union(m,ultimo,p,.113,hilo);
        Bola(m,p,.182+.062*impulso,hilo);
        ultimo=p;
    }
    // El dibujo sigue el extremo del ARNt A/P. El tramo naciente y su
    // prolongación son una explicación, no una cadena leída en 3J7R.
    const V p0(-2.957,-.506,11.753),p1(-2.48,.17,8.77),p2(-.42,.11,6.82),p3(.09,.37,3.45);
    const double crece=Paso(4.91,6.24,f);
    V punta=p0;
    if(crece>.001){
        for(int j=0;j<=27;++j){
            const double u=FMath::Min(crece,j/27.);
            const V p=Bezier(p0,p1,p2,p3,u);
            const C c=Tinte(j%3==0?0xFFA06C:j%3==1?0xFFCF82:0xF27E69);
            if(j)Union(m,punta,p,.118,c,7);
            Bola(m,p,.208,c,10);punta=p;
            if(u>=crece)break;
        }
    }
    const double exponer=Paso(6.03,6.91,f);
    V tramo(0.);
    if(exponer>.0){
        // Una hélice real del canal terminado da la escala del cruce.
        // La pose y el desplazamiento lateral al lado del Sec61 son ilustrativos.
        const double av=3.13+1.73*exponer;
        V anterior=p3;
        for(int i=417;i>=381;--i){
            const V a=Atomo(i);
            const V q(av+.54+a.X,1.44-a.Y,-.55-a.Z);
            const int k=417-i;
            if(k>36.*exponer)break;
            C tinta=Tinte(0xFFBC58);
            if(!k){
                // El extremo citosólico es una referencia posicional.
                for(int j=1;j<=13;++j){
                    const V next=Bezier(p3,V(.44,1.61,2.62),V(av-1.36,2.6,3.78),q,j/13.);
                    Union(m,anterior,next,.119,Tinte(0xF3A769),7);Bola(m,next,.12,Tinte(0xF3A769),8);anterior=next;
                }
            }else Union(m,anterior,q,.123,tinta,8);
            Bola(m,q,.166,tinta,10);anterior=q;
            if(k==FMath::FloorToInt(36.*exponer*.5))tramo=q;
        }
    }
    if(f<5.92){
        e.Rotulo(Punto(ARN[4]),TEXT("ARN mensajero"),-1,1.64,Ambar);
        e.Rotulo(V(-3.4,2.1,16.28),TEXT("ARN de transferencia"),1,2.44,Menta);
        if(f<4.53){
            e.Rotulo(V(-13.2,4.95,13.),TEXT("Subunidad pequeña"),-1,-.66,0xCCA5EB);
            e.Rotulo(V(6.75,4.,10.72),TEXT("Subunidad grande"),1,-.8,Plata);
        }else{
            e.Rotulo(V(-11.62,2.6,12.7),TEXT("Ribosoma en corte"),-1,-.86,0xCCA5EB);
            if(crece>.01)e.Rotulo(punta,TEXT("Cadena naciente"),1,-1.4,Coral);
            else e.Rotulo(V(-2.12,4.73,16.34),TEXT("Segundo ARNt"),1,-1.4,0xC997B2);
        }
        if(f<4.42||f>5.49)e.Rotulo(V(.56,1.67,1.52),TEXT("Sec61"),1,-3.2,Agua);
    }else{
        e.Rotulo(V(.34,.69,.76),TEXT("Sec61 en corte"),-1,.89,Agua);
        e.Rotulo(V(7.25,.09,1.84),TEXT("Membrana del RE"),1,1.9,Ambar);
        if(exponer>.24)e.Rotulo(tramo,TEXT("Hélice de la cadena"),1,-.22,Coral);
        else e.Rotulo(punta,TEXT("Cadena naciente"),1,-.22,Coral);
        if(f>=6.57)e.Rotulo(V(6.61,.01,-.4),TEXT("Colas de los lípidos"),1,-1.52,0xD7C59D);
        e.Rotulo(V(7.38,.16,3.22),TEXT("Citosol"),1,3.1,Plata);
        if(f>6.29)e.Rotulo(V(3.86,.02,-2.92),TEXT("Luz del retículo"),-1,-2.8,Plata);
    }
}

// Desde la misma hélice S6 al conjunto plegado. Se mira hacia la membrana
// desde el citosol. La rotación de 180° conserva la quiralidad del modelo.
static void Plegamiento(E& e,D& cam,double f){
    auto& m=e.Piel[e.Capa];
    const V o(5.40,1.44,-.55);
    auto mover=[&](V p){return o+V(p.X,-p.Y,-p.Z);};
    const D a={V(4.51,1.05,.35),8.35,-87.,1.6};
    const D b={o,15.85,-93.,22.};
    const D c={o,14.66,-87.,77.};
    const D detalle={mover(V(0.,0.,1.14)),2.74,-90.,85.};
    const double ventana=Paso(9.08,9.84,f);
    if(f<8.62)cam=Transicion(a,b,Paso(8.,8.58,f));
    else if(f<9.08)cam=Transicion(b,c,Paso(8.62,9.08,f));
    else cam=Transicion(c,detalle,ventana);
    const double atento=1.-Paso(8.13,8.64,f);
    Cadena(m,mover,.128,1.19,atento,Paso(9.11,9.56,f));
    for(int lado:{-1,1}){
        const int n=18;
        const C color=Tinte(0xAA785F),cola=Tinte(0x896655);
        const double inclinar=Paso(8.67,9.36,f);
        for(int i=-n;i<=n;i++)for(int j=-14;j<=13;++j){
            const double fase=.874*i+2.97*j;
            const double x=i*.778+.21*(j%2)+.067*S(3.71*fase),y=-.78*j+.11*K(fase);
            const double r2=x*x+y*y;
            if(r2<3.12*3.12||y>.17+11.*inclinar)continue;
            // Ajustar el borde de la bicapa a la silueta de la proteína.
            // La proximidad al esqueleto conserva espacio para cadenas laterales.
            if(r2<6.4*6.4){
                bool cerca=false;
                for(const auto& ca:Alfa){
                    if(Abs(ca.Z)>2560)continue;
                    const double ex=x-ca.X*.001,ey=y+ca.Y*.001;
                    if(ex*ex+ey*ey<.872*.872){cerca=true;break;}
                }
                if(cerca)continue;
            }
            const double brillo=(.89+.15*K(fase))*(1.-.49*inclinar);
            const V p=o+V(x,y,lado*1.86+.08*K(.74*x-.31*y));
            Bola(m,p,.325,Modula(color,brillo),6);
            Union(m,p,o+V(x+.073*S(y),y,.08*lado),.14,Modula(cola,brillo),5);
        }
    }
    if(f<8.74){
        e.Rotulo(mover(Atomo(399)),TEXT("Hélice S6"),-1,-.1,Coral);
        e.Rotulo(mover(Atomo(242)),TEXT("Dominio I"),-1,2.7,Dominio[0]);
        e.Rotulo(mover(Atomo(1023)),TEXT("Dominio III"),1,.8,Dominio[2]);
        e.Rotulo(mover(Atomo(1464)),TEXT("Filtro"),1,-1.84,Ambar);
    }else{
        if(f<9.42){
            constexpr int guia[]={242,627,1023,1384};
            const TCHAR* nombres[]={TEXT("Dominio I"),TEXT("Dominio II"),TEXT("Dominio III"),TEXT("Dominio IV")};
            for(int j=0;j<4;++j)e.Rotulo(mover(Atomo(guia[j])),nombres[j],j==0||j==3?-1:1,j<2?2.:-2.,Dominio[j]);
        }else{
            const TCHAR* glu[]={TEXT("I · Glu363"),TEXT("II · Glu706"),TEXT("III · Glu1135"),TEXT("IV · Glu1464")};
            for(int j=0;j<4;++j)e.Rotulo(mover(Atomo(Filtro(j))),glu[j],j<2?-1:1,j==0||j==3?-2.:2.,Dominio[j]);
            if(f>9.62)e.Rotulo(mover(Punto(Glutamatos[8])),TEXT("Oxígeno"),-1,2.86,0xFF7555);
        }
        e.Rotulo(mover(V(0.,0.,1.14)),TEXT("Poro compartido"),1,.05,Ambar);
    }
}
// Perfil de revolución en nanómetros. La cara luminal de la vesícula pasa
// a ser exterior con la fusión. El canal se conserva en la misma bicapa.
template<class Perfil> static void Casquete(M& m,Perfil p,int niveles,C cabezas,C colas){
    const int lados=35;
    for(int cara:{-1,1}){
        for(int i=0;i<=niveles;++i){
            const double u=double(i)/niveles;
            const V q=p(u),d=U(p(FMath::Min(1.,u+.0007))-p(FMath::Max(0.,u-.0007)));
            const int b=m.V.Num();
            for(int j=0;j<=lados;++j){
                const double a=PIc*j/lados;
                const V n=V(-d.Z*K(a),d.Z*S(a),d.X)*cara;
                const double ruido=.097*S(19.*a+6.4*u)*K(45.*u+2.*a);
                const V r=V(q.X*K(a),-q.X*S(a),q.Z)+n*(1.8+ruido);
                m.Vertice(r,n,Modula(cabezas,(cara>0?.86:.52)+.127*S(a*18.+u*70.)+.048*K(a*88.)));
            }
            if(i>0)Tira(m,b-lados-1,b,lados+1,false);
        }
    }
    for(int lado:{-1,1}){
        V ant;
        for(int i=0;i<=niveles;++i){
            const double u=double(i)/niveles;
            const V q=p(u),d=U(p(FMath::Min(1.,u+.001))-p(FMath::Max(0.,u-.001)));
            const V eje(lado*q.X,0.,q.Z),normal(-lado*d.Z,0.,d.X);
            if(!i||(ant-eje).Size()>.69){
                ant=eje;
                Union(m,eje-normal*1.7,eje+normal*1.7,.231,colas,6);
                for(int s:{-1,1})Bola(m,eje+normal*(s*1.81),.43,cabezas,6);
            }
        }
    }
}
static void Transporte(E& e,D& cam,double f){
    auto& m=e.Piel[e.Capa];
    const double llega=Paso(10.,10.37,f),fusion=Paso(10.37,10.94,f);
    const double zMem=23.;
    const double centro=zMem-25.-12.*(1.-llega);
    const C lipid=Tinte(0x73A8B5),colas=Tinte(0xC3A17D);
    const double zCanal=Entre(centro-25.,zMem,fusion);
    const double cuello=3.+31.*fusion;
    const double radio=25.;
    const double angMin=.216,angMax=PIc-.0001-.1219*Paso(10.35,10.37,f);
    auto vaso=[&](double t){
        const double a=Entre(angMin,angMax,t);
        return V(Entre(radio*S(a),5.36+28.64*t,fusion),0.,Entre(centro-radio*K(a),zMem,fusion));
    };
    auto plana=[&](double t){return V(Entre(llega<1.?0.:cuello,88.,t),0.,zMem);};
    Casquete(m,vaso,115,lipid,colas);
    Casquete(m,plana,107,lipid,colas);
    auto mover=[&](V p){return V(p.X,p.Y,zCanal+p.Z);};
    Cadena(m,mover,.144,1.13);
    const D general={V(0.,0.,-5.),92.,-95.,10.};
    const D llegada={V(0.,0.,4.),74.,-99.,7.};
    const D fin={V(0.,0.,zMem+1.),36.,-93.,6.3};
    cam=f<10.68?Transicion(general,llegada,Paso(10.,10.65,f)):Transicion(llegada,fin,Paso(10.68,11.,f));
    e.Rotulo(mover(Atomo(242)),TEXT("CaV1.2"),-1,-2.64,Menta);
    e.Rotulo(f<10.76?plana(.222):vaso(.418),TEXT("Membrana celular"),1,2.85,Agua);
    if(f<10.76){
        e.Rotulo(vaso(.435),TEXT("Vesícula en corte"),1,-.67,Plata);
        if(fusion>.015)e.Rotulo(V(0.,0.,zMem),TEXT("Continuidad con el exterior"),-1,2.15,Ambar);
        else e.Rotulo(V(-9.,-11.,centro),TEXT("Interior de la vesícula"),-1,.17,Ambar);
        e.Rotulo(V(-30.,0.,centro-4.3),TEXT("Citosol"),-1,-.78,Plata);
    }else{
        e.Rotulo(V(-8.,0.,zMem+7.81),TEXT("Exterior"),-1,2.17,Agua);
        e.Rotulo(V(8.,0.,zMem-8.83),TEXT("Citosol"),1,-2.1,Plata);
    }
}
// Integral de la señal del volumen en tres ejes. Son vistas calculadas,
// no imágenes crudas de la cámara. Comparten ventana de contraste.
static V Vista(V p,int j){
    p.Z-=1.58;
    if(j==1)return V(p.Y,-p.X,p.Z);
    if(j==2)return V(p.X,p.Z,-p.Y);
    return p;
}
static V Gira(V p,int j){
    if(j==1)return V(p.Y,-p.X,p.Z);
    if(j==2)return V(p.X,p.Z,-p.Y);
    return p;
}
static void Pantalla(M& m,V o,double radio,int j,double brillo){
    const C borde=Tinte(0x94C5CF);
    constexpr int lado=80;
    for(int z=0;z<lado;++z){
        const int b=m.V.Num();
        for(int x=0;x<lado;++x){
            const V p=o+radio*V(x*2./(lado-1.)-1.,0.,z*2./(lado-1.)-1.);
            const double v=Planos[j][z*lado+x]/255.;
            const uint8 gris=uint8(FMath::Clamp(9.+brillo*247.*FMath::Pow(v,1.42),0.,242.));
            m.Vertice(p,V(0.,1.,0.),C(gris,gris,gris,255));
        }
        if(z>0)Tira(m,b-lado,b,lado,false);
    }
    for(int s:{-1,1}){
        Union(m,o+V(s*radio,0.,-radio),o+V(s*radio,0.,radio),radio*.013,borde);
        Union(m,o+V(-radio,0.,s*radio),o+V(radio,0.,s*radio),radio*.013,borde);
    }
}
static void Adquisicion(E& e,D& cam,double f,double t){
    auto& m=e.Piel[e.Capa];
    const D inicio={V(0.,0.,0.),67.5,-105.,28.};
    const D ver={V(0.,-6.,0.),78.,-114.,42.};
    cam=Transicion(inicio,ver,Paso(15.06,16.56,f));
    const C azul=Tinte(0x7AC9EC),hielo=Tinte(0x6DABC9);
    const C complejo=Tinte(0x93C9D2);
    const double haz=Paso(15.86,16.31,f);
    for(int j=0;j<3;++j){
        const V centro((j-1)*26.,0.,0.);
        Muestra(m,Densidad,TriDensidad,complejo,[&](V p){return centro+Vista(p,j);},[&](V p){return Gira(p,j);},Completa);
        if(haz>.13)Pantalla(m,centro+V(0.,-28.,0.),12.05*Paso(.13,.43,haz),j,.32+.68*haz);
        if(haz>.08){
            for(int k=0;k<13;++k){
                const double a=2.39996*k,r=2.42*FMath::Sqrt(k+.19);
                const V p=centro+V(r*K(a),0.,r*S(a));
                Union(m,p+V(0.,23.,0.),p+V(0.,-27.72,0.),.079,Modula(azul,.73*haz+.1),5);
                const double u=.75*t+.481*k+.137*j;
                const double y=23.-50.59*(u-FMath::FloorToInt(u));
                const V luz=p+V(0.,y,0.);
                Union(m,luz,luz+V(0.,1.21,0.),.258*haz,Tinte(0xA9F7FF),7);
            }
        }
    }
    // El borde y los puntos solo localizan la película de hielo vítreo.
    for(int s:{-1,1}){
        for(int h:{-1,1}){
            Union(m,V(-39.,11.*s,12.*h),V(39.,11.*s,12.*h),.16,hielo);
            Union(m,V(39.*s,-11.,12.*h),V(39.*s,11.,12.*h),.16,hielo);
            Union(m,V(39.*s,11.*h,-12.),V(39.*s,11.*h,12.),.16,hielo);
        }
    }
    for(int i=1;i<=265;++i){
        const V p(38.52*K(2.618*i),10.8*S(3.723*i),11.67*S(7.117*i));
        Bola(m,p,.082+.035*S(.26*i),Modula(hielo,.62+.23*S(4.63*i)),6);
    }
    e.Rotulo(V(-23.2,3.,-5.6),TEXT("Partícula"),-1,.22,Menta);
    e.Rotulo(V(29.,-11.,12.),TEXT("Hielo vítreo"),1,2.8,Agua);
    if(f>16.06){
        e.Rotulo(V(-6.,17.,4.),TEXT("Haz de electrones"),-1,-2.65,0x9EE8FF);
        e.Rotulo(V(25.,-28.,3.),TEXT("Proyección calculada"),1,3.64,Plata);
    }else{
        e.Rotulo(V(1.86,5.,1.),TEXT("Otra orientación"),1,-1.85,Plata);
        e.Rotulo(V(25.3,6.,-.1),TEXT("Vista axial"),1,-.93,Plata);
    }
}

static void Reconstruccion(E& e,D& cam,double f){
    auto& m=e.Piel[e.Capa];
    const D conjunto={V(-8.,0.,1.2),35.,-99.,8.};
    const D comparar={V(0.,0.,1.28),25.85,-92.5,5.1};
    cam=Transicion(conjunto,comparar,Paso(17.63,18.15,f));
    const double separar=Paso(17.68,18.22,f);
    if(separar<1.){
        for(int j=0;j<3;++j){
            const V o(-20.-26.*separar,-1.42,(1.-j)*10.64+1.31);
            Pantalla(m,o,4.79,j,1.);
            if(j==0&&f<17.84)e.Rotulo(o,TEXT("Tres vistas calculadas"),-1,2.44,Plata);
        }
    }
    const double a=1.15*(1.-Paso(17.02,18.08,f));
    auto rot=[&](V p){return V(K(a)*p.X-S(a)*p.Y,S(a)*p.X+K(a)*p.Y,p.Z);};
    const double abrir=Paso(18.08,18.66,f);
    auto conservar=[&](V p){return 14.-abrir*15.17-.93*p.X+.37*p.Z-p.Y;};
    Muestra(m,Densidad,TriDensidad,Tinte(0x86BECC),rot,rot,conservar);
    if(f>=18.02)Cadena(m,rot,.122,1.32);
    if(f<18.25){
        e.Rotulo(rot(V(-1.8,2.,7.33)),TEXT("Mapa EMD-34880"),1,3.32,Agua);
        e.Rotulo(rot(V(3.543,4.266,-.838)),TEXT("Zona transmembrana"),1,-1.13,Menta);
        e.Rotulo(rot(V(-1.556,-.761,-5.401)),TEXT("Lado citosólico"),1,-2.8,Plata);
    }else{
        e.Rotulo(V(-1.862,1.967,7.677),TEXT("Mapa en corte"),-1,2.69,Agua);
        e.Rotulo(Atomo(1023),TEXT("8HLP · traza de α₁"),1,.23,Menta);
        e.Rotulo(Atomo(363),TEXT("Filtro del poro"),-1,1.23,Ambar);
        e.Rotulo(Atomo(401),TEXT("Cierre intracelular"),1,-1.97,0xEFAB81);
    }
}
struct FPipeta{
    V centro{-5.,0.,-1.65};
    V eje{.8,0.,.6},alto{-.6,0.,.8},frente{0.,1.,0.};
    V polo=centro+eje*7.45;
    V radial(double ang)const{return alto*K(ang)+frente*S(ang);}
    V punto(double t)const{return polo+eje*t;}
    double diametro(double t)const{return .76+.123*t+.291*Paso(3.,16.,t);}
};
static void Celula(E& e,const FPipeta& p,double f){
    auto& m=e.Piel[e.Capa];
    // Un disco de la membrana queda abierto bajo la boca de la pipeta.
    // El borde seccionado se continúa con el borde del vidrio.
    const C pared=Tinte(0xC06F60),interior=Tinte(0x874E58),limite=Tinte(0xEDBD8F);
    const double abre=Paso(21.38,22.26,f);
    auto seccion=[=](double polar,double u){
        const double vano=Paso(.0,.51,abre-.49*polar/PIc);
        const double mitad=.5*PIc*(1.-vano);
        return -Entre(-mitad,PIc+mitad,u);
    };
    for(int k=0;k<=1;++k){
        const int na=54,nt=58;
        for(int i=0;i<=nt;++i){
            const int b=m.V.Num();
            const double t=i/double(nt);
            const double polar=Entre(.098,PIc-.0006,t);
            const double x=K(polar),u=S(polar);
            for(int j=0;j<=na;++j){
                const double g=seccion(polar,j/double(na));
                const V normal=p.eje*x+p.radial(g)*u;
                const double relieve=.16*S(6.*g+2.*polar)+.079*K(19.*g-11.*polar)+.09*S(11.*polar+7.*g);
                const double rugoso=1.+.056*S(7.*g)*S(11.*polar)+.078*K(23.*polar-11.*g);
                const double r=7.49-k*.14+relieve*u;
                const V q=p.centro+normal*r;
                m.Vertice(q,k?-normal:normal,Modula(k?interior:pared,rugoso*(.86+.18*normal.Z)));
            }
            if(i>0)Tira(m,b-na-1,b,na+1,false);
        }
    }
    // El labio del corte señala que es la propia membrana la que se ha abierto.
    for(double borde:{0.,1.}){
        V previo(0.);
        for(int i=0;i<=79;++i){
            const double polar=Entre(.098,PIc-.0006,i/79.);
            if(abre<=.49*polar/PIc)break;
            const double g=seccion(polar,borde);
            const double relieve=.16*S(6.*g+2.*polar)+.079*K(19.*g-11.*polar)+.09*S(11.*polar+7.*g);
            const V q=p.centro+(p.eje*K(polar)+p.radial(g)*S(polar))*(7.43+relieve*S(polar));
            if(i)Union(m,previo,q,.109,limite,6);
            previo=q;
        }
    }
    Bola(m,p.centro+V(-.45,-1.27,-.71),3.04,Tinte(0x775384),28);
    Bola(m,p.centro+V(-1.42,1.2,.07),.74,Tinte(0xA27396),14);
    // Sección continua del vidrio. Ambas capas dejan visible la columna interior.
    for(int h:{0,1}){
        for(int i=0;i<=24;++i){
            const int b=m.V.Num();
            const double t=.88*i;
            for(int j=0;j<=30;++j){
                const double g=-j*PIc/30.;
                const V n=p.radial(g);
                const double r=p.diametro(t)-h*(.104+.017*t);
                const double especular=1.-Paso(.018,.12,Abs(g+.376));
                m.Vertice(p.punto(t)+n*r,h?-n:n,Modula(Tinte(h?0x43758D:0x8FBDC9),.63+.68*especular));
            }
            if(i>0)Tira(m,b-31,b,31,false);
        }
    }
    for(int h:{-1,1}){
        V anterior(0.);
        for(int i=0;i<=27;i++){
            const double t=i*.78;
            const V q=p.punto(t)+p.alto*(h*p.diametro(t));
            if(i)Union(m,anterior,q,.082,Tinte(0xC2DBE2),7);
            anterior=q;
        }
    }
    auto aro=[&](double longitud,double radio,C c){
        V previo(0.);
        for(int i=0;i<=36;i++){
            const V q=p.punto(longitud)+p.radial(seccion(.098,i/36.))*radio;
            if(i)Union(m,previo,q,.093,c,7);
            previo=q;
        }
    };
    aro(.013,.762,limite);
    aro(.29,.795,Tinte(Agua));
    // Solución vista en corte longitudinal. La sección deja abierta la boca.
    for(int i=0;i<=22;++i){
        const double t=-.36+i*.97;
        const double r=p.diametro(FMath::Max(0.,t))-(.164+.017*t);
        const int b=m.V.Num();
        for(int j=0;j<=20;++j){
            const double u=PIc*j/20.;
            const V n=p.radial(-u);
            const C c=Modula(Tinte(0x69A7B3),.56+.23*K(2.*u)+.086*S(t*.74+u));
            m.Vertice(p.punto(t)+n*r,-n,c);
        }
        if(i>0)Tira(m,b-21,b,21,false);
    }
    const C metal=Tinte(0xD6D9D6);
    Union(m,p.punto(5.73),p.punto(24.),.264,metal,12);
    Bola(m,p.punto(5.73),.264,metal,12);
    // El electrodo de referencia queda en el baño.
    Union(m,V(-13.78,-1.5,.9),V(-13.78,-1.5,15.5),.259,metal,12);
    Bola(m,V(-13.78,-1.5,.9),.259,metal,12);
    
}
static void Voltaje(E& e,D& cam,double f){
    auto& m=e.Piel[e.Capa];
    const FPipeta p;
    if(f<23.12)Celula(e,p,f);
    const D general={V(-1.,0.,1.67),29.73,-94.,8.8};
    const D detalle={p.punto(1.92),15.48,-88.,2.};
    const D grafica={V(19.4,.0,-.49),21.,-90.,.01};
    cam=f<23.12?Transicion(general,detalle,Paso(21.54,22.39,f)):grafica;
    if(f<23.12){
        e.Rotulo(p.punto(8.51)+p.diametro(8.51)*p.alto,TEXT("Micropipeta de vidrio"),1,2.55,Agua);
        e.Rotulo(p.punto(6.36),TEXT("Electrodo"),1,.32,Plata);
        if(f>=21.94)e.Rotulo(p.punto(3.47)-p.alto*.39,TEXT("Solución conductora"),1,-.11,Agua);
        e.Rotulo(p.polo,TEXT("Acceso al citosol"),-1,-1.,Ambar);
        e.Rotulo(p.centro+4.27*p.alto+5.88*p.eje,TEXT("Membrana"),-1,.96,Coral);
        e.Rotulo(p.centro+V(1.83,.25,1.05),TEXT("Célula HEK293T"),-1,-2.63,0xC9A3DA);
        if(f<21.94)e.Rotulo(V(-13.78,-1.5,1.),TEXT("Referencia en el baño"),-1,2.6,Plata);
    }
    if(f<23.12)return;
    // Conductancia, no amplitud instantánea de corriente. Se indica el tramo
    // representado y la media de las tres columnas se calcula sin redondearlas.
    const C gris=Tinte(0x84A1BA),claro=Tinte(0xAAD8F3),media=Tinte(0x8DFFF4);
    auto punto=[](double mv,double g){return V(20.5+mv*.326,0.,-6.64+13.15*g);};
    const int ultimo=FMath::Clamp(FMath::FloorToInt(Paso(23.22,23.88,f)*12.01),0,12);
    for(double nivel:{0.,.5,1.}){
        const V d(0.,-.29,0.);
        Union(m,punto(-30.,nivel)+d,punto(30.,nivel)+d,nivel==0.?.069:.046,nivel==0.?claro:gris,6);
    }
    for(int i:{-30,-15,0,15,30}){
        const V d(0.,-.36,0.);
        Union(m,punto(i,0.)+d,punto(i,1.)+d,i==0?.064:.046,i==0?claro:gris,6);
    }
    for(int j=0;j<=12;++j){
        const auto& t=Puntos[6+j];
        const V q=punto(t.MV,t.Media);
        const double z=j<=ultimo?1.13:.73;
        for(double a:{t.A,t.B,t.C}){
            const V r=punto(t.MV,a);
            Bola(m,r,.125,Modula(Tinte(0xE1EAF6),z),10);
        }
        if(j)Union(m,punto(Puntos[5+j].MV,Puntos[5+j].Media),q,.105,Modula(media,z),8);
        Bola(m,q,j==ultimo?.323:.166,j==ultimo?Tinte(Ambar):Modula(media,z),10);
    }
    if(f>=23.12){
        e.Rotulo(punto(-30.,1.),TEXT("G / Gmáx = 1"),-1,3.,Plata);
        e.Rotulo(punto(-30.,0.),TEXT("−30 mV"),-1,-3.,Plata);
        e.Rotulo(punto(30.,0.),TEXT("+30 mV"),1,-3.,Plata);
        e.Rotulo(punto(0.,Puntos[12].Media),TEXT("0 mV · media 0,44"),-1,-1.,Plata);
        e.Rotulo(punto(20.,Puntos[16].Media),TEXT("Media de 3 ensayos"),1,2.,Menta);
        e.Rotulo(punto(10.,Puntos[14].B),TEXT("Un ensayo"),1,1.,0xB9CCE0);
    }
}
} // namespace LecturaInterna

bool Escena(FAstraDibujo& e,FAstraLibroFocal::FDestino& cam,double frase,double reloj){
    using namespace LecturaInterna;
    if(!FMath::IsFinite(frase)||!FMath::IsFinite(reloj))return false;
    if(frase>=4.&&frase<8.)Ribosoma(e,cam,frase);
    else if(frase>=8.&&frase<10.)Plegamiento(e,cam,frase);
    else if(frase>=10.&&frase<11.)Transporte(e,cam,frase);
    else if(frase>=15.&&frase<17.)Adquisicion(e,cam,frase,reloj);
    else if(frase>=17.&&frase<19.)Reconstruccion(e,cam,frase);
    else if(frase>=21.&&frase<24.){Voltaje(e,cam,frase);return true;}
    else return false;
    // Las vistas moleculares se construyen en nm y se entregan al visor en µm.
    for(auto& p:e.Piel[e.Capa].V)p*=.001;
    for(auto& r:e.Rotulos)r.Ancla*=.001;
    cam.Punto*=.001;cam.Alto*=.001;
    return true;
}
FString Titulo(double f){
    if(f>=4.&&f<6.)return TEXT("EL RIBOSOMA EN CORTE");
    if(f>=6.&&f<8.)return TEXT("ENTRAR EN LA BICAPA");
    if(f>=8.&&f<10.)return TEXT("CUATRO DOMINIOS");
    if(f>=10.&&f<11.)return TEXT("ENTREGA A LA SUPERFICIE");
    if(f>=15.&&f<17.)return TEXT("CRIOMICROSCOPÍA");
    if(f>=17.&&f<18.)return TEXT("DEL PLANO AL VOLUMEN");
    if(f>=18.&&f<19.)return TEXT("MAPA Y MODELO");
    if(f>=21.&&f<23.12)return TEXT("FIJACIÓN DE VOLTAJE");
    if(f>=23.12&&f<24.)return TEXT("ACTIVACIÓN DEL CANAL");
    return FString();
}
FString Explicar(double f){
    if(f>=4.&&f<5.)return TEXT("El hilo dorado es el ARN mensajero. El corte deja ver su encuentro con el ARN de transferencia. El ribosoma es de cerdo, PDB 3J7R.");
    if(f>=5.&&f<6.)return TEXT("El ARN de transferencia aporta el aminoácido que corresponde al mensaje. La cadena animada es ilustrativa. El depósito 3J7R no muestra la fabricación de CaV1.2.");
    if(f>=6.&&f<7.)return TEXT("RE significa retículo endoplásmico. Sec61, en azul, facilita la inserción. La cadena naranja ilustra un tramo del canal en formación.");
    if(f>=7.&&f<8.)return TEXT("La hélice atraviesa la bicapa y toca las colas de los lípidos. Se tomó del canal plegado en 8HLP. La inserción es un esquema.");
    if(f>=8.&&f<9.)return TEXT("Cada color distingue una región de una misma cadena. La cámara gira hacia la cara citosólica. Los tramos sin coordenadas quedan interrumpidos.");
    if(f>=9.&&f<9.42)return TEXT("Cuatro dominios de la subunidad α₁ comparten un poro. El corte deja ver los cuatro glutamatos que forman el filtro.");
    if(f>=9.42&&f<10.)return TEXT("Cada Glu es un glutamato. El número indica su posición en la cadena. Cada dominio aporta uno al filtro. En rojo se ven sus oxígenos.");
    if(f>=10.&&f<11.)return TEXT("Último tramo del transporte, en esquema. La cara interna de la vesícula queda expuesta al exterior. El canal permanece en la membrana.");
    if(f>=15.&&f<16.)return TEXT("El hielo vítreo conserva el complejo en distintas orientaciones. Se repite el mapa EMD-34880 para mostrar tres de ellas.");
    if(f>=16.&&f<17.)return TEXT("Las líneas indican la dirección del haz. Las vistas grises se calcularon a partir del mapa final para explicar la proyección. No son micrografías originales.");
    if(f>=17.&&f<18.)return TEXT("Se combinaron 35 628 imágenes de partículas. EMD-34880 informa una resolución global de 3,5 Å. La banda puede incluir señal del detergente.");
    if(f>=18.&&f<19.)return TEXT("El azul representa el mapa del complejo. Los colores siguen los carbonos alfa de la subunidad principal en PDB 8HLP. El corte muestra ambas capas superpuestas.");
    if(f>=21.&&f<22.)return TEXT("La corriente se registró en células HEK293T con CaV1.2. Es una recreación del montaje de célula entera. La imagen molecular y la corriente proceden de experimentos distintos.");
    if(f>=22.&&f<23.12)return TEXT("La solución conecta el electrodo con el citosol. El amplificador mantiene el voltaje y registra la corriente necesaria para conseguirlo.");
    if(f>=23.12&&f<24.)return TEXT("La corriente permitió calcular la conductancia relativa. El voltaje aumenta a la derecha. La línea une las medias de tres ensayos de Wei y cols., figura suplementaria 1a.");
    return FString();
}
}

