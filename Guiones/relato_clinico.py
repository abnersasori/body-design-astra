from relato_atlas import *
ref.update(dict(
spi=['Hutchinson y los primeros estudios de capacidad vital','https://pubmed.ncbi.nlm.nih.gov/21343823/'],
spih=['Historia del espirómetro de Hutchinson','https://pubmed.ncbi.nlm.nih.gov/12010855/'],
ro=['Nobel Prize · El descubrimiento de los rayos X','https://educationalgames-staging.nobelprize.org/educational/physics/x-rays/history.php'],
malp2=['Malpighi y el descubrimiento de los capilares pulmonares','https://pubmed.ncbi.nlm.nih.gov/23377345/'],
ringer1883=['S. Ringer · Contracción del corazón y composición del medio (1883)','https://doi.org/10.1113/jphysiol.1883.sp000120'],
ringer=['D. J. Miller · Sydney Ringer, calcium and the contraction of the heart','https://pmc.ncbi.nlm.nih.gov/articles/PMC1664856/'],
voz=['Torabi, Shirani y Reilly · HLS-CMDS, edición UNIWA (CC BY 4.0)','https://doi.org/10.5281/zenodo.20027993'],
lob=['UCLH · Atención antes y después de la cirugía torácica','https://www.uclh.nhs.uk/patients-and-visitors/patient-information-pages/thoracic-surgery-information-patients-having-vats-thoracotomy-procedure'],
riesgo=['University Hospital Southampton · Lobectomía por toracoscopia o cirugía robótica','https://www.uhs.nhs.uk/Media/UHS-website-2019/Patientinformation/Cardiovascular-and-thoracic/Lobectomy-VATS-or-RATS-517-PIL.pdf'],
))
datos=json.loads((d.parents[1]/'Content/Datos/Astra/placas/creditos.json').read_text(encoding='utf8'))
def placa(id,titulo,sub,refs,texto,img):
    el=next(q for q in datos if q['id']==img)
    toma(id,titulo,sub,refs,texto,'analisis','imagen real',imagen=img,credito=el['autor'])
    cap[-1]['fuentes']+=[[el['autor'],el['url']],['Licencia de la imagen',el['licencia']]]
