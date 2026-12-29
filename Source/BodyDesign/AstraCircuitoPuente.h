#pragma once
#include <cmath>

// Circuito docente torácica interna izquierda -> descendente anterior.
// Presión en mmHg, tiempo en s y caudal con signo en mL/min. Las conductancias
// relativas NO son porcentajes de estenosis. No contiene registros de pacientes.
// Serie de un ciclo periódico resuelto completo al cambiar los mandos. Sin estado global.
namespace AstraCircuitoPuente
{
inline constexpr int N=200;
inline constexpr double Periodo=.8, Paso=Periodo/N;
inline constexpr double CierreMitral=.174,AperturaAortica=.261,CierreAortica=.452,AperturaMitral=.573;
inline constexpr double PresionMin=0.,PresionMax=135.;

struct Entrada
{
    double Presion=95.;   // media en el origen del injerto, independiente de la aorta de referencia
    double Nativa=.15;   // conductancia de la coronaria nativa dividida por la de referencia [0,1]
    double Puente=1.;    // conductancia del injerto dividida por la de referencia [0,1]. 0 lo desconecta
};
inline constexpr Entrada Casos[4]={{95.,.15,1.},{62.,.15,1.},{95.,1.,1.},{95.,.15,.08}};

struct Muestra
{
    double T=0.,Origen=0.,Aorta=0.,Distal=0.,Externa=0.;
    double QPuente=0.,QNativa=0.,QLecho=0.;
    double Reservorio=0.,QSalida=0.;   // presión del compartimento distensible y eflujo
};

namespace Interno
{
inline double Limitar(double X,double A,double B) {return X<A?A:X>B?B:X;}
inline double Finito(double X,double Alternativa) {return std::isfinite(X)?X:Alternativa;}
inline double Interpolar(double A,double B,double U) {return A+(B-A)*U;}
struct Fase
{
    double T,U;
    int I,J;
    explicit Fase(double Segundos)
    {
        T=std::fmod(Finito(Segundos,0.),Periodo);
        if(T<0.) T+=Periodo;
        if(T>=Periodo) T=0.;
        const double Pos=T/Paso;
        I=Pos>=N?N-1:int(Pos);
        J=I+1==N?0:I+1;U=Pos-I;
    }
};

// Reloj basal de AstraLatido::Ciclo::Resolver({}) a 4 ms. La tabla se puede
// contrastar con reloj.cpp. Son presiones sintéticas y acortamiento por volumen.
// Las cuatro marcas valvulares proceden de los cruces de flujo a resolución de 1 ms.
struct Referencia {double Aorta,VI,Acortamiento;};
inline constexpr Referencia Base[N]={
    {89.30445140, 5.12282096, 0.38422919},
    {89.08004512, 5.14427723, 0.37884358},
    {88.85624365, 5.16552022, 0.37351150},
    {88.63304537, 5.18655375, 0.36823200},
    {88.41044866, 5.20738140, 0.36300417},
    {88.18845193, 5.22800655, 0.35782717},
    {87.96705357, 5.24843239, 0.35270021},
    {87.74625198, 5.26866193, 0.34762251},
    {87.52604556, 5.28869804, 0.34259336},
    {87.30643274, 5.30854344, 0.33761209},
    {87.08741192, 5.32820073, 0.33267802},
    {86.86898153, 5.34776750, 0.32776668},
    {86.65114007, 5.36813432, 0.32265453},
    {86.43388619, 5.39047909, 0.31704590},
    {86.21721877, 5.41580605, 0.31068873},
    {86.00113679, 5.44492454, 0.30337987},
    {85.78563941, 5.47843031, 0.29496978},
    {85.57072588, 5.51668996, 0.28536645},
    {85.35639551, 5.55983210, 0.27453759},
    {85.14264767, 5.60774843, 0.26251040},
    {84.92948171, 5.66010624, 0.24936837},
    {84.71689697, 5.71637294, 0.23524520},
    {84.50489273, 5.77585133, 0.22031588},
    {84.29346817, 5.83772323, 0.20478577},
    {84.08262236, 5.90109794, 0.18887846},
    {83.87235424, 5.96506151, 0.17282334},
    {83.66266261, 6.02872285, 0.15684408},
    {83.45354615, 6.09125329, 0.14114868},
    {83.24500337, 6.15191710, 0.12592182},
    {83.03703268, 6.21009173, 0.11131975},
    {82.82963235, 6.26527764, 0.09746785},
    {82.62280056, 6.31709875, 0.08446054},
    {82.41653541, 6.36529510, 0.07236306},
    {82.21083493, 6.40970987, 0.06121477},
    {82.00569709, 6.45027300, 0.05103325},
    {81.80111983, 6.48698330, 0.04181882},
    {81.59710108, 6.51989069, 0.03355893},
    {81.39363874, 6.54908026, 0.02623223},
    {81.19073071, 6.57468698, 0.01980483},
    {80.98837491, 6.59690000, 0.01422927},
    {80.78656929, 6.61589433, 0.00946162},
    {80.58531180, 6.63182239, 0.00546361},
    {80.38460041, 6.65340365, 0.00220690},
    {80.18443312, 6.86827512, 0.00017213},
    {79.98480796, 7.35105212, 0.00000000},
    {79.78572299, 8.10743660, 0.00000000},
    {79.58717636, 9.13660236, 0.00000000},
    {79.38916625, 10.43646190, 0.00000000},
    {79.19169080, 12.00437869, 0.00000000},
    {78.99474807, 13.83717248, 0.00000000},
    {78.79833611, 15.93112576, 0.00000000},
    {78.60245292, 18.28199132, 0.00000000},
    {78.40709650, 20.88500083, 0.00000000},
    {78.21226479, 23.73487453, 0.00000000},
    {78.01795579, 26.82583196, 0.00000000},
    {77.82416746, 30.15160364, 0.00000000},
    {77.63089780, 33.70544381, 0.00000000},
    {77.43814484, 37.48014414, 0.00000000},
    {77.24590666, 41.46804829, 0.00000000},
    {77.05418139, 45.66106749, 0.00000000},
    {76.86296722, 50.05069694, 0.00000000},
    {76.67226245, 54.62803302, 0.00000000},
    {76.48206544, 59.38379140, 0.00000000},
    {76.29237467, 64.30832586, 0.00000000},
    {76.10318873, 69.39164783, 0.00000000},
    {75.91450634, 74.62344667, 0.00000000},
    {76.16133822, 79.55902858, 0.00906267},
    {77.46894211, 83.42913223, 0.04025500},
    {79.34579536, 86.55329946, 0.08339027},
    {81.47576920, 89.17194399, 0.13190962},
    {83.67915705, 91.43973144, 0.18208059},
    {85.85732531, 93.45428137, 0.23185087},
    {87.95869379, 95.27646712, 0.28014358},
    {89.95833173, 96.94420876, 0.32643456},
    {91.84601826, 98.48149179, 0.37050492},
    {93.61942509, 99.90404970, 0.41229975},
    {95.28031574, 101.22281867, 0.45184934},
    {96.83247431, 102.44596688, 0.48922619},
    {98.28060017, 103.58004846, 0.52452211},
    {99.62972909, 104.63064051, 0.55783618},
    {100.88493504, 105.60268641, 0.58926858},
    {102.05117907, 106.50067836, 0.61891740},
    {103.13323432, 107.32875491, 0.64687712},
    {104.13565052, 108.09075507, 0.67323780},
    {105.06273914, 108.79025098, 0.69808483},
    {105.91856953, 109.43057010, 0.72149877},
    {106.70697134, 110.01481234, 0.74355542},
    {107.43154040, 110.54586465, 0.76432592},
    {108.09564666, 111.02641414, 0.78387691},
    {108.70244343, 111.45896025, 0.80227070},
    {109.25487724, 111.84582612, 0.81956547},
    {109.75569791, 112.18916926, 0.83581547},
    {110.20746877, 112.49099150, 0.85107121},
    {110.61257662, 112.75314840, 0.86537967},
    {110.97324146, 112.97735787, 0.87878448},
    {111.29152579, 113.16520829, 0.89132613},
    {111.56934350, 113.31816596, 0.90304212},
    {111.80846830, 113.43758205, 0.91396712},
    {112.01054160, 113.52469891, 0.92413316},
    {112.17707996, 113.58065595, 0.93356977},
    {112.30948195, 113.60649501, 0.94230407},
    {112.40903459, 113.60316517, 0.95036098},
    {112.47691923, 113.57152726, 0.95776326},
    {112.51421707, 113.51235784, 0.96453164},
    {112.52191407, 113.42635282, 0.97068496},
    {112.50090559, 113.31413070, 0.97624020},
    {112.45200052, 113.17623543, 0.98121261},
    {112.37592500, 113.01313898, 0.98561572},
    {112.27332583, 112.82524351, 0.98946150},
    {112.14477344, 112.61288326, 0.99276034},
    {111.99076459, 112.37632617, 0.99552111},
    {111.81172466, 112.11577515, 0.99775124},
    {111.60645652, 111.80141856, 0.99942440},
    {111.34909331, 111.31283722, 1.00000000},
    {111.06483809, 110.53041423, 1.00000000},
    {110.78135971, 109.36383156, 1.00000000},
    {110.49865616, 107.82149447, 1.00000000},
    {110.21672542, 105.91451553, 1.00000000},
    {109.93556547, 103.65663456, 1.00000000},
    {109.65517431, 101.06411965, 1.00000000},
    {109.37554993, 98.15564993, 1.00000000},
    {109.09669033, 94.95218099, 1.00000000},
    {108.81859351, 91.47679390, 1.00000000},
    {108.54125748, 87.75452890, 1.00000000},
    {108.26468024, 83.81220500, 1.00000000},
    {107.98885981, 79.67822673, 1.00000000},
    {107.71379420, 75.38237949, 1.00000000},
    {107.43948143, 70.95561498, 1.00000000},
    {107.16591952, 66.42982811, 1.00000000},
    {106.89310650, 61.83762731, 1.00000000},
    {106.62104040, 57.21209946, 1.00000000},
    {106.34971925, 52.58657162, 1.00000000},
    {106.07914109, 47.99437081, 1.00000000},
    {105.80930396, 43.46858395, 1.00000000},
    {105.54020591, 39.04181943, 1.00000000},
    {105.27184498, 34.74597220, 1.00000000},
    {105.00421922, 30.61199392, 1.00000000},
    {104.73732669, 26.66967002, 1.00000000},
    {104.47116545, 22.94740502, 1.00000000},
    {104.20573356, 19.47201793, 1.00000000},
    {103.94102905, 16.26854899, 1.00000000},
    {103.67704977, 13.36007928, 1.00000000},
    {103.41379343, 10.76756437, 1.00000000},
    {103.15125759, 8.50968340, 1.00000000},
    {102.88943973, 6.65887281, 0.99429973},
    {102.62833724, 5.21799283, 0.97912772},
    {102.36794748, 4.14151104, 0.95736897},
    {102.10826778, 3.42906961, 0.93157684},
    {101.84929549, 3.10738186, 0.90421160},
    {101.59102798, 3.15680970, 0.87770613},
    {101.33346268, 3.25441362, 0.85320714},
    {101.07659708, 3.34467194, 0.83055193},
    {100.82042874, 3.42836703, 0.80954412},
    {100.56495528, 3.50619478, 0.79000903},
    {100.31017436, 3.57877417, 0.77179131},
    {100.05608369, 3.64665584, 0.75475273},
    {99.80268103, 3.71032963, 0.73877034},
    {99.54996417, 3.77023133, 0.72373477},
    {99.29793097, 3.82674870, 0.70954868},
    {99.04657928, 3.88022676, 0.69612546},
    {98.79590701, 3.93097256, 0.68338806},
    {98.54591209, 3.97925938, 0.67126787},
    {98.29659250, 4.02533045, 0.65970384},
    {98.04794620, 4.06940234, 0.64864161},
    {97.79997123, 4.11166784, 0.63803280},
    {97.55266560, 4.15229866, 0.62783429},
    {97.30602739, 4.19144772, 0.61800772},
    {97.06005465, 4.22925126, 0.60851887},
    {96.81474548, 4.26583069, 0.59933729},
    {96.57009800, 4.30129421, 0.59043580},
    {96.32611033, 4.33573828, 0.58179019},
    {96.08278060, 4.36924894, 0.57337888},
    {95.84010698, 4.40190294, 0.56518259},
    {95.59808763, 4.43376877, 0.55718414},
    {95.35672072, 4.46490759, 0.54936816},
    {95.11600446, 4.49537402, 0.54172096},
    {94.87593704, 4.52521689, 0.53423028},
    {94.63651668, 4.55447985, 0.52688516},
    {94.39774160, 4.58320196, 0.51967579},
    {94.15961003, 4.61141819, 0.51259340},
    {93.92212022, 4.63915987, 0.50563012},
    {93.68527041, 4.66645511, 0.49877890},
    {93.44905887, 4.69332911, 0.49203342},
    {93.21348386, 4.71980454, 0.48538798},
    {92.97854365, 4.74590178, 0.47883746},
    {92.74423652, 4.77163917, 0.47237727},
    {92.51056078, 4.79703324, 0.46600325},
    {92.27751470, 4.82209894, 0.45971166},
    {92.04509660, 4.84684976, 0.45349910},
    {91.81330477, 4.87129791, 0.44736252},
    {91.58213754, 4.89545449, 0.44129911},
    {91.35159323, 4.91932957, 0.43530637},
    {91.12167017, 4.94293231, 0.42938199},
    {90.89236667, 4.96627108, 0.42352386},
    {90.66368109, 4.98935352, 0.41773007},
    {90.43561177, 5.01218665, 0.41199886},
    {90.20815705, 5.03477689, 0.40632862},
    {89.98131529, 5.05713017, 0.40071785},
    {89.75508486, 5.07925196, 0.39516519},
    {89.52946410, 5.10114733, 0.38966936},
};
inline constexpr double MediaAortica()
{
    double Suma=0.;
    for(const Referencia& M:Base) Suma+=M.Aorta;
    return Suma/N;
}
inline constexpr double Normalizar=95./MediaAortica();

// Conductancias ilustrativas en (mL/min)/mmHg y distensibilidad en mL/mmHg.
// Ga enlaza la unión con el reservorio coronario. Gv comunica ese reservorio
// con un lecho comprimible. La resistencia al colapso se idealiza como presión de cierre.
inline constexpr double GpMax=3.6,GnMax=9.,Ga=3.,Gv=1.45,Distensibilidad=.0014,Pv=6.;
inline constexpr double Compresion=.86,Amplitud=.83;
inline constexpr double SemiPaso=Paso/(120.*Distensibilidad); // dt/(2*60*C), para caudales en minutos

// Área positiva exacta de un tramo lineal. Separar los dos signos evita que
// un flujo retrógrado infle artificialmente la fracción diastólica anterógrada.
inline double Positiva(double X,double Y)
{
    if(X<=0. && Y<=0.) return 0.;
    if(X>=0. && Y>=0.) return .5*(X+Y);
    return X>0.?.5*X*X/(X-Y):.5*Y*Y/(Y-X);
}
inline double AntesDe(double X,double Y,double U)
{
    U=Limitar(U,0.,1.);
    return U*Positiva(X,Interpolar(X,Y,U));
}
} // Interno

// Factor de contracción volumétrica del VI. 0 al final del llenado y 1 al final de la eyección.
inline double Contraccion(double Segundos)
{
    const Interno::Fase F(Segundos);
    if(F.T>=CierreMitral && F.T<=AperturaAortica) return 0.;
    if(F.T>=CierreAortica && F.T<=AperturaMitral) return 1.;
    return Interno::Interpolar(Interno::Base[F.I].Acortamiento,Interno::Base[F.J].Acortamiento,F.U);
}
inline bool EsDiastole(double Segundos)
{
    const double T=Interno::Fase(Segundos).T;
    return T<CierreMitral || T>=CierreAortica;
}
struct Serie
{
    Muestra P[N]{};
    double Media=0.,IndicePI=0.,Minimo=0.,Maximo=0.;
    double Diastolica=0.,Retrogrado=0.; // porcentajes de volumen, ver denominadores en Resolver
    bool PIValido=false,DiastolicaValida=false,RetrogradoValido=false;
    double MediaLecho=0.,MediaNativa=0.,MediaDistal=0.;
    Muestra En(double Segundos) const
    {
        const Interno::Fase F(Segundos);
        const Muestra& X=P[F.I];const Muestra& Y=P[F.J];
        auto Mezcla=[&](double a,double b){return Interno::Interpolar(a,b,F.U);};
        return {F.T,Mezcla(X.Origen,Y.Origen),Mezcla(X.Aorta,Y.Aorta),
                Mezcla(X.Distal,Y.Distal),Mezcla(X.Externa,Y.Externa),
                Mezcla(X.QPuente,Y.QPuente),Mezcla(X.QNativa,Y.QNativa),Mezcla(X.QLecho,Y.QLecho),
                Mezcla(X.Reservorio,Y.Reservorio),Mezcla(X.QSalida,Y.QSalida)};
    }
};

// Tres condiciones de contorno separadas. La llamada de un argumento conserva el ensayo histórico.
inline Serie Resolver(Entrada E={},double PAorta=95.,double PSalida=6.,const Interno::Referencia* cicloVinculado=nullptr)
{
    using namespace Interno;
    Serie S{};
    const double mediaCentral=Limitar(Finito(PAorta,95.),40.,155.);
    const double presionVenosa=Limitar(Finito(PSalida,Pv),0.,30.);
    const double Presion=Limitar(Finito(E.Presion,Entrada{}.Presion),PresionMin,PresionMax);
    const double Gn=GnMax*Limitar(Finito(E.Nativa,Entrada{}.Nativa),0.,1.);
    const double Gp=GpMax*Limitar(Finito(E.Puente,Entrada{}.Puente),0.,1.);
    const double G=Gn+Gp,Ge=Ga*G/(Ga+G);
    double Aporte[N]{};
    for(int I=0;I<N;++I)
    {
        Muestra& M=S.P[I];
        M.T=I*Paso;
        M.Aorta=cicloVinculado?cicloVinculado[I].Aorta:Base[I].Aorta*Normalizar*(mediaCentral/95.);
        // La onda en el origen torácico se retrasa 14 ms y se amortigua.
        // El retardo y la amplitud son supuestos del ejemplo, sin calibración clínica.
        const double Onda=.5*(Base[(I+N-4)%N].Aorta+Base[(I+N-3)%N].Aorta)*Normalizar;
        const double relacion=cicloVinculado?.5*(cicloVinculado[(I+N-4)%N].Aorta+cicloVinculado[(I+N-3)%N].Aorta)/mediaCentral:Onda/95.;
        M.Origen=Presion*(1.+Amplitud*(relacion-1.));
        M.Externa=std::fmax(presionVenosa,Compresion*(cicloVinculado?cicloVinculado[I].VI:Base[I].VI));
        Aporte[I]=(Gn*M.Aorta+Gp*M.Origen)*Ga/(Ga+G);
    }
    // Eliminar algebraicamente la presión de la unión deja una sola incógnita
    // dinámica X, la presión en el reservorio. 60*C*dX/dt = QLecho - QSalida.
    // Regla trapezoidal implícita por intervalos. La salida distal no aspira
    // sangre desde las venas si predomina la compresión. Ambas entradas sí admiten inversión.
    const double Den=1.+SemiPaso*Ge;
    auto PasoPresion=[&](double X,int I,int J)
    {
        const double Salida=Gv*std::fmax(X-S.P[I].Externa,0.);
        const double B=X+SemiPaso*(Aporte[I]-Ge*X-Salida+Aporte[J]);
        const double Ext=S.P[J].Externa;
        return B<=Den*Ext?B/Den:(B+SemiPaso*Gv*Ext)/(Den+SemiPaso*Gv);
    };
    // Punto fijo de un ciclo completo. Acotado por las fuentes y sin mezclar
    // un ajuste de los mandos con estados transitorios del ajuste anterior.
    double X0=presionVenosa;
    if(G>0.)
    {
        double Inf=0.,Sup=0.;
        for(const auto& M:S.P) Sup=std::fmax(Sup,std::fmax(Gp>0.?M.Origen:0.,Gn>0.?M.Aorta:0.));
        for(int K=0;K<48;++K)
        {
            const double Inicio=.5*(Inf+Sup);
            double Fin=Inicio;
            for(int I=0;I<N;++I) Fin=PasoPresion(Fin,I,(I+1)%N);
            if(Fin>Inicio) Inf=Inicio;
            else Sup=Inicio;
        }
        X0=.5*(Inf+Sup);
    }
    for(int I=0;I<N;++I)
    {
        Muestra& M=S.P[I];
        M.Reservorio=X0;
        M.Distal=(Gn*M.Aorta+Gp*M.Origen+Ga*X0)/(Ga+G);
        M.QPuente=Gp>0.?Gp*(M.Origen-M.Distal):0.;
        M.QNativa=Gn>0.?Gn*(M.Aorta-M.Distal):0.;
        M.QLecho=M.QPuente+M.QNativa; // entrada firmada al lecho, con almacenamiento transitorio
        M.QSalida=Gv*std::fmax(X0-M.Externa,0.);
        S.Media+=M.QPuente;S.MediaNativa+=M.QNativa;S.MediaLecho+=M.QLecho;
        S.MediaDistal+=M.Distal;
        if(I==0 || M.QPuente>S.Maximo) S.Maximo=M.QPuente;
        if(I==0 || M.QPuente<S.Minimo) S.Minimo=M.QPuente;
        X0=PasoPresion(X0,I,(I+1)%N);
    }
    S.Media/=N;S.MediaNativa/=N;S.MediaLecho/=N;S.MediaDistal/=N;
    // Las áreas se expresan en pasos de 4 ms. El factor común dt/60 se cancela.
    double Directo=0.,Inverso=0.,Diast=0.;
    for(int I=0;I<N;++I)
    {
        const double X=S.P[I].QPuente,Y=S.P[(I+1)%N].QPuente;
        const double Pos=Positiva(X,Y);
        Directo+=Pos;
        Inverso+=Positiva(-X,-Y);
        Diast+=AntesDe(X,Y,CierreMitral/Paso-I)+(Pos-AntesDe(X,Y,CierreAortica/Paso-I));
    }
    // Tolerancia de redondeo para no dividir por cero. Ningún umbral clínico.
    constexpr double Epsilon=1.e-8;
    const double Pico=std::fmax(1.,std::fmax(S.Maximo,-S.Minimo));
    S.PIValido=S.Media>Epsilon*Pico;
    if(S.PIValido) S.IndicePI=(S.Maximo-S.Minimo)/S.Media;
    S.DiastolicaValida=Directo>Epsilon*N;
    if(S.DiastolicaValida) S.Diastolica=Limitar(100.*Diast/Directo,0.,100.);
    S.RetrogradoValido=(Directo+Inverso)>Epsilon*N;
    if(S.RetrogradoValido) S.Retrogrado=Limitar(100.*Inverso/(Directo+Inverso),0.,100.);
    return S;
}
} // AstraCircuitoPuente
