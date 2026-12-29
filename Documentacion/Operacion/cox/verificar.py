"""Control CPU de encuadre y del binario. Los bocetos son proyecciones, no capturas de UE."""
from generar import AQUI, np, math, struct, json, hashlib, argparse, normal

def leer():
    m=memoryview((AQUI/'../../../Content/Datos/Astra/origenes/canal_cox.bin').read_bytes())
    info=json.loads((AQUI/'control.json').read_text('utf-8'))
    assert hashlib.sha256(m).hexdigest()==info['sha256_bin']
    firma,n,p=struct.unpack_from('<8sII',m,0)
    assert (firma,n,p)==(b'ASTCOX01',8,8)
    a=np.frombuffer(m,offset=16,dtype='<f4',count=n*3).reshape(-1,3)
    assert np.allclose(a,np.array(list(info['anclas_A'].values())))
    k=16+n*12
    t={}
    for id,ms in info['piezas'].items():
        v,f=struct.unpack_from('<II',m,k)
        assert v==ms['vertices'] and f==ms['caras']
        k+=8
        matriz=np.frombuffer(m,offset=k,count=v,dtype=[('pos','<f4',(3,)),('n','i1',(3,)),('col','u1',(3,))])
        k+=v*18
        caras=np.frombuffer(m,offset=k,count=f*3,dtype='<u4').reshape(-1,3)
        assert caras.min()>=0 and caras.max()<v
        k+=f*12
        n=matriz['n'].astype('f4')/127
        assert np.max(abs(np.linalg.norm(n,axis=1)-1.))<.01
        t[id]=(matriz['pos'],normal(n),matriz['col'],caras)
    assert k==len(m)
    return t,a,info

def proyeccion(x,cam,panel=837.45/1600,v=742/900):
    centro,h,yaw,pitch=cam
    g,e=np.radians([yaw,-pitch])
    u,z=np.array([-np.sin(g),np.cos(g),0]),np.array([-np.cos(g)*np.sin(e),-np.sin(g)*np.sin(e),np.cos(e)])
    d=np.cross(u,z)
    w=16/9
    f=.5*w/np.tan(np.radians(21))
    x0,y0 = (14,64) if panel<.535 else (18,78)
    dx=(x0/1600+panel*.5-.5)*w/f
    dy=(.5-y0/900-v*.5)/f
    dist=f*h/v
    q=x-np.asarray(centro)
    prof=q@d
    escala=dist/(dist+prof)
    return np.column_stack(((q@u-dx*prof)*escala*v/(h*panel*w)+.5, .5-(q@z-dy*prof)*escala/h, prof))

def dibujo(modelos,nombres,cam,w=528,panel=837.45/1600,v=742/900,corte=100.,revela=1.):
    from PIL import Image,ImageDraw
    h=round(w*v/(panel*16/9))
    img=Image.new('RGB',(w,h),(9,19,31))
    pincel=ImageDraw.Draw(img)
    lotes=[]
    for ide in nombres:
        pos,n,col,tri=modelos[ide]
        p=proyeccion(pos,cam,panel,v)
        if ide=='dimero':
            tri=tri[np.min(pos[tri,1],axis=1)<=corte]
        if ide=='pared_h' and revela<1.:
            tri=tri[np.min(pos[tri,0],axis=1)<=(-14.+28*revela)]
        p[:,:2]*=(w,h)
        q=p[tri]
        a,b,c1=q[:,0,:2],q[:,1,:2],q[:,2,:2]
        uu,vv=b-a,c1-a
        visible=(uu[:,0]*vv[:,1]-uu[:,1]*vv[:,0])>0.
        visible &= (q[:,:,0].max(1)>0)&(q[:,:,0].min(1)<w)&(q[:,:,1].max(1)>0)&(q[:,:,1].min(1)<h)
        tri=tri[visible]
        luz=normal(np.array([-.4,.72,.62]))
        spec=normal(luz+np.array([0.,1.,0.]))
        color=np.clip(col*(.47+.59*np.maximum(0,n@luz))[:,None]+(82*np.maximum(0,n@spec)**24)[:,None],0,255)
        if ide=='dimero':
            color *= (1.-.96*revela)**.45
        lotes.append(np.column_stack((p[tri,2].mean(1),p[tri,:2].reshape(-1,6),color[tri].mean(1))))
    capa=lotes.pop() if nombres[-1].startswith('ocupa') else None
    m=np.vstack(lotes)
    for q in m[m[:,0].argsort()[::-1]].astype(int).tolist():
        pincel.polygon(q[1:7],fill=tuple(q[7:]))
    if capa is not None:
        superposicion=Image.new('RGBA',(w,h))
        pc=ImageDraw.Draw(superposicion)
        for q in capa[capa[:,0].argsort()[::-1]].astype(int).tolist():
            pc.polygon(q[1:7],fill=tuple(q[7:]+[56]))
        img=Image.alpha_composite(img.convert('RGBA'),superposicion).convert('RGB')
    return img

