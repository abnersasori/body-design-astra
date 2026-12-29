// Reservas, respiración muscular y lectura de estructuras depositadas.

void FVisor::Reserva()
{
    const double z=S(Z(),.682,.894),t=U();
    const bool recuperar=P()==168||EsPCr(P());
    if(P()==163||P()==168){
        const double a=recuperar?1.-t:t,abierto=1.-Ventana(a,.058,.247,.682,.975);
        const double gira=S(a,.302,.657),sale=S(a,.311,.408),llega=S(a,.54,.653);
        Cam.Definir(V(.12,.7,.06),L(10.9,6.33,z),-76.-25.*z,5.7+8.*z,0.);
        NombrePlano(recuperar?TEXT("Recarga de la reserva"):TEXT("La reserva entrega un fosfato"),TEXT("Creatina quinasa"),
            TEXT("Intercambio reversible  ·  Los colores siguen al mismo grupo fosfato"));
        for(int signo:{-1,1}){
            const V pos(signo*(1.721+.317*abierto),-.875,-.059);
            D.Bola(pos,V(2.141,1.23,2.371),signo>0?0x44698B:0x477A8B,FRotator(-15.*signo,0.,.0),20);
            for(int j=0;j<14;++j){
                const double ang=Tau*j/14.;
                const V v=pos+V(2.05*std::cos(ang),.51*std::sin(3.1*j),1.923*std::sin(ang));
                D.Bola(v,V(.84,.83,.784),j%2?0x547D97:0x659BA7,FRotator(15.,23.*j,0.),10);
            }
        }
        const double entrada=1.-S(a,.0,.216),fin=S(a,.729,.959);
        const V b(-.293-.974*entrada-.711*fin,1.19,.197+.81*entrada+.821*fin);
        const V cr(1.194+.871*entrada+.865*fin,1.27,-.17-.686*entrada-.618*fin);
        const V adp=b+LX(.783)+LZ(.15),pcr=cr+V(-.748,.031,-.271);
        const V f=Arco(pcr,V(.265,1.372,-.237),V(.36,1.307,.055),adp,gira);
        Nucleotido(b,.826,.0,.0);
        Fosforilo(f,.826,.35*T());
        Linea(cr,f,.107*(1.-sale),Dorado);
        Linea(b,f,.107*llega,Dorado);
        D.Bola(cr,V(.611,.407,.389),0xAD89CB,FRotator(-12.,13.,0.),12);
        const V c=cr+V(.936,.0,.172);
        Linea(cr,c,.177,Lila);Bola(c,.377,Lila);
        Bola(c+V(.635,.017,-.318),.292,0x8D6AAF);
        Linea(c,c+V(.635,.017,-.318),.153,Lila);
        Rotulo(cr,sale>.5?TEXT("Creatina"):TEXT("Fosfocreatina"),Lila,1,.763);
        Rotulo(b-LX(1.6),llega>.5?TEXT("ATP"):TEXT("ADP"),Agua,-1,.195);
        Rotulo(f,TEXT("Grupo transferido"),Dorado,1,.218);
        Rotulo(V(-1.64,.28,-1.836),TEXT("Creatina quinasa"),Azul,-1,.752);
        return;
    }
    const double fr=EsPCr(P())?M.PCr.Fraccion():1.-.762*S(t,.053,.873);
    Cam.Definir(V(0.,.15,-.045),L(12.38,9.15,z),-100.+22.*z,13.+6.2*z,0.);
    NombrePlano(recuperar?TEXT("La señal de la reserva vuelve"):TEXT("Cambios al iniciar el trabajo"),
        TEXT("Fosfocreatina y ATP"),
        TEXT("Cada símbolo es una parte de la reserva ilustrada  ·  Tiempo separado del vídeo"));
    Mito(V(-3.72,-1.151,-.51),1.615,.22);
    const V beta=V(-2.617,.26,2.144);
    Nucleotido(beta,.805,.0,1.);
    const V cr=V(3.21,.495,.0);
    for(int i=0;i<20;++i){
        const int j=i%4,k=i/4;
        const V p=cr+V(1.335*(j-1.5),-.32*k+.04*std::sin(3.*i),1.133*(2.-k));
        const double alpha=Lim(fr*20.-i);
        D.Bola(p,V(.441,.333,.258),alpha>.1?0xAB8ECB:0x63597C,FRotator(32.,.0,.0),8);
        Bola(p+V(.434,.0,.098),.181,0x937CBB);
        if(alpha>.001){
            const V cabeza=p+V(-.268,.207,.316);
            Linea(p,cabeza,.114*alpha,0xCBB99B,5);
            Fosforilo(cabeza,.62*alpha,0.);
        }
    }
    for(int j=0;j<4;++j){
        const double u0=Frac(T()*.132+.25*j);
        const double f=recuperar?u0:1.-u0;
        const double s=Ver(f)*FMath::Min(1.,(recuperar?1.-fr:fr)*4.);
        const V punto=Arco(beta+LX(.787),V(-.46,1.59,2.73),V(.19,1.36,1.55),cr+V(-2.317,.429,.914),f);
        Fosforilo(punto,.607*s,.544*T());
    }
    Rotulo(cr+V(1.385,.088,1.153),TEXT("Fosfocreatina"),Dorado,1,.217);
    Rotulo(cr+V(.054,-.09,-2.27),TEXT("Reserva ilustrada"),Lila,1,.748);
    Rotulo(beta,TEXT("ATP"),Agua,-1,.213);
    Rotulo(V(-3.67,-.26,-.753),TEXT("Mitocondria"),Dorado,-1,.755);
}

