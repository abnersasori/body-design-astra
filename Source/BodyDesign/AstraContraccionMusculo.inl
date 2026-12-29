// Del terminal motor a las palancas de la miosina.



void FVisor::Sinapsis()
{
    const double q=FasePlaca(P(),U());
    const double z=S(Z(),.682,.871);
    const double impulso=S(q,.048,.187),calcio=Ventana(q,.112,.235,.321,.427);
    const double fusion=S(q,.288,.452),sensor=Ventana(q,.501,.605,.742,.958);
    const bool dispara=P()!=148||M.B>=.5;
    const double recorrer=dispara?S(q,.739,1.):0.;
    V mira=Mez(V(-1.,0.,1.46),V(.16,.0,-.423),S(q,.154,.543));
    if(P()==148)mira+=V(3.59*recorrer,0.,-1.137);
    Cam.Definir(mira,L(13.95,6.1,z),-107.+27.*z,10.-4.01*z,0.);
    NombrePlano(TEXT("Unión neuromuscular"),P()==146?TEXT("El calcio entra en el nervio"):
        P()==147?TEXT("Acetilcolina en la hendidura"):TEXT("Del cambio local a la propagación"),
        TEXT("Placa motora esquemática  ·  Distancias y tiempos ampliados"));
    // Axón y terminal con una cara abierta. El calcio presináptico entra desde la hendidura.
    const V e0(-14.,-1.8,8.4),e1(-6.1,-1.7,8.7),e2(-6.24,-1.3,4.21),e3(-2.12,-.98,4.1);
    Ruta3(e0,e1,e2,e3,1.28,0xAA8059,32);
    for(int j=0;j<4;++j){
        const double a=.12+j*.164;
        const V u=Arco(e0,e1,e2,e3,a),v=Arco(e0,e1,e2,e3,a+.115);
        Linea(u,v,1.51,j%2?0xECD59B:0xCAB88F,20);
    }
    D.Bola(V(0.,-1.56,3.64),V(4.73,1.72,2.34),0xC78158,FRotator(1.,0.,0.),26);
    for(int s:{-1,1}){
        const V a(4.02*s,.01,1.536),b(5.6*s,.14,3.84),c(4.431*s,-.21,6.04),d(0.,0.,5.92);
        Ruta3(a,b,c,d,.192,0xE2B274,20);
        Ruta3(a-LY(.32),b-LY(.32),c-LY(.32),d-LY(.32),.19,0xAE855F,20);
        for(int k=0;k<16;++k){
            const double t=(k+.5)/16.;
            Bola(Arco(a,b,c,d,t)+LY(.095),.151,0xDFB075,6);
        }
    }
    if(q<.22){
        const V v=Arco(e0,e1,e2,e3,impulso);
        Bola(v+LY(1.18),.435,Dorado);Halo(v,.951,Dorado);
    }
    Mito(V(2.023,.041,4.81),.654,1.66);
    // Tres tramos de membrana dejan espacio para los canales de calcio y la fusión central.
    for(int s:{-1,1}){
        Bicapa(V(3.623*s,.06,1.542),.862,.295,2);
        Bicapa(V(1.62*s,.06,1.542),1.483,.295,2);
        for(int l:{-1,1}){
            const V centro=V(2.754*s+(.21+.109*calcio)*l,.21,1.55);
            D.Bola(centro,V(.234,.369,.493),l==s?0x6558A1:0x9D8ACE,FRotator(l*12.*calcio,3.,.0),12);
        }
        for(int i=0;i<5;++i){
            const double a=S(q,.123+.024*i,.302+.024*i);
            const V p=Arco(V(3.1*s,.42,.136+.064*i),V(2.754*s,.27,1.29),V(2.243*s,.366,1.968),V((.68+.191*i)*s,.343,2.417+.09*i),a);
            if(a<1.||q<.52)Bola(p,.108*(1.-S(q,.379,.493)),Ion);
        }
    }
    if(fusion<.68)Bicapa(V(0.,0.,1.54),1.82*(1.-fusion),.295,2);
    for(int i=0;i<9;++i){
        const bool principal=i==0;
        const double dx=principal?0.:(i%2?-1.:1.)*(1.115+1.24*std::fmod(std::floor((i-1.)*.5),2.));
        const V centro=principal?V(0.,.315,2.97-.867*S(q,.193,.341)-.335*fusion):
            V(dx,.099-1.03*std::cos(i*.82),2.731+1.28*double(i>4)+.28*std::cos(i));
        const double r=principal?.766:.47+.033*Azar(i);
        if(principal){
            const double a=1.412*fusion;
            TArray<V> pared;
            for(int j=0;j<=28;++j){
                const double ang=L(-.5*PiA+a,1.5*PiA-a,j/28.);
                pared.Add(centro+V(r*std::cos(ang),.0,r*std::sin(ang)));
            }
            D.Tubo(pared,.071,0xE2BA89,7);
        }
        D.Capa=1;Bola(centro,r*(principal?1.-fusion:1.),0x86C1C9,11);D.Capa=0;
        for(int j=0;j<(principal?13:5);++j){
            const double a=Tau*j/5.;
            const double s=(j&1)?1.:-1.;
            const V inicio=centro+V(.45*std::sin(a),.35+.24*std::sin(4.1*j),.44*std::cos(a))*r;
            const double avance=principal?S(q,.357+.019*(j%3),.542+.013*(j%4)):0.;
            const double perdida=S(q,.722+.007*(j%6),.92);
            const V final=V(s*(j<2?.731:.31+.308*j),.46+.132*std::cos(a),j<2?-.785:-.863+.2*std::cos(a));
            const V p=Arco(inicio,V(.24*s,.42,1.388),Mez(V(.225*s,.43,.762),final,.37),final,avance)+V(.04,.0,.218)*std::sin(a+10.*avance)*avance*(1.-avance);
            const double radio=(principal?.087:.064)*(principal?(1.-perdida):1.);
            Bola(p,radio,Dorado,6);Bola(p+LX(radio*1.33),radio*.70,0xFFF1A6,6);
        }
    }
    // El receptor de placa deja pasar cationes. Los canales dependientes de voltaje
    // se dibujan a ambos lados en la membrana adyacente. Sus compuertas no son la misma.
    for(int s:{-1,1}){
        Bicapa(V(2.12*s,.0,-1.73),2.14,.35,2);
        Ruta3(V(3.19*s,0.,-1.73),V(3.89*s,0.,-1.73),V(3.51*s,0.,-3.99),V(4.13*s,.0,-3.99),.245,0x7AA6AB,19);
        Ruta3(V(4.13*s,0.,-3.99),V(4.77*s,.0,-3.99),V(4.36*s,0.,-1.73),V(5.13*s,.0,-1.73),.245,0x718DB4,19);
        Bicapa(V(7.65*s,0.,-1.73),5.035,.35,2);
        Linea(V(10.2*s,0.,-1.73),V(14.7*s,0.,-1.73),.29,0x82ABA6);
        for(int k=0;k<3;++k){
            const V base=V((4.72+2.61*k)*s,.141,k? -1.73:-2.03);
            const double abertura=dispara?Ventana(recorrer,.04+.298*k,.136+.29*k,.298+.29*k,.437+.29*k):.0;
            for(int j:{-1,1}){
                D.Bola(base+LX(j*(.206+.111*abertura)),V(.191,.489,.46),0x5BA8CB,FRotator(12.*j*abertura,0.,0.),12);
            }
            for(int j=0;j<4;++j){
                const double t=Lim((recorrer-.054-.30*k-.023*j)*6.);
                const V v=base+V(.191*std::sin(3.*j)*std::abs(2.*t-1.),.409,.98+.097*j-2.08*t);
                Bola(v,.093,Agua,6);
            }
        }
        if(recorrer>0.&&recorrer<1.){
            const V pasada(s*(3.4+9.811*recorrer),.01,-1.781);
            Bola(pasada+LY(.47),.14,Dorado);Halo(pasada,.635,Dorado);
        }
    }
    for(int i=0;i<5;++i){
        const double a=Tau*i/5.-1.4;
        const V o(.646*std::cos(a),.636*std::sin(a),-1.75);
        const V fin=V(std::cos(a),std::sin(a),0.)*(.40+.186*sensor);
        D.Bola(o+V(0.,0.,.483),V(.379,.376,.668),i%2?0xA68DDA:0x8D6ABA,FRotator(-9.*std::cos(a),0.,4.),11);
        Linea(o+LZ(.13),fin-LZ(2.45),.277,i%2?0x8271B5:0x60589C,9);
    }
    for(int i=0;i<9;++i){
        const double t=S(q,.536+.017*i,.719+.018*i);
        const bool sale=i%4==0;
        const double r=sale?1.-t:t;
        const V v0=V(.41*std::sin(2.56*i),.962+.071*i,-.32+.044*i);
        const V v1=V(.32*std::sin(i),.786,-1.72),v2=V(1.27*std::cos(1.6*i),.502,-3.21-.04*i);
        if(q>.34)Bola(Arco(v0,v1,v2,r),.087,sale?0xE69AA6:Agua);
    }
    if(P()==146){
        Rotulo(V(2.77,.34,1.53),TEXT("Canal de calcio"),Lila,1,.23);
        Rotulo(V(-2.76,.46,1.87),TEXT("Calcio hacia el nervio"),Ion,-1,.66);
        Rotulo(V(-2.41,.03,4.73),TEXT("Terminal del axón"),Dorado,-1,.18);
    }else if(P()==147){
        Rotulo(V(.26,.395,1.74),TEXT("Vesícula"),Azul,-1,.23);
        Rotulo(V(.773,.48,-.58),TEXT("Acetilcolina"),Dorado,1,.29);
        Rotulo(V(-.68,.36,-1.63),TEXT("Receptor nicotínico"),Lila,-1,.77);
        Rotulo(V(.42,.573,-2.65),TEXT("Entrada neta de carga"),Agua,1,.81);
    }else{
        Rotulo(V(.17,.5,-1.56),TEXT("Receptor de placa"),Lila,-1,.25);
        Rotulo(V(4.7,.61,-2.03),TEXT("Canal de sodio"),Azul,1,.79);
        Rotulo(V(4.13,.214,-3.86),TEXT("Pliegue de membrana"),Azul,-1,.78);
        if(recorrer>.13)Rotulo(V(3.4+recorrer*9.81,.5,-1.77),TEXT("Frente eléctrico"),Dorado,1,.25);
    }
}