def muestra(frames,nombre):
    from PIL import Image
    w,h=frames[0].size
    out=Image.new('RGB',(w*len(frames),h),(9,19,31))
    for j,frame in enumerate(frames):
        out.paste(frame,(j*w,0))
    out.save(AQUI/(nombre+'.png'))


def suave(a,b,x):
    t=max(0.,min(1.,(x-a)/(b-a)))
    return t*t*(3.-2.*t)

def toma(f,escala=1.):
    sitio=np.array([-.45,.30,-2.80])
    if f<3:
        u=f-2.
        orb=suave(0.,.78,u)
        h=104.*(17.9/104.)**suave(.115,.67,u)
        c=sitio+(np.array([18.,5.,5.])-sitio)*(h-17.9)/(104.-17.9)
        cam=(c,escala*(h-suave(.67,.985,u)),-71.-16.*orb,10.-7.*orb)
        corte=54.-54.78*suave(.145,.432,u)
        rev=suave(.588,.722,u)
        piezas=['dimero'] if rev<1. else []
        if rev>0.:
            piezas.append('pared_h')
        piezas.append('humana')
        if u>=.79:
            piezas.append('ocupa_h')
        ids=([0,1] if u<.238 else [])+([2] if u>.411 else [])+([3] if u>.705 else [])
    else:
        s=suave(.025,.96,f-3.)
        c=sitio+(np.array([-.85,.50,-3.34])-sitio)*s
        cam=(c,escala*(16.9-1.35*s),-87.+11.*s,3.-5.5*s)
        corte,rev=0.,1.
        piezas=['pared_o','ovina','salicilato','ocupa_o']
        ids=[4,5,7]
    return cam,corte,rev,piezas,ids

def cuadro(m,f,w=454):
    cam,corte,rev,piezas,_=toma(f,.958)
    return dibujo(m,piezas,cam,w=w,corte=corte,revela=rev)

def oclusion(m,cam,anclas,nombres):
    """Prueba de intersección de los rayos de las marcas contra triángulos opacos."""
    result=[]
    for k in nombres:
        v,n,c,t=m[k]
        q=proyeccion(v,cam)
        a,b,d=(q[t[:,j]] for j in (0,1,2))
        u=b-a
        w=d-a
        area=u[:,0]*w[:,1]-u[:,1]*w[:,0]
        for j,(x,y,z) in enumerate(proyeccion(anclas,cam)):
            i=((x-a[:,0])*w[:,1]-(y-a[:,1])*w[:,0])
            l=(-(x-a[:,0])*u[:,1]+(y-a[:,1])*u[:,0])
            r=(i>=0)&(l>=0)&(i+l<=area)&(area>1.e-12)
            t0=(a[r,2]+(i[r]*u[r,2]+l[r]*w[r,2])/area[r]).min(initial=np.inf)
            if t0<z:
                result.append((j,k,t0-z))
    return result

