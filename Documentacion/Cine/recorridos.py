"""Montajes docentes por pregunta. El largometraje conserva todos los capítulos."""
from cursos import *
PRIMEROS=['tanda01','zoom1','zoom2','practicas']
class Recorrido:
 def __init__(self):self.l=[]
 def punto(self,k,*otros):
    self.l.append((k,[(0,reg[k]['titulo']if not k.startswith('fx_')else reg[k]['subtitulo']),*otros]))
 def todos(self,s):
    for k in s.split():self.punto(k)
def ruta_o2(entrega=False):
    r=Recorrido()
    r.todos('p_aire p_presion')
    r.punto('taller_aire',(3,'Leer el signo del flujo'),(6,'Volumen y presión'),(9,'Cambiar una de las dos ramas'),(15,'Distensibilidad'))
    r.todos('p_ramas p_saco')
    r.punto('p_micro',(3,'Desde un bronquiolo'),(6,'La micrografía original'),(12,'Espacio y tabique'),(15,'Cómo buscar un capilar'),(21,'Qué representa el corte'))
    r.punto('p_microtc',(3,'Contraste de fase'),(6,'De los cortes a una superficie'))
    r.todos('p_barrera p_hematie p_equilibrio c_venas c_pulso')
    r.punto('c_calcio',(3,'Activación del miocardio'),(6,'Fibras cardíacas'),(9,'Calcio y movimiento'),(12,'Trabajo de la célula'))
    r.todos('c_mitral c_aorta')
    r.punto('taller_cardio',(3,'Delinear el ventrículo'),(6,'Tamaño del píxel'),(9,'De área a volumen'),(12,'Dos volúmenes y una fracción'),(15,'Lo que se puede inferir'))
    r.todos('c_coronarias c_arterias c_territorios c_fick c_retorno m_pierna m_balance m_resonancia')
    r.punto('m_paso',(3,'Venas de retorno'),(6,'Del fascículo al capilar'),(9,'Del plasma a la fibra'),(12,'Oxígeno y mioglobina'),(15,'Cadena respiratoria'),(17,'El camino de la glucosa'),(21,'Momento de la unión'),(25,'Glucólisis y ATP'),(28,'Energía del gradiente'),(30,'Camino de regreso del CO₂'))
    r.punto('k_glut',(3,'Criomicroscopía'),(5,'Un mapa y un modelo'),(10,'Ensayo de transporte'),(11,'El cambio de forma'))
    r.punto('m_fdg',(3,'De la señal al detector'),(5,'Localización anatómica'),(9,'Cómo leer la escala'),(12,'Comparar columnas'))
    r.punto('m_motor',(2,'Separación de la actina'),(4,'El tirón molecular'),(8,'Qué aporta el oxígeno'))
    filmar_curso('respiracion','De la respiracion al musculo','De la respiración al músculo',PRIMEROS,r.l,
     'Seguí el aire, después la sangre y por último la entrada del oxígeno y de la glucosa en el músculo. Hacé una pausa en cada medición. Podés repetirla en la misma ventana de Anatomy Astra. Los marcadores del vídeo te llevan a cada escala.',
     [('¿Se ve el oxígeno en el espacio claro de la micrografía?',
       'Se reconoce la forma de los espacios y sus paredes en un tejido preparado. La difusión se explica con fisiología, gradientes y mediciones independientes. La fotografía no identifica moléculas individuales de oxígeno.'),
      ('¿Por dónde sale la sangre oxigenada del pulmón?',
       'Por las venas pulmonares llega a la aurícula izquierda. Las venas se nombran por su dirección hacia el corazón. Las arterias pulmonares salen del ventrículo derecho hacia el pulmón. [NHLBI sobre la dirección de la sangre](https://www.nhlbi.nih.gov/es/salud/corazon/flujo-sanguineo).'),
      ('¿Cómo pasamos de un área en un corte a mililitros de sangre?',
       'El área en centímetros cuadrados se multiplica por la separación entre centros de corte expresada en centímetros. Sumá las contribuciones del mismo momento del ciclo. Cada centímetro cúbico equivale a un mililitro. Repetí el cálculo con la otra fase antes de restar.'),
      ('Si el trazador se concentra en una región, ¿sabemos cuánto ATP produjo?',
       'La PET aporta evidencia de captación y retención del trazador. Para medir otros pasos del metabolismo hacen falta observaciones complementarias. Compará este resultado con la espectroscopia de mioglobina y el ensayo del transportador.'),
      ('Al final del trayecto, ¿qué molécula utiliza directamente la miosina?',
       'La miosina utiliza ATP. En condiciones aeróbicas el oxígeno recibe electrones al final de la cadena respiratoria, que contribuye a mantener el gradiente con el que se sintetiza ATP.')],
     'Las series clínicas, muestras histológicas y experimentos proceden de personas y estudios distintos. El recorrido continuo es una explicación visual de las relaciones. Los aumentos en el modelo indican cambios de escala ilustrativos. La micrografía de alvéolos de Yale Rosen se presenta con recortes y anotaciones superpuestas, con licencia [CC BY-SA 2.0](https://creativecommons.org/licenses/by-sa/2.0/). Se seleccionaron cortes, segmentos, curvas, contornos y figuras de [TotalSegmentator](https://zenodo.org/records/10047292), [CTR2](https://zenodo.org/records/3892637), [PhysioNet](https://doi.org/10.13026/xczc-3662), [cine de resonancia cardíaca](https://zenodo.org/records/10639392) y [Kolk y col.](https://doi.org/10.1371/journal.pone.0215276.g003), con licencia [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). La escena de GLUT4 presenta datos experimentales y una explicación animada del transporte. El movimiento de miosina combina estructuras independientes, con estados intermedios ilustrativos. Se indican las procedencias en cada apartado.',entrega)
if __name__=='__main__':
    dict(respiracion=ruta_o2)[sys.argv[1]]('entregar'in sys.argv)
