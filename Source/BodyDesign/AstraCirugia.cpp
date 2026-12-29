#include "AstraAtlas.h"
namespace AstraCirugia{
using V=FVector;
static TArray<V> Curva(V A,V B,V C,int N=20){
    TArray<V> P;for(int j=0;j<=N;j++){double U=double(j)/N;P.Add(A*(1-U)*(1-U)+B*2.*U*(1-U)+C*U*U);}return P;
}
static void Pared(FAstraDibujo& E,double Apertura,double Separacion){
    // Parche tangente a la cara lateral del hemitórax derecho. Las capas son diagramáticas.
    // El centro sigue el 5.o espacio de s0667. Las costillas 5 y 6 se conservan en sus coordenadas.
    for(int32 k=0;k<4;k++){
        const uint32 Colores[]={0xD5A69A,0x984943,0xE3B465,0xD09174};
        for(int s:{-1,1}){
            TArray<V> P; TArray<int32> F;
            const int32 Nx=39,Ny=9;
            for(int i=0;i<=Nx;i++)for(int j=0;j<=Ny;j++){
                double U=-1.+2.*i/Nx, T=double(j)/Ny;
                double A=Apertura*(.85-k*.08)*FMath::Sqrt(FMath::Max(0.,1.-U*U*4.3));
                double Y=3.95*U,Z=(A+(2.7-A)*T)*s;
                double X=-.1-.16*k+U*U*.42+Z*Z*.028-k*Separacion*.57;
                P.Add(V(X,.73*Y+.68*Z,-.68*Y+.73*Z));
                if(i&&j){
                    int32 n=P.Num()-1,m=n-Ny-1;
                    if(s<0)F.Append({m-1,n-1,n,m-1,n,m});
                    else F.Append({m-1,n,n-1,m-1,m,n});
                }
            }
            E.Malla(P,F,Colores[k]);
            TArray<V> L;for(int i=0;i<=Nx;i++)L.Add(P[i*(Ny+1)]);
            E.Tubo(L,k==3?.048:.068,k==3?0xA95348:Colores[k],8);
        }
    }
}
static void Hilio(FAstraDibujo& E){
    const double U=E.Frase+E.Fase;const bool Fuera=U>=5.,BronquioCerrado=U>5.42;
    V AnclaLobar(0.),AnclaIntermedia(0.);
    for(int Tipo=0;Tipo<3;Tipo++){
        double X=(Tipo-1.)*4.65;
        uint32 C=Tipo==0?0xCC353B:Tipo==1?0x6851AD:0xDBAA8C;
        double R=Tipo==2?.60:.49;
        auto Tronco=Curva(V(X,0,5.25),V(X+.35,-.4,.3),V(X-.2,0,-4.1));
        auto Superior=Curva(Tronco[5],V(X-1.5,.2,3.05),V(X-2.26,.65,4.41));
        auto Medio=Curva(Tronco[11],V(X+1.3,0,-.58),V(X+1.87,.1,-1.63));
        auto Inferior=Curva(Tronco[17],V(X-1.27,0,-3.22),V(X-1.7,0,-4.68));
        bool Act=(Tipo==0&&(E.Frase==1||E.Frase==2))||(Tipo==1&&E.Frase==3)||(Tipo==2&&E.Frase==4);
        E.Capa=(Act||E.Frase==0||E.Frase>=5)?0:1;
        // La rama media conserva continuidad con la vena superior. Las ramas
        // parten de la línea central para que la proyección oblicua conserve las uniones.
        if(Tipo==0){Tronco.SetNum(12);Inferior.Reset();}
        if(Tipo==2){AnclaLobar=Superior[BronquioCerrado?4:11];AnclaIntermedia=Tronco[8];}
        E.Tubo(Tronco,R,C,22);E.Tubo(Medio,R*.71,C,18);if(Inferior.Num())E.Tubo(Inferior,R*.67,C,18);
        if(Tipo==0)E.Bola(Tronco.Last(),V(R*.988),C,FRotator::ZeroRotator,20);
        if(Fuera&&U>5.+.21*Tipo){
            Superior.SetNum(7);E.Tubo(Superior,R*.78,0x965D58,22);
            E.Bola(Superior.Last(),V(.125,.46,.4),0xF3C491,FRotator(28,0,0));
        }else E.Tubo(Superior,R*.78,C,22);
        if(Tipo==2){
            for(int j=1;j<20;j+=2){
                TArray<V> Arco;for(int a=0;a<24;a++)Arco.Add(Tronco[j]+V(.62*FMath::Cos(a*.26),.62*FMath::Sin(a*.26),0));
                E.Tubo(Arco,.066,0xF3CEAB,7);
            }
        }else{
            for(int j=0;j<6;j++){
                int m=int(FMath::Fmod(E.T*(Tipo==0?-4.:4.)+6000.+j*Tronco.Num()/6.,double(Tronco.Num())));
                E.Bola(Tronco[m]+V(0,.48,0),V(.13),Tipo?0xA9A0EE:0xFF9483);
            }
        }
        E.Capa=0;
    }
    E.Rotulo(V(-4.62,0,2),TEXT("Retorno venoso"),-1,5.27,0xFF9882);
    E.Rotulo(V(.1,0,.45),TEXT("Arteria pulmonar"),-1,-4.9,0xC6B3FF);
    E.Rotulo(AnclaLobar,BronquioCerrado?TEXT("Muñón bronquial"):TEXT("Bronquio lobar superior"),1,5.3,0xE8C8A1);
    E.Rotulo(AnclaIntermedia,TEXT("Bronquio intermedio"),1,-4.65);
    E.Dato(TEXT("Vista desplegada"),Fuera?TEXT("Ramas conservadas"):TEXT("Antes de la resección"));
    E.Dato(TEXT("Nivel de detalle"),TEXT("Esquema, no es planificación"));
}
}
void AstraCortePared(FAstraDibujo& E);
void FAstraAtlas::Procedimiento(){
    using namespace AstraCirugia;
    const double u=E.Frase+E.Fase-((E.Id==TEXT("p_incision")&&E.Frase>=8)?4.:0.);
    const bool Inc=E.Id==TEXT("p_incision"),Des=E.Id==TEXT("p_reseccion"),Dren=E.Id==TEXT("p_recuperacion");
    if(E.Id==TEXT("p_hilio")){Hilio(E);return;}
    const V Centro=Inc?V(-145.,8.,151.):V(-19.,-.5,166.);
    double L=Inc?.083:.054;
    auto Pos=[&](V P){return (P-Centro)*L;};
    double Ret=Dren?1.:Des?FMath::SmoothStep(.55,2.95,u):0.;
    double Fr=FMath::Clamp(E.Flujo.Volumen/.51,0.,1.);
    double Exp=(Dren?.9:Des?FMath::SmoothStep(3.,5.2,u):0.);
    double Burbuja=(Dren&&E.Frase==2)?1.:0.;
    if(Inc){
        if(E.Frase>=3&&E.Frase<8){AstraCortePared(E);return;}
        for(int j=3;j<=8;++j)TC.Dibujar(E,FString::Printf(TEXT("rib_right_%d"),j),Centro,V(L),j==5?0xE5D3B4:j==6?0xE7CFAE:0);
        E.Capa=1;
        for(auto Key:{TEXT("lung_upper_lobe_right"),TEXT("lung_middle_lobe_right"),TEXT("lung_lower_lobe_right")})
            TC.Dibujar(E,Key,Centro,V(L),0xDB897A,V(1.2*FMath::SmoothStep(4.,5.9,u),0,0));
        E.Capa=0;
        const double Abertura=FMath::SmoothStep(1.0,2.8,u);
        const double Separacion=FMath::SmoothStep(2.99,3.56,u)*(1.-FMath::SmoothStep(3.66,4.23,u));
        Pared(E,Abertura,Separacion);
        if(E.Frase>=4){
            E.Tubo({V(-9.,.18,.12),V(-1.32,.14,.08)},.19,0x7C9CA5,17);
            E.Tubo({V(-1.35,.14,.08),V(-.97,.13,.07)},.24,0x3C5363,16);
            E.Capa=1;
            for(int j=0;j<8;j++){
                double a=j*UE_DOUBLE_PI*.25;
                E.Tubo({V(-.9,.13,.04),V(5.,2.7*FMath::Sin(a),2.7*FMath::Cos(a))},.045,0x93F4DB);
            }
            E.Capa=0;
        }
        E.Rotulo(Pos(V(-135.,10.,169.)),TEXT("Quinta costilla"),1,5.);
        E.Rotulo(Pos(V(-137.,10.,127.)),TEXT("Sexta costilla"),-1,-4.2);
        E.Rotulo(V(-.61,0,0),E.Frase<2?TEXT("Pared torácica"):TEXT("Incisión ilustrativa"),-1,4.6,0xFFC385);
        if(E.Frase>=4)E.Rotulo(V(-2,.14,.05),TEXT("Óptica del toracoscopio"),1,-4.4,0x9BE4F4);
        else if(E.Frase<2)E.Dato(TEXT("Zona estudiada"),TEXT("5.º espacio intercostal"));
        E.Camara(V(0.),49.-13.*FMath::SmoothStep(.25,2.,u),-34.+20.*FMath::SmoothStep(.1,2.2,u)-23.*FMath::SmoothStep(4.,5.,u),8.);
        E.Dato(TEXT("Plano"),TEXT("Pared lateral derecha"));
        E.Dato(TEXT("Referencia ósea"),TEXT("TC   ·   s0667"));return;
    }
    double Separa=!Des&&!Dren&&E.Frase==3?FMath::Sin(E.Fase*UE_DOUBLE_PI):0.;
    if(Ret<.99)TC.Dibujar(E,TEXT("lung_upper_lobe_right"),Centro,V(L),0xD67854,V(-7.*Ret-.88*Separa,3*Ret,4.*Ret+.91*Separa));
    for(auto Key:{TEXT("lung_upper_lobe_left"),TEXT("lung_lower_lobe_left")})TC.Dibujar(E,Key,Centro,V(L));
    for(auto Key:{TEXT("lung_middle_lobe_right"),TEXT("lung_lower_lobe_right")}){
        V S0=V(L,L,L*(1.+.13*Exp+.03*Fr-.09*Burbuja));
        TC.Dibujar(E,Key,Centro,S0,FCString::Strcmp(Key,TEXT("lung_middle_lobe_right"))==0?0xE09263:0xC35757,V(0,0,.94*Exp-.59*Burbuja));
    }
    TC.Dibujar(E,TEXT("trachea"),Centro,V(L),0xE5BE97);
    E.Capa=1;TC.Dibujar(E,TEXT("heart"),Centro,V(L));E.Capa=0;
    if(!Dren&&!Des&&E.Frase==2){
        V Q=Pos(V(-100,57,203));E.Bola(Q,V(.31),0xF2D490);E.Rotulo(Q,TEXT("Marcador hipotético"),-1,5.45,0xFFD695);
    }else if(Ret<.99)E.Rotulo(Pos(V(-72,33,243))+V(-7.*Ret-.88*Separa,3*Ret,4.*Ret+.91*Separa),TEXT("Lóbulo superior derecho"),-1,5,0xFFB278);
    if(Dren){
        auto Tubo=Curva(V(-5.5,0,4.25),V(-8.4,1.42,-6.12),V(-10,1.43,-5.76),32);
        E.Tubo(Tubo,.13,0x7BC7CB,12);
        E.Caja(V(-10,1.4,-5.8),V(.92,.73,1.12),0x466377);
        for(int j=0;j<(Burbuja?10:1);j++){
            int k=int(FMath::Fmod(E.T*6.+j*3.21,32.));E.Bola(Tubo[k]+V(.0,.2,.0),V(.095),0xA9EFEC);
        }
        E.Rotulo(Tubo[1],TEXT("Espacio pleural"),-1,4.6);
        E.Rotulo(Tubo[18],TEXT("Drenaje ilustrativo"),-1,-1.8);
    }
    E.Rotulo(Pos(V(-85.,49.,122.)),TEXT("Lóbulo medio"),-1,-3.61);
    E.Rotulo(Pos(V(-85.,-35.,Ret>.5?197.:99.)),TEXT("Lóbulo inferior"),1,Ret>.5?.75:-3.0);
    E.Rotulo(Pos(V(2.,5.,251.)),TEXT("Tráquea"),1,4.8);
    E.Camara(V(0.,0.,.35),55.5-3.5*E.U,-75.+27.*FMath::Sin(E.U*UE_DOUBLE_PI),6.);
    E.Dato(TEXT("Lado intervenido"),TEXT("Derecho"));
    if(auto* P=TC.Busca(TEXT("lung_upper_lobe_right")))E.Dato(TEXT("Volumen de la máscara"),FString::Printf(TEXT("%.0f ml"),P->Ml));
    E.Dato(TEXT("Conservados a la derecha"),Ret<.99?TEXT("Tres lóbulos"):TEXT("Dos lóbulos"));
}
