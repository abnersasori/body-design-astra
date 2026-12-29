// Encuadre ampliado de los sustratos. Las coordenadas de la enzima permanecen
// en su escala. Los átomos de la cadena de interés se numeran en orden químico.
void FVisor::Glucolisis()
{
    const double t=U;
    const double k=EscalaQuimica;
    const V centro=CentroQuimico;
    auto p=[&](double x,double z,double y=0.){return centro+V(x,y,z)*k;};
    auto co=[&](V a,V b,double q)
    {
        if(q<.001)return;
        DobleEnlace(a,b,k*.052,Carbono,Oxi,q);Bola(b,k*.214*q,Oxi,14);
    };
    auto fos=[&](V carbono,V ox,V punto,double q)
    {
        Puente(carbono,ox,k*.068,Carbono,Oxi);
        Bola(ox,.206*k,Oxi,14);
        Tubo(ox,punto,.066*k*q,Fosforo);
        Fosfato(punto,.305*k,.14);
    };
    if(Paso<=11)
    {
        const double corte=Paso==11?Liso(t,.12,.47):0.;
        const double iso=Paso==11?Liso(t,.53,.88):0.;
        const double reordena=Paso==9?Liso(t,.21,.72):1.;
        const double giro=iso*Pi;
        V c[6];
        for(int i=0;i<6;++i)
        {
            const double s=i%2?1.:-1.;
            const V original=p((i-2.5)*1.105,.26*s-.33,-.16*s);
            const V local=V(((i%3)-1)*1.32,.15*s,.23*s);
            const V final=i<3?p(0.,1.7,-.18)+FQuat(V::UpVector,giro).RotateVector(local*k):
                p(0.,-1.61,.08)+local*k;
            c[i]=Mix(original,final,corte);
        }
        for(int i=0;i<6;++i)
        {
            if(i<5&&(i!=2||corte<.21))Tubo(c[i],c[i+1],.105*k*(i==2?1.-Liso(corte,0.,.21):1.),Enlace,11);
            Carbon(c[i],k*.29,Carbono,FString::FromInt(i+1));
        }
        const V ox1=c[0]+FQuat(V::UpVector,giro).RotateVector(V(-.65,.15,-.50)*k);
        const V p1=ox1+FQuat(V::UpVector,giro).RotateVector(V(-.55,.12,.38)*k);
        if(Paso==9)
        {
            co(c[0],ox1,1.-reordena);
            Alcohol(c[0],ox1-c[0],k,reordena);
        }
        else if(Paso==10)
        {
            const double u=Liso(t,.13,.85);
            const V atp=p(-2.19,2.36,.05);
            Alcohol(c[0],ox1-c[0],k,1.,u<.58);
            Nucleotido(atp,p1,u,2.19*k,Pi+.11,true);
            Tubo(ox1,p1,.07*k*Liso(u,.75,.92),Fosforo);
        }
        else fos(c[0],ox1,p1,1.);
        const V ox2=c[1]+V(.0,.22,.96)*k;
        const double segundo=reordena*(1.-iso);
        co(c[1],ox2,segundo);
        Alcohol(c[1],ox2-c[1],k,1.-segundo);
        const V ox3=c[2]+FQuat(V::UpVector,giro).RotateVector(V(.21,-.44,-.78)*k);
        Alcohol(c[2],ox3-c[2],k,1.-iso);co(c[2],ox3,iso);
        const V ox4=c[3]+Mix(V(.03,.34,.91),V(-.22,.21,.85),corte)*k;
        Alcohol(c[3],ox4-c[3],k,1.-corte);co(c[3],ox4,corte);
        Alcohol(c[4],V(.14,.25,-.89)*k,k);
        const V ox6=c[5]+V(.67,.27,.41)*k;
        fos(c[5],ox6,ox6+V(.54,.02,-.41)*k,1.);
        if(Paso==9)
        {
            Guia(reordena<.50?ox1:ox2,TEXT("C = O"),Coral,-1,.21);
            Guia(c[5],TEXT("Extremo con fosfato"),Oro,-1,.81);
            if(reordena>.17&&reordena<.88)
                DobleEnlace(c[0],c[1],.047*k,Carbono,Carbono,Entre(t,.22,.36,.57,.69));
        }
        if(Paso==10)Guia(ox1,TEXT("Nuevo fosfato"),Oro,-1,.75);
        if(Paso==11)
        {
            if(corte<.32)Guia((c[2]+c[3])*.5,TEXT("Corte C3–C4"),Coral,-1,.24);
            else
            {
                Guia(c[1],iso<.55?TEXT("DHAP"):TEXT("GAP"),Menta,-1,.27);
                Guia(c[4],TEXT("GAP"),Menta,-1,.73);
            }
        }
        return;
    }
    const V c1=p(-1.47,-.22,-.14),c2=p(.0,.28,.23),c3=p(1.42,-.22,-.06);
    const V ox1=c1+V(-.47,.16,.89)*k;
    const V oPi=c1+V(-.67,.21,-.61)*k;
    const V unido=oPi+V(-.78,.1,.20)*k;
    const V ox2=c2+V(0.,.28,1.03)*k;
    const V ox3=c3+V(.68,-.1,-.53)*k;
    const V p3=ox3+V(.67,.10,.29)*k;
    const V p2=ox2+V(.52,.04,.64)*k;
    for(int j=0;j<3;++j)Carbon(j==0?c1:j==1?c2:c3,.373*k,Carbono,FString::FromInt(j+1));
    Tubo(c1,c2,.12*k,Enlace,13);
    const double dob=Paso==15?Liso(t,.58,.87):Paso==16?1.-Liso(t,.50,.85):0.;
    if(dob<.999)Tubo(c2,c3,.12*k*(1.-dob),Enlace,13);
    if(dob>.001)DobleEnlace(c2,c3,.069*k,Carbono,Carbono,dob);
    if(Paso<=14)
    {
        co(c1,ox1,1.);
        const double captacion=Paso==14?1.:Liso(t,.28,.75);
        if(Paso<=13)
        {
            const V fosLibre=Arco(p(-3.75,-2.26,.21),p(-3.29,-2.00,.34),unido,captacion);
            Fosfato(fosLibre,k*.30,.33);
            const double enlace=Liso(captacion,.39,.96);
            Alcohol(c1,oPi-c1,k,enlace,false);Tubo(oPi,fosLibre,k*.065*enlace,Fosforo);
            const V h=Mix(c1-X(.85*k),p(-.19,2.31,.50),Liso(t,.09,.76));
            Bola(h,.134*k*(1.-Liso(t,.62,.83)),Hidrogeno);
            Tubo(c1,h,.042*k*(1.-Liso(t,.05,.27)),Hidrogeno);
            ParNAD(p(.09,2.45,.0),c1,t,true,.93*k);
            Guia(Paso==12?c1:fosLibre,Paso==12?TEXT("Extremo oxidado"):TEXT("Fosfato libre"),Paso==12?Azul:Oro,-1,.69);
        }
        else
        {
            Nucleotido(p(-2.13,2.49,.18),unido,t,2.15*k,Pi+.05);
            Alcohol(c1,oPi-c1,k,1.,false);
            Tubo(oPi,unido,k*.068*(1.-Liso(t,.04,.26)),Fosforo);
            Guia(c1,TEXT("Entrega de P"),Oro,-1,.68);
        }
        Alcohol(c2,V(.09,-.36,-1.08)*k,k);
        fos(c3,ox3,p3,1.);
    }
    else
    {
        Acido(c1,c1-c2,k);
        if(Paso==15)
        {
            const double a=Liso(t,.06,.46);
            const V f=Arco(p3,p(3.1,2.26,.61),p2,a);
            Fosfato(f,.30*k,.31);
            Alcohol(c3,ox3-c3,k,1.-dob,a>.54);
            Alcohol(c2,ox2-c2,k,1.,a<.56);
            Tubo(ox3,f,k*.073*(1.-Liso(a,.02,.19)),Fosforo);
            Tubo(ox2,f,k*.073*Liso(a,.8,.97),Fosforo);
            const V wa=Arco(ox3,p(2.35,-1.84,.07),p(3.06,-2.37,.08),dob);
            Agua3D(wa,k*.26*dob,.49);
            Guia(a<.86?f:Mix(c2,c3,.5),a<.86?TEXT("P cambia de sitio"):TEXT("Doble enlace"),Oro,-1,.26);
        }
        else if(Paso==16)
        {
            const V terminal=p(1.19,2.67,.43);
            Nucleotido(terminal,p2,t,2.06*k,-.07);
            Alcohol(c2,ox2-c2,k,dob,false);
            Tubo(ox2,p2,.07*k*(1.-Liso(t,.01,.22)),Fosforo);
            co(c2,ox2,1.-dob);
            Guia(c2,t<.5?TEXT("Fosfoenolpiruvato"):TEXT("Piruvato"),Menta,-1,.72);
        }
        else
        {
            const double lactato=Paso==17?0.:Paso==18?Liso(t,.22,.79):1.-Liso(t,.17,.79);
            co(c2,ox2,1.-lactato);Alcohol(c2,ox2-c2,k,lactato);
            const V oxh=c2+V(.03,.6,-.83)*k;
            Bola(oxh,.156*k*lactato,Hidrogeno);
            Tubo(c2,oxh,.053*k*lactato,Enlace);
            if(Paso==17)
            {
                const V n=p(.38,2.57,.25);
                Cofactor(2,n,1.71*k,.09,Menta);
                CargaElectrica(n+Y(.27*k),.14*k,Electron);
                CargaElectrica(n+V(.21,.27,.21)*k,.14*k,Electron);
                Etiqueta(n,TEXT("NADH"),Menta,1,-37.);
                Guia(n,TEXT("Par ya recibido"),Menta,-1,.22);
            }
            else
            {
                ParNAD(p(1.51,2.26,.21),c2,t,Paso==19,.98*k);
                Guia(ox2,lactato>.5?TEXT("OH del lactato"):TEXT("C = O del piruvato"),Coral,-1,.24);
            }
        }
    }
    if(Paso<=16)Etiqueta(p(0.,-2.26),TEXT("Una de dos cadenas"),Azul,1);
}

