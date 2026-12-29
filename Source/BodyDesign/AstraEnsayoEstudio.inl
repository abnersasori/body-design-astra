    if(F==1652)a.Ir(TEXT("bypass mediciones"));
    if(F==1657){
        Verifica(o.Es(TEXT("mediciones"))&&hay(TEXT("op.estudio.abrir")),TEXT("Contraste disponible en mediciones pareadas"));
        mandar(TEXT("op.tiempo"),.324);if(!a.Pausa)mandar(TEXT("op.pausa"));
        Foto(TEXT("Estudio_0"));
    }
    if(F==1661)FAstraOperacion::Tecla(a,EKeys::C,false);
    if(F==1665){
        const auto& e=o.Estudio;
        Verifica(o.Lector.Activa()&&o.GrupoEstudio()&&e.Grupo==1&&e.Variante==1&&!e.Sonda&&a.Pausa&&!e.Pausa,TEXT("Abrir con la vía disponible y las resistencias calibradas"));
        Verifica(hay(TEXT("op.var.secuencia"))&&hay(TEXT("op.estudio.medida.1"))&&hay(TEXT("op.estudio.variante.2"))&&!hay(TEXT("op.estudio.foto")),TEXT("Controles exclusivos de la comparación, sin fotografías"));
        mandar(TEXT("op.var.secuencia"),.376);
    }
    if(F>=1668&&F<1740){
        const int k=(F-1668)/8,tramo=(F-1668)%8;
        const int g=k/3,v=k%3;
        if(tramo==0){
            mandar(*(TEXT("op.estudio.paso.")+FString::FromInt(g)));
            FAstraOperacion::Tecla(a,v==0?EKeys::One:v==1?EKeys::Two:EKeys::Three,false);
            mandar(*(TEXT("op.estudio.medida.")+FString::FromInt(v)));
        }
        if(tramo==3){
            const auto& e=o.Estudio;
            const double medias[3][2]={{31.2208615,23.9936057},{30.,20.},{29.3865565,19.7528342}};
            const double pi[3][2]={{1.29427899,1.35910321},{1.2860668,1.38628087},{2.25567021,2.36510133}};
            const int i=g==0?0:1;
            Verifica(e.Grupo==g&&e.Medida==v&&e.Variante==v&&e.Pausa&&FMath::Abs(e.Fraccion-.376)<1.e-5,TEXT("Conservar el punto de la gráfica al alternar condiciones"));
            Verifica(e.Publicado().Total==(g==2?212:50)&&e.Publicado().ConFraccion==(g==2?193:50)&&e.Publicado().MediaDF==(g!=2),TEXT("Estadístico y participantes por magnitud"));
            Verifica(FMath::Abs(e.Serie.Media-medias[v][i])<1.e-5&&FMath::Abs(e.Serie.IndicePI-pi[v][i])<1.e-5,TEXT("Concordancia con el ensayo independiente de dos resistencias"));
            Verifica(FMath::Abs(e.Instante().QPuente+e.Instante().QNativa-e.Instante().QLecho)<1.e-6&&a.E.Rotulos.Num()>=2,TEXT("Coherencia de las dos entradas con la salida en el campo"));
            Foto(TEXT("Estudio_")+FString::FromInt(k+1));
        }
    }
    if(F==1741){
        FAstraOperacion::Tecla(a,EKeys::D,false);
        mandar(TEXT("op.var.secuencia"),.286);
    }
    if(F==1746){
        Verifica(o.Estudio.Sonda&&o.Estudio.Pausa&&o.Estudio.Grupo==2,TEXT("Sonda de la vía abierta con datos externos"));
        Foto(TEXT("Estudio_Sonda"));
        FAstraOperacion::Tecla(a,EKeys::Right,false);
    }
    if(F==1750){
        Verifica(o.Estudio.Grupo==0&&o.Estudio.Instante().QNativa==0.,TEXT("Cierre de la entrada nativa"));
        FAstraOperacion::Tecla(a,EKeys::Left,false);
        Verifica(o.Estudio.Grupo==2,TEXT("Volver al contraste externo"));
        FAstraOperacion::Tecla(a,EKeys::R,false);
        o.Estudio.Tick(1.);
    }
    if(F==1754){
        Verifica(o.Estudio.Pausa&&!o.Estudio.Sonda&&o.Estudio.Grupo==1&&o.Estudio.Variante==1&&o.Estudio.Fraccion==0.,TEXT("Rebobinar restituye los datos, el plano y el reloj"));
        FAstraOperacion::Tecla(a,EKeys::C,false);
    }
    if(F==1759){
        Verifica(!o.Lector.Activa()&&a.Pausa&&o.Es(TEXT("mediciones"))&&FMath::Abs(a.Tiempo/a.Cap().Duracion-.324)<.005,TEXT("Misma posición de la lección al regresar"));
        a.Ir(TEXT("bypass externa"));
    }
    if(F==1765){
        Verifica(o.Es(TEXT("externa"))&&hay(TEXT("op.estudio.abrir")),TEXT("Contraste desde el grupo de referencia externa"));
        mandar(TEXT("op.estudio.abrir"));
    }
    if(F==1770){
        Verifica(o.Estudio.Grupo==2&&o.Estudio.Variante==1&&o.Estudio.Retorno==2,TEXT("Entrada directa por el registro REQUEST"));
        mandar(TEXT("op.estudio.variante.2"));mandar(TEXT("op.estudio.paso.1"));mandar(TEXT("op.estudio.volver"));o.Estudio.Tick(1.);
        Verifica(o.Estudio.Grupo==2&&o.Estudio.Variante==1,TEXT("Recuperar el grupo de entrada"));
        FAstraOperacion::Tecla(a,EKeys::F5,false);
    }
    if(F==1776){
        Verifica(!o.Lector.Activa()&&o.Enlace==5&&FMath::Abs(o.Vivo.Ciclo.Media-35.48412)<.001,TEXT("Controles de otro experimento sin reutilizar el ajuste de grupo"));
        mandar(TEXT("op.inicio"));
    }

