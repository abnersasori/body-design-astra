"""F7 · Lección independiente del caso coronario, con referencias al contraste externo.

La edición fija los vínculos y los relojes, sin copiar las cuatro filas de presiones.
La consulta desreferencia cada dato y conserva separadas las salidas del modelo,
las cifras visibles del panel y la animación del atlas.
"""
from __future__ import annotations

import bisect
import importlib.util
import math
import re
import sys
from dataclasses import dataclass, replace

N = 32
CLASE = "operacion/abdomen.json"
GUION = "documentacion/abdomen.py"
DATOS = "abdomen/contraste.json"
RELOJES = "abdomen/relojes.json"
CONTROL = "abdomen/cotejar_motor.py"
TRANSCRIPCION = "abdomen/grupo_c.csv"
VERIFICAR = "abdomen/verificar.py"
CABECERA = "motor/AstraPresionAbdominal.h"
PANEL = "motor/AstraOperacionAbdomen.cpp"
ATLAS = "motor/AstraAbdomenRespira.cpp"
MALLA = "operacion/toracoabdomen.bin"
ENTRADAS = (CLASE, GUION, DATOS, RELOJES, CONTROL, TRANSCRIPCION, VERIFICAR, CABECERA,
            PANEL, ATLAS, MALLA)
PERIODO = 4.5
BASE = 8.0
TOMAS = ("T1", "T2", "T3", "T4")
CAMPOS = ("PIP", "Pplateau", "PaCO2")
SALTO = "PIP_menos_Pplateau"
PLANOS = (
    ("Tórax y abdomen en vista anterior", ("Pulmón derecho", "Hígado", "Costilla", "Estómago")),
    ("Relación entre estómago y pulmón", ("Diafragma", "Base pulmonar", "Estómago")),
    ("Corte sagital del tórax y el abdomen", ("Base pulmonar", "Diafragma", "Estómago")),
    ("Detalle del corte sobre la cúpula", ("Base pulmonar", "Diafragma")),
    ("Vía aérea y tórax en contexto", ("Tráquea", "Pulmón derecho", "Base pulmonar", "Diafragma")),
)
PERFIL = ("Estómago", "Estómago", "Diafragma", "Cavidad peritoneal",
          "Cavidad peritoneal", "Diafragma", "Base del pulmón")
# Fracciones locales de la narración. Solo cambia la ilustración o el ensayo indicado.
RAMPAS = {
    4: ("carga", .025, .665, 0., .52),
    5: ("carga", .08, .75, .52, 1.),
    7: ("carga", .64, .98, 1., 0.),
    10: ("carga", .03, .58, 0., 1.),
    15: ("carga", 0., .24, 1., 0.),
    17: ("aumento", .075, .72, 0., 1.),
    19: ("aumento", .05, .74, 1., 0.),
    20: ("aumento", .075, .72, 0., 1.),
    27: ("carga", .03, .475, 1., 0.),
    31: ("carga", .05, .62, 0., 1.),
}
CAMBIOS = {10: (.60, "T1", "T2"), 27: (.50, "T2", "T3")}


def exigir(ok, error):
    if not ok:
        raise ValueError("F7. " + error)


def modulo(nombre, ruta):
    spec = importlib.util.spec_from_file_location(nombre, ruta)
    obj = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(obj)
    return obj


def independiente(archivo):
    """Resuelve el cotejo distribuido al lado del contrato sin importar otro verificar.py."""
    previo = sys.modules.get("verificar")
    try:
        sys.modules["verificar"] = modulo("verificar", archivo(VERIFICAR))
        return modulo("_cotejar_presiones", archivo(CONTROL))
    finally:
        if previo is None:
            sys.modules.pop("verificar", None)
        else:
            sys.modules["verificar"] = previo


def acotar(x):
    return min(1., max(0., x))


def rampa(x, a=0., b=1.):
    v = acotar((x-a)/(b-a))
    return v*v*(3.-2.*v)


def respirar(reloj, pico, meseta):
    t = reloj / PERIODO
    fase = t-math.floor(t)
    if fase < .42:
        expansion = fase/.42
        curva = BASE + (pico-meseta)*rampa(fase, 0., .018) + (meseta-BASE)*expansion
        tramo = "entrada"
    elif fase < .59:
        expansion = 1.
        curva = pico - (pico-meseta)*rampa(fase, .42, .452)
        tramo = "pausa"
    else:
        expansion = 1.-rampa(fase, .59, .986)
        curva = BASE + (meseta-BASE)*(1.-rampa(fase, .59, .681))
        tramo = "salida"
    return dict(reloj_visual_s=reloj, fase_visual=fase, tramo=tramo, expansion=expansion,
                curva_ilustrativa_cmH2O=curva)


@dataclass
class Estado:
    indice: int
    plano: int
    toma: int
    progreso: float
    vista: float
    carga: float
    reloj: float
    modelo: bool = False
    regreso: bool = False
    mezcla: float = 0.
    aumento: float = 0.

    @property
    def clave(self):
        if not self.modelo:
            return TOMAS[self.toma]
        if self.aumento == 0.:
            return "inicio_desde_T1"
        if self.mezcla == 0.:
            return "cambio_bajo_flujo"
        if self.mezcla == 1.:
            return "cambio_de_meseta"
        return "reparto"

    def rotulos(self):
        nombres = list(PLANOS[self.plano][1])
        if self.plano in (2, 3) and self.carga > .10:
            nombres.append("Gas peritoneal")
        if self.plano == 3 and self.carga > .36:
            nombres.append("Cúpula sin gas")
        return nombres


def visibilidad(z, manual=False, anatomia=False):
    """Una media interna puede estar reservada u oculta. No atribuirla al dibujo."""
    i = z.indice
    perfil = anatomia if manual else i < 7
    posterior = not manual and i == 30
    gas = not manual and i in (25, 26)
    tapar = not manual and i == 11
    medias = not z.modelo and (manual or gas or i >= 27 or i in (7, 24))
    tercera = SALTO if z.modelo or (12 <= i <= 23 and i != 22 and z.plano != 4) else "PaCO2"
    serie = []
    referencia = None
    if perfil or posterior:
        panel = "perfil" if perfil else "seguimiento"
        visibles, ocultas = [], []
    else:
        visibles = ["PIP"] if tapar else ["PIP", "Pplateau", tercera]
        ocultas = ["Pplateau", "PaCO2"] if tapar else []
        if medias:
            panel = "medias_gasometria" if gas else "medias_via_aerea"
            serie = ["PaCO2"] if gas else ["PIP", "Pplateau"]
        else:
            panel = "curva"
            if not manual and z.modelo and i == 21:
                referencia = "cambio_bajo_flujo"
            elif z.modelo or z.toma > 0:
                referencia = "T1"
    pasando = not manual and ((i == 10 and z.toma == 0) or (i == 27 and z.toma == 1)
                              or (i == 15 and z.carga > .001))
    return dict(panel=panel, perfil=PERFIL[i] if perfil else None, visibles=visibles,
                ocultas=ocultas, con_DE=[] if z.modelo else [k for k in visibles if k in CAMPOS],
                serie=serie, tomas=list(TOMAS) if serie else [], referencia=referencia,
                curva_hasta_fase=.42 if tapar else 1. if panel == "curva" else None,
                transicion_visual=pasando, rotulos=z.rotulos())