def comprobar_depositos(info):
    """Cotejo independiente de la identidad, la conexión y las posiciones clave."""
    from generar import VERSION
    assert VERSION==info['sha256_PDB']
    q=np.asarray(info['rotacion_de_vista'])
    r=np.asarray(info['ovino_a_humano_R'])
    origen=np.asarray(info['origen_humano_A'])
    traslacion=np.asarray(info['ovino_a_humano_t_A'])
    assert np.allclose(q.T@q,np.eye(3),atol=1.e-12)
    assert np.allclose(r.T@r,np.eye(3),atol=1.e-12)
    for codigo,especie,resolucion in [('6Y3C','HOMO SAPIENS','3.36'),('1PTH','OVIS ARIES','3.40')]:
        datos=(AQUI/(codigo+'.pdb')).read_bytes()
        assert hashlib.sha256(datos).hexdigest()==VERSION[codigo]
        fuente=datos.decode('ascii')
        assert ('ORGANISM_SCIENTIFIC: '+especie+';') in fuente
        assert ('RESOLUTION.    '+resolucion+' ANGSTROMS.') in fuente
        filas=fuente.splitlines()
        h=codigo=='6Y3C'
        if h:
            db=next(s for s in filas if s.startswith('DBREF ')).split()
            assert db[2:]==['A','25','600','UNP','P23219','PGH1_HUMAN','24','599']
            assert 530-int(db[3])+int(db[-2])==529
            assert 'ASPIRIN' not in ' '.join(x for x in filas if x.startswith('HETNAM'))
        else:
            assert any(s.startswith('MODRES 1PTH 0AH A  530  SER') for s in filas)
            assert any('SAL 2-HYDROXYBENZOIC ACID' in s for s in filas if s.startswith('HETNAM'))
        pos,ids={},{}
        for l in filas:
            if not l.startswith(('ATOM  ','HETATM')) or l[21]!='A':
                continue
            numero,nombre=int(l[22:26]),l[12:16].strip()
            if numero!=530 and (numero!=710 or h):
                continue
            assert l[17:20]==('SER' if h else ('0AH' if numero==530 else 'SAL'))
            x=np.array([float(s) for s in l[30:54].split()])
            pos[numero,nombre]=x
            ids[int(l[6:11])]=(numero,nombre)
            y=((x if h else x@r+traslacion)-origen)@q
            k=('humano_' if h else 'ovino_')+'A'+str(numero)+'_A'
            assert np.allclose(y,info[k][nombre],atol=1.e-10)
        if h:
            assert len(pos)==6 and np.allclose(pos[530,'OG'],origen)
        else:
            assert len(pos)==20
            enlaces=set()
            for s in filas:
                if not s.startswith('CONECT'):
                    continue
                a,*vecinos=map(int,s.split()[1:])
                if a not in ids:
                    continue
                for b in vecinos:
                    if b in ids:
                        assert ids[a][0]==ids[b][0], 'El ligando SAL debe quedar separado de 0AH.'
                        enlaces.add((ids[a],ids[b]))
            for x,y in [('CB','O2'),('O2','C1'),('C1','C2'),('C1','O1'),('C2','BR2')]:
                assert ((530,x),(530,y)) in enlaces
    print('Depósitos, numeración, conectividad y 26 posiciones clave cotejados.')

def secciones(m,a,info):
    """Comprobar el plano de recorte y sus discos contra los átomos originales."""
    from generar import atomos_pared,leer as leer_pdb,alinear,rotar,PLANO
    h,rh,*_=leer_pdb('6Y3C')
    o,ro,*_=leer_pdb('1PTH')
    h,o,_=alinear(h,o)
    assert PLANO==info['plano_Y_A']
    vista=np.asarray(info['rotacion_de_vista'])
    h=rotar(h,vista)
    o=rotar(o,vista)
    assert np.allclose(a[2],h[530,'OG'])
    assert np.allclose(a[4],o[530,'CB'])
    assert np.allclose(a[5],o[530,'C2'])
    assert np.allclose(a[7],o[710,'C4'])
    assert np.linalg.norm(a[3]-h[385,'OH'])<1.52
    for n,xyz,cat in [('pared_h',h,rh),('pared_o',o,ro)]:
        pos,norm,color,caras=m[n]
        assert np.max(pos[:,1])<=PLANO+1.e-5
        discos=np.isclose(pos[:,1],PLANO,atol=1.e-5)&(norm[:,1]>.999999)
        assert np.all(color[discos]==np.array([0x48,0x85,0x91]))
        caps=pos[discos].astype(float)
        circulos=[(p,math.sqrt(r*r-(p[1]-PLANO)**2)) for _,p,r in atomos_pared(xyz,cat,PLANO)
                  if abs(p[1]-PLANO)<r]
        for p,radio in circulos:
            sep=np.linalg.norm((caps-p)[:,[0,2]],axis=1)
            assert sep.min()<.00001 and (abs(sep-radio)<.00001).sum()>=18
        # El cuadrado de la vista preliminar coincidía con el roce de CZ de
        # Phe381 ovina. El nuevo plano es posterior a esa esfera completa.
        assert xyz[381,'CZ'][1]-1.70>PLANO
        print(n,len(circulos),'círculos del corte verificados en la malla.')

