// Iso-superficie local de la misma señal que se usa en las tres familias
// de cortes. Los bordes abiertos indican el radio de recorte. La luz es
// sintética. La posición y la normal se leen directamente del volumen.
namespace AstraRelieve {
struct FSitio {
    struct FMalla {
        TArray<FVector3f> Vertices,Normales;
        TArray<uint16> Caras;
    } Niveles[3];
    FVector3f Centro=FVector3f::ZeroVector;
    float Radio=0;
};
struct FLectura {
    TArray<FSitio> Grupos[11];
    bool Valido=false;
    FLectura(){
        TArray<uint8> datos;
        if(!FFileHelper::LoadFileToArray(datos,*AstraDatos::Ruta(TEXT("origenes/relieves_senal.bin")))||datos.Num()<4096||datos.Num()>32*1024*1024)return;
        FMemoryReader f(datos,true);
        char h[8];int32 n=0;f.Serialize(h,8);f<<n;
        if(n!=11||FMemory::Memcmp(h,"ASTREL01",8))return;
        static_assert(sizeof(FVector3f)==12);
        for(int g=0;g<n;g++){
            int32 total=0;f<<total;
            if(total<0||total>3||(total==0)!=(g==7))return;
            Grupos[g].SetNum(total);
            for(auto& sitio:Grupos[g]){
                if(f.TotalSize()-f.Tell()<16)return;
                f.Serialize(&sitio.Centro,12);f<<sitio.Radio;
                if(sitio.Centro.ContainsNaN()||sitio.Centro.SizeSquared()>240.f*240.f||!(sitio.Radio>2.f&&sitio.Radio<10.f))return;
                for(auto& m:sitio.Niveles){
                    int32 v=0,i=0;
                    f<<v;f<<i;
                    if(v<3||v>=64000||i<3||i%3||i>390000||f.TotalSize()-f.Tell()<v*24+i*2)return;
                    m.Vertices.SetNumUninitialized(v);m.Normales.SetNumUninitialized(v);m.Caras.SetNumUninitialized(i);
                    f.Serialize(m.Vertices.GetData(),v*12);f.Serialize(m.Normales.GetData(),v*12);f.Serialize(m.Caras.GetData(),i*2);
                    for(int k=0;k<v;++k){
                        const auto& p=m.Vertices[k];const auto& q=m.Normales[k];
                        if(p.ContainsNaN()||q.ContainsNaN()||FMath::Abs(1.f-q.SizeSquared())>.02f||(p-sitio.Centro).SizeSquared()>FMath::Square(sitio.Radio+.003f))return;
                    }
                    for(auto j:m.Caras)if(j>=v)return;
                }
            }
        }
        Valido=!f.IsError()&&f.AtEnd();
    }
    static const FLectura& Leer(){static FLectura r;return r;}
};
inline bool Pintar(FAstraViajeOxigeno& v,FAstraAtlas& a,int modelo,int zona,double escala){
    const auto& r=FLectura::Leer();
    if(!r.Valido||modelo<0||modelo>=11||!r.Grupos[modelo].IsValidIndex(zona)||!a.Vista||!a.Vista->Paralelos)return false;
    const auto& s=r.Grupos[modelo][zona];
    const auto& m=s.Niveles[FMath::Clamp(v.ComparacionMapa(),0,2)];
    const auto& d=*a.Vista->Paralelos;
    auto& p=a.E.Piel[0];
    const int ini=p.V.Num(),antes=p.I.Num(),nv=m.Vertices.Num();
    p.V.Reserve(ini+nv);p.N.Reserve(ini+nv);p.C.Reserve(ini+nv);p.I.Reserve(antes+m.Caras.Num());
    const bool me=modelo==0||modelo==1||modelo==3||modelo==4;
    const bool mitad=v.ModoDeMapa()==4;
    const FLinearColor col=AstraColor(me?0x55B3E4:0x67DCCF);
    const FVector centro(s.Centro);
    const FVector luz=(-.65*d.Frente-.56*d.Derecha+.76*d.Arriba).GetSafeNormal();
    TArray<float> z;
    if(mitad)z.SetNumUninitialized(nv);
    for(int j=0;j<nv;++j){
        const FVector pt(m.Vertices[j]),normal(m.Normales[j]);
        if(mitad)z[j]=float((pt-centro)|d.Frente);
        const float base=float(.48+.39*FMath::Max(0.,normal|luz)+.13*FMath::Square(1.-FMath::Abs(normal|d.Frente)));
        FLinearColor tinta=col*base;tinta.A=1.f;
        p.Vertice(pt*escala,normal,tinta.ToFColor(false));
    }
    // Corte contra un semiespacio exacto. La frontera queda en el plano de
    // lectura. La señal externa se descarta sin añadir una tapa ficticia.
    TMap<uint32,int32> cache;
    auto cortar=[&](int32 i,int32 h)->int32{
        if(z[i]<0.f)Swap(i,h);
        if(z[i]<=.000001f)return ini+i;
        if(z[h]>=-.000001f)return ini+h;
        const uint32 par=(uint32(i)<<16)|uint32(h);
        if(const int32* existente=cache.Find(par))return *existente;
        const double t=double(z[i])/(double(z[i])-z[h]);
        const int32 a0=ini+i,b0=ini+h,id=p.V.Num();
        const FVector q=FMath::Lerp(p.V[a0],p.V[b0],t);
        auto normal=FMath::Lerp(p.N[a0],p.N[b0],t).GetSafeNormal();
        if(normal.IsNearlyZero())normal=p.N[a0];
        const FColor color=FMath::Lerp(p.C[a0].ReinterpretAsLinear(),p.C[b0].ReinterpretAsLinear(),float(t)).ToFColor(false);
        p.Vertice(q,normal,color);cache.Add(par,id);
        return id;
    };
    for(int j=0;j<m.Caras.Num();j+=3){
        const int tr[]={m.Caras[j],m.Caras[j+1],m.Caras[j+2]};
        if(!mitad||(z[tr[0]]>=.0f&&z[tr[1]]>=.0f&&z[tr[2]]>=.0f)){
            for(int idx:tr)p.I.Add(ini+idx);
            continue;
        }
        if(z[tr[0]]<.0f&&z[tr[1]]<.0f&&z[tr[2]]<.0f)continue;
        int32 q[5]={};int32 n=0;
        for(int h=0;h<3;++h){
            const int32 i=tr[(h+2)%3],k=tr[h];
            if((z[i]<.0f)!=(z[k]<.0f))q[n++]=cortar(i,k);
            if(z[k]>=.0f)q[n++]=ini+k;
        }
        for(int h=1;h+1<n;++h){
            if(q[h]==q[0]||q[h+1]==q[0]||q[h+1]==q[h])continue;
            p.I.Add(q[0]);p.I.Add(q[h]);p.I.Add(q[h+1]);
        }
    }
    v.Segmentos=(p.I.Num()-antes)/3;
    v.Fuente=FString(me?TEXT("Crio-ME"):TEXT("Rayos X"))+
        (mitad?TEXT("    ·    Corte central y modelo"):TEXT("    ·    Isosuperficie local"));
    return true;
}
}
