"""Demostración vinculada al mismo cálculo interactivo. Control y tiempos independientes."""
import sys,json,voz,hashlib
from voz import b,pieza

n=dict(id='laboratorio',titulo='El mapa de las conexiones',frases=[
    'Mirá los dos caminos que llegan al mismo músculo. El sensor rodea el injerto, de color turquesa.',
    'Empezá por el centro del mapa. Arriba están los dos caudales. A la derecha se suman para calcular lo que recibe esa región.',
    'Por el injerto pasan unos treinta y cinco mililitros por minuto. La arteria original añade otros trece.',
    'Guardemos este instante para repetir el experimento. ¿Qué pasa si el sensor deja de informar?',
    'Mirá el recuadro del sensor. Se perdió la lectura. Los puntos siguen circulando y el cálculo del aporte regional sigue activo.',
    'Recuperamos la señal. Ahora vamos a cambiar algo en el propio vaso.',
    'Acercate a la pared del injerto. La zona central por donde pasa la sangre se llama luz.',
    'En el mapa, seguí el radio local. Lo reducimos a la mitad en un tramo corto.',
    'Para entender el efecto, imaginá un tubo rígido y un flujo estable que avanza en capas.',
    'En ese caso ideal, la facilidad para dejar pasar el líquido depende del radio elevado a la cuarta potencia.',
    'Si dividimos el radio por dos, la conductancia de ese tramo queda en una dieciseisava parte.',
    'El resto del puente conserva su calibre. En este ejemplo, el tramo que cambiamos aportaba al principio la décima parte de la resistencia.',
    'Volvamos a los dos caminos. El injerto aporta menos y la arteria nativa compensa una parte. A la derecha, el total de la región bajó.',
    'Rebobinemos. Volvemos al radio inicial. Ahora vamos a producir otra disminución de la lectura.',
    'Esta vez facilitamos el paso por la arteria original. Fijate en los dos números del centro.',
    'Por el puente pasan unos quince mililitros por minuto. Sin embargo, la suma que recibe la región ha aumentado.',
    'Vimos dos lecturas bajas con efectos distintos. Para entender una medición necesitamos saber qué ocurre en el otro camino.',
    'Recuperemos la referencia y cambiemos de escala. Un solo injerto no nos dice cuánto bombea el corazón en conjunto.',
    'Seguí la fila del volumen por latido. En este ejemplo, el corazón expulsa setenta mililitros y late setenta y cinco veces por minuto.',
    'Al multiplicar, obtenemos cinco litros y cuarto por minuto. Ese es el gasto cardíaco.',
    'Ahora reducimos el volumen a cincuenta mililitros por latido. El ritmo y el contenido de oxígeno en la sangre se mantienen constantes.',
    'El gasto baja a tres litros y tres cuartos por minuto. También cae la cantidad de oxígeno que puede distribuir la sangre en ese tiempo.',
    'Fijate en la última fila. También cambió la presión que haría falta para mover ese caudal por los pulmones.',
    'Desde atrás vemos las venas pulmonares que desembocan en la aurícula izquierda. El flujo medio pulmonar es aquí igual al gasto cardíaco.',
    'Sin cambiar ese flujo ni la resistencia, aumentamos la presión en la aurícula. Es la presión que encuentra la sangre al salir de los pulmones.',
    'En el extremo derecho, la presión arterial pulmonar media sube en la misma cantidad. El resultado depende de haber fijado las otras variables.',
    'Para la siguiente prueba volvemos a las condiciones de partida. Ahora seguí los vasos del riñón.',
    'La presión arterial media es de noventa y cinco milímetros de mercurio. Restamos seis de presión venosa central. La diferencia es ochenta y nueve.',
    'Aumentamos solamente la presión venosa. Mirá cómo se reduce el gradiente de presión.',
    'También cambiaron los caudales de arriba. En el circuito, la misma presión venosa influye sobre la salida de la circulación coronaria.',
    'Esto permite explorar una relación. Para conocer la función renal harían falta otras observaciones, como la evolución de la orina y la creatinina.',
    'Volvamos al inicio. Las flechas muestran qué datos usamos para cada cálculo. El color ámbar indica cuánto cambió cada resultado.',
    'En Operación, abrí Conexiones. Podés guardar tu referencia, mover una sola variable y rebobinar para comparar.'
])
# Una pista para cada frase y una sola fuente de tiempo para imagen, audio y navegación.
fichas=[
("Dos vías de entrada","La sonda mide una rama de la circulación."),
("Total regional","Injerto + coronaria nativa"),
("Punto de partida","35,5 + 13,3 ≈ 48,8 mL/min"),
("Referencia guardada","Misma presión, mismo latido y mismo calibre."),
("Sin registro","Un dato ausente no equivale a un caudal de cero."),
("Señal disponible","El caudal del injerto vuelve a ser visible."),
("Dentro del injerto","Radio = distancia desde el centro hasta la pared."),
("Calibre del tramo","Radio inicial × 0,50"),
("Supuestos del modelo","Tubo rígido · régimen laminar · viscosidad constante"),
("Conductancia relativa","(radio actual / radio inicial)⁴"),
("Efecto local","0,5 × 0,5 × 0,5 × 0,5 = 0,0625"),
("Resistencias en serie","Tramo elegido al inicio   10 %     /     Resto del puente   90 %"),
("El total disminuye","22,5 + 21,1 ≈ 43,7 mL/min · cifras redondeadas"),
("Rebobinado","Restauramos las condiciones que guardamos."),
("Competencia","Mayor conductancia de la vía nativa."),
("El total aumenta","15,4 + 38,4 ≈ 53,8 mL/min"),
("Lo que falta medir","¿Qué parte del flujo llega por la otra vía?"),
("Del injerto al cuerpo","Cambiamos de mililitros a litros por minuto."),
("Volumen sistólico","Cantidad de sangre que expulsa el ventrículo en un latido."),
("Gasto cardíaco","70 mL × 75 latidos/min = 5,25 L/min"),
("Un cambio a la vez","Mismo ritmo y mismo contenido de O₂."),
("Aporte de oxígeno","3,75 L/min × 197,28 mL de O₂ por litro ≈ 740 mL/min"),
("Circulación pulmonar","Seguimos el efecto del gasto sobre la presión."),
("Retorno pulmonar","Las venas pulmonares llevan sangre al corazón."),
("Presión de salida","La presión auricular pasa de 8 a 14 mmHg."),
("Presión arterial pulmonar media","Presión auricular + gasto × resistencia pulmonar"),
("De la aorta al riñón","Volvemos a la referencia. Mirá la tercera fila."),
("Gradiente aproximado","95 − 6 = 89 mmHg"),
("Más presión de salida","95 − 16 = 79 mmHg"),
("Una entrada compartida","El modelo utiliza la presión venosa en dos cálculos."),
("Límite de la aproximación","El gradiente de presión no determina por sí solo el filtrado."),
("Rebobinado","Recuperamos la presión venosa y los caudales de referencia."),
("Ahora probá vos","Operación   /   Conexiones   F5   /   Guardar referencia   /   Rebobinar   R")
]
assert len(fichas)==len(n['frases'])==33
def emitir():
    voz.nodos.append(n)
    voz.generar([len(voz.nodos)-1])


