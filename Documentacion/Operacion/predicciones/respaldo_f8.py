"""Lee las declaraciones y los enlaces de F8 sin ejecutar el visor ni hacer búsquedas."""
from __future__ import annotations

import hashlib
import re
import sys
from pathlib import Path

sys.dont_write_bytecode = True
AQUI = Path(__file__).resolve().parent
PUBLICADO = (AQUI.parent.name.casefold() == "operacion"
             and AQUI.parent.parent.name.casefold() == "documentacion")
APP = AQUI.parents[2] if PUBLICADO else AQUI.parents[1] / "A2/Astra"
MOTOR = APP / "Source/BodyDesign"
CONTRATO = AQUI.parent / ("contrato" if PUBLICADO else "contrato4")
PRUEBA = AQUI.parent / ("circuito/pruebaPrediccion.cpp" if PUBLICADO else "probarPrediccion28.cpp")
if not (CONTRATO / "generar.py").is_file():
    raise FileNotFoundError("Falta la carpeta del contrato de Operación 1.3")
sys.path.insert(0, str(CONTRATO))
try:
    import generar as g
finally:
    sys.path.remove(str(CONTRATO))

PRED = "motor/AstraPrediccion.h"
RUTAS = "motor/AstraRutasPractica.h"
TARJETAS = "motor/AstraOperacionPrediccion.cpp"
ACCIONES = "motor/AstraOperacion.cpp"
PANEL = "motor/AstraOperacionInterfaz.cpp"
ENLACE = "motor/AstraOperacionEnlace.cpp"
GAS = "motor/AstraOperacionAbdomen.cpp"
PRESION = "motor/AstraPresionAbdominal.h"
CIFRAS = "motor/AstraRelacionesRed.h"
BASE = "motor/AstraEnlaceFisiologico.h"
CALCULO = "motor/AstraOrganosEnRed.h"
MAESTRO = "contrato/pasos.json"
PRUEBA_NATIVA = "circuito/pruebaPrediccion.cpp"
NOTAS = ("practica", "vinculo", "abdomen")
ENTRADAS = (PRED, RUTAS, TARJETAS, ACCIONES, PANEL, ENLACE, GAS, PRESION, CIFRAS, BASE,
            CALCULO, "motor/AstraOperacion.h", "motor/AstraOperacionTinta.h",
            "motor/AstraCircuitoPuente.h", "motor/AstraLatido.h", MAESTRO,
            "operacion/laboratorio.json", "operacion/vinculo.json", "operacion/abdomen.json",
            "motor/AstraOperacionPractica.cpp", "motor/AstraOperacionVista.cpp", "motor/AstraExplicarCifra.inl",
            "contrato/generar.py", "contrato/abdomen_docente.py", "contrato/practica_docente.py",
            "contrato/casos_docente.py", "contrato/comparacion_docente.py",
            "contrato/calculo_docente.py", "contrato/lectura_docente.py", "contrato/vinculo_docente.py")
ENTRADAS = tuple(dict.fromkeys((*ENTRADAS,*g.abdomen.ENTRADAS)))
ENTRADAS_MANDO = dict(Aorta="pam", Diferencia="delta", Nativa="gn", Directa="gp", Tono="tono",
                       Sistole="vs", Auricula="pai", Venosa="pvc", Perdida="perdida", Carga="carga")
CAMPOS = {"r.Ciclo.Media": "media_puente", "r.Ciclo.MediaLecho": "media_region",
          "r.Gasto": "gc", "r.Gradiente": "gradiente", "r.Aporte": "do2", "r.Pulmonar": "papm"}


def exigir(valor, mensaje):
    if not valor:
        raise ValueError("F8. " + mensaje)
    return valor


def ubicar(alias):
    if alias == PRUEBA_NATIVA:
        return PRUEBA
    raiz, nombre = alias.split("#", 1)[0].split("/", 1)
    if raiz == "contrato":
        return CONTRATO / nombre
    if raiz == "motor":
        return MOTOR / nombre
    return g.archivo(alias)


def texto(alias):
    return ubicar(alias).read_text("utf-8-sig")


def huella(alias):
    h = hashlib.sha256()
    with ubicar(alias).open("rb") as f:
        for bloque in iter(lambda: f.read(65536), b""):
            h.update(bloque)
    return h.hexdigest()


