"""Dos gráficos en formato SVG y una tabla de lectura a partir de los CSV publicados."""
from pathlib import Path
from html import escape
from collections import defaultdict
import argparse, csv, json, xml.etree.ElementTree as ET

def read(folder,name):
    with (folder/(name+'.csv')).open(encoding='utf-8-sig',newline='') as f:
        return list(csv.DictReader(f))

def fmt(v,n=1):
    return f'{float(v):.{n}f}'.replace('.',',').replace('-','−')

DARK='#102C3B'
SUB='#405B66'
HAIR='#D1DFE4'
VEIN='#006965'
EARTH='#B23F10'
FONTS='Segoe UI, DejaVu Sans, Arial, sans-serif'

class Graphic:
    def __init__(self,height,title):
        self.h=height
        self.lines=[f'<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="{height}" viewBox="0 0 1200 {height}" role="img" aria-labelledby="t d">',
                    f'<title id="t">{escape(title)}</title>',
                    '<desc id="d">Secciones a través del centro de la superficie y perfiles axiales de área. El atlas heredado tiene línea verde continua y la malla del estudio s0667 tiene línea naranja discontinua. Comparación geométrica entre fuentes distintas.</desc>',
                    '<rect width="100%" height="100%" fill="#FFFFFF"/>',
                    f'<g font-family="{FONTS}" fill="{DARK}">']
    def line(self,x,y,X,Y,c=HAIR,width=1,dash=False):
        style=' stroke-dasharray="9 5"' if dash else ''
        self.lines.append(f'<path d="M{x:.2f} {y:.2f} L{X:.2f} {Y:.2f}" fill="none" stroke="{c}" stroke-width="{width}"{style}/>')
    def label(self,x,y,s,size=17,color=DARK,weight=400,anchor='start'):
        self.lines.append(f'<text x="{x:.2f}" y="{y:.2f}" font-size="{size}" fill="{color}" font-weight="{weight}" text-anchor="{anchor}">{escape(str(s))}</text>')
    def curve(self,pts,atlas,closed=False):
        assert len(pts)>2 and all(0<x<1200 and 0<y<self.h for x,y in pts)
        coords=' '.join(f'{x:.2f},{y:.2f}' for x,y in pts)
        col=VEIN if atlas else EARTH
        el='polygon' if closed else 'polyline'
        fill=col if closed else 'none'
        style='' if atlas else ' stroke-dasharray="8 4"'
        self.lines.append(f'<{el} points="{coords}" stroke="{col}" fill="{fill}" fill-opacity="0.07" stroke-width="2.7" stroke-linejoin="round" stroke-linecap="round"{style}/>')
    def save(self,path):
        xml='\n'.join(self.lines+['</g>','</svg>'])+'\n'
        ET.fromstring(xml)
        path.write_text(xml,encoding='utf-8')

