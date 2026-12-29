#include "AstraDibujo.h"

// Identificar la superficie que ve la cámara. Se usa la misma geometría transformada
// que se envía al motor. Las láminas transparentes del contexto no tapan un destino.
// Si queda oculta una estructura completa se retira el rótulo de ese cuadro.
void AstraAnclasTorax(FAstraDibujo& E,const FVector& P,const FRotationMatrix& M,double Fov,double Aspecto)
{
    if(E.Rotulos.IsEmpty()||E.Piel[0].I.Num()<3)return;
    const FAstraPiel& G=E.Piel[0];
    using V=FVector;
    struct FRegla {const TCHAR* Nombre; uint32 Tinte;};
    static constexpr FRegla Tabla[]={
        {TEXT("Lóbulo superior derecho"),0xD67854},{TEXT("Lóbulo medio"),0xE09263},
        {TEXT("Lóbulo inferior"),0xC35757},{TEXT("Tráquea"),0xE5BE97},
        {TEXT("Quinta costilla"),0xE5D3B4},{TEXT("Sexta costilla"),0xE7CFAE}
    };
    const int32 N=E.Rotulos.Num();
    TArray<FColor,TInlineAllocator<10>> Tonos;
    Tonos.Init(FColor(0,0,0,0),N);
    for(int32 I=0;I<N;++I)for(const auto& Regla:Tabla)
        if(E.Rotulos[I].Texto==Regla.Nombre)Tonos[I]=AstraColor(Regla.Tinte).ToFColor(false);
    constexpr int32 W=228;
    const int32 H=FMath::Clamp(FMath::RoundToInt32(W*Aspecto),92,222);
    const double F=W*.5/FMath::Tan(.5*FMath::DegreesToRadians(FMath::Clamp(Fov,12.,140.)));
    const V Frente=M.GetScaledAxis(EAxis::X),Derecha=M.GetScaledAxis(EAxis::Y),Arriba=M.GetScaledAxis(EAxis::Z);
    auto Proyecta=[&](V B)->V{
        const V R=B-P;
        const double Z=V::DotProduct(R,Frente);
        if(Z<.05)return V(0.);
        return V(W*.5+V::DotProduct(R,Derecha)*F/Z,H*.5-V::DotProduct(R,Arriba)*F/Z,1./Z);
    };
    TArray<V> Q;Q.Reserve(G.V.Num());
    for(const auto& B:G.V)Q.Add(Proyecta(B));
    TArray<float> D;D.Init(0.f,W*H);
    TArray<int8> Id;Id.Init(-1,W*H);
    // Profundidad inversa para interpolación en perspectiva.
    int32 Ultimo=-2;FColor TonoPrev(0,0,0,0);
    for(int32 I=0;I+2<G.I.Num();I+=3){
        int32 K=G.I[I];
        const V A=Q[K],B=Q[G.I[I+1]],C=Q[G.I[I+2]];
        if(A.Z==0||B.Z==0||C.Z==0)continue;
        const int32 X0=FMath::Max(0,FMath::CeilToInt32(FMath::Min3(A.X,B.X,C.X)));
        const int32 X1=FMath::Min(W-1,FMath::FloorToInt32(FMath::Max3(A.X,B.X,C.X)));
        if(X1<X0)continue;
        const int32 Y0=FMath::Max(0,FMath::CeilToInt32(FMath::Min3(A.Y,B.Y,C.Y)));
        const int32 Y1=FMath::Min(H-1,FMath::FloorToInt32(FMath::Max3(A.Y,B.Y,C.Y)));
        if(Y1<Y0)continue;
        const V J=B-A,L=C-A;
        const double Cruz=J.X*L.Y-J.Y*L.X;
        if(FMath::Abs(Cruz)<1.e-8)continue;
        if(Ultimo==-2||G.C[K]!=TonoPrev){TonoPrev=G.C[K];Ultimo=Tonos.Find(TonoPrev);}
        for(int32 Y=Y0;Y<=Y1;++Y)for(int32 X=X0;X<=X1;++X){
            const double U=((X-A.X)*L.Y-(Y-A.Y)*L.X)/Cruz;
            const double R=(J.X*(Y-A.Y)-J.Y*(X-A.X))/Cruz;
            if(U<0.||R<0.||U+R>1.)continue;
            const float Inv=float(A.Z+U*J.Z+R*L.Z);
            const int32 Pixel=Y*W+X;
            if(Inv>D[Pixel]){D[Pixel]=Inv;Id[Pixel]=int8(Ultimo);}
        }
    }
    TArray<float,TInlineAllocator<10>> Mejor;Mejor.Init(1.e9f,N);
    TArray<int32,TInlineAllocator<10>> Sitio;Sitio.Init(-1,N);
    TArray<V,TInlineAllocator<10>> Favoritos;
    for(const auto& Rotulo:E.Rotulos)Favoritos.Add(Proyecta(Rotulo.Ancla));
    // Elegir el punto próximo a la referencia anatómica, evitando bordes de otras superficies.
    for(int32 Y=4;Y<H-4;++Y)for(int32 X=4;X<W-4;++X){
        const int32 J=Y*W+X,I=Id[J];
        if(I<0)continue;
        const V B=Favoritos[I];
        double Costo=FMath::Square(X-B.X)+FMath::Square(Y-B.Y);
        if(Costo>=Mejor[I])continue;
        for(int32 L=1;L<=4;++L)if(Id[J-L]!=I||Id[J+L]!=I||Id[J-L*W]!=I||Id[J+L*W]!=I){
            Costo+=L==1?3200.:L==2?240.:L==3?54.:13.;break;
        }
        if(Costo<Mejor[I]){Sitio[I]=J;Mejor[I]=float(Costo);}
    }
    for(int32 I=N-1;I>=0;--I){
        if(!Tonos[I].A)continue;
        const int32 J=Sitio[I];
        if(J<0){E.Rotulos.RemoveAt(I,1,EAllowShrinking::No);continue;}
        const double X=J%W,Y=J/W;
        E.Rotulos[I].Ancla=P+(Frente+Derecha*((X-W*.5)/F)+Arriba*((H*.5-Y)/F))/D[J];
    }
}

