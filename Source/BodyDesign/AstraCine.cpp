#include "AstraPantalla.h"

// Las entradas de acto solo se generan durante la captura sin interfaz de uso.
// La geometría se calcula dentro del mismo mundo y la misma proyección de Unreal.
#if !UE_BUILD_SHIPPING
void AstraOrganeloCine(FAstraEscena& E,double Proporcion);
void AstraObjetoCine(FAstraAtlas& A)
{
    FAstraDibujo& E=A.E;
    using V=FVector;
    const auto& Modelo=A.Cap().Alteracion;
    const double Giro=FMath::SmoothStep(-.25,1.25,E.U);
    double D=43.-4.1*Giro;
    double Yaw=-62.-57.*Giro;
    double Pitch=11.-7.*Giro;
    if(Modelo==TEXT("hematíe")){
        const bool Cierre=A.Cap().Id==TEXT("acto_15");
        const double K=Cierre?1.-Giro:Giro;
        E.Hematie(V(.12,.1,.5*FMath::Sin(E.T*.27)),5.82,.925,FRotator(-21.+K*34.,-28.+13.*K,27.+K*42.));
        Yaw=-77.-K*22.;Pitch=10.;D=41.-4.*K;
    }else if(Modelo==TEXT("mitocondria")){
        const bool Abre=A.Cap().Id==TEXT("acto_04");
        AstraOrganeloCine(E,Abre?FMath::SmoothStep(.06,.72,E.U):1.);
        Yaw=-75.-27.*Giro;Pitch=6.+5.*Giro;
        D=46.-6.*Giro;
    }else if(Modelo==TEXT("lobulos")||Modelo==TEXT("torax")){
        const bool Lobulo=Modelo==TEXT("lobulos");
        const V Centro=Lobulo?V(-62.,0.,164.):V(0.,0.,166.);
        const double L=Lobulo?.042:.037;
        auto Monta=[&](const TCHAR* Clave,uint32 Tinte, double Escala=1.){
            auto* O=A.TC.Busca(Clave);
            if(O&&O->Caso==TEXT("s0667"))A.TC.Dibujar(E,Clave,Centro,V(L*Escala),Tinte,(O->Centro-Centro)*L*(1.-Escala));
        };
        const double Resp=.986+.034*FMath::Clamp(E.Flujo.Volumen/.5,0.,1.);
        E.Capa=Lobulo?0:1;
        Monta(TEXT("lung_upper_lobe_right"),Lobulo?0xED9866:0xCF897B,Resp);
        Monta(TEXT("lung_middle_lobe_right"),Lobulo?0xB4656A:0xBE7566,Resp);
        Monta(TEXT("lung_lower_lobe_right"),Lobulo?0xA65758:0xC97662,Resp);
        if(!Lobulo){
            Monta(TEXT("lung_upper_lobe_left"),0xCF897B,Resp);
            Monta(TEXT("lung_lower_lobe_left"),0xC97662,Resp);
            E.Capa=0;
            Monta(TEXT("heart"),0xCC4843,.97+.03*FMath::Cos(E.Flujo.Latido*UE_DOUBLE_PI*2.));
            Monta(TEXT("pulmonary_vein"),0xC05246);
            Monta(TEXT("trachea"),0xD7AC93);
        }
        E.Capa=0;
        Yaw=Lobulo?-62.+49.*Giro:-74.-35.*Giro;Pitch=Lobulo?14.:6.;D=Lobulo?42.-2.*Giro:42.-3.*Giro;
    }else{
        const bool Pulsa=Modelo==TEXT("coronaria");
        const FString Clave=Pulsa?TEXT("heart"):Modelo;
        const bool Medula=Clave==TEXT("brain");
        const bool Estrecho=Clave==TEXT("iliopsoas_left");
        uint32 Tinte=Clave==TEXT("heart")?0xE0655D:Medula?0xE5B7A5:Clave==TEXT("hip_right")?0xE8D3AD:
            Clave==TEXT("liver")?0xA5534A:Clave.StartsWith(TEXT("lung_"))?0xE08A70:Estrecho?0xC95349:0xD86959;
        if(Clave==TEXT("spleen"))Tinte=0xAC515E;
        if(Clave==TEXT("pancreas"))Tinte=0xE2AB69;
        if(Clave==TEXT("thyroid_gland"))Tinte=0xD97569;
        if(Clave==TEXT("stomach"))Tinte=0xD88577;
        if(Clave==TEXT("femur_right"))Tinte=0xE6D6B2;
        const double Escala=Pulsa?1.-.035*(1.-FMath::Cos(E.Flujo.Latido*UE_DOUBLE_PI*2.)):1.;
        E.Tomografia(Clave,V(0.),(Estrecho?12.:11.4)*Escala,Tinte);
        if(Medula){Yaw=-108.-64.*Giro;Pitch=9.+12.*Giro;}
        if(Estrecho)Yaw=-33.-67.*Giro;
        if(Clave==TEXT("kidney_right"))Yaw=-120.-50.*Giro;
        if(Clave==TEXT("hip_right"))Yaw=-63.+44.*Giro;
        if(Pulsa)Yaw=-123.+51.*Giro;
    }
    E.Camara(V(0.),D*(A.Cap().Id.StartsWith(TEXT("acto_fuente_"))?1.19:1.105),Yaw,Pitch);
}

