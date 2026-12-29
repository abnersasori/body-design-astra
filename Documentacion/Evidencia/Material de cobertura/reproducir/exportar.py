"""Exporta los cuadros en UTF-8 con BOM, cabeceras y campos entrecomillados por csv.writer."""
import argparse,csv,json,hashlib,os
from collections import defaultdict,Counter
from pathlib import Path
from inventario import leer,firma,norma
from nombres import superponer
from cotejo import asignar,CORRESPONDE,ESTADOS,SISTEMAS,MISMA,BORDE,TRAMO,REGION,SIN,nota_tc
from metodos import METODOS,codigo,RADIOLOGIA
from auditoria import revisar,sentido,comprobar

URL_BASE='https://zenodo.org/records/10047292'
LIC='https://creativecommons.org/licenses/by/4.0/'
REGISTROS='https://github.com/wasserth/TotalSegmentator/blob/master/resources/improvements_in_v2.md'
METAS=leer(Path('bibliografia.json'))
def url(ref):
    if not ref:return ''
    if isinstance(ref,str):
        assert ref in RADIOLOGIA
        return 'https://www.radiologyinfo.org/es/info/'+ref
    assert str(ref) in METAS
    return 'https://pubmed.ncbi.nlm.nih.gov/'+str(ref)+'/'
def autor(ref):
    if isinstance(ref,str):return 'RadiologyInfo · ACR y RSNA'
    t=METAS[str(ref)]
    personas=t['authorString'].rstrip('.').split(', ')
    return personas[0]+(' y cols.' if len(personas)>1 else '')+' ('+t['pubYear']+')'
def lista(items):return ' | '.join(map(str,items))
def fnum(x,n=3):return '' if x is None else f'{x:.{n}f}'
def si(x):return 'Sí' if x else 'No'
def tabla(out,archivo,cabecera,filas):
    file=out/archivo
    with file.open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.writer(f)
        assert len(cabecera)==len(set(cabecera))
        w.writerow(cabecera)
        for fila in filas:
            assert len(fila)==len(cabecera),(archivo,len(fila),len(cabecera),fila[:3])
            for val in fila:
                if isinstance(val,str):
                    assert '\r' not in val and '\n' not in val and '\ufffd' not in val and '\x00' not in val
                    if val.strip().startswith(('=','+','-','@')):float(val)
            w.writerow(fila)
    return file
def metodo_tc(v,asociadas):
    clave=v['id']
    excepciones={'brain':'N01','thyroid_gland':'T02','spinal_cord':'N05','vertebrae_S1':'H02','atrial_appendage_left':'C01',
                 'heart':'C01','liver':'D05','pancreas':'D02','superior_vena_cava':'V13','inferior_vena_cava':'V10',
                 'portal_vein_and_splenic_vein':'V11','pulmonary_vein':'V07','trachea':'R02','sacrum':'H02'}
    if clave in excepciones:return excepciones[clave]
    if clave.startswith('autochthon_'):return 'M01'
    if clave.startswith('iliopsoas_'):return 'M01'
    if clave.startswith('brachiocephalic_vein_'):return 'V13'
    if clave.startswith('iliac_vena_'):return 'V10'
    if clave.startswith('iliac_artery_'):return 'V01'
    codigos={p['codigo'] for p in asociadas if p['estado']!=REGION}
    assert len(codigos)==1,(clave,codigos)
    return list(codigos)[0]
def titulo_malla(v):
    if not v:return ''
    if v['id'].startswith('lung_'):return v['organo'].replace('Lóbulo ','Lóbulo pulmonar ')
    if v['id'].startswith('subclavian_artery'):return 'Arteria '+v['organo'].lower()
    if v['id'].startswith('autochthon_'):return v['organo'].replace('Músculo profundo','Grupo muscular profundo')
    if v['id']=='urinary_bladder':return 'Vejiga urinaria'
    if v['id']=='thyroid_gland':return 'Glándula tiroides'
    return v['organo']
def sistemas_heredados(a):
    return lista(SISTEMAS[c] for c in a['sistemas']) if a['sistemas'] else 'Sin clasificar'
def rotulo_sistema(a):
    j=a['id']
    if j==2247:return 'Piel'
    if j in [330,372,2228,2229]:return 'Muscular'
    if j in [465,474]:return 'Sentidos'
    if j in [1795,1796,1819,1829,1864,1874]:return 'Nervioso'
    if j==2187:return 'Sentidos'
    return sistemas_heredados(a)