class Leccion:
    def __init__(self, archivo):
        self.archivo = archivo
        v = self.control = independiente(archivo)
        self.doc = doc = v.leer(archivo(CLASE))
        self.guion = pauta = v.pauta(archivo(GUION))
        v.numeros_guion(pauta)
        self.t = v.tiempos(doc, pauta)
        self.tabla = tabla = v.leer(archivo(DATOS))
        exigir(v.serializar(v.revisar(None)) == archivo(DATOS).read_text("utf8"),
               "La tabla y su transcripción no coinciden")
        self.registros = tabla["estudio"]["datos_publicados"]
        self.tomas = v.datos_nativos(archivo(CABECERA), tabla)
        v.panel(archivo(PANEL), tabla)
        self.informe = v.leer(archivo(RELOJES))
        exigir(self.informe == v.informe(doc, self.t, self.tomas),
               "Las marcas o lecturas no corresponden al informe independiente")
        self.escalon = self.tomas[1][0] - self.tomas[0][0]
        self.parte = (self.tomas[1][1] - self.tomas[0][1])/self.escalon
        self.grupos = []
        self.bloque = []
        for i, plano in enumerate(doc["focos"]):
            if i == 0 or plano != doc["focos"][i-1]:
                self.grupos.append(dict(grupo=len(self.grupos), plano=plano, desde=i, hasta=i+1,
                                        inicio_s=self.t[i], fin_s=self.t[i+1]))
            grupo = self.grupos[-1]
            grupo.update(hasta=i+1, fin_s=self.t[i+1])
            self.bloque.append(grupo)
        self.enlaces = verificar_codigo(archivo)
        self.hechos = {}
        for alias in ENTRADAS:
            path = archivo(alias)
            exigir(path.is_file() and path.stat().st_size > 0, "Falta " + alias)
            self.hechos[alias] = v.sha(path)
        exigir(tuple(v.PLANOS) == tuple(doc["focos"]) and len(self.grupos) == 9,
               "La versión de los planos no coincide")
        exigir(len(LECTURA) == N, "Revisar la cantidad de notas de interpretación")
        exigir(self.enlaces[:2] == [tabla["fuentes"]["mecanica"], tabla["fuentes"]["gasometria"]],
               "Las tablas del panel y del artículo no coinciden")

    def clase(self, s):
        t = self.t
        exigir(isinstance(s, (float, int)) and not isinstance(s, bool) and
               math.isfinite(s) and 0. <= s <= t[-1], "Instante fuera de la lección")
        i = min(N-1, bisect.bisect_right(t, s) - 1)
        grupo = self.bloque[i]
        u = acotar((s-t[i])/(t[i+1]-t[i]))
        vista = acotar((s-grupo["inicio_s"])/(grupo["fin_s"]-grupo["inicio_s"]))
        toma = 0 if i < 10 or i == 15 else 1 if i < 27 or i == 31 else 2 if i < 29 else 3
        if i in CAMBIOS:
            umbral, inicial, final = CAMBIOS[i]
            toma = TOMAS.index(inicial if u < umbral else final)
        z = Estado(i, self.doc["focos"][i], toma, u, vista, float(toma == 1 or i == 6),
                   s-t[20] if i >= 20 else s)
        if 16 <= i <= 21:
            z.modelo = True
            z.mezcla = float(i >= 20)
            z.aumento = float(i != 16)
            z.reloj = s-t[16 if i < 20 else 20]
        if i in RAMPAS:
            atributo, u0, u1, a, b = RAMPAS[i]
            setattr(z, atributo, a+(b-a)*rampa(u, u0, u1))
        if z.modelo:
            z.carga = z.mezcla*z.aumento
        if i == 19:
            remanente = math.fmod(t[19]-t[16], PERIODO)
            z.reloj = (remanente+PERIODO if remanente < 1. else remanente)*z.aumento
            z.regreso = 0. < z.aumento < 1.
        return z

    def presiones(self, z):
        if not z.modelo:
            return self.tomas[z.toma]
        p, m = self.tomas[0]
        incremento = self.escalon * z.aumento
        return p+incremento, m+incremento*z.mezcla

    def lectura(self, z, manual=False, anatomia=False):
        p, m = self.presiones(z)
        panel = visibilidad(z, manual, anatomia)
        ciclo = respirar(z.reloj, p, m)
        panel["cursor_visible"] = panel["panel"] == "curva" and ciclo["fase_visual"] < panel["curva_hasta_fase"]
        valores = dict(PIP=dict(valor=round(p, 9), unidad="cmH2O"),
                       Pplateau=dict(valor=round(m, 9), unidad="cmH2O"),
                       PIP_menos_Pplateau=dict(valor=round(p-m, 9), unidad="cmH2O"))
        if not z.modelo:
            fila = self.registros[z.toma]
            valores["PaCO2"] = dict(valor=fila["PaCO2"]["media"], unidad="mmHg")
            for k in CAMPOS:
                valores[k]["DE"] = fila[k]["DE"]
        contexto = ("anatomia" if panel["panel"] == "perfil" else "seguimiento" if panel["panel"] == "seguimiento"
                    else "hipotesis" if z.modelo else "grupo")
        p0, m0 = self.tomas[0]
        reparto = (dict(aumento_pico_cmH2O=round(p-p0, 9),
                        por_flujo_cmH2O=round((p-m)-(p0-m0), 9),
                        por_carga_elastica_cmH2O=round(m-m0, 9)) if z.modelo else None)
        return dict(estado=z.clave, contexto=contexto, origen_motor="simulacion" if z.modelo else "media",
                    toma=None if z.modelo else TOMAS[z.toma], toma_para_flechas=TOMAS[z.toma],
                    plano=z.plano, vista=z.vista, progreso=z.progreso, carga_ilustrativa=z.carga,
                    mezcla=z.mezcla if z.modelo else None, aumento=z.aumento if z.modelo else None,
                    regreso=z.regreso, ciclo=ciclo, panel=panel, calculo=valores, reparto=reparto,
                    cifras_en_panel={k: valores[k] for k in panel["visibles"]})


    def cotejar(self):
        """Contrasta todos los cuadros junto a los bordes de frase, vista y rampa."""
        v = self.control
        instantes = v.instantes(self.doc, self.t)
        peor = 0.
        for s in instantes:
            z = self.clase(s)
            p, m = self.presiones(z)
            respiracion = respirar(z.reloj, p, m)
            actual = dict(vars(z), pico=p, meseta=m, salto=p-m, fase=respiracion["fase_visual"],
                          expansion=respiracion["expansion"], curva=respiracion["curva_ilustrativa_cmH2O"])
            esperado = v.estado(self.t, s, self.tomas)
            exigir(actual.keys() == esperado.keys(), "Difieren los campos de la referencia independiente")
            for k, observacion in actual.items():
                error = abs(observacion - esperado[k])
                exigir(error <= 2.e-12, f"Diferencia en {k} a {s!r} s")
                peor = max(peor, error)
        return len(instantes), peor


