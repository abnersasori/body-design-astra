#include "AstraEstudioCorazon.h"
#include "AstraPantalla.h"
#include "AstraMedicionSangre.h"
#include "AstraRelato.h"
#include "AstraCoronariaOCT.h"
#include "AstraRelajacion.h"
#include "AstraAcinoEntrada.h"
#include "AstraLecturaCaV.h"
#include "Engine/Texture2D.h"

using CPanel=FAstraEstudioCorazon;
namespace PanelAstraC {
using PA=FAstraPintor;
static constexpr uint32 Noche=0x08141F,Borde=0x213D4D,Turquesa=0x76E0CE,Azul=0x95BFF3,Coral=0xFE9B85,Oro=0xF5BF83;
static const TCHAR* Grupos[]={TEXT("Anatomía"),TEXT("Funcionamiento"),TEXT("Diagnóstico"),TEXT("Patologías"),TEXT("Farmacología")};
static FString Numero(double a,int dig=1){
    return FString::Printf(TEXT("%.*f"),dig,a).Replace(TEXT("."),TEXT(","));
}
static FString Instante(double t){
    int s=FMath::Max(0,int(t));
    return s>=3600?FString::Printf(TEXT("%d:%02d:%02d"),s/3600,(s/60)%60,s%60):FString::Printf(TEXT("%02d:%02d"),s/60,s%60);
}
static void Marca(PA& p,double x,double y,double r,uint32 color){
    p.Caja(x-r-1.,y-r-1.,r*2.+2.,2.*r+2.,0x06101A,.85f);
    p.Caja(x-r,y-r,2.*r,2.*r,color);
}
static void Deslizar(PA& p,double x,double y,double w,double u,FString nombre,FString valor,FString accion,bool film){
    u=FMath::Clamp(u,0.,1.);
    p.Txt(x,y,nombre,11.8,PA::Gris,false,w*.65);
    p.Txt(x+w*.65,y,valor,12.3,Turquesa,true,w*.35,2);
    p.Caja(x,y+33.,w,4.,PA::Linea);
    if(u>0.)p.Caja(x,y+33.,w*u,4.,Turquesa);
    if(!film){
        p.Caja(x+w*u-4.,y+25.,8.,20.,Turquesa);
        p.Hit(x,y+16.,w,35.,TEXT("ver.cor.aj.")+accion);
    }
}
static void Dato(PA& p,double x,double y,double w,FString nombre,FString valor,uint32 color=PA::Blanco){
    p.Txt(x,y,nombre,12.2,PA::Gris,false,w*.62);
    p.Txt(x+w*.62,y,valor,12.5,color,true,.38*w,2);
}
static void Foto(PA& p,UTexture2D* tex,double x,double y,double w,double h,bool panel=false,double aumento=1.){
    if(!tex||tex->GetSizeY()<1){
        p.Parrafo(x+18.,y+24.,w-36.,TEXT("La imagen no se pudo abrir. Consultá la fuente en la ficha."),13.,PA::Oro,4);return;
    }
    FSlateBrush b;b.SetResourceObject(tex);b.DrawAs=ESlateBrushDrawType::Image;
    if(panel)b.SetUVRegion(FBox2f(FVector2f(.503764f,0.f),FVector2f(.747177f,.490518f)));
    const double asp=double(tex->GetSizeX())/tex->GetSizeY()*(panel?.243413/.490518:1.);
    p.Imagen(b,x,y,w,h,asp,aumento);
}
// Panel C de Sheng et al., fig. 1. El recorte va de (803,0) a (1191,388)
// sobre los 1594 x 791 píxeles del JPEG original. Los símbolos blancos son de
// los autores. Las coordenadas sirven solo para la lectura de esa imagen.
// El mismo factor amplía la foto y proyecta la guía, sin deformar el registro.
static void GuiaOCT(PA& p,double x,double y,double u,double zoom,int paso,double f){
    const uint32 tono=paso==1?Turquesa:paso==2?Oro:Azul;
    const bool flecha=paso==2&&f>=3.&&f<4.78;
    const FString etiqueta=paso==1?TEXT("Sonda"):paso==2?(flecha?TEXT("Flecha"):TEXT("Abertura")):TEXT("Cavidad");
    const double t=flecha?FMath::SmoothStep(3.6,4.62,f):1.;
    const double rx=paso==1?967.:paso==2?FMath::Lerp(998.,1002.,t):1020.;
    const double ry=paso==1?228.:paso==2?FMath::Lerp(225.,196.,t):153.;
    const double r=(paso==1?27.:paso==2?FMath::Lerp(12.,24.,t):16.)*u*zoom/388.;
    const double cx=x+u*(.5+(rx-997.)*zoom/388.);
    const double cy=y+u*(.5+(ry-194.)*zoom/388.);
    const double tip=FMath::Min(12.6,u*.049);
    const double bw=p.Mide(etiqueta,tip,true)+20.;
    const double bx=paso==1?x+u*.042:x+u*.958-bw;
    const double by=y+u*(paso==1?.855:paso==2?.684:.045);
    const double dx=bx+bw*.5-cx,dy=by+13.-cy;
    const double d=FMath::Max(1.,FMath::Sqrt(dx*dx+dy*dy));
    for(int j=0;j<2;++j){
        const uint32 color=j?tono:0x020509;
        const double grosor=j?1.65:3.65;
        p.Linea2(cx+r*dx/d,cy+r*dy/d,bx+bw*.5,by+13.,color,grosor);
        for(int i=0;i<48;++i){
            const double a=UE_DOUBLE_TWO_PI*i/48.,b=UE_DOUBLE_TWO_PI*(i+1)/48.;
            p.Linea2(cx+r*FMath::Cos(a),cy+r*FMath::Sin(a),cx+r*FMath::Cos(b),cy+r*FMath::Sin(b),color,grosor);
        }
    }
    p.Caja(bx,by,bw,26.,0x071522,.985f);
    p.Caja(bx,by,2.,26.,tono);
    p.Txt(bx+7.,by+4.5,etiqueta,tip,tono,true,bw-14.,1);
}

// Orientación didáctica de una célula marcapasos. La tira del ECG procede de otro módulo.
static void Marcapasos(PA& p,double x,double y,double w,double instante){
    constexpr double alto=149.;
    p.Caja(x,y,w,alto,0x06121E,.97f);
    auto valor=[](double t){
        // La abscisa se inicia antes de la descarga del nodo y termina después de la siguiente.
        if(t<.04)return .32+.54*FMath::SmoothStep(-.033,.04,t);
        if(t<.27)return .86-.8*FMath::SmoothStep(.04,.27,t);
        if(t<.767){
            const double u=(t-.27)/.497;
            return .06+.26*(.25*u+.75*u*u);
        }
        return .32+.54*FMath::SmoothStep(.767,.84,t);
    };
    const auto sx=[&](double t){return x+19.+(w-38.)*(t+.033)/.873;};
    const auto sy=[&](double v){return y+alto-15.-v*(alto-37.);};
    const double umbral=sy(.32);
    for(double j=x+14.;j<x+w-18.;j+=12.)p.Linea2(j,umbral,j+5.,umbral,Oro,1.,.75f);
    p.Txt(x+w*.42,umbral-28.,TEXT("Umbral"),10.5,Oro,true,w*.49);
    p.Txt(x+8.,y+6.,TEXT("+"),12.,PA::Gris,true,22.);
    p.Txt(x+8.,y+alto-23.,TEXT("−"),12.,PA::Gris,true,22.);
    for(int j=0;j<190;++j){
        const double t=-.033+.873*j/190.,b=t+.873/190.;
        p.Linea2(sx(t),sy(valor(t)),sx(b),sy(valor(b)),t<.04||t>.767?Oro:t<.27?Azul:Turquesa,2.5);
    }
    // El cursor coincide con el destello que comienza en el origen de la vía de conducción.
    const double q=instante;
    const double px=sx(q),py=sy(valor(q));
    p.Linea2(px,y+9.,px,y+alto-8.,PA::Blanco,1.,.7f);
    Marca(p,px,py,4.,PA::Blanco);
}
static FString Lugar(const FString& url){
    FString nombre=url;nombre.RemoveFromStart(TEXT("https://"));nombre.RemoveFromStart(TEXT("http://"));nombre.RemoveFromStart(TEXT("www."));
    int32 i;if(nombre.FindChar(TCHAR('/'),i))nombre=nombre.Left(i);
    if(nombre.Contains(TEXT("openstax")))return TEXT("OpenStax   /   Anatomía y fisiología");
    if(nombre.Contains(TEXT("rcsb")))return TEXT("RCSB   /   Protein Data Bank");
    if(nombre.Contains(TEXT("pubmed")))return TEXT("PubMed   /   Referencia del artículo");
    if(nombre.Contains(TEXT("pmc.ncbi")))return TEXT("PubMed Central   /   Texto completo");
    if(nombre.Contains(TEXT("zenodo")))return TEXT("Zenodo   /   Datos");
    if(nombre.Contains(TEXT("physionet")))return TEXT("PhysioNet   /   Registros originales");
    if(nombre.Contains(TEXT("ncbi")))return TEXT("NCBI Bookshelf   /   Lectura");
    if(nombre.Contains(TEXT("perlego")))return TEXT("Perlego   /   Libro");
    if(nombre==TEXT("doi.org"))return TEXT("Publicación original   /   DOI");
    return nombre;
}
}
void CPanel::Marcadores(P& p,D& d,const Ventana& v,bool film){
    using namespace PanelAstraC;
    auto& f=*d.Libro;
    if(!film)p.Hit(v.X,v.Y,v.W,v.H,TEXT("ver.girar"));
    if(Rotulos){
        // El orden vertical nace de las proyecciones para no cruzar llamadas.
        for(int lado:{-1,1}){
            TArray<int> filas;
            for(int i=0;i<f.Anclas.Num();i++){
                if(!f.Pantalla.IsValidIndex(i))continue;
                const FVector2D q=f.Pantalla[i];
                if(q.X<v.X+8.||q.Y<v.Y+11.||q.X>v.X+v.W-8.||q.Y>v.Y+v.H-12.)continue;
                int s=q.X<Eje.X?-1:1;
                if(FMath::Abs(q.X-Eje.X)<v.W*.108)s=f.Anclas[i].Lado<0?-1:1;
                if(s==lado)filas.Add(i);
            }
            filas.Sort([&](int i,int j){return f.Pantalla[i].Y<f.Pantalla[j].Y;});
            const double alto=film?40.:36.;
            const bool panelTC=AcinoListo&&lado>0&&FraseContinua>=7.30&&FraseContinua<8.72;
            const double ini=v.Y+(panelTC?v.H*.424:24.),tope=v.Y+v.H-(lado>0||film?86.:75.); // Reservar la banda del punto de vista y la escala.
            const int maximo=FMath::Max(1,int((tope-ini)/(alto+5.)));
            if(filas.Num()>maximo){
                // Al saturarse la columna, priorizar la pieza que explica la narración.
                for(int j=maximo;j<filas.Num();j++){
                    const auto& t=f.Anclas[filas[j]].Texto;
                    if(t==Senalado||t==Pieza){filas[maximo-1]=filas[j];break;}
                }
                filas.SetNum(maximo);
            }
            double base=ini;
            for(int j=0;j<filas.Num();j++){
                const int i=filas[j];const auto& m=f.Anclas[i];const auto q=f.Pantalla[i];
                const double letra=film?13.8:12.;
                const double tw=FMath::Clamp(p.Mide(m.Texto,letra,true)+27.,72.,v.W*(Es(TEXT("clinica"))?.307:.222));
                const double x=lado<0?v.X+7.:v.X+v.W-tw-7.;
                const double y=FMath::Clamp(q.Y+(q.Y-Eje.Y)*.42,base,tope-(filas.Num()-1-j)*(alto+5.));
                base=y+alto+5.;
                const bool elegido=Pieza==m.Texto||(((d.Relato&&!d.Libro->Libre)||(ConRecorrido()&&FraseLocal>=0))&&Senalado==m.Texto);
                const uint32 color=elegido?Oro:m.Color;
                const double e=lado<0?x+tw:x;
                const double b=e-lado*FMath::Min(41.,.28*FMath::Abs(e-q.X));
                const bool encima=q.X>=x-6.&&q.X<=x+tw+6.&&FMath::Abs(q.Y-y)<alto*.77;
                if(encima&&!elegido){Marca(p,q.X,q.Y,3.,color);if(!film)p.Hit(q.X-12.,q.Y-12.,24.,24.,TEXT("ver.cor.id.")+FString::FromInt(i));continue;}
                p.Linea2(q.X,q.Y,b,y,color,elegido?2.25:1.25,elegido?1.f:.75f);
                p.Linea2(b,y,e,y,color,1.25,.85f);
                Marca(p,q.X,q.Y,elegido?4.5:3.,color);
                p.Caja(x,y-alto*.5,tw,alto,Noche,.952f);p.Caja(lado<0?x:x+tw-3.,y-alto*.5,3.,alto,color);
                p.Txt(x+10.,y-letra*.84,m.Texto,letra,elegido?Oro:P::Blanco,true,tw-20.,1);
                if(!film){
                    const FString k=TEXT("ver.cor.id.")+FString::FromInt(i);
                    p.Hit(x,y-alto*.5,tw,alto,k);p.Hit(q.X-11.,q.Y-11.,22.,22.,k);
                }
            }
        }
    }
    if(Rotulos&&VerParche&&Corte.Modelo){
        const auto& muestra=Corte.Modelo->En(Latido);
        const double esc=FMath::Min(122.,.151*v.H)/FMath::Max(10.,FMath::Max(muestra.P[0],muestra.P[1]));
        const double alfa=film?FMath::SmoothStep(3.2,3.62,FraseContinua)*(1.-FMath::SmoothStep(6.82,7.1,FraseContinua)):1.;
        // Los dos vectores se refieren a la misma región de la hoja anterior.
        // Longitudes relativas a una escala común. Punta orientada hacia la hoja.
        for(int j=0;j<2;++j){
            const auto dir=NormalParche*(j?-1.:1.);
            const FVector2D ort(-dir.Y,dir.X);
            const auto b=Parche+dir*8.,a=b+dir*(muestra.P[j]*esc);
            const double punta=FMath::Min(13.,.45*(b-a).Size());
            for(int i=0;i<2;++i){
                const uint32 col=i?(j?Coral:Turquesa):Noche;
                p.Linea2(a.X,a.Y,b.X,b.Y,col,i?4.:7.,float(alfa));
                for(int k:{-1,1}){
                    const auto q=b+(dir+ort*(.64*k))*punta;
                    p.Linea2(b.X,b.Y,q.X,q.Y,col,i?4.:7.,float(alfa));
                }
            }
        }
        p.Caja(Parche.X-4.,Parche.Y-4.,8.,8.,Oro,float(alfa));
    }
    if(Actual==22&&Hemoglobina&&((d.Relato&&!d.Libro->Libre)?FraseContinua>=14.&&FraseContinua<18.:VistaCiclo==7))return;
    if(Actual==30&&FraseContinua>=23.12&&FraseContinua<24.)return;
    const bool um=Es(TEXT("canal"))||Hemoglobina||MuestraAire;
    const double micro=um?Campo:Campo*1.e4;
    const double objetivo=micro*.12;
    if(objetivo>0.){
        double u=FMath::Pow(10.,FMath::FloorToDouble(FMath::LogX(10.,objetivo)));
        double n=objetivo/u>=5.?5.*u:objetivo/u>=2.?2.*u:u;
        double bw=n/micro*v.H;
        FString titulo=n>=9999.999?Numero(n/1.e4,0)+TEXT(" cm"):n>=999.999?Numero(n/1.e3,0)+TEXT(" mm"):n>=.99999?Numero(n,0)+TEXT(" µm"):Numero(n*1.e3,n>=.000999?0:1)+TEXT(" nm");
        double x=v.X+v.W-FMath::Max(94.,bw+28.)-6.,y=v.Y+v.H-53.;
        const double aw=FMath::Max(94.,bw+28.);
        p.Caja(x,y,aw,46.,Noche,.85f);
        p.Txt(x+2.,y+3.,titulo,11.6,P::Blanco,true,aw-4.,1);
        p.Caja(x+(aw-bw)*.5,y+33.,bw,2.,P::Blanco);
        for(int i:{-1,1})p.Caja(x+aw*.5+bw*.5*i,y+28.,1.5,7.,P::Blanco);
    }
}
void CPanel::Graficas(P& p,double x,double y,double w,double h){
    using namespace PanelAstraC;
    if(!Corte.Modelo||h<46.)return;
    const auto& mod=*Corte.Modelo;
    const auto& muestra=mod.En(Latido);
    const double li=x+32.,an=w-40.;
    p.Caja(x,y,w,h,0x07131D,.96f);
    if(Actual>=17&&Actual<=21){
        const double l=y+7.,alto=h-14.;
        auto marcar=[&](double a,double b){
            p.Caja(li+an*a/800.,l,an*(b-a)/800.,alto,0x50667E,.25f);
        };
        switch(Actual){
        case 17:marcar(0.,45.);marcar(573.,800.);break;
        case 18:marcar(45.,174.);break;
        case 19:marcar(174.,261.);break;
        case 20:marcar(261.,452.);break;
        case 21:marcar(452.,573.);if(FraseContinua>=8.&&FraseContinua<10.)marcar(174.,261.);break;
        }
    }
    for(int i=0;i<3;i++){
        double q=y+11.+(h-22.)*i*.5;
        p.Linea2(li,q,li+an,q,P::Linea,1.);
        p.Txt(x+1.,q-8.,FString::FromInt(140-70*i),9.6,P::Gris,false,26.,2);
    }
    for(int fase=0;fase<3;fase++){
        const uint32 col[]={Turquesa,Coral,Azul};
        auto altura=[&](int i){
            double z=mod.Pasos[FMath::Min(799,i*4)].P[fase];
            return y+h-11.-(h-22.)*FMath::Clamp(z/140.,0.,1.);};
        double ant=altura(0);
        for(int j=1;j<=200;j++){
            const double q=altura(j);
            p.Linea2(li+an*(j-1)/200.,ant,li+an*j/200.,q,col[fase],1.65);ant=q;
        }
    }
    const double aguja=li+an*(muestra.Tiempo/.8);
    p.Linea2(aguja,y+3.,aguja,y+h-3.,P::Blanco,1.6,.9f);
    const uint32 colores[]={Turquesa,Coral,Azul};
    for(int i=0;i<3;++i){
        const double q=y+h-11.-(h-22.)*FMath::Clamp(muestra.P[i]/140.,0.,1.);
        Marca(p,aguja,q,3.2,colores[i]);
    }
}



