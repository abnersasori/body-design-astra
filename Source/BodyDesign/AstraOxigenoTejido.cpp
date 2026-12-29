#include "AstraOxigenoPaso.h"
#include "AstraOxigenoFormas.h"
#include "AstraPanelParalelo.h"
#include "AstraCamaraDeEstudio.h"

void AstraGastrico(FAstraAtlas& A);

void FAstraViajeOxigeno::Interpretar(FAstraAtlas& a,FAstraParalelo& d,const FString& clave,double indice,double tam,double brillo){
    using namespace AstraCapaCelular;
    auto& e=a.E;
    const int o=d.Valor(TEXT("pasoO2"));
    const double k=Ajuste>=0.?Ajuste:U;
    e.Id=clave;e.Frase=FMath::Max(0,int(indice)-1);
    e.Fase=FMath::Min(.999999,k);e.U=FMath::Clamp((e.Frase+e.Fase)/7.,.0,1.);
    e.T=Reloj;
    e.Flujo.Latido=Fr(T*.27);
    const double lat=e.Flujo.Latido;
    e.Flujo.Calcio=.12+1.22*AnimarEntre(.17,.29,lat)*(1.-AnimarEntre(.46,.84,lat));
    e.Flujo.Hb=o==141?10.:15.;
    e.Flujo.Isquemia=o==75?.88:.0;
    e.Flujo.Linfa=o==132||o==133?.23:1.;
    if(o>=108&&o<=112){e.Flujo.Glicemia=153.;e.Flujo.Insulina=.74;}
    if(o==89)e.Flujo.Tiroidea=1.84;
    if(clave.StartsWith(TEXT("c_")))AstraCardio(e);
    else if(clave.StartsWith(TEXT("n_")))AstraNeuro(e);
    else if(clave.StartsWith(TEXT("m_")))AstraMusculo(e);
    else if(clave.StartsWith(TEXT("r_"))){a.TC.Abrir();a.Renal();}
    else if(clave==TEXT("v_digestivo_acido")||clave==TEXT("v_digestivo_reflujo")){
        a.TC.Abrir();AstraGastrico(a);
    }else if(clave.StartsWith(TEXT("v_")))AstraVisceras(e);
    if(!e.Piel[0].V.Num()&&!e.Piel[1].V.Num()){
        e.Inicia();Organos(a,d,false);return;
    }
    const double dist=e.DistanciaCam*(tam>0.?tam:1.);
    const double pulso=.984+.016*C(k*Tau);
    const double giro=4.*S(.165*Reloj);
    Localizar(a,d,e.CentroCam,.552*dist*pulso,.332*dist*pulso,e.YawCam+giro,e.PitchCam);
    const FString t=d.Texto(TEXT("fase")),guia=d.Texto(TEXT("guia"));
    const FString titulo=Titulo.IsEmpty()?guia:Titulo;
    auto nivel=t==TEXT("estudio")?TEXT("MÉTODO    /    MODELO"):t==TEXT("problema")?TEXT("ALTERACIÓN   /   CORTE"):
        t==TEXT("farmaco")?TEXT("DIANA    /    MODELO"):TEXT("FUNCIÓN   /   ESQUEMA");
    Fuente=clave==TEXT("v_reproductor_ovario")?TEXT("Visible Human    ·    Ciclo ilustrado"):o==140?TEXT("TC s0667    ·    Señal de resonancia ilustrada"):TEXT("Recreación 3D    ·    Tamaños y tiempos ilustrativos");
    Dibujo(a,d,titulo,nivel,brillo);
}
void FAstraViajeOxigeno::Tejido(FAstraAtlas& a,FAstraParalelo& d,int o){
    using namespace AstraHistologiaO2;
    Titulo.Reset();
    auto plano=[&](const TCHAR* nombre,const TCHAR* id,int i,double tam=1.){
        Titulo=nombre;Interpretar(a,d,id,i,tam,1.09);
    };
    // Las ramas de cada territorio tienen una escala de entrada y una segunda
    // ruta de lectura. La TC puede activarse independientemente del instrumento.
    switch(o){
    case 62:case 63:case 66:case 68:case 69:
    case 104:case 170:case 171:case 173:case 175:
        Perfusion(*this,a,d,o==62?63:o);break;
    case 64:plano(TEXT("Contracción y relajación"),TEXT("c_calcio"),15);break;
    case 65:case 67:plano(TEXT("El paso de agua marcada"),TEXT("c_pet"),3);break;
    case 70:case 71:case 72:plano(TEXT("La neurona recupera sus gradientes"),TEXT("m_cerebro"),o==72?5:4);break;
    case 73:plano(TEXT("Riego y consumo en la corteza"),TEXT("m_pet"),7);break;
    case 74:plano(TEXT("Oxígeno y actividad cerebral"),TEXT("m_cerebro"),5);break;
    case 75:case 77:plano(TEXT("Respuesta de la neurona"),TEXT("m_ictus"),3);break;
    case 76:case 105:case 126:case 172:Lector(*this,a,d,o);break;
    case 78:case 79:case 80:case 81:case 85:Coroides(*this,a,d,o==78||o==85?79:o);break;
    case 82:case 84:plano(TEXT("Líquido en la retina"),TEXT("n_ojo_edema"),o==82?3:5);break;
    case 83:plano(TEXT("Cómo un eco de luz da profundidad"),TEXT("n_ojo_oct"),3);break;
    case 86:case 87:case 88:case 89:case 91:case 92:
        plano(TEXT("Folículo de la tiroides"),TEXT("v_endocrino_foliculo"),o==87?3:o==89?6:4);break;
    case 90:plano(TEXT("Lectura de la captación tiroidea"),TEXT("v_endocrino_yodo"),5);break;
    case 93:case 94:case 95:case 98:case 99:
        plano(TEXT("Secreción de ácido"),TEXT("v_digestivo_acido"),5);break;
    case 96:case 97:plano(TEXT("Corte de la mucosa gástrica"),TEXT("v_digestivo_acido"),14);break;
    case 100:case 101:Vellosidad(*this,a,d,o);break;
    case 102:case 103:case 106:plano(TEXT("Dos caras de un enterocito"),TEXT("v_digestivo_absorcion"),o==102?3:o==103?5:6);break;
    case 107:case 108:case 109:case 110:case 112:case 113:
        plano(TEXT("Señal de la célula beta"),TEXT("v_digestivo_pancreas"),o==112?3:FMath::Clamp(o-106,2,5));break;
    case 111:plano(TEXT("Respuesta en dos tiempos"),TEXT("v_digestivo_pinza"),1);break;
    case 114:case 115:case 116:case 117:case 118:case 119:Pulpa(*this,a,d,o==114||o==119?115:o);break;
    case 120:case 121:case 122:case 123:case 124:case 127:
        plano(TEXT("Del sinusoide al hepatocito"),TEXT("m_hepatico"),o==123?5:o==124?6:2);break;
    case 125:plano(TEXT("Derivación de la sangre portal"),TEXT("m_encefalo"),2);break;
    case 128:case 129:case 134:plano(TEXT("De líquido intersticial a linfa"),TEXT("v_linfa_flujo"),o==128?2:4);break;
    case 130:case 131:plano(TEXT("Dentro del ganglio"),TEXT("v_linfa_ganglio"),o==130?1:2);break;
    case 132:case 133:plano(TEXT("Dos territorios de drenaje"),TEXT("v_linfa_edema"),o==132?2:4);break;
    case 135:case 136:plano(TEXT("La primera red capilar"),TEXT("r_glomerulo"),2);break;
    case 137:plano(TEXT("Dos redes en serie"),TEXT("r_nefrona"),3);break;
    case 138:plano(TEXT("Túbulo proximal"),TEXT("r_proximal"),7);break;
    case 139:plano(TEXT("Rama ascendente gruesa"),TEXT("r_asa"),3);break;
    case 140:plano(TEXT("Señal en la médula renal"),TEXT("r_bold"),2);break;
    case 141:case 142:plano(TEXT("Riñón y producción de eritrocitos"),TEXT("r_anemia"),3);break;
    case 143:case 144:case 145:case 146:case 149:
        plano(TEXT("De la dermis a la superficie"),TEXT("n_piel_barrera"),o==146?2:o==145?3:1);break;
    case 147:plano(TEXT("La sangre transporta calor"),TEXT("n_piel_calor"),3);break;
    case 148:plano(TEXT("Perfusión de la superficie"),TEXT("n_piel_doppler"),3);break;
    case 150:case 151:case 152:case 153:case 154:case 155:case 158:case 159:case 160:
        Esteroide(*this,a,d,o==150||o==154?151:o);break;
    case 156:case 157:case 161:plano(TEXT("Vascularización del cuerpo lúteo"),TEXT("v_reproductor_ovario"),5);break;
    case 162:case 163:case 164:case 165:case 166:case 167:case 168:Colageno(*this,a,d,o);break;
    case 169:case 174:plano(TEXT("Compresión muscular y retorno"),TEXT("m_bomba"),2);break;
    default:Organos(a,d,false);break;
    }
}



