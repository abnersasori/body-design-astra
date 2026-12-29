#include "AstraPantalla.h"
#include "AstraRetornoCardio.h"
#include "AstraEscalas.h"
#include "AstraPerspectiva.h"
#include "AstraFormas.h"
#include "AstraRutas.h"
#include "AstraRealidad.h"
#include "Circulacion.h"
#include "GameFramework/PlayerController.h"

namespace AstraInterfaz {
static FString Nombre(const FString& X){
    if(X==TEXT("normal"))return TEXT("Funcionamiento");
    if(X==TEXT("patologias"))return TEXT("Patologías");
    if(X==TEXT("farmacologia"))return TEXT("Farmacología");
    if(X==TEXT("analisis"))return TEXT("Análisis instrumental");
    if(X==TEXT("historia"))return TEXT("Historia experimental");
    return TEXT("Cirugía");
}
static FString Paso(int32 N){return FString::Printf(TEXT("%02d"),N);}
}
void AstraFilaClases(FAstraPintor&);
void AstraLateralUbicar(FAstraPintor&,double);
void AstraLeccionFarmaco(FAstraPintor&,double,double,double,double);
void FAstraPintor::Cabecera(){
    Caja(0,0,W,65,Fondo,.99f);Caja(0,64,W,1,Linea);
    if(A.Taller||!AstraRetornoCardio::Boton(*this)){
        const double X=33,Y=32;
        for(int32 j=0;j<6;j++){
            const double a=j*UE_DOUBLE_PI/3.,b=(j+1)*UE_DOUBLE_PI/3.;
            Linea2(X+15*FMath::Sin(a),Y+15*FMath::Cos(a),X+15*FMath::Sin(b),Y+15*FMath::Cos(b),Menta,2.);
            Linea2(X,Y,X+15*FMath::Sin(a),Y+15*FMath::Cos(a),Menta,1.,.64f);
        }
        Txt(63,6,TEXT("Anatomy Astra"),17,Blanco,true,191);
        Txt(64,36,TEXT("astra-corazon-03"),10.8,Menta,false,187);Hit(0,0,263,64,TEXT("indice"));
    }
    Caja(281,11,1,40,Linea);
    Boton(301,13,186,38,A.Cap().Grupo+TEXT("   +"),TEXT("indice"),A.Panel==TEXT("indice"),13);
    if(A.Panel==TEXT("piezas")&&AstraFormas::Leer(A).Id>=0)Boton(501,13,203,38,TEXT("Guía   ·   Dos modelos"),TEXT("tutor.iniciar"),true,12);
    else if(A.Panel.StartsWith(TEXT("lupa_"))||A.Panel==TEXT("aula.publicacion"))Boton(501,13,203,38,TEXT("Guía con voz"),TEXT("tutor.iniciar"),true,12);
    else if(A.EscalaVolver)Boton(501,13,203,38,TEXT("‹   Volver a mi escala"),TEXT("pr.regresar"),false,11,Oro);
    else if(A.Volver)Boton(501,13,203,38,TEXT("‹   Volver a mi punto"),TEXT("ver.retorno"),false,11,Oro);
    else if(A.Historial.Num())Boton(501,13,203,38,TEXT("‹   Vista anterior"),TEXT("volvercap"),false,11,Gris);
    else if(!A.MesaRA&&!A.Grabador)Boton(501,13,203,38,TEXT("Explorar escalas   E"),TEXT("pr.escalas"),false,12,Menta);
    else Txt(515,21,TEXT("ATLAS FUNCIONAL"),11,Tenue,true,190);
    double Z0=W-757;
    const FString Cod[]={TEXT("grafo"),TEXT("piezas"),TEXT("tc"),TEXT("pr.diagnostico"),TEXT("buscar"),TEXT("fuentes"),TEXT("salir")};
    const FString Et[]={TEXT("Conexiones"),TEXT("Piezas"),TEXT("Cortes TC"),TEXT("Diagnóstico"),TEXT("Buscar"),TEXT("Estudios"),TEXT("Volver al cuerpo")};
    double An[]={111,74,94,117,78,83,129};
    for(int32 i=0;i<7;++i){Boton(Z0,13,An[i],38,Et[i],Cod[i],A.Panel==Cod[i],11.7,i==6||i==3?Menta:Blanco);Z0+=An[i]+7;}
    if(A.Panel==TEXT("tc")||A.Panel==TEXT("piezas")||A.Panel.StartsWith(TEXT("lupa_"))||A.Panel.StartsWith(TEXT("aula.")))return;
    Caja(282,65,W-282,55,Tarjeta,.97f);
    AstraFilaClases(*this);
}
void FAstraPintor::Lateral(){
    Caja(0,65,282,H-65,Fondo,.99f);Caja(281,65,1,H-65,Linea);
    AstraRutas::Lateral(*this);
    const int32 Total=A.Menu.Num();
    const int32 Tope=FMath::Min(Total,A.Desplazamiento+FMath::Max(9,int32((H-444)/43)));
    for(int32 j=A.Desplazamiento;j<Tope;++j){
        const double Y=165+(j-A.Desplazamiento)*43;
        int32 K=A.Menu[j];bool Act=K==A.Actual;
        bool Sobre=Cursor.X>=0&&Cursor.X<275&&Cursor.Y>=Y&&Cursor.Y<Y+41;
        if(Act||Sobre)Caja(9,Y,262,41,Act?0x15413F:Clara);
        if(Act)Caja(9,Y,3,41,Menta);
        Txt(21,Y+11,AstraInterfaz::Paso(j+1),10,Act?Menta:Tenue,true);
        Txt(55,Y+10,A.RutaActiva>=0?AstraRutas::Etiqueta(A,K):A.Capitulos[K].Titulo,12,Act?Blanco:Gris,Act,207);
        Hit(9,Y,263,41,TEXT("C")+FString::FromInt(K));
    }
    if(Total>9){
        Boton(19,H-275,50,30,TEXT("‹"),TEXT("arriba"),false,15);
        Txt(76,H-269,FString::Printf(TEXT("%d – %d  /  %d"),A.Desplazamiento+1,Tope,Total),11,Gris,false,125,1);
        Boton(211,H-275,50,30,TEXT("›"),TEXT("abajo"),false,15);
    }
    double Y0=H-227;
    Caja(18,Y0,245,1,Linea);
    if(A.Cap().Id.StartsWith(TEXT("m_")))Boton(19,Y0+6,118,31,TEXT("Espalda 3D"),TEXT("ver.espalda"),false,10.6,Azul);
    else if(A.Cap().Id.StartsWith(TEXT("c_")))Boton(19,Y0+6,118,31,TEXT("Corazón 3D"),TEXT("ver.cardio"),false,10.6,Azul);
    else Txt(20,Y0+15,TEXT("EN ESTA VISTA"),10,Tenue,true);
    Boton(19,Y0+44,118,34,TEXT("Rótulos"),TEXT("rotulos"),A.VerCapas,11);
    Boton(144,Y0+44,118,34,TEXT("Enfocar"),TEXT("reiniciacam"),false,11);
    Boton(142,Y0+6,120,31,TEXT("Dónde estoy   M"),TEXT("ver.ubicacion"),false,10,Menta);
    AstraLateralUbicar(*this,Y0+88);
    Boton(19,Y0+134,A.Manual?151.:243.,35,TEXT("Entradas y salidas"),TEXT("ficha"),false,11,Menta);
    if(A.Manual)Boton(176,Y0+134,86,35,TEXT("Restaurar"),TEXT("inicial"),false,10,Oro);
    if(!A.MesaRA&&!A.Grabador)Boton(19,H-45,243,32,TEXT("Escalas y funcionamiento    E"),TEXT("pr.escalas"),false,11,Gris);
    else Txt(20,H-30,TEXT("Arrastrar para girar   /   Rueda para zoom"),10,Tenue,false,242);
}
void FAstraPintor::Rotulos(){
    if(!A.VerCapas||!A.A||!A.Cam.IsValid())return;
    const APlayerController* PC=A.A->GetWorld()->GetFirstPlayerController();if(!PC)return;
    int32 Wx=0,Hy=0;PC->GetViewportSize(Wx,Hy);if(!Wx||!Hy)return;
    double Izq=A.VistaLimpia?0:282;
    const double Lim=A.Cap().Seccion==TEXT("farmacologia")?Izq+(W-Izq)*.573:W;
    TArray<FVector2D> Ya;
    for(const auto& R:A.E.Rotulos){
        FVector2D P;
        if(!PC->ProjectWorldLocationToScreen(R.Ancla,P))continue;
        P.X*=W/Wx;P.Y*=H/Hy;
        if(P.X<Izq+8.||P.X>Lim-5.||P.Y<(A.VistaLimpia?8.:123.)||P.Y>H-(A.VistaLimpia?94.:175.))continue;
        const bool Iz=R.Lado<0;
        double An=FMath::Clamp(Mide(R.Texto,12,true)+32.,109.,(Lim-Izq)*.246);
        double X=Iz?Izq+30.:Lim-An-28.;
        double CY=FMath::Clamp(H*.49-R.Altura*(H-298.)/17.8,206.,H-260.);
        for(int32 i=0;i<6;i++){
            bool Repite=false;for(FVector2D Z0:Ya)if(FMath::Abs(CY-Z0.Y)<42.&&FMath::Abs(X-Z0.X)<310.){Repite=true;break;}
            if(!Repite)break;
            CY+=CY<H-309?46:-51;
        }
        Ya.Add(FVector2D(X,CY));
        const double Fin=Iz?X+An:X,Q=Fin+(Iz?25:-25);
        Linea2(P.X,P.Y,Q,CY,R.Color,1.25,.78f);Linea2(Q,CY,Fin,CY,R.Color,1.25,.8f);
        Caja(P.X-3,P.Y-3,6,6,R.Color);Caja(X,CY-18,An,36,Fondo,.94f);
        Caja(Iz?X:X+An-3,CY-18,3,36,R.Color);
        Txt(X+12,CY-10,R.Texto,12,Blanco,true,An-24,1);
    }
}
void FAstraPintor::Reproductor(){
    const auto& C=A.Cap();
    double Iz=A.VistaLimpia?0.:282.,An=W-Iz;
    double AltoPie=A.VistaLimpia?100:172;
    double Y=H-AltoPie;
    Caja(Iz,Y,An,AltoPie,Fondo,.975f);
    if(!A.OcultarTexto&&A.Tiempo>=C.Inicio[0]-.12){
        const FString& F=C.Frases[A.E.Frase];
        Parrafo(Iz+47,Y+15,An-94,F,A.VistaLimpia?17.:15.,Blanco,3,true);
    }else if(!A.OcultarTexto){
        Txt(Iz+32,Y+29,C.Bajada,15,Gris,true,An-64,1);
    }
    const double B=A.VistaLimpia?H-3:H-74;
    Caja(Iz,B,An,4,Linea);Caja(Iz,B,An*A.E.U,4,Menta);
    for(double At:C.Inicio)Caja(Iz+An*At/C.Duracion,B-2,1,8,Blanco,.7f);
    Hit(Iz,B-11,An,25,TEXT("pulsa"));
    if(A.VistaLimpia){
        Hit(Iz,Y,An,84,TEXT("pausa"));
        if(!A.Grabador&&(A.Pausa||Cursor.Y<100))Boton(W-165,20,140,36,TEXT("Salir de cine"),TEXT("cine"));
        return;
    }
    const double Bar=H-55;double X=Iz+19;
    auto B1=[&](const FString& Et,double L0,const FString& Code,bool Act=false){
        Boton(X,Bar,L0,37,Et,Code,Act,11);X+=L0+7;
    };
    B1(TEXT("Anterior"),88,TEXT("anterior"));B1(A.Pausa?TEXT("Reproducir"):TEXT("Pausa"),108,TEXT("pausa"),true);
    B1(TEXT("Repetir"),78,TEXT("reinicia"));B1(TEXT("Siguiente"),96,TEXT("siguiente"));
    Txt(X+9,Bar+8,Minutos(A.Tiempo)+TEXT("  /  ")+Minutos(C.Duracion),12,Gris,false,135);
    X=W-575;B1(TEXT("‹ Frase"),83,TEXT("prevfrase"));B1(TEXT("Frase ›"),83,TEXT("posfrase"));
    B1(TEXT("Voz"),67,TEXT("voz"),A.Voz);
    B1(TEXT("Subtítulos"),99,TEXT("sub"),!A.OcultarTexto);B1(TEXT("Continuo"),105,TEXT("auto"),A.Auto);
    B1(TEXT("−"),38,TEXT("zoom-"));B1(TEXT("+"),38,TEXT("zoom+"));
}
#if !UE_BUILD_SHIPPING
void AstraCartela(FAstraPintor& P);
#endif
void AstraPleuraPanel(FAstraPintor& P,double Iz,double T,double An,double B);
void AstraCorteGlut(FAstraPintor&,double,double,double,double);
void AstraPanelPH(FAstraPintor&,double,double,double,double);
bool AstraMesa(FAstraPintor&);
void AstraLaminaRinger(FAstraPintor&,double,double,double,double);
void AstraLaminaMalpighi(FAstraPintor&,double,double,double,double);
void AstraRecreacion(FAstraPintor&,double,double,double,double);
void FAstraPintor::Pintar(){
#if !UE_BUILD_SHIPPING
    if(A.Grabador&&A.Cap().Seccion==TEXT("cine")){AstraCartela(*this);return;}
#endif
    if(A.MesaRA&&AstraRealidad::Pintar(*this))return;
    if(!A.VistaLimpia||A.Panel.Len())Cabecera();
    if(AstraMesa(*this))return;
    if(A.Panel==TEXT("piezas")){ListaPiezas();return;}
    if(A.Panel==TEXT("tc")){Cortes();return;}
    if(A.Alfa>0)Caja(0,120,W,H-120,Fondo,float(FMath::Min(1.,A.Alfa*2.5)));
    const double Iz=A.VistaLimpia?0.:282.,T=A.VistaLimpia?0.:120.,B=H-(A.VistaLimpia?100.:172.);
    const double An=W-Iz;
    bool TieneFoto=A.Foto.IsValid()&&!A.Mapa.Guiado;
    const bool EsTC=A.Cap().Id==TEXT("p_tc")||A.Cap().Id==TEXT("r_tc");
    if(A.Cap().Id==TEXT("p_pleura")){AstraPleuraPanel(*this,Iz,T,An,B);}
    else if(A.Cap().Id.StartsWith(TEXT("eco_"))){PintarEco(Iz,T,An,B);}
    else if(TieneFoto&&A.IdFoto.StartsWith(TEXT("ev_visceral_"))){PintarVisceral(Iz,T,An,B);}
    else if(TieneFoto&&(A.Cap().Id==TEXT("p_micro")||A.Cap().Id==TEXT("m_fdg")))AstraLectura(*this,Iz,T,An,B);
    else if(TieneFoto&&A.Cap().Id==TEXT("p_malpighi"))AstraLaminaMalpighi(*this,Iz,T,An,B);
    else if(TieneFoto&&A.IdFoto==TEXT("ringer1883"))AstraLaminaRinger(*this,Iz,T,An,B);
    else if(TieneFoto){
        Caja(Iz,T,An,B-T,0x050C12);
        double Aumento=A.Zoom;
        FVector2D Desplazar=A.MoverFoto;
        if(A.VistaLimpia){
            double U=FMath::SmoothStep(.07,.82,A.E.U);
            double K=A.Cap().Id==TEXT("p_micro")?.54:A.Cap().Id==TEXT("r_podocitos")?.32:.15;
            Aumento*=1.+K*U;
            Desplazar.X+=(A.Cap().Id==TEXT("r_podocitos")?-130.:31.)*U;
            Desplazar.Y+=B*.038*FMath::Sin(2.*UE_DOUBLE_PI*A.E.U);
        }
        Imagen(A.PincelFoto,Iz+7,T+4,An-14,B-T-8,double(A.Foto->GetSizeX())/A.Foto->GetSizeY(),Aumento,Desplazar);
        double L0=FMath::Min(An-36,Mide(A.Cap().Credito,10)+30.);
        Caja(Iz+12,B-38,L0,32,Fondo,.9f);Txt(Iz+25,B-32,A.Cap().Credito,10,Gris,false,L0-25);
    }
    if(EsTC&&A.TC.Textura.IsValid()){
        auto& R=A.TC;
        A.PincelTC.SetResourceObject(R.Textura.Get());A.PincelTC.DrawAs=ESlateBrushDrawType::Image;
        double AnTC=FMath::Min(An*.4,B-T-164.);
        Caja(W-AnTC-27,T+70,AnTC+5,AnTC+4,Fondo,.9f);
        Imagen(A.PincelTC,W-AnTC-25,T+72,AnTC,AnTC,double(R.W)/R.H);
        Txt(W-AnTC-25,T+AnTC+80,FString::Printf(TEXT("Axial   %d / %d     ·     1,5 mm"),R.Pos+1,R.Limite()),11,Menta,true);
    }
    const bool EsMicroTC=A.Cap().Id==TEXT("p_microtc");
    if((EsMicroTC||A.Cap().Id.StartsWith(TEXT("rm_")))&&A.TexturaRM.IsValid()){
        double LadoRM=FMath::Min(An*.39,B-T-(A.VistaLimpia?165.:226.)),X=W-LadoRM-35,Y=T+64;
        Caja(X-3,Y-3,LadoRM+6,LadoRM+7,0x162B37);
        Imagen(A.PincelRM,X,Y,LadoRM,LadoRM,1.);
        if(EsMicroTC){
            double U=X+14,V=Y+LadoRM-23,BarraMicras=LadoRM*50./540.8;
            Caja(U-6,V-12,BarraMicras+69,25,0x081A24,.88f);
            Caja(U,V-1,BarraMicras,3,0xFFFFFF);Caja(U,V-5,1,11,0xFFFFFF);Caja(U+BarraMicras-1,V-5,1,11,0xFFFFFF);
            Txt(U+BarraMicras+8,V-9,TEXT("50 µm"),11,0xFFFFFF,true);
        }
        Txt(X,Y+LadoRM+10,A.LeyendaRM,11,Menta,true,LadoRM);
        if(!A.VistaLimpia){
            Caja(X,Y+LadoRM+43,LadoRM,4,Linea);
            if(A.CorteRM>=0)Caja(X+A.CorteRM*LadoRM*.01-4,Y+LadoRM+38,8,14,Menta);
            Hit(X,Y+LadoRM+30,LadoRM,27,TEXT("rm_nivel"));
            Boton(X,Y+LadoRM+59,LadoRM*.46,31,TEXT("Seguir guion"),TEXT("rm_auto"),A.CorteRM<0,10);
            Boton(X+LadoRM*.49,Y+LadoRM+59,LadoRM*.51,31,TEXT("Segmentación"),TEXT("rm_mascara"),A.MascaraRM,10);
        }
    }
    if(!A.VistaLimpia)Lateral();
    if(!TieneFoto||A.Cap().Id==TEXT("p_pleura"))Rotulos();
    if(A.Tasa<.5) { Caja(Iz+24,T+95,222,32,Fondo,.87f);Txt(Iz+35,T+101,TEXT("Cámara lenta   /   0,20 ×"),11,Menta,true); }
    auto& C=A.Cap();
    if(A.VistaLimpia){
        Caja(26,22,FMath::Min(W*.60,580.),78,Fondo,.86f);
        Txt(43,32,C.Grupo.ToUpper()+TEXT("   /   ")+AstraInterfaz::Nombre(C.Seccion).ToUpper(),11,Menta,true,520.);
        Txt(42,53,C.Titulo,19,Blanco,true,525.);
        Txt(W-248,28,TEXT("ANATOMY  /  ASTRA"),12,Blanco,true,217.,2);
    }else{
        Txt(Iz+28,T+15,C.Bajada,16,Blanco,true,An-337.);
        Txt(W-295,T+19,C.Tipo.ToUpper(),10,Menta,true,268,2);
    }
    if(!TieneFoto&&A.VerCapas&&A.E.Valores.Num()>0&&C.Seccion!=TEXT("farmacologia")){
        double Dim=FMath::Min(312.,(An-50)/3.),Y=B-63.;
        int32 Cant=FMath::Min(3,A.E.Valores.Num());
        for(int32 j=0;j<Cant;j++){
            const auto& V=A.E.Valores[j];
            double X=Iz+(An-Dim*Cant)*.5+Dim*j;
            Caja(X+2,Y,Dim-5,53,Fondo,.94f);
            Txt(X+16,Y+5,V.Clave,10,Gris,false,Dim-32);
            Txt(X+15,Y+22,V.Valor,14,V.Color,true,Dim-30);
        }
    }
    if(C.Id==TEXT("p_presion")&&A.VerCapas&&A.E.Frase>=4){
        double Ancho=FMath::Min(282.,An*.218),X=W-Ancho-27,Y=B-247.,Al=141;
        Caja(X,Y,Ancho,Al,Fondo,.94f);
        Txt(X+14,Y+12,TEXT("Flujo de aire    /    L/s"),11,Gris,true,Ancho-22);
        const double Yc=Y+85;
        Linea2(X+12,Yc,X+Ancho-12,Yc,Tenue,1.);
        Caja(X+12,Y+40,1,85,Linea);
        for(int j=1;j<5;j++)Caja(X+12+(Ancho-24)*j/5.,Y+41,1,82,Linea,.8f);
        Txt(X+18,Y+37,TEXT("+"),10,Gris,true);
        Txt(X+18,Y+111,TEXT("−"),10,Gris,true);
        if(A.Traza.Num()>1){
            const double Anterior=A.Traza.Last().Key;
            auto Pt=[&](int32 J){
                const auto P=A.Traza[J];
                return FVector2D(X+Ancho-12.-(Anterior-P.Key)*(Ancho-24.)/8.,Yc-40.*FMath::Clamp(P.Value/.52,-1.,1.));};
            for(int j=1;j<A.Traza.Num();j++){
                auto P=Pt(j-1),Q=Pt(j);if(P.X<X+12.)continue;
                Linea2(P.X,P.Y,Q.X,Q.Y,A.Traza[j].Value>=0?Menta:Oro,2.);
            }
            auto Q=Pt(A.Traza.Num()-1);Caja(Q.X-3,Q.Y-3,6,6,Blanco);
        }
    }
    if(!A.VistaLimpia&&C.Id.StartsWith(TEXT("p_"))&&C.Seccion==TEXT("normal")&&(C.Id==TEXT("p_aire")||C.Id==TEXT("p_presion"))){
        Boton(Iz+23,B-120,105,34,TEXT("Pulmones"),TEXT("capa.pulmon"),A.Capaz(TEXT("pulmon")),10);
        Boton(Iz+135,B-120,98,34,TEXT("Vasos"),TEXT("capa.vasos"),A.Capaz(TEXT("vasos")),10);
        Boton(Iz+240,B-120,101,34,TEXT("Corazón"),TEXT("capa.corazon"),A.Capaz(TEXT("corazon")),10);
    }
    if(C.Id==TEXT("c_conjunto")||C.Id==TEXT("c_reserva"))PanelConjunto(Iz,T,An,B);
    if(!A.VistaLimpia && C.Id==TEXT("p_oido")){
        const TCHAR* Muestras[]={TEXT("Normal"),TEXT("Roncus"),TEXT("Sibilancia"),TEXT("Crepitantes")};
        for(int32 k=0;k<4;k++)Boton(Iz+An*.5-253+k*128,B-108,119,32,Muestras[k],TEXT("O")+FString::FromInt(k),A.E.Frase==k*2+1,10);
    }
    A.Mapa.Pintar(*this,Iz,T,An,B);
    AstraCorteGlut(*this,Iz,T,An,B);
    AstraPanelPH(*this,Iz,T,An,B);
    AstraLeccionFarmaco(*this,Iz,T,An,B);
    AstraRecreacion(*this,Iz,T,An,B);
    Reproductor();
    if(A.Grabador&&A.VistaLimpia){
        // Transición de luz durante los silencios. La locución completa queda legible.
        const double U=FMath::Min(A.Tiempo,C.Duracion-A.Tiempo);
        if(U<.62)Caja(0,0,W,H,0x040B10,float(.86*(1.-FMath::SmoothStep(.0,.62,U))));
    }
    if(A.Panel.Len()){
        Caja(0,65,W,H-65,0x02070D,.85f);A.Areas.RemoveAll([](const FAstraPick& X){return X.Caja.Top>63;});
        if(A.Panel==TEXT("grafo"))Grafo();
        else if(A.Panel==TEXT("buscar"))Busqueda();
        else Documentos();
        Boton(W-160,88,121,37,TEXT("Cerrar   ×"),TEXT("atras"),false,12);
    }
}

