#include "AstraPantalla.h"
#include "Misc/Compression.h"
#include "RHITypes.h"

// Suplemento 2 de Yuan y cols., Cardiovascular Ultrasound 12, 7 (2014).
// CC BY 2.0. DOI 10.1186/1476-7120-12-7. Título, autores, enlaces y cambios
// en Content/Datos/Astra/eco/LICENCIA.txt. El cine se reproduce sin red ni navegador.
// Guiones/eco_atlas.py excluye la cabecera de la consola y escribe únicamente el
// sector de sonografía, las posiciones de los calibradores y las trazas del gráfico.
namespace AstraEcoReal
{
using Punto = FVector2D;
using Pintor = FAstraPintor;
constexpr int32 NX=404, NY=412, Cantidad=74, Muestras=302, Ticks=518, BaseTiempo=600;
constexpr double Proporcion=double(NX)/NY;
constexpr uint32 Arena=0xFFE07F, Lila=0xE1A1E9, Verde=0x7CE4CC, Tiza=0xF2F6F9,
                 Neutro=0xB1C5D7, Trama=0x304559, FondoEco=0x07111B, PanelEco=0x0D1B28;
struct FInstante
{
    int32 Pts=0,Inicio=0,Bytes=0;
    double Cursor=0.;
    Punto Posterior[2],Septal[2];
};
struct FRegistro
{
    TArray<uint8> Datos;
    FInstante Imagen[Cantidad];
    float Grafico[Muestras][2]={};
    bool Valido=false;

