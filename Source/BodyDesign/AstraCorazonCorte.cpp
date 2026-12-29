#include "AstraCorazonCorte.h"
#include "AstraCoronariaFocal.h"
#include "AstraVolumen.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"

namespace AstraCorteInterno {
using V=FVector;
static const V Origen(1.24,2.48,43.76);
static const V Derecha(.79863551,-.60181502,0.),Superior(-.34518692,-.45807851,.81915204),Profundo(.49297801,.65420391,.57357644);
static V Mundo(const V& v){return v.X*Derecha+v.Y*Superior+v.Z*Profundo;}
static V Local(V p){p-=Origen;return V(p|Derecha,p|Superior,p|Profundo);}
static double S(double v){v=FMath::Clamp(v,0.,1.);return v*v*(3.-2.*v);}
static V Desfase(V p,double s,double a){
    const V q=Local(p);
    const double x=q.X,y=q.Y,z=q.Z;
    const double movil=S((5.5-y)/4.55), peso=S((1.82-y)/3.37)*S((z+4.22)/3.5);
    const double der=-1.36+FMath::Max(-y-2.,0.)*.55,izq=2.92+.11*FMath::Min(y+2.66,0.);
    const double centro=FMath::Lerp(der,izq,S((x-.11)/1.07)),ax=x-centro,az=z-(1.44-.19*(y+2.33));
    const double r=FMath::Sqrt(ax*ax+az*az), dr=(.252-.159*S((r-1.37)/1.88))*peso;
    const double giro=.085*peso*FMath::Clamp((-y-1.36)/3.38,-.36,1.);
    V d(-ax*dr+giro*az,-movil*(.498+.112*FMath::Min(y,0.)),-az*dr-giro*ax-.088*movil);
    V da(-(x-(x>0.?2.:-1.5))*.094,-(y-1.43)*.083,-(z+.86)*.071);
    da*=S((y-.31)/1.92)*S((6.98-y)/2.72)*S((3.84-z)/2.65);
    return Mundo(d*s+da*a);
}
static int Valvula(int k){
    if(k==1937||k==1947)return 0;
    if(k==1943||k==1946||k==1950)return 1;
    if(k==1938||k==1948||k==1951)return 4;
    if(k==1936||k==1944||k==1949)return 5;
    return -1;
}
struct Vertice {
    FVector3f V,N,Vent,Auri,Hojas,NHojas;
};
static_assert(sizeof(Vertice)==72);
struct Zona {
    int32 Id=0;
    TArray<Vertice> P;
    TArray<FColor> Base;
    TArray<int32> Caras;
    bool Leer(FMemoryReader& r){
        int32 num=0,tri=0;r<<Id<<num<<tri;
        if(r.IsError()||num<1||num>300000||tri<1||tri>500000)return false;
        if(r.Tell()+76LL*num+12LL*tri>r.TotalSize())return false;
        P.SetNumUninitialized(num);
        r.Serialize(P.GetData(),72LL*num);
        Base.Reset(num);
        for(int j=0;j<num;j++){
            uint8 rojo=0,verde=0,azul=0,grupo=0;
            r<<rojo<<verde<<azul<<grupo;
            FColor c=FLinearColor::FromSRGBColor(FColor(rojo,verde,azul)).ToFColor(false);c.A=grupo;
            Base.Add(c);
        }
        Caras.SetNumUninitialized(tri*3);
        r.Serialize(Caras.GetData(),12LL*tri);
        for(int32 i:Caras)if(i<0||i>=num)return false;
        for(int j=1;j<Caras.Num();j+=3)Swap(Caras[j],Caras[j+1]);
        return !r.IsError();
    }
};
static bool Parte(int id,int sel){
    if(sel<=0)return false;
    if(id==sel||id==10000+sel)return true;
    if(sel==1937||sel==1938||sel==1943||sel==1936)return Valvula(id)==Valvula(sel);
    if(sel==1258&&id==1257)return true;
    if(sel==1939||sel==1940)return id==30000+sel;
    return false;
}
static bool Mostrar(int id,int plano,bool grande){
    int v=Valvula(id);
    if(plano==5||plano==6){
        const bool izq=plano==5;
        if(id==51945||id==(izq?51952:51953)||id==(izq?61952:61953))return true;
        if(id==31939||id==31940)return true;
        return izq?(v==0||id==41937||id==374||id==376):(v==4||id==41938||id==375||id==377||id==378);
    }
    if(plano==7||plano==8){
        if(plano==7)return v==1||id==61257||id==71500||id==71501;
        return v==5||id==62140||id==72500||id==72501;
    }
    if(id>=50000)return false;
    if(plano==10&&(id==1257||id==2140||v==5||v==1))return false;
    if(!grande&&(id==1257||id==2140||v==5||v==1))return false;
    return true;
}
static FColor Pulso(FColor c,float efecto,bool senal){
    const auto y=[&](double x){return uint8(FMath::Clamp(x,0.,255.));};
    const float e=FMath::Clamp(efecto,0.f,1.f);
    return FColor(y(c.R*(1.-e)+(senal?250.:191.)*e),y(c.G*(1.-e)+(senal?183.:95.)*e),y(c.B*(1.-e)+(senal?38.:56.)*e),c.A);
}
}
struct FAstraMallaLatido {
    TArray<AstraCorteInterno::Zona> Corte,Cerrada;
    bool Leer(){
        TArray<uint8> buf;
        if(!FFileHelper::LoadFileToArray(buf,*AstraDatos::Ruta(TEXT("origenes/corazon_corte.bin"))))return false;
        FMemoryReader r(buf,true);
        int32 tipo=0,v=0;r<<tipo<<v;
        if(tipo!=39422026||v!=5)return false;
        for(auto* piezas:{&Corte,&Cerrada}){
            int32 n=0;r<<n;
            if(n<4||n>80)return false;
            piezas->SetNum(n);
            for(auto& item:*piezas)if(!item.Leer(r))return false;
        }
        return !r.IsError()&&r.Tell()==r.TotalSize();
    }
};
using ACorte=FAstraCorazonCorte;
bool ACorte::Cargar(){
    if(Forma)return true;
    auto m=MakeShared<FAstraMallaLatido>();
    if(!m->Leer())return false;
    Forma=MoveTemp(m);
    return true;
}
void ACorte::Resolver(double dano,double carga,double saturacion){
    if(Modelo&&FMath::IsNearlyEqual(Estado,dano)&&FMath::IsNearlyEqual(Resistencia,carga)&&FMath::IsNearlyEqual(Aire,saturacion))return;
    if(!Modelo)Modelo=MakeShared<AstraLatido::Ciclo>();
    Estado=dano;Resistencia=carga;Aire=saturacion;
    AstraLatido::Entrada e;
    e.Deterioro=dano;e.Resistencia=carga;e.Saturacion=saturacion;
    Modelo->Resolver(e);
}
FVector ACorte::Posicion(double x,double y,double z){return AstraCorteInterno::Origen+AstraCorteInterno::Mundo({x,y,z});}
FVector ACorte::HaciaPlano(FVector p){return AstraCorteInterno::Local(p);}
FVector ACorte::Actual(FVector p)const{return p+AstraCorteInterno::Desfase(p,Contraccion,ContraccionA);}
double ACorte::Abertura(int k)const{return Modelo?Modelo->Valvula(k,T):0.;}
// La flecha acompaña la misma porción de la valva incluso cuando se abre.
bool ACorte::ParcheMitral(FVector& centro,FVector& normal)const{
    if(!Forma)return false;
    const FVector buscar=Posicion(2.557,.886,.076);
    const FVector arriba=AstraCorteInterno::Superior;
    const double paso=Abertura(0);
    double cerca=.035*.035;
    bool visto=false;
    for(const auto& pieza:Forma->Corte)if(pieza.Id==1937){
        for(const auto& v:pieza.P){
            const double d=FVector::DistSquared(buscar,FVector(v.V));
            if(d>=cerca)continue;
            cerca=d;
            centro=FVector(v.V)+FVector(v.Vent)*Contraccion+FVector(v.Auri)*ContraccionA+FVector(v.Hojas)*paso;
            normal=(FVector(v.N)+FVector(v.NHojas)*paso).GetSafeNormal(1.e-10,arriba);
            if((normal|arriba)<0.)normal=-normal;
            visto=true;
        }
        break;
    }
    return visto;
}
int ACorte::Fase()const{
    if(!Modelo)return 0;
    const auto& x=Modelo->En(T);
    if(x.Q[0]>0.)return x.Tiempo>=.573||x.Tiempo<.045?0:1;
    if(x.Q[1]>0.)return 3;
    return x.Tiempo<.36?2:4;
}
FString ACorte::Nombre(int i){
    switch(i){
    case 0:return TEXT("Llenado pasivo");
    case 1:return TEXT("Sístole auricular");
    case 2:return TEXT("Contracción isovolumétrica");
    case 3:return TEXT("Eyección");
    case 4:return TEXT("Relajación isovolumétrica");
    default:return TEXT("Ciclo cardíaco");
    }
}

