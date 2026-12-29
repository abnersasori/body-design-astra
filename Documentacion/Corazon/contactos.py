"""Crea hojas de contactos navegables con fotos reales de las tomas y el reloj de voz."""
from pathlib import Path as P
import argparse,sys,os,math,csv,unicodedata,hashlib,json
from fotogramas import sal,mini,frases,ts,x
if (x.w/'pdflib').is_dir():sys.path.insert(0,str(x.w/'pdflib'))
from reportlab import rl_config
rl_config.useA85=0
from reportlab.pdfgen import canvas
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.colors import HexColor as color
from PIL import Image
import numpy as np
from pypdf import PdfReader
FONDO='#07111B';PANEL='#0C1C2A';BLANCO='#F4F9FC';MINT='#76DED1';TINTE='#ACBDC8';PULSO='#F3B778';LINEA='#274255'
W=1628;IZQ=34;INT=12
fonts=P(os.environ.get('WINDIR','C:/Windows'))/'Fonts'
for nombre,archivo in [('regular','segoeui'),('bold','segoeuib'),('cifra','consola')]:
    pdfmetrics.registerFont(TTFont(nombre,str(fonts/(archivo+'.ttf'))))
def filas(i):
    return [k for k,t in enumerate(frases) if t['plano']==1000+i]
def tiempo(j):
    f=frases[j]
    return int((f['inicio']+f['fin'])*x.fps/2)/x.fps
