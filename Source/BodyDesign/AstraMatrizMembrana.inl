// Bicapas gráficas y animación de tránsitos. El plano y la procedencia de
// cada complejo están separados de los indicadores de carga y de flujo.
static void RutaRedox(FVisor& v,const V* pts,int n,double u,double tam,bool doble=true);
void FVisor::Membrana(int tipo)
{
    UsarBicapa=true;
    if(Bicapa.IsValid()&&TipoBicapa==tipo)return;
    if(!Bicapa.IsValid())Bicapa=Crear(false,true);
    if(!Bicapa.IsValid()){Valido=false;return;}
    DibujarLamina(tipo);TipoBicapa=tipo;
}
void FVisor::DibujarLamina(int tipo)
{
    const double medio=tipo==6?2.27:tipo==8?.60:0.;
    const double radio=tipo==5?1.43:tipo==7?.82:tipo==8?1.37:1.78;
    const double paso=tipo==7?.41:.53;
    const double limite=tipo==1?21.:tipo==2||tipo==3?15.:tipo==4?12.:tipo==5?8.7:12.8;
    const int n=FMath::CeilToInt(limite/paso);
    FAstraDibujo m;m.Inicia();
    // Las colas van hacia el centro apolar. Un corte frontal permite ver las
    // dos hojas y el tramo de la proteína que cruza la membrana.
    for(int i=-n;i<=n;++i)for(int j=0;j<4;++j)
    {
        const double lx=paso*(i+(j%2?.43:0.));
        const double ly=-.20-j*paso*.90;
        const double ab=FMath::Abs(lx);
        if((tipo==1&&lx>-11.77&&lx<9.70)||(tipo==2&&ab<3.22)||(tipo==3&&ab<5.44)||
           (tipo==4&&ab<4.46)||(tipo==5&&ab<1.94)||(tipo==6&&FMath::Abs(lx-3.23)<2.73)||
           (tipo==7&&(FMath::Abs(lx+3.15)<1.38||FMath::Abs(lx-3.17)<1.38)))continue;
        for(double signo:{-1.,1.})
        {
            const double a=i*7.19+j*9.6+signo*1.21;
            const double f=Seno(a);
            const V cabeza(lx+.04*f,ly+.08*Coseno(a),medio+signo*(radio+.048*f));
            const uint32 grupo=Matiz(0x315E78,0x4A969A,.48+.34*Coseno(a+.31));
            const uint32 cola=Matiz(0x564C64,0x336477,.47+.25*f);
            const double tam=paso*.382;
            m.Bola(cabeza,V(tam),grupo,FRotator::ZeroRotator,9);
            const V cuello=cabeza-Z(signo*paso*.43);
            m.Bola(cuello,V(tam*.68),0x5C8496,FRotator::ZeroRotator,7);
            for(double s:{-1.,1.})
            {
                const V base=cuello+X(s*paso*.16);
                const V uno=Mix(base,V(base.X,base.Y,medio),.38)+V(.056*s,.068*f,.0);
                const V dos=Mix(base,V(base.X,base.Y,medio),.68)+V(.051*f,.042*s,.0);
                const V fin=V(base.X+.065*s+.053*f,base.Y+.025*f,medio+.083*signo);
                m.Tubo({cuello,base,uno,dos,fin},paso*.123,cola,6);
            }
        }
    }
    auto& g=m.Piel[0];Bicapa->CreateMeshSection(0,g.V,g.I,g.N,{},g.C,{},false);
}


