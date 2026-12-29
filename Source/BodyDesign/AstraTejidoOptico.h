#pragma once
#include "AstraEnParalelo.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Texture2D.h"
#include "TextureResource.h"
#include "Serialization/MemoryReader.h"

namespace AstraSuperficie {
using V=FVector;
using V2=FVector2D;
static const V Origen(0.,0.,1770.);
inline UTexture2D* LeeMapa(const FString& nombre){
    TArray<uint8> buf;
    if(!FFileHelper::LoadFileToArray(buf,*AstraDatos::Ruta(TEXT("origenes/")+nombre+TEXT(".bin")))||buf.Num()<12)return nullptr;
    FMemoryReader arch(buf,true);
    uint32 id,x,y;
    arch<<id<<x<<y;
    if(id!=0x41545354||x!=y||x<16||x>4096||!FMath::IsPowerOfTwo(x))return nullptr;
    int64 esperado=12;
    for(int n=x;n>0;n>>=1)esperado+=int64(n)*n*4;
    if(esperado!=buf.Num())return nullptr;
    UTexture2D* tex=UTexture2D::CreateTransient(x,y,PF_R8G8B8A8);
    if(!tex)return nullptr;
    tex->SRGB=false;
    tex->NeverStream=true;
    tex->Filter=TF_Trilinear;
    tex->AddressX=TA_Wrap;tex->AddressY=TA_Wrap;
    auto& mips=tex->GetPlatformData()->Mips;
    for(int i=0,n=x;n>0;n>>=1,++i){
        if(i>=mips.Num()){
            auto* nuevo=new FTexture2DMipMap();
            nuevo->SizeX=n;nuevo->SizeY=n;nuevo->SizeZ=1;
            mips.Add(nuevo);
        }
        auto& m=mips[i];
        m.BulkData.Lock(LOCK_READ_WRITE);
        void* linea=m.BulkData.Realloc(n*n*4);
        arch.Serialize(linea,n*n*4);m.BulkData.Unlock();
    }
    tex->UpdateResource();
    return tex;
}
struct FParte{
    FString Nombre;
    int32 Familia=0;
    TArray<V> P,N,Vivos,Norm;
    TArray<int32> I;
    TArray<V2> U0,U1,U2,U3;
    TArray<FColor> Color;
    TArray<FProcMeshTangent> Tangente;
    void Reservar(int32 n){
        P.SetNum(n);N.SetNum(n);Vivos.SetNum(n);Norm.SetNum(n);
        U0.SetNum(n);U1.SetNum(n);U2.SetNum(n);U3.SetNum(n);
    }
    void Colocar(int i,const V& v,const V& normal,double ao){
        P[i]=v;N[i]=normal.GetSafeNormal();
        U0[i]=V2(v.X,v.Y);U1[i]=V2(v.Z,Familia);
        U2[i]=V2(normal.X,normal.Y);U3[i]=V2(normal.Z,ao);
    }
    bool Leer(FMemoryReader& ar){
        int32 nv,nf,nc;
        if(ar.Tell()+16>ar.TotalSize())return false;
        ar<<Familia<<nv<<nf<<nc;
        if(nv<=0||nv>200000||nf<=0||nf>350000||nc<1||nc>85||Familia<1||Familia>15||
          ar.Tell()+nc+int64(nv)*32+int64(nf)*12>ar.TotalSize())return false;
        ANSICHAR palabra[90]={};ar.Serialize(palabra,nc);Nombre=ANSI_TO_TCHAR(palabra);
        Reservar(nv);
        for(int i=0;i<nv;i++){
            float q[8];ar.Serialize(q,32);
            V v(q[0],q[1],q[2]),n(q[3],q[4],q[5]);
            if(v.ContainsNaN()||n.ContainsNaN()||v.GetAbsMax()>1480.||!FMath::IsFinite(q[6]))return false;
            Colocar(i,v,n,q[6]);
        }
        I.SetNumUninitialized(3*nf);ar.Serialize(I.GetData(),nf*12);
        for(auto k:I)if(k<0||k>=nv)return false;
        for(int j=0;j<nf*3;j+=3)Swap(I[j+1],I[j+2]);
        return !ar.IsError();
    }
    void Entorno(bool diafragma){
        Familia=diafragma?10:11;
        int a=148,b=88;
        Reservar((a+1)*(b+1));
        for(int j=0;j<=b;j++)for(int i=0;i<=a;i++){
            const double x=double(i)/a,y=double(j)/b;
            V v,n;
            if(diafragma){
                const double u=(x-.5)*327.,w=(y-.5)*290.;
                const double z=38.+32.*FMath::Exp(-FMath::Square((u+59.)/72.)-FMath::Square((w+1.)/88.))+
                    21.*FMath::Exp(-FMath::Square((u-67.)/69.)-FMath::Square(w/84.))-.0017*w*w-.00098*u*u;
                v=V(u,w,z);
                n=V(.003*u,.005*w,1.).GetSafeNormal();
            }else{
                double z=y*440.-35.,ang=(x-.5)*4.83;
                const double onda=1.8*FMath::Cos(z*.274-.56*ang)+.87*FMath::Sin(ang*19.+z*.008);
                v=V((167.+onda)*FMath::Sin(ang),-(138.+onda)*FMath::Cos(ang),z);
                n=V(-FMath::Sin(ang),FMath::Cos(ang),-.32*FMath::Sin(z*.274-.56*ang)).GetSafeNormal();
            }
            int k=i+j*(a+1);
            Colocar(k,v,n,diafragma?.72:.53);
            if(i<a&&j<b){I.Append({k,k+1,k+a+1,k+1,k+a+2,k+a+1});}
        }
    }
    void Animar(double aire,double s,double alzada){
        const int f=Familia;
        const double lat=FMath::Clamp(s,.0,1.);
        for(int i=0;i<P.Num();i++){
            V p=P[i],n=N[i];const double y=p.Y;
            if(f<=2){
                const double base=FMath::Clamp((290.-p.Z)/260.,0.,1.);
                const double alto=base*base*(3.-2.*base);
                p.X+=p.X*.022*alto*aire;p.Y+=(p.Y+39.)*.038*aire*(.27+.73*alto);
                p.Z-=alto*9.6*aire;
                const double vecindad=FMath::Exp(-FMath::Square((p.X-4.)/61.)-FMath::Square((p.Z-129.)/56.));
                p.X+=((f==1?-1.:1.)*.51*vecindad*(.52-lat));
                if(alzada>.0){
                    // Retracción didáctica. Se mueve sobre todo el borde anterior medial.
                    const double medial=1.-FMath::SmoothStep(12.,149.,FMath::Abs(p.X));
                    const double anterior=.24+.76*FMath::SmoothStep(-32.,41.,y);
                    const double bajo=1.-.55*FMath::SmoothStep(140.,223.,p.Z);
                    p.X+=(f==1?-1.:1.)*alzada*(10.+43.*anterior*medial*bajo);
                    p.Y-=alzada*2.6*anterior*medial;
                }
            }else if(f==3){
                const V c(18.,14.,129.);
                V r=p-c;
                const double vent=1.-FMath::SmoothStep(96.,186.,p.Z+.18*p.X);
                double giro=.078*lat*(vent-.28);
                const double cg=FMath::Cos(giro),sg=FMath::Sin(giro);
                V escala(1.-lat*(.026+.055*vent),1.-lat*(.037+.061*vent),1.-lat*.072*vent);
                V q=r*escala;p=c+V(q.X*cg-q.Y*sg,q.X*sg+q.Y*cg,q.Z);
                p.X-=.91*lat*vent;p.Z-=4.75*aire+lat*1.2;p.Y+=.94*aire-lat*.4;
                n=(n/escala).GetSafeNormal();n=V(cg*n.X-sg*n.Y,sg*n.X+cg*n.Y,n.Z);
            }else if(f==4||f==5){
                const double base=FMath::Clamp((263.-p.Z)/150.,.0,1.);
                p.Z-=base*3.56*aire;p+=n*(f==4?.47:.115)*s*base;
            }else if(f==6){
                p.Z-=FMath::Clamp((282.-p.Z)/90.,.0,1.)*2.31*aire;
            }else if(f==7||f==10){
                p.Z-=aire*(f==10?9.6:7.6)*FMath::Clamp((165.-FMath::Abs(y))/86.,.0,1.);
            }
            Vivos[i]=p;
            Norm[i]=n;
            U2[i]=V2(n.X,n.Y);U3[i].X=n.Z;
        }
    }
};
}
