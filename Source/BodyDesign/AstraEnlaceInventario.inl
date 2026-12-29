// Incluir una sola vez al final de AstraInventario.cpp, después de AstraFormas::Leer.
// La definición privada de FAstraInventario solo está disponible en ese archivo.
namespace AstraEnlaceRedDetalle
{
    int32 PiezaActiva(const FAstraAtlas& A)
    {
        if(A.Panel!=TEXT("piezas") || !A.Inventario)return INDEX_NONE;
        const int32 Comparada=A.Inventario->Formas.Corte().Id;
        return Comparada!=INDEX_NONE ? Comparada : (A.Inventario->Pieza() ? A.Inventario->Activa : INDEX_NONE);
    }
}
