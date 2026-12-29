"""Compara resúmenes de dos cohortes con ciclos ya calculados. No escribe ni controla el visor."""
from __future__ import annotations

import csv
import hashlib
import math
import re
from collections import defaultdict
from statistics import fmean

RUTA = "calibracion/"
GRUPO, EXTERNA, CONTEXTO, PARAMETROS, ONDAS, RESULTADOS, CAMBIOS = (
    RUTA + n + ".csv" for n in ("datos_ajuste", "datos_externos", "contexto", "parametros",
                                "ciclos_simulados", "resultados", "cambios"))
BASE, SIMULADOR, AJUSTE = (RUTA + n for n in ("AstraCircuitoPuente_base.h", "CircuitoEnsayo.h", "ajuste.cpp"))
TABLAS = (GRUPO, EXTERNA, CONTEXTO, PARAMETROS, ONDAS, RESULTADOS, CAMBIOS)
PULSO, RELOJ, PANEL = ("motor/AstraPulsoCalibrado.h", "motor/AstraCompararCaudal.h", "motor/AstraOperacionEstudio.cpp")
ENTRADAS = TABLAS + (BASE, SIMULADOR, AJUSTE, PULSO, RELOJ, PANEL)
SERIES = ("halfwerk_ocluida", "halfwerk_abierta", "leviner_request")
MODELOS = ("condiciones", "ajuste", "transmural")
ETIQUETAS = ("Sin ajuste", "Ajuste de caudal", "Con compresión")
CONDICIONES = ("Halfwerk · vía interrumpida", "Halfwerk · vía abierta", "REQUEST · comparación externa")
INICIO = {"mediciones": 1, "externa": 2}
DA = ("ocluida", "abierta")
MITRAL, AORTICA, BASE_S = .174, .452, .8
N = 200
CABECERA = ("t_s", "P_aorta_mmHg", "P_origen_mmHg", "P_externa_mmHg", "P_reserva_mmHg", "P_union_mmHg",
            "Q_injerto_mL_min", "Q_nativa_mL_min", "Q_lecho_mL_min", "Q_salida_mL_min")
MAGNITUDES = ("Q", "PI", "DF")


def exigir(ok, mensaje):
    if not ok:
        raise ValueError("Comparación. " + mensaje)


def igual(x, y, detalle):
    exigir(math.isclose(x, y, abs_tol=1.e-8, rel_tol=1.e-10), detalle)


def numero(x):
    n = float(x)
    exigir(math.isfinite(n), "Dato no finito")
    return n


def tabla(archivo, clave):
    with archivo(clave).open("r", encoding="utf-8-sig", newline="") as f:
        lector = csv.DictReader(f)
        columnas = lector.fieldnames
        exigir(columnas and len(columnas) == len(set(columnas)), "Encabezado duplicado en " + clave)
        for r in lector:
            exigir(None not in r and None not in r.values(), "Fila incompleta en " + clave)
            yield r


def indice(archivo, clave, columnas, esperados):
    datos = {}
    for r in tabla(archivo, clave):
        k = tuple(r[n] for n in columnas)
        if len(k) == 1:
            k = k[0]
        if k not in esperados:
            continue
        exigir(k not in datos, "Fila duplicada en " + clave)
        datos[k] = r
    exigir(set(datos) == set(esperados), "Falta una fila en " + clave)
    return datos


