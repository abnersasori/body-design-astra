"""Derivados CC BY 4.0 de HLS-CMDS revisión UNIWA. Todos en la misma posición anatómica."""
from pathlib import Path
import os,sys,json,zipfile,subprocess,io,numpy as np,hashlib
from relato_atlas import toma,cap,guarda,ref,d
ref['voz']=['Torabi, Shirani y Reilly · HLS-CMDS, edición UNIWA (CC BY 4.0)','https://doi.org/10.5281/zenodo.20027993']
a=Path(sys.argv[1]);assert hashlib.md5(a.read_bytes()).hexdigest()=='1cab8e22a1f7184020b881e3b82a5107'
f=zipfile.ZipFile(a)
r=d.parents[1]/'Content/Datos/Astra'
grab=[]
for tr,n in [('normal','N'),('rhonchi','R'),('wheeze','W'),('fine_crackles','FC')]:
    entrada=f'HLS_v1/lung_set/respiratory/{tr}/M_{n}_RUA.wav'
    pcm=subprocess.check_output(['ffmpeg','-v','error','-i','pipe:0','-ss','2','-t','7.6','-af','highpass=f=38,afade=t=in:st=0:d=0.12,afade=t=out:st=7.36:d=0.23','-ar','22050','-ac','1','-f','s16le','pipe:1'],input=f.read(entrada))
    ar=np.frombuffer(pcm,dtype='<i2').astype('float64')/32768.
    print(tr,len(ar),round(np.max(abs(ar)),3))
    ar=.9*np.tanh(ar*.152/max(.0001,np.mean(ar**2)**.5))
    archivo='hls_'+tr+'.pcm';(d/archivo).write_bytes((ar*32767).astype('<i2').tobytes())
    grab.append(dict(archivo=archivo,fuente=entrada,despues=1+2*len(grab),segundos=len(ar)/22050))
(r/'hls.json').write_text(json.dumps(dict(origen='Yasaman Torabi, Shahram Shirani, James P. Reilly · HLS-CMDS. Revisión por Konstantinos Evgenikos y Dimitrios Papageorgiou · UNIWA ICU-LAB.',doi='https://doi.org/10.5281/zenodo.20027993',licencia='https://creativecommons.org/licenses/by/4.0/',edicion='Maniquí clínico. Región anterior superior derecha. Fragmentos desde 2 s. Filtro paso alto, normalización, recorte y fundidos.',clips=grab),ensure_ascii=False,indent=1),'utf8')
toma('p_oido','Escuchar el tórax','Cuatro grabaciones de estetoscopio en un maniquí clínico','voz ruido dx',"""
Vamos a escuchar cuatro grabaciones de un maniquí clínico con estetoscopio digital en la misma zona del pecho. Las usamos para comparar sonidos, sin atribuirlos a una persona.
Este es el sonido de referencia. Prestá atención al paso suave del aire y a la pausa que separa dos ciclos.
Ahora cambiamos a un ruido más grave y sostenido. A este tipo de ruido se lo conoce como roncus.
Puede aparecer al moverse secreciones en una vía aérea relativamente grande. En una exploración se observa si cambia después de toser. Escuchá la diferencia.
El siguiente sonido tiene un tono más musical. Se llama sibilancia y puede destacar durante la salida del aire.
Una vía estrecha puede oscilar con el flujo. Ese mecanismo aparece en más de una enfermedad. Escuchá ahora el tono sostenido.
Por último, cambiamos a crepitantes finos. Son ruidos breves y discontinuos que suelen oírse durante la inspiración.
Se han relacionado, entre otros mecanismos, con la reapertura súbita de pequeñas vías aéreas. Compará los chasquidos con el silbido anterior.
El lugar, el momento del ciclo respiratorio y la respuesta a la tos ayudan a interpretar lo que se oye. El diagnóstico exige además el contexto de cada persona.
""",'analisis','maniquí clínico',audio=grab)
guarda('auscultacion')