void FVisor::Grasas()
{
    const double k=EscalaQuimica;const V centro=CentroQuimico;
    auto p=[&](double x,double z,double y=0.){return centro+V(x,y,z)*k;};
    const double t=U;
    if(Paso==34)
    {
        V puntos[6];
        for(int i=0;i<6;++i)
        {
            const double a=Tau*i/6.;
            puntos[i]=p(-2.57+.93*Coseno(a),1.78+.77*Seno(a),.21*Coseno(3.*a));
        }
        for(int i=0;i<6;++i)
        {
            Bola(puntos[i],.201*k,i==5?Oxi:Carbono);
            Tubo(puntos[i],puntos[(i+1)%6],.078*k,Enlace);
        }
        const V ch=puntos[4]+V(-.48,.06,-.49)*k;
        Bola(ch,.19*k,Carbono);Tubo(puntos[4],ch,.08*k,Enlace);
        V anterior=V::ZeroVector;
        for(int i=0;i<16;++i)
        {
            const V a=p(-3.98+.249*i,-1.83+(i%2?.14:-.14),.13*Seno(i*.43));
            Bola(a,.122*k,Oro,10);
            if(i)Tubo(a,anterior,.051*k,Oro);
            anterior=a;
        }
        const V producto=p(2.32,.06,.09);
        for(int j=0;j<2;++j)
        {
            const V h=j?p(-.07,-1.83):p(-1.35,1.76);
            MarcaCurso(h,p(.88,j?-1.29:1.33,.21),producto-X(.54*k),Liso(t,j?.29:.01,j?.97:.69),.124*k,j?Oro:Azul);
        }
        Bola(producto,.29*k,Acetilo);Bola(producto+X(.69*k),.29*k,Acetilo);
        Tubo(producto,producto+X(.69*k),.11*k,Acetilo);
        Etiqueta(producto,TEXT("Acetilo"),Oro,1,-39.);
        Etiqueta(p(-2.59,2.9),TEXT("Glucosa"),Azul,1,-10.);
        Etiqueta(p(-1.98,-2.51),TEXT("Ácido graso"),Oro,1,8.);
        return;
    }
    if(Paso==41)
    {
        const double x=Lim(t)*7.;
        const int cortes=FMath::Min(7,FMath::FloorToInt(x));
        const double q=Frac(x);
        for(int j=0;j<8;++j)
        {
            const double fr=j==7?Liso(x,6.2,7.):Liso(x,j+.02,j+.94);
            const int fila=j/4,col=j%4;
            const V original=p(-3.52+j*1.01,.07,.11*Seno(j));
            const V final=p(-3.01+col*2.0,fila?-1.91:1.96,.18*Seno(j));
            const V a=Arco(original,Mix(original,final,.51)+Y(.41*k),final,fr);
            const V delta=V(.29,.06,fr*.13+.09)*k;
            const uint32 ca=Matiz(Carbono,Acetilo,fr);
            Bola(a-delta,k*.21,ca,13);Bola(a+delta,k*.21,ca,13);
            Tubo(a-delta,a+delta,k*.081,ca);
            if(j<7&&fr<.2)Tubo(original+delta,original+X(1.01*k)-delta,k*.066*(1.-fr*5.),Enlace);
            if(j==cortes&&j<7)Nube(a+delta+X(.20*k),.19*k*Entre(q,.0,.16,.66,.97),Coral);
            if(fr>.9)Etiqueta(a,FString::FromInt(j+1),Oro,1,fila?31.:-31.);
        }
        Etiqueta(p(0.,-3.28),FString::FromInt(cortes)+TEXT(" de 7 cortes"),Menta,1);
        return;
    }
    if(Paso==36||Paso==37)
    {
        const bool cruza=Paso==37;
        const double q=cruza?Liso(t,.06,.60):0.;
        const double carga=cruza?1.-Liso(t,.64,.90):Liso(t,.19,.70);
        const double altura=cruza?Mix(2.31,-1.87,q):.87;
        if(cruza)
        {
            // Fragmento de bicapa para situar el antiporte en relación con CPT II.
            for(int i=-10;i<=10;++i)
            {
                const double x=i*.395;
                if(FMath::Abs(x)<1.08)continue;
                for(double signo:{-1.,1.})
                {
                    const V base=p(x,.53*signo,-.73);
                    Bola(base,.152*k,0x456E83,9);
                    Tubo(base,base-Z(.42*k*signo),.067*k,0x345264,6);
                }
            }
            for(int j:{-1,1})D.Bola(p(j*1.,0.,-.4),V(.39,.57,.87)*k,0x5873A0,FRotator(j*12.,0.,0.),12);
            Flecha(p(-.36,1.01,.03),p(-.36,-1.01,.03),k*.051,Menta);
            Flecha(p(.42,-1.01,.03),p(.42,1.01,.03),k*.051,Lila);
            const V libre=p(.42,Mix(-1.71,2.74,q),.47);
            Bola(libre,.23*k,Lila);Nube(libre,.31*k,Lila);
            if(q>.46)Etiqueta(libre,TEXT("Carnitina libre"),Lila,1,-27.);
            Guia(p(-2.8,-.58,-.75),TEXT("Matriz"),Azul,-1,.80);
        }
        const V acilo=p(-1.84,altura,.14);
        V anterior=acilo;
        for(int i=0;i<16;++i)
        {
            const V v=acilo+V(.30*i,.16*Seno(i*.42),i%2?.14:-.14)*k;
            Bola(v,.147*k,Acetilo,10);if(i)Tubo(v,anterior,.057*k,Acetilo);
            anterior=v;
        }
        const V car=p(-2.51,Mix(altura-1.43,altura-.20,carga),.23);
        const V ox=car+V(.31,.07,.22)*k;
        Bola(car,.26*k,Lila);Bola(ox,.154*k,Oxi);
        Tubo(car,ox,.08*k,Lila);Tubo(ox,acilo,.062*k*Liso(carga,.34,.96),Oxi);
        const V azu=p(-2.21,Mix(altura+.55,altura+1.33,carga),.11);
        if(!cruza||q>.81)
        {
            const double e=cruza?Liso(q,.81,.99):1.;
            AzufreCoA(azu,V(-.71,.1,.49),.68*k*e,carga);
            Tubo(azu,acilo,.071*k*e*(1.-Liso(carga,.07,.51)),Azufre);
        }
        Etiqueta(car,carga>.72?TEXT("Acilcarnitina"):TEXT("Carnitina"),Lila,1,30.);
        return;
    }
    if(Paso==35)
    {
        const double a=Liso(t,.20,.75);
        V anterior=V::ZeroVector;
        const V cabeza=p(-2.24,.08,.18);
        for(int i=0;i<16;++i)
        {
            const V v=cabeza+V(.411*i,.12*Seno(i*.33),i%2?.24:0.)*k;
            Bola(v,.173*k,Carbono,11);if(i)Tubo(v,anterior,.067*k,Enlace);
            anterior=v;
        }
        const V ox=cabeza+V(-.47,.13,.66)*k;
        DobleEnlace(cabeza,ox,k*.045,Carbono,Oxi);Bola(ox,.18*k,Oxi);
        const V hidro=cabeza+V(-.44,.06,-.65)*k;
        Alcohol(cabeza,hidro-cabeza,k,1.-a,false);
        const V azu=Mix(p(-2.84,-2.12,.08),hidro,a);
        AzufreCoA(azu,V(-.61,.09,-.78),.87*k,1.-a);
        Tubo(azu,cabeza,.073*k*Liso(a,.55,.97),Azufre);
        Etiqueta(cabeza,TEXT("C1"),Blanco,1,-37.);
        Etiqueta(anterior,TEXT("C16"),Azul,1,-34.);
        Etiqueta(p(.82,-1.98),TEXT("ATP da AMP y pirofosfato"),Oro,1);
        return;
    }
    const double oxida=Paso==38?Liso(t,.20,.79):1.;
    const double agua=Paso==39?Liso(t,.08,.42):Paso>39?1.:0.;
    const double nad=Paso==39?Liso(t,.53,.86):Paso>39?1.:0.;
    const double corte=Paso==40?Liso(t,.25,.81):0.;
    const double dupla=oxida*(1.-agua);
    V c[16];
    for(int i=0;i<16;++i)
    {
        const double x=i<4?-2.55+1.06*i:.63+(i-3)*.285;
        const double z=i<4?(i==0?-.57:i==3?.56:(i%2?.15:-.15)*(1.-dupla)):
            .46+(i%2?.135:-.135);
        c[i]=p(x,z,.22*Seno(i*.48))+V(i<2?-.23:.17,.14,i<2?-1.15:.64)*(k*corte);
        if(i<3)Carbon(c[i],.29*k,i<2&&Paso==40?Acetilo:Carbono,FString::FromInt(i+1));
        else Bola(c[i],(i==3?.182:.121)*k,Carbono,10);
        if(!i)continue;
        if(i==2)
        {
            Tubo(c[1],c[2],.099*k*(1.-dupla)*(1.-Liso(corte,.01,.29)),Enlace);
            DobleEnlace(c[1],c[2],.058*k,Carbono,Carbono,dupla);
        }
        else Tubo(c[i-1],c[i],(i<4?.089:.05)*k,Enlace,7);
    }
    const V azu=c[0]+V(-.61,.14,-.6)*k;
    const V ox=c[0]+V(-.44,.06,.64)*k;
    AzufreCoA(azu,V(.59,.05,-.86),.58*k,0.);
    Tubo(azu,c[0],.077*k,Azufre);
    DobleEnlace(c[0],ox,.046*k,Carbono,Oxi);Bola(ox,.19*k,Oxi);
    const V b=c[2]+V(.04,-.09,-.91)*k;
    if(Paso==38)
    {
        ParNAD(p(-.08,2.27,.15),Mix(c[1],c[2],.5),t,true,.91*k,true);
        Guia(c[2],TEXT("Beta · C3"),Menta,-1,.71);
    }
    if(Paso==39)
    {
        Agua3D(Arco(p(.11,-2.82,.18),p(.78,-1.94,.17),b,agua),k*.28*(1.-agua),-.35);
        Alcohol(c[2],b-c[2],k,agua*(1.-nad));
        ParNAD(p(.75,2.22,.16),c[2],Liso(t,.45,.93),true,.90*k);
        Guia(b,nad>.6?TEXT("Cetona"):TEXT("Hidratación"),Coral,-1,.74);
    }
    if(nad>.001)
    {
        DobleEnlace(c[2],b,k*.05,Carbono,Oxi,nad);Bola(b,.205*k*nad,Oxi);
    }
    if(Paso==40)
    {
        const V nuevo=Mix(p(-1.47,2.06,.11),c[2]+V(-.75,.1,.38)*k,corte);
        AzufreCoA(nuevo,V(-.71,.23,.68),.68*k,1.-corte);
        Tubo(nuevo,c[2],.075*k*Liso(corte,.42,.93),Azufre);
        if(corte>.65)
        {
            Etiqueta(c[1],TEXT("Acetilo"),Oro,1,34.);
            Etiqueta(c[10],TEXT("Quedan 14 C"),Azul,1,-34.);
        }
        else Guia(Mix(c[1],c[2],.5),TEXT("Corte C2–C3"),Coral,-1,.71);
    }
}