FVector ACorte::PuntoAnatomico(int k){
    switch(k){
    case 1941:return Posicion(-2.37,3.38,-1.35);
    case 1942:return Posicion(2.51,3.38,-1.41);
    case 1939:return Posicion(2.81,-2.4,.55);
    case 1940:return Posicion(-2.06,-2.33,.37);
    case 1945:return Posicion(.61,-2.35,2.17);
    case 11945:return Posicion(5.11,-2.23,1.76);
    case 1947:case 1937:return FVector(2.42297,-.38126,43.98989);
    case 1938:return FVector(-.99108,2.81519,43.93406);
    case 1936:return FVector(2.68,4.31,47.32);
    case 1943:return FVector(1.82,1.92,46.4);
    case 1944:return FVector(3.12,3.50,47.3);
    case 1949:return FVector(1.79,4.48,47.6);
    case 1946:return FVector(1.53,1.4,46.1);
    case 1950:return FVector(1.84,2.59,46.25);
    case 1257:return FVector(1.13,1.25,52.53);
    case 1258:return FVector(.81,2.55,48.93);
    case 2140:return FVector(2.78,3.35,49.6);
    case 2124:return FVector(.34,.07,42.64);
    case 1745:return FVector(-1.54,1.55,50.53);
    case 1675:return FVector(-1.51,1.48,40.33);
    case 1549:return FVector(5.42,-1.23,47.99);
    case 1579:return FVector(5.39,-2.44,44.67);
    case 1590:return FVector(-3.08,-.42,46.37);
    case 1610:return FVector(-3.02,-1.57,43.86);
    case 374:return Posicion(1.39,-2.18,2.07);
    case 375:return Posicion(-1.16,-3.59,1.88);
    case 376:return Posicion(4.21,-2.56,1.83);
    case 378:return Posicion(.21,-.13,1.69);
    case 31939:return Posicion(2.49,-3.89,.33);
    case 31940:return Posicion(-2.22,-2.98,.18);
    case 8101:return Posicion(-2.67,5.45,1.18);
    case 8102:return Posicion(-.63,1.25,-.64);
    case 8103:return Posicion(.38,-.27,.76);
    case 8104:return Posicion(.83,-3.57,1.8);
    case 8105:return Posicion(3.22,-4.27,1.93);
    default:return Posicion(.11,.67,1.21);
    }
}
FVector ACorte::Centro(int k){
    switch(k){
    case 2:return Posicion(.56,.04,.71);
    case 3:return Posicion(2.92,-.92,1.08);
    case 4:return Posicion(-1.59,-.81,1.01);
    case 5:return PuntoAnatomico(1937);
    case 6:return PuntoAnatomico(1938);
    case 7:return PuntoAnatomico(1943)+FVector(0.,0.,.12);
    case 8:return PuntoAnatomico(1936)+FVector(0.,0.,.34);
    case 9:return Posicion(-.02,1.23,1.19);
    case 10:return FVector(-.31,1.585,45.95);
    case 11:return Posicion(.79,-.67,.65);
    case 12:return Posicion(2.24,.0,.37);
    case 13:return Posicion(.76,-2.33,1.72);
    default:return FVector(2.21,1.21,46.45);
    }
}
double ACorte::Alto(int k){
    static constexpr double campo[]={20.,19.90,14.28,8.97,9.85,4.81,4.89,4.51,4.21,16.11,16.16,12.9,15.46,9.41};
    return k>=0&&k<14?campo[k]:campo[1];
}
double ACorte::Giro(int k){
    static constexpr double pos[]={-122.,-127.,-130.,-132.,-119.,44.98,33.6,-25.52,90.,-128.,-68.,-130.,-137.,-128.};
    return k>=0&&k<14?pos[k]:pos[1];
}
double ACorte::Elevacion(int k){
    static constexpr double pos[]={18.,23.,24.,24.,22.,20.39,15.85,64.01,73.83,24.,11.,30.,25.,22.};
    return k>=0&&k<14?pos[k]:pos[1];
}
FVector ACorte::RotuloReal(int id,FVector cerca)const{
    if(!Forma)return cerca;
    FVector res=cerca;
    double menor=1.e10;
    const double ap=Abertura(FMath::Max(0,AstraCorteInterno::Valvula(id)));
    for(const auto& pieza:Forma->Corte)if(pieza.Id==id){
        for(const auto& v:pieza.P){
            const FVector u=FVector(v.V)+FVector(v.Hojas)*ap;
            const double d=FVector::DistSquared(u,cerca);
            if(d<menor){res=u;menor=d;}
        }
        break;
    }
    return res;
}
void ACorte::Rotulos(FAstraDibujo& e){
    using V=FVector;
    const uint32 A=0xF89F88,P=0x8AC9FF,B=0x73DACD,D=0xFFC675,H=0xE7D2BC;
    int n=0;
    auto add=[&](int id,const TCHAR* texto,int lado,uint32 color,V q=V::ZeroVector){
        const V destino=q.IsZero()?PuntoAnatomico(id):q;
        const int geom=id==1945?11945:id;
        const bool hueco=(id>=1939&&id<=1942)||(id>=8101&&id<=8105);
        const V p=hueco||Plano==0?destino:RotuloReal(geom,destino);
        e.Rotulo(Actual(p),texto,lado,3.6-1.25*(n++%4),color);
        Identidad.Add(id);
    };
    switch(Plano){
    case 0:
        add(1745,TEXT("Vena cava superior"),-1,P);
        add(2140,TEXT("Tronco pulmonar"),-1,P);
        add(1940,TEXT("Ventrículo derecho"),-1,H,Posicion(-1.76,-1.66,4.5));
        add(1257,TEXT("Arco aórtico"),1,A);
        add(1549,TEXT("Vena superior izquierda"),1,A);
        add(1579,TEXT("Vena inferior izquierda"),1,A);
        add(1939,TEXT("Ventrículo izquierdo"),1,H,Posicion(3.46,-2.8,3.92));
        break;
    case 3:
        add(1937,TEXT("Valva anterior"),-1,B,Posicion(2.64,1.01,.11));
        add(1937,TEXT("Cuerdas tendinosas"),-1,H,Posicion(1.75,-1.,.89));
        add(374,TEXT("Músculo papilar"),-1,A);
        add(1947,TEXT("Valva posterior"),1,B,Posicion(3.69,.81,-.29));
        add(376,TEXT("Músculo papilar lateral"),1,A);
        add(31939,TEXT("Trabéculas"),1,D);
        break;
    case 4:
        add(1938,TEXT("Valva anterior"),-1,B,Posicion(-2.44,1.,.01));
        add(1938,TEXT("Cuerdas tendinosas"),-1,H,Posicion(-2.17,-1.44,.39));
        add(375,TEXT("Papilar anterior"),-1,A);
        add(1951,TEXT("Valva septal"),1,B,Posicion(-.86,1.,.26));
        add(1948,TEXT("Valva posterior"),1,B,Posicion(-1.46,-.11,-1.37));
        add(378,TEXT("Papilar septal"),1,A);
        break;
    case 5:
        add(1937,TEXT("Valva anterior"),-1,B,Posicion(2.38,.86,.18));
        add(1947,TEXT("Valva posterior"),1,A,Posicion(3.6,.58,-.97));
        add(41937,TEXT("Anillo mitral"),1,H,Posicion(3.26,1.87,.01));
        break;
    case 6:
        add(1938,TEXT("Valva anterior"),-1,A,Posicion(-2.3,1.,.21));
        add(1948,TEXT("Valva posterior"),1,P,Posicion(-1.62,-.17,-1.37));
        add(1951,TEXT("Valva septal"),1,B,Posicion(-.88,1.34,.1));
        break;
    case 7:
        add(1943,TEXT("Cúspide coronaria izq."),1,H,V(2.28,1.76,46.67));
        add(1946,TEXT("Cúspide no coronaria"),-1,A,V(1.41,1.56,46.33));
        add(1950,TEXT("Cúspide coronaria der."),-1,B,V(1.74,2.46,46.28));
        add(61257,TEXT("Inicio de coronaria izq."),1,A,V(3.093,1.511,47.837));
        add(61257,TEXT("Inicio de coronaria der."),-1,A,V(1.315,3.809,46.572));
        break;
    case 8:
        add(1936,TEXT("Anterior izquierda"),1,H,V(3.08,4.78,47.48));
        add(1944,TEXT("Cúspide posterior"),-1,A);
        add(1949,TEXT("Anterior derecha"),-1,B);
        break;
    case 9:
        add(1745,TEXT("Vena cava superior"),-1,P);
        add(1941,TEXT("Aurícula derecha"),-1,H);
        add(8101,TEXT("Nodo sinusal"),-1,D);
        add(8102,TEXT("Nodo AV"),-1,D);
        add(8103,TEXT("Haz de His"),1,B);
        add(8104,TEXT("Ramas del haz"),1,B);
        add(8105,TEXT("Red de Purkinje"),1,D);
        break;
    case 10:
        add(1745,TEXT("Vena cava superior"),-1,P);
        add(1941,TEXT("Aurícula derecha"),-1,H);
        add(1675,TEXT("Vena cava inferior"),-1,P);
        if(Posterior){
            add(2124,TEXT("Seno coronario"),1,B,V(1.4,-.22,42.53));
            add(1942,TEXT("Aurícula izquierda"),1,A);
        }else{
            add(1938,TEXT("Tricúspide"),1,B);
            add(1940,TEXT("Ventrículo derecho"),1,H);
        }
        break;
    case 11:case 13:
        add(1940,TEXT("Ventrículo derecho"),-1,P);
        add(11945,TEXT("Pared libre del VD"),-1,D,Posicion(-4.36,-2.25,1.04));
        add(1945,TEXT("Tabique interventricular"),-1,H);
        add(1939,TEXT("Ventrículo izquierdo"),1,A);
        add(11945,TEXT("Pared libre del VI"),1,D);
        add(31939,TEXT("Trabéculas"),1,H);break;
    case 12:
        add(2140,TEXT("Tronco pulmonar"),-1,P);
        add(1936,TEXT("Válvula pulmonar"),-1,B);
        add(1940,TEXT("Ventrículo derecho"),-1,P);
        add(1257,TEXT("Arco aórtico"),1,A);
        add(1939,TEXT("Ventrículo izquierdo"),1,A);break;
    default:
        if(Plano==1)add(2140,TEXT("Tronco pulmonar"),-1,P);
        add(1941,TEXT("Aurícula derecha"),-1,P);
        add(1938,TEXT("Tricúspide"),-1,H);
        add(1940,TEXT("Ventrículo derecho"),-1,P);
        if(Plano==1)add(1257,TEXT("Aorta"),1,A);
        add(1942,TEXT("Aurícula izquierda"),1,A);
        add(1937,TEXT("Mitral"),1,B);
        add(1939,TEXT("Ventrículo izquierdo"),1,A);
        break;
    }
}
// Continuidad entre la entrada venosa y las dos valvas. La pared conserva
// el marco del atlas estático. Las hojas se mueven según el gradiente calculado
// en el mismo ciclo que se explora de frente en los capítulos siguientes.
void ACorte::MitralPosterior(FAstraDibujo& e,double segundos){
    using namespace AstraCorteInterno;
    if(!Cargar())return;
    Resolver();
    T=segundos;
    const float abrir=float(Abertura(0));
    auto& piel=e.Piel[0];
    for(const auto& zona:Forma->Corte){
        const bool valva=Valvula(zona.Id)==0;
        if(!valva&&zona.Id!=41937&&zona.Id!=374&&zona.Id!=376&&zona.Id!=51945)continue;
        const int base=piel.V.Num();
        for(int j=0;j<zona.P.Num();j++){
            const auto& a=zona.P[j];
            const float u=valva?abrir:0.f;
            piel.Vertice(V(a.V)+V(a.Hojas*u),V(a.N+a.NHojas*u).GetSafeNormal(1.e-9,V::UpVector),zona.Base[j]);
        }
        for(int32 q:zona.Caras)piel.I.Add(base+q);
    }
    // Trazadores esquemáticos. Sólo atraviesan la mitral si hay caudal
    // anterógrado. La fase se obtiene integrando el flujo de esta válvula.
    if(abrir>.08f){
        double paso=0.;
        const auto& instante=Modelo->En(T);
        for(int j=0;j<FMath::Clamp(int(instante.Tiempo*1000.),0,800);j++)paso+=Modelo->Pasos[j].Q[0]*.001;
        const V a=Posicion(2.5,3.37,-1.44),b=PuntoAnatomico(1937),d=Posicion(2.96,-2.94,.71);
        const V tangente=(d-a).GetSafeNormal()*FMath::Min(V::Distance(a,b),V::Distance(b,d))*.41;
        for(int j=0;j<6;++j){
            const double u=FMath::Frac(paso/38.+double(j)/6.);
            const bool antes=u<.5;
            const V iz=antes?a:b,m=antes?b-tangente:b+tangente,fin=antes?b:d;
            const double t=antes?u*2.:(u-.5)*2.;
            const V pos=iz*(1.-t)*(1.-t)+2.*m*t*(1.-t)+fin*t*t;
            const V dir=(m-iz)*(1.-t)+(fin-m)*t;
            const double r=.063*FMath::Min(1.,double(abrir)*2.);
            e.Bola(pos,V(2.67*r,r,r),0x96FFF0,dir.Rotation(),14);
        }
    }
}

