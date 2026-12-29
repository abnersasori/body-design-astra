// Esta pista vincula el instante mecánico, el encuadre y la frase.
// Las cinco fases se leen del mismo modelo discreto al milisegundo que utiliza la gráfica.
// Sin las claves se conserva el reloj de la demostración manual.
static double TiempoClase(int tema,double f,double t){
    constexpr Instante ciclo[]={{0.,.563},{1.5,.91},{3.,1.71},{4.,2.40},{5.,3.199},{5.8,3.27},{6.23,3.395},{7.05,3.592},{8.3,3.793},{9.5,4.18},{11.,4.41},{12.,4.538}};
    // La presión se invierte antes de que las hojas se separen. La segunda pasada
    // permite observar con detenimiento la fuerza local y el aumento de volumen.
    constexpr Instante mitral[]={{0.,.538},{1.18,.564},{1.89,.582},{2.52,.709},{3.52,1.328},{4.62,1.358},{5.92,1.372},{6.19,1.373},{6.77,1.375},{7.35,1.396},{8.06,1.54},{8.93,1.64},{9.25,1.685},{10.,2.165},{10.8,2.278},{11.68,2.401},{12.,2.445}};
    constexpr Instante atrio[]={{0.,.045},{1.55,.076},{2.79,.116},{3.46,.14},{3.9,.163},{4.22,.845},{4.74,.883},{5.89,.971},{6.49,1.09},{7.,1.373},{8.2,1.623},{9.,1.714},{10.1,1.763},{11.,1.772}};
    constexpr Instante presion[]={{0.,.172},{.53,.174},{1.,.184},{2.69,.201},{3.9,.228},{5.51,.235},{7.,.238},{9.,.247},{11.,.257}};
    constexpr Instante salida[]={{0.,.257},{1.23,.261},{1.82,.266},{2.52,.283},{3.75,.317},{4.38,.335},{5.,.344},{6.7,.436},{8.,.442},{9.28,.447},{10.58,.452},{11.,.454}};
    constexpr Instante baja[]={{0.,.454},{1.,.463},{2.8,.519},{4.5,.539},{5.7,.555},{7.96,.565},{9.79,.571},{10.48,.573},{11.,.585}};
    constexpr Instante sinusal[]={{0.,.748},{.9,.796},{1.59,.823},{2.,.841},{2.93,.854},{3.91,.964},{4.92,1.078},{5.96,1.272},{6.97,1.534},{7.58,1.59},{7.99,1.613},{8.92,2.38},{9.23,2.415},{9.84,2.479},{10.33,2.492},{11.,2.501}};
    constexpr Instante relevo[]={{0.,.101},{1.,.112},{2.9,.129},{3.93,.149},{4.7,.164},{5.28,.174},{5.96,.19},{6.67,.206},{7.52,.219},{8.85,.233},{9.44,.293},{10.14,.416},{11.,.521}};
    switch(tema){
        case 16:return Curva(f,ciclo);
        case 17:return Curva(f,mitral);
        case 18:return Curva(f,atrio);
        case 19:return Curva(f,presion);
        case 20:return Curva(f,salida);
        case 21:return Curva(f,baja);
        case 24:return Curva(f,sinusal);
        case 25:return Curva(f,relevo);
        default:return t*.155;
    }
}
static Cam Lectura(int tema,double f,int& plano){
    const Cam total=Corazon(1);
    const Cam izq={Lat::Posicion(2.36,.12,.06),11.13,-133.,25.};
    const Cam entrada={Lat::Posicion(2.75,1.31,.23),7.82,-131.,26.};
    const Cam fuerza={Lat::Posicion(2.56,.83,.16),4.19,-133.,31.};
    const Cam ves={Lat::Posicion(2.47,-1.74,.71),8.77,-131.,26.};
    const Cam aorta={Lat::Posicion(1.32,2.6,1.36),13.3,-133.,27.};
    const Cam nodo={Lat::Posicion(-2.42,4.94,.57),7.65,-128.,23.};
    const Cam av={Lat::Posicion(-.57,1.13,.08),8.72,-127.,28.};
    const Cam his={Lat::Posicion(.27,-.46,.83),7.45,-130.,27.};
    const Cam red={Lat::Posicion(.67,-3.34,1.29),9.26,-131.,22.};
    const auto s=[f](double a,double b){return FMath::SmoothStep(a,b,f);};
    switch(tema){
    case 16:
        return Viajar(Viajar(Corazon(11),total,s(.48,1.68)),izq,s(10.01,11.56));
    case 17:{
        Cam q=Viajar(izq,entrada,s(.05,1.26));
        q=Viajar(q,fuerza,s(2.2,3.97));
        q=Viajar(q,entrada,s(6.88,7.84));
        return Viajar(q,izq,s(7.88,8.88));}
    case 18:{
        Cam q=Viajar(izq,entrada,s(.44,1.46));
        q=Viajar(q,izq,s(2.31,3.69));
        return Viajar(q,entrada,s(8.97,10.67));}
    case 19:{
        Cam q=Viajar(entrada,aorta,s(.87,2.28));
        q=Viajar(q,izq,s(3.36,4.54));
        q=Viajar(q,ves,s(6.08,7.24));
        return Viajar(q,aorta,s(9.42,10.94));}
    case 20:
        // Corte directo desde la raíz hasta la vista axial. Atravesar la pared
        // de la aorta durante un giro ocultaría las tres cúspides.
        if((f>=.94&&f<4.08)||f>=9.71){plano=7;return Corazon(7);}
        if(f<.94)return aorta;
        return Viajar(ves,izq,s(7.92,9.52));
    case 21:
        if(f<.9){plano=7;return Corazon(7);}
        return Viajar(Viajar(izq,entrada,s(3.27,4.52)),izq,s(5.18,6.03));
    case 22:return Viajar(izq,aorta,s(.88,2.23));
    case 23:{
        Cam q=Viajar(aorta,total,s(.33,1.69));
        q=Viajar(q,izq,s(7.45,8.89));
        return Viajar(q,Corazon(9),s(11.91,13.51));}
    case 24:{
        Cam q=Viajar(Corazon(9),nodo,s(.12,1.24));
        q=Viajar(q,Corazon(9),s(8.52,9.48));
        return Viajar(q,av,s(9.6,10.91));}
    case 25:{
        Cam q=Viajar(av,his,s(3.68,4.75));
        q=Viajar(q,red,s(4.97,6.17));
        q=Viajar(q,Corazon(13),s(7.98,8.74));
        return q;}
    default:return total;
    }
}

