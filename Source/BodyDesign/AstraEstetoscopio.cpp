#include "AstraProteinas.h"
#include "Rendering/Texture2DResource.h"

namespace AstraEstetoscopio {
static FColor Mapa(uint8 V){
    constexpr int N=6;
    static const FColor M[N]={FColor(8,20,35),FColor(18,38,70),FColor(26,78,115),FColor(62,171,174),FColor(252,190,103),FColor(255,242,185)};
    const double U=V*(N-1)/255.;int a=FMath::Min(N-2,int(U));
    auto Mix=[&](int x,int y){return uint8(FMath::Lerp(double(x),double(y),U-a));};
    return FColor(Mix(M[a].R,M[a+1].R),Mix(M[a].G,M[a+1].G),Mix(M[a].B,M[a+1].B));
}
static uint32 Tono(const FString& K){
    if(K==TEXT("I"))return 0x67D9C6;
    if(K==TEXT("E"))return 0x94B6FD;
    return K==TEXT("D")?0xFC9E8E:0xF4C36F;
}
static bool Cargar(FAstraProteinas& D,const AstraDatos::FObjeto& Ciclo){
    using namespace AstraDatos;
    FString Id=Cadena(Ciclo,TEXT("id"));
    if(Id==D.Banda&&D.Espectro.IsValid())return true;
    const auto& Z=Ciclo->GetObjectField(TEXT("espectro"));
    const int H=int(Z->GetNumberField(TEXT("filas"))),W=int(Z->GetNumberField(TEXT("columnas")));
    if(W<10||W>2048||H!=129)return false;
    TArray<uint8> F,Audio;
    const FString Bin=Cadena(Z,TEXT("archivo")),Pcm=Cadena(Ciclo,TEXT("archivo"));
    if(Bin!=Id+TEXT(".bin")||Pcm!=Id+TEXT(".pcm"))return false;
    if(!FFileHelper::LoadFileToArray(F,*Ruta(TEXT("proteinas/")+Bin))||F.Num()!=W*H)return false;
    if(!FFileHelper::LoadFileToArray(Audio,*Ruta(TEXT("proteinas/")+Pcm))||Audio.Num()!=2*int(Ciclo->GetNumberField(TEXT("muestras"))))return false;
    // Cada barra conserva el máximo absoluto de su intervalo de muestras audibles.
    // Los niveles del espectrograma proceden de la señal original, antes de la ganancia.
    D.Ondas.Reset();
    const int M=Audio.Num()/2;
    constexpr int n=720;
    for(int i=0;i<n;++i){
        int Pk=0;for(int j=i*M/n;j<(i+1)*M/n;++j){
            int Valor=Audio[j*2]+(int(Audio[j*2+1])<<8);
            if(Valor>=32768)Valor-=65536;
            Pk=FMath::Max(Pk,FMath::Abs(Valor));
        }
        D.Ondas.Add(Pk/32768.);
    }
    D.Calor.SetResourceObject(nullptr);
    D.Espectro.Reset(UTexture2D::CreateTransient(W,H,PF_B8G8R8A8));
    if(!D.Espectro.IsValid())return false;
    D.Espectro->SRGB=true;D.Espectro->NeverStream=true;D.Espectro->Filter=TF_Bilinear;
    auto& B=D.Espectro->GetPlatformData()->Mips[0].BulkData;
    FColor* Pix=static_cast<FColor*>(B.Lock(LOCK_READ_WRITE));
    for(int j=0;j<H;++j)for(int i=0;i<W;++i)Pix[j*W+i]=Mapa(F[(H-1-j)*W+i]);
    B.Unlock();D.Espectro->UpdateResource();
    D.Calor.SetResourceObject(D.Espectro.Get());D.Calor.DrawAs=ESlateBrushDrawType::Image;
    D.Banda=Id;
    return true;
}
}
void FAstraProteinas::DibujarEscucha(Pinta& P){
    using namespace AstraDatos;using namespace AstraEstetoscopio;
    const auto& K=PasoActual();
    const auto L=Lienzo;
    J Ciclo;
    for(auto& V:AudioDatos->GetArrayField(TEXT("ciclos")))if(Cadena(V->AsObject(),TEXT("id"))==K.Id)Ciclo=V->AsObject();
    if(!Ciclo||!AstraEstetoscopio::Cargar(*this,Ciclo))return;
    const bool Sil=K.Id==TEXT("sibilancia"),Cre=K.Id==TEXT("crepitantes");
    const double Dur=Ciclo->GetNumberField(TEXT("duracion"));
    const auto& Z=Ciclo->GetObjectField(TEXT("espectro"));
    const double Df=Z->GetNumberField(TEXT("df")),Dt=Z->GetNumberField(TEXT("dt"));
    const double X=L.X+106.,W=L.W-151.,Y=L.Y+L.H*.414,H=L.H*.366;
    const double U=W/Dur;
    const FString Elegida=Cadena(K.Datos,TEXT("marca"));
    const auto& DatosMarcas=Ciclo->GetArrayField(TEXT("marcas"));
    double Ini=0.,Ult=0.;const bool ConAudio=K.Datos->TryGetNumberField(TEXT("audioInicio"),Ini)&&K.Datos->TryGetNumberField(TEXT("audioFin"),Ult);
    const bool Oyendo=ConAudio&&T>=Ini&&T<=Ult;
    const double Sg=T-Ini;
    P.Txt(L.X+24.,L.Y+15,TEXT("ESTETOSCOPIO DIGITAL   /   ")+Cadena(Ciclo,TEXT("titulo")).ToUpper(),12,P.Menta,true,L.W*.7);
    P.Txt(L.X+L.W-244.,L.Y+13.,Oyendo?TEXT("ESCUCHÁ AHORA"):Num(Dur,3)+TEXT(" s"),13,Oyendo?P.Oro:P.Gris,true,219.,2);
    const double Yan=L.Y+55.;
    P.Txt(L.X+14,Yan+1,TEXT("Fase"),11.4,P.Gris,false,79.,2);
    P.Txt(L.X+14,Yan+35,TEXT("Sonido"),11.4,P.Gris,false,79.,2);
    P.Caja(X,Yan,W,28.,P.Clara);P.Caja(X,Yan+34,W,28.,P.Clara);
    P.Txt(X+W*.73,Yan+5,TEXT("Sin marca"),10.8,P.Gris,false,W*.27-12,2);
    if(!Sil&&!Cre)P.Txt(X+8,Yan+39,TEXT("Sin sonidos añadidos anotados"),10.8,P.Gris,false,W-12);
    const double Centro=Yan+112.;
    P.Txt(L.X+14,Centro-18,TEXT("Señal"),11.4,P.Gris,false,79.,2);
    P.Txt(L.X+14,Centro+1,TEXT("de audio"),11.4,P.Gris,false,79.,2);
    P.Linea2(X,Centro,X+W,Centro,P.Linea);
    double Pico=.001;for(double Nivel:Ondas)Pico=FMath::Max(Pico,Nivel);
    for(int i=0;i<Ondas.Num();++i){
        const double vx=X+W*(i+.5)/Ondas.Num(),dy=43.*Ondas[i]/Pico+.4;
        P.Linea2(vx,Centro-dy,vx,Centro+dy,P.Menta,1.04,.87f);
    }
    // Banda ampliada 0–1000 Hz. Los centros corresponden a c*dt y f*df.
    const double R=H/1000.;
    P.L.PushClip(FSlateClippingZone(P.Geo(X,Y,W,H)));
    FSlateDrawElement::MakeBox(P.L,++P.Z,P.Geo(X-.5*Dt*U,Y+H-128.5*Df*R,Dt*U*Espectro->GetSizeX(),129.*Df*R),&Calor,ESlateDrawEffect::None,FLinearColor::White);
    P.L.PopClip();
    for(int n=0;n<5;++n){
        const double yy=Y+H-n*250.*R;
        P.Txt(L.X+10.,yy-9.,Num(n*250.,0)+TEXT(" Hz"),11,P.Gris,false,83.,2);
        P.Linea2(X,yy,X+W,yy,0x8DA5BE,.8,.26f);
    }
    for(auto& V:DatosMarcas){
        const auto& E=V->AsObject();
        FString Id=Cadena(E,TEXT("tipo"));bool FaseMar=Id==TEXT("I")||Id==TEXT("E");
        double a=X+E->GetNumberField(TEXT("inicio"))*U,b=X+E->GetNumberField(TEXT("fin"))*U;
        double y=Yan+(FaseMar?0.:34.);
        uint32 C=Tono(Id);
        P.Caja(a,y,b-a,28.,C,.21f);
        P.Caja(a,y+25,b-a,3.,C);
        P.Txt(a+3,y+3,Cadena(E,TEXT("nombre")),11.2,C,true,b-a-6,1);
        if(Id==Elegida){
            for(double j:{a,b})P.Linea2(j,y+28,j,Y+H,C,1.35,.89f);
            P.Caja(a,Y,b-a,4.,C);
        }
    }

    if(Oyendo){
        double Pos=X+FMath::Clamp(Sg/Dur,0.,1.)*W;
        P.Linea2(Pos,Yan-4.,Pos,Y+H,0x0A141E,4.);
        P.Linea2(Pos,Yan-4.,Pos,Y+H,P.Blanco,2.);
        P.Caja(Pos-3.,Yan-4.,6.,6.,P.Blanco);
    }
    for(double v=0.;v<=Dur;v+=.5){
        P.Txt(X+U*v-26,Y+H+10,Num(v,1)+TEXT(" s"),10.5,P.Gris,false,52,1);
    }
    const double Y0=Y+H+49;
    P.Txt(X,Y0,TEXT("Tiempo en segundos"),11.2,P.Blanco,false,W*.39);
    double B0=X+W*.57;
    P.Txt(B0-65,Y0,TEXT("−80"),11,P.Gris,false,53,2);
    for(int i=0;i<120;++i){
        const FColor C=Mapa(uint8(255.*i/119.));
        P.Caja(B0+i*W*.31/120.,Y0+3.,W*.31/120.+.2,12.,(C.R<<16)|(C.G<<8)|C.B);
    }
    P.Txt(B0+.31*W+8.,Y0,TEXT("−20 dBFS"),11,P.Gris,false,W*.12);
    P.Txt(L.X+20,L.Y+L.H-30,TEXT("HF_Lung_V1   ·   Heroic-Faith Medical Science Co. Ltd.   ·   CC BY 4.0   ·   Recorte y nivel adaptado"),10.5,P.Gris,false,L.W-40.);
    const FString Mensaje=Sil?TEXT("El silbido aparece después de la inspiración. El registro carece de una marca de espiración."):Cre?TEXT("La marca de crepitantes abarca varios chasquidos breves durante la inspiración."):TEXT("Las barras muestran intervalos anotados por profesionales. Una zona sin marca no se clasifica automáticamente.");
    Ficha(P,TEXT("Registro de adulto"),Sil?TEXT("Sibilancia"):Cre?TEXT("Crepitantes"):TEXT("Referencia"),TEXT("Tramo anotado"),Sil?TEXT("1,12 a 2,83 s"):Cre?TEXT("0,00 a 0,76 s"):TEXT("Inspiración y espiración"),Mensaje,Sil?P.Oro:Cre?P.Rojo:P.Menta);
    P.Parrafo(Panel.X+24,Panel.Y+Panel.H-174,Panel.W-48,TEXT("Espectro ampliado de 0 a 1.000 Hz. El nivel de escucha se ajustó por registro. El color no mide el flujo de aire."),11.5,P.Gris,4);
    if(!P.A.Grabador)P.Boton(Panel.X+22.,Panel.Y+Panel.H-88.,Panel.W-44.,35.,TEXT("Repetir solo el sonido"),TEXT("pr.oir"),false,11.5,P.Oro);
    else if(Oyendo)P.Txt(Panel.X+24,Panel.Y+Panel.H-81.,TEXT("Escucha     ")+Num(Sg)+TEXT(" s"),13,P.Oro,true,Panel.W-48.);
}