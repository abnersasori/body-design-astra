"""Edición del capítulo autónomo y entrega bajo el nombre del curso."""
from montaje import *
import shutil,hashlib
def destino():
    return Path(os.environ.get('ASTRA_MEDICINA',str(Path.home()/'Videos/chat gpt/Medicina')))
def sha(f):
    h=hashlib.sha256()
    with f.open('rb') as file:
        for b in iter(lambda:file.read(1024*1024),b''):h.update(b)
    return h.hexdigest()
def entregar(f,sub=''):
    d=destino()/sub;d.mkdir(exist_ok=True,parents=True)
    t=d/f.name
    h=sha(f)
    if not t.exists()or sha(t)!=h:
        tmp=t.with_suffix(t.suffix+'.part')
        shutil.copy2(f,tmp)
        assert sha(tmp)==h,tmp
        tmp.replace(t)
    print(f.name,t.stat().st_size,h)
def sencillo(nm,k,nombre,items,nota='',sub=''):
    q,archivo=next((x,f)for x,f in leer(nm)if x['id']==k)
    d=base/'montaje'/k
    d.mkdir(exist_ok=True,parents=True)
    t=salida/(nombre+'.mp4');tmp=d/'previa.mp4'
    verificar_video(archivo,q['nframes'])
    info=reg[k];frases=info['frases'];inicios=info['inicio'];total=q['nframes']/fps
    meta=[';FFMETADATA1','title='+ffesc(nombre),'artist=Anatomy Astra','genre=Educación','comment='+ffesc(nota)]
    tiempos=[0]+[inicios[i] for i,x in items[1:]]+[total]
    guia=['# '+nombre,'',nota,'','## Recorrido','']
    for n,(_,texto) in enumerate(items):
        meta+=['[CHAPTER]','TIMEBASE=1/1000',f'START={round(tiempos[n]*1000)}',f'END={round(tiempos[n+1]*1000)}','title='+ffesc(texto)]
        guia.append(f'- **{tiempo(tiempos[n])}**  {texto}')
    guia+=['','## Fuentes de la clase','']+['- ['+a+']('+b.replace('("','%28"').replace('(','%28').replace(')','%29')+')' for a,b in info['fuentes']]+['','## Narración','']
    guia.extend(f'**{tiempo(v)}**  {r}\n'for v,r in zip(inicios,frases))
    (d/'meta').write_text('\n'.join(meta)+'\n','utf8')
    subprocess.run(['ffmpeg','-nostdin','-v','error','-y','-i',str(archivo),'-f','s16le','-ar','22050','-ac','1','-i',str(datos/(k+'.pcm')),'-f','ffmetadata','-i',str(d/'meta'),'-map','0:v:0','-map','1:a:0','-map_metadata','2','-map_chapters','2','-metadata:s:a:0','language=spa','-c:v','copy','-c:a','aac','-ar','44100','-b:a','112k','-af','volume=-0.8dB,apad','-t',f'{total:.8f}','-movflags','+faststart',str(tmp)],check=True)
    b=probe(tmp,True)
    assert len(b['chapters'])==len(items)and len([s for s in b['streams']if s['codec_type']=='audio'])==1
    assert all(abs(float(s['duration'])-total)<.04 for s in b['streams']if s['codec_type'] in ('audio','video'))
    verificar_video(tmp,q['nframes'])
    subprocess.run(['ffmpeg','-nostdin','-v','error','-xerror','-threads','2','-i',str(tmp),'-f','null','-'],check=True)
    tmp.replace(t)
    g=salida/'Estudios'/(nombre+'.md')
    g.write_text('\n'.join(guia)+'\n','utf8')
    print(tiempo(total,True),len(b['chapters']),nombre)
    entregar(t,sub);entregar(g,'Lecturas')
if __name__=='__main__':
    if 'pulmon' in sys.argv:
        sencillo('zoom1','p_micro','Como leer el pulmon al microscopio',[(0,'Localizar el lóbulo'),(2,'Del bronquio al alvéolo'),(6,'El espacio claro'),(9,'La pared compartida'),(11,'La tinción'),(13,'Núcleos y capilares'),(16,'Reconocer otro tabique'),(19,'Qué mide la imagen'),(22,'Una medición en pulmón vivo')],'Anatomy Astra · Clase de microscopía. Fotografía de Yale Rosen, Normal lung Alveoli, CC BY-SA 2.0. https://commons.wikimedia.org/wiki/File:Normal_lung_Alveoli_(3678762542).jpg. Encuadre, ampliaciones y marcas añadidas. La adaptación de la fotografía se comparte bajo https://creativecommons.org/licenses/by-sa/2.0/. La tomografía de referencia procede de TotalSegmentator, Wasserthal y cols., v2.0.1, caso s0667, CC BY 4.0. Segmentación y recorrido didáctico. https://zenodo.org/records/10047292. Distintas muestras. Guía educativa en español.')


    if 'musculo' in sys.argv:
        sencillo('zoom1','m_paso','Del cuerpo al capilar del musculo',[(0,'Ubicar la pantorrilla izquierda'),(2,'Arterias y venas'),(4,'Dentro del sóleo'),(6,'Capilares alrededor de una fibra'),(8,'Glóbulos rojos y oxígeno'),(12,'Mioglobina y mitocondrias'),(17,'La llegada de la glucosa'),(19,'GLUT4 y la membrana'),(23,'Fosforilación y glucólisis'),(26,'De la mitocondria al ATP'),(29,'Contracción'),(30,'El dióxido de carbono y la sangre venosa'),(32,'Regreso al corazón y a los pulmones')],'Anatomy Astra · Trayecto narrado en Unreal Engine. Macroanatomía adaptada de BodyParts3D, © The Database Center for Life Science, CC BY 4.0. https://dbarchive.biosciencedbc.jp/en/bodyparts3d/lic.html. Microcirculación y animación molecular ilustrativas. La escala cambia al acercarse. Los trazadores animados muestran un recorrido posible.')
