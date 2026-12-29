// La ATP sintasa requiere proteínas traducidas en dos compartimentos. Los modelos
// se muestran en su contexto y conservan por separado especie, escala y procedencia.
static const V NucleoOxidativo(-3.24,-.18,.41),Organelo(3.43,.64,.12);
static const V GenomaNuclear=NucleoOxidativo+V(.31,.83,.66);
static const V GenomaMito=Organelo+V(-.86,.564,.08);
static const V SitioMotor=Organelo+V(.806,.447,-.180);
static const V EntradaTOM=Organelo+V(.46,.13,.823);
static const FToma PlanoCelula{Cero,15.92,-93.,9.};
static const FToma PlanoMito{Organelo,3.96,-91.,11.};
static const FToma PlanoPol{CentroPol,20.44,-99.,17.};
static const FToma PlanoPolExt{CentroPol,31.,-96.,11.};
static const FToma Plano80S{V(.56,-.56,6.68),36.16,-115.,10.};
static const FToma PlanoTIM{V(0.,0.,-.97),10.52,-74.,14.};
static const FToma PlanoBeta{CentroBetaATP,11.46,-87.,6.};
static const FToma Plano114{V(.70,0.,-7.2),36.,-81.,14.};

void FVisor::RodarMotor(double separacion,double desplegar,V d,double escala)
{
    // Coinciden la pose y las coordenadas de FAstraTurbina al entrar al paso 114.
    for(int j=0;j<27;++j)
    {
        const bool mitocondrial=j==18||j==23;
        if(!mitocondrial&&desplegar<=.00001)continue;
        const bool anillo=j>=8&&j<=15;
        const bool motor=j==6||j==16||j==17;
        const V v=anillo?V(-3.,0.,3.8):j<6||j==7?V(-1.1,0.,-2.7):
            motor?V(-2.,0.,-.25):mitocondrial?V(4.,1.,2.7):V(4.3,-.4,.0);
        const double k=separacion+(mitocondrial?0.:6.78*(1.-desplegar));
        Pieza(P_Motor0+j,d+v*(k*escala),escala);
    }
}

