// De la pelvis segmentada a una isla eritroblástica. Las tres escalas comparten un
// centro de interés. Cada cambio de unidad se anuncia antes de interpretar detalles.
static const V NucleoCelula(-1.53,-.27,.69),Poro(1.37,.04,.69),RibosomaCitoplasma(3.91,.15,-.39);
static const FToma IslaFinal{Cero,27.,-100.,7.};
void FVisor::Isla(double u,bool mostrarOtras)
{
    if(mostrarOtras)
    {
        // Al fondo, cordones de tejido y trabéculas que rodean el nicho.
        for(int k=0;k<13;++k)
        {
            const double a=2.*Pi*k/13.;
            const double d=27.+7.*Semilla(k);
            TArray<V> hebra;
            for(int i=0;i<19;++i)
            {
                const double b=a+i*.045;
                const double z=d+3.*FMath::Sin(i*.38+k*12.);
                hebra.Emplace(FMath::Cos(b)*z,-21.+7.*FMath::Sin(i*.3+k),FMath::Sin(b)*z*.78);
            }
            Dibujo.Tubo(hebra,1.4+1.5*Semilla(7+k),k%3==0?0xB38969:0xCA9F78,16);
        }
        for(int k=0;k<61;++k)
        {
            const double a=2.*Pi*Semilla(27+k);
            const double d=18.+31.*Semilla(39+k);
            const V c(d*FMath::Cos(a),-10.-18.*Semilla(91+k),d*.79*FMath::Sin(a));
            const double r=2.4+2.8*Semilla(58+k);
            if(k%5==2)Globulo(c,r*.7,.3,FRotator(18.,16.+k*7.,-59.));
            else
            {
                Dibujo.Bola(c,V(1.,1.,.90)*r,k%3==0?0x934F6A:k%2==0?0xA67075:0x915D75,FRotator::ZeroRotator,14);
                Bola(c+V(-.17,.68,.08)*r,.49*r,0x513965,10);
            }
        }
        // El macrófago central se extiende entre los precursores cercanos.
        const V macro(-6.9,-10.2,-1.3);
        Dibujo.Bola(macro,V(10.4,6.2,9.6),0xC98A58,FRotator(0.,0.,-12.),36);
        Bola(macro+V(0.,4.,.28),4.24,0x804763,24);
        for(int j=0;j<9;++j)
        {
            const double a=2.*Pi*j/9.+.24;
            const V v(FMath::Cos(a),0.,FMath::Sin(a));
            const V w(v.Z,0.,-v.X);
            TArray<V> brazo;
            for(int i=0;i<=10;++i)
            {
                const double p=i*.1;
                brazo.Add(macro+v*(5.+9.*p)+w*(1.14*FMath::Sin(4.*p+j))+
                    Yp(2.+2.7*p+1.6*FMath::Cos(a)));
            }
            Dibujo.Tubo(brazo,1.17,0xB97958,12);
            Bola(brazo.Last(),1.16,0xD4925D,14);
        }
        const V centros[]={V(-12.,-1.,4.2),V(-5.7,-2.7,10.8),V(6.2,-5.8,9.2),V(10.,-5.,-.46),
          V(5.6,-4.9,-10.),V(-5.,-1.4,-10.2),V(-14.2,-3.1,-6.8),V(-19.,-7.,1.6)};
        for(int j=0;j<8;++j)
        {
            const V c=centros[j]+Z(.12*FMath::Sin(j+u*4.));
            const double r=4.45+.64*Semilla(9+j);
            Corte(c,V(r,r*.89,r*.96),j%2==0?0xD47379:0xC87287,0x844663,.33,24);
            Bola(c+V(-.48,.11,.51),r*.595,j%3==0?0x65458D:0x995C9F,22);
        }
    }
    const double apertura=.305+.115*Suave(u,.00,.21);
    Corte(Cero,V(7.22,6.02,6.85),0xF0776C,0xA24563,apertura,60);
    Corte(NucleoCelula,V(2.93,2.84,2.91),0x966BCF,0x4C356F,.355*Suave(u,.08,.23),48);
    for(int j=0;j<4;++j)
    {
        const V p[]={V(-2.3,-.7,-3.99),V(2.83,-.53,3.20),V(-4.78,-.92,-1.75),V(2.,-1.15,-3.13)};
        Mitocondria(p[j],j==0?1.22:.89,FRotator(7.*j-19.,-3.,13.*j-9.));
    }
    for(int j=0;j<110;++j)
    {
        const V v(13.*(Semilla(j+23)-.5),7.4*(Semilla(j+97)-.63),12.1*(Semilla(j+48)-.5));
        if(v.Length()>5.94||(v-NucleoCelula).Length()<3.50||(v-RibosomaCitoplasma).Length()<1.21)continue;
        Bola(v,.07+.07*Semilla(j+36),j%3==0?0xD4A9D2:0xDB8F84,7);
    }
}
void FVisor::Origen()
{
    if(U<.635)
    {
        const V z=NormalAla,x=V(z.Y,-z.X,0.).GetSafeNormal(),y=(x^z).GetSafeNormal();
        const V centro=AlaIliaca-z*.17;
        const FToma inicio{V(0.,-.45,-.18),22.,-106.,9.};
        const FToma conjunto{V(1.6,-.30,1.),19.2,-82.,7.};
        const FToma detalle{centro,5.60,-37.4,11.7};
        const FToma umbral{centro+z*.087,.693,-37.4,11.7};
        Camara=U<.241?inicio.Hacia(conjunto,Suave(U,.0,.241)):
          U<.451?conjunto.Hacia(detalle,Suave(U,.241,.451)):detalle.Hacia(umbral,Suave(U,.451,.635));
        const bool abierto=U>=.401;
        if(U<.43)for(int j=P_Coxal1;j<=P_Coxal6;++j)Pieza(j);
        Pieza(abierto?P_CorteIlion:P_Coxal0);
        const double k=Suave(U,.35,.451);
        if(abierto)
        {
            // Ventana gráfica orientada por la normal de un vértice del ilion izquierdo.
            const FRotator giro(0.,52.6,-11.7);
            Dibujo.Bola(centro-z*.12,V(.825,.12,.775),0x813646,giro,46);
            for(int j=0;j<63;++j)
            {
                const double a=2.*Pi*j/63.;
                const double d=.64+.095*Semilla(7+j);
                const V c=centro+(x*FMath::Cos(a)+y*FMath::Sin(a))*d;
                const V v=x*FMath::Sin(a)-y*FMath::Cos(a);
                Bola(c+z*(.045+.11*Semilla(84+j)),.08+.08*Semilla(167+j),j%3?0xDFAD78:0xE6BC91,9);
                const V p=Interp(centro,c,.60+.24*Semilla(94+j));
                Trazo(c,p+v*.10,.03,0xB48464);
                Trazo(p+v*.10,p+v*.28,.019,0xB48464);
            }
            for(int j=0;j<64;++j)
            {
                const double a=2.*Pi*Semilla(j+29);
                const double d=.252+.284*FMath::Sqrt(Semilla(j+106));
                Bola(centro+(x*FMath::Cos(a)+y*FMath::Sin(a))*d+z*(.009*Semilla(j)),.044+.013*Semilla(j+12),j%2?0xA95C84:0xC5747D,10);
            }
            if(U>=.421)
            {
                // Una réplica reducida de la propia escena siguiente conserva la posición
                // y el movimiento del objetivo cuando pasamos a las unidades celulares.
                const int desde=Dibujo.Piel[0].V.Num();
                const V p=centro+z*.087;
                const double factor=.0074516*Suave(U,.421,.497);
                Isla(.0,true);
                auto& piel=Dibujo.Piel[0];
                auto local=[&](V a){return x*a.X+z*a.Y+y*a.Z;};
                for(int i=desde;i<piel.V.Num();++i)
                {
                    piel.V[i]=p+local(piel.V[i])*factor;
                    piel.N[i]=local(piel.N[i]).GetSafeNormal();
                }
            }
            Anillo(centro+z*.079,x,y,.238,Verde,.007*(1.-Suave(U,.572,.633)));
            Guia(centro+x*.062+z*.129,TEXT("Médula roja"),Verde,1,.43);
            Guia(centro-x*.59+z*.1,TEXT("Trabécula"),Dorado,-1,.30);
        }
        else
        {
            const V p=AlaIliaca+z*.12;
            Anillo(p,x,y,.69+.065*FMath::Sin(U*28.),Dorado,.040);
            Bola(p,.11,Dorado,14);Halo(p,.37,Dorado);
            Guia(p,TEXT("Ilion izquierdo"),Dorado,1,.27);
            Guia(V(-6.26,1.47,4.4),TEXT("Coxal derecho"),Marfil,-1,.37);
            Guia(V(.0,-.3,2.),TEXT("Sacro"),Celeste,-1,.69);
        }
        Anillo(AlaIliaca+z*.169,x,y,.93-.122*k,Dorado,.0165);
        Rotular(TEXT("Pelvis humana   ·   TC s0667"),abierto?TEXT("Ventana ilustrativa"):TEXT("Superficie segmentada"),
            TEXT("TotalSegmentator   ·   Wasserthal y cols.   ·   CC BY 4.0"),TEXT("mm"),16.);
    }
    else
    {
        const double t=Suave(U,.63,1.);
        Camara=FToma{Cero,93.,-90.,.0}.Hacia(IslaFinal,t);
        Isla(0.,true);
        if(t<.72)Guia(V(-7.8,-4.1,-1.5),TEXT("Macrófago"),Dorado,-1,.52);
        Guia(V(4.35,1.,1.46),TEXT("Eritroblasto"),Coral,1,.31);
        Guia(NucleoCelula+V(.20,2.72,.42),TEXT("Núcleo"),Mora,1,.68);
        Anillo(V(0.,3.04,0.),Xp(1.),Z(.955),7.65+.38*(1.-t),Verde,.080);
        Rotular(TEXT("Médula roja   ·   isla eritroblástica"),TEXT("Escala celular ilustrativa"),
            TEXT("La TC ubica el hueso. La célula es una recreación."),TEXT("µm"));
    }
}
void FVisor::Transcripcion()
{
    const V n=NucleoCelula;
    const V r=RibosomaCitoplasma;
    const V salida=Poro;
    const FToma nucleo{n+Xp(.24),8.15,-86.,6.};
    const FToma poro{V(1.5,.27,.62),5.23,-85.,9.};
    constexpr double factor=.016;
    const V posicion=r-Z(.086);
    const FToma ribo{posicion+V(.5,-.9,6.8)*factor,37.*factor,-92.,6.};
    Camara=U<.39?IslaFinal.Hacia(nucleo,Suave(U,0.,.393)):
      U<.696?nucleo.Hacia(poro,Suave(U,.43,.70)):poro.Hacia(ribo,Suave(U,.74,.99));
    Isla(U,U<.29);
    // Una región de ADN ampliada en el volumen nuclear.
    TArray<V> uno,dos;
    for(int i=0;i<=109;++i)
    {
        const double a=i/109.,f=a*5.25*Pi;
        const V eje=n+V(-1.99+a*3.01,.23+.42*FMath::Sin(3.3*a),1.23-1.82*a);
        const V e=V(.154*FMath::Sin(f),.28*FMath::Cos(f),.252*FMath::Sin(f));
        uno.Add(eje+e);dos.Add(eje-e);
        if(i%5==2)Trazo(eje-e,eje+e,.021,i%2==0?0xA3CBEE:0xE49CCC,7);
    }
    Dibujo.Tubo(uno,.052,0x699CE4);Dibujo.Tubo(dos,.052,0xDA89C1);
    for(int j=0;j<9;++j)
    {
        const double a=j*2.*Pi/9.;
        Bola(n+V(1.75*FMath::Cos(a),-.88,1.75*FMath::Sin(a)),.21+Semilla(j+2)*.12,0x725785,10);
    }
    Anillo(salida,Yp(1.),Z(1.),.35,Dorado,.055,28);
    for(int j=0;j<8;++j)Bola(salida+V(0.,.36*FMath::Cos(j*Pi/4.),.36*FMath::Sin(j*Pi/4.)),.092,0xE59348,10);
    const V copia=uno[67];
    Dibujo.Bola(copia,V(.46,.32,.38),0xDAB172,FRotator(22.,-17.,0.),18);
    const double fin=Suave(U,.274,.876);
    auto hebra=[&](double t)
    {
        V p=t<.5?Arco(copia,V(.23,1.12,1.27),salida,t*2.):
            Arco(salida,V(2.37,-.03,-.84),posicion+Mensaje[0]*factor,2.*t-1.);
        const double k=FMath::Sin(2.*Pi*t);
        return p+V(0.,.099*FMath::Sin(t*31.+U*5.),.082*FMath::Cos(41.*t+U*5.))*k;
    };
    TArray<V> msg;
    if(fin>.001)
    {
        const double inicio=Suave(U,.682,.983)*.888;
        for(int j=0;j<=64;++j)
        {
            const V p=hebra(Valor(inicio,fin,j/64.));
            msg.Add(p);
            if(j%4==0)Bola(p,.046-.030*Suave(U,.784,.976),0xA1E6C5,8);
        }
        Dibujo.Tubo(msg,.035-.026*Suave(U,.784,.976),Verde);
        Bola(msg.Last(),.071-.058*Suave(U,.784,.976),Verde,12);
    }
    if(U>.53)
    {
        Pieza(P_Grande,posicion,factor);Pieza(P_Pequena,posicion,factor);
        Pieza(P_ARNtA,posicion,factor);Pieza(P_ARNtP,posicion,factor);
    }
    else
    {
        Dibujo.Bola(r+Z(.10),V(.205,.192,.176),0x7BAABF,FRotator(12.,0.,0.),18);
        Dibujo.Bola(r-Z(.10),V(.153,.146,.125),0x577398,FRotator(-11.,0.,0.),16);
    }
    if(U<.50)
    {
        Guia(uno[22],TEXT("ADN"),Celeste,-1,.28);
        Guia(copia+Yp(.18),TEXT("ARN polimerasa"),Dorado,1,.63);
        Guia(n+V(-1.45,.7,-2.23),TEXT("Núcleo"),Mora,-1,.76);
    }
    if(U>=.42&&U<.831)Guia(salida+Z(.35),TEXT("Poro nuclear"),Dorado,-1,.34);
    if(U>.34&&msg.Num())Guia(msg[39],TEXT("ARN mensajero"),Verde,-1,.68);
    if(U>.59)Guia(posicion+V(-3.,5.,13.)*factor,TEXT("Ribosoma"),Celeste,1,.34);
    Rotular(TEXT("Eritroblasto   ·   transcripción"),TEXT("Corte ilustrativo"),
        U>.840?TEXT("Ribosoma 6Y0G ampliado   ·   cambio de escala"):TEXT("ADN, poro, mensaje y ribosoma ampliados"),TEXT("µm"),U>.840?0.:1.);
}

