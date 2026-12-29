"""Recupera una subregión 3D sin transferir el TAR completo. No se usan muestras de enfermedad."""
from datos import *
import numpy as np
W,H=1824,1791
z0,z1=430,686
x0,x1=540,1440
y0,y1=300,1200
size=W*H*4
s=d/'pulmon-control'
s.mkdir(exist_ok=True)
if __name__=='__main__':
    for z in range(z0,z1,4):
        b=512+z*size
        f=s/f'z{z}.raw'
        if f.exists() and f.stat().st_size==(x1-x0)*(y1-y0)*4*4:continue
        tic=time.time()
        a=control.range(b,b+4*size)
        u=np.frombuffer(a,dtype='<f4').reshape(4,H,W)
        tile=u[:,y0:y1,x0:x1]
        assert np.isfinite(tile).all()
        tile.tofile(f)
        print(z,time.time()-tic,hashlib.sha256(a).hexdigest(),flush=True)