void FVisor::PuentePiruvato()
{
    const double k=EscalaQuimica;
    const V centro=CentroQuimico;
    auto p=[&](double x,double z,double y=0.){return centro+V(x,y,z)*k;};
    const double t=U;
    if(Paso==28)
    {
        const double q=Liso(t,.27,.78);
        const V c1=p(-1.72,.01,.1),c2=p(-.18,-.18,.28),c3=p(1.24,.21,-.11);
        if(q<.002)
        {
            Carbon(c1,.344*k,Carbono,TEXT("1"));
            Acido(c1,c1-c2,k);
            Tubo(c1,c2,k*.106,Enlace);
        }
        else DesprendeCO2(c1,p(-2.68,2.51,.09),q,k,1,false);
        Carbon(c2,.35*k,Acetilo,TEXT("2"));Carbon(c3,.35*k,Acetilo,TEXT("3"));
        Tubo(c2,c3,.11*k,Enlace,10);
        const V ox=c2+V(-.07,.08,.92)*k;
        const double a=Liso(t,.03,.34);
        DobleEnlace(c2,ox,.055*k,Acetilo,Oxi,1.-a);
        Bola(ox,.24*k*(1.-a),Oxi);Alcohol(c2,ox-c2,k,a);
        // Se destaca el anillo de tiazolio de TPP. La estructura completa se ve al ampliar.
        const V th=Mix(p(-.64,-2.85),p(-.42,-1.82),a);
        V anillo[5];
        for(int j=0;j<5;++j)anillo[j]=th+Girar(V(.05,.14,.63)*k,Tau*j/5.);
        for(int j=0;j<5;++j)
        {
            Bola(anillo[j],(j==1?.247:.18)*k,j==1?Azufre:j==4?Nitro:0x8EABBE);
            Tubo(anillo[j],anillo[(j+1)%5],.068*k,Enlace);
        }
        Tubo(c2,anillo[0],.094*k*a,Acetilo);
        Etiqueta(th,TEXT("TPP"),Lila,1,48.);
        Guia(q>.39?c2:c1,q>.39?TEXT("Quedan dos C"):TEXT("Sale el C1"),q>.39?Oro:Azul,-1,.28);
        return;
    }
    if(Paso==33)
    {
        const V origen=p(-2.7,0.),uno=p(1.70,1.76),dos=p(1.70,-1.76);
        const double q=Liso(t,.12,.76);
        auto cadena=[&](V c,int n,double r,uint32 color)
        {
            for(int i=0;i<n;++i)
            {
                const V a=c+V(.61*(i-.5*(n-1)),.12*(i%2),.19*(i%2))*k*r;
                Bola(a,.218*k*r,color,14);
                if(i)Tubo(a,a-X(.61*k*r)+Z((i%2?-.19:.19)*k*r),.077*k*r,color);
            }
        };
        cadena(origen,3,1.3,Carbono);cadena(uno,2,1.4,Acetilo);cadena(dos,3,1.3,Menta);
        Etiqueta(origen,TEXT("Piruvato"),Azul,1,-36.);
        Etiqueta(uno,TEXT("Acetil-CoA"),Oro,1,-34.);
        Etiqueta(dos,TEXT("Lactato"),Menta,1,35.);
        const V bif=p(-1.4,.02);
        Flecha(bif,uno-X(.82*k),.062*k*(1.-.65*q),Matiz(Oro,Tenue,q));
        Flecha(bif,dos-X(1.14*k),.055*k*(1.+.82*q),Menta);
        const V a=Arco(bif,p(.14,-.46,.13),dos-X(.86*k),q);
        Bola(a,.159*k,Menta);Nube(a,.33*k,Menta);
        Bola(p(-2.55,2.46),.257*k,Oxi);Bola(p(-2.11,2.46),.257*k,Oxi);
        Etiqueta(p(-2.3,2.55),TEXT("Hay O₂"),Blanco,1,-27.);
        return;
    }
    if(Paso==32)
    {
        const V flav=p(-.56,.86,.02),nad=p(.62,-.87,.12);
        Cofactor(3,flav,k*1.47,.34,0xEEAD55);
        Cofactor(2,nad,k*1.57,Pi+.19,Lila);
        const double q=Liso(t,.17,.77);
        for(int i=0;i<2;++i)
        {
            const V d=V((i-.5)*.31,.27,0.)*k;
            CargaElectrica(Arco(flav+d,p(-.23+.38*i,.0,.51),nad+d,q),.133*k,Electron);
        }
        Guia(flav,q<.6?TEXT("FAD reducido"):TEXT("FAD"),Oro,-1,.24);
        Guia(nad,q<.6?TEXT("NAD⁺"):TEXT("NADH"),Menta,-1,.76);
        return;
    }
    const double soltar=Paso==30?Liso(t,.24,.79):0.;
    const double red=Paso==29?Liso(t,.25,.57):Paso==30?1.:1.-Liso(t,.3,.83);
    const V pivote=p(-2.72,2.70,.02);
    const double angulo=Paso==29?-.99+.58*Liso(t,.36,.98):Paso==30?-.41-.19*soltar:-.72+.43*Liso(t,.01,.51);
    const V dir=Girar(X(1.),angulo),perp=Girar(Z(1.),angulo);
    V c[8];
    for(int i=0;i<8;++i)
    {
        const double q=i/7.;
        c[i]=pivote+(dir*(.493*i)+perp*((i%2?.135:-.135)-.18*Seno(q*Pi))+Y(.23*Seno(q*5.)))*k;
        Bola(c[i],k*(i==0?.225:.165),i==0?Nitro:0x91B3CF,12);
        if(i)Tubo(c[i-1],c[i],.064*k,Enlace);
    }
    const V s6=c[5]+(-perp*.61+dir*.21)*k;
    const V s8=Mix(c[7]+(-perp*.56-dir*.26)*k,c[7]+(-perp*.51+dir*.28+Y(.19))*k,red);
    Puente(c[5],s6,.067*k,Enlace,Azufre);Puente(c[7],s8,.067*k,Enlace,Azufre);
    Bola(s6,.247*k,Azufre);Bola(s8,.247*k,Azufre);
    Tubo(s6,s8,.083*k*(1.-red),Azufre);
    const V h=s6-perp*.47*k;
    Tubo(s6,h,.057*k*red,Azufre);Bola(h,.13*k*red,Hidrogeno);
    Etiqueta(s6,TEXT("S"),0x433318);Etiqueta(s8,TEXT("S"),0x433318);
    Guia(pivote,TEXT("Brazo de E2"),Azul,-1,.21);
    if(Paso==29||Paso==30)
    {
        const V azufreCo=p(1.21,-1.61,.14);
        const V cercano=s8+V(.37,.03,-.79)*k;
        const V a=Paso==29?Arco(p(1.38,-2.19,.12),p(1.26,-1.05,.18),cercano,Liso(t,.01,.42)):
            Arco(cercano,p(1.10,.13,.32),azufreCo+V(.28,.09,.80)*k,soltar);
        const V b=a+V(1.13,-.22,-.38)*k;
        Carbon(a,.302*k,Acetilo,TEXT("A1"));Carbon(b,.302*k,Acetilo,TEXT("A2"));
        Tubo(a,b,k*.098,Acetilo);
        const V ox=a+V(.09,.25,.82)*k;
        const double oxida=Paso==29?Liso(t,.21,.62):1.;
        Alcohol(a,ox-a,k,1.-oxida);
        DobleEnlace(a,ox,.052*k,Acetilo,Oxi,oxida);Bola(ox,.208*k*oxida,Oxi);
        Tubo(a,s8,k*.082*red*(1.-Liso(soltar,.01,.39)),Azufre);
        if(Paso==30)
        {
            AzufreCoA(azufreCo,V(-.94,.12,-.42),k,1.-soltar);
            Tubo(azufreCo,a,.082*k*Liso(soltar,.52,.98),Azufre);
        }
        else Etiqueta(a,TEXT("Dos carbonos"),Oro,1,42.);
    }
    if(Paso==31)
    {
        const V flav=p(.49,-1.84,.05);
        Cofactor(3,flav,k*1.51,.27,Oro);
        for(int j=0;j<2;++j)
        {
            const V a=j?s8:s6;
            const V d=flav+Y(.31*k)+X((j-.5)*.3*k);
            CargaElectrica(Arco(a,p(1.17+j*.29,-.58,.61),d,Liso(t,.18,.74)),.132*k,Electron);
        }
        Etiqueta(flav,red>.38?TEXT("FAD"):TEXT("FAD reducido"),Oro,1,36.);
        if(red<.31)Guia((s6+s8)*.5,TEXT("Enlace S–S"),Oro,-1,.61);
    }
}

