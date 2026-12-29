"""Reproducción puntual de los mandos de una práctica. No hace cambios en la aplicación."""
from __future__ import annotations

import math
import re
from copy import deepcopy

from respaldo_f8 import exigir, g
from estado_f8 import (interpolar, medir_meseta, medir_red, pregunta, resolver, suave)

CERRAR = ("op.volver", "atras", "op.red.cerrar")
BLOQUEADOS_RED = ("op.red.modo", "op.red.guardar", "op.red.base", "op.red.senal", "op.red.demo")


class Sesion:
    """Guarda un único contexto al entrar. Las visitas entre preguntas no lo reemplazan."""

    def __init__(self, fuente, numero, anterior=None):
        self.fuente = fuente
        self.tiempos = fuente.clock
        self.guarda = deepcopy(anterior)
        self.salida = None
        self.orden = None
        self.preparar(numero)

    def preparar(self, numero):
        self.id = self.fuente.id(numero)
        self.numero = numero
        self.caso = self.fuente.casos[numero-1]
        self.modo = self.caso["modo"]
        self.meseta = self.modo == "F7"
        self.fase = "pregunta"
        self.eleccion = None
        self.notas = False
        self.pausa = False
        self.reloj = self.marca = self.desde = 0.
        self.fraccion = self.retorno = self.peso_inicial = 0.
        self.oculta = False
        self.lectura_fija = None if self.meseta else self.caso["celda"]
        self.plano = 3 if self.meseta else self.foco(self.lectura_fija)
        self.corte = numero == 4
        if self.meseta:
            indice = self.caso["caso"]
            # La respiración del ejercicio arranca en cero aunque la guía tenga otra fase.
            self.m = g.abdomen.Mesa(self.fuente.f7, self.fuente.f7.t[17 if indice == 0 else 20])
            self.m.repartir(float(indice))
            self.m.pausa = False
            self.m.z.reloj = 0.

    def foco(self, celda):
        return self.fuente.celdas[celda]["foco"]

    def elegir_cifra(self, indice):
        if self.fase == "retorno":
            return False
        if self.plano != self.foco(indice):
            self.plano = self.foco(indice)
            self.corte = False
        self.lectura_fija = indice
        return True

    @property
    def peso(self):
        if self.fase == "retorno":
            return self.peso_inicial*(1.-suave(self.retorno))
        return suave(self.fraccion)

    @property
    def mandos(self):
        if self.meseta:
            return dict(mezcla=self.m.z.mezcla, aumento=self.m.z.aumento)
        if self.fase == "retorno":
            return interpolar(self.mandos_antes_de_volver, self.caso["inicial"], suave(self.retorno))
        return interpolar(self.caso["inicial"], self.caso["final"], self.peso)

    def avanzar(self, segundos):
        exigir(math.isfinite(segundos) and segundos >= 0., "Se requiere un tiempo de avance finito y no negativo")
        exigir(self.salida is None, "La práctica ya está cerrada")
        if self.notas or segundos == 0.:
            return
        if self.meseta:
            self.m.avanzar(segundos)
            self.pausa = self.m.pausa
            self.reloj = self.m.z.reloj
            if self.fase == "retorno":
                if self.m.vuelta < 0.:
                    self.fase = "referencia"
                    self.retorno = 1.
                else:
                    self.retorno = self.m.vuelta
            return
        if self.fase == "retorno":
            self.retorno = min(1., self.retorno+segundos/self.tiempos["regreso_red_s"])
            delta = self.desde-self.marca
            ciclo = g.modelo.PERIODO
            if abs(delta) > 2.*ciclo:
                delta = math.copysign(ciclo+math.fmod(abs(delta), ciclo), delta)
            self.reloj = self.marca+delta*(1.-suave(self.retorno))
            if self.retorno >= 1.:
                self.oculta, self.eleccion = False, None
                self.fraccion = self.retorno = 0.
                self.fase = "pregunta"
                origen = self.caso["celda"]
                self.lectura_fija = origen if self.foco(origen) == self.plano else None
            return
        if self.pausa:
            return
        if self.fase == "avance":
            self.fraccion += segundos/self.tiempos["avance_s"]
            if self.fraccion >= 1.-1.e-10:
                self.fraccion = 1.
                self.fase = "medido"
            self.oculta = self.caso["pierde"] and self.fraccion >= self.tiempos["desconexion_u"]
        self.reloj += segundos

    def responder(self, tecla):
        exigir(type(tecla) is int and 1 <= tecla <= (2 if self.meseta else 3), "Tecla de respuesta inválida")
        if self.fase != "pregunta" or self.notas:
            return False
        self.eleccion = tecla
        if self.meseta:
            self.m.z.reloj = self.tiempos["respiracion_s"]*self.tiempos["fase_pausa"]
            self.reloj = self.m.z.reloj
            self.m.pausa = self.pausa = True
            self.fase = "medido"
        else:
            self.marca = self.reloj
            self.pausa = False
            self.fraccion = 0.
            self.fase = "avance"
            self.elegir_cifra(self.caso["celda"])
            self.corte = self.numero == 4
        return True

    def cerrar(self, motivo):
        self.salida = motivo
        self.fase = "cerrada"

    def mando(self, orden):
        exigir(isinstance(orden, str) and self.salida is None, "La práctica ya está cerrada")
        self.orden = orden
        if orden == "op.inicio":
            self.cerrar("inicio")
            return True
        fuentes = "op.gas.fuentes" if self.meseta else "op.red.info"
        if orden == fuentes or (self.notas and orden in CERRAR):
            self.notas = not self.notas
            return True
        if self.notas:
            return False
        if orden in CERRAR or orden == ("op.meseta" if self.meseta else "op.experimento"):
            self.cerrar("restaurar")
            return True
        if self.meseta:
            return self.mando_meseta(orden)
        return self.mando_red(orden)

    def mando_meseta(self, orden):
        if orden in ("op.meseta.otra", "op.red.siguiente", "op.red.anterior"):
            self.preparar(self.numero+1 if self.caso["caso"] == 0 else self.numero-1)
            return True
        if self.fase == "retorno":
            return False
        if orden == "op.meseta.repetir" or (orden == "op.red.volver" and self.m.z.aumento <= .99):
            self.preparar(self.numero)
        elif orden == "op.red.volver":
            self.m.mando("op.red.volver")
            self.fase = "retorno"
            self.eleccion = None
            self.retorno = 0.
        elif orden == "op.red.pausa":
            self.m.mando("op.red.pausa")
            self.pausa = self.m.pausa
        elif re.fullmatch(r"op\.meseta\.[01]", orden):
            return self.responder(int(orden[-1])+1)
        else:
            return False
        return True

    def mando_red(self, orden):
        if orden == "op.red.abdomen":
            self.cerrar("restaurar_y_visitar_f7")
        elif orden in ("op.probar.anterior","op.probar.siguiente"):
            salto = 1 if orden == "op.probar.siguiente" else -1
            self.preparar((self.numero-1+salto)%7+1)
        elif orden in ("op.probar.foco", "op.probar.efecto"):
            efecto = orden == "op.probar.efecto"
            if self.fase == "retorno" or (efecto and self.fase != "medido"):
                return False
            self.elegir_cifra(self.caso["desenlace" if efecto else "celda"])
            self.corte = not efecto and self.numero == 4
        elif re.fullmatch(r"op\.probar\.[0-2]", orden):
            return self.responder(int(orden[-1])+1)
        elif orden == "op.red.volver":
            if self.fase not in ("avance","medido"):
                return False
            self.mandos_antes_de_volver = self.mandos
            self.peso_inicial = self.peso
            self.desde = self.reloj
            self.retorno = 0.
            self.pausa = False
            self.fase = "retorno"
        elif orden in BLOQUEADOS_RED or orden.startswith("op.var."):
            return False
        elif orden == "op.red.pausa":
            if self.fase == "retorno":
                return False
            self.pausa = not self.pausa
        elif orden == "op.red.soltar":
            self.lectura_fija = None
        elif re.fullmatch(r"op\.red\.cifra\.(?:[0-9]|1[0-4])",orden):
            i = int(orden.rsplit(".",1)[1])
            if self.lectura_fija == i:
                self.lectura_fija = None
            else:
                return self.elegir_cifra(i)
        elif re.fullmatch(r"op\.red\.ver\.[0-5]",orden):
            self.lectura_fija, self.plano, self.corte = None, int(orden[-1]), False
        elif orden == "op.red.corte" and self.modo == "F6":
            if self.lectura_fija is not None and self.foco(self.lectura_fija) != 2:
                self.lectura_fija = None
            self.plano, self.corte = 2, not self.corte
        else:
            return False
        return True

    def resumen(self):
        if self.salida:
            return dict(id=self.id, fase=self.fase, destino=self.salida,
                        restaurado=deepcopy(self.guarda) if self.salida != "inicio" else None)
        resp = dict(id=self.id, numero=self.numero, modo=self.modo, fase=self.fase,
                    eleccion=self.eleccion, pausa=self.pausa, fuentes=self.notas,
                    plano=self.plano, cifra=self.lectura_fija, corte=self.corte,
                    reloj_s=self.reloj, retorno=self.retorno if self.fase == "retorno" else None)
        if self.fase == "pregunta":
            resp["pregunta"] = pregunta(self.fuente, self.numero)
        if self.meseta:
            estado = medir_meseta(self.fuente, self.m.z)
            med = dict(estado["salidas"])
            if self.fase == "pregunta":
                med["Pplateau"] = None
                med["PIP_menos_Pplateau"] = None
            resp.update(lectura=med, fase_visual=estado["fase_visual"], carga_ilustrativa=self.m.z.carga,
                        avance=self.m.z.aumento, curva_hasta=.42 if self.fase == "pregunta" else 1.)
        else:
            estado = medir_red(self.fuente, self.caso, self.mandos, self.oculta, comparar=False)
            resp.update(avance=self.fraccion if self.fase != "retorno" else 1.-self.retorno,
                        fraccion_de_cambio=self.peso, lectura=estado["medicion"], sensor=estado["sensor"],
                        indicadores=estado["indicadores"], mandos=estado["mandos"])
        if self.fase == "medido":
            resp["devolucion"] = resolver(self.fuente, self.numero, self.eleccion)
        return resp


def ensayo(fuente, numero, secuencia):
    s = Sesion(fuente, numero)
    historial = []
    for tipo, contenido in secuencia:
        if tipo == "avanzar":
            s.avanzar(contenido)
            aplicado = None
        elif tipo == "tecla":
            aplicado = s.responder(contenido)
        else:
            aplicado = s.mando(contenido)
        historial.append(dict(tipo=tipo, valor=contenido, aplicado=aplicado, fase=s.fase))
    return dict(inicio=numero, eventos=historial, estado=s.resumen())
