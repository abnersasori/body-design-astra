"""Índice local de Anatomy Astra. Ejecutar al añadir o editar Guiones/atlas/*.json.
Las lecciones fx_ se leen con el resto del catálogo. aula.json aporta solo vínculos.
Solo genera datos. No se conecta a la red, ni ejecuta el modelo durante la consulta.
Requiere el snapshot local de paraphrase-multilingual-MiniLM-L12-v2 (Apache-2.0),
NumPy, tokenizers y ONNX Runtime. La caché incremental se guarda bajo Saved/Busqueda.
"""
from __future__ import annotations
import os
os.environ["TOKENIZERS_PARALLELISM"]="false"
os.environ["OPENBLAS_NUM_THREADS"]="1"
os.environ["MKL_NUM_THREADS"]="1"
os.environ["OMP_NUM_THREADS"]="1"
from pathlib import Path
from texto_atlas import presentar
from collections import Counter,defaultdict
import base64,hashlib,json,math,re,sys,time,unicodedata
import numpy as np

BASE=Path(__file__).resolve().parents[1]
ATLAS=BASE/"Guiones/atlas"
SALIDA=BASE/"Content/Datos/Astra/indice.json"
CACHE=BASE/"Saved/Busqueda"
N=384
MODELO="sentence-transformers/paraphrase-multilingual-MiniLM-L12-v2"
def plano(s):
    s=unicodedata.normalize("NFKD",str(s).lower()).replace("β","beta").replace("α","alfa")
    s="".join(c for c in s if not unicodedata.combining(c))
    s=re.sub(r'[^a-z0-9]+',' ',s)
    return s.strip()

# Variantes para recuperar evidencias, nunca se insertan en la respuesta generada.
# Se aplican a la consulta y al documento, antes del cálculo de frecuencias.
FAMILIAS="""
oxigeno|o2|oxigenacion|oxigena|oxigenada|oxigenado
co2|dioxido de carbono|anhidrido carbonico|gas carbonico
atp|a te pe|adenosin trifosfato|trifosfato de adenosina|adenosina trifosfato
adp|a de pe|adenosin difosfato
nadh|ene a de hache
gtp|ge te pe
acetilcoa|acetil coenzima a|acetil coa
glucosa|azucar|azucares
krebs|kreb|crebs|ciclo del citrato|ciclo del acido citrico|ciclo de los acidos tricarboxilicos|tca
atpsintasa|atp sintasa|a te pe sintasa|atp sintetasa|a te pe sintetasa
pulmon|pulmones|pulmonar|pulmonares
alveolo|alveolos|alveolar|alveolares|alveolo pulmonar
inspiracion|inhalacion|inspirar|inhala|entra aire|aspira|aspirar|inspiramos
espiracion|exhalacion|espirar|exhalar|exhala|expulsa aire|espiramos
respiracion|respira|respiramos|respirar|respiratorio|respiratoria|respiratorias
capilar|capilares
bronquio|bronquios|bronquial|bronquiales
bronquiolo|bronquiolos|bronquiolar
estetoscopio|fonendoscopio|auscultacion|auscultar|ausculta|audifonos del medico
sibilancia|sibilancias|silbido|silbidos
roncus|ronquidos|ronquido
patogeno|patogenos|germen|germenes
eritrocito|hematies|hematie|eritrocitos|globulo rojo|globulos rojos|glovulos rojos|celula roja
sangre|sanguineo|sanguineos|sanguinea|sanguineas
hemoglobina|hb
circulacion|circulatorio|circulatoria|circuito circulatorio
vaso|vasos
arteria|arterias|arteriales|arterial
vena|venas|venoso|venosa|venosas|venosos
corazon|cardiaco|cardiaca|cardiacos|cardiacas|corazones
coronaria|coronarias|coronario|coronarios
aorta|aortico|aortica|aorticas
auricula|auriculas|auricular|auriculares|atrio|atrios
ventriculo|ventriculos|ventricular|ventriculares
valvula|valvulas|valvular|valvulares
pulso|pulsos|impulso|impulsos
electricidad|electrico|electrica|electricos|electricas|electrofisiologia
bombeo|bombea|bombear|bombeando
infarto|infarto agudo de miocardio|ataque cardiaco|ataque al corazon
trombo|trombos|coagulo|coagulos|trombosis|coagulacion
embolia|embolo|embolos|tromboembolia
isquemia|isquemico|isquemica
ictus|accidente cerebrovascular|acv|infarto cerebral
probomba|insuficiencia cardiaca|fallo cardiaco|falla cardiaca|corazon debil
edema|hinchazon
musculo|musculos|muscular|musculares|musculatura
contraccion|contrae|contraen|contraer|contraerse|contracciones|acorta|acortan|acortamiento
relajacion|relaja|relajar|relajarse
calcio|ca2
celula|celulas|celular|celulares
mitocondria|mitocondrias|mitocondrial|mitocondriales
tejido|tejidos
nervio|nervios|nervioso|nerviosa|nerviosas
neurona|neuronas|neuronal
cerebro|encefalo|cerebral|cerebrales
ojo|ojos|ocular|oculares
vision|vista|visual
piel|cutaneo|cutanea|cutaneos|cutaneas
hueso|huesos|osea|oseo|oseos|oseas|esqueleto|esqueletico
rinon|rinones|renal|renales
orina|urinario|urinaria|diuresis
glomerulo|glomerulos|glomerular
filtracion|filtrado|filtra|filtrar
higado|hepatico|hepatica|hepaticos|hepaticas
digestion|digestivo|digestiva|digerir
intestino|intestinal|intestinales|intestinos
glandula|glandulas|glandular
tiroides|tiroidea|tiroideo
insulina|insulinica
linfa|linfatico|linfatica|linfaticas|linfaticos
inmunidad|inmunitario|inmunitaria|inmune
hormona|hormonas|hormonal|hormonales|endocrino|endocrina
reproduccion|reproductor|reproductora
ovario|ovarios|ovarico|ovarica
testiculo|testiculos|testicular
ecg|electrocardiograma|electrocardiografia|electrocardiografo|electro|ekg
rx|radiografia|radiografias|rayos x|rayo x|placa de torax|radiografica|rayos equis
tc|tac|ct|tomografia computarizada|tomografia computada|tomografia axial computarizada|escaner
resonancia|resonancia magnetica|resonancia nuclear magnetica|rmn|mri|rm
ecografia|ultrasonido|ultrasonidos|ultrasonografia|ecocardiografia|ecocardiograma|eco
microscopio|microscopia|microscopica|microscopico
criomicroscopia|crioem|crio em|crio me|criomicroscopio
espectroscopia|espectrometria de resonancia
reconstruccion|reconstruir|reconstruye|reconstruyo|reconstruyeron|reconstrucciones|reconstruida|reconstruido
tridimensional|3d|tres dimensiones|tridimensionales
modelo|modelos|modelar|modelado
imagen|imagenes|imagenologia
operacion|operar|cirugia|quirurgica|quirurgico|intervencion quirurgica
historia|historico|historica|historicamente|descubrir|descubrimiento|descubre|descubrio|descubrieron|demostro|demostraron|supieron|averiguaron|quien|quienes|primera vez
experimento|experimentos|experimental|experimentales
evidencia|estudio|estudios|documentacion|paper|papers|articulo|articulos|fuente|fuentes|publicacion|publicaciones|referencia|referencias|datos reales|bibliografia|investigacion|investigaciones|doi|pmid|documento|documentos
medicion|medir|midieron|midio|mediciones|instrumental|medido|medida|mide|miden|determino|detecto
patologia|patologias|enfermedad|enfermedades|enfermo|enferma|lesion|dano|patologica|danado|danada|danados|enfermos
"""
ALIAS={}
for fila in FAMILIAS.strip().splitlines():
    variantes=fila.split('|')
    for v in variantes[1:]:ALIAS[v]=variantes[0]
