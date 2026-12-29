"""Mantiene tomas verificadas, aísla revisiones y valida audio e índice antes de rodar."""
from montaje import *
from preparar import hacer
antiguas=['tanda01','actos','zoom1','zoom2','practicas','enlace','organos']
pendientes=[f'tanda{i:02}'for i in range(2,9)]
tandas=antiguas+pendientes
nuevos=['taller_formas','taller_arbol','p_malpighi','p_rana','k_pliegue','p_tc','taller_mesa','m_fibras','m_placa','m_calcio','m_huxley','m_laser','m_bandas','k_matriz','k_piruvato','k_citrato','k_vuelta','k_cadena','k_balance','k_crio','k_giro','k_manometro','k_descubrimiento','k_resonancia']
pulmon=['p_organo','p_corte','p_virus','fx_p_virus','p_bronquio','p_clinica','fx_p_clinica','p_oido','p_edema','fx_p_edema','p_pleura','p_hutch','p_espira','p_rontgen','p_rx','p_lateral','p_cirugia','p_incision','p_hilio','p_reseccion','p_recuperacion']
def programar():
    pasado={q['id']:q for t in antiguas for q,f in leer(t)}
    reserva=base/'rehacer.txt'
    rehacer=set(reserva.read_text('utf-8-sig').split() if reserva.is_file()else [])
    rehacer|={'p_malpighi','p_rana'}
    assert not rehacer-set(reg),rehacer-set(reg)
    pendientes_orden={k for k,q in pasado.items()if q['nframes']!=round(reg[k]['duracion']*24)}
    rehacer|=pendientes_orden
    disponibles=set(pasado)-rehacer
    cola=list(dict.fromkeys(nuevos+pulmon+[c['id']for c in cap]))
    cola=[k for k in cola if k not in disponibles]
    assert set(cola)|disponibles==set(reg)
    siguientes=len(pendientes)
    for n in pendientes:
        anhelo=sum(reg[k]['duracion'] for k in cola)/siguientes
        x=[];total=0
        while cola and (siguientes==1 or total+.5*reg[cola[0]]['duracion']<anhelo):
            k=cola.pop(0);x.append(k);total+=reg[k]['duracion']
        assert x
        hacer(n,x)
        siguientes-=1
    assert not cola
    print('Repeticiones deliberadas',sorted(rehacer))
def validar(archivos=False):
    mapa={q['id']:(t,q,f) for t in tandas for q,f in leer(t)}
    assert set(mapa)==set(reg),(set(mapa)-set(reg),set(reg)-set(mapa))
    faltan=[];ini=0;total=0;palabras=0
    tsv=['tanda\tid\tinicio\tfin\tfotogramas\tfrases\ttitulo']
    for i,item in enumerate(cap):
        k=item['id'];t,q,f=mapa[k]
        n=q['nframes'];fin=ini+n
        assert n==round(item['duracion']*fps) and not q['inicio'] and q['frases']==[0,len(item['frases'])-1],(t,k)
        m=round(fin*R/fps)-round(ini*R/fps)
        a=(base/'portadas' if k.startswith('acto_') else datos)/(k+'.pcm')
        if 'ensayo'in sys.argv and k=='taller_mesa':a=base/'escala/talleres/taller_mesa.pcm'
        assert a.exists(),a
        assert abs(a.stat().st_size-2*m)<R*.044,(k,a.stat().st_size/2/R,m/R)
        with a.open('rb')as fh:
            fh.seek(2*m)
            assert not any(fh.read()),k
        if archivos:
            try:total+=verificar_video(f,n)
            except Exception:faltan.append((t,k))
        if k.startswith("fx_"):
            anterior=cap[i-1]['id']
            assert i and (anterior==k[3:] or (anterior=='taller_molecula_'+k[3:] and cap[i-2]['id']==k[3:])),(k,i)
        if k.startswith("taller_"):
            assert i and cap[i-1]['id']==item['despues'],(k,i)
        tsv.append(f"{t}\t{k}\t{tiempo(ini/fps,True)}\t{tiempo(fin/fps,True)}\t{n}\t{len(item['frases'])}\t{item['titulo']}")
        ini=fin
        palabras+=sum(len(s.split())for s in item['frases'])
    (base/'rodaje.tsv').write_text('\n'.join(tsv)+'\n','utf-8-sig')
    print('Película',len(cap),'capítulos',sum(len(c['frases'])for c in cap),'frases',palabras,'palabras',ini,'cuadros',tiempo(ini/24,True))
    if archivos:print('Verificados',len(cap)-len(faltan),'bytes',total,'faltantes',len(faltan),faltan[:3])
    return faltan
if __name__=='__main__':
    if 'hacer'in sys.argv:programar()
    validar('videos'in sys.argv)

