// Datos de imagen y gráficos. Las cantidades del balance y de la curva se
// recalculan para cada posición del observador. El reloj de la película permanece aparte.
struct FCartaFibra
{
    Pincel& P;
    const FVisor& A;
    const FValores& M;
    double X,Y,W,H;
    int N()const{return M.Paso;}
    void T(double x,double y,double w,const FString& txt,double tam=12.5,uint32 c=Claro,bool g=false,int al=0)const
    {
        P.Txt(X+x,Y+y,txt,tam,c,g,w,al);
    }
    void Lp(double x,double y,double w,const FString& txt,double tam=12.5,uint32 c=Gris,int filas=2)const
    {
        P.Parrafo(X+x,Y+y,w,txt,tam,c,filas);
    }
    void Ln(double x,double y,double xx,double yy,uint32 c,double grosor=1.4,float alpha=1.f)const
    {
        P.Linea2(X+x,Y+y,X+xx,Y+yy,c,grosor,alpha);
    }
    void Rect(double x,double y,double w,double h,uint32 c,float alpha=1.f)const
    {
        if(w>.02&&h>.02)P.Caja(X+x,Y+y,w,h,c,alpha);
    }
    void Dot(double x,double y,double r,uint32 color)const{PuntoF(P,X+x,Y+y,r,color);}
    void Encabezado(const FString& t,const FString& d=FString())const
    {
        const double w=FMath::Min(W*.492,P.Mide(d,11.4,true)+10.);
        T(16.,12.,W-w-33.,t,12.7,Claro,true);
        if(!d.IsEmpty())T(W-16.-w,13.,w,d,11.4,Azul,true,2);
    }
    void Valores(double y,const FString& titulo,const FString& numero,double parte,uint32 c,double ancho=124.)const
    {
        const double largo=W-ancho-174.;
        T(16.,y-9.,ancho-12.,titulo,12.3,Gris,true);
        Rect(ancho+14.,y-5.,largo,11.,Borde);
        Rect(ancho+14.,y-5.,largo*Lim(parte),11.,c);
        T(ancho+largo+23.,y-11.,W-ancho-largo-40.,numero,13.6,c,true,2);
    }
    void Secuencia(double y,const TCHAR* a,const TCHAR* b,const TCHAR* c,double q)const
    {
        const TCHAR* tit[]={a,b,c};
        const uint32 col[]={Azul,Dorado,Agua};
        const double dx=(W-30.)/3.;
        const double qq=Lim(q);
        for(int j=0;j<3;++j){
            double v=15.+(j+.5)*dx;
            T(v-dx*.495,y+18.,dx*.99,tit[j],12.5,qq>=.5*j?col[j]:Gris,true,1);
            if(j<2){
                FlechaF(P,XY(X+v+15.,Y+y),XY(X+v+dx-15.,Y+y),Borde);
                const double d=Lim((qq-.5*j)*2.);
                if(d>.02)Ln(v+15.,y,v+15.+(dx-30.)*d,y,col[j],2.6);
                if(d>.048&&d<.98)Dot(v+15.+(dx-30.)*d,y,4.7,Claro);
            }
            Dot(v,y,10.5,qq>=.5*j?col[j]:Borde);
            Dot(v,y,6.6,Noche);
            if(qq>=.5*j)Dot(v,y,3.8,col[j]);
        }
    }
    void Fick()const;
    void Presion()const;
    void Clinica()const;
    void Colores()const;
    void Organizacion()const;
    void Recuperar()const;
    void Conexion()const;
    void Mecanica()const;
    void Trabajo()const;
};
void FCartaFibra::Fick()const
{
    const auto& f=M.Sangre;
    Encabezado(TEXT("Balance regional de oxígeno"),TEXT("Ejemplo en estado estable"));
    // Un único período, un único caudal y una única región.
    const double inicio=16.,fin=W-16.,ancho=fin-inicio;
    const double queda=Lim(1.-f.Fraccion());
    const double col=ancho/3.;
    const TCHAR* labels[]={TEXT("Llega"),TEXT("Regresa"),TEXT("Se utiliza")};
    const uint32 colores[]={Rosa,Azul,Agua};
    const double val[]={f.Aporte(),f.Retorno(),f.Uso()};
    for(int j=0;j<3;++j){
        const double x=inicio+col*j;
        T(x,44.,col,labels[j],12.5,Gris,true,1);
        T(x,65.,col,Num(val[j])+TEXT(" mL/min"),17.3,colores[j],true,1);
    }
    Rect(inicio,103.,ancho*queda,10.,Azul);
    Rect(inicio+ancho*queda,103.,ancho*(1.-queda),10.,Agua);
    if(queda>.01&&queda<.99)Rect(inicio+ancho*queda-1.,102.,2.,12.,Noche);
    T(16.,133.,ancho*.705,Num(f.Sangre*.01,2)+TEXT(" dL/min × (")+Num(f.Entrada)+TEXT(" − ")+Num(f.Salida)+TEXT(") mL/dL"),13.,Claro,true);
    T(16.+ancho*.705,133.,ancho*.295,TEXT("Extracción ")+Porc(f.Fraccion()),12.9,Agua,true,2);
}
void FCartaFibra::Presion()const
{
    if(N()==3){
        Encabezado(TEXT("Presión parcial de O₂"),TEXT("Ejemplo   ·   mmHg"));
        Valores(65.,TEXT("En la sangre"),Num(80.*M.A)+TEXT(" mmHg"),M.A,Rosa,150.);
        Valores(99.,TEXT("En la fibra"),Num(80.*M.B)+TEXT(" mmHg"),M.B,Azul,150.);
        const double dif=80.*(M.A-M.B);
        const bool equilibrado=std::abs(dif)<.000001;
        T(16.,134.,W*.449,TEXT("Diferencia   ")+Num(dif)+TEXT(" mmHg"),14.,Claro,true);
        T(W*.464,134.,W*.536-15.,equilibrado?TEXT("En equilibrio"):dif>0.?TEXT("Flujo neto hacia la fibra"):TEXT("Flujo neto hacia la sangre"),14.,Agua,true,2);
        return;
    }
    const bool menos=M.Condicion==1;
    Encabezado(TEXT("Presiones medias estimadas"),menos?TEXT("Ejercicio máximo  ·  12 % de O₂"):TEXT("Ejercicio máximo  ·  Aire habitual"));
    Valores(63.,TEXT("Capilar"),menos?TEXT("30 mmHg"):TEXT("38 mmHg"),menos?.75:.95,Rosa);
    Valores(99.,TEXT("En la célula"),menos?TEXT("2,1 mmHg"):TEXT("3,1 mmHg"),menos?2.1/40.:3.1/40.,Agua);
    T(16.,133.,W-32.,menos?
        TEXT("Señal muscular media del ensayo   ·   60 % de mioglobina sin O₂"):
        TEXT("Señal muscular media del ensayo   ·   51 % de mioglobina sin O₂"),12.5,Azul,true);
}
void FCartaFibra::Clinica()const
{
    if(N()==174){
        Encabezado(TEXT("Diferencia arteriovenosa máxima"),TEXT("O₂ en mL/dL  ·  Medias"));
        const double left=138.,right=W-100.,r=right-left;
        auto xx=[&](double c){return left+r*c/20.;};
        for(int i=0;i<=20;i+=5){
            const double x=xx(i);
            T(x-23.,120.,46.,Entero(i),11.5,Tenue,false,1);
            Ln(x,40.,x,118.,Borde,1.);
        }
        for(int j=0;j<2;++j){
            const double y=j?98.:62.,q=j?15.2:7.7;
            const uint32 color=j?Agua:Rosa;
            T(16.,y-10.,left-22.,j?TEXT("Comparación"):TEXT("Miopatías"),12.2,Gris,true);
            if(j==0){
                Ln(xx(2.7),y,xx(17.6),y,Rosa,3.);
                for(double v:{2.7,17.6})Ln(xx(v),y-5.,xx(v),y+5.,Rosa,2.);
            }
            Dot(xx(q),y,8.1,Noche);Dot(xx(q),y,6.1,color);
            T(right+9.,y-11.,80.,Num(q),14.3,color,true,1);
        }
        if(A.Ajustes.Metodo&&!A.Video){
            const double q=M.B*20.,s=xx(q);
            const bool dentro=q>=2.7&&q<=17.6;
            Ln(s,39.,s,117.,Dorado,1.8);
            Dot(s,41.,3.9,Dorado);
            T(16.,143.,W-32.,Num(q,2)+TEXT(" mL/dL")+(dentro?
                TEXT("   ·   Dentro del intervalo observado en pacientes"):TEXT("   ·   Fuera del intervalo observado en pacientes")),11.8,Dorado,true);
        }else T(16.,143.,W-32.,TEXT("Los puntos indican promedios. La línea cubre el intervalo de los pacientes."),11.8,Gris);
        return;
    }
    if(N()==178){
        Encabezado(TEXT("89 casos evaluables"),TEXT("Cada punto representa un caso"));
        const double separacion=FMath::Min(.547*W/17.,20.5);
        for(int j=0;j<89;++j){
            const double x=22.+(j%18)*separacion,y=57.+(j/18)*19.6;
            const double visible=Lim(89.*M.A-j+.1);
            const bool resp=j<24;
            Dot(x,y,4.6+(resp?1.6:1.1)*visible,visible>.6?(resp?Agua:0x68849B):Borde);
        }
        const double inicio=40.+17.*separacion,ancho=W-inicio-12.;
        T(inicio,48.,ancho,TEXT("24 de 89  ·  27 %"),17.5,Agua,true);
        T(inicio,82.,ancho,TEXT("Mejoría parcial descrita"),12.2,Agua,true);
        T(inicio,111.,ancho,TEXT("65 sin mejoría reportada"),12.2,Gris,true);
        T(16.,147.,W-32.,TEXT("Serie de informes clínicos  ·  Agrupación por resultado comunicado"),11.6,Gris);
        return;
    }
    if(N()==177){
        Encabezado(TEXT("De la causa al seguimiento"),TEXT("Criterio clínico"));
        Secuencia(75.,TEXT("Confirmación"),TEXT("Valoración"),TEXT("Seguimiento"),M.Punto);
        T(15.,133.,W-30.,TEXT("Gen afectado  ·  Situación de cada órgano  ·  Evolución funcional"),13.,Claro,true,1);
        return;
    }
    Encabezado(TEXT("Apoyo a la función muscular"),TEXT("Metas individuales"));
    Secuencia(75.,TEXT("Valorar la función"),TEXT("Adaptar el apoyo"),TEXT("Reevaluar"),M.Punto);
    T(15.,133.,W-30.,TEXT("Movimiento  ·  Actividades cotidianas  ·  Seguimiento de otros órganos"),13.,Claro,true,1);
}
void FCartaFibra::Organizacion()const
{
    const auto& fib=M.Fibra;
    Encabezado(TEXT("Superposición de actina y miosina"),TEXT("Modelo geométrico"));
    const double left=22.,d=.542*W-34.,b=124.;
    Rect(left,49.,d*(2.2-2.05)/1.6,75.,0x276B64,.7f);
    Ln(left,b,left+d,b,Borde);
    Ln(left,b-66.,left+d,b-66.,Borde,1.1);
    Ln(left,b-67.,left+.15*d/1.6,b-67.,Agua,2.5);
    Ln(left+.15*d/1.6,b-67.,left+d,b,Agua,2.5);
    const double x=left+d*Lim((fib.Largo-2.05)/1.6),y=b-67.*fib.Fraccion();
    Ln(x,b,x,y,Dorado,1.7);
    Dot(x,y,6.5,Noche);Dot(x,y,4.6,Dorado);
    T(left-11.,133.,51.,TEXT("2,05"),11.5,Gris,true);
    T(left+d*.28,133.,d*.55,TEXT("Longitud en µm"),11.5,Gris,true,1);
    T(left+d-36.,133.,55.,TEXT("3,65"),11.5,Gris,true,1);
    const double a=.568*W,r=W-a-15.;
    T(a,47.,r,TEXT("Longitud   ")+Num(fib.Largo,2)+TEXT(" µm"),14.5,Dorado,true);
    T(a,76.,r,TEXT("Contacto   ")+Num(fib.Contacto(),3)+TEXT(" µm"),13.2,Agua,true);
    T(a,109.,r,TEXT("Fuerza máxima en el estudio"),11.5,Gris);
    T(a,132.,r,TEXT("2,05 a 2,20 µm"),14.1,Claro,true);
}
void FCartaFibra::Recuperar()const
{
    const FReserva& q=M.PCr;
    Encabezado(TEXT("PCr recuperada tras el esfuerzo"),q.Grupo?TEXT("Grupo sedentario"):TEXT("Seis hombres entrenados"));
    const double left=54.,d=W*.543-left,b=129.,h=81.;
    const uint32 col[]={Rosa,Agua,Azul};
    for(int i=0;i<3;++i){
        const double y=b-i*.5*h;
        T(4.,y-9.,43.,Entero(i*50)+TEXT(" %"),11.,Gris,false,2);
        Ln(left,y,left+d,y,Borde,1.);
    }
    for(int i=0;i<=4;++i){
        const double x=left+.25*i*d;
        T(x-27.,135.,54.,Entero(30*i)+TEXT(" s"),11.,Gris,false,1);
        Ln(x,b+2.,x,b+4.,Gris);
    }
    const double a=W*.588,r=W-a-13.;
    T(a,39.,r,TEXT("O₂    ·    Media ± error estándar"),11.5,Tenue,true);
    for(int j=0;j<3;++j){
        const auto valor=q.Medias[q.Grupo][j],error=q.Error[q.Grupo][j];const bool actual=q.Condicion==j;
        T(a,62.+j*25.,r*.33,Entero(q.Oxigeno[j])+TEXT(" %"),12.8,col[j],true);
        T(a+.33*r,62.+j*25.,r*.67,Num(valor)+TEXT(" ± ")+Num(error)+TEXT(" s"),12.65,actual?col[j]:Gris,true,2);
    }
    // Se superponen las tres curvas de ejemplo sin disimular sus escalas compartidas.
    const double px=left+d*q.Tiempo/120.,py=b-h*q.Fraccion();
    Ln(px,b,px,b-h,Gris,1.,.58f);
    for(int i=0;i<3;++i){
        const int j=(i+q.Condicion+1)%3;
        const bool actual=j==q.Condicion;
        double y=b;
        for(int k=1;k<=48;++k){
            const double s=k/48.,destino=b-h*q.Recuperado(120.*s,q.Medias[q.Grupo][j]);
            Ln(left+d*(k-1)/48.,y,left+d*s,destino,col[j],actual?2.4:1.4,actual?1.f:.81f);
            y=destino;
        }
    }
    Dot(px,py,6.8,Noche);Dot(px,py,4.9,col[q.Condicion]);
    T(a,139.,r,Num(q.Tiempo)+TEXT(" s    /    ")+Porc(q.Fraccion()),12.6,Dorado,true);
}