void FVisor::Cadena()
{
    const int paso=P();
    const bool coq=paso>=176;
    const double z=S(Z(),.682,.888),disp=M.B;
    const double ciclo=T()*.076;
    const V i(-7.82,.0,.0),ii(-3.67,.0,.0),iii(1.037,.0,.0),iv(6.7,.0,.0);
    const V foco=coq?V(-1.933,.059,-.24):paso==166?V(-4.29,0.,-.162):V(4.787,.0,.087);
    Cam.Definir(Mez(V(-.16,.0,-.243),foco,.976*z),L(14.39,7.591,z),-82.-12.*z,11.-4.24*z,0.);
    NombrePlano(coq?TEXT("Coenzima Q en la membrana interna"):
        paso==166?TEXT("Recuperación del NAD oxidado"):TEXT("El último aceptor es el oxígeno"),
        coq?TEXT("Q10 entre los complejos"):TEXT("Cadena respiratoria de la fibra"),
        TEXT("Esquema de recorridos  ·  El número de partículas no indica estequiometría"));
    // Arriba está el espacio intermembrana. La matriz queda hacia abajo.
    Bicapa(V(-10.91,0.,0.),3.451,.773,2);
    Bicapa(V(-5.75,0.,0.),1.858,.773,2);
    Bicapa(V(-1.526,0.,0.),2.426,.773,2);
    Bicapa(V(3.779,0.,0.),3.185,.773,2);
    Bicapa(V(9.986,0.,0.),4.481,.773,2);
    const V centros[4]={i,ii,iii,iv};
    const uint32 color[4]={0x5A94B9,0x9A7ABD,0x5EB2A6,0xCD8259};
    for(int j=0;j<4;++j){
        const V c=centros[j];
        const double ancho=j==1?.931:1.14;
        const double alto=j==1?.994:1.768;
        D.Bola(c,V(ancho,.92,alto),color[j],FRotator(6.,.0,.0),15);
        for(int k=0;k<12;++k){
            const double a=Tau*k/12.;
            const V d=V(ancho*.782*std::cos(a),.674*std::sin(a),.0);
            const V a1=c+d+LZ(alto*(1.+.135*std::sin(k*.42)));
            const V a2=c+d-LZ(alto*(1.+.118*std::cos(k)));
            Ruta3(a1,a1+V(.148,.058,-.918),a2+V(-.249,.018,.716),a2,.224,color[j],7);
            Bola(a1,.275,k%3==0?0x8DACA9:color[j]);
            Bola(a2,.284,color[j]);
        }
        const int n=j==1?7:j==0?10:5;
        for(int k=0;k<n;++k){
            const double s=Azar(j*57+44*k);
            const V a=c+V((j==0?-.94:0.)+.685*std::sin(6.91*k),.127*std::cos(11.*k),-alto*.61-1.18*s);
            D.Bola(a,V(.754,.691,.743),color[j],FRotator(11.,24.,.0),11);
        }
        if(j==0)D.Bola(c+V(-1.226,0.,-2.592),V(1.266,.859,1.69),color[j],FRotator(9.,.0,.0),13);
        if(j==1)D.Bola(c+V(.316,-.117,-2.264),V(1.243,.734,1.08),0x8660AC,FRotator(-4.,31.,.0),13);
        if(j!=1){
            for(int k=0;k<3;++k){
                const double t=Frac(ciclo*3.+.333*k+.14*j);
                const V a=c+V(-.364+.481*std::sin(3.*k),.945,6.42*(t-.5));
                Bola(a,.128*Ver(t)*S(disp,.0,.18+.34*k),0xEC9E92);
            }
        }
    }
    auto quinona=[&](V o,double radio,double carga,double onda){
        if(radio<.012)return;
        for(int j=0;j<6;++j){
            const V a=o+V(.283*std::cos(j*Tau/6.),0.,.249*std::sin(j*Tau/6.))*radio;
            const V b=o+V(.283*std::cos((j+1)*Tau/6.),0.,.249*std::sin((j+1)*Tau/6.))*radio;
            Bola(a,.105*radio,0xF1BB7D,6);
            Linea(a,b,.063*radio,Dorado,5);
        }
        V ant=o-LX(.286*radio);
        for(int j=0;j<10;++j){
            const V v=o+V(-.311-.183*(j+1),-.057*std::sin(.59*j+onda),.118*std::sin(1.047*j+onda)+.081*(j%2))*radio;
            Linea(ant,v,.067*radio,0xD39659,5);ant=v;
        }
        for(int j:{1,-1})Bola(o+V(.012,.018,j*.317)*radio,(.10+.065*carga)*radio,carga>.5?0xFFF39B:0xEB765C,7);
    };
    V referenciaQ=ii+V(.716,1.139,-.269),referenciaC=iii+LZ(2.038);
    bool hayQ=false;
    for(int j=0;j<4;++j){
        const double t=Frac(2.*ciclo+j*.25);
        const V origen=(j%2?i:ii)+V(.716,1.139,-.269);
        const V destino=iii+V(-.635,1.12,-.117);
        const double n=coq?disp:1.;
        const double libre=S(n,.002+.24*j,.13+.24*j);
        const double via=S(t,.0,.507);
        const double regreso=S(t,.554,.983);
        const V v=Mez(origen,destino,via-regreso)+V(.0,.099,.285*std::cos(t*Tau));
        if(j==0&&libre>.016){referenciaQ=v;hayQ=true;}
        quinona(v,.798*libre,t<.534?1.:0.,.67*T());
    }
    // El citocromo c lleva electrones por el lado del espacio intermembrana.
    for(int j=0;j<3;++j){
        const double t=Frac(1.516*ciclo+.333333*j),v=S(t,.051,.532)-S(t,.548,.984);
        const V apo=Arco(iii+LZ(2.038),V(3.666,.94,3.921),iv+LZ(2.033),v);
        if(j==0)referenciaC=apo;
        D.Bola(apo,V(.59,.482,.598),0x9A755F,FRotator(22.,30.,0.),10);
        if(t<.506)Bola(apo+LY(.439),.18*S(disp,.0,.22+.291*j),Dorado);
    }
    V referenciaGas=iv+V(1.442,1.14,-2.361);
    double radioGas=0.;
    if(!coq){
        const V centro=iv+V(.007,1.124,-.573);
        for(int j=0;j<3;++j){
            const double t=Frac(1.8*ciclo+j/3.);
            const double k=paso==165?S(disp,.0,.195+.34*j):j==1?1.:.68;
            const V o2=Arco(iv+V(2.611,1.134,-3.386),iv+V(2.356,1.91,-.857),centro,S(t,.046,.643));
            const double rg=.16*Ver(t)*k*(1.-S(t,.622,.68));
            if(rg>radioGas){referenciaGas=o2;radioGas=rg;}
            Gas(o2,rg,1.09*T()+j);
            const double cambiar=S(t,.651,.984);
            if(t>.633)for(int s:{-1,1}){
                const V o=Mez(centro,iv+V(s*.891,1.49,-3.535),cambiar);
                const double r=Ver(t)*.171*k*S(disp,.0,.182+.296*j);
                Bola(o,r,Azul);Bola(o+V(-.719,.006,-.582)*r,r*.54,Claro);Bola(o+V(.746,.0,-.56)*r,r*.54,Claro);
            }
        }
        for(int j=0;j<4;++j){
            const double a=j*Tau/4.+T()*.416;
            const V c=i+V(-.635+2.421*std::cos(a),.876,-3.526+.445*std::sin(a));
            D.Bola(c,V(.377,.288,.301),disp>j*.252?0x63CBA9:0xA491D5,FRotator(25.,.0,.0),9);
        }
    }
    if(coq){
        Rotulo(ii-LZ(1.936),TEXT("Complejo II"),Lila,-1,.757);
        Rotulo(i+LZ(.92),TEXT("Complejo I"),Azul,-1,.224);
        Rotulo(iii+LZ(.78),TEXT("Complejo III"),Agua,1,.235);
        Rotulo(referenciaQ,hayQ?TEXT("Coenzima Q10"):TEXT("Sin Q10 visible"),Dorado,1,.724);
    }else if(paso==166){
        Rotulo(i-LZ(2.66),TEXT("Entrada de electrones"),Azul,-1,.753);
        Rotulo(i+LZ(.675),TEXT("Complejo I"),Azul,-1,.213);
        Rotulo(referenciaQ,TEXT("Coenzima Q"),Dorado,1,.713);
        Rotulo(iii+LZ(.916),TEXT("Complejo III"),Agua,1,.241);
    }else{
        Rotulo(iii+LZ(.092),TEXT("Complejo III"),Agua,-1,.681);
        Rotulo(referenciaC,TEXT("Citocromo c"),Dorado,-1,.169);
        Rotulo(iv+LZ(.481),TEXT("Complejo IV"),Dorado,1,.297);
        Rotulo(referenciaGas,radioGas>.012?TEXT("O₂ hacia el centro"):TEXT("Entrada de oxígeno"),O2,1,.793);
    }
}

