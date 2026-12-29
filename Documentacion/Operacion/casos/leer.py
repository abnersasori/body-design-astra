"""Del eje vertical de una figura TTFM a una curva de estudio.
Se digitaliza una publicación CC BY 4.0. No se necesita historia clínica.
El origen y las calibraciones están en mililitros por minuto. El eje
horizontal solo conserva el orden, sin inferir duración ni sincronía.
"""
from pathlib import Path
import sys,json,csv,math,hashlib,itertools,statistics as st,io
s=Path(__file__).resolve().parent
w=s.parents[1]
medios=(w/'Puente24/activos/operacion' if s.parent.name=='Micro26' else s.parents[2]/'Content/Datos/Astra/operacion')
if not (medios/'gong_01.png').is_file(): medios=s.parents[2]/'Content/Datos/Astra/origenes/operacion'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def j(d):return json.dumps(d,ensure_ascii=False,indent=1,allow_nan=False).encode('utf8')+b'\n'
origen="https://doi.org/10.3389/fcvm.2026.1766112"
publicacion="Gong, Zhang y Wang · 2026 · figura 1 · CC BY 4.0"
ejes=[(121,478.5,-15,'Mamaria · antes'),(1070,478.5,49,'Mamaria · después'),
      (121,954.,107,'Safena · antes'),(1070,954.,72,'Safena · después')]
# Rectángulos elegidos por los límites dibujados. Misma calibración en las cuatro gráficas.
def extraer(im,umbral,x,y0,paso):
    import numpy as np
    ys=np.arange(int(y0)-315,int(y0)+41)
    rojo,verde,azul=im[ys,x:x+757,:].astype(np.float64).transpose(2,0,1)
    peso=np.maximum(0.,azul-np.maximum(rojo,verde)-umbral)
    total=peso.sum(0)
    validas=total>0
    centro=np.divide((ys[:,None]*peso).sum(0),total,out=np.zeros(len(total)),where=validas)
    columnas=np.nonzero(validas)[0]
    assert len(columnas)>=.90*len(validas)
    y=np.interp(np.arange(len(total)),columnas,centro[columnas])
    caudal=(y0-y)*100./paso
    faltan=[[int(g[0]),int(g[-1])]for estado,partes in itertools.groupby(range(len(total)),lambda i:not validas[i])
        if estado and (g:=list(partes))]
    assert max([b-a+1 for a,b in faltan]or[0])<=21
    return caudal.tolist(),faltan
def convertir():
    import numpy as np
    from PIL import Image
    f=medios/'gong_01.png'
    assert sha(f)=='1b9d9b5a9415568c8aed8a668b276cd509676b18d5fd2f132873ebf284b0dcd1'
    with Image.open(f)as im:imagen=np.asarray(im.convert('RGB'))
    assert imagen.shape==(1051,1905,3)
    curvas=[]
    csvbuf=io.StringIO()
    campos=csv.writer(csvbuf,lineterminator='\n')
    campos.writerow(['serie','paso','x_px','y_cero_px','posicion_relativa','mL_min_aprox','azul_visible','media_publicada_mL_min'])
    for num,(x,y0,valor,titulo)in enumerate(ejes):
        q,relleno=extraer(imagen,8.,x,y0,46.4)
        # Verificar los ejes antes de leer cualquier valor publicado
        tops=[]
        for lvl in range(-1,8):
            y=round(y0-46.4*lvl)
            borde=imagen[y-6:y+7,x-11:x-4,:].astype(float).mean((1,2))
            peso=np.maximum(0,194.-borde)
            assert peso.sum()>0
            tops.append(float((np.arange(y-6,y+7)*peso).sum()/peso.sum()))
        a,b=np.polyfit(np.arange(-1,8),tops,1)
        assert abs(b-y0)<1.5 and abs(-a-46.4)<.3,(a,b,tops)
        medios_q=[st.fmean(extraer(imagen,k,x,y0,46.4)[0])for k in (4,8,15)]
        mu=st.fmean(q)
        assert abs(mu-valor)<5. and all((v>0)==(valor>0)for v in medios_q)
        row={'titulo':titulo,'x0':x,'x1':x+len(q)-1,'y_cero':y0,'vertical_px_por_100':46.4,'leido_mL_min':valor,
          'media_grafica':round(mu,2),'delta':round(mu-valor,2),'umbrales_4_8_15':[round(v,2)for v in medios_q],
          'columnas_sin_azul':relleno,'marcas_px':[round(v,2)for v in tops],'muestras':[round(v,1)for v in q]}
        curvas.append(row)
        for i,val in enumerate(row['muestras']):
            campos.writerow([num,titulo,x+i,y0,round(i/(len(q)-1),6),val,int(not any(a<=i<=b for a,b in relleno)),valor])
        print(titulo,valor,row['umbrales_4_8_15'],sum(1+b-a for a,b in relleno),'columnas interpoladas')
    return {'version':1,'origen':origen,'fuente':publicacion,'huella':sha(f),'licencia':'https://creativecommons.org/licenses/by/4.0/',
        'metodo':'Centro de la tinta azul por columna. Entre columnas sin trazo válido se interpola. En los extremos se mantiene la muestra más próxima.',
        'unidad':'mL/min','eje_x':'orden de lectura, sin tiempo asignado','series':curvas},csvbuf.getvalue().encode('utf8')
if __name__=='__main__':
    d,c=convertir()
    for f,contenido in ((medios/'ttfm_lectura.json',j(d)),(s/'columnas.csv',c)):
        if '--generar'in sys.argv and not f.exists():f.write_bytes(contenido)
        assert f.read_bytes()==contenido,f.name
