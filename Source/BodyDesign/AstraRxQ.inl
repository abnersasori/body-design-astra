#pragma once
// Radiografía PA de enseñanza. Incluir en una sola unidad de traducción.
// BodyParts3D y sala en cm. Las placas publicadas se muestran por separado.
// La proyección del atlas es geométrica, sin unidades de densidad ni exposición.
#include "AstraDibujo.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"

namespace AstraRxQ {
namespace InternaRx {
    enum EGrupo : int32 {
        Sala,Anterior,Posterior,Hepatico,CostadoAnterior,CostadoPosterior,CostadoHepatico,
        Perfil,Seccion,SeccionHepatica,Burbuja,EjemploLibre,Proyeccion,NumMallas
    };
    enum ETrazo : int32 {Derecha,Izquierda,GasGastrico,GasExterno,NumTrazos};
    struct FVerticeRx {
        float X,Y,Z,NX,NY,NZ;
        uint8 R,G,B,A;
    };
    struct FIntervaloRx {float X,Arriba,Abajo;};
    static_assert(sizeof(FVerticeRx)==28 && sizeof(FIntervaloRx)==12);
    struct FMallaRx {
        TArray<FVerticeRx> Vertices;
        TArray<int32> Indices;
    };

    struct FDatosRx {
        FMallaRx M[NumMallas];
        TArray<FIntervaloRx> Trazo[NumTrazos];
        bool Listo=false;
        FDatosRx(){
            Listo=Leer();
            if(!Listo){
                UE_LOG(LogTemp,Warning,TEXT("AstraRxQ requiere el atlas de proyección rxq.bin, versión ASTRXQ03."));
            }
        }
        bool Leer(){
            const FString Ruta=FPaths::ProjectContentDir()/TEXT("Datos/Astra/operacion/rxq.bin");
            TArray<uint8> Datos;
            if(!FFileHelper::LoadFileToArray(Datos,*Ruta)||Datos.Num()<16||Datos.Num()>15000000)return false;
            FMemoryReader Archivo(Datos,true);
            ANSICHAR Marca[8];
            Archivo.Serialize(Marca,8);
            int32 N=0,K=0;
            Archivo<<N<<K;
            if(Archivo.IsError()||FMemory::Memcmp(Marca,"ASTRXQ03",8)!=0||N!=NumMallas||K!=NumTrazos)return false;
            int32 Total=0;
            for(auto& P:M){
                int32 NV=0,NT=0;
                Archivo<<NV<<NT;
                if(Archivo.IsError()||NV<3||NV>52000||NT<1||NT>110000)return false;
                Total+=NV;
                if(Total>200000||Archivo.TotalSize()-Archivo.Tell()<28LL*NV+12LL*NT)return false;
                P.Vertices.SetNumUninitialized(NV);P.Indices.SetNumUninitialized(3*NT);
                Archivo.Serialize(P.Vertices.GetData(),28LL*NV);
                Archivo.Serialize(P.Indices.GetData(),12LL*NT);
                if(Archivo.IsError())return false;
                for(const FVerticeRx& V:P.Vertices){
                    const float L2=V.NX*V.NX+V.NY*V.NY+V.NZ*V.NZ;
                    if(!(FMath::Abs(V.X)<260.f&&FMath::Abs(V.Y)<260.f&&FMath::Abs(V.Z)<260.f&&L2>.97f&&L2<1.03f&&V.A==255))return false;
                }
                for(int32 J:P.Indices)if(J<0||J>=NV)return false;
            }
            for(auto& B:Trazo){
                int32 Largo=0;
                Archivo<<Largo;
                if(Archivo.IsError()||Largo<2||Largo>256||Archivo.TotalSize()-Archivo.Tell()<12LL*Largo)return false;
                B.SetNumUninitialized(Largo);
                Archivo.Serialize(B.GetData(),12LL*Largo);
                if(Archivo.IsError())return false;
                float XPrev=-30.f;
                for(const FIntervaloRx& V:B){
                    if(!(V.X>XPrev&&V.X<30.f&&V.Abajo>20.f&&V.Arriba>V.Abajo&&V.Arriba<52.f))return false;
                    XPrev=V.X;
                }
            }
            return !Archivo.IsError()&&Archivo.Tell()==Archivo.TotalSize();
        }
        void Poner(FAstraDibujo& E,EGrupo Grupo,FVector Despl=FVector::ZeroVector)const{
            FAstraPiel& G=E.Piel[0];
            const FMallaRx& P=M[Grupo];
            const int32 B=G.V.Num();
            // Cuatro bytes RGBA lineales. No aplicar de nuevo la transferencia sRGB.
            for(const FVerticeRx& V:P.Vertices)
                G.Vertice(Despl+FVector(V.X,V.Y,V.Z),FVector(V.NX,V.NY,V.NZ),FColor(V.R,V.G,V.B,V.A));
            for(int32 I=0;I<P.Indices.Num();I+=3)
                G.Cara(B+P.Indices[I],B+P.Indices[I+1],B+P.Indices[I+2]);
        }
        FVector Punto(ETrazo T,double U,double Peso,double Y)const{
            const auto& Q=Trazo[T];
            const double V=FMath::Clamp(U,0.,1.)*(Q.Num()-1);
            const int32 J=FMath::Min(int32(FMath::FloorToInt(V)),Q.Num()-2);
            auto En=[Peso,Y](const FIntervaloRx& A){
                return FVector(A.X,Y,A.Abajo+Peso*(A.Arriba-A.Abajo));
            };
            return FMath::Lerp(En(Q[J]),En(Q[J+1]),V-J);
        }
    };
    constexpr double YPlano=-.28;
    constexpr double FocoY=-166.;
    constexpr double ZCentral=45.5;
    constexpr uint32 Hueso=0xFFD58D,Pulmon=0xF9B6B6,Musculo=0xFFAE72,
        Aire=0x6DE1DC,Higado=0xEFA285,Tejido=0xFFCAA0,Haz=0xFFD052;
    static double S(double U,double A,double B){
        const double V=FMath::Clamp((U-A)/(B-A),0.,1.);
        return V*V*(3.-2.*V);
    }

