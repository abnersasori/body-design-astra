"""Comprobaciones concretas del alcance anatómico. Solo se leen los binarios originales."""
from inventario import leer,firma,lado
from cotejo import PARES_LADO,CORONARIAS,HEPATICOS
import numpy as np

def comprobar(p,manifiesto,volumen):
    almacen=p/'Content/Datos/Astra/TC'
    for file,h in manifiesto['archivos'].items():assert firma(p/file)==h,file
    assert firma(almacen/'mascaras.bin')==volumen['mascaras_sha256']
    assert firma(almacen/'volumen.bin')==volumen['malla_sha256']
    assert volumen['formato_mascaras']=='xyz_C_lsb0_v1'
    tc={v['id']:v for v in volumen['piezas']}
    assert [v['indice'] for v in volumen['piezas']]==list(range(1,111))
    assert sum(v['parcial'] for v in tc.values())==13
    assert all(v['caso']==('s0187' if v['id']=='brain' else 's0667') for v in tc.values())
    b=(almacen/'mascaras.bin').read_bytes()
    def leer_mascara(n):
        v=tc[n]
        xyz=v['mascara_dim']
        matriz=np.unpackbits(np.frombuffer(b,dtype=np.uint8,offset=v['mascara_inicio'],count=v['mascara_bytes']),
                             count=int(np.prod(xyz)),bitorder='little').reshape(xyz)
        assert matriz.sum()==v['voxeles']
        return matriz,np.asarray(v['mascara_origen'])
    a,o=leer_mascara('scapula_right')
    wx=a.sum(axis=(1,2))
    x=np.flatnonzero(wx)
    bloques=[(int(g[0]+o[0]),int(g[-1]+o[0]),int(wx[g].sum())) for g in np.split(x,np.where(np.diff(x)>1)[0]+1)]
    assert bloques==[(85,85,1),(200,288,42471)]
    assert list(o+np.array([0,*np.argwhere(a[0])[0]]))==[85,92,398]
    s,t=leer_mascara('sacrum')
    for otro,esperado in [('vertebrae_L5',144),('vertebrae_S1',0)]:
        k,u=leer_mascara(otro)
        inicio=np.maximum(u,t)
        fin=np.minimum(t+s.shape,u+k.shape)
        def cortar(z,o):return z[tuple(slice(a,b) for a,b in zip(inicio-o,fin-o))]
        assert int((cortar(s,t)&cortar(k,u)).sum())==esperado
    # La máscara de tráquea incorpora un ensanchamiento cerca de la bifurcación.
    a,o=leer_mascara('trachea')
    def ancho(z):return (np.ptp(np.where(a[:,:,z-o[2]])[0])+1)*1.5
    assert ancho(358)>50. and ancho(388)<25.
    return tc

def revisar(a):
    j=a['id']
    notas=[]
    def agregar(clase,txt):notas.append((clase,txt))
    if j in PARES_LADO:
        agregar('Lado del rótulo','Comparar con la pieza '+str(PARES_LADO[j])+'. El centro y la mediana en X favorecen el lado mostrado en Astra. El nombre de origen se mantiene en el detalle.')
    if j==1420:
        agregar('Región y lado','El centro está en el muslo izquierdo. Comparar con 1422 y con las venas de la pierna 1417 y 1427. La identidad del vaso sigue pendiente.')
    if j in [1416,1426]:
        agregar('Región','La geometría está en el pie, lejos de la mano. No se establece qué vena del dorso es.')
    if j in CORONARIAS:
        agregar('Lado de la rama','El origen inglés distingue la rama anterior derecha de la arteria coronaria izquierda. Corregido el rótulo de lectura, sin alterar la geometría.')
    if a['mismos_triangulos']:
        agregar('Geometría repetida','Mismos triángulos y coordenadas que la pieza '+', '.join(map(str,a['mismos_triangulos']))+'. No contar dos veces como superficie distinta.')
    if j in [1795,1796,1829,1874]:
        agregar('Clasificación de origen','Ventrículo cerebral con etiqueta adicional de circulatorio. No corresponde a la anatomía cardíaca.')
    if j in [465,474]:
        agregar('Clasificación de origen','La glándula lagrimal pertenece al aparato ocular. El inventario la marca también como ósea.')
    if j in [330,372,1819,1864,2228,2229]:
        agregar('Clasificación de origen','La etiqueta sentidos no basta para identificar la estructura. Revisar el nombre y su localización en el atlas.')
    if j in [135,385]:
        agregar('Rótulos cercanos','Las piezas 135 y 385 comparten caja y casi todos sus vértices, con dos rótulos distintos. Su firma triangular difiere.')
    if j in [1356,1643]:
        agregar('Extensión próxima','Las dos denominaciones del vaso portal 1356 y 1643 tienen cajas casi idénticas. No asumir dos venas distintas.')
    if j in [1930,2122]:
        agregar('Extensión próxima','El páncreas y su parénquima comparten casi toda la extensión. No sumar las piezas 1930 y 2122.')
    if j in [1410,1737,1391,1707]:
        agregar('Denominación por revisar','Verificar el drenaje de las venas epigástricas. Los rótulos superior y superficial corresponden a trayectos del atlas muy próximos.')
    if j in [1929,2148]:
        agregar('Extensión próxima','Dos nombres del árbol biliar caudado con trayectos casi coincidentes. No concluir que sean conductos independientes.')
    if j in HEPATICOS:
        agregar('Segmento hepático','Territorio digestivo almacenado con las venas. Verificar en cortes la numeración y las parejas 1494 / 1546 y 1357 / 1547 antes de medir.')
    if j==710:
        agregar('Escala de la caja TC','Un vóxel aislado en el lado opuesto amplía la caja de la escápula derecha a 306 mm de ancho. El bloque dominante abarca 133,5 mm.')
    if j in [496,719]:
        agregar('Límite entre etiquetas TC','En el caso s0667 hay 144 vóxeles compartidos entre L5 y el sacro. La etiqueta S1 es independiente.')
    if j==2247:
        agregar('Clasificación de origen','La piel carece de etiqueta de sistema en el inventario. La referencia se reconoce por su nombre y su archivo.')
    return notas
def sentido(a):
    if a['lado'] not in ('Izquierda','Derecha'):return 'Sin lado único en el rótulo'
    if a['id'] in PARES_LADO or a['id']==1420:return 'Discrepancia revisada'
    if a['id'] in CORONARIAS:return 'Distinguir rama de arteria de origen'
    if a['xmin']<=0.<=a['xmax']:return 'Cruza el plano medio'
    return 'Mismo semiespacio' if ((a['centro'][0]>0)==(a['lado']=='Izquierda')) else 'Otro semiespacio, el lado puede ser relativo al órgano'

