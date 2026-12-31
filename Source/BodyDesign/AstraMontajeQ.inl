// Una localización, una cámara y un único reloj de procedimiento.
// Cada grupo enseña cuál es la referencia que se mantiene al retirar una capa.
namespace AstraQuirofano {
namespace SalaQ {
static const Cam General{V(2.6,-22.,32.10),108.2,-105.,26.3};
static const Cam EntradaSala{V(1.1,-6.,25.4),47.3,-102.,51.};
static const Cam Campo{V(3.16,-9.4,18.45),21.37,-88.,63.2};
static const Cam PanelGas{Ins+V(-2.86,6.89,.0),16.62,-90.,1.2};
static const Cam VistaTorre{V(43.7,-40.,51.),61.41,-99.,6.82};
static const Cam Llave{Botella+V(-.82,1.17,47.4),35.3,-74.,8.};
static const Cam BotellaEntera{Botella+V(-.22,.82,24.6),69.4,-82.,7.7};

static Cam Empezar(D& e,Toma& q,int n,double u,double t){
    // La primera vista sirve de mapa. A partir de ahí el recorte conserva
    // la orientación de la persona y las inserciones reales del estómago.
    if(n==20){
        FondoSala(e);TelaMesa(e,0.,false);PielSana(e,0.);Cabeza(e,false);
        EstacionRespiratoria(e,q,n,u,t,false);
        GasSala(e,q,n,u,t,0.,false);
        if(u<.36){
            e.Rotulo(Vent,TEXT("Ventilador"),-1,.32,Azul);
            e.Rotulo(Torre,TEXT("Torre de laparoscopia"),1,.54,Perla);
        }
        const V centro=PielP(3.6,-8.55,.0,.40);
        Marcador(e,centro,Z,5.4,t,Verde);
        e.Rotulo(centro,TEXT("Abdomen superior"),1,-.37,Verde);
        if(u>.58)e.Rotulo(PielP(-.25,3.63,.0),TEXT("Ombligo"),-1,-.52,Oro);
        return Via(General,EntradaSala,S(u,.186,.958));
    }
    if(n==21||n==22){
        const double desaparecer=n==21?S(u,.025,.332):1.;
        const double traccion=n==21?.84*S(u,.25,.76):.84;
        TelaMesa(e,.0,true);
        if(desaparecer<.999)PielSana(e,.0,.001+.994*desaparecer,true);
        // Canto fino del recorte virtual y referencia sobre la superficie del estómago.
        Puntos lim;
        const double f=.019+.982*desaparecer;
        for(int i=0;i<=84;i++)lim.Add(PielP(15.12*f*std::cos(i*Tau/84.),19.8*f*std::sin(i*Tau/84.)-3.51,.0,.11));
        if(desaparecer>.04)e.Tubo(lim,.058,0x68CEBB,6);
        Anatomia a;a.Mesa=true;a.Tiempo=t;a.Retraer=traccion;
        if(n==22){a.Plegado=S(u,.0,.22);a.Separa=S(u,.17,.52);}
        AbdomenAbierto(e,a,true);
        const V punto=a.Ubicar(V(6.82,8.41,30.77));
        if(n==21){
            if(u<.31)e.Rotulo(En(lim,.73),TEXT("Recorte del modelo"),-1,.42,Verde);
            if(u>.26)e.Rotulo(a.Ubicar(V(-2.5,8.36,31.2+3.5*traccion)),TEXT("Borde del hígado"),-1,.47,Oro);
            if(u>.36){
                e.Rotulo(punto,TEXT("Estómago"),1,.19,Coral);
                const V borde=En(Curva({a.Ubicar(V(.14,8.35,28.22)),a.Ubicar(V(5.08,8.86,27.69)),punto,a.Ubicar(V(9.31,6.28,33.31))},7),S(u,.49,.96));
                Marcador(e,borde,V(.0,.28,.94),1.09,t,Verde);
                if(u>.72)e.Rotulo(borde,TEXT("Lado izquierdo"),1,-.81,Verde);
            }
            return Via(EntradaSala,Campo,S(u,.04,.866));
        }
        const V resto=a.Ubicar(V(2.39,6.86,30.35));
        const V retirada=a.Ubicar(a.Corte(V(7.68,7.87,30.75),true));
        if(u<.59)e.Rotulo(retirada,TEXT("Porción que se retira"),1,.15,Coral);
        if(u>.27)e.Rotulo(resto,TEXT("Manga gástrica"),-1,-.114,Verde);
        if(u>.535){
            e.Rotulo(a.Ubicar(V(1.64,4.21,35.24)),TEXT("Esófago"),-1,.63,Perla);
            e.Rotulo(a.Ubicar(V(-4.16,6.45,27.57)),TEXT("Duodeno"),-1,-.71,Oro);
        }
        return Via(Campo,{V(2.65,-9.16,17.3),17.45,-89.,71.},S(u,.46,.98));
    }
    // El mismo puerto de la foto de referencia y el mismo cable llevan hasta el monitor.
    const Endoscopio cam(23,1.,t,1.);
    FondoSala(e);TelaMesa(e,1.,false);PielSana(e,1.);Cabeza(e,false);
    GasSala(e,q,23,u,t,1.,false);CampoOptico(e,cam,true);
    Anatomia a;a.Mesa=true;a.Tiempo=t;a.Retraer=.26;
    Lente(e,cam,a,false);
    const Cam base{V(-.08,1.,37.13),36.,-81.,18.};
    const Cam conjunta{V(21.51,-18.8,43.61),81.74,-106.,12.73};
    if(u<.31)e.Rotulo(cam.PuertoCM,TEXT("Punto de entrada"),-1,-.45,Verde);
    if(u>.21)e.Rotulo(Torre,TEXT("Imagen de la cámara"),1,.37,Verde);
    if(u>.49){
        e.Rotulo(Ins+Y*7.,TEXT("Insuflador"),-1,-.16,Oro);
        e.Rotulo(Salida,TEXT("Salida de gas"),1,-.46,Azul);
    }
    return Via(Via(base,conjunta,S(u,.01,.344)),VistaTorre,S(u,.342,.824));
}
static Cam Suministro(D& e,Toma& q,int n,double u,double t,double vol){
    FondoSala(e);
    if(n<37||n==59){TelaMesa(e,vol,true);PielSana(e,vol);Cabeza(e,false);}
    GasSala(e,q,n,u,t,vol,(n>=37&&n<=39)||(n==32&&u>.62));
    const Puntos m=LineaGas(vol);
    const Cam boca{CentroConexion(vol)-X*1.35,10.88,-89.,12.};
    const Cam filtro{En(m,.168),16.77,-85.27,11.4};
    const Cam exterior{V(33.73,-18.7,29.82),66.7,-89.,21.3};
    if(n==31){
        const Cam grupo{V(57.2,-40.7,18.2),76.7,-78.,11.8};
        if(u<.28)e.Rotulo(En(m,1.-S(u,.04,.46)),TEXT("Línea hacia el abdomen"),-1,.36,Verde);
        if(u>.24&&u<.64)e.Rotulo(Entrada,TEXT("Entrada al equipo"),-1,.442,Azul);
        if(u>.4){
            e.Rotulo(BocaSuministro,TEXT("Conexión"),-1,.34,Perla);
            e.Rotulo(Botella+V(6.34,6.,16.18),TEXT("Dióxido de carbono"),1,-.33,Verde);
        }
        return Via(Via(Via(boca,exterior,S(u,.01,.263)),grupo,S(u,.26,.54)),BotellaEntera,S(u,.57,.92));
    }
    if(n==32){
        const Cam paso{V(63.,-43.,30.),39.74,-70.,12.7};
        if(u<.24)e.Rotulo(BocaSuministro,TEXT("Desde el cilindro"),-1,.48,Verde);
        if(u>.13&&u<.504)e.Rotulo(Entrada,TEXT("Suministro"),1,.33,Azul);
        if(u>.44&&u<.81)e.Rotulo(Ins+Y*7.,TEXT("Insuflador"),-1,-.32,Perla);
        if(u>.73)e.Rotulo(Pantalla(-1,-.37),TEXT("Presión de la cavidad"),-1,-.35,Oro);
        return Via(Via(Via(BotellaEntera,Llave,S(u,.01,.13)),paso,S(u,.12,.36)),PanelGas,S(u,.345,.75));
    }
    if(n==33){
        const Cam salida{Salida+X*.23,14.49,-84.,12.};
        const Cam inter{V(30.73,-6.15,24.78),47.33,-83.,32.5};
        if(u<.257)e.Rotulo(Salida,TEXT("Salida"),1,.09,Verde);
        if(u>.176&&u<.54)e.Rotulo(En(m,.168),TEXT("Filtro en la línea"),-1,.2,Oro);
        if(u>.43&&u<.78)e.Rotulo(En(m,.49),TEXT("Manguera"),1,-.27,Azul);
        if(u>.664)e.Rotulo(CentroConexion(vol),TEXT("Ramal lateral"),1,-.18,Verde);
        return Via(Via(Via(salida,filtro,S(u,.04,.29)),inter,S(u,.34,.60)),boca,S(u,.624,.956));
    }
    if(n==59){
        const double f=S(u,.015,.384);
        Flechas(e,m,.188*t,.65,Verde,8);
        const V pos=En(m,f);
        e.Rotulo(pos,TEXT("Línea de gas"),1,.36,Verde);
        Marcador(e,pos,V(0.,1.,.44),1.4,t,Verde);
        return Via(exterior,{Puerto(vol),21.78,-91.,18.},f);
    }
    const Cam mando{Ins+V(4.40,7.22,.12),24.9,-88.,4.};
    const Cam prensar{Pantalla(-1,.0),11.34,-92.,2.7};
    const Cam caudal{Pantalla(1,.0),11.34,-89.,2.7};
    if(n==37){
        if(u>.137&&u<.538)e.Rotulo(Pantalla(1,-.31),TEXT("Gas por unidad de tiempo"),1,-.28,Verde);
        if(u>.547)e.Rotulo(Pantalla(-1,-.31),TEXT("Presión en el abdomen"),-1,-.28,Oro);
        return Via(Via(Via(VistaTorre,PanelGas,S(u,.01,.24)),caudal,S(u,.235,.42)),prensar,S(u,.45,.82));
    }
    if(n==38){
        const double k=Control(n,u).Presion;
        e.Rotulo(Pantalla(-1,-.4)+X*(-3.72+7.41*k),k>.944?TEXT("Cerca de la referencia"):TEXT("La presión sube"),-1,-.25,Oro);
        e.Rotulo(Pantalla(1,-.4),k>.88?TEXT("Entra menos gas"):TEXT("Aporte del equipo"),1,.11,Verde);
        return Via(PanelGas,{Ins+V(-2.75,7.09,.04),14.41,-87.,1.27},S(u,.07,.95));
    }
    const ControlGas r=Control(n,u);
    const V fuga=Salida+Y*2.47;
    if(r.Fuga>.06){
        e.Rotulo(fuga,u<.73?TEXT("Fuga simulada"):TEXT("Rebobinado"),1,-.44,Coral);
        Marcador(e,fuga,Y,1.47,2.*r.Reloj,Oro);
    }
    e.Rotulo(Pantalla(-1,-.27),r.Fuga>.02?(u<.73?TEXT("Cae la presión"):TEXT("Presión anterior")):TEXT("Presión inicial"),-1,.52,Oro);
    e.Rotulo(Pantalla(1,-.36),r.Fuga>.02?(u<.73?TEXT("Aumenta el aporte"):TEXT("Aporte anterior")):TEXT("Aporte en reposo"),-1,-.67,Verde);
    return Via(PanelGas,mando,S(u,.0,.28)*(1.-S(u,.78,.996)));
}

static Cam CorteGas(D& e,int n,double u,double t,double vol){
    const bool salida=n==69;
    Anatomia a;a.Mesa=true;a.Retraer=.54;a.Tiempo=t;
    if(salida){a.Plegado=1.;a.Separa=1.;}
    auto& g=e.Piel[0];
    const int ini=g.V.Num(),indi=g.I.Num();
    if(!salida)AbdomenAbierto(e,a,true);
    else{
        // La parte extraída no vuelve a reaparecer al desinsuflar.
        a.Higado(e);a.Intestino(e);a.Pieza(e,2055);a.Pieza(e,2056);a.Pieza(e,3057);a.Grapas(e);
    }
    // Ventana anterior: el plano de corte pasa por el mismo puerto.
    auto& tenue=e.Piel[1];const int nv=tenue.V.Num(),ni=tenue.I.Num();
    VentQ::Ventana(e,ini,indi,[](V p){return .05-p.Y;});
    tenue.V.SetNum(nv,EAllowShrinking::No);tenue.C.SetNum(nv,EAllowShrinking::No);
    tenue.N.SetNum(nv,EAllowShrinking::No);tenue.I.SetNum(ni,EAllowShrinking::No);
    ParedSeccion(e,vol,1.,1.,true);
    const V entrada=Puerto(vol);
    Canula(e,entrada,true);
    const auto camino=DentroDePuerto(vol);
    // La cánula queda en continuidad con el ramal de la toma anterior.
    auto linea=LineaGas(vol);
    e.Tubo(linea,.316,0xB5CED4,12);
    Aro3(e,CentroConexion(vol)+X*.38,X,.47,.071,Turquesa);
    if(vol>.028){
        for(int j=0;j<43;j++){
            const double fase=Frac((salida?-.16:.117)*t+H(j+1393));
            const double pos=.55+fase*(3.85+6.01*H(17+j));
            const double x=pos*(j%3?1.:-1.),y=-.67-H(j+441)*5.63;
            const double techo=Nivel(x,y,vol)-5.42;
            const double esp=FMath::Max(.05,techo-20.81);
            const double tam=(.031+.064*H(j+31))*S(vol,.021,.27);
            const V traza(x,y,techo-(.13+.71*H(j+73))*esp+.067*std::cos(j+t*1.54));
            if(esp>.11&&tam>.002)e.Bola(traza,V(tam),j%4?0x78EAD9:0xC7FEF2,FRotator::ZeroRotator,8);
        }
    }
    if(salida){
        if(vol>.03)Flechas(e,camino,-t*.34,.14,Verde,6);
    }else if(n==35&&u<.62)Flechas(e,camino,t*.4,.155,Verde,7);
    const V pared=PielP(-3.73,-.05,vol,-4.6);
    const V gas=PielP(3.02,-.62,vol,-5.61-1.86*vol);
    const V estomago=a.Ubicar(salida?V(2.31,6.89,30.09):V(6.74,8.16,29.4));
    const Cam inicio{entrada+V(.31,.0,-3.88),9.87,-93.,-1.8};
    const Cam relacion{V(1.28,-1.69,22.+1.6*vol),23.54,-92.,-3.};
    const Cam aire{V(3.04,-1.96,22.8),14.89,-99.,-3.24};
    if(n==35){
        e.Rotulo(pared,TEXT("Pared abdominal"),-1,.74,Perla);
        if(u>.24)e.Rotulo(gas,TEXT("Gas fuera del estómago"),1,.28,Verde);
        if(u>.453)e.Rotulo(estomago,TEXT("Estómago"),1,-.78,Coral);
        if(u>.5)Marcador(e,estomago,Y,1.16,t,Coral);
        return Via(inicio,relacion,S(u,.00,.53));
    }
    if(salida){
        if(vol>.31)e.Rotulo(entrada-4.*Z,TEXT("Salida del gas"),-1,.5,Verde);
        e.Rotulo(pared,TEXT("Pared que desciende"),-1,-.53,Oro);
        e.Rotulo(estomago,TEXT("Manga gástrica"),1,-.54,Coral);
        return Via({V(.21,-2.9,21.37),36.4,-102.,17.},relacion,S(u,.03,.73));
    }
    e.Rotulo(pared,TEXT("Pared"),-1,.64,Perla);
    e.Rotulo(estomago,TEXT("Superficie visceral"),1,-.79,Coral);
    e.Rotulo(gas,TEXT("Espacio con gas"),1,.21,Verde);
    Marcador(e,gas,Y,1.1,t,Verde);
    return Via(relacion,aire,S(u,.12,.843));
}
static Cam Torax(D& e,int n,double u,double t,double vol){
    Cam cam{};
    const double z=n==47?S(u,.0,.99):n==49?.49+.5*S(u,.01,.84):n==48?.1+.45*S(u,.18,.823):S(u,.41,.98);
    AstraAbdomenRespira::Construir(e,n==47?2:3,z,vol,Medir(n,u,t).Volumen(),cam.Centro,cam.Alto,cam.Giro,cam.Eleva);
    return cam;
}
static Cam Final(D& e,Toma& q,int n,double u,double t){
    if(n==80){
        // Mismo monitor que antes. La pausa se puede revisar en sentido inverso.
        const double v=S(u,.108,.70);
        const Aliento r=Medir(56,.185+.70*v,t);
        FondoSala(e);
        VentQ::Paciente(e,80,u,r,.0);
        VentQ::Maquina(e,q,56,.185+.70*v,r,true);
        if(u<.46)e.Rotulo(VentQ::Pizarra(-7.17,.83,5.46),TEXT("Pico de presión"),-1,.11,Azul);
        if(u>.23)e.Rotulo(VentQ::Pizarra(-4.46,.83,3.70),TEXT("Presión en la pausa"),-1,-.33,Oro);
        return Via({VentQ::Panel,38.9,-82.,9.8},{VentQ::Panel,32.6,-89.,7.21},S(u,.07,.756));
    }
    // Recapitulación de una fase anterior con los tres equipos en el mismo mundo.
    const double vol=Control(n,u).Vol;
    FondoSala(e);Cabeza(e,false);TelaMesa(e,vol,false);PielSana(e,vol);
    GasSala(e,q,n,u,t,vol,false);
    Endoscopio cam(n,u,t,vol);CampoOptico(e,cam,true);
    Anatomia a;a.Mesa=true;a.Retraer=.77;a.Tiempo=t;
    Lente(e,cam,a,false);
    EstacionRespiratoria(e,q,n,u,t,u>.756);
    if(u<.392)e.Rotulo(Ins+Y*7.,TEXT("Insuflador"),1,-.51,Verde);
    if(u>.268&&u<.652)e.Rotulo(Torre+Y*3.,TEXT("Óptica"),1,.39,Oro);
    if(u>.602)e.Rotulo(VentQ::Panel,TEXT("Ventilador"),-1,.49,Azul);
    const Cam muestra=Via(General,VistaTorre,S(u,.01,.31));
    const Cam doble{V(-.46,-38.3,48.37),93.1,-86.,13.1};
    return Via(Via(muestra,doble,S(u,.474,.69)),{VentQ::Panel,38.9,-82.,9.8},S(u,.69,.963));
}
} // SalaQ
void Construir(D& e,int n,double u,double t,V& centro,double& alto,double& giro,double& eleva,Toma& q){
    n=FMath::Clamp(n,0,Total-1);u=FMath::Clamp(u,0.,1.);
    Cam vista{};e.Capa=0;
    const double vol=Control(n,u).Vol;
    if(n>=9&&n<=14){AstraHormonaQ::Construir(e,n,u,t,centro,alto,giro,eleva);return;}
    if(n>=72&&n<=78){AstraRxQ::Construir(e,n,u,t,centro,alto,giro,eleva);return;}
    if(n<20)vista=Aula(e,q,n,u,t);
    else if(n==23||(n>=40&&n<=46))vista=VistaInstrumentos(e,q,n,u,t);
    else if(n<=24)vista=SalaQ::Empezar(e,q,n,u,t);
    else if(n<=30||n==34)vista=Acceso(e,n,u,t,vol);
    else if(n==35||n==36||n==69)vista=SalaQ::CorteGas(e,n,u,t,vol);
    else if(n<=39||(n==59&&u<.388))vista=SalaQ::Suministro(e,q,n,u,t,vol);
    else if(n<=49||n==59)vista=SalaQ::Torax(e,n,u,t,vol);
    else if(n<=65||n==70||n==71)vista=Ventilacion(e,q,n,u,t);
    else if(n<=68)vista=Intercambio(e,q,n,u,t);
    else vista=SalaQ::Final(e,q,n,u,t);
    centro=vista.Centro;alto=vista.Alto;giro=vista.Giro;eleva=vista.Eleva;
}
}

