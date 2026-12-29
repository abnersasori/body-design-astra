"""Una lectura del injerto y dos estados del corazón. Cálculo nativo de F6."""
import sys,json,voz
from voz import b

# Una sola tabla ordenada para el aula, los rótulos, el reloj de lectura y la búsqueda.
# Foco 0 unión, 1 luz, 2 conjunto, 3 pulmón, 4 riñón, 5 sensor, 6 corte del ventrículo.
datos=[
# 00
(2,'Una lectura casi idéntica','¿Puede el puente llevar casi la misma cantidad de sangre en dos latidos muy distintos?', 'Vamos a comparar dos situaciones en el mismo cuerpo. En las dos, el sensor del puente va a mostrar casi el mismo número.'),
(2,'Del corazón al resto del cuerpo','La frecuencia queda fija en 75 latidos por minuto. Cada nuevo estado resume varios latidos calculados.', 'Seguimos a setenta y cinco latidos por minuto. Esta vez, al cambiar la fuerza de la contracción, el modelo calcula cómo responden las presiones y el caudal.'),
(6,'Dos momentos del latido','Mirá la cavidad por debajo de la mitral. En cada latido cambia el volumen de sangre que contiene.', 'Abrimos un corte del corazón. Ubicá el ventrículo izquierdo. Mirá cómo se llena y cómo se vacía en parte al contraerse.'),
(6,'Cuánta sangre sale','El volumen por latido se calcula restando el volumen final al volumen que había antes de la expulsión.', 'La diferencia entre esos dos volúmenes es lo que expulsa en un latido. Al principio salen unos sesenta y nueve mililitros.'),
(6,'Una parte del volumen inicial','Fracción de eyección = volumen expulsado / volumen inicial. El dibujo muestra el movimiento y el circuito calcula el valor.', 'Para saber qué fracción salió, dividimos lo expulsado entre lo que había justo antes de la contracción. Salió cerca del cincuenta y seis por ciento.'),
(2,'El caudal de todo el cuerpo','68,7 mL por latido × 75 latidos por minuto ≈ 5,15 L/min. Los cálculos usan valores sin redondear.', 'Ahora mirá el gasto cardíaco. En un minuto salen algo más de cinco litros hacia la circulación general.'),
(5,'El caudal de un solo injerto','Lectura de referencia del modelo ≈ 35,3 mL/min. El sensor rodea el conducto que se añadió durante el bypass.', 'Acercamos la vista a la sonda del puente. Acá pasan unos treinta y cinco mililitros por minuto. Estamos midiendo una sola rama.'),
(5,'Guardamos el punto de partida','Referencia guardada. El color ámbar mostrará la diferencia con estos valores iniciales.', 'Guardamos este latido de referencia. A partir de ahora, en ámbar vas a ver cuánto se aparta cada resultado de su valor de partida.'),
# 08
(6,'Menor capacidad de contracción','Cambiamos únicamente el componente activo del ventrículo izquierdo. El porcentaje del mando pertenece al modelo.', 'Regresemos al ventrículo izquierdo. Vamos a reducir su capacidad para contraerse, sin cambiar el ritmo del corazón.'),
(6,'El efecto en el ventrículo','El mando modifica la fuerza activa del modelo. La fracción de eyección es un resultado distinto.', 'Fijate en la fracción de eyección. Ahora sale alrededor del treinta y siete por ciento de lo que había en la cavidad.'),
(6,'De la fracción al volumen','Sale menos sangre por latido. La fracción de eyección sola no informa el volumen absoluto expulsado.', 'Para saber cuánto sale en realidad, miramos también los mililitros. En este nuevo estado se expulsan unos sesenta por latido.'),
(2,'El cambio por minuto','60 mL por latido × 75 latidos por minuto ≈ 4,50 L/min. La frecuencia sigue fija.', 'A la misma frecuencia, el gasto cardíaco bajó a cuatro litros y medio por minuto.'),
(2,'La entrega de oxígeno','El contenido arterial se mantiene constante. Aporte de oxígeno = litros de sangre por minuto × oxígeno por litro.', 'Cada litro de sangre transporta la misma cantidad de oxígeno que antes. Al circular menos litros por minuto, también baja la entrega de oxígeno.'),
(2,'Qué recibe el cuerpo','En este ensayo, la entrega calculada pasa de unos 1.016 a 887 mL de oxígeno por minuto.', 'Es el oxígeno que la circulación pone a disposición del cuerpo. Para saber cuánto consume un órgano necesitaríamos otros datos.'),
(3,'La salida de los pulmones','Las venas pulmonares desembocan en la aurícula izquierda. Esa presión forma parte del circuito pulmonar.', 'Seguimos las venas del pulmón hasta la aurícula izquierda. Con la contracción más débil, la presión media de esa aurícula aumentó.'),
(3,'Dos efectos a la vez','Para interpretar la presión de la arteria pulmonar hay que considerar también el flujo y la resistencia pulmonar.', 'En la arteria pulmonar ocurre algo interesante. La presión de salida es mayor, pero también ha disminuido el caudal.'),
(3,'El balance en el pulmón','Media pulmonar ≈ presión auricular + caudal pulmonar × resistencia. En este circuito cambia de 17,7 a 18,0 mmHg.', 'Esos efectos se compensan en parte. La presión media de la arteria pulmonar solo aumentó unas décimas de milímetro de mercurio.'),
(4,'Entrada y salida del riñón','Aproximación del gradiente de presión. Usamos la presión venosa central para representar la salida.', 'Bajamos hasta el riñón. Buscá la arteria roja y la vena azul. Vamos a restar la presión de salida de la presión de entrada.'),
(4,'Una diferencia más pequeña','Antes ≈ 88,4 mmHg. Ahora ≈ 77,2 mmHg. Usamos las presiones medias que calcula el circuito.', 'Las dos presiones bajaron. La de entrada cayó más. Por eso quedó una diferencia menor entre ambos lados.'),
(4,'La pregunta que queda abierta','La diferencia de presión es una aproximación. Faltan la respuesta de los vasos renales y otras mediciones.', 'Ese número orienta sobre la presión disponible. Por sí solo no nos dice cuánto está filtrando el riñón.'),
# 20
(0,'El pulso llega al injerto','La presión de la aorta alimenta el origen del puente. El calibre del injerto se mantuvo constante.', 'Volvemos a la unión de las dos arterias. El puente sigue teniendo el mismo calibre. Ahora le llega sangre a menor presión.'),
(5,'Cuánto cambió la lectura','De unos 35,3 a 31,3 mL/min. Cambió el corazón sin modificar directamente el injerto.', 'La lectura del sensor también bajó. Recordá ese resultado. Vamos a cambiar una segunda variable.'),
(2,'Otra variable del circuito','La reducción de contractilidad se mantiene. Solo se modifica la resistencia de la circulación sistémica.', 'Imaginá que los vasos del cuerpo ofrecen más resistencia al paso de la sangre. ¿Qué pasará con la presión arterial y con el gasto?'),
(2,'Aumenta la resistencia sistémica','El factor de resistencia pasa de 1,00 a 1,18. Se comparan estados calculados, sin simular un tratamiento.', 'En el modelo aumentamos esa resistencia un dieciocho por ciento. Dejamos al ventrículo con la misma dificultad para contraerse.'),
(6,'Más presión, menos volumen','La presión arterial media sube desde unos 83 a 92 mmHg. El volumen expulsado baja de 60 a 57 mL por latido.', 'Mirá las dos filas. Subió la presión arterial media, pero al ventrículo le cuesta más expulsar sangre. En cada latido sale un poco menos.'),
(5,'La lectura se acerca al inicio','La diferencia frente al valor original es de unos 0,13 mL/min en el puente. Los valores se muestran redondeados.', 'Miremos ahora la sonda del puente. Vuelve a indicar unos treinta y cinco mililitros por minuto. Casi lo mismo que al empezar.'),
(5,'Una lectura, dos estados','El sensor registra caudal local. La presión y la compresión durante el latido también intervienen en ese caudal.', 'La lectura se parece a la inicial porque cambiaron las condiciones que impulsan la sangre por esa rama. El ventrículo sigue contrayéndose peor.'),
(2,'El bombeo sigue por debajo','Gasto cardíaco inicial ≈ 5,15 L/min. Con ambos cambios ≈ 4,28 L/min. Compará también el aporte de oxígeno.', 'Si volvemos a ver el conjunto, el gasto es de cuatro coma veintiocho litros por minuto. Seguimos por debajo de la referencia.'),
(2,'Lo que quedó fuera del sensor','La entrega del modelo cae de unos 1.016 a 845 mL de oxígeno por minuto. Son resultados simulados.', 'El cuerpo recibe menos oxígeno por minuto. Una lectura muy parecida en el injerto puede acompañar dos situaciones generales distintas.'),
(4,'Seguir más de una salida','El gradiente aproximado vuelve a acercarse a la referencia. El aporte de oxígeno del cuerpo se mantiene reducido.', 'La diferencia de presión en el riñón también se acercó a la de partida. Cada indicador responde a una pregunta diferente.'),
# 30
(2,'Rebobinamos los dos cambios','Se recuperan la contractilidad y la resistencia iniciales. Se restaura el mismo instante del latido.', 'Rebobinemos. Recuperamos la capacidad de contracción y la resistencia que tenía el sistema al comienzo.'),
(1,'Ahora solo cambia el injerto','Tramo idealizado. Reducimos el radio local a la mitad sin tocar la contracción ni la resistencia sistémica.', 'Hagamos la prueba inversa. En el corte del injerto, reducimos a la mitad el radio de un tramo corto.'),
(0,'La compensación es parcial','Aporte del puente ≈ 22,4 mL/min. Aporte de la vía nativa ≈ 21,0 mL/min. Total regional ≈ 43,5 mL/min.', 'En la unión llega menos por el puente y más por la arteria original. La segunda vía compensa una parte de la caída.'),
(2,'El límite del cálculo','El corazón alimenta el cálculo coronario. En esta versión el flujo coronario no modifica la fuerza del ventrículo.', 'El gasto del corazón se mantiene igual. Esto tiene una explicación importante. Programamos la conexión en un solo sentido.'),
(2,'Qué falta para cerrar el circuito','Para representar una respuesta del músculo haría falta otro modelo de perfusión, demanda de oxígeno y contracción.', 'En un corazón real, el riego del músculo puede influir en su capacidad para contraerse. Esa respuesta todavía queda fuera de este cálculo.'),
(5,'Volvemos al mismo latido','Se restablece el radio del tramo. El color ámbar compara ahora con el ensayo que acabamos de dejar.', 'Restauramos el radio y volvemos al latido de referencia. Mirá cómo la lectura del injerto vuelve con él.'),
(2,'Probalo en el mismo modelo','En Conexiones, elegí Vincular al latido. Podés guardar el estado, cambiar un mando y rebobinar con R.', 'Ahora te toca a vos. Guardá la referencia, cambiá una sola variable y anticipá qué dato subirá y cuál bajará. Después, comprobalo en el mapa.'),
]
assert len(datos)==37
n=dict(id='vinculo',titulo='Una lectura, dos estados del corazón',frases=[r[3]for r in datos],focos=[r[0]for r in datos])
fichas=[[r[1],r[2]]for r in datos]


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
        volcar(b/'activos/by_vinculo.pcm',pcm.tobytes())
        volcar(b/'pistas/vinculo.s16le',y.tobytes())
    doc=dict(**n,inicio=inicio,duracion=muestra/24,frames=muestra,provisional=not all(hashes),fichas=fichas,huellas=hashes,voz=suma(y.tobytes()),aplicacion=suma(pcm.tobytes()))
    volcar(b/'activos/operacion/vinculo.json',json.dumps(doc,ensure_ascii=False,indent=1).encode('utf8'))
    print('Taller',len(inicio),'frases',muestra,'cuadros',hashes.count(None),'provisionales')
