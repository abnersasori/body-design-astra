// Laparoscopia. Se transforma la geometría 3D del atlas en la vista de la óptica
// y luego se acota al monitor. Las dos vistas comparten posición, lente y reloj.
namespace AstraQuirofano {
struct Endoscopio {
    V PuertoCM,Direccion,Punta,Mira,Objetivo,BaseCamara,SalidaCamara;
    Puntos CableCamara,CableLuz;
    double GiroLente,Avance,Vol;
    Endoscopio(int n,double u,double t,double vol){
        Vol=vol;PuertoCM=Puerto(vol);
        Avance=n==40?S(u,.015,.43):1.;
        const double entrar=n==40?S(u,.45,.94):1.;
        const double girar=n==42?S(u,.12,.88):n>42?1.:0.;
        GiroLente=girar;
        const double angulo=L(-.115,.335,girar)+.022*std::sin(t*1.55);
        Direccion=V(angulo*entrar,-.408*entrar,-1.).GetSafeNormal();
        Punta=PuertoCM+Direccion*L(-7.64,8.32,Avance);
        Objetivo=L(V(-2.11,-10.7,22.15),V(6.34,-8.58,19.39),girar);
        Mira=(Objetivo-Punta).GetSafeNormal();
        BaseCamara=Punta-Direccion*27.1;
        SalidaCamara=BaseCamara-Direccion*10.37;
        const V conector=Ins+V(12.9,6.58,-23.49);
        CableCamara=Curva({SalidaCamara,SalidaCamara-Direccion*3.12,SalidaCamara+V(1.72,1.0,6.63),
            V(13.6,.8,56.73),V(19.,-8.,37.),V(32.,-12.1,25.6),V(48.,-13.9,19.6),V(55.,-23.06,17.12),conector+Y*2.,conector},6);
        const V conectorLuz=Ins+V(-12.9,6.58,-23.49);
        const V izq=BaseCamara-X*3.61;
        CableLuz=Curva({izq,izq-X*3.11,izq+V(-4.1,-.47,-4.27),V(-9.34,-9.02,35.45),V(8.8,-15.2,31.71),V(22.8,-22.32,26.36),conectorLuz+Y*4.,conectorLuz},7);
    }
};
static void CampoOptico(D& e,const Endoscopio& cam,bool mano,bool exterior=true){
    const V d=cam.Direccion,p=cam.Punta,b=cam.BaseCamara;
    if(exterior){
        const V o=cam.PuertoCM;
        // La óptica pivota en el plano de la piel. Se gira también la cánula con su sello.
        auto& g=e.Piel[0];const int i=g.V.Num();
        Canula(e,o,false);
        const FQuat giro=FQuat::FindBetweenNormals(-Z,d);
        for(int k=i;k<g.V.Num();++k){g.V[k]=o+giro.RotateVector(g.V[k]-o);g.N[k]=giro.RotateVector(g.N[k]);}
        const auto cable=LineaGas(cam.Vol);const V nuevo=o+giro.RotateVector(CentroConexion(cam.Vol)-o);
        Puntos tub;
        for(int k=cable.Num()-10;k<cable.Num();k++)tub.Add(cable[k]+(nuevo-cable.Last())*S(k,cable.Num()-10.,cable.Num()-1.));
        e.Tubo(tub,.314,0xB4CED5,12);
    }
    // En el corte interno termina la representación en el plano de la pared.
    // No dejar el cable del cabezal atravesando la ventana de observación.
    Eje(e,exterior?b:cam.PuertoCM-d*.74,p,.419,0xADB7B5,24);
    const V normal=-cam.Direccion;
    for(int i=1;i<=7;i++)Aro3(e,p+normal*(1.22*i),normal,.415,.024,i%5?0x627C86:0x26434E,24,6);
    Eje(e,p-normal*.018,p+normal*.63,.451,GrisAzul,22);
    Eje(e,p-normal*.023,p,.299,0x163842,24);
    Aro3(e,p-normal*.031,normal,.342,.049,0xFEF2C6,24);
    if(!exterior)return;
    Eje(e,b,b-X*3.73,.637,0x52606C,16);
    Eje(e,b-X*2.4,b-X*3.93,.772,0x424C59,16);
    const Base cabeza(b,normal,V(0.,1.,0.));
    Torneado(e,cabeza,{{-.81,.35},{-.7,.94},{.32,1.45},{.93,1.47},{1.3,1.9},{3.12,1.9},{3.3,1.63},{7.7,1.63},{8.42,1.59},{9.93,.69},{10.45,.62},{10.45,.21}},0xC1D1D3,28);
    for(int i=0;i<5;i++)Aro3(e,cabeza(1.46+.296*i),normal,1.926,.161,0x267882,24,6);
    for(int i=0;i<3;i++){
        Eje(e,cabeza(4.2+i*1.47,0.,1.44),cabeza(4.2+i*1.47,0.,1.86),.52,i==0?Turquesa:GrisAzul,14);
    }
    Aro3(e,cabeza(8.2),normal,1.621,.131,0x37637A);
    e.Tubo(cam.CableLuz,.421,0xCBD5D7,12);
    e.Tubo(cam.CableCamara,.343,0x435964,12);
    if(mano)Guante(e,Base(cabeza(5.68),d,X),true);
}
static void AbdomenAbierto(D& e,const Anatomia& a,bool fino,bool todos=true){
    a.Pieza(e,2055);a.Pieza(e,2056);a.Intestino(e,todos);
    Gaster(e,a,fino);a.Higado(e);
}
static void Lente(D& e,const Endoscopio& cam,const Anatomia& a,bool amplia){
    // Proyección de cámara en perspectiva. La profundidad de cada triángulo en el
    // interior de la pantalla conserva la oclusión. La imagen es del modelo, no clínica.
    M& g=e.Piel[0];const int i0=g.V.Num(),t0=g.I.Num();
    AbdomenAbierto(e,a,amplia,false);
    const V f=cam.Mira,r=(Z^f).GetSafeNormal(),arr=(f^r).GetSafeNormal();
    const double focal=amplia?23.5:21.62;
    const V mitad=Torre+Y*3.07;
    TArray<uint8> clip;clip.Reserve(g.V.Num()-i0);
    for(int i=i0;i<g.V.Num();++i){
        const V dif=g.V[i]-cam.Punta;
        const double z=dif|f,x=focal*(dif|r)/FMath::Max(z,.095),h=focal*(dif|arr)/FMath::Max(z,.095);
        const double w=(x*x+h*h)/(22.34*22.34);
        const double lambert=FMath::Max(0.,double(g.N[i]|-dif.GetSafeNormal()));
        const double atenuar=FMath::Clamp(1.36-.55*w,.21,1.18)*FMath::Clamp(2.18-.123*z,.24,1.38);
        const double luz=atenuar*(.45+.77*lambert);
        const double brillo=.41*std::pow(lambert,24.)*FMath::Min(atenuar,1.);
        g.C[i]=Mez(Ton(g.C[i],luz),C(0xFFE7D5),brillo);g.C[i].A=227;
        clip.Add(uint8((x<-22.5?1:x>22.5?2:0)|(h<-12.52?4:h>12.52?8:0)|(z<.28?16:0)));
        g.V[i]=mitad+V(FMath::Clamp(x,-22.5,22.5),.281*FMath::Clamp(1.-z/26.,0.,1.),FMath::Clamp(h,-12.52,12.52));
        g.N[i]=(Y*.81+Z*.19+g.N[i]*.103).GetSafeNormal();
    }
    int out=t0;
    for(int i=t0;i<g.I.Num();i+=3){
        const int j0=g.I[i],j1=g.I[i+1],j2=g.I[i+2];
        const auto c0=clip[j0-i0],c1=clip[j1-i0],c2=clip[j2-i0];
        if((c0&c1&c2)||((c0|c1|c2)&16))continue;
        g.I[out++]=j0;g.I[out++]=j1;g.I[out++]=j2;
    }
    g.I.SetNum(out,EAllowShrinking::No);
}
}


