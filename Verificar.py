"""Revisa el proyecto de distribución sin arrancar el editor."""
from pathlib import Path as P
import hashlib,json,sys,subprocess,tempfile,shutil
if not __debug__:raise SystemExit('Ejecutá Python sin -O para mantener las comprobaciones.')
r=P(__file__).resolve().parent
archivos={}
for linea in (r/'Huella.sha256').read_text('utf8').splitlines():
    h,p=linea.split('  ',1)
    assert p not in archivos and (r/p).resolve().is_relative_to(r),p
    with (r/p).open('rb')as g:
        if hashlib.file_digest(g,'sha256').hexdigest()!=h:raise SystemExit(f'El archivo {p} difiere del original.')
    archivos[p]=h
print(f'Integridad de {len(archivos)} archivos comprobada.',flush=True)
def ejecutar(base,f,*args):
    subprocess.run([sys.executable,'-X','utf8','-B',str(base/f),*args],cwd=base,check=True)
ejecutar(r,'Guiones/sincronizar_criterios.py')
for sub,sha in json.loads((r/'Documentacion/Corazon/manifest.json').read_text('utf8')).items():
    assert archivos['Documentacion/Corazon/'+sub]==sha,sub
for ficha in json.loads((r/'Coordinacion/distribucion_cardio.json').read_text('utf8'))['archivos_detalle']:
    assert archivos['Coordinacion/'+ficha['ruta']]==ficha['sha256'],ficha['ruta']
subprocess.run([str(r/'Coordinacion/motor/python.exe'),'-B','-I','-X','utf8','Guiones/criterios/consultar.py','--verificar'],cwd=r,check=True)
ejecutar(r,'Documentacion/Corazon/proyectar.py','validar')
ejecutar(r,'Documentacion/Corazon/verificar_red.py')
ejecutar(r,'Documentacion/Cine/cine.py','verificar')
if '--datos'in sys.argv:
    # Los generadores escriben solo en una carpeta temporal nueva. La app permanece intacta.
    datos=P('Content/Datos/Astra')
    (r/'Saved').mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=r/'Saved',prefix='replica_')as s:
        raiz=P(s)
        for p in archivos:
            a=P(p)
            if (a.parts[0] in ['Guiones','Saved','Grafo'] or a.parts[:2]==('Documentacion','Cobertura')) or a.is_relative_to(datos) and a.suffix in ['.json','.pcm','.csv']:
                (raiz/a).parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(r/a,raiz/a)
        import os
        for k in ['ASTRA_DATOS','ASTRA_DESTINO']:os.environ[k]=str(raiz/datos)
        for f in ['armar_atlas','aula_atlas','contratos_atlas','recorridos_atlas','inventario_astra']:
            ejecutar(raiz,'Guiones/'+f+'.py')
        for f in ['atlas.json','rutas.json','aula.json','aula.csv','tratamientos.csv','contratos.json','relaciones.csv','inventario.json']:
            if (r/datos/f).read_bytes()!=(raiz/datos/f).read_bytes():raise SystemExit(f'Diferencia en {f}')
        assert (r/'Documentacion/Cobertura/Relaciones documentadas.csv').read_bytes()==(raiz/'Documentacion/Cobertura/Relaciones documentadas.csv').read_bytes()
        print('Los nueve archivos de datos regenerados coinciden byte por byte.')
