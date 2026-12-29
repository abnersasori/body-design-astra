// Relato de apoyo del panel. Las coordenadas, las escalas locales y los pasos
// son independientes del orden de capítulos que se muestre al estudiante.
struct FLecturaFibra
{
    const TCHAR* Titulo;
    const TCHAR* Accion;
    const TCHAR* Criterio;
    const TCHAR* Firma;
};
static FLecturaFibra TextoPaso(const int paso)
{
    switch(paso){
    case 1:return {TEXT("De la pantorrilla a una fibra"),
        TEXT("El círculo marca un punto del gastrocnemio. El corte revela los vasos. Seguí los haces hasta distinguir la fibra que recibe el oxígeno."),
        TEXT("En el atlas se localizaron los vasos grandes. A partir de las ramas finas se muestra una reconstrucción ilustrativa."),
        TEXT("BodyParts3D  ·  DBCLS  /  NCBI Bookshelf NBK57139")};
    case 2:return {TEXT("¿Cuánto oxígeno queda en el músculo?"),
        TEXT("Restá lo que sale por las venas de lo que entra por las arterias. El resultado estima el consumo de una región en estado estable."),
        TEXT("Cada 100 mL de sangre forman un decilitro. Dividí el flujo por 100 antes de multiplicar por la diferencia de contenido."),
        TEXT("Principio de Fick  ·  NCBI Bookshelf NBK57139")};
    case 3:return {TEXT("Del glóbulo rojo al músculo"),
        TEXT("El oxígeno disuelto cruza el endotelio, el espacio entre células y la membrana muscular. Puede moverse en ambos sentidos."),
        TEXT("La dirección neta favorece la presión parcial menor. Con presiones iguales sigue habiendo movimiento molecular."),
        TEXT("Difusión  ·  Ejemplo con dos compartimentos")};
    case 4:return {TEXT("La mioglobina da una pista"),
        TEXT("En seis hombres se combinó la señal de mioglobina por resonancia de protón con datos arteriales y venosos durante ejercicio del muslo."),
        TEXT("La presión intracelular se estimó a partir de la señal. La presión capilar media también se calculó. Se comparan promedios."),
        TEXT("Richardson y cols.  ·  1995  /  PMID 7560083")};
    case 5:return {TEXT("Cómo se usa el ATP"),
        TEXT("Seguí el grupo fosfato del extremo. Al reaccionar el ATP con agua se forman ADP y fosfato inorgánico, abreviado Pi."),
        TEXT("Una proteína puede acoplar la reacción completa a un cambio de forma. El balance energético depende de las condiciones celulares."),
        TEXT("Hidrólisis  ·  OpenStax Biology 2e, 6.4")};
    case 6:return {TEXT("Dos combustibles para una misma tarea"),
        TEXT("En cinco deportistas se usaron trazadores estables y calorimetría indirecta. La intensidad y el tiempo de ejercicio cambiaron la mezcla."),
        TEXT("Los porcentajes indican intensidad relativa al consumo máximo de oxígeno. El brillo solo destaca una ruta."),
        TEXT("Romijn y cols.  ·  1993  /  PMID 8214047")};
    case 7:return {TEXT("La entrada de la glucosa"),
        TEXT("Una vesícula se incorpora a la membrana y deja allí transportadores GLUT4. Cada uno ofrece acceso por una cara y después por la otra."),
        TEXT("El transporte facilitado sigue el gradiente de glucosa libre. La cantidad de GLUT4 en la superficie influye en la capacidad de paso."),
        TEXT("Captación muscular de glucosa  ·  PMCID PMC6835691")};
    case 8:return {TEXT("Una inversión al entrar"),
        TEXT("La hexoquinasa transfiere el fosfato terminal del ATP a la glucosa. El producto es glucosa 6-fosfato, abreviada G6P."),
        TEXT("Al transformar la glucosa libre en G6P se ayuda a conservar una diferencia de concentración que favorece nuevas entradas."),
        TEXT("Glucólisis  ·  OpenStax Biology, 7.2")};
    case 146:return {TEXT("Una señal llega al nervio"),
        TEXT("La terminal nerviosa está encima de la fibra. El cambio de voltaje abre canales y el calcio del exterior entra en la terminal."),
        TEXT("Este primer calcio ayuda a liberar el mensajero químico. Dentro de la fibra hay otro depósito de calcio, que se activa después."),
        TEXT("Unión neuromuscular  ·  NCBI Bookshelf NBK537139")};
    case 147:return {TEXT("El mensaje cruza la hendidura"),
        TEXT("Una vesícula se fusiona con el terminal. La acetilcolina se une al receptor de la fibra muscular y abre un poro permeable a cationes."),
        TEXT("En reposo, la entrada de carga positiva supera a la salida. El voltaje de esa zona de la membrana se vuelve menos negativo."),
        TEXT("Placa motora  ·  OpenStax Anatomy and Physiology 2e, 10.3")};
    case 148:return {TEXT("Del cambio local al impulso"),
        TEXT("El receptor de acetilcolina inicia la señal. Al alcanzar el umbral, otros canales se abren en respuesta al voltaje y la señal se propaga."),
        TEXT("El umbral se representa a media altura. El gráfico es cualitativo. El control permite probar una señal inicial más débil."),
        TEXT("Excitación de la fibra  ·  NCBI Bookshelf NBK537139")};
    case 149:return {TEXT("Un camino al interior"),
        TEXT("Seguí la membrana azul cuando se pliega hacia el centro. El canal que se forma, llamado túbulo T, mantiene comunicación con el exterior."),
        TEXT("Una tríada reúne el túbulo T y dos cisternas del retículo sarcoplásmico. Los tres espacios conservan paredes separadas."),
        TEXT("Tríada muscular  ·  PMCID PMC5425715")};
    case 150:return {TEXT("El sensor abre otro canal"),
        TEXT("El sensor Cav1.1 responde al voltaje del túbulo T. Cambia de conformación y favorece que se abra RyR1, el canal del retículo."),
        TEXT("El calcio almacenado sale hacia el citosol. La secuencia esquematiza el acoplamiento del músculo esquelético."),
        TEXT("Excitación y contracción  ·  PMCID PMC5425715")};
    case 151:return {TEXT("¿Qué revela un destello?"),
        TEXT("En fibras de rana y sapo, la aequorina emitió luz en respuesta al calcio. La señal permitió estudiar el momento de su liberación."),
        TEXT("El brillo depende de la proteína indicadora y del calcio. Para convertirlo en concentración se necesita una calibración."),
        TEXT("Blinks y cols.  ·  1978  /  PMID 306438")};
    case 152:return {TEXT("Queda libre el sitio de contacto"),
        TEXT("Al unirse calcio a la troponina C, se reorganiza el conjunto regulador. Seguí la hebra de tropomiosina que se mueve sobre la actina."),
        TEXT("Ese cambio permite que las cabezas de miosina se unan. El ATP y la carga mecánica también intervienen en lo que ocurre después."),
        TEXT("Regulación del filamento fino  ·  OpenStax A&P 2e, 10.3")};
    case 153:return {TEXT("Una unidad que se repite"),
        TEXT("A la izquierda, cada sarcómero va de un disco Z al siguiente. En la imagen de abajo se midió la separación entre centros de bandas A."),
        TEXT("La microscopía de segundo armónico revela bandas brillantes en el tibial anterior de un ratón. La distancia marcada es horizontal."),
        TEXT("Moo y Herzog  ·  2018  /  Fig. 1C, recorte y regla  ·  CC BY 4.0")};
    case 154:return {TEXT("La llave para soltar la actina"),
        TEXT("Buscá el bolsillo de la miosina que reconoce ATP. Al unirse el nucleótido cambia también una superficie que está lejos del bolsillo."),
        TEXT("Se comparan modelos de miosina. El encaje de ATP se ilustra a partir de una estructura de Dictyostelium, un organismo unicelular."),
        TEXT("Miosina  ·  PDB 8EFI y 1FMW  /  PMCID PMC6514470")};
    case 155:return {TEXT("La palanca se prepara"),
        TEXT("Cuando la cabeza se separa, el ATP se hidroliza. Los productos ADP y fosfato permanecen unidos durante el cambio de orientación."),
        TEXT("Las posiciones de referencia se estudiaron por separado. La trayectoria entre ellas es una recreación ampliada en el tiempo."),
        TEXT("Motor previo al golpe  ·  PDB 37PY  /  PMCID PMC6514470")};
    case 156:return {TEXT("Una rotación produce tensión"),
        TEXT("Seguí la palanca al restablecerse el contacto con la actina. La orientación inicial sirve de referencia para ver cuánto se desplaza."),
        TEXT("El movimiento relativo de los filamentos depende de la carga. Si se fija la longitud, el músculo puede ejercer tensión sin acortarse."),
        TEXT("Complejo con ADP y estado de rigor  ·  PDB 8EFH y 8EFI")};
    case 157:return {TEXT("Se acercan los extremos"),
        TEXT("Seguí los puntos verdes en los discos Z. Las bandas de miosina conservan su longitud mientras la actina se desliza hacia el centro."),
        TEXT("Las tomas de ratón muestran dos instantes de la región distal. Los ejemplos de sarcómero del modelo tienen su propia escala."),
        TEXT("Moo y Herzog  ·  2018  /  Fig. 1C, recorte y regla  ·  CC BY 4.0")};
    case 158:return {TEXT("Mantener fija la longitud"),
        TEXT("En fibras de rana se eligieron distintas longitudes y se midió la tensión durante la activación. Cada posición representa otro ensayo."),
        TEXT("Este cálculo geométrico estima la superposición en medio sarcómero. La fuerza de cada ensayo se obtuvo con un sensor."),
        TEXT("Gordon, Huxley y Julian  ·  1966  /  PMID 5921536")};
    case 159:return {TEXT("Cuánto se superponen los filamentos"),
        TEXT("La franja marca el intervalo de fuerza máxima publicado para esas fibras. Hacia la derecha quedan menos regiones de contacto."),
        TEXT("La curva indica longitud de superposición del modelo. La tensión también depende de cuántas cabezas se unen y de su estado."),
        TEXT("Gordon, Huxley y Julian  ·  1966  /  PMID 5921536")};
    case 160:return {TEXT("Muchas cabezas, distintos tiempos"),
        TEXT("Una cabeza se suelta al captar otro ATP. En ese instante otras siguen unidas, de modo que el conjunto puede sostener la tensión."),
        TEXT("Las pinzas ópticas miden el desplazamiento de pequeñas esferas y, tras calibrarlas, permiten estimar la fuerza de una sola molécula."),
        TEXT("Finer, Simmons y Spudich  ·  Nature 368, 1994")};
    case 161:return {TEXT("Relajarse también cuesta ATP"),
        TEXT("La bomba SERCA transporta calcio hacia el interior del retículo. Un ciclo acoplado puede devolver dos iones por cada ATP hidrolizado."),
        TEXT("El calcio se mueve hacia el lado donde ya está más concentrado. El cambio de orientación de la proteína exige energía."),
        TEXT("Transporte activo del retículo  ·  PDB 1SU4  /  PMCID PMC5425715")};
    case 162:return {TEXT("Se retira la señal"),
        TEXT("Al caer la concentración de calcio libre, parte del calcio sale de la troponina. La tropomiosina vuelve a limitar el contacto con actina."),
        TEXT("El retorno del calcio al depósito y la separación de las cabezas de miosina contribuyen a la relajación."),
        TEXT("Relajación muscular  ·  OpenStax A&P 2e, 10.3")};
    case 163:return {TEXT("Una reserva cubre la diferencia"),
        TEXT("La fosfocreatina, abreviada PCr, transfiere un grupo fosfato al ADP por acción de la creatina quinasa. Así se forma otro ATP."),
        TEXT("La transferencia es reversible. Su dirección depende de las cantidades disponibles de los reactivos y de los productos."),
        TEXT("Creatina quinasa  ·  PDB 1I0E  /  PMCID PMC3129826")};
    case 164:return {TEXT("La reserva revela el esfuerzo"),
        TEXT("En el inicio del ejercicio, el uso de ATP puede aumentar antes de que se acelere la respiración. La reserva de PCr ayuda a cubrir ese lapso."),
        TEXT("Compará cómo se conserva el ATP mientras disminuye la PCr. El gráfico ilustra tendencias en unidades relativas."),
        TEXT("Fosfocreatina muscular  ·  PMCID PMC3129826")};
    case 165:return {TEXT("El destino final de los electrones"),
        TEXT("El complejo IV recibe electrones del citocromo c. Allí el oxígeno y los protones participan en la formación de agua."),
        TEXT("Si falta oxígeno puede frenarse la transferencia. La ecuación muestra la reacción de reducción, sin contar los protones bombeados."),
        TEXT("Respiración  ·  PDB 5Z62  /  NCBI Bookshelf NBK553175")};
    case 166:return {TEXT("Un efecto hacia atrás"),
        TEXT("Al oxidarse el NADH en el complejo I se regenera NAD⁺ en la matriz. Si se frena la cadena también puede disminuir esta regeneración."),
        TEXT("El NAD⁺ acepta electrones en otras reacciones. Parte de la limitación llega así al ciclo del ácido cítrico."),
        TEXT("Metabolismo de la matriz  ·  NCBI Bookshelf NBK546695")};
    case 167:return {TEXT("Otro destino para el piruvato"),
        TEXT("En el citosol, la lactato deshidrogenasa transfiere un hidruro del NADH al piruvato. Aparecen lactato y NAD⁺."),
        TEXT("El NAD⁺ regenerado permite continuar la glucólisis. La reacción puede invertirse y también ocurre en presencia de oxígeno."),
        TEXT("Lactato  ·  2020  /  PMID 32358865")};
    case 168:return {TEXT("El fosfato regresa a la reserva"),
        TEXT("Durante la recuperación, el ATP puede transferir un grupo fosfato a la creatina. Vuelve a formarse PCr en la fibra."),
        TEXT("El fósforo de la PCr produce una señal de resonancia identificable. Seguirla en el tiempo permite estimar la velocidad de recuperación."),
        TEXT("Intercambio reversible  ·  PMCID PMC3129826")};
    case 169:return {TEXT("Una curva después del ejercicio"),
        TEXT("En seis hombres entrenados, la espectroscopia de fósforo 31 siguió la PCr del gastrocnemio tras cinco minutos de ejercicio."),
        TEXT("Curvas calculadas a partir de las constantes medias del estudio. Menos oxígeno inspirado se asoció con una recuperación más lenta."),
        TEXT("Haseler, Hogan y Richardson  ·  1999  /  PMID 10368368")};
    case 170:return {TEXT("Cómo leer una constante de tiempo"),
        TEXT("En el grupo sedentario se midió la recuperación tras seis minutos de ejercicio. Compará los puntos al mismo tiempo de reposo."),
        TEXT("Una constante de tiempo equivale al 63,2 % del déficit recuperado. Las curvas se calcularon con las medias publicadas."),
        TEXT("Haseler y cols.  ·  2004  /  PMID 15133010")};
    case 171:return {TEXT("Más oxígeno y un resultado distinto"),
        TEXT("En este grupo sedentario, la diferencia entre el aire habitual y la condición con más oxígeno careció de significación estadística."),
        TEXT("Las curvas ilustran las medias del resumen. La proximidad de dos trazos por sí sola es insuficiente para evaluar significación."),
        TEXT("Haseler y cols.  ·  2004  /  PMID 15133010")};
    case 172:return {TEXT("La sangre puede volver con oxígeno"),
        TEXT("Con idéntico aporte, dos músculos pueden utilizar cantidades distintas. Observá qué cambia cuando vuelve más oxígeno por la vena."),
        TEXT("El balance describe un territorio en estado estable. Para entender una extracción baja hay que examinar también el trabajo realizado."),
        TEXT("Ejemplo de Fick  ·  Contexto clínico en Taivassalo y cols., 2003")};
    case 173:return {TEXT("Cuando la dificultad está en la fibra"),
        TEXT("Algunas miopatías reducen la capacidad respiratoria. Puede costar más mantener el ATP incluso con oxígeno disponible."),
        TEXT("El complejo IV es un ejemplo de la cadena. La alteración concreta varía entre enfermedades y requiere pruebas específicas."),
        TEXT("Miopatías mitocondriales  ·  2003  /  PMID 12538407")};
    case 174:return {TEXT("Una diferencia entre grupos"),
        TEXT("Durante ejercicio máximo en bicicleta se estimó la diferencia de oxígeno entre sangre arterial y venosa para todo el organismo."),
        TEXT("El intervalo de los 40 pacientes abarcó de 2,7 a 17,6 mL/dL. La media del grupo de comparación cae dentro de ese intervalo."),
        TEXT("Taivassalo y cols.  ·  Brain, 2003  /  PMID 12538407")};
    case 175:return {TEXT("Del hallazgo a la causa"),
        TEXT("Una cifra de consumo se puede obtener con distintas combinaciones de flujo y extracción. Una misma cifra admite varias explicaciones."),
        TEXT("Un diagnóstico integra los síntomas, el examen clínico y, según el caso, estudios funcionales y genéticos."),
        TEXT("Evaluación clínica de miopatías  ·  PMID 40177789")};
    case 176:return {TEXT("Un transportador que se mueve"),
        TEXT("La coenzima Q10 recibe electrones de varias rutas en la membrana interna. Si se fabrica poca, el transporte puede verse limitado."),
        TEXT("La cabeza química participa en el intercambio. La cola hidrófoba favorece que la molécula permanezca en la membrana."),
        TEXT("Deficiencia primaria de CoQ10  ·  GeneReviews NBK410087")};
    case 177:return {TEXT("Por qué importa el diagnóstico"),
        TEXT("Una deficiencia genética primaria de coenzima Q10 es una situación específica. El equipo tratante valora las opciones a partir de la causa."),
        TEXT("El aporte de coenzima Q10 requiere evaluación especializada. La respuesta depende de la alteración y de los órganos comprometidos."),
        TEXT("Deficiencia primaria de CoQ10  ·  GeneReviews NBK410087")};
    case 178:return {TEXT("Qué significa una respuesta parcial"),
        TEXT("Una revisión identificó 303 casos de deficiencia primaria. En 89 había información suficiente para evaluar la respuesta al tratamiento."),
        TEXT("Los informes tienen limitaciones y reúnen cuadros diferentes. La fracción observada describe este conjunto de casos."),
        TEXT("Revisión sistemática  ·  2022  /  PMID 35985679")};
    case 179:return {TEXT("El cuidado depende de la causa"),
        TEXT("La debilidad puede limitar actividades concretas. El seguimiento se adapta tanto a la función muscular como a los demás órganos afectados."),
        TEXT("Las metas de fisioterapia y el apoyo cotidiano se ajustan a cada situación con el equipo clínico."),
        TEXT("NINDS  ·  Trastornos mitocondriales")};
    case 180:return {TEXT("Otra vez en la pantorrilla"),
        TEXT("Volvé sobre los mismos vasos. La cantidad de oxígeno utilizada por un tejido es una parte del camino que termina en la fuerza."),
        TEXT("Para separar los pasos se combinan datos de flujo, estudios del metabolismo y mediciones de fuerza y movimiento."),
        TEXT("Principio de Fick  ·  NCBI Bookshelf NBK57139")};
    default:return {TEXT("Músculo"),TEXT(""),TEXT(""),TEXT("")};
    }
}
