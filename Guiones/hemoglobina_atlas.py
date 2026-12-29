"""Geometría de oxihemoglobina humana 2DN1 para Anatomy Astra.
Park et al., J Mol Biol 360, 690–701 (2006). DOI 10.1016/j.jmb.2006.05.036.
Coordenadas del PDB, CC0 1.0, https://www.rcsb.org/pages/usage-policy
Uso desde Guiones: python hemoglobina_atlas.py ruta/2DN1.pdb [--salida directorio]
Necesita NumPy. Se utiliza el PDB oficial con operadores REMARK 350.
"""
from pathlib import Path
import argparse,hashlib,json,struct
import numpy as np

FUENTE='https://files.rcsb.org/download/2DN1.pdb'
FIRMA='4251fa525fb3378c87094495d39e449fb2368aad40d94c3ee8f2e61c130e44e1'

def direccion(v):
    return v/np.linalg.norm(v,axis=-1,keepdims=True)

def datos(archivo):
    blob=Path(archivo).read_bytes()
    if hashlib.sha256(blob).hexdigest()!=FIRMA:raise ValueError('Archivo distinto del PDB 2DN1 auditado. Revisar antes de regenerar.')
    lineas=blob.decode('ascii').splitlines()
    op=np.zeros((2,3,4))
    enlaces=set()
    for r in lineas:
        if r.startswith('REMARK 350   BIOMT'):
            _,_,q,n,*val=r.split()
            op[int(n)-1,int(q[-1])-1]=list(map(float,val))
        if r.startswith('CONECT'):
            a,*ids=list(map(int,r[6:].split()))
            enlaces.update(tuple(sorted((a,b))) for b in ids)
    assert np.allclose(np.linalg.det(op[:,:,:3]),1.)
    cadenas=[]
    for it,operador in enumerate(op,1):
        for c in 'AB':
            alfa=c=='A'
            proximal=87 if alfa else 92
            distal=58 if alfa else 63
            nombre=('alfa' if alfa else 'beta')+str(it)
            atomos={}
            for r in lineas:
                if not r.startswith(('ATOM  ','HETATM')) or r[21]!=c:continue
                residuo=r[17:20].strip()
                pos=int(r[22:26])
                nom=r[12:16].strip()
                xyz=operador@np.array([float(r[30:38]),float(r[38:46]),float(r[46:54]),1.])
                if r.startswith('ATOM  ') and nom=='CA':
                    k=('ca',pos)
                elif residuo=='HEM':
                    k=('hemo',nom)
                elif residuo=='OXY':
                    k=('oxigeno',nom)
                elif residuo=='HIS' and pos in (proximal,distal) and nom in ('CB','CG','ND1','CD2','CE1','NE2'):
                    k=('his_prox' if pos==proximal else 'his_dist',nom)
                else:continue
                assert k not in atomos and float(r[54:60])==1.,k
                atomos[k]=(int(r[6:11]),xyz,r[76:78].strip())
            ca=np.array([atomos['ca',n][1] for n in range(2,142 if alfa else 147)])
            assert np.max(np.linalg.norm(np.diff(ca,axis=0),axis=1))<4.
            helices=np.zeros(len(ca),dtype=bool)
            for r in lineas:
                if r.startswith('HELIX ') and r[19]==c:
                    helices[int(r[21:25])-2:int(r[33:37])-1]=True
            # Una molécula de oxígeno por hemo, ligada por su átomo O1.
            orden=[('hemo','FE'),('oxigeno','O1'),('oxigeno','O2'),('his_prox','NE2'),('his_dist','NE2')]
            orden.extend(k for k in atomos if k[0]!='ca' and k not in orden)
            tabla=[atomos[k] for k in orden]
            ind={x[0]:i for i,x in enumerate(tabla)}
            pares={tuple(sorted((ind[a],ind[b]))) for a,b in enlaces if a in ind and b in ind}
            # El contacto largo O2–Fe de la cadena A no se dibuja como un segundo enlace.
            pares.discard((0,2))
            for sitio in ('his_prox','his_dist'):
                for a,b in [('CB','CG'),('CG','CD2'),('CD2','NE2'),('NE2','CE1'),('CE1','ND1'),('ND1','CG')]:
                    pares.add(tuple(sorted((orden.index((sitio,a)),orden.index((sitio,b))))))
            assert len(tabla)==57 and (0,1) in pares and (0,3) in pares and (1,2) in pares
            assert len([1 for a,b in pares if a==0])==6
            clases=[]
            for i,(sitio,nom) in enumerate(orden):
                elemento=tabla[i][2]
                if sitio=='oxigeno':clase=1
                elif sitio.startswith('his_'):clase=5 if elemento=='C' else 6
                else:clase={'FE':0,'C':2,'N':3,'O':4}[elemento]
                clases.append(clase)
            cadenas.append(dict(nombre=nombre,ca=ca,helices=helices,xyz=np.array([a[1] for a in tabla]),
                                clases=clases,pares=sorted(pares),orden=orden,seriales=[a[0] for a in tabla]))
    return cadenas

