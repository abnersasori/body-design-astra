#include "AstraContenidoO2.h"
#include "AstraDibujo.h"
#include "AstraVolumen.h"
#include "Serialization/MemoryReader.h"

namespace AstraContenidoO2 {
using D=FAstraDibujo;
using V=FVector;
using Cam=FAstraLibroFocal::FDestino;
struct FAtomo { V T,R; char Elemento; };
struct FTramo { int I,J; };
struct FReflejo {int H,K;double F;};
#include "AstraGlobuloGeo.inl"

static constexpr uint32 Turquesa=0x6BFAF5,Oro=0xF4B054,Claro=0xFFF1B1,Celeste=0xADCDFD,Coral=0xFF978A;
static double S(double a,double b,double x){return FMath::SmoothStep(a,b,x);}
static double Curva(double a,double b,double u){return a*FMath::Pow(b/a,u);}
static void Marca(D& e,V p,const TCHAR* texto,int lado,uint32 col){e.Rotulo(p,texto,lado,0.,col);}
static void Atomo(D& e,V p,double r,uint32 col,int n=10){e.Bola(p,V(r),col,FRotator::ZeroRotator,n);}
static V NM(V p){return .001*(p-CentroR);}

struct Pieza {
    TArray<V> X,N;
    TArray<int32> I;
    TArray<FColor> C;
    void Dibujar(FAstraPiel& m,double abrir)const{
        const int b=m.V.Num();
        m.V.Append(X);m.N.Append(N);m.C.Append(C);
        m.I.Reserve(m.I.Num()+I.Num());
        const double recorte=7.-6.07*abrir;
        for(int j=0;j<I.Num();j+=3){
            // Corte anterior solo en el volumen del bolsillo del hemo de la cadena A.
            if(abrir>0.){
                V punto=(X[I[j]]+X[I[j+1]]+X[I[j+2]])*(1000./3.)+CentroR;
                if(punto.Y>.185&&punto.X*punto.X+punto.Z*punto.Z<1.48&&punto.Y>recorte-.94)continue;
            }
            m.I.Add(b+I[j]);m.I.Add(b+I[j+1]);m.I.Add(b+I[j+2]);
        }
    }
};
struct Cuatro {
    Pieza Cadenas[4],Piel[4];
    bool Bien=false;
    Cuatro(){
        // Las superficies de 2DN1 ya se incluyen en el atlas. No se genera otra copia de las coordenadas.
        TArray<uint8> v;
        if(!FFileHelper::LoadFileToArray(v,*AstraDatos::Ruta(TEXT("origenes/globulo_3d.bin")))||v.Num()!=TamanoBin)return;
        uint32 suma=2166136261u;
        for(uint8 b:v)suma=(suma^uint32(b))*16777619u;
        if(suma!=FirmaBin)return;
        FMemoryReader f(v,true);
        uint32 cod=0,version=0,num=0,sub=0;
        f<<cod<<version<<num<<sub;
        if(cod!=0x44334741u||version!=1||num!=TotalPartes||sub!=1)return;
        for(int i=0;i<TotalPartes;++i){
            uint16 k=0,tipo=0;int32 nv=0,nf=0;
            f<<k<<tipo<<nv<<nf;
            if(f.IsError()||k!=i||nv<3||nf<1||nv>65000||nf>130000||f.TotalSize()-f.Tell()<nv*10+nf*6)return;
            const bool cinta=(i>=P_CintaR0&&i<=P_CintaR3&&!(i&1));
            const bool piel=i>=P_PielR0&&i<=P_PielR3;
            if(!cinta&&!piel){f.Seek(f.Tell()+nf*6+nv*10);continue;}
            const int ind=cinta?(i-P_CintaR0)/2:i-P_PielR0;
            Pieza& p=piel?Piel[ind]:Cadenas[ind];
            p.X.Reserve(nv);p.N.Reserve(nv);p.I.Reserve(nf*3);p.C.Reserve(nv);
            const auto base=AstraColor(Pigmentos[i]);
            for(int j=0;j<nv;j++){
                int16 x=0,y=0,z=0;int8 a=0,b=0,c=0;uint8 occ=0;
                f<<x<<y<<z<<a<<b<<c<<occ;
                p.X.Add(NM(.001*V(x,y,z)));
                p.N.Add(V(a,b,c).GetSafeNormal(1.e-16,V::UpVector));
                FLinearColor tono=base*(.15f+float(occ)*.00395f);tono.A=1.;
                p.C.Add(tono.ToFColor(false));
            }
            for(int j=0;j<nf*3;++j){
                uint16 id=0;f<<id;
                if(id>=nv)return;
                p.I.Add(id);
            }
        }
        Bien=!f.IsError()&&f.Tell()==f.TotalSize();
    }
};
template<int A,int B>
static void Grupo(D& e,const FAtomo(&atomos)[A],const FTramo(&lig)[B],const V* o){
    for(const auto& a:atomos){
        const bool central=a.Elemento=='F';
        const uint32 col=central?Claro:a.Elemento=='N'?0xD99B46:Oro;
        Atomo(e,NM(a.R),central?.000086:.000047,col,central?20:9);
    }
    for(const auto& t:lig){
        e.Tubo({NM(atomos[t.I].R),NM(atomos[t.J].R)},.000022,Oro,6);
    }
    for(int j=0;j<2;++j)Atomo(e,NM(o[j]),.000061,Turquesa,16);
    e.Tubo({NM(o[0]),NM(o[1])},.000029,Turquesa,8);
}
static void Tetramero(D& e,const Cuatro& p,double f,bool rotular){
    const double corte=S(10.,10.71,f)*(1.-S(11.87,12.38,f));
    const bool opaca=f<9.85;
    for(int j=0;j<4;++j)(opaca?p.Piel[j]:p.Cadenas[j]).Dibujar(e.Piel[0],corte);
    if(!opaca){
        Grupo(e,Hemo0,Hemo0Lig,Oxigeno0);
        Grupo(e,Hemo1,Hemo1Lig,Oxigeno1);
        Grupo(e,Hemo2,Hemo2Lig,Oxigeno2);
        Grupo(e,Hemo3,Hemo3Lig,Oxigeno3);
    }
    if(!rotular)return;
    if(f<10.3||f>12.35){
        Marca(e,NM(CentrosR[0]),TEXT("Cadena alfa"),1,Coral);
        Marca(e,NM(CentrosR[3]),TEXT("Cadena beta"),-1,Celeste);
    }
    if(!opaca){
        if(f<10.91||f>12.07)Marca(e,NM(HierrosR[3]),TEXT("Hemo"),-1,Oro);
        if(f>=10.41&&f<=12.22){
            Marca(e,NM(HierrosR[0]),TEXT("Hierro"),1,Claro);
            Marca(e,NM(.5*(Oxigeno0[0]+Oxigeno0[1])),TEXT("Oxígeno"),-1,Turquesa);
            Marca(e,NM(Hemo0[0].R),TEXT("Hemo"),1,Oro);
        }else if(f>=12.22)Marca(e,NM(Oxigeno0[0]),TEXT("Oxígeno"),1,Turquesa);
    }
}
static void Sitios(D& e,Cam& cam,double sat){
    // Esquema de conteo. El número representa la ocupación media, sin inferir
    // cuáles serían las moléculas incompletas ni su localización en una célula.
    cam={V::ZeroVector,.033,-90.,0.};
    const int ocupados=FMath::Clamp(FMath::RoundToInt(sat*100.),0,100);
    int libre=-1,ocupado=-1;
    V a=V::ZeroVector,b=V::ZeroVector;
    for(int j=0;j<25;++j){
        const V p=V((j%5-2)*6.51,0.,(2-j/5)*6.03)*.001;
        e.Bola(p+V(0.,-.00061,0.),V(.00268,.00072,.00252),0x2A374A,FRotator::ZeroRotator,13);
        for(int k=0;k<4;++k){
            const int id=(4*j+k)*37%100;
            const bool lleno=id<ocupados;
            const V u=p+.001*V(k&1?1.18:-1.18,.0001,k&2?-1.16:1.16);
            Atomo(e,u,.000897,lleno?Turquesa:0xA54D42,12);
            if(!lleno&&id>libre){libre=id;a=u;}
            if(lleno&&(ocupado<0||j==8&&k==1)){ocupado=id;b=u;}
        }
    }
    Marca(e,V(-.01298,0.,.01205),TEXT("Cuatro sitios"),-1,Claro);
    if(libre>=0)Marca(e,a,TEXT("Sitio libre"),1,Coral);
    if(ocupado>=0)Marca(e,b,TEXT("Sitio ocupado"),1,Turquesa);
}


// Conservar las mismas coordenadas en la barrera y al ampliar la hemoglobina.
// Modelo axial de Evans y Fung. El factor del semiespesor es 0,5 en unidades de radio.
static void HematieReal(D& e,V p,double radio,double sat,FRotator rot){
    auto& m=e.Piel[e.Capa];
    const int desde=m.V.Num();
    e.Hematie(p,radio,sat,rot);
    const V eje=rot.Quaternion().RotateVector(V::UpVector);
    for(int i=desde;i<m.V.Num();++i){
        m.V[i]+=eje*(V::DotProduct(eje,m.V[i]-p)*(.5/.68-1.));
        m.N[i]+=eje*(V::DotProduct(eje,m.N[i])*(.68/.5-1.));
        m.N[i].Normalize();
    }
}

static void Eritrocito(D& e,Cam& cam,const Cuatro& datos,double f,double reloj,double sat){
    const double inicio=S(5.64,6.66,f);
    const double corte=S(7.02,7.73,f),entrada=S(7.51,9.36,f);
    const double alto=Curva(Curva(21.5,9.1,inicio),.0089,entrada);
    const double rodar=S(6.16,7.48,f);
    cam={V::ZeroVector,alto,-90.-3.5*inicio+6.9*entrada,5.-4.8*entrada};
    if(alto>.158){
        auto& m=e.Piel[0];
        const int inicial=m.I.Num();
        const double ang=FMath::Lerp(37.,81.,rodar);
        HematieReal(e,V::ZeroVector,3.91,sat,FRotator(17.*(1.-rodar),5.5,ang));
        if(corte>.0){
            const double r2=2.38*2.38*corte*corte;
            int escrito=inicial;
            for(int i=inicial;i<m.I.Num();i+=3){
                V c=(m.V[m.I[i]]+m.V[m.I[i+1]]+m.V[m.I[i+2]])/3.;
                if(c.X*c.X+c.Z*c.Z<r2&&c.Y>0.)continue;
                for(int j=0;j<3;++j)m.I[escrito++]=m.I[i+j];
            }
            m.I.SetNum(escrito,EAllowShrinking::No);
        }
        // Campo de células ilustrativo. La cámara acompaña al eritrocito central.
        if(alto>4.)for(int j=0;j<14;++j){
            const double a=(j%7)*(2.*UE_DOUBLE_PI/7.)+.075*reloj;
            double r=9.7+1.31*(j%2);
            HematieReal(e,V(r*FMath::Cos(a),-3.-.89*j,r*FMath::Sin(a)),3.74,sat,FRotator(13.*j,31.*j,29.+17.*j+2.*reloj));
        }
        if(f<7.14)Marca(e,V(-1.58,1.48,.36),TEXT("Glóbulo rojo"),-1,Coral);
        else if(f<8.03)Marca(e,V(1.14,.0,-.92),TEXT("Citoplasma"),1,Claro);
    }
    if(corte>0.){
        // Muestreo estable y disperso. Una esfera no mide la forma ni la densidad del citoplasma.
        FRandomStream azar(14523);
        for(int j=0;j<37;++j){
            const double r=.0091*FMath::Pow(1.176,j);
            if(r>alto*1.23||r<alto*.017||r>2.31)continue;
            azar.Initialize(14523+j*301);
            for(int i=0;i<40;++i){
                const double t=2.*UE_DOUBLE_PI*(i+azar.FRand())/40.;
                const double rad=r*(1.+.157*azar.FRand());
                const double alt=FMath::Min(rad*.67,.415)*(azar.FRand()*1.3-.82);
                const V p(rad*FMath::Cos(t),alt,rad*FMath::Sin(t));
                Atomo(e,p,FMath::Min(.0038+r*.048,r*.062+ .00032)*corte,i%3==0?0xCF574A:i%3==1?0x8D3942:0xCD795B,7);
            }
        }
        if(alto<.14)Tetramero(e,datos,f,f>=9.23);
        if(f>=7.89&&f<9.23)Marca(e,V::ZeroVector,TEXT("Hemoglobina"),1,Oro);
    }
}
bool Escena(D& e,Cam& cam,double f,double reloj,double saturacion){
    if(f<5.64||f>=23.)return false;
    static const Cuatro datos;
    if(!datos.Bien){UE_LOG(LogTemp,Error,TEXT("ASTRA no se pudo abrir 2DN1."));return false;}
    if(f<9.36){
        Eritrocito(e,cam,datos,f,reloj,saturacion);
    }else if(f<14.||f>=18.){
        const double giro=S(9.36,10.28,f),v=S(10.32,10.98,f)*(1.-S(11.75,12.45,f));
        const V meta=NM(HierrosR[0]+V(0.,0.,.1));
        const double rumbo=FMath::Lerp(-86.6,-70.,giro)+12.*FMath::Sin(.22*reloj)*S(12.2,13.,f);
        cam={meta*v,Curva(.0089,.00169,v),FMath::Lerp(rumbo,-93.,v),FMath::Lerp(.2,16.,v)};
        Tetramero(e,datos,f,true);
    }else Sitios(e,cam,saturacion);
    return true;
}
}
