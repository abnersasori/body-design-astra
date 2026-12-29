#include "AstraMicroscopio.h"
#include "AstraDibujo.h"
#include "AstraPantalla.h"
#include "AstraVolumen.h"
#include "Engine/Texture2D.h"
#include "Misc/Compression.h"
#include "Serialization/MemoryReader.h"
#include "HAL/FileManager.h"
#include "RHI.h"
#include "Misc/CommandLine.h"

namespace MicroAstra {
constexpr uint32 Tinta=0x06121C,Hoja=0x0E1F2D,Gris=0xACC3D4,Blanco=0xF0FAFC,Acua=0x75DEC8,Ambar=0xFFAF54,Azul=0x86B9DF;
constexpr double Paso=.2;
constexpr int L=672;
using V=FVector;
struct Celula {
    TArray<V> P,N;
    TArray<int32> Caras;
    TArray<FColor> Color;
    int32 Id=0,Nvox=0;
    bool Cortada=false;
};
struct Estimacion {
    int32 Pred=0,Nvox=0,Coinciden=0,Casos=0,VP=0,FP=0,Interiores=0,VP5=0,FP5=0;
    bool Toca=false,Fragmentada=false,Leida=false;
    int32 Desde=-1,Hasta=-1;
    float Media=0.f,Dice=0.f,VolMalla=0.f;
    TArray<uint8> Bits;
    Celula Objeto;
    FORCEINLINE bool Dentro(int x,int y,int z)const{
        const int n=((z>>2)*256+(y>>2))*256+(x>>2);
        return !!(Bits[n>>3]&(1U<<(n&7)));
    }
};
static FString Num(double v,int32 dec=1){return FString::Printf(TEXT("%.*f"),dec,v).Replace(TEXT("."),TEXT(","));}
static void Flecha(FAstraDibujo& e,V a,V b,int color){
    e.Tubo({a,b},.22,color,7);
}
static void Borde(FAstraDibujo& e,const Celula& m,double capa){
    // Intersección exacta con los triángulos del cardiomiocito simplificado.
    // En el lector 2D se muestra el contorno original a resolución de muestreo.
    for(int i=0;i<m.Caras.Num();i+=3){
        V puntos[3];int n=0;
        for(int j=0;j<3;j++){
            const V& a=m.P[m.Caras[i+j]];
            const V& b=m.P[m.Caras[i+(j+1)%3]];
            if((a.Y<capa)==(b.Y<capa))continue;
            puntos[n++]=FMath::Lerp(a,b,(capa-a.Y)/(b.Y-a.Y));
        }
        if(n!=2||V::DistSquared(puntos[0],puntos[1])<.00004)continue;
        V da(0.,.27,0.);
        auto& g=e.Piel[0];int b=g.V.Num();
        const V lado=V::CrossProduct(puntos[0]-puntos[1],V(0.,1.,0.)).GetSafeNormal()*.281;
        FColor c(255,131,18,247);
        for(V v:{puntos[0]+lado,puntos[0]-lado,puntos[1]+lado,puntos[1]-lado})g.Vertice(v+da,V(0.,1.,0.),c);
        g.Cara(b,b+1,b+2);g.Cara(b+1,b+3,b+2);
    }
}
}
struct FAstraConfocalDatos {
    int32 Lado=0,N=0,X0=0,Y0=0,Central=0,Min=0,Max=0,Serie=0,Id=0,Voxeles=0;
    int32 Plano=-1,Bajo=-1,Alto=-1,Area=0,Resalte=-1;
    bool Ultimo=false,Fallos=false;
    bool Comparadas=false;
    int TipoPrevio=-1,AreaPred=0,Ambas=0;
    MicroAstra::Estimacion Pred[4];
    TArray<int32> Etiquetas,Pesos;
    TArray<int64> Saltos;
    TArray<MicroAstra::Celula> Mallas;
    TArray<uint8> Memoria,Grupos;
    bool ConGrupos=false;
    bool CargarGrupos(){
        if(Serie!=160130)return false;
        if(Grupos.Num())return true;
        TArray<uint8> bytes;
        if(!FFileHelper::LoadFileToArray(bytes,*AstraDatos::Ruta(TEXT("origenes/revision_28.dat")))||bytes.Num()<=32)return false;
        FMemoryReader r(bytes,true);
        int32 firma,version,serie,region,nz,ny,nx,peso;
        r<<firma<<version<<serie<<region<<nz<<ny<<nx<<peso;
        if(r.IsError()||firma!=743122||version!=1||serie!=Serie||region!=28||
            nz!=(N+3)/4||ny!=256||nx!=256||peso!=bytes.Num()-32||
            X0<0||Y0<0||X0+Lado>1024||Y0+Lado>1024)return false;
        TArray<uint8> q;q.SetNumUninitialized(nz*ny*nx);
        if(!FCompression::UncompressMemory(NAME_Zlib,q.GetData(),q.Num(),bytes.GetData()+32,peso))return false;
        for(uint8 a:q)if(a!=0&&(a<166||a>173))return false;
        Grupos=MoveTemp(q);
        return true;
    }
    TUniquePtr<FArchive> Archivo;
    TStrongObjectPtr<UTexture2D> Textura;
    FSlateBrush Pincel;
    TArray<FColor> Tintes;
    FVector CentroCelda=FVector::ZeroVector;
    double Diametro=0.;
    FVector Vec(float x,float y,float z)const{
        return FVector(x-(X0+.5*(Lado-1))*.2,(N-1)*.1-z,(Y0+.5*(Lado-1))*.2-y);
    }
    bool Leer(int numero){
        using namespace MicroAstra;
        const FString pref=TEXT("origenes/");
        const FString suf=FString::FromInt(numero)+TEXT(".dat");
        Archivo.Reset(IFileManager::Get().CreateFileReader(*AstraDatos::Ruta(pref+TEXT("miocardio_")+suf)));
        if(!Archivo)return false;
        auto& a=*Archivo;
        int32 sig=0,ver=0,objetos=0;
        a<<sig<<ver<<Lado<<Serie<<Id<<N<<Y0<<X0<<Central<<Min<<Max<<objetos<<Voxeles;
        if(a.IsError()||sig!=245745||ver!=2||Lado!=L||Serie!=numero||N<1||N>512||objetos<1||objetos>255||Min>=Max)return false;
        Etiquetas.Reset(objetos+1);Etiquetas.Add(0);
        for(int i=0;i<objetos;i++){
            int32 ident=0;a<<ident;Etiquetas.Add(ident);
            if(ident==Id)Resalte=i+1;
        }
        Pesos.SetNumUninitialized(N);
        a.Serialize(Pesos.GetData(),N*4);
        int64 offset=a.Tell();
        for(int32 n:Pesos){
            if(n<1||n>4*L*L)return false;
            Saltos.Add(offset);offset+=n;
        }
        if(a.IsError()||Resalte<1||offset!=a.TotalSize())return false;
        TArray<uint8> bytes;
        if(!FFileHelper::LoadFileToArray(bytes,*AstraDatos::Ruta(pref+TEXT("volumen_")+suf)))return false;
        FMemoryReader r(bytes,true);
        int32 count=0;r<<sig<<ver<<count;
        if(sig!=871335||ver!=1||count<1||count>26)return false;
        for(int o=0;o<count;o++){
            Celula& m=Mallas.AddDefaulted_GetRef();
            int32 nv=0,nc=0,cortada=0;
            r<<m.Id<<nv<<nc<<m.Nvox<<cortada;m.Cortada=cortada!=0;
            if(r.IsError()||nv<1||nv>50000||nc<1||nc>92000)return false;
            if(o==0&&(m.Id!=Id||m.Nvox!=Voxeles||m.Cortada))return false;
            m.P.Reserve(nv);m.N.Reserve(nv);m.Color.Reserve(nv);
            FBox caja(ForceInit);
            for(int j=0;j<nv;j++){
                float x=0,y=0,z=0,dx=0,dy=0,dz=0;
                r<<x<<y<<z<<dx<<dy<<dz;
                V p=Vec(x,y,z);
                m.P.Add(p);caja+=p;
                m.N.Add(V(dx,-dz,-dy).GetSafeNormal(1.e-9,V(0.,1.,0.)));
                const double u=.79+.071*FMath::Cos(.224*z+.22*y)+.11*FMath::Sin(.103*x-.21*z)+.078*FMath::Sin(.36*y-.22*z);
                FLinearColor c=AstraColor(o==0?0xDE7662:o%2?0x6F94A5:0x837E96);
                c*=float(u);
                FColor col=c.ToFColor(false);col.A=236;m.Color.Add(col);
            }
            if(o==0){CentroCelda=caja.GetCenter();Diametro=caja.GetSize().GetMax();}
            m.Caras.SetNumUninitialized(nc*3);r.Serialize(m.Caras.GetData(),nc*12);
            for(int32 j:m.Caras)if(j<0||j>=nv)return false;
            if(r.IsError())return false;
        }
        if(r.Tell()!=r.TotalSize())return false;
        Textura.Reset(UTexture2D::CreateTransient(L,L,PF_B8G8R8A8));
        if(!Textura.IsValid())return false;
        Textura->SRGB=true;
        Textura->NeverStream=true;
        Textura->Filter=TF_Bilinear;
        Textura->UpdateResource();
        Pincel.SetResourceObject(Textura.Get());
        Pincel.DrawAs=ESlateBrushDrawType::Image;
        return true;
    }
    bool CargarEstimacion(int tipo){
        using namespace MicroAstra;
        if(tipo==0)return true;
        if(tipo<1||tipo>4)return false;
        Estimacion& estimada=Pred[tipo-1];
        if(estimada.Leida)return true;
        FString rel=FString::Printf(TEXT("origenes/pred_%d_%d.dat"),Serie,tipo);
        TArray<uint8> bytes;
        if(!FFileHelper::LoadFileToArray(bytes,*AstraDatos::Ruta(rel))||bytes.Num()<88)return false;
        FMemoryReader r(bytes,true);
        int32 sig=0,ver=0,ser=0,id=0,tag=0,nb=0,nv=0,nc=0,toca=0,frag=0;
        Estimacion s;
        r<<sig<<ver<<ser<<id<<tag<<s.Pred<<s.Nvox<<s.Coinciden<<nb<<nv<<nc<<s.Casos<<s.VP<<s.FP<<s.Interiores<<s.VP5<<s.FP5<<toca<<frag;
        r<<s.Media<<s.Dice<<s.VolMalla;
        if(r.IsError()||sig!=442561||ver!=1||ser!=Serie||id!=Id||tag!=tipo||nb!=((N+3)/4)*8192)return false;
        if(nv<0||nv>=50000||nc<0||nc>=92000||s.Coinciden<0||s.Coinciden>s.Nvox||s.Coinciden>Voxeles||s.Casos<1||s.VP>s.Casos)return false;
        if(88+nb+nv*24+nc*12!=bytes.Num()||((s.Pred==0)!=(nv==0)))return false;
        s.Toca=toca!=0;s.Fragmentada=frag!=0;
        s.Bits.SetNumUninitialized(nb);r.Serialize(s.Bits.GetData(),nb);
        if(Serie==160130&&tipo==3&&s.Pred==109){
            for(int i=0;i<nb;i++)if(s.Bits[i]){
                if(s.Desde<0)s.Desde=4*(i/8192);
                s.Hasta=FMath::Min(N-1,4*(i/8192)+3);
            }
        }
        auto& m=s.Objeto;
        m.Id=s.Pred;m.Nvox=s.Nvox;m.Cortada=s.Toca;
        m.P.Reserve(nv);m.N.Reserve(nv);m.Color.Reserve(nv);
        const uint32 color=tipo==4?0x7BDCCE:Serie==160130&&tipo==3&&s.Pred==109?0xB598FC:0x84BCE1;
        FColor col=AstraColor(color).ToFColor(false);col.A=236;
        for(int j=0;j<nv;j++){
            float x=0,y=0,z=0,dx=0,dy=0,dz=0;
            r<<x<<y<<z<<dx<<dy<<dz;
            V v=Vec(x,y,z),n(dx,-dz,-dy);
            if(v.ContainsNaN()||n.ContainsNaN()||v.GetAbsMax()>400.)return false;
            m.P.Add(v);m.N.Add(n.GetSafeNormal(1.e-9,V(0.,1.,0.)));m.Color.Add(col);
        }
        m.Caras.SetNumUninitialized(nc*3);
        if(nc)r.Serialize(m.Caras.GetData(),nc*12);
        for(int i:m.Caras)if(i<0||i>=nv)return false;
        if(r.IsError()||r.Tell()!=r.TotalSize())return false;
        s.Leida=true;estimada=MoveTemp(s);
        return true;
    }
    bool Actualizar(int z,bool contorno,double contraste,int tipo,bool fallos,bool grupos){
        using namespace MicroAstra;
        if(!Saltos.IsValidIndex(z)||!Archivo||!Textura.IsValid())return false;
        const int b=Min,m=FMath::Max(Min+1,FMath::RoundToInt(Max/contraste));
        if(Plano==z&&Bajo==b&&Alto==m&&Ultimo==contorno&&tipo==TipoPrevio&&fallos==Fallos&&grupos==ConGrupos)return true;
        if(grupos&&!CargarGrupos())return false;
        if(!CargarEstimacion(tipo))return false;
        const Estimacion* s=tipo>0?&Pred[tipo-1]:nullptr;
        if(Plano!=z){
            TArray<uint8> c;c.SetNumUninitialized(Pesos[z]);
            Archivo->Seek(Saltos[z]);Archivo->Serialize(c.GetData(),c.Num());
            if(Archivo->IsError())return false;
            Memoria.SetNumUninitialized(L*L*3);
            if(!FCompression::UncompressMemory(NAME_Zlib,Memoria.GetData(),Memoria.Num(),c.GetData(),c.Num()))return false;
        }
        Tintes.SetNumUninitialized(L*L);
        const uint16* a=reinterpret_cast<const uint16*>(Memoria.GetData());
        const uint8* id=Memoria.GetData()+L*L*2;
        Area=AreaPred=Ambas=0;
        for(int j=0;j<L*L;j++){
            const bool es=(id[j]==Resalte);
            const int u=j%L,v=j/L;
            const bool dentro=s&&s->Dentro(X0+u,Y0+v,z);
            Area+=int(es);AreaPred+=int(dentro);Ambas+=int(es&&dentro);
            const int lum=FMath::Clamp((int(a[j])-b)*255/(m-b),0,255);
            if(!contorno){
                Tintes[j]=FColor(lum,lum,lum,255);continue;
            }
            const bool borde=es&&u>=2&&u<L-2&&v>=2&&v<L-2&&
              (id[j-1]!=Resalte||id[j+1]!=Resalte||id[j+L]!=Resalte||id[j-L]!=Resalte||id[j-2]!=Resalte||id[j+2]!=Resalte||id[j+2*L]!=Resalte||id[j-2*L]!=Resalte);
            bool estimado=false;
            if(dentro&&u>=2&&u<L-2&&v>=2&&v<L-2){
                const int x=X0+u,y=Y0+v;
                estimado=!s->Dentro(x-2,y,z)||!s->Dentro(x+2,y,z)||!s->Dentro(x,y+2,z)||!s->Dentro(x,y-2,z);
            }
            FColor c(lum,lum,lum,255);
            if(grupos){
                constexpr uint32 colores[8]={0x3FDFC8,0xCB8BEC,0x879AF6,0xFFBA56,0xE5755E,0x70C8FF,0xC7ED6F,0xFA9ACC};
                const int pieza=Grupos[((z>>2)*256+((Y0+v)>>2))*256+((X0+u)>>2)];
                if(pieza){
                    const uint32 rgb=colores[pieza-166];
                    auto canal=[&](int desp){return uint8((int((rgb>>desp)&255)*59+lum*41)/100);};
                    c=FColor(canal(16),canal(8),canal(0),255);
                }
                if(borde)c=FColor::White;
            }else if(fallos&&s){
                if(es&&dentro)c=FColor(18+lum*157/255,95+lum*160/255,84+lum*152/255);
                else if(es)c=FColor(227+lum*28/255,103+lum*98/255,36+lum*126/255);
                else if(dentro)c=FColor(133+lum*96/255,70+lum*143/255,235+lum*20/255);
            }else if(borde&&estimado)c=FColor(255,255,255,255);
            else if(estimado)c=FColor(57,239,246,255);
            else if(borde)c=FColor(255,177,66,255);
            else if(es)c=FColor(18+lum*237/255,6+lum*246/255,lum*227/255,255);
            Tintes[j]=c;
        }
        TipoPrevio=tipo;Fallos=fallos;ConGrupos=grupos;
        // La cola de render recibe un búfer propio. La lectura del corte siguiente
        // no invalida comandos todavía pendientes.
        const int bytes=L*L*4;
        uint8* p=static_cast<uint8*>(FMemory::Malloc(bytes));
        FMemory::Memcpy(p,Tintes.GetData(),bytes);
        auto* rect=new FUpdateTextureRegion2D(0,0,0,0,L,L);
        Textura->UpdateTextureRegions(0,1,rect,L*4,4,p,[](uint8* ptr,const FUpdateTextureRegion2D* rr){FMemory::Free(ptr);delete rr;});
        Plano=z;Bajo=b;Alto=m;Ultimo=contorno;
        return true;
    }
};