def verificar_codigo(archivo):
    """Rastrea los enlaces entre los datos, la vista, la prueba libre y las teclas."""
    señales = {
        "motor/AstraOperacion.cpp": (
            'operacion/abdomen.json', 't.Id="by_abdomen"', 'o.PlanosAbdomen.Add(foco)',
            'num!=AstraPresionAbdominal::Total', 'o.ClaseAbdomen?"op.volver":"op.red.abdomen"',
            'if(ClaseAbdomen)ProcesarAbdomen(a,cine?0.:dt)'),
        "motor/AstraOperacionEnlace.cpp": (
            'if(o.ClaseAbdomen)returno.MandoAbdomen(a,c,f)', '!o.NotasRed&&c=="op.red.abdomen"',
            'ClaseAbdomen&&DesdeSala.Existe', 'RetornarLaboratorio(a)'),
        "motor/AstraOperacionVista.cpp": (
            'AstraAbdomenRespira::Construir(e,vista.Plano,vista.Vista,vista.Carga,vista.Fase().Expansion,'),
        "motor/AstraOperacionPractica.cpp": (
            'a.Tiempo>a.Cap().Duracion-.05', 'a.MoverTiempo(f*a.Cap().Duracion)', 'a.MoverTiempo(a.Cap().Inicio[i])'),
        ATLAS: ('operacion/toracoabdomen.bin', 'r.Carga>.10', 'r.Carga>.36', 'detalle=k==3',
                'r.Carga>.015', 'detalle&&r.Carga>.25'),
        CABECERA: (
            'Total=32', 'Inicial=8.', 't/4.5-std::floor(t/4.5)', 'f<.42', 'f<.59',
            'z.Vista=Uno((t-marcas[a])', 'z.Tiempo=i>=20?t-marcas[20]:t',
            'i>=16&&i<=21', 'z.Carga=z.Mezcla*z.Aumento', 'z.TomaReal=u<.6?0:1',
            'z.TomaReal=u<.5?1:2', 'z.Tiempo=(fin<1.?fin+4.5:fin)*z.Aumento',
            'Vista.Plano=4;Vista.Vista=.54', 'Vista.Plano=3;Vista.Vista=.61',
            'Vista.Aumento=1.;Vista.Carga=Vista.Mezcla', 'if(!Libre||Fuentes)return',
            'Vuelta=Uno(Vuelta+dt/2.)', 'TiempoPaso=Uno(TiempoPaso+dt/.72)',
            'if(!Vista.Modelo)Vista.TomaReal=0', 'if(!Pausa)Vista.Tiempo+=dt'),
        PANEL: (
            'Derivar(a,"bypassabdomen")', 'm.Vista=AstraPresionAbdominal::Clase',
            'd.Fijada=CifraFija', 'CifraFija=d.Fijada',
            'm.Anatomia=Frase<7', 'm.Libre=true;m.Pausa=true', 'm.Vista.Regreso=false',
            'if(Frase==31)m.Repartir(AstraPresionAbdominal::Parte)',
            'st.Frase>=12&&st.Frase<=23&&st.Frase!=22&&st.Plano!=4',
            'manual?m.Anatomia:Frase<7', 'final=!manual&&Frase==30',
            'gas=!manual&&(Frase==25||Frase==26)',
            'medias=!sim&&(manual||gas||Frase>=27||Frase==7||Frase==24)',
            'tapar=!manual&&Frase==11', 'tapar&&n>0', 'tapar&&t>.42',
            '!tapar||fase<.42', '!manual&&sim&&Frase==21',
            'm.Elegir((m.Vista.TomaReal+(c=="op.red.siguiente"?1:3))%4)',
            'op.gas.aire', 'op.gas.carga', 'op.gas.comparar', 'op.var.mezcla',
            'op.gas.toma.', 'op.gas.fuentes', 'op.gas.enlace.', 'op.red.tomar',
            'op.red.volver', 'op.var.guia', 'op.red.cerrar', 'op.red.pausa'),
    }
    for alias, esperadas in señales.items():
        texto = archivo(alias).read_text("utf-8-sig")
        compacto = re.sub(r"\s+", "", re.sub(r'TEXT\((".*?")\)', r'\1', texto))
        for parte in esperadas:
            exigir(parte in compacto, "Cambio en el circuito de " + alias + " · " + parte)
        if alias == ATLAS:
            exigir(all('TEXT("'+s+'")' in texto for _, rotulos in PLANOS for s in rotulos),
                   "Revisar los rótulos del modelo anatómico")
    with archivo(MALLA).open("rb") as f:
        exigir(f.read(8) == b"ASTTOR02", "Formato desconocido del modelo de tórax y abdomen")
    bloque = re.search(r"Referencia\[\]\s*=\s*\{(.*?)\};", archivo(PANEL).read_text("utf-8-sig"), re.S)
    exigir(bloque, "Falta el cuadro de fuentes")
    enlaces = re.findall(r'TEXT\("(https://[^"]+)"\)', bloque[1])
    exigir(len(enlaces) == 4, "Cambió la cantidad de enlaces del panel")
    return enlaces


