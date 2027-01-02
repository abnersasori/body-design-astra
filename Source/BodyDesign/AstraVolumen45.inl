// Muestreo de las superficies del atlas. Unidades anatómicas en centímetros.
namespace A45 {
inline double Sat(double x){return FMath::Clamp(x,0.,1.);}
inline double Rampa(double a,double b,double t){double s=Sat((t-a)/(b-a));return s*s*(3.-2.*s);}
inline double Cua(double x){return x*x;}
inline double Camp(double x){double t=x*x;return 1./(1.+t*(1.+.54*t+.21*t*t));}
inline double Onda(double x){return FMath::Sin(x);}
inline double Cos(double x){return FMath::Cos(x);}
inline V Unit(V eje){return eje.GetSafeNormal(1.e-14,V(0.,1.,0.));}
inline uint8 Byte(double x){return uint8(Sat(x)*255.+.49);}
inline FColor Mat(int id,double ao=1.,double hemo=.4,double sat=.5){return FColor(Byte(ao),Byte(hemo),Byte(sat),uint8(id));}
inline void Reserva(M& g){if(g.MapaLocal.Num()<g.V.Num())g.MapaLocal.Append(g.V.GetData()+g.MapaLocal.Num(),g.V.Num()-g.MapaLocal.Num());}
struct Nodo45 {
    V p,uv;
    FColor mat;
    Nodo45(V pos,FColor c):p(pos),uv(pos),mat(c){}
    Nodo45(V pos,V coord,FColor c):p(pos),uv(coord),mat(c){}
};
template<typename Eval>
static int32 Lamina(M& g,int nx,int ny,Eval eval,bool bucle=false){
    const int b=g.V.Num(),w=nx+1;
    Reserva(g);
    for(int j=0;j<=ny;j++)for(int i=0;i<=nx;i++){
        auto t=eval(double(i)/nx,double(j)/ny);
        g.Vertice(t.p,V::UpVector,t.mat);g.MapaLocal.Add(t.uv);
        if(i&&j){const int a=b+(j-1)*w+i-1;g.Cara(a,a+1,a+w);g.Cara(a+w,a+1,a+w+1);}
    }
    for(int j=0;j<=ny;j++)for(int i=0;i<=nx;i++){
        int k=b+j*w+i;
        const V dx=g.V[k+(i<nx?1:bucle?1-nx:0)]-g.V[k-(i?1:bucle?1-nx:0)];
        const V dy=g.V[k+(j<ny?w:0)]-g.V[k-(j>0?w:0)];
        g.N[k]=Unit(dx^dy);
    }
    return b;
}
// Las fibras finas siguen los vértices de su soporte en vez de flotar en el plano de la pantalla.
static V PuntoPano(const M& g,int b,int nx,int ny,double a,double t,bool mapa=false){
    const double u=Sat(a)*nx,v=Sat(t)*ny;
    const int i=FMath::Min(nx-1,int(u)),j=FMath::Min(ny-1,int(v)),idx=b+j*(nx+1)+i;
    const TArray<V>& vtx=mapa?g.MapaLocal:g.V;
    return FMath::Lerp(FMath::Lerp(vtx[idx],vtx[idx+1],u-i),FMath::Lerp(vtx[idx+nx+1],vtx[idx+nx+2],u-i),v-j);
}
template<typename Eval>
static void Filamento(M& g,int n,int lados,Eval eval,V referencia=V::UpVector){
    Reserva(g);
    int base=g.V.Num();
    auto prev=eval(0.);
    auto act=prev;
    V u=referencia;
    for(int i=0;i<=n;i++){
        const double t=double(i)/n;
        const auto sig=eval(FMath::Min(1.,double(i+1)/n));
        const V dir=Unit(sig.p-prev.p);
        if(FMath::Abs(dir|u)>.95)u=FMath::Abs(dir.Z)>.85?V(1.,0.,0.):V(0.,0.,1.);
        u=Unit(u-dir*(u|dir));const V y=Unit(dir^u);
        for(int k=0;k<lados;k++){
            const double a=k*(2.*UE_DOUBLE_PI)/lados;
            const V norm=u*Cos(a)+y*Onda(a);
            g.Vertice(act.p+norm*act.r,norm,act.mat);g.MapaLocal.Add(act.uv+norm*act.r);
            if(i){
                const int b=base+(i-1)*lados;const int ix=b+k,j=b+(k+1)%lados;
                g.Cara(ix,j,ix+lados);g.Cara(j,j+lados,ix+lados);
            }
        }
        prev=act;act=sig;
    }
}
struct Trama45 {
    V p,uv;
    double r;
    FColor mat;
    Trama45(V c,double radius,FColor color):p(c),uv(c),r(radius),mat(color){}
    Trama45(V c,V coord,double radius,FColor color):p(c),uv(coord),r(radius),mat(color){}
};
// Mapa óptico de altura calculado de los triángulos actuales, nunca de un fotograma.
struct Superficie45 {
    TArray<float> Datos;
    V Origen=V::ZeroVector,Frente=V::RightVector,X=V::ForwardVector,Z=V::UpVector;
    double Pasos=1.;
    int W=0,H=0;
    double MitadX=0.,MitadZ=0.;
    V Local(V q)const{
        q-=Origen;
        return V((q|X)*Pasos+MitadX,(q|Z)*Pasos+MitadZ,((q|Frente)));
    }
    void Construir(const M& g,V centro,V n,double ancho,double alto,int resol,int primer=0,int fin=-1,bool soloMusculo=false){
        Origen=centro;Frente=Unit(n);X=Unit(Frente^V::UpVector);Z=Unit(X^Frente);
        W=resol;H=FMath::Max(2,int(resol*alto/ancho));MitadX=W*.5;MitadZ=H*.5;
        Pasos=W/ancho;Datos.Init(-1.e5f,W*H);
        const int lim=fin<0?g.I.Num():FMath::Min(g.I.Num(),fin);
        TArray<V> p;p.SetNumUninitialized(g.V.Num());
        for(int j=0;j<g.V.Num();++j)p[j]=Local(g.V[j]);
        for(int j=primer;j<lim;j+=3){
            const int a=g.I[j],b=g.I[j+1],c=g.I[j+2];
            if(soloMusculo&&g.C[a].A!=232&&g.C[a].A!=235)continue;
            const V p0=p[a],p1=p[b],p2=p[c];
            const int izquierda=FMath::Max(0,FMath::CeilToInt32(FMath::Min3(p0.X,p1.X,p2.X)));
            const int derecha=FMath::Min(W-1,FMath::FloorToInt32(FMath::Max3(p0.X,p1.X,p2.X)));
            if(izquierda>derecha)continue;
            const int bajo=FMath::Max(0,FMath::CeilToInt32(FMath::Min3(p0.Y,p1.Y,p2.Y)));
            const int altoT=FMath::Min(H-1,FMath::FloorToInt32(FMath::Max3(p0.Y,p1.Y,p2.Y)));
            if(bajo>altoT)continue;
            const V d=p1-p0,e=p2-p0;
            const double det=d.X*e.Y-d.Y*e.X;if(FMath::Abs(det)<1.e-8)continue;
            double inv=1./det;
            for(int y=bajo;y<=altoT;++y){
                double hi=y-p0.Y;
                double u=((izquierda-p0.X)*e.Y-hi*e.X)*inv,h=(hi*d.X-(izquierda-p0.X)*d.Y)*inv;
                for(int i=izquierda;i<=derecha;++i,u+=e.Y*inv,h-=d.Y*inv){
                    if(u<-.0001||h<-.0001||u+h>1.0001)continue;
                    auto& valor=Datos[y*W+i];valor=FMath::Max(valor,float(p0.Z+d.Z*u+e.Z*h));
                }
            }
        }
    }
    double Altura(double x,double z,double falta)const{
        const double a=x*Pasos+MitadX,b=z*Pasos+MitadZ;
        int k=int(a),m=int(b);
        if(k<0||k>=W-1||m<0||m>=H-1)return falta;
        const int i=k+m*W;
        const double p=Datos[i],q=Datos[i+1],r=Datos[i+W],s=Datos[i+W+1];
        if(FMath::Min(FMath::Min(p,q),FMath::Min(r,s))< -1.e4)return falta;
        return FMath::Lerp(FMath::Lerp(p,q,a-k),FMath::Lerp(r,s,a-k),b-m);
    }
    void Sombras(M& g,int limite,double alpha)const{
        const double tolerancia=.30/Pasos;
        for(int i=0;i<limite;i++){
            auto& col=g.C[i];
            if(col.A<140||col.A>169)continue;
            const V p=Local(g.V[i]);
            const int x=FMath::RoundToInt32(p.X),y=FMath::RoundToInt32(p.Y);
            if(x<4||x>=W-4||y<4||y>=H-4)continue;
            const int o=x+y*W;
            double factor=0.;
            for(int offset:{0,1,-1,W,-W,2+W,2-W,-2+W,-2-W,3*W+2,-3*W+2,3*W-2,-3*W-2}){
                const double dif=Datos[o+offset]-p.Z;
                factor+=Rampa(tolerancia,.072+1.25/Pasos,dif);
            }
            col.R=Byte((double(col.R)/255.)*(1.-alpha*factor/13.));
        }
    }
};
static V DireccionLuz(bool reverso=false){return Unit(reverso?V(.225,-1.,.53):V(-.27,1.,.51));}
static double Margen(int lado,double z){
    return (lado>0?6.50:4.10)*(.51+.49*Rampa(38.3,42.2,z)*(1.-Rampa(49.,54.3,z)))*Rampa(36.2,38.48,z)*(1.-Rampa(54.05,55.40,z));
}
struct Region45 {
    struct Grupo {int Id=0,Tipo=0;TArray<V> P,N;TArray<uint16> I;};
    TArray<Grupo> Bloques;
    bool Disponible=false;
    Region45(){
        TArray<uint8> bin;
        if(!FFileHelper::LoadFileToArray(bin,*AstraDatos::Ruta(TEXT("operacion/laminas/entorno45.bin")))||
           bin.Num()!=1027656||FMemory::Memcmp(bin.GetData(),"CAMPO045",8))return;
        FMemoryReader r(bin,true);
        r.Seek(8);int32 n=0;r<<n;
        if(n!=16)return;
        for(int k=0;k<n;++k){
            uint16 id=0,t=0;int32 np=0,nt=0;r<<id<<t<<np<<nt;
            if(t<1||t>6||np<3||np>30000||nt<1||nt>40000||r.Tell()+12*np+6*nt>r.TotalSize())return;
            auto& pieza=Bloques.AddDefaulted_GetRef();
            pieza.Id=id;pieza.Tipo=t;
            for(int i=0;i<np;i++){
                int16 x=0,y=0,z=0,nx=0,ny=0,nz=0;r<<x<<y<<z<<nx<<ny<<nz;
                pieza.P.Emplace(x*.005,y*.005,z*.005);
                pieza.N.Add(Unit(V(nx,ny,nz)));
            }
            pieza.I.SetNumUninitialized(nt*3);
            r.Serialize(pieza.I.GetData(),nt*6);
            for(uint16 j:pieza.I)if(j>=np)return;
        }
        Disponible=!r.IsError()&&r.Tell()==r.TotalSize();
    }
    static const Region45& Instancia(){static const Region45 reg;return reg;}
    static void Agregar(M& g,double t,bool pared=false){
        const auto& datos=Instancia();
        if(!datos.Disponible)return;
        Reserva(g);
        for(auto& b:datos.Bloques){
            if(pared&&b.Tipo!=4)continue;
            const int i0=g.V.Num();
            for(int k=0;k<b.P.Num();k++){
                V p=b.P[k],n=b.N[k],q=p;
                const int lado=p.X>0.?1:-1;
                double x=FMath::Abs(p.X),z=p.Z;
                FColor mat=Mat(146,.63,.28);
                switch(b.Tipo){
                    case 1:{
                        double movil=Rampa(32.,40.,z)*(1.-Rampa(48.,57.,z))*(1.-Rampa(5.,12.,x));
                        // Retracción ilustrativa de la pleura: mantener cada lóbulo y su lado.
                        double despl=(lado>0?1.24:1.01)*movil;
                        q.X+=lado*(despl+.22*movil*Onda(t*1.19));
                        q.Y-=movil*(1.83+.58*Rampa(2.,7.,p.Y))-.16*Onda(t*1.19);
                        q.Z+=.235*movil*Onda(t*1.19);
                        mat=Mat(147,.73-.18*Rampa(.8,8.,x),.32);
                        break;}
                    case 2:q.Z+=.37+.18*Onda(t*1.19);mat=Mat(158,.67,.27);break;
                    case 3:
                    case 4:if(!pared)q.X+=lado*Margen(lado,z)*(1.-Rampa(2.8,15.7,x));
                        mat=Mat(146,b.Tipo==3?.65:.7,.31);break;
                    case 5:mat=Mat(159,.57,.41);break;
                    case 6:mat=Mat(151,.46,.35);break;
                    default:break;
                }
                g.Vertice(q,n,mat);g.MapaLocal.Add(p);
            }
            for(int j=0;j<b.I.Num();j+=3)g.Cara(i0+b.I[j],i0+b.I[j+1],i0+b.I[j+2]);
        }
    }
};
}