def fuentes():
    archivos = [dict(ruta=alias, sha256=huella(alias)) for alias in
                (PRED, RUTAS, TARJETAS, PRESION, CIFRAS, BASE, CALCULO,
                 "motor/AstraCircuitoPuente.h", "motor/AstraLatido.h", MAESTRO)]
    return dict(archivos=archivos, verificaciones=list(ENTRADAS),
                referencia_opcional=PRUEBA_NATIVA, version_contrato=g.VERSION)


def bloque(s, inicio, fin):
    pos = s.find(inicio)
    exigir(pos >= 0, "Falta la declaración " + inicio)
    pos += len(inicio)
    hasta = s.find(fin, pos)
    exigir(hasta >= 0, "Falta el fin de bloque " + fin)
    return s[pos:hasta]


def capturar(s, patron):
    return exigir(re.search(patron, s, re.S), "Cambió la declaración " + patron)[1]


def literal(s):
    """Acepta constantes C++ numéricas, booleanos y cocientes de literales sin evaluar código."""
    s = s.strip()
    if s in ("true", "false"):
        return s == "true"
    exigir(re.fullmatch(r"-?(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+)(?:\s*/\s*(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+))?", s),
           "Expresión fuera del formato previsto " + s)
    a, sep, b = s.partition("/")
    if not sep and "." not in a:
        return int(a)
    if sep:
        exigir(float(b) != 0., "División por cero en los mandos")
    return float(a)/float(b) if sep else float(a)


