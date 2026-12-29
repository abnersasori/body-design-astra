// Geometría ilustrativa de células y marcadores moleculares. Coordenadas atómicas en nm.
void FVisor::Anillo(V p,V a,V b,double r,uint32 color,double espesor,int n)
{
    if(r<=.00001||espesor<=.00001)return;
    TArray<V> linea;linea.Reserve(n+1);
    for(int i=0;i<=n;++i)
    {
        const double t=2.*Pi*i/n;
        linea.Add(p+(a*FMath::Cos(t)+b*FMath::Sin(t))*r);
    }
    Dibujo.Tubo(linea,espesor,color,8);
}
void FVisor::Corte(V p,V radio,uint32 fuera,uint32 dentro,double apertura,int pasos)
{
    // Membrana curva con borde propio. Se retira una tapa delante del observador.
    if(radio.GetMin()<.0001)return;
    auto& piel=Dibujo.Piel[Dibujo.Capa];
    const double abertura=FMath::Clamp(apertura,.0,.87);
    const int lon=pasos,lat=FMath::Max(6,FMath::RoundToInt(.58*pasos*(1.-abertura)));
    const int inicio=piel.V.Num();
    for(int lado=0;lado<(abertura>.001?2:1);++lado)
    {
        const int a=piel.V.Num();
        for(int j=0;j<=lat;++j)
        {
            const double t=Pi*(abertura+(1.-abertura)*j/lat);
            for(int i=0;i<lon;++i)
            {
                const double g=2.*Pi*i/lon;
                const V u(FMath::Sin(t)*FMath::Cos(g),FMath::Cos(t),FMath::Sin(t)*FMath::Sin(g));
                const V n=V(u.X/radio.X,u.Y/radio.Y,u.Z/radio.Z).GetSafeNormal();
                const double grano=.0038*FMath::Sin(17.*u.X+2.*u.Z)*FMath::Sin(9.*u.Z-4.*u.Y);
                const float tinte=float(.88+.16*FMath::Cos(4.*u.Z+u.X)*FMath::Sin(7.*u.Y+3.*u.X)+8.*grano);
                FLinearColor c=AstraColor(lado?dentro:fuera)*tinte;c.A=1.f;
                piel.Vertice(p+u*radio*((lado?.965:1.)+grano),lado?-n:n,c.ToFColor(false));
            }
        }
        for(int j=0;j<lat;++j)for(int i=0;i<lon;++i)
        {
            const int b=a+j*lon+i,c=a+j*lon+(i+1)%lon;
            if(lado){piel.Cara(b,c+lon,c);piel.Cara(b,b+lon,c+lon);}
            else {piel.Cara(b,c,c+lon);piel.Cara(b,c+lon,b+lon);}
        }
    }
    if(abertura>.001)
    {
        const int k=(lat+1)*lon;
        for(int i=0;i<lon;++i)
        {
            const int a=inicio+i,b=inicio+(i+1)%lon;
            piel.Cara(a,b+k,b);piel.Cara(a,a+k,b+k);
        }
        const double t=Pi*abertura;
        TArray<V> linea;linea.Reserve(lon+1);
        for(int i=0;i<=lon;++i)
        {
            const double g=2.*Pi*i/lon;
            linea.Add(p+V(FMath::Sin(t)*FMath::Cos(g),FMath::Cos(t),FMath::Sin(t)*FMath::Sin(g))*radio*.982);
        }
        Dibujo.Tubo(linea,.023*radio.GetMin(),fuera,8);
    }
}
void FVisor::Globulo(V p,double r,double palidez,FRotator giro,bool granulado,double madurez)
{
    if(r<.002)return;
    // Familia bicóncava de Evans y Fung. El relieve fino es sólo un recurso visual.
    auto& piel=Dibujo.Piel[Dibujo.Capa];
    const int ini=piel.V.Num(),n=granulado?86:28,h=granulado?48:18;
    const FQuat a=giro.Quaternion();
    for(int j=0;j<=h;++j)
    {
        const double t=Pi*(double(j)/h-.5),s=FMath::Sin(t),b=FMath::Cos(t),u=b*b;
        const double f=(.81+7.83*u-4.39*u*u)/3.91;
        const double z=Valor(s,.5*s*f,madurez);
        const double dz=Valor(b,.5*(b*f-s*s*2.*b*(7.83-8.78*u)/3.91),madurez);
        for(int i=0;i<n;++i)
        {
            const double g=i*2.*Pi/n,x=FMath::Cos(g),y=FMath::Sin(g);
            const double relieve=granulado?.008*FMath::Cos(14.*x-6.*s)*FMath::Sin(11.*y+15.*s)*b:0.;
            const V v(b*x,b*y,z);
            const V normal=V(dz*x,dz*y,s).GetSafeNormal();
            const double sat=FMath::Clamp(palidez,0.,1.);
            const uint32 rojo=sat>.65?0xDB463E:sat>.26?0xBE3542:0x952748;
            FLinearColor c=AstraColor(rojo)*float(.74+.31*b+.11*FMath::Sin(x*4.+s)*b+relieve*6.);
            c.A=1.f;
            piel.Vertice(p+a.RotateVector(v+normal*relieve)*r,a.RotateVector(normal),c.ToFColor(false));
        }
    }
    for(int j=0;j<h;++j)for(int i=0;i<n;++i)
    {
        const int k=ini+j*n+i,l=ini+j*n+(i+1)%n;
        piel.Cara(k,l,l+n);piel.Cara(k,l+n,k+n);
    }
}
void FVisor::EnSangre(V p,double avance,double vuelco)
{
    // Líneas de profundidad distintas. El perfil central sigue la parametrización
    // de Evans y Fung con radio de 3,91 µm. Se mantiene el centro seleccionado.
    const double llegada=Suave(avance,.0,.24);
    if(llegada<=.0001)return;
    for(int j=0;j<15;++j)
    {
        const int capa=j/5,columna=j%5;
        const double f=Fase((columna+.32*capa)/5.+avance*(.126+.033*capa));
        const double x=(f-.5)*52.;
        const double y=-9.65-8.38*capa-8.3*(1.-llegada);
        const double z=(capa==2?-.19:(capa==1?-1.:1.))*(5.79+14.*(1.-llegada))+1.98*FMath::Sin(4.*f+j*2.);
        const V c=p+V(x,y,z);
        Globulo(c,3.91,.22+.41*Semilla(34+j),FRotator(8.*j-vuelco,17.*j+vuelco,55.*j-vuelco));
    }
}
void FVisor::Mitocondria(V p,double r,FRotator giro)
{
    if(r<.001)return;
    const FQuat q=giro.Quaternion();
    auto local=[&](double x,double y,double z){return p+q.RotateVector(V(x,y,z)*r);};
    Dibujo.Bola(local(0.,-.15,0.),V(1.,.30,.45)*r,0xBC654A,giro,28);
    Dibujo.Bola(local(0.,.07,0.),V(.941,.18,.39)*r,0x552E3C,giro,26);
    Anillo(local(0.,.20,0.),q.GetAxisX(),q.GetAxisZ()*.43,.99*r,0xED9E64,.054*r,50);
    TArray<V> pliegue;
    for(int j=0;j<=106;++j)
    {
        const double x=-.858+1.716*j/106.;
        const double k=FMath::Sin(x*20.);
        const double z=.314*FMath::Sqrt(1.-x*x)*k/(.55+.45*FMath::Abs(k));
        pliegue.Add(local(x,.264+.024*FMath::Cos(x*20.),z));
    }
    Dibujo.Tubo(pliegue,.031*r,0xFFB06D,8);
    for(int j=0;j<11;++j)
    {
        const double x=-.72+j*.144;
        Bola(local(x,.25,-.16+.315*Semilla(j+7)),.017*r,0xE68D6E,6);
    }
}
void FVisor::Pareja(V p,double r,V eje)
{
    if(r<.0001)return;
    const V e=eje.GetSafeNormal()*r*.71;
    Bola(p-e,r,Oxigeno,14);Bola(p+e,r,Oxigeno,14);
}
template<int N,int K>
void FVisor::Atomos(const FAtomo(&a)[N],const FTramo(&b)[K],double q,V d,double radio,
    uint32 carbono,V deltaFe,bool conFe)
{
    if(radio<.001)return;
    auto pos=[&](int i){return Interp(a[i].T,a[i].R,q)+d+(a[i].Elemento=='F'?deltaFe:Cero);};
    auto tono=[&](int i)->uint32{
        switch(a[i].Elemento)
        {
            case 'F':return Hierro;
            case 'O':return 0xF66058;
            case 'N':return Nitrogeno;
            case 'S':return 0xFFDA70;
            default:return carbono;
        }
    };
    for(int i=0;i<N;++i)
    {
        const bool fe=a[i].Elemento=='F';
        if(fe&&!conFe)continue;
        Bola(pos(i),radio*(fe?.066:a[i].Elemento=='N'?.0475:.042),tono(i),fe?20:10);
    }
    for(const auto& tr:b)
    {
        const bool fe=a[tr.I].Elemento=='F'||a[tr.J].Elemento=='F';
        if(fe&&(!conFe||deltaFe.Length()>.021))continue;
        const V p=pos(tr.I),z=pos(tr.J);
        const V c=(p+z)*.5;
        const double radios=(fe?.0135:.018)*radio;
        Trazo(p,c,radios,tono(tr.I));Trazo(c,z,radios,tono(tr.J));
    }
}
void FVisor::Hemo(int sitio,double r,V d,double radio,bool ligando,bool contactos)
{
    const V* ox=Oxigeno0;
    switch(sitio)
    {
        case 0:Atomos(Hemo0,Hemo0Lig,r,d,radio);break;
        case 1:Atomos(Hemo1,Hemo1Lig,r,d,radio);ox=Oxigeno1;break;
        case 2:Atomos(Hemo2,Hemo2Lig,r,d,radio);ox=Oxigeno2;break;
        case 3:Atomos(Hemo3,Hemo3Lig,r,d,radio);ox=Oxigeno3;break;
        default:return;
    }
    const V fe=Interp(HierrosT[sitio],HierrosR[sitio],r)+d;
    if(contactos&&sitio==0)
    {
        Atomos(HisProx,HisProxLig,r,d,radio,0x66BFDA);
        Trazo(Interp(SitiosT[0],SitiosR[0],r)+d,fe,.014*radio,0xA2D7EC);
    }
    if(ligando&&r>.001)
    {
        const double k=Suave(r,.0,.3);
        const V v=(ox[0]-HierrosR[sitio]).GetSafeNormal()*(.42*(1.-r))+d;
        Bola(ox[0]+v,.055*radio*k,Oxigeno,18);Bola(ox[1]+v,.055*radio*k,Oxigeno,18);
        Trazo(ox[0]+v,ox[1]+v,.029*radio*k,Oxigeno);
        if(r>.86)Trazo(fe,ox[0]+v,.014*radio*Suave(r,.86,1.),Oxigeno);
    }
}
void FVisor::Tetramero(double r,double separar,bool superficie)
{
    for(int i=0;i<4;++i)
    {
        const V centro=Interp(CentrosT[i],CentrosR[i],r);
        const V d=(centro-Interp(CentroT,CentroR,r))*separar;
        if(superficie)Pieza((r<.5?P_PielT0:P_PielR0)+i,d);
        else if(separar>.00001)Pieza(P_CintaT0+2*i+(r<.5?0:1),d);
        else MezclarCinta(P_CintaT0+2*i,r);
        if(!superficie)Hemo(i,r,d,1.35);
    }
}