def control(m,a,info):
    comprobar_depositos(info)
    secciones(m,a,info)
    texto=(AQUI/'../../../Source/BodyDesign/AstraCanalCOX.cpp').read_text('utf-8')
    for codigo in ['CmPorAngstrom = 1.e-8','ASTCOX01','Suave(.115,.67,U)',
                   'Suave(.145,.432,U)','Suave(.588,.722,U)','104.*FMath::Pow(17.9/104.,Viaje)',
                   'V(18.,5.,5.)','V(-.85,.50,-3.34)','16.9-1.35*S','F>=3.',
                   'Serina 529','Serina 530','Ácido salicílico','Bromoacetilo']:
        assert codigo in texto, ('Comprobar la paridad del visor y su proyección de control',codigo)
    assert info['atomos_CA']==78 and abs(info['RMSD_A']-.401636)<1.e-5
    assert abs(np.linalg.det(info['rotacion_de_vista'])-1.)<1.e-8
    assert abs(np.linalg.det(info['ovino_a_humano_R'])-1.)<1.e-8
    # El encuadre de salida del cristal humano coincide con la entrada del ovino.
    izquierda=toma(3.-1.e-8)[0]
    derecha=toma(3.)[0]
    assert all(np.allclose(x,y,atol=1.e-8) for x,y in zip(izquierda,derecha))
    frames=np.concatenate((np.linspace(2.,3.,198,endpoint=False),np.linspace(3.,4.,161)))
    for modo,panel,alto,escala in [('cine',837.45/1600,742/900,.958),
                                   ('cine directo',837.45/1600,742/900,1.),
                                   ('app',868.03/1600,703/900,1.)]:
        minm,mind,minq,mins=1.,1.,1.,1.
        margen=1.e9
        for f in frames:
            cam,corte,rev,ids,anc=toma(f,escala)
            assert cam[1]*1.e-8>1.e-8
            if anc:
                p=proyeccion(a[anc],cam,panel,alto)[:,:2]
                minm=min(minm,p.min(),1.-p.max())
                if f>=3.:
                    mins=min(mins,abs(p[1,1]-p[2,1]))
            if f<=2.115:
                q=proyeccion(m['dimero'][0],cam,panel,alto)[:,:2]
                mind=min(mind,q.min(),1.-q.max())
            if f>=2.722:
                for nombre in ids:
                    if nombre.startswith('pared'):
                        continue
                    q=proyeccion(m[nombre][0],cam,panel,alto)[:,:2]
                    minq=min(minq,q.min(),1.-q.max())
                    if nombre=='salicilato':
                        reserva=90. if modo=='app' else 78.2
                        margen=min(margen,1080*alto*(1.-q[:,1].max())-reserva)
        print(modo,len(frames),'márgenes mínimos en el panel, %',
              dict(zip(('marcas','dímero','sitio','separación vertical'),[round(float(x)*100,2) for x in (minm,mind,minq,mins)])))
        assert minm>.12 and mind>.006 and minq>.02 and mins>.135
        print('Espacio mínimo hasta la franja inferior desde SAL %.1f px' % margen)
        assert margen>35.
    for f in [2.415,2.442,2.50,2.59]:
        cam,corte,rev,ids,anc=toma(f,.958)
        v,n,c0,t=m['dimero']
        # Incluir incluso los triángulos que solo cruzan el plano de recorte.
        aux=dict(m,dimero=(v,n,c0,t[np.any(v[t,1]<=corte,axis=1)]))
        hits=oclusion(aux,cam,a[[2]],['dimero','humana'])
        assert min((d,k) for _,k,d in hits)[1]=='humana'
    for f in [2.731,2.893,2.999,3.,3.25,3.50,3.75,3.999]:
        cam,corte,rev,ids,anc=toma(f,.958)
        opacas=[k for k in ids if not k.startswith('ocupa')]
        vis=oclusion(m,cam,a[anc],opacas)
        sitios=['humana','pared_h'] if f<3 else ['ovina','ovina','salicilato']
        for j,objetivo in enumerate(sitios):
            primera=min((d,k) for i,k,d in vis if i==j)
            assert primera[1]==objetivo, ('Marca cubierta',f,j,primera,objetivo)
    print('Coinciden las cámaras en f=3. Las marcas del detalle alcanzan la malla de origen.')

def principal():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--muestras',action='store_true',help='Bocetos CPU opcionales, requiere Pillow.')
    opt=ap.parse_args()
    m,a,info=leer()
    control(m,a,info)
    if opt.muestras:
        from PIL import Image
        momentos=[2.00,2.32,2.50,2.65,2.76,2.98,3.01,3.90]
        w=410
        h=round(w*742/837.45)
        lamina=Image.new('RGB',(w*4,h*2))
        for j,t in enumerate(momentos):
            lamina.paste(cuadro(m,t,w),((j%4)*w,(j//4)*h))
        lamina.save(AQUI/'proyecciones.png')
    print('Comprobación terminada.')

if __name__=='__main__':
    principal()
