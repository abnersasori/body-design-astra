"""Verificación de coherencia a partir de los CSV finales. No altera sus fuentes."""
import csv,sys,re,hashlib,collections,unicodedata
from pathlib import Path
from urllib.parse import urlparse
if not __debug__:raise SystemExit('Activá las comprobaciones de Python quitando -O o PYTHONOPTIMIZE.')
D=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parent
def leer(nombre):
    ruta=D/(nombre+'.csv')
    assert ruta.read_bytes().startswith(b'\xef\xbb\xbf'),ruta
    with ruta.open('r',encoding='utf-8-sig',newline='') as f:
        datos=list(csv.reader(f))
    total=len(datos[0])
    assert all(len(row)==total for row in datos)
    assert len(set(datos[0]))==total
    for j,row in enumerate(datos):
        for v in row:
            assert not any(ord(c)<32 or c=='\ufffd' for c in v),(nombre,j)
            assert len(v)<32767
            if v.strip().startswith(('=', '+','-','@')):float(v)
            if v.startswith('http'):
                url=urlparse(v)
                assert url.scheme=='https' and url.netloc and ' ' not in v
    return [dict(zip(datos[0],r))for r in datos[1:]]
def planos(txt):return [int(x) for x in txt.split(' | ')]if txt else []
def clave(s):return ''.join(x for x in unicodedata.normalize('NFKD',s).lower() if not unicodedata.combining(x))
def comprobar():
    piezas=leer('Piezas')
    geo=leer('Geometria')
    tc=leer('Mallas_TC')
    met=leer('Tecnicas')
    refs=leer('Referencias')
    tam=leer('Escala')
    avisos=leer('Revisiones')
    cerca=leer('Pares_cercanos')
    archivos=leer('Origenes')
    assert len(piezas)==len(geo)==2248
    assert [int(x['ID atlas']) for x in piezas]==list(range(2248))
    assert [int(x['ID atlas']) for x in geo]==list(range(2248))
    assert [int(x['Índice TC']) for x in tc]==list(range(1,111))
    assert len({x['Clave exacta TC'] for x in tc})==110
    assert len(archivos)==16 and all(len(x['SHA-256'])==64 for x in archivos)
    assert len(cerca)==29
    assert len(avisos)==63
    assert len(met)==63 and len(refs)==68
    assert len(tam)==82
    assert len([a for a in tc if a['Llega al borde']=='Sí'])==13
    assert len([a for a in tc if a['Caso TC']=='s0667'])==109
    assert len([a for a in tc if a['Caso TC']=='s0187'])==1
    assert sum(int(x['Triángulos']) for x in geo)==1754466
    assert sum(int(x['Triángulos TC']) for x in tc)==683620
    assert len({x['Firma triangular SHA-256'] for x in geo})==2243
    assert len({x['Rótulo heredado'] for x in geo})==1683
    assert sum(x['Pieza en Anatomy Astra']!=x['Rótulo heredado'] for x in geo)==351
    assert sum(int(x['Mallas de TC']) for x in met)==110
    assert sum(int(x['Piezas del atlas']) for x in met)==2248
    assert len({x['Método'] for x in piezas})==62
    assert len({x['Método'] for x in piezas+tc})==63
    urls={x['Enlace de la fuente'] for x in refs}
    codigos={x['Método']:x for x in met}
    for x in piezas+tc:
        c=codigos[x['Método']]
        assert x['Enlace principal'] and x['Enlace principal'] in urls
        assert not x['Enlace complementario'] or x['Enlace complementario'] in urls
        assert x['Técnica propuesta para contrastar']==c['Técnica de contraste propuesta']
        assert x['Límite del método']==c['Límite']
        assert x['Enlace principal']==c['Enlace principal']
        assert x['Enlace complementario']==c['Enlace complementario']
    for x,y in zip(piezas,geo):
        n=int(x['ID atlas'])
        assert x['Pieza en Anatomy Astra']==y['Pieza en Anatomy Astra'] and x['Rótulo heredado']==y['Rótulo heredado']
        assert x['Pieza en Anatomy Astra'] and x['Qué se puede revisar'] and x['Límite del método'] and x['Alcance del vínculo']
        assert not re.search(r'\b(left|right|of|vein|tendon|muscle|artery|nerve|septum)\b',x['Pieza en Anatomy Astra'].lower())
        for f in planos(y['ID con misma firma de triángulos']):
            assert n!=f and geo[f]['Firma triangular SHA-256']==y['Firma triangular SHA-256']
            assert n in planos(geo[f]['ID con misma firma de triángulos'])
        if x['Relación con la TC'][0]=='5':
            assert all(not x[k] for k in ('Caso TC','Índice TC','Llega al borde','Clave exacta TC','Malla TC vinculada o de contexto'))
            continue
        t=tc[int(x['Índice TC'])-1]
        assert t['Caso TC']==x['Caso TC'] and t['Clave exacta TC']==x['Clave exacta TC']
        assert t['Estructura de TC']==x['Malla TC vinculada o de contexto'] and t['Llega al borde']==x['Llega al borde']
        if x['Relación con la TC'][0] in '12':
            assert ('Sí' if x['Relación con la TC'][0]=='2' else 'No')==t['Llega al borde']
            m=clave(x['Pieza en Anatomy Astra'])
            if 'left' in t['Clave exacta TC']:assert 'izquierd' in m and float(y['Centro X (mm)'])>0
            if 'right' in t['Clave exacta TC']:assert 'derech' in m and float(y['Centro X (mm)'])<0
    vistos=set()
    for v in tc:
        for col,clases in [('IDs de igual estructura nominal','12'),('IDs de partes o conjuntos','3'),('IDs solo de contexto','4')]:
            ids=planos(v[col])
            if clases=='12':assert len(ids)<=1
            for n in ids:
                assert n not in vistos
                assert piezas[n]['Índice TC']==v['Índice TC']
                assert piezas[n]['Relación con la TC'][0] in clases
                vistos.add(n)
    assert len(vistos)==364
    assert {int(x['ID atlas']) for x in tam}=={int(x['ID atlas']) for x in piezas if x['Relación con la TC'][0] in '12'}
    assert {int(x['ID atlas']) for x in avisos}=={int(x['ID atlas']) for x in piezas if x['Aviso de revisión']}
    assert all(piezas[k]['Relación con la TC'].startswith('1') for k in range(2242,2247))
    assert all(piezas[k]['Relación con la TC'].startswith('5') for k in [431,1183,1236,1795,1796,1802,1829,1874,1932,1933,1934,1935,2140,2223,2247])
    assert not any(piezas[k]['Relación con la TC'][0] in '12' for k in range(1954,2055))
    assert piezas[1930]['Relación con la TC'][0]=='1' and piezas[2122]['Relación con la TC'][0]=='4'
    assert piezas[719]['Clave exacta TC']=='sacrum'
    assert piezas[2172]['Clave exacta TC']=='kidney_left' and piezas[2174]['Clave exacta TC']=='kidney_right'
    assert piezas[710]['Clave exacta TC']=='scapula_right'
    assert piezas[2223]['Clave exacta TC']=='' and piezas[2054]['Clave exacta TC']=='trachea'
    assert [x['Clave exacta TC'] for x in tc if x['Vínculo más específico'].startswith('Sin')] ==['atrial_appendage_left','thyroid_gland','spinal_cord','vertebrae_S1']
    clases=collections.Counter(x['Relación con la TC'][0] for x in piezas)
    assert [clases[str(k)]for k in range(1,6)]==[73,9,108,174,1884]
    assert sorted((int(x['ID atlas']),int(x['ID con misma firma de triángulos'])) for x in geo if x['ID con misma firma de triángulos'] and int(x['ID atlas'])<int(x['ID con misma firma de triángulos']))==[(479,529),(873,901),(875,1078),(876,1079),(2198,2206)]
    print('Nueve tablas coherentes. 2248 piezas, 110 mallas, 63 métodos, 68 referencias y 63 avisos.')
    print('Comprobados los vínculos en ambos sentidos, los rótulos, los lados nominales y las claves de los archivos.')
if __name__=='__main__':comprobar()