# Se conservan terminología técnica, nombres, siglas y números identificadores.
PARAR=set("""a al alguno alguna algunas algunos alla alrededor algo aquel aqui ahora asi aunque antes bajo bastante cada casi con como contra cual cuales cuando cuanto cuantas cuantos cuanta de del desde dentro despues donde durante e el ella ellas ellos en entre era es esa ese esas esos eso esta este estos estas esto estando estan estamos estuvo estaba estar estara sobre su sus este hacer hace haces hacia hacemos hace hizo hay he ha hemos habia han hay incluso la las lo los le les mas menos muy mi mis mientras mucha mucho muchos muchas nos nuestro nuestra otra otro otras otros para pero puede pueden puede poder puedo por porque que quiero quieres quiera querria quisiera queremos se sea ser si sin solo son su sus tambien tanta tanto tan te tiene tenemos tienen tener tengo todo todos toda todas tu tus un una unos unas uno usando usa usada usado usan usar utilizo utilizamos utilizar utiliza utilizas utilizado y ya o me dime decime puedes podes podrias mostrame muestra muestrame explicame explicar explica hablame busca buscar busco dame ensename ensenar ver ve veo vemos exactamente saber necesito informa informacion ejemplo favor porfavor contame encuentra encontrar veria verian ocurre pasa llega llegar da forma formar podria sucede realiza significa significa va van tomando poner pon llama llamado llamada mostrar ver ves visto ir voy entonces como mismos misma mismo primeros paso pasos proceso algo principal papel funcion funciones funciona funcionamiento hace trabajo relacion relaciona relacionan depende interviene afecta conecta conecta relacionar entre diferencia diferencias normal normales nivel tipo lugar parte partes parece tiene gracias acerca aparece tema reciente real realmente consulta resultado resultados analisis dato datos manera mecanismo solucion leer mejor cual esto sino permite queremos presentacion detalle detalles contenido""".split())
INTENCION={'historia','experimento','evidencia','patologia','medicion'}
GENERICOS=INTENCION|{'imagen','modelo','tridimensional','tecnica','tecnicas','observacion','sistema','sistemas','cientifico','cientifica','cambio','cambios','persona','humano','nivel'}
PARAR.update({'sistema','sistemas','cientifico','cientifica','persona','humano','humana','tecnica','tecnicas','observa','observar','afecta','primero','segundo','dos','tres','cuatro','cinco','seis','siete','ocho','nueve','diez','mil','cien','veinte','ciento','novecientos','grande','pequeno','pequena','debe','debido','mucho','vuelve','diferentes','fueron','segun','observamos','bajo','aqui','dentro','alcanzar','causa','efecto','produce','provoca','pasar','pasando','fue','sale','entra','libro','equipo','lado','recibe','encuentra','tipo','completo','completa','existir','llamamos','dos','que','veces','vez','poder','primera','primero','durante','deja','punto','tal','siguiendo','ocurrio','explicar','misma','hacia','asi','sirve','funcionan','hacen','sirven','haciendo','ocurren','pasa','tenemos','bien','compara','comparar','comparacion','estudia','corresponde','evidencias','utilizado'})
PARAR.update("""casi mejor podria no cierto aquello ayer hoy manana unos ahora precio cuesta colores color azul azules rojo verde amarillo pelicula construyo construir envia nombre respuesta pregunta propia explicacion ayudan importante conozco entender llegar llego sepa cuento cuenta hace medicina medico medicos parte producido sujeto visualizar formar forman caso encargado""".split())
# Vocabulario clínico y formas comunes de hablar. El índice nunca guarda las
# preguntas de prueba. Las equivalencias se aplican a los textos y a la consulta.
EXTRA="""
inflamacion|inflamarse|inflama|inflaman|inflamado|inflamada|inflamatorio|inflamatoria
deformacion|deformarse|deforma|deforman|deformable
renovacion|renueva|renuevan|renovarse|remodelar|remodelado
reduccion|disminucion|reducir|reducirse|reduce|disminuye|reducido|reducida
aumento|aumentan|aumenta|aumentar|incremento
intercambio|intercambian|intercambia|intercambiar
resistencia|resistente|resistentes
dificultad|dificil|dificulta|dificultan
recuperacion|recupera|recuperarse|recuperan|recuperar
regulacion|regular|regula|regulan
hepatocito|hepatocitos
podocito|podocitos
cresta|crestas
perdida|perder|pierde|pierden|pierdo
fuerza|fuerzas
oxigeno|o 2
ptbxl|ptb xl
eritropoyetina|epo
falta|escasez|insuficiente
evidencia|publicaron|pubmed|bibliografia cientifica
integracion|conexiones entre sistemas|sistemas juntos|juntos los sistemas|sistemas se comunican|comunican los sistemas|comunican los organos|relacionan los sistemas|relacionan los organos|un sistema con el otro|varios sistemas|todos los sistemas
probomba|falla de bomba|fallo de bomba|falla de bombeo|fallo de bombeo
capa|capas|superponer capas
microcanal|microcanales
isotopo|isotopos
ranura|ranuras
microtomografia|micro tc|micro tac|micro ct|microct|microtc|microtomografia computarizada
ecografia|sonografia
glucemia|glicemia|azucar en la sangre|glucosa sanguinea|azucar en sangre
vasopresina|hormona antidiuretica|adh
acuaporina|acuaporinas|aqp2
orina|orinamos|orinar
tubulo|tubulos|tubular|tubulares
glomerulo|glomerulares
rotacion|gira|giro|girar|girando|giraba
pared|paredes
espesor|grosor|engrosamiento|engrosa
epitelio|epitelios|epitelial|epiteliales
miocardio|miocardica|miocardico
contractilidad|fuerza de contraccion
lobectomia|lobectomias
posoperatorio|despues de la operacion|despues de una operacion|recuperacion tras cirugia|despues de una lobectomia|tras la lobectomia|postoperatorio
regurgitacion|no cierra|cierra mal|no sella|se devuelve|reflujo mitral|fuga mitral
estenosis|estrechamiento
calor|termorregulacion|temperatura corporal|regular la temperatura|regulacion termica|enfriarse
bajo|baja|bajos|bajas|bombea poco|bombea menos|poco bombeo
eritrocito|globulorojo
estetoscopio|estetoscopios|auscultar el torax
bronquitis|bronquitis aguda
diagnostico|diagnosticar|diagnostican|diagnostica
ruido|ruidos|sonidos|sonido|suena|escucha|escuchan|escuchar|oye|oyen
ph|pe hache|acidez
nefrona|nefronas
filtracion|filtran|filtrada|filtrados
perfusión|riego sanguineo
trombo|coagulacion sanguinea
oxigeno|oxigenar|oxigena|oxigenan|oxigenadas|oxigenados|oxigenarse
consumo|consume|consumen|consumir
fibra|fibras
sarcomero|sarcomeros
musculo|musculoesqueletico
placa|union neuromuscular|placa neuromuscular
densitometria|densitometria osea|absorciometria|dexa
glioblastoma|glioblastomas
mascara|mascaras|segmentacion|segmentar|segmentado
voxel|voxeles
espirometro|espirometros
espiracion|espirado|espirada
pulso|pulsatil
patologia|alteracion patologica
experimento|experiencia experimental|experimento historico
propuesta|propuestas|hipotesis|formulacion|planteamiento|plantearon|planteo
suelta|soltar|soltarse|sueltan|soltado|soltada|desprender|desprenderse|desprende|desprenden|desprendimiento
sudor|sudoracion|sudar|sudamos
calor|enfria|enfrian|enfriar|enfriamiento|regulacion de temperatura
ejercicio|ejercicios|ejercitarse|correr|corredor|corredores|carrera a pie|esfuerzo fisico
humedad|humedo|humeda|humedos|humedas
extremo|extrema|extremos|extremas|excesivo|excesiva|excesivos|excesivas
difusion|difundir|difunde|difunden|difundirse
sentido|direccion
circulacion|aparato circulatorio
integracion|integrar|integrados|integradas|integran
bajo|baje|bajen|bajara|bajaran
reduccion|disminuya|disminuyan|disminuir|disminuyen|reduzca|reduzcan
aumento|aumente|aumenten|incrementa|incremente|incrementan|suba|suban
historia|descubren|descubria|descubrian|descubriera|descubrio|averiguo|averiguaron
historia|investigo|investigaron|comprobaron|comprobo|descubierto|hallaron|determinaron|identifico|quien fue
medicion|cuantifica|cuantifico|cuantificar|estimaron|examino|examina|evaluaron
evidencia|trabajo cientifico|trabajo de investigacion|que trabajo|que trabajos|referencias cientificas|fuente original|informacion oficial|cita|citas|papers cientificos|documentacion oficial|publicado|publico|informe|investigadores|autores|autor|ensayo cientifico
movimiento|mueve|mueven|moverse|moviéndose|mover
glut4|glut 4|glut cuatro|glutcuatro|glut-4|transportador de glucosa 4
fdg|f dg|efe de ge|18f fdg|fluorodesoxiglucosa|fluorodesoxiglucosa marcada
pet|pet tc|tomografia por emision de positrones
soleo|soleos|soleus
captacion|captan|capta|captado|captada
marcha|caminata|caminando|caminar|camina|caminaron
vesicula|vesiculas
membrana|membranas
transportador|transportadores|transportadora|transportadoras
transporte|transportan|transportar|pasaje|pasajes
maduracion|madurar|madura|maduran|madure|maduren|maduraba|maduraban|madurando
agrupacion|agrupaciones|agrupar|agruparse|agrupa|agrupan|agrupe|agrupen|junta|juntan|juntarse|junten|junte|juntar
union|uniones|se pega|se pegan|se adhiere|se adhieren|adherirse
estirar|estira|estiran|estiramiento|estiramientos|estirarse|estirado|estirada|estiraron
perdida|pierda|pierdan|pierden|perdemos|perdamos|perdera|perderan|perdido|perdida
proteccion|a salvo|protegerlo|protegerla
marcha|caminamos|caminan|caminaron|caminaba|caminaban|caminas
comer|come|comen|comemos
anticuerpo|anticuerpos
proteina|proteinas|proteico|proteica|proteicas|proteicos
peptido|peptidos
aminoacido|aminoacidos
enzima|enzimas
temperatura|temperaturas
calor|termico|termica|termicas|termicos|calienta|calientan|calentarse|calentar|calentarla|calentarlas|calentamiento|calentado|calentada
plegamiento|plegadas|plegada|plegado|plegados|plegarse|plegar|plega|pliega|pliegan
desnaturalizacion|desnaturaliza|desnaturalizarse|desnaturalizan|desnaturalizar|despliega|desplegarse|desplegar|despliegue|despliegan|desnaturalizada|desnaturalizadas
carga|cargas
contacto|contactos
chaperona|chaperonas|proteinas auxiliares
prediccion|predecir|predice|predicciones|predicen
alphafold|alpha fold
espectrometria|espectrometro|espectrometrica
plaqueta|plaquetas|plaquetaria|plaquetario
protofibrilla|protofibrillas
banda|bandas
factorxiii|factor xiii|factor trece|factor 13|factor xiiia
estabilidad|refuerza|reforzar|estabiliza|estabilizar|estabilizado|estabilizacion
cristalografia|cristalografica
citocalasina|citocalasina b|citocalasina be|cytochalasin b
ph|p h|phmetria|ph metria
estomago|gastrico|gastrica|gastricos|gastricas|intragastrica|intragastrico|estomacal
reflujo|erge|reflujo gastroesofagico|enfermedad por reflujo gastroesofagico
esofago|esofagica|esofagico|esofagicas
secrecion|secretar|secreta|secretan|secreciones
parietal|parietales
proton|protones
bomba|bombas
acido|acidos|acida|acidas
proteccion|protege|protegen|proteger|protegerse|protegido|protegida
persistencia|persiste|persisten|persistir|persistente|persistentes|continuar|continua|continuar|continuan
24h|24 h|24 horas|veinticuatro horas|veinticuatro h
sensor|sensores|sonda|sondas
mediana|medianas
bloqueo|inhibir|inhibe|inhiben|inhibicion|inhibidor|inhibidores|inhibida|inhibidas|inhibido|bloquea|bloquean|bloquear|bloqueado|bloqueada
diana|dianas|blanco molecular|objetivo molecular|blanco terapeutico|objetivo terapeutico|sitio de accion|donde actua|sobre que actua
efectofx|mecanismo de accion|mecanismos de accion|como actua|como actuan|accion farmacologica
farmacologia|farmacologico|farmacologica|farmacologicos|farmacologicas|farmacodinamia|farmacodinamica|farmaco|farmacos|medicamento|medicamentos|medicacion|tratamiento|tratamientos|terapia|terapias|terapeutica|terapeutico|tratamiento farmacologico|mecanismo terapeutico|tratar
riesgo|riesgos|limita|limitan|limite|limites|limitaciones|limitacion|seguridad|precaucion|precauciones|advertencia|advertencias|efectos adversos|efectos secundarios|efecto adverso|efecto secundario
medicion|control analitico|registraron|registro de|midieron|medimos|cuantifican|cuantificaron|cuantifica|evalua|evaluar|evaluacion|monitorear|monitorizar|controlar el efecto|seguimiento|monitorizacion|monitoreo
estructura|estructuras|coordenada|coordenadas
ligando|ligandos
molecular|moleculares
evidencia|referencia bibliografica|bibliografia de|analizo|estudio publicado
canal|canales
acuaporina|canal de agua|canales de agua|acuaporina 2
cardiomiocito|cardiomiocitos
confocal|confocales
tabique|tabiques
falta|ausencia
epitelio|epiteliales
ovario|ovaricos|ovaricas
hipotiroidismo|hipotiroidismo primario
celiaquia|enfermedad celiaca
beta2|beta dos|beta 2
beta1|beta uno|beta 1
alfa1|alfa uno|alfa 1
hkatpasa|h k atpasa|h k atpase|atpasa h k|atpasa de protones y potasio
tiamina|vitamina b1|vitamina b 1
q10|q 10|coq10|coq 10|coenzima q10|coenzima q 10|coenzima q diez|coenzima cu diez
sglt2|sglt 2|sglt dos|ese ge ele te dos
nkcc2|nkcc 2|ene ka ce ce dos
at1|at 1|a te uno|at uno
tiazida|tiazidas|tiazidico|tiazidicos
epoetina|epoetina alfa|epoetina alpha
reposicion|reemplazo|sustitucion|suplemento|suplementos|suplementacion|suplementar|reponer|sustitutivo|sustitutiva
cetogenica|cetogenico
albuminuria|microalbuminuria
hba1c|hba 1c|a1c|a 1 c|hemoglobina glucosilada|hemoglobina glicosilada|hemoglobina glicada
estrogeno|estrogenos
progestageno|progestagenos
receptor|receptores
antibiotico|antibioticos
salbutamol|albuterol
broncoespasmo|broncoespasmos
broncodilatador|broncodilatadores
betabloqueante|betabloqueantes|betabloqueador|betabloqueadores|beta bloqueador|beta bloqueante
antiagregacion|antiagregantes|antiagregante|antiagregacion plaquetaria
anticoagulacion|anticoagulantes|anticoagulante
factorxa|factor xa|factor x activado|factor diez activado
p2y12|p2 y12|p 2 y 12|p2y 12
factorxiii|factor trece activado|factor xiii activado
reparacion|repara|reparar|reparada|reparado
diuretico|diureticos
bisfosfonato|bisfosfonatos|bifosfonato|bifosfonatos
antitermico|antitermicos|antipireticos|antipiretico
cristaloide|cristaloides
vacuna|vacunas|vacunacion|vacunarse|vacunar
neumococo|antineumococica|antineumococicas|neumococica
quemadura|quemaduras
cd20|cd 20|ce de veinte
vegf|ve ge efe|v e g f
exon51|exon 51|exon cincuenta y uno
biopsia|biopsias
tsh|te ese hache|tirotropina
toxicidad|toxicos|toxico
fracexp|fraccion de eyeccion|fraccion de expulsion|fevi
deficit|carencia
angiografia|angiograma
antiinflamatorio|antiinflamatorios
pdh|pe de hache
oxigenoterapia|oxigeno suplementario|suplemento de oxigeno
"""
for linea in EXTRA.strip().splitlines():
    raiz,*formas=map(plano,linea.split('|'))
    for v in formas:ALIAS[v]=ALIAS.get(raiz,raiz)
