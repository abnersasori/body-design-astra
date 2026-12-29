#include "AstraEnParalelo.h"
#include "AstraDetalleO2.h"
#include "AstraViajeOxigeno.h"
#include "AstraCineTorax.h"
#include "AstraEstudioOptico.h"
#include "AstraEscalas.h"
#include "AstraRed.h"

void AstraEnsayaZoom(FAstraAtlas& a,int32 f,TFunctionRef<void(bool,const FString&)> v,TFunctionRef<void(const FString&)> foto){
    auto ok=[&](bool prueba,const FString& etiqueta){v(prueba,TEXT("Funciones por escala    ")+etiqueta);};
    auto visible=[&](const TCHAR* id){
        return a.Areas.ContainsByPredicate([&](const FAstraPick& k){
            return k.Codigo==id&&k.Caja.Left>=-.01&&k.Caja.Right<a.Ancho+.01&&k.Caja.Top>=-.01&&k.Caja.Bottom<a.Alto+.01;
        });
    };
    auto abrir=[&](const TCHAR* clave){
        if(FAstraCaminos::Activo(a))a.Tecla(EKeys::Escape);
        if(a.Vista)AstraPerspectiva::Cerrar(a,false);
        a.Ir(clave);
    };
    if(f==0)abrir(TEXT("7YNI"));
    if(f==42)abrir(TEXT("alveolo 3d"));
    if(f==52)abrir(TEXT("tabique alveolar"));
    if(f==66)abrir(TEXT("6JXH"));
    if(f==74)a.Tocar(TEXT("ver.ox.evidencia"));
    if(f==76&&a.Vista&&a.Vista->Paralelos){
        auto d=a.Vista->Paralelos;
        ok(d->Viaje&&d->Viaje->Evidencia&&visible(TEXT("ver.ox.cita"))&&visible(TEXT("ver.ox.modelo")),TEXT("método, interpretación y límites de 5YLU"));
        ok(d->Viaje&&d->Viaje->Segmentos>0&&visible(TEXT("ver.ox.umbral"))&&visible(TEXT("ver.ox.senal"))&&visible(TEXT("ver.ox.mapa")),TEXT("mapa de rayos X y modelo en superposición"));
        foto(TEXT("zoom_09b_procedencia"));
    }
    if(f==77)abrir(TEXT("5YLU"));
    if(f==82){
        abrir(TEXT("impedancia"));
        ok(a.Proteinas.IsValid()&&!a.Vista,TEXT("laboratorio de impedancia aislado"));
        return;
    }
    if(f==83){
        ok(a.Proteinas.IsValid(),TEXT("impedancia conserva el laboratorio original"));
        abrir(TEXT("impedancia 3d"));
    }
    if(f==91)abrir(TEXT("destinos o35"));
    if(f==100)abrir(TEXT("destinos b48"));
    if(f==108)abrir(TEXT("destinos b110"));
    if(f==116)abrir(TEXT("turbina"));
    if(f==125)abrir(TEXT("destinos b155"));
    if(f==134)abrir(TEXT("diagnostico 00:00"));
    if(f==168)abrir(TEXT("torax 00:00"));
    if(f==188)abrir(TEXT("7YNI"));
    if(f==191)a.Tocar(TEXT("ver.ox.evidencia"));
    if(f==225)abrir(TEXT("senales 1A6M"));
    if(f==236)abrir(TEXT("integral 09:09:18"));
    if(f==240)abrir(TEXT("integral 02:54:30"));
    if(f==244)abrir(TEXT("integral 11:17:56"));
    if(f==248)abrir(TEXT("integral 10:19:48"));
    if(f==252)abrir(TEXT("integral 09:06:12"));
    if(f>=252&&f<258){
        if(f==255){
            ok(FAstraCaminos::Activo(a)&&a.Caminos->Pos.Id==TEXT("proteina_pepsina")&&a.Caminos->Pos.Paso==64,TEXT("reloj integral al laboratorio de proteínas"));
            if(FAstraCaminos::Activo(a))a.Tecla(EKeys::Escape);
        }
        return;
    }
    if(f==258){
        if(a.Vista)AstraPerspectiva::Cerrar(a,false);
        a.Ver(a.Indice.FindRef(TEXT("p_aire")),0.);
        ok(!a.Vista&&a.Cap().Id==TEXT("p_aire"),TEXT("la clase regresa al cuerpo"));
        return;
    }
    if(f==259)abrir(TEXT("tabique alveolar"));
    if(f==274)abrir(TEXT("alveolar 9"));
    if(f==484)abrir(TEXT("enac"));
    if(f==489)abrir(TEXT("bomba alveolar"));
    if(f==493)abrir(TEXT("alveolar capitulo 6"));
    if(f==497)abrir(TEXT("alveolar 00:00"));
    if(f==501)abrir(TEXT("integral 11:48:30"));
    if(f==506)abrir(TEXT("mapa 7e21"));
    if(f==550)abrir(TEXT("mapa 7e20"));
    if(f==554)abrir(TEXT("mapa 7e1z"));
    if(f==576)abrir(TEXT("bolsillo atp"));
    if(f==594)abrir(TEXT("crio bomba"));
    if(f==615)abrir(TEXT("criomapa 9"));
    if(f==688)abrir(TEXT("criomapa capitulo 5"));
    if(f==692)abrir(TEXT("criomapa 00:00"));
    if(f==696)abrir(TEXT("integral 11:56:14"));
    if(f==701){
        if(FAstraCaminos::Activo(a))a.Tecla(EKeys::Escape);
        if(a.Vista)AstraPerspectiva::Cerrar(a,false);
        a.Ver(a.Indice.FindRef(TEXT("p_aire")),0.);
        ok(!a.Vista&&a.Cap().Id==TEXT("p_aire"),TEXT("salida al cuerpo después de la visita alveolar"));
    }
    if(f>700)return;
    if(!a.Vista||!a.Vista->Paralelos||!a.Vista->Relato){
        if(f%4==2)ok(false,TEXT("sin vista   ")+FString::FromInt(f));
        return;
    }
    auto& d=*a.Vista->Paralelos;auto& r=*a.Vista->Relato;
    auto pasar=[&](int n,double fr){
        if(n<0||!r.Inicio.IsValidIndex(n)){ok(false,TEXT("paso ausente"));return;}
        double desde=r.Inicio[n],hasta=r.Inicio.IsValidIndex(n+1)?r.Inicio[n+1]:r.Total;
        d.Saltar(a,FMath::Lerp(desde,hasta,fr),false);
    };
    auto accion=[&](const TCHAR* k,double l=.5){return AstraParalelos::Orden(a,k,l);};
    auto zoom=[&](int paso,int nivel){return d.Viaje&&d.Viaje->Actual==nivel&&d.Valor(TEXT("pasoO2"))==paso&&d.Focal>0.;};
    if(f==5){
        ok(d.Fichas.Num()==355&&d.Bloques.Num()==43&&d.Retos.Num()==22&&d.Curso==2&&r.Pausa,TEXT("355 explicaciones, 43 capítulos y 22 preguntas"));
        ok(zoom(102,4)&&d.Viaje->Fuente.Contains(TEXT("7YNI"))&&d.Puntos.Num()>=1,TEXT("7YNI desde la barra"));
        ok(visible(TEXT("ver.ox.nivel.3"))&&visible(TEXT("ver.ox.nivel.4"))&&visible(TEXT("ver.ox.corte")),TEXT("mandos ligados a la proteína"));
        foto(TEXT("zoom_01_7yni"));
    }
    if(f==6){a.Tocar(TEXT("ver.ox.nivel.3"));}
    if(f==9){ok(zoom(102,3)&&r.Pausa,TEXT("de SGLT1 al enterocito"));foto(TEXT("zoom_02_enterocito"));}
    if(f==10)a.Tocar(TEXT("ver.ox.nivel.2"));
    if(f==13){ok(zoom(102,2)&&d.Viaje->Fuente.Contains(TEXT("TotalSegmentator")),TEXT("tomografía del intestino"));foto(TEXT("zoom_03_ct"));}
    if(f==14)a.Tocar(TEXT("ver.ox.nivel.1"));
    if(f==17){ok(zoom(102,1)&&d.Viaje->SoloAtlas,TEXT("irrigación de la región"));foto(TEXT("zoom_04_arteria"));}
    if(f==18){a.Tocar(TEXT("ver.ox.nivel.0"));}
    if(f==20){ok(zoom(102,0),TEXT("ubicación en el cuerpo"));a.Tocar(TEXT("ver.ox.nivel.4"));}
    if(f==21){accion(TEXT("ver.ox.corte"),.93);a.Tecla(EKeys::E);}
    if(f==25){ok(d.Escalas&&visible(TEXT("ver.esc.ir.0")),TEXT("menú contextual E"));foto(TEXT("zoom_05_miradas"));}
    if(f==26)a.Tecla(EKeys::Escape);
    if(f==28)a.Tecla(EKeys::Q);
    if(f==31){
        ok(d.Ejercicio&&d.Retos.IsValidIndex(d.Pregunta)&&visible(TEXT("ver.esc.resp.0")),TEXT("pregunta más próxima a la escena"));
        a.Tecla(EKeys::Two);
    }
    if(f==34){ok(d.Ejercicio&&d.Opcion==1&&visible(TEXT("ver.esc.prueba")),TEXT("corrección de opción con referencia"));foto(TEXT("zoom_06_reto"));}
    if(f==35)a.Tecla(EKeys::Escape);
    if(f==36)a.Tocar(TEXT("ver.par.diagnostico"));
    if(f==38){ok(d.Curso==3&&d.Regresos.Num()>0,TEXT("ir a diagnóstico y recordar la cámara"));a.Tecla(EKeys::Escape);return;}
    if(f==41)ok(zoom(102,4)&&r.Pausa&&FMath::Abs(d.Viaje->Corte-.93)<.00001,TEXT("retorno exacto a la proteína y el corte"));
    if(f==45){ok(zoom(17,2)&&d.Viaje->TipoPlano==TEXT("micro")&&d.Puntos.Num()>0,TEXT("microtomografía CTR2"));accion(TEXT("ver.ox.corte"),.76);}
    if(f==49){ok(d.Viaje&&FMath::Abs(d.Viaje->ValorRegla-.76)<.001,TEXT("recorrer microtomografía"));foto(TEXT("zoom_07_microtc"));}
    if(f==55){ok(zoom(21,3)&&d.Viaje->Numero==TEXT("60"),TEXT("gradiente inicial de oxígeno"));accion(TEXT("ver.ox.prueba"),.78);}
    if(f==58){ok(d.Viaje&&d.Viaje->Numero==TEXT("22")&&r.Pausa,TEXT("cambio controlado del gradiente"));foto(TEXT("zoom_08_fick"));}
    if(f==59)a.Tecla(EKeys::SpaceBar);
    if(f==61){ok(d.Viaje&&d.Viaje->Manual<0&&d.Viaje->Ajuste<0.&&!r.Pausa,TEXT("restauración de la voz y condiciones de entrada"));}
    if(f==69){
        ok(d.Viaje&&d.Viaje->Fuente.Contains(TEXT("6JXH"))&&d.Viaje->Numero==TEXT("2,56"),TEXT("distancia del potasio al oxígeno en 6JXH"));
        accion(TEXT("ver.ox.comparar"));accion(TEXT("ver.ox.corte"),.78);
    }
    if(f==73){ok(d.Viaje&&d.Viaje->Fuente.Contains(TEXT("5YLU"))&&d.Viaje->Comparar,TEXT("segundo cristal con vonoprazán"));foto(TEXT("zoom_09_5ylu"));}
    if(f==80){ok(d.Viaje&&d.Viaje->Fuente.Contains(TEXT("5YLU")),TEXT("entrada directa a 5YLU"));foto(TEXT("zoom_10_inhibidor"));}
    if(f==86){ok(!a.Proteinas&&d.Viaje&&d.Viaje->TipoPlano==TEXT("sonda"),TEXT("medición sincronizada de impedancia y pH"));foto(TEXT("zoom_11_sonda"));}
    if(f==96||f==104||f==112||f==120||f==130){
        int g=f==130?4:f==120?2:f==104?3:1;
        ok(d.Curso==2&&!d.Viaje&&d.DetalleO2&&d.DetalleO2->Grupo==g&&d.DetalleO2->Lista(),TEXT("maquinaria celular    ")+FString::FromInt(f));
        if(f==120)a.Tecla(EKeys::SpaceBar);
        foto(TEXT("zoom_12_motor_")+FString::FromInt(f));
    }
    if(f==137){
        ok(d.Curso==3&&d.Retos.Num()==14&&d.Fichas.Num()==125&&d.Bloques.Num()==10,TEXT("módulo de diagnóstico"));
        pasar(7,.58);
    }
    if(f==141){ok(d.Optica&&d.Optica->TieneLente(),TEXT("cámara en la vía aérea"));accion(TEXT("ver.opt.camara"),.77);}
    if(f==145){ok(d.Optica&&FMath::Abs(d.Optica->FaseLocal-.77)<.001,TEXT("avanzar la cámara en pausa"));foto(TEXT("zoom_13_endoscopio"));}
    if(f==146)pasar(9,.53);
    if(f==151){ok(d.Optica&&d.Optica->TieneMedio(),TEXT("cambio a imagen broncoscópica"));foto(TEXT("zoom_14_carina"));accion(TEXT("ver.opt.guia"));}
    if(f==154){ok(d.Optica&&!d.Optica->Guia,TEXT("retirar la guía para leer la imagen original"));foto(TEXT("zoom_15_original"));}
    if(f==155)a.Tecla(EKeys::Q);
    if(f==158){ok(d.Ejercicio&&d.Retos.IsValidIndex(d.Pregunta),TEXT("lectura sin respuesta revelada"));a.Tecla(EKeys::Three);}
    if(f==161){ok(d.Opcion==2,TEXT("respuesta en diagnóstico"));a.Tocar(TEXT("ver.esc.prueba"));}
    if(f==166)ok(!d.Ejercicio&&d.Curso==3&&d.Regresos.Num()>0,TEXT("saltar desde la respuesta al modelo"));
    if(f==172){ok(d.Curso==4&&d.Torax&&d.Torax->Lista(),TEXT("modelo torácico con material de tejido"));accion(TEXT("ver.pbr.panel"));}
    if(f==175){ok(d.Torax&&d.Torax->Panel,TEXT("inspección de la luz"));accion(TEXT("ver.pbr.liso"));}
    if(f==179){ok(d.Torax&&d.Torax->Liso,TEXT("comparación de la superficie"));foto(TEXT("zoom_16_material"));accion(TEXT("ver.pbr.liso"));}
    if(f==181){a.Tecla(EKeys::E);}
    if(f==185){ok(d.Escalas&&AstraEscalas::TemaActual(d).Len()>0,TEXT("navegación desde el tórax"));foto(TEXT("zoom_17_torax"));}
    if(f==186)a.Tecla(EKeys::Escape);
    if(f==194){
        ok(d.Viaje&&d.Viaje->Evidencia&&d.Viaje->Segmentos>2&&visible(TEXT("ver.esc.instrumento")),TEXT("mapa del azúcar, artículo y clase"));
        foto(TEXT("zoom_18_sglt1"));
        accion(TEXT("ver.ox.senal"));
    }
    if(f==197){
        ok(d.Viaje&&d.Viaje->Senal==2&&d.Viaje->Segmentos>2&&d.Puntos.Num()==0,TEXT("aislar señal de criomicroscopía"));
        accion(TEXT("ver.ox.umbral"));
    }
    if(f==199){
        ok(d.Viaje&&d.Viaje->Umbral==1&&d.Viaje->Segmentos>0,TEXT("comparar corte bajo"));
        foto(TEXT("zoom_19_solo_mapa"));
    }
    if(f==200)accion(TEXT("ver.ox.senal"));
    if(f==203){
        ok(d.Viaje&&d.Viaje->Senal==3&&d.Viaje->Segmentos>2&&d.Viaje->Fuente.Contains(TEXT("Isosuperficie"))&&d.Puntos.Num()==0,TEXT("relieve del mismo mapa de crio-ME"));
        foto(TEXT("zoom_19b_relieve"));
    }
    if(f==204)accion(TEXT("ver.ox.senal"));
    if(f==207){
        ok(d.Viaje&&d.Viaje->Senal==4&&d.Viaje->Segmentos>2&&d.Viaje->Fuente.Contains(TEXT("Corte central"))&&d.Puntos.Num()>0,TEXT("corte a través del azúcar"));
        foto(TEXT("zoom_19c_corte"));
    }
    if(f>=208&&f<=210)accion(TEXT("ver.ox.senal"));
    if(f==211){
        a.Tocar(TEXT("ver.esc.instrumento"));return;
    }
    if(f==215){
        ok(d.Curso==5&&d.Fichas.Num()==89&&d.Bloques.Num()==11&&d.Retos.Num()==11&&d.Regresos.Num()>0,TEXT("clase de señales enlazada desde 7YNI"));
        pasar(4,.58);
    }
    if(f==218){
        ok(d.Viaje&&d.Viaje->Segmentos>2&&d.Viaje->ModoGuiado==2&&AstraEscalas::TemaActual(d).Len(),TEXT("señal guiada de transporte intestinal"));
        foto(TEXT("zoom_20_senales"));a.Tecla(EKeys::Escape);return;
    }
    if(f==223)ok(d.Curso==2&&d.Viaje&&d.Viaje->Evidencia&&d.Viaje->Umbral==1&&d.Viaje->Senal==2,TEXT("retorno al nivel y mapa elegidos"));
    if(f==229){
        ok(d.Curso==5&&d.Texto(TEXT("clavePDB"))==TEXT("1A6M"),TEXT("acceso narrado a cristalografía"));
        a.Tecla(EKeys::Q);
    }
    if(f==239)ok(d.Curso==5&&d.N==5&&r.Pausa&&d.Viaje&&d.Viaje->Segmentos>0,TEXT("reloj integral a la señal del azúcar"));
    if(f==243)ok(d.Curso==2&&d.N==273&&r.Pausa,TEXT("reloj integral al gradiente de protones"));
    if(f==247)ok(d.Curso==1&&d.N==164&&r.Pausa,TEXT("reloj integral de once horas a una conexión"));
    if(f==251)ok(d.Curso==0&&d.N==23&&r.Pausa,TEXT("reloj integral al bombeo común"));
    if(f==233){
        ok(d.Ejercicio&&d.Retos.IsValidIndex(d.Pregunta),TEXT("ejercicio de afinidad de la mioglobina"));
        foto(TEXT("zoom_21_pregunta"));a.Tecla(EKeys::Escape);
    }
    if(f<259)return;
    using Cam=FAstraCaminos;
    auto escala=[&](int n,int nivel){
        return d.Curso==6&&d.N==n-1&&d.Viaje&&d.Viaje->Actual==nivel;
    };
    auto boton=[&](const TCHAR* rot){
        int i=d.Puntos.IndexOfByPredicate([&](const auto& punto){return punto.Nombre.Contains(rot);});
        const FString cmd=TEXT("ver.esc.foco.")+FString::FromInt(i);
        ok(i>=0&&visible(*cmd),FString(TEXT("etiqueta situada sobre el modelo    "))+rot);
        if(i>=0)a.Tocar(cmd);
    };
    auto ficha=[&](int pagina,int num){
        return Cam::Activo(a)&&a.Caminos->Pos.Id==FString::Printf(TEXT("vista_alveolar_%02d"),pagina)&&a.Caminos->Pos.Paso==num;
    };
    if(f==263){
        ok(zoom(21,3)&&visible(TEXT("ver.esc.alveolo")),TEXT("entrada desde el tabique"));
        a.Tecla(EKeys::E);
    }
    if(f==266){
        ok(d.Escalas&&visible(TEXT("ver.esc.alveolo")),TEXT("botón en las opciones del tejido"));
        a.Tocar(TEXT("ver.esc.alveolo"));return;
    }
    if(f==270){
        ok(escala(1,0)&&d.Regresos.Num()>0&&d.Fichas.Num()==68&&d.Bloques.Num()==8&&d.Retos.Num()==8,TEXT("ocho secciones desde el cuerpo"));
        a.Tecla(EKeys::Escape);return;
    }
    if(f==273)ok(zoom(21,3)&&r.Pausa,TEXT("regreso al tabique en pausa"));
    if(f==278){
        ok(escala(9,5)&&r.Pausa&&d.Puntos.Num()>=3,TEXT("elegir una célula epitelial"));
        foto(TEXT("zoom_22_celula"));boton(TEXT("ENaC"));
    }
    if(f==281){
        ok(d.Viaje&&d.Viaje->Enfoque>=0&&r.Pausa&&visible(TEXT("ver.esc.foco.funcion"))&&visible(TEXT("ver.esc.foco.analisis"))&&visible(TEXT("ver.esc.foco.problema")),TEXT("tres preguntas sobre el mismo canal"));
        if(d.Viaje)d.Viaje->Seguimiento=1.;
    }
    if(f==284){foto(TEXT("zoom_23_seleccion"));a.Tocar(TEXT("ver.esc.foco.funcion"));return;}
    if(f==287)foto(TEXT("zoom_24_enac"));
    if(f==288){
        ok(escala(24,6)&&d.Viaje->Fuente.Contains(TEXT("6BQN"))&&!r.Pausa&&visible(TEXT("ver.ox.comparar")),TEXT("iniciar el relato en el modelo de ENaC"));
        a.Tocar(TEXT("ver.ox.comparar"));
    }
    if(f==291){
        ok(escala(24,6)&&r.Pausa&&d.Viaje->TieneRegla&&d.Viaje->Fuente.Contains(TEXT("EMD-7130"))&&visible(TEXT("ver.ox.capas")),TEXT("cambio de la proteína al plano del mapa"));
        a.Tocar(TEXT("ver.ox.prueba"),.125);
    }
    auto medir=[&](double y,double valor){
        ok(d.Viaje&&FMath::Abs(d.Viaje->ValorRegla-(y+16.)/32.)<.001&&FMath::Abs(d.Viaje->ComparadorAlveolo-valor)<.009,
           TEXT("muestra de crio-ME a Y = ")+FString::FromInt(int(y))+TEXT(" Å"));
    };
    if(f==294){medir(-12.,8.58);a.Tocar(TEXT("ver.ox.capas"));a.Tocar(TEXT("ver.ox.prueba"),.5);}
    if(f==297){
        medir(0.,1.82);
        ok(d.Viaje&&d.Viaje->CapasCanal==0,TEXT("ocultar contorno y carbonos alfa"));
        a.Tocar(TEXT("ver.ox.capas"));a.Tocar(TEXT("ver.ox.prueba"),.875);
    }
    if(f==300){
        medir(12.,10.61);
        ok(d.Viaje&&d.Viaje->CapasCanal==1,TEXT("nivel recomendado en el plano correcto"));
        a.Tocar(TEXT("ver.ox.capas"));
    }
    if(f==302)foto(TEXT("zoom_25_sonda"));
    if(f==303){
        ok(d.Viaje&&d.Viaje->CapasCanal==2,TEXT("superponer las coordenadas en el mapa"));
        a.Tecla(EKeys::F2);
    }
    if(f==305)foto(TEXT("zoom_26_ficha"));
    if(f==306){
        ok(ficha(4,1),TEXT("F2 conoce qué paso muestra el canal"));
        if(Cam::Activo(a))a.Tecla(EKeys::Escape);
    }
    if(f==309){
        ok(escala(24,6)&&d.Viaje->CapasCanal==2&&d.Viaje->Comparar,TEXT("el mapa sigue abierto al apartar la red"));
        medir(12.,10.61);a.Tecla(EKeys::Escape);return;
    }
    if(f==313){
        ok(escala(9,5)&&r.Pausa&&d.Viaje->Enfoque==0&&d.Viaje->Seguimiento>.98,TEXT("restaurar célula, encuadre y canal seleccionado"));
        a.Tocar(TEXT("ver.esc.foco.analisis"));return;
    }
    if(f==317){
        ok(escala(26,6)&&d.Viaje->TieneRegla&&d.Viaje->Fuente.Contains(TEXT("EMD-7130")),TEXT("análisis instrumental desde ENaC"));
        a.Tocar(TEXT("ver.par.red"));
    }
    if(f==320){ok(ficha(4,3),TEXT("botón de red sobre la tercera frase"));if(Cam::Activo(a))a.Tecla(EKeys::Escape);}
    if(f==321){a.Tecla(EKeys::Escape);return;}
    if(f==325){a.Tocar(TEXT("ver.esc.foco.problema"));return;}
    if(f==329){
        ok(escala(58,8)&&d.Viaje->Numero==TEXT("40 y 49 %"),TEXT("bloqueos por separado en tejido humano"));
        foto(TEXT("zoom_27_bloqueo"));a.Tecla(EKeys::Escape);return;
    }
    if(f==333){a.Tecla(EKeys::Escape);return;}
    if(f==336){ok(escala(9,5)&&d.Viaje->Enfoque==-1,TEXT("soltar el foco y conservar la célula"));boton(TEXT("Bomba"));}
    if(f==339){a.Tocar(TEXT("ver.esc.foco.funcion"));return;}
    if(f==343){
        ok(escala(33,7)&&d.Viaje->Segmentos==1302&&d.Viaje->Fuente.Contains(TEXT("7E1Z"))&&visible(TEXT("ver.ox.prueba")),TEXT("1.302 posiciones de tres estados a partir de la célula"));
        a.Tocar(TEXT("ver.ox.prueba"),0.);
    }
    auto medirDist=[&](const TCHAR* pdb,const TCHAR* n){
        ok(escala(33,7)&&r.Pausa&&d.Viaje->Numero==n&&d.Viaje->Fuente.Contains(pdb),FString(TEXT("distancia entre carbonos alfa    "))+pdb);
    };
    if(f==346){medirDist(TEXT("7E1Z"),TEXT("21,1"));a.Tocar(TEXT("ver.ox.prueba"),.5);}
    if(f==349){
        medirDist(TEXT("7E21"),TEXT("18,9"));
        a.Tocar(TEXT("ver.ox.comparar"));
    }
    if(f==352){
        medirDist(TEXT("7E21"),TEXT("18,9"));foto(TEXT("zoom_28_distancia"));
        a.Tocar(TEXT("ver.ox.prueba"),.69);
    }
    if(f==355){
        ok(escala(33,7)&&d.Viaje->Numero==TEXT("Intermedio")&&d.Viaje->Fuente.Contains(TEXT("Interpolación")),TEXT("separar los tiempos interpolados de coordenadas publicadas"));
        foto(TEXT("zoom_29_intermedio"));a.Tocar(TEXT("ver.ox.prueba"),1.);
    }
    if(f==358){medirDist(TEXT("7E20"),TEXT("33,4"));a.Tocar(TEXT("ver.ox.nivel.4"));}
    if(f==361){
        ok(escala(33,4)&&d.Viaje->Deposito(d)==TEXT("7E21")&&visible(TEXT("ver.ox.evidencia")),TEXT("del ciclo al átomo, con su propio mapa"));
        a.Tocar(TEXT("ver.ox.evidencia"));
    }
    if(f==364){
        ok(escala(33,4)&&d.Viaje->Evidencia&&d.Viaje->Segmentos>0,TEXT("sección experimental de la ATPasa"));
        foto(TEXT("zoom_30_sitio"));a.Tecla(EKeys::Escape);
    }
    if(f==365){pasar(48,.71);return;}
    if(f==369){a.Tocar(TEXT("ver.ox.prueba"),.125);}
    if(f==372){
        ok(escala(49,8)&&FMath::Abs(d.Viaje->ComparadorAlveolo+60.)<.001&&FMath::Abs(d.Viaje->DatoAlveolo+11.727)<.003,TEXT("energía de entrada de Na a −60 mV"));
        a.Tocar(TEXT("ver.ox.prueba"),.885);
    }
    if(f==375){
        ok(escala(49,8)&&FMath::Abs(d.Viaje->DatoAlveolo)<.0001,TEXT("balance nulo en el potencial de equilibrio"));
        foto(TEXT("zoom_31_trabajo"));a.Tocar(TEXT("ver.ox.prueba"),1.);
    }
    if(f==378){
        ok(escala(49,8)&&d.Viaje->DatoAlveolo>.0,TEXT("la fuerza impulsora se invierte"));
        pasar(49,.65);return;
    }
    if(f==381){
        ok(escala(50,8)&&FMath::Abs(d.Viaje->DatoAlveolo-41.939)<.01,TEXT("trabajo de tres Na y dos K en sentidos opuestos"));
        pasar(63,.65);return;
    }
    if(f==384){
        ok(escala(64,8)&&d.Viaje->Numero==TEXT("−2,2 días")&&d.Viaje->Fuente.Contains(TEXT("21562125")),TEXT("contraste clínico con el ensayo ALTA"));
        foto(TEXT("zoom_32_alta"));a.Tecla(EKeys::Q);
    }
    if(f==387){
        ok(d.Ejercicio&&d.Retos.IsValidIndex(d.Pregunta)&&visible(TEXT("ver.esc.resp.2")),TEXT("pregunta sobre el resultado del ensayo"));
        a.Tecla(EKeys::F2);
    }
    if(f==390){
        ok(Cam::Activo(a)&&a.Caminos->Pos.Id==FString::Printf(TEXT("practica_alveolar_%02d"),d.Pregunta+1),TEXT("recuperar la pregunta en curso al abrir la red"));
        if(Cam::Activo(a))a.Tecla(EKeys::Escape);
    }
    if(f==391){a.Tecla(EKeys::Escape);return;}
    if(f==394){
        ok(escala(64,8)&&!d.Ejercicio&&r.Pausa,TEXT("regresar al dato conservando la pausa"));
        pasar(6,.63);return;
    }
    if(f==397){
        ok(escala(7,3)&&d.Viaje->Numero==TEXT("0"),TEXT("al igualar ambas presiones parciales cesa el flujo neto"));
        a.Tocar(TEXT("ver.ox.nivel.5"));
    }
    if(f==400){ok(escala(7,5)&&r.Pausa,TEXT("abrir la célula desde el botón de escala"));a.Tocar(TEXT("ver.ox.nivel.6"));}
    if(f==403){ok(escala(7,6)&&r.Pausa,TEXT("saltar del tejido al canal"));a.Tocar(TEXT("ver.ox.nivel.7"));}
    if(f==406){ok(escala(7,7)&&r.Pausa,TEXT("cambiar de proteína sin avanzar la voz"));a.Tocar(TEXT("ver.ox.nivel.8"));}
    if(f==409){ok(escala(7,8)&&visible(TEXT("ver.ox.nivel.5")),TEXT("datos y atajo de retorno a la célula"));a.Tecla(EKeys::SpaceBar);}
    if(f==411){ok(escala(7,3)&&!r.Pausa&&d.Viaje->Manual<0,TEXT("de vuelta al plano narrado"));}
    if(f>=412&&f<480){
        const int p=f-412;
        if(p>0){
            const bool paso=escala(p,d.Valor(TEXT("nivelAlv")))&&r.Pausa&&!d.Viaje->Titulo.IsEmpty()&&d.Viaje->Manual<0&&
                       !d.Viaje->Fuente.IsEmpty()&&!d.Pos.ContainsNaN()&&d.Focal>0.;
            ok(paso,TEXT("correspondencia modelo y relato en el paso ")+FString::FromInt(p));
        }
        pasar(p,.462);return;
    }
    if(f==480){
        ok(escala(68,0)&&d.Viaje->Manual<0&&!d.Viaje->Titulo.IsEmpty()&&!d.Pos.ContainsNaN()&&d.Focal>0.,TEXT("cierre del circuito en el cuerpo"));
        a.Tecla(EKeys::F2);
    }
    if(f==483){
        ok(ficha(8,8),TEXT("la ficha del último paso de la visita"));
        if(Cam::Activo(a))a.Tecla(EKeys::Escape);return;
    }
    if(f==488)ok(escala(24,6),TEXT("comando ENaC"));
    if(f==492)ok(escala(33,7),TEXT("comando bomba alveolar"));
    if(f==496)ok(escala(42,7)&&r.Pausa,TEXT("principio del capítulo 6 por número"));
    if(f==500)ok(escala(1,0),TEXT("volver por el reloj de esta visita"));
    if(f==505)ok(escala(68,0)&&r.Pausa,TEXT("reloj integral hasta la última frase alveolar"));
    auto mapa=[&](int estado,int ion,double valor){
        return d.Curso==6&&r.Pausa&&d.Viaje&&d.Viaje->Actual==7&&d.Viaje->MapaBomba==estado&&d.Viaje->IonBomba==ion&&d.Viaje->Segmentos>0&&FMath::Abs(d.Viaje->MuestraBomba-valor)<.000001;
    };
    if(f==510){
        ok(escala(36,7)&&mapa(1,0,.0304683)&&visible(TEXT("ver.ox.bomba.atomo.2"))&&visible(TEXT("ver.ox.bomba.nivel")),TEXT("reconstrucción EMD-30949 junto al modelo 7E21"));
        foto(TEXT("zoom_33_criome"));a.Tocar(TEXT("ver.ox.bomba.atomo.1"));
    }
    if(f==513){ok(mapa(1,1,.0235709),TEXT("lectura de la posición del segundo sodio"));a.Tocar(TEXT("ver.ox.bomba.atomo.2"));}
    if(f==516){ok(mapa(1,2,.0244922),TEXT("tercer sodio del modelo 7E21"));a.Tocar(TEXT("ver.ox.bomba.capa.0"));}
    if(f==519){
        ok(mapa(1,2,.0244922)&&d.Viaje->CapaBomba==0&&d.Puntos.Num()==1,TEXT("señal sin átomos visibles"));
        foto(TEXT("zoom_34_mapa"));a.Tocar(TEXT("ver.ox.bomba.capa.1"));
    }
    if(f==522){
        ok(mapa(1,2,.0244922)&&d.Viaje->CapaBomba==1,TEXT("contorno del mismo plano"));
        a.Tocar(TEXT("ver.ox.bomba.capa.3"));
    }
    if(f==525){
        ok(mapa(1,2,.0244922)&&d.Viaje->Segmentos==25661,TEXT("relieve al nivel 0,045"));
        foto(TEXT("zoom_35_relieve"));a.Tocar(TEXT("ver.ox.bomba.nivel"));
    }
    if(f==528){
        ok(mapa(1,2,.0244922)&&d.Viaje->Segmentos==32333&&d.Viaje->NivelBomba==1,TEXT("relieve con un umbral un cuarto menor"));
        a.Tocar(TEXT("ver.ox.bomba.nivel"));
    }
    if(f==531){
        ok(mapa(1,2,.0244922)&&d.Viaje->Segmentos==19327&&d.Viaje->NivelBomba==2,TEXT("subir el umbral sin cambiar la lectura"));
        a.Tocar(TEXT("ver.ox.prueba"),.685);
    }
    if(f==534){
        ok(d.Viaje&&d.Viaje->CapaBomba==4&&FMath::Abs(d.Viaje->PlanoBomba-2.22)<.0001&&FMath::Abs(d.Viaje->MuestraBomba-.0244922)>.00001,TEXT("recorte móvil, 2,22 Å desde el plano de sodio"));
        foto(TEXT("zoom_36_plano"));a.Tocar(TEXT("ver.ox.bomba.centro"));
    }
    if(f==537){
        ok(mapa(1,2,.0244922),TEXT("recentrar el plano sobre la posición exacta"));
        a.Tocar(TEXT("ver.ox.bomba.estado.2"));
    }
    if(f==540){
        ok(mapa(2,1,.0721147)&&!visible(TEXT("ver.ox.bomba.atomo.2")),TEXT("dos sitios de transporte en 7E20"));
        a.Tocar(TEXT("ver.ox.bomba.atomo.0"));
    }
    if(f==543){ok(mapa(2,0,.0766692),TEXT("lectura de potasio en su coordenada tridimensional"));a.Tocar(TEXT("ver.ox.bomba.salir"));}
    if(f==546){
        ok(escala(36,7)&&d.Viaje->MapaBomba<0&&visible(TEXT("ver.ox.bomba.abrir")),TEXT("volver al estado inicial y conservar la cámara"));
        a.Tocar(TEXT("ver.ox.bomba.abrir"));
    }
    if(f==549){ok(mapa(1,0,.0304683),TEXT("medir la señal desde el propio ciclo de la bomba"));}
    if(f==553){ok(escala(40,7)&&mapa(2,0,.0766692),TEXT("acceso directo a 7E20"));foto(TEXT("zoom_37_potasio"));}
    if(f==557){
        ok(escala(34,7)&&mapa(0,0,.0249942),TEXT("acceso directo a 7E1Z"));
        a.Tocar(TEXT("ver.ox.bomba.atomo.1"));
    }
    if(f==560){ok(mapa(0,1,.0256412),TEXT("segundo sitio de 7E1Z"));a.Tocar(TEXT("ver.ox.bomba.atomo.2"));}
    if(f==563){
        ok(mapa(0,2,.0194501),TEXT("tercer sitio de 7E1Z"));
        a.Tecla(EKeys::Escape);return;
    }
    if(f==566){boton(TEXT("Na⁺  2"));}
    if(f==569){a.Tocar(TEXT("ver.esc.foco.analisis"));return;}
    if(f==572){
        ok(mapa(0,1,.0256412),TEXT("de un ion al corte exacto correspondiente"));
        a.Tecla(EKeys::Escape);return;
    }
    if(f==575)ok(escala(34,7)&&d.Viaje->Enfoque>=0&&visible(TEXT("ver.esc.foco.analisis")),TEXT("mantener seleccionado el mismo ion al volver"));
    if(f==579){
        ok(escala(37,7)&&mapa(3,0,.0135929),TEXT("posición Oδ2 de Asp376 en el bolsillo del nucleótido"));
        foto(TEXT("zoom_38_analogo"));a.Tocar(TEXT("ver.ox.bomba.atomo.1"));
    }
    if(f==582){
        ok(mapa(3,1,.0423975),TEXT("posición del fósforo del análogo ATPγS"));
        a.Tocar(TEXT("ver.par.torax"));return;
    }
    if(f==586){ok(d.Curso==4,TEXT("viaje desde un átomo al tórax"));a.Tecla(EKeys::Escape);return;}
    if(f==590){ok(mapa(3,1,.0423975),TEXT("restaurar átomo y lectura al volver desde el tórax"));a.Tecla(EKeys::SpaceBar);}
    if(f==593)ok(escala(37,7)&&d.Viaje->MapaBomba<0&&!r.Pausa,TEXT("regresar al estado de la clase con la voz"));
    if(f==598){
        ok(mapa(1,0,.0304683)&&visible(TEXT("ver.esc.criomapa")),TEXT("acceso a la práctica desde el mapa"));
        a.Tocar(TEXT("ver.ox.bomba.atomo.1"));
        a.Tocar(TEXT("ver.ox.bomba.capa.5"));
    }
    if(f==602){
        ok(mapa(1,1,.0235709)&&d.Viaje->CapaBomba==5&&FMath::Abs(d.Viaje->DistanciaVecino-2.58)<.007&&visible(TEXT("ver.ox.bomba.vecino.2")),TEXT("entorno del segundo ion y medición a Val329"));
        foto(TEXT("zoom_39_entorno"));a.Tocar(TEXT("ver.ox.bomba.vecino.2"));
    }
    if(f==605){
        ok(mapa(1,1,.0235709)&&FMath::Abs(d.Viaje->DistanciaVecino-3.30)<.007,TEXT("otra distancia a Val332"));
        a.Tocar(TEXT("ver.esc.criomapa"));return;
    }
    if(f==610){
        ok(d.Curso==7&&d.Regresos.Num()&&d.N==0&&d.Fichas.Num()==39&&d.Retos.Num()==6&&d.Bloques.Num()==6&&!r.Pausa,TEXT("práctica de 39 pasos y seis comprobaciones"));
        a.Tecla(EKeys::Escape);return;
    }
    if(f==614){
        ok(mapa(1,1,.0235709)&&d.Viaje->CapaBomba==5&&d.Viaje->VecinoBomba==2&&FMath::Abs(d.Viaje->DistanciaVecino-3.30)<.007,TEXT("regresar desde la práctica a Val332 sin mover la medida"));
    }
    if(f==619){
        ok(d.Curso==7&&d.N==8&&r.Pausa&&d.Viaje&&d.Viaje->CapaBomba==6&&d.Viaje->Segmentos==97&&visible(TEXT("ver.ox.prueba")),TEXT("promedio del recorte de 24 Å"));
        foto(TEXT("zoom_40_espesor"));a.Tocar(TEXT("ver.ox.prueba"),0.);
    }
    if(f==623){
        ok(d.Viaje&&d.Viaje->Segmentos==1&&d.Viaje->Manual==7&&r.Pausa,TEXT("reducir la proyección a una sola muestra de espesor"));
        a.Tecla(EKeys::SpaceBar);
    }
    if(f==626){
        ok(d.Viaje&&d.Viaje->Segmentos==97&&d.Viaje->Manual<0&&!r.Pausa,TEXT("recuperar la proyección al volver la voz"));
        pasar(22,.44);return;
    }
    if(f==630){
        ok(d.Curso==7&&d.N==22&&d.Viaje&&FMath::Abs(d.Viaje->MuestraBomba-.0235709)<.000001,TEXT("la narración recupera la coordenada de Na 1102 de 7E21"));
        a.Tecla(EKeys::F2);
    }
    if(f==633){
        ok(Cam::Activo(a)&&a.Caminos->Pos.Id==TEXT("vista_criomapa_04")&&a.Caminos->Pos.Paso==5,TEXT("la red conserva la frase sobre la señal del ion"));
        if(Cam::Activo(a))a.Tecla(EKeys::Escape);
    }
    if(f==635){pasar(35,.55);return;}
    if(f==639){
        ok(d.Curso==7&&d.Viaje&&d.Viaje->MapaBomba==3&&d.Viaje->CapaBomba==5&&FMath::Abs(d.Viaje->DistanciaVecino-4.67)<.007,TEXT("dos átomos del análogo a la misma escala"));
        foto(TEXT("zoom_41_regla"));a.Tecla(EKeys::Q);
    }
    if(f==642){
        ok(d.Ejercicio&&d.Retos.IsValidIndex(d.Pregunta)&&visible(TEXT("ver.esc.resp.1")),TEXT("preguntas de la práctica"));
        a.Tecla(EKeys::Three);
    }
    if(f==644){ok(d.Ejercicio&&d.Opcion==2,TEXT("respuesta elegida en la misma sesión"));a.Tecla(EKeys::Escape);return;}
    if(f>=647&&f<686){
        const int p=f-647;
        if(p>0){
            const int m=d.Valor(TEXT("mostrarMapa"));
            const bool panel=d.Curso==7&&d.N==p-1&&r.Pausa&&d.Viaje&&d.Viaje->Actual==d.Valor(TEXT("nivelAlv"))&&d.Viaje->Manual<0&&
                (m<0?d.Viaje->MapaBomba<0:d.Viaje->MapaBomba==m&&d.Viaje->CapaBomba==d.Valor(TEXT("capaMapa"))&&d.Viaje->Segmentos>0);
            ok(panel&&!d.Pos.ContainsNaN()&&d.Focal>0.,TEXT("plano y pregunta de la práctica ")+FString::FromInt(p));
        }
        pasar(p,.527);return;
    }
    if(f==687)ok(d.Curso==7&&d.N==38&&d.Viaje&&d.Viaje->Actual==0,TEXT("del átomo al cuerpo, al acabar la práctica"));
    if(f==691)ok(d.Curso==7&&d.N==25&&r.Pausa,TEXT("apertura por capítulo de las distancias en la proteína"));
    if(f==700)ok(d.Curso==7&&d.N==27&&r.Pausa&&d.Viaje&&d.Viaje->CapaBomba==5&&d.Viaje->VecinoBomba==2,TEXT("el reloj integral sitúa el oxígeno de Val332 en el centro"));
    if(f==695)ok(d.Curso==7&&d.N==0&&r.Pausa,TEXT("reloj de prácticas independiente del documental"));
}
