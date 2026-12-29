#include "AstraTriplano.h"
#include "AstraPantalla.h"
#include "AstraFormas.h"
#include "AstraBuscaTalleres.h"
#include "AstraRealidad.h"
namespace AstraPanel {
static FString Num(double V,int32 Dec=1){
    return FString::Printf(TEXT("%.*f"),Dec,V).Replace(TEXT("."),TEXT(","));
}
}
void FAstraPintor::Cortes(){
    using namespace AstraPanel;
    if(A.Cruce){A.Cruce->Pintar(*this);return;}
    auto& TC=A.TC;
    if(!TC.Lista.Num()){
        Txt(24,145,TEXT("El volumen de referencia no está disponible."),16);
        Boton(W-180,92,152,37,TEXT("Volver"),TEXT("atras"));return;
    }
    const auto& P=TC.Lista[TC.Activo];
    Caja(0,65,312,H-65,Fondo,.99f);Caja(311,65,1,H,Linea);
    Txt(20,90,TEXT("RECONSTRUCCIÓN   /   TC"),11,Menta,true);
    Txt(19,118,TEXT("Estructuras"),21,Blanco,true);
    Txt(21,161,FString::FromInt(TC.Lista.Num())+TEXT(" piezas   ·   2 estudios"),11,Gris);
    int32 Lim=FMath::Min(TC.Lista.Num(),A.InicioTC+int32((H-302)/40));
    for(int32 j=A.InicioTC;j<Lim;j++){
        double Y=206+(j-A.InicioTC)*40;
        auto& M=TC.Lista[j];
        if(TC.Activo==j)Caja(10,Y,291,38,0x17403E);
        else if(Cursor.X<306&&Cursor.Y>=Y&&Cursor.Y<Y+38)Caja(10,Y,291,38,Clara);
        Caja(21,Y+14,9,9,M.Color);
        Txt(42,Y+9,M.Nombre,11,TC.Activo==j?Blanco:Gris,TC.Activo==j,231);
        if(M.Parcial)Txt(280,Y+8,TEXT("*"),12,Oro,true);
        Hit(10,Y,291,38,TEXT("T")+FString::FromInt(j));
    }
    Boton(20,H-89,58,32,TEXT("‹"),TEXT("arriba"));Boton(230,H-89,58,32,TEXT("›"),TEXT("abajo"));
    Txt(80,H-84,FString::Printf(TEXT("%d a %d"),A.InicioTC+1,Lim),12,Gris,false,146,1);
    Txt(20,H-40,TEXT("* Toca el límite del estudio"),10,Oro);
    double Iz=336,Med=310+(W-310)*.52;
    AstraFormas::TituloTC(*this,P.Id,P.Nombre,Iz,Med-Iz-15);
    Txt(Iz,139,TEXT("SERIE   ")+P.Caso.ToUpper()+TEXT("     /     VÓXEL   1,5 mm"),11,Menta,true);
    if(P.Parcial)Txt(Iz,167,TEXT("Cobertura parcial, volumen limitado al campo visible"),11,Oro,false,Med-Iz-14);
    Txt(Iz,H-233,TEXT("Máscara original"),11,Gris);
    Txt(Iz,H-211,Num(P.Ml,2)+TEXT(" ml"),17,Blanco,true);
    Txt(Iz+205,H-233,TEXT("Malla reducida"),11,Gris);
    Txt(Iz+205,H-211,Num(P.MallaMl,2)+TEXT(" ml"),17,Blanco,true);
    Txt(Iz+408,H-233,TEXT("Diferencia"),11,Gris);
    Txt(Iz+408,H-211,Num(P.Error,2)+TEXT(" %"),16,Menta,true);
    Txt(Iz,H-166,FString::Printf(TEXT("%d triángulos    ·    P95 a vértices    "),P.NT)+Num(P.D95,2)+TEXT(" mm"),12,Gris,false,Med-Iz-26);
    Parrafo(Iz,H-137,Med-Iz-28,TEXT("Control de la malla frente a su máscara. La posición del plano se muestra en turquesa."),11,Tenue,2);
    double esp=FMath::Min(146.,(Med-Iz-15.)/4);
    Boton(Iz,H-72,esp-7,38,TEXT("Plano"),TEXT("rotulos"),A.VerCapas,11);
    Boton(Iz+esp,H-72,esp-7,38,TEXT("Vecinos"),TEXT("contexto"),TC.Contexto,11);
    Boton(Iz+2*esp,H-72,esp-7,38,TEXT("Enfocar"),TEXT("reiniciacam"),false,11);
    Boton(Iz+3*esp,H-72,esp-7,38,TEXT("Mesa RA"),TEXT("ra.abrir"),false,11,Menta);
    const double An=W-Med-26;
    Caja(Med,82,An,H-111,Tarjeta,.99f);
    Txt(Med+23,100,TEXT("Mismo estudio"),14,Blanco,true,An-318);
    Boton(W-330,92,139,36,TEXT("Tres planos   U"),TEXT("mpr.abrir"),false,11,Menta);
    Boton(W-182,92,135,36,TEXT("Cerrar   ×"),TEXT("atras"),false,11);
    const FString Planos[]={TEXT("Axial"),TEXT("Coronal"),TEXT("Sagital")};
    for(int32 i=0;i<3;i++)Boton(Med+18+i*((An-36)/3),151,(An-36)/3-4,37,Planos[i],TEXT("P")+FString::FromInt(i),TC.Plano==i,12);
    Caja(Med+17,201,An-34,H-448,0x050A12);
    if(TC.Textura.IsValid()){
        A.PincelTC.SetResourceObject(TC.Textura.Get());A.PincelTC.DrawAs=ESlateBrushDrawType::Image;
        Imagen(A.PincelTC,Med+18,201,An-36,H-448,double(TC.W)/TC.H);
    }
    Txt(Med+28,214,TC.Plano==2?TEXT("A"):TEXT("D"),11,Menta,true);
    Txt(W-78,214,TC.Plano==2?TEXT("P"):TEXT("I"),11,Menta,true);
    Txt(Med+26,H-231,FString::Printf(TEXT("Corte %d de %d"),TC.Pos+1,TC.Limite()),12,Blanco,true);
    Boton(W-237,H-237,186,33,TEXT("Máscara de la pieza"),TEXT("mascara"),TC.Mascara,11);
    Boton(Med+22,H-182,39,29,TEXT("−"),TEXT("menoscorte"));Boton(W-90,H-182,39,29,TEXT("+"),TEXT("mascorte"));
    double Barra=An-162;
    Caja(Med+80,H-170,Barra,5,Linea);Caja(Med+80,H-170,Barra*TC.Pos/FMath::Max(1,TC.Limite()-1),5,Menta);
    Hit(Med+80,H-185,Barra,34,TEXT("corte"));
    FString Ventanas[]={TEXT("Auto"),TEXT("Pulmón"),TEXT("Tejido"),TEXT("Hueso")};
    for(int32 i=0;i<4;i++)Boton(Med+19+i*((An-38)/4),H-130,(An-38)/4-5,34,Ventanas[i],TEXT("W")+FString::FromInt(i),TC.Ventana==i,11);
    Txt(Med+21,H-72,TEXT("TotalSegmentator   /   Wasserthal y cols.   /   CC BY 4.0"),11,Tenue,false,An-42);
}
void FAstraPintor::Documentos(){
    Caja(27,80,W-54,H-109,Fondo,.99f);
    const auto& C=A.Cap();
    if(A.Panel==TEXT("ficha")){Ficha();return;}
    if(A.Panel==TEXT("indice")){
        Txt(57,109,TEXT("Sistemas y escalas"),21,Blanco,true);Txt(58,164,TEXT("Elegí una entrada para ir al recorrido de ese sistema."),13,Gris);
        TArray<FString> V;
        for(int32 j=0;j<A.Capitulos.Num();++j){
            auto& Cap=A.Capitulos[j];if(V.Contains(Cap.Grupo))continue;V.Add(Cap.Grupo);
            int32 k=V.Num()-1;double D=(W-116.)/4.,X=57+(k%4)*D,Y=230+(k/4)*144;
            int32 n=0;double Seg=0;for(auto& Otro:A.Capitulos)if(Otro.Grupo==Cap.Grupo){n++;Seg+=Otro.Duracion;}
            Caja(X,Y,D-14,126,Cap.Grupo==C.Grupo?0x143F42:Clara);
            Caja(X,Y,4,126,Cap.Grupo==C.Grupo?Menta:Linea);
            Txt(X+19,Y+15,FString::Printf(TEXT("%02d"),k+1),11,Menta,true);
            Txt(X+19,Y+40,Cap.Grupo,18,Blanco,true,D-48);
            Txt(X+19,Y+84,FString::Printf(TEXT("%d capítulos   /   "),n)+Minutos(Seg),12,Gris);
            Hit(X,Y,D-14,126,TEXT("C")+FString::FromInt(j));
        }
        return;
    }
    Txt(57,99,A.Panel==TEXT("fuentes")?TEXT("Estudios y procedencia"):TEXT("Lectura del capítulo"),19,Menta,true);
    Txt(58,150,C.Titulo,25,Blanco,true,W-316.);
    Txt(59,202,C.Bajada,14,Gris,false,W-147);
    double Y=260;
    int32 Count=A.Panel==TEXT("fuentes")?C.Fuentes.Num():C.Frases.Num();
    A.InicioRecursos=FMath::Clamp(A.InicioRecursos,0,FMath::Max(Count-3,0));
    for(int32 j=A.InicioRecursos;j<Count&&Y<H-160;++j){
        Caja(56,Y,W-116,1,Linea);
        if(A.Panel==TEXT("fuentes")){
            Txt(63,Y+20,FString::Printf(TEXT("%02d"),j+1),12,Menta,true);
            Txt(125,Y+15,C.Fuentes[j],15,Blanco,true,W-435);
            Txt(125,Y+49,C.Urls[j],12,Gris,false,W-430);
            Boton(W-256,Y+21,174,38,TEXT("Copiar enlace"),TEXT("U")+FString::FromInt(j),false,11);
            Y+=88;
        }else {
            Txt(60,Y+19,Minutos(C.Inicio[j]),12,Azul,true);
            Y=Parrafo(145,Y+17,W-220,C.Frases[j],14,j==A.E.Frase?Menta:Blanco,3)+16;
        }
    }
    Txt(60,H-94,A.Estado.IsEmpty()?TEXT("El modelo es educativo. Cada medición se interpreta en el contexto de su estudio."):A.Estado,12,Gris);
    Boton(W-355,H-109,124,37,TEXT("Arriba"),TEXT("arriba"));Boton(W-218,H-109,128,37,TEXT("Abajo"),TEXT("abajo"));
}
void FAstraPintor::Busqueda(){
    Caja(27,80,W-54,H-109,Fondo,.994f);
    if(AstraBuscaTalleres::Mostrar(*this))return;
    Txt(60,109,TEXT("Buscar en el atlas"),20,Menta,true);
    Txt(60,159,TEXT("Preguntá por un mecanismo, una enfermedad o cómo se hizo un descubrimiento."),13,Gris);
    Caja(60,212,W-383,54,Clara);
    Txt(77,227,A.Consulta.IsEmpty()?TEXT("¿Qué pasa en el riñón si baja el gasto cardíaco?"):A.Consulta+TEXT(" |"),14,A.Consulta.IsEmpty()?Tenue:Blanco,false,W-422);
    Boton(W-307,212,126,54,TEXT("Buscar"),TEXT("consultar"),true,12);
    Boton(W-168,212,106,54,TEXT("Limpiar"),TEXT("borrar"),false,12);
    Txt(62,299,TEXT("EVIDENCIA DEL ATLAS"),11,Tenue,true);
    double Y=348;
    for(const auto& S0:A.Respuesta){
        Y=Parrafo(63,Y,W-131,S0,14,Blanco,3)+15;
    }
    if(!A.Coincidencias.Num()&&!A.Respuesta.Num())
        Parrafo(64,350,W-172,TEXT("Escribí una pregunta y presioná Enter. Los resultados enlazan la explicación con el capítulo, su modelo y los estudios citados."),16,Gris);
    for(int32 j=0;j<FMath::Min(6,A.Coincidencias.Num());j++){
        int32 K=A.Coincidencias[j];if(!A.Capitulos.IsValidIndex(K))continue;auto& T=A.Capitulos[K];
        const double D=(W-115)/3.,X=59+(j%3)*D,P=H-326+(j/3)*128;
        Caja(X,P,D-15,115,Clara);Txt(X+18,P+13,FString::Printf(TEXT("[%d]   "),j+1)+T.Grupo,11,Menta,true,D-45);
        Txt(X+18,P+39,T.Titulo,15,Blanco,true,D-49);
        Txt(X+18,P+78,T.Bajada,11,Gris,false,D-47);
        Hit(X,P,D-15,115,TEXT("C")+FString::FromInt(K));
    }
}