// Los cuatro desplazamientos amarillos son un contador espacial del balance.
// No se asignan estos trazos a poros concretos del modelo experimental.
static void BombearCuatro(FVisor& v,double u,double x,double separacion,double y,double dz,double radio)
{
    for(int j=0;j<4;++j)
    {
        const double q=Liso(u,.05+.095*j,.68+.092*j);
        const V a(x+(j-1.5)*separacion,y,-dz);
        const V b=V(a.X,a.Y+.23,dz);
        const V medio=Mix(a,b,.5)+Y(.45);
        v.D.Capa=1;v.Camino(a,medio,b,radio*.16,Proton,20);v.D.Capa=0;
        v.CargaElectrica(Arco(a,medio,b,q),radio,Proton,true);
        v.Flecha(b-Z(radio*2.6),b+Z(radio*1.5),radio*.22,Proton);
    }
}
void FVisor::ComplejoI()
{
    Membrana(1);
    const V f=PuntoReal(P7QSK,0),q=PuntoReal(P7QSK,8);
    const V n2=PuntoReal(P7QSK,7);
    const V n1a=PuntoReal(P7QSK,9);
    const V nadh=f+V(-.48,.55,-.55);
    V puntos[9];for(int j=0;j<9;++j)puntos[j]=PuntoReal(P7QSK,j)+Y(.22);
    if(Paso==74)
    {
        const V mov=Mix(nadh,nadh+V(-1.09,.62,-.85),1.-Entre(U,.01,.28,.74,.96));
        Cofactor(2,mov,1.21,.46,Lila);
        for(int j=0;j<2;++j)
            CargaElectrica(Arco(mov+X(.22*j),Mix(mov,f,.5)+Y(.45),f+V(.23*j,.35,-.05),Liso(U,.28,.67)),.123,Electron);
        Guia(mov,U>.56?TEXT("NAD⁺ vuelve"):TEXT("NADH"),Lila,-1,.75);
        Guia(f,TEXT("Flavina FMN"),Oro,1,.35);
        Nube(f,.34,Oro);
    }
    if(Paso==75)
    {
        RutaRedox(*this,puntos,8,Liso(U,.06,.94),.187);
        Guia(f,TEXT("FMN"),Oro,-1,.81);
        Guia(n2,TEXT("Último centro"),Menta,1,.19);
        Guia(PuntoReal(P7QSK,3),TEXT("Hierro y azufre"),Lila,1,.59);
        if(U<.41)Guia(n1a,TEXT("Rama lateral"),Tenue,-1,.55);
    }
    if(Paso==76)
    {
        const double t=Liso(U,.08,.82);
        RutaRedox(*this,puntos+7,2,t,.182);
        for(int i=0;i<2;++i)
        {
            const V sal=q+V(1.41+1.31*i,.61,-2.21+.12*i);
            const V ll=q+V(i?.26:-.21,.37,.13);
            const double v=Liso(t,.14+i*.16,.73+i*.15);
            CargaElectrica(Arco(sal,Mix(sal,ll,.5)+Y(.63),ll,v),.155,Proton,true);
        }
        Nube(q,.52,t>.76?Menta:Oro);
        Guia(q,t>.76?TEXT("Quinol · QH₂"):TEXT("Quinona · Q"),Menta,1,.41);
        Guia(n2,TEXT("Centro N2"),Lila,-1,.24);
        Guia(q+V(1.98,.53,-2.28),TEXT("H⁺ de la matriz"),Oro,1,.82);
    }
    if(Paso==77)
    {
        BombearCuatro(*this,U,1.72,3.19,5.75,3.83,.285);
        Nube(q,.58,Menta);
        Guia(q,TEXT("QH₂"),Menta,-1,.53);
        Guia(f,TEXT("Lado de la matriz"),Azul,-1,.83);
        Guia(V(3.3,5.75,3.69),TEXT("4 H⁺ bombeados"),Oro,1,.20);
        Etiqueta(V(.65,5.96,5.15),TEXT("Entre membranas"),Menta,1);
    }
}
void FVisor::ComplejoII()
{
    Membrana(2);
    V pasos[5];
    for(int i=0;i<5;++i)pasos[i]=PuntoReal(P8GS8,i)+Y(.19);
    const V f=pasos[0],q=pasos[4];
    if(Paso==59)
    {
        const V su=Arco(V(-5.66,.9,-6.45),V(-3.27,.52,-4.72),f+V(-.54,.45,-.05),Liso(U,.04,.76));
        V a[4];
        for(int i=0;i<4;++i)
        {
            a[i]=su+V((i-1.5)*.41,.06*Seno(i),i%2?.093:-.093);
            Bola(a[i],.16,i<2?Carbono:Acetilo,14);
            if(i)Tubo(a[i-1],a[i],.063,Enlace);
        }
        Acido(a[0],-X(1.),.39);Acido(a[3],X(1.),.39);
        Nube(f,.44,Menta);
        Guia(su,TEXT("Succinato"),Oro,-1,.69);
        Guia(f,TEXT("FAD unido"),Menta,1,.73);
        Guia(q,TEXT("Quinona"),Lila,1,.29);
    }
    else
    {
        RutaRedox(*this,pasos,5,Paso==78?Liso(U,.04,.89):1.,.191);
        const double a=Paso==78?Liso(U,.54,.96):1.;
        for(int j=0;j<2;++j)
        {
            const V sal=V(2.42+j*1.02,.41,-3.61);
            const V ll=q+V(j?.23:-.21,.31,.18);
            CargaElectrica(Arco(sal,Mix(ll,sal,.5)+Y(.69),ll,a),.159,Proton,true);
        }
        Guia(f,TEXT("FAD"),Oro,-1,.76);
        Guia(q,a>.84?TEXT("QH₂"):TEXT("Q"),Menta,1,.42);
        Guia(pasos[2],TEXT("Centros Fe–S"),Lila,-1,.53);
        if(Paso==79)
        {
            Etiqueta(V(3.65,.67,2.61),TEXT("0 H⁺ bombeados"),Oro,1);
            Etiqueta(V(4.47,.61,-3.53),TEXT("2 H⁺ en QH₂"),Azul,1);
        }
    }
}
void FVisor::ComplejoIII()
{
    Membrana(3);
    const V rieske=PuntoReal(P5XTE,0),c1=PuntoReal(P5XTE,1);
    const V bl=PuntoReal(P5XTE,2),bh=PuntoReal(P5XTE,3);
    // La estructura 5XTE da los hemes y el centro de Rieske. Los anillos de
    // Q se colocan esquemáticamente en las dos caras y llevan una cola abreviada.
    const V qo=Mix(rieske,bl,.54)+V(-.88,.86,.08);
    const V qi=bh+V(-.93,.91,-.63);
    const bool balance=Paso==86;
    const bool segunda=Paso==85||(balance&&U>=.5);
    const double tiempo=balance?(segunda?2.*U-1.:2.*U):U;
    const double separa=Paso==82?Liso(U,.32,.84):Paso==83||Paso==84?1.:Liso(tiempo,.06,.40);
    const double avanza=Paso==82?.14*separa:Paso==84?1.:Liso(tiempo,.13,.89);
    const double baja=Paso==82?.12*separa:Paso==83?.09:Liso(tiempo,.12,.84);
    const double toma=segunda?Liso(tiempo,.43,.89):0.;
    const V arriba=qo+V(-1.54,.14,-1.96)*(1.-Liso(tiempo,.0,.26))*(Paso==82||Paso>=85?1.:0.);
    Cofactor(5,arriba,1.13,1.44,separa>.56?Oro:Menta);
    Cofactor(5,qi,1.13,-1.45,toma>.8?Menta:Oro);
    for(int j=0;j<2;++j)
    {
        const V ini=arriba+V(.1+j*.28,.42,.09);
        const V fin=V(-5.53+j*.73,1.39,4.68);
        const V medio=Mix(ini,fin,.45)+Z(.49);
        CargaElectrica(Arco(ini,medio,fin,separa),.175,Proton,true);
        if(segunda)
        {
            const V p=V(-4.91+j*.76,1.06,-3.93);
            CargaElectrica(Arco(p,Mix(p,qi,.51)+Y(.52),qi+V(-.11+j*.33,.41,-.06),toma),.166,Proton,true);
        }
    }
    const V hemoC=c1+V(-.96,1.35,2.29);
    const V destino=hemoC+V(-2.92,.73,.48)*Liso(avanza,.78,.99);
    const FQuat rot=FRotator(0.,-11.+tiempo*21.,8.).Quaternion();
    const V pos=destino-rot.RotateVector(PuntoReal(P2B4Z,0));
    Montar(1,P2B4Z,pos,1.,rot,1,65,1);
    const V caminoA[4]={arriba+Y(.19),rieske+Y(.22),c1+Y(.29),destino+Y(.23)};
    const V caminoB[4]={arriba+Y(.19),bl+Y(.27),bh+Y(.29),qi+Y(.22)};
    if(Paso!=84)RutaRedox(*this,caminoA,4,avanza,.185,false);
    if(Paso!=83)RutaRedox(*this,caminoB,4,baja,.185,false);
    if(baja>.89||segunda)
    {
        Nube(qi,.53,toma>.8?Menta:Lila);
        if(segunda)CargaElectrica(qi+V(.16,.23,.04),.13,Electron);
    }
    if(Paso==82)
    {
        Guia(arriba,separa>.63?TEXT("Q tras oxidarse"):TEXT("Quinol · QH₂"),Menta,-1,.52);
        Guia(rieske,TEXT("Centro Fe–S"),Oro,1,.24);
        Guia(bl,TEXT("Hemo bL"),Lila,1,.57);
    }
    else if(Paso==83)
    {
        Guia(destino,TEXT("Citocromo c"),Menta,-1,.23);
        Guia(c1,TEXT("Hemo c1"),Oro,1,.34);
        Guia(rieske,TEXT("Rieske"),Lila,-1,.72);
    }
    else if(Paso==84)
    {
        Guia(bl,TEXT("Hemo bL"),Lila,1,.34);
        Guia(bh,TEXT("Hemo bH"),Lila,1,.72);
        Guia(qi,baja>.8?TEXT("Q con un electrón"):TEXT("Quinona interior"),Menta,-1,.75);
    }
    else
    {
        Guia(destino,segunda?TEXT("Segundo citocromo c"):TEXT("Primer citocromo c"),Menta,-1,.21);
        Guia(qi,toma>.81?TEXT("QH₂ regenerado"):TEXT("Sitio interior"),Lila,-1,.69);
        Guia(arriba,TEXT("Sitio exterior"),Oro,1,.35);
    }
}
void FVisor::ComplejoIV()
{
    Membrana(4);
    const V c=PuntoReal(P5IY5,0),cua=PuntoReal(P5IY5,1),a=PuntoReal(P5IY5,2);
    const V a3=PuntoReal(P5IY5,3),cub=PuntoReal(P5IY5,4);
    const V centro=(a3+cub)*.5+Y(.40);
    const V origen=V(5.34,.07,1.41);
    const V ox=Arco(origen,V(2.74,-.37,1.58),centro,Paso==87?Liso(U,.06,.81):1.);
    const double cambio=Paso==87?0.:Paso==88?Liso(U,.70,.95):1.;
    if(Paso==87||Paso==88)
    {
        for(int j=0;j<2;++j)
        {
            const double s=j?1.:-1.;
            const V p=Mix(ox+X(s*.168),centro+V(1.75*s,1.35,-2.19-.47*s),cambio);
            Bola(p,.176,Oxi,17);
            if(cambio>.002)
            {
                for(double h:{-1.,1.})
                {
                    const V ht=p+Girar(V(.214*h,.034,.164),-.7*s);
                    Bola(ht,.106*cambio,Hidrogeno);Puente(p,ht,.049*cambio,Oxi,Hidrogeno);
                }
                if(cambio>.55)Etiqueta(p,TEXT("H₂O"),Azul,1,24.);
            }
        }
        Tubo(ox-X(.168),ox+X(.168),.081*(1.-cambio),Oxi);
        Nube(ox,.43*(1.-cambio),Coral);
    }
    if(Paso==87)
    {
        Guia(c,TEXT("Citocromo c"),Azul,-1,.21);
        Guia(a3,TEXT("Hierro del hemo a₃"),Oro,-1,.73);
        Guia(cub,TEXT("Cobre B"),Lila,1,.71);
        Guia(ox,TEXT("Oxígeno"),Coral,1,.26);
        Nube(a3,.24,Oro);Nube(cub,.21,Lila);
    }
    else if(Paso==88)
    {
        const V ruta[4]={c+Y(.26),cua+Y(.29),a+Y(.41),centro};
        const double total=Lim(U/.76)*4.;
        const int j=FMath::Min(3,FMath::FloorToInt(total));
        if(U<.76)
        {
            RutaRedox(*this,ruta,4,total-j,.159,false);
            const V fuente=V(-1.89+1.26*j,.57,-3.09);
            const double tr=Liso(total-j,.0,.95);
            CargaElectrica(Arco(fuente,Mix(fuente,centro,.45)+Y(.71),centro,tr),.163,Proton,true);
        }
        for(int i=0;i<4;++i)
        {
            const V esq=V(-3.65+.51*i,.27,-3.34);
            if(total<i+1.)CargaElectrica(esq,.145,Proton,true);
            else Aro(esq,.135,.025,0x57737D);
        }
        Guia(cua,TEXT("Cobre A"),Lila,-1,.26);
        Guia(centro,TEXT("Centro catalítico"),Coral,1,.31);
        Guia(V(-2.6,.25,-3.35),TEXT("Protones químicos"),Oro,-1,.81);
    }
    else
    {
        BombearCuatro(*this,U,.09,1.29,3.46,3.36,.184);
        Agua3D(V(-3.4,.51,-3.63),.212,.33);Agua3D(V(-2.48,.51,-3.56),.212,-.45);
        Guia(centro,TEXT("Reducción de O₂"),Coral,1,.45);
        Guia(V(-2.88,.59,-3.64),TEXT("Agua formada"),Azul,-1,.76);
        Guia(V(1.8,3.52,3.22),TEXT("4 H⁺ bombeados"),Oro,1,.18);
    }
}
void FVisor::Transportador()
{
    Membrana(5);
    const V centro=Registros[Registro].Foco;
    const V sale=V(.26,.36,3.84),llega=V(-.28,.51,-3.47);
    const double t1=Liso(U,.07,.379),t2=Liso(U,.595,.929);
    const V p=Mix(Mix(sale,centro+Y(.39),t1),llega,t2);
    if(Paso==26)
    {
        const V a=p+V(-.32,.09,.01),b=p+V(.04,.10,.12),c=p+V(.41,.0,-.03);
        for(V punto:{a,b,c})Bola(punto,.16,Carbono,14);
        Tubo(a,b,.063,Enlace);Tubo(b,c,.063,Enlace);
        Acido(a,-X(1.),.34);
        const V o=b+V(.01,.13,.29);
        DobleEnlace(b,o,.026,Carbono,Oxi);Bola(o,.093,Oxi,11);
        Nube(p,.63,Menta);
        Guia(p,TEXT("Piruvato"),Menta,-1,Lim(.23+.56*Liso(U,.08,.93)));
    }
    else
    {
        if(Registro!=P9KNX)
        {
            const V extremo=Registro==P9KNY?sale:llega;
            Camino(centro+Y(.37),Mix(centro,extremo,.57)+Y(.53),extremo,.048,Menta);
            Nube(centro+Y(.36),.39,Menta);
        }
        else Aro(centro+Y(.51),.59,.051,Coral);
        Guia(centro,Registro==P9KNX?TEXT("Acceso ocluido"):TEXT("Cavidad"),Menta,-1,.47);
    }
    Guia(PuntoReal(Registro,0),TEXT("MPC2"),Menta,1,.31);
    Guia(PuntoReal(Registro,1),TEXT("MPC1"),Lila,1,.67);
    Etiqueta(V(4.6,.4,2.65),TEXT("Entre membranas"),Azul,1);
    Etiqueta(V(4.6,.4,-2.58),TEXT("Matriz"),Oro,1);
}