void FVisor::Triada()
{
    const bool bomba=P()==161;
    const double q=FaseTriada(P(),U()),z=S(Z(),.682,.883);
    const double avanzar=bomba?1.:S(q,.0,.346);
    const double activar=bomba?0.:Ventana(q,.246,.364,.68,.791);
    const double abrir=bomba?0.:Ventana(q,.351,.448,.738,.903);
    const double limpiar=bomba?S(q,.148,.852):0.;
    const V destino=bomba?V(3.66,.35,-2.7):(P()==151?V(.55,.45,-3.75):V(1.32,.13,.155));
    Cam.Definir(Mez(V(.0,.0,-.62),destino,z),L(14.43,bomba?6.42:7.82,z),-74.-29.*z,7.81+3.42*z,0.);
    NombrePlano(bomba?TEXT("Calcio de vuelta al retículo"):TEXT("La tríada en corte"),
        bomba?TEXT("Transporte activo por SERCA"):P()==151?TEXT("Señal luminosa de la aequorina"):TEXT("Un túbulo T y dos cisternas"),
        TEXT("Esquema 3D de acoplamiento  ·  La luz y los iones están ampliados"));
    // La luz del túbulo comunica con el exterior. No conecta con el interior del retículo.
    for(int s:{-1,1}){
        const V borde=V(10.5*s,.0,4.02);
        const V codo=V(2.71*s,.0,4.02),rampa=V(.788*s,0.,2.09),pie=V(.788*s,0.,-3.52);
        Bicapa(V(6.6*s,0.,4.02),7.75,.366,2);
        Ruta3(codo,V(1.18*s,.0,4.02),V(.788*s,0.,3.26),rampa,.247,0x75B8C2);
        Linea(rampa,pie,.247,0x75B8C2,10);
        for(int i=0;i<22;++i){
            const V o=Mez(rampa,pie,i/21.);
            if(std::abs(o.Z)<.742)continue;
            Bola(o+LX(.204*s),.116,0x7CA7CD,6);
            Bola(o-LX(.217*s),.126,0x88C6B8,6);
        }
        Ruta3(pie,V(.79*s,0.,-4.45),V(1.07*s,-1.33,-5.),V(1.12*s,-5.83,-5.32),.252,0x6BBAC2);
        if(!bomba&&avanzar<1.){
            const V pulso=avanzar<.55?Mez(borde,codo,avanzar/.55):avanzar<.772?
                Arco(codo,V(1.18*s,.0,4.02),V(.788*s,0.,3.26),rampa,(avanzar-.55)/.222):
                Mez(rampa,pie,(avanzar-.772)/.228);
            Bola(pulso+LY(.27),.236,Dorado);Halo(pulso,.548,Dorado);
        }
        // Cisternas abiertas al observador pero separadas de la invaginación.
        const V centro(4.58*s,-.126,-.242);
        D.Bola(centro-LY(.677),V(2.39,.927,2.67),0x5C5498,FRotator(-6.*s,0.,0.),23);
        const auto cur=[&](double t)->V{
            const double a=t*Tau;
            return centro+V(s*2.28*std::cos(a),.38,2.624*std::sin(a));
        };
        TArray<V> tubo;
        for(int i=0;i<=54;++i)tubo.Add(cur(i/54.));
        D.Tubo(tubo,.161,0x9B90C9,8);
        for(int j=0;j<60;++j){
            const V v=cur(j/60.);
            Bola(v+LY(.048),.123,j%2?0xB4ABD8:0x9485C8,6);
        }
        for(int j:{-1,1})Ruta3(centro+V(1.92*s,-.314,j*.91),V(7.2*s,-1.,j*1.02),
            V(8.92*s,-.24,j*1.6),V(11.51*s,-.4,j*1.81),.26,0x7267AE,10);
        for(int j=0;j<36;++j){
            const double r=std::sqrt(Azar(j+4)),a=Tau*Azar(j*71);
            const V q0=centro+V(s*1.968*r*std::cos(a),.437+.148*std::sin(j),2.32*r*std::sin(a));
            if((!bomba&&j<9&&q>.406)||(bomba&&j<8&&q<.64))continue;
            Bola(q0,.087+.048*Azar(j*3),Ion,6);
        }
        // Cav1.1 Detecta el campo en la membrana del túbulo. RyR1 pertenece al retículo.
        const V sensor=V(.93*s,.521,.106),canal=V(2.251*s,.543,.039);
        for(int i:{-1,1}){
            D.Bola(sensor+LZ(.313*i)+LX(activar*s*.128),V(.428,.433,.336),i<0?0xD7964A:0xEDB355,
                FRotator(activar*i*s*31.,.0,0.),14);
            const V punta=canal+V(-.359*s,.02,i*(.311+.127*abrir));
            D.Bola(punta,V(.572,.384,.339),i<0?0x588A97:0x70B6B1,FRotator(i*s*12.*abrir,.0,0.),14);
            D.Bola(canal+V(.081*s,.014,i*(.16+.175*abrir)),V(.43,.56,.197),0x4BA69C,FRotator(.0,.0,0.),12);
            Linea(punta,sensor+LZ(.286*i),.102,0x8ED0C4);
        }
        if(!bomba){
            for(int i=0;i<10;++i){
                const double paso=S(q,.353+.021*i,.64+.028*i);
                const V inicio=centro+V(s*(1.73*Azar(i)-1.21),.609,.98*std::sin(3.*i));
                const V salida=V(1.594*s,.922,.084);
                const V fin=V(s*(.501+4.59*Azar(6*i)),.849+.483*Azar(i+31),-4.346-1.864*Azar(33*i));
                const V punto=paso<.427?Arco(inicio,canal+LX(.218*s),salida,paso/.427):
                    Arco(salida,V(1.266*s,1.47,-.54),fin+LZ(.406),fin,(paso-.427)/.573);
                Bola(punto,.105*(1.-.58*S(q,.854,1.)),Ion);
            }
        }
        // SERCA se halla en la membrana del retículo, con sus dominios grandes en el citosol.
        const V serca=V(s*4.746,.676,-2.811);
        for(int j=0;j<6;++j){
            const double a=Tau*j/6.;
            const V dy=V(.302*std::cos(a),.244*std::sin(a),.0);
            Linea(serca+dy+LZ(.62),serca+dy-LZ(.794),.118,j%2?0x47A18E:0x73BDAF,8);
        }
        for(int i=0;i<3;++i){
            const V ad=serca+V((i-1)*s*(.586-.21*std::sin(limpiar*PiA)),.135-.26*(i==1),-.831-.19*i);
            D.Bola(ad,V(.5,.58,.61),i==0?0x46A790:i==1?0x6FB4C5:0x8497C0,
                FRotator(33.*limpiar+11.*i,9.,12.),14);
        }
        if(bomba){
            for(int j=0;j<2;++j){
                const double a=S(U(),.007+.05*j,.511+.062*j);
                const double b=S(U(),.47+.012*j,.797+.052*j);
                const V ext=V(s*(2.14+j*.74),1.12,-5.45+.4*j);
                const V oculta=serca+V((j-.5)*.3,.287,.0);
                const V final=centro+V((j-.5)*1.324,.874,-.043);
                const auto p0=Arco(ext,serca+V(-.86*s,.928,-.81),oculta,a);
                Bola(Mez(p0,final,b),.123,Ion);
            }
            const V adp=serca+V(-.44*s-.45*S(U(),.413,.764),1.03,-1.35-.515*S(U(),.552,.961));
            const double pos=S(U(),.266,.427),sol=S(U(),.694,.862);
            Nucleotido(adp,.354,.0,1.-pos);
            if(pos>0.){
                const V f=Mez(Mez(adp+LX(.335),serca+V(.27,.973,-.714),pos),serca+V(1.492,.921,-1.042),sol);
                Fosforilo(f,.38*pos,.073*T());
            }
        }
    }
    if(P()==151){
        const V detector=V(.15,1.36,-4.82);
        const double brillo=PulsoCa(q);
        for(int j=0;j<12;++j){
            const double a=Tau*j/12.;
            const V r=V(std::cos(a),.176*std::cos(3.*a),std::sin(a));
            Bola(detector+r*.437,.317,j%2?0x447AA8:0x6697BE);
            if(brillo>.122)Linea(detector+r*.877,detector+r*(.881+brillo*1.37),.023*brillo,0xAEF2FF,5);
        }
        Bola(detector,.46*brillo,0xB9FCFF);Halo(detector,.88*brillo,Ion);
        Rotulo(detector,TEXT("Aequorina"),Azul,-1,.72);
        Rotulo(V(2.63,1.,-4.35),TEXT("Calcio del citosol"),Ion,1,.79);
    }else if(bomba){
        Rotulo(V(4.745,.528,-2.68),TEXT("Bomba SERCA"),Agua,1,.71);
        Rotulo(V(4.24,1.01,-4.08),U()<.37?TEXT("ATP"):TEXT("ADP"),Dorado,-1,.76);
        Rotulo(V(4.72,.49,-.81),TEXT("Interior del retículo"),Lila,1,.19);
    }else{
        Rotulo(V(-.788,.21,1.424),TEXT("Túbulo T"),Azul,-1,.22);
        Rotulo(V(.947,.79,.055),TEXT("Sensor de voltaje"),Dorado,-1,.75);
        Rotulo(V(2.22,.784,.17),TEXT("Canal RyR1"),Agua,1,.73);
        Rotulo(V(4.5,.49,1.17),TEXT("Retículo"),Lila,1,.19);
    }
}

