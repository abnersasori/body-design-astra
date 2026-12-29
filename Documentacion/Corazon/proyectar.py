"""Grabación por capítulos dentro de Unreal. El audio de la edición es el único reloj."""
import csv,hashlib,json,math,os,re,shutil,subprocess,sys,time
from pathlib import Path as P
from fractions import Fraction
libro=P(__file__).resolve().parent
app=libro.parents[1]
def area():
    nombre=os.environ.get('ASTRA_TOMA','primera')
    if not re.fullmatch('[a-zA-Z0-9_-]{1,56}',nombre):raise ValueError('Elegí un nombre de rodaje corto, con letras y números.')
    return app/'Saved/Corazon'/nombre
w=area()
salida=w/'PeliculaCorazon'
fuente=app/'Content/Datos/Astra/origenes'
video='Corazón · Del pulmón a la célula y al infarto'
destino=w/'Exportado'
fps=24
barras=[0,7,12,16,22,26,29,32,40,48,52,62,68,74,81,85,94,102,110,112]
def leer(f):return json.loads(f.read_text('utf-8-sig'))
def poner(f,v):
    f.parent.mkdir(exist_ok=True,parents=True)
    n=f.with_suffix(f.suffix+'.sig')
    n.write_text(json.dumps(v,ensure_ascii=False,indent=1),'utf8')
    n.replace(f)
def sha(f):
    with f.open('rb')as a:return hashlib.file_digest(a,'sha256').hexdigest()
def ejecutar(*args):
    return subprocess.run([str(i) for i in args],text=True,encoding='utf8',errors='replace',check=True,capture_output=True).stdout