def comprobar_fuentes(archivo):
    # Se verifican las constantes, las entradas de la calibración y la convención de la onda estática.
    t = {
        BASE: ("intN=200;", "doublePeriodo=.8,Paso=Periodo/N;",
               "CierreMitral=.174,AperturaAortica=.261,CierreAortica=.452",
               "GpMax=3.6,GnMax=9.,Ga=3.,Gv=1.45,Distensibilidad=.0014,Pv=6."),
        SIMULADOR: ("S.FactorTiempo=75./C.Frecuencia;", "C.Transmural?S.P[J].Externa-S.P[I].Externa:0.",
                    "Diast+=AntesDe(X,Y,CierreMitral/Paso-I)+(Pos-AntesDe(X,Y,CierreAortica/Paso-I));",
                    "S.IndicePI=(S.Maximo-S.Minimo)/S.Media", "100.*Diast/Directo"),
        AJUSTE: ('ajustar(grupo,dato(ajustes.at("halfwerk_ocluida"),"Q_mL_min"),'
                 'dato(ajustes.at("halfwerk_abierta"),"Q_mL_min"))',
                 'transmural.Transmural=true;', '{"condiciones",grupo,mandoBase},{"ajuste",grupo,m},'
                 '{"transmural",transmural,m}'),
        RELOJ: ("Duracion=60./63.", "Lectura=1./6.", "Grupo=Retorno=externa?2:1", "Variante=1;Medida=0;Sonda=Pausa=false",
                "g==0?0.:par.Nativa", "Referencia=Variante==1?Serie:Calcular(Grupo,1)", "Fraccion=Limite(u);Pausa=true",
                "if(Fraccion<.005){Reiniciar();return;}", "Retroceso-=segundos/.85;",
                "Fraccion=Origen*Retroceso*Retroceso*(3.-2.*Retroceso);", "std::floor(t+1.e-12)",
                "Fraccion<FinLlenado||Fraccion>=FinEyeccion", "if(!Retroceso)Pausa=!Pausa"),
        PANEL: ('TEXT("op.estudio.paso.")+ind)g=i;', 'TEXT("op.estudio.variante.")+ind)v=i;',
                'TEXT("op.estudio.medida.")+ind)e.Medida=i;', 'TEXT("op.estudio.pausa")){e.Alternar();',
                'TEXT("op.var.secuencia")){e.Posicion(valor);', 'e.Rebobinar();', 'e.Sonda=!e.Sonda;',
                'g=(g+2)%3;', 'g=(g+1)%3;', 'grupo.Q,serie.Media',
                'grupo.DF,serie.Diastolica', 'constdoubledif=sim-q;', 'grupo.ConFraccion'),
        "motor/AstraOperacion.h": ('GrupoEstudio()const{returnEs(TEXT("mediciones"))||Es(TEXT("externa"));}',),
        "motor/AstraOperacion.cpp": ('Estudio.Tick(dt);Lector.Reloj=Estudio.Reloj();',
                                     'EKeys::D)returnc(TEXT("op.estudio.detalle"))',
                                     'EKeys::SpaceBar)returnc(TEXT("op.estudio.pausa"))',
                                     'EKeys::R)returnc(TEXT("op.estudio.volver"))',
                                     'EKeys::Right)returnc(TEXT("op.estudio.siguiente"))',
                                     'EKeys::Left)returnc(TEXT("op.estudio.anterior"))'),
        "motor/AstraOperacionCaso.cpp": ('visor.Empezar(false,0);Estudio.Empezar(Es(TEXT("externa")))',
                                         'if(GrupoEstudio())returnAccionEstudio(a,cmd,posicion);',
                                         'Seleccionar(a,vaso?1:5);'),
    }
    for clave, campos in t.items():
        programa = "".join(archivo(clave).read_text("utf-8-sig").split())
        for fragmento in campos:
            exigir(fragmento in programa, "Revisar " + clave + " en " + fragmento)


def verificar_visor(archivo, grupos, alternativas):
    """Contrasta directamente las dos tablas de la vista con las fuentes estáticas."""
    fuente = archivo(PULSO).read_text("utf-8-sig")
    miembro = re.search(r"doubleQ,Q1,Q3,(PI(?:Obs)?),PI1,PI3,DF,DF1,DF3,Desvio;", "".join(fuente.split()))
    panel = "".join(archivo(PANEL).read_text("utf-8-sig").split())
    exigir(miembro and "grupo."+miembro[1]+",serie.IndicePI" in panel and "pi?g."+miembro[1]+":g.Q" in panel,
           "Revisar el campo de pulsatilidad en el lector y en la narración")
    def filas(nombre):
        serie = re.search(nombre+r"\[3\]\s*=\s*\{(.*?)\};",fuente,re.S)
        exigir(serie,"No se encontró la tabla del visor " + nombre)
        registros = re.findall(r"\{([^{}]+)\}",serie[1])
        exigir(len(registros)==3,"Faltan filas del visor")
        for registro in registros:
            columnas = [x.strip() for x in registro.split(",")]
            exigir(columnas[-1] in ("true","false"),"Falta la convención de la tabla")
            yield [numero(x) for x in columnas[:-1]] + [columnas[-1]=="true"]
    for grupo, nativo in zip(grupos,filas("Grupos"),strict=True):
        q, pi, df = (grupo["publicado"][k] for k in MAGNITUDES)
        tabla = [q["n"],df["n"],q["valor"],q["p25"],q["p75"],pi["valor"],pi["p25"],pi["p75"],
                 df["valor"],df.get("p25",0),df.get("p75",0),df.get("de",0),df["estadistico"]=="media"]
        exigir(nativo==tabla,"Diferencia en la tabla nativa de " + grupo["serie"])
    for modelo, nativo in zip(alternativas,filas("Variantes"),strict=True):
        pam,fc,puente,nativa,transmural = nativo
        exigir((pam,fc,transmural)==(66,63,modelo["transmural"]),"Variante distinta en el visor")
        igual(3.6*puente,modelo["gp"],"Conductancia del puente en el visor")
        igual(9.*nativa,modelo["gn_abierta"],"Conductancia nativa en el visor")
    def simular(clave):
        texto="".join(archivo(clave).read_text("utf-8-sig").split())
        return texto.split("inlineSerieEnsayoSimular(",1)[1].split("returnS;",1)[0]
    exigir(simular(PULSO)==simular(SIMULADOR),"El cálculo del visor y el del ensayo han cambiado")


