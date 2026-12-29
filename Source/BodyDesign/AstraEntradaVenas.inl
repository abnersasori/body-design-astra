// La cámara se mueve dentro de las coordenadas del atlas. Para llegar a los
// alvéolos sí se cambia de fuente. El panel explicita ese límite de registro.
namespace RetornoVP
{
#include "AstraBronquiosDatos.inl"
#include "AstraArteriasHilioDatos.inl"
static M PrepararEntrada(int Parte,bool Posterior=false)
{
    M G;
    FRecorte Plano(0,1);
    Plano.Acceso=Parte;
    for(const FObjeto& O:Objetos)Malla(G,Plano,O);
    if(Parte==1){
        for(const auto& Ob:Bronquios){
            const int B=G.V.Num();
            // Color de lectura en la vía elegida, misma geometría a ambos lados.
            const bool Guia=Posterior?Ob.Id==1959:(Ob.Id==1955||Ob.Id==2048||Ob.Id==2049||Ob.Id==2050||Ob.Id==2051);
            const C Base=Tinta(Guia?0xFBD384:0xBD9374);
            for(int I=0;I<Ob.Numero;++I){
                const auto& P=BVert[Ob.Primero+I];
                const V X=PuntoAtlas(P),Z=NormalAtlas(P);
                G.Vertice(X,Z,Textura(X,Z,Base,Ob.Id,-1,0));
            }
            for(int I=0;I<Ob.Triangulos;++I){
                const auto& T=BCara[Ob.CaraInicial+I];
                Cara(G,B+T.A,B+T.B,B+T.D);
            }
        }
    }
    for(int K=0;K<4;++K){
        if(Parte==1&&K==1)continue;
        ConductoMedido(G,Plano.Cam,0,K,1);
    }
    return G;
}
static void Mira(V& Centro,double& Alto,V P,double H,double R)
{
    Centro=Interp(Centro,P,R);
    Alto*=FMath::Pow(H/Alto,R);
}
static void Aire(FAstraDibujo& E,double F,V& Centro,double& Alto,double& Giro,double& Elev)
{
    static const M Arbol=PrepararEntrada(1);
    if(F<4.72)Copia(E.Piel[0],Enfoque<0>(1));
    else Copia(E.Piel[0],Arbol);
    const double Rama=Paso(4.79,5.78,F),Bifurcacion=Paso(5.71,6.47,F),AlFondo=Paso(6.36,6.94,F);
    Mira(Centro,Alto,V(.53,-1.83,51.8),17.91,Paso(3.9,4.83,F));
    Mira(Centro,Alto,V(4.88,-2.36,47.21),13.8,Rama);
    Mira(Centro,Alto,V(8.38,-1.84,43.31),9.07,Bifurcacion);
    Mira(Centro,Alto,V(10.34,-.38,41.58),1.47,AlFondo);
    Giro=90.+3.1*Rama-4.1*AlFondo;
    Elev=3.5+Rama*3.4-4.3*AlFondo;
    if(F<5.2)E.Rotulo(V(.7208,-1.4553,55.1196),TEXT("Tráquea"),1,2.7,0xFFCB88);
    if(F<5.4)E.Rotulo(V(-2.9593,-2.7763,48.0531),TEXT("Bronquio derecho"),1,-.4,0xC4AC91);
    if(F<6.21)E.Rotulo(V(4.1795,-2.9047,48.2003),TEXT("Bronquio izquierdo"),-1,.9,0xFFDB93);
    if(F>=5.12&&F<6.25)E.Rotulo(V(8.6351,-4.8999,52.0998),TEXT("Pulmón izquierdo"),-1,3.4,0xE7A594);
    if(F>=5.64)E.Rotulo(V(8.79,-1.73,42.73),TEXT("Rama basal anterior"),-1,-1.9,0xFFCB88);
    if(F>=6.03)E.Rotulo(V(10.34,-.38,41.58),TEXT("Vía aérea"),1,1.8,0xFFDE92);
}
static void Retorno(FAstraDibujo& E,double F,double T,V& Centro,double& Alto,double& Giro,double& Elev)
{
    static const M Red=PrepararEntrada(2);
    auto& G=E.Piel[0];
    Copia(G,Red);
    // Confluencia de 1581 y 1580. El trayecto troncal usa el centro de las
    // secciones del vaso, con una abertura para observar el sentido del flujo.
    const double A=Paso(12.19,13.32,F),B=Paso(13.61,14.96,F);
    const double S=FMath::Lerp(1.49,3.68,A)*(1.-B)+Entrada(1)*B;
    Centro=Trayecto(1,S); Alto=3.98*FMath::Pow(2.42,A);
    Mira(Centro,Alto,Blanco(1,1),AltoPlano(1,1),Paso(14.19,15.17,F));
    Giro=83.+7.5*A; Elev=2.7-1.9*B;
    for(int J=0;J<12;++J){
        const double D=(J+FMath::Frac(T/.76))/12.;
        Flecha(G,1,.13+D*(Entrada(1)-.24),.081+.082*D,Tinta(0xC8FFF2));
    }
    const V Confluencia=Trayecto(1,1.432);
    if(F<13.41)E.Rotulo(V(11.32,2.07,39.),TEXT("Rama tributaria"),-1,-2.13,0xF8AA89);
    if(F<13.04)E.Rotulo(Confluencia,TEXT("Confluencia"),1,2.6,0xFEDE88);
    if(F>=12.91)E.Rotulo(Trayecto(1,FMath::Min(Entrada(1)-.88,S)),F<13.89?TEXT("Rama basal"):TEXT("Vena inferior izquierda"),-1,-.49,0x98F8DC);
    if(F>=13.29&&F<13.92)E.Rotulo(V(8.12,-8.17,40.7),TEXT("Lóbulo inferior"),-1,-3.,0xE7A594);
    if(F>=14.05)E.Rotulo(V(1.161,-2.741,46.392),TEXT("Aurícula izquierda"),1,2.83,0xFAC396);
}
}

