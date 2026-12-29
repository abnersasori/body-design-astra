// Lector de la propia escena. Los rótulos se proyectan a partir de sus anclajes 3D.
static void Punto(FAstraPintor& p,double x,double y,double r,uint32 color)
{
    static const FSlateRoundedBoxBrush redondo(FLinearColor::White);
    FSlateDrawElement::MakeBox(p.L,++p.Z,p.Geo(x-r,y-r,2.*r,2.*r),&redondo,
        ESlateDrawEffect::None,AstraColor(color));
}
static void Dirige(FAstraPintor& p,double x,double y,double b,double c,uint32 color,double ancho=2.)
{
    const double d=FMath::Sqrt((b-x)*(b-x)+(c-y)*(c-y));
    if(d<.1)return;
    const double u=(b-x)/d,v=(c-y)/d,aleta=FMath::Min(7.,d*.24);
    p.Linea2(x,y,b,c,color,ancho);
    for(double s:{-1.,1.})p.Linea2(b,c,b-aleta*(u+.56*s*v),c-aleta*(v-.56*s*u),color,ancho);
}
static FString Seccion(int paso)
{
    if(paso<=16)return TEXT("GLUCÓLISIS");
    if(paso<=22)return TEXT("LACTATO");
    if(paso<=25)return TEXT("LANZADERA MALATO-ASPARTATO");
    if(paso<=27)return TEXT("TRANSPORTE DE PIRUVATO");
    if(paso<=33)return TEXT("COMPLEJO PIRUVATO DESHIDROGENASA");
    if(paso<=42)return TEXT("OXIDACIÓN DE ÁCIDOS GRASOS");
    if(paso<=63)return FString(TEXT("CICLO DE KREBS    /    REACCIÓN "))+FString::FromInt(Estacion(paso)+1)+TEXT(" DE 8");
    if(paso<=65)return TEXT("HISTORIA EXPERIMENTAL");
    if(paso<=69)return TEXT("CICLO DE KREBS    /    BALANCE");
    if(paso<=73)return TEXT("RESONANCIA    /    CARBONO 13");
    if(paso<=77)return TEXT("CADENA RESPIRATORIA    /    I");
    if(paso<=79)return TEXT("CADENA RESPIRATORIA    /    II");
    if(paso<=81)return TEXT("CADENA RESPIRATORIA    /    Q");
    if(paso<=86)return TEXT("CADENA RESPIRATORIA    /    III");
    if(paso<=89)return TEXT("CADENA RESPIRATORIA    /    IV");
    return TEXT("RESONANCIA    /    OXÍGENO 17");
}
static FString TituloVista(const FVisor& s)
{
    if(s.SoloEstudio())return s.Paso==57&&s.Modo==0?TEXT("Comparación estructural"):s.Perfil==2?TEXT("Entorno molecular"):TEXT("Estructura de referencia");
    if(s.Doble||s.Modo==1)return TEXT("Cambio químico ampliado");
    if(s.Paso<=22)return TEXT("Intercambio sangre y músculo");
    if(s.Paso<=25)return TEXT("Dos intercambios acoplados");
    if(s.EsMPC())return TEXT("Cavidad del transportador");
    if(s.Paso==64)return TEXT("Principio del manómetro");
    if(s.Paso==66)return TEXT("Productos por vuelta");
    if(s.Paso<=69&&s.Paso>=67)return TEXT("Origen de los carbonos");
    if(s.Paso>=70&&s.Paso<=73)return s.Paso>=72?TEXT("Serie de espectros"):TEXT("Señal del trazador");
    if(s.Paso>=90)return TEXT("Dos regiones de una rata");
    return TEXT("Membrana interna mitocondrial");
}
struct FRectPanel
{
    double Iz,Y,Der,B;
    bool Choca(const FRectPanel& a)const{return Iz<a.Der+3.&&Der>a.Iz-3.&&Y<a.B+3.&&B>a.Y-3.;}
};
void FVisor::PintarModelo(FAstraPintor& p)const
{
    const double iz=14.,de=p.W*.565,top=134.,pie=p.H-192.;
    const double ancho=de-iz,alto=pie-top;
    auto rotulo=[&](double x,double y,double w,const FString& texto,uint32 color)
    {
        p.Caja(x,y,w,29.,Fondo,.95f);
        p.Txt(x+9.,y+5.,texto,11.8,color,true,w-18.,1);
    };
    const FString titulo=TituloVista(*this);
    rotulo(iz+9.,top+8.,FMath::Min(.45*ancho,p.Mide(titulo,11.8,true)+23.),titulo,Blanco);
    const bool tiene=HayModelo()&&Modo!=1;
    FString referencias=tiene?Registros[Registro].Codigo:TEXT("");
    if(Modo==0&&(Paso==42||Paso==80))referencias=TEXT("1EFV + 2GMH");
    if(Modo==0&&Paso>=82&&Paso<=86)referencias=TEXT("5XTE + 2B4Z");
    const FString segundo=tiene?FString(TEXT("PDB   "))+referencias+TEXT("     /     ")+
        (EsCinta()?TEXT("Cintas"):TEXT("Superficie")):
        Paso==72||Paso==73?TEXT("Señales ilustrativas"):TEXT("Recreación didáctica");
    const double secW=FMath::Min(.43*ancho,p.Mide(segundo,11.8,true)+23.);
    rotulo(de-12.-secW,top+8.,secW,segundo,Menta);
    if(!MostrarGuias)return;
    TArray<FRectPanel> usados;
    auto libre=[&](const FRectPanel& box)
    {
        if(box.Iz<iz+1||box.Der>de-4.||box.Y<top+39.||box.B>pie-36.)return false;
        for(const auto& u:usados)if(box.Choca(u))return false;
        return true;
    };
    for(int etapa=0;etapa<2;++etapa)for(const auto& et:Etiquetas)
    {
        if(et.Estilo!=etapa)continue;
        UV a;if(!Vista.Proyectar(et.Pt,a,6.)||a.Y<top+41.||a.Y>pie-35.)continue;
        if(!etapa)
        {
            const double w=FMath::Clamp(p.Mide(et.Texto,10.6,true)+5.,15.,34.);
            const double x=a.X-.5*w,y=a.Y-9.+et.Desp;
            const FRectPanel box{x,y,x+w,y+18.};
            if(!libre(box))continue;
            usados.Add(box);
            p.Txt(x+1.,y+1.,et.Texto,10.6,0x081422,true,w,1);
            p.Txt(x,y,et.Texto,10.6,et.Color,true,w,1);
        }
        else
        {
            const double w=FMath::Min(.26*ancho,p.Mide(et.Texto,11.6,true)+18.);
            const double x=FMath::Clamp(a.X-.5*w,iz+6.,de-w-8.);
            const double base=a.Y+et.Desp-13.;
            for(double despl:{0.,-29.,29.,-58.,58.})
            {
                const double y=FMath::Clamp(base+despl,top+41.,pie-66.);
                const FRectPanel caja{x,y,x+w,y+26.};
                if(!libre(caja))continue;
                if(FMath::Abs(y-base)>4.)p.Linea2(a.X,a.Y,a.X,y+13.,et.Color,1.,.8f);
                usados.Add(caja);p.Caja(x,y,w,26.,Fondo,.94f);
                p.Txt(x+6.,y+4.,et.Texto,11.6,et.Color,true,w-12.,1);
                break;
            }
        }
    }
    for(const auto& g:Guias)
    {
        UV a;
        if(!Vista.Proyectar(g.Pt,a,5.)||a.Y<top+36.||a.Y>pie-34.)continue;
        const double w=FMath::Clamp(p.Mide(g.Texto,11.8,true)+23.,65.,ancho*.255);
        const double x=g.Lado<0?iz+10.:de-11.-w;
        const double deseado=top+alto*g.YDeseada-14.;
        double y=0.;
        for(int k=0;k<=14;++k)
        {
            const double suma=k==0?0.:((k%2?1.:-1.)*((k+1)/2)*34.);
            const double yy=FMath::Clamp(deseado+suma,top+44.,pie-75.);
            const FRectPanel caja{x,yy,x+w,yy+29.};
            if(a.X>x-12.&&a.X<x+w+12.&&FMath::Abs(a.Y-yy-14.)<34.)continue;
            if(!libre(caja))continue;
            y=yy;usados.Add(caja);break;
        }
        if(y==0.)continue;
        const bool vertical=a.X>x-5.&&a.X<x+w+5.;
        const double bx=vertical?FMath::Clamp(a.X,x+11.,x+w-11.):g.Lado<0?x+w:x;
        const double by=vertical?(a.Y<y+14.?y:y+29.):y+14.5;
        const double cx=vertical?bx:bx-13.*g.Lado;
        const double cy=vertical?by+12.*(a.Y<by?-1.:1.):by;
        for(int j=0;j<2;++j)
        {
            const uint32 col=j?g.Color:0x06131D;
            const double th=j?1.25:3.1;
            p.Linea2(a.X,a.Y,cx,cy,col,th,.86f);p.Linea2(cx,cy,bx,by,col,th,.86f);
        }
        Punto(p,a.X,a.Y,3.83,Fondo);Punto(p,a.X,a.Y,2.23,g.Color);
        p.Caja(x,y,w,29.,Fondo,.955f);p.Caja(g.Lado<0?x:x+w-3.,y,3.,29.,g.Color);
        p.Txt(x+8.,y+5.,g.Texto,11.8,Blanco,true,w-16.,1);
    }
    const TCHAR* pieTexto=SoloEstudio()?(Paso==57&&Modo==0?TEXT("Dos posiciones observadas   ·   Recorrido intermedio ilustrativo"):
        TEXT("Coordenadas del depósito   ·   Color y recorte didácticos")):
        Doble?TEXT("Sustrato y proteína a distinta escala   ·   Movimiento ilustrativo"):
        EsMembrana()||Paso==42?TEXT("Trayectorias ilustrativas   ·   Las cargas se muestran ampliadas"):
        Paso==72||Paso==73?TEXT("Señales de ejemplo   ·   Altura en unidades relativas"):
        Paso==64?TEXT("Instrumento esquemático   ·   Compará los datos a la derecha"):
        TEXT("Esquema de lectura   ·   El tiempo de pantalla es didáctico");
    const double wp=FMath::Min(ancho-26.,p.Mide(pieTexto,11.4,true)+23.);
    p.Caja(iz+9.,pie-33.,wp,27.,Fondo,.94f);
    p.Txt(iz+18.,pie-29.,pieTexto,11.4,Gris,true,wp-18.);
}


