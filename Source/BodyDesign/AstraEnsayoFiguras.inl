    if(F==1782){
        const bool bien=o.Figuras.Num()==45&&o.PrimerasFiguras.Num()==14;
        Verifica(bien,TEXT("Se cargan catorce documentos y 45 leyendas con voz"));
        if(!bien){Fin();return;}
        mandar(TEXT("op.buscar"));
    }
    if(F==1786){
        Verifica(hay(TEXT("op.fig.abrir")),TEXT("Se ofrece el catálogo de lecturas desde la búsqueda sin conexión"));
        mandar(TEXT("op.fig.abrir"));
    }
    if(F==1790){
        Verifica(o.Panel==TEXT("figuras")&&hay(TEXT("op.fig.voz"))&&hay(TEXT("op.fig.grupo.13")),TEXT("Catálogo abierto por el primer plano"));
        FAstraOperacion::Tecla(a,EKeys::Left,false);
        Verifica(o.Figura==44,TEXT("Retroceder de la primera lectura a la última"));
        FAstraOperacion::Tecla(a,EKeys::Up,false);
        Verifica(o.Figuras[o.Figura].Grupo==12,TEXT("Navegar por documento"));
        mandar(TEXT("op.fig.grupo.0"));mandar(TEXT("op.fig.grupo.999"));
        Verifica(o.Figura==0,TEXT("Un índice ajeno no cambia la lectura"));
        FAstraOperacion::Tecla(a,EKeys::Escape,false);
        Verifica(o.Panel==TEXT("buscar"),TEXT("Volver a la consulta sin cerrarla"));
    }
    if(F>=1793&&F<2423){
        const int i=(F-1793)/14,k=(F-1793)%14;
        if(!o.Figuras.IsValidIndex(i)){Fin();return;}
        const auto& z=o.Figuras[i];
        const FString id=TEXT("   /   ")+z.Id;
        if(k==0){
            if(!o.Portada())mandar(TEXT("op.inicio"));
            if(o.Panel!=TEXT("buscar"))mandar(TEXT("op.buscar"));
            FAstraResultadoCardio cita{};
            cita.Origen=TEXT("bypass");cita.Comando=TEXT("bypass ")+z.PasoID;cita.Id=z.PasoID;cita.Fuente=z.Enlace;
            cita.TextoRelato=z.Voz;cita.FraseOperacion=z.Frase;cita.AccesoOperacion=z.Acceso;cita.LeyendaOperacion=z.Leyenda;
            Verifica(o.FiguraDe(cita)==i,TEXT("Coteja la cita íntegra")+id);
            cita.FraseOperacion++;
            Verifica(o.FiguraDe(cita)==INDEX_NONE,TEXT("Rechaza una voz desplazada")+id);
            cita.FraseOperacion=z.Frase;cita.AccesoOperacion=TEXT("bypass heparina");
            Verifica(o.FiguraDe(cita)==INDEX_NONE,TEXT("Rechaza un comando como tipo de acceso")+id);
            mandar(TEXT("op.fig.abrir"));
            mandar(*FString::Printf(TEXT("op.fig.grupo.%d"),z.Grupo));
            for(int j=0;j<z.Numero;j++)mandar(TEXT("op.fig.siguiente"));
        }
        if(k==3){
            const auto* imagen=o.Imagen(z.Previo);
            Verifica(o.Figura==i&&o.Panel==TEXT("figuras")&&hay(TEXT("op.fig.voz"))&&imagen&&imagen->W==960&&imagen->H==540,TEXT("Fotograma de la frase")+id);
            Verifica(hay(TEXT("op.fig.estudiar"))==(z.Acceso!=TEXT("escena")),TEXT("Mostrar solo los accesos disponibles")+id);
            Foto(*FString::Printf(TEXT("Ficha_%02d"),i));
        }
        if(k==6)FAstraOperacion::Tecla(a,z.Acceso==TEXT("escena")?EKeys::Enter:EKeys::C,false);
        if(k==10){
            const bool activa=z.Acceso!=TEXT("escena");
            Verifica(o.N().Id==z.PasoID&&o.Lector.Activa()==activa&&o.Frase==z.Frase,TEXT("Destino y frase de la explicación")+id);
            Verifica(!o.Lector.Foto,TEXT("Foto operatoria oculta sin intervención expresa")+id);
            if(z.Acceso==TEXT("foto"))Verifica(o.Lector.Grafica()&&o.Lector.Paso==2&&hay(TEXT("op.estudio.foto")),TEXT("La foto se ofrece solo dentro del lector"));
            if(z.Acceso==TEXT("curva"))Verifica(o.Lector.Grafica()&&o.Lector.Paso==(o.Es(TEXT("relectura"))?2:z.Frase==4?1:0),TEXT("Curva correcta")+id);
            if(z.Acceso==TEXT("caso"))Verifica(!o.Lector.Gong&&o.Lector.Paso==(o.Es(TEXT("espasmo"))?1:o.Es(TEXT("nitrato"))?2:z.Frase?3:0),TEXT("Momento clínico de Vyas")+id);
            if(z.Acceso==TEXT("eco"))Verifica(o.EcoAbierta()&&o.Eco.Vista.Plano==(o.Es(TEXT("latido"))?2:o.Es(TEXT("plano"))?1:0),TEXT("Apertura de la vista ecográfica")+id);
            if(z.Acceso==TEXT("estudio"))Verifica(o.GrupoEstudio()&&o.Estudio.Grupo==(o.Es(TEXT("externa"))?2:z.Frase==1?0:1)&&o.Estudio.Variante==(o.Es(TEXT("externa"))&&z.Frase>1?(z.Frase==4?0:2):1),TEXT("Parámetros de la comparación")+id);
        }
        if(k==11&&o.Lector.Activa())mandar(TEXT("op.estudio.salir"));
        if(k==13){
            Verifica(!o.Lector.Activa()&&o.N().Id==z.PasoID&&o.Frase==z.Frase,TEXT("El cierre recupera la clase")+id);
            mandar(TEXT("op.inicio"));
        }
        return;
    }

