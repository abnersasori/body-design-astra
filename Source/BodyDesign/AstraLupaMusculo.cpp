#include "AstraPantalla.h"
#include "Engine/Texture2D.h"
#include "HAL/PlatformApplicationMisc.h"
#include "ImageUtils.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"

// Vista opcional. No altera capítulos, cámara, reloj, capas ni audio.
// Moo & Herzog (2018), fig. 1C, CC BY 4.0. Ver placas/ev_sarcomero-LICENCIA.txt.
namespace AstraOpticaMuscular
{
using FP = FAstraPintor;
constexpr int32 NX=1617, NY=1049, Escala10=93, DesdeX=968, AnchoX=294;
constexpr int32 Instante[] = {0, 261, 304, 348, 391, 435, 478, 521, 565, 608};
constexpr const TCHAR* DOI=TEXT("https://doi.org/10.1038/s41598-018-33658-7");
constexpr const TCHAR* Licencia=TEXT("https://creativecommons.org/licenses/by/4.0/");
struct FMuestra
{
    // Datos publicados por hilera en décimas de µm y décimas de punto porcentual.
    // Y y los once máximos locales X son índices de píxel del JPEG del PDF, base cero.
    int32 Y, Media10, CV10, X[11];
};
constexpr FMuestra Serie[20] = {
    { 105, 23, 46, {1013, 1036, 1058, 1079, 1100, 1122, 1141, 1163, 1184, 1206, 1227}},
    { 150, 22, 77, {1019, 1041, 1063, 1080, 1104, 1123, 1143, 1164, 1187, 1205, 1224}},
    { 194, 22, 67, {1015, 1037, 1056, 1077, 1098, 1118, 1139, 1159, 1179, 1198, 1219}},
    { 238, 22, 66, {1006, 1028, 1046, 1067, 1088, 1109, 1130, 1151, 1172, 1190, 1213}},
    { 283, 22, 71, {1015, 1037, 1056, 1077, 1098, 1117, 1140, 1160, 1180, 1201, 1220}},
    { 327, 22, 67, {1004, 1024, 1044, 1065, 1084, 1104, 1125, 1145, 1166, 1187, 1207}},
    { 371, 22, 65, {1016, 1035, 1055, 1076, 1097, 1117, 1137, 1158, 1178, 1201, 1221}},
    { 415, 22, 71, {1013, 1033, 1053, 1072, 1093, 1113, 1132, 1154, 1173, 1195, 1215}},
    { 459, 22, 57, {1022, 1042, 1061, 1081, 1102, 1122, 1143, 1162, 1182, 1204, 1225}},
    { 503, 22, 65, {1010, 1030, 1049, 1071, 1089, 1112, 1130, 1150, 1171, 1192, 1213}},
    { 636, 26, 36, {993, 1016, 1041, 1067, 1091, 1113, 1139, 1162, 1185, 1209, 1233}},
    { 680, 25, 64, {1007, 1031, 1055, 1080, 1101, 1125, 1148, 1174, 1198, 1218, 1241}},
    { 725, 26, 47, {1006, 1031, 1055, 1078, 1100, 1124, 1148, 1168, 1193, 1219, 1239}},
    { 769, 25, 43, {998, 1020, 1045, 1068, 1091, 1114, 1139, 1158, 1185, 1206, 1232}},
    { 814, 25, 43, {987, 1009, 1033, 1057, 1079, 1103, 1126, 1149, 1173, 1197, 1222}},
    { 857, 25, 50, {995, 1018, 1042, 1065, 1086, 1112, 1135, 1158, 1183, 1205, 1231}},
    { 902, 25, 40, {1002, 1025, 1049, 1071, 1095, 1118, 1143, 1165, 1191, 1214, 1239}},
    { 946, 25, 40, {1006, 1029, 1052, 1076, 1098, 1121, 1145, 1170, 1192, 1218, 1241}},
    { 989, 25, 39, {1005, 1028, 1051, 1074, 1099, 1123, 1147, 1171, 1194, 1217, 1240}},
    {1034, 26, 40, {1006, 1030, 1053, 1077, 1101, 1125, 1149, 1172, 1195, 1219, 1243}}
};
struct FRegla
{
    int32 Primero=0, Ultimo=10, Ancla=-1;
};
static FString Numero(double V)
{
    return FString::Printf(TEXT("%.1f"),V).Replace(TEXT("."),TEXT(","));
}
static int32 Banda(const FMuestra& M,double Frac)
{
    const double X=DesdeX+FMath::Clamp(Frac,0.,1.)*AnchoX;
    int32 I=0;
    while(I<10 && X>.5*(M.X[I]+M.X[I+1]+1))++I;
    return I;
}
}