void FVisor::Bicapa(V centro,double ancho,double fondo,double hueco,bool canalDoble,double escala)
{
    // Sección de la bicapa. Dos hileras de cabezas polares y colas hacia dentro.
    // La altura y el número de lípidos se reducen gráfica y esquemáticamente.
    const int n=FMath::RoundToInt(ancho/.937),h=FMath::RoundToInt(fondo/.886);
    for(int i=-n;i<=n;++i)for(int j=-h;j<=1;++j)
    {
        const double x=i*.937+.401*((h+j)%2);
        const double y=j*.886;
        const double a=FMath::Sin(i*1.861+j*2.14);
        const double q=canalDoble?FMath::Abs(x)-2.45:x;
        if(q*q+y*y<hueco*hueco||(canalDoble&&FMath::Abs(x)<2.4&&y>-.6))continue;
        if(!canalDoble&&FMath::Abs(x)<hueco+.94&&y>-.51)continue;
        const V base=centro+V(x+.064*a,y+.053*FMath::Sin(j*2.31+i),.114*a+.0017*x*x)*escala;
        for(int lado:{-1,1})
        {
            const V cabeza=base+Z(lado*1.66*escala);
            Bola(cabeza,.296*escala,lado>0?0x609EB7:0x4A819F,9);
            for(int s:{-1,1})
            {
                const V ini=cabeza+V(.142*s,0.,-.225*lado)*escala;
                const V fin=base+V(.172*s,.15*a,.083*lado)*escala;
                Dibujo.Tubo({ini,Interp(ini,fin,.53)+Yp((.11*a-.067*s)*escala),fin},.110*escala,s<0?0x456477:0x4A7287,6);
            }
        }
    }
}
void FVisor::DobleHelice(V a,V b,double radio,double vueltas,double fase)
{
    if(radio<.0001)return;
    const V eje=(b-a).GetSafeNormal();
    V x,y;eje.FindBestAxisVectors(x,y);
    TArray<V> c,d;
    const int n=FMath::Clamp(FMath::CeilToInt(22.*vueltas),18,120);
    for(int j=0;j<=n;++j)
    {
        const double k=double(j)/n;
        const double u=2.*Pi*vueltas*k+fase;
        const V p=Interp(a,b,k);
        const V v=(x*FMath::Cos(u)+y*FMath::Sin(u))*radio;
        c.Add(p+v);d.Add(p-v);
        if(j%2==0)Trazo(p-v,p+v,.094*radio,j%4==0?0xC892C1:0x909CDC,6);
    }
    Dibujo.Tubo(c,.187*radio,0x709EE4);Dibujo.Tubo(d,.187*radio,0xEE96B4);
}
void FVisor::Acordeon(V p,double ancho)
{
    // Mitocondria seccionada y crestas. El nucleoide se agranda para seguir la ruta.
    const double r=ancho;
    Corte(p,V(1.,.402,.481)*r,0xCF7854,0x963F3D,.41,56);
    Corte(p+Yp(.014*r),V(.949,.376,.412)*r,0xEDAC62,0x633B54,.425,48);
    for(int i=0;i<9;++i)
    {
        const double x=-.78+.191*i;
        const double limite=.383*FMath::Sqrt(1.-x*x);
        const double signo=i%2==0?1.:-1.;
        TArray<V> pliegue,interno;
        for(int j=0;j<=28;++j)
        {
            const double t=Pi*j/28.;
            const double s=FMath::Sin(t),c=FMath::Cos(t);
            const double altura=signo*(limite-.467*(1.-.59*x*x)*s);
            const V v=p+V(x+.048*c+.031*s,.127+.062*s,altura)*r;
            pliegue.Add(v);interno.Add(v-Yp(.070*r));
        }
        Dibujo.Tubo(interno,.036*r,0xA34D4A,9);
        Dibujo.Tubo(pliegue,.018*r,0xFFC67A,9);
        for(int j=5;j<=25;j+=5)Bola(pliegue[j]+Yp(.011*r),.018*r,0xFFE2A1,7);
    }
    for(int i=0;i<32;++i)
    {
        const V t=V(1.48*(Semilla(i+92)-.5),-.19+.23*Semilla(i+8),.573*(Semilla(i+68)-.5));
        if(t.X*t.X+5.8*t.Z*t.Z>.71)continue;
        Bola(p+t*r,.016*r,0xD88C81,7);
    }
    TArray<V> a,b;
    for(int j=0;j<=90;++j)
    {
        const double t=2.*Pi*j/90.;
        const V punto=GenomaMito+V(.245*FMath::Cos(t),.034*FMath::Sin(t*3.),.175*FMath::Sin(t));
        const V v=V(.024*FMath::Cos(t)*FMath::Cos(9.*t),.023*FMath::Sin(9.*t),.024*FMath::Sin(t)*FMath::Cos(9.*t));
        a.Add(punto+v);b.Add(punto-v);
        if(j%2==1)Trazo(punto-v,punto+v,.0057,0x88D6BE,6);
    }
    Dibujo.Tubo(a,.0114,0x69E0B8,8);Dibujo.Tubo(b,.0114,0x99D6E2,8);
}
void FVisor::Citologia(bool toda)
{
    if(toda)
    {
        Corte(V(.0,-.71,-.35),V(9.81,5.45,6.48),0x7F9EBD,0x394C71,.478,76);
        const V p=NucleoOxidativo;
        Corte(p,V(3.63,3.29,3.41),0xA377C6,0x563E7C,.433,60);
        Corte(p,V(3.49,3.18,3.30),0x946ECC,0x3B3166,.442,56);
        for(int i=0;i<14;++i)
        {
            const double a=2.*Pi*i/14.;
            const V q=p+V(1.76*FMath::Cos(a),-.60+.36*Semilla(31+i),1.69*FMath::Sin(a));
            const V w=V(-FMath::Sin(a),.255,FMath::Cos(a))*.52;
            DobleHelice(q-w,q+w,.09,1.6,1.36*i);
        }
        Dibujo.Bola(p+V(-1.26,.015,-.966),V(.75,.62,.83),0x53428A,FRotator(24.,6.,.0),24);
        // Señales de ARN y ribosomas libres alrededor del núcleo.
        for(int k=0;k<7;++k)
        {
            TArray<V> tramo;
            const double a=1.47+k*.683;
            for(int j=0;j<=25;++j)
            {
                const double u=a+.79*j/25.;
                const double r=4.16+.21*(k%3)+.146*FMath::Cos(5.*u);
                const V q=p+V(r*FMath::Cos(u),-1.4-.22*FMath::Sin(u*4.),r*FMath::Sin(u));
                tramo.Add(q);
                if(j%3==0)Bola(q+Yp(.12),.101,0x9EB6DE,8);
            }
            Dibujo.Tubo(tramo,.11,0x5F8EB2,8);
        }
        for(int j=0;j<52;++j)
        {
            const V v=V(-6.3+14.*Semilla(j+30),-1.91+2.34*Semilla(j+25),-4.7+9.*Semilla(j+87));
            if((v-NucleoOxidativo).Length()<3.93||(v-Organelo).Length()<2.33)continue;
            const double r=.075+.064*Semilla(j+96);
            Bola(v,r,0x5EB7C7,8);Bola(v-Z(r*1.17),r*.682,0x5486B6,8);
        }
        Mitocondria(V(2.43,-1.33,3.89),1.54,FRotator(18.,12.,4.));
        Mitocondria(V(4.55,-1.78,-3.28),1.42,FRotator(-21.,-4.,-3.));
        DobleHelice(GenomaNuclear+V(-1.27,.0,-.58),GenomaNuclear+V(1.27,.0,.58),.202,2.74,.22);
    }
    Acordeon(Organelo,2.03);
}
void FVisor::DosADN()
{
    if(U<.192)
    {
        RodarMotor(0.,1.);
        Bicapa(V(.51,.0,.0),15.6,4.8,5.41);
        const FToma inicio{V(.2,.0,-1.1),17.4,-94.,3.};
        Camara=inicio.Hacia(FToma{Cero,62.,-90.,7.},Suave(U,.0,.192));
        Guia(CentroBetaATP,TEXT("Subunidad beta"),Mora,-1,.69);
        Guia(CentroSubunidad6,TEXT("Subunidad a"),Coral,1,.29);
        Rotular(TEXT("ATP sintasa   ·   PDB 8H9S"),TEXT("Membrana interna ilustrada"),
            TEXT("¿De dónde salen las piezas de esta proteína?"));
        return;
    }
    const double q=Suave(U,.192,.428);
    Citologia(U>.354);
    if(U<.343)
    {
        RodarMotor(.0,1.,SitioMotor,.001);
        Bicapa(SitioMotor+Xp(.00051),15.6,4.8,5.41,false,.001);
    }
    const FToma origen{SitioMotor,.062,-90.,7.};
    const FToma gen{GenomaNuclear,3.23,-88.,11.};
    Camara=U<.428?origen.Hacia(PlanoMito,q):
        U<.636?PlanoMito.Hacia(PlanoCelula,Suave(U,.428,.636)):
        U<.876?PlanoCelula:PlanoCelula.Hacia(gen,Suave(U,.864,1.));
    if(U<.479)
    {
        // La posición avanza con el tamaño del campo. La guía queda centrada durante el retroceso.
        if(U<.428)Camara.Centro=Interp(SitioMotor,Organelo,(Camara.Alto-origen.Alto)/(PlanoMito.Alto-origen.Alto));
        const double radio=FMath::Clamp(.021+.082*(Camara.Alto-origen.Alto),.021,.122);
        Anillo(SitioMotor+Yp(.024),Xp(1.),Z(1.),radio,Dorado,.053*radio);
        Guia(SitioMotor,TEXT("ATP sintasa"),Dorado,1,.36);
        Guia(GenomaMito,TEXT("ADN mitocondrial"),Verde,-1,.72);
    }
    else
    {
        Guia(GenomaNuclear,TEXT("ADN nuclear"),Mora,-1,.31);
        Guia(GenomaMito,TEXT("ADN mitocondrial"),Verde,1,.72);
        Guia(Organelo+V(1.49,.21,.39),TEXT("Mitocondria"),Dorado,1,.34);
        if(U>.602&&U<.893)Guia(NucleoOxidativo+V(-2.2,.4,-2.),TEXT("Núcleo"),Mora,-1,.73);
    }
    Rotular(U<.50?TEXT("Membrana interna   ·   cresta"):TEXT("Célula humana con mitocondrias"),
        TEXT("Contexto celular ilustrativo"),TEXT("Los dos genomas se amplían para identificarlos"),TEXT("µm"));
}

