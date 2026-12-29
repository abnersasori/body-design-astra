"""Comprueba las instrucciones del proyecto sin depender del entorno de un asistente."""
from pathlib import Path
import re
import sys
from urllib.parse import unquote

def lectura_completa(guia):
    """Texto continuo para un lector con acceso a un solo archivo."""
    canon = (guia / 'SKILL.md').read_text('utf-8-sig')
    cuerpo = re.sub(r'\A---\n.*?\n---\n+', '', canon, count=1, flags=re.S)
    orden = list(dict.fromkeys(re.findall(r'\]\(references/([^()]+\.md)\)', cuerpo)))
    partes = []
    for nombre in orden:
        archivo = (guia / 'references' / nombre).resolve()
        if archivo.parent != (guia / 'references').resolve() or not archivo.is_file():
            raise SystemExit(f'Referencia inaccesible en el índice {nombre}.')
        cuerpo = cuerpo.replace('](references/' + nombre + ')', '](#' + archivo.stem + ')')
        partes.append('<a id="' + archivo.stem + '"></a>\n\n' + archivo.read_text('utf-8-sig').strip())
    titulo, resto = cuerpo.strip().split('\n', 1)
    nota = 'Esta copia reúne la guía y todas sus referencias en un solo archivo. Podés leerla o entregársela completa a un asistente. Editá el original en ' + chr(96) + 'Guiones/skills/anatomy-astra' + chr(96) + ' y regenerá esta copia al actualizar el índice.'
    return '\n\n'.join([titulo, nota, resto.strip(), *partes]) + '\n'

def verificar(base, actualizar=False):
    base = Path(base).resolve()
    guia = base / 'Guiones/skills/anatomy-astra'
    if not (base / 'AnatomyAstra.uproject').is_file():
        raise SystemExit('No se encontró el proyecto Unreal.')
    canon = (guia / 'SKILL.md').read_text('utf-8-sig')
    texto = canon.replace('](references/', '](Guiones/skills/anatomy-astra/references/')
    indice = base / 'SKILL.md'
    copia = base / 'GUIA_COMPLETA.md'
    unica = lectura_completa(guia)
    if actualizar and (not copia.exists() or copia.read_text('utf-8-sig') != unica):
        copia.write_text(unica,'utf8',newline='\n')
    if not copia.is_file() or copia.read_text('utf-8-sig') != unica:
        raise SystemExit('La guía reunida necesita actualización. Revisá las fuentes y ejecutá --actualizar.')
    if not set(re.findall(r'\]\(#([^()]+)\)',unica)).issubset(set(re.findall(r'<a id="([^"]+)"></a>',unica))):
        raise SystemExit('El índice de la guía completa contiene un enlace sin destino.')
    docs = [base / n for n in ('AGENTS.md','CLAUDE.md','LEEME.md')] + sorted(guia.rglob('*.md'))
    referencias = {p.name for p in (guia / 'references').glob('*.md')}
    if not referencias or set(re.findall(r'\]\(references/([^()]+\.md)\)',canon)) != referencias:
        raise SystemExit('Faltan referencias o enlaces en el índice editable.')
    n = 0
    for p in docs + [indice]:
        s = texto if p == indice else p.read_text('utf-8-sig')
        if p.parent == base and p != indice and '](SKILL.md)' not in s:
            raise SystemExit(f'Falta el enlace al índice en {p.name}.')
        if '\ufffd' in s or '\x00' in s:
            raise SystemExit(f'Codificación inválida en {p.name}.')
        for url in re.findall(r'\]\(([^)]+)\)',s):
            if url.startswith(('https://','http://','#')): continue
            ruta = (p.parent / unquote(url.split('#')[0])).resolve()
            if not ruta.is_relative_to(base) or not (ruta.is_file() or ruta == indice and actualizar):
                raise SystemExit(f'Enlace inválido en {p.name} a {url}')
            n += 1
    if actualizar and (not indice.exists() or indice.read_text('utf-8-sig') != texto):
        indice.write_text(texto,'utf8',newline='\n')
    if not indice.is_file() or indice.read_text('utf-8-sig') != texto:
        raise SystemExit('El índice difiere de la guía editable. Compará ambos antes de usar --actualizar.')
    print(f'Guía de Anatomy Astra comprobada. {len(referencias)} referencias y {n} enlaces locales válidos.')

if __name__ == '__main__':
    if sys.argv[1:] not in ([],['--actualizar']):
        raise SystemExit('Uso: python -B Guiones/sincronizar_criterios.py [--actualizar]')
    verificar(Path(__file__).resolve().parents[1], '--actualizar' in sys.argv)

