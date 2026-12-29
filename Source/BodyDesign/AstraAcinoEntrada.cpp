#include "AstraAcinoEntrada.h"
#include "AstraPantalla.h"
#include "Engine/Texture2D.h"
#include "Misc/FileHelper.h"

// Pulmón humano de control, CTR2. Salditt, Frohn y cols. (2020), CC BY 4.0.
// https://zenodo.org/records/3892637   Véase Datos/Astra/microtomografia.json.
// El segmento elegido pertenece al recorte ex vivo. No hay registro con el
// pulmón macroscópico ni anotación histológica de alvéolos individuales.
namespace AstraAcinoEntrada
{
namespace Muestra
{
using V=FVector;
using Camara=FAstraLibroFocal::FDestino;
constexpr int32 L=208, W=416, N=64, Plano=44, Columna=67, Luz=99, Tejido=111;
constexpr double Paso=2.6, Medio=.5*(L-1), Fondo=.5*(N-1), YPlano=(Plano-Fondo)*Paso;
constexpr uint32 Acua=0x76EBDE, Salmon=0xFFB49D, Oro=0xFFD28B;
constexpr double Inicio=6.8, Final=9.26;

static V Punto(double c,double r,double k=Plano)
{
    return V((c-Medio)*Paso,(k-Fondo)*Paso,(Medio-r)*Paso);
}

// Sólo se modifica el color. La clase 236 del material focal conserva las
// normales de la isosuperficie y evita añadir relieve ficticio a la muestra.
static FColor Tinte(FLinearColor c)
{
    FColor t=c.ToFColor(false);
    t.A=236;
    return t;
}

struct FTramo
{
    double X0,Z0,X1,Z1;
    bool Superior;
    double Altura(double x)const{return Z0+(x-X0)*(Z1-Z0)/(X1-X0);}
};
struct FBanda
{
    int32 Inferior,Superior;
    double X0,X1;
};

struct FVolumen
{
    TArray<uint8> Bytes;
    TArray<V> Pos,Norm;
    TArray<FLinearColor> Base;
    TArray<int32> Indices;
    const uint8* Gris=nullptr;
    const uint8* Mascara=nullptr;
    V Limite=V::ZeroVector;
    bool Listo=false;

    // El corte final dura varios segundos. Su geometría no depende de la
    // distancia al ojo y se reutiliza también al pausar o volver hacia atrás.
    FAstraPiel Piel;
    double UltimoY=-1000.;
    TStrongObjectPtr<UTexture2D> Fotos[2];
    FSlateBrush Pinceles[2];

    double Media(int32 r)const
    {
        const uint8* p=Gris+Plano*W*W+2*r*W+2*Columna;
        return .25*(p[0]+p[1]+p[W]+p[W+1]);
    }

