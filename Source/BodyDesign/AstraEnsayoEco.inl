    if(F==2427)a.Ir(TEXT("bypass via"));
    if(F==2431){
        Verifica(hay(TEXT("op.estudio.abrir")),TEXT("Exploración disponible desde el perfil"));
        FAstraOperacion::Tecla(a,EKeys::C,false);
        mandar(TEXT("op.var.eco.via"),.57);
    }
    if(F==2435){
        Verifica(o.EcoAbierta()&&o.Eco.Vista.Plano==0&&o.Eco.Vista.Pausa&&FMath::Abs(o.Eco.Vista.Recorrido-.57)<1.e-6,TEXT("Recorrido de la sonda con control independiente"));
        Foto(TEXT("Eco_0"));
    }
    if(F==2439){
        FAstraOperacion::Tecla(a,EKeys::Two,false);mandar(TEXT("op.var.eco.via"),.79);
        mandar(TEXT("op.eco.ver.2"));
    }
    if(F==2443){
        Verifica(o.Eco.Vista.Plano==1&&o.Eco.Vista.Parte==2&&o.Anclas.Num()==a.E.Rotulos.Num()+6,TEXT("La figura selecciona la mitral y su referencia en el modelo"));
        Foto(TEXT("Eco_1"));
    }
    if(F==2446){FAstraOperacion::Tecla(a,EKeys::D,false);o.Eco.Tick(.88);}
    if(F==2449){
        Verifica(o.Eco.Lupa>.99&&o.Eco.Vista.Detalle,TEXT("Aumento sobre la misma referencia"));
        Foto(TEXT("Eco_2"));
    }
    if(F==2453){
        FAstraOperacion::Tecla(a,EKeys::Three,false);
        FAstraOperacion::Tecla(a,EKeys::A,false);
    }
    if(F==2457){
        Verifica(o.Eco.Vista.Par==0&&o.Eco.Vista.Cuadro()==14&&o.Eco.Vista.Pausa&&FMath::Abs(o.Eco.Vista.Atlas-.13)<.00001,TEXT("Instante A de Jan y llenado ilustrativo"));
        Foto(TEXT("Eco_3"));
    }
    if(F==2461){
        FAstraOperacion::Tecla(a,EKeys::B,false);
        FAstraOperacion::Tecla(a,EKeys::D,false);o.Eco.Tick(1.1);
    }
    if(F==2465){
        Verifica(o.Eco.Vista.Par==1&&o.Eco.Vista.Cuadro()==24&&o.Eco.Vista.Pausa&&FMath::Abs(o.Eco.Vista.Atlas-.4)<.00001,TEXT("Instante B de Jan y expulsión ilustrativa"));
        Foto(TEXT("Eco_4"));
    }
    if(F==2469){
        for(int i=0;i<136;i++){
            mandar(TEXT("op.var.eco.video"),i/135.);
            Verifica(o.Eco.Vista.Par==-1&&o.Eco.Vista.Cuadro()==i&&o.Eco.Vista.Pausa&&FMath::Abs(o.Eco.Vista.Atlas-.4)<.00001,FString::Printf(TEXT("Cuadro %d    /   El modelo queda inmóvil"),i+1));
        }
        mandar(TEXT("op.var.eco.video"),.62);mandar(TEXT("op.var.eco.atlas"),.71);
    }
    if(F==2473){
        Verifica(o.Eco.Vista.Cuadro()==84&&FMath::Abs(o.Eco.Vista.Atlas-.568)<1.e-5,TEXT("Deslizar el reloj del atlas conserva el cuadro de Jan"));
        Foto(TEXT("Eco_5"));
    }
    if(F==2477){
        FAstraOperacion::Tecla(a,EKeys::Up,false);
        Verifica(o.Eco.Vista.Cuadro()==85,TEXT("Avance manual de un cuadro"));
        FAstraOperacion::Tecla(a,EKeys::R,false);o.Eco.Tick(.23);
        Verifica(o.Eco.Restante>0.&&o.Eco.Vista.Cuadro()<85&&o.Eco.Vista.Cuadro()>0,TEXT("Retroceso visible"));
        o.Eco.Tick(1.);
    }
    if(F==2481){
        Verifica(o.Eco.Vista.Cuadro()==0&&o.Eco.Vista.Pausa&&!o.Eco.Vista.Detalle,TEXT("Vuelta a la referencia de la lectura libre"));
        mandar(TEXT("op.estudio.salir"));
    }
    if(F==2485){
        Verifica(o.Es(TEXT("via"))&&!o.Lector.Activa(),TEXT("El visor recuerda la escena desde la que se ingresó"));
        a.Ir(TEXT("bypass latido"));mandar(TEXT("op.var.video"),24./135.);
    }
    if(F==2489){
        Verifica(FMath::Abs(o.TiempoVideo-.96)<.00001&&FMath::Abs(o.Reloj)<.00001,TEXT("Relojes independientes antes de entrar al visor"));
        mandar(TEXT("op.estudio.abrir"));
    }
    if(F==2492){
        Verifica(o.EcoAbierta()&&o.Eco.Vista.Cuadro()==24&&o.Eco.Vista.Pausa,TEXT("Desde el video manual se recupera el cuadro"));
        mandar(TEXT("op.eco.a"));mandar(TEXT("op.estudio.salir"));
    }
    if(F==2496){
        Verifica(o.Es(TEXT("latido"))&&o.Manual&&o.Fijo&&FMath::Abs(o.TiempoVideo-.96)<.00001&&FMath::Abs(o.Reloj)<.00001,TEXT("Volver a la misma pareja de relojes sin imponer identidad"));
        mandar(TEXT("op.inicio"));
    }

