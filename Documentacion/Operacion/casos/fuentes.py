"""Epígrafes propios y destinos físicos del atlas. Sin citas literales."""
import json,hashlib,sys
from pathlib import Path
s=Path(__file__).resolve().parent
a=s.parents[1]/'A2/Astra' if s.parent.name=='Micro26' else s.parents[2]
op=a/'Content/Datos/Astra/operacion'
capitulos={v['comando']:v for v in json.loads((op/'recorrido.json').read_text('utf-8-sig'))['nodos']}
fuentes=[]
def ref(id,titulo,url,parte,ruta,descripcion,destinos):
    p=op/ruta
    assert p.exists()
    lista=[]
    for n,(destino,frase,t) in enumerate(destinos,1):
        comando='bypass '+destino
        assert 0<=frase<len(capitulos[comando]['frases'])and 45<=len(t)<450
        lista.append(dict(id=id+'_'+str(n),texto=t,destino=comando,frase_operacion=frase,tipo='epigrafe_propio'))
    fuentes.append(dict(id=id,titulo=titulo,url=url,referencia=parte,ruta=p.relative_to(a).as_posix(),
        sha256=hashlib.sha256(p.read_bytes()).hexdigest(),descripcion=descripcion,fragmentos=lista))
gong='https://doi.org/10.3389/fcvm.2026.1766112'
vyas='https://doi.org/10.7759/cureus.7045'
ref('pdb_1tb6','Complejo de antitrombina, trombina y un mimético de heparina','https://www.rcsb.org/structure/1TB6',
    'Li y cols., 2004 · cristal 1TB6 · difracción a 2,5 Å · DOI 10.1038/nsmb811','antitrombina.bin',
    'Reconstrucción propia de dos superficies moleculares y los enlaces del imitador sintético.',
    [('heparina',2,'La cadena SR123781 que se ve en el cristal 1TB6 tiene 16 azúcares. Es un imitador sintético de la heparina. El preparado clínico contiene cadenas de longitudes diversas.'),
     ('heparina',3,'En el cristal, la cadena del mimético enlaza la antitrombina y la trombina. La variante S195A de trombina está inactiva. El factor Xa no está en esa estructura.'),
     ('heparina',3,'La difracción de rayos X da acceso a la disposición de las proteínas. La cámara recorre el complejo cristalográfico. El experimento no midió la velocidad de la reacción en el paciente.')])
ref('act_magnetico','Tiempo de coagulación activado con detección magnética','https://pmc.ncbi.nlm.nih.gov/articles/PMC7965513/',
    'Point-of-Care Testing for Anticoagulation Monitoring in Neuroendovascular Procedures · apartado de dispositivos de ACT, tubo con imán','anticoagulacion.json',
    'Corte animado del lector, sin valores de referencia clínica. El esquema comparte el método instrumental, sin trasladar indicaciones de otra especialidad.',
    [('heparina',4,'El imán de un tipo de lector de ACT se queda abajo mientras el tubo gira. Un detector fijo reconoce el campo magnético desde fuera del tubo.'),
     ('heparina',5,'Al formarse el coágulo, el imán sube con el tubo y deja de detectarse. Ese cambio permite medir un intervalo en segundos desde la activación de la muestra.'),
     ('heparina',6,'El activador y el instrumento cambian la interpretación del tiempo de coagulación activado. No se puede intercambiar automáticamente el resultado de dos técnicas.'),
     ('heparina',7,'La sonda de flujo mide volumen por unidad de tiempo en un vaso. El ensayo de coagulación mide segundos en una muestra. Son observaciones distintas del mismo contexto quirúrgico.')])
ref('gong_2026_fig1','Flujos de mamaria y safena antes y después de la reconstrucción',gong,
    'Gong, Zhang y Wang, 2026 · figura 1, paneles a y b','gong_01.png',
    'Cuatro curvas de flujo por tiempo de tránsito. Dos conductos y dos momentos del mismo paciente.',
    [('inversion',2,'El eje vertical de la gráfica TTFM está en mL/min. El cero separa el flujo hacia la coronaria del flujo que vuelve hacia la subclavia en el registro de la mamaria.'),
     ('inversion',3,'Durante el robo coronario subclavio, el equipo informó −15 mL/min de media en la mamaria. La traza pasa repetidas veces por debajo de cero.'),
     ('inversion',4,'En el registro simultáneo del caso de Gong, la safena aportaba +107 mL/min. Las dos líneas pertenecen a dos injertos diferentes.'),
     ('relectura',4,'Tras cambiar el origen de la mamaria, el control por tiempo de tránsito indicó +49 mL/min en la mamaria y +72 mL/min en la safena.'),
     ('relectura',5,'El signo de la media en la mamaria cambió de negativo a positivo. Compará las dos gráficas ubicando el cero en la misma escala vertical.')])
