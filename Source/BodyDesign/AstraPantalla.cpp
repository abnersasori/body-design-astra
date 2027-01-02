#include "AstraCampo45.h"
#include "AstraPantalla.h"
#include "AstraOperacion.h"
#include "AstraEstudioCorazon.h"
#include "AstraEnParalelo.h"
#include "AstraRed.h"
#include "AstraEvidencia.h"
#include "AstraReto.h"
#include "AstraProteinas.h"
#include "AstraTriplano.h"
#include "AstraPerspectiva.h"
#include "AstraSitio.h"
#include "AstraArbol.h"
#include "AstraRealidad.h"
#include "AstraTaller.h"
#include "AstraMicroRenal.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Input/Reply.h"
#include "Rendering/SlateRenderer.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"


TSharedRef<SWidget> AstraCreaPantalla(const TSharedRef<FAstraAtlas>& A){return SNew(SAstraPantalla,A);}
int32 SAstraPantalla::OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& L,int32 Z,const FWidgetStyle&,bool)const{
    auto A=Atlas.Pin();if(!A||!A->Capitulos.Num())return Z;
    auto V=G.GetLocalSize();Escala=FMath::Max(.2,FMath::Min(V.X/1480.,V.Y/900.));
    A->Areas.Reset();
    FAstraPintor P{*A,G,L,Z,Escala,V.X/Escala,V.Y/Escala,Cursor,FSlateApplication::Get().GetRenderer()->GetFontMeasureService()};
    if(FAstraOperacion::Activa(*A)){A->Operacion->Trazar(P);return P.Z;}
    if(FAstraCaminos::Activo(*A)){A->Caminos->Trazar(P);FAstraOperacion::Retomar(P);return P.Z;}
    if(A->Evidencia){FAstraEvidencia::Dibujar(P);FAstraOperacion::Retomar(P);return P.Z;}
    if(A->Proteinas){A->Proteinas->Trazar(P);FAstraReto::Ver(P);FAstraOperacion::Retomar(P);return P.Z;}
    if(A->Vista){AstraPerspectiva::Pintar(P);FAstraReto::Ver(P);FAstraOperacion::Retomar(P);return P.Z;}
    P.Pintar();if(A->Taller)AstraTaller::Dibujar(P);FAstraReto::Ver(P);FAstraOperacion::Retomar(P);return P.Z;
}
FReply SAstraPantalla::OnKeyDown(const FGeometry&,const FKeyEvent& KE){
    if(auto A=Atlas.Pin()){
        if(FAstraOperacion::Tecla(*A,KE.GetKey(),KE.IsControlDown()))return FReply::Handled();
        if(FAstraCaminos::Tecla(*A,KE.GetKey(),KE.IsControlDown()))return FReply::Handled();
        if(FAstraEstudioCorazon::Teclado(*A,KE.GetKey(),KE.IsControlDown()))return FReply::Handled();
        if(A->Vista||A->Proteinas){A->Tecla(KE.GetKey());return FReply::Handled();}
        if(KE.GetKey()==EKeys::V&&KE.IsControlDown()&&A->Panel==TEXT("piezas")){
            if(A->Taller)AstraTaller::Cerrar(*A);
            FString X;FPlatformApplicationMisc::ClipboardPaste(X);A->FiltroPieza=X.Left(80).TrimStartAndEnd();A->FiltrarPiezas();
        }else if(KE.GetKey()==EKeys::V&&KE.IsControlDown()&&A->Panel==TEXT("buscar")){
            FString X;FPlatformApplicationMisc::ClipboardPaste(X);A->Consulta=X.Left(110).TrimStartAndEnd();
        }else A->Tecla(KE.GetKey());
    }
    return FReply::Handled();
}
FReply SAstraPantalla::OnKeyChar(const FGeometry&,const FCharacterEvent& CE){
    auto A=Atlas.Pin();if(A&&FAstraOperacion::Letra(*A,CE.GetCharacter()))return FReply::Handled();if(A&&FAstraCaminos::Letra(*A,CE.GetCharacter()))return FReply::Handled();TCHAR C=CE.GetCharacter();
    if(A&&FAstraEstudioCorazon::Escribir(*A,C))return FReply::Handled();
    if(A&&(A->Vista||A->Proteinas))return FReply::Handled();
    if(A&&A->Panel==TEXT("piezas")&&C>=32&&A->FiltroPieza.Len()<80){if(A->Taller)AstraTaller::Cerrar(*A);A->FiltroPieza.AppendChar(C);A->FiltrarPiezas();}
    if(A&&A->Panel==TEXT("buscar")&&C>=32&&A->Consulta.Len()<110)A->Consulta.AppendChar(C);
    return FReply::Handled();
}
FReply SAstraPantalla::OnMouseButtonDown(const FGeometry& G,const FPointerEvent& M){
    auto A=Atlas.Pin();if(!A)return FReply::Unhandled();
    Ultimo=Cursor=G.AbsoluteToLocal(M.GetScreenSpacePosition())/Escala;
    if(M.GetEffectingButton()==EKeys::RightMouseButton){A->Tocar(TEXT("atras"));return FReply::Handled();}
    EnUso.Reset();
    if(A->Operacion&&A->Operacion->Visitando){
        for(int i=A->Areas.Num()-1;i>=0;i--)if(A->Areas[i].Codigo==TEXT("op.retorno")&&A->Areas[i].Caja.ContainsPoint(Cursor)){
            A->Tocar(TEXT("op.retorno"));return FReply::Handled().SetUserFocus(SharedThis(this));
        }
    }
    if(FAstraCaminos::Pulsar(*A,Cursor))return FReply::Handled().SetUserFocus(SharedThis(this));
    if(FAstraEvidencia::Pulsar(*A,Cursor))return FReply::Handled().SetUserFocus(SharedThis(this));
    if(FAstraReto::Pulsar(*A,Cursor))return FReply::Handled().SetUserFocus(SharedThis(this));
    if(A->Proteinas){
        for(int32 i=A->Areas.Num()-1;i>=0;--i){
            const auto R=A->Areas[i].Caja;
            if(Cursor.X>=R.Left&&Cursor.X<=R.Right&&Cursor.Y>=R.Top&&Cursor.Y<=R.Bottom){
                EnUso=A->Areas[i].Codigo;RectActivo=R;
                A->Tocar(EnUso,FMath::Clamp((Cursor.X-R.Left)/(R.Right-R.Left),0.,1.));
                return FReply::Handled().SetUserFocus(SharedThis(this)).CaptureMouse(SharedThis(this));
            }
        }
        return FReply::Handled().SetUserFocus(SharedThis(this));
    }
    if(A->Cruce&&FAstraTriplano::Seleccionar(*A,Cursor,EnUso))return FReply::Handled().SetUserFocus(SharedThis(this)).CaptureMouse(SharedThis(this));
    if(!A->Vista&&A->Taller&&Cursor.Y>=65.)AstraTaller::Cerrar(*A);
    if(!A->Vista&&AstraMicroRenal::Pulsar(*A,Cursor))return FReply::Handled().SetUserFocus(SharedThis(this)).CaptureMouse(SharedThis(this));
    for(int32 i=A->Areas.Num()-1;i>=0;--i){
        const auto R=A->Areas[i].Caja;
        if(Cursor.X>=R.Left&&Cursor.X<=R.Right&&Cursor.Y>=R.Top&&Cursor.Y<=R.Bottom){
            EnUso=A->Areas[i].Codigo;RectActivo=R;
            if(A->Operacion&&A->Operacion->Campo45&&EnUso==TEXT("op.45.modelo")){
                A->Operacion->Campo45->Toque(*A,Cursor,0);
                return FReply::Handled().SetUserFocus(SharedThis(this)).CaptureMouse(SharedThis(this));
            }
            if(!A->Vista&&AstraArbol::Mover(*A,EnUso,Cursor,FVector2D::ZeroVector))return FReply::Handled().SetUserFocus(SharedThis(this)).CaptureMouse(SharedThis(this));
            if(EnUso==TEXT("ra.confirmar")){
                if(M.GetEffectingButton()==EKeys::LeftMouseButton)AstraRealidad::AlPulsarCamara(*A);
                EnUso.Reset();return FReply::Handled().SetUserFocus(SharedThis(this));
            }
            A->Tocar(EnUso,FMath::Clamp((Cursor.X-R.Left)/(R.Right-R.Left),0.,1.));
            return FReply::Handled().SetUserFocus(SharedThis(this)).CaptureMouse(SharedThis(this));
        }
    }
    if(!A->Vista&&!A->Cruce&&(A->Panel.IsEmpty()||A->Panel==TEXT("tc")||A->Panel==TEXT("piezas")))A->Arrastre=true;
    return FReply::Handled().SetUserFocus(SharedThis(this)).CaptureMouse(SharedThis(this));
}
FReply SAstraPantalla::OnMouseButtonDoubleClick(const FGeometry& G,const FPointerEvent& M){
    if(auto A=Atlas.Pin()){
        if(FAstraOperacion::Activa(*A)||FAstraCaminos::Activo(*A))return OnMouseButtonDown(G,M);
        if(FAstraReto::Activo(*A))return FReply::Handled();
        if(A->Proteinas){
            Cursor=G.AbsoluteToLocal(M.GetScreenSpacePosition())/Escala;
            if(A->Proteinas->Es3D()&&A->Proteinas->Lienzo.Contiene(Cursor)){
                A->Tocar(TEXT("pr.restaurar"));return FReply::Handled();
            }
            return OnMouseButtonDown(G,M);
        }
        if(A->Cruce){
            Cursor=G.AbsoluteToLocal(M.GetScreenSpacePosition())/Escala;
            if(FAstraTriplano::PlanoBajo(*A,Cursor)>=0){
                FAstraTriplano::Seleccionar(*A,Cursor,EnUso);
                A->Tocar(TEXT("mpr.mas"));
            }else if(A->Cruce->Modelo.Contiene(Cursor))A->Tocar(TEXT("mpr.partir"));
            return FReply::Handled();
        }
        if(A->Vista){Cursor=G.AbsoluteToLocal(M.GetScreenSpacePosition())/Escala;if(AstraParalelos::Doble(*A,Cursor))return FReply::Handled();if(A->Vista->Paralelos&&Cursor.X<(A->Vista->Paralelos->XMax>0.?A->Vista->Paralelos->XMax:A->Ancho*.48))A->Tocar(TEXT("ver.par.centrar"));else if(!A->Vista->Comparando&&(A->Vista->Libro||Cursor.X<AstraPerspectiva::Margen(A->Ancho)))A->Tocar(TEXT("ver.doble"));return FReply::Handled();}
        if(A->Panel==TEXT("piezas")&&Cursor.X>354.&&Cursor.X<A->Ancho*.69){A->Zoom=A->Zoom>1.1?1.:1.58;return FReply::Handled();}
        if(A->Frame<18&&A->Cap().Id==TEXT("p_aire")&&A->Panel.IsEmpty()){A->Zoom=1.58;return FReply::Handled();}
    }
    if(auto A=Atlas.Pin())if(A->Panel.IsEmpty()&&Cursor.X>A->Columna&&Cursor.Y>130&&Cursor.Y<A->Alto-180){A->Zoom=A->Zoom>1.1?1.:1.58;return FReply::Handled();}
    return OnMouseButtonDown(G,M);
}
FReply SAstraPantalla::OnMouseButtonUp(const FGeometry&,const FPointerEvent&){
    if(auto A=Atlas.Pin())if(A->Operacion&&A->Operacion->Campo45&&EnUso==TEXT("op.45.modelo"))A->Operacion->Campo45->Toque(*A,Cursor,2);
    if(auto A=Atlas.Pin()){if(!A->Vista&&!A->Proteinas)AstraMicroRenal::Soltar(*A,Cursor);A->Arrastre=false;}
    EnUso.Reset();return FReply::Handled().ReleaseMouseCapture();
}
FReply SAstraPantalla::OnMouseWheel(const FGeometry& G,const FPointerEvent& M){
    Cursor=G.AbsoluteToLocal(M.GetScreenSpacePosition())/Escala;
    if(auto A=Atlas.Pin()){
        if(FAstraReto::Activo(*A))return FReply::Handled();
        if(FAstraOperacion::Rueda(*A,M.GetWheelDelta(),Cursor))return FReply::Handled();
        if(FAstraCaminos::Rueda(*A,Cursor,M.GetWheelDelta()))return FReply::Handled();
        if(A->Proteinas){A->Proteinas->Acercar(M.GetWheelDelta());return FReply::Handled();}
        if(A->Cruce&&FAstraTriplano::Rueda(*A,Cursor,M.GetWheelDelta(),M.IsControlDown()))return FReply::Handled();
        if(A->Vista){AstraPerspectiva::Rueda(*A,M.GetWheelDelta());return FReply::Handled();}
        if(A->MesaRA){
            A->Tocar(M.GetWheelDelta()>0?TEXT("zoom+"):TEXT("zoom-"));return FReply::Handled();
        }
        if(A->Panel==TEXT("lupa_molecula")){
            A->Tocar(M.GetWheelDelta()>0?TEXT("mol.mas"):TEXT("mol.menos"));return FReply::Handled();
        }
        if(A->Panel==TEXT("lupa_arbol")){
            A->Tocar(M.GetWheelDelta()>0?TEXT("arbol.sube"):TEXT("arbol.baja"));return FReply::Handled();
        }
        if(A->Taller&&(A->Panel==TEXT("lupa_renal")||A->Panel==TEXT("piezas")))AstraTaller::Cerrar(*A);
        if(AstraMicroRenal::Rueda(*A,Cursor,M.GetWheelDelta()))return FReply::Handled();
        if(A->Panel.StartsWith(TEXT("lupa_"))||A->Panel.StartsWith(TEXT("aula.")))return FReply::Handled();
        if(Cursor.X>A->Columna&&A->Mapa.Rueda(*A,M.GetWheelDelta()))return FReply::Handled();
        if(Cursor.X<(A->Panel==TEXT("piezas")?354.:303.)||A->Panel==TEXT("fuentes")||A->Panel==TEXT("explica"))A->Tocar(M.GetWheelDelta()>0?TEXT("arriba"):TEXT("abajo"));
        else if(A->Panel==TEXT("tc")&&Cursor.X>A->Ancho*.56)A->TC.Desplazar(M.GetWheelDelta()>0?1:-1);
        else A->Tocar(M.GetWheelDelta()>0?TEXT("zoom+"):TEXT("zoom-"));
    }
    return FReply::Handled();
}
FReply SAstraPantalla::OnMouseMove(const FGeometry& G,const FPointerEvent& M){
    Cursor=G.AbsoluteToLocal(M.GetScreenSpacePosition())/Escala;
    auto A=Atlas.Pin();if(A&&FAstraCaminos::Activo(*A))return FReply::Handled();if(A&&HasMouseCapture()){
        if(FAstraOperacion::Activa(*A)){
            const double fr=FMath::Clamp((Cursor.X-RectActivo.Left)/FMath::Max(.01,double(RectActivo.Right-RectActivo.Left)),0.,1.);
            if(A->Operacion&&A->Operacion->Campo45&&EnUso==TEXT("op.45.modelo"))A->Operacion->Campo45->Toque(*A,Cursor,1);
            else FAstraOperacion::Arrastrar(*A,EnUso,fr,Cursor-Ultimo);
            Ultimo=Cursor;return FReply::Handled();
        }
        if(A->Proteinas){
            if(EnUso==TEXT("pr.girar"))A->Proteinas->Girar(Cursor-Ultimo);
            else if(EnUso.StartsWith(TEXT("pr.valor."))||EnUso==TEXT("pr.tiempo"))
                A->Tocar(EnUso,FMath::Clamp((Cursor.X-RectActivo.Left)/(RectActivo.Right-RectActivo.Left),0.,1.));
            Ultimo=Cursor;return FReply::Handled();
        }
        if(A->Cruce&&FAstraTriplano::Mover(*A,Cursor,Cursor-Ultimo,EnUso)){Ultimo=Cursor;return FReply::Handled();}
        if(A->Vista){
            if(EnUso==TEXT("ver.opt.mover"))AstraParalelos::MoverLente(*A,Cursor-Ultimo);
            else if(EnUso==TEXT("ver.par.girar"))AstraParalelos::Girar(*A,Cursor-Ultimo);
            else if(EnUso==TEXT("ver.girar"))AstraPerspectiva::Movimiento(*A,EnUso,Cursor-Ultimo);
            else if(EnUso==TEXT("ver.mic.corte")||EnUso==TEXT("ver.ecg.reloj")||EnUso.StartsWith(TEXT("ver.ecg.trazo."))||EnUso==TEXT("ver.abd.t")||EnUso.StartsWith(TEXT("ver.cor.aj."))||EnUso==TEXT("ver.dorso.piel")||EnUso==TEXT("ver.pbr.luz")||EnUso==TEXT("ver.pbr.fuerza")||EnUso==TEXT("ver.pbr.rugoso")||EnUso==TEXT("ver.opt.camara")||EnUso==TEXT("ver.con.foco")||EnUso==TEXT("ver.con.valor")||EnUso==TEXT("ver.con.segundo")||EnUso==TEXT("ver.ox.prueba")||EnUso==TEXT("ver.ox.corte")||EnUso==TEXT("ver.mat.fase")||EnUso==TEXT("ver.mat.corte")||EnUso==TEXT("ver.hb3.fase")||EnUso==TEXT("ver.hb3.po2")||EnUso==TEXT("ver.hb3.ph")||EnUso==TEXT("ver.tur.ph")||EnUso==TEXT("ver.tur.mv")||EnUso==TEXT("ver.tur.angulo")||EnUso==TEXT("ver.par.reloj")||EnUso==TEXT("ver.par.tiempo")||EnUso==TEXT("ver.libro.nivel")||EnUso==TEXT("ver.nivel")||EnUso==TEXT("ver.parcial")||EnUso==TEXT("ver.tiempo"))
                A->Tocar(EnUso,FMath::Clamp((Cursor.X-RectActivo.Left)/(RectActivo.Right-RectActivo.Left),0.,1.));
            Ultimo=Cursor;return FReply::Handled();
        }
        if(A->MesaRA){
            if(EnUso==TEXT("ra.mover"))AstraRealidad::Arrastrar(*A,Cursor-Ultimo);
            else if(EnUso==TEXT("ra.escala")||EnUso==TEXT("ra.nivel")||EnUso==TEXT("ra.campo"))
                A->Tocar(EnUso,FMath::Clamp((Cursor.X-RectActivo.Left)/(RectActivo.Right-RectActivo.Left),0.,1.));
            Ultimo=Cursor;return FReply::Handled();
        }
        if(AstraSitio::Arrastrar(*A,EnUso,Cursor-Ultimo)){Ultimo=Cursor;return FReply::Handled();}
        if(AstraArbol::Mover(*A,EnUso,Cursor,Cursor-Ultimo)){Ultimo=Cursor;return FReply::Handled();}
        if(AstraMicroRenal::Mover(*A,Cursor)){Ultimo=Cursor;return FReply::Handled();}
        if(A->Arrastre){
            FVector2D Delta=Cursor-Ultimo;
            if(A->Foto.IsValid()&&!A->Mapa.Guiado&&A->Panel!=TEXT("tc")&&A->Panel!=TEXT("piezas")&&(A->Cap().Id!=TEXT("p_pleura")||Cursor.X<A->Ancho*.5))A->MoverFoto+=Delta;
            else {A->Giro+=Delta.X*.32;A->Elevacion=FMath::Clamp(A->Elevacion+Delta.Y*.29,-75.,75.);}
        }else if(EnUso.StartsWith(TEXT("variable."))||EnUso==TEXT("pulsa")||EnUso==TEXT("corte")||EnUso==TEXT("rm_nivel")||EnUso==TEXT("via.barra")||EnUso==TEXT("ph.nivel")||EnUso==TEXT("mol.via")||EnUso==TEXT("lcrm_nivel")||EnUso==TEXT("lcrm_fase")
            ||EnUso==TEXT("arbol.k")||EnUso==TEXT("arbol.paso")||EnUso==TEXT("aire.radio")||EnUso==TEXT("aire.cedencia")||EnUso==TEXT("aire.frecuencia")||EnUso==TEXT("aire.indice"))
            A->Tocar(EnUso,FMath::Clamp((Cursor.X-RectActivo.Left)/(RectActivo.Right-RectActivo.Left),0.,1.));
    }
    Ultimo=Cursor;return FReply::Handled();
}