def imagenes(nombre,modo='voz'):
    from datos import volcar
    from pathlib import Path
    import shutil
    w=b.parent;d=w/nombre;d.mkdir(exist_ok=True)
    assert d.resolve().parent==w and not list(d.glob('*.mp4'))
    doc=json.loads((b/'activos/operacion/vinculo.json').read_text('utf8'))
    cine=modo!='app';video=modo=='video'
    if video:assert not doc['provisional']
    g=doc['duracion']
    pos=[0.] if video else [((a+z)*.5)/g for a,z in zip(doc['inicio'],doc['inicio'][1:]+[g])]
    entradas=[]
    for k,t in enumerate(pos):entradas.append(dict(id='by_vinculo',f=t,nombre='vinculo'if video else 'f_000_%02d'%k,video=video,cine=cine,fin=g if video else 0.))
    volcar(w/(nombre+'.json'),json.dumps(dict(carpeta=d.as_posix(),fps=24,ffmpeg=shutil.which('ffmpeg'),planos=entradas),ensure_ascii=False,indent=1).encode('utf8'))
    print(nombre,modo,len(entradas),'tomas')
if __name__=='__main__':
    cmd=sys.argv[1]
    if cmd=='voz':emitir()
    elif cmd=='borrador':empaquetar(True)
    elif cmd=='empacar':empaquetar()
    else:imagenes(cmd,sys.argv[2])