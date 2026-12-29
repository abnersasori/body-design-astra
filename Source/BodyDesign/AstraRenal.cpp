#include "AstraBiologia.h"
namespace AstraRinon {
using namespace AstraBio;
static void Globo(FAstraDibujo& E,bool Muestra){
    double T=E.T;const auto& K=E.Flujo;
    V O(-.7,0,0);
    E.Capa=1;E.Bola(O,V(5.,4.2,5.),0x85BCC5,FRotator::ZeroRotator,40);E.Capa=0;
    E.Tubo(Arco(O,4.95,4.95,.16,1.78*Pi),.15,Crema,17);
    Ruta Af=Curva(V(-11,0,2.66),V(-6.8,0,3.8),V(-2.3,0,1.16));
    Canal(E,Af,.53,T*.23,0x893D3D,Rojo,7);
    Ruta Ef=Curva(V(-2.3,0,-1.16),V(-7.,1,-3.9),V(-10.,1,-2.9));
    Canal(E,Ef,.36,T*.30,0x8E393D,Rojo,8);
    for(int32 j=0;j<9;j++){
        Ruta R;double W=j*2.*Pi/9.;
        for(int32 m=0;m<=30;m++){
            const double A=m*Pi/30.,Z=FMath::Sin(A);
            const double X=3.8*Z+1.2*FMath::Sin(2.*A);
            R.Add(V(-2.3+X+.2*FMath::Sin(m*.7)*Z,FMath::Cos(W)*Z*2.82+.56*FMath::Sin(A*4.+W)*Z,
               1.16*FMath::Cos(A)+FMath::Sin(W)*3.13*Z+.34*FMath::Cos(A*6.+W)*Z));
        }
        E.Tubo(R,.329,j%2?0xA13738:0xAE4340,12);
        Gotas(E,R,T*.14+j*.137,0xF07F62,.137,10,.301);
    }
    Ruta Ur=Curva(V(3.6,0,-1.2),V(7.,0,-.4),V(8.25,0,-5.25));
    Canal(E,Ur,.64,T*.21,0x9AD6D9,Suero,6,true);
    for(int i=0;i<45;i++){
        double A=i*2.39996,T0=Fase(T*.19+i*.713);
        V P=O+V(FMath::Cos(A),.50,FMath::Sin(A))*(3.+T0*1.42);
        E.Bola(P,V(.077),i%3==0?Suero:Agua,FRotator::ZeroRotator,8);
    }
    if(Muestra){
        E.Tubo({V(3.,1.8,2.2),V(7.,1.,5.2)},.095,Marfil,12);
        Canal(E,{V(6.,1.21,4.45),V(9.,1.,6.5)},.38,T*.095,0xB7DDDE,Suero,3,true);
        E.Rotulo(V(4.,1.7,3.),TEXT("Micropipeta"),1,5.);
        E.Dato(TEXT("Muestra"),TEXT("Espacio de Bowman"));
        E.Dato(TEXT("Comparación"),TEXT("Plasma y orina final"));
    }else{
        E.Dato(TEXT("Flujo de plasma estimado"),Num(K.PerfusionRenal*(1.-K.Hb*.03),TEXT("ml/min"),0));
        E.Dato(TEXT("Filtrado bilateral"),Num(K.Filtrado,TEXT("ml/min")));
        E.Rotulo(V(2.,.5,3.7),TEXT("Cápsula de Bowman"),1,4.1);
    }
    E.Rotulo(Af[10],TEXT("Arteriola aferente"),-1,5.1,0xFF9180);
    E.Rotulo(Ef[12],TEXT("Arteriola eferente"),-1,-4.85,0xFF9180);
    E.Rotulo(Ur[11],TEXT("Hacia el túbulo proximal"),1,-3.0,Agua);
    E.Camara(V(.0,0,.1),42.-6.*Suave(E.U,.1,.67),-90.+8.*FMath::Sin(.1*T),3.);
}
static void Filtro(FAstraDibujo& E,bool Lesion){
    double T=E.T,U=E.Frase+E.Fase;
    const double Mal=Lesion?Suave(U,.15,1.6):0.;
    for(int i=0;i<13;i++){
        double X=(i-6)*1.58;
        E.Bola(V(X,0,1.45),V(.69,.91,.24),0xBC5957);
        E.Bola(V(X-.14,.78,1.58),V(.36,.26,.13),0x823D45);
        for(int j=0;j<8;j++){
            double xx=X+(j-3.5)*.14;
            E.Tubo({V(xx,.63,1.6),V(xx+.052*FMath::Cos(T+j),.67,1.88)},.018,0xDE877E,5);
        }
    }
    E.Caja(V(0,0,.67),V(10.9,.99,.23),0xD99372);
    for(int j=-6;j<=6;j++){
        double X=j*1.66;const double D=FMath::Abs(X)<4.?Mal:0.;
        E.Bola(V(X+.55*D,0,.03-.33*D),V(.74+.15*D,.9,.47-.22*D),j%2?0xDEA479:0xDB8C62);
        E.Tubo({V(X,0,-.16),V(X+(j%2?.54:-.55),-.11,-1.0)},.19,0xD49470,9);
        if(!Lesion||FMath::Abs(X)>4.)E.Tubo({V(X+.62,.8,.15),V(X+1.03,.8,.15)},.052,Verde,6);
    }
    for(int j=0;j<7;++j){
        double X=FMath::Fmod(T*1.4+j*3.43,24.)-12.;
        E.Hematie(V(X,0.,4.16+.21*FMath::Cos(T+j)),1.21,.93,FRotator(6.,13.,51.+12*FMath::Sin(T*.52+j)));
    }
    for(int j=0;j<70;j++){
        double U0=Fase(j*.618+T*.162);double X=(j%12-5.5)*1.58;
        V Q(X+.14*FMath::Sin(T*1.7+j),1.22+FMath::Cos(j*1.5)*.57,3.3-8.5*U0);
        E.Bola(Q,V(j%3?.072:.116),j%3?Agua:Suero,FRotator::ZeroRotator,8);
    }
    for(int i=0;i<12;i++){
        double U0=Fase(T*.08+i*.42),X=(i-5.5)*1.48;
        V O(X,1.09,2.55+.27*FMath::Cos(T+3*i));
        if(Mal>.5&&FMath::Abs(X)<4.)O.Z=2.7-U0*7.2;
        for(int j=0;j<5;j++)E.Bola(O+V(FMath::Sin(2.5*j)*.17,.09*FMath::Cos(2.*j),.12*FMath::Cos(2.5*j)),V(.135),0xC69EDB,FRotator::ZeroRotator,8);
    }
    E.Rotulo(V(-3.5,.8,1.58),TEXT("Endotelio fenestrado"),-1,4.2);
    E.Rotulo(V(3,.7,.65),TEXT("Membrana basal"),1,4.45);
    E.Rotulo(V(-3,.77,-.3),TEXT("Pies de los podocitos"),-1,-3.55);
    E.Rotulo(V(3.,.61,-2.2),Lesion?TEXT("Albúmina en el filtrado"):TEXT("Espacio urinario"),1,-3.9,Lesion?0xD8A2F7:Agua);
    E.Dato(TEXT("Solutos pequeños"),TEXT("Pasan con el agua"));E.Dato(TEXT("Proteína"),Mal>.62?TEXT("Mayor paso de albúmina"):TEXT("Paso muy limitado"),0xE2BAEE);
    E.Camara(V(0,0,.35),39.-6.*Suave(E.U,.08,.49),-91.-3.*FMath::Sin(T*.124),4.5);
}
static void Proximal(FAstraDibujo& E,bool Acido){
    const double T=E.T;
    for(int j=0;j<2;j++){
        double Z=j?-2.65:2.65;
        E.Tubo({V(-10,0,Z),V(10.,0,Z)},.203,j?Mucosa:Crema,14);
        for(int i=-38;i<=38;++i){
            double X=.26*i;
            E.Bola(V(X,.15,Z+.13),V(.123),Mucosa,FRotator::ZeroRotator,7);
            if(!j)E.Tubo({V(X,.06,Z),V(X+.06,.05,Z+.52+FMath::Sin(4.72*i)*.07)},.058,0xD4936D,6);
        }
    }
    E.Bola(V(6.,-.7,0),V(2.4,.42,1.77),0x6A435D);
    for(int i=0;i<4;i++){
        double X=3.0*FMath::Sin(i*2.)-1.38;
        V O(X,-1.,.98*FMath::Cos(i*2.1));
        E.Bola(O,V(1.2,.38,.58),0x9A4E39,FRotator(i%2?18:-12,0,0));
        Ruta P;for(int k=0;k<=22;k++)P.Add(O+V(k*.082-.9,.4,.28*FMath::Sin(k*.87)));
        E.Tubo(P,.05,0xE6A766,7);
    }
    for(V Q:{V(-4.,0,2.65),V(-4.,0,-2.65),V(2,.0,-2.65),V(1.2,0,2.65)}){
        for(int i:{-1,1})E.Bola(Q+V(i*.38,.1,0),V(.34,.53,.7),i>0?0x6298AA:0x487D91,FRotator(7.*i,0,0));
    }
    Ruta P1=Curva(V(-4,1,5.9),V(-4.1,1.1,1.),V(-4.,1,-5.2));
    Gotas(E,P1,T*.167,Acido?0xDFAD70:Suero,.18,7);
    Ruta P2=Curva(V(-4,1.6,5.1),V(-4.,1.6,1.4),V(2.,1.6,-2.66));
    Gotas(E,P2,T*.136,Agua,.12,7);
    Ruta P3={V(2,1,-2.1),V(2.,1,-5.3)};
    Gotas(E,P3,T*.18,Agua,.12,4);
    if(!Acido){
        Gotas(E,{V(2.43,1,-5.3),V(2.43,1,-1.2)},T*.168,0xCB9BEC,.13,3);
        E.Rotulo(V(-4,.3,2.65),TEXT("Entrada de sodio y glucosa"),-1,4.85,Suero);
        E.Rotulo(V(-4,.2,-2.6),TEXT("Salida de glucosa"),-1,-4.25,Suero);
        E.Rotulo(V(2.,.6,-2.64),TEXT("Bomba Na / K"),1,-4.8,Agua);
        E.Rotulo(V(1,-.6,.55),TEXT("Mitocondria"),1,4.86);
        E.Dato(TEXT("Por ATP utilizado"),TEXT("3 Na salen   /   2 K entran"));
        E.Dato(TEXT("Gasto renal de O₂"),Num(E.Flujo.VO2Renal,TEXT("ml/min")));
    }else{
        Gotas(E,{V(1.2,1,.57),V(1.2,1,5.2)},T*.21,0xFA8581,.14,6);
        E.Rotulo(V(1.2,1,3.5),TEXT("Secreción de protones"),1,4.6,0xFA8581);
        E.Rotulo(V(-4.,1.,-3.6),TEXT("Bicarbonato hacia la sangre"),-1,-4.6,Suero);
        E.Rotulo(V(-4.,1.,3.96),TEXT("Reacción con bicarbonato"),-1,4.8,Agua);
        E.Dato(TEXT("CO₂ arterial"),Num(E.Flujo.PCO2,TEXT("mmHg")));
        E.Dato(TEXT("pH estimado"),Num(E.Flujo.PH,TEXT(""),2));
    }
    E.Camara(V(0.),40.-4.*Suave(E.U,.15,.49),-90.,3.);
}
// Solo la pieza de la izquierda es la segmentación de TC. El corte de la derecha
// es una construcción topológica independiente. Los cálices reciben las papilas.
static void CorteRenal(FAstraDibujo& E){
    const double T=E.T,U=E.Frase+E.Fase;
    const V O(3.71,-.15,.42);
    E.Tomografia(TEXT("kidney_left"),V(-5.36,-.8,.36),9.94,0xAD4F3C);
    auto Contorno=[](double a){
        double c=FMath::Cos(a),s=FMath::Sin(a);
        return V(3.79*c+2.10*FMath::Pow(FMath::Max(0.,-c),10.)+.26*s,0,5.57*s);
    };
    // Superficie de corte concava en el hilio y capsula posterior convexa.
    Ruta Vert;TArray<int32> Tri;
    const int N=112,Capas=14;
    for(int j=0;j<=Capas;j++){
        const double b=j*.5*Pi/Capas;
        for(int k=0;k<N;k++){
            Vert.Add(O+Contorno(k*2*Pi/N)*FMath::Cos(b)-V(0.,2.2*FMath::Sin(b),0.));
            if(j==0)continue;
            int i=(j-1)*N+k,l=(j-1)*N+(k+1)%N;
            Tri.Append({i,l,l+N,i,l+N,i+N});
        }
    }
    int Centro=Vert.Add(O);
    for(int j=0;j<N;j++)Tri.Append({Centro,(j+1)%N,j});
    E.Malla(Vert,Tri,0xB4503B);
    Ruta Capsula;for(int j=0;j<=N;j++)Capsula.Add(O+Contorno(j*2*Pi/N));
    E.Tubo(Capsula,.085,0xF2B388,8);
    const V Pelvis=O+V(-.98,.34,-.43);
    E.Bola(Pelvis,V(.98,.32,1.49),0xDDA571,FRotator(18.,0.,0.));
    for(int j=0;j<8;j++){
        const double a=-2.18+.622*j;
        V Extr=Contorno(a)*.797,Apice(Extr.X*.238,.34,Extr.Z*.488);
        V Normal=V(-Extr.Z,0,Extr.X).GetSafeNormal();
        const double D=.84+.15*FMath::Cos(a);
        V Inicio=O+Extr+V(0,.18,0.),Fin=O+Apice;
        for(int k=0;k<=16;k++){
            double r=(k-8.)/8.;
            E.Tubo({Inicio+Normal*(D*r)+V(0.,.05*(1-r*r),-.15*FMath::Sin(a)*r*r),Fin+Normal*(r*.14)},.083,
                k%3?0xDF8F72:0xFFC599,7);
        }
        E.Bola(Fin,V(.28,.29,.29),0xFFD69D);
        auto Caliz=Curva(Fin,Fin+V(-.62,.0,-.18),Pelvis);
        Canal(E,Caliz,.128,T*.234+j*.214,Crema,Suero,3);
        if(j==5){
            V Glom=O+Contorno(a)*.91+V(0.,.32,0.);
            E.Bola(Glom,V(.19),0xF25147);
            if(U>=.76&&U<2.74){
                E.Tubo(Arco(Glom,.52+.05*FMath::Cos(T*3),.52),.041,Verde,9);
                E.Rotulo(Glom,TEXT("Corpúsculo en la corteza"),1,4.9,Verde);
            }
        }
    }
    auto Ureter=Curva(Pelvis,Pelvis+V(-1.45,1.03,-.33),V(1.,.6,-5.8));
    Canal(E,Ureter,.244,T*.17,0xDFB788,Suero,6);
    E.Rotulo(V(-5.74,1.1,2.1),TEXT("Riñón izquierdo   ·   TC"),-1,4.);
    if(U<.76||U>=2.74)E.Rotulo(O+Contorno(.62)*.9,TEXT("Corteza"),1,4.81,0xF7BD83);
    E.Rotulo(O+Contorno(.2)*.58,TEXT("Pirámide medular"),1,.48,0xF0AD94);
    E.Rotulo(Pelvis,TEXT("Pelvis renal"),-1,-2.7,Suero);
    E.Rotulo(Ureter[20],TEXT("Uréter"),1,-4.26,Suero);
    E.Dato(TEXT("Izquierda"),TEXT("TC   ·   s0667"));
    E.Dato(TEXT("Derecha"),TEXT("Sección esquemática"));
    E.Camara(V(-.09,-.07,.1),42.-1.2*Suave(E.U,.0,.27),-90.+7.*FMath::Sin(T*.14),4.);
}
static void Asa(FAstraDibujo& E,bool General){
    double T=E.T;
    Ruta Desc=Curva(V(-4.,0,5.45),V(-3.7,.24,-4.),V(-2.41,0,-4.6));
    Ruta Asc=Curva(V(-2.39,0,-4.6),V(-.55,0,-5.4),V(.75,0,4.49));
    Canal(E,Desc,.52,T*.12,0xC7815F,Agua,9);
    Canal(E,Asc,.48,T*.126,0xCA9272,Crema,9);
    Ruta Fin=Curva(Asc.Last(),V(2.15,0,6.13),V(4.47,0,4.73));
    Canal(E,Fin,.39,T*.21,0xCA9471,Suero,4);
    Canal(E,{Fin.Last(),V(4.47,0,-5.14)},.72,T*.135,0xBB8250,Suero,8);
    for(int j=0;j<62;j++){
        double X=FMath::Sin(j*4.6)*7.22,U=FMath::Frac(j*.618);
        E.Bola(V(X,-1,-4.86+U*U*8.9),V(.078),0xD2BC8B,FRotator::ZeroRotator,8);
    }
    for(int i=0;i<9;i++){
        double f=Fase(T*.34+i*.412);
        V P=En(Desc,(i+1.)/11.);
        E.Bola(P+V(-f*2.6,.15,0),V(.125),Agua,FRotator::ZeroRotator,8);
        P=En(Asc,(i+1.)/11.);
        E.Bola(P+V(2.35*f,.2,0),V(.14),Suero,FRotator::ZeroRotator,9);
        if(E.Frase>=4){
            E.Bola(V(4.48+2*f,.15,3.81-i*.96),V(.14),Agua,FRotator::ZeroRotator,8);
        }
    }
    if(General){
        for(int j=0;j<6;j++)E.Tubo(Arco(V(-5.42+.33*FMath::Sin(j*5.),.2,4.2+.25*FMath::Cos(j*4.)),1.09,1.18,.0,2*Pi,32,.87*FMath::Sin(j*2.)),.13,Rojo);
        E.Tubo(Curva(V(-9.,0,4.),V(-8.36,1.,4.9),V(-6.2,1,4.55)),.21,Rojo);
        E.Rotulo(V(-5.1,0,4.24),TEXT("Glomérulo"),-1,4.8,0xFF9992);
    }else E.Rotulo(V(-4,0,2.5),TEXT("Sale agua"),-1,4.8,Agua);
    E.Rotulo(V(-2.4,0,-4.56),TEXT("Asa de Henle"),-1,-4.2);
    E.Rotulo(V(0,.5,.5),TEXT("Recuperación de sales"),1,4.45,Suero);
    E.Rotulo(V(4.35,0,-2.65),TEXT("Conducto colector"),1,-3.83);
    E.Dato(TEXT("Orina estimada"),Num(E.Flujo.Diuresis,TEXT("ml/min"),2));
    E.Camara(V(-.5,0,0),39.,-90.+5.*FMath::Sin(T*.089),5.);
}
static void Balance(FAstraDibujo& E,bool Inulina,const AstraVital::FRinon& R){
    const double T=E.T;
    // Misma escala relativa para las tres cubetas. Cambia la magnitud cuando el relato
    // pasa del volumen de agua a la cantidad de sodio por unidad de tiempo.
    const bool Na=!Inulina&&E.Frase>=3;
    const double Entrada=Na?R.sodio:R.filtrado;
    const double Recuperado=Na?R.reabsorbido:R.agua;
    const double Salida=Na?R.extrac:R.orina;
    E.Caja(V(0.,-.5,-4.24),V(11.,3.3,.38),BaseOscura);
    for(int i=0;i<3;i++){
        double X=(i-1.)*6.15;
        double Nivel=Inulina?(i==0?.00675:i==1?.81:.53):(i==0?.86:i==1?.86*Recuperado/FMath::Max(.0001,Entrada):.86*Salida/FMath::Max(.0001,Entrada));
        Cubeta(E,V(X,0,-3.83),1.69,7.4,Nivel,i==0?Agua:i==1?Verde:Suero);
        if(i!=2&&!Inulina){
            // Lo que sale por unidad de tiempo es la diferencia entre las dos primeras cubetas.
            E.Caja(V(X+3.075,.07,i==1?.72:.5),V(.69,.065,.082),Marfil);
            if(i==1)E.Caja(V(X+3.075,.07,.28),V(.69,.065,.082),Marfil);
        }
        if((!Inulina&&i<2)||(Inulina&&i==1))for(int j=0;j<13;j++){
            double u=Fase(T*.105+j*.537);
            E.Bola(V(X+1.12*FMath::Sin(6.28*j*.56+T*.13),.76,-3.6+u*(Nivel*7.4-.4)),V(.12),i==0?Agua:Suero,FRotator::ZeroRotator,7);
        }
    }
    E.Rotulo(V(-6.,1,Inulina?-3.74:3.1),Inulina?TEXT("Plasma   ·   1 mg/dl"):Na?TEXT("Sodio filtrado"):TEXT("Agua filtrada"),-1,5.);
    E.Rotulo(V(.0,.8,2.3),Inulina?TEXT("Orina   ·   120 mg/dl"):Na?TEXT("Sodio reabsorbido"):TEXT("Agua reabsorbida"),1,5.);
    E.Rotulo(V(6.1,.27,-3.35),Inulina?TEXT("Flujo   ·   1 ml/min"):TEXT("Excreción"),1,-4.5);
    if(Inulina){
        E.Dato(TEXT("Relación orina / plasma"),TEXT("120 veces"));E.Dato(TEXT("Excreción de ejemplo"),TEXT("1,2 mg/min"));E.Dato(TEXT("Aclaramiento"),TEXT("120 ml/min"));
    }else if(Na){
        E.Dato(TEXT("Sodio filtrado"),Num(Entrada,TEXT("mmol/min"),3));
        E.Dato(TEXT("Reabsorción"),Num(Recuperado,TEXT("mmol/min"),3));
        E.Dato(TEXT("Excreción"),Num(Salida,TEXT("mmol/min"),3));
    }else{
        E.Dato(TEXT("Filtrado"),Num(R.filtrado,TEXT("ml/min"),2));
        E.Dato(TEXT("Recuperación"),Num(R.agua,TEXT("ml/min"),2));
        E.Dato(TEXT("Excreción"),Num(R.orina,TEXT("ml/min"),2));
    }
}
}
void FAstraAtlas::Renal(){
    using namespace AstraRinon;
    const auto& R=Sistema.salidas.rinon.datos;const FString& Id=E.Id;
    if(Id==TEXT("r_glomerulo")||Id==TEXT("r_micropuncion")){Globo(E,Id==TEXT("r_micropuncion"));return;}
    if(Id==TEXT("r_barrera")||Id==TEXT("r_proteina")){Filtro(E,Id==TEXT("r_proteina"));return;}
    if(Id==TEXT("r_proximal")||Id==TEXT("r_acido")){Proximal(E,Id==TEXT("r_acido"));return;}
    if(Id==TEXT("r_balance")||Id==TEXT("r_inulina")){Balance(E,Id==TEXT("r_inulina"),R);return;}
    if(Id==TEXT("r_nefrona")){
        const double F=E.Frase+E.Fase;
        if(F<1.13||(F>4.86&&F<5.72)){CorteRenal(E);return;}
        if(F<2.54){Globo(E,false);return;}
        Asa(E,true);return;
    }
    if(Id==TEXT("r_asa")){Asa(E,false);return;}
    if(Id==TEXT("r_podocitos"))return;
    if(Id==TEXT("r_tc")){Banco();return;}
    if(Id==TEXT("r_bold")){
        const V Centro(82.5,-43.5,-22.5);
        for(int j:{-1,1}){
            V P(j*4.6,0,0);E.Capa=1;TC.Dibujar(E,TEXT("kidney_left"),Centro,V(.077),0xC39181,P);E.Capa=0;
            for(int i=0;i<7;i++){
                double a=-1.34+i*.48;
                E.Bola(P+V(1.63*FMath::Cos(a)-.51,.43,2.97*FMath::Sin(a)),V(.67,.44,.84),j<0?0x975469:0x5CB6B6,FRotator(-27*i,0.,0.));
            }
        }
        E.Rotulo(V(-4,0,2.7),TEXT("Médula   ·   referencia"),-1,5.45);
        E.Rotulo(V(5.,0,1.9),TEXT("Menor trabajo tubular"),1,5.24);
        E.Dato(TEXT("Observación"),TEXT("Sensibilidad a desoxihemoglobina"));
        E.Dato(TEXT("Color"),TEXT("Comparación conceptual"));return;
    }
    const double T=E.T;const double u=E.Frase+E.Fase;
    if(Id==TEXT("r_anemia")&&u>=1.2){
        Ruta P=Curva(V(-12.,0,-1.2),V(0.,0,2.44),V(12.,0,-.75),52);
        E.Capa=1;E.Tubo(P,2.05,0xA54C51,26);E.Capa=0;
        Gotas(E,P,T*.056,Rojo,1.08,FMath::RoundToInt32(E.Flujo.Hb*.60),.5,true,E.Flujo.SaO2);
        E.Rotulo(P[18],TEXT("Menos transportadores"),-1,4.45);
        E.Rotulo(P[34],TEXT("Sangre arterial"),1,-4.55);
        E.Dato(TEXT("Hemoglobina"),Num(E.Flujo.Hb,TEXT("g/dl")));
        E.Dato(TEXT("Saturación"),Num(E.Flujo.SaO2*100.,TEXT("%")));
        E.Dato(TEXT("Entrega"),Num(E.Flujo.DO2,TEXT("ml O₂/min"),0));
        return;
    }
    const V C(0.,-25.,-23.);double L=.063;
    TC.Dibujar(E,TEXT("kidney_left"),C,V(L));TC.Dibujar(E,TEXT("kidney_right"),C,V(L));
    E.Tubo({V(.35,.21,5.7),V(.35,.14,-5.4)},.54,0xAA332F,20);
    E.Tubo({V(-.79,.84,5.7),V(-.79,.84,-5.2)},.59,0x524C89,20);
    for(int i:{-1,1}){
        V O(3.61*i,-.51,.13);
        auto Ar=Curva(V(.3,.17,1.73),V(2.4*i,-.66,2.),O+V(0,0,.52));
        auto Ve=Curva(O+V(0,.28,-.12),V(2.14*i,1.31,.36),V(-.82,.79,.32));
        Canal(E,Ar,.224,T*.25*R.sangre/1100.,Rojo,0xF99373,4);
        Canal(E,Ve,.251,T*.28*R.sangre/1100.,Vena,0xAA9FEB,4);
        auto Ur=Curva(O+V(0,0,-.3),V(2.*i,-1.,-1.62),V(2.2*i,-1,-5.8));
        Canal(E,Ur,.167,T*.116,Crema,Suero,4);
    }
    E.Rotulo(V(-5.,.32,1.66),TEXT("Riñón derecho"),-1,4.7);
    E.Rotulo(V(2.64,.13,1.42),TEXT("Arteria renal"),1,4.6,0xFFA388);
    E.Rotulo(V(2.63,.72,.12),TEXT("Vena renal"),1,-1.,0xB4ADF5);
    E.Rotulo(V(-2.22,-.8,-3.72),TEXT("Uréter"),-1,-4.4,Suero);
    E.Dato(TEXT("Flujo renal"),Num(R.sangre,TEXT("ml/min"),0));E.Dato(TEXT("Filtrado"),Num(R.filtrado,TEXT("ml/min")));
    E.Dato(TEXT("Orina"),Num(R.orina,TEXT("ml/min"),2));
    E.Camara(V(0.,-.2,.02),44.-5.*Suave(E.U,.13,.52),-87.+10.*FMath::Sin(E.T*.11),5.);
}
