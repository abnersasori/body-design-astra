// Geometría de transición en el espacio de cada muestra. Se proyecta con la cámara 3D.
void FVisor::Ruta3(V a,V b,V c,V d,double r,uint32 color,int n)
{
    if(r<.00001)return;
    TArray<V> pts;pts.Reserve(n+1);
    for(int i=0;i<=n;++i)pts.Add(Arco(a,b,c,d,double(i)/n));
    D.Tubo(pts,r,color,8);
}
void FVisor::Circulo(V p,V e1,V e2,double r,double grosor,uint32 c,double paso)
{
    if(grosor<.00001||r<.00001||paso<.0001)return;
    const int n=FMath::Max(5,int(48.*paso));TArray<V> pts;pts.Reserve(n+1);
    for(int i=0;i<=n;++i){
        const double a=Tau*paso*i/n;
        pts.Add(p+(e1*std::cos(a)+e2*std::sin(a))*r);
    }
    D.Tubo(pts,grosor,c,6);
}
void FVisor::Cinta(V p,double r,double z,double semi,uint32 c,int n,int filas,double corte)
{
    // Cilindro hueco, sección elíptica. Las normales siguen el pequeño relieve de la pared.
    auto& g=D.Piel[D.Capa];const int base=g.V.Num();
    auto pos=[=](double t,double a)->V{
        const double f=1.+.012*std::cos(14.*a+2.1*std::sin(4.*t))+.009*std::sin(25.*t+6.*a);
        return V(semi*t,r*f*std::cos(a),z*f*std::sin(a));
    };
    for(int i=0;i<=filas;++i){
        const double t=2.*i/filas-1.;
        for(int j=0;j<=n;++j){
            const double a=L(corte,Tau-corte,double(j)/n);
            const V da=pos(t,a+.001)-pos(t,a-.001);
            const V dt=pos(t+.001,a)-pos(t-.001,a);
            const V normal=(da^dt).GetSafeNormal(1.e-24);
            const double k=.85+.062*std::sin(5.*a+2.*t)+.045*std::cos(12.*a-t)+.07*std::cos(3.3*t+2.*a);
            g.Vertice(p+pos(t,a),normal,Tinta(c,k));
            if(i&&j){
                const int k0=base+(i-1)*(n+1)+j-1;
                g.Cara(k0,k0+1,k0+n+2);g.Cara(k0,k0+n+2,k0+n+1);
            }
        }
    }
}
void FVisor::Eritrocito(V p,double r,double sat,double angulo,double inclinacion)
{
    // Perfil bicóncavo de Evans y Fung en radio normalizado. El pigmento es una clave visual.
    auto& g=D.Piel[0];const int base=g.V.Num(),n=28,h=20;
    const auto q=FRotator(0.,angulo,inclinacion).Quaternion();
    const FLinearColor c=FMath::Lerp(AstraColor(0x82213C),AstraColor(0xE3332D),float(Lim(sat)));
    for(int i=0;i<=h;++i){
        const double a=PiA*(double(i)/h-.5),s=std::sin(a),d=std::cos(a),u=d*d;
        const double k=.207+2.003*u-1.123*u*u,z=.5*s*k,dz=.5*(d*k-2.*s*s*d*(2.003-2.246*u));
        const FColor tinta=(c*float(.68+.36*std::sqrt(u))).ToFColor(false);
        for(int j=0;j<n;++j){
            const double b=Tau*j/n,x=std::cos(b),y=std::sin(b);
            const V v(d*x,d*y,z),normal=V(dz*x,dz*y,s).GetSafeNormal();
            g.Vertice(p+q.RotateVector(v*r),q.RotateVector(normal),tinta);
            if(i){
                const int l=base+(i-1)*n+j,m0=base+(i-1)*n+(j+1)%n;
                g.Cara(l,m0,m0+n);g.Cara(l,m0+n,l+n);
            }
        }
    }
}
void FVisor::Mito(V p,double k,double fase)
{
    // Ventana longitudinal en una mitocondria. Las crestas son pliegues de la membrana interna.
    // Coeficientes y relieve ilustrativos. El balance de oxígeno se calcula en otra escala.
    auto pos=[&](double u,double a,double s)->V{
        const double t=std::sin(u),q=std::cos(u)*s*(1.+.054*std::sin(8.*t+fase)+.028*std::cos(5.*a-3.*t));
        return p+V(2.06*t,.737*q*std::cos(a),.766*q*std::sin(a)+.078*std::sin(3.*t+fase))*k;
    };
    auto& g=D.Piel[0];const int n=17,m=26;
    for(int lado=0;lado<2;++lado){
        const int base=g.V.Num();
        for(int i=0;i<=m;++i){
            const double u=PiA*(L(.006,.994,double(i)/m)-.5);
            const double b=.69+.19*std::cos(u*2.);
            for(int j=0;j<=n;++j){
                const double a=L(b,Tau-b,double(j)/n);
                const double s=lado?.836:1.;
                const V dp=pos(u+.001,a,s)-pos(u-.001,a,s),da=pos(u,a+.001,s)-pos(u,a-.001,s);
                g.Vertice(pos(u,a,s),((da^dp)*(lado?-1.:1.)).GetSafeNormal(1.e-25),
                    Tinta(lado?0xA75534:0xD48748,.88+.1*std::cos(11.*u+fase)));
                if(i&&j){
                    const int l=base+(i-1)*(n+1)+j-1;
                    if(lado){g.Cara(l,l+n+2,l+1);g.Cara(l,l+n+1,l+n+2);}
                    else{g.Cara(l,l+1,l+n+2);g.Cara(l,l+n+2,l+n+1);}
                }
            }
        }
        for(int signo:{-1,1}){
            TArray<V> v;
            for(int i=0;i<=m;++i){
                const double u=PiA*(L(.006,.994,double(i)/m)-.5);
                v.Add(pos(u,signo*(.69+.19*std::cos(2.*u)),lado?.84:1.));
            }
            D.Tubo(v,k*(lado?.046:.06),lado?0xFFD28A:0xEB9C62,6);
        }
    }
    for(int j=0;j<9;++j){
        const double t=-.83+j*.207;
        const double y=std::sqrt(1.-t*t);
        const double z=.078*std::sin(3.*t+fase);
        const double s=(j&1)?1.:-1.;
        const auto v=p+V(2.06*t,.257*y,z)*k;
        const double ff=.27+.08*std::sin(15.*t+fase);
        const auto p0=v+V(-.13,0.,s*.52*y)*k;
        const auto p1=v+V(-.05,-.04,-s*ff*y)*k;
        const auto p2=v+V(.092,0.,s*.51*y)*k;
        D.Tubo({p0,Mez(p0,p1,.35)+LX(.04*k),p1-LX(.06*k),p1-LZ(.08*s*y*k),p1+LX(.069*k),p2},.054*k,0xF3AB5F,6);
    }
}
void FVisor::Bicapa(V p,double largo,double r,int n)
{
    // Un tramo de membrana centrado en z. Se omiten lípidos en los huecos de las proteínas.
    if(largo<.35*r||r<=0.)return;
    const int m=FMath::Clamp(int(largo/(.495*r)),2,56);
    for(int j=0;j<n;++j)for(int i=0;i<m;++i){
        const double a=Azar(j*77+i*21);
        const V o=p+V(largo*((i+.5)/m-.5),(.5*(n-1)-j)*.48*r,(a-.5)*.086*r);
        for(int s:{1,-1}){
            const V q=o+V(.022*s,.027*a,.84*s)*r;
            Bola(q,.217*r,s>0?(a>.7?0x8CCBC1:0x77ABBD):(a>.42?0x758BBA:0x839EBE),6);
            for(int d:{1,-1}){
                const V centro=q+V(.091*d,.016,-.113*s)*r;
                const V e=centro+V(.074*(a-.5),-.08,-.4*s)*r;
                const V fin=o+V(.12*d+.03*(a-.5),-.012,.065*s)*r;
                D.Tubo({centro,e,fin},.064*r,d>0?0xD2A37D:0xBE8865,4);
            }
        }
    }
}
void FVisor::Fosforilo(V p,double k,double t)
{
    // Símbolo tridimensional de un grupo fosfato. Sin hidrógenos ni cargas parciales.
    if(k<=.0001)return;
    Bola(p,.32*k,Fos,9);
    for(int i=0;i<4;++i){
        const double a=2.*PiA*(i-1)/3.+t;
        const V r=i==0?V(0.,1.,0.):V(.94281*std::cos(a),-.33333,.94281*std::sin(a));
        Bola(p+r*(.323*k),.135*k,0xFFAA56,6);
    }
}
void FVisor::AnilloAzucar(V p,double k,double t,bool fosfato)
{
    // Anillo simplificado en perspectiva y grupo lateral. El detalle atómico usa 2NZT.
    auto at=[&](double a)->V{return p+V(std::cos(a),.23*std::cos(3.*a)+.17*std::sin(a+1.4*t),.89*std::sin(a))*k;};
    for(int j=0;j<6;++j){
        const double a=Tau*j/6.;
        Bola(at(a),.259*k,j==1?0xFC7358:0xEEB661,7);
        Linea(at(a),at(a+PiA/3.),.14*k,0xDC9B59,5);
    }
    const V c6=at(0.)+V(.669,-.052,-.284)*k;
    Linea(at(0.),c6,.132*k,0xFFBC6C,6);
    Bola(c6,.243*k,0xFFA96F);
    if(fosfato){
        const V f=c6+V(.773,.055,.264)*k;
        Linea(c6,f,.099*k,Dorado,6);Fosforilo(f,k,t);
    }
}
void FVisor::Nucleotido(V p,double k,double t,double ultimo)
{
    // p está en el fosfato beta. La escala relativa de los iconos es didáctica.
    const V eje=V(1.,.036*std::sin(t),0.);
    const V arriba=V(0.,.156*std::cos(t),1.);
    auto co=[&](double dx,double dz)->V{return p+(eje*dx+arriba*dz)*k;};
    Fosforilo(p,k,t+.25);
    Fosforilo(co(-.947,.18),k,t);
    Linea(p,co(-.947,.18),.106*k,0xF4CA69);
    if(ultimo>.0001){
        Linea(p,co(.947,.18),.106*k*ultimo,0xF4CA69);
        Fosforilo(co(.947,.18),k*ultimo,t+.5);
    }
    for(int j=0;j<5;++j){
        const double a=Tau*j/5.+.16;
        const V q=co(-1.974+.478*std::cos(a),.29+.478*std::sin(a));
        const V q1=co(-1.974+.478*std::cos(a+.4*PiA),.29+.478*std::sin(a+.4*PiA));
        Bola(q,.177*k,0x60C5AD,6);Linea(q,q1,.14*k,0x74C5AC,5);
    }
    Linea(co(-1.02,.18),co(-1.45,.33),.131*k,ADP);
    Linea(co(-2.32,.24),co(-2.96,.18),.131*k,ADP);
    D.Bola(co(-3.07,.28),V(.54,.258,.47)*k,0x76BCD9,FRotator(22.,0.,0.),9);
    D.Bola(co(-3.72,.11),V(.55,.261,.54)*k,0x529BCD,FRotator(12.,0.,0.),9);
}
