"""Transformación del control pulmonar de Salditt y colaboradores, Zenodo 3892637.
Uso docente. El nivel de la superficie está elegido para mostrar la sensibilidad
a la segmentación y no confiere significado histopatológico a cada vóxel."""
from bloque import *
import struct, json, time
from scipy import ndimage as ndi
from skimage import measure
import fast_simplification as fs

def preparar(destino,centros=64):
    # El origen de cada lectura es el principio del primer fichero RAW del TAR, b=512.
    # Reagrupamiento 4^3 para superficie, un plano central de cada grupo 4 para el visor.
    gris=[];x=[];sha=hashlib.sha256()
    for n in range(centros):
        f=s/f'z{z0+4*n}.raw'
        raw=f.read_bytes()
        sha.update(raw)
        a=np.frombuffer(raw,dtype='<f4').reshape(4,900,900)[:,44:876,24:856]
        assert a.shape==(4,832,832)
        b=-1000.*a
        x.append(b.reshape(4,208,4,208,4).mean((0,2,4)))
        # Par de planos centrales promediados, contraste definido y documentado.
        a=b[1:3].reshape(2,416,2,416,2).mean((0,2,4))
        gris.append(np.clip(np.rint((a-2.19)*212.),0,255).astype('u1'))
    g=np.array(gris)
    v=np.array(x,dtype='<f4')
    # Suavizado en la cuadrícula de 2,6 micrómetros.
    campo=ndi.gaussian_filter(v,.71,mode='nearest')
    nivel=2.704
    def segmentar(t):
        mascara=campo>=t
        k,n=ndi.label(mascara)
        size=np.bincount(k.ravel())
        grandes=(size>=64);grandes[0]=False
        return ndi.binary_fill_holes(grandes[k],structure=ndi.generate_binary_structure(3,1))
    m=segmentar(nivel)
    sensibilidad=[dict(nivel=t,fraccion=round(float(segmentar(t).mean()),7)) for t in [nivel-.020,nivel,nivel+.020]]
    print('Análisis',v.shape,sensibilidad,flush=True)
    suavizada=ndi.gaussian_filter(m.astype(np.float32),.83,mode='nearest')
    # El corte del volumen no pertenece al objeto anatómico, se deja la superficie
    # abierta en la frontera de la caja para no inventar una cubierta de tejido.
    a,b,nrm,valor=measure.marching_cubes(suavizada,.50,allow_degenerate=False)
    n0=len(b)
    if n0>64800:
        a,b=fs.simplify(a.astype(np.float64),b.astype(np.int32),target_count=64800,agg=5)
    # Z, fila, columna -> X a la derecha, Y hacia la cámara y Z hacia arriba.
    p=(a[:,[2,0,1]]-[103.5,(centros-1)/2.,103.5])*[2.6,2.6,-2.6]
    # El gradiente de la señal suavizada determina el sentido exterior.
    grad=np.stack([ndi.map_coordinates(der,a.T,order=1,mode='nearest') for der in np.gradient(suavizada)],axis=1)
    normal=grad[:,[2,0,1]]*[-1.,-1.,1.]
    triangles=p[b];fn=np.cross(triangles[:,1]-triangles[:,0],triangles[:,2]-triangles[:,0])
    sentido=(fn*normal[b].mean(1)).sum(1)
    if float(np.median(sentido))<0:b=b[:,[0,2,1]].copy();fn=-fn
    an=np.zeros_like(p)
    for i in range(3):np.add.at(an,b[:,i],fn)
    long=np.linalg.norm(an,axis=1);an/=np.maximum(long,1e-8)[:,None]
    assert np.isfinite(p).all() and np.isfinite(an).all() and b.min()>=0 and b.max()<len(p)
    # Tono sutil de la malla, no una medida biológica.
    trazas=ndi.map_coordinates(ndi.gaussian_filter(suavizada,1.9),a.T,order=1,mode='nearest')
    tono=np.clip((trazas-.16)*1.9,0.,1.)
    packed=np.concatenate([p,an,tono[:,None]],axis=1).astype('<f4')
    mask=(suavizada>=.50).astype('u1')
    w=struct.pack('<4s5i3f',b'ACN1',len(p),len(b),208,416,centros,2.6,.65,nivel)
    blob=w+packed.tobytes()+b.astype('<i4').tobytes()+g.tobytes()+mask.tobytes()
    destino.mkdir(exist_ok=True,parents=True)
    q=destino/'microtomografia.astra'
    q.write_bytes(blob)
    audit=dict(titulo='Reconstrucción ilustrativa de parénquima pulmonar humano de control',
        origen='Salditt, Frohn y colaboradores (2020), Zenodo, CC BY 4.0',
        derechos='https://creativecommons.org/licenses/by/4.0/',fuente='https://zenodo.org/records/3892637',
        estudio='https://elifesciences.org/articles/60408',objeto='CTR_healthyLung.tar / CTR2_biopsy_type=single_size=1824x1791x1102.raw',
        resolucion_fuente=[1824,1791,1102],intervalos_cero_inclusivo_exclusivo_XYZ=[[564,1396],[344,1176],[430,430+4*centros]],
        unidad='µm',paso_fuente=.65,paso_superficie=2.6,extension=[540.8,540.8,2.6*centros],
        matriz=list(m.shape[::-1]),tamanos_de_senal=list(g.shape[::-1]),
        ventana_de_visualizacion='S = -1000 por la señal RAW. Gris = saturar(redondear((S - 2,19) por 212), 0, 255).',
        metodo='Promedio local de 4 x 4 x 4 vóxeles. Gauss sigma 0,71, umbral de 2,704 en S, componentes >= 64 sitios, relleno de huecos internos. Gauss sigma 0,83 e isosuperficie 0,5. Decimación por error cuadrático. Modelo abierto en los bordes del recorte.',
        cortes='Para la visualización se promedian los dos planos centrales de cada grupo de cuatro en bloques de dos por dos. La máscara y la superficie proceden de la cuadrícula 3D.',
        sensibilidad_fraccion_retendida=sensibilidad,caras_originales=n0,caras_finales=len(b),vertices=len(p),
        bytes=len(blob),sha256_bloques_fuente_recortados=sha.hexdigest(),sha256_binario=hashlib.sha256(blob).hexdigest(),
        limites='Sección hidratada y fijada fuera del cuerpo. La malla depende del contraste y del umbral, no es una máscara histológica experta. El sombreado y la dirección de vista son ilustrativos. Sin medición de función, tamaño alveolar ni recuentos celulares.')
    (destino/'microtomografia.json').write_text(json.dumps(audit,indent=1,ensure_ascii=False),'utf8')
    print('Malla',n0,len(b),len(p),'bytes',len(blob),'destino',q,flush=True)
if __name__=='__main__':
    if '--ensayo' in sys.argv: preparar(d/'parcial',20)
    else:preparar(Path.home()/'Documents/Anatomy Astra/Content/Datos/Astra')

