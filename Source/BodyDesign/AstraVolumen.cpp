#include "AstraVolumen.h"
#include "ImageUtils.h"
#include "Rendering/Texture2DResource.h"
namespace AstraDatos {
bool FSerie::Abrir(){
    if(Lista.Num())return true;
    const auto R=Leer(TEXT("TC/volumen.json")); if(!R)return false;
    if(!FFileHelper::LoadFileToArray(Bin,*Ruta(TEXT("TC/volumen.bin"))))return false;
    FFileHelper::LoadFileToArray(Mascaras,*Ruta(TEXT("TC/mascaras.bin")));
    for(auto& J:R->GetArrayField(TEXT("casos"))){
        auto O=J->AsObject();const FVector D=Vector(O,TEXT("dim"));
        Dimensiones.Add(Cadena(O,TEXT("id")),FIntVector(int32(D.X),int32(D.Y),int32(D.Z)));
    }
    const auto Encuadres=Leer(TEXT("TC/encuadres.json"));
    for(auto& J:R->GetArrayField(TEXT("piezas"))){
        auto O=J->AsObject();FPiezaTC P;
        P.Id=Cadena(O,TEXT("id"));P.Nombre=Cadena(O,TEXT("organo"));P.Caso=Cadena(O,TEXT("caso"));
        P.Indice=O->GetIntegerField(TEXT("indice"));P.Grupo=O->GetIntegerField(TEXT("grupo"));
        P.Color=O->GetIntegerField(TEXT("color")); P.Centro=Vector(O,TEXT("centro"));
        P.Corte=Vector(O,TEXT("corte"));P.Tam=Vector(O,TEXT("tam"));
        P.CentroVista=P.Centro;P.TamVista=P.Tam;
        if(Encuadres&&Encuadres->HasField(P.Id)){
            auto D=Encuadres->GetObjectField(P.Id);
            P.CentroVista=Vector(D,TEXT("centro"));P.TamVista=Vector(D,TEXT("tam"));
            P.Corte=Vector(D,TEXT("corte"));
        }
        P.Ml=O->GetNumberField(TEXT("ml"));P.MallaMl=O->GetNumberField(TEXT("ml_malla"));
        P.Error=O->GetNumberField(TEXT("diferencia_pct"));P.D95=O->GetNumberField(TEXT("d95_mm"));
        P.Parcial=O->GetBoolField(TEXT("parcial"));
        if(O->HasField(TEXT("mascara_inicio"))){
            P.InicioMascara=O->GetIntegerField(TEXT("mascara_inicio")); P.BytesMascara=O->GetIntegerField(TEXT("mascara_bytes"));
            const FVector I0=Vector(O,TEXT("mascara_origen")),T0=Vector(O,TEXT("mascara_dim"));
            P.OrigenMascara=FIntVector(int32(I0.X),int32(I0.Y),int32(I0.Z));
            P.TamMascara=FIntVector(int32(T0.X),int32(T0.Y),int32(T0.Z));
        }
        P.Inicio=O->GetIntegerField(TEXT("inicio"));P.NV=O->GetIntegerField(TEXT("nv"));P.NT=O->GetIntegerField(TEXT("nt"));
        if(P.NV<1||P.NT<1||P.Inicio<0||P.Inicio+12ll*(P.NV+P.NT)>Bin.Num())continue;
        PorId.Add(P.Id,Lista.Num());Lista.Add(MoveTemp(P));
    }
    return !Lista.IsEmpty();
}
FPiezaTC* FSerie::Busca(const FString& Key){
    auto K=PorId.Find(Key);if(!K)return nullptr;
    auto& P=Lista[*K];if(P.V.Num())return &P;
    const uint8* Inicio=Bin.GetData()+P.Inicio;
    const float* D=reinterpret_cast<const float*>(Inicio);
    P.V.Reserve(P.NV);P.N.AddZeroed(P.NV);P.I.SetNumUninitialized(P.NT*3);
    for(int32 j=0;j<P.NV;j++)P.V.Add(FVector(D[3*j],D[3*j+1],D[3*j+2]));
    FMemory::Memcpy(P.I.GetData(),Inicio+12*P.NV,12*P.NT);
    for(int32 j=0;j<P.I.Num();j+=3){
        int32 a=P.I[j],b=P.I[j+1],c=P.I[j+2];
        if(!P.V.IsValidIndex(a)||!P.V.IsValidIndex(b)||!P.V.IsValidIndex(c)){P.V.Reset();P.N.Reset();P.I.Reset();return nullptr;}
        const FVector N=(P.V[b]-P.V[a])^(P.V[c]-P.V[a]);
        P.N[a]+=N;P.N[b]+=N;P.N[c]+=N;
    }
    for(FVector& N:P.N)if(!N.Normalize())N=FVector::UpVector;
    return &P;
}
void FSerie::Dibujar(FAstraDibujo& Mundo,const FString& Key,FVector Centro,FVector Escala,uint32 Tinte,FVector Delta,FRotator Rot){
    if(auto* P=Busca(Key))Mundo.Superficie(P->V,P->N,P->I,Tinte?Tinte:P->Color,Delta-Rot.RotateVector(Centro*Escala),Escala,Rot);
}
void FSerie::Eligir(int32 Indice){
    if(!Lista.IsValidIndex(Indice))return;
    Activo=Indice;
    const auto& P=Lista[Indice];
    Pos=int32(P.Corte[Eje()]);
    if(CasoActivo!=P.Caso){
        Voxel.Empty();
        if(!FFileHelper::LoadFileToArray(Voxel,*Ruta(TEXT("TC/")+P.Caso+TEXT(".vox"))))return;
        CasoActivo=P.Caso;Anterior=-1;
    }
    Actualizar();
}
void FSerie::CambiarPlano(int32 Nuevo){
    Plano=FMath::Clamp(Nuevo,0,2);
    if(Lista.IsValidIndex(Activo)){Pos=int32(Lista[Activo].Corte[Eje()]);Actualizar();}
}
int32 FSerie::Limite()const{
    auto* D=Dimensiones.Find(CasoActivo);
    return D?(*D)[Eje()]:1;
}
void FSerie::Desplazar(int32 N){Pos=FMath::Clamp(Pos+N,0,Limite()-1);Actualizar();}
void FSerie::Actualizar(){
    if(Pos==Anterior&&Plano==PlanoAnterior&&PiezaAnterior==Activo&&MaskAnt==Mascara&&VentanaAnt==Ventana)return;
    if(!Lista.IsValidIndex(Activo)||!Dimensiones.Contains(CasoActivo))return;
    auto& P=Lista[Activo];auto D=Dimensiones[CasoActivo];
    const int32 Cuenta=D.X*D.Y*D.Z;if(Voxel.Num()!=Cuenta*3 || Pos<0 || Pos>=Limite())return;
    int32 X=Plano==2?D.Y:D.X,Y=Plano==0?D.Y:D.Z;
    const int16* HU=reinterpret_cast<const int16*>(Voxel.GetData());const uint8* Etiquetas=Voxel.GetData()+Cuenta*2;
    const bool Aire=Ventana==1 || (Ventana==0&&P.Grupo==1),Hueso=Ventana==3||(Ventana==0&&P.Grupo==9);
    double Amplitud=Aire?1500.:Hueso?1800.:390.,Nivel=Aire?-500.:Hueso?450.:45.;
    TArray<FColor> Pixels;Pixels.SetNumUninitialized(X*Y);
    for(int32 j=0;j<Y;j++)for(int32 i=0;i<X;i++){
        int32 xx=Plano==2?Pos:D.X-1-i;
        int32 yy=Plano==0?D.Y-1-j:Plano==1?Pos:D.Y-1-i;
        int32 zz=Plano==0?Pos:D.Z-1-j;
        const int32 Idx=(xx*D.Y+yy)*D.Z+zz;
        int32 Gris=FMath::Clamp(FMath::RoundToInt(255.*((HU[Idx]-Nivel)/Amplitud+.5)),0,255);
        FColor Col(Gris,Gris,Gris);
        bool Dentro=Etiquetas[Idx]==P.Indice;
        if(Mascara && P.InicioMascara>=0 && P.InicioMascara+P.BytesMascara<=Mascaras.Num()){
            FIntVector A0=FIntVector(xx,yy,zz)-P.OrigenMascara;
            auto& Dim=P.TamMascara;
            Dentro=false;
            if(A0.X>=0&&A0.Y>=0&&A0.Z>=0&&A0.X<Dim.X&&A0.Y<Dim.Y&&A0.Z<Dim.Z){
                int32 k=(A0.X*Dim.Y+A0.Y)*Dim.Z+A0.Z;
                Dentro=(Mascaras[P.InicioMascara+(k>>3)]&(1u<<(k&7)))!=0;
            }
        }
        if(Mascara&&Dentro)
            Col=FColor(int32(Gris*.61+20),int32(Gris*.62+93),int32(Gris*.62+81));
        Pixels[j*X+i]=Col;
    }
    if(!Textura.IsValid()||X!=W||Y!=H){
        W=X;H=Y;Textura.Reset(UTexture2D::CreateTransient(W,H,PF_B8G8R8A8));
        if(!Textura.IsValid())return;
        Textura->SRGB=true;Textura->NeverStream=true;
    }
    auto& Bulk=Textura->GetPlatformData()->Mips[0].BulkData;
    void* Dest=Bulk.Lock(LOCK_READ_WRITE);FMemory::Memcpy(Dest,Pixels.GetData(),Pixels.Num()*sizeof(FColor));Bulk.Unlock();
    Textura->UpdateResource();
    Anterior=Pos;PlanoAnterior=Plano;PiezaAnterior=Activo;MaskAnt=Mascara;VentanaAnt=Ventana;
}
}
