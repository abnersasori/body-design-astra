// Campo y eco epicárdica. El plano pasa por el eje de 1081 en la unión
// del ejemplo, sin asignar coordenadas del paciente publicado a este atlas.
int FAstraCampo45::SerieInstrumental()const{
    if(!Datos||!Datos->Actas.IsValidIndex(Indice)||Visita||Angio)return 0;
    const auto& f=Datos->Actas[Indice];
    if(f.Estacion!=Vista||!f.Id.StartsWith(TEXT("ex")))return 0;
    const int n=FCString::Atoi(*f.Id.Mid(2));
    return n>=1&&n<=4?n:0;
}
namespace A45 {
struct MarcoEco {
    V p,n,e,u;
    explicit MarcoEco(double t,double giro){
        auto sobre=[&](double f){return AstraInjerto::PuntoDA(t,f,0.);};
        p=sobre(7.2);
        const V longitudinal=Unit(sobre(7.32)-sobre(7.08));
        V delante=Unit(V(.255,.963,.083));
        n=Unit(delante-longitudinal*(longitudinal|delante));
        e=Unit(longitudinal*Cos(giro)+(n^longitudinal)*Onda(giro));
        u=Unit(n^e);
    }
    V En(double s,double x,double z)const{return p+e*s+u*x+n*z;}
};
// Transductor ilustrativo y apoyo calados alrededor del trayecto.
// La altura de los extremos del apoyo se calcula en la superficie del modelo.
static void Transductor(E& escena,const MarcoEco& m){
    auto& g=escena.Piel[0];
    Superficie45 apoyo;
    apoyo.Construir(g,m.p,m.n,5.64,5.64,156);
    const FColor blanco(0,0,0,168),cobre(255,0,0,168),verde(0,231,0,168),oscuro(190,48,125,154);
    auto h=[&](double w,double s){
        const V local=m.En(s,w,0.)-m.p;
        return FMath::Clamp(apoyo.Altura(local|apoyo.X,local|apoyo.Z,.13),-.63,1.16);
    };
    double base=.36;
    for(int i=-7;i<=7;++i)for(int j:{-1,1}){
        base=FMath::Max(base,h(j*1.05,i*.137)+.098);
        base=FMath::Max(base,h(j*.17,i*.138)+.109);
    }
    for(int lado:{-1,1}){
        // Dos pies, sin rellenar el espacio que ocupa el injerto.
        Lamina(g,32,52,[&](double a,double b){
            const double s=(b-.5)*2.51;
            double bord=.04+.96*FMath::Sqrt(Sat(1.-Cua(FMath::Max(0.,FMath::Abs(s)-.97)/.29)));
            const double w=lado*(1.06+.30*Cos(a*UE_TWO_PI)*bord);
            const double arriba=base+.12;
            const double suelo=FMath::Min(base-.008,h(w,s)-.018);
            double z=FMath::Lerp(suelo,arriba,.5+.5*Onda(a*UE_TWO_PI)*bord);
            return Nodo45(m.En(s,w,z),verde);
        },true);
    }
    auto anillo=[&](double A0,double B0,double altura,double g1,double g2,FColor c){
        Lamina(g,86,14,[&](double a,double b){
            double d=Cos(b*UE_TWO_PI);
            return Nodo45(m.En(Cos(a*UE_TWO_PI)*(A0+g1*d),Onda(a*UE_TWO_PI)*(B0+g1*d),base+altura+g2*Onda(b*UE_TWO_PI)),c);
        },true);
    };
    anillo(1.29,1.05,.102,.176,.097,verde);
    anillo(1.19,.91,.24,.201,.123,cobre);
    auto funda=[&](double s,double w,double z,double largo,double ancho,double altura,double r,FColor c){
        // Sección superelíptica, esquinas redondeadas y tapas.
        auto potencia=[](double val,double pot){return FMath::Sign(val)*FMath::Pow(FMath::Abs(val),pot);};
        Lamina(g,60,30,[&](double a,double b){
            const double ang=(b-.5)*UE_PI;
            const double radio=potencia(Cos(ang),r);
            return Nodo45(m.En(s+largo*potencia(Cos(a*UE_TWO_PI),r)*radio,
                               w+ancho*potencia(Onda(a*UE_TWO_PI),r)*radio,
                               base+z+altura*potencia(Onda(ang),r)),c);
        },true);
    };
    funda(0.,0.,.055,1.02,.355,.117,.4,oscuro);
    funda(0.,0.,.358,1.11,.39,.284,.51,blanco);
    funda(0.,0.,.203,1.13,.407,.057,.39,verde);
    funda(-.14,0.,.568,.765,.33,.341,.68,blanco);
    funda(-.055,-.343,.556,.342,.038,.07,.61,cobre);
    // Conexión oblicua del cabezal al cable. Su origen comparte el mismo marco.
    auto cable=[&](double q){return m.En(-.43-2.5*q-.7*q*q,.04+.72*q*q,.623+1.79*q+.5*q*q);};
    Filamento(g,64,28,[&](double q){
        return Trama45(cable(q),.212-.054*Rampa(.02,.31,q)-.073*Rampa(.342,.416,q),q>.37?oscuro:blanco);
    },m.u);
    for(double k:{.163,.315,.355,.392,.42,.445})Filamento(g,5,26,[&](double q){
        return Trama45(cable(k+.013*q),.225-.054*Rampa(.02,.31,k)-.073*Rampa(.342,.416,k),k<.18?verde:oscuro);
    },m.u);
    escena.Rotulos.Reset();
    escena.Rotulo(m.En(-.35,0.,base+.90),TEXT("Transductor"),1,.45,agua);
    escena.Rotulo(m.En(.82,-.636,base+.32),TEXT("Soporte"),-1,-.27,ambar);
}
static void CampoEco(C& c,E& e,V& centro,double& alto,double& giro,double& eleva){
    const int paso=c.SerieInstrumental();
    if(paso<=0||paso>3)return;
    const MarcoEco m(c.Reloj,c.GiroEco*UE_HALF_PI);
    centro=m.En(0.,0.,paso==1?.29:.09);
    alto=paso==1?5.99:4.72;giro=-134.;eleva=22.;
    if(paso==1)Transductor(e,m);
    else{
        e.Rotulos.Reset();
        double radio=0.;
        const auto alta=AstraInjerto::RecorridoMamaria(AstraCircuitoPuente::Contraccion(c.Reloj),0.,.945,radio);
        e.Rotulo(alta,TEXT("LIMA  ·  Injerto"),-1,.53,ambar);
        e.Rotulo(AstraInjerto::PuntoDA(c.Reloj,8.2),TEXT("LAD  ·  Coronaria"),1,-.37,agua);
    }
}
}
