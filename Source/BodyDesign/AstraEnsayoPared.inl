    // La misma prueba se ejecuta en editor y en el acceso directo. No basta con que exista la ficha.
    if(F==3680){
        Verifica(o.Enlace<0&&o.Portada()&&hay(TEXT("op.buscar")),TEXT("Inicio desde el laboratorio deja disponible la búsqueda"));
        Verifica(AstraParedVascular::Pruebas(),TEXT("Pared 43. Orígenes de ambas arterias, contacto, ramas y acompañamiento al separar"));
        Verifica(o.FichasPared.Num()==22&&a.Indice.Contains(TEXT("by_pared")),TEXT("Pared 43. Lección y datos disponibles"));
        if(o.FichasPared.Num()!=22){Fin();return;}
        for(int fig:{1,2,5,6}){
            auto* foto=o.Imagen(FString::Printf(TEXT("Pared43_Fig%d.png"),fig));
            const int x=fig==1?693:fig==2?673:fig==5?521:331;
            Verifica(foto&&foto->Textura.IsValid()&&foto->W==x,TEXT("Pared 43. Textura de la figura ")+FString::FromInt(fig));
        }
        Verifica(!FAstraOperacion::Abrir(a,TEXT("bypass pared 23"))&&!FAstraOperacion::Abrir(a,TEXT("bypass pared 0"))&&
            !FAstraOperacion::Abrir(a,TEXT("bypass pared 06")),TEXT("Pared 43. Se rechazan planos fuera del capítulo"));
        FAstraOperacion::Abrir(a,TEXT("bypass separador"));a.MoverTiempo(13.125);
        if(!a.Pausa)a.CambiarPausa();
        a.Giro=2.75;a.Zoom=1.13;
    }
    if(F==3684){
        Verifica(o.PanelPared()&&!o.FotoPared()&&hay(TEXT("op.pared")),TEXT("Pared 43. La apertura presenta simultáneamente las dos caras"));
        FAstraOperacion::Tecla(a,EKeys::V,false);
    }
    if(F==3688){
        Verifica(o.Material.IsValid()&&o.Material.Get()->GetFName()==FName(TEXT("M_AstraPared")),TEXT("Pared 43. Material de fascia y vasos disponible en el motor"));
        Verifica(o.ClasePared&&o.ClasePiel&&!o.ClaseBorde&&o.VueltaPiel.Id==TEXT("separador")&&o.VueltaPiel.Pausa,TEXT("Pared 43. Recuerda el acceso del alumno"));
        Verifica(hay(TEXT("op.p.ir.19"))&&hay(TEXT("op.p.marcas"))&&hay(TEXT("op.p.fuente")),TEXT("Pared 43. Accesos a grupos, marcas y referencia"));
        FAstraOperacion::Tecla(a,EKeys::P,false);
        Verifica(!o.MarcasPared&&!o.PruebaPiel,TEXT("Pared 43. Ocultar marcas sin salir del capítulo"));
        FAstraOperacion::Tecla(a,EKeys::P,false);
        FAstraOperacion::Tecla(a,EKeys::V,false);
    }
    if(F==3692){
        Verifica(o.Es(TEXT("separador"))&&!o.ClasePiel&&a.Pausa&&FMath::Abs(a.Tiempo-13.125)<.025&&
           FMath::Abs(a.Giro-2.75)<.01&&FMath::Abs(a.Zoom-1.13)<.01,TEXT("Pared 43. V restaura reloj, fase, orientación, zoom y pausa"));
    }
    if(F==3693){
        FAstraOperacion::Abrir(a,TEXT("bypass pared 11"));
        if(!a.Pausa)a.CambiarPausa();
        a.MoverTiempo(a.Cap().Inicio[10]+.18);
        mandar(TEXT("op.buscar"));mandar(TEXT("op.d.nuevo"));
    }
    if(F==3694){
        auto& d=FAstraPreguntas::De(o);
        const auto* contexto=d.Rutas.Find(TEXT("pared/10"));
        const bool listo=contexto&&d.Banco.Num()==252&&d.Filas.Num()==4&&d.BloqueLectura==0&&d.BloquesLectura==4
            &&hay(TEXT("op.d.menosPreguntas"))&&hay(TEXT("op.d.masPreguntas"));
        Verifica(listo,TEXT("Pared 43. F4 conserva cuatro preguntas por página y muestra los controles"));
        if(!listo){Fin();return;}
        const auto primera=d.Filas;
        FAstraPreguntas::Tecla(o,a,EKeys::Left,false);
        Verifica(d.BloqueLectura==3&&d.Filas.Num()==4&&d.Filas[3]==contexto->Destinos.Last(),TEXT("Pared 43. Último destino de la sección accesible con la flecha izquierda"));
        FAstraPreguntas::Tecla(o,a,EKeys::Right,false);
        Verifica(d.BloqueLectura==0&&d.Filas==primera,TEXT("Pared 43. Las preguntas iniciales mantienen su orden"));
        mandar(TEXT("op.d.masPreguntas"));
    }
    if(F==3695){
        auto& d=FAstraPreguntas::De(o);
        const bool datos=d.BloqueLectura==1&&d.Filas.Num()==4&&d.Banco[d.Filas[0]].Escena==TEXT("piel")
            &&d.Banco[d.Filas[1]].Escena==TEXT("borde")&&d.Banco[d.Filas[1]].Frase==18&&hay(TEXT("op.d.ver.1"));
        Verifica(datos,TEXT("Pared 43. Enlaces a la piel y al origen de la sangre desde el borde del hueso"));
        if(!datos){Fin();return;}
        mandar(TEXT("op.d.ver.1"));
        Verifica(o.ClaseBorde&&a.Cap().Id==TEXT("by_borde"),TEXT("Pared 43. La segunda fila de la segunda página abre el detalle de la incisión"));
        mandar(TEXT("op.buscar"));mandar(TEXT("op.d.regreso"));
        Verifica(o.ClasePared&&a.Cap().Id==TEXT("by_pared")&&a.Pausa&&FMath::Abs(a.Tiempo-(a.Cap().Inicio[10]+.18))<.04,
            TEXT("Pared 43. El regreso recupera el hueso, el reloj y la pausa"));
        if(!o.Panel.IsEmpty())mandar(TEXT("op.cerrar"));
    }
    if(F>=3696&&F<3784){
        const int j=(F-3696)/4;
        if((F-3696)%4==0){
            const bool bien=FAstraOperacion::Abrir(a,TEXT("bypass pared ")+FString::FromInt(j+1));
            Verifica(bien&&o.ClasePared&&a.Cap().Id==TEXT("by_pared"),TEXT("Pared 43. Navegación a la frase ")+FString::FromInt(j+1));
            if(bien){
                if(!a.Pausa)a.CambiarPausa();
                const auto& cap=a.Cap();
                a.MoverTiempo(FMath::Lerp(cap.Inicio[j],cap.Inicio.IsValidIndex(j+1)?cap.Inicio[j+1]:cap.Duracion,.573));
            }
        }else if((F-3696)%4==3){
            const auto& g=a.E.Piel[0];
            bool bien=o.ClasePared&&o.Frase==j&&o.AltoCM>0.&&o.PanelPared()&&!o.DobleBorde()&&g.V.Num()>1600&&g.I.Num()>3200;
            bien=bien&&g.N.Num()==g.V.Num()&&g.C.Num()==g.V.Num()&&g.MapaLocal.Num()<=g.V.Num();
            for(const auto& p:g.V)if(p.ContainsNaN())bien=false;
            for(const auto& p:g.N)if(p.ContainsNaN())bien=false;
            for(const auto& p:g.MapaLocal)if(p.ContainsNaN())bien=false;
            for(int v:g.I)if(!g.V.IsValidIndex(v))bien=false;
            for(const auto& marca:a.E.Rotulos)if(marca.Ancla.ContainsNaN())bien=false;
            Verifica(bien,TEXT("Pared 43. Geometría, cámara y registros en plano ")+FString::FromInt(j+1));
        }
    }
    if(F==3784){
        mandar(TEXT("op.p.ir.6"));
        mandar(TEXT("op.p.fuente"));
    }
    if(F==3788){
        Verifica(o.ClasePared&&o.Frase==6&&o.Panel==TEXT("fuentePiel")&&hay(TEXT("op.p.origen")),TEXT("Pared 43. Fuente de la misma fotografía"));
        mandar(TEXT("op.p.origen"));
    }
    if(F==3792){
        Verifica(o.PanelPared()&&!o.ClasePared&&o.Es(TEXT("mamaria"))&&o.FotoPared()==2,TEXT("Pared 43. Fuente vuelve a la rama de la mamaria"));
        mandar(TEXT("op.inicio"));o.Dudas.Reset();
    }