toma('p_virus','Bronquitis aguda','De una partícula respiratoria a la tos','bron dx nh',"""
Volvemos a un bronquio. En esta escena, una infección viral desencadena una bronquitis aguda. Los puntos que se acercan llegan en pequeñas gotas respiratorias.
Sobre la superficie se distingue una capa de moco. Debajo, millones de cilios baten en grupos y empujan ese material hacia la garganta. Es una forma de limpiar la vía aérea.
Una partícula alcanza una célula susceptible y se une a componentes de su superficie. El virus puede entrar y emplear la maquinaria de la célula para producir nuevas partículas.
La célula reconoce señales de infección y libera mensajeros. Entre ellos hay interferones, que alertan a células vecinas y favorecen una respuesta antiviral.
El epitelio dañado elimina peor el moco. La inflamación puede aumentar las secreciones y volver más sensibles las terminaciones que desencadenan la tos.
Fijate en el movimiento de los cilios. En el modelo hay zonas que pierden coordinación. Las secreciones se quedan más tiempo y la tos pasa a cumplir parte de esa tarea de limpieza.
Los cambios se presentan en un tiempo comprimido. Su magnitud y el tipo de respuesta varían según el virus y la persona.
""",'patologias','recreación celular',caso='bronquitis')
toma('p_bronquio','El calibre y el flujo','Comparación entre una vía abierta y otra inflamada','bron dx ruído'.replace('ruído','ruido'),"""
A la izquierda tenemos una sección de referencia. A la derecha, el revestimiento está hinchado y el moco ocupa parte del espacio por donde tendría que circular el aire.
El área abierta disminuye con el cuadrado del radio. La resistencia del segmento aumenta y hace falta más presión para mantener el mismo flujo.
Durante la espiración, el calibre de las vías dentro del tórax puede reducirse aún más. El flujo puede hacer oscilar paredes estrechas y producir un sonido musical.
En el gráfico podés cambiar el radio y ver el flujo resultante. La curva usa una sola resistencia y una sola distensibilidad para resumir el conjunto de los pulmones.
En una bronquitis aguda sin complicaciones, la saturación puede mantenerse normal. La tos por sí sola no indica que todos los alvéolos estén recibiendo poco aire.
Si la ventilación disminuye lo suficiente en una región que sigue recibiendo sangre, la mezcla arterial puede transportar menos oxígeno a los tejidos.
""",'patologias','modelo de flujo',caso='bronquitis')
toma('p_edema','Líquido en el pulmón','Cuando la presión del corazón afecta a la respiración','va inter fi hb',"""
Ahora la dificultad aparece en otro lugar. El ventrículo izquierdo no logra vaciarse adecuadamente y, en este ejemplo, aumenta la presión que se transmite hacia las venas pulmonares.
La presión hidrostática de los capilares favorece el paso de líquido desde la sangre al tejido. Al principio, el drenaje linfático puede retirar parte del exceso.
Cuando la filtración supera ese drenaje, se acumula líquido en el intersticio. En situaciones más graves también puede ocupar el interior de algunos alvéolos.
Esas regiones reciben poco aire. Parte de la sangre las recorre sin llegar a oxigenarse bien. Además, distender el pulmón requiere mayor trabajo.
En esta recreación reducimos la eficiencia del intercambio para observar la caída de la presión arterial de oxígeno. La cantidad de líquido dibujada es ilustrativa.
Así se entiende por qué un problema en la bomba izquierda puede manifestarse como dificultad para respirar y menor disponibilidad de oxígeno para el resto del cuerpo.
""",'patologias','mecanismo ilustrativo',caso='hipoxia')
toma('p_clinica','Del sonido a la hipótesis','Qué permite inferir la auscultación y qué falta medir','dx bron ruido rayos',"""
Una persona consulta por tos. Para interpretar lo que se oye, primero interesa saber cuánto lleva así, si tiene fiebre, dolor al respirar, falta de aire y enfermedades previas.
Se observan el esfuerzo respiratorio y los signos vitales. La saturación aporta otra pista sobre el intercambio de gases, aunque no identifica el germen.
El profesional compara regiones equivalentes de ambos pulmones. Escucha la inspiración y la espiración, y comprueba si el ruido se modifica después de toser.
Un ruido grave que cambia con la tos puede sugerir secreciones en las vías grandes. Un silbido puede acompañar a una vía estrecha. También ocurre en el asma, entre otras causas.
La presencia de signos focales, fiebre importante o dificultad para respirar puede hacer pensar en neumonía u otra enfermedad que requiere evaluación adicional.
En un cuadro típico de bronquitis aguda sin complicaciones puede bastar la evaluación clínica. Si se sospecha neumonía, una radiografía puede aportar información.
El razonamiento combina antecedentes, exploración y pruebas cuando se necesitan. Ningún sonido aislado confirma por sí mismo una bronquitis.
""",'patologias','razonamiento clínico')
placa('p_organo','El órgano conservado','Forma externa de una pieza pulmonar humana','nh ct',"""
Este es un pulmón humano conservado. La fotografía pertenece a la colección de anatomía patológica de Yale Rosen.
Seguí el contorno exterior. Arriba está el vértice. La base, más ancha, se adapta en el cuerpo a la superficie curva del diafragma.
Las hendiduras profundas corresponden a cisuras entre lóbulos. No todas las líneas que se ven en una fotografía corresponden a una división anatómica.
La fijación, el vaciamiento de los vasos y la ausencia de presión dentro del tórax cambian el color y la forma. Por eso esta pieza y la reconstrucción de tomografía se ven diferentes.
Podés ampliar la fotografía para observar el tejido. La siguiente imagen muestra una sección del órgano.
""",'pulmon')
placa('p_corte','Un corte del pulmón','De los orificios visibles a las vías microscópicas','fi nh',"""
Al observar una superficie de corte se distinguen huecos de distinto calibre. Algunos corresponden a vías aéreas y otros a vasos.
Un bronquio grande conserva en su pared piezas de cartílago. En un vaso, la pared tiene otra organización y carece de esas placas.
La apariencia de cada orificio también depende del ángulo de corte. Si el plano atraviesa una estructura de forma oblicua, su perfil aparece alargado.
Para reconocer con más seguridad el tejido de la pared y los tabiques entre los alvéolos, necesitamos un corte mucho más fino y un microscopio.
""",'corte')
placa('p_micro','Microscopía humana','Una micrografía y el significado de sus espacios','conf fi',"""
Esta es una micrografía de pulmón humano. Las zonas claras corresponden en gran parte a espacios aéreos. Los tabiques teñidos delimitan esos espacios.
Seguí una de las paredes delgadas. En un tabique caben células epiteliales, una pequeña cantidad de tejido de sostén y capilares por donde circula la sangre.
En una imagen fija, un perfil circular puede ser una sección de un conducto o de una cavidad. Los cortes sucesivos ayudan a reconstruir la forma tridimensional.
Conviene distinguir esta fotografía de otro estudio, realizado en personas vivas mediante una pequeña sonda de microscopía confocal introducida por broncoscopia.
En ese estudio, el diámetro medio de las entradas de los alvéolos fue de doscientos setenta y ocho micrómetros. La desviación estándar fue de cincuenta y tres micrómetros.
Se midió la abertura. Trasladar ese número al diámetro de una esfera introduciría un supuesto geométrico. La fotografía en pantalla tampoco tiene una escala calibrada por ese estudio.
""",'alveolo')
placa('p_rx','Radiografía frontal','Cómo se superponen las estructuras del tórax','rayos dx',"""
Esta radiografía de tórax es real y se presenta como referencia de anatomía normal. El lado derecho de la persona aparece a tu izquierda.
Los tejidos atenúan los rayos equis de manera diferente. El aire los atenúa poco y por eso los campos pulmonares se ven oscuros.
Seguí las líneas curvas más claras de las costillas. En el centro se suman la columna, los grandes vasos y la silueta del corazón.
Más abajo, las dos cúpulas del diafragma delimitan la base de los pulmones. El pulmón no termina en una línea horizontal.
Una proyección reúne en cada punto la atenuación de todo un trayecto. Dos estructuras situadas a distinta profundidad pueden quedar superpuestas.
Esa pérdida de profundidad explica por qué una placa frontal aislada no determina la forma tridimensional exacta de cada órgano.
""",'frente')
placa('p_lateral','Radiografía lateral','Lo que aporta una segunda proyección','rayos',"""
En esta segunda proyección miramos el tórax de lado. La columna queda hacia atrás y el esternón hacia delante.
Ahora se pueden reconocer espacios que en la placa frontal se superponían con el corazón. Mirá la zona clara que queda detrás del esternón.
Al cambiar la dirección de observación, una misma región anatómica puede separarse de otra en la imagen.
Dos proyecciones ayudan a localizar estructuras. Para obtener una serie de secciones con profundidad definida vamos a cambiar de instrumento.
""",'lado')
toma('p_tc','De cortes a superficies','Comprobación del lóbulo derecho en la tomografía','ct paper',"""
Esta vez la imagen y la superficie proceden de la misma tomografía. El corte de la derecha atraviesa la estructura que se reconstruye a la izquierda.
Cada elemento de volumen tiene una posición y un valor de atenuación. En esta serie, la cuadrícula reconstruida tiene un espaciado de un milímetro y medio en las tres direcciones.
Una máscara asigna una etiqueta a los elementos que pertenecen a cada estructura. Mirá el borde coloreado al avanzar de un corte al siguiente.
Un algoritmo busca la frontera de esa etiqueta y genera triángulos. La superficie se suaviza y se reduce para poder moverla en tiempo real.
Comparamos el volumen que encierran los triángulos con el volumen de los elementos seleccionados. Una diferencia pequeña indica que conservamos bien la máscara.
Para confirmar que esa máscara sigue el límite anatómico se necesita además una evaluación independiente. En la sección de cortes podés activar y desactivar el color e inspeccionar los tres planos.
""",'analisis','tomografía real')
toma('p_espira','Volumen frente a tiempo','Qué mide un espirómetro y qué no puede medir','espiro spi',"""
El espirómetro mide el aire que se mueve por la boca. Un sensor de flujo registra la velocidad del paso de aire. Al integrar ese flujo en el tiempo obtenemos un cambio de volumen.
Mirá la curva durante una respiración tranquila. Sube cuando aumenta el volumen y vuelve a bajar durante la espiración.
Para una maniobra forzada se parte de una inspiración máxima. Interesan tanto el volumen total que se logra expulsar como el volumen que sale en el primer segundo.
Si el aire sale más despacio, la relación entre esos volúmenes puede disminuir. El resultado se interpreta con referencias adecuadas y maniobras de calidad reproducible.
El aire que queda después de una espiración máxima nunca pasa por el sensor. La espirometría simple por sí sola no mide ese volumen residual.
""",'analisis','medición simulada')
toma('p_malpighi','El pulmón de la rana','Malpighi y la continuidad de la circulación en 1661','malp malp2',"""
Retrocedamos a mil seiscientos sesenta y uno. La circulación de la sangre dejaba abierta una pregunta. ¿Cómo se comunicaban las ramas más pequeñas de las arterias con las venas?
Marcelo Malpighi examinó con aumento pulmones de rana. La pared delgada y translúcida le permitía distinguir detalles que a simple vista se perdían.
La vista circular recrea lo que se intenta reconocer con el instrumento. Una rama se divide y vuelve a dividirse. Entre las ramas hay una red de canales finísimos.
Seguí los pequeños elementos que avanzan por la red. El hallazgo decisivo fue la continuidad del trayecto entre el lado arterial y el lado venoso.
Esa observación apoyaba la idea de un circuito cerrado. La sangre podía recorrer conductos diminutos sin tener que derramarse libremente sobre el tejido.
El campo que estás viendo es una reconstrucción didáctica. Los glóbulos de la rana son ovalados y tienen núcleo. El pulmón de la rana tampoco tiene la misma organización que el humano.
El microscopio permitía seguir el recorrido de la sangre. Para entender la función del oxígeno todavía harían falta otros instrumentos y experimentos.
""",'historia','recreación de 1661')
toma('p_hutch','La campana de agua','Hutchinson y la capacidad vital en el siglo XIX','spi spih',"""
En mil ochocientos cuarenta y seis, John Hutchinson publicó un trabajo que relacionaba la capacidad vital con características como la estatura.
El instrumento parecía una campana invertida sobre agua. Un tubo comunicaba el interior de la campana con la boca de la persona examinada.
Al espirar dentro del tubo, el aire quedaba atrapado y la campana subía. El agua mantenía el cierre mientras la campana se desplazaba.
Conociendo el área de la sección, la altura recorrida permitía calcular el volumen desplazado. El contrapeso ayudaba a mover la campana con poca resistencia.
Comparar personas de distintas estaturas revelaba que una cifra aislada era difícil de interpretar. La medición ganaba valor al compararla con una referencia.
""",'historia','recreación de 1846')
toma('p_rana','La contracción de la rana','Cómo Ringer relacionó el calcio con la fuerza del corazón','ringer1883 ringer r1',"""
Este es otro experimento. Pasaron más de dos siglos desde Malpighi. Ahora el órgano estudiado es el corazón de una rana y la pregunta trata de la contracción.
En la década de mil ochocientos ochenta, Sydney Ringer investigó qué componentes del líquido que rodeaba al tejido cardíaco le permitían seguir latiendo.
En el montaje reconstruido, la contracción mueve una palanca. El extremo de la palanca amplifica el desplazamiento y deja un trazo. Compará la altura de las ondas.
Una pista surgió al preparar soluciones con aguas distintas. El agua de la red londinense contenía sales que faltaban en el agua destilada.
En nuestra comparación disminuye el calcio del medio. El trazo mecánico pierde altura. La señal eléctrica y la producción de fuerza son fenómenos relacionados que se pueden medir por separado.
Al recuperar el calcio en condiciones adecuadas, la fuerza puede volver a aumentar. Repetir la comparación y variar los componentes ayudó a identificar el papel de los iones.
En términos actuales, la entrada de calcio y los cambios del calcio dentro de la célula permiten activar las proteínas contráctiles.
Estas curvas proceden de la simulación cardíaca guardada en Body Design. Los trazos originales del siglo diecinueve se estudian en las referencias del capítulo.
""",'historia','experimento reconstruido')
toma('p_rontgen','Una sombra que revela','Röntgen y la primera evidencia radiográfica','ro rayos',"""
En mil ochocientos noventa y cinco, Guillermo Röntgen observó que una pantalla fluorescente emitía luz cerca de un tubo de descarga cubierto.
La cubierta bloqueaba la luz visible del tubo. Algo capaz de atravesarla seguía llegando a la pantalla. Röntgen llamó rayos equis a esa radiación desconocida.
Al interponer materiales distintos, las sombras cambiaban de intensidad. El hueso atenuaba la radiación más que gran parte del tejido que lo rodeaba.
La placa fotográfica permitió conservar esas diferencias. La imagen de un objeto interno podía ahora estudiarse sin exponerlo mediante una disección.
La misma propiedad explica el contraste entre costillas, tejidos blandos y aire en una radiografía moderna del pulmón.
""",'historia','recreación de 1895')
guarda('clinica')

