"""Completar bibliografía cruzada después de regenerar guiones y antes de armar_atlas e indice_atlas."""
from pathlib import Path
import json
raiz=Path(__file__).resolve().parents[1]
base=raiz/'Guiones/atlas'
apoyos=[
 (['p_saco'],['Salditt, Frohn y cols. · Control CTR2, Zenodo 3892637 · CC BY 4.0','https://zenodo.org/records/3892637']),
 (['p_saco'],['Reichardt y cols. · Microtomografía por contraste de fase · Apéndice 3','https://elifesciences.org/articles/60408']),
 (['p_espira'],['ATS y ERS · Estandarización de la espirometría, 2019','https://pmc.ncbi.nlm.nih.gov/articles/PMC6794117/']),
 (['p_hematie'],['RCSB PDB · Oxihemoglobina humana 2DN1, difracción a 1,25 Å','https://www.rcsb.org/structure/2DN1']),
 (['p_hematie'],['Park y cols. · Estructuras de la hemoglobina humana, 2006','https://pubmed.ncbi.nlm.nih.gov/16765986/']),
 (['p_hematie'],['NCBI · Ensamblaje tetramérico con cuatro moléculas de oxígeno','https://www.ncbi.nlm.nih.gov/Structure/pdb/2DN1']),
 (['p_saco','p_barrera','p_micro'],['Knudsen y Ochs · Mecánica alveolar y surfactante','https://pmc.ncbi.nlm.nih.gov/articles/PMC6267411/']),
 (['p_edema','p_recuperacion'],['MSD · Edema pulmonar y presión de llenado','https://www.msdmanuals.com/es/professional/trastornos-cardiovasculares/insuficiencia-card%C3%ADaca/edema-pulmonar']),
 (['p_virus','p_bronquio'],['Anatomía, fisiología e inflamación de la vía aérea','https://pmc.ncbi.nlm.nih.gov/articles/PMC7122617/']),
 (['p_hematie','m_anemia','r_anemia','c_fick'],['Transporte y oxigenación tisular','https://pmc.ncbi.nlm.nih.gov/articles/PMC3261580/']),
 (['r_micropuncion','r_inulina'],['Histología de la nefrona · NCBI','https://www.ncbi.nlm.nih.gov/books/NBK554411/']),
 (['r_proteina','r_acido'],['Acidosis y enfermedad renal crónica','https://pmc.ncbi.nlm.nih.gov/articles/PMC5757582/']),
 (['p_malpighi'],['Capilares y alvéolos en Malpighi','https://pubmed.ncbi.nlm.nih.gov/23377345/'])
]
for a in base.glob('*.json'):
    l=json.loads(a.read_text(encoding='utf-8-sig'))
    if not isinstance(l,list):continue
    tocado=False
    for cap in l:
        for ids,fuente in apoyos:
            if cap['id'] in ids and fuente[1] not in (f[1] for f in cap['fuentes']):
                cap['fuentes'].append(fuente);tocado=True
    if tocado:a.write_text(json.dumps(l,ensure_ascii=False,indent=1),'utf8')
p=raiz/'Content/Datos/Astra/placas/creditos.json'
l=json.loads(p.read_text('utf8'))
if not any(k['id']=='podocito' for k in l):
    l.append(dict(id='podocito',autor='Cunanan, Zhang, Peired y Barua · 2025 · CC BY 4.0',url='https://doi.org/10.3389/fcell.2025.1564847',licencia='https://creativecommons.org/licenses/by/4.0/'))
    p.write_text(json.dumps(l,ensure_ascii=False,indent=1),'utf8')

