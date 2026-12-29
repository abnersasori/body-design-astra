// Dos conjuntos de medidas independientes. El mapa de densidad y las posiciones
// atómicas proceden de cristales. La curva funcional se calcula con AstraBohr.
void FVisor::Mapa()
{
    if(Paso==40)
    {
        const double k=Suave(U,.0,1.);
        Camara={CentroT,9.76-1.31*k,-120.+53.*k,14.+11.*k};
        if(U<.608)
        {
            Pieza(P_Mapa55);
            Guia(CentrosT[0]+Yp(.96),TEXT("Volumen de alfa"),Celeste,1,.32);
            Guia(CentrosT[3]+Yp(.82),TEXT("Volumen de beta"),Celeste,-1,.73);
            Rotular(TEXT("Densidad de 2DN2   ·   filtrada a 5,5 Å"),TEXT("Demostración de resolución"),
                TEXT("Datos modernos   ·   contorno a 0,9 σ"));
        }
        else
        {
            Tetramero(0.,0.,false);
            Guia(CentrosT[0]+Yp(.19),TEXT("Cadena alfa"),Coral,1,.30);
            Guia(CentrosT[3]+Yp(.89),TEXT("Cadena beta"),Celeste,-1,.71);
            Guia(HierrosT[0],TEXT("Hemo"),Dorado,1,.68);
            Rotular(TEXT("Modelo humano actual   ·   PDB 2DN2"),TEXT("Detalle a 1,25 Å"),
                TEXT("Las cintas siguen carbonos alfa del modelo"));
        }
    }
    else
    {
        const FToma conjunto{CentroT,8.45,-67.,25.},sitio{V(0.,.0,.0),2.34,-80.,25.};
        const FToma ajuste{V(.0,.0,.0),1.68,-109.,34.};
        Camara=U<.51?conjunto.Hacia(sitio,Suave(U,.0,.514)):sitio.Hacia(ajuste,Suave(U,.51,.971));
        if(U<.345)Tetramero(0.,0.,false);
        else
        {
            Hemo(0,0.,Cero,.94,false,true);
            Atomos(HisDist,HisDistLig,0.,Cero,.94,0x9875BB);
        }
        if(U>.24)Pieza(P_Mapa125);
        Guia(HierrosT[0],TEXT("Hierro"),Dorado,1,.31);
        if(U>.365)
        {
            Guia(SitiosT[1],TEXT("His58"),Mora,-1,.29);
            Guia(SitiosT[0],TEXT("His87"),Celeste,-1,.73);
            Guia(Hemo0[14].T,TEXT("Anillo del hemo"),Coral,1,.69);
        }
        Rotular(TEXT("Densidad electrónica   ·   PDB 2DN2"),TEXT("Mapa ponderado   ·   1,25 Å"),
            TEXT("Hemo alfa y dos histidinas   ·   contorno a 1,4 σ"));
    }
}
void FVisor::Planos()
{
    const double enfoque=Suave(U,.037,.93);
    Camara={V(.075,.05,.07),2.37-.32*enfoque,-90.,40.-27.*enfoque};
    for(int e=0;e<2;++e)
    {
        const V d=Xp(e?.807:-.807);
        const V* nn=e?NitrogenosR:NitrogenosT;
        const V f=(e?HierrosR[0]:HierrosT[0])+d;
        const uint32 color=e?Verde:Coral;
        // La placa delgada contiene al plano de mínimos cuadrados. No aplanamos los cuatro N.
        Dibujo.Capa=1;
        Dibujo.Caja(d,V(.567,.475,.002),e?0x6FCABA:0xC7896E);
        Dibujo.Capa=0;
        for(int i=-2;i<=2;++i)
        {
            const V a=d+Xp(.23*i),b=d+Yp(.19*i);
            Trazo(a-Yp(.46),a+Yp(.46),.0036,0x558086,6);
            Trazo(b-Xp(.55),b+Xp(.55),.0036,0x558086,6);
        }
        for(int i=0;i<4;++i)
        {
            const V a=nn[i],b=nn[(i+1)%4];
            Trazo(d+V(a.X,a.Y,0.),d+V(b.X,b.Y,0.),.006,0x94AEC5,8);
        }
        Hemo(0,double(e),d,.789,e!=0);
        Halo(f,.082,Hierro);
        Guia(f,e?TEXT("Fe con O₂"):TEXT("Fe sin O₂"),color,e?1:-1,.733);
        if(e)Guia(Oxigeno0[1]+d,TEXT("Oxígeno"),Oxigeno,1,.27);
        else Guia(nn[2]+d,TEXT("Nitrógeno"),Nitrogeno,-1,.28);
    }
    Rotular(TEXT("Hemo alfa 1   ·   2DN2 y 2DN1"),TEXT("Dos modelos alineados"),
        TEXT("Las placas marcan el plano de los cuatro nitrógenos"));
}
void FVisor::Acoplamiento()
{
    const double q=ModeloR;
    const V fe=Interp(HierrosT[0],HierrosR[0],q),his=Interp(SitiosT[0],SitiosR[0],q);
    const V asp=Interp(SitiosT[2],SitiosR[2],q),tir=Interp(SitiosT[3],SitiosR[3],q);
    const V central=Interp(CentroT,CentroR,q),h=(asp+tir)*.5;
    const FToma inicial{V(.0,.02,-.023),2.01,-91.,13.};
    const FToma local{V(.0,.02,-.04),1.88,-118.,14.};
    const FToma conjunto{central,9.07,-60.,14.};
    const FToma entre{h,1.71,-84.-11.*q,9.};
    Camara=U<.317?inicial.Hacia(local,Suave(U,.0,.314)):
       U<.49?local.Hacia(conjunto,Suave(U,.327,.488)):
       U<.664?conjunto.Hacia(entre,Suave(U,.497,.664)):
       U<.86?entre:entre.Hacia(conjunto,Suave(U,.857,.994));
    if(U<.398)
    {
        Hemo(0,q,Cero,.94,true,true);
        Atomos(HisDist,HisDistLig,q,Cero,.89,0x9379BC);
        Guia(his,TEXT("His87 proximal"),Celeste,-1,.74);
        Guia(fe,TEXT("Hierro"),Dorado,1,.67);
        Guia(Interp(SitiosT[1],SitiosR[1],q),TEXT("His58 distal"),Mora,-1,.28);
        if(q>.38)Guia(Oxigeno0[1]+V(.0,.0,.42*(1.-q)),TEXT("Oxígeno"),Oxigeno,1,.27);
    }
    else
    {
        if(U<.586||U>.928)
        {
            Tetramero(q,.0,false);
            Guia(fe,TEXT("Hemo alfa 1"),Dorado,1,.33);
            Guia(Interp(CentrosT[2],CentrosR[2],q),TEXT("Alfa 2"),Coral,-1,.73);
            Halo(h,.35,Verde);
        }
        if(U>.476&&U<.933)
        {
            if(U>.586&&U<.928)
            {
                TArray<V> ladoA,ladoB;
                for(int j=0;j<11;++j)
                {
                    ladoA.Add(Interp(FlancoAT[j],FlancoAR[j],q));
                    ladoB.Add(Interp(FlancoBT[j],FlancoBR[j],q));
                }
                Dibujo.Tubo(ladoA,.045,0x925956,10);Dibujo.Tubo(ladoB,.045,0x3E759A,10);
            }
            Atomos(AspBeta,AspBetaLig,q,Cero,1.17,0x5D9EDC);
            Atomos(TirAlfa,TirAlfaLig,q,Cero,1.17,ColorAlfa);
            for(int i=0;i<11;++i)
            {
                const double k=(i+1.)/12.;
                Bola(Interp(asp,tir,k),.011,Verde,7);
            }
            Guia(asp,TEXT("Asp99 de beta 2"),Celeste,-1,.31);
            Guia(tir,TEXT("Tyr42 de alfa 1"),Coral,1,.71);
        }
        else Guia(h,TEXT("Contacto"),Verde,-1,.32);
    }
    Rotular(TEXT("Acoplamiento   ·   PDB 2DN2 y 2DN1"),
        q<.001?TEXT("T   ·   desoxi"):q>.999?TEXT("R   ·   oxi"):TEXT("Transición ilustrativa"),
        TEXT("Se comparan posiciones de referencia en dos cristales"));
}
void FVisor::CienSitios()
{
    // Una posición por sitio, agrupadas de a cuatro. La distribución espacial no
    // pretende inferir microestados ni la saturación de cada molécula individual.
    const int n=FMath::Clamp(FMath::RoundToInt(Satin()),0,100);
    const double k=Paso==44?Suave(U,.0,.32):1.;
    const double rot=Paso==44?U:1.+U;
    Camara={Cero,Escalon(8.4,38.,k),-96.+6.*rot,11.-4.*rot};
    for(int j=0;j<25;++j)
    {
        const int f=j/5-2,c=j%5-2;
        const V centro=V(7.1*c,-.39*c*c-.27*f*f+.165*FMath::Sin(.75*j+rot*3.),6.78*f);
        const double giro=(Semilla(j+57)-.5)*.33+.085*FMath::Sin(j*7.+rot*6.);
        const V ax=V(FMath::Cos(giro),0.,FMath::Sin(giro)),az=V(-ax.Z,0.,ax.X);
        Bola(centro-Yp(.39),.96,0x3D455F,12);
        for(int i=0;i<4;++i)
        {
            const bool alfa=i==0||i==3;
            const V l=centro+ax*((i%2?1.:-1.)*1.24)+az*((i<2?1.:-1.)*1.18);
            const V sitio=l+Yp(1.31);
            const bool lleno=((j*4+i)*37+11)%100<n;
            Dibujo.Bola(l,V(1.45,1.29,1.44),alfa?0x97535D:0x3D709C,FRotator::ZeroRotator,14);
            Anillo(sitio,ax,az,.68,lleno?0x638E9C:0xC7955D,.085,16);
            if(lleno)Pareja(sitio+Yp(.34),.436,ax+az*.54);
            else Bola(sitio,.24,Hierro,8);
        }
    }
    Rotular(TEXT("25 moléculas   ·   100 sitios"),TEXT("Recuento ilustrativo"),
        TEXT("Par celeste con O₂   ·   punto ámbar sin O₂"),TEXT(""),0.);
}
void FVisor::Bohr()
{
    const double acid=(7.44-Ph)/.40;
    const double aporte=Suave(acid,.49,.934);
    const V his=SitiosT[4],asp=SitiosT[5],medio=(his+asp)*.5;
    const V referencia=CentroT;
    const FToma conjunto{referencia,8.41,-168.,12.};
    const FToma grupo{medio,1.93,-168.+21.*U,14.};
    Camara=conjunto.Hacia(grupo,Suave(U,.024,.345));
    if(U<.21)
    {
        Tetramero(0.,0.,false);
        Halo(medio,.32,Mora);Guia(medio,TEXT("Extremo de beta"),Mora,1,.33);
    }
    else
    {
        Atomos(HisBeta,HisBetaLig,0.,Cero,1.08,0x58A6D5);
        Atomos(AcidoBeta,AcidoBetaLig,0.,Cero,1.08,0xD18175);
        for(int i=0;i<6;++i)Bola(Interp(his,asp,(i+.5)/6.),.009,Verde,7);
        const V destino=Interp(his,asp,.34);
        const V h=Arco(his+V(-.51,.18,.48),his+V(-.25,-.38,.22),destino,aporte);
        Bola(h,.048,Proton,16);Halo(h,.077,Proton);
        Guia(AcidoBeta[1].T,TEXT("Asp94"),Coral,1,.31);
        Guia(HisBeta[5].T,TEXT("His146"),Celeste,-1,.71);
        Guia(h,TEXT("Protón"),Dorado,-1,.26);
    }
    Rotular(TEXT("Extremo de beta 1   ·   PDB 2DN2"),TEXT("Protonación ilustrativa"),
        TEXT("Uno de varios contactos sensibles al pH   ·   H⁺ ampliado"));
}