void FVisor::Lactato()
{
    const double u=M.Condicion==1?1.-U():U(),z=S(Z(),.682,.913);
    const double cambio=S(u,.311,.623);
    Cam.Definir(V(.0,0.,-.23),L(11.8,6.94,z),-74.-31.*z,13.-3.*z,0.);
    NombrePlano(TEXT("Piruvato y lactato"),TEXT("Intercambio en el citosol"),
        TEXT("Reacción reversible  ·  Se agrupan los átomos de cada extremo"));
    for(int j=0;j<2;++j){
        const double s=j*2.-1.;
        D.Bola(V(2.71*s,-1.17,.18),V(2.66,1.34,2.31),j?0x387689:0x5B71A4,FRotator(s*26.,5.,0.),18);
        for(int i=0;i<15;++i){
            const double a=i*Tau/15.;
            D.Bola(V(2.893*s+2.188*std::cos(a),-.67+.43*std::sin(2.88*i),2.15*std::sin(a)),
                V(.82,.76,.93),j?0x559A98:0x7194B6,FRotator(6.,0.,0.),10);
        }
    }
    const double alejar=1.-Ventana(u,.0,.306,.652,.991);
    const V centro(0.,1.142,-1.014-.656*alejar),nad(.0,1.075,1.225+.668*alejar);
    for(int j:{-1,0,1}){
        const V p=centro+V(1.021*j,.0,-.215*std::abs(j));
        Bola(p,.352,j==0?Dorado:0xE1A071,10);
        if(j)Linea(centro,p,.156,0xD99B6A);
    }
    const V ox=centro+V(-.28,.114,.868);
    Bola(ox,.302,Rosa);
    Linea(centro,ox,.122,0xDE8869);
    Linea(centro-LX(.17),ox-LX(.17),.067*(1.-cambio),Rosa);
    const V h=Mez(nad-LZ(.537),centro+V(.348,.427,.523),cambio);
    Bola(h,.177,Claro);
    D.Bola(nad-LX(.901),V(1.56,.48,.503),0x57B4A6,FRotator(.0,.0,.0),14);
    D.Bola(nad+LX(.718),V(.64,.52,.578),0x78C3B3,FRotator(.0,.0,.0),14);
    Rotulo(nad,cambio<.55?TEXT("NADH"):TEXT("NAD oxidado"),Agua,-1,.213);
    Rotulo(centro,cambio<.55?TEXT("Piruvato"):TEXT("Lactato"),Dorado,-1,.767);
    Rotulo(h,TEXT("Transferencia de hidruro"),Claro,1,.267);
    Rotulo(V(2.46,.03,-1.494),TEXT("Lactato deshidrogenasa"),Azul,1,.779);
}

