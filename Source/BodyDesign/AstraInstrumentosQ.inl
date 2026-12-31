// Insuflación. El CO₂ del circuito abdominal tiene su propio suministro.
// La curva y las barras son relativas. Ninguna es la presión de la vía aérea.
namespace AstraQuirofano {
static V Pantalla(int lado,double h){return Ins+V(-3.1+lado*7.48,7.23,h);}
static void Estante(D& e){
    // Chasis, columna para el monitor, protectores y ruedas.
    const V base(46.,-49.,-76.9);
    Bisel(e,base,V(24.,16.87,1.81),1.54,0x697E89);
    Bisel(e,base+Z*3.1,V(22.,14.,1.82),1.51,0xB5C4CA);
    for(int l:{-1,1}){
        V v(43.+l*17.45,-56.,-72.1);
        Bisel(e,v+Z*53.,V(1.76,2.94,53.7),1.25,0x869DA5);
        e.Caja(v+Y*2.83+Z*51.,V(.72,.27,50.),Sombra);
        for(int a:{-1,1}){
            const V r=base+V(18.*l,12.56*a,-7.09);
            Eje(e,r+Z*1.66,r+Z*7.,1.65,Metal,10);
            Eje(e,r-1.27*X,r+1.27*X,3.37,Sombra,16);
            Eje(e,r+X*1.27*l,r+X*1.43*l,2.45,Metal,16);
        }
    }
    for(int i=0;i<3;i++){
        const V v(43.,-48.,33.-i*23.);
        Bisel(e,v,V(19.,15.32,.84),.62,0xCBD8DB);
        Bisel(e,v+V(0.,13.61,-1.11),V(17.2,.61,.71),.33,0xB7C3C8);
        if(i>0){
            // Fuente de luz y procesador de cámara.
            Bisel(e,v+Z*5.21,V(16.34,11.93,4.46),1.01,i==1?0xB6C4C6:0x435860);
            Bisel(e,v+V(0.,12.,5.38),V(15.8,.47,3.66),.43,0x203640);
            for(int j=-4;j<6;j++)Eje(e,v+V(j*1.77,12.31,4.25),v+V(j*1.77,12.72,4.25),.44,j%3?Metal:Turquesa,9);
            for(int j:{-1,1}){
                const V r=v+V(12.9*j,12.4,5.51);
                Eje(e,r,r+Y*.73,2.28,Metal,20);
                Eje(e,r+Y*.68,r+Y*1.12,1.54,Sombra,18);
                Aro3(e,r+Y*1.11,Y,1.15,.101,Turquesa,20);
            }
        }
    }
    for(int l:{-1,1}){
        const double x=43.+l*18.57;
        e.Tubo(Curva({V(x,-52.,27.5),V(x,-37.,27.5),V(x,-29.,27.1),V(x,-28.,23.1),V(x,-29.,20.3),V(x,-40.,20.3)},4),.77,0x879FA6,9);
    }
    Eje(e,V(43.,-56.,32.8),V(43.,-56.,68.),2.31,Metal,16);
    Eje(e,V(43.,-56.,65.),Torre,3.27,GrisAzul,16);
    Bisel(e,Torre,V(23.94,2.22,14.47),1.38,GrisAzul);
    Bisel(e,Torre+Y*2.07,V(23.76,.65,14.17),.54,0x0B1920);
    Bisel(e,Torre+Y*2.66,V(22.69,.22,12.87),.205,0x031016);
    e.Caja(Torre+V(20.,2.77,-13.42),V(.52,.08,.095),Turquesa);
    e.Tubo(Curva({Torre-Y*1.26,Torre+V(6.,-5.,-5.),V(51.,-54.,40.),V(52.,-61.,26.),V(51.,-61.,15.)}),.41,Sombra,10);
}
static void FuenteCO2(D& e,Toma& q,bool letras){
    const Base c(Botella,Z);
    Torneado(e,c,{{-51.,.0},{-51.,7.14},{-49.4,8.47},{-46.,8.84},{37.7,8.84},{41.4,8.46},{43.5,7.27},{45.62,5.31},{46.24,3.58},{46.52,.0}},0x627E8B,36);
    Barril(e,c(-48.),c(-43.6),9.1,Sombra);
    Barril(e,c(13.8),c(30.75),8.90,0xE0E0D6);
    Barril(e,c(26.71),c(30.94),8.93,0x2B6976);
    for(double h:{4.8,34.3}){
        Barril(e,c(h),c(h+2.47),9.08,Sombra);
        Bisel(e,c(h+1.17)-X*11.15,V(6.23,1.82,1.),.56,GrisAzul);
    }
    Barril(e,c(46.41),c(55.71),2.2,0xAD8852);
    Barril(e,c(55.63),c(57.03),.86,0xAFB7B9);
    Aro3(e,c(57.1),Z,3.2,.53,0x42616D,24,8);
    for(double f:{0.,.333,.667})Eje(e,c(57.1),c(57.1)+3.16*(X*std::cos(Tau*f)+Y*std::sin(Tau*f)),.39,0x72909D);
    const V v=Botella+V(.0,.55,52.5);
    Barril(e,v,BocaSuministro,1.41,0xBEA371);
    Barril(e,BocaSuministro+X*.35,BocaSuministro-X*.64,.92,0xBAC9CC);
    const V r=v+V(2.12,3.53,1.51);Eje(e,v,r,1.26,0xA39178);
    Barril(e,r,r+1.67*Y,3.3,0x314953,32);
    Eje(e,r+1.66*Y,r+1.76*Y,2.86,0xD6DFD9,30);
    for(int j=0;j<=24;++j){
        const double a=Tau*(.607-.727*j/24.);
        const V d=X*std::cos(a)+Z*std::sin(a);
        Eje(e,r+1.78*Y+d*(j%4?2.22:1.98),r+1.78*Y+d*2.59,.044,j>20?Coral:0x26363D,5);
    }
    Eje(e,r+Y*1.85,r+1.85*Y+Z*1.76-X*1.08,.104,0xBA542D,8,.043);
    if(letras)q.Texto(Botella+V(.0,9.1,20.61),TEXT("CO₂"),0x124259,23.5);
}


}