namespace MicroAstra {
static void Superficie(FAstraDibujo& e,const Celula& m,double limite,bool cortar,bool delante=false){
    auto& g=e.Piel[0];
    if(m.P.IsEmpty())return;
    // Vec invierte el signo del determinante. La triangulación XYZ se
    // conserva en el búfer de Unreal, cuya cara positiva es la opuesta.
    if(!cortar){
        const int b=g.V.Num();
        g.V.Append(m.P);g.N.Append(m.N);g.C.Append(m.Color);
        g.I.Reserve(g.I.Num()+m.Caras.Num());
        for(int j:m.Caras)g.I.Add(b+j);
        return;
    }
    TArray<int32> claves;
    claves.SetNumUninitialized(m.P.Num());
    int resto=0;
    for(int i=0;i<m.P.Num();i++){
        if(delante?m.P[i].Y<limite:m.P[i].Y>limite){claves[i]=-1;++resto;continue;}
        claves[i]=g.V.Num();
        g.Vertice(m.P[i],m.N[i],m.Color[i]);
    }
    if(resto==m.P.Num())return;
    for(int i=0;i<m.Caras.Num();i+=3){
        int pol[5];int n=0;
        for(int j=0;j<3;j++){
            const int a=m.Caras[i+j],b=m.Caras[i+(j+1)%3];
            if(claves[a]>=0)pol[n++]=claves[a];
            if((claves[a]<0)==(claves[b]<0))continue;
            const V& va=m.P[a];const V& vb=m.P[b];
            const double t=(limite-va.Y)/(vb.Y-va.Y);
            pol[n++]=g.V.Num();
            g.Vertice(FMath::Lerp(va,vb,t),FMath::Lerp(m.N[a],m.N[b],t).GetSafeNormal(1.e-9,m.N[a]),m.Color[a]);
        }
        for(int j=2;j<n;j++)g.Cara(pol[0],pol[j],pol[j-1]);
    }
}
static void Laminilla(FAstraDibujo& e,FAstraConfocalDatos& a,double capa,bool soloGris){
    if(a.Tintes.Num()!=L*L)return;
    auto& g=e.Piel[0];
    const int b=g.V.Num(),lado=181;
    const double ancho=(L-1)*.2;
    // La retícula es solo la representación del plano en perspectiva.
    // La textura de la derecha mantiene los 672 × 672 puntos de la muestra.
    for(int v=0;v<lado;v++)for(int u=0;u<lado;u++){
        const double i=double(u)/(lado-1),j=double(v)/(lado-1);
        int x=FMath::RoundToInt32(i*(L-1)),y=FMath::RoundToInt32(j*(L-1));
        FColor d=a.Tintes[x+y*L];
        // El trazo naranja de la izquierda pertenece a Borde, que corta los
        // triángulos. La anotación ámbar se lee en la textura original del centro.
        if(soloGris&&a.Memoria.Num()==L*L*3){
            const uint16 nivel=reinterpret_cast<const uint16*>(a.Memoria.GetData())[x+y*L];
            const int lum=FMath::Clamp((int(nivel)-a.Bajo)*255/FMath::Max(1,a.Alto-a.Bajo),0,255);
            d=FColor(lum,lum,lum,255);
        }
        FColor c=FLinearColor::FromSRGBColor(d).ToFColor(false);c.A=249;
        g.Vertice(V((i-.5)*ancho,capa,(.5-j)*ancho),V(0.,1.,0.),c);
        if(u&&v){int k=b+v*lado+u;g.Cara(k-lado-1,k-lado,k);g.Cara(k-lado-1,k,k-1);}
    }
    double w=ancho*.5;
    e.Tubo({V(-w,capa,w),V(w,capa,w),V(w,capa,-w),V(-w,capa,-w),V(-w,capa,w)},.31,Azul,6);
}
static void Esquinas(FAstraDibujo& e,const FAstraConfocalDatos& a){
    const double r=(L-1)*.1,t=(a.N-1)*.1;
    for(double x:{-r,r})for(double z:{-r,r})for(double y:{-t,t}){
        const V p(x,y,z);
        e.Tubo({p+V(-.085*x,0.,0.),p,p+V(0.,0.,-.085*z)},.16,0x537C88,5);
        e.Tubo({p,p+V(0.,-.21*y,0.)},.16,0x537C88,5);
    }
}
}
#include "AstraMicroGuia.inl"

