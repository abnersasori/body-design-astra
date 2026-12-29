"""Controles reproducibles del contraste de cohortes. Sin motor, red ni compilación."""
from __future__ import annotations

import copy
import json
import math
import sys
import unittest
from statistics import fmean

sys.dont_write_bytecode = True
import generar as g
import comparacion_docente as c


class PruebasComparacion(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.relato = g.leer(g.ACTIVOS / "recorrido.json")
        cls.base = g.leer(g.DESTINO)
        cls.doc, cls.ciclos = c.contrato(g.archivo, cls.relato, incluir_ondas=True)
        cls.datos = cls.doc["resultados"]
        cls.esquema = {"$ref":"#/$defs/comparacion", "$defs":g.leer(g.ESQUEMA)["$defs"]}

    def ver(self, etapa, *eventos):
        return c.consultar(g.archivo, self.relato, etapa,
                           tuple(("accion",e) if type(e) is str else e for e in eventos))

    def test_dos_etapas_y_ocho_entradas_de_caso(self):
        self.assertEqual(self.base["comparacion"], self.doc)
        self.assertEqual(len(self.base["pasos"]),45)
        self.assertEqual(len(self.base["casos"]["accesos"]),8)
        accesos = {a["id"] for a in self.base["casos"]["accesos"]}
        self.assertTrue(accesos.isdisjoint(c.INICIO))
        for etapa in c.INICIO:
            self.assertRaises(ValueError, g.evidencia.consultar, self.base["casos"], etapa)
        for etapa in accesos:
            self.assertRaises(ValueError,self.ver,etapa)
        self.assertEqual([n["id"] for n in self.doc["navegacion"]["entradas"]], ["mediciones","externa"])
        self.assertEqual(len(self.doc["tablas"]),7)
        self.assertNotIn("yuan",json.dumps(self.doc).lower())
        self.assertNotIn('"original"',json.dumps(self.doc).lower())
        self.assertEqual([v["modelo"] for v in self.doc["variantes"]],["condiciones","ajuste","transmural"])
        self.assertEqual(set(self.ciclos),{(m,s) for m in c.MODELOS for s in c.DA})

    def test_estadisticos_y_denominadores(self):
        # Transcripción independiente de las tablas clínicas. Los cálculos se obtienen de las ondas.
        esperado = [
            ((30,22,41),(2.1,1.7,2.5),dict(estadistico="media",valor=73,de=6.,n=50)),
            ((20,14,30),(3.,2.2,4.),dict(estadistico="media",valor=73,de=6.5,n=50)),
            ((26,17,36),(2.4,2.,3.1),dict(estadistico="mediana",valor=74,p25=69,p75=78,n=193)),
        ]
        for i, (grupo, (q,pi,df)) in enumerate(zip(self.doc["condiciones"],esperado,strict=True)):
            self.assertEqual(grupo["tabla"],2 if i<2 else 3)
            self.assertEqual(grupo["unidad_muestral"], "personas" if i<2 else "injertos")
            for medida, (v,l,h) in (("Q",q), ("PI",pi)):
                self.assertEqual(grupo["publicado"][medida],
                                 dict(estadistico="mediana",valor=v,p25=l,p75=h,n=50 if i<2 else 212))
            self.assertEqual(grupo["publicado"]["DF"],df)
        pares = self.doc["pares"]
        self.assertEqual(pares["diferencia_de_medianas"],dict(Q=10., PI=-.9))
        self.assertEqual(pares["diferencias_simuladas"][1]["calculado"]["Q"],10.)
        for x in self.doc["condiciones"]:
            etapa = next(z for z in self.base["pasos"] if z["id"]==x["etapa"])
            for m,clave in (("Q","media_puente"),("PI","pi")):
                self.assertIn(x["publicado"][m]["valor"],[p["valor"] for p in etapa["datos_fisicos"]
                              if p["id"]==clave and p["tipo"]=="publicado"])

    @staticmethod
    def areas(q):
        # Segundo método. Introducir como vértices los cruces de cero y los dos límites de fase.
        # El eje del tiempo se mide aquí en muestras, en orden circular.
        fin, principio = 43.5, 113.
        avance, diastole = 0.,0.
        for i,x in enumerate(q):
            y = q[(i+1)%len(q)]
            vertices = [float(i),float(i+1)]
            vertices.extend(t for t in (fin,principio) if i<t<i+1)
            if x*y < 0:
                vertices.append(i-x/(y-x))
            vertices.sort()
            for l,r in zip(vertices,vertices[1:]):
                medio = (l+r)/2
                area = (r-l)*max(0.,x+(y-x)*(medio-i))
                avance += area
                if medio<fin or medio>=principio:
                    diastole += area
        return 100.*diastole/avance

    def test_nueve_resultados_y_seis_ondas(self):
        self.assertEqual(len(self.datos),9)
        self.assertEqual(len({z["ciclo"] for z in self.datos}),6)
        for i,grupo in enumerate(self.doc["condiciones"]):
            for j,modelo in enumerate(self.doc["variantes"]):
                r = self.datos[i*3+j]
                self.assertEqual((r["condicion"],r["variante"]),(i,j))
                serie = self.ciclos[modelo["modelo"],grupo["via_modelo"]]
                q = [p[6] for p in serie]
                calculados = dict(Q=fmean(q),PI=(max(q)-min(q))/fmean(q),DF=self.areas(q))
                for k,y in calculados.items():
                    self.assertAlmostEqual(y,r["calculado"][k],places=8)
                    self.assertAlmostEqual(y-grupo["publicado"][k]["valor"],r["diferencia"][k],places=8)
                self.assertAlmostEqual(r["calculado"]["Q"]+r["nativa_mL_min"],r["lecho_mL_min"],places=8)
                if i==0:
                    self.assertTrue(all(p[7]==0 for p in serie))
                if j==2:
                    self.assertLess(min(q),0)
        for j in range(3):
            for k in ("ciclo","calculado","nativa_mL_min","lecho_mL_min"):
                self.assertEqual(self.datos[3+j][k],self.datos[6+j][k])
            self.assertNotEqual(self.datos[3+j]["diferencia"],self.datos[6+j]["diferencia"])
        for k in ("gp","gn_abierta"):
            self.assertEqual(self.doc["variantes"][1][k],self.doc["variantes"][2][k])
        self.assertGreater(abs(self.datos[7]["diferencia"]["Q"]),abs(self.datos[6]["diferencia"]["Q"]))
        self.assertLess(abs(self.datos[8]["diferencia"]["PI"]),abs(self.datos[7]["diferencia"]["PI"]))
        self.assertGreater(abs(self.datos[8]["diferencia"]["DF"]),abs(self.datos[7]["diferencia"]["DF"]))

    def test_reloj_y_sonda(self):
        reloj = self.doc["reloj"]
        self.assertAlmostEqual(reloj["periodo_s"],60./63)
        self.assertAlmostEqual(reloj["duracion_en_pantalla_s"],360./63)
        for onda in self.ciclos.values():
            self.assertEqual(len(onda),200)
            for i, fila in enumerate(onda):
                t = c.instante(onda,reloj,i/200)
                self.assertEqual((t["indice_izq"],t["fraccion"]),(i,0.))
                self.assertAlmostEqual(t["tiempo_s"],fila[0])
                self.assertAlmostEqual(t["simulacion"]["Q_injerto_mL_min"],fila[6])
                self.assertAlmostEqual(fila[6]+fila[7],fila[8])
            ultimo = c.instante(onda,reloj,199.5/200)
            self.assertEqual(ultimo["indice_der"],0)
            self.assertAlmostEqual(ultimo["simulacion"]["Q_injerto_mL_min"],.5*(onda[-1][6]+onda[0][6]))
            self.assertEqual(c.instante(onda,reloj,1.)["simulacion"],c.instante(onda,reloj,0.)["simulacion"])
        for u,fase in ((.21749,"diástole"),(.2175,"sístole"),(.56499,"sístole"),(.565,"diástole")):
            self.assertEqual(c.instante(onda,reloj,u)["momento"],fase)

    def test_lectura_alterna_y_reinicio(self):
        for etapa,inicial in (("mediciones",1),("externa",2)):
            z=self.ver(etapa)
            self.assertEqual((z["condicion"]["indice"],z["variante"]["indice"],z["plano"]),(inicial,1,"Dos vías"))
            self.assertFalse(z["pausa"])
            self.assertEqual(z["instante"]["tiempo_s"],0)
            avance=("avanzar",1.)
            ids=["op.estudio.siguiente","op.estudio.detalle","op.estudio.variante.2"]
            y=self.ver(etapa,avance,*ids)
            self.assertEqual((y["condicion"]["indice"],y["variante"]["indice"],y["plano"]),((inicial+1)%3,2,"Sonda"))
            self.assertFalse(y["pausa"])
            self.assertAlmostEqual(y["instante"]["tiempo_s"],1/6)
            sec=[*ids,("barra","op.var.secuencia=0.25"),avance,"op.estudio.anterior","op.estudio.variante.0"]
            x=self.ver(etapa,*sec)
            self.assertEqual(x["condicion"]["indice"],inicial)
            self.assertTrue(x["pausa"])
            self.assertAlmostEqual(x["instante"]["fase"],.25)
            b=self.ver(etapa,*sec,"op.estudio.pausa",("avanzar",360/63))
            self.assertAlmostEqual(b["instante"]["fase"],.25)
            r=self.ver(etapa,*sec,"op.estudio.volver",avance)
            self.assertEqual(r,dict(z,pausa=True))
            for accion, destino in (("salir","instante_guardado"),("red","F5")):
                d=self.ver(etapa,*sec,"op.estudio."+accion)
                self.assertFalse(d["abierto"] or d["manda_datos_al_laboratorio"])
                self.assertEqual(d["destino"],destino)
        for i in range(3):
            for j in range(3):
                z = self.ver("mediciones","op.estudio.paso."+str(i),"op.estudio.variante."+str(j),"op.estudio.copiar")
                self.assertEqual(z["ciclo"],self.datos[3*i+j])
                self.assertEqual(z["doi_solicitado"],z["condicion"]["url"])

    def test_rechazar_otros_ensayos_y_datos_incoherentes(self):
        for orden in ("op.estudio.foto","op.estudio.pared","op.estudio.paso.3","op.estudio.variante.3",
                      ("barra","op.var.perdida=0.5"),("barra","op.var.secuencia=1.01"),("barra","op.var.secuencia=nan"),
                      ("avanzar",-1.),("avanzar",math.inf)):
            self.assertRaises(ValueError,self.ver,"externa",orden)
        self.assertRaises(ValueError,self.ver,"externa","op.estudio.salir","op.estudio.detalle")
        for cambio in (
            lambda z:z["condiciones"][2]["publicado"]["DF"].update(n=212),
            lambda z:z["condiciones"][0]["publicado"]["DF"].update(estadistico="mediana"),
            lambda z:z["variantes"][2].update(transmural=False),
            lambda z:z["reloj"].update(fc_latidos_min=75),
            lambda z:z["resultados"].pop(),
        ):
            mod=copy.deepcopy(self.doc)
            cambio(mod)
            self.assertRaises(ValueError,g.validar_forma,mod,self.esquema)
        for fila,col in ((0,0),(1,6),(88,8),(199,4)):
            onda=self.ciclos["transmural","abierta"].copy()
            datos=list(onda[fila])
            datos[col]+=.1
            onda[fila]=tuple(datos)
            self.assertRaises(ValueError,c.verificar_ciclo,onda,self.doc["variantes"][2],"abierta")

    def test_medidas_referencia_y_rebobinado(self):
        def ver(*actos):
            return self.ver("externa", "op.estudio.paso.0", "op.estudio.variante.2",
                            ("barra","op.var.secuencia=0.6"), "op.estudio.medida.2", *actos)
        base = ver()
        self.assertEqual(base["medida"],"DF")
        cambiar = ver("op.estudio.medida.1")
        self.assertEqual(cambiar,dict(base,medida="PI"))
        self.assertAlmostEqual((base["maximo_mL_min"]-base["minimo_mL_min"])/base["ciclo"]["calculado"]["Q"],
                               base["ciclo"]["calculado"]["PI"],places=8)
        ajustado = ver("op.estudio.variante.1")
        self.assertIsNone(ajustado["discontinua_ajuste_mL_min"])
        self.assertEqual(base["discontinua_ajuste_mL_min"],ajustado["instante"]["simulacion"]["Q_injerto_mL_min"])
        vuelta = "op.estudio.volver"
        mitad = ver(vuelta,("avanzar",.425),"op.estudio.pausa")
        self.assertFalse(mitad["pausa"])
        self.assertAlmostEqual(mitad["instante"]["fase"],.3)
        self.assertAlmostEqual(mitad["rebobinado_pendiente_s"],.425)
        reinicio = dict(self.ver("externa"),pausa=True)
        self.assertEqual(ver(vuelta,("avanzar",.85)),reinicio)
        self.assertEqual(ver(("barra","op.var.secuencia=0.0049"),vuelta),reinicio)
        self.assertEqual(ver(("barra","op.var.secuencia=0.005"),vuelta)["rebobinado_pendiente_s"],.85)
        for e in ("op.estudio.siguiente","op.estudio.variante.0",("barra","op.var.secuencia=1")):
            self.assertFalse(ver(vuelta,("avanzar",.02),e)["rebobinado_pendiente_s"])

    def test_narracion_separada_del_lector(self):
        nodos = {n["id"]:n for n in self.relato["nodos"]}
        tramos = self.doc["narracion"]["tramos"]
        corte = tramos[0]["hasta_local_excluido"]
        self.assertTrue(1.<corte<2.)
        for etapa in ("mediciones","externa"):
            secuencia = [z for z in tramos if z["id"]==etapa]
            self.assertEqual(secuencia[0]["desde_local"],0)
            self.assertEqual(secuencia[-1]["hasta_local_excluido"],len(nodos[etapa]["frases"]))
            for previo,prox in zip(secuencia,secuencia[1:]):
                self.assertEqual(previo["hasta_local_excluido"],prox["desde_local"])
            def narrar(t):
                return c.narrado(g.archivo,self.relato,etapa,t)
            marcas=nodos[etapa]["inicio"]
            self.assertEqual(narrar(0.)["instante"]["tiempo_s"],0.)
            self.assertRaises(ValueError,narrar,nodos[etapa]["duracion"])
            self.assertRaises(ValueError,narrar,-.01)
            for i,t in enumerate(marcas):
                n=narrar(t)
                self.assertEqual(n["frase"],i)
                self.assertFalse(n["lector_abierto"])
                self.assertEqual(n["condicion"]["indice"],2 if etapa=="externa" else int(i>=2))
                self.assertEqual(n["variante"]["indice"],int(not (etapa=="externa" and i==4)))
                self.assertEqual(n["tramo"]["medida"],("PI" if i==3 else "Q") if etapa=="externa" else ("PI" if i>=5 else "Q"))
                self.assertEqual(n["tramo"]["plano"],("Sonda" if i<4 else "Dos vías") if etapa=="externa" else ("Sonda" if i>=5 else "Dos vías"))
                self.assertAlmostEqual(n["instante"]["tiempo_s"]+n["vueltas"]*60./63.,t/6.)
            if etapa=="mediciones":
                umbral = marcas[1]+(marcas[2]-marcas[1])*(corte-1.)
                self.assertEqual(narrar(umbral-.0001)["condicion"]["indice"],0)
                self.assertEqual(narrar(umbral+.0001)["condicion"]["indice"],1)
            self.assertEqual(self.ver(etapa)["plano"],"Dos vías")
            self.assertEqual(self.ver(etapa)["instante"]["tiempo_s"],0.)


if __name__ == "__main__":
    unittest.main(verbosity=2)