    FVolumen()
    {
        if(!FFileHelper::LoadFileToArray(Bytes,*AstraDatos::Ruta(TEXT("microtomografia.astra")))||
           Bytes.Num()<36||FMemory::Memcmp(Bytes.GetData(),"ACN1",4)!=0)return;
        auto entero=[&](int32 p){int32 n;FMemory::Memcpy(&n,Bytes.GetData()+p,4);return n;};
        auto real=[&](int32 p){float n;FMemory::Memcpy(&n,Bytes.GetData()+p,4);return n;};
        const int32 nv=entero(4),nt=entero(8);
        // Estas coordenadas y el índice de la cara se verificaron en esta
        // edición concreta de la segmentación. No se acepta otra por tamaño.
        if(nv!=58432||nt!=121954||entero(12)!=L||entero(16)!=W||entero(20)!=N||
           !FMath::IsNearlyEqual(double(real(24)),Paso,1.e-5)||
           !FMath::IsNearlyEqual(double(real(28)),.65,1.e-5)||
           !FMath::IsNearlyEqual(double(real(32)),2.704,1.e-5)||
           Bytes.Num()!=36+28*nv+12*nt+N*(W*W+L*L))return;
        Pos.Reserve(nv);Norm.Reserve(nv);Base.Reserve(nv);
        const FLinearColor rubi=AstraColor(0x9D494F),nacar=AstraColor(0xF0AA95);
        int32 offset=36;
        for(int32 i=0;i<nv;++i,offset+=28)
        {
            V punto(real(offset),real(offset+4),real(offset+8));
            V normal(real(offset+12),real(offset+16),real(offset+20));
            const float tono=real(offset+24);
            if(punto.ContainsNaN()||normal.ContainsNaN()||punto.GetAbsMax()>275.||
               !FMath::IsFinite(tono)||tono<0.f||tono>1.f)return;
            Pos.Add(punto);Norm.Add(normal);
            Base.Add(FMath::Lerp(rubi,nacar,.88f-.78f*tono));
        }
        Indices.SetNumUninitialized(nt*3);
        FMemory::Memcpy(Indices.GetData(),Bytes.GetData()+offset,12*nt);
        for(int32 i:Indices)if(i<0||i>=nv)return;
        Gris=Bytes.GetData()+offset+12*nt;
        Mascara=Gris+N*W*W+Plano*L*L;
        for(int32 r=87;r<=118;++r)
        {
            const bool pared=r==87||(r>=111&&r<=117);
            if((Mascara[r*L+Columna]!=0)!=pared)return;
        }
        if(Media(Luz)!=84.25||Media(110)!=83.25||Media(Tejido)!=197.75)return;

        // Intersección exacta del barrido vertical con la cara 89063 de la
        // malla reducida. El límite de la máscara (fila 110,5) está a 0,74 µm.
        constexpr int32 Cara=3*89063;
        const V a=Pos[Indices[Cara]],b=Pos[Indices[Cara+1]],c=Pos[Indices[Cara+2]];
        const V n=(b-a)^(c-a);
        if(n.Z<=1.e-6)return;
        Limite=Punto(Columna,Tejido-.5);
        const double dz=((a-Limite)|n)/n.Z;
        if(FMath::Abs(dz)>.5*Paso||!FMath::IsNearlyEqual(dz,-.7365633,.001))return;
        Limite.Z+=dz;
        for(int32 j=0;j<3;++j)
        {
            const V u=Pos[Indices[Cara+j]],v=Pos[Indices[Cara+(j+1)%3]];
            if((((v-u)^(Limite-u))|n)<-1.e-5)return;
        }
        Listo=true;
    }

    // La intensidad del corte tiñe su interior. El panel conserva el gris
    // original de 8 bits del archivo. Sólo hay interpolación entre planos
    // mientras se retira la porción anterior del volumen.
    float Senal(double x,double y,double z)const
    {
        const double u=FMath::Clamp(x/(Paso*.5)+.5*(W-1),0.,double(W-1));
        const double v=FMath::Clamp(.5*(W-1)-z/(Paso*.5),0.,double(W-1));
        const double k=FMath::Clamp(y/Paso+Fondo,0.,double(N-1));
        const int32 i=FMath::Min(int32(u),W-2),j=FMath::Min(int32(v),W-2),m=FMath::Min(int32(k),N-2);
        const uint8* origen=Gris+(m*W+j)*W+i;
        auto interpolar=[&](const uint8* p)
        {
            return FMath::Lerp(FMath::Lerp(double(p[0]),double(p[1]),u-i),
                                FMath::Lerp(double(p[W]),double(p[W+1]),u-i),v-j);
        };
        return float(FMath::Lerp(interpolar(origen),interpolar(origen+W*W),k-m));
    }

