// Estación y vía aérea de Q. Medir es el único reloj de la respiración, también al volver atrás.
// Los colores del gas y las secciones en los conductos son ayudas de lectura del modelo.
namespace AstraQuirofano {
namespace VentQ {
constexpr uint32 Lacado=0xD0DDDF,Acero=0x879EA9,Grafito=0x28404F,Junta=0x162D38;
constexpr uint32 Cristal=0x0A1C2B,Subtono=0x274956,AzulTubo=0x81BADA,AguaTubo=0x91D9C7;
constexpr uint32 Ida=0x67F2D4,Regreso=0x8BCBFF,Ambar=0xFFBD77;
static const V CentroY(-8.86,-45.83,33.36);
static const V Comun=V(.795,.006,-.607).GetSafeNormal();
static const V Abre=(V(.607,0.,.795)-Y*.74).GetSafeNormal();
static const V Codo=CentroY+Comun*9.15;
static const V Nuca(-.78,-45.78,24.62);
static const V Panel=Vent+V(-2.,5.22,4.);
static const Base Pizarra(Panel,X,V(0.,-.14,.99015));

static V PuertoR(bool ida){return ida?BrazoInspirar:BrazoEspirar;}
static V JuntaY(bool ida){return CentroY-4.95*Comun+(ida?-2.18:2.18)*Abre;}
static V Sosten(bool ida){return ida?V(-21.90,-38.22,35.82):V(-21.90,-46.98,43.24);}
static V EntraY(bool ida){return (CentroY-JuntaY(ida)).GetSafeNormal();}
static bool Avanza(const Aliento& r,bool ida){return ida?r.Fase<.42:r.Fase>=.59&&r.Fase<.986;}
// Los dos aparatos comparten estilo y escala, nunca una manguera.
static void Chasis(D& e,bool cerca){
    // Base retraída junto al riel de la mesa. Las ruedas apoyan en el piso de FondoSala.
    const V base(-59.8,-66.,-78.8);
    Bisel(e,base,V(27.2,23.5,2.13),1.94,GrisAzul);
    Bisel(e,base+2.33*Z,V(26.7,23.14,1.03),.92,Metal);
    for(int sx:{-1,1})for(int sy:{-1,1}){
        const V p=base+V(sx*23.4,sy*19.25,-5.56);
        Eje(e,p+Z,p+4.25*Z,1.56,Acero,10);
        for(int a:{-1,1}){
            const V c=p+X*(a*1.27);
            Eje(e,c-.83*X,c+.83*X,3.13,Junta,14);
            Eje(e,c-.91*X,c+.91*X,2.06,Acero,12);
        }
        Bisel(e,p+V(0.,2.18,2.21),V(1.23,1.94,.46),.27,0x36747D,1);
    }
    Bisel(e,V(-59.9,-67.8,-33.56),V(24.84,20.91,42.04),2.16,0xABBFC7);
    Bisel(e,V(-59.9,-46.9,-34.),V(22.8,1.,40.),.86,Grafito,1);
    for(int j=0;j<4;++j){
        const V p(-59.9,-45.41, -63.82+j*19.68);
        Bisel(e,p,V(22.38,1.35,9.48),1.13,j?Blanco:0x8FA6B1,1);
        Bisel(e,p+V(0.,1.32,5.74),V(15.1,.18,1.22),.16,GrisAzul,1);
        Bisel(e,p+V(0.,1.93,6.06),V(14.99,.79,.68),.58,Lacado,1);
    }
    Bisel(e,V(-59.63,-65.12,8.64),V(26.33,23.06,1.89),1.52,Acero);
    Bisel(e,V(-59.63,-65.12,10.84),V(26.19,22.91,.73),.68,0xE3E8E4);
    Bisel(e,V(-59.63,-65.12,11.60),V(24.63,21.4,.105),.1,0xB1C8CD,1);
    // Montantes, travesaño, pasa cables y asidero lateral.
    for(double x:{-80.7,-38.5}){
        Bisel(e,V(x,-77.86,33.),V(2.06,3.24,24.5),1.75,Acero);
        Bisel(e,V(x,-74.66,33.),V(.75,.2,20.45),.16,Grafito,1);
    }
    Bisel(e,V(-60.,-73.,50.),V(22.6,5.05,6.45),1.8,GrisAzul);
    e.Tubo(Curva({V(-83.,-51.,9.7),V(-88.,-51.,9.7),V(-89.,-53.,9.7),V(-89.,-77.,9.7),V(-88.,-79.,9.7),V(-83.,-79.,9.7)},3),1.13,Lacado,10);
    // Aparato integrado. Se omiten ajustes, escalas de fármacos y marcas comerciales.
    Bisel(e,V(-46.52,-63.7,43.),V(13.93,8.09,11.8),1.92,Lacado);
    Bisel(e,V(-46.52,-55.74,42.72),V(13.39,.59,10.63),.53,GrisAzul);
    Bisel(e,V(-38.82,-55.17,47.36),V(5.95,.58,3.55),.47,Grafito);
    Bisel(e,V(-52.08,-54.99,47.48),V(5.72,.26,3.51),.24,Junta,1);
    for(int i=0;i<6;i++)Bisel(e,V(-52.08,-54.67,44.97+i*.986),V(4.85,.195,.181),.14,Acero,1);
    Bisel(e,V(-46.57,-55.,37.72),V(12.23,.42,4.06),.37,Blanco,1);
    for(int i=0;i<3;i++){
        const V p(-54.72+i*8.03,-54.63,37.96);
        Eje(e,p,p+1.12*Y,2.24,Grafito,16);
        Eje(e,p+Y,p+1.9*Y,1.88,Acero,16,1.64);
        Disco(e.Piel[0],p+1.93*Y,Y,1.44,i==0?0x4CA9AB:Lacado,16);
        e.Tubo({p+Y*1.956+Z*.65,p+Y*1.956+Z*1.32},.117,Grafito,5);
    }
    // Una columna de servicios y un módulo cilíndrico sujetos a la misma estructura.
    Bisel(e,V(-70.14,-65.9,39.04),V(9.37,7.87,15.69),1.48,Blanco);
    Bisel(e,V(-70.17,-57.96,42.92),V(8.31,.41,9.84),.37,Grafito,1);
    for(int j=0;j<3;++j){
        const V p(-75.39+j*5.21,-57.37,42.5);
        Bisel(e,p,V(1.52,.45,7.71),.39,0x8DAAB5,1);
        Eje(e,p-6.83*Z+.49*Y,p+6.83*Z+.49*Y,.88,0xCCDFDD,9);
        Eje(e,p-8.54*Z+.9*Y,p-8.54*Z+2.63*Y,1.42,j==1?0x51A5A5:Blanco,14);
    }
    const V filtro(-69.65,-56.82,25.06);
    Eje(e,filtro-9.05*Z,filtro+5.*Z,6.18,0x95ADB6,20,6.37);
    for(double h:{-9.45,-8.41,3.82,5.08})
        Eje(e,filtro+h*Z,filtro+(h+1.09)*Z,6.87,h<0.?GrisAzul:Lacado,22);
    if(cerca)for(int j=0;j<17;j++){
        const double a=.06+3.02*j/16.;
        const V p=filtro+V(std::cos(a),std::sin(a),0.)*6.28;
        Eje(e,p-7.36*Z,p+3.83*Z,.128,Blanco,5);
    }
    const V basePant(-45.8,-66.5,54.74);
    Eje(e,basePant,basePant+11.4*Z,2.31,Grafito,18);
    Eje(e,basePant+11.*Z,basePant+11.*Z+Y*8.1,2.92,Metal,16);
    e.Tubo(Cable(basePant+V(-8.,7.,10.),basePant+V(-17.,2.,5.),basePant+V(-15.,-6.,-3.),basePant+V(-5.,-4.,-3.),14),.48,Grafito,7);
}

static void FrentePanel(D& e,bool cerca){
    const int inicio=e.Piel[0].V.Num();
    // Frecuencia espacial más fina limitada al primer plano del cuadro de instrumentos.
    Bisel(e,V(0.,-2.74,0.),V(18.9,1.92,12.20),1.57,0x859FAA);
    Bisel(e,V(0.,-1.54,0.),V(19.56,1.46,12.88),1.34,Lacado,3);
    Bisel(e,V(0.,-.24,0.),V(18.97,.34,12.32),.31,0x344A55);
    Bisel(e,V(0.,.095,.36),V(18.68,.205,11.71),.195,0x0D2230);
    Bisel(e,V(-1.46,.315,.52),V(16.08,.061,10.59),.054,Cristal,1);
    Bisel(e,V(16.62,.33,.52),V(1.66,.12,10.61),.10,Grafito,1);
    for(int j=0;j<4;j++){
        const V c(16.62,.461,8.61-j*2.87);
        Bisel(e,c,V(1.14,.19,.84),.16,j==0?Turquesa:GrisAzul,1);
        if(cerca)e.Tubo({c+Y*.199-X*.61,c+Y*.199+X*.61},.071,Perla,5);
    }
    const V rueda(16.62,.45,-6.41);
    Eje(e,rueda,rueda+1.05*Y,1.54,Metal,18);
    Eje(e,rueda+Y,rueda+1.45*Y,1.43,GrisAzul,18,1.27);
    Aro3(e,rueda+1.46*Y,Y,1.12,.084,0x6FD9BD,18,5);
    if(cerca)for(int i=0;i<21;i++){
        const double a=i*Tau/21.;
        const V p=rueda+V(std::cos(a),0.,std::sin(a))*1.531;
        Eje(e,p+.16*Y,p+.91*Y,.058,Grafito,5);
    }
    e.Tubo({V(-16.17,.168,-11.9),V(-14.76,.168,-11.9)},.147,Ida,6);
    Giro(e.Piel[0],inicio,Pizarra);
}

static double Aire(double f){return f<.42?1.:f<.59?0.:-std::exp(-7.7*(f-.59));}
static FString Cifra(double p){return FString::Printf(TEXT("%.1f"),p).Replace(TEXT("."),TEXT(","));}
static void Pantalla(D& e,Toma& q,int n,double u,const Aliento& r,bool cerca){
    FrentePanel(e,cerca);
    const bool ocultar=n==61;
    const bool leer=cerca&&((n==53&&u>.53)||n==54||(n==55&&u<.158)||(n==56&&u>.748)||(n==57&&u<.347)||(n==58&&u>.193)||(n==60&&u>.217)||(n==61&&u<.36)||(n==65&&u>.616)||(n==70&&u>.151)||(n==71&&u<.463));
    auto punto=[](double x,double y,double z){return Pizarra(x,y,z);};
    auto trazo=[&](double a,double b,double c,double d,double grosor,uint32 color){
        e.Tubo({punto(a,.437,b),punto(c,.437,d)},grosor,color,5);
    };
    const double x0=-16.47,largo=22.14,baseFlujo=-6.07;
    const bool doble=n==65;
    auto curva=[&](double f,bool esFlujo,double nivel){
        const double z=esFlujo?baseFlujo+Aire(f)*2.22:-1.77+.286*(Sim::Curva(r.Pulso,f)-5.);
        return punto(x0+f*largo,nivel,z);
    };
    trazo(-16.58,8.86,13.47,8.86,.052,Subtono);
    trazo(6.78,-9.14,6.78,8.08,.047,Subtono);
    trazo(x0,baseFlujo,x0+largo,baseFlujo,.044,0x466376);
    for(int j=0;j<6;j++)trazo(x0,-1.77+1.43*j,x0+largo,-1.77+1.43*j,.024,0x213F50);
    if(cerca)for(int j=0;j<=10;j++)trazo(x0+j*largo*.1,-1.79,x0+j*largo*.1,6.97,.021,0x1C3746);
    // Se recorta también la línea tenue en la pregunta del pico. Ninguna cifra adelanta la respuesta.
    if(doble){
        // El mismo extremo de la primera prueba que en el gráfico del lector.
        const auto otro=Medir(62,1.,0.).Pulso;
        Puntos pts;
        for(int i=0;i<=158;i++){
            const double f=double(i)/158.;
            pts.Add(punto(x0+largo*f,.567,-1.77+.286*(Sim::Curva(otro,f)-5.)));
        }
        e.Tubo(pts,.097,Regreso,7);
    }
    for(int fila=0;fila<2;++fila){
        const bool flujo=fila==1;
        for(int paso=0;paso<2;++paso){
            const double hasta=paso==0?(ocultar?.42:1.):r.Fase;
            Puntos pts;
            const int num=cerca?152:62;
            for(int j=0;j<=num;j++){
                const double f=FMath::Min(hasta,double(j)/num);
                pts.Add(curva(f,flujo,paso?.585:.494));if(f>=hasta)break;
            }
            e.Tubo(pts,paso?.109:.066,paso?(flujo?Regreso:(doble?Ambar:Ida)):(flujo?0x305B77:0x23665F),6);
        }
        const V p=curva(r.Fase,flujo,.76);
        e.Bola(p,V(.31,.21,.31),Perla,FRotator::ZeroRotator,12);
        if(cerca)Aro3(e,p,Y,.435,.062,flujo?Regreso:Ida,20,5);
    }
    // Indicador inferior de expansión relativa, sin falsa escala de litros.
    for(int i=0;i<12;++i){
        const double h=3.85*i/11.;
        const uint32 color=(i+.5)<12.*r.Volumen()?Azul:Subtono;
        e.Caja(punto(8.23+i*.41,.47,-8.39+h*.5),V(.137,.07,.28+h*.5),color);
    }
    if(leer){
        q.Texto(punto(-16.44,.78,10.),TEXT("VÍA AÉREA"),Perla,12.,0);
        q.Texto(punto(13.45,.77,10.),TEXT("MODELO"),Azul,11.8,2);
        q.Texto(punto(10.47,.82,5.23),Cifra(r.Presion()),doble?Ambar:Ida,21.2);
        q.Texto(punto(10.47,.82,2.96),TEXT("cm H₂O"),Perla,12.2);
        q.Texto(punto(-16.44,.78,-3.08),TEXT("Flujo"),Regreso,12.,0);
        q.Texto(punto(10.47,.78,-2.86),TEXT("Volumen"),Regreso,11.8);
        const TCHAR* fase=(ocultar||r.Fase==.42)?TEXT("Pico"):r.Fase<.42?TEXT("Inspiración"):r.Fase<.59?TEXT("Pausa"):TEXT("Espiración");
        q.Texto(punto(4.93,.78,-3.08),fase,r.Fase>=.42&&r.Fase<.59?Ambar:Perla,12.2,2);
    }
}


// El remuestreo por longitud evita que los pliegues se amontonen al cambiar de curvatura.
static Puntos Recorrer(bool ida){
    const V a=PuertoR(ida),b=JuntaY(ida),tangente=EntraY(ida);
    // Dos trazados con tangencia en el acople y la cuna. La rama superior salva la
    // salida de la inferior antes de avanzar hacia la Y, sin cruzar su superficie.
    const V origen=a+Y*2.3,apoyo=Sosten(ida);
    const V curso=V(1.,-.08,ida?-.10:-.34).GetSafeNormal();
    Puntos curva;
    auto tramo=[&](V p0,V p1,V p2,V p3){
        for(int i=curva.Num()?1:0;i<=128;i++)curva.Add(Bezier(p0,p1,p2,p3,double(i)/128.));
    };
    if(ida){
        tramo(origen,origen+Y*9.,apoyo-7.4*curso,apoyo);
        tramo(apoyo,apoyo+3.2*curso,b-3.2*tangente,b);
    }else{
        const V alto(-36.,-45.3,49.83);
        tramo(origen,origen+Y*4.43,V(-39.6,-45.3,49.83),alto);
        tramo(alto,alto+4.17*X,apoyo-5.*curso,apoyo);
        tramo(apoyo,apoyo+4.*curso,b-4.*tangente,b);
    }
    TArray<double> largos;largos.Add(0.);
    for(int j=1;j<curva.Num();j++)largos.Add(largos.Last()+(curva[j]-curva[j-1]).Size());
    Puntos salida;int k=1;
    for(int i=0;i<=256;i++){
        const double d=largos.Last()*i/256.;
        while(k+1<largos.Num()&&largos[k]<d)++k;
        salida.Add(L(curva[k-1],curva[k],(d-largos[k-1])/(largos[k]-largos[k-1])));
    }
    return salida;
}
static const Puntos& Rama(bool ida){
    static const Puntos va=Recorrer(true),viene=Recorrer(false);
    return ida?va:viene;
}
static V Tangente(const Puntos& p,double f){return (En(p,f+.004)-En(p,f-.004)).GetSafeNormal();}
static double Seccion(int n,double u){
    return n==61?S(u,.7,.97):n==62||n==63?1.:n==64?1.-S(u,.13,.33):0.;
}
static void Soportes(D& e,bool cerca){
    // Un brazo articulado recoge la carga de las dos ramas antes de la unión.
    const V j0(-34.6,-56.84,32.7),j1(-31.52,-43.38,26.26),j2(-22.52,-41.4,29.65);
    for(const auto& j:{j0,j1,j2}){
        Eje(e,j-X*1.18,j+X*1.18,1.65,Grafito,14);
        Eje(e,j-X*1.25,j+X*1.25,1.12,Metal,12);
        Eje(e,j-X*1.32,j+X*1.32,.41,Perla,8);
    }
    for(double s:{-.74,.74}){
        Eje(e,j0+s*X,j1+s*X,.39,Blanco,9);
        Eje(e,j1+s*Z,j2+s*Z,.38,Acero,9);
    }
    // El soporte llega por debajo de cada conducto y termina en un collar.
    const V nudo(-22.25,-43.,32.98);
    Eje(e,j2,nudo,.54,GrisAzul,12);
    e.Bola(nudo,V(.77,.77,.77),Grafito,FRotator::ZeroRotator,10);
    for(bool ida:{true,false}){
        const Puntos& p=Rama(ida);int k=1;double dist=1.e9;
        for(int i=1;i+1<p.Num();i++){
            const double d=(p[i]-Sosten(ida)).SizeSquared();
            if(d<dist){k=i;dist=d;}
        }
        const V eje=(p[k+1]-p[k-1]).GetSafeNormal(),v=p[k];
        const V hacia=(nudo-v).GetSafeNormal();
        Eje(e,nudo,v+1.35*hacia,.37,GrisAzul,10);
        Aro3(e,v,eje,1.34,.19,Grafito,cerca?24:14,6);
        Aro3(e,v+.22*eje,eje,1.33,.108,Blanco,cerca?24:14,5);
    }
}
static void PerfilTubo(D& e,const Puntos& forma,bool ida,bool cerca,double corte,const Aliento& r,bool marcar){
    auto& g=e.Piel[0];
    const bool abierto=corte>.0001;
    const int ang=abierto?26:cerca?15:10;
    const int crestas=ida?66:76,pasos=crestas*(cerca?5:4),paso=ang+1;
    const int inicio=g.V.Num();
    const FColor base=C(ida?AguaTubo:AzulTubo),interior=C(0x205060),borde=C(0xDAE9E3);
    const bool viva=Avanza(r,ida);
    const double avance=r.Volumen();
    const double amplitud=ida?r.Estrecho:0.;
    const V vista=V(-.16,.866,.63).GetSafeNormal();
    const int total=(pasos+1)*paso;
    const int fin=inicio+total*(abierto?2:1)+(abierto?(pasos+1)*4:0);
    g.V.Reserve(fin);g.C.Reserve(fin);g.N.Reserve(fin);
    // Marco con transporte paralelo. Su radial cero mira al observador en la sección central.
    TArray<V> frame;frame.SetNumUninitialized(pasos+1);
    const int mitad=pasos/2;
    for(int dir:{-1,1})for(int j=mitad;j>=0&&j<=pasos;j+=dir){
        const V eje=Tangente(forma,double(j)/pasos);
        const V prev=j==mitad?vista:frame[j-dir];
        frame[j]=(prev-eje*(prev|eje)).GetSafeNormal();
    }
    for(int pared=0;pared<=(abierto?1:0);++pared){
        const bool dentro=pared==1;
        const int ini=g.V.Num();
        for(int j=0;j<=pasos;j++){
            const double s=double(j)/pasos;
            const V p=En(forma,s),eje=Tangente(forma,s),v=frame[j],w=eje^v;
            const double abrir=corte*1.49*S(s,.283,.339)*(1.-S(s,.649,.705));
            const double hundir=amplitud*G((s-.495)/.073);
            const double onda=.5+.5*std::cos(Tau*crestas*s);
            const double radio=dentro?.91-.49*hundir:1.041+.185*onda-.43*hundir;
            const double pulso=viva&&marcar?G((Frac(3.4*s-3.*avance+.5)-.5)/.121):0.;
            const double f=1.-.27*G((s-.79)/.021)-.31*(G(s/.039)+G((s-1.)/.041));
            const FColor color=Mez(dentro?interior:base,C(ida?Ida:Regreso),pulso*.93);
            for(int i=0;i<=ang;i++){
                const double a=L(abrir,Tau-abrir,double(i)/ang);
                const V nor=v*std::cos(a)+w*std::sin(a);
                const double lux=.91+.113*(nor|Z)+.10*(nor|Y);
                const double foco=dentro?.79+.23*G((a-.5*Tau)/.8):.69+.37*onda+.15*G((a-1.54)/.24);
                g.Vertice(p+radio*nor,dentro?-nor:nor,Ton(color,lux*f*foco));
            }
        }
        for(int j=0;j<=pasos;j++)for(int i=0;i<=ang;i++){
            const int k=ini+j*paso+i;
            const V da=g.V[k+(i<ang?1:0)]-g.V[k-(i?1:0)];
            const V db=g.V[k+(j<pasos?paso:0)]-g.V[k-(j?paso:0)];
            const V nor=(da^db).GetSafeNormal();
            if(!nor.IsNearlyZero())g.N[k]=dentro?-nor:nor;
            if(i<ang&&j<pasos)Unir(g,k,k+1,k+paso,k+paso+1,dentro);
        }
    }
    if(!abierto)return;
    // Grosor real en ambos labios de la sección virtual, sin disco que tape el hueco.
    for(int lado:{0,ang}){
        for(int j=0;j<=pasos;j++){
            const int a=inicio+j*paso+lado,b=a+total;
            const V eje=Tangente(forma,double(j)/pasos);
            const V normal=((g.V[a]-g.V[b])^eje).GetSafeNormal()*(lado? -1.:1.);
            const int k=g.V.Num();
            g.Vertice(g.V[a],normal,borde);g.Vertice(g.V[b],normal,Ton(borde,.72));
            if(j&&double(j)/pasos>.281&&double(j)/pasos<.71)Unir(g,k-2,k-1,k,k+1,lado==0);
        }
    }
}
static void Uniones(D& e,bool cerca){
    for(bool ida:{true,false}){
        const uint32 color=ida?Turquesa:0x5F98C1;
        const V a=PuertoR(ida),b=JuntaY(ida),d=EntraY(ida);
        Eje(e,a-1.25*Y,a+.06*Y,2.46,Metal,20,2.14);
        Eje(e,a,a+Y*.48,1.92,Junta,18);
        Eje(e,a+Y*.43,a+Y*2.76,1.58,Lacado,18,1.38);
        Eje(e,a+Y*.78,a+Y*1.39,1.615,color,18);
        Eje(e,a+Y*2.24,a+Y*2.82,1.44,GrisAzul,18);
        Eje(e,b-.73*d,b+1.01*d,1.37,Blanco,18,1.44);
        Eje(e,b+.28*d,b+.90*d,1.48,color,18);
        Eje(e,b+.85*d,CentroY+.09*d,1.27,0xAFCACA,18,1.05);
        if(cerca)for(double delta:{-.55,-.30}){
            Aro3(e,b+delta*d,d,1.36,.064,Metal,22,5);
        }
    }
    e.Bola(CentroY,V(1.28,1.25,1.36),0xAACBCD,FRotator::ZeroRotator,cerca?22:12);
    const Base eje(CentroY,Comun);
    // Cono y carcasa del filtro en el tramo común entre Y y tubo. Sin luz, color ni cable de cámara.
    Eje(e,eje(.07),eje(2.24),1.17,0xB1CACF,20);
    Eje(e,eje(1.43),eje(2.07),1.38,GrisAzul,20);
    Eje(e,eje(2.08),eje(3.52),1.22,0xB1BCC7,22,2.37);
    Eje(e,eje(3.48),eje(5.81),2.32,0x7BA7B8,22);
    Eje(e,eje(5.77),eje(7.06),2.36,0xA8BEC2,22,1.12);
    for(double f:{3.66,5.64})Aro3(e,eje(f),Comun,2.36,.162,Lacado,24,5);
    if(cerca)for(int i=0;i<30;i++){
        const double f=Tau*i/30.;
        const V radial=eje.ey*std::cos(f)+eje.ez*std::sin(f);
        Eje(e,eje(3.77)+2.31*radial,eje(5.55)+radial*2.31,.103,0xBDCCCA,6);
    }
    Eje(e,eje(6.92),Codo,1.05,0xA0C1CA,18);
    Eje(e,eje(7.46),eje(8.03),1.15,Grafito,18);
    const auto cuello=Cable(Codo-.21*Comun,Codo+1.01*Comun,Nuca+1.72*Z,Nuca,14);
    e.Tubo(cuello,.932,0xABC9CE,14);
    Eje(e,Nuca-.12*Z,Nuca+.71*Z,.99,Blanco,18);
    Eje(e,Nuca-1.05*Z,Nuca-.12*Z,.67,0x61B3AB,16,.85);
    Aro3(e,Nuca-.83*Z,Z,.716,.079,GrisAzul,18,5);
}
// Curva didáctica del tubo ya conectado. El tramo distal se centra en los cortes de la pieza 2054.
static const Puntos& TuboBoca(){
    static const Puntos paso=Curva({Nuca-.65*Z,V(-.78,-45.78,22.41),V(-.73,-45.86,20.62),
        V(-.6,-46.36,18.74),V(-.42,-46.55,16.47),V(-.23,-45.61,14.41),V(-.13,-43.72,12.97),
        V(-.08,-41.33,12.53),V(-.07,-39.,12.22),V(-.07,-36.5,11.87),V(-.07,-34.,11.45)},6);
    return paso;
}
static void UnionBoca(D& e,bool cerca){
    const Puntos& tubo=TuboBoca();
    e.Tubo(tubo,.481,0xE7D9BB,cerca?16:10);
    if(cerca){
        Puntos linea;
        for(const auto& p:tubo)linea.Add(p+.469*X);
        e.Tubo(linea,.034,0x3B858A,5);
        const V dir=(tubo.Last()-tubo[tubo.Num()-2]).GetSafeNormal();
        Disco(e.Piel[0],tubo.Last()+dir*.019,dir,.385,0x2F545C,16);
    }
    // Sujeción blanda en el labio. El extremo inferior continúa hasta el interior de la vía aérea.
    Eje(e,V(-.764,-45.83,21.02),V(-.775,-45.79,21.92),.626,0xB7C5C0,16,.576);
    for(int s:{-1,1}){
        auto& g=e.Piel[0];
        Tela(g,10,3,[&](double u,double v){
            const double x=L(-.766,s*3.41,u);
            return V(x,-45.8+(v-.5)*.94+.46*u,21.51-.24*u-.136*x*x-.37*(v-.5)*(v-.5));
        },[&](double u,double v,V){return Ton(C(0xCCD3C6),.96-.11*G(u/.16)-.16*G((v-1.)/.23));},s<0);
    }
}


// Indicadores de dirección del dibujo. Las bandas pertenecen al material del tubo.
// Las flechas aparecen en la rama activa y se apagan cuando se estabiliza el volumen.
static void Sentido(D& e,const Aliento& r,bool ida,double corte){
    if(!Avanza(r,ida))return;
    const Puntos& forma=Rama(ida);
    const double vol=r.Volumen(),signo=ida?1.:-1.;
    const uint32 c=ida?Ida:Regreso;
    const int num=corte>.03?6:5;
    for(int j=0;j<num;j++){
        const double s=Frac((double(j)+3.0*vol)/num);
        if(s<.076||s>.915)continue;
        const V dir=Tangente(forma,s)*signo;
        const V frente=V(-.08,.84,.69);
        const V radial=(frente-dir*(dir|frente)).GetSafeNormal();
        const double abertura=corte*S(s,.31,.352)*(1.-S(s,.635,.68));
        const V p=En(forma,s)+radial*(1.52*(1.-abertura));
        const double k=(.7-.255*abertura)*(1.-.35*r.Estrecho*G((s-.495)/.07));
        Eje(e,p-dir*1.55*k,p,.31*k,c,8);
        Eje(e,p,p+dir*1.45*k,.76*k,c,10,.033);
    }
}
static void Sendero(D& e,const Aliento& r){
    const bool ida=Avanza(r,true),sale=Avanza(r,false);
    if(!ida&&!sale)return;
    const double sentido=ida?1.:-1.;const uint32 c=ida?Ida:Regreso;
    const auto& tubo=TuboBoca();
    for(int i=0;i<4;i++){
        const double s=Frac((i+2.*r.Volumen())*.25);
        if(s<.07||s>.96)continue;
        const V p=En(tubo,s)+.72*X,dir=Tangente(tubo,s)*sentido;
        Eje(e,p-.61*dir,p,.138,c,7);
        Eje(e,p,p+.67*dir,.295,c,9,.021);
    }
}
static void Maquina(D& e,Toma& q,int n,double u,const Aliento& r,bool cerca){
    Chasis(e,cerca);Pantalla(e,q,n,u,r,cerca);Soportes(e,cerca);
    const double corte=cerca?Seccion(n,u):0.;
    for(bool ida:{true,false}){
        const double sector=ida?corte:0.;
        PerfilTubo(e,Rama(ida),ida,cerca,sector,r,true);
        if(cerca&&(n==51||n==52||n==53||n==62||n==63||n==64))Sentido(e,r,ida,sector);
    }
    Uniones(e,cerca);UnionBoca(e,cerca);
    if(cerca&&((n==51&&u>.69)||(n==52&&u<.31)))Sendero(e,r);
}

// La abertura óptica sigue una elipse sobre las superficies reales. Los triángulos
// atravesados se dividen en la intersección y comparten exactamente el mismo borde.
// El fragmento sobre la vía aérea pasa a la capa translúcida. No es una herida.
struct PuntoVelo {V p,normal;FColor color;double d;};
template<class Campo>
static void Ventana(D& e,int primerVert,int primerInd,Campo mascara){
    auto& g=e.Piel[0];auto& f=e.Piel[1];
    const int limite=g.I.Num(),nv=g.V.Num();
    if(primerInd>=limite)return;
    TArray<int32> copia;copia.Init(-1,nv-primerVert);
    TArray<double> d;d.Reserve(nv-primerVert);
    for(int i=primerVert;i<nv;i++)d.Add(mascara(g.V[i]));
    int salida=primerInd;
    TArray<int32> nuevos;
    auto velar=[&](int i){
        int32& k=copia[i-primerVert];
        if(k<0){
            k=f.V.Num();FColor c=Ton(g.C[i],.72);c.A=111;
            f.Vertice(g.V[i],g.N[i],c);
        }
        return k;
    };
    for(int i=primerInd;i<limite;i+=3){
        const int indices[]={g.I[i],g.I[i+1],g.I[i+2]};
        int dentro=0;
        for(int k:indices)if(d[k-primerVert]<=0.)++dentro;
        if(dentro==0){
            for(int k:indices)g.I[salida++]=k;
            continue;
        }
        if(dentro==3){
            for(int k:indices)f.I.Add(velar(k));
            continue;
        }
        PuntoVelo puntos[3];
        for(int l=0;l<3;l++){
            const int k=indices[l];puntos[l]={g.V[k],g.N[k],g.C[k],d[k-primerVert]};
        }
        for(int lado=0;lado<2;lado++){
            auto& piel=lado?f:g;
            auto& triangulos=lado?f.I:nuevos;
            const int base=piel.V.Num();
            auto incluir=[&](PuntoVelo x){
                if(lado){x.color=Ton(x.color,.72);x.color.A=111;}
                piel.Vertice(x.p,x.normal,x.color);
            };
            for(int j=0;j<3;j++){
                const auto& a=puntos[j];const auto& b=puntos[(j+1)%3];
                if((a.d<=0.)==(lado==1))incluir(a);
                if((a.d<=0.)!=(b.d<=0.)){
                    const double w=a.d/(a.d-b.d);
                    incluir({L(a.p,b.p,w),L(a.normal,b.normal,w).GetSafeNormal(),Mez(a.color,b.color,w),0.});
                }
            }
            for(int k=base+2;k<piel.V.Num();k++){
                triangulos.Add(base);triangulos.Add(k-1);triangulos.Add(k);
            }
        }
    }
    g.I.SetNum(salida,EAllowShrinking::No);g.I.Append(nuevos);
}
static void ToraxAbierto(D& e,const Aliento& r,double vol,bool cuello,double abertura){
    Anatomia a;
    a.Mesa=true;a.Aliento=r.Volumen();
    // Mismo movimiento de inspiración en ambos ensayos. La carga cambia la presión requerida.
    a.Distension=r.Ensayo?0.:vol;
    if(!cuello){
        a.Torax(e,true,false);
        a.Pieza(e,431,0xA74747);
        a.Higado(e);
    }else{
        for(int id:{2242,2245})a.Pieza(e,id);
    }
    a.Pieza(e,2056,0x994F58);
    a.Pieza(e,1963,0xD4B995);a.Pieza(e,2052,0xD4B995);
    auto& g=e.Piel[0];
    const int iv=g.V.Num(),ii=g.I.Num();
    a.Pieza(e,2054,0xC69477);
    if(cuello){
        Ventana(e,iv,ii,[&](V p){
            const double h=(p.Y+36.)/3.99;
            return .984-.97*abertura+.79*h*h-(p.X+.08+.313*(p.Z-11.8));
        });
    }else{
        // Solo el arco lateral de las costillas acompaña a la apertura del pecho.
        const int inicio=g.V.Num(),caras=g.I.Num();
        a.Costillas(e);
        Ventana(e,inicio,caras,[](V p){return FMath::Abs(p.X)-10.73;});
    }
}
static void Paciente(D& e,int n,double u,const Aliento& r,double vol){
    const bool cuello=n==51||n==52;
    const double abrir=n==51?S(u,.49,.73):n==52?1.-S(u,.02,.26):
        n==55?S(u,.43,.77):n==56?1.-S(u,.32,.60):
        n==64?S(u,.26,.54):n==65?1.-S(u,.32,.60):0.;
    auto& g=e.Piel[0];
    const int iniV=g.V.Num(),iniI=g.I.Num();
    TelaMesa(e,vol,false);PielSana(e,vol);Cabeza(e,cuello);
    if(abrir<.002)return;
    Ventana(e,iniV,iniI,[&](V p){
        const double a=(p.X-(cuello?2.61:0.))/(cuello?12.53:21.21);
        const double b=(p.Y+(cuello?39.47:24.83))/(cuello?10.8:17.7);
        const double c=(p.Z-(cuello?18.24:22.2))/(cuello?13.8:19.7);
        return a*a+b*b+c*c-abrir*abrir;
    });
    ToraxAbierto(e,r,vol,cuello,abrir);
}
// Ayuda gráfica de carga elástica. No es un instrumento, una fuerza medida ni una
// flecha de circulación de gas. La amplitud del movimiento del pulmón se conserva.
static void CargaGrafica(D& e,double cantidad){
    if(cantidad<.015)return;
    for(int s:{-1,1}){
        for(int j=0;j<3;j++){
            const V dir=V(-s*.77,.0,-.64).GetSafeNormal();
            const V punta=V(s*(11.68-.53*j),-26.7+j*3.65,18.2-.89*j);
            const double tam=2.78*cantidad;
            const V cola=punta-dir*tam;
            const V normal=V(.64,0.,-s*.77);
            const double h=FMath::Min(tam,.95);
            e.Tubo({cola,punta},.126,Ambar,8);
            e.Tubo({punta-h*dir+.68*h*normal,punta,punta-h*dir-.68*h*normal},.149,Ambar,8);
        }
    }
}


// Cámaras y anclas. Todos los saltos a un panel más angosto conservan la escala de la escena.
// En el monitor el pequeño giro compensa el descentramiento del panel izquierdo del lector.
static Cam Plano(int n,double u){
    const Cam sala{V(-1.45,-24.9,34.7),94.,-105.,33.};
    const Cam par{V(-22.4,-47.6,41.6),57.4,-104.,26.};
    const Cam unionY{V(-13.21,-44.52,33.94),22.65,-112.,31.};
    const Cam perfil{V(-.53,-39.86,18.12),24.76,-161.,18.};
    const Cam arco{V(-20.81,-45.54,36.04),34.98,-105.,35.};
    const Cam anclaje{V(-36.8,-51.96,48.18),34.51,-92.,22.};
    const Cam monitor{Panel+V(-.93,0.,.07),36.77,-81.58,8.43};
    const Cam punto{Panel+V(-2.01,0.,1.19),32.79,-81.32,8.41};
    const Cam amplio{V(-36.93,-52.78,48.19),75.,-103.,22.};
    const V tramo=En(Rama(true),.495);
    const Cam sector{tramo,9.14,-80.,36.};
    const Cam pulmon{V(.43,-26.49,13.35),36.7,-101.,67.65};
    const Cam cercaY{V(-8.35,-44.95,31.47),24.,-97.,29.};
    const Cam perfilTorax{V(1.55,-23.61,14.85),32.,-120.,48.};
    const Cam puente{V(-20.4,-42.51,32.2),55.6,-100.,35.};
    switch(n){
        case 50:{
            const Cam campo{V(10.28,-17.1,31.47),63.25,-117.,38.};
            const Cam paso=Via(campo,sala,S(u,.01,.3));
            return Via(paso,par,S(u,.58,.98));
        }
        case 51:return Via(Via(par,unionY,S(u,.015,.4)),perfil,S(u,.455,.96));
        case 52:return Via(perfil,arco,S(u,.005,.345));
        case 53:return Via(Via(arco,anclaje,S(u,.005,.29)),Cam{monitor.Centro,monitor.Alto,-90.,9.},S(u,.28,.64));
        case 54:return Via(monitor,punto,S(u,.04,.85));
        case 55:{
            const auto vista=Via(punto,puente,S(u,.065,.41));
            return Via(vista,pulmon,S(u,.39,.945));
        }
        case 56:return Via(Via(pulmon,puente,S(u,.235,.545)),monitor,S(u,.53,.895));
        case 57:return Via(monitor,amplio,S(u,.05,.88));
        case 58:return Via(Via(amplio,monitor,S(u,.005,.31)),punto,S(u,.37,.92));
        case 60:return Via(Cam{V(-43.47,-54.11,57.92),54.,-87.,13.8},punto,S(u,.025,.412));
        case 61:return Via(Via(punto,Cam{anclaje.Centro,anclaje.Alto,-83.,22.},S(u,.29,.58)),sector,S(u,.57,.99));
        case 62:return Via(sector,Cam{tramo+V(.32,.04,.03),7.28,-75.,32.},S(u,.13,.89));
        case 63:return Via(Cam{tramo+V(.32,.04,.03),7.28,-75.,32.},Cam{tramo,14.41,-82.,36.},S(u,.12,.94));
        case 64:{
            const auto inicial=Via(Cam{tramo,14.41,-82.,36.},puente,S(u,.09,.365));
            const auto a=Via(inicial,pulmon,S(u,.34,.62));
            return Via(a,perfilTorax,S(u,.62,.99));
        }
        case 65:return Via(Via(perfilTorax,puente,S(u,.125,.375)),monitor,S(u,.36,.718));
        case 70:return Via(Cam{V(-43.6,-54.4,60.54),50.36,-92.,16.7},monitor,S(u,.035,.314));
        case 71:return Via(monitor,amplio,S(u,.19,.955));
        default:return cercaY;
    }
}
static void Hitos(D& e,int n,double u,const Aliento& r,const Cam& cam,double vol){
    auto rot=[&](V p,const TCHAR* s,int lado,double alto,uint32 c){
        e.Rotulo(p,s,lado,alto*cam.Alto,c);
    };
    const auto& ida=Rama(true);const auto& vuelta=Rama(false);
    const V dentroTubo=En(ida,.495);
    if(n==50){
        if(u<.741){
            rot(En(LineaGas(vol),.722),TEXT("Gas al abdomen"),1,-.08,Oro);
            if(u>.143)rot(Ins+Y*6.94,TEXT("Insuflador"),1,.04,Oro);
        }
        if(u>.49)rot(PuertoR(true),TEXT("Ventilador"),-1,.067,Azul);
        if(u>.635)rot(CentroY,TEXT("Circuito de respiración"),1,-.03,Ida);
    }else if(n==51){
        if(u<.48){
            rot(En(vuelta,.59),TEXT("Tubos corrugados"),-1,.083,Regreso);
            rot(CentroY,TEXT("Unión en Y"),1,.065,Ida);
            if(u>.29)rot(CentroY+4.59*Comun,TEXT("Filtro"),1,-.074,Perla);
        }else{
            if(u<.8)rot(CentroY+4.59*Comun,TEXT("Filtro"),1,.07,Perla);
            rot(En(TuboBoca(),u>.68?.531:.18),TEXT("Tubo"),1,.092,Ida);
            if(u>.69)rot(V(-.06,-34.6,11.63),TEXT("Tráquea en corte"),-1,-.061,Oro);
        }
    }else if(n==52){
        if(u<.194)rot(En(TuboBoca(),.55),TEXT("Vía respiratoria"),1,.05,Perla);
        if(u>.154){
            rot(En(ida,.608),TEXT("Hacia el pulmón"),-1,-.065,Avanza(r,true)?Ida:0xA9BEC4);
            rot(En(vuelta,.53),TEXT("Hacia el equipo"),-1,.088,Avanza(r,false)?Regreso:0xA9BEC4);
        }
        if(u>.23)rot(CentroY,TEXT("Unión en Y"),1,-.032,Perla);
    }else if(n==53&&u<.464){
        rot(PuertoR(false),TEXT("Conexión del circuito"),-1,-.084,Regreso);
        if(u>.239)rot(Panel-7.45*Z,TEXT("Monitor"),-1,.062,Ida);
    }else if(n==54||n==58||n==60||n==70){
        const double f=r.Fase;
        const bool pico=f>=.411&&f<.435;
        if(pico||f>=.452){
            const V p=Pizarra(-16.47+22.14*f,.83,-1.77+.286*(r.Presion()-5.));
            rot(p,pico?TEXT("Pico"):TEXT("Meseta"),-1,pico?.024:-.048,pico?Azul:Oro);
        }
    }else if(n==55||n==56){
        if((n==55&&u>.252&&u<.687)||(n==56&&u>.402&&u<.673))
            rot(CentroY,TEXT("Flujo detenido"),1,.031,Regreso);
        if((n==55&&u>.64)||(n==56&&u<.42)){
            rot(V(-7.1,-22.33,18.01),TEXT("Pulmón derecho"),-1,-.043,Azul);
            rot(V(7.79,-24.82,17.56),TEXT("Volumen estable"),1,.08,Ida);
        }
        if(n==56&&u>.789)rot(Pizarra(-4.7,.84,-1.77+.286*(r.Presion()-5.)),TEXT("Meseta"),-1,-.041,Oro);
    }else if(n==57||n==71){
        if(u>(n==57?.42:.51)){
            rot(PuertoR(true),TEXT("Circuito"),1,-.03,Regreso);
            rot(Panel-5.*X,TEXT("Curva ilustrada"),-1,.108,Ida);
        }
    }else if(n==61){
        if(u<.4)rot(Pizarra(-7.17,.8,5.46),TEXT("Pico"),-1,.028,Azul);
        if(u>.56)rot(dentroTubo,TEXT("Rama de entrada"),-1,.138,Ida);
    }else if(n==62||n==63){
        const bool estrecho=r.Estrecho>.07;
        rot(dentroTubo+Z*(.87-.4*r.Estrecho),estrecho?TEXT("Paso más estrecho"):TEXT("Paso inicial"),-1,.092,Azul);
        if(r.Fase>=.452)rot(En(ida,.568),TEXT("Sin flujo"),1,-.131,Oro);
    }else if(n==64||n==65){
        if(n==64&&u<.29)rot(dentroTubo,TEXT("Conducto abierto"),-1,.132,Ida);
        if((n==64&&u>.503)||(n==65&&u<.315)){
            rot(V(-11.97,-24.,17.83),TEXT("Carga del modelo"),-1,.12,Ambar);
            rot(V(7.99,-21.31,16.49),TEXT("Mismo volumen"),1,-.116,Ida);
        }
        if(n==65&&u>.723){
            rot(Pizarra(-7.17,.815,5.47),TEXT("Mismo pico"),-1,.052,Perla);
            rot(Pizarra(-4.43,.818,3.71),TEXT("Dos mesetas"),-1,-.096,Ambar);
        }
    }
}
} // VentQ

// Para las panorámicas ajenas a esta unidad. La mesa y la cabeza pertenecen al llamador.
static void EstacionRespiratoria(D& e,Toma& q,int n,double u,double t,bool primerPlano){
    const int anterior=e.Capa;e.Capa=0;
    VentQ::Maquina(e,q,n,u,Medir(n,u,t),primerPlano);
    e.Capa=anterior;
}
static Cam Ventilacion(D& e,Toma& q,int n,double u,double t){
    const int anterior=e.Capa;e.Capa=0;
    const Aliento r=Medir(n,u,t);
    const double vol=Control(n,u).Vol;
    const Cam cam=VentQ::Plano(n,u);
    FondoSala(e);
    VentQ::Paciente(e,n,u,r,vol);
    if(n==50)GasSala(e,q,n,u,t,vol,false);
    VentQ::Maquina(e,q,n,u,r,n!=50||u>.62);
    if(n==64||n==65)VentQ::CargaGrafica(e,r.Carga*(n==64?S(u,.412,.587):1.-S(u,.278,.44)));
    VentQ::Hitos(e,n,u,r,cam,vol);
    e.Capa=anterior;
    return cam;
}
} // AstraQuirofano