template<int N>void FVisor::Acido(const V(&traza)[N],const V(&bases)[N],uint32 color,double radio,int corte)
{
    TArray<V> camino;
    for(int i=0;i<N;++i)
    {
        if(i==corte)
        {
            Dibujo.Tubo(camino,radio*.73,color,9);camino.Reset();
        }
        camino.Add(traza[i]);
        Bola(traza[i],radio,color,9);
        const V centro=Interp(traza[i],bases[i],.865);
        Trazo(traza[i],centro,radio*.44,color);
        Bola(bases[i],radio*.81,color,9);
    }
    Dibujo.Tubo(camino,radio*.73,color,9);
}
void FVisor::DepositoADN(bool corte)
{
    // Se visualiza una estructura humana de elongación. Las coordenadas de la
    // cadena molde y del ARN se mantienen fijas para que el observador pueda leerlas.
    Pieza(corte?P_Rpb1Abierto:P_Rpb1);
    Pieza(corte?P_Rpb2Abierto:P_Rpb2);
    Pieza(corte?P_RpbRestoAbierto:P_RpbResto);
    Acido(DnaMolde,DnaMoldeBases,0x77A5F0,.168);
    Acido(DnaLibre,DnaLibreBases,0xE68EBA,.164,4);
    Acido(MrnaPol,MrnaPolBases,Verde,.187);
    for(int j=0;j<25;++j)
    {
        const int h=j<4?36-j:24-j;
        const V a=DnaLibreBases[j],b=DnaMoldeBases[h];
        if((b-a).Length()<.83)Trazo(a,b,.031,0xA9A7DB);
    }
}
void FVisor::PoroHumano(double h)
{
    // Ocho sectores generados con las transformaciones del ensamblaje del PDB.
    // El modelo integrado se empaqueta con cuatro nanómetros por unidad.
    const bool abierto=h>.237&&h<.83;
    for(int j=0;j<8;++j)
    {
        if(abierto&&(j==1||j==2||j==3))continue;
        Pieza(P_Poro0+j);
    }
    for(int j=0;j<36;++j)
    {
        const double a=2.*Pi*j/36.;
        if(abierto&&FMath::Sin(a)>.427)continue;
        const V x=XY(a);
        const V d=XY(a+Pi*.5);
        for(int s:{-1,1})
        {
            TArray<V> borde;
            for(int i=0;i<8;++i)
            {
                const double radio=14.2+1.75*i;
                const V t=x*radio+Z((3.95-.84*FMath::Cos(.75*i))*s);
                borde.Add(t);
                if(i>=2)
                {
                    Trazo(t-d*(radio*Pi/36.),t+d*(radio*Pi/36.),.31,s>0?0x477994:0x5A5D8D);
                }
            }
            Dibujo.Tubo(borde,.20,s>0?0x49788E:0x545F88);
        }
    }
    const double avance=Suave(h,.015,.98);
    const V ancla=Z(-13.+27.*avance);
    TArray<V> mensaje;
    for(int i=0;i<=103;++i)
    {
        const double t=i/103.;
        const double g=4.*Pi*t;
        const V v=ancla+V(2.13*FMath::Sin(g+.67)*FMath::Cos(t*2.68),1.63*FMath::Cos(g),
            8.73*(t-.5)+.64*FMath::Cos(g));
        mensaje.Add(v);
        if(i%18==5)
        {
            Dibujo.Bola(v,V(1.21,.88,1.07),i%3==0?0xDFBA7E:0x68B8A1,FRotator(18.*i,7.*i,15.*i),14);
        }
    }
    Dibujo.Tubo(mensaje,.29,Verde,10);
    Camara=FToma{V(.0,.0,-3.04),54.,-105.,-54.}.Hacia(
        FToma{V(.0,.0,.0),32.,-88.,4.},Suave(h,.0,.47));
    if(h>.475)Camara=Camara.Hacia(FToma{V(.0,.0,8.),45.,-76.,47.},Suave(h,.477,1.));
    Guia(mensaje[53],TEXT("ARN y proteínas"),Verde,1,avance<.5?.71:.26);
    Guia(V(-11.84,-.05,-3.),TEXT("Poro nuclear"),Mora,-1,.74);
    if(abierto)
    {
        Guia(V(1.,.0,10.62),TEXT("Citoplasma"),Celeste,-1,.255);
        Guia(V(.0,-1.,-10.42),TEXT("Núcleo"),Mora,1,.76);
    }
    Rotular(TEXT("Poro nuclear humano   ·   PDB 7R5J"),abierto?TEXT("Corte ilustrativo"):TEXT("Modelo integrativo"),
        TEXT("Carga ilustrativa   ·   ocho sectores en el poro completo"),TEXT("nm"),4.);
}
void FVisor::Polimerasa()
{
    if(U<.665)
    {
        const double t=Suave(U,.002,.137);
        const bool abierto=U>.206;
        DepositoADN(abierto);
        const FToma nucleo{V(.0,.0,-.06),8.62,-94.,15.};
        Camara=U<.169?PlanoPolExt.Hacia(PlanoPol,t):
            U<.476?PlanoPol.Hacia(nucleo,Suave(U,.169,.409)):
            nucleo.Hacia(FToma{V(.0,.0,1.23),10.85,-76.,18.},Suave(U,.47,.66));
        if(abierto)
        {
            const double t0=Suave(U,.239,.575);
            const int n=FMath::Clamp(FMath::RoundToInt(t0*10.),0,10);
            Halo(MrnaPol[n],.337,Verde);
            Guia(MrnaPol[5],TEXT("ARN naciente"),Verde,-1,.28);
            Guia(DnaMolde[28],TEXT("ADN molde"),Celeste,1,.73);
            Guia(DnaLibre[2],TEXT("Otra hebra"),Mora,1,.27);
        }
        else
        {
            Guia(DnaLibre[21],TEXT("ADN"),Mora,1,.28);
            Guia(CentroPol+V(-3.,4.,-.72),TEXT("ARN polimerasa II"),Celeste,-1,.69);
        }
        Rotular(TEXT("Transcripción humana   ·   PDB 8XSO"),abierto?TEXT("Ventana en el complejo"):TEXT("Criomicroscopía   ·   2,7 Å"),
            TEXT("Ejemplo de elongación   ·   el gen se ilustra por separado"));
    }
    else PoroHumano((U-.665)/.335);
}
void FVisor::Precursor(const TArray<V>& v,double radio,bool enviar)
{
    if(v.Num()<2)return;
    Dibujo.Tubo(v,radio*.52,0xBC94DD,10);
    for(int j=0;j<v.Num();++j)
    {
        const bool guia=enviar&&j<6;
        Bola(v[j],radio*(guia?1.12:1.),guia?Dorado:j%4==0?0x9372C7:0xB899EE,13);
        if(guia&&j==0)Halo(v[j],radio*1.53,Hierro);
    }
}
void FVisor::Citoplasma()
{
    const double entrar=Suave(U,.0,.165);
    const double detalle=Suave(U,.115,.30);
    const double separar=Suave(U,.235,.391)*(1.-Suave(U,.502,.70));
    const bool abierta=U>.143;
    const V d=Z((1.-entrar)*6.62+1.53*detalle)-Yp(.94*detalle);
    Pieza(abierta?P_GrandeCorte:P_Grande,d);
    Pieza(abierta?P_PequenaCorte:P_Pequena,-Z(d.Z)+Yp(d.Y));
    const V a=V(.25,-.39,1.58)*separar,b=V(-.41,-.26,1.71)*separar;
    Pieza(P_ARNtA,a);Pieza(P_ARNtP,b);
    TArray<V> rna;
    for(int i=0;i<=14;++i)
    {
        const double t=i/14.;
        rna.Add(Mensaje[0]+V(-9.31*(1.-t),.26*FMath::Sin(t*Pi*6.),1.67*FMath::Sin(t*2.*Pi))*(1.-t));
    }
    for(int j=1;j<17;++j)rna.Add(Mensaje[j]);
    Dibujo.Tubo(rna,.091,Verde,11);
    const int codon=U<.402?4:7;
    for(int i=0;i<17;++i)
    {
        const bool elegido=i>=codon&&i<codon+3;
        Bola(Mensaje[i],elegido?.233:.158,elegido?Dorado:Verde,13);
    }
    const FToma general{V(.0,.0,6.73),46.,-128.,11.};
    const FToma centros{V(.62,.54,2.87),10.67,-79.,-2.};
    const FToma enlaces{V(1.34,.0,7.70),8.82,-80.,12.};
    const FToma sale{V(1.61,.0,11.05),11.76,-91.,8.};
    Camara=U<.15?general.Hacia(Plano80S,entrar):
        U<.458?Plano80S.Hacia(centros,Suave(U,.148,.372)):
        U<.697?centros.Hacia(enlaces,Suave(U,.458,.694)):
        enlaces.Hacia(sale,Suave(U,.69,.99));
    if(U<.602)
    {
        Guia(Mensaje[codon+1],TEXT("Codón"),Dorado,-1,.72);
        Guia(U<.402?AnticodonARNtP[1]+b:AnticodonARNtA[1]+a,TEXT("Anticodón"),Verde,1,.73);
        if(U>.257)Guia(MedioARNtA+a,TEXT("ARNt adaptador"),Verde,1,.26);
        else Guia(V(-5.3,7.48,12.8)+d,TEXT("Ribosoma 80S"),Celeste,-1,.29);
    }
    // Dos posiciones proceden del complejo. El resto ilustra el crecimiento y
    // permite seguir el extremo inicial en el paso de importación.
    const double n=Suave(U,.352,.94);
    TArray<V> aa;
    for(int i=0;i<18;++i)
    {
        const double x=(17.-i)*n/17.;
        const V v=Naciente[0]+V(.43*FMath::Sin(11.*x)+.12*x,.36*FMath::Sin(17.*x)+3.12*x,5.39*x);
        aa.Add(v);
    }
    aa.Add(Naciente[1]);
    if(n>.01)Precursor(aa,.183,U>.684);
    if(U>=.602)
    {
        Guia(Naciente[1],TEXT("Péptido"),Mora,-1,.68);
        Guia(MedioARNtA+a,TEXT("ARN de transferencia"),Verde,1,.745);
        if(U>.712)Guia(aa[2],TEXT("Señal de destino"),Dorado,1,.27);
    }
    Rotular(TEXT("Ribosoma del citosol   ·   PDB 6Y0G"),TEXT("Crecimiento ilustrativo"),
        TEXT("Lectura por tripletes   ·   cadena y señal ampliadas"));
}