# En estas expresiones, "bajo" debe sobrevivir al filtrado de preposiciones.
PARAR.discard('bajo')
PARAR.update("""aprender resumen detallado detallada brevemente veamos podra deci explican razon describe describen
encontre habla publicados comprension profundizar basado basan basa baso apoyan avala avalan sustenta sustentan
respaldo respalda respaldan presentan presento empleo utilizaron usaron uso utilizaban aporto observo observaron
encontro demuestran documenta documentan consulto recomendas correlacion correlaciona conexion conexiones conectar
relacionarse conectan comunica comunican comunicacion relaciones vinculo vinculan vincula vincular existe
enlace enlaza relacionando repercute impacto influencia influye influyen coopera cooperan colaboran juntos
interactuan interaccion intervenir intervienen vinculacion afectar interaccionan interactua participaron
repercusion efectos ocasiona causado causada causan ocasionan secundaria secundario dar provocan producir producen
pasaria determinan refleja llegan camino trayectoria viaja viajan cruzan transportado transportada orienta motivo
explicaria casos podrian mostrarme ensenarme decirme hicieron llaman pone ponerme llenar llena obtener
dice dicen permitio ayudo cartografio localizo evidencio link enlaces atlas realizaron relacionado relacionada
cientificos cientificas detallame realizo mostro mostraron vio vieron poner obtuvieron encontraba
lee leen entiendo entiende interpretan interpretar interpreta
participo participaba participaban indica respalda crece implica pasa hace realizado relacionada
participa participan intervino investigaba vinculados atribuye calcula calculo explicar basaron
aclara aclaran recomiendan asociacion existe relacionar marco significan mostraria
que ocurre cuenta salta solo sola mismos hallazgo hallazgos conclusiones explicarme""".split())
# Flexión de verbos auxiliares de las preguntas. Solo se amplían familias
# seleccionadas de vocabulario general. Eliminar una terminación a ciegas
# convertiría nombres de tejidos, fármacos o autores en palabras vacías.
PARAR.update("""ante acerca respecto mediante tras podrias habria habran hubieran
cuentame contame explicame ensename muestrame mostrame explicanos cuentanos ayudame quisiera
quisieramos comprendo saber contar poneme puedan
consecuencia consecuencias repercusiones conlleva conllevan consisten consiste
rol roles juega juegan desempenan desempena papel papeles interviene
cumple cumplen cumplia cumplian cumplio cumplieron cumplir
muestra muestran mostraba mostraban mostraron mostrando entiende entienden entendio entendieron
deduce deducen deducia deducian dedujo dedujeron deducir deduciendo
podemos pudieran podria podriamos pudo pudieron lograron pregunta preguntas""".split())
for verbo in ('aprender','alcanzar','lograr','permitir','llenar','comprender','ayudar',
              'explicar','relacionar','funcionar','estudiar','analizar',
              'identificar','utilizar','observar','comentar'):
    raiz=verbo[:-2]
    formas=('a an aba aban aron ara aran ando' if verbo.endswith('ar')
            else 'e en ia ian io ieron iera ieran iendo')
    for final in formas.split():
        forma=raiz+final
        if forma not in ALIAS:PARAR.add(forma)
GENERICOS.update("metodo metodos tabla tablas apendice anexo figura figuras resultados trabajos ensayo autores observaciones modelos tema general anatomia".split())
FUERA=set("""medicar recetar receta recetas cura curar curarse remedio remedios dosis pastilla pastillas
posologia contraindicacion contraindicaciones recetame recetado
precio precios costar costo costos comprar compro tienda turno reservar reservarme
descargar pelicula peliculas cancion canciones sufro padezco duele diagnosticarme opinion opinas opino""".split())

# Conceptos que distinguen el seguimiento y los límites de una diana.
# Se usan solo si constan en la etapa narrada de la ficha recuperada.
INDICADORES=set("""ecg ecografia rx resonancia densitometria pet espirometria biomarcador
ensayo estudio medicion registro doppler angiografia pulsioximetria gasometria tomografia
seguimiento espirometro mediana porcentaje analisis valor muestra laboratorio hemograma
esfuerzo evaluacion biopsia fit opera impedancia ferritina oximetria perimetro campimetria
hematocrito tsh hba1c creatinina sangrado hemorragia fertilidad aislada seguridad
anticonceptivo contraindicada""".split())
# La materia de una lección puede ser una intervención. Nunca se indizan pautas
# personales. Las preguntas de prescripción y compra se descartan en el lector.
FUERA.update("""recetarme recetada recetarias prescribeme prescribir prescripcion automedicarme
ajustar ajusto ajustarme reajusto dosifico suspender suspendo dosificar dosificacion posologia miligramos miligramo mg mcg mililitros comprimido comprimidos pastilla
farmacia comprar ventas vender venderme coste ajustar sobredosis combinar mezclo mezclar""".split())
GENERICOS.update('farmacologia diana efectofx riesgo'.split())
PARAR.update("""menciona mencionan mencionaron mencionar comprender visto vistos vistas observada observadas observado observados
consistio consistieron consistia consistian consistira consistiria actua actuan actuando actuar accion actuo actuaria favorece permite permitieron ayudan
ayudaria tiene aparecen aparezca aparezcan muestran observan deducimos utiles
conseguir conseguido consiguio hicieron determinar""".split())
PARAR.difference_update({'farmacologia','diana','efectofx','riesgo'})
# Los nombres exclusivos activan la búsqueda de intervenciones. Otros términos
# (hierro, hormonas, citrato) tienen funciones fisiológicas fuera de estas lecciones.
AGENTES=set("""omeprazol carvedilol q10 tiamina cetogenica losartan furosemida epoetina
empagliflozina tiazida metformina levotiroxina sglt2 nkcc2 at1 salbutamol broncodilatador antibiotico oxigenoterapia
betabloqueante ticagrelor antiagregacion angioplastia p2y12 apixaban anticoagulacion factorxa diuretico
eteplirsen exon51 metoprolol tenecteplasa trombectomia lactulosa piridostigmina ocrelizumab cd20
aflibercept vegf alendronato bisfosfonato antitermico cristaloide vacuna""".split())

def tokens(s):
    a=plano(s).split()
    out=[];i=0
    while i<len(a):
        for largo in range(min(5,len(a)-i),0,-1):
            trozo=' '.join(a[i:i+largo])
            if largo==1 or trozo in ALIAS:break
        v=ALIAS.get(trozo,trozo);i+=largo
        if len(v)>=2 and v not in PARAR and (not v.isdigit() or len(v)>=2):out.append(v)
    return out

