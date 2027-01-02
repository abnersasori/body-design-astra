    if(FParse::Param(FCommandLine::Get(),TEXT("EstudioAstra45"))){
        if(!Atlas||!Atlas->Operacion){Verifica(false,TEXT("Falta la operación"));Fin();return;}
        auto& durante=*Atlas;
        auto& estudio=*durante.Operacion;
        int plan=0;
        FParse::Value(FCommandLine::Get(),TEXT("PlanAtlas="),plan);
        TArray<FString> caminos;
        switch(plan){
            case 1:caminos={TEXT("catalogo"),TEXT("foto.0"),TEXT("fuente"),TEXT("lupa"),TEXT("foto.5"),TEXT("foto.23"),TEXT("foto.49")};break;
            case 2:caminos={TEXT("vista.0"),TEXT("vista.1"),TEXT("guia"),TEXT("vista.2"),TEXT("guia"),TEXT("vista.3")};break;
            case 4:caminos={TEXT("catalogo|foto.0"),TEXT("foto.1|fuente"),TEXT("foto.1|buscar|q=¿qué tapa la arteria cuando aún está en la pared del pecho?"),TEXT("foto.1|vinculo"),TEXT("vista.0"),TEXT("vista.2"),TEXT("vista.3")};break;
            case 5:caminos={TEXT("vista.1|campo"),TEXT("guia"),TEXT("vista.2"),TEXT("guia"),TEXT("vista.3"),TEXT("vista.0"),TEXT("acceso"),TEXT("acceso|z=1.39")};break;
            case 6:caminos={TEXT("vista.1|campo"),TEXT("manual"),TEXT("atlas"),TEXT("campo"),TEXT("deshacer"),TEXT("vista.2|campo|z=1.18|g=11"),TEXT("manual"),TEXT("rehacer")};break;
            case 7:caminos={TEXT("catalogo|foto.0"),TEXT("vecinos"),TEXT("vecinos"),TEXT("foto.13"),TEXT("foto.24"),TEXT("foto.34"),TEXT("foto.53"),TEXT("foto.62"),TEXT("foto.70"),TEXT("foto.80"),TEXT("foto.91"),TEXT("foto.102")};break;
            case 8:caminos={TEXT("vista.1|campo|espesor"),TEXT("guia"),TEXT("espesor"),TEXT("guia"),TEXT("vista.2|campo|espesor"),TEXT("guia"),TEXT("espesor"),TEXT("guia")};break;
            case 17:caminos={TEXT("vista.3|campo"),TEXT("contraste"),TEXT("g=33"),TEXT("centrar|contraste"),TEXT("contraste"),TEXT("g=-39"),TEXT("centrar|eco.0"),TEXT("vista.2|contraste"),TEXT("guia"),TEXT("marcas"),TEXT("marcas|contraste"),TEXT("id.ex03"),TEXT("vinculo"),TEXT("eco.2|tomografia"),TEXT("atras"),TEXT("eco.0")};break;
            case 16:caminos={TEXT("vista.2|campo"),TEXT("tomografia|p=.31"),TEXT("axial"),TEXT("mascara"),TEXT("cerca"),TEXT("caso.1|centrar|mascara|p=.41"),TEXT("caso.1|final"),TEXT("caso.0|p=.31|reto"),TEXT("axial|p=.31"),TEXT("marcas"),TEXT("marcas"),TEXT("atras")};break;
            case 15:caminos={TEXT("tomografia|reto"),TEXT("axial"),TEXT("mascara"),TEXT("mascara|marcas|caso.1"),TEXT("cerca"),TEXT("marcas"),TEXT("caso.2"),TEXT("mascara|reto"),TEXT("reto|p=.51|marcas"),TEXT("marcas|reto|atras")};break;
            case 14:caminos={TEXT("catalogo|foto.13"),TEXT("g=23"),TEXT("g=-21"),TEXT("vecinos"),TEXT("foto.17|vecinos"),TEXT("g=23"),TEXT("vecinos"),TEXT("vecinos|marcas")};break;
            case 13:caminos={TEXT("catalogo|foto.13|g=12"),TEXT("tomografia|p=.31"),TEXT("axial"),TEXT("mascara"),TEXT("cerca"),TEXT("caso.1|centrar|mascara|origen"),TEXT("final"),TEXT("caso.2|p=.57|axial"),TEXT("atras"),TEXT("id.to16|tomografia"),TEXT("atras"),TEXT("foto.8|tomografia"),TEXT("foto.12"),TEXT("vinculo"),TEXT("tomografia|p=.43|cerca|axial|mascara")};break;
            case 12:caminos={TEXT("vista.2|campo|guia|g=-9|z=1.14"),TEXT("tomografia"),TEXT("mascara"),TEXT("cerca|p=.61"),TEXT("caso.1|centrar|mascara|p=.2"),TEXT("caso.2|p=.77"),TEXT("datos"),TEXT("atras|final|cerca"),TEXT("origen|centrar|marcas"),TEXT("marcas|atras"),TEXT("vista.3|tomografia|p=.5"),TEXT("atras")};break;
            case 11:caminos={TEXT("vista.1|campo"),TEXT("guia"),TEXT("luz"),TEXT("luz"),TEXT("luz"),TEXT("vista.2|campo|luz"),TEXT("guia"),TEXT("luz"),TEXT("vista.3|luz|luz"),TEXT("vista.0"),TEXT("acceso"),TEXT("luz")};break;
            case 10:caminos={TEXT("visita"),TEXT("sigue"),TEXT("sigue"),TEXT("sigue"),TEXT("sigue"),TEXT("sigue"),TEXT("repite"),TEXT("retrocede"),TEXT("fijar"),TEXT("explora")};break;
            case 9:{
                const int fichas=estudio.Campo45?estudio.Campo45->Numero():1;
                for(int i=0;i<fichas;i++)caminos.Add(FString::Printf(TEXT("foto.%d"),i));
                break;
            }
            case 18:{
                const int cuantas[]={4,4,9,4,3};
                for(int pagina=1;pagina<=5;pagina++){
                    caminos.Add(pagina==1?TEXT("vista.0|campo|estudio"):TEXT("siguiente"));
                    for(int zona=1;zona<=cuantas[pagina-1];zona++)caminos.Add(FString::Printf(TEXT("recuadro.%d"),zona));
                }
                break;
            }
            case 19:caminos={TEXT("vista.3|estudio"),TEXT("recuadro.2"),TEXT("lupa"),TEXT("atras|cotejo"),TEXT("vinculo"),TEXT("vinculo"),TEXT("recuadro.3"),TEXT("tomografia"),TEXT("atras"),TEXT("estudio"),TEXT("vista.2|estudio"),TEXT("previa"),TEXT("atras")};break;
            case 3:caminos={TEXT("vista.0|z=1.4"),TEXT("g=16|z=1"),TEXT("vista.1|z=1.37"),TEXT("guia|g=15"),TEXT("vista.2|z=1.37"),TEXT("guia|g=16"),TEXT("vista.3|z=1.37")};break;
            default:caminos={TEXT("atlas"),TEXT("campo"),TEXT("vista.1|atlas"),TEXT("campo"),TEXT("vista.2|atlas"),TEXT("campo"),TEXT("vista.3")};break;
        }
        const int duracion=plan==9?5:16;
        static int espera45=0;
        const int num=(F-23-espera45)/duracion,fr=(F-23-espera45)%duracion;
        if(plan==4&&num==2&&fr==duracion-6&&estudio.Campo45&&estudio.Campo45->Respuesta.IsEmpty()&&espera45<500){espera45++;return;}
        if(!caminos.IsValidIndex(num)){
            if(estudio.Campo45)FAstraCampo45::Toma(durante,TEXT("salir"));
            Verifica(!estudio.Campo45,TEXT("Regreso"));
            Fin();return;
        }
        if(fr==0)Verifica(FAstraCampo45::Toma(durante,caminos[num]),caminos[num]);
        if(plan==6&&estudio.Campo45&&caminos[num]==TEXT("manual")){
            auto& campo=*estudio.Campo45;
            double dx=(num==1?1.:-1.)*FMath::Clamp(fr-1.,0.,9.)*.0216;
            FVector2D donde(estudio.PX+dx*estudio.PH,estudio.PY-.006*fr*estudio.PH);
            if(fr==1)campo.Toque(durante,donde,0);
            else if(fr>1&&fr<=13)campo.Toque(durante,donde,1);
            else if(fr==14)campo.Toque(durante,donde,2);
        }
        if(plan==15&&estudio.Campo45&&fr==8&&(num==1||num==4||num==6)){
            const bool valida=estudio.Campo45->VerificarPulsacion(durante,num==1?0.:num==4?3.:-6.,num==1?0.:num==4?4.:8.);
            Verifica(valida,TEXT("Pulsación en el plano de la máscara"));
        }
        if(fr==duracion-3&&estudio.Campo45){
            auto& ses=*estudio.Campo45;
            if(plan==4&&num==2){
                Informe(TEXT("Lectura  ")+ses.Respuesta);
                Verifica(!ses.Lista.IsEmpty()&&ses.Lista[0]==2,TEXT("Primera sugerencia en la interfaz · cubierta de la arteria"));
            }
            Informe(FString::Printf(TEXT("%d %d %d %d  %s  %s  %.3f  %d  %d"),num,ses.Vista,ses.Indice,ses.Numero(),*ses.Sitio.ToString(),*ses.Ojo.ToString(),ses.Abertura,durante.E.Piel[0].V.Num(),int(ses.Instrumento)));
            const bool redIzq=ses.Vista==FAstraCampo45::Coleccion&&ses.CasoTC()<0&&(ses.Seleccion()==1139||ses.Seleccion()==1081)&&durante.E.Piel[0].V.Num()>100&&durante.E.Piel[0].I.Num()>240;
            if(plan==14)Verifica(redIzq&&durante.E.Organos.IsEmpty()&&durante.E.Rotulos.Num()==(ses.ConMarcas?(ses.Entorno?3:1):0),TEXT("Ramas del bypass y anclas"));
            Verifica(ses.Vista==FAstraCampo45::Coleccion&&ses.CasoTC()<0?redIzq||!durante.E.Organos.IsEmpty():durante.E.Piel[0].V.Num()>1000,TEXT("Malla visible"));
            if(plan==18){
                const int inicio[]={0,5,10,20,25};
                const int i=num>=25?4:num>=20?3:num>=10?2:num>=5?1:0;
                Verifica(ses.Lectura4D()==i+1&&ses.Zona4D==num-inicio[i],TEXT("Relación del detalle con su lámina 4D"));
                Verifica(ses.FotoCorrecta(durante),TEXT("Fuente publicada 4D"));
            }
            if(plan==19){
                const int pagina[]={5,5,5,5,0,5,5,0,5,0,2,1,0};
                Verifica(ses.Lectura4D()==pagina[num],TEXT("Ida y vuelta en estudio 4D"));
                if(num==7)Verifica(ses.CasoTC()==7,TEXT("Cambio de estudio independiente"));
                if(num==8)Verifica(ses.CasoTC()<0&&ses.Zona4D==3,TEXT("Regreso al detalle del caso 9"));
            }
            if(plan==17){
                const int modo[]={0,1,1,2,3,3,0,4,4,4,0,0,3,0,2,0};
                Verifica(ses.SerieInstrumental()==modo[num],TEXT("Correspondencia con el instrumento"));
                if(modo[num])Verifica(ses.FotoCorrecta(durante),TEXT("Fuente instrumental visible"));
                if(modo[num]==2||modo[num]==3)Verifica(FMath::Abs(ses.GiroEco-(modo[num]==3?1.:0.))<1.e-5,TEXT("Orientación del plano respecto al eje de la DA"));
            }
            if(plan==15){
                const double mm[]={-2.,0.,0.,-2.,5.,-2.,10.,-3.,-1.,-3.};
                Verifica(FMath::Abs(ses.DistanciaPrueba()-mm[num])<.0001,TEXT("Respuesta milimétrica de la prueba"));
                if(num==9)Verifica(ses.CasoTC()==-1,TEXT("Regreso al tórax"));
            }
            if(plan==13){
                const int casos[]={-1,7,7,7,7,329,329,648,-1,7,-1,-1,-1,-1,7};
                Verifica(ses.CasoTC()==casos[num],TEXT("Correspondencia de angio-TC solo en fichas relacionadas"));
                if(num==8)Verifica(ses.Vista==FAstraCampo45::Coleccion&&ses.Indice==13&&FMath::Abs(durante.Giro-12.)<.001,TEXT("Regreso al ejemplar y cámara"));
            }
            if(plan==12){
                const int casos[]={-1,7,7,7,329,648,648,648,648,-1,7,-1};
                Verifica(ses.CasoTC()==casos[num],TEXT("Estudio y plano de angio-TC"));
                if(num==9)Verifica(ses.Vista==FAstraCampo45::Coronaria&&ses.Hallado>0&&FMath::Abs(durante.Zoom-1.14)<.001&&FMath::Abs(durante.Giro+9.)<.001,TEXT("Retorno al campo con apertura, escala y cámara"));
            }
            if(plan==11){
                const int luces[]={0,0,1,2,0,1,1,2,1,1,1,2};
                Verifica(ses.Luz==luces[num],TEXT("Estado de iluminación"));
            }
            if(plan==10){
                const int indices[]={0,1,2,3,4,5,5,4,4,-1};
                Verifica(ses.PasoGuiado()==indices[num],TEXT("Navegación de la clase"));
                if(num<9)Verifica(ses.GuiaConAudio()&&ses.FotoCorrecta(durante),TEXT("Narración e imagen enlazadas"));
            }
            if(plan==6){
                if(num==1||num==3||num==6)Verifica(ses.Hallado>0&&ses.Historia>0&&ses.Abertura>.018,TEXT("Movimiento localizado"));
                if(num==4||num==7)Verifica(ses.Abertura<.011&&ses.Hallado<0,TEXT("Reversión del relieve"));
            }
            if(ses.Vista==FAstraCampo45::Coleccion&&ses.CasoTC()<0){
                Verifica(redIzq||(durante.E.Organos.Contains(ses.Seleccion())&&ses.Seleccion()>=0),TEXT("Identidad del atlas"));
                Verifica(ses.FotoCorrecta(durante),FString::Printf(TEXT("Prueba de lectura de lámina %d"),ses.Indice));
            }
            if(plan!=9&&(plan!=18||num<10||num==14||num==10||num==19||num==22||num>=25))Foto(FString::Printf(TEXT("m%02d"),num));
        }
        return;
    }