def resumen(r, m, central):
    es_df = m == "DF"
    est = r["DF_estadistico" if es_df else "estadistico"]
    n = int(r["DF_n" if es_df else "n"])
    valor = numero(r[central])
    cuartiles = (r[m + "_p25"], r[m + "_p75"])
    de = r[m + "_DE"]
    exigir(n > 0, "Falta el tamaño de muestra")
    if est == "mediana":
        q1, q3 = map(numero, cuartiles)
        exigir(not de and q1 <= valor <= q3, "Dispersión de la mediana")
        return dict(estadistico=est, n=n, valor=valor, p25=q1, p75=q3)
    exigir(est == "media" and not any(cuartiles) and numero(de) > 0, "Dispersión de la media")
    return dict(estadistico=est, n=n, valor=valor, de=numero(de))


def condiciones(archivo):
    fuente = indice(archivo, GRUPO, ("serie",), SERIES[:2])
    fuente.update(indice(archivo, EXTERNA, ("serie",), SERIES[2:]))
    contexto = indice(archivo, CONTEXTO, ("serie",), SERIES[:2])
    lista = []
    for i, serie in enumerate(SERIES):
        r = fuente[serie]
        interna = i < 2
        doi = "10.1111/jocs.16103" if interna else "10.1016/j.xjtc.2022.05.002"
        exigir(r["doi"] == doi and r["tabla"] == ("2" if interna else "3") and
               r["tecnica"] == "OPCAB" and r["injerto"] == "LIMA-LAD" and
               r["situacion"] == (DA[i] if interna else "habitual") and
               r["orden"] == (str(i+1) if interna else ""), "Origen de " + serie)
        if interna:
            entorno = contexto[serie]
            exigir(numero(entorno["PAM_media_mmHg"]) == 66 and numero(entorno["FC_mediana_lpm"]) == 63,
                   "PAM media o FC mediana de Halfwerk")
        q, pi, df = (resumen(r, m, c) for m, c in zip(MAGNITUDES, ("Q_mL_min", "PI_adim", "DF_pct")))
        exigir(q["estadistico"] == pi["estadistico"] == "mediana" and
               q["n"] == pi["n"] == (50 if interna else 212) and
               df["n"] == (50 if interna else 193) and
               df["estadistico"] == ("media" if interna else "mediana"), "Muestras incompatibles")
        lista.append(dict(indice=i, boton=i+1, orden="op.estudio.paso." + str(i), serie=serie,
                          etiqueta=CONDICIONES[i], grupo="Halfwerk" if interna else "Leviner · REQUEST",
                          etapa="mediciones" if interna else "externa", unidad_muestral="personas" if interna else "injertos",
                          orden_medicion=i+1 if interna else None, via_modelo=DA[min(i,1)],
                          uso="objetivo de Q" if interna else "comprobación externa",
                          publicado=dict(Q=q, PI=pi, DF=df),
                          doi=doi, url="https://doi.org/" + doi, tabla=int(r["tabla"]),
                          fuente=(GRUPO if interna else EXTERNA) + "#" + serie))
    return lista


def variantes(archivo):
    filas = indice(archivo, PARAMETROS, ("modelo",), MODELOS)
    lista = []
    for i, modelo in enumerate(MODELOS):
        f = filas[modelo]
        exigir((numero(f["PAM_mmHg"]), numero(f["FC_lpm"]), numero(f["factor_VI"]),
                numero(f["transmural"])) == (66, 63, 1, int(i == 2)), "Condiciones de " + modelo)
        gp, gn = (numero(f[c]) for c in ("Gp_mL_min_mmHg", "Gn_abierta_mL_min_mmHg"))
        igual(gp, 3.6 * numero(f["puente_rel"]), "Conductancia del injerto")
        igual(gn, 9 * numero(f["nativa_abierta_rel"]), "Conductancia de la vía nativa abierta")
        exigir(0 < gp <= 3.6 and 0 < gn <= 9, "Conductancia fuera del circuito")
        lista.append(dict(indice=i, orden="op.estudio.variante." + str(i), modelo=modelo,
                          etiqueta=ETIQUETAS[i], gp=gp, gn_abierta=gn, transmural=i == 2,
                          origen_conductancias="iniciales" if i == 0 else "ajuste",
                          fuente=PARAMETROS + "#" + modelo))
    for campo, fijo in (("gp", 3.6), ("gn_abierta", 1.35)):
        exigir(lista[0][campo] == fijo and lista[1][campo] != fijo and lista[1][campo] == lista[2][campo],
               "La variante con compresión debe conservar el ajuste de caudal")
    return lista