void ACorte::Construir(FAstraDibujo& e,double segundos,int plano,bool exterior,bool grandes,bool impulso,bool trayecto,int seleccionado){
    using namespace AstraCorteInterno;
    if(!Cargar())return;
    if(!Modelo)Resolver();
    T=segundos;Plano=exterior?0:plano;Selec=seleccionado;
    const auto& muestra=Modelo->En(T);
    const auto& ciclo=Modelo->R;
    const auto& piezas=exterior?Forma->Cerrada:Forma->Corte;
    auto& piel=e.Piel[0];
    Identidad.Reset();Reposo.Reset();Senal.Reset();SenalRamas.Reset();
    e.Capa=0;
    int cantidad=0,indices=0;
    for(const auto& parte:piezas){
        if(!Mostrar(parte.Id,Plano,grandes))continue;
        cantidad+=parte.P.Num();indices+=parte.Caras.Num();
    }
    piel.V.Reserve(cantidad+18000);piel.N.Reserve(cantidad+18000);piel.C.Reserve(cantidad+18000);piel.I.Reserve(indices+80000);
    Reposo.Reserve(cantidad+18000);
    const double t=muestra.Tiempo;
    const double s=FMath::Clamp((ciclo.VTD-muestra.V[1])/68.75,0.,1.22);
    Contraccion=s*(1.-.5*Estado);
    ContraccionA=muestra.Auricular;
    const float vent=float(Contraccion),atr=float(ContraccionA);
    const V inicio=HaciaPlano(PuntoAnatomico(8101));
    for(const auto& pieza:piezas){
        const int k=pieza.Id;
        if(!Mostrar(k,Plano,grandes))continue;
        int32 off=piel.V.Num(),n=pieza.P.Num();
        const bool sen=impulso&&(k==1945||k==1952||k==1953||k==11945||k==11952||k==11953||k==31939||k==31940);
        const bool activa=Parte(k,Selec);
        const int val=Valvula(k);
        const float abierto=val<0?0.f:float(Abertura(val));
        auto& bloque=pieza.P;
        piel.V.AddUninitialized(n);piel.N.AddUninitialized(n);piel.C.AddUninitialized(n);Reposo.AddUninitialized(n);
        for(int j=0;j<n;++j){
            const auto& a=bloque[j];
            const FVector3f d=a.Vent*vent+a.Auri*atr+a.Hojas*abierto;
            const int p=off+j;
            Reposo[p]=V(a.V);
            piel.V[p]=V(a.V)+V(d);
            piel.N[p]=V(a.N+a.NHojas*abierto).GetSafeNormal(1.e-9,V(0.,0.,1.));
            FColor col=pieza.Base[j];
            if(activa)col=Pulso(col,.245f,false);
            if(sen){
                const V q=Local(Reposo[p]);
                const bool auricula=k==1953||k==1952||k==11952||k==11953;
                const double llegada=auricula?.014+.0107*V::Distance(q,inicio):
                    .186+.0049*FMath::Abs(q.Y+4.27)+.0051*FMath::Abs(q.X-.64)+.0034*FMath::Abs(q.Z-.4);
                const double brillo=AstraLatido::Pulso(t,llegada-.012,llegada,llegada+.036);
                if(brillo>.004)col=Pulso(col,float(brillo*.79),true);
            }
            piel.C[p]=col;
        }
        int32 i=piel.I.AddUninitialized(pieza.Caras.Num());
        for(int32 f:pieza.Caras)piel.I[i++]=off+f;
    }
    if(exterior){
        const int32 n=piel.V.Num();
        AstraCoronariaFocal::Epicardio(e);
        for(int j=n;j<piel.V.Num();++j){Reposo.Add(piel.V[j]);piel.V[j]=Actual(piel.V[j]);}
    }
    if(impulso&&!exterior){
        // Esquema en el espesor de la pared, con la secuencia de activación coordinada a las presiones.
        const V sa=PuntoAnatomico(8101),av=PuntoAnatomico(8102),his=PuntoAnatomico(8103);
        auto tracto=[&](TArray<V> c,double t0,double t1,bool rama){
            TArray<V> curva;
            const int n=c.Num()-1;
            for(int j=0;j<=n*8;++j){
                const double u=j/8.;
                const int i=FMath::Min(n-1,int(u));
                const double l=u-i;
                const V a=c[FMath::Max(i-1,0)],b=c[i],g=c[i+1],h=c[FMath::Min(n,i+2)];
                const V q=b+.5*l*((g-a)+l*((2.*a-5.*b+4.*g-h)+l*(3.*(b-g)+h-a)));
                curva.Add(Actual(q));
            }
            const bool encendido=t>=t0&&t<t1+.028;
            e.Tubo(curva,rama?.023:.037,encendido?0xFFD45D:0xAE6A37,7);
            if(t>=t0&&t<t1){
                const double w=(t-t0)/(t1-t0)*(curva.Num()-1);
                const int i=FMath::Clamp(int(w),0,curva.Num()-2);
                const V foco=FMath::Lerp(curva[i],curva[i+1],w-i);
                Senal.Add(foco);e.Bola(foco,V(rama?.074:.137),0xFFF2A3,FRotator::ZeroRotator,12);
            }
        };
        tracto({sa,Posicion(-2.27,4.15,.27),Posicion(-1.45,2.45,-.13),av},.012,.089,false);
        tracto({av,Posicion(-.02,.51,.36),his},.150,.171,false);
        for(double lado:{-1.,1.}){
            const V red=Posicion(.82+lado*.49,-3.36,1.82);
            tracto({his,Posicion(.51+lado*.31,-1.34,1.71),red},.171,.191,false);
            for(int j=0;j<4;++j){
                const double m=double(j)/3.;
                const V via=Posicion(.78+lado*(1.+1.04*m),-4.55+.43*m,.64+m*.98);
                const V fin=Posicion(.87+lado*(2.62+1.3*m),-3.63+1.79*m,-.08+m*1.56);
                tracto({red,via,fin},.191,.221,true);SenalRamas.Add(Actual(fin));
            }
        }
        for(int i:{8101,8102}){
            const V sit=Actual(PuntoAnatomico(i));
            bool en=i==8101?t<.06:(t>=.089&&t<.15);
            e.Bola(sit,V(.153),en?0xFFEE81:0xB97D3D,FRotator::ZeroRotator,14);
            if(en)Senal.Add(sit);
        }
    }
    if(trayecto&&!exterior&&(Plano<5||Plano==11||Plano==12)){
        auto sangre=[&](int i,V a,V b,V c){
            const double f=Modelo->Valvula(i,T);
            if(f<.04)return;
            double paso=0.;
            for(int j=0;j<FMath::Clamp(int(t*1000.),0,800);j++)paso+=Modelo->Pasos[j].Q[i]*.001;
            const uint32 tint=i<2?0xFF9974:0x73C5F6;
            for(int j=0;j<5;++j){
                double q=FMath::Frac(paso/38.+.2*j);
                // Interpolación por dos arcos con un nodo común en el centro de la válvula.
                // Una Bézier cuadrática de un solo tramo no pasaba por ese punto.
                const V tang=(c-a).GetSafeNormal()*FMath::Min(V::Distance(a,b),V::Distance(b,c))*.41;
                const bool entra=q<.5;
                const V iz=entra?a:b,mit=entra?b-tang:b+tang,fin=entra?b:c;
                q=entra?2.*q:2.*q-1.;
                V v=Actual(iz*(1.-q)*(1.-q)+mit*(2.*q*(1.-q))+fin*q*q);
                V dir=(mit-iz)*(1.-q)+(fin-mit)*q;dir.Normalize();
                double r=(.052+.021*FMath::Sin(q*UE_DOUBLE_PI))*f;
                e.Bola(v,V(r*2.,r,r),tint,dir.Rotation(),10);
            }
        };
        if(Plano!=4&&Plano!=12)sangre(0,Posicion(2.5,3.37,-1.44),PuntoAnatomico(1937),Posicion(2.96,-2.94,.71));
        if(Plano!=3)sangre(4,Posicion(-2.34,3.84,-1.13),PuntoAnatomico(1938),Posicion(-1.47,-2.51,.33));
        if(grandes){
            if(Plano!=4&&Plano!=12)sangre(1,Posicion(2.94,-2.11,.59),PuntoAnatomico(1943),V(.67,2.54,49.81));
            if(Plano!=3)sangre(5,Posicion(-1.73,-2.19,1.28),PuntoAnatomico(1936),V(2.81,2.17,50.07));
        }
    }
    Rotulos(e);
}
