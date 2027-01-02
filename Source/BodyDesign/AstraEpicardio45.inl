namespace A45 {
// Malla externa construida sobre la corona del modelo ACORON03.
// Cada nodo conserva el triángulo original y los dos pesos independientes.
// El espesor y la distribución son ilustrativos, como en el resto de la cubierta.
struct Funda45 {
    struct Nodo{uint16 i,j,k,a,b;int16 d;uint8 hemo,vis;};
    TArray<Nodo> Manto;
    TArray<uint16> Caras;
    bool Listo=false;
    Funda45(){
        TArray<uint8> datos;
        if(!FFileHelper::LoadFileToArray(datos,*AstraDatos::Ruta(TEXT("operacion/laminas/epicardio45.bin")))||
            datos.Num()<112||datos.Num()>3000000||FMemory::Memcmp(datos.GetData(),"EPIGRA45",8))return;
        FMemoryReader f(datos,true);f.Seek(8);
        int32 np=0,nt=0;f<<np<<nt;
        if(np<=3000||np>=65535||nt<=5000||nt>135000||datos.Num()!=16+14*np+6*nt)return;
        Manto.Reserve(np);
        for(int k=0;k<np;k++){
            auto& q=Manto.AddDefaulted_GetRef();f<<q.i<<q.j<<q.k<<q.a<<q.b<<q.d<<q.hemo<<q.vis;
            if(q.i>=40010||q.j>=40010||q.k>=40010||q.a+q.b>65535||FMath::Abs(int(q.d))>7000)return;
        }
        Caras.SetNumUninitialized(nt*3);f.Serialize(Caras.GetData(),nt*6);
        for(auto j:Caras)if(j>=np)return;
        Listo=!f.IsError()&&f.Tell()==f.TotalSize();
    }
    static const Funda45& Dato(){static const Funda45 ref;return ref;}
    static void Poner(M& g){
        const auto& m=Dato();
        if(!m.Listo||g.MapaLocal.Num()<40010)return;
        Reserva(g);const int base=g.V.Num();
        const V o=V(2.12,2.39,44.43);
        for(const auto& q:m.Manto){
            const double a=q.a/65535.,b=q.b/65535.,c=1.-a-b;
            auto lugar=[&](const TArray<V>& v){return v[q.i]*c+v[q.j]*a+v[q.k]*b;};
            const V guardado=lugar(g.MapaLocal);
            V n=Unit(guardado-o);
            V desplazamiento=n*(.0001*q.d);
            FColor pig(q.vis,q.hemo,123,140);
            g.Vertice(lugar(g.V)+desplazamiento,V::ZeroVector,pig);
            g.MapaLocal.Add(guardado+desplazamiento);
        }
        g.I.Reserve(g.I.Num()+m.Caras.Num());
        for(int i=0;i<m.Caras.Num();i+=3){
            const int j=base+m.Caras[i],k=base+m.Caras[i+1],t=base+m.Caras[i+2];
            const V n=(g.V[t]-g.V[j])^(g.V[k]-g.V[j]);
            g.N[j]+=n;g.N[k]+=n;g.N[t]+=n;
            g.Cara(j,k,t);
        }
        for(int i=base;i<g.N.Num();++i)g.N[i]=Unit(g.N[i]);
    }
};
}