struct FAstraLupaMusculo
{
    TStrongObjectPtr<UTexture2D> Foto;
    FSlateBrush Pincel;
    AstraOpticaMuscular::FRegla Regla[2];
    int32 Modo=0, Tiempo=1;
    bool Original=false;
    FString Aviso;
    FAstraLupaMusculo()
    {
        using namespace AstraOpticaMuscular;
        TArray<uint8> J;
        if(!FFileHelper::LoadFileToArray(J,*AstraDatos::Ruta(TEXT("placas/ev_sarcomero.jpg"))))return;
        // Nunca dibujar medidas calibradas sobre una placa sustituida o remuestreada.
        if(J.Num()!=203183 || FCrc::MemCrc32(J.GetData(),J.Num())!=0xb2231832u)return;
        Foto.Reset(FImageUtils::ImportBufferAsTexture2D(J));
        if(!Foto.IsValid() || Foto->GetSizeX()!=NX || Foto->GetSizeY()!=NY){Foto.Reset();return;}
        Pincel.SetResourceObject(Foto.Get());
        Pincel.DrawAs=ESlateBrushDrawType::Image;
    }
    int32 Fila(int32 Lado)const
    {
        // En los dos primeros modos el reposo se conserva arriba.
        return Modo==2 ? 10*Lado+Tiempo : 10*Modo+(Lado==0 ? 0 : Tiempo);
    }
    void Reiniciar()
    {
        for(auto& R:Regla)R={};
        Aviso.Reset();
    }
    void Elegir(int32 NuevoModo,int32 Paso)
    {
        Modo=FMath::Clamp(NuevoModo,0,2);
        Tiempo=FMath::Clamp(Paso,Modo==2 ? 0 : 1,9);
        Reiniciar();
    }
};

bool AstraMandoLupaMusculo(FAstraAtlas& A,const FString& Codigo,double Frac)
{
    using namespace AstraOpticaMuscular;
    if(A.Panel!=TEXT("lupa_musculo"))return false;
    // Al abrir directamente una medición, el taller reproduce los mandos antes del primer dibujo.
    if(!A.LupaMusculo.IsValid())A.LupaMusculo=MakeShared<FAstraLupaMusculo>();
    auto& D=*A.LupaMusculo;
    if(Codigo==TEXT("mus.figura")){D.Original=!D.Original;D.Reiniciar();return true;}
    if(Codigo==TEXT("mus.doi") || Codigo==TEXT("mus.licencia")){
        const bool EsDOI=Codigo==TEXT("mus.doi");
        FPlatformApplicationMisc::ClipboardCopy(EsDOI ? DOI : Licencia);
        D.Aviso=EsDOI ? TEXT("Enlace del estudio copiado") : TEXT("Enlace de la licencia copiado");
        return true;
    }
    if(Codigo==TEXT("mus.reiniciar") || Codigo==TEXT("reiniciacam")){D.Reiniciar();return true;}
    if(Codigo==TEXT("prevfrase") || Codigo==TEXT("arriba") || Codigo==TEXT("zoom+")){
        D.Elegir(D.Modo,D.Tiempo-1);return true;
    }
    if(Codigo==TEXT("posfrase") || Codigo==TEXT("abajo") || Codigo==TEXT("zoom-")){
        D.Elegir(D.Modo,D.Tiempo+1);return true;
    }
    if(Codigo.StartsWith(TEXT("mus.modo."))){
        D.Elegir(FCString::Atoi(*Codigo.Mid(9)),D.Tiempo);return true;
    }
    if(Codigo.StartsWith(TEXT("mus.paso."))){
        D.Elegir(D.Modo,FCString::Atoi(*Codigo.Mid(9)));return true;
    }
    if(Codigo.StartsWith(TEXT("mus.fila."))){
        const int32 I=FMath::Clamp(FCString::Atoi(*Codigo.Mid(9)),0,19);
        D.Elegir(I%10==0 ? 2 : I/10,I%10);D.Original=false;return true;
    }
    if(Codigo==TEXT("mus.arriba") || Codigo==TEXT("mus.abajo")){
        if(D.Original || !D.Foto.IsValid())return true;
        const int32 Lado=Codigo==TEXT("mus.arriba") ? 0 : 1;
        auto& R=D.Regla[Lado];
        const int32 I=Banda(Serie[D.Fila(Lado)],Frac);
        D.Aviso.Reset();
        if(R.Ancla<0)R.Ancla=I;
        else {
            if(I!=R.Ancla){R.Primero=FMath::Min(I,R.Ancla);R.Ultimo=FMath::Max(I,R.Ancla);}
            R.Ancla=-1;
        }
        return true;
    }
    // "atras" y los controles generales siguen su ruta normal.
    return false;
}

