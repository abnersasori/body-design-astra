    // Anexo de piel. El reloj de la edición integrada y sus 332 posiciones
    // siguen siendo independientes. Esta prueba forma parte de PruebaNativa.
    if(F==3286){
        Verifica(o.Portada()&&hay(TEXT("op.piel"))&&o.FichasPiel.Num()==26,TEXT("Acceso visible a Piel desde el inicio"));
        if(o.FichasPiel.Num()!=26){Fin();return;}
        o.Cambiar(a,TEXT("incision"),4.);
        if(!a.Pausa)a.CambiarPausa();
        a.Zoom=1.18;a.Giro=7.;a.Elevacion=-2.;
    }
    if(F==3290){
        Verifica(o.TienePiel()&&hay(TEXT("op.piel")),TEXT("Entrada sobre el paso Incisión"));
        FAstraOperacion::Tecla(a,EKeys::H,false);
    }
    if(F==3294){
        Verifica(o.ClasePiel&&a.Cap().Id==TEXT("by_piel")&&o.VueltaPiel.Id==TEXT("incision")&&o.VueltaPiel.Pausa,TEXT("La clase recuerda la posición pausada de la incisión"));
        Verifica(a.Cap().Inicio.Num()==26&&a.Cap().Frases.Num()==26&&a.Cap().Duracion>130.,TEXT("Voz, capítulos y señales temporales de Piel"));
        Verifica(hay(TEXT("op.p.pausa"))&&hay(TEXT("op.p.probar"))&&hay(TEXT("op.p.ir.21")),TEXT("Navegación visible por regiones y modo libre"));
        mandar(TEXT("op.p.ir.3"));
    }
    if(F==3298){
        Verifica(o.Frase==3&&o.ClasePiel,TEXT("Un clic abre el capítulo de capas"));
        FAstraOperacion::Tecla(a,EKeys::P,false);
    }
    if(F==3302){
        Verifica(o.PruebaPiel&&a.Pausa&&hay(TEXT("op.p.nivel"))&&hay(TEXT("op.p.b")),TEXT("El ensayo detiene la narración y muestra las entradas"));
        mandar(TEXT("op.p.nivel"),.33);mandar(TEXT("op.p.t"),.68);
        FAstraOperacion::Tecla(a,EKeys::D,false);
    }
    if(F==3306){
        Verifica(o.PruebaPiel&&o.ControlPiel&&!o.CorrePiel&&FMath::Abs(o.NivelPiel-.33)<1.e-5&&FMath::Abs(o.RelojPiel-.68)<1.e-5,TEXT("Al alternar la hipótesis se preservan el tejido y el reloj"));
        FAstraOperacion::Tecla(a,EKeys::R,false);
        Verifica(o.CorrePiel&&o.RelojPiel<.001,TEXT("Repetir sólo reinicia el ensayo"));
        FAstraOperacion::Tecla(a,EKeys::Escape,false);
    }
    if(F==3310){
        Verifica(!o.PruebaPiel&&o.Frase==3&&!a.Pausa,TEXT("Escape recupera la misma frase de clase"));
        mandar(TEXT("op.buscar"));o.Texto=TEXT("bypass piel 7");mandar(TEXT("op.enviar"));
    }
    if(F==3314){
        Verifica(o.Frase==6&&o.Panel.IsEmpty()&&o.ClasePiel,TEXT("F4 reconoce el índice de la micrografía"));
        const auto* img=o.Imagen(TEXT("PielCorte41.jpg"));
        Verifica(img&&img->W==750&&img->H==334,TEXT("La lámina publicada está en el paquete"));
        FAstraOperacion::Tecla(a,EKeys::F,false);
    }
    if(F==3318){
        Verifica(o.Panel==TEXT("fuentePiel")&&a.Pausa&&hay(TEXT("op.p.copiar")),TEXT("El panel de referencias pausa y ofrece la fuente original"));
        mandar(TEXT("op.cerrar"));
        Verifica(!FAstraOperacion::Abrir(a,TEXT("bypass piel 0"))&&!FAstraOperacion::Abrir(a,TEXT("bypass piel 27"))&&o.Frase==6,TEXT("Un ordinal inválido no desplaza la clase"));
    }
    if(F>=3320&&F<3424){
        const int j=(F-3320)/4;
        if((F-3320)%4==0){
            const FString cmd=TEXT("bypass piel ")+FString::FromInt(j+1);
            const bool carga=FAstraOperacion::Abrir(a,cmd);
            Verifica(carga&&o.ClasePiel&&o.Frase==j,TEXT("Destino de clase ")+cmd);
            if(carga){
                if(!a.Pausa)a.CambiarPausa();
                const auto& c=a.Cap();
                a.MoverTiempo(FMath::Lerp(c.Inicio[j],c.Inicio.IsValidIndex(j+1)?c.Inicio[j+1]:c.Duracion,.62));
            }
        }else if((F-3320)%4==3){
            bool anclada=!a.E.Rotulos.IsEmpty()&&o.AltoCM>0.&&o.ClasePiel&&o.Frase==j;
            for(const auto& rot:a.E.Rotulos)if(rot.Ancla.ContainsNaN())anclada=false;
            Verifica(anclada,TEXT("Cámara y rótulos anclados en Piel ")+FString::FromInt(j+1));
        }
    }
    if(F==3424)FAstraOperacion::Tecla(a,EKeys::H,false);
    if(F==3428){
        Verifica(!o.ClasePiel&&o.Es(TEXT("incision"))&&a.Pausa&&FMath::Abs(a.Tiempo-4.)<.001&&FMath::Abs(a.Giro-7.)<.001&&FMath::Abs(a.Zoom-1.18)<.005,TEXT("Regreso tras 26 frases a la hora y cámara de Incisión"));
        mandar(TEXT("op.inicio"));
    }


    // Las preguntas quedan en una memoria de prueba. No se escriben en el
    // cuaderno del usuario ni se utilizan sus anotaciones como datos de prueba.
    if(F==3432){
        o.Dudas=MakeShared<FAstraPreguntas>();o.Dudas->Ensayo=true;
        o.Cambiar(a,TEXT("incision"),.0);
        if(!a.Pausa)a.CambiarPausa();
        a.MoverTiempo(a.Cap().Inicio[3]+.18);
    }
    if(F==3436){mandar(TEXT("op.buscar"));}
    if(F==3440){
        auto& d=*o.Dudas;
        Verifica(d.Banco.Num()==205+25+22&&d.Rutas.Num()==588+25+22&&d.Filas.Num()==4&&hay(TEXT("op.d.ver.0")),TEXT("252 preguntas y 634 frases más Inicio con destinos dentro del atlas"));
        if(d.Filas.Num()!=4||!d.Ensayo){Fin();return;}
        Verifica(d.Banco[d.Filas[0]].Escena==TEXT("piel")&&d.Banco[d.Filas[0]].Frase==0,TEXT("La pregunta de la incisión conduce a la piel de este tórax"));
        bool validas=true;
        for(const auto& v:d.Banco){
            const auto* ix=a.Indice.Find(TEXT("by_")+v.Escena);
            if(!ix||!a.Capitulos.IsValidIndex(*ix)||!a.Capitulos[*ix].Inicio.IsValidIndex(v.Frase)||
               v.Texto.IsEmpty()||v.Motivo.IsEmpty()){validas=false;break;}
        }
        for(const auto& entrada:d.Rutas){
            if(entrada.Value.Destinos.Num()<4||entrada.Value.Tipo.Num()!=entrada.Value.Destinos.Num())validas=false;
            for(const auto ind:entrada.Value.Destinos)if(!d.Banco.IsValidIndex(ind))validas=false;
        }
        Verifica(validas,TEXT("Cada respuesta tiene una frase real y una explicación de su vínculo"));
        FAstraOperacion::Tecla(a,EKeys::Down,false);
        Verifica(d.Cursor==1,TEXT("El cursor cambia de pregunta sin alterar la cámara"));
        FAstraOperacion::Tecla(a,EKeys::Up,false);
        FAstraOperacion::Tecla(a,EKeys::Tab,false);
        Verifica(o.Texto.Contains(TEXT("toda la sangre"))&&d.Elegida>=0,TEXT("Tab completa la pregunta señalada"));
        FAstraOperacion::Tecla(a,EKeys::Enter,false);
    }
    if(F==3444){
        Verifica(o.ClasePiel&&o.Frase==0&&o.Panel.IsEmpty(),TEXT("Intro abre en el modelo la pregunta aceptada"));
        mandar(TEXT("op.buscar"));mandar(TEXT("op.d.regreso"));
    }
    if(F==3448){
        Verifica(o.Es(TEXT("incision"))&&o.Frase==3&&a.Pausa&&FMath::Abs(a.Tiempo-a.Cap().Inicio[3]-.18)<.002,TEXT("La ruta inversa recupera la posición de la incisión"));
        o.Cambiar(a,TEXT("dos_vias"),.0);if(!a.Pausa)a.CambiarPausa();
    }
    if(F==3452)FAstraOperacion::Tecla(a,EKeys::F4,false);
    if(F==3456){
        auto& d=*o.Dudas;
        Verifica(d.Filas.Num()==4&&d.Banco[d.Filas[0]].Escena==TEXT("trayecto")&&d.Banco[d.Filas[0]].Frase==0,TEXT("Desde dos vías se recupera el origen del vaso que parecía flotar"));
        mandar(TEXT("op.d.ver.0"));
    }
    if(F==3460){
        Verifica(o.ClaseT&&o.Frase==0,TEXT("La búsqueda abre la explicación del injerto propio"));
        mandar(TEXT("op.buscar"));mandar(TEXT("op.d.nuevo"));
        const FString parcial=TEXT("epidemris micro");
        for(const auto c:parcial)FAstraOperacion::Letra(a,c);
    }
    if(F==3464){
        auto& d=*o.Dudas;
        Verifica(!d.Filas.IsEmpty()&&d.Banco[d.Filas[0]].Escena==TEXT("piel")&&d.Banco[d.Filas[0]].Frase==6,TEXT("El autocompletado tolera una transposición y una palabra parcial"));
        mandar(TEXT("op.cerrar"));
        FAstraOperacion::Abrir(a,TEXT("bypass piel 18"));
        if(!a.Pausa)a.CambiarPausa();
        mandar(TEXT("op.p.probar"));
        FAstraOperacion::Arrastrar(a,TEXT("op.p.nivel"),.94,FVector2D::ZeroVector);
        FAstraOperacion::Arrastrar(a,TEXT("op.p.t"),.71,FVector2D::ZeroVector);
        a.Zoom=1.14;a.Giro=13.;
        mandar(TEXT("op.buscar"));
    }
    if(F==3468){
        auto& d=*o.Dudas;
        Verifica(o.PruebaPiel&&FMath::Abs(o.NivelPiel-.94)<.0001&&FMath::Abs(o.RelojPiel-.71)<.0001,TEXT("Arrastrar regula profundidad y tiempo de forma independiente"));
        Verifica(d.Filas.Num()==4&&d.Banco[d.Filas[0]].Frase==18&&d.Banco[d.Filas[0]].Escena==TEXT("piel"),TEXT("El ensayo A sugiere observar la herida al retirar la aspiración"));
        o.Texto=TEXT("¿Por qué vuelve a llenarse?");mandar(TEXT("op.d.anotar"));
    }
    if(F==3472){
        auto& d=*o.Dudas;
        Verifica(hay(TEXT("op.d.enlace"))&&hay(TEXT("op.d.explicar"))&&hay(TEXT("op.d.evidencia"))&&d.Listado.Num()==0,TEXT("Se distingue qué dato o relación falta antes de guardar una duda"));
        if(!d.Ensayo){Fin();return;}
        mandar(TEXT("op.d.enlace"));
    }
    if(F==3476){
        auto& d=*o.Dudas;
        Verifica(d.Listado.Num()==1&&d.Pendientes()==1&&d.ArchivoEnsayo.Num()==1&&hay(TEXT("op.d.leer.0")),TEXT("La pregunta se conserva localmente y puede recuperarse"));
        if(!d.Ensayo||d.Listado.Num()!=1){Fin();return;}
        mandar(TEXT("op.d.cancelar"));mandar(TEXT("op.d.anotar"));mandar(TEXT("op.d.enlace"));
        Verifica(d.Listado.Num()==1&&d.ArchivoEnsayo.Num()==1,TEXT("Una anotación no se duplica en el mismo contexto"));
        o.Cambiar(a,TEXT("cuerpo"));mandar(TEXT("op.buscar"));mandar(TEXT("op.d.lista"));mandar(TEXT("op.d.leer.0"));
    }
    if(F==3480){
        auto& d=*o.Dudas;
        Verifica(o.PruebaPiel&&o.Panel==TEXT("buscar")&&o.Frase==17&&o.Texto==TEXT("¿Por qué vuelve a llenarse?")&&a.Pausa&&
            FMath::Abs(a.Giro-13.)<.001&&FMath::Abs(a.Zoom-1.14)<.001&&FMath::Abs(o.RelojPiel-.71)<.001&&FMath::Abs(o.NivelPiel-.94)<.001,
            TEXT("El cuaderno recupera pregunta, instante, profundidad, cámara y ensayo"));
        if(!d.Ensayo){Fin();return;}
        mandar(TEXT("op.d.lista"));mandar(TEXT("op.d.marca.0"));
        Verifica(d.Pendientes()==0&&d.Listado.Num()==1,TEXT("La resolución conserva la anotación"));
        mandar(TEXT("op.d.marca.0"));Verifica(d.Pendientes()==1&&d.Listado.Num()==1,TEXT("Reabrir no pierde el origen"));
        mandar(TEXT("op.cerrar"));FAstraOperacion::Abrir(a,TEXT("bypass ecoguia 4"));
    }
    if(F==3484)FAstraOperacion::Tecla(a,EKeys::F4,false);
    if(F==3488){
        Verifica(o.ClaseEco&&o.Panel==TEXT("buscar")&&hay(TEXT("op.d.ver.0")),TEXT("También se puede preguntar desde la guía de imagen"));
        mandar(TEXT("op.cerrar"));mandar(TEXT("op.inicio"));o.Dudas.Reset();
    }
