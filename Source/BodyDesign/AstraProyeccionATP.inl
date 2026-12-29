// Media de muestras del mapa, desde −r hasta +r. Las sumas se almacenan
// solo si se utiliza el mando de proyección. La separación visual de 0,25 Å
// permite leer el corte y no se interpreta como resolución del instrumento.
static const float* Promedios(const FRegion& m,int radio){
    auto& datos=m.Acumulada;
    constexpr int n=W*W;
    if(datos.IsEmpty()){
        datos.SetNumUninitialized(n*49);
        for(int iz=0;iz<W;++iz)for(int ix=0;ix<W;++ix){
            const V p(ix*.25-Lim,0.,iz*.25-Lim);
            int k=iz*W+ix;
            double suma=m.Senal(p);
            datos[k]=float(suma);
            for(int r=1;r<=48;++r){
                V q(0.,r*.25,0.);
                suma+=m.Senal(p-q)+m.Senal(p+q);
                datos[r*n+k]=float(suma/(2*r+1));
            }
        }
    }
    return datos.GetData()+radio*n;
}
static void CajaDeProyeccion(const S& s,P& p,double x,double y,double w,double h){
    const int radio=FMath::Clamp(FMath::RoundToInt(s.EspesorBomba*48.),0,48);
    p.Caja(x,y,w,h-53.,Hoja1);
    p.Txt(x+15.,y+12.,TEXT("ESPESOR DEL VOLUMEN"),11.6,Menta,true,w*.47);
    p.Txt(x+15.,y+37.,Num(.5*radio,1)+TEXT(" Å"),24.,Blanco,true,w*.47);
    p.Txt(x+15.,y+79.,FString::FromInt(2*radio+1)+(radio?TEXT(" planos de cálculo"):TEXT(" plano de cálculo")),13.,Ambar,true,w*.48);
    p.Parrafo(x+15.,y+111.,w*.462,TEXT("En cada punto de la imagen se promedian las muestras de la misma recta. Las estructuras se superponen al aumentar el espesor."),13.3,Texto2,5);
    const double tx=x+w*.752,ty=y+(h-53.)*.52;
    const double mitad=FMath::Min(66.,(h-138.)*.46);
    using Vec=FVector2D;
    auto esquina=[&](double f,int i){
        return Vec(tx+f*49.+((i==1||i==2)?1.:-1.)*mitad,ty-f*31.+(i>1?1.:-1.)*mitad);
    };
    auto marca=[&](Vec a,Vec b,uint32 tono,double grueso,float alpha){
        p.Linea2(a.X,a.Y,b.X,b.Y,tono,grueso,alpha);
    };
    auto marco=[&](double f,uint32 tono,float alpha){
        for(int i=0;i<4;++i)marca(esquina(f,i),esquina(f,(i+1)%4),tono,1.55,alpha);
    };
    marco(-1.,Suave,.61f);marco(1.,Suave,.61f);
    for(int j=0;j<4;++j)marca(esquina(-1.,j),esquina(1.,j),Texto2,1.1,.58f);
    for(int j=-radio;j<=radio;j+=2)marco(j/48.,Celeste,.41f);
    marco(-radio/48.,Menta,.96f);marco(radio/48.,Menta,.96f);
    const Vec q(tx+49.,ty-31.),r(tx-49.,ty+31.);
    marca(q,r,Ambar,2.7,.98f);
    for(auto pt:{q,r})Punto(p,pt.X,pt.Y,4.2,Ambar);
    const double l=x+62.,der=x+w-92.;
    p.Txt(x,y+h-36.,TEXT("0 Å"),12.6,Texto2,true,52.);
    p.Txt(der+9.,y+h-36.,TEXT("24 Å"),12.6,Texto2,true,70.,2);
    p.Caja(l,y+h-28.,der-l,3.,Trazo);
    p.Caja(l,y+h-28.,(der-l)*radio/48.,3.,Menta);
    Punto(p,FMath::Lerp(l,der,radio/48.),y+h-26.,6.9,Menta);
    p.Hit(l,y+h-47.,der-l,46.,TEXT("ver.ox.prueba"));
}

