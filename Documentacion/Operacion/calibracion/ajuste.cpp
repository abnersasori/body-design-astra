// Ensayo docente de TTFM a partir de resúmenes de grupo. C++17, sin dependencias externas.
#include "CircuitoEnsayo.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
namespace AP=AstraCircuitoPuente;
using EnsayoTTFM::Condiciones;
using EnsayoTTFM::SerieEnsayo;
using EnsayoTTFM::Simular;
using Fila=std::map<std::string,std::string>;
using Tabla=std::map<std::string,Fila>;
using std::abs;
using std::string;

void exigir(bool valido,const string& mensaje)
{
    if(!valido)throw std::runtime_error(mensaje);
}

// Las tablas locales usan campos sin comillas, separador coma y punto decimal.
std::vector<string> columnas(string s)
{
    if(!s.empty()&&s.back()=='\r')s.pop_back();
    std::vector<string> celda;
    size_t a=0;
    while(true)
    {
        const size_t b=s.find(',',a);
        celda.push_back(s.substr(a,b-a));
        if(b==string::npos)break;
        a=b+1;
    }
    return celda;
}
Tabla leer(const string& nombre)
{
    std::ifstream f(nombre);
    string linea;
    exigir(bool(std::getline(f,linea)),"Falta cabecera en "+nombre);
    const auto clave=columnas(linea);
    Tabla tabla;
    while(std::getline(f,linea))
    {
        if(linea.empty()||linea=="\r")continue;
        const auto v=columnas(linea);
        exigir(v.size()==clave.size(),"Cantidad de columnas en "+nombre+" "+v[0]);
        Fila fila;
        for(size_t i=0;i<v.size();++i)exigir(fila.emplace(clave[i],v[i]).second,"Columna duplicada");
        const string id=fila.at("serie");
        exigir(tabla.emplace(id,fila).second,"Identificador repetido en "+nombre);
    }
    exigir(!tabla.empty(),"Tabla vacia en "+nombre);
    return tabla;
}
double dato(const Fila& fila,const char* campo)
{
    size_t largo=0;
    const auto& s=fila.at(campo);
    const double valor=std::stod(s,&largo);
    exigir(largo==s.size()&&std::isfinite(valor),"Cifra no valida en "+string(campo));
    return valor;
}
std::ofstream salida(const string& nombre,const string& cabecera)
{
    std::ofstream f;
    f.exceptions(std::ios::badbit|std::ios::failbit);
    f.open(nombre,std::ios::binary|std::ios::trunc);
    f<<std::setprecision(13)<<cabecera<<'\n';
    return f;
}

struct Mandos { double Puente,Nativa; };
struct Caso { string Id; Condiciones C; Mandos M; };
SerieEnsayo evaluar(const Caso& caso,bool ocluida)
{
    // Misma presión media en las dos vías. La DA cerrada tiene conductancia cero.
    return Simular({caso.C.PAM,ocluida?0.:caso.M.Nativa,caso.M.Puente},caso.C);
}

template<class Funcion>
double raiz(Funcion valor,double objetivo,double sentido)
{
    double anterior=valor(0.);
    exigir(sentido*(anterior-objetivo)<0.,"Objetivo fuera de rango en el extremo inferior");
    for(int i=1;i<=64;++i)
    {
        const double y=valor(i/64.);
        exigir(sentido*(y-anterior)>0.,"Respuesta no monotona en la malla del ensayo");
        anterior=y;
    }
    exigir(sentido*(anterior-objetivo)>0.,"Objetivo fuera de rango en el extremo superior");
    double a=0.,b=1.;
    for(int i=0;i<48;++i)
    {
        const double m=.5*(a+b);
        if(sentido*(valor(m)-objetivo)<0.)a=m;else b=m;
    }
    const double x=.5*(a+b);
    exigir(abs(valor(x)-objetivo)<1.e-8,"No convergio el ajuste");
    return x;
}

