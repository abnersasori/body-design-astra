"""Muestreo por área y distancias a triángulos en milímetros."""
from atlas import geometry, np
from motor import dist
from scipy.stats import qmc
from skimage.measure import marching_cubes
from atlas import STEP

def iso_mask(x,t,dim):
    v,f,_,_=marching_cubes(np.pad(x,1).astype('f4'),t['isovalor_mc'],
                            allow_degenerate=False,method='lewiner')
    v=(v+np.array(t['mascara_origen'])-1.-(dim-1)*.5)*STEP
    assert len(f)==t['nt_mc']
    g=geometry(v,f)
    assert abs(abs(g['signed_ml'])-t['ml_original_mc'])<.00051
    if g['signed_ml']<0:
        f=f[:,::-1]
    return np.ascontiguousarray(v),np.ascontiguousarray(f,dtype='i4')

def area_sample(v,f,m,seed):
    """Selección de cara proporcional al área y baricéntricas uniformes dentro de cada cara."""
    w=geometry(v,f)['weights'].cumsum()
    pts=[]
    for k in (0,1):
        rng=np.random.default_rng(seed+k)
        s=qmc.Sobol(d=3,scramble=True,bits=30,rng=rng).random_base2(m)
        ix=np.searchsorted(w,s[:,0]*w[-1],side='right')
        assert ix.min()>=0 and ix.max()<len(f)
        rt=np.sqrt(s[:,1])
        bary=np.column_stack([1.-rt,rt*(1.-s[:,2]),rt*s[:,2]])
        pts.append(np.einsum('ij,ijk->ik',bary,v[f[ix]]))
    return np.vstack(pts)

def metric(d):
    return float(np.mean(d)),float(np.quantile(d,.95,method='linear'))

def spread(d):
    a,b=np.split(d,2)
    ma,pa=metric(a)
    mb,pb=metric(b)
    return abs(ma-mb),abs(pa-pb)

def summarize(x,y):
    assert len(x)==len(y)
    mx,px=metric(x)
    my,py=metric(y)
    dx,qx=spread(x)
    dy,qy=spread(y)
    return dict(n_por_sentido=len(x),
                media_ab_mm=round(mx,6),media_ba_mm=round(my,6),
                p95_ab_mm=round(px,6),p95_ba_mm=round(py,6),
                media_mm=round((mx+my)*.5,6),p95_mm=round(max(px,py),6),
                dif_replicas_media_mm=round(max(dx,dy),6),
                dif_replicas_p95_mm=round(max(qx,qy),6))

class Pair:
    def __init__(self,a,b,m,seed):
        self.va,self.fa=a
        self.vb,self.fb=b
        self.ga,self.gb=geometry(*a),geometry(*b)
        self.pa=area_sample(*a,m,seed)
        self.pb=area_sample(*b,m,seed+2)
        self.seed=seed

    def measure(self,scale=1.,offset=None,profile=False):
        """Se opera sobre A. B permanece en su posición original."""
        if offset is None:
            offset=self.gb['center']-self.ga['center']*scale
        offset=np.asarray(offset)
        x=dist(self.pa*scale+offset,self.vb,self.fb)
        y=dist(self.pb,self.va*scale+offset,self.fa)
        out=dict(semilla=self.seed,factor=round(float(scale),11),
                 **{f't{l}_mm':round(float(v),8) for l,v in zip('xyz',offset)},
                 **summarize(x,y))
        if not profile:
            return out
        # Las seis direcciones se definen en relación al centro de superficie.
        # Cada muestra pertenece solo a una región. No son regiones clínicas.
        data=[]
        for src,p,g,d in [('atlas',self.pa,self.ga,x),('tc',self.pb,self.gb,y)]:
            u=p-g['center']
            k=np.argmax(abs(u),axis=1)
            for j,labs in enumerate([('derecha','izquierda'),('posterior','anterior'),('inferior','superior')]):
                for sign,name in enumerate(labs):
                    z=d[(k==j)&((u[:,j]>=0.)==bool(sign))]
                    mu,p95=metric(z) if len(z) else (0.,0.)
                    data.append(dict(desde=src,sector=name,muestras=len(z),
                                     fraccion_area=round(len(z)/len(d),7),
                                     media_mm=round(mu,5) if len(z) else '',
                                     p95_mm=round(p95,5) if len(z) else ''))
        return out,data