def formato(t):return ':'.join(f'{x:02}'for x in (int(t)//3600,int(t)//60%60,int(t)%60))
def ffprobe(f):return json.loads(ejecutar('ffprobe','-v','error','-show_streams','-show_chapters','-show_format','-of','json',f))
def reloj(s,unidad):return (2*s*fps+unidad-1)//(2*unidad)
def foco(i):return 'toma'+str(i).zfill(3)
def lote(n):return 'peliculaAstra'+str(n).zfill(2)
def identificador(i):return next(n for n in range(len(barras)-1) if barras[n]<=i<barras[n+1])
def archivo(i):return w/lote(identificador(i))/(foco(i)+'.mp4')
def inventario(comprobar=False):
    indice=leer(libro/'indice_corazon.json')
    marcas=leer(fuente/'libro_corazon.json')
    ctrl=leer(libro/'control_montaje.json')
    assert not ctrl['alertas']and not indice['parcial'] and not indice['ensayo']and not marcas['solo_control']
    u=indice['frecuencia']
    assert u==22050 and len(indice['temas'])==112 and len(marcas['marcas'])==1505
    if comprobar:
        for k,h in ctrl['sha256'].items():
            assert sha((fuente if k in ('libro_corazon.pcm','libro_corazon.json')else libro)/k)==h,k
        for f in ('libro_corazon.json','libro_corazon.pcm'):
            assert sha(fuente/f)==ctrl['sha256'][f],f
    ts=[];acum=0;num=0
    for i,q in enumerate(indice['temas']):
        f0=reloj(q['inicio_muestra'],u);f1=reloj(q['fin_exclusivo'],u)
        assert f0==acum and f1>f0 and q['orden']==i and q['inicio_muestra']==round(q['inicio']*u)
        assert q['con_voz']==q['frases']and q['estimadas']==0 and q['estado']=='completo'
        # El cuadro j representa el centro de la ventana j/24 … (j+1)/24.
        # Si una frontera coincide con medio cuadro, se elige el capítulo posterior.
        t=(f0+.5)/fps
        t=max(t,q['inicio'])
        assert t+float(f1-f0-1)/fps<q['fin'] and abs(t-q['inicio'])<1/fps+1e-6
        assert q['primera_marca']==num+1
        for j in range(q['frases']):
            m=marcas['marcas'][num]
            assert m['plano']==1000+i and m['pista']==q['id'] and m['titulo']==q['titulo'] and m['inicio']<m['fin']
            assert q['inicio']<=m['inicio']<m['fin']<=q['fin']
            num+=1
        ts.append(dict(numero=i,titulo=q['titulo'],id=q['id'],comando=q['comando'],inicio=f0,fin=f1,frames=f1-f0,voz=q['inicio'],muestra=t,lote=identificador(i),fuentes=q['fuentes']))
        acum=f1
    assert acum==reloj(indice['muestras'],u)and num==len(marcas['marcas'])
    return ts
def entrada(q):
    return dict(id='c_pulso',f=0.,muestra=q['muestra'],nombre=foco(q['numero']),video=True,cine=False,panel='',paseo='libro_corazon',fin=q['frames']/fps)
def verificar_clip(i,ts,forzar=False):
    f=archivo(i)
    if not f.is_file() or not f.stat().st_size:return False
    marca=f.with_suffix('.ficha.json')
    q=ts[i]
    if marca.exists()and not forzar:
        info=leer(marca)
        if info['plan']==q and info['bytes']==f.stat().st_size and info['fecha']==f.stat().st_mtime_ns:return True
    try:
        datos=ffprobe(f)
        v=datos['streams'][0]
        assert len(datos['streams'])==1 and v['codec_name']=='h264'and v['pix_fmt']=='yuv420p'
        assert int(v['nb_frames'])==q['frames']and (v['width'],v['height'])==(1920,1080)
        assert Fraction(v['avg_frame_rate'])==fps and Fraction(v['time_base'])*int(v['duration_ts'])==Fraction(q['frames'],fps)
        assert not datos['chapters']
        if marca.is_file():
            anterior=leer(marca)
            if q!=anterior['plan']:raise ValueError(f'El reloj de la toma {i} ha cambiado. Usá otra carpeta de edición.')
        poner(marca,dict(plan=q,bytes=f.stat().st_size,fecha=f.stat().st_mtime_ns,sha256=sha(f)))
        return True
    except (subprocess.CalledProcessError,IndexError,KeyError,AssertionError):
        return False
def plan(n,ensayo=False):
    ts=inventario()
    nombre=lote(n)
    prelim={}
    carpeta=w/nombre
    carpeta.mkdir(exist_ok=True,parents=True)
    faltan=[entrada(ts[i])for i in range(barras[n],barras[n+1]) if ensayo or not verificar_clip(i,ts)]
    if not faltan:return None
    if not ensayo:
        for toma in faltan:
            anterior=carpeta/(toma['nombre']+'.mp4')
            if anterior.exists():
                reserva=anterior.with_name(anterior.stem+f'.incompleta-{time.time_ns()}.mp4')
                anterior.replace(reserva)
        final=carpeta/'terminado.txt'
        if final.exists():final.replace(final.with_name('estado-'+str(time.time_ns())+'.txt'))
    calentar=dict(faltan[0],nombre='previo',video=False,fin=0.)
    prelim.update(carpeta=carpeta.resolve().as_posix(),fps=fps,planos=[calentar,*faltan],ffmpeg=str(P(shutil.which('ffmpeg')).resolve()))
    poner(w/(nombre+'.json'),prelim)
    return nombre
def comprobar(n):
    ts=inventario()
    nombre=lote(n)
    carpeta=w/nombre
    assert (carpeta/'terminado.txt').read_text('utf-8-sig')=='OK'
    reg=(w/(nombre+'.log')).read_text('utf-8-sig',errors='replace')
    assert 'ASTRA PRUEBA COMPLETA' in reg and 'LogTemp: Error: ASTRA' not in reg and 'Fatal error'not in reg
    filmaciones=leer(w/(nombre+'.json'))['planos']
    cierres=[(int(a),int(b))for a,b in re.findall(r'ASTRA CIERRE (\d+) fotogramas, ffmpeg (-?\d+)',reg)]
    assert cierres==[(round(t['fin']*fps),0)for t in filmaciones if t['video']],cierres
    for i in range(barras[n],barras[n+1]):
        assert verificar_clip(i,ts,True),i
    print('OK',n,len(cierres),'capítulos nuevos',sum(fr for fr,_ in cierres),'cuadros')
def resumen():
    ts=inventario()
    completados=[t for t in ts if archivo(t['numero']).with_suffix('.ficha.json').exists()]
    print(len(completados),'de',len(ts),'capítulos,',sum(t['frames']for t in completados),'de',ts[-1]['fin'],'cuadros')
    salida.mkdir(exist_ok=True,parents=True)
    poner(salida/'capitulos.json',ts)



def texto_ff(s):return ''.join(('\\'if c in '\\;#='else '')+c for c in s.replace('\n',' '))
def lista(ts):
    ar=salida/'capitulos.ffconcat'
    m=salida/'marcadores.ffmetadata'
    line=['ffconcat version 1.0']
    cap=[';FFMETADATA1','title='+texto_ff(video),'artist=Anatomy Astra','comment=Clase en español. Material educativo. La imagen y la narración pertenecen a la misma edición del libro.']
    for q in ts:
        i=q['numero']
        f=archivo(i)
        assert verificar_clip(i,ts,True),i
        ns=round(q['fin']*1.e6/fps)-round(q['inicio']*1.e6/fps)
        ruta=f.resolve().as_posix().replace("'","'\\''")
        line += [f"file '{ruta}'",f'duration {ns/1e6:.6f}']
        cap+=['[CHAPTER]','TIMEBASE=1/24000','START='+str(q['inicio']*1000),'END='+str(q['fin']*1000),'title='+texto_ff(f"{i+1:03d} · "+q['titulo'])]
    ar.write_text('\n'.join(line)+'\n','utf8')
    m.write_text('\n'.join(cap)+'\n','utf8')
    return ar,m
def montar():
    ts=inventario(True)
    salida.mkdir(exist_ok=True,parents=True)
    ar,m=lista(ts)
    toma=salida/'primera_mezcla.mp4'
    final=salida/(video+'.mp4')
    # Un único codificado de la voz evita pérdidas y discontinuidades entre tomas.
    cmd=['ffmpeg','-loglevel','error','-y','-nostdin','-f','concat','-safe','0','-i',str(ar),
      '-f','s16le','-ar','22050','-ac','1','-i',str(fuente/'libro_corazon.pcm'),
      '-f','ffmetadata','-i',str(m),'-map','0:v:0','-map','1:a:0','-map_metadata','2','-map_chapters','2',
      '-metadata:s:a:0','language=spa','-metadata:s:v:0','language=spa','-c:v','copy','-c:a','aac',
      '-ar','44100','-b:a','160k','-video_track_timescale','24000','-movflags','+faststart',str(toma)]
    print('Uniendo vídeo y narración',flush=True)
    subprocess.run(cmd,check=True)
    revisar(toma,ts)
    toma.replace(final)
    print('Película validada',final,final.stat().st_size,flush=True)
def revisar(f,ts):
    informe=ffprobe(f)
    v=next(q for q in informe['streams']if q['codec_type']=='video')
    a=next(q for q in informe['streams']if q['codec_type']=='audio')
    assert len(informe['chapters'])==len(ts)
    assert int(v['nb_frames'])==ts[-1]['fin']and int(v['duration_ts'])==ts[-1]['fin']*1000
    assert Fraction(v['r_frame_rate'])==fps and Fraction(v['avg_frame_rate'])==fps
    assert v['width']==1920 and v['height']==1080 and v['codec_name']=='h264' and v['pix_fmt']=='yuv420p'
    assert a['codec_name']=='aac' and int(a['sample_rate'])==44100 and a['tags']['language']=='spa'
    assert abs(float(a['duration'])-leer(fuente/'libro_corazon.json')['duracion'])<.002
    assert abs(float(v['duration'])-float(a['duration']))<=.023
    assert abs(float(v['start_time']))<.001 and abs(float(a['start_time']))<.001
    for q,t in zip(informe['chapters'],ts):
        assert abs(float(q['start_time'])-t['inicio']/fps)<.002 and abs(float(q['end_time'])-t['fin']/fps)<.002
        assert q['tags']['title']==f"{t['numero']+1:03d} · "+t['titulo']
    print('Marcas y relojes correctos. Verificando paquetes.',flush=True)
    tags=ejecutar('ffprobe','-v','error','-select_streams','v:0','-show_entries','packet=pts,duration','-of','csv=p=0',f)
    datos=[tuple(map(int,r.split(',')[:2]))for r in tags.strip().splitlines()if r.strip()]
    assert len(datos)==int(v['nb_frames'])
    assert all(j==i*1000 and d==1000 for i,(j,d)in enumerate(sorted(datos)))
    print('Decodificando el montaje completo.',flush=True)
    subprocess.run(['ffmpeg','-v','error','-xerror','-nostdin','-threads','3','-i',str(f),'-map','0:v','-map','0:a','-f','null','-'],check=True)
    poner(salida/'verificacion.json',dict(titulo=video,bytes=f.stat().st_size,sha256=sha(f),video=v,audio=a,capitulos=informe['chapters'],cuadros=len(datos),voz_sha256=sha(fuente/'libro_corazon.pcm'),marcas_sha256=sha(fuente/'libro_corazon.json')))
def asegurar(f,t):
    if t.exists():
        if sha(t)==sha(f):return
        raise FileExistsError(t)
    t.parent.mkdir(exist_ok=True,parents=True)
    prov=t.with_name(t.name+'.entrega')
    shutil.copy2(f,prov)
    assert sha(prov)==sha(f)
    prov.replace(t)
def publicar():
    ts=inventario()
    f=salida/(video+'.mp4')
    resultado=leer(salida/'verificacion.json')
    assert sha(f)==resultado['sha256']and resultado['voz_sha256']==sha(fuente/'libro_corazon.pcm')
    entrega=[(f,destino/f.name),(libro/'libro_corazon.srt',destino/(video+'.srt'))]
    for a,b in entrega:asegurar(a,b)
    for s in ['lectura_corazon.md','indice_corazon.csv','indice_corazon.json','libro_corazon.json']:
        asegurar((fuente if s=='libro_corazon.json'else libro)/s,destino/'Lecturas'/'Corazón'/s)
    asegurar(salida/'verificacion.json',destino/'Evidencia'/'Corazón · integridad de la película.json')
    print('Publicado en',destino,resultado['sha256'])
if __name__=='__main__':
    modo=sys.argv[1]
    if modo=='plan':
        n=int(sys.argv[2])
        print(plan(n)or 'LISTO')
    elif modo=='probar':comprobar(int(sys.argv[2]))
    elif modo=='resumen':resumen()
    elif modo=='validar':print(len(inventario(True)),'vistas del libro y archivos de voz verificados')
    elif modo=='montar':montar()
    elif modo=='publicar':publicar()
    else:raise ValueError(modo)