void FVisor::Relevo()
{
    Membrana(7);
    // Las dos proteínas de intercambio se distinguen del modelo de la enzima MDH2.
    for(int j=0;j<2;++j)
    {
        const double x=j?3.17:-3.15;
        const uint32 color=j?0x7F6CA3:0x367FA1;
        for(int i=0;i<6;++i)
        {
            const double a=Tau*i/6.;
            const V centro=V(x+.95*Coseno(a),.58*Seno(a),.0);
            if(centro.Y>.38)continue;
            TArray<V> hilo;
            for(int r=0;r<=22;++r)
            {
                const double t=double(r)/22.;
                hilo.Add(centro+V(.17*Seno(7.6*Pi*t),.18*Coseno(7.6*Pi*t),2.52*(t-.5)));
            }
            D.Tubo(hilo,.118,color,7);
        }
        Flecha(V(x-.35,.46,1.56),V(x-.35,.46,-1.56),.049,Azul);
        Flecha(V(x+.36,.46,-1.56),V(x+.36,.46,1.56),.049,Oro);
    }
    if(Modo!=1)
    {
        const auto& r=Registros[P4WLU];
        const int plano=ManualCorte?FMath::RoundToInt(Corte*128.):54;
        const FQuat q=FRotator(0.,-6.+11.*U,0.).Quaternion();
        const V centro(-5.7,-.38,-3.27);
        Montar(0,P4WLU,centro-q.RotateVector(r.Centro*.44),.44,q,EsCinta()?1:0,plano,1);
        Etiqueta(centro,TEXT("MDH2"),Menta,1,60.);
    }
    const double t=Paso==23?U*.31:Paso==24?.2+U*.36:.56+U*.44;
    const double mal=Liso(t,.27,.56),asp=Liso(t,.67,.91);
    const V oxa(-3.5,.38,3.09),interior(-3.5,.38,-3.08);
    auto cuatro=[&](V p,uint32 color,const TCHAR* nombre,int n=4)
    {
        V ant=p;
        for(int i=0;i<n;++i)
        {
            const V a=p+V((i-.5*(n-1))*.29,.061*Seno(i),i%2?.13:-.09);
            Bola(a,.144,color,11);
            if(i)Tubo(ant,a,.061,Enlace);
            ant=a;
        }
        Etiqueta(p,nombre,color,1,-25.);
    };
    const V ml=Mix(oxa,interior,mal);
    cuatro(ml,Menta,t<.17||t>.63?TEXT("Oxaloacetato"):TEXT("Malato"));
    const V kt=Mix(V(-2.8,.13,-2.3),V(-2.8,.13,2.29),mal);
    if(Paso==24)cuatro(kt+Y(.36),Oro,TEXT("Alfa-CG"),5);
    const V gl=Mix(V(2.81,.42,2.84),V(2.81,.42,-2.47),asp);
    const V as=Mix(V(3.63,.47,-3.19),V(3.63,.47,3.24),asp);
    if(Paso==25)
    {
        cuatro(gl-X(.28),Lila,TEXT("Glutamato"),5);CargaElectrica(gl+V(.14,.05,-.36),.14,Proton,true);
        cuatro(as+X(.35),Azul,TEXT("Aspartato"));
        Guia(V(3.22,.31,.0),TEXT("Segundo intercambio"),Lila,1,.47);
    }
    else
    {
        Etiqueta(V(3.27,.54,.0),TEXT("Segundo intercambio"),Lila,1);
        Guia(V(-3.1,.45,.0),TEXT("Malato por alfa-CG"),Menta,-1,.45);
    }
    const V ext(.94,.12,3.47),dentro(.87,.2,-3.37);
    Cofactor(2,ext,1.30,.0,0x9FB4EA);
    Cofactor(2,dentro,1.30,.0,0x9FB4EA);
    Etiqueta(ext+X(-1.),t<.2?TEXT("NADH"):TEXT("NAD⁺"),Lila,1,-36.);
    Etiqueta(dentro-X(1.),t<.63?TEXT("NAD⁺"):TEXT("NADH"),Lila,1,40.);
    for(int j=0;j<2;++j)
    {
        const V delta=Y(.27)+X(.12*j);
        const V carga=t<.28?Mix(ext,oxa,Liso(t,.04,.25)):t<.57?ml:Mix(interior,dentro,Liso(t,.57,.71));
        CargaElectrica(carga+delta+Z(.26),.125,Electron);
    }
    Etiqueta(V(6.35,.0,3.8),TEXT("Citosol"),Azul,1);
    Etiqueta(V(6.35,.0,-3.9),TEXT("Matriz"),Oro,1);
}

