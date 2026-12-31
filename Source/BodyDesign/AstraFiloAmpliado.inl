// Perfil del borde fino en un plano que cruza la trayectoria. El frente del
// metal comparte profundidad con el límite de la apertura visible en el tejido.
// Se exagera el bisel para leerlo. No reproduce medidas de un instrumental.
inline void Filo(AstraCortePiel::Trozo& c,const Momento& m,bool panel){
    if(m.N<11||m.N>14)return;
    const double emerge=m.N==11?1.-Suave(.533,.995,m.U):0.;
    const double salida=m.N==14?Suave(.48,.72,m.U):0.;
    if(emerge>=.9999||salida>=.9999)return;
    const double d=c.M.Profundidad,limite=.71,ancho=(.032+.018*Suave(.0,.329,d));
    const double raiz=c.Super(0.,0.)-d+.36*emerge;
    const double z=raiz+(d+.413)*salida;
    // La geometría se retira por el plano posterior al pasar el filo. No se
    // borran vasos que quedan fuera de la profundidad alcanzada.
    for(int lado:{-1,1}){
        c.Superficie(12,32,lado<0,[&](double i,double j,FColor& color){
            const double y=j*limite,px=(.0009+ancho*Suave(.0,.41,y))*lado;
            const double borde=Suave(.071,.075,y);
            const double tono=.85+.15*FMath::Sin(7.*y+2.*i)+.23*FMath::Cos(9.*y-4.*i)+.04*FMath::Sin(122.*y+5.*i);
            color=AstraCortePiel::Luz(AstraCortePiel::Mezcla(AstraCortePiel::Mat(0xEDF9FF,255),AstraCortePiel::Mat(0x87A3B5,255),borde),tono);
            return V(px,.009-.071*i,z+y+.024*i*i);
        });
    }
    c.Superficie(10,42,false,[&](double i,double j,FColor& color){
        const double y=j*limite,px=(.0009+ancho*Suave(.0,.41,y))*(i*2.-1.);
        const double l=.72+.31*FMath::Sin(i*6.+y)+.14*FMath::Cos(i*2.-14.*y)+.23*Suave(.0,.17,i);
        color=AstraCortePiel::Luz(AstraCortePiel::Mat(0xB8D3DB,255),l);
        return V(px,.009+.00018*FMath::Sin(y*234.),z+y);
    });
    if(!panel&&m.N<=13&&emerge<.19){
        const double a=FMath::Max(.058,.038+d);
        c.Marca(V(.0,.010,z+a),TEXT("Filo"),1,.044,0xD5EFF7);
    }
}
