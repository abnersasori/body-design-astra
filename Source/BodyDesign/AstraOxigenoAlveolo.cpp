#include "AstraViajeOxigeno.h"
#include "AstraOxigenoFormas.h"
#include "AstraTejidoOptico.h"
#include "AstraPanelParalelo.h"

namespace AstraArbolRespiratorio {
using namespace AstraCapaCelular;
using namespace AstraLienzoParalelo;
using A=FAstraAtlas;
using Viaje=FAstraViajeOxigeno;
static void Flecha(E& e,V a,V b,double r,uint32 c){
    V u=(b-a).GetSafeNormal();
    V n=(u^V(0,1,0)).GetSafeNormal();
    e.Tubo({a,b},r,c);
    e.Tubo({b-r*(u*4.-n*2.8),b+u*r,b-r*(u*4.+n*2.8)},r*.76,c);
}
static void Torax(Viaje& v,A& a,D& d,int o){
    auto& e=a.E;
    const double t=v.T;
    const bool zoom=o>=5;
    const bool comparar=o==7||o==8;
    const double rapido=comparar?(v.Ajuste>=0.?v.Ajuste:o==8?1.:0.):0.;
    const double fr=12.+12.*rapido;
    const double fase=Fr(t*fr/60.);
    const double vf=6./fr;
    const double x=fase<.408?AnimarEntre(0.,.408,fase):1.-AnimarEntre(.408,.962,fase);
    const double k=x*vf/.5;
    const double v0=.408;
    const double y=fase<v0?fase/v0:(fase-v0)/(.962-v0);
    const double caudal=fase>.962?.0:vf*fr*(fase<v0?1./v0:-1./(.962-v0))*y*(1.-y)/10.;
    double zoomD=zoom?AnimarEntre(.0,5.,v.Reloj):.0;
    const double s=.078;
    auto hacia=[&](V p){return (p-V(.0,0.,176.))*s;};
    auto malla=[&](const TCHAR* nom,uint32 tint,double cant,int capa){
        auto* pieza=a.TC.Busca(nom);if(!pieza)return;
        e.Capa=capa;
        const int inicio=e.Piel[e.Capa].V.Num();
        a.TC.Dibujar(e,nom,V(0,0,176.),V(s),tint);
        auto& p=e.Piel[e.Capa];
        for(int i=inicio;i<p.V.Num();++i){
            auto& q=p.V[i];
            const double z=1.-AnimarEntre(-10.,10.,q.Z);
            q.Z-=s*9.6*k*z*cant;
            q.X*=1.+.029*k*z*cant;q.Y+=.039*(q.Y+2.5)*k*z*cant;
        }
    };
    if(!a.TC.Abrir())return;
    const int velo=zoom||o==4?1:0;
    malla(TEXT("lung_lower_lobe_right"),0xCB7969,1.,velo);
    malla(TEXT("lung_lower_lobe_left"),0xD48170,1.,velo);
    malla(TEXT("lung_upper_lobe_right"),0xDB917B,1.,velo);
    malla(TEXT("lung_upper_lobe_left"),0xE39A87,1.,velo);
    malla(TEXT("lung_middle_lobe_right"),0xCD8170,1.,velo);
    malla(TEXT("trachea"),0xF2BF90,.15,zoom?1:0);
    if(!zoom)malla(TEXT("heart"),0xBC5247,.46,0);
    if(!zoom||o==5){
        e.Capa=0;
        auto domo=[&](double u,double w){
            double px=(u-.5)*304.,py=(w-.5)*243.;
            double veloz=k*(1.-.44*FMath::Square((w-.5)*2.));
            double z=31.+(34.-5.*k)*FMath::Exp(-FMath::Square((px+62.)/68.)-FMath::Square((py-3.)/85.))+
                (24.-5.*k)*FMath::Exp(-FMath::Square((px-72.)/65.)-FMath::Square(py/88.))-.0011*py*py-.00076*px*px-8.*veloz;
            return hacia(V(px,py,z));
        };
        Parche(e,76,35,domo,[](double u,double w){return Color(0x8E3836,0xD9886A,.52+.35*C(u*55.+w*1.35)+.11*S(u*108.));});
        for(int i=0;i<22;i++){
            TArray<V> fibras;
            for(int j=0;j<=19;j++)fibras.Add(domo(.02+i/22.,j/19.)+V(0.,0.,.018));
            e.Tubo(fibras,.021,0xE59270,5);
        }
        v.Marcar(d,TEXT("Diafragma"),domo(.29,.79),Ambar);
        if(o==2||o==3){
            for(auto signo:{-1.,1.}){
                V q=domo(.5+signo*.226,.92);q.Y+=1.5;
                Flecha(e,q+V(0,0,.72),q-V(0,0,1.16),.092,0x57DBDB);
            }
        }
    }
    e.Capa=0;
    const int n=zoom?25:10;
    for(int j=0;j<n;++j){
        const double avance=Fr(j/double(n)+.94*k+Variar(j*3.)*.03);
        V p=Bezier(V(-6,44,288),V(-5,33,264),V(-8,14,241),V(-6,-2,218),FMath::Min(avance*1.58,1.));
        if(avance>.633){
            const double z=(avance-.633)/.367;
            V fin=j&1?V(-32,-18,193):V(40,-13,195);
            p=FMath::Lerp(V(-6,-2,218),fin,z);
        }
        p.X+=3.*S(33.*j);p.Y+=3.*C(j*55.);
        if(zoom||avance<.44)Gas(e,hacia(p),.092,true,t*4.+j);
    }
    v.Marcar(d,TEXT("Tráquea"),hacia(V(-7,44,276)),Celeste);
    if(zoom){
        v.Marcar(d,TEXT("Bifurcación"),hacia(V(-6,-3,217)),Ambar);
        v.Marcar(d,TEXT("Bronquio D"),hacia(V(-25,-16,204)),Menta);
    }else v.Marcar(d,TEXT("Lóbulo superior D"),hacia(V(-70,51,247)),Menta);
    const double k2=o==1?AnimarEntre(3.9,8.6,v.Local):1.;
    V cc=FMath::Lerp(V(.0,0.,-1.2),hacia(V(-2.,17.,241.)),zoomD);
    double alto=(28.8-3.2*k2)*FMath::Pow(.478,zoomD);
    v.Localizar(a,d,cc,29.*FMath::Pow(.547,zoomD),alto,-97.+6.*S(v.Reloj*.131),-2.+5.*S(.153*v.Reloj));
    v.Fuente=TEXT("TC s0667   ·   Diafragma y movimiento ilustrativos");
    v.Dibujo(a,d,zoom?TEXT("Vía aérea central"):TEXT("Pulmones y diafragma"),TEXT("TÓRAX    /    TC"),.96);
    if(o<6){
        v.Registro(TEXT("Aire en movimiento"),caudal>.012?TEXT("Entra"):caudal<-.012?TEXT("Sale"):TEXT("Pausa"),Num(FMath::Abs(caudal),2)+TEXT(" L/s"),
            TEXT("La curva usa una respiración tranquila ilustrativa de 500 mL. La velocidad cambia a lo largo del ciclo."));
    }else if(comparar){
        v.TieneRegla=true;
        v.ValorRegla=rapido;v.Registro(TEXT("Ventilación alveolar"),Num((vf-.15)*fr,2),TEXT("L/min"),
            Num(1000.*vf)+TEXT(" mL por ciclo    ·    ")+Num(fr)+TEXT(" ciclos/min    ·    150 mL en vías de conducción."));
    }
}
static void Conducto(Viaje& v,A& a,D& d,int o){
    auto& e=a.E;
    const double t=v.T;
    const double reducido=o==10?AnimarEntre(.12,.54,v.U):o==11?.82:.0;
    const double ejemplo=v.Ajuste>=0.?v.Ajuste:reducido;
    const double constr=ejemplo*.5,radio=1.-constr;
    const bool distal=o>=14;
    const double vel=v.Ajuste>=0.?v.Ajuste*2.8+.1:1.5;
    auto curva=[&](double x,double q,double capa){
        const double estrechar=o==11?AnimarEntre(-4.,.0,x)*(1.-AnimarEntre(.0,4.,x)):1.;
        const double onda=o==10?.0:.092*C(5.*q+x*.43)+.052*S(8.*q+x*.31)+.063*S(x*1.81+q*.43);
        const double r=3.14+capa+onda-(capa>.31?.0:3.14*constr*estrechar);
        return V(x,r*S(q),r*C(q));
    };
    // Un sector longitudinal de la pared queda abierto hacia el estudiante.
    for(int lado=0;lado<2;lado++){
        // El sector oculto se centra en +Y.
        auto superficie=[&](double x,double q){return curva(17.8*(x-.5),2.58+4.23*q,lado?.43:.0);};
        Parche(e,83,47,superficie,[&](double u,double w){
            double valor=.5+.24*C(53.*u)+.16*C(64.*w+u*6.);
            return Color(lado?0xAC5144:0xA13F46,lado?0xE58C6D:0xDE8172,valor);
        },lado==0);
        const double ang=lado?2.58:6.81;
        Parche(e,84,4,[&](double x,double r){return FMath::Lerp(curva(17.8*(x-.5),ang,.0),curva(17.8*(x-.5),ang,.43),r);},
            [](double u,double r){return Color(0xDE8174,0xFFB08B,.12+.83*r);},lado==0);
    }
    for(int m=0;m<11;++m){
        const double x=-8.15+m*1.58;
        TArray<V> nervio;
        for(int j=0;j<=27;++j)nervio.Add(curva(x,2.58+j*4.23/27.,.48));
        e.Tubo(nervio,.135,0xD89F81,8);
    }
    if(o==11)for(int m=0;m<28;++m){
        const double x=Variar(43.*m)*5.-2.5;
        V pos=curva(x,2.62+Variar(m+97.)*4.09,-.12);
        e.Bola(pos,V(.46,.21,.30)*(.62+Variar(m*91.+1.)*.66),0xE7BC7C,FRotator(17.*C(m),0,24.*S(m)),13);
    }
    const double flujo=distal?(v.Ajuste>=0.?v.Ajuste*38.+.2:1.):vel;
    const double k=distal?FMath::Clamp(flujo*.201,.216,2.05):1.;
    for(int j=0;j<59;++j){
        const double rho=FMath::Sqrt(Variar(j+124.))*.81;
        const double ang=Tau*Variar(11.+13.*j);
        const double u=Fr(Variar(j+712.)+t*(.366*(1.-rho*rho))*(distal?k:vel/1.5));
        const double deriv=distal?S(j*23.+2.93*t)*.594:.03;
        V p=curva((u-.5)*17.44,ang+.73*deriv,.0);
        p.Y*=rho;p.Z*=rho;
        if(distal){p.X+=.81*S(7.*j+3.2*t)+.33*C(21.*j+7.4*t);p.Z+=.3*C(7.*j+5.*t);}
        if(!distal&&j%5==2)e.Tubo({p-V(1.35*(1.-rho*rho),0,0),p},.026,0x439BBA,5);
        Gas(e,p,.115,true,t*3.+j);
    }
    v.Marcar(d,TEXT("Luz"),V(-4.,0.,0.),Celeste);
    v.Marcar(d,o==11?TEXT("Pared engrosada"):TEXT("Pared"),curva(2.3,6.78,.43),Coral);
    if(distal)v.Marcar(d,TEXT("Oxígeno"),V(3.,.7,.4),Menta);
    if(o<=11){
        v.TieneRegla=true;
        v.ValorRegla=ejemplo;v.Registro(TEXT("Resistencia relativa, tubo ideal"),Num(1./FMath::Pow(radio,4.),2)+TEXT(" ×"),TEXT("R inicial"),
            TEXT("Radio al ")+Num(100.*radio)+TEXT(" %    ·    misma longitud y viscosidad    ·    flujo laminar."));
    }else if(!distal){
        v.TieneRegla=true;
        v.ValorRegla=(vel-.1)/2.8;v.Registro(TEXT("Número de Reynolds"),TEXT("Re = ")+Num(vel*.010/.000015),TEXT("sin unidades"),
            TEXT("U = ")+Num(vel,2)+TEXT(" m/s    ·    d = 0,01 m    ·    ν = 0,000015 m²/s."));
    }else if(o>=15){
        v.TieneRegla=true;
        v.ValorRegla=(flujo-.2)/38.;v.Registro(TEXT("Número de Péclet"),TEXT("Pe = ")+Num(flujo/20.,2),TEXT("sin unidades"),
            TEXT("U = ")+Num(flujo,1)+TEXT(" mm/s   ·   L = 1 mm   ·   D = 20 mm²/s   ·   Tiempo por flujo ")+Num(1./flujo,3)+TEXT(" s."));
    }
    v.Localizar(a,d,V::ZeroVector,20.5,10.9,-77.+7.*C(t*.217),9.+5.*S(t*.178));
    v.Dibujo(a,d,distal?TEXT("Flujo y movimiento molecular"):TEXT("Corte longitudinal"),TEXT("MODELO    /    AIRE"),1.07);
}
}


