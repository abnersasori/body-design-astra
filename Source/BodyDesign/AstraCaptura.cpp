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

#if !UE_BUILD_SHIPPING
struct FAstraGrabador {
    struct FPlano {FString Key,Panel,Nombre,Taller,Paseo; double Frac=0,Fin=0,Muestra=0;bool Pelicula=false,Limpio=false;};
    TArray<FPlano> Planos;int32 Actual=-1,Espera=14,Cuadro=0,Total=0,FPS=24;
    bool Ocupado=false,Fin=false; FString Carpeta,Ffmpeg;
    void *Entrada=nullptr,*Salida=nullptr;FProcHandle Proceso;
    FDelegateHandle Evento;
    void FinToma(){
        if(Salida){
            FPlatformProcess::ClosePipe(nullptr,Salida);
            FPlatformProcess::WaitForProc(Proceso);int32 R=0;FPlatformProcess::GetProcReturnCode(Proceso,&R);
            FPlatformProcess::ClosePipe(Entrada,nullptr);FPlatformProcess::CloseProc(Proceso);
            UE_LOG(LogTemp,Display,TEXT("ASTRA CIERRE %d fotogramas, ffmpeg %d"),Cuadro,R);Salida=Entrada=nullptr;
        }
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
        B.FinToma();++B.Actual;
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
    if(Toma.Paseo.Len()&&!(Toma.Paseo.StartsWith(TEXT("proteina_"))?
        FAstraProteinas::Filmar(*this,Toma.Paseo,Instante):Toma.Paseo.StartsWith(TEXT("corte_"))?
        FAstraTriplano::Filmar(*this,Toma.Paseo,Instante):AstraPaseos::Filmar(*this,Toma.Paseo,Instante))){
        UE_LOG(LogTemp,Error,TEXT("ASTRA Guía no disponible %s"),*Toma.Paseo);
        B.Total=0;return;
    }
    if(B.Espera>0){B.Espera--;return;}
    Tiempo=Cap().Duracion*Toma.Frac;
    if(Toma.Taller.Len())AstraTaller::Paso(*this,0.,Toma.Muestra+double(B.Cuadro)/B.FPS);
    else Tiempo+=double(B.Cuadro)/B.FPS;
    B.Ocupado=true;FScreenshotRequest::RequestScreenshot(true);
}
void FAstraAtlas::Capturar(int32 W,int32 H,const TArray<FColor>& Pix){
    if(!Grabador||!Grabador->Ocupado)return;
    auto& B=*Grabador;auto& Q=B.Planos[B.Actual];
    if(Q.Pelicula){
        if(!B.Salida){
            FPlatformProcess::CreatePipe(B.Entrada,B.Salida,true);
            const FString Args=FString::Printf(TEXT("-y -hide_banner -loglevel error -f rawvideo -pix_fmt bgra -s %dx%d -r %d -i - -threads 3 -c:v libx264 -preset veryfast -crf 16 -pix_fmt yuv420p -movflags +faststart \"%s/%s.mp4\""),W,H,B.FPS,*B.Carpeta,*Q.Nombre);
            B.Proceso=FPlatformProcess::CreateProc(*B.Ffmpeg,*Args,false,true,true,nullptr,0,nullptr,nullptr,B.Entrada);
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
void FAstraAtlas::IniciarPrueba(){}
void FAstraAtlas::Ensayar(double Dt){}
void FAstraAtlas::Capturar(int32 W,int32 H,const TArray<FColor>& Pix){}
void FAstraAtlas::FinalizarCaptura(){}
#endif
