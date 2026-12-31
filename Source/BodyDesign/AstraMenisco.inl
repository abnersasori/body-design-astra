// Forma de la superficie para la lupa, en el sistema de coordenadas de Trozo.
// La reserva es adimensional. El menisco ayuda a reconocer qué parte es
// líquida. No expresa volumen, presión ni forma de una herida individual.
void Liquido(double nivel,double lleno){
    const double altura=M.Profundidad-nivel;
    if(altura<.00001)return;
    const double perfil=FMath::Min(FMath::Min(.027,altura*.241),Hueco(nivel)*.53);
    const double oleaje=.26+.74*M.Aspirador;
    const double fase=Tiempo*3.58;
    auto punto=[&](double i,double j){
        const double k=2.*i-1.;
        const double d=Interp(nivel,M.Profundidad,j);
        const double seno=S(pi*i);
        const double subida=perfil*(.54*Cuad(k)-.174+.10*S(8.*i+fase)*oleaje);
        const double alza=d-subida*(1.-j);
        const double x=.999*Hueco(FMath::Max(0.,alza))*k;
        const double movil=.011*S(17.*i+9.*j-fase)+.02*C(3.*i-11.*j-fase);
        const double y=.006+perfil*(.31+.79*seno)*(1.-.55*j)+perfil*movil;
        return V(x,y,Super(.0,.0)-alza+CambioZ(x,alza));
    };
    // Se conserva una pequeña cresta húmeda en contacto con las paredes.
    Superficie(42,39,false,[&](double i,double j,FColor& c){
        const double k=2.*i-1.;
        const double chispa=.064*C(4.*j+fase)*oleaje+.15*j;
        const double banda=Exp(-Cuad((i-.13-chispa)/.048)-Cuad((j-.26)/.28));
        const double borde=Exp(-Cuad((i-.89)/.037)-Cuad((j-.24)/.33));
        const double hilo=Exp(-Cuad((i-.363)/.29)-Cuad(j/.024));
        const double relieve=1.+.06*S(29.*i+18.*j-fase)+.033*C(9.*i-32.*j-fase);
        c=Mezcla(Mat(0xC41228,221),Mat(0x550D19,221),.05+.67*j+.27*Cuad(k));
        c=Luz(c,relieve);
        c=Mezcla(c,Mat(0xFFC6A7,221),.59*banda+.24*borde+.67*hilo);
        return punto(i,j);
    });
    Superficie(42,23,true,[&](double i,double j,FColor& c){
        const V b=punto(i,0.);
        const double y=Interp(b.Y,-.303,j);
        c=Luz(Mat(0xAE1526,221),.79+.28*C(4.*i+3.*j)+.18*C(11.*j+6.*i+fase*.6));
        c=Mezcla(c,Mat(0xFFCBBC,221),.7*Exp(-Cuad((i-.64)/.19)-Cuad((j-.08)/.046)));
        return V(b.X,y,b.Z+.05*perfil*S(11.*j+fase)*S(4.*i)*j);
    });
}
void Mecha(int rama,V inicio,double radio,double nivel,double d,double q){
    const double f=Recorta(q/(rama?.78:.22));
    const double r=radio*FMath::Pow(f,.28);
    if(r<.0005)return;
    // El hilo parte del extremo abierto. Cuando queda sumergido se limita
    // al entorno de la descarga. La red vecina mantiene su continuidad.
    const bool sumergido=nivel<d;
    const double dz=sumergido?FMath::Min(.030,d-nivel):d-nivel;
    V fin=V(sumergido?.63*inicio.X:.19*inicio.X,.019,inicio.Z+dz);
    if(nivel>d)fin.Z=Super(0.,0.)-nivel+CambioZ(.0,nivel)-.003;
    const double a=Tiempo*(rama?2.3:1.79);
    auto ribete=[&](double k){
        V centro=FMath::Lerp(inicio,fin,k);
        centro.X-=.61*r*S(pi*k);
        centro.Y+=.64*r*S(pi*k);
        return centro;
    };
    TArray<V> hilo;
    for(int j=0;j<=16;++j)hilo.Add(ribete(j/16.));
    Tubo(hilo,r*.73,0xAC1425,9);
    for(int j=0;j<3;++j){
        const double k=Frac(a*.45+j/3.);
        const double tam=1.-Cuad(1.-2.*k);
        const V pos=ribete(k);
        Grano(pos,V(.67+.29*tam,.62+.12*tam,1.39)*r,0xBF1725,0.,10);
        if(j==0)Grano(pos+V(-.27,.72,.2)*r,V(.092,.039,.21)*r,0xFBAB9F,0.,8);
    }
}

