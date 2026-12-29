#include "AstraProteinas.h"
#include "AstraMapa.h"
#include "AstraPantalla.h"
#include "Serialization/MemoryReader.h"

bool AstraCompararMioglobina(FAstraDibujo&,double);
void AstraFibrina(FAstraAtlas&);

namespace AstraQuimica {
using V=FVector;using D=FAstraDibujo;
constexpr double Pi=UE_DOUBLE_PI;
constexpr uint32 A=0x46B6BD,B=0xEC885C,Ox=0xED5548,M=0xFFD35A,Lim=0x89E1D9;
static double s(double a,double b,double x){return FMath::SmoothStep(a,b,x);}
struct FTabla {
    TArray<V> puntos;
    TArray<int32> caras;
};
static void Leer(FMemoryReader& Ar,TArray<V>& p,int32 n){
    if(n<0||n>65000||Ar.TotalSize()-Ar.Tell()<int64(n)*12){Ar.SetError();return;}
    p.Reserve(n);
    for(int32 j=0;j<n;j++){
        float x=0,y=0,z=0;Ar<<x<<y<<z;p.Emplace(x,y,z);
    }
}
struct FModelo {
    FTabla contorno[3];TArray<V> cadena[2],inhibidor;TArray<uint8> niveles;bool bien=false;
    FModelo(){
        TArray<uint8> data;
        if(!FFileHelper::LoadFileToArray(data,*AstraDatos::Ruta(TEXT("glut.astra")))||data.Num()!=1797665||FMemory::Memcmp(data.GetData(),"ASTGLU02",8)!=0)return;
        FMemoryReader ar(data);ar.Seek(8);
        for(auto& g:contorno){
            int32 nv=0,nf=0;ar<<nv<<nf;
            if(nv<100||nv>22000||nf!=19000)return;
            Leer(ar,g.puntos,nv);
            g.caras.Reserve(3*nf);
            for(int32 j=0;j<nf;j++){
                int32 a=0,b=0,c=0;ar<<a<<b<<c;
                if(!g.puntos.IsValidIndex(a)||!g.puntos.IsValidIndex(b)||!g.puntos.IsValidIndex(c))return;
                g.caras.Append({a,c,b});
            }
        }
        int32 n=0;ar<<n;if(n!=2)return;
        for(int i=0;i<n;i++){int32 ini=0,l=0;ar<<ini<<l;if(l!=(i?235:229))return;Leer(ar,cadena[i],l);}
        ar<<n;if(n!=35)return;Leer(ar,inhibidor,n);
        if(ar.TotalSize()-ar.Tell()!=61*111*111||ar.IsError())return;
        niveles.Append(data.GetData()+ar.Tell(),61*111*111);bien=true;
    }
};
struct FMio {
    TArray<V> g[6];bool bien=false;
    FMio(){
        TArray<uint8> d;
        if(!FFileHelper::LoadFileToArray(d,*AstraDatos::Ruta(TEXT("mio.astra")))||d.Num()!=2540||FMemory::Memcmp(d.GetData(),"ASTMIO01",8)!=0)return;
        FMemoryReader ar(d);ar.Seek(8);int l[]={153,5,6,42,1,2};
        for(int i=0;i<6;i++){int n=0;ar<<n;if(n!=l[i])return;Leer(ar,g[i],n);}
        bien=!ar.IsError();
    }
};
static void Membrana(D& e,double z,double abertura,double t){
    for(int lado:{-1,1})for(int fila=-1;fila<=2;fila++)for(int k=0;k<12;k++){
        double d=abertura+.49*k;
        double x=lado*d,y=-.68*fila+.12*FMath::Sin(k*3.42+fila*2.);
        double dz=.11*FMath::Sin(k*.43+t*.57+fila+lado*3.4);
        for(int s0:{-1,1}){
            V p(x,y,z+s0*2.74+dz);
            e.Bola(p,V(.238,.21,.246),s0==1?0xB89191:0x976A85,FRotator::ZeroRotator,7);
            for(int a:{-1,1})
                e.Tubo({p+V(a*.085,0,0),p+V(a*.06,.1,-s0*1.15),p+V(a*.109,-.07,-s0*2.56)},.043,0xA4716E,5);
        }
    }
}
static void Glucosa(D& e,V C,double r,double t){
    TArray<V> h;
    for(int j=0;j<6;j++){
        double q=Pi*j/3.+t*.43;auto p=C+V(FMath::Cos(q),.22*(j%2?1.:-1.),FMath::Sin(q))*r;
        h.Add(p);e.Bola(p,V(r*.265),j==5?Ox:M,FRotator::ZeroRotator,10);
    }
    h.Add(V(h[0]));e.Tubo(h,.127*r,M,7);
}
static void Croquis(D& e,double q){
    Membrana(e,0.,3.96,e.T);
    const double entrada=1.-s(11.57,12.38,q),salida=s(12.49,13.28,q);
    double avance=1.-s(11.,11.92,q),vuelta=s(13.,13.89,q);
    for(int i:{-1,1})for(int k=0;k<6;k++){
        double b=2*Pi*k/6.;
        TArray<V> curva;
        for(int n=0;n<=108;n++){
            double u=n/108.,zz=7.5*(u-.5),angulo=n*.525+k;
            double ext=(entrada*s(.0,2.7,zz)+salida*s(.0,2.7,-zz))*1.13;
            double x=i*(1.94+.67*FMath::Cos(b)+ext+.32*FMath::Cos(angulo)-.76*s(.26,2.8,FMath::Abs(zz))+.25*FMath::Cos(u*7));
            double y=1.16*FMath::Sin(b)+.32*FMath::Sin(angulo);
            curva.Emplace(x,y,zz);
        }
        e.Tubo(curva,.177,i<0?A:B,9);
    }
    double altura=4.9*avance-5.*vuelta;
    Glucosa(e,V(0,.15,altura),.55,e.T);
    e.Rotulo(V(0,.15,altura),TEXT("Glucosa"),-1,3.2,M);
    e.Rotulo(V(4.51,.4,2.8),TEXT("Lado extracelular"),1,3.7);
    e.Rotulo(V(4.91,.3,-2.8),TEXT("Citoplasma"),1,-3.5);
    e.Dato(TEXT("Acceso alternante"),entrada>.5?TEXT("Hacia fuera"):salida>.55?TEXT("Hacia dentro"):TEXT("Ocluido"));
    e.Dato(TEXT("Interpretación"),TEXT("Modelo de transporte"),M);
    e.Camara(V(0.,0.,.57*(avance-vuelta)),37.-5.*s(11.42,12.57,q),-109.+32.*s(11.,14.99,q),9.*FMath::Cos(q));
}
static void Esqueleto(D& e,const TArray<V>& pts,double tam,uint32 color){
    if(pts.Num()<2)return;
    TArray<V> linea;linea.Reserve(pts.Num()*3);
    // Centrado de la traza en los carbonos alfa. Los puntos intermedios
    // solo suavizan la línea de visualización entre coordenadas de la ficha.
    for(int i=0;i<pts.Num()-1;i++){
        V a=pts[FMath::Max(0,i-1)],b=pts[i],c=pts[i+1],d=pts[FMath::Min(pts.Num()-1,i+2)];
        for(int j=0;j<3;j++){
            double t=j/3.;
            linea.Add(.5*(2.*b+(c-a)*t+(2.*a-5.*b+4.*c-d)*(t*t)+(3.*b-a-3.*c+d)*(t*t*t)));
        }
    }
    linea.Add(pts.Last());e.Tubo(linea,tam,color,8);
}
static void Densidad(FAstraAtlas& a){
    auto& e=a.E;double q=e.Frase+e.Fase;
    const static FModelo f;
    if(!f.bien){e.Dato(TEXT("EMD-32760"),TEXT("Mapa no disponible"),Ox);return;}
    const bool corte=q>=2&&q<7;
    if(q>=11.){Croquis(e,q);return;}
    const bool mostrar=f.bien&&q>=2&&q<6.6;
    double x=6.4*s(1.47,2.,q)*(1.-s(6.55,7.,q));
    const double factor=.158;
    auto pt=[&](V p){return p*factor+V(x,0.,0.);};
    int32 n=q<4.18?1:q<4.45?0:q<4.72?2:1;
    double z=1.-s(3.85,5.73,q);
    if(corte){
        const int num=a.CorteRM<0?FMath::RoundToInt32(30.+20.*FMath::Sin(.5*Pi*(q-2.))):FMath::Clamp(FMath::RoundToInt32(a.CorteRM*.6),0,60);
        if(!a.TexturaRM.IsValid()||a.LeyendaRM!=FString::FromInt(num)){
            if(!a.TexturaRM.IsValid()){
                a.TexturaRM.Reset(UTexture2D::CreateTransient(111,111,PF_B8G8R8A8));a.TexturaRM->SRGB=true;
            }
            auto& b=a.TexturaRM->GetPlatformData()->Mips[0].BulkData;
            auto* out=static_cast<FColor*>(b.Lock(LOCK_READ_WRITE));
            for(int i=0;i<111*111;i++){uint8 m=f.niveles[num*111*111+i];out[i]=FColor(m,m,m,255);}
            b.Unlock();a.TexturaRM->UpdateResource();a.LeyendaRM=FString::FromInt(num);
        }
        a.PincelRM.SetResourceObject(a.TexturaRM.Get());a.PincelRM.DrawAs=ESlateBrushDrawType::Image;
        if(a.MascaraRM){
            e.Capa=1;e.Caja(pt(V(0,num-30.,0)),V(5.86,.014,5.8),0x4BADC4);e.Capa=0;
        }
    }
    if(q<1.68)Membrana(e,0.,4.1,e.T);
    if(mostrar){
        TArray<V> v;v.Reserve(f.contorno[n].puntos.Num());
        for(V p:f.contorno[n].puntos)v.Add(pt(p));
        e.Capa=q>4.97?1:0;e.Malla(v,f.contorno[n].caras,0xB0DBDB);e.Capa=0;
    }
    if(q<2.0||q>4.91){
        for(int i=0;i<2;i++){
            TArray<V> p;
            for(auto b:f.cadena[i])p.Add(pt(b));
            Esqueleto(e,p,q<5.63?.162:.203,i?B:A);
        }
    }
    if(q>6.74&&q<11){
        for(int i=0;i<f.inhibidor.Num();i++){
            V p=pt(f.inhibidor[i]);e.Bola(p,V(.109),M,FRotator::ZeroRotator,10);
            for(int j=0;j<i;j++)if(FVector::DistSquared(f.inhibidor[i],f.inhibidor[j])<3.02)e.Tubo({p,pt(f.inhibidor[j])},.052,M,7);
        }
        e.Rotulo(pt(V::ZeroVector),TEXT("Citocalasina B"),1,2.2,M);
        e.Rotulo(pt(f.cadena[0][89]),TEXT("Dominio N"),-1,3.4,A);
        e.Rotulo(pt(f.cadena[1][127]),TEXT("Dominio C"),1,-3.,B);
    }
    if(q<2.)e.Rotulo(pt(f.cadena[0][49]),TEXT("GLUT4"),-1,3.2,Lim);
    if(corte){
        e.Dato(TEXT("Mapa    /    EMD-32760"),TEXT("3,3 Å globales"),0x76C9E5);
        e.Dato(TEXT("Nivel de la superficie"),n==0?TEXT("0,40   ·   contraste"):n==1?TEXT("0,50   ·   autores"):TEXT("0,65   ·   contraste"),M);
    }else{
        e.Dato(TEXT("Estructura humana"),TEXT("PDB   7WSM"),A);
        e.Dato(TEXT("Estado observado"),TEXT("Con inhibidor"),M);
    }
    const double cerca=s(7.6,8.9,q)*(1.-s(9.6,10.97,q));
    e.Camara(V(0.,0.,q<6.6?.34:0.),47.-23.*cerca+5.*z,-111.+41.*FMath::Sin(q*.84)+49.*cerca,12.*FMath::Sin(q*1.21)-49.*cerca);
}
static void Mioglobina(FAstraAtlas& a){
    const static FMio f;auto& e=a.E;
    const double marca=e.Frase+e.Fase;
    if(e.Frase>=16&&e.Frase<22&&AstraCompararMioglobina(e,(marca-16.)/6.))return;
    if(e.Frase>=22){
        // Una introducción breve enlaza la segunda proteína con el capítulo
        // sobre fibrina. Guardar el reloj de la lección para los subtítulos.
        const auto nf=e.Frase;const double ff=e.Fase;
        double intro=7.42+6.37*FMath::Clamp(ff,0.,1.);
        e.Frase=intro;e.Fase=intro-e.Frase;
        AstraFibrina(a);
        e.Frase=nf;e.Fase=ff;return;
    }
    const double q=marca>=16.?16.+(marca-16.)/6.:marca;
    if(!f.bien)return;
    const double apertura=s(8.43,10.8,q)*(1.-s(14.27,15.93,q));
    const double aElev=s(5.83,6.37,q)*(1.-s(7.,7.82,q));
    double angulo=-110.+22.*FMath::Sin(.8*q);
    double acercar=s(1.42,2.53,q)*(1.-s(3.59,4.03,q));
    double puente=s(3.83,4.7,q)*(1.-s(7.,8.,q));
    auto p=[&](V v){return v*.268;};
    const V iz=p(f.g[1].Last()),de=p(f.g[2].Last()),hierro=p(f.g[4][0]);
    V foco=hierro*acercar+(iz+de)*.5*puente;
    TArray<V> linea;
    const auto& c=f.g[0];
    V actual=p(c[0]);

    for(int j=0;j<c.Num();j++){
        if(j>0){
            V dif=p(c[j]-c[j-1]);double phi=.312*j+.58*FMath::Sin(j*.31);
            V suelto(.10+.72*FMath::Cos(phi),.26*FMath::Cos(.125*j),.59*FMath::Sin(phi)+.37*FMath::Sin(j*.21));
            V d=FMath::Lerp(dif.GetSafeNormal(),suelto.GetSafeNormal(),apertura).GetSafeNormal()*dif.Size();
            actual+=d;
        }
        linea.Add(actual);
    }
    V media=V::ZeroVector;for(V b:linea)media+=b;media/=linea.Num();
    for(V& b:linea)b-=media;
    Esqueleto(e,linea,.259,0x62ABC7);
    for(int i=0;i<linea.Num();i+=3)e.Bola(linea[i],V(.259),0xAADEE5,FRotator::ZeroRotator,7);
    if(puente>.04){
        for(int j=1;j<=2;j++){
            TArray<V> rama;for(V b:f.g[j])rama.Add(p(b));e.Tubo(rama,.113,j==1?0xFB7B6A:0x699EFF);
            e.Bola(rama.Last(),V(.233),j==1?(aElev>.6?0xAAAAAA:Ox):0x708BFD,FRotator::ZeroRotator,16);
        }
        e.Rotulo(iz,aElev>.5?TEXT("Glu 4   ·   protonado"):TEXT("Glu 4   ·   −"),-1,2.,Ox);
        e.Rotulo(de,TEXT("Lys 79   ·   +"),1,-2.,0x91C8FF);
        e.Dato(TEXT("Distancia entre O y N"),TEXT("2,53 Å"),M);
        e.Dato(TEXT("Cargas"),aElev>.5?TEXT("Cambio ilustrativo"):TEXT("Estado habitual"),A);
        if(aElev>.01)e.Bola(iz+V(-.148,.19,.29)*aElev,V(.119),0xFFEBDB,FRotator::ZeroRotator,10);
    }
    V fuera(4.5*apertura,1.2*apertura,-2.1*apertura);
    if(puente<.6){
        for(int j=0;j<f.g[3].Num();j++){
            V b=p(f.g[3][j])+fuera;e.Bola(b,V(.126),0xC35448,FRotator::ZeroRotator,8);
            for(int k=0;k<j;k++)if(FVector::DistSquared(f.g[3][j],f.g[3][k])<2.96)e.Tubo({b,p(f.g[3][k])+fuera},.07,0xBF5641,6);
        }
        e.Bola(hierro+fuera,V(.31),0xEFAC5A,FRotator::ZeroRotator,17);
        for(V b:f.g[5])e.Bola(p(b)+V(2.84,.4,5.2)*apertura,V(.197),Ox,FRotator::ZeroRotator,11);
        e.Rotulo(hierro+fuera,TEXT("Hierro del hemo"),1,2.47,M);
        if(q<4)e.Rotulo(p(f.g[5][1]),TEXT("Oxígeno"),-1,-2.6,Ox);
        if(q>8.39){
            e.Dato(TEXT("Lectura"),q>10.&&q<13.?TEXT("Otro estudio   ·   equino"):TEXT("Modelo de plegamiento"));
            e.Dato(TEXT("Temperatura"),TEXT("Sin escala térmica"),M);
        }else e.Dato(TEXT("Cristalografía"),TEXT("1MBO    ·    1,6 Å"),A);
    }
    if(q>13.15&&q<15.96){
        double dist=13.-6.*s(13.6,14.73,q)+4.*s(15.12,15.94,q);
        for(int k:{-1,1})for(int j=0;j<6;j++)
            e.Bola(V(k*dist+2.2*FMath::Sin(double(j)),1.+1.7*FMath::Cos(double(j)),j*1.26-3.),V(1.27,1.32,1.37),j%2?0x896289:0xAC7891,FRotator::ZeroRotator,14);
        if(q>=14.)e.Rotulo(V(dist,1.,1.),TEXT("Chaperona ilustrativa"),1,4.1,0xCAABDD);
    }
    e.Camara(foco,43.-20.*acercar-23.*puente+23.*apertura,angulo+47.*acercar-89.*puente,12.+8.*FMath::Sin(.82*q)+24.*puente);
}
}
void AstraProteina(FAstraAtlas& a){
    if(a.E.Id==TEXT("k_pliegue"))AstraQuimica::Mioglobina(a);
    else AstraQuimica::Densidad(a);
}
void AstraCorteGlut(FAstraPintor& p,double iz,double t,double an,double b){
    auto& a=p.A;if(a.Cap().Id!=TEXT("k_glut")||!a.TexturaRM.IsValid()||a.E.Frase<2||a.E.Frase>6)return;
    double w=FMath::Min(.34*an,b-t-(a.VistaLimpia?205.:260.)),x=iz+34.,y=t+(a.VistaLimpia?124.:78.);
    p.Caja(x-8,y-36,w+16,w+81,0x0A1B28,.97f);
    p.Txt(x,y-30,TEXT("CORTE    /    EMD-32760"),11,p.Menta,true,w);
    p.Imagen(a.PincelRM,x,y,w,w,1.);
    double barra=w*20./111.;
    p.Caja(x+18,y+w-21.,barra,3,p.Blanco);p.Txt(x+28+barra,y+w-31,TEXT("2 nm"),11,p.Blanco,true,93);
    p.Txt(x+8,y+w+10,TEXT("Señal reconstruida    ·    plano ")+FString::FromInt(1+FCString::Atoi(*a.LeyendaRM))+TEXT(" de 61"),11,p.Gris,true,w-15.);
    if(!a.VistaLimpia){
        p.Boton(x,y+w+49.,w*.42,34,TEXT("Seguir guion"),TEXT("rm_auto"),a.CorteRM<0,10);
        p.Boton(x+w*.45,y+w+49.,w*.55,34,TEXT("Mostrar plano"),TEXT("rm_mascara"),a.MascaraRM,10);
        p.Caja(x,y+w+99.,w,3,p.Linea);
        p.Caja(x+w*FCString::Atoi(*a.LeyendaRM)/60.-3,y+w+93.,6,16,p.Menta);
        p.Hit(x,y+w+86.,w,29.,TEXT("rm_nivel"));
    }
}