namespace AstraQuirofano {
static void EquipoCO2(D& e,Toma& q,int n,double u,double t,ControlGas r,bool enfasis){
    Bisel(e,Ins-V(0.,4.4,0.),V(16.41,10.51,5.13),1.25,0xC8D2D6);
    Bisel(e,Ins+Y*6.17,V(16.1,.81,4.94),.73,0x8199A5);
    Bisel(e,Ins+V(-3.11,6.91,0.),V(12.33,.29,4.14),.255,0x0D202E);
    for(int l:{-1,1}){
        const V p=Pantalla(l,.0);
        const double f=l>0?r.EntradaRel:r.Presion;
        const uint32 c=l>0?Verde:Oro;
        e.Caja(p+V(.0,.034,-.35),V(3.79,.035,.51),0x365166);
        for(int j=0;j<16;++j){
            const double z=FMath::Clamp(16.*f-j,0.,1.);
            if(z>.004)e.Caja(p+V(-3.77+.47*j+.215*z,.084,-.35),V(.214*z,.034,.438),c);
        }
        if(l<0)e.Caja(p+V(3.70,.085,-.35),V(.045,.039,.88),0xF5DFCC);
        else {
            // Registro inferior. El valor final lo da el mismo modelo de realimentación.
            Puntos serie;
            for(int j=0;j<48;j++){
                // Al rebobinar se retrae también la curva. Nunca conserva lecturas futuras.
                const double instante=FMath::Max(0.,r.Reloj-(47.-j)*.05);
                const double y=ControlDesdeTiempo(n,instante).EntradaRel;
                serie.Add(p+V(L(-3.71,3.77,j/47.),.14,-2.99+1.37*y));
            }
            e.Tubo(serie,.052,Turquesa,6);
        }
        if(enfasis){
            q.Texto(p+V(0.,.128,1.93),l<0?TEXT("PRESIÓN"):TEXT("CAUDAL"),c,14.4);
            if(l<0)q.Texto(p+V(.0,.116,-2.28),TEXT("Nivel relativo"),0xB2C3D6,11.6);
        }
    }
    for(int j=0;j<13;j++)e.Caja(Ins+V(-8.+1.16*j,-15.,-.64),V(.17,.19,2.17),GrisAzul);
    for(int j=0;j<2;j++){
        const V p=Ins+V(11.45+2.64*j,7.07,2.31);
        Eje(e,p,p+Y*.47,1.063,0x1C3441,24);
        Eje(e,p+Y*.45,p+Y*.69,.79,0xB6CCD2,22);
        Aro3(e,p+Y*.56,Y,.91,.126,j||r.Fuga<.06?Turquesa:Oro,24);
        const double a=(j?r.Presion:r.EntradaRel)*3.26-.58;
        Eje(e,p+Y*.7,p+Y*.7+V(.57*std::cos(a),0.,.57*std::sin(a)),.082,0x3B6373,8);
    }
    Eje(e,Entrada-.84*X,Entrada+.21*X,.944,0xB0884F);
    Eje(e,Salida-Y*.21,Salida+Y*.79,1.21,0x25424C,20);
    Eje(e,Salida+Y*.77,Salida+Y*1.79,.71,0xCDD7DD,18,.56);
    // Dos tramos del mismo suministro y el filtro instalado en serie.
    const auto atras=MangueraSuministro();auto alPuerto=LineaGas(r.Vol);
    if(n==20){
        // Antes del acceso, la manguera descansa en la barra de la torre.
        alPuerto=Curva({Salida,Salida+V(.0,4.,-.45),V(59.,-26.,27.),
                     V(61.57,-28.,24.81),V(63.14,-30.,22.7),V(62.33,-29.3,14.3)},9);
    }
    e.Tubo(atras,.411,0x295F70,12);
    const bool optica=n==23||(n>=40&&n<=44)||n==79;
    if(optica){
        Puntos principal=alPuerto;principal.SetNum(principal.Num()-9);
        e.Tubo(principal,.315,0xB5CED4,12);
    }else e.Tubo(alPuerto,.315,0xB5CED4,12);
    const V centro=En(alPuerto,.168),direccion=(En(alPuerto,.19)-En(alPuerto,.145)).GetSafeNormal();
    Torneado(e,Base(centro,direccion),{{-3.21,.318},{-3.21,.53},{-2.14,.54},{-.64,1.72},{.53,1.73},{1.96,.58},{2.84,.53},{2.84,.312}},0xA0BBC7);
    for(int j=-1;j<=1;++j)Aro3(e,centro+direccion*(j*.41),direccion,1.738,.097,j?GrisAzul:0x48BFB6);
    const V conexion=CentroConexion(r.Vol);
    if(n==20){
        const V tapa=alPuerto.Last();
        Barril(e,tapa+.1*Z,tapa-1.25*Z,.59,0x8FB1B6,16);
    }else if(!optica){
        Barril(e,conexion-X*.11,conexion+X*1.02,.466,0xB2C4CB,16);
        Aro3(e,conexion+X*.44,X,.488,.078,Turquesa);
    }
    if(n>=31&&n<=33){
        // Al retroceder con la cámara solo se señala la conexión. Las flechas avanzan
        // hacia el abdomen cuando el narrador describe el sentido del suministro.
        if(n==31)Marcador(e,En(alPuerto,1.-S(u,.04,.46)),V(.35,1.,.25),1.53,t,Verde);
        if(n==32&&u<.46)Flechas(e,atras,.32*t,.77,Verde,5);
        if(n==33)Flechas(e,alPuerto,.19*t,.58,Verde,7);
    }
    if(n==39&&r.Fuga>.02){
        const V fuga=Salida+Y*2.47;
        for(int i=0;i<12;i++){
            const double f=Frac((r.Reloj-4.9)*3.24+i/12.);
            const auto c=fuga+V(1.41+.54*H(i),.29-.57*H(2*i),.14+H(i))*f*3.47;
            e.Bola(c,V(.212*(1.-.82*f)),Oro,FRotator::ZeroRotator,8);
        }
    }
}
static void GasSala(D& e,Toma& q,int n,double u,double t,double vol,bool enfasis){
    Estante(e);FuenteCO2(e,q,n==31||n==32);
    ControlGas r=Control(n,u);r.Vol=vol;
    EquipoCO2(e,q,n,u,t,r,enfasis);
    if(n>=29&&n<69&&(n<40||n>44))Canula(e,Puerto(vol),false);
}
}