// Pase de lectura y verificación. En captura se sustituye el área de interacción
// por procedencia, límites del modelo y referencias propias del paso narrado.
struct FLectorMatriz
{
    const FVisor& Viso;
    FAstraPintor& P;
    double X0,Y0,W;
    bool Vivo;
    int N()const{return Viso.Paso;}
    double T()const{return Viso.U;}
    const FRelatoAstra& F()const{return Viso.Ficha();}
    void Texto(double x,double y,double ancho,const FString& v,double tam=12.6,uint32 c=Blanco,bool negrita=true,int centro=0)const
    {P.Txt(X0+x,Y0+y,v,tam,c,negrita,ancho,centro);}
    void Caja(double x,double y,double ancho,double alto,uint32 color=Fila,float alpha=1.f)const
    {P.Caja(X0+x,Y0+y,ancho,alto,color,alpha);}
    void Punto2(double x,double y,double r,uint32 color)const{Punto(P,X0+x,Y0+y,r,color);}
    void Linea(double x,double y,double b,double c,uint32 color=Regla,double ancho=1.6)const
    {P.Linea2(X0+x,Y0+y,X0+b,Y0+c,color,ancho);}
    void Flecha(double x,double y,double b,double c,uint32 color=Gris,double ancho=1.8)const
    {Dirige(P,X0+x,Y0+y,X0+b,Y0+c,color,ancho);}
    void Cifras(double y,const FString& a,const FString& b,const FString& c,const FString& d,const FString& e,const FString& f)const
    {
        const double tam=(W-32.)/3.;
        const FString tit[3]={a,c,e},vals[3]={b,d,f};
        const uint32 color[3]={Azul,Menta,Oro};
        for(int i=0;i<3;++i)
        {
            const double x=12.+(tam+4.)*i;
            Texto(x,y,tam,tit[i],11.2,Gris,true,1);
            Texto(x,y+24.,tam,vals[i],15.2,color[i],true,1);
            if(i<2)Caja(x+tam+2.,y+4.,1.,39.,Regla);
        }
    }
    void Cadena(double y,const TCHAR* const* pasos,int n,double u,double margen=19.)const
    {
        const double paso=(W-2.*margen)/n;
        const int actual=FMath::Clamp(FMath::FloorToInt(n*u),0,n-1);
        for(int i=0;i<n;++i)
        {
            const double x=margen+(i+.5)*paso;
            if(i<n-1)Flecha(x+15.,y+14.,x+paso-16.,y+14.,i<actual?Menta:0x43637C,1.9);
            const uint32 tinta=i==actual?Menta:i<actual?Azul:Tenue;
            if(i==actual)Punto2(x,y+14.,14.,0x2E5B61);
            Punto2(x,y+14.,i==actual?8.:5.7,tinta);
            Texto(x-paso*.5+3.,y+32.,paso-6.,pasos[i],12.,tinta,true,1);
        }
    }
    void Nota(double y,const FString& texto,uint32 c=Gris)const
    {Texto(15.,y,W-30.,texto,12.15,c,false,1);}
    void Franja(double y,const FString& titulo,const FString& texto,uint32 c)const
    {
        Caja(13.,y,W-26.,34.,Panel);Caja(13.,y,3.,34.,c);
        Texto(27.,y+6.,.34*W,titulo,11.8,c,true);
        Texto(.38*W,y+6.,.62*W-24.,texto,12.25,Blanco,true,2);
    }
    void Encabezado()const;
    void Glucosa()const;
    void Lactato()const;
    void Transporte()const;
    void Oxidacion()const;
    void Ciclo()const;
    void Datos()const;
    void Respiracion()const;
    void Estructura()const;
    void Cuerpo()const;
    void Controles()const;
    void Barra(double x,double y,double w,const TCHAR* clave,const FString& titulo,double q,uint32 color)const
    {
        Texto(x,y,w-51.,titulo,11.7,Gris);
        Texto(x+w-54.,y,54.,Numero(q*100.)+TEXT(" %"),11.7,color,true,2);
        Caja(x,y+29.,w,4.,Regla);Caja(x,y+29.,w*q,4.,color);
        Punto2(x+q*w,y+31.,6.,color);
        P.Hit(X0+x,Y0+y+15.,w,31.,clave);
    }
};
void FLectorMatriz::Encabezado()const
{
    Texto(0.,1.,W-100.,Seccion(N()),11.6,Menta);
    Texto(W-99.,1.,99.,FString(TEXT("PASO  "))+FString::FromInt(N()),11.6,Tenue,true,2);
    Texto(0.,25.,W,F().Titulo,19.8,Blanco);
    const double ancho=.5*W-20.;
    Caja(0.,67.,ancho,54.,Fila);
    Caja(W-ancho,67.,ancho,54.,Fila);
    Texto(12.,70.,ancho-24.,TEXT("ENTRADA"),10.2,Azul);
    Texto(W-ancho+12.,70.,ancho-24.,TEXT("RESULTADO"),10.2,Menta);
    Texto(12.,91.,ancho-24.,F().Entrada,13.,Blanco);
    Texto(W-ancho+12.,91.,ancho-24.,F().Salida,13.,Blanco);
    Flecha(ancho+8.,94.,W-ancho-8.,94.,Menta,2.);
    Caja(0.,131.,W,165.,Fila);
}
void FLectorMatriz::Glucosa()const
{
    const int n=N();const double t=T();
    const int invertido=n<=9?1:n==10&&t<.62?1:2;
    const int ganado=n<14?0:n==14&&t<.66?0:n<16?2:t<.65?2:4;
    const int neto=ganado-invertido;
    const FString nombre=(n<=10||(n==11&&t<.21)?TEXT("6 carbonos en una cadena"):TEXT("Dos cadenas de tres carbonos"));
    Texto(16.,142.,W*.58,nombre,12.2,Blanco);
    Texto(W*.6,142.,W*.4-16.,TEXT("Por glucosa inicial"),11.6,Gris,true,2);
    const double sep=FMath::Min(66.,W*.105);
    const double div=n<11?0.:n>11?1.:Liso(t,.12,.45);
    for(int i=0;i<6;++i)
    {
        const double x=W*.5+(i-2.5)*sep+(i<3?-16.:16.)*div;
        if(i<5&&(i!=2||div<.19))Linea(x,189.,x+sep,189.,0x638398,3.);
        Punto2(x,189.,12.8,Carbono);
        Texto(x-11.,180.,22.,FString::FromInt(i+1),10.8,Fondo,true,1);
        bool fos=i==5||(i==0&&invertido==2);
        if(((n==12&&t>.68)||(n==13&&t>.68)||(n==14&&t<.68))&&(i==2||i==3))fos=true;
        if(n==15&&t>.4)fos=i==1||i==4;
        if(n==16)fos=t<.63&&(i==1||i==4);
        if(fos){Punto2(x+15.,177.,7.8,Oro);Texto(x+8.,170.,14.,TEXT("P"),8.4,Fondo,true,1);}
    }
    Cifras(222.,TEXT("ATP gastado"),Numero(invertido),TEXT("ATP formado"),Numero(ganado),
        TEXT("Balance directo"),(neto>0?FString(TEXT("+")):FString())+Numero(neto));
    Nota(271.,TEXT("El número identifica el carbono en la glucosa de partida."));
}
void FLectorMatriz::Lactato()const
{
    if(N()<=19)
    {
        const bool hacia=N()!=19;
        const TCHAR* pasos[3]={hacia?TEXT("Piruvato"):TEXT("Lactato"),TEXT("Transferencia"),hacia?TEXT("Lactato"):TEXT("Piruvato")};
        Cadena(147.,pasos,3,T());
    Franja(209.,TEXT("Coenzima"),hacia?TEXT("NADH cede y queda NAD⁺"):TEXT("NAD⁺ recibe y queda NADH"),Menta);
        Nota(258.,N()==17?TEXT("El paso siguiente muestra cómo se puede regenerar NAD⁺."):TEXT("Se conservan tres carbonos en ambos sentidos."));
    }
    else if(N()==22)
    {
        Texto(15.,142.,W-30.,TEXT("Lactato captado por el miocardio humano"),12.6,Blanco);
        Franja(174.,TEXT("Reposo"),TEXT("34,9 ± 6,5 µmol/min"),Azul);
        Franja(215.,TEXT("Ejercicio · 5 min"),TEXT("120,4 ± 36,5 µmol/min"),Oro);
        Nota(259.,TEXT("Gertz y cols. · 1988 · Captación estimada con trazador"));
    }
    else
    {
        Texto(16.,145.,W-32.,TEXT("Lo que se mide en sangre"),12.9,Blanco);
        const TCHAR* pasos[]={TEXT("Arteria"),TEXT("Músculo"),TEXT("Vena")};
        Cadena(174.,pasos,3,T());
        Franja(239.,TEXT("Balance hacia vena"),TEXT("Liberación menos captación"),Menta);
    }
}
void FLectorMatriz::Transporte()const
{
    if(N()<=25)
    {
        Franja(145.,TEXT("Hacia la matriz"),TEXT("Malato entra y alfa-CG sale"),Menta);
        Franja(187.,TEXT("Segundo intercambio"),TEXT("Glutamato y H⁺ entran. Aspartato sale"),Lila);
        Texto(15.,237.,W-30.,TEXT("El NADH citosólico no atraviesa la membrana interna."),12.8,Blanco,true,1);
        Nota(263.,TEXT("Alfa-CG significa alfa-cetoglutarato."));
    }
    else if(N()<=27)
    {
        const TCHAR* pasos[]={TEXT("Abierto fuera"),TEXT("Ocluido"),TEXT("Hacia la matriz")};
        Cadena(145.,pasos,3,Viso.Registro==P9KNY?.1:Viso.Registro==P9KNX?.5:.9);
        const TCHAR* ids[]={TEXT("9KNY"),TEXT("9KNX"),TEXT("8YW9")};
        for(int i=0;i<3;++i)Texto(W*i/3.,205.,W/3.,ids[i],13.1,Azul,true,1);
        Nota(239.,TEXT("Tres poblaciones reconstruidas por criomicroscopía."));
        Nota(263.,TEXT("El último estado se estabilizó con un nanocuerpo inhibidor."),Oro);
    }
    else
    {
        const TCHAR* pasos[]={TEXT("E1"),TEXT("E2"),TEXT("E3")};
        const double q=N()==28?.16:N()<=30?.5:N()<=32?.85:T();
        Cadena(145.,pasos,3,q);
        Cifras(206.,TEXT("Separa"),TEXT("CO₂"),TEXT("Transfiere"),TEXT("Acetilo"),TEXT("Recupera"),TEXT("Brazo oxidado"));
        Nota(263.,N()==33?TEXT("El grosor muestra una dirección de cambio, sin asignar un porcentaje."):
            TEXT("Cada piruvato aporta un acetilo, un CO₂ y un NADH."));
    }
}