# Descriptores revisados de navegación. Las oraciones que se devuelven proceden
# exclusivamente de las narraciones originales, no de estos encabezados del índice.
DESCRIPTORES="""
p_aire ventilación pulmonar inspiración entrada del aire oxígeno
p_presion respiración inspiración espiración mecánica presión diafragma pulmones
p_ramas respiración bronquios bronquiolos vía aérea resistencia al paso del aire
p_saco alvéolos pulmones saco alveolar capilares pared
p_barrera alvéolos barrera intercambio gaseoso difusión oxígeno sangre aire eritrocito pulmones sentido
p_hematie glóbulos rojos células transportan oxígeno capilares microscopio 200 aumentos zoom oxígeno sangre
p_equilibrio pulmón perfusión respiración dióxido de carbono circulación
p_rana historia corazón rana Ringer calcio contracción miocardio
p_micro microscopio alvéolos pulmón tejido histología
p_microtc microtomografía tomografía alvéolo resolución micrómetros tejido hidratado radiología
p_rx rayos X tórax pulmón radiografía
p_tc reconstrucción de órganos tomografía computarizada tridimensional pulmón
p_virus bronquitis infección viral inflamación bronquio patógeno
p_cirugia cirugía pulmón resección
c_venas venas pulmonares oxígeno sangre corazón alvéolo izquierda circulación pulmonar
c_pulso corazón pulso eléctrico nodo sinusal marcapasos conducción latido
c_calcio corazón calcio contracción acoplamiento eléctrico mecánico
c_mitral corazón bombeo llenado válvula mitral aurícula ventrículo recibe sangre
c_aorta corazón bombeo aorta gasto cardíaco presión eyección sangre órganos
c_coronarias corazón circulación coronaria oxígeno miocardio
c_arterias circulación arterial vasos sanguíneos órganos aorta distribución
c_territorios oxígeno órganos sangre corazón hígado cerebro riñones
c_fick oxígeno consumo entrega extracción transporte sangre principio Fick
c_retorno retorno venoso circulación pulmonar corazón derecho vena cava
c_isquemia infarto corazón trombo coronaria coágulo placa obstrucción isquemia
c_estenosis válvula aorta estenosis presión corazón
c_congestion insuficiencia cardiaca congestión pulmonar corazón pulmón edema
c_bloqueo arritmia bloqueo auriculoventricular impulso eléctrico corazón
c_embolia trombo coágulo embolia pulmonar vena trombosis
c_tc corazón reconstrucción tomografía computarizada 3D cámaras cavidades Rodero
c_resonancia corazón resonancia magnética flujo sangre 4D medición
c_eco doppler corazón ultrasonido válvula aórtica flujo presión velocidad medición
c_pet corazón perfusión miocardio PET trazador
c_electro corazón electrocardiograma registro señal eléctrica real
c_cuerda historia experimento electrocardiograma corazón Einthoven
c_durrer activación eléctrica corazón historia experimento Durrer
m_pierna circulación oxígeno músculo sangre pierna arteria
m_balance extracción oxígeno músculo sangre Fick
m_paso glóbulo rojo capilar oxígeno músculo mioglobina sangre mitocondria
m_cerebro órgano cerebro neurona oxígeno ATP bomba sodio potasio
m_hepatico órgano hígado oxígeno metabolismo sangre hepatocitos amoníaco nitrógeno
m_fibras estructura músculo fibra fascículo
m_placa nervio músculo placa motora acetilcolina
m_calcio músculo contracción calcio sarcómero
m_motor músculo contracción ATP miosina actina energía unión desprendimiento
m_bandas sarcómero actina miosina contracción músculo
m_bomba insuficiencia cardiaca ejercicio músculo fatiga
m_anemia anemia saturación oxígeno hemoglobina sangre
m_ictus ictus cerebro isquemia vaso neurona falta oxígeno
m_encefalo hígado cerebro amoníaco encefalopatía
m_miastenia miastenia placa motora fatiga
m_miopatia miopatía músculo fatiga oxígeno mitocondria
m_resonancia músculo resonancia espectroscopia mioglobina
m_pet consumo oxígeno cerebral perfusión tomografía positrones PET
m_pcr recuperación fosfocreatina músculo resonancia fósforo
m_huxley historia experimento contracción músculo Huxley bandas
m_laser fuerza miosina láser pinzas ópticas experimento contracción
k_matriz célula mitocondria cresta membrana ciclo de Krebs ubicación
k_piruvato glucólisis piruvato glucosa del alimento acetil CoA entrada Krebs
k_citrato ciclo de Krebs citrato acetil CoA oxaloacetato carbono reacciones
k_vuelta ciclo de Krebs succinato fumarato malato oxaloacetato balance
k_cadena oxígeno consumo mitocondria agua cadena respiratoria electrones respiración celular
k_sintasa protones ATP sintasa energía mitocondria gradiente fosforilación oxidativa
k_balance músculo ATP contracción energía oxígeno Krebs dióxido de carbono pulmón
k_deficit déficit piruvato deshidrogenasa cerebro lactato
k_bombeo insuficiencia cardiaca aporte oxígeno corazón músculo
k_miopatia miopatía mitocondrial oxígeno músculo ejercicio estudio extracción
k_manometro descubrimiento Krebs experimento manometría oxígeno fumarato paloma
k_descubrimiento descubrimiento historia propuesta ciclo de Krebs experimento medición química Johnson
k_giro ATP sintasa rotación Noji fluorescencia experimento
k_crio ATP sintasa imagen criomicroscopía reconstrucción proteína PDB 8H9S
k_resonancia Krebs medición resonancia magnética carbono 13 espectroscopia músculo
r_filtro riñón filtración glomérulo sangre nefrona
r_tc riñón tomografía computarizada reconstrucción 3D
p_oido auscultación pulmonar real estetoscopio bronquitis ruidos respiratorios roncus sibilancias tórax
p_bronquio bronquitis bronquial inflamación moco caudal aire sibilancias
p_clinica bronquitis auscultación diagnóstico probabilidad clínica tos silbido sibilancias síntomas sospecha
p_edema edema pulmonar líquido alvéolo capilar difusión insuficiencia cardíaca
p_organo anatomía pulmón conservado lóbulos
p_corte pulmón corte anatómico pulmón pieza anatomía parénquima bronquios
p_lateral rayos X proyección lateral pulmón tórax
p_espira espirometría volumen espirado tiempo resistencia
p_malpighi historia Malpighi pulmón rana capilares microscopio circulación alvéolos
p_hutch historia Hutchinson espirometría espirómetro campana volumen pulmón
p_rontgen historia Roentgen Röntgen radiografía rayos X
p_incision lobectomía cirugía cámara incisión tórax pleura pared intercostal
p_pleura pleura ecografía pulmón ultrasonido tórax deslizamiento pleural derrame
p_hilio lobectomía hilio bronquio vena arteria pulmón
p_reseccion lobectomía resección pulmón conexiones bronquios
p_recuperacion posoperatorio lobectomía recuperación respiración
c_regurgitacion válvula mitral regurgitación sangre aurícula insuficiencia cierre
eco_latido ecografía real corazón seguimiento latido ultrasonido ventrículo Yuan
eco_pared ecografía corazón espesor pared ventricular engrosamiento medición Yuan
m_distrofia músculo distrofina distrofia debilidad Duchenne
n_piel_calor_extremo calor extremo temperatura humedad sudor evaporación circulación deshidratación
n_piel_calor calor piel sudor circulación sangre hipotálamo
n_ojo_edema ojo retina edema macular diabetes glucemia azúcar sangre vasos
n_ojo_oct tomografía coherencia óptica OCT retina ojo Huang
n_hueso_dxa densitometría ósea DXA rayos X hueso
n_nervio_difusion tractografía resonancia difusión fibras cerebro nervio
n_nervio_voltaje experimento axón calamar corrientes Hodgkin Huxley
n_nervio_mielina conducción neurona impulso nervio axón mielina
r_glomerulo glomérulo presión filtración riñón
r_barrera barrera glomerular renal podocito albúmina filtro
r_proximal reabsorción sodio glucosa riñón transporte túbulo cotransporte
r_asa contracorriente asa Henle orina médula gradiente vasopresina
r_acido riñón pulmón acidez pH bicarbonato amonio ácido respiración
r_anemia anemia riñón eritropoyetina médula ósea hemoglobina sangre
r_perfusion riñón bajo gasto cardíaco filtración perfusión hipoperfusión bomba
r_glucosuria orina glucosa glucemia glucosuria renal túbulo transporte
r_concentracion resistencia vasopresina diabetes insípida nefrógena acuaporina receptor V2 cerebro orina
r_acidosis acidosis tubular renal distal compensación respiración pulmón bomba protones
r_bold riñón oxígeno BOLD resonancia magnética oxigenación sangre
r_inulina inulina filtración glomerular aclaramiento
r_podocitos podocito riñón microscopio histología
r_proteina proteinuria albúmina proteínas orina filtrado
v_digestivo_celiaquia celiaquía anemia intestino hierro absorción
v_digestivo_absorcion glucosa hígado absorción intestino vena porta sangre
v_digestivo_pancreas glucosa insulina páncreas músculo hígado
v_digestivo_pinza pinza resistencia insulina medición glucosa DeFronzo
v_linfa_asplenia asplenia falta bazo glóbulos rojos infección
v_linfa_flujo circulación linfática linfa drenaje vena sangre
v_linfa_bazo bazo circulación glóbulos rojos sangre
v_reproductor_hipo hipogonadismo hueso testosterona hormona
rm_volumen imagen resonancia magnética cerebral real cerebro T1 corte axial MNI152 glioblastoma
rm_mascara cerebro resonancia FLAIR glioblastoma lesión volumen segmentación máscara
c_conjunto integración conexiones respiración pulmón corazón riñón músculo sistemas capas circulación encender apagar órganos
c_reserva anemia fallo cardíaco bombeo riñón comparación reserva entrega oxígeno
v_digestivo_mucosa mucosa intestinal absorción hierro isótopos espectrometría masas vellosidades biopsias microtomografía celiaquía
v_linfa_filtrado bazo filtro microcanal ranuras filtración glóbulos rojos anemia falciforme
v_digestivo_acido estómago H/K ATPasa ácido clorhídrico pH glándulas secreción célula parietal bomba de protones digestión proteína pepsina protección moco bicarbonato
v_digestivo_reflujo reflujo esófago estómago H/K ATPasa inhibidor bomba de protones omeprazol proteína diana secreción acidez célula parietal barrera persistencia
v_digestivo_ph medición pH gástrico omeprazol registro sensor 24 horas estudio mediana tiempo acidez
m_fdg medición ejercicio sóleo músculo FDG marcha PET resonancia captación glucosa trazador vóxeles fibra ATP
k_glut GLUT4 glucosa fibra muscular transportador proteína membrana criomicroscopía estructura ensayo transporte captación acceso alternante inhibidor citocalasina 7WSM EMD 32760
k_pliegue mioglobina proteína calor plegamiento desnaturalización estrés térmico temperatura cargas eléctricas pH interacción espectrometría masas movilidad iónica chaperonas control predicción AlphaFold 1MBO
c_fibrina fibrinógeno plaquetas trombina fibrina coagulación trombo coronario protofibrilla factor XIII fibras fuerza microscopio bandas difracción rayos X 3GHG
n_ojo_foton luz ojo visión retina fotorreceptores señal fotón
v_digestivo_diabetes diabetes tipo dos glucosa insulina páncreas resistencia
v_endocrino_hipo hipotiroidismo tiroides tiroxina hormona tiroiditis
v_reproductor_insuf insuficiencia ovárica ovario estrógeno estradiol hueso
v_linfa_edema linfedema linfa drenaje edema
n_nervio_esclerosis esclerosis múltiple mielina nervio
n_hueso_osteoporosis osteoporosis hueso fractura
n_piel_quemadura quemadura extensa piel
"""
TAGS=dict(line.split(' ',1) for line in DESCRIPTORES.strip().splitlines())

TAGS['m_paso']+=' transporte de glucosa sóleo membrana GLUT4 insulina vesícula contracción ejercicio arteria vena drenaje'
TAGS['c_isquemia']+=' arteria coronaria plaquetas'
TAGS['p_micro']+=' confocal tabique alveolar tinción hematoxilina eosina'
TAGS['r_barrera']+=' corteza glomérulo nefrona izquierdo'
TAGS['c_calcio']+=' cardiomiocito señal voltaje fuerza troponina'
TAGS['r_proteina']+=' albuminuria'
TAGS['r_perfusion']+=' congestión'
TAGS['k_deficit']+=' PDH piruvato deshidrogenasa'
TAGS['v_linfa_asplenia']+=' pérdida función esplénica'

# Las rutas indican continuidad explicativa y fisiológica. Las relaciones
# evidencia/alteración se mantienen distintas de las dependencias de la simulación.
RUTAS=[
'p_aire p_presion p_ramas p_saco p_barrera p_hematie c_venas c_mitral c_aorta c_arterias c_territorios c_fick c_retorno p_equilibrio p_barrera',
'c_pulso c_calcio c_mitral c_aorta c_coronarias',
'c_arterias m_pierna m_balance m_paso k_matriz k_piruvato k_citrato k_vuelta k_cadena k_sintasa k_balance m_motor m_bandas',
'm_fibras m_placa m_calcio m_motor m_bandas n_hueso_cadera n_hueso_remodelado',
'c_territorios m_hepatico v_digestivo_ruta v_digestivo_absorcion v_digestivo_pancreas',
'v_digestivo_absorcion k_piruvato','c_territorios m_cerebro n_nervio_corteza n_nervio_mielina m_placa',
'n_ojo_capas n_ojo_foton n_nervio_corteza','n_piel_barrera n_piel_calor c_retorno',
'c_territorios r_filtro','v_endocrino_tiroides v_endocrino_foliculo','v_linfa_ganglio v_linfa_flujo c_retorno',
'p_hematie v_linfa_bazo','k_balance c_retorno','c_fick m_balance','p_equilibrio c_fick','p_barrera c_venas',
'c_territorios m_paso','c_fick k_cadena']
ESTUDIOS=[
  'c_eco eco_latido eco_pared','eco_latido c_mitral c_aorta','eco_pared c_calcio c_estenosis',
  'rm_volumen n_nervio_corteza rm_mascara',
'p_saco p_micro p_microtc p_tc p_malpighi','p_barrera p_hematie p_micro','p_aire p_rx p_tc',
'c_pulso c_electro c_cuerda c_durrer','c_aorta c_eco c_resonancia c_tc','c_coronarias c_pet c_tc',
'c_estenosis c_eco','c_bloqueo c_electro','m_cerebro m_pet','m_paso m_resonancia','m_motor m_laser m_huxley m_pcr',
'm_bandas m_huxley','k_citrato k_descubrimiento k_manometro k_resonancia','k_vuelta k_manometro k_descubrimiento k_resonancia',
'k_sintasa k_crio k_giro','k_matriz k_crio','m_miopatia m_resonancia k_resonancia',
'n_nervio_mielina n_nervio_voltaje n_nervio_difusion','n_ojo_capas n_ojo_oct',
'n_hueso_remodelado n_hueso_dxa n_hueso_tomografia','n_piel_calor n_piel_doppler',
'v_digestivo_pancreas v_digestivo_pinza','v_endocrino_foliculo v_endocrino_yodo',
'v_reproductor_ovario v_reproductor_pulsos','v_reproductor_testiculo v_reproductor_pulsos','r_filtro r_tc']
ALTERACIONES=[
'p_ramas p_virus','p_equilibrio c_embolia c_congestion','c_coronarias c_isquemia','c_aorta c_estenosis c_congestion k_bombeo m_bomba',
'c_pulso c_bloqueo','c_fick m_anemia k_miopatia','c_retorno c_embolia','m_paso m_anemia m_miopatia',
'k_piruvato k_deficit','k_cadena k_miopatia m_miopatia','m_placa m_miastenia','m_cerebro m_ictus m_encefalo',
'm_hepatico m_encefalo','n_nervio_mielina n_nervio_esclerosis','n_ojo_capas n_ojo_edema',
'n_hueso_remodelado n_hueso_osteoporosis','n_piel_barrera n_piel_quemadura','v_digestivo_pancreas v_digestivo_diabetes',
'v_endocrino_tiroides v_endocrino_hipo','v_linfa_flujo v_linfa_edema','v_reproductor_ovario v_reproductor_insuf',
'v_reproductor_testiculo v_reproductor_hipo']
RUTAS.extend([
    'p_barrera c_venas c_conjunto c_fick','c_conjunto r_perfusion','c_conjunto m_balance',
    'r_filtro r_glomerulo r_barrera r_proximal r_asa r_balance',
    'r_acido p_equilibrio','v_digestivo_absorcion v_digestivo_mucosa',
    'v_linfa_bazo v_linfa_filtrado','n_nervio_corteza m_placa',
    'v_digestivo_pancreas r_proximal','r_anemia m_anemia','k_bombeo r_perfusion'])
ALTERACIONES.extend(['c_conjunto c_reserva','c_reserva m_anemia r_perfusion',
                    'v_digestivo_mucosa v_digestivo_celiaquia','v_linfa_filtrado v_linfa_asplenia',
                    'p_equilibrio r_acidosis','m_bomba r_perfusion','c_retorno c_congestion',
                    'p_bronquio p_clinica','n_ojo_edema v_digestivo_diabetes'])