void AcompanamientoArterial(FAstraDibujo& E,double F,FVector& P,double& H,double& Giro,double& Elev)
{
    using namespace RetornoVP;
    // Mismo atlas, mismo origen y unidades. 1183 y 1236 ya forman parte de
    // la raíz del pulmón. Añadir sólo los segmentos más allá de esas piezas.
    static const M Arbol=[](){
        M G=PrepararEntrada(1,true);
        for(const FObjeto& O:ArteriasHilio){
            const int B=G.V.Num();
            const bool Seguir=O.Id==1140;
            const C Base=Tinta(Seguir?0x62BAD9:0x406F90);
            for(int J=0;J<O.Numero;J++){
                const auto& Q=AHPuntos[O.Primero+J];
                const V X=PuntoAtlas(Q),Z=NormalAtlas(Q);
                G.Vertice(X,Z,Textura(X,Z,Base,O.Id,-1,0));
            }
            for(int J=0;J<O.Triangulos;J++){
                const auto& T=AHCara[O.CaraInicial+J];
                Cara(G,B+T.A,B+T.B,B+T.D);
            }
        }
        return G;
    }();
    Copia(E.Piel[0],Arbol);
    P=V(.46,-1.6,48.5);H=22.92;
    const double a=Paso(7.46,8.33,F),b=Paso(8.19,8.91,F);
    Mira(P,H,V(6.12,-2.62,46.65),12.43,a);
    Mira(P,H,V(9.52,-1.34,42.05),4.83,b);
    Giro=90.-6.7*a-15.8*b;Elev=4.2+1.6*a-2.5*b;
    // Anclas muestreadas en las superficies 1236, 2052, 1183, 1963, 1140 y 1959.
    if(F<7.99){
        E.Rotulo(V(-5.009,-3.049,46.450),TEXT("Arteria pulmonar der."),1,-2.,0x94D3F1);
        E.Rotulo(V(-2.15,-2.6497,49.1005),TEXT("Bronquio derecho"),1,.9,0xE7D9BB);
    }
    if(F<8.35){
        E.Rotulo(V(4.635,-3.4534,49.463),TEXT("Arteria pulmonar izq."),-1,2.28,0x94D3F1);
        E.Rotulo(V(4.1795,-2.9047,48.2003),TEXT("Bronquio izquierdo"),-1,-1.11,0xFFDB93);
    }
    if(F>=8.35){
        E.Rotulo(V(7.9732,-5.0952,42.1168),TEXT("Arteria basal posterior"),-1,-2.61,0x94D3F1);
        E.Rotulo(V(7.4230,-4.5890,42.0567),TEXT("Bronquio basal post."),1,-2.16,0xFFDB93);
    }
}

