"""Pruebas del ejemplo y de los fallos de transcripción sin modificar el artículo ni escribir en disco."""
from __future__ import annotations

import json
import sys
import unittest
import xml.etree.ElementTree as ET
from decimal import Decimal as D

sys.dont_write_bytecode = True
import verificar as v
import cotejar_motor as motor


class GrupoC(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tabla = v.TABLA.read_text("utf-8-sig")
        cls.filas = v.transcribir(cls.tabla)
        cls.doc = v.revisar()
        cls.ejemplo = cls.doc["ejemplo_idealizado"]

    def test_exportacion(self):
        self.assertEqual(v.serializar(self.doc), v.SALIDA.read_text("utf8"))
        self.assertEqual(json.loads(v.SALIDA.read_text("utf8"))["modo"], "F7")
        self.assertEqual(self.doc["estudio"]["n"], 30)
        self.assertEqual(self.doc["estudio"]["grupo"], "C")
        self.assertEqual([x["min_desde_evento"] for x in self.filas], [10,10,5,15])
        self.assertEqual([x["evento"] for x in self.filas], ["inducción", "insuflación", "desinsuflación", "desinsuflación"])
        self.assertNotIn(str(v.AQUI), v.serializar(self.doc))

    def test_unidades_y_dispersion(self):
        variables = self.doc["estudio"]["variables"]
        self.assertEqual(variables["PIP"]["unidad"], "cmH2O")
        self.assertEqual(variables["Pplateau"]["unidad"], "cmH2O")
        self.assertEqual(variables["PaCO2"]["unidad"], "mmHg")
        for x in self.filas:
            for k in ("PIP", "Pplateau", "PaCO2"):
                self.assertEqual(set(x[k]), {"media", "DE"})
        for bloque in ("calculo_descriptivo", "ejemplo_idealizado"):
            self.assertNotIn('"DE"', v.serializar(self.doc[bloque]))

    def test_cambios_decimales_sin_redondeo_binario(self):
        esperado = [
            ("3.7", "0.0", "0.0", "0.0", "0.0"),
            ("4.2", "4.1", "3.6", "3.8", "0.5"),
            ("3.2", "-1.7", "-1.2", "1.9", "-0.5"),
            ("3.2", "-1.2", "-0.7", "-0.4", "-0.5")
        ]
        cambios = self.doc["calculo_descriptivo"]["datos_derivados"]
        self.assertEqual(len(cambios), 4)
        for registro, exp in zip(cambios, esperado):
            frente = registro["frente_T1"]
            actual = (registro["pico_menos_meseta_cmH2O"], frente["PIP_cmH2O"], frente["Pplateau_cmH2O"],
                      frente["PaCO2_mmHg"], frente["pico_menos_meseta_cmH2O"])
            self.assertEqual(actual, tuple(map(D,exp)))

    def test_dos_extremos_y_un_contraste(self):
        a, b = self.ejemplo["extremos_simulados"]
        for e in (a,b):
            self.assertEqual(e["pico"], D("30.3"))
            self.assertEqual(e["pico"], e["meseta"] + e["componente_bajo_flujo"])
            self.assertEqual(e["diferencia_frente_T1"]["pico"], D("4.1"))
            self.assertEqual(e["diferencia_frente_T2"]["pico"], D("0.0"))
            self.assertNotIn("PaCO2", e)
        self.assertEqual((a["meseta"],a["componente_bajo_flujo"]), (D("22.5"),D("7.8")))
        self.assertEqual((b["meseta"],b["componente_bajo_flujo"]), (D("26.6"),D("3.7")))
        t2 = self.ejemplo["contraste_T2"]
        self.assertEqual(t2,dict(pico=D("30.3"),meseta=D("26.1"),pico_menos_meseta=D("4.2")))
        self.assertTrue(a["meseta"] < t2["meseta"] < b["meseta"])
        self.assertTrue(a["componente_bajo_flujo"] > t2["pico_menos_meseta"] > b["componente_bajo_flujo"])

    def test_rechaza_tablas_incompatibles(self):
        for a,b in (("T2,insuflación,10","T2,insuflación,15"),(",C,30,",",R,30,"),
                    ("PaCO2_DE_mmHg","PaCO2_DE_cmH2O"),("4.5","-4.5"),("26.2","22.0")):
            with self.assertRaises(ValueError):
                v.transcribir(self.tabla.replace(a,b,1))

    @unittest.skipUnless(v.XML_LOCAL.is_file(), "La revisión JATS requiere el artículo local")
    def test_articulo_y_deteccion_de_erratas(self):
        raiz = ET.parse(v.XML_LOCAL).getroot()
        self.assertEqual(v.contrastar_xml(raiz, self.filas), 24)
        self.assertEqual(v.revisar(v.XML_LOCAL), self.doc)
        for original, cambio in (("26.1","26.6"),("5.6","3.7"),("44.6","44.1"),("4.8","3.4")):
            with self.assertRaisesRegex(ValueError,"Difiere el XML"):
                v.contrastar_xml(raiz, v.transcribir(self.tabla.replace(original,cambio,1)))
        cabecera = raiz.find('.//table-wrap[@id="Tab3"]/table/thead/tr/th[3]')
        cabecera.text = "T3"
        with self.assertRaisesRegex(ValueError, "Cabecera temporal"):
            v.contrastar_xml(raiz, self.filas)


class Leccion(unittest.TestCase):
    def test_muestras_cuadros_y_momentos(self):
        reloj=motor.leer(motor.RELOJ)
        fichas=reloj["frases"]
        self.assertEqual((len(fichas),reloj["reloj"]["cuadros"],reloj["reloj"]["duracion_s"]),(32,7893,328.875))
        self.assertEqual((fichas[-1]["cuadro_fin"],fichas[-1]["muestra_fin"]),(7893,7893000))
        for i,z in enumerate(fichas):
            self.assertEqual((z["indice"],z["numero"],z["plano"]),(i,i+1,motor.PLANOS[i]))
            self.assertEqual(z["inicio_s"],z["muestra_inicio"]/24000.)
            self.assertEqual(z["cuadro_inicio"],(z["muestra_inicio"]+999)//1000)
            if i>0:
                self.assertEqual(z["inicio_s"],fichas[i-1]["fin_s"])
                self.assertEqual(z["cuadro_inicio"],fichas[i-1]["cuadro_fin"])
            for p in z["puntos"].values():
                self.assertAlmostEqual(p["pico_cmH2O"]-p["meseta_cmH2O"],p["separacion_cmH2O"],delta=2.e-9)
                self.assertEqual(p["origen"], "simulacion" if 16<=i<=21 else "media")
                self.assertEqual(p["toma"] is None, 16<=i<=21)
        for i,antes,despues in ((10,"T1","T2"),(27,"T2","T3")):
            self.assertEqual(fichas[i]["puntos"]["inicio"]["toma"],antes)
            self.assertEqual(fichas[i]["puntos"]["limite"]["toma"],despues)
        self.assertEqual(fichas[29]["puntos"]["inicio"]["toma"],"T4")
        self.assertEqual(fichas[31]["puntos"]["inicio"]["toma"],"T2")

    def test_ensayo_y_vuelta(self):
        fichas=motor.leer(motor.RELOJ)["frases"]
        for i,p,m in ((15,26.2,22.5),(17,30.3,22.5),(19,26.2,22.5),(20,30.3,26.6),(22,30.3,26.1)):
            punto=fichas[i]["puntos"]["limite"]
            self.assertEqual((punto["pico_cmH2O"],punto["meseta_cmH2O"]),(p,m))
        self.assertEqual(fichas[19]["puntos"]["limite"]["reloj_visual_s"],0.)
        for i in range(1,32):
            previo=fichas[i-1]["puntos"]["limite"]
            actual=fichas[i]["puntos"]["inicio"]
            self.assertEqual(previo["carga_ilustrativa"],actual["carga_ilustrativa"])
            if i!=16:
                self.assertAlmostEqual(previo["fase_visual"],actual["fase_visual"],delta=1.e-8)

    def test_proyecto_si_esta_disponible(self):
        try:
            docs,activos,_=motor.ubicaciones()
        except ValueError:
            self.skipTest("Se requiere un proyecto completo para el cotejo de pauta")
        doc=motor.leer(activos/"operacion/abdomen.json")
        guion=motor.pauta(docs/"abdomen.py")
        motor.numeros_guion(guion)
        for cambio in ({"provisional":True},{"inicio":[0.]*32},{"frames":7892},{"focos":[0]*32}):
            with self.assertRaises(ValueError):
                motor.tiempos({**doc, **cambio},guion)
        informe,_,n,_=motor.comprobar()
        self.assertEqual(informe,motor.leer(motor.RELOJ))
        self.assertEqual(n,8053)


if __name__ == "__main__":
    unittest.main(verbosity=2)
