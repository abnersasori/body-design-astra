"""Resumen auditable de la evaluación anterior a la incorporación de Operación."""
from pathlib import Path
import json
datos=json.loads(Path(__file__).with_name("preguntas_corazon.json").read_text("utf8"))
for grupo,filas in datos.items():
    for motor in ("antes","nuevo"):
        lugares=[r[motor]["lugar"]for r in filas if r["aceptables"]]
        ctrl=[r for r in filas if not r["aceptables"]]
        print(grupo,motor,len(lugares),"preguntas",lugares.count(1),"en cabeza",sum(1 for j in lugares if j and j<=3),"entre 3")
        print(len(ctrl),"controles",sum(1 for r in ctrl if r[motor]["firme"]),"fuertes")