void Guiar(FAstraDibujo& E,int NivelActual,double Frase,double Segundos,FVector& CentroCamara,double& AltoCamara,double& GiroCamara,double& ElevacionCamara)
{
    using namespace RetornoVP;
    const int N=Nivel(NivelActual);
    const double F=Frase;
    const int S=N==1&&F>=3.&&F<4.49?0:N==1&&F>=5.&&F<5.58?2:N==1&&F>=5.58&&F<6.?3:1;
    auto& P=CentroCamara;auto& H=AltoCamara;
    P=Blanco(N,S);H=AltoPlano(N,S);GiroCamara=Orientacion(N,S);ElevacionCamara=Inclinacion(N,S);
    if(N==0){
        if(F<3.975){
            Construir(E,0,Segundos,1);
            Mira(P,H,V(2.15,-1.49,46.42),30.84,Paso(2.76,3.66,F)*(1.-Paso(3.72,3.98,F)));
            return;
        }
        if(F<9.)Aire(E,F,P,H,GiroCamara,ElevacionCamara);
        else Retorno(E,F,Segundos,P,H,GiroCamara,ElevacionCamara);
        return;
    }
    Construir(E,N,Segundos,S);
    const auto En=[&](double A,double B,double C0,double D){return Paso(A,B,F)*(1.-Paso(C0,D,F));};
    if(N==1){
        const V Izq=(PuntoVena(0)+PuntoVena(1))*.5;
        const V Der=(PuntoVena(2)+PuntoVena(3))*.5;
        Mira(P,H,V(.91,-1.98,46.23),9.56,En(.08,.85,1.65,2.37));
        Mira(P,H,Izq,9.96,En(2.69,3.6,4.54,5.43));
        Mira(P,H,Der,10.16,En(4.81,5.35,5.69,6.31));
        Mira(P,H,Interp(PuntoVena(1),Ostio(1),.38),9.47,En(9.49,10.81,11.26,12.26));
        Mira(P,H,Trayecto(1,Entrada(1)-3.41),11.1,Paso(12.95,14.71,F));
    }else if(N==2){
        const V BR(4.1795,-2.9047,48.2003),PA(3.9916,-.9542,49.1437);
        Mira(P,H,BR,9.28,En(3.32,4.45,5.7,6.83));
        Mira(P,H,Interp(BR,PA,.63),9.99,En(5.71,6.42,7.48,8.47));
        Mira(P,H,PuntoVena(1),10.71,En(7.42,8.61,9.2,10.21));
        Mira(P,H,PuntoLigamento(1,.5,.47),9.24,En(8.67,9.64,10.45,11.35));
        Mira(P,H,Interp(PuntoVena(1),BR,.37),11.42,Paso(11.56,12.45,F));
        Mira(P,H,Interp(PuntoVena(1),Ostio(1),.65),8.87,Paso(12.94,14.32,F));
    }else{
        Mira(P,H,Ostio(1),4.82,En(.33,1.43,3.27,4.35));
        Mira(P,H,Trayecto(1,Entrada(1)+.62*(Largo(1)-Entrada(1))),6.83,En(4.16,5.03,6.39,7.65));
        Mira(P,H,V(2.169,-.200,44.556),5.39,En(6.62,8.2,9.73,10.81));
    }
}
