"""Montaje sin recodificar la imagen. Compensa el redondeo acumulado de cada corte
a fotogramas enteros en las pausas, con audio mono de 22.050 Hz y metadatos de capítulos."""
import subprocess, json, math, array, csv, re, os, sys, time
from pathlib import Path
from preparar import base,datos,reg,cap,fps
R=22050
salida=base.parent/'outputs'
def probe(f,capitulos=False):
    a=['ffprobe','-v','error','-show_entries','stream=index,codec_type,codec_name,width,height,avg_frame_rate,nb_frames,start_time,duration,sample_rate,time_base:format=duration,size']
    if capitulos:a+=['-show_chapters']
    p=subprocess.run(a+['-of','json',str(f)],check=True,stdout=subprocess.PIPE)
    return json.loads(p.stdout)
def tiempo(t,ms=False):
    n=round(t*1000)
    h,n=divmod(n,3600000);m,n=divmod(n,60000);s,u=divmod(n,1000)
    return f'{h:02d}:{m:02d}:{s:02d}'+(f',{u:03d}' if ms else '')
def ffesc(t):
    return re.sub(r'([\\=;#])',r'\\\1',t)
def verificar_video(f,n):
    assert f.exists() and f.stat().st_size>1300,f
    info=probe(f)
    v=next(s for s in info['streams'] if s['codec_type']=='video')
    assert (v['width'],v['height'],v['avg_frame_rate'],int(v['nb_frames']))==(1920,1080,f'{fps}/1',n), (f,v,n)
    # En MP4 la cabecera puede redondear la duración al ms, aunque
    # el recuento de cuadros y el tiempo de cada muestra sean exactos.
    assert abs(float(v['duration'])-n/fps)<.0011,(f,v)
    return int(info['format']['size'])
def leer(nombre):
    j=json.loads((base/f'{nombre}.json').read_text('utf8'))
    assert j['fps']==fps
    for q in j['planos']:
        if not q['video']:continue
        yield(q,Path(j['carpeta'])/(q['nombre']+'.mp4'))
