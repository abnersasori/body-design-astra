// Este archivo se incluye dentro del visor de los mapas de la ATPasa.
#include "AstraContactosATP.inl"

static const FConjuntoATP& Grupo(const S& s){
    constexpr int base[]={0,3,6,8};
    return ConjuntosATP[base[s.MapaBomba]+s.IonBomba];
}
static V CentroAtomo(const FConjuntoATP& g,int n){
    const auto& q=AtomosATP[g.Inicio+n];return V(q.X,q.Y,q.Z);
}
static FString RotuloAtomo(const FConjuntoATP& g,int n){return AtomosATP[g.Inicio+n].Leyenda;}
static void VerEntorno(S& s,FAstraAtlas& a,D& d){
    const auto& g=Grupo(s);
    const bool ligando=s.MapaBomba==3;
    const int sitio=FMath::Clamp(s.VecinoBomba+1,1,g.Centros-1);
    constexpr uint32 pal[]={0x64BEB6,0x748AF8,0xF55742,0xFFD333,0xFF9635,0xB9E983,0x58CDF4,0xB58BF0};
    constexpr double rcov[]={.76,.71,.66,1.05,1.07,1.41,1.66,2.03};
    const double esc=.84;
    const V ion=CentroAtomo(g,0),seleccion=CentroAtomo(g,sitio);
    const double dist=V::Dist(ion,seleccion);
    auto& e=a.E;
    // Las esferas no codifican radios atómicos. Los cilindros sencillos ayudan a leer
    // el esqueleto de cada residuo. No asignan orden de enlace ni coordinación.
    for(int j=0;j<g.Cuenta;++j){
        const auto& t=AtomosATP[g.Inicio+j];
        const V q=CentroAtomo(g,j);
        const bool principal=j<g.Centros;
        const int k=t.Elemento;
        const double radio=j==0&&!ligando?.63:j==sitio||j==0?.373:principal?.308:k==3||k==4?.358:.222;
        const uint32 tono=pal[k];
        e.Bola(q*esc,V(radio*esc),tono,FRotator::ZeroRotator,principal?18:12);
        if(k>4)continue;
        for(int h=0;h<j;++h){
            const auto& u=AtomosATP[g.Inicio+h];
            if(u.Res!=t.Res||u.Elemento>4)continue;
            const V otro=CentroAtomo(g,h);
            const double largo=V::Dist(q,otro);
            if(largo<.84||largo>rcov[k]+rcov[u.Elemento]+.235)continue;
            const V medio=(q+otro)*(.5*esc);
            e.Tubo({otro*esc,medio},.105*esc,pal[u.Elemento],10);
            e.Tubo({medio,q*esc},.105*esc,tono,10);
        }
    }
    for(int j=0;j<g.Centros;++j){
        const V q=CentroAtomo(g,j);
        const uint32 tinte=j==sitio?Ambar:j==0?Celeste:Coral;
        s.Marcar(d,RotuloAtomo(g,j),q*esc,tinte);
    }
    const V direccion=(seleccion-ion).GetSafeNormal();
    const int tramos=ligando?8:5;
    const double ini=ligando?.46:.69,fin=dist-.39;
    for(int j=0;j<tramos;++j){
        auto r=[&](double f){return (ion+direccion*FMath::Lerp(ini,fin,(j+f)/tramos))*esc;};
        e.Tubo({r(.08),r(.73)},.044*esc,Ambar,9);
    }
    s.DistanciaVecino=dist;
    const V centro=ligando?.5*(ion+seleccion):ion;
    const double alcance=ligando?15.7:12.9;
    s.Localizar(a,d,centro*esc,(alcance+.7)*esc,alcance*esc,double(g.Az),double(g.Elevacion));
    s.Fuente=FString(TEXT("RCSB PDB   /   "))+Ids[s.MapaBomba]+TEXT("    ·    Cadena A    /    Posiciones del modelo");
    s.Dibujo(a,d,ligando?TEXT("El bolsillo de la bomba"):TEXT("Entorno del ion en la proteína"),TEXT("MODELO    /    Å"),1.13);
    s.Registro(RotuloAtomo(g,0)+TEXT("   ·   ")+RotuloAtomo(g,sitio),Num(dist,2),TEXT("Å"),
        ligando?TEXT("La regla mide entre el oxígeno de Asp376 y el fósforo terminal del análogo. La estructura captura una preparación. No permite observar por sí sola la transferencia."):
        TEXT("El rojo identifica oxígenos. La línea discontinua es una regla. Elegí un vecino y girá el modelo. La distancia por sí sola no confirma la identidad del ion."));
    s.TipoPlano=TEXT("alv_entorno");s.Segmentos=g.Cuenta;
}
static void ListaDeContactos(const S& s,P& p,double x,double y,double w,double h){
    const auto& g=Grupo(s);
    const bool ligando=s.MapaBomba==3;
    const V ion=CentroAtomo(g,0);
    p.Txt(x,y+4.,ligando?TEXT("DISTANCIA ENTRE DOS CENTROS DEL MODELO"):TEXT("DISTANCIAS DESDE EL CENTRO DEL ION"),12.3,Menta,true,w-126.);
    p.Txt(x+w-123.,y+4.,FString(TEXT("PDB  "))+Ids[s.MapaBomba],12.,Texto2,true,123.,2);
    double alto=FMath::Clamp((h-100.)/4.,35.,53.);
    if(ligando)alto=59.;
    for(int j=1;j<g.Centros;++j){
        const double yy=y+32.+(j-1)*alto;
        const double v=V::Dist(ion,CentroAtomo(g,j));
        const auto cod=TEXT("ver.ox.bomba.vecino.")+FString::FromInt(j-1);
        const bool sel=s.VecinoBomba+1==j;
        p.Caja(x,yy,w,alto-4.,Encima(p,x,yy,w,alto-4.)?0x183F51:sel?Hoja2:Hoja1);
        if(sel)p.Caja(x,yy,3.,alto-4.,Ambar);
        const auto tono=sel?Ambar:Celeste;
        p.Txt(x+13.,yy+alto*.5-12.,RotuloAtomo(g,j),13.1,sel?Blanco:Texto2,true,w*.347-16.);
        const double l=x+w*.36,ancho=w*.448;
        p.Caja(l,yy+alto*.5-4.,ancho,3.,Trazo);
        p.Caja(l,yy+alto*.5-4.,ancho*v/5.,3.,tono);
        Punto(p,l+ancho*v/5.,yy+alto*.5-2.5,4.35,tono);
        p.Txt(x+w*.81,yy+alto*.5-13.,Num(v,2)+TEXT(" Å"),14.,tono,true,w*.19-13.,2);
        p.Hit(x,yy,w,alto-4.,cod);
    }
    if(ligando){
        p.Txt(x,y+109.,TEXT("Pγ   /   Fósforo del grupo terminal de ATPγS"),13.4,Ambar,true,w);
        p.Txt(x,y+138.,TEXT("Oδ2   /   Oxígeno de la cadena lateral de Asp376"),13.4,Coral,true,w);
    }
    const FString pie=ligando?TEXT("Los tamaños y colores son convenciones de dibujo. Las coordenadas provienen de 7E21."):
        TEXT("Se muestran los cuatro oxígenos más próximos de residuos distintos o aguas de la cadena A. Las barras usan la misma escala de 0 a 5 Å.");
    p.Parrafo(x,y+h-61.,w,pie,13.2,Texto2,3);
}

