// Panel Slate del mismo visor. En grabación se conservan los datos y se omiten las zonas activas.
struct FTextoMolecular
{
    const TCHAR* Titulo;
    const TCHAR* Lectura;
};
static FTextoMolecular Lectura(int i)
{
    switch(i)
    {
    case 92:return {TEXT("Dos caras, dos ambientes"),TEXT("La cadena respiratoria desplaza H⁺ desde la matriz. Mirá qué lado de la membrana interna queda más rico en protones.")};
    case 93:return {TEXT("También importa la carga"),TEXT("Un protón tiene carga positiva. Un interior relativamente negativo favorece su entrada en la matriz.")};
    case 94:return {TEXT("Cómo leer el pH"),TEXT("Un pH menor indica mayor actividad de H⁺. Al bajar una unidad de pH, esa actividad se multiplica por diez.")};
    case 95:return {TEXT("Una sonda a cada lado"),TEXT("Una proteína sensible al pH cambia su fluorescencia. Al calibrar la señal se puede comparar la matriz con el espacio intermembrana.")};
    case 96:return {TEXT("Una señal del voltaje"),TEXT("Una sonda cargada se reparte según el potencial. Para traducir la señal a milivoltios hay que calibrarla y controlar otros efectos.")};
    case 97:return {TEXT("La propuesta de Mitchell"),TEXT("En 1961, Peter Mitchell propuso que la respiración y la síntesis de ATP podían acoplarse por medio de un gradiente de protones.")};
    case 98:return {TEXT("¿Puede la luz separar protones?"),TEXT("En una vesícula, la bacteriorrodopsina usa luz para bombear H⁺ hacia el interior. La separación almacena energía.")};
    case 99:return {TEXT("Una fuente distinta de energía"),TEXT("En presencia de ADP y fosfato, el retorno de protones por la ATP sintasa permitió formar ATP al iluminar la preparación.")};
    case 100:return {TEXT("Seguí un protón hacia la matriz"),TEXT("Para el pH y el voltaje, restá siempre en el mismo orden. Al valor de la matriz le quitás el del espacio intermembrana.")};
    case 101:return {TEXT("Del pH a la actividad de H⁺"),TEXT("Dividí la actividad exterior por la de la matriz. El resultado es diez elevado a la diferencia de pH.")};
    case 102:return {TEXT("De una partícula a un mol"),TEXT("Un mol reúne unos 6,022 × 10²³ protones. La energía que ves debajo corresponde a ese conjunto de partículas.")};
    case 103:return {TEXT("Aislá el efecto del pH"),TEXT("Al igualar el potencial de ambos lados, la contribución eléctrica se anula. Queda el efecto de la diferencia de pH.")};
    case 104:return {TEXT("Aislá el efecto del voltaje"),TEXT("Cuando el pH coincide a ambos lados, sólo aporta el voltaje. La carga de un mol de H⁺ es de unos 96 485 culombios.")};
    case 105:return {TEXT("Sumá las dos contribuciones"),TEXT("El cambio de energía libre suma un término químico y otro eléctrico. El signo indica qué sentido favorece la diferencia total.")};
    case 106:return {TEXT("Cuánto trabajo queda disponible"),TEXT("La caída de energía libre limita el trabajo aprovechable. Es un máximo ideal que disminuye con las pérdidas.")};
    case 107:return {TEXT("Dos efectos que se compensan"),TEXT("Cuando el voltaje compensa el efecto del pH, un protón puede moverse en ambos sentidos sin una preferencia neta.")};
    case 108:return {TEXT("Cuando entrar cuesta energía"),TEXT("Un voltaje opuesto suficientemente grande puede invertir la tendencia. El costo de sintetizar ATP se calcula por separado.")};
    case 114:return {TEXT("Reconocé los módulos"),TEXT("La vista separa el anillo, el eje, el soporte y la cabeza para mostrar cómo encajan. Sus posiciones separadas son explicativas.")};
    case 115:return {TEXT("Qué revelan las piezas ausentes"),TEXT("Al comparar complejos incompletos en células humanas se propuso qué módulos podían asociarse antes que otros.")};
    case 116:return {TEXT("La unión que transmite el giro"),TEXT("El anillo se comunica con el eje. El soporte externo mantiene la cabeza en posición mientras el eje gira en su interior.")};
    case 117:return {TEXT("Dos vías separadas"),TEXT("Una vía se abre al espacio intermembrana y la otra a la matriz. El protón cambia de acceso porque el anillo transporta el sitio de unión.")};
    case 118:return {TEXT("Al recibir un protón"),TEXT("Seguí el glutamato 58 de una pieza c. Al recibir H⁺, su grupo ácido se neutraliza y puede avanzar por el entorno graso.")};
    case 119:return {TEXT("Qué significa protonar"),TEXT("El glutamato tiene un grupo que puede captar H⁺. La carga de ese grupo pasa de negativa a neutra.")};
    case 120:return {TEXT("El mismo sitio vuelve al agua"),TEXT("El grupo se desplaza con el anillo hasta la vía que se abre a la matriz. Allí puede liberar el protón.")};
    case 121:return {TEXT("Una carga fija orienta el giro"),TEXT("La arginina 159 pertenece a la subunidad a. Su carga positiva interactúa con el grupo negativo que vuelve a quedar expuesto.")};
    case 122:return {TEXT("En el sentido de las agujas"),TEXT("Ubicate del lado de la membrana y mirá hacia la cabeza. En esta vista el giro de síntesis es horario.")};
    case 123:return {TEXT("Cuatro vistas del mismo complejo"),TEXT("Las reconstrucciones por criomicroscopía muestran distintas orientaciones. El visor interpola entre ellas con el soporte como referencia.")};
    case 124:return {TEXT("Ocho sitios en una vuelta"),TEXT("Al dividir los 360° del anillo entre ocho sitios se obtienen 45° de separación media. Ese valor describe la geometría.")};
    case 125:return {TEXT("El límite de trabajo por vuelta"),TEXT("Tomá la energía disponible por protón y multiplicala por ocho. El trabajo útil depende también de la carga y de las pérdidas.")};
    case 126:return {TEXT("Un eje con forma asimétrica"),TEXT("Al girar, el eje cambia su contacto con tres cavidades. Cada una está en una etapa distinta del ciclo.")};
    case 127:return {TEXT("Retener y soltar"),TEXT("La afinidad expresa qué tan favorable es la unión. La misma cavidad debe retener los reactivos y después liberar el producto.")};
    case 128:return {TEXT("Cómo se midió la afinidad"),TEXT("Adachi y su equipo controlaron el ángulo con imanes. Marcas fluorescentes permitieron seguir la unión y la salida de los nucleótidos.")};
    case 129:return {TEXT("Tres sitios que se turnan"),TEXT("Seguí una sola fila. Al cambiar la posición del eje, ese sitio recibe ADP y fosfato, favorece la formación de ATP y lo libera.")};
    case 130:return {TEXT("Ocho protones y tres ATP"),TEXT("En la ATP sintasa animal hay ocho piezas en el anillo y tres sitios catalíticos en la cabeza. El transporte añade otros costos.")};
    case 131:return {TEXT("La reacción inversa"),TEXT("La cabeza aislada consume ATP al hacerlo reaccionar con agua. Se liberan ADP y fosfato, y el eje gira en sentido antihorario.")};
    case 132:return {TEXT("Cómo hicieron visible el giro"),TEXT("Noji y su equipo unieron un filamento fluorescente al eje de una cabeza bacteriana. El extremo permitió seguir la rotación al consumir ATP.")};
    case 133:return {TEXT("¿Y si hacemos girar el eje?"),TEXT("Itoh y su equipo forzaron el giro de síntesis mediante una esfera magnética. Una reacción luminosa permitió detectar ATP en el medio.")};
    case 134:return {TEXT("Un intercambio en la membrana"),TEXT("Un transportador distinto de la ATP sintasa intercambia ATP de la matriz por ADP del espacio intermembrana.")};
    case 135:return {TEXT("También debe llegar el fosfato"),TEXT("La síntesis requiere ADP y fosfato inorgánico. Un segundo transportador aporta fosfato a la matriz.")};
    default:return {TEXT("ATP sintasa"),TEXT("Seguí el eje desde el anillo hasta los tres sitios de la cabeza.")};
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
    FString identidad=EsBacteria()?TEXT("F₁ bacteriana   ·   PDB 9AVJ"):EsLuz()?TEXT("Vesícula   ·   corte explicativo"):
        EsTransporte()?TEXT("Membrana interna   ·   corte"):TEXT("ATP sintasa humana   ·   PDB 8H9S");
    if(EsCabeza()&&!EsBacteria())identidad=TEXT("Cabeza F₁ humana   ·   PDB 8H9S");
    const double wi=FMath::Min(.49*ancho,p.Mide(identidad,11.5,true)+22.);
    rotulo(iz+10.,top+8.,wi,identidad,Marfil);
    const FString modo=EsBacteria()||EsLuz()?TEXT("Recreación del experimento"):EsEnsamble()?TEXT("Montaje ilustrativo"):TEXT("Movimiento ilustrativo");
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
    const double unidades[]={.1,.2,.5,1.,2.,5.,10.,20.,50.};
    double nm=.1;
    for(const double k:unidades)if(k*Vista.Escala<95.)nm=k;
    const double tramo=nm*Vista.Escala;
    const double sx=iz+21.,sy=pie-21.;
    p.Caja(sx-10.,sy-15.,tramo+99.,29.,Fondo,.95f);
    p.Linea2(sx,sy,sx+tramo,sy,Gris,2.);
    for(double xt:{sx,sx+tramo})p.Linea2(xt,sy-4.,xt,sy+4.,Gris,1.75);
    p.Txt(sx+tramo+9.,sy-10.,FString(TEXT("≈ "))+Numero(nm,false,nm>=1.?0:1)+TEXT(" nm"),11.5,Marfil,true,74.);
    const FString detalle=EsBacteria()?TEXT("Indicador y moléculas fuera de escala"):
        EsLuz()?TEXT("Bomba 1C3W   ·   sintasa humana de referencia"):
        EsTransporte()?TEXT("Intercambiador 1OKC   ·   transporte ilustrativo"):
        EsCanal()?TEXT("Corte en a   ·   sin bicapa   ·   H⁺ ampliados"):
        Modo==1?TEXT("Trazas de carbonos alfa   ·   sin IF1"):
        EsCabeza()?TEXT("Sitios de unión   ·   marcadores ampliados"):TEXT("Forma experimental   ·   sin inhibidor IF1");
    const double wd=FMath::Min(ancho*.64,p.Mide(detalle,11.5,true)+24.);
    rotulo(de-wd-12.,sy-15.,wd,detalle,Gris);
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
        if(Activo)P.Boton(X+x,Y+y,w,36.,texto,FString(TEXT("ver.tur."))+orden,puesto,12.);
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
        if(Activo)P.Hit(a,Y+y-14.,w,28.,FString(TEXT("ver.tur."))+orden);
    }
    void Dato(double x,double y,double w,const FString& k,const FString& v,uint32 c)const
    {
        P.Caja(X+x,Y+y,w,73.,Fila);
        P.Caja(X+x,Y+y,3.,73.,c);
        T(x+12.,y+7.,k,11.7,Gris,false,w-23.);
        T(x+12.,y+28.,v,21.,c,true,w-23.);
    }
    void Gradiente()const;
    void Rueda()const;
    void Rotacion()const;
    void TresSitios()const;
    void AjustesGiro()const;
    void Ensamble()const;
    void Luz()const;
    void Transporte()const;
    void Cuerpo()const;
};

