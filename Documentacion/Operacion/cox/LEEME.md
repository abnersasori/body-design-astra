# COX-1 en la pared del canal

Capítulo 101 del corazón, plano 1101. Se conservan la voz, los subtítulos y el reloj de frase del anfitrión. Dos cristales independientes permiten ubicar la serina y examinar el espacio que ocupa una modificación. Cada cristal presenta una sola disposición de los átomos durante su toma.

## Lectura y procedencia del panel

| Frase local | Fila de origen | Fila de detalle | Fila de alcance |
|---|---|---|---|
| 2 | COX-1 humana · 6Y3C · rayos X a 3,36 Å | Serina 529 de la secuencia humana · 530 en el PDB | El cristal muestra el sitio sin aspirina. |
| 3 | Otro cristal · COX-1 ovina · 1PTH · 3,40 Å | Serina 530 bromoacetilada por un análogo de la aspirina | El bromoacetilo ocupa espacio en el canal. El ácido salicílico está separado. |

En la primera vista, las cintas turquesas y violetas identifican las dos subunidades. La cámara se acerca a una de ellas. La sección de la pared deja a la vista la serina en tonos ámbar. La envolvente translúcida sigue el volumen convencional de su cadena lateral. La vista cambia al segundo cristal con la misma cámara. En naranja y rosa aparece la parte bromoacetilo, con el bromo en rosa. La molécula lila situada más abajo es el ácido salicílico, que tiene su propia ficha en el depósito.

La comparación es cualitativa. Cambian la especie, las condiciones del cristal y el compuesto. No representa una reacción fotografiada, un movimiento de ligandos ni un seguimiento de la misma proteína. El depósito 1PTH recoge dos configuraciones en sus dos cadenas. Se muestra únicamente A. La irreversibilidad que describe la voz procede de la evidencia sobre la aspirina y la COX-1, y no se deduce de esta comparación estática.

## Fuentes y numeración

