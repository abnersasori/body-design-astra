// Reconstrucciones educativas de mediciones. Las trayectorias de trazadores,
// formas de pico y lecturas instrumentales animadas no son imágenes de pacientes.
static V EjeCapilar(double x){return V(x,-.21+.27*Seno(.47*x),1.45+.19*Seno(.71*x));}
static void ParedCapilar(FAstraDibujo& d)
{
    const int n=32,m=24;
    const double ancho=8.05;
    auto p=[&](double x,double a,double r){return EjeCapilar(x)+V(0.,Coseno(a),Seno(a))*r;};
    auto& g=d.Piel[0];const int ini=g.V.Num();
    for(int i=0;i<=n;++i)
    {
        const double x=-ancho+2.*ancho*i/n;
        for(int j=0;j<=m;++j)
        {
            const double a=1.04+(Tau-2.08)*j/m;
            const uint32 color=Matiz(0x763048,0xB35F60,.36+.22*Coseno(.61*i+4.*a));
            g.Vertice(p(x,a,1.73),V(0.,-Coseno(a),-Seno(a)),AstraColor(color).ToFColor(false));
            if(i<n&&j<m)
            {
                const int k=ini+i*(m+1)+j;
                g.Cara(k,k+m+1,k+1);g.Cara(k+1,k+m+1,k+m+2);
                g.Cara(k,k+1,k+m+1);g.Cara(k+1,k+m+2,k+m+1);
            }
        }
    }
    for(int j:{0,m})
    {
        const double a=1.04+(Tau-2.08)*j/m;
        TArray<V> banda;
        for(int i=0;i<=n;++i)banda.Add(p(-ancho+2.*ancho*i/n,a,1.775));
        d.Tubo(banda,.118,0xC2746B,10);
        for(int i=0;i<9;++i)
        {
            const double x=-7.58+i*1.85+(j?.73:0.);
            d.Bola(p(x,a,1.79),V(.38,.108,.126),0x9A7394,FRotator(0.,3.5*Coseno(x),0.),12);
        }
    }
    for(int i=0;i<=16;++i)
    {
        TArray<V> cortes;
        for(int j=0;j<=m;++j)cortes.Add(p(-ancho+i*1.007,1.04+(Tau-2.08)*j/m,1.71));
        d.Tubo(cortes,i==0||i==16?.081:.023,0xB56B66,6);
    }
}
static void Fibras(FAstraDibujo& d,int n,double base,bool cardiaco)
{
    for(int j=0;j<n;++j)
    {
        const double z=base+(double(j)-.5*(n-1))*.51;
        TArray<V> hilo;
        for(int i=0;i<13;++i)hilo.Add(V(-7.37+i*1.23,-.38+.11*Seno(i+.61*j),z+.06*Seno(.44*i)));
        d.Tubo(hilo,.241,j%2?0x86394B:0x9A4854,11);
        for(int i=0;i<23;++i)
        {
            const double x=-7.15+i*.64;
            const V centro=V(x,-.38+.11*Seno((x+7.37)/1.23+.61*j),z+.06*Seno(.44*(x+7.37)/1.23));
            d.Tubo({centro-X(.034),centro+X(.034)},.249,i%3?0xB16265:0x552A46,10);
        }
        if(cardiaco&&j%2==0)d.Tubo({V(-5.72,-.09,z),V(-4.3,-.08,z+.57),V(-3.12,-.1,z+.66)},.163,0xB4595E,9);
    }
    for(int i=0;i<4;++i)d.Bola(V(-6.48+3.92*i,-.03,base-.18*(i%2)),V(.54,.19,.23),0x735788,FRotator::ZeroRotator,13);
}
void FVisor::EstudioLactato()
{
    ParedCapilar(D);Fibras(D,4,-2.60,Paso==22);
    for(int i=0;i<6;++i)
    {
        const double q=Frac(i/6.+U*.312);
        const double x=15.02*(q-.5);
        const V centro=EjeCapilar(x)+V(.0,.2+.2*Seno(x),.19*Coseno(.5*x));
        D.Hematie(centro,.88+.09*Seno(i*3.7),.94-.29*q,
            FRotator(-7.+12.*Coseno(i+U),-7.+16.*Seno(.76*x),56.+17.*Coseno(i+.89*U)));
    }
    const bool corazon=Paso==22;
    const double t=Liso(U,.06,.90);
    auto lactato=[&](V p,bool marca,double tam)
    {
        V c[3]={p-X(.30*tam),p+Z(.12*tam),p+X(.30*tam)};
        for(int j=0;j<3;++j)
        {
            Bola(c[j],tam*.131,j==0&&marca?Traza:Carbono);
            if(j)Tubo(c[j-1],c[j],.054*tam,Enlace);
        }
        Bola(c[1]+Z(.174*tam),.091*tam,Oxi,9);
        if(marca)Nube(c[0],tam*.212,Traza);
    };
    for(int i=0;i<5;++i)
    {
        const double q=Frac(.2*i+.31*t);
        const V a=EjeCapilar(14.*(q-.5))+V(0.,.81,i%2?.84:-.60);
        lactato(a,Paso>20&&i%3==0,.72);
    }
    const V a(-4.33,.84,1.26),b(-2.9,1.79,.47),c(-1.64,.47,-2.33);
    const V d(1.56,.36,-2.59),e(2.42,1.63,-.26),f(4.43,.83,1.02);
    D.Capa=1;Camino(a,b,c,.061,Azul);Camino(d,e,f,.061,corazon?Traza:Oro);D.Capa=0;
    const double entra=corazon?Liso(U,.02,.48):t,sale=corazon?Liso(U,.51,.91):t;
    if(!corazon||U<.5)lactato(Arco(a,b,c,entra),Paso>20,1.15);
    if(!corazon)
    {
        lactato(Arco(d,e,f,sale),false,1.03);
        lactato(Arco(d-X(.49),e-X(.49),f-X(.49),Liso(U,.24,.98)),false,.97);
    }
    else
    {
        const V pl=Arco(c,c+V(1.36,.84,-.04),d,Liso(U,.41,.58));
        if(U>.37&&U<.61)Nube(pl,.44,Traza);
        if(U>.48)
        {
            const V centro=Arco(d,e,f,sale);
            Bola(centro,.184,Traza);
            for(double j:{-1.,1.})
            {
                const V ox=centro+X(.416*j);Bola(ox,.156,Oxi);
                DobleEnlace(centro,ox,.033,Traza,Oxi);
            }
            Etiqueta(centro,TEXT("CO₂ marcado"),Traza,1,-24.);
        }
    }
    Flecha(V(-6.4,.91,3.82),V(-3.64,.91,3.82),.058,Azul);
    Flecha(V(3.66,.91,3.82),V(6.4,.91,3.82),.058,Menta);
    Guia(c,corazon?TEXT("Miocardio"):TEXT("Captación"),Azul,-1,.76);
    Guia(d,corazon?TEXT("Oxidación"):TEXT("Liberación"),corazon?Traza:Oro,1,.76);
    Etiqueta(V(-5.19,.65,3.31),TEXT("Entrada arterial"),Azul,1);
    Etiqueta(V(4.95,.65,3.31),TEXT("Salida venosa"),Menta,1);
}
void FVisor::Manometro()
{
    // Principio de una lectura manométrica. Frasco y tubo en U son ilustrativos.
    // El gráfico lateral usa datos de la tabla 1 de la conferencia de Krebs.
    const double t=Liso(U,.09,.88);
    const V centro(-3.11,.0,-1.15);
    D.Capa=1;
    D.Bola(centro,V(2.38,1.68,1.96),0x77C0CE,FRotator::ZeroRotator,32);
    D.Tubo({centro+Z(1.27),centro+Z(3.32)},.55,0x77C0CE,18);
    D.Capa=0;
    D.Bola(centro-Z(.98),V(1.92,1.28,.62),0x9C4D59,FRotator::ZeroRotator,26);
    for(int i=0;i<9;++i)
    {
        const double a=i*2.63;
        const V p=centro+V(1.58*Coseno(a),.66*Seno(a),-.56+.14*Seno(a*1.4));
        D.Bola(p,V(.42,.16,.13),i%2?0xCA8774:0xBC6C76,FRotator(8.*i,i*12.,.0),12);
    }
    for(int j=0;j<7;++j)
    {
        const double q=Frac(j*.146+t*.3);
        const V p=centro+V(1.48*Coseno(j*2.79),.58*Seno(j*2.79),.11+.73*q);
        const double tam=.105*(1.-Liso(t,.06+j*.117,.26+j*.117));
        Bola(p,tam,Oxi);Bola(p+X(.15),tam,Oxi);
    }
    const V tapa=centro+Z(3.1);
    D.Tubo({tapa,tapa+Z(.35)},.65,0xA0805D,22);
    const V tubo=V(1.68,0.,.0);
    const V iz=tubo-X(.97),de=tubo+X(.97);
    TArray<V> u={tapa+Z(.15),tapa+Z(1.07),iz+Z(3.02),iz-Z(2.64)};
    for(int i=1;i<=16;++i)u.Add(tubo+V(-.97*Coseno(Pi*i/16.),.0,-2.64-.97*Seno(Pi*i/16.)));
    u.Add(de+Z(3.12));
    D.Capa=1;D.Tubo(u,.248,0x9CC4D9,16);D.Capa=0;
    TArray<V> liquido;
    const double niv=1.68*t;
    liquido.Add(iz+Z(niv));
    for(int j=3;j<u.Num()-1;++j)liquido.Add(u[j]);
    liquido.Add(de-Z(niv));
    D.Tubo(liquido,.169,Agua,16);
    for(int i=-8;i<=8;++i)
    {
        const double z=i*.28;const double a=i%2?.15:.29;
        Tubo(tubo+V(-a,.11,z),tubo+V(a,.11,z),.018,Tenue,5);
    }
    Tubo(iz+Z(niv),de+X(1.42)+Z(niv),.017,Menta);
    Tubo(de-Z(niv),de+X(1.42)-Z(niv),.017,Menta);
    if(niv>.15)
    {
        Flecha(de+X(1.12),de+X(1.12)+Z(niv),.047,Menta);
        Flecha(de+X(1.12),de+X(1.12)-Z(niv),.047,Menta);
    }
    Guia(centro-Z(.89),TEXT("Músculo de paloma"),Coral,-1,.79);
    Guia(tapa,TEXT("Frasco cerrado"),Azul,-1,.20);
    Guia(de+X(1.18),TEXT("Cambio de nivel"),Menta,1,.46);
}
static double Pico(double x,double ancho){const double u=x/ancho;return 1./(1.+u*u);}
static double PerfilMuestra(double x,double v)
{
    return .089*Pico(x+.76,.045)+.3*Pico(x+.36,.068)+.11*Pico(x-.55,.09)+
        (.047+.39*v)*Pico(x-.13,.031)+.019*Coseno(54.*x)*Seno(25.*x);
}
void FVisor::Espectro()
{
    if(Paso==70)
    {
        Fibras(D,9,-.12,false);
        const V centro(-1.47,.08,.0);
        for(int j=0;j<7;++j)
        {
            TArray<V> anillo;
            for(int i=0;i<=26;++i)
            {
                const double a=Tau*i/26.;
                anillo.Add(centro+V(-1.47+.485*j,.16+1.6*Coseno(a),2.93*Seno(a)));
            }
            D.Tubo(anillo,.055,0xB8794F,7);
        }
        const double q=Liso(U,.12,.84);
        const V a=Mix(V(-6.34,1.53,.70),V(-1.31,.67,.12),q);
        Bola(a,.27,Traza);Bola(a+X(.71),.27,Carbono);Tubo(a,a+X(.71),.094,Enlace);
        Acido(a+X(.71),X(1.),.68);
        Nube(a,.47,Traza);
        for(int j=0;j<3;++j)Aro(a,.69+.38*Frac(q*1.53+j/3.),.024,Traza,0.,1.69*Pi,.43*j);
        Guia(centro+Z(2.67),TEXT("Bobina"),Oro,-1,.18);
        Guia(a,TEXT("Carbono 13"),Traza,-1,.79);
        Guia(V(4.72,-.28,-.37),TEXT("Músculo"),Coral,1,.72);
        return;
    }
    if(Paso==71)
    {
        // Dos posiciones del acetato, después cinco en alfa-CG y glutamato.
        // La marca del metilo ocupa C4 en los dos esqueletos de cinco carbonos.
        const double a=Liso(U,.12,.49),b=Liso(U,.56,.91);
        V c[5];
        for(int j=0;j<5;++j)
        {
            c[j]=V((j-2)*1.44,.31*Seno(j),j%2?.30:-.24);
            if(j>=3)c[j]=Mix(c[j]+V(1.17,.04,2.18),c[j],a);
            const bool marca=j==3;
            const uint32 color=marca?Traza:j==4?Acetilo:Carbono;
            Carbon(c[j],.376,color,FString::FromInt(j+1));
            if(marca)Nube(c[j],.569,Traza);
            if(j>0)Tubo(c[j-1],c[j],j==3?.121*a:.121,Enlace,10);
        }
        Acido(c[0],-X(1.),1.);Acido(c[4],X(1.),1.);
        const V ox=c[1]+V(.18,.17,.95);
        DobleEnlace(c[1],ox,.067,Carbono,Oxi,1.-b);Bola(ox,.267*(1.-b),Oxi);
        const V amino=Arco(V(-3.6,.3,2.8),V(-2.23,.41,2.46),ox,b);
        Bola(amino,.279,Nitro);Tubo(c[1],amino,.096*b,Nitro);
        Etiqueta(amino,TEXT("Grupo amino"),Azul,1,-28.);
        Etiqueta(c[3],a<.41?TEXT("C2 del acetato"):TEXT("C4 marcado"),Traza,1,-39.);
        const TCHAR* texto=b<.5?TEXT("Alfa-cetoglutarato"):TEXT("Glutamato");
        Etiqueta(V(.0,.21,-2.14),texto,Lila,1);
        return;
    }
    // Montaje didáctico de espectros en perspectiva. Señales sintéticas sin unidad
    // cuantitativa, exclusivamente para mostrar resta temporal y posición.
    const double t=Liso(U,.04,.95);
    const int n=Paso==72?3:6;
    for(int j=0;j<n;++j)
    {
        const double k=double(j)/(n-1);
        const double z=-2.9+5.13*k;
        const V origen=V(-5.89+1.26*k,1.68-3.2*k,z);
        const double altura=Paso==72?(j==0?0.:t):Lim(t*(n+1)-j)*k;
        const uint32 color=Paso==72?(j==2?Menta:j==1?Oro:Tenue):Matiz(Azul,Menta,k);
        TArray<V> muestra;
        for(int i=0;i<=180;++i)
        {
            const double x=i/90.-1.;
            const double val=PerfilMuestra(x,altura)-(Paso==72&&j==2?PerfilMuestra(x,0.):0.);
            const V p=origen+V(10.65*i/180.,.06*val,3.28*val);
            muestra.Add(p);
        }
        D.Tubo(muestra,.038,color,7);
        Tubo(origen,origen+X(10.65),.012,Tenue);
        if(Paso==72)
        {
            const TCHAR* et=j==0?TEXT("Inicio"):j==1?TEXT("Después"):TEXT("Diferencia");
            Etiqueta(origen,et,color,1,-20.);
        }
        if(j==n-1)Guia(muestra[102],TEXT("C4 de glutamato"),Traza,1,.23);
    }
    if(Paso==73)Flecha(V(-6.39,1.65,-2.9),V(-5.27,-1.81,2.88),.052,Lila);
}
void FVisor::OxigenoMarcado()
{
    // Las dos zonas son esquemas de compartimentos. Las formas no afirman
    // reproducir una imagen anatómica del estudio en ratas.
    const double t=Liso(U,.07,.91);
    for(int i=0;i<2;++i)
    {
        const V centro=V(i?3.84:-3.84,.0,-.14);
        if(!i)
        {
            for(int j=0;j<2;++j)
            {
                const V eje=centro+V(j?.93:-.93,-.1,.09);
                D.Bola(eje,V(1.22,.92,1.63),j?0x9C728C:0xAE7B89,FRotator::ZeroRotator,21);
                for(int q=0;q<5;++q)
                {
                    TArray<V> hilo;
                    for(int m=0;m<=14;++m)
                    {
                        const double x=m/14.;
                        hilo.Add(eje+V(1.46*(x-.5),.88-.24*FMath::Abs(2.*x-1.),.43*(q-2)+.17*Seno(Tau*x+.56*q)));
                    }
                    D.Tubo(hilo,.081,0xC08E92,8);
                }
            }
        }
        else
        {
            for(int j=0;j<7;++j)
            {
                const V o=centro+Z(.352*(j-3));
                D.Tubo({o-X(1.83),o+X(1.83)},.185,j%2?0x9D4951:0xAE5F60,11);
                for(int q=0;q<11;++q)
                {
                    const V g=o+X((q-5)*.34);
                    D.Tubo({g-X(.039),g+X(.039)},.19,0x734253,8);
                }
            }
        }
        Etiqueta(centro-Z(2.28),i?TEXT("Músculo"):TEXT("Cerebro"),i?Coral:Lila,1);
        const V p=centro+Y(1.36);
        for(double j:{-1.,1.})
        {
            const V ox=p+X(.39*j);
            Bola(ox,.247,Traza,17);Nube(ox,.344,Traza);
            for(double s:{-1.,1.})
            {
                const V h=ox+V(.26*s,.05,.22);
                Bola(h,.146*t,Hidrogeno);Tubo(h,ox,.044*t,Agua);
            }
        }
        Tubo(p-X(.39),p+X(.39),.066*(1.-t),Traza);
        Aro(p,.93,.034,Menta,.0,1.8*Pi,.39);
        if(Paso==90)Guia(p,t>.58?TEXT("Agua marcada"):TEXT("Oxígeno 17"),Traza,i?1:-1,.30);
    }
    if(Paso==91)
    {
        const V a(-3.79,.69,1.42),b(0.,-.02,4.60),c(3.79,.67,1.42);
        const V d(0.,.13,-4.0);
        Camino(a,b,c,.129,0xA95855);
        Camino(c-Z(2.5),d-Z(2.5),a-Z(2.5),.115,0x51759E);
        for(int j=0;j<3;++j)
        {
            const double q=Frac(t*.85+j/3.);
            Agua3D(Arco(a,b,c,q)+Y(.27),.147,.0,true);
            Agua3D(Arco(c-Z(2.5),d-Z(2.5),a-Z(2.5),q)+Y(.27),.147,.0,true);
        }
        Etiqueta(V(0.,.1,3.47),TEXT("Agua en circulación"),Traza,1);
    }
}
