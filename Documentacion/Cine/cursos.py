"""Recorridos de Anatomy Astra capturados en el mismo visor de Unreal."""
from montaje import *
from pieza import entregar
CREDITOS={
 'taller_arbol':[['Wasserthal y col. · TotalSegmentator 2.0.1 · s0667 · CC BY 4.0','https://zenodo.org/records/10047292'],['SEER · Anatomía de la tráquea y los bronquios','https://training.seer.cancer.gov/lung/anatomy/lung-anatomy-icdO3.html'],['Anatomía quirúrgica del árbol traqueobronquial','https://pmc.ncbi.nlm.nih.gov/articles/PMC4775257/'],['Segmentación de la vía aérea por crecimiento y morfología','https://pubmed.ncbi.nlm.nih.gov/32039883/']],
 'taller_mesa':[['Wasserthal y col. · TotalSegmentator 2.0.1 · CC BY 4.0','https://zenodo.org/records/10047292'],['OpenCV 4.5.5 · Marcadores ArUco','https://docs.opencv.org/4.5.5/d5/dae/tutorial_aruco_detection.html']],
 'taller_aire':[['Clifton y col. · Presión y flujo respiratorio, PhysioNet 1.0.0 · CC BY 4.0','https://doi.org/10.13026/xczc-3662']],
 'taller_cardio':[['Schilling y col. · Cine RM en reposo en la serie S5 · CC BY 4.0','https://zenodo.org/records/10639392']],
 'taller_musculo':[['Moo y Herzog · Tibial anterior de ratón, figura 1C · CC BY 4.0','https://doi.org/10.1038/s41598-018-33658-7']],
 'taller_renal':[['da Silva y col. · Pedicelos y recuentos de podocitos, figura 1 y tabla 2 · CC BY 4.0','https://doi.org/10.1371/journal.pone.0241745']]}
def filmar_curso(cod,nombre,titulo,tandas,partes,resumen,ejercicios,creditos,entrega=False):
    guia=salida/'Estudios'/(nombre+'.md')
    d=base/'montaje'/cod
    ruta=salida/(nombre+'.mp4')
    if entrega:
        assert guia.is_file()and ruta.is_file()
        assert len(probe(ruta,True)['chapters'])==sum(len(j)for i,j in partes)
        entregar(ruta);entregar(guia,'Lecturas')
        return
    lista={q['id']:(q,f) for t in tandas for q,f in leer(t)}
    tomas=[];hitos=[]
    for k,v in partes:
        assert v and v[0][0]==0 and k in lista
        q=lista[k][0]
        assert q['nframes']==round(reg[k]['duracion']*fps)
        tomas.append(lista[k])
        for j,texto in v:hitos.append((k,j,texto))
    montar(cod,'Anatomy Astra · '+titulo,tomas,nombre,False,hitos)
    marcas=json.loads((d/'marcas.json').read_text('utf8'))
    l=['# '+titulo,'',resumen,'','## Recorrido','']
    for i,(t,k,j,n)in enumerate(marcas):
        l.append(f'- **{tiempo(t)}**  {n}')
    l+=['','## Para volver a mirar','']
    for q,a in ejercicios:l+=[f'**{q}**','',a,'']
    l+=['## Imágenes y datos','',creditos,'','El vídeo está capturado en Unreal Engine. La narración en español se sintetizó con Piper. Su finalidad es docente. La interpretación de síntomas, estudios y tratamientos requiere valorar el contexto de cada persona.','','## Narración y referencias por escena','']
    for q,f in tomas:
        k=q['id'];c=reg[k]
        text=c['subtitulo'] if k.startswith('fx_')else c['titulo']
        t=next(t for t,i,j,n in marcas if i==k)
        l+=['### '+text,'',f'{k}  ·  Comienza en **{tiempo(t)}**','']
        for j,(ini,frase)in enumerate(zip(c['inicio'],c['frases'])):
            l.append(f'**{tiempo(t+ini)}**  {frase}\n')
        for a,b in c.get('fuentes',CREDITOS.get(k,[])):
            l.append('- ['+a.strip()+']('+b.replace('(','%28').replace(')','%29')+')')
        l+=['']
    guia.write_text('\n'.join(l),'utf8')
