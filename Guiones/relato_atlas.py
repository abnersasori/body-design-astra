"""Capítulos humanos del atlas. Una frase es una toma con tiempo propio, aunque contenga varias oraciones."""
import json
from pathlib import Path
d=Path(__file__).resolve().parent/'atlas'
ref={
"nh":["NHLBI · Cómo funcionan los pulmones","https://www.nhlbi.nih.gov/es/salud/pulmones/sistema-respiratorio"],
"control":["NHLBI · Control de la respiración","https://www.nhlbi.nih.gov/es/salud/pulmones/controles-respiratorios-del-cuerpo"],
"va":["NCBI Bookshelf · Ventilación y perfusión","https://www.ncbi.nlm.nih.gov/books/NBK539907/"],
"fi":["NCBI Bookshelf · Fisiología del pulmón","https://www.ncbi.nlm.nih.gov/books/NBK545177/"],
"inter":["NCBI Bookshelf · Intercambio gaseoso","https://www.ncbi.nlm.nih.gov/books/NBK557542/"],
"conf":["Microscopía confocal del alvéolo humano · PMID 19213792","https://pubmed.ncbi.nlm.nih.gov/19213792/"],
"hb":["NHLBI · Trayecto de la sangre","https://www.nhlbi.nih.gov/es/salud/corazon/flujo-sanguineo"],
"ct":["Wasserthal y cols. · TotalSegmentator v2.0.1 · CC BY 4.0","https://zenodo.org/records/10047292"],
"paper":["Wasserthal y cols. · Radiology AI, 2023","https://pubmed.ncbi.nlm.nih.gov/37795137/"],
"bron":["NHLBI · Bronquitis","https://www.nhlbi.nih.gov/es/salud/bronquitis"],
"dx":["Kinkade y Long · Acute Bronchitis, 2016","https://www.aafp.org/pubs/afp/issues/2016/1001/p560.html"],
"ruido":["MSD · Sibilancias. Alcance clínico del sonido","https://www.msdmanuals.com/es/professional/trastornos-pulmonares/s%C3%ADntomas-de-los-trastornos-pulmonares/sibilancias"],
"rayos":["RadiologyInfo · Radiografía de tórax","https://www.radiologyinfo.org/es/info/chestrad"],
"espiro":["NHLBI · Pruebas pulmonares","https://www.nhlbi.nih.gov/es/salud/pruebas-pulmonares"],
"malp":["Malpighi · De pulmonibus. Ejemplar histórico de Oxford","https://lister.site.ox.ac.uk/de-pulmonibus-observationes-anatomicae"],
"r1":["Sydney Ringer · Contracción del ventrículo (1882)","https://pubmed.ncbi.nlm.nih.gov/16991333/"],
"r2":["John Hutchinson · Estudio de la capacidad pulmonar (1846)","https://pubmed.ncbi.nlm.nih.gov/20895846/"],
"vats":["Anatomía de la lobectomía superior derecha · 2023","https://pmc.ncbi.nlm.nih.gov/articles/PMC9830912/"],
"tor":["Lobectomía toracoscópica de un solo acceso","https://pmc.ncbi.nlm.nih.gov/articles/PMC11184489/"],
"cts":["CTSNet · Técnica de lobectomía superior derecha, 2024","https://www.youtube.com/watch?v=GY5mU4Ly8YE"],
"ren":["NIDDK · Función de los riñones","https://www.niddk.nih.gov/health-information/kidney-disease/kidneys-how-they-work"],
"tfg":["NCBI Bookshelf · Filtración glomerular","https://www.ncbi.nlm.nih.gov/books/NBK500032/"],
"rO2":["Oxigenación renal y enfermedad renal crónica","https://pmc.ncbi.nlm.nih.gov/articles/PMC5487476/"],
"rh":["Historia de la medición del filtrado glomerular","https://pmc.ncbi.nlm.nih.gov/articles/PMC8675900/"],
"smith":["Shannon y Smith · Aclaramiento de inulina, 1935","https://pubmed.ncbi.nlm.nih.gov/16694313/"],
"erit":["NIDDK · Anemia y enfermedad renal crónica","https://www.niddk.nih.gov/health-information/kidney-disease/anemia"],
"bold":["Prasad y cols. · Resonancia BOLD renal","https://pubmed.ncbi.nlm.nih.gov/8989140/"],
"bold2":["Limitaciones de BOLD en el riñón","https://pmc.ncbi.nlm.nih.gov/articles/PMC6106642/"]
}
cap=[]
def toma(id,titulo,sub,refs,texto,seccion='normal',tipo='modelo',**kw):
    txt=[t.strip() for t in texto.strip().split('\n') if t.strip()]
    for t in txt:
        if len(t)>192:print('revisar',id,len(t))
    cap.append(dict(id=id,titulo=titulo,subtitulo=sub,tipo=tipo,seccion=seccion,frases=txt,fuentes=[ref[k] for k in refs.split()],**kw))
