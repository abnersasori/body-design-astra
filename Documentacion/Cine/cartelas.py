"""Transiciones exclusivas del montaje. No alteran los capítulos ni los índices del atlas."""
import os,json,sys
from pathlib import Path
aqui=Path(__file__).resolve().parent
app=Path(os.environ.get('ASTRA_PROYECTO',str(Path.home()/'Documents/Anatomy Astra')))
sys.path.insert(0,str(app/'Guiones'))
import narrar_atlas as n
n.raiz=aqui/'portadas';n.raiz.mkdir(exist_ok=True)
actos=[]
def acto(antes,modelo,a,b,materia,pie,*frases):
    num=len(actos)+1
    p=dict(id=f'acto_{num:02}',antes=antes,modelo=modelo,primera=a,segunda=b,
           titulo=f'{a} {b}',grupo=f'Parte {num:02}' if antes else 'Epílogo',
           subtitulo=materia,credito=pie,frases=frases)
    n.capitulo(p)
    actos.append(p)
acto('p_aire','hematíe','Del alvéolo','a la célula','Anatomía de un viaje','Glóbulo rojo   /   recreación tridimensional',
     'Cerrá la mano. Para hacerlo, tus músculos gastaron una pequeña cantidad de energía.',
     '¿Qué relación tiene ese gesto con el aire que acabás de respirar?',
     'Para averiguarlo vamos a cambiar de escala, desde el tamaño de un pulmón hasta el de una molécula.')
acto('c_venas','heart','Un impulso,','dos circuitos','El corazón y la circulación','Corazón   /   TC   ·   s0667',
     'El oxígeno ya está en la sangre, pero todavía queda un problema de transporte.',
     'Vamos a seguir las venas que salen del pulmón y a observar cómo una señal eléctrica termina convirtiéndose en presión y movimiento.')
acto('m_pierna','iliopsoas_left','El costo','de un paso','El músculo en actividad','Iliopsoas izquierdo   /   TC   ·   s0667',
     'Levantá un pie del suelo. Al cambiar el esfuerzo, también cambia la cantidad de sangre que necesita el músculo.',
     'Vamos a mirar el punto donde el oxígeno deja el vaso y recorre el último tramo hasta la fibra.')
acto('k_matriz','mitocondria','La energía','de la célula','El ciclo de Krebs y la respiración celular','Mitocondria   /   esquema tridimensional',
     'Una fibra muscular guarda miles de pequeñas estructuras donde se aprovecha la energía química de los alimentos.',
     'Al entrar en una de ellas vamos a distinguir dos recorridos. Uno es el del carbono. El otro es el de los electrones que acabarán llegando al oxígeno.')
acto('r_filtro','kidney_left','Lo que el riñón','conserva','Filtración y transporte','Riñón izquierdo   /   TC   ·   s0667',
     'La sangre que acaba de atravesar un músculo vuelve a mezclarse con la que regresa de otros órganos.',
     'En cada vuelta, una parte de la sangre que sale del corazón llega a los riñones. ¿Cómo recuperan del filtrado el agua y los solutos que necesitamos?')
acto('p_virus','lung_lower_lobe_right','El origen','de un ruido','Bronquios, auscultación e historia','Lóbulo inferior derecho   /   TC   ·   s0667',
     'Vamos a volver al pulmón con una pregunta clínica. Si cambia la pared de un bronquio, ¿qué diferencia se puede escuchar desde afuera?',
     'Después veremos cómo se consiguió observar con un microscopio la circulación que conecta las arterias con las venas.')
acto('p_cirugia','lobulos','Los límites','de un lóbulo','Anatomía de una lobectomía','Pulmón derecho   /   TC   ·   s0667   /   caso hipotético',
     'El pulmón derecho tiene tres lóbulos. En la imagen se destaca el superior.',
     'Al estudiar un caso quirúrgico hipotético, vamos a seguir sus conexiones y a distinguirlas de las que necesitan los dos lóbulos vecinos.')
acto('c_isquemia','coronaria','Cuando falla','el suministro','Enfermedad y registro del corazón','Corazón   /   TC   ·   s0667   /   movimiento ilustrativo',
     'El corazón impulsa la sangre de todo el cuerpo. Su propia pared también depende de una red de vasos.',
     '¿Cómo se altera el latido si una parte de esa pared empieza a recibir menos oxígeno?')
