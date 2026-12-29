#include "AstraDibujo.h"
namespace AstraMalla{
static FColor Tinte(uint32 RGB){return AstraColor(RGB).ToFColor(false);}
static void Bandas(FAstraPiel& G,int32 B,int32 N,int32 Alto)
{
    for(int32 h=0;h<Alto;h++)
        for(int32 j=0;j<N;j++){
            int32 a=B+h*N+j,b=B+h*N+(j+1)%N;
            G.Cara(a,b,b+N);G.Cara(a,b+N,a+N);
        }
}
}
void FAstraDibujo::Inicia(){
    Piel[0].Inicia();Piel[1].Inicia();Capa=0;
    Organos.Reset();Rotulos.Reset();Valores.Reset();ModoCam=0;
    Camara(FVector::ZeroVector,42.);
}
void FAstraDibujo::Camara(FVector Centro,double Distancia,double Yaw,double Pitch){
    CentroCam=Centro;DistanciaCam=Distancia;YawCam=Yaw;PitchCam=Pitch;
}
void FAstraDibujo::Anatomia(const TArray<int32>& Ids,FVector Centro,double Distancia,double Yaw,double Pitch,int32 Modo){
    Organos=Ids;Camara(Centro,Distancia,Yaw,Pitch);ModoCam=Modo;
}
void FAstraDibujo::Rotulo(FVector P,const FString& Texto,int32 Lado,double Altura,uint32 RGB){
    Rotulos.Add(FAstraRango{P,Texto,Lado,Altura,RGB});
}
void FAstraDibujo::Dato(const FString& Clave,const FString& Valor,uint32 RGB){
    Valores.Add(FAstraValor{Clave,Valor,RGB});
}
void FAstraDibujo::Bola(FVector Centro,FVector Radios,uint32 RGB,FRotator Ang,int32 N)
{
    if(Radios.GetMin()<=1.e-6)return;
    N=FMath::Clamp(N,6,96);
    auto& G=Piel[Capa]; const int32 B=G.V.Num(),H=FMath::Max(4,N/2);
    FColor C=AstraMalla::Tinte(RGB);const FQuat Q=Ang.Quaternion();
    FVector Inv=Radios.Reciprocal();
    for(int32 h=0;h<=H;++h){
        double a=UE_DOUBLE_PI*(double(h)/H-.5),s=FMath::Sin(a),r=FMath::Cos(a);
        for(int32 j=0;j<N;++j){
            double b=j*2.*UE_DOUBLE_PI/N;
            FVector V(r*FMath::Cos(b),r*FMath::Sin(b),s);
            G.Vertice(Centro+Q.RotateVector(V*Radios),Q.RotateVector((V*Inv).GetSafeNormal()),C);
        }
    }
    AstraMalla::Bandas(G,B,N,H);
}
void FAstraDibujo::Tubo(const TArray<FVector>& Puntos,double Radio,uint32 RGB,int32 N){
    const int32 H=Puntos.Num()-1;
    if(H<1||Radio<=.00001)return;
    auto& G=Piel[Capa]; const int32 B=G.V.Num();const FColor C=AstraMalla::Tinte(RGB);
    N=FMath::Clamp(N,4,96);
    FVector X=FVector::UpVector,Y=FVector::RightVector,prev=FVector::ForwardVector;
    for(int32 h=0;h<=H;++h){
        FVector Eje=Puntos[FMath::Min(h+1,H)]-Puntos[FMath::Max(h-1,0)];
        if(!Eje.Normalize())Eje=prev;
        X=X-Eje*FVector::DotProduct(Eje,X);
        if(!X.Normalize())Eje.FindBestAxisVectors(X,Y);
        Y=Eje^X;prev=Eje;
        for(int32 j=0;j<N;++j){
            double a=j*2.*UE_DOUBLE_PI/N;
            FVector V=X*FMath::Cos(a)+Y*FMath::Sin(a);
            G.Vertice(Puntos[h]+V*Radio,V,C);
        }
    }
    AstraMalla::Bandas(G,B,N,H);
    for(int32 j=1;j<N-1;++j){G.Cara(B,B+j+1,B+j);G.Cara(B+N*H,B+N*H+j,B+N*H+j+1);}
}
void FAstraDibujo::Caja(FVector Centro,FVector R,uint32 RGB,FRotator Ang){
    auto& G=Piel[Capa];FColor C=AstraMalla::Tinte(RGB);
    const FQuat Q=Ang.Quaternion();
    for(int32 i=0;i<3;++i) for(int32 sig : {-1,1}){
        FVector A=FVector::ZeroVector,X=A,Y=A;
        A[i]=sig;X[(i+1)%3]=sig;Y[(i+2)%3]=1;
        const int32 B=G.V.Num();
        for(FVector V:{A-X-Y,A+X-Y,A+X+Y,A-X+Y})G.Vertice(Centro+Q.RotateVector(V*R),Q.RotateVector(A),C);
        G.Cara(B,B+1,B+2);G.Cara(B,B+2,B+3);
    }
}
void FAstraDibujo::Hematie(FVector Centro,double Radio,double Sat,FRotator Ang){
    if(Radio<=1.e-5)return;
    // Perfil axial bicóncavo adaptado de Evans y Fung. El glóbulo no cruza el endotelio.
    auto& G=Piel[Capa];const int32 B=G.V.Num();const int N=Radio>1.4?72:20,H=Radio>1.4?44:14;
    FColor C=FMath::Lerp(AstraColor(0x761C36),AstraColor(0xE13227),float(FMath::Clamp(Sat,0.,1.))).ToFColor(false);
    const FQuat Q=Ang.Quaternion();
    for(int32 h=0;h<=H;++h){
        const double a=UE_DOUBLE_PI*(double(h)/H-.5),s=FMath::Sin(a),r=FMath::Cos(a),u=r*r;
        const double f=.207+2.003*u-1.123*u*u,z=.68*s*f,dz=.68*(r*f-s*s*2*r*(2.003-2.246*u));
        for(int32 j=0;j<N;++j){
            double b=j*2.*UE_DOUBLE_PI/N,x=FMath::Cos(b),y=FMath::Sin(b);
            G.Vertice(Centro+Q.RotateVector(FVector(r*x,r*y,z)*Radio),Q.RotateVector(FVector(dz*x,dz*y,s).GetSafeNormal()),C);
        }
    }
    AstraMalla::Bandas(G,B,N,H);
}
void FAstraDibujo::Malla(const TArray<FVector>& V,const TArray<int32>& I,uint32 RGB){
    auto& G=Piel[Capa]; const int32 B=G.V.Num();
    FColor C=AstraMalla::Tinte(RGB);
    G.V.Append(V);G.N.AddZeroed(V.Num());G.C.Reserve(G.V.Num());
    for(int32 j=0;j<V.Num();j++)G.C.Add(C);
    for(int32 j=0;j+2<I.Num();j+=3){
        int32 a=I[j],b=I[j+1],c=I[j+2];
        if(!V.IsValidIndex(a)||!V.IsValidIndex(b)||!V.IsValidIndex(c))continue;
        FVector N=(V[b]-V[a])^(V[c]-V[a]);
        G.N[a+B]+=N;G.N[b+B]+=N;G.N[c+B]+=N;G.Cara(B+a,B+b,B+c);
    }
    for(int32 j=B;j<G.N.Num();j++)if(!G.N[j].Normalize())G.N[j]=FVector::UpVector;
}
void FAstraDibujo::Superficie(const TArray<FVector>& V,const TArray<FVector>& N,const TArray<int32>& I,uint32 Color,FVector D,FVector S,FRotator Rot){
    auto& G=Piel[Capa];int32 B=G.V.Num();FColor C=AstraMalla::Tinte(Color);const FQuat Q=Rot.Quaternion();
    const FVector Inversa=S.Reciprocal();
    for(int32 j=0;j<V.Num();++j)
        G.Vertice(D+Q.RotateVector(S*V[j]),Q.RotateVector((Inversa*N[j]).GetSafeNormal()),C);
    for(int32 j=0;j+2<I.Num();j+=3)
        G.Cara(I[j]+B,I[j+1]+B,I[j+2]+B);
}