void FLectorMatriz::Oxidacion()const
{
    if(N()==34)
    {
        const TCHAR* pasos[]={TEXT("Glucosa"),TEXT("Piruvato"),TEXT("Acetil-CoA")};
        const TCHAR* grasa[]={TEXT("Grasa"),TEXT("Beta oxidación"),TEXT("Acetil-CoA")};
        Cadena(144.,pasos,3,T());Cadena(207.,grasa,3,Liso(T(),.21,.93));
        Nota(268.,TEXT("Las proporciones cambian con la intensidad y la duración."));
        return;
    }
    if(N()==36||N()==37)
    {
        const TCHAR* pasos[]={TEXT("CPT I"),TEXT("Intercambiador"),TEXT("CPT II")};
        Cadena(145.,pasos,3,N()==36?T()*.32:.334+T()*.66);
        Franja(204.,TEXT("Hacia dentro"),TEXT("Acilcarnitina"),Menta);
        Franja(248.,TEXT("Hacia fuera"),TEXT("Carnitina libre"),Lila);
        return;
    }
    const double paso=(W-75.)/15.;
    const double q=T();
    int cortes=N()==41?FMath::Min(7,FMath::FloorToInt(q*7.)):N()==40&&q>.49?1:0;
    const int pares=cortes==7?8:cortes;
    Texto(15.,141.,W-30.,N()==41?TEXT("Dieciséis carbonos se distribuyen en ocho pares"):
        TEXT("Contá desde el extremo de la coenzima A"),12.3);
    for(int j=0;j<16;++j)
    {
        const double x=38.+j*paso;
        if(j<15&&!(j%2&&j<2*cortes))
        {
            Linea(x,190.,x+paso,190.,Gris,2.3);
            if(j==1&&((N()==38&&q>.53)||(N()==39&&q<.32)))Linea(x,195.,x+paso,195.,Oro,2.2);
        }
        const uint32 c=j<pares*2?Acetilo:(N()==38||N()==39)&&j==2?Menta:Carbono;
        Punto2(x,190.,10.5,c);Texto(x-11.,182.,22.,FString::FromInt(j+1),9.8,Fondo,true,1);
    }
    if(N()==41||N()==40)
    {
        Cifras(224.,TEXT("Cortes"),Numero(cortes),TEXT("Acetilos"),Numero(pares),TEXT("C restantes"),Numero(16-pares*2));
    }
    else if(N()==35)Franja(228.,TEXT("Activación"),TEXT("ATP da AMP y pirofosfato"),Oro);
    else
    {
        Cifras(224.,TEXT("C1"),TEXT("Carbonilo"),TEXT("C2"),TEXT("Alfa"),TEXT("C3"),TEXT("Beta"));
    }
}
void FLectorMatriz::Ciclo()const
{
    const int n=N();
    const bool final=n>=66;
    double tr=T();
    const int paso=MomentoCiclo(n,T(),tr);
    int etapa=Estacion(paso);
    if(n==66)etapa=FMath::Min(7,FMath::FloorToInt(tr*8.));
    if(n==68||n==69)etapa=7;
    const double cx=.222*W,cy=213.,rx=FMath::Min(89.,.149*W);
    auto xy=[&](int i){return UV(cx+rx*Seno(i*Pi*.25),cy-59.*Coseno(i*Pi*.25));};
    for(int j=0;j<8;++j)
    {
        const UV a=xy(j),b=xy(j+1);
        const uint32 c=j<etapa?Menta:0x426479;
        Linea(a.X,a.Y,b.X,b.Y,c,2.3);
    }
    for(int j=0;j<8;++j)
    {
        const UV p=xy(j);const bool activo=j==etapa;
        const uint32 c=activo?Menta:j<etapa?Azul:Gris;
        if(activo)Punto2(p.X,p.Y,17.,0x335860);
        Punto2(p.X,p.Y,activo?12.8:11.,activo?c:0x203A50);
        Texto(p.X-10.,p.Y-8.6,20.,FString::FromInt(j+1),10.8,activo?Fondo:c,true,1);
    }
    FMapaCarbonos mapa;
    mapa.Evaluar(paso,tr);
    const bool fuera1=!mapa.Presente[1],fuera4=!mapa.Presente[4];
    int numero=4+(mapa.EnlaceNuevo>=.5?2:0)-(fuera1?1:0)-(fuera4?1:0);
    if(n==66)numero=etapa<=1?6:etapa==2?5:4;
    Texto(cx-57.,cy-18.,114.,Numero(numero)+TEXT(" C"),17.3,Blanco,true,1);
    Texto(cx-55.,cy+9.,110.,TEXT("en la cadena"),10.3,Tenue,false,1);
    const double l=W*.446,an=W-l-16.;
    Caja(l-14.,147.,1.,131.,Regla);
    if(n==57)
    {
        Texto(l,145.,an,TEXT("N de la histidina 259"),12.,Menta);
        Texto(l,173.,an,TEXT("2FP4   y   7JFP"),14.,Blanco);
        Texto(l,205.,an,Numero(DistanciaHisA,1)+TEXT(" Å  ≈  2,93 nm"),17.,Oro);
        Texto(l,244.,an,TEXT("Ajuste propio de 264 carbonos alfa"),11.8,Gris,false);
        Texto(l,265.,an,TEXT("La publicación informa unos 29 Å."),11.8,Gris,false);
        return;
    }
    if(n==66)
    {
        Texto(l,147.,an,TEXT("Una vuelta completa"),13.1,Menta);
        Texto(l,178.,an,TEXT("3 NADH y 1 FAD reducido"),13.2,Blanco);
        Texto(l,208.,an,TEXT("1 ATP o 1 GTP"),13.2,Oro);
        Texto(l,237.,an,TEXT("2 CO₂ liberados"),13.2,Coral);
        Texto(l,266.,an,TEXT("El oxaloacetato se regenera."),11.4,Gris,false);
        return;
    }
    if(n==68||n==69)
    {
        Texto(l,146.,an,TEXT("Carbonos del acetilo"),12.8,Menta);
        Texto(l,176.,an,TEXT("A1   ·   Carbonilo"),12.8,Oro);
        Texto(l,199.,an,TEXT("Puede quedar en C1 o en C4."),12.2,Gris,false);
        Texto(l,228.,an,TEXT("A2   ·   Metilo"),12.8,Oro);
        Texto(l,251.,an,TEXT("Puede quedar en C2 o en C3."),12.2,Gris,false);
        return;
    }
    Texto(l,146.,an,final?TEXT("Primera vuelta sin intercambio"):TEXT("Origen de cada carbono"),12.5,Blanco);
    const double ancho=an/6.;
    for(int j=0;j<6;++j)
    {
        const bool fuera=(j==0&&fuera1)||(j==3&&fuera4);
        const uint32 c=fuera?Coral:j>=4?Oro:Azul;
        const double med=l+ancho*(j+.5);
        Punto2(med,194.,14.6,fuera?0x512F3C:c);
        Texto(med-16.,185.,32.,OrigenC(j+1),10.9,fuera?Coral:Fondo,true,1);
        if(fuera)Texto(med-23.,211.,46.,TEXT("CO₂"),10.5,Coral,true,1);
    }
    Texto(l,238.,an,TEXT("B1 a B4   ·   Oxaloacetato inicial"),11.8,Azul);
    Texto(l,262.,an,TEXT("A1 y A2   ·   Acetilo entrante"),11.8,Oro);
}
void FLectorMatriz::Datos()const
{
    if(N()==64)
    {
        Texto(16.,142.,W-32.,TEXT("Aumento de consumo de O₂ en músculo de paloma"),12.8,Blanco);
        const double iz=173.,max=W-iz-95.;
        for(int j=0;j<2;++j)
        {
            const double y=184.+j*36.,v=j?151.:20.;
            Texto(16.,y-7.,iz-24.,j?TEXT("Observado"):TEXT("Solo fumarato"),12.,Gris);
            Caja(iz,y,max,9.,0x264154);Caja(iz,y,max*v/151.,9.,j?Menta:Azul);
            Texto(W-89.,y-8.,74.,Numero(v)+TEXT(" µL"),12.8,j?Menta:Azul,true,2);
        }
        Nota(244.,TEXT("151 ÷ 20 = 7,55 veces la cantidad calculada"),Oro);
        Nota(268.,TEXT("Stare y Baumann · 1936 · Tabla 1 de la conferencia de Krebs"));
        return;
    }
    if(N()>=90)
    {
        Texto(14.,143.,W-28.,TEXT("Consumo de O₂ estimado en ratas · µmol por g y minuto"),12.5,Blanco);
        for(int j=0;j<2;++j)
        {
            const double y=185.+j*37.;
            Texto(16.,y-7.,137.,j?TEXT("Músculo en reposo"):TEXT("Cerebro"),11.9,Gris);
            Caja(170.,y,W-314.,10.,Regla);
            Caja(170.,y,(W-314.)*(j?.32/1.97:1.),10.,j?Coral:Lila);
            Texto(W-129.,y-7.,110.,j?TEXT("0,32 ± 0,12"):TEXT("1,97 ± 0,19"),13.,j?Coral:Lila,true,2);
        }
        Nota(254.,TEXT("8 ratas   ·   Resonancia a 16,4 T   ·   Valores del estudio"));
        return;
    }
    if(N()<=71)
    {
        const TCHAR* pasos[4]={TEXT("Acetato"),TEXT("Acetilo"),TEXT("Alfa-CG"),TEXT("Glutamato")};
        Cadena(148.,pasos,4,T());
        for(int i=0;i<4;++i)
        {
            const int n=i<2?2:5;
            const double x=19.+(i+.5)*(W-38.)/4.;
            for(int j=0;j<n;++j)
            {
                const double z=x+(j-(n-1)*.5)*18.5;
                if(j<n-1)Linea(z,229.,z+18.5,229.,Regla,3.);
                Punto2(z,229.,7.1,j==(i<2?1:3)?Traza:0x7193A8);
            }
            Texto(x-40.,246.,80.,i<2?TEXT("C2"):TEXT("C4"),12.6,Traza,true,1);
        }
        return;
    }
    Texto(15.,142.,W-30.,N()==72?TEXT("Señal posterior menos señal inicial"):TEXT("Cómo se acumula la marca"),12.8,Blanco);
    const double left=23.,right=W-25.,largo=right-left;
    for(int j=0;j<2;++j)
    {
        const uint32 color=j?Menta:0x5F91C7;
        double xa=left,ya=243.;
        for(int i=0;i<=104;++i)
        {
            const double q=i/104.;
            const double x=left+q*largo;
            const double valor=N()==72?PerfilMuestra(q*2.-1.,j?Liso(T(),.04,.92):0.)*2.:
                (j?1.:.55)*(q/(.42+q))*1.15;
            const double y=243.-valor*76.;
            if(i>0)Linea(xa,ya,x,y,color,j?2.2:1.4);
            xa=x;ya=y;
        }
    }
    if(N()==72)
    {
        Texto(21.,170.,166.,TEXT("Inicio"),11.2,Azul);
        Texto(21.,190.,166.,TEXT("Después"),11.2,Menta);
        Texto(.61*W,171.,.36*W,TEXT("C4 de glutamato"),11.9,Traza);
    }
    else
    {
        const double q=T();
        Punto2(left+q*largo,243.-q/(.42+q)*1.15*76.,4.6,Traza);
        Texto(22.,168.,.46*W,TEXT("Dos evoluciones posibles"),11.,Tenue);
    }
    Nota(263.,N()==72?TEXT("Posición del pico   ·   Esquema sin escala experimental"):
        TEXT("Tiempo transcurrido   ·   Dos ejemplos sin escala experimental"));
}

