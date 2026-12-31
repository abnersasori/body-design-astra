// El mismo volumen del paciente se descubre por sectores. Un dato clínico nunca se deduce del contorno.
namespace AstraQuirofano {
static V Tronco(double theta,double z,double alivio=0.,double arrugas=0.){
    const double c=std::cos(theta),s=std::sin(theta);
    const double cuello=S(z,53.7,60.7),hombro=G((z-51.)/7.);
    const double panza=G((z-23.)/16.);
    const double rx=L(17.2+2.8*panza+5.75*hombro,6.1,cuello);
    const double ry=L(13.2+3.6*panza+1.1*hombro,6.5,cuello);
    const double w=arrugas*(.22*std::sin(18.*theta+.13*z+std::sin(z*.24))+.098*std::cos(21.*theta-z*.44));
    return V((rx+alivio+w)*c,(ry+alivio+w)*s-1.8-.8*hombro-1.75*cuello,z);
}
static void Bata(D& e,double abierta,double minZ=1.,bool brazos=true){
    const double abrir=1.49*FMath::Clamp(abierta,0.,1.);
    auto lado=[&](double u,double v){
        const double z=L(minZ,60.4,v);
        const double d=abrir*(1.-S(z,54.,60.));
        return Tronco(L(.25*Tau+d,1.25*Tau-d,u),z,.48,.98);
    };
    Tela(e.Piel[0],78,44,lado,[](double u,double v,V p){
        const double costura=FMath::Min(u,1.-u);
        return Ton(C(0x387890),(.72+.22*S(costura,0.,.25)+.08*std::cos(p.X*.7+p.Z*.35))*(.91+.1*v));
    });
    for(int s=0;s<=1;s++){
        Puntos borde;
        for(int j=0;j<67;j++)borde.Add(lado(s,j/66.));
        e.Tubo(borde,.158,0x719EAB,6);
    }
    Puntos cuello;
    for(int i=0;i<=55;i++)cuello.Add(lado(i/55.,1.));
    e.Tubo(cuello,.43,0x719EAB,9);
    if(!brazos)return;
    for(int s:{-1,1}){
        Tela(e.Piel[0],40,18,[&](double u,double f){
            const double t=u*Tau,rz=G((f-1.)/.48);
            const double r=1.+.034*std::sin(t*6.+2.*f);
            return V(s*18.5*(1.-.30*rz)+(7.39-.92*f)*r*std::cos(t),-3.51+10.4*r*std::sin(t),44.9+12.8*f-2.1*std::cos(t)*s);
        },[](double u,double f,V p){return Ton(C(0x326C80),.88+.13*std::cos(7.*u*Tau+f*5.));});
    }
}
static void Manguito(D& e,double hincha,double t,Toma& q,bool detalle){
    const auto punto=[&](double f,double z,double ext=0.){
        const double a=f*Tau;
        const double w=.49*hincha*std::sin(z*UE_DOUBLE_PI);
        return V(19.86+1.41*(.5-z)+(6.1+ext+w)*std::cos(a),-2.48+(7.77+ext+w)*std::sin(a),30.6+11.8*z);
    };
    Tela(e.Piel[0],72,15,[&](double u,double v){return punto(u,v);},[&](double u,double v,V p){
        return Ton(C(u>.32&&u<.46?0x2F465C:0x283950),.72+.26*std::sin(v*UE_DOUBLE_PI)+.095*std::cos(11.*Tau*u+2.*v));
    });
    for(double z:{0.,.94}){
        Puntos h;for(int i=0;i<=60;i++)h.Add(punto(i/60.,z,.048));
        e.Tubo(h,.15,0x507185);
    }
    for(int i=0;i<5;i++)e.Tubo({punto(.174+i*.019,.18,.055),punto(.174+i*.019,.84,.055)},.061,0x608393,5);
    auto m=punto(.23,.109,.06);
    const V disp(37.,4.,30.4);
    auto tubo=Cable(m,m+V(1.,1.,-17.6),disp+V(-15.,1.33,-6.22),disp+V(-6.,0.,-.71));
    e.Tubo(tubo,.26,0x385463,10);
    Eje(e,m-Z*1.1,m+Z,.38,0x7890A0);
    Bisel(e,disp,V(6.9,2.03,5.49),1.19,0xD8DFDB,3);
    Bisel(e,disp+Y*1.83+Z*.78,V(5.85,.32,3.73),.29,0x1A2E36);
    Eje(e,disp+V(4.,1.89,-3.89),disp+V(4.,2.24,-3.89),.66,0x26C3B9,18);
    if(detalle){
        Puntos graf;
        for(int j=0;j<=100;j++){
            const double v=j/100.;
            graf.Add(disp+V(-4.9+9.8*v,2.28,.17+(.47+hincha*.91)*std::sin(v*9.*UE_DOUBLE_PI-5.32*t)*G(2.2*(v-.48))));
        }
        e.Tubo(graf,.052,0x5DE5D7,5);
        q.Texto(disp+V(0.,2.32,3.11),TEXT("Oscilaciones"),Perla,12.);
    }
}
// En consulta se usa el mismo recorte por intersección de caras que en ventilación.
// Se declara aquí porque AstraVentilacionQ se incluye después de los planos del aula.
namespace VentQ {template<class Campo> static void Ventana(D&,int,int,Campo);}
namespace ConsultaQ {
struct Postura {
    V hombro,codo;
    Base brazo;
    double largo;
    explicit Postura(int lado):
        hombro(17.*lado,-2.4,52.8),codo(lado>0?V(35.,4.,35.6):V(-24.,-2.2,25.5)),
        brazo(hombro,codo-hombro,Y),largo((codo-hombro).Size()){}
    V radio(double a)const{return brazo.ey*std::cos(a)+brazo.ez*std::sin(a);}
    // Las dos arterias del atlas se mueven con el mismo brazo, sin recalcar una ruta en pantalla.
    V desdeAtlas(V p,int lado)const{
        const double f=(52.8-p.Z)/28.7;
        const V gesto=brazo(f*largo,-(p.X-lado*L(17.,22.2,f)),p.Y+L(2.4,3.8,f));
        return L(p,gesto,S(47.8-p.Z,0.,7.6));
    }
    double grosor(double d)const{
        return 4.55+1.27*G((d-9.8)/10.)+.63*G((d-1.5)/4.5);
    }
};
static const V Equipo(52.,7.,45.5);
static V ManguitoPunto(const Postura& r,double u,double v,double carga,double extra=0.){
    const double d=L(7.9,20.45,v);
    const double relleno=(.08+.61*carga)*std::sin(v*UE_DOUBLE_PI);
    return r.brazo(d)+r.radio(u*Tau)*(r.grosor(d)+.24+relleno+extra);
}
static void Persona(D& e,const Postura& izq){
    auto& g=e.Piel[0];const auto* piel=Modelos().Piezas.Find(2247);if(!piel)return;
    const Postura der(-1);
    // Sólo la cabeza y los antebrazos del atlas. Las uniones se alojan dentro del
    // cuello y del codo, nunca se corta por el primer vértice de cada triángulo.
    TArray<int32> mapa;mapa.Init(-1,piel->Verts.Num());
    for(int i=0;i<piel->Verts.Num();++i){
        const auto& w=piel->Verts[i];
        V p(w.X0,w.Y0,w.Z0),nor(w.NX,w.NY,w.NZ);
        FColor c(w.R,w.G,w.B,255);
        if(p.Z>57.){
            const V ejeCuello(0.,-3.28,p.Z);
            const V radial=p-ejeCuello;
            const double f=1.-S(p.Z,61.6,63.55);
            p=ejeCuello+radial*L(1.,FMath::Min(1.,5.92/FMath::Max(.01,radial.Size())),f);
            // Cabello y cejas siguen el relieve del cráneo.
            const double borde=75.2+3.1*S(p.Y,2.,7.)-.7*std::sin(.61*p.X);
            c=Mez(c,C(0x392C28),S(p.Z,borde-.33,borde+.4));
        }else if(p.Z<27.1&&p.Z>-15.&&FMath::Abs(p.X)>(p.Z<7.?19.2:16.9)){
            if(p.X>0.){
                // Antebrazo apoyado. El eje pasa del codo a la muñeca.
                const V eje(.28,.96,0.),lado(.96,-.28,0.);
                const double d=24.1-p.Z;
                const double apoyo=.104*FMath::Max(0.,d-3.5)+.97*S(d,27.,36.6);
                p=izq.codo+eje*d+lado*(p.X-22.2-.166*d)+Z*(p.Y+3.8-.245*d-apoyo);
                nor=(lado*nor.X+Z*nor.Y-eje*(nor.Z-.166*nor.X-.33*nor.Y)).GetSafeNormal();
            }else p+=der.codo-V(-22.2,-3.8,24.1);
            const V alCodo=p-(p.X>0.?izq.codo:der.codo);
            const double empalme=1.-S(alCodo.Size(),4.9,9.1);
            nor=L(nor,alCodo.GetSafeNormal(),empalme*.89).GetSafeNormal();
            c=Mez(c,C(0xCE9677),empalme);
        }else continue;
        mapa[i]=g.V.Num();g.Vertice(p,nor,c);
    }
    for(int i=0;i<piel->Tri.Num();i+=3){
        const int ia=mapa[piel->Tri[i]],ib=mapa[piel->Tri[i+1]],ic=mapa[piel->Tri[i+2]];
        if(ia>=0&&ib>=0&&ic>=0)g.Cara(ia,ib,ic);
    }
    for(int s:{-1,1}){
        const V ojo(3.13*s,5.63,73.85);
        e.Bola(ojo,V(1.26,1.01,.94),0xC4BDAE,FRotator::ZeroRotator,24);
        e.Bola(ojo+Y*.997,V(.41,.097,.41),0x47312A,FRotator::ZeroRotator,16);
        e.Bola(ojo+Y*1.078,V(.193,.035,.193),0x161A20,FRotator::ZeroRotator,14);
        e.Bola(ojo+V(.12,1.112,.11),V(.058),0xECE8DB,FRotator::ZeroRotator,8);
        e.Tubo(Curva({V(s*1.5,7.9,75.5),V(s*3.15,7.66,75.83),V(s*4.59,6.99,75.55),V(s*5.3,6.12,75.22)}),.117,0x563D33,7);
        const Postura& r=s>0?izq:der;
        e.Bola(r.codo,V(5.19,4.91,4.97),0xCE9677,FRotator::ZeroRotator,34);
        Tela(g,52,22,[&](double u,double v){
            const double d=r.largo*v;
            return r.brazo(d)+r.radio(u*Tau)*r.grosor(d);
        },[](double u,double v,V p){return Ton(C(0xCE9677),1.+(.08*std::sin(u*Tau)+.04*std::sin(v*7.))*(1.-S(v,.7,1.)));});
    }
    // Respaldo, mesa, almohadilla y soporte del monitor comparten el mundo del paciente.
    Bisel(e,V(0.,-19.5,23.),V(21.,3.6,29.),3.25,0x224152,3);
    Bisel(e,V(48.,18.,27.65),V(20.,24.,1.25),1.16,0x64818A,3);
    Bisel(e,V(40.,21.,29.95),V(10.33,20.7,1.11),1.02,0x486573,3);
    Eje(e,V(52.,7.,-9.),V(52.,7.,26.5),1.76,0x6B8796,24);
    Bisel(e,V(52.,7.,29.38),V(6.2,5.1,.53),.52,0x91A6AC);
    Eje(e,V(52.,7.,29.8),Equipo,1.23,0x9BB4BC,25);
}
static V PanoConsulta(double a,double z){
    const double f=S(z,52.,61.6);
    V p=Tronco(a,z,.48,.74);
    // Hombro redondo y cuello cerrado por debajo del mentón.
    p.X=L(p.X+.97*G((z-55.)/2.47)*std::cos(a),6.39*std::cos(a),f);
    p.Y=L(p.Y,-3.28+6.72*std::sin(a),f);
    return p;
}
static void Vestir(D& e,const Postura& izq){
    Tela(e.Piel[0],112,96,[](double u,double v){return PanoConsulta(u*Tau,L(-17.,61.6,v));},
        [](double u,double v,V p){return Ton(C(0x3C7788),.91+.061*std::cos(p.X*.7+p.Z*.35)+.045*std::sin(u*Tau*31.));});
    Puntos cuello,frente;
    for(int i=0;i<=88;++i){cuello.Add(PanoConsulta(Tau*i/88.,61.6));frente.Add(PanoConsulta(.25*Tau,L(-17.,61.6,i/88.)));}
    e.Tubo(cuello,.36,0x8DAFBA,10);e.Tubo(frente,.108,0x7EA2AE,7);
    const Postura der(-1);
    for(int s:{-1,1}){
        const Postura& r=s>0?izq:der;
        auto manga=[&](double u,double v){
            const double a=u*Tau,d=L(-6.69,6.74,v);
            const double cap=d<0.?std::sqrt(1.-d*d/(6.70*6.70)):1.;
            const double radio=cap*(6.72+.49*v+.12*std::sin(8.*a+3.*v));
            V vtx=r.brazo(d)+r.radio(a)*radio;
            vtx.Z-=.47*FMath::Max(0.,vtx.Z-54.);
            return vtx;
        };
        Tela(e.Piel[0],60,36,manga,[](double u,double v,V p){return Ton(C(0x397689),.86+.11*std::cos(8.*u*Tau+v*3.));});
        Puntos borde;for(int i=0;i<=64;++i)borde.Add(manga(i/64.,1.));
        e.Tubo(borde,.16,0x8BAEBB,7);
        Disco(e.Piel[0],r.brazo(6.71),r.brazo.ex,7.15,0x27566B,48,5.46);
    }
}
// Un único campo en coordenadas de paciente recorta también las costuras y la manga.
// El contorno óptico deja a la vista los tejidos vecinos, no representa una incisión.
template<class Campo>
static void VerInterior(D& e,int iv,int ii,Campo campo,int alfa){
    auto& f=e.Piel[1];const int nv=f.V.Num(),ni=f.I.Num();
    VentQ::Ventana(e,iv,ii,campo);
    if(alfa>0){for(int j=nv;j<f.C.Num();++j)f.C[j].A=uint8(alfa);return;}
    f.V.SetNum(nv,EAllowShrinking::No);f.N.SetNum(nv,EAllowShrinking::No);
    f.C.SetNum(nv,EAllowShrinking::No);f.I.SetNum(ni,EAllowShrinking::No);
}
// La onda de presión se muestra independiente de las lecturas diagnósticas de PAS y PAD.
// El tiempo se acorta. Amplitud de la oscilación y presión del manguito son dos escalas.
// Fundamentos de la oscilometría: British & Irish Hypertension Society, PMC8076036.
static double Inflado(double u){
    return S(u,.028,.292)*(1.-S(u,.307,.981));
}
static double Onda(double u,double t){
    const double a=Frac(t*1.23);
    return G((Inflado(u)-.61)/.24)*(G((a-.245)/.103)+.24*G((a-.454)/.13)-.234);
}
static void Tensiometro(D& e,Toma& q,const Postura& r,bool activo,double u,double t){
    const double carga=activo?Inflado(u):0.;
    const auto punto=[&](double a,double v,double sep=0.){return ManguitoPunto(r,a,v,carga,sep);};
    auto& g=e.Piel[0];
    Tela(g,72,20,[&](double a,double v){return punto(a,v);},[](double a,double v,V p){
        return Ton(C(a>.19&&a<.39?0x35526F:0x293F57),
            .77+.18*std::sin(v*UE_DOUBLE_PI)+.04*std::cos(a*34.*Tau+v*4.));
    });
    for(double fin:{0.,1.}){
        Puntos ribete;
        for(int j=0;j<=72;++j)ribete.Add(punto(j/72.,fin));
        e.Tubo(ribete,.128,0x7196A8,7);
        const double d=fin>0.?20.45:7.9;
        Disco(g,r.brazo(d),r.brazo.ex*(2.*fin-1.),r.grosor(d)+.24,0x425D6B,56,r.grosor(d)-.03);
    }
    for(double a:{.192,.39}){
        Puntos borde;
        for(int i=0;i<=24;++i)borde.Add(punto(a,i/24.,.043));
        e.Tubo(borde,.083,0x94B3BE,6);
    }
    for(int j=0;j<=6;++j){
        const double v=.18+j*.095;
        e.Tubo({punto(.205,v,.062),punto((j%3)?.221:.239,v,.062)},.048,0xBCD4E2,5);
    }
    // Conector, alivio de tensión, tubo de aire y racor lateral continuos.
    const V inicio=punto(.281,.81,.04),final=Equipo+V(-9.55,0.,-2.42);
    const V dir=r.radio(.281*Tau);
    Eje(e,inicio-dir*.27,inicio+dir*.95,.46,0x7293A6,16);
    Eje(e,inicio+dir*.94,inicio+dir*1.46,.38,0x304253,14,.29);
    const Puntos tubo=Cable(inicio+dir*1.4,inicio+dir*3.33+V(2.8,0.,-.45),
                             final+V(-6.3,2.8,-2.39),final,34);
    e.Tubo(tubo,.249,0x496575,12);
    Eje(e,final-X*.56,final+X*1.08,.438,0x829CAB,18);
    Aro3(e,final-X*.51,X,.39,.073,0xC8D4D7);
    Bisel(e,Equipo,V(9.1,2.62,7.42),1.36,0xCCDAD9,4);
    Bisel(e,Equipo+V(0.,2.48,.62),V(8.15,.34,5.85),.31,0x425E6B,3);
    Bisel(e,Equipo+V(0.,2.81,.62),V(7.87,.09,5.55),.086,0x152C37);
    Eje(e,Equipo+V(6.25,2.39,-6.21),Equipo+V(6.25,2.84,-6.21),.65,0x34B8AF,20);
    for(int j=0;j<8;++j)Bisel(e,Equipo+V(-6.98+.33*j,2.61,-6.21),V(.061,.057,.47),.041,0x608694);
    auto lcd=[](double x,double z){return Equipo+V(x,2.997,z);};
    for(int j=0;j<=6;++j){
        const double x=-7.2+j*2.4;
        Eje(e,lcd(x,-3.99),lcd(x,-.28),.015,0x3B5963,5);
    }
    for(int j=0;j<=3;++j){
        const double z=-3.99+1.237*j;
        Eje(e,lcd(-7.2,z),lcd(7.2,z),.016,0x486670,5);
    }
    if(activo){
        // Historial causal durante el desinflado. No se grafica presión sistólica ni
        // se interpreta una única lectura del manguito como un diagnóstico.
        const double avanzar=S(u,.292,.988);
        const double p=180.*carga+2.25*Onda(u,t);
        q.Texto(lcd(0.,4.96),TEXT("Presión del brazalete"),Perla,13.);
        const int presion=FMath::Max(0,int(FMath::RoundToInt(p)));
        q.Texto(lcd(0.,3.15),FString::Printf(TEXT("%d mmHg"),presion),Verde,20.);
        q.Texto(lcd(0.,.89),u<.292?TEXT("Inflado"):TEXT("Oscilaciones ampliadas"),Azul,12.);
        Puntos curva;
        for(int j=0;j<=174;++j){
            const double f=j/174.;
            const double antes=L(.292,FMath::Max(.292,u),f);
            const double onda=u<.292?0.:Onda(antes,t-(u-antes)*13.575208333);
            curva.Add(lcd(-7.1+14.2*f*(u<.292?1.:avanzar),-2.55+1.97*onda)+Y*.07);
        }
        if(u<.292||avanzar>.001){
            e.Tubo(curva,.062,0x77F6DA,6);
            e.Bola(curva.Last(),V(.154),0xE2FFF5,FRotator::ZeroRotator,10);
        }
        e.Rotulo(punto(.33,.54,.08),TEXT("Brazalete"),-1,2.1,Azul);
        e.Rotulo(En(tubo,.43),TEXT("Tubo de aire"),-1,-2.2,Perla);
        e.Rotulo(Equipo+V(8.65,2.5,2.66),TEXT("Tensiómetro"),1,2.1,Verde);
    }else{
        for(double central:{-2.37,0.,2.37})Eje(e,lcd(central-.72,3.16),lcd(central+.72,3.16),.142,0x7EC7C8,8);
        Eje(e,lcd(-7.1,-2.2),lcd(7.1,-2.2),.047,0x4D999C,6);
    }
}
// Campo óptico en X/Z. Las prolongaciones siguen los vasos por las axilas y
// conservan el contorno del deltoides en vez de cortar la manga de lado a lado.
static double InteriorTorax(V p){
    const double dx=p.X/14.1,dz=(p.Z-46.4)/12.81;
    double campo=12.*(std::sqrt(std::sqrt(dx*dx*dx*dx+dz*dz*dz*dz))-1.);
    const auto canal=[&](double xa,double za,double xb,double zb,double ancho){
        const double x=xb-xa,z=zb-za;
        const double f=FMath::Clamp(((p.X-xa)*x+(p.Z-za)*z)/(x*x+z*z),0.,1.);
        const double h=p.X-xa-f*x,v=p.Z-za-f*z;
        const double d=std::sqrt(h*h+v*v)-ancho;
        const double redondeo=FMath::Max(0.,1.37-FMath::Abs(d-campo));
        campo=FMath::Min(campo,d)-.182*redondeo*redondeo;
    };
    const double s=p.X>0.?1.:-1.;
    canal(5.82*s,56.4,12.1*s,53.65,2.51);
    canal(12.1*s,53.65,15.*s,48.32,2.9);
    if(p.X>0.){
        canal(14.9,48.35,18.31,44.92,2.72);
        canal(18.31,44.92,22.15,44.58,2.59);
    }else canal(-14.95,48.33,-17.53,42.79,2.73);
    return FMath::Max(campo,-3.61-p.Y);
}
static void Circulacion(D& e,Anatomia& a,const Postura& izq,double u,double t){
    auto& g=e.Piel[0];
    // La pared anterior de la caja torácica se atenúa. Se mantienen las referencias
    // laterales y posteriores de las costillas y los lóbulos de ambos pulmones.
    int nv=g.V.Num(),ni=g.I.Num();
    a.Costillas(e);
    VerInterior(e,nv,ni,[](V p){return -1.85-p.Y;},0);
    nv=g.V.Num();ni=g.I.Num();
    a.Aliento=.36+.28*std::sin(t*1.59);
    for(int id=2242;id<=2246;++id)a.Pieza(e,id,0x966A68,.79);
    VerInterior(e,nv,ni,[](V p){
        return FMath::Max(-3.5-p.Y,FMath::Min(50.3-p.Z,FMath::Abs(p.X-1.2)-5.8));
    },43);
    a.Pieza(e,1675);a.Pieza(e,1758);
    a.Pieza(e,1183);a.Pieza(e,1236);a.Pieza(e,2140);
    a.Pieza(e,1952);a.Pieza(e,1953);a.Pieza(e,1945,0xBD4034);
    a.Pieza(e,1258);a.Pieza(e,879);
    AstraAccesoTorax::Cayado(e);
    const Postura der(-1);
    for(int s:{-1,1}){
        const Postura& r=s>0?izq:der;
        Aplicar(g,s>0?981:1015,[&](V& p,V& normal,FColor& color){
            const V gesto=r.desdeAtlas(p,s);
            const V tang=(r.desdeAtlas(p+Z*.02,s)-gesto).GetSafeNormal();
            const V normalGesto=(r.brazo.ez*normal.Y-r.brazo.ey*normal.X+tang*normal.Z).GetSafeNormal();
            normal=L(normal,normalGesto,S(47.8-p.Z,0.,7.6)).GetSafeNormal();
            const double fase=Frac(1.23*t-.31-.135*S(49.-p.Z,0.,25.));
            color=Mez(C(0xC23830),C(0xFFB365),.94*G((fase-.06)/.084));
            p=gesto;
        });
    }
    e.Rotulo(V(2.71,7.14,44.05),TEXT("Corazón"),-1,1.14,Coral);
    e.Rotulo(V(.42,3.59,50.78),TEXT("Aorta"),-1,3.55,Oro);
    e.Rotulo(V(5.8,.44,56.77),TEXT("Subclavia izquierda"),1,.52,Oro);
    if(u>.35)e.Rotulo(izq.desdeAtlas(V(16.2,-1.87,44.1),1),TEXT("Arteria braquial"),1,.55,Coral);
    if(u>.68)e.Rotulo(ManguitoPunto(izq,.32,.64,0.),TEXT("Brazalete"),1,-1.66,Azul);
}
} // ConsultaQ
static V GrasaLocal(double x,double z,double h){
    // La posición de la fascia depende de la misma superficie que reviste al paciente.
    const double radio=Tronco(0.,z).X;
    const double a=std::acos(FMath::Clamp(x/radio,-.985,.985));
    const double onda=.162*std::sin(.49*x+.54*z)+.082*std::cos(.9*z-.12*x);
    return Tronco(a,z,-1.03,.05)+Y*(h+onda);
}
static void Tejido(D& e,double acercar,double abrir){
    // Tabiques tenues entre lobulillos irregulares y una red superficial. Las células
    // individuales aparecen únicamente al cambiar de escala en la frase siguiente.
    Tela(e.Piel[0],76,43,[](double u,double v){
        return GrasaLocal(L(16.1,-13.3,u),L(12.1,41.2,v),-.11);
    },[](double u,double v,V p){return Ton(C(0xAC642E),.77+.17*std::sin(3.1*p.X+.6*p.Z));});
    struct Lobulo{V centro;double rx,ry,rz,sesgo;};
    TArray<Lobulo> volumen;volumen.Reserve(306);
    for(int j=0;j<17;++j)for(int i=0;i<18;++i){
        const int id=313*j+31*i+127;
        const double x=-12.85+1.63*i+.81*(j&1)+.78*(H(id)-.5);
        const double z=13.12+1.7*j+.76*(H(id+1)-.5);
        const V centro=GrasaLocal(x,z,.025);
        if(acercar>.87&&((centro-V(3.71,14.4,26.8)).SizeSquared()>144.))continue;
        const double rx=1.08+.51*H(id+2),ry=.67+.365*H(id+3),rz=.94+.54*H(id+4);
        const double fase=H(id+5)*Tau;
        volumen.Add(Lobulo{centro,rx,ry,rz,.21*std::cos(fase)});
        const auto base=Mez(C(0xDB923E),C(0xF8CA74),H(id+6));
        const int pasos=(FMath::Abs(x-3.71)<5.&&FMath::Abs(z-26.8)<5.)?22:11;
        Tela(e.Piel[0],pasos,pasos/2,[&](double u,double v){
            const double a=u*Tau,b=(v-.5)*UE_DOUBLE_PI;
            const double r=1.+.094*std::sin(3.*a+fase)*std::cos(b)+.046*std::sin(5.*b+2.*a);
            const double dx=rx*std::cos(a)*std::cos(b)*r;
            const double dz=rz*std::sin(b)*r+.21*dx*std::cos(fase);
            return centro+V(dx,ry*std::sin(a)*std::cos(b)*r-.044*x*dx,dz);
        },[&](double u,double v,V p){return Ton(base,.85+.12*std::cos(v*3.4-1.7)+.053*std::sin(u*20.+fase));});
    }
    // Mantener las ramificaciones sobre el relieve local, bajo la cubierta al cerrarla.
    auto rasante=[&](double x,double z){
        V p=GrasaLocal(x,z,.53);
        double y=p.Y;
        for(const auto& lob:volumen){
            const double dx=p.X-lob.centro.X;if(FMath::Abs(dx)>1.83)continue;
            const double dz=p.Z-lob.centro.Z-lob.sesgo*dx;
            const double nivel=1.20-dx*dx/(lob.rx*lob.rx)-dz*dz/(lob.rz*lob.rz);
            if(nivel>0.)y=FMath::Max(y,lob.centro.Y+lob.ry*std::sqrt(nivel)-.044*lob.centro.X*dx);
        }
        const double x0=(p.X-2.51)/12.4,z0=(p.Z-26.8)/11.7;
        p.Y=L(p.Y,y,S(abrir*abrir-x0*x0-z0*z0,0.,.067));
        return p;
    };
    for(int i=0;i<3;++i){
        Puntos linea;
        for(int j=0;j<=84;++j){
            const double z=L(13.5,40.5,j/84.);
            const double x=-8.1+7.35*i+1.61*std::sin(.265*z+1.75*i)+.35*std::sin(1.27*z+.41*i);
            linea.Add(rasante(x,z));
        }
        e.Tubo(linea,i==1?.115:.073,i==1?0xA74C3A:0xA3645A,9);
        for(int k=0;k<4;++k){
            const V origen=linea[14+15*k];
            const double mano=(k&1)?1.:-1.;
            Puntos rama{origen};
            for(int j=1;j<=15;++j){
                const double d=j/15.;
                V punto=rasante(origen.X+mano*3.28*d,origen.Z+1.81*d+std::sin(d*6.)*.23);
                punto.Y-=.37*S(d,.72,1.);rama.Add(punto);
            }
            e.Tubo(rama,.047,0xB45A43,6);
        }
    }
}
// En el inserto microscópico la apertura del adipocito explica el volumen que ocupa la gota.
static void Adipocito(D& e,double u,double t){
    const double corte=S(u,.29,.64);
    auto& g=e.Piel[0];const FColor lip=C(0xE4AA56);
    for(int j=-2;j<=2;j++)for(int i=-3;i<=3;i++){
        const int k=i+7*j+100;
        const double x=1.89*i+((j&1)?.97:0.),z=1.71*j;
        if(!i&&!j)continue;
        if(x*x+z*z>28.)continue;
        const V o=V(x,-.67-H(k)*.9,z);
        const V r(.96+.11*H(k+3),1.08,1.+.12*H(k+5));
        e.Bola(o,r,k%2?0xDC9C53:0xF4BD69,FRotator(4.,5.,31.*H(k)),20);
        e.Bola(o+V(.28,.89,-.23),V(.17,.066,.093),0x984765,FRotator(0.,-20.,30.),14);
    }
    auto red=Curva({V(-5.5,-1.2,-1.6),V(-4.,.4,-1.3),V(-2.5,.58,-1.17),V(-1.77,.63,-.67),V(-1.22,.84,.36),V(-.72,1.03,1.12),V(.64,.76,1.35),V(2.26,.38,1.78),V(4.,-.04,2.13),V(5.,-1.2,1.71)},12);
    // Abertura longitudinal de la pared capilar. Los hematíes avanzan por el eje.
    auto pared=[&](double a,double f,double radio){
        const V dir=(En(red,f+.006)-En(red,f-.006)).GetSafeNormal();
        const V lado=(Y^dir).GetSafeNormal(),frente=dir^lado;
        const double ang=L(.81,Tau-.81,a);
        return En(red,f)+(frente*std::cos(ang)-lado*std::sin(ang))*radio;
    };
    Tela(g,22,96,[&](double a,double f){return pared(a,f,.135);},
        [](double a,double f,V p){return C(0xA34546);});
    Tela(g,22,96,[&](double a,double f){return pared(a,f,.107);},
        [](double a,double f,V p){return C(0x711F28);},true);
    for(int lado:{0,1}){
        Tela(g,2,96,[&](double a,double f){return pared(lado,f,.107+a*.028);},
            [](double a,double f,V p){return C(0xD77B68);},lado>0);
    }
    e.Tubo(Curva({En(red,.405),V(-2.,.81,.64),V(-2.65,.51,1.12),V(-3.6,.11,1.82),V(-4.7,-1.23,1.7)}),.073,0xBB5250,11);
    for(int j=0;j<9;j++){
        const V p=En(red,Frac(j/9.+t*.19));
        e.Hematie(p,.082,.82,FRotator(21.,0.,78.));
    }
    auto borde=[&](double a,double f,double escala){
        const double h=Tau*a,b=L(.009+1.19*corte,UE_DOUBLE_PI-.006,f);
        const double peso=.98+.019*std::sin(h*4.+2.*b)+.013*std::cos(h*3.-5.2*b);
        return V(1.018*std::cos(h)*std::sin(b),std::cos(b),1.034*std::sin(h)*std::sin(b))*escala*peso;
    };
    Tela(g,84,40,[&](double a,double b){return borde(a,b,1.073);},[&](double a,double b,V p){return Mez(lip,C(0xFFDC94),.44+.27*std::sin(a*18.+3.7*b));});
    Tela(g,84,6,[&](double a,double b){return borde(a,0.,.925+.148*b);},[](double a,double b,V p){return Ton(C(0xFDDCA8),.55+.45*b);});
    e.Bola(O,V(.912,.896,.913),0xE9A028,FRotator::ZeroRotator,54);
    e.Bola(V(.836,.413,-.369),V(.146,.084,.285),0xA86992,FRotator(19.,32.,-28.),24);
    e.Rotulo(corte>.5?borde(.468,0.,1.02):V(-.74,.824,.18),TEXT("Adipocito"),-1,.19,Oro);
    e.Rotulo(En(red,.38),TEXT("Capilar"),-1,.58,Coral);
    if(corte>.57){e.Rotulo(V(.14,.87,.19),TEXT("Gota de grasa"),1,.32,Oro);e.Rotulo(V(.893,.46,-.42),TEXT("Núcleo"),1,-.27,Azul);}
    // Una célula de orden 100 µm, no una medición de este paciente.
    for(auto& v:g.V)v*=.005;
    for(auto& r:e.Rotulos){r.Ancla*=.005;r.Altura*=.005;}
}


static void Regiones(D& e,Anatomia& a,bool fondo,bool inferior){
    if(fondo){
        a.Pieza(e,879);a.Pieza(e,1758);a.Pieza(e,1675);a.Pieza(e,1930);a.Pieza(e,2055);
        if(inferior)a.Intestino(e);else a.Pieza(e,2066);
    }
    a.Pieza(e,2056,0xCB8370);
    Gaster(e,a);
}
// Eje del esófago medido en cortes de la pieza 2056. Interpolar por altura mantiene el
// centro del bocado en el lumen aunque los controles del trayecto no sean equidistantes.
static V EjeAlimento(double z){
    static const V secciones[]={
        V(1.58,1.79,33.6),V(1.49,1.72,34.),V(1.26,1.28,35.),V(.96,.59,36.),
        V(.52,-.63,38.),V(.31,-1.56,40.),V(.17,-2.17,42.),V(.03,-2.72,45.),
        V(.01,-2.87,47.),V(.02,-2.84,49.),V(.22,-2.39,52.),V(.15,-1.72,54.),
        V(-.03,-1.22,57.),V(.04,-.74,60.),V(-.02,-.61,61.)};
    for(int i=1;i<int(UE_ARRAY_COUNT(secciones));++i){
        const V ant=secciones[i-1],sig=secciones[i];
        if(z<=sig.Z)return L(ant,sig,FMath::Clamp((z-ant.Z)/(sig.Z-ant.Z),0.,1.));
    }
    return secciones[UE_ARRAY_COUNT(secciones)-1];
}
// Recorta cada triángulo en su cruce con la sección y une las dos caras de la pared.
// Las interpolaciones usan el mismo parámetro en la cara externa y en la interna.
static void RecorteDigestivo(M& g,int ini,const TArray<int32>& triangulos,const TArray<double>& dist){
    for(int j=0;j<triangulos.Num();j+=3){
        int pol[4]={},corte[2]={},np=0,nc=0;
        for(int h=0;h<3;++h){
            const int ia=triangulos[j+h],ib=triangulos[j+(h+1)%3];
            const int pa=ini+2*ia,pb=ini+2*ib;
            if(dist[ia]<=0.)pol[np++]=pa;
            if((dist[ia]<=0.)==(dist[ib]<=0.))continue;
            const double w=dist[ia]/(dist[ia]-dist[ib]);
            const int nuevo=g.V.Num();
            for(int k=0;k<2;++k){
                const V v=L(g.V[pa+k],g.V[pb+k],w);
                const V normal=L(g.N[pa+k],g.N[pb+k],w).GetSafeNormal();
                const FColor tono=Mez(g.C[pa+k],g.C[pb+k],w);
                g.Vertice(v,normal,tono);
            }
            pol[np++]=nuevo;corte[nc++]=nuevo;
        }
        for(int h=2;h<np;++h){
            g.Cara(pol[0],pol[h-1],pol[h]);
            g.Cara(pol[0]+1,pol[h]+1,pol[h-1]+1);
        }
        if(nc==2){
            const int a0=corte[0],b0=corte[1],inicio=g.V.Num();
            V normal=((g.V[b0]-g.V[a0])^(g.V[a0+1]-g.V[a0])).GetSafeNormal();
            const bool inv=normal.Y<0.;if(inv)normal=-normal;
            for(int k:{a0,b0,a0+1,b0+1}){
                const V v=g.V[k];
                g.Vertice(v,normal,C(k==a0||k==b0?0xEBAC8B:0xBA6452));
            }
            Unir(g,inicio,inicio+1,inicio+2,inicio+3,inv);
        }
    }
}
static void Comida(D& e,Anatomia& a,int n,double f,double t){
    if(n==6||n==7){
        const Puntos estomago=Curva({EjeAlimento(34.55),V(2.08,2.24,34.11),V(3.36,3.14,33.5),V(5.64,4.41,31.52)},12);
        const Puntos salida=Curva({estomago.Last(),V(5.27,5.41,29.64),V(3.24,6.21,28.25),V(.45,7.,28.68),
            V(-1.44,5.82,28.78),V(-2.44,4.68,28.51),V(-3.51,3.23,28.6),V(-4.83,2.08,28.11),
            V(-5.52,1.54,26.41),V(-5.48,1.62,24.02),V(-4.66,2.32,22.41),V(-2.12,3.52,22.38),V(.36,3.93,23.27)},10);
        const V bolo=n==7?En(salida,S(f,.48,.963)):
            f<.623?EjeAlimento(L(59.24,34.55,S(f,.03,.623))):En(estomago,S(f,.623,.912));
        for(int k:{2056,2057,2066}){
            const auto* pieza=Modelos().Piezas.Find(k);if(!pieza)continue;
            auto& g=e.Piel[0];const auto& model=*pieza;
            TArray<double> dist;dist.Reserve(model.Verts.Num());
            const int ini=g.V.Num();
            for(const auto& v:model.Verts){
                V u(v.X0,v.Y0,v.Z0),nor(v.NX,v.NY,v.NZ);double q=0.;
                if(k==2056){
                    const V centro=EjeAlimento(u.Z);
                    const double dz=u.Z-bolo.Z;
                    const double onda=.29*G(dz/1.11)-.17*G((dz-1.85)/.8);
                    u.X+=(u.X-centro.X)*onda;u.Y+=(u.Y-centro.Y)*onda;
                    q=FMath::Max(u.Y-centro.Y-.075,34.38-u.Z);
                }else if(k==2057){
                    const double puerta=S(u.Z,32.,34.4)*(1.-S(u.X,1.64,3.86));
                    const double limite=L(YLinea(u.Z)+.54,EjeAlimento(u.Z).Y+.09,puerta);
                    q=FMath::Max(u.Y-L(4.33+.84*(u.X+2.68),limite,S(u.X,-2.4,.24)),-2.24-u.X);
                    u=a.Pared(u);
                }else{
                    const double plano=1.62+L(2.35,3.52,S(u.Z,25.2,28.64))*S(u.X,-5.65,-1.52);
                    q=FMath::Max(u.Y-plano,FMath::Min(u.Z-26.,u.X+2.24));
                }
                dist.Add(q);
                const FColor tejido=k==2057?C(0xC66F59):C(0xDA9276);
                const double peso=.56+.28*std::sin(v.X0*8.1+v.Z0*2.61)+.13*std::sin(v.Z0*4.27+v.Y0*2.);
                g.Vertice(u,nor,Ton(tejido,.68+.39*S(.25-q,0.,3.)));
                g.Vertice(u-nor*(k==2056?.105:.157),-nor,Ton(C(0x984139),.86+.26*peso));
            }
            RecorteDigestivo(g,ini,model.Tri,dist);
        }
        a.Pieza(e,1930,0xAC6249,.72);a.Pieza(e,2055,0x893941,.78);
        for(int i=0;i<19;i++){
            const double r=.17+.116*H(i+47);
            V v=bolo+V((H(611+i)-.5)*.63,.064+.19*H(123+i),(H(88+i)-.5)*.81);
            if(n==7&&i>8){
                const double q=t*1.36+i*2.7;
                v=L(v,V(5.78+1.91*std::cos(q),5.44+.77*std::cos(q*.73),30.71+2.04*std::sin(q)),S(f,0.,.45));
            }
            e.Bola(v,V(r,r*.95,1.29*r),i%3?0xF7CC85:0xEE9A4B,FRotator(i*18.,30.,0.),12);
        }
        e.Rotulo(bolo,n==7&&f>.38?TEXT("Contenido"):TEXT("Bocado"),-1,.84,Oro);
    }else{
        a.Pieza(e,2066);a.Pieza(e,2056,0xBE7359);Gaster(e,a,true);
        const Puntos nervio=Curva({V(7.4,8.,28.4),V(5.45,9.5,29.6),V(4.73,8.96,32.),V(3.67,7.16,34.4),V(1.24,3.5,35.6),V(.97,1.24,38.),V(.67,-.78,44.),V(1.1,-.75,56.)});
        e.Tubo(nervio,.098,0xDDAD5B,9);
        for(int i=0;i<5;i++)e.Tubo(Curva({nervio[12+i],V(4.,9.3,30.+i*.24),V(3.33-.36*i,9.1,30.4-.71*i)}),.045,0xD9AC6C,6);
        for(int i=0;i<4;i++){
            const V v=En(nervio,Frac(t*.54+i*.23));
            e.Bola(v,V(.147),0xFFCA46,FRotator::ZeroRotator,10);
        }
        if(f>.34){
            for(int i=0;i<23;i++){
                const double r=Frac(t*.46+.41*i);
                e.Bola(V(.38+H(i)*1.21+2.31*r,4.53+.61*std::sin(2.34*i)+1.26*r,23.14+1.57*r+.78*H(i-2)),V(.093),0x68DFD3,FRotator::ZeroRotator,8);
            }
            e.Rotulo(V(1.48,5.1,23.67),TEXT("Mensajes químicos"),1,-.8,Verde);
        }
        e.Rotulo(En(nervio,.37),TEXT("Señal nerviosa"),1,1.7,Oro);
    }
}
static Cam Aula(D& e,Toma& q,int n,double u,double t){
    Anatomia a;a.Tiempo=t;a.Latido=1.;
    if(n==2){
        Adipocito(e,u,t);
        return Via({O,.043,-105.,12.},{V(0.,.002,0.),.0151,-82.,5.},S(u,.0,.83));
    }
    if(n<=5){
        const ConsultaQ::Postura izq(1);
        auto& g=e.Piel[0];
        const int iv=g.V.Num(),ii=g.I.Num();
        ConsultaQ::Persona(e,izq);
        if(n==4)ConsultaQ::VerInterior(e,iv,ii,ConsultaQ::InteriorTorax,0);
        const int ropaV=g.V.Num(),ropaI=g.I.Num();
        ConsultaQ::Vestir(e,izq);
        const V brazalete=ConsultaQ::ManguitoPunto(izq,.28,.54,0.);
        const Cam cuerpo{V(9.,3.8,38.2),73.,-94.,4.9};
        const Cam torax{V(10.1,1.6,45.8),41.6,-92.,4.};
        if(n==1||n==3){
            const double abrir=n==1?S(u,0.,.291):1.;
            const double detalle=n==1?S(u,.44,.94):0.;
            // Se sigue el mismo punto en la pared hasta el último plano macroscópico.
            const V p=GrasaLocal(3.71,26.8,1.37);
            if(abrir>.006){
                ConsultaQ::VerInterior(e,ropaV,ropaI,[&](V v){
                    const double dx=(v.X-2.51)/12.4,dz=(v.Z-26.8)/11.7;
                    return FMath::Max(dx*dx+dz*dz-abrir*abrir,1.-v.Y);
                },0);
                Tejido(e,detalle,abrir);
                Puntos margen;
                for(int j=0;j<=100;++j){
                    const double ang=Tau*j/100.;
                    const double x=2.51+12.4*abrir*std::cos(ang),z=26.8+11.7*abrir*std::sin(ang);
                    const double radio=Tronco(0.,z,.48).X;
                    const double az=std::acos(FMath::Clamp(x/radio,-.98,.98));
                    margen.Add(ConsultaQ::PanoConsulta(az,z));
                }
                e.Tubo(margen,.23,0xAAC8C9,9);
            }
            ConsultaQ::Tensiometro(e,q,izq,false,u,t);
            if(n==3||u>.21){
                e.Rotulo(p,TEXT("Tejido adiposo"),-1,n==1?L(3.1,.73,detalle):2.8,Oro);
                Marcador(e,p,Y,n==1?L(2.5,.76,detalle):2.85,t,0xFFE09B);
            }
            if(n==1){
                const Cam cintura{V(2.71,11.,26.8),36.,-91.,7.};
                return u<.43?Via(cuerpo,cintura,S(u,0.,.42)):Via(cintura,{p,6.42,-84.,7.},detalle);
            }
            if(u>.37)e.Rotulo(brazalete,TEXT("Medición en el brazo"),1,1.8,Azul);
            return Via({p,15.75,-84.,7.},cuerpo,S(u,.0,.71));
        }
        if(n==4){
            ConsultaQ::VerInterior(e,ropaV,ropaI,ConsultaQ::InteriorTorax,21);
            ConsultaQ::Circulacion(e,a,izq,u,t);
            ConsultaQ::Tensiometro(e,q,izq,false,u,t);
            return Via({V(1.74,3.,47.1),32.4,-97.,4.8},torax,S(u,.11,.91));
        }
        ConsultaQ::Tensiometro(e,q,izq,n==5,u,t);
        if(n==5){
            const Cam brazo{V(40.,6.2,44.),28.7,-92.,5.};
            return Via({V(35.,6.,43.),39.2,-99.,6.},brazo,S(u,.06,.625));
        }
        e.Rotulo(V(1.24,15.61,27.),TEXT("Abdomen"),-1,.5,Verde);
        e.Rotulo(brazalete,TEXT("Brazalete"),1,2.2,Azul);
        return Via({V(10.2,2.8,43.9),109.,-99.,5.1},cuerpo,S(u,.14,.86));
    }
    if(n<=8){
        a.Distension=n==6?.5*S(u,.52,.84):.71+.23*std::sin(t);a.Mezcla=n==7?S(u,.22,.41):0.;
        Comida(e,a,n,u,t);
        if(n==6){
            e.Rotulo(EjeAlimento(L(49.,37.3,S(u,.26,.76))),TEXT("Esófago"),-1,1.1,Oro);
            e.Rotulo(V(6.91,6.31,33.2),TEXT("Estómago"),1,1.1,Coral);
            if(u>.53)e.Rotulo(V(-5.63,1.63,25.3),TEXT("Duodeno"),-1,-.7,Verde);
            return Via({V(1.,.63,44.),43.,-101.,2.},{V(3.13,4.7,32.52),19.3,-84.,8.},S(u,.29,.85));
        }
        if(n==7){
            e.Rotulo(V(9.98,4.71,30.73),TEXT("Pared muscular"),1,.71,Coral);
            if(u>.39)e.Rotulo(V(-5.61,1.55,25.46),TEXT("Intestino delgado"),-1,-1.35,Verde);
            return Via({V(3.13,4.7,32.52),19.3,-84.,8.},{V(.3,4.74,28.37),18.6,-97.,4.},S(u,.08,.83));
        }
        e.Rotulo(V(3.17,9.53,29.),TEXT("Estómago"),-1,1.8,Coral);
        if(u>.76)Marcador(e,V(1.53,5.21,23.35),Y,.91,t,Verde);
        return Via({V(1.37,4.,31.1),24.,-100.,-1.},{V(1.53,5.21,23.35),7.2,-66.,9.},S(u,.63,1.));
    }
    if(n==15){
        a.Distension=.84;
        Comida(e,a,8,.8,t);
        e.Rotulo(V(5.09,9.04,30.57),TEXT("Saciedad"),-1,.82,Oro);
        return Via({V(2.88,6.1,30.16),20.,-114.,7.},{V(.31,2.08,36.78),39.,-87.,2.},S(u,.18,.97));
    }
    if(n<19){
        Contorno(e,false,true,true);Bata(e,0.);Manguito(e,.25,t,q,false);
        e.Rotulo(V(1.,15.62,26.5),TEXT("Caso simulado"),-1,-3.,Verde);
        return Via({V(3.,3.15,39.5),95.,-119.+(n-16)*17.,7.},{V(4.,4.,36.5),77.,-102.+(n-16)*17.,3.},u);
    }
    a.Retraer=.72;a.Plegado=S(u,.17,.67);a.Separa=S(u,.39,.88);
    a.Higado(e);Regiones(e,a,true,false);
    e.Rotulo(V(1.48,2.3,34.86),TEXT("Esófago"),-1,2.,Oro);
    e.Rotulo(V(2.7,7.34,29.8),u>.61?TEXT("Manga"):TEXT("Estómago"),-1,-1.4,Verde);
    if(u>.58)e.Rotulo(a.Corte(V(8.1,8.72,31.),true),TEXT("Porción a retirar"),1,1.,Coral);
    return Via({V(2.2,4.84,32.),26.,-74.,7.},{V(5.25,4.7,31.),17.,-90.,18.},S(u,.03,.97));
}
}
