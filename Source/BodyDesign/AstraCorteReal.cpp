#include "AstraPantalla.h"
#include "AstraTriplano.h"
#include "Camera/CameraComponent.h"

// En el volumen de origen los tres índices crecen hacia derecha, anterior y superior.
// La malla conserva la escala milimétrica, centrada en la matriz y con X invertida.
namespace AstraCorteReal {
using FP=AstraMpr::F3;
static FVector Mundo(FP D,FP I){
    return FVector((I.X-.5*(D.X-1))*(-1.5),(I.Y-.5*(D.Y-1))*1.5,(I.Z-.5*(D.Z-1))*1.5);
}
static FRotator Camara(const FAstraTriplano& D){
    const double Yaw[]={-61.,-70.,-155.},Pitch[]={48.,17.,19.};
    return FRotator(-FMath::Clamp(Pitch[D.Plano]+D.Elevacion,-86.,86.),Yaw[D.Plano]+D.Giro,0.);
}
struct FVert {FVector X,N;double H;};
static void Cortar(FAstraPiel& B,const AstraDatos::FPiezaTC& P,int J,double Tramo,int Signo,double U){
    FColor Rosa=AstraColor(0xCC816C).ToFColor(false);
    TArray<int32> Ix;Ix.Init(INDEX_NONE,P.V.Num());
    for(int ij=0;ij+2<P.I.Num();ij+=3){
        FVert V[3], Rec[5];
        int n=0,Fuera=0;
        for(int k=0;k<3;++k){
            int I=P.I[ij+k];
            V[k]={P.V[I],P.N[I],(P.V[I][J]-Tramo)*Signo};
            if(V[k].H>0.)++Fuera;
        }
        if(Fuera==3)continue;
        if(Fuera==0){
            for(int k=0;k<3;++k){
                int I=P.I[ij+k];
                if(Ix[I]<0){
                    Ix[I]=B.V.Num();
                    B.Vertice((V[k].X-P.CentroVista)*U,V[k].N,Rosa);
                }
            }
            B.Cara(Ix[P.I[ij]],Ix[P.I[ij+1]],Ix[P.I[ij+2]]);
            continue;
        }
        for(int k=0;k<3;++k){
            const FVert& a=V[k];const FVert& b=V[(k+1)%3];
            if(a.H<=0.)Rec[n++]=a;
            if((a.H<=0.)!=(b.H<=0.)){
                const double T=a.H/(a.H-b.H);
                Rec[n++]={FMath::Lerp(a.X,b.X,T),FMath::Lerp(a.N,b.N,T).GetSafeNormal(),0.};
            }
        }
        int L=B.V.Num();
        for(int k=0;k<n;++k)B.Vertice((Rec[k].X-P.CentroVista)*U,Rec[k].N,Rosa);
        for(int k=2;k<n;++k)B.Cara(L,L+k-1,L+k);
    }
}
// Capa de corte formada por los mismos vóxeles contabilizados en la lectura del área.
// Se evita interpolar un contorno inventado sobre la malla reducida.
static void Seccion(FAstraPiel& B,const FAstraTriplano& D,const AstraDatos::FSerie& S,int Signo,double U){
    const auto& P=S.Lista[S.Activo];
    const int J=2-D.Plano,K=D.Plano==2?1:0,L=D.Plano==0?1:2;
    const int Min[]={D.Mascara.Origen.X,D.Mascara.Origen.Y,D.Mascara.Origen.Z};
    const int Tam[]={D.Mascara.Tam.X,D.Mascara.Tam.Y,D.Mascara.Tam.Z};
    const int C=AstraMpr::Proyectar(D.Dim,D.Plano,D.Punto).Corte;
    if(C<Min[J]||C>=Min[J]+Tam[J])return;
    FVector N(0.);N[J]=Signo;
    FVector E1(0.),E2(0.);E1[K]=U*.75;E2[L]=U*.75;
    if(((E1^E2)|N)<0.)E2=-E2;
    const auto* HU=reinterpret_cast<const int16*>(S.Voxel.GetData());
    for(int a=Min[K];a<Min[K]+Tam[K];++a)for(int b=Min[L];b<Min[L]+Tam[L];++b){
        int T[3];T[J]=C;T[K]=a;T[L]=b;
        FP I{T[0],T[1],T[2]};
        if(!AstraMpr::Contiene(D.Mascara,I))continue;
        const int V=HU[(I.X*D.Dim.Y+I.Y)*D.Dim.Z+I.Z];
        const float G=FMath::Clamp(float((V-D.Nivel)/D.Amplitud+.5),0.f,1.f);
        const FLinearColor Gris(.095f+.65f*G,.095f+.65f*G,.095f+.65f*G);
        const FColor Color=(S.Mascara?FLinearColor(.045f+.22f*G,.35f+.62f*G,.30f+.55f*G):Gris).ToFColor(false);
        const FVector X=(Mundo(D.Dim,I)-P.CentroVista)*U+.002*N;
        int H=B.V.Num();
        B.Vertice(X-E1-E2,N,Color);B.Vertice(X+E1-E2,N,Color);
        B.Vertice(X+E1+E2,N,Color);B.Vertice(X-E1+E2,N,Color);
        B.Cara(H,H+1,H+2);B.Cara(H,H+2,H+3);
    }
}
}

