#include "AstraProteinas.h"
#include "AstraOperacion.h"
#include "AstraTriplano.h"
#include "AstraAtlas.h"
#include "AstraPaseos.h"
#include "AstraTaller.h"
#include "Circulacion.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "ImageUtils.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"
#include "HAL/PlatformProcess.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

#if !UE_BUILD_SHIPPING
bool AstraFilmar45(FAstraAtlas& a,double instante);
struct FAstraGrabador {
    struct FPlano {FString Key,Panel,Nombre,Taller,Paseo,Narracion,Marcas,EstadoPrevio; double Frac=0,Fin=0,Muestra=0;bool Pelicula=false,Limpio=false;};
    TArray<FPlano> Planos;int32 Actual=-1,Espera=14,Cuadro=0,Total=0,FPS=24;
    int32 CuadroDeEnlace=INDEX_NONE;
    bool Ocupado=false,Fin=false; FString Carpeta,Ffmpeg;
    void *Entrada=nullptr,*Salida=nullptr;FProcHandle Proceso;
    FDelegateHandle Evento;
    bool FinToma(){
        if(Salida){
            FPlatformProcess::ClosePipe(nullptr,Salida);
            if(!Proceso.IsValid()){FPlatformProcess::ClosePipe(Entrada,nullptr);Salida=Entrada=nullptr;return false;}
            FPlatformProcess::WaitForProc(Proceso);int32 R=-1;FPlatformProcess::GetProcReturnCode(Proceso,&R);
            FPlatformProcess::ClosePipe(Entrada,nullptr);FPlatformProcess::CloseProc(Proceso);
            UE_LOG(LogTemp,Display,TEXT("ASTRA CIERRE %d fotogramas, ffmpeg %d"),Cuadro,R);Salida=Entrada=nullptr;
            return R==0;
        }
        return true;
    }
    ~FAstraGrabador(){FinToma();}
};
void FAstraAtlas::IniciarPrueba(){
    FString Ruta;
    if(!FParse::Value(FCommandLine::Get(),TEXT("AstraLista="),Ruta))return;
    FString S0;TSharedPtr<FJsonObject> J;
    if(!FFileHelper::LoadFileToString(S0,*Ruta)||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S0),J))return;
    Grabador=MakeShared<FAstraGrabador>();auto& B=*Grabador;
    B.Carpeta=J->GetStringField(TEXT("carpeta"));B.Ffmpeg=AstraDatos::Cadena(J,TEXT("ffmpeg"));
    B.FPS=FMath::Clamp(J->GetIntegerField(TEXT("fps")),10,60);
    IFileManager::Get().MakeDirectory(*B.Carpeta,true);
    for(auto& Jp:J->GetArrayField(TEXT("planos"))){
        auto Z=Jp->AsObject();auto& Q=B.Planos.AddDefaulted_GetRef();
        Q.Key=AstraDatos::Cadena(Z,TEXT("id"));Q.Panel=AstraDatos::Cadena(Z,TEXT("panel"));
        // Cada portada viaja con el guion de captura. El catálogo interactivo conserva su numeración.
        if(Q.Key.StartsWith(TEXT("acto_"))&&!Indice.Contains(Q.Key)&&Z->HasField(TEXT("acto"))){
            auto O=Z->GetObjectField(TEXT("acto"));
            auto Texto=[&](const TCHAR* K){return AstraDatos::Cadena(O,K);};
            FAstraTexto T;
            T.Id=Q.Key;T.Titulo=Texto(TEXT("primera"));T.Bajada=Texto(TEXT("segunda"));
            T.Grupo=Texto(TEXT("grupo"));T.Alteracion=Texto(TEXT("modelo"));T.Tipo=Texto(TEXT("subtitulo"));
            T.Credito=Texto(TEXT("credito"));T.Seccion=TEXT("cine");T.Duracion=O->GetNumberField(TEXT("duracion"));
            for(auto& H:O->GetArrayField(TEXT("frases")))T.Frases.Add(H->AsString());
            for(auto& H:O->GetArrayField(TEXT("inicio")))T.Inicio.Add(H->AsNumber());
            if(T.Frases.Num()&&T.Inicio.Num()==T.Frases.Num()&&T.Duracion>0.){
                Indice.Add(Q.Key,Capitulos.Num());Capitulos.Add(MoveTemp(T));
            }
        }
        if(Q.Key.StartsWith(TEXT("by_")))FAstraOperacion::Cargar(*this);
        Q.Paseo=AstraDatos::Cadena(Z,TEXT("paseo"));
        Q.Nombre=AstraDatos::Cadena(Z,TEXT("nombre"),Q.Key);
        Q.EstadoPrevio=AstraDatos::Cadena(Z,TEXT("estado_previo"));
        if(!Q.EstadoPrevio.IsEmpty()){
            bool valido=false;
#if WITH_EDITOR
            valido=(Q.Key==TEXT("by_encuentro")&&Q.EstadoPrevio==TEXT("sutura_completa"))||
                   (Q.Key==TEXT("by_union")&&Q.EstadoPrevio==TEXT("luz_abierta"))||
                   (Q.Key==TEXT("by_incision")&&Q.EstadoPrevio==TEXT("seguir_incision"));
#endif
            if(!valido){
                UE_LOG(LogTemp,Error,TEXT("ASTRA Estado anterior incompatible con %s"),*Q.Key);
                B.Fin=true;FPlatformMisc::RequestExit(false);return;
            }
        }
        Q.Narracion=AstraDatos::Cadena(Z,TEXT("narracion"));
        Q.Marcas=AstraDatos::Cadena(Z,TEXT("marcas"));
        Q.Taller=AstraDatos::Cadena(Z,TEXT("taller"));if(Q.Taller.Len())Q.Key=AstraDatos::Cadena(Z,TEXT("base"),Q.Key);Z->TryGetNumberField(TEXT("muestra"),Q.Muestra);
        Q.Frac=Z->GetNumberField(TEXT("f"));Q.Pelicula=Z->GetBoolField(TEXT("video"));
        Q.Limpio=Z->GetBoolField(TEXT("cine"));Z->TryGetNumberField(TEXT("fin"),Q.Fin);
    }
    B.Evento=A->GetWorld()->GetGameViewport()->OnScreenshotCaptured().AddSP(AsShared(),&FAstraAtlas::Capturar);
    FApp::SetUseFixedTimeStep(true);FApp::SetFixedDeltaTime(1./B.FPS);
    if(auto PC=A->GetWorld()->GetFirstPlayerController())PC->bShowMouseCursor=false;
    UE_LOG(LogTemp,Display,TEXT("ASTRA Captura nativa de %d tomas"),B.Planos.Num());
}
void FAstraAtlas::Ensayar(double Dt){
    auto& B=*Grabador;
    if(B.Ocupado||B.Fin)return;
    if(B.Actual<0||B.Cuadro>=B.Total){
        if(!B.FinToma()){
            UE_LOG(LogTemp,Error,TEXT("ASTRA El codificador no completó la toma %d"),B.Actual);
            B.Fin=true;FPlatformMisc::RequestExit(false);return;
        }
        ++B.Actual;
        if(B.Actual>=B.Planos.Num()){
            B.Fin=true;
            FFileHelper::SaveStringToFile(TEXT("OK"),*(B.Carpeta/TEXT("terminado.txt")));
            UE_LOG(LogTemp,Display,TEXT("ASTRA PRUEBA COMPLETA"));
            UKismetSystemLibrary::QuitGame(A,nullptr,EQuitPreference::Quit,true);
            return;
        }
        auto& Q=B.Planos[B.Actual];
        if(!Indice.Contains(Q.Key)){
            UE_LOG(LogTemp,Error,TEXT("ASTRA No existe toma %s"),*Q.Key);
            B.Total=0;return;
        }
        Ver(Indice[Q.Key]);VistaLimpia=Q.Limpio;
        B.CuadroDeEnlace=INDEX_NONE;
#if WITH_EDITOR
        E.Retoma=Q.EstadoPrevio==TEXT("sutura_completa")?FAstraDibujo::ERetoma::SuturaCompleta:
            Q.EstadoPrevio==TEXT("luz_abierta")?FAstraDibujo::ERetoma::LuzAbierta:FAstraDibujo::ERetoma::Ninguna;
        if(!Q.EstadoPrevio.IsEmpty())UE_LOG(LogTemp,Display,TEXT("ASTRA RETOMA %s %s"),*Q.Nombre,*Q.EstadoPrevio);
#endif
        if(Q.Panel.StartsWith(TEXT("consulta="))){Consulta=Q.Panel.Mid(9);Tocar(TEXT("buscar"));}
        else if(Q.Panel.Len()){
            TArray<FString> Acciones;Q.Panel.ParseIntoArray(Acciones,TEXT("|"));
            for(auto& Accion:Acciones)Tocar(Accion);
        }
        if(Q.Taller.Len()&&!AstraTaller::Iniciar(*this,Q.Taller)){
            UE_LOG(LogTemp,Error,TEXT("ASTRA No existe guía %s"),*Q.Taller);
            B.Total=0;return;
        }
        Tiempo=Cap().Duracion*Q.Frac;
        B.Espera=B.Actual==0?28:Q.Paseo==TEXT("sintesis_diagnostico")?16:Q.Pelicula?8:6;B.Cuadro=0;
        B.Total=Q.Pelicula?FMath::Max(1,FMath::RoundToInt32((Q.Fin>0?Q.Fin:Cap().Duracion-Tiempo)*B.FPS)):1;
        UE_LOG(LogTemp,Display,TEXT("ASTRA PLANO %s  %d/%d   %d f"),*Q.Nombre,B.Actual+1,B.Planos.Num(),B.Total);
    }
    const auto& Toma=B.Planos[B.Actual];
    const double Instante=Toma.Muestra+double(B.Cuadro)/B.FPS;
    if(Toma.Paseo.Len()&&!(Toma.Paseo==TEXT("campo45")?AstraFilmar45(*this,Instante):Toma.Paseo.StartsWith(TEXT("proteina_"))?
        FAstraProteinas::Filmar(*this,Toma.Paseo,Instante):Toma.Paseo.StartsWith(TEXT("corte_"))?
        FAstraTriplano::Filmar(*this,Toma.Paseo,Instante):AstraPaseos::Filmar(*this,Toma.Paseo,Instante))){
        UE_LOG(LogTemp,Error,TEXT("ASTRA Guía no disponible %s"),*Toma.Paseo);
        B.Total=0;return;
    }
#if WITH_EDITOR
    // Solo en un lote de captura. El primer material puede tardar más que
    // los cuadros de precalentamiento cuando el atlas se abre con caché fría.
    if(B.Actual==0&&B.Espera==4)FAssetCompilingManager::Get().FinishAllCompilation();
#endif
    if(B.Espera>0){B.Espera--;return;}
    if(Toma.EstadoPrevio==TEXT("seguir_incision")){
        // Usar el mismo evento de la operación. El corte se sitúa en el primer
        // fotograma que lo alcanza y la pista continúa en la frase de la gota.
        auto invalidar=[&](){
            UE_LOG(LogTemp,Error,TEXT("ASTRA Enlace de incisión inválido en %d"),B.Cuadro);
            B.Fin=true;FPlatformMisc::RequestExit(false);
        };
        if(!Operacion||Toma.Frac!=0.||!Toma.Pelicula||Toma.Taller.Len()||Toma.Paseo.Len()||B.FPS<=0){invalidar();return;}
        if(B.CuadroDeEnlace==INDEX_NONE){
            if(Cap().Id!=TEXT("by_incision")||!Cap().Inicio.IsValidIndex(2)){invalidar();return;}
            Operacion->Auto=true;
            Tiempo=double(B.Cuadro)/B.FPS;
            if(Tiempo>=Cap().Inicio[2]){
                if(!Operacion->EntrarDesdeLaGota(*this,Tiempo-1./B.FPS)){invalidar();return;}
                B.CuadroDeEnlace=B.Cuadro;VistaLimpia=Toma.Limpio;
                UE_LOG(LogTemp,Display,TEXT("ASTRA ENLACE INCISION cuadro=%d t=%.6f"),B.Cuadro,Tiempo);
            }
        }
        if(B.CuadroDeEnlace!=INDEX_NONE){
            if(!Operacion->SeguimosIncision||Cap().Id!=TEXT("by_borde")||!Cap().Inicio.IsValidIndex(3)){invalidar();return;}
            Tiempo=Cap().Inicio[3]+double(B.Cuadro-B.CuadroDeEnlace)/B.FPS;
            if(Tiempo>=Cap().Duracion){invalidar();return;}
        }
    }else{
        Tiempo=Cap().Duracion*Toma.Frac;
        if(Toma.Taller.Len())AstraTaller::Paso(*this,0.,Toma.Muestra+double(B.Cuadro)/B.FPS);
        else Tiempo+=double(B.Cuadro)/B.FPS;
    }
    B.Ocupado=true;FScreenshotRequest::RequestScreenshot(true);
}
void FAstraAtlas::Capturar(int32 W,int32 H,const TArray<FColor>& Pix){
    if(!Grabador||!Grabador->Ocupado)return;
    auto& B=*Grabador;auto& Q=B.Planos[B.Actual];
    if(Q.Pelicula){
        if(!B.Salida){
            // Sonido monofónico de 24 kHz y capítulos en la misma pasada. El
            // editor emite imágenes a la tubería sin guardar fotogramas sueltos.
            FString mezcla;
            const bool conVoz=!Q.Narracion.IsEmpty()||!Q.Marcas.IsEmpty();
            if(conVoz){
                const auto valida=[](const FString& ruta,const TCHAR* sufijo){
                    return !FPaths::IsRelative(ruta)&&ruta.EndsWith(sufijo)&&!ruta.Contains(TEXT("\""))
                        &&!ruta.Contains(TEXT("\n"))&&!ruta.Contains(TEXT("\r"))&&FPaths::FileExists(ruta);
                };
                if(B.FPS!=24||!valida(Q.Narracion,TEXT(".s16le"))||!valida(Q.Marcas,TEXT(".ffmetadata"))
                    ||IFileManager::Get().FileSize(*Q.Narracion)!=int64(B.Total)*2000){
                    UE_LOG(LogTemp,Error,TEXT("ASTRA La voz o los capítulos no corresponden a %s"),*Q.Nombre);
                    B.Fin=true;FPlatformMisc::RequestExit(false);return;
                }
                mezcla=FString::Printf(TEXT("-f s16le -ar 24000 -ac 1 -i \"%s\" -f ffmetadata -i \"%s\" ")
                    TEXT("-map 0:v:0 -map 1:a:0 -map_metadata 2 -map_chapters 2 ")
                    TEXT("-c:a aac -b:a 112k -threads:a 1 -ar 24000 -ac 1 -metadata:s:a:0 language=spa -metadata:s:v:0 language=spa ")
                    TEXT("-video_track_timescale 24000 -movie_timescale 24000 "),*Q.Narracion,*Q.Marcas);
            }
            // A 24 fps, la base MP4 predeterminada redondea el último cuadro en las tomas sin voz.
            if(!conVoz&&B.FPS==24)mezcla=TEXT("-video_track_timescale 24000 -movie_timescale 24000 ");
            if(!FPlatformProcess::CreatePipe(B.Entrada,B.Salida,true)){
                UE_LOG(LogTemp,Error,TEXT("ASTRA No se pudo abrir la tubería de vídeo"));
                B.Fin=true;FPlatformMisc::RequestExit(false);return;
            }
            const FString Args=FString::Printf(TEXT("%s -hide_banner -loglevel error -f rawvideo -pix_fmt bgra -s %dx%d -r %d -i - %s-threads:v 3 -c:v libx264 -preset veryfast -crf 16 -pix_fmt yuv420p -movflags +faststart \"%s/%s.mp4\""),conVoz?TEXT("-n"):TEXT("-y"),W,H,B.FPS,*mezcla,*B.Carpeta,*Q.Nombre);
            B.Proceso=FPlatformProcess::CreateProc(*B.Ffmpeg,*Args,false,true,true,nullptr,-1,nullptr,nullptr,B.Entrada);
            if(!B.Proceso.IsValid()){UE_LOG(LogTemp,Error,TEXT("ASTRA ffmpeg inválido"));B.Fin=true;FPlatformMisc::RequestExit(false);return;}
        }
        const uint8* D=reinterpret_cast<const uint8*>(Pix.GetData());int32 k=0,N=Pix.Num()*4;
        while(k<N){
            int32 Bytes=0;
            if(!FPlatformProcess::WritePipe(B.Salida,D+k,FMath::Min(N-k,1<<20),&Bytes)||Bytes<=0){
                UE_LOG(LogTemp,Error,TEXT("ASTRA Interrupción al exportar vídeo"));B.Fin=true;FPlatformMisc::RequestExit(false);return;
            }
            k+=Bytes;
        }
    }else{
        TArray<FColor> Buffer=Pix;
        for(auto& Pixel:Buffer)Pixel.A=255;
        TArray64<uint8> Png;
        FImageUtils::PNGCompressImageArray(W,H,Buffer,Png);
        FFileHelper::SaveArrayToFile(Png,*(B.Carpeta/(Q.Nombre+TEXT(".png"))));
    }
    if(B.Cuadro%120==0){
        const auto& P=E.Flujo;
        const FString Dato=FString::Printf(TEXT("%s,%d,%d,%.4f,%d,%d,%d,%.4f,%.3f,%.3f,%.2f,%.2f\n"),*Q.Nombre,B.Cuadro,B.Total,Tiempo,E.Frase,E.Piel[0].I.Num()/3,E.Organos.Num(),P.Volumen,P.Frecuencia,P.Gasto,P.DO2,P.Filtrado);
        FFileHelper::SaveStringToFile(Dato,*(B.Carpeta/TEXT("registro.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
    }
    ++B.Cuadro;B.Ocupado=false;
}
void FAstraAtlas::FinalizarCaptura(){
    if(Grabador){
        if(A->GetWorld()&&A->GetWorld()->GetGameViewport())A->GetWorld()->GetGameViewport()->OnScreenshotCaptured().Remove(Grabador->Evento);
        Grabador.Reset();
    }
}
#else
// El ejecutable de escritorio no incluye el codificador ni lee planes externos.
// Esta señal reproduce la cámara de cine durante la comprobación local de la pared.
// El banco de pruebas elige las vistas, el reloj y los nombres de archivo.
struct FAstraGrabador {};
void FAstraAtlas::IniciarPrueba(){
    const auto* cli=FCommandLine::Get();
    if(FParse::Param(cli,TEXT("PuenteMuestrasPared"))&&FParse::Param(cli,TEXT("AstraPruebaPuente"))
        &&FParse::Param(cli,TEXT("AstraPruebaLocal"))&&FParse::Param(cli,TEXT("RenderOffscreen"))
        &&FParse::Param(cli,TEXT("DeterministicAudio"))&&FParse::Param(cli,TEXT("unattended"))){
        Grabador=MakeShared<FAstraGrabador>();
    }
}
void FAstraAtlas::Ensayar(double Dt){}
void FAstraAtlas::Capturar(int32 W,int32 H,const TArray<FColor>& Pix){}
void FAstraAtlas::FinalizarCaptura(){Grabador.Reset();}
#endif
