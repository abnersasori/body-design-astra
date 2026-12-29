// Guía integrada. Los datos de cada comparación y sus límites pertenecen al mismo paso.
static FCapitulo Capitulo(int paso)
{
    switch(paso)
    {
    case 31:return {TEXT("Dónde nace un glóbulo rojo"),TEXT("Ubicá la pala ancha del coxal. En sus espacios internos hay médula roja, donde maduran los precursores de la sangre."),TEXT("Pelvis"),TEXT("Ilion"),TEXT("Médula"),.12,.455,.936};
    case 32:return {TEXT("Un mensaje sale del núcleo"),TEXT("La ARN polimerasa usa una región del ADN como molde. Seguile el recorrido a la copia ya procesada hasta el citoplasma."),TEXT("Núcleo"),TEXT("Poro"),TEXT("Ribosoma"),.278,.586,.903};
    case 33:return {TEXT("Cómo se lee un mensaje"),TEXT("Tres bases del ARN forman un codón. Un ARN de transferencia reconoce el codón y aporta el aminoácido que corresponde."),TEXT("Ribosoma"),TEXT("Tripletes"),TEXT("Cadena"),.056,.426,.865};
    case 34:return {TEXT("Una cadena forma un bolsillo"),TEXT("Seguí dos histidinas de la globina alfa. Sus números indican el lugar en la secuencia. Al plegarse la cadena quedan a ambos lados del hemo."),TEXT("Cadena"),TEXT("Hélices"),TEXT("Bolsillo"),.08,.498,.913};
    case 35:return {TEXT("El hierro entra en un anillo"),TEXT("La célula fabrica el hemo en varios compartimentos. En el último paso, la ferroquelatasa incorpora un ion de hierro a la protoporfirina IX."),TEXT("Ruta"),TEXT("Enzima"),TEXT("Hemo"),.208,.562,.957};
    case 36:return {TEXT("Cómo se protege una cadena libre"),TEXT("La chaperona AHSP puede unirse a una subunidad alfa libre. La mantiene estable hasta que se una a una beta."),TEXT("Separadas"),TEXT("Unidas"),TEXT("Liberación"),.08,.638,.963};
    case 37:return {TEXT("Qué mostró la comparación en ratones"),TEXT("Compará los dos grupos resaltados. En ambos se producía menos alfa. Sin AHSP, el promedio de hemoglobina fue menor."),TEXT("Con AHSP"),TEXT("Comparar"),TEXT("Sin AHSP"),.113,.464,.823};
    case 38:return {TEXT("Cuatro sitios para el oxígeno"),TEXT("Dos cadenas alfa y dos beta forman la hemoglobina adulta HbA. Cada una contiene un hemo. Cada hierro puede unir una molécula de O₂."),TEXT("Cadenas"),TEXT("Pares"),TEXT("HbA"),.04,.375,.906};
    case 39:return {TEXT("Qué queda cuando madura la célula"),TEXT("Primero se expulsa el núcleo. Después, el reticulocito termina de perder sus mitocondrias y ribosomas. La hemoglobina permanece."),TEXT("Precursor"),TEXT("Reticulocito"),TEXT("Eritrocito"),.072,.49,.955};
    case 40:return {TEXT("La primera vista tridimensional"),TEXT("En 1960, Perutz y sus colegas distinguieron el recorrido de las cadenas y los grupos hemo. Todavía faltaba detalle para ver cada aminoácido."),TEXT("Volumen"),TEXT("Contorno"),TEXT("Cadenas"),.054,.525,.861};
    case 41:return {TEXT("De manchas a densidad electrónica"),TEXT("Cada mancha está asociada a una dirección de difracción. Mirá cómo se relacionan las intensidades con la distribución de electrones."),TEXT("Conjunto"),TEXT("Densidad"),TEXT("Detalle"),.05,.561,.885};
    case 42:return {TEXT("El hierro se acerca al plano"),TEXT("Tomá como referencia los cuatro nitrógenos centrales. La distancia más corta desde el hierro al plano que mejor los ajusta se mide en ángstroms."),TEXT("Frente"),TEXT("Oblicua"),TEXT("Perfil"),.02,.537,.99};
    case 43:return {TEXT("Cómo se comunican las cadenas"),TEXT("El hierro está unido a la histidina proximal. El cambio de posición se acopla a un ajuste entre cadenas que favorece otras uniones de oxígeno."),TEXT("Hierro"),TEXT("Contacto T"),TEXT("Contacto R"),.257,.646,.851};
    case 44:return {TEXT("Qué indica la pendiente"),TEXT("Seguí el punto. El ascenso más rápido en la zona intermedia refleja cooperación. Al llenarse los sitios, la curva se aplana."),TEXT(""),TEXT(""),TEXT(""),0.,0.,0.};
    case 45:return {TEXT("Cuánta presión hace falta para el 50 %"),TEXT("Buscá la mitad de la altura. Bajá desde la intersección hasta el eje de presión. Una P50 mayor indica menor afinidad."),TEXT(""),TEXT(""),TEXT(""),0.,0.,0.};
    case 46:return {TEXT("Más acidez, menor afinidad"),TEXT("A igual presión de oxígeno, al bajar el pH se ocupan menos sitios. Esto puede favorecer la entrega de oxígeno en el tejido."),TEXT(""),TEXT(""),TEXT(""),0.,0.,0.};
    case 47:return {TEXT("Cómo aparece una fibra de HbS"),TEXT("En la cadena beta, el glutamato 6 cambia a valina. Sin oxígeno, esa zona puede entrar en un bolsillo hidrófobo de otra HbS."),TEXT("Moléculas"),TEXT("Contacto"),TEXT("Fibras"),.089,.612,.941};
    case 48:return {TEXT("Una pista en un campo eléctrico"),TEXT("Seguí el borde coloreado de cada muestra. En este ensayo histórico, las dos hemoglobinas se desplazaron con distinta movilidad."),TEXT("Inicio"),TEXT("Avance"),TEXT("Lectura"),.055,.428,.889};
    case 49:return {TEXT("Cómo ayuda la hemoglobina fetal"),TEXT("La hidroxiurea puede aumentar la producción de HbF. Sus cadenas gamma dificultan la asociación de HbS en fibras."),TEXT("HbF"),TEXT("Cadenas"),TEXT("Sitio 87"),.071,.467,.885};
    case 109:return {TEXT("Un motor con dos fuentes de instrucciones"),TEXT("La célula guarda la mayor parte del ADN en el núcleo. Las mitocondrias tienen su propio ADN. Ambos aportan piezas de la ATP sintasa."),TEXT("Motor"),TEXT("Mitocondria"),TEXT("Célula"),.026,.425,.734};
    case 110:return {TEXT("Primero hay que copiar el mensaje"),TEXT("La ARN polimerasa II lee una hebra del ADN nuclear. El ARN mensajero procesado atraviesa un poro de la envoltura nuclear."),TEXT("ADN"),TEXT("Polimerasa"),TEXT("Poro"),.12,.47,.821};
    case 111:return {TEXT("El ribosoma reúne los aminoácidos"),TEXT("Un grupo de tres bases se llama codón. Un ARN de transferencia lo reconoce por medio de su anticodón y acerca un aminoácido."),TEXT("Ribosoma"),TEXT("Codón"),TEXT("Cadena"),.125,.394,.902};
    case 112:return {TEXT("Cómo llega una pieza a la mitocondria"),TEXT("En muchas proteínas, una señal al principio de la cadena indica el destino. Hay complejos que ayudan a atravesar las dos membranas."),TEXT("Señal"),TEXT("TOM"),TEXT("TIM23"),.075,.394,.736};
    case 113:return {TEXT("Dos piezas se fabrican dentro"),TEXT("La mitocondria tiene su propio sistema de lectura. Dos genes de su ADN aportan las instrucciones para fabricar piezas de la ATP sintasa."),TEXT("ADN propio"),TEXT("Ribosoma"),TEXT("Piezas"),.179,.553,.784};
    default:return {TEXT("Qué se observó en el ensayo"),TEXT("Participaron 299 adultos con al menos tres crisis dolorosas por año. Se compararon las tasas anuales de dos grupos asignados al azar."),TEXT("Cerca"),TEXT("Eritrocito"),TEXT("Conjunto"),.01,.562,.978};
    }
}
static void LineaCorta(FAstraPintor& p,UV a,UV b,uint32 c,double ancho=1.,float alfa=1.f)
{
    p.Linea2(a.X,a.Y,b.X,b.Y,c,ancho,alfa);
}
static UV Polo(double radio,double a){return UV(radio*FMath::Cos(a),radio*FMath::Sin(a));}
static void Circulo(FAstraPintor& p,UV centro,double r,uint32 color,double ancho,double desde=0.,double hasta=2.*Pi)
{
    if(r<.25||ancho<=0.)return;
    TArray<FVector2D> v;
    const int n=FMath::Clamp(FMath::CeilToInt(FMath::Abs(hasta-desde)*FMath::Sqrt(r)*1.3),10,94);
    v.Reserve(n+1);
    for(int i=0;i<=n;++i)v.Add((centro+Polo(r,Valor(desde,hasta,double(i)/n)))*p.S);
    FSlateDrawElement::MakeLines(p.L,++p.Z,p.G.ToPaintGeometry(),v,ESlateDrawEffect::None,AstraColor(color),true,float(ancho*p.S));
}
static void Disco(FAstraPintor& p,UV centro,double r,uint32 color)
{
    // Un pincel redondeado produce un disco sólido incluso con escalas de interfaz fraccionarias.
    static const FSlateRoundedBoxBrush redondo(FLinearColor::White);
    FSlateDrawElement::MakeBox(p.L,++p.Z,p.Geo(centro.X-r,centro.Y-r,2.*r,2.*r),&redondo,
        ESlateDrawEffect::None,AstraColor(color));
}
static void Flecha(FAstraPintor& p,UV a,UV b,uint32 c,double ancho=2.)
{
    const UV u=(b-a).GetSafeNormal(),v(u.Y,-u.X);
    LineaCorta(p,a,b,c,ancho);
    LineaCorta(p,b-u*7.+v*4.,b,c,ancho);LineaCorta(p,b-u*7.-v*4.,b,c,ancho);
}

