"""Interfaces del cálculo geométrico. El compilador genera una biblioteca local."""
from atlas import HERE, ctypes, os, np, sys
from pathlib import Path
import subprocess

LIB=HERE/('geometria.dll' if os.name=='nt' else 'geometria.so')
native=None

def build():
    flags=['-std=c++17','-O3','-ffp-contract=off','-fno-math-errno','-Wall','-Wextra',
           '-Wpedantic','-Werror','-shared']
    flags+=['-static'] if os.name=='nt' else ['-fPIC']
    tmp={**os.environ,'TEMP':str(HERE),'TMP':str(HERE),'TMPDIR':str(HERE)}
    cxx=os.environ.get('CXX','g++')
    print(subprocess.check_output([cxx,'--version'],text=True).splitlines()[0])
    subprocess.run([cxx,*flags,'geometria.cpp','-o',LIB.name],cwd=HERE,env=tmp,check=True)

def backend():
    global native
    if native is None:
        lib=ctypes.CDLL(str(LIB))
        I,D=ctypes.c_int,ctypes.c_double
        a=np.ctypeslib.ndpointer(dtype=np.float64,flags=('C_CONTIGUOUS','ALIGNED'))
        g=np.ctypeslib.ndpointer(dtype=np.uint8,flags=('C_CONTIGUOUS','ALIGNED'))
        lib.distances.argtypes=[I,a,I,a,a]
        lib.distances.restype=I
        lib.raster.argtypes=[I,a,I,I,I,D,D,g]
        lib.raster.restype=I
        native=lib
    return native

def triangulos(v,f):
    assert v.ndim==2 and f.ndim==2 and v.shape[1]==3 and f.shape[1]==3
    assert 0<len(f)<2000000 and f.min()>=0 and f.max()<len(v) and np.isfinite(v).all()
    return np.ascontiguousarray(v[f],dtype='f8')

def dist(pts,v,f):
    p=np.ascontiguousarray(pts,dtype='f8')
    assert p.ndim==2 and p.shape[1]==3 and np.isfinite(p).all() and 0<len(p)<10000000
    tri=triangulos(v,f)
    out=np.full(len(p),np.nan,dtype='f8')
    rc=backend().distances(len(f),tri,len(p),p,out)
    if rc:raise ArithmeticError(f'Fallo de BVH {rc}')
    assert np.isfinite(out).all() and np.all(out>=0.)
    return out

def render_grid(v,f,shape,axis=2,dx=1.754877666e-6,dy=2.324717957e-6):
    """La malla ha de quedar dentro de la caja, en coordenadas de índice.
    El centro del primer vóxel está en (0,0,0). Los rayos avanzan en sentido positivo.
    """
    assert axis in (0,1,2)
    perm=[(axis+1)%3,(axis+2)%3,axis]
    sz=np.asarray(shape,dtype='i8')
    assert len(sz)==3 and sz.min()>1 and sz.prod()<50000000
    assert (v.min(axis=0)>0).all() and (v.max(axis=0)<sz-1).all()
    tri=triangulos(v[:,perm],f)
    g=np.empty(sz[perm],dtype='u1')
    rc=backend().raster(len(f),tri,*g.shape,dx,dy,g)
    if rc:raise ArithmeticError(f'Fallo de rayos {rc}')
    return g.transpose(np.argsort(perm))

if __name__=='__main__':
    build()
    backend()
    print('Biblioteca verificada.')
