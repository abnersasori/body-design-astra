#include "AstraProteinas.h"

// Los esquemas no se superponen a los cristales. Las trayectorias son didácticas
// y conservan las tres hebras en la desnaturalización y los fragmentos en la hidrólisis.
namespace AstraDespliegue {
static double Ciclo(double T){return T-FMath::FloorToDouble(T);}
static constexpr uint32 Cinta[]={0x60D9CB,0xF5AF66,0x8FB3FF};
static void Triple(FAstraProteinas& D,FAstraDibujo& E){
    const double r=D.Grado>=0.?D.Grado:(D.Frase==21?FMath::SmoothStep(.05,.94,D.Fase):D.Frase==22?.93:1.);
    D.Vista={FVector::ZeroVector,FVector(-1.,.1,.15),FVector::UpVector,7.25};
    for(int k=0;k<3;++k){
        TArray<FVector> V;
        const double s=(k*2.-1.)*UE_DOUBLE_PI/3.;
        for(int i=0;i<=176;++i){
            const double t=i/176.,y=22.*(t-.5);
            const double u=FMath::SmoothStep(0.,.48,1.5*r-(1.-t));
            const double a=s+6.7*UE_DOUBLE_PI*t*(1.-.87*u);
            const double z=.96*FMath::Sin(a),x=.96*FMath::Cos(a);
            const double z2=3.35*(k-1)+.81*FMath::Cos(14.*t+s)+.56*FMath::Sin(26.*t-3.*s+D.T*.62);
            const double x2=1.38*FMath::Cos(18.*t-2.*s+D.T*.5)+.7*FMath::Sin(31.*t+s);
            const FVector P(FMath::Lerp(x,x2,u),y+.36*u*FMath::Sin(a),FMath::Lerp(z,z2,u));
            V.Add(P);
            if(i%4==0)E.Bola(P,FVector(.366),Cinta[k],FRotator::ZeroRotator,10);
        }
        E.Tubo(V,.273,Cinta[k],12);
        D.Notas.Add({V[158-k*12],FString::Printf(TEXT("Cadena %d"),k+1),Cinta[k],1});
        if(k==0)D.Notas.Add({V[22],r<.53?TEXT("Orden helicoidal"):TEXT("Hebras continuas"),0xD1F5DD,-1});
    }
}
static void Digestiva(FAstraProteinas& D,FAstraDibujo& E){
    D.Vista={FVector::ZeroVector,FVector(-1.,.075,.1),FVector::UpVector,7.75};
    const double u=D.Grado>=0.?D.Grado:D.Frase==6?0.:D.Frase==7?.19*D.Fase:D.Frase==8?.19+.81*FMath::SmoothStep(0.,.86,D.Fase):1.;
    const double h=D.Frase==9?FMath::SmoothStep(.26,.79,D.Fase):D.Frase>=10?1.:0.;
    TArray<FVector> V;
    TArray<uint32> Col;
    for(int n=0;n<49;++n){
        const double t=n/48.;
        const double a=4.*UE_DOUBLE_PI*t,b=14.*UE_DOUBLE_PI*t;
        FVector Fold(1.53*FMath::Sin(b)+.75*FMath::Sin(a),(3.5+1.34*FMath::Cos(b))*FMath::Cos(a),2.54*FMath::Sin(a)+2.2*FMath::Sin(b));
        const double Ondas=2.*FMath::Sin(t*10.+.32*D.T);
        const double lado=n>=23?1.:-1.;
        FVector Linea(1.*FMath::Cos(b*.65),20.*(t-.5),Ondas+1.23*FMath::Sin(b*.86));
        FVector Q=FMath::Lerp(Fold,Linea,u)+FVector(0.,1.62,1.05)*h*lado;
        V.Add(Q);Col.Add(n==5||n==15?0x74B2FD:n==29||n==39?(D.Frase>=7&&D.Fase>.29||D.Frase>=8?0xF1BE88:0xFD807A):0x67D4C1);
    }
    for(int k=0;k<49;++k){
        E.Bola(V[k],FVector(.425),Col[k],FRotator::ZeroRotator,12);
        if(k>0&&(k!=23||h<.12))E.Tubo({V[k-1],V[k]},.206,0x85D5C0,9);
    }
    if(D.Frase<9){
        const bool A=D.Frase>7||(D.Frase==7&&D.Fase>.29);
        for(int j=0;j<2;++j){
            int i=5+j*10;
            if(!A){
                for(int n=0;n<8;++n)E.Tubo({FMath::Lerp(V[i],V[i+24],n*.125),FMath::Lerp(V[i],V[i+24],n*.125+.064)},.067,0xF8C57F,6);
            }
            E.Bola(V[i]+FVector(-.42,0,.08),FVector(.36),0x78AAFA,FRotator::ZeroRotator,12);
            if(A)E.Bola(V[i+24]+FVector(-.28,.14,.38),FVector(.19),0xF9FCF6,FRotator::ZeroRotator,12);
        }
        D.Notas.Add({V[5],TEXT("Grupo positivo"),0x99C9FF,-1});
        D.Notas.Add({V[29],A?TEXT("Grupo protonado"):TEXT("Grupo negativo"),A?0xF0C18Au:0xFF8F70u,1});
    }else{
        FVector Corte=(V[22]+V[23])*.5;
        if(D.Frase==9){
            const double g=FMath::SmoothStep(0.,.28,D.Fase)-FMath::SmoothStep(.77,1.,D.Fase);
            FVector Centro=Corte+FVector(.84,0.,7.-g*5.8);
            for(int i=0;i<13;++i){
                double p=.22+2.67*i/12.;
                E.Bola(Centro+FVector(.4*FMath::Sin(i*3.),2.6*FMath::Cos(p),1.76*FMath::Sin(p)-.5),FVector(1.12,1.04,1.15),i%2?0xCB9367:0xF1B273,FRotator::ZeroRotator,13);
            }
            D.Notas.Add({Centro+FVector(0.,1.8,1.),TEXT("Pepsina"),0xF9CE84,-1});
        }
        if(h>.6){
            D.Notas.Add({V[5],TEXT("Fragmento 1"),0x87E8D7,-1});
            D.Notas.Add({V[39],TEXT("Fragmento 2"),0x87E8D7,1});
        }else D.Notas.Add({Corte,TEXT("Enlace peptídico"),0xFFE0AC,1});
    }
}

static void Bomba(FAstraProteinas& D,FAstraDibujo& E){
    D.Vista={FVector::ZeroVector,FVector(-1.,.04,.23),FVector::UpVector,D.Frase<2?8.9:7.4};
    for(int i=-21;i<=21;++i){
        const double y=i*.54;
        if(FMath::Abs(y+2.5)<2.12||FMath::Abs(y-5.7)<1.)continue;
        for(int j=0;j<7;++j){
            const double x=(j-3)*.58;
            for(int s:{-1,1}){
                FVector q(x,y,s*.98+.09*FMath::Sin(.69*y));
                E.Bola(q,FVector(.284),s>0?0xAB786F:0x975F6C,FRotator::ZeroRotator,7);
                for(int m:{-1,1}){
                    const FVector v=q+FVector(0,m*.12,0.);
                    E.Tubo({v,v+FVector(.09,-.04,-s*.34),v+FVector(.02,.05,-s*.83)},.089,0xD1A07E,6);
                }
            }
        }
    }
    const bool Inhibida=D.PasoActual().Id==TEXT("comparar");
    const double ciclo=Inhibida?.72:Ciclo(D.T*.215);
    for(int i=0;i<10;++i){
        double a=UE_DOUBLE_TWO_PI*i/10.;
        const double sign=i>=5?-1.:1.;
        const double abierta=.4*FMath::Sin(ciclo*UE_DOUBLE_TWO_PI);
        FVector V(1.52*FMath::Cos(a),-2.5+1.56*FMath::Sin(a),0.);
        FVector H(0.,sign*abierta,1.9);
        E.Tubo({V-H,V,V+H},.54,i<5?0x4EB8AE:0x78B9C0,9);
        E.Bola(V-H,FVector(.57),0x4EB8AE,FRotator::ZeroRotator,9);
        E.Bola(V+H,FVector(.54),0x73D1BC,FRotator::ZeroRotator,9);
    }
    E.Bola({.8,-4.2,-2.57},{1.45,1.45,1.27},0x57B5A5);
    E.Bola({1.05,-1.49,-3.},{1.28,1.35,1.55},0x5595BC);
    for(double s:{-1.,1.}){
        FVector q(0.,5.75+s*.97,0.);
        E.Bola(q,{1.08,.74,1.67},0x9A8FCD);
    }
    const FVector H(0.,-2.72,-4.6+9.85*FMath::Min(1.,ciclo*1.86));
    const FVector K(0.,-2.22,4.6-9.51*FMath::Max(0.,ciclo*2.-1.));
    const FVector Cl(0.,5.75,-5.55+10.8*Ciclo(D.T*.22+.36));
    if(Inhibida){
        E.Bola({0.,-2.43,1.56},{.78,.7,.59},0xFFCC68);
        E.Bola({-.32,-2.18,1.86},FVector(.49),0xFFCC68);
    }else{
        E.Bola(H,FVector(.32),0xFF8B63);E.Bola(K,FVector(.42),0x96C6FD);E.Bola(Cl,FVector(.35),0xCBBAFF);
    }
    for(int n=0;n<15;++n){
        FVector Q(.9*FMath::Cos(n*2.),10.2*FMath::Sin(n+1.6),3.25+.83*(1.+FMath::Sin(n*2.+D.T*.41))+.82*FMath::Sin(n*.36));
        E.Bola(Q,FVector(.178),n%2?0xFF855D:0xC8B1FE,FRotator::ZeroRotator,8);
    }
    if(Inhibida){
        D.Notas.Add({FVector(0.,-2.43,1.65),TEXT("Inhibidor"),0xFFCC68,-1});
        D.Notas.Add({FVector(0.,-2.,-1.56),TEXT("Bomba inhibida"),0x7DEAD7,-1});
        D.Notas.Add({FVector(0.,5.,4.),TEXT("Ácido ya secretado"),0xFFA187,1});
    }else if(D.Frase<2||D.PasoActual().Id==TEXT("retorno")){
        D.Notas.Add({FVector(0.,-7.,4.7),TEXT("Luz gástrica"),0xFFA187,-1});
        D.Notas.Add({FVector(0.,-7.,-3.7),TEXT("Célula parietal"),0x8AE4D4,-1});
        D.Notas.Add({FVector(0.,7.,.99),TEXT("Membrana"),0xEFBBAE,1});
        D.Notas.Add({FVector(0.,-1.,-1.56),TEXT("Bomba de protones"),0x7DEAD7,1});
    }else{
        D.Notas.Add({H,TEXT("Protón  H+"),0xFF9873,-1});
        D.Notas.Add({K,TEXT("Potasio  K+"),0xA8CBFF,-1});
        D.Notas.Add({Cl,TEXT("Cloruro  Cl−"),0xCCBAFF,1});
        D.Notas.Add({FVector(0.,-1.5,-3.),TEXT("Energía del ATP"),0x80D7F1,1});
    }
}
static void Reflujo(FAstraProteinas& D,FAstraDibujo& E){
    D.Vista={FVector::ZeroVector,FVector(-1.,-.12,.1),FVector::UpVector,11.8};
    // Silueta de referencia de la unión gastroesofágica y la luz.
    const FVector O(0.,-2.,1.);
    TArray<FVector> puntos;
    for(int n=0;n<=30;++n){
        double u=n/30.;
        puntos.Add(O+FVector(.15*FMath::Cos(u*4.),-.61*FMath::Sin(u*3.),9.*u));
    }
    E.Capa=1;E.Tubo(puntos,1.22,0xE08C77,20);
    E.Bola({0.,2.8,-1.7},{3.4,5.25,5.98},0xC75559,FRotator(0.,0.,-36.),28);
    E.Bola({0.,4.35,1.17},{3.26,3.34,3.42},0xB14757,FRotator::ZeroRotator,18);
    E.Capa=0;
    E.Bola({0.,2.5,-3.52},{2.93,4.81,2.67},0x8E433F,FRotator(0.,0.,-21.),24);
    TArray<FVector> S;
    for(int i=0;i<=32;++i){
        double a=2.*UE_DOUBLE_PI*i/32.;
        S.Add(O+FVector(1.62*FMath::Cos(a),1.62*FMath::Sin(a),.18*FMath::Cos(a)));
    }
    E.Tubo(S,.31,0xEEA27A,10);
    bool Cambio=D.Frase>=22;
    for(int n=0;n<86;++n){
        const double u=Ciclo(D.T*.142+n*.0118);
        double z=14.*u-4.;
        double y=z<0.?2.-4.1*FMath::SmoothStep(-4.,0.,z):-2.-.61*FMath::Sin(z*.31);
        const FVector q(.72*FMath::Cos(n*3.1),y+.65*FMath::Sin(n*.96),z);
        E.Bola(q,FVector(.18),Cambio?0xDDCF98:0xFB785A,FRotator::ZeroRotator,7);
    }
    D.Notas.Add({O+FVector(0.,0.,6.6),TEXT("Esófago"),0xF8CCB7,-1});
    D.Notas.Add({O,TEXT("Barrera antirreflujo"),0xFFBB8D,-1});
    D.Notas.Add({FVector(0.,4.6,-1.95),TEXT("Estómago"),0xFF9E89,1});
    D.Notas.Add({O+FVector(0.,-.31,3.6),Cambio?TEXT("Menos ácido"):TEXT("Reflujo"),Cambio?0xF6E6AEu:0xFF9874u,1});
}
}
void FAstraProteinas::DibujarEsquema(FAstraAtlas& A){
    using namespace AstraDespliegue;
    const auto& K=PasoActual().Id;
    if(K==TEXT("termico"))Triple(*this,A.E);
    else if(K==TEXT("alimento"))Digestiva(*this,A.E);
    else if(K==TEXT("pared")||K==TEXT("retorno")||K==TEXT("comparar")){
        Bomba(*this,A.E);
        if(K==TEXT("retorno")){
            Vista.Centro.Z=2.6*FMath::SmoothStep(.1,.95,Fase);
            Vista.R=8.9-1.35*FMath::SmoothStep(.1,.95,Fase);
        }
    }else if(MedirReflujo())ReaccionYMedida(A.E);
    else if(K==TEXT("reflujo"))Reflujo(*this,A.E);
}