void FVisor::Importacion()
{
    if(U<.192)
    {
        Acordeon(Organelo,2.03);
        TArray<V> cadena;
        const double a=Suave(U,.0,.183);
        for(int j=0;j<26;++j)
        {
            const double b=j/25.;
            cadena.Add(EntradaTOM+V(-1.04*b+.092*FMath::Sin(21.*b),.037*FMath::Sin(20.*b),
                1.02*(1.-a)+.884*b+.064*FMath::Cos(b*21.)));
        }
        Precursor(cadena,.044,true);
        Anillo(EntradaTOM,Xp(1.),Z(1.),.139,Dorado,.013);
        Camara=FToma{Organelo+Z(.53),4.79,-95.,8.}.Hacia(FToma{EntradaTOM,.711,-89.,12.},Suave(U,.115,.203));
        Guia(cadena[1],TEXT("Señal de destino"),Dorado,-1,.28);
        Guia(EntradaTOM,TEXT("Membrana externa"),Celeste,1,.70);
        Rotular(TEXT("Destino   ·   mitocondria"),TEXT("Recorrido ilustrativo"),
            TEXT("Las primeras unidades doradas marcan la señal"),TEXT("µm"));
    }
    else if(U<.612)
    {
        Pieza(P_CanalA);Pieza(P_CanalB);Pieza(P_Tom22);Pieza(P_TomResto);
        Bicapa(Cero,12.91,5.43,2.53,true);
        const V canal=CentroCanalA;
        const double t=Suave(U,.233,.613);
        const V senal=canal+Z(5.97-11.75*t);
        TArray<V> cadena;
        for(int j=0;j<33;++j)
        {
            const double z=senal.Z+.301*j;
            const double r=.198+.346*Suave(FMath::Abs(z),2.,4.);
            cadena.Add(canal+V(r*FMath::Sin(1.78*j-1.23*t)+.32*Suave(z,2.26,4.39),
                r*FMath::Cos(1.24*j-.87*t),z));
        }
        Precursor(cadena,.177,true);
        const FToma total{V(.0,.0,2.81),16.59,-83.,19.};
        const FToma poro{canal+Z(.48),10.85,-76.,49.};
        const FToma salida{canal-Z(2.82),11.36,-102.,-26.};
        Camara=U<.391?total.Hacia(poro,Suave(U,.219,.391)):
            poro.Hacia(salida,Suave(U,.417,.606));
        Guia(canal+V(.2,1.13,1.37),TEXT("TOM40"),Celeste,-1,.31);
        Guia(V(-CentroTom22.X,-CentroTom22.Y,CentroTom22.Z),TEXT("TOM22"),Dorado,1,.32);
        Guia(cadena[1],TEXT("Señal"),Dorado,-1,.74);
        Guia(V(6.86,.0,1.71),TEXT("Bicapa externa"),Gris,1,.75);
        Rotular(TEXT("Complejo TOM humano   ·   PDB 7VDD"),TEXT("Tránsito ilustrativo"),
            TEXT("TOM40 forma el paso de la membrana externa"));
    }
    else if(U<.845)
    {
        const double t=Suave(U,.612,.845);
        Pieza(P_Tim17);Pieza(P_Tim23);Pieza(P_Tim44);
        Bicapa(Cero,10.64,4.13,3.42);
        Camara=FToma{V(.0,.0,-.7),11.15,-115.,13.}.Hacia(PlanoTIM,t);
        Guia(CentroTim17+Yp(.29),TEXT("Tim17"),Verde,-1,.32);
        Guia(CentroTim23+Yp(.13),TEXT("Tim23"),Celeste,1,.33);
        Guia(CentroTim44-Z(.31),TEXT("Tim44"),Mora,-1,.772);
        Guia(V(3.6,.32,-3.20),TEXT("Lado de la matriz"),Marfil,1,.741);
        Rotular(TEXT("TIM23 de levadura   ·   PDB 8E1M"),TEXT("Referencia de otra especie"),
            TEXT("Complejo de membrana interna   ·   se omiten los anticuerpos"));
    }
    else
    {
        Pieza(P_CintaBeta);
        Camara=FToma{CentroBetaATP,11.11,-112.,17.}.Hacia(PlanoBeta,Suave(U,.845,1.));
        Guia(CentroBetaATP+Z(1.6),TEXT("Subunidad beta"),Mora,-1,.34);
        Rotular(TEXT("Subunidad beta humana   ·   PDB 8H9S"),TEXT("Pieza de la cabeza catalítica"),
            TEXT("Forma en el conjunto final   ·   proteína de origen nuclear"));
    }
}
void FVisor::RibosomaMito(double t)
{
    const bool corte=t>.261;
    Pieza(corte?P_S39Corte:P_S39);Pieza(corte?P_S28Corte:P_S28);
    Pieza(P_TRNAmitoA);Pieza(P_TRNAmitoP);
    Pieza(P_Oxa1L);
    // El depósito contiene sólo la cola de OXA1L. La membrana aporta orientación
    // y queda separada del fragmento para mostrar qué parte no está resuelta.
    Bicapa(V(1.24,.0,6.32),17.82,4.43,2.23);
    TArray<V> peptido;
    for(const V& v:PeptidoMito)
    {
        peptido.Add(v);
        Bola(v,.222,0xFFC36E,11);
    }
    Dibujo.Tubo(peptido,.137,0xDB9753);
    TArray<V> a,b;
    for(const V& v:MensajeMito0)a.Add(v);
    for(const V& v:MensajeMito1)b.Add(v);
    Dibujo.Tubo(a,.167,Verde,10);Dibujo.Tubo(b,.167,Verde,10);
    const int indice=31-FMath::RoundToInt(31.*Suave(t,.214,.812));
    Halo(PeptidoMito[indice],.410,Dorado);
    const FToma grupo{V(.0,-2.31,-10.34),45.12,-140.,6.};
    const FToma canal{V(1.81,-.5,-7.07),26.40,-90.,6.};
    const FToma contacto{V(1.64,.23,-.92),15.20,-69.,-14.};
    Camara=t<.527?grupo.Hacia(canal,Suave(t,.05,.527)):
        canal.Hacia(contacto,Suave(t,.527,.94));
    if(t<.436)
    {
        Guia(CentroS39+Yp(4.21),TEXT("Subunidad 39S"),Verde,-1,.35);
        Guia(CentroS28+V(2.41,2.,-.29),TEXT("Subunidad 28S"),Celeste,1,.71);
    }
    if(t>.29)
    {
        Guia(PeptidoMito[t>.705?5:17],TEXT("Cadena naciente"),Dorado,1,.67);
        Guia(V(1.01,1.,.43),TEXT("Cola de OXA1L"),Verde,-1,.35);
    }
    if(t>.572)Guia(V(5.48,.71,4.76),TEXT("Membrana interna"),Celeste,1,.27);
    Rotular(TEXT("Mitorribosoma humano   ·   PDB 6ZM5"),corte?TEXT("Corte   ·   membrana ilustrada"):TEXT("Criomicroscopía   ·   2,89 Å"),
        TEXT("Se ve parte de OXA1L y un péptido de identidad no asignada"));
}
void FVisor::ADNmitocondrial()
{
    if(U<.286)
    {
        Acordeon(Organelo,2.03);
        const double t=Suave(U,.0,.231);
        Camara=PlanoMito.Hacia(FToma{GenomaMito,1.223,-101.,5.},t);
        Guia(GenomaMito+Xp(.199),TEXT("ADN mitocondrial"),Verde,-1,.29);
        Guia(Organelo+V(.427,.31,.339),TEXT("Cresta"),Dorado,1,.71);
        TArray<V> arn;
        for(int j=0;j<=38;++j)
        {
            const double x=j/38.*Suave(U,.047,.273);
            arn.Add(GenomaMito+V(.16+.84*x,.071*FMath::Sin(17.*x),.081-.38*x+.054*FMath::Cos(17.*x)));
        }
        if(U>.052)
        {
            Dibujo.Tubo(arn,.021,Dorado,8);
            Guia(arn[23],TEXT("Mensaje local"),Dorado,1,.75);
        }
        Rotular(TEXT("Matriz   ·   ADN mitocondrial"),TEXT("Ampliación ilustrativa"),
            TEXT("Dos genes del complejo   ·   MT-ATP6 y MT-ATP8"),TEXT("µm"));
    }
    else if(U<.728)RibosomaMito((U-.286)/.442);
    else
    {
        const V d=V(4.,1.,2.7)*.63;
        const FToma piezas{(CentroSubunidad6+CentroSubunidad8)*.5+d,12.46,-88.,7.};
        const double juntos=Suave(U,.813,.99);
        Camara=piezas.Hacia(Plano114,juntos);
        if(U<.816)
        {
            Pieza(P_Cinta6,d);Pieza(P_Cinta8,d);
        }
        else RodarMotor(.63,juntos);
        Guia(CentroSubunidad6+d,TEXT("Subunidad a"),Coral,-1,.31);
        Guia(CentroSubunidad8+d,TEXT("Proteína 8"),Dorado,1,.69);
        Rotular(TEXT("ATP sintasa humana   ·   PDB 8H9S"),TEXT("Vista de ensamblaje"),
            TEXT("MT-ATP6 y MT-ATP8 aportan dos piezas del sector de membrana"));
    }
}
