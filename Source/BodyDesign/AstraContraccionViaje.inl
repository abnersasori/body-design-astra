// El punto de partida y los dos vasos proceden de mallas. Lo que continúa bajo el punto
// es una jerarquía ilustrativa, anclada al mismo centro en cada cambio de escala.
void FVisor::Escoger()
{
    if(Z()<.286&&Datos){Plano=EPlano::Atlas;Atlas();return;}
    if(Z()<.474){Plano=EPlano::Haz;Fasciculos();return;}
    if(M.Estatica&&Datos){Plano=EPlano::Estructura;Estructura();return;}
    const int paso=P();
    if(Z()<.682||paso<=4||paso==172||paso==174||paso==175||paso==180){
        Plano=EPlano::Capilar;Micro();return;
    }
    if(paso<=8){Plano=EPlano::Azucar;Azucar();return;}
    if(paso<=148){Plano=EPlano::Placa;Sinapsis();return;}
    if(paso<=151||paso==161){Plano=EPlano::Triada;Triada();return;}
    if(paso==152||paso==162){Plano=EPlano::Regulacion;Regulacion();return;}
    if(EsLongitud(paso)||paso==179){Plano=EPlano::Sarco;Sarcomero();return;}
    if(EsCabeza(paso)){Plano=EPlano::Motor;Motor();return;}
    if(paso==167){Plano=EPlano::Lactato;Lactato();return;}
    if(paso==163||paso==164||(paso>=168&&paso<=171)){Plano=EPlano::Reserva;Reserva();return;}
    Plano=EPlano::Cadena;Cadena();
}