ESTUDIOS.extend(['c_calcio p_rana','p_saco p_malpighi','p_bronquio p_oido',
                'p_malpighi p_microtc','p_pleura p_incision p_corte','p_pleura p_rx p_tc','n_ojo_edema n_ojo_oct'])

ESTUDIOS.extend(['v_digestivo_acido v_digestivo_ph k_pliegue','m_paso k_glut m_fdg',
                 'c_isquemia c_fibrina','k_pliegue c_fibrina m_paso',
                 'v_digestivo_reflujo v_digestivo_ph','v_digestivo_pancreas k_glut'])
RUTAS.extend(['v_digestivo_ruta v_digestivo_acido v_digestivo_absorcion',
              'v_digestivo_pancreas m_paso k_glut m_fdg'])

# Entradas y salidas que el relato relaciona explícitamente. El texto después
# de la tercera barra son fragmentos de localización, nunca respuestas. Una
# ruta se invalida si cambia una cita, si es ambigua o si falta la bibliografía.
# Un prefijo con dos puntos cruza a un segundo capítulo del grafo.
RECORRIDOS="""
c_territorios|oxígeno|órgano|m_cerebro:en el cerebro el oxígeno>c_conjunto:en una rama del circuito>los hepatocitos usan energía
c_reserva|anemia|insuficiencia cardiaca bombeo|la primera comparación reducimos>en la segunda comparación>si la perfusión cae
c_conjunto|integración capa|corazón pulmón riñón músculo|encendemos la capa cardíaca>en una rama del circuito>más abajo aparecen
c_venas|pulmón alvéolo|corazón aurícula|p_barrera:atraviesa el epitelio alveolar>se reúnen en vénulas>la entrada de las venas pulmonares
c_retorno|corazón ventrículo|pulmón|al abrirse la tricúspide>el tronco pulmonar se divide
c_congestion|insuficiencia cardiaca|pulmón líquido edema|si sube la presión de llenado>en los capilares del pulmón>cuando el drenaje
c_embolia|coágulo embolia|pulmón pierna|se origina en una vena>si se desprende un fragmento>atraviesa el ventrículo derecho
r_perfusion|corazón gasto|riñón filtración|la bomba cardíaca pierde>la autorregulación permite
r_anemia|riñón|anemia médula hemoglobina|células del intersticio renal>la enfermedad renal crónica puede reducir>si disminuye la hemoglobina
r_acido|riñón|pulmón respiración|los pulmones y los riñones>los pulmones modifican
r_acidosis|acidosis|respiración pulmón compensación|al retener ácido>los sensores químicos>al expulsar más dióxido
r_concentracion|cerebro vasopresina|orina riñón|el cerebro libera vasopresina>unas vesículas llevan>el agua entra por los canales
r_glucosuria|glucemia|túbulo glucosa orina riñón|depende de dos cosas>en algunas formas de glucosuria renal
m_encefalo|hígado|cerebro|en un hígado gravemente enfermo>parte de la sangre de la vena porta>la combinación puede aumentar
k_bombeo|corazón insuficiencia cardiaca|músculo|si el corazón no puede>al principio el músculo
m_anemia|anemia|oxígeno músculo|queda menos hemoglobina>por eso una persona con anemia
m_placa|nervio acetilcolina|músculo fibra|cuando llega un impulso eléctrico>el calcio facilita>receptores de la placa motora
k_balance|Krebs|músculo contracción|la oxidación completa>en condiciones ideales>el ATP llega a la miosina
m_paso|oxígeno|músculo fibra|dentro de una fibra oxidativa>otras moléculas llegan>el oxígeno recibe electrones
v_digestivo_absorcion|intestino|hígado sangre|al acercarnos a una vellosidad>la glucosa sale por otro
v_digestivo_celiaquia|intestino celiaquía|anemia hierro|con menos superficie absorbente>si las reservas se agotan>puede aparecer anemia
v_digestivo_pancreas|páncreas insulina|músculo hígado|se abren canales de calcio>así se libera insulina>en el músculo facilita
v_linfa_flujo|linfa|circulación vena sangre|los capilares linfáticos recogen>la linfa atraviesa
v_linfa_bazo|bazo|eritrocito circulación|el bazo vigila>en la pulpa roja
n_ojo_edema|glucemia diabetes|ojo retina|la diabetes puede dañar>si se acumula en la mácula
n_piel_calor|piel|circulación sangre|cuando los músculos trabajan>el sistema nervioso integra>en condiciones de calor
n_nervio_corteza|corteza|movimiento músculo|su corteza motora>el cerebelo recibe
v_reproductor_hipo|testosterona|hueso|si el testículo responde>con el tiempo pueden disminuir
m_ictus|falta isquemia|neurona cerebro|una arteria cerebral>cuando el aporte es insuficiente
m_hepatico|hígado|oxígeno|los hepatocitos consumen>la síntesis de una molécula de urea
"""

def recorridos(documentos):
    out={}
    for line in RECORRIDOS.strip().splitlines():
        k,a,b,cues=line.split('|')
        local=[]
        for cue in cues.split('>'):
            doc,_,texto=cue.rpartition(':')
            doc=doc or k
            r=documentos.get(doc)
            if not r or not r['refs']:break
            hits=[i for i,v in enumerate(r['frase']) if plano(texto) in plano(v)]
            if len(hits)!=1:break
            local.append([doc,hits[0]])
        else:
            if k in documentos and any(d==k for d,_ in local):
                out[k]=[' '.join(tokens(a)),' '.join(tokens(b)),local]
                continue
        print(f'Aviso: revisar el recorrido de {k}. Se omite por falta de evidencia inequívoca.')
    return out

def identificador(url):
    """Extrae solo identificadores reconocibles y completos del enlace de origen."""
    u=url.lower().split('?',1)[0].split('#',1)[0].rstrip('/')
    for pat,tipo in ((r'pubmed\.ncbi\.nlm\.nih\.gov/(\d+)$','pmid'),
                     (r'ncbi\.nlm\.nih\.gov/(?:pubmed/)(\d+)$','pmid'),
                     (r'doi\.org/(10\.\d{4,9}/.+)$','doi'),
                     (r'/articles/(pmc\d+)$','pmc'),
                     (r'/books/(nbk\d+)$','libro'),
                     (r'rcsb\.org/ligand/([0-9a-z]{3})$','ligando'),
                     (r'rcsb\.org/structure/([0-9][a-z0-9]{3})$','pdb'),
                     (r'ebi\.ac\.uk/emdb/emd-(\d+)$','emdb')):
        m=re.search(pat,u)
        if m:return [tipo,plano(m[1])]
    return ['','']

# Puntos de entrada para términos aislados. Los capítulos específicos de
# patología pueden mencionar más veces un órgano que su presentación normal.
# Entidades que cambian el sentido de una pregunta si se omiten. No basta con
# que dos capítulos sin relación mencionen cada uno la mitad de la pregunta.
ENTIDADES=set("""
alveolo pulmon bronquio bronquiolo epitelio diafragma capilar arteria vena ventriculo auricula
valvula aorta coronaria mitral corazon miocardio calcio eritrocito hemoglobina cerebro neurona nervio
sarcomero miosina actina musculo rinon nefrona glomerulo podocito tubulo higado pancreas tiroides
intestino ovario ovulacion testiculo bazo linfa ganglio piel retina ojo vision hueso medula
oxigeno co2 glucosa glucemia alimento atp adp nadh atpsintasa mitocondria mioglobina piruvato citrato krebs
insulina vasopresina acuaporina acetilcolina testosterona mielina albumina hierro trombo
edema ictus infarto diabetes bronquitis anemia isquemia embolia miopatia cirugia esclerosis
celiaquia hipogonadismo glucosuria acidosis insuficiencia probomba
ecg ecografia rx tc resonancia microtomografia microscopio criomicroscopia espectroscopia
densitometria espirometria espirometro pulso ranura microcanal biopsia mucosa isotopo colector malpighi ringer hutchinson huxley hodgkin noji
""".split())

ENTIDADES.update("""pet anticuerpo marcapasos reflujo agua rana hidroxiapatita pleura hkatpasa glut4 soleo fdg fibrina fibrinogeno trombina pepsina omeprazol
alphafold ph estomago esofago citocalasina confocal""".split())
ENTIDADES.update(AGENTES)
INTRODUCCIONES={
 'p_pleura':'pleura','k_glut':'GLUT4','v_digestivo_acido':'estómago pH','c_fibrina':'fibrina',
 'c_conjunto':'integración capa',
 'p_hematie':'eritrocito','p_aire':'pulmón respiración','p_saco':'alvéolo',
 'c_pulso':'latido electricidad','c_venas':'vena','c_arterias':'arteria',
 'c_mitral':'válvula','c_aorta':'aorta','c_territorios':'circulación',
 'm_fibras':'músculo','m_placa':'acetilcolina','m_paso':'mioglobina',
 'k_matriz':'mitocondria','k_citrato':'Krebs citrato','k_sintasa':'ATP sintasa',
 'r_filtro':'riñón','r_nefrona':'nefrona','r_glomerulo':'glomérulo',
 'n_ojo_capas':'ojo visión','n_nervio_mielina':'mielina','n_piel_barrera':'piel',
 'n_hueso_remodelado':'hueso','m_hepatico':'hígado','v_digestivo_ruta':'digestión',
 'v_digestivo_pancreas':'páncreas insulina','v_endocrino_tiroides':'tiroides',
 'v_linfa_flujo':'linfa','v_linfa_bazo':'bazo','v_reproductor_ovario':'ovario',
 'v_reproductor_testiculo':'testículo'
}

# Materias verificadas contra la publicación original cuando el rótulo de la
# bibliografía local solo contiene una tabla, los autores o el año. No se usan
# como texto de respuesta ni cambian el nombre o el enlace de la fuente.
MATERIAS_PMID={
 '12538407':'ejercicio miopatía mitocondrial extracción de oxígeno',
 '9069291':'observación directa rotación ATP sintasa',
 '7532304':'vasopresina acuaporina agua conducto colector',
 '8140421':'acuaporina respuesta vasopresina orina humana',
 '9582552':'acidosis tubular distal célula intercalada bomba protones',
 '25896487':'glucosuria renal familiar umbral excreción glucosa',
 '1957169':'tomografía de coherencia óptica retina',
}

def fuente_local(nombre,url):
    tipo,codigo=identificador(url)
    claves=tokens(nombre)
    if tipo=='pmid' and codigo in MATERIAS_PMID:
        claves+=tokens(MATERIAS_PMID[codigo])
    # Los números arbitrarios que forman parte de las URL no son PMIDs.
    # Dar prioridad a estudios identificados frente a licencias, sin descartar
    # estas últimas cuando se pide explícitamente la procedencia de la figura.
    lic='licencia' in claves or 'creativecommons.org' in url.lower()
    peso=-.65 if lic else (.12 if tipo in ('pmid','pmc','doi') else .0)
    if re.search(r'\b(?:1[5-9]|20)\d\d\b',nombre):peso+=.14
    return [' '.join(claves),tipo,codigo,peso]

def fechas(texto):
    """Años del relato que se expresan en palabras en la pista de voz."""
    t=' '+plano(texto)+' '
    if ' mil ' not in t:return []
    out=[]
    for inicio,base in [('mil quinientos',1500),('mil seiscientos',1600),
                         ('mil setecientos',1700),('mil ochocientos',1800),
                         ('mil novecientos',1900),('dos mil',2000)]:
        if ' '+inicio+' ' not in t:continue
        resto=t.split(' '+inicio+' ',1)[1].split()
        bajos='cero uno dos tres cuatro cinco seis siete ocho nueve diez once doce trece catorce quince dieciseis diecisiete dieciocho diecinueve veinte veintiuno veintidos veintitres veinticuatro veinticinco veintiseis veintisiete veintiocho veintinueve'.split()
        altos='treinta cuarenta cincuenta sesenta setenta ochenta noventa'.split()
        if resto and resto[0] in bajos:base+=bajos.index(resto[0])
        elif resto and resto[0] in altos:
            base+=30+10*altos.index(resto[0])
            if len(resto)>2 and resto[1]=='y' and resto[2] in bajos[1:10]:base+=bajos.index(resto[2])
        else:continue
        out.append(str(base))
    return out