def chart(folder,kidney):
    labels=['2172','2174'] if kidney else ['2242','2243','2244','2245','2246']
    q=json.loads((folder/'formas.json').read_text(encoding='utf8'))
    precise={e['id_atlas']:e for e in read(folder,'Comparacion')}
    sections=defaultdict(lambda:defaultdict(list))
    profiles=defaultdict(list)
    for row in read(folder,'Cortes'):
        key=(row['id_atlas'],row['origen'])
        sections[key][row['contorno']].append((float(row['x_mm']),float(row['y_mm'])))
    for row in read(folder,'Perfiles'):
        key=(row['id_atlas'],row['origen'])
        profiles[key].append((float(row['altura_mm']),float(row['area_cm2'])))
    row_height=242
    title='Riñones' if kidney else 'Lóbulos pulmonares'
    h=175+len(labels)*row_height+118
    g=Graphic(h,title)
    g.label(36,35,'ANATOMY ASTRA   /   GEOMETRÍA COMPARADA',16,SUB,600)
    g.label(35,85,title,39,DARK,700)
    g.line(738,67,785,67,VEIN,3.4)
    g.label(796,73,'Atlas heredado',18,VEIN,600)
    g.line(968,67,1012,67,EARTH,3.4,True)
    g.label(1024,73,'TC  s0667',18,EARTH,600)
    g.label(36,119,'Cada pieza se centra por separado. La marca vertical en cero indica a qué altura se hizo el corte.',18,SUB)
    g.line(36,141,1164,141,DARK,1.6)
    g.label(36,166,'Volumen de cada malla',17,DARK,600)
    g.label(438,166,'Corte central',17,DARK,600,'middle')
    g.label(629,166,'Área de la sección (cm²) según la altura (mm)',17,DARK,600)
    scale=2.65 if kidney else 1.09
    bar=20 if kidney else 50
    mx=60 if kidney else 160
    my=24 if kidney else 135
    for k,i in enumerate(labels):
        item=q[i]
        row=precise[i]
        y=175+k*row_height
        if k:g.line(36,y,1164,y)
        g.label(36,y+40,item['estructura'],20,DARK,700)
        g.label(36,y+67,f"ID {i}   ·   Etiqueta TC {row['id_tc']}",16,SUB)
        for j,(key,lab,col) in enumerate([('atlas_ml','Atlas',VEIN),('tc_ml','TC',EARTH)]):
            g.label(36,y+109+32*j,lab,17,col,600)
            g.label(113,y+109+32*j,fmt(row[key])+' mL',20,col,600)
        g.label(36,y+187,'Separación media',16,SUB)
        g.label(36,y+216,fmt(row['media_mm'])+' mm',22,DARK,700)
        cx,cy=438.,y+109.
        g.line(cx-106,cy,cx+106,cy)
        g.line(cx,y+10,cx,y+206)
        for source in ('atlas','tc'):
            key=(i,source)
            for outline in sections[key].values():
                pts=[(cx+scale*u,cy-scale*v) for u,v in outline]
                assert all(317<x<555 and y+8<z<y+210 for x,z in pts)
                g.curve(pts,source=='atlas',True)
        g.line(371,y+222,371+scale*bar,y+222,SUB,3.)
        g.label(438,y+227,f'{bar} mm',15,SUB,500)
        left,right,top,bot=631.,1150.,y+28.,y+193.
        def px(t):return (left+right)/2.+t*(right-left)/(2*mx)
        def py(t):return bot-t*(bot-top)/my
        for j in range(4):
            tk=j*my/3.
            g.line(left,py(tk),right,py(tk),HAIR if j else SUB)
            g.label(left-12,py(tk)+5,fmt(tk,0),15,SUB,400,'end')
        for j in range(-2,3):
            tk=j*mx/2.
            g.line(px(tk),top,px(tk),bot,SUB if not j else HAIR,1.4 if not j else 1.)
            g.label(px(tk),bot+25,fmt(tk,0),15,SUB,600 if not j else 400,'middle')
        for source in ('atlas','tc'):
            pts=[(px(z),py(a)) for z,a in profiles[i,source]]
            assert all(left<=x<=right and top<=z<=bot for x,z in pts)
            g.curve(pts,source=='atlas')
    g.line(36,h-113,1164,h-113,DARK,1.4)
    g.label(36,h-81,'En el corte, la izquierda del cuerpo queda a la derecha de la página y la parte anterior queda arriba.',17,SUB)
    g.label(36,h-52,'En el perfil, las alturas negativas quedan por debajo del centro. El área se mide en planos separados 1,5 mm.',17,SUB)
    g.label(36,h-23,'Son cortes geométricos de dos superficies. La forma y el tamaño dependen de la fuente y de sus límites.',17,SUB)
    g.save(folder/('Rinones.svg' if kidney else 'Lobulos.svg'))

def dossier(folder):
    q=json.loads((folder/'formas.json').read_text(encoding='utf8'))
    f={r['id_tc']:r for r in read(folder,'Fidelidad')}
    c={r['id_atlas']:r for r in read(folder,'Comparacion')}
    with (folder/'Lectura.csv').open('w',encoding='utf-8-sig',newline='') as out:
        w=csv.writer(out)
        w.writerow(['ID atlas','Pieza','Etiqueta TC','Estructura TC','Caso','Alcanza borde','Comparación','Observación',
                    'Volumen atlas (mL)','Máscara TC (mL)','Malla TC (mL)','Atlas menos máscara (mL)',
                    'Diferencia sobre máscara (%)','Media entre formas (mm)','P95 entre formas (mm)',
                    'Factor lineal sobre atlas','Media a igual volumen de malla (mm)','P95 a igual volumen de malla (mm)',
                    'Dice malla y máscara de la misma TC','P95 malla TC e isosuperficie propia (mm)',
                    'Componentes por vecindad de 26 en máscara','Caras con cruces en atlas','Aristas con más de 2 caras en atlas'])
        for row in sorted(read(folder,'Revision'),key=lambda r:({'principal':0,'descriptiva':1,'excluida':2}[r['estado']],int(r['id_tc']))):
            i,j=row['id_atlas'],row['id_tc']
            z=q[i]
            g=f[j]
            d=c.get(i,{})
            def n(name,digits=3):return round(float(d[name]),digits) if d else ''
            w.writerow([i,row['estructura'],j,z['estructura'],g['caso'],'Sí' if z['parcial'] else 'No',
                        z['estado'].capitalize(),z['nota'],n('atlas_ml'),z['mascara_ml'],z['tc_ml'],n('dif_ml'),
                        n('dif_pct',2),n('media_mm',2),n('p95_mm',2),n('factor',5),n('media_igual_mm',2),
                        n('p95_igual_mm',2),z['dice_tc'],z['p95_tc_mm'],g['componentes_26'],
                        row['caras_cruzadas_atlas'],row['aristas_multiples_atlas']])

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--salida',type=Path,default=Path(__file__).parent/'calculo')
    path=p.parse_args().salida
    dossier(path)
    chart(path,False)
    chart(path,True)