void FPanel::Gradiente()const
{
    const auto& g=S.Grad;
    const double pe=7.+g.pH;
    const int signo=g.Sentido();
    const uint32 color=signo>0?Verde:signo<0?Coral:Dorado;
    T(0.,130.,TEXT("pH de la matriz"),14.,Marfil,true,W*.44);
    T(W*.43,128.,Numero(pe)+TEXT("      ΔpH ")+Numero(g.pH,true),15.,Celeste,true,W*.57,2);
    Carril(167.,(g.pH+1.5)/3.,.5,Celeste,TEXT("ph"));
    T(0.,180.,TEXT("5,50"),11.3,Gris,false,80.);
    T(0.,180.,TEXT("Exterior fijo en 7,00"),11.3,Gris,false,W,1);
    T(W-80.,180.,TEXT("8,50"),11.3,Gris,false,80.,2);
    T(0.,211.,TEXT("Voltaje de la matriz respecto del exterior"),13.7,Marfil,true,W*.68);
    T(W*.66,209.,FString(TEXT("Δψ "))+Numero(g.mV,true)+TEXT(" mV"),15.,Dorado,true,W*.34,2);
    Carril(247.,(g.mV+200.)/300.,2./3.,Dorado,TEXT("mv"),0,(g.VoltajeNulo()+200.)/300.);
    T(0.,259.,TEXT("−200 mV"),11.3,Gris,false,105.);
    T(0.,259.,FString(TEXT("Equilibrio a "))+Numero(g.VoltajeNulo(),true)+TEXT(" mV"),11.3,Dorado,false,W,1);
    T(W-105.,259.,TEXT("+100 mV"),11.3,Gris,false,105.,2);
    const double w=(W-16.)/3.;
    Dato(.0,293.,w,TEXT("Por el pH"),Numero(g.Quimica(),true),Celeste);
    Dato(w+8.,293.,w,TEXT("Por el voltaje"),Numero(g.Electrica(),true),Dorado);
    Dato(2.*w+16.,293.,w,TEXT("ΔG de entrada"),Numero(g.Total(),true),color);
    T(.0,376.,TEXT("kJ por mol de H⁺   ·   37 °C"),12.4,Gris,false,.49*W);
    T(.48*W,374.,signo>0?TEXT("Se favorece la entrada"):signo<0?TEXT("Entrar requiere trabajo"):TEXT("Equilibrio de H⁺"),14.,color,true,.52*W,2);
    FString lectura;
    if(S.Paso==95||S.Paso==96)lectura=TEXT("Las sondas son ilustrativas. Los valores del panel pertenecen a un ejemplo hipotético.");
    else if(S.Paso==101||S.Paso==94||S.Paso==92)
        lectura=FString(TEXT("Actividad de H⁺ exterior dividida por la de la matriz = "))+Numero(g.Actividad(),false,2)+TEXT(". Los puntos son símbolos ampliados.");
    else if(S.Paso==102)lectura=TEXT("El cambio de energía se expresa por mol de protones. El modelo compara los dos lados de la misma membrana.");
    else if(signo==0)lectura=TEXT("Se compensan los efectos del pH y del voltaje. Sigue habiendo movimiento térmico a ambos lados.");
    else if(signo<0)lectura=FString(TEXT("El costo de entrada es de "))+Numero(g.Total())+TEXT(" kJ/mol. La tendencia espontánea del protón apunta hacia fuera.");
    else lectura=FString(TEXT("Como máximo quedan disponibles "))+Numero(g.Disponible())+TEXT(" kJ/mol de H⁺. La velocidad de la síntesis depende de otros factores.");
    L(408.,lectura);
    R(467.);
    if(Activo)
    {
        const double boton=(W-24.)/4.;
        Boton(.0,481.,boton,TEXT("Sólo pH"),TEXT("solo.ph"),FMath::Abs(g.mV)<.001&&FMath::Abs(g.pH)>.001);
        Boton(boton+8.,481.,boton,TEXT("Sólo voltaje"),TEXT("solo.mv"),FMath::Abs(g.pH)<.001&&FMath::Abs(g.mV)>.001);
        Boton(boton*2.+16.,481.,boton,TEXT("Equilibrio"),TEXT("equilibrio"),signo==0);
        Boton(boton*3.+24.,481.,boton,TEXT("Volver a la guía"),TEXT("guia"));
        T(0.,531.,TEXT("Arrastrá los dos controles. La marca dorada indica el voltaje de equilibrio."),12.,Gris);
    }
    else
    {
        T(0.,480.,TEXT("ΔG = 0,09649 × Δψ − 5,938 × ΔpH"),16.,Marfil,true,W,1);
        T(0.,521.,TEXT("Ejemplo hipotético a 37 °C   ·   Δψ en mV   ·   ΔG en kJ/mol de H⁺"),12.6,Gris,false,W,1);
    }
}
void FPanel::Rueda()const
{
    const UV c(X+108.,Y+244.);
    const double a=Radianes(S.Angulo()-90.);
    Circulo(P,c,71.,Regla,2.);
    Circulo(P,c,47.,Regla,1.);
    for(int j=0;j<8;++j)
    {
        const double t=a+j*.25*Pi;
        const UV q=c+Polo(69.,t);
        const uint32 color=j==0?Dorado:j==1&&S.Paso==124?Celeste:Verde;
        Disco(P,q,13.2,color);Disco(P,q,8.,Fila);
        if(j==0)Disco(P,q,4.4,color);
    }
    Circulo(P,c,89.,S.Paso==124?Dorado:Verde,2.6,S.Paso==124?a:a-1.64,S.Paso==124?a+Pi*.25:a);
    if(S.Paso!=124)Flecha(P,c+Polo(89.,a-.10),c+Polo(89.,a),Verde,2.6);
    T(61.,218.,Numero(S.Angulo(),false,1)+TEXT("°"),16.5,Marfil,true,94.,1);
    T(61.,251.,TEXT("EJE"),10.6,Gris,true,94.,1);
}
void FPanel::Rotacion()const
{
    Rueda();
    const double x=229.,w=W-x;
    if(S.Paso==123)
    {
        const TCHAR* ids[]={TEXT("8H9S"),TEXT("8H9T"),TEXT("8H9V"),TEXT("8H9U")};
        const TCHAR* res[]={TEXT("2,53 Å"),TEXT("2,77 Å"),TEXT("3,02 Å"),TEXT("2,61 Å")};
        T(x,131.,TEXT("PDB"),11.,Gris,true,w*.33);
        T(x+w*.30,131.,TEXT("Resolución"),11.,Gris,true,w*.36);
        T(x+w*.66,131.,TEXT("Azimut del eje"),11.,Gris,true,w*.34,2);
        for(int j=0;j<4;++j)
        {
            const int cercano=S.Angulo()>.5*(Estados[S.Tramo]+Estados[S.Tramo+1])?(S.Tramo+1)%4:S.Tramo;
            const bool tramo=cercano==j;
            const double yo=157.+42.*j;
            P.Caja(X+x-7.,Y+yo-3.,w+7.,34.,tramo?Acento:Fila);
            T(x+3.,yo,ids[j],13.7,tramo?Verde:Marfil,true,w*.28);
            T(x+w*.30,yo,res[j],13.,Gris,false,w*.34);
            T(x+w*.66-8.,yo,Numero(Estados[j],false,1)+TEXT("°"),13.4,Marfil,true,w*.34,2);
            if(Activo)P.Hit(X+x-7.,Y+yo-3.,w+7.,34.,FString::Printf(TEXT("ver.tur.estado%d"),j));
        }
        T(0.,347.,TEXT("Se resalta el ángulo de referencia más cercano. El orden no mide el tiempo."),12.3,Gris);
    }
    else if(S.Paso==125)
    {
        Dato(x,149.,w,TEXT("Trabajo ideal por vuelta"),Numero(S.Grad.TrabajoVuelta(),false,1)+TEXT(" pN·nm"),Verde);
        Dato(x,233.,w,TEXT("Par medio ideal"),Numero(S.Grad.ParMedio())+TEXT(" pN·nm"),Dorado);
        T(0.,347.,TEXT("Para 8 H⁺ y 17,44 kJ/mol disponibles por H⁺. El par medio es el trabajo dividido por 2π."),12.4,Gris);
    }
    else if(S.Paso==122||S.Paso==124)
    {
        T(x,151.,S.Paso==122?TEXT("REFERENCIA DE LA VISTA"):TEXT("SEPARACIÓN MEDIA"),11.7,Gris,true,w);
        T(x,180.,S.Paso==122?TEXT("Hacia la cabeza"):TEXT("360° ÷ 8 = 45°"),19.7,Marfil,true,w);
        T(x,241.,S.Paso==122?TEXT("DURANTE LA SÍNTESIS"):TEXT("SITIOS CATALÍTICOS"),11.7,Gris,true,w);
        T(x,271.,S.Paso==122?TEXT("Giro horario"):TEXT("3 por vuelta completa"),19.7,Verde,true,w);
        T(0.,347.,S.Paso==122?TEXT("El anillo mueve el eje central. El soporte mantiene orientada la cabeza."):
            TEXT("El ángulo entre sitios del anillo se distingue de los pasos químicos del eje."),12.4,Gris);
    }
    else
    {
        const V c=S.Mover(9,V::ZeroVector);
        const double phi=Rumbo(S.Mover(9,Glutamato[1])-c)*180./Pi;
        const bool ocupado=phi>=24.||phi< -43.;
        const TCHAR* titulo=ocupado?TEXT("Grupo neutro"):TEXT("Grupo negativo");
        T(x,149.,TEXT("GLUTAMATO 58   ·   PIEZA MARCADA"),11.8,Gris,true,w);
        T(x,178.,titulo,19.5,ocupado?Verde:Coral,true,w);
        T(x,220.,TEXT("−COO⁻ + H⁺"),17.3,Marfil,true,w*.46);
        T(x+w*.65,220.,TEXT("−COOH"),17.3,Marfil,true,w*.35);
        Flecha(P,UV(X+x+w*.48,Y+230.),UV(X+x+w*.60,Y+230.),Gris,1.5);
        Flecha(P,UV(X+x+w*.60,Y+240.),UV(X+x+w*.48,Y+240.),Gris,1.5);
        T(x,268.,S.Paso==121?TEXT("Arg159 queda en la parte fija"):ocupado?TEXT("El sitio se desplaza unido a H⁺"):TEXT("El sitio puede captar H⁺"),13.2,Gris,false,w);
        T(0.,347.,TEXT("La carga corresponde al grupo ácido. Las vías ilustran el mecanismo propuesto."),12.3,Gris);
    }
}
void FPanel::TresSitios()const
{
    const bool inv=S.Inverso();
    T(.0,129.,TEXT("CAVIDAD"),11.1,Gris,true,W*.24);
    T(.20*W,129.,TEXT("FUNCIÓN DEL SITIO"),11.1,Gris,true,.45*W);
    T(.66*W,129.,TEXT("FOSFATOS"),11.1,Gris,true,.34*W,1);
    for(int i=0;i<3;++i)
    {
        const double f=Et::FaseSitio(S.Rotacion,i,inv);
        const int e=int(f*3.);
        const double y=153.+i*58.;
        const uint32 c=TonoSitio(e);
        P.Caja(X,Y+y,W,51.,Fila);P.Caja(X,Y+y,3.,51.,c);
        T(14.,y+10.,FString::Printf(TEXT("β %d"),i+1),15.5,Mora,true,.17*W);
        T(.20*W,y+11.,EtapaSitio(e,inv),14.,c,true,.445*W);
        const double k=inv?1.-Suave(f,.365,.566):Suave(f,.365,.566);
        const double z=X+.68*W;
        const double sep=FMath::Min(26.,.038*W),centro=Y+y+25.;
        P.Caja(z,centro-12.,46.,24.,0x285069);
        T(.68*W,y+15.,TEXT("A"),11.4,Celeste,true,46.,1);
        const UV ad(z+46.,centro),a(z+46.+.78*sep,centro),b(a.X+sep,centro),d(b.X+sep+(1.-k)*.98*sep,centro);
        LineaCorta(P,ad,b,Gris,2.);
        if(k>.94)LineaCorta(P,b,d,Gris,2.);
        else if(k<.47)T(b.X-X+.44*sep,y+13.,TEXT("+"),13.,Gris,true,sep,1);
        Disco(P,a,7.7,Dorado);Disco(P,b,7.7,Dorado);Disco(P,d,7.7,Verde);
    }
    T(0.,335.,TEXT("A = adenosina    ·    Dos fosfatos en ADP, tres en ATP    ·    Pi = fosfato inorgánico"),11.9,Gris);
    const FString leyenda=S.Paso==132?TEXT("Noji y cols., 1997   ·   El filamento registra el giro de una sola molécula."):
        S.Paso==133?TEXT("Itoh y cols., 2004   ·   La esfera impone el giro de síntesis."):
        S.Paso==128?TEXT("Adachi y cols., 2012   ·   Las etapas resumen cambios graduales de afinidad."):
        inv?TEXT("Hidrólisis de ATP   ·   Giro antihorario visto desde el lado de la membrana."):
        S.Paso==130?TEXT("Balance ideal   ·   8 H⁺ por 3 ATP   ·   Unos 2,67 H⁺ por ATP en el anillo."):
        TEXT("Cada sitio completa una secuencia por vuelta. Las tres filas cambian a la vez.");
    T(0.,360.,leyenda,12.3,Marfil,true);
}
void FPanel::AjustesGiro()const
{
    R(393.);
    const bool inverso=S.Inverso();
    const uint32 c=inverso?Coral:Verde;
    const FString accion=S.ManualAngulo?TEXT("Posición elegida"):S.EsCanal()?TEXT("Posición del eje"):
        inverso?TEXT("Hidrólisis   ·   giro antihorario"):S.Paso==133?TEXT("Giro horario impuesto"):TEXT("Síntesis   ·   giro horario");
    T(0.,406.,accion,14.,c,true,W*.68);
    T(.68*W,403.,Numero(S.Angulo(),false,1)+TEXT("°"),17.,Marfil,true,.32*W,2);
    Carril(452.,S.Angulo()/360.,0.,c,TEXT("angulo"),S.Paso==124?8:3);
    T(.0,463.,TEXT("0°"),10.9,Gris,false,62.);
    const int n=S.Paso==124?8:3;
    for(int j=1;j<n;++j)
    {
        const double x=6.+(W-12.)*j/n;
        T(x-26.,463.,FString::FromInt(360*j/n)+TEXT("°"),10.9,Gris,false,52.,1);
    }
    T(W-64.,463.,TEXT("360°"),10.9,Gris,false,64.,2);
    if(Activo)
    {
        const double w=(W-16.)/3.;
        Boton(0.,501.,w,S.EsCanal()||S.Paso==124?TEXT("Avanzar 45°"):TEXT("Avanzar 120°"),TEXT("paso"));
        Boton(w+8.,501.,w,S.Modo==1?TEXT("Ver superficie"):TEXT("Ver plegamiento"),TEXT("cinta"),S.Modo==1);
        Boton(w*2.+16.,501.,w,TEXT("Volver a la guía"),TEXT("guia"));
    }
    else
    {
        const FString origen=S.EsBacteria()?TEXT("F₁ de Bacillus PS3    ·    PDB 9AVJ    ·    Sin anillo de membrana"):
            TEXT("Criomicroscopía humana    ·    8H9S, 8H9T, 8H9V y 8H9U");
        T(.0,498.,origen,12.6,Marfil,true,W,1);
        T(.0,525.,S.EsBacteria()?TEXT("Recreación con una estructura de referencia. El indicador se dibuja fuera de escala."):
            TEXT("Posiciones interpoladas para explicar el giro. El ritmo es ilustrativo."),11.8,Gris,false,W,1);
    }
}

