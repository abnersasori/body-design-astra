#include "Circulacion.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SOverlay.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "AstraGuiaCoronaria.inl"

void ACirculacion::OrdenAstra(const FString& Cmd)
{
    if(Cmd==TEXT("conexiones abdomen")||Cmd==TEXT("laboratorio abdomen")){AbreAtlas(TEXT("bypass abdomen"));return;}
    if(Cmd==TEXT("piel torácica")||Cmd==TEXT("piel toracica")||Cmd==TEXT("piel y hemostasia")){AbreAtlas(TEXT("bypass piel"));return;}
    if(Cmd==TEXT("mamaria interna")||Cmd==TEXT("origen del puente")||Cmd==TEXT("trayecto")||Cmd==TEXT("puente coronario")){AbreAtlas(TEXT("bypass trayecto"));return;}
    if(Cmd==TEXT("cirugía gástrica")||Cmd==TEXT("cirugia gastrica")||Cmd==TEXT("quirofano")||Cmd==TEXT("quirófano")||Cmd==TEXT("manga gastrica")||Cmd==TEXT("manga gástrica")||Cmd==TEXT("obesidad")||Cmd==TEXT("gastrectomia")||Cmd==TEXT("gastrectomía")){AbreAtlas(TEXT("bypass quirofano"));return;}
    if(Cmd==TEXT("latido vinculado")||Cmd==TEXT("conexiones latido")){AbreAtlas(TEXT("bypass vinculo"));return;}
    if(Cmd==TEXT("conexiones")||Cmd==TEXT("laboratorio")||Cmd==TEXT("laboratorio de conexiones")){AbreAtlas(TEXT("bypass laboratorio"));return;}
    if(Cmd==TEXT("inicio")||Cmd==TEXT("operacion")||Cmd==TEXT("operación")||Cmd.StartsWith(TEXT("bypass"))){AbreAtlas(Cmd);return;}
    if ((Cmd == TEXT("infarto") || Cmd == TEXT("infarto ya")) && Coag) {
        if (TiempoAstra < 0) {
            GradoAntes = Ci.isq > 0 ? Ci.grado : 0;
            ModoAntes = Modo;
            VelAntes = Rapidez;
        }
        TiempoAstra = 0;
        PausaVasoAstra = false;
        Modo = 1;
        Rapidez = .35;
        Infarto(0);
        Aviso.Reset();
    } else if (Cmd == TEXT("pausa") && TiempoAstra>=0 && !Atlas && Coag) {
        if(TiempoAstra>=10.5){TiempoAstra=1.;PausaVasoAstra=false;}
        else PausaVasoAstra=!PausaVasoAstra;
    } else if (Cmd == TEXT("corte") && TiempoAstra>=0 && !Atlas && Coag) {
        // El marcador es una ampliación. El libro ilustra la fase indicada, sin
        // equiparar el grado de simulación a una medición de estenosis por OCT.
        AbreAtlas(TiempoAstra>1.5?TEXT("corazon trombo"):TEXT("corazon arteria"));
    } else if (Cmd == TEXT("volver")) VolverAstra();
    else if (!Cmd.IsEmpty()) AbreAtlas(Cmd);
}
void ACirculacion::MoverVasoAstra(float Posicion)
{
    if(TiempoAstra<0||Atlas||!Coag||!FMath::IsFinite(Posicion))return;
    PausaVasoAstra=true;
    // Si el lector arrastra durante la entrada, concluir ahí el viaje de la cámara.
    // Es la misma pose de llegada del visor. La referencia es la rama que está latiendo.
    TArray<AActor*> Objetivos;
    UGameplayStatics::GetAllActorsWithTag(this,TEXT("camara"),Objetivos);
    if(Objetivos.Num()){
        const FRotator OrientacionVaso(-12.,-62.,0.);
        const FVector PuntoVaso=Late(Pt[0]);
        const FVector FocoVaso=FVector(PuntoVaso.X,PuntoVaso.Z,PuntoVaso.Y)*100.;
        Objetivos[0]->SetActorLocationAndRotation(FocoVaso-OrientacionVaso.Vector()*13.,OrientacionVaso);
    }
    TiempoAstra=1.5+9.*FMath::Clamp(double(Posicion),0.,1.);
}

