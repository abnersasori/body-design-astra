#pragma once
#include "AstraEnParalelo.h"
#include "Serialization/MemoryReader.h"

namespace AstraAtlasRiego {
using V=FVector;
struct FTramo{
    TArray<V> P,N;
    TArray<float> U;
    TArray<int> I;
    int Indice=0,Tipo=0,Marca=0;
    bool Leer(FMemoryReader& r){
        int nv=0,nt=0;
        if(r.TotalSize()-r.Tell()<20)return false;
        r<<Indice<<nv<<nt<<Marca<<Tipo;
        if(Indice<0||Indice>=2248||nv<=0||nt<=0||nv>130000||nt>220000||Marca<0||Marca>=nv||
            Tipo<0||Tipo>2||r.TotalSize()-r.Tell()<28LL*nv+12LL*nt)return false;
        P.Reserve(nv);N.Reserve(nv);U.Reserve(nv);
        for(int i=0;i<nv;++i){
            float v[7];r.Serialize(v,28);
            V p(v[0],v[1],v[2]),n(v[3],v[4],v[5]);
            if(!FMath::IsFinite(v[6])||p.ContainsNaN()||p.GetAbsMax()>100.||n.ContainsNaN()||n.GetAbsMax()>1.03)return false;
            P.Add(p);N.Add(n);U.Add(v[6]);
        }
        I.SetNumUninitialized(3*nt);r.Serialize(I.GetData(),12LL*nt);
        for(int j:I)if(j<0||j>=nv)return false;
        return !r.IsError();
    }
    uint32 Tono()const{
        if(Indice==1236||Indice==1183||Indice==2140)return 0x6067AD;
        if(Indice==1557||Indice==1579||Indice==1590||Indice==1610)return 0xE65243;
        if(Indice==1744||Indice==1747||Indice==1356||Indice==1653||Indice==1661)return 0x895B91;
        if(Tipo)return Tipo==1?0xCA463E:0x617EBA;
        if(Indice==1941||Indice==1940)return 0x765989;
        if(Indice==1942||Indice==1939)return 0xC5564D;
        if(Indice>=1937&&Indice<=1951&&Indice!=1945)return 0xE7BE91;
        if(Indice>=2242&&Indice<=2246)return 0xDE8D7A;
        if(Indice>=432&&Indice<722)return 0xDEC09A;
        if(Indice<432)return 0xB1513A;
        if(Indice>=2067&&Indice<=2100)return 0xCF8976;
        if(Indice==2172)return 0xA33B2E;
        if(Indice==1945||Indice==2138)return 0xA65240;
        if(Indice==2054||Indice==2052||Indice==1967)return 0xE8BB93;
        if(Indice==1848)return 0xCB9080;
        if(Indice==1770)return 0xC49955;
        if(Indice==2122)return 0xEFB47D;
        return 0xCB765F;
    }
    void Dibujar(FAstraDibujo& e,double t,bool velo,bool preferente=false)const{
        int ca=velo?1:0;
        auto& m=e.Piel[ca];
        const int start=m.V.Num();
        m.V.Append(P);m.N.Append(N);
        const FLinearColor base=AstraColor(Tono());
        const FLinearColor pulso=AstraColor(Tipo==1?0xFFF0AC:0x8AECEF);
        const double u=FMath::Frac(.29*t);
        for(int j=0;j<N.Num();j++){
            double l=U[j]>=0.?FMath::Abs(U[j]-u):1.;
            float k=Tipo&&l<.21?float((1.-FMath::SmoothStep(.016,.186,l))*(preferente?.97:.83)):.0f;
            auto c=FMath::Lerp(base,pulso,k).ToFColor(false);
            m.C.Add(c);
        }
        m.I.Reserve(m.I.Num()+I.Num());
        for(int j:I)m.I.Add(start+j);
    }
};
struct FAcervo{
    TMap<int,FTramo> PorId;
    bool Completo=false;
    FAcervo(){
        TArray<uint8> b;
        if(!FFileHelper::LoadFileToArray(b,*AstraDatos::Ruta(TEXT("origenes/riego_3d.bin")))||b.Num()<18||b.Num()>32*1024*1024)return;
        FMemoryReader ar(b,true);char f[8];int version=0,n=0;
        ar.Serialize(f,8);ar<<version<<n;
        if(FMemory::Memcmp(f,"CANALGLB",8)||version!=1||n!=160)return;
        for(int i=0;i<n;++i){
            FTramo fragmento;
            if(!fragmento.Leer(ar)||PorId.Contains(fragmento.Indice))return;
            const int numero=fragmento.Indice;
            PorId.Add(numero,MoveTemp(fragmento));
        }
        Completo=ar.AtEnd()&&!ar.IsError();
    }
    const FTramo* Pieza(int i)const{return Completo?PorId.Find(i):nullptr;}
};
inline const FAcervo& Registro(){static const FAcervo r;return r;}
}