void FVisor::PintarModelo(FAstraPintor& p) const
{
    const double iz=15.,de=p.W*.565,top=134.,pie=p.H-192.;
    const double ancho=de-iz,alto=pie-top;
    const auto rotulo=[&](double x,double y,double w,const FString& texto,uint32 color,bool centro=false)
    {
        p.Caja(x,y,w,29.,Fondo,.94f);
        p.Txt(x+9.,y+5.,texto,11.5,color,true,w-18.,centro?1:0);
    };
    const FString& identidad=Objeto;
    const double wi=FMath::Min(.49*ancho,p.Mide(identidad,11.5,true)+22.);
    rotulo(iz+10.,top+8.,wi,identidad,Marfil);
    const FString& modo=Metodo;
    const double wm=FMath::Min(.41*ancho,p.Mide(modo,11.5,true)+22.);
    rotulo(de-wm-12.,top+8.,wm,modo,Dorado);
    // Cada línea nace en una coordenada 3D realmente transformada por esta instancia.
    TArray<FVector2D> usados;
    for(const auto& r:Guias)
    {
        UV xy;
        if(!Vista.Proyectar(r.Punto,xy,5.)||xy.Y<top+39.||xy.Y>pie-40.)continue;
        const double w=FMath::Clamp(p.Mide(r.Texto,12.,true)+22.,84.,ancho*.245);
        const int lado=r.Lado;
        const double x=lado<0?iz+11.:de-11.-w;
        double y=FMath::Clamp(top+alto*r.Alto-15.,top+43.,pie-78.);
        const bool vertical=lado<0?xy.X<x+w+15.:xy.X>x-15.;
        if(vertical&&FMath::Abs(xy.Y-y-15.)<36.)
            y=FMath::Clamp(xy.Y<top+alto*.5?xy.Y+36.:xy.Y-66.,top+43.,pie-78.);
        for(int i=0;i<5;++i)
        {
            bool libre=true;
            for(const auto& a:usados)if(a.X==lado&&FMath::Abs(a.Y-y)<35.)
            {
                y=FMath::Clamp(y+(y>pie-119.?-38.:38.),top+43.,pie-78.);libre=false;break;
            }
            if(libre)break;
        }
        usados.Emplace(double(lado),y);
        const UV fin=vertical?UV(FMath::Clamp(xy.X,x+13.,x+w-13.),xy.Y>y+15.?y+30.:y):
            UV(lado<0?x+w:x,y+15.);
        const UV codo=vertical?UV(fin.X,fin.Y+(xy.Y>fin.Y?9.:-9.)):UV(fin.X-lado*15.,fin.Y);
        LineaCorta(p,xy,codo,0x0B1823,3.2,.85f);LineaCorta(p,codo,fin,0x0B1823,3.2,.85f);
        LineaCorta(p,xy,codo,r.Color,1.15,.95f);LineaCorta(p,codo,fin,r.Color,1.15,.95f);
        Disco(p,xy,4.1,Fondo);Disco(p,xy,2.45,r.Color);
        p.Caja(x,y,w,30.,Fondo,.955f);p.Caja(lado<0?x:x+w-3.,y,3.,30.,r.Color);
        p.Txt(x+9.,y+5.,r.Texto,12.,Marfil,true,w-18.,1);
    }

    const double sy=pie-21.;
    if(Unidad>0.)
    {
        const double unidades[]={.05,.1,.2,.5,1.,2.,5.,10.,20.,50.,100.,200.,500.};
        const bool nanometrica=Escala==TEXT("µm")&&Vista.Escala>783.;
        const double unidad=nanometrica?1000.*Unidad:Unidad;
        const FString sufijo=nanometrica?FString(TEXT("nm")):Escala;
        double medida=.05;
        for(const double v:unidades)if(v*Vista.Escala/unidad<=95.)medida=v;
        const double largo=medida*Vista.Escala/unidad;
        const double sx=iz+21.;
        p.Caja(sx-10.,sy-15.,largo+109.,29.,Fondo,.95f);
        p.Linea2(sx,sy,sx+largo,sy,Gris,2.);
        for(double xt:{sx,sx+largo})p.Linea2(xt,sy-4.,xt,sy+4.,Gris,1.75);
        p.Txt(sx+largo+9.,sy-10.,FString(TEXT("≈ "))+Numero(medida,false,medida>=1.?0:medida>=.1?1:2)+TEXT(" ")+sufijo,
            11.5,Marfil,true,83.);
    }
    else if(Curva())
    {
        rotulo(iz+10.,sy-15.,187.,FString::FromInt(FMath::RoundToInt(Satin()))+TEXT(" de 100   ·   aprox."),Verde);
    }
    const double wd=FMath::Min(ancho*.67,p.Mide(Nota,11.5,true)+24.);
    rotulo(de-wd-12.,sy-15.,wd,Nota,Gris);
}
struct FPanel
{
    const FVisor& S;
    FAstraPintor& P;
    double X,Y,W;
    bool Activo;
    void T(double x,double y,const FString& texto,double tam,uint32 color,bool negrita=false,double ancho=-1.,int centro=0)const
    {P.Txt(X+x,Y+y,texto,tam,color,negrita,ancho<0.?W-x:ancho,centro);}
    void L(double y,const FString& texto,int n=2,uint32 color=Gris,double tam=13.5) const
    {P.Parrafo(X,Y+y,W,texto,tam,color,n);}
    void R(double y) const {P.Caja(X,Y+y,W,1.,Regla);}
    void Boton(double x,double y,double w,const FString& texto,const FString& orden,bool puesto=false)const
    {
        if(Activo)P.Boton(X+x,Y+y,w,36.,texto,FString(TEXT("ver.hb3."))+orden,puesto,12.);
    }
    void Carril(double y,double pos,double origen,uint32 c,const FString& orden,int pasos=0,double equilibrio=-1.)const
    {
        const double a=X+6.,w=W-12.,u=FMath::Clamp(pos,.0,1.);
        const double b=a+w*u,z=a+w*origen;
        P.Caja(a,Y+y-2.,w,4.,Regla);
        P.Caja(FMath::Min(b,z),Y+y-2.,FMath::Abs(b-z),4.,c);
        if(pasos>0)
            for(int j=0;j<=pasos;++j)
            {
                const double x=a+w*double(j)/pasos;
                P.Caja(x-.5,Y+y-4.,1.,8.,GrisSuave,.88f);
            }
        else P.Caja(z-.5,Y+y-5.,1.,10.,Gris);
        if(equilibrio>=0.&&equilibrio<=1.)
        {
            const double x=a+w*equilibrio;
            P.Caja(x-1.,Y+y-9.,2.,18.,Dorado);
        }
        Disco(P,UV(b,Y+y),8.,Fondo);
        Disco(P,UV(b,Y+y),6.2,c);
        if(Activo)P.Hit(a,Y+y-14.,w,28.,FString(TEXT("ver.hb3."))+orden);
    }
    void Dato(double x,double y,double w,const FString& k,const FString& v,uint32 c)const
    {
        P.Caja(X+x,Y+y,w,73.,Fila);
        P.Caja(X+x,Y+y,3.,73.,c);
        T(x+12.,y+7.,k,11.7,Gris,false,w-23.);
        T(x+12.,y+28.,v,21.,c,true,w-23.);
    }

