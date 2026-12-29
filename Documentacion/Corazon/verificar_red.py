"""Comprueba las relaciones de la clase con los datos que leen F2, F4 y el visor de Unreal."""
from pathlib import Path
import hashlib,json,sqlite3,re,sys
from contextlib import closing
def exige(condicion,detalle):
    if not condicion:raise ValueError(detalle)
def leer(r):return json.loads(r.read_text('utf-8-sig'))
def sha(r):
    with r.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def leer_sello(archivo):
    fuente=archivo.read_text('utf-8-sig')
    marca=re.search(r'SelloRed\[\]\s*=\s*\{([\d, ]+)\}',fuente)
    exige(marca,'Falta la marca de la edición en '+archivo.name)
    bytes_cabecera=bytes(int(i.strip())for i in marca[1].split(','))
    longitudes={k:(int(t),int(p))for k,t,p in re.findall(r'CoincideEdicionRed\(TEXT\("(red_visitas\.[a-z]+)"\),\s*(\d+),\s*(\d+)\)',fuente)}
    exige(set(longitudes)=={'red_visitas.json','red_visitas.bin'},'Falta un archivo en la selección de la red')
    return bytes_cabecera,longitudes
def verificar(r):
    datos=r/'Content/Datos/Astra'
    estudio=datos/'origenes'
    motor=r/'Coordinacion'
    lector=motor/'CardioGrafo'
    cabecera,medidas=leer_sello(r/'Source/BodyDesign/AstraIndiceSello.inl')
    for nombre,(largo,inicio)in medidas.items():
        with (datos/nombre).open('rb')as f:
            exige(f.seek(0,2)==largo,'El lector de Unreal espera otra longitud para '+nombre)
            f.seek(inicio)
            exige(f.read(len(cabecera))==cabecera,'El lector no reconoce la edición de '+nombre)
    red=leer(datos/'red_visitas.json')
    exige(cabecera==red['cabecera'].encode('ascii'),'El sello del índice no coincide con el del lector')
    exige(medidas['red_visitas.bin'][0]==len(cabecera)+red['filas']*red['dimension'],'Faltan vectores de la red')
    atlas={q['id']for q in red['nodos']}
    exige(len(atlas)==len(red['nodos']),'Hay identificadores repetidos en el atlas')
    planes=leer(estudio/'edicion_integral.json')
    cursos={t['curso'] for t in planes['tomas'] if t['curso']}
    exige({'alveolar','criomapa'}<=cursos,'Faltan visitas del microscopio en la edición')
    for curso in cursos:
        exige(re.fullmatch('[a-z_]+',curso),'Código de clase inesperado')
        nombre='sintesis_'+('paralela'if curso=='paralelos'else curso)
        j=leer(estudio/(nombre+'.json'))
        exige(len(j['inicio'])==len(j['frases'])==len(j['vistas']) and len(j['frases'])>0,nombre+' no conserva las mismas vistas y frases')
        exige((estudio/(nombre+'.pcm')).stat().st_size==2*round(22050*j['duracion']),nombre+' tiene una voz distinta')
    for f,c in [('canal_enac.bin',None),('ciclo_sodio.bin',b'ASTCIC01'),('sonda_ciclo.bin',b'ASTION01'),('relieves_senal.bin',b'ASTREL01')]:
        a=estudio/f
        exige(a.is_file() and a.stat().st_size>0,'Falta la geometría de '+f)
        if c:
            with a.open('rb')as fp:exige(fp.read(8)==c,'Formato incoherente en '+f)
    exige(sha(estudio/'canal_enac.bin')==leer(r/'Documentacion/Corazon/Anatomia/ENaC.json')['sha256'],'El canal ENaC difiere del depósito verificado')
    clinica=leer(estudio/'cardiologia.json')['nodos']
    reloj=leer(estudio/'libro_corazon.json')['marcas']
    pares=leer(lector/'puentes.json')['vinculos']
    with closing(sqlite3.connect((lector/'cardio.sqlite3').resolve().as_uri()+'?mode=ro&immutable=1',uri=True)) as conn:
        m=dict(conn.execute('SELECT nombre,valor FROM meta'))
        exige(m['firma']==red['cabecera'],'F2 y F4 apuntan a versiones distintas del atlas')
        exige(m['atlas_sha256']==sha(motor/'atlas.sqlite3'),'Cambió el catálogo al que apuntan los enlaces')
        exige(m['cardiologia_sha256']==sha(estudio/'cardiologia.json') and m['libro_sha256']==sha(estudio/'libro_corazon.json'),'Volvé a indexar la edición que se va a distribuir')
        exige(len(red['documentos'])==int(m['atlas']),'Revisá el índice del atlas general')
        exige(int(m['frases'])==len(reloj) and m['libro_estado']=='final','El lector espera otro guion')
        filas=list(conn.execute('SELECT id,orden,titulo,pregunta FROM cardio ORDER BY orden'))
        exige(filas==[(q['id'],q['orden'],q['titulo'],q['pregunta'])for q in clinica],'Hay vistas distintas entre la clase y el lector')
        vn=set(conn.execute('SELECT desde,hasta FROM vinculo'))
        exige(vn=={(q['id'],u)for q in clinica for u in q['relaciones']},'Cambió una conexión entre vistas de la clase')
        exige(sorted(map(tuple,pares))==sorted(conn.execute('SELECT cardio,atlas,detalle FROM puente')),'Las conexiones entre las dos colecciones difieren')
        exige(all(a in atlas for c,a,d in pares),'Hay referencias sin destino en el atlas')
        total=conn.execute('SELECT count(*) FROM fragmento').fetchone()[0]
        exige(total==int(m['anclas']),'Faltan pasajes en el buscador')
    print(f'F2 y F4 coinciden. {len(atlas)} fichas, {len(cursos)} recorridos, {len(filas)} vistas cardíacas, {len(vn)} enlaces, {len(pares)} conexiones con el atlas y {total} pasajes cardíacos.')
if __name__=='__main__':
    verificar(Path(__file__).resolve().parents[2])