void FAstraViajeOxigeno::Medicion(FAstraAtlas& a,FAstraParalelo& d,int o,int b){
    using namespace AstraLienzoParalelo;
    switch(o){
    case 67:Registro(TEXT("Agua con trazador"),TEXT("H₂¹⁵O"),TEXT("tomografía por emisión de positrones"),
        TEXT("Cada imagen informa sobre la distribución del agua marcada. La secuencia temporal permite estimar perfusión."));break;
    case 72:Registro(TEXT("Por cada ATP hidrolizado"),TEXT("3 Na⁺"),TEXT("salen y 2 K⁺ entran"),
        TEXT("La bomba recupera los gradientes necesarios para que la neurona pueda responder otra vez."));break;
    case 73:Registro(TEXT("Corteza sensorial   ·   9 personas"),TEXT("+29 %"),TEXT("en el flujo local"),
        TEXT("El consumo de oxígeno aumentó un 5 %. Fox y Raichle compararon cada magnitud con su valor de reposo."));break;
    case 74:Registro(TEXT("Señal sensible a la desoxihemoglobina"),TEXT("BOLD"),TEXT("resonancia funcional"),
        TEXT("Puede cambiar la señal cuando varía el reparto entre aporte y utilización del oxígeno. El contexto ayuda a interpretarla."));break;
    case 76:case 105:Registro(TEXT("Lectura en dos pasos"),TEXT("Vaso"),TEXT("y tejido que irriga"),
        o==76?TEXT("La angiografía localiza la interrupción. La difusión permite examinar el movimiento del agua en el tejido."):
        TEXT("En la angiotomografía se sigue el contraste y se compara el realce de la pared entre dos territorios."));break;
    case 83:Registro(TEXT("Tomografía de coherencia óptica"),TEXT("OCT"),TEXT("diferencia de caminos"),
        TEXT("La interferencia entre la luz de referencia y la del tejido permite localizar interfaces a distintas profundidades."));break;
    case 95:Registro(TEXT("Secreción de ácido en glándulas aisladas"),TEXT("ATP"),TEXT("experimento en conejo"),
        TEXT("Al detener la respiración se perdió la secreción. La recuperación parcial con ATP ayudó a identificar un paso que requería energía."));break;
    case 102:Registro(TEXT("Por cada molécula de glucosa"),TEXT("2 Na⁺"),TEXT("acompañan al azúcar"),
        TEXT("El gradiente de sodio aporta la energía para la entrada. Una segunda proteína sostiene ese gradiente en la cara opuesta."));break;
    case 111:Registro(TEXT("Pinza hiperglucémica   ·   1979"),TEXT("Insulina"),TEXT("respuesta en dos fases"),
        TEXT("Primero se mantenía elevada la glucosa del plasma. Las medidas repetidas de insulina revelaban el curso de la respuesta."));break;
    case 117:Registro(TEXT("Apertura del hemo"),TEXT("3 O₂"),TEXT("por hemo"),
        TEXT("Además de oxígeno se necesitan electrones. Se forman biliverdina y monóxido de carbono y se libera el hierro."));break;
    case 120:case 121:case 122:{
        const double portal=o!=121&&Ajuste>=0.?Ajuste*16.+2.:10.;
        const double arterial=o==121&&Ajuste>=0.?Ajuste*8.+1.:4.;
        const double oxPorta=portal*14.,oxArteria=arterial*20.;
        TieneRegla=true;ValorRegla=o==121?(arterial-1.)/8.:(portal-2.)/16.;
        Registro(o==120?TEXT("Aporte de la vena porta"):o==121?TEXT("Aporte de la arteria hepática"):TEXT("Aporte total al hígado"),
            Num(o==120?oxPorta:o==121?oxArteria:oxPorta+oxArteria,1),TEXT("mL O₂/min"),
            o==122?Num(oxPorta,1)+TEXT(" por la porta + ")+Num(oxArteria,1)+TEXT(" por la arteria. La concentración y el caudal determinan el aporte."):
            Num(o==120?portal:arterial,1)+TEXT(" dL de sangre/min × ")+Num(o==120?14.:20.,1)+TEXT(" mL O₂/dL. Valores del ejemplo didáctico."));
        break;
    }
    case 124:Registro(TEXT("Producto que llega al riñón"),TEXT("Urea"),TEXT("transporte de nitrógeno"),
        TEXT("El hígado convierte nitrógeno en urea con gasto de ATP. La urea circula y una parte se elimina en la orina."));break;
    case 133:Registro(TEXT("Linfogammagrafía"),TEXT("Llegada"),TEXT("del trazador"),
        TEXT("Se comparan regiones en el mismo instante. El retraso del trazador aporta información sobre el drenaje."));break;
    case 139:Registro(TEXT("Diana de la furosemida"),TEXT("NKCC2"),TEXT("Na⁺, K⁺ y 2 Cl⁻"),
        TEXT("Al disminuir el transporte se modifica la demanda local de energía. La siguiente vista compara señales de resonancia."));break;
    case 140:Registro(TEXT("Resonancia de la médula renal"),TEXT("BOLD"),TEXT("cambio tras furosemida"),
        TEXT("Prasad y colaboradores observaron una respuesta compatible con mejor oxigenación. Importan tanto el riego como el consumo."));break;
    case 146:Registro(TEXT("Estudio en antebrazo humano"),TEXT("Difusión"),TEXT("desde el aire"),
        TEXT("La entrada desde el exterior contribuye al aporte superficial. La zona corporal y las condiciones cambian el resultado."));break;
    case 153:Registro(TEXT("Primer producto esteroideo"),TEXT("Pregnenolona"),TEXT("CYP11A1"),
        TEXT("La enzima usa oxígeno y electrones para modificar la cadena lateral del colesterol en etapas."));break;
    case 165:Registro(TEXT("Modificación de una prolina"),TEXT("Grupo OH"),TEXT("hidroxilación"),
        TEXT("La prolina modificada contribuye a estabilizar la triple hélice. La reacción requiere oxígeno y una enzima que contiene hierro."));break;
    default:break;
    }
}
