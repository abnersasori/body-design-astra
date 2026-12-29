"""Ejecutá python -B Documentacion/Corazon/comprobar_coronaria.py en la solución.
Contrasta las vistas del atlas y la atribución clínica sin abrir el editor.
"""
from pathlib import Path
import json,hashlib,sys
if not __debug__:raise SystemExit('Hacen falta las comprobaciones de Python. Ejecutá sin -O.')
aqui=Path(__file__).resolve().parent
base=aqui.parents[1]
datos=base/'Content/Datos/Astra/origenes'
cpp=base/'Source/BodyDesign'
def leer(f):return json.loads(f.read_text('utf-8-sig'))
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
d=leer(aqui/'Coronaria.json')
c=leer(datos/'cardiologia.json')['nodos']
m=leer(datos/'libro_corazon.json')['marcas']
ocr=leer(datos/'oct_coronaria.json')['figura']
assert len(c)==112 and len(m)==1505
for leccion in d['vistas']:
    i=leccion['numero']-1
    assert c[i]['id']==leccion['id'] and leccion['comando']=='corazon '+leccion['id']
    assert c[i]['titulo']==leccion['titulo']
    assert abs(next(q['inicio']for q in m if q['plano']==1000+i)-leccion['segundos'])<.0001
    assert c[i]['fuentes']==leccion['fuentes']
    assert c[i]['pregunta']==leccion['pregunta']
panel=d['imagen']
assert ocr['archivo']==panel['archivo']
assert sha(datos/panel['archivo'])==panel['sha256']==ocr['sha256']
assert ocr['url']==panel['publicacion'] and ocr['dimensiones_px']==panel['dimensiones_px']
assert ocr['url_licencia']==panel['licencia']
x,y,u,v=panel['recorte_C_xyxy']
assert 0<=x<u<=panel['dimensiones_px'][0]and 0<=y<v<=panel['dimensiones_px'][1]and v-y==u-x==388
for h in panel['hitos']:
    a,b=h['centro_px']
    assert x<a<u and y<b<v
    assert abs((a-x)/(u-x)-h['coord_panel'][0])<.00001 and abs((b-y)/(v-y)-h['coord_panel'][1])<.00001
assert sha(aqui/'Coronaria.pdf')==d['pdf_sha256']
assert list(d['estados'][j]['id']for j in range(4))==['oct_normal','oct_placa','oct_rotura','oct_real']
intervalos=[(q['inicio'],q['limite'])for q in d['estados']]
assert intervalos==[(0,.16),(.16,.45),(.45,.84),(.84,1)]
for nombre,cadenas in d['puntos_de_entrada'].items():
    fuente=(cpp/nombre).read_text('utf-8-sig')
    for cadena in cadenas:assert cadena in fuente,(nombre,cadena)
print('Recorrido coronario verificado. Las vistas, las marcas, los controles y la procedencia de la imagen concuerdan.')
