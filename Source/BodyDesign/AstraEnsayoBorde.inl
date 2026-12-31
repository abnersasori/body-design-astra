    // Una sola instancia. Entrada al plano anclado, comparación y regreso con cámara.
    if(F==3492){
        Verifica(o.FichasBorde.Num()==25,TEXT("El recorrido de incisión incluye 25 momentos completos"));
        if(o.FichasBorde.Num()!=25){Fin();return;}
        FAstraOperacion::Abrir(a,TEXT("bypass incision"));a.MoverTiempo(8.30);
        if(!a.Pausa)a.CambiarPausa();
        a.Giro=3.;a.Zoom=1.09;
    }
    if(F==3496){
        Verifica(!o.N().Limite.Contains(TEXT("omite sangre"))&&o.N().Limite.Contains(TEXT("gota")),TEXT("La información del paso corresponde al modelo actual de la piel"));
        Verifica(o.EsPasoBorde()&&o.DobleBorde()&&hay(TEXT("op.borde")),TEXT("Dos planos nativos se abren en el paso de incisión"));
        FAstraOperacion::Tecla(a,EKeys::B,false);
    }
    if(F==3500){
        Verifica(o.ClaseBorde&&o.ClasePiel&&a.Cap().Id==TEXT("by_borde")&&o.VueltaPiel.Id==TEXT("incision")&&o.VueltaPiel.Pausa,TEXT("El detalle conserva el instante clínico"));
        Verifica(a.Cap().Frases.Num()==25&&a.Cap().Inicio.Num()==25&&FMath::Abs(a.Cap().Duracion-6647./24.)<.001,TEXT("Voz y cuadros de la incisión en dos escalas"));
        Verifica(hay(TEXT("op.p.ir.23"))&&hay(TEXT("op.p.fuente"))&&hay(TEXT("op.p.pausa")),TEXT("Siete secciones y fuente accesibles en la vista"));
        Verifica(!FAstraOperacion::Abrir(a,TEXT("bypass borde 26"))&&!FAstraOperacion::Abrir(a,TEXT("bypass borde 0"))&&!FAstraOperacion::Abrir(a,TEXT("bypass borde 09")),TEXT("Se descartan órdenes fuera del intervalo o con doble interpretación"));
    }
    if(F>=3504&&F<3604){
        const int j=(F-3504)/4;
        if((F-3504)%4==0){
            const FString cmd=TEXT("bypass borde ")+FString::FromInt(j+1);
            const bool carga=FAstraOperacion::Abrir(a,cmd);
            Verifica(carga&&o.ClaseBorde&&o.Frase==j,TEXT("Frase narrada de la incisión ")+cmd);
            if(carga){
                if(!a.Pausa)a.CambiarPausa();
                const auto& c=a.Cap();
                a.MoverTiempo(FMath::Lerp(c.Inicio[j],c.Inicio.IsValidIndex(j+1)?c.Inicio[j+1]:c.Duracion,.6));
            }
        }else if((F-3504)%4==3){
            const auto& g=a.E.Piel[0];
            bool ok=o.ClaseBorde&&o.Frase==j&&o.AltoCM>0.&&a.E.Rotulos.Num()>0&&o.DobleBorde()==(j!=7&&j!=8);
            ok=ok&&g.V.Num()>1600&&g.I.Num()>3200&&g.N.Num()==g.V.Num()&&g.C.Num()==g.V.Num();
            for(const auto& r:a.E.Rotulos)if(r.Ancla.ContainsNaN())ok=false;
            for(const auto& v:g.V)if(v.ContainsNaN())ok=false;
            for(const auto& v:g.N)if(v.ContainsNaN())ok=false;
            for(int id:g.I)if(!g.V.IsValidIndex(id))ok=false;
            Verifica(ok,TEXT("Geometría, cámara y referencias simultáneas del corte ")+FString::FromInt(j+1));
        }
    }
    if(F==3604)FAstraOperacion::Tecla(a,EKeys::B,false);
    if(F==3608){
        Verifica(o.Es(TEXT("incision"))&&!o.ClaseBorde&&a.Pausa&&FMath::Abs(a.Tiempo-8.30)<.001&&FMath::Abs(a.Giro-3.)<.001&&FMath::Abs(a.Zoom-1.09)<.001,TEXT("B recupera la incisión, el tiempo y la cámara"));
        FAstraOperacion::Abrir(a,TEXT("bypass piel 7"));
        if(!a.Pausa)a.CambiarPausa();
        a.MoverTiempo(a.Cap().Inicio[6]+.7);a.Giro=-5.1;
    }
    if(F==3612)FAstraOperacion::Tecla(a,EKeys::B,false);
    if(F==3616){
        Verifica(o.ClaseBorde&&o.VuelveAPiel,TEXT("También se accede desde la lámina de la clase de piel"));
        mandar(TEXT("op.p.ir.11"));
        FAstraOperacion::Tecla(a,EKeys::F4,false);
    }
    if(F==3620){
        const auto& d=*o.Dudas;
        bool valida=d.Filas.Num()==4;
        if(valida)for(int i:d.Filas)if(!d.Banco.IsValidIndex(i)||d.Banco[i].Escena!=TEXT("borde")||d.Banco[i].Frase==11)valida=false;
        Verifica(valida,TEXT("F4 desde el capilar mantiene el recorrido y ofrece cuatro vistas enlazadas"));
        mandar(TEXT("op.cerrar"));FAstraOperacion::Tecla(a,EKeys::B,false);
    }
    if(F==3624){
        Verifica(o.ClasePiel&&!o.ClaseBorde&&o.Frase==6&&a.Pausa&&FMath::Abs(a.Tiempo-a.Cap().Inicio[6]-.7)<.002&&FMath::Abs(a.Giro+5.1)<.001,TEXT("Se conserva el encuadre al regresar a la micrografía"));
        FAstraOperacion::Abrir(a,TEXT("bypass borde 19"));
        FAstraOperacion::Tecla(a,EKeys::P,false);
    }
    if(F==3628){
        Verifica(o.ClaseBorde&&o.PruebaPiel&&o.ControlPiel,TEXT("El ensayo de control usa la misma abertura"));
        const double relojGuardado=o.RelojPiel;
        FAstraOperacion::Tecla(a,EKeys::A,false);
        Verifica(!o.ControlPiel&&o.FraseObservable()==15&&o.RelojPiel==relojGuardado,TEXT("A mantiene el reloj y relaciona la aspiración con su fuente"));
        FAstraOperacion::Tecla(a,EKeys::B,false);
        Verifica(o.ControlPiel&&o.FraseObservable()==18&&o.RelojPiel==relojGuardado,TEXT("B actualiza la consulta del control sin salir de la prueba"));
        FAstraOperacion::Tecla(a,EKeys::P,false);
        FAstraOperacion::Tecla(a,EKeys::F,false);
    }
    if(F==3632){
        Verifica(o.ClaseBorde&&o.Frase==18&&o.Panel==TEXT("fuentePiel"),TEXT("La cita de control no altera el tiempo de la comparación"));
        mandar(TEXT("op.p.origen"));
    }
    if(F==3636){
        Verifica(o.ClasePiel&&!o.ClaseBorde&&o.Frase==19,TEXT("La fuente lleva a la explicación de control de la otra lección"));
        mandar(TEXT("op.inicio"));o.Dudas.Reset();
    }


    static FVector2D proyeccionDeEntrada(-1.,-1.);
    static double encuadreInicial=0.;
    auto posicionDeGota=[&](){
        for(int j=0;j<a.E.Rotulos.Num();++j)
            if(a.E.Rotulos[j].Texto==TEXT("Primera gota")&&o.Anclas.IsValidIndex(j))return o.Anclas[j];
        return FVector2D(-1.,-1.);
    };
    if(F==3640){
        Verifica(o.Enlace<0&&o.Portada()&&hay(TEXT("op.buscar")),TEXT("Retorno completo desde el ensayo anterior"));
        FAstraOperacion::Abrir(a,TEXT("bypass incision"));o.Auto=true;
        if(!a.Pausa)a.CambiarPausa();
        a.MoverTiempo(a.Cap().Inicio[2]-.00001);a.PararVoz();
    }
    if(F==3642){
        proyeccionDeEntrada=posicionDeGota();encuadreInicial=o.AltoCM;
        Verifica(proyeccionDeEntrada.X>0.&&proyeccionDeEntrada.Y>0.&&encuadreInicial>0.,
            TEXT("La gota tiene una posición visible antes de acercar la cámara"));
        if(a.Pausa)a.CambiarPausa();
        a.PararVoz();
    }
    if(F==3645){
        Verifica(o.ClaseBorde&&o.SeguimosIncision&&o.Frase==3&&o.VueltaPiel.Id==TEXT("incision")&&!a.Pausa,
            TEXT("La primera gota activa la ampliación sin pedir un comando"));
        if(o.ClaseBorde){
            if(!a.Pausa)a.CambiarPausa();
            a.MoverTiempo(a.Cap().Inicio[3]);a.PararVoz();
        }
    }
    if(F==3646&&o.ClaseBorde){
        const FVector2D siguiente=posicionDeGota();
        const double diferencia=(siguiente-proyeccionDeEntrada).Size()/FMath::Max(1.,o.An);
        const double razon=o.AltoCM/FMath::Max(.01,encuadreInicial);
        Informe(FString::Printf(TEXT("UNION  desplazamiento_sobre_ancho=%.9f altura_relativa=%.8f"),diferencia,razon));
        Verifica(siguiente.X>0.&&diferencia<.001&&FMath::Abs(1.-razon)<.002,
            TEXT("La primera imagen ampliada conserva la posición y el tamaño de la gota"));
        a.MoverTiempo(a.Cap().Inicio[3]+.70);
    }
    if(F==3647&&o.ClaseBorde){
        Verifica(FMath::Abs(o.PX/o.An-.283)<.0001&&o.AltoCM<encuadreInicial,
            TEXT("La cámara se acerca gradualmente a la misma gota"));
        a.MoverTiempo(a.Cap().Inicio[3]+1.41);
    }
    if(F==3648&&o.ClaseBorde){
        Verifica(FMath::Abs(o.PX/o.An-.293)<.0001&&o.AltoCM<encuadreInicial*.82,
            TEXT("El encuadre termina en la ampliación sin arrastrar el panel de lectura"));
        a.MoverTiempo(a.Cap().Duracion-.005);
    }
    if(F==3649&&o.ClaseBorde){
        Verifica(FMath::Abs(o.PX/o.An-.273)<.0001&&FMath::Abs(o.AltoCM-23.3)<.02,
            TEXT("Se recupera la cámara del tórax antes de continuar al esternón"));
        if(a.Pausa)a.CambiarPausa();
        a.PararVoz();
    }
    if(F==3650){
        Verifica(a.Cap().Id==TEXT("by_esternon")&&!o.ClaseBorde&&!o.SeguimosIncision&&!a.Pausa,
            TEXT("La ampliación automática da paso al esternón sin volver a cortar la piel"));
        FAstraOperacion::Abrir(a,TEXT("bypass incision"));o.Auto=false;
        if(a.Pausa)a.CambiarPausa();
        a.MoverTiempo(a.Cap().Inicio[2]-.005);a.PararVoz();
    }
    if(F==3655){
        Verifica(o.EsPasoBorde()&&!o.SeguimosIncision&&o.Frase==2,
            TEXT("En modo paso a paso se conserva la incisión breve y su doble vista"));
        o.Auto=true;
        a.MoverTiempo(a.Cap().Inicio[2]-.005);a.PararVoz();
    }
    if(F==3660){
        Verifica(o.SeguimosIncision&&o.Frase==3,TEXT("La repetición devuelve la cámara al primer sangrado"));
        if(o.ClaseBorde)FAstraOperacion::Tecla(a,EKeys::B,false);
    }
    if(F==3665){
        Verifica(o.EsPasoBorde()&&!a.Pausa&&o.DetalleYaVisto&&!o.SeguimosIncision&&o.Frase==2,
            TEXT("B permite omitir el resto de la ampliación sin bloquear la operación"));
        FAstraOperacion::Abrir(a,TEXT("bypass borde 25"));
        if(a.Pausa)a.CambiarPausa();
        a.MoverTiempo(a.Cap().Duracion-.005);a.PararVoz();
    }
    if(F==3670){
        Verifica(o.ClaseBorde&&a.Pausa&&!o.SeguimosIncision,TEXT("La lección abierta por su nombre termina en la misma pantalla"));
        mandar(TEXT("op.inicio"));o.Dudas.Reset();
    }
