#include "AstraAtlas.h"

// Un único sistema de referencia, el de volumen.bin en mm. Las máscaras de s0667
// solo localizan órganos y grandes vasos. La conducción y la microestructura son
// representaciones didácticas. Este archivo no crea ventanas ni controla el reloj.
namespace AstraViaCardioNativa
{
using V = FVector;
constexpr uint32 Marfil=0xF0D6AD, Cava=0x529AC9, Sangre=0xDB5447, Calido=0xF4AF7B;
constexpr uint32 Senal=0xFFDB77, Intenso=0xFFF7CA, Frio=0x74E7D6;
const V Sinusal(-37.1,19.9,160.5), UnionAV(-9.,12.,121.), Haz(8.,30.,114.);
const V Bifurca(14.,35.,113.), Muestra(61.,55.,100.);

static double Acota(double X){return FMath::Clamp(X,0.,1.);}
static double Entra(double X,double A,double B)
{
    const double T=Acota((X-A)/(B-A));
    return T*T*(3.-2.*T);
}
static double Pulso(double Tiempo,double Instante,double Ancho)
{
    const double D=(Tiempo-Instante)/Ancho;
    return D*D>=8.?0.:FMath::Exp(-D*D);
}
static uint32 Matiz(uint32 A,uint32 B,double F)
{
    const double U=Acota(F);
    auto Canal=[A,B,U](uint32 K)->uint32{
        return uint32(FMath::RoundToInt(FMath::Lerp(double((A>>K)&255u),double((B>>K)&255u),U)))<<K;
    };
    return Canal(16)|Canal(8)|Canal(0);
}
static FColor Color(uint32 RGB){return AstraColor(RGB).ToFColor(false);}

struct FMarco
{
    V Centro=V::ZeroVector;
    double S=1., D=42., Giro=-90., Alto=0., Nivel=0., Tiempo=0., Calcio=0.;
    V En(const V& P) const {return (P-Centro)*S;}
    V Tejido(const V& Q) const {return En(Muestra)+Q*S;}
    FMarco(const FAstraDibujo& E,double N)
    {
        Nivel=FMath::Clamp(N,0.,5.);
        Tiempo=Acota(E.Flujo.Latido)*60./FMath::Max(1.,E.Flujo.Frecuencia);
        Calcio=Acota((E.Flujo.Calcio-.12)/1.22);
        struct FClave {double U; V Foco; double Escala,Dist,Yaw,Pitch;};
        // La referencia de la muestra se inmoviliza antes de aumentar la escala.
        // El último punto coincide con la cámara por defecto de c_calcio.
        const FClave Claves[]={
            {0.,  {0.,4.,160.},  .049,47.,-81.,4.},
            {1.,  {17.,20.,157.},.087,48.,-61.,7.},
            {2.,  {-32.,23.,150.},.181,46.,-42.,6.},
            {3.,  {22.,26.,122.},.157,47.,-74.,4.},
            {3.45,Muestra,        .68,45.,-87.,2.},
            {4.,  Muestra,        93.,43.,-90.,.15},
            {5.,  Muestra,      7400.,42.,-90.,0.}
        };
        for(int32 I=1;I<int32(UE_ARRAY_COUNT(Claves));++I)
        {
            const FClave& A=Claves[I-1];
            const FClave& B=Claves[I];
            if(Nivel>B.U)continue;
            const double T=Entra(Nivel,A.U,B.U);
            // Reencuadrar la pared antes de ampliar evita perderla por el lateral.
            const double Pan=(A.U==3.)?Entra(Nivel,3.,3.34):T;
            Centro=A.Foco+(B.Foco-A.Foco)*Pan;
            S=A.Escala*FMath::Pow(B.Escala/A.Escala,T);
            D=FMath::Lerp(A.Dist,B.Dist,T);
            Giro=FMath::Lerp(A.Yaw,B.Yaw,T);
            Alto=FMath::Lerp(A.Pitch,B.Pitch,T);
            break;
        }
    }
};

// Recorte de una superficie sin recentrar ni redimensionar la pieza por separado.
// Las caras del borde se cortan en la intersección, incluso al recorrer hacia atrás.
template<typename FPlano,typename FTinte>
static void Pieza(FAstraAtlas& A,const FMarco& M,const FString& Id,int32 Capa,FPlano Plano,FTinte Tinte)
{
    const auto* P=A.TC.Busca(Id);
    if(!P||P->Caso!=TEXT("s0667")||P->N.Num()!=P->V.Num())return;
    FAstraPiel& G=A.E.Piel[Capa];
    const int32 Cuenta=P->V.Num();
    TArray<int32> Indice;
    TArray<double> Lado;
    Indice.SetNumUninitialized(Cuenta);
    Lado.SetNumUninitialized(Cuenta);
    for(int32 J=0;J<Cuenta;++J)
    {
        const V& Q=P->V[J];
        Lado[J]=Plano(Q);
        Indice[J]=INDEX_NONE;
        if(Lado[J]<0.)continue;
        Indice[J]=G.V.Num();
        G.Vertice(M.En(Q),P->N[J],Tinte(Q));
    }
    for(int32 I=0;I+2<P->I.Num();I+=3)
    {
        const int32* Tri=&P->I[I];
        const int32 B=Indice[Tri[0]],C=Indice[Tri[1]],D=Indice[Tri[2]];
        if(B>=0 && C>=0 && D>=0){G.Cara(B,C,D);continue;}
        if(B<0 && C<0 && D<0)continue;
        int32 Poligono[6]={},K=0;
        for(int32 J=0;J<3;++J)
        {
            const int32 X=Tri[J],Y=Tri[(J+1)%3];
            if(Indice[X]>=0)Poligono[K++]=Indice[X];
            if((Lado[X]<0.)==(Lado[Y]<0.))continue;
            const double T=Lado[X]/(Lado[X]-Lado[Y]);
            const V Q=P->V[X]+(P->V[Y]-P->V[X])*T;
            const V Normal=(P->N[X]+(P->N[Y]-P->N[X])*T).GetSafeNormal();
            Poligono[K++]=G.V.Num();
            G.Vertice(M.En(Q),Normal,Tinte(Q));
        }
        for(int32 J=2;J<K;++J)G.Cara(Poligono[0],Poligono[J-1],Poligono[J]);
    }
}

static void Torax(FAstraAtlas& A,const FMarco& M)
{
    const double N=M.Nivel;
    if(N>=.99)return;
    // Ventana anterior de pulmones y parrilla costal. La apertura va del centro
    // a los lados. El esternón se retira primero, sin desplazar la anatomía.
    const double Borde=18.+139.*Entra(N,.12,.99);
    auto Pulmon=[Borde](V Q){return FMath::Min(Q.Y-13.,FMath::Abs(Q.X)-Borde);};
    auto Hueso=[Borde](V Q){return FMath::Min(Q.Y-29.,FMath::Abs(Q.X)-Borde);};
    auto TonoPulmon=[](V){return Color(0x7AB5C6);};
    auto TonoHueso=[](V){return Color(Marfil);};
    for(const TCHAR* Key:{TEXT("lung_upper_lobe_right"),TEXT("lung_middle_lobe_right"),
                          TEXT("lung_lower_lobe_right"),TEXT("lung_upper_lobe_left"),TEXT("lung_lower_lobe_left")})
        Pieza(A,M,Key,1,Pulmon,TonoPulmon);
    for(int32 J=1;J<=10;++J)
    {
        Pieza(A,M,FString::Printf(TEXT("rib_right_%d"),J),1,Hueso,TonoHueso);
        Pieza(A,M,FString::Printf(TEXT("rib_left_%d"),J),1,Hueso,TonoHueso);
    }
    if(N<.55)
    {
        const double Cota=39.+244.*Entra(N,.05,.55);
        Pieza(A,M,TEXT("sternum"),1,[Cota](V Q){return Q.Z-Cota;},TonoHueso);
    }
}

static void Organos(FAstraAtlas& A,const FMarco& M)
{
    const double N=M.Nivel;
    if(N>=3.55)return;
    Torax(A,M);
    if(N<2.94)
    {
        // Las colas de los vasos salen de la ventana del tórax. El arco aórtico
        // y la cava superior conservan su unión con las estructuras adyacentes.
        const double Desde=70.+205.*Entra(N,2.03,2.94);
        const double Hasta=247.+29.*Entra(N,.25,.90);
        auto Ventana=[Desde,Hasta](V Q){return FMath::Min(Q.Z-Desde,Hasta-Q.Z);};
        auto Vena=[](V){return Color(Cava);};
        auto Arteria=[](V){return Color(Sangre);};
        Pieza(A,M,TEXT("superior_vena_cava"),0,Ventana,Vena);
        Pieza(A,M,TEXT("aorta"),0,Ventana,Arteria);
        if(N>.20)
        {
            const double Extra=210.*Entra(N,.20,.88);
            auto Zona=[&Ventana,Extra](V Q){
                return FMath::Min(Ventana(Q),Extra-FMath::Abs(Q.Z-227.)-5.);
            };
            Pieza(A,M,TEXT("inferior_vena_cava"),0,Zona,Vena);
            Pieza(A,M,TEXT("brachiocephalic_vein_right"),0,Zona,Vena);
            Pieza(A,M,TEXT("brachiocephalic_vein_left"),0,Zona,Vena);
            Pieza(A,M,TEXT("brachiocephalic_trunk"),0,Zona,Arteria);
            Pieza(A,M,TEXT("pulmonary_vein"),0,Zona,[](V){return Color(0xBC5C52);});
        }
    }
    const double Radio=220.*(1.-Entra(N,3.12,3.55));
    const double Apertura=195.*Entra(N,1.80,2.80);
    auto Exterior=[Apertura](V Q){return (Q-Sinusal).Size()-Apertura;};
    auto Limite=[Radio](V Q){return Radio-(Q-Muestra).Size();};
    const double Propaga=Entra(N,1.77,2.32)*(1.-Entra(N,3.1,3.37));
    // Color funcional del modelo, sin dibujar un cable entre ambos nodos.
    // La máscara 'heart' no segmenta las cavidades ni identifica el tejido nodal.
    auto Musculo=[&M,Propaga](V Q)->FColor{
        const double Atrial=Entra(Q.Z,115.,136.)*(1.-Entra(Q.Y,24.,53.));
        const double Derecha=1.-Entra(Q.X,-24.,-5.);
        const double Region=FMath::Max(Atrial,Entra(Q.Z,112.,140.)*Derecha);
        const double Onda=Pulso(M.Tiempo,.008+.00089*(Q-Sinusal).Size(),.022);
        const double Ventriculo=Pulso(M.Tiempo,.178+.00065*(Q-Bifurca).Size(),.036);
        const uint32 Base=Matiz(0xA34849,0xC46455,Entra(Q.Z,87.,179.));
        return Color(Matiz(Base,Senal,Propaga*(Onda*Region+Ventriculo*(1.-Region))));
    };
    if(N<2.80)Pieza(A,M,TEXT("heart"),0,[&](V Q){return FMath::Min(Exterior(Q),Limite(Q));},Musculo);
    if(N>1.80)Pieza(A,M,TEXT("heart"),1,[&](V Q){return FMath::Min(-Exterior(Q),Limite(Q));},Musculo);
}

// Aproximación anatómica, no tiempos de conducción medidos en s0667.
// Se interpolan los trayectos en el espacio del corazón antes de proyectarlos.
static V Curva(const TArray<V>& P,double T)
{
    const int32 Fin=P.Num()-1;
    const double X=Acota(T)*Fin;
    const int32 I=FMath::Min(FMath::FloorToInt(X),Fin-1);
    const double U=X-I;
    const V& A=P[FMath::Max(0,I-1)];
    const V& B=P[I];
    const V& C=P[I+1];
    const V& D=P[FMath::Min(Fin,I+2)];
    return B+.5*U*((C-A)+U*((2.*A-5.*B+4.*C-D)+U*(3.*(B-C)+D-A)));
}
static void Cable(FAstraDibujo& E,const FMarco& M,const TArray<V>& P,
                  double R,double T0,double T1,double Progreso,uint32 RGB)
{
    if(Progreso<=0.)return;
    const int32 Pasos=(P.Num()-1)*6;
    const double U=Acota(Progreso);
    TArray<V> Tramo;
    Tramo.Reserve(Pasos+1);
    for(int32 I=0;I<=Pasos;++I)Tramo.Add(M.En(Curva(P,U*I/Pasos)));
    const double Ancho=R*M.S*(1.-Entra(M.Nivel,3.22,3.51));
    const double Luz=Pulso(M.Tiempo,(T0+T1)*.5,.028);
    E.Tubo(Tramo,Ancho,Matiz(RGB,Intenso,Luz*.8),8);
    const double Avance=(M.Tiempo-T0)/(T1-T0);
    if(Avance>=0. && Avance<=U)
    {
        const double Brillo=Entra(Avance,0.,.12)*(1.-Entra(Avance,.84,1.));
        E.Bola(M.En(Curva(P,Avance)),V(Ancho*(1.+1.65*Brillo)),Intenso,FRotator::ZeroRotator,12);
    }
}
static void Conduccion(FAstraDibujo& E,const FMarco& M)
{
    const double N=M.Nivel;
    if(N<=1.28 || N>=3.51)return;
    E.Capa=0;
    const double Visible=Entra(N,1.28,1.84)*(1.-Entra(N,2.98,3.25));
    if(Visible>0.)
    {
        const double Ritmo=Pulso(M.Tiempo,.016,.033);
        const TArray<V> Nodo={{-34.,13.1,164.8},{-35.9,15.4,162.4},Sinusal,
                             {-39.1,23.5,157.3},{-40.6,27.2,153.8}};
        const double Ancho=Visible*(1.46+.42*Ritmo);
        Cable(E,M,Nodo,Ancho,0.,.033,1.,Senal);
        E.Bola(M.En(Sinusal),V(Ancho*1.43*M.S),Matiz(Senal,Intenso,Ritmo),FRotator::ZeroRotator,18);
        E.Capa=1;
        E.Bola(M.En(Sinusal),V((4.3+3.6*Ritmo)*M.S*Visible),Senal,FRotator::ZeroRotator,20);
        E.Capa=0;
    }
    if(N<=2.06)return;
    const double AV=Entra(N,2.06,2.40)*(1.-Entra(N,3.03,3.37));
    if(AV>0.)
    {
        const double Retardo=Entra(M.Tiempo,.057,.083)*(1.-Entra(M.Tiempo,.133,.156));
        E.Bola(M.En(UnionAV),V(3.1,2.,2.4)*(M.S*AV*(1.+.19*Retardo)),
               Matiz(0xE39A56,Intenso,Retardo),FRotator(15.,31.,0.),18);
        E.Capa=1;
        E.Bola(M.En(UnionAV),V((4.+3.*Retardo)*M.S*AV),Senal,FRotator::ZeroRotator,14);
        E.Capa=0;
    }
    const double Tronco=Entra(N,2.23,2.64);
    const double Ramas=Entra(N,2.46,2.85);
    const double Red=Entra(N,2.61,2.96);
    Cable(E,M,{UnionAV,{-.8,18.2,115.},{4.,24.,113.8},Haz,Bifurca},1.05,.145,.162,Tronco,Senal);
    const V Derecha(6.,58.,90.),Izquierda(48.,37.,87.);
    Cable(E,M,{Bifurca,{11.,49.,107.},{9.,54.,99.},Derecha},.84,.162,.183,Ramas,0xF2B270);
    Cable(E,M,{Bifurca,{28.,36.,108.},{39.,36.,102.},Izquierda},.96,.162,.183,Ramas,0xF2B270);
    if(Red<=0.)return;
    const V Punta(65.,51.,92.),Lateral(73.,47.,106.);
    Cable(E,M,{Izquierda,{56.,44.,87.},Punta,Muestra},.63,.183,.204,Red,Frio);
    Cable(E,M,{Punta,{70.,50.,98.},Lateral,{69.,44.,118.}},.48,.197,.219,Red,Frio);
    Cable(E,M,{Punta,{72.,53.,93.},{76.,54.,102.}},.35,.197,.217,Red,Frio);
    Cable(E,M,{Lateral,{73.,38.,111.},{67.,31.,117.}},.32,.212,.225,Red,Frio);
    Cable(E,M,{Izquierda,{50.,28.,97.},{57.,21.,118.}},.48,.183,.214,Red,Frio);
    Cable(E,M,{{50.,28.,97.},{46.,21.,104.},{39.,17.,116.}},.35,.197,.222,Red,Frio);
    Cable(E,M,{Muestra,{57.,57.,106.},{55.,59.,114.}},.34,.204,.222,Red,Frio);
    Cable(E,M,{Muestra,{64.,55.,109.},{62.,55.,117.}},.31,.204,.224,Red,Frio);
    Cable(E,M,{Derecha,{.5,56.,93.},{-8.,55.,100.}},.59,.183,.202,Red,Frio);
    Cable(E,M,{{.5,56.,93.},{-4.,50.,96.},{-6.,46.,107.}},.39,.194,.213,Red,Frio);
    Cable(E,M,{Derecha,{16.,60.,88.},{29.,62.,92.},{37.,59.,100.}},.53,.183,.208,Red,Frio);
    Cable(E,M,{{29.,62.,92.},{30.,65.,99.},{28.,65.,106.}},.32,.202,.216,Red,Frio);
}

// Dos escalas de haces en profundidad, ancladas a un solo punto de la pared.
// El recorte se abre desde la zona elegida, sin intercambiar escenas.
static void Haces(FAstraDibujo& E,const FMarco& M,double Paso,double Inicio,double Fin)
{
    const double N=M.Nivel;
    if(N<=Inicio || N>=Fin)return;
    const double Abertura=Entra(N,Inicio,Inicio+.21);
    const double Oscuro=Entra(N,Fin-.16,Fin);
    const double Semiancho=FMath::Min(15.6*Paso*Abertura,32./M.S);
    const double Semialto=FMath::Min(10.8*Paso*Abertura,21./M.S);
    if(Semiancho<.001 || Semialto<.001)return;
    const double Repliegue=1.-.062*M.Calcio;
    for(int32 J=-10;J<=10;++J)
    {
        const double Z=J*Paso;
        if(FMath::Abs(Z)>=Semialto)continue;
        const double L=Semiancho*FMath::Sqrt(1.-.54*FMath::Square(Z/Semialto));
        const double Grosor=.462*Paso*Entra(Semialto-FMath::Abs(Z),0.,Paso);
        const double Variacion=.5+.5*FMath::Sin(2.13*J);
        const double Activacion=Pulso(M.Tiempo,.205+.001*J,.035);
        const uint32 Fondo=Matiz(0x8A393D,0xBA5C4E,Variacion);
        const uint32 Banda=Matiz(Matiz(Fondo,Calido,Activacion*.55),0x101922,Oscuro);
        TArray<V> Eje;
        Eje.Reserve(21);
        for(int32 K=-10;K<=10;++K)
        {
            const double X=.1*K*L*Repliegue;
            const double Curvatura=Paso*.31*FMath::Sin(.24*X/Paso+.27*J);
            Eje.Add(M.Tejido(V(X,-Paso*(1.92+.14*Variacion),Z+X*.122+Curvatura)));
        }
        E.Tubo(Eje,Grosor*M.S,Banda,8);
        // Relieve de varias hebras de un mismo haz alrededor del eje central.
        for(int32 H=-1;H<=1;++H)
        {
            TArray<V> Filamento;
            Filamento.Reserve(Eje.Num());
            for(int32 K=0;K<Eje.Num();++K)
            {
                const double Giro=.61*H+.14*FMath::Sin(.57*K+.6*J);
                Filamento.Add(Eje[K]+V(0.,FMath::Cos(Giro),FMath::Sin(Giro))*(Grosor*.93*M.S));
            }
            E.Tubo(Filamento,Grosor*.105*M.S,Matiz(Banda,0xEDAB7B,.24*(1.-Oscuro)),5);
        }
    }
}

// Longitudes de referencia en µm. Al contraerse, la posición del punto examinado
// permanece fija. La longitud nominal de una célula es 100 µm y su diámetro 18 µm.
static void Miocitos(FAstraDibujo& E,const FMarco& M)
{
    if(M.Nivel<=3.71 || M.Nivel>=4.96)return;
    const double Zoom=M.S*.001;
    const double Ventana=Entra(M.Nivel,3.71,3.97);
    const double Oscuro=Entra(M.Nivel,4.46,4.96);
    const double L=1.-.092*M.Calcio;
    const double Radio=9.1/FMath::Sqrt(L);
    const double Ancho=FMath::Min(171.*Ventana,24./Zoom/L);
    const double Alto=FMath::Min(116.*Ventana,15./Zoom+Radio);
    if(Ancho<2. || Alto<1.)return;
    FAstraPiel& G=E.Piel[0];
    const V Origen=M.Tejido(V::ZeroVector);
    auto P=[Origen,Zoom](double X,double Y,double Z){return Origen+V(X,Y,Z)*Zoom;};
    constexpr int32 Caras=8;
    double Cos[Caras],Sin[Caras];
    for(int32 J=0;J<Caras;++J)
    {
        Cos[J]=FMath::Cos(2.*UE_DOUBLE_PI*J/Caras);
        Sin[J]=FMath::Sin(2.*UE_DOUBLE_PI*J/Caras);
    }
    for(int32 J=-5;J<=5;++J)
    {
        const double Z=21.*J;
        if(FMath::Abs(Z)>=Alto)continue;
        const double EscalaFila=Entra(Alto-FMath::Abs(Z),0.,8.);
        const double R=Radio*EscalaFila;
        const int32 Mitad=FMath::FloorToInt(Ancho*FMath::Sqrt(1.-.34*FMath::Square(Z/Alto)));
        if(Mitad<2 || R<.02)continue;
        auto Eje=[Z,J](double X){
            return Z+.031*X+1.18*(FMath::Sin(.042*X+.56*J)-FMath::Sin(.56*J));
        };
        const int32 Centro=(J%2==0)?-22:26;
        const double Y=-.57-R;
        const int32 Base=G.V.Num();
        const uint32 Rosa=Matiz(0xA54C48,0xDA7A67,.50+.45*FMath::Sin(3.3*J+.4));
        for(int32 I=-Mitad;I<=Mitad;++I)
        {
            const double X=I*L;
            const int32 Dist=FMath::Abs((I-Centro+550)%100-50);
            const double Disco=Entra(Dist,46.,50.);
            const double CentroNucleo=1.-Entra(Dist,3.,11.);
            const double Onda=Pulso(M.Tiempo,.206+.000084*X+.0012*J,.018);
            const double Contraste=(I%2==0)?.1:.35;
            const uint32 Tono=Matiz(Matiz(Rosa,0x652E43,Contraste),Senal,.40*Onda);
            const uint32 Borde=Matiz(0x412C44,0xF9BF7B,Onda*.75);
            const FColor C=Color(Matiz(Matiz(Tono,Borde,Disco),0x0A1420,Oscuro));
            const double CentroZ=Eje(X);
            for(int32 H=0;H<Caras;++H)
            {
                const double RLocal=R*(1.-.09*Disco+.018*FMath::Cos(.31*I+1.4*H));
                // Ventana local para mostrar el núcleo central en profundidad.
                const double Corte=H==0?CentroNucleo*R*.87:0.;
                const double Escalon=Disco*(H%2==0?.77:-.57);
                G.Vertice(P(X+Escalon,Y+RLocal*Cos[H]-Corte,CentroZ+RLocal*Sin[H]),
                          V(-.04*Sin[H],Cos[H],Sin[H]).GetSafeNormal(),C);
            }
        }
        for(int32 I=0;I<2*Mitad;++I)
        {
            const int32 B=Base+I*Caras;
            for(int32 H=0;H<Caras;++H)
            {
                const int32 X=B+H,Q=B+(H+1)%Caras;
                G.Cara(X,Q,Q+Caras);G.Cara(X,Q+Caras,X+Caras);
            }
        }
        // Núcleos y contactos. El turquesa marca las zonas de acoplamiento,
        // sin pretender resolver proteínas individuales a esta escala.
        for(int32 K=-2;K<=2;++K)
        {
            const int32 C=Centro+100*K;
            if(FMath::Abs(C)+8<Mitad)
            {
                const double X=C*L;
                const V Q=P(X,Y+.49*R,Eje(X));
                const uint32 Tono=Matiz(0x60426F,0x0A1420,Oscuro);
                E.Bola(Q,V(9.1,.37*R,.405*R)*Zoom,Tono,FRotator(2.,0.,0.),12);
                E.Bola(Q+V(1.7,.34*R,.04*R)*Zoom,V(1.52,1.,1.)*Zoom,
                       Matiz(0xAF86A7,0x0A1420,Oscuro),FRotator::ZeroRotator,7);
            }
            if(FMath::Abs(C+50)+2>=Mitad)continue;
            const double X=(C+50)*L;
            const double Luz=Pulso(M.Tiempo,.206+.000084*X+.0012*J,.016);
            for(int32 K2=-1;K2<=1;++K2)
            {
                const double T=K2*.32;
                const V Q=P(X+.4,Y+.94*R*FMath::Cos(T),Eje(X)+R*FMath::Sin(T));
                E.Bola(Q,V(1.20,.91,.86)*Zoom,Matiz(Matiz(0x589D9F,Intenso,Luz),0x0A1420,Oscuro),
                       FRotator::ZeroRotator,6);
            }
            if(J>=5 || Z+23.>=Alto || FMath::Abs(X)+19.>Mitad || (K+J)%2!=0)continue;
            E.Tubo({P(X-17.,Y,Eje(X)-1.),P(X-9.,Y,Eje(X)+7.),
                    P(X-5.,Y,Eje(X)+14.),P(X+1.,Y,Eje(X)+21.)},
                   R*.52*Zoom,Matiz(Rosa,0x0A1420,Oscuro),7);
        }
    }
}

static void Foco(FAstraDibujo& E,const FMarco& M)
{
    const double N=M.Nivel;
    const double A=Entra(N,3.04,3.25)*(1.-Entra(N,3.67,3.87));
    const double B=Entra(N,3.91,4.09)*(1.-Entra(N,4.61,4.82));
    if(A+B<.001)return;
    const double R=FMath::Max(.71,M.S*.00148);
    TArray<V> Arco;
    Arco.Reserve(49);
    for(int32 J=0;J<=48;++J)
    {
        const double T=2.*UE_DOUBLE_PI*J/48.;
        Arco.Add(M.En(Muestra)+V(R*FMath::Cos(T),.27,R*FMath::Sin(T)));
    }
    E.Tubo(Arco,.031*(A+B),Matiz(Calido,Senal,B),6);
}

static void Destino(FAstraDibujo& E,const FMarco& M)
{
    if(M.Nivel<=4.05)return;
    const FString IdPrevio=E.Id;
    const int32 FrasePrevia=E.Frase;
    const double FasePrevia=E.Fase;
    const int32 V0=E.Piel[0].V.Num(),V1=E.Piel[1].V.Num();
    const int32 R0=E.Rotulos.Num(),D0=E.Valores.Num();
    E.Capa=0;
    E.Id=TEXT("c_calcio");
    E.Frase=0;
    E.Fase=0.;
    AstraCardio(E);
    E.Id=IdPrevio;
    E.Frase=FrasePrevia;
    E.Fase=FasePrevia;
    if(M.Nivel>=5.)return;
    // Al entrar en el diagrama se amplía el sarcómero señalado. No se modifican
    // ni el tejido anterior ni la simulación de calcio. La escala final es 1.
    const double K=M.S/7400.;
    for(int32 J=V0;J<E.Piel[0].V.Num();++J)E.Piel[0].V[J]*=K;
    for(int32 J=V1;J<E.Piel[1].V.Num();++J)E.Piel[1].V[J]*=K;
    if(M.Nivel<4.75)
    {
        E.Rotulos.SetNum(R0,EAllowShrinking::No);
        E.Valores.SetNum(D0,EAllowShrinking::No);
    }
    else
    {
        for(int32 J=R0;J<E.Rotulos.Num();++J)E.Rotulos[J].Ancla*=K;
    }
}

static void Referencias(FAstraDibujo& E,const FMarco& M)
{
    const double N=M.Nivel;
    if(N>=4.75)return;
    if(N<.31)
    {
        E.Rotulo(M.En({-86.9,54.7,188.1}),TEXT("Pulmón derecho"),-1,4.,Frio);
        E.Rotulo(M.En({-93.7,63.,156.8}),TEXT("Costilla"),-1,-2.4,Marfil);
        E.Rotulo(M.En({3.2,87.,193.2}),TEXT("Esternón"),1,5.2,Marfil);
        E.Rotulo(M.En({46.6,57.5,137.5}),TEXT("Corazón"),1,-2.7,Calido);
    }
    else if(N<1.42)
    {
        E.Rotulo(M.En({-33.7,20.9,203.5}),TEXT("Vena cava superior"),-1,4.6,Frio);
        E.Rotulo(M.En({-.1,53.3,201.8}),TEXT("Aorta"),1,5.3,Calido);
        E.Rotulo(M.En({43.6,68.3,113.2}),TEXT("Corazón"),1,-2.7,Calido);
        if(N>.77)E.Rotulo(M.En({-19.6,-.7,100.}),TEXT("Vena cava inferior"),-1,-4.4,Frio);
    }
    else if(N<2.28)
    {
        E.Rotulo(M.En({-28.4,21.8,177.8}),TEXT("Vena cava superior"),-1,5.3,Frio);
        E.Rotulo(M.En(Sinusal),TEXT("Nodo sinusal · esquema"),1,3.4,Senal);
        E.Rotulo(M.En({-44.9,36.9,132.7}),TEXT("Aurícula derecha"),-1,-3.3,Calido);
    }
    else if(N<2.80)
    {
        E.Rotulo(M.En(Sinusal),TEXT("Nodo sinusal"),-1,4.7,Senal);
        E.Rotulo(M.En(UnionAV),TEXT("Nodo auriculoventricular"),-1,-2.5,Senal);
        if(N>2.49)E.Rotulo(M.En(Haz),TEXT("Haz de His"),1,-2.9,Calido);
    }
    else if(N<3.13)
    {
        E.Rotulo(M.En(UnionAV),TEXT("Nodo auriculoventricular"),-1,4.8,Senal);
        E.Rotulo(M.En({11.,49.,107.}),TEXT("Rama derecha"),-1,-3.5,Calido);
        E.Rotulo(M.En({39.,36.,102.}),TEXT("Rama izquierda"),1,2.2,Calido);
        E.Rotulo(M.En(Muestra),TEXT("Fibras de Purkinje"),1,-3.9,Frio);
    }
    else if(N<3.43)
    {
        E.Rotulo(M.En(Muestra),TEXT("Pared ventricular izquierda"),1,3.1,Senal);
        E.Rotulo(M.En({57.,57.,106.}),TEXT("Red de Purkinje"),-1,4.2,Frio);
    }
    else if(N<3.89)
    {
        const double Paso=N<3.65?1.18:.139;
        E.Rotulo(M.Tejido({-5.*Paso,-1.54*Paso,1.6*Paso}),TEXT("Haces del miocardio"),-1,3.4,Calido);
        E.Rotulo(M.En(Muestra),TEXT("Zona ampliada"),1,-3.2,Senal);
    }
    else if(N<4.28)
    {
        const double L=.001*(1.-.092*M.Calcio);
        E.Rotulo(M.Tejido({28.*L,-.001,.0019}),TEXT("Disco intercalar"),1,4.2,Frio);
        E.Rotulo(M.Tejido({-22.*L,-.004,-.0015}),TEXT("Núcleo · corte"),-1,-3.6,0xDEA7C4);
        E.Rotulo(M.Tejido({-21.*L,-.001,.041}),TEXT("Cardiomiocito"),-1,4.4,Calido);
        E.Rotulo(M.En(Muestra),TEXT("Sarcómero"),1,-3.4,Senal);
    }
    else
    {
        E.Rotulo(M.En(Muestra),TEXT("Sarcómero · ampliación"),1,-3.6,Senal);
        if(N>4.52)E.Rotulo(V(-1.7,0.,2.4)*(M.S/7400.),TEXT("Túbulo transversal"),-1,4.3,Calido);
    }

    if(N<1.42)
    {
        E.Dato(TEXT("Tomografía"),TEXT("s0667 · tórax"));
        E.Dato(TEXT("Escala"),TEXT("Común a los órganos"),Marfil);
    }
    else if(N<3.40)
    {
        E.Dato(TEXT("Contorno del corazón"),TEXT("TC · s0667"));
        E.Dato(TEXT("Conducción"),TEXT("Modelo ilustrativo"),Senal);
        E.Dato(TEXT("Ritmo del modelo"),FString::Printf(TEXT("%.0f latidos/min"),E.Flujo.Frecuencia),Frio);
    }
    else
    {
        E.Dato(TEXT("Microestructura"),TEXT("Representación 3D"),Calido);
        if(N>=3.87 && N<4.35)E.Dato(TEXT("Célula en reposo"),TEXT("≈ 100 µm de largo"),Frio);
        if(N>=4.35)E.Dato(TEXT("Sarcómero en reposo"),TEXT("≈ 2 µm de largo"),Senal);
    }
}

static void Pintar(FAstraAtlas& A,double Nivel)
{
    FAstraDibujo& E=A.E;
    const FMarco M(E,Nivel);
    E.Capa=0;
    E.Camara(V::ZeroVector,M.D,M.Giro,M.Alto);
    Organos(A,M);
    Conduccion(E,M);
    Haces(E,M,1.18,3.18,3.85);
    Haces(E,M,.139,3.48,4.17);
    Miocitos(E,M);
    Foco(E,M);
    Destino(E,M);
    Referencias(E,M);
    E.Capa=0;
}
}

void AstraViaCardio(FAstraAtlas& A,double Nivel)
{
    AstraViaCardioNativa::Pintar(A,Nivel);
}