ref('gong_2026_trazo','Cómo se digitalizó una curva de caudal',gong,
    'Derivación de la figura 1 · trazo azul por columna · método y comparación de medias','ttfm_lectura.json',
    'La guía recorre el papel sin asignar segundos. Si la tinta azul no es distinguible se marca el intervalo.',
    [('inversion',3,'El lector recupera las posiciones del trazo azul. Las columnas sin evidencia de tinta se marcan como interpoladas. El valor en el cursor es aproximado y la media publicada se mantiene por separado.'),
     ('relectura',5,'Las curvas de la publicación conservan el orden horizontal, sin escala temporal en segundos. El latido del atlas es independiente de la velocidad con que recorre la figura el cursor.')])
ref('gong_2026_fig2','Fotografía de una conexión en Y del injerto',gong,
    'Gong, Zhang y Wang, 2026 · figura 2, foto operatoria opcional','gong_02.png',
    'La fotografía clínica se consulta voluntariamente desde Explorar caso, con la mamaria o la safena en Y seleccionada.',
    [('relectura',2,'En la foto quirúrgica de la unión en Y, el extremo superior del paciente queda a la izquierda. La rama de la torácica interna (LIMA) nace de la vena safena (SVG). Ubicá primero la aorta.'),
     ('relectura',3,'Al tomar la alimentación de un injerto de safena, la mamaria se independizó de la baja presión al otro lado de la estrechez subclavia. La unión coronaria se mantuvo.')])
ref('gong_2026_fig4','El origen de la mamaria y la estrechez subclavia',gong,
    'Gong, Zhang y Wang, 2026 · figura 4, esquemas a y b','gong_04.png',
    'El dibujo de los autores se conserva separado de la fotografía y del modelo interactivo.',
    [('inversion',6,'La estenosis de la subclavia se ubica antes del origen de la torácica interna izquierda. El origen del injerto puede quedar con poca presión.'),
     ('relectura',2,'La figura de la reconstrucción esquematiza la nueva fuente de sangre para el extremo proximal del injerto. El desvío cambia el camino sin quitar la estrechez subclavia.')])

ref('vyas_fig2','Electrocardiograma inicial y evolución de un espasmo del injerto',vyas,
    'Vyas, Khan y Singh, 2020 · figura 2 y párrafo clínico posterior a la figura 4','Vyas2.jpg',
    'Se destaca la ubicación de V2, V3 y V4 en el registro temprano. Los hallazgos posteriores constan por escrito.',
    [('reevaluacion',0,'La figura 2 recoge el electrocardiograma de las primeras dos horas después del bypass. Hay que separar el momento del registro del día siguiente que describe el texto.'),
     ('reevaluacion',2,'Al día siguiente volvió la angina y persistían alteraciones del ST en V2, V3 y V4. Este dato procede del informe de seguimiento. El ECG visible es anterior.'),
     ('reevaluacion',4,'El caso de Vyas continuó con otro bypass usando un injerto de vena safena. El desenlace de esa persona no indica qué intervención corresponde en otra situación.')])
ref('vyas_fig3','Espasmo del injerto en angiografía',vyas,
    'Vyas, Khan y Singh, 2020 · figura 3, antes de la nitroglicerina','Vyas3.jpg',
    'La flecha roja señala el vaso. El círculo de orientación y la ampliación son del atlas.',
    [('espasmo',2,'Una angiografía usa rayos X y contraste para mostrar el interior del vaso. El dibujo de la columna de contraste orienta sobre la luz del injerto.'),
     ('espasmo',3,'Cerca de la flecha roja en la angiografía previa se afina la columna opacificada de la torácica interna izquierda.'),
     ('espasmo',4,'Los autores identificaron un espasmo difuso de la mamaria. El corte de la capa media ilustra músculo liso contraído, que la angiografía no resuelve por separado.')])
ref('vyas_fig4','Respuesta inmediata al nitrato y límites de la comparación',vyas,
    'Vyas, Khan y Singh, 2020 · figura 4, después de nitroglicerina','Vyas4.jpg',
    'Comparación cualitativa de dos proyecciones distintas del mismo caso.',
    [('nitrato',1,'En la segunda angiografía el equipo observó alivio del espasmo después de la nitroglicerina. La respuesta inmediata al fármaco puede ser transitoria.'),
     ('nitrato',3,'Ubicá los alambres del esternón para ver que cambió el ángulo de la proyección. Las dos fotos del injerto no permiten cuantificar el cambio de diámetro contando píxeles.'),
     ('nitrato',5,'Que la luz parezca más amplia en la imagen de control no asegura una recuperación sostenida. Seguí el caso hasta el relato del dolor y el nuevo control.')])
assert len(set(z['id']for z in fuentes))==len(fuentes)
dest=s/'fuentes.json'
out=json.dumps(fuentes,ensure_ascii=False,indent=2).encode('utf8')
if '--generar' in sys.argv and not dest.exists():dest.write_bytes(out)
assert dest.read_bytes()==out
print(len(fuentes),sum(len(z['fragmentos'])for z in fuentes),hashlib.sha256(out).hexdigest())