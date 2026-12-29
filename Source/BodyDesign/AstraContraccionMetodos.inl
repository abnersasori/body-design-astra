// Segunda lectura del mismo encuadre. La pregunta cambia sin cambiar de órgano,
// muestra, escala ni posición. La firma remite a los datos o al método pertinente.
static FLecturaFibra MetodoFibra(int paso)
{
    switch(paso){
    case 1:return {TEXT("Ubicar el punto de partida"),
        TEXT("La malla conserva las coordenadas de músculos, huesos y vasos grandes. El marcador está dentro del gastrocnemio medial izquierdo."),
        TEXT("El acercamiento enlaza el atlas con un modelo de tejido. Las ramas pequeñas son una reconstrucción de la zona."),
        TEXT("BodyParts3D  ·  DBCLS  /  Atlas anatómico  ·  CC BY 4.0")};
    case 2:return {TEXT("Medir flujo y contenido"),
        TEXT("Se compara la cantidad de O₂ en el mismo volumen de sangre arterial y venosa. El caudal indica cuántos de esos volúmenes pasan por minuto."),
        TEXT("La resta da mililitros de O₂ por decilitro. Al multiplicar por decilitros por minuto solo quedan mililitros de O₂ por minuto."),
        TEXT("Principio de Fick  ·  NCBI Bookshelf NBK57139")};
    case 3:return {TEXT("Qué determina la dirección"),
        TEXT("Para la difusión se comparan presiones parciales de O₂. El número de Reynolds describe el régimen del flujo de sangre dentro del vaso."),
        TEXT("Con igual capacidad de difusión, el flujo neto de O₂ es proporcional a la diferencia de presión. Probá invertirla o igualar ambos lados."),
        TEXT("Difusión y flujo sanguíneo  ·  PMCID PMC6734072  /  NCBI Bookshelf NBK534265")};
    case 4:return {TEXT("De una señal a una presión"),
        TEXT("La resonancia detecta mioglobina sin oxígeno. El estudio supuso que a 3,2 mmHg la mitad de los sitios de unión están ocupados."),
        TEXT("Multiplicá 3,2 por la fracción ocupada y dividí por la fracción libre. Con aire, 3,2 × 0,49 / 0,51 da cerca de 3,1 mmHg."),
        TEXT("Richardson y cols.  ·  Cuádriceps humano  /  PMID 7560083")};
    case 5:return {TEXT("La energía depende del entorno"),
        TEXT("La energía libre de hidrólisis depende de la relación entre productos y reactivos. Mantenemos el pH, el magnesio y la temperatura fijos."),
        TEXT("Al aumentar ADP respecto de ATP, la reacción libera menos energía útil. El gráfico muestra el cambio respecto de un ejemplo de referencia."),
        TEXT("Energía libre  ·  NCBI Bookshelf NBK26894  /  PMCID PMC5334417")};
    case 6:return {TEXT("Rastrear el combustible"),
        TEXT("El intercambio de O₂ y CO₂ informa sobre los combustibles oxidados. Los trazadores estables distinguen moléculas que venían de la sangre."),
        TEXT("Al 65 % del máximo, durante dos horas cambió el aporte de los sustratos del plasma y de las reservas del músculo."),
        TEXT("Romijn y cols.  ·  Calorimetría y trazadores  /  PMID 8214047")};
    case 7:return {TEXT("Dos pruebas para GLUT4"),
        TEXT("La criomicroscopía permite reconstruir el transportador con citocalasina B. En otro ensayo se midió el paso de glucosa en presencia del inhibidor."),
        TEXT("La estructura localiza un sitio ocupado. La reducción del transporte se estableció comparando actividad con distintas condiciones."),
        TEXT("GLUT4  ·  Nature Communications 13, 2671  /  PDB 7WSM  ·  EMD-32760")};
    case 8:return {TEXT("Qué muestra el cristal"),
        TEXT("Al difractarse en un cristal, los rayos X producen un patrón. Con ese patrón y un modelo se reconstruye la distribución de electrones."),
        TEXT("En 2NZT se distinguen glucosa y glucosa 6-fosfato. Su posición orienta la lectura del sitio. La transferencia se anima por separado."),
        TEXT("Hexoquinasa II humana  ·  PDB 2NZT")};
    case 146:return {TEXT("El momento del calcio"),
        TEXT("Katz y Miledi relacionaron la disponibilidad de calcio alrededor del terminal nervioso con el momento de la señal registrada en la fibra."),
        TEXT("El cambio en la placa motora permitió inferir la liberación de acetilcolina. Es una lectura indirecta del terminal nervioso."),
        TEXT("Katz y Miledi  ·  Journal of Physiology, 1967  /  PMID 6040160")};
    case 147:return {TEXT("El poro y la corriente"),
        TEXT("La criomicroscopía reconstruye el receptor humano en reposo. Los registros eléctricos muestran por separado la apertura de canales."),
        TEXT("Ubicá las cinco subunidades. La corriente durante la respuesta depende de los iones disponibles y del voltaje de la membrana."),
        TEXT("Receptor muscular  ·  PDB 10VS  /  NCBI Bookshelf NBK28127")};
    case 148:return {TEXT("Leer un registro eléctrico"),
        TEXT("En un registro de voltaje se sigue el cambio local de la placa y se busca un impulso que se propague a otra zona de la fibra."),
        TEXT("El receptor activado por acetilcolina inicia el cambio local. Los canales de sodio sensibles al voltaje permiten propagarlo."),
        TEXT("Transmisión neuromuscular  ·  NCBI Bookshelf NBK28127")};
    case 149:return {TEXT("Distinguir tres espacios"),
        TEXT("En cortes de microscopía electrónica se reconocen el túbulo central y las dos cisternas vecinas. Primero seguí cada membrana por separado."),
        TEXT("La imagen revela proximidad. Para averiguar en qué dirección viaja la señal se comparan el voltaje y la liberación de calcio."),
        TEXT("Acoplamiento muscular  ·  PMCID PMC5425715  /  PMCID PMC5330888")};
    case 150:return {TEXT("Relacionar voltaje y calcio"),
        TEXT("Si la membrana se despolariza, cambia el sensor Cav1.1. Los registros de calcio permiten seguir la respuesta del retículo."),
        TEXT("En músculo esquelético el sensor puede activar la liberación de calcio aunque por el propio Cav1.1 entre muy poco."),
        TEXT("Cav1.1 y RyR1  ·  PMCID PMC5330888  /  PMCID PMC5425715")};
    case 151:return {TEXT("Leer la señal de luz"),
        TEXT("El eje horizontal ordena los instantes. La altura representa el brillo relativo de la aequorina. Buscá el ascenso, el máximo y el descenso."),
        TEXT("La curva reproduce la idea del experimento. La conversión de luz en calcio libre depende de la respuesta del indicador."),
        TEXT("Blinks, Rüdel y Taylor  ·  Fibras de anfibio  /  PMID 306438")};
    case 152:case 162:return {TEXT("Comparar dos estados"),
        TEXT("Se estudiaron cristales de troponina esquelética con calcio y sin él. La resolución alcanzada fue de 3 Å y 7 Å, respectivamente."),
        TEXT("El modelo 1YTZ muestra el estado activado. La resolución distinta limita cuánto detalle se puede comparar entre estados."),
        TEXT("Vinogradova y cols.  ·  PDB 1YTZ  /  PMCID PMC555973")};
    case 153:return {TEXT("Calibrar la regla"),
        TEXT("En la escala de la figura, diez micrómetros abarcan 93 píxeles. Multiplicá la separación en píxeles por 10 y dividí por 93."),
        TEXT("Diez intervalos requieren once marcas. Dividí el largo medido por la cantidad de intervalos para hallar la separación media."),
        TEXT("Moo y Herzog  ·  2018  /  Fig. 1C, recorte y regla  ·  CC BY 4.0")};
    case 154:return {TEXT("Ver dónde encaja el ATP"),
        TEXT("La estructura 1FMW ubica ATP con magnesio en una miosina de Dictyostelium. La estructura 8EFI muestra miosina humana unida a actina."),
        TEXT("Se alinearon regiones equivalentes de proteínas distintas. El contraste explica la posición del sitio y sus posibles efectos a distancia."),
        TEXT("Miosina  ·  PDB 1FMW y 8EFI  /  PMCID PMC6514470")};
    case 155:return {TEXT("Seguir la palanca"),
        TEXT("La criomicroscopía distingue una cabeza humana en posición previa al golpe de fuerza. El modelo de referencia es 37PY."),
        TEXT("Al alinear la región motora, se destaca cuánto cambia la orientación de la palanca. Los tiempos del modelo son ilustrativos."),
        TEXT("Cabeza de miosina humana  ·  PDB 37PY")};
    case 156:return {TEXT("Una unión en dos estados"),
        TEXT("Compará el complejo con ADP, 8EFH, con el estado de rigor, 8EFI. Se usa la actina como referencia espacial."),
        TEXT("La superposición de estructuras muestra diferencias de posición. Las fuerzas se investigan con instrumentos mecánicos."),
        TEXT("Actina y miosina  ·  PDB 8EFH y 8EFI")};
    case 157:return {TEXT("Comparar dos instantes"),
        TEXT("La microscopía de segundo armónico revela bandas A. En la región distal se comparan una fila en reposo y otra durante la activación."),
        TEXT("Las filas muestrean una región. Pueden incluir sarcómeros distintos. La regla horizontal también depende de la inclinación de cada banda."),
        TEXT("Moo y Herzog  ·  2018  /  Fig. 1C, recorte y regla  ·  CC BY 4.0")};
    case 158:case 159:return {TEXT("Separar longitud y tensión"),
        TEXT("Gordon, Huxley y Julian compararon tensión a varias longitudes de sarcómero en fibras de rana. La zona estudiada debía mantener su longitud."),
        TEXT("En el gráfico la altura representa contacto calculado. La franja verde señala dónde se midió la tensión máxima durante el estudio."),
        TEXT("Longitud y tensión isométrica  ·  1966  /  PMID 5921536")};
    case 160:return {TEXT("Medir una sola cabeza"),
        TEXT("Una trampa óptica mide el desplazamiento de una esfera. Tras calibrar la rigidez de la trampa se puede estimar la fuerza."),
        TEXT("Finer y su equipo observaron pasos medios de 11 nm con poca carga. En condiciones isométricas midieron fuerzas de 3 a 4 pN."),
        TEXT("Finer, Simmons y Spudich  ·  Nature 368, 1994  /  PMID 8139653")};
    case 161:return {TEXT("Dos sitios para calcio"),
        TEXT("La cristalografía de SERCA1 permitió situar dos iones de calcio dentro de la región de membrana. Buscá ambos sitios en el modelo."),
        TEXT("Para saber cuántos iones mueve la bomba por ATP hay que comparar también el calcio transportado y el ATP utilizado."),
        TEXT("Bomba de calcio de conejo  ·  PDB 1SU4  /  PMID 10864315")};
    case 163:case 164:case 168:return {TEXT("Reconocer la fosfocreatina"),
        TEXT("En la espectroscopia de fósforo 31 aparecen señales separadas de fosfocreatina, fosfato inorgánico y los tres fosfatos del ATP."),
        TEXT("El área de la señal de fosfocreatina permite seguir su recuperación. El número de partículas de la recreación es ilustrativo."),
        TEXT("Espectroscopia muscular  ·  PMID 10368368  /  PMCID PMC5005269")};
    case 165:return {TEXT("Medir el consumo de oxígeno"),
        TEXT("La respirometría sigue la concentración de O₂ en el tiempo. En una cámara cerrada, una caída más rápida indica mayor consumo."),
        TEXT("Se corrige la señal de fondo. La medida corresponde al conjunto estudiado. Atribuir el cambio al complejo IV exige otras pruebas."),
        TEXT("Respirometría  ·  PMCID PMC4630003  /  Estructura PDB 5Z62")};
    case 166:return {TEXT("Una señal compartida"),
        TEXT("La fluorescencia de NAD(P)H se usó para estudiar el metabolismo de fibras musculares de anfibio con distinta disponibilidad de oxígeno."),
        TEXT("NADH y NADPH tienen espectros muy parecidos. La intensidad de la luz, por sí sola, deja dudas sobre la contribución de cada uno."),
        TEXT("Fluorescencia muscular  ·  PMID 15591295  /  PMCID PMC8367293")};
    case 167:return {TEXT("Leer una reacción reversible"),
        TEXT("Medir lactato en una muestra informa sobre su concentración. En cada instante se pueden formar y consumir moléculas al mismo tiempo."),
        TEXT("Para interpretar un aumento interesa el balance entre producción, consumo y transporte. La oxigenación se evalúa por separado."),
        TEXT("Lactato  ·  PMID 32358865  /  NCBI Bookshelf NBK557536")};
    case 169:case 170:case 171:return {TEXT("Cómo se calcula la curva"),
        TEXT("Se sigue la señal de PCr durante la recuperación. Una curva exponencial aproxima qué parte de la reserva que faltaba se ha recuperado."),
        TEXT("La fracción recuperada es 1 − exp(−t/τ). Cuando t coincide con τ llega al 63,2 %. La tabla informa la media de τ y su error estándar."),
        paso==169?TEXT("Haseler y cols.  ·  1999  /  PMID 10368368"):TEXT("Haseler y cols.  ·  2004  /  PMID 15133010")};
    case 172:return {TEXT("Comparar extracción y caudal"),
        TEXT("El contenido arterial se mantiene en 18 mL de O₂ por decilitro. El contenido venoso indica cuánto vuelve de esta región."),
        TEXT("Con un flujo de 250 mL/min y una diferencia de 6 mL/dL se utilizan 15 mL/min. La mitad del caudal y el doble de diferencia dan lo mismo."),
        TEXT("Ejemplo de Fick  ·  NCBI Bookshelf NBK57139")};
    case 173:return {TEXT("Separar entrega y uso"),
        TEXT("En una prueba de esfuerzo se puede comparar el oxígeno consumido con la respuesta de la circulación. El dato refleja muchos músculos y órganos."),
        TEXT("La vista del complejo IV muestra un posible punto de limitación. Para localizar un defecto se necesitan pruebas específicas."),
        TEXT("Respuesta al ejercicio  ·  PMID 12538407  /  PDB 5Z62")};
    case 174:return {TEXT("Leer puntos e intervalos"),
        TEXT("Se comparó la diferencia arteriovenosa sistémica durante ejercicio máximo. El intervalo reúne valores observados en las 40 personas con miopatía."),
        TEXT("Probá ubicar la media del grupo de comparación. Como cae dentro del intervalo de pacientes, un único valor es insuficiente para clasificarlos."),
        TEXT("Taivassalo y cols.  ·  2003  /  PMID 12538407")};
    case 175:return {TEXT("Qué explica una cifra"),
        TEXT("La capacidad de ejercicio depende de la llegada y del uso del oxígeno. El control de flujo ofrece dos ejemplos con igual consumo calculado."),
        TEXT("La historia clínica y las pruebas complementarias ayudan a decidir qué mecanismos estudiar. La cifra del ejemplo es local."),
        TEXT("Enfermedades mitocondriales  ·  PMID 40177789")};
    case 176:return {TEXT("Buscar la causa de la deficiencia"),
        TEXT("La cromatografía separa compuestos de una muestra y permite cuantificar la coenzima Q10. Los estudios genéticos ayudan a identificar la causa."),
        TEXT("En el complejo II mostrado se localizó una quinona de cadena corta. Esa estructura describe un sitio, sin medir la reserva celular de Q10."),
        TEXT("Coenzima Q10  ·  PMCID PMC3639472  /  GeneReviews NBK410087")};
    case 177:return {TEXT("Seguir una respuesta clínica"),
        TEXT("Una vez identificada la causa, el seguimiento compara la función de los órganos afectados con la situación previa al tratamiento."),
        TEXT("La evolución puede ser distinta entre síntomas e individuos. Una mejoría parcial se describe precisando qué función cambió."),
        TEXT("Deficiencia primaria de Q10  ·  GeneReviews NBK410087  /  PMID 35985679")};
    case 178:return {TEXT("Por qué se divide por 89"),
        TEXT("De 303 personas descritas, 214 quedaron fuera del análisis de respuesta por falta de información suficiente sobre el tratamiento o su efecto."),
        TEXT("24 / 89 = 27 % al redondear. El denominador incluye solo casos evaluables. Faltan datos para asignar un resultado a los otros 214."),
        TEXT("Revisión sistemática  ·  2022  /  PMID 35985679")};
    case 179:return {TEXT("Evaluar lo que cambia"),
        TEXT("El seguimiento registra qué actividades puede hacer la persona y qué apoyo necesita. Importa reconocer qué otras funciones están afectadas."),
        TEXT("Las prioridades se eligen según el cuadro y se vuelven a valorar con el equipo clínico. La fuerza es una de varias dimensiones."),
        TEXT("NINDS  ·  Trastornos mitocondriales")};
    case 180:return {TEXT("Unir tres mediciones"),
        TEXT("El balance de sangre estima el consumo local de O₂. La espectroscopia sigue la reposición de fosfocreatina. Un sensor registra la fuerza."),
        TEXT("Cada instrumento mide una variable distinta. Identificar la región y el momento de cada registro permite comparar los resultados."),
        TEXT("Ejercicio y músculo  ·  NCBI Bookshelf NBK57139  /  PMID 10368368 y 5921536")};
    default:return TextoPaso(paso);
    }
}
