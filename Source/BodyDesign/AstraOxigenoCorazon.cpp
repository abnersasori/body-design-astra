#include "AstraViajeOxigeno.h"
#include "AstraRiegoRegional.h"
#include "AstraPanelParalelo.h"
#include "AstraOxigenoFormas.h"
#include "Circulacion.h"

bool FAstraAtlas::CicloAislado(TArray<FAstraFlujo>& serie)const{
    if(!A||!A->Listo||A->Red.n<=0)return false;
    // Un banco independiente conserva la red vascular del proyecto. No se
    // cambia el caso activo ni se mezclan sus cantidades con el ejemplo Doppler.
    Sangre::FCirc c;
    c.Inicia(A->Red);c.fc=80.;c.T=c.T1=.75;
    c.Rf.on=false;c.aut=false;c.refill=false;
    c.q=A->Ci.q;
    c.Paso(7.5);
    serie.Reset();serie.Reserve(300);
    for(int i=0;i<300;i++){
        FAstraFlujo f;
        f.Latido=c.t/FMath::Max(.1,c.T);f.Frecuencia=60./FMath::Max(.1,c.T);
        f.Pvi=c.Plv;f.Pai=c.Pla;f.Pao=c.P[0];f.Vvi=c.V;
        f.Pvd=c.Pvd;f.Pad=c.Pra;f.Pap=c.Ppa;
        f.Qmi=c.Qm;f.Qao=c.Qa;f.Gasto=c.ult.gc;
        if(!FMath::IsFinite(f.Vvi)||!FMath::IsFinite(f.Pvi)||f.Vvi<4.||f.Vvi>375.){serie.Reset();return false;}
        serie.Add(f);c.Paso(.0025);
    }
    return true;
}
namespace AstraLatidoO2 {
using namespace AstraCapaCelular;
using namespace AstraLienzoParalelo;
using A=FAstraAtlas;
using Viaje=FAstraViajeOxigeno;
static void Oxigeno(Viaje& v,A& a,D& d,int o){
    E& e=a.E;const double t=v.T;
    const bool sensor=o==51;
    const double hb=v.Ajuste>=0.?7.+11.*v.Ajuste:o==52?15.-5.*AnimarEntre(.13,.64,v.U):15.;
    const int cantidad=FMath::RoundToInt(18.*hb/15.);
    const double sat=1.;
    for(int j=0;j<2;j++){
        double s=j?1.:-1.;
        auto borde=[&](double u,double w){
            double x=24.*(u-.5),ang=(w-.5)*1.7;
            const double pul=1.+.031*S(t*7.35-.095*x);
            double alto=2.43*FMath::Abs(C(ang));
            return V(x,3.13*S(ang),s*alto*pul+.08*C(t*2.7+x*.39));
        };
        Parche(e,58,18,borde,[&](double x,double m){return Color(0x822E38,0xE28673,.5+.25*C(92.*x+m)+.091*S(176.*x));},j==1);
        for(int i=0;i<10;++i){
            V p=borde((.55+i)*.10,.904);
            e.Bola(p,V(1.27,.48,.26),0xB75954,FRotator(4.*S(i),4.,6.),14);
            e.Bola(p+V(0.,.31,.09),V(.56,.21,.197),0x82385A,FRotator(6.,0.,0.),13);
        }
    }
    for(int i=0;i<cantidad;i++){
        double x=22.4*(Fr(i/double(cantidad)+.091*t)-.5);
        double y=1.35*S(i*Tau/3.+1.7)+.17*C(2.1*t+i);
        const double z=(i%2?1.:-1.)*(.86+.155*C(2.*t+3.*i));
        e.Hematie(V(x,y,z),1.22,sat,FRotator(12.+23.*C(t*2.+i),i*13.,8.+15.*S(3.*t+i)));
    }
    if(sensor){
        e.Caja(V(0.,0.,4.52),V(2.1,1.91,.33),0x536079);
        e.Caja(V(0.,0.,-4.42),V(2.04,1.86,.32),0x34495C);
        for(int k=0;k<2;k++){
            const uint32 c=k?0xDA689A:0xFF5034;
            double x=k?.95:-.95;
            e.Bola(V(x,.0,4.14),V(.57,.57,.26),c,FRotator::ZeroRotator,15);
            e.Capa=1;
            for(int j=0;j<5;j++){
                e.Tubo({V(x,.0,4.17),V(j*.27-.51,.0,-4.09)},.064,c,7);
            }
            e.Capa=0;
            double alto=4.1-8.1*Fr(.83*t+.5*k);
            e.Bola(V(x*(alto+4.09)/8.19,2.41,alto),V(.107),c);
        }
        v.Marcar(d,TEXT("Dos emisores"),V(-.88,.0,4.1),Ambar);
        v.Marcar(d,TEXT("Detector"),V(.0,0.,-4.4),Menta);
        v.Registro(TEXT("Pulsioximetría"),TEXT("SpO₂"),TEXT("estimación"),TEXT("Rojo e infrarrojo. Al infrarrojo se le asigna un color para poder seguirlo en el dibujo."));
    }else{
        if(o==53)for(int j=0;j<28;++j){
            Gas(e,V(21.*(Fr(j*.62+t*.091)-.5),1.68+.16*C(j+t),1.48*S(j*5.+t*1.13)),.113,true,t+j);
        }
        v.TieneRegla=true;
        v.ValorRegla=(hb-7.)/11.;v.Registro(o==52?TEXT("Oxígeno unido a la Hb"):TEXT("Oxígeno total en la sangre"),Num(1.34*hb+(o==53?.3:.0),1),TEXT("mL O₂/dL"),
            TEXT("Hb de ")+Num(hb,1)+TEXT(" g/dL   ·   SaO₂ del 100 %   ·   ")+(o==52?TEXT("1,34 mL O₂/g de Hb."):TEXT("0,3 mL/dL disueltos a 100 mmHg.")));
    }
    v.Marcar(d,TEXT("Glóbulos rojos"),V(6.14,.4,1.02),Coral);
    v.Marcar(d,TEXT("Plasma"),V(-4.36,.0,-.26),Celeste);
    v.Localizar(a,d,V::ZeroVector,23.86,sensor?13.31:11.3,-78.-6.*S(t*.161),11.15);
    v.Dibujo(a,d,sensor?TEXT("Lectura del pulso"):TEXT("Hemoglobina y contenido"),TEXT("SANGRE    /    ESQUEMA"),1.1);
}
static void Conduccion(Viaje& v,A& a,D& d,int o,double lat){
    const auto& reg=AstraAtlasRiego::Registro();auto& e=a.E;
    const double sistole=AnimarEntre(.26,.49,lat)*(1.-AnimarEntre(.53,.77,lat));
    const V nodo(-1.69,1.56,49.34),av(.25,2.88,45.13),haz(1.38,3.41,43.85);
    const bool der=o==61;
    for(int id:{1941,1940,1942,1939,1938,1947,1948,1745,1675,2140,1258,1590,1557}){
        bool derecha=id==1941||id==1940||id==1938||id==1948||id==1745||id==1675||id==2140;
        if((der&&!derecha)||(o==60&&derecha))continue;
        if(auto* m=reg.Pieza(id)){
            const bool vent=id==1940||id==1939;
            const bool velo=m->Tipo==0;
            auto& g=e.Piel[velo?1:0];
            const int desde=g.V.Num();
            m->Dibujar(e,v.T,velo);
            if(vent){
                const V centro=id==1940?V(1.69,4.4,43.97):V(3.84,2.25,43.78);
                for(int j=desde;j<g.V.Num();j++)g.V[j]=centro+(g.V[j]-centro)*(1.-.083*sistole);
            }
        }
    }
    if(o==60){
        V raiz(1.17,2.13,46.18),extremo(-.33,1.94,49.18);
        if(auto* m=reg.Pieza(1257))m->Dibujar(e,v.T,false);
        for(int i=0;i<21;i++){
            const double w=Fr(i/21.+.38*v.T);
            const auto p=w<.46?Bezier(V(3.48,1.93,42.6),V(2.32,2.,43.76),V(1.32,2.34,45.28),raiz,w/.46):
                Bezier(raiz,V(.9,2.1,47.99),V(.19,2.11,48.93),extremo,(w-.46)/.54);
            e.Hematie(p+V(.18*C(i*5.),.22*S(i*5.),.0),.141,.99,FRotator(31.*i,v.T*21.+47.*i,.0));
        }
        v.Marcar(d,TEXT("Ventrículo izq."),V(3.48,1.93,42.6),Coral);
        v.Marcar(d,TEXT("Raíz aórtica"),raiz,Ambar);
        v.Marcar(d,TEXT("Hacia el cuerpo"),extremo,Menta);
    }else if(!der){
        auto pulso=[&](V p0,V p1,V p2,V p3,double inicio,double fin,double r){
            Curva(e,p0,p1,p2,p3,r*.33,0xBA8537);
            double u=FMath::Clamp((lat-inicio)/(fin-inicio),.0,1.);
            if(u>.0&&u<1.)e.Bola(Bezier(p0,p1,p2,p3,u),V(r),0xFFF692,FRotator::ZeroRotator,14);
        };
        e.Bola(nodo,V(.22+.22*(1.-AnimarEntre(.0,.15,lat))),0xFFB540);
        pulso(nodo,V(-1.97,4.84,48.06),V(-1.18,5.28,46.54),av,.0,.16,.17);
        pulso(nodo,V(.57,2.16,49.06),V(2.81,.16,48.04),V(3.29,.85,46.35),.01,.18,.152);
        e.Bola(av,V(.20+.11*AnimarEntre(.11,.18,lat)*(1.-AnimarEntre(.21,.28,lat))),0xFF9E40);
        pulso(av,av+V(.46,.7,.0),haz+V(.0,.24,.71),haz,.23,.29,.17);
        for(auto lado:{-1.,1.})for(int j=0;j<7;j++){
            const double x=1.4+2.39*lado+2.45*j/7.;
            V punta(2.9+.057*j,3.68+.71*lado,40.+.18*j);
            V destino(x,2.22+.47*j,43.6+j*.29);
            pulso(haz,haz+V(lado*.46,.47,-2.),punta+V(lado,.0,.17),punta,.29,.40,.094);
            pulso(punta,punta+V(1.75*lado,.06,.0),destino-V(.0,.0,1.8),destino,.4,.49,.113);
        }
        v.Marcar(d,TEXT("Nodo sinusal"),nodo,Ambar);
        v.Marcar(d,TEXT("Nodo AV"),av,Coral);
        v.Marcar(d,TEXT("Haz de His"),haz,Menta);
        if(o==55)v.Marcar(d,TEXT("Fibras rápidas"),V(4.7,3.57,41.44),Celeste);
    }else{
        V a0(-1.34,1.57,51.33),a1(-1.12,3.11,46.35),a2(1.29,4.19,42.51),a3(3.63,3.74,47.91);
        for(int i=0;i<19;i++){
            const double t=Fr(i/19.+.292*v.T);
            const double q=Fr(t*3.);
            V p=t<1./3.?Bezier(a0,a0+V(.0,.0,-1.61),a1+V(-1.08,.16,.88),a1,q):
                t<2./3.?Bezier(a1,V(-2.,4.,43.26),V(.6,4.,42.07),a2,q):Bezier(a2,V(3.,5.8,40.6),V(3.78,4.31,46.02),a3,q);
            e.Hematie(p,.142,.37,FRotator(i*61.,t*360.,2.3));
        }
        v.Marcar(d,TEXT("Vena cava"),a0,Celeste);
        v.Marcar(d,TEXT("Aurícula D"),a1,Lila);
        v.Marcar(d,TEXT("Ventrículo D"),a2,Menta);
        v.Marcar(d,TEXT("Hacia el pulmón"),a3,Ambar);
    }
    v.Localizar(a,d,V(1.52,2.03,45.55),18.6,15.6,-101.+8.*S(v.T*.23),-6.);
    v.Fuente=(der||o==60)?TEXT("BodyParts3D   ·   Trayecto de sangre ilustrado"):TEXT("BodyParts3D   ·   Propagación eléctrica ilustrada");
    v.Dibujo(a,d,o==60?TEXT("Del ventrículo a la aorta"):der?TEXT("Lado derecho"):TEXT("Activación del corazón"),TEXT("CORAZÓN    /    CORTE"),1.2);
}
}