void ACirculacion::BarraAstra()
{
    auto* V = GetWorld()->GetGameViewport();
    if (!V || !FSlateApplication::IsInitialized()) return;
    TArray<AActor*> A;
    UGameplayStatics::GetAllActorsWithTag(this, TEXT("coagulo"), A);
    if (A.Num()) {
        Coag = A[0];
        EscalaInicial = Coag->GetActorScale3D();
        Coag->SetActorHiddenInGame(true);
    }
    Barra = SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
    + SOverlay::Slot()
    [
        SNew(AstraGuiaVaso::SGuiaCoronaria)
        .Referencia(Coag.Get())
        .Momento_Lambda([this](){return FMath::Clamp(float((TiempoAstra-1.5)/9.),0.f,1.f);})
        .Pausado_Lambda([this](){return PausaVasoAstra;})
        .Mover_Lambda([this](float XEnBarra){MoverVasoAstra(XEnBarra);})
        .Alternar_Lambda([this](){OrdenAstra(TEXT("pausa"));return FReply::Handled();})
        .Grado_Lambda([this](){return double(Ci.grado);})
        .Visibility_Lambda([this](){
            return !Atlas&&TiempoAstra>=1.&&Coag?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;
        })
        .AbrirCorte_Lambda([this](){
            OrdenAstra(TEXT("corte"));
            return FReply::Handled();
        })
    ]
    + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0,0,0,36)
    [
        SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(.012f,.023f,.04f,.96f)).Padding(FMargin(12,8))
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,10,0)
            [SNew(STextBlock).Text(FText::FromString(TEXT("ASTRA    /"))).ColorAndOpacity(FLinearColor(.22f,.86f,.77f))]
            + SHorizontalBox::Slot().AutoWidth()
            [SNew(SBox).WidthOverride(378).MinDesiredHeight(33)
            [SAssignNew(Entrada, SEditableTextBox)
                .HintText(FText::FromString(TEXT("Escribí   cursos, pulmón, infarto o una pregunta")))
                .ForegroundColor(FSlateColor(FLinearColor(.94f,.98f,1.f)))
                .FocusedForegroundColor(FSlateColor(FLinearColor::White))
                .SelectAllTextWhenFocused(true)
                .Font(FCoreStyle::GetDefaultFontStyle("Regular",12))
                .OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type How){
                    if (How != ETextCommit::OnEnter) return;
                    FString Cmd = T.ToString().TrimStartAndEnd().ToLower();
                    OrdenAstra(Cmd);
                    Entrada->SetText(FText::GetEmpty());
                    FSlateApplication::Get().SetAllUserFocusToGameViewport();
                })]]
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8,0,0,0)
            [SNew(STextBlock).Text_Lambda([this](){return FText::FromString(Aviso);})
                .Visibility_Lambda([this](){return TiempoAstra>=1.?EVisibility::Collapsed:EVisibility::Visible;})]
            + SHorizontalBox::Slot().AutoWidth().Padding(6,0,0,0)
            [SNew(SButton).Text(FText::FromString(TEXT("Inicio")))
                .Visibility_Lambda([this](){return TiempoAstra<0?EVisibility::Visible:EVisibility::Collapsed;})
                .OnClicked_Lambda([this](){OrdenAstra(TEXT("inicio"));return FReply::Handled();})]
            + SHorizontalBox::Slot().AutoWidth().Padding(6,0,0,0)
            [SNew(SButton).Text(FText::FromString(TEXT("Volver  ·  Esc")))
                .Visibility_Lambda([this](){return TiempoAstra >= 0 ? EVisibility::Visible : EVisibility::Collapsed;})
                .OnClicked_Lambda([this](){VolverAstra();return FReply::Handled();})]
        ]
    ];
    V->AddViewportWidgetContent(Barra.ToSharedRef(), 40);
}

void ACirculacion::PasoAstra(float Dt)
{
    const bool VuelveAlVaso=TiempoAstra>=0 && Atlas.IsValid();
    PulsoAtlas(Dt);
    if (TiempoAstra < 0 || Atlas) return;
    auto* PC = GetWorld()->GetFirstPlayerController();
    // Una pulsación de Escape cierra una sola capa. La del atlas no termina
    // también la demostración que lo abrió. Conservamos el instante al volver.
    if (VuelveAlVaso) Dt=0.f;
    if (!VuelveAlVaso && PC && PC->WasInputKeyJustPressed(EKeys::Escape)) { VolverAstra(); return; }
    if(!PausaVasoAstra) TiempoAstra += Dt;
    const double Grado = FMath::SmoothStep(0.,1.,(TiempoAstra-1.5)/9.);
    if (Grado != Ci.grado || (Grado>0) != (Ci.isq>0)) Infarto(Grado);
    const FVector P = Late(Pt[0]);
    Coag->SetActorLocation(FVector(P.X,P.Z,P.Y)*100);
    Coag->SetActorScale3D(EscalaInicial * FMath::Sqrt(Grado));
    Coag->SetActorHiddenInGame(Grado<=0);
    Aviso = Grado<=0 ? TEXT("Coronaria abierta") : Grado<1 ? TEXT("Formación del coágulo") : TEXT("Coronaria obstruida");
}

void ACirculacion::VolverAstra()
{
    Aviso.Reset();
    if (TiempoAstra < 0) return;
    TiempoAstra = -1;
    PausaVasoAstra = false;
    Infarto(GradoAntes);
    Modo = ModoAntes;
    Rapidez = VelAntes;
    Coag->SetActorHiddenInGame(true);
    Coag->SetActorScale3D(EscalaInicial);
}

void ACirculacion::EndPlay(const EEndPlayReason::Type Reason)
{
    CierraAtlas();
    if (Barra && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Barra.ToSharedRef());
    Entrada.Reset();
    Barra.Reset();
    Super::EndPlay(Reason);
}

