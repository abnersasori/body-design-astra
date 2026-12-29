#include "AstraLectorClinico.h"
#include "AstraCorteAbdomen.h"
#include "AstraPantalla.h"
#include "AstraVolumen.h"
#include "ImageUtils.h"

// Comparación didáctica de datos publicados. Los identificadores de las
// fuentes están compilados en el lector. No se abre ningún sitio externo.
// Ver LectorClinico/LEEME.md para reproducción, atribución y cálculos.
namespace AstraClinicaEstudio {
constexpr uint32 Fondo=0x07131F,Hoja=0x0C1E2D,Tinta=0xF0F7FC,Suave=0xB2C8D6,
    Regla=0x2A4759,Acento=0x79E4CD,Azul=0x9BCEFF,Dorado=0xFFD08C,
    Rojo=0xFFA398,Alta=0x163145,Tiza=0xD1E1ED;
struct FCita { const TCHAR *Titulo,*Id,*Detalle; };
struct FHoja { const TCHAR *Familia,*Titulo,*Fuente; int32 Opciones,Referencias[3]; };
constexpr FCita Citas[]={
    {TEXT("Infarto tipo 1 en Olmsted, Minnesota"),TEXT("10.1161/CIRCULATIONAHA.119.043100"),TEXT("Circulation. Figura 2 y resultados de la cohorte comunitaria. Incidencia anual ajustada por edad entre 2003 y 2012.")},
    {TEXT("Trombosis venosa mesentérica en Malmö, Suecia"),TEXT("PMC6182753"),TEXT("Resultados de la cohorte de 2000 a 2015. El cálculo de incidencia usa la población local de Malmö y su tiempo de seguimiento.")},
    {TEXT("Dhawan y cols.   /   Frontiers in Cardiovascular Medicine, 2022"),TEXT("10.3389/fcvm.2022.834676"),TEXT("Caso clínico, ECG, texto y figura 2. Se usan recortes de la figura con sus flechas y rótulos originales. Licencia CC BY 4.0.")},
    {TEXT("American Heart Association   /   Signos de alarma"),TEXT("heart.org/en/health-topics/heart-attack/warning-signs-of-a-heart-attack"),TEXT("Síntomas, variabilidad y atención de urgencia. Los hallazgos de un caso individual no forman una lista de requisitos diagnósticos.")},
    {TEXT("Lowry y cols.   /   European Heart Journal, 2023"),TEXT("10.1093/eurheartj/ehad376"),TEXT("Métodos y tabla 2. Fila del percentil 99 por sexo en la primera muestra. Los casos de referencia son verdaderos positivos más falsos negativos.")},
    {TEXT("Quinta definición universal del infarto   /   ESC, ACC, AHA y WHF, 2026"),TEXT("10.1093/eurheartj/ehag101"),TEXT("Apartado 7.2.1, cuadro 3 y figura 2. Para el cambio de troponina, apartado 14.1.5 y figura 10. Se distingue lesión, isquemia y mecanismo.")},
    {TEXT("Cuarta definición universal del infarto   /   2018"),TEXT("10.1093/eurheartj/ehy462"),TEXT("El apartado de infarto tipo 1 vincula la aterotrombosis con la rotura o erosión de la placa. Otros estudios de esta guía usaron clasificaciones anteriores.")},
    {TEXT("NHLBI   /   Pruebas cardíacas"),TEXT("nhlbi.nih.gov/es/salud/estudios-cardiacos"),TEXT("Angiografía coronaria. El contraste dibuja el espacio por donde pasa la sangre. Se adquieren proyecciones con rayos X.")},
    {TEXT("Imagen intracoronaria   /   Revisión de 2022"),TEXT("PMC9324054"),TEXT("Principios de la tomografía de coherencia óptica y comparación con la ecografía intravascular. La OCT utiliza luz infrarroja cercana.")},
    {TEXT("Erosión de placa en OCT   /   JACC, 2021"),TEXT("10.1016/j.jacc.2021.07.030"),TEXT("La resolución de la OCT convencional impide ver la monocapa endotelial. El diagnóstico de erosión por imagen es una inferencia.")},
    {TEXT("Resonancia magnética cardíaca   /   Principios físicos"),TEXT("10.1002/cce2.53"),TEXT("Realce tardío. El contraste se distribuye y se elimina de forma distinta en el miocardio sano y en el tejido lesionado.")},
    {TEXT("Aspirina y ciclooxigenasa de las plaquetas"),TEXT("PMID 3933848"),TEXT("Farmacología de la inhibición plaquetaria. Acetilación de la enzima y disminución de la síntesis de tromboxano A2.")},
    {TEXT("Variación del tromboxano B2 sérico en enfermedad coronaria"),TEXT("PMID 16890573"),TEXT("Métodos y resultados. Se estudió a 30 pacientes y a 10 controles sanos, todos expuestos a aspirina. Se muestra la mediana del primer grupo.")},
    {TEXT("ISIS-2 Collaborative Group   /   The Lancet, 1988"),TEXT("10.1016/S0140-6736(88)92833-4"),TEXT("Resumen y resultados de aspirina frente a su placebo, página 354. Mortalidad vascular a cinco semanas. El intervalo publicado corresponde a la reducción de las odds.")},
    {TEXT("Poort y cols.   /   Blood, 1996"),TEXT("PMID 8916933"),TEXT("Estudio de casos y controles de población general. Asociación de la variante de F2 con trombosis venosa y concentración de protrombina.")},
    {TEXT("GeneReviews   /   Trombofilia por protrombina"),TEXT("NBK1148"),TEXT("Características clínicas, frecuencia en la población y genética molecular. Mecanismo de la variante 20210G>A en la región no traducida del gen F2.")},
    {TEXT("Ahmad y cols.   /   Cureus, 2026"),TEXT("10.7759/cureus.106724"),TEXT("Tablas 1 a 4 y figuras 1 y 2. Un caso de trombosis de las venas mesentérica superior y esplénica. La historia pertenece a una persona distinta del caso coronario.")},
    {TEXT("Reología de la sangre   /   Frontiers in Physiology, 2019"),TEXT("PMC6842957"),TEXT("Apartado sobre viscosidad. Ejemplo de la misma sangre a dos tasas de cizallamiento. Es una ilustración de física y no un intervalo de laboratorio.")},
    {TEXT("DailyMed   /   Apixabán, información oficial"),TEXT("DailyMed   /   ELIQUIS   /   12.1 y 14.3"),TEXT("Mecanismo de inhibición directa del factor Xa y diseño de AMPLIFY-EXT. Los datos de sangrado proceden de la tabla 8.")},
    {TEXT("Agnelli y cols.   /   AMPLIFY-EXT, NEJM, 2013"),TEXT("10.1056/NEJMoa1207541"),TEXT("NCT00633893. Tabla 2 y resultados de eficacia. El análisis primario publicado contó las pérdidas de seguimiento como eventos.")},
    {TEXT("Ficha técnica de apixabán   /   Estudio AMPLIFY-EXT"),TEXT("medicines.org.uk/emc/product/101543/smpc"),TEXT("Apartado 5.1, tabla 13. Recuentos y riesgos relativos de sangrado frente a placebo, con intervalos de confianza del 95 %.")},
    {TEXT("Presión en las coronarias y medición de iFR"),TEXT("PMC9241117"),TEXT("El índice iFR compara dos presiones en reposo durante una parte de la diástole. Se mide aparte de la apariencia angiográfica.")},
    {TEXT("NHLBI   /   Infarto y diagnóstico"),TEXT("nhlbi.nih.gov/es/salud/ataque-cardiaco/diagnostico"),TEXT("La troponina cardíaca es una proteína. Su concentración en sangre puede aumentar cuando se lesiona el músculo del corazón.")},
    {TEXT("Coagulación y formación de fibrina"),TEXT("NBK13422"),TEXT("La trombina procede de la protrombina y convierte fibrinógeno en fibrina. La coagulación y la resistencia física al flujo son fenómenos distintos.")},
    {TEXT("Farmacología del tromboxano   /   Revisión"),TEXT("PMC3990310"),TEXT("La señal de tromboxano A2 tiene vida corta. La generación de tromboxano B2 permite estudiar esta vía de activación de las plaquetas.")},
    {TEXT("American Heart Association   /   Aspirina y riesgo de hemorragia"),TEXT("heart.org   /   Aspirin and Dual Antiplatelet Therapy"),TEXT("Contexto sobre el riesgo de sangrado y la necesidad de valorar de forma individual los beneficios y los riesgos de cualquier tratamiento.")},
    {TEXT("Registro de AMPLIFY-EXT   /   Resultados originales"),TEXT("ClinicalTrials.gov   /   NCT00633893"),TEXT("Tablas de recurrencia a doce meses, con y sin imputación, y tablas de sangrado en participantes que recibieron al menos una dosis.")}
};
constexpr FHoja Hojas[]={
    {TEXT("Población"),TEXT("¿Qué cuenta una tasa de incidencia?"),TEXT("Olmsted, Circulation, 2020   /   Malmö, PMC6182753   ·   Incidencia en dos poblaciones distintas"),2,{0,1,-1}},
    {TEXT("Coronaria   /   Caso clínico"),TEXT("¿Qué dato localiza el problema en el corazón?"),TEXT("Dhawan y cols., 2022, caso y figura 1   ·   Signos de alarma, American Heart Association"),3,{2,3,-1}},
    {TEXT("Coronaria   /   Laboratorio"),TEXT("¿Por qué importa cuándo se midió la troponina?"),TEXT("Lowry y cols., 2023, tabla 2   ·   Quinta definición universal, 2026, apartado 14.1.5"),3,{4,5,22}},
    {TEXT("Coronaria   /   Criterios clínicos"),TEXT("¿Cuándo se considera un infarto primario?"),TEXT("ESC, ACC, AHA y WHF   ·   Definiciones universales de 2018 y 2026   ·   Cuadro 3 de 2026"),3,{5,6,-1}},
    {TEXT("Angiografía   /   Caso coronario"),TEXT("¿Dónde se estrecha la arteria?"),TEXT("Dhawan y cols., 2022   ·   Figura 2 A y D, recortes   ·   CC BY 4.0   ·   DOI 10.3389/fcvm.2022.834676"),2,{2,7,21}},
    {TEXT("Tomografía de coherencia óptica   /   Caso coronario"),TEXT("¿Qué hay entre la sangre y la placa?"),TEXT("Dhawan y cols., 2022   ·   Figura 2 B y E, recortes   ·   CC BY 4.0   ·   DOI 10.3389/fcvm.2022.834676"),2,{2,8,9}},
    {TEXT("Resonancia magnética   /   Caso coronario"),TEXT("¿Qué ocurrió en el músculo que recibía esa sangre?"),TEXT("Dhawan y cols., 2022   ·   Figura 2 C y F, recortes   ·   CC BY 4.0   ·   DOI 10.3389/fcvm.2022.834676"),2,{2,10,-1}},
    {TEXT("Plaquetas   /   Aspirina"),TEXT("¿Cómo se puede medir el efecto sobre las plaquetas?"),TEXT("Farmacología de la COX, PMID 3933848   ·   Variación del tromboxano B2, PMID 16890573"),3,{11,12,24}},
    {TEXT("Ensayo aleatorizado   /   ISIS-2"),TEXT("¿Qué desenlace se comparó en ISIS-2?"),TEXT("ISIS-2 Collaborative Group   ·   The Lancet, 1988   ·   Mortalidad vascular a cinco semanas"),2,{13,-1,-1}},
    {TEXT("Cómo leer un ensayo   /   ISIS-2"),TEXT("¿Por qué aparecen tres cifras para un mismo resultado?"),TEXT("ISIS-2, 1988, resultados de aspirina   ·   Cálculos a partir de las fracciones originales"),3,{13,25,-1}},
    {TEXT("Venas   /   Genética"),TEXT("¿Qué cambia con la variante 20210G>A de F2?"),TEXT("Poort y cols., Blood, 1996   ·   GeneReviews, trombofilia por protrombina, NBK1148"),2,{14,15,23}},
    {TEXT("Venas   /   Hemograma y física"),TEXT("¿El hemograma mide la viscosidad de la sangre?"),TEXT("Ahmad y cols., 2026, tabla 1   ·   Frontiers in Physiology, 2019, PMC6842957"),2,{16,17,-1}},
    {TEXT("Venas   /   Caso clínico"),TEXT("¿Qué documentó el seguimiento de los dos trombos?"),TEXT("Ahmad y cols., 2026, tablas 1 a 4 y figuras 1 y 2   ·   DailyMed, apixabán, apartado 12.1"),4,{16,18,-1}},
    {TEXT("Prevención extendida   /   AMPLIFY-EXT"),TEXT("¿Quiénes participaron y cómo se contaron los eventos?"),TEXT("Agnelli y cols., 2013, AMPLIFY-EXT   ·   Tabla 2 y resultados de eficacia   ·   NCT00633893"),2,{19,18,26}},
    {TEXT("Prevención extendida   /   AMPLIFY-EXT"),TEXT("¿Qué cambia si se modifica la causa de muerte incluida?"),TEXT("AMPLIFY-EXT   ·   Agnelli y cols., 2013 y tablas del registro NCT00633893 a doce meses"),3,{19,26,-1}},
    {TEXT("Seguridad   /   AMPLIFY-EXT"),TEXT("¿Qué permiten concluir los pocos sangrados observados?"),TEXT("AMPLIFY-EXT   ·   DailyMed, tabla 8   ·   Ficha técnica de apixabán, apartado 5.1, tabla 13"),2,{19,20,26}}
};
static_assert(sizeof(Hojas)/sizeof(FHoja)==FAstraLectorClinico::Cantidad);
static FString Dec(double n,int32 cifras=1) {
    return FString::Printf(TEXT("%.*f"),cifras,n).Replace(TEXT("."),TEXT(","));
}
static FString Ind(int32 n) {return FString::Printf(TEXT("%02d"),n+1);}
static FString Op(int32 n) {return FString::Printf(TEXT("op.%d"),n);}
static FString Paso(int32 n) {return FString::Printf(TEXT("paso.%d"),n);}
static FString Cuenta(int32 ev,int32 num) {return FString::Printf(TEXT("%d / %d"),ev,num);}
static FString Porc(int32 ev,int32 num) {return Dec(100.*ev/num)+TEXT(" %");}
struct FPagina {
    FAstraPintor& P;
    double X,Y,U;
    double Xp(double x)const{return X+x*U;}
    double Yp(double y)const{return Y+y*U;}
    void Caja(double x,double y,double w,double h,uint32 col)const{
        P.Caja(Xp(x),Yp(y),U*w,U*h,col);
    }
    void Texto(double x,double y,double w,const FString& s,double t=13.,uint32 col=Tinta,bool b=false,int32 al=0)const{
        P.Txt(Xp(x),Yp(y),s,U*t,col,b,U*w,al);
    }
    void Par(double x,double y,double w,const FString& s,double t=14.,uint32 col=Tiza,int32 lineas=4)const{
        P.Parrafo(Xp(x),Yp(y),U*w,s,U*t,col,lineas);
    }
    void Accion(double x,double y,double w,double h,const FString& k)const{
        P.Hit(Xp(x),Yp(y),w*U,h*U,TEXT("ver.cli.")+k);
    }
    void Boton(double x,double y,double w,double h,const FString& s,const FString& k,bool a=false,double t=12.)const{
        P.Boton(Xp(x),Yp(y),w*U,h*U,s,TEXT("ver.cli.")+k,a,t*U,0);
    }
    // Tres niveles, con espacio para cuatro renglones a 14 pt en cada bloque.
    void Notas(const TCHAR* a,const TCHAR* pa,const TCHAR* b,const TCHAR* pb,const TCHAR* c,const TCHAR* pc)const{
        const TCHAR* t[]={a,b,c};
        const TCHAR* d[]={pa,pb,pc};
        const uint32 co[]={Acento,Azul,Dorado};
        Caja(949,88,477,482,Hoja);
        for(int32 j=0;j<3;++j){
            const double y=104.+157.*j;
            if(j)Caja(971,y-11,434,1,Regla);
            Caja(972,y+4,4,15,co[j]);
            Texto(986,y,418,t[j],13.,co[j],true);
            Par(972,y+31,432,d[j]);
        }
    }
    void Titulo(const TCHAR* t,const TCHAR* r=TEXT(""))const{
        Texto(35,104,587,t,15.,Tinta,true);
        Texto(628,107,282,r,11.7,Azul,true,2);
        Caja(35,144,876,1,Regla);
    }
    void Guiar(const TCHAR* t)const{
        Caja(35,517,876,1,Regla);
        Texto(35,531,876,t,12.6,Suave);
    }
    void Dual(int32 cual,const TCHAR* a,const TCHAR* b)const{
        Boton(35,500,430,48,a,Op(0),cual==0,13.);
        Boton(477,500,434,48,b,Op(1),cual==1,13.);
    }
    void Banda(int32 fila,int32 sel,double y,double h)const{
        Caja(35,y,876,h,fila==sel?Alta:Hoja);
        Caja(35,y,4,h,fila==sel?Acento:Regla);
        Accion(35,y,876,h,Op(fila));
    }
    void Serie(int32 sel,int32 i,const TCHAR* titulo,const TCHAR* dato,const TCHAR* aclaracion)const{
        const double y=165.+115.*i;
        Banda(i,sel,y,101);
        Texto(54,y+14,270,titulo,13.,i==sel?Acento:Suave,true);
        Texto(54,y+49,270,dato,16.5,Tinta,true);
        Par(345,y+16,541,aclaracion,13.,Tiza,3);
    }
};
// Reloj local del plano 1094..1109. Las referencias, unidades, grupos y
// denominadores proceden de las mismas tablas que la vista manual. Cada
// clave corresponde a una frase. No se acumula tiempo entre fotogramas.
struct FMarcoDato { double X,Y,W,H; };
static constexpr FMarcoDato Zona(double x,double y,double w,double h){return {x,y,w,h};}
static constexpr FMarcoDato Sola(){return {0.,0.,0.,0.};}
static constexpr FMarcoDato Tit(){return {25.,97.,605.,42.};}
static constexpr FMarcoDato Fila(int32 i){return {43.,168.+115.*i,856.,95.};}
static constexpr FMarcoDato Dato(int32 i){return {45.,209.+115.*i,270.,46.};}
static constexpr FMarcoDato Exp(int32 i){return {336.,171.+115.*i,566.,87.};}
static constexpr FMarcoDato Nota(int32 i){return {960.,98.+157.*i,454.,142.};}
static constexpr FMarcoDato PieFoto(int32 i){return {34.+446.*i,91.,430.,35.};}
enum class EGesto:uint8 { Simple, Dos, Recorrer, Trazo, Tres };
struct FClaveVoz {
    int32 Opcion;
    const TCHAR *Contexto,*Valor;
    FMarcoDato A,B;
    EGesto Gesto;
};
constexpr int32 TotalFrases[16]={11,11,11,13,10,10,12,11,11,11,13,10,10,10,11,11};
constexpr FClaveVoz PuntosVoz[16][13]={
    { // 94  /  clinica_0
        {0,TEXT("Casos nuevos"),TEXT("Población y periodo"),Tit(),Sola(),EGesto::Simple},
        {0,TEXT("Olmsted, Estados Unidos"),TEXT("Infarto tipo 1"),Zona(48,171,565,40),Sola(),EGesto::Simple},
        {0,TEXT("Para comparar los años"),TEXT("Ajuste por edad"),Zona(709,171,191,41),Sola(),EGesto::Simple},
        {0,TEXT("2003  ·  por 100 000"),TEXT("202 casos"),Zona(50,217,558,39),Zona(146,237,374,0),EGesto::Trazo},
        {0,TEXT("2012  ·  por 100 000"),TEXT("84 casos"),Zona(50,263,558,39),Zona(146,282,155.52475,0),EGesto::Trazo},
        {1,TEXT("Malmö, Suecia"),TEXT("Trombosis mesentérica"),Zona(48,351,535,41),Sola(),EGesto::Simple},
        {1,TEXT("Por 100 000 personas-año"),TEXT("1,3 casos"),Zona(48,396,508,52),Sola(),EGesto::Simple},
        {1,TEXT("Tiempo observado"),TEXT("Personas-año"),Zona(179,440,690,35),Sola(),EGesto::Simple},
        {1,TEXT("10 personas durante 1 año"),TEXT("10 personas-año"),Nota(0),Sola(),EGesto::Simple},
        {1,TEXT("Límite de comparación"),TEXT("Cambian los criterios"),Nota(2),Sola(),EGesto::Simple},
        {0,TEXT("Comparación en Olmsted"),TEXT("De 202 a 84 por 100 000"),Zona(50,218,558,38),Zona(50,263,558,38),EGesto::Dos}
    },
    { // 95  /  clinica_1
        {0,TEXT("Caso publicado"),TEXT("Ingreso en urgencias"),Tit(),Sola(),EGesto::Simple},
        {0,TEXT("Detrás del esternón"),TEXT("Dolor y sudoración"),Exp(0),Sola(),EGesto::Simple},
        {0,TEXT("Duración de los síntomas"),TEXT("5 horas de dolor"),Dato(0),Sola(),EGesto::Simple},
        {0,TEXT("Posible urgencia cardíaca"),TEXT("Atención inmediata"),Nota(2),Sola(),EGesto::Simple},
        {1,TEXT("Al aire ambiente"),TEXT("Saturación del 98 %"),Dato(1),Sola(),EGesto::Simple},
        {1,TEXT("Aporte al músculo"),TEXT("¿Cuánta sangre llega?"),Exp(1),Sola(),EGesto::Simple},
        {1,TEXT("Una región del corazón"),TEXT("Riego insuficiente"),Nota(0),Sola(),EGesto::Simple},
        {2,TEXT("Tercera fila"),TEXT("Electrocardiograma"),Fila(2),Sola(),EGesto::Simple},
        {2,TEXT("Derivaciones de V1 a V4"),TEXT("ST elevado > 2 mm"),Exp(2),Dato(2),EGesto::Recorrer},
        {2,TEXT("Segmento ST"),TEXT("Del fin del QRS a la onda T"),Dato(2),Sola(),EGesto::Simple},
        {2,TEXT("Orientación del ECG"),TEXT("Cara anterior"),Nota(0),Sola(),EGesto::Simple}
    },
    { // 96  /  clinica_2
        {0,TEXT("Primera muestra"),TEXT("¿Supera el umbral?"),Tit(),Sola(),EGesto::Simple},
        {0,TEXT("En la sangre"),TEXT("La troponina puede tardar"),Nota(1),Sola(),EGesto::Simple},
        {0,TEXT("Otras personas"),TEXT("41 103 participantes"),Zona(644,98,274,40),Sola(),EGesto::Simple},
        {0,TEXT("Criterio del estudio"),TEXT("Se excluyó el ST elevado"),Nota(2),Sola(),EGesto::Simple},
        {0,TEXT("Primera fila"),TEXT("Leé de izquierda a derecha"),Zona(38,259,865,50),Sola(),EGesto::Simple},
        {0,TEXT("Desde los síntomas"),TEXT("Hasta 3 horas"),Zona(43,262,149,44),Sola(),EGesto::Simple},
        {0,TEXT("Casos confirmados"),TEXT("1 439 infartos"),Zona(222,262,174,44),Sola(),EGesto::Simple},
        {0,TEXT("De 1 439 casos, 1 028 detectados"),TEXT("411 por debajo del umbral"),Zona(222,262,175,44),Zona(27,445,748,40),EGesto::Recorrer},
        {0,TEXT("Sensibilidad"),TEXT("1 028 / 1 439 = 71,4 %"),Zona(431,262,281,44),Zona(441,285,116,0),EGesto::Trazo},
        {1,TEXT("Muestras más tardías"),TEXT("Personas distintas"),Zona(39,319,863,50),Zona(39,379,863,50),EGesto::Recorrer},
        {0,TEXT("Mismo paciente"),TEXT("Subida o bajada"),Nota(1),Sola(),EGesto::Simple}
    },
    { // 97  /  clinica_3
        {0,TEXT("Tres preguntas"),TEXT("Lesión, riego y mecanismo"),Zona(44,169,249,323),Sola(),EGesto::Simple},
        {0,TEXT("Primera pregunta"),TEXT("¿Hay lesión aguda?"),Dato(0),Sola(),EGesto::Simple},
        {0,TEXT("Muestras sucesivas"),TEXT("Cambio de troponina"),Exp(0),Sola(),EGesto::Simple},
        {0,TEXT("Al menos un valor"),TEXT("Por encima del percentil 99"),Exp(0),Sola(),EGesto::Simple},
        {0,TEXT("Grupo de referencia"),TEXT("Percentil 99"),Nota(0),Sola(),EGesto::Simple},
        {1,TEXT("Segunda pregunta"),TEXT("¿Faltó riego?"),Fila(1),Sola(),EGesto::Simple},
        {1,TEXT("Síntomas o cambios eléctricos"),TEXT("Isquemia espontánea"),Exp(1),Sola(),EGesto::Simple},
        {1,TEXT("Lesión aguda e isquemia"),TEXT("Infarto primario probable"),Dato(1),Sola(),EGesto::Simple},
        {2,TEXT("Tercera pregunta"),TEXT("¿Qué mecanismo intervino?"),Fila(2),Sola(),EGesto::Simple},
        {2,TEXT("Imagen de apoyo"),TEXT("Coronaria o músculo"),Exp(2),Sola(),EGesto::Simple},
        {2,TEXT("Distribución de la lesión"),TEXT("Territorio arterial"),Nota(0),Sola(),EGesto::Simple},
        {2,TEXT("Definición de 2018"),TEXT("Tipo 1 y aterotrombosis"),Nota(1),Sola(),EGesto::Simple},
        {2,TEXT("Definición de 2026"),TEXT("Categoría más amplia"),Nota(1),Sola(),EGesto::Simple}
    },
    { // 98  /  clinica_4
        {0,TEXT("Misma paciente"),TEXT("Angiografía"),PieFoto(0),Sola(),EGesto::Simple},
        {0,TEXT("Rayos X"),TEXT("Contraste dentro del vaso"),Nota(0),Sola(),EGesto::Simple},
        {0,TEXT("Columna de contraste"),TEXT("Trayecto oscuro"),Sola(),Sola(),EGesto::Simple},
        {1,TEXT("Imagen A  ·  ingreso"),TEXT("Buscá la flecha blanca"),Sola(),Sola(),EGesto::Simple},
        {1,TEXT("Descendente anterior"),TEXT("Tramo estrecho"),Sola(),Sola(),EGesto::Simple},
        {0,TEXT("En el momento de la imagen"),TEXT("Paso parcial de sangre"),Nota(1),Sola(),EGesto::Simple},
        {0,TEXT("El flujo distal era lento"),TEXT("Estrechez del 80 %"),PieFoto(0),Nota(1),EGesto::Recorrer},
        {0,TEXT("Porcentaje de estrechez"),TEXT("80 %"),PieFoto(0),Sola(),EGesto::Simple},
        {0,TEXT("Límite de la imagen"),TEXT("¿Cuánto flujo se perdió?"),Nota(2),Sola(),EGesto::Simple},
        {0,TEXT("Imagen D  ·  dos meses"),TEXT("Lesión no obstructiva"),PieFoto(1),Sola(),EGesto::Simple}
    },
    { // 99  /  clinica_5
        {0,TEXT("Sección de la arteria"),TEXT("De la luz a la pared"),PieFoto(0),Sola(),EGesto::Simple},
        {0,TEXT("Coherencia óptica"),TEXT("OCT"),Nota(0),Sola(),EGesto::Simple},
        {0,TEXT("Desde dentro del vaso"),TEXT("Luz infrarroja"),Nota(0),Sola(),EGesto::Simple},
        {0,TEXT("Imagen B  ·  ingreso"),TEXT("Cavidad y pared"),Sola(),Sola(),EGesto::Simple},
        {1,TEXT("Flecha superior"),TEXT("Saliente hacia la luz"),Sola(),Sola(),EGesto::Simple},
        {1,TEXT("Interpretación de los autores"),TEXT("Trombo residual"),PieFoto(0),Sola(),EGesto::Simple},
        {0,TEXT("En otra toma del estudio"),TEXT("Sin rotura visible"),Nota(1),Sola(),EGesto::Simple},
        {0,TEXT("Interpretación de los autores"),TEXT("Erosión de placa"),Nota(1),Sola(),EGesto::Simple},
        {0,TEXT("Límite de la OCT"),TEXT("El endotelio no se distingue"),Nota(2),Sola(),EGesto::Simple},
        {0,TEXT("Imagen E  ·  dos meses"),TEXT("Sin trombo visible"),PieFoto(1),Sola(),EGesto::Simple}
    },
    { // 100  /  clinica_6
        {0,TEXT("Territorio de la arteria"),TEXT("Músculo cardíaco"),PieFoto(0),Sola(),EGesto::Simple},
        {0,TEXT("Resonancia con contraste"),TEXT("Día 3 y semana 6"),PieFoto(0),PieFoto(1),EGesto::Dos},
        {1,TEXT("Imagen C  ·  día 3"),TEXT("Pared del ventrículo"),Sola(),Sola(),EGesto::Simple},
        {0,TEXT("Contraste"),TEXT("Gadolinio"),Nota(0),Sola(),EGesto::Simple},
        {0,TEXT("Señal de la imagen"),TEXT("Región brillante"),Sola(),Sola(),EGesto::Simple},
        {0,TEXT("Después del contraste"),TEXT("Realce tardío"),Nota(0),Sola(),EGesto::Simple},
        {0,TEXT("Imagen C  ·  día 3"),TEXT("Todo el espesor"),Sola(),Sola(),EGesto::Simple},
        {1,TEXT("Imagen F  ·  semana 6"),TEXT("Parte del espesor"),PieFoto(1),Sola(),EGesto::Simple},
        {1,TEXT("Medición funcional"),TEXT("Fracción de eyección"),PieFoto(0),PieFoto(1),EGesto::Dos},
        {1,TEXT("Volumen expulsado"),TEXT("Fracción del llenado"),Nota(2),Sola(),EGesto::Simple},
        {1,TEXT("Fracción de eyección"),TEXT("Del 50 % al 58 %"),PieFoto(0),PieFoto(1),EGesto::Recorrer},
        {1,TEXT("Función de bombeo"),TEXT("Ventrículo izquierdo"),Nota(2),Sola(),EGesto::Simple}
    },
    { // 101  /  clinica_7
        {0,TEXT("Pared dañada"),TEXT("Plaquetas"),Nota(0),Sola(),EGesto::Simple},
        {0,TEXT("Activación de las plaquetas"),TEXT("De la enzima al indicador"),Zona(44,169,274,323),Sola(),EGesto::Simple},
        {0,TEXT("Primera fila  ·  COX-1"),TEXT("Se añade un grupo acetilo"),Dato(0),Exp(0),EGesto::Recorrer},
        {0,TEXT("Esa molécula de COX-1"),TEXT("Inhibición irreversible"),Exp(0),Sola(),EGesto::Simple},
        {1,TEXT("Segunda fila"),TEXT("Menos tromboxano A2"),Dato(1),Sola(),EGesto::Simple},
        {2,TEXT("Mayor estabilidad"),TEXT("De A2 a B2"),Dato(1),Dato(2),EGesto::Recorrer},
        {2,TEXT("Tercera fila"),TEXT("B2 en suero"),Fila(2),Sola(),EGesto::Simple},
        {2,TEXT("Medición del tromboxano B2"),TEXT("30 pacientes coronarios"),Nota(1),Sola(),EGesto::Simple},
        {2,TEXT("Mediana del B2 sérico"),TEXT("3,1 ng/mL"),Nota(1),Sola(),EGesto::Simple},
        {2,TEXT("Mediciones ordenadas"),TEXT("Mediana de 3,1 ng/mL"),Nota(1),Sola(),EGesto::Simple},
        {2,TEXT("Desenlace clínico"),TEXT("¿Cambió la mortalidad?"),Nota(2),Sola(),EGesto::Simple}
    },
    { // 102  /  clinica_8
        {0,TEXT("ISIS-2  ·  cinco semanas"),TEXT("Muertes vasculares"),Tit(),Sola(),EGesto::Simple},
        {0,TEXT("Sospecha de infarto"),TEXT("17 187 participantes"),Zona(665,97,252,42),Zona(26,155,306,38),EGesto::Dos},
        {0,TEXT("Primera asignación al azar"),TEXT("Aspirina o placebo"),Zona(25,204,253,39),Zona(25,303,253,39),EGesto::Dos},
        {0,TEXT("Segunda asignación al azar"),TEXT("Estreptoquinasa o control"),Nota(0),Sola(),EGesto::Simple},
        {0,TEXT("Agrupación por comprimido"),TEXT("Aspirina frente a placebo"),Zona(25,204,253,39),Zona(25,303,253,39),EGesto::Dos},
        {0,TEXT("En ambos grupos"),TEXT("Con y sin estreptoquinasa"),Nota(1),Sola(),EGesto::Simple},
        {0,TEXT("En cada grupo"),TEXT("Muertes sobre el total"),Zona(365,204,166,39),Zona(365,303,166,39),EGesto::Recorrer},
        {0,TEXT("Aspirina"),TEXT("804 de 8 587"),Zona(365,204,166,39),Zona(35,259,543.0546,0),EGesto::Trazo},
        {0,TEXT("Placebo"),TEXT("1 016 de 8 600"),Zona(365,303,166,39),Zona(35,358,685.2093,0),EGesto::Trazo},
        {0,TEXT("Escala compartida"),TEXT("Del 0 % al 15 %"),Zona(26,377,891,44),Sola(),EGesto::Simple},
        {0,TEXT("Aspirina y placebo"),TEXT("9,4 % y 11,8 %"),Zona(769,197,145,44),Zona(769,296,145,44),EGesto::Recorrer}
    },
    { // 103  /  clinica_9
        {0,TEXT("Mismos datos"),TEXT("Tres medidas del efecto"),Zona(45,208,216,227),Sola(),EGesto::Simple},
        {0,TEXT("Diferencia absoluta"),TEXT("Se restan los riesgos"),Zona(270,211,366,57),Sola(),EGesto::Simple},
        {0,TEXT("Riesgo con placebo menos aspirina"),TEXT("2,45 puntos porcentuales"),Zona(694,211,205,57),Sola(),EGesto::Simple},
        {0,TEXT("Por cada 1 000 participantes"),TEXT("Unas 25 muertes menos"),Nota(0),Sola(),EGesto::Simple},
        {1,TEXT("Riesgo relativo"),TEXT("Se dividen los riesgos"),Zona(270,293,366,57),Sola(),EGesto::Simple},
        {1,TEXT("Fracción del riesgo con placebo"),TEXT("0,793"),Zona(694,293,205,57),Sola(),EGesto::Simple},
        {2,TEXT("Razón de odds"),TEXT("Cambia el denominador"),Zona(45,375,216,57),Sola(),EGesto::Simple},
        {2,TEXT("Dentro de cada grupo"),TEXT("Con evento y sin evento"),Zona(270,375,366,57),Sola(),EGesto::Simple},
        {2,TEXT("Razón entre ambos cocientes"),TEXT("0,771"),Zona(694,375,205,57),Sola(),EGesto::Simple},
        {2,TEXT("Reducción de las odds"),TEXT("23 %"),Zona(27,455,852,43),Sola(),EGesto::Simple},
        {2,TEXT("Para valorar el efecto"),TEXT("Riesgo de sangrado"),Nota(2),Sola(),EGesto::Simple}
    },
    { // 104  /  clinica_10
        {1,TEXT("Venas abdominales"),TEXT("Variante de F2"),Zona(42,221,245,70),Sola(),EGesto::Simple},
        {1,TEXT("Gen F2"),TEXT("Protrombina"),Tit(),Sola(),EGesto::Simple},
        {1,TEXT("Posición 20210"),TEXT("Cambio de G por A"),Zona(42,221,245,70),Sola(),EGesto::Simple},
        {1,TEXT("ARN mensajero"),TEXT("Procesamiento del mensaje"),Zona(42,310,858,69),Sola(),EGesto::Simple},
        {1,TEXT("En muchos portadores"),TEXT("Más protrombina"),Zona(42,396,269,69),Sola(),EGesto::Simple},
        {0,TEXT("Gráfico de asociación"),TEXT("¿Qué estima el cuadrado?"),Zona(546,305,39,40),Sola(),EGesto::Simple},
        {0,TEXT("Casos y controles"),TEXT("Trombosis venosa"),Zona(26,156,662,43),Sola(),EGesto::Simple},
        {0,TEXT("En cada grupo"),TEXT("Con y sin la variante"),Nota(0),Sola(),EGesto::Simple},
        {0,TEXT("Razón de odds"),TEXT("Cociente entre grupos"),Zona(26,202,213,53),Sola(),EGesto::Simple},
        {0,TEXT("Igualdad entre grupos"),TEXT("Referencia en 1"),Zona(254,291,51,108),Sola(),EGesto::Simple},
        {0,TEXT("Estimación de 2,8"),TEXT("IC del 95 % de 1,4 a 5,6"),Zona(351,302,430,46),Zona(372.69946,325,386,0),EGesto::Trazo},
        {0,TEXT("Trombosis venosa"),TEXT("Asociación observada"),Zona(26,201,771,58),Sola(),EGesto::Simple},
        {0,TEXT("En una persona"),TEXT("No predice qué ocurrirá"),Nota(2),Sola(),EGesto::Simple}
    },
    { // 105  /  clinica_11
        {0,TEXT("Preguntas diferentes"),TEXT("Trombofilia y viscosidad"),Nota(1),Sola(),EGesto::Simple},
        {0,TEXT("Laboratorio del caso"),TEXT("Valores al ingreso"),Tit(),Sola(),EGesto::Simple},
        {0,TEXT("Primera fila"),TEXT("Hematocrito"),Zona(42,223,221,61),Sola(),EGesto::Simple},
        {0,TEXT("En 100 mL de sangre"),TEXT("38,6 mL de glóbulos rojos"),Zona(318,222,132,64),Nota(0),EGesto::Dos},
        {0,TEXT("Referencia local"),TEXT("Del 41 % al 53 %"),Zona(318,222,132,64),Zona(571,222,174,64),EGesto::Recorrer},
        {0,TEXT("Hematocrito"),TEXT("38,6 % frente a 41 %"),Zona(318,222,132,64),Zona(571,222,174,64),EGesto::Dos},
        {0,TEXT("Dentro del intervalo"),TEXT("255 000 plaquetas / µL"),Zona(318,308,221,64),Zona(571,308,315,64),EGesto::Recorrer},
        {0,TEXT("Resistencia al flujo"),TEXT("Viscosidad"),Nota(1),Sola(),EGesto::Simple},
        {0,TEXT("En este caso"),TEXT("Viscosidad sin medir"),Nota(2),Sola(),EGesto::Simple},
        {0,TEXT("Predisposición a trombos"),TEXT("Estudio genético"),Nota(1),Sola(),EGesto::Simple}
    },
    { // 106  /  clinica_12
        {0,TEXT("Seguimiento individual"),TEXT("De julio a los seis meses"),Zona(43,166,188,327),Sola(),EGesto::Simple},
        {0,TEXT("Tomografía de julio"),TEXT("Dos venas con trombos"),Zona(239,198,653,37),Sola(),EGesto::Simple},
        {0,TEXT("En esa tomografía"),TEXT("Porta permeable"),Nota(0),Sola(),EGesto::Simple},
        {1,TEXT("Durante la internación"),TEXT("Actividad anti-Xa"),Zona(239,284,653,38),Sola(),EGesto::Simple},
        {1,TEXT("En el momento de medir"),TEXT("Heparina"),Zona(235,249,338,39),Sola(),EGesto::Simple},
        {1,TEXT("Secuencia de tratamientos"),TEXT("Heparina y luego apixabán"),Zona(239,251,343,36),Sola(),EGesto::Simple},
        {2,TEXT("Control de noviembre"),TEXT("Trombos ya no visibles"),Zona(43,335,854,72),Sola(),EGesto::Simple},
        {3,TEXT("Seguimiento a seis meses"),TEXT("Sin episodios comunicados"),Zona(43,421,854,72),Sola(),EGesto::Simple},
        {3,TEXT("Límite del caso"),TEXT("Una sola persona"),Nota(2),Sola(),EGesto::Simple},
        {3,TEXT("Para comparar grupos"),TEXT("¿Qué estudio hace falta?"),Nota(2),Sola(),EGesto::Simple}
    },
    { // 107  /  clinica_13
        {0,TEXT("AMPLIFY-EXT"),TEXT("Prevención prolongada"),Tit(),Sola(),EGesto::Simple},
        {0,TEXT("Antes de entrar al ensayo"),TEXT("6 a 12 meses de tratamiento"),Nota(0),Sola(),EGesto::Simple},
        {0,TEXT("Antecedentes del grupo"),TEXT("Trombosis o embolia"),Nota(0),Sola(),EGesto::Simple},
        {0,TEXT("Duración del ensayo"),TEXT("12 meses más"),Zona(672,97,244,40),Sola(),EGesto::Simple},
        {0,TEXT("Asignación al azar"),TEXT("Dos grupos y un placebo"),Zona(43,249,213,171),Sola(),EGesto::Simple},
        {0,TEXT("Lectura por columnas"),TEXT("Del total a los eventos"),Zona(262,207,162,214),Zona(451,207,145,214),EGesto::Recorrer},
        {0,TEXT("Desenlace primario"),TEXT("Recurrencia o muerte"),Tit(),Sola(),EGesto::Simple},
        {1,TEXT("Análisis principal"),TEXT("Se incluyen las pérdidas"),Nota(1),Zona(615,205,132,220),EGesto::Dos},
        {1,TEXT("Primer grupo"),TEXT("19 más 13 suman 32"),Zona(494,250,407,52),Zona(26,444,829,41),EGesto::Recorrer},
        {1,TEXT("Dentro de cada grupo"),TEXT("Observados más pérdidas"),Zona(456,207,449,217),Sola(),EGesto::Simple}
    },
    { // 108  /  clinica_14
        {0,TEXT("Reducción absoluta"),TEXT("Puntos porcentuales"),Zona(26,237,843,40),Sola(),EGesto::Simple},
        {0,TEXT("Riesgos a 12 meses"),TEXT("Tres grupos"),Zona(26,152,890,70),Sola(),EGesto::Simple},
        {0,TEXT("Cada cuadrado"),TEXT("Comparación con placebo"),Zona(494,291,40,40),Zona(481,341,40,40),EGesto::Recorrer},
        {0,TEXT("Riesgos iguales"),TEXT("Diferencia de cero"),Zona(236,283,50,136),Sola(),EGesto::Simple},
        {0,TEXT("Primer grupo frente a placebo"),TEXT("7,8 puntos porcentuales"),Zona(494,291,40,40),Sola(),EGesto::Simple},
        {0,TEXT("Trazo horizontal"),TEXT("Intervalo de confianza"),Zona(423,289,187,44),Zona(438.8333,311,155.2,0),EGesto::Trazo},
        {0,TEXT("IC del 95 %"),TEXT("De 5,5 a 10,3 puntos"),Zona(425,289,185,44),Zona(674,286,239,48),EGesto::Dos},
        {1,TEXT("Tromboembolismo venoso (TEV)"),TEXT("Muerte por TEV"),Tit(),Sola(),EGesto::Simple},
        {1,TEXT("Además de las recurrencias"),TEXT("Cambia la causa de muerte"),Nota(0),Sola(),EGesto::Simple},
        {2,TEXT("Con y sin imputación"),TEXT("Separar las pérdidas"),Zona(246,219,136,218),Nota(0),EGesto::Dos},
        {0,TEXT("Mismo grupo de referencia"),TEXT("Sin ordenar las dos dosis"),Nota(2),Sola(),EGesto::Simple}
    },
    { // 109  /  clinica_15
        {0,TEXT("Seguridad a 12 meses"),TEXT("Hemorragia mayor"),Tit(),Sola(),EGesto::Simple},
        {0,TEXT("Al menos una dosis"),TEXT("2 477 participantes"),Zona(26,154,435,41),Nota(0),EGesto::Dos},
        {0,TEXT("Hemorragias mayores"),TEXT("2, 1 y 4 eventos"),Zona(256,249,152,51),Zona(256,367,152,51),EGesto::Tres},
        {0,TEXT("Los tres grupos"),TEXT("7 hemorragias mayores"),Zona(26,437,633,42),Sola(),EGesto::Simple},
        {0,TEXT("Última columna"),TEXT("Riesgos relativos"),Zona(594,205,307,155),Sola(),EGesto::Simple},
        {0,TEXT("Igualdad entre grupos"),TEXT("Riesgo relativo de 1"),Zona(674,370,227,45),Sola(),EGesto::Simple},
        {0,TEXT("Estimación del primer grupo"),TEXT("0,49"),Zona(679,253,74,44),Sola(),EGesto::Simple},
        {0,TEXT("Primer intervalo del 95 %"),TEXT("De 0,09 a 2,64"),Zona(754,253,145,44),Sola(),EGesto::Simple},
        {0,TEXT("Segundo intervalo del 95 %"),TEXT("De 0,03 a 2,24"),Zona(754,312,145,44),Sola(),EGesto::Simple},
        {0,TEXT("Intervalos a ambos lados de 1"),TEXT("Incertidumbre"),Nota(1),Sola(),EGesto::Simple},
        {0,TEXT("Comparaciones con placebo"),TEXT("No demuestran igualdad"),Nota(2),Sola(),EGesto::Simple}
    }
};
static double Calma(double v){
    const double t=FMath::Clamp(v,0.,1.);
    return t*t*(3.-2.*t);
}
static double Entre(double a,double b,double u){return a+(b-a)*u;}
static FMarcoDato MezclarMarco(const FMarcoDato& a,const FMarcoDato& b,double u){
    return {Entre(a.X,b.X,u),Entre(a.Y,b.Y,u),Entre(a.W,b.W,u),Entre(a.H,b.H,u)};
}
struct FLecturaVoz {
    int32 Indice=0;
    double Parte=0.;
    const FClaveVoz* Clave=nullptr;
    FLecturaVoz(int32 k,double f){
        if(!FMath::IsFinite(f)||f<0.)return;
        const double tiempo=FMath::Min(f,double(TotalFrases[k]));
        Indice=FMath::Min(int32(tiempo),TotalFrases[k]-1);
        Parte=tiempo-Indice;
        Clave=&PuntosVoz[k][Indice];
    }
    int32 Opcion(int32 k,int32 previa)const{
        if(!Clave)return previa;
        if(k==2&&Indice==9&&Parte>=.48)return 2;
        return Clave->Opcion;
    }
};
// Esquinas abiertas para dejar visibles los números y la señal clínica.
// En la lámina se dibuja por fuera de la textura una sombra de contraste.
// La zona se calcula en el espacio local del panel, sin mover la cámara de UE.
constexpr uint32 FocoVoz=0xFFE09C;
static void EsquinasVoz(const FPagina& m,const FMarcoDato& r,double pulso,bool sobreFoto=false,bool anterior=false){
    if(r.W<8.||r.H<8.)return;
    const double linea=anterior?1.8:2.7;
    const double ala=FMath::Min(FMath::Min(r.W,r.H)*.32,11.+5.*pulso);
    const uint32 color=anterior?Suave:FocoVoz;
    for(int32 i=0;i<4;++i){
        const bool derecha=(i&1)!=0,abajo=(i&2)!=0;
        const double x=r.X+(derecha?r.W-linea:0.);
        const double y=r.Y+(abajo?r.H-linea:0.);
        const double izq=r.X+(derecha?r.W-ala:0.);
        const double sup=r.Y+(abajo?r.H-ala:0.);
        if(sobreFoto){
            m.Caja(x-1.3,sup-1.3,linea+2.6,ala+2.6,Fondo);
            m.Caja(izq-1.3,y-1.3,ala+2.6,linea+2.6,Fondo);
        }
        m.Caja(x,sup,linea,ala,color);
        m.Caja(izq,y,ala,linea,color);
    }
}
static double PulsoVoz(double t){
    // Un único gesto lento al entrar, después queda quieto para leer.
    return 1.-Calma(t/.42);
}
static void LeerDato(const FPagina& m,int32 k,const FLecturaVoz& l){
    if(!l.Clave)return;
    const auto& d=*l.Clave;
    const double t=l.Parte;
    m.Caja(847,14,3,53,FocoVoz);
    m.Texto(866,10,357,d.Contexto,12.2,Suave);
    m.Texto(865,34,359,d.Valor,17.,FocoVoz,true);
    const auto& a=d.A;
    const auto& b=d.B;
    if(k==2&&l.Indice==4){
        // Lectura de la primera fila, por columnas y con paradas en cada valor.
        constexpr FMarcoDato columnas[]={Zona(42,260,173,49),Zona(222,260,181,49),
                                        Zona(428,260,283,49),Zona(725,260,178,49)};
        // Un marco móvil podría dividir "1028 / 1439" al pausar. El cursor
        // corre bajo la cifra y el marco salta sólo entre celdas completas.
        constexpr double centros[]={105.,292.,659.,835.};
        double px=centros[0];
        int32 celda=0;
        for(int32 i=1;i<4;++i){
            const double cruce=Calma((t-.25*i+.047)/.094);
            px=Entre(px,centros[i],cruce);
            if(cruce>=.5)celda=i;
        }
        EsquinasVoz(m,columnas[celda],PulsoVoz(t));
        m.Caja(px-11.,302.,22.,3.,FocoVoz);
        return;
    }
    if(d.Gesto==EGesto::Tres){
        // Hemorragias mayores. Leer cada fila antes de sumar las tres.
        const double z=Calma((t-.21)/.12)*.5+Calma((t-.54)/.12)*.5;
        const double fila=(z<.25) ? 0. : (z<.75 ? .5 : 1.);
        EsquinasVoz(m,MezclarMarco(a,b,fila),PulsoVoz(t));
        m.Caja(a.X-9.,Entre(a.Y,b.Y,z)+.5*a.H-10.,3.,20.,FocoVoz);
        return;
    }
    if(d.Gesto==EGesto::Recorrer){
        // No barrer filas ajenas cuando se señalan dos datos distantes.
        const double v=Calma((t-.39)/.17);
        EsquinasVoz(m,a,PulsoVoz(t),false,v>.5);
        if(v>0.)EsquinasVoz(m,b,1.-v);
        return;
    }
    EsquinasVoz(m,a,PulsoVoz(t));
    if(d.Gesto==EGesto::Dos)EsquinasVoz(m,b,PulsoVoz(t));
    if(d.Gesto==EGesto::Trazo){
        // El cursor viaja debajo de los trazos originales. Las cifras y
        // longitudes estadísticas nunca se interpolan ni se reemplazan.
        const double centro=b.X+b.W*Calma((t-.08)/.65);
        m.Caja(centro-1.7,b.Y+11.,3.4,7.,FocoVoz);
        m.Caja(centro-4.5,b.Y+17.,9.,2.3,FocoVoz);
    }
}
struct FLamina {
    TStrongObjectPtr<UTexture2D> Objeto;
    FSlateBrush Brocha;
    bool Lista=false,Visitada=false;
    bool Cargar(){
        if(Visitada)return Lista;
        Visitada=true;
        TArray<uint8> datos;
        if(!FFileHelper::LoadFileToArray(datos,*AstraDatos::Ruta(TEXT("origenes/cli_coronaria.jpg")))||datos.Num()!=580125)return false;
        // Control de identidad local, nunca como mecanismo de seguridad.
        uint32 suma=2166136261u;
        for(const uint8 valor:datos)suma=(suma^uint32(valor))*16777619u;
        if(suma!=0x4ac5fde3u)return false;
        Objeto.Reset(FImageUtils::ImportBufferAsTexture2D(datos));
        if(!Objeto.IsValid()||Objeto->GetSizeX()!=1654||Objeto->GetSizeY()!=2440)return false;
        Brocha.SetResourceObject(Objeto.Get());
        Brocha.DrawAs=ESlateBrushDrawType::Image;
        Lista=true;
        return true;
    }
};
static void Encabezado(const FPagina& m,int32 k,bool ficha,bool siguiendo) {
    m.Caja(0,0,1440,680,Fondo);
    m.Caja(15,13,4,55,k<10?Acento:Azul);
    m.Texto(32,10,siguiendo?799.:1124.,TEXT("MEDICINA CLÍNICA     /     ")+Ind(k)+TEXT(" DE 16     /     ")+Hojas[k].Familia,12.3,Acento,true);
    m.Texto(31,35,siguiendo?799.:1174.,Hojas[k].Titulo,23.,Tinta,true);
    m.Boton(1240,23,186,39,ficha?TEXT("Volver al estudio"):TEXT("Ver fuentes"),TEXT("fuentes"),ficha,12.2);
    m.Caja(14,88,918,482,Hoja);
    m.Texto(17,584,1095,Hojas[k].Fuente,12.1,Suave);
    m.Texto(1119,584,305,TEXT("Uso docente, sin pautas individuales"),11.7,Dorado,false,2);
    m.Caja(14,615,1412,1,Regla);
    if(k>0)m.Boton(14,630,141,38,TEXT("Anterior"),TEXT("anterior"));
    else m.Texto(14,638,141,TEXT("Inicio"),12.,Suave,false,1);
    if(k+1<FAstraLectorClinico::Cantidad)m.Boton(1285,630,141,38,TEXT("Siguiente"),TEXT("siguiente"));
    else m.Boton(1285,630,141,38,TEXT("Volver al inicio"),Paso(0));
    for(int32 i=0;i<FAstraLectorClinico::Cantidad;++i){
        const double x=175.+i*68.5;
        const uint32 col=i<10?Acento:Azul;
        if(i==k)m.Caja(x,629,62,40,Alta);
        m.Caja(x,629,62,i==k?4.:2.,i<=k?col:Regla);
        m.Texto(x,639,62,Ind(i),12.5,i==k?col:Suave,i==k,1);
        m.Accion(x,628,62,42,Paso(i));
    }
}
static void Bibliografia(const FPagina& m,int32 k) {
    m.Caja(14,88,1412,482,Hoja);
    m.Texto(36,104,708,TEXT("Dónde comprobar los datos"),16.5,Tinta,true);
    m.Texto(853,107,550,TEXT("Referencias de esta etapa   /   Lectura local"),12.3,Azul,false,2);
    for(int32 i=0;i<3;++i){
        const int32 j=Hojas[k].Referencias[i];
        if(j<0)break;
        const auto& r=Citas[j];
        const double y=151.+i*123.;
        m.Caja(35,y,1368,1,Regla);
        m.Texto(35,y+17,46,Ind(i),14.,Acento,true);
        m.Texto(85,y+17,624,r.Titulo,13.5,Tinta,true);
        m.Par(85,y+50,619,r.Id,12.8,Azul,2);
        m.Par(740,y+16,650,r.Detalle,13.1,Tiza,4);
    }
    const bool img=k>=4&&k<=6;
    m.Caja(35,523,1368,1,Regla);
    m.Texto(35,533,1368,img?
        TEXT("R. Dhawan, S. Samant, G. Gajanan y Y. S. Chatzizisis   /   Figura 2 recortada, sin recolorear   /   creativecommons.org/licenses/by/4.0/"):
        TEXT("DOI identifica la publicación. PMID y PMC remiten a las bases bibliográficas de la Biblioteca Nacional de Medicina de EE. UU."),12.1,Suave);
}

static void Incidencia(const FPagina& m,int32 o){
    m.Titulo(TEXT("Dos poblaciones, dos criterios de caso"),TEXT("Casos nuevos"));
    m.Banda(0,o,163,170);
    m.Texto(57,179,596,TEXT("Infarto tipo 1 en Olmsted, Estados Unidos"),15.,Tinta,true);
    m.Texto(649,182,238,TEXT("Ajuste por edad"),12.,Azul,true,2);
    const int32 tasas[]={202,84};
    for(int32 i=0;i<2;++i){
        const double y=224.+45.*i;
        m.Texto(58,y,85,i?TEXT("2012"):TEXT("2003"),14.,Suave,true);
        m.Caja(146,y+7,374,13,Regla);
        m.Caja(146,y+7,374.*tasas[i]/202.,13,Acento);
        m.Texto(538,y-3,87,Dec(tasas[i],0),17.,Tinta,true);
    }
    m.Par(647,227,235,TEXT("Por 100 000 habitantes en cada año indicado."),13.,Tiza,3);
    m.Banda(1,o,346,155);
    m.Texto(57,360,735,TEXT("Trombosis venosa mesentérica en Malmö, Suecia"),15.,Tinta,true);
    m.Texto(57,402,121,TEXT("1,3"),28.,Azul,true);
    m.Texto(188,408,480,TEXT("casos por 100 000 personas-año"),15.5,Tinta,true);
    m.Texto(672,410,207,TEXT("2000 a 2015"),13.,Suave,true,2);
    m.Texto(188,447,692,TEXT("El denominador acumula el tiempo de observación de cada persona."),12.,Suave);
    m.Guiar(TEXT("Elegí una población para interpretar la unidad y saber qué comparación admite."));
    m.Notas(o==0?TEXT("La comparación válida"):TEXT("Cómo leer personas-año"),
        o==0?TEXT("La incidencia cuenta casos nuevos en una población y un periodo. En el mismo condado bajó de 202 a 84 por año por cada 100 000 habitantes."):
            TEXT("Diez personas observadas un año aportan diez personas-año. También las aporta una sola persona observada diez años."),
        TEXT("Qué se contó"),
        o==0?TEXT("El estudio clasificó los infartos según su mecanismo. Aquí se muestran solo los de tipo 1, relacionados con placa y trombosis coronaria."):
            TEXT("Se contaron trombosis de venas que drenan el intestino. La tasa incluye distintas causas. No se seleccionó solo a portadores de una variante genética."),
        TEXT("Límite de comparación"),
        TEXT("No conviene dividir las dos tasas. Cambian el país, las fechas, la definición del evento y el modo de construir el denominador."));
}
static void Sospecha(const FPagina& m,int32 o){
    m.Titulo(TEXT("Ingreso en urgencias"),TEXT("Un caso publicado"));
    m.Serie(o,0,TEXT("Historia"),TEXT("5 horas de dolor"),
        TEXT("La paciente describió dolor detrás del esternón y sudoración. El tiempo se cuenta desde el comienzo de los síntomas."));
    m.Serie(o,1,TEXT("Saturación de oxígeno"),TEXT("98 % al aire ambiente"),
        TEXT("El valor muestra qué proporción de la hemoglobina transportaba oxígeno. No mide el caudal que llegaba al músculo cardíaco."));
    m.Serie(o,2,TEXT("Electrocardiograma"),TEXT("ST elevado > 2 mm"),
        TEXT("El cambio aparece en V1 a V4. El informe también describe cambios en sentido opuesto en derivaciones inferiores."));
    m.Guiar(TEXT("Elegí un hallazgo. Las imágenes de esta paciente aparecen en las etapas 05, 06 y 07."));
    const TCHAR* lectura[]={
        TEXT("El dolor y el sudor pueden indicar falta de riego en el corazón. Otros procesos pueden causar molestias parecidas."),
        TEXT("La sangre puede transportar oxígeno y aun así no alcanzar un territorio concreto si una arteria se obstruye."),
        TEXT("Las derivaciones observan la actividad eléctrica desde distintas direcciones. El conjunto de V1 a V4 orientó al equipo hacia la cara anterior.")};
    m.Notas(TEXT("Qué aporta este dato"),lectura[o],
        TEXT("Dónde buscar la causa"),TEXT("El patrón eléctrico orienta hacia una región. La angiografía localiza la lesión arterial. En este caso se encontró en la descendente anterior."),
        TEXT("No hay un tiempo seguro de espera"),TEXT("Las cinco horas son la historia del caso. Los síntomas pueden variar. Ante una posible urgencia cardíaca se requiere atención de emergencia inmediata."));
}
static void Troponina(const FPagina& m,int32 o){
    m.Titulo(TEXT("Sensibilidad de una sola muestra al llegar"),TEXT("Estudio de 41 103 personas"));
    m.Texto(35,156,872,TEXT("Troponina I de alta sensibilidad   /   Percentil 99 de este ensayo de laboratorio"),13.,Tiza);
    m.Texto(35,184,871,TEXT("Mujeres 16 ng/L     ·     Hombres 34 ng/L     ·     ARCHITECT STAT, Abbott"),12.7,Suave);
    m.Texto(51,226,195,TEXT("Desde el inicio"),11.8,Azul,true);
    m.Texto(235,226,192,TEXT("Detectados / casos"),11.8,Azul,true);
    m.Texto(441,226,252,TEXT("Sensibilidad"),11.8,Azul,true);
    m.Texto(706,226,191,TEXT("IC del 95 %"),11.8,Azul,true,2);
    const TCHAR* tiempos[]={TEXT("Hasta 3 h"),TEXT("4 a 12 h"),TEXT("Más de 12 h")};
    const int32 pos[]={1028,1321,681},neg[]={411,232,55};
    const TCHAR* intervalo[]={TEXT("70,6 a 72,2 %"),TEXT("84,5 a 85,6 %"),TEXT("92,0 a 93,0 %")};
    for(int32 i=0;i<3;++i){
        const double y=258.+60.*i;
        const int32 total=pos[i]+neg[i];
        m.Banda(i,o,y,53);
        m.Texto(51,y+14,174,tiempos[i],13.7,Tinta,true);
        m.Texto(235,y+14,180,Cuenta(pos[i],total),13.8,Tiza);
        m.Caja(441,y+22,162,11,Regla);
        m.Caja(441,y+22,162.*pos[i]/total,11,Acento);
        m.Texto(620,y+13,100,Porc(pos[i],total),14.3,Acento,true);
        m.Texto(734,y+14,163,intervalo[i],13.3,Tiza,false,2);
    }
    const int32 den=pos[o]+neg[o];
    m.Texto(35,453,870,FString::Printf(TEXT("%d de %d casos quedaron por debajo del umbral en su primera muestra."),neg[o],den),14.,Dorado,true);
    m.Guiar(TEXT("Elegí un intervalo. Son personas distintas y el tiempo va desde los síntomas hasta la muestra."));
    m.Notas(TEXT("Qué mide la sensibilidad"),
        TEXT("De cada cien personas con infarto según la evaluación final, ¿cuántas detectó el umbral inicial? El intervalo de confianza (IC) expresa incertidumbre."),
        TEXT("Por qué repetir la medición"),
        TEXT("La troponina es una proteína del músculo. Tras una lesión cardíaca puede tardar en subir en la sangre. Repetir la medición permite ver si sube o baja."),
        TEXT("Una cohorte distinta"),
        TEXT("Se confirmaron 3 728 infartos tipo 1 o por trombosis de un stent. Este estudio excluyó los infartos con elevación del ST. El caso anterior sí la tenía."));
}
static void Criterios(const FPagina& m,int32 o){
    m.Titulo(TEXT("Infarto primario por aterotrombosis coronaria"),TEXT("Definición de 2026"));
    m.Serie(o,0,TEXT("01   /   Daño del músculo"),TEXT("Lesión aguda"),
        TEXT("En muestras sucesivas, la troponina sube o baja y al menos un valor supera el percentil 99 de referencia del método."));
    m.Serie(o,1,TEXT("02   /   Falta de riego"),TEXT("Infarto probable"),
        TEXT("A la lesión se suman síntomas de isquemia espontánea o signos eléctricos compatibles, sin otro desencadenante agudo."));
    m.Serie(o,2,TEXT("03   /   Mecanismo"),TEXT("Imagen de apoyo"),
        TEXT("Puede confirmarse por patología coronaria aguda o por una alteración regional nueva del músculo de distribución isquémica."));
    m.Guiar(TEXT("Elegí una fila para leer el criterio. El caso de las imágenes no publica troponinas seriadas."));
    const TCHAR* estratos[]={
        TEXT("El percentil 99 es el límite que deja por debajo a cerca del 99 % del grupo de referencia. Depende de la prueba y del sexo. No existe un cambio único universal."),
        TEXT("Se buscan cambios isquémicos nuevos o presumiblemente nuevos en el ECG, o la aparición de ondas Q patológicas. Importa el contexto clínico."),
        TEXT("La imagen puede mostrar una causa coronaria aguda, una región que se mueve peor o una pérdida de tejido viable con distribución isquémica.")};
    m.Notas(TEXT("Cómo se interpreta"),estratos[o],
        TEXT("Qué cambió desde 2018"),
        TEXT("En 2018 el tipo 1 aludía a aterotrombosis por rotura o erosión de placa. El infarto primario de 2026 puede deberse también a otras causas coronarias agudas."),
        TEXT("Si no hay imagen apropiada"),
        TEXT("La definición admite una conclusión clínica que integre síntomas, electrocardiograma y biomarcadores si la imagen no está disponible o no es adecuada."));
}

struct FRecorte {double U,V,W,H,Fx,Fy;const TCHAR* Titulo;};
constexpr FRecorte Imagenes[3][2]={
    {{48,128,772,776,250,197,TEXT("A     Ingreso   /   Estenosis del 80 %")},
     {830,128,776,776,961,326,TEXT("D     Dos meses   /   Lesión no obstructiva")}},
    {{48,916,770,773,340,1423,TEXT("B     Ingreso   /   Trombo residual")},
     {830,916,776,773,1159,1362,TEXT("E     Dos meses   /   Placa estable")}},
    {{48,1704,769,710,416,2054,TEXT("C     Día 3   /   Fracción de eyección del 50 %")},
     {831,1704,775,710,1073,2134,TEXT("F     Semana 6   /   Fracción de eyección del 58 %")}}
};

// Las dos tomas se amplían de forma independiente. Coordenadas absolutas
// de la figura 2 de Dhawan y cols. en píxeles de su JPEG de 1654 x 2440.
// Son ayudas para encontrar las anotaciones publicadas, sin registrar
// imágenes entre sí ni atribuir contornos diagnósticos al recuadro.
static double AumentoVoz(int32 k,int32 lado,const FLecturaVoz& l,double manual){
    if(!l.Clave)return manual;
    constexpr double focos[3][12][2]={
        {{1.,1.},{1.,1.},{1.20,1.},{1.88,1.},{2.08,1.},{1.67,1.},{1.35,1.},{1.95,1.},{1.56,1.},{1.36,2.02}},
        {{1.,1.},{1.,1.},{1.22,1.},{1.38,1.},{1.90,1.},{2.06,1.},{1.35,1.},{1.47,1.},{1.,1.},{1.,1.41}},
        {{1.,1.},{1.,1.},{1.53,1.},{1.61,1.},{1.91,1.},{1.91,1.},{1.68,1.},{1.55,1.87},{1.46,1.64},{1.21,1.30},{1.,1.},{1.,1.}}
    };
    const int32 j=l.Indice;
    const double inicio=j?focos[k-4][j-1][lado]:1.;
    return Entre(inicio,focos[k-4][j][lado],Calma(l.Parte/.34));
}
static FMarcoDato Localizador(int32 k,int32 lado,const FLecturaVoz& l){
    if(!l.Clave)return Sola();
    const int32 j=l.Indice;
    if(k==4){
        if(lado==1)return j==9?Zona(916,275,96,107):Sola();
        if(j==2)return Zona(347,165,153,109);
        if(j==3){
            const double u=Calma((l.Parte-.12)/.65);
            const auto arranque=Zona(382,171,94,95);
            const auto tramo=Zona(281,151,81,79);
            const auto flecha=Zona(213,157,76,81);
            return u<.5?MezclarMarco(arranque,tramo,u*2.):MezclarMarco(tramo,flecha,2.*u-1.);
        }
        return j>=4&&j<=8?Zona(211,151,82,88):Sola();
    }
    if(k==5){
        if(lado==1)return j==9?Zona(1024,1115,321,270):Sola();
        if(j==3)return Zona(281,1134,374,469);
        if(j==4||j==5)return Zona(310,1354,143,136);
        if(j==7)return Zona(276,1477,125,99);
        return Sola(); // La toma independiente de la cubierta no está aquí.
    }
    if(lado==1)return j==7?Zona(1017,2084,122,117):Sola();
    if(j==2)return Zona(334,1941,97,132);
    if(j>=3&&j<=5)return Zona(340,2006,133,101);
    if(j==6)return Zona(293,1987,265,158);
    return Sola();
}
static void SobreFoto(const FPagina& m,const FMarcoDato& f,double x,double y,double w,double h,
                      double origenX,double origenY,double escala,double parte){
    if(f.W==0.)return;
    // El margen incluye la sombra de las esquinas incluso en el borde.
    const double izq=FMath::Max(x+2.5,origenX+f.X*escala);
    const double sup=FMath::Max(y+2.5,origenY+f.Y*escala);
    const double der=FMath::Min(x+w-2.5,origenX+(f.X+f.W)*escala);
    const double inf=FMath::Min(y+h-2.5,origenY+(f.Y+f.H)*escala);
    if(der-izq>17.&&inf-sup>17.)EsquinasVoz(m,Zona(izq,sup,der-izq,inf-sup),PulsoVoz(parte),true);
}
static void CampoPublicado(const FPagina& m,int32 k,int32 i,double x,double y,double ancho,double alto,FLamina& lamina,const FLecturaVoz& l,const FRecorte& r,double zoom){
        const double escala=FMath::Min(ancho/r.W,alto/r.H)*zoom;
        const double w=FMath::Min(ancho,r.W*escala),h=FMath::Min(alto,r.H*escala);
        const double baseX=x+.5*(ancho-w),baseY=y+.5*(alto-h);
        // Desplazar el encuadre de B al ampliar para que "Thrombus" y
        // "Eroded plaque" conserven sus primeras letras junto a las flechas.
        const double ajuste=l.Clave&&k==5&&i==0?Calma((zoom-1.36)/.53):0.;
        const double fx=Entre(r.Fx,272.,ajuste),fy=Entre(r.Fy,1480.,ajuste);
        const double origenX=baseX-r.U*escala-FMath::Clamp((fx-r.U)*escala-.5*w,0.,FMath::Max(0.,r.W*escala-w));
        const double origenY=baseY-r.V*escala-FMath::Clamp((fy-r.V)*escala-.5*h,0.,FMath::Max(0.,r.H*escala-h));
        auto& p=m.P;
        p.L.PushClip(FSlateClippingZone(p.Geo(m.Xp(baseX),m.Yp(baseY),w*m.U,h*m.U)));
        FSlateDrawElement::MakeBox(p.L,++p.Z,p.Geo(m.Xp(origenX),m.Yp(origenY),1654.*escala*m.U,2440.*escala*m.U),
            &lamina.Brocha,ESlateDrawEffect::None,FLinearColor::White);
        p.L.PopClip();
        SobreFoto(m,Localizador(k,i,l),baseX,baseY,w,h,origenX,origenY,escala,l.Parte);
}
static void Comparar(const FPagina& m,int32 k,int32 o,FLamina& lamina,const FLecturaVoz& l){
    const bool existe=lamina.Cargar();
    constexpr double ancho=434.,alto=365.,y=129.;
    const double zoomManual=o==0?1.:(k==4?2.:k==5?1.35:1.7);
    for(int32 i=0;i<2;++i){
        const auto& r=Imagenes[k-4][i];
        const double zoom=AumentoVoz(k,i,l,zoomManual);
        const double x=32.+i*(ancho+12.);
        m.Texto(x,97,ancho,r.Titulo,12.6,i?Azul:Acento,true,1);
        m.Caja(x,y,ancho,alto,0x050D14);
        if(!existe)continue;
        CampoPublicado(m,k,i,x,y,ancho,alto,lamina,l,r,zoom);
        m.Accion(x,y,ancho,alto,Op(zoom>1.1?0:1));
    }
    if(existe){
        m.Boton(32,513,218,40,TEXT("Vista completa"),Op(0),!l.Clave&&o==0);
        m.Boton(259,513,218,40,k==4?TEXT("Ampliar 2 veces"):k==5?TEXT("Ampliar 1,35 veces"):TEXT("Ampliar 1,7 veces"),Op(1),!l.Clave&&o==1);
        m.Par(497,510,410,l.Clave?
            TEXT("Misma paciente, planos y escalas variables. Las esquinas doradas guían la lectura."):
            TEXT("Misma paciente. Los planos y la escala pueden variar entre estudios."),12.,Suave,2);
    }else{
        m.Caja(32,130,880,423,Fondo);
        m.Texto(57,264,819,TEXT("No se pudo leer la figura 2 original."),18.,Dorado,true,1);
        m.Texto(57,313,819,TEXT("Las observaciones se basan en el texto publicado. Verificá el archivo local."),13.,Suave,false,1);
        m.Boton(339,371,269,43,TEXT("Volver a cargar la figura"),TEXT("reintentar"));
    }
    if(o==1&&k==4){
        m.Notas(TEXT("A   /   Mirá el calibre"),
            TEXT("La flecha blanca apunta a la parte estrecha de la arteria. El contraste alcanza las ramas que siguen a ese tramo. Una foto fija no permite cronometrar el flujo."),
            TEXT("D   /   Qué significa LAD"),
            TEXT("Es la sigla inglesa de la arteria descendente anterior izquierda. Buscá el mismo tramo, aunque las ramas se proyecten en otra dirección."),
            TEXT("Cómo se midió la repercusión"),
            TEXT("Al control, el índice iFR fue 0,90. Compara las presiones más allá de la lesión y en la aorta en una fase del latido. Se midió aparte de la foto."));
    }else if(o==1&&k==5){
        m.Notas(TEXT("B   /   Thrombus"),
            TEXT("La flecha superior señala el trombo que sobresale en la luz arterial. La inferior apunta a la placa que los autores interpretaron como erosionada."),
            TEXT("E   /   Intact Intima"),
            TEXT("La íntima es la capa interna de la pared. El rótulo identifica una superficie de aspecto continuo. La flecha de la derecha señala una placa con grasa y tejido fibroso."),
            TEXT("Qué representan las marcas"),
            TEXT("Las flechas y los trazos de color ya estaban en la publicación. Son anotaciones de la imagen. La señal del tejido aparece en tonos anaranjados."));
    }else if(o==1&&k==6){
        m.Notas(TEXT("C   /   Cómo orientarse"),
            TEXT("Buscá la pared que rodea la cavidad del ventrículo izquierdo. El área brillante bajo la flecha corresponde al territorio de la descendente anterior."),
            TEXT("F   /   Dónde mirar"),
            TEXT("Seguí el espesor de la pared desde la cavidad hacia afuera. El control a las seis semanas mostró realce que ya no atraviesa todo el espesor."),
            TEXT("Una medición diferente"),
            TEXT("La fracción de eyección compara el volumen expulsado con el que había antes de contraerse. No se calcula a partir del brillo de esta imagen fija."));
    }else if(k==4){
        m.Notas(TEXT("Leer la luz arterial"),
            TEXT("En la angiografía, los rayos X muestran el contraste oscuro dentro de la arteria. Seguí la descendente anterior hasta la flecha blanca."),
            TEXT("A   /   Estrechamiento"),
            TEXT("El vaso se había reabierto en parte tras la oclusión por trombo. El 80 % describe la estrechez. El flujo distal era lento, grado TIMI 2."),
            TEXT("D   /   Otro momento"),
            TEXT("Dos meses después persistía una lesión sin obstrucción importante. El porcentaje de estrechez inicial no equivale al porcentaje de flujo perdido."));
    }else if(k==5){
        m.Notas(TEXT("Un corte desde el interior"),
            TEXT("La OCT usa luz infrarroja cercana. Desde el centro, buscá la cavidad oscura y seguí su borde hasta la pared. El tejido devuelve parte de la luz."),
            TEXT("B   /   Trombo sobre la placa"),
            TEXT("Después de retirar parte del coágulo quedaba trombo. En otra toma los autores no observaron una rotura de la cubierta y propusieron erosión."),
            TEXT("E   /   Qué se puede afirmar"),
            TEXT("A los dos meses informaron placa estable sin trombo visible. La OCT convencional no distingue la capa única de células del endotelio."));
    }else{
        m.Notas(TEXT("C   /   Realce tardío"),
            TEXT("El contraste con gadolinio puede persistir más en tejido dañado. La flecha señala una región brillante. Los autores describen lesión de todo el espesor."),
            TEXT("F   /   A las seis semanas"),
            TEXT("El realce afectaba parte del espesor de la pared. La fracción de sangre expulsada por el ventrículo izquierdo en cada latido subió 8 puntos porcentuales."),
            TEXT("La señal requiere contexto"),
            TEXT("El realce por sí solo no identifica una causa. Importan el patrón y el territorio arterial. Dos cortes distintos no permiten contar células recuperadas."));
    }
}
static void Aspirina(const FPagina& m,int32 o){
    m.Titulo(TEXT("De la enzima a una señal medible"),TEXT("Farmacología plaquetaria"));
    m.Serie(o,0,TEXT("Diana de la aspirina"),TEXT("COX-1"),
        TEXT("La aspirina añade un grupo acetilo a la ciclooxigenasa 1 de la plaqueta. Esa molécula de enzima queda inhibida de forma irreversible."));
    m.Serie(o,1,TEXT("Señal local"),TEXT("Tromboxano A2"),
        TEXT("La enzima participa en la síntesis de esta señal. Al disminuir su producción, se atenúa una vía que activa y reúne plaquetas."));
    m.Serie(o,2,TEXT("Indicador en suero"),TEXT("Tromboxano B2"),
        TEXT("El A2 se transforma rápidamente en B2, más estable. Su cantidad en suero sirve para estudiar cuánta actividad queda en esta vía."));
    m.Guiar(TEXT("Elegí el nivel de observación. La medición se hizo en un estudio diferente de ISIS-2."));
    const TCHAR* guia[]={
        TEXT("Una plaqueta ayuda a cerrar una lesión. Esa misma capacidad puede contribuir a la formación de un trombo sobre una placa dañada."),
        TEXT("El tromboxano actúa cerca de donde se produce. Existen otras vías de activación plaquetaria. Por eso bloquear una sola no elimina todo el riesgo."),
        TEXT("Es un indicador indirecto de la capacidad de producir tromboxano. El B2 sérico no mide cuántas plaquetas se unieron dentro de la coronaria.")};
    m.Notas(TEXT("Cómo leer este paso"),guia[o],
        TEXT("Medición en 30 pacientes"),
        TEXT("En pacientes coronarios tratados con aspirina, la mediana del B2 sérico fue 3,1 ng/mL. Los valores fueron de 0,15 a 47 ng/mL. Se incluyeron además 10 controles sanos."),
        TEXT("De la señal al resultado"),
        TEXT("El intervalo indicado describe valores observados. Para saber si cambia la mortalidad hay que comparar desenlaces clínicos entre grupos."));
}
static void Isis(const FPagina& m,int32 o){
    m.Titulo(TEXT("Muertes por causas vasculares a cinco semanas"),TEXT("17 187 participantes"));
    m.Texto(35,162,866,TEXT("Sospecha de infarto agudo   /   417 hospitales   /   Inclusión hasta 24 h desde los síntomas"),13.,Tiza);
    const int32 n[]={8587,8600},ev[]={804,1016};
    for(int32 i=0;i<2;++i){
        const double y=211.+99.*i;
        const uint32 color=i?Dorado:Acento;
        m.Texto(35,y,333,i?TEXT("Placebo de aspirina"):TEXT("Aspirina"),14.,color,true);
        m.Texto(374,y,272,Cuenta(ev[i],n[i]),14.,Tinta,true);
        const double v=(o==0?100.:1000.)*ev[i]/n[i];
        m.Texto(674,y-4,230,Dec(v)+(o==0?TEXT(" %"):TEXT(" por 1 000")),17.,color,true,2);
        m.Caja(35,y+38,870,20,Regla);
        m.Caja(35,y+38,870.*ev[i]/n[i]/.15,20,color);
    }
    for(int32 i=0;i<4;++i){
        const double x=35.+290.*i;
        m.Caja(x,378,1,8,Suave);
        m.Texto(x-(i==3?122.:(i==0?0.:61.)),392,122,Dec((o==0?5.:50.)*i,0)+(o==0?TEXT(" %"):TEXT(" por 1 000")),11.6,Suave,false,i==0?0:i==3?2:1);
    }
    m.Texto(35,441,874,o==0?
        TEXT("Ambas barras parten de cero y comparten la misma escala de riesgo."):
        TEXT("La diferencia equivale a 24,5 muertes vasculares menos por cada 1 000 participantes."),13.,Tiza);
    m.Dual(o,TEXT("Porcentaje de cada grupo"),TEXT("Por cada 1 000 participantes"));
    m.Notas(TEXT("Qué se asignó al azar"),
        TEXT("Cada participante recibió dos asignaciones al azar. Una comparó aspirina con su placebo y otra comparó estreptoquinasa con su propio control."),
        TEXT("Cómo aislar esta comparación"),
        TEXT("Se agruparon quienes recibieron aspirina, con o sin estreptoquinasa. Se hizo lo mismo con el placebo de aspirina. Se compararon los grupos según su asignación original."),
        TEXT("Un ensayo de 1988"),
        TEXT("Se incluyeron personas con sospecha clínica. No se exigió demostrar una placa rota. Las prácticas y los criterios de clasificación han cambiado."));
}
static void Metricas(const FPagina& m,int32 o){
    m.Titulo(TEXT("Muerte vascular a cinco semanas"),TEXT("Aspirina frente a placebo"));
    m.Texto(35,158,876,TEXT("Aspirina   804 / 8 587          Placebo   1 016 / 8 600          Cálculos sin redondeo previo"),13.,Tiza);
    const TCHAR* nombres[]={TEXT("Diferencia absoluta"),TEXT("Riesgo relativo"),TEXT("Razón de odds")};
    const TCHAR* formulas[]={TEXT("100 × (1 016 / 8 600 − 804 / 8 587)"),TEXT("(804 / 8 587) / (1 016 / 8 600)"),TEXT("(804 / 7 783) / (1 016 / 7 584)")};
    const double pa=804./8587.,pc=1016./8600.;
    const FString r[]={Dec(100.*(pc-pa),2)+TEXT(" puntos"),Dec(pa/pc,3),Dec((pa/(1.-pa))/(pc/(1.-pc)),3)};
    for(int32 i=0;i<3;++i){
        const double y=202.+82.*i;
        m.Banda(i,o,y,75);
        m.Texto(55,y+23,205,nombres[i],13.3,i==o?Acento:Tiza,true);
        m.Texto(279,y+23,429,formulas[i],14.,Tinta);
        m.Texto(716,y+19,172,r[i],17.,i==o?Acento:Tinta,true,2);
    }
    m.Texto(35,465,876,TEXT("El artículo publicó una reducción de las odds del 23 %   ·   IC 95 % de 15 a 30 %"),13.7,Dorado,true);
    m.Guiar(TEXT("Elegí una medida. En la última fila el denominador excluye las muertes vasculares."));
    const TCHAR* notas[]={
        TEXT("Por cada cien participantes hubo 2,45 muertes vasculares menos en promedio. Son puntos porcentuales. La resta de porcentajes ya redondeados pierde precisión."),
        TEXT("El riesgo con aspirina fue cerca del 79,3 % del riesgo con placebo. Equivale a una reducción relativa del riesgo cercana al 20,7 %."),
        TEXT("Las odds comparan eventos con quienes no tuvieron ese evento. Una razón de 0,771 equivale a una reducción de las odds cercana al 23 %.")};
    m.Notas(TEXT("Qué significa la fila"),notas[o],
        TEXT("A qué pertenece el intervalo"),
        TEXT("El intervalo de confianza del 95 % acompaña a la reducción de las odds. No puede aplicarse directamente a la diferencia absoluta ni al riesgo relativo."),
        TEXT("Qué queda por evaluar"),
        TEXT("La aspirina también puede favorecer sangrados. Una sola cifra de beneficio de un ensayo histórico no basta para decidir un tratamiento individual."));
}

static void Intervalo(const FPagina& m,double a,double b,double punto,double y,uint32 color){
    m.Caja(a,y-1.5,b-a,3,color);
    m.Caja(a-1,y-8,2,16,color);
    m.Caja(b-1,y-8,2,16,color);
    m.Caja(punto-7,y-7,14,14,color);
}
static void Variante(const FPagina& m,int32 o){
    m.Titulo(TEXT("F2 contiene la información para fabricar protrombina"),TEXT("Una copia con el cambio"));
    if(o==0){
        m.Texto(35,165,854,TEXT("Asociación con trombosis venosa   /   Estudio de casos y controles"),13.,Tiza);
        m.Texto(35,207,248,TEXT("OR de 2,8"),24.,Acento,true);
        m.Texto(303,216,572,TEXT("Intervalo de confianza del 95 % de 1,4 a 5,6"),14.,Tinta,true);
        // En esta escala, duplicar la razón ocupa la misma distancia.
        auto pos=[](double valor){return 86.+193.*(1.+FMath::Log2(valor));};
        const double valores[]={.5,1.,2.,4.,8.};
        for(int32 i=0;i<5;++i){
            const double x=pos(valores[i]);
            m.Caja(x,287,1.5,78,i==1?Dorado:Regla);
            m.Texto(x-41,370,82,Dec(valores[i],i==0?1:0),12.,i==1?Dorado:Suave,true,1);
        }
        m.Caja(86,364,773,1,Regla);
        Intervalo(m,pos(1.4),pos(5.6),pos(2.8),325,Acento);
        m.Texto(98,266,362,TEXT("1 equivale a igualdad entre grupos"),11.7,Dorado,false,1);
        m.Texto(36,411,875,TEXT("Cada marca duplica la anterior. El cuadrado señala la estimación de Poort y cols."),12.8,Tiza);
        m.Texto(36,444,875,TEXT("La línea muestra el intervalo de confianza de la razón de odds (OR)."),12.8,Suave);
    }else{
        m.Texto(35,170,854,TEXT("Del ADN a la cantidad de proteína"),15.,Tinta,true);
        const TCHAR* nombres[]={TEXT("F2   /   20210G>A"),TEXT("ARN mensajero"),TEXT("Protrombina")};
        const TCHAR* datos[]={TEXT("Región no traducida"),TEXT("Extremo 3'"),TEXT("Cerca de un 30 % más")};
        const TCHAR* info[]={
            TEXT("La letra G cambia por A fuera de la secuencia que codifica los aminoácidos."),
            TEXT("El cambio favorece el procesamiento del extremo del mensaje que contiene la información del gen."),
            TEXT("En la mayoría de los portadores de una copia se observan concentraciones mayores que en controles sanos.")};
        for(int32 i=0;i<3;++i){
            const double y=220.+87.*i;
            m.Caja(35,y,4,74,i==2?Acento:Regla);
            m.Texto(54,y+6,260,nombres[i],14.,Acento,true);
            m.Texto(54,y+41,260,datos[i],12.7,Tiza);
            m.Par(321,y+6,568,info[i],12.5,Tiza,3);
        }
    }
    m.Dual(o,TEXT("Asociación observada"),TEXT("Mecanismo molecular"));
    m.Notas(o?TEXT("De precursor a enzima"):TEXT("Qué compara esta razón"),
        o?TEXT("Al activarse, la protrombina se convierte en trombina. Esta enzima transforma el fibrinógeno en fibrina, que ayuda a estabilizar el coágulo."):
            TEXT("Compara las odds de portar la variante en personas con trombosis y en controles. El 2,8 expresa asociación. No es una probabilidad del 2,8 %."),
        TEXT("Frecuencia de la variante"),
        TEXT("En las poblaciones generales de EE. UU. y Europa descritas en GeneReviews, entre 1,7 y 3 de cada 100 personas tienen una sola copia con la variante."),
        TEXT("Lo que la cifra no anticipa"),
        o?TEXT("Los valores de protrombina se solapan entre portadores y controles. Su concentración por sí sola no identifica la variante ni mide la viscosidad."):
            TEXT("La estimación abarca trombosis venosas. No da el riesgo para una vena abdominal concreta. Muchos portadores nunca desarrollan trombosis."));
}
static void Fluidos(const FPagina& m,int32 o){
    m.Titulo(o?TEXT("Una misma sangre, dos condiciones"):TEXT("Ingreso antes de la anticoagulación"),
        o?TEXT("Ejemplo publicado"):TEXT("Caso abdominal"));
    const TCHAR* filas0[]={TEXT("Hematocrito"),TEXT("Plaquetas")};
    const TCHAR* filas1[]={TEXT("0,1 por segundo"),TEXT("200 por segundo")};
    const TCHAR* valores0[]={TEXT("38,6 %"),TEXT("255 000 / µL")};
    const TCHAR* valores1[]={TEXT("60 cP"),TEXT("5 a 6 cP")};
    const TCHAR* rango0[]={TEXT("41 a 53 %"),TEXT("150 000 a 400 000 / µL")};
    const TCHAR* rango1[]={TEXT("Cizallamiento bajo"),TEXT("Cizallamiento alto")};
    m.Texto(52,174,260,o?TEXT("Tasa de cizallamiento"):TEXT("Medición"),12.7,Azul,true);
    m.Texto(327,174,230,o?TEXT("Viscosidad"):TEXT("Resultado"),12.7,Azul,true);
    m.Texto(583,174,315,o?TEXT("Condición"):TEXT("Referencia local"),12.7,Azul,true);
    for(int32 i=0;i<2;++i){
        const double y=218.+86.*i;
        m.Caja(35,y,876,74,i?Hoja:Alta);
        m.Texto(52,y+22,244,o?filas1[i]:filas0[i],14.5,Tiza,true);
        m.Texto(327,y+19,240,o?valores1[i]:valores0[i],17.,Acento,true);
        m.Texto(583,y+23,307,o?rango1[i]:rango0[i],14.,Tiza);
    }
    m.Caja(35,384,876,1,Regla);
    m.Par(51,407,840,o?
        TEXT("La tasa de cizallamiento indica cuánto cambia la velocidad entre capas vecinas del fluido. El centipoise (cP) es una unidad de viscosidad."):
        TEXT("El hematocrito estaba por debajo del intervalo del hospital. El recuento de plaquetas estaba dentro de ese intervalo. Ninguna de estas dos pruebas mide el flujo."),13.5,Tiza,3);
    m.Dual(o,TEXT("Datos del caso"),TEXT("Ejemplo físico independiente"));
    m.Notas(o?TEXT("Por qué cambia el resultado"):TEXT("Qué indica el hematocrito"),
        o?TEXT("A baja tasa de cizallamiento los glóbulos rojos pueden agruparse. A tasas mayores tienden a separarse y deformarse, lo que facilita el flujo."):
            TEXT("Si imaginamos 100 mL de sangre de esta muestra, los glóbulos rojos ocupan unos 38,6 mL. El hematocrito expresa esa fracción de volumen."),
        TEXT("Tres preguntas distintas"),
        TEXT("El hemograma cuenta células. La viscosidad describe resistencia al flujo. La trombofilia es una predisposición a formar trombos."),
        TEXT("Separar ejemplo y paciente"),
        TEXT("Los valores de viscosidad proceden de una revisión de física de la sangre. En el caso publicado no se midió la viscosidad."));
}

static void Seguimiento(const FPagina& m,FAstraCorteAbdomen& tc,const FLecturaVoz& l,int o){
    const auto foto=[&](int indice,double x,double y,double w,double h,double zoom){
        tc.ConsultaAxial(m.P,indice,m.Xp(x),m.Yp(y),w*m.U,h*m.U,zoom);
    };
    if(o==1){
        m.Caja(950.,408.,475.,159.,Hoja);
        m.Texto(970.,419.,438.,TEXT("Actividad anti-Xa con heparina    ·    UI/mL"),13.,Dorado,true);
        const double niveles[]={.52,.34,.94};
        const TCHAR* rotulos[]={TEXT("0,52"),TEXT("0,34"),TEXT("0,94")};
        for(int j=0;j<3;j++){
            const double y=456.+32.*j;
            m.Texto(970.,y,69.,TEXT("N.º ")+FString::FromInt(j+1),11.9,Suave);
            m.Caja(1037.,y+5.,261.,10.,Regla);
            m.Caja(1037.,y+5.,261.*niveles[j],10.,Azul);
            m.Texto(1314.,y-2.,87.,rotulos[j],12.3,Tinta,true);
        }
        return;
    }
    if(o==3){
        m.Caja(950.,90.,475.,309.,Hoja);
        m.Texto(970.,104.,432.,TEXT("Julio y noviembre    /    Dos TC axiales"),13.,Acento,true);
        for(int i=0;i<2;i++){
            const double x=964.+i*229.;
            foto(i,x,136.,217.,196.,1.71);
            m.Texto(x,336.,217.,i?TEXT("Control   ·   Fig. 2B"):TEXT("Ingreso   ·   Fig. 1B"),11.8,Tinta,true,1);
        }
        m.Texto(970.,370.,436.,TEXT("Ahmad y cols.  ·  CC BY 4.0  ·  Cortes a distinta altura"),11.6,Suave);
        return;
    }
    const bool antes=o==0;
    double zoom=1.42;
    if(l.Clave&&antes)zoom=1.+.72*Calma((l.Indice+l.Parte-.61)/1.23);
    if(l.Clave&&!antes)zoom=1.+.72*Calma(l.Parte*1.25);
    m.Caja(950.,249.,475.,319.,Hoja);
    foto(antes?0:1,962.,253.,279.,269.,zoom);
    m.Texto(1255.,258.,161.,antes?TEXT("Julio  ·  Fig. 1B"):TEXT("Nov.  ·  Fig. 2B"),12.4,Azul,true);
    m.Par(1255.,292.,157.,TEXT("TC axial con contraste"),12.5,Tinta,2);
    m.Par(1255.,361.,157.,TEXT("La flecha señala la región de la vena mesentérica superior."),12.7,Suave,6);
    m.Texto(964.,531.,449.,TEXT("Ahmad y cols.   ·   CC BY 4.0   ·   Recorte y guía de Astra"),11.7,Suave);
}


static void CasoAbdominal(const FPagina& m,int32 o){
    m.Titulo(TEXT("Trombosis venosa en una persona con F2 20210G>A"),TEXT("Seguimiento individual"));
    const TCHAR* fechas[]={TEXT("Julio de 2025"),TEXT("Julio y agosto"),TEXT("Noviembre"),TEXT("A los seis meses")};
    const TCHAR* sucesos[]={TEXT("Ingreso y tomografía con contraste"),TEXT("Heparina y después apixabán"),TEXT("Nueva tomografía con contraste"),TEXT("Seguimiento clínico")};
    const TCHAR* detalle[]={
        TEXT("Trombos no oclusivos en las venas mesentérica superior y esplénica."),
        TEXT("La actividad anti-Xa se midió durante la heparina hospitalaria."),
        TEXT("Desaparición de los dos trombos en las imágenes de control."),
        TEXT("Sin síntomas, recurrencia ni hemorragias comunicadas.")};
    for(int32 i=0;i<4;++i){
        const double y=162.+86.*i;
        m.Banda(i,o,y,76);
        m.Texto(55,y+23,174,fechas[i],12.9,i==o?Acento:Suave,true);
        m.Texto(246,y+9,648,sucesos[i],14.,Tinta,true);
        m.Texto(246,y+44,646,detalle[i],12.,Tiza);
    }
    m.Guiar(TEXT("Elegí una fecha. El estudio genético ya constaba antes de este episodio."));
    const TCHAR* detalle2[]={
        TEXT("El malestar abdominal y la saciedad precoz eran poco específicos. La tomografía permitió localizar los trombos. La vena porta seguía permeable."),
        TEXT("Con heparina no fraccionada se registraron 0,52, 0,34 y 0,94 UI/mL de actividad anti-Xa. No son concentraciones de apixabán."),
        TEXT("En la tomografía de control ya no se vieron los trombos descritos en julio. Las imágenes corresponden a dos momentos separados."),
        TEXT("El informe describe la evolución hasta este seguimiento. No permite estimar el riesgo de recurrencia durante los años siguientes.")};
    m.Notas(TEXT("Cómo leer esta fecha"),detalle2[o],
        TEXT("Qué hace el apixabán"),
        TEXT("Inhibe el factor Xa. Así se forma menos trombina y se limita la producción de fibrina. La inhibición de Xa no disuelve directamente el coágulo existente."),
        TEXT("Qué falta para atribuir el cambio"),
        TEXT("Solo conocemos la evolución tras una secuencia de tratamientos. Sin una comparación adecuada no se puede aislar el efecto del apixabán."));
}

struct FRama {
    const TCHAR* Nombre;
    int32 Eficacia,Seguridad,Primario,Perdidas,Secundario,Mayor,Compuesto;
};
constexpr FRama Ramas[]={
    {TEXT("Apixabán 2,5 mg"),840,840,32,13,14,2,27},
    {TEXT("Apixabán 5 mg"),813,811,34,20,14,1,35},
    {TEXT("Placebo"),829,826,96,19,73,4,22}
};
constexpr uint32 Colores[]={Acento,Azul,Dorado};
static void Eficacia(const FPagina& m,int32 o){
    m.Titulo(TEXT("Recurrencia venosa sintomática o muerte por cualquier causa"),TEXT("12 meses de estudio"));
    m.Texto(35,164,876,TEXT("2 486 personas asignadas al azar     /     2 482 en el análisis de eficacia     /     Doble ciego"),13.,Tiza);
    m.Texto(52,217,198,TEXT("Grupo del ensayo"),12.,Suave,true);
    m.Texto(271,217,155,TEXT("Total analizado"),12.,Suave,true);
    m.Texto(455,217,129,o?TEXT("Observados"):TEXT("Eventos"),12.,Suave,true,2);
    m.Texto(598,217,136,o?TEXT("Pérdidas"):TEXT("Riesgo"),12.,Suave,true,2);
    m.Texto(748,217,142,o?TEXT("Suma"):TEXT("0 a 15 %"),12.,Suave,true,2);
    for(int32 i=0;i<3;++i){
        const double y=250.+60.*i;
        const auto& a=Ramas[i];
        if(i%2==0)m.Caja(35,y,876,51,Alta);
        m.Texto(52,y+13,205,a.Nombre,14.,Colores[i],true);
        m.Texto(272,y+13,145,Dec(a.Eficacia,0),14.,Tiza);
        m.Texto(455,y+13,129,Dec(a.Primario-(o?a.Perdidas:0),0),14.,Tinta,true,2);
        m.Texto(598,y+13,136,o?Dec(a.Perdidas,0):Porc(a.Primario,a.Eficacia),14.,o?Dorado:Tinta,true,2);
        if(o)m.Texto(748,y+13,142,Dec(a.Primario,0),14.,Tinta,true,2);
        else{
            m.Caja(760,y+21,130,11,Regla);
            m.Caja(760,y+21,130.*a.Primario/a.Eficacia/.15,11,Colores[i]);
        }
    }
    m.Texto(35,452,876,o?
        TEXT("Ejemplo del primer grupo   /   19 eventos observados más 13 pérdidas dan 32 en el análisis."):
        TEXT("Se contó a cada participante una sola vez. Las cantidades de fármaco identifican los grupos."),12.8,Tiza);
    m.Dual(o,TEXT("Resultado primario"),TEXT("Cómo se sumaron las pérdidas"));
    m.Notas(TEXT("Quién entró al ensayo"),
        TEXT("Personas tratadas de 6 a 12 meses por trombosis venosa profunda o embolia pulmonar. Había incertidumbre sobre si convenía prolongar la anticoagulación."),
        TEXT("Por qué cambia la cuenta"),
        TEXT("En el análisis principal, cada persona perdida durante el seguimiento se contó como si hubiera tenido un evento. Es una decisión del análisis estadístico."),
        TEXT("La pregunta del ensayo"),
        TEXT("Se estudió la prevención extendida. No se evaluó si desaparece en una tomografía un trombo reciente de la vena mesentérica superior."));
}
struct FEfecto {double Centro,Inf,Sup;};
constexpr FEfecto Beneficio[2][2]={
    {{7.8,5.5,10.3},{7.4,4.8,10.0}},
    {{7.2,5.0,9.3},{7.0,4.9,9.1}}
};
constexpr FEfecto Sangrado[2][2]={
    {{.49,.09,2.64},{.25,.03,2.24}},
    {{1.20,.69,2.10},{1.62,.96,2.73}}
};
static void OtrosDesenlaces(const FPagina& m,int32 o){
    m.Boton(35,500,267,48,TEXT("Todas las muertes"),Op(0),o==0,12.8);
    m.Boton(311,500,296,48,TEXT("Muerte por tromboembolismo"),Op(1),o==1,12.8);
    m.Boton(616,500,295,48,TEXT("Separar las pérdidas"),Op(2),o==2,12.8);
}
static void CompararPerdidas(const FPagina& m){
    m.Titulo(TEXT("La misma recurrencia, dos maneras de contar"),TEXT("Registro a 12 meses"));
    m.Texto(35,160,874,TEXT("Cada fila cuenta personas con recurrencia sintomática o muerte según la causa indicada."),12.7,Suave);
    m.Texto(50,229,192,TEXT("Causa de muerte"),12.1,Azul,true);
    m.Texto(254,229,154,TEXT("¿Imputar?"),12.1,Azul,true);
    for(int32 j=0;j<3;++j){
        const double x=405.+164.*j;
        m.Texto(x,201,161,Ramas[j].Nombre,11.9,Colores[j],true,1);
        m.Texto(x,228,161,TEXT("n = ")+Dec(Ramas[j].Eficacia,0),12.1,Tiza,false,1);
    }
    for(int32 i=0;i<4;++i){
        const double y=258.+43.*i+(i>=2?8.:0.);
        const bool imputar=i<2,soloTev=i%2!=0;
        m.Caja(35,y,876,40,soloTev?Hoja:Alta);
        m.Caja(35,y,4,40,imputar?Dorado:Azul);
        m.Texto(50,y+8,196,soloTev?TEXT("Solo por TEV"):TEXT("Cualquier causa"),12.8,Tinta,true);
        m.Texto(254,y+8,138,imputar?TEXT("Sí"):TEXT("No"),12.8,Tiza);
        for(int32 j=0;j<3;++j){
            const auto& r=Ramas[j];
            const int32 n=(soloTev?r.Secundario:r.Primario-r.Perdidas)+(imputar?r.Perdidas:0);
            m.Texto(405.+164.*j,y+7,161,Dec(n,0),13.8,Colores[j],true,1);
        }
    }
    m.Texto(35,455,876,TEXT("TEV significa tromboembolismo venoso. Las cuatro filas describen los mismos tres grupos."),12.7,Tiza);
    OtrosDesenlaces(m,2);
    m.Notas(TEXT("Qué significa imputar"),
        TEXT("Es asignar un resultado cuando falta el dato. Aquí se contó cada pérdida como un evento. Se añadieron 13, 20 y 19 eventos, según el grupo."),
        TEXT("Para aislar la causa de muerte"),
        TEXT("Compará las dos primeras filas. En placebo hay 96 eventos con cualquier causa y 92 con muerte por TEV. El cambio de cuatro se repite al pasar de 77 a 73."),
        TEXT("Por qué no sumar las filas"),
        TEXT("Son análisis alternativos de las mismas personas. La diferencia entre 96 y 73 mezcla el cambio de desenlace y el tratamiento de los datos faltantes."));
}
static void Resultados(const FPagina& m,int32 o){
    if(o==2){CompararPerdidas(m);return;}
    m.Titulo(o?TEXT("Recurrencia o muerte por tromboembolismo venoso"):
        TEXT("Recurrencia o muerte por cualquier causa"),TEXT("Eficacia a 12 meses"));
    for(int32 i=0;i<3;++i){
        const auto& r=Ramas[i];
        const int32 casos=o?r.Secundario:r.Primario;
        const double x=35.+296.*i;
        m.Texto(x,161,275,r.Nombre,12.8,Colores[i],true);
        m.Texto(x,189,274,Cuenta(casos,r.Eficacia)+TEXT("   ·   ")+Porc(casos,r.Eficacia),15.,Tinta,true);
    }
    m.Caja(35,232,876,1,Regla);
    m.Texto(35,246,876,TEXT("Reducción absoluta frente a placebo   /   Puntos porcentuales e IC del 95 %"),13.6,Tinta,true);
    for(int32 i=0;i<5;++i){
        const double x=261.+i*97.;
        m.Caja(x,288,1.,100,i==0?Dorado:Regla);
        m.Texto(x-22,392,44,Dec(3.*i,0),11.6,i==0?Dorado:Suave,true,1);
    }
    for(int32 i=0;i<2;++i){
        const double y=311.+50.*i;
        const auto& v=Beneficio[o][i];
        const uint32 c=Colores[i];
        m.Texto(35,y-12,209,Ramas[i].Nombre,13.3,c,true);
        Intervalo(m,261.+v.Inf*97./3.,261.+v.Sup*97./3.,261.+v.Centro*97./3.,y,c);
        m.Texto(676,y-13,225,Dec(v.Centro)+TEXT("   (")+Dec(v.Inf)+TEXT(" a ")+Dec(v.Sup)+TEXT(")"),14.5,c,true,2);
    }
    m.Texto(35,441,876,TEXT("Cero indica riesgos iguales. A la derecha, el grupo con apixabán tuvo menos eventos."),12.8,Tiza);
    OtrosDesenlaces(m,o);
    m.Notas(o?TEXT("Desenlace secundario"):TEXT("Desenlace primario"),
        o?TEXT("Se cuentan las recurrencias y solo las muertes por tromboembolismo venoso. Esta tabla excluye los eventos imputados por pérdidas de seguimiento."):
          TEXT("Se contaron las recurrencias venosas sintomáticas, las muertes por cualquier causa y las pérdidas de seguimiento. Estas últimas se imputaron como eventos."),
        TEXT("Cómo se lee cada línea"),
        TEXT("El cuadrado es la diferencia estimada. La línea abarca su intervalo de confianza del 95 %. Ambas comparaciones usaron el mismo grupo placebo."),
        TEXT("Por qué no basta restar"),
        TEXT("Se muestran las diferencias del artículo. La resta de porcentajes redondeados puede dar cifras distintas. Estas comparaciones no ordenan las dos dosis entre sí."));
}
static void Seguridad(const FPagina& m,int32 o,bool guiada){
    m.Titulo(o?TEXT("Hemorragia mayor o no mayor clínicamente relevante"):TEXT("Hemorragia mayor"),
        TEXT("Seguridad   /   12 meses"));
    m.Texto(35,162,876,TEXT("2 477 participantes en el análisis de seguridad   ·   Comparación de cada grupo con placebo"),12.9,Tiza);
    m.Texto(53,213,189,TEXT("Grupo"),12.,Suave,true);
    m.Texto(267,213,179,TEXT("Eventos / total"),12.,Suave,true);
    m.Texto(419,213,119,TEXT("Riesgo"),12.,Suave,true,2);
    m.Texto(560,213,326,TEXT("Riesgo relativo (IC del 95 %)"),12.,Suave,true,2);
    for(int32 i=0;i<3;++i){
        const auto& r=Ramas[i];
        const int32 casos=o?r.Compuesto:r.Mayor;
        const double y=249.+59.*i;
        if(i%2==0)m.Caja(35,y,876,51,Alta);
        m.Texto(53,y+13,204,r.Nombre,13.9,Colores[i],true);
        m.Texto(267,y+13,139,Cuenta(casos,r.Seguridad),14.,Tinta,true);
        m.Texto(420,y+13,118,Porc(casos,r.Seguridad),14.,Tiza,false,2);
        if(i==2)m.Texto(565,y+13,321,TEXT("1,00   /   Referencia"),13.6,Suave,false,2);
        else{
            const auto& e=Sangrado[o][i];
            if(guiada){
                // Anclar la estimación y el intervalo por separado. El ancho de
                // la fuente elegida por Slate no desplaza la cifra fuera del foco.
                m.Texto(684,y+13,58,Dec(e.Centro,2),14.,Colores[i],true,2);
                m.Texto(762,y+13,124,TEXT("(")+Dec(e.Inf,2)+TEXT(" a ")+Dec(e.Sup,2)+TEXT(")"),14.,Colores[i],true,2);
            }else{
                m.Texto(565,y+13,321,Dec(e.Centro,2)+TEXT("   (")+Dec(e.Inf,2)+TEXT(" a ")+Dec(e.Sup,2)+TEXT(")"),14.,Colores[i],true,2);
            }
        }
    }
    m.Texto(35,446,875,o?
        TEXT("Este desenlace también cuenta hemorragias no mayores que tuvieron importancia clínica."):
        TEXT("En los tres grupos se observaron siete hemorragias mayores en total."),12.9,Tiza);
    m.Dual(o,TEXT("Solo hemorragia mayor"),TEXT("Mayor o no mayor relevante"));
    m.Notas(TEXT("Cambió el denominador"),
        TEXT("La seguridad se estudió en quienes recibieron al menos una dosis. Son 2 477 personas. La eficacia se analizó en 2 482. Cada tabla lleva sus propios totales."),
        TEXT("Qué significa cruzar el uno"),
        TEXT("Un riesgo relativo de 1 significa riesgos iguales. Los dos intervalos incluyen cifras menores y mayores que 1. Los datos dejan incertidumbre en ambas direcciones."),
        TEXT("Hasta dónde llega el ensayo"),
        TEXT("El estudio no demuestra igualdad de seguridad ni responde qué habría ocurrido en el caso abdominal sin tratamiento. Las poblaciones y los objetivos son distintos."));
}
} // namespace AstraClinicaEstudio