    static FVector Rayo(double Y){return FVector(-.06*(Y-FocoY),Y,ZCentral);}
    static FVector PA(FVector V,FVector Traslado){
        const double K=180./(V.Y-FocoY);
        return FVector(V.X*K,14.,ZCentral+(V.Z-ZCentral)*K)+Traslado;
    }
    static void Bola(FAstraDibujo& E,FVector P,double R,uint32 Color){
        E.Bola(P,FVector(R,R,R),Color,FRotator::ZeroRotator,12);
    }
    static void Circulo(FAstraDibujo& E,FVector Centro,double R,uint32 Color){
        TArray<FVector> P;
        P.Reserve(29);
        for(int J=0;J<=28;J++){
            const double A=2.*UE_DOUBLE_PI*J/28.;
            P.Add(Centro+FVector(R*FMath::Cos(A),.068,R*FMath::Sin(A)));
        }
        E.Tubo(P,.077,Color,6);
    }
    static void Flecha(FAstraDibujo& E,double Y,double Tam){
        E.Tubo({Rayo(Y-Tam)+FVector(0.,0.,.56*Tam),Rayo(Y),Rayo(Y-Tam)-FVector(0.,0.,.56*Tam)},.128*Tam,Haz,8);
    }
    // El punto viaja solo como ayuda de lectura. No simboliza luz visible,
    // velocidad física, duración de la exposición ni un ajuste del equipo.
    static void SalaPA(FAstraDibujo& E,const FDatosRx& D,int N,double U,
                       FVector& C,double& H,double& G,double& A){
        D.Poner(E,Sala);
        if(N==72){
            const double V=S(U,.025,.96);
            C=FVector(0.,-78.+2.*V,2.+V);
            H=219.-13.*V;G=23.-14.*V;A=4.-1.6*V;
        }else{
            const double V=S(U,.01,.385),W=S(U,.36,.815);
            C=FVector(0.,-76.+6.*V+67.*W,3.+32.*V+15.8*W);
            H=206.-45.*V-80.*W;G=9.-2.*V;A=2.4-.9*W;
            if(U>.14){
                const double Largo=S(U,.14,.70);
                const double Y=-144.82+158.82*Largo;
                if(Y> -144.75)E.Tubo({Rayo(-144.82),Rayo(Y)},H*.00245,Haz,10);
                if(Y> -139.&&Y< -15.15)Bola(E,Rayo(Y),H*.0046,0xFFF5B6);
                if(Y> -92.)Flecha(E,-92.,H*.024);
                if(Y> -27.)Flecha(E,-27.,H*.024);
            }
        }
        if(N==72||U<.342)
            E.Rotulo(FVector(-23.21,-166.,45.5),TEXT("Tubo de rayos X"),-1,.11*H,Hueso);
        if(N==73&&U>=.342&&U<.58)
            E.Rotulo(Rayo(-100.),TEXT("Rayo de ejemplo"),-1,.09*H,Haz);
        if(N==73&&U>=.58)
            E.Rotulo(Rayo(-15.087),TEXT("Espalda"),-1,.135*H,Pulmon);
        E.Rotulo(FVector(-22.78,17.5,45.5),TEXT("Detector"),1,.105*H,Aire);
    }