void FPanel::Ensamble()const
{
    const TCHAR* nombre[]={TEXT("Anillo c"),TEXT("Eje central"),TEXT("Soporte lateral"),TEXT("Cabeza F₁")};
    const TCHAR* funcion[]={TEXT("Ocho piezas móviles en la membrana"),TEXT("Transmite el giro hacia la cabeza"),TEXT("Sujeta la cabeza al sector de membrana"),TEXT("Tres sitios catalíticos entre α y β")};
    constexpr uint32 colores[]={Verde,Dorado,Coral,Mora};
    for(int j=0;j<4;++j)
    {
        const double y=133.+j*55.;
        P.Caja(X,Y+y,W,49.,Fila);
        P.Caja(X,Y+y,3.,49.,colores[j]);
        T(14.,y+11.,nombre[j],14.4,colores[j],true,.30*W);
        T(.35*W,y+12.,funcion[j],13.3,Marfil,false,.63*W);
    }
    T(.0,365.,TEXT("Dos genomas aportan las instrucciones"),15.,Marfil,true);
    L(397.,TEXT("Los genes mitocondriales MT-ATP6 y MT-ATP8 codifican dos subunidades de la membrana. Las demás se codifican en el núcleo."));
    R(467.);
    if(Activo)
    {
        const double w=(W-24.)*.25;
        Boton(.0,482.,w,TEXT("Separar"),TEXT("separar"),S.Explotado==1);
        Boton(w+8.,482.,w,TEXT("Ensamblar"),TEXT("juntar"),S.Explotado==2);
        Boton(w*2.+16.,482.,w,S.Modo==1?TEXT("Superficie"):TEXT("Plegamiento"),TEXT("cinta"),S.Modo==1);
        Boton(w*3.+24.,482.,w,TEXT("Volver a la guía"),TEXT("guia"));
    }
    else T(.0,484.,TEXT("He y cols., 2018   ·   Comparación de complejos humanos incompletos"),13.,Marfil,true);
    T(.0,532.,TEXT("Las distancias entre módulos separados y el orden del dibujo son ilustrativos."),11.9,Gris);
}
void FPanel::Luz()const
{
    const bool luz=S.Encendida();
    const double x=X+.5*W,y=Y+248.;
    const uint32 c=luz?Dorado:GrisSuave;
    const UV centro(x,y);
    Circulo(P,centro,91.,0x40637A,6.);
    Circulo(P,centro,80.,0x29465D,4.);
    for(int i=0;i<18;++i)
    {
        const double ang=i*(2.*Pi/18.);
        if(FMath::Abs(FMath::Sin(ang))<.24)continue;
        LineaCorta(P,centro+Polo(80.,ang),centro+Polo(91.,ang),0x34566A,3.);
    }
    P.Caja(x-105.,y-22.,42.,44.,0x71429C);
    P.Caja(x+64.,y-22.,42.,44.,0x257869);
    T(0.,202.,TEXT("Luz"),14.2,c,true,.28*W,1);
    T(0.,273.,TEXT("Bomba de H⁺"),12.4,Mora,true,.28*W,1);
    T(W*.72,202.,TEXT("ATP sintasa"),12.3,Verde,true,.28*W,1);
    T(W*.72,273.,TEXT("ADP + Pi"),12.4,Gris,true,.28*W,1);
    T(W*.5-66.,194.,TEXT("Interior"),11.5,Gris,false,132.,1);
    if(luz)
    {
        Flecha(P,UV(x-157.,y),UV(x-48.,y),Dorado,2.6);
        if(S.Paso==99)Flecha(P,UV(x+48.,y),UV(x+157.,y),Verde,2.6);
    }
    const int cant=luz?9:3;
    for(int j=0;j<cant;++j)Disco(P,UV(x-31.+31.*(j%3),y-8.+19.*(j/3)),4.4,Dorado);
    T(0.,359.,luz?(S.Paso==98?TEXT("La luz permite acumular protones"):TEXT("Con luz se detectó formación de ATP")):TEXT("Sin luz cesa el bombeo impulsado por fotones"),15.,c,true,W,1);
    L(403.,TEXT("Racker y Stoeckenius, 1974. La vesícula reunió una bomba sensible a la luz y una maquinaria de síntesis de origen mitocondrial."));
    R(467.);
    if(Activo)
    {
        const double w=(W-16.)/3.;
        Boton(.0,482.,w,luz?TEXT("Apagar la luz"):TEXT("Encender la luz"),TEXT("luz"),luz);
        Boton(w+8.,482.,w,S.Modo==1?TEXT("Superficie"):TEXT("Plegamiento"),TEXT("cinta"),S.Modo==1);
        Boton(w*2.+16.,482.,w,TEXT("Volver a la guía"),TEXT("guia"));
    }
    else T(.0,483.,TEXT("Vesícula experimental   ·   El panel izquierdo amplía una zona de la membrana."),12.9,Marfil,true);
    T(0.,530.,TEXT("Se usan estructuras posteriores para ilustrar el principio del experimento."),11.9,Gris);
}
void FPanel::Transporte()const
{
    const double a=.283*W,b=.717*W;
    T(0.,138.,TEXT("ESPACIO INTERMEMBRANA"),11.8,Gris,true,W,1);
    const double q=Y+254.;
    P.Caja(X,Y+228.,W,52.,0x142D43);
    for(int j=0;j<=28;++j)
    {
        const double x=X+8.+(W-16.)*j/28.;
        if(FMath::Abs(x-X-a)<62.||FMath::Abs(x-X-b)<49.)continue;
        for(double signo:{-1.,1.})
        {
            Disco(P,UV(x,q+signo*21.),5.1,0x507795);
            P.Caja(x-3.,q+(signo>0?1.:-17.),2.,16.,0x38536A);
            P.Caja(x+1.,q+(signo>0?1.:-17.),2.,16.,0x38536A);
        }
    }
    P.Caja(X+a-56.,q-32.,112.,64.,0x265488);
    P.Caja(X+b-42.,q-32.,84.,64.,0x684A9A);
    for(int j=0;j<3;++j)
    {
        const double x=j==0?a-25.:j==1?a+25.:b;
        const uint32 c=j==0?Verde:j==1?Celeste:Dorado;
        const bool sube=j==0;
        Flecha(P,UV(X+x,q+(sube?58.:-58.)),UV(X+x,q+(sube?-58.:58.)),c,2.6);
        T(x-31.,173.,j==0?TEXT("ATP"):j==1?TEXT("ADP"):TEXT("Pi"),11.8,c,true,62.,1);
    }
    T(0.,320.,TEXT("MATRIZ"),11.8,Gris,true,W,1);
    T(.0,355.,TEXT("ATP por ADP"),14.5,Celeste,true,.54*W,1);
    T(.53*W,355.,TEXT("Entrada de fosfato"),14.5,Mora,true,.47*W,1);
    L(400.,S.Paso==134?TEXT("El intercambio ocurre en etapas. Al salir una molécula de ATP puede ingresar una de ADP para otra ronda de síntesis."):
        TEXT("El fosfato entra por una proteína distinta. Las flechas resumen el balance de moléculas y omiten el detalle del acoplamiento iónico."));
    R(465.);
    if(Activo)
    {
        const double w=(W-8.)*.5;
        Boton(.0,480.,w,S.Modo==1?TEXT("Ver superficie"):TEXT("Ver plegamiento"),TEXT("cinta"),S.Modo==1);
        Boton(w+8.,480.,w,TEXT("Volver a la guía"),TEXT("guia"));
    }
    else T(.0,484.,TEXT("PDB 1OKC   ·   Referencia bovina del intercambiador de ADP y ATP"),13.,Marfil,true);
    T(.0,528.,TEXT("Se indica el transporte neto. La estructura de 1OKC se obtuvo con un inhibidor."),11.8,Gris);
}
void FPanel::Cuerpo()const
{
    const auto texto=Lectura(S.Paso);
    const TCHAR* area=S.EsGradiente()?TEXT("BIOFÍSICA   /   EJEMPLO A 37 °C"):
        S.EsLuz()?TEXT("BIOLOGÍA EXPERIMENTAL   /   1974"):
        S.EsEnsamble()?TEXT("ANATOMÍA MOLECULAR   /   ENSAMBLAJE"):
        S.EsBacteria()?TEXT("BIOLOGÍA EXPERIMENTAL   /   F₁ BACTERIANA"):
        S.EsTransporte()?TEXT("TRANSPORTE   /   MEMBRANA INTERNA"):
        S.EsCanal()?TEXT("BIOFÍSICA   /   VÍAS DE ACCESO"):
        S.Paso>=126?TEXT("CATÁLISIS   /   TRES SITIOS"):
        TEXT("MOTOR MOLECULAR   /   ACOPLAMIENTO");
    T(.0,13.,area,11.7,Verde,true,W*.78);
    const TCHAR* ref=S.Paso==132?TEXT("Noji, 1997"):S.Paso==133?TEXT("Itoh, 2004"):S.Paso==128?TEXT("Adachi, 2012"):
        S.EsEnsamble()?TEXT("He, 2018"):S.EsLuz()?TEXT("Racker, 1974"):S.Paso==97?TEXT("Mitchell, 1961"):
        S.EsGradiente()?TEXT("H⁺ a la matriz"):S.EsTransporte()?TEXT("Intercambio"):S.EsBacteria()?TEXT("F₁ aislada"):TEXT("Lai, 2023");
    T(W*.77,13.,ref,11.1,GrisSuave,false,W*.23,2);
    T(.0,34.,texto.Titulo,21.7,Marfil,true);
    L(75.,texto.Lectura,2,Gris,13.45);
    if(S.EsGradiente())Gradiente();
    else if(S.EsLuz())Luz();
    else if(S.EsEnsamble())Ensamble();
    else if(S.EsTransporte())Transporte();
    else
    {
        if(S.Paso<126)Rotacion();
        else TresSitios();
        AjustesGiro();
    }
}
void FVisor::Pintar(FAstraPintor& p,double x,double y,double w,double h) const
{
    PintarModelo(p);
    p.Caja(x,y,w,h,Fondo);
    p.Caja(x,y,1.,h,Regla);
    const double margen=FMath::Max(20.,(w-824.)*.5);
    const FPanel panel{*this,p,x+margen,y+FMath::Max(0.,h-574.)*.39,w-2.*margen,!p.A.Grabador};
    panel.Cuerpo();
}
bool FVisor::Orden(const FString& orden,double frac)
{
    const FString clave=orden.Mid(8);
    if(clave==TEXT("guia")){Reponer();return true;}
    if(clave==TEXT("cinta")){Modo=Modo==1?2:1;return true;}
    if(EsEnsamble()&&(clave==TEXT("separar")||clave==TEXT("juntar")))
    {Explotado=clave==TEXT("separar")?1:2;return true;}
    if(EsLuz()&&clave==TEXT("luz"))
    {
        LuzElegida=ManualLuz?!LuzElegida:!Encendida();
        ManualLuz=true;return true;
    }
    if(EsGradiente())
    {
        if(clave==TEXT("ph"))Grad.MoverPH(frac);
        else if(clave==TEXT("mv"))Grad.MoverMV(frac);
        else if(clave==TEXT("solo.ph"))Grad.Caso(103);
        else if(clave==TEXT("solo.mv"))Grad.Caso(104);
        else if(clave==TEXT("equilibrio"))Grad.Igualar();
        else return false;
        ManualEnergia=true;return true;
    }
    if(!ConControlAngular())return false;
    if(clave==TEXT("angulo"))AnguloManual=360.*frac;
    else if(clave==TEXT("paso"))
    {
        const double paso=EsCanal()||Paso==124?45.:120.;
        AnguloManual=360.*Fase((Angulo()+(Inverso()?-paso:paso))/360.);
    }
    else if(Paso==123&&clave.StartsWith(TEXT("estado"))&&clave.Len()==7&&clave[6]>='0'&&clave[6]<='3')
        AnguloManual=Estados[clave[6]-'0'];
    else return false;
    ManualAngulo=true;return true;
}
