from pathlib import Path
import json
p=Path('app.py')
s=p.read_text(encoding='utf8').replace("PZ = json", """dec('[float]', 'DIST ALT LAT')
dec('[int]', 'INICIO EXT INTP RUTA TRAMO CARD')
dec('[str]', 'NEXO DESDE HASTA')
dec(I, 'SISACT ETAPA VINC LADOA PRESEL')
dec(F,'TSEL PRETRAN')
dec('bool','DEMO')
PZ = json""").replace("    B.compile_blueprint(b); EL.save_loaded_asset(b)", """    for k,x in json.load(open(D+'sistemas.json',encoding='utf8')).items(): S(k,x)
    B.compile_blueprint(b); EL.save_loaded_asset(b)""").replace("'Todo en su sitio', 'Rayos X'","'Vista general', 'Sistema aislado'").replace('Elige los sistemas que quieres ver enteros. Lo demás queda transparente.','Elegí un sistema a la izquierda.').replace('1c1216','101c29').replace('ff8088','60dbcd').replace('3b2a30','314456').replace('3a1c23','214254').replace('bda9ad','b6cad5')
p.write_text(s,encoding='utf8')
p=Path('sistemas.py')
s=p.read_text(encoding='utf8').replace('for z,g in enumerate(G):',"""R.update(RUTA=[],TRAMO=[0],CARD=[0]*len(J['nom']))
for v in N.values():
 if v['sistema']=='corazón':
  for x in v['piezas']:R['CARD'][x['pieza']]=1
rec=[[565,480,586,602],[139,108,2225],[1745,1258,878,879],[2054,2242,2244],[2056,2057,2060],[1892,1842,1831],[467,476,2136],[2172,2171,2176],[2162,2166,2160],[1930,2157,2158],[2177,2178,2055],[2247]]
for z,g in enumerate(G):""").replace(' for _,items',' R["RUTA"].extend(i for i in rec[z] if i in pp);R["TRAMO"].append(len(R["RUTA"]))\n for _,items')
p.write_text(s,encoding='utf8')
exec(s)
print(R['TRAMO'])
p=Path('visor.src.py')
s=p.read_text(encoding='utf8').replace('    CAP[9] = 0','    CAP[9] = 0\n    SISACT = -1\n    VINC = -1\n    ETAPA = -1\n    TSEL = -5.0',1)
s=s.replace('        if HID[i] == 1 and MODO != 5:', '''        if DEMO:
            ES[i] = 2 if CARD[i] == 1 else (1 if HZ[i] == 1 else 0)
        elif HID[i] == 1 and MODO != 5:''').replace('    if MODO == 1 and SOLO < 0:', '''    if MODO == 1 and SOLO < 0 and not DEMO:''').replace('            ES[i] = 2\n    if MODO == 1','            ES[i] = 0\n    if MODO == 1').replace('range(0, 11)','range(0, 12)')
s=s.replace('    pinta()\n\ndef pinta', '''        if VINC >= 0:
            ES[EXT[VINC]] = 1
    pinta()

def pinta''')
s=s.replace('    if LISTO and AN > 10.0:', '''    if LISTO and AN > 10.0:
        if ue('Circulacion.EnInfartoAstra', 'bool', self_=SA):
            if not DEMO:
                DEMO = True
                PRESEL = SEL
                PRETRAN = GHO
                SEL = -1
                GHO = 0.42
                recalcula()
            KS = min(1.0, DT * 5.0)
            YA = YA + (-62.0 - YA) * KS
            PI = PI + (12.0 - PI) * KS
            DI = DI + (13.0 - DI) * KS
            CE = CE + (vec(4.33, 2.75, 47.34) - CE) * KS
            ROT = ue('KismetMathLibrary.MakeRotator', 'rot', Pitch=0.0 - PI, Yaw=YA, Roll=0.0)
            ADE = ue('KismetMathLibrary.GetForwardVector', 'vec', InRot=ROT)
            ue('Actor.K2_SetActorLocationAndRotation', self_=CAMA, NewLocation=CE - ADE * DI, NewRotation=ROT, bTeleport=True)
        else:
            if DEMO:
                DEMO = False
                SEL = PRESEL
                GHO = PRETRAN
                BOT = 0
                recalcula()
            normal()

def normal():''')
a=s.index('        if PRU:',s.index('def normal'))
b=s.index('def camara',a)
import textwrap
s=s[:a]+textwrap.indent(textwrap.dedent(s[a:b]),'    ')+s[b:]
s=s.replace('    if LISTO:\n        SUCIO','''    if DEMO:
        titulo('Infarto   /   Arteria coronaria', 24.0 * U, 22.0 * U, 24.0, C_TIN)
        rotulo('Simulación ilustrativa en cámara lenta', 24.0 * U, 60.0 * U, 16.0, C_SUA)
    elif LISTO:
        SUCIO''')
