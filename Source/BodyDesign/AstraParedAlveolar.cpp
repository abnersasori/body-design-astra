#include "AstraEpitelioPiezas.h"
namespace AstraParedAlveolar {
static void ParteDelEpitelio(Tour& v,A& a,D& d,int m){
    auto& e=a.E;
    double t=v.Ajuste>=0.?v.Ajuste*7.6:v.T;
    const double avance=Fr(t/7.6),p=AnimarEntre(.035,.722,v.U);
    const bool cerca=m==1||m==2||m==3;
    const bool salida=m==4,agua=m==6||m==7;
    const bool participa=m==5||agua||m==18;
    const double xNa=-2.89,xK=2.61,frente=2.51;
    const double llenado=m==7?.48+.42*C(t*.54):.26;
    auto apical=[&](double x,double y){return Limite(x,y,t,true);};
    auto basal=[&](double x,double y){return Limite(x,y,t,false);};
    auto liquido=[&](double u,double w){
        double x=(u-.5)*23.,y=7.8*(w-.5);
        return V(x,y,apical(x,y)+1.92+llenado+.073*C(.77*x+2.41*t)+.035*S(y*1.7+t));
    };
    const V canal(xNa,frente,apical(xNa,frente)),bomba(xK,frente,basal(xK,frente));
    const double esc=.0185;
    Bicapa(e,23.,5.04,.231,.302,apical,[&](double x){return FMath::Abs(x-xNa)<.44||(participa&&FMath::Abs(x-6.41)<.49);});
    Bicapa(e,23.,5.04,.242,.315,basal,[&](double x){return FMath::Abs(x-xK)<.92||(participa&&FMath::Abs(x-6.41)<.49);});
    // Cara posterior de la célula y bordes de unión con las vecinas.
    Parche(e,76,22,[&](double u,double w){
        const double x=23.*(u-.5),y=-2.52-.54*S(3.14*w)+.14*C(x*.68+w*4.);
        return V(x,y,Mezcla(basal(x,y),apical(x,y),w));
    },[](double u,double w){return Color(0x662F3C,0xBA705E,.34+.22*C(5.*u+.82*S(8.*w))+.13*S(35.*u+4.*w)+.07*C(62.*u-7.*w));},true);
    for(double s:{-1.,1.}){
        auto pared=[&](double u,double w){
            const double y=5.*(u-.5),x=s*8.71+.23*C(u*4.+w*13.)+.09*S(w*24.);
            return V(x,y,Mezcla(basal(x,y),apical(x,y),w));
        };
        Parche(e,23,32,pared,[&](double u,double w){return Color(0x774451,0xD88865,.48+.31*S(u*23.+w*42.));},s>0.);
        for(int j=0;j<3;j++){
            TArray<V> bucle;
            for(int h=0;h<=29;h++)bucle.Add(pared(h/29.,.79+j*.061));
            e.Tubo(bucle,.101,0xD59274,9);
        }
    }
    // Orgánulos en la profundidad del corte, fuera de la franja de transporte.
    const V nuc(-5.22,-.53,-.32);
    e.Bola(nuc,V(2.4,1.43,1.44),0x87547B,FRotator(12.,8.,.0),32);
    e.Bola(nuc+V(.6,1.,.15),V(.61,.44,.57),0x5C335D,FRotator::ZeroRotator,17);
    for(int j=0;j<10;j++){
        double h=j/9.;
        V q=nuc+V(-2.+h*4.,.3,1.02-.25*C(h*5.));
        e.Bola(q,V(.21,.25,.16),0xAE6C85,FRotator::ZeroRotator,11);
    }
    Mito(e,V(3.81,-.13,.82),.79,22.,t);
    Mito(e,V(-6.75,.54,-1.96),.6,-17.,t);
    for(int i=0;i<3;i++){
        TArray<V> ter;
        for(int j=0;j<=31;j++){
            double u=j/31.;
            ter.Add(V(-4.31+2.66*u,-.92+.09*C(7.*u),1.83-.177*i+.05*C(13.*u+i*1.1)+.33*S(5.*u)));
        }
        e.Tubo(ter,.103,0xCA7258,8);
    }
    for(int j=0;j<42;++j){
        const double x=16.1*(Variar(j+10.)-.5),y=-2.17+2.*Variar(16.+j*17.),z=3.7*(Variar(3.*j+91.)-.5);
        e.Bola(V(x,y,z)+Ruido(.65*t,j,.069),V(.075,.1,.09)*(1.+.52*Variar(j*7.6)),j%3==2?0xD59466:0xAB6A63,FRotator::ZeroRotator,8);
    }
    e.Capa=1;
    Parche(e,66,16,liquido,[](double,double){return uint32(0x639CB7);});
    Parche(e,51,10,[&](double u,double w){
        V q=liquido(u,.97);
        q.Z=Mezcla(q.Z,apical(q.X,q.Y)+.22,w);
        return q;
    },[](double u,double w){return Color(0x5489A4,0x1D475A,.39+.27*C(u*18.+w*3.));});
    e.Capa=0;
    AstraCanalENaC::Dibujar(e,canal,esc,FRotator::ZeroRotator,true);
    // El paso por el canal se ilustra a un lado del modelo para no presentar
    // una vía atómica inventada como si estuviera resuelta en el mapa.
    const double adm=AnimarEntre(.35,.44,avance)*(1.-AnimarEntre(.51,.58,avance));
    const double emi=AnimarEntre(.61,.69,avance)*(1.-AnimarEntre(.79,.88,avance));
    ProteinaCorta(e,bomba,.82,adm,emi);
    const double ritmo=m==18?.24:1.;
    // El número de partículas no expresa concentraciones clínicas.
    const int nf=cerca?51:29;
    for(int j=0;j<nf;++j){
        double x=(cerca?xNa+.54:0.)+(cerca?11.:19.)*(Variar(9.+j*5.)-.5);
        const double y=-.86+4.52*Variar(7.+j*17.);
        V q(x,y,apical(x,y)+.44+1.33*Variar(35.+9.*j));
        q+=Ruido(1.27*t,j,.144);
        if(FMath::Abs(x-xNa)>.86)Ion(e,q,j%4?Sodio:Cloro,.084+.039*Variar(j*7.+13.));
    }
    if(cerca){
        for(int j=0;j<8;j++){
            V q(canal.X-3.+j*.91,3.37,canal.Z+(j%2?.68:-.68));
            const double signo=j%2?.0:1.;
            if(m!=3||FMath::Abs(q.X-canal.X)<1.)continue;
            e.Tubo({q-V(.102,0.,0.),q+V(.102,0.,0.)},.027,signo>0.?0xFFA4A4:0x98EDF2);
            if(signo<.5)e.Tubo({q-V(0.,0.,.102),q+V(0.,0.,.102)},.027,0x98EDF2);
        }
    }
    V pNa=canal;
    for(int j=0;j<5;j++){
        const double tau=Fr(t*ritmo/7.6+j*.2);
        const V iz=canal+V(.12,1.01,1.78),der=canal+V(.17,1.,-1.);
        V q;
        if(tau<.24)q=FMath::Lerp(iz,der,AnimarEntre(.0,.24,tau));
        else if(tau<.59)q=Bezier(der,der+V(1.,-.31,-1.51),bomba+V(-.83,.33,3.27),bomba+V(0,.43,1.79),(tau-.24)/.35);
        else q=FMath::Lerp(bomba+V(0,.43,1.79),bomba+V(.23,.39,-1.82),AnimarEntre(.59,1.,tau));
        q+=Ruido(t*1.37,j,.093);
        if(j==0)pNa=q;
        Ion(e,q,Sodio,.172);
    }
    for(int j=0;j<13;j++){
        V q(-8.4+16.8*Variar(7.+j*3.),1.+2.19*Variar(14.+j*9.),-4.-1.77*Variar(1.+7.*j));
        Ion(e,q+Ruido(t,j,.14),j%2?Sodio:Potasio,.124);
    }
    if(participa){
        for(double lado:{-1.,1.}){
            V q(6.41,frente,(lado>0.?apical(6.41,frente):basal(6.41,frente)));
            for(int j=0;j<5;j++){
                V u=q+V(.354*C(j*1.26),.314*S(j*1.26),.0);
                e.Bola(u,V(.151,.155,.571),0x65975D,FRotator(C(j*1.26)*11.,.0,0.),12);
            }
        }
        for(int j=0;j<4;j++){
            double f=Fr(t*.139*ritmo+j*.25);
            V q=V(6.41,frente+.55,Mezcla(4.66,-5.,f))+Ruido(t*1.64,j,.084);
            Ion(e,q,Cloro,.148);
        }
    }
    if(agua){
        for(int j=0;j<18;j++){
            double f=Fr(.131*t+Variar(j*17.));
            V q=V(-.71+.92*S(j*7.34),3.,Mezcla(4.61,-5.31,f))+Ruido(t*1.62,j,.155);
            H2O(e,q,t+j*1.46,.142);
        }
    }
    if(cerca){
        v.Marcar(d,TEXT("Canal ENaC"),canal+V(.11,.8,1.36),Menta);
        v.Marcar(d,TEXT("Sodio"),canal+V(.16,1.,-.74),Celeste);
        v.Marcar(d,TEXT("Bicapa"),canal+V(2.,0.,.32),Ambar);
        v.Marcar(d,TEXT("Citoplasma"),canal+V(2.27,.0,-1.51),Coral);
    }else{
        if(!salida)v.Marcar(d,TEXT("ENaC"),canal+V(.31,.14,1.3),Menta);
        if(m==0)v.Marcar(d,TEXT("Núcleo"),nuc,0xD9A0CA);
        v.Marcar(d,TEXT("Bomba Na⁺/K⁺"),bomba+V(.43,.15,.99),Ambar);
        if(salida){
            v.Marcar(d,TEXT("Mitocondria"),V(3.81,.16,.82),Coral);
            v.Marcar(d,TEXT("Intersticio"),bomba+V(-1.3,.4,-1.61),Lila);
        }else if(participa)v.Marcar(d,TEXT("Cloruro"),V(6.41,frente,apical(6.41,frente)),0xBAEA91);
        else v.Marcar(d,TEXT("Cara apical"),V(4.,2.53,apical(4.,2.53)),Celeste);
        if(agua)v.Marcar(d,TEXT("Agua"),V(-.91,2.95,.07),Celeste);
        else if(m==5)v.Marcar(d,TEXT("Sodio"),pNa,Celeste);
    }
    const double k=cerca? (m==1?.73*p+.27:1.):salida?.92*p:0.;
    V cc=FMath::Lerp(V(.11,.14,-.06),cerca?canal+V(.03,.0,.12):bomba+V(.0,.0,.75),k);
    const double alto=Mezcla(14.2,cerca?6.96:8.41,k);
    v.Localizar(a,d,cc,Mezcla(24.,10.41,k),alto,-97.+12.*S(t*.167),9.+3.2*C(t*.249));
    v.Fuente=TEXT("Fisiología ilustrada   /   6BQN como referencia de forma");
    v.Dibujo(a,d,cerca?TEXT("Cara en contacto con el líquido"):salida?TEXT("Salida desde el citoplasma"):TEXT("Transporte a través del epitelio"),TEXT("CORTE    /    MODELO"),1.04);
    v.TieneRegla=true;v.ValorRegla=avance;v.TipoPlano=TEXT("alv_paso");
    const TCHAR* datos[]={TEXT("Dos caras"),TEXT("Na⁺"),TEXT("10 a 1"),TEXT("−60 mV"),TEXT("Na⁺ / K⁺"),TEXT("Na⁺ y Cl⁻"),TEXT("H₂O"),TEXT("Balance")};
    const TCHAR* uni[]={TEXT("polaridad"),TEXT("entra"),TEXT("fuera / dentro"),TEXT("en el interior"),TEXT("bomba"),TEXT("rutas de sal"),TEXT("flujo neto"),TEXT("entrada y salida")};
    if(m==18)v.Registro(TEXT("Dos puntos de la misma vía"),TEXT("En serie"),TEXT("canal y bomba"),d.Texto(TEXT("idea")));
    else v.Registro(TEXT("Epitelio alveolar    /    Escenario ilustrativo"),datos[m],uni[m],
      v.Manual==5&&d.Valor(TEXT("nivelAlv"))!=5?TEXT("La cara apical recibe sodio. La bomba de la base alimentada por ATP contribuye al gradiente. Elegí ENaC o Bomba para ampliarlos."):d.Texto(TEXT("idea")));
}
}
void FAstraViajeOxigeno::Epitelio(FAstraAtlas& a,FAstraParalelo& d){
    using namespace AstraParedAlveolar;
    const int m=FMath::Clamp(TemaAlveolo,0,18);
    if(m>=8&&m<=13)Sintetizar(*this,a,d,m);
    else if(m==14)VolumenDeCanales(*this,a,d);
    else if(m>=15&&m<=17)CicloDePuertas(*this,a,d,m);
    else ParteDelEpitelio(*this,a,d,m);
    Segmentos=a.E.Piel[0].I.Num()/3;
}
