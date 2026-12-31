// El borde del campo es estable. Solo se separan los vértices a los que llegó la hoja.
// El plano de disección no prescribe tamaño, sitio ni secuencia para un paciente concreto.
namespace AstraQuirofano {
static V Labio(double a,double avance,double radio,double vol,double nivel=0.){
    const double x=1.29*std::cos(a),y=std::sin(a);
    const double corte=.19*S(avance,(x+1.29)/2.58-.18,(x+1.29)/2.58+.035);
    return PielP(L(x,.76*std::cos(a),radio),L(corte,.76,radio)*y,vol,-nivel-.031*corte);
}
static void Abertura(D& e,double vol,double avance,double dilar){
    auto& g=e.Piel[0];
    const FColor base=C(0xCC9073),tinte=C(0xB76B3E),humedo=C(0x993D30);
    for(int sign:{-1,1}){
        auto raiz=[&](double u,double v){
            const double a=u*UE_DOUBLE_PI;
            const V lab=Labio(sign*a,avance,dilar,vol);
            const double x=FMath::Lerp(lab.X,15.35*std::cos(a),v);
            const double y=FMath::Lerp(lab.Y,20.21*std::sin(a)*sign-3.51,v);
            const double contacto=.22*std::sin(a)*S(avance,(lab.X+1.29)/2.58-.11,(lab.X+1.29)/2.58+.06);
            const double b=contacto*G(v/.025)*(.66+.22*std::cos(13.*a));
            return PielP(x,y,vol,b);
        };
        Tela(g,84,46,[&](double u,double v){return raiz(u,v*v);},[&](double u,double v,V p){
            const double x=p.X,y=p.Y;
            const double oscuro=G(x/.59)*G((y-3.68)/.79);
            const double al=FMath::Clamp(.29+.24*G(x/11.)*G(y/12.)+.088*std::sin(.45*y+std::sin(x*.47)),0.,1.);
            const double rojizo=G(v/.073)*S(avance,(x+1.29)/2.58-.096,(x+1.29)/2.58+.026)*std::sin(UE_DOUBLE_PI*u);
            return Ton(Mez(Mez(base,tinte,al),humedo,.78*rojizo),(1.-.62*oscuro-.23*S(v,.922,1.))*(.96+.042*std::sin(3.48*x+.84*y)+.033*std::cos(4.8*y-3.48*x)+.029*std::sin(23.*y+41.*x)));
        },sign>0);
        if(avance>0.){
            Tela(g,84,12,[&](double u,double v){
                auto p=raiz(u,0.);
                p.Z-=v*(.44+.23*dilar);
                p.Y*=1.+v*.14;return p;
            },[&](double u,double v,V p){return Ton(C(0x873128),.38+.75*G(v/.41)+.057*std::sin(u*34.21));},sign>0);
        }
    }
    e.Bola(PielP(0.,3.73,vol,-.063),V(.211,.29,.093),0x91482F);
    if(avance>0.)e.Bola(PielP(0.,0.,vol,-.546),V(1.351,.26+.56*dilar,.119),0x58231D);
}
static void Bisturi(D& e,double u,double vol){
    const double trazo=S(u,.14,.882);
    const double x=L(-1.26,1.27,trazo),bajar=S(u,.015,.158)*(1.-S(u,.871,.999));
    const V punta=PielP(x,.015,vol,L(1.21,-.13,bajar));
    const Base b(punta,V(.861,.038,-.484));
    const Base emp(b(-7.63),b.ex,b.ez);
    Guante(e,emp,false);
    // Mango texturado, cuello, hoja biselada y filo. El origen de la base se sitúa en la punta.
    Eje(e,emp(-8.1),emp(2.45),.36,0x647D8A,24);
    Eje(e,emp(2.45),emp(4.91),.39,0xB2C0BD,22,.16);
    for(int i=0;i<12;i++){
        const V p=emp(2.59+.098*i);
        Aro3(e,p,b.ex,.369-.009*i,.022,0x6A848F,17,5);
    }
    const int ini=e.Piel[0].V.Num();
    Bisel(e,V(-2.54,0.,-.065),V(.44,.093,.203),.047,0x899BA6);
    for(int lado:{-1,1}){
        auto pos=[&](double f,double v){
            const double h=.54*(1.-std::pow(f,3.))+.29*G((f-.59)/.28);
            const double arriba=.18*(1.-f);
            return V(-2.91*(1.-f),lado*.052*(1.-.92*S(v,.74,.94))*(1.-.85*f),arriba-h*v);
        };
        Tela(e.Piel[0],43,12,pos,[&](double f,double v,V p){
            const double ref=.37*G((v-.79)/.05)+.29*G((f-.7)/.14);
            return Ton(C(v>.82?0xEBEEF0:0xA2B5C2),.83+ref-.12*std::sin(35.*f));
        },lado<0);
    }
    e.Tubo({V(-2.56,.046,-.11),V(-1.61,.044,-.11)},.06,0x4C626E,7);
    Giro(e.Piel[0],ini,b);
    if(u<.72)e.Rotulo(b(-1.11,.04,-.19),TEXT("Bisturí"),-1,.77,Azul);
    if(trazo>.24)e.Rotulo(PielP(-.79,-.18,vol),TEXT("Bordes de la piel"),1,-.94,Coral);
}
// De la superficie al corte, sin cambiar la localización de la puerta. El borde posterior queda en profundidad.
static void ParedSeccion(D& e,double vol,double hueco,double avance,bool amplia){
    auto& g=e.Piel[0];
    const double ext=amplia?19.:10.7;
    const double esp=hueco*.752;
    static constexpr double lim[]={0.,.19,.33,3.99,4.34,4.86,5.12,5.32};
    static constexpr uint32 colores[]={0xCC8D69,0xD9AF93,0xCA8837,0xD1C0A4,0x944136,0xCCAA8B,0xC18477};
    for(int s:{-1,1}){
        auto sup=[&](double x,double z){
            const double a=S(x,.0,1.)*(1.-S(x,2.1,9.8));
            const double m=1.-.48*S(x,5.42,14.8);
            return m*z+.061*a*std::sin(z*.42+x*3.41)+.032*std::sin(7.87*x+z*.77);
        };
        auto uv=[&](double x,double y,double z){
            const double a=esp*(1.-S(z,.0,.48));
            const double ax=x+S(y,.0,1.1)*(.12+.11*a);
            return PielP(ax*s,-y,vol,-sup(ax,z)+.02*std::sin(4.31*y+z*6.31));
        };
        for(int i=0;i<7;i++){
            const FColor a=C(colores[i]);
            const int n=i==2?15:5;
            Tela(g,84,n,[&](double u,double v){
                const double z=L(lim[i],lim[i+1],v);
                return uv(L(esp,ext,u),0.,z);
            },[&](double u,double v,V p){
                const double a1=.62+.35*std::sin(.21+v*2.91)+.065*std::sin(6.37*p.X-.47*p.Z);
                return Ton(a,(1.-.34*G(u/.043))*a1);
            },s<0);
            if(hueco>.014)Tela(g,15,n,[&](double u,double v){return uv(esp,u*3.1,L(lim[i],lim[i+1],v));},
                [&](double u,double v,V p){return Ton(a,.64-.38*u+.046*std::cos(4.*p.Z));},s>0);
        }
        Tela(g,74,30,[&](double u,double v){return uv(L(esp,ext,u),v*9.2,.0);},[&](double u,double v,V p){
            return Ton(C(0xBD7A57),.98-.37*G(u/.052)+.045*std::cos(p.X*3.63-p.Y*.437));
        },s>0);
        // Lobulillos y tabiques del tejido adiposo.
        const int cant=amplia?20:13;
        for(int i=0;i<cant;i++)for(int k=0;k<4;k++){
            const int j=i*5+k+290+s*237;
            if(H(j+483)<.17)continue;
            const double x=esp+.261+i*.794+.38*H(j)+.18*(k%2);
            if(x>ext-.1)continue;
            const double profundidad=.603+k*.872+.327*H(j+47);
            const V a=uv(x,0.,profundidad);
            const double r=.197+.30*H(j+75);
            const double f=.96-.45*S(x,5.,14.);
            e.Bola(a-Y*.068,V(r,.109+.058*H(j+73),(.195+.19*H(j+138))*f),
                   H(j+12)<.39?0xDB9A4A:H(j+12)<.78?0xCF873C:0xE6A957,FRotator(-25.+60.*H(j),7.,.0),9);
        }
        for(int i=0;i<4;i++){
            Puntos h;
            for(int j=0;j<=32;j++){
                const double x=L(esp,ext,double(j)/32.);
                h.Add(uv(x,0.,4.10+i*.051+.021*std::sin(x*7.86+i))+Y*.023);
            }
            e.Tubo(h,.017,0xF3DDBE,6);
        }
        for(int i=0;i<4;++i){
            const double de=esp+.361+1.771*i;
            Puntos vasos=Curva({uv(de,0.,3.846),uv(de+.17,0.,2.74),uv(de-.07,0.,2.2),uv(de+.163,0.,1.13),uv(de+.06,0.,.516)});
            for(auto& p:vasos)p.Y+=.102;
            e.Tubo(vasos,.036,i%2?0xA34237:0x9F5144,5);
        }
        if(avance>0.){
            const double a=4.74+avance*.67;
            Puntos banda;for(int k=0;k<=32;k++)banda.Add(uv(esp+.74+k*3.96/32.,0.,a)+Y*.05);
            e.Tubo(banda,.035,0xECBA93,8);
        }
    }
    if(!amplia){
        // Relieve esquemático de la superficie visceral inmediatamente inferior.
        for(int j=0;j<4;j++)for(int i=0;i<4;i++){
            const double x=-8.1+i*5.4;
            e.Bola(V(x,-.84-j*3.78,17.93+.27*std::cos(i+j)),V(3.44,2.36,2.32),i%2?0xBF6754:0xC46C5F,FRotator(4.83*i,17.,-12.),20);
        }
    }
}


// Cánula hueca y conector en el mismo sólido. En corte se retiran las caras anteriores;
// la pared interna y los labios de corte conservan el espesor.
static void Hueco(D& e,V de,V a,double ext,double interior,uint32 color,bool abrir,bool vertical,int n=32){
    auto& g=e.Piel[0];const V eje=(a-de).GetSafeNormal();
    const double q=abrir?(vertical?Tau*.50:Tau*.25):0.,f=abrir?q+.5*Tau:Tau;
    Lado(g,de,a,ext,ext,color,n,q,f);
    Lado(g,de,a,interior,interior,0x394D56,n,q,f,true);
    Disco(g,a,eje,ext,0xBECECC,n,interior,q,f);
    const Base frame(de,eje);
    for(int i=0;i<n;++i){
        const double a0=L(q,f,double(i)/n),a1=L(q,f,double(i+1)/n);
        const V d=frame.Dir(V(0.,std::cos(a0),std::sin(a0))),h=frame.Dir(V(0.,std::cos(a1),std::sin(a1)));
        const int ini=g.V.Num();const FColor c=C(0xA7BDBE);
        g.Vertice(de+d*ext,-eje,c);g.Vertice(de+d*interior,-eje,c);
        g.Vertice(de+h*ext,-eje,c);g.Vertice(de+h*interior,-eje,c);
        Unir(g,ini,ini+1,ini+2,ini+3);
    }
    if(abrir){
        for(double t:{q,f}){
            const V d=frame.Dir(V(0.,std::cos(t),std::sin(t)));
            const FColor c=C(0xEBE9D9);const int ini=g.V.Num();
            g.Vertice(a+d*ext,Y,c);g.Vertice(a+d*interior,Y,c);
            g.Vertice(de+d*ext,Y,c);g.Vertice(de+d*interior,Y,c);
            Unir(g,ini,ini+1,ini+2,ini+3,t==q);
        }
    }
}
static void Canula(D& e,V o,bool corte,bool alargada=false){
    const double z=alargada?5.95:5.81;
    Hueco(e,o-Z*z,o+Z*1.31,.666,.518,0xB6C4C5,corte,true);
    for(int i=0;i<6;i++)Hueco(e,o-Z*(.49+.37*i),o-Z*(.43+.37*i),.697,.668,0x678696,corte,true,20);
    Hueco(e,o+Z*.27,o+Z*.55,1.83,.514,0x40858C,corte,true);
    Hueco(e,o+Z*1.3,o+Z*2.32,1.08,.516,0x345465,corte,true);
    Hueco(e,o+Z*2.32,o+Z*3.47,1.26,.525,0x638191,corte,true);
    Hueco(e,o+Z*3.47,o+Z*4.68,1.48,.564,0x436473,corte,true);
    Hueco(e,o+Z*4.65,o+Z*4.96,1.48,.535,0x236E7C,corte,true);
    Hueco(e,o+Z*4.97,o+Z*5.12,.88,.464,0x303E46,corte,true);
    const V j=o+Z*2.88;
    Hueco(e,j+X*.53,j+X*2.32,.481,.31,0x9ABCC1,corte,false);
    Hueco(e,j+X*2.28,j+X*3.63,.572,.287,0x51888B,corte,false);
    Hueco(e,j+X*3.63,j+X*4.89,.34,.257,0xB6CCCF,corte,false);
    Eje(e,j+X*2.89+Z*.32,j+X*2.89+Z*.951,.341,0x427376);
    Bisel(e,j+X*2.89+Z*1.,V(.761,.323,.163),.12,0x28ABAD,2);
}
static Puntos DentroDePuerto(double vol){
    const auto o=Puerto(vol);
    auto costo=Curva({o+V(5.1,.085,2.88),o+V(2.6,.085,2.88),o+V(.61,.085,2.88),o+V(.15,.096,2.73),o+V(.02,.117,2.14),o+V(0.,.123,1.24),o+V(0.,.114,-.21),o+V(0.,.096,-2.7),o+V(0.,.094,-4.91),o+V(.06,.169,-6.14),o+V(.67,.269,-6.25),o+V(2.32,.31,-6.31)},7);
    return costo;
}
static Cam Acceso(D& e,int n,double u,double t,double vol){
    const auto o=Puerto(vol);
    if(n==25||n==26){
        TelaMesa(e,vol,true);
        const double d=n==26?S(u,.14,.882):0.;
        Abertura(e,vol,d,0.);
        if(n==25){
            Marcador(e,o+Z*.14,Z,1.79,t,0xF7D19A);
            e.Rotulo(o+Z*.17,TEXT("Zona de acceso"),-1,2.62,Oro);
            e.Rotulo(PielP(.21,3.69,vol),TEXT("Ombligo"),1,-1.63,Verde);
            return Via({o+Y*.45,34.,-116.,62.},{o,9.83,-101.,46.},S(u,.1,.92));
        }
        Bisturi(e,u,vol);
        return Via({o+V(-1.57,.0,.78),7.44,-107.,39.},{o+V(.07,.0,.18),4.79,-76.,31.},S(u,.05,.83));
    }
    const bool abrir=n==30||n==34;
    const bool inserta=n>=29;
    const double d=inserta?(n==29?S(u,.01,.28):1.):0.;
    const double a=n==29?S(u,.22,.78):1.;
    ParedSeccion(e,vol,d,n==28||n==34?1.:0.,false);
    if(inserta){
        const V p=o+Z*(6.09*(1.-a));Canula(e,p,abrir);
        if(n==29){
            e.Rotulo(p-Z*2.43,TEXT("Cánula"),1,1.57,Azul);
            if(a>.93)e.Rotulo(p-Z*5.79,TEXT("Extremo interno"),-1,-.86,Oro);
            return Via({o+Z*.94,17.04,-98.,13.},{o-Z*2.4,10.51,-75.,3.},S(u,.15,.97));
        }
        if(n==30){
            e.Rotulo(p+Z*3.86,TEXT("Válvula"),-1,.71,Azul);
            e.Rotulo(p+Z*1.59,TEXT("Conducto central"),-1,-.54,Oro);
            e.Rotulo(p+V(4.14,.0,2.88),TEXT("Conexión de gas"),1,-1.44,Verde);
            return Via({o+.61*Z,12.,-68.,4.},{o+V(1.59,0.,2.42),7.8,-99.,11.},S(u,.0,.74));
        }
        const Puntos paso=DentroDePuerto(vol);
        const double avance=S(u,.11,.92);
        const auto q=En(paso,avance);
        if(avance>0.){
            Flechas(e,paso,t*.41,.184,0x55F3C9,7,.0,FMath::Max(.047,avance));
            Marcador(e,q+Y*.029,Y,.347,t,0x61D2B2);
        }
        e.Rotulo(q,TEXT("Recorrido del CO₂"),-1,1.14,Verde);
        e.Rotulo(o+V(.55,0.,-.31),TEXT("Pared"),1,-1.6,Coral);
        return Via({o+V(1.31,.12,2.02),7.75,-88.,9.},{o+V(.31,.0,-3.88),9.87,-93.,-1.8},S(u,.41,.92));
    }
    if(n==27){
        e.Rotulo(o-Z*.08,TEXT("Piel"),-1,.76,Oro);
        if(u>.16)e.Rotulo(o+V(1.34,.17,-1.84),TEXT("Tejido adiposo"),1,.9,Oro);
        if(u>.46)e.Rotulo(o+V(-.67,.04,-4.16),TEXT("Fascia"),-1,-1.03,Perla);
        return Via({o-Z*.81,8.55,-104.,45.},{o-Z*2.71,6.4,-89.,3.},S(u,.02,.75));
    }
    e.Rotulo(o+V(-1.,.054,-4.53),TEXT("Músculo"),-1,.61,Coral);
    e.Rotulo(o+V(.55,.046,-5.29),TEXT("Peritoneo parietal"),1,.56,Oro);
    if(u>.44)e.Rotulo(V(1.83,.45,20.18),TEXT("Superficie visceral"),1,-.75,Verde);
    return Via({o-Z*3.41,7.61,-86.,4.},{o-Z*5.07,5.1,-104.,-6.},S(u,.0,.93));
}
}