def area(x, y, longitud):
    """Integral positiva de una recta en un subintervalo, incluso si cruza el cero."""
    if x < 0 and y < 0:
        return 0.
    if x >= 0 and y >= 0:
        return .5 * longitud * (x+y)
    return .5 * longitud * max(x,y)**2 / abs(x-y)


def fracciones(q):
    directo, inverso, diastole = [], [], []
    for i, x in enumerate(q):
        y = q[(i+1) % N]
        directo.append(area(x,y,1.))
        inverso.append(area(-x,-y,1.))
        for a, b in ((0., N*MITRAL/BASE_S), (N*AORTICA/BASE_S, float(N))):
            l, r = max(a-i,0.), min(b-i,1.)
            if l < r:
                diastole.append(area(x+(y-x)*l, x+(y-x)*r, r-l))
    avance = math.fsum(directo)
    regreso = math.fsum(inverso)
    exigir(avance > 1.e-8*N, "No hay avance suficiente para estimar DF")
    return 100.*math.fsum(diastole)/avance, 100.*regreso/(avance+regreso)


def verificar_ciclo(onda, modelo, via):
    """Balance de un ciclo periódico, independiente de los resúmenes ya tabulados."""
    exigir(len(onda) == N, "Cada ciclo requiere 200 muestras")
    dt = 60./63/N
    gp = modelo["gp"]
    gn = modelo["gn_abierta"] if via == "abierta" else 0.
    for i, fila in enumerate(onda):
        t, pa, po, pe, pr, pu, qi, qn, ql, qs = fila
        prox = onda[(i+1) % N]
        igual(t, i*dt, "Reloj del ciclo")
        igual(qi, gp*(po-pu), "Flujo del injerto")
        igual(qn, gn*(pa-pu), "Flujo de la vía nativa")
        igual(ql, qi+qn, "Suma de las dos vías")
        igual(ql, 3.*(pu-pr), "Entrada al lecho")
        igual(qs, 1.45*max(0., pr-pe), "Salida del lecho")
        cambio = prox[4]-pr - ((prox[3]-pe) if modelo["transmural"] else 0.)
        igual(60.*.0014*cambio/dt, .5*(ql-qs+prox[8]-prox[9]), "Balance del reservorio")
    for k in (1, 2):
        igual(fmean(p[k] for p in onda), 66., "Presiones de referencia")
    q = [p[6] for p in onda]
    media = fmean(q)
    exigir(media > 0, "Falta el caudal medio positivo para PI")
    df, retro = fracciones(q)
    return dict(Q=media, PI=(max(q)-min(q))/media, DF=df, retrogrado=retro,
                via_nativa=fmean(p[7] for p in onda), lecho=fmean(p[8] for p in onda))


def ciclos(archivo, opciones):
    ondas = defaultdict(list)
    for r in tabla(archivo, ONDAS):
        if r["modelo"] in MODELOS:
            exigir(r["DA"] in DA, "Vía nativa desconocida")
            ondas[r["modelo"],r["DA"]].append(tuple(numero(r[k]) for k in CABECERA))
    resumenes = {}
    for v in opciones:
        for via in DA:
            clave = v["modelo"],via
            resumenes[clave] = verificar_ciclo(ondas[clave],v,via)
    return ondas, resumenes


def valor(x):
    # Descartar sólo los residuos de redondeo de las tablas de salida.
    v = round(x, 10)
    return 0. if v == 0 else v