# Catálogo de intervenciones orientado a la búsqueda, no a la indicación clínica.
# El identificador describe la patología de la lección original. Los tres últimos
# campos localizan una referencia de mecanismo, medición y límite por título.
# Si el texto cambia o se quita una fuente, se anula solo la pista que dependía de ella.
REFERENCIAS_FX="""
p_virus|antibiótico virus bronquitis viral apoyo|bronquitis aguda y antibióticos|evolución y síntomas|diagnósticos que pueden
p_bronquio|salbutamol broncodilatador broncoespasmo beta dos|albuterol|espirometría y respuesta|límites del broncodilatador
p_edema|oxigenoterapia hipoxemia edema pulmonar|insuficiencia cardíaca aguda y oxígeno|gasometría y oxígeno|cortocircuito
p_clinica|neumonía bacteriana antibiótico auscultación|antibióticos en neumonía|radiografía y oxígeno|signos vitales y color del esputo
c_isquemia|ticagrelor P2Y12 antiagregación angioplastia infarto|ticagrelor|cateterismo y contraste|síndrome coronario agudo
c_estenosis|reemplazo valvular prótesis estenosis aórtica|indicaciones opciones|Doppler|indicaciones opciones
c_congestion|diuréticos furosemida NKCC2 congestión pulmonar|diuréticos del asa|diuresis peso|furosemida
c_bloqueo|marcapasos estimulación bloqueo|funcionamiento del marcapasos|respuesta eléctrica|localización y patrón
c_embolia|apixabán factor Xa anticoagulación embolia|DailyMed Apixabán|evaluación ecográfica|DailyMed Apixabán
c_regurgitacion|reparación válvula mitral|reparación primaria|Doppler|reparación primaria
c_reserva|hierro anemia deficiencia perfusión|hierro y producción|ferritina|ferritina
m_distrofia|eteplirsén exón 51 distrofina exón|eteplirsén y datos de biopsia|eteplirsén y datos de biopsia|seguimiento de la autorización acelerada
m_bomba|betabloqueante metoprolol insuficiencia cardíaca|succinato de metoprolol|ejercicio cardiopulmonar|succinato de metoprolol
m_anemia|reposición de hierro anemia ferropénica|anemia por deficiencia|ferritina|interpretación de la saturación
m_ictus|tenecteplasa trombectomía ictus|tenecteplasa|imagen y tratamiento|guía de atención
m_encefalo|lactulosa amoníaco colon encefalopatía hepática|mecanismo intestinal|evaluación clínica|evaluación clínica
m_miastenia|piridostigmina acetilcolinesterasa miastenia|acción de la piridostigmina|estimulación nerviosa|miastenia grave
m_miopatia|rehabilitación entrenamiento aeróbico miopatía|Jeppesen|Jeppesen|seguimiento de enfermedades
k_deficit|terapia dieta cetogénica tiamina PDH|cetonas y cofactor|déficit primario|déficit primario
k_bombeo|betabloqueante carvedilol insuficiencia cardíaca|carvedilol efecto y límites|prueba de esfuerzo|carvedilol efecto y límites
k_miopatia|deficiencia primaria coenzima Q10|deficiencia primaria de Q10|respuesta al ejercicio|respuesta variable
r_proteina|losartán AT1 albuminuria|losartán|efectos y límites|losartán
r_perfusion|diurético furosemida NKCC2 perfusión|furosemida|diuresis y creatinina|diuresis y creatinina
r_anemia|epoetina anemia renal médula ósea|epoetina|anemia y enfermedad|epoetina
r_glucosuria|empagliflozina SGLT2 glucosuria|empagliflozina|empagliflozina|glucosuria renal aislada
r_concentracion|diurético tiazidas vasopresina diabetes insípida|tiazidas|diabetes insípida|resistencia a la vasopresina
r_acidosis|reposición bicarbonato citrato acidosis tubular|metabolismo del citrato|ERKNet|compensaciones
n_nervio_esclerosis|ocrelizumab CD20 esclerosis múltiple|ocrelizumab|ensayos OPERA|remielinización
n_ojo_edema|aflibercept VEGF edema macular|aflibercept|grosor macular|Protocolo V y agudeza conservada
n_hueso_osteoporosis|bisfosfonato alendronato osteoporosis|alendronato|estudio FIT|estudio FIT
n_piel_calor_extremo|enfriamiento activo golpe de calor antitérmicos|guía de tratamiento|estudio de humedad|signos y gravedad
n_piel_quemadura|cristaloides quemadura reposición volumen|guía de reanimación|seguimiento de la reposición|guía de reanimación
v_digestivo_reflujo|omeprazol H/K ATPasa inhibidor bomba protones reflujo|farmacocinética|impedancia y reflujo|impedancia y reflujo
v_digestivo_celiaquia|gluten dieta hierro celiaquía|tratamiento de la enfermedad|vellosidades y hierro|límites de los anticuerpos
v_digestivo_diabetes|metformina diabetes tipo dos glucemia|metformina y función renal|hemoglobina glucosilada|metformina y función renal
v_endocrino_hipo|levotiroxina T4 TSH hipotiroidismo|tiroxina y receptores|pruebas tiroideas|anticuerpos
v_linfa_asplenia|vacuna neumococo asplenia|vacunas conjugadas|vacunas conjugadas|pruebas de función
v_linfa_edema|linfedema compresión terapia descongestiva|terapia descongestiva|mediciones del linfedema|límites de los diuréticos
v_reproductor_hipo|testosterona reemplazo hipogonadismo|receptor androgénico|vigilancia del hematocrito|espermatogénesis
v_reproductor_insuf|reposición estrógeno progestágeno endometrio|insuficiencia ovárica|insuficiencia ovárica|insuficiencia ovárica
"""
FX={k:f for k,*f in (s.split('|') for s in REFERENCIAS_FX.strip().splitlines())}
def indice_fx(k,d):
    """Devolver solo posiciones que existen en la lección y su bibliografía."""
    if not k.startswith('fx_'):return []
    pistas=FX.get(k[3:],[])
    out=[]
    for campo in pistas[1:]:
        candidatas=[i for i,t in enumerate(d['fuentes']) if plano(campo) in plano(t[4])]
        if len(candidatas)!=1:print('Revisar pista bibliográfica',k,campo)
        out.append(candidatas[0] if len(candidatas)==1 else -1)
    return out

# Pasajes secundarios de una misma lección. Conservar un único vector por oración
# evita repetir una lección larga para cada tema que se puede consultar. Cada
# fila combina conceptos del índice, una referencia existente y fragmentos que
# permiten volver a localizar el pasaje al editar el guion. La selección final
# solo puede mostrar oraciones completas del catálogo instalado.
PASAJES="""
v_digestivo_mucosa|hierro + espectrometría isótopo|Barrett|para medir la absorción>el instrumento un espectrómetro>al comparar la fracción
k_giro|rotación + ATP sintasa Noji + medición experimento fluorescencia Noji|Noji|un filamento de actina fluorescente>el experimento utilizó la reacción inversa>esta prueba mostró una rotación
k_crio|ATP sintasa + criomicroscopía + mapa resolución humano estructura|Lai y cols|se registran muchas imágenes>un equipo publicó>la resolución global informada
k_manometro|manómetro manometría + consumo oxígeno presión|fundamento de la medición|el tejido consume oxígeno>al disminuir la presión del gas
k_manometro|fumarato + Stare Baumann paloma|Stare y Baumann|si el tejido solo hubiera oxidado>el aumento medio observado>el fumarato facilitaba
k_descubrimiento|Krebs + oxaloacetato citrato + historia experimento|Krebs y Johnson|al estudiar las preparaciones>si se regenera el oxaloacetato>el ciclo se dedujo
r_podocitos|podocito + microscopio imagen micrografía|podocitos 2025|en la micrografía electrónica>la imagen permite estudiar
r_inulina|inulina + filtración aclaramiento medición|Shannon y Smith|la inulina se filtra>por eso la cantidad que aparece
p_malpighi|Malpighi + capilar rana microscopio|Malpighi y el descubrimiento de los capilares|en el tejido vivo Malpighi>una muestra seca>la continuidad del trayecto
p_rana|rana Ringer + calcio + fuerza contracción|composición del medio|el papel conserva una medida>esta es la lámina publicada por Ringer>seguí la línea hacia la derecha
p_hematie|hemoglobina + hemo hierro saturación|ensamblaje tetramérico|cada molécula de hemoglobina adulta>la unión facilita
v_digestivo_diabetes|insulina + resistencia + músculo hígado|resistencia a la insulina|ahora el músculo responde>durante un tiempo el páncreas>si esa compensación
v_digestivo_pinza|insulina + sensibilidad resistencia + pinza medición|DeFronzo|el resultado interesante>si la producción interna>con menos respuesta
v_digestivo_acido|pepsina + proteína digestión estómago péptido|digestión de proteínas|La cadena todavía está unida>La pepsina resultante
v_digestivo_acido|estómago ácido + protección moco bicarbonato|estómago y secreción|cómo evita el estómago
v_digestivo_acido|H/K ATPasa|célula parietal y bomba|seguí el protón marcado>parte del potasio vuelve
v_digestivo_acido|parietal secreción + ácido estómago protones|célula parietal y bomba|en esta zona vive una célula parietal>seguí el protón marcado>parte del potasio vuelve
v_digestivo_acido|estómago ácido + gastrina histamina somatostatina acetilcolina|fisiología de la célula parietal|la producción de ácido cambia
v_digestivo_acido|pH + sangre arterial|equilibrio de ácidos|la cavidad gástrica y la sangre>en la sangre el sistema de bicarbonato>los riñones recuperan
v_digestivo_acido|pH + unidad escala valor|célula parietal y bomba|qué significa el pH
v_digestivo_acido|proteína + ácido estómago + carga desnaturalización pH|interacciones electrostáticas|volvamos a la proteína del alimento>eso modifica las atracciones
v_digestivo_reflujo|inhibidor + bomba + protones|activación y bloqueo|el omeprazol es un ejemplo>la forma activada puede unirse
v_digestivo_reflujo|omeprazol + inhibidor diana bomba protones|activación y bloqueo|el omeprazol es un ejemplo>la forma activada puede unirse
v_digestivo_reflujo|reflujo + persistencia omeprazol|tratamiento del reflujo|reducir la acidez puede favorecer>podemos estudiar por separado
v_digestivo_reflujo|omeprazol + cisteína activación covalente|activación y bloqueo|tras absorberse y llegar>la forma activada puede unirse
v_digestivo_ph|pH + medición sensor estudio registro 24h|9305485|en un estudio con dieciséis>la línea de tiempo muestra
v_digestivo_ph|pH + mediana omeprazol|9305485|mirá el grupo de menor dosis>la posición del punto
v_digestivo_ph|pH + porcentaje fracción debajo|9305485|la segunda pregunta era>el porcentaje medio de tiempo
m_paso|GLUT4 glucosa membrana + sóleo insulina vesícula contracción|ejercicio y transporte|ves esas pequeñas bolsas>al contraerse el músculo>la glucosa se une al transportador
m_paso|sóleo + arteria poplítea tibial|vascularización del sóleo|detrás de la rodilla pasa>ahora seguí el camino de vuelta
m_paso|sóleo + vena drenaje|drenaje venoso del sóleo|ahora seguí el camino de vuelta
m_paso|hexoquinasa + glucosa ATP fosfato|cómo obtienen energía|la entrada neta depende>en el interior la hexoquinasa
m_paso|sóleo músculo + dióxido CO2 retorno|transporte del dióxido de carbono|ahora mirá el recorrido inverso>las vénulas recogen la sangre de los capilares>desde la pierna la sangre
m_fdg|sóleo FDG + PET marcha captación|Kolk|en este estudio diez participantes>un anillo de detectores>para saber en qué músculo
m_fdg|sóleo FDG + vóxel oscuro oscuros marcas|figura 3|cada columna corresponde>esos pequeños volúmenes
m_fdg|sóleo FDG + ATP oxígeno límite|trazadores metabólicos|esos pequeños volúmenes>esta medición combina
m_fdg|sóleo FDG + escala rojo histograma colores|figura 3|antes de comparar los colores>el rojo del primer corte>en la fila inferior
m_fdg|FDG + positrón fotones|trazadores metabólicos|el flúor dieciocho emite>un anillo de detectores
k_glut|GLUT4 + ensayo captación transporte función medición|Yuan|una estructura nos permite localizar>en un ensayo de función
k_glut|GLUT4 + criomicroscopía resolución mapa reconstrucción|Yuan|a la izquierda las zonas>al alinear y combinar>la resolución global publicada
k_glut|GLUT4 + citocalasina inhibidor cavidad|estructura experimental|el trazado muestra dos>atención al objeto del centro
k_glut|GLUT4 glucosa transportador + movimiento secuencia acceso alternante|Yuan|pasemos al mecanismo propuesto>después la glucosa queda rodeada>finalmente la glucosa
k_glut|GLUT4 + proyección profundidad|mapa de criomicroscopía|cómo se consiguió ese volumen>al alinear y combinar
k_pliegue|proteína + calor desnaturalización|respuesta al choque térmico|al aportar calor>en el organismo una célula
k_pliegue|mioglobina carga + calor desnaturalización|desnaturalización térmica|al aportar calor>ahora pasamos a una animación
k_pliegue|chaperona|proteínas auxiliares|en el organismo una célula>otras proteínas llamadas chaperonas>cuando el daño persiste
k_pliegue|AlphaFold predicción|alcance y limitaciones de AlphaFold|en azul vemos la estructura experimental>mirá el sitio de unión>la estructura del cristal pudo
k_pliegue|mioglobina + equina caballo espectrometría iones movilidad|desnaturalización térmica|cómo se estudia ese cambio>el equipo distinguió iones>la carga que mide el instrumento
k_pliegue|mioglobina + cristalografía rayos X cachalote|mioglobina oxigenada|este modelo se obtuvo por cristalografía>vamos a seguir la cadena
k_pliegue|mioglobina proteína + pH lisina glutamato|interacciones electrostáticas|ahora observá dos regiones>en condiciones habituales estos grupos>el pH influye
c_fibrina|fibrina fibrinógeno + trombina coágulo coagulación|mecanismos de polimerización|durante la coagulación una enzima>el corte deja al descubierto
c_fibrina|fibrina + factorXIII estabilidad enlace|enlaces y estabilidad|varias protofibrillas se agrupan
c_fibrina|fibrina + banda protofibrilla|bandas de fibrina|al repetirse los encajes>qué evidencia respalda ese orden
c_fibrina|fibrina + fuerza estirar resistencia mecánica|Houser|para saber cuánta fuerza>al principio la fibra cedía>en trombos coronarios se vieron
c_fibrina|fibrinógeno + rayos X cristalografía reconstrucción difracción|Kollman|al iluminar un cristal>hay zonas flexibles
c_fibrina|plaqueta + fibrinógeno|interplay|en la superficie de las plaquetas>una misma molécula puede unirse
c_fibrina|fibrina + trombo coronaria infarto|Silvain|en trombos coronarios se vieron>si el trombo llega a interrumpir
c_calcio|cardiomiocito corazón + calcio voltaje + fuerza contracción|Calcium Signaling|en una célula del corazón>esa entrada provoca>el calcio se une a la troponina
r_concentracion|acuaporina + orina concentrar|concentración de la orina humana|unas vesículas llevan canales>el agua entra por los canales
n_ojo_foton|ojo visión + luz rodopsina|transducción de la luz|cuando la rodopsina>esa cadena reduce>el interior del bastón
r_barrera|podocito + glomérulo barrera membrana|podocitos|después viene la membrana basal>las prolongaciones pequeñas>el agua y solutos pequeños
p_micro|alvéolo + confocal diámetro abertura|19213792|conviene distinguir esta fotografía>en ese estudio el diámetro>se midió la abertura
p_micro|alvéolo + tabique|tabiques|los espacios de aire se llaman>buscá los pequeños óvalos>en algunos tramos
p_micro|alvéolo + tinción hematoxilina eosina|cómo da contraste|los colores ayudan>es una guía para leer
"""
def pasajes(documentos):
    sal=defaultdict(list)
    for line in PASAJES.strip().splitlines():
        k,grupos,fuente,fragmentos=line.split('|')
        if k not in documentos:continue
        d=documentos[k]
        pistas=[tokens(s) for s in grupos.split('+')]
        refs=[n for n,f in enumerate(d['fuentes']) if plano(fuente) in plano(f[4])]
        pos=[]
        for texto in fragmentos.split('>'):
            hits=[n for n,v in enumerate(d['frase']) if plano(texto) in plano(v)]
            if len(hits)!=1:break
            pos.append(hits[0])
        else:
            if len(refs)==1 and all(pistas) and 0<len(pos)<=3:
                sal[k].append([[' '.join(g) for g in pistas],refs[0],pos])
                continue
        print(f'Aviso: falta un fragmento o una fuente inequívoca para {k} ({fuente}).')
    return sal

