#include "AstraViajeOxigeno.h"
#include "AstraOxigenoFormas.h"
#include "AstraPanelParalelo.h"
#include "Serialization/MemoryReader.h"
#include "Misc/FileHelper.h"

void AstraGastrico(FAstraAtlas& A);

namespace AstraBombaEstructural {
using namespace AstraCapaCelular;
using namespace AstraLienzoParalelo;
using Viaje=FAstraViajeOxigeno;
using A=FAstraAtlas;
using V3=FVector;
struct FElemento{
    V3 P;
    int Clave=0,N=0,Beta=0;
};
struct FEstado{
    TArray<V3> V,N;
    TArray<uint8> Dominio;
    TArray<int> I;
    TArray<FElemento> CA,Atomos;
    V3 Asp,Cys;
    bool Leer(FMemoryReader& r){
        if(r.TotalSize()-r.Tell()<40)return false;
        int nv=0,nt=0,nc=0,na=0;
        r<<nv<<nt<<nc<<na;
        if(nv<100||nv>40000||nt<200||nt>80000||nc<=0||nc>1900||na<7||na>280||
           r.TotalSize()-r.Tell()<24+28LL*nv+12LL*nt+24LL*nc+20LL*na)return false;
        auto pos=[&](){
            float a[3];r.Serialize(a,12);return V3(a[0],a[1],a[2]);
        };
        Asp=pos();Cys=pos();
        V.Reserve(nv);N.Reserve(nv);Dominio.Reserve(nv);
        for(int j=0;j<nv;++j){
            auto p=pos(),n=pos();float d=0.f;r<<d;
            if(p.ContainsNaN()||p.GetAbsMax()>185.||n.ContainsNaN()||!FMath::IsFinite(d)||d<.9||d>8.1)return false;
            V.Add(p);N.Add(n);Dominio.Add(uint8(d));
        }
        I.SetNumUninitialized(3*nt);r.Serialize(I.GetData(),12LL*nt);
        for(int j:I)if(!V.IsValidIndex(j))return false;
        for(int l=0;l<2;++l){
            for(int j=0;j<(l?na:nc);++j){
                auto p=pos();float k=0,s=0,beta=0;r<<k<<s;if(!l)r<<beta;
                if(p.ContainsNaN()||p.GetAbsMax()>180.||!FMath::IsFinite(k)||k<0||k>9||!FMath::IsFinite(s)||s<0||s>2100)return false;
                (l?Atomos:CA).Add({p,int(k),int(s),int(beta)});
            }
        }
        return !r.IsError();
    }
};
struct FAlbum{
    FEstado X[2];
    bool Ok=false;
    FAlbum(){
        TArray<uint8> b;
        if(!FFileHelper::LoadFileToArray(b,*AstraDatos::Ruta(TEXT("origenes/gastro_3d.bin")))||b.Num()<500)return;
        FMemoryReader r(b,true);
        char f[8];r.Serialize(f,8);
        Ok=!FMemory::Memcmp(f,"PARGAS01",8)&&X[0].Leer(r)&&X[1].Leer(r)&&r.AtEnd();
    }
};
constexpr uint32 Colores[]={0xBF9F7E,0x5FC1AE,0xE08858,0x956EAF,0x6592AF,0xD3AC75,0xFFB638,0xFC8585,0x6ED2EA};
static void Bomba(Viaje& v,A& a,D& d,int b){
    static const FAlbum album;
    auto& e=a.E;
    if(!album.Ok){v.Titulo=TEXT("Sin datos de la ATPasa");return;}
    const bool lig=v.Comparar;
    const auto& est=album.X[lig?1:0];
    const double anim=v.Ajuste>=0.?v.Ajuste:v.U;
    const double cerca=lig?1.:b==136?AnimarEntre(.29,.77,anim)*.42:b==137?AnimarEntre(.04,.48,anim)*.79:
        b==138?AnimarEntre(.12,.49,anim)*(1.-.57*AnimarEntre(.73,.99,anim)):AnimarEntre(.11,.51,anim);
    const V3 blanco=lig?V3(6.,3.,-7.):b==137?est.Asp:b==141?est.Cys:V3::ZeroVector;
    const int modelo=lig?10:9;
    const bool solo=v.ConSenal(modelo)&&(v.ModoDeMapa()==2||v.ModoDeMapa()==3);
    const double zoom=v.ModoDeMapa()>=0?.921:v.Corte>=0.?v.Corte:v.ProgresoGuiado>=0.?v.ProgresoGuiado:cerca;
    const double factor=.147;
    auto esc=[&](V3 pt){return pt*factor;};
    const V3 base(6.,6.,24.);
    const double corte=Mezcla(95.,1.76,AnimarEntre(.02,.76,zoom));
    if(v.ModoDeMapa()<0){
    auto& m=e.Piel[0];
    const int primero=m.V.Num();
    for(int i=0;i<est.V.Num();i++){
        auto p=est.V[i];
        auto tint=AstraColor(Colores[est.Dominio[i]]);
        tint*=float(.89+.095*C(.42*p.Z+.37*p.Y)+.11*S(.5*p.X));
        m.Vertice(esc(p),est.N[i],tint.ToFColor(false));
    }
    for(int j=0;j<est.I.Num();j+=3){
        int n=est.I[j],u=est.I[j+1],y=est.I[j+2];
        const V3 p=(est.V[n]+est.V[u]+est.V[y])/3.-blanco;
        if(p.Y>corte-4.1&&FMath::Square(p.X)+FMath::Square(p.Z)<232.+zoom*163.)continue;
        m.I.Add(n+primero);m.I.Add(u+primero);m.I.Add(y+primero);
    }
    if(zoom>.25){
        for(int j=1;j<est.CA.Num();j++){
            auto& p=est.CA[j];auto& ant=est.CA[j-1];
            if(p.Beta!=ant.Beta||p.N!=ant.N+1||(p.P-blanco).Size()>24.||(p.P-blanco).Y>6.)continue;
            if((p.P-ant.P).Size()>4.27)continue;
            e.Tubo({esc(ant.P),esc(p.P)},.108,Colores[p.Clave],7);
        }
    }
    if(zoom<.7){
        for(int j=-8;j<=8;j++)for(int i=-7;i<=7;i++){
            double x=j*5.39,y=i*5.39;
            if(FMath::Square((x-2.)/23.7)+FMath::Square((y-3.)/22.8)<1.||y>15.1)continue;
            for(double z:{-1.,1.}){
                V3 p=esc(V3(x,y,z*16.67+.54*S(j*3.+i)));
                Lipido(e,p,V3(.0,.0,-z),.47,0x83BAB9);
                e.Tubo({p-V3(.0,.0,z),p-V3(.0,.0,2.4*z)},.15,0xB8926A,5);
            }
        }
    }
    }
    if(!solo){
    const uint32 paleta[]={0xC3C4C6,0x5377C7,0xE94B3C,0xF8C64C,0xD6A2F5,0x55C69F,0x77DCDD,0x93C56D,0x7EC1C6,0x545556};
    auto ven=[&](const FElemento& g){
        if(lig)return g.N==2000||g.N==813||g.N==799||g.N==795;
        if(b==137)return g.N==385||g.N==1101;
        if(b==141)return g.N==813;
        return g.N==1112||g.N==339||g.N==341||g.N==343||g.N==795||g.N==820;
    };
    for(int j=0;j<est.Atomos.Num();j++){
        auto& g=est.Atomos[j];
        if(!ven(g))continue;
        const bool pot=g.N==1112;
        int color=g.N==2000&&g.Clave==0?3:g.Clave;
        e.Bola(esc(g.P),V3(pot?.226:g.N==2000?.103:.092),paleta[color],FRotator::ZeroRotator,pot?22:12);
        for(int l=0;l<j;l++){
            auto& f=est.Atomos[l];
            if(!ven(f))continue;
            double dd=(g.P-f.P).Size();
            if(f.N==g.N&&dd>.55&&dd<1.94)e.Tubo({esc(f.P),esc(g.P)},.048,0xDBBEA6,8);
            else if((g.N==1112||f.N==1112)&&dd<3.55&&(g.Clave==2||f.Clave==2)){
                for(int i=1;i<5;++i)e.Bola(esc(FMath::Lerp(f.P,g.P,i*.2)),V3(.018),0xACE1F5,FRotator::ZeroRotator,6);
            }
        }
    }
    if(!lig&&b==141&&v.ModoDeMapa()<0){
        const V3 sitio=esc(est.Cys);
        const double avance=AnimarEntre(.17,.62,anim);
        const V3 pos=sitio+V3(.149,(1.-avance)*1.11+.14,-.175-1.48*(1.-avance));
        e.Bola(pos,V3(.157),0xF2BE58,FRotator::ZeroRotator,18);
        for(int j=0;j<6;++j){
            double q=Tau*j/6.;
            e.Bola(pos+V3(.29*C(q),.06*S(q),-.44+.29*S(q)),V3(.149),0xD086CA);
        }
        if(avance>.89)e.Tubo({sitio,pos},.067,0xF6D67C,9);
        v.Marcar(d,TEXT("Cys813"),sitio,Ambar);
        v.Marcar(d,TEXT("Inhibidor · esquema"),pos+V3(.0,.0,-.63),Lila);
    }else if(!lig&&b==141){
        v.Marcar(d,TEXT("Cys813"),esc(est.Cys),Ambar);
    }else if(lig){
        V3 sitio=V3::ZeroVector;int n=0;
        for(auto& p:est.Atomos)if(p.N==2000){n++;sitio+=p.P;}
        if(n)v.Marcar(d,TEXT("Vonoprazán"),esc(sitio/n),Ambar);
        v.Marcar(d,TEXT("Cys813"),esc(est.Cys),Coral);
    }else if(b==137){
        v.Marcar(d,TEXT("Asp385"),esc(est.Asp),Ambar);
        for(const auto& g:est.Atomos)if(g.N==1101&&g.Clave==5)v.Marcar(d,TEXT("Análogo MgF₄"),esc(g.P),Menta);
    }else{
        v.Marcar(d,TEXT("Potasio"),V3::ZeroVector,Lila);
        for(const auto& g:est.Atomos)if(g.N==341&&g.Clave==2)v.Marcar(d,TEXT("Val341"),esc(g.P),Coral);
    }
    if(zoom<.41&&!lig){
        v.Marcar(d,TEXT("Citoplasma"),V3(-5.6,1.2,9.),Celeste);
        v.Marcar(d,TEXT("Luz gástrica"),V3(-5.2,.51,-5.2),Ambar);
    }
    }
    const double ancho=v.ModoDeMapa()>=0?(lig?3.27:2.75):27.*FMath::Pow(.167,zoom);
    const auto centroOptico=esc(v.ModoDeMapa()>=0?blanco:blanco+(base-blanco)*(1.-zoom)*ancho/27.);
    const double azimutOptico=-90.+7.*S(.27*(v.ModoGuiado>=0?5.:v.T))+12.*(1.-zoom),alturaOptica=4.3*C(.22*(v.ModoGuiado>=0?5.:v.T));
    v.Localizar(a,d,centroOptico,ancho,ancho,azimutOptico,alturaOptica);
    v.Fuente=lig?TEXT("PDB 5YLU    /    Vonoprazán   ·   2,8 Å"):TEXT("PDB 6JXH    /    Cerdo, variante Y799W   ·   2,5 Å");
    v.DibujarSenal(a,modelo,lig?0:b==137?1:b==141?2:0,factor);
    v.CoordenadasPDB(a,d,centroOptico,azimutOptico,alturaOptica);
    v.Dibujo(a,d,TEXT("Bomba gástrica de H⁺ y K⁺"),TEXT("ESTRUCTURA    /    RAYOS X"),1.09);
    v.TipoPlano=TEXT("gas");v.ValorRegla=zoom;
    v.TieneRegla=true;
    if(lig)v.Registro(TEXT("Segundo cristal"),TEXT("5YLU"),TEXT("vonoprazán"),TEXT("Se observa otro inhibidor en el acceso luminal. El ajuste compara 168 carbonos alfa con 6JXH."));
    else if(b==141)v.Registro(TEXT("Sitio de unión"),TEXT("Cys813"),TEXT("azufre en amarillo"),TEXT("La cisteína pertenece a la estructura. La unión con omeprazol activado se representa con un símbolo."));
    else if(b==137)v.Registro(TEXT("Sitio de fosforilación"),TEXT("Asp385"),TEXT("numeración de 6JXH"),TEXT("El cristal contiene un análogo de fosfato. Marca el centro catalítico accesible desde la célula."));
    else v.Registro(TEXT("Del ion al oxígeno de Val341"),TEXT("2,56"),TEXT("Å en 6JXH"),TEXT("El potasio se encuentra entre hélices. Los puntos indican distancias cortas a oxígenos vecinos."));
}
}