    FRegistro()
    {
        if(!FFileHelper::LoadFileToArray(Datos,*AstraDatos::Ruta(TEXT("eco/latido.astra"))))return;
        int32 pos=0;
        auto Bloque=[&](void* destino,int32 n)
        {
            if(n<0 || pos>Datos.Num()-n)return false;
            FMemory::Memcpy(destino,Datos.GetData()+pos,n);
            pos+=n;
            return true;
        };
        int32 cab[7];
        if(!Bloque(cab,28) || cab[0]!=0x314F4345 || cab[1]!=NX || cab[2]!=NY ||
            cab[3]!=Cantidad || cab[4]!=Muestras || cab[5]!=Ticks || cab[6]!=BaseTiempo)return;
        if(!Bloque(Grafico,int32(sizeof(Grafico))))return;
        for(const auto& par:Grafico)
        {
            for(const float a:par)if(!FMath::IsFinite(a) || a< -15.f || a>75.f)return;
        }
        for(int32 indice=0;indice<Cantidad;++indice)
        {
            FInstante& q=Imagen[indice];
            float m[9];
            if(!Bloque(&q.Pts,4) || !Bloque(m,36) || !Bloque(&q.Bytes,4))return;
            for(const float a:m)if(!FMath::IsFinite(a) || a<0.f || a>1.f)return;
            if(q.Pts<0 || q.Pts>=Ticks || q.Bytes<16 || q.Bytes>NX*NY*5 || pos>Datos.Num()-q.Bytes)return;
            if((indice==0 && q.Pts!=0) || (indice && q.Pts<=Imagen[indice-1].Pts))return;
            q.Cursor=m[0];q.Inicio=pos;
            q.Posterior[0]=Punto(m[1],m[2]);q.Posterior[1]=Punto(m[3],m[4]);
            q.Septal[0]=Punto(m[5],m[6]);q.Septal[1]=Punto(m[7],m[8]);
            pos+=q.Bytes;
        }
        Valido=pos==Datos.Num();
    }
    int32 Indice(const FAstraAtlas& atlas) const
    {
        // El clip tiene tiempos variables de presentación. El cursor de la figura es otro reloj.
        const double ritmo=atlas.Capaz(TEXT("ecolento"))?.20:1.;
        const double ahora=FMath::Fmod(FMath::Max(0.,atlas.E.T)*ritmo*BaseTiempo,double(Ticks));
        int32 i=0;
        while(i+1<Cantidad && Imagen[i+1].Pts<=ahora)++i;
        return i;
    }
};
const FRegistro& Registro()
{
    static const FRegistro cine;
    return cine;
}

struct FRegion
{
    TArray<uint8> Pixeles;
    FUpdateTextureRegion2D Rect{0,0,0,0,NX,NY};
};
bool Subir(FAstraAtlas& atlas,const FRegistro& r,int32 indice)
{
    const FString clave=FString::Printf(TEXT("@cine-eco/%02d"),indice);
    if(atlas.IdFoto==clave && atlas.Foto.IsValid())return true;
    const FInstante& t=r.Imagen[indice];
    auto envio=MakeShared<FRegion,ESPMode::ThreadSafe>();
    envio->Pixeles.SetNumUninitialized(NX*NY*4);
    if(!FCompression::UncompressMemory(NAME_Zlib,envio->Pixeles.GetData(),envio->Pixeles.Num(),
        r.Datos.GetData()+t.Inicio,t.Bytes))return false;
    UTexture2D* textura=atlas.Foto.Get();
    if(!textura || !atlas.IdFoto.StartsWith(TEXT("@cine-eco/")) || !textura->GetResource())
    {
        const TConstArrayView64<uint8> vista(envio->Pixeles.GetData(),envio->Pixeles.Num());
        textura=UTexture2D::CreateTransient(NX,NY,PF_B8G8R8A8,NAME_None,vista);
        if(!textura)return false;
        atlas.Foto.Reset(textura);
        textura->SRGB=true;
        textura->NeverStream=true;
        textura->UpdateResource();
        atlas.PincelFoto.SetResourceObject(textura);
        atlas.PincelFoto.DrawAs=ESlateBrushDrawType::Image;
    }
    else
    {
        // El búfer y la región viven hasta terminar la copia en el hilo de render.
        textura->UpdateTextureRegions(0,1,&envio->Rect,NX*4,4,envio->Pixeles.GetData(),
            [envio](uint8*,const FUpdateTextureRegion2D*){(void)envio;});
    }
    atlas.IdFoto=clave;
    return true;
}

void Trazo(Pintor& p,const TArray<Punto>& linea,uint32 color,double grueso=2.,float opacidad=1.f)
{
    if(linea.Num()<2)return;
    TArray<Punto> pantalla;
    pantalla.Reserve(linea.Num());
    for(const Punto& q:linea)pantalla.Add(q*p.S);
    FSlateDrawElement::MakeLines(p.L,++p.Z,p.G.ToPaintGeometry(),pantalla,
        ESlateDrawEffect::None,AstraColor(color,opacidad),true,float(grueso*p.S));
}
void Aro(Pintor& p,Punto centro,double radio,uint32 color,double grueso=1.65)
{
    TArray<Punto> linea;
    linea.Reserve(21);
    for(int32 i=0;i<=20;++i)
    {
        const double alfa=2.*UE_DOUBLE_PI*i/20.;
        linea.Add(centro+radio*Punto(FMath::Cos(alfa),FMath::Sin(alfa)));
    }
    Trazo(p,linea,color,grueso);
}
void Indicador(Pintor& p,Punto centro,uint32 color)
{
    Aro(p,centro,4.5,FondoEco,3.2);
    Aro(p,centro,4.5,color,1.9);
}
struct FPlano
{
    double X,Y,An,Al;
    Punto En(Punto q)const{return {X+q.X*An,Y+q.Y*Al};}
};
FPlano Sector(Pintor& p,double x,double y,double ancho,double alto,double zoom,Punto pan)
{
    const double base=FMath::Min(ancho,alto*Proporcion),w=base*zoom,h=w/Proporcion;
    // Se mantienen visibles al menos 80 unidades del estudio aun si se arrastra muy lejos.
    pan.X=FMath::Clamp(pan.X,-.5*(ancho+w)+80.,.5*(ancho+w)-80.);
    pan.Y=FMath::Clamp(pan.Y,-.5*(alto+h)+80.,.5*(alto+h)-80.);
    p.Caja(x,y,ancho,alto,0x020507);
    p.Imagen(p.A.PincelFoto,x,y,ancho,alto,Proporcion,zoom,pan);
    return {x+.5*(ancho-w)+pan.X,y+.5*(alto-h)+pan.Y,w,h};
}



// Los calibradores se leen por fotograma en la consola, no son posiciones inventadas.
void Marca(Pintor& p,const FPlano& plano,const Punto* extremos,uint32 color,bool grande)
{
    const Punto a=plano.En(extremos[0]),b=plano.En(extremos[1]);
    if(grande)
    {
        const Punto u=(b-a).GetSafeNormal();
        const Punto n=Punto(-u.Y,u.X)*13.;
        Trazo(p,{a+n,a-n},color,1.85);
        Trazo(p,{b+n,b-n},color,1.85);
    }
    Indicador(p,a,color);Indicador(p,b,color);
}
void Haz(Pintor& p,const FPlano& plano,const FInstante& instante)
{
    const auto& e=p.A.E;
    if(e.Frase!=2 && e.Frase!=3)return;
    const Punto origen=plano.En({.50,.012});
    const double ciclo=FMath::Fmod(e.T/2.8,2.);
    const Punto hasta=plano.En(ciclo<1.?instante.Septal[0]:instante.Posterior[0]);
    const double avance=1.-FMath::Abs(2.*FMath::Frac(ciclo)-1.);
    Trazo(p,{origen,hasta},Verde,1.35,.59f);
    Aro(p,origen+avance*(hasta-origen),7.,Verde);
    Aro(p,origen+avance*(hasta-origen),11.,Verde,1.);
}

void Ampliacion(Pintor& p,const Punto* par,bool esTabique,bool activo,bool enfocado,
    double x,double y,double ancho,double alto)
{
    const uint32 color=esTabique?Lila:Arena;
    const FString nombre=esTabique?TEXT("B    Tabique interventricular"):TEXT("A    Pared posterior");
    p.Caja(x,y,ancho,alto,PanelEco);
    p.Caja(x,y,3.,alto,color,activo?1.f:.32f);
    p.Txt(x+17,y+7,nombre,14,activo?color:Neutro,true,ancho-42);
    if(!activo)
    {
        p.Txt(x+20,y+alto*.53,TEXT("Ampliación desactivada"),12,Neutro,false,ancho-42,1);
        return;
    }
    const double ix=x+8.,iy=y+36.,w=ancho-16.,h=alto-44.;
    const double aumento=FMath::Max(1.,FMath::Min(3.5,w/140.));
    const double tam=NX*aumento;
    const double base=FMath::Min(w,h*Proporcion);
    const Punto centro=(par[0]+par[1])*.5;
    const double u=FMath::Clamp(centro.X,w/(2.*tam),1.-w/(2.*tam));
    const Punto pan((.5-u)*tam,(.5-centro.Y)*tam/Proporcion);
    const FPlano vista=Sector(p,ix,iy,w,h,tam/base,pan);
    p.L.PushClip(FSlateClippingZone(p.Geo(ix,iy,w,h)));
    Marca(p,vista,par,color,true);
    if(!enfocado)p.Caja(ix,iy,w,h,FondoEco,.45f);
    p.L.PopClip();
}

void DosPlanos(Pintor& p,double x,double y,double ancho,double alto)
{
    // Sección final del capítulo. Un esquema independiente del cine y sin unidades.
    p.Caja(x,y,ancho,alto,PanelEco);
    p.Txt(x+19,y+17,TEXT("Volumen por dos planos"),18,Tiza,true,ancho-38.);
    p.Txt(x+19,y+49,TEXT("Esquema independiente del registro"),12,Neutro,false,ancho-38.);
    const double base=y+alto*.74,altura=alto*.47;
    for(int32 j=0;j<2;++j)
    {
        const double cx=x+ancho*(j?.74:.26);
        const double radio=FMath::Min(ancho*.16,altura*.36)*(j?.78:1.);
        const uint32 color=j?Verde:Arena;
        const auto Perfil=[&](double t)
        {
            return radio*FMath::Sqrt(FMath::Max(0.,1.-(1.-t)*(1.-t)))*(1.+.13*FMath::Sin(t*UE_DOUBLE_PI*1.37));
        };
        TArray<Punto> contorno;
        for(int32 i=-48;i<=48;++i)
        {
            const double t=FMath::Abs(i)/48.;
            contorno.Add({cx+(i<0?-1.:1.)*Perfil(t),base-altura*(1.-t)});
        }
        Trazo(p,contorno,color,2.6);
        for(int32 i=1;i<=20;++i)
        {
            const double t=i/20.;
            const double r=Perfil(t),cy=base-altura*(1.-t);
            const bool elegido=i==1+FMath::FloorToInt(20.*FMath::Frac(p.A.E.T*.14));
            p.Linea2(cx-r,cy,cx+r,cy,elegido?Tiza:color,elegido?3.:1.,elegido?1.f:.46f);
        }
        p.Txt(cx-ancho*.23,base+12.,j?TEXT("Dos cámaras"):TEXT("Cuatro cámaras"),13,color,true,ancho*.46,1);
    }
    p.Parrafo(x+16,y+alto-48.,ancho-32,TEXT("Se combinan dos contornos apicales para estimar cada disco."),11,Neutro,2,true);
}

void Detalle(Pintor& p,const FInstante& t,double x,double y,double ancho,double alto)
{
    const auto& e=p.A.E;
    if(e.Frase>=9){DosPlanos(p,x,y,ancho,alto);return;}
    p.Txt(x,y+2,TEXT("Dos regiones del mismo corte"),16,Tiza,true,ancho-4.);
    p.Txt(x,y+30,TEXT("Ampliaciones sincronizadas con las marcas originales"),11,Neutro,false,ancho-3.);
    const double altoPar=(alto-66.)*.5;
    Ampliacion(p,t.Septal,true,p.A.Capaz(TEXT("ecotabique")),e.Frase!=6,x,y+55.,ancho,altoPar);
    Ampliacion(p,t.Posterior,false,p.A.Capaz(TEXT("ecopared")),e.Frase!=5,x,y+66.+altoPar,ancho,altoPar);
}



void Ejemplo(Pintor& p,double x,double y,double ancho,double alto)
{
    p.Caja(x,y,ancho,alto,PanelEco);
    p.Txt(x+20,y+19,TEXT("Cómo se calcula el cambio"),17,Tiza,true,ancho-40.);
    p.Txt(x+20,y+53,TEXT("Ejemplo numérico independiente del cine"),12,Neutro,false,ancho-40.);
    const double crece=FMath::SmoothStep(.16,.63,p.A.E.Fase);
    for(int32 i=0;i<2;++i)
    {
        const double cy=y+alto*(i?.48:.28);
        p.Txt(x+20,cy-27.,i?TEXT("Al engrosarse"):TEXT("Al inicio"),12,Neutro,false,ancho-40.);
        const double base=(ancho-148.)/1.5;
        const double largo=base*(i?1.5:1.);
        p.Caja(x+20,cy,largo,25.,i?Trama:Arena);
        if(i)p.Caja(x+20,cy,base*(1.+.5*crece),25.,Verde);
        p.Txt(x+32+largo,cy,i?TEXT("15 mm"):TEXT("10 mm"),14,Tiza,true,88.);
    }
    p.Txt(x+20,y+alto*.68,TEXT("(15 − 10) / 10  ×  100"),18,Tiza,true,ancho-40.);
    p.Txt(x+20,y+alto*.81,TEXT("+50 %"),27,Verde,true,ancho-40.);
}
void Promedios(Pintor& p,double x,double y,double ancho,double alto)
{
    p.Caja(x,y,ancho,alto,PanelEco);
    p.Txt(x+19,y+16,TEXT("Resultados de 30 voluntarios"),17,Tiza,true,ancho-38.);
    p.Txt(x+19,y+47,TEXT("Nivel medio    /    Media ± desviación estándar"),12,Neutro,false,ancho-38.);
    for(int32 grupo=0;grupo<2;++grupo)
    {
        const double h0=y+alto*(grupo?.54:.20),largo=ancho-201.;
        p.Txt(x+19,h0,grupo?TEXT("Tiempo hasta el máximo"):TEXT("Engrosamiento máximo"),13,Tiza,true,ancho-38.);
        for(int32 region=0;region<2;++region)
        {
            const bool tabique=region==0;
            const bool visible=p.A.Capaz(tabique?TEXT("ecotabique"):TEXT("ecopared"));
            const uint32 color=tabique?Lila:Arena;
            const double cy=h0+alto*(tabique?.087:.175);
            const double valor=grupo?(tabique?333.:384.):(tabique?35.:50.);
            const double sd=grupo?(tabique?25.:38.):(tabique?15.:16.);
            const double factor=largo/(grupo?450.:70.);
            const double x0=x+51.;
            p.Txt(x+20,cy-8.,tabique?TEXT("B"):TEXT("A"),14,color,true);
            p.Caja(x0,cy,largo,9.,Trama);
            if(!visible)continue;
            p.Caja(x0,cy,valor*factor,9.,color);
            const double desde=x0+(valor-sd)*factor,hasta=x0+(valor+sd)*factor;
            p.Linea2(desde,cy-3.,hasta,cy-3.,Tiza,1.4);
            for(double tope:{desde,hasta})p.Linea2(tope,cy-8.,tope,cy+2.,Tiza,1.3);
            const FString texto=FString::Printf(TEXT("%.0f ± %.0f %s"),valor,sd,grupo?TEXT("ms"):TEXT("%"));
            p.Txt(x0+largo+11.,cy-8.,texto,13,color,true,124.);
        }
    }
    p.Txt(x+20,y+alto-54.,TEXT("B   Tabique"),12,Lila,true,.41*ancho);
    p.Txt(x+.43*ancho,y+alto-54.,TEXT("A   Pared posterior"),12,Arena,true,.53*ancho);
    p.Txt(x+20,y+alto-28.,TEXT("Yuan y col.   /   Tabla 2   /   Promedios del grupo"),11,Neutro,false,ancho-40.);
}
void Curvas(Pintor& p,const FRegistro& cine,const FInstante& t,double x,double y,double ancho,double alto)
{
    const auto& e=p.A.E;
    if(e.Frase==3){Ejemplo(p,x,y,ancho,alto);return;}
    if(e.Frase>=7 && e.Frase<=10){Promedios(p,x,y,ancho,alto);return;}
    p.Caja(x,y,ancho,alto,PanelEco);
    p.Txt(x+18,y+18,TEXT("Engrosamiento radial"),18,Tiza,true,ancho-36.);
    p.Txt(x+18,y+51,TEXT("Ejemplo individual    /    Curvas digitalizadas"),12,Neutro,false,ancho-36.);
    const double x0=x+70.,y0=y+102.,w=ancho-94.,h=alto-232.;
    const auto Fila=[=](double valor){return y0+h*(50.-valor)/57.;};
    for(int32 i=0;i<5;++i)
    {
        const double xx=x0+w*.25*i;
        p.Linea2(xx,y0,xx,y0+h,Trama,.84);
    }
    for(double nivel:{0.,25.,50.})
    {
        const double yy=Fila(nivel);
        p.Txt(x+4.,yy-10.,FString::Printf(TEXT("%.0f %%"),nivel),11,Neutro,false,55.,2);
        p.Linea2(x0,yy,x0+w,yy,nivel>0.?Trama:Neutro,1.);
    }
    const double pos=x0+t.Cursor*w;
    p.Linea2(pos,y0-9.,pos,y0+h,Verde,1.8,.86f);
    p.Txt(x0,y0+h+7.,TEXT("Inicio"),11,Neutro);
    p.Txt(x0,y0+h+7.,TEXT("Avance del registro"),11,Neutro,false,w,1);
    p.Txt(x0,y0+h+7.,TEXT("Fin"),11,Neutro,false,w,2);
    for(int32 i=0;i<2;++i)
    {
        const bool tabique=i==1;
        const bool activo=p.A.Capaz(tabique?TEXT("ecotabique"):TEXT("ecopared"));
        const uint32 color=tabique?Lila:Arena;
        const bool resalta=(tabique && e.Frase==5)||(!tabique && e.Frase==6);
        const double yy=y+alto-(tabique?87.:54.);
        p.Caja(x+19.,yy+5.,8.,13.,color,activo?1.f:.25f);
        p.Txt(x+39.,yy,tabique?TEXT("B    Tabique"):TEXT("A    Pared posterior"),13,activo?color:Neutro,true,ancho-156.);
        if(!activo)continue;
        TArray<Punto> linea;
        linea.Reserve(Muestras);
        int32 pico=0;
        for(int32 k=0;k<Muestras;++k)
        {
            const double v=cine.Grafico[k][i];
            if(v>cine.Grafico[pico][i])pico=k;
            linea.Add({x0+w*k/(Muestras-1.),Fila(v)});
        }
        Trazo(p,linea,color,resalta?3.4:2.25,resalta || (e.Frase!=5 && e.Frase!=6)?1.f:.43f);
        if(resalta)Aro(p,linea[pico],8.4,color,1.8);
        const int32 indice=FMath::Clamp(FMath::RoundToInt32(t.Cursor*(Muestras-1)),0,Muestras-1);
        Indicador(p,linea[indice],color);
        const double v=cine.Grafico[indice][i];
        p.Txt(x+ancho-129.,yy,FString::Printf(TEXT("%.0f %%"),FMath::Abs(v)<.5?0.:v),14,color,true,109.,2);
    }
    p.Txt(x+19.,y+alto-24.,TEXT("Valores aproximados del gráfico original"),10,Neutro,false,ancho-38.);
}
}



