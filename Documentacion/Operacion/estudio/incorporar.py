"""Traer las dos tablas de grupo y el ensayo de calibración al panel de Unreal."""
import sys,hashlib,csv
from pathlib import Path
m=Path(__file__).resolve().parent
b=m.parents[1]/'Puente24'
if (m.parent/'calibracion').is_dir():
    base=m.parent/'calibracion'
    motor=m.parents[2]/'Source/BodyDesign'
else:
    base=b/'calibracion'
    motor=b/'motor'
def leer(p):return p.read_text(encoding='utf-8-sig')
def tabla(nombre):
    with (base/nombre).open(encoding='utf-8-sig',newline='') as f:return list(csv.DictReader(f))
def eje(x):
    assert float(x)>=0. and float(x)<500
    return str(x)
def cabecera():
    viejo=leer(base/'AstraCircuitoPuente_base.h')
    actual=leer((motor if (motor/'AstraCircuitoPuente.h').exists() else b/'circuito')/'AstraCircuitoPuente.h')
    assert viejo[:viejo.index('inline Serie Resolver(')].strip()==actual[:actual.index('// Tres condiciones de contorno')].strip()
    inc=leer(base/'CircuitoEnsayo.h').replace('AstraCircuitoPuente_base.h','AstraCircuitoPuente.h').replace('EnsayoTTFM','AstraPulsoCalibrado')
    assert inc.count('inline SerieEnsayo Simular(')==1
    inc=inc.replace('// Generado por preparar.py. Exclusivo del ensayo con resúmenes publicados.', '// Regenerar desde Documentacion/Operacion/estudio/incorporar.py. Conservar las reglas del ensayo original.')
    grupos={r['serie']:r for r in tabla('datos_ajuste.csv')+tabla('datos_externos.csv')}
    p={r['modelo']:r for r in tabla('parametros.csv')}
    pares=[grupos[n]for n in ('halfwerk_ocluida','halfwerk_abierta','leviner_request')]
    assert all(r['estadistico']=='mediana'and r['injerto']=='LIMA-LAD'and r['tecnica']=='OPCAB'for r in pares)
    assert [r['DF_estadistico']for r in pares]==['media','media','mediana']
    inc+="""
namespace AstraPulsoCalibrado {
// Los grupos solo informan los resúmenes indicados en las tablas.
// El número de observaciones de fracción diastólica puede cambiar.
struct Grupo {
    int Total,ConFraccion;
    double Q,Q1,Q3,PIObs,PI1,PI3,DF,DF1,DF3,Desvio;
    bool MediaDF;
};
inline constexpr Grupo Grupos[3]={
"""
    for r in pares:
        inc+='    {'+', '.join(eje(r[k]or'0')for k in ['n','DF_n','Q_mL_min','Q_p25','Q_p75','PI_adim','PI_p25','PI_p75','DF_pct','DF_p25','DF_p75','DF_DE'])+', '+str(r['DF_estadistico']=='media').lower()+'},\n'
    inc+='};\nstruct Caso {double PAM,FC,Puente,Nativa;bool Transmural;};\ninline constexpr Caso Variantes[3]={\n'
    for id_,n in enumerate(('condiciones','ajuste','transmural')):
        r=p[n]
        assert int(r['PAM_mmHg'])==66 and int(r['FC_lpm'])==63 and float(r['factor_VI'])==1.
        assert int(r['transmural'])==(id_==2)
        inc+='    {'+', '.join(eje(r[k])for k in ['PAM_mmHg','FC_lpm','puente_rel','nativa_abierta_rel'])+', '+str(id_==2).lower()+'},\n'
    return inc+'};\n} // AstraPulsoCalibrado\n'
if __name__=='__main__':
    f=motor/'AstraPulsoCalibrado.h'
    contenido=cabecera()
    if '--generar'in sys.argv:f.write_text(contenido,encoding='utf-8',newline='\n')
    assert leer(f)==contenido,f
    print('El ensayo de la sala coincide con el circuito de contraste y los tres grupos de mediciones.')

