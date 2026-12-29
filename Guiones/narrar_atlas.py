"""Piper local del proyecto. Genera PCM mono canónico, tiempo de cada frase y subtítulos para el mismo reloj de Unreal."""
from pathlib import Path
import sys, json, hashlib, re, os, wave, time
import numpy as np, onnxruntime as ort
from piper_tts import PiperVoice, SynthesisConfig
from piper_tts.config import PiperConfig
base=Path(__file__).resolve().parents[1]
voz=Path(os.environ.get('ASTRA_VOZ',str(Path.home()/'Documents/Claude Hipersimulator/taller-cohete-video/voz-local/voz.onnx')))
raiz=base/'Content/Datos/Astra'
cache=base/'Saved/VozAtlas'
cache.mkdir(exist_ok=True,parents=True)
raiz.mkdir(exist_ok=True,parents=True)
h=ort.SessionOptions();h.intra_op_num_threads=2;h.inter_op_num_threads=1
# En este modelo es-419 la marca de palatalización de eSpeak se vocalizaba
# a veces como una consonante extra antes de una vocal, por ejemplo en «medía».
# La comprobación A/B permite conservar las demás frases y sus tiempos.
class VozAstra(PiperVoice):
    def fonemas_base(self,t):return super().phonemize(t)
    def phonemize(self,t):
        return [[p for p in frase if p!='\u02b2'] for frase in self.fonemas_base(t)]
modelo=VozAstra(config=PiperConfig.from_dict(json.loads(Path(str(voz)+'.json').read_text('utf8'))),
    session=ort.InferenceSession(str(voz), sess_options=h,providers=['CPUExecutionProvider']))
rate=modelo.config.sample_rate
assert rate==22050
opt=SynthesisConfig(length_scale=1.065,noise_scale=.48,noise_w_scale=.58,normalize_audio=True)
print('voz',modelo.config.espeak_voice,rate,flush=True)
def silencio(d):return np.zeros(round(d*rate),dtype=np.int16)
def limpiar(t):
    return any('\u02b2' in frase for frase in modelo.fonemas_base(t))
def huella(t,limpia):
    return hashlib.sha256((('v1.065b_' if limpia else 'v1.065a_')+t).encode('utf-8')).hexdigest()[:26]
def pronunciar(t):
    # Pronunciación solo en las nuevas lecciones. La representación escrita se conserva.
    mapa={'FDA':'efe de a','ARN':'a erre ene','ADN':'a de ene','DMD':'de eme de','CD20':'ce de veinte','VEGF':'ve e ge efe','1a':'uno a','Protocolo V':'protocolo ve','P2Y12':'pe dos y doce','AMP':'a eme pe','QRS':'cu erre ese','SGLT2':'ese ge ele te dos','ATP':'a te pe','NKCC2':'ene ka ce ce dos','AT1':'a te uno','E1':'e uno','T4':'te cuatro','T3':'te tres','V2':'ve dos','Q10':'cu diez','II':'dos','acuaporina 2':'acuaporina dos','CoA':'coenzima a','pH':'pe hache','TSH':'te ese hache'}
    for clave,dest in mapa.items():t=re.sub(r'\b'+re.escape(clave)+r'\b',dest,t)
    return t
def decir(t):
    key=huella(t,limpiar(t))
    save=cache/(key+'.raw')
    if not save.exists():
        partes=[]
        for chunk in modelo.synthesize(t,syn_config=opt):
            y=chunk.audio_float_array.copy()
            if not len(y):continue
            a=np.nonzero(abs(y)>.009)[0]
            if len(a)>0:y=y[max(0,a[0]-1250):a[-1]+2400]
            y-=np.mean(y)
            rms=np.mean(y*y)**.5
            y=.93*np.tanh(.143*y/max(.007,rms))
            fade=np.linspace(.0,1,min(330,len(y)//3))
            if len(fade):
                y[:len(fade)]*=fade;y[-len(fade):]*=fade[::-1]
            partes.extend([(32766*y).astype(np.int16),silencio(.285)])
        assert len(partes),t
        tmp=save.with_suffix('.part'+str(os.getpid()))
        np.concatenate(partes).tofile(tmp)
        tmp.replace(save)
    result=np.fromfile(save,dtype='<i2')
    if len(result)<max(.36,len(t)/30)*rate or len(result)>rate*max(4,len(t)/6):
        print('REVISAR',save.name,round(len(result)/rate,2), t,flush=True)
    return result
def capitulo(d):
    i=d['id'];items=d['frases'];tt=[silencio(1.25)];ts=[]
    for j,fr in enumerate(items):
        ts.append(round(sum(map(len,tt))/rate,5))
        tt.extend([decir(pronunciar(fr) if i.startswith(("fx_","taller_")) else fr),silencio(d.get('pausas',{}).get(str(j),.76 if fr.endswith('?') else .535))])
    tt.append(silencio(1.65))
    y=np.concatenate(tt)
    if 'audio' in d:
        for a in d['audio']:
            pos=round(rate*(ts[a['despues']+1] if a['despues']+1<len(ts) else len(y)/rate-1.5))
            ef=np.fromfile(base/'Guiones/atlas'/a['archivo'],dtype='<i2')
            y=np.concatenate([y[:pos],ef,silencio(.62),y[pos:]])
            for k in range(a['despues']+1,len(ts)):ts[k]+=len(ef)/rate+.62
    d['inicio']=ts;d['duracion']=round(len(y)/rate,5)
    d['hz']=rate
    fo=raiz/(i+'.pcm')
    temp=cache/(i+'.raw.'+str(os.getpid()));y.tofile(temp);temp.replace(fo)
    (cache/(i+'.json')).write_text(json.dumps(d,ensure_ascii=False,indent=1),'utf-8')
    print(i,len(items),f'{len(y)/rate:.1f}s',flush=True)
if __name__=='__main__':
    for k in sys.argv[1:]:
        if k=='test':
            y=decir('Imaginá que tomás aire. El diafragma desciende y el espacio dentro del tórax aumenta. Los pulmones se expanden.')
            with wave.open(str(cache/'prueba.wav'),'wb') as w:
                w.setparams((1,2,rate,0,'NONE','NONE'));w.writeframes(y.tobytes())
            continue
        f=base/'Guiones/atlas'/(k.split(':')[0]+'.json')
        for d in json.loads(f.read_text('utf-8-sig')):
            if ':' not in k or d['id'] in k.split(':')[1:]:capitulo(d)

