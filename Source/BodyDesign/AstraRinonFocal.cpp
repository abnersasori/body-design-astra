// El atlas microscópico comparte origen y orientación con el vértice renal.
// Fuente corporal BodyParts3D / Database Center for Life Science, CC BY 4.0.
// La cara de corte, el tejido y las envolturas son ilustraciones a escala.
#include "AstraRinonFocal.h"
#include "AstraOvilloFocal.h"
#include "AstraAtlas.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"

namespace AstraRinonFocal {
using V=FVector;
using TV=TArray<V>;
using E3=FAstraDibujo;
static constexpr double Micro=1.e-4,PiR=UE_DOUBLE_PI;
static constexpr uint32 Ar=0xC8443C,Ve=0x4D87AC,Orina=0xE3B06D,Mar=0x7EE7D2,Oro=0xFFC581,Coral=0xFF8E78,Aflu=0x8ECDFF;
static double Suave(double l,double a,double b){return FMath::SmoothStep(a,b,l);}
static FColor Tono(uint32 c,uint8 clase=255){
    FColor b=AstraColor(c).ToFColor(false);b.A=clase;return b;
}
struct FParte {
    int32 Id=0;
    TV Pos,Norm;
    TArray<FColor> Base;
    TArray<uint16> Ind;
    V Cerca(const V& q)const{
        V p=Pos[0];double d=(p-q).SizeSquared();
        for(const auto& v:Pos){double d0=(v-q).SizeSquared();if(d0<d){d=d0;p=v;}}
        return p;
    }
};
struct FSeccion {
    V G=V::ZeroVector,C=V::ZeroVector;
    // Cada entrada almacena el centro y semiancho de la base de la pirámide, y el extremo de la papila.
    float Abanico[9][5]={};
};
struct FMolde {
    TArray<FParte> Mallas;
    FSeccion Cortes[2];
    bool Valido=false;
    const FParte& Pieza(int i)const{return *Mallas.FindByPredicate([&](const FParte& p){return p.Id==i;});}
    FMolde(){
        TArray<uint8> raw;
        if(!FFileHelper::LoadFileToArray(raw,*AstraDatos::Ruta(TEXT("origenes/atlas_renal.bin")))||raw.Num()!=1621116)return;
        FMemoryReader arch(raw,true);
        char version[8];arch.Serialize(version,8);int32 partes=0;arch<<partes;
        if(FMemory::Memcmp(version,"ASTREN02",8)||partes!=56)return;
        for(int k=0;k<partes;++k){
            int32 n=0,j=0;
            FParte& q=Mallas.AddDefaulted_GetRef();
            arch<<q.Id<<n<<j;
            if(n<3||n>64000||j<3||j%3||j>325000||arch.Tell()+int64(n)*27+int64(j)*2>raw.Num())return;
            for(TV* dst:{&q.Pos,&q.Norm}){
                dst->Reserve(n);
                for(int i=0;i<n;++i){
                    FVector3f p;arch.Serialize(&p,12);
                    if(p.ContainsNaN()||p.GetAbsMax()>170.f)return;
                    dst->Add(V(p));
                }
            }
            if(q.Id>10000){
                q.Base.Reserve(n);
                for(int i=0;i<n;++i){
                    uint8 c[3];arch.Serialize(c,3);
                    FColor rgb=FLinearColor::FromSRGBColor(FColor(c[0],c[1],c[2])).ToFColor(false);rgb.A=223;
                    q.Base.Add(rgb);
                }
            }else arch.Seek(arch.Tell()+3*n);
            q.Ind.SetNumUninitialized(j);arch.Serialize(q.Ind.GetData(),2*j);
            for(auto i:q.Ind)if(i>=n)return;
        }
        if(arch.Tell()+456!=raw.Num())return;
        for(auto& c:Cortes){
            for(V* dst:{&c.G,&c.C}){double p[3]={};arch.Serialize(p,24);*dst=V(p[0],p[1],p[2]);}
            arch.Serialize(&c.Abanico,sizeof(c.Abanico));
            if(c.G.ContainsNaN()||c.C.ContainsNaN()||c.G.GetAbsMax()>80.)return;
        }
        for(int k:{879,1758,910,904,1687,1718,2171,2173,2172,2174,12172,12174,103,102,2055,2057,1930})
            if(!Mallas.ContainsByPredicate([k](const FParte& q){return q.Id==k;}))return;
        Valido=arch.AtEnd()&&!arch.IsError();
    }
};
static const FMolde& Modelo(){static const FMolde m;return m;}
bool Listo(){return Modelo().Valido;}
static const FSeccion& Corte(bool iz){return Modelo().Cortes[iz?0:1];}
V Polo(bool iz){return Corte(iz).G;}
V Centro(bool iz,int l){
    const auto& c=Corte(iz);
    switch(l){
        case 0:return V(0.,0.,6.);
        case 1:return V(0.,-.54,24.);
        case 2:return c.C+V(iz?-.59:.59,.38,.20);
        case 3:return c.G+V(0.,0.,-.39);
        case 4:return c.G+V(0.,0.,-.025);
        default:return c.G+AstraOvilloFocal::Centro(FMath::Clamp(l,5,8))*Micro;
    }
}
double Alto(int l){
    if(l>=5)return Micro*AstraOvilloFocal::Alto(FMath::Min(l,8));
    constexpr double a[]={213.,32.,16.8,2.56,.22};return a[FMath::Clamp(l,0,4)];
}
double Giro(int l){
    if(l>=5)return AstraOvilloFocal::Giro(FMath::Min(l,8));
    constexpr double a[]={-90.,-90.,-82.,-91.,-95.};return a[FMath::Clamp(l,0,4)];
}
double Elevacion(int l){
    if(l>=5)return AstraOvilloFocal::Elevacion(FMath::Min(l,8));
    constexpr double a[]={0.,2.,3.,1.,4.};return a[FMath::Clamp(l,0,4)];
}
void Contorno(bool iz,TArray<FVector2D>& borde,FVector2D& sitio){
    if(!Listo())return;
    const auto& c=Corte(iz);const auto& s=Modelo().Pieza(iz?12172:12174);
    for(int j=0;j<(iz?136:125);j++){
        V p=s.Pos[j]-c.C;borde.Emplace(p.X,-p.Z);
    }
    sitio=FVector2D(c.G.X-c.C.X,c.C.Z-c.G.Z);
}
// Aristas cortadas geométricamente. El límite se calcula sobre cada triángulo del atlas.
static void Esculpir(FAstraPiel& p,const FParte& s,FColor tinte,double y=100.,V centro=V::ZeroVector,V esc=V(1.)){
    const int ini=p.V.Num();
    p.V.Reserve(ini+s.Pos.Num()+512);p.N.Reserve(ini+s.Pos.Num()+512);p.C.Reserve(ini+s.Pos.Num()+512);
    for(int j=0;j<s.Pos.Num();++j)p.Vertice(centro+(s.Pos[j]-centro)*esc,s.Norm[j],s.Base.IsEmpty()?tinte:s.Base[j]);
    const int ni=s.Ind.Num();
    p.I.Reserve(p.I.Num()+ni+640);
    if(y>=99.){
        for(int j=0;j<ni;j+=3)p.Cara(ini+s.Ind[j],ini+s.Ind[j+1],ini+s.Ind[j+2]);
        return;
    }
    for(int j=0;j<ni;j+=3){
        int pol[4];int lados=0;
        for(int a=0;a<3;++a){
            int i=ini+s.Ind[j+a],k=ini+s.Ind[j+(a+1)%3];
            const V& v=p.V[i];const V& u=p.V[k];
            bool dentro=v.Y<=y;
            if(dentro)pol[lados++]=i;
            if(dentro==(u.Y<=y))continue;
            const double f=(y-v.Y)/(u.Y-v.Y);
            const V m=FMath::Lerp(v,u,f),n=FMath::Lerp(p.N[i],p.N[k],f).GetSafeNormal();
            pol[lados++]=p.V.Num();p.Vertice(m,n,tinte);
        }
        if(lados>2)p.Cara(pol[0],pol[1],pol[2]);
        if(lados==4)p.Cara(pol[0],pol[2],pol[3]);
    }
}

static int Flanco(int i){
    if(i==2171||i==2172||i==1687||i==1688||(i>=910&&i<=914)||(i>=1276&&i<=1281)||i==1290)return 1;
    if(i==2173||i==2174||i==1718||i==1719||(i>=904&&i<=909)||(i>=1315&&i<=1320)||(i>=1325&&i<=1328))return -1;
    return 0;
}
static V Punto(V a,V b,V c,V d,double f){
    const double s=1.-f;return a*(s*s*s)+b*(3.*s*s*f)+c*(3.*s*f*f)+d*(f*f*f);
}
static void Arco(TV& p,V a,V b,V c,V d,int n=14){
    for(int j=p.IsEmpty()?0:1;j<=n;++j)p.Add(Punto(a,b,c,d,double(j)/n));
}
static void Flujo(E3& e,const TV& p,double r,double tiempo,int num,uint32 color){
    if(p.Num()<3)return;
    for(int j=0;j<num;++j){
        const double h=FMath::Fmod(tiempo+double(j)/num+100.,1.)*(p.Num()-1);
        int k=FMath::Clamp(int(h),0,p.Num()-2);
        const V dir=(p[k+1]-p[k]).GetSafeNormal();
        e.Bola(FMath::Lerp(p[k],p[k+1],h-k),V(1.46*r,r,r),color,dir.Rotation(),9);
    }
}
static void Silueta(E3& e,V pos, double rx,double rz,uint32 color){
    for(int i=0;i<4;++i){
        TV a;
        for(int j=0;j<10;++j){
            double h=(.13+i*.5+.24*j/9.)*PiR;
            a.Add(pos+V(rx*FMath::Cos(h),0.,rz*FMath::Sin(h)));
        }
        e.Tubo(a,FMath::Max(.000045,rx*.024),color,6);
    }
}
static void Soporte(E3& e,const FSeccion& c,const FParte& q,double nivel){
    // Ventana sobre dos envolturas representativas (no segmentadas en BodyParts3D).
    // Borde plano para que se pueda comprobar la posición del órgano en su interior.
    const double u=Suave(nivel,1.28,1.344);
    const double z=Suave(nivel,1.348,1.38);
    const double y=c.C.Y+.22+u*.32;
    if(u<.002)return;
    Esculpir(e.Piel[0],q,Tono(0xE4B564,224),y,c.C,V(1.22,1.28,1.125));
    if(z>.002)Esculpir(e.Piel[1],q,Tono(0xEAD9AF),y+.56,c.C,V(1.32,1.41,1.18));
    const int lado=q.Id==2172?1:-1;
    FRandomStream rnd(71952);
    // Los lóbulos conservan posición y tamaño al mover la cámara.
    for(int i=0;i<q.Pos.Num();i+=2){
        const V& v=q.Pos[i];const V& n=q.Norm[i];
        V p=c.C+(v-c.C)*V(1.14,1.18,1.075);
        const double ra=.155+.23*rnd.FRand();
        if(p.Y>y||n.Y<-.8||lado*(p.X-c.C.X)<-1.25)continue;
        e.Bola(p,V(ra,ra*.76,ra*.91),i%3?0xDBA45A:0xF2CB79,FRotator(0.,0.,i*4.61),9);
    }
}
static void Medula(E3& e,const FSeccion& c,bool iz,double l,double t){
    const V plano(c.C.X,c.G.Y,c.C.Z);
    const double m=iz?1.:-1.;
    const V pelvis=plano+V(iz?-.62:.78,.102,0.);
    const FParte& u=Modelo().Pieza(iz?2171:2173);
    const V ure=u.Cerca(pelvis+V(-.15*m,0.,-1.25));
    if(l<2.937){
        e.Bola(pelvis,V(.78,.22,1.04),0xDB976A,FRotator(-21.*m,0.,0.),26);
        TV link;
        Arco(link,pelvis,pelvis+V(-.47*m,.29,-.48),ure+V(.2*m,.27,.58),ure);
        e.Tubo(link,.213,0xEFBB84,14);
        Flujo(e,link,.102,t*.24,3,0xFCD78D);
    }
    if(l<2.26)return;
    const double ver=Suave(l,2.21,2.47);
    if(ver<.01)return;
    for(int k=0;k<9;k++){
        if(l>2.97&&k>0)continue;
        const float* a=c.Abanico[k];
        const V base=plano+V(a[0],.018,a[1]),pico=plano+V(a[3],.024,a[4]);
        V eje=(base-pico).GetSafeNormal(),lat(eje.Z,0.,-eje.X);
        const V fin=pelvis+V(.03,.012,.32*eje.Z);
        if(l<2.96){
            TV caliz;
            Arco(caliz,pico-eje*.11,pico-eje*.52+V(0,.09,0),fin+eje*.52,fin);
            e.Tubo(caliz,.158,0xE2A675,16);
            e.Bola(pico,V(.274,.096,.183),0xECB887,FRotator(-FMath::RadiansToDegrees(FMath::Atan2(lat.Z,lat.X)),0.,0.),19);
            for(int r:{-1,1}){
                TV borde;
                Arco(borde,pico-eje*.083,pico-eje*.21+r*.37*lat,pico+.04*eje+r*.35*lat,pico+.16*eje+r*.25*lat);
                e.Tubo(borde,.046,0xF1C394,9);
            }
        }
        const double w=a[2];
        for(int j=-8;j<=8;j++){
            double f=j/8.;
            const V inicio=base+lat*(f*w*.94)-eje*(.093*f*f),fin2=pico+lat*.078*f;
            TV ra;
            Arco(ra,inicio,inicio-.37*eje+.024*lat*FMath::Cos(j*1.32),fin2+.42*eje,fin2,11);
            e.Tubo(ra,.0106,(j%2)?0xE59D78:0xB96450,6);
        }
        for(int j=0;j<2;++j){
            TV arc,interlob;
            const V a0=base-lat*(w+.03)+eje*.087,b0=base+lat*(w+.03)+eje*.087;
            const V d=V(0.,.052,.0)+eje*(j?0.:.078);
            Arco(arc,a0+d-eje*.17,a0+d+eje*.14,b0+d+eje*.13,b0+d-eje*.16,22);
            Arco(interlob,pico+lat*(.18+.1*j),pico+lat*.43,base+lat*(w+.21)-eje*.68,arc.Last(),28);
            e.Tubo(arc,.031,j?Ar:Ve,8);e.Tubo(interlob,.044,j?Ar:Ve,8);
            for(int s=0;s<6;++s){
                const V a1=arc[3+s*3],d1=eje*(.24+.09*FMath::Sin(double(s+k)));
                TV rama;
                Arco(rama,a1,a1+.26*d1+.02*lat,a1+.74*d1-.02*lat,a1+d1,5);
                e.Tubo(rama,.0103,j?0xAF3335:0x5B6593,6);
            }
        }
    }
}
static void Conjunto(E3& e,bool iz,double l,double t,int detalle){
    const auto& f=Modelo();
    const auto& c=Corte(iz);
    const int lado=iz?1:-1;
    const int id=iz?2172:2174;
    const bool ventana=l>2.063;
    const bool lateral=l>1.67;
    const bool situar=l>1.012&&l<1.226;
    const bool sostiene=l>=1.226&&l<1.51;
    const bool capas=l>=1.28&&l<=1.481;
    const double y=c.G.Y+3.*(1.-Suave(l,2.06,2.40));
    auto marcar=[&](int k,V p,const TCHAR* nombre,int a,double h,uint32 color){
        e.Rotulo(f.Pieza(k).Cerca(p),nombre,a,h,color);
    };
    for(const auto& s:f.Mallas){
        int k=s.Id;
        FColor tint;
        int plano=0;
        bool clip=false;
        if(k>10000){
            if(k-10000!=id||l<2.064||l>3.63)continue;
            tint=Tono(0x994C42,223);
        }else if(k<=103||(k>=431&&k<=564)||k==1930||k==2055||k==2057||k==2157||k==2158){
            if(l<.42||l>1.54)continue;
            if(k>=485&&k<=564){
                if(l<.948||l>1.46)continue;
                tint=Tono(0xB3AA93,225);
                if(k>500)plano=1;
            }else if(k==431){
                if(!situar||l>1.14)continue;
                tint=Tono(0xD49786);plano=1;
            }else if(k==102||k==103){
                if(l<.951||l>1.377)continue;
                tint=Tono(k==(iz?103:102)&&sostiene?0xAE5550:0x753A3E);
            }else if(k==2157||k==2158){
                if(l<.937||l>1.32)continue;
                tint=Tono(0xD59758);
            }else{
                if(!situar||!iz)continue;
                if(k==2057&&l>1.134)continue;
                if(k==1930&&l>1.184)continue;
                tint=Tono(k==2057?0xD1856C:k==2055?0x8F415C:0xE1A15C);
                if(k==2057||k==1930)plano=(k==2057?l>=1.089:l>=1.142)?1:0;
            }
        }else{
            const int h=Flanco(k);
            if(h&&h!=lado&&lateral)continue;
            if(!h&&l>2.13)continue;
            if(l>2.57&&k!=id)continue;
            if(k==1290||k==1328)continue; // alias de los troncos ya expuestos
            if(k==2172||k==2174){
                if(l>=3.56)continue;
                clip=k==id&&ventana;
                tint=Tono(h!=lado&&l>1.1?0x853C36:0xA84239,221);
            }else if(k==2171||k==2173){
                tint=Tono(0xDBA873,222);clip=ventana;
            }else{
                if(k!=1758&&k!=879&&k!=904&&k!=910&&k!=1687&&k!=1718&&l<1.34)continue;
                if(l>2.395&&((k>=905&&k<=914)||k==1688||k==1719))continue;
                if(k>=1200&&k<1600&&l>2.412)continue;
                tint=Tono(k>=1600?Ve:Ar,222);
                if(detalle==3&&k>=1600)plano=1;
            }
        }
        Esculpir(e.Piel[plano],s,tint,clip?y:100.);
    }
    if(capas)Soporte(e,c,f.Pieza(id),l);
    if(l>1.855&&l<3.28)Medula(e,c,iz,l,t);
    if(l<.24)return;
    if(l<1.01){
        marcar(2172,V(6.6,.81,26.2),TEXT("Riñón izquierdo"),1,1.39,Mar);
        marcar(2174,V(-6.1,1.2,23.1),TEXT("Riñón derecho"),-1,-1.74,Mar);
        if(l>.74)marcar(879,V(.85,1.2,31.),TEXT("Aorta abdominal"),-1,3.84,Coral);
    }else if(situar&&iz){
        marcar(2055,V(10.,1.4,30.),TEXT("Bazo"),1,3.82,Coral);
        if(l<1.131)marcar(2057,V(5.,5.68,30.),TEXT("Estómago"),-1,3.18,Oro);
        if(l<1.18)marcar(1930,V(4.29,3.6,27.77),TEXT("Páncreas"),-1,1.01,Oro);
        marcar(2172,V(6.5,.2,23.),TEXT("Riñón izquierdo"),1,-1.97,Mar);
    }else if(sostiene||situar){
        if(l<1.35)marcar(iz?103:102,V(4.1*lado,-1.1,18.),TEXT("Psoas mayor"),-1,-3.34,Coral);
        marcar(id,c.C+V(.0,2.3,-.27),iz?TEXT("Riñón izquierdo"):TEXT("Riñón derecho"),1,-1.8,Mar);
        if(capas){
            e.Rotulo(c.C+V(3.26*lado,.34,.56),TEXT("Grasa perirrenal"),1,1.84,Oro);
            if(l>1.36)e.Rotulo(c.C+V(1.62*lado,.38,5.04),TEXT("Fascia renal"),-1,3.25,Mar);
        }else marcar(iz?2157:2158,c.C+V(-1.45*lado,.34,4.41),TEXT("Suprarrenal"),1,3.29,Oro);
    }else if(l<2.218){
        marcar(iz?910:904,c.C+V(-3.63*lado,2.91,.88),TEXT("Arteria renal"),-lado,3.49,Coral);
        marcar(iz?1687:1718,c.C+V(-3.92*lado,2.58,-.37),TEXT("Vena renal"),-lado,1.65,Aflu);
        marcar(iz?2171:2173,c.C+V(-.87*lado,.67,-4.72),TEXT("Uréter"),lado,-3.25,Oro);
        if(l>1.92)e.Rotulo(c.C+V(-.72*lado,.15,.22),TEXT("Pelvis renal"),lado,1.32,Oro);
        else if(l>1.62)e.Rotulo(c.C+V(-1.08*lado,.67,.43),TEXT("Hilio"),lado,-.15,Mar);
    }else if(l<2.86){
        const auto& a=c.Abanico[3];
        e.Rotulo(c.G,TEXT("Corteza"),1,4.09,Mar);
        e.Rotulo(c.C+V(a[0]*.68+a[3]*.32,c.G.Y-c.C.Y+.02,a[1]*.68+a[4]*.32),TEXT("Pirámide medular"),lado,.58,Coral);
        e.Rotulo(c.C+V(a[3],c.G.Y-c.C.Y+.08,a[4]),TEXT("Cáliz menor"),-lado,2.37,Oro);
        e.Rotulo(c.C+V(-.58*lado,c.G.Y-c.C.Y+.16,-.34),TEXT("Pelvis renal"),-lado,-2.29,Oro);
        if(l>2.51)Silueta(e,c.G+V(0.,.13,0.),.29,.22,Mar);
    }
}


// El tejido se guarda como una semilla estable y un origen dentro del polo superior.
// Fuera de la resolución de pantalla sólo se dibuja el grupo, a mayor escala se separan cápsula y asas.
struct FVecino {
    V P;
    double Radio=0.,Fase=0.;
};
struct FCampo {
    TArray<FVecino> N;
    FCampo(){
        FRandomStream sem(411271);
        for(int y=-6;y<=6;++y)for(int z=-9;z<=6;++z)for(int x=-12;x<=12;++x){
            V p(460.*x+sem.FRandRange(-99.f,99.f),465.*y+sem.FRandRange(-82.f,63.f),479.*z+sem.FRandRange(-117.f,93.f));
            if(p.Z+FMath::Square(p.X)*.00013+FMath::Square(p.Y)*.00017>2810.||p.Size()<361.||p.Y>10.||sem.FRand()<.12)continue;
            N.Add(FVecino{p,76.+sem.FRand()*36.,sem.FRand()*PiR*2.});
        }
    }
};
static void Grupo(E3& e,double l,double t){
    static const FCampo semillas;
    if(l>4.91||l<2.515)return;
    const double um=l<3.?25600.*FMath::Pow(6.56,(3.-l)):l<4.?25600.*FMath::Pow(2200./25600.,l-3.):2200.*FMath::Pow(.16,l-4.);
    const double lej=FMath::Min(18000.,um*1.1+96.);
    const int densidad=l<3.1?0:l<3.62?1:2;
    // El mismo índice sobrevive al cambio de detalle. Las semillas de la superficie
    // posterior sólo se generan si pueden contribuir al encuadre.
    for(const auto& r:semillas.N){
        const V p=r.P;
        if(FMath::Abs(p.X)>lej||FMath::Abs(p.Z)>lej*.75+970.||p.Y<-1850.)continue;
        if(densidad==0&&p.Y<-486.)continue;
        if(densidad==1&&p.Y<-998.)continue;
        const double a=r.Radio;
        const uint32 pal=p.Y<-730.?0x7E3D3D:p.Y<-237.?0x904442:0xB2584E;
        if(l<3.2&&p.Y< -224.)continue;
        e.Bola(p,V(a,.90*a,.926*a),pal,FRotator(0.,0.,r.Fase*14.),6+densidad*2);
        if(!densidad||p.Y< -520.)continue;
        // Asa capilar y pliegues de los túbulos cortados por el plano.
        TV red,tu;
        const int m=densidad>1?18:10;
        for(int j=0;j<=m;++j){
            const double u=double(j)/m,v=u*PiR*2.+r.Fase,h=v*2.+r.Fase;
            red.Add(p+a*V(.63*FMath::Cos(v),.69+.13*FMath::Cos(h),.54*FMath::Sin(v)+.14*FMath::Sin(4.*v)));
            tu.Add(p+V(129.+34.*FMath::Sin(h),77.+45.*FMath::Sin(v),170.-389.*u+51.*FMath::Cos(h)));
        }
        e.Tubo(red,10.,0xA53739,5);
        e.Tubo(tu,21.,p.Y< -227.?0xA75B49:0xC68461,6);
        if(densidad<2||p.Y< -196.)continue;
        for(int j=0;j<5;++j){
            const V q=p+V(157.+35.*FMath::Sin(1.27*j+r.Fase),-11.,142.-68.*j);
            e.Bola(q,V(54.,23.,42.),0xB96B52,FRotator(0.,r.Fase*23.,0.),8);
            e.Bola(q+V(0.,21.,0.),V(24.,6.,13.),0x49242C,FRotator::ZeroRotator,7);
        }
    }
    if(l<2.74)return;
    // Red peritubular profunda. Los límites son de dibujo.
    for(int j=-5;j<=5;j++){
        if(!j)continue;
        const V a(j*647.,-394.,-5620.);
        if(FMath::Abs(a.X)>lej||l>4.7)continue;
        TV r;
        for(int i=0;i<49;++i)r.Add(a+V(82.*FMath::Sin(i*.8+j),42.*FMath::Cos(i*.93),136.*i));
        e.Tubo(r,22.,j%2?0x9D4038:0x71526D,6);
    }
}
// Proporciones orientativas en µm. La vista no asigna a una persona un número de nefronas.
static void Nefrona(E3& e,double l,double tiempo,int paso){
    if(l<2.52||l>5.84)return;
    const double pulso=1.+.041*FMath::Sin(tiempo*6.);
    const V apertura(145.,0.,0.);
    // Los centros y radios de las tres bocas también se usan en AstraOvilloFocal.
    TV entrada,salida,proxi,asa,dista,colector;
    Arco(entrada,V(-858.,58.,-2635.),V(-798.,167.,-1810.),V(-528.,24.,94.),V(-354.,34.,77.));
    Arco(entrada,entrada.Last(),V(-256.,26.,68.),V(-198.,0.,25.),V(-145.,0.,25.));
    Arco(salida,V(-145.,0.,-25.),V(-234.,0.,-25.),V(-351.,125.,-101.),V(-259.,99.,-229.));
    Arco(salida,salida.Last(),V(-168.,84.,-388.),V(137.,94.,-113.),V(258.,100.,-387.));
    Arco(salida,salida.Last(),V(319.,138.,-472.),V(125.,220.,-733.),V(83.,149.,-886.));
    e.Tubo(entrada,11.,0xDF4132,13);
    e.Tubo(salida,8.5,0xBF3F49,13);
    if(l>3.38&&l<5.48){
        Flujo(e,entrada,11.6*pulso,tiempo*.28,12,0xF68958);
        Flujo(e,salida,8.9*pulso,tiempo*.21,8,0xD75A52);
    }
    Arco(proxi,apertura,V(212.,0.,0.),V(297.,-26.,137.),V(414.,27.,64.));
    Arco(proxi,proxi.Last(),V(549.,96.,-34.),V(332.,150.,-124.),V(303.,69.,-53.));
    Arco(proxi,proxi.Last(),V(278.,-38.,16.),V(83.,-31.,-172.),V(244.,11.,-217.));
    Arco(proxi,proxi.Last(),V(436.,92.,-267.),V(443.,179.,-51.),V(542.,126.,-139.));
    Arco(proxi,proxi.Last(),V(761.,25.,-345.),V(353.,4.,-281.),V(408.,108.,-514.));
    Arco(proxi,proxi.Last(),V(451.,202.,-665.),V(629.,84.,-543.),V(633.,58.,-714.));
    Arco(proxi,proxi.Last(),V(636.,47.,-919.),V(277.,219.,-861.),V(288.,61.,-1064.));
    Arco(proxi,proxi.Last(),V(304.,22.,-1235.),V(116.,49.,-1186.),V(122.,82.,-1447.));
    Arco(asa,proxi.Last(),V(88.,49.,-3210.),V(281.,116.,-5402.),V(132.,85.,-7060.),42);
    Arco(asa,asa.Last(),V(121.,83.,-7380.),V(-155.,94.,-7305.),V(-142.,81.,-7056.),19);
    Arco(asa,asa.Last(),V(-110.,87.,-5300.),V(-169.,71.,-2362.),V(-106.,102.,-1146.),42);
    Arco(asa,asa.Last(),V(-77.,124.,-779.),V(-33.,98.,-463.),V(-143.,97.,-221.));
    Arco(dista,asa.Last(),V(-217.,76.,-127.),V(-175.,-54.,-41.),V(-222.,-51.,42.));
    Arco(dista,dista.Last(),V(-282.,-54.,179.),V(-149.,84.,256.),V(-369.,53.,277.));
    Arco(dista,dista.Last(),V(-580.,12.,296.),V(-293.,-76.,-87.),V(-537.,-20.,-123.));
    Arco(dista,dista.Last(),V(-667.,21.,-147.),V(-478.,47.,174.),V(-669.,159.,170.));
    Arco(dista,dista.Last(),V(-737.,193.,169.),V(-839.,152.,130.),V(-879.,106.,28.));
    Arco(colector,V(-886.,94.,781.),V(-860.,102.,334.),V(-903.,113.,161.),dista.Last());
    Arco(colector,colector.Last(),V(-833.,68.,-1057.),V(-1101.,95.,-4628.),V(-934.,114.,-12481.),45);
    e.Tubo(proxi,24.,0xEBB580,12);
    if(l<4.93){
        e.Tubo(asa,14.,0xF4C38B,9);
        e.Tubo(dista,19.5,0xE2A75F,10);
        e.Tubo(colector,45.,0xD89B6E,11);
    }
    if(l>3.16&&l<5.23){
        Flujo(e,proxi,24.5,tiempo*.105,11,0xFFE3A9);
        if(l<4.26){Flujo(e,asa,14.65,tiempo*.053,17,0xF9D885);Flujo(e,dista,20.,tiempo*.083,8,0xFFDB99);}
    }
    if(l>3.3&&l<5.48){
        // Membrana basolateral y núcleos reconocibles a lo largo del túbulo proximal.
        for(int j=1;j<proxi.Num()-2;++j){
            if(l>4.85&&j>9)break;
            V eje=(proxi[j+1]-proxi[j-1]).GetSafeNormal();
            const V a=(eje^V::RightVector).GetSafeNormal(),b=eje^a;
            for(int i=0;i<4;++i){
                const double u=j*.85+i*PiR*.5;
                V p=proxi[j]+(a*FMath::Cos(u)+b*FMath::Sin(u))*23.7;
                e.Bola(p,V(3.3,2.6,2.8),0x915145,FRotator::ZeroRotator,7);
            }
        }
    }
    if(l<2.82||l>=4.65)return;
    if(l<3.36){
        e.Rotulo(V::ZeroVector,TEXT("Corpúsculo renal"),-1,3.38,Mar);
        e.Rotulo(asa[48],TEXT("Asa de Henle"),1,-2.48,Oro);
        e.Rotulo(colector[24],TEXT("Colector"),-1,-3.82,Oro);
        if(l<3.18)e.Rotulo(V(-98.,0.,2565.),TEXT("Corteza"),1,4.,Mar);
    }else{
        e.Rotulo(V(0.,88.,48.),TEXT("Corpúsculo"),-1,2.38,Mar);
        if(l<4.33)e.Rotulo(proxi[15],TEXT("Túbulo proximal"),1,2.65,Oro);
        else e.Rotulo(proxi[2],TEXT("Túbulo proximal"),1,1.41,Oro);
        if(l>3.81)e.Rotulo(V(-145.,5.,25.),TEXT("Aferente"),-1,.51,Coral);
        if(l>3.91)e.Rotulo(V(-145.,0.,-25.),TEXT("Eferente"),-1,-1.44,Coral);
        if(l<4.15)e.Rotulo(colector[10],TEXT("Tubo colector"),-1,-3.76,Oro);
    }
}
static void Transformar(E3& e,int a0,int a1,int r,V pos){
    for(int k=0;k<2;++k){
        auto& v=e.Piel[k].V;
        for(int j=k?a1:a0;j<v.Num();++j)v[j]=pos+v[j]*Micro;
    }
    for(int j=r;j<e.Rotulos.Num();++j)e.Rotulos[j].Ancla=pos+e.Rotulos[j].Ancla*Micro;
}
void Construir(E3& e,bool iz,double l,double t,int detalle,double lesion){
    if(!Listo())return;
    if(l<3.64)Conjunto(e,iz,l,t,detalle);
    if(l<2.515)return;
    int a=e.Piel[0].V.Num(),b=e.Piel[1].V.Num(),n=e.Rotulos.Num();
    Grupo(e,l,t);
    Nefrona(e,l,t,detalle);
    AstraOvilloFocal::Construir(e,FMath::Clamp(l,3.,8.),t,lesion);
    Transformar(e,a,b,n,Polo(iz));
}
} // namespace AstraRinonFocal