acto('m_distrofia','hip_right','Las causas','de la debilidad','Movimiento, señal y transporte','Hueso coxal derecho   /   TC   ·   s0667',
     'Dos personas pueden tener la misma dificultad para dar un paso por motivos muy distintos.',
     'Vamos a separar los problemas del músculo de los que afectan la llegada de una señal nerviosa o el aporte de oxígeno.')
acto('k_deficit','mitocondria','Seguir','la reacción','De la evidencia química a las enzimas','Mitocondria   /   esquema tridimensional',
     'Podemos ver la forma de una mitocondria en una imagen. ¿Cómo se descubre el orden de las reacciones que ocurren dentro?',
     'Vamos a reconstruir el razonamiento a partir de lo que se acumula, lo que desaparece y el oxígeno que se consume.')
acto('r_proteina','kidney_right','Una pista','en la orina','Función renal y métodos de medida','Riñón derecho   /   TC   ·   s0667',
     'Volvemos al riñón. Una sustancia puede atravesar el filtro y después regresar a la sangre.',
     'Para interpretar lo que aparece en la orina, hay que distinguir esos dos momentos del recorrido.')
acto('n_nervio_corteza','brain','Percibir','y responder','Sistema nervioso, ojo, hueso y piel','Encéfalo   /   TC   ·   s0187',
     'Al apoyar una mano sobre una superficie, la piel se deforma y la información sensorial viaja hacia el sistema nervioso.',
     'Vamos a seguir esa señal y a estudiar qué nos muestran las imágenes de los tejidos que hacen posible el gesto.')
acto('v_digestivo_ruta','liver','Rutas de','comunicación','Nutrientes, hormonas, linfa y reproducción','Hígado   /   TC   ·   s0667',
     'Hasta aquí hemos seguido sobre todo el camino del oxígeno. ¿Cómo llegan los nutrientes a los tejidos?',
     'Junto con ellos circulan señales que permiten coordinar órganos separados por grandes distancias.')
acto('c_conjunto','torax','Un mismo','organismo','El aporte de oxígeno en conjunto','Órganos en su posición relativa   /   TC   ·   s0667',
     'Reunamos las piezas. En esta última comparación vamos a cambiar una variable por vez.',
     'Observá qué ocurre cuando circula menos sangre y qué ocurre cuando cada porción de sangre lleva menos hemoglobina.')
acto('','hematíe','Del alvéolo','a la célula','Anatomy Astra   /   Documental','Fuentes, autores y licencias en la guía y en el atlas',
     'Las imágenes de este recorrido combinan estudios de investigación, reconstrucciones tridimensionales y escenas ilustrativas.',
     'En el atlas podés detener cada proceso, revisar sus conexiones y consultar las fuentes de las observaciones.')
def ficha(modelo,titulo,coleccion,nota,*voz):
    num=len(actos)-14
    c=dict(id=f'acto_fuente_{num:02}',antes='',modelo=modelo,primera=titulo,segunda='|'.join(coleccion),titulo=titulo,
        grupo=f'Fuentes {num:02}',subtitulo='Datos de la película',credito=nota,frases=voz)
    n.capitulo(c)
    actos.append(c)
ficha('torax','Reconstruir el tórax',[
    'TC   /   110 estructuras en los estudios s0667 y s0187',
    'Wasserthal y col.   ·   TotalSegmentator 2.0.1   ·   CC BY 4.0',
    'Pulmón humano   /   Muestra de control CTR2',
    'Salditt, Frohn y col.   ·   Zenodo 3892637   ·   CC BY 4.0',
    'Anatomía macroscópica e histología de pulmón',
    'Yale Rosen   ·   Wikimedia Commons   ·   CC BY-SA 2.0'],
    'Reconstrucciones y recortes identificados en el atlas',
    'Para reconstruir una forma, primero tuvimos que decidir dónde terminaba cada tejido. Una modificación pequeña de ese límite puede cambiar el volumen que medimos.')
ficha('lung_upper_lobe_left','Ver el movimiento',[
    'Radiografías frontal y lateral',
    'Mikael Häggström   ·   Wikimedia Commons   ·   CC0 1.0',
    'Deslizamiento pleural   /   Registro en bucle',
    'Gillman y Kirkpatrick, 2012   ·   Suplemento 1   ·   CC BY 2.0',
    'Ventrículo izquierdo   /   Registro y ampliaciones',
    'Yuan y col., 2014   ·   Suplemento 2   ·   CC BY 2.0'],
    'Ecografías recortadas y anotadas por separado',
    'En la ecografía se conservó el orden de los fotogramas. Eso permite volver sobre un mismo instante y comparar la imagen completa con una región ampliada.')