# Tres indicaciones docentes por índice. El texto hablado y la ficha se leen sin cambios.
LECTURA = (
    ("Relacionar dos regiones",
     "El estómago queda por debajo del diafragma y el pulmón se apoya sobre su cara torácica.",
     "El atlas presenta una pregunta de mecánica y no reconstruye una persona del estudio."),
    ("Ubicar el estómago a la izquierda de la persona",
     "La pared costal protege parte del abdomen superior y comparte este nivel con el estómago.",
     "La izquierda pertenece al cuerpo representado y puede verse a la derecha de la pantalla."),
    ("Seguir el contorno de la cúpula",
     "El diafragma separa las cavidades torácica y abdominal bajo la base pulmonar.",
     "El relieve muestra vecindad anatómica. Su desplazamiento carece de escala clínica."),
    ("Distinguir el espacio de trabajo de la forma final del estómago",
     "El cambio de presión que se investiga sucede al crear espacio alrededor de las vísceras.",
     "El esquema se refiere al contexto de la operación y omite la técnica."),
    ("Localizar el gas por fuera del estómago",
     "La cavidad peritoneal pertenece al abdomen. El gas representado queda fuera de la luz gástrica.",
     "La cantidad de color del dibujo no cuantifica un volumen ni una dosis."),
    ("Observar la cúpula desde el corte",
     "La carga abdominal puede desplazar el diafragma hacia el tórax y limitar el espacio basal.",
     "La trayectoria es ilustrativa. No se ha medido en las personas de la tabla."),
    ("Relacionar expansión y presión a volumen comparable",
     "Una menor distensibilidad del conjunto pulmón y pared torácica puede exigir más presión a igual volumen.",
     "El dibujo no separa la contribución de cada estructura."),
    ("Pasar del atlas al grupo C",
     "Las cuatro columnas proceden del mismo grupo de control y cada barra muestra la dispersión del grupo.",
     "Las columnas son momentos separados y no forman el registro continuo de una persona."),
    ("Situar la referencia T1",
     "La primera toma ya corresponde a anestesia y ventilación mecánica.",
     "T1 no describe respiración espontánea antes de la operación."),
    ("Distinguir el máximo inspiratorio",
     "El pico aparece bajo flujo. La cifra de T1 es la media del grupo en esa toma.",
     "La forma de la respiración se dibuja a partir de valores resumidos."),
    ("Separar el movimiento del diafragma del cambio de toma",
     "La cúpula se desplaza en la ilustración antes de que el panel pase de T1 a T2.",
     "Las presiones se sustituyen juntas. No hay mediciones intermedias publicadas en esta comparación."),
    ("Anticipar cómo podría cambiar la meseta",
     "El pico de T2 supera al de T1 y reúne componentes asociados a expansión y flujo.",
     "El panel reserva la meseta y el CO₂ arterial. El pico aislado no identifica una causa."),
    ("Separar el componente de expansión del que acompaña al flujo",
     "El modelo pasivo reparte la presión entre expansión del sistema y oposición al flujo por la vía aérea y el circuito.",
     "La diferencia de presiones por sí sola no da la resistencia."),
    ("Comparar el final de la entrada de aire con la pausa",
     "Con el volumen conservado y el flujo en la abertura anulado, disminuye el componente ligado al flujo.",
     "La relajación y la redistribución también pueden influir en la caída observada."),
    ("Identificar el tramo de meseta",
     "Tras equilibrarse las presiones, la meseta puede aproximar la presión alveolar bajo las condiciones del ejemplo.",
     "La pausa es ilustrativa y no representa un registro directo dentro de los alvéolos."),
    ("Restar la meseta al pico de T1",
     "Al volver a T1 se comparan dos medias publicadas del mismo momento.",
     "La resta tiene unidades de presión. Las desviaciones marginales no dan la desviación de esa resta."),
    ("Fijar el origen común de dos hipótesis",
     "El ensayo parte de las medias de T1 y mantiene iguales volumen, flujo inspiratorio de comparación y PEEP total.",
     "La pasividad y las condiciones iguales son supuestos del ensayo."),
    ("Asignar el aumento al componente bajo flujo",
     "La primera hipótesis eleva el pico sin cambiar la meseta porque todo el aumento se asocia al flujo.",
     "La rampa recorre un ejemplo y carece de dispersión clínica."),
    ("Leer la separación en la primera hipótesis",
     "La pausa marca una caída mayor entre el pico y la meseta al aumentar el componente asociado al flujo.",
     "Se representa una presión y no se calcula una resistencia individual."),
    ("Recuperar el punto de partida",
     "El aumento simulado vuelve a cero y la fase respiratoria ilustrada retrocede hasta el inicio.",
     "Rebobinar es una acción didáctica y no representa una recuperación biológica."),
    ("Asignar el aumento al componente de expansión",
     "En la segunda hipótesis el pico y la meseta suben juntos y la diferencia se conserva.",
     "La carga sobre el diafragma es una posibilidad ilustrada y no se estima a partir de la meseta."),
    ("Superponer las dos hipótesis",
     "El pico final coincide en ambas curvas. Las dos mesetas distinguen los repartos extremos.",
     "La línea de comparación representa la primera hipótesis. Las dos son simulaciones."),
    ("Volver a la medición T2",
     "El panel recupera la meseta observada y la dispersión del grupo para compararlas con el ensayo.",
     "Ninguno de los dos extremos simulados sustituye la medición publicada."),
    ("Comparar los cambios de medias entre T1 y T2",
     "La mayor parte del cambio medio del pico acompaña al cambio medio de la meseta.",
     "La compatibilidad con una carga de expansión mayor no demuestra una causa única."),
    ("Examinar la dispersión de las cuatro tomas",
     "Las barras representan una desviación estándar a cada lado de la media de esa variable en cada momento.",
     "Faltan trayectorias individuales y la dispersión de las diferencias. También cuentan postura, anestesia y ventilación."),
    ("Cambiar al análisis de sangre arterial",
     "La PaCO₂ procede de muestras arteriales. El panel conserva las presiones respiratorias en sus propias unidades.",
     "La curva de la vía aérea no calcula el CO₂ de la sangre."),
    ("Comparar la PaCO₂ en las cuatro tomas comunes",
     "El CO₂ arterial depende del aporte de gas y de cuánto eliminan los pulmones.",
     "El cambio medio aislado no mide la absorción. La toma T5 de gasometría queda fuera de las cuatro comparaciones."),
    ("Seguir el paso de T2 a T3",
     "La cúpula cambia de posición antes de que aparezca la primera toma tras retirar el gas.",
     "La animación entre dos momentos no mide cuánto tarda cada persona en cambiar."),
    ("Contrastar T3 con las columnas vecinas",
     "La referencia seleccionada sigue siendo T3 mientras la explicación anticipa la medición posterior.",
     "Los espacios iguales del gráfico representan intervalos temporales distintos."),
    ("Comparar T4 con la referencia T1",
     "Las medias del grupo vuelven a quedar cerca de las primeras tras la retirada del gas.",
     "La proximidad de las medias no demuestra recuperación individual."),
    ("Cambiar a una pregunta posterior a la comida",
     "El diagrama gástrico representa la dirección del paso del alimento y plantea el vaciamiento rápido como otra cuestión.",
     "Este tema procede del NIDDK. No es una quinta medición del estudio ni una predicción de síntomas."),
    ("Ensayar un mismo pico con dos repartos",
     "La guía destaca T2 y al explorar ofrece el reparto calculado con las diferencias de medias de T1 y T2.",
     "Que el ensayo reproduzca dos medias no le transfiere la dispersión del grupo ni la PaCO₂."),
)


