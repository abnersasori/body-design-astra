// Lectura binaria de las mismas coordenadas atlas que usa el resto del libro.
// La capa de simulación mueve las superficies en grupo. Una foto no determina el movimiento.
namespace AstraQuirofano {
struct Vert {float X0,Y0,Z0,NX,NY,NZ;uint8 R,G,B,A;};
static_assert(sizeof(Vert)==28);
struct Vert7 {float X0,Y0,Z0,NX,NY,NZ,W,DX,DY,DZ;uint8 R,G,B,A;};
static_assert(sizeof(Vert7)==44);
struct Modelo{
    TArray<Vert> Verts;TArray<int32> Tri;
    bool Leer(FMemoryReader& r,bool atlas,bool guante){
        int32 nv=0,nt=0;r<<nv<<nt;
        if(r.IsError()||nv<1||nv>120000||nt<1||nt>220000||r.Tell()+(atlas?44:28)*nv+nt*12>r.TotalSize())return false;
        Verts.SetNumUninitialized(nv);Tri.SetNumUninitialized(nt*3);
        if(atlas){
            for(auto& p:Verts){
                Vert7 v;r.Serialize(&v,sizeof(Vert7));p={v.X0,v.Y0,v.Z0,v.NX,v.NY,v.NZ,v.R,v.G,v.B,v.A};
            }
        }else r.Serialize(Verts.GetData(),28*nv);
        r.Serialize(Tri.GetData(),12*nt);
        for(auto& v:Verts){
            if(!(FMath::Abs(v.X0)<128.f&&FMath::Abs(v.Y0)<128.f&&FMath::Abs(v.Z0)<128.f&&FMath::Abs(v.NX)<=1.01f&&FMath::Abs(v.NY)<=1.01f&&FMath::Abs(v.NZ)<=1.01f))return false;
            if(guante){const FColor c=C((uint32(v.R)<<16)|(uint32(v.G)<<8)|uint32(v.B));v.R=c.R;v.G=c.G;v.B=c.B;}
        }
        for(int i:Tri)if(i<0||i>=nv)return false;
        return !r.IsError();
    }
};
struct Banco {
    TMap<int32,Modelo> Piezas;
    bool Cargar(const TCHAR* archivo,int modo){
        TArray<uint8> datos;
        if(!FFileHelper::LoadFileToArray(datos,*AstraDatos::Ruta(FString(TEXT("operacion/"))+archivo))||datos.Num()<12||datos.Num()>30000000)return false;
        FMemoryReader r(datos,true);
        if(modo>=2){
            if(FMemory::Memcmp(datos.GetData(),"AG31",4))return false;
            r.Seek(4);return Piezas.Add(-modo).Leer(r,false,true)&&r.Tell()==r.TotalSize();
        }
        const bool atlas=modo==0;
        if(FMemory::Memcmp(datos.GetData(),atlas?"ASTTOR02":"QAT1",atlas?8:4))return false;
        r.Seek(atlas?8:4);int32 n=0;r<<n;
        if(n<=0||n>200)return false;
        if(atlas)r.Seek(24);
        for(int j=0;j<n;j++){
            int32 id=0,vis=0;r<<id;if(atlas)r<<vis;
            if(id<0||id>3300)return false;
            Modelo obj;if(!obj.Leer(r,atlas,false))return false;
            if(!atlas||vis==1||vis==19||vis==3||vis==16)Piezas.Add(id,MoveTemp(obj));
        }
        return !r.IsError();
    }
    Banco(){
        if(!Cargar(TEXT("toracoabdomen.bin"),0)||!Cargar(TEXT("cuerpo_q.bin"),1)||
           !Cargar(TEXT("guante_fino.bin"),2)||!Cargar(TEXT("guante_camara.bin"),3)){
            UE_LOG(LogTemp,Error,TEXT("Faltan piezas del atlas del quirófano."));
        }
    }
};
static const Banco& Modelos(){static const Banco b;return b;}
template<class F>
static void Aplicar(M& g,int id,F crear){
    const auto* obj=Modelos().Piezas.Find(id);if(!obj)return;
    const int ini=g.V.Num(),fin=ini+obj->Verts.Num();
    g.V.Reserve(fin);g.N.Reserve(fin);g.C.Reserve(fin);g.I.Reserve(g.I.Num()+obj->Tri.Num());
    for(const auto& p:obj->Verts){
        V v(p.X0,p.Y0,p.Z0),normal(p.NX,p.NY,p.NZ);
        FColor c(p.R,p.G,p.B,p.A);
        crear(v,normal,c);g.Vertice(v,normal,c);
    }
    for(int i=0;i<obj->Tri.Num();i+=3)g.Cara(ini+obj->Tri[i],ini+obj->Tri[i+1],ini+obj->Tri[i+2]);
}
static void Guante(D& e,const Base& b,bool camara){
    Aplicar(e.Piel[0],camara?-3:-2,[&](V& v,V& n,FColor& c){v=b(v);n=b.Dir(n);c=Ton(c,.96);});
}
static V Decubito(V v){return V(v.X,22.-v.Z,v.Y+12.);}
static V EjeCuerpo(V v){return V(v.X,-v.Z,v.Y);}
static V Dentro(V v,bool sobre){return sobre?Decubito(v):v;}
static double XLinea(double z){
    static const double eje[][2]={{24.,-2.},{25.9,1.35},{26.7,2.7},{27.5,3.98},{28.4,4.56},{29.3,4.76},{30.5,4.9},{32.,4.69},{33.6,4.12},{34.6,3.77},{35.6,3.21},{36.8,2.45},{38.,1.}};
    for(int i=1;i<13;i++)if(z<eje[i][0])return L(eje[i-1][1],eje[i][1],(z-eje[i-1][0])/(eje[i][0]-eje[i-1][0]));
    return 1.;
}
static double YLinea(double z){
    static const double xy[]={7.071,7.01,6.865,6.489,6.092,5.629,5.365,4.938,4.647,4.372,4.149,3.93,3.731,3.575,3.462,3.343,3.178,3.035,2.953,2.827,2.66,2.585,2.548};
    const double i=FMath::Clamp((z-26.12)*22./10.53,0.,22.);const int j=FMath::Min(int(i),21);return L(xy[j],xy[j+1],i-j);
}
struct Anatomia {
    bool Mesa=false,Perfil=false;
    double Separa=0.,Plegado=0.,Latido=0.,Aliento=0.,Retraer=0.,Distension=0.;
    double Mezcla=0.,Tiempo=0.;
    V Origen=O;
    V Ubicar(V p)const{return Origen+Dentro(p,Mesa);}
    V Corte(V v,bool afuera)const{
        const double d=FMath::Abs(v.X-XLinea(v.Z));
        const double factor=1.-S(d,0.,afuera?2.6:1.53);
        v.Y=L(v.Y,YLinea(v.Z)+.028*(v.Y-YLinea(v.Z)),Plegado*factor);
        v.X+=Plegado*factor*(afuera?.067:-.067);
        if(afuera)v+=V(4.47,1.28,-.74)*Separa;
        return v;
    }
    V Pared(V v)const{
        const double d=1.-S(v.X,6.2,10.8);
        const double onda=S(v.Y,3.1,8.1)*(1.-S(v.Z,30.,34.2))*G((v.X-(8.4-11.5*Frac(Tiempo*.225)))/1.18);
        v.Y+=S(v.Y,3.,8.5)*(.45*Distension-.59*Mezcla*onda);
        v.Z+=Mezcla*onda*.21*d;
        return v;
    }
    void Pieza(D& e,int id,uint32 tono=0,double luz=1.)const{
        const FColor cambiar=C(tono);
        const bool hg=id>=1542&&id<=1548;
        const bool cor=id==1945||id==1952||id==1953;
        const bool pulmon=id>=2242&&id<=2246;
        const bool asa=id>=2067&&id<=2121;
        const double pulso=Latido*(G((Frac(Tiempo*1.23)-.23)/.127)+.18*G((Frac(Tiempo*1.23)-.08)/.04));
        Aplicar(e.Piel[e.Capa],id,[&](V& v,V& n,FColor& c){
            if(tono)c=Ton(cambiar,.9+.088*std::sin(1.53*v.Z-2.1*v.X)+.079*std::sin(1.87*v.Y+1.27*v.X));
            if(cor){
                const V centro(.81,4.32,44.76);
                v=centro+(v-centro)*V(1.-.048*pulso,1.-.064*pulso,1.-.062*pulso);
            }
            if(asa)c=Ton(c,.73+.27*S(v.Y,2.,8.));
            if(hg){
                const double q=Retraer*S(v.X,-10.,.23);v.Z+=q*3.6;v.Y+=q*.84;
                if(Perfil)c=Ton(c,.78);
            }
            if(id==431||pulmon){v.Z+=(2.2*Distension-.82*Aliento)*S(v.Z,22.,34.)*(1.-S(v.Z,40.,53.));}
            if(id==2057)v=Pared(v);
            if(id==3057||id==3058){
                const double d=FMath::Abs(v.X-XLinea(v.Z));
                if(d<.42)c=Mez(c,C(0xA1473F),.63*(1.-S(d,0.,.42))*Plegado);
                v=Corte(v,id==3058);
                if(id==3058)c=Ton(c,1.-.33*Separa);
            }
            if(luz!=1.)c=Ton(c,luz);
            if(Mesa)n=EjeCuerpo(n);
            v=Ubicar(v);
        });
    }


