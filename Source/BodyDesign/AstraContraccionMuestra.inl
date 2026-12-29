// La imagen se abre con FotoMusculo después de comprobar tamaño, CRC y dimensiones.
// Primeras dos hileras de cada condición de la figura 1C. Los máximos se leen
// del mismo JPEG calibrado que usa la lupa del curso. Son índices de píxel desde 0.
struct FBandasObservadas
{
    int Fila;
    int Maximo[11];
    double Periodo(int n)const
    {
        const int k=FMath::Clamp(n,1,10);
        return (Maximo[k]-Maximo[0])*10./(93.*k);
    }
};
static constexpr FBandasObservadas BandasObservadas[]={
    {105,{1013,1036,1058,1079,1100,1122,1141,1163,1184,1206,1227}},
    {150,{1019,1041,1063,1080,1104,1123,1143,1164,1187,1205,1224}},
    {636,{ 993,1016,1041,1067,1091,1113,1139,1162,1185,1209,1233}},
    {680,{1007,1031,1055,1080,1101,1125,1148,1174,1198,1218,1241}}
};
static int IntervalosF(const FVisor& a)
{
    if(a.Ajustes.Segundo<0.)return 10;
    return FMath::Clamp(1+FMath::RoundToInt(9.*a.M.B),1,10);
}
void FVisor::VerMuestra(Pincel& p,double x,double y,double w,double h)const
{
    const FCartaFibra c{p,*this,M,x,y,w,h};
    if(!Foto.IsValid()){
        c.Encabezado(TEXT("Lectura de la micrografía"),TEXT("Muestra no disponible"));
        c.Lp(16.,54.,w-32.,TEXT("La lámina de sarcómeros falta o no coincide con el original verificado. El modelo de discos Z se puede explorar de forma independiente."),13.,Gris,3);
        return;
    }
    const int n=IntervalosF(*this);
    const bool largo=Ajustes.Medicion==1;
    c.Encabezado(TEXT("Bandas A   ·   Tibial anterior de ratón"),largo?TEXT("Tobillo a 180°   ·   Largo"):TEXT("Tobillo a 90°   ·   Corto"));
    constexpr double izq=968.,an=294.,al=21.,nx=1617.,ny=1049.;
    constexpr double ratio=nx/ny;
    const double zoom=nx/FMath::Min(an,al*ratio);
    const double ancho=FMath::Min(w-204.,504.),k=ancho/an;
    const double x0=80.,val=x0+ancho+13.;
    for(int j=0;j<2;++j){
        const auto& fila=BandasObservadas[(largo?2:0)+j];
        const double y0=66.+j*49.-al*k*.5;
        const XY pan((.5*nx-izq-.5*an)*k,(.5*ny-fila.Fila-.5)*k);
        p.Imagen(PincelFoto,x+x0,y+y0,an*k,al*k,ratio,zoom,pan);
        const uint32 color=j?Dorado:Agua;
        const double cy=y0+al*k*.5;
        c.T(12.,cy-9.,x0-20.,j?TEXT("261 ms"):TEXT("0 ms"),11.9,Gris,true,2);
        c.T(val,cy-11.,w-val-12.,Num(fila.Periodo(n),2)+TEXT(" µm"),13.6,color,true);
        auto xx=[&](int i){return x0+(fila.Maximo[i]+.5-izq)*k;};
        c.Ln(xx(0),y0-4.,xx(n),y0-4.,color,1.5);
        for(int i=0;i<=n;++i){
            const bool fin=i==0||i==n;
            c.Ln(xx(i),y0-5.,xx(i),y0+(fin?8.:3.),color,fin?2.:1.3);
            if(fin)c.Dot(xx(i),y0-4.,2.7,color);
        }
    }
    c.T(16.,144.,w-32.,n==1?FString(TEXT("1 intervalo horizontal   ·   93 píxeles originales corresponden a 10 µm")):
        TEXT("Promedio de ")+Entero(n)+TEXT(" intervalos horizontales   ·   93 píxeles originales por 10 µm"),11.8,Gris);
}
void FVisor::Grafico(Pincel& p,double x,double y,double w,double h)const
{
    const FCartaFibra c{p,*this,M,x,y,w,h};
    const int paso=P();
    c.Rect(0.,0.,w,h,Noche);
    if(Plano==EPlano::Estructura&&!Video)c.Colores();
    else if(EsFick(paso))c.Fick();
    else if(paso==3||paso==4)c.Presion();
    else if(EsMuestra(paso))VerMuestra(p,x,y,w,h);
    else if(EsLongitud(paso))c.Organizacion();
    else if(EsPCr(paso))c.Recuperar();
    else if(EsCalcio(paso))c.Conexion();
    else if(EsCabeza(paso))c.Mecanica();
    else if(EsClinica(paso))c.Clinica();
    else c.Trabajo();
}
