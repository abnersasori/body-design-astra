# ¿Qué parte de la molécula se distingue en el mapa?

La estructura 3D representa una interpretación de la señal experimental. Para comprobarla, el visor toma la posición de cada átomo del fármaco o de la hormona y consulta la intensidad del mapa justo en su centro. Omite el hidrógeno. **Al subir el umbral quedan visibles menos zonas del mapa. Las coordenadas del modelo siguen en el mismo sitio.**

Un centro queda dentro cuando la señal interpolada en ese punto alcanza o supera el umbral. Los datos de la revisión abarcan 11 estructuras y 246 centros. Las 738 comprobaciones a tres niveles coinciden con los resultados exportados por el visor. La interpretación de cada nivel depende de la técnica.

## Cinco mapas de criomicroscopía electrónica

El nivel del 100 % es el contorno recomendado por los autores de cada mapa. Los otros niveles son comparaciones didácticas. La última columna reproduce la fracción de centros incluidos al 100 % que informa wwPDB. Las cinco fracciones calculadas concuerdan con esos informes al cuarto decimal. [EMDB explica el criterio de inclusión](https://www.ebi.ac.uk/emdb/va/help/).

| Molécula y mapa | Contorno del autor | 72 % | 100 % | 135 % | Informe wwPDB |
|---|---|---|---|---|---|
| [Metformina · 8SC4](https://www.ebi.ac.uk/emdb/EMD-40337) | 0,104 | 9 de 9 | 8 de 9 | 5 de 9 | [0,8889](https://files.rcsb.org/pub/pdb/validation_reports/sc/8sc4/8sc4_validation.xml.gz) |
| [Empagliflozina · 7VSI](https://www.ebi.ac.uk/emdb/EMD-31558) | 0,020 | 30 de 31 | 29 de 31 | 22 de 31 | [0,9355](https://files.rcsb.org/pub/pdb/validation_reports/vs/7vsi/7vsi_validation.xml.gz) |
| [Losartán · 9EAI](https://www.ebi.ac.uk/emdb/EMD-47832) | 0,085 | 30 de 30 | 30 de 30 | 30 de 30 | [1,0000](https://files.rcsb.org/pub/pdb/validation_reports/ea/9eai/9eai_validation.xml.gz) |
| [Hidroclorotiazida · 9BWT](https://www.ebi.ac.uk/emdb/EMD-44979) | 0,300 | 7 de 17 | 3 de 17 | 1 de 17 | [0,1765](https://files.rcsb.org/pub/pdb/validation_reports/bw/9bwt/9bwt_validation.xml.gz) |
| [Salbutamol · 7DHI](https://www.ebi.ac.uk/emdb/EMD-30681) | 0,024 | 17 de 17 | 16 de 17 | 14 de 17 | [0,9412](https://files.rcsb.org/pub/pdb/validation_reports/dh/7dhi/7dhi_validation.xml.gz) |

**Un ejemplo para leer la imagen.** El [modelo 8SC4](https://www.rcsb.org/structure/8SC4) representa la metformina en una cavidad de OCT1 abierta hacia el interior celular. Al pasar del nivel recomendado al más exigente, el recuento baja de ocho a cinco centros. La vista permite localizar una posición probable del fármaco. Se necesitan otras observaciones para establecer cómo cruza toda la membrana. [Zeng y colaboradores](https://doi.org/10.1038/s41467-023-42086-9).

**Un límite visible.** La hidroclorotiazida tiene 17 átomos pesados en [9BWT](https://www.rcsb.org/structure/9BWT). Con el contorno recomendado quedan dentro tres centros, S02, N12 y S15. La señal es desigual en esa región. La cifra de tres sobre diecisiete no mide el porcentaje de tiempo que el fármaco permanece unido ni su eficacia. [Zhao y colaboradores](https://doi.org/10.1038/s41467-024-51381-y).

## Seis mapas de difracción de rayos X

La unidad es una desviación estándar, representada por σ. Se calcula con todos los valores de la celda cristalina publicada por PDBe. Se resta la media del mapa y se divide por esa desviación. El visor usa 0,72, 1,00 y 1,35 desviaciones sobre la media. Se trata de tres umbrales de visualización elegidos para comparar regiones del mismo mapa.

La última columna recoge otra medición, el [coeficiente de correlación en espacio real, RSCC](https://mmcif.wwpdb.org/docs/pubs/AUTHOR_ch4o5.pdf#page=136). Compara la distribución de densidad experimental con la calculada alrededor del ligando. Se transcribe del informe wwPDB. Ese informe no certifica los tres recuentos educativos. El programa los vuelve a calcular a partir de la rejilla completa.

| Molécula y estructura | 0,72 σ | 1,00 σ | 1,35 σ | RSCC de wwPDB |
|---|---|---|---|---|
| [Alendronato · 2F92](https://www.rcsb.org/structure/2F92) | 14 de 14 | 13 de 14 | 13 de 14 | [0,963](https://files.rcsb.org/pub/pdb/validation_reports/f9/2f92/2f92_validation.xml.gz) |
| [Testosterona · 2AM9](https://www.rcsb.org/structure/2AM9) | 21 de 21 | 21 de 21 | 21 de 21 | [0,956](https://files.rcsb.org/pub/pdb/validation_reports/am/2am9/2am9_validation.xml.gz) |
| [Estradiol · 1GWR, cadena B](https://www.rcsb.org/structure/1GWR) | 20 de 20 | 20 de 20 | 20 de 20 | [0,936](https://files.rcsb.org/pub/pdb/validation_reports/gw/1gwr/1gwr_validation.xml.gz) |
| [Triyodotironina · 1XZX](https://www.rcsb.org/structure/1XZX) | 21 de 23 | 21 de 23 | 19 de 23 | [0,993](https://files.rcsb.org/pub/pdb/validation_reports/xz/1xzx/1xzx_validation.xml.gz) |
| [Carvedilol · 4AMJ, cadena A](https://www.rcsb.org/structure/4AMJ) | 30 de 30 | 29 de 30 | 26 de 30 | [0,954](https://files.rcsb.org/pub/pdb/validation_reports/am/4amj/4amj_validation.xml.gz) |
| [Apixabán · 2P16](https://www.rcsb.org/structure/2P16) | 33 de 34 | 28 de 34 | 21 de 34 | [0,897](https://files.rcsb.org/pub/pdb/validation_reports/p1/2p16/2p16_validation.xml.gz) |

Los centros que quedan fuera del contorno pueden estar en zonas de señal débil. Un valor alto de inclusión tampoco demuestra por sí solo que la orientación del compuesto sea única. Las dos tablas usan referencias distintas. No se deben ordenar los tratamientos por estos números.

## Cómo se comprobó el visor

El programa lee el primer modelo del archivo mmCIF y comprueba la identidad del ligando mediante la cadena y el número de autor, el código químico y la correspondencia con el informe wwPDB. Lee los encabezados [MRC y CCP4](https://www.ccpem.ac.uk/mrc-format/mrc2014/) y transforma los puntos en ångstroms a índices de rejilla. En cristalografía tiene en cuenta los ángulos oblicuos y la repetición periódica de la celda. En criomicroscopía exige que cada punto quede dentro de la caja reconstruida.

Para cada átomo combina los ocho valores vecinos según su distancia en cada eje. Esta interpolación trilineal se programó por separado, sin usar las rutinas del visor ni las superficies que se dibujan en pantalla. En los 104 centros de criomicroscopía y 142 de rayos X, la diferencia máxima con los valores normalizados del visor fue 0,00001981. El centro más cercano a un umbral estaba a 0,004433 de él. El redondeo de la exportación no cambió ningún resultado.

La revisión comprueba el muestreo, los umbrales y los recuentos. No repite la reconstrucción experimental de los mapas ni el ajuste atómico de los autores.

## Repetir la verificación

Descomprimí [Moléculas y mapas](../Evidencia/Moleculas%20y%20mapas.zip) y entrá en la carpeta `verificacion`. La [tabla de los once casos](../Evidencia/Estructuras%20y%20mapas.csv) incluye los identificadores y el estudio de cada intervención.

El programa usa Python 3.10 o posterior y su biblioteca estándar. Puede ejecutarse sin conexión.

- `python verificar_senales.py` repite los recuentos con `testigos.json`. Este archivo incluye la posición de cada centro, los índices de sus ocho vecinos, sus intensidades originales, la geometría de la rejilla y los valores de referencia. La versión breve reutiliza la media y la desviación guardadas para cada mapa de rayos X.
- `python verificar_senales.py --originales CIF INFORMES MAPAS` permite indicar las carpetas que contienen los 38 archivos originales. Vuelve a leer las coordenadas, los informes, los mapas y los metadatos. Recalcula la media y la desviación sobre cada celda cristalina completa, y comprueba las huellas SHA-256 y todos los valores guardados.
- `python verificar_senales.py --descargar` recupera esos originales públicos en la carpeta local `originales` y ejecuta la misma comparación. La descarga ocupa unos 426 MB. Si el repositorio ha actualizado un fichero, se detiene ante la diferencia para evitar mezclar versiones.
- `--comparar ../moleculas/auditoria.json` es opcional. Añade el contraste de cada valor y cada decisión de umbral con la exportación del visor. El archivo debe contener la auditoría completa de las once estructuras.

Los enlaces de los mapas, los ficheros de coordenadas y los informes se encuentran en `testigos.json`. Se conservan los identificadores y las referencias de las fuentes. [Política del PDB](https://www.rcsb.org/pages/policies) y [archivo EMDB](https://www.ebi.ac.uk/emdb/faq).
