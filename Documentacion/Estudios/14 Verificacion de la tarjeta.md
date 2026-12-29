# Cómo se comprobó la tarjeta de realidad aumentada

**La página digital se reconoce entera y con la orientación correcta.** El localizador recuperó el marcador 23 en las 120 vistas de prueba de la tarjeta y descartó sus 120 imágenes reflejadas. La prueba se hizo en memoria con C++ y CPU. No se accedió a cámaras, micrófonos ni ventanas.

## Del PDF a las cuatro esquinas

La tarjeta usa [ArUco de OpenCV 4.5.5](https://docs.opencv.org/4.5.5/d5/dae/tutorial_aruco_detection.html), diccionario `DICT_4X4_50`. Al rasterizar la primera página completa a 124 puntos por pulgada se obtuvieron 1026 × 1450 píxeles. El detector situó las esquinas del marco negro cerca de (220, 327), (805, 327), (805, 912) y (220, 912). El lado medio fue de **585,86 píxeles**, equivalente a 120,01 milímetros en ese archivo. El tamaño final en papel depende de la escala de impresión.

Luego se proyectó la página con distintas inclinaciones y giros en imágenes de 640 × 360, 1280 × 720 y 720 × 1280 píxeles. Los puntos conocidos permiten comparar la posición prevista y la que deduce el programa. El error de esquina fue inferior a medio píxel en al menos el 95 % de esas vistas.

## Qué precisión se obtuvo

El cuadro muestra el percentil 95 entre las lecturas aceptadas. En cada fotograma, el error de esquina resume las distancias de las cuatro esquinas a sus posiciones conocidas. La última columna mide cuánto se desplaza en pantalla un punto virtual situado sobre el centro del marcador, a una altura de 0,35 veces su lado. Esa medida comprueba qué pasa al elevar el objeto tridimensional sobre la página.

| Serie | Posturas aceptadas | Esquinas | Orientación | Punto elevado |
|---|---:|---:|---:|---:|
| Página proyectada | 120 de 120 | 0,49 px | 1,20° | 1,23 px |
| Movimiento del simulador | 603 de 603 | 0,27 px | 0,35° | 0,53 px |
| Proyecciones calculadas por separado | 432 de 432 | 0,46 px | 0,58° | 0,70 px |
| Mismas proyecciones con ruido, desenfoque y luz desigual | 432 de 432 | 0,55 px | 0,76° | 0,88 px |
| Pruebas de límite con marcas pequeñas o muy inclinadas | 90 de 252 | 0,62 px | 3,35° | 1,64 px |

En los 513 fotogramas panorámicos del simulador, la distancia entre los extremos horizontales de la marca ocupó entre el **28,78 % y el 31,54 %** del ancho de la imagen. En otros 195 controles que debían rechazarse hubo cero falsos positivos. Se incluyeron códigos distintos, reflejos, patrones dañados, repeticiones del mismo código y fondos sin marca. Se aceptaron los 11 controles positivos correspondientes.

## Qué revela el caso más difícil

Un marcador pequeño o visto desde lejos puede admitir orientaciones muy parecidas en la imagen. En el caso 129 de la serie de límite, el ajuste de los cuatro puntos parecía excelente, con un error de reproyección de solo 0,077 píxeles. Aun así, el ángulo se desvió 9,91 grados y el punto elevado se apartó 4,72 píxeles de su lugar. Las 162 lecturas descartadas de esa serie permanecen en los resultados. [Collins y Bartoli, 2014](https://doi.org/10.1007/s11263-014-0725-5).

También se probó la misma vista frontal con tres distancias focales declaradas. La distancia real del ejemplo era de cuatro lados. Con focales de 600, 800 y 1000 píxeles, el programa estimó respectivamente 3,00, 4,01 y 5,01 lados. Los tres ajustes dejaban un residuo casi nulo. **Un buen ajuste en pantalla no garantiza una distancia física fiable.** El modelo supone píxeles cuadrados, centro óptico en el centro de la imagen y distorsión despreciable. [Calibración de cámara en OpenCV](https://docs.opencv.org/4.5.5/d4/d94/tutorial_camera_calibration.html).

## Alcance de la prueba

En esta ejecución con un hilo de OpenCV, la mediana de localización fue 2,56 milisegundos a 1280 × 720 y 6,81 milisegundos a 1920 × 1080. Son tiempos del localizador aislado. El ensayo comprueba la geometría digital y deja pendientes las condiciones de una cámara física, la iluminación real, el movimiento de la mano, los reflejos del papel y la calibración de cada lente. La aplicación emplea la tarjeta como referencia visual educativa.