    void Tapar(TArray<FTramo>& tramos,double y);
    void Recortar(double y);
    bool PrepararFoto(int32 conBorde);
};

static FVolumen& Volumen()
{
    static FVolumen datos;
    return datos;
}

// Se conservan los triángulos situados detrás del corte. Los que lo cruzan
// se parten en su intersección exacta, sin descartar caras por su centroide.
void FVolumen::Recortar(double y)
{
    if(y==UltimoY)return;
    UltimoY=y;
    Piel.Inicia();
    TArray<int32> copia;
    copia.SetNumUninitialized(Pos.Num());
    Piel.V.Reserve(100000);Piel.N.Reserve(100000);Piel.C.Reserve(100000);
    Piel.I.Reserve(Indices.Num()+100000);
    for(int32 i=0;i<Pos.Num();++i)
    {
        const float d=float(y-Pos[i].Y);
        if(d<0.f){copia[i]=-1;continue;}
        copia[i]=Piel.V.Num();
        // Atenuación gráfica por profundidad, independiente de la voz.
        const float luz=.058f+.942f/(1.f+.047f*d+.00091f*d*d);
        Piel.Vertice(Pos[i],Norm[i],Tinte(Base[i]*luz));
    }
    TArray<FTramo> tramos;
    tramos.Reserve(5500);
    for(int32 i=0;i<Indices.Num();i+=3)
    {
        const int32* id=Indices.GetData()+i;
        const int32 a=copia[id[0]],b=copia[id[1]],c=copia[id[2]];
        if(a<0&&b<0&&c<0)continue;
        if(a>=0&&b>=0&&c>=0){Piel.Cara(a,b,c);continue;}
        int32 poligono[4],cuenta=0;
        V entrada=V::ZeroVector,salida=V::ZeroVector;
        for(int32 j=0;j<3;++j)
        {
            const int32 u=id[j],v=id[(j+1)%3];
            const bool dentro=copia[u]>=0;
            if(dentro)poligono[cuenta++]=copia[u];
            if(dentro==(copia[v]>=0))continue;
            // Recorrer la misma arista siempre en el mismo sentido evita
            // fisuras de redondeo entre dos caras contiguas.
            const int32 p=dentro?u:v,q=dentro?v:u;
            const double t=(y-Pos[p].Y)/(Pos[q].Y-Pos[p].Y);
            V corte=FMath::Lerp(Pos[p],Pos[q],t);
            corte.Y=y;
            if(dentro)salida=corte;else entrada=corte;
            poligono[cuenta++]=Piel.V.Num();
            Piel.Vertice(corte,FMath::Lerp(Norm[p],Norm[q],t).GetSafeNormal(),
                         Tinte(FMath::Lerp(Base[p],Base[q],float(t))));
        }
        for(int32 j=2;j<cuenta;++j)Piel.Cara(poligono[0],poligono[j-1],poligono[j]);
        if(FMath::Abs(salida.X-entrada.X)<1.e-8)continue;
        const bool arriba=salida.X>entrada.X;
        if(!arriba)Swap(entrada,salida);
        tramos.Add({entrada.X,entrada.Z,salida.X,salida.Z,arriba});
    }
    Tapar(tramos,y);
}

// Sólo el tejido interceptado recibe una sección. Un barrido en X une
// bordes inferiores con superiores y deja abiertas las luces. Los extremos
// abiertos del recorte se validan contra la máscara, nunca se extrapolan.
void FVolumen::Tapar(TArray<FTramo>& tramos,double y)
{
    if(tramos.IsEmpty())return;
    tramos.Sort([](const FTramo& a,const FTramo& b){return a.X0<b.X0;});
    TArray<double> cortes;
    cortes.Reserve(2*tramos.Num());
    for(const auto& t:tramos){cortes.Add(t.X0);cortes.Add(t.X1);}
    cortes.Sort();
    TArray<int32> activos,ultima;
    TArray<FBanda> bandas;
    activos.Reserve(64);ultima.Init(-1,tramos.Num()+1);bandas.Reserve(tramos.Num());
    const int32 plano=FMath::Clamp(FMath::RoundToInt32(y/Paso+Fondo),0,N-1);
    const uint8* m=Mascara+(plano-Plano)*L*L;
    int32 sigue=0;
    for(int32 j=1;j<cortes.Num();++j)
    {
        const double x0=cortes[j-1],x1=cortes[j],x=.5*(x0+x1);
        if(x1-x0<1.e-8)continue;
        activos.RemoveAll([&](int32 k){return tramos[k].X1<=x;});
        while(sigue<tramos.Num()&&tramos[sigue].X0<=x)
        {
            if(tramos[sigue].X1>x)activos.Add(sigue);
            ++sigue;
        }
        activos.Sort([&](int32 a,int32 b){return tramos[a].Altura(x)<tramos[b].Altura(x);});
        auto banda=[&](int32 abajo,int32 arriba)
        {
            // No subdividir una banda si sólo cambió un borde lejano.
            int32& ultimo=ultima[abajo+1];
            if(ultimo>=0&&bandas[ultimo].Superior==arriba&&bandas[ultimo].X1==x0)
                bandas[ultimo].X1=x1;
            else
            {
                ultimo=bandas.Num();
                bandas.Add({abajo,arriba,x0,x1});
            }
        };
        const int32 columna=FMath::Clamp(FMath::RoundToInt32(x/Paso+Medio),0,L-1);
        int32 inferior=-1;
        for(int32 i=0;i<activos.Num();++i)
        {
            const int32 k=activos[i];
            if(!tramos[k].Superior){inferior=k;continue;}
            if(inferior>=0||(i==0&&m[(L-1)*L+columna]))banda(inferior,k);
            inferior=-1;
        }
        if(inferior>=0&&m[columna])banda(inferior,-1);
    }
    const FLinearColor oscuro=AstraColor(0xC36E63),claro=AstraColor(0xF9B69C);
    for(const auto& b:bandas)
    {
        auto bajo=[&](double x){return b.Inferior<0?-Medio*Paso:tramos[b.Inferior].Altura(x);};
        auto alto=[&](double x){return b.Superior<0? Medio*Paso:tramos[b.Superior].Altura(x);};
        const double h=FMath::Max(alto(b.X0)-bajo(b.X0),alto(b.X1)-bajo(b.X1));
        if(h<=1.e-7)continue;
        // La región que se amplía admite una muestra de gris por píxel
        // de origen. Las franjas externas sólo requieren interpolación.
        const bool cerca=b.X1>Limite.X-42.&&b.X0<Limite.X+42.&&
                         FMath::Max(alto(b.X0),alto(b.X1))>Limite.Z-35.&&
                         FMath::Min(bajo(b.X0),bajo(b.X1))<Limite.Z+57.;
        const double paso=cerca?Paso*.5:8.;
        const int32 nx=FMath::Clamp(FMath::CeilToInt32((b.X1-b.X0)/paso),1,16);
        const int32 nz=FMath::Clamp(FMath::CeilToInt32(h/paso),1,100);
        for(int32 i=0;i<=nx;++i)
        {
            const double x=FMath::Lerp(b.X0,b.X1,double(i)/nx);
            const double z0=bajo(x),z1=FMath::Max(z0,alto(x));
            for(int32 j=0;j<=nz;++j)
            {
                const double z=FMath::Lerp(z0,z1,double(j)/nz);
                const float q=FMath::Clamp((Senal(x,y,z)-63.f)/164.f,0.f,1.f);
                const int32 d=Piel.V.Num();
                Piel.Vertice(V(x,y,z),V(0.,1.,0.),Tinte(FMath::Lerp(oscuro,claro,q)));
                if(i&&j)
                {
                    const int32 a=d-nz-2;
                    Piel.Cara(a,a+1,d);Piel.Cara(a,d,d-1);
                }
            }
        }
    }
}

bool FVolumen::PrepararFoto(int32 conBorde)
{
    if(Fotos[conBorde].IsValid())return true;
    TArray<FColor> pixeles;
    pixeles.Reserve(W*W);
    const uint8* senal=Gris+Plano*W*W;
    for(int32 j=0;j<W;++j)for(int32 i=0;i<W;++i)
    {
        const int32 u=(j/2)*L+i/2;
        const uint8 g=senal[j*W+i];
        const bool borde=conBorde&&Mascara[u]&&
            ((i>0&&i%2==0&&!Mascara[u-1])||(i+1<W&&i%2==1&&!Mascara[u+1])||
             (j>0&&j%2==0&&!Mascara[u-L])||(j+1<W&&j%2==1&&!Mascara[u+L]));
        pixeles.Add(borde?FColor(255,210,139):FColor(g,g,g));
    }
    auto* textura=UTexture2D::CreateTransient(W,W,PF_B8G8R8A8,NAME_None,
        TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(pixeles.GetData()),W*W*4));
    if(!textura)return false;
    Fotos[conBorde].Reset(textura);
    textura->SRGB=true; textura->NeverStream=true; textura->UpdateResource();
    Pinceles[conBorde].SetResourceObject(textura);
    Pinceles[conBorde].DrawAs=ESlateBrushDrawType::Image;
    return true;
}

// Reloj local de las frases 6 a 9 de libro_corazon.json, plano 1000.
// Interpolar en tiempo evita cambiar la velocidad al cambiar de frase.
static double Segundos(double f)
{
    if(f<7.)return (f-Inicio)*4.4037641723;
    if(f<8.)return .8807528345+(f-7.)*7.4907482993;
    if(f<9.)return 8.3715011338+(f-8.)*2.9298412698;
    return 11.3013424036+(f-9.)*6.0682086168;
}

static double S(double a,double b,double t){return FMath::SmoothStep(a,b,t);}

static Camara Encuadre(const FVolumen& d,double t)
{
    const double corte=Segundos(7.30),entrada=Segundos(8.64),fin=Segundos(Final);
    // La altura evoluciona en una escala logarítmica. El último tramo
    // arranca con la velocidad previa y se detiene sobre la cara medida.
    const double a=FMath::Min(t,entrada);
    double q=a*(.115+.0065*a);
    if(t<corte)
    {
        // En oblicua la esquina inferior derecha es la más cercana al ojo.
        // Reservar campo al comienzo permite ver las cuatro esquinas.
        const double u=t/corte;
        q=FMath::Lerp(FMath::Loge(680./740.),corte*(.115+.0065*corte),u*u*(3.-2.*u))
          +u*u*(u-1.)*corte*(.115+.013*corte);
    }
    if(t>entrada)
    {
        const double u=FMath::Clamp((t-entrada)/(fin-entrada),0.,1.);
        q+=u*(1.-u)*(1.-u)*(fin-entrada)*(.115+.013*entrada)
          +u*u*(3.-2.*u)*(FMath::Loge(680./28.)-q);
    }
    const V centro=FMath::Lerp(V(0.,0.,-20.*(1.-S(.14,corte,t))),Punto(Columna,Luz),S(0.,5.65,t));
    const V destino=FMath::Lerp(centro,d.Limite,S(9.45,12.18,t));
    const double giro=-120.+37.*S(0.,5.95,t)-7.*S(6.4,12.65,t);
    const double elev=20.-16.*S(0.,4.75,t)+8.*S(5.,9.,t)-12.*S(9.4,12.55,t);
    return {destino,680.*FMath::Exp(-q),giro,elev};
}

// Al aumentar, limitar la profundidad a nueve pasos de la cuadrícula. En
// el volumen completo, ramas a más de 55 µm del corte se proyectaban sobre
// la luz y ocultaban su lectura. El plano de la señal permanece inmóvil.
// El borde posterior del recorte queda abierto, como en el volumen fuente.
static void Mostrar(const FAstraPiel& m,FAstraPiel& g,double t)
{
    const double atras=FMath::Lerp(-.5*N*Paso,YPlano-9.*Paso,S(3.38,8.98,t));
    const int32 base=g.V.Num();
    if(atras<=-.5*N*Paso)
    {
        g.V.Append(m.V);g.N.Append(m.N);g.C.Append(m.C);
        if(base==0)g.I.Append(m.I);
        else for(int32 i:m.I)g.I.Add(base+i);
        return;
    }
    TArray<int32> destino;
    destino.SetNumUninitialized(m.V.Num());
    g.V.Reserve(base+m.V.Num());g.N.Reserve(base+m.V.Num());g.C.Reserve(base+m.V.Num());
    g.I.Reserve(g.I.Num()+m.I.Num());
    for(int32 i=0;i<m.V.Num();++i)
    {
        if(m.V[i].Y<atras){destino[i]=-1;continue;}
        destino[i]=g.V.Num();
        g.Vertice(m.V[i],m.N[i],m.C[i]);
    }
    for(int32 i=0;i<m.I.Num();i+=3)
    {
        // m.I ya lleva el orden de Unreal. Deshacer el intercambio antes
        // de llamar a Cara, que lo vuelve a aplicar.
        const int32 ids[]={m.I[i],m.I[i+2],m.I[i+1]};
        const int32 a=destino[ids[0]],b=destino[ids[1]],c=destino[ids[2]];
        if(a<0&&b<0&&c<0)continue;
        if(a>=0&&b>=0&&c>=0){g.Cara(a,b,c);continue;}
        int32 poligono[4],cuenta=0;
        for(int32 j=0;j<3;++j)
        {
            const int32 u=ids[j],v=ids[(j+1)%3];
            const bool dentro=destino[u]>=0;
            if(dentro)poligono[cuenta++]=destino[u];
            if(dentro==(destino[v]>=0))continue;
            const int32 p=dentro?u:v,q=dentro?v:u;
            const double s=(atras-m.V[p].Y)/(m.V[q].Y-m.V[p].Y);
            V corte=FMath::Lerp(m.V[p],m.V[q],s);
            corte.Y=atras;
            auto canal=[&](uint8 x,uint8 z){return uint8(FMath::RoundToInt32(x+(z-x)*s));};
            const FColor r=m.C[p],l=m.C[q];
            poligono[cuenta++]=g.V.Num();
            g.Vertice(corte,FMath::Lerp(m.N[p],m.N[q],s).GetSafeNormal(),
                      FColor(canal(r.R,l.R),canal(r.G,l.G),canal(r.B,l.B),236));
        }
        for(int32 j=2;j<cuenta;++j)g.Cara(poligono[0],poligono[j-1],poligono[j]);
    }
}

static void Rotular(FAstraDibujo& e,const FVolumen& d,double t,double y)
{
    if(t<Segundos(7.30))
    {
        // Ambos puntos pertenecen a tejido segmentado en los planos 44–63.
        const double k=FMath::Min(double(N-1),y/Paso+Fondo);
        e.Rotulo(Punto(39.,70.,k),TEXT("Micro-TC humana"),-1,0.,Acua);
        e.Rotulo(Punto(124.,126.,k),TEXT("Tejido segmentado"),1,0.,Salmon);
        return;
    }
    if(t<Segundos(8.35))
        e.Rotulo(Punto(66.,81.),TEXT("Luz vecina"),-1,0.,Acua);
    // Ambos puntos de lectura permanecen fijos mientras se ve la foto.
    // Con el aumento, las llamadas avanzan dentro del mismo intervalo
    // de la máscara para seguir visibles sin atravesar la interfaz.
    const double u=S(10.28,12.32,t);
    e.Rotulo(Punto(Columna,FMath::Lerp(double(Luz),107.75,u)),
             TEXT("Espacio aéreo"),-1,0.,Acua);
    const V tejido=FMath::Lerp(Punto(Columna,Tejido),d.Limite-V(0.,0.,5.7),u);
    e.Rotulo(tejido,TEXT("Tabique estimado"),1,0.,Salmon);
}
} // Muestra