namespace AstraOpticaMuscular
{
// Encuadre de un rectángulo del JPEG, a escala uniforme, sin cambiar la textura.
static void Ventana(FP& P,FAstraLupaMusculo& D,double X,double Y,double U,double V,double W,double H,double K)
{
    const double Ratio=double(NX)/NY;
    const double Zoom=NX/FMath::Min(W,H*Ratio);
    const FVector2D Pan((.5*NX-U-.5*W)*K,(.5*NY-V-.5*H)*K);
    P.Imagen(D.Pincel,X,Y,W*K,H*K,Ratio,Zoom,Pan);
}
static void Hilera(FP& P,FAstraLupaMusculo& D,int32 Lado,double X,double Y,double W)
{
    const int32 I=D.Fila(Lado);
    const FMuestra& M=Serie[I];
    const FRegla& R=D.Regla[Lado];
    const uint32 Color=I<10 ? FP::Azul : FP::Oro;
    P.Caja(X,Y,W,206.,FP::Tarjeta);
    P.Caja(X,Y,3.,206.,Color);
    const FString Titulo=FString(I<10 ? TEXT("Corto  ·  90°") : TEXT("Largo  ·  180°"))+
        (I%10==0 ? TEXT("    /    Reposo") : TEXT("    /    Activado"))+
        TEXT("   ·   ")+FString::FromInt(Instante[I%10])+TEXT(" ms");
    P.Txt(X+20,Y+11,Titulo,14,Color,true,W*.46);
    const FString Metricas=TEXT("Media de la fila   ")+Numero(M.Media10*.1)+TEXT(" µm      CV   ")+Numero(M.CV10*.1)+TEXT(" %");
    P.Txt(X+.48*W,Y+12,Metricas,13,FP::Blanco,true,.52*W-20.,2);

    const double Iz=X+21., Arr=Y+59., An=W-42., K=An/AnchoX, Al=21.*K;
    Ventana(P,D,Iz,Arr,DesdeX,M.Y-10.,AnchoX,21.,K);
    const bool Sobre=P.Cursor.X>=Iz && P.Cursor.X<=Iz+An && P.Cursor.Y>=Arr-9. && P.Cursor.Y<=Arr+Al+10.;
    const int32 Act=Sobre ? Banda(M,(P.Cursor.X-Iz)/An) : -1;
    const bool Trazando=R.Ancla>=0;
    const bool Falta=Trazando && (Act<0 || Act==R.Ancla);
    const int32 Inicio=Trazando ? (Falta ? R.Ancla : FMath::Min(R.Ancla,Act)) : R.Primero;
    const int32 Fin=Trazando ? (Falta ? R.Ancla : FMath::Max(R.Ancla,Act)) : R.Ultimo;
    auto Centro=[&](int32 J){return Iz+(M.X[J]+.5-DesdeX)*K;};
    P.Caja(Centro(Inicio),Arr-11.,Centro(Fin)-Centro(Inicio),2.,Color);
    for(int32 J=0;J<11;++J){
        const bool Extremo=J==Inicio || J==Fin;
        const double U=Centro(J), Alto=Extremo ? 13. : 6.;
        const uint32 Marca=J==Act ? FP::Menta : (J>=Inicio && J<=Fin ? Color : FP::Tenue);
        P.Caja(U-1.,Arr-Alto-2.,2.,Alto,Marca);
        // En franjas inclinadas la referencia pertenece a la línea central del encuadre.
        if(Extremo || J==Act){
            P.Caja(U-4.,Arr+.5*Al-4.,8.,8.,FP::Fondo);
            P.Caja(U-2.5,Arr+.5*Al-2.5,5.,5.,Marca);
        }
    }
    P.Hit(Iz,Arr-9.,An,Al+19.,Lado ? TEXT("mus.abajo") : TEXT("mus.arriba"));
    const double Barra=Escala10*K;
    P.Caja(Iz,Y+160.,Barra,3.,FP::Blanco);
    P.Caja(Iz,Y+156.,2.,11.,FP::Blanco);
    P.Caja(Iz+Barra-2.,Y+156.,2.,11.,FP::Blanco);
    P.Txt(Iz,Y+173.,TEXT("10 µm"),12,FP::Gris,true,Barra,1);
    const double A=Iz+Barra+23., Libre=X+W-20.-A;
    if(Falta){
        P.Txt(A,Y+151.,TEXT("Elegí otra marca de esta fila."),13,FP::Menta,true,Libre,2);
        P.Txt(A,Y+174.,TEXT("Repetí la misma para cancelar."),11,FP::Gris,false,Libre,2);
    }else{
        const int32 N=Fin-Inicio;
        const double Distancia=(M.X[Fin]-M.X[Inicio])*10./Escala10;
        const FString Medida=FString::FromInt(N)+(N==1 ? TEXT(" intervalo") : TEXT(" intervalos"))+
            TEXT("   ≈   ")+Numero(Distancia)+TEXT(" µm");
        P.Txt(A,Y+145.,Medida,15,Color,true,Libre,2);
        const FString Pie=N==1 ? TEXT("Separación horizontal aproximada") :
            TEXT("Promedio local   ≈   ")+Numero(Distancia/N)+TEXT(" µm por intervalo");
        P.Txt(A,Y+174.,Pie,12,FP::Gris,false,Libre,2);
    }
}

static void Dispersion(FP& P,const FAstraLupaMusculo& D,double X,double Y,double W)
{
    P.Caja(X,Y,W,426.,FP::Tarjeta);
    const double B=X+20., N=W-40., U=B+38., V=Y+270., L=N-54.;
    P.Txt(B,Y+14.,TEXT("Qué se ve entre las marcas"),15,FP::Blanco,true,N);
    P.Parrafo(B,Y+49.,N,
        TEXT("Cada franja clara señala una banda A. El equipo estimó la longitud del sarcómero entre centros de bandas vecinas. Los discos Z quedan fuera de esta medición."),
        12,FP::Gris,4);
    P.Txt(B,Y+140.,TEXT("Variación entre intervalos   ·   CV (%)"),13,FP::Blanco,true,N);
    auto Px=[&](int32 J){return U+L*Instante[J]/608.;};
    auto Py=[&](int32 Decimas){return V-1.16*Decimas;};
    for(int32 J=0;J<=8;J+=4){
        P.Txt(B,Py(J*10)-9.,FString::FromInt(J),11,FP::Gris,false,25.,2);
        P.Caja(U,Py(J*10),L,1.,FP::Linea);
    }
    for(int32 J:{0,1,9})P.Txt(Px(J)-24.,V+7.,FString::FromInt(Instante[J]),11,FP::Gris,false,48.,1);
    P.Txt(U+L*.61,V+7.,TEXT("Tiempo (ms)"),10,FP::Gris,false,L*.26,1);
    // Tiempos físicos y puntos discretos. No se inventan imágenes entre 0 y 261 ms.
    for(int32 I=0;I<20;++I){
        const double X0=Px(I%10), Y0=Py(Serie[I].CV10);
        const bool Sel=(I==D.Fila(0) || I==D.Fila(1));
        const uint32 C=I<10 ? FP::Azul : FP::Oro;
        if(Sel){P.Caja(X0-6.,Y0-6.,12.,12.,FP::Blanco);P.Caja(X0-5.,Y0-5.,10.,10.,FP::Fondo);}
        P.Caja(X0-3.,Y0-3.,6.,6.,C);
    }
    P.Caja(B,Y+316.,9.,9.,FP::Azul);
    P.Txt(B+17.,Y+310.,TEXT("Corto · 90°"),11,FP::Azul,true,N*.43);
    P.Caja(B+N*.5,Y+316.,9.,9.,FP::Oro);
    P.Txt(B+N*.5+17.,Y+310.,TEXT("Largo · 180°"),11,FP::Oro,true,N*.43);
    P.Parrafo(B,Y+343.,N,
        TEXT("El coeficiente de variación expresa la desviación estándar como porcentaje de la media. Un valor mayor indica más dispersión relativa en esa fila."),
        11.5,FP::Gris,4);
}

static void Comparar(FP& P,FAstraLupaMusculo& D,double X,double Y,double W)
{
    const double Iz=W*.65, Sep=18., Der=W-Iz-Sep;
    P.Txt(X,Y+107.,TEXT("Comparar"),13,FP::Gris,true,125.);
    const TCHAR* Modos[]={TEXT("Corto · reposo y activación"),TEXT("Largo · reposo y activación"),TEXT("Corto y largo · mismo instante")};
    const double An=(Iz-128.)/3.;
    for(int32 I=0;I<3;++I)P.Boton(X+128.+I*An,Y+98.,An-6.,38.,Modos[I],TEXT("mus.modo.")+FString::FromInt(I),D.Modo==I,12);
    P.Boton(X+Iz+Sep,Y+98.,Der,38.,TEXT("Restablecer la regla de diez intervalos"),TEXT("mus.reiniciar"),false,12,FP::Menta);
    P.Txt(X,Y+159.,TEXT("Tiempo (ms)"),12,FP::Gris,true,125.);
    const double Paso=(W-128.+6.)/10.;
    for(int32 I=0;I<10;++I){
        const double U=X+128.+I*Paso;
        if(!I && D.Modo<2)P.Txt(U,Y+159.,TEXT("0 · fijo"),12,FP::Gris,true,Paso-6.,1);
        else P.Boton(U,Y+151.,Paso-6.,36.,FString::FromInt(Instante[I]),TEXT("mus.paso.")+FString::FromInt(I),D.Tiempo==I,12);
    }
    Hilera(P,D,0,X,Y+208.,Iz);
    Hilera(P,D,1,X,Y+428.,Iz);
    Dispersion(P,D,X+Iz+Sep,Y+208.,Der);
    P.Txt(X,Y+651.,TEXT("Tocá dos marcas de una fila para medir. La regla estima la distancia horizontal en esta ampliación. La media publicada incluye toda la fila y corrige la inclinación."),13,FP::Blanco,true,W);
    P.Txt(X,Y+683.,TEXT("Las tomas de la región distal no identifican a cada sarcómero a lo largo del tiempo. Para medir la fuerza, los autores usaron un sensor en el tendón."),12,FP::Gris,false,W);
}
static void Figura(FP& P,FAstraLupaMusculo& D,double X,double Y,double W)
{
    const double Iz=W*.47, An=960., Al=NY, K=FMath::Min(598./Al,(Iz-12.)/An);
    const double U=X+.5*(Iz-An*K), V=Y+105., B=X+Iz+32., N=W-Iz-32.;
    P.Caja(X,Y+98.,Iz,612.,FP::Tarjeta);
    Ventana(P,D,U,V,657.,0.,An,Al,K);
    for(int32 I=0;I<20;++I){
        const double C=V+(Serie[I].Y+.5)*K;
        if(I==D.Fila(0) || I==D.Fila(1)){
            const uint32 Color=I<10 ? FP::Azul : FP::Oro;
            P.Caja(U-13.,C-7.,8.,14.,Color);
            P.Caja(U+An*K+5.,C-7.,8.,14.,Color);
        }
        P.Hit(U,C-18.*K,An*K,36.*K,TEXT("mus.fila.")+FString::FromInt(I));
    }
    P.Txt(B,Y+103.,TEXT("Figura 1C   /   Las veinte muestras"),18,FP::Blanco,true,N);
    P.Parrafo(B,Y+148.,N,
        TEXT("Elegí una fila para examinarla. Arriba, el músculo estaba corto, con el tobillo a 90°. Abajo, estaba largo, a 180°. Cada serie empieza en reposo. La barra negra equivale a diez micrómetros."),
        13,FP::Gris,4);
    P.Txt(B,Y+251.,TEXT("Cómo se registró"),15,FP::Menta,true,N);
    P.Parrafo(B,Y+287.,N,
        TEXT("La microscopía de segundo armónico revela el patrón periódico de las bandas A. SL es la distancia media entre sus centros vecinos. CV mide la dispersión relativa. La imagen a los 215 ms quedó fuera por su calidad."),
        13,FP::Gris,4);
    P.Txt(B,Y+394.,TEXT("Qué cambia al activarse"),15,FP::Menta,true,N);
    P.Parrafo(B,Y+428.,N,
        TEXT("La tensión puede aumentar aunque el acortamiento local sea pequeño. En el conjunto del estudio, el acortamiento medio fue de 0 a 3 % en la región distal y de 6,7 a 7,1 % en la región media. La figura de la izquierda es un ejemplo distal."),
        13,FP::Gris,5);
    P.Txt(B,Y+558.,TEXT("Hasta dónde llega la imagen"),15,FP::Oro,true,N);
    P.Parrafo(B,Y+591.,N,
        TEXT("Se observó tejido superficial de ratón. Estas tomas de 2018 emplean una técnica distinta de las de 1954. No se sigue a cada sarcómero de principio a fin ni se puede diagnosticar una enfermedad muscular."),
        13,FP::Gris,5);
}
}