- **Humana.** [PDB 6Y3C](https://www.rcsb.org/structure/6Y3C) y [Miciaccia y cols., *Scientific Reports* 11, 4312, 2021](https://doi.org/10.1038/s41598-021-83438-z). La [figura 1 de la publicación](https://pmc.ncbi.nlm.nih.gov/articles/PMC7900114/) distingue la unidad asimétrica del dímero biológico. En el archivo [6Y3C.pdb](https://files.rcsb.org/download/6Y3C.pdb), `DBREF` relaciona A 25–600 con 24–599 de [UniProt P23219](https://www.uniprot.org/uniprotkb/P23219/entry). La serina de autor A 530 corresponde por tanto a Ser529 en la proteína humana. La modificación de esa serina por la aspirina se documentó en [plaquetas humanas](https://pubmed.ncbi.nlm.nih.gov/23422285/). La [evidencia de acetilación plaquetaria](https://pubmed.ncbi.nlm.nih.gov/16484611/) es independiente de las coordenadas de 6Y3C.
- **Ovina.** [PDB 1PTH](https://www.rcsb.org/structure/1PTH) y [Loll, Picot y Garavito, *Nature Structural Biology* 2, 637–643, 1995](https://doi.org/10.1038/nsb0895-637). Los autores describen la obstrucción estérica y dos orientaciones de la cadena lateral con el análogo bromado. En [1PTH.pdb](https://files.rcsb.org/download/1PTH.pdb) el registro `MODRES` identifica [0AH A 530, O-bromoacetil-L-serina](https://www.rcsb.org/ligand/0AH). El residuo conserva en pantalla el 530 usado por los autores. [SAL A 710, ácido salicílico](https://www.rcsb.org/ligand/SAL), es otra entidad en ese mismo archivo.
- **Orientación y representación.** La relación entre la entrada del canal y el sitio activo se documenta en [la revisión de estructura y ligandos de las ciclooxigenasas](https://pmc.ncbi.nlm.nih.gov/articles/PMC8253488/). Las envolventes usan [los radios de Bondi](https://doi.org/10.1021/j100785a001), tabulados también por [Mantina y cols.](https://pmc.ncbi.nlm.nih.gov/articles/PMC3658832/). Se emplean como convención gráfica.

## Cómo se obtiene la imagen

1. El generador verifica primero el SHA-256 de cada PDB. En 6Y3C toma la cadena A y genera su pareja con la segunda transformación `BIOMT` de `REMARK 350`, ensamblaje 1. Cada subunidad muestra 557 carbonos alfa resueltos. El eje de la cinta interpola posiciones consecutivas y se interrumpe ante discontinuidades de numeración o de la traza. Las regiones `HELIX` y `SHEET` definen la anchura de la cinta. Las etiquetas «Subunidad 1» y «Subunidad 2» pertenecen al dibujo.
2. El origen corresponde al oxígeno OG de Ser A 530 de 6Y3C. Se ajustan las dos vistas por mínimos cuadrados a partir de los 78 carbonos alfa comunes cuyos centros humanos distan hasta 15 Å del origen, excluyendo 530. El ajuste rígido conserva la escala, la quiralidad y todas las distancias internas. Su desviación cuadrática media es 0,402 Å. Esa cifra mide el ajuste local y no la resolución de los experimentos. La orientación se basa en Arg A 120, Tyr A 355 y Tyr A 385, siguiendo la numeración del depósito. Se usa la proyección del residuo 0AH para elegir el lado de observación.
3. En el recorte se usa la cadena A del depósito correspondiente. La superficie representa la unión de las esferas de los átomos pesados proteicos, salvo el residuo 530, que se dibuja aparte. Se conserva el lado Y ≤ −0,55 Å en este sistema de vista. Las caras planas corresponden a los círculos de intersección del plano con las esferas. La marca de la pared cae en el disco del oxígeno OH de Tyr A 385. Los grupos de átomos de la periferia se limitan a los vecinos del recorte.
4. Los radios en Å son 1,70 para C, 1,55 para N, 1,52 para O, 1,80 para S y 1,85 para Br. Se calcula cada círculo analíticamente y se representa con hasta 32 segmentos. La superficie translúcida utiliza una retícula de 0,145 Å. No se agrega solvente, sonda ni hidrógenos. Los radios de las bolas y los grosores de las varillas se eligen por legibilidad. La transparencia muestra la envolvente de CB y OG en la serina humana, o la de CB, O2, C1, O1, C2 y BR2 en el análogo ovino. No mide densidad electrónica, accesibilidad, energía ni diámetro funcional.
5. El residuo seleccionado incluye sus átomos de esqueleto y los enlaces con los residuos contiguos. Para 0AH y SAL se respetan los pares `CONECT` del depósito. Se omiten de la ilustración aguas, azúcares, citrato, detergente y hemo cuando figuran en los depósitos. Se conserva expresamente SAL en la vista ovina. El color azul más oscuro distingue las zonas profundas de la pared.

[El control de datos](control.json) conserva las huellas, los 78 identificadores de autor, las transformaciones de giro y traslación, las coordenadas de los residuos destacados, las anclas y el tamaño de cada malla.

## Integración en Unreal

La aplicación ya incorpora [el lector](../../../Source/BodyDesign/AstraCanalCOX.cpp), [la interfaz](../../../Source/BodyDesign/AstraCanalCOX.h) y [la geometría](../../../Content/Datos/Astra/origenes/canal_cox.bin). Los archivos PDB se conservan aquí para consultar la fuente. El verificador lee el binario instalado. Si querés experimentar con otro, copiá la carpeta aparte y compará las huellas del resultado con las del control antes de proponer su integración. La aplicación no usa red ni requiere Python. Llamar a `AstraCanalCOX::Construir(e, frase, segundos, centro, alto, giro, eleva)` para `2 <= frase && frase < 4` después de `e.Inicia()` y antes de subir las mallas. No sumar otro modelo al mismo dibujo. La salida utiliza `Piel[0]` para las piezas opacas y `Piel[1]` para la envolvente, con `M_Membrana` de opacidad 0,22.

El lector se inicializa una vez y comprueba firma, dimensiones, índices y fin del archivo. El binario de 5 775 218 bytes contiene la firma `ASTCOX01`, dos contadores de 32 bits, ocho anclas de tres floats y ocho mallas. Cada malla empieza con las cantidades de vértices y triángulos. Cada vértice guarda tres floats en Å, tres enteros con signo de 8 bits para la normal y tres bytes sRGB. Cada cara tiene tres índices de 32 bits. Orden de bytes little endian.

La posición de cámara y los vértices se entregan en centímetros, con 1 Å = 10⁻⁸ cm. Las normales se calculan antes de reducir la escala. Aplicar el recentrado y la escala `28./Campo` de la vista microscópica de `AstraEstudioCorazon.cpp`. El campo ocupa desde 104 Å hasta 15,55 Å de alto antes de los ajustes del anfitrión. La animación depende íntegramente de la fracción local de la frase, de modo que admite pausa y búsqueda. El paso a 1PTH se hace por corte directo en `frase == 3`.

## Verificación

En esta carpeta se comprobaron Python 3.13.2 y NumPy 2.2.3. La hoja de proyecciones requiere también Pillow. Las dos primeras órdenes no escriben archivos.

```powershell
python -B generar.py --cotejar
python -B verificar.py
python -B verificar.py --muestras
```

Para reconstruir el binario y el control JSON se usa `python -B generar.py`. Si faltaran los PDB, `python -B generar.py --descargar` solicita únicamente esos archivos a RCSB y coteja sus huellas. Una revisión posterior del depósito requiere comprobar de nuevo el origen. Los cálculos de coma flotante de otra biblioteca pueden afectar a la comparación byte a byte.

[La hoja de control](proyecciones.png) proyecta con CPU los instantes 2,00 · 2,32 · 2,50 · 2,65 · 2,76 · 2,98 · 3,01 · 3,90. Son bocetos de geometría. La transparencia, los triángulos de frontera y la iluminación se aproximan para esta vista previa. La prueba contrasta la especie, la resolución, la numeración de la serina, la conectividad de los componentes y 26 posiciones clave con los archivos originales. Recorre 359 muestras de cámara en cada una de tres configuraciones a 16:9 y campo horizontal de 42°. También compara las cámaras contiguas en el corte y verifica por intersección que los rayos de las marcas alcanzan sus respectivas mallas en cuatro momentos de la aproximación y ocho del detalle.

| Vista | Margen mínimo del dímero al inicio | Margen del detalle | Margen de las anclas | Distancia mínima de SAL al pie |
|---|---:|---:|---:|---:|
| Cine con ajuste de campo 0,958 | 6,06 % | 10,54 % | 13,65 % | 46,9 px |
| Cine con campo directo | 7,89 % | 12,22 % | 15,16 % | 60,5 px |
| Interactiva | 11,50 % | 12,24 % | 15,15 % | 41,6 px |

Se revisaron 20 capturas de la primera versión en Unreal. El pie de procedencia ocultaba parte de un oxígeno del ácido salicílico y el plano de corte pasaba casi tangente a CZ de Phe A 381 en la estructura ovina. El nuevo encuadre reserva el pie y la nueva sección conserva las posiciones del depósito. El control contrasta los 100 círculos de la pared humana y los 99 de la ovina. Las distancias al pie corresponden a proyecciones a 1920 × 1080 con 78,2 píxeles de reserva inferior en cine y 90 en vista interactiva. El control de pantalla definitivo de los textos y los materiales corresponde a las nuevas capturas nativas del anfitrión.
