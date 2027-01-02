namespace A45 {
// Retícula en el plano local de la rama y señal de superficie, siempre
// proyectadas con la cámara en uso. El color térmico no se sintetiza.
static void VerOrientacion(P& p,C& c,int medida){
    auto& o=*p.A.Operacion;
    const auto proyectar=[&](const V& q){
        const V d=q-c.Ojo;
        const double distancia=d|c.Frente;
        if(distancia<=.001)return U(-30.,-30.);
        return U(o.An*.5+c.Focal*(d|c.Derecha)/distancia,o.Al*.5-c.Focal*(d|c.Arriba)/distancia);
    };
    auto trazo=[&](V a,V b,uint32 color,double espesor,float opac){
        U q=proyectar(a),r=proyectar(b);
        if(FMath::Min(q.X,r.X)<-25.||FMath::Min(q.Y,r.Y)<-25.)return;
        p.Linea2(q.X,q.Y,r.X,r.Y,color,espesor,opac);
    };
    if(c.ConMarcas&&c.Focal>1.){
        p.L.PushClip(FSlateClippingZone(p.Geo(12.,155.,o.PW-24.,o.PH-151.)));
        if(medida==4){
            for(int i=0;i<52;i++){
                auto pos=[&](double f){return AstraInjerto::PuntoDA(c.Reloj,2.84+.139*f,0.);};
                trazo(pos(i),pos(i+.63),0x01111E,6.,.74f);
                trazo(pos(i),pos(i+.63),agua,2.55,.95f);
            }
        }else{
            const MarcoEco m(c.Reloj,c.GiroEco*UE_HALF_PI);
            const double z0=medida==1?.46:.82,z1=-.62;
            const double mitad=1.36;
            for(int k=-5;k<=5;k++){
                double u=k*.1+.5;
                V hacia=m.En(mitad*(u*2.-1.),0.,z1),desde=m.En(mitad*(u*2.-1.),0.,z0);
                V a=m.En(-mitad,0.,FMath::Lerp(z1,z0,u)),b=m.En(mitad,0.,FMath::Lerp(z1,z0,u));
                bool borde=FMath::Abs(k)==5;
                if(borde){trazo(a,b,0x000406,3.9,.50f);trazo(desde,hacia,0x000406,3.9,.50f);}
                trazo(a,b,agua,borde?1.75:1.,borde?.88f:.24f);
                trazo(desde,hacia,agua,borde?1.75:1.,borde?.88f:.24f);
            }
            trazo(m.En(-mitad,0.,0.),m.En(mitad,0.,0.),0x022727,4.,.64f);
            trazo(m.En(-mitad,0.,0.),m.En(mitad,0.,0.),agua,1.85,.99f);
            const U q=proyectar(m.p);
            if(medida!=1)Diana(p,q.X,q.Y,agua,13.2);
        }
        p.L.PopClip();
    }
    if(medida==4)return;
    const double espacio=FMath::Min(197.,(o.PW-262.)*.25);
    p.Caja(15.,o.Al-167.,espacio*4.+24.,58.,tinta,.92f);
    const TCHAR* nom[]={TEXT("Sin plano"),TEXT("Sonda"),TEXT("A lo largo"),TEXT("De través")};
    for(int j=0;j<4;++j)Banda(p,24.+j*espacio,o.Al-160.,espacio-6.,44.,nom[j],TEXT("eco.")+N(j),medida==j);
}
}