def validar_codigo():
    reglas = {
        PRED: ("Fraccion*Fraccion*(3.-2.*Fraccion)", "Fraccion>=1.-1.e-10",
               "AstraEnlaceFisiologico::Entre(D.Inicial,D.Final,Mezcla())",
               "Decimales==0?1.:Decimales==1?10.:100.", "std::round(Lectura(antes)*factor)",
               "std::round(Lectura(ahora)*factor)", "y>x?Cambio::Sube:y<x?Cambio::Baja:Cambio::Igual",
               "Baja=0,Igual=1,Sube=2,Pendiente=3", "Etapa!=Fase::Pregunta||opcion<0||opcion>2",
               "if(Etapa==Fase::Retorno)Empezar(Caso)"),
        BASE: ("ini*(1.-t)+fin*t", "b.Acoplar,mezcla(a.Perdida,b.Perdida)", "r.Pulmonar=x.Auricula+RVP*r.Gasto",
               "r.Gradiente=x.Aorta-x.Venosa", "r.Gasto=x.Sistole*FC/1000.", "r.Aporte=r.Gasto*10.*Contenido"),
        CALCULO: ("v.Aorta=z.PA", "r.Ciclo=F::Flujo::Resolver(r.Rama,v.Aorta,v.Venosa,z.Onda)",
                  "r.R=(r.AP-r.AI)/r.Qp"),
        TARJETAS: ("if(!Prediccion.Activa())", "DesdePrediccion", "Prediccion.Empezar(indice)",
                   "Recalcular(Prediccion.D.Inicial)", "CorteRed=indice==3", "FaltaRegistro=SenalAntes=false",
                   "m.Anticipar(i)", "RelojRed=Reloj;AntesDeVolver=Viaje", "SenalAntes=FaltaRegistro;Comparacion=Vivo",
                   "FaltaRegistro=m.Desconectada()", "if(NotasRed)return", "m.Recuperar()",
                   "Recalcular(m.D.Inicial);Alterado=Comparacion=Vivo", "Prediccion={};DesdePrediccion={}",
                   "Recalcular(v.U);Reloj=v.Tiempo", "op.probar.anterior", "op.probar.siguiente",
                   "m.Etapa!=FPasoP::Medido", "op.probar.foco", "op.probar.efecto",
                   "if(m.Rebobinar())", "OrdenRed(a,accion,valor);RedPausa=false",
                   "numero>APred::Cantidad", "numero==8?17:20", "Meseta.Caso!=numero-8",
                   "ConfigurarPrediccion(a,numero-1)", "op.red.guardar", "op.red.base", "op.red.modo",
                   "op.red.senal", "op.var.", "op.red.demo", "m.Caso==0"),
        ENLACE: ("AstraEnlaceFisiologico::Entre(Previa,Comparacion.U,k)", "FMath::SmoothStep(0.,1.,VueltaRed)",
                 "FaltaRegistro=SenalAntes", "if(NotasRed)return", "VueltaRed+dt/",
                 "preguntaActiva=Prediccion.Etapa==AstraPrediccion::Fase::Pregunta",
                 "if(Prediccion.Activa())CuadernoPrediccion", "op.experimento"),
        GAS: ("Meseta.Anterior=m", "m=Meseta.Anterior", "Meseta.Caso=caso;Meseta.Eleccion=-1",
              "m.Repartir(double(caso));m.Pausa=false;m.Vista.Tiempo=0.", "preparar(1-Meseta.Caso)",
              "if(m.Vuelta>=0.)returntrue", "m.Rebobinar();Meseta.Eleccion=-1", "preparar(Meseta.Caso)",
              "!Meseta.Respondida()&&m.Vista.Aumento>.99", "m.Pausa=true",
              "valor.Meseta>base.Meseta+.01?1:0", "ocultar=!inicial&&!retorno&&!responde",
              "h0=G::Hipotesis(0.),h1=G::Hipotesis(1.)", "SA::Lectura(p,z,x,y+71.,w,ocultar)",
              "op.meseta.0", "op.meseta.1", "op.meseta.otra", "op.meseta.repetir",
              "a.Pausa=r.Pausa", "if(!m.Libre&&!a.Pausa)a.IniciarVoz()"),
        PRESION: ("Datos[0].Pico.Media+d,Datos[0].Meseta.Media+d*Uno(parteElastica)",
                  "Vista.Aumento=1.;Vista.Carga=Vista.Mezcla", "Vuelta=Uno(Vuelta+dt/2.)",
                  "Vista.Tiempo=Vista.Carga=Vista.Aumento=0.", "if(!Libre||Fuentes)return"),
        ACCIONES: ("op.experimento", "op.meseta", "op.probar.0", "op.probar.1", "op.probar.2",
                   "op.practicar.", "op.hallado.", "PracticaDe(o.Busca.Resultados[i])", "o.AbrirPractica(a,practica)",
                   "r.Comando,r.FraseOperacion", "o.Enlace>=0&&!o.Demostracion&&!o.ClaseAbdomen",
                   "o.MandarPrediccion(a,c,f)",
                   "o.PreguntarEnAbdomen(a,c)", "digito.Len()!=1", "AbrirPractica(a,FCString::Atoi(*digito))"),
        PANEL: ("PRÁCTICARELACIONADA", "op.practicar.", "op.hallado.", "constintpractica=PracticaDe(r)",
                "FMath::Min(Busca.Resultados.Num(),6)"),
        RUTAS: ("serie==a.De&&a.Inicio<=frase&&frase<=a.Fin", "returna.Practica", "return0;"),
    }
    for archivo, esperadas in reglas.items():
        compacto = re.sub(r"\s+", "", re.sub(r"//[^\n]*", "", texto(archivo)))
        for elemento in esperadas:
            exigir(elemento in compacto, f"Revisar {archivo}, cambió {elemento}")