def canonical(url):
    # Los parámetros de consulta también identifican documentos. En particular,
    # DailyMed publica cada ficha bajo drugInfo.cfm?setid=<identificador>.
    # Descartar todo lo que sigue al signo de interrogación uniría medicamentos
    # distintos en una sola fuente y crearía aristas espurias entre sus capítulos.
    from urllib.parse import urlsplit,parse_qsl,urlencode
    p=urlsplit(url)
    ruta=p.path.rstrip('/').replace('/sites/books/','/books/')
    if p.hostname in ('www.ncbi.nlm.nih.gov','doi.org','pmc.ncbi.nlm.nih.gov',
                      'pubmed.ncbi.nlm.nih.gov','www.rcsb.org'):ruta=ruta.lower()
    pares=sorted((k,v) for k,v in parse_qsl(p.query,keep_blank_values=True) if not k.lower().startswith('utm_'))
    return p.scheme.lower()+'://'+p.netloc.lower()+ruta+('?'+urlencode(pares) if pares else '')

def leer_aula(documentos):
    """Conservar navegación por ID. El aula no aporta relatos ni citas nuevas."""
    aula=SALIDA.with_name('aula.json')
    sal={}
    if aula.is_file():
        for v in json.loads(aula.read_text(encoding='utf-8-sig')).get('vinculos',[]):
            a=v.get('id','')
            if a not in documentos:continue
            if a in sal:raise ValueError(f'Dos rutas del aula para {a}')
            fila={}
            for clave in ('funcion','alteracion','estudio','experimento','farmacologia','mapa'):
                b=v.get(clave)
                if isinstance(b,str) and b:
                    if b in documentos:fila[clave]=b
                    else:print('Destino ausente del aula:',a,clave,b)
            fila['origenes']=[k for k in v.get('origenes',[]) if k in documentos]
            if fila.get('farmacologia') and documentos[fila['farmacologia']]['pat']!=fila.get('alteracion'):
                raise ValueError(f'La intervención de {a} no corresponde a su patología.')
            sal[a]=fila
    return sal

def relaciones(aula,documentos):
    """Difundir solo entre un proceso y sus vistas, sin unir técnicas entre sí
    por aparecer en el mismo menú. La lista de orígenes conserva el contexto
    de una vista accesible desde más de una función."""
    import csv
    def normal(c):return c in documentos and documentos[c]['sec'] in ('','normal')
    for a,v in aula.items():
        if normal(a):
            for clave,tipo in [('alteracion','alteración'),('estudio','observación'),('experimento','experimento')]:
                b=v.get(clave)
                if b and b!=a:yield a,b,tipo,.99
        elif not documentos[a]['pat']:
            destino='alteración' if documentos[a]['sec']=='patologias' else 'contexto'
            fn=v.get('funcion')
            if normal(fn):yield fn,a,destino,.83
    tabla=SALIDA.with_name('relaciones.csv')
    if tabla.is_file():
        with tabla.open(encoding='utf-8-sig',newline='') as f:
            pares=[(r['ID función'],r['ID alteración'],r['ID estudio']) for r in csv.DictReader(f)]
    else:
        from puentes_atlas import pares
    for fn,pat,prueba in pares:
        v=aula.get(fn,{})
        if not v.get('alteracion'):yield fn,pat,'alteración',.99
        if not v.get('estudio'):yield fn,prueba,'observación',.99

def leer():
    lista=[]
    for path in sorted(ATLAS.glob("*.json")):
        datos=json.loads(path.read_text(encoding="utf-8-sig"))
        if not isinstance(datos,list):continue
        for item in datos:
            if isinstance(item,dict) and all(item.get(k) for k in ('id','titulo','frases')):
                item['frases']=[presentar(s) for s in item['frases']]
                lista.append(item)
    assert lista and len(lista)==len({r['id'] for r in lista}),"Faltan capítulos o hay identificadores duplicados."
    return lista
def unitaria(a):
    return a/np.maximum(np.linalg.norm(a,axis=-1,keepdims=True),1e-8)
def codificar(textos):
    from tokenizers import Tokenizer
    import onnxruntime as ort
    home=Path.home()/".cache/huggingface/hub"/("models--"+MODELO.replace("/","--"))/"snapshots"
    modelos=sorted(home.glob("*/onnx/model_quint8_avx2.onnx"))
    if not modelos:raise FileNotFoundError(f"No se encontró MiniLM bajo {home}")
    modelo=modelos[-1]
    tokenizer=modelo.parents[1]/'tokenizer.json'
    CACHE.mkdir(parents=True,exist_ok=True)
    cache=CACHE/(modelo.parents[1].name+'-mean128.npz')
    base={}
    if cache.exists():
        with np.load(cache,allow_pickle=False) as datos:
            base=dict(zip(datos['texto'].tolist(),datos['vector']))
    faltan=sorted(set(textos)-base.keys(),key=lambda s:(len(s),s))
    print(f"MiniLM · {len(set(textos))} textos · {len(faltan)} nuevos",flush=True)
    if faltan:
        tok=Tokenizer.from_file(str(tokenizer))
        tok.enable_truncation(max_length=128)
        tok.enable_padding(pad_id=tok.token_to_id('<pad>'),pad_token='<pad>')
        options=ort.SessionOptions()
        options.intra_op_num_threads=2
        options.inter_op_num_threads=1
        options.execution_mode=ort.ExecutionMode.ORT_SEQUENTIAL
        options.add_session_config_entry('session.intra_op.allow_spinning','0')
        ses=ort.InferenceSession(str(modelo),options,providers=['CPUExecutionProvider'])
        for i in range(0,len(faltan),24):
            lote=faltan[i:i+24]
            seq=tok.encode_batch(lote)
            ids=np.asarray([q.ids for q in seq],np.int64)
            mask=np.asarray([q.attention_mask for q in seq],np.int64)
            tipos=np.asarray([q.type_ids for q in seq],np.int64)
            emb=ses.run(['last_hidden_state'],dict(input_ids=ids,attention_mask=mask,token_type_ids=tipos))[0]
            m=mask[...,None].astype(np.float32)
            v=unitaria((emb*m).sum(axis=1)/np.maximum(m.sum(axis=1),1))
            assert v.shape==(len(lote),N) and np.isfinite(v).all()
            base.update(zip(lote,v))
            if i%240==0:print('  ',i+len(lote),flush=True)
        temp=cache.with_suffix('.tmp')
        with temp.open('wb') as f:np.savez(f,texto=np.asarray(list(base)),vector=np.stack(list(base.values())))
        os.replace(temp,cache)
    return base,modelo.parents[1].name

