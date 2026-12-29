#include "AstraViajeOxigeno.h"
#include "AstraOxigenoFormas.h"
#include "AstraPanelParalelo.h"
#include "AstraSondaENaC.inl"

void FAstraViajeOxigeno::VerCanal(FAstraAtlas& a,FAstraParalelo& d){
    using namespace AstraLienzoParalelo;
    using namespace AstraCapaCelular;
    E& e=a.E;
    if(!AstraCanalENaC::Disponible()){
        Titulo=TEXT("No se pudo leer el depósito ENaC");return;
    }
    const int m=TemaAlveolo;
    const bool leer=((m>=2&&m<=4)!=Comparar);
    const double esc=.136;
    const V c(0.,0.,0.);
    const double p=AnimarEntre(.06,.878,U);
    const FRotator rot=FRotator::ZeroRotator;
    TipoPlano=TEXT("alv_canal");TieneRegla=leer;
    if(leer){
        const double f=Ajuste>=0.?Ajuste:m==4?.5-.5*C(Tau*p):.5;
        double y=AstraCanalENaC::PlanoY(32.*f-16.);
        const auto capa=CapasCanal>=0?CapasCanal:m==2?0:2;
        const bool marcadores=capa>=2,contorno=capa>=1;
        const V centroMapa=V(-4.,y,40.)*esc;
        if(!AstraCanalENaC::DibujarMapa(e,c,esc,rot,y,marcadores,contorno))return;
        double senal=0.;
        const bool sondear=m==4||Manual==6;
        if(sondear&&AstraCanalENaC::Sonda(e,c,esc,rot,y,senal)){
            ComparadorAlveolo=senal;
            Marcar(d,TEXT("Señal ")+Num(senal,2),V(0.,y+.42,68.)*esc,Ambar);
        }
        // Barra de 10 Å en el mismo plano de la señal para evitar error de perspectiva.
        auto a1=V(-53.,y+.28,-27.)*esc,a2=a1+V(10.,0.,0.)*esc;
        e.Tubo({a1,a2},.039,0xFFE4AE,6);
        for(auto a3:{a1,a2})e.Tubo({a3-V(0.,0.,.125),a3+V(0.,0.,.125)},.033,0xFFE4AE,6);
        Marcar(d,TEXT("1 nm"),(a1+a2)*.5,Ambar);
        Localizar(a,d,centroMapa,140.*esc,149.*esc,-90.,0.);
        Fuente=TEXT("EMD-7130    ·    Noreng y cols.    /    Intensidad del mapa");
        Dibujo(a,d,marcadores?TEXT("Señal y carbonos alfa"):contorno?TEXT("Señal y contorno"):TEXT("Sección de crio-ME"),TEXT("EMDB    /    3,9 Å"),1.02);
        Registro(TEXT("Plano de lectura en el marco del canal"),Num(y)+TEXT(" Å"),TEXT("eje Y"),
            marcadores?TEXT("Los anillos marcan Cα a ±0,665 Å del plano. La línea dorada sigue el nivel 2,8. En la base aparece también señal del entorno."):
            contorno?TEXT("La línea sigue el nivel 2,8 de la reconstrucción publicada. El brillo por sí solo no indica la identidad de un átomo."):
            TEXT("Más claro indica mayor señal reconstruida. Un único plano no abarca toda la proteína. El borde ancho incluye señal del entorno."));
        if(sondear)Registro(TEXT("Señal del mapa en X = 0 Å, Z = 68 Å"),Num(senal,2),TEXT("en Y = ")+Num(y)+TEXT(" Å"),
            TEXT("La línea dorada sigue el nivel 2,8. Compará Y = −12, 0 y +12 Å. Solo cambia el corte. Un punto oscuro no permite afirmar que el canal está abierto."));
        ValorRegla=(y+16.)/32.;
    }else{
        const bool poro=m==5;
        double alt=9.+4.8*C(U*3.5),az=-94.+15.*S(U*3.64-.61);
        double alto=157.;
        V centro(-4.,0.,39.);
        if(m==1){alt=12.+58.*AnimarEntre(.03,.68,U);az=-80.+77.*p;alto=152.+9.*p;}
        if(poro){centro=FMath::Lerp(centro,V(0,0,4),p);alto=157.-84.*p;az=-116.+36.*p;alt=9.;}
        if(m==6){az=-55.-83.*p;alt=12.+11.*p;}
        AstraCanalENaC::Dibujar(e,c,esc,rot);
        if(poro||m==6)AstraCanalENaC::DibujarTrazo(e,c,esc,rot);
        // La bicapa se sitúa a la altura aproximada del segmento de membrana.
        // Se abre un hueco alrededor del canal, sin confundir lípidos con el depósito.
        if(m!=1){
            for(double signo:{-1.,1.}){
                auto lugar=[&](double u,double w){
                    const double x=signo*(21.+56.*u),y=57.*(w-.6);
                    return V(x,y,.47*S(.21*y+.23*x)+.47*C(.12*x))*esc;
                };
                for(double lado:{-1.,1.}){
                    e.Capa=1;
                    Parche(e,36,16,[&](double u,double w){return lugar(u,w)+V(0,0,14.*esc*lado);},
                       [](double,double){return uint32(0xCDA570);},signo*lado<0.);
                    e.Capa=0;
                    for(int j=0;j<13;++j){
                        double z=lado*14.*esc;
                        V q=lugar((j+.43)/13.,.87)+V(0,0,z);
                        e.Bola(q,V(2.18,2.15,1.91)*esc,0xDEAC71,FRotator::ZeroRotator,9);
                        for(double h:{-1.,1.}){
                            V b=q+V(.89*h,0.,0.)*esc;
                            e.Tubo({b,b+V(h*.48,.2,-lado*7.)*esc,b+V(-.41*h,0.,-lado*12.3)*esc},.44*esc,0xA56B4F,6);
                        }
                    }
                }
            }
        }
        if(!poro||U<.31){
            const TCHAR* ids[]={TEXT("α   Alfa"),TEXT("β   Beta"),TEXT("γ   Gamma")};
            for(int j=0;j<3;++j)Marcar(d,ids[j],AstraCanalENaC::Ancla(j,c,esc,rot),AstraCanalENaC::Color(j));
        }
        if(m!=1){
            Marcar(d,TEXT("Bicapa"),V(42.,13.,14.)*esc,Ambar);
            Marcar(d,poro?TEXT("Zona incierta"):TEXT("Tramos grises"),V(-6.,4.,-7.)*esc,0xBCD1D5);
        }
        Localizar(a,d,centro*esc,146.*esc,alto*esc,az,alt);
        Fuente=TEXT("PDB 6BQN   /   ΔENaC aislado    ·    Bicapa ilustrativa");
        Dibujo(a,d,TEXT("Canal epitelial de sodio"),TEXT("CRIO-ME    /    3,9 Å"),1.08);
        if(poro)Registro(TEXT("Tramos de identidad incierta"),TEXT("164"),TEXT("posiciones"),
            TEXT("La señal en la membrana es menos definida. La zona gris no permite deducir si el poro estaba abierto ni cuánto sodio pasaba."));
        else Registro(TEXT("Número de subunidades en 6BQN"),TEXT("1 + 1 + 1"),TEXT("alfa, beta, gamma"),
            m==0?TEXT("Variante ΔENaC. En las células ensayadas no se detectó corriente sensible a amilorida. El paso de Na⁺ se explica aparte para el canal funcional."):
            m==6?TEXT("Comparación con 6WTH. En 1.168 puntos externos comunes el desvío cuadrático medio tras alineación es 1,04 Å. Se excluye el poro."):
            TEXT("En colores, el dominio exterior. En gris, las regiones transmembrana sin asignación clara. Los colores son convencionales."));
    }
    Segmentos=e.Piel[0].I.Num()/3;
}