namespace AstraArbolRespiratorio{
static void Volumen(Viaje& v,A& a,D& d,int o){
    // ACN1 pone el eje de las secciones en Y. La superficie está en µm.
    // El ancla es un vértice de la ventana CTR2 de la muestra de referencia.
    E& e=a.E;
    const double paso=12.5/540.8;
    const V origen(-66.52,81.9,-37.7);
    const double k=v.Corte>=0.?v.Corte:
        d.Curso>=6&&v.Manual<0? (v.TemaAlveolo==0?.41*AnimarEntre(.0,.92,v.U):.41+.52*AnimarEntre(.0,.82,v.U)):
        v.Manual==2?FMath::Clamp(v.U,.0,1.):d.Valor(TEXT("pasoO2"))==18?.89+.11*AnimarEntre(.0,2.25,v.Local):
        .89*AnimarEntre(.0,8.4,v.Local-2.8);
    e.Id=TEXT("p_saco");
    if(!v.Superficie||v.Especial!=17){
        a.MicroTC();e.Rotulos.Reset();
        v.Dibujo(a,d,TEXT("Parénquima humano"),TEXT("MICROTC    /    CTR2"),1.12);v.Especial=17;
    }else{
        v.Titulo=TEXT("Parénquima humano");v.Escala=TEXT("MICROTC    /    CTR2");
    }
    v.Fuente=TEXT("CTR2   ·   Salditt, Frohn y cols.   ·   CC BY 4.0");
    const double apertura=20.94*FMath::Pow(.141,k);
    const V centro=origen*paso*AnimarEntre(.0,1.,k);
    v.Localizar(a,d,centro,apertura,apertura*.85,-88.-8.*(1.-k),1.+12.*(1.-k));
    v.Marcar(d,TEXT("Tabique"),origen*paso,Ambar);
    v.Marcar(d,TEXT("Espacio aéreo"),V(-114.,55.,-37.)*paso,Celeste);
    if(k<.42)v.Marcar(d,TEXT("Borde del corte"),V(268.,50.,122.)*paso,Menta);
    v.TipoPlano=TEXT("micro");v.ValorRegla=k;v.TieneRegla=true;
    v.Registro(TEXT("Ancho de la muestra"),TEXT("540,8"),TEXT("µm"),
        TEXT("Muestra de otra persona. La malla usa pasos de 2,6 µm a partir del volumen original de 0,65 µm. El color identifica el relieve."));
}
static void Surfactante(Viaje& v,A& a,D& d){
    auto& e=a.E;const double t=v.T,k=AnimarEntre(.15,.67,v.U);
    // El polo externo mira al aire. Los pliegues de las inclusiones son
    // ilustrativos. Los radios de vesículas, lípidos y células usan escalas distintas.
    auto forma=[&](double x,double y){
        return -.49-.018*x*x+.33*C(y*.93)+.04*S(x*1.78+y*.47)+.06*S(t*1.61+x*.37);
    };
    for(int alto=0;alto<2;alto++){
        auto tabique=[&](double u,double w){
            double x=21.*(u-.5),y=8.*(w-.5);
            return V(x,y,forma(x,y)-alto*1.18);
        };
        Parche(e,93,31,tabique,[&](double u,double w){return Color(0xBC6B63,0xFFCE9D,.53+.23*C(19.*u-7.*w));});
    }
    for(int j=0;j<3;++j){
        const double x=-6.7+6.61*j,y=-.91+.49*j;
        const double z=forma(x,y);
        if(j!=1){
            e.Bola(V(x,y,z+.085),V(1.57,1.13,.44),0x905D82,FRotator::ZeroRotator,27);
            continue;
        }
        e.Bola(V(x,y,z+.29),V(2.28,2.02,1.96),0xC97159,FRotator(6.,-8.,0.),37);
        e.Bola(V(x-.47,y+1.32,z+.17),V(1.13,.68,.85),0x773D62,FRotator(4.,23.,0.),23);
        for(int l=0;l<4;++l){
            V pos(x+.18+.63*C(2.55*l),y+1.42+.17*l,z+1.23+.52*S(2.55*l));
            if(l==0)pos+=V(.5,.0,.76)*AnimarEntre(.0,.51,v.U);
            e.Bola(pos,V(.39,.35,.39),0xCD9342,FRotator::ZeroRotator,16);
            for(int h=0;h<4;h++){
                TArray<V> lam;
                for(int j1=0;j1<=25;++j1)lam.Add(pos+V(.413*S(j1*Tau/25),.0,.385*C(j1*Tau/25))*(1.-h*.22)+V(.0,.13+h*.077,.0));
                e.Tubo(lam,.022,0xFFE591,5);
            }
        }
        for(int j2=0;j2<27;j2++){
            double ang=Tau*j2/27.;
            V base=V(x+2.09*C(ang),y+1.4,z+.24+1.87*S(ang));
            e.Tubo({base,base+V(.18*C(ang),.004,.17*S(ang))},.049,0xE59477,6);
        }
    }
    e.Capa=1;
    auto pelicula=[&](double u,double w){
        double x=22.*(u-.5),y=8.1*(w-.5);
        return V(x,y,forma(x,y)+.75+2.02*FMath::Exp(-.23*x*x-.087*y*y));
    };
    Parche(e,65,15,pelicula,[](double u,double w){return uint32(0x77BFD2);});
    e.Capa=0;
    int total=17+FMath::FloorToInt(20*k);
    for(int i=0;i<total;i++){
        const double u=(i+.5)/total;
        V p=pelicula(u,.785);p.Z+=.04*S(t*2.+i);
        Lipido(e,p,V(.0,0,1.),.12,0x93DADD);
    }
    v.Marcar(d,TEXT("Neumocito II"),V(-1.02,1.76,.27),Coral);
    v.Marcar(d,TEXT("Cuerpo lamelar"),V(.24,1.71,1.36),Ambar);
    v.Marcar(d,TEXT("Surfactante"),pelicula(.68,.78),Menta);
    v.Marcar(d,TEXT("Líquido"),pelicula(.19,.62),Celeste);
    v.Localizar(a,d,V(.12,1.1,.71),20.-6.7*k,11.3-3.*k,-92.+9.*k,11.);
    v.Dibujo(a,d,TEXT("Superficie alveolar"),TEXT("CÉLULAS    /    CORTE"),.94);
    v.Registro(TEXT("Tensión superficial"),TEXT("Disminuye"),TEXT("interfaz aire y líquido"),
        TEXT("La cabeza polar de cada lípido mira al agua y las colas se orientan hacia el aire. Las dimensiones están ampliadas."));
}
static void Tabique(Viaje& v,A& a,D& d,int o){
    auto& e=a.E;
    const double t=v.T;
    const double curso=o==19?AnimarEntre(.0,.58,v.U):1.;
    const double fijo=v.Ajuste>=0.?v.Ajuste:d.Curso>=6&&v.Manual<0?v.DatoAlveolo:-1.;
    const double edema=o==23?(fijo>=0.?fijo:AnimarEntre(.04,.71,v.U)):.0;
    const double pared=o==22?(v.Ajuste>=0.?v.Ajuste:AnimarEntre(.11,.53,v.U)):.0;
    const double grueso=1.+pared+2.3*edema;
    const double fin=edema*1.8;
    const double H=.46*grueso;
    auto nivel=[&](double x,double y){
        return 1.89-.0097*x*x-.038*y*y+.047*C(t*1.39+.14*x)+.202*S(.53*x+.7)+.085*C(1.01*y-1.55)+.045*C(x*1.91+y*1.3);
    };
    auto z=[&](double x,double y,int c){
        return nivel(x,y)+(c==0?.14+fin:c==1?.0:c==2?-.163:c==3?-H+.154:-H);
    };
    const uint32 tintes[5]={0x7CDFF4,0xE29D82,0xF5CA96,0xE39174,0xB8504B};
    for(int capa=0;capa<5;capa++){
        e.Capa=capa==0?1:0;
        auto superficie=[&](double u,double w){
            const double x=23.*(u-.5),y=7.7*(w-.5);
            return V(x,y,z(x,y,capa));
        };
        Parche(e,104,32,superficie,[&](double u,double w){
            return Color(tintes[capa],capa==0?0x4798BFu:0xAE554Bu,.15+.092*S(33.*u+7.*w)+.065*C(93.*w+145.*u));
        });
        if(capa<4){
            e.Capa=capa==0||(capa==2&&o==23)?1:0;
            Parche(e,83,5,[&](double u,double w){
                const double x=23.*(u-.5),y=3.85;
                return V(x,y,Mezcla(z(x,y,capa),z(x,y,capa+1),w));
            },[&](double u,double w){return Color(capa==2&&o==23?0x67BCD6:tintes[capa],tintes[capa+1],w*.8);});
        }
    }
    e.Capa=0;
    V neum(-5.3,1.7,z(-5.3,1.7,1)+.11),endo(5.32,2.,z(5.32,2.,4)-.097);
    e.Bola(neum,V(1.85,1.34,.52),0x9C5B76,FRotator(8.,3.,1.),29);
    e.Bola(endo,V(1.52,.98,.41),0x8D4359,FRotator(-7.,-8.,5.),27);
    // El capilar se abre en el lado que mira al observador. La pared del
    // fondo conserva la curvatura y el espesor para que el corte sea legible.
    auto eje=[&](double x){return V(x,.32*S(.34*x),z(x,.0,4)-2.04-.08*C(.834*x));};
    auto arco=[&](double u,double w){
        double x=23.*(u-.5),ang=-1.54+w*3.93;
        double dis=.051*C(x*1.74-.313*ang)+.027*S(7.36*x-1.34*ang);
        return eje(x)+V(0.,-(3.12+dis)*C(ang),-(2.03+dis)*S(ang));
    };
    Parche(e,127,43,arco,[](double u,double w){return Color(0x722535,0xC55A52,.41+.23*S(31.*u+4.4*w)+.12*C(133.*u-65.*w)+.13*C(63.*u+11.*w));},true);
    TArray<V> borde;
    for(int j=0;j<=128;++j)borde.Add(arco(j/128.,1.));
    e.Tubo(borde,.111,0xE4876A,9);
    for(int tramo=0;tramo<8;tramo++){
        TArray<V> fibrilla;
        for(int j=0;j<=40;j++){
            double u=j/40.;
            fibrilla.Add(arco(u,.088+.124*tramo+.022*S(11.*u+tramo))+
                V(0,.041,.035));
        }
        e.Tubo(fibrilla,.018+.011*Variar(tramo+7.),tramo%2?0x8D3043:0xD57760,6);
    }
    for(int i=0;i<20;++i){
        const double s=(i+.53)/20.,w=.82+.101*S(23.*i+.14);
        e.Bola(arco(s,w),V(.82,.59,.202),Color(0x8C4148,0xD17061,Variar(17.+i)),
            FRotator(.96-5.*S(.13*i),18.*S(3.*i),.0),13);
    }
    for(int i=0;i<11;i++){
        double x=2.11*i-10.25;
        TArray<V> linea;
        for(int h=0;h<=20;++h){
            double y=-3.81+h*.38,xx=x+.21*S(.91*y+i*.72)+.144*C(2.71*y+.19*i);
            linea.Add(V(xx,y,z(xx,y,1)+.014));
        }
        e.Tubo(linea,.022,0xB26C5C,6);
    }
    const double po2=o==21&&fijo>=0.?fijo*100.:40.;
    V marcado(0.,0.,0.);double proximo=100.;
    for(int i=0;i<7;i++){
        double x=-16.8+33.6*Fr(i/7.+t*.048);
        const double avance=AnimarEntre(-10.8,10.8,x);
        const double tono=.48+.49*(po2/100.+.82*avance*(1.-po2/100.)/grueso);
        V q=eje(x)+V(0.,.18*S(.92*i+t*.78),.094*C(x*.74));
        e.Hematie(q,1.97,tono,FRotator(-1.09*x+3.*S(t+2.*i),24.*S(t*.58+i),34.+9.3*C(i*1.57+.94*t)));
        double costo=FMath::Abs(x-3.25);
        if(costo<proximo){marcado=q;proximo=costo;}
    }
    for(int i=0;i<47;++i){
        double x=23.*(Fr(Variar(i)*3.+t*.082)-.5),frente=2.1+.53*C(14.*i+.39*t);
        e.Bola(eje(x)+V(0.,frente,1.49*S(i*37.+.62*t)),V(.038,.036,.034)*(1.+Variar(i*3.7)),0xD38B6B,FRotator::ZeroRotator,6);
    }
    if(edema>.02){
        for(int i=0;i<21;++i){
            double x=-8.61+Variar(i)*17.22,y=3.19*Variar(i+14.);
            e.Bola(V(x,y,nivel(x,y)+fin*(.22+.46*Variar(3.88*i))),V(.118,.109,.131)*edema,0x90D3E4,FRotator::ZeroRotator,10);
        }
    }
    // Dos sentidos de cruce. Para el O2 se representa una población por lado.
    // Con presiones iguales se iguala el número medio de cruces y se mantiene la agitación.
    for(int i=0;i<58;++i){
        const bool ox=i<44,abajo=ox?i%2==0:i%3==0;
        const double vel=ox?.194*(abajo?1.:po2/100.)/grueso:.147/grueso;
        double fase=Fr(Variar(i+22.)+t*vel);
        if(!abajo)fase=1.-fase;
        double x=-10.84+21.68*Variar(i*9.+163.)+.28*S(i*1.8+t*3.4)+.21*C(t*5.97+i*.35);
        double y=2.63+.48*S(i*91.+.92*t);
        double alto=Mezcla(nivel(x,y)+fin+5.1,z(x,y,4)-3.14,fase)+.25*C(2.3*t+i*1.4)+.17*S(5.51*t+i*3.);
        if(o==24&&i%3==2)e.Bola(V(x,y,alto),V(.138),0xBF90D5,FRotator::ZeroRotator,9);
        else Gas(e,V(x,y,alto),.129,ox,i+2.8*t);
    }
    v.Marcar(d,TEXT("Neumocito I"),neum,Ambar);
    v.Marcar(d,TEXT("Endotelio"),endo,Coral);
    v.Marcar(d,TEXT("Eritrocito"),marcado,0xFFA181);
    v.Marcar(d,o==23?TEXT("Líquido"):TEXT("Película"),V(-2.16,3.37,z(-2.16,3.37,0)),Celeste);
    const double detalle=d.Curso>=6&&o==19?AnimarEntre(.14,.77,v.U):.0;
    v.Localizar(a,d,V(-.61*detalle,.52,.61-.31*H),24.-1.57*curso-3.31*detalle,
        14.1-.78*curso-1.38*detalle,-79.-9.*curso+6.51*S(.19*t),13.3-4.*curso+2.9*C(.22*t));
    v.Dibujo(a,d,TEXT("Barrera entre aire y sangre"),TEXT("CÉLULAS    /    CORTE"),1.06);
    if(o==21){
        v.TieneRegla=true;v.ValorRegla=po2/100.;v.Registro(TEXT("Diferencia de presión de O₂"),Num(100.-po2),TEXT("mmHg"),
            po2>99.99?FString(TEXT("Continúan los cruces en ambos sentidos con movimiento neto de O₂ nulo. El CO₂ sigue su propio gradiente.")):
            TEXT("Alvéolo a 100 mmHg y sangre a ")+Num(po2)+TEXT(" mmHg. En celeste, el O₂. En ámbar, el CO₂."));
    }else if(o==22){
        v.TieneRegla=true;v.ValorRegla=pared;v.Registro(TEXT("Transferencia relativa"),Num(100./grueso,1)+TEXT(" %"),TEXT("del inicio"),
            TEXT("Espesor × ")+Num(grueso,2)+TEXT("   ·   Misma diferencia de presión, misma área y mismo gas."));
    }else if(o==23){
        v.TieneRegla=true;v.ValorRegla=edema;v.Registro(TEXT("Edema ilustrado"),edema<.1?TEXT("Mínimo"):edema<.6?TEXT("Intersticial"):TEXT("Acumulación"),TEXT("líquido"),
            TEXT("El líquido interpuesto amplía la distancia. Si ocupa el espacio aéreo también dificulta su renovación."));
    }
}
}