struct FEstructuraReal
{
    const TCHAR* Id;
    const TCHAR* Nombre;
    const TCHAR* Muestra;
    const TCHAR* Prueba;
    const TCHAR* Pista;
    const TCHAR* Limite;
    double Alto;
    double AlturaSitio;
};
static const FEstructuraReal& Real(int id)
{
    static const FEstructuraReal m[]={
        {TEXT("10VS"),TEXT("Receptor nicotínico"),TEXT("Músculo humano en reposo"),
            TEXT("Criomicroscopía electrónica  ·  2,80 Å"),
            TEXT("Dos de las cinco subunidades son alfa. El poro queda rodeado por las cinco."),
            TEXT("La estructura es de reposo. El flujo iónico se ilustra en la vista de función."),193.,99.},
        {TEXT("1YTZ"),TEXT("Troponina esquelética"),TEXT("Variante aviar activada por calcio"),
            TEXT("Cristalografía de rayos X  ·  3,00 Å"),
            TEXT("Distinguí las partes C, I y T. La troponina C coordina iones de calcio."),
            TEXT("Se muestran cuatro iones en este complejo. No todos cumplen la misma función reguladora."),101.,48.},
        {TEXT("1SU4"),TEXT("Bomba SERCA1"),TEXT("Retículo de músculo de conejo"),
            TEXT("Cristalografía de rayos X  ·  2,40 Å"),
            TEXT("Buscá los dos iones de calcio enlazados en la región que atraviesa la membrana."),
            TEXT("La estructura fija un estado de la bomba. Las otras posiciones se recrean en el esquema."),161.,35.},
        {TEXT("1I0E"),TEXT("Creatina quinasa"),TEXT("Músculo humano  ·  Una cadena"),
            TEXT("Cristalografía de rayos X  ·  3,50 Å"),
            TEXT("Seguí una cadena plegada y buscá la hendidura entre sus dos dominios."),
            TEXT("La enzima muscular forma un dímero. Aquí se aisló la cadena A, sin sustratos."),82.,48.},
        {TEXT("2NZT"),TEXT("Hexoquinasa II"),TEXT("Humana  ·  Cadena A y ligandos"),
            TEXT("Cristalografía de rayos X  ·  2,45 Å"),
            TEXT("Los dos grupos de ligandos ocupan partes distintas de la cadena. Localizá el fosfato."),
            TEXT("La glucosa y la glucosa 6-fosfato aparecen juntas en un cristal. El movimiento del fosfato es una recreación."),103.,29.},
        {TEXT("5Z62"),TEXT("Complejo respiratorio IV"),TEXT("Citocromo c oxidasa humana"),
            TEXT("Criomicroscopía electrónica  ·  3,60 Å"),
            TEXT("Ubicá los centros de cobre y los hierros de los hemos. El centro final contiene hierro y cobre."),
            TEXT("La vista identifica grupos seleccionados. La reducción de oxígeno se ilustra por separado."),148.,46.},
        {TEXT("8GS8"),TEXT("Complejo respiratorio II"),TEXT("Succinato deshidrogenasa humana"),
            TEXT("Criomicroscopía electrónica  ·  2,86 Å"),
            TEXT("Seguí FAD y los tres centros de hierro y azufre hasta la ubiquinona de esta muestra."),
            TEXT("Aquí se resolvió una ubiquinona de cadena corta, Q1. La vista de función representa Q10."),154.,58.},
        {TEXT("1MBO"),TEXT("Mioglobina con oxígeno"),TEXT("Oximioglobina de cachalote"),
            TEXT("Cristalografía de rayos X  ·  1,60 Å"),
            TEXT("Ubicá el hierro del hemo y los dos oxígenos unidos entre sí. El más cercano está a 1,83 Å del hierro."),
            TEXT("La medición del panel es humana. Este modelo de comparación corresponde a otra especie."),57.,16.},
        {TEXT("7WSM"),TEXT("Transportador GLUT4"),TEXT("Humano con citocalasina B"),
            TEXT("Criomicroscopía electrónica  ·  3,25 Å  ·  EMD-32760"),
            TEXT("Dos regiones de la proteína rodean la cavidad. La superficie procede del mapa a nivel 0,50."),
            TEXT("La molécula en el sitio es un inhibidor. El paso de glucosa se recrea en la vista de función."),118.,42.}
    };
    return m[FMath::Clamp(id-101,0,8)];
}
void FVisor::Estructura()
{
    const int id=M.Modelo;
    const auto& info=Real(id);
    const bool sitio=M.Capa==2,trama=M.Capa==1;
    const bool ligandos=Partes.Contains(id+200);
    const double acercar=S(Z(),.889,1.);
    // La posición manual recorre las tres vistas. Cambiar la representación de
    // superficie a cadena conserva la posición de cámara a ambos lados del cambio.
    const double z=Primario()?.742*S(Z(),.917,.985):S(Z(),.921,.999);
    auto p=[&](int i){return Marca(id,i);};
    V centro=V::ZeroVector,objetivo=V::ZeroVector;
    double yaw=-100.,pitch=9.;
    if(id==101){centro=LZ(-17.);objetivo=p(4);yaw=-93.;pitch=Primario()?8.:L(8.,73.,S(Z(),.967,.999));}
    if(id==102){objetivo=Mez(p(5),p(6),.5);yaw=-120.;pitch=12.;}
    if(id==103){centro=LZ(-2.);objetivo=Mez(p(0),p(1),.5);yaw=-114.;pitch=-3.;}
    if(id==104){objetivo=Mez(p(0),p(2),.61);yaw=-73.;pitch=17.;}
    if(id==105){objetivo=Mez(p(0),p(1),.5);yaw=-56.;pitch=22.;}
    if(id==106){centro=LZ(3.);objetivo=Mez(p(0),p(2),.58);yaw=-127.;pitch=14.;}
    if(id==107){centro=LZ(-5.);objetivo=Mez(p(0),p(4),.487);yaw=-112.;pitch=3.;}
    if(id==108){objetivo=p(0);yaw=-44.;pitch=9.;}
    if(id==109){centro=LZ(6.);objetivo=p(2);yaw=-79.;pitch=18.;}
    const double h=LogL(info.Alto,info.AlturaSitio,z);
    const double orbita=Primario()?L(-21.,16.,acercar):0.;
    Cam.Definir(Mez(centro,objetivo,z),h,yaw+orbita,pitch,1.e-7);
    if(!trama&&!sitio)Activar(id);
    else if(trama||!ligandos)Activar(id+100);
    else Activar(id+100,true);
    if(ligandos)Activar(id+200);
    Nombre=info.Nombre;
    Detalle=FString(TEXT("PDB "))+info.Id+TEXT("  ·  ")+info.Muestra;
    Procedencia=FString(info.Prueba)+TEXT("  ·  ")+(sitio?TEXT("Detalle"):trama?TEXT("Traza de carbonos alfa"):
        id==109?TEXT("Mapa al nivel 0,50"):TEXT("Envolvente calculada"));
    auto rot=[&](int m,const TCHAR* s,uint32 c,int l,double a){Rotulo(p(m),s,c,l,a);};
    if(id==101){
        rot(0,TEXT("Cadena alfa A"),Agua,1,.33);
        rot(1,TEXT("Cadena alfa C"),Agua,-1,.29);
        rot(4,TEXT("Región del poro"),Dorado,1,.76);
        if(!sitio)rot(3,TEXT("Hacia el exterior"),Azul,-1,.15);
    }
    if(id==102){
        if(!sitio){
            rot(0,TEXT("Troponina C"),Agua,1,.21);
            rot(1,TEXT("Troponina I"),Azul,-1,.38);
            rot(2,TEXT("Troponina T"),Dorado,-1,.79);
        }
        if(trama||sitio){
            rot(5,TEXT("Calcio"),Ion,1,.74);
            if(sitio)rot(6,TEXT("Calcio"),Ion,-1,.25);
            for(int i=3;i<7;++i)Halo(p(i),1.93,Ion);
        }
    }
    if(id==103){
        if(!sitio){
            rot(3,TEXT("Lado del citosol"),Azul,-1,.21);
            rot(2,TEXT("Zona de membrana"),Dorado,1,.71);
        }
        if(trama||sitio){
            for(int i=0;i<2;++i)Halo(p(i),1.83,Ion);
            rot(0,TEXT("Primer calcio"),Ion,1,.26);rot(1,TEXT("Segundo calcio"),Ion,-1,.75);
        }
    }
    if(id==104){
        rot(0,TEXT("Región inicial"),Agua,-1,.26);
        rot(1,TEXT("Zona media"),Azul,1,.74);
        rot(2,TEXT("Región final"),Lila,1,.24);
    }
    if(id==105){
        rot(0,TEXT("Glucosa"),Dorado,1,.74);
        rot(1,TEXT("Glucosa 6-fosfato"),Agua,1,.22);
        if(!sitio){
            rot(2,TEXT("Glucosa"),Dorado,-1,.25);
            rot(3,TEXT("Glucosa 6-fosfato"),Agua,-1,.72);
        }
    }
    if(id==106){
        rot(0,TEXT("Centro de cobre A"),Azul,-1,.76);
        rot(1,TEXT("Hierro del hemo a"),Rosa,1,.25);
        rot(2,TEXT("Hierro del hemo a3"),Rosa,-1,.221);
        rot(3,TEXT("Cobre B"),Dorado,1,.75);
    }
    if(id==107){
        rot(0,TEXT("FAD"),Dorado,-1,.23);
        rot(2,TEXT("Centro hierro-azufre"),Rosa,1,.39);
        rot(4,TEXT("Ubiquinona Q1"),Agua,-1,.73);
        if(!sitio)rot(5,TEXT("Hemo"),Rosa,1,.79);
    }
    if(id==108){
        if(sitio||trama){
            rot(0,TEXT("Hierro"),Dorado,-1,.69);
            rot(2,TEXT("Oxígeno unido"),O2,1,.24);
            rot(5,TEXT("Grupo hemo"),Rosa,1,.72);
        }else{
            rot(4,TEXT("Cadena de mioglobina"),Agua,-1,.77);
            rot(0,TEXT("Posición del hemo"),Dorado,1,.29);
        }
    }
    if(id==109){
        if(!sitio){
            rot(3,TEXT("Primer dominio"),Agua,-1,.22);
            rot(4,TEXT("Segundo dominio"),Dorado,1,.78);
        }
        rot(2,TEXT("Citocalasina B"),Lila,1,.23);
    }
}

