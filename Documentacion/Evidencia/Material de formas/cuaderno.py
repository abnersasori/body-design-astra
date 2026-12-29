"""Genera un cuaderno de Jupyter con resultados ejecutados sobre las tablas locales."""
from pathlib import Path
import contextlib,io,json,os,textwrap
from xml.etree import ElementTree as ET

HERE=Path(__file__).resolve().parent
os.chdir(HERE)
cells=[]
scope={}
count=0

def lines(s):
    return textwrap.dedent(s).strip().splitlines(keepends=True)

def md(name,text):
    cells.append(dict(cell_type='markdown',id=name,metadata={},source=lines(text)))

def code(name,text):
    global count
    count+=1
    result=[]
    source=lines(text)
    def display(obj):
        svg=obj._repr_svg_()
        ET.fromstring(svg)
        result.append(dict(output_type='display_data',data={'image/svg+xml':svg,'text/plain':repr(obj)},metadata={}))
    scope['display']=display
    captured=io.StringIO()
    with contextlib.redirect_stdout(captured):
        exec(compile(''.join(source),name,'exec'),scope)
    if captured.getvalue():
        result.append(dict(output_type='stream',name='stdout',text=captured.getvalue().splitlines(keepends=True)))
    cells.append(dict(cell_type='code',id=name,metadata={},source=source,execution_count=count,outputs=result))

