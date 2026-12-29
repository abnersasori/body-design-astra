#include "AstraPantalla.h"
#include "AstraTriplano.h"
#include "AstraPerspectiva.h"
#include "AstraTaller.h"

bool AstraEvaluaLaboratorio(FAstraAtlas&,int,TFunctionRef<void(bool,const FString&)>,TFunctionRef<void(const FString&)>);

// Esta prueba corre dentro del mismo proceso y del mismo viewport que una sesión local.
// El indicador de finalización significa que se agotaron las etapas, aun si hubo fallos.
bool FAstraTriplano::Verificar(FAstraAtlas& A,int32 F,TFunctionRef<void(bool,const FString&)> V,TFunctionRef<void(const FString&)> Foto,bool Todas){
    auto Existe=[&](const FString& Clave){return A.Areas.ContainsByPredicate([&](const FAstraPick& Hit){return Hit.Codigo==Clave;});};
    auto PerfilOK=[&](int e){
        if(!A.Cruce)return false;
        const auto& H=*A.Cruce;
        const auto& T=H.Hoja[e];
        int k=AstraMpr::Proyectar(H.Dim,e,H.Punto).Corte;
        int total=0;for(auto Valor:T.Areas)total+=Valor;
        return T.Foto.IsValid()&&T.Fila==k&&T.Areas.IsValidIndex(k)&&T.Areas[k]==H.Medidas.Pixeles[e]&&T.Areas[k]>0
           &&FMath::Abs(total*3.375/1000.-A.TC.Lista[A.TC.Activo].Ml)<.002;
    };
    auto PuntoOK=[&](int X,int Y,int Z){
        return A.Cruce&&A.Cruce->Punto.X==X&&A.Cruce->Punto.Y==Y&&A.Cruce->Punto.Z==Z;
    };
    if(F==30){
        A.Ver(A.Indice.FindRef(TEXT("r_tc")),15.);
        if(!A.Pausa)A.CambiarPausa();
        A.Tocar(TEXT("ver.ubicacion"));
    }
    // Unreal toma la captura tras dibujar el cuadro. Esperar un cuadro antes de actuar.
    if(F==32)Foto(TEXT("00_izquierdo"));
    if(F==33){
        V(Existe(TEXT("ver.mpr"))&&A.Vista&&AstraPerspectiva::EnlaceTC(*A.Vista)==TEXT("kidney_left"),TEXT("TC del lado izquierdo desde el nuevo visor"));
        A.Tocar(TEXT("ver.mpr"));
    }
    if(F==35)Foto(TEXT("00_corte_izquierdo"));
    if(F==36){
        V(A.Cruce&&A.Cruce->Id==TEXT("kidney_left")&&A.Cruce->Medidas.Dentro&&A.Cruce->TieneHU,TEXT("Corte izquierdo con intensidad y máscara en el lado elegido"));
        A.Tecla(EKeys::Escape);
    }
    if(F==38){
        V(Existe(TEXT("ver.retorno")),TEXT("Regreso visible desde la TC izquierda"));
        A.Tocar(TEXT("ver.retorno"));
        V(!A.Cruce&&A.Cap().Id==TEXT("r_tc")&&A.Pausa&&FMath::Abs(A.Tiempo-15.)<.01,TEXT("Regreso de TC izquierda a la clase pausada"));
        A.Tocar(TEXT("ver.ubicacion"));
    }
    if(F==40){
        V(Existe(TEXT("ver.libro.lado")),TEXT("Selector visible de lado en el visor renal"));
        A.Tocar(TEXT("ver.libro.lado"));
        V(A.Vista&&A.Vista->IdPieza==2174&&AstraPerspectiva::EnlaceTC(*A.Vista)==TEXT("kidney_right"),TEXT("Seleccionar derecho actualiza la pieza y el destino de TC"));
    }
    if(F==42){
        V(Existe(TEXT("ver.mpr")),TEXT("Acceso desde la región renal"));
        Foto(TEXT("00_acceso"));
    }
    if(F==45)A.Tocar(TEXT("ver.mpr"));
    if(F==56){
        V(A.Panel==TEXT("tc")&&A.Cruce&&A.Volver&&!A.Vista,TEXT("Del órgano a la TC con regreso"));
        if(!A.Cruce)return true;
        V(A.Cruce->Id==TEXT("kidney_right")&&PuntoOK(206,111,217)&&A.Cruce->Intensidad==115&&A.Cruce->TieneHU,TEXT("Riñón derecho 115 HU"));
        V(A.Cruce->Medidas.Dentro&&A.Cruce->Medidas.Mm2[0]==2065.5&&A.Cruce->Medidas.Pixeles[0]==918,TEXT("Área axial de 918 píxeles"));
        V(PerfilOK(0)&&PerfilOK(1)&&PerfilOK(2),TEXT("Tres perfiles y tres sumas independientes del volumen"));
        V(A.Cruce->Marcado&&A.E.Piel[0].V.Num()>100,TEXT("Dentro del visor 3D con malla y sección"));
        V(Existe(TEXT("mpr.curso"))&&Existe(TEXT("mpr.reglaa"))&&Existe(TEXT("mpr.perfil")),TEXT("Controles de guía, marcas y perfil"));
        Foto(TEXT("01_renal"));
    }
    if(F>56&&F<185&&!A.Cruce){V(false,TEXT("Taller de cortes abierto"));return true;}
    if(F==60){
        A.Tecla(EKeys::A);
        auto& Q=*A.Cruce;const auto& H=Q.Hoja[0];FString K;
        const auto T=AstraMpr::Proyectar(Q.Dim,0,{209,115,217});
        const auto M=H.Centro(T.Col,T.Fila);
        V(Seleccionar(A,M,K)&&PuntoOK(209,115,217),TEXT("El clic sobre el centro de un píxel conserva el corte"));
        A.Tecla(EKeys::B);
        V(AstraMpr::Distancia(Q.Marca[0],Q.Marca[1])==7.5,TEXT("Distancia en el mismo plano"));
    }
    if(F==69){Foto(TEXT("02_regla_plana"));}
    if(F==70){
        auto& Q=*A.Cruce;const auto& H=Q.Hoja[0];
        for(int j=0;j<12;++j)Rueda(A,FVector2D(H.Recuadro.CX(),H.Recuadro.CY()),1.);
        A.Tecla(EKeys::B);
        V(PuntoOK(209,115,229)&&AstraMpr::Distancia(Q.Marca[0],Q.Marca[1])==19.5,TEXT("Doce pasos y 19,5 mm en el espacio"));
    }
    if(F==77){
        V(A.Cruce->Intensidad==133&&A.Cruce->Medidas.Dentro,TEXT("Lectura renal de 133 HU en el segundo punto"));
        Foto(TEXT("03_regla_espacial"));
    }
    if(F==78){A.Tecla(EKeys::Two);A.Tocar(TEXT("mpr.ventana.3"));A.Tocar(TEXT("mpr.etiqueta"));}
    if(F==87){
        V(PuntoOK(209,115,229)&&A.Cruce->Plano==1&&A.Cruce->Intensidad==133&&A.TC.Ventana==3,TEXT("Cambio de plano y ventana sin mover el marcador ni alterar el valor"));
        Foto(TEXT("04_frontal"));
        A.Tocar(TEXT("mpr.ira"));V(PuntoOK(206,111,217),TEXT("Recuperar A"));
        A.Tocar(TEXT("mpr.irb"));V(PuntoOK(209,115,229),TEXT("Recuperar B"));
    }
    if(F==90){A.Tecla(EKeys::Three);A.Tocar(TEXT("mpr.ventana.2"));A.Tocar(TEXT("mpr.partir"));A.Tocar(TEXT("mpr.encajar"));}
    if(F==100){
        V(A.Cruce->Plano==2&&A.Cruce->Completo&&!A.Cruce->Recortada,TEXT("Perfil del cuerpo y pieza entera"));
        Foto(TEXT("05_sagital"));
    }

    if(F==104){
        auto& Q=*A.Cruce;
        A.Tocar(TEXT("mpr.perfil"),0.);V(Q.Punto.X==0&&!Q.Medidas.Dentro,TEXT("El gráfico llega al primer corte"));
        A.Tocar(TEXT("mpr.perfil"),1.);V(Q.Punto.X==Q.Dim.X-1&&!Q.Medidas.Dentro,TEXT("El gráfico llega al último corte"));
        A.Tecla(EKeys::Home);V(PuntoOK(206,111,217)&&!AstraMpr::Valido(Q.Dim,Q.Marca[0]),TEXT("Reinicio y borrado de marcas"));
    }
    if(F==112){
        auto& Q=*A.Cruce;
        const auto T=Q.Hoja[1].Centro(88,236);
        Rueda(A,T,1.,true);
        V(Q.Plano==1&&Q.Aumento>1.&&PuntoOK(206,111,217),TEXT("Acercamiento con rueda sobre el corte coronal"));
        A.Tocar(TEXT("mpr.curso"));
    }
    if(F==122){V(Existe(TEXT("mpr.guia.4")),TEXT("Botones de las cinco guías"));Foto(TEXT("06_guias"));}
    if(F==124){A.Tocar(TEXT("mpr.guia.4"));}
    if(F==132){
        V(A.Cruce->Id==TEXT("brain")&&A.Cruce->Curso&&A.Cruce->Intensidad==16,TEXT("Segundo estudio y voz del encéfalo"));
        for(int j=0;j<9;++j)A.Tocar(TEXT("mpr.despues"));
        A.Tocar(TEXT("mpr.pausa"));
    }
    if(F==143){
        V(PuntoOK(39,70,68)&&!A.Cruce->TieneHU&&!A.Cruce->Medidas.Dentro,TEXT("Relleno anónimo sin lectura numérica"));
        Foto(TEXT("07_sindato"));
    }
    if(F==145){
        A.Tocar(TEXT("mpr.detener"));
        A.Cruce->Reubicar({46,70,68},0);
    }
    if(F==154){
        V(A.Cruce->TieneHU&&A.Cruce->Intensidad==336&&!A.Cruce->Medidas.Dentro,TEXT("Fuera de la máscara aún hay datos válidos"));
        Foto(TEXT("08_exterior"));
    }
    if(F==160){
        A.Cruce->Reubicar({47,70,68},1);
        V(A.Cruce->Medidas.Dentro,TEXT("Vuelta al tejido"));
        A.Tocar(TEXT("mpr.etiqueta"));
    }
    if(F==177)Foto(TEXT("09_regreso"));
    if(F==185){
        A.Tecla(EKeys::Escape);
        V(!A.Cruce&&A.Panel==TEXT("tc")&&A.TC.Plano==1&&A.TC.Pos==70,TEXT("Volver al plano coronal 70 del encéfalo"));
    }
    if(F==198){
        V(Existe(TEXT("mpr.abrir"))&&Existe(TEXT("ver.retorno")),TEXT("Accesos a planos y regreso a la lección de origen"));
        Foto(TEXT("10_unplano"));
    }
    if(F==202){A.Tecla(EKeys::U);V(A.Cruce.IsValid(),TEXT("Atajo U desde el visor original"));A.Tocar(TEXT("ver.retorno"));}
    if(F==208){
        V(!A.Cruce&&A.Panel.IsEmpty()&&A.Cap().Id==TEXT("r_tc")&&A.Pausa&&FMath::Abs(A.Tiempo-15.)<.01,TEXT("Regreso al instante de la clase pausada"));
        A.Tocar(TEXT("buscar"));A.Consulta=TEXT("tres planos corazón");A.Tocar(TEXT("consultar"));
    }
    if(F==214){
        V(A.Cruce&&A.Cruce->Id==TEXT("heart")&&A.Cruce->Medidas.Dentro,TEXT("Barra de comandos en español"));
        if(!A.Cruce)return true;
    }
    if(F>=218&&F<218+5*67){
        int j=(F-218)/67,n=(F-218)%67;
        if(!A.Cruce){V(false,TEXT("Se esperaba un visor enlazado"));return true;}
        if(n==0){
            A.Tocar(TEXT("mpr.guia.")+FString::FromInt(j));
            V(A.Cruce->Curso.IsValid()&&A.Cruce->Eleccion==j,TEXT("Lectura guiada ")+FString::FromInt(j));
        }
        if(n==9){
            A.Tocar(TEXT("mpr.pausa"));
            V(PerfilOK(0)&&PerfilOK(1)&&PerfilOK(2),TEXT("Los perfiles concuerdan en ")+A.Cruce->Id);
        }
        if(n==13){Foto(TEXT("curso_")+A.Cruce->Id);}
        if(n==15){A.Tecla(EKeys::SpaceBar);for(int k=0;k<8;++k)A.Tecla(EKeys::Right);}
        if(n==33){
            V(A.Cruce->Curso&&Existe(TEXT("mpr.pausa"))&&Existe(TEXT("mpr.detener")),TEXT("Controles de reproducción en ")+A.Cruce->Id);
            Foto(TEXT("cursor_")+A.Cruce->Id);
        }
        if(n==36){
            for(int k=0;k<6;++k)A.Tocar(TEXT("mpr.despues"));
            A.Tocar(TEXT("mpr.voz"));A.Tocar(TEXT("mpr.voz"));
        }
        if(n==44)A.Tocar(TEXT("reto.abrir"));
        if(n==47){
            V(Existe(TEXT("reto.op.2")),TEXT("Pregunta interactiva de ")+A.Cruce->Id);
            A.Tecla(EKeys::One);
        }
        if(n==51){
            V(Existe(TEXT("reto.copiar")),TEXT("Respuesta con fuente en ")+A.Cruce->Id);
            Foto(TEXT("pregunta_")+A.Cruce->Id);
        }
        if(n==53)A.Tocar(TEXT("reto.volver"));
        if(n==60){Foto(TEXT("final_")+A.Cruce->Id);}
        if(n==63){A.Tocar(TEXT("mpr.detener"));V(!A.Cruce->Curso,TEXT("Exploración libre al finalizar ")+A.Cruce->Id);}
    }
    const int InicioLab=Todas?1213:553;
    if(F>=InicioLab){
        if(F==InicioLab&&Todas)V(A.TC.Lista.Num()==110,TEXT("Visores de las 110 estructuras"));
        return AstraEvaluaLaboratorio(A,F-InicioLab,V,Foto);
    }
    if(F>=553){
        if(!Todas)return true;
        const int J=(F-553)/6,N=(F-553)%6;
        auto& S=A.TC;
        if(!S.Lista.IsValidIndex(J)){
            V(J==110,TEXT("Visores de las 110 estructuras"));
            return true;
        }
        const FString IdActual=S.Lista[J].Id;
        if(N==0){
            Cerrar(A);S.Ventana=0;S.Mascara=true;S.Plano=J%3;S.Eligir(J);
            V(Mostrar(A),TEXT("Abrir ")+IdActual);
        }
        if(N==3&&A.Cruce){
            V(A.Cruce->Id==IdActual&&A.Cruce->Medidas.Dentro&&A.Cruce->TieneHU&&PerfilOK(0)&&PerfilOK(1)&&PerfilOK(2),TEXT("Tres cortes y áreas de ")+IdActual);
            V(A.Cruce->Marcado&&A.E.Piel[0].I.Num()>0,TEXT("Superficie y posición de ")+IdActual);
            if(J%4==0)Foto(FString::Printf(TEXT("pieza_%03d_%s"),J,*IdActual));
        }
    }
    return false;
}