void FAstraPintor::Caja(double X,double Y,double An,double Al,uint32 RGB,float Alfa){
    if(An<=0||Al<=0)return;
    FSlateDrawElement::MakeBox(L,++Z,Geo(X,Y,An,Al),FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")),ESlateDrawEffect::None,AstraColor(RGB,Alfa));
}
void FAstraPintor::Linea2(double X,double Y,double B,double C,uint32 Color,double Grosor,float Alfa){
    TArray<FVector2D> P;P.Emplace(X*S,Y*S);P.Emplace(B*S,C*S);
    FSlateDrawElement::MakeLines(L,++Z,G.ToPaintGeometry(),P,ESlateDrawEffect::None,AstraColor(Color,Alfa),true,float(Grosor*S));
}
FSlateFontInfo FAstraPintor::Fuente(double T,bool Negrita)const{
    return FCoreStyle::GetDefaultFontStyle(Negrita?TEXT("Bold"):TEXT("Regular"),FMath::Max(7,FMath::RoundToInt32(T*S)));
}
static bool AstraHayIones(const FString& T){
    if(T.Contains(TEXT("⁺"))||T.Contains(TEXT("⁻")))return true;
    for(TCHAR C:T)if(C==0x2080||(C>=0x2084&&C<=0x2089))return true;
    return false;
}
static FString AstraAnchoIon(const FString& T){
    FString Normal=T.Replace(TEXT("⁺"),TEXT("+")).Replace(TEXT("⁻"),TEXT("+"));
    for(auto& C:Normal)if(C>=0x2080&&C<=0x2089)C=TCHAR(0x30+C-0x2080);
    return Normal;
}
double FAstraPintor::Mide(const FString& T,double K,bool B)const{
    return Letra->Measure(AstraHayIones(T)?AstraAnchoIon(T):T,Fuente(K,B)).X/S;
}
void FAstraPintor::Txt(double X,double Y,const FString& Texto,double T,uint32 Color,bool Negrita,double An,int32 Centrar){
    if(Texto.IsEmpty())return;
    auto FuenteT=Fuente(T,Negrita);
    const bool ion=AstraHayIones(Texto);
    if(An>0){
        const FString& ajustado=ion?AstraAnchoIon(Texto):Texto;
        double Tam=Letra->Measure(ajustado,FuenteT).X/S;
        if(Tam>An)FuenteT=Fuente(T*An/Tam*.975,Negrita);
        if(Centrar!=0)X+=(An-Letra->Measure(ajustado,FuenteT).X/S)*(Centrar==1?.5:1.);
    }
    // Los tipos predeterminados de UE no incluyen las cargas U+207A/B.
    // Trazarlas evita el glifo ausente y preserva la diferencia entre H+ y H.
    if(ion){
        int32 inicio=0;
        const FVector2D D=FVector2D(Letra->Measure(FString(TEXT("+")),FuenteT))/S;
        for(int32 i=0;i<=Texto.Len();i++){
            // Para P50 y log en base 10, usar números de la propia fuente a
            // menor tamaño. La fuente suplente omite varios subíndices.
            const bool Abajo=i<Texto.Len()&&Texto[i]>=0x2080&&Texto[i]<=0x2089;
            if(i<Texto.Len()&&!Abajo&&Texto[i]!=0x207a&&Texto[i]!=0x207b)continue;
            if(i>inicio){
                const FString tramo=Texto.Mid(inicio,i-inicio);
                FSlateDrawElement::MakeText(L,++Z,Geo(X,Y,W-X,80),tramo,FuenteT,ESlateDrawEffect::None,AstraColor(Color));
                X+=Letra->Measure(tramo,FuenteT).X/S;
            }
            if(Abajo){
                auto Menor=FuenteT;
                Menor.Size=FMath::Max(6,FMath::RoundToInt32(FuenteT.Size*.7));
                FString Dig=FString::FromInt(int32(Texto[i])-0x2080);
                FSlateDrawElement::MakeText(L,++Z,Geo(X,Y+.4*D.Y,W-X,70),Dig,Menor,ESlateDrawEffect::None,AstraColor(Color));
                X+=Letra->Measure(Dig,Menor).X/S;
            }else if(i<Texto.Len()){
                const double h=Y+.257*D.Y;
                Linea2(X+.12*D.X,h,X+.88*D.X,h,Color,FMath::Max(1.,.072*D.Y));
                if(Texto[i]==0x207a)Linea2(X+.5*D.X,h-.38*D.X,X+.5*D.X,h+.38*D.X,Color,FMath::Max(1.,.072*D.Y));
                X+=D.X;
            }
            inicio=i+1;
        }
        return;
    }
    FSlateDrawElement::MakeText(L,++Z,Geo(X,Y,W-X,80),Texto,FuenteT,ESlateDrawEffect::None,AstraColor(Color));
}
double FAstraPintor::Parrafo(double X,double Y,double An,const FString& Frase,double T,uint32 Color,int32 MaxFilas,bool Centro,bool Negrita){
    TArray<FString> Pal;Frase.ParseIntoArrayWS(Pal);FString Fila;int32 F=0;
    for(int j=Pal.Num()-1;j>0;--j){
        const auto& Unidad=Pal[j];
        const bool Operador=j>=2&&Pal[j-2].Equals(TEXT("p"),ESearchCase::IgnoreCase)&&
            (Pal[j-1]==TEXT("=")||Pal[j-1]==TEXT("≤")||Pal[j-1]==TEXT("≥")||Pal[j-1]==TEXT("<")||Pal[j-1]==TEXT(">"));
        if(Operador){
            Pal[j-2]+=TEXT(" ")+Pal[j-1]+TEXT(" ")+Pal[j];Pal.RemoveAt(j-1,2);--j;continue;
        }
        const bool Medida=Pal[j-1].Len()>0&&FChar::IsDigit(Pal[j-1][Pal[j-1].Len()-1])&&
            (Unidad.StartsWith(TEXT("°C"))||Unidad.StartsWith(TEXT("µmol"))||Unidad.StartsWith(TEXT("mmol"))||
             Unidad.StartsWith(TEXT("mg/d"))||Unidad.StartsWith(TEXT("mL/"))||Unidad.StartsWith(TEXT("g/L"))||
             Unidad.StartsWith(TEXT("µm"))||Unidad.StartsWith(TEXT("mmHg")));
        if(Medida||Unidad.StartsWith(TEXT("%"))||Unidad.StartsWith(TEXT("‰"))){
            Pal[j-1]+=TEXT(" ");Pal[j-1]+=Pal[j];Pal.RemoveAt(j);
        }
    }
    double Paso=FMath::Max(T*1.77,(Letra->Measure(FString(TEXT("Ágj")),Fuente(T,Negrita)).Y/S)+1.);
    for(auto& P:Pal){
        FString B=Fila.IsEmpty()?P:Fila+TEXT(" ")+P;
        if(!Fila.IsEmpty()&&Mide(B,T,Negrita)>An-3.&&F<MaxFilas-1){
            Txt(X,Y,Fila,T,Color,Negrita,An,Centro?1:0);Y+=Paso;++F;Fila=P;
        }else Fila=B;
    }
    if(!Fila.IsEmpty()){Txt(X,Y,Fila,T,Color,Negrita,An,Centro?1:0);Y+=Paso;}
    return Y;
}
void FAstraPintor::Hit(double X,double Y,double An,double Al,const FString& Codigo){
    if(Codigo.Len())A.Areas.Add(FAstraPick{FSlateRect(float(X),float(Y),float(X+An),float(Y+Al)),Codigo});
}
void FAstraPintor::Boton(double X,double Y,double An,double Al,const FString& Et,const FString& Codigo,bool Activo,double T,uint32 Color){
    bool Hover=Cursor.X>X&&Cursor.Y>Y&&Cursor.X<X+An&&Cursor.Y<Y+Al;
    Caja(X,Y,An,Al,Activo?(Hover?0x9DF0D9:Menta):Hover?0x264A59:Clara);
    Txt(X+7,Y+(Al-T*1.62)*.5,Et,T,Activo?Fondo:(Color?Color:Blanco),Activo,An-14,1);
    Hit(X,Y,An,Al,Codigo);
}
void FAstraPintor::Imagen(FSlateBrush& B,double X,double Y,double An,double Al,double Ratio,double Zoom,FVector2D Pan){
    double w=FMath::Min(An,Al*Ratio)*Zoom,h=w/Ratio;
    L.PushClip(FSlateClippingZone(Geo(X,Y,An,Al)));
    FSlateDrawElement::MakeBox(L,++Z,Geo(X+(An-w)/2.+Pan.X,Y+(Al-h)/2.+Pan.Y,w,h),&B,ESlateDrawEffect::None,FLinearColor::White);
    L.PopClip();
}
FString FAstraPintor::Minutos(double t)const{
    return FString::Printf(TEXT("%02d:%02d"),int32(t)/60,int32(t)%60);
}