bool Construir(FAstraAtlas& a,FAstraDibujo& e,FAstraLibroFocal::FDestino& cam,double f)
{
    using namespace Muestra;
    (void)a; // Las dos texturas locales no sustituyen ningún estudio del atlas.
    if(!FMath::IsFinite(f)||f<Inicio||f>Final)return false;
    FVolumen& d=Volumen();
    if(!d.Listo)return false;
    const double t=Segundos(f);
    const double y=FMath::Lerp(.5*N*Paso,YPlano,S(.26,3.06,t));
    d.Recortar(y);
    if(d.Piel.I.IsEmpty())return false;
    cam=Encuadre(d,t);
    Mostrar(d.Piel,e.Piel[0],t);
    // Cuatro esquinas del plano de trabajo. No hay lámina sobre la luz.
    const double marca=1.-S(2.6,3.34,t);
    if(marca>.01)
    {
        const int32 anterior=e.Capa;
        e.Capa=0;
        const double radio=.92*marca;
        for(int32 i:{-1,1})for(int32 j:{-1,1})
        {
            const V p(.5*L*Paso*i,y,.5*L*Paso*j);
            e.Tubo({p-V(i*27.*marca,0.,0.),p,p-V(0.,0.,j*27.*marca)},radio,Acua,6);
        }
        e.Capa=anterior;
    }
    Rotular(e,d,t,y);
    if(t>=2.8&&t<10.6){d.PrepararFoto(0);d.PrepararFoto(1);}
    return true;
}

