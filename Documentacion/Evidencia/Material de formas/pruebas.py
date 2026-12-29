"""Pruebas analíticas, de topología y contra una implementación independiente."""
from atlas import geometry, inspect_mesh, np
from motor import dist, render_grid
from distancias import Pair, area_sample, summarize
from perfiles import Sections
from solidos import solid, intersection
import unittest

def cube():
    v=np.array([[-1,-1,-1],[1,-1,-1],[1,1,-1],[-1,1,-1],
                [-1,-1,1],[1,-1,1],[1,1,1],[-1,1,1]],dtype='f8')
    f=np.array([[0,2,1],[0,3,2],[4,5,6],[4,6,7],[0,1,5],[0,5,4],
                [1,2,6],[1,6,5],[2,3,7],[2,7,6],[3,0,4],[3,4,7]],dtype='i4')
    return v,f

def brute(points,triangles):
    # Sin árbol de búsqueda. Proyección ortogonal por mínimos cuadrados.
    d=np.full(len(points),np.inf)
    for a,b,c in triangles:
        basis=np.stack([b-a,c-a])
        h,_,rank,_=np.linalg.lstsq(basis.T,(points-a).T,rcond=None)
        if rank==2:
            inside=(h.min(axis=0)>=0)&(h.sum(axis=0)<=1)
            err=np.linalg.norm(points-(a+h.T@basis),axis=1)
            d[inside]=np.minimum(d[inside],err[inside])
        for u,z in [(a,b),(b,c),(c,a)]:
            s=z-u
            alpha=np.clip((points-u)@s/max(1.e-30,s@s),0.,1.)
            d=np.minimum(d,np.linalg.norm(points-(u+np.outer(alpha,s)),axis=1))
    return d

