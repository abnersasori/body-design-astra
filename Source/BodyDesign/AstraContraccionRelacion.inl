// Dos lecturas breves de la misma escena. En la grabación ocupan el lugar de los
// controles. Durante la exploración sirven para interpretar el cambio de fase.
struct FRelacionFibra
{
    FString Inicio;
    FString Final;
};
static FRelacionFibra RelacionFibra(const FVisor& a)
{
    const FValores& m=a.M;
    const int n=m.Paso;
    if(EsFick(n)){
        const FFick& f=m.Sangre;
        return {TEXT("Flujo de sangre   ")+Num(f.Sangre,0)+TEXT(" mL/min"),TEXT("Uso local   ")+Num(f.Uso())+TEXT(" mL O₂/min")};
    }
    if(EsPCr(n)){
        const FReserva& r=m.PCr;
        return {Entero(r.Oxigeno[r.Condicion])+TEXT(" % de oxígeno inspirado"),TEXT("Constante de tiempo   ")+Num(r.Media())+TEXT(" s")};
    }
    if(EsLongitud(n)){
        return {TEXT("De disco a disco   ")+Num(m.Fibra.Largo,2)+TEXT(" µm"),TEXT("Filamento grueso   1,60 µm")};
    }
    switch(n){
    case 3:return {TEXT("Movimiento en ambos sentidos"),m.A==m.B?TEXT("Flujo neto nulo"):
        m.A>m.B?TEXT("Entrada neta de oxígeno"):TEXT("Salida neta de oxígeno")};
    case 4:return {TEXT("Señal de mioglobina sin O₂"),TEXT("Estimación del O₂ intracelular")};
    case 5:return {TEXT("ATP y agua"),TEXT("ADP y fosfato inorgánico")};
    case 6:return {TEXT("Intensidad y duración"),TEXT("Uso de grasas y glucosa")};
    case 7:return {TEXT("GLUT4 en la superficie"),TEXT("Paso de glucosa a la fibra")};
    case 8:return {TEXT("Glucosa y ATP"),TEXT("Glucosa 6-fosfato y ADP")};
    case 146:return {TEXT("Voltaje en la terminal nerviosa"),TEXT("Calcio dentro del terminal")};
    case 147:return {TEXT("Acetilcolina liberada"),TEXT("Apertura del receptor")};
    case 148:return {TEXT("Corriente en la placa motora"),m.B>=.5?TEXT("Impulso en la fibra"):TEXT("Señal local")};
    case 149:return {TEXT("Cambio de voltaje en la fibra"),TEXT("Activación del sensor")};
    case 150:return {TEXT("Apertura del canal RyR1"),TEXT("Más calcio en el citosol")};
    case 151:return {TEXT("Calcio libre y aequorina"),TEXT("Luz detectada en el tiempo")};
    case 152:return {TEXT("Calcio en la troponina C"),TEXT("Sitios de actina accesibles")};
    case 154:return {TEXT("ATP en el bolsillo de la cabeza"),TEXT("Separación de la actina")};
    case 155:return {TEXT("ADP y fosfato unidos"),TEXT("Palanca preparada")};
    case 156:return {TEXT("Unión a la actina"),TEXT("Fuerza sobre el filamento")};
    case 160:return {TEXT("Muchas cabezas activas"),TEXT("Tensión sostenida")};
    case 161:return {TEXT("Calcio citosólico y ATP"),TEXT("Calcio de vuelta en el retículo")};
    case 162:return {TEXT("Menos calcio en la troponina"),TEXT("Descenso de la tensión")};
    case 163:return {TEXT("Fosfocreatina y ADP"),TEXT("ATP y creatina")};
    case 164:return {TEXT("Mayor utilización de ATP"),TEXT("Reserva de PCr reducida")};
    case 165:return {TEXT("Menor disponibilidad de O₂"),TEXT("Puede faltar ATP respiratorio")};
    case 166:return {TEXT("Se oxida menos NADH"),TEXT("Queda menos NAD⁺ disponible")};
    case 167:return m.Condicion?FRelacionFibra{TEXT("Lactato y NAD⁺"),TEXT("Piruvato y NADH")}:
        FRelacionFibra{TEXT("Piruvato y NADH"),TEXT("Lactato y NAD⁺")};
    case 168:return {TEXT("ATP y creatina"),TEXT("Reserva de PCr recuperada")};
    case 173:return {TEXT("Capacidad respiratoria reducida"),TEXT("Fatiga durante el esfuerzo")};
    case 174:return {TEXT("40 personas con miopatía"),TEXT("Menor extracción media")};
    case 176:return {TEXT("Síntesis insuficiente de Q10"),TEXT("Menos portadores disponibles")};
    case 177:return {TEXT("Deficiencia primaria confirmada"),TEXT("Valoración individual")};
    case 178:return {TEXT("89 informes evaluables"),TEXT("24 con mejoría parcial")};
    case 179:return {TEXT("Causa y sistemas comprometidos"),TEXT("Apoyo según la función")};
    default:return {TEXT(""),TEXT("")};
    }
}
