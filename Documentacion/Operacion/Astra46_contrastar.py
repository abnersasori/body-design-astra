"""Repetir el contraste de la muestra geométrica 07 con la solución Campo 09. Solo lectura."""
from pathlib import Path
import argparse, hashlib, json, runpy, sys

CAMBIOS = {
    "Source/BodyDesign/AstraAccesoTorax.cpp": ("284c215332aadb55da19f87f688fa4f8ac891ea1dcdb88553b0be13e141bbfba",1186,16),
    "Source/BodyDesign/AstraInjerto.inl": ("84f3fec16614bc7df887d9ae89c64cc1971da97f0e21a90dd3452a6384c3073a",2593,86),
}

def comprobar(ok, mensaje):
    if not ok: raise ValueError(mensaje)

def huella(p):
    h=hashlib.sha256()
    with p.open('rb') as f:
        for b in iter(lambda:f.read(524288),b''):h.update(b)
    return h.hexdigest()

def contraste(proyecto):
    raiz=proyecto.resolve(strict=True)
    comprobar((raiz/'AnatomyAstra.uproject').is_file(),"Usá la raíz de la solución Anatomy Astra")
    def archivo(s):
        p=raiz/s
        comprobar(p.resolve(strict=True)==p and p.is_file() and p.is_relative_to(raiz),"Ruta inesperada "+s)
        return p
    base="Guiones/skills/anatomy-astra-operaciones/"
    lector=archivo(base+'scripts/anatomia.py')
    fichas=archivo(base+'assets/anatomia.json')
    comprobar(huella(lector)=='254124dd8cf10381419cc2eecd0d29d82b858827cfdb989b4bd7cd9a66e6fae4','Lector diferente al de referencia')
    comprobar(huella(fichas)=='43dbe1e8161303d562198f7c4111bf09f4942ef64e87f86f0381017301cbf2cf','Muestra diferente a la edición documentada')
    muestra=json.loads(fichas.read_text('utf-8-sig'))
    comprobar(len(muestra['archivos'])==15 and set(CAMBIOS)<=set(muestra['archivos']),'Fuentes incompletas')
    iguales=[]
    extensiones=[]
    for k,original in muestra['archivos'].items():
        p=archivo(k)
        if k not in CAMBIOS:
            comprobar(huella(p)==original,'Cambio de fuente en '+k)
            iguales.append(k)
            continue
        nueva,ini,n=CAMBIOS[k]
        comprobar(huella(p)==nueva,'Fuente diferente de Campo 09 en '+k)
        # Comprobar que la adición versionada es el único cambio frente al archivo 07.
        lineas=p.read_bytes().splitlines(keepends=True)
        antes=b''.join(lineas[:ini]+lineas[ini+n:])
        comprobar(hashlib.sha256(antes).hexdigest()==original,'Diferencia adicional en '+k)
        extensiones.append(dict(ruta=k,desde_linea=ini+1,lineas_agregadas=n,sha256_09=nueva,sha256_07=original))
    m=runpy.run_path(str(lector))
    resultado=m['revisar'](muestra)
    mallas=m['piezas'](raiz)
    comprobar(mallas==muestra['piezas'],'Cambió una pieza o su triangulación en los GLB')
    return dict(version='astra-campo-09',muestra='astra-corazon-07',iguales=len(iguales),
            extensiones=extensiones,archivos_del_proyecto_contrastados=len(iguales)+len(extensiones),
            piezas=len(mallas),triangulos=resultado['triangulos'],estados_muestra=resultado['estados_comprobados'],
            estaciones_muestra=resultado['estaciones_contrastadas'],
            limite='Compara las fuentes, las mallas seleccionadas y la geometría de la muestra. No acredita idéntica apariencia en dos renders, equivalencia de navegación ni validez clínica.')

if __name__=='__main__':
    a=argparse.ArgumentParser(description=__doc__)
    a.add_argument('--proyecto',type=Path,default=Path(__file__).resolve().parents[2])
    try:print(json.dumps(contraste(a.parse_args().proyecto),ensure_ascii=False,indent=2))
    except (ValueError,KeyError,OSError,IndexError)as ex:sys.exit(str(ex))