void FVisor::Regulacion()
{
    const bool rel=P()==162;
    const double z=S(Z(),.682,.889),q=rel?1.-U():U();
    const double calcio=S(q,.057,.296),rotar=S(q,.197,.526),toma=S(q,.431,.817);
    Cam.Definir(V(1.,.0,-.91),L(45.,24.4,z),-99.+24.*z,8.+11.*z,1.e-6);
    NombrePlano(TEXT("Control del filamento fino"),rel?TEXT("Disminuye el calcio libre"):TEXT("Se descubre el contacto"),
        TEXT("Hélice y movimiento ilustrativos  ·  Detalle de troponina en 1YTZ"));
    // Doble hélice larga de actina. Un par de pistas sobre el mismo filamento.
    auto radial=[](double a){return V(0.,std::cos(a),std::sin(a));};
    auto eje=[&](double x,double a,double r){return LX(x)+radial(a-x*Tau/71.5)*r;};
    const double ang=-.976+.764*rotar;
    for(int j=-17;j<=17;++j){
        const double x=j*2.75,a=PiA*j-x*Tau/71.5;
        const V centro=LX(x)+radial(a)*2.21;
        const V o=radial(a+1.56);
        const uint32 c=j&1?0x517DA3:0x509DAB;
        D.Bola(centro,V(2.65,2.33,2.38),c,FRotator(12.*std::sin(a),11.,7.),12);
        D.Bola(centro+o*.96-LX(.62),V(1.76,1.75,1.53),j&1?0x65A2BE:0x77BBBB,FRotator(-17.,2.,.0),9);
        D.Bola(centro+LX(1.28)-o*.74,V(1.4,1.76,1.52),j&1?0x6084AD:0x4289A6,FRotator(14.,13.,0.),9);
        D.Bola(centro+radial(a-.61)*1.96,V(1.28,.68,.79),rotar>.41?0xB7D6B1:0x9EA99F,FRotator(3.,0.,19.),8);
    }
    for(int j:{0,1}){
        const double cambio=ang+j*PiA;
        TArray<V> a,b;
        for(int i=0;i<=100;++i){
            const double x=L(-45.,45.,i/100.);
            a.Add(eje(x,cambio+.076*std::sin(.61*x),5.+.34*std::cos(.61*x)));
            b.Add(eje(x,cambio-.076*std::sin(.61*x),5.-.34*std::cos(.61*x)));
        }
        D.Tubo(a,.392,0xD16C64,8);D.Tubo(b,.382,0xFB9B77,8);
    }
    const V tin=eje(-5.12,ang,5.86),tca=tin+V(-1.,.597,2.57),tt=tin+V(-3.47,.39,.24);
    D.Bola(tin,V(1.93,1.19,1.34),0xA486C7,FRotator(-31.,0.,10.),13);
    D.Bola(tt,V(3.76,1.04,.788),0x9C6CAB,FRotator(25.,0.,0.),14);
    D.Bola(tca,V(1.61,1.44,1.46),0xDFB778,FRotator(17.,0.,0.),13);
    D.Bola(tca-V(1.635,.17,.77),V(1.36,1.21,1.18),0xD79568,FRotator(41.,0.,.0),12);
    for(int j:{-1,1}){
        const V ini=tca+V(5.12*j,.919,7.831-.91*j),dest=tca+V(.63*j,1.061,.971);
        const V ion=Arco(ini,tca+V(.88*j,1.55,3.73),dest,calcio);
        Bola(ion,.437,Ion);Halo(ion,.776,Ion);
    }
    const V meta=eje(4.66,-.61,5.22);
    const V cabeza=meta+V(1.52-1.63*toma,.38,-4.636+3.282*toma);
    D.Bola(cabeza,V(2.66,1.42,1.56),0xDA994E,FRotator(42.-15.*toma,0.,3.),15);
    D.Bola(cabeza+V(-.932,.88,-1.032),V(1.92,1.18,1.13),0xD3854D,FRotator(24.,0.,0.),13);
    Ruta3(cabeza-LZ(.18),cabeza+V(.5,.001,-2.36),V(9.,.618,-14.),V(12.,.11,-16.),.576,0xEDB46B);
    Rotulo(tca,TEXT("Troponina C"),Dorado,-1,.18);
    Rotulo(eje(11.,ang,5.27),TEXT("Tropomiosina"),Rosa,1,.29);
    Rotulo(cabeza,TEXT("Miosina"),Dorado,1,.81);
    Rotulo(eje(-12.3,-2.52,2.28),TEXT("Actina"),Azul,-1,.73);
}

