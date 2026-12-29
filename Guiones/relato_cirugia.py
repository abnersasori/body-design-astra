from relato_atlas import *
ref.update(dict(
pared0=['Texas Tech University · Anatomía de la pared torácica y la pleura', 'https://anatomy.ttuhscep.edu/cardiovascular_system/thorax_wall_tables.html'],
pared1=['NCBI Bookshelf · Anatomía de las pleuras', 'https://www.ncbi.nlm.nih.gov/books/NBK541079/'],
pared2=['NCBI Bookshelf · Fisiología del líquido pleural', 'https://www.ncbi.nlm.nih.gov/books/NBK513353/'],
lob=['UCLH · Cuidados en la cirugía torácica','https://www.uclh.nhs.uk/patients-and-visitors/patient-information-pages/thoracic-surgery-information-patients-having-vats-thoracotomy-procedure'],
riesgo=['University Hospital Southampton · Lobectomía por toracoscopia o cirugía robótica','https://www.uhs.nhs.uk/Media/UHS-website-2019/Patientinformation/Cardiovascular-and-thoracic/Lobectomy-VATS-or-RATS-517-PIL.pdf'],
))
toma('p_cirugia','Una lobectomía','Un lóbulo y sus conexiones antes de una resección','vats ct lob cts',"""
Consideremos una operación concreta, la lobectomía superior derecha por toracoscopia. Seguiremos un ejemplo anatómico desde el exterior del tórax hasta las conexiones del lóbulo.
Una lobectomía consiste en retirar un lóbulo pulmonar. Puede formar parte del tratamiento de un cáncer localizado, después de estudiar su extensión y la reserva funcional de la persona.
Esta tomografía sirve como referencia de anatomía. El caso quirúrgico es hipotético. La marca que aparece en el lóbulo es una anotación añadida y no representa un tumor hallado en el estudio.
Separamos visualmente el lóbulo superior del medio y del inferior. Mirá cuánta superficie comparten. La cisura horizontal lo separa del medio, y la oblicua, del inferior.
Hacia el centro del tórax está el hilio. Por esa región pasan bronquios, arterias, venas, vasos linfáticos y nervios. La conexión de un lóbulo debe entenderse en relación con las vecinas.
En una intervención real, el equipo estudia esas ramas en las imágenes de esa persona. La geometría de los vasos y el desarrollo de las cisuras pueden variar.
""",'cirugia','caso ilustrativo')
toma('p_incision','La incisión y la cámara','Vista lateral de la pared torácica y el espacio pleural','vats tor cts lob pared0 pared1 pared2',"""
Giramos hasta mirar el lado derecho del tórax. Las costillas proceden de la tomografía. La pequeña zona de pared que se superpone está dibujada para explicar las capas.
El ejemplo reproduce la localización de una incisión descrita en una publicación de cirugía toracoscópica de acceso único. Hay otras técnicas y otros puntos de acceso.
La línea aparece sobre el quinto espacio intercostal, entre la quinta y la sexta costillas. El espacio incluye músculos, vasos y nervios que deben considerarse al interpretar el plano.
Separamos las capas para poder nombrarlas. Los espacios que aparecen entre ellas están ampliados. Desde afuera encontramos la piel y el tejido subcutáneo, que contiene grasa.
Más adentro hay varias capas de músculo intercostal. Sus fibras siguen direcciones distintas. Cuando cambian de longitud, ayudan a mover y estabilizar las costillas durante la respiración.
Entre los músculos intercostales interno e íntimo viajan juntos una vena, una arteria y un nervio. En el dibujo están ampliados para que puedas distinguirlos.
Del lado de la cavidad torácica, la pleura parietal tapiza la pared. La pleura visceral, en cambio, recubre el pulmón.
Entre ambas queda una película de líquido. Cuando el tórax cambia de tamaño, las superficies pueden deslizarse entre sí, como vimos en la ecografía.
La cámara permite ver el interior del tórax desde un ángulo distinto al de una radiografía. En el modelo se señala su eje de visión.
En la operación real, el equipo de anestesia controla la ventilación. El pulmón del lado intervenido puede desinflarse para dejar espacio y el otro mantiene el intercambio de gases.
Esta reconstrucción explica la relación espacial. La posición de la abertura y la separación de tejidos son ilustrativas, y no constituyen una planificación quirúrgica individual.
""",'cirugia','incisión ilustrativa')
toma('p_hilio','El hilio por capas','La rama venosa, la arterial y el bronquio lobar','vats tor cts',"""
La cámara se orienta hacia la raíz pulmonar derecha. Vamos a separar tres conexiones que en la realidad están muy próximas y rodeadas por tejido conjuntivo.
El color rojo señala el drenaje venoso que devuelve sangre oxigenada al corazón. Algunas ramas del lóbulo medio pueden confluir con la vena pulmonar superior.
Esa relación importa porque el lóbulo medio debe conservar su drenaje. En el esquema, seguí su rama antes de que se junte con las ramas del lóbulo superior.
En violeta aparece el aporte arterial que llega desde el ventrículo derecho. El lóbulo superior puede recibir más de una rama. Otras continúan hacia los lóbulos que van a quedar.
La rama oblicua de arriba lleva aire al lóbulo superior derecho. Por debajo de esa bifurcación, el bronquio intermedio conduce aire hacia los lóbulos medio e inferior.
La resección separa las conexiones correspondientes al lóbulo que se retira. En esta animación se apagan por categorías para que se pueda reconocer lo que permanece conectado.
Fijate en el resultado. Los dos lóbulos restantes necesitan conservar a la vez entrada de aire, aporte de sangre y retorno venoso. La forma y los colores de estas ramas son esquemáticos.
""",'cirugia','anatomía esquemática')
toma('p_reseccion','Qué queda conectado','Antes y después de retirar el lóbulo superior','tor vats riesgo ct',"""
Volvemos a las superficies reconstruidas del mismo tórax. Separamos la pieza de su entorno para mostrar qué territorio deja de participar en el intercambio gaseoso.
En una resección oncológica también pueden extraerse y estudiarse ganglios linfáticos. El examen del tejido ayuda a determinar la extensión de la enfermedad y a orientar los cuidados posteriores.
Mirá cómo desaparece el lóbulo superior derecho del mapa. El lóbulo medio y el inferior se conservan. Sus vasos y bronquios siguen conectados en el esquema.
El volumen geométrico de la pieza se obtiene contando elementos de la máscara. El volumen de aire que podía movilizar la persona es una medición diferente.
Al volver a ventilar el pulmón, los lóbulos conservados pueden expandirse y la posición del diafragma puede cambiar. El ajuste se produce con el tiempo y difiere entre personas.
La animación ilustra esa compensación de forma cualitativa. La pérdida funcional se valora con pruebas respiratorias y, según el caso, con estudios de perfusión y ejercicio.
""",'cirugia','resección simulada',caso='reseccion')
toma('p_recuperacion','Después de la operación','Reexpansión, drenaje y fugas de aire','lob riesgo espiro',"""
Después de la operación, parte de la vigilancia consiste en comprobar que el pulmón restante se expande y que el aire y el líquido no se acumulan en el espacio pleural.
Un drenaje torácico puede permitir la salida de ese aire y ese líquido. El tubo se encuentra en el espacio pleural. En el dibujo lo separamos de las superficies para que se pueda seguir.
Una comunicación entre una vía aérea y ese espacio puede producir una fuga. En el modelo la indican las burbujas, y la expansión del pulmón se vuelve menor.
El equipo correlaciona lo que recoge el drenaje con la respiración de la persona y las imágenes de control. Una sola burbuja aislada no permite determinar el origen de una fuga.
También se vigilan el dolor, la oxigenación y signos de infección. El objetivo funcional es recuperar la ventilación y la movilidad con los territorios que siguen trabajando.
""",'cirugia','complicación ilustrativa')
guarda('cirugia')