void CPanel::Instrumento(P& p,double x,double y,double w,double h,bool film){
    using namespace AstraCoronariaFocal;
    using namespace PanelAstraC;
    const double u=FMath::Min(w,h-203.);
    const bool cabe=OCTLegible(Trauma,PlanoOCT);
    const int n=N().Nivel;
    const bool real=ImagenReal;
    const bool optica=cabe&&!Anatomia;
    p.Txt(x,y,real?TEXT("OCT   /   PACIENTE PUBLICADO"):optica?TEXT("OCT   /   SIMULACIÓN"):TEXT("CORTE   /   MISMO MODELO"),11.,Turquesa,true,w);
    p.Caja(x+(w-u)/2.,y+38.,u,u,0x05090D);
    const bool guiada=real&&n==3&&FraseLocal>=0;
    const double f=guiada?FraseContinua:-1.;
    const int paso=real?(guiada?(f<2.?0:f<3.34?1:f<6.?2:f<8.88?3:0):VentanaOCT):0;
    const bool lecturaDoble=guiada&&f>=7.&&f<8.88;
    const double zoom=guiada?1.+.78*FMath::SmoothStep(1.63,2.43,f)*(1.-FMath::SmoothStep(8.53,9.31,f)):paso?1.78:1.;
    const double izq=x+(w-u)/2.,alto=y+38.;
    UTexture2D* original=real?OCTReferencia():nullptr;
    Foto(p,real?original:optica?OCTModelo(Trauma,PlanoOCT):OCTAnatomia(Trauma,PlanoOCT),izq,alto,u,u,real,zoom);
    if(original&&paso){
        GuiaOCT(p,izq,alto,u,zoom,paso,f);
        if(lecturaDoble)GuiaOCT(p,izq,alto,u,zoom,2,f);
    }
    const double a=y+u+48.;
    FString lectura;
    if(real){
        lectura=TEXT("Sheng y cols. · Fig. 1C · CC BY 4.0. Caso independiente. ");
        lectura+=lecturaDoble?TEXT("La abertura comunica el paso de la sangre con la cavidad de la placa."):
            paso==1?TEXT("Estos anillos pertenecen a la sonda óptica. Buscá la pared más afuera."):
            paso==2?TEXT("La flecha blanca apunta a la interrupción de la cubierta de la placa."):
            paso==3?TEXT("El asterisco señala una cavidad de la placa que comunica con la luz arterial."):
            guiada||film?TEXT("Los símbolos blancos pertenecen a la publicación original."):
            TEXT("Elegí un detalle. Volvé a pulsarlo para ver el campo completo.");
    }
    const FString limite=real?lectura:
        !cabe?TEXT("La sonda virtual no cabe en esta sección. Se muestra la anatomía del modelo."):
        n==0?TEXT("Seguí el espacio abierto hasta la pared. La línea en el vaso señala el plano que ves de frente."):
        n==1?TEXT("En el corte, buscá la cubierta entre el interior del vaso y la zona de la placa."):
        TEXT("Buscá una discontinuidad de la cubierta y una cavidad comunicada con la luz del vaso.");
    p.Parrafo(x,a,w,limite,12.3,P::Gris,4);
    if(!film){
        double t=w/3.;
        for(int i=0;i<3;i++)p.Boton(x+i*t,y+h-76.,t-5.,34.,i==0?TEXT("Anatomía"):i==1?TEXT("OCT virtual"):TEXT("Caso real"),
            i==2?TEXT("ver.cor.real"):i==1?TEXT("ver.cor.simular"):TEXT("ver.cor.anatomia"),real?i==2:i==int(optica),11.3);
        if(real&&original)for(int i=1;i<=3;++i)
            p.Boton(x+(i-1)*t,y+h-36.,t-5.,32.,i==1?TEXT("1  Sonda"):i==2?TEXT("2  Borde"):TEXT("3  Cavidad"),
                TEXT("ver.cor.lecturaoct.")+FString::FromInt(i),paso==i|| (lecturaDoble&&i==2),11.);
        if(!real)for(int i=-1;i<=1;i++)p.Boton(x+(i+1)*t,y+h-36.,t-5.,32.,i<0?TEXT("Distal"):i>0?TEXT("Proximal"):TEXT("Lesión"),
            TEXT("ver.cor.oct.")+FString::FromInt(i),PlanoOCT==i,11.);
    }else p.Txt(x,y+h-49.,real?TEXT("Medición óptica en un caso publicado"):TEXT("Campo de 3,5 mm   ·   modelo didáctico"),12.,Oro,false,w);
}
void CPanel::Panel(P& p,D& d,const Ventana& v,bool film){
    using namespace PanelAstraC;
    const auto& n=N();
    const double left=v.X+v.W+3.,x=left+21.,w=v.Panel-41.;
    p.Caja(left,v.Y,v.Panel+v.X-3.,v.H,0x0A1825,.992f);
    p.Caja(left,v.Y,1.2,v.H,Borde);
    double y=v.Y+20.,fin=v.Y+v.H-16.;
    if(Es(TEXT("oct"))){Instrumento(p,x,y,w,fin-y,film);return;}
    if(!film){
        p.Txt(x,y,TEXT("QUÉ MIRAR"),11.,Turquesa,true,w);y+=29.;
        y=p.Parrafo(x,y,w,n.Pregunta,16.3,P::Blanco,3,false,true)+9.;
        y=p.Parrafo(x,y,w,n.Corto,13.15,P::Gris,5)+15.;
    }else{
        y=p.Parrafo(x,y,w,n.Pregunta,17.6,P::Blanco,3,false,true)+18.;
    }
    p.Caja(x,y,w,1.,Borde);y+=19.;
    const auto subtitulo=[&](FString s){p.Txt(x,y,s,11.,Turquesa,true,w);y+=27.;};
    const auto dato=[&](FString a,FString b,uint32 c=P::Blanco){Dato(p,x,y,w,a,b,c);y+=27.;};
    const auto ajuste=[&](double q,FString a,FString b,FString k){
        Deslizar(p,x,y,w,q,a,b,k,film);y+=59.;
    };
    auto barra=[&](FString t0,FString k0,bool b0,FString t1,FString k1,bool b1){
        if(film)return;
        double z=(w-7.)*.5;
        p.Boton(x,y,z,35.,t0,TEXT("ver.cor.")+k0,b0,11.5);
        p.Boton(x+z+7.,y,z,35.,t1,TEXT("ver.cor.")+k1,b1,11.5);y+=44.;
    };
    if(!film&&(Es(TEXT("venas"))||Es(TEXT("plaqueta"))||Es(TEXT("farmaco")))&&n.Frases.Num()){
        const FString pos=FraseLocal<0?TEXT("Libre"):FString::FromInt(FraseLocal+1)+TEXT(" / ")+FString::FromInt(n.Frases.Num());
        ajuste(FraseLocal<0?0.:FraseContinua/(n.Frases.Num()-.01),TEXT("Explorar la clase"),pos,TEXT("momento"));
        if(Es(TEXT("venas"))&&n.Nivel==0){
            barra(TEXT("Bronquios"),TEXT("muestra.587"),FraseLocal>=4&&FraseContinua<6.8,
                  TEXT("Alvéolos"),TEXT("muestra.805"),AcinoListo);
            barra(TEXT("Barrera"),TEXT("muestra.1048"),MuestraAire&&!AcinoListo&&!Hemoglobina,
                  TEXT("Hemoglobina"),TEXT("muestra.1198"),Hemoglobina);
        }
    }
    if(Es(TEXT("xa"))&&VistaXa>=0){
        subtitulo(TEXT("ESTRUCTURA EXPERIMENTAL   /   2P16"));
        dato(TEXT("Método"),TEXT("Rayos X"),Turquesa);
        dato(TEXT("Resolución"),TEXT("2,30 Å"));
        dato(TEXT("Fármaco"),TEXT("Apixabán"),Oro);
        const TCHAR* detalle[]={TEXT("El apixabán aparece en dorado, unido al dominio que corta la protrombina. La forma procede de un cristal del complejo."),
            TEXT("La molécula curvada ocupa los bolsillos S1 y S4. Esa posición dificulta el acceso del sustrato al sitio activo."),
            TEXT("Entre el oxígeno O3 y el nitrógeno de la glicina 216 hay unos 0,29 nm. La distancia es compatible con un puente de hidrógeno.")};
        y=p.Parrafo(x,y+11.,w,detalle[VistaXa],14.,P::Blanco,6)+21.;
        barra(TEXT("Proteína"),TEXT("xa.0"),VistaXa==0,TEXT("Sitio activo"),TEXT("xa.1"),VistaXa==1);
        barra(TEXT("Contacto"),TEXT("xa.2"),VistaXa==2,TEXT("Volver al esquema"),TEXT("xa.-1"),false);
        p.Parrafo(x,y+6.,w,TEXT("La posición de unión procede de la estructura. El recorrido de cámara solo cambia el punto de vista."),12.8,P::Gris,4);
    }else if(Es(TEXT("venas"))){
        subtitulo(TEXT("SEGUÍ UNA VENA"));
        const int sel=FraseLocal>=0?-1:Vena;
        barra(TEXT("Sup. izquierda"),TEXT("vena.0"),sel==0,TEXT("Inf. izquierda"),TEXT("vena.1"),sel==1);
        barra(TEXT("Sup. derecha"),TEXT("vena.2"),sel==2,TEXT("Inf. derecha"),TEXT("vena.3"),sel==3);
        const FString leyenda=AcinoListo?TEXT("Corte de otro pulmón humano. El gris es la señal medida. El borde coloreado es una estimación."):
            MuestraAire?TEXT("Modelo didáctico de la barrera. La estructura molecular se basa en la hemoglobina humana 2DN1."):
            n.Nivel==2?TEXT("En la cara interna del pulmón, buscá la vena inferior entre el bronquio y el ligamento."):
            TEXT("Vista posterior. Seguí una rama del pulmón hasta la pared de la aurícula izquierda.");
        if(fin-y>92.)y=p.Parrafo(x,y,w,leyenda,12.35,P::Gris,FMath::Clamp(int((fin-y-72.)/22.),1,5))+8.;
    }else if(Corte.Modelo&&(Es(TEXT("ciclo"))||Es(TEXT("corte"))||Es(TEXT("pulso"))||Es(TEXT("lesion")))){
        const auto& z=Corte.Modelo->En(Latido);const auto& r=Corte.Modelo->R;
        if(Es(TEXT("pulso"))&&n.Nivel<2&&!Exterior){
            const double t=z.Tiempo;
            if(n.Nivel==0){
                subtitulo(TEXT("NODO SINUSAL   /   VOLTAJE RELATIVO"));
                Marcapasos(p,x,y,w,t);y+=164.;
                const FString s=t<.04||t>.767?TEXT("Comienza el impulso"):t<.27?TEXT("Vuelve a ser más negativo"):TEXT("Se acerca al umbral");
                y=p.Parrafo(x,y,w,s,15.4,t<.04||t>.767?Oro:t<.27?Azul:Turquesa,2,false,true)+10.;
                y=p.Parrafo(x,y,w,TEXT("La altura representa el voltaje del interior de una célula respecto al exterior. El tiempo avanza hacia la derecha."),13.8,P::Blanco,5)+15.;
                y=p.Parrafo(x,y,w,TEXT("Esquema de una célula marcapasos. El electrocardiograma se registra desde la superficie del cuerpo."),12.5,P::Gris,4)+11.;
            }else{
                subtitulo(TEXT("SECUENCIA DE ACTIVACIÓN"));
                const TCHAR* pasos[]={TEXT("Nodo sinusal y aurículas"),TEXT("Nodo auriculoventricular"),TEXT("Haz de His"),TEXT("Ramas del haz"),TEXT("Red de Purkinje"),TEXT("Miocardio ventricular")};
                const int i=t<.089?0:t<.150?1:t<.171?2:t<.191?3:t<.221?4:t<.52?5:-1;
                for(int j=0;j<6;++j){
                    const double p0=y+j*33.;
                    if(i==j)p.Caja(x,p0,w,31.,0x183044);
                    if(j<5)p.Linea2(x+13.,p0+16.,x+13.,p0+49.,Borde,2.);
                    Marca(p,x+13.,p0+16.,i==j?5.:3.,i==j?Oro:j<i?Turquesa:P::Gris);
                    p.Txt(x+30.,p0+6.,pasos[j],12.7,i==j?Oro:j<i?P::Blanco:P::Gris,i==j,w-34.);
                }
                y+=212.;
                y=p.Parrafo(x,y,w,TEXT("El brillo muestra el orden aproximado en que se activan las regiones. Las fibras dibujadas resumen una red mucho más extensa."),13.1,P::Gris,5)+12.;
            }
            if(y<fin-64.)ajuste(t/.8,TEXT("Tiempo en el ciclo"),Numero(1000.*t,0)+TEXT(" ms"),TEXT("latido"));
            if(!film&&y<fin-46.)barra(TEXT("Ver exterior"),TEXT("corte"),false,TEXT("Grandes vasos"),TEXT("vasos"),Vasos);
            return;
        }
        subtitulo(FAstraCorazonCorte::Nombre(Corte.Fase()).ToUpper());
        const bool der=Es(TEXT("corte"))&&(n.Nivel==4||n.Nivel==6||n.Nivel==8||n.Nivel==10||n.Nivel==12);
        int l=der?4:0;
        const bool cambio=Es(TEXT("ciclo"))||Es(TEXT("lesion"));
        if(!cambio){
            dato(der?TEXT("Presión en aurícula derecha"):TEXT("Presión en aurícula izq."),Numero(z.P[l])+TEXT(" mmHg"),Turquesa);
            dato(der?TEXT("Presión en ventrículo der."):TEXT("Presión en ventrículo izq."),Numero(z.P[l+1])+TEXT(" mmHg"),Coral);
            dato(der?TEXT("Válvula tricúspide"):TEXT("Válvula mitral"),z.Q[l]>.0?TEXT("Abierta"):TEXT("Cerrada"));
            dato(der?TEXT("Válvula pulmonar"):TEXT("Válvula aórtica"),z.Q[l+1]>.0?TEXT("Abierta"):TEXT("Cerrada"));
            y+=6.;
        }else{
            const double alto=film?163.:97.;
            Graficas(p,x,y,w,alto);if(!film)p.Hit(x+32.,y,w-40.,alto,TEXT("ver.cor.aj.latido"));
            y+=alto+4.;
            p.Txt(x,y,TEXT("Aurícula izq."),11.,Turquesa,true,w*.32);
            p.Txt(x+w*.335,y,TEXT("Ventrículo izq."),11.,Coral,true,w*.355);
            p.Txt(x+w*.697,y,TEXT("Aorta  ·  mmHg"),11.,Azul,true,w*.303,2);y+=21.;
            p.Txt(x,y,Numero(z.P[0],2),12.3,Turquesa,true,w*.325);
            p.Txt(x+w*.335,y,Numero(z.P[1],2),12.3,Coral,true,w*.347);
            p.Txt(x+w*.697,y,Numero(z.P[2],2),12.3,Azul,true,w*.303,2);y+=27.;
        }
        ajuste(z.Tiempo/.8,film?TEXT("Tiempo en el ciclo"):TEXT("Recorré el ciclo"),Numero(1000.*z.Tiempo,0)+TEXT(" ms"),TEXT("latido"));
        if(Es(TEXT("lesion")))ajuste(Dano/.58,TEXT("Pérdida de fuerza activa"),Numero(100.*Dano,0)+TEXT(" %"),TEXT("dano"));
        else if(Es(TEXT("ciclo"))&&n.Nivel==7)ajuste((Carga-.7)/.95,TEXT("Resistencia sistémica"),Numero(Carga,2)+TEXT(" veces"),TEXT("carga"));
        else if(Es(TEXT("ciclo"))&&n.Nivel==6)ajuste((Oxigeno-.65)/.35,TEXT("Saturación arterial"),Numero(100.*Oxigeno,0)+TEXT(" %"),TEXT("oxigeno"));
        if(cambio){
            if(n.Nivel!=6)dato(TEXT("Volumen en el VI"),Numero(z.V[1])+TEXT(" mL"));
            dato(TEXT("Volumen por latido"),Numero(r.VolSistolico)+TEXT(" mL"));
            dato(TEXT("Gasto cardíaco"),Numero(r.Gasto,2)+TEXT(" L/min"),Oro);
            if(n.Nivel==6)dato(TEXT("Entrega de O₂"),Numero(r.AporteO2,0)+TEXT(" mL/min"),Turquesa);
            else dato(TEXT("Fracción de eyección"),Numero(r.FE)+TEXT(" %"));
        }else{
            const bool aislada=Es(TEXT("corte"))&&((n.Nivel>=5&&n.Nivel<=8)||n.Nivel==10);
            if(Es(TEXT("pulso"))&&n.Nivel==2&&!Exterior){
                ajuste(Profundidad,TEXT("De pared a célula"),Profundidad>.51?TEXT("Tejido 3D"):TEXT("Ventrículo"),TEXT("tejido"));
                barra(TEXT("Ver exterior"),TEXT("corte"),false,TEXT("Ir a la célula"),TEXT("siguiente"),false);
            }else{
                barra(Exterior?TEXT("Abrir el corazón"):TEXT("Ver exterior"),TEXT("corte"),!Exterior,Exterior?TEXT("Tórax"):aislada?TEXT("Vista inicial"):TEXT("Grandes vasos"),Exterior?TEXT("soporte"):aislada?TEXT("reset"):TEXT("vasos"),Exterior?ConSoporte:!aislada&&Vasos);
                if(!Exterior&&!Es(TEXT("pulso"))&&!aislada)barra(TEXT("Ver flujo"),TEXT("trayecto"),Via,TEXT("Vista inicial"),TEXT("reset"),false);
            }
        }
        if(Es(TEXT("ciclo"))){
            if(n.Nivel>0&&n.Nivel<6&&y<fin-57.){
                dato(TEXT("Mitral"),z.Q[0]>0.?TEXT("Abierta"):TEXT("Cerrada"),z.Q[0]>0.?Turquesa:P::Gris);
                dato(TEXT("Aórtica"),z.Q[1]>0.?TEXT("Abierta"):TEXT("Cerrada"),z.Q[1]>0.?Azul:P::Gris);
            }
            if(!film&&y<fin-39.){
                if(Actual==22){
                    barra(TEXT("Corazón"),TEXT("mira.0"),!Hemoglobina,TEXT("Glóbulo rojo"),TEXT("mira.4"),VistaCiclo==4);
                    barra(TEXT("Hemoglobina"),TEXT("mira.5"),VistaCiclo==5,TEXT("Contar sitios"),TEXT("mira.7"),VistaCiclo==7);
                    if(y<fin-38.)barra(TEXT("Hierro y O₂"),TEXT("mira.6"),VistaCiclo==6,TEXT("Ver corazón"),TEXT("mira.0"),VistaCiclo==0);
                }else{
                    barra(TEXT("Corazón"),TEXT("mira.0"),VistaCiclo==0,TEXT("Ventrículos"),TEXT("mira.3"),VistaCiclo==3);
                    barra(TEXT("Mitral"),TEXT("mira.1"),VistaCiclo==1,TEXT("Aórtica"),TEXT("mira.2"),VistaCiclo==2);
                }
            }
            if(film&&y<fin-77.){
                FString pista;
                if(Actual==17&&VerParche)pista=TEXT("Las dos flechas representan fuerzas sobre la misma zona de la valva. Compará los valores de la aurícula y del ventrículo.");
                else if(Actual==18)pista=TEXT("El tono más claro de la gráfica marca la sístole auricular. La presión de la aurícula es suficiente para completar el llenado.");
                else if(Actual==19||Actual==21)pista=TEXT("Entre el cierre de una válvula y la apertura de la otra, el volumen permanece casi constante.");
                else if(Actual==20&&FraseContinua>=4.2)pista=TEXT("Al principio hay 123,7 mL. Al final quedan 55,0 mL. En este latido salen 68,7 mL hacia la aorta.");
                else if(Actual==22){
                    if(FraseContinua<5.)pista=TEXT("68,7 mL por latido × 75 latidos por minuto ≈ 5,15 L/min");
                    else if(FraseContinua<9.)pista=TEXT("El centro es más fino que el borde. El corte deja ver el citoplasma. Los puntos muestran una pequeña selección de sus moléculas.");
                    else if(FraseContinua<14.)pista=TEXT("Hemoglobina A humana   ·   PDB 2DN1. Dos cadenas alfa y dos beta. Cada una aloja un grupo hemo con hierro.");
                    else if(FraseContinua<18.)pista=TEXT("25 grupos × 4 sitios = 100 sitios. El color turquesa señala los ocupados. La distribución es un ejemplo.");
                    else if(FraseContinua<20.)pista=TEXT("Capacidad a saturación completa\n15 g/dL × 1,34 mL/g = 20,1 mL/dL");
                    else if(FraseContinua<21.)pista=TEXT("Oxígeno unido a la hemoglobina\n20,1 mL/dL × 0,98 ≈ 19,7 mL/dL");
                    else if(FraseContinua<22.)pista=TEXT("Oxígeno disuelto en el plasma\n0,003 mL/(dL · mmHg) × 96 mmHg ≈ 0,29 mL/dL");
                    else if(FraseContinua<23.)pista=TEXT("Unido y disuelto en cada decilitro\n19,70 mL + 0,29 mL ≈ 20 mL de O₂");
                    else if(FraseContinua<25.)pista=TEXT("5,15 L/min × 10 dL/L × 20 mL de O₂/dL ≈ 1 030 mL de O₂ por minuto");
                    else pista=TEXT("Consumo de oxígeno = gasto cardíaco × diferencia de contenido de oxígeno entre la sangre arterial y la venosa mixta. Usá unidades compatibles.");
                }
                else if(Actual==23)pista=TEXT("Flujo = diferencia de presión / resistencia\nMisma frecuencia   ·   75 latidos por minuto");
                if(!pista.IsEmpty())y=p.Parrafo(x,y+7.,w,pista,13.2,Azul,4)+12.;
            }
        }
        if(y<fin-54.)p.Parrafo(x,y+5.,w,TEXT("Modelo didáctico a 75 latidos por minuto. La clase reproduce el ciclo a cámara lenta."),12.,P::Tenue,3);
    }else if(Es(TEXT("electrodos"))){
        subtitulo(TEXT("DIEZ CONTACTOS   /   DOCE DERIVACIONES"));
        if(!film){
            for(int i=0;i<10;++i)p.Boton(x+(i%5)*w/5.,y+42.*(i/5),w/5.-5.,35.,FAstraECG::NombreElectrodo(i),TEXT("ver.cor.contacto.")+FString::FromInt(i),Contacto==i,11.8);
            y+=96.;
        }
        p.Txt(x,y,FAstraECG::NombreElectrodo(Contacto),23.,Oro,true,w);y+=46.;
        p.Parrafo(x,y,w,FAstraECG::ReferenciaElectrodo(Contacto),14.,P::Blanco,7);
    }else if(Es(TEXT("canal"))){
        const double f=FraseContinua;
        const bool mio=(Actual==27&&f>=5.&&f<9.62)||(Actual==29&&f>=11.&&f<14.);
        const bool rs=Actual==29&&f>=14.&&f<34.;
        const bool cav=Actual==30&&!AstraLecturaCaV::Titulo(f).IsEmpty();
        if(!film&&(Actual==27||Actual==29||Actual==30)&&n.Frases.Num()){
            const FString pos=FString::FromInt(1+FMath::Clamp(int(f),0,n.Frases.Num()-1))+TEXT(" / ")+FString::FromInt(n.Frases.Num());
            ajuste(f/(n.Frases.Num()-.01),TEXT("Explorar la clase"),pos,TEXT("momento"));
            if(Actual==27)barra(TEXT("Sarcómero"),TEXT("muestra.715"),mio&&f<8.,TEXT("Motor de miosina"),TEXT("muestra.886"),mio&&f>=8.);
            if(Actual==29){
                barra(TEXT("Canales"),TEXT("muestra.640"),f<11.||f>=34.,TEXT("Troponina"),TEXT("muestra.1274"),mio);
                barra(TEXT("Bomba SERCA"),TEXT("muestra.1958"),rs&&f<24.,TEXT("Intercambiador"),TEXT("muestra.2843"),rs&&f>=24.);
            }
            if(Actual==30){
                barra(TEXT("Síntesis"),TEXT("muestra.548"),cav&&f<11.,TEXT("Criomicroscopía"),TEXT("muestra.1743"),cav&&f>=15.&&f<19.);
                barra(TEXT("Estructura"),TEXT("muestra.1254"),!cav,TEXT("Medir la corriente"),TEXT("muestra.2244"),cav&&f>=21.);
            }
        }
        if(mio||rs||cav){
            const FString titulo=rs?AstraRelajacion::Titulo(f):cav?AstraLecturaCaV::Titulo(f):
                Actual==29?TEXT("La señal llega a la troponina"):f<8.?TEXT("De línea Z a línea Z"):TEXT("Un motor molecular");
            const FString nota=rs?AstraRelajacion::Explicar(f):cav?AstraLecturaCaV::Explicar(f):
                Actual==29?TEXT("El Ca²⁺ se une a la troponina C. La tropomiosina cambia de posición y la miosina puede unirse a la actina. La fibra transmite la fuerza a sus vecinas."):
                f<8.?TEXT("Dos líneas Z delimitan el sarcómero. Al acercarse, los filamentos de actina y miosina se superponen más. Cada filamento conserva casi toda su longitud."):
                TEXT("La cabeza de miosina tira del filamento de actina. Cuando se une ATP se suelta de la actina. La hidrólisis del ATP le permite preparar el siguiente ciclo.");
            y=p.Parrafo(x,y+2.,w,titulo,16.4,Turquesa,2,false,true)+11.;
            y=p.Parrafo(x,y+2.,w,nota,14.5,P::Blanco,8)+21.;
            if(y+57.<fin){
                const FString fuente=mio?TEXT("Estructuras de muestras distintas. Trayectoria y tiempos ilustrativos."):
                    rs?TEXT("PDB    6HXB   /   8SGT\nLas flechas indican el balance."):TEXT("Método y referencias en la ficha de esta vista.");
                p.Parrafo(x,y,w,fuente,12.6,Azul,4);
            }
            return;
        }
        if(n.Nivel==0){
            subtitulo(TEXT("MIOCARDIO   /   MODELO 3D"));
            dato(TEXT("En reposo, entre líneas Z"),TEXT("2 µm"),Turquesa);
            const bool contraccion=ModeloCa==1;
            dato(TEXT("Estado"),ModeloCa==0?TEXT("Reposo"):contraccion?TEXT("Latido"):TEXT("Isquemia"));
            y=p.Parrafo(x,y+5.,w,TEXT("La fibra se acorta cuando las líneas Z se acercan. Los filamentos se deslizan y aumenta la zona en la que se superponen."),13.8,P::Gris,5)+12.;
            if(!film){
                barra(TEXT("Tejido vecino"),TEXT("vecinas"),Vecinas,TEXT("Regresar a la pared"),TEXT("anterior"),false);
                for(int i=0;i<3;i++)p.Boton(x+i*w/3.,y+6.,w/3.-6.,36.,i==0?TEXT("Reposo"):i==1?TEXT("Latido"):TEXT("Isquemia"),TEXT("ver.cor.ca.")+FString::FromInt(i),ModeloCa==i,11.5);
                y+=55.;
            }
            if(y<fin-117.)p.Parrafo(x,y,w,TEXT("Cada célula y el capilar se representan para explicar sus relaciones. La microscopía permite comparar el modelo con tejido humano."),12.6,Azul,4);
            return;
        }
        subtitulo(TEXT("CALCIO LIBRE   /   37 °C"));
        ajuste((Calcio-.5)/1.5,TEXT("Exterior"),Numero(Calcio,2)+TEXT(" mmol/L"),TEXT("calcio"));
        dato(TEXT("Interior en reposo"),TEXT("0,10 µmol/L"));
        const double eq=.5*8.314462618*310.15/96485.33212*1000.*FMath::Loge(Calcio/.0001);
        dato(TEXT("Equilibrio de Ca²⁺"),TEXT("+")+Numero(eq,0)+TEXT(" mV"),Oro);
        if(!film){
            for(int i=0;i<3;i++)p.Boton(x+i*w/3.,y+7.,w/3.-6.,36.,i==0?TEXT("Reposo"):i==1?TEXT("Latido"):TEXT("Isquemia"),TEXT("ver.cor.ca.")+FString::FromInt(i),ModeloCa==i,11.5);
            y+=57.;
        }
        y=p.Parrafo(x,y+9.,w,n.Nivel==2||n.Nivel==4?TEXT("La estructura de CaV1.2 depositada en PDB 8HLP conserva su compuerta cerrada. No se representa el paso de iones a través del poro cerrado."):
            TEXT("El gradiente favorece la entrada si la membrana está por debajo de ese voltaje y se abren los canales. La célula libera después calcio de su reserva."),13.,P::Gris,7)+15.;
        if(n.Nivel==4&&y<fin-122.)p.Parrafo(x,y,w,TEXT("El valor de equilibrio procede de la ecuación de Nernst. Se aproxima la actividad por concentración."),12.3,Azul,4);
    }else if(Es(TEXT("viscosidad"))){
        subtitulo(TEXT("EFECTO AISLADO DEL HEMATOCRITO"));
        ajuste((Hto-.35)/.25,TEXT("Hematocrito"),Numero(100.*Hto,0)+TEXT(" %"),TEXT("flujo"));
        dato(TEXT("Caudal relativo"),Numero(AstraCoronariaFocal::FlujoRelativo(Hto),2),Oro);
        p.Parrafo(x,y+14.,w,TEXT("Cambiá la fracción de glóbulos rojos y mirá el desplazamiento a presión fija. La facilidad para formar un trombo se estudia por separado."),13.2,P::Gris,7);
    }else if(Es(TEXT("farmaco"))){
        subtitulo(TEXT("ASPIRINA   /   VÍA DE COX-1"));
        ajuste(COX,TEXT("Bloqueo ilustrativo"),Numero(100.*COX,0)+TEXT(" %"),TEXT("cox"));
        p.Parrafo(x,y+9.,w,TEXT("Se reduce la señal plaquetaria de tromboxano. El trombo ya formado sigue visible. Esta escala no corresponde a una dosis."),13.,P::Gris,7);
    }else{
        if(Es(TEXT("coronaria"))&&n.Nivel>1&&n.Nivel<6){
            subtitulo(TEXT("DEL REVESTIMIENTO AL TROMBO"));
            ajuste(Trauma,TEXT("Estado local"),Trauma<.16?TEXT("Sano"):Trauma<.45?TEXT("Placa"):Trauma<.84?TEXT("Rotura"):TEXT("Trombo"),TEXT("trauma"));
        }
        if(Es(TEXT("plaqueta")))subtitulo(n.Nivel>=5?TEXT("ESTRUCTURA MOLECULAR"):TEXT("HEMOSTASIA"));
        p.Parrafo(x,y,w,n.Detalle,film?14.5:13.35,P::Gris,film?13:10);
    }
    if(!film){
        p.Caja(x,fin-65.,w,1.,Borde);
        p.Boton(x,fin-48.,w*.44,40.,TEXT("Leer la ficha"),TEXT("ver.cor.ficha"),false,12.);
        // Conexiones sigue disponible en la barra inferior. Aquí se ofrece la
        // técnica correspondiente al estado elegido en la propia pared.
        if(Es(TEXT("coronaria"))&&n.Nivel>=2&&n.Nivel<6){
            const FString destinoOCT=Trauma<.16?TEXT("OCT del vaso"):Trauma<.45?TEXT("OCT de la placa"):
                Trauma<.84?TEXT("OCT de la rotura"):TEXT("OCT  ·  Caso real");
            p.Boton(x+w*.44+8.,fin-48.,w*.56-8.,40.,destinoOCT,TEXT("ver.cor.veroct"),false,12.,Turquesa);
        }else p.Boton(x+w*.44+8.,fin-48.,w*.56-8.,40.,TEXT("Conexiones    Tab"),TEXT("ver.cor.vinculos"),false,12.,Turquesa);
    }
}


