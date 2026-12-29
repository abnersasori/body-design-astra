"""Verificación de F8 con la biblioteca estándar. --traslado prueba una copia temporal."""
from __future__ import annotations

import json
import math
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from copy import deepcopy
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import predicciones as p
import respaldo_f8 as r
import estado_f8 as modelo
from sesion_f8 import Sesion

TRASLADO = "--traslado" in sys.argv
if TRASLADO:
    sys.argv.remove("--traslado")

PAQUETE = ("respaldo_f8.py", "estado_f8.py", "sesion_f8.py", "predicciones.py", "pruebas.py",
           "predicciones.schema.json", "predicciones.json", "LEEME.md")


class Practicas(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.f = r.Fuente()
        cls.doc = r.g.leer(p.ARCHIVO)
        cls.casos = cls.doc["practicas"]
        cls.mapa = cls.doc["relaciones_f4"]

    def test_edicion_y_entradas(self):
        self.assertEqual(p.ARCHIVO.read_text("utf8"), p.serializar(p.documento(self.f)))
        self.assertEqual(p.verificar(self.doc, self.f), r.PRUEBA.is_file())
        self.assertEqual(len(p.listado(self.f)), 9)
        self.assertEqual([x["numero"] for x in self.casos], list(range(1,10)))
        for i, q in enumerate(self.casos, 1):
            self.assertEqual(self.f.numero(q["id"]), i)
            self.assertEqual(self.f.numero(str(i)), i)
            self.assertEqual(q["abrir"], f"bypass practica {i}")
            self.assertEqual(q["tarjeta_local"], i if i <= 7 else i-7)
        for valor in (0, 10, "red_8", "meseta_3", "bypass"):
            with self.assertRaises(ValueError):
                self.f.numero(valor)

    def test_consultar_sin_revelar(self):
        ocultos = {"respuesta","motivo","despues","sentido","coincide","devolucion","solucion"}
        for n, ficha in enumerate(self.casos, 1):
            pregunta = modelo.pregunta(self.f, n)
            self.assertFalse(ocultos.intersection(pregunta))
            self.assertAlmostEqual(pregunta["referencia"], ficha["referencia"], delta=5.1e-10)
            self.assertEqual(pregunta["pregunta"], ficha["pregunta"])
            self.assertEqual(pregunta["opciones"][0]["tecla"], 1)
            s = Sesion(self.f, n).resumen()
            self.assertNotIn("devolucion", s)
            if n > 7:
                self.assertIsNone(s["lectura"]["Pplateau"])
                self.assertIsNone(s["lectura"]["PIP_menos_Pplateau"])
                self.assertEqual(s["curva_hasta"], .42)
        self.assertTrue(all(not ocultos.intersection(d) for d in p.listado(self.f)))

    def test_redondeo_de_la_direccion(self):
        for signo in (-1.,1.):
            for dec in range(3):
                self.assertEqual(modelo.entero(signo*.5/(10**dec), dec), int(signo))
        self.assertEqual(modelo.direccion(1.043,1.044,1),1)
        self.assertEqual(modelo.direccion(-1.15,-1.25,1),0)
        self.assertEqual(modelo.direccion(-1.25,-1.15,1),2)
        signos = r.signos_de_prueba()
        if signos is not None:
            self.assertEqual(signos, [x["respuesta"]["indice"] for x in self.casos[:7]])
        for q in self.casos[:7]:
            d = q["respuesta"]
            a,b = q["antes"]["medicion"], q["despues"]["medicion"]
            self.assertEqual(d["indice"], modelo.direccion(a,b,d["decimales"]))
            self.assertEqual(q["antes"]["texto"], modelo.rotulo(a,d["decimales"]))
            self.assertEqual(q["despues"]["texto"], modelo.rotulo(b,d["decimales"]))

    def test_reproducir_desde_las_barras(self):
        for n, q in enumerate(self.casos[:7], 1):
            for instante in ("antes", "despues"):
                z = q[instante]
                barras = [f"op.var.{r.g.laboratorio.CONVERSION[k][0]}={v}" for k,v in z["barras"].items()]
                observado = r.g.vista_manual(q["modo"], barras, 0.)
                for k, v in z["salidas"].items():
                    self.assertAlmostEqual(v, observado["salidas"][k], delta=2.e-6, msg=f"{n} · {k}")
                clave = q["calculo"]["salida"]
                self.assertEqual(z["medicion"], z["salidas"][clave])
                self.assertAlmostEqual(z["salidas"]["media_nativa"]+z["salidas"]["media_puente"],
                                       z["salidas"]["media_region"], delta=2.e-8)
                if z["mismo_calculo"]:
                    ancla = z["mismo_calculo"].split("#/")[1].split("/")
                    guia = self.f.doc[ancla[0]][ancla[1]][int(ancla[2])]
                    self.assertEqual(z["mandos"], guia["mandos"])
            a, b = q["antes"]["mandos"], q["despues"]["mandos"]
            cambiados = [k for k in a if a[k]!=b[k]]
            self.assertEqual(cambiados, [] if n == 1 else [q["control"]["id"]])
        self.assertIsNone(self.casos[5]["despues"]["mismo_calculo"])

    def test_observacion_y_aporte_regional(self):
        sin, radio, segunda = self.casos[:3]
        self.assertEqual(sin["antes"]["salidas"], sin["despues"]["salidas"])
        self.assertIsNone(sin["despues"]["sensor"])
        self.assertIsNotNone(sin["despues"]["salidas"]["media_puente"])
        for q in (radio, segunda):
            a,b = q["antes"]["salidas"], q["despues"]["salidas"]
            self.assertLess(b["media_puente"],a["media_puente"])
            self.assertGreater(b["media_nativa"],a["media_nativa"])
        self.assertLess(radio["respuesta"]["diferencia"],0.)
        self.assertGreater(segunda["respuesta"]["diferencia"],0.)
        self.assertAlmostEqual(radio["despues"]["salidas"]["radio_rel"],.5)

    def test_ciclo_presion_y_gradiente(self):
        fuerza, carga, pulm, renal = self.casos[3:7]
        self.assertEqual(fuerza["despues"]["mandos"],carga["antes"]["mandos"])
        self.assertEqual(fuerza["despues"]["salidas"],carga["antes"]["salidas"])
        self.assertGreater(carga["despues"]["sensor"],carga["antes"]["sensor"])
        self.assertLess(carga["despues"]["salidas"]["gc"],carga["antes"]["salidas"]["gc"])
        self.assertTrue(fuerza["vista"]["corte_inicial"])
        rvp = next(x["valor"] for x in self.f.doc["calculo"]["constantes"] if x["id"]=="rvp")
        for instante in ("antes","despues"):
            for caso in (fuerza, carga):
                v = caso[instante]["salidas"]
                self.assertAlmostEqual(v["do2"], v["gc"]*10.*v["cao2"], delta=2.e-6)
                self.assertAlmostEqual(v["rvp"], (v["papm"]-v["pai"])/v["flujo_pulmonar"], delta=2.e-8)
            z = pulm[instante]
            self.assertAlmostEqual(z["medicion"], z["mandos"]["pai"]+rvp*z["salidas"]["gc"])
            t = renal[instante]
            self.assertAlmostEqual(t["medicion"],t["mandos"]["pam"]-t["mandos"]["pvc"])

    def test_aristas_y_sentido(self):
        for n,q in enumerate(self.casos,1):
            for arista in q["calculo"]["aristas"]:
                if q["modo"] == "F7":
                    bloques = self.f.doc["abdomen"]["calculo"]["bloques"]
                    b = next(o for o in bloques if o["id"] == arista["a"])
                    self.assertIn(arista["de"], b["depende"])
                else:
                    bloques = self.f.doc["calculo_f6" if q["modo"] == "F6" else "calculo"]["bloques"]
                    b = next(o for o in bloques if o["id"] == arista["bloque"])
                    self.assertIn(arista["de"], b["lee"])
                    self.assertIn(arista["a"], [x["id"] for x in b["produce"]])
            if q["modo"] == "F7":
                self.assertIsNone(q["grafo"]["inicio"])
                self.assertIsNone(q["grafo"]["fin"])
                continue
            for nombre in ("inicio","fin"):
                visual = q["grafo"][nombre]
                i = int(visual["fuente"].rsplit("/",1)[1])
                red = self.f.doc["conexiones"]["puntero"]["redes"][i]
                self.assertEqual(red["modo"],q["modo"])
                for f in visual["aristas"]:
                    self.assertIn(f,red["flechas"])
                esperado = ("resultado_a_origen" if n == 1 and nombre == "inicio" else
                            "sin_camino" if n in (1,5) else "origen_a_resultado")
                self.assertEqual(visual["sentido"], esperado)
        self.assertFalse(self.casos[0]["calculo"]["aristas"])
        self.assertTrue(self.casos[4]["calculo"]["aristas"])

    def test_todas_las_respuestas(self):
        total = 0
        for n,ficha in enumerate(self.casos,1):
            aciertos = 0
            for opcion in ficha["opciones"]:
                resultado = modelo.resolver(self.f, n, opcion["tecla"])
                aciertos += int(resultado["coincide"])
                total += 1
                self.assertEqual(resultado["respuesta"]["orden"], ficha["respuesta"]["orden"])
                s = Sesion(self.f,n)
                self.assertTrue(s.mando(opcion["orden"]))
                self.assertFalse(s.mando(opcion["orden"]))
                if n<=7:
                    self.assertNotIn("devolucion",s.resumen())
                    s.avanzar(self.f.clock["avance_s"])
                self.assertEqual(s.fase,"medido")
                self.assertEqual(s.resumen()["devolucion"],resultado)
            self.assertEqual(aciertos,1)
            for tecla in (0,len(ficha["opciones"])+1):
                with self.assertRaises(ValueError):
                    modelo.resolver(self.f,n,tecla)
        self.assertEqual(total,25)


    def test_controles_y_reinicio_red(self):
        for n in range(1,8):
            s = Sesion(self.f,n)
            referencia = s.mandos
            for id_ in ("op.red.volver","op.probar.efecto","op.var.radio","op.red.modo",
                        "op.red.guardar","op.red.base","op.red.senal","op.red.demo"):
                self.assertFalse(s.mando(id_))
                self.assertEqual(s.mandos,referencia)
            s.avanzar(.317)
            s.mando("op.red.pausa")
            s.avanzar(.5)
            self.assertAlmostEqual(s.reloj, .317)
            self.assertTrue(s.mando("op.probar.2"))
            self.assertFalse(s.pausa)
            s.avanzar(self.f.clock["avance_s"]/2)
            self.assertAlmostEqual(s.peso,.5)
            parcial = s.mandos
            self.assertEqual(s.oculta,n == 1)
            s.mando("op.red.info")
            s.avanzar(1.)
            self.assertEqual(s.mandos,parcial)
            self.assertFalse(s.mando("op.probar.siguiente"))
            self.assertTrue(s.mando("op.volver"))
            self.assertFalse(s.notas)
            s.mando("op.red.pausa")
            s.avanzar(1.)
            self.assertEqual(s.mandos,parcial)
            self.assertTrue(s.mando("op.red.volver"))
            self.assertFalse(s.pausa)
            self.assertEqual(s.fase,"retorno")
            self.assertFalse(s.mando("op.red.pausa"))
            self.assertFalse(s.mando("op.red.volver"))
            s.avanzar(self.f.clock["regreso_red_s"]/2)
            self.assertAlmostEqual(s.peso,.25)
            for k in referencia:
                self.assertAlmostEqual(s.mandos[k], .5*(parcial[k]+referencia[k]))
            self.assertEqual(s.oculta,n == 1)
            s.avanzar(self.f.clock["regreso_red_s"]/2)
            self.assertEqual(s.fase,"pregunta")
            self.assertIsNone(s.eleccion)
            self.assertEqual(s.mandos,referencia)
            self.assertFalse(s.oculta)
            self.assertAlmostEqual(s.reloj,.317)
            self.assertEqual(s.lectura_fija, s.caso["celda"])

    def test_retorno_foco_y_copia_antes_de_la_visita(self):
        testigo = dict(modo="F6", encuadre=dict(corte=True, cifra=8), desde=7.25,
                       copias=[{"tono": .4},{"carga":1.1}])
        original = deepcopy(testigo)
        s = Sesion(self.f,4,testigo)
        testigo["copias"][0]["tono"]=0.
        self.assertTrue(s.corte)
        s.responder(2)
        s.avanzar(3.)
        self.assertTrue(s.mando("op.probar.efecto"))
        self.assertEqual(s.lectura_fija,self.casos[3]["vista"]["efecto"]["indice"])
        self.assertFalse(s.corte)
        self.assertTrue(s.mando("op.probar.foco"))
        self.assertTrue(s.corte)
        s.mando("op.probar.siguiente")
        self.assertEqual(s.numero,5)
        self.assertEqual(s.fase,"pregunta")
        s.responder(1)
        s.avanzar(2.4)
        s.mando("op.probar.efecto")
        posterior = s.plano
        s.mando("op.red.volver")
        s.avanzar(1.46)
        self.assertEqual(s.plano,posterior)
        self.assertIsNone(s.lectura_fija)
        for _ in range(3):
            self.assertTrue(s.mando("op.probar.siguiente"))
        self.assertEqual(s.numero,1)
        s.mando("op.probar.anterior")
        self.assertEqual(s.numero,7)
        s.mando("op.experimento")
        self.assertEqual(s.resumen()["restaurado"],original)
        with self.assertRaises(ValueError):
            s.avanzar(1.)

    def test_mismo_pico_dos_mesetas(self):
        publicacion = self.f.f7.tabla["ejemplo_idealizado"]
        inicio = publicacion["inicio_desde_T1"]
        for n, extremo in enumerate(publicacion["extremos_simulados"],8):
            q = self.casos[n-1]
            self.assertEqual(q["referencia"], inicio["meseta"])
            for k, origen in (("PIP","pico"), ("Pplateau","meseta"), ("PIP_menos_Pplateau","componente_bajo_flujo")):
                self.assertEqual(q["antes"]["salidas"][k],inicio[origen])
                self.assertEqual(q["despues"]["salidas"][k],extremo[origen])
            self.assertNotIn("PaCO2",q["despues"]["salidas"])
            self.assertNotIn("DE",q["despues"]["salidas"])
            self.assertEqual(q["despues"]["fase_visual"], self.f.clock["fase_pausa"])
            self.assertEqual(q["despues"]["medicion"],q["opciones"][q["respuesta"]["indice"]]["valor"])
            self.assertEqual(q["respuesta"]["indice"],
                             int(extremo["meseta"] > inicio["meseta"]+self.f.clock["umbral_meseta_cmH2O"]))
        a,b = self.casos[7:]
        self.assertEqual(a["despues"]["salidas"]["PIP"],b["despues"]["salidas"]["PIP"])
        self.assertNotEqual(a["despues"]["medicion"],b["despues"]["medicion"])

    def test_revelar_pausar_y_repetir_f7(self):
        for n in (8,9):
            s = Sesion(self.f,n,{"guia":True,"tiempo":77.5})
            self.assertFalse(s.mando("op.var.mezcla"))
            s.avanzar(.7)
            s.mando("op.gas.fuentes")
            s.avanzar(1.)
            self.assertAlmostEqual(s.reloj,.7)
            self.assertFalse(s.mando("op.meseta.1"))
            self.assertTrue(s.mando("op.red.cerrar"))
            self.assertEqual(s.fase,"pregunta")
            self.assertTrue(s.mando("op.meseta.1"))
            self.assertTrue(s.pausa)
            self.assertEqual(s.fase,"medido")
            s.avanzar(1.)
            self.assertAlmostEqual(s.reloj, self.f.clock["respiracion_s"]*self.f.clock["fase_pausa"])
            self.assertFalse(s.mando("op.meseta.0"))
            self.assertTrue(s.mando("op.red.volver"))
            self.assertIsNone(s.eleccion)
            self.assertFalse(s.mando("op.meseta.repetir"))
            self.assertFalse(s.mando("op.red.pausa"))
            s.avanzar(1.)
            self.assertEqual(s.mandos["aumento"], .5)
            s.avanzar(1.)
            self.assertEqual(s.mandos["aumento"],0.)
            self.assertTrue(s.pausa)
            self.assertEqual(s.fase,"referencia")
            self.assertFalse(s.mando("op.meseta.1"))
            self.assertTrue(s.mando("op.red.volver"))
            self.assertEqual(s.fase,"pregunta")
            self.assertEqual(s.reloj,0.)
            self.assertFalse(s.pausa)
            s.mando("op.meseta.0")
            self.assertTrue(s.mando("op.meseta.repetir"))
            self.assertEqual(s.fase,"pregunta")
            self.assertIsNone(s.eleccion)
            s.mando("op.meseta.otra")
            self.assertEqual(s.numero,17-n)
            self.assertEqual(s.mandos["mezcla"],float(s.numero-8))
            s.mando("op.meseta")
            self.assertEqual(s.resumen()["restaurado"],{"guia":True,"tiempo":77.5})

    def test_vinculos_f4_sin_modificar_resultados(self):
        guia = self.f.doc
        relacionados, omitidos, directos = 0, 0, 0
        for id_ in r.NOTAS:
            comando = guia[id_]["comando"]
            for paso in guia[id_]["pasos"]:
                i = paso["indice"]
                fila = dict(comando=comando, frase_operacion=i, puntaje=.75, pregunta="contenido externo")
                copia = deepcopy(fila)
                x = r.relacion(self.mapa, fila["comando"], fila["frase_operacion"],3)
                self.assertEqual(fila,copia)
                self.assertEqual(x["abrir_relato"],"op.hallado.3")
                publicadas = [z["practica"] for z in self.mapa["intervalos"]
                              if z["comando"]==comando and z["desde"] <= i <= z["hasta"]]
                self.assertLessEqual(len(publicadas),1)
                if publicadas:
                    relacionados += 1
                    self.assertEqual(x["practica"],publicadas[0])
                    self.assertEqual(x["abrir_practica"],"op.practicar.3")
                    self.assertEqual(x["acceso_directo"],self.casos[publicadas[0]-1]["abrir"])
                else:
                    omitidos += 1
                    self.assertIsNone(x["abrir_practica"])
                    self.assertIsNone(x["acceso_directo"])
            for fuera in (None, -1,len(guia[id_]["pasos"])):
                self.assertIsNone(r.relacion(self.mapa, comando, fuera)["practica"])
        for paso in guia["pasos"]:
            x = r.relacion(self.mapa, paso["comando"])
            directos += int(x["practica"] is not None)
        self.assertEqual((relacionados, omitidos, directos),(82,20,9))
        for cmd in ("", "bypass practica 9", "bypass registro ", "bypass laboratorio similitud", "inyección"):
            self.assertIsNone(r.relacion(self.mapa,cmd,1)["practica"])
        for pos in (-1,6):
            with self.assertRaises(ValueError):
                r.relacion(self.mapa,"bypass sensor",posicion=pos)
        self.assertEqual([e["practica"] for e in self.mapa["etapas"] if e["etapa"] in ("sensor","registro")],[1,1])

    def test_rechazar_documento_alterado(self):
        for cambio in (
            lambda x: x["practicas"].pop(),
            lambda x: x["practicas"][1].update(numero=3),
            lambda x: x["practicas"][0]["despues"].update(sensor=0.),
            lambda x: x["practicas"][4]["despues"]["mandos"].update(carga=1.),
            lambda x: x["practicas"][0]["respuesta"].update(indice=2),
            lambda x: x["practicas"][3]["grafo"]["fin"]["aristas"].pop(),
            lambda x: x["practicas"][7]["despues"]["salidas"].update(PaCO2=1.),
            lambda x: x["practicas"][8]["antes"].update(fase_visual=.9),
            lambda x: x["relaciones_f4"]["intervalos"][0].update(hasta=31),
            lambda x: x["reinicio"]["red"].update(avance_s=11.),
            lambda x: x["fuentes"]["archivos"][0].update(sha256="0"*64),
        ):
            copia = deepcopy(self.doc)
            cambio(copia)
            with self.assertRaises(ValueError):
                p.verificar(copia, self.f)
        for expr in ("nan", "inf", "32*9", "1/0", "arbitrario()"):
            with self.assertRaises(ValueError):
                r.literal(expr)
        for dato in (math.nan, -1., math.inf):
            with self.assertRaises(ValueError):
                Sesion(self.f,1).avanzar(dato)


    def test_paquete_y_localizadores(self):
        for alias in r.ENTRADAS:
            self.assertTrue(r.ubicar(alias).is_file(),alias)
            self.assertFalse(Path(alias).is_absolute())
            self.assertNotIn("..",Path(alias).parts)
        for nombre in PAQUETE:
            contenido = (r.AQUI/nombre).read_text("utf8")
            self.assertNotIn(str(r.AQUI), contenido)
            self.assertNotIn(r.AQUI.as_posix(), contenido)
        for url in re.findall(r'\]\(([^)]+)\)',(r.AQUI/"LEEME.md").read_text("utf8")):
            if not url.startswith(("https://","#")):
                self.assertTrue((r.AQUI/url).is_file(), url)

    @unittest.skipUnless(TRASLADO, "Elegí --traslado para probar la publicación en una copia temporal")
    def test_traslado_aislado(self):
        with tempfile.TemporaryDirectory(prefix="ensayo_",dir=r.AQUI) as carpeta:
            raiz = Path(carpeta).resolve()
            self.assertEqual(raiz.parent,r.AQUI)
            proyecto = raiz/"proyecto"
            docs = proyecto/"Documentacion/Operacion"
            destino = docs/"predicciones"
            destino.mkdir(parents=True)
            equivalencias = {"contrato":docs/"contrato", "abdomen":docs/"abdomen",
                             "documentacion":docs, "motor":proyecto/"Source/BodyDesign",
                             "circuito":docs/"circuito", "operacion":proyecto/"Content/Datos/Astra/operacion"}
            for alias in (*r.ENTRADAS, r.PRUEBA_NATIVA):
                original = r.ubicar(alias)
                if alias == r.PRUEBA_NATIVA and not original.is_file():
                    continue
                base, nombre = alias.split("/", 1)
                copia = equivalencias[base]/nombre
                self.assertTrue(copia.resolve().is_relative_to(raiz))
                copia.parent.mkdir(exist_ok=True, parents=True)
                shutil.copyfile(original, copia)
            for nombre in PAQUETE:
                if nombre != p.ARCHIVO.name:
                    shutil.copyfile(r.AQUI/nombre, destino/nombre)
            entorno = dict(os.environ,TEMP=str(raiz),TMP=str(raiz),TMPDIR=str(raiz))

            def llamar(*args, exito=True):
                resultado = subprocess.run([sys.executable, "-I", "-B", str(destino/"predicciones.py"), *args],
                                           cwd=raiz, env=entorno, capture_output=True, timeout=90)
                error = resultado.stderr.decode("utf8","replace")
                self.assertEqual(resultado.returncode == 0,exito,error)
                return resultado.stdout

            llamar("--generar")
            reproduccion = destino/p.ARCHIVO.name
            self.assertEqual(reproduccion.read_bytes(),p.ARCHIVO.read_bytes())
            llamar("--comprobar")
            pregunta = json.loads(llamar("--pregunta","5"))
            self.assertEqual(pregunta["modo"],"F6")
            self.assertNotIn("respuesta",pregunta)
            cuestion = json.loads(llamar("--docente","red_4"))
            self.assertEqual(cuestion["practica"],self.casos[3])
            clave = str(self.casos[0]["respuesta"]["tecla"])
            self.assertTrue(json.loads(llamar("--responder","1",clave))["coincide"])
            meseta = json.loads(llamar("--simular","meseta_2","--tecla","1","--accion","op.red.volver",
                                       "--avanzar","2"))
            self.assertEqual(meseta["estado"]["fase"],"referencia")
            self.assertNotIn("devolucion",meseta["estado"])
            f4 = json.loads(llamar("--resultado","bypass abdomen","--frase","20","--fila","2"))
            self.assertEqual(f4["abrir_practica"],"op.practicar.2")
            self.assertEqual(f4["acceso_directo"],"bypass practica 9")
            llamar("--pregunta","10",exito=False)
            llamar("--responder","8","3",exito=False)
            # La publicación tiene que leer su propio archivo de mandos.
            cabecera = equivalencias["motor"]/"AstraPrediccion.h"
            cabecera.write_text("",encoding="utf8")
            llamar("--comprobar",exito=False)
            self.assertEqual(reproduccion.read_bytes(),p.ARCHIVO.read_bytes())


if __name__ == "__main__":
    unittest.main(verbosity=2)
