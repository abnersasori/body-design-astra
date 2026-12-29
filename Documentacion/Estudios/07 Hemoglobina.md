# Dentro del glóbulo rojo

**Anatomy Astra · Pulmón · Un capilar a 200 aumentos**

Al llegar a la hemoglobina, la vista cambia de escala. La referencia de doscientos aumentos pertenece al recorrido por el capilar. La **barra blanca de la vista molecular representa 5 Å**, equivalentes a medio nanómetro, en el plano de enfoque. Acercar la cámara permite pasar de las cuatro cadenas de la proteína a uno de sus átomos de hierro.

## Cómo leer el acercamiento

1. Las cintas azules muestran las dos cadenas alfa y las rosadas, las dos beta. Cada cadena contiene un grupo hemo. Al ocultarse las cintas se distinguen cuatro sitios de unión sin cambiar sus posiciones relativas.
2. En el primer plano de la cadena alfa 1, el hierro aparece en dorado y la molécula de oxígeno en turquesa. El hierro se coordina con cuatro nitrógenos del anillo, con la histidina 87 de la proteína y con uno de los dos átomos del oxígeno molecular. La histidina 58, al otro lado del sitio, contribuye a estabilizar el ligando. [Park y colaboradores, Journal of Molecular Biology, 2006](https://pubmed.ncbi.nlm.nih.gov/16765986/).
3. Al alejarse la cámara, compará los **cuatro sitios ocupados del cristal** con la **saturación arterial** de la simulación. El primer dato describe la molécula representada. El segundo resume la proporción de sitios ocupados en una población de moléculas. Por eso pueden verse cuatro oxígenos y una saturación arterial inferior al cien por ciento en la misma imagen.

## De la difracción al modelo

S.-Y. Park, T. Yokoyama, N. Shibayama, Y. Shiro y J. R. H. Tame publicaron el modelo cristalográfico de oxihemoglobina humana [2DN1 en el Protein Data Bank](https://www.rcsb.org/structure/2DN1). La difracción de rayos X permitió ajustar un modelo de posiciones atómicas a una resolución comunicada de 1,25 Å. El [ensamblaje biológico descrito por los autores](https://www.ncbi.nlm.nih.gov/Structure/pdb/2DN1) es un tetrámero con dos cadenas alfa, dos beta y cuatro moléculas de oxígeno. Los archivos de coordenadas del PDB se distribuyen bajo [CC0 1.0 según RCSB](https://www.rcsb.org/pages/usage-policy).

| Subunidades | Distancia Fe–O del ligando | Distancia del hierro al nitrógeno de la histidina proximal |
|---|---:|---:|
| α1 y α2 | 1,82 Å | 2,07 Å |
| β1 y β2 | 1,78 Å | 2,06 Å |

Las distancias se calcularon entre centros atómicos del modelo depositado. Las dos copias de cada cadena se relacionan mediante simetría. Los valores redondeados describen esas coordenadas y no establecen una precisión experimental de centésimas de ångström para otras moléculas.

## Cómo lo construye Anatomy Astra

El generador lee la unidad asimétrica del [PDB 2DN1](https://files.rcsb.org/download/2DN1.pdb) y sus dos transformaciones `BIOMT`. Recupera 140 posiciones de carbono alfa por cadena alfa y 145 por cadena beta. Las valinas iniciales faltan en las coordenadas de ambas cadenas y se dejan sin representar. La cinta suaviza la trayectoria de esos 570 puntos y distingue los tramos helicoidales mediante las anotaciones del depósito.

En cada sitio se conservan los 43 átomos del hemo, los dos del oxígeno y seis átomos de cada una de las dos cadenas laterales de histidina. Son **57 posiciones por sitio y 228 en total**. Para las histidinas se muestra la porción desde el carbono beta hasta el anillo. Los conectores expresan la relación espacial entre los átomos. El contacto más lejano del hierro con el segundo átomo del oxígeno en la cadena alfa se excluye como enlace directo. Cada molécula de oxígeno se representa unida por un extremo.

La aplicación transforma los ejes a la convención de Unreal, conserva las distancias relativas y modifica la cámara, la escala gráfica y las capas visibles. El tamaño de las esferas y los tubos facilita la lectura. Se omiten el solvente, las demás cadenas laterales y otros componentes ajenos al sitio mostrado. La vista utiliza una estructura estática. No calcula la cinética de asociación, la cooperatividad entre sitios ni el movimiento de átomos durante la descarga de oxígeno.

## Reproducción y control

El script de preparación requiere Python y NumPy. En la prueba se usaron Python 3.13.2 y NumPy 2.2.3. Los archivos de origen incluidos son copias de las coordenadas públicas del PDB. El verificador abre por separado el [ensamblaje biológico 1 de RCSB](https://files.rcsb.org/download/2DN1.pdb1.gz), identifica los átomos por modelo, cadena y número de serie, e invierte la transformación de los ejes. La comparación verifica los 228 centros atómicos de los sitios y los 570 puntos suavizados de la cinta. El residuo máximo fue inferior a 0,000002 Å. Esa cifra expresa el redondeo de almacenamiento y conversión entre formatos, muy distinto de la resolución de la medición.

Para repetir la prueba desde la carpeta descomprimida, ejecutá en PowerShell con el intérprete en modo normal y una carpeta de salida nueva.

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install numpy==2.2.3
.\.venv\Scripts\python.exe .\hemoglobina_atlas.py .\2DN1.pdb --salida .\resultado
.\.venv\Scripts\python.exe .\verificar_hemoglobina.py .\2DN1.pdb1.gz .\resultado\hemoglobina.bin --informe .\auditoria_local.json
```

[Informe de referencia](verificacion.json) · [Metadatos de los cuatro sitios](hemoglobina.json) · [Artículo original](https://doi.org/10.1016/j.jmb.2006.05.036)