    void Cuerpo()const;
    void Flujo(const TCHAR* a,const TCHAR* b,const TCHAR* c,const TCHAR* bajo1,const TCHAR* bajo2,const TCHAR* bajo3,int foco)const;
    void Fuente(const FString& texto,const FString& dato,const FString& link)const;
    void DosBarras(const TCHAR* a,const TCHAR* b,double primero,double segundo,double max,const TCHAR* unid,int decimales)const;
    void Raton()const;
    void Reflexiones()const;
    void Curvas()const;
    void Contacto()const;
    void Cifras()const;
    void Mandos()const;
};
void FPanel::Flujo(const TCHAR* a,const TCHAR* b,const TCHAR* c,const TCHAR* bajo1,const TCHAR* bajo2,const TCHAR* bajo3,int foco)const
{
    const double hueco=29.,an=(W-2.*hueco)/3.;
    const TCHAR* arriba[]={a,b,c}; const TCHAR* abajo[]={bajo1,bajo2,bajo3};
    const uint32 colores[]={Celeste,Dorado,Verde};
    for(int j=0;j<3;++j)
    {
        const double x=j*(an+hueco);
        const bool encendido=foco==j;
        P.Caja(X+x,Y+145.,an,123.,encendido?Acento:Fila);
        P.Caja(X+x,Y+145.,an,encendido?3.:1.,encendido?colores[j]:Regla);
        const UV o(X+x+an*.5,Y+172.);
        Disco(P,o,10.7,encendido?colores[j]:Regla);
        T(x,163.,FString::FromInt(j+1),11.8,encendido?Fondo:Gris,true,an,1);
        T(x+5.,190.,arriba[j],15.,colores[j],true,an-10.,1);
        T(x+4.,223.,abajo[j],12.,Marfil,false,an-8.,1);
        if(j<2)Flecha(P,UV(X+x+an+5.,Y+204.),UV(X+x+an+hueco-5.,Y+204.),GrisSuave,1.65);
    }
}
void FPanel::Fuente(const FString& texto,const FString& dato,const FString& link)const
{
    L(290.,texto,3,Marfil,13.4);
    R(373.);
    T(.0,381.,link,11.6,Gris,false,W);
    if(!Activo)
    {
        P.Caja(X,Y+424.,W,120.,Fila);
        P.Caja(X,Y+424.,3.,120.,Verde);
        T(15.,437.,TEXT("CÓMO INTERPRETARLO"),11.4,Verde,true,W-30.);
        P.Parrafo(X+15.,Y+461.,W-30.,dato,14.,Gris,3);
    }
}
void FPanel::DosBarras(const TCHAR* a,const TCHAR* b,double primero,double segundo,double max,
    const TCHAR* unid,int decimales)const
{
    T(.0,133.,unid,13.4,Gris,true);
    const double ini=W*.301,an=W*.505;
    for(int i=0;i<2;++i)
    {
        const double v=i?segundo:primero;
        const double y=177.+55.*i;
        const uint32 col=i?Verde:Celeste;
        T(0.,y,i?b:a,14.,Marfil,true,ini-8.);
        P.Caja(X+ini,Y+y+2.,an,19.,Fila);
        P.Caja(X+ini,Y+y+2.,an*v/max,19.,col);
        T(ini+an+6.,y-4.,Numero(v,false,decimales),18.4,col,true,W-ini-an-6.,2);
    }
    P.Caja(X+ini-1.,Y+169.,1.6,94.,GrisSuave);
}
void FPanel::Raton()const
{
    const double medias[]={16.3,15.3,14.7,13.4},de[]={.4,.9,1.3,1.};
    const int n[]={17,18,14,25};
    const TCHAR* rot[]={TEXT("Alfa usual   +   AHSP"),TEXT("Menos alfa   +   AHSP"),
        TEXT("Alfa usual sin AHSP"),TEXT("Menos alfa sin AHSP")};
    const double inicio=W*.346,an=.364*W;
    T(0.,125.,TEXT("Comparación"),12.,Gris,true,inicio);
    T(inicio,125.,TEXT("Hb media en g/dL"),12.,Gris,true,an);
    T(W*.708,125.,TEXT("Media ± DE"),12.,Gris,true,.185*W,1);
    T(W*.91,125.,TEXT("n"),12.,Gris,true,.09*W,1);
    for(int i=0;i<4;++i)
    {
        const bool marcado=i%2==1;
        const double y=154.+31.*i;
        const uint32 color=marcado?(i==1?Verde:Coral):GrisSuave;
        if(marcado)P.Caja(X,Y+y-3.,W,27.,Fila);
        T(7.,y,rot[i],12.3,color,marcado,inicio-14.);
        const double base=inicio+an*medias[i]/18.;
        P.Caja(X+inicio,Y+y+5.,base-inicio,10.,color);
        const double dist=de[i]*an/18.;
        P.Linea2(X+base-dist,Y+y+10.,X+base+dist,Y+y+10.,Fondo,4.);
        P.Linea2(X+base-dist,Y+y+10.,X+base+dist,Y+y+10.,Marfil,1.3);
        for(int j:{-1,1})P.Caja(X+base+dist*j,Y+y+4.,1.3,12.,Marfil);
        T(W*.708,y,Numero(medias[i],false,1)+TEXT(" ± ")+Numero(de[i],false,1),12.6,color,true,.185*W,1);
        T(W*.91,y,FString::FromInt(n[i]),12.,Marfil,false,.09*W,1);
    }
    Fuente(TEXT("Cada fila resume un grupo de ratones. n indica cuántos animales había. DE indica la dispersión alrededor de la media."),
        TEXT("La barra representa la media. El trazo blanco abarca una desviación estándar a cada lado. El modelo humano de la izquierda ubica la chaperona."),
        TEXT("Yu y cols.   ·   J Clin Invest, 2007   ·   Tabla 1   ·   PMID 17607360"));
}
void FPanel::Reflexiones()const
{
    const UV cero(X+39.,Y+256.);
    const double paso=7.91;
    P.Caja(cero.X-10.,cero.Y-129.,139.,137.,0x08121D);
    for(const auto& r:Reflejos)
    {
        const double peso=std::sqrt(r.F/FMaximo);
        const UV pos=cero+UV(double(r.H)*paso,-double(r.K)*paso);
        Disco(P,pos,.58+2.38*peso,peso>.52?Dorado:peso>.29?Celeste:0x7799AA);
    }
    for(int i:{0,5,10,15})
    {
        T(6.,247.-paso*i,FString::FromInt(i),10.3,Gris,false,21.,2);
        T(28.+paso*i,264.,FString::FromInt(i),10.3,Gris,false,22.,1);
    }
    T(1.,124.,TEXT("k"),11.,Marfil,true,10.);
    T(171.,261.,TEXT("h"),11.,Marfil,true,18.);
    const double x=209.,an=W-x;
    T(x,127.,TEXT("208 reflejos medidos"),15.,Celeste,true,an);
    P.Parrafo(X+x,Y+158.,an,TEXT("Cada par de índices h y k ubica un reflejo en el plano l = 0 del cristal. Un punto mayor indica mayor intensidad relativa."),12.6,Gris,4);
    T(x,249.,TEXT("Rayos X   ·   PDB 2DN2"),12.1,Dorado,true,an);
    Fuente(TEXT("Las intensidades aportan amplitudes. Con amplitudes y fases estimadas se calcula un mapa de densidad en tres dimensiones."),
        TEXT("El gráfico reordena datos medidos por índice. El contorno celeste de la izquierda muestra una región del mapa ponderado. Se ajustan los átomos a esa densidad."),
        TEXT("Park y cols.   ·   2DN2   ·   factores de estructura y mapa de validación"));
}
void FPanel::Contacto()const
{
    const bool cerca=S.U<.455;
    const double r=S.ModeloR;
    const V a=cerca?HierrosT[0]:SitiosT[2],b=cerca?SitiosT[0]:SitiosT[3];
    const V c=cerca?HierrosR[0]:SitiosR[2],d=cerca?SitiosR[0]:SitiosR[3];
    const double primero=(a-b).Length()*10.,segundo=(c-d).Length()*10.;
    DosBarras(TEXT("T   ·   sin O₂"),TEXT("R   ·   con O₂"),primero,segundo,cerca?2.5:8.5,
        cerca?TEXT("Distancia Fe a N de His87   ·   Å"):TEXT("Asp99 de beta 2 a Tyr42 de alfa 1   ·   Å"),2);
    Fuente(cerca?TEXT("El hierro está unido al nitrógeno de una histidina. Ese aminoácido pertenece a una de las hélices de la globina alfa."):
        TEXT("Seguí la distancia entre los átomos OD1 y OH. La unión de oxígeno está asociada a un cambio en el contacto entre dos cadenas."),
        TEXT("T y R son dos referencias estructurales. La trayectoria entre ellas es ilustrativa. La cooperación se comprueba midiendo la ocupación a distintas presiones."),
        TEXT("Park y cols.   ·   2DN2 y 2DN1   ·   cristalografía a 1,25 Å"));
    const double val=FMath::Clamp(r,.0,1.);
    P.Caja(X+W*.287,Y+164.,2.,98.,Regla);
    Disco(P,UV(X+W*.287+1.,Y+188.+55.*val),3.9,Dorado);
}

