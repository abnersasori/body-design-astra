#pragma once

// P_cam = R * P_marca + T. R por filas, T en lados del cuadrado negro.
// Cámara X derecha, Y abajo y Z al fondo. Marca X derecha, Y arriba y Z hacia el lector.
struct FAstraPostura
{
    double R[9]{}, T[3]{}, XY[8]{}, Error=0., Ancho=0.;
};

// BGRA8 contiguo sin espejo, fila superior primero. Focal en píxeles del mismo fotograma.
// XY sigue las cuatro esquinas del impreso (SI, SD, ID, II), incluso si la hoja gira.
// Error es el RMS de reproyección en píxeles. Ancho es la media de los cuatro lados.
// La postura de salida queda a cero si no se obtiene una lectura única y válida.
bool AstraLocalizar(const unsigned char* BGRA, int W, int H, double focalPx, FAstraPostura& salida);

// Rellena W*H*4 bytes con un escenario sintético. Tiempo en segundos.
void AstraEnsayo(unsigned char* BGRA, int W, int H, double focalPx, double tiempo);