namespace AstraQuirofano {
// Labios de los dos puertos en el corte del modelo. Tanto la luz como el
// sello y la porción interna de cada vaina pivotan con su propio instrumento.
static void VainaInterior(D& e,V o,V d,bool optica){
    const double ri=optica?.518:.279,re=optica?.666:.358;
    const V fin=o+d*(optica?5.81:5.16);
    Hueco(e,o-.44*d,fin,re,ri,0x99AEB4,false,true,24);
    Hueco(e,fin-.24*d,fin+.018*d,re+.033,ri,0x416579,false,true,24);
    Hueco(e,o-.33*d,o+.07*d,re*1.38,ri,0x326F77,false,true,24);
    Hueco(e,o+.08*d,o+.23*d,re*1.19,ri,0xC0CED0,false,true,24);
    for(int k=0;k<4;k++){
        const V p=o+d*(.58+k*.263);
        Aro3(e,p,d,re,.039,0x566F79,24,5);
    }
    // Solo el canto del recorte, sin bloques cilíndricos que oculten las puntas.
    for(int j=0;j<3;j++){
        const double x=1.83+.119*j;
        Hueco(e,o+d*x,o+d*(x+.119),re+.22,re+.009,
              j==0?0xC28663:j==1?0xDCAC69:0xCB8C76,false,true,24);
    }
}
// El plano expositivo corta la pared por los dos ejes. Se conserva la
// franja posterior entre ambos apoyos y la mitad anterior queda abierta.
static void FranjaPuertos(D& e,V izq,V der,double vol){
    const double pendiente=(der.Y-izq.Y)/(der.X-izq.X);
    auto perfil=[&](double i,double j,double profundidad){
        const double x=L(-16.,14.,i),f=(x-izq.X)/(der.X-izq.X);
        const double dx=x-FMath::Clamp(x,izq.X,der.X);
        const double y=L(izq.Y,der.Y,FMath::Clamp(f,0.,1.))+pendiente*dx/(1.+.29*dx*dx);
        const double muesca=.69*G((x-izq.X)/.63)+1.13*G((x-der.X)/.94);
        const double z=L(izq.Z,der.Z,FMath::Clamp(f,0.,1.))-.028*dx*dx;
        return V(x,y-muesca-j*4.62,z+profundidad+.12*std::sin(x*1.26)*j
                 +j*(Nivel(x,y-4.62*j,vol)-Nivel(x,y,vol)));
    };
    const double limites[]={-.2,-.048,.172,.247};
    const uint32 colores[]={0xC88870,0xDFAB61,0xCB8B68};
    for(int k=0;k<3;k++){
        Tela(e.Piel[0],104,4,[&](double i,double j){return perfil(i,0.,L(limites[k],limites[k+1],j));},
             [&](double i,double j,V p){return Ton(C(colores[k]),.88+.08*std::sin(6.1*p.X)+.11*j);},true);
    }
    for(int k:{0,3})Tela(e.Piel[0],104,13,[&](double i,double j){return perfil(i,j,limites[k]);},
        [&](double i,double j,V p){return Ton(C(k?0xC68B6D:0xBE806D),.82-.29*j);},k==3);
}
static void PinzaApoyo(D& e,V extremo,V origen,double abrir){
    // Eje, articulación y mordazas fenestradas. La pinza acompaña el tejido elevado.
    const V d=(extremo-origen).GetSafeNormal();
    const Base b(extremo-d*2.31,d);
    Eje(e,origen,b.o,.241,0xA9BDBE,18);
    Eje(e,b(-.57),b(.23),.314,0x728A95,18);
    Eje(e,b(0.,-.344),b(0.,.344),.204,0x4A5B64,16);
    Eje(e,b(0.,-.35),b(0.,.35),.124,0xD0D7D0,16);
    for(double lado:{-1.,1.}){
        const V a=b(.19,0.,lado*.087),z=extremo+b.ez*(lado*(.108+.51*abrir));
        for(double cruz:{-1.,1.}){
            const V s=b.ey*(cruz*.14);
            e.Tubo(Curva({a,L(a,z,.27)+s,L(a,z,.86)+s,z},5),.069,0x83949A,9);
            for(int j=2;j<8;++j){
                const V punto=L(a,z,j/8.)+s;
                Eje(e,punto,punto-b.ez*(lado*.098),.049,0xCFD5D2,6,.024);
            }
        }
    }
}
static Cam Grapadora(D& e,const Anatomia& a,double u){
    // Corte longitudinal didáctico en el tramo 28,92–32,18 de la línea del
    // atlas. El espesor se amplía para leer la acción de las dos ramas.
    auto linea=[&](double z){return a.Ubicar(V(XLinea(z),YLinea(z),z));};
    const V inicio=linea(28.92),fin=linea(32.18);
    const Base b(inicio,fin-inicio,Z);
    const double largo=(fin-inicio).Size();
    const double cierre=S(u,.195,.553),avance=S(u,.548,.704);
    const double liberar=S(u,.707,.792),retiro=S(u,.757,.958);
    const double ang=.281*(1.-cierre)+.161*liberar;
    const double retro=-1.28*largo*retiro;
    auto& g=e.Piel[0];const int primero=g.V.Num();
    // El vástago se prolonga por detrás de la bisagra. La cara de corte
    // mira a +Y local, perpendicular al eje del cartucho.
    const V pivote(retro,0.,0.);
    Barril(e,pivote+V(-13.8,-2.6,2.96),pivote-.81*X,.529,0xA8BABD);
    Barril(e,pivote-1.21*X,pivote+.075*X,.549,0x506B77);
    Eje(e,pivote-.621*Y,pivote+.621*Y,.289,0xBFCED1,24);
    for(double signo:{-1.,1.}){
        Disco(g,pivote+.627*signo*Y,signo*Y,.17,0x38505C,18);
        const V d=V(1.,0.,signo*ang).GetSafeNormal();
        const Base rama(pivote+signo*.359*Z,d,Z);
        const int desde=g.V.Num();
        Bisel(e,V(.49*largo,0.,0.),V(.53*largo,.444,.168),.104,signo>0?0xA2B5BE:0x246484);
        Bisel(e,V(.513*largo,0.,-.165*signo),V(.487*largo,.421,.052),.036,signo>0?0xE4E5D9:0x89B7C2);
        Bisel(e,V(.515*largo,.441,0.),V(.426*largo,.014,.043),.012,0x274351,1);
        for(int j=0;j<10;++j){
            const double x=largo*(.102+.086*j);
            e.Caja(V(x,.459,.008),V(.012,.009,.062),0x9DB9C0);
        }
        Bisel(e,V(largo*(.082+.823*avance),.474,.0),V(.083,.029,.082),.023,Turquesa);
        Giro(g,desde,rama);
    }

    // El corte expone la pared anterior y la posterior. La distancia a cada
    // cara de apoyo depende de la misma apertura que mueve las mordazas.
    auto separacion=[&](double x){return .054*S(avance*largo-x,-.09,.08);};
    auto espesor=[&](double x){
        const double apoyo=.142+.281*(1.-cierre)*x;
        return FMath::Min(.655,apoyo)+.163*S(x,largo,largo+.79);
    };
    for(double lado:{-1.,1.})for(double signo:{-1.,1.}){
        auto pared=[&](double x,double y,double capa){
            const double h=espesor(x);
            const double surco=.013*std::sin(8.6*x+2.1*y)*std::sin(UE_DOUBLE_PI*capa);
            const double pliegue=.067*std::cos(5.3*x+.45*y)*S(x,largo-.14,largo+.64);
            const double luz=FMath::Max(0.,h-.326)*.92;
            const double libre=S(x,largo,largo+2.43);
            return V(x,lado*L(separacion(x),.395+1.55*libre,y),
                     signo*(L(luz,h,capa)+surco+pliegue+.29*libre*y*y));
        };
        // En la cara externa los pliegues desaparecen al quedar bajo el metal.
        auto posicion=[&](double i,double j,double k){return pared(L(.106,largo+5.35,i),j,k);};
        Tela(g,86,9,[&](double i,double j){return posicion(i,j,1.);},
             [&](double i,double j,V p){
                const double color=.84+.07*std::sin(7.4*p.X+3.62*p.Y)+.04*std::cos(21.*p.X);
                return Ton(C(0xDE8872),color+.12*j);
             },lado!=signo);
        Tela(g,86,9,[&](double i,double j){return posicion(i,j,.0);},
             [&](double i,double j,V p){return Ton(C(0x9B4841),.88+.094*std::sin(13.*p.X));},lado==signo);
        for(int borde:{0,1}){
            Tela(g,86,12,[&](double i,double j){return posicion(i,double(borde),j);},
                 [&](double i,double j,V p){
                    const FColor paredColor=Mez(C(0xA93F43),C(0xEEA584),S(j,.04,.92));
                    return Ton(paredColor,.78+.38*G((j-.43)/.104)+.16*G((j-.84)/.07)+.056*std::sin(27.*p.X+j));
                 },(lado==signo)==(borde==1));
        }
        for(int extremo:{0,1}){
            Tela(g,9,8,[&](double i,double j){return posicion(double(extremo),i,j);},
                 [&](double i,double j,V p){return Ton(C(0xC36F5C),.68+.34*j);},
                 (lado==signo)!=(extremo==1));
        }
    }
    // Dos hileras esquemáticas por labio. Los puentes siguen la separación
    // del tejido y se forman a medida que pasa la corredera.
    for(int k=0;k<10;k++)for(int fila=0;fila<2;fila++){
        const double x=.28+k*.318+fila*.144;
        const double f=S(avance*largo,x-.075,x+.083);
        if(f<=.001)continue;
        for(double lado:{-1.,1.}){
            auto p=[&](double delta,double z){
                const double s=x+delta;
                return V(s,lado*(separacion(s)+.068+fila*.094),z);
            };
            const double alto=.023+.14*f;
            e.Tubo({p(.047,-alto),p(.0,-alto),p(0.,alto-.014),p(.018,alto),
                    p(.137,alto),p(.154,alto-.014),p(.154,-alto),p(.106,-alto)},.021,0xE0E3DC,7);
        }
    }
    Giro(g,primero,b);
    const double x=largo*.738;
    if(u<.691){
        e.Rotulo(b(retro+x,.448,.359+ang*x),TEXT("Rama superior"),-1,.58,Azul);
        if(u<.348)e.Rotulo(b(retro+x,.448,-.359-ang*x),TEXT("Rama inferior"),1,-.39,Verde);
        else e.Rotulo(b(x,.396,.061),u<.516?TEXT("Paredes en contacto"):TEXT("Pared comprimida"),1,-.43,Coral);
    }else if(u<.827){
        e.Rotulo(b(retro+largo*(.082+.823*avance),.474,.359+ang*largo*.905),TEXT("Apertura de las ramas"),-1,.47,Azul);
    }else{
        e.Rotulo(b(2.255,.122,.163),TEXT("Filas de grapas"),-1,.48,Perla);
        e.Rotulo(b(2.591,-.216,.163),TEXT("Segundo borde"),1,-.34,Azul);
    }
    const Cam perfil{b(.565*largo,0.,-.11),5.23,-172.,7.4};
    const Cam tacto{b(.567*largo,0.,-.038),3.47,-174.,11.};
    const Cam detalle{b(.627*largo,.0,.035),2.17,-136.,69.};
    return Via(Via(perfil,tacto,S(u,.061,.51)),detalle,S(u,.701,.974));
}
static Cam VistaInstrumentos(D& e,Toma& q,int n,double u,double t){
    const double vol=n==23?1.:Control(n,u).Vol;
    Endoscopio cam(n,u,t,vol);
    Anatomia a;a.Mesa=true;a.Tiempo=t;
    a.Retraer=n==42?.18+.46*cam.GiroLente:n==43?.59:n==44?.59+.382*S(u,.621,.92):n>=45?.972:.19;
    const V punto=a.Ubicar(V(6.82,8.41,30.77)),lateral=a.Ubicar(V(-2.41,8.2,31.+a.Retraer*3.5));
    if(n==43){
        AbdomenAbierto(e,a,true);
        e.Rotulo(lateral,TEXT("Hígado"),-1,1.41,Oro);
        e.Rotulo(punto,TEXT("Estómago"),1,-.6,Coral);
        e.Rotulo(a.Ubicar(V(4.81,8.99,29.24)),TEXT("Vasos superficiales"),-1,-1.62,Verde);
        return Via({V(1.84,-9.12,18.),18.11,-91.,61.},{V(3.31,-9.46,19.03),13.48,-102.,56.},S(u,.01,.76));
    }
    if(n==44){
        const double entrar=S(u,.395,.575),cerrar=S(u,.552,.637);
        const V mano=PielP(-7.6,-5.36,vol);
        // Vértice de la pieza hepática 1544 con la misma retracción de Anatomia::Pieza.
        const V borde(-.868,9.077,30.659);
        const double levantar=a.Retraer*S(borde.X,-10.,.23);
        const V apoyo=a.Ubicar(borde+V(0.,.84,3.6)*levantar);
        const V eje=(apoyo-mano).GetSafeNormal();
        const V coger=apoyo-eje*(1.65*(1.-entrar)+.041);
        AbdomenAbierto(e,a,true);
        CampoOptico(e,cam,false,false);
        FranjaPuertos(e,mano+eje*2.,cam.PuertoCM+cam.Direccion*2.,vol);
        VainaInterior(e,cam.PuertoCM,cam.Direccion,true);
        VainaInterior(e,mano,eje,false);
        PinzaApoyo(e,coger,mano-eje*.74,.66*(1.-cerrar));
        if(u>.394)e.Rotulo(coger,TEXT("Pinza de apoyo"),-1,.58,Azul);
        if(u<.755)e.Rotulo(cam.Punta,TEXT("Óptica"),1,1.57,Verde);
        if(u>.308&&u<.58)e.Rotulo(mano+eje*3.37,TEXT("Segundo puerto"),-1,1.46,Perla);
        if(u>.7)e.Rotulo(apoyo-Y*.28,TEXT("Borde del hígado"),1,1.51,Oro);
        e.Rotulo(punto,TEXT("Estómago"),1,-1.64,Coral);
        return Via({V(-.81,-7.4,25.54),20.8,-73.,14.},{V(1.04,-10.43,21.05),13.62,-61.,23.},S(u,.147,.878));
    }
    if(n==45||n==46){
        a.Plegado=n==46?1.:L(.32,1.,S(u,.02,.69));
        a.Separa=n==45?.0:.79*S(u,.326,.918);
        if(n==45)return Grapadora(e,a,u);
        AbdomenAbierto(e,a,true,false);
        // El extremo sigue un vértice de 3058 desde antes de la separación.
        // La pinza permanece en el campo. No se representa la extracción.
        const V asir=a.Ubicar(a.Corte(V(8.474,7.333,32.084),true));
        const V acceso=PielP(13.21,3.75,vol);
        const V direccion=(asir-acceso).GetSafeNormal();
        PinzaApoyo(e,asir-.041*direccion,acceso-.65*direccion,.41*(1.-S(u,.051,.287)));
        VainaInterior(e,acceso,direccion,false);
        const V izq=a.Ubicar(a.Corte(V(8.282,7.762,30.227),true));
        const V v=a.Ubicar(a.Corte(V(2.295,8.77,30.157),false));
        if(u>.386)e.Rotulo(v,TEXT("Manga gástrica"),-1,.59,Verde);
        if(u>.526)e.Rotulo(izq,TEXT("Porción que se retira"),1,-.93,Coral);
        if(u>.346)e.Rotulo(asir,TEXT("Sujeción"),1,1.2,Azul);
        const V linea=a.Ubicar(V(XLinea(29.38),YLinea(29.38),29.38));
        if(u<.67)e.Rotulo(linea,TEXT("Grapas"),1,-1.6,Perla);
        else e.Rotulo(a.Ubicar(V(-5.21,4.37,27.52)),TEXT("Duodeno"),-1,-.16,Oro);
        const V relevo=a.Ubicar(V(XLinea(30.96),YLinea(30.96),30.96));
        return Via({relevo,5.42,-136.,69.},{V(4.71,-9.36,16.62),19.74,-94.,64.},S(u,.0,.79));
    }
    FondoSala(e);TelaMesa(e,vol,false);PielSana(e,vol);Cabeza(e,false);
    GasSala(e,q,n,u,t,vol,false);
    CampoOptico(e,cam,true);
    if(cam.Avance>.62)Lente(e,cam,a,n==42);
    const Cam mesa{V(3.,-3.,34.31),49.41,-106.,19.};
    const Cam monitor{Torre,34.28,-90.,-1.15};
    if(n==23){
        e.Rotulo(cam.BaseCamara-cam.Direccion*4.57,TEXT("Mano enguantada"),-1,2.,Azul);
        e.Rotulo(cam.PuertoCM-cam.Direccion*10.,TEXT("Óptica"),1,.20,Oro);
        e.Rotulo(cam.PuertoCM,TEXT("Puerto"),-1,-.48,Verde);
        return Via({V(-2.66,-2.7,42.),54.,-119.,16.},{V(-.08,1.,37.13),36.,-81.,18.},S(u,.18,.91));
    }
    if(n==40){
        e.Rotulo(cam.PuertoCM+2.*Z,TEXT("Punto de apoyo"),-1,-1.1,Verde);
        e.Rotulo(cam.Punta-cam.Direccion*16.,TEXT("Laparoscopio"),1,.82,Azul);
        Marcador(e,cam.PuertoCM+Z*.79,Y,2.28,t,Verde);
        return Via({cam.PuertoCM+Z*8.4,22.16,-134.,18.},mesa,S(u,.37,.97));
    }
    if(n==41){
        const double f=S(u,.31,.94);
        const V puntoCable=En(cam.CableCamara,f);
        if(u<.40)e.Rotulo(cam.BaseCamara,TEXT("Cabezal"),-1,1.,Azul);
        if(u<.83){
            e.Rotulo(puntoCable,TEXT("Señal de imagen"),1,1.6,Verde);
            Flechas(e,cam.CableCamara,t*.26,.697,Verde,5);
        }else e.Rotulo(Torre,TEXT("Monitor"),1,.51,Verde);
        const Cam inter{V(28.2,-20.,41.8),71.1,-110.,8.};
        return Via(Via({cam.BaseCamara,34.5,-109.,14.},inter,S(u,.15,.68)),monitor,S(u,.68,.999));
    }
    q.Texto(Torre+V(-20.,4.2,10.59),TEXT("ÓPTICA    /    RECONSTRUCCIÓN"),Verde,11.6,0);
    if(n==42&&u<.57)e.Rotulo(Torre+V(-2.,4.,.35),TEXT("Hígado"),-1,.73,Oro);
    else e.Rotulo(Torre+V(4.,4.,-.18),TEXT("Estómago"),1,-1.,Coral);
    return Via(monitor,{Torre,29.62,-90.,.01},S(u,.0,.47));
}
}
