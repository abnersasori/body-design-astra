#include "AstraPantalla.h"
#include "AstraTriplano.h"

namespace AstraLeer {
using Dibujo=FAstraPintor;
using FF=FAstraTriplano::FFicha;
static constexpr uint32 Oscuro=0x030A10,Contraste=0x112637,Apunte=0xF7C16B;
static const TCHAR* Nombre[]={TEXT("Axial"),TEXT("Coronal"),TEXT("Sagital")};
static const TCHAR* Eje[]={TEXT("K"),TEXT("J"),TEXT("I")};
static const TCHAR* Leyenda[]={TEXT("De los pies hacia la cabeza"),TEXT("De atrás hacia delante"),TEXT("De izquierda a derecha")};
static const TCHAR* Izq[]={TEXT("D"),TEXT("D"),TEXT("A")};
static const TCHAR* Der[]={TEXT("I"),TEXT("I"),TEXT("P")};
static const TCHAR* Alto[]={TEXT("A"),TEXT("S"),TEXT("S")};
static const TCHAR* Bajo[]={TEXT("P"),TEXT("Inf"),TEXT("Inf")};
static FString Numero(double n,int d=1){return FString::Printf(TEXT("%.*f"),d,n).Replace(TEXT("."),TEXT(","));}
static FString Area(double n){
    return Numero(n,FMath::IsNearlyEqual(n,FMath::RoundToDouble(n))?0:FMath::IsNearlyEqual(2.*n,FMath::RoundToDouble(n*2.))?1:2)+TEXT(" mm²");
}
static FString Pos(AstraMpr::F3 Q){return FString::Printf(TEXT("%d  ·  %d  ·  %d"),Q.X,Q.Y,Q.Z);}
static void Cruz(Dibujo& P,FVector2D X,const FF& B,bool Regla=false){
    const double R=Regla?9.:7.;
    auto L=[&](double l,double y,double r,double f){
        P.Linea2(l,y,r,f,0x09131D,3.8,.68f);
        P.Linea2(l,y,r,f,Apunte,1.35,.95f);
    };
    if(X.X>B.X+R)L(B.X,X.Y,X.X-R,X.Y);
    if(X.X<B.X+B.W-R)L(X.X+R,X.Y,B.X+B.W,X.Y);
    if(X.Y>B.Y+R)L(X.X,B.Y,X.X,X.Y-R);
    if(X.Y<B.Y+B.H-R)L(X.X,X.Y+R,X.X,B.Y+B.H);
}
static void Letra(Dibujo& P,double X,double Y,const TCHAR* S,uint32 Color=Dibujo::Blanco){
    P.Caja(X-14,Y-11,28,22,0x07141F,.86f);
    P.Txt(X-14,Y-10,S,11,Color,true,28,1);
}
static void Regla3(Dibujo& P,FVector2D A,FVector2D B,bool Ambos,bool MarcaA=true,bool MarcaB=true){
    if(Ambos){
        P.Linea2(A.X,A.Y,B.X,B.Y,0x081722,5.);
        P.Linea2(A.X,A.Y,B.X,B.Y,0xFFA94D,2.);
    }
    for(int i=0;i<2;++i)if(i?MarcaB:MarcaA){
        auto M=i?B:A;
        uint32 c=i?0x93C8FF:Apunte;
        P.Caja(M.X-4,M.Y-4,8,8,Oscuro);
        P.Caja(M.X-2.5,M.Y-2.5,5,5,c);
        Letra(P,M.X+(i?20:-20),M.Y+(i?13:-13),i?TEXT("B"):TEXT("A"),c);
    }
}
}
void FAstraTriplano::Geometria(double W,double H){
    const double X=18.,Y=137.,G=11.;
    const double R=FMath::Clamp(W*.263,404.,482.);
    const double U=(W-2.*X-R-2.*G)*.5;
    const double V=(H-Y-39.-G-(Curso?110.:0.))*.5;
    auto Lugar=[&](int j){return FFicha{X+(j%2)*(U+G),Y+(j/2)*(V+G),U,V};};
    Modelo=Lugar(0);Modelo.Y+=37.;Modelo.H-=65.;
    for(int j=0;j<3;j++){
        auto& T=Hoja[j];
        FFicha B=Lugar(j+1);
        T.Rango={B.X+15.,B.Y+B.H-26.,B.W-30.,24.};
        T.Recuadro={B.X+1.,B.Y+37.,B.W-2.,B.H-65.};
        auto K=AstraMpr::Plano(Dim,j);
        auto C=AstraMpr::Proyectar(Dim,j,Centro);
        auto& I=T.Recuadro;
        T.L=FMath::Min(I.W/double(K.W),I.H/double(K.H))*Aumento;
        double cx=Completo?K.W*.5:C.Col+.5,cy=Completo?K.H*.5:C.Fila+.5;
        if(Curso&&Transicion<1.){
            const auto Z=AstraMpr::Proyectar(Dim,j,CentroAnt);
            const double x0=GeneralAnt?K.W*.5:Z.Col+.5, y0=GeneralAnt?K.H*.5:Z.Fila+.5;
            cx=FMath::Lerp(x0,cx,Transicion);cy=FMath::Lerp(y0,cy,Transicion);
        }
        T.X=I.CX()-T.L*cx;T.Y=I.CY()-T.L*cy;
    }
}

