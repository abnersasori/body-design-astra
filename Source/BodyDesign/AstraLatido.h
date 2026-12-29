#pragma once
#include <array>
#include <cmath>
#include <algorithm>

// Red concentrada de ocho compartimentos. Cantidades en mL, segundos, mmHg.
// Un paso lee UNA instantánea, calcula todas las interfaces y compromete
// los ocho balances juntos. El grafo algebraico de cada paso es acíclico.
namespace AstraLatido {
enum Zona { AI=0, VI=1, Aorta=2, Cavas=3, AD=4, VD=5, AP=6, VP=7 };
constexpr int Resolucion=800;
constexpr double Periodo=.8;
struct Entrada {
    double Deterioro=0.;   // Pérdida relativa de elastancia activa del VI, escenario didáctico
    double Resistencia=1.; // Factor de poscarga sistémica
    double Hb=15., Saturacion=.98, PaO2=96.;
    double VolumenExtra=0.; // Cambio de volumen estresado del circuito
};
struct Muestra {
    std::array<double,8> P{},Q{},V{};
    double Tiempo=0.,Auricular=0.,Ventricular=0.;
    double ECG=0.; // Sólo indicador de tiempo esquemático. La tira clínica se almacena aparte.
};
inline double Rampa(double t){
    t=std::clamp(t,0.,1.);return .5-.5*std::cos(t*3.141592653589793);
}
inline double Pulso(double t,double inicio,double maximo,double fin){
    return t<maximo?Rampa((t-inicio)/(maximo-inicio)):1.-Rampa((t-maximo)/(fin-maximo));
}
inline double Onda(double t,double x,double d){const double u=(t-x)/d;return std::exp(-.5*u*u);}
inline double Trazo(double t){
    return .132*Onda(t,.067,.019)-.116*Onda(t,.157,.006)+1.037*Onda(t,.176,.006)
        -.295*Onda(t,.196,.009)+.248*Onda(t,.42,.047);
}
inline double OxigenoArterial(const Entrada& u){return 1.34*u.Hb*u.Saturacion+.003*u.PaO2;}
struct Resumen {
    double Gasto=0., VolSistolico=0., VTD=0., VTS=0., FE=0., AporteO2=0.;
    double MaxAo=0., MinAo=0., MaxPulm=0., MinPulm=0., Diferencia=0.;
    double VolIni=0., VolFin=0., MaxDeriva=0.;
};
struct Ciclo {
    std::array<Muestra,Resolucion> Pasos{};
    Entrada U{};
    Resumen R{};
    static constexpr double Dt=Periodo/(Resolucion*4);
    Muestra Evaluar(double tiempo,const std::array<double,8>& v)const{
        Muestra z;
        z.V=v;z.Tiempo=tiempo;
        z.Ventricular=Pulso(tiempo,.167,.446,.594);
        z.Auricular=Pulso(tiempo,.041,.147,.261);
        const double em=2.37*(1.-U.Deterioro);
        z.P[AI]=(.168+.221*z.Auricular)*(v[AI]-9.);
        z.P[VI]=(.058+em*z.Ventricular)*(v[VI]-9.);
        z.P[Aorta]=v[Aorta]/1.43;z.P[Cavas]=v[Cavas]/78.;
        // El contrato didáctico usa V0 de 9 mL a la izquierda y 10 mL a la derecha.
        z.P[AD]=(.107+.142*z.Auricular)*(v[AD]-10.);
        z.P[VD]=(.035+.438*z.Ventricular)*(v[VD]-10.);
        z.P[AP]=v[AP]/3.73;z.P[VP]=v[VP]/15.2;
        const double resist[8]={.0095,.009,1.03*U.Resistencia,.025,.0075,.007,.102,.026};
        for(int i=0;i<8;++i){
            double q=(z.P[i]-z.P[(i+1)%8])/resist[i];
            z.Q[i]=((i&3)<2)?std::max(q,0.):q;
        }
        return z;
    }
    static double Total(const std::array<double,8>& v){
        double sum=0.;for(double x:v)sum+=x;return sum;
    }
    void Resolver(Entrada e={},int iter=42){
        e.Deterioro=std::clamp(e.Deterioro,0.,.58);
        e.Resistencia=std::clamp(e.Resistencia,.7,1.65);
        e.VolumenExtra=std::clamp(e.VolumenExtra,-100.,180.);
        U=e;
        std::array<double,8> v{53.,106.,118.,486.+e.VolumenExtra,46.,113.,57.,142.};
        R=Resumen{};
        R.VolIni=Total(v);
        const double referencia=R.VolIni;
        for(int j=0;j<iter;++j){
            const auto vi=v;
            for(int n=0;n<Resolucion*4;n++){
                const double t=n*Dt;
                auto z=Evaluar(t,v);
                if(j==iter-1&&n%4==0){z.ECG=Trazo(t);Pasos[n/4]=z;}
                std::array<double,8> medio;
                for(int i=0;i<8;++i)medio[i]=v[i]+.5*Dt*(z.Q[(i+7)%8]-z.Q[i]);
                const auto mid=Evaluar(t+.5*Dt,medio);
                for(int i=0;i<8;++i)v[i]+=Dt*(mid.Q[(i+7)%8]-mid.Q[i]);
                if(j==iter-1){
                    R.VolSistolico+=Dt*mid.Q[VI];
                    R.MaxDeriva=std::max(R.MaxDeriva,std::abs(Total(v)-referencia));
                }
            }
            if(j==iter-1)for(int i=0;i<8;++i)R.Diferencia=std::max(R.Diferencia,std::abs(v[i]-vi[i]));
        }
        R.VolFin=Total(v);
        R.VTS=R.MinAo=R.MinPulm=1.e6;
        for(const auto& z:Pasos){
            R.VTD=std::max(R.VTD,z.V[VI]);R.VTS=std::min(R.VTS,z.V[VI]);
            R.MaxAo=std::max(R.MaxAo,z.P[Aorta]);R.MinAo=std::min(R.MinAo,z.P[Aorta]);
            R.MaxPulm=std::max(R.MaxPulm,z.P[AP]);R.MinPulm=std::min(R.MinPulm,z.P[AP]);
        }
        R.Gasto=R.VolSistolico*(.06/Periodo);
        R.FE=100.*R.VolSistolico/R.VTD;
        R.AporteO2=R.Gasto*10.*OxigenoArterial(U);
    }
    const Muestra& En(double t)const{
        const double s=t-std::floor(t/Periodo)*Periodo;
        return Pasos[std::clamp(int(s*1000.+1.e-7),0,Resolucion-1)];
    }
    double Valvula(int cual,double t)const{
        // Abrir únicamente cuando la presión aguas arriba supera la de salida.
        const double ref=(cual==VI||cual==VD)?34.:16.;
        return Rampa(En(t).Q[cual]/ref);
    }
};
}