def ph(ready=False):
    filmar_curso('ph','El estomago el pH y el omeprazol','El estómago, el pH y el omeprazol',['zoom2'],[
      ('v_digestivo_acido',[(0,'Del esófago a la glándula'),(2,'Las dos caras de la célula parietal'),(4,'La bomba de protones y el ATP'),(7,'Cómo se lee el pH'),(8,'Qué mantiene plegada una proteína'),(10,'Dónde corta la pepsina'),(13,'Cómo se protege el revestimiento'),(14,'Sangre, pulmón y riñón')]),
      ('v_digestivo_reflujo',[(0,'La barrera contra el reflujo'),(4,'Activación del omeprazol'),(7,'Qué cambia al inhibir la bomba')]),
      ('v_digestivo_ph',[(0,'Dónde medir la acidez'),(2,'Cuántas lecturas caben en un día'),(3,'Cómo interpretar una mediana'),(6,'Tiempo por debajo de pH cuatro'),(8,'Límites del experimento')]),
      ('fx_v_digestivo_reflujo',[(0,'Volver al problema clínico'),(3,'La diana y el sitio de acción'),(6,'Qué mide la impedancia'),(8,'Qué puede persistir')])],
      'El viaje empieza en la unión del esófago con el estómago. En la pared seguimos a una célula que secreta ácido y nos acercamos a la proteína que intercambia protones y potasio. Volvemos al mismo sitio para leer qué cambia con el tratamiento y cómo se estudia.',
      [('¿Por qué un solo punto de pH representa un cambio grande?','La escala es logarítmica. Si el pH baja de tres a dos, la actividad de los iones hidrógeno se multiplica por diez. En la lección «El ácido del estómago» podés mover la regla y comprobarlo. [Definición de pH, IUPAC](https://goldbook.iupac.org/terms/view/P04524).'),
       ('¿Qué diferencia hay entre desplegar una proteína y cortarla?','Al desplegarse cambian los contactos entre partes de la cadena. Para separar la cadena en fragmentos hay que romper enlaces peptídicos. Observá cómo la pepsina acerca un enlace a su sitio catalítico. [Estructura de la pepsina](https://www.rcsb.org/structure/1PSN).'),
       ('¿De dónde salen los 54 puntos porcentuales?','En el grupo mostrado, el tiempo medio con pH gástrico inferior a cuatro pasó del 89 % al 35 %. La resta da 54 puntos porcentuales. Por otra parte, la mediana del pH pasó de 1,7 a 4,6. Son dos resúmenes de un [ensayo en voluntarios sanos](https://pubmed.ncbi.nlm.nih.gov/9305485/). Las gráficas conservan los datos publicados. El esquema de muestreo explica cómo se registran las lecturas.'),
       ('¿Por qué interesa saber dónde está la sonda?','En el estómago se investiga la acidez del contenido. En el esófago se puede investigar con qué frecuencia sube el contenido y si es ácido. La impedancia añade información sobre el paso de material. [Guía de pruebas fisiológicas del esófago](https://pmc.ncbi.nlm.nih.gov/articles/PMC9468980/).')],
      'La anatomía macroscópica se adaptó de [TotalSegmentator, Wasserthal y colaboradores](https://zenodo.org/records/10047292), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Las estructuras experimentales corresponden a una variante de la bomba gástrica porcina [6JXH](https://www.rcsb.org/structure/6JXH) y a pepsina humana [1PSN](https://www.rcsb.org/structure/1PSN). Se añadieron color, rótulos, moléculas ilustrativas y movimiento. La unión del medicamento y las etapas intermedias son una explicación del mecanismo. La escena celular, el ensayo de acidez y la tomografía proceden de fuentes distintas.',ready)
if __name__=='__main__':
    {'ph':ph}[sys.argv[1]]('entregar'in sys.argv)

