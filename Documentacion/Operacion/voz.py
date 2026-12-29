"""Tomas por frase. Una revisión del texto crea otra toma sin borrar la anterior."""
from guion import *
import time,sys,hashlib,os,wave
sys.path.insert(0,str(b.parent/'AudicionAstra'))
escenas=b/'locucion'
escenas.mkdir(exist_ok=True)
def sonoro(s):
    for k,v in [('bypass','baipás'),('Halfwerk','Jalfwerk'),('Leviner','Leviner'),('Gong','Gong'),('ALDH2','a ele de hache dos'),('GMP','ge eme pe'),('GTP','ge te pe'),('PKG','pe ka ge'),('PI,','pe i,'),('GMPc','ge eme pe cíclico'),('ETE','e te e'),('Vyas','Vías')]:s=s.replace(k,v)
    return s
def pieza(n,i):
    frases=n['frases'];s=frases[i]
    composicion=[sonoro(s),.91,'em_santa',(.42 if i==0 else .11),(.93 if i==len(frases)-1 else 1.12 if s.endswith('?')else .62)]
    key=hashlib.sha256(json.dumps(composicion).encode('utf8')).hexdigest()[:14]
    return escenas/(n['id']+'-%02d-'%i+key+'.wav'),composicion
def generar(lista):
    from locucion import Motor,iniciar,sha256
    m=None
    for j in lista:
        n=nodos[j];total=0
        for i in range(len(n['frases'])):
            toma,(f,v,t,ini,fin)=pieza(n,i)
            if not toma.exists():
                while True:
                    try:
                        if m is None:m=Motor()
                        info=m.narrar(f,toma,voz=t,velocidad=v,inicio=ini,fin=fin,pausa=.56,pausa_pregunta=1.)
                        break
                    except MemoryError:time.sleep(5)
            else:info=json.loads(toma.with_suffix('.json').read_text('utf-8'))
            assert sha256(toma)==info['sha256_wav'] and info['voz']==t and info['sha256_texto']==hashlib.sha256(f.encode('utf8')).hexdigest()
            total+=info['muestras']
            if i%4==0:print(n['id'],i+1,len(n['frases']),round(info['duracion_s'],2),flush=True)
        print('Etapa',j,n['id'],round(total/24000.,2),flush=True)
if __name__=='__main__':
    a1=int(sys.argv[1])if len(sys.argv)>1 else 0
    a2=int(sys.argv[2])if len(sys.argv)>2 else len(nodos)
    generar(range(a1,a2))
