#include "AstraEvidencia.h"
#include "AstraPantalla.h"
#include "AstraTaller.h"
#include "HAL/PlatformApplicationMisc.h"

namespace AstraCotejo {
using namespace AstraDatos;
using A=FAstraAtlas;
using P=FAstraPintor;
static FObjeto Buscar(const A& a) {
    if(a.Panel!=TEXT("aula.publicacion")||a.Vista||a.Proteinas)return {};
    static FObjeto Lista=Leer(TEXT("detalle_clinico.json"));
    const auto Id=a.Vinculo(TEXT("alteracion"));
    if(!Lista||!Lista->HasTypedField<EJson::Object>(Id))return {};
    return Lista->GetObjectField(Id);
}
struct FDefinicion {
    const TCHAR* Clave;
    const TCHAR* Texto;
};
static const FDefinicion Breve[]={
    {TEXT("Porcentaje y puntos porcentuales"),TEXT("Si aparecen 20 casos por cada 100 en un grupo y 15 en otro, la diferencia es de 5 puntos. Respecto a 20, la reducción relativa es del 25 %. Preguntá siempre qué grupo sirve de referencia.")},
    {TEXT("Media, mediana y dispersión"),TEXT("La media suma los datos y divide por su número. Para la mediana se ordenan y se busca el centro. La desviación estándar indica cuánto se separan los valores de su media.")},
    {TEXT("RR    Riesgo relativo"),TEXT("Se divide el riesgo de un grupo por el del otro durante el mismo período. Con 15 de 100 frente a 20 de 100, el cociente es 0,75. Un valor de 1 indica el mismo riesgo.")},
    {TEXT("OR    Razón de momios"),TEXT("Los momios comparan sucesos con ausencias. En 15 de 100 son 15 frente a 85. La OR divide esos momios por los del otro grupo. Puede ser muy diferente del riesgo relativo.")},
    {TEXT("HR    Comparación en el tiempo"),TEXT("Compara las tasas instantáneas de un suceso entre quienes siguen en riesgo. Para interpretarla mirá qué se contó. Que llegue antes el alivio y que llegue antes una complicación tienen sentidos opuestos.")},
    {TEXT("IC del 95 %    Intervalo de confianza"),TEXT("Da un rango de valores compatibles con los datos y el modelo. La referencia de igualdad es 0 en una diferencia y 1 en un cociente. Incluirla deja incertidumbre sobre el sentido del efecto.")},
    {TEXT("Valor p"),TEXT("Bajo la hipótesis de partida y los supuestos de la prueba, mide cuán probable sería obtener un resultado tan extremo o más. Para juzgar la importancia clínica mirá también la magnitud y el intervalo.")},
    {TEXT("Falta de información y seguridad"),TEXT("Un resultado no registrado es desconocido. Fijate cuántas personas se siguieron, durante cuánto tiempo y cómo se buscaron daños. Un estudio corto puede pasar por alto daños infrecuentes o tardíos.")}
};
}
FString FAstraEvidencia::Titulo(const FAstraAtlas& a) {
    auto D=AstraCotejo::Buscar(a);
    return D?AstraDatos::Cadena(D,TEXT("comparacion")):FString();
}
bool FAstraEvidencia::Orden(FAstraAtlas& a,const FString& c) {
    using namespace AstraCotejo;
    if(!a.Evidencia){
        if(c!=TEXT("evidencia.abrir"))return false;
        auto F=Buscar(a);
        if(!F||a.Grabador)return true;
        auto E=MakeShared<FAstraEvidencia>();
        E->Datos=F;E->Guia=a.Taller;E->Continuar=AstraTaller::EnMarcha(a);
        if(E->Continuar)AstraTaller::Tocar(a,TEXT("tutor.pausa"));
        a.Evidencia=E;
        return true;
    }
    auto E=a.Evidencia;
    if(c==TEXT("atras")||c==TEXT("evidencia.volver")){
        a.Evidencia.Reset();
        if(E->Continuar&&E->Guia.IsValid()&&E->Guia.Pin()==a.Taller&&!AstraTaller::EnMarcha(a)&&!AstraTaller::Terminado(a))
            AstraTaller::Tocar(a,TEXT("tutor.pausa"));
        return true;
    }
    if(c==TEXT("evidencia.fuente")){
        const auto URL=E->Pagina==2?FString(TEXT("https://www.cochrane.org/authors/handbooks-and-manuals/handbook/current/chapter-06")):Cadena(E->Datos,TEXT("url"));
        if(URL.StartsWith(TEXT("https://"))){FPlatformApplicationMisc::ClipboardCopy(*URL);E->Copiado=true;}
    }
    if(c==TEXT("evidencia.extra")){
        auto URL=Cadena(E->Datos,TEXT("extra"));
        if(URL.StartsWith(TEXT("https://"))){FPlatformApplicationMisc::ClipboardCopy(*URL);E->Copiado=true;}
    }
    if(c==TEXT("evidencia.metodo")){
        FPlatformApplicationMisc::ClipboardCopy(TEXT("https://www.cochrane.org/authors/handbooks-and-manuals/handbook/current/chapter-15"));E->Copiado=true;
    }
    if(c==TEXT("evidencia.danos")){
        FPlatformApplicationMisc::ClipboardCopy(TEXT("https://www.cochrane.org/authors/handbooks-and-manuals/handbook/current/chapter-19"));E->Copiado=true;
    }
    for(int j=0;j<3;j++)if(c==FString::Printf(TEXT("evidencia.hoja%d"),j)){E->Pagina=j;E->Copiado=false;}
    return true;
}
bool FAstraEvidencia::Tecla(FAstraAtlas& a,FKey k) {
    if(!a.Evidencia){
        if(k==EKeys::I&&a.Panel==TEXT("aula.publicacion")&&!a.Vista&&!a.Proteinas)return Orden(a,TEXT("evidencia.abrir"));
        return false;
    }
    if(k==EKeys::Escape||k==EKeys::I||k==EKeys::BackSpace)return Orden(a,TEXT("atras"));
    if(k==EKeys::F)return Orden(a,TEXT("evidencia.fuente"));
    for(int j=0;j<3;j++)if(k==(j==0?EKeys::One:j==1?EKeys::Two:EKeys::Three))return Orden(a,FString::Printf(TEXT("evidencia.hoja%d"),j));
    if(k==EKeys::Left||k==EKeys::Right||k==EKeys::Tab)return Orden(a,FString::Printf(TEXT("evidencia.hoja%d"),(a.Evidencia->Pagina+(k==EKeys::Left?2:1))%3));
    return true;
}
bool FAstraEvidencia::Pulsar(FAstraAtlas& a,FVector2D v) {
    if(!a.Evidencia&&a.Panel!=TEXT("aula.publicacion"))return false;
    for(int32 i=a.Areas.Num()-1;i>=0;--i){
        const auto& S=a.Areas[i];
        if(!S.Codigo.StartsWith(TEXT("evidencia.")))continue;
        auto r=S.Caja;
        if(v.X>=r.Left&&v.X<=r.Right&&v.Y>=r.Top&&v.Y<=r.Bottom){
            const FString c=S.Codigo;
            return Orden(a,c);
        }
    }
    return a.Evidencia.IsValid();
}


