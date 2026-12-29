// Lenguaje visual común. La guía amplía los grupos funcionales y omite hidrógenos
// que no intervienen. El visor de estructura toma los átomos del depósito por separado.
void FVisor::Puente(V a,V b,double radio,uint32 ca,uint32 cb,int n)
{
    const V p=(a+b)*.5;Tubo(a,p,radio,ca,n);Tubo(p,b,radio,cb,n);
}

void FVisor::Cofactor(int id,V p,double k,double angulo,uint32 color,V desviacion,double completo)
{
    if(k<.001||id<0||id>=6)return;
    const auto& mol=Apoyos[id];
    const double e=Lim(completo);
    auto posicion=[&](int index)
    {
        const auto& u=mol.P[index];
        return p+Girar(u.P*k,angulo)+(u.Terminal?desviacion:V::ZeroVector);
    };
    for(int i=0;i<mol.K;++i)
    {
        const int a=mol.E[i][0],b=mol.E[i][1];
        const auto& va=mol.P[a];const auto& vb=mol.P[b];
        const bool enlace=va.Terminal!=vb.Terminal;
        const double q=enlace?1.-Liso(desviacion.Length()/k,.005,.14):1.;
        if(q<.001)continue;
        const double rad=.026*k*q*((va.Terminal&&vb.Terminal)?e:1.);
        Puente(posicion(a),posicion(b),rad,ColorAtomo(va.Z,color),ColorAtomo(vb.Z,color),7);
    }
    for(int j=0;j<mol.N;++j)
    {
        const auto& u=mol.P[j];
        Bola(posicion(j),(u.Z>10?.089:.063)*k*(u.Terminal?e:1.),ColorAtomo(u.Z,color),u.Z>10?13:10);
    }
}
void FVisor::Nucleotido(V p,V destino,double u,double k,double angulo,bool cede,bool gtp)
{
    const double tr=Liso(u,.08,.89);const double t=cede?tr:1.-tr;
    const V cima=Mix(p,destino,.5)+V(.23,.52,.32)*k;
    const V fos=Arco(p,cima,destino,t);
    Cofactor(gtp?1:0,p,k,angulo,Lila,fos-p,1.);
    const bool tri=t<.08;
    const V centro=p+Girar(V(-.62,.1,0.),angulo)*k;
    const TCHAR* texto=gtp?(tri?TEXT("GTP"):TEXT("GDP")):(tri?TEXT("ATP"):TEXT("ADP"));
    Etiqueta(centro,texto,tri?Menta:Lila,1,38.);
    if(t>.056&&t<.965)Nube(fos,.205*k,Oro);
    if(t>.13)Etiqueta(fos,TEXT("P"),Blanco,0);
}
void FVisor::Aro(V p,double radio,double ancho,uint32 c,double inicio,double tramo,double giro)
{
    const int n=FMath::Max(15,FMath::CeilToInt(50.*FMath::Abs(tramo)/Tau));
    TArray<V> pts;pts.Reserve(n+1);
    for(int i=0;i<=n;++i)
    {
        const double a=inicio+tramo*double(i)/n;
        pts.Add(p+V(Coseno(a),Seno(giro)*Seno(a),Coseno(giro)*Seno(a))*radio);
    }
    D.Tubo(pts,ancho,c,7);
}
void FVisor::Flecha(V a,V b,double rad,uint32 c)
{
    const V eje=(b-a).GetSafeNormal();const double largo=(b-a).Length();
    if(largo<.01||rad<.0001)return;
    const double h=FMath::Min(largo*.39,rad*5.6);
    const V pie=b-eje*h;
    Tubo(a,pie,rad,c,8);
    V lado,ort;eje.FindBestAxisVectors(lado,ort);
    auto& t=D.Piel[D.Capa];const int inicio=t.V.Num();
    const FColor color=AstraColor(c).ToFColor(false);
    for(int k=0;k<12;++k)
    {
        const V plano=lado*Coseno(Tau*k/12.)+ort*Seno(Tau*k/12.);
        t.Vertice(pie+plano*(rad*2.78),(plano+eje*.5).GetSafeNormal(),color);
    }
    t.Vertice(b,eje,color);t.Vertice(pie,-eje,color);
    for(int k=0;k<12;++k)
    {
        const int j=inicio+(k+1)%12;
        t.Cara(inicio+k,j,inicio+12);t.Cara(inicio+k,inicio+13,j);
    }
}
void FVisor::Camino(V a,V b,V c,double ancho,uint32 color,int segmentos)
{
    TArray<V> pts;pts.Reserve(segmentos+1);
    for(int i=0;i<=segmentos;++i)pts.Add(Arco(a,b,c,double(i)/segmentos));
    D.Tubo(pts,ancho,color,7);
}
void FVisor::MarcaCurso(V a,V b,V c,double q,double r,uint32 color,bool guiar)
{
    q=Lim(q);
    if(guiar)
    {
        D.Capa=1;Camino(a,b,c,r*.21,color,20);D.Capa=0;
    }
    for(int j=1;j<6;++j)
    {
        const double t=q-j*.023;
        if(t>=0.)Bola(Arco(a,b,c,t),r*(.48-.072*j),Matiz(0x293D54,color,.75-.081*j),7);
    }
    const V p=Arco(a,b,c,q);Bola(p,r,color,13);Nube(p,r*1.59,color);
}
void FVisor::CargaElectrica(V p,double r,uint32 c,bool ion)
{
    Bola(p,r,c,16);Nube(p,r*1.56,c,12);
    const uint32 tono=ion?0x71451B:0x0F5B5D;
    Tubo(p+V(-.49,.956,0.)*r,p+V(.49,.956,0.)*r,r*.12,tono,8);
    if(ion)Tubo(p+V(0.,.962,-.49)*r,p+V(0.,.962,.49)*r,r*.12,tono,8);
}
void FVisor::Agua3D(V p,double r,double angulo,bool especial)
{
    if(r<.005)return;
    const uint32 base=especial?Traza:Oxi;
    Bola(p,r,base,16);
    for(double s:{-1.,1.})
    {
        const V h=p+Girar(V(.779*s,.14,.606),angulo)*(r*1.57);
        Puente(p,h,r*.243,base,Hidrogeno);
        Bola(h,r*.61,Hidrogeno,12);
    }
}
void FVisor::Fosfato(V p,double r,double angulo,bool letras)
{
    if(r<.004)return;
    Bola(p,r*.76,Fosforo,16);
    const V e[4]={V(0.,.47,.88),V(.82,.29,-.50),V(-.82,.29,-.50),V(0.,-1.,.03)};
    for(int i=0;i<4;++i)
    {
        const V ox=p+Girar(e[i],angulo)*(r*1.47);
        Puente(p,ox,.213*r,Fosforo,Oxi);Bola(ox,.505*r,Oxi,11);
    }
    if(letras)Etiqueta(p+Y(r*.74),TEXT("P"),Blanco,0);
}
void FVisor::AzufreCoA(V p,V direccion,double r,double q,bool texto)
{
    if(r<.001)return;
    V eje=direccion.GetSafeNormal();
    const V lateral=V(-eje.Z,eje.Y*.14,eje.X).GetSafeNormal();
    const V a=p+eje*r*.49+lateral*(.18*r);
    const V b=p+eje*r*.87-lateral*(.1*r)+Y(.1*r);
    const V c=b+eje*(.4*r)+lateral*(.22*r);
    const V d=c+eje*(.4*r)-lateral*(.13*r);
    Bola(p,r*.267,Azufre,15);Bola(a,r*.155,0x9AACCD);Bola(b,r*.155,0x9AACCD);
    Bola(c,r*.15,Nitro);Bola(d,r*.17,0x9AACCD);
    Puente(p,a,r*.07,Azufre,Enlace);Tubo(a,b,r*.067,Enlace);
    Puente(b,c,r*.065,Enlace,Nitro);Puente(c,d,r*.065,Nitro,Enlace);
    if(q>.03)
    {
        const V H=p-eje*(.41*r)+Y(.08*r);
        Bola(H,.134*r*q,Hidrogeno);Tubo(H,p,.046*r*q,Hidrogeno);
    }
    if(texto){Etiqueta(p+Y(r*.23),TEXT("S"),0x463A15);Etiqueta(d,TEXT("CoA"),Oro,1,-20.);}
}
void FVisor::ParNAD(V p,V destino,double q,bool reducir,double k,bool flavina)
{
    if(k<.005)return;
    const double tr=Liso(q,.08,.88);
    const bool reducido=reducir?tr>.6:tr<.4;
    const uint32 c=reducido?Menta:Lila;
    const int aros=flavina?3:1;
    // Segmento anular de lectura. El ligando completo se consulta en la estructura.
    for(int j=0;j<aros;++j)
    {
        V pts[6];
        for(int i=0;i<6;++i)
        {
            const double a=Pi*.5+Tau*i/6.;
            pts[i]=p+V(.41*Coseno(a)+(j-(aros-1)*.5)*.71,.08*Coseno(a),.41*Seno(a))*k;
            const bool nt=flavina?((j==0&&(i==1||i==5))||(j==1&&(i==0||i==3))):i==3;
            Bola(pts[i],.12*k,nt?Nitro:c,11);
        }
        for(int i=0;i<6;++i)Tubo(pts[i],pts[(i+1)%6],.052*k,c,8);
        if(!flavina)
        {
            const V m=pts[5]+V(.37,.08,.25)*k;
            Tubo(pts[5],m,.05*k,c);
            Bola(m,.12*k,c);
            DobleEnlace(m,m+V(.02,.025,.37)*k,.033*k,c,Oxi);
            Bola(m+V(.02,.025,.37)*k,.112*k,Oxi);
            Puente(m,m+V(.37,-.14,-.17)*k,.05*k,c,Nitro);
            Bola(m+V(.37,-.14,-.17)*k,.116*k,Nitro);
        }
    }
    const V llegada=p+Y(.24*k);
    for(int j=0;j<2;++j)
    {
        V cu=Mix(llegada,destino,.5)+V((j-.5)*.55,.35,.29*(j?1.:-1.))*k;
        const double t=Liso(q,.11+j*.08,.84+j*.08);
        const V a=destino+Y(.25*k)+X((j-.5)*.24*k),b=llegada+X((j-.5)*.30*k);
        CargaElectrica(Arco(a,cu,b,reducir?t:1.-t),.105*k,Electron);
    }
    Etiqueta(p,flavina?(reducido?TEXT("FAD reducido"):TEXT("FAD")):(reducido?TEXT("NADH"):TEXT("NAD⁺")),c,1,29.);
}
void FVisor::DesprendeCO2(V p,V destino,double q,double k,int indice,bool id)
{
    const V centro=Arco(p,Mix(p,destino,.5)+Y(.36*k),destino,Liso(q));
    const V eje=Girar(V(.72,.05,.0)*k,.27*Pi*Seno(Pi*Lim(q))-.17);
    const uint32 c=indice>=5?Acetilo:Carbono;
    Bola(centro,.285*k,c,17);
    for(double signo:{-1.,1.})
    {
        const V ox=centro+eje*signo;
        Bola(ox,.245*k,Oxi,14);DobleEnlace(centro,ox,k*.049,c,Oxi);
    }
    if(id)Etiqueta(centro,FString(TEXT("B"))+FString::FromInt(indice),Blanco,0);
    if(q>.34)Etiqueta(centro,TEXT("CO₂"),Coral,1,-26.);
}
void FVisor::Carbon(V p,double r,uint32 c,const FString& nombre,int indice)
{
    if(r<=.001)return;
    const bool marcado=indice>=5&&((Marca==1&&indice==5)||(Marca==2&&indice==6));
    const uint32 tono=marcado?Traza:c;
    Bola(p,r,tono,21);
    if(marcado)Nube(p,r*1.39,Traza,16);
    if(nombre.Len()>0)Etiqueta(p,nombre,Blanco,0);
}
void FVisor::DobleEnlace(V a,V b,double rad,uint32 ca,uint32 cb,double u)
{
    if(rad<=.0001||u<.001)return;
    const V eje=b-a;
    V ort=V(-eje.Z,0.,eje.X).GetSafeNormal();if(ort.Length()<.2)ort=V::ForwardVector;
    const V d=ort*(rad*1.71);
    Puente(a-d,b-d,rad*u,ca,cb);
    Puente(a+d,b+d,rad*u,ca,cb);
}
void FVisor::Acido(V p,V eje,double tam,bool amida,double fract)
{
    if(tam<=.001||fract<.002)return;
    eje=eje.GetSafeNormal();
    const V o=V(-eje.Z,0.,eje.X).GetSafeNormal();
    const double k=tam*fract;
    for(int i=0;i<2;++i)
    {
        const V v=p+(eje*.49+o*(i?.72:-.72)+Y(i?.08:-.08))*tam;
        const uint32 c=amida&&i==1?Nitro:Oxi;
        Bola(v,.236*k,c,16);
        Puente(p,v,.078*k,Enlace,c,10);
        if(amida&&i==1)continue;
        const V lado=V(-(v-p).Z,.0,(v-p).X).GetSafeNormal()*(.134*k);
        if(amida)Tubo(p+lado,v+lado,.041*k,Enlace,7);
        else for(int j=0;j<2;++j)
            Tubo(Mix(p,v,.32+.22*j)+lado,Mix(p,v,.435+.22*j)+lado,.029*k,Enlace,7);
    }
}
void FVisor::Alcohol(V p,V vector,double tam,double u,bool h)
{
    if(tam<=.001||u<.002)return;
    const V ox=p+vector;
    Bola(ox,.229*tam*u,Oxi,14);Puente(p,ox,.079*tam*u,Enlace,Oxi);
    if(h)
    {
        const V ht=ox+Girar(vector.GetSafeNormal(),-1.07)*(.49*tam);
        Bola(ht,.147*tam*u,Hidrogeno);Puente(ox,ht,.057*tam*u,Oxi,Hidrogeno,8);
    }
}
void FVisor::Estela(V p,V direccion,uint32 c,double tam)
{
    for(int j=0;j<6;++j)
    {
        const V q=p-direccion*(.08*j*tam);
        Bola(q,(.117-.016*j)*tam,Matiz(0x304761,c,1.-j*.126),9);
    }
}
void FVisor::Soluble()
{
    if(Paso<=19)Glucolisis();
    else if(Paso<=33)PuentePiruvato();
    else if(Paso<=41)Grasas();
    else Krebs();
}