class Mesa:
    """Reproduce la lógica libre de MandoAbdomen y de Mesa. No controla la aplicación."""

    def __init__(self, leccion, segundo, voz=True):
        self.leccion = leccion
        self.s = segundo
        self.z = leccion.clase(segundo)
        self.libre = self.anatomia = self.pausa = self.fuentes = self.cerrado = False
        self.voz = bool(voz)
        self.previa = False
        self.copiado = None
        self.vuelta = -1.
        self.paso = 1.
        self.desde = self.amplitud = self.anterior = 0.

    def explorar(self):
        if not self.libre:
            self.previa, self.voz = self.voz, False
            self.anatomia = self.z.indice < 7
            self.libre = self.pausa = True
            self.paso, self.anterior = 1., self.z.carga
            self.z.regreso, self.vuelta = False, -1.

    def liberar(self):
        self.libre = self.pausa = False
        self.voz = self.previa
        self.vuelta = -1.
        self.z = self.leccion.clase(self.s)

    def elegir(self, k):
        self.explorar()
        self.anatomia = False
        self.anterior, self.paso, self.vuelta = self.z.carga, 0., -1.
        self.z = replace(self.z, toma=k, modelo=False, plano=4, vista=.54, regreso=False)

    def repartir(self, parte):
        self.explorar()
        self.anatomia, self.vuelta = False, -1.
        self.z = replace(self.z, modelo=True, plano=3, vista=.61, regreso=False,
                         mezcla=parte, aumento=1., carga=parte)

    def avanzar(self, dt):
        exigir(math.isfinite(dt) and dt >= 0., "Avance no finito o negativo")
        exigir(not self.cerrado, "La visita ya terminó")
        if self.fuentes:
            return
        if not self.libre:
            if self.voz:
                self.s = min(self.s+dt, self.leccion.t[-1])
                self.z = self.leccion.clase(self.s)
                if self.s == self.leccion.t[-1]:
                    self.voz = False
            return
        z = self.z
        if self.vuelta >= 0.:
            self.vuelta = acotar(self.vuelta + dt/2.)
            k = 1.-rampa(self.vuelta)
            z.carga = self.anterior*k
            z.aumento = self.amplitud*k
            z.reloj = math.fmod(self.desde, PERIODO)*k
            if self.vuelta >= 1.:
                z.regreso = False
                self.vuelta, self.paso, self.pausa = -1., 1., True
                z.reloj = z.carga = z.aumento = 0.
                if not z.modelo:
                    z.toma = 0
            return
        if not self.pausa:
            z.reloj += dt
        if not z.modelo and self.paso < 1.:
            self.paso = acotar(self.paso + dt/.72)
            z.carga = self.anterior + (float(z.toma == 1)-self.anterior)*rampa(self.paso)

    def mando(self, accion):
        exigir(not self.cerrado, "La visita ya terminó")
        orden, igual, resto = accion.partition("=")
        barra = orden in ("op.var.mezcla", "op.var.guia")
        exigir(barra == bool(igual), "Las barras requieren un valor y las demás órdenes no lo admiten")
        f = float(resto) if barra else None
        exigir(not barra or (math.isfinite(f) and 0. <= f <= 1.),
               "La barra tiene que ser una fracción entre cero y uno")
        if orden in ("op.volver", "op.red.cerrar", "atras", "op.gas.fuentes"):
            if self.fuentes:
                self.fuentes = False
                if not self.libre:
                    self.voz = self.previa
            elif orden == "op.gas.fuentes":
                if not self.libre:
                    self.previa, self.voz = self.voz, False
                self.fuentes, self.copiado = True, None
            else:
                self.cerrado = True
            return
        if self.fuentes:
            if re.fullmatch(r"op\.gas\.enlace\.[0-3]", orden):
                self.copiado = self.leccion.enlaces[int(orden[-1])]
            return
        if orden == "op.red.tomar":
            if self.libre:
                self.liberar()
            else:
                self.explorar()
                if self.z.indice == 31:
                    self.repartir(self.leccion.parte)
        elif orden in ("op.var.mezcla", "op.gas.aire", "op.gas.carga", "op.gas.comparar"):
            self.repartir({"op.var.mezcla": f, "op.gas.aire": 0., "op.gas.carga": 1.,
                           "op.gas.comparar": self.leccion.parte}[orden])
        elif re.fullmatch(r"op\.gas\.toma\.[0-3]", orden):
            self.elegir(int(orden[-1]))
        elif orden == "op.var.guia":
            if self.libre:
                self.liberar()
            self.s = f * self.leccion.t[-1]
            self.z = self.leccion.clase(self.s)
        elif orden == "op.red.pausa":
            if self.libre:
                self.pausa = not self.pausa
            elif self.s > self.leccion.t[-1]-.05:
                self.s, self.voz = 0., True
                self.z = self.leccion.clase(self.s)
            else:
                self.voz = not self.voz
        elif orden == "op.red.volver":
            if self.libre:
                self.desde, self.amplitud, self.anterior = self.z.reloj, self.z.aumento, self.z.carga
                self.vuelta, self.z.regreso = 0., True
            else:
                self.s = 0.
                self.z = self.leccion.clase(self.s)
        elif orden in ("op.red.anterior", "op.red.siguiente"):
            paso = 1 if orden == "op.red.siguiente" else -1
            if self.libre:
                self.elegir((self.z.toma+paso) % 4)
            else:
                self.s = self.leccion.t[max(0, min(N-1, self.z.indice+paso))]
                self.z = self.leccion.clase(self.s)
        else:
            raise ValueError("F7. Acción desconocida o fuera de contexto " + orden)

    def vista(self):
        if self.cerrado:
            return dict(modo="F7", estado_visita="cerrada", salida=RETORNO)
        v = self.leccion.lectura(self.z, self.libre, self.anatomia)
        return dict(modo="F7", estado_visita="libre" if self.libre else "guia", tiempo_guia_s=self.s,
                    indice=self.z.indice, guia_en_marcha=self.voz, fuentes_abiertas=self.fuentes,
                    enlace_seleccionado=self.copiado if self.fuentes else None,
                    pausa_libre=self.pausa if self.libre else None,
                    fraccion_rebobinado=self.vuelta if self.vuelta >= 0. else None,
                    fraccion_cambio_carga=self.paso if self.libre and not self.z.modelo and self.paso < 1. else None,
                    panel_cubierto=self.fuentes, lectura=v)


RETORNO = ("La entrada desde Conexiones restaura el laboratorio previo con su guía o exploración, "
           "relojes, controles, comparación y encuadre. El acceso directo vuelve al contexto previo "
           "si existe o al inicio. No se transfieren presiones, mandos ni resultados a F5 o F6.")


