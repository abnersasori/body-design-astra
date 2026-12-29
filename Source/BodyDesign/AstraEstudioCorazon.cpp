#include "AstraEstudioCorazon.h"
#include "AstraPantalla.h"
#include "AstraMedicionSangre.h"
#include "AstraRelato.h"
#include "AstraVenasPulmonares.h"
#include "AstraAcinoEntrada.h"
#include "AstraBarreraEntrada.h"
#include "AstraCanalCardiaco.h"
#include "AstraMiocardio.h"
#include "AstraSarcomeroCorazon.h"
#include "AstraLecturaCaV.h"
#include "AstraRelajacion.h"
#include "AstraContenidoO2.h"
#include "AstraFactorXa.h"
#include "AstraCoronariaFocal.h"
#include "AstraCoronariaOCT.h"
#include "AstraHemostasia.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInterface.h"

using CEstudio=FAstraEstudioCorazon;
namespace CardioEscala {
    using Cam=FAstraLibroFocal::FDestino;
    namespace Pul=AstraVenasPulmonares;
    namespace Cor=AstraCoronariaFocal;
    namespace Hem=AstraHemostasia;
    namespace Cal=AstraCanalCardiaco;
    namespace Xa=AstraFactorXa;
    static Cam Proteina(int k){return {Xa::Centro(k),Xa::Alto(k),Xa::Giro(k),Xa::Elevacion(k)};}
    using Lat=FAstraCorazonCorte;
    static Cam Pulmon(int k,int v){return {Pul::Centro(k,v),Pul::Alto(k,v),Pul::Giro(k,v),Pul::Elevacion(k,v)};}
    static Cam Corazon(int k){return {Lat::Centro(k),Lat::Alto(k),Lat::Giro(k),Lat::Elevacion(k)};}
    static Cam Canal(int k){return {Cal::Centro(k),Cal::Alto(k),Cal::Giro(k),Cal::Elevacion(k)};}
    static Cam Coronaria(int k){return {Cor::Centro(k),Cor::Alto(k),Cor::Giro(k),Cor::Elevacion(k)};}
    static Cam Coagulo(int k){return {Hem::Centro(k),Hem::Alto(k),Hem::Giro(k),Hem::Elevacion(k)};}
    // Al entrar en una región pequeña el centro se acerca con el cambio de escala.
    // Se aplica a estructuras registradas en las mismas coordenadas.
    static Cam Viajar(const Cam& a,const Cam& b,double u){
        if(u<=0.)return a;
        if(u>=1.)return b;
        double alto=a.Alto*FMath::Pow(b.Alto/a.Alto,u);
        double z=FMath::Abs(a.Alto-b.Alto)>.000001?(alto-b.Alto)/(a.Alto-b.Alto):1.-u;
        return {b.Punto+(a.Punto-b.Punto)*z,alto,a.Giro+u*FMath::FindDeltaAngleDegrees(a.Giro,b.Giro),FMath::Lerp(a.Elev,b.Elev,u)};
    }
    // El corte, las inserciones y los rótulos están en el mismo sistema de
    // coordenadas. Las paradas se calculan desde las frases, sin acumular dt,
    // para recuperar la misma perspectiva al volver a un instante de la clase.
    static void SeguirElCorte(Cam& cam,int escena,double f){
        auto ir=[&](double de,double hasta,const Cam& meta){
            if(f>de)cam=Viajar(cam,meta,FMath::SmoothStep(de,hasta,f));
        };
        auto local=[](double u,double v,double d,double campo,double giro,double elev){
            return Cam{Lat::Posicion(u,v,d),campo,giro,elev};
        };
        switch(escena){
        case 5: // Punta, cavidad izquierda, mitral, aurículas, tricúspide y tabique.
            ir(.85,1.93,local(2.10,-2.33,.92,11.75,-130.,25.));
            ir(2.60,3.85,local(2.27,.90,.25,10.22,-131.,25.));
            ir(5.95,7.22,local(-1.45,.76,.37,10.68,-122.,23.));
            ir(7.95,8.88,local(-1.42,-1.18,.72,10.25,-121.,23.));
            ir(9.17,10.37,Corazon(2));
            ir(12.87,13.89,Corazon(11));
            break;
        case 6: // La pared sigue en continuidad con ambos ventrículos.
            ir(.22,1.17,local(.66,-2.28,1.52,8.36,-129.,26.));
            ir(1.96,2.86,local(1.03,-3.46,1.04,9.27,-130.,26.));
            ir(3.04,3.96,local(.67,-1.48,1.19,9.98,-131.,26.));
            ir(4.65,6.09,Corazon(11));
            break;
        case 8: // Seguir las cuerdas en la cara ventricular derecha.
            ir(.79,1.93,local(-1.61,.33,.35,6.68,-119.,22.));
            ir(4.22,5.61,local(-1.89,-1.30,.60,5.25,-119.,23.));
            ir(6.84,7.93,local(-1.57,-2.48,1.18,6.19,-120.,23.));
            ir(8.79,9.96,Corazon(4));
            break;
        case 10: // Mantener la raíz pulmonar en el encuadre al subir desde el tracto de salida.
            ir(.65,1.86,local(-.44,.25,1.28,11.52,-132.,25.));
            ir(3.52,4.88,Cam{Lat::PuntoAnatomico(1936),8.42,-133.,25.});
            ir(5.40,6.25,Corazon(1));
            ir(12.08,12.91,Cam{Lat::PuntoAnatomico(1936),8.42,-133.,25.});
            break;
        case 12: // Desde la inserción de la valva hasta el relieve papilar del mismo lado.
            ir(2.81,3.92,local(2.52,.31,.26,6.38,-132.,24.));
            ir(4.60,5.51,local(2.12,-.24,.48,4.98,-132.,24.));
            ir(5.98,6.93,local(2.02,-1.72,1.02,5.37,-131.,24.));
            ir(7.57,8.54,local(2.37,-2.70,1.06,6.17,-132.,25.));
            ir(9.12,10.27,Corazon(3));
            break;
        case 15: // Comparar paredes a la misma escala, sin cambiar el plano de corte.
            ir(.90,1.81,local(2.72,-2.28,1.38,8.82,-130.,28.));
            ir(2.89,3.61,local(-1.71,-2.28,1.38,8.82,-130.,28.));
            ir(3.91,4.74,local(.69,-2.28,1.38,10.48,-130.,28.));
            ir(7.91,9.11,local(2.57,-2.28,1.38,8.82,-130.,28.));
            ir(11.62,12.78,Corazon(11));
            break;
        default:break;
        }
    }
    // La narración recorre el mismo ciclo que la simulación interactiva.
    // Se dilata el tiempo alrededor de la inversión de presión. La posición de
    // cada valva y las cifras del panel siempre se leen de la misma muestra.
    struct Instante {double frase,t;};
    template<int n> static double Curva(double f,const Instante (&p)[n]){
        if(f<=p[0].frase)return p[0].t;
        for(int j=1;j<n;++j)if(f<p[j].frase){
            const auto& a=p[j-1];const auto& b=p[j];
            const double u=(f-a.frase)/(b.frase-a.frase);
            return FMath::Lerp(a.t,b.t,u*.58+.42*u*u*(3.-2.*u));
        }
        return p[n-1].t;
    }
    static double VistaValvular(int vista,double f,double t){
        constexpr Instante anclaje[]={{0.,.49},{1.35,.63},{4.,.78},{6.,.94},{7.4,1.03},{8.8,1.33},{9.55,1.442},{10.2,1.743},{10.89,1.78},{11.76,1.788},{13.,1.896},{16.,2.14}};
        constexpr Instante tricuspide[]={{0.,.59},{2.,.717},{3.6,.9},{4.05,.976},{4.9,.986},{5.34,1.012},{7.6,1.13},{10.,1.286},{12.,1.358}};
        constexpr Instante pulmonar[]={{0.,.036},{2.,.154},{3.,.188},{3.46,.237},{3.92,.247},{4.93,.358},{5.8,.427},{6.52,.46},{7.31,.468},{8.,.508},{11.,.665},{14.,.765}};
        constexpr Instante mitral[]={{0.,.232},{2.,.321},{4.,.453},{5.72,.568},{6.4,.58},{7.04,.653},{7.72,.758},{8.3,.919},{8.96,.964},{9.76,.976},{10.19,1.01},{12.,1.052}};
        constexpr Instante aortica[]={{0.,.71},{2.,.821},{4.5,.95},{5.,.99},{5.98,1.048},{6.4,1.06},{6.94,1.073},{7.24,1.145},{9.,1.26},{10.8,1.37},{11.68,1.711},{13.,1.966}};
        switch(vista){
        case 8:return Curva(f,anclaje);
        case 9:return Curva(f,tricuspide);
        case 11:return Curva(f,pulmonar);
        case 13:return Curva(f,mitral);
        case 14:return Curva(f,aortica);
        default:return .178*t;
        }
    }
#include "AstraLecturaLatido.inl"
    static double Fase(double tiempo,int k){
        // La llave es el instante mecánico, sin saltar a otra ilustración.
        // Los intervalos se obtienen de los cruces de presión de la simulación en reposo.
        constexpr double inicio[]={0.,.573,.045,.176,.262,.453};
        constexpr double fin[]={.8,.842,.166,.258,.448,.570};
        if(k<1||k>5)return tiempo*.155;
        double u=FMath::Frac(tiempo/5.4);
        return FMath::Lerp(inicio[k],fin[k],FMath::SmoothStep(.045,.92,u));
    }
}
bool CEstudio::Plana()const{return Es(TEXT("xenium"))||Es(TEXT("ecg"))||(Es(TEXT("clinica"))&&!Caso.Par3D())||(Es(TEXT("xa"))&&VistaXa<0);}
bool CEstudio::Lector()const{return Plana()||Es(TEXT("clinica"))||Es(TEXT("confocal"))||Es(TEXT("abdomen"));}
CEstudio::Ventana CEstudio::Area(double w,double h,bool film)const{
    const double arriba=film?64.:78.;
    const double pie=film?94.:119.;
    double panel=Lector()?0.:film?(Es(TEXT("corte"))||Es(TEXT("venas"))||Es(TEXT("plaqueta"))||(Es(TEXT("pulso"))&&N().Nivel==2)?0.:420.):411.;
    if(Es(TEXT("clinica"))&&Caso.Par3D())panel=FMath::Min(w*.465,(h-arriba-pie)*.99);
    if(Es(TEXT("oct")))panel=FMath::Min(540.,w*.343);
    const double lado=film?14.:18.;
    return {lado,arriba,w-2.*lado-panel,h-arriba-pie,panel,pie};
}
void CEstudio::Capas(A& a,int visible){
    if(visible==Capa)return;
    Capa=visible;
    bool opaco[10]={},sombra[10]={};
    TArray<FColor> c;c.Init(FColor(0,0,0,255),a.NumeroDePiezasFoco());
    if(visible){
        if(visible==2&&c.IsValidIndex(2247)){
            c[2247]=FColor(0,121,0,255);sombra[9]=true;
        }
        for(int i=432;i<722&&c.IsValidIndex(i);++i){
            c[i]=FColor(0,visible==2?72:37,0,255);sombra[1]=true;
        }
        if(visible==1){
            if(c.IsValidIndex(431)){c[431]=FColor(0,209,0,255);sombra[0]=true;}
            if(c.IsValidIndex(506))c[506]=FColor(0,80,0,255);
            for(int i=2242;i<2247&&c.IsValidIndex(i);i++){c[i]=FColor(0,184,0,255);sombra[8]=true;}
        }
        if(visible==2){
            for(int i=2182;i<2224&&c.IsValidIndex(i);i++){c[i]=FColor(0,68,0,255);sombra[6]=true;}
        }
    }
    for(int i=0;i<10;++i){
        if(a.S[i].IsValid())a.S[i]->SetVisibility(opaco[i]);
        if(a.G[i].IsValid())a.G[i]->SetVisibility(sombra[i]);
    }
    a.ActualizarPiezasFoco(MoveTemp(c));
}
void CEstudio::Construir(A& a,D& d,F::FDestino& cam,FAstraDibujo& e,double dt,const Ventana& v,double& x,double& y){
    using namespace CardioEscala;
    const int k=N().Nivel;
    const bool guia=d.Relato&&!d.Libro->Libre;
    double t=Tiempo;
    if(Es(TEXT("clinica"))&&Caso.Par3D()){
        if(k==7||k==11)AstraMedicionSangre::Construir(e,k,Caso.Instante(),t,cam.Punto,cam.Alto,cam.Giro,cam.Elev);
        else Cor::ConstruirCaso(e,k,t,Caso.Instante(),Caso.Control(),cam.Punto,cam.Alto,cam.Giro,cam.Elev);
        cam.Alto*=FMath::Max(1.,v.H/v.W);
        return;
    }
    const double acercar=FMath::SmoothStep(.02,guia?3.55:.97,Tiempo);
    const bool previo=Nodos.IsValidIndex(Anterior)&&Anterior+1==Actual&&Nodos[Anterior].Familia==N().Familia;
    // La salida del ventrículo derecho conecta con el mismo pulmón y la
    // misma sección alveolar de la entrada. No arrastrar el material ni la
    // deformación del corte del corazón a una muestra con otras unidades.
    if(guia&&Actual==10&&!Exterior&&Es(TEXT("corte"))&&FraseContinua>=7.&&FraseContinua<12.){
        EnlacePulmon=true;
        const double f=FraseContinua;
        if(f<9.){
            Pul::AcompanamientoArterial(e,f,cam.Punto,cam.Alto,cam.Giro,cam.Elev);
        }else if(f<11.){
            MuestraAire=true;
            AstraBarreraEntrada::Intercambio(e,cam,f,t);
        }else{
            const double tramo=12.48+1.89*FMath::SmoothStep(11.,11.98,f);
            Pul::Guiar(e,0,tramo,t,cam.Punto,cam.Alto,cam.Giro,cam.Elev);
        }
        return;
    }
    if(Es(TEXT("abdomen"))){
        Abdomen.Construir(e,guia?0.:dt,v.X,v.Y,v.W,v.H);
        if(!guia&&Abdomen.Etapa()!=k){
            const auto id=TEXT("abdomen_")+FString::FromInt(Abdomen.Etapa());
            if(Indice.Contains(id)){Actual=Indice.FindRef(id);Inicio(d);}
        }
        cam={Abdomen.Centro(),Abdomen.Alto(),Abdomen.Giro(),Abdomen.Elevacion()};
        x=Abdomen.FraccionX();y=Abdomen.FraccionY();
    }else if(Es(TEXT("confocal"))){
        Micro.Dirigir(guia?FraseContinua:-1.);
        Micro.Construir(e,guia?0.:dt);
        cam={Micro.Centro(),Micro.Alto(),Micro.Giro(),Micro.Elevacion()};
        x=Micro.FraccionX();y=Micro.FraccionY();
    }else if(Es(TEXT("venas"))){
        if(guia||FraseLocal>=0){
            const double tramo=FraseContinua;
            if(k==0&&tramo>=6.8&&tramo<12.17){
                MuestraAire=true;
                if(tramo<9.26){
                    AcinoListo=AstraAcinoEntrada::Construir(a,e,cam,tramo);
                    if(AcinoListo)return;
                    // Si falta la muestra no sustituirla con una falsa medición.
                    MuestraAire=false;
                    Pul::Guiar(e,0,6.23,t,cam.Punto,cam.Alto,cam.Giro,cam.Elev);
                }else if(tramo<11.34){
                    Hemoglobina=tramo>=11.16;
                    AstraBarreraEntrada::Construir(e,cam,tramo,t);
                }else{
                    Hemoglobina=AstraContenidoO2::Escena(e,cam,FMath::Lerp(7.48,10.43,FMath::SmoothStep(11.34,11.91,tramo)),t,.98);
                }
                return;
            }
            Pul::Guiar(e,k,tramo,t,cam.Punto,cam.Alto,cam.Giro,cam.Elev);
            if(k==3){
                // Frenar en el último llenado y acompañar el cambio de presión.
                const double referencia=N().Inicios.IsValidIndex(9)?N().Inicios[9]-N().Inicios[0]:0.;
                const double fase=.443+.080*(t-referencia);
                Corte.MitralPosterior(e,fase);
            }
            return;
        }
        cam=Pulmon(k,Vena);
        if(k&&previo&&acercar<1.){
            const Cam ant=Pulmon(k-1,Vena);
            const double m=FMath::Min(1.,FMath::Max(0.,(acercar-.13)/.87));
            cam=Viajar(Viajar(ant,cam,.52),cam,m);
        }
        Pul::Construir(e,k,t,Vena);
        if(k==3)Corte.MitralPosterior(e,.16*t);
    }else if(Es(TEXT("xa"))&&VistaXa>=0){
        cam=Proteina(VistaXa);
        if(guia&&VistaXa>0){
            const double comienza=VistaXa==1?16.:19.;
            cam=Viajar(Proteina(VistaXa-1),cam,FMath::SmoothStep(comienza,comienza+.92,FraseContinua));
        }
        Xa::Construir(e,t,VistaXa,1.,cam.Alto*1.e4);
    }else if(Es(TEXT("canal"))){
        cam=Canal(k);
        Corte.Reposo.Reset();
        double reloj=guia&&Tiempos.IsValidIndex(26)?t+Comienzo-Tiempos[26]:t;
        const double parte=guia?FraseContinua:0.;
        int detalle=k;
        if(k==3&&(guia||previo)){
            // De la boca del túbulo al corte que deja ver la cisterna.
            const double u=guia?FMath::SmoothStep(.14,1.96,parte):acercar;
            const double u0=FMath::SmoothStep(0.,.8,u);
            const Cam inicio={Cal::Deformar(FVector(0.,8.85,.01),reloj*.33,ModeloCa),4.01,-96.,5.};
            const Cam entrada={FVector(0.,8.989,-.027),1.73,-107.,10.};
            cam=u<.8?Viajar(inicio,entrada,u0):Viajar(entrada,cam,FMath::SmoothStep(.8,1.,u));
            if(u<.8)detalle=0;
            else cam.Punto=Canal(3).Punto;
        }else if(k>0&&previo){
            // 3, 1, 2 y 4 comparten el origen local del suelo del túbulo en µm.
            const int ant=Nodos[Anterior].Nivel;
            const double u=guia?FMath::SmoothStep(.04,k==1?1.53:.99,parte):acercar;
            cam=Viajar(Canal(ant),cam,u);
            if(u<(k==1?.756:k==2?.34:.54))detalle=ant;
        }
        if(guia&&k==3&&parte>=10.55){
            cam=Viajar(cam,Canal(1),.424*FMath::SmoothStep(10.55,11.98,parte));
        }
        if(guia&&k==1&&parte<1.54){
            const double u=FMath::SmoothStep(.02,1.48,parte);
            const double q=.424+.576*u;
            cam=Viajar(Canal(3),Canal(1),q);
            detalle=q<.756?3:1;
        }
        if(Actual==29&&AstraRelajacion::Escena(e,cam,FraseContinua,reloj))return;
        if(Actual==30&&AstraLecturaCaV::Escena(e,cam,FraseContinua,reloj))return;
        if(AstraSarcomeroCorazon::Escena(e,cam,Actual,FraseContinua,reloj,ModeloCa,&Corte.Reposo))return;
        Cal::Construir(e,reloj*.33,detalle,Calcio,.0001,ModeloCa,&Corte.Reposo);
        if(k==0)AstraMiocardio::Celula(e,cam,reloj,(guia||FraseLocal>=0)?FraseContinua:-1.,Vecinas,ModeloCa,Corte.Reposo);
        else if(k==3&&detalle==0){
            e.Rotulos.Reset();
            e.Rotulo(Cal::Deformar(FVector(0.,9.,0.),reloj*.33,ModeloCa),TEXT("Túbulo T"),-1,0.,0xA1D3D7);
        }
    }else if(Es(TEXT("coronaria"))||Es(TEXT("oct"))||Es(TEXT("viscosidad"))){
        const bool oct=Es(TEXT("oct"));
        int nivel=oct?2:Es(TEXT("viscosidad"))?2:k>=6?0:k<=2?k:k==3?2:3;
        cam=Coronaria(nivel);
        double corte=nivel;
        if(k==1&&Es(TEXT("coronaria"))&&previo&&acercar<1.){
            corte=acercar;cam=Viajar(Coronaria(0),cam,corte);
        }else if(k==2&&Es(TEXT("coronaria"))&&previo&&acercar<1.){
            corte=1.+acercar;cam=Viajar(Coronaria(1),cam,acercar);
        }else if(k==4&&Es(TEXT("coronaria"))&&previo&&acercar<1.){
            corte=2.+acercar;cam=Viajar(Coronaria(2),cam,acercar);
        }
        if(guia&&Es(TEXT("coronaria"))&&k>=3&&k<=5){
            double esc[]={0.,.33,.56,1.};
            Trauma=FMath::Lerp(esc[k-3],esc[k-2],FMath::SmoothStep(.08,.44,Progreso));
        }
        if(guia&&Es(TEXT("viscosidad")))Hto=.45+.11*FMath::SmoothStep(.15,.53,Progreso);
        Cor::Construir(e,corte,t,Trauma,Hto);
        if(oct)Cor::MarcarPlanoOCT(e,PlanoOCT);
    }else if(Es(TEXT("plaqueta"))||Es(TEXT("farmaco"))){
        cam=Coagulo(k);
        if(previo&&k>=4&&acercar<1.){
            Cam ant=Coagulo(k-1);
            double parte=FMath::Clamp(1.-FMath::Loge(3.2)/FMath::Max(.001,FMath::Loge(ant.Alto/cam.Alto)),.0,1.);
            cam=Viajar(ant,cam,parte+(1.-parte)*acercar);
        }
        const bool seguir=guia||FraseLocal>=0;
        double instante=t,bloqueo=COX;
        if(seguir)Hem::Guiar(Actual,FraseContinua,t,cam.Punto,cam.Alto,cam.Giro,cam.Elev,instante,bloqueo);
        if(seguir&&Actual==83)COX=bloqueo;
        Hem::Construir(e,instante,k,bloqueo,cam.Alto*10000.,seguir?Actual:-1,seguir?FraseContinua:-1.);
    }else if(Es(TEXT("electrodos"))){
        auto p=FAstraECG::Electrodo(Contacto);
        if(Contacto<2)cam={FVector(0.,2.,18.),77.,-90.,0.};
        else if(Contacto<4)cam={FVector(0.,1.,-49.),78.,-90.,0.};
        else cam={FVector(4.,6.,41.),35.,Contacto>7?-134.:-98.,8.};
        for(int i=0;i<10;i++){
            const FVector normal=FAstraECG::NormalElectrodo(i);
            const FVector pos=FAstraECG::Electrodo(i)+normal*.26;
            e.Bola(pos,FVector(.23,1.17,1.17),0xCAD1CE,normal.Rotation(),20);
            e.Bola(pos+normal*.3,FVector(.21,.54,.54),i==Contacto?P::Oro:0x327F9D,normal.Rotation(),16);
            if((Contacto>=4)==(i>=4))e.Rotulo(pos+normal*.53,FAstraECG::NombreElectrodo(i),i%2?1:-1,0.,i==Contacto?P::Oro:P::Menta);
        }
        if(Marcador<0)Destino=p;
    }else{
        const bool fase=Es(TEXT("ciclo")),pulso=Es(TEXT("pulso")),dano=Es(TEXT("lesion"));
        int plano=Exterior?0:Es(TEXT("corte"))?FMath::Max(k,1):pulso?(k==2?13:9):dano?k:1;
        cam=Corazon(plano);
        if(previo&&Es(TEXT("corte"))&&acercar<1.){
            const Cam ant=Corazon(Nodos[Anterior].Nivel);
            if(FMath::Abs(FMath::FindDeltaAngleDegrees(ant.Giro,cam.Giro))<37.&&FMath::Abs(ant.Elev-cam.Elev)<29.)cam=Viajar(ant,cam,acercar);
        }
        if(guia&&Es(TEXT("corte"))&&!Exterior){
            if(Actual==6)cam=Corazon(11);
            SeguirElCorte(cam,Actual,FraseContinua);
        }
        if(pulso&&k==1&&!Exterior&&!guia){
            const double rel=guia?FMath::SmoothStep(4.,6.23,FraseContinua):.77;
            cam.Alto=FMath::Lerp(10.76,12.85,rel);
            cam.Punto=Lat::Posicion(.03,FMath::Lerp(1.48,-1.24,rel),1.19);
        }
        if((fase||(pulso&&k<2))&&!Exterior){
            if(guia)cam=Lectura(Actual,FraseContinua,plano);
            else if(fase){
                if(VistaCiclo==1)cam=Corazon(3);
                else if(VistaCiclo==2){plano=7;cam=Corazon(7);}
                else if(VistaCiclo==3)cam=Corazon(11);
                else if(VistaCiclo<0&&k>0&&k<6)cam=Lectura(Actual,k==1?5.5:k==4?2.3:k==5?6.:1.4,plano);
            }
        }
        Corte.Posterior=false;
        if(plano==10&&guia){
            const double girar=FMath::SmoothStep(5.15,6.34,FraseContinua)*(1.-FMath::SmoothStep(10.14,11.46,FraseContinua));
            if(girar>0.)cam=Viajar(cam,{FVector(-.48,.64,44.81),15.82,42.2,8.},girar);
            Corte.Posterior=girar>.56;
        }
        if(Exterior){
            const double ancho=guia&&Actual==4?
                FMath::SmoothStep(5.59,6.52,FraseContinua)*(1.-FMath::SmoothStep(9.37,10.11,FraseContinua)):
                ConSoporte?1.:0.;
            cam.Alto*=1.+.74*ancho;
            cam.Giro+=ancho*FMath::FindDeltaAngleDegrees(cam.Giro,-94.);
            cam.Elev=FMath::Lerp(cam.Elev,6.5,ancho);
        }
        Latido=FaseManual>=0.?FaseManual:guia&&(fase||(pulso&&k<2))?TiempoClase(Actual,FraseContinua,t):fase?Fase(t,k):pulso?(k==0?.077*t:k==1?.084+.046*t:.132*t):
            (guia&&Es(TEXT("corte"))&&!Exterior?VistaValvular(Actual,FraseContinua,t):.178*t);
        Corte.Resolver(Dano,Carga,Oxigeno);
        if(Actual==22&&!Exterior){
            const double momento=guia?FraseContinua:VistaCiclo==4?7.64:VistaCiclo==5?12.83:VistaCiclo==6?11.44:VistaCiclo==7?16.4:0.;
            Corte.Reposo.Reset();
            Hemoglobina=AstraContenidoO2::Escena(e,cam,momento,t,Oxigeno);
            if(Hemoglobina)return;
        }
        Corte.Construir(e,Latido,plano,Exterior,Vasos,pulso&&k!=2,Via&&!pulso);
        if(pulso&&k==2&&!Exterior)AstraMiocardio::Pared(e,Corte,cam,t,guia?FraseContinua:3.18+Profundidad*5.53);
        if(ConSoporte&&Exterior){
            e.Rotulo(FVector(.717,9.322,46.997),TEXT("Esternón"),1,2.,0xE6D4B0);
            e.Rotulo(FVector(9.771,2.9,47.3),TEXT("Pulmón izquierdo"),1,.5,0xFFBDAC);
            e.Rotulo(FVector(-9.05,3.5,47.5),TEXT("Pulmón derecho"),-1,.5,0xFFBDAC);
            e.Rotulo(FVector(2.594,3.471,39.731),TEXT("Diafragma"),-1,-2.,0xE6D4B0);
        }
    }
}



