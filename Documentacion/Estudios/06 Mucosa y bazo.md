# Superficie intestinal y filtración esplénica en Anatomy Astra

Son dos capítulos de análisis instrumental en la misma escena de Unreal. Con los rótulos activos se comparan paneles ampliados de las publicaciones. Al desactivar los rótulos se ve cada figura íntegra. La imagen solo ocupa la escena mientras se habla de ella y la geometría tridimensional reaparece en el siguiente paso. Los dos capítulos juntos duran 5 minutos y 18,34 segundos.

| Capítulo | Frases | Tiempo | Preparación en Unreal |
|---|---:|---:|---|
| Medir la absorción · v_digestivo_mucosa | 20 | 166,51 s | Endoscopia ilustrada, biopsia, corte digital, microtomografía, trazadores y lectura experimental |
| Medir el filtro del bazo · v_linfa_filtrado | 18 | 151,83 s | Pulpa roja, corte histológico, canal de prueba, deformación y mediciones con oxígeno variable |

## Qué muestran las imágenes del intestino

Una biopsia es un fragmento de tejido. En una sección oblicua, las criptas pueden parecer anillos. Al reorientar la muestra, el patólogo distingue mejor el eje que recorre desde el fondo de la cripta hasta la punta de la vellosidad. Esa diferencia se puede observar en los dos cortes teñidos de la [figura 1 de Virta y colaboradores, 2022](https://www.frontiersin.org/journals/immunology/articles/10.3389/fimmu.2022.945197/full). El artículo documenta también el corte que se puede seleccionar en un volumen obtenido con microtomografía de rayos X. Es un estudio de biopsias fuera del cuerpo. La [explicación clínica del NIDDK](https://www.niddk.nih.gov/health-information/informacion-de-la-salud/enfermedades-digestivas/enfermedad-celiaca/diagnostico) describe cómo se obtiene la muestra por endoscopia.

En dos ejemplos publicados en la [figura 4 de Virta y colaboradores, 2020](https://www.nature.com/articles/s41598-020-69487-w#Fig4), la base observada mide 1 mm² en cada caso. Al seguir el relieve, la superficie visible alcanza **5,973 mm²** en la muestra de mucosa conservada y **1,548 mm²** en la de lesión celíaca avanzada. Son dos observaciones individuales. No representan el área de todo el intestino, el área microscópica de cada microvellosidad ni los límites para un diagnóstico.

En Unreal, el plano de corte se desplaza por una superficie calculada sobre 101 × 101 vértices. En cada mitad se suman 20.000 triángulos y se ajusta la altura por bisección hasta reproducir el área publicada. Las mediciones de la figura se conservan en la comparación. La forma de cada cresta es ilustrativa. No se disponía de los vóxeles originales de esas biopsias. La comprobación independiente en evidencia/areas.py arroja 5,9729999995 y 1,5479999998 mm². Esas cifras adicionales describen la precisión del cálculo, sin aumentar la precisión del estudio.

## Cómo se averigua cuánto hierro pasa a la sangre

La [investigación de Barrett y colaboradores](https://pubmed.ncbi.nlm.nih.gov/1327638/) empleó hierro 57 por vía oral y hierro 58 por vía venosa en cinco mujeres sanas. A los catorce días midieron los cambios en los cocientes 57/56 y 58/56 de los eritrocitos mediante espectrometría de masas. Los cambios medios y sus desviaciones estándar fueron 0,00116 ± 0,00052 y 0,00035 ± 0,00004, respectivamente. El gráfico de la aplicación conserva esos valores. La separación visual de iones es un esquema del principio de [masa y carga](https://goldbook.iupac.org/terms/view/M03749).

La referencia intravenosa permite estimar qué parte del trazador circulante se incorpora a los glóbulos rojos. El cálculo supone un comportamiento comparable de los dos trazadores cuando ambos están ya en circulación. Al comparar las fracciones de las dosis que aparecen en los eritrocitos se puede estimar la absorción oral. La [revisión de las técnicas de trazadores estables](https://doi.org/10.1007/s40262-024-01421-z) explica este supuesto y sus límites. La absorción calculada osciló entre el 10 % y el 34 % en esas cinco participantes. Las dos cuadrículas muestran los extremos. No se infiere absorción individual a partir del aspecto de la biopsia.

## Qué retiene el bazo

En la pulpa roja, los hematíes deben deformarse para atravesar las rendijas que separan las células de la pared de los sinusoides. La microscopía humana de [Deplaine y colaboradores](https://pmc.ncbi.nlm.nih.gov/articles/PMC3062417/) y el [estudio físico de las rendijas](https://doi.org/10.1073/pnas.2300095120) ayudan a contextualizar el tránsito. La escena de los cordones es cualitativa. También muestra un macrófago como ejemplo de la contribución de las células inmunitarias.

La [figura 2 de Qiang y colaboradores](https://pmc.ncbi.nlm.nih.gov/articles/PMC9963977/#fig02) combina varias fuentes de evidencia.

| Panel | Procedencia | Lectura |
|---|---|---|
| A | Micrografías coloreadas por los autores | Eritrocitos de control y de personas con enfermedad falciforme en dos condiciones de oxígeno |
| F y G | Canal microfluídico | Paso de una célula, bloqueo durante la entrada y acumulación de células |
| H e I | Cortes de bazo humano perfundido fuera del cuerpo | Comparación entre sangre de control y una mezcla con hematíes falciformes. Las barras de escala de los paneles son distintas |
| K | Serie de mediciones del porcentaje de aberturas permeables | Medias por condición y barras de desviación estándar. Las curvas discontinuas son ajustes |
| L | Cinco ensayos de reoxigenación | Cerca del 40 % de las aberturas se reabrió en unos 20 s. Parte de ellas volvió a obstruirse |

El dispositivo tenía 32 ranuras de 3 µm de ancho, 5 µm de profundidad y 15 µm de largo. Esas son **las dimensiones del dispositivo**. No equivalen a medidas anatómicas de una rendija esplénica humana. La vista general de la fila ilustra cómo se cuentan vías permeables. La posición de las aberturas que se liberan y la velocidad de paso son didácticas. La cifra experimental procede del panel L.

### Verificación geométrica del hematíe en el microcanal

Se parte del perfil bicóncavo de [Evans y Fung](https://pubmed.ncbi.nlm.nih.gov/4635577/). El modelo tiene 1.160 vértices y 2.240 triángulos. Para 129 estados se resolvió por bisección la longitud compatible con el área de referencia. En cada instante se recalcula el espesor que conserva el volumen. La prueba de 2.201 posiciones en evidencia/deformacion.py dio estos resultados.

| Magnitud de la recreación | Resultado |
|---|---:|
| Volumen de referencia | 92,48 µm³ |
| Área de membrana de referencia | 132,73 µm² |
| Variación máxima relativa del área | 0,00753 % |
| Variación absoluta máxima del volumen en el cálculo | Menor que 10⁻⁹ µm³ |
| Semiancho ocupado dentro del paso | Hasta 1,42 µm de los 1,50 disponibles |
| Semiprofundidad ocupada | Hasta 2,12 µm de los 2,50 disponibles |

El movimiento está ralentizado para examinar la forma. Esta comprobación geométrica no predice presión, resistencia, tiempo real de tránsito ni evolución clínica.

## Procedencia y reproducción

Las tres figuras se distribuyen según [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). El archivo Content/Datos/Astra/placas/ev_visceral_creditos.txt contiene autores completos, títulos, revista, fuente, licencia, enlaces y huellas SHA-256. Los JPEG se mantienen íntegros. El visor encuadra los paneles y añade anotaciones en tiempo de ejecución. El panel A de Qiang ya estaba coloreado por los autores. Las vistas iniciales del duodeno, estómago y bazo usan las segmentaciones de la tomografía s0667 de [TotalSegmentator](https://zenodo.org/records/10047292), en una escala distinta de las preparaciones microscópicas.

El código nativo está en Source/BodyDesign/AstraEvidenciaVisceral.cpp y el relato con enlaces en Guiones/atlas/observacion_visceral.json. Los archivos de evidencia incluyen los tres registros de procedencia, los controles numéricos de superficies y deformación, las medidas de audio, muestras de voz y un registro de pronunciación. La narración se sintetizó en CPU con el modelo en español del proyecto y se filtró el signo fonético ʲ en las 19 frases afectadas. Hay muestras auditivas anteriores y posteriores para comparar. Las 38 frases de los dos PCM se verificaron contra su audio sintetizado y sus tiempos de inicio. Los archivos son mono de 22.050 muestras por segundo.

Para reproducir los controles matemáticos se pueden ejecutar evidencia/areas.py y evidencia/deformacion.py con Python y NumPy. El script evidencia/corregir_voz.py vuelve a crear únicamente los dos audios de estos capítulos y sus tiempos a partir de la caché existente y de la corrección. Si cambian los tiempos, el responsable de la integración debe volver a preparar el índice del atlas.

## Comprobación de las vistas

Se revisaron las 76 capturas de Unreal del directorio de trabajo visceral, una por cada frase tanto en la vista normal como en la cinematográfica. La comparación de tiempos coloca los 76 fotogramas en la frase correspondiente incluso después del ajuste de pronunciación. Se corrigieron los encuadres de detalle del bazo, las barras del gráfico del hierro para que no cambien de altura al pausar y la representación de la toma de muestra y las fibras de hemoglobina. El control evidencia/validacion.py comprobó la procedencia de los tres JPEG, ambos PCM con sus 38 tiempos, los 129 estados tabulados del hematíe y la escala común A y B de la biopsia en 28 combinaciones de tamaño, vista y lámina. El último control geométrico consta en evidencia/validacion.json. Las capturas inspeccionadas corresponden a la versión anterior a estos últimos retoques.