// El primer plano del fascículo y el fondo de la ventana comparten geometría.
// Una unidad en ese plano es un micrómetro, una unidad del atlas es un centímetro.
// Qatlas⁻¹ · Qatlas · Qhaz⁻¹ da la misma orientación en ambas cámaras al cruzar.
static const FQuat& GiroDelHaz()
{
    static const FQuat giro=FRotator(-10.,95.,75.).Quaternion()*FRotator(-10.,-75.,-15.).Quaternion().Inverse();
    return giro;
}
static V EnPantorrilla(V pivote,V micras)
{
    return pivote+GiroDelHaz().RotateVector(micras)*.0001;
}
struct FVasoDelHaz
{
    V A,B,C,D;
    explicit FVasoDelHaz(bool vena)
    {
        const double z=vena?273.:118.;
        A=V(-5210.,520.,z+105.);B=V(-2875.,44.,z+306.);
        C=V(-149.,161.,z-190.);D=V(4555.,655.,z+77.);
    }
    V En(double t)const{return Arco(A,B,C,D,t);}
};
static double RadioDeRama(double t)
{
    return L(.105,.0072,S(t,.018,.974));
}
static void RamaContinua(FVisor& visor,V a,V b,V c,V d,uint32 color)
{
    // Una única superficie con radio y normal continuos desde el tramo grande
    // hasta el vaso del fascículo. Los extremos comparten centro y tangente.
    auto& g=visor.D.Piel[0];
    const int base=g.V.Num(),n=18,filas=24;
    V ex=V::ForwardVector;
    for(int j=0;j<=filas;++j){
        const double t=double(j)/filas;
        const double t0=Lim(t-.002),t1=Lim(t+.002);
        const V centro=Arco(a,b,c,d,t);
        const V delta=Arco(a,b,c,d,t1)-Arco(a,b,c,d,t0);
        const V eje=delta.GetSafeNormal(1.e-24);
        ex=(ex-eje*(ex|eje)).GetSafeNormal(1.e-24);
        const V ey=eje^ex;
        const double r=RadioDeRama(t);
        const double pendiente=(RadioDeRama(t1)-RadioDeRama(t0))/std::sqrt(FMath::Max(1.e-20,delta.SizeSquared()));
        for(int i=0;i<n;++i){
            const double ang=Tau*i/n;
            const V radial=ex*std::cos(ang)+ey*std::sin(ang);
            const V normal=(radial-eje*pendiente).GetSafeNormal();
            g.Vertice(centro+radial*r,normal,Tinta(color,.984+.016*std::cos(3.*ang+5.*t)));
        }
        if(j>0)for(int i=0;i<n;++i){
            const int p=base+(j-1)*n+i,q=base+(j-1)*n+(i+1)%n;
            g.Cara(p,q,q+n);g.Cara(p,q+n,p+n);
        }
    }
}
static void TrazarFasciculos(FVisor& visor,double h,bool enCorte)
{
    const double escala=enCorte?.0001:1.;
    const auto transformar=[&](V p){return enCorte?EnPantorrilla(visor.Pivote,p):p;};
    const auto tramo=[&](V a,V b,double r,uint32 c,int n){
        visor.Linea(transformar(a),transformar(b),r*escala,c,n);
    };
    const auto rama=[&](V a,V b,V c,V d,double r,uint32 color,int n){
        visor.Ruta3(transformar(a),transformar(b),transformar(c),transformar(d),r*escala,color,n);
    };
    const double haz=707.;
    if(h<=900.)return;
    for(int j=-3;j<4;++j)for(int fila=0;fila<3;++fila){
        const double z=(2.*j-1.+(fila%2))*haz,y=-1.756*haz*fila;
        if(std::abs(z)>h*.75+haz)continue;
        const bool elegido=j==0&&fila==0;
        const double variacion=Azar(j+fila*23);
        const double alto=haz*(.94+.047*variacion);
        const uint32 color=elegido?0xD8805A:(variacion>.56?0x9C524D:0xA85B50);
        const V a=V(-3260.-variacion*890.,y,z),b=V(5010.+817.*variacion,y,z+119.);
        if(!elegido||h>2600.){
            tramo(a,b,alto,color,22);
            if(enCorte&&visor.Z()<.228)continue;
            for(int k=0;k<12;++k){
                const double t=k*Tau/12.;
                const V o(0.,(alto-10.)*std::cos(t),(alto-10.)*std::sin(t));
                const V d=Mez(a,b,.43)+o;
                rama(a+o,d+LZ(74.),d-LZ(103.),b+o,25.,variacion>.5?0xC7836B:0xB9735D,8);
            }
            for(int k=0;k<13;++k){
                const double phi=2.39996*k,r=alto*.215*std::sqrt(k);
                const V punto=a+V(-18.,std::cos(phi)*r,std::sin(phi)*r);
                tramo(punto,punto+LX(36.),alto*.107,0xCE8467,6);
            }
        }
    }
    for(int s:{1,-1}){
        const FVasoDelHaz vaso(s<0);
        rama(vaso.A,vaso.B,vaso.C,vaso.D,72.,s>0?Art:Ven,26);
        for(int j=0;j<3;++j){
            const double f=Frac(.73*visor.T()+j/3.);
            const V u=vaso.En(s<0?1.-f:f)+LY(58.);
            visor.Bola(transformar(u),57.*escala*Ver(f),s<0?Azul:Rosa,7);
        }
        for(int j=0;j<5;++j){
            const V v=vaso.En(.17+j*.15);
            const V fin=v+V(890.,-50.,-126.);
            rama(v,v+V(140.,-10.,-50.),fin-LX(265.),fin,23.,s>0?0xD65343:0x4A80B4,9);
        }
    }
    if(h>2800.&&(!enCorte||visor.Z()>.234)){
        visor.Rotulo(transformar(V(-1860.,521.,-513.)),TEXT("Fascículo"),Dorado,-1,.71);
        visor.Rotulo(transformar(FVasoDelHaz(true).En(.57)),TEXT("Vasos entre haces"),Azul,1,.23);
    }
}
void FVisor::Atlas()
{
    const double f=Z(),k0=S(f,.0,.14),k1=S(f,.128,.201),k2=S(f,.19,.286);
    const bool corte=f>=.162;
    V centro=Mez(V(0.,-1.,0.),V(7.6,-4.3,-49.),k0);
    centro=Mez(centro,V(6.7,-5.4,-43.7),k1);
    centro=Mez(centro,Pivote,k2);
    const double h=LogL(LogL(LogL(186.,44.,k0),20.,k1),1.45,k2);
    Cam.Definir(centro,h,110.-38.*k0+19.*k1+4.*k2,1.+6.*k0-5.*k1+8.*k2,10.,75.*S(f,.235,.286));
    const bool contexto=f<.135;
    if(contexto){Activar(1);Activar(2);}
    if(f<.21)Activar(3);
    if(!corte){Activar(4);Activar(5);Activar(6);}
    else{Activar(14);Activar(15);Activar(16);}
    if(f<.212)Activar(7);
    Activar(8);Activar(9);Activar(10);
    NombrePlano(contexto?TEXT("Pantorrilla izquierda"):corte?TEXT("Ventana detrás de la rodilla"):TEXT("Músculos de la pantorrilla"),
        corte?TEXT("Rama y retorno finos ilustrativos"):TEXT("Cara posterior de la pierna"),
        TEXT("BodyParts3D  ·  DBCLS  ·  CC BY 4.0  ·  Color y corte propios"));
    if(!corte){
        const V sitio=Marca(4,2)-LY(1.35);
        const double r=3.48+(1.-k0)*3.89;
        Circulo(sitio,LX(1.),LZ(1.),r,.006*h,Agua);
        Circulo(sitio,LX(1.),LZ(1.),r*(1.10+.15*Ond(.58*T())),.0023*h,Azul,.81);
        Bola(sitio,.0121*h,Agua);
        Rotulo(sitio,TEXT("Gastrocnemio medial"),Agua,1,.53);
        if(f>.068){
            Rotulo(V(9.05,-8.58,-47.8),TEXT("Cabeza lateral"),Dorado,-1,.31);
            Rotulo(V(9.73,-7.0,-69.2),TEXT("Tendón de Aquiles"),Claro,-1,.79);
        }
        return;
    }
    TrazarFasciculos(*this,14500.,true);
    const V art=Marca(4,0),ven=Marca(4,1);
    for(int lado:{-1,1}){
        const bool sale=lado>0;
        const auto c=sale?0x4A8FCF:0xD64032,claro=sale?0x96D2FD:0xFFAC84;
        const V a=sale?ven:art;
        const V b=a+V(-.31,-1.38,-1.36);
        const V d=Pivote+V(.155*lado,-.09,1.23);
        const V e=d+V(.34,.81,2.9);
        const FVasoDelHaz vaso(sale);
        const V fin=EnPantorrilla(Pivote,vaso.A);
        const V c1=d+(d-e)*.081,c2=fin+(fin-EnPantorrilla(Pivote,vaso.B))*.68;
        Ruta3(a,b,e,d,.105,c);
        RamaContinua(*this,d,c1,c2,fin,c);
        for(int i=0;i<5;++i){
            const double s=.18+.14*i;
            const V p0=Arco(a,b,e,d,s);
            const V p1=p0+V((.23+.06*i)*lado,-.16,-.51);
            const V p2=p0+V((.48+.17*i)*lado,.09,-1.37);
            const V p3=p0+V((.78+.22*i)*lado,.54,-2.29);
            Ruta3(p0,p1,p2,p3,.044,c,9);
            const V q=Arco(p0,p1,p2,p3,.51);
            Ruta3(q,q+V(.05*lado,-.08,-.33),p3+V(.43*lado,-.19,.3),p3+V(.82*lado,-.27,-.32),.024,c,6);
        }
        for(int i=0;i<6;++i){
            double u=Frac(T()*.169+i/6.);
            if(sale)u=1.-u;
            const double t=Lim((u-.842)/.158);
            const V q=u<.842?Arco(a,b,e,d,u/.842):Arco(d,c1,c2,fin,t);
            const double radio=.743*RadioDeRama(t);
            Bola(q-LY(.726*radio),radio,claro);
        }
        Rotulo(a-LY(.15),sale?TEXT("Vena poplítea"):TEXT("Arteria poplítea"),sale?Azul:Rosa,lado>0?-1:1,.24);
        if(sale&&f>=.194&&f<=.234)Rotulo(Arco(d,c1,c2,fin,.646),TEXT("Retorno local"),Azul,-1,.70);
    }
    // En el último plano la guía rodea la posición interior verificada por el rayo, sin
    // presentar las arteriolas ni los capilares como un seguimiento individual de la malla.
    const double entrar=S(f,.208,.286),radio=L(.78,1.45*.143,entrar);
    const V ojo=EnPantorrilla(Pivote,LY(L(2700.,516.,entrar)));
    Circulo(ojo,GiroDelHaz().GetAxisX(),GiroDelHaz().GetAxisZ(),radio,h*L(.004,.0028,entrar),Agua,L(1.,.8,entrar));
    const double phi=T()*.69;
    Circulo(ojo,V(std::cos(phi),0.,std::sin(phi)),V(-std::sin(phi),0.,std::cos(phi)),radio*1.18,.0028*h*(1.-entrar),Dorado,.285);
    if(f<=.234)Rotulo(Pivote,TEXT("Región elegida"),Agua,1,.72);
}
void FVisor::Fasciculos()
{
    const double f=Z(),paso=S(f,.286,.37),tej=S(f,.345,.452),cerca=S(f,.4,.474);
    const double h=LogL(LogL(14500.,3100.,paso),202.,tej);
    Cam.Definir(V(0.,0.,-8.*cerca),h,-75.+21.*paso-29.*tej,10.-5.*paso+3.*tej,.001,-15.*(1.-paso));
    NombrePlano(tej<.52?TEXT("Haces del gastrocnemio"):TEXT("Fibras de un fascículo"),
        TEXT("Reconstrucción local de la región elegida"),
        TEXT("Geometría ilustrativa  ·  No hay datos microscópicos registrados al atlas"));
    TrazarFasciculos(*this,h,false);
    if(h<4350.){
        // Mismo eje en el fascículo y en la célula. El último vértice del recorrido
        // coincide con la pareja capilar–fibra que se abrirá en el plano siguiente.
        const int filas=FMath::Clamp(int(h/60.),2,11);
        const double semi=FMath::Min(3620.,h*1.19);
        for(int j=-filas;j<=filas;++j)for(int col=-1;col<4;++col){
            const bool elegido=col==0&&j==0;
            if(elegido||((j==0||j==1)&&col<1))continue;
            const double r=21.+2.9*Azar(19*j+131*col);
            const V eje(0.,-col*48.,j*50.-25.-std::abs(col%2)*22.);
            const auto c=Azar(j-32*col)>.38?0xB6584A:0x8F463F;
            const V a=eje-LX(semi*(.48+.3*Azar(j*65+col))),b=eje+LX(semi);
            Linea(a,b,r,c,12);
            for(int i=0;i<4;++i){
                const double ang=i*1.37;
                const V o=V(-1.,std::cos(ang)*r*.98,std::sin(ang)*r*.98);
                Linea(a+o,b+o,.925,0xCF8570,5);
            }
            if(col==0&&h<900.&&std::abs(j)<5){
                const V ins=eje+V(0.,10.,25.);
                Ruta3(ins-LX(semi),ins-LX(.5*semi)+LZ(5.),ins+LX(.42*semi)-LZ(5.),ins+LX(semi),3.4,0xCB4538,10);
            }
        }
        Cinta(V(0.,0.,-25.),22.,23.,semi,0xD37A63,24,28);
        for(int j=0;j<22;++j){
            const double a=Tau*j/22.;
            const V izq(-semi,21.64*std::cos(a),-25.+22.70*std::sin(a));
            const V der=izq+LX(2.*semi);
            Ruta3(izq,izq+LX(.7*semi)+LZ(1.),der-LX(.6*semi)-LZ(1.),der,.401,0xE5A27D,8);
        }
        if(h<1720.){
            Lecho(h,0.);
            Rotulo(V(20.,0.,5.5),TEXT("Capilar elegido"),Rosa,1,.26);
            Rotulo(V(-26.,17.,-25.),TEXT("Una fibra muscular"),Dorado,-1,.70);
            if(h<530.)Rotulo(V(-21.,6.,1.2),TEXT("Espacio entre células"),Azul,-1,.33);
        }
        else Rotulo(V(0.,14.,-25.),TEXT("Fibra elegida"),Dorado,-1,.72);
    }
    const double r=h*.143;
    Circulo(V(0.,h>.001?FMath::Min(.081*h,516.):0.,-8.*cerca),LX(1.),LZ(1.),r,h*.0028,Agua,.8);
}
void FVisor::Lecho(double alto,double f)
{
    const double semi=FMath::Max(23.,alto*1.12),cap=5.3;
    const bool detalle=alto<125.;
    const double apertura=f*1.517;
    const V centro(0.,0.,cap);
    Cinta(centro,4.44,4.5,semi,0xA34045,26,42,apertura);
    if(f>.05){
        D.Capa=1;Cinta(centro,4.05,4.14,semi,0x975655,21,25);D.Capa=0;
        for(int lado:{-1,1}){
            const double y=4.44*std::cos(apertura),z=lado*4.49*std::sin(apertura);
            const V borde=centro+V(0.,y,z);
            Linea(borde-LX(semi),borde+LX(semi),.207,0xB87D72,8);
            Linea(borde-LX(semi)-LZ(lado*.234),borde+LX(semi)-LZ(lado*.234),.11,0xD28C80,6);
            const double ancho=12.4;
            for(int i=-int(semi/ancho);i<=int(semi/ancho);++i){
                const V p=borde+V((i+.32*lado)*ancho,.1,-lado*.11);
                D.Bola(p,V(1.83,.59,.345),0x855477,FRotator(-3.*lado,1.,0.),detalle?12:7);
                D.Bola(p+LY(.18),V(.91,.498,.262),0x6E446A,FRotator(-4.*lado,0.,0.),detalle?10:6);
                const V v=borde+LX((i-.1*lado)*ancho);
                Ruta3(v,v-LY(1.)+LZ(lado*.08),v-LY(1.79)+LX(.86),v-LY(2.25)-LZ(lado*.52),.095,0xD79688,5);
            }
        }
    }
    if(alto>250.)return;
    const int count=FMath::Max(3,int((2.*semi-7.5)/8.91));
    const double velocidad=EsFick(P())?M.Sangre.Sangre/250.:1.;
    const double ciclo=.315*T()*velocidad;
    const double ext=EsFick(P())?M.Sangre.Fraccion():P()==174?.19:.38;
    for(int i=0;i<count;++i){
        const double a=Frac((i+ciclo)/count);
        const double x=L(3.75-semi,semi-3.75,a);
        const double sat=.89*(1.-ext*Lim(.5+x/34.));
        const double p=Azar(i)*Tau+.34*T();
        const V q=centro+V(x,.135*std::sin(p),.205*std::cos(1.7*p));
        if(detalle)Eritrocito(q,3.58,sat,20.5*std::sin(p),47.+15.*std::cos(.91*p));
        else D.Bola(q,V(3.35,2.82,2.23),0xCC443F,FRotator(0.,0.,35.),9);
    }
}
void FVisor::Estria(V p,double r,double semi,int n)
{
    auto& g=D.Piel[0];const int base=g.V.Num();
    const double paso=2.2;
    const int filas=FMath::Clamp(int(semi/paso+.9),3,50);
    // Un periodo por sarcómero. En el zoom específico se ajustan las posiciones de los discos Z.
    const double x[7]={-1.10,-1.03,-.817,-.78,.78,.817,1.03};
    const uint32 color[7]={0x784343,0xCB8A73,0xD59073,0xA44B45,0x933C3D,0xD98B73,0xBB7867};
    for(int i=-filas;i<=filas;++i)for(int j=0;j<7;++j){
        const int fila=(i+filas)*7+j;
        for(int l=0;l<n;++l){
            const double a=l*Tau/n;
            const V v(0.,std::cos(a),std::sin(a));
            g.Vertice(p+LX(paso*i+x[j])+v*r,v,Tinta(color[j],.955+.072*std::sin(2.5*i+l)));
            if(fila){
                const int u=base+(fila-1)*n+l,b=base+(fila-1)*n+(l+1)%n;
                g.Cara(u,b,b+n);g.Cara(u,b+n,u+n);
            }
        }
    }
}