def comparaciones(archivo, grupos, alternativas, resumenes):
    filas = indice(archivo, RESULTADOS, ("modelo", "serie"), [(m,s) for m in MODELOS for s in SERIES])
    salidas = []
    for g in grupos:
        s, via = g["serie"], g["via_modelo"]
        for v in alternativas:
            m = v["modelo"]
            sim = resumenes[m,via]
            r = filas[m,s]
            exigir(r["grupo"] == ("externa" if g["indice"] == 2 else "interna") and
                   r["estadistico"] == g["publicado"]["Q"]["estadistico"] and
                   int(r["n"]) == g["publicado"]["Q"]["n"], "Serie de resultados distinta")
            for k, sufijo in (("Q","_mL_min"), ("PI","")):
                ref = g["publicado"][k]["valor"]
                delta = sim[k]-ref
                for clave, esperado in (("_publicado"+sufijo,ref), ("_simulado"+sufijo,sim[k]),
                                        ("_error"+sufijo,delta), ("_error_abs"+sufijo,abs(delta)),
                                        ("_error_pct",100.*delta/ref)):
                    igual(numero(r[k+clave]), esperado, "Resultado tabulado " + k+clave)
            for campo, esperado in (("DF_publicada_pct",g["publicado"]["DF"]["valor"]), ("DF_modelo_pct",sim["DF"]),
                                    ("retrogrado_modelo_pct",sim["retrogrado"]), ("Q_nativa_mL_min",sim["via_nativa"]),
                                    ("Q_lecho_mL_min",sim["lecho"])):
                igual(numero(r[campo]), esperado, "Resultado tabulado " + campo)
            estimacion = dict(Q=numero(r["Q_simulado_mL_min"]), PI=numero(r["PI_simulado"]), DF=numero(r["DF_modelo_pct"]))
            diferencia = {k:valor(estimacion[k]-g["publicado"][k]["valor"]) for k in MAGNITUDES}
            salidas.append(dict(condicion=g["indice"], variante=v["indice"], calculado=estimacion,
                                diferencia=diferencia, nativa_mL_min=numero(r["Q_nativa_mL_min"]),
                                lecho_mL_min=numero(r["Q_lecho_mL_min"]),
                                fuente=RESULTADOS + "#" + m + "/" + s,
                                ciclo=ONDAS + "#" + m + "/" + via))
    return salidas


def pares(archivo, grupos, resultados):
    cambios = indice(archivo, CAMBIOS, ("modelo",), MODELOS)
    deltas = []
    for i, m in enumerate(MODELOS):
        r = cambios[m]
        obs, sim = {}, {}
        for k, sufijo in (("Q","_mL_min"), ("PI","")):
            d = grupos[0]["publicado"][k]["valor"]-grupos[1]["publicado"][k]["valor"]
            e = resultados[i]["calculado"][k]-resultados[i+3]["calculado"][k]
            for campo, esperado in (("_publicado"+sufijo,d), ("_simulado"+sufijo,e), ("_error"+sufijo,e-d)):
                igual(numero(r["d"+k+campo]), esperado, "Contraste entre condiciones de Halfwerk")
            obs[k], sim[k] = valor(d), valor(e)
        deltas.append(dict(variante=i, calculado=sim, fuente=CAMBIOS + "#" + m))
    exigir(resultados[1]["diferencia"]["Q"] == resultados[4]["diferencia"]["Q"] == 0.,
           "Los dos objetivos de ajuste ya no coinciden")
    return dict(orden="Vía interrumpida menos vía abierta", diferencia_de_medianas=obs,
                diferencias_simuladas=deltas,
                limite="La diferencia de medianas de grupo no informa la mediana de los cambios individuales.")


def navegacion(recorrido):
    pasos = {n["id"]:n for n in recorrido["nodos"]}
    entradas = [dict(id=k, comando=pasos[k]["comando"], condicion=inicio) for k,inicio in INICIO.items()]
    return dict(
        entradas=entradas, abrir="op.estudio.abrir", salir="op.estudio.salir", anterior="op.estudio.anterior",
        siguiente="op.estudio.siguiente", detalle="op.estudio.detalle", pausa="op.estudio.pausa",
        reloj="op.var.secuencia", restaurar="op.estudio.volver", doi="op.estudio.copiar", laboratorio="op.estudio.red",
        variante_inicial=1, plano_inicial="Dos vías", planos=["Dos vías","Sonda"], fase_inicial=0., pausa_inicial=False,
        medida_inicial="Q", rebobinado_s=.85, reinicio_directo_si_fase_menor=.005, foco_f5="Sensor",
        reglas=[
            "C abre la comparación en la etapa elegida. La voz queda en pausa y se conserva el instante de la película.",
            "Las flechas cambian de condición. El botón visible lleva el índice más uno. Cambiar condición, variante o plano mantiene la fase y la pausa.",
            "Arrastrar el reloj elige una fracción de ciclo entre cero y uno y pausa el ejemplo.",
            "R vuelve al inicio en 0,85 s, o directamente si la fase es inferior a 0,005. Restaura la condición de entrada, el ajuste de caudal, Dos vías y Q. Deja el primer instante en pausa.",
            "C o Esc regresa al instante guardado. F5 accede a un experimento independiente sin importar los valores de la comparación.",
        ])


