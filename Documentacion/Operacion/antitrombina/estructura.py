"""Coordenadas, marco rígido y procedencia de 1TB6. Sin modelos ajustados."""
from __future__ import annotations

import hashlib
import os
from pathlib import Path
import sys
from typing import NamedTuple

# Definir antes de importar NumPy, SciPy o bibliotecas enlazadas con BLAS.
for _lib in ("OPENBLAS","OMP","MKL","NUMEXPR","BLIS","VECLIB"):
    os.environ[_lib+"_NUM_THREADS"]="1"
os.environ["VECLIB_MAXIMUM_THREADS"]="1"
sys.dont_write_bytecode=True

RAIZ=Path(__file__).resolve().parent
PDB=RAIZ / "1TB6.pdb"
CIF=RAIZ / "1TB6.cif"
BIN=RAIZ / "antitrombina.bin"
HUELLAS={
    PDB:"0a491111f6b73402d17de0d16118f88c67f6f7795bbebae067217595fdd66b83",
    CIF:"17c7deb587582a598271708ca41018e7a7541851c240f93712ccff0699cbf177",
}

def requiere(si,motivo):
    if not si:
        raise ValueError(motivo)

def memoria_libre():
    if sys.platform!="win32":
        return float("inf")
    import ctypes as c
    # Dos DWORD y siete DWORDLONG, según MEMORYSTATUSEX de Win32.
    class Estado(c.Structure):
        _fields_=[("cb",c.c_uint32),("uso",c.c_uint32),("fisica",c.c_uint64),
                  ("libre",c.c_uint64),("otros",c.c_uint64*5)]
    e=Estado()
    e.cb=c.sizeof(e)
    if not c.windll.kernel32.GlobalMemoryStatusEx(c.byref(e)):
        raise OSError("No se pudo consultar la memoria libre")
    return e.libre/(1024*1024)

def margen(mib):
    libre=memoria_libre()
    requiere(libre>=1300.+mib,f"RAM libre {libre:.0f} MiB, reintentar al superar {1300+mib} MiB")

def huella(f):
    with f.open("rb") as stream:
        return hashlib.file_digest(stream,"sha256").hexdigest()

def provision(descargar=False):
    for f,h in HUELLAS.items():
        if not f.is_file() and descargar:
            from urllib.request import urlopen
            with urlopen("https://files.rcsb.org/download/"+f.name,timeout=30) as peticion:
                raw=peticion.read(2_000_000)
            requiere(hashlib.sha256(raw).hexdigest()==h,f"Cambió la versión de {f.name}")
            f.write_bytes(raw)
        requiere(f.is_file() and huella(f)==h, f"Verificá la copia de {f.name} en {RAIZ}")

class Atomo(NamedTuple):
    serial:int
    elemento:str
    cadena:str
    numero:int
    codigo:str
    residuo:str
    nombre:str
    xyz:tuple[float,float,float]

    def etiqueta(self):
        return f"{self.cadena}:{self.residuo}-{self.numero}{self.codigo}.{self.nombre}"

    def clave(self):
        return (self.cadena,self.numero,self.codigo,self.residuo,self.nombre)

def cotejar_cif(atomos):
    # Los números de serie NO coinciden en ambos formatos. Se coteja por
    # identificador de autor, incluyendo las inserciones de la trombina.
    campos=[]
    banco={}
    for l in CIF.read_text("ascii").splitlines():
        if l.startswith("_atom_site."):
            campos.append(l.split(".")[1].strip())
        if not l.startswith(("ATOM ","HETATM ")):
            continue
        vals=l.split()
        requiere(len(vals)==len(campos),"Cambió la tabla atom_site de 1TB6")
        r=dict(zip(campos,vals))
        if r["label_asym_id"] not in ("A","B","C","E"):
            continue
        requiere(r["auth_asym_id"]=={"A":"L","B":"H","C":"I","E":"B"}[r["label_asym_id"]],"Cadenas")
        clave=(r["auth_asym_id"],int(r["auth_seq_id"]),r["pdbx_PDB_ins_code"].replace("?",""),
               r["auth_comp_id"],r["auth_atom_id"])
        requiere(clave not in banco,"Sitio duplicado")
        banco[clave]=(r["type_symbol"],tuple(float(r["Cartn_"+x]) for x in "xyz"))
    requiere(len(banco)==len(atomos),"Átomos ausentes entre PDB y mmCIF")
    for a in atomos:
        requiere(banco[a.clave()]==(a.elemento,a.xyz),"Coordenadas divergentes en "+a.etiqueta())

