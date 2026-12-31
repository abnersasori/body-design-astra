// Frases 66 a 68. Las marcas doradas ilustran el paso neto de CO₂.
// No cuentan moléculas, no son burbujas y no estiman un tiempo de tránsito.
namespace AstraQuirofano {
namespace IntercambioQ {
constexpr uint32 Huella=0xFFCF70,Suero=0x78273A,Celeste=0x86CFF3;

// Borde inferior de la séptima capa del corte de AstraPuertoQ, a la derecha del puerto.
static V Revestimiento(double x,double vol){
    const double a=S(x,0.,1.)*(1.-S(x,2.1,9.8));
    const double d=5.32*(1.-.48*S(x,5.42,14.8))+.061*a*std::sin(5.32*.42+x*3.41)
        +.032*std::sin(7.87*x+5.32*.77);
    return PielP(x,0.,vol,-d+.02*std::sin(5.32*6.31));
}
static Cam Pared(D& e,double u,double t,double vol){
    const V objetivo=Revestimiento(3.88,vol);
    ParedSeccion(e,vol,.99,1.,true);
    Canula(e,Puerto(vol),true);
    Anatomia a;a.Mesa=true;a.Tiempo=t;
    a.Pieza(e,2057,0xB66959);a.Pieza(e,2065,0xB47965);
    for(int k=2099;k<=2121;++k)a.Pieza(e,k,0xB9715F,.86);
    // La serosa se prolonga hacia el fondo desde el mismo labio del corte.
    const double avance=S(u,.042,.197);
    for(double signo:{-1.,1.}){
        Tela(e.Piel[0],124,18,[&](double i,double j){
            const double x=.752*.99+i*16.;
            V p=Revestimiento(x,vol);p.X*=signo;
            p.Y=-j*6.4;p.Z+=Nivel(p.X,p.Y,vol)-Nivel(p.X,0.,vol);
            return p;
        },[&](double i,double j,V p){
            return Ton(C(0xD49382),.91-.38*j+.051*std::cos(4.*p.X+3.*p.Y));
        },signo<0.);
    }
    Puntos labio;
    for(int i=0;i<=90;i++)labio.Add(Revestimiento(L(2.34,5.28,i/90.),vol)+.014*Y+.021*Z);
    e.Tubo(labio,.024,0xF1BB9F,7);
    if(avance>.001){
        Puntos trazo;
        for(int i=0;i<=32;++i)trazo.Add(En(labio,.12+.71*avance*i/32.)+.009*Y);
        e.Tubo(trazo,.031,Huella,8);
    }
    const Cam cam=Via({V(1.26,0.,objetivo.Z-1.4),16.6,-101.,-6.},
                      {objetivo,2.24,-91.,-8.},S(u,.012,.241));
    e.Rotulo(En(labio,.55),TEXT("Peritoneo parietal"),1,cam.Alto*.12,Huella);
    if(u<.117)e.Rotulo(Puerto(vol)-5.38*Z,TEXT("Entrada del gas"),-1,-.068*cam.Alto,Celeste);
    return cam;
}

// Corte local ampliado. Un paso de la retícula representa unos 3,5 µm.
// El mismo sistema de coordenadas guía pared, plasma, hematíes y marcadores.
struct CorteFino{
    bool Alveolo;
    double Reloj,Expansion;
    double Borde(double x)const{
        if(Alveolo)return .16*std::cos(.76*x+.7)-.27*Expansion+.022*std::sin(2.4*x);
        return .105*std::sin(1.25*x)+.046*std::cos(2.1*x-.46);
    }
    double EjeVaso(double x)const{
        return Borde(x)+(Alveolo?1.53+.08*std::cos(.94*x):2.91+.17*std::sin(.85*x+.4));
    }
    V EnVaso(double x,double y=0.,double z=0.)const{return V(x,y,EjeVaso(x)+z);}
    void Matriz(D& e)const{
        auto& g=e.Piel[0];
        const FColor base=C(Alveolo?0xB36165:0xC98272);
        Tela(g,118,25,[&](double i,double j){
            const double x=L(-19.,19.,i);
            const double z=Borde(x)+.011+j*10.;
            return V(x,-.38-.12*std::sin(x+6.*j)-1.26*G((z-EjeVaso(x))/1.54),z);
        },[&](double i,double j,V p){
            const double d=FMath::Abs(p.Z-EjeVaso(p.X));
            return Ton(base,(.92-.45*G(d/1.57)-.31*S(j,.45,1.))*
                (1.+.072*std::sin(p.X*3.13+p.Z*6.9)+.037*std::cos(p.X*5.46-p.Z*3.1)));
        },true);
        // Fibras del estroma que se desvían alrededor de la pared capilar.
        for(int k=0;k<25;k++){
            if(Alveolo&&k<8)continue;
            const double centro=18.*(H(409+k)-.5);
            Puntos fibra;
            for(int i=0;i<=31;i++){
                const double x=centro+L(-3.5,3.5,i/31.);
                const double z=k<8?L(Borde(x)+.58,EjeVaso(x)-1.32,(k+.4)/8.):
                    EjeVaso(x)+1.41+.196*(k-8);
                fibra.Add(V(x,-.185+.047*std::sin(2.36*x+k),z+.09*std::cos(1.8*x+k)+.023*std::sin(6.45*x+k)));
            }
            e.Tubo(fibra,.031+.022*H(k+10),k%3?0xDA9782:0xB56965,5);
        }
        // Revestimiento continuo con células aplanadas y núcleos apoyados en la lámina.
        const double paso=Alveolo?4.7:3.25;
        const double h=Alveolo?.142:.49;
        for(int k=-5;k<=5;k++){
            const double a=paso*(k-.5+.125*std::sin(3.8*k));
            const double b=paso*(k+.5+.125*std::sin(3.8*(k+1)));
            auto superficie=[&](double i,double j){
                const double x=L(a,b,i), f=std::sin(i*.5*Tau);
                return V(x,.032+.107*f-.07*std::cos(Tau*j),Borde(x)+j*h*(.78+.34*f));
            };
            Tela(g,22,8,superficie,[&](double i,double j,V p){
                const double separacion=.62+.38*S(i,0.,.074)*(1.-S(i,.935,1.));
                return Ton(C(k%2?0xF0B396:0xEFA788),separacion*(1.-.28*j+.08*std::sin(i*Tau)));
            },true);
            Tela(g,22,6,[&](double i,double j){
                V p=superficie(i,0.);p.Y-=4.2*j;p.Z+=.036*std::sin(j*Tau+i)*j;
                return p;
            },[&](double i,double j,V p){return Ton(C(0xEDB699),(.82-.43*j)*(.87+.13*std::sin(.5*Tau*i)));});
            if(!Alveolo||k%2){
                const V p=superficie(.51,.51);
                e.Bola(p+Y*.052,V(.475,.108,Alveolo?.068:.139),0x8C525D,
                       FRotator(3.2*std::cos(2.7*k),0.,0.),12);
            }
            Puntos lamina;
            for(int i=0;i<=22;i++)lamina.Add(superficie(i/22.,.98)+.055*Y);
            e.Tubo(lamina,Alveolo?.023:.039,0xF7CFAC,6);
        }
    }
    void Vaso(D& e)const{
        auto& g=e.Piel[0];
        // Hemicilindro abierto hacia la cámara. Solo se retira la mitad anterior.
        Tela(g,104,18,[&](double i,double j){
            const double x=L(-17.,17.,i),a=UE_DOUBLE_PI*j;
            return EnVaso(x,-1.16*std::sin(a),-1.16*std::cos(a));
        },[&](double i,double j,V p){return Ton(C(Suero),.79+.43*std::sin(UE_DOUBLE_PI*j));},true);
        for(double signo:{-1.,1.}){
            Tela(g,144,6,[&](double i,double j){
                const double x=L(-17.,17.,i);
                return EnVaso(x,.095+.119*std::sin(j*UE_DOUBLE_PI),signo*(1.14+.197*j));
            },[&](double i,double j,V p){
                return Ton(C(0xDC8074),.72+.24*std::sin(j*UE_DOUBLE_PI)+.09*std::cos(p.X*2.41));
            },signo>0.);
            for(int k=-5;k<=5;k++){
                const double x=2.8*k+.32*signo+.54*H(k+27);
                const double pend=std::atan2(EjeVaso(x+.1)-EjeVaso(x-.1),.2);
                e.Bola(EnVaso(x,.19,signo*1.245),V(.42,.102,.125),0x984356,
                       FRotator(FMath::RadiansToDegrees(pend),0.,0.),12);
            }
        }
        for(int i=0;i<14;++i){
            const double x=L(-15.4,15.4,Frac(i/14.+.092*Reloj));
            const double giro=.97*x+Reloj*.45;
            e.Hematie(EnVaso(x,.016*std::sin(giro),.069*std::cos(giro)),.887,
                      Alveolo?L(.34,.87,S(x,-3.,4.)):.43,
                      FRotator(27.*std::sin(giro),14.*std::cos(giro),59.+21.*std::cos(giro*.74)));
        }
    }
    // Cada marca se conserva a través de la interfaz. En plasma la velocidad
    // longitudinal coincide con la de los hematíes. La oscilación es ilustrativa.
    V Transporte(int k,double f)const{
        const double a=6.32*(H(177+k)-.5),b=Tau*H(272+k);
        const double paso=S(f,.21,.74);
        const double sangre=Alveolo?1.-paso:paso;
        const double ruido=std::sin(17.*f+b)+.46*std::cos(33.*f-b);
        const double viaje=Alveolo?FMath::Min(0.,f-.21):FMath::Max(0.,f-.74);
        const double x=a+viaje*2.8336*(Alveolo?2.83:6.52)+.173*ruido*(1.-sangre);
        const double aire=Borde(x)-.26-(1.-S(Alveolo?1.-f:f,.0,.39))*(1.15+1.71*H(k+30));
        const double z=L(aire,EjeVaso(x)-.48+.22*std::cos(b),sangre)+.092*ruido*(1.-sangre);
        return V(x,.35+.57*S(sangre,.54,.89)+.039*std::sin(b),z);
    }
    void Huellas(D& e,double u)const{
        for(int k=0;k<19;k++){
            // En el abdomen la primera llegada se demora hasta hablar de la sangre.
            const double f=Alveolo?Frac(.35336*Reloj+H(922+k)):
                (u-.269-(k?.295*H(192+k):0.))*(11.421875/6.52);
            if(f<=.002||f>=.998)continue;
            const double r=(.072+.024*H(672+k))*S(f,.0,.066)*(1.-S(f,.895,1.));
            if(r<.004)continue;
            const V p=Transporte(k,f);
            const V dir=(Transporte(k,f+.016)-Transporte(k,f-.016)).GetSafeNormal();
            e.Bola(p,V(r,r,r),Huella,FRotator::ZeroRotator,8);
            for(double lado:{-1.,1.}){
                const double rr=.675*r;
                e.Bola(p+dir*(lado*1.34*r),V(rr,rr,rr),0xFFE7BB,FRotator::ZeroRotator,6);
            }
        }
    }
};

static Cam Detalle(D& e,double u,double t,const Aliento& r,bool alveolo){
    const int primero=e.Piel[0].V.Num(),etiqueta=e.Rotulos.Num();
    const CorteFino f{alveolo,t,r.Volumen()};
    f.Matriz(e);f.Vaso(e);f.Huellas(e,u);
    // Zona aérea. En el detalle alveolar el tabique se desplaza con la expansión.
    Tela(e.Piel[0],48,12,[&](double i,double j){
        const double x=L(-21.,21.,i);
        return V(x,-4.55+.16*std::cos(.4*x),f.Borde(x)+.12-11.*j);
    },[&](double i,double j,V p){
        return Ton(C(alveolo?0x31576A:0x4B3542),.82-.62*j+.12*std::cos(p.X*.49+j*4.7));
    });
    if(alveolo){
        e.Rotulo(f.EnVaso(3.6,.12,.95),TEXT("Capilar pulmonar"),-1,-.88,Coral);
        e.Rotulo(V(-2.64,.13,f.Borde(-2.64)),TEXT("Pared del alvéolo"),1,.81,Verde);
        if(u>.402)e.Rotulo(V(2.03,-4.43,-1.75),TEXT("Aire alveolar"),-1,.74,Celeste);
    }else{
        e.Rotulo(V(-3.08,.19,f.Borde(-3.08)+.12),TEXT("Peritoneo"),-1,-.39,Perla);
        if(u>.313&&u<.787){
            const double etapa=FMath::Clamp((u-.269)*(11.421875/6.52),.043,.91);
            const V p=f.Transporte(0,etapa);
            e.Rotulo(p,p.Z<f.Borde(p.X)?TEXT("CO₂ en la cavidad"):TEXT("CO₂ disuelto"),1,-1.07,Huella);
        }
        if(u>.592)e.Rotulo(f.EnVaso(2.74,.19,1.19),TEXT("Capilar de la pared"),1,.69,Coral);
        if(u>.742)e.Rotulo(f.EnVaso(-2.31,.12,.36),TEXT("Sangre en movimiento"),-1,.83,Azul);
    }
    // En el pulmón se gira el corte completo alrededor de Y. El aire queda arriba.
    constexpr double cm=.00035;
    const V orientacion=alveolo?V(-1.,1.,-1.):V(1.,1.,1.);
    auto& g=e.Piel[0];
    for(int i=primero;i<g.V.Num();i++){
        g.V[i]=g.V[i]*orientacion*cm;g.N[i]=g.N[i]*orientacion;
    }
    for(int i=etiqueta;i<e.Rotulos.Num();i++){
        auto& a=e.Rotulos[i];a.Ancla=a.Ancla*orientacion*cm;a.Altura*=cm;
    }
    if(alveolo)return Via({V(0.,0.,-.72)*cm,9.4*cm,-84.,6.},
                        {V(.43,0.,-.18)*cm,7.56*cm,-93.,4.},S(u,.292,.571));
    return Via({V(.23,0.,.59)*cm,10.75*cm,-91.,-8.},
               {V(.06,0.,1.84)*cm,8.61*cm,-82.,-3.},S(u,.328,.932));
}

// Gasómetro de bancada. La muestra se apoya en dos cunas y la boquilla
// encastra en el módulo de lectura. La pantalla compara datos publicados.
static void Muestra(D& e,double u){
    const double a=S(u,.042,.25);
    const V p(-3.1,12.54,5.24);
    auto punto=[&](double x){return p+X*x;};
    Bisel(e,V(-7.83,11.37,2.69),V(11.25,4.47,.56),.37,0x567A89);
    Bisel(e,V(-7.83,11.38,3.29),V(10.91,4.13,.13),.12,0xA5C0C8);
    for(double x:{-9.71,-2.28}){
        Bisel(e,punto(x)-1.38*Z,V(.59,1.47,.56),.21,0x3D6D7B);
        Aro3(e,punto(x),X,1.18,.18,0x558F9C,22,7,UE_DOUBLE_PI, Tau);
    }
    Bisel(e,V(.37,10.76,5.56),V(2.86,3.68,2.63),.53,0x355564);
    Bisel(e,V(.37,14.29,5.56),V(2.48,.26,2.23),.24,0x162C3D);
    Eje(e,punto(-.32),punto(.83),.93,0xA1C2C9,22);
    Eje(e,punto(-1.38),punto(.14),.47,0xDDBDA1,18);
    Aro3(e,punto(-.23),X,.69,.14,0x33BEB1,24,8);
    // Sección longitudinal de la jeringa. El frente retirado deja ver la muestra.
    auto& g=e.Piel[0];
    Lado(g,punto(-11.1),punto(-1.16),1.05,1.05,0xCDE4E7,28,.24*Tau,.76*Tau);
    Lado(g,punto(-11.1),punto(-1.16),.937,.937,0x8AA6AE,28,.24*Tau,.76*Tau,true);
    for(double z:{-1.,1.})e.Tubo({punto(-11.1)+Z*z,punto(-1.16)+Z*z},.069,0xC5DDE1,7);
    const double tope=L(-8.65,-6.82,a);
    Eje(e,punto(tope),punto(-1.16),.928,0xA32A34,22);
    Eje(e,punto(-1.16),punto(-.81),1.02,0xD2E3DF,22,.37);
    Eje(e,punto(tope-.74),punto(tope),.933,0x283B48,20);
    for(double x:{tope-.64,tope-.13})Aro3(e,punto(x),X,.914,.067,0x152936,22);
    Eje(e,punto(tope-5.8),punto(tope-.68),.437,0xCFDFDE,12);
    Eje(e,punto(tope-5.9),punto(tope-5.64),1.27,0xADBFBF,22);
    Bisel(e,punto(-11.12),V(.163,1.85,1.11),.14,0xCBDBDA);
    for(int i=0;i<28;i++){
        const V v=punto(-1.72-i*.29)+.078*Y+.989*Z;
        e.Tubo({v,v+.007*Y-Z*(i%5?.16:.31)},.022,0x34566A,5);
    }
    // Circuito de muestra detrás de la ventana del lector.
    const auto canal=Curva({V(-1.96,14.59,5.24),V(-.84,14.59,5.24),V(-.58,14.59,4.26),
                            V(.46,14.59,4.26),V(.82,14.59,6.68),V(2.34,14.59,6.68)},7);
    e.Tubo(canal,.149,0x859FA8,8);
    if(a>.001){
        Puntos muestra;
        for(int j=0;j<=40;j++)muestra.Add(En(canal,a*j/40.)+.049*Y);
        e.Tubo(muestra,.138,0xCB494C,8);
    }
    for(double x:{-.83,1.47})Bisel(e,V(x,14.66,7.19),V(.41,.079,.12),.069,
                                     a<.973?0x667A83:0x76E3BA);
}

static FString Decimal(double valor){
    return FString::Printf(TEXT("%.1f"),valor).Replace(TEXT("."),TEXT(","));
}
static Cam Analizador(D& e,Toma& q,double u,const Aliento& r){
    // Patas bajo la carcasa y encimera continua bajo el dispositivo.
    Bisel(e,V(0.,0.,-1.76),V(92.,45.,1.76),1.13,0x719199);
    e.Caja(V(0.,-42.,26.),V(130.,1.,73.),0x294856);
    for(double x:{-15.8,15.8})for(double y:{-6.82,6.82})
        Eje(e,V(x,y,0.),V(x,y,1.36),1.42,0x243A45,18);
    Bisel(e,V(0.,0.,4.91),V(19.57,9.42,3.82),1.34,0x496677);
    Bisel(e,V(0.,0.,16.71),V(19.43,9.26,9.27),1.57,0xD2DAD7);
    Bisel(e,V(0.,9.34,16.89),V(17.65,.72,7.96),.68,0x2B414D);
    Bisel(e,V(0.,10.09,16.89),V(16.89,.16,7.39),.146,0x0F2331);
    for(int s:{-1,1})for(int k=0;k<13;k++)
        Bisel(e,V(19.42*s,-5.37+.81*k,15.28),V(.08,.158,3.06),.068,0x56707C,1);
    for(int j=0;j<10;j++)Bisel(e,V(9.24+.62*j,9.47,4.74),V(.13,.09,1.41),.074,0x243947,1);
    Eje(e,V(5.64,9.25,4.74),V(5.64,9.86,4.74),1.2,0x263E4B,28);
    Aro3(e,V(5.64,9.9,4.74),Y,.714,.089,0x7AD9C9,26);
    Muestra(e,u);
    const Cam cam=Via({V(-4.38,10.84,11.8),33.4,-77.5,12.},
                      {V(0.,10.31,16.89),21.09,-90.,1.2},S(u,.176,.454));
    if(u<.273)e.Rotulo(V(-7.47,13.41,5.22),TEXT("Muestra arterial"),-1,1.61,Coral);
    if(u<.2)e.Rotulo(V(2.64,14.31,6.74),TEXT("Lector de gases"),1,-1.15,Verde);
    auto pantalla=[](double x,double z){return V(x,10.48,z);};
    q.Texto(pantalla(0.,22.37),TEXT("PaCO₂   ·   mmHg"),Perla,17.6);
    if(u>.239)q.Texto(pantalla(0.,11.19),TEXT("Medias   ·   Sümer y cols.   ·   Grupo C   ·   n = 30"),Azul,12.9);
    for(int j=0;j<2;j++){
        const double z=j?14.92:19.03;
        const double valor=Sim::Datos[j?r.Toma:0].CO2.Media;
        const bool visible=u>=(j?.662:.422);
        const bool foco=visible&&(j==1||u<.662);
        const uint32 color=j?Huella:Verde;
        Bisel(e,V(0.,10.28,z-.024),V(15.52,.095,1.77),.079,foco?0x1A4052:0x142F40,1);
        if(u>.254)q.Texto(pantalla(-14.45,z+.36),j?TEXT("10 min con gas"):TEXT("Antes del gas"),Perla,14.7,0);
        if(visible){
            q.Texto(pantalla(13.96,z+.29),Decimal(valor),color,21.6,2);
            // Escala común desde cero. Cada marca se revela en su valor final.
            Bisel(e,V(-2.31,10.399,z-1.014),V(12.08,.031,.152),.022,0x3D5C67,1);
            const double ancho=24.16*valor/60.;
            Bisel(e,V(-14.39+.5*ancho,10.439,z-1.014),V(ancho*.5,.021,.134),.017,color,1);
        }
    }
    return cam;
}

// La referencia es el propio atlas, visto de frente. En los cortes se
// conservan las posiciones de los vértices y se interpolan las aristas.
template<class Distancia>
static void Abrir(M& g,int inicio,int indice,Distancia dist){
    const int fin=g.V.Num();
    TArray<double> lados;lados.Reserve(fin-inicio);
    for(int k=inicio;k<fin;k++){
        const double d=dist(g.V[k]);lados.Add(d);
        if(d>-.69&&d<=0.)g.C[k]=Mez(g.C[k],C(0xE89983),.48*S(d,-.69,0.));
    }
    auto cruce=[&](int i,int j,double a,double b){
        const double f=a/(a-b);
        const V v=L(g.V[i],g.V[j],f),n=L(g.N[i],g.N[j],f).GetSafeNormal();
        const FColor c=Mez(Mez(g.C[i],g.C[j],f),C(0xF6B18E),.43);
        const int id=g.V.Num();g.Vertice(v,n,c);return id;
    };
    // Trabajar con el orden ya almacenado en FAstraPiel, sin invertirlo otra vez.
    const int ultimo=g.I.Num();
    TArray<int32> caras;caras.Reserve(ultimo-indice);
    for(int i=indice;i<ultimo;i+=3){
        int borde[4],num=0;
        for(int j=0;j<3;++j){
            const int a=g.I[i+j],b=g.I[i+(j+1)%3];
            const double da=lados[a-inicio],db=lados[b-inicio];
            if(da<=0.)borde[num++]=a;
            if((da<0.&&db>0.)||(da>0.&&db<0.))borde[num++]=cruce(a,b,da,db);
        }
        for(int j=2;j<num;++j){
            caras.Add(borde[0]);caras.Add(borde[j-1]);caras.Add(borde[j]);
        }
    }
    g.I.SetNum(indice,EAllowShrinking::No);g.I.Append(caras);
}

// Focos sobre las superficies reales. El orden de las cámaras es narrativo.
// La iluminación identifica un territorio y no codifica una saturación.
static Cam Recorrido(D& e,double u,double t,const Aliento& r,double vol){
    const bool resumen=u>=.59;
    Anatomia a;a.Tiempo=t;a.Latido=.9;a.Aliento=r.Volumen();a.Distension=vol;
    auto& g=e.Piel[0];
    const auto pulso=[&](double v,double ancho){
        return G((u-v)/ancho);
    };
    const bool exhala=r.Fase>=.59&&r.Fase<.986;
    const double aire=S(r.Fase,.59,.986);
    const double sube=resumen?Frac(t*.52):S(u,.0,.13);
    const double retorno=resumen?.59:1.-S(u,.121,.181);
    const double rama=resumen?.53:S(u,.147,.288);
    // La vista anterior recorta únicamente el tejido que tapa el hilio,
    // la desembocadura de la cava y los vasos del lado izquierdo del atlas.
    auto abertura=[](V v){
        const double x=(v.X-.62)/7.16,z=(v.Z-46.4)/7.51;
        const double profundidad=1.-x*x-z*z;
        return FMath::Min(v.Y+3.84,profundidad*5.);
    };
    auto org=[&](int id,uint32 tono,double luz,bool abrir){
        const int ini=g.V.Num(),ind=g.I.Num();
        a.Pieza(e,id,tono,luz);
        if(abrir)Abrir(g,ini,ind,abertura);
    };
    org(2242,0xAF6869,.84,true);org(2243,0xAB5B5E,.84,true);
    org(2244,0x914F57,.8,true);org(2245,0xC87370,.94,true);org(2246,0xA85D64,.83,true);
    {
        const int ini=g.V.Num(),ind=g.I.Num();
        a.Pieza(e,431,0xAB7668,.81);
        Abrir(g,ini,ind,[](V v){
            return FMath::Min(4.61-FMath::Abs(v.X+1.29),v.Y+.16);
        });
    }
    // Un ancla se elige entre los vértices de la pieza dibujada. Se da
    // preferencia a la superficie que mira al lector, junto al punto de interés.
    auto destacar=[&](int id,uint32 tono,V foco,double fuerza,double radio,V objetivo){
        const int ini=g.V.Num();
        a.Pieza(e,id,tono,.96);
        V ancla=objetivo;double mejor=1.e12;
        for(int i=ini;i<g.V.Num();i++){
            const V p=g.V[i],d=p-foco,b=p-objetivo;
            const double distancia=(d.X*d.X+d.Z*d.Z+.038*d.Y*d.Y)/(radio*radio);
            const double aux=b.X*b.X+b.Z*b.Z+.063*b.Y*b.Y-.153*p.Y;
            if(aux<mejor){mejor=aux;ancla=p;}
            if(distancia<7.15)g.C[i]=Mez(g.C[i],C(Huella),.97*fuerza*std::exp(-distancia));
        }
        return ancla;
    };
    org(2052,0x789EA6,.76,false);
    const V bronquio=destacar(1963,0x6997A6,V(L(6.1,.6,aire),-2.,L(47.2,50.71,aire)),
                              exhala?.89:0.,1.58,V(4.67,-1.5,47.02));
    const V cavaFoco(-1.4,1.67,L(28.6,41.13,sube));
    const V cava=destacar(1675,0x516DA8,cavaFoco,retorno,2.58,V(-1.7,2.47,35.98));
    destacar(1758,0x506DA6,cavaFoco,retorno,2.58,V(-1.21,2.,29.14));
    org(1952,0x903F4A,.85,false);
    org(1258,0xB2574B,.78,false);
    org(1236,0x476992,.91,false);
    const V aur=destacar(1953,0xA75259,V(-1.84,4.28,L(41.3,44.09,S(u,.09,.14))),
                           resumen?.39:pulso(.128,.041),2.1,V(-2.54,4.91,44.8));
    const V vd=destacar(1945,0xA74543,V(L(.24,2.63,S(u,.136,.208)),5.93,L(43.52,47.78,S(u,.159,.213))),
                          resumen?.38:pulso(.173,.041),2.04,V(1.61,6.62,43.42));
    destacar(2140,0x5378A9,V(2.59,3.68,L(47.5,50.31,S(u,.172,.227))),
             resumen?.48:pulso(.209,.037),1.67,V(2.47,4.21,48.66));
    const V ap=destacar(1183,0x557AAF,V(L(2.7,7.41,rama),-1.21,50.63-5.07*rama*rama),
                        resumen?.61:S(u,.18,.226),2.31,V(5.23,-.59,49.53));
    const int ini=g.V.Num(),ind=g.I.Num();
    a.Pieza(e,2054,0x7AA8B1,.98);
    // La ventana en tráquea descubre el flujo ilustrado, con
    // el centro de los anillos alineado con el eje del atlas a cada altura.
    auto centroY=[](double z){return FMath::Min(.18,-1.34+.192*(z-52.));};
    Abrir(g,ini,ind,[&](V v){
        return FMath::Min3(v.Y-centroY(v.Z)-.15,v.Z-52.09,61.15-v.Z);
    });
    const auto ejeAire=[&](double z){return V(-.114,centroY(z),z);};
    const Puntos via=Curva({ejeAire(52.27),ejeAire(54.43),ejeAire(57.26),ejeAire(60.85)},8);
    // El fondo ocupa la pared posterior del corte y deja libre la luz
    // donde avanzan las marcas. El cambio de dirección sigue la carina.
    Tela(g,14,28,[&](double i,double j){
        const double angulo=UE_DOUBLE_PI*i;
        return En(via,j)-.61*std::cos(angulo)*X-.67*std::sin(angulo)*Y;
    },[&](double i,double j,V p){
        return Ton(C(0x31536A),.71+.25*std::cos(Tau*i)+.063*std::cos(11.*p.Z));
    },true);
    if(exhala){
        const double intensidad=S(aire,.0,.073)*(1.-S(aire,.91,1.));
        if(intensidad>.012)Flechas(e,via,aire*.667,.347*intensidad,Huella,3,.114,.886);
    }
    // La cámara pasa del retorno venoso al corazón y a la bifurcación. Al
    // regresar del alvéolo se ven a la vez el aporte y la vía espiratoria.
    const Cam amplia={V(.0,1.31,44.7),39.96,-92.,2.};
    const Cam cerca={V(.34,2.78,44.74),19.72,-96.,5.1};
    const Cam hilio={V(4.23,-.45,48.15),15.86,-86.,2.};
    Cam cam;
    if(resumen){
        cam=Via({V(1.74,-.41,52.65),23.04,-86.,2.},amplia,S(u,.634,.923));
        e.Rotulo(ejeAire(57.88)+.41*Y,exhala?TEXT("CO₂ en la espiración"):TEXT("Tráquea"),-1,.047*cam.Alto,exhala?Huella:Celeste);
        if(u<.813)e.Rotulo(bronquio,TEXT("Bronquio"),1,-.051*cam.Alto,Celeste);
        if(u>.822){
            e.Rotulo(cava,TEXT("Retorno venoso"),-1,-.034*cam.Alto,Azul);
            e.Rotulo(ap,TEXT("Hacia el pulmón"),1,-.063*cam.Alto,Verde);
        }
    }else{
        cam=Via(Via(amplia,cerca,S(u,.0,.157)),hilio,S(u,.172,.295));
        if(u<.129)e.Rotulo(cava,TEXT("Vena cava inferior"),-1,-.022*cam.Alto,Azul);
        if(u>.068&&u<.198)e.Rotulo(aur,TEXT("Aurícula derecha"),-1,.072*cam.Alto,Huella);
        if(u>.114&&u<.216)e.Rotulo(vd,TEXT("Ventrículo derecho"),1,-.082*cam.Alto,Coral);
        if(u>.18)e.Rotulo(ap,TEXT("Arteria pulmonar"),1,.083*cam.Alto,Azul);
    }
    return cam;
}
} // IntercambioQ

static Cam Intercambio(D& e,Toma& q,int n,double u,double t){
    const int capa=e.Capa;e.Capa=0;
    const Aliento r=Medir(n,u,t);
    Cam cam;
    if(n==66){
        cam=u<.241?IntercambioQ::Pared(e,u,t,Control(n,u).Vol):
            IntercambioQ::Detalle(e,u,t,r,false);
    }else if(n==67){
        cam=IntercambioQ::Analizador(e,q,u,r);
    }else{
        cam=u>=.295&&u<.59?IntercambioQ::Detalle(e,u,t,r,true):
            IntercambioQ::Recorrido(e,u,t,r,Control(n,u).Vol);
    }
    e.Capa=capa;return cam;
}
} // AstraQuirofano