ficha('heart','Escuchar y medir',[
    'Forma cardíaca media   /   Malla simplificada',
    'Rodero y col.   ·   Zenodo 4593739   ·   CC BY 4.0',
    'Electrocardiograma   /   Derivación II',
    'Wagner y col.   ·   PTB-XL 1.0.3   ·   CC BY 4.0',
    'Auscultación de maniquí   /   Cuatro fragmentos editados',
    'Torabi, Shirani y Reilly   ·   HLS-CMDS, UNIWA   ·   CC BY 4.0'],
    'El registro eléctrico y la anatomía proceden de estudios distintos',
    'Una curva y un sonido tienen algo en común. Cada uno conserva información que cambia con el tiempo. Para saber qué significan, necesitamos conocer el instrumento y las condiciones de registro.')
ficha('brain','Comparar volúmenes',[
    'Resonancia magnética   /   T1 con contraste y FLAIR',
    'Filimonova y col.   ·   OpenNeuro ds007045 v3.0.0   ·   CC0',
    'Anatomía de referencia   /   Ganglio',
    'Yao y Browne   ·   HuBMAP HBM532.TNXR.875   ·   CC BY 4.0',
    'Anatomía de referencia   /   Útero y anexos',
    'Browne y Schlehlein   ·   Human Reference Atlas   ·   CC BY 4.0'],
    'La superficie del encéfalo de esta portada procede de una TC',
    'La resonancia y la tomografía responden a propiedades físicas distintas. Aquí identificamos los estudios por separado para evitar confundir imágenes de personas distintas con una sola exploración.')
ficha('spleen','Observar una muestra',[
    'Mucosa intestinal   /   Figura 4 y figura 1',
    'Virta y col.   ·   2020 y 2022   ·   CC BY 4.0',
    'Filtración esplénica   /   Figura 2',
    'Qiang y col.   ·   PNAS, 2023   ·   CC BY 4.0',
    'Estructura del podocito   /   Figura 1',
    'Cunanan, Zhang, Peired y Barua   ·   2025   ·   CC BY 4.0'],
    'Figuras publicadas con ampliaciones y rótulos de Anatomy Astra',
    'Para interpretar una muestra hay que conocer su preparación y el tamaño de la región que estamos viendo. La barra de escala forma parte de la evidencia.')
ficha('mitocondria','De los átomos al modelo',[
    'Oxihemoglobina humana adulta   /   Ensamblaje 1',
    'Park y col.   ·   Protein Data Bank 2DN1   ·   CC0 1.0',
    'ATP sintasa humana   /   Cuatro estados observados',
    'Lai y col.   ·   Protein Data Bank 8H9S y afines   ·   CC0 1.0',
    'Ciclo del ácido cítrico   /   Reconstrucción histórica',
    'Krebs y Johnson, 1937   ·   Conferencia de Krebs, 1953'],
    'Superficies derivadas de las coordenadas y movimiento didáctico',
    'Las coordenadas de una proteína nos muestran cómo encajan sus partes en un estado concreto. Para interpretar el movimiento hacen falta otros experimentos.')
ficha('heart','Leer el movimiento',[
    'Ventilación   /   Presión y flujo con carga externa',
    'Clifton y col.   ·   PhysioNet xczc-3662   ·   CC BY 4.0',
    'RM cardíaca   /   Serie en reposo, S5',
    'Schilling y col.   ·   Zenodo 10639392   ·   CC BY 4.0',
    'Microscopía de segundo armónico   /   Tibial anterior',
    'Moo y Herzog   ·   Figura 1C, 2018   ·   CC BY 4.0'],
    'Relectura, animación de señales y reglas añadidas en el visor',
    'Una regla solo es útil si conocemos su escala. En las guías de medición volvimos al material publicado para que puedas recorrer los pasos de cada cálculo.')
