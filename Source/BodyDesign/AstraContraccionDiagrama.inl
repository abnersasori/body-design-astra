void FCartaFibra::Colores()const
{
    // Diagrama del material depositado. Un cambio de vista nunca se
    // interpreta como una trayectoria atómica medida.
    const auto& j=Real(M.Modelo);
    const int id=M.Modelo;
    Encabezado(FString(TEXT("PDB  "))+j.Id,j.Prueba);
    T(16.,44.,W-33.,j.Muestra,15.2,Dorado,true);
    Lp(16.,73.,W-33.,j.Pista,13.1,Claro,2);
    const double w=(W-44.)/3.;
    const TCHAR* r[]={id==109?TEXT("Mapa de densidad"):TEXT("Envolvente"),TEXT("Cadena plegada"),TEXT("Sitio ampliado")};
    for(int i=0;i<3;++i){
        const double x=16.+i*(w+6.);
        Rect(x,126.,w,3.,i==M.Capa?Agua:Borde);
        T(x,135.,w,r[i],12.,i==M.Capa?Agua:Gris,true,1);
    }
}
void FCartaFibra::Conexion()const
{
    const int paso=N();
    if(paso==148||paso==151){
        const bool voltaje=paso==148;
        const double qq=voltaje?M.Punto:FaseTriada(151,M.Punto);
        const bool dispara=M.B>=.5;
        Encabezado(voltaje?TEXT("Respuesta eléctrica"):TEXT("Destello de aequorina"),TEXT("Esquema  ·  Escala relativa"));
        const double a=22.,an=W*.612-27.,base=131.,alto=84.;
        Ln(a,base,a+an,base,Borde,1.2);
        if(voltaje)Ln(a,base-.5*alto,a+an,base-.5*alto,Dorado,1.2);
        auto senal=[&](double q){
            if(!voltaje)return PulsoCa(q);
            const double inicial=M.B*Ventana(q,.065,.329,.383,.728);
            const double local=FMath::Max(inicial,dispara?Ventana(q,.275,.394,.416,.663):0.);
            return local-(dispara?.084*Ventana(q,.655,.744,.799,1.):0.);
        };
        for(int i=0;i<92;++i){
            const double s=i/92.,t=(i+1)/92.;
            Ln(a+an*s,base-alto*senal(s),a+an*t,base-alto*senal(t),s<qq?Azul:0x466680,s<qq?2.:1.3);
        }
        Ln(a+an*qq,base+5.,a+an*qq,base-alto,Gris,1.,.44f);
        Dot(a+an*qq,base-alto*senal(qq),5.,Agua);
        T(a,143.,an,TEXT("Tiempo de la recreación"),11.4,Gris,false,1);
        const double iz=W*.656,ancho=W-iz-12.;
        if(voltaje){
            T(iz,55.,ancho,dispara?TEXT("Llega al umbral"):TEXT("Bajo el umbral"),13.7,dispara?Agua:Rosa,true);
            T(iz,86.,ancho,TEXT("Línea de umbral"),12.,Dorado,true);
            T(iz,119.,ancho,dispara?TEXT("Se propaga el impulso"):TEXT("Solo cambio local"),11.8,Gris,true);
        }else{
            T(iz,48.,ancho,TEXT("Primero"),12.,Azul,true);
            T(iz,69.,ancho,TEXT("Sale calcio del retículo"),12.1,Claro,true);
            T(iz,102.,ancho,TEXT("Después"),12.,Dorado,true);
            T(iz,123.,ancho,TEXT("La proteína emite luz"),12.1,Claro,true);
        }
        return;
    }
    const double u=M.Punto;
    if(paso==146){
        Encabezado(TEXT("Lado del axón"),TEXT("Calcio extracelular"));
        Secuencia(75.,TEXT("Llega el impulso"),TEXT("Abre el canal"),TEXT("Entra calcio"),u);
        T(16.,133.,W-32.,TEXT("La entrada de Ca²⁺ favorece la fusión de vesículas."),13.3,Agua,true,1);
    }else if(paso==147){
        Encabezado(TEXT("De una célula a otra"),TEXT("Cambio químico y eléctrico"));
        Secuencia(75.,TEXT("Vesícula"),TEXT("Acetilcolina"),TEXT("Receptor abierto"),u);
        T(16.,133.,W-32.,TEXT("El receptor es un canal activado por la unión del mensajero."),13.1,Agua,true,1);
    }else if(paso==149||paso==150){
        Encabezado(TEXT("Transmisión entre membranas"),TEXT("Músculo esquelético"));
        Secuencia(76.,TEXT("Túbulo T"),TEXT("Sensor Cav1.1"),TEXT("Canal RyR1"),paso==149?.48*u:.47+.53*u);
        T(16.,133.,W-32.,paso==149?TEXT("El voltaje cambia a lo largo de la membrana."):TEXT("El calcio del retículo llega al citosol de la fibra."),13.2,Agua,true,1);
    }else if(paso==161){
        Encabezado(TEXT("Transporte contra gradiente"),TEXT("Ciclo acoplado de SERCA"));
        Secuencia(75.,TEXT("Toma dos Ca²⁺"),TEXT("Utiliza un ATP"),TEXT("Libera el calcio"),u);
        T(16.,133.,W-32.,TEXT("Citosol    →    región de membrana    →    interior del retículo"),13.6,Agua,true,1);
    }else{
        const bool rel=paso==162;
        Encabezado(TEXT("Regulación por troponina C"),rel?TEXT("Relajación"):TEXT("Activación"));
        Secuencia(75.,rel?TEXT("Baja el calcio"):TEXT("Sube el calcio"),TEXT("Tropomiosina"),rel?TEXT("Sitios cubiertos"):TEXT("Sitios accesibles"),u);
        T(16.,133.,W-32.,rel?TEXT("Disminuye la formación de puentes de actina y miosina."):TEXT("Se facilita la unión entre la actina y las cabezas de miosina."),13.,Agua,true,1);
    }
}
void FCartaFibra::Mecanica()const
{
    if(!A.MotorDisponible){
        Encabezado(TEXT("Cambio de escala"),TEXT("Dentro del sarcómero"));
        Secuencia(75.,TEXT("Actina"),TEXT("Cabeza de miosina"),TEXT("Palanca"),M.Punto);
        T(16.,133.,W-32.,TEXT("Un ATP permite comenzar un nuevo ciclo de la cabeza."),13.,Agua,true,1);
        return;
    }
    Encabezado(TEXT("Ciclo de una cabeza de miosina"),TEXT("Avance ilustrativo"));
    const double t=FaseMotor(N(),M.Punto);
    const double ancho=W-32.;
    const TCHAR* nombre[]={TEXT("Unión de ATP"),TEXT("Preparación"),TEXT("Tirón"),TEXT("Reinicio")};
    const double bordes[]={.39,1.87,3.48,5.91,7.96};
    for(int j=0;j<4;++j){
        const double x=16.+j*ancho*.25;
        const double inc=Lim((t-bordes[j])/(bordes[j+1]-bordes[j]));
        const bool actual=t>=bordes[j]&&t<=bordes[j+1];
        Rect(x,45.,ancho*.25-3.,4.,Borde);
        Rect(x,45.,inc*(ancho*.25-3.),4.,actual?Dorado:Agua);
        T(x,55.,ancho*.25-3.,nombre[j],11.9,actual?Dorado:Gris,true,1);
    }
    // El nudo nativo aporta los datos del estado visible.
    for(int j=0;j<3&&j<A.D.Valores.Num();++j){
        const auto& dato=A.D.Valores[j];
        T(16.,85.+25.3*j,ancho*.5,dato.Clave,12.2,Gris);
        T(16.+ancho*.515,85.+25.3*j,ancho*.485,dato.Valor,12.9,Claro,true,2);
    }
}
void FCartaFibra::Trabajo()const
{
    const int paso=N();
    const double t=M.Punto;
    if(paso==6){
        Encabezado(TEXT("Intensidades estudiadas"),TEXT("Porcentaje de VO₂ máximo"));
        const TCHAR* n[]={TEXT("25 %"),TEXT("65 %"),TEXT("85 %")};
        const uint32 col[]={Azul,Agua,Dorado};
        const double ancho=(W-32.)/3.;
        for(int j=0;j<3;++j){
            const double px=16.+ancho*j;
            T(px,49.,ancho,n[j],19.,M.Condicion==j?col[j]:Tenue,true,1);
            Rect(px+9.,87.,ancho-18.,3.,M.Condicion==j?col[j]:Borde);
        }
        T(16.,116.,W-32.,M.Condicion==0?TEXT("A baja intensidad se destacan los ácidos grasos circulantes."):
            M.Condicion==1?TEXT("Con el tiempo puede variar el origen de los combustibles."):
            TEXT("Aumenta el recurso a los hidratos de carbono."),13.2,Claro,true,1);
        return;
    }
    if(paso==164){
        const double pc=1.-.762*S(t,.053,.873);
        Encabezado(TEXT("Durante el trabajo"),TEXT("Cantidades ilustrativas"));
        Valores(64.,TEXT("ATP"),TEXT("Poco cambio"),.9-.02*t,Agua);
        Valores(99.,TEXT("PCr"),TEXT("Disminuye"),pc,Dorado);
        T(16.,132.,W-32.,TEXT("Una concentración estable puede coexistir con un recambio rápido."),12.5,Claro,true);
        return;
    }
    if(paso==165||paso==166||paso==173||paso==176){
        const bool coq=paso==176;
        Encabezado(coq?TEXT("Compartir electrones"):TEXT("Transferencia de electrones"),TEXT("Esquema  ·  Escala relativa"));
        Secuencia(63.,coq?TEXT("Complejos I y II"):TEXT("NADH"),coq?TEXT("Coenzima Q10"):TEXT("Cadena"),coq?TEXT("Complejo III"):TEXT("Complejo IV"),t);
        const TCHAR* info=paso==165?TEXT("O₂ + 4 e⁻ + 4 H⁺  →  2 H₂O"):paso==166?TEXT("El NADH pierde electrones y forma NAD⁺"):
            coq?TEXT("Menos transportadores pueden limitar el paso de electrones."):
            TEXT("La capacidad de transferir electrones puede disminuir.");
        T(16.,123.,W-32.,info,paso==165?16.8:13.1,Agua,true,1);
        return;
    }
    if(paso==167){
        const bool retorno=M.Condicion==1;
        Encabezado(TEXT("Lactato deshidrogenasa"),TEXT("Hidruro en tránsito"));
        Secuencia(67.,retorno?TEXT("Lactato"):TEXT("Piruvato"),TEXT("Intercambio"),retorno?TEXT("Piruvato"):TEXT("Lactato"),t);
        T(16.,127.,W-32.,retorno?TEXT("Lactato + NAD⁺  →  Piruvato + NADH + H⁺"):
            TEXT("Piruvato + NADH + H⁺  →  Lactato + NAD⁺"),14.6,Agua,true,1);
        return;
    }
    if(paso==5){
        if(A.Ajustes.Metodo&&!A.Video){
            Encabezado(TEXT("Cambio de energía libre"),TEXT("Ejemplo a 310 K  ·  Pi constante"));
            const double iz=41.,fin=W*.536,d=fin-iz,ym=93.;
            const auto valor=[&](double q){return ym-3.35*FTermodinamica::Cambio(q);};
            Ln(iz,ym,fin,ym,Gris,1.4);
            for(int i=0;i<3;++i){
                const double px=iz+.5*i*d;
                Ln(px,46.,px,137.,Borde,1.);
                T(px-36.,139.,72.,i==0?TEXT("0,01×"):i==1?TEXT("1×"):TEXT("100×"),11.5,Gris,true,1);
            }
            Ln(iz,valor(0.),fin,valor(1.),Agua,2.3);
            Ln(iz+d*M.B,ym,iz+d*M.B,valor(M.B),Dorado,1.6);
            Dot(iz+d*M.B,valor(M.B),6.6,Noche);
            Dot(iz+d*M.B,valor(M.B),4.85,Dorado);
            const double x=fin+41.,w=W-x-14.;
            const double cambio=FTermodinamica::Cambio(M.B);
            T(x,45.,w,TEXT("Respecto de 1×"),12.4,Gris,true);
            T(x,70.,w,(cambio>.005?FString(TEXT("+")):FString())+Num(cambio,2)+TEXT(" kJ/mol"),17.,Dorado,true);
            T(x,106.,w,TEXT("Cambio = R T ln(factor)"),12.5,Claro,true);
            T(x,133.,w,TEXT("Eje horizontal logarítmico"),11.7,Gris);
            return;
        }
        Encabezado(TEXT("Hidrólisis"),TEXT("Reacción global simplificada"));
        Secuencia(68.,TEXT("Agua y ATP"),TEXT("Reacción"),TEXT("ADP y Pi"),t);
        T(15.,127.,W-30.,TEXT("ATP + H₂O    →    ADP + Pi"),17.4,Agua,true,1);
    }else if(paso==7){
        Encabezado(TEXT("Transportador GLUT4"),TEXT("Acceso alternante"));
        Secuencia(68.,TEXT("Vesícula"),TEXT("Membrana"),TEXT("Paso de glucosa"),t);
        T(15.,129.,W-30.,TEXT("Líquido exterior    →    GLUT4    →    interior de la fibra"),13.6,Agua,true,1);
    }else if(paso==8){
        Encabezado(TEXT("Hexoquinasa"),TEXT("Transferencia de fosfato"));
        Secuencia(68.,TEXT("ATP y glucosa"),TEXT("Grupo fosfato"),TEXT("ADP y G6P"),t);
        T(15.,127.,W-30.,TEXT("Glucosa + ATP    →    Glucosa 6-fosfato + ADP"),15.3,Agua,true,1);
    }else{
        const bool rep=paso==168;
        Encabezado(TEXT("Creatina quinasa"),rep?TEXT("Recarga"):TEXT("Utilización"));
        Secuencia(68.,rep?TEXT("ATP"):TEXT("Fosfocreatina"),TEXT("Grupo fosfato"),rep?TEXT("Fosfocreatina"):TEXT("ATP"),t);
        T(15.,127.,W-30.,rep?TEXT("Creatina + ATP    →    PCr + ADP + H⁺"):TEXT("PCr + ADP + H⁺    →    Creatina + ATP"),15.3,Agua,true,1);
    }
}