void CPanel::Fondo(P& p,D& d,const Ventana& v,bool film){
    using namespace PanelAstraC;
    double x=v.X,y=v.Y,w=v.W,h=v.H;
    if(Es(TEXT("confocal")))Micro.Pintar(p,x,y,w,h);
    else if(Es(TEXT("abdomen")))Abdomen.Pintar(p,x,y,w,h,((d.Relato&&!d.Libro->Libre)||film)&&FraseLocal>=0?FraseContinua:-1.,film);
    else if(Es(TEXT("clinica"))&&Caso.Par3D()){
        Marcadores(p,d,v,film);
        if(N().Nivel==7||N().Nivel==11){
            AstraMedicionSangre::Credito(p,N().Nivel,Caso.Instante(),x,y,w,h);
            AstraMedicionSangre::Panel(p,N().Nivel,Caso.Instante(),x+w+3.,y,v.Panel-2.,h,film);
            return;
        }
        p.Caja(x+4.,y+h-65.,w-139.,61.,Noche,.97f);
        p.Txt(x+17.,y+h-58.,TEXT("MODELO  3D     /     ")+FString(Caso.Control()?TEXT("CONTROL"):TEXT("PRIMER ESTUDIO")),11.6,Turquesa,true,w-160.);
        p.Txt(x+17.,y+h-32.,TEXT("Misma región. La anatomía procede del atlas."),12.,P::Blanco,false,w-160.);
        Caso.Pareja(p,x+w+3.,y,v.Panel-2.,h,film);
    }
    else if(Es(TEXT("clinica")))Caso.Pintar(p,x,y,w,h);
    else if(Es(TEXT("xenium")))Espacial.Pintar(p,x,y,w,h);
    else if(Es(TEXT("ecg")))Electro.Pintar(p,x,y,w,h);
    else if(Es(TEXT("xa"))&&VistaXa<0)Factor(p,v);
    else{
        Marcadores(p,d,v,film);
        if(AcinoListo)AstraAcinoEntrada::Superponer(p,x,y,w,h,FraseContinua);
        if(Es(TEXT("venas"))&&N().Nivel==3&&Corte.Modelo&&FraseContinua>=8.26&&FraseContinua<10.19){
            const auto& z=Corte.Modelo->En(Corte.T);
            const bool abierta=Corte.Abertura(0)>.01;
            const double a=z.P[AstraLatido::AI],b=z.P[AstraLatido::VI];
            const double py=y+h-(film?69.:113.);
            const double ancho=FMath::Min(w-125.,film?465.:435.);
            p.Caja(x+8.,py,ancho,61.,Noche,.976f);
            p.Caja(x+8.,py,2.8,61.,abierta?Turquesa:Oro);
            p.Txt(x+22.,py+5.,abierta?TEXT("Mitral abierta   /   Modelo lento"):TEXT("Mitral cerrada   /   Modelo lento"),12.6,abierta?Turquesa:Oro,true,ancho-20.);
            p.Txt(x+22.,py+31.,TEXT("Aurícula  ")+Numero(a,1)+TEXT("    ·    Ventrículo  ")+Numero(b,1)+TEXT("   mmHg"),12.4,P::Blanco,true,ancho-20.);
        }
        if((Es(TEXT("venas"))&&N().Nivel==0&&FraseLocal>=0)||EnlacePulmon){
            const double f=FraseContinua;
            const FString texto=EnlacePulmon?(MuestraAire?TEXT("Barrera alveolar   /   Gases ampliados · modelo 3D"):
               f<9.?TEXT("Desde atrás   /   Arterias y bronquios"):TEXT("Desde atrás   /   Retorno venoso")):
              f<3.9?TEXT("Desde atrás   /   Pulmón izquierdo"):
              f<6.8?TEXT("Atlas   /   Árbol bronquial"):
              f<9.26?(AcinoListo?TEXT("Micro-TC   /   Otra muestra humana"):TEXT("Muestra de micro-TC no disponible")):
              f<11.47?TEXT("Barrera alveolar   /   Modelo 3D"):
              f<12.17?TEXT("Hemoglobina humana   /   PDB 2DN1"):
              TEXT("Atlas   /   Retorno venoso");
            const double sz=film?12.65:11.35;
            const double alto=film?36.:30.;
            const double ancho=FMath::Min(w-151.,p.Mide(texto,sz,true)+32.);
            const double py=y+h-(film?47.:88.);
            p.Caja(x+8.,py,ancho,alto,Noche,.952f);
            p.Caja(x+8.,py,2.8,alto,AcinoListo?Turquesa:MuestraAire?Oro:Coral);
            p.Txt(x+22.,py+6.,texto,sz,P::Blanco,true,ancho-19.);
        }
        if(!film){
            p.Boton(x+7.,y+h-45.,110.,37.,TEXT("Rótulos   N"),TEXT("ver.cor.rotulos"),Rotulos,11.);
            p.Boton(x+124.,y+h-45.,109.,37.,TEXT("Centrar   R"),TEXT("ver.cor.centro"),false,11.);
            p.Boton(x+240.,y+h-45.,103.,37.,Parado?TEXT("Animar   P"):TEXT("Pausar   P"),TEXT("ver.cor.reposo"),Parado,11.);
            p.Boton(x+350.,y+h-45.,47.,37.,TEXT("−"),TEXT("ver.cor.menos"),false,14.);
            p.Boton(x+403.,y+h-45.,47.,37.,TEXT("+"),TEXT("ver.cor.mas"),false,14.);
            if(!Pieza.IsEmpty())p.Txt(x+475.,y+h-38.,Pieza,13.,Oro,true,w-635.);
        }
        if(v.Panel>0.)Panel(p,d,v,film);
    }
}
void CPanel::Dibujar(P& p,D& d){
    using namespace PanelAstraC;
    if(!Nodos.IsValidIndex(Actual))return;
    const bool film=p.A.Grabador.IsValid()&&!Revisar;
    const auto& n=N();const auto v=Area(p.W,p.H,film);
    const double w=p.W,h=p.H,base=h-v.Pie;
    if(Plana())p.Caja(0.,0.,w,h,0x060F19);
    Fondo(p,d,v,film);
    const bool voz=d.Relato&&d.Relato->Frases.IsValidIndex(d.Relato->Frase)&&!d.Libro->Libre;
    const bool enClase=ConRecorrido()&&n.Frases.IsValidIndex(FraseLocal);
    const FString texto=(voz?d.Relato->Frases[d.Relato->Frase]:enClase?n.Frases[FraseLocal]:n.Corto).Replace(TEXT("\u202F"),TEXT(" "));
    p.Caja(0.,0.,w,v.Y-6.,0x07131E,.993f);
    p.Caja(0.,v.Y-7.,w,1.,Borde);
    if(film){
        p.Txt(28.,7.,FString(TEXT("CORAZÓN     /     "))+FString(Grupos[n.Grupo]).ToUpper(),10.6,Turquesa,true,w-411.);
        p.Txt(28.,23.,n.Titulo,18.,P::Blanco,true,w-390.);
        p.Txt(w-352.,19.,TEXT("ANATOMY     /     ASTRA"),13.,P::Gris,true,317.,2);
        p.Caja(0.,base,w,v.Pie,Noche,.991f);
        p.Caja(0.,base,w,1.,Borde);
        double tam=p.Mide(texto,16.2)>2.*(w-130.)?14.5:16.2;
        const bool una=p.Mide(texto,tam)<w-131.;
        p.Parrafo(63.,base+(una?30.:13.),w-126.,texto,tam,P::Blanco,2,true);
        if(voz&&Fin>Comienzo)p.Caja(0.,h-3.,FMath::Max(1.,Progreso*w),3.,Turquesa,.84f);
        return;
    }
    p.Boton(17.,15.,122.,41.,TEXT("Índice    I"),TEXT("ver.cor.indice"),Hoja==1,12.4);
    p.Txt(161.,9.,FString::Printf(TEXT("CORAZÓN    /    %03d     DE     %03d"),Actual+1,Nodos.Num()),10.7,Turquesa,true,312.);
    const double inicio=w-983.;
    p.Txt(160.,29.,n.Titulo,18.,P::Blanco,true,inicio-180.);
    constexpr double anchos[]={131.,167.,133.,126.,142.};
    double cursor=inicio;
    for(int i=0;i<5;++i){
        p.Boton(cursor,16.,anchos[i]-5.,40.,Grupos[i],TEXT("ver.cor.grupo.")+FString::FromInt(i),n.Grupo==i,11.7);
        cursor+=anchos[i];
    }
    p.Boton(w-277.,16.,126.,40.,TEXT("Buscar    F4"),TEXT("ver.cor.buscar"),Hoja==4,11.7,Azul);
    p.Boton(w-142.,16.,123.,40.,TEXT("Cerrar   Esc"),TEXT("ver.cerrar"),false,11.8);
    p.Caja(0.,base,w,v.Pie,Noche,.994f);
    p.Caja(0.,base,w,1.,Borde);
    const double bw=196.;
    p.Boton(24.,base+15.,bw,40.,voz&&!d.Relato->Pausa?TEXT("Pausar relato"):voz&&!d.Relato->Fin?TEXT("Continuar"):TEXT("Escuchar desde aquí"),TEXT("ver.cor.voz"),voz&&!d.Relato->Pausa,12.2,Turquesa);
    p.Boton(228.,base+15.,151.,40.,TEXT("Volver al punto"),TEXT("ver.cor.volver"),false,11.5);
    const double limite=w-431.;
    if(voz){
        p.Boton(393.,base+15.,42.,40.,TEXT("‹"),TEXT("ver.cor.frase-"),false,15.);
        p.Boton(442.,base+15.,42.,40.,TEXT("›"),TEXT("ver.cor.frase+"),false,15.);
        const double u=d.Relato->Total>0.?d.Relato->T/d.Relato->Total:0.;
        p.Caja(504.,base+33.,limite-698.,4.,Borde);
        p.Caja(504.,base+33.,(limite-698.)*u,4.,Turquesa);
        p.Caja(500.+(limite-698.)*u,base+25.,8.,20.,Turquesa);
        p.Hit(504.,base+13.,limite-698.,43.,TEXT("ver.cor.aj.voz"));
        p.Txt(limite-177.,base+25.,Instante(d.Relato->T)+TEXT("   /   ")+Instante(d.Relato->Total),12.,P::Gris,true,171.,1);
    }else{
        p.Boton(395.,base+15.,125.,40.,TEXT("Ficha"),TEXT("ver.cor.ficha"),false,12.);
        p.Boton(527.,base+15.,132.,40.,TEXT("Fuentes"),TEXT("ver.cor.fuentes"),false,12.);
        p.Boton(666.,base+15.,165.,40.,TEXT("Conexiones    Tab"),TEXT("ver.cor.vinculos"),false,12.);
        p.Boton(838.,base+15.,FMath::Min(192.,limite-849.),40.,TEXT("Clase desde el inicio"),TEXT("ver.cor.curso"),false,11.8);
    }
    if(Actual>0)p.Boton(limite+6.,base+15.,116.,40.,TEXT("‹   Anterior"),TEXT("ver.cor.anterior"),false,12.);
    if(Actual+1<Nodos.Num())p.Boton(limite+130.,base+15.,278.,40.,Nodos[Actual+1].Titulo+TEXT("    ›"),TEXT("ver.cor.siguiente"),true,12.1);
    else p.Boton(limite+130.,base+15.,278.,40.,TEXT("Volver al índice"),TEXT("ver.cor.indice"),true,12.);
    FString textoPie=Mensaje.IsEmpty()?voz||enClase||Lector()||Es(TEXT("oct"))?texto:n.Limite:Mensaje;
    if(!voz&&Es(TEXT("confocal"))&&Micro.Tipo==4)textoPie=TEXT("Revisión exploratoria de segmentaciones · Se estudian las mismas muestras que se usaron para ajustar el método. La coincidencia se mide en tres dimensiones.");
    double wt=p.Mide(textoPie,13.4);
    p.Parrafo(28.,base+(wt>w-62.?63.:74.),w-56.,textoPie,13.4,Mensaje.IsEmpty()?voz?P::Blanco:P::Gris:Oro,2,true);
    if(Hoja)Cuaderno(p,d);
}
void CPanel::Factor(P& p,const Ventana& v){
    using namespace PanelAstraC;
    const bool film=p.A.Grabador.IsValid()&&!Revisar;
    const double x=v.X+44.,y=v.Y+21.,w=v.W-88.;
    p.Txt(x,y,TEXT("COAGULACIÓN VENOSA    /    EFECTO DEL APIXABÁN"),12.,Turquesa,true,w);
    p.Txt(x,y+28.,TEXT("¿Qué cambia si se inhibe el factor Xa?"),22.,P::Blanco,true,w);
    if(!film)p.Boton(x+w-239.,y+15.,239.,44.,TEXT("Explorar la proteína en 3D   ›"),TEXT("ver.cor.xa.0"),true,12.);
    const double a=x+.135*w,b=x+.495*w,c=x+.858*w;
    auto rotulo=[&](double cx,double ty,FString txt,uint32 color){p.Txt(cx-w*.141,ty,txt,16.,color,true,w*.282,1);};
    auto flecha=[&](double desde,double hasta,double ty,uint32 col){
        p.Linea2(desde,ty,hasta,ty,col,2.);
        p.Linea2(hasta-10.,ty-8.,hasta,ty,col,2.);
        p.Linea2(hasta-10.,ty+8.,hasta,ty,col,2.);
    };
    auto fila=[&](double t,double inhibicion){
        p.Caja(x,t,w,181.,0x0E2030);
        p.Txt(x+14.,t+11.,inhibicion<=0.?TEXT("Referencia"):TEXT("Con inhibición del factor Xa"),11.3,inhibicion<=0.?Turquesa:Oro,true,w-30.);
        rotulo(a,t+48.,TEXT("Protrombina"),P::Blanco);
        rotulo(b,t+48.,TEXT("Trombina"),P::Blanco);
        rotulo(c,t+48.,TEXT("Fibrina"),P::Blanco);
        flecha(a+.08*w,b-.074*w,t+104.,Azul);flecha(b+.08*w,c-.08*w,t+104.,Turquesa);
        p.Txt(a+.083*w,t+72.,TEXT("Xa + Va"),11.8,inhibicion>0.?Oro:Turquesa,true,b-a-.16*w,1);
        p.Txt(b+.085*w,t+72.,TEXT("Fibrinógeno"),11.8,Turquesa,true,c-b-.165*w,1);
        for(int j=0;j<8;j++){
            double d=FMath::Frac(j*.125+Tiempo*.21);
            double yy=t+98.+18.*(j%2);
            p.Caja(a-48.+(j/2)*27.,yy,17.,10.,Azul);
            if(j>=int(8.*(1.-inhibicion)+.5))continue;
            p.Caja(b-48.+(j/2)*27.,yy,17.,10.,Oro);
            p.Caja(a+.08*w+(b-a-.16*w)*d,t+100.,9.,9.,Azul);
            p.Caja(b+.08*w+(c-b-.16*w)*d,t+100.,9.,9.,Turquesa);
            p.Linea2(c-65.,t+80.+8.*j,c+62.,t+139.-(j*27)%63,Turquesa,2.2);
        }
        p.Txt(x+14.,t+146.,inhibicion<=0.?TEXT("El complejo protrombinasa facilita la generación de trombina."):TEXT("Disminuye la generación de trombina y se forma menos fibrina nueva."),12.1,P::Gris,false,w-28.,1);
    };
    fila(y+87.,0.);fila(y+280.,COX);
    Deslizar(p,x+5.,y+492.,w*.4,COX,TEXT("Inhibición ilustrativa"),Numero(100.*COX,0)+TEXT(" %"),TEXT("cox"),film);
    p.Parrafo(x+w*.45,y+482.,w*.54,TEXT("El esquema representa la dirección de un efecto. Los símbolos y porcentajes no predicen una respuesta clínica ni indican una dosis."),13.5,P::Gris,4);
    p.Parrafo(x+2.,y+585.,w-5.,N().Limite,13.,Oro,3);
}