def datos_red():
    """Interpreta únicamente los campos admitidos de Datos, Mandos y Experimento."""
    cabecera = texto(PRED)
    iniciales = bloque(texto(BASE), "struct Mandos {", "\n};")
    defaults = dict(re.findall(r"\b(\w+)\s*=\s*([0-9.]+|true|false)\s*[,;]", re.sub(r"//[^\n]*", "", iniciales)))
    exigir(set(defaults) == set(ENTRADAS_MANDO) | {"Acoplar"}, "Mandos no reconocidos")
    n = int(capturar(cabecera, r"constexpr int Cantidad\s*=\s*(\d+)"))
    exigir(n == 7, "Se revisará la cantidad de ensayos de la red")
    base = bloque(cabecera, "struct Datos {", "double Lectura(")
    datos = {k: literal(v) for k, v in re.findall(r"(\w+)\s*=\s*(\w+)[,;]", base)}
    exigir(set(datos) == {"Celda", "VerDesenlace", "Decimales", "PierdeSenal"}, "Cambió Datos")
    formulas = {int(k): CAMPOS[v] for k,v in re.findall(r"case\s+(\d+):\s*return\s+([\w.]+);",
                bloque(cabecera, "double Lectura(", "Cambio Direccion("))}
    pre = bloque(cabecera, "inline Datos Experimento(int i){", "d.Final=d.Inicial;")
    reglas = re.findall(r"if\s*\(([^)]+)\)\s*d\.Inicial\.(\w+)\s*=\s*([^;]+);", pre)
    exigir(len(reglas) == pre.count("d.Inicial."), "Inicialización no reconocida")
    casos = bloque(cabecera, "switch(i){", "\n    }")
    acciones = {k.strip(): v for k,v in re.findall(r"(case\s+\d+|default):([^:]*?)break;", casos, re.S)}
    exigir(len(acciones) == n and "default" in acciones, "Revisar los casos de la red")
    preguntas = bloque(texto(TARJETAS), "constexpr Pregunta Casos[]{", "\n};")
    fichas = re.findall(r'TEXT\("([^"]*)"\)', preguntas)
    exigir(len(fichas) == n*5, "Las tarjetas y el número de predicciones difieren")
    resultado = []
    for indice in range(n):
        valores = {k:literal(v) for k,v in defaults.items()}
        for condicion, k, val in reglas:
            exigir(k in valores and re.fullmatch(r"i==\d+(?:\|\|i==\d+)*", condicion),
                   "Cambió la condición inicial " + condicion)
            if indice in [int(x) for x in re.findall(r"i==(\d+)", condicion)]:
                valores[k] = literal(val)
        info = datos.copy()
        final = valores.copy()
        paso = acciones.get(f"case {indice}", acciones["default"])
        for declaracion in paso.strip().split(";"):
            if not declaracion.strip():
                continue
            cambio = exigir(re.fullmatch(r"d\.(Final\.)?(\w+)\s*=\s*(.+)", declaracion.strip()),
                             "Cambio de estado no reconocido")
            diccionario = final if cambio[1] else info
            exigir(cambio[2] in diccionario, "Mando ajeno a Datos")
            diccionario[cambio[2]] = literal(cambio[3])
        modo = "F6" if valores["Acoplar"] else "F5"
        campos = g.modelo.F6 if modo == "F6" else g.modelo.F5
        def tomar(dic):
            return {alias: dic[k] for k, alias in ENTRADAS_MANDO.items() if alias in campos}
        antes, despues = tomar(valores), tomar(final)
        cambios = [k for k in antes if antes[k] != despues[k]]
        exigir(len(cambios)+int(info["PierdeSenal"]) == 1, "Se esperaba un único cambio")
        titulo, accion, variable, unidad, motivo = fichas[indice*5:indice*5+5]
        resultado.append(dict(caso=indice, modo=modo, inicial=antes, final=despues,
                              cambio=cambios[0] if cambios else "registro",
                              celda=info["Celda"], desenlace=info["VerDesenlace"],
                              clave=formulas[info["VerDesenlace"]], decimales=info["Decimales"],
                              pierde=info["PierdeSenal"], titulo=titulo, accion=accion, variable=variable,
                              unidad=unidad, motivo=motivo))
    return resultado


def extraer_gas():
    panel = bloque(texto(GAS), "void OP::MesetaEnPantalla", "if(m.Fuentes)SA::Fuentes")
    alternativas = re.findall(r'carga\?TEXT\("([^"]*)"\):\s*TEXT\("([^"]*)"\)', panel)
    exigir(len(alternativas) == 5, "Revisar las alternativas del panel de meseta")
    titulo = capturar(panel, r'TEXT\("(¿[^"]+\?)"\)')
    consigna = capturar(panel, r'TEXT\("(Elegí la meseta[^"]+)"\)')
    limite = capturar(panel, r'TEXT\("(Dos escenarios ideales[^"]+)"\)')
    controles = re.findall(r"Num\(h[01]\.Meseta\)\+TEXT\(\"([^\"]+)\"\),TEXT\(\"(op\.meseta\.[01])\"\)", panel)
    exigir(len(controles) == 2, "Cambió el orden de las opciones de meseta")
    return [dict(caso=i, modo="F7", titulo=titulo, accion=alternativas[1][1-i], pregunta=consigna,
                 pista=alternativas[2][1-i], motivo=alternativas[3][1-i], limite=limite,
                 controles=[dict(texto=et.strip(), comando=accion) for et,accion in controles])
            for i in range(2)]


