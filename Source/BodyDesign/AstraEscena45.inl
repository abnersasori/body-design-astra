namespace A45 {
// Trayecto del pedículo en el mismo marco que el injerto de la película.
// Se conserva una porción de tejido conectivo a cada lado en esta variante.
static void Pediculo(M& g,double reloj,bool detalle){
    const int n=detalle?144:93,m=detalle?22:16;
    TArray<double> ts;
    TArray<V> centro,lat,norm;TArray<double> radio;
    for(int i=0;i<=n;i++)ts.Add(.041+.938*double(i)/n);
    AstraInjerto::MuestrearMamaria(AstraCircuitoPuente::Contraccion(reloj),0.,ts,centro,radio);
    for(int j=0;j<=n;++j){
        V t=Unit(centro[FMath::Min(n,j+1)]-centro[FMath::Max(0,j-1)]);
        V vx=Unit(t^V(.13,1.,.18));
        if(j&&(lat.Last()|vx)<0.)vx=-vx;
        lat.Add(vx);norm.Add(Unit(vx^t));
    }
    for(int signo:{-1,1}){
        int b=Lamina(g,m,n,[&](double u,double r){
            int j=FMath::RoundToInt32(r*n);
            const double peso=Rampa(.0,.091,r)*Rampa(1.,.875,r);
            double z=signo*1.21+30.*r;
            double ancho=.244+.084*Onda(z*.81)+.033*Onda(z*3.71)+.027*Cos(z*5.22);
            double dx=(.45+u*.38)*radio[j]+u*ancho*peso;
            double h=-.41*radio[j]+.068*Onda(z*.72+u*3.2)+.066*Cos(z*.97-u*5.1)+.022*Cos(11.2*u+z*7.2);
            h-=.067*Rampa(.79,1.,u)+.017*Onda(z*2.9-7.52*u);
            V p=centro[j]+lat[j]*(dx*signo*peso)+norm[j]*(h*peso);
            return Nodo45(p,V(u*signo*.42,r*14.,4.),Mat(150,.8+.11*u,.41+.21*Cos(r*57.+signo+u*3.9),.52));
        });
        Capilares(g,b,m,n,signo,signo+17,V(.003,.9,.1),detalle?6:3);
        MicroFibras(g,b,m,n,signo,V(.003,.9,.1),detalle?10:4);
    }
}
// Retractor romo esquemático, con la punta en la cubierta que se está desplazando.
static void Separar(M& g,C& campo){
    const auto& sim=*campo.Separador;
    if((!campo.EnContacto&&!sim.Demo)||sim.Actual.Valor(sim.Lado,sim.U)<.048||sim.Punta.IsNearlyZero())return;
    const V avance=Unit(sim.Apoyo-sim.Punta),z=Unit(avance^campo.Normal);
    auto eje=[&](double t){return FMath::Lerp(sim.Punta,sim.Apoyo,t*3.6)+campo.Normal*(.76*(1.-FMath::Exp(-10.7*t)));};
    Filamento(g,44,14,[&](double t){
        return Trama45(eje(t),(.038+.061*Rampa(.0,.25,t)+.061*Rampa(.45,.56,t))*Rampa(-.033,.013,t),Mat(154,.81+.19*Rampa(0.,.26,t)));
    });
    for(int k:{-1,1})Filamento(g,17,10,[&](double t){
        return Trama45(eje(t*.066)+z*k*(.073*Rampa(.91,.0,t))+.012*campo.Normal,.021*Rampa(-.086,.09,t),Mat(154,.86));
    });
}
// Apoyar el injerto sobre una depresión local, sin desplazar su eje ni
// cambiar la DA. El manto conserva sus coordenadas de textura en reposo.
static void Lecho(M& g,double reloj,const V& n,int base){
    TArray<double> u,radio;TArray<V> eje;
    for(int j=0;j<=54;j++)u.Add(.665+.335*j/54.);
    AstraInjerto::MuestrearMamaria(AstraCircuitoPuente::Contraccion(reloj),0.,u,eje,radio);
    if(eje.Num()!=u.Num()||radio.Num()!=eje.Num())return;
    FBox zona(eje);zona=zona.ExpandBy(1.73);
    for(int i=base;i<g.V.Num();i++){
        auto& p=g.V[i];const int mat=g.C[i].A;
        if((mat!=140&&mat!=143&&mat!=144&&mat!=151)||!zona.IsInside(p))continue;
        double liberar=0.;
        for(int j=0;j<eje.Num();j++){
            if(FMath::Abs(eje[j].Z-p.Z)>.46)continue;
            const V q=p-eje[j];
            const double h=q|n;
            if(h<-.96*radio[j]||h>1.24)continue;
            double d=FMath::Max(0.,q.SizeSquared()-h*h);
            if(d>.2025)continue;
            double desplazamiento=(h+.96*radio[j])*Rampa(.2025,.017,d);
            liberar=FMath::Max(liberar,desplazamiento*Rampa(0.,3.,j));
        }
        if(liberar>0.){
            p-=n*liberar;
            auto& tono=g.C[i].R;
            tono=uint8(tono*(1.-.24*Rampa(.0,.36,liberar)));
        }
    }
}
static void Escena(C& v,E& e){
    const bool pared=v.Vista==C::Toracica,amplia=v.Vista==C::General;
    const bool unido=v.Vista==C::Puente||amplia;
    M& g=e.Piel[0];
    Paso45 plano(pared,v.Reloj);
    v.Sitio=plano.c;
    if(!pared)plano.Limite.Construir(g,plano.c,plano.n,17.,13.,334,0,-1,true);
    for(int j=0;j<g.C.Num();++j){
        auto& k=g.C[j];const V& p=g.V[j];
        double tonos=double(k.R+k.G)/510.;
        double sel=.28+.14*Onda(2.11*p.X+3.2*p.Y)+.14*Cos(p.Z*3.78+p.X*1.12);
        switch(k.A){
          case 232:case 235:k=Mat(145,.96,.16+.32*tonos);break;
          case 231:case 241:case 190:k=Mat(152,.97,.23+.45*tonos);break;
          case 155:k=Mat(155,.79,.4);break;
          case 181:k=Mat(142,.83-.108*sel,.314+.45*sel);break;
          case 182:k=Mat(152,.96,.48+.14*tonos);break;
          case 183:k=Mat(152,.89,.39+.28*tonos);break;
          case 184:k=Mat(153,.98,.21+.32*tonos);break;
          case 185:k=Mat(141,.95,.16+.71*sel);break;
          case 186:k=Mat(151,.82,.29);break;
          case 187:k=Mat(142,.96,.43+.43*sel);break;
          case 188:k=Mat(160,.73,.41);break;
          case 189:k=Mat(146,.83,.27);break;
          default:break;
        }
    }
    if(amplia){
        Region45::Agregar(g,v.Reloj);
        if(!v.Etapa)AstraAccesoTorax::VentanaCampo(e,v.Reloj);
    }
    const int baseLecho=g.V.Num();
    if(!pared)Funda45::Poner(g);
    Cubrir(v,g,plano,amplia,unido);
    if(unido){Lecho(g,v.Reloj,plano.n,baseLecho);Pediculo(g,v.Reloj,!amplia);}
    else if(v.Separador)Separar(g,v);
    if(amplia&&!v.Etapa){
        e.Rotulos.Reset();
        double radioPuente=0.;
        e.Rotulo(AstraInjerto::RecorridoMamaria(AstraCircuitoPuente::Contraccion(v.Reloj),0.,.60,radioPuente),TEXT("Injerto arterial"),1,.23,agua);
        e.Rotulo(AstraInjerto::PuntoDA(v.Reloj,7.2),TEXT("Unión con la coronaria"),1,-.42,ambar);
        e.Rotulo(V(-4.10,10.02,46.07),TEXT("Separador"),-1,.31,gris);
    }
    if(!unido){
        e.Rotulos.Reset();
        if(v.Hallado>0){
            double f=Sat(double(v.Hallado)/48.);
            double z=plano.Centro(f).Z;
            if(pared){
                V cabeza=AstraParedVascular::Arteria(1,z);
                e.Rotulo(cabeza,TEXT("Torácica interna izq."),-1,.31,agua);
                double x=cabeza.X-.37-.122*Rampa(47.2,51.1,z)-.052*Onda(1.53*z+1.)-.029*Onda(4.8*z);
                e.Rotulo(AstraParedVascular::SobrePared(1,x,z,.0,.137),TEXT("Vena acompañante"),1,-.2,ambar);
            }else e.Rotulo(plano.Centro(f),TEXT("Descendente anterior"),1,.19,agua);
        }else e.Rotulo(plano.c+plano.n*.57+plano.x*.28,pared?TEXT("Tejido sobre los vasos"):TEXT("Grasa epicárdica"),-1,.31,ambar);
    }
    Superficie45 sol;
    const int luz=v.Visita?0:v.Luz;
    V fuente=luz==2?Unit(pared?V(-.86,-.69,.22):V(.70,.91,.15)):DireccionLuz(pared);
    sol.Construir(g,amplia?V(2.5,5.,47.):plano.c,fuente,amplia?34.:15.,amplia?28.:14.,amplia?466:312);
    sol.Sombras(g,g.V.Num(),amplia?.66:.57);
    // Código de iluminación por vértice, sin cambiar los IDs ni duplicar la malla.
    if(luz)for(auto& k:g.C)if(k.A>=140&&k.A<=169)k.B=luz==1?0:255;
}
}
