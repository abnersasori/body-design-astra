    // Identidad, dirección, pausa y regreso. Sin intentar abrir un navegador ni copiar al portapapeles.
    if(F==3200){
        extern bool AstraEnsayoRelojCO2();
        extern bool AstraEnsayoAtlasPared();
        Verifica(AstraEnsayoAtlasPared(),TEXT("Pared, clavícula y subclavia del atlas"));
        Verifica(AstraEnsayoRelojCO2(),TEXT("Presión, caudal y volumen vuelven al mismo estado sin lecturas futuras"));
        Verifica(o.Portada()&&hay(TEXT("op.quirofano")),TEXT("Entrada gástrica sin abrir otra aplicación"));
        Verifica(o.Q.Nodos.Num()==81&&o.OrigenVaso.Num()==23,TEXT("Clases de quirófano y de la arteria mamaria"));
        if(o.Q.Nodos.Num()!=81||o.OrigenVaso.Num()!=23){Fin();return;}
        const int32* mamaria=o.PorID.Find(TEXT("mamaria"));
        Verifica(mamaria&&o.Pasos.IsValidIndex(*mamaria)&&o.Pasos[*mamaria].Limite.Contains(TEXT("ramas laterales"))
            &&!o.Pasos[*mamaria].Limite.Contains(TEXT("omitiendo")),TEXT("El límite del dibujo coincide con las ramas que se ven"));
        int32 aristas=0;
        for(const auto& nodo:o.Q.Nodos){
            Verifica(!nodo.Termino.IsEmpty()&&!nodo.PreguntaInicial.IsEmpty()&&nodo.Urls.Contains(nodo.CitaInicial)&&!nodo.Explicacion.IsEmpty(),TEXT("Ficha de principiante con fuente de la escena"));
            aristas+=nodo.Arcos.Num();
        }
        Verifica(aristas==154,TEXT("Las 77 relaciones del caso están disponibles en ambos extremos"));
        for(const auto& paso:o.OrigenVaso){
            const auto& entrada=o.Pasos[o.PorID.FindChecked(paso.Destino)];
            Verifica(a.Capitulos[entrada.Indice].Inicio.IsValidIndex(paso.Local),TEXT("Ancla de la mamaria en la operación"));
        }
        a.Ir(TEXT("bypass dos_vias"));a.Pausa=true;a.MoverTiempo(12.);
    }
    if(F==3205){
        Verifica(hay(TEXT("op.trayecto"))&&o.Es(TEXT("dos_vias")),TEXT("La duda aparece junto al vaso"));
        a.Zoom=1.23;a.Giro=9.;a.Elevacion=-3.;FAstraOperacion::Tecla(a,EKeys::T,false);
    }
    if(F==3209){
        Verifica(o.ClaseT&&a.Cap().Id==TEXT("by_trayecto")&&o.Frase==0&&o.VueltaT.Pausa&&o.VueltaT.Id==TEXT("dos_vias"),TEXT("La ampliación conserva el origen del salto"));
        mandar(TEXT("op.t.ir.13"));
    }
    if(F==3213){
        Verifica(o.ClaseT&&o.Frase==13&&hay(TEXT("op.t.pausa"))&&hay(TEXT("op.t.origen"))==false,TEXT("Salto al nuevo recorrido"));
        FAstraOperacion::Tecla(a,EKeys::SpaceBar,false);FAstraOperacion::Tecla(a,EKeys::F,false);
    }
    if(F==3217){
        Verifica(o.Panel==TEXT("fuenteT")&&a.Pausa&&hay(TEXT("op.t.origen"))&&hay(TEXT("op.t.copiar")),TEXT("La referencia y el ancla se muestran en la propia clase"));
        Foto(TEXT("T_Fuente"));mandar(TEXT("op.cerrar"));
    }
    if(F==3221){
        Verifica(o.Panel.IsEmpty()&&a.Pausa,TEXT("Se conserva la pausa de estudio"));Foto(TEXT("T_Trayecto"));
        FAstraOperacion::Tecla(a,EKeys::Right,false);
    }
    if(F==3225){
        Verifica(o.Frase==14&&!a.Pausa,TEXT("Avanzar a la punta móvil"));mandar(TEXT("op.t.volver"));
    }
    if(F==3229){
        Verifica(o.Es(TEXT("dos_vias"))&&!o.ClaseT&&a.Pausa&&FMath::Abs(a.Tiempo-12.)<1.e-4&&FMath::Abs(a.Zoom-1.23)<.005&&FMath::Abs(a.Giro-9.)<.01,TEXT("Regreso al tiempo, pausa, rotación y aumento de la coronaria"));
        a.Ir(TEXT("bypass trayecto 19"));
    }
    if(F==3233){
        Verifica(o.ClaseT&&o.Frase==18,TEXT("Comando directo a la anastomosis"));
        mandar(TEXT("op.t.fuente"));mandar(TEXT("op.t.origen"));
    }
    if(F==3237){
        Verifica(o.Es(TEXT("union"))&&o.Frase==3,TEXT("Abrir la ventana de la unión en la frase enlazada"));
        mandar(TEXT("op.inicio"));
    }
    if(F==3241)FAstraOperacion::Tecla(a,EKeys::Q,false);
    if(F==3245){
        Verifica(o.ClaseQ&&o.Frase==0&&hay(TEXT("op.q.entender")),TEXT("La indicación precede al procedimiento"));
        mandar(TEXT("op.q.entender"));
    }
    if(F==3249){
        Verifica(o.Panel==TEXT("entenderQ")&&o.PausaMenu==false&&a.Pausa&&hay(TEXT("op.q.enlace")),TEXT("Pregunta inicial vinculada a la frase"));
        Foto(TEXT("Q_Pregunta"));FAstraOperacion::Tecla(a,EKeys::E,false);
    }
    if(F==3253){
        Verifica(o.Panel.IsEmpty()&&!a.Pausa,TEXT("Reanudar tras entender"));mandar(TEXT("op.q.mapa"));
    }
    if(F==3257){
        Verifica(o.Panel==TEXT("mapaQ")&&a.Pausa&&hay(TEXT("op.q.fuentes")),TEXT("El mapa se abre sin perder el tiempo de estudio"));Foto(TEXT("Q_Mapa"));
        mandar(TEXT("op.q.grupo.6"));mandar(TEXT("op.q.ir.43"));
    }
    if(F==3261){
        Verifica(o.ClaseQ&&o.Frase==43&&o.Panel.IsEmpty(),TEXT("La laparoscopia compara el modelo y la foto en el mismo lugar"));
        Foto(TEXT("Q_Foto"));mandar(TEXT("op.q.volver"));
    }
    if(F==3265){
        Verifica(o.ClaseQ&&o.Frase==0,TEXT("Vuelta al caso tras abrir un tema del mapa"));
        a.Ir(TEXT("bypass quirofano 63"));
    }
    if(F==3269){
        Verifica(o.ClaseQ&&o.Frase==62,TEXT("Comando directo a una hipótesis del monitor"));
        a.Pausa=true;a.MoverTiempo(a.Cap().Inicio[62]+1.77);mandar(TEXT("op.q.mesa"));
    }
    if(F==3273){
        Verifica(o.ClaseAbdomen&&o.Q.Regreso>0.&&o.Q.VolverSonido,TEXT("La práctica conserva el tiempo de la clase"));
        FAstraOperacion::Tecla(a,EKeys::Q,false);
    }
    if(F==3277){
        Verifica(o.ClaseQ&&o.Frase==62&&a.Pausa&&a.Cap().Inicio.IsValidIndex(62)&&FMath::Abs(a.Tiempo-a.Cap().Inicio[62]-1.77)<.001,TEXT("Regreso a la misma prueba del monitor"));
        mandar(TEXT("op.q.fuentes"));
    }
    if(F==3281){
        Verifica(o.Panel==TEXT("fuentesQ")&&hay(TEXT("op.q.ficha.0")),TEXT("Referencias accesibles para la hipótesis"));
        mandar(TEXT("op.inicio"));
    }
    if(F==3282){
        extern bool AstraEnsayoIndicePelicula(const FAstraAtlas&);
        Verifica(AstraEnsayoIndicePelicula(a),TEXT("332 frases del montaje con su tiempo exacto y redondeado sobre capítulos cargados"));
        FAstraOperacion::Tecla(a,EKeys::F4,false);
        for(TCHAR signo:FString(TEXT("11:47")))FAstraOperacion::Letra(a,signo);
        FAstraOperacion::Tecla(a,EKeys::Enter,false);
        Verifica(o.ClaseT&&o.Frase==6&&o.Panel.IsEmpty(),TEXT("Desde el minuto 11:47 de la película se llega a la subclavia"));
    }
    if(F==3283){
        Verifica(!FAstraOperacion::Abrir(a,TEXT("bypass 41:52.417"))&&!FAstraOperacion::Abrir(a,TEXT("bypass 11:60"))&&
                 !FAstraOperacion::Abrir(a,TEXT("bypass 1:2"))&&o.ClaseT&&o.Frase==6,TEXT("Tiempo fuera de cuadro conserva la escena"));
        FAstraOperacion::Tecla(a,EKeys::F4,false);
        Verifica(o.Panel==TEXT("buscar")&&o.Texto.IsEmpty()&&!o.Propuesta,TEXT("Segundo salto con el cuadro de tiempo limpio"));
        for(TCHAR signo:FString(TEXT("bypass 00:18:35.292")))FAstraOperacion::Letra(a,signo);
        FAstraOperacion::Tecla(a,EKeys::Enter,false);
    }
    if(F==3284){
        Verifica(o.Es(TEXT("dos_vias"))&&o.Frase==3&&o.Panel.IsEmpty(),TEXT("El código de tiempo localiza la confluencia en la película"));
        mandar(TEXT("op.buscar"));o.Texto=TEXT("bypass trayecto 18");mandar(TEXT("op.enviar"));
        Verifica(o.ClaseT&&o.Frase==17&&o.VueltaT.Id==TEXT("dos_vias"),TEXT("La búsqueda reconoce el comando de la guía sin perder el regreso"));
    }
    if(F==3285)mandar(TEXT("op.inicio"));