void FPanel::Curvas()const
{
    const double iz=X+47.,base=Y+321.,an=W*.544,alto=171.;
    auto xy=[&](double presion,double sat){return UV(iz+presion*an/120.,base-sat*alto/100.);};
    T(0.,121.,TEXT("Sitios ocupados (%)"),12.,Gris,true,W*.50);
    P.Caja(iz,base-alto,an,alto,0x0B1C2B);
    for(int i=0;i<=100;i+=25)
    {
        const UV h=xy(0.,i);
        LineaCorta(P,h,xy(120.,i),i==0?GrisSuave:Regla,1.);
        T(0.,h.Y-Y-8.,FString::FromInt(i),10.9,i==50?Dorado:Gris,false,37.,2);
    }
    for(int j=0;j<=120;j+=20)
    {
        const UV v=xy(j,0.);
        LineaCorta(P,v,xy(j,100.),j==0?GrisSuave:Regla,1.);
        T(v.X-X-18.,v.Y-Y+6.,FString::FromInt(j),10.8,Gris,false,36.,1);
    }
    T(iz-X,347.,TEXT("Presión de O₂   ·   mmHg"),12.,Gris,true,an,1);
    for(int t=0;t<2;++t)
    {
        const double ph=t?S.Ph:AstraBohr::PHReferencia;
        if(!t&&FMath::Abs(ph-S.Ph)<.00005)continue;
        TArray<UV> curva;curva.Reserve(121);
        for(int j=0;j<=120;++j)curva.Add(xy(j,AstraBohr::Saturacion(j,ph))*P.S);
        FSlateDrawElement::MakeLines(P.L,++P.Z,P.G.ToPaintGeometry(),curva,ESlateDrawEffect::None,
            AstraColor(t?Verde:GrisSuave),true,float((t?2.85:1.45)*P.S));
    }
    for(const auto& v:AstraBohr::Referencia)
    {
        const UV punto=xy(v.PO2,v.Porcentaje);
        Disco(P,punto,3.25,Fondo);Disco(P,punto,2.24,Marfil);
    }
    const UV medio=xy(S.Media(),50.);
    LineaCorta(P,xy(0.,50.),medio,Dorado,1.58);
    LineaCorta(P,xy(S.Media(),0.),medio,Dorado,1.58);
    Disco(P,medio,4.58,Dorado);
    const UV actual=xy(S.Presion,S.Satin());
    LineaCorta(P,actual,xy(S.Presion,0.),Verde,1.17);
    Disco(P,actual,4.39,Fondo);Disco(P,actual,3.20,Verde);
    Circulo(P,actual,6.57,Verde,1.40);
    const double x=W*.664,ancho=W-x;
    T(x,127.,TEXT("Ocupación"),12.,Gris,true,ancho);
    T(x,146.,Numero(S.Satin(),false,1)+TEXT(" %"),22.,Verde,true,ancho);
    T(x,189.,TEXT("P50"),12.,Dorado,true,ancho);
    T(x,209.,Numero(S.Media(),false,1)+TEXT(" mmHg"),17.,Dorado,true,ancho);
    T(x,247.,TEXT("Datos de referencia"),11.7,Marfil,true,ancho);
    P.Parrafo(X+x,Y+267.,ancho,TEXT("Puntos blancos a pH interno de referencia."),11.9,Gris,3);
    T(x,321.,TEXT("Modelo de equilibrio"),11.5,Verde,true,ancho);
    T(x,344.,TEXT("37 °C   ·   CO₂ a 40 mmHg"),11.4,Gris,false,ancho);
    R(373.);
    T(0.,382.,TEXT("Presión de O₂"),13.,Marfil,true,W*.50);
    T(.50*W,381.,Numero(S.Presion,false,1)+TEXT(" mmHg"),14.,Verde,true,W*.50,2);
    Carril(415.,S.Presion/120.,.0,Verde,TEXT("po2"),6,S.Media()/120.);
    T(0.,437.,TEXT("pH dentro del eritrocito"),13.,Marfil,true,W*.78);
    T(.78*W,435.,Numero(S.Ph),14.,Celeste,true,W*.22,2);
    Carril(469.,(S.Ph-7.04)/.40,.50,Celeste,TEXT("ph"),4);
    if(Activo)
    {
        const double w=(W-24.)*.25;
        Boton(0.,491.,w,TEXT("Ver P50"),TEXT("p50"));
        Boton(w+8.,491.,w,TEXT("pH 7,24"),TEXT("basal"));
        Boton(2.*w+16.,491.,w,TEXT("pH 7,04"),TEXT("acido"));
        Boton(3.*w+24.,491.,w,TEXT("Guía"),TEXT("guia"),!S.RespiraManual);
    }
    else
    {
        const double dif=S.Satin()-AstraBohr::Saturacion(S.Presion,AstraBohr::PHReferencia);
        if(S.Paso==46)T(0.,498.,FString(TEXT("Cambio frente a pH 7,24   ·   "))+Numero(dif,true,1)+TEXT(" puntos porcentuales"),14.,Verde,true,W);
        else T(0.,498.,S.Paso==45?TEXT("Ámbar   ·   P50 a la mitad de la ocupación"):
            TEXT("Cada par celeste representa una molécula de O₂ unida."),13.7,Verde,true,W);
    }
    T(.0,541.,TEXT("Modelo de Dash y cols.   ·   puntos de Severinghaus   ·   2,3-BPG fijo"),11.6,Gris,false,W);
}
void FPanel::Cifras()const
{
    const double u=S.U;
    switch(S.Paso)
    {
    case 31:
        Flujo(TEXT("Pelvis"),TEXT("Ilion"),TEXT("Médula roja"),TEXT("Tomografía"),TEXT("Hueso coxal"),TEXT("Precursores"),u<.371?0:u<.635?1:2);
        Fuente(TEXT("La tomografía distingue el hueso de los tejidos vecinos. El hueso resaltado está a la izquierda de la persona observada."),
            TEXT("La imagen médica aporta la forma del hueso. En la ampliación, los precursores rodean a una célula de apoyo llamada macrófago."),
            TEXT("TC s0667   ·   TotalSegmentator 2.0.1   ·   Zenodo 10047292"));
        break;
    case 32:
        Flujo(TEXT("ADN"),TEXT("ARN mensajero"),TEXT("Ribosoma"),TEXT("En el núcleo"),TEXT("Atraviesa el poro"),TEXT("Lee la copia"),u<.45?0:u<.786?1:2);
        Fuente(TEXT("El núcleo conserva el ADN. Una copia de ARN que lleva las instrucciones para formar una cadena puede llegar al ribosoma."),
            TEXT("La transcripción produce ARN. El procesamiento prepara el mensaje y la traducción lo convierte en una secuencia de aminoácidos."),
            TEXT("MedlinePlus Genetics   ·   Del gen a la proteína"));
        break;
    case 33:
    {
        const double a=W*.076,l=W-2.*a;
        const int activo=u<.397?0:1;
        P.Linea2(X+a,Y+203.,X+a+l,Y+203.,GrisSuave,3.);
        for(int j=0;j<2;++j)
        {
            const double x=a+j*l*.50;
            const uint32 color=j?Verde:Dorado;
            T(x,142.,j?TEXT("Codón siguiente"):TEXT("Primer codón visible"),13.4,color,true,l*.50,1);
            for(int i=0;i<3;++i)
            {
                const UV p(X+x+(i+.5)*l/6.,Y+203.);
                Disco(P,p,14.,color);
                if(j==activo)Circulo(P,p,18.2,color,1.74);
                T(p.X-X-16.,193.,FString::FromInt(46+3*j+i),12.4,Fondo,true,32.,1);
            }
        }
        T(0.,245.,TEXT("Posiciones en el ARN de la estructura 6Y0G"),12.3,Gris,false,W,1);
        Fuente(TEXT("El lugar de unión de cada ARN de transferencia permite ubicar dos grupos de tres bases. El ribosoma enlaza los aminoácidos."),
            TEXT("El modelo experimental muestra la maquinaria de lectura. El crecimiento de una cadena de globina se ilustra por separado."),
            TEXT("Ribosoma humano 80S   ·   criomicroscopía   ·   PDB 6Y0G"));
        break;
    }
    case 34:
    {
        const double w=(W-13.)*.5;
        Dato(.0,147.,w,TEXT("Histidina distal"),TEXT("Posición 58"),Mora);
        Dato(w+13.,147.,w,TEXT("Histidina proximal"),TEXT("Posición 87"),Celeste);
        const double distancia=(TrazaAlfa[57]-TrazaAlfa[86]).Length()*10.;
        T(.0,241.,FString(TEXT("Carbonos alfa en la forma plegada   ·   "))+Numero(distancia,false,1)+TEXT(" Å"),14.,Dorado,true,W);
        Fuente(TEXT("La histidina proximal se une al hierro. La distal queda al otro lado del hemo, cerca del sitio de unión del oxígeno."),
            TEXT("La forma final se conoce por cristalografía. Las posiciones que atraviesa la cadena durante el plegamiento se muestran como una posibilidad gráfica."),
            TEXT("Cadena alfa humana   ·   141 aminoácidos   ·   PDB 2DN2"));
        break;
    }
    case 35:
        Flujo(TEXT("Mitocondria"),TEXT("Citosol"),TEXT("Mitocondria"),TEXT("Primer precursor"),TEXT("Intermedios"),TEXT("Inserción de Fe"),u<.18?0:u<.374?1:2);
        Fuente(TEXT("El anillo rodea al hierro con cuatro nitrógenos. El producto, llamado hemo, se integra en el bolsillo de la globina."),
            TEXT("La estructura experimental contiene el producto final. La aproximación del hierro sirve para ubicar dónde actúa la enzima."),
            TEXT("Ferroquelatasa humana   ·   variante F110A   ·   PDB 2QD2"));
        break;
    case 36:
        Flujo(TEXT("Alfa libre"),TEXT("Alfa y AHSP"),TEXT("Alfa disponible"),TEXT("Sin pareja"),TEXT("Unión reversible"),TEXT("Se asocia a beta"),u<.318?0:u<.843?1:2);
        Fuente(TEXT("AHSP es una proteína auxiliar. Protege a la subunidad alfa durante el ensamblaje y luego se separa."),
            TEXT("La unión puede ser temporal. En la hemoglobina adulta terminada hay dos alfa y dos beta. AHSP queda fuera del conjunto."),
            TEXT("Feng y cols.   ·   Cell, 2004   ·   PDB 1Y01"));
        break;
    case 37:Raton();break;
    case 38:
        Flujo(TEXT("2 alfa + 2 beta"),TEXT("4 hemos"),TEXT("Hasta 4 O₂"),TEXT("Cuatro cadenas"),TEXT("Un Fe por hemo"),TEXT("En total"),u<.287?0:u<.70?1:2);
        Fuente(TEXT("Las marcas ámbar señalan los cuatro hierros. Esta referencia estructural corresponde a hemoglobina sin oxígeno."),
            TEXT("Un tetrámero es un conjunto de cuatro subunidades. El número máximo de sitios disponibles es distinto del número de sitios ocupados en un momento dado."),
            TEXT("Hemoglobina humana adulta   ·   2DN2   ·   PDB-101"));
        break;
    case 39:
        Flujo(TEXT("Eritroblasto"),TEXT("Reticulocito"),TEXT("Eritrocito"),TEXT("Con núcleo"),TEXT("Ya sin núcleo"),TEXT("Sin ribosomas"),u<.302?0:u<.862?1:2);
        Fuente(TEXT("El glóbulo rojo maduro transporta la hemoglobina que fabricó antes. Al perder sus ribosomas deja de sintetizar nuevas cadenas."),
            TEXT("Sin mitocondrias, el eritrocito maduro depende de la glucólisis para obtener ATP. El oxígeno que lleva queda disponible para otros tejidos."),
            TEXT("Maduración eritroide   ·   PubMed Central PMC3157046"));
        break;
    case 40:
    {
        const double w=(W-12.)*.5;
        Dato(.0,147.,w,TEXT("Perutz y cols.   ·   1960"),TEXT("5,5 Å"),Celeste);
        Dato(w+12.,147.,w,TEXT("Park y cols.   ·   2006"),TEXT("1,25 Å"),Verde);
        T(.0,238.,TEXT("Un ángstrom equivale a una décima de nanómetro."),13.6,Marfil);
        Fuente(TEXT("Un valor menor de resolución permite distinguir detalles más próximos. A la izquierda se filtra un mapa moderno para ilustrar la diferencia."),
            TEXT("En 1960 estudiaron hemoglobina oxigenada de caballo y reducida humana. La recreación usa datos humanos de 2006."),
            TEXT("Perutz y cols.   ·   Nature, 1960   ·   DOI 10.1038/185416a0"));
        break;
    }
    case 41:Reflexiones();break;
    case 42:
        DosBarras(TEXT("2DN2   ·   sin O₂"),TEXT("2DN1   ·   con O₂"),
            FMath::Abs(HierrosT[0].Z)*10.,FMath::Abs(HierrosR[0].Z)*10.,.45,TEXT("Distancia del hierro al plano   ·   Å"),3);
        Fuente(TEXT("¿Cómo leerlo? La barra más corta corresponde a un hierro más cerca del plano. Se mide el centro del átomo, aunque la esfera tenga volumen."),
            TEXT("Son distancias calculadas a partir de dos modelos cristalográficos de la cadena alfa 1. Los decimales expresan el cálculo geométrico, no su precisión experimental."),
            TEXT("Park y cols.   ·   PDB 2DN2 y 2DN1   ·   ajuste a los cuatro N"));
        break;
    case 43:Contacto();break;
    case 47:
        DosBarras(TEXT("Val6 a Phe85"),TEXT("Val6 a Leu88"),(DonanteS[0]-DonanteS[1]).Length()*10.,
          (DonanteS[0]-DonanteS[2]).Length()*10.,4.60,TEXT("Distancia mínima entre átomos de dos moléculas   ·   Å"),2);
        Fuente(TEXT("La valina de una beta encaja cerca de la fenilalanina y la leucina de otra beta. Muchos contactos repetidos pueden estabilizar una fibra."),
            TEXT("El cristal muestra un contacto local. El dibujo de las fibras amplía el proceso y explica por qué el eritrocito puede deformarse y perder flexibilidad."),
            TEXT("Desoxihemoglobina S humana   ·   PDB 2HBS   ·   cadenas H y B"));
        break;
    case 48:
        DosBarras(TEXT("HbA"),TEXT("HbS"),2.23,2.63,3.,TEXT("Movilidad   ·   en unidades de 0,00001 cm²/(V·s)"),2);
        Fuente(TEXT("Con el mismo campo, la frontera de HbS avanzó más en estas condiciones. El hallazgo reveló una diferencia molecular antes de conocer el cambio de aminoácido."),
            TEXT("Se comparó hemoglobina unida a monóxido de carbono a pH 6,52. La movilidad depende de las condiciones del medio. El aparato es un esquema."),
            TEXT("Pauling y cols.   ·   Science, 1949   ·   pág. 545"));
        break;
    case 49:
    {
        const double w=(W-12.)*.5;
        Dato(.0,147.,w,TEXT("HbS   ·   cadena beta"),TEXT("Treonina 87"),Dorado);
        Dato(w+12.,147.,w,TEXT("HbF   ·   cadena gamma"),TEXT("Glutamina 87"),Verde);
        T(.0,242.,TEXT("Cambia el entorno de un contacto entre moléculas."),13.5,Gris);
        Fuente(TEXT("En la HbF, dos cadenas gamma ocupan el lugar que tienen las beta en la Hb adulta. La glutamina 87 contribuye a dificultar la asociación."),
            TEXT("La posición 87 ilustra uno de los factores que influyen en la formación de fibras. El aumento de HbF varía de una persona a otra."),
            TEXT("PDB 2HBS y 1FDH   ·   PMID 7511590 y 9028341"));
        break;
    }
    case 50:
        DosBarras(TEXT("Placebo   ·   147"),TEXT("Hidroxiurea   ·   152"),4.5,2.5,5.,TEXT("Mediana de crisis dolorosas por año"),1);
        Fuente(TEXT("Ordená las tasas de cada grupo de menor a mayor. La mediana marca el centro de cada lista. Se comparan personas distintas."),
            TEXT("El seguimiento medio fue de 21 meses. Las medianas describen a los grupos estudiados. La respuesta individual puede ser diferente."),
            TEXT("Charache y cols.   ·   N Engl J Med, 1995   ·   PMID 7715639"));
        break;
    case 109:
    {
        const double w=(W-12.)*.5;
        Dato(.0,147.,w,TEXT("ADN del núcleo   ·   un ejemplo"),TEXT("ATP5F1B"),Mora);
        Dato(w+12.,147.,w,TEXT("ADN de la mitocondria"),TEXT("MT-ATP6 y MT-ATP8"),Verde);
        T(.0,242.,TEXT("Una pieza de la cabeza y dos del sector de membrana."),13.4,Marfil);
        Fuente(TEXT("ATP5F1B da las instrucciones para fabricar la subunidad beta. La proteína se produce en el citosol y se importa a la mitocondria."),
            TEXT("La ubicación de un gen indica dónde se guarda su información. El lugar donde se traduce el mensaje puede ser distinto del que ocupa la proteína terminada."),
            TEXT("He y cols.   ·   PNAS, 2018   ·   PMID 29440398   ·   NCBI Gene 506"));
        break;
    }
    case 110:
        Flujo(TEXT("ADN"),TEXT("ARN"),TEXT("Poro nuclear"),TEXT("Una hebra guía"),TEXT("Se forma la copia"),TEXT("Salida al citosol"),u<.228?0:u<.67?1:2);
        Fuente(TEXT("El azul marca la hebra molde y el verde el ARN que se está formando. Tras el procesamiento, el mensaje sale unido a proteínas."),
            TEXT("El complejo de elongación es un ejemplo humano. La estructura del poro combina datos experimentales con modelos. El recorrido del mensaje es ilustrativo."),
            TEXT("Polimerasa II   ·   PDB 8XSO     /     Poro nuclear   ·   PDB 7R5J"));
        break;
    case 111:
        Flujo(TEXT("Codón"),TEXT("Adaptador"),TEXT("Proteína"),TEXT("Tres bases"),TEXT("Aporta una pieza"),TEXT("Crece la cadena"),u<.293?0:u<.574?1:2);
        Fuente(TEXT("La traducción ocurre fuera del núcleo. El ribosoma enlaza aminoácidos en el orden que indica el mensaje y la cadena crece."),
            TEXT("El ribosoma y los ARN proceden de una estructura experimental. Las primeras piezas en dorado anticipan una señal de destino en la cadena que seguimos."),
            TEXT("Ribosoma humano del citosol   ·   PDB 6Y0G   ·   3,2 Å"));
        break;
    case 112:
        Flujo(TEXT("Señal"),TEXT("TOM"),TEXT("TIM23"),TEXT("En la proteína"),TEXT("Membrana externa"),TEXT("Membrana interna"),u<.197?0:u<.615?1:2);
        Fuente(TEXT("En esta ruta, el complejo TOM recibe la cadena. El sistema TIM23 participa en el paso de proteínas con una señal de entrada hacia la matriz."),
            TEXT("Se comparan por separado un TOM humano y un TIM23 de levadura. La subunidad beta del final muestra la forma que presenta en la ATP sintasa humana ensamblada."),
            TEXT("PDB 7VDD   ·   humano      /      PDB 8E1M   ·   levadura      /      PDB 8H9S"));
        break;
    case 113:
    {
        const double w=(W-12.)*.5;
        Dato(.0,147.,w,TEXT("Gen MT-ATP6"),TEXT("Subunidad a"),Coral);
        Dato(w+12.,147.,w,TEXT("Gen MT-ATP8"),TEXT("Proteína 8"),Dorado);
        T(.0,242.,TEXT("Las dos piezas se integran en el sector de membrana."),13.4,Marfil);
        Fuente(TEXT("En el lado de la matriz, un ribosoma mitocondrial se asocia con OXA1L. Esta proteína ayuda a integrar cadenas en la membrana interna."),
            TEXT("La estructura 6ZM5 muestra parte de OXA1L junto al ribosoma y un péptido de identidad no asignada. Las piezas terminadas se identifican en otra estructura, 8H9S."),
            TEXT("Mitorribosoma   ·   PDB 6ZM5   /   ATP sintasa   ·   PDB 8H9S"));
        break;
    }
    default:break;
    }
}
void FPanel::Mandos()const
{
    const auto cap=Capitulo(S.Paso);
    const double valor=S.U;
    T(.0,419.,S.Manual?TEXT("Escena en posición manual"):TEXT("Recorrido de la escena"),13.4,Marfil,true,W*.7);
    T(.70*W,417.,Numero(valor*100.,false,0)+TEXT(" %"),14.,Verde,true,.30*W,2);
    Carril(461.,valor,.0,Verde,TEXT("fase"),10);
    const double w=(W-24.)*.25;
    Boton(.0,490.,w,cap.A,TEXT("a"),S.Manual&&FMath::Abs(S.U-cap.U0)<.001);
    Boton(w+8.,490.,w,cap.B,TEXT("b"),S.Manual&&FMath::Abs(S.U-cap.U1)<.001);
    Boton(2.*w+16.,490.,w,cap.C,TEXT("c"),S.Manual&&FMath::Abs(S.U-cap.U2)<.001);
    Boton(3.*w+24.,490.,w,TEXT("Guía"),TEXT("guia"),!S.Manual);
    T(0.,540.,TEXT("Arrastrá la barra para revisar una parte del movimiento."),11.6,Gris,false,W);
}
void FPanel::Cuerpo()const
{
    const FCapitulo cap=Capitulo(S.Paso);
    const TCHAR* titulo=S.Paso<=39?TEXT("FORMACIÓN"):S.Paso<=42?TEXT("EVIDENCIA ESTRUCTURAL"):
      S.Paso<=46?TEXT("FUNCIÓN Y AFINIDAD"):S.Paso<=48?TEXT("PATOLOGÍA"):TEXT("INTERVENCIÓN Y EVIDENCIA");
    T(.0,8.,S.Fabrica()?FString(TEXT("ATP SINTASA   /   FABRICACIÓN")):FString(TEXT("HEMOGLOBINA   /   "))+titulo,11.9,Verde,true,W);
    T(.0,28.,cap.Titulo,20.5,Marfil,true,W);
    L(62.,cap.Lectura,3,Gris,13.2);
    if(S.Curva())Curvas();
    else {Cifras();if(Activo)Mandos();}
}
void FVisor::Pintar(FAstraPintor& p,double x,double y,double w,double h)const
{
    PintarModelo(p);
    p.Caja(x,y,w,h,Fondo);
    p.Caja(x,y,1.,h,Regla);
    const double margen=FMath::Max(20.,(w-824.)*.5);
    const FPanel panel{*this,p,x+margen,y+FMath::Max(0.,h-574.)*.39,w-2.*margen,!p.A.Grabador};
    panel.Cuerpo();
}