void AstraCartela(FAstraPintor& P)
{
    const auto& A=P.A;
    const auto& C=A.Cap();
    const double W=P.W,H=P.H,U=A.E.U,T=A.E.T,X=.067*W;
    const bool Fuentes=C.Id.StartsWith(TEXT("acto_fuente_"));
    const bool Ultima=C.Id==TEXT("acto_fuente_07");
    const double Entrada=FMath::SmoothStep(.05,1.65,T);
    constexpr uint32 Hielo=0xEAF4F9,Verde=0x82E7CC,Gris=0xACC3CA,Base=0x050E16;
    // Sombra graduada en el espacio de lectura. No se cubre la geometría.
    P.Caja(0,0,W*.318,H,Base,.91f);
    for(int32 K=0;K<112;K++){
        const double B=K/112.;
        P.Caja(W*(.318+.305*B),0,.305*W/112.+.045,H,Base,float(.91*(1.-FMath::SmoothStep(0.,1.,B))));
    }
    P.Txt(X,64,TEXT("ANATOMY   /   ASTRA"),15,Hielo,true);
    P.Caja(X,111,110.*Entrada,2.1,Verde);
    P.Caja(X+110.,111,W*.305,1.,0x263D44);
    if(Fuentes){
        P.Txt(X,169,C.Grupo.ToUpper(),14,Verde,true,575.);
        P.Txt(X-3.,206.+12.*(1.-Entrada),C.Titulo,36,Hielo,true,W*.405);
        TArray<FString> Creditos;
        C.Bajada.ParseIntoArray(Creditos,TEXT("|"));
        for(int32 J=0;J+1<Creditos.Num();J+=2){
            const double Altura=312.+J*57.;
            P.Caja(X,Altura-7.,W*.37,1.,0x35505C,.67f);
            P.Txt(X,Altura+9.,Creditos[J],16,Hielo,true,W*.389);
            P.Txt(X,Altura+45.,Creditos[J+1],14,Gris,false,W*.389);
        }
    }else{
    const double Y=H*.297;
    P.Txt(X,Y-57.,C.Grupo.ToUpper(),15,Verde,true);
    double Tam=57.;
    Tam*=FMath::Min(1.,(W*.403)/FMath::Max(P.Mide(C.Titulo,Tam,true),P.Mide(C.Bajada,Tam,true)));
    P.Txt(X-3.,Y+16.*(1.-Entrada),C.Titulo,Tam,Hielo,true,W*.413);
    P.Txt(X-3.,Y+Tam*1.52+20.*(1.-Entrada),C.Bajada,Tam,Hielo,true,W*.413);
    P.Parrafo(X,Y+Tam*3.38+13.,W*.365,C.Tipo,19,Gris,2);
    // Cada punto se corresponde con el cambio real de parte, al margen de su duración.
    const int32 I=FCString::Atoi(*C.Id.Right(2))-1;
    const bool PorTema=C.Id.StartsWith(TEXT("acto_caso_"));
    const int32 Partes=PorTema?FMath::Clamp(FCString::Atoi(*C.Id.Right(5).Left(2)),1,14):14;
    if(!Ultima&&Partes>1)for(int32 K=0;K<Partes;++K){
        double Iz=X+K*(PorTema?44.:30.);
        P.Caja(Iz,H-204.,K==I?24.:13.,K==I?4.:2.,K>I?0x36505B:K==I?Verde:0x739B9B);
    }
    }
    P.Txt(X,H-162.,C.Credito,12,Gris,false,W*.415);
    P.Caja(0,H-112.,W,112.,Base,.87f);
    if(A.E.Frase>=0&&C.Frases.IsValidIndex(A.E.Frase)&&T>=C.Inicio[A.E.Frase]-.12&&C.Duracion-T>.75)
        P.Parrafo(W*.087,H-97.,W*.826,C.Frases[A.E.Frase],18,Hielo,3,true);
    P.Caja(0,H-3.,W*U,3.,Verde);
    const double Negro=1.-FMath::Min(FMath::SmoothStep(.0,.94,T),FMath::SmoothStep(0.,Ultima?1.75:.85,C.Duracion-T));
    if(Negro>.001)P.Caja(0,0,W,H,0x000000,float(Negro));
}
#endif