def leer():
    provision()
    atomos=[]
    enlaces=set()
    enlaces_b=set()
    líneas=PDB.read_text("ascii").splitlines()
    for l in líneas:
        proteina=l.startswith("ATOM  ") and l[21] in "ILH"
        mimetico=l.startswith("HETATM") and l[21]=="B" and l[17:19]=="GU"
        if not (proteina or mimetico):
            continue
        requiere(l[16]==" " and float(l[54:60])==1.,"Hay conformaciones alternativas")
        atomos.append(Atomo(int(l[6:11]),l[76:78].strip(),l[21],int(l[22:26]),l[26].strip(),
                            l[17:20].strip(),l[12:16].strip(),tuple(float(l[k:k+8]) for k in (30,38,46))))
    cotejar_cif(atomos)
    I=[a for a in atomos if a.cadena=="I"]
    T=[a for a in atomos if a.cadena in "LH"]
    B=[a for a in atomos if a.cadena=="B"]
    requiere((len(I),len(T),len(B))==(3271,2413,278),"Conteo de átomos incompleto")
    seriales={a.serial:i for i,a in enumerate(B)}
    for l in líneas:
        if not l.startswith("CONECT"):
            continue
        ids=list(map(int,l[6:].split()))
        if ids[0] not in seriales:
            continue
        for j in ids[1:]:
            requiere(j in seriales,"El mimético no debe tener un enlace covalente hacia la proteína")
            i0,j0=seriales[ids[0]],seriales[j]
            enlaces_b.add((i0,j0))
            enlaces.add(tuple(sorted((i0,j0))))
    requiere(len(enlaces_b)==2*len(enlaces),"Conectividad incompleta")
    links={(B[i].numero,B[i].nombre,B[j].numero,B[j].nombre) for i,j in enlaces
           if B[i].numero!=B[j].numero}
    requiere(links=={(r,"O4",r+1,"C1") for r in range(1,16)},"Enlaces glucosídicos")
    ady=[set() for a in B]
    for i,j in enlaces:
        ady[i].add(j)
        ady[j].add(i)
    vistos=set()
    cola=[0]
    while cola:
        i=cola.pop()
        if i not in vistos:
            vistos.add(i)
            cola.extend(ady[i]-vistos)
    requiere(len(vistos)==len(B) and len(enlaces)==293,"Mimético fragmentado")
    return I,T,B,sorted(enlaces)

def coords(A):
    import numpy as np
    return np.asarray([a.xyz for a in A],dtype=np.float64)

def unit(x,axis=-1):
    import numpy as np
    return x/np.maximum(1.e-22,np.linalg.norm(x,axis=axis,keepdims=True))

def marco():
    import numpy as np
    # Los tres cuerpos usan exactamente la misma isometría. El cambio de
    # lateralidad adapta PDB (derecha) a Unreal (izquierda), sin invertir
    # la quiralidad de la vista física. Unidades del marco local en Å.
    centro=np.array([43.,14.,13.])
    frente=unit(np.array([-.475,.88,.04]))
    derecha=unit(np.array([.32,.025,1.]))
    arriba=unit(np.cross(derecha,frente))
    derecha=np.cross(frente,arriba)
    M=np.stack((frente,derecha,arriba))
    requiere(abs(np.linalg.det(M)+1)<1.e-12,"Marco no ortogonal")
    return centro,M

def local(A):
    c,M=marco()
    return (coords(A)-c)@M.T

def comprobar_distancias(I,T,B,enlaces):
    import numpy as np
    from scipy.spatial import cKDTree
    respuesta={}
    mm=local(B)
    aristas=np.array(enlaces,dtype=np.int32)
    d=np.linalg.norm(mm[aristas[:,0]]-mm[aristas[:,1]],axis=1)
    requiere(d.min()>1.1 and d.max()<1.9,"Distancia de enlace fuera de la versión tomada")
    respuesta["enlaces_en_B"]=len(d)
    respuesta["intervalo_enlaces_A"]=[float(d.min()),float(d.max())]
    for nombre,A,esperado in (("antitrombina",I,{1,2,3,4,5}),("trombina",T,{14,15,16})):
        x=local(A)
        dist,idx=cKDTree(x).query(mm,workers=1)
        cercanos={b.numero for b,r in zip(B,dist) if r<=3.5}
        requiere(cercanos==esperado,"Comprobar la zona de contacto")
        k=int(dist.argmin())
        respuesta[nombre]={"unidades_cercanas_3_5A":sorted(cercanos),
                            "par_mas_cercano":[B[k].etiqueta(), A[int(idx[k])].etiqueta()],
                            "distancia_A":float(dist[k])}
    return respuesta


def pico_memoria():
    if sys.platform=="win32":
        import ctypes as c
        class Contadores(c.Structure):
            _fields_=[("cb",c.c_uint32),("faltas",c.c_uint32),
                      ("pico",c.c_size_t),("otros",c.c_size_t*7)]
        info=Contadores()
        info.cb=c.sizeof(info)
        kernel=c.windll.kernel32
        kernel.GetCurrentProcess.restype=c.c_void_p
        handle=c.c_void_p(kernel.GetCurrentProcess())
        if c.windll.psapi.GetProcessMemoryInfo(handle,c.byref(info),info.cb):
            return info.pico/1048576.
    elif sys.platform.startswith("linux"):
        import resource
        return resource.getrusage(resource.RUSAGE_SELF).ru_maxrss/1024.
    return 0.
