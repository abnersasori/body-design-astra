// La escala del modelo se expresa en nanómetros. Los iones, sondas y señales visuales
// son marcadores de lectura. El fondo lipídico es una sección ilustrativa de bicapa.
static double Altura(double x,double y){return .0046*x*x-.010*y*y+.13*FMath::Sin(x*.37);}
static void Llenar(Malla* m,FAstraDibujo& d)
{
    if(!m)return;
    const FAstraPiel& g=d.Piel[0];
    if(g.V.Num())m->CreateMeshSection(0,g.V,g.I,g.N,{},g.C,{},false);
}
static void Lipido(FAstraDibujo& d,V p,int cara,double semilla)
{
    const double a=semilla+cara*.22;
    const V frente=XY(a),lado=XY(a+.5*Pi);
    const V pivote=p+frente*.061+Z((1.87+.09*FMath::Sin(a*2.7))*cara);
    const uint32 tono=cara==1?(FMath::Sin(a*4.)>.05?0x4D819C:0x5689A4):(FMath::Cos(a*3.)>.1?0x476B89:0x4C7490);
    d.Bola(pivote,V(.388,.378,.314),tono,FRotator(8.*FMath::Sin(a),12.*a,8.*FMath::Cos(a)),10);
    d.Bola(pivote-Z(.267*cara),V(.27,.27,.18),0x45677F,FRotator::ZeroRotator,6);
    for(int ladoCola:{-1,1})
    {
        const V base=pivote+lado*(.151*ladoCola);
        const V fin=p+lado*(.154*ladoCola)+frente*(.08*FMath::Cos(a*1.9))+Z(.105*cara);
        const double codo=ladoCola<0?.088:.21;
        d.Tubo({base-Z(.23*cara),Interp(base,fin,.38)+frente*.045,
            Interp(base,fin,.66)+frente*codo,fin},.108,ladoCola<0?0x4D7289:0x476780,6);
    }
}
void FVisor::ConstruirMembrana()
{
    Bicapa=Crear(false,false);Extremo=Crear(false,false);Fosforo=Crear(false,false);
    if(!Bicapa.IsValid()||!Extremo.IsValid()||!Fosforo.IsValid()){Valido=false;return;}
    FAstraDibujo d;
    for(int capa=0;capa<3;++capa)
    {
        d.Inicia();
        for(int j=-8;j<=1;++j)for(int i=-21;i<=19;++i)
        {
            const double semilla=i*1.33+j*.816;
            const double x=.91*i+.455*((j+8)%2)+.043*FMath::Sin(semilla*3.);
            const double y=.804*j+.032*FMath::Cos(semilla*5.);
            // Corte delantero para dejar visible la unión entre c y a.
            if((x*x+y*y)<8.67||((x-3.54)*(x-3.54)+y*y)<12.48||(x>-.8&&x<7.9&&y>-.97))continue;
            const int zona=(x+8.2)*(x+8.2)+y*y<7.23?1:(x+14.4)*(x+14.4)+y*y<5.02?2:0;
            if(zona!=capa)continue;
            const V p(x,y,Altura(x,y));
            Lipido(d,p,1,semilla);
            Lipido(d,p,-1,semilla+.62);
        }
        Llenar(capa==0?Bicapa.Get():capa==1?Extremo.Get():Fosforo.Get(),d);
    }
}
void FVisor::ConstruirBase()
{
    BaseF1=Crear(true,false);
    if(!BaseF1.IsValid()){Valido=false;return;}
    FAstraDibujo d;
    d.Inicia();
    // Soporte esquemático de vidrio. No representa distancias del montaje experimental.
    d.Caja(V(.0,.0,-5.42),V(8.5,7.9,.115),0x406684);
    for(int j=0;j<3;++j)
    {
        const V c=Radio(Centros[30+j])*3.22;
        d.Tubo({c-Z(5.29),c-Z(3.78)},.21,0xA5CBDA,9);
        d.Bola(c-Z(5.17),V(.49,.48,.105),0x9AD6EC,FRotator::ZeroRotator,9);
    }
    Llenar(BaseF1.Get(),d);
}
void FVisor::Particulas()
{
    if(EsEnsamble()||CabezaReducida()||EsCanal()||(Paso>=122&&Paso<=130))return;
    // La densidad de símbolos sirve para comparar lados. No asigna una densidad molecular al volumen.
    const double relacion=EsLuz()?1.+2.16*Brillo:Grad.Actividad();
    for(int s:{1,-1})
    {
        const double factor=FMath::Sqrt(s>0?relacion:1./relacion);
        const int n=FMath::Clamp(FMath::RoundToInt(12.*factor),2,54);
        for(int i=0;i<n;++i)
        {
            const double a=i*1.791+s*1.221;
            const double x=-14.9+29.8*Fase((i+1)*.618034+.07*s)+.22*FMath::Sin(.91*Tiempo+2.17*a);
            const double y=-2.7+5.4*Fase(.41421356*i+.13*s)+.22*FMath::Cos(Tiempo*.83+a);
            if(s<0&&x>-3.1&&x<7.65)continue;
            if(s>0&&x>-2.5&&x<6.7&&y<1.74)continue;
            if(EsTransporte()&&x< -4.7)continue;
            const double z=Altura(x,y)+s*(3.2+2.25*Fase(a*.17)+.26*FMath::Cos(.85*Tiempo+a*.72));
            const double r=.203+.017*FMath::Cos(a);
            Ion(V(x,y,z),r);
        }
    }
    if(Paso==95||Paso==96)
    {
        for(int i=0;i<(Paso==95?2:9);++i)
        {
            const int signo=Paso==95?(i==0?1:-1):(i==0||i==4?1:-1);
            const double x=Paso==95?-5.15:-8.9+.82*i;
            const double a=.61*Tiempo+.96*i;
            const V p(x+.18*FMath::Cos(a),1.6+.28*FMath::Sin(a),signo*(3.45+.12*FMath::Cos(a)));
            const uint32 tinte=Paso==95?0x8BFFAD:0xFF82A6;
            const double r=Paso==95?.39:.24;
            Bola(p,r,tinte,16);Halo(p,r*1.58,tinte);
            for(int j=0;j<5;++j)
            {
                const V v=XY(a+1.256637*j)*(r*.88)+Z(.07*FMath::Sin(2.*a+j));
                Bola(p+v,.52*r,0x95DABE,8);
            }
        }
    }
}
static double Rumbo(V dir){return FMath::Atan2(dir.Y,dir.X);}
void FVisor::Canales()
{
    if(CabezaReducida()||EsEnsamble()||EsGradiente()||(EsLuz()&&!Encendida()))return;
    const bool cerca=EsCanal();
    const double tam=cerca?.115:.19;
    const V entrada(2.17,1.68,3.69),pared(2.45,1.35,.66);
    const V paredOut(2.49,-1.48,-.66),salida(1.83,-1.85,-3.81);
    if(cerca)
    {
        // Ambos accesos terminan por separado. Son curvas de lectura, sin trayectorias medidas.
        for(int k=0;k<=17;++k)
        {
            const double f=k/17.;
            const V in=Arco(entrada,pared,V(2.19,.73,-.02),f);
            const V out=Arco(V(2.19,-.89,-.10),paredOut,salida,f);
            Bola(in,.052,Celeste,8);Bola(out,.052,Verde,8);
        }
        for(int signo:{1,-1})
        {
            const bool fluido=(Paso==117||Paso==120||Paso==121);
            const double f=Fase(Tiempo*.42);
            const V t=signo>0?Arco(entrada,pared,V(2.19,.73,-.02),f):Arco(V(2.19,-.89,-.10),paredOut,salida,f);
            if(fluido)Halo(t,.15*Pulso(f,.18),signo>0?Celeste:Verde);
        }
        // Átomos pesados de la cadena lateral real, con radios simbólicos para leer el grupo.
        for(int i=0;i<7;++i)
        {
            Bola(CadenaArg[i],i==5?.088:.078,i==4||i==6?0x73C8FF:0xE89E84,10);
            if(i)Dibujo.Tubo({CadenaArg[i-1],CadenaArg[i]},.04,0xEAB8A0,7);
        }
        Bola(ArgNH2,.082,0x73C8FF);Dibujo.Tubo({CadenaArg[5],ArgNH2},.04,0xEAB8A0,7);
        if(Paso==121)Halo(Arginina,.261,0x97D8FF);
    }
    for(int j=0;j<8;++j)
    {
        const int id=8+j;
        const V centro=Mover(id,V::ZeroVector);
        const V carga=Mover(id,Glutamato[j]);
        const V radial=Radio(carga-centro);
        const double phi=Rumbo(radial)*180./Pi;
        const bool protagonista=j==1;
        const V posicion=carga+radial*(cerca?.205:.46);
        V pos=posicion;
        double radio=tam*(protagonista?1.25:.92);
        if(phi>=-43.&&phi< -20.)
        {
            const double f=Suave(phi,-43.,-20.);
            pos=Arco(posicion,paredOut,salida,f);
            radio*=1.-Suave(f,.81,1.);
        }
        else if(phi>=-20.&&phi<4.)radio=0.;
        else if(phi>=4.&&phi<26.)
        {
            const double f=Suave(phi,4.,26.);
            pos=Arco(entrada,pared,posicion,f);
            radio*=Suave(f,.02,.22);
        }
        if(cerca&&(protagonista||FMath::Abs(phi)<52.))
        {
            V previo=V::ZeroVector;
            for(int k=0;k<6;++k)
            {
                const V q=Mover(id,CadenaGlu[j][k]);
                Bola(q,k>=4?.083:.071,k>=4?0xFF7F6A:0x7CE5C4,10);
                if(k)Dibujo.Tubo({k==5?Mover(id,CadenaGlu[j][3]):previo,q},.036,0xBCEBD2,7);
                previo=q;
            }
            if(protagonista&&(Paso==118||Paso==119||Paso==121))
            {
                const bool neutro=phi>=24.||phi< -43.;
                Halo(carga,.197,neutro?Verde:Coral);
                Guia(carga,neutro?TEXT("Glu58 · neutro"):TEXT("Glu58 · carga −"),neutro?Verde:Coral,1,.36);
            }
        }
        if(radio>.001)Ion(pos,radio,protagonista);
    }
    if(Paso==117)
    {
        Guia(Arco(entrada,pared,V(2.19,.73,-.02),.32),TEXT("Vía de entrada"),Celeste,-1,.24);
        Guia(Arco(V(2.19,-.89,-.10),paredOut,salida,.72),TEXT("Vía a la matriz"),Verde,1,.74);
    }
    if(Paso==118||Paso==119)
    {
        Guia(Arco(entrada,pared,V(2.19,.73,-.02),.62),TEXT("Acceso de H⁺"),Celeste,-1,.23);
        Guia(Mover(9,V(1.733,-.649,-1.675)),TEXT("Pieza móvil c"),Verde,-1,.73); // C alfa de Phe47 en la cadena N
    }
    if(Paso==120)
    {
        Guia(Mover(9,Glutamato[1]),TEXT("Sitio que seguimos"),Verde,-1,.28);
        Guia(Arco(V(2.19,-.89,-.10),paredOut,salida,.69),TEXT("Salida de H⁺"),Dorado,1,.72);
    }
    if(Paso==121)Guia(Arginina,TEXT("Arg159 · carga +"),Celeste,-1,.60);
}
void FVisor::MarcaAngular()
{
    if(!EsAxial()&&!EsCabeza())return;
    const bool inverso=Inverso(),bacteria=EsBacteria(),solo=CabezaReducida();
    const double s=inverso?-1.:1.;
    const int indice=bacteria?33:solo?6:9;
    const double rr=bacteria?4.13:solo?3.55:2.90;
    const double zz=bacteria?8.05:solo?-3.15:4.04;
    const V punto=solo?V(1.,.0,0.):Radio(Glutamato[1]);
    const double a=Rumbo(Mover(indice,punto)-Mover(indice,V::ZeroVector));
    const V c=Z(zz);
    const uint32 color=inverso?Coral:solo?Dorado:Verde;
    TArray<V> linea;linea.Reserve(35);
    for(int j=0;j<=32;++j)linea.Add(c+rr*XY(a-s*(32-j)*.051));
    Dibujo.Tubo(linea,.072,color,8);
    const V radial=XY(a),avance=XY(a+s*.5*Pi);
    const V extremo=linea.Last()+avance*.49;
    Dibujo.Tubo({linea.Last()+radial*.26,extremo,linea.Last()-radial*.26},.092,color,9);
    const V marca=c+(rr-.64)*radial;
    Bola(marca,.207,0xFFEB9F,14);Halo(marca,.331,Dorado);
    if(Paso==124||Paso==130)
    {
        for(int j=0;j<8;++j)
        {
            const V dir=XY(a+j*Pi*.25);
            const uint32 col=j==0||j==1?Dorado:Verde;
            Dibujo.Tubo({c+dir*(rr+.32),c+dir*(rr+(j==0||j==1?.82:.62))},.057,col,7);
        }
        if(Paso==124)
        {
            TArray<V> guia;
            for(int j=0;j<=18;++j)guia.Add(c+XY(a+j*Pi/72.)*(rr+.68));
            Dibujo.Tubo(guia,.041,Dorado,7);
            Guia(guia[9],TEXT("1/8 de vuelta · 45°"),Dorado,1,.26);
        }
    }
}