void FVisor::Micro()
{
    const double f=Z(),cerca=S(f,.474,.624),paso=S(f,.599,.786),fino=S(f,.748,.956);
    const double h=LogL(LogL(LogL(202.,32.,cerca),18.1,paso),13.6,fino);
    const double sem=FMath::Max(23.,h*1.12);
    const double zoom=S(f,.477,.577);
    const double x=2.6*std::sin(.39*T())*cerca*(1.-paso);
    const V centro(x,0.,L(-8.,-.84,cerca)+.62*paso);
    Cam.Definir(centro,h,-83.-19.*cerca+21.*paso,8.-1.3*cerca+4.7*paso,.001);
    NombrePlano(TEXT("Capilar junto a la fibra"),TEXT("Las moléculas de O₂ están ampliadas"),
        TEXT("Corte didáctico  ·  Perfil eritrocitario adaptado de Evans y Fung, 1972"));
    if(h>84.){
        for(int i:{-1,1})for(int k=0;k<3;++k){
            const V eje(0.,-k*48.,i*51.-24.-(k%2)*22.);
            if(i>0&&k<1)continue;
            Linea(eje-LX(sem),eje+LX(sem),22.6,0x854D46,22);
        }
    }
    Lecho(h,zoom);
    const V eje(0.,0.,-25.);
    Cinta(eje,22.,23.,sem,0xB66457,29,42,1.57*zoom);
    if(zoom>.09){
        const V borde=eje+V(0.,22.*std::cos(1.57*zoom),23.*std::sin(1.57*zoom));
        Linea(borde-LX(sem),borde+LX(sem),.22,0xE3A788,9);
        Linea(borde-LX(sem)-LZ(.269),borde+LX(sem)-LZ(.269),.102,0xA46654,7);
        for(int j=0;j<7;++j){
            const V v=borde+LX((j-3)*5.7);
            Ruta3(v,v+V(.34,-1.1,.21),v+V(-.99,-2.4,-.35),v+V(-.8,-3.9,-.22),.082,0xE8BF90,7);
        }
    }
    if(zoom>.22){
        const int n=h>48.?13:8;
        const double semEstria=FMath::Min(sem,44.);
        for(int j=0;j<n;++j){
            const V i(0.,1.35*std::cos(j*.46),-5.78-j*1.826);
            Estria(i,.857,semEstria,h<36.?9:6);
            if(j<6)Estria(i+V(0.,-1.87,.86),.892,semEstria,6);
        }
        for(int i=-3;i<=3;++i){
            const V p(5.3*i+.46,-.75,-3.83+.13*std::sin(3.*i));
            Mito(p,1.04+.17*Azar(i),2.*i);
        }
        // Núcleo periférico bajo el sarcolema, separado de los núcleos del endotelio.
        if(h>33.){
            D.Bola(V(-21.,.63,-4.39),V(6.2,2.3,1.16),0x835D80,FRotator(-4.,-7.,0.),20);
            D.Bola(V(-20.5,2.1,-4.26),V(1.12,.85,.61),0xA28195,FRotator::ZeroRotator,11);
        }
    }
    const bool comparar=P()==3;
    const double grad=comparar?M.A-M.B:(P()==174?.21:EsFick(P())?M.Sangre.Fraccion():.5);
    const int num=h>54.?16:34;
    const double alcance=FMath::Min(h*.843,31.);
    for(int i=0;i<num;++i){
        // Direcciones opuestas incluso con gradiente. Las trayectorias son símbolos sin
        // escala temporal. El sesgo depende del signo y nunca cambia de dirección la sangre.
        const double signo=(double(i)+.5)/num < (.50+.433*grad)?1.:-1.;
        const double q=Frac(T()*(.128+.094*Azar(i+41))+.69*Azar(i*71)+i*.31);
        const double a=(signo>0.)?q:1.-q;
        const double z=L(2.37,-3.57,a)+.209*std::sin(16.5*a+8.*i)+.21*std::cos(30.*a-i);
        const double cx=alcance*(2.*Azar(17*i-4)-1.)+.32*std::sin(16.*q+18.*i)+.248*std::cos(30.*q+2.*i);
        const double cy=1.46+.86*std::sin(T()*.925+7.*i)+.28*std::cos(a*17.-i);
        Gas(V(cx,cy,z),(.137+.072*Azar(i-36))*Ver(q),i+.342*T()+4.*std::sin(q));
    }
    if(f>.57&&std::abs(grad)>.000001){
        const double mov=Frac(.165*T()+.02);
        const double q=grad>=0.?mov:1.-mov;
        const V p0=Arco(V(-2.,1.43,2.25),V(2.,1.58,1.6),V(-2.3,1.26,-2.2),V(.75,.3,-3.3),q);
        const V o=p0+V(.232*std::sin(29.*q),.2*std::sin(32.*q),.13*std::cos(19.*q));
        Gas(o,.206*Ver(mov),2.01*T());
        if(Ver(mov)>.38)Circulo(o+LY(.11),LX(1.),LZ(1.),.584,.024,Azul,.78);
        if(f>.70&&Ver(mov)>.49)Rotulo(o,TEXT("O₂ disuelto"),O2,-1,.36);
    }
    if(h>90.){
        Rotulo(V(0.,0.,5.3),TEXT("Capilar"),Rosa,-1,.30);
        Rotulo(V(-16.,2.,-16.),TEXT("Fibra muscular"),Dorado,1,.77);
        return;
    }
    // Se etiqueta el centro material del eritrocito que permanece cerca del campo.
    const int count=FMath::Max(3,int((2.*sem-7.5)/8.91));
    const double v=EsFick(P())?M.Sangre.Sangre/250.:1.;
    const double k=.315*T()*v;
    const double sx=(2.*sem-7.5)/count;
    const double objetivo=-FMath::Min(h*.33,9.15);
    const double xx=sx*(std::round(objetivo/sx+.5*count-k)+k-.5*count);
    if(f<.736)Rotulo(V(xx,2.,5.32),TEXT("Glóbulo rojo"),Rosa,-1,.19);
    Rotulo(V(.31*h,.15,.82),TEXT("Endotelio"),Lila,1,.26);
    if(f<.70)Rotulo(V(-.26*h,.7,-.62),TEXT("Intersticio"),O2,-1,.65);
    Rotulo(V(.22*h,.01,-2.12),TEXT("Sarcolema"),Dorado,1,.73);
    if(f>.632)Rotulo(V(-4.83,.126,-3.8),TEXT("Mitocondria"),Dorado,-1,.81);
}
void FVisor::Azucar()
{
    const double z=S(Z(),.682,.884),u=U();
    if(P()==5){
        const double apertura=Ventana(u,.2,.58,.78,1.);
        const double romper=S(u,.39,.619),separar=S(u,.496,.87);
        const double soltado=S(u,.662,.967);
        Cam.Definir(V(-.24,0.,.11),L(10.,6.41,z),-65.-39.*z,11.+8.*z,0.);
        NombrePlano(TEXT("Un fosfato cambia de lugar"),TEXT("Hidrólisis de ATP"),
            TEXT("Mecanismo esquemático  ·  Forma, distancias y tiempos ilustrativos"));
        for(int lado:{-1,1}){
            const double alc=1.32+.49*apertura;
            const V p(lado*alc,-1.31,-.56);
            for(int j=0;j<11;++j){
                const double a=j*Tau/11.+.117;
                const V q=p+V(lado*.913*std::cos(a),.44*std::cos(2.*a),1.68*std::sin(a));
                D.Bola(q,V(.65+Azar(9*j)*.394,.806,.819),j%3==0?0x536AA3:0x537D9D,FRotator(33.*lado,18.,0.),12);
            }
            D.Bola(p,V(1.4,1.22,2.),0x456285,FRotator(lado*22.,0.,0.),16);
        }
        const V adp(.1-.83*soltado,.85+.44*soltado,.04+.19*soltado);
        const V f0(.1+.947,.85,.04+.18);
        const V fos=Arco(f0,V(1.5,1.22,.32),V(2.92,1.04,1.68),separar);
        Nucleotido(adp,1.,0.,0.);
        Fosforilo(fos,1.,.53+u);
        Linea(adp,fos,.106*(1.-romper),Dorado);
        if(u<.57){
            const V agua=Arco(V(.5,1.41,3.28),V(1.32,1.12,1.62),f0,S(u,0.,.56));
            const double k=1.-S(u,.372,.57);
            Bola(agua,.239*k,0x7CD5EB);
            Bola(agua+V(-.212,.04,.152)*k,.129*k,Claro);Bola(agua+V(.21,.05,.153)*k,.129*k,Claro);
            if(k>.43)Rotulo(agua,TEXT("Agua"),Azul,1,.16);
        }
        Rotulo(adp-LX(2.02),u<.5?TEXT("ATP"):TEXT("ADP"),Agua,-1,.26);
        Rotulo(fos,u<.5?TEXT("Fosfato terminal"):TEXT("Fosfato libre"),Dorado,1,.66);
        Rotulo(V(-1.61,-.01,-1.86),TEXT("Proteína que usa ATP"),Azul,-1,.81);
        return;
    }
    if(P()==6){
        Cam.Definir(V(.54,0.,-.4),L(14.3,9.,z),-108.+23.*z,14.-7.*z,0.);
        NombrePlano(TEXT("Combustibles durante el ejercicio"),TEXT("Rutas abreviadas"),
            TEXT("Romijn y cols.  ·  1993  ·  El brillo identifica la ruta elegida"));
        const V c(3.1,0.,-.77);
        Mito(c,2.,1.1);
        for(int i=0;i<2;++i){
            const bool az=i==0;
            const V entrada(-6.,.0,az?2.59:-2.64);
            const V medio(az?-2.34:-2.21,.04,az?1.71:-1.95);
            const V destino=c+V(-2.62,.7,az?.63:-.68);
            const uint32 col=az?Dorado:Azul;
            Ruta3(entrada,Mez(entrada,medio,.65),medio,destino,.052,az?0xB48457:0x587F9B);
            for(int j=0;j<4;++j){
                const double f=Frac(.11*T()+.25*j);
                const V p=Arco(entrada,Mez(entrada,medio,.65),medio,destino,f);
                Bola(p+LY(.15),.156*Ver(f),col);
                if((M.Condicion==1)||(M.Condicion==2&&az)||(M.Condicion==0&&!az))Halo(p,.243*Ver(f),col);
            }
            if(az)AnilloAzucar(entrada,.67,.49*T());
            else{
                V anterior=entrada+V(.45,0.,-.29);
                for(int j=0;j<10;++j){
                    const V v=entrada+V(.45-.298*j,.17*std::sin(1.5*j),-.29+.24*(j%2)+.087*j);
                    Bola(v,.177,Azul,7);
                    if(j)Linea(anterior,v,.102,Azul,5);
                    anterior=v;
                }
                Bola(entrada+V(.706,0.,-.08),.182,0xE88774);
                Bola(entrada+V(.558,0.,-.623),.182,0xE88774);
            }
            Rotulo(entrada,az?TEXT("Glucosa"):TEXT("Ácido graso"),col,-1,az?.24:.74);
        }
        const V atp(4.81,1.19,2.11);
        Nucleotido(atp,.648,.34,1.);
        Rotulo(atp,TEXT("Reposición de ATP"),Agua,1,.23);
        Rotulo(c+LY(.48),TEXT("Mitocondria"),Dorado,1,.78);
        return;
    }
    if(P()==7){
        const double entrega=S(u,.033,.32),fusion=S(u,.27,.451);
        const double tomar=S(u,.345,.54),drift=S(u,.53,.75);
        Cam.Definir(V(-.35,0.,L(-.83,0.,z)),L(13.41,7.51,z),-70.-38.*z,11.+7.*z,0.);
        NombrePlano(TEXT("Entrada por GLUT4"),TEXT("Acceso alternante a la glucosa"),
            TEXT("Tráfico y paso ilustrativos  ·  Más adelante, GLUT4 humano inmovilizado"));
        for(int s:{-1,1})Bicapa(V(s*5.92,0.,0.),8.45,.91,2);
        const V v=Arco(V(-2.13,0.,-4.98),V(-.11,0.,-2.86),V(0.,0.,-.46),entrega);
        if(fusion<.98){
            const double radio=1.96*(1.-fusion*.58);
            D.Capa=1;Bola(v,radio,0x6682B6,18);D.Capa=0;
            Circulo(v,LX(1.),LZ(1.),radio,.094*(1.-fusion),0x8FAECA);
            for(int i=0;i<26;++i){
                const double a=Tau*i/26.;
                Bola(v+V(std::cos(a),0.,std::sin(a))*radio,.161*(1.-fusion),0x7CB3BD,6);
            }
            if(fusion<.4)Rotulo(v-LX(radio*.96),TEXT("Vesícula"),Azul,-1,.76);
        }
        if(fusion<.95)Bicapa(V(0.,0.,0.),3.4*(1.-fusion),.91,2);
        const V base=v+LZ(L(1.26,.46,fusion));
        const double exterior=Ventana(u,.255,.374,.46,.563);
        const double interior=S(u,.532,.616)*(1.-S(u,.8,.94));
        for(int lado:{-1,1})for(int k=0;k<6;++k){
            const double a=PiA*(.21+.59*k/5.);
            const V m=base+V(lado*(1.11+.45*std::cos(a)),-.96+.37*k,.0);
            const V arriba=m+V(lado*(-.512+.788*exterior),.179,1.61);
            const V abajo=m+V(lado*(-.51+.695*interior),-.06,-1.61);
            const auto tono=lado>0?(k%2==0?0x359284:0x73CAB7):(k%2?0x597BAB:0x7599C4);
            Ruta3(arriba,m+V(.25*lado,.08,.407),m+V(.23*lado,.08,-.336),abajo,.253,tono,7);
            if(k%2==0){
                const V q=arriba+V(-.042*lado,.34,.0);
                Ruta3(arriba,arriba+LZ(.51),q+LZ(.46),q,.166,tono,6);
            }
        }
        const V gluc=Arco(V(-1.5,1.66,4.59),V(.36,1.12,1.99),V(0.,1.12,0.),tomar)+V(.745,.13,-3.421)*drift;
        AnilloAzucar(gluc,.452,u);
        Rotulo(gluc,TEXT("Glucosa libre"),Dorado,1,drift>.61?.79:.21);
        Rotulo(base+V(-1.15,.64,.62),TEXT("GLUT4"),Agua,-1,.28);
        if(fusion>.07)Rotulo(V(3.24,.25,.0),TEXT("Membrana muscular"),Azul,1,.62);
        return;
    }
    // Hexoquinasa. Un único símbolo de fosfato recorre el arco hasta el C6 del anillo.
    Cam.Definir(V(.18,.23,.26),L(11.9,7.05,z),-111.+33.*z,14.-7.*z,0.);
    NombrePlano(TEXT("Primer gasto de ATP"),TEXT("La hexoquinasa fosforila la glucosa"),
        TEXT("Transferencia ilustrativa  ·  Dos ligandos resueltos en el PDB 2NZT"));
    const double cerrada=Ventana(u,.08,.33,.652,.934),romper=S(u,.342,.452),nuevo=S(u,.541,.638),mover=S(u,.382,.58);
    const double seVa=S(u,.641,.92);
    for(int j=0;j<2;++j){
        const double lado=j*2.-1.;
        const V base(lado*(2.2-.55*cerrada),-.9,-.41);
        D.Bola(base,V(1.98,1.04,2.42),j?0x3B8C86:0x47718D,FRotator(lado*17.,-.8,0.),19);
        for(int i=0;i<13;++i){
            const double t=Tau*i/13.;
            const V h=base+V(1.59*std::sin(t),.28+.37*std::sin(2.1*t),2.1*std::cos(t));
            D.Bola(h,V(.843,.674,.74),j?0x6DB5AE:0x6287A2,FRotator(t,12.,22.),12);
        }
    }
    const double kg=.68,ka=.647;
    const V g(-.91+.38*seVa,1.,-1.13-1.03*seVa),a(-.22-.74*seVa,1.,1.37+.68*seVa);
    const V o=a+V(.947,0.,.18)*ka,c6=g+V(1.669,.024,-.284)*kg,d=c6+V(.756,.0,.336)*kg;
    const V f=Arco(o,V(1.2,1.22,.15),d,mover);
    AnilloAzucar(g,kg,0.);
    Nucleotido(a,ka,0.,0.);
    Linea(a,f,.091*(1.-romper),Dorado);
    Fosforilo(f,ka,.25);
    Linea(c6,f,.088*nuevo,Dorado);
    Rotulo(g,nuevo>.5?TEXT("Glucosa 6-fosfato"):TEXT("Glucosa"),Dorado,-1,.79);
    Rotulo(a-LX(.91),romper>.5?TEXT("ADP"):TEXT("ATP"),Agua,-1,.19);
    Rotulo(f,TEXT("Grupo fosfato"),Dorado,1,.25);
    Rotulo(V(2.29,.15,-1.75),TEXT("Hexoquinasa"),Azul,1,.74);
}