namespace AstraBombaEstructural {
static void Fluido(Viaje& v,A& a,D& d,int b){
    const double t=v.Ajuste>=0.?v.Ajuste:v.U;
    auto& e=a.E;
    const bool acido=b==145?(v.Comparar?t>=.5:t<.5):!v.Comparar;
    double u=b==145?Fr(2.*t):t;
    const uint32 fluido=acido?0xE8A143:0x70C8C3;
    auto cat=[&](double h){return V(-5.+.29*S(h*.57),.29+.117*C(h),h);};
    auto llegada=[](double z){return .41+.047*z;};
    auto liquido=[&](double q,double z){
        const double i=llegada(z);
        return AnimarEntre(i-.033,i+.047,q)*(1.-AnimarEntre(.753-.023*z,.847-.023*z,q));
    };
    auto pared=[&](double x,double y){
        const double ang=Tau*(.325+.85*x);
        const V p=cat(12.4*(y-.5));
        const double r=1.57+.23*liquido(u,p.Z)+.16*C(6*ang+p.Z*.05)+.07*C(9.*ang-1.17*p.Z);
        return p+V(r*C(ang),.91*r*S(ang),0.);
    };
    Parche(e,72,84,pared,[](double x,double y){
        return Color(0x912E3E,0xF0AF8C,.46+.18*C(37.*x-4.*y)+.11*C(102.*x+14.*y)+.09*S(50.*y));
    },true);
    for(int k=0;k<2;++k){
        TArray<V> borde;for(int i=0;i<=66;i++)borde.Add(pared(k,i/66.));
        e.Tubo(borde,.063,0xF1AD82);
    }
    TArray<V> fibra;
    for(int j=0;j<=72;++j)fibra.Add(cat(-6.3+12.64*j/72.));
    e.Tubo(fibra,.163,0x58738A,13);
    for(int k=0;k<86;++k){
        double z=12.*(k/85.-.5),h=liquido(u,z);
        if(h<=.04)continue;
        for(int j=0;j<5;j++){
            double ang=3.31*j+.2*k;
            const V centro=cat(z)+V(1.01*h*C(ang),-.32+.62*S(ang)*h,.0);
            e.Bola(centro,V(.58*h,.4*h,.243),Color(fluido,0xFBD696,.13*C(ang)+.13),FRotator::ZeroRotator,8);
        }
    }
    for(int k=0;k<4;k++){
        const double altura=k==3?-4.27:-3.+k*3.65;
        const double base=k==3?-4.68:altura+.26;
        const auto col=k==3?fluido:k==0?Menta:k==1?Celeste:Lila;
        for(int i=0;i<(k==3?1:2);i++){
            const double z=altura+(k==3?0.:i?.37:-.37);
            e.Tubo({cat(z-.093),cat(z+.093)},.272,col,18);
        }
        if(b==143&&k==3)continue;
        // Se dibuja la señal hasta el instante observado. Esquema normalizado.
        e.Tubo({V(-1.65,-.11,base),V(7.55,-.11,base)},.014,0x465763,5);
        e.Tubo({cat(altura)+V(.31,.09,.0),V(-2.6,.65,base),V(-1.8,.65,base)},.021,col,6);
        auto senal=[&](double q){
            const double z=k==3?(acido?1.47:.284)*liquido(q,altura):1.32*liquido(q,altura);
            return V(-1.62+9.12*q,.17,base-z+.018*S(q*52.+k));
        };
        TArray<V> trazo;
        for(int i=0;i<=110;++i)trazo.Add(senal(i*u/110.));
        if(u>.001)e.Tubo(trazo,.039,col,7);
        e.Bola(senal(u),V(.11),col,FRotator::ZeroRotator,9);
        if(b==143||k==3||k==0)v.Marcar(d,k==3?TEXT("pH"):k==0?TEXT("Inferior"):k==1?TEXT("Medio"):TEXT("Superior"),cat(altura),col);
    }
    if(b!=143)v.Marcar(d,TEXT("Impedancia"),V(7.,.17,4.55),Lila);
    v.Localizar(a,d,V(0.,.0,.0),17.,13.4,-89.+(b==143?6.*C(.31*v.T):0.),4.);
    v.Fuente=TEXT("Sonda y trazos recreados   ·   Tiempo de izquierda a derecha");
    v.Dibujo(a,d,TEXT("Impedancia y pH en el esófago"),TEXT("REGISTRO   /   ESQUEMA"),1.13);
    v.TieneRegla=true;v.ValorRegla=t;v.TipoPlano=TEXT("sonda");
    if(b==143)v.Registro(TEXT("Primer descenso"),TEXT("Inferior"),TEXT("→ medio → superior"),TEXT("La caída sucesiva de impedancia localiza el líquido y permite leer la dirección en que avanza."));
    else if(b==144)v.Registro(TEXT("pH ilustrado en el sensor distal"),Num(6.5-(acido?3.95:.77)*liquido(u,-4.27),1),acido?TEXT("ejemplo ácido"):TEXT("ejemplo poco ácido"),
        TEXT("El trazado inferior mide acidez. Un líquido que apenas baja el pH también puede cambiar la impedancia."));
    else v.Registro(TEXT("Fracción de episodios ácidos"),TEXT("45 → 3 %"),TEXT("p = 0,02"),
        TEXT("Vela y cols. · 12 pacientes. Se contaron 217 y 261 episodios en total, diferencia sin significación estadística (p > 0,05)."));
}
}

