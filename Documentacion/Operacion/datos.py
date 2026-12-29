"""Prepara audio a dos frecuencias con un único reloj por frase. El borrador se usa solo en pruebas."""
from voz import nodos,pieza,b,pelicula
import wave,numpy as np,json,hashlib,sys
from scipy.signal import resample_poly

def suma(buf):
    return hashlib.sha256(buf).hexdigest()

def volcar(f,bs):
    f.parent.mkdir(exist_ok=True,parents=True)
    if not f.exists() or suma(f.read_bytes())!=suma(bs):f.write_bytes(bs)

def leer(n,i,prueba):
    toma,(texto,vel,voz,ini,fin)=pieza(n,i)
    ficha=toma.with_suffix('.json')
    if prueba and (not toma.exists() or not ficha.exists()):return np.zeros(7*24000,dtype=np.int16),None
    meta=json.loads(ficha.read_text('utf8'))
    assert meta['sha256_wav']==suma(toma.read_bytes()) and meta['sha256_texto']==suma(texto.encode('utf8')) and meta['voz']==voz
    with wave.open(str(toma),'rb') as wav:
        assert wav.getnchannels()==1 and wav.getsampwidth()==2 and wav.getframerate()==24000
        buf=np.frombuffer(wav.readframes(wav.getnframes()),'<i2')
        assert len(buf)==meta['muestras'] and len(buf)>.7*24000
    return buf,meta['sha256_wav']

def empaquetar(prueba=False):
    lista=[]
    piezas=json.loads((b.parent/'A2/Astra/Content/Datos/Astra/inventario.json').read_text('utf-8-sig'))['piezas']
    assert len(piezas)==2248 and all(t['id']==k for k,t in enumerate(piezas))
    voces=[]
    espera=[]
    assert len(nodos)==len(set(pelicula))==len(pelicula) and set(pelicula)=={r['id']for r in nodos}
    for r in nodos:
        k=r['id'];audio=[];tiempos=[];pos=0;huellas=[]
        for i,f in enumerate(r['frases']):
            z,h=leer(r,i,prueba)
            if h is None:espera.append((k,i))
            huellas.append(h)
            tiempos.append(pos/24000)
            audio.append(z);pos+=len(z)
        frames=(pos+999)//1000
        original=np.pad(np.concatenate(audio),(0,frames*1000-pos))
        a=resample_poly(original.astype('float32'),147,160,window=('kaiser',8.6))
        v=np.clip(np.rint(a),-32768,32767).astype('<i2')
        assert abs(len(v)/22050-frames/24)<1/22050
        assert r['orden']==len(lista)
        if all(huellas):
            volcar(b/'activos'/('by_'+k+'.pcm'),v.tobytes())
            volcar(b/'pistas'/(k+'.s16le'),original.astype('<i2').tobytes())
        voces.append(dict(id=k,sha256=huellas,muestras=pos,frames=frames,sha256_pcm=suma(v.tobytes()),sha256_original=suma(original.tobytes())))
        nombres=[piezas[int(i)]['titulo']for i in r['ancla'].split()]
        lista.append(dict(**r,nombres_piezas=nombres,inicio=tiempos,duracion=frames/24))
    if not prueba:assert not espera
    info=dict(version=1,provisional=bool(espera),nodos=lista,orden_pelicula=pelicula)
    volcar(b/'activos/operacion/recorrido.json',json.dumps(info,ensure_ascii=False,indent=1).encode('utf-8'))
    volcar(b/'duraciones.json',json.dumps(voces,indent=1).encode('utf8'))
    print('Recorrido',len(lista),'nodos,',sum(len(r['inicio'])for r in lista),'frases,',len(espera),'sin emitir,',sum(x['frames']for x in voces),'fotogramas')
if __name__=='__main__':empaquetar('--prueba' in sys.argv)