def duraciones():
    cab = texto(PRED)
    red = texto(ENLACE)
    gas = texto(GAS)
    presion = texto(PRESION)
    periodo = float(capturar(presion, r"const double f=t/([\d.]+)-std::floor"))
    return dict(avance_s=float(capturar(cab, r"Fraccion\+=dt/([\d.]+)")),
                desconexion_u=float(capturar(cab, r"D.PierdeSenal&&Fraccion>=([\d.]+)")),
                regreso_red_s=float(capturar(red, r"VueltaRed\+dt/([\d.]+)")),
                regreso_meseta_s=float(capturar(presion, r"Vuelta\+dt/([\d.]+)")),
                respiracion_s=periodo, fase_pausa=float(capturar(gas, r"m.Vista.Tiempo=4.5\*([\d.]+);")),
                umbral_meseta_cmH2O=float(capturar(gas, r"valor.Meseta>base.Meseta\+([\d.]+)\?1:0")))


def rutas(doc):
    """Deja los vacíos del índice como tales. Los extremos del C++ son inclusivos."""
    cab = texto(RUTAS)
    cpp = texto(TARJETAS)
    origen = bloque(cpp, "int OP::PracticaDe(", "const TCHAR* OP::NombrePractica(")
    exigir(not any(k in origen for k in ("Puntaje", "TextoRelato", "Pregunta", "Titulo", "Nivel")),
           "La relación ya no se limita al identificador y la frase")
    nombres = re.findall(r'TEXT\("([^"]*)"\)', bloque(cpp, "const TCHAR* nombres[]={", "};"))
    total = int(capturar(cab, r"constexpr int Total=(\d+);"))
    exigir(len(nombres) == total+1 and total == 9 and nombres[0] == "", "Número o título de práctica no reconocido")
    por_comando = {doc[k]["comando"]: k for k in NOTAS}
    series = {serie: comando for comando, serie in re.findall(
        r'if\(c==TEXT\("([^"]+)"\)\)return Rutas::Buscar\(Rutas::Serie::(\w+),r.FraseOperacion\);', origen)}
    exigir(set(series.values()) == set(por_comando), "Las lecciones de F4 cambiaron")
    indices = {c: {} for c in por_comando}
    filas = []
    for serie, inicio, fin, numero in re.findall(r"\{Serie::(\w+),(\d+),(\d+),(\d+)\}", cab):
        a, b, n = int(inicio), int(fin), int(numero)
        cmd = series[serie]
        k = por_comando[cmd]
        exigir(0 <= a <= b < len(doc[k]["pasos"]) and 1 <= n <= total, "Intervalo de F4 inválido")
        for i in range(a, b+1):
            exigir(i not in indices[cmd], "Dos destinos para la misma frase")
            indices[cmd][i] = n
        filas.append(dict(comando=cmd, guia=k, desde=a, hasta=b, practica=n))
    exigir(len(filas) == cab.count("{Serie::"), "Hay una fila de rutas sin resolver")
    pasos = {q["comando"]: q["id"] for q in doc["pasos"]}
    directas = []
    for condicion, n in re.findall(r'if\(([^\n]+?)\)return (\d+);', origen):
        for cmd in re.findall(r'c==TEXT\("([^"]+)"\)', condicion):
            exigir(cmd in pasos and 1 <= int(n) <= total, "Etapa de F4 desconocida " + cmd)
            directas.append(dict(comando=cmd, etapa=pasos[cmd], practica=int(n)))
    exigir(len(set(x["comando"] for x in directas)) == len(directas) and
           len(directas)+len(series) == origen.count("c==TEXT("), "Faltan asociaciones de etapas")
    exigir({r["practica"] for r in filas+directas} == set(range(1, total+1)),
           "Una práctica queda sin ninguna relación de F4")
    sin = [dict(comando=cmd, indices=[i for i in range(len(doc[guia]["pasos"])) if i not in indices[cmd]])
           for cmd,guia in por_comando.items()]
    return dict(relato="op.hallado.", practica="op.practicar.", posiciones=6,
                regla="Solo se leen Comando y FraseOperacion del resultado. Los intervalos son inclusivos. "
                      "Una fila sin relación conserva el acceso al relato. Su puntuación y posición no cambian.",
                intervalos=filas, etapas=directas, sin_practica=sin,
                codigo=[RUTAS+"#Pasos", TARJETAS+"#PracticaDe", PANEL+"#PRÁCTICA RELACIONADA",
                        ACCIONES+"#Orden"]), nombres


