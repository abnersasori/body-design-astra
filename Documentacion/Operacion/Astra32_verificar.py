"""Verificación de solo lectura de la edición local. Puede funcionar sin Codex, UE o el buscador."""
import argparse
from pathlib import Path
import hashlib,json,re,os,subprocess,sys
from collections import Counter

def leer(p):
    return json.loads(p.read_text(encoding='utf-8-sig'))

def sha(p):
    with p.open('rb')as f:
        return hashlib.file_digest(f,'sha256').hexdigest()

def resolver(base,nombre):
    if (not isinstance(nombre,str) or not nombre or ':' in nombre or '\\' in nombre or
        nombre.startswith('/') or any(q in ('..','.','') for q in nombre.split('/'))):
        raise ValueError('Ruta inválida')
    p=base/nombre
    if p.resolve()!=p or not p.is_relative_to(base) or p.is_symlink() or p.is_junction():
        raise ValueError('La ruta sale del directorio esperado o está redirigida')
    return p

def revisar_acceso(esperado):
    if os.name!='nt':raise ValueError('La verificación del acceso requiere Windows')
    # La ruta proviene de Windows. No se inicia el ejecutable ni se guarda el acceso.
    texto="""$ErrorActionPreference='Stop'
$p=Join-Path ([Environment]::GetFolderPath('Desktop')) 'Anatomy Astra.lnk'
if (!(Test-Path -LiteralPath $p -PathType Leaf)){throw 'Acceso ausente'}
$q=(New-Object -ComObject WScript.Shell).CreateShortcut($p)
[Console]::OutputEncoding=[Text.Encoding]::UTF8
[ordered]@{destino=$q.TargetPath;directorio=$q.WorkingDirectory;icono=$q.IconLocation}|ConvertTo-Json -Compress"""
    exe=Path(os.environ['SystemRoot'])/'System32/WindowsPowerShell/v1.0/powershell.exe'
    z=subprocess.run([str(exe),'-NoLogo','-NoProfile','-NonInteractive','-Command',texto],
         check=True,capture_output=True,timeout=30,creationflags=subprocess.CREATE_NO_WINDOW)
    info=json.loads(z.stdout.decode('utf-8-sig'))
    if (Path(info['destino'])!=esperado or Path(info['directorio'])!=esperado.parent or
        Path(info['icono'].rsplit(',',1)[0].strip('"'))!=esperado):raise ValueError('El acceso de escritorio dirige a otra edición')
    return info['destino']

