// Cuatro comparaciones distintas. El modelo de una proteína no predice una tasa de crisis.
void FVisor::Filamentos()
{
    if(U<.681)
    {
        const V contacto=(DonanteS[0]+DonanteS[1]+DonanteS[2])/3.;
        const FToma general{V(.44,-.1,-.34),9.61,-82.,17.};
        const FToma hueco{contacto,1.69,-96.,22.};
        Camara=general.Hacia(hueco,Suave(U,.081,.39));
        if(U<.254)
        {
            for(int j=0;j<8;++j)Pieza(P_HbS0+j);
            Guia(DobleS[0],TEXT("Una HbS"),Celeste,-1,.65);
            Guia(DobleS[1],TEXT("Otra HbS"),Mora,1,.28);
            Anillo(contacto+Yp(1.89),Xp(1.),Z(1.),.62,Dorado,.036,32);
        }
        else
        {
            const V d=Xp(.404*(1.-Suave(U,.259,.53)));
            Atomos(Valina,ValinaLig,0.,d,1.48,0xE89F4E);
            Atomos(Fenil,FenilLig,0.,Cero,1.44,0x608ED9);
            Atomos(Leucina,LeucinaLig,0.,Cero,1.44,0x60B8D4);
            for(int i=1;i<3;++i)for(int j=1;j<10;++j)
                Bola(Interp(DonanteS[0]+d,DonanteS[i],j*.10),.009,Verde,7);
            Guia(Valina[4].T+d,TEXT("Valina 6"),Dorado,1,.33);
            Guia(Leucina[4].T,TEXT("Leucina 88"),Celeste,-1,.27);
            Guia(Fenil[4].T,TEXT("Fenilalanina 85"),Celeste,-1,.73);
        }
        Rotular(TEXT("Hemoglobina S   ·   PDB 2HBS"),TEXT("Contacto entre dos moléculas"),
            TEXT("Forma desoxigenada   ·   acercamiento ilustrativo"));
    }
    else
    {
        const double q=Suave(U,.685,.933);
        Camara=FToma{V(-1.2,.0,.0),5.24,-77.,21.}.Hacia(FToma{V(.0,.0,.02),10.32,-107.,17.},q);
        // El haz aparece en un plano más amplio. Contorno ilustrativo sin inferir rigidez.
        auto eje=[](double u)
        {
            return V(6.40*u,.06*FMath::Sin(4.8*u),3.2*u*u-1.60);
        };
        TArray<V> borde;
        for(int j=0;j<=92;++j)
        {
            const double f=2.*Pi*j/92.,u=FMath::Cos(f);
            borde.Add(eje(u)+Z(1.52*FMath::Sin(f))-Yp(.11*FMath::Sin(3.*f)));
        }
        Dibujo.Tubo(borde,.174,0xDA4F4B,12);
        for(int j=0;j<16;++j)
        {
            const double t=-1.+2.*j/15.;
            TArray<V> pared;
            for(int i=0;i<=50;++i)
            {
                const double u=-1.+2.*i/50.,r=FMath::Sqrt(FMath::Max(0.,1.-u*u));
                pared.Add(eje(u)+Z(1.45*t*r)-Yp(.26+.64*(1.-t*t)*r));
            }
            Dibujo.Tubo(pared,.15,0x933044,10);
        }
        for(int j=0;j<6;++j)
        {
            const double t=-1.+.4*j;
            const double limite=Valor(-.28+.65*Semilla(12+j),.941,Suave(q,.04*j,.90));
            for(int z=0;z<2;++z)
            {
                TArray<V> fibra;
                for(int i=0;i<=66;++i)
                {
                    const double u=Valor(-.941,limite,i/66.);
                    const double r=FMath::Sqrt(1.-u*u);
                    const double a=16.*u+2.83*j+Pi*z;
                    fibra.Add(eje(u)+Z((1.16*t+.12*FMath::Cos(a))*r)+Yp(.12*FMath::Sin(a)+.20-.16*t*t));
                }
                Dibujo.Tubo(fibra,.082,z?0xB28ADF:0x7865BD,8);
                for(int k=1;k<66;k+=3)Bola(fibra[k],.109,z?0xB089E1:0x8067B6,7);
            }
        }
        Guia(eje(-.04)+Yp(.3),TEXT("Fibras de HbS"),Mora,-1,.29);
        Guia(eje(.46)-Z(1.35),TEXT("Contorno celular"),Coral,1,.74);
        Rotular(TEXT("Eritrocito con fibras de HbS"),TEXT("Forma celular ilustrativa"),
            TEXT("Fibras ampliadas   ·   representación sin escala"),TEXT(""),0.);
    }
}
void FVisor::Aparato(V p,double avance,uint32 color)
{
    // Dos ramas de un esquema de electroforesis de frontera móvil.
    TArray<V> vaso,liquido;
    const double base=2.37,cota=-.29;
    const V iz=p-Xp(1.10),de=p+Xp(1.10);
    vaso.Add(iz+Z(base));
    liquido.Add(iz+Z(cota-avance));
    for(int i=0;i<=48;++i)
    {
        const double a=Pi*i/48.;
        const V v=p+V(-1.1*FMath::Cos(a),.0,-1.94-1.1*FMath::Sin(a));
        vaso.Add(v);liquido.Add(v);
    }
    vaso.Add(de+Z(base));liquido.Add(de+Z(cota+avance));
    Dibujo.Capa=1;Dibujo.Tubo(vaso,.447,0x9ABFD8,26);Dibujo.Capa=0;
    Dibujo.Tubo(liquido,.351,0x953649,22);
    for(int i=0;i<2;++i)
    {
        const V c=i?de:iz;
        Anillo(c+Z(base),Xp(1.),Yp(1.),.445,0xABBCCD,.045,36);
        Anillo(c+Z(cota),Xp(1.),Yp(1.),.457,0x779BB1,.017,36);
        const V f=c+Z(cota+(i?avance:-avance));
        Anillo(f,Xp(1.),Yp(1.),.375,color,.041,36);
        Dibujo.Bola(f,V(.377,.377,.06),color,FRotator::ZeroRotator,24);
        Trazo(c+Z(1.99),c+Z(2.98),.109,0xD2B284,18);
        Trazo(c+Z(2.93),c+Z(2.93)+Xp((i?1.:-1.)*.55),.075,0x4F8A9B,12);
    }
    const V marca=de+Xp(.78);
    Trazo(marca+Z(cota),marca+Z(1.61),.019,Gris);
    for(int j=0;j<=10;++j)
    {
        const V h=marca+Z(cota+1.90*j/10.);
        Trazo(h,h-Xp(j%5?.094:.18),.014,GrisSuave);
    }
    Trazo(marca+Z(cota+avance),de+Xp(.39)+Z(cota+avance),.025,color);
}
void FVisor::Movilidad()
{
    const double a=Suave(U,.088,.771);
    const double x=1.52*a;
    Camara=FToma{V(.0,.0,-.2),8.10,-102.,17.}.Hacia(FToma{V(0.,.0,.57),7.24,-90.,5.},Suave(U,.07,.91));
    Aparato(Xp(-3.),x*2.23/2.63,Celeste);
    Aparato(Xp(3.),x,Dorado);
    Guia(V(-1.90,.39,-.29+x*2.23/2.63),TEXT("HbA"),Celeste,-1,.35);
    Guia(V(4.10,.39,-.29+x),TEXT("HbS"),Dorado,1,.34);
    Guia(V(-4.10,.39,-.29),TEXT("Nivel inicial"),Gris,-1,.69);
    Rotular(TEXT("Electroforesis   ·   Pauling y cols., 1949"),TEXT("Fronteras móviles ilustradas"),
        TEXT("Distancias proporcionales a las movilidades publicadas"),TEXT(""),0.);
}
void FVisor::Fetal()
{
    if(U<.551)
    {
        Camara={CentroF,8.89-.81*U,-116.+52.*U,13.+9.*U};
        for(int j=0;j<4;++j)Pieza(P_Fetal0+j);
        Atomos(HemoF0,HemoF0Lig,0.,Cero,1.15);Atomos(HemoF1,HemoF1Lig,0.,Cero,1.15);
        Atomos(HemoF2,HemoF2Lig,0.,Cero,1.15);Atomos(HemoF3,HemoF3Lig,0.,Cero,1.15);
        Guia(CentrosF[1]+Yp(.6),TEXT("Gamma 1"),ColorGamma,1,.30);
        Guia(CentrosF[3]+Yp(.68),TEXT("Gamma 2"),ColorGamma,-1,.66);
        Guia(CentrosF[0],TEXT("Alfa 1"),Coral,-1,.27);
        Guia(CentrosF[2],TEXT("Alfa 2"),Coral,1,.71);
        Rotular(TEXT("Hemoglobina fetal   ·   PDB 1FDH"),TEXT("Dos alfa y dos gamma"),
            TEXT("La respuesta de HbF a la hidroxiurea varía"));
    }
    else
    {
        const double k=Suave(U,.551,.95);
        const V iz=-Xp(.941),de=Xp(.941);
        Camara={V(.0,.19,.03),2.64-.30*k,-84.-13.*k,19.-9.*k};
        Atomos(Fenil,FenilLig,0.,iz,1.12,0x4A749B);
        Atomos(Leucina,LeucinaLig,0.,iz,1.12,0x4781A7);
        Atomos(Treonina,TreoninaLig,0.,iz,1.26,0xDC9B52);
        Atomos(FenilF,FenilFLig,0.,de,1.12,0x4C988A);
        Atomos(LeucinaF,LeucinaFLig,0.,de,1.12,0x438B73);
        Atomos(Glutamina,GlutaminaLig,0.,de,1.26,0x81EEC1);
        Guia(iz+Pos87[0],TEXT("Beta 87   ·   Thr"),Dorado,-1,.25);
        Guia(de+Pos87[1],TEXT("Gamma 87   ·   Gln"),Verde,1,.28);
        Guia(iz+Fenil[5].T,TEXT("En HbS"),Celeste,-1,.75);
        Guia(de+FenilF[5].T,TEXT("En HbF"),ColorGamma,1,.76);
        Rotular(TEXT("Entorno del sitio 87   ·   2HBS y 1FDH"),TEXT("Dos cristales alineados"),
            TEXT("Un cambio local contribuye a dificultar la asociación"));
    }
}
void FVisor::Cohorte()
{
    // Regreso de escala. Las células no representan a los dos grupos del ensayo.
    const double k=Suave(U,.0,1.);
    const V p=V(-.42+.78*k,.35,.32*FMath::Sin(U*Pi));
    Camara=FToma{p,8.20,-93.,18.}.Hacia(FToma{p,15.8,-115.,7.},k);
    Globulo(p,3.91,.82,FRotator(14.*k,11.*k,-76.+39.*k),true);
    EnSangre(p,.29+U*.77,21.*U);
    Rotular(TEXT("Eritrocitos   ·   cierre del recorrido"),TEXT("Células ilustrativas"),
        TEXT("Los resultados del ensayo se leen por grupo"),TEXT("µm"));
}
