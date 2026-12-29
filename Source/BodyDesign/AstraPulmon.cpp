#include "AstraAtlas.h"
void AstraHemoglobina(FAstraEscena& E);
namespace AstraResp {
using V=FVector;
constexpr double Pi=UE_DOUBLE_PI;
constexpr uint32 Aire=0x75DCEC,Rojo=0xD73F3D,Tejido=0xC67265,Pared=0xE6A79B,Purpura=0x59508A;
static double Curva(double T,double A,double B){return FMath::SmoothStep(A,B,T);}
static FString Cant(double D,const FString& Unidad,int32 N=1){
    return FString::Printf(TEXT("%.*f %s"),N,D,*Unidad).Replace(TEXT("."),TEXT(","));
}
static TArray<V> Anillo(V O,V R,double L=2.*Pi,int32 n=48,double Ang=0.){
    TArray<V> P;
    for(int i=0;i<=n;++i){double a=Ang+L*i/n;P.Add(O+V(R.X*FMath::Cos(a),R.Y*FMath::Sin(a),R.Z*FMath::Sin(a)));}
    return P;
}
static TArray<V> Curvado(V a,V b,V c,int32 N=18){
    TArray<V> R;for(int j=0;j<=N;++j){double u=double(j)/N;R.Add(a*(1.-u)*(1.-u)+2*u*(1-u)*b+c*u*u);}return R;
}
static void Flujo(FAstraDibujo& E,const TArray<V>& Ruta,double T,int Cantidad,uint32 Color,double R,bool Inverso=false){
    int32 Fin=Ruta.Num()-1;
    for(int i=0;i<Cantidad;i++){
        double Fr=FMath::Frac(T+i/double(Cantidad)+300.);
        double X=(Inverso?1.-Fr:Fr)*Fin;int K=FMath::Min(Fin-1,int(X));
        V P=FMath::Lerp(Ruta[K],Ruta[K+1],X-K);
        E.Bola(P,V(R),Color,FRotator::ZeroRotator,9);
    }
}
// Superficie muscular continua: dos cúpulas asimétricas, un tendón y fibras radiales.
// La excursión responde al volumen calculado por el modelo RC, no a una onda de animación.
static void Diafragma(FAstraDibujo& E,double F){
    auto P=[&](double R,double A){
        double x=R*5.82*FMath::Cos(A),y=R*4.28*FMath::Sin(A);
        double u=x/6.57;
        double domo=FMath::Exp(-.29*FMath::Square(x+2.88))+.93*FMath::Exp(-.29*FMath::Square(x-3.01));
        double z=-5.69-.42*F+(.84+1.84*domo-.36*F)*(1.-.92*FMath::Pow(R,3.))-.08*u;
        return V(x,y-.44,z);
    };
    TArray<V> Vert;TArray<int32> Caras;const int32 N=96,M=35;
    for(int k=0;k<=M;k++)for(int j=0;j<N;j++){
        Vert.Add(P(double(k)/M,2.*Pi*j/N));
        if(!k)continue;
        int a=(k-1)*N+j,b=(k-1)*N+(j+1)%N;Caras.Append({a,a+N,b+N,a,b+N,b});
    }
    E.Malla(Vert,Caras,0xAA5044);
    for(int k=0;k<N;k++){
        TArray<V> Fibras;
        for(int j=0;j<=17;j++)Fibras.Add(P(.25+.745*j/17.,2.*Pi*k/N)+V(0.,0.,.009));
        E.Tubo(Fibras,k%4?.014:.027,k%4?0xBA604D:0xDB8872,5);
    }
    E.Bola(P(.0,.0)+V(.1,0,.08),V(1.82,1.76,.114),0xDFB49D,FRotator::ZeroRotator,24);
    E.Rotulo(P(.53,2.69),TEXT("Diafragma"),-1,-3.9,0xF1B78E);
}
static void VasosPulmonares(FAstraDibujo& E,bool Ver){
    // Senderos esquemáticos de la sangre en el hilio. La vena de fondo procede de s0667.
    const V J(.19,.13,1.13);
    double t=.158*E.T+.042*FMath::Sin(2.*Pi*E.Flujo.Latido);
    auto Paso=[&](TArray<V> R,double radio,bool Retorno,int n){
        E.Tubo(R,radio,Retorno?0xAF3634:0x605592,14);
        for(auto& p:R)p.Y+=radio*.96;
        Flujo(E,R,t,n,Retorno?0xF79472:0xBEB0E3,radio*.345);
    };
    Paso(Curvado(V(.36,1.66,-1.9),V(1.2,2.06,1.04),J),.43,false,6);
    for(int s:{-1,1}){
        V H(s*2.27,-.35,.79),Fin(s*2.01,-.49,-.68);
        Paso(Curvado(J,V(s*1.12,-.53,1.23),H),.3,false,5);
        Paso(Curvado(Fin,V(s*.92,-.25,-.52),V(.11,-.28,-1.26)),.29,true,5);
        for(int j=0;j<3;j++){
            double z=2.95-j*2.86;
            V D(s*(3.37+.98*FMath::Sin(Pi*j/2)),.02,z);
            Paso(Curvado(H,V(s*2.68,-.26,.75*z+.38),D),.138,false,6);
            Paso(Curvado(D+V(.05,.0,-.37),V(s*2.74,.0,.47*z-.42),Fin),.148,true,7);
        }
    }
    if(Ver){
        E.Rotulo(V(-1.46,-.24,1.06),TEXT("Entrada   ·   arterias pulmonares"),-1,2.75,0xB4BDFD);
        E.Rotulo(V(1.04,-.32,-.78),TEXT("Salida   ·   venas pulmonares"),1,-3.2,0xFF8D7D);
    }
}
static void Rama(FAstraDibujo& E,V O,V Dest,double R,int Nivel,int Signo,double Tiempo){
    auto P=Curvado(O,(O+Dest)*.5+V(0,.2,.24),Dest,9);
    E.Tubo(P,R,0xAD655C,15);
    if(Nivel>1)for(int i=1;i<9;i+=2)E.Bola(P[i],V(R*1.07,R*1.08,R*1.02),0xC08573,FRotator::ZeroRotator,11);
    for(auto& V0:P)V0.Y+=R;
    Flujo(E,P,Tiempo,3,Aire,R*.22);
    if(Nivel>0){
        for(int S:{-1,1}){
            double Altura=1.03+Nivel*.38;
            V Nuevo=Dest+V(Signo*1.15+S*(.75+Nivel*.31)+.22*FMath::Cos(O.X*4.9+S),S*.69+.38*FMath::Sin(1.7*O.X),-Altura+S*.28+.28*FMath::Cos(3.83*O.X));
            Rama(E,Dest,Nuevo,R*.65,Nivel-1,Signo,Tiempo*1.23);
        }
    }else{
        for(int j=0;j<4;j++)E.Bola(Dest+V((j%2-.5)*.43,j*.07,-.3-j/2*.3),V(.39,.32,.4),j%2?0xCE8373:0xBA6565,FRotator::ZeroRotator,10);
    }
}
static void Bronquios(FAstraDibujo& E,double Radio){
    const double T=E.T;
    const double PasoAire=E.Flujo.Volumen*2.13;
    E.Tubo({V(0,0,6.5),V(0,0,2.5)},.72,Tejido,22);
    for(int j=0;j<9;j++)E.Tubo(Anillo(V(0,0,2.7+j*.44),V(.73,.73,0),1.72*Pi,28,-.36*Pi),.084,0xE6BC95,7);
    Flujo(E,{V(0,.8,6.5),V(0,.8,2.5)},PasoAire,5,Aire,.09);
    for(int Signo:{-1,1})Rama(E,V(0,0,2.5),V(Signo*(Signo>0?2.76:1.81),0,Signo>0?1.45:.74),.61*Radio,3,Signo,PasoAire);
    E.Rotulo(V(.3,.8,3.5),TEXT("Tráquea"),-1,5);
    E.Rotulo(V(.0,.6,2.5),TEXT("Carina"),1,4.7);
    E.Rotulo(V(-1.45,.65,1.69),TEXT("Bronquio principal"),-1,-.6);
    E.Rotulo(V(6.,.45,-3.7),TEXT("Bronquiolos"),1,-3.2);
    E.Dato(TEXT("Calibre relativo"),Cant(Radio*100,TEXT("%"),0));E.Dato(TEXT("Flujo instantáneo"),Cant(E.Flujo.Caudal,TEXT("L/s"),2));
    const double Cerca=Curva(E.U,.16,.32)*(1.-Curva(E.U,.52,.69))+.74*Curva(E.U,.78,.99);
    E.Camara(V(-3.65*Cerca,0,-.65-2.05*Cerca),46.-16.*Cerca,-90.+8.*FMath::Sin(T*.13),4.+7.*Cerca);
}
static void Saco(FAstraDibujo& E){
    const double T=E.T;const double B=1.+.10*E.Flujo.Volumen;
    E.Tubo(Curvado(V(-7,-1,7),V(-7,-2,0),V(-2,-2,-1)),1.23,0xB1645E,28);
    for(int j=0;j<25;++j){
        double u=(j+.5)/25.,a=j*2.39996,z=1-2*u,r=FMath::Sqrt(1-z*z);
        V O=V(4.36*r*FMath::Cos(a),3.52*r*FMath::Sin(a),3.87*z)*B;
        double R=(1.5+.28*FMath::Sin(j*27.))*B;
        E.Bola(O,V(R,R*.9,R),j%3==0?0xBB5958:j%3==1?0xCC6B5C:0xD98173,FRotator::ZeroRotator,24);
        if(O.Y>-.2){
            E.Bola(O+V(0,R*.78,.1),V(.71*R,.215*R,.71*R),0x754142,FRotator::ZeroRotator,18);
            E.Tubo(Anillo(O+V(0,R*.91,.1),V(.57*R,0,.57*R)),.129,0xEDA39A,9);
            for(int k=0;k<2;k++){
                auto P=Anillo(O+V(.08,R*.77,.11),V(.73*R,.29,.77*R),Pi,21,k*Pi);
                E.Tubo(P,.07,k?0xAA3436:0x664880,7);
                Flujo(E,P,T*.12,4,0xE46B52,.093);
            }
        }
    }
    E.Rotulo(V(-5,-.1,1.6),TEXT("Conducto alveolar"),-1,4.8,Aire);
    E.Rotulo(V(2.5,3,2.1),TEXT("Entrada al alvéolo"),1,3.6);
    E.Rotulo(V(-2.6,3,-2.4),TEXT("Red capilar"),-1,-3.8,0xFF9184);
    E.Rotulo(V(3.1,2,-1.6),TEXT("Tabique compartido"),1,-2.6);
    E.Camara(V(0,0,.08),43.-4.*E.U,-95.+12*E.U,5.);
    E.Dato(TEXT("Escala"),TEXT("Microscópica"));E.Dato(TEXT("Movimiento"),TEXT("Expansión ilustrativa"));
}
// Corte esquemático de la pared, con la monocapa polar orientada hacia el líquido.
// El movimiento y el tamaño de las moléculas son ilustrativos.
static void ParedAlveolar(FAstraDibujo& E)
{
    const double T=E.T;
    const double A=Curva(T,36.,45.),Exp=Curva(T,48.,54.);
    const double F=(1.-.19*Exp*(1.-E.Flujo.Volumen));
    auto Z=[](double X){return -.36+.019*X*X;};
    const double X2=1.72;
    constexpr uint32 Oro=0xFFD479,Azul=0x70D0D9,Vino=0x844E6C;
    // Tejido de sostén y lámina basal. Dos filas de células planas cubren la cara capilar.
    TArray<V> Fluido,Base,Cap,Endo;
    for(int j=0;j<=80;++j){
        double X=-16.+.4*j;
        Cap.Add(V(X,-.45,Z(X)-2.62));
        Endo.Add(V(X,-.44,Z(X)-1.08));
        Base.Add(V(X,-.33,Z(X)-.72));
        Fluido.Add(V(X,-.13,Z(X)+.41+1.37*FMath::Exp(-.54*FMath::Square(X-X2))));
    }
    E.Capa=1;
    E.Tubo(Cap,1.5,0xAD4244,20);
    E.Capa=0;
    E.Tubo(Endo,.24,0xAE5052,12);
    E.Tubo(Base,.16,0xE2AD88,12);
    for(double X:{-12.8,-9.1,-5.15,-1.25,4.67,8.45,12.45}){
        const FRotator R(2.17*X,0,0);
        E.Bola(V(X,-.24,Z(X)-.26),V(2.08,.86,.42),0xE58B7A,R,17);
        E.Bola(V(X+.15,.49,Z(X)-.22),V(.68,.19,.23),Vino,R,14);
        E.Bola(V(X-.5,-.01,Z(X)-1.15),V(.52,.43,.22),0x742C49,R,13);
    }
    // Neumocito II, núcleo, cuerpos lamelares y microvellosidades.
    E.Bola(V(X2,-.27,.18),V(1.32,1.25,1.17),0xDDA267,FRotator::ZeroRotator,30);
    E.Bola(V(X2+.2,.78,-.05),V(.57,.32,.54),Vino,FRotator::ZeroRotator,20);
    for(int i=0;i<8;++i){
        const double Th=.18+.405*i;
        const V P=V(X2+.94*FMath::Cos(Th),.74,.12+.83*FMath::Sin(Th));
        E.Bola(P,V(.171),0xD2794B,FRotator::ZeroRotator,13);
        for(int j=0;j<3;++j)E.Tubo(Anillo(P+V(0,.11+.023*j,0),V(.14-.037*j,0,.14-.037*j),2*Pi,14),.016,Oro,5);
        const double X=X2+(i-3.5)*.19;
        E.Tubo({V(X,.04,1.14-.3*FMath::Square(X-X2)),V(X+.02,.03,1.38-.3*FMath::Square(X-X2))},.045,0xF5C586,7);
    }
    E.Capa=1;E.Tubo(Fluido,.23,0x6DCEE2,10);E.Capa=0;
    E.Tubo(Fluido,.062,Azul,10);
    // Desde la célula al líquido y a la interfaz, con liberación sucesiva.
    for(int j=0;j<5&&A>0;++j){
        double U=FMath::Frac(T*.36+j*.2);
        V P=V(X2-.62+1.08*j/4.,.57,1.05+.52*U);
        E.Bola(P,V(.1*A),Oro,FRotator::ZeroRotator,10);
    }
    for(int i=-25;i<=25;++i){
        double X=X2+.53*i*F+.045*FMath::Sin(T+i*1.34);
        double Y=Z(X)+.63+1.37*FMath::Exp(-.54*FMath::Square(X-X2));
        double Radio=.118*Curva(A*23.-FMath::Abs(i),0.,2.);
        if(Radio<.012)continue;
        V Q(X,.13,Y);
        E.Bola(Q,V(Radio),Oro,FRotator::ZeroRotator,11);
        for(int j:{-1,1})E.Tubo({Q,Q+V(j*.056,.02,.19),Q+V(j*.091+.042*FMath::Sin(T+i),0,.38)},.03,0xEDAC56,6);
    }
    for(int i=0;i<9;++i){
        const double X=-16.2+32.4*FMath::Frac(T*.037+i/9.);
        E.Hematie(V(X,.19,Z(X)-2.67),1.33,FMath::Lerp(E.Flujo.SvO2,E.Flujo.SaO2,Curva(X,-7.,8.)),
                FRotator(2.17*X,13.*FMath::Cos(T*.58+i),62.+12*FMath::Sin(T*.86+i)));
    }
    if(E.Frase<=4){
        E.Rotulo(V(-4.8,.27,Z(-4.8)),TEXT("Neumocito de tipo I"),-1,2.4);
        E.Rotulo(V(X2+.6,.55,0),TEXT("Neumocito de tipo II"),1,-1.4,Oro);
        if(E.Frase==4)E.Rotulo(V(X2-.8,.55,.65),TEXT("Cuerpos lamelares"),1,3.6,Oro);
    }else {
        E.Rotulo(V(-3.6,.14,Z(-3.6)+.85),TEXT("Surfactante"),-1,3.4,Oro);
        E.Rotulo(V(3.7,.07,Z(3.7)+.61),TEXT("Interfaz aire y líquido"),1,3.4,Azul);
    }
    E.Rotulo(V(-3.,0,Z(-3.)-2.9),TEXT("Capilar sanguíneo"),-1,-3.6,0xFF9687);
    E.Dato(TEXT("Corte del tabique"),TEXT("Ilustración celular"));
    E.Dato(TEXT("Superficie"),E.Frase<4?TEXT("Epitelio alveolar"):TEXT("Película de surfactante"),Oro);
    const double Detalle=Curva(T,39.,45.)*(1.-Curva(T,50.,57.));
    const double Sangre=Curva(T,62.,69.);
    E.Camara(V(1.6*Detalle,0,-.65+Detalle*.85-Sangre),36.-12.*Detalle-4*Sangre,-90.+5.*FMath::Sin(.26*T),6.);
}
static void Membrana(FAstraDibujo& E,bool Zoom){
    double T=E.T;
    auto YZ=[&](double X){return .32*FMath::Sin(.52*X+T*.15);};
    const double Base=Zoom?.1:-2.4;
    for(int j=0;j<4;j++){
        TArray<V> P;
        for(int i=0;i<=72;i++){
            double X=-14.+28.*i/72.;
            P.Add(V(X,-.6,Base+(j==0?-2.:1.73+.34*(j-1))+YZ(X)));
        }
        E.Tubo(P,.24,j==0?0xA55455:j==1?0xD8776D:j==2?0xEFAD8A:0xF8CAB6,13);
        for(int i=2;i<72;i+=6){
            E.Bola(P[i],V(1.2,.5,.28),j==0?0xBE6261:j==1?0xDB776D:j==2?0xE29D84:0xEFB898,FRotator::ZeroRotator,12);
            if(j==1||j==3)E.Bola(P[i]+V(.0,.39,.05),V(.47,.2,.2),j==1?0x7D4148:0xA56971,FRotator::ZeroRotator,10);
        }
    }
    TArray<V> Vaso;for(int i=0;i<=46;i++){double X=-14+28.*i/46.;Vaso.Add(V(X,.1,Base-.16+YZ(X)));}
    E.Capa=1;E.Tubo(Vaso,1.72,0xBB6359,29);E.Capa=0;
    for(int j=0;j<10;j++){
        const double X=FMath::Fmod(400.+T*(Zoom?1.09:1.55)+j*3.45,34.5)-17.25;
        const double S0=Curva(X,-8.,7.);
        E.Hematie(V(X,.67,Base+YZ(X)+.1*FMath::Sin(j+T)),1.39,FMath::Lerp(E.Flujo.SvO2,E.Flujo.SaO2,S0),FRotator(8.*FMath::Sin(T*.8+j),11.*FMath::Cos(T*.4+j),57.+18*FMath::Sin(T*.6+j)));
    }
    for(int i=0;i<62;i++){
        double a=FMath::Frac(T*.135+i*.618),X=-9.+FMath::Fmod(i*5.79,18.)+.2*FMath::Sin(T*2+i);
        bool O=i%3!=0;double H=O?1.-a:a,Z=Base+YZ(X)+.23+H*(Zoom?4.1:7.);
        double R=(.052+.031*FMath::Sin(a*Pi))*(Zoom?1.3:1.);
        V Q(X,1.3+.54*FMath::Cos(i*4.+T),Z);
        if(E.Frase<2&&!O)continue;
        E.Bola(Q,V(R),O?Aire:0xF2B976,FRotator::ZeroRotator,8);
        E.Bola(Q+V(R*1.5,0,.03),V(R),O?Aire:0xF2B976,FRotator::ZeroRotator,7);
        if(!O)E.Bola(Q-V(R*1.5,0,.03),V(R),0xE39554,FRotator::ZeroRotator,7);
    }
    if(!Zoom){
        E.Rotulo(V(-2,1,3),TEXT("Aire alveolar   ·   O₂"),-1,5.1,Aire);
        E.Rotulo(V(3,1,.02),TEXT("Epitelio y lámina basal"),1,4.);
        E.Rotulo(V(-4,1,-.8),TEXT("Endotelio capilar"),-1,.4);
        E.Rotulo(V(2,1,-2.55),TEXT("Sangre   ·   CO₂"),1,-3.,0xF2BA87);
        E.Dato(TEXT("Presión alveolar de O₂"),Cant(E.Flujo.PAO2,TEXT("mmHg"),0));
        E.Dato(TEXT("Presión arterial de CO₂"),Cant(E.Flujo.PCO2,TEXT("mmHg"),0));
    }else{
        E.Rotulo(V(0,.7,Base+1.6),TEXT("Interior del capilar"),-1,4.65);
        E.Rotulo(V(2.7,1,Base-.25),TEXT("Eritrocito"),1,-3.7,0xFF998A);
        E.Tubo({V(-5.,.5,Base-3.25),V(-2.22,.5,Base-3.25)},.032,0xE6F3EC,6);
        E.Rotulo(V(-3.65,.5,Base-3.25),TEXT("7 a 8 µm aprox."),-1,-4.4,0xE6F3EC);
        E.Dato(TEXT("Aumento ilustrativo"),TEXT("200 ×"));E.Dato(TEXT("Saturación de salida"),Cant(100*E.Flujo.SaO2,TEXT("%")));
        E.Dato(TEXT("Hemoglobina"),Cant(E.Flujo.Hb,TEXT("g/dl")));
    }
    E.Camara(V(0,0,Zoom?-.08:-.22),Zoom?34.-4.*Curva(E.U,.06,.53):41.-3.*E.U,-91.+4.*FMath::Sin(T*.12),.3);
}
static void Gemelos(FAstraDibujo& E){
    for(int s:{-1,1}){
        V O(4.65*s,0,.47);double R=3.1+.13*FMath::Cos(E.T*1.45);
        auto Cond=Curvado(O+V(s*1.,0,5.6),O+V(0,0,4.1),O+V(0,0,2.8));
        bool Bajo=s<0&&(E.Frase==1||E.Frase==2);
        E.Tubo(Cond,Bajo?.23:.62,0xCB9680,20);
        Flujo(E,Cond,E.T*(Bajo?.09:.4),Bajo?1:4,Aire,.14);
        E.Tubo(Anillo(O,V(R,0,R)),.32,0xD28975,14);
        E.Capa=1;E.Bola(O,V(R,R*.68,R),0xC58374);E.Capa=0;
        auto Cap=Anillo(O,V(R+.36,0,R+.4),1.22*Pi,44,.89*Pi);
        E.Tubo(Cap,.36,0x753447,18);
        bool Menos=s>0&&E.Frase==2;
        Flujo(E,Cap,E.T*(Menos?.04:.17),Menos?3:13,Rojo,.39);
        E.Rotulo(O,Menos?TEXT("Baja perfusión"):Bajo?TEXT("Poca ventilación"):TEXT("Intercambio"),s,4.7);
    }
    E.Dato(TEXT("Ventilación alveolar"),Cant(E.Flujo.Ventilacion,TEXT("L/min")));
    E.Dato(TEXT("Gasto cardíaco"),Cant(E.Flujo.Gasto,TEXT("L/min")));
    E.Dato(TEXT("Presión de CO₂"),Cant(E.Flujo.PCO2,TEXT("mmHg")));
}
}
void FAstraAtlas::Respiracion(){
    using namespace AstraResp;
    if(E.Id==TEXT("p_ramas")){Bronquios(E,E.Flujo.Radio);return;}
    if(E.Id==TEXT("p_saco")){if(E.Frase>=3)ParedAlveolar(E);else Saco(E);return;}
    if(E.Id==TEXT("p_hematie")&&(E.Frase==3||E.Frase==4)){AstraHemoglobina(E);return;}
    if(E.Id==TEXT("p_barrera")||E.Id==TEXT("p_hematie")){Membrana(E,E.Id==TEXT("p_hematie"));return;}
    if(E.Id==TEXT("p_equilibrio")){Gemelos(E);return;}
    if(Cap().Seccion==TEXT("patologias")){Banco();return;}
    const bool Presion=E.Id==TEXT("p_presion");
    const double Fr=FMath::Clamp(E.Flujo.Volumen/.51,0.,1.4);
    const double Tam=Presion?.038:.041;
    const V C0(0,0,170.);
    const bool VerMediastino=E.Frase<3&&!Presion;
    const bool Vasos=Capaz(TEXT("vasos"));
    const bool Macro=E.Frase>=4&&!Presion;
    const bool Corazon=Capaz(TEXT("corazon"))&&(!Grabador||VerMediastino);
    const bool Pleura=Presion&&(E.Frase==2||E.Frase==3);
    const double Despiece=E.Frase==2&&!Presion?FMath::Sin(E.Fase*Pi):0.;
    const double Torax=Presion?1.:0.;
    if(Capaz(TEXT("pulmon"))){
        E.Capa=(Macro&&Vasos&&!Corazon)?1:0;
        const TCHAR* Nombres[]={TEXT("lung_upper_lobe_right"),TEXT("lung_middle_lobe_right"),TEXT("lung_lower_lobe_right"),TEXT("lung_upper_lobe_left"),TEXT("lung_lower_lobe_left")};
        for(int i=0;i<5;++i){
            const V Hincha(Tam*(.978+.032*Fr),Tam*(.958+.045*Fr),Tam*(.94+.072*Fr));
            V Pos(Despiece*(i<3?-.4:.4),0,Despiece*(i==0||i==3?.67:i==1?.02:-.66)+(Tam-Hincha.Z)*104.);
            TC.Dibujar(E,Nombres[i],C0,Hincha,(E.Frase==2&&!Presion&&i==1)?0xFFA579:0,Pos);
        }
        E.Capa=0;
        if(Pleura){
            // Doble contorno visible en la periferia derecha. El grosor se exagera en el esquema.
            for(int j=0;j<2;j++){
                TArray<V> P;
                for(int i=0;i<=64;i++){
                    const double a=Pi*(.23+.93*i/64.);
                    P.Add(V(-2.79+(3.18+.22*j+.10*Fr)*FMath::Cos(a),.62, .22+(5.36+.21*j+.31*Fr)*FMath::Sin(a)));
                }
                E.Tubo(P,.052,j?0xF7C295:0x76C9D8,8);
                E.Rotulo(P[j?42:56],j?TEXT("Pleura parietal"):TEXT("Pleura visceral"),-1,j?2.1:-.35,j?0xF7C295:0x76C9D8);
            }
        }
    }
    TC.Dibujar(E,TEXT("trachea"),C0,V(Tam));
    if(Corazon){
        double Pulso=1.-.062*FMath::Pow(FMath::Max(0.,FMath::Sin(E.Flujo.Latido*Pi*1.85)),2.);
        TC.Dibujar(E,TEXT("heart"),C0,V(Tam*Pulso));
    }
    if(Vasos){
        TC.Dibujar(E,TEXT("pulmonary_vein"),C0,V(Tam),0xC93232);
        if(VerMediastino&&Corazon)TC.Dibujar(E,TEXT("superior_vena_cava"),C0,V(Tam),0x545D95);
        if(Macro||!Grabador||!Capaz(TEXT("pulmon")))VasosPulmonares(E,Macro);
    }
    if(E.Frase==0||Presion||Macro){
        TArray<V> Tr=Curvado(V(.14,1.8,5.3),V(.2,1.69,3.21),V(.06,.46,1.6));
        for(auto& p:Tr)p.Y+=.53;
        Flujo(E,Tr,2.14*E.Flujo.Volumen,5,Aire,.10);
    }
    if((E.Frase==0&&!Presion&&Grabador&&VistaLimpia)||Torax>.5){
        E.Capa=1;
        for(int i=2;i<=10;++i)for(const TCHAR* Pref:{TEXT("rib_right_"),TEXT("rib_left_")})
            TC.Dibujar(E,FString(Pref)+FString::FromInt(i),C0,V(Tam*(1.+.016*Fr)),0xEFD8BE);
        E.Capa=0;
    }
    if(Presion){
        Diafragma(E,Fr);
        E.Rotulo(V(5,.5,2),TEXT("Caja torácica"),1,3.1);
        if(Capaz(TEXT("pulmon")))E.Rotulo(V(-4.49,1,1.54),TEXT("Pulmón derecho"),-1,3.8);
        E.Dato(TEXT("Fase"),E.Flujo.Caudal>=0?TEXT("Inspiración"):TEXT("Espiración"));
        E.Dato(TEXT("Cambio de volumen"),Cant(E.Flujo.Volumen*1000,TEXT("ml"),0));
        E.Dato(TEXT("Flujo"),Cant(E.Flujo.Caudal,TEXT("L/s"),2));
    }else{
        E.Rotulo(V(.15,1,4.35),TEXT("Entrada   ·   tráquea"),1,5.35,Aire);
        if(E.Frase<=3&&Capaz(TEXT("pulmon"))){
            E.Rotulo(V(-3,2,2.25),E.Frase==2?TEXT("Lóbulo superior derecho"):TEXT("Pulmón derecho"),-1,3.4);
            E.Rotulo(V(4.1,.5,1),TEXT("Pulmón izquierdo"),1,-1.9);
            if(E.Frase==2)E.Rotulo(V(-4,2,-2.3),TEXT("Lóbulo medio"),-1,-3.2,0xEFAA7F);
        }
        E.Dato(TEXT("Referencia"),Macro&&Vasos?TEXT("TC + trayectos ilustrativos"):TEXT("TC   ·   s0667"));E.Dato(TEXT("Volumen corriente"),Cant(Sistema.salidas.pulmon.datos.tidal*1000,TEXT("ml"),0));
        E.Dato(TEXT("Ventilación alveolar"),Cant(E.Flujo.Ventilacion,TEXT("L/min"),2));
    }
    const double Acerca=Presion?0.:Curva(E.U,.568,.73)*(1.-Curva(E.U,.875,1.));
    E.Camara(V(.0,0,Presion?-.80:.07),Presion?49.:48.-4.*Curva(E.U,.02,.48)-11.4*Acerca,-90.+12.*FMath::Sin(E.U*Pi*2.)+27.*Acerca,Presion?6.:3.+8.*Acerca);
}

