// Se incluye desde Astra.cpp. El punto de anclaje es el actor de la simulación
// coronaria. El corte didáctico muestra la misma etapa, sin atribuirle una TC.
#include "Rendering/DrawElements.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/SCompoundWidget.h"

namespace AstraGuiaVaso {
class SGuiaCoronaria final : public SCompoundWidget {
public:
    SLATE_BEGIN_ARGS(SGuiaCoronaria) {}
        SLATE_ARGUMENT(AActor*, Referencia)
        SLATE_ATTRIBUTE(double, Grado)
        SLATE_ATTRIBUTE(float, Momento)
        SLATE_ATTRIBUTE(bool, Pausado)
        SLATE_EVENT(FOnFloatValueChanged, Mover)
        SLATE_EVENT(FOnClicked, Alternar)
        SLATE_EVENT(FOnClicked, AbrirCorte)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args){
        Ref=Args._Referencia;
        Grado=Args._Grado;
        const FLinearColor Fondo(.0035f,.009f,.016f,.974f);
        const FLinearColor Claro(.88f,.942f,.973f);
        const FLinearColor Ayuda(.46f,.608f,.685f);
        const FLinearColor Azul(.105f,.67f,.59f);
        const FSlateBrush* Plano=FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
        // Pinceles propios para que el tema del editor y el del ejecutable
        // conserven el mismo contraste entre el rótulo y el fondo.
        FSlateBrush Estado=*Plano;
        Estado.TintColor=Azul; BotonCorte.SetNormal(Estado);
        Estado.TintColor=FLinearColor(.2f,.84f,.73f); BotonCorte.SetHovered(Estado);
        Estado.TintColor=FLinearColor(.09f,.55f,.48f); BotonCorte.SetPressed(Estado);
        BotonCorte.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0,1,0,0));
        Estado.TintColor=FLinearColor(.017f,.052f,.082f);BotonTiempo.SetNormal(Estado);
        Estado.TintColor=FLinearColor(.027f,.095f,.143f);BotonTiempo.SetHovered(Estado);
        Estado.TintColor=FLinearColor(.06f,.126f,.178f);BotonTiempo.SetPressed(Estado);
        BotonTiempo.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0,1,0,0));
        ChildSlot.HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0,Margen,Margen,0)
        [
            SNew(SBox).WidthOverride(Ancho)
            [
                SNew(SBorder).BorderImage(Plano).BorderBackgroundColor(Fondo).Padding(0)
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(SBox).HeightOverride(3)
                        [
                            SNew(SBorder).BorderImage(Plano)
                            .BorderBackgroundColor_Lambda([this]{return FSlateColor(Tono());})
                        ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(14,12,10,0)
                    [
                        SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",10))
                        .Text(FText::FromString(TEXT("ARTERIA CORONARIA")))
                        .ColorAndOpacity_Lambda([this]{return FSlateColor(Tono());})
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(14,3,8,0)
                    [
                        SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",15))
                        .ColorAndOpacity(Claro)
                        .Text_Lambda([this]{
                            const double G=Grado.Get(0.);
                            return FText::FromString(G<=0.?TEXT("Paso abierto"):
                                G<1.?TEXT("Crece el coágulo"):TEXT("Paso obstruido"));
                        })
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(14,5,6,10)
                    [
                        SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular",10))
                        .ColorAndOpacity(Ayuda)
                        .Text(FText::FromString(TEXT("Marcador ampliado · Modelo 3D")))
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(12,0,12,11)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(0,0,10,0)
                        [
                            SNew(SSlider).Value(Args._Momento).StepSize(.02f)
                            .SliderBarColor(Ayuda).SliderHandleColor(Claro)
                            .OnValueChanged(Args._Mover)
                            .ToolTipText(FText::FromString(TEXT("Arrastrá para detener el avance y comparar etapas. La escala representa el tiempo del modelo.")))
                        ]
                        + SHorizontalBox::Slot().AutoWidth()
                        [
                            SNew(SBox).WidthOverride(78.f)
                            [
                                SNew(SButton).OnClicked(Args._Alternar).ButtonStyle(&BotonTiempo)
                                .ContentPadding(FMargin(3,6)).HAlign(HAlign_Center)
                                .ToolTipText(FText::FromString(TEXT("Detené o retomá el cambio del coágulo. El corazón sigue latiendo.")))
                                [
                                    SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",10))
                                    .ColorAndOpacity(Claro)
                                    .Text_Lambda([Reloj=Args._Momento,Detenido=Args._Pausado]{
                                        return FText::FromString(Reloj.Get(0.f)>=1.f?TEXT("Repetir"):
                                            Detenido.Get(false)?TEXT("Seguir"):TEXT("Pausa"));
                                    })
                                ]
                            ]
                        ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(12,0,12,12)
                    [
                        SNew(SButton).OnClicked(Args._AbrirCorte)
                        .ButtonStyle(&BotonCorte)
                        .ContentPadding(FMargin(5,6))
                        .HAlign(HAlign_Center)
                        .ToolTipText(FText::FromString(TEXT("Explorá una sección esquemática de la arteria. Al cerrar el atlas se reanuda la simulación.")))
                        [
                            SNew(STextBlock).Text(FText::FromString(TEXT("Ver corte del vaso")))
                            .Font(FCoreStyle::GetDefaultFontStyle("Bold",12))
                            .ColorAndOpacity(FLinearColor(.002f,.018f,.022f))
                        ]
                    ]
                ]
            ]
        ];
    }
private:
    static constexpr float Margen=24.f;
    static constexpr float Ancho=241.f;
    FButtonStyle BotonCorte,BotonTiempo;
    TWeakObjectPtr<AActor> Ref;
    TAttribute<double> Grado;
    FLinearColor Tono()const {
        return Grado.Get(0.)<=0.?FLinearColor(.153f,.75f,.67f):FLinearColor(1.f,.501f,.173f);
    }

    virtual int32 OnPaint(const FPaintArgs& Args,const FGeometry& Geo,const FSlateRect& Clip,
        FSlateWindowElementList& Lista,int32 Z,const FWidgetStyle& Estilo,bool Habilitado)const override {
        const auto* Actor=Ref.Get();
        const auto* Mundo=Actor?Actor->GetWorld():nullptr;
        auto* PC=Mundo?Mundo->GetFirstPlayerController():nullptr;
        FVector2D Punto(0.,0.);
        int32 W=0,H=0;
        if(PC)PC->GetViewportSize(W,H);
        const FVector2D Tam=Geo.GetLocalSize();
        if(PC&&W>0&&H>0&&PC->ProjectWorldLocationToScreen(Actor->GetActorLocation(),Punto,true)){
            Punto.X*=Tam.X/W;
            Punto.Y*=Tam.Y/H;
            const FVector2D Borde(Tam.X-Margen-Ancho,Margen+51.);
            const double Radio=FMath::Clamp(Tam.Y*(.014+.046*FMath::Sqrt(FMath::Clamp(Grado.Get(0.),0.,1.))),10.,86.);
            const FVector2D Codo=Borde-FVector2D(25.,0.);
            const FVector2D Delta=Codo-Punto;
            if(Punto.X>Radio&&Punto.Y>Radio&&Punto.Y<Tam.Y-Radio&&Delta.X>Radio){
                TArray<FVector2D> Aro;
                for(int32 I=0;I<=56;++I){
                    const double Ang=UE_DOUBLE_TWO_PI*I/56.;
                    Aro.Emplace(Punto+Radio*FVector2D(FMath::Cos(Ang),FMath::Sin(Ang)));
                }
                const TArray<FVector2D> Guia{Punto+Radio*Delta.GetSafeNormal(),Codo,Borde};
                // El filo oscuro mantiene la legibilidad sobre tejido iluminado.
                for(int32 Vez=0;Vez<2;++Vez){
                    const FLinearColor Tinta=Vez?Tono():FLinearColor(.008f,.008f,.008f,.72f);
                    const float Grosor=Vez?1.55f:3.5f;
                    FSlateDrawElement::MakeLines(Lista,++Z,Geo.ToPaintGeometry(),Guia,ESlateDrawEffect::None,Tinta,true,Grosor);
                    FSlateDrawElement::MakeLines(Lista,++Z,Geo.ToPaintGeometry(),Aro,ESlateDrawEffect::None,Tinta,true,Grosor);
                }
            }
        }
        return SCompoundWidget::OnPaint(Args,Geo,Clip,Lista,Z+1,Estilo,Habilitado);
    }
};
}
