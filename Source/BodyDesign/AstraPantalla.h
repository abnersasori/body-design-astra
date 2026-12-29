#pragma once
#include "AstraAtlas.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "InputCoreTypes.h"

class SAstraPantalla final:public SLeafWidget {
public:
    SLATE_BEGIN_ARGS(SAstraPantalla) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,TSharedRef<FAstraAtlas> A){Atlas=A;SetCanTick(false);}
    virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(1200,750);}
    virtual bool SupportsKeyboardFocus()const override{return true;}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool)const override;
    virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent&)override;
    virtual FReply OnKeyChar(const FGeometry&,const FCharacterEvent&)override;
    virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&)override;
    virtual FReply OnMouseButtonDoubleClick(const FGeometry&,const FPointerEvent&)override;
    virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent&)override;
    virtual FReply OnMouseWheel(const FGeometry&,const FPointerEvent&)override;
    virtual FReply OnMouseMove(const FGeometry&,const FPointerEvent&)override;
private:
    TWeakPtr<FAstraAtlas> Atlas;
    mutable double Escala=1;
    FVector2D Cursor{-100,-100},Ultimo{0,0};
    FString EnUso;FSlateRect RectActivo;
};
struct FAstraPintor {
    FAstraAtlas& A;
    const FGeometry& G;
    FSlateWindowElementList& L;
    int32 Z;
    double S,W,H;
    FVector2D Cursor;
    TSharedRef<FSlateFontMeasure> Letra;
    static constexpr uint32 Fondo=0x09131F,Tarjeta=0x101F2E,Clara=0x172B3B,Linea=0x294154,
        Menta=0x77E2CB,Blanco=0xF2F6F8,Gris=0xAEC1D0,Tenue=0x819AAD,Rojo=0xFF9184,Oro=0xF2C081,Azul=0x94C5FC;
    FPaintGeometry Geo(double X,double Y,double An,double Al)const{
        return G.ToPaintGeometry(FVector2f(float(An*S),float(Al*S)),FSlateLayoutTransform(FVector2f(float(X*S),float(Y*S))));
    }
    void Caja(double X,double Y,double An,double Al,uint32 RGB,float Alfa=1);
    void Linea2(double X,double Y,double B,double C,uint32 Color,double Grosor=1,float Alfa=1);
    FSlateFontInfo Fuente(double T,bool Negrita)const;
    double Mide(const FString& Texto,double T,bool Negrita=false)const;
    void Txt(double X,double Y,const FString& Texto,double T=14,uint32 Color=Blanco,bool Negrita=false,double An=0,int32 Centrar=0);
    double Parrafo(double X,double Y,double An,const FString& Frase,double T,uint32 Color,int32 MaxFilas=3,bool Centro=false,bool Negrita=false);
    void Boton(double X,double Y,double An,double Al,const FString& Et,const FString& Codigo,bool Activo=false,double T=12,uint32 Color=0);
    void Hit(double X,double Y,double An,double Al,const FString& Codigo);
    void Imagen(FSlateBrush& B,double X,double Y,double An,double Al,double Ratio,double Zoom=1,FVector2D Pan=FVector2D::ZeroVector);
    void Cabecera();
    void Lateral();
    void Reproductor();
    void Rotulos();
    void Documentos();
    void Ficha();
    void Cortes();
    void Grafo();
    void Busqueda();
    void Pintar();
    void PanelConjunto(double Iz,double T,double An,double B);
    void PintarVisceral(double Iz,double T,double An,double B);
    void ListaPiezas();
    void PintarEco(double Iz,double T,double An,double B);
    FString Minutos(double t)const;
};