    // Resaltar un tramo de la superficie del corte. Las coordenadas de la
    // proyección se calculan antes del pequeño relieve del trazo en pantalla.
    static void Contorno(FAstraDibujo& E,const FDatosRx& D,ETrazo T,double U,
                         double R,uint32 Color,double Peso=1.,const FVector* Despl=nullptr){
        if(U<.001)return;
        const int32 K=FMath::Clamp(int32(FMath::CeilToInt(U*48.)),2,48);
        TArray<FVector> P;
        P.Reserve(K+1);
        for(int J=0;J<=K;J++){
            const double F=.024+.954*U*J/K;
            const FVector V=D.Punto(T,F,Peso,YPlano);
            P.Add(Despl?PA(V,*Despl)+FVector(0.,.058,0.):V+FVector(0.,.062,0.));
        }
        E.Tubo(P,R,Color,6);
        if(U<.996)Bola(E,P.Last(),R*2.65,Color);
    }

    static void AtlasPA(FAstraDibujo& E,const FDatosRx& D,double U,
                        FVector& C,double& H,double& G,double& A){
        const double Cerca=S(U,.0,.19),Vuelta=S(U,.235,.55);
        const double Abrir=S(U,.245,.425),Par=S(U,.385,.56);
        C=FVector(17.9*Vuelta,-3.+4.5*Cerca,50.8-5.3*Cerca-.45*Vuelta);
        H=81.-27.5*Cerca+.5*Vuelta;G=7.-97.*Vuelta;A=1.5*(1.-Vuelta);
        const bool PerfilAbierto=U<.245,Frontal=U>=.775,Revelada=U>=.33;
        D.Poner(E,Posterior);D.Poner(E,Hepatico);
        if(!Frontal)D.Poner(E,Anterior);
        if(PerfilAbierto){
            D.Poner(E,Perfil);
        }else{
            D.Poner(E,CostadoPosterior);D.Poner(E,CostadoHepatico);
            if(!Frontal)D.Poner(E,CostadoAnterior);
            else {D.Poner(E,Seccion);D.Poner(E,SeccionHepatica);}
        }
        // La cara sensible está en Y=14 mientras se traza el rayo.
        // Solo después se separa su representación para leerla de frente.
        const FVector Despl(39.*Abrir,-12.*Par,0.);
        const FVector CentroPlano=FVector(0.,14.,ZCentral)+Despl;
        const double Invertir=S(U,.245,.33);
        E.Caja(CentroPlano+FVector(0.,.48-.99*Invertir,0.),FVector(18.48,.48,22.),0x517281);
        if(!Revelada){
            E.Caja(CentroPlano+FVector(0.,-.03-.99*Invertir,0.),FVector(18.,.029,21.5),0x234755);
        }else{
            D.Poner(E,Proyeccion,Despl);
        }
        // Sección sagital oblicua que contiene de verdad el rayo escogido.
        // La recta entra por atrás en dos lóbulos y luego en la 4.ª costilla.
        // Los hitos salen de la intersección con los triángulos del atlas.
        const FVector BordeCostilla=Rayo(4.69384895);
        if(PerfilAbierto){
            E.Tubo({Rayo(-144.82),Rayo(14.)},H*.00245,Haz,10);
            Flecha(E,-27.,H*.024);
            Flecha(E,-10.2,1.15);
            Bola(E,Rayo(-22.+36.*S(U,.0,.23)),.242,0xFFF5BA);
            Bola(E,Rayo(14.),.324,Haz);
            E.Rotulo(Rayo(-4.),TEXT("Pulmón derecho"),-1,5.,Pulmon);
            E.Rotulo(BordeCostilla,TEXT("Costilla"),1,5.,Hueso);
        }else if(!Frontal){
            // El punto del campo pulmonar procede del mismo haz divergente.
            const bool PulmonEnFoco=U>=.568;
            const FVector P=PulmonEnFoco?FVector(-5.936551,3.615733,52.042181):BordeCostilla;
            const FVector Q=PA(P,Despl);
            const uint32 Color=PulmonEnFoco?Aire:Hueso;
            Bola(E,P,.242,Color);
            E.Rotulo(P,PulmonEnFoco?TEXT("Pulmón derecho"):TEXT("Costilla"),-1,4.2,Color);
            if(Revelada){
                Circulo(E,Q,.73,Color);
                E.Rotulo(Q,PulmonEnFoco?TEXT("Campo pulmonar"):TEXT("Mismo punto"),1,4.2,Color);
            }
        }else{
            const double Seguir=S(U,.775,.987);
            Contorno(E,D,Derecha,Seguir,.102,Musculo,.80);
            Contorno(E,D,Derecha,Seguir,.102,Musculo,.80,&Despl);
            const FVector P=D.Punto(Derecha,.565,.75,YPlano);
            E.Rotulo(P,TEXT("Diafragma"),-1,-4.2,Musculo);
            E.Rotulo(PA(P,Despl),TEXT("Borde proyectado"),1,-4.2,Musculo);
        }
    }