void FAstraTriplano::Muestra(FAstraPintor& P,int32 j){
    using namespace AstraLeer;
    auto& T=Hoja[j];
    const auto& B=T.Recuadro;
    const auto Q=AstraMpr::Proyectar(Dim,j,Punto);
    const auto K=AstraMpr::Plano(Dim,j);
    const bool Si=Plano==j;
    const uint32 Color=Si?P.Menta:P.Gris;
    const double Y=B.Y-37.;
    P.Caja(B.X-1,Y,B.W+2,B.H+65.,Si?0x173A40:P.Tarjeta);
    P.Caja(B.X-1,Y,4.,36.,Color);
    P.Txt(B.X+15,Y+8,FString::FromInt(j+1)+TEXT("   ")+Nombre[j],12,Si?P.Menta:P.Blanco,true,115);
    P.Txt(B.X+133,Y+9,FString::Printf(TEXT("%s  %d / %d"),Eje[j],Q.Corte,K.N-1),11,P.Gris,false,B.W-284.,1);
    P.Txt(B.X+B.W-149,Y+8,Area(Medidas.Mm2[j]),12,Color,true,136,2);
    P.Hit(B.X,Y,B.W,36,TEXT("mpr.plano.")+FString::FromInt(j));
    P.Caja(B.X,B.Y,B.W,B.H,Oscuro);
    if(T.Foto.IsValid()){
        P.Imagen(T.Pincel,B.X,B.Y,B.W,B.H,K.W/double(K.H),Aumento,FVector2D(T.X+K.W*.5*T.L-B.CX(),T.Y+K.H*.5*T.L-B.CY()));
    }
    P.L.PushClip(FSlateClippingZone(P.Geo(B.X,B.Y,B.W,B.H)));
    auto M=T.Centro(Q.Col,Q.Fila);
    if(B.Contiene(M))Cruz(P,M,B);
    else{
        P.Caja(B.CX()-99.,B.CY()-16.,198,32,0x0B1F2D,.94f);
        P.Txt(B.CX()-98,B.CY()-10,TEXT("Cruce fuera del encuadre"),11,P.Oro,true,196,1);
    }
    bool Visible[2]={false,false};FVector2D L[2]{{0,0},{0,0}};
    for(int k=0;k<2;++k)if(AstraMpr::Valido(Dim,Marca[k])){
        auto R=AstraMpr::Proyectar(Dim,j,Marca[k]);
        L[k]=T.Centro(R.Col,R.Fila);Visible[k]=R.Corte==Q.Corte;
    }
    Regla3(P,L[0],L[1],Visible[0]&&Visible[1],Visible[0],Visible[1]);
    Letra(P,B.X+17,B.CY(),Izq[j]);Letra(P,B.X+B.W-17,B.CY(),Der[j]);
    Letra(P,B.CX(),B.Y+13,Alto[j]);Letra(P,B.CX(),B.Y+B.H-14,Bajo[j]);
    double Longitud=50.;
    for(double u:{100.,50.,20.,10.,5.,2.,1.})if(T.L*u/1.5<=B.W*.19){Longitud=u;break;}
    const double mm=T.L*Longitud/1.5,X=B.X+18,V=B.Y+B.H-18.;
    P.Caja(X-9,V-24,mm+19,35,0x07141F,.85f);
    P.Txt(X-6,V-23,Numero(Longitud,0)+TEXT(" mm"),10,P.Blanco,true,mm+12,1);
    P.Caja(X,V,mm,1.6,P.Blanco);P.Caja(X,V-4.,1.5,10.,P.Blanco);P.Caja(X+mm-1.5,V-4.,1.5,10.,P.Blanco);
    P.L.PopClip();
    const FF& R=T.Rango;
    const double U=R.X+R.W*Q.Corte/FMath::Max(1,K.N-1);
    P.Caja(R.X,R.CY()-1,R.W,3,0x365260);
    P.Caja(R.X,R.CY()-1,U-R.X,3,Color,.62f);
    P.Caja(U-3.,R.CY()-6.,6.,13.,Color);
    P.Hit(R.X,R.Y,R.W,R.H,TEXT("mpr.barra.")+FString::FromInt(j));
}
void FAstraTriplano::Medir(FAstraPintor& P){
    using namespace AstraLeer;
    const double X=Hoja[0].Recuadro.X+Hoja[0].Recuadro.W+12.;
    const double W=P.W-X-18.,H=P.H-176.,L=X+18.,An=W-36.,Y=137.;
    P.Caja(X,Y,W,H,P.Tarjeta);
    const auto& Q=P.A.TC.Lista[P.A.TC.Activo];
    P.Txt(L,Y+16,TEXT("POSICIÓN   /   I   J   K"),11,P.Menta,true,An-171.);
    P.Txt(L+An-176,Y+16,Medidas.Dentro?TEXT("Dentro de la máscara"):TEXT("Fuera de la máscara"),11,Medidas.Dentro?P.Menta:P.Oro,true,176,2);
    P.Txt(L,Y+43,Pos(Punto),18,P.Blanco,true,An-149.);
    P.Txt(L+An-145,Y+43,TieneHU?FString::FromInt(Intensidad)+TEXT(" HU"):TEXT("Sin dato"),17,TieneHU?P.Blanco:P.Gris,true,145.,2);
    P.Txt(L,Y+82,TieneHU?TEXT("Cada paso del índice equivale a 1,5 mm."):TEXT("Fondo retirado al anonimizar este estudio."),11,P.Gris,false,An);
    P.Caja(L,Y+114,An,1,P.Linea);
    P.Txt(L,Y+129,TEXT("VENTANA   /   TONOS DE GRIS"),11,P.Gris,true);
    const TCHAR* N[]={TEXT("Auto"),TEXT("Pulmón"),TEXT("Tejido"),TEXT("Hueso")};
    for(int j=0;j<4;++j)
        P.Boton(L+j*(An+5.)*.25,Y+157,(An+5.)*.25-5.,32.,N[j],TEXT("mpr.ventana.")+FString::FromInt(j),P.A.TC.Ventana==j,11);
    P.Txt(L,Y+198,FString::Printf(TEXT("Centro  %.0f HU     ·     Ancho  %.0f HU"),Nivel,Amplitud),11,P.Gris,false,An);
    P.Caja(L,Y+230,An,1,P.Linea);
    P.Txt(L,Y+245,TEXT("ÁREA DE LA MÁSCARA"),11,P.Menta,true,An-127.);
    P.Txt(L+An-122,Y+245,Nombre[Plano],11,P.Blanco,true,122,2);
    P.Txt(L,Y+271,FString::FromInt(Medidas.Pixeles[Plano])+TEXT(" píxeles  ×  2,25 mm²"),12,P.Gris,false,An-128.);
    P.Txt(L+An-130,Y+268,Area(Medidas.Mm2[Plano]),14,P.Blanco,true,130.,2);
    const auto& T=Hoja[Plano];
    auto J=AstraMpr::Proyectar(Dim,Plano,Punto);
    Barras={L,Y+307,An,69.};
    const double Base=Barras.Y+Barras.H, Paso=An/FMath::Max(1,T.PerfilN-1);
    P.Caja(L,Barras.Y,An,Barras.H,0x0A1722);
    for(int j=1;j<4;++j)P.Caja(L,Base-Barras.H*j/4.,An,1.,0x1F3343);
    for(int k=0;k<T.Areas.Num();k++){
        double V=T.Areas[k]*(Barras.H-7.)/FMath::Max(1,T.PerfilMax);
        if(V>0.)P.Caja(L+k*Paso-.5*Paso,Base-V,FMath::Max(1.,Paso+.2),V,P.Menta,.72f);
    }
    const double F=L+J.Corte*Paso;
    P.Caja(F-1,Barras.Y,2.,Barras.H,Apunte);
    P.Caja(L,Base,An,1.,P.Linea);
    P.Txt(L,Base+4,TEXT("0"),10,P.Gris);
    P.Txt(L+25.,Base+4,Leyenda[Plano],10,P.Gris,false,An-60.,1);
    P.Txt(L+An-39.,Base+4,FString::FromInt(T.PerfilN-1),10,P.Gris,false,39.,2);
    P.Hit(L,Barras.Y,An,Barras.H,TEXT("mpr.perfil"));
    P.Txt(L,Base+28,TEXT("Arrastrá por el gráfico para recorrer los cortes."),11,P.Tenue,false,An);
    P.Caja(L,Y+436,An,1,P.Linea);
    P.Txt(L,Y+451,TEXT("REGLA ESPACIAL"),11,P.Gris,true,An-131.);
    bool A0=AstraMpr::Valido(Dim,Marca[0]),B0=AstraMpr::Valido(Dim,Marca[1]);
    if(A0&&B0)P.Txt(L+An-138.,Y+447,Numero(AstraMpr::Distancia(Marca[0],Marca[1]),2)+TEXT(" mm"),16,P.Oro,true,138.,2);
    const double H3=(An-12.)/3.;
    P.Boton(L,Y+480,H3,32,TEXT("Marcar A"),TEXT("mpr.reglaa"),false,11,P.Oro);
    P.Boton(L+H3+6.,Y+480,H3,32,TEXT("Marcar B"),TEXT("mpr.reglab"),false,11,P.Azul);
    P.Boton(L+2*(H3+6.),Y+480,H3,32,TEXT("Borrar"),TEXT("mpr.borrar"),false,11);
    for(int k=0;k<2;++k){
        double U=Y+522+25*k;
        bool Hay=k?B0:A0;
        P.Txt(L,U,k?TEXT("B"):TEXT("A"),11,k?P.Azul:P.Oro,true);
        P.Txt(L+25.,U,Hay?Pos(Marca[k]):k?TEXT("Elegí el segundo punto."):TEXT("Tocá una imagen y marcá el punto."),11,P.Gris,false,An-50.);
        if(Hay){P.Txt(L+An-50,U,TEXT("Ir allí"),11,P.Menta,true,50,2);P.Hit(L,U-2,An,25,k?TEXT("mpr.irb"):TEXT("mpr.ira"));}
    }
    if(A0&&B0){
        auto A1=AstraMpr::Proyectar(Dim,Plano,Marca[0]),B1=AstraMpr::Proyectar(Dim,Plano,Marca[1]);
        double R=FMath::Sqrt(double(FMath::Square(A1.Col-B1.Col)+FMath::Square(A1.Fila-B1.Fila)))*1.5;
        P.Txt(L,Y+578,TEXT("Proyección  ")+Numero(R,2)+TEXT(" mm   ·   Profundidad  ")+Numero(1.5*FMath::Abs(A1.Corte-B1.Corte))+TEXT(" mm"),11,P.Gris,false,An);
    }else P.Txt(L,Y+578,TEXT("Usá A y B en el teclado para fijar los extremos."),11,P.Tenue,false,An);
    P.Caja(L,Y+609,An,1,P.Linea);
    if(A0&&B0){
        const int32 DifK=FMath::Abs(Marca[0].Z-Marca[1].Z);
        const int32 Corte=AstraMpr::Proyectar(Dim,Plano,Punto).Corte;
        const bool AquiA=AstraMpr::Proyectar(Dim,Plano,Marca[0]).Corte==Corte;
        const bool AquiB=AstraMpr::Proyectar(Dim,Plano,Marca[1]).Corte==Corte;
        const FString Donde=AquiA?(AquiB?TEXT("A y B están en este corte."):TEXT("B queda fuera de este corte.")):
            AquiB?TEXT("A queda fuera de este corte."):TEXT("A y B quedan fuera de este corte.");
        P.Txt(L,Y+622,TEXT("Altura   ·   ")+FString::FromInt(DifK)+TEXT(" × 1,5 mm = ")+Numero(1.5*DifK,1)+TEXT(" mm"),12,P.Menta,true,An);
        P.Txt(L,Y+649,FString(Nombre[Plano])+TEXT("   /   ")+Donde,11,P.Gris,false,An);
        P.Txt(L,Y+680,Q.Parcial?TEXT("Cobertura parcial. Solo se mide el tejido incluido."):TEXT("K cuenta pasos en el eje de los pies a la cabeza."),10.5,Q.Parcial?P.Oro:P.Gris,false,An);
        return;
    }
    P.Txt(L,Y+623,Q.Parcial?TEXT("COBERTURA PARCIAL"):TEXT("CÓMO LEER LAS LETRAS"),11,Q.Parcial?P.Oro:P.Menta,true,An);
    if(Q.Parcial)P.Parrafo(L,Y+651,An,TEXT("La pieza toca el borde del estudio. Solo se puede medir lo que entró en el volumen adquirido."),11,P.Gris,3);
    else {
        P.Txt(L,Y+648,TEXT("D e I    Derecha e izquierda de la persona"),11,P.Gris,false,An);
        P.Txt(L,Y+670,TEXT("A y P   Anterior y posterior"),11,P.Gris,false,An);
        P.Txt(L,Y+692,TEXT("S e Inf   Superior e inferior"),11,P.Gris,false,An);
    }
}
void FAstraTriplano::Pintar(FAstraPintor& P){
    using namespace AstraLeer;
    Geometria(P.W,P.H);
    auto& B=Modelo;
    P.Caja(0.,65.,P.W,B.Y-65.,P.Fondo);
    P.Caja(0.,B.Y,B.X,B.H,P.Fondo);
    P.Caja(B.X+B.W,B.Y,P.W-B.X-B.W,B.H,P.Fondo);
    P.Caja(0.,B.Y+B.H,P.W,P.H-B.Y-B.H,P.Fondo);
    const auto& Pieza=P.A.TC.Lista[P.A.TC.Activo];
    P.Txt(18,81,TEXT("TC   /   ")+Serie.ToUpper(),11,P.Menta,true,143);
    P.Txt(18,102,TEXT("TRES PLANOS"),11,P.Gris,true,143);
    P.Caja(155,81,1,42,P.Linea);
    P.Txt(172,88,Pieza.Nombre,18,P.Blanco,true,P.W-1100.);
    double X=P.W-905.;
    P.Boton(X,84,154,36,Curso?TEXT("Cambiar guía"):TEXT("Guías con voz"),TEXT("mpr.curso"),Leer,12,P.Menta);
    P.Boton(X+162,84,114,36,TEXT("Máscara"),TEXT("mpr.etiqueta"),P.A.TC.Mascara,11);
    P.Boton(X+284,84,106,36,TEXT("Estudio"),TEXT("mpr.encajar"),Completo,11);
    P.Boton(X+398,84,102,36,TEXT("Enfocar"),TEXT("mpr.foco"),false,11);
    P.Boton(X+508,84,39,36,TEXT("−"),TEXT("mpr.menos"),false,14);
    P.Txt(X+550,92,Numero(Aumento)+TEXT("×"),12,P.Blanco,true,63,1);
    P.Boton(X+614,84,39,36,TEXT("+"),TEXT("mpr.mas"),false,14);
    P.Boton(X+661,84,79,36,TEXT("Centrar"),TEXT("mpr.centrar"),false,10);
    P.Boton(X+748,84,139,36,TEXT("‹   Un plano"),TEXT("mpr.volver"),false,12);
    P.Caja(B.X,B.Y-37.,B.W,37.,P.Tarjeta);
    P.Txt(B.X+15,B.Y-29,TEXT("3D   /   ")+FString(Nombre[Plano]),13,P.Blanco,true,B.W-192);
    P.Boton(B.X+B.W-154.,B.Y-33.,145.,29.,Recortada?TEXT("Ver pieza entera"):TEXT("Cortar la pieza"),TEXT("mpr.partir"),false,10,P.Menta);
    P.Caja(B.X,B.Y+B.H,B.W,28.,P.Tarjeta);
    P.Txt(B.X+14.,B.Y+B.H+5.,TEXT("Girá con el ratón   ·   Acercá con la rueda"),10,P.Gris,false,B.W-28.);
    P.L.PushClip(FSlateClippingZone(P.Geo(B.X,B.Y,B.W,B.H)));
    if(Marcado){
        auto Q=Senal;
        for(int i=0;i<32;++i){
            double a=i*UE_DOUBLE_PI/16.,b=(i+1)*UE_DOUBLE_PI/16.;
            P.Linea2(Q.X+8.*FMath::Cos(a),Q.Y+8.*FMath::Sin(a),Q.X+8.*FMath::Cos(b),Q.Y+8.*FMath::Sin(b),Apunte,2.);
        }
    }else{
        P.Caja(B.X+7,B.Y+B.H-33,B.W-14.,27.,P.Fondo,.9f);
        P.Txt(B.X+15,B.Y+B.H-29,TEXT("Cruce fuera de la vista 3D"),11,P.Oro,true,B.W-30.);
    }
    const bool A0=B.Contiene(Testigos[0]),B0=B.Contiene(Testigos[1]);
    Regla3(P,Testigos[0],Testigos[1],A0&&B0,A0,B0);
    P.L.PopClip();
    for(int j=0;j<3;++j)Muestra(P,j);
    if(!Leer)Medir(P);
    ControlesVoz(P);
    P.Txt(19,P.H-28,TEXT("Tocá para ubicar   ·   Rueda para cambiar de corte   ·   Ctrl + rueda para acercar   ·   Índices desde cero"),10,P.Gris,false,P.W-582.);
    P.Txt(P.W-567,P.H-28,TEXT("TotalSegmentator   /   Wasserthal y cols.   /   CC BY 4.0   /   Uso docente"),10,P.Tenue,false,547.,2);
}