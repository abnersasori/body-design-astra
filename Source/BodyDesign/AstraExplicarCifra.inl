// El puntero permite leer sin cambiar de cámara, rebobinar ni alterar el cálculo.
namespace LecturaDeCifra {
using namespace TintaPuente;
struct Texto{
    FString Variable,Significado,Cuenta,Alcance;
};
static Texto Explicar(int i,const AstraEnlaceFisiologico::Lectura& r,bool falta){
    const auto& u=r.U;
    const auto& c=r.Ciclo;
    const FString origen=u.Acoplar?TEXT("Resultado del ciclo"):TEXT("Entrada del modelo");
    const FString delta=Num(u.Aorta,2)+TEXT(" − ")+Num(u.Venosa,2)+TEXT(" ≈ ")+Num(r.Gradiente,2)+TEXT(" mmHg");
    const FString suma=Num(c.MediaNativa,2)+TEXT(" + (")+Num(c.Media,2)+TEXT(") ≈ ")+Num(c.MediaLecho,2)+TEXT(" mL/min");
    const FString caudal=Num(u.Sistole,2)+TEXT(" mL × 75/min ÷ 1000 ≈ ")+Num(r.Gasto,2)+TEXT(" L/min");
    const FString art=Num(r.Pulmonar,2),aur=Num(u.Auricula,2),qp=Num(u.Acoplar?r.FlujoPulmonar:r.Gasto,2),rv=Num(r.ResistenciaPulmonar,2);
    const FString resistencia=TEXT("(")+art+TEXT(" − ")+aur+TEXT(") ÷ ")+qp+TEXT(" ≈ ")+rv+TEXT(" UW");
    const FString presion=aur+TEXT(" + ")+qp+TEXT(" × ")+rv+TEXT(" ≈ ")+art+TEXT(" mmHg");
    switch(i){
    case 0:return {TEXT("Arterial media   /   ")+origen,
        TEXT("La aorta alimenta la vía propia y contribuye a la presión de origen del injerto. También se usa para estimar el gradiente renal."),
        TEXT("Presión al comienzo del puente ≈ ")+Num(r.Rama.Presion,2)+TEXT(" mmHg"),
        TEXT("El mando de origen cambia la diferencia respecto a la aorta.")};
    case 1:return {TEXT("Radio local   /   Geometría"),
        TEXT("Una variación pequeña del radio cambia mucho la facilidad de paso en ese tramo. La unión también reparte el flujo entre las dos vías."),
        TEXT("Conductancia local ≈ ")+Num(100.*r.ConductanciaLocal,2)+TEXT(" % de la inicial"),
        TEXT("Tramo ideal. El caudal de todo el injerto no sigue esa misma proporción.")};
    case 2:return {TEXT("Venosa central   /   ")+origen,
        TEXT("Representa la presión de salida en el ejemplo renal. Con la entrada fija, una presión de salida mayor deja menos diferencia."),
        delta,TEXT("La presión venosa central aproxima la salida. Falta medir la respuesta renal.")};
    case 3:return {TEXT("Volumen por latido   /   ")+origen,
        TEXT("Es la cantidad expulsada en una contracción. Se expresa en mililitros. La fracción de eyección expresa un porcentaje."),
        caudal,TEXT("La frecuencia permanece en 75 latidos por minuto.")};
    case 4:return {TEXT("Aurícula izquierda   /   ")+origen,
        TEXT("Recibe las venas pulmonares. Para estudiar la circulación menor importa la diferencia entre la presión de entrada y la de salida."),
        u.Acoplar?resistencia:presion,u.Acoplar?TEXT("Del ciclo se deduce la resistencia. UW significa unidades Wood."):TEXT("Usamos una resistencia fija. El resultado es una presión media.")};
    case 5:return {TEXT("Coronaria nativa   /   Vía propia"),
        TEXT("Llega a la misma unión que el injerto. Al variar una rama, la otra puede cambiar aunque no hayas tocado su mando."),
        suma,TEXT("Aporte de la coronaria propia + aporte del injerto = total de la región.")};
    case 6:return {TEXT("Injerto   /   Caudal calculado"),
        TEXT("El modelo calcula la sangre que atraviesa el puente. La sonda representa una observación independiente de la suma regional."),
        suma,falta?TEXT("La sonda perdió el registro. El modelo sigue calculando el flujo."):TEXT("Una cifra negativa representa retorno durante el intervalo medido.")};
    case 7:return {TEXT("Entrada menos salida   /   Diferencia de presiones"),
        TEXT("Seguí la aorta hasta la arteria renal. En la salida, la vena renal comunica con la cava. Ambas presiones intervienen en la resta."),
        delta,TEXT("Se usan los valores internos antes de redondear.")};
    case 8:return {TEXT("Gasto cardíaco   /   Volumen por minuto"),
        TEXT("Cada contracción expulsa un volumen. Multiplicalo por los latidos de un minuto y dividí por mil para obtener litros."),
        caudal,TEXT("Las ramas coronarias son parte del reparto. Evitá sumarlas otra vez.")};
    case 9:return {TEXT("Salida y resistencia   /   Circulación pulmonar"),
        u.Acoplar?TEXT("El latido entrega la presión media pulmonar, la auricular y el caudal pulmonar. La diferencia dividida por ese caudal da la resistencia."):
            TEXT("Aquí fijamos la resistencia en 1,50 unidades Wood. El flujo pulmonar medio se supone igual al gasto calculado."),
        u.Acoplar?resistencia:presion,u.Acoplar?TEXT("Dos presiones en mmHg y flujo pulmonar en L/min."):TEXT("Una unidad Wood equivale a un mmHg por cada L/min.")};
    case 10:return {TEXT("Total de la región   /   Dos caminos"),
        TEXT("Sumá con su signo las dos contribuciones. La mamaria y la coronaria original comparten el lecho que recibe la sangre."),
        suma,TEXT("La sonda de flujo rodea el injerto. Solo registra esa rama.")};
    case 11:return {TEXT("Sensor del injerto   /   ")+FString(falta?TEXT("Registro ausente"):TEXT("Observación simulada")),
        falta?TEXT("Se cortó el registro, pero el circuito conserva sus condiciones. Recuperá la señal y compará la lectura en la misma fase."):
            TEXT("La sonda mide una vía. Compará ese flujo con la suma de ambas ramas y con los litros que el corazón expulsa cada minuto."),
        falta?FString(TEXT("Lectura desconocida")):TEXT("Caudal de esta rama ≈ ")+Num(c.Media,2)+TEXT(" mL/min"),
        falta?TEXT("Una lectura ausente difiere de un cero medido."):TEXT("Una sola medida admite varias explicaciones.")};
    case 12:return {TEXT("Gradiente renal   /   Aproximación"),
        TEXT("El modelo resta dos presiones. Para conocer el flujo y la filtración haría falta, entre otros datos, la respuesta de los vasos del riñón."),
        delta,TEXT("El resultado está en mmHg. No es una medida de función renal.")};
    case 13:return {TEXT("Aporte de oxígeno   /   Transporte sistémico"),
        TEXT("Multiplicá los litros de sangre por minuto por el oxígeno de cada litro. Distinguilo de lo que extrae un órgano."),
        Num(r.Gasto,2)+TEXT(" L/min × ")+Num(10.*AstraEnlaceFisiologico::Contenido)+TEXT(" mL/L ≈ ")+Num(r.Aporte,0)+TEXT(" mL de O₂/min"),
        TEXT("En esta práctica se mantiene fijo el contenido arterial de oxígeno.")};
    case 14:return {TEXT("Media arterial pulmonar   /   Circulación menor"),
        u.Acoplar?TEXT("El ciclo determina la presión a la entrada de los pulmones. Comparala con la de la aurícula y seguí la flecha hacia la resistencia."):
            TEXT("Sumamos a la presión de la aurícula izquierda el producto de la resistencia por el flujo. Acá la resistencia es una entrada fija."),
        u.Acoplar?resistencia:presion,u.Acoplar?TEXT("La presión de la arteria pulmonar se obtiene del ciclo."):TEXT("Es una presión vascular. El respirador mide en la vía aérea.")};
    default:return {};
    }
}
}

