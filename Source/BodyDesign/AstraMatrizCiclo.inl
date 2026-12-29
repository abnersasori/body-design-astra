// Posiciones de procedencia para la primera vuelta. B = oxaloacetato base,
// A = grupo acetilo. La numeración del compuesto actual se explica por separado.
// B4–B3–B2–A2–A1 constituye el eje del citrato. B1 es la rama de B2.
// En esta vuelta salen B1 y B4, en ese orden. El resto queda B3–B2–A2–A1.
struct FMapaCarbonos
{
    V P[7];
    bool Presente[7]={false,true,true,true,true,true,true};
    double Recibe=0.,EnlaceNuevo=0.,LiberaCoA=0.,SaleAgua=0.,EntraAgua=0.,DobleCis=0.;
    double OxidaIso=0.,Suelta1=0.,Suelta4=0.,LiberaAzufre=0.,TomaP=0.,PasaP=0.;
    double DobleTrans=0.,Hidrata=0.,OxidaMal=0.;
    int Paso=0;
    double U=0.;
    void Evaluar(int paso,double u)
    {
        Paso=paso;U=u;
        auto trans=[&](int n,double a,double b){return paso<n?0.:paso>n?1.:Liso(u,a,b);};
        Recibe=paso==43?.55*Liso(u,.04,.88):paso==44?.55+.45*Liso(u,.06,.49):1.;
        EnlaceNuevo=trans(44,.37,.54);
        LiberaCoA=trans(45,.28,.76);
        SaleAgua=trans(49,.13,.44);EntraAgua=trans(49,.61,.90);
        DobleCis=SaleAgua*(1.-EntraAgua);
        OxidaIso=trans(51,.23,.72);
        Suelta1=trans(52,.22,.78);Suelta4=trans(53,.18,.68);
        LiberaAzufre=trans(55,.24,.71);
        TomaP=trans(55,.27,.77);PasaP=trans(56,.16,.78);
        Hidrata=trans(61,.23,.76);
        DobleTrans=trans(60,.21,.74)*(1.-Hidrata);
        OxidaMal=trans(62,.18,.75);
        P[0]=V::ZeroVector;
        P[1]=V(0.,.80,-1.22);
        P[2]=V::ZeroVector;
        P[3]=V(-1.19,-.46,.16);
        P[4]=V(-2.31,.22,-.35);
        const V delta=V(1.34,.38,.62)*(1.-Recibe);
        P[5]=V(2.31,.22,-.35)+delta;
        P[6]=V(1.20,-.46,.16)+delta;
        if(Suelta1>.0)
        {
            const double q=Suelta1;
            P[2]=Mix(P[2],V(0.,-.23,-.29),q);
            P[3]=Mix(P[3],V(-1.35,.25,.26),q);
            P[4]=Mix(P[4],V(-2.64,-.12,-.31),q);
            P[6]=Mix(P[6],V(1.33,.16,.31),q);
            P[5]=Mix(P[5],V(2.60,-.14,-.25),q);
        }
        if(Suelta4>.0)
        {
            const double q=Suelta4;
            P[3]=Mix(P[3],V(-2.01,-.15,-.34),q);
            P[2]=Mix(P[2],V(-.66,.20,.18),q);
            P[6]=Mix(P[6],V(.66,-.14,-.22),q);
            P[5]=Mix(P[5],V(1.95,.11,.43),q);
        }
        if(paso>=60)
        {
            const double q=trans(60,.02,.38);
            // Los carboxilos quedan en lados opuestos del doble enlace del fumarato.
            P[3]=Mix(P[3],V(-1.85,0.,.94),q);
            P[2]=Mix(P[2],V(-.67,0.,0.),q);
            P[6]=Mix(P[6],V(.67,0.,0.),q);
            P[5]=Mix(P[5],V(1.85,0.,-.94),q);
        }
        if(Hidrata>.0)
        {
            const double q=Hidrata;
            P[3]=Mix(P[3],V(-1.88,.34,-.37),q);
            P[2]=Mix(P[2],V(-.61,-.37,.26),q);
            P[6]=Mix(P[6],V(.71,.29,-.17),q);
            P[5]=Mix(P[5],V(1.97,-.03,.43),q);
        }
        Presente[1]=Suelta1<.001;Presente[4]=Suelta4<.001;
    }
};
static FString OrigenC(int n){return FString(n<5?TEXT("B"):TEXT("A"))+FString::FromInt(n<5?n:n-4);}
static uint32 TintaC(int n){return n<5?Carbono:Acetilo;}
static int ResumenCiclo(double u,double& t)
{
    static constexpr int tramos[]={44,45,49,51,52,53,56,60,61,62};
    const double x=Lim(u)*10.;const int i=FMath::Min(9,FMath::FloorToInt(x));
    t=x-i;return tramos[i];
}
// El contador lateral debe cambiar en el mismo fotograma que cada enlace.
// Las escenas 65 y 67 reproducen varios tramos con un solo reloj.
static int MomentoCiclo(int paso,double u,double& t)
{
    t=u;
    if(paso==67)return ResumenCiclo(u,t);
    if(paso==65)
    {
        if(u<.56){t=u/.56;return 44;}
        t=(u-.56)/.44;return 45;
    }
    return paso;
}

