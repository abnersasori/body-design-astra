"""Lee solo los intervalos necesarios de los datos públicos de pulmón control."""
from pathlib import Path
import zipfile,io,tarfile,urllib.request,time,sys,json,hashlib
d=Path(__file__).resolve().parent
(d/'cache').mkdir(exist_ok=True)
class Remoto(io.RawIOBase):
    def __init__(self,key,fname,total):
        self.key,self.n,self.p=key,total,0
        self.url=f'https://zenodo.org/records/{key}/files/{fname}'
    def range(self,a,b):
        path=d/'cache'/f'{self.key}.{a}-{b}'
        if path.exists() and path.stat().st_size==b-a:return path.read_bytes()
        for t in range(4):
            try:
                q=urllib.request.Request(self.url,headers={'Range':f'bytes={a}-{b-1}','User-Agent':'AnatomyAstra/1.0 anatomy education'})
                with urllib.request.urlopen(q,timeout=120) as r:
                    assert r.status==206 and r.headers['Content-Range']==f'bytes {a}-{b-1}/{self.n}',(r.status,r.headers['Content-Range'])
                    m=r.read()
                    assert len(m)==b-a
                    path.write_bytes(m);return m
            except Exception as e:
                print('retry',str(e),flush=True)
                time.sleep(4+2*t)
        raise OSError('No disponible')
    def seekable(self):return True
    def tell(self):return self.p
    def seek(self,a,m=0):
        self.p=a+(self.n if m==2 else self.p if m==1 else 0);return self.p
    def read(self,n=-1):
        a=self.p;b=min(self.n,a+n if n>=0 else self.n);self.p=b
        return self.range(a,b) if b>a else b''
control=Remoto(3892637,'CTR_healthyLung.tar',48959989760)
red=Remoto(6243766,'analysis-of-the-alveolar-shape-in-3d-master.zip',290535251)
if __name__=='__main__':
    if 'indice' in sys.argv:
        n=0; reg=[]
        while n<control.n:
            header=control.range(n,n+512)
            if not header.strip(b'\x00'):break
            m=tarfile.TarInfo.frombuf(header,'utf8','replace')
            print(m.name,m.size,n+512,flush=True)
            reg.append((m.name,m.size,n+512))
            n+=512+((m.size+511)//512)*512
        (d/'volumenes.json').write_text(json.dumps(reg,indent=1),'utf8')
    if 'zip' in sys.argv:
        z=zipfile.ZipFile(red)
        info=[(f.filename,f.file_size,f.compress_size) for f in z.infolist()]
        (d/'red.json').write_text(json.dumps(info,indent=1),'utf8')
        print(len(info),info[:4],sorted(info,key=lambda e:-e[2])[:6],flush=True)
        for a,b,c in info:
            if a.lower().endswith('readme.md') and b<80000:
                (d/'leeme.txt').write_bytes(z.read(a));break