def revisar(app,videos,completo=False,acceso=False):
    raices={'solucion':app.resolve(),'medicina':videos.resolve()}
    doc=resolver(raices['solucion'],'Documentacion/Operacion/Astra32_inventario.json')
    inventario=leer(doc)
    if inventario.get('formato')!=1 or inventario.get('version')!='astra-corazon-07':
        raise ValueError('Edición desconocida')
    vistos=set()
    calculados={}
    cuentas=Counter()
    incidencias=[]
    def fallo(seccion,nombre,motivo):
        incidencias.append(dict(grupo=seccion,ruta=nombre,estado=motivo))
    def archivo(seccion,ficha,obligatorio=False):
        nombre=ficha['ruta']
        try:
            p=resolver(raices[seccion],nombre)
            if p in vistos or not re.fullmatch('[0-9a-f]{64}',ficha['sha256']):
                raise ValueError('Registro duplicado o huella incorrecta')
            vistos.add(p)
            cuentas['archivos']+=1
            s=p.stat()
            if not p.is_file():raise ValueError('No es archivo')
            if s.st_size!=ficha['bytes']:raise ValueError('Tamaño diferente')
            if completo or obligatorio or s.st_size<1_048_576:
                clave=(s.st_dev,s.st_ino,s.st_mtime_ns,s.st_size)
                if not s.st_ino:clave=p
                if clave not in calculados:
                    calculados[clave]=sha(p)
                    t=p.stat()
                    if (s.st_ino,s.st_mtime_ns,s.st_size)!=(t.st_ino,t.st_mtime_ns,t.st_size):
                        raise ValueError('Cambió durante la lectura')
                    cuentas['bytes_leidos']+=s.st_size
                if calculados[clave]!=ficha['sha256']:raise ValueError('Contenido diferente')
                cuentas['huellas']+=1
            else:cuentas['solo_tamano']+=1
            return p
        except FileNotFoundError:fallo(seccion,nombre,'Falta')
        except (OSError,ValueError,KeyError)as e:fallo(seccion,nombre,str(e))
    grafos={'Coordinacion/distribucion_cardio.json','Salida_Astra3/Windows/AnatomyAstra/Coordinacion/distribucion_cardio.json'}
    for seccion,filas in inventario['grupos'].items():
        if seccion not in raices:raise ValueError('Grupo desconocido')
        for fila in filas:
            es_grafo=seccion=='solucion' and fila['ruta'] in grafos
            p=archivo(seccion,fila,es_grafo)
            if es_grafo:
                grafos.remove(fila['ruta'])
                if not p:continue
                distribucion=leer(p)
                if distribucion['archivos']!=len(distribucion['archivos_detalle']):
                    raise ValueError('Manifiesto de búsqueda incompleto')
                prefijo=fila['ruta'].rsplit('/',1)[0]+'/'
                for f in distribucion['archivos_detalle']:
                    archivo(seccion,dict(f,ruta=prefijo+f['ruta']))
    if grafos or cuentas['archivos']!=inventario['cantidad_con_grafos']:
        fallo('solucion','Inventario','Alcance incompleto. Revisá los manifiestos del buscador.')
    resultado=dict(version=inventario['version'],modo='completo' if completo else 'rápido',cuentas=dict(cuentas),incidencias=incidencias)
    if acceso:
        try:resultado['acceso']=revisar_acceso(resolver(raices['solucion'],'Salida_Astra3/Windows/AnatomyAstra.exe'))
        except (ValueError,OSError,subprocess.SubprocessError)as e:fallo('escritorio','Anatomy Astra.lnk',str(e))
    return resultado

def main():
    parser=argparse.ArgumentParser(description='Comprueba los archivos seleccionados de Anatomy Astra. No modifica ni elimina nada.')
    parser.add_argument('--solucion',type=Path,default=Path(__file__).resolve().parents[2])
    parser.add_argument('--medicina',type=Path,default=Path.home()/'Videos/chat gpt/Medicina')
    parser.add_argument('--completo',action='store_true',help='Compara SHA-256 de todos los archivos, incluso los videos y paquetes.')
    parser.add_argument('--acceso',action='store_true',help='Contrasta el destino y el icono del acceso del escritorio de Windows.')
    parser.add_argument('--json',action='store_true',help='Imprime un informe para otros programas por salida estándar.')
    a=parser.parse_args()
    try:d=revisar(a.solucion,a.medicina,a.completo,a.acceso)
    except (OSError,ValueError,KeyError,TypeError) as e:
        print('No se pudo validar el inventario.',e,file=sys.stderr)
        return 2
    if a.json:print(json.dumps(d,ensure_ascii=False,indent=1))
    else:
        print('Anatomy Astra ·',d['version'],'· control',d['modo'])
        c=d['cuentas']
        print(c.get('archivos',0),'archivos de la edición.',c.get('huellas',0),'huellas comprobadas.',c.get('solo_tamano',0),'controles solo de tamaño.')
        if 'acceso' in d:print('Destino del acceso',d['acceso'])
        for i in d['incidencias']:print(i['estado'],i['grupo'],i['ruta'],sep=' · ')
        if d['incidencias']:print('Hay cambios frente a esta edición. Revisá si corresponden a una versión posterior antes de restaurar.')
        else:print('Sin diferencias en los controles ejecutados.')
    return int(bool(d['incidencias']))
if __name__=='__main__':sys.exit(main())