Mandos ajustar(Condiciones c,double qOcluida,double qAbierta)
{
    // La rutina no recibe índices de pulsatilidad, datos externos ni otras condiciones.
    const double p=raiz([&](double x){return Simular({c.PAM,0.,x},c).Media;},qOcluida,1.);
    const double n=raiz([&](double x){return Simular({c.PAM,x,p},c).Media;},qAbierta,-1.);
    return {p,n};
}

std::vector<Caso> fijar(const Tabla& ajustes,const Tabla& entorno)
{
    const auto& c=entorno.at("halfwerk_ocluida");
    const auto& a=entorno.at("halfwerk_abierta");
    const Condiciones grupo{dato(c,"PAM_media_mmHg"),dato(c,"FC_mediana_lpm")};
    exigir(grupo.PAM==dato(a,"PAM_media_mmHg")&&grupo.Frecuencia==dato(a,"FC_mediana_lpm"),
           "El protocolo requiere resúmenes de presion y frecuencia iguales en ambas filas");
    exigir(grupo.PAM>0.&&grupo.PAM<=AP::PresionMax&&grupo.Frecuencia>0.,"Presion o frecuencia fuera de rango");
    const auto m=ajustar(grupo,dato(ajustes.at("halfwerk_ocluida"),"Q_mL_min"),
                              dato(ajustes.at("halfwerk_abierta"),"Q_mL_min"));
    const Mandos mandoBase{AP::Entrada{}.Puente,AP::Entrada{}.Nativa};
    auto transmural=grupo;
    transmural.Transmural=true; // Sin segunda optimización.
    const std::vector<Caso> casos={
        {"original",{},mandoBase},{"condiciones",grupo,mandoBase},{"ajuste",grupo,m},{"transmural",transmural,m}
    };
    auto f=salida("parametros.csv","modelo,PAM_mmHg,FC_lpm,factor_VI,transmural,puente_rel,nativa_abierta_rel,Gp_mL_min_mmHg,Gn_abierta_mL_min_mmHg");
    for(const auto& k:casos)
        f<<k.Id<<','<<k.C.PAM<<','<<k.C.Frecuencia<<','<<k.C.FactorVI<<','<<k.C.Transmural<<','
         <<k.M.Puente<<','<<k.M.Nativa<<','<<AP::Interno::GpMax*k.M.Puente<<','<<AP::Interno::GnMax*k.M.Nativa<<'\n';
    return casos;
}

double peorBalance=0.,peorPaso=0.,peorAjusteDeReloj=0.,peorCoincidencia=0.;
int seriesComprobadas=0;

void comprobar(const Caso& caso,bool ocluida,const SerieEnsayo& s)
{
    exigir(s.PIValido&&s.Media>0.&&s.DiastolicaValida&&s.RetrogradoValido,"Falta denominador");
    const double t=60./caso.C.Frecuencia,dt=t/AP::N;
    double a=0.,o=0.,salidaMedia=0.;
    for(int i=0;i<AP::N;++i)
    {
        const auto& p=s.P[i];const auto& r=s.P[(i+1)%AP::N];
        a+=p.Aorta;o+=p.Origen;salidaMedia+=p.QSalida;
        exigir(!ocluida||p.QNativa==0.,"DA ocluida con flujo nativo");
        exigir(abs(p.T-i*dt)<1.e-12&&std::isfinite(p.QPuente)&&std::isfinite(p.Reservorio),"Serie no finita");
        peorAjusteDeReloj=std::max(peorAjusteDeReloj,abs(s.En(p.T+t).QPuente-p.QPuente));
        peorBalance=std::max(peorBalance,abs(p.QPuente+p.QNativa-AP::Interno::Ga*(p.Distal-p.Reservorio)));
        const double dx=r.Reservorio-p.Reservorio-(caso.C.Transmural?r.Externa-p.Externa:0.);
        const double balance=60.*AP::Interno::Distensibilidad*dx/dt-.5*(p.QLecho-p.QSalida+r.QLecho-r.QSalida);
        peorPaso=std::max(peorPaso,abs(balance));
    }
    exigir(abs(a/AP::N-caso.C.PAM)<1.e-10&&abs(o/AP::N-caso.C.PAM)<1.e-10,"Presiones medias distintas");
    peorBalance=std::max(peorBalance,abs(s.MediaLecho-salidaMedia/AP::N));
    exigir(peorPaso<1.e-8&&peorBalance<1.e-8&&peorAjusteDeReloj<1.e-8,"Fallo de balance o de reloj");
    ++seriesComprobadas;
}

