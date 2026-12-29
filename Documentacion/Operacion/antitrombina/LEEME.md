# Dos acercamientos a la antitrombina

## Cómo leer la escena

La proteína verde agua es la **antitrombina**. La proteína ámbar es la **trombina**. Buscá la cadena de color lavanda y seguí su recorrido entre las dos superficies. Los dos extremos pertenecen a la misma molécula.

La cadena se llama **SR123781**. Es un mimético sintético de la heparina formado por 16 unidades de azúcar. En el cristal reúne a ambas proteínas. La clase explica el uso de heparina en una operación y este ejemplo molecular muestra una forma de acercamiento. El preparado administrado durante la intervención queda fuera de la imagen.

El factor Xa, o factor diez activado, es otro blanco de la antitrombina. **El modelo 1TB6 contiene trombina y carece de factor Xa.** La vista muestra una disposición registrada por difracción de rayos X. El cristal incluye variantes de laboratorio y la trombina contiene la sustitución de la serina catalítica 195 por alanina. El movimiento de cámara recorre una estructura fija. Una instantánea así no establece velocidades de reacción, eficacia en una persona ni pautas de tratamiento.

### Recorrido de la voz

La fracción de la frase se mide desde su comienzo. Los segundos corresponden al capítulo «Coagulación bajo vigilancia», nodo heparina. Son referencias de montaje.

| Frase local | Tiempo aproximado | Mirá la relación entre las piezas |
| --- | --- | --- |
| 2,00 a 2,97 | 16,18 a 20,32 s | Primero se presentan las dos proteínas. Cuando se nombra la heparina, seguí la cadena lavanda del ejemplo sintético. |
| 2,97 a 3,39 | 20,32 a 24,32 s | El acercamiento lleva a las primeras unidades de la cadena junto a la antitrombina. |
| 3,39 a 3,55 | 24,32 a 25,91 s | Se abre el encuadre para mostrar la continuidad del tramo que cruza entre las proteínas. |
| 3,55 a 3,79 | 25,91 a 28,30 s | El otro extremo queda cerca de la cara ámbar al nombrar la trombina. |
| 3,79 a 4,00 | 28,30 a 30,39 s | La cámara recupera el conjunto mientras se menciona el factor Xa, ausente del cristal. |

El avance sigue el índice continuo de la locución. Las marcas internas de cada frase son decisiones de edición. La voz, los subtítulos y el reloj permanecen en el anfitrión. Al pausar, rotar o volver a la frase se conserva la geometría.

## Integración