    // Dos ejemplos espaciales independientes. No hay registro geométrico
    // entre el atlas y las radiografías de otras personas. Ninguna figura
    // convierte la zona oscura en una composición química o en un diagnóstico.
    static void Lectura(FAstraDibujo& E,const FDatosRx& D,int N,double U,
                        FVector& C,double& H,double& G,double& A){
        G=-90.;A=0.;
        D.Poner(E,Posterior);D.Poner(E,CostadoPosterior);D.Poner(E,Seccion);
        const FVector BaseD(-8.05,YPlano,45.08);
        const FVector BaseI(7.65,YPlano,42.42);
        if(N==75||N==76){
            D.Poner(E,Hepatico);D.Poner(E,CostadoHepatico);D.Poner(E,SeccionHepatica);
            D.Poner(E,Burbuja);
        }else D.Poner(E,EjemploLibre);
        if(N==75){
            const double L=S(U,.207,.728);
            C=FVector(-5.85*L,YPlano,41.85-1.4*L);
            H=30.8-13.2*L;
            E.Rotulo(BaseD,TEXT("Pulmón derecho"),-1,.096*H,Pulmon);
            if(U<.255){
                E.Rotulo(FVector(8.,YPlano,46.6),TEXT("Pulmón izquierdo"),1,.096*H,Pulmon);
            }else{
                E.Rotulo(D.Punto(Derecha,.68,.5,YPlano+.014),TEXT("Diafragma"),1,.088*H,Musculo);
                Contorno(E,D,Derecha,S(U,.393,.879),.059,Musculo,.92);
            }
            if(U>=.595)E.Rotulo(FVector(-7.1,YPlano,35.9),TEXT("Hígado"),-1,-.045*H,Higado);
        }else if(N==76){
            const double Salir=S(U,0.,.205),Entrar=S(U,.205,.56);
            C=FVector(-5.85+5.85*Salir+5.26*Entrar,YPlano,40.45-.55*Salir-2.62*Entrar);
            H=17.6+9.5*Salir-11.3*Entrar;
            if(U<.17)
                E.Rotulo(D.Punto(Derecha,.52,.5,YPlano+.014),TEXT("Cúpula derecha"),-1,.093*H,Musculo);
            else E.Rotulo(BaseI,TEXT("Pulmón izquierdo"),1,.048*H,Pulmon);
            if(U>=.199){
                E.Rotulo(D.Punto(Izquierda,.252,.5,YPlano+.014),TEXT("Cúpula izquierda"),-1,.105*H,Musculo);
                Contorno(E,D,Izquierda,S(U,.188,.424),.057,Musculo,.91);
            }
            if(U>=.387){
                E.Rotulo(FVector(4.65,YPlano+.004,32.48),TEXT("Estómago"),-1,-.053*H,Tejido);
                Contorno(E,D,GasGastrico,S(U,.438,.86),.042,Aire,.98);
            }
            if(U>=.492)E.Rotulo(D.Punto(GasGastrico,.55,.47,YPlano+.028),TEXT("Gas gástrico"),1,-.066*H,Aire);
        }else{
            if(N==77){
                // Reencuadre inequívoco al cambiar de placa, sin interpolar
                // la burbuja digestiva hasta el lado contrario del abdomen.
                const double L=S(U,.092,.635);
                C=FVector(-5.9*L,YPlano,41.95-1.50*L);
                H=30.8-14.2*L;
            }else{
                const double L=S(U,.0,.25),R=S(U,.615,.985);
                C=FVector(-5.9-.55*L+2.15*R,YPlano,40.45-.24*L+.36*R);
                H=16.6-3.95*L+9.75*R;
            }
            if(N==77&&U<.485)
                E.Rotulo(BaseD,TEXT("Pulmón derecho"),-1,.062*H,Pulmon);
            if(N==78||U>=.296){
                E.Rotulo(D.Punto(Derecha,.342,.5,YPlano+.014),TEXT("Diafragma"),-1,.12*H,Musculo);
            }
            if(N==78||U>=.502){
                E.Rotulo(FVector(-7.53,YPlano,36.47),TEXT("Hígado"),-1,-.055*H,Higado);
            }
            if(N==78||U>=.617){
                const bool Descrito=N==78&&U>.259;
                E.Rotulo(D.Punto(GasExterno,.615,.49,YPlano+.026),
                         Descrito?TEXT("Gas libre"):TEXT("Media luna"),1,-.089*H,Aire);
            }
            if(N==78)Contorno(E,D,GasExterno,S(U,.001,.362),.039,Aire,.94);
        }
    }
}
void Construir(FAstraDibujo& e,int n,double u,double t,FVector& centro,
               double& alto,double& giro,double& eleva){
    using namespace InternaRx;
    (void)t; // El avance de la frase permite pausar y volver al mismo punto.
    if(n<72||n>78)return;
    static const FDatosRx Datos;
    if(!Datos.Listo){
        centro=FVector::ZeroVector;alto=60.;giro=-90.;eleva=0.;
        return;
    }
    e.Capa=0;
    u=FMath::Clamp(u,0.,1.);
    if(n<74)SalaPA(e,Datos,n,u,centro,alto,giro,eleva);
    else if(n==74)AtlasPA(e,Datos,u,centro,alto,giro,eleva);
    else Lectura(e,Datos,n,u,centro,alto,giro,eleva);
}
}
