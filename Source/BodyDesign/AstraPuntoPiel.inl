// Se representa la punta y el cuerpo de la cánula también a escala de campo.
// Esquema comparativo. El volumen visible y la salida son dos variables distintas.
static void Apoyo(FAstraDibujo& e,M& g,const FEstado& s,const Seguimiento& op){
    const V a=Gota(s);
    if(op.Punta>.001){
        const double k=Sat(op.Punta);
        // Los extremos libres continúan fuera del límite del campo y nunca
        // nacen en la herida. La punta se retira hacia la zona de entrada.
        const V boca=a+V(-.29,.28,.08)+V(-16.,4.0,6.)*Cuad(1.-k);
        const V d=V(-.69,.37,.616).GetSafeNormal();
        const V eje=(d^V(0.,1.,0.)).GetSafeNormal();
        Perfil(g,35,26,eje,1.,true,[&](double t)->FTramo{
            const double radio=.166+.012*S(.0,.03,t)+.189*S(.37,.435,t);
            return {boca+d*24.*t,radio,radio,C(t<.405?0xA4C2CA:0x5795A6)};
        });
        e.Bola(boca-d*.035,V(.138,.126,.135),0x264A53,FRotator::ZeroRotator,14);
    }
    if(op.Contacto>.002){
        const double k=Sat(op.Contacto);
        const V centro=a+V(1.11,.209-.039*k,.43)+V(15.,4.1,1.45)*Cuad(1.-k);
        const V frente=V(.937,.0,.35).GetSafeNormal();
        const V largo=V(-frente.Z,0.,frente.X);
        auto tela=[&](double x,double z){
            const double l=.232+.08*FMath::Cos(3.2*z+x*.7)+.066*FMath::Cos(3.*x-2.4*z);
            return centro+frente*x+largo*z+V(.0,l-.158*k*Bulto(x+1.),.0);
        };
        for(int i=0;i<3;i++){
            Pano(g,37,33,-1,[&](double u,double v)->FPunto{
                const double x=L(-1.65,1.62,u),z=L(-1.31,1.31,v);
                const double arruga=.029*FMath::Sin(87.*x+.11*z)+.024*FMath::Cos(76.*z);
                const double mancha=Bulto(1.92*(x+.967))*Bulto(1.34*(z+.119));
                return {tela(x,z)+V(0.,.06*i+arruga,0.),Luz(Mez(C(0xECEEE7),C(0xB64641),k*.84*mancha),.97+arruga)};
            });
        }
        for(int i=0;i<9;i++){
            TArray<V> hebra;
            for(int j=0;j<=24;j++)hebra.Add(tela(L(-1.65,1.62,j/24.),-1.31+.322*i)+V(0.,.151,0.));
            e.Tubo(hebra,.014,0xDAE1DB,6);
        }
        const V junta=tela(.88,.21)+V(0.,.134,0.);
        for(int signo:{-1,1}){
            const V d=V(.87,.38,-.18);
            Barra(g,junta+V(0.,.0,.173*signo),junta+12.*d+V(0.,0.,.633*signo),largo,.095,.073,0xB0C0C8);
        }
    }
}