void CEstudio::Camara(A& a,D& d,double dt,double w,double h){
    using V=FVector;
    using V2=FVector2D;
    if(!Nodos.IsValidIndex(Actual))return;
    auto& f=*d.Libro;
    auto* mesh=a.Malla.Get();
    if(Busqueda.Actualizar()){Mensaje=Busqueda.Error;Resultado=0;}
    const bool guia=d.Relato&&!f.Libre;
    const double delta=FMath::Clamp(dt,0.,.13);
    const bool film=a.Grabador.IsValid()&&!Revisar;
    const auto v=Area(w,h,film);
    if(!guia&&!Parado){Tiempo+=delta;f.T=Tiempo;}
    Capas(a,Es(TEXT("electrodos"))?2:ConSoporte&&Exterior?1:0);
    VerParche=false;Hemoglobina=false;MuestraAire=false;AcinoListo=false;EnlacePulmon=false;
    auto& e=a.E;e.Inicia();e.T=Tiempo;e.Capa=0;
    f.Anclas.Reset();f.Pantalla.Reset();
    if(Plana()){mesh->SetVisibility(false);return;}
    F::FDestino cam;
    double x=.5,y=.504;
    Construir(a,d,cam,e,Parado?0.:delta,v,x,y);
    const double mult=a.Grabador?1.:1.-FMath::Exp(-9.*delta);
    Centro+=(double(!Pieza.IsEmpty())-Centro)*mult;
    Aumento+=(Zoom-Aumento)*mult;
    if(Centro>.001){
        for(const auto& marca:e.Rotulos)if(marca.Texto==Pieza){Destino=marca.Ancla;break;}
        cam.Punto=FMath::Lerp(cam.Punto,Destino,Centro);
        cam.Alto*=FMath::Pow(.585,Centro);
    }
    if(!Lector()&&!Es(TEXT("electrodos"))){
        if(film&&v.Panel<1.)cam.Alto*=.958;
        // Evitar forzar una imagen cuadrada de óptica contra un panel estrecho.
        if(Es(TEXT("oct")))cam.Alto*=1.11;
        else if((Es(TEXT("venas"))||EnlacePulmon)&&!MuestraAire)cam.Alto*=1.09;
    }
    const double focal=.5*w/FMath::Tan(FMath::DegreesToRadians(a.Cam->GetCameraComponent()->FieldOfView*.5));
    cam.Giro+=d.Giro;cam.Elev=FMath::Clamp(cam.Elev+d.Elevacion,-90.,90.);
    const FRotator rot(-cam.Elev,cam.Giro,0.);
    const FRotationMatrix ejes(rot);
    const V eje=rot.Vector(),der=ejes.GetScaledAxis(EAxis::Y),arr=ejes.GetScaledAxis(EAxis::Z);
    const double px=v.X+v.W*x,py=v.Y+v.H*y;
    if(Es(TEXT("confocal"))){
        Micro.Enmarcar(eje,der,arr,focal,w,h,px,py,v.W,v.H,Aumento,cam.Punto,cam.Alto);
    }
    Campo=FMath::Max(1.e-8,cam.Alto/Aumento);Pixel=v.H/Campo;
    Distancia=focal/Pixel;
    const V observador=cam.Punto-(eje+der*((px-.5*w)/focal)+arr*((.5*h-py)/focal))*Distancia;
    const bool micro=Es(TEXT("confocal")),canal=Es(TEXT("canal"))||Hemoglobina;
    const double escala=Capa==0&&(Campo<15.||canal||micro||MuestraAire)?28./Campo:1.;
    const bool late=!EnlacePulmon&&!Hemoglobina&&(Es(TEXT("corte"))||Es(TEXT("pulso"))||Es(TEXT("lesion"))||Es(TEXT("ciclo")));
    const bool celulaGrande=Hemoglobina&&cam.Alto>3.8;
    const V origen=late?FAstraCorazonCorte::Centro(0):micro||canal||MuestraAire?V::ZeroVector:
        (Es(TEXT("venas"))||EnlacePulmon)?V(0.,0.,46.):cam.Punto;
    // Evitar que el tejido del atlas introduzca moteado en vidrio y fluido.
    const bool vidrio=Es(TEXT("clinica"))&&(N().Nivel==11||(N().Nivel==7&&Caso.Instante()>=6.));
    const double parametro=vidrio?.00031:late?18.:micro?4.:celulaGrande?4.:canal?.00031:Campo;
    F::Transferir(e.Piel[0],mesh,f.Material.IsValid(),origen,cam.Punto,escala,parametro,0,(late||(canal&&!Hemoglobina))?&Corte.Reposo:nullptr);
    F::Transferir(e.Piel[1],mesh,false,origen,cam.Punto,escala,parametro,1);
    mesh->SetVisibility(!e.Piel[0].V.IsEmpty()||!e.Piel[1].V.IsEmpty());
    const V ojo=escala==1.?observador:(observador-cam.Punto)*escala;
    a.Cam->SetActorLocationAndRotation(ojo,rot);
    if(Es(TEXT("abdomen")))Abdomen.Optica(Distancia,false);
    Eje=V2(px,py);d.Eje=d.Objetivo=Eje;d.Radio=v.H*.19;
    f.Centro=cam.Punto;f.Campo=Campo;f.Pixel=Pixel;
    if(Actual==17&&!Exterior&&((guia&&FraseContinua>3.2&&FraseContinua<7.1)||(!guia&&(VistaCiclo==1||VistaCiclo<0)))){
        V pt,norm;
        if(Corte.ParcheMitral(pt,norm)){
            auto proyectar=[&](V p0){
                const V q=p0-observador;
                return V2(w*.5+(q|der)*focal/(q|eje),h*.5-(q|arr)*focal/(q|eje));
            };
            Parche=proyectar(pt);
            NormalParche=(proyectar(pt+norm*.25)-Parche).GetSafeNormal();
            VerParche=Parche.X>v.X+v.W*.18&&Parche.X<v.X+v.W*.82&&Parche.Y>v.Y+v.H*.21&&Parche.Y<v.Y+v.H*.79&&!NormalParche.IsNearlyZero();
        }
    }
    f.Anclas=e.Rotulos;
    for(const auto& r:e.Rotulos){
        V q=r.Ancla-observador;double z=q|eje;
        f.Pantalla.Add(z>Distancia*.028?V2(w*.5+(q|der)*focal/z,h*.5-(q|arr)*focal/z):V2(-1.e6,-1.e6));
    }
}
