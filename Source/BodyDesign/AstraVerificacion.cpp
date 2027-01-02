#include "AstraCampo45.h"
#include "AstraTriplano.h"
#include "Materials/MaterialInterface.h"
#include "AstraParedVascular.h"
#include "AstraOperacion.h"
#include "AstraPreguntas.h"
#include "AstraPruebaMemoria.h"
#include "AstraRetornoCardio.h"
#include "Circulacion.h"
#include "AstraEstudioCorazon.h"
#include "AstraArbol.h"
#include "AstraFormas.h"
#include "AstraSitio.h"
bool AstraPlanoListo(const struct FAstraAtlas&);
#include "AstraRealidad.h"
#include "AstraTaller.h"
#include "AstraAtlas.h"
#include "AstraPerspectiva.h"
#include "AstraMesaAire.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "UnrealClient.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "UObject/UnrealType.h"

// Comprobación local de la ruta completa en una sesión aislada, sin dispositivo
// de audio ni ventana de usuario. No admite instrucciones ni rutas externas.
void ACirculacion::VerificarAtlas(){
    const int32 F=InicioAtlas;
    const bool PruebaPuente=FParse::Param(FCommandLine::Get(),TEXT("AstraPruebaPuente"));
    const bool PruebaVaso=FParse::Param(FCommandLine::Get(),TEXT("AstraPruebaVaso"));
    const bool PruebaRedCardio=FParse::Param(FCommandLine::Get(),TEXT("AstraPruebaRetornoCardio"));
    const bool PruebaLectura=FParse::Param(FCommandLine::Get(),TEXT("AstraPruebaMemoria"));
    const bool TCPrueba=FParse::Param(FCommandLine::Get(),TEXT("AstraTresPlanos"));
    const bool SerieMapa=FParse::Param(FCommandLine::Get(),TEXT("AstraOrientarLocal"));
    const bool SeriePanel=FParse::Param(FCommandLine::Get(),TEXT("AstraPanelLocal"));
    FString Raiz=FPaths::ProjectSavedDir()/(PruebaPuente?TEXT("ComprobacionPuente"):PruebaVaso?TEXT("ComprobacionVaso"):PruebaRedCardio?TEXT("ComprobacionRegreso"):PruebaLectura?TEXT("ComprobacionLectura"):TCPrueba?TEXT("ComprobacionTresPlanos"):SerieMapa?TEXT("ComprobacionUbicar"):SeriePanel?TEXT("ComprobacionPanelAstra"):TEXT("ComprobacionAstra"));
    // El comprobador usa una subcarpeta única y local. Nunca interpreta una ruta del usuario.
    if(PruebaPuente){
        FString Lote;
        if(FParse::Value(FCommandLine::Get(),TEXT("PuenteLote="),Lote)&&Lote.Len()==32){
            bool Limpio=true;
            for(TCHAR Letra:Lote)if(!FChar::IsHexDigit(Letra))Limpio=false;
            if(Limpio)Raiz=Raiz/Lote;
        }
    }
    const bool SinFotos=PruebaPuente&&FParse::Param(FCommandLine::Get(),TEXT("PuenteSinFotos"));
    const FString Ruta=Raiz/TEXT("PruebaNativa.txt");
    // Conservar también en memoria cada comprobación. Una lectura concurrente de la
    // consola de diagnóstico podía bloquear temporalmente el archivo de Windows.
    static FString HojaCompleta;
    auto Informe=[&](FString Texto){
        HojaCompleta+=Texto+TEXT("\n");
        FFileHelper::SaveStringToFile(Texto+TEXT("\n"),*Ruta,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
    };
    auto Verifica=[&](bool Cumple,const FString& Texto){
        if(!Cumple)++FallosAstra;
        Informe(FString(Cumple?TEXT("OK  "):TEXT("FALLO  "))+Texto);
    };
    auto Foto=[&](const FString& Nombre){
        if(!SinFotos)FScreenshotRequest::RequestScreenshot(Raiz/(Nombre+TEXT(".png")),true,false);
    };
    auto Fin=[&](){
        Informe(FString::Printf(TEXT("FIN   fallos=%d"),FallosAstra));DiagnosticoAstra=false;
        for(int j=0;j<8;++j){
            if(FFileHelper::SaveStringToFile(HojaCompleta,*Ruta,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))break;
            FPlatformProcess::Sleep(.03f);
        }
        UKismetSystemLibrary::QuitGame(this,nullptr,EQuitPreference::Quit,true);
    };
    if(F==1){
        FApp::SetUseFixedTimeStep(true);
        FApp::SetFixedDeltaTime(1./24.);
        IFileManager::Get().MakeDirectory(*Raiz,true);
        HojaCompleta=TEXT("ANATOMY ASTRA  /  Comprobación de la aplicación nativa\n");
        FFileHelper::SaveStringToFile(HojaCompleta,*Ruta,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
    // Sesión reproducible con el cuerpo visible, sin eventos de ratón sintéticos.
    // Usa la misma acción que el botón. La cámara sí debe alcanzar el objetivo.
// Ensayo reproducible en la sesión diagnóstica. Solo acciones locales predefinidas.
if(PruebaPuente){
    if(F==15)AbreAtlas(TEXT("inicio"));
    if(F<23)return;
#include "AstraEnsayo45.inl"
#if UE_BUILD_SHIPPING
    // Carta de control del material. Compara 19 encuadres de cine con el editor y
    // otros cuatro desde el visor normal. El lote solo admite acciones enumeradas.
    if(FParse::Param(FCommandLine::Get(),TEXT("PuenteMuestrasPared"))){
        if(!Atlas||!Atlas->Operacion||SinFotos){
            Verifica(false,TEXT("No se pudo iniciar el control visual de pared"));Fin();return;
        }
        auto& visor=*Atlas;
        auto& curso=*visor.Operacion;
        struct FMuestraLocal {const TCHAR* Id;const TCHAR* Nombre;double Pos;bool Cine;int32 Panel;};
        static const FMuestraLocal vistas[]={
            {TEXT("by_pared"),TEXT("p01x560"),0.06596287060127459,true,0},
            {TEXT("by_pared"),TEXT("p05x560"),0.2483458021612635,true,0},
            {TEXT("by_pared"),TEXT("p06x930"),0.3143225270157938,true,0},
            {TEXT("by_pared"),TEXT("p08x560"),0.3955056802438349,true,0},
            {TEXT("by_pared"),TEXT("p09x560"),0.4437240232751454,true,0},
            {TEXT("by_pared"),TEXT("p10x560"),0.490684400110834,true,0},
            {TEXT("by_pared"),TEXT("p11x560"),0.5376115267387088,true,0},
            {TEXT("by_pared"),TEXT("p13x337"),0.617080770296481,true,0},
            {TEXT("by_pared"),TEXT("p13x532"),0.6251044610695483,true,0},
            {TEXT("by_pared"),TEXT("p15x560"),0.7197949570518148,true,0},
            {TEXT("by_pared"),TEXT("p17x641"),0.8103625658077029,true,0},
            {TEXT("by_pared"),TEXT("p18x560"),0.8510335272928788,true,0},
            {TEXT("by_pared"),TEXT("p20x560"),0.9369797727902467,true,0},
            {TEXT("by_pared"),TEXT("p21x560"),0.9797007481296758,true,0},
            {TEXT("by_esternon"),TEXT("esternonx680"),0.68,true,0},
            {TEXT("by_separador"),TEXT("separadorx371"),0.371,true,0},
            {TEXT("by_mamaria"),TEXT("mamariax495"),0.495,true,0},
            {TEXT("by_mamaria"),TEXT("mamariax556"),0.556,true,0},
            {TEXT("by_mamaria"),TEXT("mamariax646"),0.646,true,0},
            {TEXT("by_mamaria"),TEXT("mamariax537"),0.537,false,0},
            {TEXT("by_pared"),TEXT("puntodevista0"),0.4771404821280133,false,0},
            {TEXT("by_pared"),TEXT("puntodevista1"),0.4771404821280133,false,1},
            {TEXT("by_pared"),TEXT("puntodevista2"),0.4771404821280133,false,2},
        };
        constexpr int32 Periodo=34;
        const int32 i=(F-23)/Periodo;
        const int32 pulso=(F-23)%Periodo;
        if(i>=static_cast<int32>(UE_ARRAY_COUNT(vistas))){Fin();return;}
        const auto& toma=vistas[i];
        if(pulso==0){
            if(!toma.Cine&&visor.Grabador)visor.FinalizarCaptura();
            const auto* indice=visor.Indice.Find(toma.Id);
            if(!indice||toma.Cine!=visor.Grabador.IsValid()){
                Verifica(false,FString(TEXT("Modo o plano no disponible  "))+toma.Nombre);Fin();return;
            }
            visor.Ver(*indice);visor.VistaLimpia=toma.Cine;
            if(!toma.Cine&&!visor.Pausa)visor.CambiarPausa();
            if(auto* pc=GetWorld()->GetFirstPlayerController())pc->bShowMouseCursor=false;
        }
        if(toma.Cine||pulso==0)visor.Tiempo=visor.Cap().Duracion*toma.Pos;
        if(pulso==8&&toma.Panel>0){
            visor.Tocar(TEXT("op.buscar"));visor.Tocar(TEXT("op.d.nuevo"));
        }
        if(pulso==13&&toma.Panel>1)visor.Tocar(TEXT("op.d.masPreguntas"));
        if(pulso==28){
            const bool material=curso.Material.IsValid()&&curso.Material.Get()->GetFName()==FName(TEXT("M_AstraPared"));
            const bool visible=visor.Cap().Id==toma.Id&&(toma.Panel>0?!curso.Panel.IsEmpty():curso.Panel.IsEmpty());
            const bool enPared=visor.Cap().Id==TEXT("by_pared");
            Verifica(visible&&(!enPared||(curso.ClasePared&&material)),FString(TEXT("Plano de control  "))+toma.Nombre);
            Informe(FString::Printf(TEXT("PLANO %s,0,1,%.4f,%d,%d,%d"),toma.Nombre,visor.Tiempo,
                visor.E.Frase,visor.E.Piel[0].I.Num()/3,visor.E.Organos.Num()));
            Foto(toma.Nombre);
        }
        return;
    }
#endif
    if(F==50){
        Verifica(!Atlas,TEXT("El recorrido de fisiología abre el cuerpo"));
        OrdenAstra(TEXT("inicio"));
        return;
    }
    if(!Atlas||!Atlas->Operacion){
        if(F>=40&&F<=49)return;
        Verifica(false,TEXT("No se pudo cargar Operación"));Fin();return;
    }
    auto& a=*Atlas;
    auto& o=*a.Operacion;
    auto mandar=[&](const TCHAR* cod,double v=.5){a.Tocar(cod,v);};
    auto hay=[&](const FString& accion){
        return a.Areas.ContainsByPredicate([&](const auto& i){return i.Codigo==accion;});
    };
    if(F==23){
        Verifica(o.Portada()&&a.Pausa&&hay(TEXT("op.iniciar"))&&hay(TEXT("op.cuerpo")),TEXT("Inicio con dos recorridos"));
        Verifica(o.Principal.Num()==26&&o.Ramas.Num()==10&&o.Pasos.Num()==46,TEXT("Cobertura de la operación"));
        Foto(TEXT("00_Inicio"));
    }
    if(F==26)mandar(TEXT("op.mapa"));
    if(F==30){
        Verifica(hay(TEXT("op.ir.cuerpo"))&&hay(TEXT("op.ir.territorio")),TEXT("Desde inicio aparece el mapa"));
        Foto(TEXT("01_Indice"));
    }
    if(F==33)mandar(TEXT("op.cerrar"));
    if(F==39)mandar(TEXT("op.cuerpo"));
    if(F==54)mandar(TEXT("op.iniciar"));
    if(F==61){
        Verifica(FAstraOperacion::Activa(a)&&o.Es(TEXT("cuerpo"))&&!a.Pausa&&a.Tiempo>0.,TEXT("Comienza el recorrido principal"));
        mandar(TEXT("op.pausa"));
    }
    if(F==64){
        Verifica(a.Pausa,TEXT("La pausa detiene la narración"));
        mandar(TEXT("op.sig"));
    }
    if(F==68){
        Verifica(o.Es(TEXT("territorio")),TEXT("Avance a territorio"));
        mandar(TEXT("op.ant"));
    }
    if(F==72){
        Verifica(o.Es(TEXT("cuerpo")),TEXT("Retroceso al cuerpo"));
        a.Ir(TEXT("bypass lectura"));
        mandar(TEXT("op.tiempo"),.45);
        if(!a.Pausa)mandar(TEXT("op.pausa"));
    }
    if(F==77){
        Verifica(hay(TEXT("op.var.presion"))&&hay(TEXT("op.var.nativa"))&&hay(TEXT("op.var.puente")),TEXT("Controles del circuito"));
        Verifica(o.Serie.Media>34.&&o.Serie.Media<36.&&o.Serie.PIValido,TEXT("Referencia pulsátil"));
        mandar(TEXT("op.desvios"));
    }
    if(F==80){
        Verifica(o.Panel==TEXT("ramas")&&hay(TEXT("op.ir.origen"))&&hay(TEXT("op.ir.inversion")),TEXT("Desde la lectura se llega a la simulación y al caso publicado"));
        Foto(TEXT("02_Ramas"));
    }
    if(F==84)mandar(TEXT("op.ir.origen"));
    if(F==87)mandar(TEXT("op.var.presion"),.16);
    if(F==93){
        Verifica(o.Es(TEXT("origen"))&&o.Manual&&o.Serie.Media<0.&&!o.Serie.PIValido&&o.Serie.MediaLecho>0.,TEXT("Inversión local con perfusión regional positiva"));
        Foto(TEXT("03_Inversion"));
    }
    if(F==96)mandar(TEXT("op.rebobinar"));
    if(F==110){
        Verifica(o.EnRetorno&&o.Ajuste.Presion>62.&&o.Ajuste.Presion<95.,TEXT("Se ve el regreso progresivo"));
        Foto(TEXT("04_Retorno"));
    }
    if(F==132){
        Verifica(!o.EnRetorno&&o.Ajuste.Presion==95.&&o.Comparar&&o.Traza.Media<0.&&o.Serie.Media>34.,TEXT("Al rebobinar persiste la traza anterior"));
        Foto(TEXT("05_Comparar"));
    }
    if(F==136)mandar(TEXT("op.volver"));
    if(F==140){
        Verifica(o.Es(TEXT("lectura"))&&FMath::IsNearlyEqual(a.Tiempo,.45*a.Cap().Duracion,.01)&&a.Pausa,TEXT("Regreso exacto a la pregunta de origen"));
        mandar(TEXT("op.caso.2"));
    }
    if(F==145){
        Verifica(o.Serie.Media<o.Base.Media&&o.Serie.MediaLecho>o.Base.MediaLecho,TEXT("Competencia de la coronaria nativa"));
        mandar(TEXT("op.fisio"));
    }
    if(F==153){
        Verifica(o.Visitando&&a.Vista&&hay(TEXT("op.retorno")),TEXT("Navegación en la misma ventana hacia el ciclo cardíaco"));
        Foto(TEXT("06_Enlace"));
    }
    if(F==158)mandar(TEXT("op.retorno"));
    if(F==162){
        Verifica(o.Es(TEXT("lectura"))&&!o.Visitando&&o.Manual&&o.Ajuste.Nativa==1.&&o.Serie.Media<o.Base.Media,TEXT("Recupera la misma comparación"));
        mandar(TEXT("op.caso.3"));
    }
    if(F==167){
        Verifica(o.Serie.Media<o.Base.Media&&o.Serie.MediaLecho<o.Base.MediaLecho,TEXT("Pérdida por resistencia"));
        a.Ir(TEXT("bypass rinon"));
        mandar(TEXT("op.var.sistema"),.83);
    }
    if(F==175){
        Verifica(o.EstadoOrgano>.829&&o.EstadoOrgano<.831,TEXT("Presión venosa y riñón enlazados"));
        Foto(TEXT("07_Renal"));
        mandar(TEXT("op.fisio"));
    }
    if(F==183){
        Verifica(o.Visitando&&hay(TEXT("op.retorno")),TEXT("La referencia glomerular permite volver"));
        mandar(TEXT("op.retorno"));
    }
    if(F==188){
        Verifica(o.Es(TEXT("rinon"))&&o.Manual&&o.EstadoOrgano>.82,TEXT("Persiste el parámetro renal"));
        a.Ir(TEXT("bypass plano"));
        mandar(TEXT("op.parte.2"));
    }
    if(F==194){
        Verifica(o.Parte==2&&o.Anclas.Num()==a.E.Rotulos.Num()+6,TEXT("La mitral se identifica en la lámina y en el volumen"));
        Foto(TEXT("08_Mitral"));
    }
    if(F==197){
        a.Ir(TEXT("bypass latido"));mandar(TEXT("op.var.video"),.325);
    }
    if(F==206){
        Verifica(o.Manual&&o.Fijo&&FMath::IsNearlyEqual(o.TiempoVideo,44./25.,.00001)&&FMath::Abs(o.Reloj)<.00001,TEXT("Revisión independiente del ecocardiograma"));
        Foto(TEXT("09_Eco"));
    }
    if(F>=212&&F<212+45*5){
        const int32 tramo=(F-212)/5;
        const auto& n=o.Pasos[tramo+1];
        switch((F-212)%5){
            case 0:a.Ir(TEXT("bypass ")+n.Id);mandar(TEXT("op.tiempo"),.52);break;
            case 4:{
                const FString nombre=TEXT("    /    ")+n.Id;
                Verifica(FAstraOperacion::Activa(a)&&o.N().Id==n.Id&&hay(TEXT("op.mapa"))&&hay(TEXT("op.fisio")),TEXT("Navegación")+nombre);
                Verifica(a.Cap().Urls.Num()>0&&a.Cap().Frases.Num()==a.Cap().Inicio.Num(),TEXT("Documentación")+nombre);
                Verifica(a.E.Piel[0].V.Num()>0||a.E.Organos.Num()>0,TEXT("Anatomía")+nombre);
                if(!FParse::Param(FCommandLine::Get(),TEXT("PuenteSinVoz")))
                    Verifica(FMath::Abs(a.Audio.Num()/44100.-a.Cap().Duracion)<.001,TEXT("Reloj de voz")+nombre);
                break;
            }
            default:break;
        }
    }
    if(F==438)a.Ir(TEXT("bypass origen"));
    if(F==441)mandar(TEXT("op.tiempo"),.971);
    if(F==445){
        Verifica(o.Comparar&&o.Serie.Media>34.&&o.Traza.Media<0.&&o.Ajuste.Presion==95.,TEXT("La variable no vuelve a desviarse después del segundo pase"));
        mandar(TEXT("op.inicio"));
    }
    if(F==449){
        Verifica(o.Portada()&&!o.Visitando&&o.Pila.IsEmpty(),TEXT("El inicio cierra la historia de exploración"));
        a.Ir(TEXT("bypass lectura"));mandar(TEXT("op.tiempo"),.4);
        if(!a.Pausa)mandar(TEXT("op.pausa"));
    }
    if(F==453){
        Verifica(hay(TEXT("op.red")),TEXT("El laboratorio es accesible desde la operación"));
        mandar(TEXT("op.red"));
    }
    if(F==457){
        Verifica(o.Enlace==0&&a.Pausa&&hay(TEXT("op.red.ver.2"))&&hay(TEXT("op.var.diferencia")),TEXT("La guía se pausa y permite explorar los órganos"));
        mandar(TEXT("op.red.base"));mandar(TEXT("op.red.pausa"));mandar(TEXT("op.red.guardar"));
    }
    if(F==460){
        Verifica(o.RedPausa&&FMath::Abs(o.Vivo.Gasto-5.25)<.001&&FMath::Abs(o.Vivo.Aporte-1035.725)<.01&&o.Vivo.Gradiente==89.,TEXT("Unidades de gasto, oxígeno y gradiente"));
        mandar(TEXT("op.var.radio"),.12);mandar(TEXT("op.red.ver.1"));
    }
    if(F==465){
        Verifica(o.Enlace==1&&o.Vivo.Radio<.4&&o.Vivo.Ciclo.Media<o.Comparacion.Ciclo.Media*.5&&o.Vivo.Aporte==o.Comparacion.Aporte&&FMath::Abs(o.Vivo.ErrorBalance)<1.e-7,TEXT("Calibre local, conservación del caudal y gasto independiente"));
        Foto(TEXT("11_Enlace"));
    }
    if(F==467){
        mandar(TEXT("op.var.venosa"),1.);mandar(TEXT("op.red.ver.4"));
    }
    if(F==469){
        Verifica(o.Enlace==4&&o.Vivo.Gradiente==77.&&o.Vivo.Pulmonar==o.Comparacion.Pulmonar,TEXT("Cambio de salida venosa sin inferir filtrado"));
        mandar(TEXT("op.var.sistole"),0.);mandar(TEXT("op.var.auricula"),1.);
        mandar(TEXT("op.red.ver.3"));mandar(TEXT("op.red.senal"));
    }
    if(F==473){
        Verifica(o.Enlace==3&&o.FaltaRegistro&&FMath::Abs(o.Vivo.Pulmonar-22.95)<.001&&o.Vivo.Aporte<660.,TEXT("El cálculo continúa con otra presión pulmonar aunque se pierda la señal"));
        Foto(TEXT("12_Pulmon"));
    }
    if(F==475){
        mandar(TEXT("op.var.diferencia"),.6);mandar(TEXT("op.red.info"));
    }
    if(F==477){
        Verifica(hay(TEXT("op.red.url.5"))&&o.NotasRed&&!hay(TEXT("op.var.media"))&&o.Vivo.Rama.Presion==80.,TEXT("El cuadro de fuentes bloquea los mandos y explica los supuestos"));
        mandar(TEXT("op.red.info"));mandar(TEXT("op.red.ver.2"));mandar(TEXT("op.red.volver"));
    }
    if(F==483){
        Verifica(o.Enlace==2&&(o.VueltaRed>=0.||o.RedGuardada),TEXT("Vuelta a la referencia desde el modelo global"));
        o.AvanzarRed(1.5);
    }
    if(F==487){
        Verifica(o.RedGuardada&&o.Vivo.Aporte==o.Comparacion.Aporte&&o.Vivo.Radio==1.&&!o.FaltaRegistro&&o.Viaje.Equals(o.AntesDeVolver,.001)&&o.Alterado.Gradiente==77.,TEXT("Recupera el sensor, el pulso y los trazadores sin borrar la comparación"));
        Foto(TEXT("13_Comparacion"));
    }
    if(F==489){
        mandar(TEXT("op.volver"));
    }
    if(F==492){
        Verifica(o.Enlace<0&&o.Es(TEXT("lectura"))&&a.Pausa&&FMath::Abs(a.Tiempo-.4*a.Cap().Duracion)<.05,TEXT("Mismo instante de lectura al volver del laboratorio"));
        mandar(TEXT("op.anatomia"));
    }
    if(F==496){
        Verifica(hay(TEXT("op.atlas.0")),TEXT("La anatomía ofrece referencias al modelo de cuerpo entero"));
        mandar(TEXT("op.atlas.0"));
    }
    if(F==503){
        Verifica(o.Visitando&&hay(TEXT("op.retorno")),TEXT("El catálogo de piezas mantiene el regreso a Operación"));
        Foto(TEXT("14_Anatomia"));
    }
    if(F==505){mandar(TEXT("op.retorno"));
    }
    if(F==509){
        Verifica(!o.Visitando&&o.Es(TEXT("lectura"))&&a.Pausa&&FMath::Abs(a.Tiempo-.4*a.Cap().Duracion)<.05,TEXT("Desde las piezas se recupera la misma frase"));
        mandar(TEXT("op.red"));
    }
    if(F==513){
        Verifica(o.Enlace==0&&hay(TEXT("op.red.modo"))&&hay(TEXT("op.red.demo")),TEXT("El mapa abre el circuito y el ejemplo narrado en la misma ventana"));
        const double suma=o.Vivo.Ciclo.MediaLecho;
        Verifica(hay(TEXT("op.red.ver.5")),TEXT("Acceso independiente al sensor y a las dos vías"));
        mandar(TEXT("op.red.ver.5"));
        Verifica(o.Enlace==5&&o.Vivo.Ciclo.MediaLecho==suma,TEXT("Enfocar la sonda deja el cálculo intacto"));
        mandar(TEXT("op.red.ver.0"));
        Verifica(o.Enlace==0&&o.Vivo.Ciclo.MediaLecho==suma,TEXT("Al cambiar de plano se recupera la unión del puente con la coronaria"));
        mandar(TEXT("op.var.venosa"),1.);mandar(TEXT("op.red.guardar"));mandar(TEXT("op.red.modo"));
    }
    if(F==517){
        Verifica(o.Vivo.U.Acoplar&&hay(TEXT("op.var.perdida"))&&!hay(TEXT("op.var.sistole"))&&FMath::Abs(o.Vivo.Gasto-5.152)<.005&&FMath::Abs(o.Vivo.FlujoPulmonar-o.Vivo.Gasto)<.001,TEXT("Circulación vinculada. En equilibrio el caudal medio pulmonar coincide con el sistémico"));
        mandar(TEXT("op.var.perdida"),1.);mandar(TEXT("op.red.ver.2"));
    }
    if(F==521){
        Verifica(o.Vivo.U.Auricula>o.Comparacion.U.Auricula&&o.Vivo.Pulmonar>o.Comparacion.Pulmonar&&o.Vivo.Gradiente<o.Comparacion.Gradiente&&o.Vivo.Gasto<4.51&&o.Vivo.Eyeccion<37.&&o.Vivo.Deriva<1.e-6,TEXT("Un cambio ventricular modifica presiones y flujo en otras ramas, conservando el volumen"));
        Foto(TEXT("15_Vinculado"));
    }
    if(F==523){
        const double gasto=o.Vivo.Gasto,puente=o.Vivo.Ciclo.Media;
        mandar(TEXT("op.var.radio"),.1);
        Verifica(o.Vivo.Gasto==gasto&&o.Vivo.Ciclo.Media<puente*.5,TEXT("Un cambio de calibre se limita al circuito regional"));
        mandar(TEXT("op.red.modo"));
    }
    if(F==526){
        Verifica(!o.Vivo.U.Acoplar&&o.Vivo.U.Venosa==18.&&o.Comparacion.U.Venosa==18.,TEXT("Cada modo conserva su referencia"));
        mandar(TEXT("op.red.demo"));
    }
    if(F==530){
        const bool valida=o.Demostracion&&a.Cap().Id==TEXT("by_laboratorio")&&a.Cap().Frases.Num()==33&&o.Enlace==0&&hay(TEXT("op.red.tomar"));
        Verifica(valida,TEXT("Entra al ejemplo de 33 frases desde Conexiones"));
        if(!valida){Fin();return;}
        if(!FParse::Param(FCommandLine::Get(),TEXT("PuenteSinVoz")))Verifica(FMath::Abs(a.Audio.Num()/44100.-a.Cap().Duracion)<.001,TEXT("Reloj del ejemplo narrado"));
        if(!a.Pausa)mandar(TEXT("op.red.pausa"));
    }
    if(F>=532&&F<631){
        const int32 i=(F-532)/3;
        const auto& c=a.Cap();
        if((F-532)%3==0){
            const double f0=c.Inicio[i],f1=i+1<c.Inicio.Num()?c.Inicio[i+1]:c.Duracion;
            mandar(TEXT("op.var.guia"),(f0+(f1-f0)*.85)/c.Duracion);
        }else if((F-532)%3==2){
            Verifica(o.Frase==i&&o.Demostracion&&a.Pausa&&FMath::Abs(o.Vivo.ErrorBalance)<.0001&&(a.E.Piel[0].V.Num()>0||a.E.Organos.Num()>0),TEXT("Frase y geometría del mapa   /   ")+FString::FromInt(i+1));
            if(i==4)Verifica(o.FaltaRegistro&&o.Vivo.Ciclo.Media>35.,TEXT("Sin señal y con flujo"));
            if(i==11)Verifica(FMath::Abs(o.Vivo.Radio-.5)<.00001&&FMath::Abs(o.Vivo.ConductanciaLocal-.0625)<.00001,TEXT("El tramo tiene la mitad del radio y una dieciseisava parte de conductancia"));
            if(i==12)Verifica(o.Vivo.Ciclo.MediaLecho<44.&&o.Vivo.Ciclo.Media<23.,TEXT("Disminuyen el flujo del puente y el total"));
            if(i==15)Verifica(o.Vivo.Ciclo.MediaLecho>53.&&o.Vivo.Ciclo.Media<16.,TEXT("Baja el caudal del puente, aumenta el total"));
            if(i==21)Verifica(o.Vivo.Gasto==3.75&&FMath::Abs(o.Vivo.Aporte-739.8)<.1,TEXT("El mapa y la locución usan el mismo contenido de oxígeno"));
            if(i==4)Verifica(o.Enlace==5&&o.FaltaRegistro,TEXT("La señal se pierde con la sonda a la vista"));
            if(i==1||i==12||i==15)Verifica(o.Enlace==0,TEXT("Al sumar las dos ramas se ve la unión"));
            if(i==25)Verifica(o.Enlace==3&&FMath::Abs(o.Vivo.Pulmonar-19.625)<.001,TEXT("Presión en el extremo pulmonar"));
            if(i==29)Verifica(o.Enlace==4&&o.Vivo.Gradiente==79.,TEXT("Aumento de la presión venosa y disminución del gradiente"));
            if(i==31)Verifica(o.RedGuardada&&o.Vivo.Gradiente==89.,TEXT("Rebobinado narrado y estado restaurado"));
        }
    }
    if(F==631)mandar(TEXT("op.var.guia"),4.22/a.Cap().Duracion);
    if(F==633){
        Verifica(o.Frase==0&&o.Enlace==5&&o.Demostracion,TEXT("Presentación de la sonda sobre el trayecto"));
        o.Posicion=FVector(o.AltoCM,0.,0.);
        mandar(TEXT("op.red.tomar"));
    }
    if(F==636){
        Verifica(o.PruebaManual&&o.MantenerEncuadre&&FMath::Abs(o.AltoCM-o.Posicion.X)<.0005,TEXT("Misma escala al detener la cámara en el traslado hacia la sonda"));
        mandar(TEXT("op.red.ver.0"));
        Verifica(!o.MantenerEncuadre&&o.Enlace==0,TEXT("La elección de otra vista libera la cámara"));
        mandar(TEXT("op.red.demo"));
    }
    if(F==641&&!a.Pausa)mandar(TEXT("op.red.pausa"));
    if(F==644)mandar(TEXT("op.var.guia"),(a.Cap().Inicio[15]+.1)/a.Cap().Duracion);
    if(F==648){
        Foto(TEXT("16_Practica"));
        mandar(TEXT("op.red.tomar"));
    }
    if(F==653){
        Verifica(!o.Demostracion&&o.RedPausa&&o.Vivo.U.Nativa==1.&&o.Frase==15&&hay(TEXT("op.var.nativa")),TEXT("Pasar de la explicación a manipular los mismos valores"));
        mandar(TEXT("op.var.nativa"),.15);mandar(TEXT("op.red.demo"));
    }
    if(F==657){
        Verifica(o.Demostracion&&o.Frase==15&&o.Vivo.U.Nativa==1.,TEXT("Volver a la misma frase del ejemplo después de probar otra variable"));
        mandar(TEXT("op.volver"));
    }
    if(F==661){
        Verifica(o.Es(TEXT("lectura"))&&!o.Demostracion&&o.Enlace<0&&a.Pausa&&FMath::Abs(a.Tiempo-.4*a.Cap().Duracion)<.05,TEXT("Salida al mismo paso de la operación después de las dos modalidades"));
        mandar(TEXT("op.inicio"));
    }
    if(F==665){
        a.Ir(TEXT("bypass lectura"));mandar(TEXT("op.tiempo"),.37);
        if(!a.Pausa)mandar(TEXT("op.pausa"));
    }
    if(F==668)mandar(TEXT("op.red"));
    if(F==671)mandar(TEXT("op.red.modo"));
    if(F==674){
        Verifica(o.Vivo.U.Acoplar&&hay(TEXT("op.red.demo")),TEXT("Lección disponible en el modo vinculado"));
        mandar(TEXT("op.red.demo"));
    }
    if(F==678){
        const bool valida=o.Demostracion&&o.ClaseLatido&&a.Cap().Id==TEXT("by_vinculo")&&a.Cap().Frases.Num()==37&&o.Enlace==2&&hay(TEXT("op.red.tomar"));
        Verifica(valida,TEXT("Entra a la clase del latido con las 37 frases y el corazón de referencia"));
        if(!valida){Fin();return;}
        if(!FParse::Param(FCommandLine::Get(),TEXT("PuenteSinVoz")))Verifica(FMath::Abs(a.Audio.Num()/44100.-a.Cap().Duracion)<.001,TEXT("Duración de la voz y del reloj del circuito"));
        if(!a.Pausa)mandar(TEXT("op.red.pausa"));
    }
    if(F>=681&&F<792){
        const int32 i=(F-681)/3;
        const auto& c=a.Cap();
        if((F-681)%3==0){
            const double t0=c.Inicio[i],t1=i+1<c.Inicio.Num()?c.Inicio[i+1]:c.Duracion;
            mandar(TEXT("op.var.guia"),(t0+(t1-t0)*.87)/c.Duracion);
        }else if((F-681)%3==2){
            const auto& vivo=o.Vivo;
            const bool geometria=a.E.Piel[0].V.Num()>0||a.E.Organos.Num()>0;
            Verifica(o.Frase==i&&o.Demostracion&&a.Pausa&&vivo.U.Acoplar&&geometria&&FMath::Abs(vivo.ErrorBalance)<.0001&&vivo.Deriva<1.e-6&&FMath::Abs(vivo.Gasto-vivo.FlujoPulmonar)<.001,TEXT("Equilibrio y geometría en la frase vinculada   /   ")+FString::FromInt(i+1));
            if(i==0)Verifica(FMath::Abs(vivo.Gasto-5.152)<.005&&FMath::Abs(vivo.Ciclo.Media-35.316)<.005&&FMath::Abs(vivo.Aporte-1016.)<1.,TEXT("Referencia del latido completo"));
            if(i==3)Verifica(o.CorteRed&&o.Enlace==2&&FMath::Abs(vivo.Eyeccion-55.52)<.05,TEXT("Detalle de cavidades en el corazón de referencia"));
            if(i==9){
                Verifica(o.CorteRed&&o.Enlace==2&&FMath::Abs(vivo.Eyeccion-36.72)<.05&&FMath::Abs(vivo.Gasto-4.498)<.005,TEXT("Menor contracción y fracción de eyección en el mismo plano"));
                Foto(TEXT("17_Fraccion"));
            }
            if(i==16)Verifica(o.Enlace==3&&FMath::Abs(vivo.Pulmonar-18.01)<.04&&vivo.U.Auricula>o.Comparacion.U.Auricula,TEXT("Balance de la circulación pulmonar"));
            if(i==18)Verifica(o.Enlace==4&&FMath::Abs(vivo.Gradiente-77.21)<.04,TEXT("Diferencia de presiones en el riñón"));
            if(i==20)Verifica(o.Enlace==0&&FMath::Abs(vivo.Ciclo.Media-31.344)<.005,TEXT("Primero se mira la unión al bajar la presión"));
            if(i==21)Verifica(o.Enlace==5&&FMath::Abs(vivo.Ciclo.Media-31.344)<.005,TEXT("Lectura con la primera perturbación"));
            if(i==25)Verifica(o.Enlace==5&&FMath::Abs(vivo.Ciclo.Media-35.448)<.005&&FMath::Abs(vivo.Gasto-4.283)<.005&&FMath::Abs(vivo.Aporte-845.)<1.,TEXT("Lectura cercana a la referencia con menor gasto y aporte de oxígeno"));
            if(i==30||i==35)Verifica(o.RedGuardada&&o.Reloj==0.&&o.Viaje.Size()<1.e-8&&FMath::Abs(vivo.Gasto-5.152)<.005&&FMath::Abs(vivo.Ciclo.Media-35.316)<.005,TEXT("Se recuperan los mandos, el mismo latido y las marcas"));
            if(i==31)Verifica(o.Enlace==1&&FMath::Abs(vivo.Radio-.5)<1.e-6,TEXT("Ensayo local en la luz del vaso"));
            if(i==32)Verifica(o.Enlace==0&&FMath::Abs(vivo.Ciclo.Media-22.435)<.005&&FMath::Abs(vivo.Ciclo.MediaLecho-43.467)<.005&&vivo.Gasto==o.Comparacion.Gasto,TEXT("La vía nativa compensa una parte sin alterar el gasto total en el modelo"));
        }
    }
    if(F==793)mandar(TEXT("op.var.guia"),(a.Cap().Inicio[9]+.4)/a.Cap().Duracion);
    if(F==796)mandar(TEXT("op.red.tomar"));
    if(F==800){
        Verifica(o.PruebaManual&&o.ClaseLatido&&o.CorteRed&&o.Frase==9&&hay(TEXT("op.red.corte"))&&FMath::Abs(o.Vivo.Gasto-4.498)<.005,TEXT("Tomar el control en el mismo corte sin reiniciar el latido"));
        mandar(TEXT("op.red.guardar"));mandar(TEXT("op.var.perdida"),0.);
        Verifica(o.Vivo.Gasto>5.15&&o.Comparacion.Gasto<4.5,TEXT("La referencia permanece al cambiar la contracción"));
        mandar(TEXT("op.red.corte"));
    }
    if(F==804){
        Verifica(o.Enlace==2&&!o.CorteRed&&o.Vivo.Gasto>5.15,TEXT("Cuerpo y ventrículo usan la misma circulación"));
        mandar(TEXT("op.red.corte"));mandar(TEXT("op.red.demo"));
    }
    if(F==809){
        Verifica(o.Demostracion&&o.CorteRed&&o.ClaseLatido&&o.Frase==9&&o.Vivo.Gasto<4.5,TEXT("Recuperar la frase y el circuito después de la prueba libre"));
        mandar(TEXT("op.volver"));
    }
    if(F==813){
        Verifica(o.Es(TEXT("lectura"))&&o.Enlace<0&&a.Pausa&&FMath::Abs(a.Tiempo-.37*a.Cap().Duracion)<.05,TEXT("Regreso al punto de entrada desde la clase vinculada"));
        OrdenAstra(TEXT("latido vinculado"));
    }
    if(F==818){
        Verifica(o.ClaseLatido&&o.Demostracion&&a.Cap().Id==TEXT("by_vinculo"),TEXT("Entrada por el comando escrito al caso de dos estados"));
        mandar(TEXT("op.volver"));
    }
    if(F==823)mandar(TEXT("op.inicio"));
    if(F==825){
        a.Ir(TEXT("bypass lectura"));mandar(TEXT("op.tiempo"),.25);
        if(!a.Pausa)mandar(TEXT("op.pausa"));
    }
    if(F==828)mandar(TEXT("op.red"));
    if(F==831){
        mandar(TEXT("op.red.base"));mandar(TEXT("op.red.pausa"));
        mandar(TEXT("op.red.modo"));mandar(TEXT("op.red.corte"));
        mandar(TEXT("op.var.perdida"),1.);
        mandar(TEXT("op.red.guardar"));mandar(TEXT("op.var.perdida"),.2);
    }
    if(F==835){
        Verifica(o.CorteRed&&hay(TEXT("op.red.abdomen")),TEXT("La visita al abdomen se abre en los controles del laboratorio"));
        mandar(TEXT("op.red.abdomen"));
    }
    if(F==841){
        const bool valida=o.Demostracion&&o.ClaseAbdomen&&a.Cap().Id==TEXT("by_abdomen")&&a.Cap().Frases.Num()==32&&o.DesdeSala.Existe&&hay(TEXT("op.red.tomar"));
        Verifica(valida,TEXT("Ingreso a Conexiones de abdomen y pulmón"));
        if(!valida){Fin();return;}
        if(!FParse::Param(FCommandLine::Get(),TEXT("PuenteSinVoz")))Verifica(FMath::Abs(a.Audio.Num()/44100.-a.Cap().Duracion)<.001,TEXT("Voz completa en el estudio respiratorio"));
        if(!a.Pausa)mandar(TEXT("op.red.pausa"));
    }
    if(F>=843&&F<939){
        const int32 i=(F-843)/3;
        const auto& c=a.Cap();
        if((F-843)%3==0){
            const double t0=c.Inicio[i],t1=i+1<c.Inicio.Num()?c.Inicio[i+1]:c.Duracion;
            mandar(TEXT("op.var.guia"),(t0+(t1-t0)*.83)/c.Duracion);
        }else if((F-843)%3==2){
            const auto& z=o.Abdomen.Vista;
            const auto r=z.Valores();
            Verifica(o.Frase==i&&o.Demostracion&&a.Pausa&&z.Plano==o.PlanosAbdomen[i]&&a.E.Piel[0].V.Num()>500&&a.E.Rotulos.Num()>0&&z.Carga>=0.&&z.Carga<=1.&&r.Pico>r.Meseta,TEXT("Geometría, frase, carga y toma abdominal   /   ")+FString::FromInt(i+1));
            if(i==1)Foto(TEXT("18_Abdomen"));
            if(i==6)Verifica(z.Carga==1.,TEXT("La dirección del desplazamiento en la explicación mecánica"));
            if(i==9)Verifica(!z.Modelo&&r.Pico==26.2&&r.Meseta==22.5&&z.TomaReal==0,TEXT("Control inicial publicado"));
            if(i==11)Verifica(r.Pico==30.3&&z.Carga==1.&&z.TomaReal==1,TEXT("Pico con expansión abdominal"));
            if(i==14)Foto(TEXT("19_Meseta"));
            if(i==18)Verifica(z.Modelo&&FMath::Abs(r.Salto()-7.8)<.0001&&r.Meseta==22.5,TEXT("Primera hipótesis a meseta constante"));
            if(i==19)Verifica(z.Modelo&&r.Pico==26.2&&z.Tiempo==0.,TEXT("Rebobinar la primera hipótesis y recuperar el mismo instante"));
            if(i==21)Verifica(z.Modelo&&FMath::Abs(r.Meseta-26.6)<.0001&&FMath::Abs(r.Salto()-3.7)<.0001,TEXT("Segunda hipótesis a separación constante"));
            if(i==23)Verifica(!z.Modelo&&FMath::Abs(r.Salto()-4.2)<.0001,TEXT("Volver a las medias del grupo, sin mezclar con la hipótesis"));
            if(i==26)Foto(TEXT("20_Gasometria"));
            if(i==27)Verifica(z.TomaReal==2&&r.Pico==24.5&&z.Carga==0.,TEXT("Primera medición tras retirada del gas"));
            if(i==29)Verifica(z.TomaReal==3&&r.Meseta==21.8,TEXT("Última toma respiratoria"));
        }
    }
    if(F==941)mandar(TEXT("op.var.guia"),(a.Cap().Inicio[6]+.1)/a.Cap().Duracion);
    if(F==945)mandar(TEXT("op.red.tomar"));
    if(F==948){
        Verifica(o.Abdomen.Libre&&o.Abdomen.Vista.Carga==1.&&o.Abdomen.Pausa,TEXT("La carga de la cúpula queda igual al tomar el control"));
        mandar(TEXT("op.gas.toma.3"));
    }
    if(F==951){
        Verifica(o.Abdomen.Vista.TomaReal==3&&hay(TEXT("op.gas.comparar")),TEXT("Toma individual navegable por el lector"));
        mandar(TEXT("op.gas.comparar"));
    }
    if(F==954){
        Verifica(o.Abdomen.Vista.Modelo&&hay(TEXT("op.var.mezcla"))&&FMath::Abs(o.Abdomen.Vista.Valores().Meseta-26.1)<.001,TEXT("Repartir el pico a partir de las medias"));
        mandar(TEXT("op.var.mezcla"),.5);
        Verifica(FMath::Abs(o.Abdomen.Vista.Valores().Pico-30.3)<.0001&&FMath::Abs(o.Abdomen.Vista.Valores().Meseta-24.55)<.0001,TEXT("Mismo pico con otro reparto"));
    }
    if(F==958){Foto(TEXT("21_Reparto"));mandar(TEXT("op.gas.fuentes"));}
    if(F==961){
        Verifica(hay(TEXT("op.gas.enlace.2"))&&!hay(TEXT("op.var.mezcla")),TEXT("El panel de referencias deja inactiva la práctica"));
        mandar(TEXT("op.volver"));mandar(TEXT("op.red.volver"));
        o.Abdomen.Avanzar(2.1);
        Verifica(o.Abdomen.Vista.Tiempo==0.&&o.Abdomen.Vista.Valores().Meseta==22.5&&o.Abdomen.Pausa,TEXT("Rebobinar desde la hipótesis libre"));
        mandar(TEXT("op.red.tomar"));
    }
    if(F==965){
        Verifica(!o.Abdomen.Libre&&o.Frase==6&&o.Abdomen.Vista.Carga==1.&&a.Pausa,TEXT("Regreso a la frase abdominal en pausa"));
        mandar(TEXT("op.volver"));
    }
    if(F==970){
        Verifica(!o.ClaseAbdomen&&o.CorteRed&&o.Vivo.U.Acoplar&&o.RedPausa&&FMath::Abs(o.Vivo.U.Perdida-.116)<.0001&&FMath::Abs(o.Comparacion.U.Perdida-.58)<.0001,TEXT("El ventrículo recupera su corte y ambas configuraciones al regresar"));
        mandar(TEXT("op.volver"));
    }
    if(F==975){
        Verifica(o.Es(TEXT("lectura"))&&o.Enlace<0&&a.Pausa&&FMath::Abs(a.Tiempo-.25*a.Cap().Duracion)<.05,TEXT("Regreso anidado a la misma frase de la operación"));
        OrdenAstra(TEXT("conexiones abdomen"));
    }
    if(F==980){
        Verifica(o.ClaseAbdomen&&o.Demostracion&&a.Cap().Id==TEXT("by_abdomen"),TEXT("Comando directo a la práctica del abdomen"));
        mandar(TEXT("op.volver"));
    }
    if(F==982)OrdenAstra(TEXT("conexiones"));
    if(F==985){
        Verifica(o.Demostracion&&!o.ClaseAbdomen&&!o.ClaseLatido&&a.Cap().Id==TEXT("by_laboratorio"),TEXT("Comando directo al laboratorio del injerto"));
        FAstraOperacion::Tecla(a,EKeys::Home,false);
    }
    if(F==988){
        Verifica(o.Enlace<0&&o.Portada(),TEXT("Inicio desde el laboratorio devuelve la portada"));
        a.Ir(TEXT("bypass lectura"));
    }
    if(F==990)mandar(TEXT("op.red"));
    if(F==992){mandar(TEXT("op.red.pausa"));mandar(TEXT("op.red.base"));}
    if(F==1058)mandar(TEXT("op.red.modo"));
    if((F>=995&&F<1055)||(F>=1063&&F<1083)){
        const bool vinculado=F>=1063;
        const int otros[]={3,8,9,14,11};
        const int paso=F-(vinculado?1063:995);
        const int dato=vinculado?otros[paso/4]:paso/4;
        if(paso%4==0){
            const double col=(o.An-o.PW-46.-91.)/3.,fila=(o.PH-337.)/5.;
            o.PunteroEnsayo=FVector2D(o.PW+23.+col*.5+(dato/5)*(col+45.5),o.PY-o.PH*.5+61.+(dato%5+.5)*fila-4.);
            if(F==1079)mandar(TEXT("op.red.senal"));
            const FString hit=TEXT("op.red.cifra.")+FString::FromInt(dato);
            Verifica(hay(*hit),TEXT("El dibujo admite fijar la cifra   /   ")+hit);
            mandar(*hit);
        }else if(paso%4==2){
            const FString etiqueta=(vinculado?FString(TEXT("Latido_")):FString(TEXT("Grafo_")))+FString::FromInt(dato);
            Verifica(o.CifraBajoCursor==dato&&o.Vivo.U.Acoplar==vinculado&&o.RedPausa&&o.FaltaRegistro==(F>=1079),TEXT("Puntero en celda y sensor según el caso · ")+etiqueta);
            const int planosFijos[]={0,1,4,2,3,0,0,4,2,3,0,5,4,2,3};
            Verifica(o.CifraFija==dato&&o.Enlace==planosFijos[dato]&&hay(TEXT("op.red.soltar")),TEXT("El dato se corresponde con la región visible · ")+etiqueta);
            Foto(etiqueta);
        }
    }
    if(F==1086){o.PunteroEnsayo=FVector2D(0.,0.);}
    if(F==1089){
        Verifica(o.CifraBajoCursor==-1&&o.CifraFija==11&&o.FaltaRegistro,TEXT("El dato fijado se conserva al alejar el puntero"));
        FAstraOperacion::Tecla(a,EKeys::Up,false);
        Verifica(o.CifraFija==10&&o.Enlace==0,TEXT("Flecha vertical mantiene la columna y ubica la anastomosis"));
        FAstraOperacion::Tecla(a,EKeys::Right,false);
        Verifica(o.CifraFija==10,TEXT("La flecha no sale de la última columna"));
        FAstraOperacion::Tecla(a,EKeys::Left,false);
        Verifica(o.CifraFija==5&&o.Enlace==0,TEXT("Flecha izquierda hasta la coronaria propia"));
        FAstraOperacion::Tecla(a,EKeys::Enter,false);
        Verifica(o.CifraFija<0&&o.Enlace==0,TEXT("Enter libera sin perder la cámara"));
        mandar(TEXT("op.red.cifra.9"));mandar(TEXT("op.red.modo"));
    }
    if(F==1093){
        Verifica(o.CifraFija==9&&o.Enlace==3&&!o.Vivo.U.Acoplar,TEXT("Se puede comparar el mismo dato entre los dos modelos"));
        const double anterior=o.Vivo.Pulmonar;
        mandar(TEXT("op.var.auricula"),1.);
        Verifica(o.CifraFija==9&&o.Vivo.Pulmonar>anterior+.1,TEXT("Al cambiar la presión se actualiza el resultado sin soltar la cifra"));
        mandar(TEXT("op.red.abdomen"));
    }
    if(F==1101){
        Verifica(o.ClaseAbdomen&&o.CifraFija<0,TEXT("El abdomen no hereda el resaltado de otra escena"));
        mandar(TEXT("op.volver"));
    }
    if(F==1108){
        Verifica(o.Enlace==3&&o.CifraFija==9&&FMath::Abs(o.Vivo.U.Auricula-18.)<.001,TEXT("Al volver se recupera el valor y el plano de procedencia"));
        FAstraOperacion::Tecla(a,EKeys::Escape,false);
        Verifica(o.CifraFija<0&&o.Enlace==3,TEXT("Esc libera el dato sin salir del laboratorio"));
        mandar(TEXT("op.red.cifra.14"));mandar(TEXT("op.red.cifra.14"));
        Verifica(o.CifraFija<0&&o.Enlace==3,TEXT("Repetir el clic libera el dato"));
        mandar(TEXT("op.red.cifra.11"));mandar(TEXT("op.red.soltar"));
        Verifica(o.CifraFija<0&&o.Enlace==5,TEXT("El botón permite soltar en la vista del sensor"));
        o.PunteroEnsayo=FVector2D(-1.,-1.);mandar(TEXT("op.inicio"));
    }
#include "AstraEnsayoPrediccion.inl"
    if(F==1384)OrdenAstra(TEXT("bypass practica 8"));
    if(F==1390){
        Verifica(o.Meseta.Caso==0&&o.ClaseAbdomen&&hay(TEXT("op.meseta.1")),TEXT("Abrir por número el caso de resistencia"));
        mandar(TEXT("op.inicio"));
    }
    if(F==1394)OrdenAstra(TEXT("bypass practica 9"));
    if(F==1399){
        Verifica(o.Meseta.Caso==1&&o.ClaseAbdomen&&hay(TEXT("op.meseta.0")),TEXT("Abrir por número el caso de carga elástica"));
        FAstraResultadoCardio cita{};
        cita.Comando=TEXT("bypass abdomen");cita.FraseOperacion=30;
        Verifica(FAstraOperacion::PracticaDe(cita)==0,TEXT("Una cita sobre vaciamiento digestivo queda fuera de los ensayos respiratorios"));
        cita.FraseOperacion=21;
        Verifica(FAstraOperacion::PracticaDe(cita)==9,TEXT("Se relaciona la comparación de mesetas con su ensayo"));
        cita.Comando=TEXT("bypass vinculo");cita.FraseOperacion=26;
        Verifica(FAstraOperacion::PracticaDe(cita)==5,TEXT("La comparación global tiene ejercicio propio"));
        mandar(TEXT("op.inicio"));
    }
#include "AstraEnsayoCaso.inl"
#include "AstraEnsayoEstudio.inl"
#include "AstraEnsayoFiguras.inl"
#include "AstraEnsayoEco.inl"
#include "AstraEnsayoGuiaEco.inl"
#include "AstraEnsayoEfectos.inl"
#include "AstraEnsayoQuirofano.inl"
#include "AstraEnsayoPiel.inl"
#include "AstraEnsayoBorde.inl"
#include "AstraEnsayoPared.inl"
    if(F==3800){
        Verifica(o.Enlace<0&&o.Portada()&&hay(TEXT("op.buscar")),TEXT("Inicio desde la pared deja disponible la búsqueda"));
        if(!FParse::Param(FCommandLine::Get(),TEXT("PuenteConGrafo"))){Fin();return;}
        mandar(TEXT("op.buscar"));o.Texto=TEXT("bypass registro");mandar(TEXT("op.propuesta"));
    }
    if(F>3800){
        static int tramoBusqueda=0;
        // En Windows la captura sin ventana puede dibujar miles de fotogramas antes
        // de que termine la primera consulta local. El reloj de la lección avanza a
        // 24 fps simulados. El lector y el límite de la prueba usan tiempo real.
        static int ultimoTramo=INDEX_NONE;
        static double desdeTramo=0.;
        static bool anotado=false;
        const double ahora=FPlatformTime::Seconds();
        if(tramoBusqueda!=ultimoTramo){
            ultimoTramo=tramoBusqueda;desdeTramo=ahora;anotado=false;
        }
        // Actualizar() del lector mantiene el límite de 120 s por consulta.
        // Los cinco segundos adicionales detectan un visor que no procesa su salida.
        if(ahora-desdeTramo>125.){
            Verifica(false,FString::Printf(TEXT("El lector no devolvió el control. Tramo %d"),tramoBusqueda));
            Fin();return;
        }
        if(o.Busca.Ocupada()){
            // Solo durante esta comprobación no interactiva, ceder la CPU al lector.
            FPlatformProcess::Sleep(.018f);
            return;
        }
        if(!anotado&&(tramoBusqueda==0||tramoBusqueda==1||tramoBusqueda==5||tramoBusqueda==8||tramoBusqueda==17||tramoBusqueda==21)){
            anotado=true;
            Informe(FString::Printf(TEXT("LECTOR  tramo=%d  ms=%.1f  estado=%s"),tramoBusqueda,o.Busca.Milisegundos,*o.Busca.Estado));
            Verifica(o.Busca.Milisegundos>=0.&&o.Busca.Milisegundos<=120000.&&o.Busca.Error.IsEmpty(),TEXT("Consulta resuelta dentro del límite del visor"));
        }
        if(tramoBusqueda==0){
            const bool primero=o.Busca.Resultados.Num()&&o.Busca.Resultados[0].Comando==TEXT("bypass registro");
            Verifica(primero,TEXT("Control de duplicados y contrato de búsqueda    /    ")+o.Estado);
            if(!primero){Fin();return;}
            tramoBusqueda=70;return;
        }
        if(tramoBusqueda==70){
            Verifica(hay(TEXT("op.practicar.0"))&&FAstraOperacion::PracticaDe(o.Busca.Resultados[0])==1,TEXT("El control de duplicados ofrece la práctica relacionada al sensor"));
            if(!hay(TEXT("op.practicar.0"))){Fin();return;}
            mandar(TEXT("op.practicar.0"));tramoBusqueda=71;return;
        }
        if(tramoBusqueda==71){
            Verifica(o.Prediccion.Caso==0&&o.Enlace==5,TEXT("La práctica llega a la sonda por la relación del índice"));
            mandar(TEXT("op.experimento"));mandar(TEXT("op.red.cerrar"));tramoBusqueda=72;return;
        }
        if(tramoBusqueda==72){
            Verifica(o.Portada(),TEXT("Desde la comparación se recupera el punto de partida de la búsqueda"));
            mandar(TEXT("op.buscar"));
            tramoBusqueda=1;
            o.Texto=TEXT("¿Qué significa que falten muestras en la curva de flujo del injerto?");
            mandar(TEXT("op.enviar"));return;
        }
        if(tramoBusqueda==1){
            const bool firme=o.Busca.Resultados.Num()&&o.Busca.Resultados[0].Comando==TEXT("bypass registro");
            Verifica(firme,TEXT("Recuperación semántica de la cita    /    ")+o.Estado);
            if(!firme){Fin();return;}
            tramoBusqueda=2;return;
        }
        if(tramoBusqueda==2){
            Verifica(hay(TEXT("op.hallado.0")),TEXT("Primer resultado navegable"));
            Foto(TEXT("10_Buscador"));tramoBusqueda=3;return;
        }
        if(tramoBusqueda==3){
            const auto hallado=o.Busca.Resultados[0];
            mandar(TEXT("op.hallado.0"));
            Verifica(FAstraOperacion::Activa(a)&&o.Es(TEXT("registro")),TEXT("Ir al registro desde el buscador"));
            if(hallado.FraseOperacion>=0)Verifica(a.Cap().Frases.IsValidIndex(hallado.FraseOperacion)&&a.Cap().Frases[hallado.FraseOperacion]==hallado.TextoRelato&&FMath::Abs(a.Tiempo-a.Cap().Inicio[hallado.FraseOperacion])<.1,TEXT("La frase de destino coincide con el texto y el reloj"));
            else Verifica(false,TEXT("No se recuperó el ordinal de frase"));
            tramoBusqueda=4;return;
        }
        if(tramoBusqueda==4){
            Verifica(o.Es(TEXT("registro")),TEXT("La búsqueda acerca la vista al paso de registro"));
            mandar(TEXT("op.buscar"));o.Texto=TEXT("Conexiones");mandar(TEXT("op.enviar"));tramoBusqueda=5;return;
        }
        if(tramoBusqueda==5){
            const bool listo=o.Busca.Resultados.Num()&&o.Busca.Resultados[0].Comando==TEXT("bypass laboratorio");
            Verifica(listo,TEXT("Índice del ejemplo en la misma base vectorial"));
            if(!listo){Fin();return;}
            mandar(TEXT("op.hallado.0"));
            Verifica(o.Demostracion&&FAstraOperacion::Activa(a),TEXT("Desde el buscador abre el laboratorio"));
            tramoBusqueda=6;return;
        }
        if(tramoBusqueda==6){
            mandar(TEXT("op.volver"));
            Verifica(o.Es(TEXT("registro"))&&o.Enlace<0,TEXT("El resultado de laboratorio conserva la procedencia"));
        }
        if(tramoBusqueda==7){
            mandar(TEXT("op.buscar"));
            o.Texto=o.Figuras[25].Leyenda;
            mandar(TEXT("op.enviar"));tramoBusqueda=8;return;
        }
        if(tramoBusqueda==8){
            const bool tiene=o.Busca.Resultados.Num()&&o.FiguraDe(o.Busca.Resultados[0])==25;
            Verifica(tiene,TEXT("El lector recupera la leyenda de origen y su voz independiente   /   ")+o.Estado);
            if(!tiene){Fin();return;}
            tramoBusqueda=9;return;
        }
        if(tramoBusqueda==9){
            Verifica(hay(TEXT("op.fig.leer.0")),TEXT("La tarjeta enlaza a la figura"));
            Foto(TEXT("Ficha_Hallada"));tramoBusqueda=10;return;
        }
        if(tramoBusqueda==10){
            mandar(TEXT("op.fig.leer.0"));
            Verifica(o.Panel==TEXT("figuras")&&o.Figura==25,TEXT("Aterrizaje en la lectura correcta por F4"));
            FAstraOperacion::Tecla(a,EKeys::Escape,false);
            Verifica(o.Panel==TEXT("buscar")&&o.Texto==o.Figuras[25].Leyenda&&!o.Busca.Resultados.IsEmpty(),TEXT("Sigue la consulta anterior"));
            mandar(TEXT("op.fig.leer.0"));mandar(TEXT("op.fig.estudiar"));tramoBusqueda=11;return;
        }
        if(tramoBusqueda==11){
            Verifica(o.Es(TEXT("espasmo"))&&o.Lector.Activa()&&o.Lector.Paso==1&&o.Frase==3,TEXT("De la coincidencia a la angiografía y a su modelo"));
            Foto(TEXT("Ficha_Estudio"));
        }
        if(tramoBusqueda==12){
            FAstraOperacion::Abrir(a,TEXT("bypass piel 18"));
            mandar(TEXT("op.buscar"));o.Texto=TEXT("¿Por qué vuelve a llenarse?");
            mandar(TEXT("op.enviar"));tramoBusqueda=13;return;
        }
        if(tramoBusqueda==13){
            const bool valido=o.Busca.Resultados.Num()&&o.Busca.Resultados[0].Comando==TEXT("bypass piel")&&
               o.Busca.Resultados[0].FraseOperacion==18&&o.Busca.Error.IsEmpty();
            Informe(FString::Printf(TEXT("LECTOR  tramo=%d  ms=%.1f  estado=%s"),tramoBusqueda,o.Busca.Milisegundos,*o.Busca.Estado));
            Verifica(valido,TEXT("La pregunta elíptica recupera la herida tras retirar el aspirador    /    ")+o.Estado);
            if(!valido){Fin();return;}
            tramoBusqueda=14;return;
        }
        if(tramoBusqueda==14){
            Verifica(hay(TEXT("op.hallado.0"))&&hay(TEXT("op.d.anotar")),TEXT("Abrir la respuesta o anotar el hueco en la misma vista"));
            mandar(TEXT("op.hallado.0"));tramoBusqueda=15;return;
        }
        if(tramoBusqueda==15){
            Verifica(o.ClasePiel&&o.Frase==18&&o.Panel.IsEmpty()&&hay(TEXT("op.p.probar")),TEXT("Desde la pregunta se llega al ensayo visible en Piel 19"));
            mandar(TEXT("op.buscar"));o.Texto=TEXT("bypass borde 8");mandar(TEXT("op.enviar"));
            tramoBusqueda=16;return;
        }
        if(tramoBusqueda==16){
            const bool fotoActiva=o.ClaseBorde&&o.Frase==7&&o.Panel.IsEmpty();
            Verifica(fotoActiva,TEXT("El comando de la micrografía se abre en F4 sin otra ventana"));
            if(!fotoActiva){Fin();return;}
            mandar(TEXT("op.buscar"));o.Texto=TEXT("¿Esa muestra es del paciente que estamos viendo?");
            mandar(TEXT("op.enviar"));tramoBusqueda=17;return;
        }
        if(tramoBusqueda==17){
            const bool local=o.Busca.Resultados.Num()&&o.Busca.Resultados[0].Comando==TEXT("bypass borde")&&
                o.Busca.Resultados[0].FraseOperacion==7&&o.Busca.Resultados[0].Texto.Contains(TEXT("otra muestra"))&&
                !o.Busca.Resultados[0].Exacto&&o.Busca.Error.IsEmpty();
            Verifica(local,TEXT("La duda sobre la procedencia identifica la muestra independiente en pantalla    /    ")+o.Estado);
            if(!local){Fin();return;}
            tramoBusqueda=18;return;
        }
        if(tramoBusqueda==18){
            Verifica(hay(TEXT("op.hallado.0")),TEXT("La observación sobre la muestra ofrece una ruta comprobable"));
            mandar(TEXT("op.hallado.0"));tramoBusqueda=19;return;
        }
        if(tramoBusqueda==19){
            Verifica(o.ClaseBorde&&o.Frase==7&&o.Panel.IsEmpty(),TEXT("La orientación devuelve la foto y el modelo de esa misma región"));
            mandar(TEXT("op.buscar"));o.Texto=TEXT("bypass pared 6");mandar(TEXT("op.enviar"));
            tramoBusqueda=20;return;
        }
        if(tramoBusqueda==20){
            const bool lista=o.ClasePared&&o.Frase==5&&o.Panel.IsEmpty()&&o.FotoPared()==2;
            Verifica(lista,TEXT("Pared 43. F4 lleva al apoyo de la arteria y a la figura 2"));
            if(!lista){Fin();return;}
            mandar(TEXT("op.buscar"));o.Texto=TEXT("¿Se deduce la velocidad de la sangre mirando una disección?");
            mandar(TEXT("op.enviar"));tramoBusqueda=21;return;
        }
        if(tramoBusqueda==21){
            const bool acierto=o.Busca.Resultados.Num()&&o.Busca.Resultados[0].Comando==TEXT("bypass pared")&&
                o.Busca.Resultados[0].FraseOperacion==6&&!o.Busca.Resultados[0].Exacto&&o.Busca.Error.IsEmpty();
            Verifica(acierto,TEXT("Pared 43. La consulta libre encuentra la diferencia entre forma y flujo    /    ")+o.Estado);
            if(!acierto){Fin();return;}
            tramoBusqueda=22;return;
        }
        if(tramoBusqueda==22){
            mandar(TEXT("op.hallado.0"));tramoBusqueda=23;return;
        }
        if(tramoBusqueda==23){
            Verifica(o.ClasePared&&o.Frase==6&&o.Panel.IsEmpty()&&o.FotoPared()==5,TEXT("Pared 43. El resultado enfoca la conexión y la figura 5"));
            Fin();return;
        }
        tramoBusqueda++;
    }
    return;
}

    if(PruebaVaso){
        auto EsDestinoVaso=[&](const TCHAR* Id){
            auto Est=Atlas?FAstraEstudioCorazon::De(*Atlas):nullptr;
            return Est&&Est->Nodos.IsValidIndex(Est->Actual)&&Est->N().Id==Id;
        };
        auto OrdenDetalleVaso=[&](const TCHAR* codigo,double valor=.5){
            auto cursoVaso=Atlas?FAstraEstudioCorazon::De(*Atlas):nullptr;
            return cursoVaso&&Atlas->Vista&&cursoVaso->Orden(*Atlas,*Atlas->Vista,codigo,valor);
        };
        auto Proyeccion=[&](){
            auto* PC=GetWorld()->GetFirstPlayerController();
            FVector2D XY(0.,0.);int W=0,H=0;
            if(PC)PC->GetViewportSize(W,H);
            const bool ListoVaso=Coag&&PC&&W>0&&H>0&&PC->ProjectWorldLocationToScreen(Coag->GetActorLocation(),XY,true);
            if(ListoVaso) Informe(FString::Printf(TEXT("Ancla   f=%d   x=%.1f   y=%.1f   w=%d   h=%d   t=%.3f   estado=%.3f"),F,XY.X,XY.Y,W,H,TiempoAstra,Ci.grado));
            Verifica(ListoVaso&&FMath::Abs(XY.X/W-.5)<.12&&FMath::Abs(XY.Y/H-.5)<.12,TEXT("Ancla del vaso en el centro del encuadre"));
        };
        if(F==40){Foto(TEXT("01_Referencia"));}
        if(F==53)OrdenAstra(TEXT("infarto ya"));
        if(F==120){
            Verifica(EnInfartoAstra()&&Modo==1&&Coag&&TiempoAstra>0.,TEXT("Entrada desde el cuerpo"));
            MoverVasoAstra(0.f);
        }
        if(F==122){
            Verifica(Ci.grado==0&&Coag&&Coag->IsHidden(),TEXT("Fase inicial sin marcador volumétrico"));
            Proyeccion();Foto(TEXT("02_Abierta"));
        }
        if(F==124){OrdenAstra(TEXT("corte"));}
        if(F==147){
            Verifica(EsDestinoVaso(TEXT("arteria")),TEXT("El corte inicial muestra el vaso abierto"));
            Verifica(PausaVasoAstra&&TiempoAstra==1.5&&Coag&&Coag->IsHidden(),TEXT("El reloj original se detiene al abrir el corte"));
            Foto(TEXT("03_CorteAbierto"));
        }
        if(F==148)OrdenDetalleVaso(TEXT("ver.cor.veroct"));
        if(F==150){
            Verifica(EsDestinoVaso(TEXT("oct_normal")),TEXT("Del paso abierto a la lectura óptica del mismo tramo"));
            OrdenDetalleVaso(TEXT("ver.cor.volver"));
        }
        if(F==152||F==155){
            OrdenDetalleVaso(TEXT("ver.cor.aj.trauma"),F==152?.31:.58);
            OrdenDetalleVaso(TEXT("ver.cor.veroct"));
        }
        if(F==153||F==156){
            auto ladoOCT=Atlas?FAstraEstudioCorazon::De(*Atlas):nullptr;
            Verifica(EsDestinoVaso(F==153?TEXT("oct_placa"):TEXT("oct_rotura"))&&ladoOCT&&
                FMath::Abs(ladoOCT->Trauma-(F==153?.31:.58))<1.e-5,TEXT("El estado del control elige la OCT y conserva el valor de la lesión"));
            OrdenDetalleVaso(TEXT("ver.cor.volver"));
        }
        if(F==158&&Atlas)Atlas->Salir=true;
        if(F==162){
            Verifica(!Atlas&&Modo==1&&PausaVasoAstra&&TiempoAstra==1.5,TEXT("Retorno a la coronaria"));
            MoverVasoAstra(.5f);
            Verifica(PausaVasoAstra&&TiempoAstra==6.,TEXT("La barra apunta al centro del intervalo"));
            OrdenAstra(TEXT("pausa"));
        }
        if(F==174){
            Proyeccion();Foto(TEXT("04_Coagulo"));
            Verifica(Ci.grado>.39&&Ci.grado<.86&&Coag&&!Coag->IsHidden(),TEXT("Marcador activo durante la obstrucción"));
        }
        if(F==177){MoverVasoAstra(.5f);OrdenAstra(TEXT("corte"));}
        if(F==199){
            Verifica(EsDestinoVaso(TEXT("trombo")),TEXT("El corte durante la obstrucción abre la vista del trombo"));
            Verifica(PausaVasoAstra&&TiempoAstra==6.&&Coag&&Coag->IsHidden(),TEXT("El modelo de referencia queda en pausa bajo el libro"));
            Foto(TEXT("05_CorteTrombo"));
        }
        if(F==207)OrdenDetalleVaso(TEXT("ver.cor.veroct"));
        if((F==211||F==216||F==221||F==225)&&Atlas&&Atlas->Vista){
            auto OjoOCT=FAstraEstudioCorazon::De(*Atlas);
            const int num=F==211?1:F==216?2:3;
            if(OjoOCT)OjoOCT->Orden(*Atlas,*Atlas->Vista,FString(TEXT("ver.cor.lecturaoct."))+FString::FromInt(num),0.);
        }
        if(F==214||F==219||F==224){
            auto OjoOCT=Atlas?FAstraEstudioCorazon::De(*Atlas):nullptr;
            const int num=F==214?1:F==219?2:3;
            Verifica(OjoOCT&&OjoOCT->ImagenReal&&OjoOCT->VentanaOCT==num,
                FString::Printf(TEXT("Lectura óptica del caso, detalle %d"),num));
            Foto(num==1?TEXT("06a_Sonda"):num==2?TEXT("06b_Borde"):TEXT("06c_Cavidad"));
        }
        if(F==226){
            auto OjoOCT=Atlas?FAstraEstudioCorazon::De(*Atlas):nullptr;
            Verifica(OjoOCT&&OjoOCT->VentanaOCT==0,TEXT("Segunda pulsación recupera la imagen completa"));
            Verifica(EsDestinoVaso(TEXT("oct_real"))&&PausaVasoAstra&&TiempoAstra==6.,TEXT("La observación instrumental conserva el instante de retorno"));
            Foto(TEXT("06_Imagen"));
        }
        if(F==231&&Atlas)Atlas->Ir(TEXT("infarto ya"));
        if(F==244){
            Verifica(EsDestinoVaso(TEXT("trombo")),TEXT("El acceso dentro del atlas lleva a la misma explicación"));
            if(Atlas)Atlas->Salir=true;
        }
        if(F==246){
            Verifica(!Atlas&&Modo==1&&PausaVasoAstra&&TiempoAstra==6.,TEXT("Se retoma el mismo instante del escenario"));
            Verifica(FMath::Abs(Ci.grado-.5)<.001&&Coag&&!Coag->IsHidden(),TEXT("El marcador recupera su tamaño tras cerrar"));
            OrdenAstra(TEXT("pausa"));
        }
        if(F==262){Verifica(!PausaVasoAstra&&TiempoAstra>6.,TEXT("Sigue el avance al pulsar Seguir"));Proyeccion();Foto(TEXT("07_DeVuelta"));}
        if(F==267)MoverVasoAstra(1.f);
        if(F==276){
            Proyeccion();
            Verifica(Ci.grado>.999,TEXT("El recorrido finaliza con la obstrucción"));
            Foto(TEXT("08_Obstruida"));
        }
        if(F==280)OrdenAstra(TEXT("pausa"));
        if(F==283)Verifica(!PausaVasoAstra&&TiempoAstra>=1.&&TiempoAstra<2.5&&Ci.grado<.05,TEXT("Repetir abre el vaso desde la misma cámara"));
        if(F==287)OrdenAstra(TEXT("volver"));
        if(F==327){
            Verifica(!Atlas&&!EnInfartoAstra()&&!PausaVasoAstra&&Coag&&Coag->IsHidden(),TEXT("El cuerpo queda sin rótulo ni marcador"));
            Foto(TEXT("09_Regreso"));
        }
        // La misma clase cuenta con tabla, modelo, explicación y referencias.
        // Ensayar la interacción real y conservar la vista al cerrar una fuente.
        for(int indice=0;indice<2;++indice){
            const int fotograma=F-(341+indice*64);
            if(fotograma<0||fotograma>=64)continue;
            const bool asa=indice==0;
            const FString estudio=asa?TEXT("clinica_7"):TEXT("clinica_11");
            const FString nombre=asa?TEXT("Aspirina"):TEXT("Hematocrito");
            if(fotograma==0){AbreAtlas(TEXT("corazon ")+estudio);continue;}
            if(fotograma<5)continue;
            auto vista=Atlas?FAstraEstudioCorazon::De(*Atlas):nullptr;
            if(!vista||!EsDestinoVaso(*estudio)){
                Verifica(false,TEXT("Abrir la lectura de ")+nombre);
                Fin();return;
            }
            auto activa=[&](const FString& accion){return Atlas->Areas.ContainsByPredicate([&](const auto& zona){return zona.Codigo==accion;});};
            auto pulsar=[&](const FString& accion){
                Verifica(activa(accion),nombre+TEXT("   /   Botón ")+accion);
                Atlas->Tocar(accion,.5);
            };
            if(fotograma==5){
                Verifica(!vista->Caso.Par3D(),nombre+TEXT(" abre la tabla en lectura libre"));
                Foto(nombre+TEXT("_Tabla"));
                continue;
            }
            if(fotograma>=8&&fotograma<38){
                const int n=(fotograma-8)/6;
                if(fotograma%6==2)pulsar(TEXT("ver.cli.modelo.")+FString::FromInt(n));
                if(fotograma%6==5){
                    const double f=vista->Caso.Instante();
                    Verifica(vista->Caso.Par3D()&&f>=0.&&activa(TEXT("ver.cli.tabla"))&&
                        (asa?(f<2.?0:f<3.?1:f<4.?2:f<6.?3:4):(f<4.?0:f<6.?1:f<7.?2:f<9.?3:4))==n,
                        nombre+TEXT("   /   Vista n.º ")+FString::FromInt(n+1));
                    Foto(nombre+TEXT("_")+FString::FromInt(n));
                }
            }
            if(fotograma==39)pulsar(TEXT("ver.cli.tabla"));
            if(fotograma==43){
                Verifica(!vista->Caso.Par3D(),nombre+TEXT("   /   Vuelta a la tabla"));
                pulsar(TEXT("ver.cli.fuentes"));
            }
            if(fotograma==48)pulsar(TEXT("ver.cli.fuentes"));
            if(fotograma==55)Verifica(activa(TEXT("ver.cli.modelo.0")),nombre+TEXT("   /   Regreso de las fuentes"));
        }
        if(F==469&&Atlas)Atlas->Salir=true;
        if(F==474)Fin();
        return;
    }
#if !UE_BUILD_SHIPPING
    if(PruebaRedCardio){
        if(F==25)PulmonesAstra();
        if(F<30)return;
        if(!Atlas){Verifica(false,TEXT("No se pudo abrir el visor"));Fin();return;}
        if(AstraRetornoCardio::Verificar(*Atlas,F-30,Verifica,Foto))Fin();
        return;
    }
#endif
    if(PruebaLectura){
        if(F==25)PulmonesAstra();
        if(F<30)return;
        if(!Atlas){Verifica(false,TEXT("No se pudo abrir el visor"));Fin();return;}
        if(AstraPruebaMemoria::Verificar(*Atlas,F-30,Verifica,Foto))Fin();
        return;
    }
    if(TCPrueba){
        if(F==25)PulmonesAstra();
        if(F<30)return;
        if(!Atlas){Verifica(false,TEXT("No se pudo iniciar el visor"));Fin();return;}
        if(FAstraTriplano::Verificar(*Atlas,F,Verifica,Foto,FParse::Param(FCommandLine::Get(),TEXT("AstraVerTodas"))))Fin();
        return;
    }
    if(SerieMapa){
        // Comprobamos clicks con los códigos que realmente emitió Slate, la pausa de
        // cada reloj, el regreso y la lectura simultánea. La mesa parte de la demo local.
        if(F==25)PulmonesAstra();
        if(F<30)return;
        if(!Atlas){Verifica(false,TEXT("Visor abierto al revisar ubicación"));Fin();return;}
        FAstraAtlas& Q=*Atlas;
        auto Dentro=[&](const FString& Clave){return Q.Areas.ContainsByPredicate([&](const FAstraPick& Hit){return Hit.Codigo==Clave;});};
        auto Abierta=[&](bool Analisis=false){return Q.Vista&&Q.Vista->Comparando==Analisis;};
        if(F==30){
            Q.Ver(Q.Indice.FindRef(TEXT("m_paso")),43.5);
            if(!Q.Pausa)Q.CambiarPausa();
            Verifica(Q.Cap().Id==TEXT("m_paso"),TEXT("Clase inicial del mapa"));
        }
        if(F==51){
            Verifica(Dentro(TEXT("ver.ubicacion")),TEXT("Acceso a Dónde estoy en la columna"));
            Q.Tocar(TEXT("ver.ubicacion"));
            Verifica(Abierta(),TEXT("Mapa desde el control visible"));
            if(!Abierta()){Fin();return;}
        }
        if(F==66){
            bool Geom=Abierta()&&Q.Vista->Preparado&&Q.Vista->IdPieza==115&&Q.Vista->Solidos.Contains(115)&&
                Q.Vista->Objetivo.X>30.&&Q.Vista->Objetivo.X<AstraPerspectiva::Margen(Q.Ancho)-30.;
            Verifica(Geom,TEXT("Sóleo izquierdo y proyección de la región"));
            Verifica(Abierta()&&Q.Vista->Fotos[0].Textura.IsValid()&&Q.Vista->Fotos[1].Textura.IsValid(),TEXT("Dos referencias de la clase muscular"));
            Verifica(Dentro(TEXT("ver.girar"))&&Dentro(TEXT("ver.frase"))&&Dentro(TEXT("ver.nivel")),TEXT("Controles del mapa en pantalla"));
            Verifica(Q.Tiempo==43.5&&Q.Pausa,TEXT("El reloj se conserva al ubicar"));
            Foto(TEXT("ancla_01_cuerpo"));
        }
        if(F==67&&Abierta()){
            Q.Tocar(TEXT("paseo.aprender"));
            Verifica(Q.Vista->Relato.IsValid(),TEXT("Comienza viaje guiado a la pantorrilla"));
            Q.Tocar(TEXT("paseo.mas"));Q.Tocar(TEXT("paseo.aprender"));
            Q.Tocar(TEXT("paseo.libre"));
        }
        if(F==68&&Abierta()){
            Q.Tocar(TEXT("ver.mas"));
            Verifica(Q.Vista->Pagina>0,TEXT("Segunda imagen de la misma clase"));
            Q.Tocar(TEXT("ver.nivel"),.42);
            AstraPerspectiva::Movimiento(Q,TEXT("ver.girar"),FVector2D(55,26));
        }
        if(F==102&&Abierta()){
            Verifica(FMath::IsNearlyEqual(Q.Vista->Pos,.42,.03)&&Q.Vista->Giro>0.,TEXT("Cambio de escala y rotación"));
            Foto(TEXT("ancla_02_pierna"));Q.Tocar(TEXT("ver.ultimo"));
        }
        if(F==139&&Abierta()){
            Verifica(Q.Vista->Pos>.95&&Q.Vista->Periodo==0,TEXT("Aislamiento al final del recorrido"));
            Foto(TEXT("ancla_03_soleo"));
        }
        if(F==143){
            Q.Tecla(EKeys::Escape);
            Verifica(!Q.Vista&&Q.Pausa&&Q.Tiempo==43.5&&Q.Cap().Id==TEXT("m_paso"),TEXT("Regreso al instante de una pausa"));
            Q.Tecla(EKeys::M);Q.Tocar(TEXT("ver.ancla"));
        }
        if(F==150){
            Verifica(!Q.Vista&&Q.Volver&&Q.Tiempo<7.&&Q.Cap().Id==TEXT("m_paso"),TEXT("Referencia en el mismo capítulo"));
            Q.Tocar(TEXT("ver.retorno"));
        }
        if(F==155){
            Verifica(!Q.Vista&&!Q.Volver&&Q.Pausa&&Q.Tiempo==43.5,TEXT("Regreso al punto exacto tras salto a la misma clase"));
            Q.Ver(Q.Indice.FindRef(TEXT("p_micro")),125.);
            Q.Tecla(EKeys::M);Q.Tocar(TEXT("ver.ancla"));
        }
        if(F==160){
            Verifica(Q.Cap().Id==TEXT("p_ramas")&&Q.Volver,TEXT("De la micrografía al árbol bronquial"));
            Q.Tocar(TEXT("ver.retorno"));
        }
        if(F==166){
            Verifica(Q.Cap().Id==TEXT("p_micro")&&!Q.Pausa&&Q.Tiempo>=125.&&Q.Tiempo<127.,TEXT("Reanudación de la voz en la micrografía"));
            Q.Tocar(TEXT("ver.ubicacion"));Q.Tocar(TEXT("ver.nivel"),.62);
        }
        if(F==204){Foto(TEXT("ancla_04_micro"));}
        if(F==209){Q.Tecla(EKeys::M);Q.Tocar(TEXT("grafo"));}
        if(F==214){
            Verifica(Dentro(TEXT("ver.comparar")),TEXT("Acceso a Comparar desde Conexiones"));
            Q.Tocar(TEXT("ver.comparar"));Verifica(Abierta(true),TEXT("Se presenta la comparación"));
        }
        if(F==217){Q.Tocar(TEXT("atras"));Verifica(!Q.Vista&&Q.Panel==TEXT("grafo"),TEXT("Regreso al grafo"));Q.Tocar(TEXT("atras"));Q.Ir(TEXT("comparar"));}
        if(F>=220&&F<364){
            const int32 i=(F-220)/16,p=(F-220)%16;
            const auto& C=AstraContraste::Caso(i);
            const FString Dest=C.Capitulo;
            if(p==0)Q.Tocar(TEXT("ver.caso.")+FString::FromInt(i));
            if(p==3){
                Verifica(Abierta(true)&&Q.Vista->Orden==i&&Q.Vista->Tiempo==60.&&Q.Vista->Medida==0&&
                    Dentro(TEXT("ver.ir.")+Dest)&&Dentro(TEXT("ver.ir.fx_")+Dest)&&Dentro(TEXT("ver.ir.taller_estudio_")+Dest),
                    TEXT("Destinos clínicos en ")+Dest);
                if(Abierta(true)){
                    const auto& Valores=Q.Vista->Serie.Puntos.back().Grupo;
                    Verifica(FMath::Abs(Valores[0].Valor[0]-Valores[1].Valor[0])>.0001&&
                        (Valores[0].Valor[0]-Valores[2].Valor[0])*(Valores[1].Valor[0]-Valores[2].Valor[0])<=0.,
                        TEXT("Tres ensayos distintos en ")+Dest);
                }
                Foto(FString::Printf(TEXT("comparar_%02d"),i));
            }
            if(p==4&&Abierta(true)){
                Q.Tocar(TEXT("paseo.aprender"));
                for(int j=0;j<6;j++)Q.Tocar(TEXT("paseo.mas"));
                Verifica(Q.Vista->Relato&&Q.Vista->Medida==2&&Q.Vista->Tiempo==60.,TEXT("Voz y cursor de las siete frases en ")+Dest);
            }
            if(p==5){Q.Tocar(TEXT("ver.salida.2"));Q.Tocar(TEXT("ver.parcial"),1.);Q.Tocar(TEXT("ver.tiempo"),.6);}
            if(p==9){
                Verifica(Abierta(true)&&Q.Vista->Medida==2&&Q.Vista->Tiempo==36.&&Q.Vista->Parcial==C.Basal,TEXT("Selector de eje, reloj y valor de C en ")+Dest);
                if(i==2||i==6)Foto(FString::Printf(TEXT("regla_%02d"),i));
            }
            if(p==11){Q.Tocar(TEXT("ver.restaurar"));Q.Tecla(EKeys::SpaceBar);}
            if(p==15)Verifica(Abierta(true)&&Q.Vista->Medida==0&&Q.Vista->Tiempo>0.&&Q.Vista->Tiempo<1.&&Q.Vista->Avanza,TEXT("Reproducción del ensayo ")+Dest);
        }
        if(F==366){Q.Tocar(TEXT("ver.ir.taller_estudio_p_bronquio"));}
        if(F==389){
            Verifica(Q.Taller&&Q.Panel==TEXT("aula.publicacion")&&Dentro(TEXT("ver.ubicacion")),TEXT("Del modelo al taller con control M"));
            Q.Tocar(TEXT("ver.ubicacion"));
        }
        if(F==404){
            Verifica(Abierta()&&Q.Vista->Id==TEXT("taller_estudio_p_bronquio"),TEXT("Ubicación conserva el taller"));
            Foto(TEXT("ancla_05_estudio"));
        }
        if(F==406){Q.Tecla(EKeys::Escape);}
        if(F==409){
            Verifica(Q.Taller&&Q.Panel==TEXT("aula.publicacion")&&AstraTaller::EnMarcha(Q),TEXT("Cerrar el mapa reanuda el taller"));
            Q.Tocar(TEXT("ver.ubicacion"));Q.Tocar(TEXT("ver.ir.taller_molecula_c_embolia"));
        }
        if(F==429){
            Verifica(Q.Taller&&Q.Panel==TEXT("lupa_molecula")&&Q.Cap().Id==TEXT("c_embolia"),TEXT("Correspondencia de sitio proteico"));
            Q.Tecla(EKeys::M);Q.Tocar(TEXT("ver.ultimo"));
        }
        if(F==482)Foto(TEXT("ancla_06_apixaban"));
        if(F==486){
            Q.Tocar(TEXT("ver.ficha"));
            Verifica(!Q.Vista&&Q.Panel==TEXT("piezas")&&Q.FiltroPieza==TEXT("2140"),TEXT("Abrir la pieza de referencia desde la molécula"));
            Q.Tocar(TEXT("atras"));Q.Ver(Q.Indice.FindRef(TEXT("p_aire")));
            Q.Consulta=TEXT("¿Dónde estoy?");Q.Tocar(TEXT("buscar"));
        }
        if(F==494){
            Verifica(Abierta()&&Q.Panel.IsEmpty()&&Q.Consulta.IsEmpty(),TEXT("Pregunta escrita en Buscar"));
            Q.Tecla(EKeys::Escape);
        }

        const TCHAR* Region[]={
            TEXT("p_aire"),TEXT("p_bronquio"),TEXT("p_incision"),TEXT("c_calcio"),TEXT("p_rana"),TEXT("c_embolia"),
            TEXT("c_retorno"),TEXT("m_paso"),TEXT("k_pliegue"),TEXT("r_barrera"),TEXT("rm_volumen"),TEXT("n_ojo_oct"),
            TEXT("n_hueso_remodelado"),TEXT("n_piel_quemadura"),TEXT("v_linfa_edema"),TEXT("v_linfa_bazo"),TEXT("m_hepatico"),
            TEXT("v_digestivo_acido"),TEXT("v_digestivo_celiaquia"),TEXT("v_digestivo_pancreas"),TEXT("v_endocrino_tiroides"),
            TEXT("v_reproductor_testiculo"),TEXT("v_reproductor_ovario")
        };
        const int32 Desde=498,Duracion=13,Tope=Desde+Duracion*UE_ARRAY_COUNT(Region);
        if(F>=Desde&&F<Tope){
            const int32 i=(F-Desde)/Duracion,p=(F-Desde)%Duracion;
            const FString T=Region[i];
            if(!p){Q.Ver(Q.Indice.FindRef(T));Q.Tecla(EKeys::M);if(Abierta())Q.Vista->Pos=Q.Vista->Destino=.50;}
            if(p==5){
                bool Encuadra=Abierta()&&Q.Vista->Objetivo.X>6.&&Q.Vista->Objetivo.Y>=94.&&
                    Q.Vista->Objetivo.X<AstraPerspectiva::Margen(Q.Ancho)&&Q.Vista->Objetivo.Y<Q.Alto-239.;
                Verifica(Encuadra&&Q.Vista->Id==T&&Q.Vista->Solidos.Num()>0,TEXT("Ubicación de ")+T);
                Foto(FString::Printf(TEXT("region_%02d_a"),i));
            }
            if(p==7&&Abierta()){Q.Vista->Pos=Q.Vista->Destino=1.;}
            if(p==11){Foto(FString::Printf(TEXT("region_%02d_b"),i));}
            if(p==12&&Abierta()){
                Q.Tocar(TEXT("paseo.aprender"));
                for(int j=0;j<4;++j)Q.Tocar(TEXT("paseo.mas"));
                Verifica(Q.Vista->Relato&&Q.Vista->Pos>.99,TEXT("Quinta frase anclada en ")+T);
            }
        }
        if(F==Tope){
            Q.Tecla(EKeys::Escape);
            if(!Q.Orientacion){Verifica(false,TEXT("Índice disponible"));Fin();return;}
            const auto& Items=Q.Orientacion->GetObjectField(TEXT("clases"));
            Verifica(Items->Values.Num()==261,TEXT("203 clases y 58 guías en un mismo índice"));
            if(!FParse::Param(FCommandLine::Get(),TEXT("AstraVerTodas"))){Fin();return;}
        }
        if(F>Tope){
            TArray<FString> Codigos;for(const auto& Item:Q.Orientacion->GetObjectField(TEXT("clases"))->Values)Codigos.Add(FString(Item.Key));
            Codigos.Sort();
            const int32 N=(F-Tope-1)/5,p=(F-Tope-1)%5;
            if(!Codigos.IsValidIndex(N)){Fin();return;}
            const FString Nombre=Codigos[N];
            if(p==0){
                bool Ok=AstraPerspectiva::Ir(Q,Nombre,-1,0.,true);
                Verifica(Ok,TEXT("Selección de ")+Nombre);
            }
            if(p==1){
                Q.Tocar(TEXT("ver.ubicacion"));
                bool Bien=Abierta()&&Q.Vista->Id==Nombre&&Q.Vista->Fotos[0].Textura.IsValid()&&Q.Vista->Fotos[1].Textura.IsValid();
                if(Bien){
                    const auto& Opciones=Q.Vista->Ficha->GetArrayField(TEXT("opciones"));
                    Bien=Opciones.Num()==3;
                    for(const auto& V:Opciones)Bien&=Q.Vista->Clases->HasField(AstraDatos::Cadena(V->AsObject(),TEXT("id")));
                    const int32 Niveles=Q.Vista->Ficha->GetArrayField(TEXT("escenas")).Num();
                    for(int32 i=1;i<Niveles&&Bien;i++){Q.Vista->Detalle(i);Bien&=Q.Vista->Fotos[1].Textura.IsValid();}
                }
                Verifica(Bien,TEXT("Imágenes y destinos de ")+Nombre);
            }
            if(p==3){
                Q.Tocar(TEXT("ver.frase"));int32 Ind=-1;
                const auto Id=AstraTaller::Posicion(Q,Ind);
                Verifica(Id==Nombre&&!Q.Vista&&(Q.Taller?Ind>=0:Q.Tiempo>0.),TEXT("Salto de la guía o la clase ")+Nombre);
            }
        }
        return;
    }
    if(SeriePanel){
        if(F<24)return;
        // El ratón es local al HUD en esta sesión de verificación sin pantalla.
        // Es el mismo código de clic y doble clic que utiliza el visor abierto.
        struct FPasoHUD{int X,Y,Sistema;const TCHAR* Nombre;const TCHAR* Capitulo;};
        static const FPasoHUD Secuencia[]={
            {82,78,-1,TEXT("inicio"),nullptr},
            {85,177,0,TEXT("oseo"),nullptr},{85,217,1,TEXT("muscular"),nullptr},
            {85,257,2,TEXT("circulatorio"),nullptr},
            {85,711,2,TEXT("entradas"),nullptr},{208,711,2,TEXT("salidas"),nullptr},
            {200,664,2,TEXT("detalle"),nullptr},
            {91,758,-2,TEXT("funcion"),TEXT("c_venas")},
            {85,297,-2,TEXT("respiratorio"),TEXT("p_aire")},
            {85,337,4,TEXT("digestivo"),nullptr},{85,377,5,TEXT("nervioso"),nullptr},
            {85,417,6,TEXT("sentidos"),nullptr},{85,457,7,TEXT("urinario"),nullptr},
            {85,497,8,TEXT("reproductor"),nullptr},{85,537,9,TEXT("endocrino"),nullptr},
            {85,577,10,TEXT("linfatico"),nullptr},{85,617,-2,TEXT("piel"),TEXT("n_piel_barrera")},
            {85,457,7,TEXT("doble"),nullptr},
            {202,78,-3,TEXT("laboratorio"),nullptr},
            {83,190,-4,TEXT("presion"),nullptr},
            {69,78,-1,TEXT("general"),nullptr},
            {71,730,-2,TEXT("integrado"),TEXT("c_conjunto")},
            {213,730,-2,TEXT("cirugia"),TEXT("p_cirugia")},
            {111,681,-2,TEXT("oxigeno"),TEXT("p_aire")},
            {66,912,-5,TEXT("camara"),nullptr},
            {85,78,-1,TEXT("restaurado"),nullptr}
        };
        constexpr int32 Espera=23;
        const int32 Posicion=(F-24)/Espera,Instante=(F-24)%Espera;
        if(Posicion>=UE_ARRAY_COUNT(Secuencia)){Fin();return;}
        auto* PC=GetWorld()->GetFirstPlayerController();
        AHUD* Vista=PC?PC->GetHUD():nullptr;
        if(!Vista){Verifica(false,TEXT("No se encontró el HUD"));Fin();return;}
        auto* Clase=Vista->GetClass();
        auto Numero=[&](const TCHAR* Campo,int32 Indice=INDEX_NONE,double* Nuevo=nullptr)->double
        {
            FNumericProperty* Prop=nullptr;void* Valor=nullptr;
            if(Indice==INDEX_NONE){
                Prop=FindFProperty<FNumericProperty>(Clase,Campo);
                if(Prop)Valor=Prop->ContainerPtrToValuePtr<void>(Vista);
            }else if(auto* Lista=FindFProperty<FArrayProperty>(Clase,Campo)){
                FScriptArrayHelper Ayuda(Lista,Lista->ContainerPtrToValuePtr<void>(Vista));
                if(Ayuda.IsValidIndex(Indice)){
                    Prop=CastField<FNumericProperty>(Lista->Inner);
                    Valor=Ayuda.GetRawPtr(Indice);
                }
            }
            if(!Prop||!Valor)return -999.;
            if(Prop->IsFloatingPoint()){
                if(Nuevo)Prop->SetFloatingPointPropertyValue(Valor,*Nuevo);
                return Prop->GetFloatingPointPropertyValue(Valor);
            }
            if(Nuevo)Prop->SetIntPropertyValue(Valor,int64(*Nuevo));
            return double(Prop->GetSignedIntPropertyValue(Valor));
        };
        auto Bandera=[&](const TCHAR* Campo,bool Forzar=false){
            auto* Prop=FindFProperty<FBoolProperty>(Clase,Campo);
            if(!Prop)return false;
            if(Forzar)Prop->SetPropertyValue_InContainer(Vista,true);
            return Prop->GetPropertyValue_InContainer(Vista);
        };
        if(!Bandera(TEXT("PRU"),true)){Verifica(false,TEXT("Canal del guion del HUD"));Fin();return;}
        const auto& Accion=Secuencia[Posicion];
        const bool Doble=FString(Accion.Nombre)==TEXT("doble");
        double XMenu=Accion.X*.001*Numero(TEXT("AL"))/FMath::Max(10.,Numero(TEXT("AN")));
        double Y=Accion.Y*.001;
        double Clic=(Instante==2||Instante==3||(Doble&&(Instante==8||Instante==9)))?1.:0.;
        double Largo=4000.,Cero=0.;
        Numero(TEXT("GT"),0,&Largo);Numero(TEXT("GF"),0,&Cero);
        Numero(TEXT("GX"),0,&XMenu);Numero(TEXT("GY"),0,&Y);Numero(TEXT("GB"),0,&Clic);
        if(Instante==18){
            const FString Etiqueta=FString::Printf(TEXT("panel_%02d_%s"),Posicion,Accion.Nombre);
            const int32 ModoHUD=int32(Numero(TEXT("MODO"))),IndiceSistema=int32(Numero(TEXT("SISACT")));
            if(Accion.Sistema>=0){
                const int32 SistemaHUD=Accion.Sistema;
                Verifica(ModoHUD==1&&IndiceSistema==SistemaHUD,Etiqueta+TEXT("  selección"));
                TSet<int32> Esperados;
                for(int j=int32(Numero(TEXT("FR"),SistemaHUD));j<int32(Numero(TEXT("FR"),SistemaHUD+1));++j){
                    int32 Primero=int32(Numero(TEXT("FA"),j)),Cantidad=int32(Numero(TEXT("FB"),j));
                    for(int32 K=0;K<Cantidad;++K)Esperados.Add(Primero+K);
                }
                const int32 Enlace=int32(Numero(TEXT("VINC")));
                if(Enlace>=0)Esperados.Add(int32(Numero(TEXT("EXT"),Enlace)));
                int32 Ocultos=0,Extras=0;
                for(int32 K=0;K<2248;++K){
                    const int32 Estado=int32(Numero(TEXT("ES"),K));
                    if(Esperados.Contains(K)){if(!Estado)++Ocultos;}else if(Estado)++Extras;
                }
                Verifica(Esperados.Num()>0&&Ocultos==0&&Extras==0,FString::Printf(TEXT("%s  %d piezas  %d ocultas  %d ajenas"),*Etiqueta,Esperados.Num(),Ocultos,Extras));
                if(Posicion==4||Posicion==5)Verifica(Enlace>=0,Etiqueta+TEXT("  enlace activo"));
                if(Doble)Verifica(Numero(TEXT("DG"))<.6*Numero(TEXT("DIST"),SistemaHUD),TEXT("Doble clic reduce encuadre"));
            }else if(Accion.Capitulo){
                Verifica(Atlas.IsValid()&&Atlas->Cap().Id==Accion.Capitulo,Etiqueta+TEXT("  ")+(Atlas?Atlas->Cap().Id:TEXT("cerrado")));
            }else if(Accion.Sistema==-1)Verifica(ModoHUD==0&&!Bandera(TEXT("LISTALAB"))&&!Atlas,Etiqueta);
            else if(Accion.Sistema==-3)Verifica(Bandera(TEXT("LISTALAB")),Etiqueta);
            else if(Accion.Sistema==-4)Verifica(ModoHUD==2&&!Bandera(TEXT("LISTALAB")),Etiqueta);
            else if(Accion.Sistema==-5)Verifica(Bandera(TEXT("ORIENTAR")),Etiqueta);
            Foto(Etiqueta);
        }
        if(Instante==20&&Atlas)Atlas->Tocar(TEXT("salir"));
        return;
    }

    if(F==23){
        Verifica(Barra.IsValid()&&Entrada.IsValid()&&Coag!=nullptr,TEXT("Barra de comandos y visualización del trombo disponibles"));
        Foto(TEXT("01_general"));
    }
    if(F==32){
        UAudioMixerBlueprintLibrary::StartRecordingOutput(this,10.f);
        PulmonesAstra();
        Verifica(Atlas.IsValid(),TEXT("Apertura en el mismo visor"));
    }
    if(F<32)return;
    if(F>=471){
        if(F==471){Verifica(!Atlas&&TiempoAstra<0,TEXT("Retorno a la vista de origen"));OrdenAstra(TEXT("infarto"));}
        if(F==477){Verifica(EnInfartoAstra()&&Modo==1,TEXT("Comando infarto"));TiempoAstra=6.;}
        if(F==486){
            Verifica(Ci.grado>.2&&Ci.grado<.9&&Coag&&!Coag->IsHidden(),TEXT("Crecimiento del coágulo"));
            Foto(TEXT("08_infarto"));TiempoAstra=12.;
        }
        if(F==498){Verifica(Ci.grado>.99,TEXT("Oclusión coronaria del escenario"));OrdenAstra(TEXT("volver"));}
        if(F==514){
            Verifica(!EnInfartoAstra()&&Coag&&Coag->IsHidden(),TEXT("Retorno después del infarto"));
            Foto(TEXT("09_restaurada"));
        }
        if(F==524)OrdenAstra(TEXT("pieza 2172"));
        if(F==535){
            Verifica(Atlas&&Atlas->Panel==TEXT("piezas")&&Atlas->E.Organos.Num()==1&&Atlas->E.Organos.Contains(2172),
                TEXT("Comando pieza 2172 y aislamiento del riñón izquierdo"));
            Foto(TEXT("11_inventario"));
        }
        if(F==537&&Atlas)Atlas->Tocar(TEXT("enlace.0"));
        if(F==545){
            Verifica(Atlas&&Atlas->E.Organos.Num()==2&&Atlas->E.Organos.Contains(2172)&&Atlas->E.Organos.Contains(910),
                TEXT("Vínculo de irrigación con dos extremos visibles"));
            Foto(TEXT("12_irrigacion"));
        }
        if(F==548&&Atlas)Atlas->Tocar(TEXT("vertc"));
        if(F==556){
            Verifica(Atlas&&Atlas->Panel==TEXT("tc")&&Atlas->TC.Lista.IsValidIndex(Atlas->TC.Activo)
                &&Atlas->TC.Lista[Atlas->TC.Activo].Id==TEXT("kidney_left")&&Atlas->TC.Textura.IsValid(),
                TEXT("De la ficha al mismo órgano y lado en TC"));
            Foto(TEXT("13_renal"));
        }
        if(F==558&&Atlas)Atlas->Tocar(TEXT("atras"));
        if(F==564){
            Verifica(Atlas&&Atlas->Panel==TEXT("piezas")&&Atlas->E.Organos.Contains(910),TEXT("Retorno a la relación seleccionada"));
            if(Atlas)Atlas->AbrirPiezas(TEXT("riñón izquierdo"));
        }
        if(F==569){
            Verifica(Atlas&&Atlas->E.Organos.Num()==1&&Atlas->E.Organos.Contains(2172),TEXT("Nombre con tildes y lateralidad"));
            if(Atlas)Atlas->Tocar(TEXT("salir"));
        }
        if(F==575)OrdenAstra(TEXT("pleura"));
        if(F==585){
            Verifica(Atlas&&Atlas->Cap().Id==TEXT("p_pleura")&&Atlas->Foto.IsValid()&&Atlas->Foto->GetSizeX()==372
              &&Atlas->Foto->GetSizeY()==350&&Atlas->E.Piel[0].I.Num()>1500,TEXT("Ecografía del pulmón y modelo activo"));
            if(Atlas){Atlas->Tocar(TEXT("capa.pleuraderrame"));Atlas->Tocar(TEXT("capa.pleuravel"));}
        }
        if(F==591){
            Verifica(Atlas&&Atlas->Capas.Contains(TEXT("pleuraderrame"))&&Atlas->Capaz(TEXT("pleuraderrame"))&&!Atlas->Capaz(TEXT("pleuravel")),
              TEXT("Derrame ilustrativo y ecografía a un cuarto de la velocidad"));
            Foto(TEXT("14_pleura"));
        }
        if(F==595&&Atlas){Atlas->Tocar(TEXT("pleuraauto"));Atlas->Tocar(TEXT("salir"));}
        // Prueba cerrada del modo didáctico. No acepta rutas ni acciones externas.
        if(F==601)OrdenAstra(TEXT("mapa muscular"));
        if(F<601)return;
        if(!Atlas){Verifica(false,TEXT("No se abrió el mapa muscular"));Fin();return;}
        auto& L=*Atlas;
        if(F==606){
            int32 van=0,pares=0,contratos=0;
            for(const auto& C:L.Capitulos){
                const auto* ficha=L.Vinculos.Find(C.Id);if(!ficha)continue;
                bool ligadas=true;
                for(auto K:{TEXT("funcion"),TEXT("estudio"),TEXT("experimento"),TEXT("alteracion"),TEXT("farmacologia")}){
                    if(!L.Indice.Contains(AstraDatos::Cadena(*ficha,K)))ligadas=false;
                }
                if(ligadas)++van;
                if(C.Seccion==TEXT("normal")&&ligadas&&!C.Evidencia.IsEmpty())++contratos;
                if(C.Seccion==TEXT("patologias")&&L.Medicacion.Contains(C.Id)){
                    const int32* ind=L.Indice.Find(TEXT("fx_")+C.Id);
                    if(ind&&L.Capitulos[*ind].Etapa.Contains(4))++pares;
                }
            }
            Verifica(van==203&&contratos==61,FString::Printf(TEXT("Aula  %d lecciones conectadas, %d funciones con evidencia"),van,contratos));
            Verifica(pares==40,TEXT("40 patologías con fichas de tratamiento hasta la fase cinco"));
            Verifica(L.Cap().Id==TEXT("m_paso")&&L.Mapa.Disponible(),TEXT("Acceso a los niveles del mapa muscular"));
            // Mismo integrador con relojes independientes del ritmo de la GPU.
            const double TiempoAntes=L.Tiempo;
            for(int32 Hz:{24,60,144,240}){
                FAstraMapa Ensayo=L.Mapa;
                Ensayo.Actual=0.;Ensayo.Destino=3.;
                int32 PasoA=0,PasoB=0;
                while(PasoA<Hz*4&&Ensayo.Actual!=3.){Ensayo.Avanzar(L,1./Hz);++PasoA;}
                const bool LlegaA=Ensayo.Actual==3.&&Ensayo.Guiado;
                Ensayo.Destino=5.;
                while(PasoB<Hz*3&&Ensayo.Actual!=5.){Ensayo.Avanzar(L,1./Hz);++PasoB;}
                Verifica(LlegaA&&Ensayo.Actual==5.&&!Ensayo.Guiado&&PasoA>1.5*Hz&&PasoB>.95*Hz,
                    FString::Printf(TEXT("Escala muscular a %d Hz   fascículo %.3f s   capilar %.3f s"),Hz,double(PasoA)/Hz,double(PasoB)/Hz));
            }
            L.Tiempo=TiempoAntes;
            L.Tocar(TEXT("via.n3"));MarcaPrueba=FPlatformTime::Seconds();
        }
        if(F==701){
            // En Shipping la velocidad de dibujo puede superar los 100 cuadros por segundo.
            // Esperar la llegada física, con un plazo fijo que conserva el fallo si no llega.
            if(L.Mapa.Actual!=3.&&FPlatformTime::Seconds()-MarcaPrueba<6.){--InicioAtlas;return;}
            Informe(FString::Printf(TEXT("Escala alcanzada   fascículo %.4f   destino %.2f"),L.Mapa.Actual,L.Mapa.Destino));
            Verifica(L.Pausa&&L.Mapa.Guiado&&FMath::Abs(L.Mapa.Actual-3.)<.018,TEXT("Acercamiento manual hasta el fascículo"));
            Foto(TEXT("15_fasciculo"));
        }
        if(F==704){
            Verifica(L.Mapa.Rueda(L,7.)&&L.Mapa.Destino==5.,TEXT("La rueda pide el nivel del capilar"));
            MarcaPrueba=FPlatformTime::Seconds();
        }
        if(F==776){
            if(L.Mapa.Actual!=5.&&FPlatformTime::Seconds()-MarcaPrueba<6.){--InicioAtlas;return;}
            Informe(FString::Printf(TEXT("Escala alcanzada   capilar %.4f   destino %.2f"),L.Mapa.Actual,L.Mapa.Destino));
            Verifica(L.Pausa&&L.Mapa.Actual>4.98&&!L.Mapa.Guiado,TEXT("Rueda hasta el capilar"));
            Verifica(L.Vinculo(TEXT("estudio"))==TEXT("m_resonancia"),TEXT("Contexto de oxígeno y mioglobina"));
            Foto(TEXT("16_capilar"));
        }
        if(F==779){
            L.Tocar(TEXT("pausa"));
            L.MoverTiempo(L.Cap().Inicio[21]+.1);
        }
        if(F==782){
            Verifica(L.Vinculo(TEXT("estudio"))==TEXT("m_fdg")&&L.Vinculo(TEXT("experimento"))==TEXT("k_glut"),TEXT("Contexto de glucosa y PET"));
            L.Tocar(TEXT("aula.analisis"));MarcaPrueba=L.Tiempo;
        }
        if(F==790){
            Verifica(L.Panel==TEXT("aula.analisis")&&FMath::Abs(L.Tiempo-MarcaPrueba)<.005,TEXT("Pausa de análisis contextual"));Foto(TEXT("17_lectura"));
            L.Tocar(TEXT("aula.experimento"));L.Tocar(TEXT("atras"));L.Tocar(TEXT("seccion.patologias"));
        }
        if(F==795){Verifica(L.Cap().Id==TEXT("v_digestivo_diabetes"),TEXT("Alteración de glucosa vinculada"));L.Tocar(TEXT("aula.farmaco"));}
        if(F==804){Verifica(L.Cap().Id==TEXT("fx_v_digestivo_diabetes"),TEXT("Tratamiento emparejado"));L.Tocar(TEXT("punto.2"));}
        if(F==810){
            Verifica(L.Cap().Etapa.IsValidIndex(L.E.Frase)&&L.Cap().Etapa[L.E.Frase]==2,TEXT("Salto al mecanismo de acción"));
            Foto(TEXT("18_farmaco"));
        }
        if(F>=818&&F<1018){
            static const TCHAR* mandos[]={TEXT("medir aire"),TEXT("medir corazon"),TEXT("medir musculo"),TEXT("medir rinon")};
            static const TCHAR* paneles[]={TEXT("lupa_aire"),TEXT("lupa_cardio"),TEXT("lupa_musculo"),TEXT("lupa_renal")};
            const int32 k=(F-818)/50,j=(F-818)%50;
            const FString nombre=mandos[k];
            if(j==0)L.Ir(mandos[k]);
            if(j==4){
                Verifica(L.Panel==paneles[k]&&L.Pausa,nombre+TEXT(" en el mismo visor"));
                if(k==0)Verifica(AstraMesaAire::Verificar(L),TEXT("Señal de 443 muestras y cierre del modelo periódico"));
                MarcaPrueba=L.Tiempo;L.Tocar(TEXT("tutor.iniciar"));
            }
            if(j==14){
                Verifica(L.Taller&&L.Onda.IsValid()&&L.Sonido.IsValid()&&L.RelojMesa>.02,nombre+TEXT(" con audio y reloj del taller"));
                L.Tocar(TEXT("tutor.sig"));
            }
            if(j==23){
                Verifica(L.RelojMesa>3.&&FMath::Abs(L.Tiempo-MarcaPrueba)<.01,nombre+TEXT(" avance sin mover la clase de origen"));
                L.Tocar(TEXT("tutor.pausa"));Foto(FString::Printf(TEXT("19_guia_%d"),k));
            }
            if(j==28){Verifica(!AstraTaller::EnMarcha(L)&&L.Taller.IsValid(),nombre+TEXT(" pausa y lectura"));L.Tocar(TEXT("tutor.ant"));}
            if(j==35){
                Verifica(L.RelojMesa>0.&&L.RelojMesa<3.,nombre+TEXT(" retorno al primer paso"));
                L.Tocar(TEXT("tutor.libre"));
            }
            if(j==39){
                Verifica(!L.Taller&&L.Panel==paneles[k],nombre+TEXT(" manejo libre"));
                L.Tocar(TEXT("atras"));
            }
            if(j==44)Verifica(L.Panel.IsEmpty(),nombre+TEXT(" salida"));
        }
        if(F>=1018&&F<1218){
            struct FMuestra {const TCHAR* id;int32 frase;const TCHAR* foto;};
            static const FMuestra lista[]={
                {TEXT("p_malpighi"),4,TEXT("malpighi1661")},{TEXT("p_malpighi"),8,nullptr},
                {TEXT("p_malpighi"),12,TEXT("eritrocitos")},{TEXT("p_rana"),9,TEXT("ringer1883")},
                {TEXT("m_motor"),4,nullptr},{TEXT("k_glut"),4,nullptr},{TEXT("c_fibrina"),5,nullptr},
                {TEXT("v_digestivo_acido"),10,nullptr},{TEXT("fx_p_bronquio"),-1,nullptr},{TEXT("fx_c_embolia"),-1,nullptr}
            };
            int32 k=(F-1018)/20,j=(F-1018)%20;
            const auto& ob=lista[k];
            if(j==0){
                L.Ir(ob.id);
                if(L.Cap().Id==ob.id){
                    int32 q=ob.frase>=0?ob.frase:L.Cap().Etapa.Find(2);
                    if(L.Cap().Inicio.IsValidIndex(q))L.MoverTiempo(L.Cap().Inicio[q]+3.4);
                }
            }
            if(j==10){
                const bool imagen=ob.foto?L.Foto.IsValid()&&L.IdFoto==ob.foto:L.E.Piel[0].I.Num()>400;
                Verifica(L.Cap().Id==ob.id&&imagen,FString::Printf(TEXT("Recurso en %s  tramo %d"),ob.id,k));
                Foto(FString::Printf(TEXT("20_ampliacion_%02d"),k));
            }
        }
        if(F==1220)L.Ir(TEXT("ra pulmones"));
        if(F==1244){
            Verifica(L.Panel==TEXT("aumentada")&&AstraRealidad::AutoPrueba(L,false),TEXT("RA   señal de prueba y pulmón orientado"));
            Foto(TEXT("21_mesa_ra"));
        }
        if(F==1247){
            L.Tocar(TEXT("ra.sola"));L.Tocar(TEXT("ra.id.heart"));L.Tocar(TEXT("ra.corte"));
            L.Tocar(TEXT("ra.nivel"),.54);
        }
        if(F==1268){
            Verifica(AstraRealidad::AutoPrueba(L,true),TEXT("RA   superficie y corte cardíaco del mismo volumen"));
            Foto(TEXT("22_corte_ra"));
        }
        if(F==1271){L.Tocar(TEXT("ra.camara"));L.Tocar(TEXT("ra.cancelar"));}
        if(F==1280){
            Verifica(AstraRealidad::AutoPrueba(L,true),TEXT("RA   al cancelar sigue el ensayo sin cámara"));
            L.Tocar(TEXT("ra.tc"));
        }
        if(F==1290){
            Verifica(!L.MesaRA&&L.Panel==TEXT("tc")&&L.TC.Activo==L.TC.PorId.FindRef(TEXT("heart"))&&L.TC.Plano==0,TEXT("RA   retorno al corazón en el visor axial"));
            Foto(TEXT("23_desde_ra"));
        }
        if(F==1295){L.Tocar(TEXT("ra.abrir"));}
        if(F==1310){
            Verifica(L.Panel==TEXT("aumentada")&&AstraRealidad::AutoPrueba(L,false),TEXT("RA   apertura desde TC y segunda reproyección"));L.Tocar(TEXT("atras"));
        }
        if(F==1318){
            Verifica(!L.MesaRA&&L.Panel==TEXT("tc"),TEXT("RA   sala cerrada y recursos liberados"));
            L.Tocar(TEXT("ra.abrir"));L.Tocar(TEXT("tutor.iniciar"));
        }
        if(F==1327){
            Verifica(L.Taller&&L.Sonido.IsValid()&&AstraTaller::EnMarcha(L),TEXT("RA   guía con voz y marcador virtual"));
            L.Tocar(TEXT("tutor.pausa"));
            AstraTaller::Paso(L,0.,115.);
        }
        if(F==1340){
            Verifica(AstraRealidad::AutoPrueba(L,true),TEXT("RA   la guía conserva la pieza y el área al ir al cálculo"));
            Foto(TEXT("24_guia_ra"));
        }
        if(F==1345){
            L.Tocar(TEXT("tutor.libre"));L.Tocar(TEXT("atras"));L.Tocar(TEXT("atras"));
            L.Ir(TEXT("k_pliegue"));
            if(L.Cap().Inicio.Num()==23)L.MoverTiempo(L.Cap().Inicio[16]+7.);
        }
        if(F==1365){
            Verifica(L.Cap().Id==TEXT("k_pliegue")&&L.E.Piel[0].I.Num()>2000&&L.E.Frase==16,TEXT("Mioglobina   mapa de densidad electrónica y superposición"));
            Foto(TEXT("25_mioglobina"));
            if(L.Cap().Inicio.Num()==23)L.MoverTiempo(L.Cap().Inicio[20]+7.);
        }
        if(F==1384){
            Verifica(L.E.Piel[0].I.Num()>2000&&L.E.Frase==20&&L.E.Rotulos.Num()>=1,TEXT("Mioglobina   comparación con predicción y hemo"));
            Foto(TEXT("26_prediccion"));
        }
        if(F==1389&&L.Cap().Inicio.Num()==23)L.MoverTiempo(L.Cap().Inicio[22]+5.);
        if(F==1408)Verifica(L.E.Piel[0].I.Num()>1500&&L.E.Frase==22,TEXT("Transición de mioglobina a fibrina"));
        if(F==1412){
            L.Ir(TEXT("fx_n_ojo_edema"));
            L.MoverTiempo(34.25);if(!L.Pausa)L.Tocar(TEXT("pausa"));
            L.Tocar(TEXT("aula.publicacion"));
        }
        if(F==1422){
            Verifica(L.Panel==TEXT("aula.publicacion")&&L.PaginaRelacion==0&&L.Pausa,TEXT("Lector de ensayos   conservación de pausa"));
            L.Tocar(TEXT("publicacion.a"));
        }
        if(F==1432){
            Verifica(L.PaginaRelacion==1,TEXT("Protocolo V   explicación tras elegir la primera opción"));
            Foto(TEXT("27_protocolo"));
        }
        if(F==1437){
            L.Tocar(TEXT("publicacion.reinicia"));
            Verifica(L.PaginaRelacion==0,TEXT("Protocolo V   nueva lectura sin selección previa"));
            L.Tocar(TEXT("tutor.iniciar"));
        }
        if(F==1452){
            Verifica(L.Taller&&L.Sonido.IsValid()&&AstraTaller::EnMarcha(L),TEXT("Estudio   voz y análisis de la muestra"));
            if(L.Taller){
                L.Tocar(TEXT("tutor.pausa"));AstraTaller::Paso(L,0.,999.);
            }
        }
        if(F==1460){
            Verifica(L.PaginaRelacion==2,TEXT("Estudio   explicación guiada elige el resultado documentado"));
            Foto(TEXT("28_explica"));
        }
        if(F==1464){L.Tocar(TEXT("tutor.libre"));L.Tocar(TEXT("atras"));}
        if(F==1472){
            Verifica(!L.Taller&&L.Pausa&&L.Panel.IsEmpty()&&FMath::Abs(L.Tiempo-34.25)<.02,TEXT("Estudio   retorno al mismo instante de oftalmología"));
            Verifica(L.Medicacion.Num()==40,TEXT("Tratamientos   40 indicaciones enlazadas"));
        }
        if(F>=1480&&F<1640&&(F-1480)%4==0){
            TArray<FString> Claves;L.Medicacion.GetKeys(Claves);Claves.Sort();
            const int q=(F-1480)/4;
            if(Claves.IsValidIndex(q)){
                const FString& IdPrueba=Claves[q];
                const auto Est=L.Medicacion[IdPrueba];
                bool correcto=Est->HasTypedField<EJson::Object>(TEXT("publicacion"));
                if(correcto){
                    L.Ir(TEXT("fx_")+IdPrueba);L.Tocar(TEXT("aula.publicacion"));
                    const double instantanea=L.Tiempo;
                    correcto=AstraTaller::Iniciar(L,TEXT("taller_estudio_")+IdPrueba);
                    if(correcto){
                        AstraTaller::Paso(L,0.,999.);
                        const int respuesta=int(Est->GetObjectField(TEXT("publicacion"))->GetNumberField(TEXT("correcta")));
                        correcto=L.PaginaRelacion==respuesta+1;
                        L.Tocar(TEXT("tutor.libre"));L.Tocar(TEXT("atras"));
                        correcto=correcto&&L.Panel.IsEmpty()&&!L.Pausa&&FMath::Abs(instantanea-L.Tiempo)<.001;
                    }
                }
                Verifica(correcto,TEXT("Lectura y respuesta   ")+IdPrueba);
            }
        }
        if(F==1666){L.Ir(TEXT("curso oxigeno"));}
        if(F==1676){
            Verifica(L.Temas.Num()==17&&L.Practicas.Num()==58&&L.RutaActiva==1&&L.Auto&&L.Cap().Id==TEXT("p_aire")&&L.Menu.Num()==27,TEXT("Ruta del aire al músculo   acceso y clases relacionadas"));
            L.Tocar(TEXT("siguiente"));
        }
        if(F==1682){
            Verifica(L.Cap().Id==TEXT("p_presion"),TEXT("Ruta   paso a la medición de presiones"));
            L.MoverTiempo(L.Cap().Duracion-.005);L.PararVoz();
        }
        if(F==1696){
            Verifica(L.Taller&&L.SigueTaller&&L.Panel==TEXT("lupa_aire"),TEXT("Ruta   inicio de la guía respiratoria"));
            if(L.Taller){L.Tocar(TEXT("tutor.pausa"));AstraTaller::Paso(L,0.,999.);}
        }
        if(F==1708){
            Verifica(L.Cap().Id==TEXT("p_ramas")&&L.Panel.IsEmpty()&&!L.Pausa&&!L.Taller,TEXT("Ruta   retorno de la guía a la anatomía"));
            L.Tocar(TEXT("aula.rutas"));L.Tocar(TEXT("ruta.tema.14"));
        }
        if(F==1720){
            Verifica(L.TemaSeleccionado==14&&L.Panel==TEXT("aula.rutas"),TEXT("Ruta   selector de lecturas clínicas"));
            Foto(TEXT("29_recorridos"));
        }
        if(F==1725)L.Tocar(TEXT("ruta.ver.1"));
        if(F==1733){
            Verifica(L.Cap().Id==TEXT("fx_p_virus")&&L.RutaActiva==14,TEXT("Ruta   cambio de tema a farmacología"));
            L.MoverTiempo(L.Cap().Duracion-.005);L.PararVoz();
        }
        if(F==1748){
            Verifica(L.Panel==TEXT("aula.publicacion")&&L.SigueTaller&&L.Taller,TEXT("Ruta   lectura clínica con voz"));
            if(L.Taller){L.Tocar(TEXT("tutor.pausa"));AstraTaller::Paso(L,0.,999.);}
        }
        if(F==1761){
            Verifica(L.Cap().Id==TEXT("p_bronquio")&&!L.Taller&&!L.Pausa,TEXT("Ruta   continuación hacia el calibre bronquial"));
            L.Tocar(TEXT("aula.rutas"));L.Tocar(TEXT("ruta.salir"));
            Verifica(L.RutaActiva<0&&!L.Itinerario.Num()&&L.Panel.IsEmpty(),TEXT("Ruta   vuelta al índice por órgano"));
            L.Ir(TEXT("k_pliegue"));if(L.Cap().Inicio.Num()>9)L.MoverTiempo(L.Cap().Inicio[9]+1.);
        }
        if(F==1779){
            Verifica(L.Vinculo(TEXT("alteracion"))==TEXT("n_piel_calor_extremo"),TEXT("Origen de la lesión térmica en el plegamiento de proteínas"));
            L.Tocar(TEXT("aula.farmaco"));
        }
        if(F==1792)Verifica(L.Cap().Id==TEXT("fx_n_piel_calor_extremo"),TEXT("Acceso al enfriamiento desde la desnaturalización"));
        if(F==1800)L.Ir(TEXT("carina"));
        if(F==1810){
            Verifica(L.Panel==TEXT("lupa_arbol")&&AstraArbol::Validar(L),TEXT("TC de aire   nueve trayectos dentro de la máscara"));
            L.Tocar(TEXT("arbol.371"));
        }
        if(F==1815){
            Verifica(AstraArbol::Validar(L,371,-727),TEXT("TC de aire   apertura central en el corte 371"));
            L.Tocar(TEXT("arbol.370"));
            Verifica(AstraArbol::Validar(L,370,-306),TEXT("TC de aire   carina en el corte contiguo"));
            L.Tocar(TEXT("arbol.derecha"));Verifica(AstraArbol::Validar(L,370,-922),TEXT("TC de aire   derecha de la persona"));
            L.Tocar(TEXT("arbol.izquierda"));Verifica(AstraArbol::Validar(L,370,-1012),TEXT("TC de aire   izquierda de la persona"));
            L.Tocar(TEXT("arbol.370"));L.Tocar(TEXT("arbol.mascara"));
        }
        if(F==1827){Foto(TEXT("28_carina"));L.Tocar(TEXT("tutor.iniciar"));}
        if(F==1836){
            Verifica(L.Taller&&L.Sonido.IsValid()&&AstraTaller::EnMarcha(L),TEXT("TC de aire   guía de cortes con voz"));
            L.Tocar(TEXT("tutor.sig"));L.Tocar(TEXT("tutor.libre"));L.Tocar(TEXT("atras"));
            Verifica(L.Panel.IsEmpty()&&!L.Taller&&L.Cap().Id==TEXT("p_ramas"),TEXT("TC de aire   vuelta a la rama de origen"));
        }
        if(F>=1840&&F<1920){
            const TCHAR* casos[]={TEXT("p_malpighi"),TEXT("p_rx"),TEXT("p_cirugia"),TEXT("p_oido"),TEXT("c_venas")};
            const int j=(F-1840)/16,dt=(F-1840)%16;
            if(dt==0){L.Ir(casos[j]);L.VerCapas=true;L.MoverTiempo(2.3);}
            if(dt==9){
                Verifica(AstraPlanoListo(L),FString::Printf(TEXT("Recreación integrada   %s"),casos[j]));
                L.Tocar(TEXT("plano.saltar"));
            }
            if(dt==14)Verifica(!L.Inserto,FString::Printf(TEXT("Vuelta al modelo   %s"),casos[j]));
        }
        if(F==1920){
// Se comprueban apertura y cambio de fuente sin habilitar cámara ni sonido.
{
    const bool SilencioTest=L.Silenciar;
    L.Silenciar=true;
    L.Ir(TEXT("curso oxigeno"));
    L.Tocar(TEXT("buscar"));
    L.Consulta=TEXT("fracción de eyección");
    L.Tocar(TEXT("gt.abrir"));
    L.Tocar(TEXT("consultar"));
    L.Tocar(TEXT("gt.fragmento"));
    Verifica(L.Taller&&L.Pausa&&!L.SigueTaller&&L.Panel==TEXT("lupa_cardio")&&L.Cap().Id==TEXT("c_resonancia")&&L.RelojMesa>0.&&L.RutaActiva>=0,TEXT("Buscador de talleres   salto de frase dentro de una ruta"));
    L.Tocar(TEXT("gt.volver"));
    Verifica(L.Panel==TEXT("buscar")&&!L.Taller&&!L.SigueTaller&&L.Pausa&&L.Consulta==TEXT("fracción de eyección"),TEXT("Buscador de talleres   retorno a la misma consulta"));
    auto PracticaDePrueba=[&](const TCHAR* ConsultaGuia,const TCHAR* IdGuia,const TCHAR* PanelGuia){
        L.Consulta=ConsultaGuia;
        L.Tocar(TEXT("consultar"));
        L.Tocar(TEXT("gt.fragmento"));
        const bool Correcto=L.Taller&&L.Pausa&&L.Panel==PanelGuia&&L.Cap().Id==IdGuia&&!L.SigueTaller;
        if(L.Panel!=TEXT("buscar"))L.Tocar(TEXT("atras"));
        return Correcto&&L.Pausa&&L.Panel==TEXT("buscar")&&!L.Taller&&!L.SigueTaller&&!L.MesaRA&&L.Consulta==ConsultaGuia;
    };
    Verifica(PracticaDePrueba(TEXT("WT1"),TEXT("r_barrera"),TEXT("lupa_renal"))&&L.RutaActiva<0&&L.Itinerario.Num()==0,TEXT("Buscador de talleres   salida del recorrido al abrir el riñón"));
    Verifica(PracticaDePrueba(TEXT("DOSE creatinina"),TEXT("fx_c_congestion"),TEXT("aula.publicacion")),TEXT("Buscador de talleres   DOSE y creatinina"));
    Verifica(PracticaDePrueba(TEXT("DOSE balance de líquidos"),TEXT("fx_r_perfusion"),TEXT("aula.publicacion")),TEXT("Buscador de talleres   mismo estudio y otro desenlace"));
    Verifica(PracticaDePrueba(TEXT("segundo armónico"),TEXT("m_fibras"),TEXT("lupa_musculo")),TEXT("Buscador de talleres   microscopía de músculo"));
    Verifica(PracticaDePrueba(TEXT("flujo en la boca"),TEXT("p_presion"),TEXT("lupa_aire")),TEXT("Buscador de talleres   registro de presión y flujo"));
    Verifica(PracticaDePrueba(TEXT("carina"),TEXT("p_ramas"),TEXT("lupa_arbol")),TEXT("Buscador de talleres   árbol bronquial"));
    Verifica(PracticaDePrueba(TEXT("ArUco"),TEXT("p_tc"),TEXT("aumentada")),TEXT("Buscador de talleres   tarjeta en modo demostración"));

{
    const FString FiltroOriginal47=L.FiltroPieza;
    L.Consulta=TEXT("taller_formas");
    L.Tocar(TEXT("consultar"));L.Tocar(TEXT("gt.inicio"));
    const auto Inicio47=AstraFormas::Leer(L);
    Verifica(L.Taller&&L.Pausa&&!L.SigueTaller&&L.Cap().Id==TEXT("p_organo")&&
        L.Panel==TEXT("piezas")&&Inicio47.Valida&&Inicio47.Id==2242,
        TEXT("Taller 47   entra en la comparación del lóbulo"));
    L.Tocar(TEXT("tutor.libre"));
    L.Tocar(TEXT("formas.id.2172"));L.Tocar(TEXT("formas.igual"));
    const auto Rinon47=AstraFormas::Leer(L);
    Verifica(!L.Taller&&Rinon47.Valida&&Rinon47.Id==2172&&Rinon47.Igual,
        TEXT("Taller 47   al tomar el control, la comparación queda disponible"));
    L.Tocar(TEXT("formas.tc"));
    Verifica(L.Panel==TEXT("tc"),TEXT("Taller 47   visita anidada a la TC"));
    L.Tocar(TEXT("atras"));
    const auto Vuelta47=AstraFormas::Leer(L);
    Verifica(L.Panel==TEXT("piezas")&&Vuelta47.Id==2172&&Vuelta47.Igual,
        TEXT("Taller 47   primer cierre recupera la comparación del riñón"));
    L.Tocar(TEXT("formas.volver"));
    Verifica(L.Panel==TEXT("buscar")&&L.Consulta==TEXT("taller_formas")&&!L.Taller&&L.Pausa&&
        !L.SigueTaller&&L.FiltroPieza==FiltroOriginal47&&AstraFormas::Leer(L).Id==INDEX_NONE,
        TEXT("Taller 47   segundo cierre devuelve la consulta y restaura el filtro"));
    L.Consulta=TEXT("igualar volumen");L.Tocar(TEXT("consultar"));L.Tocar(TEXT("gt.fragmento"));
    Verifica(L.Taller&&L.Panel==TEXT("piezas")&&L.Cap().Id==TEXT("p_organo")&&L.RelojMesa>0.,
        TEXT("Taller 47   salto a la explicación de escala"));
    L.Tocar(TEXT("gt.volver"));
    Verifica(L.Panel==TEXT("buscar")&&!L.Taller&&L.Consulta==TEXT("igualar volumen")&&!L.SigueTaller,
        TEXT("Taller 47   regreso directo durante la narración"));
}


{
    L.Tocar(TEXT("gt.todos"));
    L.Consulta=TEXT("8SC4");L.Tocar(TEXT("consultar"));L.Tocar(TEXT("gt.fragmento"));
    Verifica(L.Taller&&L.Pausa&&!L.SigueTaller&&L.Cap().Id==TEXT("v_digestivo_diabetes")&&
        L.Panel==TEXT("lupa_molecula")&&L.RelojMesa>0.,
        TEXT("Talleres moleculares   modelo 8SC4 y base de diabetes"));
    L.Tocar(TEXT("gt.volver"));
    Verifica(L.Panel==TEXT("buscar")&&L.Consulta==TEXT("8SC4")&&!L.Taller&&L.Pausa,
        TEXT("Talleres moleculares   regreso directo a la búsqueda"));
    L.Consulta=TEXT("EMD-40337");L.Tocar(TEXT("consultar"));L.Tocar(TEXT("gt.fragmento"));
    Verifica(L.Taller&&L.Panel==TEXT("lupa_molecula")&&L.Cap().Id==TEXT("v_digestivo_diabetes")&&L.RelojMesa>0.,
        TEXT("Talleres moleculares   mapa experimental de OCT1"));
    L.Tocar(TEXT("tutor.libre"));L.Tocar(TEXT("mol.abrir.r_glucosuria"));
    Verifica(!L.Taller&&L.Panel==TEXT("lupa_molecula")&&L.Cap().Id==TEXT("r_glucosuria"),
        TEXT("Talleres moleculares   cambio libre a la estructura renal"));
    L.Tocar(TEXT("mol.estudio"));
    Verifica(!L.Taller&&L.Panel==TEXT("aula.publicacion")&&L.Cap().Id==TEXT("fx_r_glucosuria"),
        TEXT("Talleres moleculares   estudio clínico del segundo caso"));
    if(!L.Panel.IsEmpty())L.Tocar(TEXT("atras"));
    Verifica(L.Panel==TEXT("buscar")&&L.Consulta==TEXT("EMD-40337")&&!L.Taller&&L.Pausa&&!L.SigueTaller,
        TEXT("Talleres moleculares   el cierre recupera la consulta inicial"));
    L.Consulta=TEXT("r_proteina");L.Tocar(TEXT("consultar"));L.Tocar(TEXT("gt.estudios"));L.Tocar(TEXT("gt.inicio"));
    Verifica(L.Taller&&L.Panel==TEXT("aula.publicacion")&&L.Cap().Id==TEXT("fx_r_proteina"),
        TEXT("Talleres moleculares   el filtro de estudios abre la publicación"));
    L.Tocar(TEXT("gt.volver"));L.Tocar(TEXT("gt.instrumentos"));L.Tocar(TEXT("gt.inicio"));
    Verifica(L.Taller&&L.Panel==TEXT("lupa_molecula")&&L.Cap().Id==TEXT("r_proteina"),
        TEXT("Talleres moleculares   el filtro de instrumentos abre la estructura"));
    L.Tocar(TEXT("gt.volver"));L.Tocar(TEXT("gt.todos"));
}


    L.Consulta=TEXT("GLUT4 y el sóleo");L.Tocar(TEXT("gt.atlas"));
    Verifica(L.Coincidencias.Num()>0&&L.Respuesta.Num()>0&&L.Panel==TEXT("buscar"),TEXT("Buscador de talleres   retorno al grafo principal"));
    L.Silenciar=SilencioTest;
}
            L.Consulta=TEXT("DOSE");L.Tocar(TEXT("gt.abrir"));L.Tocar(TEXT("consultar"));
        }
        if(F==1933)Foto(TEXT("30_buscar_taller"));
        if(F==1938){
            L.Tocar(TEXT("gt.atlas"));L.Tocar(TEXT("atras"));L.Ir(TEXT("p_organo"));L.Ir(TEXT("comparar formas 2242"));
        }
        if(F==1950){
            const auto Forma=AstraFormas::Leer(L);
            Verifica(Forma.Id==2242&&Forma.Valida&&L.Panel==TEXT("piezas")&&L.Pausa&&L.E.Piel[0].I.Num()>300&&L.E.Piel[1].I.Num()>300,TEXT("Dos mallas del lóbulo superior derecho"));
            Foto(TEXT("31_formas"));
        }
        if(F==1954){L.Tocar(TEXT("formas.seccion"));L.Tocar(TEXT("formas.z.0"));}
        if(F==1966){
            const auto Forma=AstraFormas::Leer(L);
            Verifica(Forma.Seccion&&!Forma.Igual&&FMath::Abs(Forma.AreaAtlas-6956.)<1.&&FMath::Abs(Forma.AreaTC-10222.)<1.,
                FString::Printf(TEXT("Plano central   áreas en mm²   %.2f  /  %.2f"),Forma.AreaAtlas,Forma.AreaTC));
            Foto(TEXT("32_formas_corte"));
        }
        if(F==1969)L.Tocar(TEXT("formas.igual"));
        if(F==1980){
            const auto Forma=AstraFormas::Leer(L);
            Verifica(Forma.Seccion&&Forma.Igual&&FMath::Abs(Forma.AreaAtlas-10500.)<1.&&FMath::Abs(Forma.AreaTC-10222.)<1.,
                FString::Printf(TEXT("Cambio de escala   áreas en mm²   %.2f  /  %.2f"),Forma.AreaAtlas,Forma.AreaTC));
            Foto(TEXT("33_formas_igual"));
        }
        if(F==1983){L.Tocar(TEXT("formas.z.-3"));L.Tocar(TEXT("formas.tc"));}
        if(F==1993){
            Verifica(L.Panel==TEXT("tc")&&L.TC.Activo==L.TC.PorId.FindRef(TEXT("lung_upper_lobe_right"))&&L.TC.Mascara,TEXT("Acceso directo a los cortes del mismo lóbulo"));
            Foto(TEXT("34_formas_tc"));
        }
        if(F==1996){
            L.Tocar(TEXT("atras"));
            const auto Forma=AstraFormas::Leer(L);
            Verifica(L.Panel==TEXT("piezas")&&Forma.Seccion&&Forma.Igual&&Forma.Id==2242&&Forma.Altura<0.,TEXT("Regreso de TC sin perder altura ni escala"));
            L.Tocar(TEXT("formas.volver"));
            Verifica(L.Panel.IsEmpty()&&L.Cap().Id==TEXT("p_organo"),TEXT("Vuelta desde formas al órgano de origen"));
            L.Tocar(TEXT("buscar"));L.Consulta=TEXT("comparar formas riñón izquierdo");L.Tocar(TEXT("consultar"));
        }
        if(F==2008){
            Verifica(AstraFormas::Leer(L).Id==2172&&L.Panel==TEXT("piezas"),TEXT("Riñón izquierdo por nombre desde el buscador"));
            Foto(TEXT("35_formas_renal"));
        }
        if(F==2012){L.Tocar(TEXT("formas.volver"));L.Ir(TEXT("comparar formas 80"));}
        if(F==2024){
            const auto Forma=AstraFormas::Leer(L);
            Verifica(!Forma.Valida&&Forma.Id==80&&L.Panel==TEXT("piezas"),TEXT("La exclusión 80 no permite una comparación ambigua"));
            Foto(TEXT("36_formas_excluir"));
        }
        if(F==2028){L.Tocar(TEXT("formas.volver"));L.Ir(TEXT("comparar formas 1930"));}
        if(F==2039){
            Verifica(AstraFormas::Leer(L).Id==1930&&AstraFormas::Leer(L).Valida,TEXT("Páncreas sin duplicar parénquima"));
            Foto(TEXT("37_formas_pancreas"));
        }
        if(F==2043){
            L.Ir(TEXT("dos modelos"));
        }
        if(F==2055){
            Verifica(L.Panel==TEXT("piezas")&&L.Cap().Id==TEXT("p_organo")&&AstraFormas::Leer(L).Id==2242&&L.Taller&&AstraTaller::EnMarcha(L)&&L.Sonido.IsValid(),TEXT("Dos modelos   acceso con voz al lóbulo"));
            L.Tocar(TEXT("tutor.pausa"));AstraTaller::Paso(L,0.,252.);
        }
        if(F==2068){
            const auto Forma=AstraFormas::Leer(L);
            Verifica(Forma.Seccion&&Forma.Igual&&Forma.Id==2242,TEXT("Dos modelos   la voz conduce el corte del visor"));
            Foto(TEXT("38_dos_modelos"));
        }
        if(F==2072){AstraTaller::Paso(L,0.,326.);}
        if(F==2081){
            const auto Forma=AstraFormas::Leer(L);
            Verifica(Forma.Id==2172&&Forma.Igual,TEXT("Dos modelos   ensayo de escala del riñón izquierdo"));
            L.Tocar(TEXT("tutor.ant"));
        }
        if(F==2094){
            const auto Forma=AstraFormas::Leer(L);
            Verifica(Forma.Id==2242&&!Forma.Igual&&!Forma.Seccion&&AstraTaller::EnMarcha(L),TEXT("Dos modelos   rebobinado y reproducción de los mandos"));
            L.Tocar(TEXT("tutor.libre"));L.Tocar(TEXT("atras"));
            Verifica(!L.Taller&&L.Panel.IsEmpty()&&L.Cap().Id==TEXT("p_organo"),TEXT("Dos modelos   retorno al pulmón conservado"));
        }
        if(F>=2100&&F<2430){
            const TCHAR* Codigos[]={TEXT("7DHI"),TEXT("2P16"),TEXT("4AMJ"),TEXT("7VSI"),TEXT("9EAI"),TEXT("9BWT"),TEXT("2F92"),TEXT("8SC4"),TEXT("1XZX"),TEXT("2AM9"),TEXT("1GWR")};
            const int n=(F-2100)/30,parte=(F-2100)%30;
            const FString id=Codigos[n];
            if(parte==0){L.Ir(TEXT("guia molecular ")+id);}
            if(parte==5){
                Verifica(AstraSitio::Comprobar(L,0)&&L.Taller&&L.Sonido.IsValid()&&AstraTaller::EnMarcha(L)&&L.E.Piel[0].I.Num()>4000,TEXT("Sitio ")+id+TEXT("   geometría y guía sincronizada"));
                if(L.Taller){
                    L.Tocar(TEXT("tutor.pausa"));AstraTaller::Paso(L,0.,999.);
                    Verifica(AstraTaller::Terminado(L),TEXT("Sitio ")+id+TEXT("   secuencia de mandos"));
                    L.Tocar(TEXT("tutor.libre"));
                }
                L.Tocar(TEXT("mol.medida"));
            }
            if(parte==10){
                Verifica(AstraSitio::Comprobar(L,1)&&!L.Taller&&L.E.Piel[0].I.Num()>500,TEXT("Sitio ")+id+TEXT("   control y medida"));
                L.Tocar(TEXT("mol.mapa"));L.Tocar(TEXT("mol.nivel.0"));
            }
            if(parte==15){
                Verifica(AstraSitio::Comprobar(L,2,0)&&L.E.Piel[0].I.Num()>200,TEXT("Sitio ")+id+TEXT("   contorno bajo"));
                L.Tocar(TEXT("mol.nivel.2"));
            }
            if(parte==20){
                Verifica(AstraSitio::Comprobar(L,2,2),TEXT("Sitio ")+id+TEXT("   contorno alto"));
                const FString c=TEXT("fx_")+AstraSitio::Clave(L);
                L.Tocar(TEXT("mol.tratamiento"));
                Verifica(L.Cap().Id==c&&L.Panel.IsEmpty(),TEXT("Sitio ")+id+TEXT("   ruta al tratamiento"));
                L.Tocar(TEXT("lupa_molecula"));L.Tocar(TEXT("tutor.iniciar"));
            }
            if(parte==26){
                Verifica(L.Taller&&AstraSitio::Comprobar(L)&&AstraTaller::EnMarcha(L),TEXT("Sitio ")+id+TEXT("   guía desde la intervención"));
                L.Tocar(TEXT("mol.estudio"));
                Verifica(L.Panel==TEXT("aula.publicacion")&&!L.Taller,TEXT("Sitio ")+id+TEXT("   comparación clínica del mismo caso"));
            }
        }
        if(F==2430)L.Ir(TEXT("curso moleculas"));
        if(F==2441){
            Verifica(L.Auto&&L.RutaActiva==16&&L.Cap().Id==TEXT("p_bronquio")&&L.Menu.Num()==22,TEXT("Recorrido de moléculas   once parejas"));
            L.MoverTiempo(L.Cap().Duracion-.005);L.PararVoz();
        }
        if(F==2451){
            Verifica(L.SigueTaller&&L.Taller&&AstraSitio::Comprobar(L)&&L.Cap().Id==TEXT("p_bronquio"),TEXT("Continuidad de patología a estructura"));
            if(L.Taller){L.Tocar(TEXT("tutor.pausa"));AstraTaller::Paso(L,0.,999.);}
        }
        if(F==2461){
            Verifica(!L.Taller&&!L.Pausa&&L.Cap().Id==TEXT("fx_p_bronquio"),TEXT("Continuidad de estructura a intervención"));
            L.MoverTiempo(L.Cap().Duracion-.005);L.PararVoz();
        }
        if(F==2472){
            Verifica(L.Panel==TEXT("aula.publicacion")&&L.SigueTaller&&L.Taller,TEXT("Continuidad de intervención a estudio"));
            if(L.Taller){L.Tocar(TEXT("tutor.pausa"));AstraTaller::Paso(L,0.,999.);}
        }
        if(F==2483){
            Verifica(!L.Taller&&!L.Pausa&&L.Cap().Id==TEXT("c_embolia"),TEXT("Continuidad de estudio a caso siguiente"));
            L.Ir(TEXT("molecula metformina"));L.Tocar(TEXT("mol.medida"));
        }
        if(F==2516)Foto(TEXT("39_metformina"));
        if(F==2518){L.Tocar(TEXT("mol.abrir.r_concentracion"));}
        if(F==2520){Verifica(L.Cap().Id==TEXT("r_concentracion")&&AstraSitio::Comprobar(L),TEXT("Selector de estructuras   de metformina a tiazidas"));L.Tocar(TEXT("mol.mapa"));}
        if(F==2560)Foto(TEXT("40_mapa_tiazida"));
        if(F==2564){L.Ir(TEXT("curso moleculas"));L.Tocar(TEXT("aula.rutas"));}
        if(F==2573)Foto(TEXT("41_recorrido_molecular"));
        if(F==2580){
            Fin();
        }
        return;
    }
    if(F>=467)return;
    if(!Atlas){Verifica(false,TEXT("Pérdida del atlas"));Fin();return;}
    auto& V=*Atlas;
    auto Ir=[&](const FString& K,double Phi){
        V.Ir(K);
        Verifica(V.Cap().Id==K,TEXT("Selección de ")+K);
        V.MoverTiempo(V.Cap().Duracion*Phi);
    };
    if(F==38){
        Verifica(V.Cap().Id==TEXT("p_aire")&&V.Malla.IsValid()&&V.E.Piel[0].I.Num()>1500,TEXT("Pulmón visible y aislado"));
        Verifica(V.Contratos.Num()==13&&V.TC.Lista.Num()==110,TEXT("13 fichas y 110 piezas de tomografía"));
        int32 Errores=0;
        for(const auto& C:V.Capitulos){
            int64 N=IFileManager::Get().FileSize(*AstraDatos::Ruta(C.Id+TEXT(".pcm")));
            if(N<20||FMath::Abs(N-44100.*C.Duracion)>2.||C.Inicio.Num()!=C.Frases.Num()||!C.Urls.Num())++Errores;
        }
        Verifica(Errores==0,FString::Printf(TEXT("%d capítulos con tiempos, voz y bibliografía"),V.Capitulos.Num()));
        Verifica(V.Sonido.IsValid()&&V.Onda.IsValid(),TEXT("Reproductor de voz creado por Unreal"));
        AudioEnCola=V.Onda.IsValid()?V.Onda->GetAvailableAudioByteCount():0;
    }
    if(F==134)Foto(TEXT("02_respiratorio"));
    if(F==211){
        const int Consumidos=AudioEnCola-(V.Onda.IsValid()?V.Onda->GetAvailableAudioByteCount():0);
        Verifica(V.Sonido.IsValid()&&V.Sonido->IsPlaying()&&Consumidos>100000,FString::Printf(TEXT("Voz consumida por el mezclador  %d bytes"),Consumidos));
        const double SegundoVoz=(V.Audio.Num()-(V.Onda.IsValid()?V.Onda->GetAvailableAudioByteCount():V.Audio.Num()))/44100.;
        Verifica(FMath::Abs(SegundoVoz-V.Tiempo)<.48,FString::Printf(TEXT("Relojes   voz %.3f s   imagen %.3f s"),SegundoVoz,V.Tiempo));
        UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("VozAstra"),FString());
        V.Tocar(TEXT("ficha"));MarcaPrueba=V.Tiempo;
    }
    if(F==219){
        Verifica(V.Panel==TEXT("ficha")&&V.Pausa&&FMath::Abs(V.Tiempo-MarcaPrueba)<.001,TEXT("Pausa de lectura de entradas y salidas"));
        Foto(TEXT("03_ficha"));
    }
    if(F==226){V.Tocar(TEXT("grafo"));V.Tocar(TEXT("variable.hb"),.1);V.Tocar(TEXT("variable.radio"),.29);}
    if(F==261){
        Verifica(V.Panel==TEXT("grafo")&&!V.Pausa&&V.Manual&&V.E.Flujo.Hb<8.&&V.E.Flujo.Radio<.75&&V.E.Flujo.DO2<650&&FMath::Abs(V.Tiempo-MarcaPrueba)<.001,TEXT("Conexiones activas con el relato detenido"));
        Foto(TEXT("04_grafo"));
    }
    if(F==271){V.Tocar(TEXT("inicial"));V.Tocar(TEXT("atras"));V.Tocar(TEXT("tc"));V.Tocar(TEXT("P1"));V.Tocar(TEXT("mascorte"));}
    if(F==284){
        Verifica(V.TC.Plano==1&&V.TC.Textura.IsValid()&&V.TC.Bin.Num()>10000&&V.TC.Mascaras.Num()>10000,TEXT("Reconstrucción y plano coronal"));
        Foto(TEXT("05_tomografia"));
    }
    if(F==286){V.Tocar(TEXT("contexto"));V.Tocar(TEXT("corte"),.38);}
    if(F==290){
        Verifica(V.Panel==TEXT("tc")&&V.TC.Contexto&&FMath::Abs(V.TC.Pos-.38*(V.TC.Limite()-1))<.6,
            TEXT("Contexto y desplazamiento de cortes sin abandonar la TC"));
        V.Tocar(TEXT("contexto"));
    }
    if(F==294){
        V.Tocar(TEXT("atras"));V.Consulta=TEXT("¿Cómo se descubrió el ciclo de Krebs?");V.Tocar(TEXT("buscar"));
        Verifica(V.Coincidencias.Num()>0&&V.Respuesta.Num()>0,TEXT("Recuperación sobre embeddings y grafo de estudios"));
    }
    if(F==304){V.Tocar(TEXT("atras"));Ir(TEXT("eco_latido"),.54);}
    if(F==315){Verifica(V.Foto.IsValid(),TEXT("Ecocardiografía"));Foto(TEXT("06_eco"));}
    if(F==323){Ir(TEXT("rm_mascara"),.4);V.Tocar(TEXT("rm_nivel"),.5);}
    if(F==334){Verifica(V.TexturaRM.IsValid()&&V.CorteRM==50,TEXT("Corte y segmentación de RM"));Foto(TEXT("07_rm"));}
    if(F==341)Ir(TEXT("p_micro"),.31);
    if(F==346)Verifica(V.Foto.IsValid(),TEXT("Micrografía de pulmón humano"));
    if(F>=350&&F<446&&(F-350)%8==0){
        const int K=(F-350)/8;ExplorarAstra(K);
        Informe(FString::Printf(TEXT("Sistema %d   %s   %s"),K,*V.GrupoActual,*V.Cap().Id));
    }
    if(F>=350&&F<446&&(F-350)%8==5){
        Verifica(V.E.Piel[0].I.Num()>0||V.E.Organos.Num()>0||V.Foto.IsValid(),TEXT("Geometría en ")+V.GrupoActual);
    }
    if(F==446)Ir(TEXT("p_incision"),.68);
    if(F==454)Verifica(V.E.Piel[0].I.Num()>800,TEXT("Visualización de la pared torácica"));
    if(F==456){Ir(TEXT("p_microtc"),.68);V.Tocar(TEXT("rm_nivel"),.62);}
    if(F==461){
        Verifica(V.TexturaRM.IsValid()&&V.TexturaRM->GetSizeX()==416&&V.CorteRM==62&&V.E.Piel[0].I.Num()>9000,TEXT("Microtomografía, plano vinculado y malla"));
        Foto(TEXT("10_microtc"));V.Tocar(TEXT("rm_mascara"));
    }
    if(F==465)Verifica(!V.MascaraRM&&V.LeyendaRM.Contains(TEXT("Señal")),TEXT("Señal de control sin contorno"));
    if(F==466)V.Tocar(TEXT("salir"));
}