void FAstraViajeOxigeno::Circulacion(FAstraAtlas& a,FAstraParalelo& d,int o){
    using namespace AstraLatidoO2;
    if(o<=53){Oxigeno(*this,a,d,o);return;}
    const double ciclo=Ajuste>=0.?Ajuste:Fr((T+.027)/3.);
    ValorRegla=ciclo;
    if(o<=55||o==61){
        Conduccion(*this,a,d,o,ciclo);
        TieneRegla=true;
        Registro(o==61?TEXT("Retorno venoso"):TEXT("Fase del ciclo ilustrado"),Num(100.*ciclo)+TEXT(" %"),TEXT("cámara lenta"),
            o==61?TEXT("La sangre que ya cedió oxígeno llega a la aurícula derecha. Los discos indican la dirección general."):
            ciclo<.17?TEXT("El estímulo se propaga por el tejido de ambas aurículas."):ciclo<.24?TEXT("La pausa en el nodo auriculoventricular da tiempo para completar el llenado."):
            ciclo<.52?TEXT("El haz y sus ramas reparten la excitación. La contracción sigue al estímulo eléctrico."):
            TEXT("La activación ha pasado. La recuperación prepara el latido siguiente."));
    }else if(o<=59){
        auto& e=a.E;
        if(Pulsos.Num()==0&&!a.CicloAislado(Pulsos)){
            Organos(a,d,false);return;
        }
        e.Flujo=Pulsos[FMath::Clamp(int(ciclo*Pulsos.Num()),0,Pulsos.Num()-1)];
        e.Id=o==56?TEXT("c_mitral"):TEXT("c_aorta");e.T=T*.25;
        AstraCardio(e);
        Localizar(a,d,e.CentroCam,23.62,13.78,-90.+11.*S(T*.214),4.41);
        Fuente=TEXT("Modelo de circulación cerrado   ·   Corte ilustrativo");
        Dibujo(a,d,TEXT("Ventrículo izquierdo"),TEXT("MODELO   /   80 LAT/MIN"),1.19);
        auto& f=e.Flujo;
        if(o<=57){
            TieneRegla=true;
            Registro(f.Qmi>1.?TEXT("Llenado"):f.Qao>1.?TEXT("Eyección"):TEXT("Ambas válvulas cerradas"),
                Num(f.Pvi,1),TEXT("mmHg"),
                TEXT("Presión del ventrículo izquierdo. En la aurícula ")+Num(f.Pai,1)+TEXT(" mmHg y en la aorta ")+Num(f.Pao,1)+TEXT(" mmHg."));
        }else if(o==58){
            const double vel=Ajuste>=0.?10.+Ajuste*24.:20.;
            TieneRegla=true;
            ValorRegla=(vel-10.)/24.;Registro(TEXT("Volumen sistólico del ejemplo"),Num(3.*vel,1),TEXT("mL"),
                TEXT("Área de 3 cm² × integral velocidad-tiempo de ")+Num(vel,1)+TEXT(" cm. Ejemplo independiente de la simulación."));
        }else{
            TieneRegla=true;
            const double cantidad=Ajuste>=0.?40.+Ajuste*60.:60.;
            ValorRegla=(cantidad-40.)/60.;Registro(TEXT("Gasto cardíaco del ejemplo"),Num(cantidad*80./1000.,2),TEXT("L/min"),
                Num(cantidad,1)+TEXT(" mL/latido × 80 latidos/min. El ejemplo aritmético tiene su propio volumen de eyección."));
        }
    }else{
        Conduccion(*this,a,d,60,ciclo);
        const double gasto=Ajuste>=0.?2.+6.*Ajuste:4.8;
        TieneRegla=true;
        ValorRegla=(gasto-2.)/6.;Registro(TEXT("Aporte sistémico de oxígeno"),Num(gasto*204.,1),TEXT("mL O₂/min"),
            Num(gasto,2)+TEXT(" L/min × 10 dL/L × 20,4 mL de O₂/dL. El consumo será solo una parte del aporte."));
    }
}