void comprobarBase()
{
    // A 95 mmHg y 75 lpm la adaptación debe coincidir con el código sin cambios.
    for(const auto& e:AP::Casos)
    {
        const auto base=AP::Resolver(e);
        const auto prueba=Simular(e);
        for(int i=0;i<AP::N;++i)
        {
            const auto& x=base.P[i];const auto& y=prueba.P[i];
            peorCoincidencia=std::max({peorCoincidencia,abs(x.QPuente-y.QPuente),abs(x.QNativa-y.QNativa),
                                          abs(x.QLecho-y.QLecho),abs(x.QSalida-y.QSalida),abs(x.Reservorio-y.Reservorio)});
        }
        exigir(base.PIValido==prueba.PIValido&&base.Media==prueba.Media&&base.IndicePI==prueba.IndicePI,
               "La adaptacion cambia el modelo original a presion y frecuencia de referencia");
    }
    exigir(peorCoincidencia<1.e-12,"Diferencia en la serie original");
}

void error(std::ofstream& f,double observado,double simulado)
{
    const double d=simulado-observado;
    f<<','<<observado<<','<<simulado<<','<<d<<','<<abs(d)<<','<<100.*d/observado;
}

void contrastar(std::ofstream& f,const Tabla& datos,const Caso& caso,const string& grupo)
{
    for(const auto& par:datos)
    {
        const auto& r=par.second;
        exigir(r.at("tecnica")=="OPCAB"&&r.at("injerto")=="LIMA-LAD","Cohorte incompatible");
        const auto s=evaluar(caso,r.at("situacion")=="ocluida");
        f<<caso.Id<<','<<grupo<<','<<par.first<<','<<r.at("estadistico")<<','<<r.at("n");
        error(f,dato(r,"Q_mL_min"),s.Media);
        error(f,dato(r,"PI_adim"),s.IndicePI);
        f<<','<<r.at("DF_pct")<<','<<s.Diastolica<<','<<s.Retrogrado<<','<<s.MediaNativa<<','<<s.MediaLecho<<'\n';
    }
}

void serie(std::ofstream& f,const Caso& caso,bool ocluida,const SerieEnsayo& s)
{
    for(const auto& m:s.P)
        f<<caso.Id<<','<<(ocluida?"ocluida":"abierta")<<','<<m.T<<','<<m.Aorta<<','<<m.Origen<<','
         <<m.Externa<<','<<m.Reservorio<<','<<m.Distal<<','<<m.QPuente<<','<<m.QNativa<<','<<m.QLecho<<','<<m.QSalida<<'\n';
}

void comparar(const std::vector<Caso>& casos,const Tabla& internos,const Tabla& externos)
{
    auto f=salida("resultados.csv","modelo,grupo,serie,estadistico,n,Q_publicado_mL_min,Q_simulado_mL_min,Q_error_mL_min,Q_error_abs_mL_min,Q_error_pct,PI_publicado,PI_simulado,PI_error,PI_error_abs,PI_error_pct,DF_publicada_pct,DF_modelo_pct,retrogrado_modelo_pct,Q_nativa_mL_min,Q_lecho_mL_min");
    auto d=salida("cambios.csv","modelo,dQ_publicado_mL_min,dQ_simulado_mL_min,dQ_error_mL_min,dQ_error_abs_mL_min,dQ_error_pct,dPI_publicado,dPI_simulado,dPI_error,dPI_error_abs,dPI_error_pct");
    auto curva=salida("ciclos_simulados.csv","modelo,DA,t_s,P_aorta_mmHg,P_origen_mmHg,P_externa_mmHg,P_reserva_mmHg,P_union_mmHg,Q_injerto_mL_min,Q_nativa_mL_min,Q_lecho_mL_min,Q_salida_mL_min");
    const auto& oc=internos.at("halfwerk_ocluida");
    const auto& ab=internos.at("halfwerk_abierta");
    for(const auto& k:casos)
    {
        const auto o=evaluar(k,true);
        const auto a=evaluar(k,false);
        comprobar(k,true,o);comprobar(k,false,a);
        serie(curva,k,true,o);serie(curva,k,false,a);
        contrastar(f,internos,k,"interna");
        contrastar(f,externos,k,"externa");
        d<<k.Id;
        error(d,dato(oc,"Q_mL_min")-dato(ab,"Q_mL_min"),o.Media-a.Media);
        error(d,dato(oc,"PI_adim")-dato(ab,"PI_adim"),o.IndicePI-a.IndicePI);
        d<<'\n';
        std::cout<<k.Id<<"  Q_abierta "<<a.Media<<"  Q_ocluida "<<o.Media
                 <<"  PI_abierta "<<a.IndicePI<<"  PI_ocluida "<<o.IndicePI<<'\n';
    }
}