void FAstraViajeOxigeno::Trabajo(FAstraAtlas& a,FAstraParalelo& d,int b){
    using namespace AstraBombaEstructural;
    if(b<=138||b==141){Bomba(*this,a,d,b);return;}
    if(b>=143){Fluido(*this,a,d,b);return;}
    auto& e=a.E;a.TC.Abrir();
    e.Id=b==139?TEXT("v_digestivo_acido"):TEXT("v_digestivo_reflujo");
    e.Frase=b==139?13:b==140?1:8;e.Fase=FMath::Min(.99999,U);
    AstraGastrico(a);
    Localizar(a,d,e.CentroCam,.56*e.DistanciaCam,.335*e.DistanciaCam,e.YawCam,e.PitchCam);
    Fuente=b==139?TEXT("Corte ilustrativo   ·   Escalas relativas"):TEXT("TC s0667   ·   Movimiento ilustrado");
    Dibujo(a,d,b==139?TEXT("Protección de la mucosa"):TEXT("Unión gastroesofágica"),b==139?TEXT("ESTÓMAGO    /    CÉLULAS"):TEXT("ESÓFAGO    /    CORTE"),1.1);
    if(b==139)Registro(TEXT("Entorno de la superficie"),TEXT("HCO₃⁻"),TEXT("bicarbonato"),TEXT("El gel de moco limita la mezcla y ayuda a conservar bicarbonato cerca de la superficie."));
    else Registro(TEXT("Dos preguntas"),TEXT("Flujo y pH"),TEXT(""),TEXT("El contenido puede subir incluso al disminuir la secreción de ácido. Se necesitan dos mediciones distintas."));
}