void AstraPintaLupaMusculo(FAstraPintor& P)
{
    using namespace AstraOpticaMuscular;
    auto& A=P.A;
    if(A.Panel!=TEXT("lupa_musculo"))return;
    // Cabecera() ya registró los enlaces de las secciones situadas debajo de la barra superior.
    A.Areas.RemoveAll([](const FAstraPick& Zona){return Zona.Caja.Top>=65.f;});
    if(!A.LupaMusculo.IsValid())A.LupaMusculo=MakeShared<FAstraLupaMusculo>();
    auto& D=*A.LupaMusculo;
    const double W=FMath::Min(P.W-88.,1520.), X=(P.W-W)*.5, Y=65.+FMath::Max(0.,.5*(P.H-900.));
    P.Caja(0.,65.,P.W,P.H-65.,FP::Fondo);
    P.Txt(X,Y+15.,TEXT("MICROSCOPÍA DE SEGUNDO ARMÓNICO    /    TIBIAL ANTERIOR DE RATÓN"),11,FP::Menta,true,W-410.);
    P.Txt(X-1.,Y+43.,TEXT("¿Qué distancia separa las bandas del músculo?"),21,FP::Blanco,true,W-414.);
    P.Boton(X+W-118.,Y+29.,118.,39.,TEXT("Cerrar"),TEXT("atras"),false,12);
    if(D.Foto.IsValid()){
        P.Boton(X+W-340.,Y+29.,211.,39.,D.Original ? TEXT("Volver a medir") : TEXT("Ver figura 1C"),TEXT("mus.figura"),D.Original,12,FP::Menta);
        if(D.Original)Figura(P,D,X,Y,W);
        else Comparar(P,D,X,Y,W);
    }else{
        P.Txt(X,Y+172.,TEXT("La micrografía falta o cambió. La regla necesita la figura calibrada."),17,FP::Oro,true,W);
        P.Txt(X,Y+231.,TEXT("Archivo requerido    /    Datos/Astra/placas/ev_sarcomero.jpg"),14,FP::Gris,false,W);
    }
    P.Caja(X,Y+723.,W,1.,FP::Linea);
    P.Txt(X,Y+741.,TEXT("Eng Kuan Moo y Walter Herzog   ·   Scientific Reports 8, 15235 (2018)   ·   Figura 1C   ·   CC BY 4.0"),12,FP::Blanco,true,W-460.);
    P.Txt(X,Y+771.,D.Aviso.IsEmpty() ? TEXT("DOI 10.1038/s41598-018-33658-7    /    Ampliación, regla y gráfico de Anatomy Astra") : D.Aviso,11,D.Aviso.IsEmpty() ? FP::Gris : FP::Menta,false,W-460.);
    P.Boton(X+W-413.,Y+744.,202.,39.,TEXT("Copiar DOI del estudio"),TEXT("mus.doi"),false,11);
    P.Boton(X+W-202.,Y+744.,202.,39.,TEXT("Copiar enlace CC BY 4.0"),TEXT("mus.licencia"),false,11);
}