def guarda(k):
    (d/(k+'.json')).write_text(json.dumps(cap,ensure_ascii=False,indent=1),'utf8')
    print(k,len(cap),sum(len(c['frases']) for c in cap));cap.clear()
toma('p_aire','El primer aliento','Del tórax a los alvéolos, y de ahí a una célula','nh fi ct paper',"""
Tomá aire. Sin pensarlo, acabás de poner en movimiento varios sistemas del cuerpo. Vamos a seguir un poco de ese oxígeno hasta el interior de una célula.
Empezá por ubicar los dos pulmones. Son las superficies que ves a ambos lados del corazón. El derecho está a tu izquierda, porque miramos el cuerpo de frente.
El pulmón derecho tiene tres lóbulos. El izquierdo tiene dos y deja una concavidad para el corazón. Las líneas que los separan se llaman cisuras.
Este volumen se reconstruyó a partir de cortes de una tomografía real. Los colores, la separación de los lóbulos y el movimiento de la respiración se añadieron para explicarlo.
Ahora ocultamos los tejidos vecinos. Por la tráquea llega aire. Por las arterias pulmonares llega sangre que ya entregó parte de su oxígeno al cuerpo.
La sangre sale por las venas pulmonares hacia la aurícula izquierda. En la espiración sale por la vía aérea parte del dióxido de carbono que trajeron los tejidos.
Antes de seguir a la sangre, fijate en una pregunta. El pulmón carece de un músculo capaz de inflarlo por sí solo. Entonces, ¿qué hace que entre el aire?
""",tipo='anatomía')
toma('p_presion','Una diferencia de presión','El diafragma, la pleura y el volumen de aire','nh fi control',"""
Seguí la cúpula situada bajo los pulmones. Es el diafragma, un músculo que separa el tórax del abdomen.
Al contraerse, la cúpula baja. Los músculos intercostales también pueden elevar las costillas. El volumen disponible en el tórax aumenta.
La superficie de cada pulmón está cubierta por una hoja de pleura. Otra hoja reviste por dentro la pared torácica. Entre las dos hay una película de líquido.
Las hojas se deslizan, pero se mantienen acopladas. Cuando la pared se expande, la presión del espacio pleural se vuelve más negativa con respecto a la atmósfera.
Así aumenta la diferencia entre la presión del interior de los alvéolos y la que los rodea. El pulmón se distiende y la presión del aire alveolar baja un poco.
Esa pequeña diferencia con el exterior impulsa el aire hacia dentro. Al final de la inspiración las presiones del aire se igualan y el flujo se detiene.
Mientras el diafragma se relaja, el retroceso elástico del pulmón favorece la salida de aire. En reposo, esta fase suele ser pasiva.
Mirá el cambio de sentido del flujo en la curva. El pulmón conserva aire después de una espiración normal. La cifra de volumen solo indica cuánto cambió durante este ciclo.
""")
toma('p_ramas','El árbol del aire','Del bronquio al bronquiolo respiratorio','nh va fi',"""
El aire de la tráquea encuentra una bifurcación llamada carina. A partir de ahí los dos bronquios principales conducen aire a cada pulmón.
Cada división abre caminos nuevos. Al principio el cartílago sostiene la pared. En las ramas pequeñas, los bronquiolos, ya no hay placas de cartílago.
El músculo liso de la pared puede cambiar el calibre. Para la misma diferencia de presión, un tubo más estrecho deja pasar menos aire por segundo.
En un tubo rígido y recto, con flujo laminar, reducir el radio a la mitad multiplica la resistencia por dieciséis. En el pulmón real hay ramas en paralelo y paredes móviles.
El modelo calcula la presión que hace falta para estirar el pulmón y la que se pierde al mover aire. Podés variar el radio en la vista de conexiones.
Hasta el bronquiolo terminal, el aire viaja por la zona de conducción. Más adelante empiezan a aparecer alvéolos en la pared y comienza el intercambio.
""")
toma('p_saco','Alvéolos en tres dimensiones','Una pared compartida y una red capilar','conf nh va',"""
Al final de un conducto, los alvéolos aparecen como cavidades vecinas. Comparten tabiques con redes de capilares muy próximas al aire.
Los espacios oscuros en este corte representan aire. Los tabiques finos que quedan entre ellos contienen tejido conjuntivo, células y vasos.
Una sección plana corta a distintas alturas espacios de tres dimensiones. Por eso, dos perfiles de distinto tamaño pueden pertenecer a cavidades parecidas.
La mayor parte de la superficie de intercambio está cubierta por células aplanadas, los neumocitos de tipo uno.
Otras células más cúbicas, los neumocitos de tipo dos, producen surfactante. Es una mezcla rica en lípidos y proteínas que reduce la tensión superficial.
La interfaz de aire y líquido tiende a reducir su área. El surfactante reduce esa fuerza y facilita que los alvéolos permanezcan abiertos durante la espiración.
Ahora vamos a seguir el trayecto más corto entre este aire y la sangre que circula junto a él.
""")
toma('p_barrera','A través de la barrera','El oxígeno cruza la pared y el eritrocito sigue dentro','inter va nh',"""
De un lado hay aire húmedo. Del otro hay plasma y glóbulos rojos dentro de un capilar. Acercate al límite entre los dos.
El oxígeno se disuelve en la fina película líquida. Atraviesa el epitelio alveolar, una región de láminas basales muy próximas y el endotelio del capilar.
Después recorre el plasma y atraviesa la membrana del glóbulo rojo. Los puntos que se mueven son una representación del flujo neto de moléculas.
¿Qué decide el sentido? En reposo suele haber una presión parcial de oxígeno más alta en el alvéolo que en la sangre venosa que acaba de llegar.
Las moléculas se mueven en los dos sentidos. Mientras exista esa diferencia, pasan más hacia la sangre que hacia el alvéolo.
El dióxido de carbono tiene un gradiente en sentido contrario. Al pasar al espacio aéreo se incorpora al gas que vamos a espirar.
Fijate en el límite del vaso. Los glóbulos rojos avanzan dentro del capilar. Lo que atraviesa la barrera en este intercambio son gases.
""")
toma('p_hematie','Un capilar a 200 aumentos','Escala ilustrativa y recorrido del glóbulo rojo','va inter hb',"""
Cambiamos la escala para seguir un glóbulo rojo. Los doscientos aumentos son una referencia visual. El tamaño aparente depende de la pantalla.
Un glóbulo rojo humano mide alrededor de siete u ocho micrómetros de diámetro. Su forma de disco hundido en el centro y su membrana flexible le permiten deformarse.
En muchos capilares pasa casi en fila con los demás. Dentro de cada glóbulo hay millones de moléculas de hemoglobina.
Cada molécula de hemoglobina adulta tiene cuatro grupos hemo. El hierro de cada grupo puede unir una molécula de oxígeno de forma reversible.
La unión facilita que siga entrando oxígeno desde el plasma. La fracción de sitios ocupados se llama saturación. La cantidad total depende también de cuánta hemoglobina haya.
El cambio de color resalta la carga de oxígeno. La sangre menos oxigenada es roja oscura y la más oxigenada es de un rojo más vivo.
El glóbulo sale ahora hacia una vénula pulmonar. La sangre de muchas vénulas termina confluyendo en las venas que llegan al corazón.
""")
toma('p_equilibrio','Aire y sangre en pareja','Ventilación, perfusión y control por dióxido de carbono','va control fi',"""
Para que haya intercambio, el alvéolo debe recibir aire y el capilar debe recibir sangre. A la primera llegada la llamamos ventilación. A la segunda, perfusión.
Mirá las dos regiones. Si una recibe sangre pero muy poco aire, la sangre que sale de ella conserva menos oxígeno. Después se mezcla con la de otras regiones.
Si llega aire pero casi no llega sangre, parte de esa ventilación se desperdicia. No hay suficientes glóbulos circulando para llevarse el oxígeno.
El dióxido de carbono que producen las células también necesita ese circuito. La sangre transporta gran parte en forma de bicarbonato.
Al entrar al glóbulo rojo, el dióxido de carbono reacciona con agua. La anhidrasa carbónica acelera la reacción reversible que forma bicarbonato y protones.
En los pulmones, la reacción puede invertirse. Al eliminar dióxido de carbono en el aire espirado ayudamos a regular la acidez de la sangre.
Cuando el dióxido de carbono aumenta, cambian señales químicas que llegan al centro respiratorio. La respuesta del ciclo siguiente puede modificar el ritmo y la profundidad.
Sigamos ahora la sangre que acaba de recoger oxígeno. El viaje hasta un músculo va a necesitar una bomba, válvulas y una red de vasos.
""")
guarda('pulmon')