void FAstraAtlas::Ecografia()
{
    const auto& cine=AstraEcoReal::Registro();
    if(!cine.Valido || !AstraEcoReal::Subir(*this,cine,cine.Indice(*this)))
    {
        Foto.Reset();
        PincelFoto.SetResourceObject(nullptr);
        IdFoto.Reset();
    }
}

void FAstraPintor::PintarEco(double Iz,double T,double An,double B)
{
    using namespace AstraEcoReal;
    const FRegistro& cine=Registro();
    Caja(Iz,T,An,B-T,FondoEco);
    if(!cine.Valido || !A.Foto.IsValid())
    {
        Txt(Iz+20.,T+.45*(B-T),TEXT("Secuencia ecográfica no disponible"),16,Tiza,true,An-40.,1);
        return;
    }
    const bool analisis=A.Cap().Id==TEXT("eco_pared");
    const bool lento=A.Capaz(TEXT("ecolento"));
    const bool capas=A.VerCapas;
    const int32 indice=cine.Indice(A);
    const FInstante& instante=cine.Imagen[indice];
    const double y=T+(A.VistaLimpia?114.:60.);
    const double pie=B-(A.VistaLimpia?41.:74.);
    const double alto=pie-y;
    const double x=Iz+25.;
    const double margen=28.;
    const double ancho=capas?FMath::Min(An*.514,An-500.):An-50.;
    const double der=x+ancho+margen,anchoDer=Iz+An-25.-der;
    const FPlano vista=Sector(*this,x,y,ancho,alto,A.Zoom,A.MoverFoto);
    L.PushClip(FSlateClippingZone(Geo(x,y,ancho,alto)));
    if(capas)
    {
        if(!analisis)Haz(*this,vista,instante);
        if(A.Capaz(TEXT("ecotabique")))Marca(*this,vista,instante.Septal,Lila,false);
        if(A.Capaz(TEXT("ecopared")))Marca(*this,vista,instante.Posterior,Arena,false);
    }
    Caja(x+8.,y+8.,139.,27.,FondoEco,.91f);
    Txt(x+17.,y+13.,lento?TEXT("Cine real   /   0,20 ×"):TEXT("Cine real   /   1,00 ×"),11,Verde,true,123.);
    Caja(x+ancho-100.,y+8.,92.,27.,FondoEco,.91f);
    Txt(x+ancho-96.,y+13.,FString::Printf(TEXT("%02d  /  %d"),indice+1,Cantidad),11,Neutro,true,84.,1);
    L.PopClip();
    if(capas)
    {
        if(analisis)Curvas(*this,cine,instante,der,y,anchoDer,alto);
        else Detalle(*this,instante,der,y,anchoDer,alto);
    }
    const double yy=pie+10.;
    if(!A.VistaLimpia)
    {
        Boton(x,yy,138.,31.,TEXT("Cámara lenta"),TEXT("capa.ecolento"),lento,11);
        if(capas)
        {
            Boton(x+144.,yy,131.,31.,TEXT("B   Tabique"),TEXT("capa.ecotabique"),A.Capaz(TEXT("ecotabique")),11);
            Boton(x+281.,yy,168.,31.,TEXT("A   Pared posterior"),TEXT("capa.ecopared"),A.Capaz(TEXT("ecopared")),11);
        }
        Txt(x+463.,yy+6.,TEXT("Rueda para ampliar    /    Arrastrá para desplazar"),11,Neutro,false,An-517.,2);
    }
    const FString credito=analisis?
        TEXT("Yuan y col.   /   Cardiovascular Ultrasound, 2014   /   Suplemento 2   /   CC BY 2.0   /   Recorte y curvas redibujadas"):
        TEXT("Yuan y col.   /   Cardiovascular Ultrasound, 2014   /   Suplemento 2   /   CC BY 2.0   /   Recorte y ampliaciones");
    Txt(x,B-25.,credito,10,Neutro,false,An-50.,1);
}

