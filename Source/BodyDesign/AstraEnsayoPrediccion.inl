    if(F==1118){
        Verifica(o.Enlace<0&&o.Portada(),TEXT("Inicio desde lectura fija"));
        a.Ir(TEXT("bypass lectura"));
    }
    if(F==1121)mandar(TEXT("op.red"));
    if(F==1124){
        o.PunteroEnsayo=FVector2D(0.,0.);
        mandar(TEXT("op.red.pausa"));mandar(TEXT("op.red.base"));mandar(TEXT("op.red.guardar"));
        mandar(TEXT("op.var.venosa"),.5);mandar(TEXT("op.red.cifra.12"));
        mandar(TEXT("op.red.senal"));
    }
    if(F==1127){
        Verifica(hay(TEXT("op.experimento"))&&o.FaltaRegistro&&o.CifraFija==12&&o.RedPausa,TEXT("Acceso a la práctica con un ensayo personal ya en curso"));
        FAstraOperacion::Tecla(a,EKeys::F8,false);
    }
    if(F>=1130&&F<1305){
        const int indice=(F-1130)/25;
        const int fase=(F-1130)%25;
        const int respuestas[]={1,0,2,0,0,2,0};
        const int alternativa=(respuestas[indice]+(indice%2==0?1:0))%3;
        auto& reto=o.Prediccion;
        const FString sufijo=FString::FromInt(indice+1);
        if(fase==0){
            Verifica(reto.Caso==indice&&reto.Etapa==AstraPrediccion::Fase::Pregunta&&hay(TEXT("op.probar.2"))&&!hay(TEXT("op.var.radio")),TEXT("Pregunta con controles propios   /   ")+sufijo);
            Foto(TEXT("Antes_")+sufijo);
        }
        if(fase==3){
            const FKey opciones[]={EKeys::One,EKeys::Two,EKeys::Three};
            FAstraOperacion::Tecla(a,opciones[alternativa],false);
            Verifica(reto.Etapa==AstraPrediccion::Fase::Avance&&static_cast<int>(reto.Intento)==alternativa,TEXT("Predicción con la tecla de opción   /   ")+sufijo);
            mandar(TEXT("op.red.pausa"));const double paso=reto.Fraccion;
            o.AnimarPrediccion(.35);
            Verifica(reto.Fraccion==paso,TEXT("Durante la pausa se mantiene el mando    /   ")+sufijo);
            mandar(TEXT("op.red.pausa"));o.AnimarPrediccion(.94);
        }
        if(fase==6){
            const auto previo=reto.Intento;mandar(TEXT("op.probar.1"));
            Verifica(reto.Intento==previo,TEXT("La primera elección queda visible hasta el retorno   /   ")+sufijo);
            o.AnimarPrediccion(2.45);
        }
        if(fase==9){
            const auto signo=reto.D.Direccion(o.Comparacion,o.Vivo);
            Verifica(reto.Etapa==AstraPrediccion::Fase::Medido&&static_cast<int>(signo)==respuestas[indice]&&o.FaltaRegistro==(indice==0)&&hay(TEXT("op.red.volver"))&&hay(TEXT("op.probar.efecto")),TEXT("Cálculo y respuesta de la práctica   /   ")+sufijo);
            Foto(TEXT("Medir_")+sufijo);
        }
        if(fase==12)mandar(TEXT("op.probar.efecto"));
        if(fase==15){
            Verifica(o.CifraFija==reto.D.VerDesenlace&&o.Enlace==AstraRelacionesRed::Plano(o.CifraFija),TEXT("Ubicar la lectura de resultado   /   ")+sufijo);
            Foto(TEXT("Efecto_")+sufijo);
        }
        if(fase==18){
            mandar(TEXT("op.probar.foco"));
            Verifica(o.CifraFija==reto.D.Celda&&o.Enlace==AstraRelacionesRed::Plano(o.CifraFija),TEXT("Ubicar el origen   /   ")+sufijo);
            FAstraOperacion::Tecla(a,EKeys::R,false);
            o.AnimarPrediccion(.53);
            Verifica(reto.Etapa==AstraPrediccion::Fase::Retorno&&o.VueltaRed>0.,TEXT("Rebobinado en movimiento   /   ")+sufijo);
            o.AnimarPrediccion(1.51);
            Verifica(reto.Etapa==AstraPrediccion::Fase::Pregunta&&reto.Intento==AstraPrediccion::Cambio::Pendiente&&
                     !o.FaltaRegistro&&o.VueltaRed<0.&&FMath::Abs(o.Reloj-o.RelojRed)<1.e-8&&
                     (o.Viaje-o.AntesDeVolver).Size()<1.e-7&&FMath::Abs(reto.D.Lectura(o.Vivo)-reto.D.Lectura(o.Comparacion))<1.e-6,
                     TEXT("Restablecer fase, flujo, señal, variable y trazadores   /   ")+sufijo);
        }
        if(fase==22&&indice<6)mandar(TEXT("op.probar.siguiente"));
    }
    if(F==1307){
        mandar(TEXT("op.probar.1"));
        o.AnimarPrediccion(.58);
        FAstraOperacion::Tecla(a,EKeys::Escape,false);
        Verifica(!o.Prediccion.Activa()&&o.FaltaRegistro&&o.CifraFija==12&&o.RedPausa&&o.Enlace==4&&
            FMath::Abs(o.Vivo.U.Venosa-11.5)<1.e-8&&FMath::Abs(o.Comparacion.U.Venosa-6.)<1.e-8,
            TEXT("Salir a mitad del cambio devuelve el ensayo anterior y su referencia personalizada"));
        o.PunteroEnsayo=FVector2D(-1.,-1.);
        mandar(TEXT("op.inicio"));
    }
    if(F==1312)OrdenAstra(TEXT("bypass practica 5"));
    if(F==1317){
        Verifica(o.Prediccion.Caso==4&&o.Enlace==5&&hay(TEXT("op.probar.2")),TEXT("Abrir con el comando directo la comparación de dos latidos"));
        mandar(TEXT("op.inicio"));
    }


    if(F==1323)OrdenAstra(TEXT("conexiones abdomen"));
    if(F==1329){
        if(!a.Pausa)mandar(TEXT("op.red.pausa"));
        Verifica(o.ClaseAbdomen&&hay(TEXT("op.meseta")),TEXT("La comparación respiratoria ofrece ejercicios de lectura"));
        FAstraOperacion::Tecla(a,EKeys::F8,false);
    }
    if(F==1333){
        Verifica(o.Meseta.Caso==0&&o.Abdomen.Libre&&o.Abdomen.Vista.Modelo&&hay(TEXT("op.meseta.1"))&&!hay(TEXT("op.var.mezcla")),TEXT("Pico visible y respuestas alternativas de meseta"));
        Foto(TEXT("Pausa_1"));
    }
    if(F==1337)FAstraOperacion::Tecla(a,EKeys::Two,false);
    if(F==1340){
        Verifica(o.Meseta.Eleccion==1&&!hay(TEXT("op.meseta.0"))&&o.Abdomen.Pausa&&FMath::Abs(o.Abdomen.Vista.Fase().Fase-.51)<1.e-7&&FMath::Abs(o.Abdomen.Vista.Valores().Meseta-22.5)<1.e-8,
                 TEXT("La respuesta incorrecta se contrasta en la pausa respiratoria"));
        Foto(TEXT("Pausa_2"));
    }
    if(F==1344)mandar(TEXT("op.red.volver"));
    if(F==1346){
        Verifica(o.Abdomen.Vuelta>=0.&&!hay(TEXT("op.meseta.0")),TEXT("Durante el retorno no se evalúan predicciones"));
        o.ProcesarAbdomen(a,2.05);
    }
    if(F==1349){
        Verifica(FMath::Abs(o.Abdomen.Vista.Valores().Pico-26.2)<1.e-8&&o.Abdomen.Vista.Tiempo==0.,TEXT("Se recuperan la curva inicial y el diafragma"));
        Foto(TEXT("Pausa_3"));
    }
    if(F==1352)mandar(TEXT("op.meseta.otra"));
    if(F==1356){
        Verifica(o.Meseta.Caso==1&&!o.Meseta.Respondida()&&hay(TEXT("op.meseta.1")),TEXT("El segundo ensayo espera la elección con el mismo pico"));
        Foto(TEXT("Pausa_4"));
    }
    if(F==1359)mandar(TEXT("op.meseta.1"));
    if(F==1362){
        Verifica(o.Meseta.Eleccion==1&&o.Abdomen.Pausa&&FMath::Abs(o.Abdomen.Vista.Valores().Meseta-26.6)<1.e-8&&FMath::Abs(o.Abdomen.Vista.Valores().Pico-30.3)<1.e-8,
                 TEXT("Se explica el resultado del ensayo elástico"));
        Foto(TEXT("Pausa_5"));
    }
    if(F==1366)mandar(TEXT("op.gas.fuentes"));
    if(F==1369){
        Verifica(o.Abdomen.Fuentes&&hay(TEXT("op.gas.enlace.1"))&&!hay(TEXT("op.meseta")),TEXT("El panel de fuentes está por encima del ensayo"));
        mandar(TEXT("op.gas.fuentes"));mandar(TEXT("op.meseta"));
    }
    if(F==1373){
        Verifica(o.ClaseAbdomen&&!o.Abdomen.Libre&&!o.Meseta.Activa()&&a.Pausa&&hay(TEXT("op.red.tomar")),TEXT("Recuperar la narración detenida"));
        mandar(TEXT("op.gas.comparar"));mandar(TEXT("op.var.mezcla"),.314);
        mandar(TEXT("op.meseta"));
    }
    if(F==1379){
        mandar(TEXT("op.meseta.0"));mandar(TEXT("op.meseta"));
        Verifica(o.Abdomen.Libre&&o.Abdomen.Vista.Modelo&&FMath::Abs(o.Abdomen.Vista.Mezcla-.314)<1.e-8,TEXT("Conservar un reparto propio al terminar la comparación"));
        mandar(TEXT("op.inicio"));
    }
