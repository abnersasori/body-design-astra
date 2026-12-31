    // Al estudiar la consecuencia de una acción la anatomía sigue disponible.
    if(F==2558){
        Verifica(o.Efectos.Num()==45,TEXT("Una relación comprobada para cada etapa y desvío de la operación"));
        if(o.Efectos.Num()!=45){Fin();return;}
    }
    if(F>=2560&&F<3100){
        const int i=(F-2560)/12,j=(F-2560)%12;
        const auto& paso=o.Pasos[i+1];
        const auto& z=o.Efectos.FindChecked(paso.Id);
        const FString nombre=TEXT("   /   ")+paso.Id;
        const auto& destino=o.Pasos[o.PorID.FindRef(z.Destino)];
        const auto& cap=a.Capitulos[paso.Indice];
        const double sitio=cap.Duracion*(i==41?.251:i==40?.35:.518);
        if(j==0){
            a.Ir(TEXT("bypass ")+paso.Id);if(!a.Pausa)a.CambiarPausa();a.MoverTiempo(sitio);
        }
        if(j==2){
            Verifica(hay(TEXT("op.efectos"))&&o.N().Id==paso.Id,TEXT("Entrada desde la escena")+nombre);
            FAstraOperacion::Tecla(a,EKeys::E,false);
        }
        if(j==4){
            Verifica(o.EfectosActivos()&&hay(TEXT("op.relacion"))&&hay(TEXT("op.rotar"))&&hay(TEXT("op.detalle"))&&hay(TEXT("op.fuenteEfecto"))&&a.Pausa,TEXT("Cadena junto a la anatomía")+nombre);
            Foto(*FString::Printf(TEXT("Relacion_%02d"),i));
        }
        if(j==6){
            mandar(TEXT("zoom+"));
            Verifica(FMath::Abs(a.Zoom-1.15)<1.e-6&&FMath::Abs(sitio-a.Tiempo)<1.e-5,TEXT("La lupa conserva el instante")+nombre);
            FAstraOperacion::Tecla(a,EKeys::Enter,false);
            Verifica(o.N().Id==destino.Id&&o.Panel.IsEmpty()&&o.EnLecturaRelacionada()&&FMath::Abs(a.Cap().Inicio[z.Frase]-a.Tiempo)<1.e-5,TEXT("Salto al origen exacto de la frase")+nombre);
        }
        if(j==9){
            Verifica(o.Frase==z.Frase&&hay(TEXT("op.volver")),TEXT("Se oye el pasaje de contraste")+nombre);
            mandar(TEXT("op.volver"));
        }
        if(j==11){
            Verifica(o.N().Id==paso.Id&&o.EfectosActivos()&&o.Pila.IsEmpty()&&FMath::Abs(a.Zoom-1.15)<1.e-6&&FMath::Abs(sitio-a.Tiempo)<1.e-5,TEXT("Volver al panel, cámara y segundo originales")+nombre);
            if(o.HabilitaCaso()){
                Verifica(hay(TEXT("op.estudio.abrir")),TEXT("El estudio que corresponde a la etapa está a mano")+nombre);
                FAstraOperacion::Tecla(a,EKeys::C,false);
                Verifica(o.Lector.Activa()&&o.Panel.IsEmpty()&&o.AntesDeLeer.VerEfectos,TEXT("La referencia se abre en el lector del mismo paso")+nombre);
                FAstraOperacion::Tecla(a,EKeys::C,false);
                Verifica(!o.Lector.Activa()&&o.EfectosActivos()&&o.Es(*paso.Id)&&FMath::Abs(a.Zoom-1.15)<1.e-6,TEXT("Cerrar el instrumento recupera la pregunta y la cámara")+nombre);
            }
            const int practicaRelacionada=o.PracticaDelPaso();
            if(practicaRelacionada>0){
                Verifica(hay(TEXT("op.probarEfecto"))||o.HabilitaCaso(),TEXT("Acceso a la práctica desde el efecto")+nombre);
                FAstraOperacion::Tecla(a,EKeys::F8,false);
                Verifica(o.Enlace>=0&&o.Prediccion.Activa()&&o.Prediccion.Caso+1==practicaRelacionada&&o.Regreso.VerEfectos,TEXT("Se puede anticipar el resultado sin perder el paso")+nombre);
                mandar(TEXT("op.volver"));mandar(TEXT("op.volver"));
                Verifica(o.Enlace<0&&o.EfectosActivos()&&o.Es(*paso.Id)&&FMath::Abs(a.Zoom-1.15)<1.e-6,TEXT("Devolución de la práctica al punto de vista anterior")+nombre);
            }
            FAstraOperacion::Tecla(a,EKeys::E,false);
            Verifica(o.Panel.IsEmpty()&&a.Pausa,TEXT("La pausa previa queda a decisión del lector")+nombre);
            mandar(TEXT("op.inicio"));
        }
    }
    if(F==3102){a.Ir(TEXT("bypass lectura"));mandar(TEXT("op.var.presion"),.16);}
    if(F==3106)mandar(TEXT("op.efectos"));
    if(F==3108){
        Verifica(o.Manual&&o.EfectosActivos()&&FMath::Abs(o.Ajuste.Presion-62.)<1.e-6,TEXT("El panel acepta un cambio de presión del lector"));
        mandar(TEXT("op.relacion"));
    }
    if(F==3111){
        Verifica(o.Es(TEXT("origen"))&&o.EnLecturaRelacionada(),TEXT("Origen de la presión desde la exploración manual"));
        a.MoverTiempo(a.Cap().Duracion-.051);
    }
    if(F==3117){
        Verifica(a.Pausa&&o.Es(TEXT("origen"))&&o.EnLecturaRelacionada(),TEXT("Una consulta no arrastra al lector a otra clase por reproducción automática"));
        if(!o.Pila.IsEmpty()){
            const auto r=o.Pila.Last();
            mandar(TEXT("op.volver"));
            Verifica(o.Manual&&o.EfectosActivos()&&FMath::Abs(o.Ajuste.Presion-62.)<1.e-6&&FMath::Abs(o.Reloj-r.Reloj)<1.e-6&&(o.Viaje-r.Viaje).Size()<1.e-6,TEXT("Se conserva el latido, la presión y los trazadores del lector"));
        }
        FAstraOperacion::Tecla(a,EKeys::F5,false);
        Verifica(o.Enlace>=0&&o.Panel.IsEmpty()&&o.Regreso.VerEfectos&&o.Regreso.Manual,TEXT("Abrir los controles de Conexiones directamente desde el efecto"));
        mandar(TEXT("op.volver"));
        Verifica(o.Enlace<0&&o.Manual&&o.EfectosActivos()&&FMath::Abs(o.Ajuste.Presion-62.)<1.e-6,TEXT("Una vuelta a la escena no mezcla el experimento con la presión anterior"));
        mandar(TEXT("op.inicio"));
    }
    if(F==3120)a.Ir(TEXT("bypass ecoguia"));
    if(F==3123){
        Verifica(o.ClaseEco&&o.Eco.Vista.Encuadre==0.,TEXT("Se ven juntos la cabeza y el corazón al empezar a leer la ETE"));
        Foto(TEXT("Guia_perfil"));
    }
    if(F==3126)mandar(TEXT("op.guia.explorar"));
    if(F==3129){
        Verifica(!o.ClaseEco&&o.Eco.Vista.Encuadre==0.,TEXT("Se conserva el perfil durante la exploración manual"));
        mandar(TEXT("op.var.eco.via"),.7);
        Verifica(o.Eco.Vista.Encuadre<0.&&o.Eco.Vista.Recorrido==.7,TEXT("El control manual recorre el esófago"));
        FAstraOperacion::Tecla(a,EKeys::G,false);
        if(!a.Pausa)a.CambiarPausa();
    }
    if(F>=3132&&F<3188){
        const int t=(F-3132)/4,j=(F-3132)%4;
        const double punto[]={0.,.118,.18,.211,.227,.25,.279,.301,.344,.413,.586,.942,.139,.41};
        const int i=t<12?21:22;
        if(j==0)mandar(TEXT("op.tiempo"),FMath::Lerp(a.Cap().Inicio[i],a.Cap().Inicio[i+1],punto[t])/(a.Cap().Duracion-.02));
        if(j==2){
            Verifica(o.ClaseEco&&o.Frase==i&&o.Eco.Vista.SalidaVI>=0.&&a.E.Rotulos.Num()>=1&&o.Anclas.Num()==a.E.Rotulos.Num(),FString::Printf(TEXT("Válvula aórtica en el plano del modelo   /   %d"),t));
            Foto(*FString::Printf(TEXT("Guia_raiz_%02d"),t));
        }
    }
    if(F==3189){
        mandar(TEXT("op.guia.explorar"));
        Verifica(o.EcoAbierta()&&o.Eco.Vista.SalidaVI>=0.,TEXT("El visor recupera el corte del ventrículo"));
        mandar(TEXT("op.eco.b"));
        Verifica(o.Eco.Vista.SalidaVI<0.&&o.Eco.Vista.Par==1,TEXT("El cuadro B vuelve al plano de cuatro cámaras"));
        mandar(TEXT("op.inicio"));
    }


    if(F==3190){
        a.Ir(TEXT("bypass latido"));if(!a.Pausa)a.CambiarPausa();a.MoverTiempo(12.);
        mandar(TEXT("op.efectos"));FAstraOperacion::Tecla(a,EKeys::C,false);
    }
    if(F==3192){
        Verifica(o.EcoAbierta()&&o.AntesDeLeer.VerEfectos,TEXT("El lector conserva la ficha del latido"));
        FAstraOperacion::Tecla(a,EKeys::G,false);
    }
    if(F==3194){
        Verifica(o.ClaseEco,TEXT("Lectura hablada desde una pregunta sobre las válvulas"));
        FAstraOperacion::Tecla(a,EKeys::C,false);
    }
    if(F==3196){
        Verifica(o.EcoAbierta()&&o.AntesDeLeer.VerEfectos,TEXT("Retorno de la explicación a la ecografía"));
        FAstraOperacion::Tecla(a,EKeys::C,false);
    }
    if(F==3198){
        Verifica(o.Es(TEXT("latido"))&&o.EfectosActivos()&&a.Pausa&&FMath::Abs(a.Tiempo-12.)<1.e-5,TEXT("Retorno desde la ecografía a la pregunta en el mismo instante"));
        mandar(TEXT("op.inicio"));
    }
