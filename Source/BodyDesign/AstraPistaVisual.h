#pragma once

// La frase es local a la vista y empieza en cero.
// Zona identifica el foco de lectura actual. Puede volver a una zona anterior.
namespace AstraPistaVisual
{
    struct FPista
    {
        int32 Zona;
        const TCHAR* Fijate;
    };

    inline FPista Leer(const FString& id, int32 frase)
    {
        if (id == TEXT("cuerpo"))
        {
            switch (frase)
            {
                case 0: return {0, TEXT("Ubicá la franja clara del esternón entre los dos pectorales.")};
                case 1: return {0, TEXT("Buscá el punto verde en el hombro izquierdo del paciente.")};
                case 2: return {1, TEXT("Buscá el corazón rojo detrás del esternón, entre los arcos de las costillas.")};
                case 3: return {1, TEXT("Distinguí la pared roja del corazón de los vasos finos que se ramifican sobre ella.")};
                case 4: return {2, TEXT("Seguí la arteria anaranjada que baja hacia la punta del corazón.")};
                case 5: return {2, TEXT("Buscá la marca amarilla de la estrechez sobre esa misma arteria.")};
                case 6: return {2, TEXT("Mirá cómo el modelo destaca el vaso en naranja y la región vecina en violeta.")};
            }
        }
        else if (id == TEXT("territorio"))
        {
            switch (frase)
            {
                case 0: return {0, TEXT("Localizá el vaso anaranjado que recorre el frente del corazón.")};
                case 1: return {2, TEXT("Seguí una rama fina desde ese vaso hasta el área violeta.")};
                case 2: return {1, TEXT("Buscá la abertura alargada que empieza a mostrar el interior de la arteria.")};
                case 3: return {1, TEXT("Compará el paso rojo junto al relieve amarillo con el espacio que hay más abajo.")};
                case 4: return {0, TEXT("Seguí los puntos claros más allá del borde inferior de la placa.")};
                case 5: return {1, TEXT("Mantené la vista en el relieve amarillo mientras los puntos pasan a su lado.")};
                case 6: return {2, TEXT("Al alejarte, ubicá el músculo que señala el rótulo de territorio en riesgo.")};
            }
        }
        else if (id == TEXT("preparacion"))
        {
            switch (frase)
            {
                case 0: return {0, TEXT("Tomá la línea media del pecho como referencia antes de la apertura.")};
                case 1: return {0, TEXT("Ubicá la base del cuello en el centro, por encima de la escotadura.")};
                case 2: return {1, TEXT("Compará los picos del electrocardiograma con la onda de presión.")};
                case 3: return {2, TEXT("Buscá el porcentaje SpO₂ junto a la onda azul. Esa cifra estima la saturación.")};
                case 4: return {2, TEXT("Distinguí la señal del pulso de la cantidad de sangre que circula por minuto.")};
                case 5: return {1, TEXT("Volvé a los tres trazos y compará sus formas en un mismo intervalo.")};
                case 6: return {0, TEXT("Ubicá de nuevo la escotadura antes de pasar a la vista interna.")};
            }
        }
        else if (id == TEXT("linea"))
        {
            switch (frase)
            {
                case 0: return {0, TEXT("Ubicá el centro del pecho entre los hombros y la base del cuello.")};
                case 1: return {0, TEXT("Seguí la guía superior hasta el pequeño cuadrado sobre la piel.")};
                case 2: return {1, TEXT("Fijate cómo el trazo punteado pasa por el centro del pecho.")};
                case 3: return {1, TEXT("Mirá a ambos lados del trazo. La piel todavía cubre las uniones con las costillas.")};
                case 4: return {1, TEXT("Volvé al punto amarillo, justo en el eje del pecho.")};
                case 5: return {2, TEXT("Fijate dónde termina el trazo por abajo. Conservá esa referencia al cambiar de capa.")};
            }
        }
        else if (id == TEXT("incision"))
        {
            switch (frase)
            {
                case 0: return {0, TEXT("Reconocé la hoja corta y brillante en el extremo del mango gris.")};
                case 1: return {0, TEXT("Seguí el aro sobre la línea media. A cada lado queda un borde verde del campo.")};
                case 2: return {1, TEXT("Seguí la línea fina y mirá cómo sus bordes empiezan a separarse.")};
                case 3: return {1, TEXT("Ubicá la franja entre el borde de la piel y la superficie clara del hueso.")};
                case 4: return {2, TEXT("Recorré la cara clara del esternón de arriba abajo. Todavía forma una sola pieza.")};
            }
        }
        else if (id == TEXT("esternon"))
        {
            switch (frase)
            {
                case 0: return {0, TEXT("Ubicá el hueso claro entre las pequeñas uniones grises de ambos lados.")};
                case 1: return {0, TEXT("Tomá el punto de la línea media como referencia y seguí el eje largo del hueso.")};
                case 2: return {0, TEXT("Compará el borde dentado con el protector liso. El aro señala el plano del hueso.")};
                case 3: return {0, TEXT("Buscá la línea oscura que ahora divide la cara del esternón de arriba abajo.")};
                case 4: return {2, TEXT("Mirá dónde termina la guía del pericardio al transparentarse el hueso.")};
                case 5: return {1, TEXT("Fijate qué poco se ve del fondo por la ranura entre las dos mitades.")};
            }
        }
        else if (id == TEXT("separador"))
        {
            switch (frase)
            {
                case 0: return {0, TEXT("Buscá las palas curvas del lado derecho del paciente, a tu izquierda.")};
                case 1: return {2, TEXT("Compará ese apoyo con la barra metálica junto a la otra mitad del hueso.")};
                case 2: return {2, TEXT("En la mitad izquierda del paciente, seguí una unión gris hasta el hueso claro.")};
                case 3: return {0, TEXT("Volvé al borde opuesto y observá cómo cambia la distancia entre las mitades.")};
                case 4: return {1, TEXT("Buscá la superficie redondeada y clara del fondo, entre los dos apoyos metálicos.")};
                case 5: return {2, TEXT("Pasá del saco central al borde de la mitad izquierda del esternón.")};
            }
        }
        else if (id == TEXT("mamaria"))
        {
            switch (frase)
            {
                case 0: return {0, TEXT("Ubicá el esternón en el centro. A tu izquierda está el lado izquierdo de la persona.")};
                case 1: return {1, TEXT("Ubicá el vaso fino entre el esternón y los arcos de las costillas.")};
                case 2: return {0, TEXT("Bajo la clavícula, seguí la subclavia hasta el nacimiento de la mamaria.")};
                case 3: return {1, TEXT("Seguí la mamaria junto al esternón. Las ramas pequeñas van hacia la pared.")};
                case 4: return {2, TEXT("Mirá los dos cierres sobre la rama lateral. La mamaria sigue entera a su derecha.")};
                case 5: return {0, TEXT("Ubicá la punta libre y el resto que queda en la pared. Seguí el vaso hacia arriba.")};
                case 6: return {1, TEXT("Compará la unión fija bajo la clavícula con la punta que ahora se puede mover.")};
            }
        }
        else if (id == TEXT("pericardio"))
        {
            switch (frase)
            {
                case 0: return {0, TEXT("Ubicá la superficie clara y abombada entre las dos barras del separador.")};
                case 1: return {0, TEXT("Fijá la vista en el centro del saco, donde empieza a asomar el tejido rojo.")};
                case 2: return {1, TEXT("Buscá la franja roja entre los bordes claros a medida que se abre el saco.")};
                case 3: return {0, TEXT("Seguí la guía dorada del frénico derecho junto al borde del pericardio.")};
                case 4: return {1, TEXT("Compará la superficie roja del corazón con la envoltura clara que la rodea.")};
                case 5: return {2, TEXT("Volvé al vaso anaranjado que baja junto al borde derecho de la imagen.")};
            }
        }
        else if (id == TEXT("conducto"))
        {
            switch (frase)
            {
                case 0: return {0, TEXT("El aro dorado marca el origen de la mamaria en la subclavia. Este punto queda fijo.")};
                case 1: return {0, TEXT("Distinguí la arteria gruesa del vaso más fino que sale de ella.")};
                case 2: return {1, TEXT("Desde el origen fijo, bajá por la mamaria hasta la punta marcada en turquesa.")};
                case 3: return {1, TEXT("Seguí la punta turquesa durante el giro hacia la coronaria. Arriba persiste la conexión.")};
                case 4: return {1, TEXT("Recorré la curva completa desde la subclavia hasta la punta próxima a la coronaria.")};
                case 5: return {2, TEXT("Ubicá la estrechez. Más abajo se acerca la punta de la mamaria al lado de la coronaria.")};
            }
        }
        else if (id == TEXT("heparina"))
        {
            switch (frase)
            {
                case 0: return {1, TEXT("Seguí el vaso anaranjado desde su origen hasta el extremo que queda libre.")};
                case 1: return {1, TEXT("Fijate en el calibre del conducto fino. Un coágulo ocuparía parte de ese paso.")};
                case 2: return {0, TEXT("Pasá del vaso al esquema y ubicá la heparina junto a la antitrombina.")};
                case 3: return {1, TEXT("Buscá la trombina y el factor Xa. Seguí su relación con la antitrombina.")};
                case 4: return {2, TEXT("Distinguí la escala de longitud del modelo del tiempo que figura en el panel.")};
                case 5: return {2, TEXT("Fijate en la unidad de la prueba. Los segundos corresponden a la muestra.")};
                case 6: return {1, TEXT("Volvé al esquema. El tiempo de la muestra refleja solo una parte de la coagulación.")};
                case 7: return {2, TEXT("Relacioná los segundos con la muestra y el caudal con el vaso que ves a la izquierda.")};
            }
        }
        else if (id == TEXT("estabilizador"))
        {
            switch (frase)
            {
                case 0: return {0, TEXT("Elegí una rama roja fina lejos del vaso anaranjado y seguí su vaivén.")};
                case 1: return {1, TEXT("Buscá los dos brazos azules que aparecen a los lados de la arteria.")};
                case 2: return {1, TEXT("Mirá los apoyos redondos y la franja libre que queda entre los dos brazos.")};
                case 3: return {2, TEXT("Alterná la mirada entre la arteria central y el músculo por fuera del arco azul.")};
                case 4: return {0, TEXT("Volvé al tejido que late fuera del apoyo. Desde acá no se ve cuánto expulsa el corazón.")};
                case 5: return {0, TEXT("Fijate qué movimiento se distingue incluso con el soporte puesto.")};
            }
        }
        else if (id == TEXT("encuentro"))
        {
            switch (frase)
            {
                case 0: return {1, TEXT("Ubicá el espacio entre los dos vasos anaranjados, dentro del arco azul.")};
                case 1: return {0, TEXT("Seguí la punta del vaso que llega en diagonal desde arriba a la izquierda.")};
                case 2: return {2, TEXT("Buscá la pared del vaso vertical justo frente al extremo que se acerca.")};
                case 3: return {1, TEXT("Fijate dónde se juntan los bordes al cerrarse el espacio entre ambos vasos.")};
                case 4: return {1, TEXT("Seguí los primeros puntos azules a lo largo del contorno de la unión.")};
                case 5: return {1, TEXT("Fijate cómo los puntos azules cruzan de una pared a la otra.")};
                case 6: return {1, TEXT("Guardá la forma de la unión bajo los puntos azules para reconocerla en el corte.")};
            }
        }
        else if (id == TEXT("union"))
        {
            switch (frase)
            {
                case 0: return {1, TEXT("Buscá la hilera curva de puntos azules en la base del vaso oblicuo.")};
                case 1: return {1, TEXT("Mirá cómo cada punto azul une dos bordes. El grosor del hilo está exagerado.")};
                case 2: return {2, TEXT("Fijate en la franja clara entre la cara externa y el interior rojo de la coronaria.")};
                case 3: return {0, TEXT("Seguí los puntos turquesa por el interior del vaso que entra en diagonal.")};
                case 4: return {0, TEXT("Mirá dónde los puntos cambian de dirección y entran en el vaso vertical.")};
                case 5: return {2, TEXT("Mirá el paso entre las paredes de la coronaria. El dibujo no demuestra el sellado.")};
            }
        }
        else if (id == TEXT("sensor"))
        {
            switch (frase)
            {
                case 0: return {0, TEXT("Recordá la sonda del esófago y ubicá ahora el injerto de los puntos turquesa.")};
                case 1: return {2, TEXT("Distinguí los puntos turquesa que recorren el injerto entre las piezas del sensor.")};
                case 2: return {0, TEXT("Ubicá el cuerpo azul del sensor y la pieza gris al otro lado del vaso.")};
                case 3: return {0, TEXT("Seguí la V que une los dos elementos claros pasando por el reflector.")};
                case 4: return {1, TEXT("Compará en el esquema los dos sentidos del pulso a través del mismo vaso.")};
                case 5: return {2, TEXT("Relacioná la diferencia entre llegadas con el paso de sangre por el injerto.")};
                case 6: return {0, TEXT("Fijate en el contacto entre la sonda y el contorno del vaso.")};
                case 7: return {2, TEXT("Seguí los puntos turquesa. Son una ilustración del flujo en el injerto.")};
            }
        }
        else if (id == TEXT("balance"))
        {
            switch (frase)
            {
                case 0: return {0, TEXT("Seguí las marcas turquesa hasta el punto donde se encuentran los dos vasos.")};
                case 1: return {2, TEXT("Ubicá la unión distal. Su aspecto en el dibujo no descarta un sangrado.")};
                case 2: return {1, TEXT("Pasá de la vista del corazón al esquema de coagulación en el panel.")};
                case 3: return {1, TEXT("Localizá la protamina y seguí su relación con la heparina en el esquema.")};
                case 4: return {2, TEXT("Compará los apartados de coagulación y sangrado. Responden a preguntas distintas.")};
                case 5: return {0, TEXT("Antes de cambiar de vista, ubicá otra vez la unión por debajo de la placa.")};
            }
        }
        else if (id == TEXT("cierre"))
        {
            switch (frase)
            {
                case 0: return {2, TEXT("Ubicá el vaso anaranjado al fondo, entre las dos mitades del esternón.")};
                case 1: return {0, TEXT("Ubicá el tubo claro delante del corazón. El esquema muestra cómo se recoge el líquido.")};
                case 2: return {1, TEXT("Compará los dos bordes claros del esternón que enmarcan el corazón.")};
                case 3: return {1, TEXT("Seguí la franja roja del centro mientras se estrecha entre las mitades del hueso.")};
                case 4: return {1, TEXT("Buscá las líneas metálicas que cruzan el esternón de un lado al otro.")};
                case 5: return {2, TEXT("Mirá cómo los bordes de la piel van cubriendo los alambres.")};
                case 6: return {2, TEXT("Buscá la línea fina de la piel en el eje donde se unieron los bordes del hueso.")};
            }
        }
        else if (id == TEXT("vigilancia"))
        {
            switch (frase)
            {
                case 0: return {0, TEXT("Ubicá el corazón en el centro de la imagen antes de recorrer los demás órganos.")};
                case 1: return {0, TEXT("Relacioná el ritmo con el corazón y la respiración con las dos siluetas que lo rodean.")};
                case 2: return {1, TEXT("Compará los dos pulmones y buscá la tráquea anillada en la parte superior.")};
                case 3: return {1, TEXT("Bajá por el vaso azul hasta las ramas que lo conectan con los riñones.")};
                case 4: return {2, TEXT("Ubicá el riñón izquierdo y buscá en el panel qué señales se siguen en el tiempo.")};
                case 5: return {1, TEXT("Alterná la mirada entre el vaso fino del corazón y los vasos grandes de los riñones.")};
                case 6: return {2, TEXT("Seguí la aorta roja hacia los riñones y volvé al tórax por la vena azul.")};
            }
        }
        else if (id == TEXT("recuperacion"))
        {
            switch (frase)
            {
                case 0: return {0, TEXT("Recorré la línea rojiza del centro y compará su color con la piel de al lado.")};
                case 1: return {0, TEXT("Buscá el rótulo de la cicatriz. Desde aquí solo ves la reparación de la superficie.")};
                case 2: return {2, TEXT("Mirá cómo la línea central empieza a confundirse con el tono de la piel.")};
                case 3: return {1, TEXT("Compará el tono actual de la marca con el rojo que tenía al comienzo.")};
                case 4: return {1, TEXT("Ubicá la marca clara y recordá el trayecto del puente que queda detrás de la pared.")};
                case 5: return {1, TEXT("Relacioná la línea de la cicatriz con el eje del esternón que viste al comienzo.")};
            }
        }
        else if (id == TEXT("capa_media"))
        {
            switch (frase)
            {
                case 0: return {0, TEXT("Buscá el borde claro y ondulado que rodea el espacio rojo central.")};
                case 1: return {1, TEXT("Buscá la banda de puntos oscuros entre el borde ondulado y la cubierta externa.")};
                case 2: return {2, TEXT("Seguí una hilera de núcleos morados y fijate cómo acompaña la curva del vaso.")};
                case 3: return {1, TEXT("Compará las ondulaciones de la capa muscular con el perfil del borde interno.")};
                case 4: return {2, TEXT("Ubicá el núcleo morado y recorré la célula ámbar hasta sus puntas finas.")};
                case 5: return {2, TEXT("Guardá la forma de la célula ámbar antes de pasar a la escala molecular.")};
            }
        }
        else if (id == TEXT("distension"))
        {
            switch (frase)
            {
                case 0: return {0, TEXT("Reconocé la célula ámbar por el núcleo morado y seguí sus extremos.")};
                case 1: return {1, TEXT("Compará su forma con las hileras de células que tiene arriba y abajo.")};
                case 2: return {1, TEXT("Seguí la línea clara que recorre la pared por encima del espacio rojo.")};
                case 3: return {2, TEXT("Compará cuánto ocupa ahora el centro rojo en relación con el grosor de la pared.")};
                case 4: return {2, TEXT("Imaginá dónde se vería el contraste tomando como guía el borde interior del vaso.")};
                case 5: return {2, TEXT("Recorré el borde del corte. La imagen no mide cuánta sangre pasa por minuto.")};
            }
        }
        return {-1, TEXT("")};
    }
}