a=s.index("    boton('Todo junto'")
b=s.index("    boton('Corazón'",a)
s=s[:a]+"""    boton('Vista general', 16.0 * U, 58.0 * U, 178.0 * U, 1 if MODO == 0 else 0)
    if PUL:
        MODO = 0
        SISACT = -1
        VINC = -1
        ETAPA = -1
        SEL = -1
        SOLO = -1
        vista(-90.0)
        for i in range(0, NP):
            HID[i] = 0
        SUCIO = True
"""+s[b:]
a=s.index('    elif MODO == 0:\n',s.index('def panel'))
b=s.index("    boton('Frente'",a)
s=s[:a]+"""    else:
        sistemas()
"""+s[b:]
s=s.replace('        MODO = 0\n        ELE','        MODO = 0\n        SISACT = -1\n        VINC = -1\n        ETAPA = -1\n        ELE')
s=s.replace('        titulo(TIT[MODO]',"""        titulo(TIT[MODO]""").replace('    else:\n        titulo(TIT[MODO]',"""    elif MODO == 1 and SISACT >= 0:
        titulo(FXN[SISACT], PW + 18.0 * U, 14.0 * U, 28.0, C_TIN)
        if VINC >= 0:
            rotulo(DESDE[VINC], PW + 18.0 * U, 54.0 * U, 17.0, C_TIN)
            rotulo(NEXO[VINC], PW + 18.0 * U, 82.0 * U, 15.0, C_ROJ)
            rotulo(HASTA[VINC], PW + 18.0 * U, 108.0 * U, 17.0, C_TIN)
        elif ETAPA >= 0:
            rotulo(NOM[RUTA[ETAPA]], PW + 18.0 * U, 54.0 * U, 18.0, C_ROJ)
        else:
            rotulo('Doble clic para acercar. Siguiente inicia el recorrido.', PW + 18.0 * U, 54.0 * U, 16.0, C_SUA)
    else:
        titulo(TIT[MODO]""")
s+="""

def sistemas():
    texto('SISTEMAS', 18.0 * U, 156.0 * U, 14.0, C_SUA)
    for z in range(0, 12):
        fila(FXN[z], (180.0 + z * 38.0) * U, 1 if MODO == 1 and SISACT == z else 0, C_ROJ)
        if PUL:
            MODO = 1
            SEL = -1
            SOLO = -1
            VINC = -1
            ETAPA = -1
            GHO = 0.0
            vista(-90.0)
            OBJ = vec(LAT[z], 0.0, ALT[z])
            DG = DIST[z]
            if SISACT == z and AHORA - TSEL < 0.5:
                DG = DIST[z] * 0.52
            TSEL = AHORA
            SISACT = z
            for i in range(0, 12):
                FXS[i] = 1 if i == z else 0
            for i in range(0, NP):
                HID[i] = 0
            ue('set Circulacion.Modo', self_=SA, Modo=0)
            SUCIO = True
    if MODO == 1 and SISACT >= 0:
        boton('Anterior', 16.0 * U, 644.0 * U, 122.0 * U, 0)
        if PUL:
            ETAPA = ETAPA - 1
            if ETAPA < TRAMO[SISACT]:
                ETAPA = TRAMO[SISACT + 1] - 1
            detalle()
        boton('Siguiente', 146.0 * U, 644.0 * U, 128.0 * U, 0)
        if PUL:
            ETAPA = ETAPA + 1
            if ETAPA < TRAMO[SISACT] or ETAPA >= TRAMO[SISACT + 1]:
                ETAPA = TRAMO[SISACT]
            detalle()
        for z in range(0, 2):
            LADOA = SISACT * 2 + z
            n1 = INICIO[LADOA + 1] - INICIO[LADOA]
            boton(('Entradas ' if z == 0 else 'Salidas ') + str(n1), (16.0 + 130.0 * z) * U, 692.0 * U, 124.0 * U, 1 if VINC >= INICIO[LADOA] and VINC < INICIO[LADOA + 1] else 0)
            if PUL and n1 > 0:
                if VINC >= INICIO[LADOA] and VINC < INICIO[LADOA + 1] - 1:
                    VINC = VINC + 1
                else:
                    VINC = INICIO[LADOA]
                SEL = -1
                SOLO = -1
                ETAPA = -1
                OBJ = (CEN[EXT[VINC]] + CEN[INTP[VINC]]) * 0.5
                DG = max(24.0, norma(CEN[EXT[VINC]] - CEN[INTP[VINC]]) * 2.6 + 18.0)
                SUCIO = True
        texto('Conexiones documentadas en 3D', 16.0 * U, 742.0 * U, 14.0, C_SUA)

def detalle():
    VINC = -1
    SEL = -1
    SOLO = -1
    enfoca(RUTA[ETAPA])
    DG = max(14.0, min(DG, DIST[SISACT] * 0.74))
    SUCIO = True
"""
p.write_text(s,encoding='utf8')
