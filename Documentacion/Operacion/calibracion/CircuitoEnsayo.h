#pragma once
// Generado por preparar.py. Exclusivo del ensayo con resúmenes publicados.
#include "AstraCircuitoPuente_base.h"

namespace EnsayoTTFM
{
using namespace AstraCircuitoPuente;
struct Condiciones
{
    double PAM=95.,Frecuencia=75.,FactorVI=1.;
    bool Transmural=false;
};
struct SerieEnsayo : Serie
{
    double FactorTiempo=1.;
    Muestra En(double Segundos) const
    {
        Muestra M=Serie::En(Segundos/FactorTiempo);
        M.T*=FactorTiempo;
        return M;
    }
};

inline SerieEnsayo Simular(Entrada E, Condiciones C={})
{
    using namespace Interno;
    SerieEnsayo S{};
    S.FactorTiempo=75./C.Frecuencia;
    const double dtIntegracion=SemiPaso*S.FactorTiempo;
    const double Escala=C.PAM/95.;
    const double Presion=Limitar(Finito(E.Presion,Entrada{}.Presion),PresionMin,PresionMax);
    const double Gn=GnMax*Limitar(Finito(E.Nativa,Entrada{}.Nativa),0.,1.);
    const double Gp=GpMax*Limitar(Finito(E.Puente,Entrada{}.Puente),0.,1.);
    const double G=Gn+Gp,Ge=Ga*G/(Ga+G);
    double Aporte[N]{};
    for(int I=0;I<N;++I)
    {
        Muestra& M=S.P[I];
        M.T=I*Paso*S.FactorTiempo;
        M.Aorta=Base[I].Aorta*Normalizar*Escala;
        // La onda en el origen torácico conserva el desfase de 3,5 muestras y se amortigua.
        // El retardo y la amplitud son supuestos del ejemplo, sin calibración clínica.
        const double Onda=.5*(Base[(I+N-4)%N].Aorta+Base[(I+N-3)%N].Aorta)*Normalizar;
        M.Origen=Presion*(1.+Amplitud*(Onda/95.-1.));
        M.Externa=std::fmax(Pv,Compresion*Base[I].VI*Escala*C.FactorVI);
        Aporte[I]=(Gn*M.Aorta+Gp*M.Origen)*Ga/(Ga+G);
    }
    // Eliminar algebraicamente la presión de la unión deja una sola incógnita
    // dinámica X, la presión en el reservorio. 60*C*d(X-E)/dt = QLecho - QSalida.
    // E es la presión externa en el ensayo transmural y cero en el original.
    // Regla trapezoidal implícita por intervalos. La salida distal no aspira
    // sangre desde las venas si predomina la compresión. Ambas entradas sí admiten inversión.
    const double Den=1.+dtIntegracion*Ge;
    auto PasoPresion=[&](double X,int I,int J)
    {
        const double Salida=Gv*std::fmax(X-S.P[I].Externa,0.);
        const double B=X+dtIntegracion*(Aporte[I]-Ge*X-Salida+Aporte[J])+(C.Transmural?S.P[J].Externa-S.P[I].Externa:0.);
        const double Ext=S.P[J].Externa;
        return B<=Den*Ext?B/Den:(B+dtIntegracion*Gv*Ext)/(Den+dtIntegracion*Gv);
    };
    // Punto fijo de un ciclo completo. Acotado por las fuentes y sin mezclar
    // un ajuste de los mandos con estados transitorios del ajuste anterior.
    double X0=Pv;
    if(G>0.)
    {
        double Inf=0.,Sup=0.;
        for(const auto& M:S.P) Sup=std::fmax(Sup,std::fmax(Gp>0.?M.Origen:0.,Gn>0.?M.Aorta:0.));
        if(C.Transmural)
        {
            // En el modelo transmural la compresión también puede expulsar volumen.
            double Margen=0.;
            for(const auto& M:S.P) Margen=std::fmax(Margen,M.Externa);
            Inf=-Margen;
            Sup+=Margen;
        }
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
    // Las áreas se expresan en pasos del reloj adaptado. El factor común dt/60 se cancela.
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
} // EnsayoTTFM