void Superponer(FAstraPintor& p,double x,double y,double w,double h,double f)
{
    using namespace Muestra;
    if(!FMath::IsFinite(f)||f<7.30||f>8.72||w<510.||h<365.)return;
    FVolumen& d=Volumen();
    if(!d.Listo||!d.Fotos[0].IsValid())return;
    const double t=Segundos(f);
    const float alfa=float(S(Segundos(7.30),3.45,t)*(1.-S(10.12,Segundos(8.72),t)));
    if(alfa<.001f)return;
    const float borde=d.Fotos[1].IsValid()?float(S(5.34,5.90,t)):0.f;
    const double lado=FMath::Min(.304*h,.215*w),u=lado/218.;
    const double iz=x+w-lado-20.*u,top=y+54.*u,pie=top+lado;
    constexpr uint32 noche=0x081623,blanco=0xF3F8FA,gris=0xBBCCD7;
    p.Caja(iz-9.*u,top-44.*u,lado+18.*u,lado+110.*u,noche,.965f*alfa);
    auto texto=[&](double px,double py,double ancho,const FString& s,double tam,uint32 color,bool negrita)
    {
        const double alto=tam*u;
        const double ajuste=FMath::Min(1.,ancho/FMath::Max(1.,p.Mide(s,alto,negrita)));
        FSlateDrawElement::MakeText(p.L,++p.Z,p.Geo(px,py,ancho,28.*u),s,p.Fuente(alto*ajuste,negrita),
                                    ESlateDrawEffect::None,AstraColor(color,alfa));
    };
    texto(iz,top-42.*u,lado,TEXT("Micro-TC humana  ·  CTR2"),12.1,blanco,true);
    texto(iz,top-22.*u,lado,borde<.5f?TEXT("Corte 45/64  ·  señal gris"):TEXT("Corte 45/64  ·  contorno estimado"),
          10.9,borde<.5f?gris:Oro,false);

    // El recuadro permanece normal al corte, con arriba y derecha iguales
    // a +Z y +X. La barra, las marcas y ambas fotos usan una única escala.
    const V centro=Punto(Columna,Luz);
    const double campo=FMath::Lerp(242.,125.,S(3.7,9.48,t));
    const double px=lado/campo,ancho=L*Paso*px;
    const double dx=iz+.5*(lado-ancho)-centro.X*px;
    const double dy=top+.5*(lado-ancho)+centro.Z*px;
    p.L.PushClip(FSlateClippingZone(p.Geo(iz,top,lado,lado)));
    auto imagen=[&](int32 i,float opacidad)
    {
        FSlateDrawElement::MakeBox(p.L,++p.Z,p.Geo(dx,dy,ancho,ancho),&d.Pinceles[i],
                                  ESlateDrawEffect::None,FLinearColor(1.f,1.f,1.f,opacidad));
    };
    imagen(0,alfa);
    if(borde>0.f)imagen(1,borde*alfa);
    p.L.PopClip();
    auto lectura=[&](int32 fila,uint32 color)
    {
        const double cx=iz+lado*.5,cy=top+lado*.5+(fila-Luz)*Paso*px;
        const double r=4.3*u;
        // No pintar encima de los cuatro píxeles que se promedian.
        for(int32 s:{-1,1})
        {
            p.Linea2(cx-r,cy+s*r,cx+r,cy+s*r,noche,3.6*u,alfa);
            p.Linea2(cx+s*r,cy-r,cx+s*r,cy+r,noche,3.6*u,alfa);
        }
        for(int32 s:{-1,1})
        {
            p.Linea2(cx-r,cy+s*r,cx+r,cy+s*r,color,1.9*u,alfa);
            p.Linea2(cx+s*r,cy-r,cx+s*r,cy+r,color,1.9*u,alfa);
        }
    };
    lectura(Luz,Acua);lectura(Tejido,Salmon);
    const double barra=50.*px;
    p.Caja(iz,pie-24.*u,barra+75.*u,24.*u,noche,.87f*alfa);
    p.Caja(iz+8.*u,pie-13.*u,barra,2.5*u,blanco,alfa);
    texto(iz+barra+15.*u,pie-22.*u,56.*u,TEXT("50 µm"),10.7,blanco,true);
    texto(iz,pie+2.*u,lado,TEXT("Gris medio sobre 255"),10.6,gris,false);
    texto(iz,pie+20.*u,lado*.45,FString::Printf(TEXT("Luz  %d"),FMath::RoundToInt32(d.Media(Luz))),12.,Acua,true);
    texto(iz+lado*.46,pie+20.*u,lado*.54,FString::Printf(TEXT("Tejido  %d"),FMath::RoundToInt32(d.Media(Tejido))),12.,Salmon,true);
    texto(iz,pie+43.*u,lado,TEXT("Salditt y cols.  ·  CC BY 4.0"),9.9,gris,false);
}
} // AstraAcinoEntrada