bool FAstraMicroscopio::Abrir(int32 numero){
    if(numero!=160129&&numero!=160130)return false;
    if(Datos&&Datos->Serie==numero)return true;
    auto d=MakeShared<FAstraConfocalDatos>();
    if(!d->Leer(numero))return false;
    Serie=numero;Datos=d;
    FraseMicro=-1.;
    Z=d->Central;Barrido=0.;Automatico=false;NoDisponible=false;Regiones=false;
    return true;
}
void FAstraMicroscopio::Etapa(int paso,double fase){
    paso=FMath::Clamp(paso,0,15);
    if(!Abrir(paso<8?160129:160130))return;
    auto& a=*Datos;int k=paso%8;
    const bool cambio=paso!=PasoActual;
    Fase=FMath::Clamp(fase,0.,1.);
    if(cambio){
        PasoActual=paso;Tipo=k<5?0:k-4;Regiones=false;
        FraseMicro=-1.;
        Modo=k<2?0:k==2?1:k==3?2:0;
        Vecindad=k==0;Medir=k>=4;Errores=k>=5;
        Contorno=true;Automatico=false;Contraste=1.;Ampliacion=1.;Enfocar=false;
        Z=a.Central;
    }
    if(k==2||k==3){
        const double mov=k==2?FMath::SmoothStep(.12,.89,Fase):FMath::SmoothStep(.05,.78,Fase);
        const double z=k==2?FMath::Lerp(a.Central-64.,a.Central+35.,mov):FMath::Lerp(a.Central+35.,double(a.Central),mov);
        Z=FMath::Clamp(FMath::RoundToInt32(z),0,a.N-1);
    }
}
void FAstraMicroscopio::Construir(FAstraDibujo& e,double dt){
    using namespace MicroAstra;
    if(!Abrir(Serie))return;
    auto& a=*Datos;
    if(Automatico&&dt>0.){
        Barrido+=dt*12.;
        const int n=FMath::FloorToInt32(Barrido);
        Z=(Z+n)%a.N;Barrido-=n;
    }
    Z=FMath::Clamp(Z,0,a.N-1);Tipo=FMath::Clamp(Tipo,0,4);
    NoDisponible=!a.CargarEstimacion(Tipo);
    const int uso=NoDisponible?0:Tipo;
    if(uso!=4||Serie!=160130)Regiones=false;
    if(!a.Actualizar(Z,Contorno,Contraste,uso,Errores,Regiones)){NoDisponible=true;return;}
    const double capa=(a.N-1)*.1-Z*.2;
    const auto& celula=!Regiones&&uso&&a.Pred[uso-1].Pred?a.Pred[uso-1].Objeto:a.Mallas[0];
    e.Capa=0;
    if(Modo!=2){
        if(Vecindad)for(int i=1;i<a.Mallas.Num();i++)
            Superficie(e,a.Mallas[i],Modo==1?capa:FMath::Min(.0,a.CentroCelda.Y-1.),true);
        Superficie(e,celula,capa,Modo==1,true);
    }
    MicroGuia::CompletarModelo(e,*this,a);
    if(!Enfocar&&Modo==0&&Vecindad&&!MicroGuia::HayGuia(*this))Esquinas(e,a);
    if(Modo==1||Modo==2){
        // La lámina queda por detrás de la parte del tejido que se conserva.
        Laminilla(e,a,capa-.08,Tipo==0&&!Regiones&&MicroGuia::HayGuia(*this));
        if(Contorno)Borde(e,celula,capa);
    }
}
FVector FAstraMicroscopio::Centro()const{
    if(!Datos)return FVector::ZeroVector;
    if(Enfocar&&Modo!=2)return Datos->CentroCelda;
    if(Modo==2)return FVector(0.,(Datos->N-1)*.1-Z*.2,0.);
    return FVector::ZeroVector;
}
double FAstraMicroscopio::Alto()const{
    return (!Enfocar||!Datos?(Modo==2?152.:179.):FMath::Max(87.,Datos->Diametro*1.39))/Ampliacion;
}
double FAstraMicroscopio::Giro()const{
    if(FraseMicro>=0.)return GiroMicro;
    if(Modo==2)return -90.;
    if(Modo==1)return -61.-29.*FMath::SmoothStep(.8,1.,Fase);
    return -64.+(PasoActual==1||PasoActual==9?FMath::Lerp(-9.,16.,Fase):0.);
}
double FAstraMicroscopio::Elevacion()const{return FraseMicro>=0.?ElevMicro:Modo==2?0.:Modo==1?31.*(1.-FMath::SmoothStep(.8,1.,Fase)):17.;}
FString FAstraMicroscopio::Seleccion()const{
    if(!Datos)return TEXT("Microscopía confocal");
    return FString::Printf(TEXT("Miocardio %s   ·   célula %d"),Serie==160129?TEXT("A"):TEXT("B"),Datos->Id);
}