void sensibilidad(const std::vector<Caso>& casos,const Tabla& entorno)
{
    auto f=salida("sensibilidad.csv","modelo,perturbacion,DA,PAM_mmHg,FC_lpm,factor_VI,Q_mL_min,PI_adim,DF_modelo_pct,retrogrado_modelo_pct");
    for(const auto& k:casos)
    {
        if(k.Id!="ajuste"&&k.Id!="transmural")continue;
        for(bool cerrada:{false,true})
        {
            const auto& r=entorno.at(cerrada?"halfwerk_ocluida":"halfwerk_abierta");
            const string estado=cerrada?"ocluida":"abierta";
            auto escribir=[&](const char* rotulo,double pam,double fc,double vi=1.)
            {
                const Caso cambio{k.Id,{pam,fc,vi,k.C.Transmural},k.M};
                const auto s=evaluar(cambio,cerrada);
                comprobar(cambio,cerrada,s);
                f<<k.Id<<','<<rotulo<<','<<estado<<','<<pam<<','<<fc<<','<<vi<<','<<s.Media<<','<<s.IndicePI
                 <<','<<s.Diastolica<<','<<s.Retrogrado<<'\n';
            };
            const double pam=k.C.PAM,fc=k.C.Frecuencia,desvio=dato(r,"PAM_DE_mmHg");
            escribir("referencia",pam,fc);
            escribir("PAM_menos_DE",pam-desvio,fc);
            escribir("PAM_mas_DE",pam+desvio,fc);
            escribir("FC_p25",pam,dato(r,"FC_p25"));
            escribir("FC_p75",pam,dato(r,"FC_p75"));
            escribir("VI_sin_escalar",pam,fc,95./pam);
            escribir("PAM_FC_originales",95.,75.);
        }
    }
}
} // namespace

int main(int argc,char** argv)
{
    try
    {
        const bool solo=argc==2&&string(argv[1])=="--solo-ajuste";
        exigir(argc==1||solo,"Usar sin opciones o con --solo-ajuste");
        comprobarBase();
        const auto datos=leer("datos_ajuste.csv");
        const auto entorno=leer("contexto.csv");
        const auto casos=fijar(datos,entorno);
        if(solo)return 0;
        // La primera lectura de los otros estudios ocurre después de fijar todos los mandos.
        const auto externos=leer("datos_externos.csv");
        std::cout<<std::setprecision(9);
        comparar(casos,datos,externos);
        sensibilidad(casos,entorno);
        std::cout<<"Series comprobadas "<<seriesComprobadas<<'\n'
                 <<"Diferencia maxima con motor base "<<peorCoincidencia<<'\n'
                 <<"Balance maximo de nudo y media en mL/min "<<peorBalance<<'\n'
                 <<"Residuo trapezoidal maximo en mL/min "<<peorPaso<<'\n'
                 <<"Error maximo de reloj periodico en mL/min "<<peorAjusteDeReloj<<'\n';
        return 0;
    }
    catch(const std::exception& ex)
    {
        std::cerr<<"Error en el ensayo. "<<ex.what()<<'\n';
        return 1;
    }
}