def relato(archivo, recorrido):
    # Los tiempos absolutos siguen en el recorrido. El contrato guarda solo los límites relativos por frase.
    cpp = "".join(archivo(PANEL).read_text("utf-8-sig").split())
    cambio = re.search(r"grupo=ext\?2:Local<([0-9.]+)\?0:1;",cpp)
    exigir(cambio and 1.<numero(cambio[1])<2.,"Revisar el cambio entre las condiciones de Halfwerk")
    corte = numero(cambio[1])
    for s in ("variante=ext&&Frase==4?0:1;", "e.Medida=ext?(Frase==3?1:0):(Frase>=5?1:0);",
              "e.Sonda=ext?Frase<4:Frase>=5;", "fase=t*AstraCompararCaudal::Lectura/AstraCompararCaudal::Duracion;",
              "e.Vueltas=FMath::FloorToDouble(fase);e.Fraccion=fase-e.Vueltas;"):
        exigir(s in cpp, "Contrastar los planes de narración en " + PANEL + " para " + s)
    app = "".join(archivo("motor/AstraOperacion.cpp").read_text("utf-8-sig").split())
    exigir("Local=Frase+u;if(GrupoEstudio()&&Enlace<0)SincronizarEstudio(a.Tiempo);" in app,
           "Revisar la sincronización de la clase")
    caps = {n["id"]:n for n in recorrido["nodos"]}
    exigir([len(caps[k]["frases"]) for k in INICIO]==[8,7],"Revisar las frases sobre los dos estudios")
    tramos = []
    for id_, cortes in (("mediciones",(0.,corte,5.,8.)),("externa",(0.,3.,4.,5.,7.))):
        ext = id_ == "externa"
        for a,z in zip(cortes,cortes[1:]):
            grupo = 2 if ext else int(a >= corte)
            variante = int(not (ext and a==4.))
            pi = a==3. if ext else a>=5.
            sonda = a<4. if ext else a>=5.
            tramos.append(dict(id=id_,desde_local=a,hasta_local_excluido=z,condicion=grupo,variante=variante,
                               medida="PI" if pi else "Q",plano="Sonda" if sonda else "Dos vías"))
    return dict(tramos=tramos, reglas=[
        "La posición local suma el índice de frase desde cero y la fracción transcurrida de esa frase.",
        "La narración obtiene la fase del tiempo local de la etapa a un sexto de velocidad. Al cambiar de variante o de grupo conserva el reloj.",
        "La vista C arranca en una copia independiente desde cero. Cerrar el lector devuelve la escena y el instante narrados.",
    ], fuente=PANEL + "#SincronizarEstudio")


def contrato(archivo, recorrido, *, incluir_ondas=False):
    comprobar_fuentes(archivo)
    grupos, alternativas = condiciones(archivo), variantes(archivo)
    verificar_visor(archivo, grupos, alternativas)
    ondas, estimaciones = ciclos(archivo, alternativas)
    resultados = comparaciones(archivo, grupos, alternativas, estimaciones)
    duracion = 60./63
    doc = dict(
        revision=1,
        proposito="Comparación de grupos y simulaciones del injerto torácico izquierdo a la descendente anterior, sin bomba. Las vistas de casos individuales están en casos.",
        navegacion=navegacion(recorrido),
        narracion=relato(archivo,recorrido),
        magnitudes=[
            dict(id="Q", orden="op.estudio.medida.0", nombre="Caudal medio del injerto", unidad="mL/min", unidad_diferencia="mL/min",
                 calculo="Promedio con signo de las 200 muestras del ciclo. La sonda rodea el injerto, una de las dos vías."),
            dict(id="PI", orden="op.estudio.medida.1", nombre="Índice de pulsatilidad", unidad="1", unidad_diferencia="1",
                 calculo="Máximo menos mínimo del caudal del injerto, dividido por su media positiva."),
            dict(id="DF", orden="op.estudio.medida.2", nombre="Fracción diastólica", unidad="%", unidad_diferencia="puntos porcentuales",
                 calculo="En el modelo, cien veces el volumen que avanza durante la diástole dividido por el que avanza en todo el ciclo. Se integra por segmentos lineales y se separa el flujo inverso."),
        ],
        reloj=dict(pam_mmHg=66., fc_latidos_min=63., periodo_s=duracion, muestras=N, paso_s=duracion/N,
                   velocidad=1./6, duracion_en_pantalla_s=duracion*6, cierre_mitral_s=round(MITRAL/BASE_S,12)*duracion,
                   cierre_aortico_s=round(AORTICA/BASE_S,12)*duracion, fuente=CONTEXTO,
                   criterio="La PAM es la media de Halfwerk y la frecuencia es su mediana. Se mantienen fijas en las tres condiciones. La diástole va desde el cierre aórtico hasta el siguiente cierre mitral. El reloj interpola el ciclo periódico calculado."),
        ajuste=dict(objetivos=["halfwerk_ocluida","halfwerk_abierta"], medida="Q",
                    conductancia_unidad="mL/min/mmHg",
                    definicion="El ajuste usa solo las dos medianas de caudal de Halfwerk. Se ajustan dos conductancias, recíprocas de las resistencias efectivas. La vía interrumpida anula la conductancia nativa.",
                    compresion="La variante transmural conserva esas dos conductancias. La presión externa también modifica el volumen almacenado en el reservorio. No hay una segunda calibración.",
                    externa="REQUEST interviene solo como referencia externa. Se reutiliza la simulación con la vía abierta y los valores de presión y frecuencia de Halfwerk."),
        condiciones=grupos, variantes=alternativas, resultados=resultados,
        pares=pares(archivo, grupos, resultados),
        limites=[
            "Las dos filas de Halfwerk corresponden a las mismas 50 personas. Para DF se informa la media con desviación estándar. Q y PI son medianas con percentiles 25 y 75.",
            "REQUEST resume injertos independientes del grupo de ajuste. Hay 212 para Q y PI y 193 para DF. Las tres medidas se expresan como medianas con cuartiles.",
            "Las diferencias restan el centro publicado al valor simulado. Para DF se expresan en puntos porcentuales. La definición de DF del monitor puede diferir de la del modelo.",
            "Una curva del modelo no reproduce un latido observado. La coincidencia de Q tras el ajuste es esperable. Acercar PI a un grupo no garantiza reproducir Q ni DF.",
            "Los resúmenes de grupo no permiten diagnosticar una causa individual, proponer un umbral ni anticipar el desenlace de una operación.",
        ],
        tablas=[dict(ruta=r, sha256=hashlib.sha256(archivo(r).read_bytes()).hexdigest()) for r in TABLAS],
    )
    return (doc, ondas) if incluir_ondas else doc