def cinta(ca,helice):
    # Curva de presentación. El recorrido de carbonos alfa se redondea para
    # leer las hélices. Su representación en cinta no es una nube electrónica.
    puntos=ca.copy()
    puntos[1:-1]=.86*ca[1:-1]+.07*(ca[2:]+ca[:-2])
    p=np.vstack([2*puntos[0]-puntos[1],puntos,2*puntos[-1]-puntos[-2]])
    t=np.arange(4,dtype='f8')[None,:,None]/4.
    p0,p1,p2,p3=(p[i:i+len(ca)-1,None,:] for i in range(4))
    tt=t*t
    tramo=.5*(2*p1+(-p0+p2)*t+(2*p0-5*p1+4*p2-p3)*tt+(-p0+3*p1-3*p2+p3)*tt*t)
    curva=np.vstack((tramo.reshape(-1,3),puntos[-1]))
    tangente=direccion(np.gradient(curva,axis=0))
    giro=np.gradient(tangente,axis=0)
    # El eje largo de la sección sigue el eje local de las hélices. En
    # los giros se transporta con continuidad para evitar invertir la cinta.
    perfil=np.interp(np.arange(len(curva))/4.,np.arange(len(ca)),helice.astype(float))
    perfil=np.convolve(np.pad(perfil,4,mode='edge'),np.ones(9)/9.,mode='valid')
    candidato=direccion(np.cross(tangente,giro))
    ancho=[]
    prev=candidato[0]
    for i,(eje,v) in enumerate(zip(tangente,candidato)):
        ref=direccion(prev-np.dot(prev,eje)*eje)
        if np.dot(ref,v)<0:v=-v
        k=.40*perfil[i]
        prev=direccion((1.-k)*ref+k*v)
        ancho.append(prev)
    ancho=np.array(ancho)
    grosor=np.cross(tangente,ancho)
    ancho*=(.48+1.17*perfil[:,None])
    grosor*=(.48-.16*perfil[:,None])
    assert np.all(np.isfinite([curva,ancho,grosor]))
    return np.hstack((curva,ancho,grosor))

def base_camara():
    frente=direccion(np.array([.61029128,-.58610568,.53293966]))
    arriba=direccion(np.cross(frente,[.67778407,.73457734,.03170012]))
    derecha=np.cross(arriba,frente)
    base=np.stack((derecha,frente,arriba))
    assert np.allclose(np.linalg.det(base),-1.)
    return base

def rotacion_detalle(xyz,base):
    arriba=direccion(xyz[1]-xyz[0])
    frente=direccion(np.cross(arriba,xyz[2]-xyz[1]))
    derecha=np.cross(arriba,frente)
    z,x=np.deg2rad([-28.,-31.])
    rz=np.array([[np.cos(z),-np.sin(z),0],[np.sin(z),np.cos(z),0],[0,0,1.]])
    rx=np.array([[1.,0,0],[0,np.cos(x),-np.sin(x)],[0,np.sin(x),np.cos(x)]])
    rot=rx@rz@np.stack((derecha,frente,arriba))@base.T
    assert np.allclose(np.linalg.det(rot),1.)
    w=np.sqrt(1.+np.trace(rot))*.5
    q=np.array([rot[2,1]-rot[1,2],rot[0,2]-rot[2,0],rot[1,0]-rot[0,1]])/(4*w)
    return np.append(q,w)

def generar(archivo,destino):
    cadenas=datos(archivo)
    origen=np.vstack([c['ca'] for c in cadenas]).mean(0)
    base=base_camara()
    quat=rotacion_detalle(cadenas[0]['xyz'],base)
    out=bytearray(struct.pack('<4sI4f',b'AH01',4,*quat))
    meta=dict(pdb='2DN1',titulo='Oxihemoglobina humana adulta',ensamblaje_biologico=1,
              autores='S.-Y. Park, T. Yokoyama, N. Shibayama, Y. Shiro y J. R. H. Tame (2006)',
              datos=FUENTE,sha256_origen=FIRMA,licencia_datos='CC0 1.0',
              politica='https://www.rcsb.org/pages/usage-policy',estudio='https://doi.org/10.1016/j.jmb.2006.05.036',
              resolucion_A=1.25,origen_pdb_A=origen.tolist(),pdb_a_local=base.tolist(),
              detalle_xyzw=quat.tolist(),unidades='ångström',subunidades=[])
    for i,c in enumerate(cadenas):
        coords=(c['xyz']-origen)@base.T
        ca=(c['ca']-origen)@base.T
        perfil=cinta(ca,c['helices'])
        out+=struct.pack('<III',len(perfil),len(coords),len(c['pares']))
        out+=perfil.astype('<f4').tobytes()
        out+=coords.astype('<f4').tobytes()
        out+=bytes(c['clases'])
        out+=np.array(c['pares'],dtype='u1').tobytes()
        dist=lambda a,b:round(float(np.linalg.norm(coords[a]-coords[b])),4)
        meta['subunidades'].append(dict(id=c['nombre'],cadena='AB'[i%2],operador_biomt=i//2+1,
            residuos_con_CA=len(c['ca']),residuo_1='Valina sin localizar en el depósito',
            Fe_O1_A=dist(0,1),O1_O2_A=dist(1,2),Fe_NE2_proximal_A=dist(0,3),O2_NE2_distal_A=dist(2,4),
            secciones=len(perfil),sitio=[dict(grupo=g,nombre=n,serie_pdb=s) for (g,n),s in zip(c['orden'],c['seriales'])]))
    meta['sha256_bin']=hashlib.sha256(out).hexdigest()
    meta['sha256_generador']=hashlib.sha256(Path(__file__).read_bytes()).hexdigest()
    destino.mkdir(exist_ok=True,parents=True)
    (destino/'hemoglobina.bin').write_bytes(out)
    (destino/'hemoglobina.json').write_text(json.dumps(meta,ensure_ascii=False,indent=1),encoding='utf-8')
    print('2DN1',len(out),'bytes',meta['sha256_bin'])
    for s in meta['subunidades']:
        print(s['id'],s['residuos_con_CA'],'CA, Fe-O1',s['Fe_O1_A'],'A')

if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('pdb',type=Path)
    ap.add_argument('--salida',type=Path,default=Path(__file__).resolve().parent.parent/'Content/Datos/Astra')
    args=ap.parse_args()
    generar(args.pdb,args.salida)