void FAstraTriplano::Reconstruir(FAstraAtlas& A){
    auto& S=A.TC;auto& E=A.E;
    if(!S.Lista.IsValidIndex(S.Activo)||Id!=S.Lista[S.Activo].Id)return;
    const auto& P=S.Lista[S.Activo];
    Geometria(A.Ancho,A.Alto);
    Imagenes(S);
    const double U=13./FMath::Max(1.,P.TamVista.GetMax());
    const int J=2-Plano, Corte=AstraMpr::Proyectar(Dim,Plano,Punto).Corte;
    const int Cara=AstraCorteReal::Camara(*this).Vector()[J]<0.?1:-1;
    const FVector F=AstraCorteReal::Mundo(Dim,Punto);
    const FVector M=(F-P.CentroVista)*U;
    if(Recortada){
        if(UltimoPlano!=Plano||Actualizado!=Corte||Ventana!=S.Ventana||UltimaCara!=Cara||Capa!=S.Mascara){
            Piel.Inicia();
            AstraCorteReal::Cortar(Piel,P,J,F[J],Cara,U);
            AstraCorteReal::Seccion(Piel,*this,S,Cara,U);
            Actualizado=Corte;UltimoPlano=Plano;Ventana=S.Ventana;UltimaCara=Cara;Capa=S.Mascara;
        }
        auto& L=E.Piel[0];
        L.V=Piel.V;L.N=Piel.N;L.I=Piel.I;L.C=Piel.C;
    }else S.Dibujar(E,Id,P.CentroVista,FVector(U),0xD3826B);
    if(FMath::Abs(M[J])<8.2){
        int K=(J+1)%3,L=(J+2)%3;
        FVector B(0.);B[J]=M[J];
        FVector X(0.),Y(0.);X[K]=7.4;Y[L]=7.4;
        E.Tubo({B-X-Y,B+X-Y,B+X+Y,B-X+Y,B-X-Y},.028,0x69C9BC,6);
        if(!Recortada){
            FVector R(7.35);R[J]=.012;
            E.Capa=1;E.Caja(B,R,0x51D9C2);E.Capa=0;
        }
        if(M.GetAbsMax()<7.4){
            FVector Q=M;Q[J]+=.05*Cara;
            E.Bola(Q,FVector(.136),0xFFD071,FRotator::ZeroRotator,10);
        }
    }
    if(AstraMpr::Valido(Dim,Marca[0])&&AstraMpr::Valido(Dim,Marca[1])){
        FVector X=(AstraCorteReal::Mundo(Dim,Marca[0])-P.CentroVista)*U;
        FVector Y=(AstraCorteReal::Mundo(Dim,Marca[1])-P.CentroVista)*U;
        if(X.GetAbsMax()<10.&&Y.GetAbsMax()<10.&&!X.Equals(Y)){
            E.Tubo({X,Y},.049,0xFFD48E,8);
            E.Bola(X,FVector(.12),0xFCBF7A);E.Bola(Y,FVector(.12),0xB4D6FC);
        }
    }
}
void FAstraTriplano::Proyectar(FAstraAtlas& A){
    if(!A.Cam.IsValid()||!A.TC.Lista.IsValidIndex(A.TC.Activo))return;
    Geometria(A.Ancho,A.Alto);
    const auto& P=A.TC.Lista[A.TC.Activo];
    const double U=13./FMath::Max(1.,P.TamVista.GetMax());
    const FRotator R=AstraCorteReal::Camara(*this);const FRotationMatrix B(R);
    const auto Frente=B.GetScaledAxis(EAxis::X),Derecha=B.GetScaledAxis(EAxis::Y),Arriba=B.GetScaledAxis(EAxis::Z);
    const double Focal=.5*A.Ancho/FMath::Tan(FMath::DegreesToRadians(A.Cam->GetCameraComponent()->FieldOfView*.5));
    const double Paso=17.2/(FMath::Min(Modelo.W,Modelo.H)*EscalaMalla);
    const double Dist=Focal*Paso;
    const FVector O=-Frente*Dist+Derecha*((.5*A.Ancho-Modelo.CX())*Paso)+Arriba*((Modelo.CY()-.5*A.Alto)*Paso);
    A.Cam->SetActorLocationAndRotation(O,R);
    auto Proy=[&](FP I){
        const FVector V=(AstraCorteReal::Mundo(Dim,I)-P.CentroVista)*U-O;
        const double r=Focal/FMath::Max(1.,V|Frente);
        return FVector2D(A.Ancho*.5+r*(V|Derecha),A.Alto*.5-r*(V|Arriba));
    };
    Senal=Proy(Punto);Marcado=Modelo.Contiene(Senal);
    for(int i=0;i<2;++i)Testigos[i]=AstraMpr::Valido(Dim,Marca[i])?Proy(Marca[i]):FVector2D(-1,-1);
}