def instante(onda, reloj, fase):
    exigir(0. <= fase <= 1., "Fase fuera del ciclo")
    # Los dos límites de fase y las muestras exactas se comparan en la misma escala de reloj.
    x = round(fase * len(onda), 12)
    i, f = int(x) % len(onda), x - int(x)
    j = (i+1) % len(onda)
    a, b = onda[i], onda[j]
    sim = {CABECERA[k]: a[k] + (b[k]-a[k])*f for k in (6, 7, 8)}
    t = fase * reloj["periodo_s"]
    return dict(fase=fase, tiempo_s=t, indice_izq=i, indice_der=j, fraccion=f,
                momento="diástole" if t < reloj["cierre_mitral_s"] or t >= reloj["cierre_aortico_s"] else "sístole",
                simulacion=sim)


def narrado(archivo, recorrido, etapa, segundos):
    """Lee la película o la narración de la aplicación sin abrir el lector opcional."""
    exigir(etapa in INICIO, "Se esperaba mediciones o externa")
    n = next(r for r in recorrido["nodos"] if r["id"]==etapa)
    t = numero(segundos)
    marcas = n["inicio"] + [n["duracion"]]
    exigir(len(marcas)==len(n["frases"])+1 and marcas[0]==0 and all(a<z for a,z in zip(marcas,marcas[1:])),
           "Revisar el reloj de frases")
    exigir(0.<=t<marcas[-1], "Tiempo fuera de la etapa elegida")
    i = max(k for k, a in enumerate(marcas[:-1]) if a <= t)
    u = (t-marcas[i])/max(.01,marcas[i+1]-marcas[i])
    local = i + u
    doc, ondas = contrato(archivo,recorrido,incluir_ondas=True)
    tramo = next(z for z in doc["narracion"]["tramos"] if z["id"]==etapa and
                 z["desde_local"] <= local < z["hasta_local_excluido"])
    c,v = tramo["condicion"],tramo["variante"]
    grupo, modelo = doc["condiciones"][c],doc["variantes"][v]
    seleccion = next(r for r in doc["resultados"] if (r["condicion"],r["variante"])==(c,v))
    reloj = doc["reloj"]
    total = t*reloj["velocidad"]/reloj["periodo_s"]
    vueltas = math.floor(total)
    onda = ondas[modelo["modelo"],grupo["via_modelo"]]
    return dict(etapa=etapa, comando=n["comando"], lector_abierto=False, tiempo_etapa_s=t,
                frase=i, texto=n["frases"][i], posicion_local=local, tramo=tramo,
                condicion=grupo, variante=modelo, ciclo=seleccion, vueltas=vueltas,
                instante=instante(onda,reloj,total-vueltas), limites=doc["limites"])


