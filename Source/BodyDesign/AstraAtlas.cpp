#include "AstraAtlas.h"
#include "AstraOperacion.h"
#include "AstraRed.h"
#include "AstraProteinas.h"
#include "AstraTriplano.h"
#include "AstraPerspectiva.h"
#include "AstraSitio.h"
#include "AstraFormas.h"
#include "AstraRutas.h"
#include "AstraRealidad.h"
#include "AstraTaller.h"
#include "Circulacion.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Widgets/SWidget.h"
#include "Framework/Application/SlateApplication.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Misc/CommandLine.h"
#include "Materials/MaterialInterface.h"

void ACirculacion::ExplorarAstra(int32 Sistema){
    static const TCHAR* Grupo[]={TEXT("n_hueso"),TEXT("m_"),TEXT("c_"),TEXT("p_"),TEXT("v_digestivo"),TEXT("n_nervio"),TEXT("n_ojo"),TEXT("r_"),TEXT("v_reproductor"),TEXT("v_endocrino"),TEXT("v_linfa"),TEXT("n_piel"),TEXT("c_conjunto"),TEXT("p_cirugia")};
    AbreAtlas(Sistema>=0&&Sistema<14?Grupo[Sistema]:TEXT("p_"));
}
void ACirculacion::VerPiezaAstra(int32 Pieza){
    if(Pieza>=0&&Pieza<2248)AbreAtlas(FString::Printf(TEXT("pieza %d"),Pieza));
}
void ACirculacion::PulmonesAstra(){AbreAtlas(TEXT("p_"));}
void ACirculacion::PulsoAtlas(float Dt){
    if(++InicioAtlas==1){
        const TCHAR* Param=FCommandLine::Get();
        DiagnosticoAstra=FParse::Param(Param,TEXT("AstraPruebaLocal"))&&FParse::Param(Param,TEXT("RenderOffscreen"))&&FParse::Param(Param,TEXT("DeterministicAudio"))&&FParse::Param(Param,TEXT("unattended"));
    }
    if(DiagnosticoAstra)VerificarAtlas();
    else if(InicioAtlas==14){
        FString K;
        if(FParse::Value(FCommandLine::Get(),TEXT("Astra="),K))AbreAtlas(K);
        else if(!Atlas&&!Video&&!FParse::Param(FCommandLine::Get(),TEXT("unattended")))AbreAtlas(TEXT("inicio"));
    }
    if(!Atlas)return;
    if(Atlas->Salir){CierraAtlas();return;}
    Atlas->Paso(Dt);
}
void ACirculacion::CierraAtlas(){
    if(Atlas){Atlas->Cerrar();Atlas.Reset();}
    if(Barra)Barra->SetVisibility(EVisibility::SelfHitTestInvisible);
}
void ACirculacion::AbreAtlas(const FString& Seleccion){
    if(Atlas){Atlas->Ir(Seleccion);return;}
    if(!Listo||!GetWorld()||!GetWorld()->GetGameViewport())return;
    // El corte contextual conserva el reloj de la coronaria en pausa. Cerrar()
    // restaura cámara, modos, flujo y visibilidad antes de reanudar PasoAstra.
    const bool DesdeVaso=TiempoAstra>=0&&Coag&&
        (Seleccion==TEXT("corazon arteria")||Seleccion==TEXT("corazon trombo"));
    if(!DesdeVaso)VolverAstra();
    TSharedPtr<FAstraAtlas> Vista=MakeShared<FAstraAtlas>();
    if(!Vista->Abrir(this,Seleccion)){Aviso=TEXT("No se pudo cargar el atlas");return;}
    Atlas=Vista;Aviso.Reset();
    if(DesdeVaso)Coag->SetActorHiddenInGame(true);
    if(Barra)Barra->SetVisibility(EVisibility::Collapsed);
}
FString AstraNormaliza(const FString& X){
    FString S=X.ToLower().TrimStartAndEnd();
    const FString Tildes=TEXT("áéíóúüñ"),Llana=TEXT("aeiouun");
    for(auto& L:S){int32 K;if(Tildes.FindChar(L,K))L=Llana[K];}
    return S;
}
bool FAstraAtlas::Abrir(ACirculacion* Actor,const FString& Clave){
    A=Actor;
    auto J=AstraDatos::Leer(TEXT("atlas.json")); if(!J)return false;
    for(auto& Obj:J->GetArrayField(TEXT("capitulos"))){
        auto O=Obj->AsObject();
        auto Txt=[&](const TCHAR* K){return AstraDatos::Cadena(O,K);};
        FAstraTexto T;
        T.Id=Txt(TEXT("id"));T.Titulo=Txt(TEXT("titulo"));T.Bajada=Txt(TEXT("subtitulo"));
        T.Tipo=Txt(TEXT("tipo"));T.Seccion=Txt(TEXT("seccion"));T.Caso=Txt(TEXT("caso"));T.Grupo=Txt(TEXT("grupo"));
        T.Alteracion=Txt(TEXT("alteracion")); T.Evidencia=Txt(TEXT("evidencia"));
        T.Imagen=Txt(TEXT("imagen"));T.Credito=Txt(TEXT("credito"));T.Duracion=O->GetNumberField(TEXT("duracion"));
        for(auto& H:O->GetArrayField(TEXT("frases")))T.Frases.Add(H->AsString());
        for(auto& H:O->GetArrayField(TEXT("inicio")))T.Inicio.Add(H->AsNumber());
        if(O->HasField(TEXT("via")))for(auto& H:O->GetArrayField(TEXT("via")))T.Via.Add(H->AsNumber());
        if(O->HasField(TEXT("etapas")))for(auto& H:O->GetArrayField(TEXT("etapas")))T.Etapa.Add(int32(H->AsNumber()));
        for(auto& H:O->GetArrayField(TEXT("fuentes"))){
            auto& F=H->AsArray();if(F.Num()>=2){T.Fuentes.Add(F[0]->AsString());T.Urls.Add(F[1]->AsString());}
        }
        if(T.Frases.Num()==0||T.Inicio.Num()!=T.Frases.Num())continue;
        Indice.Add(T.Id,Capitulos.Num());Capitulos.Add(MoveTemp(T));
    }
    if(!Capitulos.Num())return false;
    if(auto Suite=AstraDatos::Leer(TEXT("aula.json"))){
        for(auto& Row:Suite->GetArrayField(TEXT("vinculos"))){
            auto Obj=Row->AsObject();Vinculos.Add(AstraDatos::Cadena(Obj,TEXT("id")),Obj);
        }
        for(auto& Row:Suite->GetArrayField(TEXT("farmacologia"))){
            auto Obj=Row->AsObject();Medicacion.Add(AstraDatos::Cadena(Obj,TEXT("id")),Obj);
        }
    }
    if(auto Tabla=AstraDatos::Leer(TEXT("contratos.json"))){
        for(auto& Row:Tabla->GetArrayField(TEXT("fichas"))){
            auto O=Row->AsObject();Contratos.Add(AstraDatos::Cadena(O,TEXT("grupo")),O);
        }
    }
    TArray<AActor*> Encontrados;
    UGameplayStatics::GetAllActorsWithTag(A,TEXT("camara"),Encontrados);
    if(Encontrados.Num()==0)return false;
    Cam=Cast<ACameraActor>(Encontrados[0]); if(!Cam.IsValid())return false;
    PreCam=Cam->GetActorTransform();PreModo=A->Modo; PreRapidez=A->Rapidez;
    PreGrado=A->Ci.grado;PreIsq=A->Ci.isq>0;PreFC=A->Ci.fc;PreEst=A->Ci.estA;
    A->Modo=0;
    ConfigurarMundo();
    TC.Abrir();
    E.TC=[this](const FString& Key,FVector Dest,double L,uint32 Color){
        if(auto* P=TC.Busca(Key))TC.Dibujar(E,Key,P->Centro,FVector(L/P->Tam.GetMax()),Color,Dest);
    };
    UltimaCapa.Add(-3);
    Pantalla=AstraCreaPantalla(AsShared());
    A->GetWorld()->GetGameViewport()->AddViewportWidgetContent(Pantalla.ToSharedRef(),90);
    FSlateApplication::Get().SetKeyboardFocus(Pantalla,EFocusCause::SetDirectly);
    IgnorarEsc=true;
    if(J->HasField(TEXT("rana"))){
        auto R=J->GetObjectField(TEXT("rana"));
        for(const auto& V:R->GetArrayField(TEXT("normal")))FuerzaRana.Add(V->AsNumber());
        for(const auto& V:R->GetArrayField(TEXT("baja")))DebilRana.Add(V->AsNumber());
    }
    IniciarPrueba();
    Ir(Clave);InicioListo=true;
    return true;
}
void FAstraAtlas::ConfigurarMundo(){
    static const TCHAR* Tipos[]={TEXT("musculo"),TEXT("hueso"),TEXT("arteria"),TEXT("vena"),TEXT("nervio"),TEXT("viscera"),TEXT("union"),TEXT("fascia"),TEXT("reconstruido"),TEXT("piel")};
    for(int32 i=0;i<10;++i){
        auto Comp=[&](const TCHAR* Prefix)->UStaticMeshComponent*{
            TArray<AActor*> Arr;
            UGameplayStatics::GetAllActorsWithTag(A,*FString::Printf(TEXT("%s%d"),Prefix,i),Arr);
            return Arr.Num()?Cast<UStaticMeshComponent>(Arr[0]->GetRootComponent()):nullptr;
        };
        S[i]=Comp(TEXT("s"));G[i]=Comp(TEXT("g"));
        if(S[i].IsValid()){
            FueVisible[i]=S[i]->IsVisible();PrevMats[i].Reset(S[i]->GetMaterial(0));
            Mats[i].Reset(LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Visor/M_%s_m.M_%s_m"),Tipos[i],Tipos[i])));
            if(Mats[i].IsValid())S[i]->SetMaterial(0,Mats[i].Get());
        }
        if(G[i].IsValid()){FueFantasma[i]=G[i]->IsVisible();G[i]->SetVisibility(false);}
    }
    AcabadoMuscular(FibrasActivas);
    auto* B=NewObject<UProceduralMeshComponent>(A);
    B->SetMobility(EComponentMobility::Movable);B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    B->SetCanEverAffectNavigation(false);B->SetCastShadow(true);
    B->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Astra/M_Tejido.M_Tejido")));
    B->SetMaterial(1,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Astra/M_Membrana.M_Membrana")));
    B->RegisterComponent();B->SetWorldTransform(FTransform::Identity);Malla=B;
}
void FAstraAtlas::Cerrar(){
    RegresosCardio.Reset();
    if(Proteinas)FAstraProteinas::Cerrar(*this,false);
    if(Cruce)FAstraTriplano::Cerrar(*this);
    AstraRealidad::Fin(*this);
    FinalizarCaptura();PararVoz();
    if(Malla.IsValid())Malla->DestroyComponent();
    if(Cam.IsValid())Cam->SetActorTransform(PreCam);
    if(A&&A->GetWorld()){
        if(A->GetWorld()->GetGameViewport()&&Pantalla)
            A->GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Pantalla.ToSharedRef());
        A->Modo=PreModo;A->Rapidez=PreRapidez;A->Ci.estA=PreEst;A->Ci.fc=PreFC;
        if(A->Ci.grado!=PreGrado || (A->Ci.isq>0)!=PreIsq) A->Infarto(PreIsq?PreGrado:0.);
        for(int32 i=0;i<10;i++){
            if(S[i].IsValid()){S[i]->SetVisibility(FueVisible[i]);if(PrevMats[i].IsValid())S[i]->SetMaterial(0,PrevMats[i].Get());}
            if(G[i].IsValid())G[i]->SetVisibility(FueFantasma[i]);
        }
    }
    Pantalla.Reset();
    if(FSlateApplication::IsInitialized() && A->GetWorld() && A->GetWorld()->GetGameViewport())
        FSlateApplication::Get().SetAllUserFocusToGameViewport();
}
void FAstraAtlas::PararVoz(){
    RelojSonoro=-1.;
    if(Sonido.IsValid()){Sonido->Stop();Sonido->DestroyComponent();}
    Sonido.Reset();Onda.Reset();
}
void FAstraAtlas::IniciarVoz(){
    PararVoz();
    if(!Voz||Silenciar||Grabador||Audio.IsEmpty()||Pausa||Panel.Len())return;
    const int32 Desde=2*FMath::RoundToInt32(Tiempo*22050.);
    if(!Audio.IsValidIndex(Desde))return;
    Onda.Reset(NewObject<USoundWaveProcedural>(A));
    Onda->SetSampleRate(22050);Onda->NumChannels=1;Onda->Duration=float(Cap().Duracion-Tiempo)+.15f;
    Onda->bLooping=false;Onda->SoundGroup=SOUNDGROUP_Voice;
    Onda->QueueAudio(Audio.GetData()+Desde,Audio.Num()-Desde);
    Sonido.Reset(UGameplayStatics::CreateSound2D(A,Onda.Get(),1.f,1.f,0.f,nullptr,false,false));
    if(Sonido.IsValid()){Sonido->bIsUISound=true;Sonido->Play();}
}
void FAstraAtlas::CambiarPausa(){
    RelojSonoro=-1.;
    Pausa=!Pausa;
    if(Sonido.IsValid())Sonido->SetPaused(Pausa||Panel.Len()>0);
    else if(!Pausa)IniciarVoz();
}
void FAstraAtlas::MoverTiempo(double Ahi){
    Tiempo=FMath::Clamp(Ahi,0.,Cap().Duracion-.05);
    IniciarVoz();
}
void FAstraAtlas::PrepararMenu(){
    if(AstraRutas::Preparar(*this))return;
    Menu.Reset();Desplazamiento=0;
    for(int32 i=0;i<Capitulos.Num();i++){
        auto& C=Capitulos[i];
        if(C.Grupo==GrupoActual&&C.Seccion==SeccionActual)Menu.Add(i);
    }
    int32 P=Menu.Find(Actual);if(P!=INDEX_NONE)Desplazamiento=FMath::Max(0,P-7);
}
void FAstraAtlas::Ver(int32 K,double Desde){
    if(!Capitulos.IsValidIndex(K))return;
    if(Operacion&&Capitulos[K].Seccion!=TEXT("bypass"))Operacion->MaterialNormal(*this);
    if(Proteinas)FAstraProteinas::Cerrar(*this,false);
    if(Cruce)FAstraTriplano::Cerrar(*this);
    if(Vista)AstraPerspectiva::Cerrar(*this,false);
    if(Inventario)MandoPieza(TEXT("formas.descartar"));
    AstraRealidad::Fin(*this);
    AstraTaller::Cerrar(*this);
    if(InicioListo&&K!=Actual&&!Grabador){
        Historial.Emplace(Actual,Tiempo);RegistroContexto.Add(Contexto);
        if(Historial.Num()>72){Historial.RemoveAt(0);RegistroContexto.RemoveAt(0);}
    }
    if(Capitulos[K].Seccion==TEXT("patologias")&&K!=Actual&&Panel!=TEXT("grafo")){
        Manual=false;ClaveForzada.Reset();
    }
    PararVoz();Panel.Reset();Estado.Reset();Pausa=false;Restaurando=false;Actual=K;
    Evidencia.Reset();ContextoPrevio.Reset();Mapa.Iniciar(*this);PaginaRelacion=0;RelojMesa=-1.;SondaPH=-1.;CompararPH=true;
    if(Cap().Seccion==TEXT("normal"))Contexto=Cap().Id;
    else if(auto* F=Vinculos.Find(Cap().Id)){
        if(!(*F)->GetArrayField(TEXT("origenes")).ContainsByPredicate([this](const auto& I){return I->AsString()==Contexto;}))
            Contexto=AstraDatos::Cadena(*F,TEXT("funcion"));
    }
    SeccionActual=Cap().Seccion;GrupoActual=Cap().Grupo;Tiempo=Desde;PrepararMenu();
    Zoom=1.;Giro=Elevacion=0.;MoverFoto=FVector2D::ZeroVector;Alfa=Grabador?0.:.4;DistActual=0;
    Audio.Reset();Traza.Reset();Capas.Reset();PasoSangre=0.;CorteRM=-1;MascaraRM=true;
    TexturaRM.Reset();PincelRM.SetResourceObject(nullptr);LeyendaRM.Reset();
    if((Cap().Id==TEXT("p_aire")&&!Grabador)||Cap().Id==TEXT("p_presion"))Capas.Add(TEXT("corazon"),false);
    if(Cap().Id!=TEXT("by_inicio")&&(!Grabador||Cap().Id==TEXT("p_oido")))FFileHelper::LoadFileToArray(Audio,*AstraDatos::Ruta(Cap().Id+TEXT(".pcm")));
    if(!Manual){Base=AstraVital::FAjuste();Sistema=AstraVital::FSistema();Deuda=0;}
    CargarImagen(Cap().Imagen);
    if(Cap().Id==TEXT("p_tc"))TC.Eligir(0);
    if(Cap().Id==TEXT("r_tc"))TC.Eligir(TC.PorId.FindRef(TEXT("kidney_left")));
    if(Operacion&&Cap().Seccion==TEXT("bypass"))Operacion->Preparar(*this);
    IniciarVoz();
}
void FAstraAtlas::CargarImagen(const FString& Key){
    if(Key==IdFoto)return;
    Foto.Reset();IdFoto=Key;PincelFoto.SetResourceObject(nullptr);
    if(Key.IsEmpty())return;
    TArray<uint8> Imp;
    if(FFileHelper::LoadFileToArray(Imp,*AstraDatos::Ruta(TEXT("placas/")+Key+(Key==TEXT("soleo")?TEXT(".png"):TEXT(".jpg"))))){
        // Las láminas en gris pueden llegar a Slate como un solo canal rojo.
        // Conservamos el original tal cual y replicamos su gris en la textura de presentación.
        if(Key==TEXT("ringer1883")){
            FImage imagen;
            if(FImageUtils::DecompressImage(Imp.GetData(),Imp.Num(),imagen)){
                imagen.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
                Foto.Reset(FImageUtils::CreateTexture2DFromImage(imagen));
            }
        }else Foto.Reset(FImageUtils::ImportBufferAsTexture2D(Imp));
        if(Foto.IsValid()){PincelFoto.SetResourceObject(Foto.Get());PincelFoto.DrawAs=ESlateBrushDrawType::Image;}
    }
}
void FAstraAtlas::Ir(const FString& Clave){
    if(FAstraOperacion::Abrir(*this,Clave))return;
    FString K=AstraNormaliza(Clave);const FString Original=K;
    if(K==TEXT("red")||K.StartsWith(TEXT("red "))){
        if(!InicioListo)Ver(0);
        FAstraCaminos::Abrir(*this,Clave.TrimStartAndEnd().Mid(3).TrimStartAndEnd());return;
    }
    if(FAstraProteinas::Comando(*this,K))return;
    if(FAstraTriplano::Comando(*this,K))return;
    if(AstraPerspectiva::Comando(*this,K))return;
    if(AstraRealidad::Atajo(*this,K))return;
    if(K==TEXT("dos modelos")||K==TEXT("taller formas")||K==TEXT("guia de formas")){
        if(auto* Id=Indice.Find(TEXT("p_organo"))){
            Ver(*Id);Tocar(TEXT("formas.ir.2242"));Tocar(TEXT("tutor.iniciar"));return;
        }
    }
    if(AstraSitio::Atajo(*this,Clave))return;
    if(AstraFormas::Atajo(*this,Clave))return;
    if(AstraRutas::Abrir(*this,K))return;
    for(const TCHAR* Nombre:{TEXT("pieza"),TEXT("piezas"),TEXT("inventario"),TEXT("bim")}){
        if(K==Nombre||K.StartsWith(FString(Nombre)+TEXT(" "))){
            if(!InicioListo)Ver(0);
            AbrirPiezas(Clave.TrimStartAndEnd().Mid(FCString::Strlen(Nombre)).TrimStartAndEnd());
            return;
        }
    }
    static const TMap<FString,FString> Alias={
        {TEXT("pulmon"),TEXT("p_aire")},{TEXT("pulmones"),TEXT("p_aire")},{TEXT("respiratorio"),TEXT("p_aire")},
        {TEXT("corazon"),TEXT("c_venas")},{TEXT("circulacion"),TEXT("c_venas")},{TEXT("sangre"),TEXT("p_hematie")},
        {TEXT("musculo"),TEXT("m_pierna")},{TEXT("musculos"),TEXT("m_pierna")},{TEXT("krebs"),TEXT("k_matriz")},
        {TEXT("rinon"),TEXT("r_filtro")},{TEXT("rinones"),TEXT("r_filtro")},{TEXT("bronquitis"),TEXT("p_virus")},
        {TEXT("alveolos"),TEXT("p_saco")},{TEXT("coagulo"),TEXT("c_isquemia")},{TEXT("infarto"),TEXT("c_isquemia")},{TEXT("rana"),TEXT("p_rana")},
        {TEXT("microtomografia"),TEXT("p_microtc")},{TEXT("microtc"),TEXT("p_microtc")},{TEXT("microscopio"),TEXT("p_micro")},{TEXT("operacion"),TEXT("p_cirugia")},{TEXT("cirugia"),TEXT("p_cirugia")},
        {TEXT("conexiones"),TEXT("c_conjunto")},{TEXT("integracion"),TEXT("c_conjunto")},{TEXT("entrega"),TEXT("c_reserva")},
        {TEXT("grafo"),TEXT("p_aire")},{TEXT("tc"),TEXT("p_tc")},{TEXT("rayos x"),TEXT("p_rx")},
        {TEXT("pleura"),TEXT("p_pleura")},{TEXT("ecografia pulmonar"),TEXT("p_pleura")},{TEXT("derrame"),TEXT("p_pleura")},
        {TEXT("ecografia"),TEXT("eco_latido")},{TEXT("eco"),TEXT("eco_latido")},{TEXT("ultrasonido"),TEXT("eco_pared")},
        {TEXT("resonancia"),TEXT("rm_volumen")},{TEXT("rm"),TEXT("rm_volumen")},{TEXT("resonancia magnetica"),TEXT("rm_volumen")},
        {TEXT("ciclo de krebs"),TEXT("k_matriz")},{TEXT("oxigeno"),TEXT("p_aire")},{TEXT("hemoglobina"),TEXT("p_hematie")},
        {TEXT("patologias"),TEXT("p_virus")},{TEXT("auscultacion"),TEXT("p_oido")},{TEXT("coronarias"),TEXT("c_coronarias")},
        {TEXT("piel"),TEXT("n_piel_barrera")},{TEXT("cerebro"),TEXT("n_nervio_corteza")},{TEXT("hueso"),TEXT("n_hueso_cadera")},
        {TEXT("huesos"),TEXT("n_hueso_cadera")},{TEXT("ojo"),TEXT("n_ojo_capas")},{TEXT("vision"),TEXT("n_ojo_capas")},
        {TEXT("sistema nervioso"),TEXT("n_nervio_corteza")},{TEXT("nervioso"),TEXT("n_nervio_corteza")},{TEXT("digestivo"),TEXT("v_digestivo_ruta")},
        {TEXT("endocrino"),TEXT("v_endocrino_tiroides")},{TEXT("linfatico"),TEXT("v_linfa_flujo")},{TEXT("reproductor"),TEXT("v_reproductor_testiculo")},
        {TEXT("mapa"),TEXT("p_micro")},{TEXT("mapa pulmonar"),TEXT("p_micro")},{TEXT("mapa muscular"),TEXT("m_paso")},{TEXT("mapa cardiaco"),TEXT("c_calcio")},{TEXT("mapa renal"),TEXT("r_barrera")},
        {TEXT("capilar"),TEXT("m_paso")},{TEXT("nutrientes"),TEXT("m_paso")},{TEXT("glucosa"),TEXT("m_paso")},{TEXT("glut4"),TEXT("k_glut")},{TEXT("glut 4"),TEXT("k_glut")},
        {TEXT("soleo"),TEXT("m_fdg")},{TEXT("pet muscular"),TEXT("m_fdg")},{TEXT("fdg"),TEXT("m_fdg")},{TEXT("fibrina"),TEXT("c_fibrina")},{TEXT("trombina"),TEXT("c_fibrina")},
        {TEXT("plegamiento"),TEXT("k_pliegue")},{TEXT("proteina"),TEXT("k_pliegue")},{TEXT("proteinas"),TEXT("k_pliegue")},{TEXT("desnaturalizacion"),TEXT("k_pliegue")},{TEXT("calor"),TEXT("k_pliegue")},
        {TEXT("ph"),TEXT("v_digestivo_ph")},{TEXT("estomago"),TEXT("v_digestivo_acido")},{TEXT("acidez"),TEXT("v_digestivo_acido")},{TEXT("reflujo"),TEXT("v_digestivo_reflujo")},{TEXT("omeprazol"),TEXT("v_digestivo_reflujo")},
        {TEXT("metabolismo"),TEXT("k_matriz")},{TEXT("atp sintasa"),TEXT("k_sintasa")},{TEXT("rotor"),TEXT("k_sintasa")},{TEXT("sintasa"),TEXT("k_sintasa")},
        {TEXT("atlas"),TEXT("p_aire")},{TEXT("documental"),TEXT("p_aire")}
    };
    if(auto* T=Alias.Find(K))K=*T;
    static const TMap<FString,TPair<FString,FString>> Directos={
        {TEXT("estudios"),{TEXT("fx_p_bronquio"),TEXT("aula.publicacion")}},
        {TEXT("estudio clinico"),{TEXT("fx_p_bronquio"),TEXT("aula.publicacion")}},
        {TEXT("ensayo"),{TEXT("fx_p_bronquio"),TEXT("aula.publicacion")}},
        {TEXT("farmacologia"),{TEXT("v_digestivo_reflujo"),TEXT("aula.farmaco")}},
        {TEXT("carina"),{TEXT("p_ramas"),TEXT("lupa_arbol")}},
        {TEXT("arbol bronquial"),{TEXT("p_ramas"),TEXT("lupa_arbol")}},
        {TEXT("bronquios tc"),{TEXT("p_ramas"),TEXT("lupa_arbol")}},
        {TEXT("medir aire"),{TEXT("p_presion"),TEXT("lupa_aire")}},
        {TEXT("fluidos"),{TEXT("p_presion"),TEXT("lupa_fisica")}},
        {TEXT("cine rm"),{TEXT("c_resonancia"),TEXT("lupa_cardio")}},
        {TEXT("medir corazon"),{TEXT("c_resonancia"),TEXT("lupa_cardio")}},
        {TEXT("medir musculo"),{TEXT("m_bandas"),TEXT("lupa_musculo")}},
        {TEXT("medir rinon"),{TEXT("r_podocitos"),TEXT("lupa_renal")}},
        {TEXT("instrumentos"),{TEXT("p_micro"),TEXT("aula.analisis")}},
        {TEXT("biofisica"),{TEXT("p_presion"),TEXT("aula.fisica")}},
        {TEXT("biologia experimental"),{TEXT("k_sintasa"),TEXT("aula.experimento")}}
    };
    if(auto* D=Directos.Find(K)){
        if(auto* J=Indice.Find(D->Key)){Ver(*J);Tocar(D->Value);return;}
    }
    for(int32 i=0;i<Capitulos.Num();++i)if(Capitulos[i].Id==K||Capitulos[i].Id.StartsWith(K)){
        Ver(i);if(Original==TEXT("atlas"))Tocar(TEXT("indice"));if(Original==TEXT("grafo"))Tocar(TEXT("grafo"));return;
    }
    Ver(0);Consulta=Clave;Tocar(TEXT("buscar"));Consultar(Clave);
}