void FVisor::Rastro()
{
    if(Paso==67){Krebs();return;}
    const bool segunda=Paso==69;
    const double t=Liso(U,.13,.78);
    // Son dos moléculas de una población, nunca dos copias producidas por una sola.
    for(int fila=0;fila<2;++fila)
    {
        const double sign=fila?-1.:1.;
        const V centro=V(-.1,.0,sign*1.95);
        const double giro=!segunda&&fila?Pi*Liso(U,.12,.64):0.;
        const FQuat q(V::UpVector,giro);
        V pos[4]={V(-2.97,.06,-.24),V(-1.,-.33,.34),V(1.,.22,-.25),V(2.97,-.12,.21)};
        for(int i=0;i<4;++i)pos[i]=centro+q.RotateVector(pos[i]);
        const int indice=segunda&&fila?1:0;
        const double liberar=segunda&&!fila?t:0.;
        int j=0;
        if(liberar>.001)
        {
            j=1;DesprendeCO2(pos[0],pos[0]-X(2.24)+Z(.38),liberar,1.16,5,false);
        }
        for(int i=j;i<4;++i)
        {
            const bool marca=i==indice;
            const uint32 c=marca?Traza:0x70B9DB;
            if(i<3)Puente(pos[i],pos[i+1],.135,c,i+1==indice?Traza:0x70B9DB);
            Carbon(pos[i],.405,c,marca?FString(segunda&&fila?TEXT("A2"):TEXT("A1")):FString(TEXT("C")));
            if(marca)Nube(pos[i],.593,Traza);
        }
        if(j==0)Acido(pos[0],q.RotateVector(-X(1.)),.92);
        Acido(pos[3],q.RotateVector(X(1.)),.92);
        if(!segunda)
        {
            const V foco=pos[fila?2:1],ox=foco+Z(1.04);
            const double u=Liso(U,.65,.91);
            DobleEnlace(foco,ox,.058,Carbono,Oxi,u);Bola(ox,.235*u,Oxi);
            Guia(pos[0],fila?TEXT("Otra orientación"):TEXT("Una orientación"),Menta,fila?1:-1,fila?.70:.28);
        }
        else
        {
            Guia(fila?pos[1]:pos[0]-X(2.24*t),fila?TEXT("Interior"):TEXT("Extremo"),Traza,-1,fila?.68:.29);
            Etiqueta(pos[3]+X(1.22),fila?TEXT("Permanece"):TEXT("Puede salir"),fila?Menta:Oro,1);
        }
    }
}
void FVisor::FlechasCiclo()
{
    // Ocho posiciones. Los rótulos de producción se activan donde surge cada producto.
    const int n=FMath::Min(7,FMath::FloorToInt(U*8.));
    const V centro=V(0.,0.,-.04);
    const int nc[8]={6,6,5,4,4,4,4,4};
    const TCHAR* prod[8]={TEXT("Citrato"),TEXT("Isocitrato"),TEXT("NADH y CO₂"),TEXT("NADH y CO₂"),
        TEXT("ATP o GTP"),TEXT("FAD reducido"),TEXT("Malato"),TEXT("NADH")};
    for(int i=0;i<8;++i)
    {
        const double a=Pi*.5-i*Pi*.25;
        auto lugar=[&](double ang){return centro+V(5.13*Coseno(ang),.55*Seno(ang*2.),3.19*Seno(ang));};
        const V p=lugar(a);
        const bool activo=n==i;
        const uint32 color=activo?Menta:i<n?Azul:0x55748A;
        D.Capa=activo?0:1;
        Camino(lugar(a-.17),lugar(a-.35)*1.035,lugar(a-.58),.044,color,12);
        D.Capa=0;
        Flecha(lugar(a-.50),lugar(a-.63),.038,color);
        for(int j=0;j<nc[i];++j)
        {
            const V delta=V((j-(nc[i]-1)*.5)*.30,.09*(j%2),.11*(j%2?1.:-1.));
            const uint32 tono=j>=nc[i]-2?Acetilo:Carbono;
            Bola(p+delta,activo?.231:.176,i<=n?tono:Matiz(tono,0x28495E,.55),13);
        }
        if(activo)Nube(p,.65,Menta);
        Etiqueta(p,prod[i],activo?Blanco:color,1,Seno(a)<-.45?29.:-29.);
    }
    const V foco=V(5.13*Coseno(Pi*.5-U*Tau),.4,3.19*Seno(Pi*.5-U*Tau));
    Bola(foco,.18,Oro,13);Nube(foco,.36,Oro);
    const int reducidos=(n>=2?1:0)+(n>=3?1:0)+(n>=7?1:0);
    for(int j=0;j<3;++j)
    {
        const V p=V(-1.0+j*.93,.76,.10);
        if(j<reducidos)
        {
            CargaElectrica(p-X(.15),.15,Electron);
            CargaElectrica(p+X(.15),.15,Electron);
        }
        else Aro(p,.27,.034,Tenue);
    }
    Etiqueta(V(0.,.3,.95),FString::FromInt(reducidos)+TEXT(" NADH"),Menta,1);
    Etiqueta(V(0.,.3,-.82),TEXT("Una vuelta"),Blanco,1);
}
void FVisor::Krebs()
{
    const bool rapido=Paso==67;
    double t=U;
    const int paso=MomentoCiclo(Paso,U,t);
    FMapaCarbonos f;f.Evaluar(paso,t);
    const double k=EscalaQuimica*(rapido?1.23:1.);
    const V centro=CentroQuimico+Z(.15*k);
    auto local=[&](V v){return centro+v*k;};
    auto p=[&](int i){return local(f.P[i]);};
    auto eje=[&](int a,int b,double v)
    {
        if(v<.001)return;
        Puente(p(a),p(b),k*.118*v,TintaC(a),TintaC(b),12);
    };
    auto doble=[&](int a,int b,double v)
    {
        eje(a,b,1.-v);
        if(v>.001)DobleEnlace(p(a),p(b),.067*k,TintaC(a),TintaC(b),v);
    };
    auto carbonilo=[&](int i,V dir,double q)
    {
        if(q<.001)return;
        const V ox=p(i)+dir*k;
        DobleEnlace(p(i),ox,.055*k,TintaC(i),Oxi,q);Bola(ox,k*.245*q,Oxi,15);
    };
    if(paso==58)
    {
        // El grupo terminal se hace viajar sobre una referencia de GTP. El sitio
        // ampliado permite ver GDP y Mg reales del otro depósito.
        const V his=local(V(-2.84,.25,.15)),salida=local(V(-2.03,.18,.55)),llegada=local(V(-.6,.14,.15));
        V ring[5];
        for(int j=0;j<5;++j)
        {
            const double a=Tau*j/5.;ring[j]=his+V(.56*Coseno(a),.12*Seno(a),.56*Seno(a))*k;
        }
        for(int j=0;j<5;++j)
        {
            Bola(ring[j],.187*k,(j==0||j==2)?Nitro:Carbono);
            Tubo(ring[j],ring[(j+1)%5],.067*k,Enlace);
        }
        Tubo(ring[0],salida,k*.067*(1.-Liso(t,.03,.17)),Nitro);
        Nucleotido(llegada,salida,t,2.25*k,Pi+.09,false,true);
        Guia(ring[0],TEXT("Histidina"),Azul,-1,.28);
        Guia(llegada,TEXT("Fosfato transferido"),Oro,-1,.8);
        return;
    }
    if(paso==46||paso==47)
    {
        const double g=paso==46?2.86*Liso(t,.22,.78):.4*(1.-Liso(t,.04,.81));
        // El intercambio aparente se observa al girar el objeto. Los colores
        // siguen a los átomos en todo momento.
        for(int i=1;i<=6;++i)f.P[i]=FQuat(V::UpVector,g).RotateVector(f.P[i]);
    }
    if(f.Presente[1])eje(1,2,1.);
    if(f.Presente[4])eje(3,4,1.);
    doble(3,2,f.DobleCis);
    if(paso<=44)eje(2,6,f.EnlaceNuevo);else doble(2,6,f.DobleTrans);
    eje(6,5,1.);
    // Aplicar la formación del enlace nuevo sin unir antes dos moléculas libres.
    if(paso<=44)
    {
        // La fase de aproximación se maneja por separado al dibujar B2 y A2.
        if(f.EnlaceNuevo<.99)Nube(Mix(p(2),p(6),.5),.19*k*(1.-f.EnlaceNuevo),Menta);
    }
    const FQuat giro=FQuat(V::UpVector,paso==46?2.86*Liso(t,.22,.78):paso==47?.4*(1.-Liso(t,.04,.81)):0.);
    if(f.Presente[1])Acido(p(1),giro.RotateVector(V(0.,.22,-1.)),k);
    if(f.Presente[4])Acido(p(4),giro.RotateVector(V(-1.,-.08,-.13)),k);
    if(f.LiberaCoA<.999)
    {
        const double q=f.LiberaCoA;
        carbonilo(5,V(.69,.11,.61),1.);
        const V azu=p(5)+V(.16+.39*q,.17,-.96-.92*q)*k;
        Puente(p(5),azu,k*.082*(1.-Liso(q,0.,.55)),Acetilo,Azufre);
        AzufreCoA(azu,V(-.89,-.19,-.42),k*.83,q);
        Alcohol(p(5),V(-.12,-.16,-.92)*k,k,q,false);
        if(paso==45)
        {
            Agua3D(Mix(local(V(3.42,.5,-2.67)),p(5)+V(-.12,-.16,-.92)*k,Liso(t,.04,.58)),.235*k*(1.-q),-.52);
        }
    }
    else Acido(p(5),(p(5)-p(6)).GetSafeNormal(),k);
    if(paso<=44)
    {
        const double q=f.EnlaceNuevo;
        carbonilo(2,V(0.,.68,.86),1.-q);
        Alcohol(p(2),V(0.,.68,.86)*k,k,q);
    }
    else if(paso<=49)Alcohol(p(2),giro.RotateVector(V(0.,.68,.86))*k,k,1.-f.SaleAgua);
    if(paso==49)
    {
        const double a=Liso(t,.14,.50),b=Liso(t,.53,.87);
        // Salida y reentrada se distinguen para no implicar identidad isotópica del agua.
        const V nace=p(2)+V(0.,.68,.86)*k;
        const V va=Arco(nace,local(V(1.63,.06,1.83)),local(V(2.45,-.28,2.39)),a);
        const V viene=Arco(local(V(-3.2,-.32,-2.09)),local(V(-2.24,.64,-1.82)),p(3)+V(-.06,-.57,-.86)*k,b);
        Agua3D(va,k*.235*f.SaleAgua*(1.-Liso(t,.43,.59)),.2+.4*t);
        Agua3D(viene,k*.235*Entre(t,.41,.55,.75,.90),2.6);
        if(t>.31&&t<.73)Etiqueta(Mix(p(2),p(3),.5),TEXT("cis-aconitato"),Oro,1,-46.);
    }
    if(paso>=49&&paso<=54)
    {
        const V dir=Mix(V(-.06,-.57,-.86),V(-.12,.21,.96),f.Suelta1)+Y(-.99*Seno(Pi*f.Suelta1));
        const double q=1.-f.OxidaIso;
        Alcohol(p(3),dir*k,k,f.EntraAgua*q);
        if(paso>=50&&paso<=51)
        {
            const V H=p(3)+V(.0,.37,.84)*k;
            Bola(H,k*.148*q,Hidrogeno);
            Puente(p(3),H,.051*k*q,Carbono,Hidrogeno);
            if(paso==50)Guia(H,TEXT("H disponible"),Blanco,-1,.20);
        }
        if(f.OxidaIso>.0)carbonilo(3,dir,f.OxidaIso);
    }
    if(paso==52&&f.Suelta1>.001)
        DesprendeCO2(local(V(0.,.8,-1.22)),local(V(-1.9,.28,-2.86)),f.Suelta1,k,1,true);
    if(paso==53&&f.Suelta4>.001)
        DesprendeCO2(local(V(-2.64,-.12,-.31)),local(V(-3.13,.16,1.56)),f.Suelta4,k,4,true);
    if(paso>=53&&paso<=56)
    {
        const double q=paso==53?Liso(t,.49,.89):1.;
        const double sale=f.LiberaAzufre;
        const V grupo=p(3)+V(-.57-.45*sale,.12,-.83-.86*sale)*k;
        if(paso<=55&&q>.001)
        {
            Puente(p(3),grupo,k*.083*q*(1.-Liso(sale,.01,.5)),Carbono,Azufre);
            AzufreCoA(grupo,V(.64,.26,-.65),k*.86*q,sale);
        }
        if(paso==55||paso==56)
        {
            carbonilo(3,V(-.12,.21,.96),1.-f.PasaP);
            const V alfa=p(3)+V(-.81,-.09,-.53)*k;
            Alcohol(p(3),alfa-p(3),k,f.TomaP*(1.-f.PasaP),false);
            const V uni=alfa+V(.13,-.09,-.66)*k;
            const V saleP=Mix(local(V(-3.39,.25,-2.85)),uni,f.TomaP);
            const V his=local(V(-.56,.11,-2.55));
            const V llegada=his+V(-.86,-.05,.61)*k;
            const V fos=Arco(saleP,local(V(-2.2,.36,-2.77)),llegada,f.PasaP);
            Fosfato(fos,.312*k,.48);
            Tubo(alfa,fos,.073*k*Liso(f.TomaP,.86,1.)*(1.-Liso(f.PasaP,.02,.3)),Fosforo);
            if(paso==56)
            {
                V v[5];for(int j=0;j<5;++j)v[j]=his+Girar(V(.49,.12,0.)*k,Tau*j/5.-.38);
                for(int j=0;j<5;++j)
                {
                    Bola(v[j],k*.143,(j==0||j==2)?Nitro:Carbono);
                    Tubo(v[j],v[(j+1)%5],.057*k,Enlace);
                }
                Tubo(v[2],fos,.06*k*Liso(f.PasaP,.69,1.),Nitro);
                Etiqueta(his,TEXT("His259"),Lila,1,32.);
                Acido(p(3),V(-.89,.11,-.22),k,false,f.PasaP);
            }
        }
    }
    if(paso>=57)Acido(p(3),(p(3)-p(2)).GetSafeNormal(),k);
    if(paso==60&&!rapido)
    {
        ParNAD(local(V(.33,.02,2.14)),Mix(p(2),p(6),.5),t,true,k,true);
        if(f.DobleTrans>.64)Etiqueta(Mix(p(2),p(6),.5),TEXT("C = C"),Oro,1,39.);
    }
    if(paso>=61)
    {
        const V ejeOH=V(0.,-.28,1.02)*k;
        if(paso==61)
        {
            Agua3D(Arco(local(V(-3.1,.16,2.7)),local(V(-1.33,.86,2.46)),p(2)+ejeOH,Liso(t,.02,.64)),
                .252*k*(1.-f.Hidrata),-.51);
            const V H=p(6)+V(.04,.17,-.83)*k;
            Bola(H,.141*k*f.Hidrata,Hidrogeno);
            Puente(p(6),H,.058*k*f.Hidrata,Acetilo,Hidrogeno);
        }
        Alcohol(p(2),ejeOH,k,f.Hidrata*(1.-f.OxidaMal));
        carbonilo(2,ejeOH/k,f.OxidaMal);
    }
    if(!rapido&&(paso==51||paso==53||paso==62))
    {
        const V nad=local(paso==53?V(1.97,.08,2.22):V(1.13,.03,2.47));
        ParNAD(nad,p(paso==62?2:3),t,true,k);
    }
    for(int n=1;n<=6;++n)if(f.Presente[n])
    {
        const bool iguales=paso==46&&t>.19&&t<.92;
        Carbon(p(n),k*.348,iguales?Carbono:TintaC(n),iguales?FString(TEXT("C")):OrigenC(n),n);
    }
    if(paso==47)
    {
        const V origenes[3]={p(1),p(4),p(5)};
        for(int j=0;j<3;++j)
        {
            const V normal=j==0?V(0.,-.1,-1.):j==1?V(-1.,.0,.16):V(1.,.0,.16);
            const V punto=origenes[j]+normal*(k*(1.11+.6*(1.-t)));
            Nube(punto,.39*k,Menta);
            Aro(punto,.40*k,.054*k,Menta,.15,1.87*Pi,.55*j);
        }
    }
    if(paso==63)
    {
        const V nuevo=local(Mix(V(-2.92,.13,2.68),V(-2.02,.14,1.36),Liso(t,.05,.89)));
        const V vecino=nuevo+V(-.97,.1,-.33)*k;
        Bola(nuevo,k*.27,Oro);Bola(vecino,k*.27,Oro);
        Tubo(nuevo,vecino,k*.09,Oro);
        AzufreCoA(vecino+V(-.13,.03,1.)*k,V(1.,.14,.09),k*.66,0.);
        Tubo(vecino,vecino+V(-.13,.03,1.)*k,.07*k,Azufre);
        Etiqueta(nuevo,TEXT("Otro acetilo"),Oro,1,-32.);
    }
    if(rapido)
    {
        Guia(p(5),TEXT("A1"),Oro,1,.28);
        Guia(p(6),TEXT("A2"),Oro,1,.72);
        Guia(p(3),TEXT("B3 continúa"),Azul,-1,.33);
    }
    else
    {
        if(paso<=45)Guia(p(6),TEXT("Acetilo"),Oro,-1,.21);
        if(paso==46||paso==47)Guia(p(4),TEXT("Un extremo"),Azul,-1,.26);
        if(paso==49)Guia(f.EntraAgua>.52?p(3):p(2),f.DobleCis>.42?TEXT("Doble enlace"):TEXT("Grupo OH"),Coral,-1,.26);
        if(paso==51||paso==52)Guia(p(3),TEXT("Carbonilo"),Coral,-1,.25);
        if(paso>=53&&paso<=55)Guia(p(3),TEXT("Extremo reactivo"),Azul,-1,.19);
        if(paso==56)Guia(p(3),TEXT("Succinato"),Azul,-1,.28);
        if(paso==60||paso==61)Guia(p(2),TEXT("Carbono interior"),Azul,-1,.74);
        if(paso==62||paso==63)Guia(p(2),f.OxidaMal>.56?TEXT("Oxaloacetato"):TEXT("Malato"),Azul,-1,.72);
    }
}