md('introduccion','''
# De una máscara de TC a la forma de un órgano

**Anatomy Astra · Cuaderno de geometría comparada**

Una pieza de Body Design y una TC de otra procedencia pueden tener volúmenes parecidos y perfiles distintos. Este cuaderno explora ese contraste en 57 piezas y explica por qué se apartaron otras 25. Después mide la fidelidad de cada superficie de TC a sus propios datos de origen.

Las celdas trabajan con los [resultados locales](datos/Lectura.csv). Podés leer las salidas guardadas o ejecutar el cuaderno en orden. En la segunda celda de código podés cambiar el ID para consultar otra pieza. El [método completo](Metodo.md) explica cómo volver a calcular todo desde las mallas. El [cuaderno de lectura](Cuaderno.md) contiene las dos láminas y la interpretación.

Las distancias son descriptivas. Los modelos carecen de una correspondencia acreditada con la misma persona. Las diferencias no prueban enfermedad o exactitud clínica.
''')
code('cargar','''
from pathlib import Path
from collections import Counter
import csv, json

carpeta = Path("datos")
def filas(nombre):
    with (carpeta / (nombre + ".csv")).open(encoding="utf-8-sig", newline="") as f:
        return list(csv.DictReader(f))

fichas = json.loads((carpeta / "formas.json").read_text(encoding="utf8"))
distancias = filas("Distancias")
controles = {r["rotulo"]: r for r in filas("Fidelidad")}
revision = {r["id_atlas"]: r for r in filas("Revision")}
def numero(v, n=1):
    return f"{float(v):.{n}f}".replace(".", ",").replace("-", "−")

print(len(fichas), "correspondencias nominales")
print(len(controles), "etiquetas con control interno de TC")
for grupo, n in Counter(r["estado"] for r in fichas.values()).items():
    print(f"{n:3}   {grupo}")
''')
md('como-elegir','''
## 1. Elegí una pieza

Probá los lóbulos 2242 a 2246, los riñones 2172 y 2174 o el páncreas 1930. Para comprobar una exclusión probá la escápula derecha 710 o la vértebra lumbar 487. La ficha omite las cifras entre fuentes cuando sus límites o su geometría impiden interpretarlas.
''')
code('seleccionar','''
id_escogido = 2243

def consultar(id_atlas):
    clave = str(id_atlas)
    if clave not in fichas:
        print("Este ID carece de pareja nominal en el inventario de TC.")
        return
    r = fichas[clave]
    print(f"{r['estructura']}    ·    ID {clave}    ·    {r['estado']}")
    print("Etiqueta de TC", revision[clave]["id_tc"], "del caso", controles[r["tc"]]["caso"])
    print(r["nota"])
    if r["estado"] != "excluida":
        print()
        print("Comparación de dos representaciones")
        print("Volumen del atlas", numero(r["atlas_ml"]), "mL")
        print("Volumen de la máscara", numero(r["mascara_ml"]), "mL")
        print("Atlas menos máscara", numero(r["dif_pct"], 2), "% del volumen de la máscara")
        print()
        print(f"{'Ajuste':<26}{'Factor':>10}{'Media (mm)':>15}{'P95 (mm)':>13}")
        nombres = {"centros":"Centro de cada pieza", "igual_volumen":"Igual volumen de malla", "centro_grupo":"Centro de la familia"}
        for d in distancias:
            if d["id_atlas"] == clave:
                print(f"{nombres[d['ajuste']]:<26}{numero(d['factor'], 4):>10}{numero(d['media_mm'], 2):>15}{numero(d['p95_mm'], 2):>13}")
    print()
    print("Control interno de la TC")
    print("Malla de TC", numero(r["tc_ml"], 2), "mL")
    print("Dice de centros ocupados", numero(r["dice_tc"], 6))
    print("P95 frente a la superficie inicial", numero(r["p95_tc_mm"], 3), "mm")
    if r["parcial"]:
        print("La máscara toca el límite de adquisición. Volumen capturado únicamente.")

consultar(id_escogido)
''')
md('seccion','''
## 2. Del corte al volumen

Los contornos se calculan sobre las mallas a escala real, al hacer coincidir sus centros de superficie. X positiva apunta a la izquierda del cuerpo, Y hacia delante y Z hacia arriba. La línea vertical de altura cero en cada perfil corresponde al corte transversal de la misma fila. **Son secciones geométricas**, sin intensidades radiológicas.

El volumen se aproxima sumando áreas de planos separados 1,5 mm. Como las áreas están en centímetros cuadrados, se multiplica por 0,15 cm. El volumen resultante en centímetros cúbicos tiene el mismo valor en mililitros.
''')
code('pulmones','''
class Lamina:
    def __init__(self, archivo):
        self.archivo = archivo
    def __repr__(self):
        return self.archivo
    def _repr_svg_(self):
        return (carpeta / self.archivo).read_text(encoding="utf8")

display(Lamina("Lobulos.svg"))
''')
md('pulmones-nota','''
El lóbulo medio derecho cambia mucho en altura aunque su volumen total sea parecido. La fase respiratoria y la delimitación de las fisuras pueden influir. La morfología del atlas carece de una fase de adquisición verificada. Véanse los estudios de [Wu y colaboradores](https://pubmed.ncbi.nlm.nih.gov/34679488/) y [Chan y colaboradores](https://pubmed.ncbi.nlm.nih.gov/25727935/).
''')
code('rinones','''
display(Lamina("Rinones.svg"))
''')
md('rinones-nota','''
Los dos riñones conservan su escala. El tamaño de la forma que envuelve un riñón y el volumen de su tejido funcional son medidas diferentes. La [segmentación de parénquima](https://pmc.ncbi.nlm.nih.gov/articles/PMC3943620/) exige separar tejidos. La [filtración se estudia con pruebas complementarias](https://www.niddk.nih.gov/health-information/informacion-de-la-salud/enfermedades-rinones/informacion-general/diagnostico).
''')
code('integrar','''
areas = filas("Perfiles")
tabla = filas("Integracion")
print(f"{'ID':<8}{'Fuente':<10}{'Suma de cortes (mL)':>22}{'Malla (mL)':>16}{'Diferencia (%)':>19}")
for t in tabla:
    i, origen = t["id_atlas"], t["origen"]
    estimado = 0.15 * sum(float(a["area_cm2"]) for a in areas if a["id_atlas"] == i and a["origen"] == origen)
    malla = float(t["volumen_malla_ml"])
    diferencia = 100 * (estimado / malla - 1)
    print(f"{i:<8}{origen:<10}{numero(estimado, 2):>22}{numero(malla, 2):>16}{numero(diferencia, 3):>19}")
    assert abs(diferencia) < 0.42
''')
md('escala','''
## 3. La escala cambia la pregunta

La primera comparación traslada la pieza conservando su tamaño y orientación. La segunda también escala los tres ejes por igual para que el volumen de la malla del atlas coincida con el de la malla de TC. La media toma en cuenta ambas direcciones. El P95 corresponde al mayor de los dos percentiles direccionales.

El ejemplo de los riñones muestra por qué ajustar el volumen puede empeorar el ajuste del contorno. Si una pieza ya es más larga en un eje, aumentar todos los ejes a la vez alarga aún más ese extremo.
''')
code('volumen','''
pares = filas("Comparacion")
aumentos = [t for t in pares if float(t["cambio_media_mm"]) > 0]
print("La media aumentó en", len(aumentos), "de", len(pares), "parejas.")
print(f"{'Pieza principal':<31}{'Origen (mm)':>15}{'Ajuste (mm)':>15}{'Factor':>12}")
for t in pares:
    if t["estado"] == "principal":
        factor = (float(t["tc_ml"]) / float(t["atlas_ml"])) ** (1 / 3)
        nombre = fichas[t["id_atlas"]]["estructura"]
        print(f"{nombre:<31}{numero(t['media_mm'],2):>15}{numero(t['media_igual_mm'],2):>15}{numero(factor,4):>12}")
''')
md('solo-tc','''
## 4. ¿Conserva la malla la región de la que salió?

Se conservan las coordenadas originales de cada TC. Para cada etiqueta se cuentan los centros de vóxel que están en ambos modelos y los que cambian de clasificación. El índice Dice aumenta con el acuerdo de esos conjuntos. El P95 geométrico mide la distancia entre la superficie inicial interpolada y la malla final. Ninguna de estas pruebas determina la calidad clínica del trazado de origen.
''')
code('dice','''
rotulo = "kidney_left"
r = controles[rotulo]
ambos = int(r["centros_comunes"])
solo_m = int(r["solo_malla"])
solo_r = int(r["solo_mascara"])
dice = 2 * ambos / (2 * ambos + solo_m + solo_r)
print(r["estructura"], "·", r["caso"])
print("Centros compartidos", ambos)
print("Solo malla", solo_m)
print("Solo máscara", solo_r)
print("Dice", numero(dice, 7))
print("P95 digital", numero(r["p95_mm"], 3), "mm")
print("Centros con resultado diferente entre los tres ejes en todo el conjunto",
      sum(int(k["discrepancias_xyz"]) for k in controles.values()))
''')
md('contactos','''
## 5. ¿Qué pasa si se superponen piezas en la misma posición?

El ID 1930 representa el páncreas. El 2122 representa su parénquima. Se consultaron las posiciones originales antes de sumar las piezas. El segundo aparece aquí como prueba de doble conteo y queda fuera del conjunto de 82 parejas. Para los lóbulos de TC también se contrasta la suma con la unión.
''')
code('uniones','''
for r in filas("Uniones"):
    if r["ids_atlas"] == "1930 | 2122" or r["ids_atlas"].startswith("2242"):
        print(r["origen"].upper(), r["ids_atlas"])
        print("  Suma", numero(r["suma_ml"], 3), "mL")
        print("  Unión", numero(r["union_ml"], 3), "mL")
        print("  Exceso de la suma", numero(r["exceso_ml"], 5), "mL")
''')
md('pruebas','''
## 6. Verificar los datos publicados

La celda siguiente usa el verificador incluido para revisar las tablas con Python estándar. El [anexo de reproducción](Metodo.md) describe las 13 pruebas de geometría y cómo repetir las mediciones desde el proyecto. La procedencia de las tomografías y segmentaciones corresponde a [Wasserthal, TotalSegmentator 2.0.1](https://doi.org/10.5281/zenodo.10047292), con licencia [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
''')
code('comprobar','''
from comprobar import check
check(carpeta)
''')
out=dict(cells=cells,metadata=dict(kernelspec=dict(display_name='Python 3',language='python',name='python3'),
         language_info=dict(name='python',version='3.13.2')),nbformat=4,nbformat_minor=5)
assert len({c['id'] for c in cells})==len(cells)
(HERE/'Cuaderno.ipynb').write_text(json.dumps(out,ensure_ascii=False,indent=1)+'\n',encoding='utf8')
print(len(cells),'celdas',count,'ejecutadas')
