"""Pruebas de F7 y de la lectura interactiva de cifras en F5/F6. Solo biblioteca estándar."""
from __future__ import annotations

import json
import math
import re
import subprocess
import sys
import unittest
from copy import deepcopy

sys.dont_write_bytecode = True
import generar as g
import abdomen_docente as ab
import lectura_docente as puntero


class PruebasAbdomen(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.doc = g.leer(g.DESTINO)
        cls.a = cls.doc["abdomen"]
        cls.pasos = cls.a["pasos"]
        cls.s = cls.a["estados"]
        cls.leccion = ab.Leccion(g.archivo)
        cls.t = cls.leccion.t
        cls.reloj = cls.leccion.informe
        cls.filas = cls.leccion.registros
        cls.ejemplo = cls.leccion.tabla["ejemplo_idealizado"]
        cls.mapa = cls.doc["conexiones"]["puntero"]
        cls.celdas = cls.doc["conexiones"]["celdas"]
        cls.constantes = cls.doc["calculo"]["constantes"]
        g.modelo.configurar(g.archivo(g.CALC))

    def mitad(self, i):
        return (self.t[i]+self.t[i+1])*.5

    def test_edicion_y_fuentes_unicas(self):
        self.assertEqual(self.doc["version"], "1.3.0")
        self.assertEqual(self.a, ab.contrato(self.leccion))
        self.assertTrue(self.a["independiente"])
        self.assertFalse(self.a["provisional"])
        self.assertEqual([z["indice"] for z in self.pasos], list(range(32)))
        self.assertEqual([x["ruta"] for x in self.a["fuentes"]], list(ab.ENTRADAS))
        for fuente in self.a["fuentes"]:
            self.assertEqual(self.leccion.control.sha(g.archivo(fuente["ruta"])), fuente["sha256"])
        self.assertEqual(len(self.s), 8)
        self.assertEqual(self.a["tabla"]["n"], 30)
        self.assertEqual(self.a["tabla"]["grupo"], "C")
        # No hay una tabla paralela en el contrato. Se consultan las filas por ruta.
        for k in ("datos_publicados", "datos_derivados", "media", "DE", "pico_cmH2O", "meseta_cmH2O"):
            self.assertNotRegex(g.serializar(self.a), rf'"{k}"\s*:')
        for j, estado in enumerate(self.s[:4]):
            self.assertEqual(ab.resolver_estado(self.leccion, estado)["datos_registro"], self.filas[j])
            self.assertEqual(estado["id"], f"T{j+1}")
            self.assertEqual(estado["mando"], f"op.gas.toma.{j}")
        for f in self.pasos:
            self.assertFalse(f["salida"]["transferencia"])
            self.assertEqual(ab.consultar_frase(self.leccion, f["indice"])["frase"], f)
        self.assertEqual(len(self.doc["pasos"]), 45)
        self.assertFalse(any(x["id"] == "abdomen" for x in self.doc["pasos"]))

    def test_indices_y_relojes(self):
        doc = self.leccion.doc
        reloj = self.a["reloj"]
        self.assertEqual(reloj["cuadros"], 7893)
        self.assertEqual(reloj["cuadros"]/reloj["cuadros_s"], reloj["duracion_s"])
        self.assertEqual(reloj["muestras_s"], 24000)
        self.assertEqual(reloj["muestras_s_aplicacion"], 22050)
        self.assertEqual(sum(z["cuadro_fin"]-z["cuadro_inicio"] for z in self.pasos), reloj["cuadros"])
        for i, f in enumerate(self.pasos):
            self.assertEqual([f["titulo"], f["pista"]], doc["fichas"][i])
            self.assertEqual(f["locucion"], doc["frases"][i])
            self.assertEqual(f["huella"], doc["huellas"][i])
            self.assertEqual(f["foco"], f["plano"])
            for punto in ("inicio", "fin"):
                s = f[punto+"_s"]
                self.assertEqual(round(24000*s), f["muestra_"+punto])
                self.assertEqual(math.ceil(f["muestra_"+punto]/1000), f["cuadro_"+punto])
            self.assertEqual(self.leccion.clase(f["inicio_s"]).indice, i)
            self.assertEqual(self.leccion.clase(f["fin_s"]).indice, min(i+1, 31))
            self.assertEqual(f["puntos"][-1]["tiempo_s"], math.nextafter(f["fin_s"], -math.inf))
            self.assertEqual([p["posicion"] for p in f["puntos"]], ["inicio", "mitad", "limite"])
            if i:
                for k in ("cuadro_", "muestra_"):
                    self.assertEqual(f[k+"inicio"], self.pasos[i-1][k+"fin"])
        self.assertEqual(self.leccion.clase(self.t[-1]).progreso, 1.)
        for s in (-.01, self.t[-1]+1.e-9, math.nan, math.inf):
            with self.assertRaises(ValueError):
                self.leccion.clase(s)

    def test_cotejo_independiente_y_grupos_de_camara(self):
        n, error = self.leccion.cotejar()
        self.assertEqual(n, self.a["verificacion"]["muestras"])
        self.assertGreater(n, self.a["reloj"]["cuadros"])
        self.assertLessEqual(error, 2.e-12)
        grupos = self.a["grupos"]
        self.assertEqual(len(grupos), 9)
        self.assertEqual([j for r in grupos for j in range(r["desde"], r["hasta"])], list(range(32)))
        for q in grupos:
            for i in range(q["desde"], q["hasta"]):
                self.assertEqual(self.pasos[i]["foco"], q["plano"])
                self.assertEqual(self.pasos[i]["grupo"], q["grupo"])
            self.assertEqual(self.leccion.clase(q["inicio_s"]).vista, 0.)
            self.assertAlmostEqual(self.leccion.clase(math.nextafter(q["fin_s"], -math.inf)).vista, 1.)

    def test_paneles_y_respuestas_reservadas(self):
        for i, f in enumerate(self.pasos):
            esperado = ("perfil" if i < 7 else "seguimiento" if i == 30 else
                        "medias_gasometria" if i in (25, 26) else
                        "medias_via_aerea" if i in (7, 24, 27, 28, 29, 31) else "curva")
            self.assertEqual(f["salida"]["panel"], esperado)
            self.assertEqual(f["entrada"]["origen_motor"] == "simulacion", 16 <= i <= 21)
            for p in f["puntos"]:
                panel = p["panel"]
                if i < 7 or i == 30:
                    self.assertFalse(panel["visibles"] or panel["serie"] or panel["con_DE"])
                    self.assertFalse(ab.consultar_frase(self.leccion, i)["estados"])
                elif i == 11:
                    self.assertEqual(panel["visibles"], ["PIP"])
                    self.assertEqual(panel["ocultas"], ["Pplateau", "PaCO2"])
                    self.assertEqual(panel["cursor_visible"], p["fase_visual"] < .42)
                elif 16 <= i <= 21:
                    self.assertFalse(panel["con_DE"])
                    self.assertEqual(panel["visibles"], ["PIP", "Pplateau", ab.SALTO])
                if i == 21:
                    self.assertEqual(panel["referencia"], "cambio_bajo_flujo")
                if i in (25, 26):
                    self.assertEqual(panel["serie"], ["PaCO2"])
                    self.assertEqual(panel["tomas"], list(ab.TOMAS))
                if i in (12, 13, 14, 15, 23):
                    self.assertEqual(panel["visibles"][-1], ab.SALTO)
                    self.assertNotIn(ab.SALTO, panel["con_DE"])
                if i == 22:
                    self.assertEqual(panel["visibles"][-1], "PaCO2")
        self.assertEqual(self.pasos[30]["salida"]["al_explorar"], "medias_via_aerea")
        self.assertIn("op.gas.enlace.3", self.pasos[30]["referencias"])

    def test_seleccion_discreta_y_carga(self):
        for i, previo, posterior, umbral in ((10, 0, 1, .6), (27, 1, 2, .5)):
            rampa, cambio = self.pasos[i]["cambios"]
            self.assertEqual([rampa["inicio_s"], rampa["fin_s"]], self.reloj["frases"][i]["rampa_s"])
            self.assertEqual(cambio["inicio_s"], self.reloj["frases"][i]["cambio_de_toma_s"])
            self.assertEqual(cambio["inicio_u"], umbral)
            self.assertLess(rampa["fin_s"], cambio["inicio_s"])
            efectivo = cambio["primer_instante_s"]
            cuadro = cambio["primer_cuadro"]
            self.assertEqual(self.leccion.clase(efectivo).toma, posterior)
            self.assertEqual(self.leccion.clase(math.nextafter(efectivo, -math.inf)).toma, previo)
            self.assertEqual(self.leccion.clase(cuadro/24).toma, posterior)
            self.assertEqual(self.leccion.clase((cuadro-1)/24).toma, previo)
            self.assertEqual(self.leccion.control.estado(self.t, efectivo, self.leccion.tomas)["toma"], posterior)
            self.assertLessEqual(abs(efectivo-cambio["inicio_s"]), math.ulp(cambio["inicio_s"]))
            for margen, toma in ((-1.e-7, previo), (1.e-7, posterior)):
                z = self.leccion.clase(cambio["inicio_s"]+margen)
                self.assertEqual(z.toma, toma)
                self.assertEqual(z.carga, float(i == 10))
                self.assertEqual(self.leccion.presiones(z), self.leccion.tomas[toma])
        self.assertEqual([i for i, f in enumerate(self.pasos) if f["cambios"]], list(ab.RAMPAS))
        self.assertEqual(self.leccion.clase(self.t[15]).carga, 1.)
        self.assertEqual(self.leccion.clase(self.mitad(15)).carga, 0.)
        self.assertEqual(self.leccion.clase(self.mitad(28)).toma, 2)
        self.assertEqual(self.leccion.clase(self.t[29]).toma, 3)

    def test_hipotesis_y_valores_del_grupo(self):
        for i, ref in zip((18, 21), self.ejemplo["extremos_simulados"]):
            z = self.leccion.clase(self.mitad(i))
            valores = self.leccion.lectura(z)["calculo"]
            for k, llave in (("PIP", "pico"), ("Pplateau", "meseta"), (ab.SALTO, "componente_bajo_flujo")):
                self.assertEqual(valores[k]["valor"], ref[llave])
                self.assertNotIn("DE", valores[k])
            self.assertNotIn("PaCO2", valores)
        self.assertTrue(self.leccion.clase(self.mitad(19)).regreso)
        for i in (16, 20):
            z = self.leccion.clase(self.t[i])
            self.assertTrue(z.modelo)
            self.assertEqual(self.leccion.presiones(z), self.leccion.tomas[0])
            self.assertEqual(z.reloj, 0.)
        self.assertGreater(self.leccion.clase(self.t[21]).reloj, 0.)
        self.assertEqual(self.leccion.clase(self.t[22]).reloj, self.t[22]-self.t[20])
        self.assertFalse(self.leccion.clase(self.t[22]).modelo)
        for j, i in enumerate((8, 22, 28, 29)):
            valores = self.leccion.lectura(self.leccion.clase(self.mitad(i)))["calculo"]
            for k in ab.CAMPOS:
                self.assertEqual(valores[k]["valor"], self.filas[j][k]["media"])
                self.assertEqual(valores[k]["DE"], self.filas[j][k]["DE"])
                self.assertEqual(valores[k]["unidad"], "mmHg" if k == "PaCO2" else "cmH2O")
            self.assertNotIn("DE", valores[ab.SALTO])

    def test_explorar_y_reanudar_las_32_frases(self):
        for i, fila in enumerate(self.pasos):
            for p in fila["puntos"]:
                for voz in (False, True):
                    m = ab.Mesa(self.leccion, p["tiempo_s"], voz)
                    previo = m.vista()
                    m.mando("op.red.tomar")
                    self.assertTrue(m.pausa and m.libre and not m.voz)
                    self.assertFalse(m.z.regreso)
                    self.assertEqual(m.z.vista, p["u_manual"])
                    if i != 31:
                        self.assertEqual(m.z.vista, p["u_guia"])
                        self.assertEqual(m.z.clave, p["estado"])
                    else:
                        self.assertTrue(m.z.modelo)
                        self.assertAlmostEqual(m.z.mezcla, self.leccion.parte)
                        self.assertEqual(m.z.clave, "reparto")
                    m.mando("op.red.pausa")
                    m.avanzar(1.)
                    self.assertEqual(m.s, p["tiempo_s"])
                    m.mando("op.red.tomar")
                    self.assertEqual(m.vista(), previo)

    def test_ensayo_manual_mismo_pico_y_mezcla(self):
        m = ab.Mesa(self.leccion, self.t[31])
        m.mando("op.red.tomar")
        self.assertEqual(m.z.plano, 3)
        self.assertEqual(m.z.vista, .61)
        p1, meseta1 = self.leccion.tomas[0]
        p2, meseta2 = self.leccion.tomas[1]
        self.assertEqual(self.leccion.presiones(m.z), (p2, meseta2))
        for proporcion in range(101):
            f = proporcion/100.
            m.mando(f"op.var.mezcla={f}")
            p, meseta = self.leccion.presiones(m.z)
            self.assertEqual(p, p2)
            self.assertAlmostEqual(meseta, meseta1+(p2-p1)*f)
            self.assertAlmostEqual(m.z.carga, f)
            self.assertFalse(m.vista()["lectura"]["panel"]["con_DE"])
            self.assertNotIn("PaCO2", m.vista()["lectura"]["calculo"])
        m.mando("op.gas.aire")
        self.assertEqual(m.z.mezcla, 0.)
        m.mando("op.gas.carga")
        self.assertEqual(m.z.mezcla, 1.)
        m.mando("op.gas.comparar")
        self.assertAlmostEqual(m.z.mezcla, (meseta2-meseta1)/(p2-p1))
        m.mando("op.red.volver")
        m.avanzar(1.)
        self.assertEqual(m.z.aumento, .5)
        self.assertTrue(m.z.regreso)
        m.avanzar(1.)
        self.assertEqual(self.leccion.presiones(m.z), self.leccion.tomas[0])
        self.assertTrue(m.z.modelo and m.pausa)
        self.assertEqual((m.z.aumento, m.z.carga, m.z.reloj), (0., 0., 0.))

    def test_tomas_y_carga_en_pausa(self):
        m = ab.Mesa(self.leccion, self.t[8])
        m.mando("op.gas.toma.1")
        self.assertEqual((m.z.toma, m.z.plano, m.z.vista), (1, 4, .54))
        self.assertEqual(m.z.carga, 0.)
        self.assertEqual(self.leccion.presiones(m.z), self.leccion.tomas[1])
        m.avanzar(.36)
        self.assertAlmostEqual(m.z.carga, .5)
        self.assertEqual(m.z.reloj, self.t[8])
        m.avanzar(.36)
        self.assertEqual(m.z.carga, 1.)
        m.mando("op.red.anterior")
        m.mando("op.red.anterior")
        self.assertEqual(m.z.toma, 3)
        m.mando("op.red.siguiente")
        self.assertEqual(m.z.toma, 0)
        m.mando("op.gas.toma.2")
        m.mando("op.red.volver")
        m.avanzar(1.5)
        self.assertEqual(m.z.toma, 2)
        m.avanzar(.5)
        self.assertEqual(m.z.toma, 0)
        self.assertEqual(m.z.reloj, 0.)
        self.assertTrue(m.pausa)


    def test_fuentes_pausa_y_retorno(self):
        for desde_libre in (True, False):
            for voz in (True, False):
                m = ab.Mesa(self.leccion, self.mitad(18), voz)
                if desde_libre:
                    m.mando("op.red.tomar")
                    m.mando("op.red.pausa")
                antes = m.vista()
                m.mando("op.gas.fuentes")
                self.assertTrue(m.fuentes and not m.voz)
                m.mando("op.gas.toma.1")
                m.avanzar(2.0)
                for i in range(4):
                    m.mando("op.gas.enlace."+str(i))
                    self.assertEqual(m.copiado, self.a["manual"]["enlaces"][i]["url"])
                m.mando("op.volver")
                self.assertFalse(m.fuentes)
                self.assertEqual(m.vista(), antes)
                m.mando("op.red.cerrar")
                self.assertEqual(m.vista()["estado_visita"], "cerrada")
        self.assertIn("cifra fijada", self.a["manual"]["guardado"])
        m = ab.Mesa(self.leccion, self.t[-1])
        m.mando("op.red.pausa")
        self.assertEqual(m.s, 0.)
        self.assertTrue(m.voz)
        m.mando("op.red.anterior")
        self.assertEqual(m.z.indice, 0)
        m.mando("op.red.siguiente")
        self.assertEqual(m.z.indice, 1)
        m.mando("op.red.tomar")
        m.mando("op.var.guia=0.52")
        self.assertFalse(m.libre)
        self.assertAlmostEqual(m.s, .52*self.t[-1])
        m.mando("op.red.volver")
        self.assertEqual(m.z.indice, 0)

    def test_lectura_de_las_quince_cifras(self):
        self.assertEqual(self.mapa, puntero.contrato(g.archivo, self.celdas))
        self.assertEqual([len(x["flechas"]) for x in self.mapa["redes"]], [17, 16, 16, 15])
        for modo in puntero.MODOS:
            manual = g.vista_manual(modo, [], .19)
            salidas = manual["salidas"]
            copia = deepcopy(manual)
            for falta in (False, True):
                for i, c in enumerate(self.celdas):
                    r = puntero.consultar(self.mapa, self.celdas, manual, self.constantes, c["id"], falta)
                    self.assertEqual(r["indice"], i)
                    self.assertEqual(r["fijar"], "op.red.cifra."+str(i))
                    self.assertEqual(r["soltar"], "op.red.soltar")
                    self.assertEqual(r["plano"], c["foco"])
                    self.assertEqual(r["vista_equivalente"], c["vista"])
                    self.assertTrue(r["significado"] and r["limite"])
                    self.assertFalse(set(r["antecedentes"]) & set(r["consecuencias"]))
                    self.assertEqual(r["valor"] is None, i == 11 and falta)
                    if i == 11:
                        self.assertEqual(r["celda"][0]["valor"], None if falta else salidas["media_puente"])
                        self.assertEqual("media_puente" in r["antecedentes"], not falta)
                    if i == 6:
                        self.assertEqual("sensor" in r["consecuencias"], not falta)
                    if i == 13:
                        self.assertAlmostEqual(r["valor"], salidas["gc"]*10.*salidas["cao2"], delta=2.e-6)
                    if i in (4, 9, 14):
                        self.assertEqual(r["resultado"], "rvp" if modo == "F6" else "papm")
                        a, b, d = [op["valor"] for op in r["operandos"]]
                        self.assertAlmostEqual(r["valor"], (a-b)/d if modo == "F6" else a+b*d, delta=2.e-8)
                        if modo == "F6":
                            self.assertEqual([op["id"] for op in r["operandos"]], ["papm","pai","flujo_pulmonar"])
                            self.assertEqual(r["unidad"], "mmHg·min/L")
                        else:
                            self.assertEqual([op["id"] for op in r["operandos"]], ["pai","gc","rvp"])
                        if i == 9:
                            self.assertEqual("papm" in r["antecedentes"], modo == "F6")
                            self.assertEqual("papm" in r["consecuencias"], modo == "F5")
            self.assertEqual(manual, copia)

    def test_celdas_fijas_y_limites_con_teclado(self):
        self.assertEqual(puntero.desplazar(-1, 1, 0), 0)
        for i, cifra in enumerate(self.mapa["cifras"]):
            columna, fila = divmod(i, 5)
            dest = cifra["mover"]
            self.assertEqual(dest["arriba"], i-1 if fila else i)
            self.assertEqual(dest["abajo"], i+1 if fila < 4 else i)
            self.assertEqual(dest["izquierda"], i-5 if columna else i)
            self.assertEqual(dest["derecha"], i+5 if columna < 2 else i)
            self.assertEqual(cifra["id"], self.celdas[i]["id"])
            self.assertEqual(cifra["plano"], self.celdas[i]["foco"])
        self.assertEqual(self.mapa["seleccion"]["primera"], 0)
        self.assertEqual(self.mapa["seleccion"]["soltar"], "op.red.soltar")

    def test_grafo_de_lectura_y_datos_calculados(self):
        for red in self.mapa["redes"]:
            enlaces = {(f["de"], f["a"]) for f in red["flechas"]}
            self.assertEqual(len(enlaces), len(red["flechas"]))
            self.assertEqual(("media_puente", "sensor") in enlaces, not red["falta_registro"])
            self.assertIn(("media_nativa", "media_region"), enlaces)
            self.assertIn(("media_puente", "media_region"), enlaces)
            self.assertEqual(("gc", "papm") in enlaces, red["modo"] == "F5")
            self.assertEqual(("papm", "condiciones_pulmonares") in enlaces, red["modo"] == "F6")
            self.assertEqual(("condiciones_pulmonares", "papm") in enlaces, red["modo"] == "F5")
            self.assertEqual(sum(1 for f in red["flechas"] if f["auxiliar"]), 2)
        hechos = set()
        for bloque in self.a["calculo"]["bloques"]:
            self.assertLessEqual(set(bloque["depende"]), hechos)
            self.assertNotIn(bloque["id"], hechos)
            if bloque["id"] == "gasometria":
                self.assertEqual(bloque["depende"], ["registro"])
            hechos.add(bloque["id"])

    def test_rechazar_datos_fuera_de_contrato(self):
        esquema = g.leer(g.ESQUEMA)
        sub = dict(esquema["$defs"]["abdomen"])
        sub["$defs"] = esquema["$defs"]
        for cambio in (
            lambda a: a.update(provisional=True),
            lambda a: a["pasos"].pop(),
            lambda a: a["estados"][0].update(media=0),
            lambda a: a["estados"][4].update(min_desde_evento=10),
            lambda a: a["pasos"][11]["salida"].update(visibles=["PIP","Pplateau"]),
            lambda a: a["pasos"][30]["salida"].update(panel="medias_via_aerea"),
            lambda a: a["pasos"][17]["puntos"][1]["panel"].update(con_DE=["PIP"]),
            lambda a: a["pasos"][18]["salida"].update(transferencia=["papm"]),
            lambda a: a["pasos"][27]["cambios"][1].update(hasta=.5),
        ):
            alterado = deepcopy(self.a)
            cambio(alterado)
            with self.assertRaises(ValueError):
                g.validar_forma(alterado, sub)
        for cambio in (
            lambda a: a["pasos"][16].update(inicio_s=0.),
            lambda a: a["pasos"][23]["puntos"][1].update(estado="T1"),
            lambda a: a["pasos"][31]["puntos"][1].update(estado_manual="T2"),
            lambda a: a["estados"][0].update(registro=a["estados"][1]["registro"]),
            lambda a: a["calculo"]["bloques"][0].update(depende=["pantalla"]),
            lambda a: a["fuentes"][0].update(sha256="0"*64),
        ):
            alterado = deepcopy(self.a)
            cambio(alterado)
            with self.assertRaises(ValueError):
                ab.validar(alterado, self.leccion)
        for mando in ("op.var.mezcla=-.001", "op.var.mezcla=nan", "op.var.guia=2",
                      "op.gas.toma.4", "op.var.perdida=0.3"):
            with self.assertRaises(ValueError):
                ab.manual(self.leccion, None, [("accion", mando)])
        for i in (-1,32):
            with self.assertRaises(ValueError):
                ab.consultar_frase(self.leccion, i)

    def test_consultas_en_proceso_aislado(self):
        def consulta(*args):
            proceso = subprocess.run([sys.executable, "-I", "-B", str(g.AQUI/"generar.py"), *args],
                                     cwd=g.AQUI, capture_output=True, timeout=60)
            self.assertEqual(proceso.returncode, 0, proceso.stderr.decode("utf8","replace"))
            return json.loads(proceso.stdout)
        r = consulta("--abdomen", "21")
        self.assertEqual(r["frase"], self.pasos[21])
        self.assertEqual({x["id"] for x in r["estados"]},
                         {"T1","T2","cambio_de_meseta","cambio_bajo_flujo"})
        r = consulta("--instante-abdomen", str(self.t[11]))
        self.assertEqual(set(r["guia"]["lectura"]["cifras_en_panel"]), {"PIP"})
        self.assertEqual(set(r["al_tomar_control"]["lectura"]["cifras_en_panel"]), set(ab.CAMPOS))
        r = consulta("--manual","F7","--accion","op.gas.aire","--barra","op.var.mezcla=0.5",
                     "--accion","op.red.volver","--avanzar","1")
        self.assertEqual((r["lectura"]["mezcla"],r["lectura"]["aumento"]), (.5,.5))
        r = consulta("--manual","F6","--cifra","9","--barra","op.var.perdida=0.5")
        self.assertEqual(r["lectura"]["valor"],r["salidas"]["rvp"])
        r = consulta("--manual","F5","--cifra","sensor","--sin-registro")
        self.assertIsNone(r["lectura"]["valor"])
        self.assertIsNotNone(r["salidas"]["media_puente"])


if __name__ == "__main__":
    unittest.main(verbosity=2)
