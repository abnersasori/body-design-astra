"""Genera una versión de ensayo, a partir de una copia inmutable del circuito docente."""
from pathlib import Path
from hashlib import sha256

AQUI = Path(__file__).resolve().parent
ORIGEN = AQUI / 'AstraCircuitoPuente_base.h'
SALIDA = AQUI / 'CircuitoEnsayo.h'
HUELLA_LF = '6979149be2e3c2592e58fdf23b3ce337c60dcd5822a8e0f4b85d74d345d3536b'


def generar():
    contenido = ORIGEN.read_bytes().replace(b'\r\n', b'\n')
    if sha256(contenido).hexdigest() != HUELLA_LF:
        raise RuntimeError("Cambió la copia del modelo. Revisar las adaptaciones antes de continuar.")
    base = contenido.decode('utf-8-sig').replace('\r\n', '\n')
    cuerpo = base[base.index('inline Serie Resolver('):base.index('} // AstraCircuitoPuente')]
    cambios = [
        ('inline Serie Resolver(Entrada E={})', 'inline SerieEnsayo Simular(Entrada E, Condiciones C={})'),
        ('    Serie S{};', '''    SerieEnsayo S{};
    S.FactorTiempo=75./C.Frecuencia;
    const double dtIntegracion=SemiPaso*S.FactorTiempo;
    const double Escala=C.PAM/95.;'''),
        ('M.T=I*Paso;', 'M.T=I*Paso*S.FactorTiempo;'),
        ('M.Aorta=Base[I].Aorta*Normalizar;', 'M.Aorta=Base[I].Aorta*Normalizar*Escala;'),
        ('se retrasa 14 ms y se amortigua.', 'conserva el desfase de 3,5 muestras y se amortigua.'),
        ('Compresion*Base[I].VI)', 'Compresion*Base[I].VI*Escala*C.FactorVI)'),
        ('1.+SemiPaso*Ge', '1.+dtIntegracion*Ge'),
        ('X+SemiPaso*(', 'X+dtIntegracion*('),
        ('+Aporte[J]);', '+Aporte[J])+(C.Transmural?S.P[J].Externa-S.P[I].Externa:0.);'),
        ('60*C*dX/dt = QLecho - QSalida.', '60*C*d(X-E)/dt = QLecho - QSalida.\n    // E es la presión externa en el ensayo transmural y cero en el original.'),
        ('for(int K=0;K<48;++K)', '''if(C.Transmural)
        {
            // En el modelo transmural la compresión también puede expulsar volumen.
            double Margen=0.;
            for(const auto& M:S.P) Margen=std::fmax(Margen,M.Externa);
            Inf=-Margen;
            Sup+=Margen;
        }
        for(int K=0;K<48;++K)'''),
        ('(B+SemiPaso*Gv*Ext)/(Den+SemiPaso*Gv)', '(B+dtIntegracion*Gv*Ext)/(Den+dtIntegracion*Gv)'),
        ('pasos de 4 ms.', 'pasos del reloj adaptado.'),
    ]
    for antes, despues in cambios:
        if cuerpo.count(antes) != 1:
            raise RuntimeError(f'No se reconoce la versión original en {antes}')
        cuerpo = cuerpo.replace(antes, despues)
    cabecera = '''#pragma once
// Generado por preparar.py. Exclusivo del ensayo con resúmenes publicados.
#include "AstraCircuitoPuente_base.h"

namespace EnsayoTTFM
{
using namespace AstraCircuitoPuente;
struct Condiciones
{
    double PAM=95.,Frecuencia=75.,FactorVI=1.;
    bool Transmural=false;
};
struct SerieEnsayo : Serie
{
    double FactorTiempo=1.;
    Muestra En(double Segundos) const
    {
        Muestra M=Serie::En(Segundos/FactorTiempo);
        M.T*=FactorTiempo;
        return M;
    }
};

'''
    SALIDA.write_bytes((cabecera+cuerpo+'} // EnsayoTTFM\n').encode('utf-8'))


if __name__ == "__main__":
    generar()