def anclas(ids):
    # Reserva una imagen por intervalo y conserva el avance. En cada tramo
    # prima el cambio del campo anatómico. Las frases completas siguen detrás.
    i=frases[ids[0]]['plano']-1000
    if i==0:return [ids[k]for k in (2,5,7,9,11,13)]
    campos=[]
    for k in ids:
        with Image.open(mini(k))as foto:
            campos.append(np.asarray(foto.resize((48,27)),dtype=np.float32)[3:23,8:40,:])
    elegidos=[0]
    for n in range(1,5):
        ref=elegidos[-1]
        opciones=range(1+(len(ids)-2)*(n-1)//4,1+(len(ids)-2)*n//4)
        dist=lambda k:np.mean(np.abs(campos[k]-campos[ref]))-0.9*abs(k-n*(len(ids)-1)/5)
        elegidos.append(max(opciones,key=dist))
    elegidos.append(len(ids)-1)
    assert len(set(elegidos))==6 and elegidos==sorted(elegidos)
    return [ids[k]for k in elegidos]
def qtexto(s):
    return ' '.join(unicodedata.normalize('NFC',s).split())
def lecturas(n):
    """Usa los mismos pies que F4, con reloj y firma del plano vigentes."""
    ruta=x.app/'Coordinacion/CardioGrafo/lecturas.json'
    if not ruta.is_file():return {},{}
    pies=x.leer(ruta)
    assert pies['version']==1
    fichas=x.leer(x.fuente/'cardiologia.json')['nodos']
    por_id={z['id']:z for z in fichas if z['orden']<n}
    guia={};enlaces={}
    for t in pies['lecturas']:
        uid=t['id']
        if uid not in por_id:continue
        z=por_id[uid];i=z['orden'];ids=filas(i)
        clave=[[uid,j,qtexto(frases[k]['titulo']),frases[k]['texto']]for j,k in enumerate(ids)]
        h=hashlib.sha256(json.dumps(clave,ensure_ascii=False,separators=(',',':')).encode('utf8')).hexdigest()
        if t['firma']!=h:continue
        k=ids[t['local']]
        assert frases[k]['pista']==uid and i not in guia
        guia[i]=(k,t['pie'])
        enlaces[i]=[por_id[a]['orden'] for a in z['relaciones'] if a in por_id and a!=uid][:2]
    return guia,enlaces
def extraer(i,j,huella):
    """Verifica el fotograma por su PTS en la toma, incluso con B-frames."""
    import av
    import fractions
    from PIL import Image
    p=sal/'Ampliaciones'
    p.mkdir(exist_ok=True)
    k=round(tiempo(j)*x.fps)-ts[i]['inicio']
    assert 0<=k<ts[i]['frames']
    ruta=p/f'{i+1:03}-{j+1:04}-{huella[:14]}.jpg'
    registro=ruta.with_suffix('.json')
    if registro.is_file()and ruta.is_file():
        previo=x.leer(registro)
        if previo==dict(toma=huella,cuadro=k,imagen=x.sha(ruta)):return ruta
    with av.open(str(x.archivo(i)))as v:
        s=v.streams.video[0];s.codec_context.thread_count=1
        objetivo=fractions.Fraction(k,x.fps)/s.time_base
        v.seek(int(objetivo),stream=s,backward=True,any_frame=False)
        frame=next(z for z in v.decode(s)if z.pts>=objetivo)
        assert frame.pts==objetivo and (frame.width,frame.height)==(1920,1080)
        # Se comprueba que la imagen grande coincide con la ya revisada.
        x0=frame.reformat(width=768,height=432,format='rgb24',interpolation='AREA').to_image()
        with Image.open(mini(j))as otra:
            dif=np.abs(np.asarray(x0,dtype=np.float32)-np.asarray(otra,dtype=np.float32))
            assert dif.mean()<4,(i,j,float(dif.mean()))
        frame.to_image().save(ruta,quality=94,subsampling=0)
    x.poner(registro,dict(toma=huella,cuadro=k,imagen=x.sha(ruta)))
    return ruta
class Hojas:
    def __init__(self,n):
        self.n=n
        self.preguntas={q['id']:q['pregunta'] for q in x.leer(x.fuente/'cardiologia.json')['nodos']}
        self.titulo='Del alvéolo a la aurícula izquierda' if n==4 else 'Del pulmón a la célula y al infarto'
        self.nombre='01 · Corazón en imágenes' if n==4 else 'Corazón · Hojas de contactos'
        self.paginas=[]
        self.pies,self.relaciones=lecturas(n)
        self.raiz=sal/('Entrada' if n==4 else 'Completa' if n==len(ts) else 'Prueba'+str(n))
        self.raiz.mkdir(exist_ok=True,parents=True)
        self.doc=self.raiz/(self.nombre+'.pdf')
        self.orden=[('g',i//8,list(range(i,min(i+8,n))))for i in range(0,n,8)]
        self.destinos={}
        self.indices={};self.grandes={}
        self.enlaces=0
        for i in range(n):
            q=ts[i]
            arch=(sal/x.foco(i)).with_suffix('.json')
            meta=x.leer(arch)
            items=filas(i)
            assert q['frames']==meta['cuadros'] and len(items)==meta['fotos'] and meta['sha256']==x.sha(x.archivo(i))
            assert all(mini(k).is_file()for k in items)
            partes=math.ceil(len(items)/16)
            for u in range(partes):
                trozo=items[u*len(items)//partes:(u+1)*len(items)//partes]
                assert len(trozo)<=16
                for j in trozo:self.destinos[j]=len(self.orden)
                self.orden.append(('p',i,trozo))
        for i,(k,_) in sorted(self.pies.items()):
            meta=x.leer((sal/x.foco(i)).with_suffix('.json'))
            self.grandes[i]=extraer(i,k,meta['sha256'])
            self.indices[i]=len(self.orden)
            self.orden.append(('a',i,[k]))
        self.contenido={k:[0,0]for k in range(len(self.orden))}
    def rect(self,x,y,w,h,c):
        self.c.setFillColor(color(c));self.c.rect(x,self.h-y-h,w,h,stroke=0,fill=1)
    def txt(self,x,y,s,f=15,c=BLANCO,t='regular',maximo=None,derecha=False):
        tam=pdfmetrics.stringWidth(s,t,f)
        if maximo:assert tam<=maximo+.2,(s,tam,maximo)
        assert (x-tam if derecha else x)>=-1 and (x if derecha else x+tam)<=W+1 and y<self.h+1,(s,x,y)
        self.c.setFillColor(color(c));self.c.setFont(t,f)
        (self.c.drawRightString if derecha else self.c.drawString)(x,self.h-y,s)
    def link(self,x,y,w,h,pagina):
        assert 0<=pagina<len(self.orden)
        self.c.linkRect('',f'p{pagina}',(x,self.h-y-h,x+w,self.h-y),relative=0,thickness=0)
        self.enlaces+=1
    def lineas(self,s,w,f):
        elegido=[]
        for palabra in s.split():
            if not elegido or pdfmetrics.stringWidth(elegido[-1]+' '+palabra,'regular',f)>w:elegido.append(palabra)
            else:elegido[-1]+=' '+palabra
        return elegido
    def cabecera(self,num,h,titulo,sub,seccion):
        self.h=h
        self.c.setPageSize((W,h))
        self.c.bookmarkPage(f'p{num}')
        self.c.addOutlineEntry(seccion+'   '+titulo,f'p{num}',level=0,closed=False)
        self.rect(0,0,W,h,FONDO)
        self.rect(IZQ,27,4,52,MINT)
        self.txt(IZQ+18,39,'ANATOMY ASTRA     /     CORAZÓN     /     '+seccion,14,MINT,'bold')
        tam_t=min(32.,32.*964/max(1,pdfmetrics.stringWidth(titulo,'bold',32)))
        self.txt(IZQ+18,77,titulo,tam_t,BLANCO,'bold',970)
        self.txt(IZQ+18,106,sub,16,TINTE,'regular',1160)
        pos=W-IZQ
        for label,pagina,ancho in [('Siguiente',num+1,108),('Índice',self.orden[num][1]//8 if self.orden[num][0]!='g'else 0,88),('Anterior',num-1,106)]:
            pos-=ancho
            if 0<=pagina<len(self.orden)and pagina!=num:
                self.rect(pos,30,ancho,35,PANEL)
                self.txt(pos+18,53,label,15,MINT,'bold')
                self.link(pos,30,ancho,35,pagina)
            pos-=9
        self.txt(W-IZQ,104,f'{num+1:02}  /  {len(self.orden):02}',15,TINTE,'cifra',derecha=True)
        self.rect(IZQ,121,W-2*IZQ,1,LINEA)
    def foto(self,j,x0,y0,w):
        self.c.drawImage(str(mini(j)),x0,self.h-y0-w*9/16,w,w*9/16,mask=None)
    def resumen(self,i,ids):
        a=anclas(ids)
        if i in self.pies:
            j=self.pies[i][0]
            if j not in a:
                q=min(range(1,len(a)-1),key=lambda p:abs(a[p]-j))
                a[q]=j
                a.sort()
        return a
    def general(self,num,lote,temas):
        h=159+212*len(temas)
        self.cabecera(num,h,self.titulo,'Elegí una imagen para leer la escena. El marco dorado abre ese instante a pantalla completa y el reloj lo ubica en la película.',f'VISTA GENERAL    {temas[0]+1:03} - {temas[-1]+1:03}')
        ancho=(W-2*IZQ-5*INT)/6
        for r,i in enumerate(temas):
            ids=filas(i);q=ts[i];y=134+212*r
            self.txt(IZQ,y+17,f'{i+1:03}',16,MINT,'cifra')
            self.txt(IZQ+46,y+17,q['titulo'],18,BLANCO,'bold',871)
            self.txt(W-IZQ,y+17,q['comando'],15,TINTE,'cifra',derecha=True)
            for u,j in enumerate(self.resumen(i,ids)):
                a=IZQ+(ancho+INT)*u
                foco=self.pies.get(i,(-1,''))[0]==j
                if foco:self.rect(a-2,y+25,ancho+4,ancho*9/16+4,PULSO)
                self.foto(j,a,y+27,ancho)
                self.txt(a+1,y+188,x.formato(tiempo(j)),15,PULSO,'cifra')
                self.txt(a+ancho,y+188,('Lectura 'if foco else 'Frase ')+str(j+1),14,PULSO if foco else TINTE,'bold' if foco else 'regular',derecha=True)
                self.link(a,y+27,ancho,169,self.indices[i]if foco else self.destinos[j])
            self.rect(IZQ,y+202,W-2*IZQ,1,LINEA)
        self.contenido[num]=[6*len(temas),0]
    def pista(self,i,num):
        k,nota=self.pies[i]
        self.rect(IZQ,134,W-2*IZQ,96,PANEL)
        self.rect(IZQ,134,4,96,PULSO)
        self.txt(IZQ+22,160,'FRASE  '+str(k+1),15,PULSO,'bold')
        self.txt(IZQ+20,194,x.formato(tiempo(k)),25,BLANCO,'cifra')
        self.txt(IZQ+22,216,'Ampliar imagen  ›',15,MINT,'bold')
        self.link(IZQ,134,202,96,self.indices[i])
        self.rect(IZQ+199,146,1,72,LINEA)
        f=19.5
        lineas=self.lineas(nota,W-2*IZQ-254,f)
        assert len(lineas)<=3,(i,nota)
        for u,s in enumerate(lineas):
            self.txt(IZQ+225,182+(u-(len(lineas)-1)/2)*25+6,s,f,BLANCO,'regular',W-2*IZQ-247)
    def conexiones(self,i,ampliar=False):
        # El salto llega a la página que contiene la imagen, también en
        # escenas divididas entre varias páginas.
        if not self.relaciones.get(i):return
        self.rect(IZQ,self.h-65,W-2*IZQ,1,LINEA)
        self.txt(IZQ,self.h-27,'PARA RELACIONAR',15,TINTE,'bold')
        for u,otro in enumerate(self.relaciones[i]):
            j=self.pies.get(otro,(filas(otro)[0],''))[0]
            a=IZQ+179+u*693
            self.rect(a,self.h-52,680,40,PANEL)
            self.txt(a+16,self.h-26,f'{otro+1:03}',17,MINT,'cifra')
            self.txt(a+70,self.h-26,ts[otro]['titulo'],17,BLANCO,'bold',550)
            self.txt(a+652,self.h-25,'›',24,MINT,'bold')
            self.link(a,self.h-52,680,40,self.indices.get(otro,self.destinos[j])if ampliar else self.destinos[j])
    def ampliacion(self,num,i):
        k,nota=self.pies[i]
        ancho=W-2*IZQ;hh=ancho*9/16
        n=self.destinos[k]+1
        self.cabecera(num,round(324+hh),self.preguntas[ts[i]['id']],
            f"En Unreal escribí   {ts[i]['comando']}     /     Elegí la imagen para ver las frases de la escena en la página {n}.",
            f"LECTURA    {i+1:03}     /     FRASE    {k+1}     /     "+x.formato(tiempo(k)))
        self.c.drawImage(str(self.grandes[i]),IZQ,self.h-129-hh,ancho,hh,mask=None)
        self.link(IZQ,129,ancho,hh,n-1)
        self.rect(IZQ,hh+142,5,92,PULSO)
        self.txt(IZQ+23,hh+173,'DÓNDE MIRAR',16,PULSO,'bold')
        self.txt(IZQ+23,hh+207,'Ver la escena  ›',17,MINT,'bold')
        self.link(IZQ,hh+142,196,92,n-1)
        lineas=self.lineas(nota,ancho-216,21)
        assert len(lineas)<=3,(i,lineas)
        for u,s in enumerate(lineas):
            self.txt(IZQ+206,hh+194+(u-(len(lineas)-1)/2)*28,s,21,BLANCO,'regular',ancho-216)
        self.conexiones(i,True)
        self.contenido[num]=[1,0]
    def detalle(self,num,i,items):
        filas0=math.ceil(len(items)/4)
        extra=112 if i in self.pies else 0
        h=159+316*filas0+extra+(58 if self.relaciones.get(i)else 0)
        q=ts[i]
        self.cabecera(num,h,q['titulo'],f"En Unreal escribí   {q['comando']}     /     Frases {items[0]+1} a {items[-1]+1}     /     El marco dorado amplía el detalle. Las otras imágenes vuelven al índice.",f"ESCENA    {i+1:03}")
        ancho=(W-2*IZQ-3*INT)/4
        if extra:self.pista(i,num)
        self.conexiones(i)
        for z,j in enumerate(items):
            a=IZQ+z%4*(ancho+INT);y=140+z//4*316+extra
            foco=self.pies.get(i,(-1,''))[0]==j
            if foco:self.rect(a-3,y-3,ancho+6,308,PULSO)
            self.rect(a,y,ancho,302,PANEL)
            self.foto(j,a,y,ancho)
            self.link(a,y,ancho,215,self.indices[i] if foco else i//8)
            self.txt(a+11,y+235,x.formato(tiempo(j)),15,PULSO,'cifra')
            self.txt(a+ancho-12,y+235,'Frase '+str(j+1),14,PULSO if foco else MINT,'bold',derecha=True)
            frase=frases[j]['texto']
            for f in (15.,14.6,14.,13.4):
                lineas=self.lineas(frase,ancho-22,f)
                if len(lineas)<=3:break
            assert len(lineas)<=3,frase
            for u,s in enumerate(lineas):self.txt(a+11,y+256+18*u,s,f,BLANCO,'regular',ancho-22)
        self.contenido[num]=[len(items),len(items)]
    def crear(self):
        temp=self.doc.with_suffix('.parcial.pdf')
        self.c=canvas.Canvas(str(temp),pagesize=(W,1300),pageCompression=1,lang='es')
        self.c.setCreator('Anatomy Astra');self.c.setTitle(self.titulo);self.c.setAuthor('Anatomy Astra')
        for num,(tipo,i,datos)in enumerate(self.orden):
            if tipo=='g':self.general(num,i,datos)
            elif tipo=='a':self.ampliacion(num,i)
            else:self.detalle(num,i,datos)
            self.c.showPage()
        self.c.save()
        self.verificar(temp)
        temp.replace(self.doc)
        with (self.raiz/'Reloj de frases.csv').open('w',encoding='utf-8-sig',newline='')as f:
            a=csv.writer(f)
            a.writerow(['Frase','Escena','Título','Comando','Aparece (s)','Termina (s)','Fotograma a 24 fps desde cero','Reloj','Página','Texto','Lectura de imagen','Página ampliada'])
            for j,pag in self.destinos.items():
                g=frases[j];i=g['plano']-1000
                k,nota=self.pies.get(i,(-1,''))
                a.writerow([j+1,i+1,g['titulo'],ts[i]['comando'],round(g['inicio'],5),round(g['fin'],5),round(tiempo(j)*24),x.formato(tiempo(j)),pag+1,g['texto'],nota if j==k else '',self.indices[i]+1 if j==k else ''])
    def verificar(self,path):
        with path.open('rb')as archivo:
            pdf=PdfReader(archivo);pags=pdf.pages
            assert len(pags)==len(self.orden)and pdf.metadata.title==self.titulo
            pag={p.indirect_reference.idnum:j for j,p in enumerate(pags)}
            cont=0
            for num,h in enumerate(pags):
                t=qtexto(h.extract_text());tipo,i,items=self.orden[num]
                assert '\uFFFD'not in t and '\x00'not in t
                assert len(h['/Resources']['/XObject'])==self.contenido[num][0]
                destino=[]
                for link in h.get('/Annots',[]):
                    l=link.get_object();assert l['/Subtype']=='/Link'and'/Dest'in l
                    a,b,c,d=map(float,l['/Rect'])
                    assert 0<=a<c<=W and 0<=b<d<=float(h.mediabox.height)
                    destino.append(pag[l['/Dest'][0].idnum]);cont+=1
                if tipo=='a':
                    k,nota=self.pies[i]
                    assert qtexto(nota)in t and self.destinos[k]in destino and x.formato(tiempo(k))in t
                    for otro in self.relaciones.get(i,[]):
                        assert self.indices.get(otro,self.destinos[filas(otro)[0]])in destino
                    recurso=next(iter(h['/Resources']['/XObject'].values())).get_object()
                    assert (recurso['/Width'],recurso['/Height'])==(1920,1080)
                elif tipo=='p':
                    assert i//8 in destino
                    if i in self.pies:
                        k,nota=self.pies[i]
                        assert qtexto(nota) in t and self.indices[i] in destino,(num,i)
                    for otro in self.relaciones.get(i,[]):
                        k=self.pies.get(otro,(filas(otro)[0],''))[0]
                        assert self.destinos[k]in destino,(num,i,otro)
                    for j in items:
                        assert qtexto(frases[j]['texto'])in t and x.formato(tiempo(j))in t,(num,j)
                else:
                    for k in items:
                        assert self.destinos[filas(k)[0]]in destino
                        if k in self.pies:assert self.indices[k]in destino
            assert cont==self.enlaces and len(self.destinos)==sum(z[1]for z in self.contenido.values())
            print(len(pags),'páginas,',cont,'enlaces,',len(self.destinos),'frases cotejadas.')
if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--entrada',action='store_true',help='Solo las cuatro escenas iniciales')
    h=Hojas(4 if cli.parse_args().entrada else 112)
    h.crear()
    print(h.doc)

