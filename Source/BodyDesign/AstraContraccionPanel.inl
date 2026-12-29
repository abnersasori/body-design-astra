// Dibujo nativo del curso. El panel derecho mide al menos 643 × 574 unidades
// Slate. En una grabación, el área inferior queda para la procedencia y las
// referencias de escala en vez de los mandos.
static void PuntoF(Pincel& p,double x,double y,double r,uint32 color)
{
    if(r<.18)return;
    static const FSlateRoundedBoxBrush pincel(FLinearColor::White);
    FSlateDrawElement::MakeBox(p.L,++p.Z,p.Geo(x-r,y-r,2.*r,2.*r),&pincel,
        ESlateDrawEffect::None,AstraColor(color));
}
static void FlechaF(Pincel& p,XY a,XY b,uint32 color,double grosor=1.7)
{
    const XY n=(b-a).GetSafeNormal(),v(n.Y,-n.X);
    p.Linea2(a.X,a.Y,b.X,b.Y,color,grosor);
    for(int i:{-1,1}){
        const XY q=b-n*8.+v*(4.*i);
        p.Linea2(q.X,q.Y,b.X,b.Y,color,grosor);
    }
}
static FString DistanciaF(double mm)
{
    if(mm>=10.)return Num(.1*mm,0)+TEXT(" cm");
    if(mm>=1.)return Num(mm,0)+TEXT(" mm");
    if(mm>=.001)return Num(1000.*mm,0)+TEXT(" µm");
    if(mm>=.000001)return Num(1.e6*mm,0)+TEXT(" nm");
    return Num(1.e7*mm,0)+TEXT(" Å");
}

void FVisor::PintarIzquierda(Pincel& p)const
{
    const double iz=26.,de=Cam.Ancho-12.,tope=142.,pie=Cam.Base-9.;
    const double w=de-iz;
    const double ww=FMath::Clamp(p.Mide(Nombre,14.,true)+29.,w*.36,w*.53);
    p.Caja(iz,tope,ww,36.,Noche,.93f);
    p.Caja(iz,tope,3.,36.,Plano==EPlano::Estructura?Dorado:Agua);
    p.Txt(iz+13.,tope+6.,Nombre,14.,Claro,true,ww-22.);
    const double dw=FMath::Min(w-ww-14.,p.Mide(Detalle,11.8,true)+23.);
    p.Caja(de-dw,tope,dw,36.,Noche,.88f);
    p.Txt(de-dw+10.,tope+9.,Detalle,11.8,Plano==EPlano::Estructura?Dorado:Azul,true,dw-20.,2);
    if(Ajustes.Guias){
        struct FGuiaUV {XY Centro;int Id=0,Lado=0;double Altura=0.;};
        TArray<FGuiaUV> orden;
        int n[2]={0,0};
        for(int i=0;i<Anclas.Num();++i){
            const FMarca& m=Anclas[i];XY uv;
            if(!Cam.Proyectar(m.P,uv))continue;
            int lado=m.Lado>0?1:0;
            if(uv.X<iz+w*.264)lado=0;
            else if(uv.X>de-w*.264)lado=1;
            const double y=.53*uv.Y+.47*L(tope,pie,Lim(m.Alto));
            orden.Add({uv,i,lado,y});n[lado]++;
        }
        orden.Sort([](const FGuiaUV& a,const FGuiaUV& b){return a.Centro.Y<b.Centro.Y;});
        double ultimo[2]={tope+17.,tope+17.};
        for(const auto& f:orden){
            const int j=f.Lado;
            const auto& m=Anclas[f.Id];
            const uint32 col=m.Color;
            const double alto=FMath::Clamp(f.Altura,ultimo[j]+43.,pie-65.-43.*(--n[j]));
            ultimo[j]=alto;
            const double largo=FMath::Min(w*.255,p.Mide(m.Nombre,12.,true)+21.);
            const double x=j?de-largo:iz,fin=j?x:x+largo;
            double y=alto;
            if((j?f.Centro.X>fin-11.:f.Centro.X<fin+11.)&&std::abs(y-f.Centro.Y)<22.){
                // Si la etiqueta cae sobre su punto, guiar la línea hacia el lado libre.
                const double a=f.Centro.Y<.5*(pie+tope)?f.Centro.Y+32.:f.Centro.Y-32.;
                if(a>=alto-7.&&a<pie-65.-43.*n[j])y=a;
            }
            ultimo[j]=y;
            const double tx=fin+(j?-13.:13.);
            p.Linea2(f.Centro.X,f.Centro.Y,tx,y,0x06121F,2.8,.64f);
            p.Linea2(f.Centro.X,f.Centro.Y,tx,y,col,1.3,.9f);
            p.Linea2(tx,y,fin,y,col,1.45);
            p.Caja(x,y-15.,largo,30.,Noche,.96f);
            p.Caja(j?de-2.:x,y-15.,2.,30.,col);
            p.Txt(x+9.,y-9.7,m.Nombre,12.,Claro,true,largo-18.,1);
            PuntoF(p,f.Centro.X,f.Centro.Y,4.7,Noche);
            PuntoF(p,f.Centro.X,f.Centro.Y,3.2,col);
        }
    }
    // Regla referida al plano de la cámara que atraviesa el objetivo.
    // El espacio local se proyecta a 30 unidades de motor por altura de encuadre.
    p.Caja(iz,pie-35.,w,35.,Noche,.93f);
    const bool mostrar=Cam.Mm>0.&&Cam.Altura>0.&&Cam.Px>0.;
    p.Txt(iz+11.,pie-27.,Procedencia,11.6,Gris,false,w-(mostrar?212.:22.));
    if(mostrar){
        const double pxmm=(30.*Cam.Px)/(Cam.Mm*Cam.Altura);
        const double medida=97./pxmm;
        const double unidad=std::pow(10.,std::floor(std::log10(medida)));
        const double barra=unidad*(medida>=unidad*5.?5.:medida>=unidad*2.?2.:1.);
        const double extremo=de-86.,a=extremo-barra*pxmm;
        p.Linea2(a,pie-15.,extremo,pie-15.,Claro,2.4);
        for(double x:{a,extremo})p.Linea2(x,pie-21.,x,pie-13.,Claro,1.6);
        p.Txt(extremo+7.,pie-27.,DistanciaF(barra),12.,Claro,true,69.,1);
    }
}