void FVisor::Sarcomero()
{
    const auto& fib=M.Fibra;
    const double d=fib.Disco(),fin=fib.FinActina(),b=fib.MedioGrueso;
    const double z=S(Z(),.682,.857);
    const double h=L(2.48,1.38,z)+(fib.Largo-2.05)*.55;
    Cam.Definir(V(0.,-.067,.0),h,-71.-21.*z,11.-5.*z,.001);
    NombrePlano(TEXT("Entre dos discos Z"),P()==157?TEXT("Los filamentos se deslizan"):
        P()==158?TEXT("Longitud impuesta"):P()==159?TEXT("Superposición variable"):TEXT("Unidad de contracción"),
        TEXT("Longitudes axiales del modelo de rana  ·  Densidad y diámetros ilustrativos"));
    // Vecinos en profundidad para mostrar que el sustrato es una retícula 3D.
    // La longitud de cada filamento permanece constante en todas las posiciones del control.
    for(int fila=0;fila<4;++fila){
        const double y=.036-.066*fila;
        const bool detalle=fila==0;
        const double fase=(fila%2)*.031;
        for(int lado:{-1,1}){
            const double x=lado*d;
            const V eje(x,y,fase);
            Linea(eje-LZ(.373),eje+LZ(.373),.014,detalle?0xD4C1C3:0x978090,9);
            for(int j=-6;j<=5;++j){
                const V a=eje+LZ(.061*j),a1=a+LZ(.061);
                Linea(a-LX(.019),a1+LX(.019),.0067,0xA78199,5);
                Linea(a+LX(.019),a1-LX(.019),.0067,0xB69EAA,5);
                if(fila<3)Linea(a,a-LY(.066)+LZ(.031*(fila%2?-1.:1.)),.0054,0xB199AC,5);
            }
            if(detalle)Linea(eje+LZ(.396),eje-LZ(.396),.0065,0xECE0DA,7);
            if(fila==3){
                for(int j:{-1,1}){
                    Linea(eje+LZ(.366*j),eje+LZ(.366*j)+LY(.2),.0094,0xC49DAB,5);
                }
            }
        }
        const auto fino=detalle?0x72C5CC:fila==1?0x428194:0x35586B;
        const auto grueso=detalle?0xDCA051:fila==1?0x9D6950:0x725252;
        for(int j=-5;j<=5;++j){
            const V eje(0.,y,fase+j*.061);
            Linea(eje-LX(b),eje+LX(b),.0087,grueso,10);
            if(fila==0)Linea(eje-LX(.072),eje+LX(.072),.0091,0xC3804E,10);
            for(int lado:{-1,1}){
                const V inser=eje+LX(lado*(d-fib.MedioDisco))+LZ(.0305);
                const V punta=eje+LX(lado*fin)+LZ(.0305);
                Linea(inser,punta,.0047,fino,7);
                if(j==-5)Linea(inser-LZ(.061),punta-LZ(.061),.0047,fino,7);
                if(detalle){
                    Bola(inser,.0073,0xADDBDC,6);
                    Bola(punta,.00663,0xB5ECE7,6);
                    // Una selección de cabezas, con fases distintas. No se suman para
                    // presentar un valor de fuerza. La carga y la cinética no están ajustadas.
                    for(int k=0;k<13;++k){
                        const double xx=.096+.0563*k;
                        const auto a=eje+LX(lado*xx);
                        const double phi=Frac(.56*T()+Azar(k*41+j*8+lado*91));
                        const double ocupa=Ventana(phi,.05,.205,.525,.711)*S(xx-fin,-.002,.014);
                        const double giro=S(phi,.175,.531);
                        const double signo=(k+j)%2?1.:-1.;
                        const V codo=a+V(lado*.006,.007,.012*signo);
                        const V cabeza=codo+V(lado*L(.005,-.012,giro),.001,signo*(.004+.009*ocupa));
                        const auto col=ocupa>.57?0xFFE08A:0xBC713F;
                        Linea(a,codo,.0034,col,5);Linea(codo,cabeza,.0042,col,5);
                        if(ocupa>.39)Bola(cabeza,.00563,0xF3D486,6);
                    }
                }
            }
        }
        Linea(V(0.,y,-.326),V(0.,y,.347),.0064,detalle?0xC48960:0x815849,7);
    }
    // Puntos de anclaje externos, alejados de la textura de los filamentos.
    const double k=d-.025;
    for(int s:{-1,1}){
        const V a(s*d,.076,.391);
        Linea(a,a+LZ(.108),.0048,Agua);
        Bola(a+LZ(.11),.012,Agua,7);
        if(P()==157&&d>.998){
            const double pos=Lim(.806*std::sin(.93*T())+.364);
            const V p(s*(k-.25-.38*pos),.09,-.427);
            Linea(p,p+LX(.124*s),.005,Dorado);
            for(int j:{-1,1})Linea(p,p+LX(.043*s)+LZ(.022*j),.005,Dorado,6);
        }
    }
    Linea(V(-d,.076,.502),V(d,.076,.502),.0036,Agua);
    Rotulo(V(-d,.05,.183),TEXT("Disco Z"),Agua,-1,.18);
    Rotulo(V(d,.05,.183),TEXT("Disco Z"),Agua,1,.18);
    Rotulo(V(-.462,.06,-.122),TEXT("Miosina"),Dorado,-1,.78);
    Rotulo(V((k+fin)*.5,.057,-.212),TEXT("Actina"),Azul,1,.78);
}
void FVisor::Motor()
{
    const double q=FaseMotor(P(),U());
    D.Id=TEXT("m_motor");D.Frase=int(q);D.Fase=q-double(D.Frase);
    MotorDisponible=AstraMotorMiosina(D);
    if(!MotorDisponible){
        Plano=EPlano::Sarco;Sarcomero();
        Detalle=TEXT("No se encontró el archivo del motor molecular");return;
    }
    // El visor original de MYH7 conserva su cámara de detalle y su regla de 1 o 5 nm.
    // Una unidad del espacio local de miosina equivale a un cuarto de nanómetro.
    const double k=Primario()?1.:LogL(1.57,.66,S(Z(),.682,1.));
    Cam.Definir(D.CentroCam,D.DistanciaCam*.407*k,D.YawCam,D.PitchCam,.25e-6);
    for(const auto& a:D.Rotulos)Rotulo(a.Ancla,a.Texto,a.Color,a.Lado,Lim(.5-.091*a.Altura,.15,.86));
    NombrePlano(q<.93?TEXT("Miosina unida a actina"):q<1.75?TEXT("Entrada de ATP"):
        q<2.065?TEXT("Separación"):q<2.721?TEXT("Hidrólisis"):
        q<3.223?TEXT("Palanca preparada"):q<4.236?TEXT("Unión a actina"):
        q<5.21?TEXT("Movimiento de la palanca"):q<6.?TEXT("Salida de ADP"):
        q<6.95?TEXT("Reinicio del ciclo"):TEXT("Cabezas desfasadas"),
        TEXT("MYH7 cardíaca humana y sitio homólogo"),
        TEXT("PDB 8EFI, 8EFH, 37PY y 1FMW  ·  Transiciones recreadas"));
}
