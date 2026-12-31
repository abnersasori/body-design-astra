// Mismo reproductor, control de tiempo, selección, atlas y cámara de la operación.
#include "AstraInstantePiel.h"
#include "AstraCorteLamina.inl"
namespace MarcoPiel {
using namespace AstraInstantePiel;
using V=FVector;
constexpr int InicioGrupo[]={0,4,7,11,15,20,23,25};
constexpr const TCHAR* Nombres[]={TEXT("Incisión"),TEXT("Plano"),TEXT("Microscopio"),TEXT("Capilar"),TEXT("Control"),TEXT("Coágulo"),TEXT("Regreso")};
constexpr int Cantidad=UE_ARRAY_COUNT(Nombres);
inline int Grupo(int n){
    int j=0;while(j+1<Cantidad&&n>=InicioGrupo[j+1])++j;
    return j;
}
struct Lente {
    V Centro=V::ZeroVector;
    double Alto=0.,Giro=0.,Eleva=0.;
};
inline void Campo(FAstraDibujo& e,const Momento& m,double t,Lente& cam,bool mapa,bool hueso=false,double vista=1.){
    AstraAccesoTorax::Seguimiento v;
    v.VistaDeLaLupa=vista;
    v.Cerca=mapa?0.:m.Cerca*vista;
    v.Esqueleto=hueso;v.Mapa=mapa;
    v.Plano=m.N==4||m.N==5||m.N==23;
    v.Detalle=m.N>5&&m.N<15;
    if(m.Ensayo()){
        const auto ensayo=m.Muestra();const auto s=AstraBarrera::Resolver(ensayo);
        v.Punta=s.Punta;v.Contacto=s.Contacto;
        v.Visible=AstraBarrera::Visible(ensayo,s);
    }
    if(m.N>=20)v.Visible=m.N<23?.03:.03*(1.-Suave(.38,.56,m.P));
    if(m.N==5&&!mapa)v.Cerca=1.;
    AstraAccesoTorax::Construir(e,1,m.P,t,cam.Centro,cam.Alto,cam.Giro,cam.Eleva,&v);
    if(mapa&&!hueso){
        const bool apoyo=m.Ensayo();
        const double hacia=m.N==10?Suave(.06,.85,m.U):m.N>=11&&m.N<=14?1.:.0;
        const double final=m.N==14?Suave(.74,1.,m.U):.0;
        cam.Alto=apoyo?9.27:Interp(22.19,7.29+1.98*final,hacia);
        cam.Eleva=apoyo?17.:10.;
        cam.Giro=-90.;
    }
}
#include "AstraFiloAmpliado.inl"
#include "AstraOrientarPiel.inl"
inline void Lupa(FAstraDibujo& e,const Momento& m,double t,Lente& cam,bool panel){
    auto ens=m.Muestra();
    const int n=m.N;
    const double u=m.U;
    int k=3;
    if(n==7)k=6;
    if(n==8)k=7;
    if(n==10)k=5;
    if(n==11||n==12)k=9;
    if(n==13||n==14)k=n-3;
    if(n>=15)k=17;
    if(m.Red()){k=11;ens=AstraBarrera::Escena(11,.98);}
    if(n<=4){k=3;ens.T=0.;}
    const double tiempo=n==17?9.*m.T:m.Ensayo()?9.*m.T:t;
    AstraCortePiel::Trozo corte(e,k,u,tiempo,ens);
    corte.EnCampo=true;
    corte.Camara(cam.Centro,cam.Alto,cam.Giro,cam.Eleva);
    auto mira=[&](double h,double d,double pitch=3.,double yaw=-90.,double x=0.,double y=0.){
        corte.Campo=h;corte.Prof=d;corte.Giro=yaw;corte.Inclinacion=pitch;
        corte.Ampliado=h<1.7;corte.Macro=h<.76;
        corte.Ancho=corte.Ampliado?FMath::Max(.67,h*1.36):3.18;
        corte.Fondo=corte.Ampliado?.74:1.35;
        cam.Centro=V(x,y,-d)*.1;cam.Alto=.1*h;cam.Eleva=pitch;cam.Giro=yaw;
    };
    if(n==5){
        const double g=m.Giro;
        mira(Interp(9.76,4.71,g),1.53*g,Interp(84.,8.,g),-90.,.0,-.38*g);
    }else if(n<=4||n==6){
        mira(4.95,1.54,14.,-82.);
    }else if(n==7){
        const double a=Suave(.42,.92,u);
        mira(Interp(4.71,1.43,a),Interp(1.53,.525,a),Interp(8.,2.,a));
    }else if(n==8){
        const double a=Suave(.0,.72,u);
        mira(Interp(1.43,4.45,a),Interp(.525,1.55,a),2.);
    }else if(n==9){
        const double h=Suave(.15,.74,u);
        mira(Interp(4.45,3.17,h),Interp(1.55,1.155,h),2.);
    }else if(n==10){
        const double z=Suave(.012,.39,u);
        mira(3.17*FMath::Pow(.367/3.17,z),Interp(1.155,.148,1.-FMath::Pow(1.-z,2.)),2.);
    }else if(n==11||n==12){
        const double z=n==11?Suave(.17,.95,u):1.;
        mira(.367,Interp(.148,.096,z),Interp(2.,6.,z),-90.);
    }else if(n==14){
        const double z=Suave(.0,.58,u),r=Suave(.68,1.,u);
        mira(Interp(.624,1.07,z)+.22*r,Interp(.202,.302,z)-.08*r,4.,-88.);
    }else if(m.Red()){
        mira(1.19,.27,5.,-90.);
    }
    if(panel){
        // Sin rótulos propios. El recuadro usa su leyenda y carece de escala
        // compartida con el modelo principal.
        corte.Ancho=FMath::Min(corte.Ancho,cam.Alto*10.*1.36);
    }
    const int ant=e.Capa;e.Capa=0;
    corte.Paredes();corte.Epidermis();corte.Conjuntivo();corte.Adiposo();corte.Anexos();
    corte.Red();corte.Sangre();corte.Instrumentos();
    Filo(corte,m,panel);
    if(!panel&&n==5)GirarMuestra(corte,m);
    if(panel&&m.Red())AnclarRama(corte,m);
    if(!panel){
        if(n==5&&m.Giro<.55){
            corte.Marca(corte.P(-.47,.0,.0),TEXT("Superficie"),-1,.15,AstraCortePiel::Crema);
        }else if(n==8){
            corte.Marca(corte.P(-.26,.309),TEXT("Dermis"),-1,.34,AstraCortePiel::Rosa);
            if(u>.37)corte.Marca(corte.P(.26,2.519),TEXT("Hipodermis"),1,-.48,AstraCortePiel::Miel);
        }else if(n==9){
            corte.Marca(corte.P(-.413,.054),TEXT("Epidermis"),-1,.31,AstraCortePiel::Crema);
            corte.Marca(corte.P(-.341,.858),TEXT("Dermis"),-1,-.28,AstraCortePiel::Rosa);
            const double x=.56,super=corte.Super(x,.0),fondo=corte.Z.Base();
            auto linea=[&](double i,double j,uint32 col,double width=.009){
                corte.Tubo({V(x,.16,super-i),V(x,.16,super-j)},width,col,8);
                for(double y:{i,j})corte.Tubo({V(x-.045,.16,super-y),V(x+.045,.16,super-y)},width,col,8);
            };
            linea(.0,corte.Z.Epidermis,0xFFF0A0);
            linea(corte.Z.Epidermis,fondo,0xFFA093);
            corte.Marca(V(x,.16,super-.051),TEXT("0,10 mm"),1,.43,AstraCortePiel::Crema);
            corte.Marca(V(x,.16,super-1.04),TEXT("1,96 mm"),1,-.18,AstraCortePiel::Rosa);
        }else if(n==10){
            const double salto=Suave(.247,.884,u);
            const double r=Interp(.119,.867,salto);
            const V pos=corte.Asa(0,r);
            corte.Marca(corte.P(-.105,.041),TEXT("Epidermis"),-1,.22,AstraCortePiel::Crema);
            corte.Marca(corte.Asa(0,.5),TEXT("Asa capilar"),1,.31,AstraCortePiel::Rojo);
            if(u>.17){
                corte.Grano(pos+V(.0,.009,.0),V(.0043,.004,.0041),0xF14837,0.,10);
                corte.Marca(pos,TEXT("Glóbulo rojo"),-1,-.25,AstraCortePiel::Blanco);
            }
        }else corte.Nombres();
    }
    e.Capa=ant;
}
} // MarcoPiel