struct FAstraEstadoLectorClinico {
    int32 K=0,Opcion=0,Vista3D=0;
    bool Fuentes=false;
    double Frase=-1.;
    AstraClinicaEstudio::FLamina Lamina;
    FAstraCorteAbdomen TC;
};

FAstraEstadoLectorClinico& FAstraLectorClinico::Abrir(){
    if(!Estado)Estado=MakeShared<FAstraEstadoLectorClinico>();
    return *Estado;
}
int32 FAstraLectorClinico::PasoActual()const{return Estado?Estado->K:0;}
FString FAstraLectorClinico::Pregunta()const{return AstraClinicaEstudio::Hojas[PasoActual()].Titulo;}
FString FAstraLectorClinico::Seleccion()const{
    return AstraClinicaEstudio::Ind(PasoActual())+TEXT("   /   ")+Pregunta();
}
void FAstraLectorClinico::Etapa(int32 k){
    auto& e=Abrir();
    e.K=FMath::Clamp(k,0,Cantidad-1);e.Vista3D=0;
    e.Opcion=0;
    e.Fuentes=false;
    e.Frase=-1.;
}
void FAstraLectorClinico::Guiar(double fraseContinua){
    auto& e=Abrir();
    if(!FMath::IsFinite(fraseContinua)||fraseContinua<0.){Manual();return;}
    e.Frase=fraseContinua;
    if(e.K==7||e.K==11){
        const double f=fraseContinua;
        e.Vista3D=3+(e.K==7?(f<2.?0:f<3.?1:f<4.?2:f<6.?3:4):(f<4.?0:f<6.?1:f<7.?2:f<9.?3:4));
    }
    if(e.K>=4&&e.K<=6)e.Vista3D=fraseContinua>=(e.K==6?7.:9.)?1:0;
    const AstraClinicaEstudio::FLecturaVoz l(e.K,fraseContinua);
    e.Opcion=l.Opcion(e.K,e.Opcion);
}
void FAstraLectorClinico::Manual(){
    if(Estado)Estado->Frase=-1.;
}
bool FAstraLectorClinico::Orden(const FString& codigo,double /*fraccion*/){
    using namespace AstraClinicaEstudio;
    if(!codigo.StartsWith(TEXT("ver.cli.")))return false;
    const FString sub=codigo.Mid(8);
    auto& e=Abrir();
    if(sub==TEXT("anterior")){Etapa(e.K-1);return true;}
    if(sub==TEXT("siguiente")){Etapa(e.K+1);return true;}
    if(sub==TEXT("fuentes")){Manual();e.Fuentes=!e.Fuentes;return true;}
    for(int32 i=0;i<Cantidad;++i){
        if(sub==Paso(i)){Etapa(i);return true;}
    }
    if(e.Fuentes)return false;
    if(e.K==7||e.K==11){
        if(sub==TEXT("tabla")){Manual();e.Vista3D=2;return true;}
        for(int i=0;i<5;++i)if(sub==TEXT("modelo.")+FString::FromInt(i)){
            Manual();e.Vista3D=3+i;return true;
        }
    }
    if(e.K>=4&&e.K<=6&&(sub==TEXT("base3d")||sub==TEXT("control3d")||sub==TEXT("ambas"))){
        Manual();e.Vista3D=sub==TEXT("base3d")?0:sub==TEXT("control3d")?1:2;e.Opcion=0;return true;
    }
    if(sub==TEXT("reintentar")&&e.K>=4&&e.K<=6&&!e.Lamina.Lista){
        Manual();e.Lamina.Visitada=false;return true;
    }
    for(int32 i=0;i<Hojas[e.K].Opciones;++i){
        if(sub==Op(i)){Manual();e.Opcion=i;if(e.K==7||e.K==11)e.Vista3D=2;return true;}
    }
    return false;
}
bool FAstraLectorClinico::Rueda(double delta){
    if(!FMath::IsFinite(delta)||delta==0.)return false;
    Etapa(PasoActual()+(delta>0.?-1:1));
    return true;
}
void FAstraLectorClinico::Pintar(FAstraPintor& p,double x,double y,double ancho,double alto){
    using namespace AstraClinicaEstudio;
    if(!FMath::IsFinite(x)||!FMath::IsFinite(y)||!FMath::IsFinite(ancho)||!FMath::IsFinite(alto)||ancho<=0.||alto<=0.)return;
    auto& estado=Abrir();
    const int32 k=estado.K,o=estado.Opcion;
    const double u=FMath::Min(ancho/1440.,alto/680.);
    p.Caja(x,y,ancho,alto,Fondo);
    const FPagina m{p,x+.5*(ancho-1440.*u),y+.5*(alto-680.*u),u};
    const FLecturaVoz l(k,estado.Frase);
    Encabezado(m,k,estado.Fuentes,l.Clave&&!estado.Fuentes);
    if(estado.Fuentes){Bibliografia(m,k);return;}
    switch(k){
        case 0: Incidencia(m,o);break;
        case 1: Sospecha(m,o);break;
        case 2: Troponina(m,o);break;
        case 3: Criterios(m,o);break;
        case 4: case 5: case 6: Comparar(m,k,o,estado.Lamina,l);break;
        case 7: Aspirina(m,o);break;
        case 8: Isis(m,o);break;
        case 9: Metricas(m,o);break;
        case 10: Variante(m,o);break;
        case 11: Fluidos(m,o);break;
        case 12: CasoAbdominal(m,o);Seguimiento(m,estado.TC,l,o);break;
        case 13: Eficacia(m,o);break;
        case 14: Resultados(m,o);break;
        case 15: Seguridad(m,o,l.Clave!=nullptr);break;
        default: break;
    }
    if(k<4||k>6||estado.Lamina.Lista)LeerDato(m,k,l);
    if(k==7||k==11)m.Boton(1224,607,190,42,TEXT("Ver modelo"),TEXT("modelo.0"),true,12.);
    if(k>=4&&k<=6&&estado.Vista3D==2)m.Boton(1224,607,190,42,TEXT("Volver al modelo"),TEXT("base3d"),true,12.);
}

