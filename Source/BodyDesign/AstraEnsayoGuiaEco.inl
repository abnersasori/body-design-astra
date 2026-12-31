    if(F==2500){
        Verifica(a.Indice.Contains(TEXT("by_ecoguia")),TEXT("Curso de ecografía disponible"));
        if(!a.Indice.Contains(TEXT("by_ecoguia"))){Fin();return;}
        a.Ir(TEXT("bypass sonda"));
        mandar(TEXT("op.estudio.abrir"));mandar(TEXT("op.eco.2"));mandar(TEXT("op.var.eco.video"),63./135.);
        mandar(TEXT("op.var.eco.atlas"),.6);
    }
    if(F==2504){
        Verifica(o.EcoAbierta()&&o.Eco.Vista.Cuadro()==63&&hay(TEXT("op.eco.guia")),TEXT("Se puede iniciar la guía desde una lectura interrumpida"));
        FAstraOperacion::Tecla(a,EKeys::G,false);
    }
    if(F==2508){
        Verifica(o.ClaseEco&&o.EcoAbierta()&&a.Cap().Frases.Num()==27&&a.Audio.Num()>1000000&&a.Tiempo>0.&&!a.Pausa,TEXT("Guía en marcha con texto, pista de voz y modelo"));
        if(!o.ClaseEco||a.Cap().Inicio.Num()!=27){Fin();return;}
        Verifica(hay(TEXT("op.guia.grupo.5"))&&hay(TEXT("op.guia.salir"))&&hay(TEXT("op.guia.explorar")),TEXT("La guía conserva seis accesos y permite explorar"));
        Foto(TEXT("Guia_0"));
        FAstraOperacion::Tecla(a,EKeys::SpaceBar,false);
        for(int32 j=0;j<6;++j){
            mandar(*(FString(TEXT("op.guia.grupo."))+FString::FromInt(j)));
            Verifica(o.Frase==AstraGuiaEco::Inicios[j]&&a.Pausa,FString::Printf(TEXT("Grupo %d accesible con el reloj detenido"),j+1));
        }
        mandar(TEXT("op.guia.grupo.1"));mandar(TEXT("op.guia.siguiente"));
        mandar(TEXT("op.tiempo"),FMath::Lerp(a.Cap().Inicio[7],a.Cap().Inicio[8],.58)/(a.Cap().Duracion-.02));
    }
    if(F==2512){
        Verifica(o.Frase==7&&o.EscenaEco.Pulso>.5&&o.EscenaEco.Pulso<1.&&o.Eco.Vista.Plano==1,TEXT("El eco recorre su trayecto de vuelta al cabezal"));
        Foto(TEXT("Guia_7"));
        mandar(TEXT("op.guia.grupo.2"));FAstraOperacion::Tecla(a,EKeys::Right,false);
        mandar(TEXT("op.tiempo"),FMath::Lerp(a.Cap().Inicio[11],a.Cap().Inicio[12],.6)/(a.Cap().Duracion-.02));
    }
    if(F==2516){
        Verifica(o.Frase==11&&o.Eco.Vista.Parte==2&&o.Eco.Lupa>.80,TEXT("Aumento sobre la mitral del corte de cuatro cavidades"));
        Foto(TEXT("Guia_11"));mandar(TEXT("op.guia.grupo.4"));
    }
    if(F==2520){
        Verifica(o.Eco.Vista.Par==0&&o.Eco.Vista.Cuadro()==14,TEXT("Primera referencia del estudio de Jan"));
        Foto(TEXT("Guia_17"));
        mandar(TEXT("op.tiempo"),FMath::Lerp(a.Cap().Inicio[19],a.Cap().Inicio[20],.8)/(a.Cap().Duracion-.02));
    }
    if(F==2524){
        Verifica(o.Frase==19&&o.Eco.Vista.Par==-1&&FMath::Abs(o.Eco.Vista.Atlas-.252)<1e-6,TEXT("Contracción sin asignar presiones al caso publicado"));
        Foto(TEXT("Guia_19"));
        mandar(TEXT("op.guia.siguiente"));
    }
    if(F==2528){
        Verifica(o.Frase==20&&o.Eco.Vista.Par==1&&o.Eco.Vista.Cuadro()==24,TEXT("Segunda referencia del estudio de Jan"));
        Foto(TEXT("Guia_20"));
        FAstraOperacion::Tecla(a,EKeys::G,false);
    }
    if(F==2532){
        Verifica(!o.ClaseEco&&o.EcoAbierta()&&o.Eco.Vista.Cuadro()==24&&o.Eco.Vista.Pausa&&o.RetornoEco.Continuar>0.,TEXT("Exploración sobre el mismo fotograma"));
        mandar(TEXT("op.var.eco.atlas"),.922);
        Verifica(o.Eco.Vista.Cuadro()==24&&o.Eco.Vista.Par<0,TEXT("Al mover el modelo no se cambia el estudio"));
        Foto(TEXT("Guia_libre"));
        FAstraOperacion::Tecla(a,EKeys::G,false);
    }
    if(F==2536){
        Verifica(o.ClaseEco&&o.Frase==20&&!a.Pausa&&o.Eco.Vista.Par==1,TEXT("Se retoma la frase donde se interrumpió"));
        FAstraOperacion::Tecla(a,EKeys::SpaceBar,false);FAstraOperacion::Tecla(a,EKeys::Left,false);
        Verifica(a.Pausa&&o.Frase==19,TEXT("Retroceso de una frase en pausa"));
        FAstraOperacion::Tecla(a,EKeys::R,false);
        Verifica(!a.Pausa&&o.Frase==19,TEXT("Repetir también reactiva la voz"));
        FAstraOperacion::Tecla(a,EKeys::C,false);
    }
    if(F==2540){
        Verifica(!o.ClaseEco&&o.EcoAbierta()&&o.Eco.Vista.Cuadro()==63&&FMath::Abs(o.Eco.Vista.Atlas-.48)<1.e-5,TEXT("Se recuperan el registro manual y el reloj de la lectura inicial"));
        mandar(TEXT("op.estudio.salir"));
        mandar(TEXT("op.buscar"));o.Texto=TEXT("bypass ecoguia 28");mandar(TEXT("op.enviar"));
        Verifica(!o.ClaseEco&&o.Panel==TEXT("buscar"),TEXT("Rechazar el salto a una frase inexistente"));
        o.Texto=TEXT("bypass ecoguia 12");mandar(TEXT("op.enviar"));
        Verifica(o.ClaseEco&&o.Frase==11,TEXT("Acceso directo por número de frase desde F4"));
        o.Derivar(a,TEXT("bypass ecoguia"),4);
        Verifica(o.ClaseEco&&o.Frase==4,TEXT("Acceso desde la base de datos por índice de frase"));
        mandar(TEXT("op.guia.grupo.5"));
    }
    if(F==2544){
        Verifica(o.ClaseEco&&o.Frase==23&&o.Eco.Vista.Cuadro()==14,TEXT("Acceso directo a la guía y pregunta final"));
        Foto(TEXT("Guia_23"));
        a.MoverTiempo(a.Cap().Duracion-.01);
    }
    if(F==2548){
        Verifica(a.Pausa&&o.ClaseEco&&o.Frase==26,TEXT("El final deja la guía en la última frase"));
        mandar(TEXT("op.guia.pausa"));
        FAstraOperacion::Tecla(a,EKeys::Escape,false);
    }
    if(F==2552){
        Verifica(!o.ClaseEco&&o.EcoAbierta()&&o.Es(TEXT("latido")),TEXT("El acceso directo regresa al visor de ecografía"));
        mandar(TEXT("op.inicio"));
    }

