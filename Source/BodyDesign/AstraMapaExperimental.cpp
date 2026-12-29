#include "AstraViajeOxigeno.h"
#include "AstraDibujo.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"
#include "AstraRelieveExperimental.inl"

namespace AstraContornos {
struct FTrazos {
    struct FPar {FVector3f Desde,Hasta;};
    static_assert(sizeof(FPar)==24);
    TArray<FPar> Niveles[3];
};
struct FVolumenes {
    TArray<FTrazos> Grupos[11];
    bool Valido=false;
    FVolumenes(){
        TArray<uint8> tmp;
        if(!FFileHelper::LoadFileToArray(tmp,*AstraDatos::Ruta(TEXT("origenes/mapas_senal.bin")))||tmp.Num()<4096||tmp.Num()>27*1024*1024)return;
        FMemoryReader f(tmp,true);
        char h[8];int n=0;f.Serialize(h,8);f<<n;
        if(n!=11||FMemory::Memcmp(h,"ASTSEN01",8))return;
        for(int i=0;i<n;++i){
            int z=0;f<<z;
            if(z<0||z>3||(z==0)!=(i==7))return;
            Grupos[i].SetNum(z);
            for(auto& r:Grupos[i])for(auto& nivel:r.Niveles){
                int m=0;f<<m;
                if(m<1||m>=35000||f.Tell()+int64(m)*24>f.TotalSize())return;
                nivel.SetNumUninitialized(m);f.Serialize(nivel.GetData(),int64(m)*24);
                for(const auto& s:nivel){
                    if(s.Desde.ContainsNaN()||s.Hasta.ContainsNaN()||s.Desde.SizeSquared()>240.*240.||s.Hasta.SizeSquared()>240.*240.||(s.Desde-s.Hasta).SizeSquared()>2.)return;
                }
            }
        }
        Valido=!f.IsError()&&f.AtEnd();
    }
    static const FVolumenes& Leer(){static FVolumenes b;return b;}
};
}
bool FAstraViajeOxigeno::ConSenal(int modelo)const{
    return ModoDeMapa()>0&&modelo>=0&&modelo<11&&modelo!=7&&AstraContornos::FVolumenes::Leer().Valido;
}
void FAstraViajeOxigeno::DibujarSenal(FAstraAtlas& a,int modelo,int zona,double factor){
    if(!ConSenal(modelo))return;
    if(ModoDeMapa()>=3&&AstraRelieve::Pintar(*this,a,modelo,zona,factor))return;
    const auto& grupo=AstraContornos::FVolumenes::Leer().Grupos[modelo];
    if(!grupo.IsValidIndex(zona))return;
    const auto& trazos=grupo[zona].Niveles[FMath::Clamp(ComparacionMapa(),0,2)];
    auto& m=a.E.Piel[0];const int cnt=trazos.Num();
    m.V.Reserve(m.V.Num()+8*cnt);m.N.Reserve(m.N.Num()+8*cnt);
    m.C.Reserve(m.C.Num()+8*cnt);m.I.Reserve(m.I.Num()+24*cnt);
    const double radio=factor*(ModoDeMapa()==1?.0255:.042);
    const bool me=modelo==0||modelo==1||modelo==3||modelo==4;
    const auto tinte=AstraColor(me?0x5FC4F8:0x67E1CD).ToFColor(false);
    for(const auto& s:trazos){
        const V de=V(s.Desde)*factor,hasta=V(s.Hasta)*factor;
        const V eje=(hasta-de).GetSafeNormal();
        if(eje.IsNearlyZero())continue;
        V p,q;eje.FindBestAxisVectors(p,q);
        const V ns[]={p,q,-p,-q};
        const int i0=m.V.Num();
        for(int t=0;t<4;++t){
            const V n=ns[t];m.Vertice(de+n*radio,n,tinte);m.Vertice(hasta+n*radio,n,tinte);
        }
        for(int t=0;t<4;++t){
            const int i=i0+2*t,j=i0+2*((t+1)%4);
            m.I.Add(i);m.I.Add(i+1);m.I.Add(j);
            m.I.Add(j);m.I.Add(i+1);m.I.Add(j+1);
        }
    }
    Segmentos=cnt;
    Fuente=FString(me?TEXT("Crio-ME    /    Potencial"):TEXT("Rayos X    /    Densidad electrónica"))+
        (ModoDeMapa()==2?TEXT("    ·    Solo señal"):TEXT("    ·    Mapa y modelo atómico"));
}