Copiá únicamente los dos archivos de código al módulo BodyDesign y **antitrombina.bin** a **Content/Datos/Astra/operacion/**. La escena funciona localmente una vez distribuida.

| Pieza | Uso |
| --- | --- |
| AstraAntitrombina.h y AstraAntitrombina.cpp | Incluí el encabezado en AstraOperacionVista.cpp. Llamá a Construir después de E.Inicia en el nodo heparina, con 2 ≤ Frase < 4. |
| antitrombina.bin | Contiene la malla, las referencias de sus vértices, los tres puntos de llamada y 401 muestras de cámara. |
| Panel del anfitrión | Mostrá la procedencia, la escala en el plano de enfoque y la aclaración del mimético. Mantené visible la distinción entre trombina y factor Xa. |

~~~cpp
// En la rama ya identificada como "heparina".
const bool EnCristal = Local >= 2. && Local < 4. &&
    AstraAntitrombina::Construir(e,Local,Reloj,centro,alto,giro,eleva);
if (!EnCristal)
{
    // Mantener el despacho anatómico anterior de este paso.
}
~~~

Centro y alto van en centímetros. El archivo trabaja en ångströms. Un ångström equivale a 0,1 nm y a 10⁻⁸ cm. Se usa el mismo desplazamiento, rotación, ampliación manual y transferencia de la capa 0 que en la vista de Operación. Los rótulos se anclan a tres vértices de la propia malla. No se limpia el dibujo del anfitrión desde el módulo. Una entrada fuera de rango o un archivo rechazado devuelve false sin cambiar el dibujo ni la cámara. La carga queda en memoria durante la sesión. Si se repone el archivo, volvé a abrir la aplicación.

### Textos para la lectura lateral

| Elemento | Propuesta breve |
| --- | --- |
| Procedencia | RCSB PDB 1TB6 · Rayos X, 2,5 Å · Li y cols., 2004 |
| Frase 2 | Esta cadena sintética imita a la heparina. El preparado usado en la operación queda fuera de la imagen. |
| Frase 3 | Seguí la misma cadena hasta las dos proteínas. En este cristal se ve la trombina. El factor Xa aparece solo en la explicación. |
| Rótulo verde agua | Antitrombina · #72E9D1 |
| Rótulo ámbar | Trombina · #FFB574 |
| Rótulo lavanda | Mimético SR123781 · #D0BDFF |

## Procedencia científica

La [ficha RCSB PDB 1TB6](https://www.rcsb.org/structure/1TB6) identifica el complejo, las cadenas y la resolución de 2,50 Å. La entrada se cita también por [DOI de los datos](https://doi.org/10.2210/pdb1TB6/pdb). El artículo de [Li y colaboradores, 2004](https://doi.org/10.1038/nsmb811) y su [resumen en PubMed](https://pubmed.ncbi.nlm.nih.gov/15311269/) describen el mimético SR123781 y la unión simultánea de ambas proteínas. Para la distinción fisiológica entre los blancos trombina y factor Xa se consultó el apartado 12.1 de la [ficha de heparina de DailyMed](https://www.dailymed.nlm.nih.gov/dailymed/drugInfo.cfm?setid=c4c6bc1f-e0c7-fd0d-e053-2995a90abdef).

Los dos archivos originales [PDB](https://files.rcsb.org/download/1TB6.pdb) y [mmCIF](https://files.rcsb.org/download/1TB6.cif) se conservan al lado del generador bajo las [condiciones de los datos de archivo de wwPDB, CC0](https://www.rcsb.org/pages/policies). Las representaciones geométricas y las proyecciones de control se calculan aquí.

### Qué se conserva y qué se simplifica

| Identificadores de autor | Identificadores mmCIF | Selección |
| --- | --- | --- |
| I | C | 3.271 átomos de antitrombina |
| H y L | B y A | 2.413 átomos de las cadenas pesada y ligera de la trombina |
| B | E | 278 átomos de SR123781 y 293 enlaces entre pares de átomos |

La comparación por cadena de autor, número, código de inserción, residuo y nombre coteja cada elemento y coordenada entre formatos. Las series numéricas de los átomos pueden diferir. Se respeta el ensamblaje del archivo. Se omiten agua, componentes accesorios y glicanos ajenos a la cadena sintética. Las variantes de antitrombina anotadas en SEQADV son S137A, V317C y T401C. En la cadena H de la trombina figura S195A. No se completan residuos ausentes.

Las dos envolventes de proteína se dibujan a partir de los centros atómicos mediante una suma de funciones gaussianas y un cierre suave. Se conserva el relieve externo y se separa la interfaz común para que los colores se lean bien. La superficie es una representación ilustrativa. El detalle de la rejilla gráfica no mejora la resolución del experimento. Las esferas de carbono, oxígeno y azufre de la cadena se distinguen con violeta, rosa pálido y amarillo claro. Sus radios y los de las barras favorecen la lectura. Cada barra corresponde a un par de átomos unido según CONECT, sin codificar orden de enlace.

En las proteínas, un leve cambio de tono señala vecindades del mimético. Para comprobar la geometría se rastrearon pares de átomos a 3,5 Å o menos. Con ese criterio hay proximidad a la cadena I en las unidades 1 a 5 y a la cadena H en las unidades 14 a 16. El umbral es un criterio gráfico. No identifica por sí solo un tipo de enlace ni cuantifica afinidad. El modelo omite conexiones inventadas entre moléculas.

## Reproducción y controles

Desde esta carpeta usá Python con NumPy, SciPy y Pillow disponibles. Se probó con Python 3.13.2, NumPy 2.2.3, SciPy 1.18.1 y Pillow 13.0.0 en Windows de 64 bits. El proceso trabaja en CPU con un hilo y verifica la memoria libre en Windows antes de los pasos de mayor uso. Para regenerar sin red se emplean los originales locales. La opción --descargar repone únicamente originales ausentes y comprueba sus huellas antes de escribirlos.

~~~powershell
python -B -X utf8 generar.py
python -B -X utf8 generar.py --comparar
python -B -X utf8 verificar.py
python -B -X utf8 control_visual.py
python -B -X utf8 proyeccion.py
python -B -X utf8 proyeccion.py --app --alto 2 3.3 3.72 3.98
~~~

La comprobación geométrica registra las huellas, la procedencia de las anclas, la continuidad de la cadena, los contornos cerrados, las normales y el rechazo de copias dañadas en **verificacion.json**. El formato binario usa enteros y flotantes de 32 bits en orden de menor a mayor peso, normales de 16 bits y colores sRGB. Los campos y límites están definidos en formato.py. La suma Adler-32 sirve para detectar cambios accidentales.

La prueba de cámara reproduce la perspectiva horizontal de 42° y el panel izquierdo del anfitrión. **control/cobertura.json** contiene los controles en 16:9 y 16:10, en cine y aplicación. Se comprobaron los márgenes de 401 posiciones por configuración y se proyectaron nueve de ellas por configuración para revisar oclusiones. Las imágenes en **control/** son proyecciones independientes con oclusión por profundidad. Los textos, luces y escalas ilustran la prueba. La comprobación definitiva del material de Unreal, los controles interactivos y la composición de ambos paneles requiere la integración del anfitrión.

En el entorno indicado se regeneró el archivo de 4.110.028 bytes y se comprobó que coincidía byte por byte con la copia entregada. Tiene 85.992 vértices y 169.712 triángulos. El uso máximo observado quedó por debajo de 100 MiB por proceso. Se rechazaron doce copias alteradas en memoria mediante el lector de referencia de Python.
