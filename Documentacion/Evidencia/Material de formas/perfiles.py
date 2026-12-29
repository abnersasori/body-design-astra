"""Secciones axiales calculadas en las mallas, a tamaño original."""
from pathlib import Path
import argparse
from atlas import HERE, ROOT, TCDIR, MAIN, np, dataset, atlas_meshes, ct_mesh, geometry, save_csv

class Sections:
    def __init__(self,v,f):
        geom=geometry(v,f)
        self.center=geom['center']
        self.ml=geom['signed_ml']
        self.v=v-self.center
        self.f=f
        t=self.v[f]
        normal=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0])
        self.tangent=np.column_stack([-normal[:,1],normal[:,0]])
        self.low=t[:,:,2].min(1)
        self.high=t[:,:,2].max(1)
        assert self.ml>0.

    def cut(self,z,contour=False):
        # Si el plano coincidiera con un vértice se elegiría el límite superior.
        # Registrar el desplazamiento para que no pase inadvertido.
        dz=1.e-7 if np.min(abs(self.v[:,2]-z))<1.e-9 else 0.
        z=z+dz
        ix=np.flatnonzero((self.low<z)&(self.high>z))
        if not len(ix):return 0.,[],dz
        faces=self.f[ix]
        before=self.v[faces,2]<z
        rows,k=np.where(before!=before[:,[1,2,0]])
        assert np.array_equal(rows,np.repeat(np.arange(len(ix)),2))
        a=faces[rows,k]
        b=faces[rows,(k+1)%3]
        lo=np.minimum(a,b)
        hi=np.maximum(a,b)
        u,w=self.v[lo],self.v[hi]
        frac=(z-u[:,2])/(w[:,2]-u[:,2])
        assert np.all(frac>=0.) and np.all(frac<=1.)
        ends=(u[:,:2]+frac[:,None]*(w[:,:2]-u[:,:2])).reshape(-1,2,2)
        rev=np.einsum('ij,ij->i',ends[:,1]-ends[:,0],self.tangent[ix])<0
        ends[rev]=ends[rev,::-1]
        signed=.5*float((ends[:,0,0]*ends[:,1,1]-ends[:,0,1]*ends[:,1,0]).sum())
        assert signed>=-1.e-8
        assert abs((ends[:,1]-ends[:,0]).sum(0)).max()<1.e-7
        if not contour:return max(signed,0.),[],dz
        # Cada nodo es el cruce con una arista de la malla, sin redondear su posición.
        keys=(lo.astype('i8')*len(self.v)+hi).reshape(-1,2)
        keys[rev]=keys[rev,::-1]
        assert len(np.unique(keys[:,0]))==len(ix)
        assert np.array_equal(np.sort(keys[:,0]),np.sort(keys[:,1]))
        nxt={int(a):(int(b),xy[0]) for (a,b),xy in zip(keys,ends)}
        loops=[]
        while nxt:
            start=min(nxt)
            i=start
            pts=[]
            while True:
                i,x=nxt.pop(i)
                pts.append(x)
                if i==start:break
            assert len(pts)>=3
            loops.append(np.asarray(pts))
        return max(signed,0.),loops,dz

def run(folder):
    folder=folder.resolve()
    if any(folder.is_relative_to(p.resolve()) for p in (ROOT,TCDIR)):
        raise ValueError('No escribir en la aplicación.')
    pairs,tc,_=dataset()
    meshes=atlas_meshes({i:pairs[i] for i in MAIN})
    all_curves=[]
    all_areas=[]
    stats=[]
    for i in MAIN:
        t=tc[int(pairs[i]['id_tc'])]
        a,b=Sections(*meshes[i]),Sections(*ct_mesh(t))
        h=1.5
        low=min(a.low.min(),b.low.min())
        high=max(a.high.max(),b.high.max())
        z=np.arange(np.floor(low/h)-1,np.ceil(high/h)+2)*h
        for src,s in [('atlas',a),('tc',b)]:
            areas=[]
            for zz in z:
                area,loops,eps=s.cut(zz,zz==0.)
                areas.append(area)
                all_areas.append(dict(id_atlas=i,estructura=t['organo'],origen=src,
                                    altura_mm=float(zz),desempate_mm=eps,area_cm2=round(area/100.,7)))
                if zz==0.:
                    assert loops
                    for j,line in enumerate(loops):
                        for k,(x,y) in enumerate(line):
                            all_curves.append(dict(id_atlas=i,origen=src,contorno=j+1,punto=k+1,
                                            x_mm=round(float(x),5),y_mm=round(float(y),5)))
            ml=h*sum(areas)/1000.
            stats.append(dict(id_atlas=i,estructura=t['organo'],origen=src,intervalo_mm=h,
                              planos=len(areas),altura_pico_mm=float(z[np.argmax(areas)]),
                              seccion_max_cm2=round(max(areas)/100.,7),suma_planos_ml=round(ml,7),
                              volumen_malla_ml=round(s.ml,7),dif_pct=round(100.*(ml/s.ml-1.),7)))
            print(i,src,round(max(areas)/100.,3),round(ml,3),round(100.*(ml/s.ml-1.),5),flush=True)
    save_csv(folder/'Cortes.csv',all_curves)
    save_csv(folder/'Perfiles.csv',all_areas)
    save_csv(folder/'Integracion.csv',stats)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--salida',type=Path,default=HERE/'calculo')
    run(p.parse_args().salida)
