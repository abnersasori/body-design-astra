// Anatomy Astra. Magnitudes de las escenas 1–8 y 146–180 de metabolismo.
// La fase audiovisual, el tiempo del experimento y los valores de ejemplo son independientes.
#pragma once
#include <cmath>
namespace AstraFibraFisica
{
constexpr double Tau=6.2831853071795864769;
inline double Lim(double x,double a=0.,double b=1.){return x<a?a:x>b?b:x;}
inline double L(double x,double y,double a){return x+(y-x)*a;}
inline double Frac(double x){return x-std::floor(x);}
inline double S(double x,double a,double b)
{
    const double t=Lim((x-a)/(b-a));
    return t*t*(3.-2.*t);
}
inline double Ventana(double x,double a,double b,double c,double d){return S(x,a,b)*(1.-S(x,c,d));}
inline double LogL(double a,double b,double t){return std::exp(L(std::log(a),std::log(b),t));}
inline bool Disponible(int p){return (p>=1&&p<=8)||(p>=146&&p<=180);}

struct FFick
{
    // Caudal del territorio en mL de sangre/min. Contenidos en mL de O2/dL de sangre.
    double Sangre=250.,Entrada=18.,Salida=12.;
    double Aporte()const{return Sangre*.01*Entrada;}
    double Retorno()const{return Sangre*.01*Salida;}
    double Uso()const{return Sangre*.01*(Entrada-Salida);}
    double Fraccion()const{return Entrada>0.?(Entrada-Salida)/Entrada:0.;}
    double Contenido(double f)const{return L(Entrada,Salida,Lim(f));}
    void Ajustar(double flujo,double retorno)
    {
        Sangre=50.+400.*Lim(flujo);
        Salida=Entrada*Lim(retorno);
    }
};
// Cambio de la energía libre respecto de una referencia a pH y Mg constantes.
// r multiplica el cociente de actividades ADP · Pi / ATP. La energía absoluta
// requiere el estado bioquímico de referencia y no se estima en esta vista.
struct FTermodinamica
{
    static constexpr double R=.00831446261815324; // kJ / (mol K)
    static constexpr double Kelvin=310.;
    static double Razon(double f){return std::pow(10.,4.*Lim(f)-2.);}
    static double Cambio(double f){return R*Kelvin*std::log(Razon(f));}
};

struct FSarcomero
{
    // Esquema geométrico de la rama descendente. La plataforma indicada en pantalla
    // es el dato experimental de G/J/H, 1966. Aquí se cuenta longitud de contacto.
    static constexpr double Actina=1.0,MedioGrueso=.80,MedioDisco=.025,MedioCentro=.075;
    double Largo=2.20;
    double Disco()const{return .5*Largo;}
    double FinActina()const{return Disco()-MedioDisco-Actina;}
    double Contacto()const
    {
        const double borde=FinActina()>MedioCentro?FinActina():MedioCentro;
        return Lim(MedioGrueso-borde,0.,MedioGrueso-MedioCentro);
    }
    double Fraccion()const{return Contacto()/(MedioGrueso-MedioCentro);}
    double I()const{return 2.*Lim(Disco()-MedioDisco-MedioGrueso,0.,Actina);}
    double H()const{return 2.*Lim(FinActina(),0.,MedioGrueso);}
    double Serie(int num)const{return double(num)*Largo/1000.;} // mm
};
struct FReserva
{
    // Filas publicadas como media ± error estándar de la constante del grupo.
    // Haseler y cols., 1999 y 2004. El modelo no interpola entre sujetos.
    static constexpr double Medias[2][3]={{33.5,25.,20.},{47.,30.,31.8}};
    static constexpr double Error[2][3]={{4.1,2.7,1.8},{3.2,2.1,1.9}};
    static constexpr int Oxigeno[3]={10,21,100};
    int Grupo=1,Condicion=1;
    double Tiempo=30.,Deficit=12.;
    double Media()const{return Medias[Grupo][Condicion];}
    double E()const{return Error[Grupo][Condicion];}
    static double Recuperado(double t,double constante){return 1.-std::exp(-t/constante);}
    double Fraccion()const{return Recuperado(Tiempo,Media());}
    double Falta()const{return Deficit*(1.-Fraccion());}
};
inline bool EsFick(int p){return p==1||p==2||p==172||p==175||p==180;}
inline bool EsCabeza(int p){return (p>=154&&p<=156)||p==160;}
inline bool EsLongitud(int p){return p==153||p==157||p==158||p==159;}
inline bool EsPCr(int p){return p>=169&&p<=171;}
inline bool EsMuestra(int p){return p==153||p==157;}
inline bool EsCalcio(int p){return (p>=146&&p<=152)||p==161||p==162;}
inline bool EsClinica(int p){return p==174||p==177||p==178||p==179;}
inline int Molecula(int p)
{
    switch(p){
    case 147:case 148:return 101;    // 10VS
    case 152:case 162:return 102;    // 1YTZ
    case 161:return 103;             // 1SU4
    case 163:case 164:case 168:return 104;   // 1I0E
    case 8:return 105;               // 2NZT
    case 165:case 166:case 173:return 106; // 5Z62
    case 176:case 177:case 178:return 107; // 8GS8
    case 4:return 108;               // 1MBO
    case 7:return 109;               // 7WSM
    default:return 0;}
}
inline double Plano(int p,double t)
{
    if(p==1) return .625*(.10*S(t,0.,.22)+.25*S(t,.08,.45)+.41*S(t,.34,.73)+.24*S(t,.66,.95));
    if(p==180)return .626*(1.-S(t,.28,.99));
    if(p==146)return .185+.34*S(t,0.,.27)+.25*S(t,.17,.59)+.08*S(t,.52,.98);
    if(p==179)return .82-.27*S(t,.02,.37)-.39*S(t,.35,.94);
    if(p==2||p==172||p==174||p==175)return .57+.098*S(t,.04,.73)-.04*S(t,.82,1.);
    if(p==3)return .624+.26*S(t,.01,.85);
    if(p==4)return .704+.265*S(t,.07,.94);
    if(p==5)return .688+.191*S(t,.02,.96);
    if(p==6)return .624+.218*S(t,.01,.92);
    if(p==7)return .709+.238*S(t,.18,.94);
    if(p==8)return .70+.286*S(t,.19,.93);
    if(p==147)return .732+.225*S(t,.12,.89);
    if(p==148)return .868-.17*S(t,.02,.77);
    if(p==149)return .69+.175*S(t,.04,.95);
    if(p==150||p==151)return .766+.114*S(t,.02,.87);
    if(p==152||p==161||p==162)return .734+.224*S(t,.16,.96);
    if(EsCabeza(p))return .84;
    if(EsLongitud(p))return .687+.119*S(t,.05,.85);
    if(p==163||p==165||p==173||p==176)return .71+.26*S(t,.02,.95);
    if(p==164||p==166||p==168||p==177||p==178)return .739+.087*S(t,.09,.97);
    if(EsPCr(p))return .696+.107*S(t,.06,.90);
    return .697+.14*S(t,.09,.91);
}
inline double FasePlaca(int p,double u)
{
    if(p==146)return .337*S(u,.339,.94);
    if(p==147)return .337+u*.393;
    return .730+.27*u;
}
inline double FaseTriada(int p,double u)
{
    if(p==149)return .33*u;
    if(p==150)return .33+.52*u;
    if(p==151)return .34+.66*u;
    return u;
}
inline double PulsoCa(double t)
{
    // Representación de inicio, pico y decaimiento. No reproduce una señal de laboratorio.
    const double x=Lim((t-.312)/.688);
    return (1.-std::exp(-12.*x))*std::exp(-3.07*x)*1.864;
}
inline double FaseMotor(int p,double u)
{
    // Fracciones de los estados de la secuencia nativa de miosina.
    switch(p){
    case 154:return L(.39,1.87,u);
    case 155:return L(1.87,3.48,u);
    case 156:return L(3.48,5.79,u);
    default:return L(5.91,7.96,u);
    }
}

struct FAjustes
{
    // El restablecimiento local nunca altera los parámetros del simulador general.
    int Paso=-1,Condicion=-1,Capa=-1,Medicion=0;
    bool Guias=true,Metodo=false;
    double Foco=-1.,Valor=-1.,Segundo=-1.;
    void Reponer(int p){Paso=p;Condicion=-1;Capa=-1;Medicion=0;Guias=true;Metodo=false;Foco=-1.;Valor=-1.;Segundo=-1.;}
    bool Intervenido()const{return Foco>=0.||Valor>=0.||Segundo>=0.||Capa>=0||Condicion>=0||Medicion!=0||!Guias||Metodo;}
};
struct FValores
{
    int Paso=1,Condicion=0,Capa=0,Modelo=0;
    double U=0.,Foco=0.,A=0.,B=0.,Punto=0.,Mov=0.,Reloj=0.;
    FFick Sangre;
    FSarcomero Fibra;
    FReserva PCr;
    bool Estatica=false;
    void Evaluar(int p,double t,double seg,const FAjustes& m)
    {
        Paso=p;U=Lim(t);Foco=m.Foco>=0.?Lim(m.Foco):Plano(p,U);
        // El primer mando es una magnitud física en estos pasos. Variar una
        // presión, una longitud o un caudal no debe mover el reloj de la fase.
        const bool faseManual=m.Valor>=0.&&!(EsFick(p)||p==3||EsLongitud(p)||EsPCr(p));
        Reloj=seg;Mov=faseManual?12.*Lim(m.Valor):seg;
        Modelo=Molecula(p);
        Estatica=Modelo!=0&&Foco>=.889;
        Capa=m.Capa>=0?m.Capa:(m.Foco>=.984?2:Foco>=.945?1:0);
        Condicion=m.Condicion>=0?m.Condicion:0;
        A=U;B=.5;
        if(EsFick(p)){
            A=.5;B=2./3.;
            if(p==172)B+=.264*S(U,.22,.77);
            if(p==175)A=.5-.21*std::sin(U*Tau)*std::sin(U*Tau);
        }else if(p==3||p==4){
            if(m.Condicion<0)Condicion=U>.595?1:0;
            A=p==4?1.-(Condicion?.60:.51):.83;
            B=.35;
        }else if(p==148){B=.74;
        }else if(p==174){B=15.2/20.;
        }else if(p==6){
            if(m.Condicion<0)Condicion=U>.66?2:(U>.33?1:0);
        }else if(EsLongitud(p)){
            if(p==153)A=.20-.15*S(U,.18,.8);
            if(p==157)A=.366*(1.-S(U,.16,.85));
            if(p==158)A=.15+.62*S(U,.25,.83);
            if(p==159)A=.085*S(U,.1,.35)+.89*S(U,.38,.94);
        }else if(EsPCr(p)){
            if(m.Condicion<0)Condicion=p==171?(U<.35?1:2):(U<.42?1:0);
            A=.035+.73*S(U,.02,.98);B=.5;
        }else if(p==165||p==166||p==173||p==176||p==177||p==178){
            B=(p==165||p==176)?.92-.69*S(U,.09,.67):p==166?.25:p==173?.37:.43;
            if(p==178)A=S(U,.05,.72);
        }
        if(m.Valor>=0.)A=Lim(m.Valor);
        if(m.Segundo>=0.)B=Lim(m.Segundo);
        Punto=faseManual?A:U;
        if(EsFick(p))Sangre.Ajustar(A,B);
        else Sangre=FFick();
        if(EsLongitud(p))Fibra.Largo=2.05+1.60*A;
        else Fibra.Largo=2.2;
        PCr.Grupo=p==169?0:1;PCr.Condicion=Condicion>=0&&Condicion<3?Condicion:1;
        PCr.Tiempo=120.*A;PCr.Deficit=6.+12.*B;
    }
};
}