def instrucciones(leccion):
    opciones = [
        ("op.red.abdomen", "F5_F6", "Visitar F7 desde Conexiones sin la superposición de notas."),
        ("op.red.tomar", "guia", "Pausar voz y respiración en el instante actual. En 31 se inicia el reparto de las medias."),
        ("op.red.tomar", "libre", "Recuperar la guía donde se dejó con su condición previa de reproducción."),
        ("op.red.pausa", "guia", "Alternar la voz. En los últimos 0,05 s reproduce desde cero."),
        ("op.red.pausa", "libre", "Alternar el reloj respiratorio. El cambio de carga y la vuelta siguen su curso."),
        ("op.red.anterior", "guia", "Ir al comienzo de la frase anterior, con límite en la primera."),
        ("op.red.siguiente", "guia", "Ir al comienzo de la frase siguiente, con límite en la última."),
        ("op.red.anterior", "libre", "Elegir la toma anterior en ciclo desde el índice de toma interno."),
        ("op.red.siguiente", "libre", "Elegir la toma siguiente en ciclo desde el índice de toma interno."),
        ("op.red.volver", "guia", "Repetir el relato desde cero."),
        ("op.red.volver", "libre", "Rebobinar en dos segundos. Se recuperan T1 o el inicio del modelo y queda en pausa."),
        ("op.var.guia", "ambos", "Multiplicar la fracción por la duración. Si se exploraba, recuperar la guía."),
        ("op.gas.comparar", "ambos", "Ensayar el reparto de medias mediante el cociente entre los cambios de meseta y pico."),
        ("op.gas.aire", "libre", "Asignar todo el cambio al componente que acompaña al flujo."),
        ("op.gas.carga", "libre", "Asignar todo el cambio a la meseta."),
        ("op.var.mezcla", "libre", "Asignar una fracción del cambio a la meseta y el resto a la diferencia bajo flujo."),
        ("op.gas.fuentes", "ambos", "Abrir o cerrar las fuentes. Congelar la lección hasta que se cierre el cuadro."),
        ("op.red.cerrar", "ambos", "Cerrar las fuentes si están abiertas. En otro caso salir de F7."),
        ("op.volver", "ambos", "Cerrar primero las fuentes o regresar a la pantalla previa."),
        ("atras", "ambos", "Equivale a volver."),
    ]
    opciones.extend(("op.gas.toma."+str(i), "ambos", "Elegir "+toma+" y sus medias sin interpolarlas.")
                    for i, toma in enumerate(TOMAS))
    opciones.extend(("op.gas.enlace."+str(i), "fuentes", "Copiar la referencia de "+nombre+".")
                    for i, nombre in enumerate(("mecánica", "gasometría", "ventilación", "vaciamiento gástrico")))
    return dict(acciones=[dict(orden=k, contexto=c, efecto=s) for k, c, s in opciones],
                teclas=[dict(tecla=k, orden=a) for k, a in (("F7", "op.volver"), ("F5", "op.volver"),
                        ("Esc", "op.volver"), ("R", "op.red.volver"), ("Espacio", "op.red.pausa"),
                        ("Izquierda", "op.red.anterior"), ("Derecha", "op.red.siguiente"))],
                entrada="F7 desde Conexiones cuando no se muestran notas o el comando bypass abdomen.",
                retorno=RETORNO,
                guardado=["guía o exploración", "progreso de voz", "pausa", "plano y corte",
                          "encuadre", "controles", "comparación", "trazadores", "retorno en curso", "cifra fijada"],
                enlaces=[dict(orden=f"op.gas.enlace.{i}", url=url) for i, url in enumerate(leccion.enlaces)],
                seleccion_toma=dict(plano=4, vista=.54, ajuste_carga_s=.72, inicio="inmediato"),
                ensayo=dict(plano=3, vista=.61, aumento=1., mezcla_min=0., mezcla_max=1.,
                            parte="(Pplateau[T2] − Pplateau[T1]) / (PIP[T2] − PIP[T1])"),
                rebobinado=dict(duracion_s=2., pausa_final=True,
                                regla="Carga y aumento iniciales por 1 − rampa. El reloj parte del resto del ciclo."),
                al_explorar="Se mantiene el índice de toma para las flechas. Las curvas de la guía pueden pasar a barras de grupo. El índice 31 entra en el ensayo.")


def catalogo(leccion):
    estudio = leccion.tabla["estudio"]
    variables = [dict(id=k, **estudio["variables"][k], dispersion="DE", origen="media")
                 for k in CAMPOS]
    variables.append(dict(id=SALTO, etiqueta="Separación entre las dos presiones",
                          unidad="cmH2O", tabla=None, dispersion=None, origen="resta"))
    return dict(id=leccion.tabla["id"], doi=estudio["doi"], pmcid=estudio["pmcid"],
                grupo=estudio["grupo"], n=estudio["n"], poblacion=estudio["poblacion"],
                estadistico=estudio["estadistico"], momento=estudio["momento"],
                variables=variables, tomas=list(TOMAS), ubicacion=DATOS+"#/estudio/datos_publicados",
                calculo=DATOS+"#/calculo_descriptivo", hipotesis=DATOS+"#/ejemplo_idealizado",
                bibliografia=DATOS+"#/fuentes",
                regla=leccion.tabla["calculo_descriptivo"]["regla"],
                limite=leccion.tabla["calculo_descriptivo"]["limite"])


def estados(leccion):
    registros = [dict(id=r["momento"], origen="media", evento=r["evento"],
                      min_desde_evento=r["min_desde_evento"],
                      registro=f"{DATOS}#/estudio/datos_publicados/{i}",
                      separacion=f"{DATOS}#/calculo_descriptivo/datos_derivados/{i}",
                      mezcla=None, mando=f"op.gas.toma.{i}")
                 for i, r in enumerate(leccion.registros)]
    base = DATOS+"#/ejemplo_idealizado/"
    def caso(clave, registro, mezcla=None, mando=None):
        return dict(id=clave, origen="simulacion", evento=None, min_desde_evento=None,
                    registro=base+registro if registro else None, separacion=None, mezcla=mezcla, mando=mando)
    registros.append(caso("inicio_desde_T1", "inicio_desde_T1"))
    for i, extremo in enumerate(leccion.tabla["ejemplo_idealizado"]["extremos_simulados"]):
        registros.append(caso(extremo["id"], "extremos_simulados/"+str(i), float(i),
                               ("op.gas.aire", "op.gas.carga")[i]))
    registros.append(caso("reparto", None, None, "op.var.mezcla"))
    return registros


def calculo(leccion):
    ejemplo = leccion.tabla["ejemplo_idealizado"]
    pasos = [
        ("reloj", [], "Tiempo de voz, marcas, índice de frase y avance normalizado en su grupo de cámara."),
        ("tabla", [], "Cuatro momentos del grupo C, con medias y desviaciones estándar específicas de cada momento."),
        ("mando", ["reloj"], "Obtener toma, mezcla, aumento y carga a partir de la guía o de la selección libre."),
        ("registro", ["tabla", "mando"], "Seleccionar una sola fila completa sin interpolar mediciones."),
        ("ensayo", ["tabla", "mando"], "Partir de T1 y repartir el aumento de pico de T1 a T2 entre dos componentes."),
        ("presiones", ["registro", "ensayo"], "Elegir entre medición y simulación. Restar la meseta al pico en ambos casos."),
        ("gasometria", ["registro"], "Leer la PaCO₂ arterial solamente si se eligió una toma publicada."),
        ("fase", ["reloj", "mando"], "Tomar la fracción del ciclo visual en el reloj de la guía o el de la exploración."),
        ("curva", ["fase", "presiones"], "Ilustrar una respiración. La curva no predice la gasometría."),
        ("atlas", ["fase", "mando"], "Combinar fase y carga para ilustrar la vecindad del diafragma y la base pulmonar."),
        ("pantalla", ["reloj", "atlas", "curva", "presiones", "gasometria"],
         "Seleccionar perfil, curva, barras o seguimiento. Ocultar las cifras reservadas por la explicación."),
    ]
    return dict(bloques=[dict(id=k, depende=previos, funcion=texto) for k, previos, texto in pasos],
                supuestos=ejemplo["supuestos"], limites=ejemplo["limites"], regla=ejemplo["regla"],
                incremento="d = (PIP[T2] − PIP[T1]) × aumento",
                pico="PIP[T1] + d", meseta="Pplateau[T1] + d × mezcla",
                separacion="PIP − Pplateau", unidad=ejemplo["unidad"],
                origen=ejemplo["lectura"], periodo_visual_s=PERIODO, base_grafica_cmH2O=BASE,
                inicio_pausa=.42, inicio_salida=.59,
                fase="El reloj se inicia de nuevo en las frases 16 y 20. En 19 retrocede desde la fase previa con el aumento.",
                expansion="La fase normalizada crece hasta 0,42. La expansión se mantiene durante la pausa y disminuye desde 0,59.",
                carga="Es una fracción gráfica sin unidades. En el ensayo equivale a mezcla por aumento.",
                traza="La base del dibujo sigue la PEEP fijada en el estudio. La curva y su temporización son ilustrativas.",
                implementacion=CABECERA+"#Curva")