static double ZoomProceso(int paso)
{
    if(paso==1||paso==2||paso==3||paso==4||paso==172||paso==174||paso==175||paso==180)return .801;
    if(EsCabeza(paso))return .83;
    if(EsLongitud(paso))return .792;
    if(paso==161)return .845;
    return .773;
}
bool FVisor::Orden(const FString& orden,double f)
{
    const FString clave=orden.Mid(8);
    const int n=P();
    if(clave==TEXT("guia")){Ajustes.Reponer(n);return true;}
    if(clave==TEXT("metodo")){Ajustes.Metodo=!Ajustes.Metodo;return true;}
    if(clave==TEXT("rotulos")){Ajustes.Guias=!Ajustes.Guias;return true;}
    if(clave==TEXT("foco")){Ajustes.Foco=Lim(f);Ajustes.Capa=-1;return true;}
    if(clave==TEXT("valor")){Ajustes.Valor=Lim(f);return true;}
    if(clave==TEXT("segundo")){Ajustes.Segundo=Lim(f);return true;}
    if(clave==TEXT("vasos")){Ajustes.Foco=.215;return true;}
    if(clave==TEXT("cuerpo")){Ajustes.Foco=.0;return true;}
    if(clave==TEXT("region")){Ajustes.Foco=.145;return true;}
    if(clave==TEXT("haz")){Ajustes.Foco=.359;return true;}
    if(clave==TEXT("fibra")){Ajustes.Foco=.598;return true;}
    if(clave==TEXT("proceso")){Ajustes.Foco=ZoomProceso(n);return true;}
    if(clave==TEXT("pdb")&&M.Modelo&&Datos){Ajustes.Foco=.919;Ajustes.Capa=0;return true;}
    for(int i=0;i<3;++i){
        if(clave==TEXT("capa.")+Entero(i)&&M.Modelo&&Datos){
            Ajustes.Capa=i;Ajustes.Foco=i==0?.915:i==1?.969:.999;return true;
        }
        if(clave==TEXT("caso.")+Entero(i)){
            if(n==174&&i<2&&Ajustes.Metodo){
                Ajustes.Segundo=(i==0?7.7:15.2)/20.;return true;
            }
            if(n!=4&&n!=6&&n!=167&&!EsPCr(n))return false;
            if((n==4||n==167)&&i==2)return false;
            Ajustes.Condicion=i;return true;
        }
    }
    if(clave==TEXT("constante")&&EsPCr(n)){
        Ajustes.Valor=M.PCr.Media()/120.;return true;
    }
    if(clave==TEXT("meseta")&&EsLongitud(n)){
        Ajustes.Valor=.15/1.6;return true;
    }
    if(clave==TEXT("distante")&&EsLongitud(n)){
        Ajustes.Valor=1.;return true;
    }
    if(clave==TEXT("equilibrio")&&n==3){
        Ajustes.Valor=M.B;Ajustes.Segundo=M.B;return true;
    }
    if(clave==TEXT("caudal")&&EsFick(n)){
        // Dos combinaciones con el mismo uso de 15 mL/min.
        const bool elegir=std::abs(M.Sangre.Sangre-250.)<.1;
        Ajustes.Valor=elegir?.1875:.5;
        Ajustes.Segundo=elegir?1./3.:2./3.;
        return true;
    }
    if(clave==TEXT("muestra")&&EsMuestra(n)){
        Ajustes.Medicion=Ajustes.Medicion?0:1;return true;
    }
    return false;
}

#include "AstraContraccionMetodos.inl"
#include "AstraContraccionGraficas.inl"
#include "AstraContraccionDiagrama.inl"
#include "AstraContraccionMuestra.inl"
#include "AstraContraccionMandos.inl"
