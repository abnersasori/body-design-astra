#include "AstraAtlas.h"

// Corte docente del espacio intercostal. Exterior arriba, cavidad torácica abajo.
// Las separaciones, el color y los calibres solo permiten reconocer las estructuras.
// La geometría no calcula ni recomienda una trayectoria de acceso.
void AstraCortePared(FAstraDibujo& E)
{
    using V=FVector;
    const double Q=E.Frase+E.Fase;
    const double Entra=FMath::SmoothStep(3.,3.43,Q);
    const double PlanoVascular=FMath::SmoothStep(4.8,5.21,Q)*(1.-FMath::SmoothStep(5.76,6.2,Q));
    const double Pleura=FMath::SmoothStep(5.82,6.23,Q);
    const double Angulo=FMath::Sin(E.T*.17);
    constexpr uint32 Piel=0xD99272, Tejido=0xD79C54, Hueso=0xE6D5AF, Claro=0xEDDAB6;
    constexpr uint32 Fibra[]={0xBE5C4D,0xAA493F,0x903B39};
    auto Bloque=[&](V Centro,V Radio,uint32 Color){E.Caja(Centro,Radio,Color);};
    auto Hilo=[&](V Ini,V Fin,double R,uint32 C){E.Tubo({Ini,Fin},R,C,10);};
    // Piel y lobulillos del tejido subcutáneo.
    const double Alt=4.1+.72*Entra;
    Bloque(V(0,0,Alt),V(7.,2.32,.23),Piel);
    Bloque(V(0,0,Alt+.245),V(7.,2.32,.043),0xEBB799);
    Bloque(V(0,-.1,3.41),V(6.99,2.09,.51),Tejido);
    for(int32 J=0;J<2;++J)for(int32 K=0;K<31;++K){
        double X=(K-15.)*.44+.11*J;
        E.Bola(V(X,2.016,3.19+.441*J+.037*FMath::Sin(3.2*K)),V(.253,.214,.241),K%3==1?0xE3A24C:0xF3BC5C,
               FRotator(9.*FMath::Sin(K*4.1),0,0),11);
    }
    // Dos cortes costales. La región central es esponjosa.
    for(int32 L:{-1,1}){
        const double X=L*5.86;
        E.Bola(V(X,0,.64),V(1.32,2.57,2.06),Hueso,FRotator(L*7.,0,0),28);
        E.Bola(V(X,2.37,.64),V(1.16,.29,1.79),Claro,FRotator(L*7.,0,0),26);
        E.Bola(V(X,2.55,.64),V(.84,.19,1.42),0xB98062,FRotator(L*7.,0,0),24);
        for(int32 S=0;S<13;S++){
            double A=S*2.4,R=FMath::Sqrt(S/13.);
            E.Bola(V(X+.64*R*FMath::Sin(A),2.71,.64+1.21*R*FMath::Cos(A)),V(.09,.038,.13),0xE6B996,FRotator(S*37.,0,0),9);
        }
    }
    // Los fascículos muestran la orientación relativa de los tres planos.
    const double Z[3]={2.19,1.22,-1.14};
    for(int32 J=0;J<3;J++){
        const double Sentido=J==0?-1.:1.;
        Bloque(V(0,0,Z[J]),V(4.98,1.94,.278),Fibra[J]);
        for(int32 K=0;K<26;++K){
            double X=(K-12.5)*.363;
            Hilo(V(X-.282*Sentido,2.,Z[J]-.23),V(X+.282*Sentido,2.,Z[J]+.23),.098,Fibra[J]);
            Hilo(V(X-.282*Sentido,2.068,Z[J]-.23),V(X+.282*Sentido,2.068,Z[J]+.23),.033,J?0xD47764:0xE39073);
        }
    }
    // Vena, arteria y nervio. El sentido real y la profundidad varían por trayecto.
    const double Kx=-3.98;
    constexpr uint32 Teinte[]={0x5F8BCD,0xDB453D,0xEAB74F};
    for(int32 J=0;J<3;J++){
        const double X=Kx+.21*J,Zj=.57-.57*J;
        const double R=J==0?.274:(J==1?.229+.022*FMath::Sin(E.Flujo.Latido*UE_DOUBLE_PI*2.):.175);
        Hilo(V(X,-2.64,Zj),V(X,2.71,Zj),R,Teinte[J]);
        E.Bola(V(X,2.71,Zj),V(R,.092,R),Teinte[J],FRotator::ZeroRotator,18);
        if(J!=2)E.Bola(V(X,2.788,Zj),V(R*.65,.033,R*.65),J?0x8F2A2E:0x2F4C80,FRotator::ZeroRotator,18);
        else for(int32 K=0;K<4;K++){
            const double A=K*UE_DOUBLE_PI*.5;
            E.Bola(V(X+.09*FMath::Cos(A),2.799,Zj+.09*FMath::Sin(A)),V(.049,.037,.049),0xFFF1AC,FRotator::ZeroRotator,9);
        }
    }
    // Las pleuras se separan visualmente para mostrar el líquido. No es escala anatómica.
    const double U=.64*FMath::Sin(E.T*1.05);
    Bloque(V(0,0,-1.82),V(7.09,2.14,.104),0xE4CCA0);
    Bloque(V(0,0,-2.13),V(7.09,2.16,.088),0xA1E2DC);
    E.Capa=1;Bloque(V(0,0,-2.41),V(7.09,2.15,.16),0x4FC5DD);E.Capa=0;
    Bloque(V(U,0,-2.72),V(7.78,2.19,.095),0xF0B8AD);
    Bloque(V(U,0,-3.92),V(7.77,2.07,1.10),0xB45A5E);
    for(int32 J=0;J<19;J++)for(int32 K=0;K<3;K++){
        const double X=U+(J-9)*.79+.13*(K%2);
        E.Bola(V(X,2.1,-3.26-K*.68+.076*FMath::Cos(J+K*.6)),V(.53,.235,.412),
               (K+J)%3?0xBB6265:0xCE7775,FRotator::ZeroRotator,12);
    }
    if(E.Frase==3){
        E.Rotulo(V(-2,2.2,Alt),TEXT("Piel"),-1,5.4,0xEDBB97);
        E.Rotulo(V(2.5,2.12,3.32),TEXT("Tejido subcutáneo"),1,4.1,0xF1C378);
        E.Rotulo(V(-5.82,2.71,.65),TEXT("Costilla"),-1,-.21,Claro);
        E.Rotulo(V(2.35,2.23,-3.96),TEXT("Pulmón"),1,-4.,0xFFADAB);
    }else if(E.Frase==4){
        E.Rotulo(V(-2.,2.12,2.2),TEXT("Intercostal externo"),-1,4.6);
        E.Rotulo(V(2.,2.12,1.2),TEXT("Intercostal interno"),1,3.3);
        E.Rotulo(V(-1.6,2.12,-1.14),TEXT("Intercostal íntimo"),-1,-3.7);
        E.Rotulo(V(5.86,2.71,.64),TEXT("Costilla"),1,-2.63,Claro);
    }else if(E.Frase==5){
        E.Rotulo(V(Kx,2.81,.57),TEXT("Vena intercostal"),-1,4.2,0x8EC2F2);
        E.Rotulo(V(Kx+.21,2.81,0),TEXT("Arteria intercostal"),1,1.36,0xFE9284);
        E.Rotulo(V(Kx+.42,2.81,-.57),TEXT("Nervio intercostal"),-1,-3.7,0xF6CB66);
    }else{
        E.Rotulo(V(-2.67,2.,-2.13),TEXT("Pleura parietal"),-1,2.41,0xA1E2DC);
        E.Rotulo(V(U+2.37,2.15,-2.72),TEXT("Pleura visceral"),1,-.43,0xF0B8AD);
        E.Rotulo(V(U-.82,2.3,-4.22),TEXT("Pulmón"),-1,-3.81,0xFF9286);
        if(E.Frase==7)E.Rotulo(V(.91,2.,-2.4),TEXT("Película de líquido"),1,4.,0x72D4ED);
    }
    E.Dato(TEXT("Vista"),TEXT("Corte esquemático"));
    E.Dato(TEXT("Exterior"),TEXT("Arriba"));E.Dato(TEXT("Separación entre capas"),TEXT("Ampliada"));
    E.Camara(V(-3.72*PlanoVascular,0.,-.08-2.72*Pleura),42.-21.5*PlanoVascular-15.*Pleura,
             -83.+4.*Angulo,7.5-4.2*Pleura-3.*PlanoVascular);
}