def empaquetar(prueba=False):
    import numpy as np
    from datos import leer,volcar,suma,resample_poly
    ondas=[];inicio=[];hashes=[];m=0
    for i,t in enumerate(n['frases']):
        q,h=leer(n,i,prueba)
        ondas.append(q);hashes.append(h);inicio.append(m/24000)
        m+=len(q)
    muestra=(m+999)//1000
    y=np.pad(np.concatenate(ondas),(0,muestra*1000-m)).astype('<i2')
    pcm=np.clip(np.rint(resample_poly(y.astype('float32'),147,160,window=('kaiser',8.6))),-32768,32767).astype('<i2')
    if all(hashes):
        volcar(b/'activos/by_laboratorio.pcm',pcm.tobytes())
        volcar(b/'pistas/laboratorio.s16le',y.tobytes())
    doc=dict(**n,inicio=inicio,duracion=muestra/24,frames=muestra,provisional=not all(hashes),fichas=fichas,huellas=hashes,voz=suma(y.tobytes()),aplicacion=suma(pcm.tobytes()))
    volcar(b/'activos/operacion/laboratorio.json',json.dumps(doc,ensure_ascii=False,indent=1).encode('utf8'))
    print('Taller',len(inicio),'frases',muestra,'cuadros',hashes.count(None),'provisionales')
def imagenes(nombre,modo='voz'):
    from datos import volcar
    from pathlib import Path
    import shutil
    w=b.parent;d=w/nombre;d.mkdir(exist_ok=True)
    assert d.resolve().parent==w and not list(d.glob('*.mp4'))
    doc=json.loads((b/'activos/operacion/laboratorio.json').read_text('utf8'))
    cine=modo!='app';video=modo=='video'
    if video:assert not doc['provisional']
    g=doc['duracion']
    pos=[0.] if video else [((a+z)*.5)/g for a,z in zip(doc['inicio'],doc['inicio'][1:]+[g])]
    entradas=[]
    for k,t in enumerate(pos):entradas.append(dict(id='by_laboratorio',f=t,nombre='taller'if video else 'f_000_%02d'%k,video=video,cine=cine,fin=g if video else 0.))
    volcar(w/(nombre+'.json'),json.dumps(dict(carpeta=d.as_posix(),fps=24,ffmpeg=shutil.which('ffmpeg'),planos=entradas),ensure_ascii=False,indent=1).encode('utf8'))
    print(nombre,modo,len(entradas),'tomas')
if __name__=='__main__':
    cmd=sys.argv[1]
    if cmd=='voz':emitir()
    elif cmd=='borrador':empaquetar(True)
    elif cmd=='empacar':empaquetar()
    else:imagenes(cmd,sys.argv[2])