def cambios(leccion, i):
    a, b = leccion.t[i:i+2]
    lista = []
    if i in RAMPAS:
        atributo, inicio, fin, v0, v1 = RAMPAS[i]
        lista.append(dict(tipo="rampa", campo=atributo, desde=v0, hasta=v1,
                          inicio_u=inicio, fin_u=fin, inicio_s=a+inicio*(b-a), fin_s=a+fin*(b-a),
                          primer_instante_s=None, primer_cuadro=None))
    if i in CAMBIOS:
        fraccion, toma0, toma1 = CAMBIOS[i]
        s = a+fraccion*(b-a)
        # El motor vuelve a calcular (t-a)/(b-a). El valor nominal no siempre
        # alcanza la fracción si la operación se redondea en doble precisión.
        efectiva = s
        destino = TOMAS.index(toma1)
        for _ in range(8):
            if leccion.clase(efectiva).toma != destino:
                efectiva = math.nextafter(efectiva, math.inf)
            elif leccion.clase(math.nextafter(efectiva, -math.inf)).toma == destino:
                efectiva = math.nextafter(efectiva, -math.inf)
            else:
                break
        else:
            raise ValueError(f"F7. No se pudo aislar el umbral de la frase {i}")
        fps = leccion.informe["reloj"]["fps"]
        cuadro = math.ceil(efectiva*fps)
        exigir(leccion.clase(cuadro/fps).toma == destino and
               leccion.clase((cuadro-1)/fps).toma == TOMAS.index(toma0), "Primer cuadro de una toma incoherente")
        lista.append(dict(tipo="seleccion", campo="toma", desde=toma0, hasta=toma1,
                          inicio_u=fraccion, fin_u=fraccion, inicio_s=s, fin_s=s,
                          primer_instante_s=efectiva, primer_cuadro=cuadro))
    return lista


def momentos(leccion, i):
    a, b = leccion.t[i:i+2]
    return (("inicio", a), ("mitad", (a+b)*.5), ("limite", math.nextafter(b, -math.inf)))


def punto(leccion, i, nombre, s):
    z = leccion.clase(s)
    dato = leccion.lectura(z)
    ciclo = dato["ciclo"]
    control = Mesa(leccion, s)
    control.mando("op.red.tomar")
    libre = control.vista()["lectura"]
    informe = leccion.informe["frases"][i]["puntos"][nombre]
    exigir(z.indice == i and informe["origen"] == dato["origen_motor"] and informe["toma"] == dato["toma"],
           f"Procedencia discordante en la frase {i} de {nombre}")
    for k, publicacion in (("PIP", "pico_cmH2O"), ("Pplateau", "meseta_cmH2O"), (SALTO, "separacion_cmH2O")):
        exigir(dato["calculo"][k]["valor"] == informe[publicacion], f"Discordancia de {k} en la frase {i}")
    return dict(posicion=nombre, tiempo_s=s, estado=z.clave, toma=dato["toma"], u_guia=z.vista,
                u_frase=z.progreso, reloj_s=z.reloj, fase_visual=ciclo["fase_visual"], expansion=ciclo["expansion"],
                carga_ilustrativa=z.carga, mezcla=dato["mezcla"], aumento=dato["aumento"],
                en_retorno=z.regreso, panel=dato["panel"], estado_manual=libre["estado"],
                plano_manual=libre["plano"], u_manual=libre["vista"], panel_manual=libre["panel"]["panel"],
                referencia=f"{RELOJES}#/frases/{i}/puntos/{nombre}")


def construir_frase(leccion, i):
    fila = {k: v for k, v in leccion.informe["frases"][i].items()
            if k not in ("puntos", "rampa_s", "cambio_de_toma_s")}
    accion, mecanismo, limite = LECTURA[i]
    puntos = [punto(leccion, i, nombre, s) for nombre, s in momentos(leccion, i)]
    panel = puntos[-1]["panel"]
    contexto = "anatomia" if i < 7 else "seguimiento" if i == 30 else "hipotesis" if 16 <= i <= 21 else "grupo"
    modelo = contexto == "hipotesis"
    estados_motor = list(dict.fromkeys(p["estado"] for p in puntos))
    insumos = (["tiempo", "foco", "carga_ilustrativa"] if contexto in ("anatomia", "seguimiento") else
               ["tiempo", "foco", "aumento", "mezcla"] if modelo else ["tiempo", "foco", "toma"])
    if contexto == "anatomia":
        referencias = [ATLAS, MALLA, PANEL+"#Situar"]
    elif contexto == "seguimiento":
        referencias = [PANEL+"#Despues", "op.gas.enlace.3"]
    elif modelo:
        referencias = [DATOS+"#/ejemplo_idealizado", CABECERA+"#Hipotesis", "op.gas.enlace.2"]
    else:
        referencias = [DATOS+"#/estudio/datos_publicados", "op.gas.enlace.0"]
        if i in (25, 26):
            referencias.append("op.gas.enlace.1")
        if 12 <= i <= 15 or i in (22, 23, 31):
            referencias.extend([DATOS+"#/calculo_descriptivo", "op.gas.enlace.2"])
    entrada = dict(contexto=contexto, argumentos=insumos, estados_motor=estados_motor,
                   origen_motor="simulacion" if modelo else "media",
                   tablas_base=[] if contexto in ("anatomia", "seguimiento") else
                   ["T1", "T2"] if modelo else list(TOMAS) if panel["serie"] else
                   list(dict.fromkeys(estados_motor + ([panel["referencia"]] if panel["referencia"] else []))))
    salida = dict(panel=panel["panel"], visibles=panel["visibles"], ocultas=panel["ocultas"],
                  serie=panel["serie"], con_DE=panel["con_DE"], estado_final=puntos[-1]["estado"],
                  al_explorar=puntos[-1]["panel_manual"], transferencia=[],
                  calculadas=["PIP", "Pplateau", SALTO] + ([] if modelo else ["PaCO2"]))
    return dict(**fila, grupo=leccion.bloque[i]["grupo"], foco=fila["plano"],
                pista=leccion.doc["fichas"][i][1], locucion=leccion.doc["frases"][i],
                accion=accion, mecanismo=mecanismo, limite=limite,
                entrada=entrada, salida=salida, referencias=referencias,
                guion=f"{CLASE}#/frases/{i}", cotejo=f"{RELOJES}#/frases/{i}",
                retorno=i == 19, cambios=cambios(leccion, i), puntos=puntos)