bool FAstraMicroscopio::Orden(const FString& codigo,double fraccion){
    if(!codigo.StartsWith(TEXT("ver.mic.")))return false;
    if(!Abrir(Serie))return true;
    const FString q=codigo.Mid(8);
    if(q.StartsWith(TEXT("modo."))||q==TEXT("centro")||q==TEXT("vecinas")||
       q==TEXT("grupos")||(Modo==2&&q==TEXT("zoom")))FraseMicro=-1.;
    PasoActual=-1;Fase=0.;
    if(q==TEXT("a")||q==TEXT("b")){
        const int destino=q==TEXT("a")?160129:160130;
        if(!Abrir(destino)){NoDisponible=true;return true;}
    }else if(q.StartsWith(TEXT("tipo."))){
        Tipo=FMath::Clamp(FCString::Atoi(*q.Mid(5)),0,4);Contorno=true;Errores=Tipo>0;
    }else if(q.StartsWith(TEXT("modo."))){
        Modo=FMath::Clamp(FCString::Atoi(*q.Mid(5)),0,2);Ampliacion=1.;Enfocar=false;
    }else if(q==TEXT("corte")){Z=FMath::RoundToInt32(FMath::Clamp(fraccion,0.,1.)*(Datos->N-1));Automatico=false;}
    else if(q==TEXT("brillo"))Contraste=.65+FMath::Clamp(fraccion,0.,1.)*1.15;
    else if(q==TEXT("muestra")){Contorno=!Contorno;}
    else if(q==TEXT("vecinas")){Vecindad=!Vecindad;if(Modo==2)Modo=0;}
    else if(q==TEXT("grupos")&&Serie==160130&&Tipo==4){
        Regiones=!Regiones;Contorno=true;Automatico=false;
        if(Regiones){Z=126;Modo=1;Enfocar=false;Ampliacion=1.;}
    }
    else if(q==TEXT("plano127")||q==TEXT("plano187")){
        if(Regiones){Z=q==TEXT("plano127")?126:186;Automatico=false;}
    }
    else if(q==TEXT("fallos")){Regiones=false;Errores=!Errores;Contorno=true;}
    else if(q==TEXT("barrer")){Automatico=!Automatico;Barrido=0.;}
    else if(q==TEXT("centro")){Z=Datos->Central;Automatico=false;Ampliacion=1.;Enfocar=false;Contraste=1.;}
    else if(q==TEXT("zoom")){Enfocar=!Enfocar;Ampliacion=Enfocar?1.13:1.;if(Modo==2)Modo=0;}
    else if(q==TEXT("prev")||q==TEXT("sig"))return Rueda(q==TEXT("prev")?-1.:1.);
    else if(q==TEXT("medir"))Medir=!Medir;
    return true;
}
bool FAstraMicroscopio::Rueda(double delta){
    if(!Abrir(Serie))return false;
    Automatico=false;PasoActual=-1;
    int n=FMath::Max(1,FMath::RoundToInt32(FMath::Abs(delta)));
    Z=FMath::Clamp(Z+(delta>0.?n:-n),0,Datos->N-1);
    return true;
}
void FAstraMicroscopio::Pintar(FAstraPintor& p,double x,double y,double w,double h){
    using namespace MicroAstra;
    using P=FAstraPintor;
    if(!Datos||!Datos->Textura.IsValid()){
        p.Txt(x+32.,y+50.,TEXT("No se pudo leer la muestra de miocardio."),16.,P::Rojo,true,w-70.);return;
    }
    auto& a=*Datos;
    const bool film=p.A.Grabador.IsValid()&&!FParse::Param(FCommandLine::Get(),TEXT("AstraRevisarLibro"));
    const int t=NoDisponible?0:Tipo;
    const auto* pred=t?&a.Pred[t-1]:nullptr;
    const auto toma=NoDisponible?MicroGuia::Toma():MicroGuia::Leer(*this);
    const double l=x+.405*w,r=x+.776*w,an=r-l,col=x+w-r;
    const TCHAR* titulos[]={TEXT("Anotación"),TEXT("Clásico"),TEXT("Red 3D"),TEXT("Mixto"),TEXT("Revisión exploratoria")};
    const TCHAR* modos[]={TEXT("Volumen"),TEXT("Corte 3D"),TEXT("De frente")};
    p.Caja(l,y,w-(l-x),h,0x07131E);
    p.Caja(l,y,1.,h,P::Linea);
    p.Caja(r,y,1.,h,P::Linea);
    p.Caja(x+10.,y+12.,FMath::Min(l-x-20.,313.),60.,0x07131E,.91f);
    p.Caja(x+10.,y+12.,3.,60.,Acua);
    const TCHAR* tituloModelo=Regiones||(pred&&!pred->Pred)?TEXT("01     /     REFERENCIA ANOTADA"):
        Modo==2?TEXT("01     /     MISMA ORIENTACIÓN"):MicroGuia::Par517(*this,a)?TEXT("01     /     REFERENCIA Y FRAGMENTO"):
        pred?TEXT("01     /     REGIÓN CALCULADA"):TEXT("01     /     RECONSTRUCCIÓN 3D");
    p.Txt(x+25.,y+18.,tituloModelo,10.7,Acua,true,FMath::Min(289.,l-x-38.));
    p.Txt(x+25.,y+37.,Seleccion(),15.5,Blanco,true,288.);
    MicroGuia::ModeloEnPantalla(p,*this,a,toma,x,y,l-x,h);
    if(!film){
        p.Hit(x,y+74.,l-x-3.,h-174.,TEXT("ver.girar"));
        const double aa=(l-x-51.)/3.,by=y+h-93.;
        for(int i=0;i<3;i++)p.Boton(x+14.+i*(aa+10.),by,aa,36.,modos[i],TEXT("ver.mic.modo.")+FString::FromInt(i),Modo==i,11.6);
        p.Boton(x+14.,by+44.,aa,35.,TEXT("Vecinas"),TEXT("ver.mic.vecinas"),Vecindad&&Modo!=2,11.4);
        p.Boton(x+24.+aa,by+44.,aa,35.,TEXT("Acercar"),TEXT("ver.mic.zoom"),Enfocar,11.4);
        p.Boton(x+34.+2.*aa,by+44.,aa,35.,TEXT("Centrar"),TEXT("ver.mic.centro"),false,11.4);
    }else{
        FString inferior=pred&&!pred->Pred?TEXT("La célula anotada se muestra como referencia. La red no la separó de sus vecinas."):Vecindad?TEXT("La célula y sus vecinas. Se retira parte del tejido para mirar dentro."):
            Modo==2?TEXT("El plano gira hasta coincidir con la vista del microscopio."):
            Modo==1?TEXT("El plano atraviesa la célula a la profundidad elegida."):
            pred?TEXT("Contorno calculado con la intensidad del mismo campo."):
            TEXT("Superficie reconstruida a partir de las anotaciones de la muestra.");
        if(toma.Pie[0])inferior=toma.Pie;
        p.Caja(x+13.,y+h-80.,l-x-26.,68.,Tinta,.94f);
        p.Parrafo(x+26.,y+h-68.,l-x-54.,inferior,13.3,Blanco,2);
    }
    const double margen=16.;
    p.Txt(l+margen,y+10.,TEXT("02     /     MICROSCOPÍA CONFOCAL"),11.,Acua,true,an-32.);
    p.Txt(l+margen,y+31.,toma.Zoom>1.018?FString::Printf(TEXT("Miocardio   ·   detalle del plano %d"),Z+1):
        FString(TEXT("Miocardio ventricular humano")),16.1,Blanco,true,an-32.);
    const double lado=FMath::Min(an-32.,h-(film?159.:206.));
    const double iz=l+.5*(an-lado),arr=y+62.+.5*(h-(film?159.:206.)-lado);
    p.Caja(iz-1.,arr-1.,lado+2.,lado+2.,P::Linea);
    const MicroGuia::Foto foto(toma,iz,arr,lado);
    MicroGuia::Imagen(p,*this,a,toma,foto);
    const double escala=foto.Barra();
    const double sx=iz+lado-escala-22.,sy=arr+lado-20.;
    p.Caja(sx-11.,sy-31.,escala+22.,42.,Tinta,.79f);
    p.Linea2(sx,sy,sx+escala,sy,Blanco,3.);
    p.Txt(sx-5.,sy-28.,FString::Printf(TEXT("%d µm"),foto.Regla()),11.4,Blanco,true,escala+10.,1);
    if(toma.Dato==MicroGuia::Fila::Escala)
        MicroGuia::Recuadro(p,sx-11.,sy-31.,escala+22.,42.,Acua,2.);
    const double yy=arr+lado+8.;
    const double barra=yy+39.,xi=iz+(film?1.:45.),longitud=lado-(film?2.:90.);
    MicroGuia::FocoPlano(p,toma,a,iz,yy,lado,xi,barra,longitud);
    p.Txt(iz,yy,FString::Printf(TEXT("Plano %d de %d"),Z+1,a.N),12.7,Blanco,true,lado*.5);
    p.Txt(iz+lado*.5,yy,TEXT("Profundidad   ")+Num(.2*Z)+TEXT(" µm"),12.1,Acua,true,lado*.5,2);
    p.Caja(xi,barra,longitud,4.,P::Linea);
    const double t0=double(Z)/FMath::Max(1,a.N-1);
    if(t0>0.)p.Caja(xi,barra,t0*longitud,4.,Acua);
    p.Caja(xi+longitud*t0-3.,barra-7.,7.,19.,Acua);
    if(!film){
        p.Hit(xi,barra-15.,longitud,34.,TEXT("ver.mic.corte"));
        p.Boton(iz,barra-15.,35.,34.,TEXT("‹"),TEXT("ver.mic.prev"),false,16.);
        p.Boton(iz+lado-35.,barra-15.,35.,34.,TEXT("›"),TEXT("ver.mic.sig"),false,16.);
        const double ca=(an-49.)/3.;
        p.Boton(l+16.,yy+69.,ca,35.,Automatico?TEXT("Pausar"):TEXT("Barrer"),TEXT("ver.mic.barrer"),Automatico,11.1);
        p.Boton(l+24.+ca,yy+69.,ca,35.,TEXT("Contorno"),TEXT("ver.mic.muestra"),Contorno,11.1);
        p.Boton(l+32.+ca*2.,yy+69.,ca,35.,t==4&&Serie==160130?(Regiones?TEXT("Ver errores"):TEXT("8 regiones")):pred?TEXT("Diferencias"):TEXT("Medir"),t==4&&Serie==160130?TEXT("ver.mic.grupos"):pred?TEXT("ver.mic.fallos"):TEXT("ver.mic.medir"),Regiones||(pred?Errores&&Contorno:Medir),11.1);
    }
    p.Txt(l+12.,y+h-26.,TEXT("Greiner y cols.   ·   Zenodo 16362349   ·   CC BY-SA 4.0"),10.5,P::Tenue,false,an-24.,1);
    const double rx=r+18.,uw=col-34.;
    p.Txt(rx,y+11.,TEXT("03     /     CÓMO LEERLO"),10.9,Acua,true,uw);
    if(!film){
        const double b=(uw-9.)*.5;
        p.Boton(rx,y+37.,b,34.,TEXT("Campo A"),TEXT("ver.mic.a"),Serie==160129,11.6);
        p.Boton(rx+b+9.,y+37.,b,34.,TEXT("Campo B"),TEXT("ver.mic.b"),Serie==160130,11.6);
        for(int i=0;i<4;i++)p.Boton(rx+(b+9.)*(i%2),y+76.+36.*(i/2),b,32.,titulos[i],TEXT("ver.mic.tipo.")+FString::FromInt(i),t==i,11.6);
        p.Boton(rx,y+148.,uw,32.,titulos[4],TEXT("ver.mic.tipo.4"),t==4,11.6);
    }else{
        p.Txt(rx,y+42.,titulos[t],19.,Blanco,true,uw);
        FString q=t==0?TEXT("Límites del conjunto publicado."):t==1?TEXT("Intensidad local y continuidad entre cortes."):t==2?TEXT("Dos redes 3D estiman los bordes y el exterior celular."):TEXT("Las dos redes se combinan con el contraste local.");
        p.Parrafo(rx,y+84.,uw,t==4?FString(TEXT("Se revisan las fusiones. Resultado exploratorio.")):q,13.7,P::Gris,3);
    }
    const double z0=film?y+174.:y+187.;
    p.Caja(rx,z0,uw,1.,P::Linea);
    if(NoDisponible){
        p.Parrafo(rx,z0+15.,uw,TEXT("No se pudo cargar esta estimación. Se muestra la anotación de referencia."),13.,P::Rojo,5);
        return;
    }
    auto clave=[&](double yy0,uint32 c,const FString& s,MicroGuia::Fila fila=MicroGuia::Fila::Ninguna){
        MicroGuia::Resaltar(p,toma,rx,uw,yy0,fila);
        p.Caja(rx,yy0+5.,11.,11.,c);p.Txt(rx+21.,yy0,s,11.7,P::Gris,true,uw-23.);
    };
    auto valor=[&](double yy0,const FString& a1,const FString& a2,uint32 color,MicroGuia::Fila fila){
        MicroGuia::Resaltar(p,toma,rx,uw,yy0,fila);
        p.Txt(rx,yy0,a1,11.5,P::Gris,false,uw*.55);
        p.Txt(rx+uw*.5,yy0-1.,a2,12.6,color,true,uw*.5,2);
    };
    if(Regiones&&t==4&&Serie==160130){
        p.Txt(rx,z0+12.,TEXT("REGIÓN 28   /   OCHO FRAGMENTOS"),10.7,Acua,true,uw);
        const double ancho=(uw-10.)*.5;
        p.Boton(rx,z0+43.,ancho,33.,TEXT("Plano 127"),TEXT("ver.mic.plano127"),Z==126,11.7);
        p.Boton(rx+ancho+10.,z0+43.,ancho,33.,TEXT("Plano 187"),TEXT("ver.mic.plano187"),Z==186,11.7);
        if(Contorno){
            clave(z0+97.,Blanco,TEXT("Borde anotado de la 517"));
            clave(z0+122.,0x3FDFC8,TEXT("166   ·   pareja de la 437"));
            clave(z0+147.,0xFFBA56,TEXT("169   ·   pareja de la 367"));
            clave(z0+172.,0x70C8FF,TEXT("171   ·   parte de la 517"));
        }else clave(z0+104.,P::Gris,TEXT("Intensidad sin contornos"));
        double z=p.Parrafo(rx,z0+214.,uw,TEXT("Una misma región de la red se dividió en ocho. Cada color representa un fragmento. El volumen de la izquierda conserva la anotación humana de la 517."),12.6,Blanco,6)+19.;
        p.Parrafo(rx,z,uw,TEXT("Compará ambos planos y mové la barra. El fragmento 171 solo cubre el 25,5 % de la 517 en tres dimensiones. Ocho colores no implican ocho células."),12.3,P::Oro,6);
        return;
    }
    if(pred){
        if(!Contorno)clave(z0+15.,P::Gris,TEXT("Intensidad sin contornos"));
        else if(Errores){
            clave(z0+12.,MicroGuia::Turquesa,TEXT("Coinciden"),MicroGuia::Fila::Comun);
            clave(z0+37.,MicroGuia::Naranja,TEXT("Falta en el cálculo"),MicroGuia::Fila::Falta);
            clave(z0+62.,MicroGuia::Violeta,TEXT("Sobra en el cálculo"),MicroGuia::Fila::Sobra);
        }else{
            clave(z0+12.,Ambar,TEXT("Anotación publicada"));clave(z0+37.,0x39EFF6,TEXT("Predicción"));
            clave(z0+62.,Blanco,TEXT("Bordes superpuestos"));
        }
        valor(z0+101.,TEXT("Referencia"),Num(a.Voxeles/125000.,2)+TEXT(" pL"),Blanco,MicroGuia::Fila::Referencia);
        valor(z0+127.,t==4&&Serie==160130?TEXT("Candidato"):TEXT("Estimación"),pred->Pred?Num(pred->Nvox/125000.,2)+TEXT(" pL"):TEXT("Sin pareja"),Acua,MicroGuia::Fila::Estimada);
        valor(z0+154.,TEXT("Dice de la célula"),Num(pred->Dice,pred->Dice>0.f&&pred->Dice<.0005f?5:3),P::Oro,MicroGuia::Fila::Dice);
        if(!MicroGuia::DetalleCelula(p,toma,a,*pred,rx,z0+189.,uw))
            p.Parrafo(rx,z0+189.,uw,t==4?(Serie==160130?TEXT("La región 171 solo cubre el 25,5 % de la célula 517. No se cuenta como detección. Su volumen no representa a esa célula."):TEXT("Se revisan los bordes dentro de regiones fusionadas por la red. En la célula 315 la estimación no cambia.")):!pred->Pred?TEXT("La red fusionó regiones. No hay un volumen individual. A la izquierda se conserva la anotación."):pred->Dice<.01?TEXT("La región asignada casi no coincide. No es una medida fiable de esta célula."):TEXT("Dice compara regiones en 3D. Vale 1 si coinciden por completo y 0 si no se superponen."),12.4,Blanco,4);
        p.Caja(rx,z0+277.,uw,1.,P::Linea);
        MicroGuia::Resaltar(p,toma,rx,uw,z0+291.,MicroGuia::Fila::Campo);
        p.Txt(rx,z0+291.,t==4?(Serie==160129?TEXT("CAMPO A   /   EXPLORACIÓN"):TEXT("CAMPO B   /   EXPLORACIÓN")):Serie==160129?TEXT("CAMPO A   /   AJUSTE"):TEXT("CAMPO B   /   COMPROBACIÓN"),10.5,Acua,true,uw);
        valor(z0+320.,TEXT("Dice medio"),Num(pred->Media,3),Blanco,MicroGuia::Fila::Media);
        valor(z0+345.,TEXT("Detectadas"),FString::Printf(TEXT("%d de %d"),pred->VP,pred->Casos),Blanco,MicroGuia::Fila::Detectadas);
        valor(z0+370.,TEXT("Sin emparejar"),FString::FromInt(pred->FP),Blanco,MicroGuia::Fila::SinPar);
        if(!MicroGuia::DetalleCampo(p,toma,*pred,rx,z0+404.,uw))
            p.Parrafo(rx,z0+404.,uw,t==4?TEXT("Referencias ≥ 5 pL. Se conservan todos los fragmentos. El ajuste utilizó los dos campos y requiere otra muestra independiente."):TEXT("Referencias ≥ 5 pL. Detección si la intersección cubre al menos la mitad de la unión. Se cuentan los fragmentos pequeños sin pareja."),11.4,P::Gris,5);
    }else{
        clave(z0+13.,P::Gris,TEXT("Gris   ·   intensidad de WGA"),MicroGuia::Fila::GrisW);
        if(Contorno)clave(z0+41.,Ambar,TEXT("Ámbar   ·   célula anotada"),MicroGuia::Fila::Anotacion);
        if(!MicroGuia::DetalleMedida(p,toma,a,rx,z0+79.,uw))
            p.Parrafo(rx,z0+79.,uw,Medir?TEXT("Cada punto del corte ocupa 0,2 por 0,2 micrómetros. La distancia entre los planos es de 0,2 micrómetros."):TEXT("El marcador fluorescente resalta estructuras alrededor de las células. Seguí una misma pared a través de varios cortes."),12.9,Blanco,5);
        valor(z0+201.,TEXT("Área en el plano"),Num(a.Area*.04)+TEXT(" µm²"),Blanco,MicroGuia::Fila::Area);
        valor(z0+230.,TEXT("Volumen total"),Num(a.Voxeles/125000.,2)+TEXT(" pL"),Acua,MicroGuia::Fila::Volumen);
        p.Parrafo(rx,z0+266.,uw,Medir?TEXT("Sumá las áreas de todos los planos y multiplicá por el paso. Mil micrómetros cúbicos equivalen a un picolitro."):TEXT("El área cambia al mover el plano. El volumen de la célula completa se mantiene."),12.2,P::Gris,5);
        p.Caja(rx,z0+376.,uw,1.,P::Linea);
        p.Parrafo(rx,z0+389.,uw,TEXT("Los dos campos proceden de muestras distintas. El atlas indica el tejido de origen. No se conoce la ubicación exacta de estas células en ese corazón."),11.8,P::Gris,6);
    }
}
