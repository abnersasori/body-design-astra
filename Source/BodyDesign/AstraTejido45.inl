// Aproximación reversible de la retracción. No calcula fuerzas quirúrgicas.
// Se conserva la posición de cada lobulillo en reposo al mover el material.
struct FCubierta45 {
    enum{N=49};
    double Banda[2][N]{};
    double Valor(int lado,double f)const{
        double u=A45::Sat(f)*(N-1);
        int k=FMath::Min(N-2,int(u));
        return FMath::Lerp(Banda[lado][k],Banda[lado][k+1],u-k);
    }
};
struct FSeparacion45 {
    using V=FVector;
    FCubierta45 Inicial,Actual,Pedido,Velocidad;
    TArray<FCubierta45> Estados;
    double Comienza=0.,Origen=0.,Punto=.5,X=0.,U=.5;
    int Lado=0;
    bool Demo=false;
    V Punta=V::ZeroVector,Apoyo=V::ZeroVector;
    void Guardar(){
        if(Estados.Num()>=16)Estados.RemoveAt(0);
        Estados.Add(Pedido);
    }
    void Deseo(double fr,double dis,int lado,double radio=.138){
        using namespace A45;
        for(int k=0;k<FCubierta45::N;++k){
            double t=double(k)/(FCubierta45::N-1);
            double d=Camp((t-fr)/radio)*Rampa(.0,.15,t)*Rampa(1.,.85,t);
            for(int j=0;j<2;++j){
                double demanda=(j==lado?1.:.48)*d*Sat(dis);
                Pedido.Banda[j][k]=FMath::Max(Pedido.Banda[j][k],demanda);
            }
        }
    }
    void Ampliar(double t){
        using namespace A45;
        double avance=Rampa(.11,2.72,t);
        U=.28+.41*avance;Lado=t<2.86?0:1;
        if(t>=2.86)U=.69-.41*Rampa(2.86,5.45,t);
        double peso=Rampa(.0,.52,t)*(1.-.06*Onda(8.*t));
        X=(Lado?1.:-1.)*peso;
        Deseo(U,peso,Lado,.12);
        if(t>5.70)Demo=false;
    }
    void Tick(FAstraCampo45& c,double dt){
        using namespace A45;
        if(Demo&&c.Vista!=C::Coleccion&&!c.Fuente&&!c.Lupa&&c.Campo)Ampliar(c.Tiempo-Comienza);
        const int pasos=FMath::Clamp(FMath::CeilToInt32(dt*100.),1,24);
        const double h=dt/pasos;
        for(int v=0;v<pasos;v++){
            for(int i=0;i<2;i++){
                auto& w=Velocidad.Banda[i];auto& x=Actual.Banda[i];
                for(int j=1;j<FCubierta45::N-1;j++)
                    w[j]+=h*(530.*(Pedido.Banda[i][j]-x[j])+590.*(x[j-1]+x[j+1]-2.*x[j])-39.*w[j]);
                for(int j=1;j<FCubierta45::N-1;j++)x[j]=Sat(x[j]+h*w[j]);
            }
        }
        double prom=0.;double mejor=0.;int mejorPos=24;
        for(int i=0;i<FCubierta45::N;++i){
            const double x=Actual.Banda[0][i]+Actual.Banda[1][i];
            prom+=x/(2.*int(FCubierta45::N));
            const double f=x*(1.-.22*FMath::Abs(i-24)/24.);
            if(f>mejor){mejor=f;mejorPos=i;}
        }
        c.Avance=prom;c.Abertura=prom;c.Hallado=mejor>.63?mejorPos:-1;c.Historia=Estados.Num();c.Animando=Demo;
    }
};
namespace A45 {
struct Paso45 {
    bool pared;
    double seg;
    V n,x,c;
    Superficie45 Limite;
    explicit Paso45(bool reverso,double tiempo):pared(reverso),seg(tiempo){
        n=pared?V(0.,-1.,0.):Unit(V(.38,.925,0.));
        x=pared?V(1.,0.,0.):Unit(n^V::UpVector);
        c=Centro(.5);
    }
    V Centro(double f)const{
        if(pared)return AstraParedVascular::Arteria(1,40.36+10.58*f)-V(.162,0.,0.);
        return AstraInjerto::PuntoDA(seg,10.64-8.25*f,0.);
    }
    double Profundidad(V p)const{return (p-c)|n;}
    double Coordenada(V p)const{return (p-c)|x;}
    double Nivel(V q,double dx,double base)const{
        if(pared)return Profundidad(AstraParedVascular::SobrePared(1,FMath::Max(.018,q.X),q.Z));
        const double tx=Coordenada(q);
        double h=Limite.Altura(tx,q.Z-c.Z,base-1.8);
        return FMath::Clamp(h,base-.35-1.05*FMath::Abs(dx),base+.22+.80*FMath::Abs(dx));
    }
};
static void Capilares(M& g,int b,int nx,int ny,int signo,int seed,V normal,int cantidad){
    for(int i=0;i<cantidad;++i){
        double r=double(i*73+217*seed);
        const double u=.49+.34*Onda(r*1.8),f=.5+.395*Cos(r*1.554);
        const double k=(i%2?1.:-1.);
        const double ancho=.18+.105*Onda(6.9*r);
        const double largo=.075+.037*Cos(3.36*r);
        const double grosor=(i%6==0?.011:.006)*(.98+.29*Cos(7.3*r));
        const bool vena=(i%5)==2;
        const auto pos=[&](double s,bool rama,bool mapa){
            const double t=rama?.42+.59*s:s;
            const double d=(u<.5?ancho:-ancho);
            double eje=u+d*t+.014*Onda(t*9.3+r)+.0035*Onda(24.*t+.76*r);
            double v=f+k*(largo*t+.0054*Onda(r+12.*t))+.0018*Onda(31.*t+4.39*r);
            if(rama){eje-=1.25*d*s;v+=.041*s*signo;}
            return PuntoPano(g,b,nx,ny,eje,v,mapa)+normal*.0031;
        };
        for(int j=0;j<(i%3==1?1:2);j++){
            const auto material=Mat(vena?143:144,.91,.32+.13*Onda(r));
            Filamento(g,j?15:26,5,[&](double s){
                const double rad=grosor*(j?.61:1.)*Rampa(1.,.45,s)*(j?1.:.50+.5*Rampa(0.,.13,s));
                return Trama45(pos(s,j!=0,false),pos(s,j!=0,true),rad,material);
            });
        }
    }
}
static void MicroFibras(M& g,int b,int nx,int ny,int lado,V normal,int cantidad){
    for(int i=0;i<cantidad;i++){
        const double u=.138+.26*(.5+.5*Cos(i*19.35+lado)),f=.062+.81*(i+.3)/cantidad;
        const double a=.17+.16*Cos(4.41*i),ll=.093+.051*Onda(3.49*i);
        auto pos=[&](double t,bool uv){
            return PuntoPano(g,b,nx,ny,u+.26*t+a*t+.019*Onda(9.*t+i),f+ll*t+.0033*Onda(11.*t+9.*i),uv)+normal*.0019;
        };
        Filamento(g,21,4,[&](double t){
            return Trama45(pos(t,false),pos(t,true),(.0049+.0029*Cos(i*4.33))*Rampa(0.,.14,t)*Rampa(1.,.86,t),Mat(151,.83,.42));
        });
    }
}
// Sección superficial que repliega dos márgenes sobre el propio lecho del vaso.
static void Cubrir(C& v,M& g,Paso45& plano,bool amplia,bool unido){
    if(!v.Separador.IsValid())return;
    auto& simul=*v.Separador;
    const bool pared=plano.pared;
    int nx=amplia?32:61,ny=amplia?80:156;
    const double peso=v.Perfil==0?.63:v.Perfil==2?1.37:1.;
    const double anchoExtra=pared?.777:.573;
    const V normal=plano.n,eje=plano.x;
    v.EjeLibre=eje;v.EjeTejido=V::UpVector;v.Normal=normal;
    const double alfa=peso*(pared?.272:.267);
    for(int k=0;k<2;k++){
        int signo=k?1:-1;
        struct Tramo{V centro;double ancho,abre,base,tope,borde,mitad,fibra;};
        TArray<Tramo> trayecto;trayecto.Reserve(ny+1);
        for(int j=0;j<=ny;j++){
            double f=double(j)/ny;
            V a=plano.Centro(f);
            const double base=plano.Profundidad(a);
            double z=a.Z,desplaza=unido?(.87+.104*Cos(21.*f))*Rampa(.007,.157,f)*Rampa(.997,.844,f):simul.Actual.Valor(k,f);
            double borde=Rampa(.001,.113,f)*Rampa(1.,.88,f);
            double mitad=.046*Onda(1.87*z)+.019*Onda(4.35*z)+.011*Cos(6.49*z)+.053*Cos(1.17*z);
            const double banda=pared?2.74+.39*Onda(z*.886+signo*2.1)+.18*Cos(3.55*z):1.30+.22*Onda(z*1.63+signo*2.07)+.105*Onda(z*3.22+signo*2.)+.37*Rampa(.52,.79,f);
            const double grosor=anchoExtra*desplaza*(.93+.054*Onda(z*2.17+1.7*signo)+.037*Onda(z*4.1+signo)+.012*Onda(z*8.9+signo))
                +.049*Onda(z*2.18+signo)*Rampa(.11,.45,desplaza);
            const double vaina=pared?.61:.32;
            trayecto.Add({a,banda,grosor,base,alfa*(.99+.33*Onda(z*3.28+signo)+.144*Cos(z*8.52)),borde,mitad,vaina});
        }
        int b=Lamina(g,nx,ny,[&](double u,double f)->Nodo45{
            const auto& r=trayecto[FMath::RoundToInt32(f*ny)];
            double borde=Rampa(.0,.092,u),v0=Rampa(.09,1.,u);
            const double curva=Rampa(0.,.153,u);
            const double distancia=signo*(-.018+(u-.047)*r.ancho);
            const double local=r.mitad+distancia;
            const double margen=r.abre*(1.-Rampa(.12,1.,u));
            const double x=local+signo*margen;
            double y=r.centro.Z;
            V p=r.centro+eje*x;
            double h=plano.Nivel(p,x,r.base);
            const double centro=r.base+(pared?.191:.152);
            const double vaina=Rampa(r.fibra+.14,r.fibra-.06,FMath::Abs(x));
            double relieveVaina=FMath::Max(h,centro-.43*FMath::Abs(x)-.48*Cua(x));
            double suelo=FMath::Lerp(h,relieveVaina,vaina);
            double bordeExt=Rampa(1.,.64,u)*r.borde;
            double lobos=.025*Onda(14.5*local+5.21*y)+.013*Onda(-7.2*local+18.51*y)+.017*Cos(19.18*local-11.4*y)+.009*Onda(37.4*local+16.8*y);
            double bultos=.104*Onda(local*4.87+y*3.2)*Cos(y*5.89-local*.34)+.074*Cos(local*8.4-y*1.98);
            const double cresta=.044*Onda(2.83*local+3.7*y)+.082*Camp(4.75*(u-.21))+.062*Cos(u*12.17+.23*y);
            double altura=(r.tope+lobos+bultos+cresta+.084*Onda(2.2*local+.59*y))*(1.-.43*v0);
            altura=FMath::Max(.073,altura);
            double pliegue=.096*Rampa(.24,.69,r.abre)*Camp(12.*(u-.16));
            const double esp=bordeExt*(altura+pliegue+.048);
            const double extremo=(1.-bordeExt)*(pared?.112:.257);
            double d=suelo+esp*(.31+.69*curva)-extremo-(1.-borde)*(.27+.034*r.abre);
            // Cerrar la sección en el eje cuando todavía no hay tracción.
            d+=.27*(1.-borde)*Rampa(.11,.014,r.abre)*bordeExt;
            p+=normal*(d-r.base);
            const double vis=.31+.68*Rampa(.0,.136,u);
            const double oc=vis*(.77+.16*Rampa(-.057,.083,lobos+bultos)+.064*Cos(y*2.63+local*2.91))*(1.-.31*(1.-bordeExt));
            const double hemo=.36+.16*Onda(5.6*local+y*1.24)+.19*Cos(y*2.93+local*1.5)+.12*Cos(2.26*local-y*1.4)+(pared?.093:.0);
            return Nodo45(p,V(signo*11.8,0.,y)+eje*local+normal*((esp+.065)*1.3),Mat(pared?141:140,oc,hemo,.58));
        });
        Capilares(g,b,nx,ny,signo,pared?5+k:1+k,normal,amplia?10:24);
        MicroFibras(g,b,nx,ny,signo,normal,amplia?9:19);
        if(!amplia){
            const double uD=simul.Actual.Valor(k,simul.U);
            if(k==simul.Lado&&(simul.Demo||(v.EnContacto&&FMath::Abs(simul.X)>.02))&&uD>.046){
                simul.Punta=PuntoPano(g,b,nx,ny,.122,simul.U)+normal*.021;
                if(simul.Demo){
                    const double t=v.Tiempo-simul.Comienza;
                    double salida=Sat(1.-Rampa(.09,.43,t)+Rampa(.32,.06,FMath::Abs(t-2.86))+Rampa(5.32,5.695,t));
                    simul.Punta+=salida*(2.5*normal+eje*signo*6.07-2.*V::UpVector);
                }
                simul.Apoyo=simul.Punta+normal*1.21+V(0.,0.,-.52)+eje*signo*2.21;
            }
        }
    }
}
}