def relacion(rutas_f4, comando, frase=None, posicion=None):
    exigir(frase is None or type(frase) is int, "FraseOperacion requiere índice entero")
    exigir(posicion is None or (type(posicion) is int and 0 <= posicion < rutas_f4["posiciones"]),
           "La posición de F4 debe estar entre 0 y 5")
    n = next((e["practica"] for e in rutas_f4["etapas"] if comando == e["comando"]), None)
    if n is None and frase is not None:
        n = next((e["practica"] for e in rutas_f4["intervalos"] if comando == e["comando"] and
                  e["desde"] <= frase <= e["hasta"]), None)
    return dict(comando=comando, frase=frase, posicion=posicion, practica=n,
                abrir_relato=rutas_f4["relato"]+str(posicion) if posicion is not None else None,
                abrir_practica=rutas_f4["practica"]+str(posicion) if posicion is not None and n else None,
                acceso_directo=f"bypass practica {n}" if n else None)


def signos_de_prueba():
    """Referencia externa opcional. La respuesta real deriva del modelo, nunca de esta lista."""
    if not PRUEBA.is_file():
        return None
    lista = capturar(texto(PRUEBA_NATIVA), r"const int signos\[\]\s*=\s*\{([^}]+)\}")
    return [int(i) for i in lista.split(",")]


class Fuente:
    def __init__(self):
        exigir(g.AQUI == CONTRATO and g.MOTOR == MOTOR, "El cálculo se importó de otra instalación")
        validar_codigo()
        self.doc = g.leer(g.DESTINO)
        exigir(self.doc["version"].startswith("1.3."), "Se necesita el contrato de Operación 1.3")
        exigir(self.doc["conexiones"] == g.conexiones(), "Actualizar las quince celdas del contrato")
        self.clock = duraciones()
        self.rutas, self.nombres = rutas(self.doc)
        self.casos = datos_red()+extraer_gas()
        self.f7 = g.abdomen.Leccion(g.archivo)
        g.abdomen.validar(self.doc["abdomen"], self.f7)
        g.modelo.configurar(g.archivo(g.CALC))
        self.celdas = self.doc["conexiones"]["celdas"]
        for k, guia in zip(NOTAS, ("laboratorio", "vinculo", "abdomen")):
            archivo = g.leer(g.ACTIVOS/(guia+".json"))
            exigir(archivo["provisional"] is False, "La guía aún no es definitiva")
            frases = self.doc[k]["pasos"]
            exigir(len(frases) == len(archivo["frases"]), "Cantidad de frases distinta")
            for i, paso in enumerate(frases):
                exigir(paso["indice"] == i and paso["locucion"] == archivo["frases"][i] and
                       paso["huella"] == archivo["huellas"][i], "Revisar la versión de la guía " + guia)
        for ficha in self.casos[:7]:
            exigir(self.celdas[ficha["desenlace"]]["id"] == ficha["clave"],
                   "El valor de desenlace no coincide con la celda")
        opciones = bloque(texto(TARJETAS), "static const TCHAR* Cambio(int k)", "\n}")
        self.opciones = re.findall(r'TEXT\("([^"]+)"\)', opciones)
        exigir(len(self.opciones) == 3, "Se requieren tres respuestas para la red")

    def id(self, numero):
        exigir(type(numero) is int and 1 <= numero <= len(self.casos), "El número está fuera de 1 a 9")
        caso = self.casos[numero-1]
        return ("meseta_" if caso["modo"] == "F7" else "red_")+str(caso["caso"]+1)

    def numero(self, clave):
        for n in range(1, len(self.casos)+1):
            if str(clave) in (str(n), self.id(n)):
                return n
        raise ValueError("F8. Elegí un número del 1 al 9 o un identificador documentado")

    def clave_f4(self, comando, frase, posicion):
        return relacion(self.rutas, comando, frase, posicion)
