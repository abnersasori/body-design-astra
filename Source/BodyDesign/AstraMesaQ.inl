namespace AstraQuirofano {
constexpr uint32 Blanco=0xC6D3D9,Metal=0x93A4AE,Sombra=0x263944,GrisAzul=0x5B727F,Turquesa=0x45C7BE;
static const V Torre(43.,-47.,65.),Ins(43.,-41.,39.),Botella(76.,-54.,-30.),Vent(-44.,-62.,62.);
static const V Salida=Ins+V(13.,6.9,-2.85),Entrada=Ins+V(16.2,-4.,-.08);
static const V BocaSuministro=Botella+V(-4.36,.6,52.5);
static const V BrazoInspirar=Vent+V(8.,8.,-14.65),BrazoEspirar=Vent+V(2.36,8.,-14.65);
struct ControlGas{
    double Vol=0.,Presion=0.,EntradaRel=0.,Fuga=0.,Reloj=0.;
};
// Sistema adimensional. El regulador responde al error, y el volumen integra entrada menos pérdida.
// No se infieren ajustes ni presiones intraabdominales de las mediciones de vía aérea de la cohorte.
static ControlGas ControlDesdeTiempo(int n,double reloj){
    const bool fuga=n==39;
    ControlGas r;r.Reloj=reloj;
    for(double k=0.;k<reloj;k+=.025){
        const double delta=FMath::Min(.025,reloj-k);
        const double salida=n==69&&k>6.?1.82:0.;
        const double escapa=fuga?.85*S(k,5.,5.6):0.;
        r.Fuga=(escapa+salida)*std::sqrt(r.Presion);
        const double pedido=salida>0.?0.:FMath::Clamp(3.7*(1.-r.Presion),0.,1.);
        r.EntradaRel+=(pedido-r.EntradaRel)*(1.-std::exp(-delta/.12));
        r.Vol=FMath::Clamp(r.Vol+.47*delta*(r.EntradaRel-r.Fuga),0.,1.);
        r.Presion=.33*r.Vol+.67*r.Vol*r.Vol;
    }
    return r;
}
static ControlGas Control(int n,double u){
    double reloj=n<34?0.:6.;
    if(n==34)reloj=.16*S(u,.55,1.);
    if(n==35)reloj=.16+3.19*S(u,.032,.659);
    if(n==37)reloj=.42+.81*S(u,.06,.85);
    if(n==38)reloj=3.35*S(u,.081,.818);
    if(n==59)reloj=5.8*S(u,.04,.88);
    if(n==39)reloj=4.9+1.35*S(u,.084,.647)*(1.-S(u,.73,.938));
    if(n==47||n==54||n==55||n==56||n==57||n==58||n<34||n>=70)reloj=0.;
    if(n==48)reloj=5.6*S(u,.18,.76);
    if(n==69)reloj=6.+3.31*S(u,.23,.961);
    if(n>=79)reloj=5.8;
    return ControlDesdeTiempo(n,reloj);
}
static double Nivel(double x,double y,double vol){
    const double aa=(x/18.)*(x/18.)+((y+3.)/23.)*((y+3.)/23.);
    const double ombligo=G(x/.66)*G((y-3.75)/1.02);
    return 26.88-6.72*aa+5.68*vol*FMath::Clamp(1.-.57*aa,0.,1.)-.63*ombligo+.12*G(x/.87)*G((y-3.87)/1.41);
}
static V PielP(double x,double y,double vol,double z=0.){return V(x,y,Nivel(x,y,vol)+z);}
static V Puerto(double vol){return PielP(0.,0.,vol);}
static V CentroConexion(double vol){return Puerto(vol)+V(4.87,0.,2.88);}
static Puntos LineaGas(double vol){
    const V fin=CentroConexion(vol);
    auto tubo=Cable(Salida,Salida+V(1.4,23.,-1.1),V(45.,-4.,15.55),V(31.,-8.,17.53+vol),22);
    auto tubo2=Cable(tubo.Last(),V(23.,-12.,18.6+2.*vol),fin+V(13.58,.17,.0),fin,26);
    tubo2.RemoveAt(0);tubo.Append(tubo2);return tubo;
}
static Puntos MangueraSuministro(){
    return Curva({BocaSuministro,BocaSuministro+V(-4.33,1.4,.07),Botella+V(-9.64,2.1,45.),V(60.61,-47.,17.8),V(62.8,-45.,36.9),Entrada},9);
}
static double Pliegue(double x,double y){
    return .66*std::sin(.286*x+.338*y+.9*std::cos(.4*x))+.33*std::sin(.817*x-.48*y+2.3*std::cos(.217*y))+.21*std::sin(1.67*x+.63*y);
}
static void TelaMesa(D& e,double vol,bool cerca){
    auto& g=e.Piel[0];
    const int ang=cerca?136:96;
    // Desde la abertura el paño salva el contorno del tronco, apoya en la mesa y cae por los bordes.
    auto punto=[&](double u,double v){
        const double a=Tau*u,c=std::cos(a),s=std::sin(a);
        const double dx=c*15.12,dy=s*19.8;
        const double maxx=30.7/(FMath::Abs(dx)+.001);
        const double maxy=(s>0.?107.:34.8)/(FMath::Abs(dy)+.001);
        const double maxv=FMath::Min(maxx,maxy);
        const double d=1.+(maxv-1.)*(v*.51+.49*v*v);
        const double x=dx*d,y=dy*d-3.51,ax=FMath::Abs(x);
        const double rf=G((y+22.)/21.);
        const double h=26.22-11.7*S(y,12.,50.)-5.65*S(y,58.,99.)+1.41*rf-15.16*S(ax,12.61+3.*rf,30.8);
        const double adherencia=S(d,1.,1.43);
        const double z0=Nivel(dx,dy-3.51,vol);
        const double z=L(z0,h,adherencia)+.28+3.1*vol*adherencia*G(y/22.)+Pliegue(x,y)*(.22+.93*S(d,1.,1.86))+.73*G((d-1.06)/.05);
        return V(x,y,z);
    };
    const FColor color=C(0x19727D);
    Tela(g,ang,cerca?48:34,punto,[&](double u,double v,V p){
        const double b=.87+.09*std::sin(p.X*.72)+.043*std::sin(p.Y*1.43)-.34*G(v/.035)+.049*Pliegue(p.X,p.Y);
        return Ton(color,b);
    },true);
    if(!cerca){
        Tela(g,ang,16,[&](double u,double v){
            V p=punto(u,1.);
            const double b=1.42*std::sin(48.*u*Tau+2.21*v)+.67*std::sin(17.*u*Tau);
            p.Z=L(p.Z,-32.+b*1.91,v);
            p+=V(std::cos(Tau*u),std::sin(Tau*u),0.)*((b+3.61)*std::sin(1.9*v));
            return p;
        },[&](double u,double v,V p){return Ton(color,.83-.37*v+.17*std::sin(Tau*48.*u));},true);
    }
    Puntos costura;
    for(int i=0;i<=ang;i++)costura.Add(punto(double(i)/ang,0.)+.075*Z);
    e.Tubo(costura,.163,0x62AFAD,7);
    for(int i=0;i<=3;i++){
        const V medio=punto(.02+.25*i,.04);
        e.Tubo({medio-.055*Z,medio+.064*Z},.16,0xB3D2C9);
    }
}
static void PielSana(D& e,double vol,double inicio=.001,bool detalle=false){
    auto& g=e.Piel[0];const int sx=detalle?152:92;
    const FColor tono=C(0xCB8B69),yodo=C(0xB56B3C);
    Tela(g,sx,detalle?56:32,[&](double u,double v){
        const double an=u*Tau,d=L(inicio,1.028,v);
        return PielP(15.12*d*std::cos(an),19.8*d*std::sin(an)-3.51,vol);
    },[&](double u,double v,V p){
        const double w=G(p.X/.85)*G((p.Y-3.71)/.68);
        const auto c=Mez(tono,yodo,.25+.28*G(p.X/11.)*G(p.Y/12.));
        return Ton(c,(1.-.60*w-.28*S(v,.95,1.))*(.96+.032*std::sin(3.26*p.X+.72*p.Y)+.034*std::cos(1.81*p.Y+.42*p.X)));
    },true);
    if(inicio<.5)e.Bola(PielP(.0,3.68,vol,-.054),V(.23,.37,.076),0x9B5036,FRotator::ZeroRotator,14);
}
static void FondoSala(D& e){
    // Cerramiento, juntas e iluminación de sala. Material frío para separar el plano operatorio.
    auto& g=e.Piel[0];
    e.Caja(V(0.,0.,-89.),V(410.,410.,1.51),0x567076);
    const int inicio=g.C.Num();
    e.Caja(V(0.,-159.,21.),V(347.,3.,199.),0x36505D);
    for(int i=-4;i<=4;i++){
        const double x=i*62.;
        e.Caja(V(x,-155.45,30.),V(30.63,.59,116.09),i%2?0x365962:0x395861);
        e.Caja(V(x,-154.74,67.),V(30.82,.18,1.26),0x3A626B);
    }
    e.Caja(V(0.,-153.6,117.),V(341.,2.,2.8),0x7DA3AC);
    for(int s:{-1,1}){
        e.Caja(V(175.*s,0.,23.),V(3.,158.,145.),0x334D55);
        for(int i=0;i<3;++i){
            e.Caja(V(s*171.,i*73.-101.,39.),V(.51,33.,88.),0x44606B);
        }
        for(int j=-1;j<=0;++j){
            const V p(s*104.,-144.,52.6+j*43.);
            e.Caja(p,V(24.,10.,21.),0x253F4B);
            e.Caja(p+Y*9.89,V(23.2,.45,20.5),0x436171);
            e.Caja(p+Y*10.32+X*16.2,V(1.03,.57,4.31),0xB4CDCF);
        }
    }
    for(int j=inicio;j<g.C.Num();j++)g.C[j].A=223;
    // Soporte bajo la mesa.
    Bisel(e,V(0.,21.,-7.4),V(30.45,90.7,3.06),1.52,0x97A9AD);
    Bisel(e,V(0.,21.,-2.1),V(29.42,90.55,2.83),1.66,0x30515F);
    Bisel(e,V(0.,18.,-38.1),V(13.6,20.,30.),2.,0x97B0B5);
    Bisel(e,V(0.,18.,-75.7),V(27.,45.,6.),1.96,0x527685);
    for(int s:{-1,1})Eje(e,V(30.5*s,-61.,-6.69),V(30.5*s,93.,-6.69),1.06,0xD2DCD9,12);
}
static void Cabeza(D& e,bool detalle){
    const int ini=e.Piel[0].V.Num();
    Contorno(e,true,true,false);
    Bisel(e,V(0.,-50.,-.2),V(13.,15.42,2.04),1.91,0xD6DFDC);
    // Gorro y paño superior. Fuera del recorte educativo el cuerpo permanece cubierto.
    e.Bola(V(0.,-58.,10.21),V(8.62,7.62,10.83),0x4992A1,FRotator::ZeroRotator,24);
    e.Bola(V(0.,-39.9,10.7),V(9.7,5.1,8.52),0x498998,FRotator::ZeroRotator,20);
    for(int lado:{-1,1}){
        const double x=lado*3.23;
        Bisel(e,V(x,-49.84,19.91),V(2.89,1.25,.33),.29,0xB7CAC7);
        e.Tubo(Cable(V(lado*5.1,-47.4,19.93),V(lado*8.84,-45.2,18.53),V(lado*7.47,-45.85,10.8),V(lado*6.78,-48.1,10.71)),.083,0xCADAD9,6);
    }
    if(detalle){
        for(int i=ini;i<e.Piel[0].C.Num();i++)e.Piel[0].C[i].A=224;
    }
}
static void Paquete(D& e,V p,double a){
    const int ini=e.Piel[0].V.Num();
    for(int i=0;i<3;i++){
        Bisel(e,V(.066*i,-.36*i,.33*i),V(2.97,2.35,.146),.128,0xD2DFDA);
        for(int j=0;j<13;j++)e.Tubo({V(-2.8+j*.44,-2.23-.36*i,.33*i+.151),V(-2.76+j*.44,2.21-.36*i,.33*i+.151)},.012,0x9CB3AE,4);
    }
    Giro(e.Piel[0],ini,Base(p,V(std::cos(a),std::sin(a),0.)));
}
}

