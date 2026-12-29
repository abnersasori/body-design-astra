"""Una ficha y dos frecuencias por lección, con identidad por frase y recuperación exacta."""
import sys,os,json,voz,re
from voz import b
for k in ['OPENBLAS_NUM_THREADS','MKL_NUM_THREADS','OMP_NUM_THREADS']:os.environ[k]='1'
class Clase:
    def __init__(self,clave,titulo,secuencia):
        assert re.fullmatch('[a-z0-9_]+',clave) and titulo and secuencia
        assert all(len(i)==4 and i[0]>=0 and i[1] and i[2] and i[3] for i in secuencia)
        self.k=clave
        self.n=dict(id=clave,titulo=titulo,frases=[i[3]for i in secuencia],focos=[i[0] for i in secuencia])
        self.fichas=[list(i[1:3])for i in secuencia]
        self.p=b/'activos/operacion'/(clave+'.json')
    def emitir(self):
        voz.nodos.append(self.n)
        try:voz.generar([len(voz.nodos)-1])
        finally:voz.nodos.pop()
    def preparar(self,borrador=False):
        from datos import np,volcar,suma,leer,resample_poly
        m=0;ondas=[];hashes=[];inicio=[]
        for i in range(len(self.fichas)):
            a,k=leer(self.n,i,borrador);ondas.append(a);hashes.append(k);inicio.append(m/24000);m+=len(a)
        frames=(m+999)//1000
        y=np.pad(np.concatenate(ondas),(0,frames*1000-m)).astype('<i2')
        pcm=np.clip(np.rint(resample_poly(y.astype('float32'),147,160,window=('kaiser',8.6))),-32768,32767).astype('<i2')
        if all(hashes):
            volcar(b/'activos'/('by_'+self.k+'.pcm'),pcm.tobytes())
            volcar(b/'pistas'/(self.k+'.s16le'),y.tobytes())
        elif self.p.exists() and not self.leer()['provisional']:
            raise RuntimeError('Se conserva la última versión con voz completa')
        doc=dict(**self.n,inicio=inicio,duracion=frames/24,frames=frames,provisional=not all(hashes),fichas=self.fichas,huellas=hashes,voz=suma(y.tobytes()),aplicacion=suma(pcm.tobytes()))
        volcar(self.p,json.dumps(doc,ensure_ascii=False,indent=1).encode('utf8'))
        print(self.k,len(inicio),'frases',frames,'cuadros',hashes.count(None),'provisionales')
    def leer(self):return json.loads(self.p.read_text('utf8'))
    def planos(self,tag,modo):
        import shutil
        from datos import volcar
        assert modo in ['video','app','voz']
        w=b.parent;d=w/tag;assert d.resolve().parent==w
        d.mkdir(exist_ok=True)
        assert not list(d.glob('*.mp4'))
        n=self.leer()
        assert all(n[i]==self.n[i]for i in self.n)and n['fichas']==self.fichas
        cine=modo!='app';video=modo=='video'
        if video:assert not n['provisional']
        g=n['duracion']
        lista=[0.]if video else [.5*(t+f)/g for t,f in zip(n['inicio'],n['inicio'][1:]+[g])]
        items=[]
        for j,t in enumerate(lista):
            items.append(dict(id='by_'+self.k,f=t,nombre=self.k if video else 'f_000_%02d'%j,video=video,cine=cine,fin=g if video else 0.))
        volcar(w/(tag+'.json'),json.dumps(dict(carpeta=d.as_posix(),fps=24,ffmpeg=shutil.which('ffmpeg'),planos=items),ensure_ascii=False,indent=1).encode('utf8'))
        print(tag,modo,len(items),'tomas')
    def correr(self):
        cmd=sys.argv[1]
        if cmd in ('voz','completa'):
            self.emitir()
            if cmd=='completa':self.preparar()
        elif cmd=='borrador':self.preparar(True)
        elif cmd=='empacar':self.preparar()
        else:self.planos(cmd,sys.argv[2])