ficha('kidney_left','Medir y comparar',[
    'Macroanatomía de la pierna   /   BodyParts3D',
    '© The Database Center for Life Science   ·   CC BY 4.0',
    'PET    /   Captación en el sóleo al caminar',
    'Kolk y col.   ·   Figura 3, 2019   ·   CC BY 4.0',
    'Microscopía renal   /   Controles y grupos clínicos',
    'da Silva y col.   ·   Figura 1 y tabla 2, 2020   ·   CC BY 4.0'],
    'Gráficos, capas y selección de regiones añadidas por Anatomy Astra',
    'El valor que leemos en una parte de la imagen puede ser distinto del promedio de muchas muestras. Por eso indicamos en cada comparación a qué grupo o región pertenece el resultado.')
ficha('lung_upper_lobe_right','Del grabado al registro',[
    'De pulmonibus   /   Lámina de Marcello Malpighi, 1661',
    'Biblioteca Nazionale Centrale di Roma   ·   Dominio público',
    'Láminas de C. S. Roy y S. Ringer   /   F. Huth',
    'Journal of Physiology, 1879 y 1883   ·   Dominio público',
    'Frotis sanguíneos de rana y humano   /   Comparación actual',
    'Martyniuk, Kovalova y Marchuk   ·   CC BY-SA 4.0'],
    'Documentos históricos, anotación contemporánea y reencuadres',
    'En un grabado leemos lo que el observador decidió representar. En la tinta de un instrumento reconocemos una señal. Reconstruir el aparato permite preguntar qué movimiento dejó esa marca.')
ficha('mitocondria','Máquinas moleculares',[
    'Actomiosina   /   Doran y col. y estudios afines',
    'PDB   ·   8EFI, 8EFH, 8EFD, 8EFE, 37PY y 1FMW',
    'ATP sintasa humana   /   Lai y col.',
    'PDB   ·   8H9S, 8H9T, 8H9V y 8H9U',
    'GLUT4 y mapa de densidad   /   Yuan y col.',
    'PDB 7WSM   ·   EMD-32760   ·   CC0 1.0'],
    'Los movimientos entre las estructuras publicadas son ilustrativos',
    'Varios estados de una proteína permiten estudiar el movimiento de sus partes. Las posiciones intermedias de la animación sirven de guía para seguir ese cambio.')
ficha('stomach','La forma y el entorno',[
    'Mioglobina   /   Oxígeno y grupo hemo',
    'PDB   ·   1MBO, rayos X   ·   CC0 1.0',
    'Predicción de mioglobina   /   AlphaFold DB',
    'AF-P02185-F1 v6   ·   EMBL-EBI y Google DeepMind   ·   CC BY 4.0',
    'Bomba gástrica y pepsina   /   Rayos X',
    'PDB   ·   6JXH y 1PSN   ·   CC0 1.0'],
    'Estructuras de especies distintas, identificadas en cada plano',
    'La forma de una proteína ayuda a explicar su función. Para saber si un cambio químico modifica esa función, necesitamos relacionar la forma con una medición.')
ficha('heart','Dianas y tratamiento',[
    'Fibrinógeno y trombina',
    'PDB   ·   3GHG y 2A45   ·   CC0 1.0',
    'Salbutamol y receptor beta dos   /   Yang y col.',
    'PDB 7DHI   ·   EMD-30681   ·   CC0 1.0',
    'Apixabán y factor Xa   /   Pinto y col.',
    'PDB   ·   2P16   ·   CC0 1.0'],
    'Coordenadas depositadas, cortes de densidad y rótulos añadidos',
    'Una imagen puede mostrar una molécula unida a su diana. Los efectos en personas se estudian aparte. Para eso, cada caso vuelve a las mediciones clínicas y a los límites de la evidencia.')
ficha('hematíe','Anatomy Astra',[
    'Dirección de la visualización',
    'Anatomía por sistemas   ·   Del alvéolo a la célula',
    'Modelado, simulación y captura',
    'Body Design   /   Anatomy Astra   ·   Unreal Engine 5.9',
    'Narración y montaje',
    'Voz sintética en español   ·   Piper   /   FFmpeg'],
    'Bibliografía, autores, cambios y licencias en la guía de la película',
    'Podés volver a cada escena desde los capítulos del documental. El atlas contiene los modelos, las fuentes y las explicaciones que acompañan este recorrido.')
(aqui/'cartelas.json').write_text(json.dumps(actos,ensure_ascii=False,indent=1),'utf8')
print('Total',sum(c['duracion']for c in actos),len(actos))