bool OP::CargarBorde(TArray<FAstraTexto>& caps){
    const auto v=AstraDatos::Leer(TEXT("operacion/borde.json"));
    if(!v||FichasPiel.Num()!=26)return false;
    FAstraTexto c;c.Id=TEXT("by_borde");c.Grupo=TEXT("Operación");c.Seccion=TEXT("bypass");
    c.Titulo=v->GetStringField(TEXT("titulo"));c.Duracion=v->GetNumberField(TEXT("duracion"));
    c.Bajada=TEXT("La incisión y el sangrado en dos escalas. Microscopia de piel humana.");
    const auto& reloj=v->GetArrayField(TEXT("inicio"));const auto& planos=v->GetArrayField(TEXT("planos"));
    if(planos.Num()!=MarcoPiel::InicioGrupo[MarcoPiel::Cantidad]||reloj.Num()!=planos.Num()||!FMath::IsFinite(c.Duracion))return false;
    TArray<LeccionPiel> lecciones;
    for(int i=0;i<planos.Num();i++){
        const auto& r=planos[i]->AsObject();const double seg=reloj[i]->AsNumber();
        if(!r||!FMath::IsFinite(seg)||seg>=c.Duracion||(!i&&seg!=0.)||(i&&seg<=c.Inicio.Last()))return false;
        auto& f=lecciones.AddDefaulted_GetRef();
        f.Grupo=int(r->GetNumberField(TEXT("grupo")));f.Local=int(r->GetNumberField(TEXT("local")));
        f.Titulo=r->GetStringField(TEXT("titulo"));f.Clave=r->GetStringField(TEXT("pista"));
        f.Detalle=r->GetStringField(TEXT("lectura"));f.Limite=r->GetStringField(TEXT("limite"));
        f.Enlace=r->GetStringField(TEXT("url"));f.Fuente=r->GetStringField(TEXT("fuente"));
        f.Destino=r->GetStringField(TEXT("destino"));const FString voz=r->GetStringField(TEXT("voz"));
        if(f.Grupo!=MarcoPiel::Grupo(i)||!f.Enlace.StartsWith(TEXT("https://"))||voz.IsEmpty()||f.Local<0)return false;
        if(f.Destino==TEXT("piel")?!FichasPiel.IsValidIndex(f.Local):!PorID.Contains(f.Destino))return false;
        c.Frases.Add(voz);c.Inicio.Add(seg);
    }
    FichasBorde=MoveTemp(lecciones);caps.Add(MoveTemp(c));return true;
}
void OP::GeometriaBorde(FAstraDibujo& e,FVector& centro,double& alto,double& giro,double& eleva){
    using namespace MarcoPiel;
    Momento m(Frase,U);Lente cam;
    if(SeguimosIncision&&Frase==3)m.P=Interp(VueltaPiel.U,.385,Suave(0.,1.,m.U));
    if(m.Torax()||(Frase==5&&U<.40)){
        const double peso=m.VistaDeLaLupa(SeguimosIncision,Local);
        Campo(e,m,Reloj,cam,false,false,peso);
        if(peso<1.){
            // Se traslada el eje de la proyección sin cambiar el ancho
            // del panel de texto. El halo sigue a la misma malla de piel.
            PX=.5*An*Interp(.546,.586,peso);
            const double aspecto=FMath::Max(1.,PH*1.04/(An*.546))/FMath::Max(1.,PH*1.04/PW);
            cam.Alto*=FMath::Pow(aspecto,1.-peso);
            if(Frase==3){
                cam.Giro+=FMath::UnwindDegrees(double(VueltaPiel.Giro))*(1.-peso);
                cam.Eleva+=VueltaPiel.Elev*(1.-peso);
                cam.Alto*=FMath::Pow(FMath::Max(.05,double(VueltaPiel.Zoom)),peso-1.);
            }
        }
    }
    else if(Frase==6)AstraCorteLamina::Mostrar(e,U,cam.Centro,cam.Alto,cam.Giro,cam.Eleva);
    else if(m.Red())AstraPielTapon::Mostrar(e,Frase-20,U,Reloj,cam.Centro,cam.Alto,cam.Giro,cam.Eleva);
    else Lupa(e,m,Reloj,cam,false);
    centro=cam.Centro;alto=cam.Alto;giro=cam.Giro;eleva=cam.Eleva;
}

