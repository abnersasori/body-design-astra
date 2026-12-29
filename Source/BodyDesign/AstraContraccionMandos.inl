#include "AstraContraccionRelacion.inl"

struct FMandosFibra
{
    Pincel& P;
    const FVisor& A;
    double X,Y,W;
    // El área de arrastre coincide con la pista. Su origen corresponde al
    // extremo inferior del intervalo matemático y su extremo derecho, al superior.
    void Ajustar(double y,double ancho,const TCHAR* titulo,const TCHAR* orden,
        double frac,const FString& valor,uint32 color=Agua,double izq=137.,double der=118.)const
    {
        const double x=X+izq;
        const double w=ancho-izq-der;
        const double px=x+w*Lim(frac);
        P.Txt(X,Y+y+6.,titulo,12.,Gris,true,izq-12.);
        P.Caja(x,Y+y+13.,w,6.,Borde);
        P.Caja(x,Y+y+13.,px-x,6.,color);
        PuntoF(P,px,Y+y+16.,8.,Noche);
        PuntoF(P,px,Y+y+16.,6.1,color);
        P.Txt(x+w+12.,Y+y+5.,valor,12.7,Claro,true,der-15.,2);
        P.Hit(x,Y+y,w,32.,orden);
    }
    void Boton(double x,double y,double ancho,const TCHAR* titulo,const FString& orden,bool activo=false)const
    {
        P.Boton(X+x,Y+y,ancho,32.,titulo,TEXT("ver.con.")+orden,activo,11.9);
    }
    void Casos(double y,const TCHAR* titulo,const TCHAR* t0,const TCHAR* t1,const TCHAR* t2=nullptr)const
    {
        const TCHAR* t[3]={t0,t1,t2};
        const int cantidad=t2?3:2;
        const double izq=141.,d=(W-izq+6.)/cantidad;
        P.Txt(X,Y+y+6.,titulo,12.,Gris,true,izq-10.);
        for(int i=0;i<cantidad;++i)
            Boton(izq+d*i,y,d-6.,t[i],TEXT("caso.")+Entero(i),i==A.M.Condicion);
    }
    void Ensayo(double y)const;
    void Localizar(double y)const;
    void Relacion(double y)const;
};
void FMandosFibra::Relacion(double y)const
{
    const auto r=RelacionFibra(A);
    const double medio=X+W*.5,v=Y+y+16.;
    P.Txt(X,v-11.,r.Inicio,12.4,Azul,true,W*.454);
    FlechaF(P,XY(medio-16.,v),XY(medio+16.,v),Tenue,1.6);
    P.Txt(X+W*.546,v-11.,r.Final,12.4,Agua,true,W*.454,2);
}
void FMandosFibra::Ensayo(double y)const
{
    const FValores& m=A.M;
    const int n=m.Paso;
    const double segunda=y+39.;
    if(A.Video){
        if(A.Plano==EPlano::Estructura){
            const auto& dato=Real(m.Modelo);
            P.Txt(X,Y+y+2.,FString(TEXT("PDB "))+dato.Id+TEXT("   ·   ")+dato.Nombre,13.5,Dorado,true,W);
            P.Parrafo(X,Y+y+29.,W,dato.Pista,12.3,Claro,2);
        }else{
            P.Txt(X,Y+y+3.,EsLongitud(n)?TEXT("En el sarcómero del modelo"):
                EsFick(n)?TEXT("En este territorio"):EsPCr(n)?TEXT("En el estudio"):TEXT("Relación entre los hallazgos"),12.4,Tenue,true,W);
            Relacion(segunda-3.);
        }
        return;
    }
    if(A.Plano==EPlano::Estructura){
        const double d=(W+6.)/4.;
        Boton(0.,y,d-6.,m.Modelo==109?TEXT("Densidad"):TEXT("Superficie"),TEXT("capa.0"),m.Capa==0);
        Boton(d,y,d-6.,TEXT("Cadena"),TEXT("capa.1"),m.Capa==1);
        Boton(d*2.,y,d-6.,m.Modelo==104?TEXT("Hendidura"):TEXT("Sitio"),TEXT("capa.2"),m.Capa==2);
        Boton(d*3.,y,d-6.,TEXT("Ver función"),TEXT("proceso"));
        P.Txt(X,Y+segunda+5.,TEXT("Girá el modelo para comparar la superficie, la cadena y el detalle."),12.5,Gris,false,W);
        return;
    }
    if(EsFick(n)){
        Ajustar(y,W-148.,TEXT("Flujo de sangre"),TEXT("ver.con.valor"),m.A,Num(m.Sangre.Sangre,0)+TEXT(" mL/min"),Rosa);
        Boton(W-138.,y,138.,TEXT("Otro flujo"),TEXT("caudal"));
        Ajustar(segunda,W,TEXT("O₂ venoso"),TEXT("ver.con.segundo"),m.B,Num(m.Sangre.Salida)+TEXT(" mL/dL"),Azul);
        return;
    }
    if(n==3){
        Ajustar(y,W-148.,TEXT("O₂ en sangre"),TEXT("ver.con.valor"),m.A,Num(80.*m.A)+TEXT(" mmHg"),Rosa);
        Boton(W-138.,y,138.,TEXT("Igualar"),TEXT("equilibrio"));
        Ajustar(segunda,W,TEXT("O₂ en la fibra"),TEXT("ver.con.segundo"),m.B,Num(80.*m.B)+TEXT(" mmHg"),Azul);
        return;
    }
    if(EsLongitud(n)){
        Ajustar(y,W,TEXT("Discos Z"),TEXT("ver.con.valor"),m.A,Num(m.Fibra.Largo,2)+TEXT(" µm"),Agua);
        if(EsMuestra(n)&&A.Foto.IsValid()){
            const int k=IntervalosF(A);
            Ajustar(segunda,W-177.,TEXT("Intervalos"),TEXT("ver.con.segundo"),(k-1)/9.,Entero(k)+TEXT(" de 10"),Dorado,137.,88.);
            Boton(W-167.,segunda,167.,A.Ajustes.Medicion?TEXT("Comparar a 90°"):TEXT("Comparar a 180°"),TEXT("muestra"));
        }else{
            const double d=(W+8.)*.5;
            Boton(0.,segunda,d-8.,TEXT("Contacto máximo  ·  2,20 µm"),TEXT("meseta"),std::abs(m.Fibra.Largo-2.2)<.00001);
            Boton(d,segunda,d-8.,TEXT("Sin contacto  ·  3,65 µm"),TEXT("distante"),m.Fibra.Largo>=3.649999);
        }
        return;
    }
    if(EsPCr(n)){
        Ajustar(y,W-178.,TEXT("Reposo"),TEXT("ver.con.valor"),m.A,Num(m.PCr.Tiempo)+TEXT(" s"),Dorado,137.,88.);
        Boton(W-168.,y,168.,TEXT("Ver una constante"),TEXT("constante"),std::abs(m.PCr.Tiempo-m.PCr.Media())<.00001);
        Casos(segunda,TEXT("O₂ inspirado"),TEXT("10 %"),TEXT("21 %"),TEXT("100 %"));
        return;
    }
    if(n==174&&A.Ajustes.Metodo){
        Ajustar(y,W,TEXT("Valor de prueba"),TEXT("ver.con.segundo"),m.B,Num(20.*m.B,2)+TEXT(" mL/dL"),Dorado);
        const double d=(W+8.)*.5;
        Boton(0.,segunda,d-8.,TEXT("Media de pacientes"),TEXT("caso.0"),std::abs(20.*m.B-7.7)<.0001);
        Boton(d,segunda,d-8.,TEXT("Media de comparación"),TEXT("caso.1"),std::abs(20.*m.B-15.2)<.0001);
        return;
    }
    const double punto=n==178?m.A:m.Punto;
    Ajustar(y,W,n==178?TEXT("Casos visibles"):TEXT("Fase del modelo"),TEXT("ver.con.valor"),punto,
        n==178?Entero(FMath::RoundToInt(89.*punto))+TEXT(" de 89"):Porc(punto,0));
    if(n==4)Casos(segunda,TEXT("O₂ inspirado"),TEXT("Aire habitual"),TEXT("12 %"));
    else if(n==5&&A.Ajustes.Metodo){
        const double r=FTermodinamica::Razon(m.B);
        Ajustar(segunda,W,TEXT("Factor ADP/ATP"),TEXT("ver.con.segundo"),m.B,Num(r,r<.1?3:2)+TEXT("×"),Dorado);
    }
    else if(n==6)Casos(segunda,TEXT("Del VO₂ máximo"),TEXT("25 %"),TEXT("65 %"),TEXT("85 %"));
    else if(n==167)Casos(segunda,TEXT("Reacción"),TEXT("Hacia lactato"),TEXT("Hacia piruvato"));
    else if(n==148||n==165||n==166||n==173||n==176){
        const TCHAR* titulo=n==148?TEXT("Señal inicial"):n==165?TEXT("O₂ disponible"):
            n==166?TEXT("Oxidar NADH"):n==173?TEXT("Capacidad"):TEXT("Q10 disponible");
        Ajustar(segunda,W,titulo,TEXT("ver.con.segundo"),m.B,Num(m.B,2)+TEXT(" rel."),Dorado);
    }else Relacion(segunda);
}
void FMandosFibra::Localizar(double y)const
{
    const double z=A.Z();
    const bool deposito=A.M.Modelo&&A.Datos;
    const int desde=A.Datos?0:3,hasta=deposito?7:6;
    const int lugar=A.Plano==EPlano::Estructura?6:z<.068?0:z<.162?1:z<.286?2:z<.474?3:z<.682?4:5;
    const TCHAR* nombre[]={TEXT("Cuerpo"),TEXT("Pierna"),TEXT("Vasos"),TEXT("Haz"),TEXT("Fibra"),TEXT("Función"),TEXT("Proteína")};
    const TCHAR* clave[]={TEXT("cuerpo"),TEXT("region"),TEXT("vasos"),TEXT("haz"),TEXT("fibra"),TEXT("proceso"),TEXT("pdb")};
    const double d=(W+5.)/(hasta-desde);
    for(int i=desde;i<hasta;++i){
        const double x=d*(i-desde);
        const bool activo=i==lugar;
        if(A.Video){
            P.Caja(X+x,Y+y+8.,d-5.,activo?4.:2.,activo?Agua:Borde);
            P.Txt(X+x,Y+y+20.,nombre[i],11.85,activo?Agua:Gris,true,d-5.,1);
        }else Boton(x,y,d-5.,nombre[i],clave[i],activo);
    }
    if(!A.Video){
        Ajustar(y+39.,W-247.,TEXT("Escala"),TEXT("ver.con.foco"),z,Porc(z,0),Azul,69.,63.);
        Boton(W-237.,y+39.,106.,TEXT("Rótulos"),TEXT("rotulos"),A.Ajustes.Guias);
        Boton(W-125.,y+39.,125.,TEXT("Restablecer"),TEXT("guia"));
    }
}
void FVisor::Pintar(Pincel& p,double x,double y,double w,double h)const
{
    PintarIzquierda(p);
    p.Caja(x,y,w,h,Oscuro);
    p.Caja(x,y,1.2,h,Borde);
    const double margen=FMath::Max(22.,(w-808.)*.5);
    x+=margen;w-=2.*margen;
    const double extra=FMath::Clamp(h-574.,0.,110.);
    y+=FMath::Max(0.,h-684.)*.42;
    const bool metodo=Ajustes.Metodo&&!Video;
    const FLecturaFibra texto=metodo?MetodoFibra(P()):TextoPaso(P());
    const bool modelo=Plano==EPlano::Estructura;
    const FString estado=!Datos?TEXT("Sin atlas"):modelo?TEXT("Estructura"):TEXT("Músculo");
    const double re=Video?FMath::Min(p.Mide(estado,11.9,true)+14.,w*.227):151.;
    p.Txt(x,y+11.,texto.Titulo,19.3,Claro,true,w-re-9.);
    if(Video)p.Txt(x+w-re,y+17.,estado,11.9,modelo?Dorado:Agua,true,re,2);
    else p.Boton(x+w-re,y+10.,re,33.,metodo?TEXT("Volver al relato"):TEXT("Cómo se midió"),TEXT("ver.con.metodo"),metodo,12.,Azul);
    p.Parrafo(x,y+51.+.12*extra,w,texto.Accion,13.5,Claro,3);
    Grafico(p,x,y+126.+.28*extra,w,174.);
    const TCHAR* criterio=metodo&&P()==4&&M.Condicion?
        TEXT("Con el 12 % de O₂ inspirado, 3,2 × 0,40 / 0,60 da cerca de 2,1 mmHg. La fracción libre es la señal detectada."):
        modelo&&!metodo?Real(M.Modelo).Limite:texto.Criterio;
    p.Parrafo(x,y+308.+.386*extra,w,criterio,12.55,Gris,3);
    const FMandosFibra mesa{p,*this,x,y,w};
    mesa.Ensayo(380.+.63*extra);
    p.Caja(x,y+459.+.774*extra,w,1.,Borde);
    mesa.Localizar(468.+.823*extra);
    p.Txt(x,y+547.+extra,texto.Firma,11.6,Tenue,false,w);
}