void FVisor::Traduccion()
{
    const FToma conjunto{V(.5,-.9,6.8),37.,-92.,6.};
    const FToma tRNA{V(.92,1.,4.4),13.35,-83.,5.};
    const FToma triplete{V(.18,.12,1.44),5.71,-89.,3.};
    const FToma salida{V(1.35,.0,7.35),10.6,-84.,11.};
    Camara=U<.246?conjunto.Hacia(tRNA,Suave(U,.017,.246)):
        U<.54?tRNA.Hacia(triplete,Suave(U,.248,.484)):
        U<.78?triplete.Hacia(salida,Suave(U,.54,.78)):
        salida.Hacia(FToma{V(1.52,.0,9.45),12.9,-95.,9.},Suave(U,.78,1.));
    const bool corte=U>.115;
    const double abrir=Suave(U,.11,.26);
    const V d=Yp(-1.2)*abrir;
    Pieza(corte?P_GrandeCorte:P_Grande,d+Z(1.1*abrir));
    Pieza(corte?P_PequenaCorte:P_Pequena,d-Z(1.3*abrir));
    const double mostrar=Suave(U,.184,.336)*(1.-Suave(U,.536,.739));
    const V levantaP=V(-.48,-.32,1.65)*mostrar,levantaA=V(.45,-.46,1.72)*mostrar;
    Pieza(P_ARNtA,levantaA);Pieza(P_ARNtP,levantaP);
    if(mostrar>.45)
    {
        for(int i=0;i<6;++i)
        {
            const V destino=i<3?AnticodonARNtP[2-i]+levantaP:AnticodonARNtA[5-i]+levantaA;
            for(int k=1;k<7;++k)Bola(Interp(Mensaje[4+i],destino,k/7.),.029,i<3?Dorado:Verde,6);
        }
    }
    TArray<V> linea;
    for(const V& p:Mensaje)linea.Add(p);
    Dibujo.Tubo(linea,.105,0x70D2B8,14);
    for(int i=0;i<17;++i)
    {
        const bool p=i>=4&&i<=6,a=i>=7&&i<=9;
        const bool activo=(p&&U<.397)||(a&&U>=.397);
        const double r=activo?.224:.153;
        Bola(Mensaje[i],r,p?Dorado:a?Verde:0xB5DFCD,16);
        if(activo)Halo(Mensaje[i],.293,p?Dorado:Verde);
    }
    // La estructura sólo contiene dos C alfa marcados como UNK. El tramo
    // que sale hacia el túnel sirve de indicador y no se atribuye al depósito.
    Trazo(Naciente[0],Naciente[1],.116,Coral,12);
    Bola(Naciente[0],.192,Coral,14);Bola(Naciente[1],.192,Coral,14);
    TArray<V> peptido;
    for(int j=0;j<=24;++j)
    {
        const double u=j/24.*Suave(U,.45,.936);
        const V p=Naciente[0]+V(-.48*FMath::Sin(u*7.7)+1.32*u,.33*FMath::Sin(13.*u)+3.2*u,4.67*u);
        peptido.Add(p);
        if(j%2==0&&U>.45)Bola(p,.187,j%6==0?0xED9B6A:ColorAlfa,12);
    }
    if(U>.455)Dibujo.Tubo(peptido,.103,ColorAlfa,10);
    if(U<.228)
    {
        Guia(V(-6.,7.,12.),TEXT("Subunidad 60S"),Celeste,-1,.32);
        Guia(V(.9,8.1,-3.9),TEXT("Subunidad 40S"),Celeste,1,.73);
    }
    else if(U<.605)
    {
        Guia(Mensaje[5],TEXT("Primer triplete"),Dorado,-1,.70);
        Guia(Mensaje[8],TEXT("Otro triplete"),Verde,1,.78);
        Guia(AnticodonARNtA[1]+levantaA,TEXT("ARN de transferencia"),Verde,1,.29);
        Guia(AnticodonARNtP[1]+levantaP,TEXT("ARNt"),Dorado,-1,.25);
    }
    else
    {
        Guia(MedioARNtA,TEXT("ARNt"),Verde,1,.74);
        Guia(MedioARNtP,TEXT("ARNt"),Dorado,-1,.68);
        Guia(peptido[17],TEXT("Cadena naciente"),Coral,1,.26);
    }
    Rotular(TEXT("Ribosoma humano   ·   PDB 6Y0G"),corte?TEXT("Corte y separación ilustrativos"):TEXT("Criomicroscopía   ·   3,2 Å"),
        TEXT("Mensaje observado   ·   extensión de la cadena ilustrativa"));
}
void FVisor::Plegamiento()
{
    // Se conservan las distancias sucesivas entre C alfa. Sólo el extremo
    // plegado procede de la estructura. El camino de entrada es un esquema.
    const double k=Suave(U,.026,.674);
    const double he=Suave(U,.652,.912);
    V traza[141];
    traza[0]=Cero;
    V centro=Cero;
    for(int i=1;i<141;++i)
    {
        const V ref=TrazaAlfa[i]-TrazaAlfa[i-1];
        const double b=2.*Pi*i/3.62;
        const V inicial(.21*FMath::Cos(i*.052)+.34,.64*FMath::Cos(b)+.41*FMath::Cos(i*.157),
            .67*FMath::Sin(b)+.42*FMath::Sin(i*.129));
        const double q=Suave(k,.04+.46*double(i)/140.,.54+.46*double(i)/140.);
        const V v=Interp(inicial.GetSafeNormal(),ref.GetSafeNormal(),q).GetSafeNormal();
        traza[i]=traza[i-1]+v*ref.Length();
        centro=centro+traza[i];
    }
    centro=centro/141.;
    V real=Cero;
    for(const V& p:TrazaAlfa)real=real+p;
    real=real/141.;
    double r=0.;
    TArray<V> linea;
    for(int j=0;j<141;++j)
    {
        traza[j]=traza[j]-centro+real;
        r=FMath::Max(r,(traza[j]-real).Length());
        linea.Add(traza[j]);
        if(k<.998)Bola(traza[j],.132,j==57||j==86?Dorado:ColorAlfa,9);
    }
    if(k<.998)Dibujo.Tubo(linea,.074,0xD76358,9);
    else Pieza(P_CintaT0);
    const V d=V(.08,1.74,.27)*(1.-he);
    if(U>.636)
    {
        Hemo(0,0.,d,1.05*Suave(U,.636,.702),false);
        Atomos(HisProx,HisProxLig,.0,Cero,1.12*Suave(U,.636,.734),Celeste);
        Atomos(HisDist,HisDistLig,.0,Cero,1.12*Suave(U,.636,.734),Mora);
        if(he>.917)Trazo(SitiosT[0],HierrosT[0]+d,.018,Celeste);
    }
    const FToma tramos{real,FMath::Max(5.5,r*1.38),-90.+19.*k,8.+19.*k};
    Camara=tramos.Hacia(FToma{Cero,2.58,-75.,-12.},Suave(U,.67,.99));
    if(U<.54)
    {
        Guia(traza[19],TEXT("Cadena alfa"),Coral,-1,.29);
        Guia(traza[86],TEXT("His87"),Dorado,1,.66);
        Guia(traza[57],TEXT("His58"),Dorado,-1,.71);
    }
    else
    {
        Guia(U>.693?SitiosT[0]:traza[86],TEXT("His87"),Celeste,-1,.73);
        Guia(U>.693?SitiosT[1]:traza[57],TEXT("His58"),Mora,1,.28);
        if(U>.69)Guia(HierrosT[0]+d,TEXT("Hemo"),Dorado,1,.69);
    }
    Rotular(TEXT("Globina alfa   ·   PDB 2DN2"),TEXT("Plegamiento ilustrativo"),
        TEXT("Traza de 141 carbonos alfa   ·   estructura final experimental"));
}
void FVisor::Enzima()
{
    if(U<.517)
    {
        const V m=V(-.3,-.06,-.33);
        Mitocondria(m,2.);
        const V a=m+V(-1.17,.66,.055),b=m+V(1.2,.66,.09);
        const V asc=V(-2.5,.92,2.75),desc=V(2.12,.69,2.39);
        auto ruta=[&](double q){return Interp(Arco(a,asc,desc,q),Arco(asc,desc,b,q),q);};
        for(int j=0;j<44;++j)
        {
            const double k=j/44.;
            Bola(ruta(k),.025,k<.55?Mora:Verde,7);
        }
        const double t=Suave(U,.056,.469);
        const V p=ruta(t);
        Bola(p,.129,t<.55?Mora:Verde,16); Halo(p,.238,t<.55?Mora:Verde);
        Anillo(b,Xp(1.),Z(1.),.193,Dorado,.017);
        Camara=FToma{V(-.15,.39,.46),5.,-101.,12.}.Hacia(FToma{b,.92,-84.,7.},Suave(U,.315,.532));
        Guia(a,TEXT("Mitocondria"),Coral,-1,.75);
        Guia(ruta(.49),TEXT("Citosol"),Mora,-1,.26);
        Guia(b,TEXT("Última etapa"),Dorado,1,.65);
        Rotular(TEXT("Ruta del hemo   ·   eritroblasto"),TEXT("Recorrido ilustrativo"),
            TEXT("La porfirina regresa a la mitocondria"),TEXT("µm"));
    }
    else
    {
        const double u=Suave(U,.516,.745),k=Suave(U,.692,.935);
        const V fe=V(.20,-.04,.95)*(1.-k);
        Pieza(P_Ferro);
        Atomos(Protohemo,ProtohemoLig,0.,Cero,1.08,Carbono,fe,true);
        if(k<.95)Halo(HierroEnzima+fe,.124,Hierro);
        Camara=FToma{CentroFerro,7.36,-88.,44.}.Hacia(FToma{V(0.,.0,.21),2.49,-70.,25.},u);
        Guia(CentroFerro+V(.2,.5,.32),TEXT("Ferroquelatasa"),Verde,-1,.31);
        Guia(HierroEnzima+fe,TEXT("Hierro"),Dorado,1,.28);
        Guia(Protohemo[6].T,k<.93?TEXT("Anillo"):TEXT("Hemo"),Coral,1,.70);
        Rotular(TEXT("Ferroquelatasa   ·   PDB 2QD2"),TEXT("Inserción ilustrativa"),
            TEXT("Variante F110A   ·   una subunidad y el producto"));
    }
}
void FVisor::Proteccion()
{
    const bool raton=Paso==37;
    const double apartar=raton?Suave(U,.30,.67):1.-Suave(U,.14,.56)+Suave(U,.77,.983);
    const V d=Xp((raton?9.21:2.25)*apartar);
    const bool cubierta=raton||U<.375;
    const V alfa=raton?Xp(-.61):Cero;
    const V ayuda=alfa+d;
    const bool ausente=raton&&U>.61;
    if(!ausente)
    {
        Pieza(cubierta?P_AyudaPiel0:P_AyudaCinta0,ayuda);
        Guia(Chaperona+ayuda,TEXT("Chaperona AHSP"),Verde,1,.34);
    }
    Pieza(cubierta?P_AyudaPiel1:P_AyudaCinta1,alfa);
    if(!cubierta)
    {
        Atomos(HemoAHSP,HemoAHSPLig,0.,alfa,1.20);
        Guia(HierroAHSP+alfa,TEXT("Hemo"),Dorado,-1,.68);
    }
    Guia(alfa+V(-.36,1.12,.81),TEXT("Subunidad alfa"),Coral,-1,.31);
    if(raton)
    {
        Camara=FToma{V(.5,0.,0.),6.04,-80.,15.}.Hacia(FToma{alfa,5.36,-126.,7.},Suave(U,.21,.91));
        Rotular(TEXT("Referencia humana   ·   PDB 1Y01"),TEXT("Estudio en ratones a la derecha"),
            TEXT("La presencia de AHSP se representa de forma conceptual"));
    }
    else
    {
        Camara={V(1.1+.825*apartar,0.,0.),6.19+.31*apartar,-68.-63.*U,10.+11.*U};
        Rotular(TEXT("Protección de alfa   ·   PDB 1Y01"),TEXT("Unión y salida ilustrativas"),
            TEXT("Complejo humano   ·   AHSP modificada"));
    }
}
void FVisor::Montaje()
{
    // Dos dímeros alfa-beta se aproximan. Se conservan los centros relativos al cerrar.
    const double dimero=Suave(U,.027,.42),cierre=Suave(U,.346,.764);
    for(int j=0;j<4;++j)
    {
        const V par=(CentrosT[j<2?0:2]+CentrosT[j<2?1:3])*.5;
        const V d=(CentrosT[j]-par)*(.734*(1.-dimero))+(par-CentroT)*(.77*(1.-cierre));
        Pieza(P_CintaT0+2*j,d);
        Hemo(j,0.,d,1.39,false);
        Halo(HierrosT[j]+d,.24,Dorado);
        const TCHAR* r[]={TEXT("Alfa 1"),TEXT("Beta 1"),TEXT("Alfa 2"),TEXT("Beta 2")};
        Guia(CentrosT[j]+d,r[j],j%2?Celeste:Coral,j==0||j==3?1:-1,j<2?.28:.74);
    }
    const double rotar=Suave(U,.0,1.);
    Camara={CentroT,12.38-1.57*dimero-2.15*cierre,-31.-17.*rotar,15.-6.*rotar};
    Rotular(TEXT("Hemoglobina adulta   ·   PDB 2DN2"),TEXT("Montaje ilustrativo"),
        TEXT("Cada cadena lleva un hemo   ·   cuatro hierros en total"));
}
void FVisor::Madurar()
{
    const double a=Suave(U,.04,.446),b=Suave(U,.405,.746),c=Suave(U,.48,.71);
    const V nucleo=Interp(NucleoCelula,V(-9.8,1.24,2.63),a);
    const V cel=Xp(1.81*a);
    EnSangre(cel,Suave(U,.49,.947),21.*U);
    if(c<.999)
    {
        const double r=6.73-1.25*a-1.21*b;
        Corte(cel,V(r,r*(.89+.11*c),r*(.91+.09*c)),0xDB6364,0xA34652,.36*(1.-c),52);
        if(a<.85)
        {
            const V medio=Interp(nucleo,cel,.53);
            Dibujo.Bola(medio,V(2.94,1.63,1.45)*(1.-Suave(a,.56,.86)),0xD06069,FRotator(-12.,0.,0.),22);
        }
        if(b<.998)
        {
            Mitocondria(cel+V(1.88,.045,1.3),1.08*(1.-b),FRotator(-17.,0.,0.));
            Mitocondria(cel+V(-1.1,.25,-2.47),.92*(1.-b));
            for(int j=0;j<18;++j)
            {
                const V v=cel+V(-2.9+5.8*Semilla(j+10),.36,-2.9+5.8*Semilla(j+50));
                Bola(v,.15*(1.-b),0x78BFD3,9);Bola(v-Z(.185*(1.-b)),.106*(1.-b),0x75A2D8,9);
            }
        }
        for(int j=0;j<58;++j)
        {
            const V v=cel+V(-3.5+7.*Semilla(j+6),-1.4+2.*Semilla(j+65),-3.5+7.*Semilla(j+100));
            if((v-cel).Length()>3.71)continue;
            Bola(v,.106,0xD86158,7);
        }
        if(U<.55)
        {
            Corte(nucleo,V(3.05-1.0*a),0xD2607B,0x923F6D,.39,34);
            Bola(nucleo,2.78-1.01*a,0x9567CC,28);
            Guia(nucleo,U<.23?TEXT("Núcleo"):TEXT("Núcleo expulsado"),Mora,-1,.36);
        }
        if(U<.58)Guia(cel+V(1.88,.045,1.3),TEXT("Mitocondria"),Dorado,1,.31);
        if(U>.30)Guia(cel-Z(2.),TEXT("Reticulocito"),Coral,1,.74);
    }
    else
    {
        const double maduro=Suave(U,.705,.916);
        Globulo(cel,4.31-.40*maduro,.82,FRotator(-9.,7.,-76.+48.*Suave(U,.754,1.)),true,maduro);
        Guia(cel+Xp(2.24),U<.853?TEXT("Reticulocito"):TEXT("Eritrocito maduro"),Coral,1,.32);
    }
    Camara=FToma{V(-.8,.0,.0),17.8,-98.,9.}.Hacia(FToma{cel,10.22,-74.,14.},Suave(U,.40,.98));
    Rotular(TEXT("Maduración del glóbulo rojo"),TEXT("Etapas ilustrativas"),
        TEXT("La pérdida de orgánulos ocurre durante la maduración"),TEXT("µm"));
}
