#include "AstraEpitelioPiezas.h"
namespace AstraParedAlveolar {
void VolumenDeCanales(Tour& v,A& a,D& d){
    auto& e=a.E;
    const double u=v.Ajuste>=0.?v.Ajuste:v.U;
    const double t=u*9.;
    auto altura=[](double x,double y){return 1.25+.24*C(.74*x+.11*y);};
    auto ubic=[](int j){return -6.63+4.42*j;};
    Bicapa(e,20.,4.,1.11,.342,altura,[&](double x){
        for(int j=0;j<4;j++)if(FMath::Abs(x-ubic(j))<1.11)return true;
        return false;
    });
    // Registro ideal de canales binarios independientes. Escala adimensional.
    // Los intervalos son elegidos para la lección y no representan el PDB.
    const bool bloqueo=d.N==29;
    auto canal=[&](int j,double x){
        if(x<.0)return .0;
        if(bloqueo&&x>.53&&j!=3)return .0;
        const double f=Fr((3.2+j*.51)*x+.193*j);
        return AnimarEntre(.085,.139,f)*(1.-AnimarEntre(.607,.66,f));
    };
    auto corriente=[&](double x){
        int num=0;for(int j=0;j<4;j++)if(canal(j,x)>.5)++num;
        return num;
    };
    for(int j=0;j<4;j++){
        double x=ubic(j);
        V c(x,1.98,altura(x,1.98));
        double k=canal(j,u);
        for(double lado:{-1.,1.}){
            for(int l=0;l<3;l++){
                V q=c+V(lado*(.31+.44*k+.131*l),-.32*l,.02*l);
                V base=q+V(.41*lado,0.,-1.47),punta=q+V(.64*lado,0.,1.55);
                Curva(e,base,q+V(-lado*.21,.31,-.31),q+V(-lado*.13,-.12,.45),punta,.245,l==0?0x6CC8C4:0x478986,11,9);
                e.Bola(punta,V(.56,.51,.64),l==0?0x7AC9BD:0x689D9B,FRotator(.0,9.*l,27.),13);
            }
        }
        for(int n=0;n<3;n++){
            double f=Fr(t*.91+n/3.+.931*j);
            double dz=Mezcla(3.06,-3.27,f)*k+(1.-k)*(2.36+.63*S(4.*t+n*7.76));
            Ion(e,c+V(.17*C(j+t+n),.34,dz),Sodio,.138);
        }
        if(bloqueo&&u>.52&&j!=3){
            e.Bola(c+V(.0,.23,1.46),V(.46,.48,.26),0xF77759,FRotator::ZeroRotator,15);
        }
        if(!j)v.Marcar(d,TEXT("Canal"),c+V(-.87,.1,.56),Menta);
        if(j==2)v.Marcar(d,bloqueo&&u>.53?TEXT("Bloqueo"):k>.5?TEXT("Abierto"):TEXT("Cerrado"),c+V(.12,.23,1.47),Ambar);
    }
    // Cada escalón vertical corresponde a otro canal en el estado conductor.
    const V origen(-8.,2.48,-5.66);
    e.Tubo({origen+V(0.,0.,2.52),origen,origen+V(16.,0.,0.)},.032,0x6995AB,6);
    TArray<V> serie;
    for(int j=0;j<=220;j++){
        double k=j/220.;
        const double x=16.*k;
        if(k>u)break;
        V punto=origen+V(x,0.,.16+.53*corriente(k));
        if(serie.Num()&&serie.Last().Z!=punto.Z)serie.Add(V(punto.X,punto.Y,serie.Last().Z));
        serie.Add(punto);
    }
    e.Tubo(serie,.043,0x6BDBCB,7);
    if(serie.Num())Ion(e,serie.Last(),0xFCD794,.113);
    v.Marcar(d,TEXT("Corriente relativa"),origen+V(1.,0.,.36),Celeste);
    v.Marcar(d,TEXT("Tiempo"),origen+V(15.87,.0,.0),0x91BFCF);
    v.Localizar(a,d,V(0.,1.34,-.09),21.31,13.65,-93.+3.*S(t*.58),5.);
    v.Fuente=TEXT("Cuatro canales ideales   ·   Corriente simulada a voltaje fijo");
    v.Dibujo(a,d,TEXT("Cuántos canales conducen"),TEXT("SIMULACIÓN   /   CANAL"),1.15);
    v.Registro(TEXT("Canales en estado conductor"),FString::FromInt(corriente(u)),TEXT("de 4"),
        bloqueo?TEXT("Se bloquean tres canales del ejemplo. El eje vertical representa la magnitud de la corriente y todos los canales abiertos aportan la misma corriente."):
        TEXT("La altura de la curva cuenta canales abiertos en cada instante. Distinguí esa cuenta de la media a lo largo del tiempo."));
    v.TipoPlano=TEXT("alv_paso");v.TieneRegla=true;v.ValorRegla=u;
}

void CicloDePuertas(Tour& v,A& a,D& d,int m){
    auto& e=a.E;
    const double p=AnimarEntre(.03,.908,v.U);
    const double tau=v.Ajuste>=0.?v.Ajuste:m==15?.566*p:m==16?.505+.495*p:p;
    const auto s=[&](double lo,double hi){return AnimarEntre(lo,hi,tau);};
    const double k=1.-s(.21,.323)+s(.775,.888);
    const double l=s(.366,.431)-s(.657,.731);
    const double na=s(.024,.214)+s(.427,.537),pot=s(.549,.658)+s(.875,.992);
    const double gr=.29*S(tau*Tau),z0=-.49;
    const V centro(.0,2.14,z0);
    const double escala=1.66;
    Bicapa(e,18.8,4.1,1.45,.463,[&](double x,double y){return z0+.15*S(x*.84+y*.24);},[](double x){return FMath::Abs(x)<2.04;});
    ProteinaCorta(e,centro,escala,k,l);
    for(double lado:{-1.,1.}){
        // Los dos pasos valvulares nunca se abren simultáneamente.
        const double apertura=lado>0.?k:l;
        const double z=lado*1.16;
        for(double sg:{-1.,1.}){
            V pt=centro+V(sg*(.51+.71*apertura),.62,z);
            e.Bola(pt,V(.54,.41,.28),lado>0.?0xEE945A:0x65B1A1,FRotator(lado*sg*46.*apertura,0.,.0),17);
        }
    }
    V pna=centro,pk=centro;
    for(int j=0;j<3;j++){
        const double h=j-1.;
        V org=centro+V(2.46*h+.23*S(2.53*j),1.01,4.55+.81*C(j*2.1));
        V sitio=centro+V(.47*h,.68,j==1?-.31:.26);
        V fin=centro+V(1.81*h+.71*S(9.17*j),.21,-4.43+.29*C(j));
        V q=na<1.?FMath::Lerp(org,sitio,na):FMath::Lerp(sitio,fin,na-1.);
        q+=Ruido(tau*16.,j,.087)*FMath::Abs(na-1.);
        Ion(e,q,Sodio,.213);
        if(!j)pna=q;
    }
    for(int j=0;j<2;j++){
        const double h=2.*j-1.;
        V org=centro+V(4.26*h,1.17,-4.57+.17*h);
        V sitio=centro+V(.34*h,.65,-.15*h);
        V fin=centro+V(4.5*h,.5,4.45+.38*h);
        V q=pot<1.?FMath::Lerp(org,sitio,pot):FMath::Lerp(sitio,fin,pot-1.);
        q+=Ruido(tau*19.,j+3,.107)*FMath::Abs(pot-1.);
        Ion(e,q,Potasio,.247);
        if(j)pk=q;
    }
    V nuc=centro+V(-3.64+2.1*s(.01,.16)-3.46*s(.33,.48),1.06,4.56-.86*s(.01,.16)+gr);
    V receptor=centro+V(.48,1.1,2.79);
    e.Bola(nuc,V(.49,.27,.36),0x91B2AA,FRotator(10.,10.,0.),17);
    V seg=nuc+V(.98,.0,-.32);
    V ultimo=FMath::Lerp(nuc+V(1.47,.0,-.49),receptor,s(.214,.327));
    ultimo+=V(4.64,.11,1.82)*s(.711,.874);
    e.Tubo({nuc,seg},.084,0xFAA961,7);
    for(double i:{.55,1.})Ion(e,FMath::Lerp(nuc,seg,i),0xF8B751,.196);
    if(tau<.229)e.Tubo({seg,ultimo},.081,0xF8B751,7);
    Ion(e,ultimo,0xFFD47A,.209);
    v.Marcar(d,TEXT("3 Na⁺"),pna,Sodio);
    v.Marcar(d,TEXT("2 K⁺"),pk,Potasio);
    v.Marcar(d,tau<.226?TEXT("ATP"):TEXT("ADP"),nuc,Ambar);
    if(tau>.231)v.Marcar(d,tau>.72?TEXT("Fosfato libre"):TEXT("Fosforilo"),ultimo,0xFFE292);
    v.Marcar(d,TEXT("Citoplasma"),V(5.76,1.84,3.91),Menta);
    v.Marcar(d,TEXT("Intersticio"),V(-5.08,1.52,-4.06),Lila);
    v.Localizar(a,d,V(.0,1.66,.0),20.9,13.7,-94.+4.8*C(tau*Tau),4.2+2.94*S(tau*Tau));
    v.Fuente=TEXT("Ciclo de Post-Albers   /   Esquema   ·   Tiempo y tamaños ilustrativos");
    v.Dibujo(a,d,TEXT("Acceso alternante de la ATPasa"),TEXT("MECANISMO    /    MODELO"),1.09);
    v.TipoPlano=TEXT("alv_paso");v.TieneRegla=true;v.ValorRegla=tau;
    FString paso=tau<.213?TEXT("Toma 3 Na⁺"):tau<.366?TEXT("Se cierra"):tau<.539?TEXT("Libera Na⁺"):tau<.657?TEXT("Toma 2 K⁺"):tau<.775?TEXT("Se cierra"):TEXT("Libera K⁺");
    v.Registro(TEXT("Una carga neta sale por ciclo"),paso,k>.61?TEXT("acceso interior"):l>.61?TEXT("acceso exterior"):TEXT("cambio de forma"),
       TEXT("Arriba está el citoplasma. El sitio pasa por una forma cerrada antes de abrirse hacia el otro lado. En el ciclo se hidroliza un ATP."));
}
}