void FAstraEvidencia::Dibujar(FAstraPintor& p) {
    using namespace AstraCotejo;
    auto& a=p.A;auto E=a.Evidencia;if(!E||!E->Datos)return;
    a.Areas.Reset();
    auto t=[&](const TCHAR* K){return Cadena(E->Datos,K);};
    const double w=FMath::Min(1576.,p.W-98.),x=(p.W-w)*.5,y=FMath::Max(0.,(p.H-900.)*.5);
    p.Caja(0.,0.,p.W,p.H,0x07121B);
    p.Txt(x,y+26,TEXT("ANATOMY   /   ASTRA      ·      LECTURA CLÍNICA       /       ")+t(TEXT("numero"))+TEXT("     DE     40"),11,p.Menta,true,w-226.);
    p.Txt(x,y+54,t(TEXT("comparacion")),23,p.Blanco,true,w-248.);
    p.Boton(x+w-211.,y+32,211.,43.,TEXT("Volver al gráfico    Esc"),TEXT("evidencia.volver"),false,12);
    p.Txt(x,y+103,t(TEXT("fuente"))+TEXT("     /     ")+t(TEXT("base")),13,p.Gris,false,w);
    const TCHAR* pest[]={TEXT("1     Primera lectura"),TEXT("2     Cifras del estudio"),TEXT("3     Cómo leer las siglas")};
    for(int j=0;j<3;j++){
        const double xi=x+(w+12.)*j/3.;
        p.Boton(xi,y+144.,(w+12.)/3.-12.,46.,pest[j],FString::Printf(TEXT("evidencia.hoja%d"),j),j==E->Pagina,14,p.Menta);
        if(j==E->Pagina)p.Caja(xi,y+189.,(w+12.)/3.-12.,2.,p.Menta);
    }
    const double ancho=(w-20.)*.5;
    auto leer=[&](int h,int col,double inicio,double alto,const FString& etiqueta,const FString& texto,uint32 color,double tam,int lineas){
        double xx=x+col*(ancho+20.),yy=y+inicio;
        p.Caja(xx,yy,ancho,alto,h%2==0?0x102333:0x0D1D2B);
        p.Caja(xx,yy,3.,alto,color,.8f);
        p.Txt(xx+24.,yy+16.,etiqueta,12,color,true,ancho-48.);
        p.Parrafo(xx+24.,yy+48.,ancho-48.,texto,tam,p.Blanco,lineas);
    };
    if(E->Pagina==0){
        leer(0,0,214.,262.,TEXT("01     ¿QUIÉNES PARTICIPARON?"),t(TEXT("poblacion")),p.Menta,17,6);
        leer(0,1,214.,262.,TEXT("02     ¿QUÉ RESULTADO VES?"),t(TEXT("lectura")),p.Menta,17,6);
        leer(1,0,495.,262.,TEXT("03     UNA DISTINCIÓN IMPORTANTE"),t(TEXT("distinguir")),p.Azul,17,6);
        leer(1,1,495.,262.,TEXT("04     ¿QUÉ SE SABE SOBRE LOS DAÑOS?"),t(TEXT("seguridad")),p.Oro,17,6);
        p.Txt(x,y+785.,TEXT("Un resultado de grupo no predice la respuesta individual. Las observaciones de seguridad se limitan a lo informado en la fuente."),13,p.Gris,false,w);
    }else if(E->Pagina==1){
        leer(0,0,214.,176.,TEXT("DISEÑO"),t(TEXT("diseno")),p.Menta,15,4);
        leer(0,1,214.,176.,TEXT("QUÉ SE MIDIÓ"),t(TEXT("medicion")),p.Menta,15,4);
        leer(1,0,401.,176.,TEXT("VALORES"),t(TEXT("valores")),p.Azul,15,4);
        leer(1,1,401.,176.,TEXT("DIFERENCIA"),t(TEXT("diferencia")),p.Azul,15,4);
        leer(2,0,588.,176.,TEXT("PRUEBA E INCERTIDUMBRE"),t(TEXT("prueba")),p.Oro,15,4);
        leer(2,1,588.,176.,TEXT("QUÉ SE PUEDE CONCLUIR"),t(TEXT("conclusion")),p.Oro,15,4);
        p.Txt(x,y+785.,TEXT("Buscá el dato en la fuente     /     ")+t(TEXT("seccion")),13,p.Gris,false,w);
    }else{
        for(int j=0;j<8;j++){
            const auto& d=Breve[j];double xx=x+(j%2)*(ancho+20.),yy=y+212.+(j/2)*151.;
            p.Caja(xx,yy,ancho,141.,0x102333);
            p.Txt(xx+20.,yy+12.,d.Clave,13,j==7?p.Oro:p.Menta,true,ancho-40.);
            p.Parrafo(xx+20.,yy+42.,ancho-40.,d.Texto,13,p.Blanco,4);
        }
    }
    p.Caja(x,y+821.,w,1.,p.Linea);
    p.Boton(x,y+837.,276.,40.,E->Pagina==2?TEXT("Cochrane   ·   Medidas de efecto    F"):TEXT("Copiar enlace del estudio    F"),TEXT("evidencia.fuente"),false,12,p.Menta);
    if(E->Pagina==2){
        p.Boton(x+288.,y+837.,262.,40.,TEXT("Cochrane   ·   Interpretación"),TEXT("evidencia.metodo"),false,12);
        p.Boton(x+562.,y+837.,232.,40.,TEXT("Cochrane   ·   Daños"),TEXT("evidencia.danos"),false,12);
    }else{
        p.Boton(x+288.,y+837.,239.,40.,t(TEXT("extra")).StartsWith(TEXT("https://doi.org/"))?TEXT("Copiar DOI del estudio"):TEXT("Copiar fuente adicional"),TEXT("evidencia.extra"),false,12);
        p.Txt(x+552.,y+847.,TEXT("Volvé con la tecla I"),12,p.Gris,false,w-992.);
    }
    p.Txt(x+w-426.,y+847.,E->Copiado?TEXT("Enlace copiado"):TEXT("Usá las flechas para cambiar de página"),12,E->Copiado?p.Menta:p.Gris,false,426.,2);
}