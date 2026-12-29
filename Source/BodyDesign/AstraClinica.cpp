#include "AstraBiologia.h"
#include "Algo/Reverse.h"
namespace AstraClinica {
using namespace AstraBio;
static void Virus(FAstraDibujo& E){
    double T=E.T,u=E.Frase+E.Fase;
    const double Inicio=Suave(u,2.,2.7),Act=Suave(u,2.7,4.27);
    for(int i=0;i<18;i++){
        const double X=(i-8.5)*1.2,F=Act*FMath::Clamp(1.-FMath::Abs(X)*.124,0.,1.);
        E.Bola(V(X,0,-2.75+.45*F),V(.675,.985,1.94+.38*F),i%3==1?0xD28381:0xBA706F,FRotator::ZeroRotator,16);
        E.Bola(V(X,.97,-3.26),V(.39,.247,.64),Nucleo,FRotator::ZeroRotator,12);
        for(int j=0;j<7;j++){
            double A=X+(j-3)*.138,H=-1.01+.82*F;
            double Osc=.305*FMath::Sin(5.26*T+A*2.3)*(1.-.99*F);
            E.Tubo({V(A,.46,H),V(A+Osc*.26,.46,H+.54),V(A+Osc,.46,H+.94-.38*F)},.031,0xF1B397,6);
        }
        if(i%4==0){
            E.Bola(V(X,.19,-.86),V(.53,.65,.77),0xC79366);
            E.Bola(V(X,.13,-.38),V(.53,.53,.35),0xE0AB5D);
        }
    }
    Ruta Moco;for(int i=0;i<=72;i++){
        double X=i*.3-10.8;Moco.Add(V(X,.17,.20+.15*FMath::Sin(X*.95-T*.63)+.64*Act*FMath::Exp(-X*X*.025)));
    }
    E.Capa=1;E.Tubo(Moco,.32+.38*Act,0xF0BC5D,16);E.Capa=0;
    Gotas(E,Moco,T*.069*(1.-.15*Act),0xEAC876,.095,18,.41);
    auto Particula=[&](V O,double R){
        E.Bola(O,V(R),0x76958C,FRotator::ZeroRotator,15);
        for(int k=0;k<18;k++){
            double z=-.975+1.95*k/17.,a=k*2.39996,r=FMath::Sqrt(1.-z*z);
            V D(r*FMath::Cos(a),r*FMath::Sin(a),z);
            E.Tubo({O+D*R*.85,O+D*R*1.28},R*.078,0xE6BF70,5);
            E.Bola(O+D*R*1.31,V(R*.159),0xF6C363,FRotator::ZeroRotator,7);
        }
    };
    for(int j=0;j<5;j++)Particula(V(-5.5+j*2.71+.34*FMath::Cos(T*.52+j),1.,3.47-3.19*Inicio+.47*FMath::Sin(T*.52+j)),.36);
    if(u>2.)for(int j=0;j<int(Act*21.);j++){
        double X=FMath::Cos(j*2.31)*4.95;
        Particula(V(X,1.21,-2.7+Fase(.074*T+j*.68)*4.57),.155);
    }
    if(u>2.9)for(int k=0;k<21;++k){
        E.Bola(V(FMath::Sin(k*4.2)*Fase(T*.17+.14*k)*9.,1.38,-1.91+.74*FMath::Sin(k*7.3+T*.75)),V(.091),Agua,FRotator::ZeroRotator,7);
    }
    E.Rotulo(V(-2.72,1.,3.47-3.19*Inicio),TEXT("Partícula viral"),-1,5,0xFFD18E);
    E.Rotulo(V(3.,.61,.29+Act*.64),TEXT("Capa de moco"),1,4.2,Suero);
    E.Rotulo(V(-4.,.66,-.43),TEXT("Cilios móviles"),-1,-1.89);
    E.Rotulo(V(2.,1.,-2.68),TEXT("Epitelio bronquial"),1,-3.85);
    E.Camara(V(0.,0.,-.52),42.-8.*Suave(u,1.,2.52),-90.+4.*FMath::Sin(T*.13),7.);
    E.Dato(TEXT("Transporte mucociliar"),Act>.5?TEXT("Deterioro local"):TEXT("Hacia la faringe"));
    E.Dato(TEXT("Escala temporal"),TEXT("Secuencia resumida"));
}
static void Secciones(FAstraDibujo& E,bool Edema){
    double T=E.T;double A=Suave(E.U,.04,.51);
    for(int j=0;j<2;++j){
        double X=j?5.13:-5.13;V O(X,0,0);
        double R=Edema?3.36:(j?E.Flujo.Radio:1.)*3.25;
        E.Tubo(Arco(O,3.99,3.99),.54,0x7F4144,16);
        E.Tubo(Arco(O+V(0,.2,0),3.62,3.62),.48,Tejido,16);
        E.Tubo(Arco(O+V(0,.34,0),.5*(R+3.54),.5*(R+3.54)),.49+.5*(3.54-R),j?0xDB6F64:0xD79F8C,18);
        E.Bola(O+V(.0,-.79,.0),V(R+.2,.32,R+.2),0x3A1D28,FRotator::ZeroRotator,32);
        for(int i=0;i<26;++i){
            double a=2.*Pi*i/26;V U0(FMath::Cos(a),0,FMath::Sin(a));
            if(Edema)E.Hematie(O+U0*4.5+V(0,.25,0),.279,j?.67:.93,FRotator(0,0,i*13.));
            else E.Bola(O+U0*(R-.05)+V(0,.79,0),V(.23,.2,.27),j?0xC14E47:0xE8AF91,FRotator::ZeroRotator,10);
            if(j&&i>=11&&i<=23)E.Bola(O+U0*(R-.5*A)+V(0,.64,0),V(.19+.45*A,.38,.42+.46*A),Edema?0x4C849B:0xD49F52,FRotator::ZeroRotator,11);
        }
        if(j&&Edema){
            E.Capa=1;E.Bola(O+V(.1,.51,-1.18),V(3.28*A,.92,2.17*A),Agua);E.Capa=0;
        }
        for(int k=0;k<24;k++){
            double Fr=Fase(T*(j?.18:.36)+k*.617);
            V P=O+V(FMath::Sin(k*.733)*R*.55,-.2+2.*Fr,FMath::Cos(k*3.12)*R*(j?.32:.61));
            E.Bola(P,V(.042+.064*Fr),Agua,FRotator::ZeroRotator,7);
        }
        E.Rotulo(O+V(1.,1.,2.7),j?(Edema?TEXT("Edema alveolar"):TEXT("Bronquio inflamado")):TEXT("Referencia"),j?1:-1,5.49,j?0xFF9797:0x9BE0CC);
    }
    E.Dato(TEXT("Comparación"),Edema?TEXT("Líquido intersticial"):TEXT("Área abierta relativa"));
    if(!Edema)E.Dato(TEXT("Área de la luz"),Num(E.Flujo.Radio*E.Flujo.Radio*100,TEXT("%")));
    E.Dato(TEXT("Saturación del modelo"),Num(E.Flujo.SaO2*100.,TEXT("%")));
    E.Camara(V(0,0,0),42.,-91.,6.);
}
static void Medicion(FAstraAtlas& A){
    auto& E=A.E;const double T=E.T;bool Oido=E.Id==TEXT("p_oido");
    int32 Par=FMath::Clamp((E.Frase-1)/2,0,3);
    const FString Et[]={TEXT("Respiración de referencia"),TEXT("Roncus"),TEXT("Sibilancias"),TEXT("Crepitantes finos")};
    V Centro(.0,0.,178.);double L=.033;
    auto Med=[&](const TCHAR* N){A.TC.Dibujar(E,N,Centro,V(L),0,V(-5.45,0,.5));};
    for(auto N:{TEXT("lung_upper_lobe_right"),TEXT("lung_middle_lobe_right"),TEXT("lung_lower_lobe_right"),TEXT("lung_upper_lobe_left"),TEXT("lung_lower_lobe_left"),TEXT("trachea")})Med(N);
    E.Capa=1;
    for(int i=2;i<9;i++)for(const TCHAR* S0:{TEXT("rib_right_"),TEXT("rib_left_")})Med(*(FString(S0)+FString::FromInt(i)));
    E.Capa=0;
    const double X=Oido?-8.01:-5.45-2.51*FMath::Cos(T*.43),Z=Oido?1.96:1.25+.78*FMath::Sin(T*.42);
    V O(X,3.5,Z);
    E.Tubo({O,O+V(0,.41,0)},.70,0x8CABB9,30);
    E.Bola(O+V(0,.48,0),V(.53,.26,.53),0xABC2BF);
    E.Tubo(Curva(O+V(0,.59,0),O+V(.5,1.,-5.5),V(-1.12,3.75,-4.27)),.112,0x254051,12);
    if(Oido){
        int fin=FMath::Min(8,2*Par+2);
        double T0=A.Cap().Inicio[fin]-8.22;
        double Delta=FMath::Clamp(T-T0,0.,7.6);
        TArray<double> D;
        int n=190;for(int k=0;k<n;k++){
            const int32 Id=FMath::RoundToInt32(22050*(T0+7.6*k/n));
            double Max=0;
            if(A.Audio.Num()>0)for(int r=0;r<866;r+=4){
                if((Id+r)*2+1<A.Audio.Num()&&Id+r>0){
                    double V0=reinterpret_cast<const int16*>(A.Audio.GetData())[Id+r]/32768.;
                    if(FMath::Abs(V0)>FMath::Abs(Max))Max=V0;
                }
            }
            D.Add(Max);
        }
        Oscilo(E,V(.54,0,.5),10.43,6.2,D,Delta/7.6,0x7BDBC7,Et[Par]);
        E.Dato(TEXT("Localización"),TEXT("Anterior superior derecha"));
        E.Dato(TEXT("Muestra"),Et[Par]);E.Dato(TEXT("Instrumento"),TEXT("Estetoscopio digital"));
    }else{
        for(int j=0;j<3;++j){
            E.Caja(V(5.3,0,3.-j*3.),V(4.25,.24,.93),j==FMath::Min(2,E.Frase/2)?0x395F60:0x233B4A);
            E.Bola(V(2.,.34,3.-j*3.),V(.18),j==FMath::Min(2,E.Frase/2)?Verde:Marfil);
            Ruta P;for(int i=0;i<=68;++i){
                double u=double(i)/68.;
                P.Add(V(2.55+6.1*u,.45,3.-j*3.+.52*FMath::Sin((j+1.)*u*16.-T*1.3)));
            }
            E.Tubo(P,.039,Agua,6);
        }
        E.Rotulo(V(7.,1.,3.),TEXT("Antecedentes y signos"),1,5.1);
        E.Rotulo(V(7.,1.,-3.),TEXT("Pruebas dirigidas"),1,-4.85);
        E.Dato(TEXT("Sonido"),TEXT("Orienta la evaluación"));E.Dato(TEXT("Interpretación"),TEXT("Conjunto de hallazgos"));
    }
    E.Rotulo(O,TEXT("Diafragma del estetoscopio"),-1,4.95);
    E.Camara(V(0.,0.,.0),43.,-89.,3.);
}
static void Microscopio(FAstraDibujo& E){
    V O(0,0,0);const double T=E.T;
    E.Tubo(Arco(O,6.,6.),.21,0xAA8659,16);
    E.Bola(V(0,-1.,0),V(5.9,.39,5.9),0xE3C799,FRotator::ZeroRotator,52);
    for(int i=0;i<14;i++){
        double r=4.27*FMath::Sqrt(i/14.),a=i*2.399;
        E.Tubo(Arco(V(r*FMath::Cos(a),-.53,r*FMath::Sin(a)),1.29,.99),.07,0xAF865F,7);
    }
    V Red(0.),Celula(0.);
    for(int i=0;i<7;i++){
        double Z=(i-3)*1.22,Fin=FMath::Sqrt(25.-Z*Z);
        Ruta R;
        for(int k=0;k<=36;k++){
            double u=double(k)/36.;
            R.Add(V((2*u-1)*Fin,0,Z+.37*FMath::Sin(i*1.22+u*9.)));
        }
        E.Tubo(R,.206,i%2?0xA6654F:0x9D473A,11);
        if(i==2)Red=R[14]+V(0,.207,0);
        for(int j=0;j<10;j++){
            double f=Fase(T*.088+j*.10+i*.213);
            V P=En(R,f)+V(0,.218,0);
            if(i==2&&f>=.663&&f<.763)Celula=P+V(0,.08,0);
            E.Bola(P,V(.194,.081,.114),0xAC392B,FRotator::ZeroRotator,8);
            E.Bola(P+V(0,.065,0),V(.092,.045,.065),0x66383A,FRotator::ZeroRotator,8);
        }
        if(i>0)E.Tubo({R[11],R[12]+V(.21,0,-.54),R[13]+V(.43,0,-1.35)},.136,0xB4543D,7);
    }
    for(int s:{-1,1})E.Tubo(Arco(V(.0,.11,0),s*4.92,5.,-.86,.86,26),.31,s<0?0xA23C35:0x85483B,15);
    E.Rotulo(V(-4.95,.1,0),TEXT("Rama arterial"),-1,3.85,0xFFBC96);
    E.Rotulo(V(4.93,.1,.45),TEXT("Rama venosa"),1,3.94,0xFFBD97);
    E.Rotulo(Red,TEXT("Red capilar"),-1,-4.5);
    E.Rotulo(Celula,TEXT("Eritrocitos con núcleo"),1,-3.78);
    E.Dato(TEXT("Malpighi   /   1661"),TEXT("Pulmón de rana"));E.Dato(TEXT("Evidencia"),TEXT("Continuidad vascular"));
    E.Camara(V(0),46.-6.*Suave(E.U,.17,.49),-90.,0.);
}
static void Ringer(FAstraAtlas& A){
    auto& E=A.E;
    const double T=E.T,U=E.Frase+E.Fase;
    const double Bajo=Suave(U,3.75,4.49)*(1.-Suave(U,5.,5.46));
    const double Ciclo=Fase(T/.872);
    auto Valor=[&](double f){
        int j=FMath::Clamp(int(Fase(f)*A.FuerzaRana.Num()),0,FMath::Max(0,A.FuerzaRana.Num()-1));
        return A.FuerzaRana.IsValidIndex(j)&&A.DebilRana.IsValidIndex(j)?FMath::Lerp(A.FuerzaRana[j],A.DebilRana[j],Bajo)/.5751:0.;
    };
    double Fuerza=Valor(Ciclo);
    E.Caja(V(0.,-1.,-4.16),V(11.72,3.1,.32),0x644638);
    E.Caja(V(-9.,0,-.11),V(.147,.18,3.94),0xA78967);
    E.Caja(V(-7.16,0,3.89),V(2.1,.17,.118),0x967C5E);
    Cubeta(E,V(-5.5,0,-3.83),2.55,5.8,.73,Bajo>.6?0x77BBCD:0x6EC2B1);
    E.Tubo({V(-5.5,0,3.89),V(-5.5,0,-.27)},.144,0xB7C6BC,15);
    V O(-5.5,1.,-.99+.33*Fuerza);
    double S0=1.-.096*Fuerza;
    E.Bola(O,V(1.16,1.02,1.41)*S0,0xAB3C3D,FRotator(14.,9.,0.),36);
    E.Bola(O+V(-.67,.08,1.09),V(.72,.73,.66),0x763445);
    E.Bola(O+V(.61,.12,1.06),V(.73,.69,.62),0x883F4B);
    for(int j=0;j<7;j++){
        double a=j*Pi/6.;
        E.Tubo(Curva(O+V(.96*FMath::Cos(a),.51,.67),O+V(.97*FMath::Cos(a),1.2,-.15),O+V(.01,.7,-1.17)),.032,0xC66955,7);
    }
    E.Tubo({O-V(0,0,1.21),V(-2.84,.7,-1.86+.77*Fuerza)},.041,Marfil);
    E.Tubo({V(-2.84,.7,-1.86+.77*Fuerza),V(2.56,.7,-.46-1.01*Fuerza)},.092,0xDEC18D,13);
    E.Tubo({V(-.5,0,-3.92),V(-.5,0,-1.16)},.124,0xA59989,13);
    TArray<double> D;
    for(int i=0;i<180;i++)D.Add(1.53*Valor(Ciclo+i*.025)-.71);
    Oscilo(E,V(1.44,-.5,1.),9.56,5.89,D,-1,0xE29E70);
    E.Rotulo(O,TEXT("Ventrículo de rana"),-1,-3.83,0xF1AC8C);
    E.Rotulo(V(-5.53,0,2.77),TEXT("Medio de perfusión"),-1,5.3);
    E.Rotulo(V(7.,0,2.6),TEXT("Fuerza normalizada"),1,5.16,0xFEC596);
    E.Dato(TEXT("Calcio en el modelo"),Bajo>.53?TEXT("Muy bajo"):TEXT("Referencia"));
    E.Dato(TEXT("Fuerza relativa"),Num(Fuerza*100.,TEXT("%"),0));E.Dato(TEXT("Datos"),TEXT("Simulación de Body Design"));
    E.Camara(V(-.25,.0,.2),41.-4.3*Suave(E.U,.17,.56),-95.+8.*E.U,6.);
}
// Neumotacógrafo contemporáneo. En reposo, los puntos graficados provienen del
// integrador de ventilación activo. La maniobra forzada usa una curva ilustrativa
// exponencial con VC fijada, sin pretender representar una cohorte o un diagnóstico.
static void Espirometro(FAstraAtlas& A){
    auto& E=A.E;const auto& P=A.Sistema.salidas.pulmon.datos;
    const double T=E.T;
    const bool Forzada=E.Frase>=2;
    const double Tau=E.Frase==3?1.33:.62;
    const double Total=4.1;
    auto Vol=[&](double s){return Total*(1.-FMath::Exp(-s/Tau))/(1.-FMath::Exp(-6./Tau));};
    const double F=Fase(T/7.),t=FMath::Min(6.,7.*F);
    E.Capa=1;E.Tubo({V(-10.56,.0,1.7),V(-4.26,0,1.7)},1.23,0xA2CDDE,30);E.Capa=0;
    for(int k:{0,1,2}){
        double X=k==2?-4.3:-10.53+k*3.26;
        E.Tubo({V(X-.16,0,1.7),V(X+.16,0,1.7)},1.29,k==1?0xCFAD81:0x499AA1,32);
    }
    for(int k=-5;k<=5;k++)E.Tubo({V(-7.22,k*.21,.69),V(-7.22,k*.21,2.71)},.035,Marfil,6);
    for(int s:{-1,1}){
        const double X=-7.31+s*1.4;
        E.Tubo({V(X,0,.65),V(X,0,-1.05),V(-7.31+s*.82,.0,-1.55)},.099,0x7E9FA5);
    }
    E.Caja(V(-7.31,.0,-2.47),V(1.96,.45,1.08),0x4A6471);
    E.Caja(V(-7.31,.49,-2.47),V(1.65,.08,.8),0x0D2333);
    const double Flujo=Forzada?Total*FMath::Exp(-t/Tau)/Tau/(1.-FMath::Exp(-6./Tau)):P.flujo;
    for(int j=0;j<11;j++){
        double Pasa=Fase((Forzada?Vol(t)*.73:-P.volumen*1.57)+j*.618);
        E.Bola(V(-10.68+6.47*Pasa,1.11,1.7+.38*FMath::Cos(j*1.9)),V(.109),Agua,FRotator::ZeroRotator,9);
    }
    E.Caja(V(-7.31,.62,-2.47),V(.013,.033,.64),Marfil);
    double Largo=1.4*FMath::Clamp(Flujo/(Forzada?6.6:.55),-1.,1.);
    E.Caja(V(-7.31+Largo*.5,.65,-2.47),V(FMath::Max(.01,FMath::Abs(Largo)*.5),.070,.23),Agua);
    V O(-2.1,0,.35);double An=12.,H=8.1;
    TArray<double> D;
    if(Forzada){
        for(int i=0;i<=180;i++)D.Add(-.95+1.9*Vol(i/30.)/Total);
    }else{
        double V0=P.volumen;
        for(int i=A.Traza.Num()-1;i>=0;i--){
            D.Add(FMath::Clamp(-.86+3.31*V0,-1.,1.));
            if(i>0)V0-=.5*(A.Traza[i].Value+A.Traza[i-1].Value)*(A.Traza[i].Key-A.Traza[i-1].Key);
        }
        Algo::Reverse(D);
        while(D.Num()<160){double Vini=D.IsEmpty()?-.85:D[0];D.Insert(Vini,0);}
    }
    Oscilo(E,O,An,H,D,Forzada?t/6.:-1.,Verde);
    E.Rotulo(V(-7.26,0,1.7),TEXT("Resistencia al flujo"),-1,4.36);
    E.Rotulo(V(-7.31,.3,-2.47),TEXT("Sensor de presión"),-1,-3.56,Agua);
    if(Forzada){
        const double Z=.35+.44*H*(-.95+1.90*Vol(1.)/Total);
        E.Caja(V(-.1,.25,.35),V(.017,.04,.46*H),Suero);
        E.Bola(V(-.1,.31,Z),V(.148),Suero);
        E.Rotulo(V(-.1,.31,Z),TEXT("Volumen en 1 segundo"),1,5.4,Suero);
        E.Rotulo(V(9.,.25,3.72),TEXT("Volumen total expulsado"),1,-2.53,Verde);
        E.Dato(TEXT("VEF1 de ejemplo"),Num(Vol(1.),TEXT("L"),2));
        E.Dato(TEXT("Capacidad vital forzada"),Num(Total,TEXT("L"),2));
        E.Dato(TEXT("VEF1 / CVF"),Num(100.*Vol(1.)/Total,TEXT("%")));
    }else{
        E.Rotulo(V(8.,.1,1.3),TEXT("Volumen frente al tiempo"),1,4.8,Verde);
        E.Dato(TEXT("Flujo instantáneo"),Num(Flujo,TEXT("L/s"),2));
        E.Dato(TEXT("Aire movilizado"),Num(1000.*P.volumen,TEXT("ml"),0));
        E.Dato(TEXT("Trazo"),TEXT("Simulación en vivo"));
    }
    E.Camara(V(-.12,0,.15),41.,-89.,3.);
}
static void Campana(FAstraDibujo& E,bool Antigua){
    const double T=E.T,Etapa=Fase(T/8.0),Altura=Suave(Etapa,.08,.65)*(1.-Suave(Etapa,.72,.97));
    E.Caja(V(0,0,-4.64),V(11.41,3.3,.31),0x604934);
    Cubeta(E,V(-4.93,0,-4.31),3.,5.33,.76,Agua);
    const double Z=1.66+2.44*Altura;
    E.Capa=1;E.Tubo({V(-4.9,0,Z-4.9),V(-4.9,0,Z)},2.31,0xD0C6A2,36);E.Capa=0;
    E.Bola(V(-4.9,0,Z),V(2.35,2.35,.18),0xAD936A);
    E.Tubo({V(-4.9,0,Z),V(-4.9,0,5.38),V(-.63,0,5.38),V(-.63,0,2.5-2.42*Altura)},.044,Marfil);
    E.Tubo({V(-.63,0,2.5-2.42*Altura),V(-.63,0,1.47-2.42*Altura)},.52,0x857456,18);
    E.Tubo(Arco(V(-.62,0,4.92),.42,.42),.12,0xB69872,10);
    auto Aire=Curva(V(-11.5,.64,-1.),V(-5.1,.48,-4.4),V(-4.9,.44,.94));
    Canal(E,Aire,.2,T*.14,0x445B5E,Agua,7);
    TArray<double> D;for(int i=0;i<180;i++){
        double F=double(i)/179.;D.Add(Antigua?-1.+2.*Suave(F,.08,.65):.85-1.72*(1.-FMath::Exp(-F*6.8)));
    }
    Oscilo(E,V(1.36,0,.18),9.46,6.5,D,Etapa,Verde);
    E.Rotulo(V(-5.54,0,Z),TEXT("Campana graduada"),-1,5.42);
    E.Rotulo(V(-6.2,0,-1.),TEXT("Sello de agua"),-1,-3.38,Agua);
    E.Rotulo(V(6.,0,1.),TEXT("Volumen y tiempo"),1,5.1);
    E.Dato(TEXT("Lectura ilustrativa"),Antigua?TEXT("Desplazamiento de aire"):TEXT("Espiración forzada"));
    E.Dato(TEXT("Instrumento"),Antigua?TEXT("Hutchinson   ·   1846"):TEXT("Principio volumétrico"));
    E.Camara(V(-.36,0,.2),43.,-88.,8.);
}
static void Rayos(FAstraDibujo& E){
    double T=E.T;V O(-7.46,0,0);
    E.Capa=1;E.Bola(O,V(2.8,1.56,1.55),0x8BC9B3,FRotator::ZeroRotator,28);E.Capa=0;
    E.Tubo({V(-11.,0,0),V(-8.8,0,0)},.386,0xBDA071,18);
    E.Tubo({V(-6.7,0,-2.),V(-6.7,0,.11)},.34,0xCBA36A,18);
    E.Caja(V(7.4,-.8,0),V(2.91,.21,4.59),0x537D76,FRotator(0,-16,0));
    for(int j=0;j<7;j++){
        V P(7.44,-.5,-3.1+j*1.05);
        Ruta Q={V(-6.69,0,0),P};E.Tubo(Q,.019,0x677B70,6);
        Gotas(E,Q,T*.18,Verde,.071,5,.1);
        if(E.Frase>=2){
            E.Bola(V(.28,.75,(j-3)*.78),V(1.16,.38,.19),0xE2CFA3,FRotator(-10,0,0));
            E.Bola(P+V(0,.49,0),V(1.60,.27,.20),0x284543,FRotator(-8,0,0));
        }
    }
    E.Rotulo(O,TEXT("Tubo de descarga"),-1,4.);
    E.Rotulo(V(7.1,0,1.9),TEXT("Pantalla fluorescente"),1,5.);
    E.Dato(TEXT("Röntgen   /   1895"),TEXT("Atenuación diferencial"));
}
}
bool AstraRinger(FAstraAtlas&);
bool AstraMalpighi(FAstraAtlas&);
void FAstraAtlas::Banco(){
    using namespace AstraClinica;
    const FString& Id=E.Id;
    if(Id==TEXT("p_tc")||Id==TEXT("r_tc")){
        if(TC.Lista.IsValidIndex(TC.Activo)){
            const auto& P=TC.Lista[TC.Activo];
            const double Esc=11./P.Tam.GetMax();
            TC.Dibujar(E,P.Id,P.Centro,V(Esc),0,V(-6.25,0,0));
            int32 J0=int32(P.Corte.Z+P.Tam.Z/3.*.73*FMath::Sin(E.T*.23));
            if(J0!=TC.Pos&&E.Frase>0&&Frame%3==0)TC.Desplazar(J0-TC.Pos);
            double H0=(TC.Pos-P.Corte.Z)*1.5*Esc;
            E.Capa=1;E.Caja(V(-6.25,0,H0),V(6.,5.86,.022),Verde);E.Capa=0;
            E.Dato(TEXT("Máscara"),Num(P.Ml,TEXT("ml"),2));E.Dato(TEXT("Diferencia geométrica"),Num(P.Error,TEXT("%"),2));
        }
        return;
    }
    if(Id==TEXT("p_virus"))Virus(E);
    if(Id==TEXT("p_bronquio")||Id==TEXT("p_edema"))Secciones(E,Id==TEXT("p_edema"));
    if(Id==TEXT("p_clinica")||Id==TEXT("p_oido"))Medicion(*this);
    if(Id==TEXT("p_malpighi")&&!AstraMalpighi(*this))Microscopio(E);
    if(Id==TEXT("p_rana")&&!AstraRinger(*this))Ringer(*this);
    if(Id==TEXT("p_hutch"))Campana(E,true);
    if(Id==TEXT("p_espira"))Espirometro(*this);
    if(Id==TEXT("p_rontgen"))Rayos(E);
}