// Conservar las selecciones y la escala sin duplicar señales, mallas ni mapas.
TFunction<void(FAstraLectorClinico&)> FAstraLectorClinico::MemoriaDeLectura()const{
    if(!Estado)return {};
    const auto& previo=*Estado;
    return [
        valorK=previo.K,valor3D=previo.Vista3D,
        valorOpcion=previo.Opcion,
        valorFuentes=previo.Fuentes,
        valorFrase=previo.Frase
    ](FAstraLectorClinico& destino){
        auto& receptor=destino.Abrir();
        receptor.K=valorK;receptor.Vista3D=valor3D;
        receptor.Opcion=valorOpcion;
        receptor.Fuentes=valorFuentes;
        receptor.Frase=valorFrase;
    };
}

// La geografía de la arteria pertenece al atlas. Solo la imagen de la derecha es de la paciente.
bool FAstraLectorClinico::Par3D()const{
    if(!Estado||Estado->Fuentes)return false;
    if(Estado->K==7||Estado->K==11)return Estado->Vista3D>=3;
    return Estado->K>=4&&Estado->K<=6&&Estado->Vista3D<2;
}
bool FAstraLectorClinico::Control()const{return Estado&&Estado->Vista3D==1;}
double FAstraLectorClinico::Instante()const{
    if(!Estado)return -1.;
    if(Estado->Frase>=0.||Estado->Vista3D<3)return Estado->Frase;
    constexpr double enzima[]={.79,2.89,3.48,5.74,8.7},sangre[]={2.92,5.19,6.35,7.84,9.62};
    const int n=FMath::Clamp(Estado->Vista3D-3,0,4);
    return Estado->K==7?enzima[n]:sangre[n];
}
void FAstraLectorClinico::Pareja(FAstraPintor& p,double x,double y,double ancho,double alto,bool film){
    using namespace AstraClinicaEstudio;
    auto& e=Abrir();
    const int32 k=e.K,i=Control()?1:0;
    const FPagina m{p,x,y,1.};
    const FLecturaVoz l(k,e.Frase);
    const auto& r=Imagenes[k-4][i];
    const bool existe=e.Lamina.Cargar();
    m.Caja(0.,0.,ancho+23.,alto,Hoja);
    m.Caja(0.,0.,1.,alto,Regla);
    m.Texto(19.,12.,ancho-143.,k==4?TEXT("ANGIOGRAFÍA     /     FIG. 2"):k==5?TEXT("OCT     /     FIG. 2"):TEXT("RESONANCIA     /     FIG. 2"),11.7,Acento,true);
    if(!film)m.Boton(ancho-120.,6.,105.,33.,TEXT("Fuentes"),TEXT("fuentes"),false,11.);
    m.Texto(19.,42.,ancho-31.,r.Titulo,15.1,Tinta,true);
    const double libre=alto-(film?188.:249.);
    if(existe){
        // El relato dice «a la izquierda» y «a la derecha» al comparar los dos estudios.
        // Mantenemos ambos campos completos dentro del panel de la paciente en esas frases.
        const bool dos=l.Clave&&((k==6&&((l.Indice>=1&&l.Indice<=2)||l.Indice>=7))||
            (k!=6&&(l.Indice==3||l.Indice==9)));
        if(dos){
            const bool iguales=k==6&&(l.Indice==1||l.Indice>7);
            const double izq=(ancho-34.)*(iguales?.5:i?.377:.623),der=ancho-34.-izq;
            const double altura=FMath::Min(libre-48.,FMath::Max(izq,der));
            const double arriba=81.+.5*(libre-altura)+12.;
            for(int j=0;j<2;++j){
                const auto& ref=Imagenes[k-4][j];
                const double xp=j?28.+izq:16.,w=j?der:izq;
                const bool destaca=iguales||i==j;
                const FString nombre=FString::Chr(ref.Titulo[0])+FString(TEXT("    "))+FString(
                    k==6?(j?TEXT("Semana 6"):TEXT("Día 3")):(j?TEXT("Dos meses"):TEXT("Ingreso")));
                m.Caja(xp,arriba-39.,w,3.,destaca?Dorado:Regla);
                m.Texto(xp+4.,arriba-32.,w-8.,nombre,12.5,destaca?Dorado:Suave,true,1);
                CampoPublicado(m,k,j,xp,arriba,w,altura,e.Lamina,l,ref,destaca&&k==6?AumentoVoz(k,j,l,1.):1.);
                if(k==6)m.Texto(xp,arriba+altura+5.,w,j?TEXT("FE   58 %"):TEXT("FE   50 %"),13.,Tinta,true,1);
            }
        }else{
            const double z=AumentoVoz(k,i,l,e.Opcion==0?1.:(k==4?2.:k==5?1.35:1.7));
            CampoPublicado(m,k,i,16.,81.,ancho-22.,libre,e.Lamina,l,r,z);
        }
        if(!film)m.Accion(16.,81.,ancho-22.,libre,Op(e.Opcion==0?1:0));
    }else{
        m.Par(23.,131.,ancho-45.,TEXT("La imagen no está disponible. Comprobá el archivo de la figura 2 de Dhawan."),14.,Dorado,3);
        m.Boton(20.,240.,ancho-40.,45.,TEXT("Volver a cargar la figura"),TEXT("reintentar"));
    }
    const double pie=libre+92.;
    const TCHAR* ayuda[][2]={
        {TEXT("Seguí la columna de contraste hasta la flecha. El tramo más fino sigue comunicando con las ramas de abajo."),TEXT("Compará las ramas a ambos lados de la lesión. En esta otra proyección, el estrechamiento se ve menos marcado.")},
        {TEXT("La flecha superior apunta al trombo. La inferior señala la placa. El endotelio queda por debajo de la resolución de la OCT."),TEXT("Ya no se distingue el saliente de la primera imagen. El rótulo en inglés señala una superficie continua sobre la placa.")},
        {TEXT("Buscá la zona brillante señalada en la pared del ventrículo izquierdo. En el primer estudio ocupa todo el espesor local."),TEXT("En el estudio posterior el realce ocupa parte del espesor. La fracción de eyección se calcula a partir de los volúmenes.")}
    };
    if(l.Clave&&film){
        m.Texto(19.,pie,ancho-26.,l.Clave->Contexto,12.,Azul,true);
        m.Texto(19.,pie+24.,ancho-26.,l.Clave->Valor,14.5,Tinta,true);
    }else m.Par(19.,pie,ancho-32.,ayuda[k-4][i],12.4,Tiza,3);
    if(!film){
        const double w=(ancho-42.)*.25;
        m.Boton(16.,alto-84.,w,37.,k==6?TEXT("Día 3"):TEXT("Ingreso"),TEXT("base3d"),i==0);
        m.Boton(21.+w,alto-84.,w,37.,k==6?TEXT("Semana 6"):TEXT("Dos meses"),TEXT("control3d"),i==1);
        m.Boton(26.+w*2.,alto-84.,w,37.,TEXT("Comparar"),TEXT("ambas"));
        m.Boton(31.+w*3.,alto-84.,w,37.,e.Opcion?TEXT("Restaurar"):TEXT("Ampliar"),Op(e.Opcion?0:1),e.Opcion==1);
    }
    m.Texto(18.,alto-29.,ancho-29.,TEXT("Dhawan y cols.  ·  2022  ·  CC BY 4.0  ·  Recorte del caso publicado"),10.5,Suave);
}