def generar(p,out):
    manifiesto=leer(Path('inventario.json'))
    datos=manifiesto['piezas']
    q=leer(p/'Content/Datos/Astra/TC/volumen.json')
    tc=comprobar(p,manifiesto,q)
    # Los rótulos sirven como capa de lectura, sin reescribir la fuente.
    rotulos=leer(p/'Guiones/rotulos_astra.json')
    propuesta=superponer(datos)
    for k,r in rotulos.items():
        assert r['base']==datos[int(k)]['nombre']
        datos[int(k)]['es']=r['astra']
    assert propuesta=={k:r['astra'] for k,r in rotulos.items()},'La capa de rótulos cambió. Revisar antes de generar la tabla.'
    asignar(datos,tc)
    principal=[];detalles=[];avisos=[];inversas=[];escala=[];metodos=[];fuentes=[]
    relacion=defaultdict(list)
    for a in datos:
        j=a['id']
        cod=codigo(a)
        a['codigo']=cod
        metodo,pregunta,limite,f1,f2=METODOS[cod]
        clave=a['clave']
        if clave:relacion[clave].append(a)
        v=tc.get(clave)
        estado=a['estado']
        motivo=a['motivo']
        if v and v['parcial']:motivo+=' La máscara alcanza el borde de la adquisición y puede estar incompleta.'
        if j==710:motivo+=' Un vóxel aislado altera el tamaño de la caja de TC.'
        if j in [1260,1291,1329,1690,1721]:motivo+=' No se verificó la igualdad de los extremos.'
        revisiones=revisar(a)
        titulo=titulo_malla(v)
        principal.append([j,a['es'],rotulo_sistema(a),estado,titulo,v['caso'] if v else '',
            v['indice'] if v else '',si(v['parcial']) if v else '',motivo,
            metodo,pregunta,limite,autor(f1),url(f1),url(f2),cod,clave,
            lista(x for x,y in revisiones),a['nombre'],a['glb']+'.glb'])
        for clase,nota in revisiones:
            avisos.append([j,a['es'],clase,a['nombre'],nota,a['origen'],a['glb']+'.glb',a['lado'],*map(fnum,a['centro']),fnum(a['mediana_x']),clave])
        detalles.append([j,a['es'],a['nombre'],a['origen'],a['glb']+'.glb',
            sistemas_heredados(a),lista(a['sistemas']),a['lado'],sentido(a),*map(fnum,a['centro']),*map(fnum,a['tam']),
            fnum(a['xmin']),fnum(a['xmax']),fnum(a['mediana_x']),a['vertices'],a['caras'],
            lista(a['mismos_triangulos']),rotulos.get(str(j),{}).get('motivo',''),a['huella_triangular']])
        if estado in [MISMA,BORDE]:
            # No sumar ni comparar volúmenes entre atlas y TC. Las cajas son datos de control, no ejes anatómicos.
            caja_atlas=max(a['tam'])
            caja_tc=max(v['tam'])
            relacion_tam=caja_atlas/caja_tc
            observacion=''
            if j==710:observacion='El ancho de TC incorpora un vóxel aislado al otro lado. El bloque principal abarca 133,5 mm en X.'
            elif estado==BORDE:observacion='La máscara de TC alcanza un borde. No inferir longitud o volumen completos.'
            elif j in (2176,2057):observacion='La distensión modifica la caja.'
            elif j in (1291,1329,1690,1721,1260):observacion='La orientación y los extremos representados del vaso pueden variar.'
            elif 2242<=j<=2246:observacion='Influyen la postura y la inspiración. No se midió equivalencia anatómica.'
            elif v['componentes']>1:observacion='La caja incluye componentes desconectados. No es una longitud anatómica.'
            else:observacion='La orientación, la postura y la persona pueden cambiar el tamaño de la caja.'
            escala.append([j,a['es'],v['indice'],titulo,*map(fnum,a['tam']),*map(fnum,v['tam']),si(v['parcial']),
                           v['componentes'],fnum(relacion_tam),observacion])
    for v in tc.values():
        clave=v['id']
        asociadas=relacion[clave]
        por_tipo={s:[a['id'] for a in asociadas if a['estado']==s] for s in ESTADOS[:4]}
        lam=min((a['estado'] for a in asociadas),default='Sin pieza homóloga en el atlas')
        cod=metodo_tc(v,asociadas)
        metodo,_,limite,f1,f2=METODOS[cod]
        inversas.append([v['indice'],titulo_malla(v),v['caso'],lam,
            lista(por_tipo[MISMA]+por_tipo[BORDE]),lista(por_tipo[TRAMO]),lista(por_tipo[REGION]),
            si(v['parcial']),nota_tc(v),clave,metodo,limite,url(f1),url(f2),cod,
            v['componentes'],v['voxeles'],fnum(v['ml']),fnum(v['ml_malla']),fnum(v['diferencia_pct']),
            fnum(v['dice'],7),v['nt'],v['inicio'],v['mascara_inicio'],v['sha256'],URL_BASE])
    referencias=defaultdict(list)
    for c,(metodo,pregunta,limite,f1,f2) in sorted(METODOS.items()):
        referencias[f1].append(c)
        if f2:referencias[f2].append(c)
        metodos.append([c,metodo,pregunta,limite,sum(a['codigo']==c for a in datos),
            sum(metodo_tc(v,relacion[v['id']])==c for v in tc.values()),autor(f1),url(f1),autor(f2) if f2 else '',url(f2)])
    for k in [37795137,26883033]:referencias[k].append('Resumen')
    for ref,codes in sorted(referencias.items(),key=lambda e:autor(e[0])):
        if isinstance(ref,str):
            fuentes.append([lista(codes),autor(ref),RADIOLOGIA[ref],'Guía en español',url(ref),'',''])
        else:
            t=METAS[str(ref)]
            fuentes.append([lista(codes),autor(ref),t['title'],t['journalTitle'],url(ref),
                'https://doi.org/'+t['doi'] if t['doi'] else '',
                'https://pmc.ncbi.nlm.nih.gov/articles/'+t['pmcid']+'/' if t['pmcid'] else ''])
    fuentes.extend([['TC','Wasserthal J (2023)','TotalSegmentator, versión 2.0.1','Zenodo',URL_BASE,'https://doi.org/10.5281/zenodo.10047292',''],
                    ['TC','Creative Commons','Atribución 4.0 Internacional','Licencia',LIC,'',''],
                    ['TC','Equipo de TotalSegmentator','Notas sobre cambios de etiquetas en la versión 2','Proyecto',REGISTROS,'','']])
    tabla(out,'Piezas.csv',['ID atlas','Pieza en Anatomy Astra','Sistema de consulta','Relación con la TC','Malla TC vinculada o de contexto',
        'Caso TC','Índice TC','Llega al borde','Alcance del vínculo','Técnica propuesta para contrastar','Qué se puede revisar','Límite del método',
        'Referencia principal','Enlace principal','Enlace complementario','Método','Clave exacta TC','Aviso de revisión','Rótulo heredado','Archivo de origen'],principal)
    tabla(out,'Mallas_TC.csv',['Índice TC','Estructura de TC','Caso TC','Vínculo más específico','IDs de igual estructura nominal',
        'IDs de partes o conjuntos','IDs solo de contexto','Llega al borde','Nota de alcance','Clave exacta TC','Técnica propuesta para contrastar',
        'Límite del método','Enlace principal','Enlace complementario','Método','Componentes de malla','Vóxeles de máscara','Máscara capturada (mL)',
        'Malla capturada (mL)','Diferencia de volumen (%)','Dice de malla con máscara','Triángulos TC','Inicio en volumen.bin (bytes)',
        'Inicio en mascaras.bin (bytes)','SHA-256 de máscara NIfTI de origen','Conjunto de datos'],inversas)
    tabla(out,'Geometria.csv',['ID atlas','Pieza en Anatomy Astra','Rótulo heredado','Segundo rótulo de origen','Archivo GLB','Sistemas heredados',
        'Códigos de sistema','Lado en el rótulo de origen','Posición respecto al plano X igual a cero','Centro X (mm)','Centro Y (mm)','Centro Z (mm)',
        'Ancho X (mm)','Profundidad Y (mm)','Alto Z (mm)','Mínimo X (mm)','Máximo X (mm)','Mediana X de los vértices (mm)','Coordenadas distintas',
        'Triángulos','ID con misma firma de triángulos','Motivo del rótulo superpuesto','Firma triangular SHA-256'],detalles)
    tabla(out,'Revisiones.csv',['ID atlas','Pieza en Anatomy Astra','Aviso','Rótulo heredado','Qué revisar','Segundo rótulo de origen','Archivo GLB','Lado en el rótulo de origen',
        'Centro X (mm)','Centro Y (mm)','Centro Z (mm)','Mediana X de los vértices (mm)','Clave exacta TC'],avisos)
    tabla(out,'Escala.csv',['ID atlas','Pieza en Anatomy Astra','Índice TC','Estructura de TC','Atlas X (mm)','Atlas Y (mm)','Atlas Z (mm)',
        'TC X (mm)','TC Y (mm)','TC Z (mm)','Llega al borde','Componentes de malla TC','Mayor dimensión de caja atlas sobre TC','Precaución'],escala)
    tabla(out,'Tecnicas.csv',['Método','Técnica de contraste propuesta','Qué se puede revisar','Límite','Piezas del atlas','Mallas de TC',
        'Referencia principal','Enlace principal','Referencia complementaria','Enlace complementario'],metodos)
    tabla(out,'Referencias.csv',['Métodos o apartado','Responsable y año','Publicación o recurso','Procedencia','Enlace de la fuente','DOI','Texto completo en PMC'],fuentes)
    archivos=manifiesto['archivos'].copy()
    for fn in ['Guiones/rotulos_astra.json','Content/Datos/Astra/TC/mascaras.bin','Content/Datos/Astra/TC/volumen.bin']:
        archivos[fn]=firma(p/fn)
    tabla(out,'Origenes.csv',['Archivo de referencia dentro del proyecto','SHA-256'],sorted(archivos.items()))
    print('Piezas',len(principal),'Mallas',len(inversas),'Técnicas',len(metodos),'Referencias',len(fuentes),'Revisiones',len(avisos))
    print(Counter(row[3] for row in principal))
    print(Counter(row[3] for row in inversas))
    print('Posiciones',Counter(sentido(a) for a in datos))
    print('Avisos',Counter(row[2] for row in avisos))

if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('proyecto',type=Path)
    ap.add_argument('--salida',type=Path,default=Path.cwd())
    args=ap.parse_args()
    args.salida.mkdir(exist_ok=True,parents=True)
    generar(args.proyecto,args.salida)