void FVisor::Nucleotido(V p,V eje,V vertical,double escala,double separacion,bool unido,bool fluorescente)
{
    if(escala<.01)return;
    const V x=eje.GetSafeNormal();
    const V z=(x^vertical).GetSafeNormal();
    const V y=z^x;
    const V delta=(x*.47+y*.66)*FMath::Max(.0,separacion);
    V puntos[31];
    for(int j=0;j<31;++j)
    {
        const FNucleo& a=Atomos[j];
        const V v=a.Punto;
        puntos[j]=p+(x*v.X+y*v.Y+z*v.Z+(a.Grupo==3?delta:V::ZeroVector))*escala;
        if(separacion<0.&&a.Grupo==3)continue;
        const bool fosfato=a.Elemento=='P';
        const uint32 col=fosfato?(a.Grupo==3?0x85FAC4:0xFEC365):
            a.Grupo==3?0x6BDBB6:a.Grupo?0xE7976D:a.Elemento=='O'?0xFF9D87:
            a.Elemento=='N'?0x90D3F3:0x639FCC;
        Bola(puntos[j],escala*(fosfato?.126:a.Grupo?.066:.083),col,fosfato?12:8);
        if(fosfato&&a.Grupo==3)Halo(puntos[j],.214*escala,0x8FEEBA);
    }
    for(const auto& e:Enlaces)
    {
        const int i=e[0],j=e[1];
        const bool a=Atomos[i].Grupo==3,b=Atomos[j].Grupo==3;
        if((separacion<0.&&(a||b))||(!unido&&a!=b))continue;
        Dibujo.Tubo({puntos[i],puntos[j]},.036*escala,0xC5CED7,5);
    }
    if(fluorescente)
    {
        const V p0=puntos[24]-x*.245*escala;
        Dibujo.Tubo({puntos[24],p0},.03*escala,0xD5EDAE,6);
        Bola(p0,.147*escala,0xAEFF95,10);Halo(p0,.35*escala,0x8BEF66);
    }
}
static FString EtapaSitio(int e,bool inverso)
{
    if(inverso)return e==0?TEXT("Recibe ATP"):e==1?TEXT("Hidroliza ATP"):TEXT("Libera ADP + Pi");
    return e==0?TEXT("Recibe ADP + Pi"):e==1?TEXT("Forma ATP"):TEXT("Libera ATP");
}
static uint32 TonoSitio(int e){return e==0?Celeste:e==1?Dorado:Verde;}
void FVisor::Catalisis()
{
    if(!MostrarActividad())return;
    const bool bac=EsBacteria();
    const bool detalle=CabezaReducida();
    const bool inverso=Inverso();
    const bool marca=Paso==128;
    for(int j=0;j<3;++j)
    {
        const double t=Et::FaseSitio(Rotacion,j,inverso);
        const int etapa=int(t*3.);
        const V sitio=bac?Bacteria[j]:Mover(j+3,Sitio[j]);
        const V er=Radio(sitio),tangente(-er.Y,er.X,.0);
        // El símbolo se proyecta hacia el borde de la cavidad para que no quede tapado.
        const double recoge=Suave(t,.013,.291);
        const double suelta=Suave(t,.693,.968);
        const double afuera=1.-recoge+suelta;
        const double reaccion=Suave(t,.365,.566);
        const double enlace=inverso?1.-reaccion:reaccion;
        const V posicion=er*(5.22+2.16*afuera)+Z((bac?4.94:-6.7)+(detalle?.21:-2.1)*afuera);
        const double escala=(detalle?1.52:1.27)*Pulso(t,.061);
        const V vertical=(er+Z(detalle?.02:.46)).GetSafeNormal();
        Nucleotido(posicion,tangente,vertical,escala,1.-enlace,enlace>=.95,marca);
        if(detalle)
        {
            const uint32 color=TonoSitio(etapa);
            const V marcaSitio=er*4.48+Z(bac?4.54:-7.13);
            for(int u=1;u<=7;++u)
            {
                const double k=u/8.;
                Bola(Interp(sitio,marcaSitio,k),.041,color,6);
            }
            Bola(marcaSitio,.167,color,12);
            Halo(marcaSitio,.255,color);
            const FString num=FString::Printf(TEXT("β %d"),j+1);
            const FString etiqueta=marca?num+TEXT(" · sonda"):num+TEXT(" · ")+EtapaSitio(etapa,inverso);
            if(Paso!=132&&Paso!=133&&(!marca||j<2))
                Guia(marcaSitio,etiqueta,color,j==0?-1:1,j==0?.44:j==1?.21:.78);
        }
    }
}
void FVisor::Indicador()
{
    if(Paso!=132&&Paso!=133&&Paso!=128)return;
    const double t=Et::Tau*Rotacion;
    const V dir=XY(t),normal=XY(t+.5*Pi);
    const V centro=Z(8.82);
    const bool actina=Paso==132;
    const uint32 color=actina?0x96F49F:0x85C7F6;
    Dibujo.Tubo({Z(6.9),centro},.118,0xEFE1A5,10);
    Bola(centro,.257,0xF7CA6B,14);
    const double radio=actina?8.42:2.08;
    const V extremo=centro+dir*radio;
    if(actina)
    {
        // Indicador recortado a la escala del visor, doble hilera fluorescente.
        for(int k=0;k<2;++k)
        {
            TArray<V> eje;
            for(int j=0;j<=24;++j)
            {
                const double a=.38*j+k*Pi;
                const V v=centro+dir*(radio*j/24.)+normal*(.115*FMath::Cos(a))+Z(.115*FMath::Sin(a));
                eje.Add(v);
                Bola(v,.161,k?0x7FD69E:0xBCFFA7,8);
            }
            Dibujo.Tubo(eje,.083,color,6);
            Dibujo.Capa=1;Dibujo.Tubo(eje,.227,color,6);Dibujo.Capa=0;
        }
        Bola(extremo,.208,0xDEFFAB,10);Halo(extremo,.36,0xBBFF7F);
        Guia(centro+dir*4.35,TEXT("Filamento de actina"),Verde,-1,.24);
        Guia(extremo,TEXT("Extremo luminoso"),0xCBFFAE,1,.68);
    }
    else
    {
        Dibujo.Tubo({centro,extremo},.097,0xDDDBB2,9);
        const double r=Paso==128?.738:1.37;
        Bola(extremo,r,0x80ACD6,30);
        for(int k:{-1,1})
        {
            TArray<V> aro;
            for(int i=0;i<=32;++i)
            {
                const double a=2.*Pi*i/32.;
                aro.Add(extremo+(Z(FMath::Sin(a))+normal*FMath::Cos(a))*(r*.955)+dir*(k*.325*r));
            }
            Dibujo.Tubo(aro,.048*r,k==1?Coral:Celeste,6);
        }
        Guia(extremo,TEXT("Esfera magnética"),Celeste,Paso==128?1:-1,Paso==128?.76:.25);
    }
    for(int j=0;j<26;++j)
    {
        const double u=double(j)/25.;
        const double a=t+(actina?1.:-1.)*(.16+1.45*u);
        Bola(centro+XY(a)*radio,(1.-u)*.112,color,7);
    }
}
void FVisor::Transportador()
{
    if(!EsTransporte())return;
    const double q=Fase(U*1.07);
    const bool atp=q<.5;
    const double t=Fase(2.*q);
    const double dz=Valor(-5.2,5.2,Suave(t,.084,.916))*(atp?1.:-1.);
    const V p(-8.2,.92,.33+dz);
    // La proteína se mantiene en un estado estructural de referencia. Los símbolos muestran
    // el balance del intercambio, sin afirmar que atraviesen un poro abierto de punta a punta.
    Nucleotido(p,V(1.,0.,.1),V::UpVector,1.32*Pulso(t),atp?.0:-1.,atp);
    Guia(p,atp?TEXT("Sale ATP"):TEXT("Entra ADP"),atp?Verde:Celeste,1,.27);
    Guia(V(-8.78,1.2,.33),TEXT("Intercambiador"),Celeste,Paso==134?-1:1,.58);
    const V pi(-14.4,0.,Altura(-14.4,0.));
    // SLC25A3 se indica mediante un esquema de seis hélices, fuera del complejo ATP sintasa.
    for(int i=0;i<6;++i)
    {
        TArray<V> espira;
        const double fase=i*Pi/3.+.21;
        for(int j=0;j<=47;++j)
        {
            const double f=j/47.;
            const double a=fase+.58*(f-.5);
            const double distancia=1.46-.34*FMath::Sin(f*Pi);
            espira.Add(pi+XY(a)*distancia+Z(4.88*(f-.5))+XY(fase+f*Pi*15.)*.21);
        }
        Dibujo.Capa=FMath::Sin(fase)>.1?1:0;
        Dibujo.Tubo(espira,.189,0xAA81DB,8);
        Dibujo.Capa=0;
    }
    if(Paso==135)
    {
        const double u=Fase(U*1.26+.09);
        const V ps=pi+Z(5.34*(1.-2.*Suave(u,.1,.9)));
        const double tam=Pulso(u);
        Bola(ps,.204*tam,Dorado,12);
        for(const V& v:{V(1.,1.,1.),V(-1.,-1.,1.),V(-1.,1.,-1.),V(1.,-1.,-1.)})
            Bola(ps+v*(.147*tam),.137*tam,0xE98969,10);
        Halo(ps,tam*.46,0xFFE998);
        Guia(ps,TEXT("Entra fosfato"),Dorado,-1,.26);
        Guia(pi+V(-1.2,1.,-1.2),TEXT("Otro transportador"),Mora,-1,.69);
    }
}
void FVisor::Fotones()
{
    if(!EsLuz())return;
    const V centro(-8.2,0.,.33);
    if(Brillo>.01)
    {
        const V emisor(-13.7,2.1,6.4);
        for(int k=0;k<3;++k)
        {
            const double f=Fase(.59*Tiempo+k/3.);
            const V p=Interp(emisor,centro+V(-.57,1.15,.33),f);
            const double tam=Brillo*Pulso(f,.12);
            TArray<V> onda;
            for(int i=-10;i<=10;++i)
            {
                const double a=i/10.;
                onda.Add(p+V(a*.58,.0,-a*.58)+V(.163,.0,.163)*FMath::Sin(a*Pi*2.));
            }
            Dibujo.Tubo(onda,.067*tam,0xFAD784,7);
            Halo(p,.23*tam,Dorado);
        }
        Halo(centro+V(-.43,1.5,.33),.71*Brillo,0xF3A3F5);
        for(int j=0;j<3;++j)
        {
            const double f=Fase(Tiempo*.28+j/3.);
            Ion(centro+V(.2,1.99,7.66*(f-.5)),.196*Pulso(f)*Brillo,true);
        }
    }
    Guia(centro+V(-.3,1.7,.15),TEXT("Bacteriorrodopsina"),Mora,-1,.65);
    Guia(centro+V(-1.92,1.73,2.07),Encendida()?TEXT("Luz incidente"):TEXT("Luz apagada"),Dorado,-1,.21);
    if(Paso==99)Guia(V(-3.3,1.,-10.3),TEXT("Cabeza catalítica"),Mora,1,.65);
}
void FVisor::Anotar()
{
    if(EsGradiente())
    {
        if(Paso==95||Paso==96)
        {
            Guia(V(-5.15,1.6,3.51),Paso==95?TEXT("Sonda de pH"):TEXT("Sonda con carga"),Paso==95?Verde:Coral,-1,.19);
            Guia(V(-5.15,1.6,-3.48),Paso==95?TEXT("Sonda en la matriz"):TEXT("Reparto de la sonda"),Paso==95?Verde:Coral,-1,.71);
        }
        else
        {
            Guia(V(-5.5,1.,4.18),TEXT("Espacio intermembrana"),Dorado,-1,.16);
            Guia(V(-5.7,1.,-3.8),TEXT("Matriz"),Celeste,-1,.80);
        }
        Guia(V(11.5,.65,.76),TEXT("Bicapa interna"),Gris,1,.26);
        if(Paso==92||Paso==97||Paso==100||Paso==106)
            Guia(Mover(5,Centros[5]),TEXT("ATP sintasa"),Mora,1,.73);
        else Guia(Mover(12,Centros[12]),TEXT("Anillo c"),Verde,1,.65);
    }
    else if(EsEnsamble())
    {
        Guia(Mover(10,Centros[10]),TEXT("Anillo c"),Verde,-1,.20);
        Guia(Mover(3,Centros[3]),TEXT("Cabeza F₁"),Mora,-1,.73);
        Guia(Mover(21,Centros[21]),TEXT("Soporte lateral"),Dorado,1,.65);
        Guia(Mover(18,Centros[18]),TEXT("Subunidad a"),Coral,1,.24);
    }
    else if(Paso==122||Paso==123||Paso==125||Paso==130)
    {
        Guia(Mover(9,Centros[9]),TEXT("Anillo móvil"),Verde,-1,.25);
        if(Paso==123||Paso==125||Paso==130)
            Guia(Mover(6,V(.0,.0,-5.2)),TEXT("Eje central"),Dorado,-1,.72);
        Guia(Mover(18,Centros[18]),TEXT("Parte fija"),Coral,1,.32);
        if(Paso==123||Paso==130)Guia(Mover(4,Centros[4]),TEXT("Cabeza F₁"),Mora,1,.74);
    }
    else if(Paso==124)Guia(Mover(9,Centros[9]),TEXT("Pieza de referencia"),Verde,-1,.65);
    else if(Paso==132)Guia(Z(8.82),TEXT("Eje γ"),Dorado,-1,.76);
    else if(Paso==133)
    {
        Guia(Z(8.82),TEXT("Giro impuesto"),Dorado,1,.33);
        Guia(Bacteria[1]+Z(3.15),TEXT("Sitio catalítico"),Mora,1,.74);
    }
}
void FVisor::ActualizarEfectos()
{
    Guias.Reset();
    Dibujo.Inicia();
    Particulas();Canales();MarcaAngular();Catalisis();Indicador();Transportador();Fotones();Anotar();
    Dibujo.Piel[0].Subir(Carga.Get(),0);
    Dibujo.Piel[1].Subir(Difuso.Get(),0);
    Carga->SetVisibility(true);Difuso->SetVisibility(true);
}
