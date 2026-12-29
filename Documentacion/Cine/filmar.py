"""Exportación secuencial de cinemáticas desde Unreal en escritorio sin ventana.
Los archivos que pasan la validación de FFprobe se conservan al reanudar."""
from montaje import *
import shutil
shell=shutil.which('pwsh') or shutil.which('powershell')

def pendiente(tanda):
    cola=[]
    for q,f in leer(tanda):
        try:verificar_video(f,q['nframes'])
        except (FileNotFoundError,AssertionError,subprocess.CalledProcessError,StopIteration,KeyError):cola.append(q)
    return cola

def crear(tanda):
    original=json.loads((base/(tanda+'.json')).read_text('utf8'))
    directorio=Path(original['carpeta'])
    for n in range(4):
        cola=pendiente(tanda)
        if not cola:
            print('Tanda finalizada',tanda,time.ctime(),flush=True)
            (directorio/'verificados.txt').write_text('\n'.join(f'{p["id"]} {p["nframes"]}' for p in original['planos']),'utf8')
            return
        if n==3:raise RuntimeError((tanda,[x['id'] for x in cola]))
        if shutil.disk_usage(base).free<13e9:raise RuntimeError('Espacio insuficiente para continuar')
        nombre=tanda if n==0 and len(cola)==len(original['planos']) else f'{tanda}_r{n}'
        if nombre!=tanda:(base/(nombre+'.json')).write_text(json.dumps({**original,'planos':cola},ensure_ascii=False,indent=1),'utf8')
        print('Comienza',nombre,len(cola),'capítulos',sum(q['nframes'] for q in cola),'fotogramas',time.ctime(),flush=True)
        cmd=[shell,'-NoLogo','-NoProfile','-File',str(base/'prueba.ps1'),'-Nombre',nombre,'-X','1920','-Y','1080','-Escala','100']
        r=subprocess.run(cmd,stdin=subprocess.DEVNULL)
        print('Salida',r.returncode,time.ctime(),flush=True)
if __name__=='__main__':
    for t in sys.argv[1:]:crear(t)
    print('Secuencias verificadas',time.ctime(),flush=True)

