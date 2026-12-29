"""Pruebas en memoria. --traslado verifica además la otra distribución en una copia temporal."""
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
import generar as g
import calculo_docente as modelo
import practica_docente as guia
import vinculo_docente as vinculo
from pruebas_abdomen import PruebasAbdomen
from pruebas_comparacion import PruebasComparacion
import integrar_contrato

TRASLADO = "--traslado" in sys.argv
if TRASLADO:
    sys.argv.remove("--traslado")


class Contrato(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.doc = g.preparar()
        cls.por = {x["id"]: x for x in cls.doc["pasos"]}
        cls.clase = g.leer(g.ACTIVOS / "laboratorio.json")
        cls.t = guia.tiempos(cls.clase)
        cls.lab = cls.doc["practica"]
        cls.filas = cls.lab["pasos"]
        cls.estados = {x["id"]: x for x in cls.lab["estados"]}
        cls.v = cls.doc["vinculo"]
        cls.clase6 = g.leer(g.archivo(vinculo.CLASE))
        cls.t6 = vinculo.tiempos(cls.clase6)
        cls.filas6 = cls.v["pasos"]
        cls.estados6 = {x["id"]: x for x in cls.v["estados"]}

    def test_reproduccion_independiente_del_reloj(self):
        self.assertEqual(g.DESTINO.read_text("utf8"), g.serializar(self.doc))
        r, guion, archivos = g.cargar()
        r["provisional"] = not r["provisional"]
        for n in r["nodos"]:
            n.pop("inicio", None)
            n.pop("duracion", None)
            n.pop("marcas", None)
        self.assertEqual(g.generar(r, guion, archivos), self.doc)
        r["nodos"][0]["limite"] = "Texto ajeno al guion"
        with self.assertRaisesRegex(ValueError, "cuerpo.limite"):
            g.generar(r, guion, archivos)

    def test_diez_entradas_y_regresos(self):
        nav = self.doc["navegacion"]
        def visitar(id_):
            ruta = []
            while id_:
                self.assertNotIn(id_, ruta)
                ruta.append(id_)
                id_ = self.por[id_]["navegacion"]["siguiente"]
            return ruta
        self.assertEqual(visitar("cuerpo"), nav["principal"])
        self.assertEqual([len(d["pasos"]) for d in nav["desvios"]], [1, 1, 1, 1, 1, 1, 2, 2, 6, 3])
        for d in nav["desvios"]:
            paso = self.por[d["desde"]]["navegacion"]
            self.assertIn(d["abrir"], [b["abrir"] for b in paso["opciones"]])
            self.assertEqual(visitar(d["entrada"]), d["pasos"])
            for i in d["pasos"]:
                self.assertEqual(self.por[i]["estado_guardado"]["sin_historial"], d["desde"])
            self.assertEqual(self.por[d["pasos"][-1]]["navegacion"]["al_terminar"], "volver")
            self.assertEqual(d["continuar"], paso["siguiente"])

    def test_fuentes_y_casos(self):
        self.assertFalse([m["archivo"] for m in self.doc["medios"] if not m["nodos"]])
        self.assertNotIn("gong_02.png", [m["archivo"] for m in self.doc["medios"]])
        for i in ("inversion", "relectura"):
            self.assertEqual(self.por[i]["observacion"]["medios"], ["gong_01.png", "gong_04.png"])
        self.assertEqual(self.por["nitrato"]["observacion"]["medios"], ["Vyas3.jpg", "Vyas4.jpg"])
        self.assertEqual(self.por["reevaluacion"]["observacion"]["medios"], ["Vyas2.jpg"])
        self.assertEqual(self.por["ventana"]["observacion"]["sujeto"], "Jan")
        self.assertEqual(self.por["segmento"]["observacion"]["medios"], [])
        self.assertEqual(self.por["moleculas"]["observacion"]["tipo"], "mixta")
        self.assertEqual(self.por["rinon"]["vinculo"]["destino"], "red r_filtro")

    def test_lector_de_los_casos(self):
        cs = self.doc["casos"]
        self.assertEqual(cs["navegacion"]["abrir"], "op.estudio.abrir")
        self.assertEqual(len(cs["accesos"]), 8)
        originales = {n["id"]:n for n in g.cargar()[0]["nodos"]}
        for a in cs["accesos"]:
            k = a["id"]
            paso = originales[k]
            lectura = g.evidencia.consultar(cs, k)
            self.assertEqual(lectura["acceso"], a)
            self.assertEqual(a["comando"], paso["comando"])
            inicial = [0 if k in ("inversion", "reevaluacion") else
                       2 if k in ("relectura", "distension", "nitrato") else 1] * len(paso["frases"])
            if k == "inversion":
                inicial[4] = 1
            if k == "reevaluacion":
                inicial[2:] = [3] * (len(inicial)-2)
            self.assertEqual(a["paso_por_frase"], inicial)
            self.assertEqual(bool(lectura["foto_opcional"]), k in ("inversion", "relectura"))
        foto = cs["fotografia"]
        self.assertEqual((foto["archivo"], foto["pasos_permitidos"]), ("gong_02.png", [2, 3]))
        self.assertTrue(foto["exige_eleccion"])
        self.assertFalse(foto["al_entrar"] or foto["en_pelicula"])
        vyas = cs["imagenes_vyas"]["lector"]
        self.assertEqual([f["archivo"] for f in vyas], ["Vyas2.jpg", "Vyas3.jpg", "Vyas4.jpg", "Vyas2.jpg"])
        self.assertEqual([f["paso"] for f in vyas if f["admite_pared"]], [1, 2])
        self.assertRaises(ValueError, g.evidencia.consultar, cs, "cuerpo")

    def test_registros_por_columna(self):
        filas = self.doc["casos"]["registros"]["lector"]
        self.assertEqual([f["serie"] for f in filas], [0, 2, 1, 3])
        self.assertEqual([f["media_publicada"] for f in filas], [-15, 107, 49, 72])
        self.assertEqual([f["sin_tinta"] for f in filas], [33, 35, 15, 0])
        series = g.leer(g.archivo(g.evidencia.TRAZO))["series"]
        for f in filas:
            serie = series[f["serie"]]
            sin = {k for x,y in serie["columnas_sin_azul"] for k in range(x, y+1)}
            self.assertEqual(len(sin), f["sin_tinta"])
            for k in {0, 378, 756, min(sin, default=0), max(sin, default=756)}:
                r = g.evidencia.columna(g.archivo, f["paso"], k)
                self.assertEqual(r["interpolada"], k in sin)
                self.assertEqual(r["valor_mL_min"], serie["muestras"][k])
                self.assertIsNone(r["tiempo_s"])
        for par in ((-1, 0), (0, 757), (1, -1), (4, 0), (False, 0), (0, .1)):
            self.assertRaises(ValueError, g.evidencia.columna, g.archivo, *par)

    def test_referencias_del_lector(self):
        cs = self.doc["casos"]
        self.assertEqual(len(cs["materiales"]), 9)
        self.assertEqual(len(cs["epigrafes"]), 27)
        for ep in cs["epigrafes"]:
            ficha = g.evidencia.epigrafe(g.archivo, cs, ep["id"])
            self.assertEqual(ficha["epigrafe"], ep)
            self.assertEqual(ficha["material"]["id"], ep["material"])
            self.assertFalse(ficha["acceso_automatico_foto"])
            self.assertTrue(ficha["texto"].strip())
        self.assertRaises(ValueError, g.evidencia.epigrafe, g.archivo, cs, "ninguno")
        h = g.evidencia.consultar(cs, "heparina")
        self.assertIsNone(h["acceso"])
        self.assertEqual([(f["id"], f["copiar"]) for f in self.por["heparina"]["fuentes"][-2:]],
                         [("pdb_1tb6", "op.fuente.3"), ("act_magnetico", "op.fuente.4")])
        self.assertEqual([(v["desde"],v["hasta_excluida"]) for v in h["evidencia"]["vistas"]], [(2,4), (4,7)])
        self.assertTrue(h["evidencia"]["estructura"]["estatica"])
        self.assertIsNone(h["evidencia"]["muestra"]["resultado"])
        for clave, valor in (("al_entrar", True), ("en_pelicula", True), ("exige_eleccion", False)):
            mal = deepcopy(cs)
            mal["fotografia"][clave] = valor
            esquema = g.leer(g.ESQUEMA)
            self.assertRaises(ValueError, g.validar_forma, mal, {"$ref": "#/$defs/casos", "$defs": esquema["$defs"]})

    def test_balance_y_ausencia_de_medicion(self):
        for i in ("lectura", "origen", "competencia", "resistencia", "registro"):
            v = self.por[i]["datos_fisicos"]
            grupos = {x["condicion"] for x in v if x["id"] == "media_puente"}
            for grupo in grupos:
                q = {x["id"]: x["valor"] for x in v if x["condicion"] == grupo}
                self.assertAlmostEqual(q["media_puente"] + q["media_nativa"], q["media_region"], delta=.011)
        hueco = self.por["registro"]["datos_fisicos"][0]
        self.assertEqual((hueco["tipo"], hueco["valor"]), ("desconocido", None))
        self.assertTrue(any(x["id"] == "pi" and x["tipo"] == "indefinido" and x["valor"] is None
                            for x in self.por["origen"]["datos_fisicos"]))

    def test_sistemas_independientes(self):
        def par(i, nombre):
            return [x["valor"] for x in self.por[i]["datos_fisicos"] if x["id"] == nombre]
        self.assertEqual(par("pulmon", "papm"), [15.5, 25.5])
        self.assertEqual(par("rinon", "gradiente"), [80, 67])
        self.assertEqual(par("aporte", "gc"), [5.25, 3.3])
        for gasto, aporte in zip(par("aporte", "gc"), par("aporte", "do2")):
            self.assertAlmostEqual(aporte, gasto * 10 * (1.34*15*.967 + .0031*94), places=4)
        self.assertEqual(self.por["vigilancia"]["entrada"]["sistemica"]["estado"], "desconocido")

    def test_relojes_definitivos_y_fichas(self):
        self.assertEqual(len(self.filas), 33)
        self.assertEqual(len(self.estados), 12)
        self.assertFalse(self.lab["provisional"])
        self.assertEqual(self.lab["reloj"]["cuadros"], 6766)
        self.assertEqual(self.lab["reloj"]["duracion_s"], 6766 / 24.)
        for i, fila in enumerate(self.filas):
            self.assertEqual((fila["indice"], fila["numero"]), (i, i + 1))
            self.assertEqual((fila["inicio_s"], fila["fin_s"]), (self.t[i], self.t[i+1]))
            self.assertEqual([fila["titulo"], fila["pista"]], self.clase["fichas"][i])
            self.assertEqual(fila["locucion"], self.clase["frases"][i])
            self.assertEqual(fila["huella"], self.clase["huellas"][i])
            self.assertEqual(fila["muestra_inicio"] / 24000, self.t[i])
            self.assertEqual(fila["cuadro_inicio"], math.ceil(fila["muestra_inicio"] / 1000))
            if i:
                anterior = self.filas[i-1]
                self.assertEqual(fila["cuadro_inicio"], anterior["cuadro_fin"])
                self.assertEqual(fila["muestra_inicio"], anterior["muestra_fin"])
            self.assertEqual(guia.resolver_instante(self.t, self.t[i])["indice"], i)
            self.assertEqual(guia.resolver_instante(self.t, self.t[i+1] - 1.e-7)["indice"], i)
        self.assertEqual(self.filas[-1]["cuadro_fin"], 6766)
        self.assertEqual(self.filas[-1]["muestra_fin"], 6766000)
        for seg in (-1., math.nan, math.inf, self.t[-1] + 1.):
            with self.assertRaises(ValueError):
                guia.resolver_instante(self.t, seg)
        for rotura in ({"provisional": True}, {"inicio": [0.] * 33}, {"frames": 6765}, {"huellas": []}):
            with self.assertRaises(ValueError):
                guia.tiempos({**self.clase, **rotura})

    def test_focos_y_resaltados(self):
        self.assertEqual([v["foco"] for v in self.doc["conexiones"]["vistas"]], [0, 5, 1, 2, 3, 4])
        self.assertEqual([f["vistas"][0]["foco"] for f in self.filas],
                         [0]*3 + [5]*3 + [1]*6 + [0]*6 + [2]*5 + [3]*3 + [4]*5 + [0]*2)
        self.assertEqual([v["foco"] for v in self.filas[0]["vistas"]], [0, 5])
        for t, k, u in ((2.63, 0, .49), (3.23, 0, .745), (3.83, 5, 0.), (4.41, 5, .245), (4.99, 5, .49)):
            punto = guia.resolver_instante(self.t, t)
            self.assertEqual(punto["foco"], k)
            self.assertAlmostEqual(punto["u_guia"], u)
            self.assertEqual(punto["u_manual"], punto["u_guia"])
        self.assertEqual(self.filas[17]["resaltadas"], ["vs", "gc", "do2"])
        self.assertEqual(self.filas[22]["resaltadas"], ["pai", "condiciones_pulmonares", "papm"])
        for paso, foco in (("registro", 5), ("sensor", 5), ("dos_vias", 0), ("lectura", 0),
                           ("espasmo", 1), ("aporte", 2), ("pulmon", 3), ("rinon", 4)):
            self.assertEqual(self.por[paso]["conexiones"]["panel"], f"op.red.ver.{foco}")

    def test_senal_y_flujo_son_independientes(self):
        s = self.lab["sensor"]
        umbral = s["sin_senal_despues_s"]
        self.assertAlmostEqual(umbral, 30.457848401572058)
        antes, despues, hueco, vuelve = [guia.resolver_instante(self.t, x) for x in
                                       (umbral - 1.e-6, umbral + 1.e-6, s["vuelve_s"] - 1.e-6, s["vuelve_s"])]
        self.assertAlmostEqual(antes["sensor_mL_min"], 35.484119738)
        self.assertEqual(antes["sensor_mL_min"], vuelve["sensor_mL_min"])
        for punto in (despues, hueco):
            self.assertIsNone(punto["sensor_mL_min"])
            self.assertEqual(punto["estado"], antes["estado"])
            self.assertGreater(punto["estado"]["salidas"]["media_puente"], 0.)

    def test_rampas_y_rebobinados(self):
        self.assertEqual([x["indice"] for x in self.filas if x["retorno"]], [13,17,26,31])
        self.assertEqual([x["indice"] for x in self.filas if x["cambios"] and not x["retorno"]], [7,14,20,24,28])
        for i, mando, meta, a, b in (
            (7, "tono", .5/.705, .15, .85), (14, "gn", 1., .15, .85),
            (20, "vs", 50., .08, .63), (24, "pai", 14., .12, .59), (28, "pvc", 16., .08, .69)
        ):
            cambio, = self.filas[i]["cambios"]
            duracion = self.t[i+1] - self.t[i]
            self.assertEqual(cambio["id"], mando)
            self.assertAlmostEqual(cambio["inicio_s"], self.t[i] + a * duracion)
            self.assertAlmostEqual(cambio["fin_s"], self.t[i] + b * duracion)
            self.assertAlmostEqual(cambio["hasta"], meta)
            for x in (0., .25, .5, .75, 1.):
                t = self.t[i] + (a + (b-a) * x) * duracion
                v = guia.resolver_instante(self.t, t)["estado"]["mandos"][mando]
                self.assertAlmostEqual(v, modelo.F5[mando] + (meta - modelo.F5[mando]) * x*x*(3.-2.*x))
            manual = g.vista_manual("F5", [cambio["comando"] + "=" + str(cambio["f_hasta"])], 0.)
            self.assertAlmostEqual(manual["mandos"][mando], meta)
        for i in (13, 17, 26, 31):
            ini, medio, fin = self.filas[i]["puntos"]
            anterior = self.filas[i-1]["puntos"][-1]
            self.assertTrue(.8 <= ini["reloj_s"] < 1.6)
            self.assertAlmostEqual(ini["fase_s"], anterior["fase_s"])
            for a, b, velocidad in zip(ini["viaje"], anterior["viaje"], (1.35, 1.12, 1.35)):
                self.assertAlmostEqual(math.remainder(a - b, .336 / velocidad), 0., delta=2.e-9)
            self.assertTrue(medio["en_retorno"])
            self.assertAlmostEqual(medio["reloj_s"], ini["reloj_s"] / 2.)
            self.assertTrue(fin["comparando_con_ensayo"])
            self.assertEqual((fin["estado"],fin["reloj_s"],fin["viaje"]), ("e0",0.,[0.,0.,0.]))
            self.assertFalse(self.filas[i+1]["puntos"][0]["comparando_con_ensayo"])
        self.assertEqual([x["id"] for x in self.filas[26]["cambios"]], ["vs", "pai"])
        self.assertEqual(self.filas[24]["puntos"][0]["estado"], self.filas[20]["puntos"][-1]["estado"])

    def test_valores_docentes_y_unidades(self):
        def salidas(i):
            return self.estados[self.filas[i]["puntos"][-1]["estado"]]["salidas"]
        for i, puente, nativa, region in ((2,35.5,13.3,48.8), (12,22.5,21.1,43.7), (15,15.4,38.4,53.8)):
            q = salidas(i)
            for k, esperado in (("media_puente", puente), ("media_nativa", nativa), ("media_region", region)):
                self.assertAlmostEqual(q[k], esperado, delta=.05)
        self.assertEqual([salidas(7)[k] for k in ("radio_rel","g_local","gp_efectiva")], [.5,.0625,.4])
        self.assertEqual([salidas(i)["gc"] for i in (19,20,24,26)], [5.25,3.75,3.75,5.25])
        self.assertEqual([salidas(i)["papm"] for i in (19,20,24)], [15.875,13.625,19.625])
        self.assertAlmostEqual(salidas(21)["do2"], 739.80375)
        self.assertEqual([salidas(i)["gradiente"] for i in (27,28,31)], [89.,79.,89.])
        self.assertLess(salidas(28)["media_puente"], salidas(27)["media_puente"])
        for p in self.filas:
            for instante in p["puntos"]:
                m = instante["muestras"]
                self.assertAlmostEqual(m["q_puente"] + m["q_nativa"], m["q_region"], delta=2.e-9)

    def test_f6_entradas_y_resultados(self):
        f6 = self.doc["calculo_f6"]
        self.assertEqual([x["id"] for x in f6["entradas"]], ["perdida","carga","tono","delta","gn","gp"])
        self.assertEqual(f6["acoplamiento"]["retorno"], [])
        self.assertNotIn("rvp", {v["id"] for v in f6["constantes"]})
        for f, previstos in (
            (0., (68.690, 5.152, 94.998, 6.560, 6.701, 17.692, 1016.3, 55.52, 88.44, 35.316)),
            (.5, (65.793, 4.935, 91.050, 6.341, 7.263, 17.790, 973.5, 48.11, 84.71, 34.174)),
            (1., (59.973, 4.498, 83.114, 5.899, 8.410, 18.006, 887.4, 36.72, 77.21, 31.344))
        ):
            manual = g.vista_manual("F6", [f"op.var.perdida={f}"], .19)
            self.assertAlmostEqual(manual["mandos"]["perdida"], f*.58)
            s = manual["salidas"]
            claves = ("vs","gc","pam","pvc","pai","papm","do2","fe","gradiente","media_puente")
            for k, esperado, dec in zip(claves, previstos, (3,3,3,3,3,3,1,2,2,3)):
                self.assertAlmostEqual(s[k], esperado, delta=.5*10**(-dec))
            self.assertAlmostEqual(s["flujo_pulmonar"], s["gc"], delta=1.e-6)
            self.assertAlmostEqual(s["rvp"], (s["papm"]-s["pai"])/s["flujo_pulmonar"], delta=1.e-8)
            self.assertAlmostEqual(s["do2"], 10.*s["gc"]*19.7281, delta=1.e-6)
            self.assertLess(s["deriva"], 1.e-8)
            self.assertLess(s["cierre"], 1.e-8)
        for modo, barra in (("F6","media"),("F6","sistole"),("F6","auricula"),("F6","venosa"),
                            ("F5","perdida"),("F5","carga")):
            with self.assertRaises(ValueError):
                g.vista_manual(modo, ["op.var." + barra + "=0.2"], 0.)

    def test_f6_sentido_unico_y_ondas(self):
        u, s, serie = modelo.resolver({}, True)
        self.assertLess(s["pai"], 8.)
        self.assertEqual(len(serie.onda), 200)
        for mando, valor in (("tono",.6),("gn",1.),("gp",.3),("delta",-30.)):
            _, r, otra = modelo.resolver({mando: valor}, True)
            self.assertNotEqual(r["media_puente"], s["media_puente"])
            for k in ("pam","pvc","vs","pai","papm","flujo_pulmonar","fe","gc","rvp","do2","gradiente"):
                self.assertEqual(r[k], s[k])
            self.assertEqual(otra.onda, serie.onda)
        self.assertNotEqual(modelo.resolver({"carga":1.18}, True)[2].onda, serie.onda)
        self.assertNotEqual(modelo.resolver({"perdida":.29}, True)[2].onda, serie.onda)
        _, vacio, _ = modelo.resolver({"gn":0., "gp":0.}, True)
        self.assertEqual(vacio["media_region"], 0.)
        for k in ("pi", "retrogrado", "diastolica"):
            self.assertIsNone(vacio[k])

    def test_f6_voz_fichas_y_fronteras(self):
        self.assertEqual((self.v["modo"], self.v["acoplar"], self.v["provisional"]), ("F6", True, False))
        self.assertEqual((self.v["capitulo"], self.v["comando"]), ("by_vinculo", "bypass vinculo"))
        self.assertEqual((len(self.filas6), len(self.estados6)), (37, 8))
        self.assertEqual(sum(len(f["puntos"]) for f in self.filas6), 89)
        self.assertEqual((self.v["reloj"]["cuadros"], self.v["reloj"]["duracion_s"]), (8172, 340.5))
        self.assertEqual((self.filas6[-1]["cuadro_fin"], self.filas6[-1]["muestra_fin"]), (8172, 8172000))
        self.assertEqual(self.v["reloj"]["aplicacion"], self.clase6["aplicacion"])
        for i, fila in enumerate(self.filas6):
            self.assertEqual((fila["indice"], fila["numero"]), (i, i + 1))
            self.assertEqual((fila["inicio_s"], fila["fin_s"]), (self.t6[i], self.t6[i+1]))
            self.assertEqual([fila["titulo"], fila["pista"]], self.clase6["fichas"][i])
            self.assertEqual(fila["locucion"], self.clase6["frases"][i])
            self.assertEqual(fila["huella"], self.clase6["huellas"][i])
            self.assertEqual(fila["muestra_inicio"] / 24000, self.t6[i])
            self.assertEqual(fila["cuadro_inicio"], math.ceil(fila["muestra_inicio"] / 1000))
            if i:
                self.assertEqual(fila["cuadro_inicio"], self.filas6[i-1]["cuadro_fin"])
                self.assertEqual(fila["muestra_inicio"], self.filas6[i-1]["muestra_fin"])
            self.assertEqual(vinculo.resolver_instante(self.t6, self.t6[i])["indice"], i)
            self.assertEqual(vinculo.resolver_instante(self.t6, math.nextafter(self.t6[i+1], -math.inf))["indice"], i)
        self.assertEqual(vinculo.resolver_instante(self.t6, self.t6[-1])["indice"], 36)
        for seg in (-1., math.inf, math.nan, math.nextafter(self.t6[-1], math.inf)):
            with self.assertRaises(ValueError):
                vinculo.resolver_instante(self.t6, seg)
        for rotura in ({"provisional": True}, {"inicio": [0.] * 37}, {"frames": 8171},
                       {"huellas": []}, {"focos": [2]*37}, {"fichas": []}):
            with self.assertRaises(ValueError):
                vinculo.tiempos({**self.clase6, **rotura})

    def test_f6_corte_y_resaltados(self):
        cortes = [2, 3, 4, 8, 9, 10, 24]
        self.assertEqual(self.v["corte"]["indices"], cortes)
        self.assertEqual([i for i, f in enumerate(self.filas6) if f["corte"]], cortes)
        self.assertEqual([f["seleccion"] for f in self.filas6], self.clase6["focos"])
        self.assertEqual([f["foco"] for f in self.filas6], [2 if k==6 else k for k in self.clase6["focos"]])
        for i, f in enumerate(self.filas6):
            self.assertEqual(f["vista"], "op.red.corte" if i in cortes else "op.red.ver." + str(f["foco"]))
            for p in f["puntos"]:
                for k in ("vista", "foco", "corte", "seleccion"):
                    self.assertEqual(p[k], f[k])
                self.assertEqual(p["u_guia"], p["u_manual"])
                estado = self.estados6[p["estado"]]
                self.assertEqual(estado["salidas"]["media_puente"], p["sensor_mL_min"])
                if i in cortes:
                    self.assertEqual((p["foco"], p["u_guia"]), (2, .5))
                ids = {x["id"] for x in p["diferencias_visibles"]}
                self.assertFalse(ids & {"sensor", "resta_renal", "condiciones_pulmonares"})
                self.assertEqual(len(ids), len(p["diferencias_visibles"]))
        for i in (7, 30, 35):
            self.assertEqual(self.filas6[i]["resaltadas"], ["media_region", "sensor", "gradiente", "do2", "papm"])
        self.assertEqual(self.filas6[24]["resaltadas"], ["pam", "vs"])
        self.assertEqual(self.filas6[28]["resaltadas"], ["gc", "do2"])
        for i in (20, 21):
            self.assertEqual(self.filas6[i]["resaltadas"], ["pam", "media_puente", "sensor"])
        for i in (22, 23):
            self.assertEqual(self.filas6[i]["resaltadas"], ["pam", "gc"])
        for i in (2, 5, 8, 11, 24, 25):
            antes = self.filas6[i - 1]["puntos"][-1]
            despues = self.filas6[i]["puntos"][0]
            for clave in ("reloj_s", "fase_s", "estado", "volumen_vi_mL", "viaje", "sensor_mL_min", "muestras"):
                self.assertEqual(antes[clave], despues[clave])

    def test_f6_mandos_y_retornos(self):
        medidas = {8: (["perdida"], .08, .82), 23: (["carga"], .08, .79),
                   30: (["perdida", "carga"], .04, .71), 31: (["tono"], .08, .78),
                   35: (["tono"], .03, .69)}
        self.assertEqual([f["indice"] for f in self.filas6 if f["cambios"]], list(medidas))
        self.assertEqual([f["indice"] for f in self.filas6 if f["retorno"]], [30,35])
        for i, (ids, a, z) in medidas.items():
            f = self.filas6[i]
            self.assertEqual([x["id"] for x in f["cambios"]], ids)
            for c in f["cambios"]:
                self.assertEqual((a, z), (c["fraccion_inicio"], c["fraccion_fin"]))
                for fraccion, campo in ((a, "inicio_s"), (z, "fin_s")):
                    self.assertEqual(c[campo], self.t6[i] + (self.t6[i+1] - self.t6[i]) * fraccion)
                for x in (0., .125, .25, .5, .75, .875, 1.):
                    s = c["inicio_s"] + (c["fin_s"] - c["inicio_s"]) * x
                    u = vinculo.movimiento(self.t6, i, s)[0]
                    self.assertAlmostEqual(u[c["id"]], c["desde"] + (c["hasta"] - c["desde"]) * x*x*(3.-2.*x))
            for p in f["puntos"]:
                e = self.estados6[p["estado"]]
                barras = ["op.var." + guia.CONVERSION[k][0] + "=" + str(v) for k, v in e["barras"].items()]
                manual = g.vista_manual("F6", barras, p["reloj_s"])
                for k, valor in e["salidas"].items():
                    self.assertAlmostEqual(manual["salidas"][k], valor, delta=2.e-6)
        for i in (30, 35):
            anterior = self.filas6[i-1]["puntos"][-1]
            ini, _, medio, fin, salida = self.filas6[i]["puntos"]
            self.assertTrue(.8 <= ini["reloj_s"] < 1.6)
            self.assertAlmostEqual(anterior["fase_s"], ini["fase_s"])
            self.assertAlmostEqual(medio["reloj_s"], ini["reloj_s"]/2.)
            self.assertTrue(medio["en_retorno"])
            self.assertEqual((medio["comparando_con_ensayo"], medio["referencia"]), (False, "v0"))
            self.assertEqual((fin["estado"], fin["referencia"], fin["comparando_con_ensayo"]), ("v0", ini["estado"], True))
            self.assertEqual((salida["reloj_s"],salida["viaje"],salida["estado"]), (0., [0.,0.,0.], "v0"))
            siguiente = self.filas6[i+1]["puntos"][0]
            self.assertEqual((siguiente["referencia"], siguiente["diferencias_visibles"]), ("v0", []))
            if i==35:
                for a, b, velocidad in zip(ini["viaje"], anterior["viaje"], (1.35, 1.12, 1.35)):
                    self.assertAlmostEqual(math.remainder(a-b, .336/velocidad), 0., delta=2.e-9)

    def test_f6_medidas_de_la_leccion(self):
        for i, lecturas in ((0, (35.316, 5.152, 55.52, 124, 55)), (8, (31.344, 4.498, 36.72, 163, 103)),
                            (23, (35.448, 4.283, 33.83, 169, 112)), (31, (22.435, 5.152, 55.52, 124, 55))):
            x = self.estados6[self.filas6[i]["puntos"][-1]["estado"]]["salidas"]
            for k, esperado, dec in zip(("media_puente","gc","fe","vtd","vts"), lecturas, (3,3,2,0,0)):
                self.assertAlmostEqual(x[k], esperado, delta=.5*10**(-dec))
        a = self.estados6[self.filas6[0]["puntos"][0]["estado"]]
        b = self.estados6[self.filas6[31]["puntos"][-1]["estado"]]
        self.assertEqual(b["salidas"]["radio_rel"], .5)
        self.assertEqual(b["salidas"]["gp_efectiva"], .4)
        self.assertEqual(b["curva_vi_mL"], a["curva_vi_mL"])
        self.assertNotEqual(b["salidas"]["media_puente"], a["salidas"]["media_puente"])
        diferencias = {x["id"]:x["cambio"] for x in self.filas6[31]["puntos"][-1]["diferencias_visibles"]}
        self.assertEqual(diferencias["radio_rel"], -50.)
        cambios = self.filas6[23]["puntos"][-1]["diferencias_visibles"]
        delta = next(c["cambio"] for c in cambios if c["id"]=="media_puente")
        self.assertAlmostEqual(delta, .132226606, delta=1.e-9)
        self.assertEqual(next(c["cambio"] for c in self.filas6[30]["puntos"][-1]["diferencias_visibles"]
                              if c["id"]=="media_puente"), -delta)

    def test_f6_volumen_y_fase(self):
        for e in self.estados6.values():
            q, curva = e["salidas"], e["curva_vi_mL"]
            self.assertEqual(len(curva), 200)
            self.assertAlmostEqual(q["vtd"] - q["vts"], q["vs"], delta=1.e-7)
            self.assertAlmostEqual(100.*q["vs"]/q["vtd"], q["fe"], delta=1.e-7)
            self.assertGreaterEqual(min(curva), q["vts"] - 1.e-9)
            self.assertLessEqual(max(curva), q["vtd"] + 1.e-9)
        for f in self.filas6:
            for p in f["puntos"]:
                curva = self.estados6[p["estado"]]["curva_vi_mL"]
                x = p["fase_s"] / .004
                i = int(x)
                valor = curva[i%200] + (x - i) * (curva[(i+1)%200] - curva[i%200])
                self.assertAlmostEqual(valor, p["volumen_vi_mL"], delta=1.e-6)
                self.assertEqual(p["rotulo_vi_mL"], math.floor(valor + .5))

    def test_rechazos(self):
        for rotura in (
            lambda d, n: n["lectura"].update(inicio=[0]),
            lambda d, n: n["mediciones"]["navegacion"].update(siguiente="mediciones"),
            lambda d, n: n["externa"]["estado_guardado"].update(sin_historial="cuerpo"),
            lambda d, n: n["rinon"]["datos_fisicos"][0].update(unidad="L/min"),
            lambda d, n: n["registro"]["datos_fisicos"][0].update(valor=0),
            lambda d, n: n["nitrato"]["observacion"].update(medios=["gong_01.png"]),
            lambda d, n: n["plano"]["escena"]["anclas"][0].update(abrir="op.atlas.2056"),
            lambda d, n: d["calculo"]["bloques"][0].update(lee=["radio_rel"]),
            lambda d, n: next(b for b in d["calculo"]["bloques"] if b["id"] == "bomba")["lee"].append("media_puente"),
            lambda d, n: d["navegacion"]["desvios"][0].update(regreso_directo="via"),
            lambda d, n: n["registro"]["conexiones"].update(panel="op.red.ver.0"),
            lambda d, n: d["calculo_f6"]["acoplamiento"]["retorno"].append("media_puente"),
            lambda d, n: d["calculo_f6"]["bloques"][0]["lee"].append("gn"),
            lambda d, n: d["calculo_f6"]["entradas"][0].update(maximo=1.),
            lambda d, n: d["practica"]["pasos"][3].update(inicio_s=0.),
            lambda d, n: d["practica"]["pasos"][4]["puntos"][0].update(sensor_mL_min=0.),
            lambda d, n: d["practica"]["pasos"][7]["cambios"][0].update(f_hasta=.5),
            lambda d, n: d["practica"]["pasos"][22].update(resaltadas=["pam"]),
            lambda d, n: d["practica"]["pasos"][26].update(retorno=False),
            lambda d, n: d["practica"]["estados"][0]["salidas"].update(gc=0.),
            lambda d, n: d["conexiones"]["celdas"][0].update(foco=5),
            lambda d, n: d["vinculo"].update(acoplar=False),
            lambda d, n: d["vinculo"]["pasos"][8].update(foco=6),
            lambda d, n: d["vinculo"]["pasos"][8].update(vista="op.red.ver.6"),
            lambda d, n: d["vinculo"]["pasos"][23]["cambios"][0].update(f_desde=0.),
            lambda d, n: d["vinculo"]["pasos"][30]["puntos"][2].update(referencia="v4"),
            lambda d, n: d["vinculo"]["pasos"][35]["puntos"][2].update(viaje=[0.,0.,0.]),
            lambda d, n: d["vinculo"]["estados"][0]["curva_vi_mL"].pop(),
            lambda d, n: d["vinculo"]["estados"][0]["salidas"].update(vts=0.),
        ):
            copia = deepcopy(self.doc)
            rotura(copia, {x["id"]: x for x in copia["pasos"]})
            with self.assertRaises(ValueError):
                g.validar(copia)

    def test_dependencias_portables(self):
        rutas = g.rutas()
        self.assertEqual(len(rutas["entradas"]), len(set(rutas["entradas"])))
        for ruta in rutas["entradas"]:
            self.assertFalse(Path(ruta).is_absolute())
            self.assertTrue((g.RAIZ / ruta).is_file(), ruta)
        for texto in (g.serializar(self.doc), g.ESQUEMA.read_text("utf8"), (g.AQUI / "LEEME.md").read_text("utf8")):
            self.assertNotIn(str(g.RAIZ), texto)
            self.assertNotIn(g.RAIZ.as_posix(), texto)
        for enlace in re.findall(r'\]\(([^)]+)\)', (g.AQUI / "LEEME.md").read_text("utf8")):
            if not enlace.startswith(("https://", "#")):
                self.assertTrue((g.AQUI / enlace).is_file(), enlace)

    @unittest.skipUnless(TRASLADO, "Incluí --traslado para comprobar además la distribución alternativa")
    def test_otra_distribucion(self):
        """Copia sólo las dependencias declaradas y genera desde una carpeta ajena."""
        with tempfile.TemporaryDirectory(prefix="copia_", dir=g.AQUI) as carpeta:
            raiz = Path(carpeta).resolve()
            self.assertEqual(raiz.parent, g.AQUI)
            destino = raiz / ("trabajo" if g.PUBLICADO else "proyecto")
            docs = destino if g.PUBLICADO else destino / "Documentacion/Operacion"
            datos = destino / ("activos/operacion" if g.PUBLICADO else "Content/Datos/Astra/operacion")
            contrato = docs / "contrato"
            contrato.mkdir(parents=True)
            for entrada in g.dependencias():
                if entrada.is_relative_to(g.PROYECTO / "calibracion"):
                    copia = docs / entrada.relative_to(g.PROYECTO)
                elif entrada.suffix in (".cpp", ".h", ".inl"):
                    sub = "Source/BodyDesign"
                    if g.PUBLICADO:
                        sub = {"AstraLatido.h": "codigo_base", "AstraCircuitoPuente.h": "circuito"}.get(
                            entrada.name, "motor")
                    copia = destino / sub / entrada.name
                elif entrada.is_relative_to(g.ACTIVOS):
                    copia = datos / entrada.name
                elif entrada.is_relative_to(g.ABDOMEN):
                    copia = docs / "abdomen" / entrada.relative_to(g.ABDOMEN)
                elif entrada.is_relative_to(g.ESTUDIOS):
                    copia = docs / "casos" / entrada.relative_to(g.ESTUDIOS)
                else:
                    copia = docs / entrada.relative_to(g.PROYECTO)
                self.assertTrue(copia.resolve().is_relative_to(raiz))
                copia.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(entrada, copia)
            previstos = list(integrar_contrato.ARCHIVOS)
            self.assertEqual(integrar_contrato.integrar(contrato, analizar=True), previstos)
            self.assertFalse(list(contrato.iterdir()))
            self.assertEqual(integrar_contrato.integrar(contrato), previstos)
            self.assertEqual(integrar_contrato.integrar(contrato), [])
            for nombre in previstos:
                self.assertEqual((g.AQUI / nombre).read_bytes(), (contrato / nombre).read_bytes())
            for enlace in re.findall(r'\]\(([^)]+)\)', (contrato / "LEEME.md").read_text("utf8")):
                if not enlace.startswith(("https://", "#")) and enlace != "pasos.json":
                    self.assertTrue((contrato / enlace).is_file(), enlace)
            env = dict(os.environ, TEMP=str(raiz), TMP=str(raiz), TMPDIR=str(raiz))

            def invocar(*args):
                return subprocess.run([sys.executable, "-I", "-B", str(contrato / "generar.py"), *args],
                                      cwd=raiz, env=env, check=True, timeout=90, stdout=subprocess.PIPE).stdout
            rutas = json.loads(invocar("--rutas"))
            self.assertEqual(rutas["distribucion"], "trabajo" if g.PUBLICADO else "publicacion")
            self.assertEqual(len(rutas["entradas"]), len(g.dependencias()))
            self.assertTrue(all((destino / x).is_file() for x in rutas["entradas"]))
            # Obliga a reconstruir la edición a partir de las dependencias de la otra distribución.
            (contrato / "pasos.json").write_bytes(b"{}")
            invocar()
            self.assertEqual((contrato / "pasos.json").read_bytes(), g.DESTINO.read_bytes())
            visita = json.loads(invocar("--abdomen", "27"))
            self.assertEqual(visita["frase"], self.doc["abdomen"]["pasos"][27])
            libre = json.loads(invocar("--manual", "F7", "--accion", "op.gas.aire"))
            self.assertEqual(libre["lectura"]["estado"], "cambio_bajo_flujo")
            explicacion = json.loads(invocar("--manual", "F6", "--cifra", "9"))
            self.assertEqual(explicacion["lectura"]["resultado"], "rvp")
            self.assertEqual(json.loads(invocar("--caso", "relectura")),
                             g.evidencia.consultar(self.doc["casos"], "relectura"))
            self.assertEqual(json.loads(invocar("--epigrafe", "pdb_1tb6_1")),
                             g.evidencia.epigrafe(g.archivo, self.doc["casos"], "pdb_1tb6_1"))
            self.assertEqual(json.loads(invocar("--columna", "2", "378")),
                             g.evidencia.columna(g.archivo, 2, 378))
            comparacion = json.loads(invocar("--comparar", "externa", "--accion", "op.estudio.variante.2",
                                             "--barra", "op.var.secuencia=0.35", "--accion", "op.estudio.detalle"))
            self.assertEqual(comparacion["ciclo"], self.doc["comparacion"]["resultados"][8])
            self.assertEqual(comparacion["plano"], "Sonda")
            self.assertTrue(comparacion["pausa"])
            narracion = json.loads(invocar("--narrado", "mediciones", "--reloj", "0"))
            self.assertEqual(narracion["condicion"]["indice"],0)
            self.assertFalse(narracion["lector_abierto"])
            # F7 debe fallar si el proyecto trasladado pierde su tabla, sin buscar otra copia.
            fuente = docs / "abdomen/contraste.json"
            original = fuente.read_bytes()
            try:
                fuente.write_bytes(b"{}")
                with self.assertRaises(subprocess.CalledProcessError):
                    subprocess.run([sys.executable, "-I", "-B", str(contrato / "generar.py"), "--abdomen", "27"],
                                   cwd=raiz, env=env, check=True, timeout=60, capture_output=True)
            finally:
                fuente.write_bytes(original)
            self.assertEqual((contrato / "pasos.json").read_bytes(), g.DESTINO.read_bytes())


if __name__ == "__main__":
    if hasattr(sys.stderr, "reconfigure"):
        sys.stderr.reconfigure(encoding="utf-8")
    unittest.main(verbosity=2)