def construir():
    lista=leer()
    registro={a['id']:a for a in lista}
    cnt=Counter()
    for r in lista:
        cnt.update(plano(' '.join([r['titulo'],r.get('subtitulo',''),*r['frases']])).split())
    for v in sorted(cnt):
        if len(v)>=5 and v not in PARAR and v not in ALIAS and v.endswith('s'):
            for singular in (v[:-1],v[:-2] if v.endswith('es') else ''):
                if singular in cnt and len(singular)>3 and singular not in PARAR:
                    ALIAS[v]=ALIAS.get(singular,singular)
                    break
    # Incluir los términos que designan la especialidad de cada capítulo.
    grupos={'eco':'ecografía corazón sangre','rm':'resonancia cerebro sistema nervioso','c':'corazón circulación','m':'músculo','k':'metabolismo celular','p':'pulmón respiración',
            'r':'riñón urinario','ojo':'visión ojo','nervio':'nervio','piel':'piel','hueso':'hueso',
            'digestivo':'digestión','endocrino':'hormonas endocrino','linfa':'linfa inmunidad','reproductor':'reproducción'}
    docdatos={};fuentes={};urlid={};rel=defaultdict(set)
    terminos=Counter();frases=set();anclas={};gramas=Counter();temas=set(ALIAS.values())
    # Ante una referencia compartida, conservar primero la lección original.
    for r in sorted(lista,key=lambda a:a['id'].startswith('fx_')):
        k=r['id'];pat=r.get('patologia','') if k.startswith('fx_') else ''
        etapas=[]
        if k.startswith('fx_') or r.get('seccion')=='farmacologia':
            assert pat in registro and k=='fx_'+pat and r.get('seccion')=='farmacologia',(k,pat)
            assert registro[pat].get('seccion')=='patologias' and r.get('fuentes'),(k,'falta patología o bibliografía')
            etapas=r.get('etapas',list(range(5)))
            assert len(etapas)==len(r['frases']) and set(etapas)==set(range(5)),(k,'etapas de farmacología')
        partes=(pat or k).split('_')
        grupo=grupos.get(partes[0],grupos.get(partes[1] if len(partes)>1 else '',partes[0]))
        seccion=plano(r.get('seccion',''))
        modalidad={'historia':'historia experimento','analisis':'medición imagen','patologias':'patología','farmacologia':'farmacología tratamiento diana'}.get(seccion,'')
        prefix=' '.join([r['titulo'],r.get('subtitulo','')])
        desc=FX.get(pat,[''])[0] if pat else TAGS.get(k,'')
        contexto=' '.join([registro[pat]['titulo'],TAGS.get(pat,'')]) if pat else ''
        cabeza=f"{prefix}. {desc or grupo}."
        frases.add(cabeza)
        textos=r['frases']
        frases.update(textos)
        # Ponderaciones por campo. No alteran los extractos del capítulo.
        palabras=Counter();especificas=set()
        def sumar(cadena,peso,marca=False):
            ks=tokens(cadena)
            for t in ks:
                palabras[t]+=peso
                if marca:especificas.add(t)
            if marca:
                for tam in (2,3):
                    for j in range(len(ks)-tam+1):
                        ng=' '.join(ks[j:j+tam])
                        if len(ng)<50:gramas[ng]+=1
        sumar(r['titulo'],4.2,True);sumar(r.get('subtitulo',''),2.8,True)
        sumar(desc,3.6,True);sumar(grupo,.86);sumar(modalidad,3.4,True)
        if pat:sumar(contexto,1.32)
        if r.get('tipo')=='experimento':sumar("experimento",2.7)
        tokfr=[]
        # Solo interpretar como fechas las que también constan en el título
        # o en las referencias de este capítulo. Evita tratar un recuento de
        # vóxeles o de células como si fuera un año de publicación.
        titulos=[prefix]+[r0[0] for r0 in r.get('fuentes',[]) if isinstance(r0,list) and r0]
        anios=set(re.findall(r'\b(?:1[5-9]|20)\d{2}\b',' '.join(titulos)))
        for a in textos:
            xs=tokens(a)+[y for y in fechas(a) if y in anios]
            palabras.update(xs);tokfr.append(' '.join(xs))
        referencias=[];origenes=[]
        for fuente in r.get('fuentes',[]):
            if not isinstance(fuente,list) or len(fuente)<2:continue
            nom,url=fuente[:2]
            if not url.startswith('http'):continue
            sumar(nom,1.88);temas.update(tokens(nom))
            origenes.append(fuente_local(nom,url)+[nom]);frases.add(nom)
            uid=canonical(url)
            for cifra in re.findall(r'\d{5,}',uid):palabras[cifra]+=6.0
            if uid not in urlid:
                urlid[uid]=len(urlid)
                fuentes[uid]={"url":url,"titulo":nom,"caps":[]}
            ref=urlid[uid]
            referencias.append(ref);fuentes[uid]['caps'].append(k)
            rel[k].add(ref)
        terminos.update(palabras.keys());temas.update(especificas)
        docdatos[k]=dict(id=k,tit=r['titulo'],tem=cabeza,frase=textos,tf=palabras,especial=especificas,
                         x=tokfr,refs=referencias,sec=seccion,gr=grupo,fuentes=origenes,pat=pat,etapas=etapas)
    total=len(lista)
    media=sum(sum(d['tf'].values()) for d in docdatos.values())/total
    nombres={'atpsintasa':'ATP sintasa','acetilcoa':'acetil-CoA','oxigeno':'oxígeno','corazon':'corazón','rinon':'riñón',
        'co2':'dióxido de carbono','tc':'tomografía computarizada','rx':'radiografía con rayos X','probomba':'insuficiencia cardíaca',
        'ecg':'electrocardiograma','resonancia':'resonancia magnética','ecografia':'ecografía y ultrasonido','eritrocito':'glóbulo rojo',
        'atp':'ATP','trombo':'coágulo de sangre','historia':'historia del descubrimiento','medicion':'medición instrumental',
        'ph':'pH y acidez','glut4':'transportador GLUT4','fdg':'fluorodesoxiglucosa FDG',
        'soleo':'músculo sóleo','farmacologia':'farmacología y tratamiento','diana':'diana terapéutica',
        'efectofx':'mecanismo de acción','factorxa':'factor Xa','factorxiii':'factor XIII',
        'patologia':'enfermedad','evidencia':'estudio científico','experimento':'experimento'}
    # Los vectores de proyección comprenden términos del corpus, nombres y
    # expresiones contiguas de dos o tres conceptos procedentes de títulos reales.
    for t,df in sorted(terminos.items()):
        if not t.isdigit() and (len(t)>=3 or t in ('tc','rx','rm','ph')):
            anclas[t]=nombres.get(t,t)
    for ng,f in sorted(gramas.items()):
        ts=ng.split()
        if (len(ts)==2 or f>=2) and all(a in anclas for a in ts):
            anclas[ng]=' '.join(nombres.get(a,a) for a in ts)
    # Indizaciones reproducibles. Los alias y el vocabulario no se derivan de
    # búsquedas del usuario ni se guardan consultas anteriores.
    emb,snapshot=codificar(frases|set(anclas.values()))
    filas=[];mapeo={}
    def poner(v):
        filas.append(v);return len(filas)-1
    def idx(s):
        if s not in mapeo:mapeo[s]=poner(emb[s])
        return mapeo[s]
    vocab={k:[round(math.log(1+(total-df+.5)/(df+.5)),5),idx(anclas[k]) if k in anclas else -1] for k,df in sorted(terminos.items())}
    combos={s:idx(a) for s,a in anclas.items() if ' ' in s}
    docs=[];rutas=recorridos(docdatos);tramos=pasajes(docdatos)
    for k,d in docdatos.items():
        tf=d['tf'];l=sum(tf.values());norm=1.3*(.45+.55*l/media)
        pesos={a:round(n/(n+norm),5) for a,n in sorted(tf.items())}
        fvec=[idx(x) for x in d['frase']]
        utext=unitaria(np.mean([emb[a] for a in d['frase']],axis=0))
        v=poner(unitaria(.62*emb[d['tem']]+.38*utext))
        docs.append({'id':k,'v':v,'f':fvec,'x':d['x'],'tf':pesos,'head':' '.join(sorted(d['especial'])),
           'refs':d['refs'],'sec':d['sec'],'grupo':d['gr'],
           'entrada':' '.join(tokens(INTRODUCCIONES.get(k,''))),
           'titulo':' '.join(sorted(set(tokens(d['tit'])))),
           'citas':[a+[idx(a[4])] for a in d['fuentes']], 'ruta':rutas.get(k,[])})
        if k in tramos:docs[-1]['pasajes']=tramos[k]
        if d['pat']:
            docs[-1].update(patologia=d['pat'],etapas=d['etapas'],ref_fx=indice_fx(k,d))
    # Grafo bipartito capítulo -> estudio, más relaciones conceptuales explícitas.
    # Cada arista incluye punteros a las bibliografías de ambos capítulos.
    enlaces={}
    def une(a,b,nombre,w):
        if a==b or a not in docdatos or b not in docdatos or not rel[a] or not rel[b]:return
        pk=tuple(sorted([a,b]))
        if pk in enlaces and enlaces[pk][3]>=w:return
        # La cita común, o las dos bibliografías si los capítulos no comparten
        # una fuente, documentan el contexto. No se escoge un estudio al azar.
        fuentesAB=sorted((rel[a]&rel[b]) or (rel[a]|rel[b]))
        enlaces[pk]=[a,b,nombre,w,fuentesAB]
    for k,(_,_,trozos) in rutas.items():
        for destino,_ in trozos:une(k,destino,'continuidad documentada',.95)
    for k,d in docdatos.items():
        if d['pat']:une(k,d['pat'],'farmacología',1.)
    aula=leer_aula(docdatos)
    for a,b,t,peso in relaciones(aula,docdatos):une(a,b,t,peso)
    for cad in RUTAS:
        ar=cad.split()
        for a,b in zip(ar,ar[1:]):une(a,b,'continuidad',.78)
    for grupo,nombre in [(ESTUDIOS,'observación'),(ALTERACIONES,'alteración')]:
        for cad in grupo:
            a,*otros=cad.split()
            for b in otros:une(a,b,nombre,.94)
    # Dos capítulos pueden reutilizar una licencia o la misma tomografía.
    # La tabla estudios[].caps permite encontrarlos por referencia sin inventar
    # una relación fisiológica entre todos los pares que comparten una URL.
    mat=np.asarray(filas,dtype=np.float32)
    assert mat.shape[1]==N and np.all(np.isfinite(mat))
    valores=np.clip(np.rint(mat*127),-127,127).astype(np.int8)
    assert np.all(np.linalg.norm(valores.astype('f'),axis=1)>0)
    meta=dict(version=1,dim=N,modelo=MODELO,revision=snapshot,licencia="Apache-2.0",licencia_url="https://huggingface.co/"+MODELO,
        metodo="MiniLM / media enmascarada / L2 / int8, BM25 y vecindad de evidencias",
        corpus=hashlib.sha256(json.dumps(lista,sort_keys=True,ensure_ascii=False).encode()).hexdigest(),
        nvec=len(filas),vectores=base64.b64encode(valores.tobytes()).decode(),
        indicadores=sorted(INDICADORES & terminos.keys()),agentes=sorted(AGENTES & terminos.keys()),alias=ALIAS,parar=sorted(PARAR),fuera=sorted(FUERA),entidades=sorted(ENTIDADES & terminos.keys()),genericos=sorted(GENERICOS),temas=sorted(temas&terminos.keys()),vocab=vocab,combos=combos,
        aula=aula,estudios=list(fuentes.values()),aristas=list(enlaces.values()),capitulos=docs)
    for cap in docs:
        assert len(cap['x'])==len(cap['f']) and all(0<=i<len(filas) for i in cap['f'])
    SALIDA.parent.mkdir(parents=True,exist_ok=True)
    temp=SALIDA.with_suffix('.tmp')
    temp.write_text(json.dumps(meta,ensure_ascii=False,separators=(',',':')),encoding='utf-8')
    os.replace(temp,SALIDA)
    print(f"{len(docs)} capítulos · {sum(len(d['x']) for d in docs)} extractos · {len(fuentes)} fuentes · {len(enlaces)} aristas temáticas · {len(filas)} vectores de {N} componentes · {SALIDA.stat().st_size} bytes",flush=True)
if __name__=='__main__':
    t=time.monotonic()
    construir()
    print(f"Índice generado en {time.monotonic()-t:.2f} segundos.",flush=True)