class Geometry(unittest.TestCase):
    def test_integrales(self):
        v,f=cube()
        a=geometry(v,f)
        np.testing.assert_allclose(a['center'],0.,atol=1.e-14)
        self.assertAlmostEqual(a['area'],24.)
        self.assertAlmostEqual(a['signed_ml'],.008)
        self.assertAlmostEqual(a['radius']**2,5./3.)
        self.assertAlmostEqual(geometry(v,f[:,::-1])['signed_ml'],-.008)
        b=geometry(v[:,[0,2,1]]*10.+[14.,-7.,22.5],f[:,::-1])
        self.assertAlmostEqual(b['signed_ml'],8.)
        self.assertAlmostEqual(b['area'],2400.)
        np.testing.assert_allclose(b['center'],[14.,-7.,22.5],atol=1.e-12)

    def test_bordes_y_orientacion(self):
        v,f=cube()
        self.assertEqual(inspect_mesh(v,f)['topologia_ok'],1)
        self.assertEqual(inspect_mesh(v,f[1:])['aristas_abiertas'],3)
        g=f.copy()
        g[0]=g[0,::-1]
        self.assertEqual(inspect_mesh(v,g)['aristas_invertidas'],3)
        h=np.vstack([f,f[:1]])
        self.assertEqual(inspect_mesh(v,h)['aristas_multiples'],3)

    def test_autointerseccion(self):
        v=np.array([[-2,-1,0],[2,-1,0],[0,2,0],[0,-.5,-2],[0,1.,2],[0,1.,-2]],dtype='f8')
        f=np.arange(6,dtype='i4').reshape(2,3)
        self.assertEqual(inspect_mesh(v,f)['caras_cruzadas'],2)

    def test_proyeccion(self):
        v=np.array([[0.,0.,0.],[1.,0.,0.],[0.,1.,0.]])
        f=np.array([[0,1,2]])
        p=np.array([[.2,.3,2.5],[0.,-.5,0.],[1.,1.,0.],[2.,-1.,0.],[-1.,-2.,2.]])
        ref=[2.5,.5,2**-.5,2**.5,3.]
        for order in [f,f[:,::-1]]:
            np.testing.assert_allclose(dist(p,v,order),ref,atol=1.e-14,rtol=0.)
        np.testing.assert_allclose(dist(p,v,np.array([[0,0,0]])),np.linalg.norm(p,axis=1))
        self.assertAlmostEqual(dist(p[:1],v,np.array([[0,1,1]]))[0],(.3**2+2.5**2)**.5)

    def test_arbol_contra_busqueda_exhaustiva(self):
        rng=np.random.default_rng(1025)
        points=rng.normal(0,80,(1024,3))
        v=rng.normal(0,45,(187*3,3))
        f=np.arange(len(v),dtype='i4').reshape(-1,3)
        ref=brute(points,v[f])
        np.testing.assert_allclose(dist(points,v,f),ref,atol=5.e-11,rtol=0.)
        np.testing.assert_allclose(dist(points,v,f[::-1,::-1]),ref,atol=5.e-11,rtol=0.)

    def test_distancia_a_cubo(self):
        v,f=cube()
        p=np.random.default_rng(16).uniform(-2.,2.,(16384,3))
        ext=np.maximum(abs(p)-1.,0.)
        ref=np.linalg.norm(ext,axis=1)+np.maximum(1.-np.max(abs(p),axis=1),0.)
        np.testing.assert_allclose(dist(p,v,f),ref,atol=1.e-13,rtol=0.)

    def test_rayos_tres_ejes(self):
        v,f=cube()
        v=v*2.5+4.
        ref=np.zeros((9,9,9),dtype='u1')
        ref[2:7,2:7,2:7]=1
        for axis in (0,1,2):
            np.testing.assert_array_equal(render_grid(v,f,ref.shape,axis),ref)
            np.testing.assert_array_equal(render_grid(v,f,ref.shape,axis,0.,0.),ref)
        with self.assertRaises(ArithmeticError):
            render_grid(v,f[:,::-1],ref.shape)
        with self.assertRaises(ArithmeticError):
            render_grid(v,f[2:],ref.shape)

    def test_traslacion_y_escala(self):
        v,f=cube()
        b=v*1.75+[72.,6.,-1.]
        p=Pair((v,f),(b,f),10,107)
        self.assertGreater(p.measure()['media_mm'],.5)
        s=np.cbrt(p.gb['signed_ml']/p.ga['signed_ml'])
        self.assertAlmostEqual(s,1.75)
        x=p.measure(s)
        self.assertEqual(x['p95_mm'],0.)
        self.assertEqual(x['media_mm'],0.)

    def test_dos_planos(self):
        v=np.array([[0.,0.,0.],[3.,0.,0.],[0.,2.,0.],[3.,2.,0.]])
        f=np.array([[0,1,2],[1,2,3]])
        d=Pair((v,f),(v+[0.,0.,4.25],f),9,170).measure(offset=np.zeros(3))
        for key in ('media_mm','media_ab_mm','media_ba_mm','p95_mm'):
            self.assertEqual(d[key],4.25)

    def test_cortes_y_cavidad(self):
        v,f=cube()
        t=Sections(v,f)
        for z in (-.8,0.,.99):
            a,curves,_=t.cut(z,True)
            self.assertAlmostEqual(a,4.)
            self.assertEqual(len(curves),1)
        self.assertEqual(t.cut(1.2)[0],0.)
        cavity=Sections(np.vstack([v,v*.5]),np.vstack([f,f[:,::-1]+8]))
        area,curves,_=cavity.cut(.1,True)
        self.assertAlmostEqual(area,3.)
        self.assertEqual(len(curves),2)
        self.assertAlmostEqual(cavity.cut(-.7)[0],4.)
        self.assertAlmostEqual(cavity.ml,.007)

    def test_solidos(self):
        v,f=cube()
        a,b=solid(v,f),solid(v+[.5,0.,0.],f)
        self.assertAlmostEqual(intersection(a,b),.006)
        self.assertAlmostEqual(intersection(b,a),.006)
        self.assertAlmostEqual((a+b).volume()/1000.,.010)

    def test_muestreo_por_area(self):
        v=np.array([[0.,0.,0.],[1.,0.,0.],[0.,1.,0.],[0.,0.,1.],[3.,0.,1.],[0.,1.,1.]])
        f=np.arange(6,dtype='i4').reshape(2,3)
        x=area_sample(v,f,14,800)
        self.assertEqual(len(x),32768)
        self.assertEqual(np.sum(x[:,2]>.5),3*8192)
        np.testing.assert_allclose(x.mean(0),geometry(v,f)['center'],atol=.0005,rtol=0.)
        np.testing.assert_array_equal(x,area_sample(v,f,14,800))

    def test_percentil_direccional(self):
        x=np.arange(100,dtype='f8')
        y=np.full_like(x,3.)
        d=summarize(x,y)
        self.assertEqual(d['media_mm'],26.25)
        self.assertEqual(d['p95_mm'],94.05)
        self.assertEqual(d['p95_ba_mm'],3.)

if __name__=='__main__':unittest.main(verbosity=2)
