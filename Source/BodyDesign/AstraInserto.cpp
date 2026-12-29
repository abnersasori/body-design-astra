#include "AstraPantalla.h"
#include "AstraLampara.h"
#include "ImageUtils.h"
#include "ImageCore.h"

// Las recreaciones no sustituyen la imagen que se mide en el atlas. El reloj,
// las pausas, el avance por frases y la exportación usan el mismo tiempo.
struct FAstraPlano {
    FString Clave;
    TArray<uint8> Datos;
    FAstraLampara Lampara;
    int Anterior=-1;
    bool Valido=false;
    bool Abrir(const FString& K){
        Clave=K;
        const FString ruta=AstraDatos::Ruta(TEXT("flow/")+K+TEXT(".astra"));
        if(!FFileHelper::LoadFileToArray(Datos,*ruta)||Datos.Num()<796||FMemory::Memcmp(Datos.GetData(),"ASTRAC24",8))return false;
        const uint32* hdr=reinterpret_cast<const uint32*>(Datos.GetData()+8);
        if(hdr[0]!=1280||hdr[1]!=720||hdr[2]!=24||hdr[3]!=192)return false;
        const uint32* pos=hdr+4;
        if(pos[0]!=796||pos[192]!=uint32(Datos.Num()))return false;
        for(int i=0;i<192;i++)if(pos[i+1]<=pos[i]||pos[i+1]>uint32(Datos.Num()))return false;
        Valido=true;return true;
    }
    bool Leer(int j){
        if(!Valido||j<0||j>=192)return false;
        if(Anterior==j)return true;
        const uint32* pos=reinterpret_cast<const uint32*>(Datos.GetData()+24);
        FImage img;
        if(!FImageUtils::DecompressImage(Datos.GetData()+pos[j],pos[j+1]-pos[j],img)||img.SizeX!=1280||img.SizeY!=720)return false;
        if(img.Format!=ERawImageFormat::BGRA8)img.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        if(!Lampara.Subir(img.RawData.GetData(),1280,720))return false;
        Anterior=j;return true;
    }
};
bool AstraPlanoListo(const FAstraAtlas& a){return a.Inserto&&a.Inserto->Valido&&a.Inserto->Anterior>=0;}
void AstraRecreacion(FAstraPintor& p,double iz,double y,double an,double b){
    auto& a=p.A;
    auto& k=a.Cap().Id;
    const double t=a.Tiempo;
    double entrada=0.,largo=8.,velocidad=1.;
    const TCHAR *clave=nullptr,*titulo=nullptr,*pie=nullptr;
    if(k==TEXT("p_malpighi")){
        clave=TEXT("lupa");titulo=TEXT("Una pregunta de 1661");pie=TEXT("La lente y el dibujo");
    }else if(k==TEXT("c_venas")){
        clave=TEXT("venula");titulo=TEXT("Después del capilar");pie=TEXT("Vista ilustrativa de una vénula");largo=6.85;
    }else if(k==TEXT("p_rx")){
        clave=TEXT("radiografia");titulo=TEXT("Aprender a leer una placa");pie=TEXT("Antes de ver la imagen original");
    }else if(k==TEXT("p_oido")){
        clave=TEXT("estetoscopio");titulo=TEXT("Escuchar el tórax");pie=TEXT("Los sonidos provienen de un maniquí");entrada=1.6;velocidad=.75;largo=5.2;
    }else if(k==TEXT("p_cirugia")){
        clave=TEXT("cirugia");titulo=TEXT("Una lobectomía");pie=TEXT("En el quirófano");
    }
    if(!clave||t<0.||t>=largo||!a.VerCapas||a.Mapa.Guiado){
        a.Inserto.Reset();return;
    }
    if(a.Panel.Len())return;
    if(!a.Inserto||a.Inserto->Clave!=clave){
        a.Inserto=MakeShared<FAstraPlano>();a.Inserto->Abrir(clave);
    }
    const int fot=FMath::Clamp(FMath::FloorToInt32(24.*(entrada+velocidad*t)+.00001),0,191);
    if(!a.Inserto->Leer(fot))return;
    // Las leyendas de las imágenes originales no se funden sobre la recreación.
    const double alto=b-y;
    p.Caja(iz,y,an,alto,0x040C13);
    const double w=FMath::Min(an,alto*16./9.),h=w*9./16.,x0=iz+(an-w)*.5,y0=y+(alto-h)*.5;
    FSlateDrawElement::MakeBox(p.L,++p.Z,p.Geo(x0,y0,w,h),&a.Inserto->Lampara.Brocha,ESlateDrawEffect::None,FLinearColor::White);
    p.Caja(x0+24,y0+23,410,76,0x06131D,.93f);
    p.Caja(x0+24,y0+23,3,76,p.Oro);
    p.Txt(x0+44,y0+34,TEXT("RECREACIÓN CON IA     /     GOOGLE FLOW"),11,p.Oro,true,357);
    p.Txt(x0+43,y0+56,titulo,18,p.Blanco,true,370);
    const double ancho=FMath::Min(481.,p.Mide(pie,13,true)+43.);
    p.Caja(x0+24,y0+h-65,ancho,38,0x06131D,.94f);
    p.Txt(x0+44,y0+h-58,pie,13,p.Blanco,true,ancho-40.);
    if(!a.VistaLimpia){
        a.Areas.RemoveAll([&](const FAstraPick& q){return q.Caja.Top>=y&&q.Caja.Left>=iz&&q.Caja.Bottom<=b;});
        p.Boton(iz+an-205,y0+h-65,178,38,TEXT("Ver el modelo   ›"),TEXT("plano.saltar"),false,12,p.Menta);
    }
    if(largo-t<.43)p.Caja(iz,y,an,alto,0x06131D,float(.87*FMath::SmoothStep(.0,.43,t-largo+.43)));
}

