#include "AstraArbol.h"
#include "AstraPantalla.h"
#include "AstraLampara.h"
#include "AstraTaller.h"

// Coordenadas I,J,K absolutas base cero de la serie s0667. Las guías siguen
// distancias sobre cada rama. Una rama puede avanzar a un K mayor que su origen.
namespace AstraArbol {
using P=FAstraPintor;
using A=FAstraAtlas;
using V=FVector;
using V2=FVector2D;
constexpr int NV=10496, NF=20988, N=756, H=295, NK=99;
constexpr double MM=1.5;
static V Mundo(V ijk){return {(147.-ijk.X)*MM,(ijk.Y-147.)*MM,(ijk.Z-226.5)*MM};}
static V Celda(V v){return {147.-v.X/MM,147.+v.Y/MM,226.5+v.Z/MM};}
static const TCHAR* Nombre(int r){
    static const TCHAR* nombres[]={TEXT("Punto libre"),TEXT("Tráquea"),TEXT("Principal derecho"),TEXT("Principal izquierdo"),
        TEXT("Al lóbulo superior derecho"),TEXT("Bronquio intermedio"),TEXT("Al lóbulo medio derecho"),
        TEXT("Al lóbulo inferior derecho"),TEXT("Al lóbulo superior izquierdo"),TEXT("Al lóbulo inferior izquierdo")};
    return nombres[FMath::Clamp(r,0,9)];
}
struct FGuia {int Padre=0;TArray<V> Puntos;TArray<double> Dist;};
struct FZona {
    double X=0,Y=0,W=0,Ht=0;
    V2 Centro()const{return {X+.5*W,Y+.5*Ht};}
};
struct FVertice {float X,Y,Z,Luz;uint8 R;};
static const FColor Turquesa(76,217,207);
static const FColor Ambar(255,183,102);
}
struct FAstraArbol {
    TArray<uint8> Archivo,Ensayo;
    bool Region(int i,int j,int k)const{
        if(!Prueba)return Mascara(i,j,k)!=0;
        if(i<90||i>=205||j<100||j>=201||k<318||k>424)return false;
        return (Ensayo[((k-318)*101+(j-100))*115+i-90]&(1<<Umbral))!=0;
    }
    TArray<int16> Cortes;
    TArray<FVector> Puntos,Normales;
    TArray<uint8> Regiones;
    TArray<int32> Caras;
    TArray<AstraArbol::FVertice> Vertices;
    TArray<FColor> Pix;
    TArray<float> Prof;
    TArray<FColor> TC;
    FAstraLampara Modelo,Plano;
    TArray<FString> Pulmon;
    AstraArbol::FGuia Ramas[10];
    AstraArbol::FZona Vista,Axial;
    int I=151,J=154,K=390,Rama=1,Umbral=1;
    double Giro=0.,Amplitud=0.,Camino=.0,CentroI=147.,CentroJ=147.,Span=295.;
    bool Ok=false,Guias=false,Color=false,Prueba=false,Tejido=true;
    double C=1.,S=0.,Esc=1.,Z0=0.;
    TMap<FString,FVector2D> Centros,Dim;
    FVector2D Punto,CentroMalla;
    int Anterior=-1,AnteriorColor=-1,AnteriorRama=-1;
    double GiroPrev=360.,ZoomPrev=-1.;
    bool ContextoPrev=false;
    int Mascara(int i,int j,int k)const{
        if(i<100||i>=186||j<114||j>=197||k<326||k>424||Archivo.Num()!=1087222)return 0;
        return Archivo[380560+((k-326)*83+(j-114))*86+i-100];
    }
    int Valor(int i,int j,int k)const{return Cortes[((k-326)*295+j)*295+i];}
    void Posicion(FVector v){
        I=FMath::Clamp(FMath::RoundToInt32(v.X),0,294);
        J=FMath::Clamp(FMath::RoundToInt32(v.Y),0,294);
        K=FMath::Clamp(FMath::RoundToInt32(v.Z),326,424);
    }
    void Hito(int k){I=150;J=144;K=k;Rama=0;Amplitud=1.;CentroI=150.;CentroJ=144.;}
    void Seguir(int r,double f){
        const auto& G=Ramas[r];Rama=r;Camino=FMath::Clamp(f,0.,1.);
        const double d=Camino*G.Dist.Last();
        int n=1;while(n+1<G.Dist.Num()&&G.Dist[n]<d)++n;
        Posicion(FMath::Lerp(G.Puntos[n-1],G.Puntos[n],(d-G.Dist[n-1])/FMath::Max(.00001,G.Dist[n]-G.Dist[n-1])));
    }
    void Nivel(int k,bool seguir){
        K=FMath::Clamp(k,326,424);if(!seguir){Rama=0;return;}
        int mejor=0;double menor=1e6;
        const auto& G=Ramas[1];Rama=1;
        for(int j=0;j<G.Puntos.Num();j++){
            double d=FMath::Abs(G.Puntos[j].Z-K);if(d<menor){menor=d;mejor=j;}
        }
        Camino=G.Dist[mejor]/G.Dist.Last();Posicion(G.Puntos[mejor]);K=FMath::Clamp(k,326,424);
    }
    FVector Proyectar(FVector v)const{return {378.+(v.X*C-v.Y*S)*Esc,378.-(v.Z-Z0)*Esc,v.X*S+v.Y*C};}
    FVector2D EnModelo(FVector v)const{
        auto q=Proyectar(v);return {Vista.X+Vista.W*q.X/756.,Vista.Y+Vista.Ht*q.Y/756.};
    }
    FVector2D EnCorte(double i,double j)const{
        return Axial.Centro()+FVector2D((CentroI-i)*Axial.W/Span,(CentroJ-j)*Axial.Ht/Span);
    }
    void Marca(const FString& s,FVector2D c,FVector2D lado=FVector2D::ZeroVector){
        Centros.Add(TEXT("arbol.")+s,c);Dim.Add(TEXT("arbol.")+s,lado);
    }
};
namespace AstraArbol {
using B=FAstraArbol;
static bool Cargar(A& a,B& d){
    using namespace AstraDatos;
    if(!FFileHelper::LoadFileToArray(d.Archivo,*Ruta(TEXT("TC/aire0667.astra")))||d.Archivo.Num()!=1087222)return false;
    const uint8* p=d.Archivo.GetData();
    if(FMemory::Memcmp(p,"AIRE0667",8))return false;
    auto* h=reinterpret_cast<const int32*>(p);
    if(h[2]!=1||h[3]!=1069547520||h[4]!=NV||h[5]!=NF||h[6]!=9||h[7]!=212||
        h[8]!=100||h[9]!=114||h[10]!=326||h[11]!=86||h[12]!=83||h[13]!=NK||h[14]!=-700||h[15]!=1)return false;
    auto vv=[&](int ini,int i){const auto* x=reinterpret_cast<const float*>(p+ini+i*12);return V(x[0],x[1],x[2]);};
    for(int i=0;i<NV;i++){
        V q=vv(64,i);if(q.ContainsNaN()||q.GetAbsMax()>500.)return false;
        d.Puntos.Add(q);V n=Celda(q);
        int m=0;
        for(int j=0;j<8&&m==0;j++)m=d.Mascara(FMath::FloorToInt32(n.X)+(j&1),FMath::FloorToInt32(n.Y)+((j>>1)&1),FMath::FloorToInt32(n.Z)+((j>>2)&1));
        d.Regiones.Add(uint8(m));
    }
    d.Normales.AddZeroed(NV);
    d.Caras.Append(reinterpret_cast<const int32*>(p+126016),NF*3);
    for(int j=0;j<NF*3;j+=3){
        int z=d.Caras[j],x=d.Caras[j+1],y=d.Caras[j+2];
        if(!d.Puntos.IsValidIndex(z)||!d.Puntos.IsValidIndex(x)||!d.Puntos.IsValidIndex(y))return false;
        V n=(d.Puntos[x]-d.Puntos[z])^(d.Puntos[y]-d.Puntos[z]);
        d.Normales[z]+=n;d.Normales[x]+=n;d.Normales[y]+=n;
    }
    for(V& n:d.Normales)n.Normalize();
    auto* ruta=reinterpret_cast<const uint32*>(p+377872);
    for(int i=1;i<=9;i++,ruta+=4){
        if(ruta[0]!=uint32(i)||ruta[1]>=uint32(i)||ruta[2]>=212||ruta[3]<2||ruta[3]>212-ruta[2])return false;
        auto& g=d.Ramas[i];g.Padre=ruta[1];
        double s=0;
        for(uint32 n=0;n<ruta[3];n++){
            V q=vv(378016,ruta[2]+n);
            if(q.ContainsNaN()||q.GetAbsMax()>450.)return false;
            if(n)s+=(q-g.Puntos.Last()).Size()*MM;
            g.Dist.Add(s);g.Puntos.Add(q);
        }
        if(s<1.)return false;
    }
    if(!FFileHelper::LoadFileToArray(d.Ensayo,*Ruta(TEXT("TC/umb0667.astra")))||d.Ensayo.Num()!=107*101*115)return false;
    if(!a.TC.Abrir())return false;
    for(auto& o:a.TC.Lista)if(o.Caso==TEXT("s0667")&&o.Id.StartsWith(TEXT("lung_"))&&a.TC.Busca(o.Id))d.Pulmon.Add(o.Id);
    if(d.Pulmon.Num()!=5)return false;
    TArray<uint8> copia;
    const TArray<uint8>* bytes=&a.TC.Voxel;
    if(a.TC.CasoActivo!=TEXT("s0667")){
        if(!FFileHelper::LoadFileToArray(copia,*Ruta(TEXT("TC/s0667.vox"))))return false;
        bytes=&copia;
    }
    if(bytes->Num()!=295*295*454*3)return false;
    const int16* dat=reinterpret_cast<const int16*>(bytes->GetData());
    d.Cortes.SetNumUninitialized(NK*H*H);
    for(int i=0;i<H;i++)for(int j=0;j<H;j++){
        const int16* serie=dat+(i*295+j)*454+326;
        for(int k=0;k<NK;k++)d.Cortes[(k*H+j)*H+i]=serie[k];
    }
    if(d.Valor(150,144,371)!=-727||d.Valor(150,144,370)!=-306)return false;
    d.Nivel(390,true);return true;
}
void Abrir(A& a){
    if(!a.Arbol){
        a.Arbol=MakeShared<B>();a.Arbol->Ok=Cargar(a,*a.Arbol);
    }
    auto& d=*a.Arbol;
    if(!d.Ok)return;
    d.Nivel(390,true);d.Giro=0;d.Amplitud=0;d.Color=false;d.Guias=false;d.Prueba=false;d.Tejido=true;d.Umbral=1;
}
bool Validar(const A& a,int altura,int hu){
    const auto& s=a.Arbol;
    if(!s||!s->Ok||!s->Modelo.Recurso.IsValid()||!s->Plano.Recurso.IsValid())return false;
    if(altura)return s->K==altura&&s->Valor(s->I,s->J,s->K)==hu;
    if(s->Mascara(150,144,370)!=0||s->Mascara(150,144,371)==0)return false;
    for(int i=1;i<=9;i++){
        for(V v:s->Ramas[i].Puntos)if(!s->Mascara(FMath::RoundToInt32(v.X),FMath::RoundToInt32(v.Y),FMath::RoundToInt32(v.Z)))return false;
    }
    return true;
}

// Se calcula cada superficie sobre un búfer de profundidad distinto.
// El parénquima sirve de referencia espacial sin ocluir la luz respiratoria.
static void Malla(B& d,const TArray<V>& v,const TArray<V>& n,const TArray<int32>& car,bool pulmon,int lob=0){
    const float t=float(d.S),c=float(d.C);
    d.Vertices.SetNumUninitialized(v.Num());
    const int nr=d.Rama;
    for(int i=0;i<v.Num();++i){
        auto u=d.Proyectar(v[i]);V l=n[i];
        const float lx=float(l.X*c-l.Y*t),ly=float(l.X*t+l.Y*c),lz=float(l.Z);
        float lambert=FMath::Max(0.f,-.46f*lx+.61f*ly+.64f*lz);
        float lateral=1.f-FMath::Min(1.f,FMath::Abs(ly));
        float luz=.37f+.59f*lambert+.22f*lateral*lateral;
        if(pulmon)luz=.38f+.38f*FMath::Abs(.62f*ly-.36f*lx+.49f*lz)+.38f*lateral*lateral;
        d.Vertices[i]={float(u.X),float(u.Y),float(u.Z),luz,uint8(pulmon?0:d.Regiones[i])};
    }
    for(int l=0;l<car.Num();l+=3){
        auto& a=d.Vertices[car[l]];auto& b=d.Vertices[car[l+1]];auto& g=d.Vertices[car[l+2]];
        const float u=b.X-a.X,vv=b.Y-a.Y,p=g.X-a.X,q=g.Y-a.Y;
        const float det=u*q-p*vv;
        if(FMath::Abs(det)<.0001f)continue;
        const int iz=FMath::Max(0,FMath::FloorToInt32(FMath::Min3(a.X,b.X,g.X)));
        const int fin=FMath::Min(N-1,FMath::CeilToInt32(FMath::Max3(a.X,b.X,g.X)));
        const int ab=FMath::Max(0,FMath::FloorToInt32(FMath::Min3(a.Y,b.Y,g.Y)));
        const int ar=FMath::Min(N-1,FMath::CeilToInt32(FMath::Max3(a.Y,b.Y,g.Y)));
        if(iz>fin||ab>ar)continue;
        const bool elegida=nr>0&&(a.R==nr||b.R==nr||g.R==nr);
        float r=elegida?252.f:84.f,verde=elegida?185.f:216.f,az=elegida?112.f:204.f;
        if(pulmon){
            r=41.f+float(lob%3)*3;verde=79.f+float(lob%3)*7;az=100.f+float(lob%3)*6;
        }
        const float factor=1.f/det;
        for(int y=ab;y<=ar;y++){
            const float dy=y+.5f-a.Y;
            for(int x=iz;x<=fin;x++){
                const float dx=x+.5f-a.X;
                const float b1=(dx*q-dy*p)*factor,b2=(dy*u-dx*vv)*factor,b0=1.f-b1-b2;
                if(FMath::Min3(b0,b1,b2)<-.00002f)continue;
                int idx=y*N+x;
                const float z=a.Z*b0+b.Z*b1+g.Z*b2;
                if(z<=d.Prof[idx])continue;
                d.Prof[idx]=z;
                const float luz=FMath::Clamp(a.Luz*b0+b.Luz*b1+g.Luz*b2,.1f,1.08f);
                d.Pix[idx]=FColor(uint8(FMath::Min(255.f,r*luz+4)),uint8(FMath::Min(255.f,verde*luz+4)),uint8(FMath::Min(255.f,az*luz+6)),255);
            }
        }
    }
}
static void PrepararModelo(A& a,B& d){
    if(d.GiroPrev==d.Giro&&d.AnteriorRama==d.Rama&&d.Amplitud==d.ZoomPrev&&d.ContextoPrev==d.Tejido)return;
    d.GiroPrev=d.Giro;d.ZoomPrev=d.Amplitud;d.AnteriorRama=d.Rama;d.ContextoPrev=d.Tejido;
    FMath::SinCos(&d.S,&d.C,FMath::DegreesToRadians(d.Giro));
    d.Esc=2.08+2.16*d.Amplitud;d.Z0=174.+48.*d.Amplitud;
    d.Pix.Init(FColor(8,19,29,255),N*N);d.Prof.Init(-1e5f,N*N);
    if(d.Tejido){
        int lob=0;
        for(auto& k:d.Pulmon){
            auto* s=a.TC.Busca(k);if(s)Malla(d,s->V,s->N,s->I,true,lob++);
        }
        d.Prof.Init(-1e5f,N*N);
    }
    Malla(d,d.Puntos,d.Normales,d.Caras,false);
    d.Modelo.Subir(d.Pix.GetData(),N,N);
}
static void PrepararTC(B& d){
    const int llave=d.Prueba?2+d.Umbral:int(d.Color);
    if(d.Anterior==d.K&&d.AnteriorColor==llave)return;
    d.Anterior=d.K;d.AnteriorColor=llave;
    d.TC.SetNumUninitialized(H*H);
    for(int j=0;j<295;j++)for(int i=0;i<295;i++){
        const int idx=(294-j)*295+294-i;
        int u=FMath::Clamp(FMath::RoundToInt32((d.Valor(i,j,d.K)+1120)*255./1400.),0,255);
        FColor c(u,u,u,255);
        if((d.Prueba||d.Color)&&d.Region(i,j,d.K)){
            int border=0;
            for(int k:{-1,1})if(!d.Region(i+k,j,d.K)||!d.Region(i,j+k,d.K))border=1;
            if(d.Prueba&&d.Umbral==3&&!d.Mascara(i,j,d.K))c=border?Ambar:FColor(147+u/2,72+u/3,38+u/4,255);
            else c=border?FColor(105,229,213):FColor(u/3+6,u/2+86,u/2+86,255);
        }
        d.TC[idx]=c;
    }
    d.Plano.Subir(d.TC.GetData(),H,H,false);
}
bool Orden(A& a,const FString& codigo,double f){
    if(a.Panel!=TEXT("lupa_arbol")||!codigo.StartsWith(TEXT("arbol."))||!a.Arbol||!a.Arbol->Ok)return false;
    B& d=*a.Arbol;const FString q=codigo.Mid(6);
    if(q==TEXT("giro"))d.Giro=f*360.-180.;
    else if(q==TEXT("detalle"))d.Amplitud=FMath::Clamp(f,0.,1.);
    else if(q==TEXT("cerca")){
        d.Amplitud=d.Amplitud>.5?0.:1.;
        if(d.Amplitud>0.){
            d.CentroI=FMath::Clamp(double(d.I),21.,273.);d.CentroJ=FMath::Clamp(double(d.J),21.,273.);
        }
    }
    else if(q==TEXT("k"))d.Nivel(424-FMath::RoundToInt32(98.*f),a.Taller.IsValid()&&d.Rama==1);
    else if(q==TEXT("baja")||q==TEXT("sube"))d.Nivel(d.K+(q==TEXT("baja")?-1:1),false);
    else if(q==TEXT("guias"))d.Guias=!d.Guias;
    else if(q==TEXT("mascara"))d.Color=!d.Color;
    else if(q==TEXT("entorno"))d.Tejido=!d.Tejido;
    else if(q==TEXT("volver"))Abrir(a);
    else if(q==TEXT("pruebas")){
        d.Prueba=!d.Prueba;
        if(d.Prueba){d.Hito(370);d.Amplitud=.55;d.Umbral=1;}
    }
    else if(q==TEXT("371")||q==TEXT("370")){d.Prueba=false;d.Hito(FCString::Atoi(*q));}
    else if(q==TEXT("derecha")){d.Hito(370);d.I=153;}
    else if(q==TEXT("izquierda")){d.Hito(370);d.I=147;}
    else if(q==TEXT("paso")&&d.Rama)d.Seguir(d.Rama,f);
    else if(q.Len()==2&&q[0]=='r'&&q[1]>='1'&&q[1]<='9'){
        d.Seguir(q[1]-'0',.73);d.Amplitud=.72;d.Prueba=false;
    }else if(q.Len()==2&&q[0]=='u'&&q[1]>='0'&&q[1]<='3')d.Umbral=q[1]-'0';
    else if(q==TEXT("aire")){a.Explorar(TEXT("lupa_aire"),.5);return true;}
    return true;
}
bool Mover(A& a,const FString& codigo,V2 cursor,V2 delta){
    if(a.Panel!=TEXT("lupa_arbol")||!a.Arbol||!a.Arbol->Ok)return false;
    auto& d=*a.Arbol;
    if(codigo==TEXT("arbol.axial")){
        const V2 uv=cursor-d.Axial.Centro();
        d.I=FMath::Clamp(FMath::RoundToInt32(d.CentroI-uv.X*d.Span/d.Axial.W),0,294);
        d.J=FMath::Clamp(FMath::RoundToInt32(d.CentroJ-uv.Y*d.Span/d.Axial.Ht),0,294);
        d.Rama=0;return true;
    }
    if(codigo==TEXT("arbol.modelo")){
        d.Giro=FMath::UnwindDegrees(d.Giro+.47*delta.X);return true;
    }
    return false;
}
bool Foco(P& p,const FString& s,V2& centro,V2& lado){
    if(!p.A.Arbol)return false;
    auto& d=*p.A.Arbol;
    const auto* c=d.Centros.Find(s);if(!c)return false;
    centro=*c;lado=d.Dim.FindRef(s);return true;
}

static void Barra(P& p,double x,double y,double w,double fr,const FString& codigo,uint32 tono){
    const double m=x+FMath::Clamp(fr,0.,1.)*w;
    p.Caja(x,y+13,w,4,p.Linea);p.Caja(x,y+13,m-x,4,tono);
    p.Caja(m-4.,y+5,8,20,tono);p.Hit(x,y,w,31,TEXT("arbol.")+codigo);
}
static void Cruz(P& p,V2 pt,uint32 color){
    for(int l:{-1,1}){
        for(int q=0;q<2;q++){
            double r=q?1.8:4.2;const uint32 tinta=q?color:0x06202D;
            p.Linea2(pt.X+l*5.,pt.Y,pt.X+l*18.,pt.Y,tinta,r);
            p.Linea2(pt.X,pt.Y+l*5.,pt.X,pt.Y+l*18.,tinta,r);
        }
    }
}
static void Vistas(P& p,B& d,double x,double y,double w,double h,double r){
    FZona& m=d.Vista;FZona& c=d.Axial;
    const double tam=FMath::Min(w-20.,h-61.);
    m={x+.5*(w-tam),y+46.+.5*(h-53.-tam),tam,tam};
    c={r+.5*(w-tam),m.Y,tam,tam};
    if(!d.Prueba)PrepararModelo(p.A,d);
    PrepararTC(d);
    if(!d.Prueba){
        p.Txt(x+17,y+13,TEXT("01    /    ESPACIO INTERIOR DE LA VÍA AÉREA"),11,p.Menta,true,w-149.);
        p.Txt(x+w-132,y+12,FString::Printf(TEXT("Giro   %.0f°"),d.Giro),12,p.Gris,true,115.,2);
        p.Imagen(d.Modelo.Brocha,m.X,m.Y,tam,tam,1.);
        p.Hit(m.X,m.Y,tam,tam,TEXT("arbol.modelo"));
        const double z=d.EnModelo(Mundo(V(150,144,d.K))).Y;
        p.L.PushClip(FSlateClippingZone(p.Geo(m.X,m.Y,tam,tam)));
        if(d.Guias){
            for(int n=1;n<=9;n++){
                const auto& t=d.Ramas[n];
                const uint32 tt=d.Rama==n?p.Oro:p.Blanco;
                for(int j=1;j<t.Puntos.Num();j++){
                    auto p0=d.EnModelo(Mundo(t.Puntos[j-1])),p1=d.EnModelo(Mundo(t.Puntos[j]));
                    p.Linea2(p0.X,p0.Y,p1.X,p1.Y,0x03242B,4.4,.79f);
                    p.Linea2(p0.X,p0.Y,p1.X,p1.Y,tt,d.Rama==n?3.:1.7);
                }
            }
        }
        p.Caja(m.X+5,z-2.,tam-10,4.,0x04131D,.73f);
        p.Linea2(m.X+5,z,m.X+tam-5,z,p.Oro,1.7);
        d.CentroMalla=d.EnModelo(Mundo(V(d.I,d.J,d.K)));Cruz(p,d.CentroMalla,p.Oro);
        p.Caja(m.X+6,z-26,68,26,0x06131E,.94f);
        p.Txt(m.X+11,z-23,FString::Printf(TEXT("k   %d"),d.K),11,p.Oro,true,52);
        p.L.PopClip();
        double esc=50*d.Esc*tam/N;
        p.Caja(m.X+10,m.Y+tam-43,esc+21,39,0x07121C,.83f);
        p.Txt(m.X+18,m.Y+tam-42,TEXT("5 cm"),10,p.Blanco,true);
        p.Caja(m.X+18,m.Y+tam-18,esc,1.6,p.Blanco);
        for(int i=0;i<=5;i++)p.Caja(m.X+18+esc*i/5.,m.Y+tam-21.,1.4,8,p.Blanco);
        p.Txt(m.X+tam-221,m.Y+tam-30,d.Tejido?TEXT("Lóbulos de la misma TC"):TEXT("Luz aislada"),10,p.Gris,false,211,2);
        d.Marca(TEXT("modelo"),m.Centro(),V2(tam-5,tam-5));
    }else{
        const double a=x+23,an=w-46;
        p.Txt(a,y+18,TEXT("01    /    EXPERIMENTO DE SEGMENTACIÓN"),11,p.Menta,true,an);
        p.Txt(a,y+51,TEXT("¿Qué cambia al mover el límite?"),19,p.Blanco,true,an);
        p.Parrafo(a,y+95,an,TEXT("Mismo estudio, misma semilla y mismo filtro de forma. Cambia la atenuación máxima aceptada."),13,p.Gris,3);
        static const int u[]={-760,-700,-668,-667};
        static const int n[]={13302,14170,14566,287262};
        const double y1=y+164,alto=(h-306.)/4.;
        p.Txt(a,y1-12,TEXT("LÍMITE"),10,p.Tenue,true);
        p.Txt(a+124,y1-12,TEXT("VÓXELES CONECTADOS EN 3D"),10,p.Tenue,true,an-126.);
        for(int j=0;j<4;j++){
            const double t=y1+16+j*alto;
            p.Boton(a,t,104,39,FString::Printf(TEXT("%d UH"),u[j]),TEXT("arbol.u")+FString::FromInt(j),j==d.Umbral,12);
            p.Caja(a+124,t+15,an-221.,10,0x162E40);
            p.Caja(a+124,t+15,(an-221.)*n[j]/n[3],10,j==3?p.Oro:p.Menta);
            p.Txt(a+an-91,t+9,FString::FromInt(n[j]),13,p.Blanco,true,88.,2);
        }
        p.Caja(a,y+h-115,an,1,p.Linea);
        const bool fuga=d.Umbral==3;
        p.Txt(a,y+h-101,fuga?TEXT("El color se extiende hacia el pulmón"):TEXT("Revisá la selección sobre el corte"),14,fuga?p.Oro:p.Menta,true,an);
        p.Parrafo(a,y+h-69,an,fuga?TEXT("En naranja se ven los puntos añadidos respecto a −700 UH. La selección llega al borde del recorte."):TEXT("Los recuentos abarcan todo el recorte de 107 cortes. Para ver la fuga probá −667 UH."),12,p.Gris,3);
    }
    p.Txt(r+17,y+13,TEXT("02    /    CORTE AXIAL DE TÓRAX"),11,p.Menta,true,w-220.);
    p.Txt(r+w-199,y+12,FString::Printf(TEXT("Corte   %d    /    1,5 mm"),d.K),12,p.Oro,true,182.,2);
    d.Marca(TEXT("nivel"),{r+w-113.,y+22.},V2(193,36));
    d.Span=d.Prueba?155.:295.-252.*FMath::SmoothStep(.0,1.,d.Amplitud);
    if(d.Prueba){d.CentroI=147.;d.CentroJ=150.;}
    else if(d.Amplitud==0.)d.CentroI=d.CentroJ=147.;
    else if(d.Rama>0||d.Amplitud<1.){
        const double s=d.Amplitud;
        d.CentroI=147.+s*(150.-147.);d.CentroJ=147.+s*(144.-147.);
    }
    const double k=tam/d.Span;
    p.Imagen(d.Plano.Brocha,c.X,c.Y,tam,tam,1.,295./d.Span,V2((d.CentroI-147.)*k,(d.CentroJ-147.)*k));
    p.Hit(c.X,c.Y,tam,tam,TEXT("arbol.axial"));
    p.L.PushClip(FSlateClippingZone(p.Geo(c.X,c.Y,tam,tam)));
    d.Punto=d.EnCorte(d.I,d.J);Cruz(p,d.Punto,p.Oro);d.Marca(TEXT("punto"),d.Punto);
    p.L.PopClip();
    for(int i=0;i<2;i++){
        double pos=i?c.X+tam-47:c.X+10;
        p.Caja(pos,c.Y+10,37,35,0x06131E,.9f);
        p.Txt(pos+2,c.Y+15,i?TEXT("I"):TEXT("D"),14,p.Blanco,true,33,1);
        if(!i)d.Marca(TEXT("D"),{pos+18.,c.Y+28},V2(46,41));
    }
    int cm=d.Span>93.?5:1;
    double escala=cm*10./MM*k;
    p.Caja(c.X+10,c.Y+tam-46,escala+23,39,0x06131E,.90f);
    p.Txt(c.X+18,c.Y+tam-44,FString::FromInt(cm)+TEXT(" cm"),10,p.Blanco,true);
    p.Caja(c.X+19,c.Y+tam-22,escala,1.6,p.Blanco);
    for(int i=0;i<=5;i++)p.Caja(c.X+19+escala*i/5.,c.Y+tam-25,1.5,8,p.Blanco);
    const double nx=c.X+tam-189;
    p.Caja(nx,c.Y+tam-72,180,65,0x051520,.94f);
    p.Txt(nx+12,c.Y+tam-66,FString::Printf(TEXT("i %d     j %d     k %d"),d.I,d.J,d.K),10.5,p.Gris,true,156);
    p.Txt(nx+12,c.Y+tam-44,FString::Printf(TEXT("%d UH"),d.Valor(d.I,d.J,d.K)),16,p.Oro,true,155);
    d.Marca(TEXT("lectura"),{nx+90,c.Y+tam-39},V2(186.,70.));
}

void Mostrar(P& p){
    auto& a=p.A;
    if(!a.Arbol)Abrir(a);
    auto& d=*a.Arbol;d.Centros.Reset();d.Dim.Reset();
    const double W=p.W,alto=p.H;
    p.Caja(0,65,W,alto-65,0x08131D);
    p.Txt(29,80,TEXT("PULMÓN    /    TOMOGRAFÍA    /    s0667"),10,p.Menta,true,451.);
    p.Txt(28,99,TEXT("La carina en dos cortes"),21,p.Blanco,true,487.);
    p.Boton(W-155,88,127,40,TEXT("Cerrar   ×"),TEXT("atras"));
    if(!d.Ok){
        p.Parrafo(29,184,W-80,TEXT("Faltan las guías o la serie s0667. Revisá los archivos de la tomografía."),17,p.Rojo);
        return;
    }
    p.Boton(W-922,88,143,40,TEXT("Corte 371"),TEXT("arbol.371"),d.K==371&&!d.Prueba,12);
    p.Boton(W-771,88,143,40,TEXT("Corte 370"),TEXT("arbol.370"),d.K==370&&!d.Prueba,12);
    p.Boton(W-620,88,257,40,d.Prueba?TEXT("Volver a la superficie"):TEXT("Probar otros umbrales"),TEXT("arbol.pruebas"),d.Prueba,12,p.Oro);
    p.Boton(W-353,88,187,40,TEXT("Vista inicial"),TEXT("arbol.volver"),false,12);
    const double y=153.,h=alto-315.,x=311.,w=(W-x-45.)*.5,r=x+w+17.;
    p.Caja(24,y,270,h,0x102130);
    p.Caja(x,y,w,h,0x0C1A26);p.Caja(r,y,w,h,0x0C1A26);
    p.Txt(41,y+14,TEXT("RECORRIDO DEL AIRE"),11,p.Menta,true);
    const int orden[]={1,2,4,5,6,7,3,8,9};
    double intervalo=FMath::Clamp((h-221.)/9.,38.,59.);
    double base=y+49;
    for(int i=0;i<9;i++){
        const int n=orden[i];const auto& t=d.Ramas[n];
        int nivel=0;for(int j=t.Padre;j;j=d.Ramas[j].Padre)nivel++;
        double xx=39+8*nivel,yy=base+i*intervalo;
        if(nivel){p.Caja(xx-6.,yy-5.,1,intervalo,p.Linea);p.Caja(xx-6.,yy+intervalo*.37,6,1,p.Tenue);}
        const bool foco=d.Rama==n;
        p.Boton(xx,yy,279-xx,intervalo-5,Nombre(n),TEXT("arbol.r")+FString::FromInt(n),foco,nivel>1?10.4:11);
    }
    base+=9*intervalo+12;
    p.Caja(40,base,236,1,p.Linea);
    if(d.Rama){
        const auto& t=d.Ramas[d.Rama];
        p.Txt(42,base+16,TEXT("SOBRE LA GUÍA"),10,p.Tenue,true);
        auto dist=FString::Printf(TEXT("%.1f mm"),d.Camino*t.Dist.Last()).Replace(TEXT("."),TEXT(","));
        p.Txt(165,base+11,dist,13,p.Oro,true,111,2);
        Barra(p,45,base+40,228,d.Camino,TEXT("paso"),p.Oro);
        p.Parrafo(42,base+82,233,d.Rama==6?TEXT("El extremo se apoya en el lóbulo medio en solo dos cortes."):TEXT("Mové la marca para seguir la rama. El final de la guía es el límite del modelo."),11.5,p.Gris,4);
    }else{
        int r0=d.Mascara(d.I,d.J,d.K);
        p.Txt(42,base+12,d.Prueba?TEXT("VÓXEL SEÑALADO"):TEXT("GUÍA MÁS CERCANA"),10,p.Tenue,true,229);
        p.Txt(42,base+39,d.Prueba?(d.Region(d.I,d.J,d.K)?TEXT("Incluido"):TEXT("Fuera de la región")):r0?Nombre(r0):TEXT("Fuera de la luz marcada"),12,p.Oro,true,230.);
        p.Parrafo(42,base+74,231,d.Prueba?TEXT("El modelo principal usa −700 UH. Acá comparamos otras tres selecciones."):TEXT("La proximidad a una guía ayuda a orientarte. El color es una interpretación de la imagen."),11.5,p.Gris,4);
    }
    Vistas(p,d,x,y,w,h,r);
    const double yy=alto-147;
    p.Boton(24,yy,270,38,TEXT("Medir presión y flujo   ›"),TEXT("arbol.aire"),false,12,p.Menta);
    d.Marca(TEXT("aire"),{159.,yy+18.},V2(277.,46.));
    if(!d.Prueba){
        double z=(w-19.)/3.;
        p.Boton(x,yy,z,38,TEXT("Lóbulos"),TEXT("arbol.entorno"),d.Tejido,11);
        p.Boton(x+z+9,yy,z,38,TEXT("Guías"),TEXT("arbol.guias"),d.Guias,11);
        p.Boton(x+2*z+18,yy,z,38,d.Amplitud>.5?TEXT("Alejar"):TEXT("Acercar"),TEXT("arbol.cerca"),d.Amplitud>.5,11);
        p.Boton(r,yy,125,38,TEXT("Máscara"),TEXT("arbol.mascara"),d.Color,11);
        d.Marca(TEXT("mascara"),{r+62.,yy+19.},V2(133,45));
    }else{
        p.Parrafo(x+9,yy,w-20,TEXT("Las cuatro selecciones se calcularon sobre la misma TC. El límite elegido en este ejemplo depende de la serie."),12,p.Gris,2);
        p.Txt(r+4,yy+9,TEXT("Cortes"),12,p.Menta,true,110.);
    }
    p.Boton(r+135,yy,47,38,TEXT("‹"),TEXT("arbol.sube"),false,16);
    Barra(p,r+197,yy+4,w-260,(424.-d.K)/98.,TEXT("k"),p.Oro);
    p.Boton(r+w-48,yy,48,38,TEXT("›"),TEXT("arbol.baja"),false,16);
    p.Txt(27,alto-88,TEXT("Arrastrá el modelo para girar. Tocá la imagen para leer un punto. La rueda cambia de corte."),12,p.Blanco,true,W*.55);
    p.Txt(W*.57,alto-88,TEXT("Escala de Hounsfield    /    Aire ≈ −1000 UH     ·     Agua ≈ 0 UH"),12,p.Gris,false,W*.43-30.,2);
    p.Caja(24,alto-53,W-52,1,p.Linea);
    p.Txt(27,alto-39,TEXT("Wasserthal y col.     /     TotalSegmentator 2.0.1     /     s0667     /     CC BY 4.0     ·     Superficie y guías de Anatomy Astra"),10,p.Tenue,false,W*.60);
    p.Txt(W*.64,alto-39,TEXT("Índices desde 0    ·    Región de interés    ·    Vóxel de 1,5 mm por lado"),10,p.Tenue,false,W*.36-31.,2);
}
}