namespace AstraArbolRespiratorio {
static void Cilios(Viaje& v,A& a,D& d){
    auto& e=a.E;
    const double t=v.T;
    for(int k=-5;k<=5;++k){
        const double x=k*1.78;
        const double altura=1.74+.22*S(3.*k);
        e.Bola(V(x,-.8,-2.5),V(1.13,1.36,2.68),0xC37F6C,FRotator::ZeroRotator,18);
        e.Bola(V(x,1.,-2.23),V(1.12,1.20,2.86),k==-2?0x91AD99:0xDE9079,FRotator::ZeroRotator,19);
        e.Bola(V(x,1.84,-2.78+.29*C(k*5.)),V(.56,.50,1.04),0x955577,FRotator(4.4*k,0.,0.),19);
        if(k==-2){
            for(int j=0;j<12;j++)e.Bola(V(x-.53+Variar(j)*1.14,1.85+.64*Variar(j+51.),-.32+Variar(j*3.)*.64),V(.18),0xA2D6B9);
            continue;
        }
        for(int j=0;j<14;++j){
            const double px=x+.215*(j%7-3),py=1.73-j/7*1.05;
            const V p(px,py,.34+.09*C(7.*px));
            const double ang=t*7.7+.76*px+.41*py;
            const double r=.61*S(ang);
            V punta=p+V(.42+1.02*r,.05*S(ang*1.4),altura-.44*FMath::Max(.0,C(ang)));
            Curva(e,p,p+V(-r*.26,0.,.68),punta+V(.64*C(ang),-.08,-.39),punta,.035,0xF4B17C,7,5);
        }
    }
    e.Capa=1;
    Parche(e,51,12,[&](double u,double w){return V(20.*(u-.5),5.*(w-.5),2.34+.11*S(u*24.+t*2.27));},
        [](double u,double w){return uint32(0x5CBFB7);});
    e.Capa=0;
    for(int j=0;j<21;++j){
        const double x=19.6*(Fr(.051*t+Variar(j+4.))-.5);
        e.Bola(V(x,3.*(Variar(j+43.)-.5),2.62+.15*C(j+t*3.1)),V(.12,.12,.134)*(1.+.56*Variar(j+1234.)),0xCFE2BA);
    }
    v.Marcar(d,TEXT("Cilios"),V(1.73,1.34,1.05),Ambar);
    v.Marcar(d,TEXT("Moco"),V(4.81,-.63,2.44),Menta);
    v.Marcar(d,TEXT("Caliciforme"),V(-3.56,1.4,-.29),Celeste);
    v.Localizar(a,d,V(.0,.0,-.68),20.37-4.9*AnimarEntre(.03,.61,v.U),10.77,-90.+11.*S(t*.208),6.);
    v.Dibujo(a,d,TEXT("Epitelio ciliado"),TEXT("BRONQUIO    /    CORTE"),1.);
    v.Registro(TEXT("Motor del cilio"),TEXT("Dineína"),TEXT("consume ATP"),TEXT("La flexión coordinada de los cilios desplaza la película de moco hacia la faringe."));
}
static void Red(Viaje& v,A& a,D& d){
    auto& e=a.E;const double t=v.T;
    for(int j=0;j<2;j++){
        const double s=j?1.:-1.;
        const uint32 color=j?0xB34339:0x7F3457;
        TArray<V> tronco;
        for(int h=0;h<=27;h++)tronco.Add(V(9.3*s+C(h*.23)*.47,1.7*S(h*.13),.441*(h-13.5)));
        e.Tubo(tronco,.38,color,17);
    }
    for(int j=0;j<7;++j){
        TArray<V> ram;
        for(int i=0;i<=47;++i){
            const double x=i/47.;
            ram.Add(V(18.5*(x-.5),1.7*S((j+1.)*.43)+.47*C(x*7.+j*.97),
                1.54*(j-3)+.45*C(11.*x+j*.66)+.21*S(18.*x)));
        }
        e.Capa=1;e.Tubo(ram,.28,0xCD6864,12);e.Capa=0;
        for(int i=0;i<11;i++){
            const double x=Fr(i/11.+.138*t*(.92+.08*C(j*3.))+j*.17);
            auto p=ram[FMath::FloorToInt(x*47.)],q=ram[FMath::FloorToInt(x*47.)+1];
            e.Hematie(FMath::Lerp(p,q,Fr(47.*x)),.234,.44+.48*x,FRotator(6.*C(j),23.,21.));
        }
        for(int i=4;i<45&&j<6;i+=7){
            auto p=ram[i];Curva(e,p,p+V(.38,.06,.41),p+V(-.22,.11,1.08),p+V(.21,.33,1.69),.104,0xBD5354,7,7);
        }
    }
    v.Marcar(d,TEXT("Entrada"),V(-9.1,.64,-2.1),Lila);
    v.Marcar(d,TEXT("Red capilar"),V(.06,.56,1.74),Ambar);
    v.Marcar(d,TEXT("Salida"),V(9.14,.75,3.21),Coral);
    v.Localizar(a,d,V(.0,.6,.12),23.21,13.27,-76.+11.*S(.24*t),12.);
    v.Dibujo(a,d,TEXT("Continuidad vascular"),TEXT("RECREACIÓN    /    RED"),1.13);
    v.Registro(TEXT("Observación de capilares"),TEXT("1661"),TEXT("Malpighi"),TEXT("Reconstrucción didáctica del principio. La red dibujada no reproduce un campo original del microscopio."));
}
}
void FAstraViajeOxigeno::Respiracion(FAstraAtlas& a,FAstraParalelo& d,int o){
    using namespace AstraArbolRespiratorio;
    if(Actual==2){Volumen(*this,a,d,o);return;}
    if(Actual==1||o==20||o==25||o==27||o==29||o==30){Torax(*this,a,d,o<=9?o:6);return;}
    Fuente=TEXT("Recreación 3D   ·   Movimiento y tamaño ilustrativos");
    if(o<=16){Conducto(*this,a,d,FMath::Max(o,10));return;}
    if(o<=18){Surfactante(*this,a,d);return;}
    if(o==26){Red(*this,a,d);return;}
    if(o==28){Cilios(*this,a,d);return;}
    Tabique(*this,a,d,o);
}