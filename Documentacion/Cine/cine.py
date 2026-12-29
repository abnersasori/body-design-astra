"""Reproduce capítulos sueltos o el orden documental. Python 3.11+, biblioteca estándar."""
import os,sys,shutil,hashlib,subprocess,json,argparse,re
from pathlib import Path
if not __debug__:raise SystemExit("Ejecutá Python sin -O para mantener los controles.")
from preparar import hacer,reg,cap,datos,app,base,libro,talleres,actos,fps
from montaje import montar
from montaje import leer,tiempo,salida,verificar_video,probe
from filmar import crear
def hashf(p):
    with p.open('rb')as f:return hashlib.file_digest(f,'sha256').hexdigest()
def audio(k):
    return (base/'portadas' if k.startswith('acto_')else datos)/(k+'.pcm')
def requisito(cmd):
    x=shutil.which(cmd)
    if not x:raise SystemExit(f'Falta {cmd} en PATH.')
    return x
def control():
    if len(reg)!=len(cap):raise ValueError('Revisá los identificadores de orden_cine.py')
    frames=frases=0
    for c in cap:
        k=c['id']
        assert re.fullmatch('[a-z0-9_]+',k),k
        n=round(c['duracion']*fps)
        assert n>0 and sorted(set(c['inicio']))==c['inicio'] and len(c['frases'])==len(c['inicio']),k
        assert 0<=c['inicio'][0]and c['inicio'][-1]<c['duracion'],k
        assert abs(audio(k).stat().st_size-44100*c['duracion'])<=1,k
        frames+=n;frases+=len(c['frases'])
    print(f'{len(libro)} lecciones, {len(talleres)} guías y {len(actos)} transiciones y créditos. {frases} frases. {frames} fotogramas. {tiempo(frames/fps,True)}.')
def huella(elegidos):
    # Permite reanudar después de un corte y distingue una revisión de otra.
    h=hashlib.sha256()
    for k in elegidos:
        h.update(json.dumps(reg[k],sort_keys=True,ensure_ascii=False).encode('utf8'))
        h.update(hashf(audio(k)).encode('ascii'))
    for r in [app/'Source',app/'Config',app/'Content']:
        for p in sorted(r.rglob('*')):
            if not p.is_file() or p.name.endswith('.pcm'):continue
            if p.parent.name=='Developers' or p.suffix=='.ini'and p.name not in ['DefaultEngine.ini','DefaultGame.ini','DefaultInput.ini','DefaultGameUserSettings.ini']:continue
            h.update(p.relative_to(app).as_posix().encode('utf8'));h.update(hashf(p).encode('ascii'))
    for n in ['preparar.py','prueba.ps1','planos.py','cine.py','montaje.py']:
        h.update(hashf(base/n).encode('ascii'))
    return h.hexdigest()
def main():
    ap=argparse.ArgumentParser(description='Exportación nativa con la voz y los tiempos del atlas.')
    ap.add_argument('accion',choices=['listar','verificar','planear','filmar','unir','completo'])
    ap.add_argument('ids',nargs='*',help='Identificadores en el orden deseado. Sin ID se usa todo el documental.')
    ap.add_argument('--motor',help='Carpeta UE_5.9 de Unreal. Por defecto lee ASTRA_UE.')
    ap.add_argument('--nombre',help='Nombre de salida sin extensión')
    ap.add_argument('--revision',default='1',help='Etiqueta breve para separar nuevas tomas de las antiguas')
    args=ap.parse_args()
    control()
    if args.accion=='verificar':return
    if args.accion=='listar':
        for q in cap:print(q['id'],tiempo(q['duracion']),q['grupo'],q['titulo'],sep='\t')
        return
    requisito('ffmpeg');requisito('ffprobe')
    if args.motor:os.environ['ASTRA_UE']=str(Path(args.motor).resolve())
    if args.accion in ['filmar','completo']:
        if not (shutil.which('pwsh')or shutil.which('powershell')):ap.error('Falta PowerShell.')
        ue=Path(os.environ.get('ASTRA_UE',str(Path.home()/'Epic Games/UE_5.9')))
        if not (ue/'Engine/Binaries/Win64/UnrealEditor-Cmd.exe').exists():ap.error('Revisá --motor. Se necesita el editor.')
        if not (app/'Binaries/Win64/UnrealEditor-BodyDesign.dll').is_file():ap.error('Compilá primero el destino Editor.')
    nombres=args.ids or [c['id']for c in cap]
    invalidos=set(nombres)-reg.keys()
    if invalidos:ap.error('Identificadores desconocidos '+', '.join(sorted(invalidos)))
    if len(nombres)!=len(set(nombres)):ap.error('Quitá las repeticiones.')
    if not re.fullmatch('[A-Za-z0-9_-]{1,18}',args.revision):ap.error('Usá una etiqueta de 1 a 18 letras y números.')
    if "'"in str(base):ap.error('Descomprimí en una ruta sin apóstrofo para poder usar FFconcat.')
    etiqueta='u'+args.revision+'_'+huella(nombres)[:14]
    nombre=args.nombre or ('Anatomy Astra - Documental' if not args.ids else 'Anatomy Astra - '+etiqueta)
    if not re.fullmatch(r'[\wÁÉÍÓÚÑáéíóúñ][- \wÁÉÍÓÚÑáéíóúñ]{0,70}',nombre):ap.error('Elegí un nombre breve sin ruta ni extensión.')
    lotes=[]
    salida.mkdir(parents=True,exist_ok=True);(salida/'Evidencia').mkdir(exist_ok=True)
    for i in range(0,len(nombres),18):
        prefijo=f'{etiqueta}_{i//18+1:02}'
        lotes.append(prefijo);hacer(prefijo,nombres[i:i+18])
    print(f'{len(nombres)} secciones. Trabajo {etiqueta}. Carpeta de exportación {salida}.',flush=True)
    if args.accion=='planear':return
    if args.accion in ['filmar','completo']:
        for lot in lotes:crear(lot)
    if args.accion in ['unir','completo']:
        tomas=[(p,f)for lot in lotes for p,f in leer(lot)]
        assert [p['id']for p,f in tomas]==nombres
        if (salida/(nombre+'.mp4')).exists():ap.error('Ya hay una película con ese nombre. Usá --nombre para elegir otro.')
        montar(etiqueta,nombre,tomas,nombre,not args.ids)
        f=salida/(nombre+'.mp4')
        subprocess.run(['ffmpeg','-v','error','-nostdin','-xerror','-threads','2','-i',str(f),'-map','0:v','-map','0:a','-f','null','-'],check=True)
        if args.ids:
            d=base/'montaje'/etiqueta
            for n,ext in [('subtitulos.srt','.srt'),('capitulos.csv','.csv'),('indice.md','.md')]:
                shutil.copyfile(d/n,salida/(nombre+ext))
        print(f'Vídeo y sonido verificados en {f}.')
if __name__=='__main__':main()