def montar(codigo,titulo,tomas,nombre,entera=True,hitos=None):
    d=base/'montaje'/codigo
    d.mkdir(exist_ok=True,parents=True)
    mf=d/'capitulos.ffmeta';c=d/'tomas.ffconcat';voz=d/'voz.s16le'
    parts=[';FFMETADATA1',f'title={ffesc(titulo)}','artist=Anatomy Astra','genre=Documental','comment=Reconstrucciones de investigación e ilustraciones nativas de Unreal Engine. Fuentes y límites en la guía de Anatomy Astra. Contenido docente.']
    orden=['ffconcat version 1.0']
    sub=[];clk=0;tabla=[];idx=1
    notas=['# '+titulo,'','La película se organiza por órganos y procesos. Los tiempos coinciden con los marcadores del archivo MP4. Los códigos que empiezan por acto_ corresponden a las transiciones del documental. Los que empiezan por taller_ corresponden a las guías de medición y lectura de estudios del mismo visor. Los demás capítulos se pueden buscar por título en el atlas de Unreal.','','| Tiempo | Sistema | Capítulo | Código |','|---|---|---|---|']
    if entera:
        assert [j['id'] for j,f in tomas]==[j['id'] for j in cap],'Faltan capítulos o hay duplicados.'
    with voz.open('wb') as track:
        for i,(q,path) in enumerate(tomas,1):
            k=q['id'];n=q['nframes'];j1,j2=q['frases'];item=reg[k]
            if entera:assert n==round(item['duracion']*fps) and q['inicio']==0,k
            tam=verificar_video(path,n)
            orden+=[f"file '{path.as_posix()}'",f'duration {n/fps:.9f}']
            t0=clk/fps; t1=(clk+n)/fps; tituloCap=item['titulo'];g=item['grupo']
            if k.startswith('fx_'):tituloCap='Farmacología · '+item['subtitulo']
            if k.startswith('taller_estudio_'):tituloCap='Lectura del estudio · '+item['subtitulo']
            elif k.startswith('taller_'):tituloCap='Guía de medición · '+tituloCap
            ns=round((clk+n)*R/fps)-round(clk*R/fps)
            with ((base/'portadas' if k.startswith('acto_') else datos)/(k+'.pcm')).open('rb') as f:
                f.seek(2*round(q['inicio']*R));audio=f.read(ns*2)
                if entera:
                    extra=f.read()
                    assert len(extra)<R*.05 and (not extra or max(extra)==0),(k,'corte dentro de audio')
            assert len(audio)>=ns*2-2*R*.022 and len(audio)>R*3,(k,ns,len(audio))
            if j1:
                # El inicio se ajusta al reloj de la voz. El vecindario previo debe estar en silencio.
                raw=(datos/(k+'.pcm')).read_bytes();m=2*round(q['inicio']*R)
                assert not any(raw[max(0,m-1500):m]),(k,'corte de apertura')
            if j2+1<len(item['inicio']):assert not any(audio[-1200:]),(k,'corte cerrado antes del fin de frase')
            track.write(audio.ljust(ns*2,b'\x00'))
            parts+=['[CHAPTER]','TIMEBASE=1/1000',f'START={round(t0*1000)}',f'END={round(t1*1000)}',f'title={i:02d} · {ffesc(g)} · {ffesc(tituloCap)}']
            notas.append(f'| {tiempo(t0)} | {g} | {tituloCap} | {k} |')
            for m in range(j1,j2+1):
                ta=max(t0,t0+item['inicio'][m]-q['inicio'])
                tb=min(t1,t0+(item['inicio'][m+1]-.14 if m+1<len(item['inicio']) else item['duracion']-.62)-q['inicio'])
                assert tb>ta+.5,(k,ta,tb)
                sub.extend([str(idx),tiempo(ta,1)+' --> '+tiempo(tb,1),item['frases'][m],''])
                idx+=1
            tabla.append([i,k,g,tituloCap,tiempo(t0,True),tiempo(t1,True),n,ns,tam,j2+1-j1])
            clk+=n
    if hitos:
        # Permite regresar a una observación concreta sin cortar el sonido o la imagen.
        lineas=[]
        partes=parts[:5]
        inicios={};reloj=0
        for (q,ruta) in tomas:
            assert not q['inicio']and q['id']not in inicios
            inicios[q['id']]=reloj/fps
            reloj+=q['nframes']
        for k,j,et in hitos:
            ini=inicios[k]+(reg[k]['inicio'][j] if j else .0)
            assert not lineas or ini>lineas[-1][0],(k,j)
            lineas.append((ini,k,j,et))
        assert lineas[0][0]==0.
        for n,(ini,k,j,et) in enumerate(lineas):
            fin=lineas[n+1][0] if n+1<len(lineas) else clk/fps
            partes+=['[CHAPTER]','TIMEBASE=1/1000',f'START={round(ini*1000)}',f'END={round(fin*1000)}',f'title={n+1:02} · {ffesc(et)}']
        parts=partes
        (d/'marcas.json').write_text(json.dumps(lineas,indent=1,ensure_ascii=False),'utf8')
    assert voz.stat().st_size==round(clk*R/fps)*2
    c.write_text('\n'.join(orden)+'\n','utf8');mf.write_text('\n'.join(parts)+'\n','utf8')
    with (d/'capitulos.csv').open('w',newline='',encoding='utf-8-sig') as f:
        w=csv.writer(f);w.writerow(['N','ID','Sistema','Capítulo','Inicio','Fin','Cuadros','Muestras de audio','Bytes de video','Frases']);w.writerows(tabla)
    dest=d/'mezcla.mp4'
    cmd=['ffmpeg','-v','error','-nostdin','-y','-f','concat','-safe','0','-i',str(c),'-f','s16le','-ar',str(R),'-ac','1','-i',str(voz),'-f','ffmetadata','-i',str(mf),'-map','0:v:0','-map','1:a:0','-map_metadata','2','-map_chapters','2','-metadata:s:a:0','language=spa','-c:v','copy','-c:a','aac','-ar','44100','-b:a','112k','-af','volume=-0.8dB','-movflags','+faststart','-video_track_timescale','24000',str(dest)]
    subprocess.run(cmd,check=True)
    q=probe(dest,True)
    v=next(s for s in q['streams'] if s['codec_type']=='video')
    a=next(s for s in q['streams'] if s['codec_type']=='audio')
    assert len(q['chapters'])==len(hitos or tomas) and int(v['nb_frames'])==clk
    assert max(abs(float(s['duration'])-clk/fps) for s in (v,a))<.03 and abs(float(a['start_time']))<.002,(v,a,clk)
    assert v['avg_frame_rate']==f'{fps}/1',(v,a)
    for m,y in enumerate(q['chapters']):
        if hitos:
            assert abs(float(y['start_time'])-lineas[m][0])<.002 and lineas[m][3]in y['tags']['title']
        else:assert abs(float(y['end_time'])-sum(t[6] for t in tabla[:m+1])/fps)<.002
    (d/'sondeo.json').write_text(json.dumps(q,indent=1,ensure_ascii=False),'utf8')
    (d/'subtitulos.srt').write_text('\n'.join(sub)+'\n','utf8')
    (d/'indice.md').write_text('\n'.join(notas)+'\n','utf8')
    print(nombre,'duración',tiempo(clk/fps,True),'cuadros',clk,'capítulos',len(hitos or tomas),'frases',idx-1,'bytes',q['format']['size'],flush=True)
    destino=salida/(nombre+'.mp4')
    dest.replace(destino)
    if entera:
        (salida/'Indice del documental.md').write_text('\n'.join(notas)+'\n','utf8')
        (salida/'Evidencia'/'Subtitulos opcionales.srt').write_text('\n'.join(sub)+'\n','utf8')
        (salida/'Evidencia'/'Capitulos.csv').write_bytes((d/'capitulos.csv').read_bytes())
if __name__=='__main__':
    if sys.argv[1]=='avance':
        montar('avance','Anatomy Astra · El viaje del oxígeno',list(leer('avance')),'El viaje del oxigeno',False)
    elif sys.argv[1]=='completa':
        lista={}
        for plan in sys.argv[2:]:
            for q,f in leer(plan):
                lista[q['id']]=(q,f)
        montar('completa','Anatomy Astra · Del alvéolo a la célula',[lista[c['id']] for c in cap],'Anatomy Astra - Documental')