def contrato(leccion):
    r = leccion.informe
    reloj = r["reloj"]
    tiempos = dict(duracion_s=reloj["duracion_s"], cuadros=reloj["cuadros"], cuadros_s=reloj["fps"],
                   muestras_s=reloj["muestras_s_original"], muestras_s_aplicacion=reloj["muestras_s_aplicacion"],
                   voz=reloj["huella_original"], aplicacion=reloj["huella_aplicacion"],
                   intervalo=reloj["regla"], lectura=r["lectura"],
                   puntos="Inicio, mitad y límite por la izquierda. El fin de la última frase se puede consultar.",
                   interpolacion="Cada rampa utiliza x² × (3 − 2x) con x normalizada a su tramo y limitada a [0, 1]. "
                                 "El cambio de toma es discreto. El tiempo nominal se conserva en inicio_s. "
                                 "primer_instante_s indica el primer valor de doble precisión que activa la nueva toma.")
    validacion = dict(transcripcion=TRANSCRIPCION, control=VERIFICAR, tablas=DATOS, informe=RELOJES,
                      comparador=CONTROL, muestras=len(leccion.control.instantes(leccion.doc, leccion.t)),
                      regla="El contraste se rehace desde el CSV verificado y las cuatro filas de la cabecera. "
                            "Se contrastan los fotogramas, las fronteras y el interior de las rampas.",
                      nativo="python -B abdomen/cotejar_motor.py --nativo")
    planos = [dict(foco=k, nombre=nombre, rotulos=list(nombres))
              for k, (nombre, nombres) in enumerate(PLANOS)]
    return dict(id=r["id"], titulo=r["titulo"], capitulo=r["capitulo"], comando="bypass abdomen",
                modo=r["modo"], provisional=leccion.doc["provisional"], independiente=True,
                alcance="Lección gástrica accesoria. No añade etapas al bypass ni modifica sus cálculos.",
                fuentes=[dict(ruta=alias, sha256=huella) for alias, huella in leccion.hechos.items()],
                tabla=catalogo(leccion), verificacion=validacion, reloj=tiempos, planos=planos,
                grupos=leccion.grupos, manual=instrucciones(leccion), calculo=calculo(leccion),
                estados=estados(leccion), pasos=[construir_frase(leccion, i) for i in range(N)])


def verificar(leccion, docs, contenido):
    """Con las pistas disponibles comprueba formato y huellas sin reproducir audio."""
    v = leccion.control
    pistas = v.audios(docs, contenido, leccion.doc, leccion.t)
    n, error = leccion.cotejar()
    return dict(pistas=pistas, instantes=n, diferencia_maxima=error)


def validar(seccion, leccion):
    esperado = contrato(leccion)
    for k in esperado:
        exigir(k in seccion and seccion[k] == esperado[k], "Difiere el campo " + k)
    exigir(seccion.keys() == esperado.keys(), "Hay campos ajenos al contrato")
    existentes = set()
    for nodo in seccion["calculo"]["bloques"]:
        exigir(nodo["id"] not in existentes and set(nodo["depende"]) <= existentes,
               "Ciclo o nodo desconocido en el cálculo")
        existentes.add(nodo["id"])
    ids = {x["id"] for x in seccion["estados"]}
    for f in seccion["pasos"]:
        exigir(all(z["estado"] in ids and z["estado_manual"] in ids for z in f["puntos"]),
               "Un estado no tiene respaldo")
        exigir(not set(f["salida"]["visibles"]) & set(f["salida"]["ocultas"]),
               "Alguna cifra figura como visible y oculta a la vez")
        exigir(not f["salida"]["transferencia"], "La lección gástrica no modifica el caso coronario")


def resolver_estado(leccion, estado):
    """Solo las consultas materializan las filas de contraste.json."""
    resultado = dict(estado)
    for campo in ("registro", "separacion"):
        ruta = estado[campo]
        if ruta:
            ref, ancla = ruta.split("#/", 1)
            exigir(ref == DATOS, "El estado debe proceder de la tabla de respaldo")
            valor = leccion.tabla
            for k in ancla.split("/"):
                valor = valor[int(k)] if isinstance(valor, list) else valor[k]
            resultado["datos_" + campo] = valor
    return resultado


def consultar_frase(leccion, i):
    exigir(type(i) is int and 0 <= i < N, "El índice de frase debe estar entre 0 y 31")
    f = construir_frase(leccion, i)
    pertinentes = set(f["entrada"]["tablas_base"])
    if f["entrada"]["contexto"] == "hipotesis":
        pertinentes.update(f["entrada"]["estados_motor"])
        if i == 21:
            pertinentes.add("cambio_bajo_flujo")
    if i in (22, 23, 31):
        pertinentes.update(("T1", "T2", "cambio_bajo_flujo", "cambio_de_meseta"))
    lista = [resolver_estado(leccion, x) for x in estados(leccion) if x["id"] in pertinentes]
    respuesta = dict(frase=f, estados=lista, modo="F7", capitulo="by_abdomen",
                     foco=PLANOS[f["foco"]][0], intervalo=leccion.informe["reloj"]["regla"],
                     enlaces=[dict(orden=f"op.gas.enlace.{k}", url=url)
                              for k, url in enumerate(leccion.enlaces) if f"op.gas.enlace.{k}" in f["referencias"]])
    if pertinentes:
        respuesta["tabla"] = catalogo(leccion)
        respuesta["lecturas"] = [dict(posicion=k, tiempo_s=s, lectura=leccion.lectura(leccion.clase(s)))
                                 for k, s in momentos(leccion, i)]
    if f["entrada"]["contexto"] == "hipotesis" or i in (22, 23, 31):
        respuesta["modelo"] = calculo(leccion)
    return respuesta


def instante(leccion, s):
    mesa = Mesa(leccion, s)
    i = mesa.z.indice
    guia = mesa.vista()
    mesa.mando("op.red.tomar")
    accion, mecanismo, limite = LECTURA[i]
    return dict(modo="F7", indice=i, numero=i+1, tiempo_s=s, titulo=leccion.doc["fichas"][i][0],
                accion=accion, mecanismo=mecanismo, limite=limite, guia=guia,
                al_tomar_control=mesa.vista(), referencia=f"{RELOJES}#/frases/{i}")


def manual(leccion, segundo, secuencia):
    """Parte de Explorar este instante. Respeta el orden de mandos y avances indicado."""
    t0 = leccion.t[31] if segundo is None else segundo
    mesa = Mesa(leccion, t0)
    mesa.mando("op.red.tomar")
    for k, x in secuencia:
        if k == "avanzar":
            mesa.avanzar(x)
        elif k == "accion":
            mesa.mando(x)
        else:
            exigir(k == "barra" and x.partition("=")[0] in ("op.var.guia", "op.var.mezcla"),
                   "Barra ajena al modelo abdominal")
            mesa.mando(x)
    informe = mesa.vista()
    informe.update(origen_guia_s=t0, accion_inicial="op.red.tomar",
                   secuencia=[dict(tipo=tipo, valor=val) for tipo, val in secuencia])
    return informe