// Un pulso recorre una polilínea de centros reales. La interpolación es
// un marcador temporal y no representa una órbita del electrón.
static V EnRuta(const V* pts,int n,double u)
{
    const double s=Lim(u)*(n-1);
    const int k=FMath::Min(n-2,FMath::FloorToInt(s));return Mix(pts[k],pts[k+1],s-k);
}
static void RutaRedox(FVisor& v,const V* pts,int n,double u,double tam,bool doble)
{
    for(int i=0;i<n-1;++i)
    {
        const double q=Lim(u*(n-1)-i);
        v.Tubo(pts[i],pts[i+1],tam*.108,0x497C8E,7);
        if(q>.001)v.Tubo(pts[i],Mix(pts[i],pts[i+1],q),tam*.175,0x62CDB3,7);
    }
    for(int i=0;i<n;++i)
    {
        const double d=FMath::Abs(u*(n-1)-i);
        if(d<1.)v.Nube(pts[i],tam*(1.61-.54*d),Menta);
    }
    for(int j=0;j<(doble?2:1);++j)
    {
        const double q=Liso(u,j?.23:.01,j?.98:.78);
        const V p=EnRuta(pts,n,q)+Y(.15*tam)+Z((j?1.:-1.)*tam*.58);
        v.CargaElectrica(p,tam*.83,Electron);
    }
}
void FVisor::RedETF()
{
    Membrana(6);
    const double u=Liso(U,.02,.97);
    const FQuat r1=FRotator(0.,-17.+17.*u,-8.).Quaternion(),r2=FQuat(V::ForwardVector,Rad(60.));
    const V t1=V(-4.13+1.04*Seno(Pi*u),.2,-2.11);
    const V t2=V(3.14,.03,-2.07);
    const int modo=EsCinta()?5:4;
    const int plano=ManualCorte?FMath::RoundToInt(Corte*128.):-2;
    Montar(0,P1EFV,t1,.88,r1,modo,plano,3);
    Montar(1,P2GMH,t2,1.,r2,modo,plano,3);
    if(!Valido)return;
    const V a=Esculturas[0].Tf.TransformPosition(PuntoReal(P1EFV,0));
    const V b=Esculturas[1].Tf.TransformPosition(PuntoReal(P2GMH,0));
    const V c=Esculturas[1].Tf.TransformPosition(PuntoReal(P2GMH,1));
    const V q=Esculturas[1].Tf.TransformPosition(PuntoReal(P2GMH,2));
    const V ruta[4]={a,c,b,q};
    RutaRedox(*this,ruta,4,u<.5?u*2.:(u-.5)*2.,.219,false);
    if(u>=.5)Nube(q,.33,Menta);
    Guia(a,TEXT("FAD de ETF"),Oro,-1,.61);
    Guia(c,TEXT("Centro Fe–S"),Lila,1,.73);
    Guia(q,TEXT("Quinona"),Menta,1,.26);
    Etiqueta(t1-Z(2.88),TEXT("ETF"),Azul,1);
    Etiqueta(t2-Z(3.16),TEXT("Oxidorreductasa"),Azul,1);
}
void FVisor::DepositoQ()
{
    Membrana(8);
    const V final(4.1,1.33,.62);
    for(int j=0;j<3;++j)
    {
        const double x=-5.68+5.46*j;
        const V fuente(x,.02,-2.97),q(x,1.,-.21);
        const uint32 color=j==0?Azul:j==1?Lila:Oro;
        const double u=Liso(U,.02+j*.12,.65+j*.13);
        // Tres entradas se mantienen separadas para no sugerir que todas las
        // cargas ocupan una misma molécula de Q.
        const V pos=Mix(q,final+X((j-1)*2.63)+Z(.45*j),Liso(u,.6,1.));
        Cofactor(5,pos,1.18,-.19+j*.13,u>.52?Menta:Oro);
        const V inicio=fuente+Z(.24);
        for(int i=0;i<2;++i)
        {
            const V d=V(.22*i,.13,-.08*i);
            CargaElectrica(Arco(inicio+d,fuente+V(.11,1.,1.82),pos+d,Liso(u,.01,.53)),.129,Electron);
        }
        Aro(fuente,.52,.081,color,.0,1.83*Pi,.24);
        const TCHAR* textos[3]={TEXT("Complejo I"),TEXT("Complejo II"),TEXT("Desde ETF")};
        Etiqueta(fuente,textos[j],color,1,45.);
        Etiqueta(pos,u>.52?TEXT("QH₂"):TEXT("Q"),u>.52?Menta:Oro,1,-34.);
    }
    Etiqueta(V(-5.6,.32,3.15),TEXT("Reserva móvil de Q"),Menta,1);
    Flecha(V(-2.9,.31,3.25),V(5.7,.34,3.25),.057,Menta);
}
void FVisor::Complejos()
{
    if(Paso<=77)ComplejoI();
    else if(Paso<=79)ComplejoII();
    else if(Paso==80)RedETF();
    else if(Paso==81)DepositoQ();
    else if(Paso<=86)ComplejoIII();
    else ComplejoIV();
}

