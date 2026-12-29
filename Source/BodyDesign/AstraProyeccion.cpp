#include "AstraRealidadPrivada.h"

namespace {
using PiezaRA=AstraDatos::FPiezaTC;
using VRA=FVector;
using V2RA=FVector2D;
// La tarjeta se expresa en lados de su cuadrado. Las mallas permanecen en
// milímetros de la TC hasta la última transformación. El valor de Focal es una
// hipótesis modificable, no una calibración individual del objetivo.
FVector girarRA(const FAstraPostura& m,const VRA& a){
    return {m.R[0]*a.X+m.R[1]*a.Y+m.R[2]*a.Z,m.R[3]*a.X+m.R[4]*a.Y+m.R[5]*a.Z,m.R[6]*a.X+m.R[7]*a.Y+m.R[8]*a.Z};
}
inline uint8 canalRA(float a){return uint8(FMath::Clamp(a+.5f,0.f,255.f));}
inline FColor colorRA(FColor a,float luz,float brillo){
    return FColor(canalRA(a.R*luz+brillo),canalRA(a.G*luz+brillo*.94f),canalRA(a.B*luz+brillo*.92f),255);
}
bool perteneceRA(const AstraDatos::FSerie& serie,const PiezaRA& p,int x,int y,int z){
    const auto dentro=FIntVector(x,y,z)-p.OrigenMascara;
    const auto dim=p.TamMascara;
    if(dentro.X<0||dentro.Y<0||dentro.Z<0||dentro.X>=dim.X||dentro.Y>=dim.Y||dentro.Z>=dim.Z)return false;
    const int bit=(dentro.X*dim.Y+dentro.Y)*dim.Z+dentro.Z;
    const int index=p.InicioMascara+(bit>>3);
    return p.InicioMascara>=0&&index<p.InicioMascara+p.BytesMascara&&serie.Mascaras.IsValidIndex(index)&&(serie.Mascaras[index]&(1u<<(bit&7)));
}
}
void FAstraMesaRA::Limites(FAstraAtlas& A){
    auto& TC=A.TC;
    if(!TC.Lista.IsValidIndex(ID))return;
    const auto& p=TC.Lista[ID];
    Piezas.Reset();
    auto agregar=[&](const TCHAR* nombre){
        int32* i=TC.PorId.Find(nombre);if(!i)return;
        if(TC.Lista[*i].Caso==p.Caso)Piezas.AddUnique(*i);
    };
    if(Entorno){
        if(p.Grupo==1||p.Grupo==2){
            if(p.Grupo==1){
                for(auto k:{TEXT("lung_upper_lobe_right"),TEXT("lung_middle_lobe_right"),TEXT("lung_lower_lobe_right"),
                            TEXT("lung_upper_lobe_left"),TEXT("lung_lower_lobe_left"),TEXT("trachea")})agregar(k);
            }else{
                for(auto k:{TEXT("heart"),TEXT("atrial_appendage_left"),TEXT("aorta"),
                            TEXT("pulmonary_vein"),TEXT("superior_vena_cava")})agregar(k);
            }
        }else if(p.Id.StartsWith(TEXT("kidney"))||p.Id==TEXT("urinary_bladder")){
            for(auto k:{TEXT("kidney_left"),TEXT("kidney_right"),TEXT("adrenal_gland_right"),TEXT("adrenal_gland_left")})agregar(k);
        }else if(p.Id==TEXT("stomach")||p.Id==TEXT("liver")||p.Id==TEXT("spleen")||p.Id==TEXT("pancreas")){
            for(auto k:{TEXT("stomach"),TEXT("duodenum"),TEXT("pancreas"),TEXT("spleen")})agregar(k);
        }else{
            TArray<int32> proximas;
            for(int32 j=0;j<TC.Lista.Num();j++){
                if(j==ID||TC.Lista[j].Caso!=p.Caso)continue;
                const auto& q=TC.Lista[j];
                if(q.TamVista.GetMax()>2.4*p.TamVista.GetMax())continue;
                if(FVector::Dist(p.CentroVista,q.CentroVista)<FMath::Max(72.,p.TamVista.GetMax()*.96))proximas.Add(j);
            }
            proximas.Sort([&](int32 x,int32 y){
                return V::DistSquared(TC.Lista[x].CentroVista,p.CentroVista)<V::DistSquared(TC.Lista[y].CentroVista,p.CentroVista);
            });
            for(int32 j=0;j<FMath::Min(3,proximas.Num());j++)Piezas.Add(proximas[j]);
        }
    }
    Piezas.Remove(ID);Piezas.Add(ID);
    FBox conjunto(ForceInit);
    for(int32 i:Piezas){
        const auto& q=TC.Lista[i];
        conjunto+=q.CentroVista-q.TamVista*.5;
        conjunto+=q.CentroVista+q.TamVista*.5;
    }
    Medio=conjunto.GetCenter();Caja=conjunto.GetSize();
    if(const auto* dim=TC.Dimensiones.Find(p.Caso)){
        Primero=FMath::Clamp(FMath::CeilToInt((p.CentroVista.Z-.5*p.TamVista.Z)/1.5+(dim->Z-1)*.5),0,dim->Z-1);
        Ultimo=FMath::Clamp(FMath::FloorToInt((p.CentroVista.Z+.5*p.TamVista.Z)/1.5+(dim->Z-1)*.5),Primero,dim->Z-1);
        Corte=FMath::Clamp(Corte,Primero,Ultimo);
    }
    Renovar=true;
}
void FAstraMesaRA::Elegir(FAstraAtlas& A,int32 num,bool mantener){
    if(!A.TC.Lista.IsValidIndex(num))return;
    ID=num;
    if(!mantener){Giro=-9.;Cabeceo=Seccion?41.:6.;Zoom=1.;}
    const auto& p=A.TC.Lista[ID];
    // Los cortes se dejan en la propia serie para conservar la orientación
    // y el nivel exacto al pasar al visor multiplanar.
    const bool misma=A.TC.Activo==ID&&A.TC.Plano==0;
    const int anterior=A.TC.Pos;
    A.TC.Plano=0;
    A.TC.Eligir(ID);
    Corte=misma&&anterior>=0?anterior:FMath::RoundToInt(p.Corte.Z);
    Limites(A);
    Conteos.Reset();Maximo=IndiceCPU=0;
    const auto tam=p.TamMascara;
    PrimeraCota=p.OrigenMascara.Z;
    if(p.InicioMascara>=0&&p.InicioMascara+p.BytesMascara<=A.TC.Mascaras.Num()
        &&int64(tam.X)*tam.Y*tam.Z<=8ll*p.BytesMascara&&tam.X>0&&tam.Y>0&&tam.Z>0){
        Conteos.SetNumZeroed(tam.Z);
        const uint8* bits=A.TC.Mascaras.GetData()+p.InicioMascara;
        for(int32 fila=0;fila<tam.X*tam.Y;fila++){
            int32 i=fila*tam.Z;
            for(int32 k=0;k<tam.Z;k++,i++)Conteos[k]+=(bits[i>>3]>>(i&7))&1;
        }
        for(int32 n:Conteos){Maximo=FMath::Max(Maximo,n);IndiceCPU+=n;}
    }
}
void FAstraMesaRA::Superficie(const PiezaRA& p,bool principal){
    const uint32 rgb=p.Color;
    FColor albedo((rgb>>16)&255,(rgb>>8)&255,rgb&255);
    if(!principal)albedo=FColor((albedo.R+2*79)/3,(albedo.G+2*141)/3,(albedo.B+2*151)/3);
    Mapa.SetNumUninitialized(p.V.Num());
    const V fuente=V(-.49,-.64,-.89).GetSafeNormal();
    for(int32 j=0;j<p.V.Num();j++){
        FMarcaRA& dst=Mapa[j];
        const V& org=p.V[j];V c=Punto(org);
        dst.Z=float(org.Z);
        if(c.Z<.028){dst.Inversa=0.f;continue;}
        dst.Inversa=float(1./c.Z);
        dst.X=float(W*.5+Focal*c.X/c.Z);
        dst.Y=float(H*.5+Focal*c.Y/c.Z);
        V n=I*p.N[j].X+J*p.N[j].Y+K*p.N[j].Z;
        const V v=(-c).GetSafeNormal();
        if((n|v)<0.)n=-n;
        const double luz=FMath::Max(0.,(n|fuente));
        const double spec=FMath::Pow(FMath::Clamp(n|(v+fuente).GetSafeNormal(),.0,1.),29.);
        const double borde=FMath::Pow(FMath::Max(0.,1.-(n|v)),2.);
        dst.Luz=float(.52+.62*luz+.045*(1.-n.Y));
        dst.Brillo=float(51.*spec+17.*borde);
    }
    FColor* pix=Compuesta.GetData();float* depth=Z.GetData();
    const FMarcaRA* pto=Mapa.GetData();
    for(int i=0;i<p.I.Num();i+=3){
        const FMarcaRA& a=pto[p.I[i]];const FMarcaRA& b=pto[p.I[i+1]];const FMarcaRA& c=pto[p.I[i+2]];
        if(a.Inversa==0.f||b.Inversa==0.f||c.Inversa==0.f)continue;
        if(Seccion&&a.Z>Altura&&b.Z>Altura&&c.Z>Altura)continue;
        const int x0=FMath::Max(0,FMath::FloorToInt(FMath::Min3(a.X,b.X,c.X))),x1=FMath::Min(W-1,FMath::CeilToInt(FMath::Max3(a.X,b.X,c.X)));
        const int y0=FMath::Max(0,FMath::FloorToInt(FMath::Min3(a.Y,b.Y,c.Y))),y1=FMath::Min(H-1,FMath::CeilToInt(FMath::Max3(a.Y,b.Y,c.Y)));
        if(x0>x1||y0>y1)continue;
        const float area=(b.X-a.X)*(c.Y-a.Y)-(b.Y-a.Y)*(c.X-a.X);
        if(FMath::Abs(area)<.001f)continue;
        const float inv=1.f/area;
        float du=(c.Y-a.Y)*inv,dv=(a.Y-b.Y)*inv,eu=(a.X-c.X)*inv,ev=(b.X-a.X)*inv;
        for(int y=y0;y<=y1;y++){
            float u=(x0+.5f-a.X)*du+(y+.5f-a.Y)*eu;
            float v=(x0+.5f-a.X)*dv+(y+.5f-a.Y)*ev;
            int m=y*W+x0;
            for(int x=x0;x<=x1;x++,u+=du,v+=dv,++m){
                if(u<-.00003f||v<-.00003f||u+v>1.00003f)continue;
                const float aa=(1.f-u-v)*a.Inversa,bb=u*b.Inversa,cc=v*c.Inversa;
                const float q=aa+bb+cc;
                if(depth[m]>=q)continue;
                if(Seccion&&(aa*a.Z+bb*b.Z+cc*c.Z)>q*Altura)continue;
                depth[m]=q;
                pix[m]=colorRA(albedo,(a.Luz*aa+b.Luz*bb+c.Luz*cc)/q,(a.Brillo*aa+b.Brillo*bb+c.Brillo*cc)/q);
            }
        }
    }
}
void FAstraMesaRA::Tomografia(FAstraAtlas& A){
    const auto& serie=A.TC;
    const auto& p=serie.Lista[ID];
    const FIntVector* dim=serie.Dimensiones.Find(p.Caso);
    if(!dim||p.Caso!=serie.CasoActivo||Corte<0||Corte>=dim->Z||serie.Voxel.Num()!=3*dim->X*dim->Y*dim->Z)return;
    const int16* vol=reinterpret_cast<const int16*>(serie.Voxel.GetData());
    // Cada rayo se cruza con el plano axial de la misma serie de TC.
    // Se remuestrea el intervalo visible. No se inventa el interior de un órgano.
    const double numerador=(O|K)+(Altura-Medio.Z)*Escala;
    const double d2=FMath::Max(Caja.X,Caja.Y)*.61+5.;
    const double ancho=p.Grupo==1?1500.:p.Grupo==9?1800.:390.;
    const double centro=p.Grupo==1?-500.:p.Grupo==9?450.:45.;
    for(int y=0;y<H;++y){
        V r{(.5-.5*W)/Focal,(y+.5-.5*H)/Focal,1.};
        const double paso=1./Focal;
        for(int x=0;x<W;x++,r.X+=paso){
            const double den=r|K;
            if(FMath::Abs(den)<1.e-7)continue;
            const double z=numerador/den;
            if(z<.03||Z[x+y*W]>1./z)continue;
            const V b=(r*z-O)/Escala;
            const double ax=I|b,ay=J|b;
            if(FMath::Abs(ax)>d2||FMath::Abs(ay)>d2)continue;
            const int xi=FMath::RoundToInt((dim->X-1)*.5-(Medio.X+ax)/1.5);
            const int yi=FMath::RoundToInt((dim->Y-1)*.5+(Medio.Y+ay)/1.5);
            if(xi<0||xi>=dim->X||yi<0||yi>=dim->Y)continue;
            const int idx=(xi*dim->Y+yi)*dim->Z+Corte;
            const double gray=FMath::Clamp(.5+(vol[idx]-centro)/ancho,0.,1.);
            bool aqui=perteneceRA(serie,p,xi,yi,Corte);
            const float g=float(gray);
            FColor t=aqui?FColor(canalRA(24+143*g),canalRA(128+122*g),canalRA(115+106*g)):
                          FColor(canalRA(17+184*g),canalRA(28+184*g),canalRA(37+184*g));
            if(FMath::Max(FMath::Abs(ax),FMath::Abs(ay))>d2-1./Escala*.003)t=FColor(113,222,200);
            Compuesta[x+y*W]=t;Z[x+y*W]=float(1./z);PixCorte++;
        }
    }
}
void FAstraMesaRA::PintarModelo(FAstraAtlas& A){
    auto& t=A.TC;
    if(!t.Lista.IsValidIndex(ID)||Caja.GetMax()<=0.)return;
    auto* d=t.Dimensiones.Find(t.Lista[ID].Caso);
    if(!d)return;
    auto rot=[&](V u){return girarRA(Marco,u);};
    const double yaw=Giro*UE_DOUBLE_PI/180.,pitch=Cabeceo*UE_DOUBLE_PI/180.;
    const double c=FMath::Cos(yaw),s=FMath::Sin(yaw),cp=FMath::Cos(pitch),sp=FMath::Sin(pitch);
    I=rot({c,-sp*s,cp*s});J=rot({-s,-sp*c,cp*c});K=rot({0.,cp,sp});
    Escala=(Seccion?.874:1.025)*Zoom/Caja.GetMax();
    Altura=1.5*(Corte-(d->Z-1)*.5);
    const V centro(Marco.T[0],Marco.T[1],Marco.T[2]);
    const double soporte=.5*Escala*(FMath::Abs(cp*s)*Caja.X+FMath::Abs(cp*c)*Caja.Y+FMath::Abs(sp)*Caja.Z);
    O=centro+rot({0.,0.,.034+soporte});
    Ancla=Pantalla(Punto(t.Lista[ID].CentroVista));
    Z.SetNumZeroed(W*H);
    FMemory::Memzero(Z.GetData(),W*H*sizeof(float));
    // Sombra blanda de contacto sobre la hoja, separada de los píxeles de TV.
    const FVector2D p=Pantalla(centro);
    const double rx=.64*Marco.Ancho*FMath::Clamp(Zoom,.4,1.8),ry=.76*rx;
    const int x0=FMath::Max(0,int(p.X-rx)),x1=FMath::Min(W,int(p.X+rx));
    const int y0=FMath::Max(0,int(p.Y-ry)),y1=FMath::Min(H,int(p.Y+ry));
    for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){
        const double q=1.-FMath::Square((p.X-x)/rx)-FMath::Square((p.Y-y)/ry);
        if(q>0.)Compuesta[y*W+x]=colorRA(Compuesta[y*W+x],float(1.-.29*q*q),0.f);
    }
    for(int i:Piezas)if(auto* pieza=t.Busca(t.Lista[i].Id))Superficie(*pieza,i==ID);
    Pixeles=0;for(float z:Z)if(z>0.f)++Pixeles;
    if(Seccion)Tomografia(A);
}
