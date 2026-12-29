"""Anatomy Astra. Encuadres de cámara y planos de entrada del explorador.
Preserva todas las máscaras originales y todos sus recuentos de volumen.
Uso: python encuadre_tc.py [carpeta Datos/Astra/TC] [destino de la auditoría]"""
import sys,json,hashlib,csv
from pathlib import Path
import numpy as np
from scipy import ndimage as ndi
raiz=Path(__file__).resolve().parent
tc=Path(sys.argv[1]) if len(sys.argv)>1 else raiz.parent/'Content/Datos/Astra/TC'
dest=Path(sys.argv[2]) if len(sys.argv)>2 else raiz.parent/'Documentacion'
info=json.loads((tc/'volumen.json').read_text('utf8'))
casos={k['id']:k for k in info['casos']}
b=(tc/'mascaras.bin').read_bytes()
assert hashlib.sha256(b).hexdigest()==info['mascaras_sha256']
res={};evidencia=[]
for p in info['piezas']:
    a=p['mascara_inicio'];n=p['mascara_bytes']
    sz=p['mascara_dim'];org=np.array(p['mascara_origen'])
    m=np.unpackbits(np.frombuffer(b,dtype='u1',count=n,offset=a),bitorder='little',count=int(np.prod(sz))).reshape(sz).astype(bool)
    assert int(m.sum())==p['voxeles']
    # Utilizar un componente principal solo cuando tiene todos salvo menos del 0,1%.
    # En estructuras con ramas o varias porciones se conserva la envolvente completa.
    enmarcar=m
    if p['componentes_mc']>1:
        lab,nc=ndi.label(m,structure=np.ones((3,3,3)))
        cuentas=np.bincount(lab.ravel());cuentas[0]=0
        if nc>1 and cuentas.max()>.999*p['voxeles']:
            enmarcar=(lab==cuentas.argmax())
    x=np.nonzero(enmarcar)
    lo=np.array([v.min() for v in x])+org
    hi=np.array([v.max() for v in x])+org
    caso=casos[p['caso']];esp=caso['espaciado_mm']
    centro=((lo+hi)-(np.array(caso['dim'])-1))*.5*esp*[-1,1,1]
    tam=(hi-lo+1)*esp
    old=np.array(p['corte'])-org
    nuevo=old.copy();veces=[]
    for i in range(3):
        areas=np.bincount(x[i],minlength=sz[i]); previo=int(areas[old[i]])
        if previo<.18*areas.max():
            # Maximiza la presencia de la pieza, sin saltar innecesariamente a un extremo.
            mejor=ndi.gaussian_filter1d(areas.astype(float),.8,mode='nearest')
            prior=.24*np.abs(np.arange(len(areas))-old[i])/len(areas)
            nuevo[i]=((mejor/mejor.max())-prior).argmax()
        v=int(areas[nuevo[i]])
        assert v>0
        veces+=[previo,v]
    nuevo=(nuevo+org).tolist()
    if nuevo!=p['corte'] or not np.allclose(tam,p['tam']) or not np.allclose(centro,p['centro']):
        res[p['id']]=dict(centro=centro.tolist(),tam=tam.tolist(),corte=nuevo)
        print(p['id'],int(p['voxeles']-enmarcar.sum()),p['corte'],nuevo,*veces)
    evidencia.append([p['id'],p['organo'],p['caso'],int(m.sum()),int(enmarcar.sum()),str(p['corte']),str(nuevo),*veces,str(centro.tolist()),str(tam.tolist())])
(tc/'encuadres.json').write_text(json.dumps(res,indent=1,ensure_ascii=False),'utf8')
with (dest/'Planos de entrada TC.csv').open('w',newline='',encoding='utf-8-sig') as f:
    w=csv.writer(f)
    w.writerow(['ID','Estructura','TC','Vóxeles originales','Usados solo para encuadre','Planos iniciales de origen XYZ','Planos de apertura XYZ','Sección sagital antes','Sagital después','Coronal antes','Coronal después','Axial antes','Axial después','Centro de encuadre en mm','Dimensiones de encuadre en mm'])
    w.writerows(evidencia)
print(len(info['piezas'])*3,'planos con señal',len(res),'piezas con encuadre o plano inicial ajustado')