    void Higado(D& e)const{
        for(int i=1542;i<=1548;++i)Pieza(e,i,0x84342F,.93+.013*(i-1542));
        Pieza(e,2138,0x7E302B);
    }
    void Intestino(D& e,bool completo=true)const{
        if(completo)for(int i=2067;i<=2121;++i)Pieza(e,i);
        Pieza(e,2059);Pieza(e,2060);Pieza(e,2065,0xCF9274,.87);Pieza(e,2066,0xE4A080);
    }
    void Torax(D& e,bool corazon=true,bool traquea=true)const{
        if(traquea){Pieza(e,2054);Pieza(e,1963);Pieza(e,2052);}
        if(corazon){
            Pieza(e,1675);Pieza(e,1183);Pieza(e,1236);Pieza(e,1258);Pieza(e,2140);
            Pieza(e,1952);Pieza(e,1953);Pieza(e,1945);
        }
        for(int i=2242;i<=2246;++i)Pieza(e,i);
    }
    void Costillas(D& e)const{
        for(const auto& kv:Modelos().Piezas)if(kv.Key>=432&&kv.Key<722)Pieza(e,kv.Key);
    }
    void Grapas(D& e,double extremo=1.)const{
        for(int lado:{-1,1}){
            Puntos cicatriz;
            const V desp=lado<0?O:V(4.47,1.28,-.74)*Separa;
            auto pos=[&](double z,double x,double y=0.){return Ubicar(V(XLinea(z)+lado*(.059+x),YLinea(z)+y,z)+desp);};
            for(int i=0;i<=100;i++)cicatriz.Add(pos(26.05+10.52*i*extremo/100.,.0));
            e.Tubo(cicatriz,.063,0x903128,8);
            for(int i=0;i<33*extremo;i++)for(int j=0;j<2;j++){
                const double z=26.1+i*.318+j*.144,d=.047+j*.048;
                e.Tubo({pos(z,d,.055),pos(z,d,.142),pos(z+.154,d,.142),pos(z+.154,d,.055)},.023,0xD5DAD9,5);
            }
        }
    }
};
// Primera intersección de una proyección frontal con la serosa del atlas.
// La red fina es ilustrativa; sus puntos se acomodan a la pared, incluidos los latidos del modelo.
struct Superficie {
    static constexpr int N=181;
    float y[N][N];
    Superficie(){
        for(auto& fila:y)for(auto& u:fila)u=-42.f;
        const auto* m=Modelos().Piezas.Find(2057);if(!m)return;
        auto xy=[&](int v){const auto& q=m->Verts[v];return V((q.X0+4.)*12.,(q.Z0-24.)*12.,q.Y0);};
        for(int i=0;i<m->Tri.Num();i+=3){
            const V a=xy(m->Tri[i]),b=xy(m->Tri[i+1]),c=xy(m->Tri[i+2]);
            const V h=b-a,k=c-a;const double d=h.X*k.Y-h.Y*k.X;if(FMath::Abs(d)<.00001)continue;
            const int iz=FMath::Max(0,int(FMath::Min3(a.X,b.X,c.X)));
            const int dr=FMath::Min(N-1,int(FMath::Max3(a.X,b.X,c.X)+1.));
            const int mn=FMath::Max(0,int(FMath::Min3(a.Y,b.Y,c.Y)));
            const int mx=FMath::Min(N-1,int(FMath::Max3(a.Y,b.Y,c.Y)+1.));
            for(int f=mn;f<=mx;f++)for(int j=iz;j<=dr;j++){
                const double v=((j-a.X)*k.Y-(f-a.Y)*k.X)/d,w=(h.X*(f-a.Y)-h.Y*(j-a.X))/d;
                if(v>=-.0001&&w>=-.0001&&v+w<=1.0001)y[j][f]=FMath::Max(y[j][f],float(a.Z+v*h.Z+w*k.Z));
            }
        }
    }
    double Altura(double x,double z)const{
        x=(x+4.)*12.;z=(z-24.)*12.;
        const int i=int(x),j=int(z);
        if(i<0||i>=N-1||j<0||j>=N-1)return -42.;
        const double a=y[i][j],b=y[i+1][j],c=y[i][j+1],d=y[i+1][j+1];
        return L(L(a,b,x-i),L(c,d,x-i),z-j);
    }
};
static const Superficie& Serosa(){static const Superficie v;return v;}
static void VasosGastricos(D& e,const Anatomia& a,bool fina){
    const auto& piel=Serosa();const int cant=fina?18:12;
    for(int i=0;i<cant;i++){
        const bool curvatura=i<9;const double tramo=Frac(i*.61803);
        const double x0=curvatura?(i<5?.4+1.43*i:8.73+.82*std::sin(1.41*i)):3.45+.75*std::sin(i*5.);
        const double z0=curvatura?(i<5?26.85+.18*i:28.8+1.65*(i-5)):30.2+5.9*tramo;
        const double salto=curvatura?(i<5?.47+H(i+7):-(2.5+H(i+17))):2.7;
        const double subir=curvatura?(i<5?2.+1.65*H(i+51):1.2*std::sin(i*4.87)):-1.+H(i+27)*1.63;
        for(int rama=0;rama<(fina?4:2);rama++){
            const double start=rama?.27+.125*rama:0.;
            Puntos linea;
            for(int j=0;j<=23;j++){
                const double t=start+double(j)/23.*(rama?.38:1.);
                const double dx=rama?(rama%2?.81:-.73)*(t-start)*1.5:0.;
                const double x=x0+salto*t-subir*dx+.061*std::sin(11.*t+2.*i)+.03*std::sin(32.*t-i);
                const double z=z0+subir*t+salto*dx+.058*std::sin(10.*t+4.*i);
                const double h=piel.Altura(x,z);
                if(h<.05){if(!linea.IsEmpty())break;continue;}
                V p=a.Pared(V(x,h+.009,z));
                if(a.Plegado>0.){
                    const bool ext=x>XLinea(z);if(FMath::Abs(x-XLinea(z))<.22)break;
                    p=a.Corte(p,ext);
                }
                const auto v=a.Ubicar(p);
                if(!linea.IsEmpty()&&(v-linea.Last()).Size()>.72)break;
                linea.Add(v);
            }
            if(linea.Num()>2)e.Tubo(linea,rama==0?.037:rama==1?.022:.014,i%4==1?0x864046:0xAA3E39,fina?7:5);
        }
    }
}
static void Gaster(D& e,const Anatomia& a,bool fina=false){
    const int inicio=e.Piel[0].C.Num();
    if(a.Plegado>0.||a.Separa>0.){a.Pieza(e,3057);a.Pieza(e,3058);}
    else a.Pieza(e,2057,0xCE7967);
    for(int j=inicio;j<e.Piel[0].C.Num();j++)e.Piel[0].C[j].A=231;
    VasosGastricos(e,a,fina);
    if(a.Plegado>.88)a.Grapas(e,S(a.Plegado,.88,1.));
}
// Campo en torno al tronco. El paño limita la piel visible a la región de estudio.
static void Contorno(D& e,bool mesa,bool cabeza,bool brazo,bool transparencia=false){
    const auto* objeto=Modelos().Piezas.Find(2247);if(!objeto)return;
    auto& g=e.Piel[transparencia?1:0];
    const int ini=g.V.Num();const auto& m=*objeto;
    for(const auto& p:m.Verts){
        V v(p.X0,p.Y0,p.Z0),n(p.NX,p.NY,p.NZ);
        const bool brazoLocal=FMath::Abs(v.X)>15.9&&v.Z<48.;
        if(!brazoLocal&&v.Z<53.){
            const double q=G((v.Z-24.)/14.2);
            v.X*=1.+.146*q;v.Y+=3.24*q*S(v.Y,0.,9.);
        }
        FColor c=FColor(p.R,p.G,p.B,255);
        if(v.Z>74.7&&v.Y<8.4)c=C(0x405E74);
        else if(v.Z>60.&&v.Z<69.55&&v.Y>5.)c=C(0x9DC2C9);
        g.Vertice(Dentro(v,mesa),mesa?EjeCuerpo(n):n,c);
    }
    for(int j=0;j<m.Tri.Num();j+=3){
        const auto& v=m.Verts[m.Tri[j]];
        const bool lat=FMath::Abs(v.X0)>15.25&&v.Z0>-15.&&v.Z0<55.;
        if((v.Z0>=55.&&cabeza)||(lat&&brazo)||(transparencia&&v.Z0>14.&&v.Z0<61.)){
            g.Cara(ini+m.Tri[j],ini+m.Tri[j+1],ini+m.Tri[j+2]);
        }
    }
}
}
