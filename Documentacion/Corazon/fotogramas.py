"""Inspección de las tomas ya cerradas. Sólo decodifica, no modifica la película."""
import sys,csv
import av
import numpy as np
from PIL import Image, ImageDraw, ImageFont
import proyectar as x
sal=x.salida/'Inspeccion'
ts=x.inventario()
frases=x.leer(x.fuente/'libro_corazon.json')['marcas']
def mini(i):
    return sal/'Frases'/f'{i+1:04}.jpg'
def medir(orden,archivo,t,lista):
    sal.mkdir(exist_ok=True,parents=True)
    puntos={}
    for indice,f in lista:
        k=max(0,min(t['frames']-1,int((f['inicio']+f['fin'])*x.fps/2)-t['inicio']))
        assert k not in puntos
        puntos[k]=(indice,f)
    nom=sal/x.foco(orden)
    capturas=[];cambios=[];claros=[];picos=[];vacios=[];anterior=None
    huella=x.sha(archivo)
    cache=nom.with_suffix('.json')
    if cache.exists() and nom.with_suffix('.jpg').exists():
        m=x.leer(cache)
        if m['sha256']==huella and m['fotos']==len(puntos) and all(mini(i).is_file() for i,_ in lista):return m
    (sal/'Frases').mkdir(exist_ok=True)
    n=0
    with av.open(str(archivo))as v:
        s=v.streams.video[0]
        cctx=s.cctx if hasattr(s,'cctx') else s.codec_context
        cctx.thread_count=2
        cctx.thread_type='FRAME'
        assert cctx.width==1920 and cctx.height==1080
        for imagen in v.decode(s):
            assert abs(imagen.pts*imagen.time_base-n/x.fps)<.001
            assert imagen.format.name in ('yuv420p','yuvj420p')
            q=imagen.planes[0]
            y=np.frombuffer(q,dtype=np.uint8,count=q.line_size*1080).reshape(1080,q.line_size)[94:900:8,152:1768:8]
            actual=y.astype(np.int16)
            # Excluir barra superior, subtítulo y borde. Un atlas estático se revisa por separado.
            pico=int(y.max())
            claro=int(np.count_nonzero(y>48))
            if claro<5 or pico<64:vacios.append(n)
            picos.append(pico);claros.append(claro)
            if anterior is not None:cambios.append(round(float(np.abs(actual-anterior).mean()),4))
            anterior=actual
            if n in puntos:
                i,f=puntos[n]
                seg=(t['inicio']+n)/x.fps
                assert f['inicio']-.022<=seg<f['fin']+.022
                foto=imagen.reformat(width=768,height=432,format='rgb24',interpolation='AREA').to_image()
                if orden<len(ts):
                    foto.save(mini(i),quality=90,subsampling=0)
                capturas.append((i,x.formato(seg),foto.resize((384,216),Image.Resampling.LANCZOS)))
            n+=1
    assert n==t['frames'] and len(capturas)==len(puntos)
    congelado=[];a=0
    for k,m in enumerate(cambios+[999]):
        if m>.08:
            if k-a>=8*x.fps:congelado.append([a,k])
            a=k+1
    m=dict(orden=orden,sha256=huella,cuadros=n,fotos=len(capturas),pico_minimo=min(picos),centro_minimo=min(claros),
       centro_vacio=len(vacios),primeros_vacios=vacios[:5],estaticos=congelado,
       salto=max(cambios),posicion_salto=cambios.index(max(cambios))+1,cambio_mediano=round(float(np.median(cambios)),4))
    # Separar las anotaciones de comprobación del área de imagen del máster.
    lienzo=Image.new('RGB',(384*4,236*((len(capturas)+3)//4)),(7,16,23))
    dib=ImageDraw.Draw(lienzo)
    font=ImageFont.truetype('segoeui.ttf',14)
    for j,(i,tim,img) in enumerate(capturas):
        c=384*(j%4);r=236*(j//4)
        lienzo.paste(img,(c,r))
        dib.text((c+6,r+217),f'{orden+1}  ·  {tim}  ·  frase {i+1}',font=font,fill=(170,216,214))
    lienzo.save(nom.with_suffix('.jpg'),quality=90)
    x.poner(cache,m)
    return m
def revisar(i):
    q=ts[i]
    m=medir(i,x.archivo(i),q,[(j,g)for j,g in enumerate(frases)if g['plano']==1000+i])
    print(i,m['cuadros'],m['fotos'],'vacíos',m['centro_vacio'],'planos fijos',m['estaticos'][:5],flush=True)
    return m
def consolidar():
    visitas=[]
    for i in range(112):
        cache=(sal/x.foco(i)).with_suffix('.json')
        if not cache.is_file():continue
        v=x.leer(cache)
        if not x.archivo(i).is_file() or v['sha256']!=x.sha(x.archivo(i)):continue
        visitas.append(v)
    print('Revisión',len(visitas),'escenas,',sum(v['cuadros'] for v in visitas),'fotogramas,',sum(v['fotos']for v in visitas),'frases.')
    print('Revisar el centro',[(v['orden'],v['centro_vacio']) for v in visitas if v['centro_vacio']])
    print('Escenas con zonas fijas',len([v for v in visitas if v['estaticos']]))
    if len(visitas)==112:
        assert sum(v['cuadros']for v in visitas)==ts[-1]['fin'] and sum(v['fotos']for v in visitas)==len(frases)
        with (sal/'Control de fotogramas.csv').open('w',encoding='utf-8-sig',newline='') as f:
            j=csv.DictWriter(f,fieldnames=visitas[0].keys());j.writeheader();j.writerows(visitas)
if __name__=='__main__':
    if sys.argv[1]=='resumen':consolidar()
    else:
        for i in range(int(sys.argv[1]),int(sys.argv[-1])+1):revisar(i)
        consolidar()
