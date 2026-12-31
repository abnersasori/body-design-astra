    if(F==1403){
        Verifica(o.Portada(),TEXT("Las prácticas dejan libre la portada"));
        a.Ir(TEXT("bypass inversion"));
    }
    if(F==1407){
        mandar(TEXT("op.tiempo"),.228);if(!a.Pausa)mandar(TEXT("op.pausa"));
        Verifica(hay(TEXT("op.estudio.abrir")),TEXT("Invitación a estudiar las curvas de un paciente"));
        Foto(TEXT("Gong_0"));
    }
    if(F==1412)FAstraOperacion::Tecla(a,EKeys::C,false);
    if(F==1417){
        Verifica(o.Lector.Grafica()&&o.Lector.Paso==0&&a.Pausa&&hay(TEXT("op.var.secuencia")),TEXT("Entrada en TTFM sin modificar la traza de la sala"));
        Verifica(!hay(TEXT("op.estudio.foto"))&&!o.Lector.Foto,TEXT("Una imagen quirúrgica permanece oculta"));
        const double valores[]={-15.,49.,107.,72.};
        const int lagunas[]={33,15,35,0};
        int num=0;
        for(const auto& r:o.Lector.Registros){
            double suma=0.;int interpoladas=0;
            for(int i=0;i<r.Serie.Num();i++){suma+=r.Serie[i];if(r.Interpolada(i))interpoladas++;}
            Verifica(r.Completa()&&r.Publicada==valores[num]&&FMath::Abs(suma/757.-r.MediaGrafica)<.02&&interpoladas==lagunas[num],TEXT("Media de la figura y huecos del trazo   /   ")+FString::FromInt(num));
            ++num;
        }
        mandar(TEXT("op.var.secuencia"),.646);
    }
    if(F==1421){
        Verifica(o.Lector.Pausa&&FMath::Abs(o.Lector.Curso-.646)<.0001,TEXT("Un solo cursor para figura y lectura"));
        Foto(TEXT("Gong_1"));
    }
    if(F==1424)mandar(TEXT("op.estudio.detalle"));
    if(F==1438){
        o.Lector.Tick(.51);Verifica(o.Lector.Lupa==1.&&o.Lector.Pausa,TEXT("Lupa en la curva detenida"));
    }
    if(F==1441)Foto(TEXT("Gong_Ampliado"));
    if(F==1444)FAstraOperacion::Tecla(a,EKeys::Right,false);
    if(F==1448){
        Verifica(o.Lector.Paso==1&&o.Lector.Actual().Publicada==107.&&!o.Lector.Detallar,TEXT("Segunda vía medida en el mismo caso"));
        Foto(TEXT("Gong_2"));
    }
    if(F==1451){mandar(TEXT("op.estudio.paso.2"));mandar(TEXT("op.var.secuencia"),.72);}
    if(F==1455){
        Verifica(o.Lector.Paso==2&&o.Lector.Actual().Publicada==49.&&hay(TEXT("op.estudio.foto"))&&!o.Lector.Foto,TEXT("Unión en Y con foto opcional y sin asignar tiempos"));
        Foto(TEXT("Gong_3"));
    }
    if(F==1459)mandar(TEXT("op.estudio.foto"));
    if(F==1464){
        Verifica(o.Lector.Foto&&!hay(TEXT("op.var.secuencia"))&&o.Imagen(TEXT("gong_02.png"))&&o.Imagen(TEXT("gong_02.png"))->W==1500,TEXT("La fotografía seleccionada corresponde a la segunda figura"));
        Foto(TEXT("Gong_Foto"));
    }
    if(F==1467)mandar(TEXT("op.estudio.paso.3"));
    if(F==1470){
        Verifica(!o.Lector.Foto&&o.Lector.Grafica()&&o.Lector.Actual().Publicada==72.,TEXT("Salir de la foto al elegir la otra medición"));
        Foto(TEXT("Gong_4"));
    }
    if(F==1473){
        mandar(TEXT("op.var.secuencia"),.952);
        FAstraOperacion::Tecla(a,EKeys::R,false);o.Lector.Tick(.3);
        Verifica(o.Lector.TiempoAtras&&o.Lector.Curso<.952&&o.Lector.Curso>.5,TEXT("Retroceso visible sobre el papel"));
        o.Lector.Tick(1.2);
    }
    if(F==1476){
        Verifica(o.Lector.Paso==0&&o.Lector.Grafica()&&o.Lector.Curso==0.&&o.Lector.Pausa,TEXT("TTFM vuelve a la lectura de partida"));
        FAstraOperacion::Tecla(a,EKeys::Escape,false);
    }
    if(F==1482){
        Verifica(!o.Lector.Activa()&&o.Es(TEXT("inversion"))&&a.Pausa&&FMath::Abs(a.Tiempo/a.Cap().Duracion-.228)<.005,TEXT("Volvemos al momento y la pausa de la pregunta clínica"));
        a.Ir(TEXT("bypass espasmo"));
    }
    if(F==1486){mandar(TEXT("op.tiempo"),.637);mandar(TEXT("op.estudio.abrir"));}
    if(F==1491){
        Verifica(o.Lector.Angio()&&o.Lector.Tono()==1.&&hay(TEXT("op.estudio.pared")),TEXT("Angiografía inicial y segmento contraído"));
        Foto(TEXT("Vyas_1"));
    }
    if(F==1494){
        mandar(TEXT("op.estudio.detalle"));o.Lector.Tick(.52);
    }
    if(F==1498)Foto(TEXT("Vyas_Acercamiento"));
    if(F==1500){mandar(TEXT("op.estudio.pared"));mandar(TEXT("op.estudio.paso.2"));o.Lector.Tick(.41);}
    if(F==1503){
        Verifica(o.Lector.Pared&&o.Lector.Angio()&&o.Lector.Tono()>.01&&o.Lector.Tono()<.94,TEXT("La pared responde en el modelo junto a una única foto posterior"));
    }
    if(F==1506)o.Lector.Tick(2.);
    if(F==1510){
        Verifica(o.Lector.Tono()==0.&&o.Lector.Pared,TEXT("La capa media conserva plano y simula la relajación"));
        Foto(TEXT("Vyas_2_Pared"));
    }
    if(F==1514)mandar(TEXT("op.estudio.pared"));
    if(F==1518)Foto(TEXT("Vyas_2"));
    if(F==1521){mandar(TEXT("op.estudio.volver"));o.Lector.Tick(2.);}
    if(F==1525){
        Verifica(o.Lector.Tono()==1.&&o.Lector.Paso==1,TEXT("Vuelve la primera angiografía sin inventar otro registro"));
        mandar(TEXT("op.estudio.paso.3"));
    }
    if(F==1531){
        Verifica(!o.Lector.Angio()&&o.Lector.Paso==3&&!hay(TEXT("op.estudio.pared"))&&!hay(TEXT("op.estudio.detalle")),TEXT("Seguimiento escrito y ECG anterior separados"));
        Foto(TEXT("Vyas_3"));
    }
    if(F==1535)mandar(TEXT("op.estudio.paso.0"));
    if(F==1538)Foto(TEXT("Vyas_0"));
    if(F==1539){
        Verifica(o.Lector.Paso==0&&hay(TEXT("op.estudio.detalle")),TEXT("V2 solo en el ECG de las primeras dos horas"));
        FAstraOperacion::Tecla(a,EKeys::D,false);o.Lector.Tick(.55);
    }
    if(F==1541){
        Verifica(o.Lector.Detallar&&o.Lector.Lupa==1.,TEXT("Ampliar la derivación V2 del ECG inicial"));
        Foto(TEXT("Vyas_V2"));
    }
    if(F==1542){mandar(TEXT("op.estudio.paso.1"));mandar(TEXT("op.estudio.red"));}
    if(F==1547){
        Verifica(!o.Lector.Activa()&&o.Enlace==1&&o.Vivo.U.Tono==0.,TEXT("La maqueta de radio sigue sin parámetros del paciente"));
        mandar(TEXT("op.red.cerrar"));
    }
    if(F==1553){
        Verifica(o.Es(TEXT("espasmo"))&&o.Enlace<0&&FMath::Abs(a.Tiempo/a.Cap().Duracion-.637)<.04,TEXT("Del circuito se vuelve al mismo momento del caso"));
        a.Ir(TEXT("bypass heparina"));
    }
    if(F>=1558&&F<1638){
        const int k=(F-1558)/8,tramo=(F-1558)%8;
        constexpr double claves[]={1.6,2.04,2.8,3.46,4.13,5.13,5.43,5.81,6.43,7.14};
        const double marca=claves[k];const int parte=int(marca);
        if(tramo==0&&a.Cap().Inicio.Num()>=8){
            if(!a.Pausa)mandar(TEXT("op.pausa"));
            const double t0=a.Cap().Inicio[parte],t1=parte==7?a.Cap().Duracion:a.Cap().Inicio[parte+1];
            mandar(TEXT("op.tiempo"),FMath::Lerp(t0,t1,marca-parte)/a.Cap().Duracion);
        }
        if(tramo==4){
            Verifica(o.Es(TEXT("heparina"))&&o.Frase==parte&&a.Cap().Fuentes.Num()==5&&a.E.Piel[0].V.Num()>800&&a.E.Rotulos.Num()>=2,TEXT("Escala en la misma lección de coagulación   /   ")+FString::FromInt(k));
            if(k==1||k==4||k==9)Verifica(o.Pieza==-1&&o.Foco<.001,TEXT("Cambio de escala limpia la selección anterior"));
            if(parte==2||parte==3)Verifica(a.E.Piel[0].V.Num()>60000&&o.AltoCM<.00001,TEXT("Estructura experimental 1TB6 en unidades moleculares"));
            if(parte>=4&&parte<=6)Verifica(a.E.Rotulos.Num()==4&&o.AltoCM>1.&&o.AltoCM<10.,TEXT("Imán, lector, sangre y tubo en el corte de ACT"));
            Foto(TEXT("ACT_")+FString::FromInt(k));
        }
        if(tramo==6&&(k==0||k==3||k==8))mandar(TEXT("op.pieza.0"));
    }
    if(F==1639)mandar(TEXT("op.fuentes"));
    if(F==1643){
        Verifica(hay(TEXT("op.fuente.4")),TEXT("Fuentes del cristal y el método de detección"));
        Foto(TEXT("ACT_fuentes"));
    }
    if(F==1646)mandar(TEXT("op.inicio"));