def consultar(archivo, recorrido, etapa, actos=()):
    """Reproduce acciones del lector local. No copia en el portapapeles ni toca las guías."""
    exigir(etapa in INICIO, "Usá mediciones o externa")
    doc, ondas = contrato(archivo, recorrido, incluir_ondas=True)
    nav = doc["navegacion"]
    condiciones = {g["orden"]:g["indice"] for g in doc["condiciones"]}
    variantes = {v["orden"]:v["indice"] for v in doc["variantes"]}
    medidas = {m["orden"]:m["id"] for m in doc["magnitudes"]}
    inicio = next(a for a in nav["entradas"] if a["id"] == etapa)
    c, v, u, pausa, detalle = inicio["condicion"], nav["variante_inicial"], 0., False, False
    destino, enlace = None, None
    medida, vuelta, origen, ciclos = nav["medida_inicial"], 0., 0., 0
    def restaurar():
        nonlocal c,v,u,pausa,detalle,medida,vuelta,origen,ciclos
        c, v, u, pausa, detalle = inicio["condicion"], nav["variante_inicial"], 0., True, False
        medida, vuelta, origen, ciclos = nav["medida_inicial"], 0., 0., 0
    for tipo, valor in actos:
        exigir(destino is None, "La comparación ya está cerrada")
        if tipo == "avanzar":
            segundos = numero(valor)
            exigir(segundos >= 0., "Se requieren segundos de pantalla no negativos")
            if not pausa and segundos:
                if vuelta:
                    vuelta -= segundos / nav["rebobinado_s"]
                    if vuelta <= 0.:
                        restaurar()
                    else:
                        u = origen * vuelta*vuelta * (3.-2.*vuelta)
                else:
                    total = u + segundos / doc["reloj"]["duracion_en_pantalla_s"]
                    n = math.floor(total+1.e-12)
                    ciclos += n
                    u = min(1.,max(0.,total-n))
            continue
        if tipo == "barra":
            barra, signo, x = valor.partition("=")
            exigir(barra == nav["reloj"] and signo, "Solo se admite op.var.secuencia=FRACCIÓN")
            u = numero(x)
            exigir(0. <= u <= 1., "Fase fuera del ciclo")
            pausa = True
            vuelta = 0.
            continue
        exigir(tipo == "accion", "Tipo de acción desconocido")
        if valor in condiciones:
            if c != condiciones[valor]:
                c, vuelta = condiciones[valor], 0.
        elif valor in variantes:
            if v != variantes[valor]:
                v, vuelta = variantes[valor], 0.
        elif valor in medidas:
            medida = medidas[valor]
        elif valor == nav["anterior"]:
            c, vuelta = (c-1) % 3, 0.
        elif valor == nav["siguiente"]:
            c, vuelta = (c+1) % 3, 0.
        elif valor == nav["detalle"]:
            detalle = not detalle
        elif valor == nav["pausa"]:
            if not vuelta:
                pausa = not pausa
        elif valor == nav["restaurar"]:
            if u < nav["reinicio_directo_si_fase_menor"]:
                restaurar()
            else:
                origen, vuelta, pausa = u, 1., False
        elif valor == nav["doi"]:
            enlace = doc["condiciones"][c]["url"]
        elif valor in (nav["salir"], nav["laboratorio"]):
            destino = "instante_guardado" if valor == nav["salir"] else "F5"
        else:
            raise ValueError("Acción ajena a esta comparación " + str(valor))
    grupo, modelo = doc["condiciones"][c], doc["variantes"][v]
    salida = next(x for x in doc["resultados"] if (x["condicion"],x["variante"]) == (c,v))
    onda = ondas[modelo["modelo"],grupo["via_modelo"]]
    actual = instante(onda,doc["reloj"],u)
    discontinua = None
    if v != nav["variante_inicial"]:
        base = doc["variantes"][nav["variante_inicial"]]
        discontinua = instante(ondas[base["modelo"],grupo["via_modelo"]],doc["reloj"],u)["simulacion"]["Q_injerto_mL_min"]
    q = [p[6] for p in onda]
    return dict(entrada=inicio, abierto=destino is None, destino=destino, doi_solicitado=enlace,
                manda_datos_al_laboratorio=False, plano=nav["planos"][int(detalle)], pausa=pausa,
                medida=medida, vueltas=ciclos, rebobinado_pendiente_s=vuelta*nav["rebobinado_s"],
                minimo_mL_min=min(q), maximo_mL_min=max(q), discontinua_ajuste_mL_min=discontinua,
                condicion=grupo, variante=modelo, magnitudes=doc["magnitudes"], ciclo=salida,
                reloj=doc["reloj"], instante=actual, limites=doc["limites"])
