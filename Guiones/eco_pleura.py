"""Prepara el bucle de ecografía pulmonar para el visor de Unreal.
Entrada local original completa obtenida bajo CC BY 2.0. Se incorpora exclusivamente
el sector ecográfico. No se conserva la cabecera de consola ni su canal de sonido.
"""
from pathlib import Path
import subprocess,sys,hashlib,zlib,struct
src=Path(sys.argv[1]);base=Path(__file__).resolve().parents[1]
eco=base/'Content/Datos/Astra/eco'
eco.mkdir(parents=True,exist_ok=True)
assert hashlib.sha256(src.read_bytes()).hexdigest()=='44407556f0a526d14653a31b8331e27189b0e087cce92c3e9c76c4156e2e733d'
v=subprocess.run(['ffmpeg','-v','error','-nostdin','-i',str(src),'-an','-map_metadata','-1','-vf','crop=372:350:154:56,fps=30000/1001','-pix_fmt','gray','-f','rawvideo','-'],stdout=subprocess.PIPE,check=True).stdout
w,h=372,350;n=len(v)//(w*h)
assert len(v)==w*h*n and 160<=n<=169
p=eco/'pleura.astra'
with p.open('wb')as f:
    f.write(struct.pack('<4sIIIII',b'PLR1',w,h,n,30000,1001))
    for i in range(n):
        s=v[i*w*h:(i+1)*w*h]
        b=zlib.compress(s,4)
        f.write(struct.pack('<I',len(b)));f.write(b)
m=p.read_bytes();k=24;prueba=hashlib.sha256()
for i in range(n):
    tam=struct.unpack_from('<I',m,k)[0];k+=4
    prueba.update(zlib.decompress(m[k:k+tam]));k+=tam
assert k==len(m) and prueba.digest()==hashlib.sha256(v).digest()
l=f"""Ecografía pulmonar · Licencia y procedencia
Gillman, L. M. y Kirkpatrick, A. W. (2012). Portable bedside ultrasound: the visual stethoscope of the 21st century. Scand J Trauma Resusc Emerg Med 20, 18. Suplemento 1, Normal lung sliding.
https://doi.org/10.1186/1757-7241-20-18
https://commons.wikimedia.org/wiki/File:Portable-bedside-ultrasound-the-visual-stethoscope-of-the-21st-century-1757-7241-20-18-S1.ogv
https://creativecommons.org/licenses/by/2.0/
Licencia de la ecografía original y del recorte CC BY 2.0. Los autores no patrocinan ni certifican esta aplicación.
Cambios de Anatomy Astra. Se recortó exclusivamente el campo de ultrasonido (372 × 350 píxeles a partir de x 154, y 56). Se retiraron bordes de consola y sonido. Conversión a escala de grises con FFmpeg y compresión sin pérdidas de cada plano. {n} cuadros a 30000/1001 por segundo. Repetición y opción de reproducción lenta. El panel de la izquierda añade indicaciones aproximadas desactivables, separadas del registro. El esquema de la derecha se calcula en Unreal y representa un mecanismo general, sin intentar ajustar el movimiento ni la anatomía del caso.
Contenido ecográfico sin rótulos, SHA-256 de planos extraídos y concatenados {prueba.hexdigest()}.
Contenedor local, SHA-256 {hashlib.sha256(m).hexdigest()}.
"""
(eco/'Pleura-LICENCIA.txt').write_text(l,'utf8')
print(n,len(m),prueba.hexdigest())
