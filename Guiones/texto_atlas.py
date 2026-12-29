"""Separa la grafía técnica visible de la pronunciación escrita para la voz de español."""
import re
_reglas=[
 ('glut cuatro','GLUT4'),('pe hache','pH'),('efe de ge','FDG'),('haz de Jis','haz de His'),
 ('ene a de hache','NADH'),('ene a de positivo','NAD+'),('ene a de','NAD'),
 ('a te pe','ATP'),('ge te pe','GTP'),('a de pe','ADP'),('efe a de','FAD'),
 ('coenzima cu','coenzima Q'),('citocromo ce','citocromo c'),
 ('rayos equis','rayos X'),('erre dos estrella','R2*'),
 ('onda pe','onda P'),('onda te','onda T'),('cu, erre, ese, refleja','QRS refleja'),
 ('flér','FLAIR'),('te uno con contraste','T1 con contraste'),
 ('alfa cetoglutarato','alfa-cetoglutarato'),
 ('acetil coenzima A','acetil-CoA'),('succinil coenzima A','succinil-CoA')
]
def presentar(texto):
    for patron,valor in _reglas:
        texto=re.sub(r'\b'+re.escape(patron)+r'\b',valor,texto,flags=re.I)
    return texto[0].upper()+texto[1:] if texto else texto

