#include "AstraViajeOxigeno.h"
#include "AstraOxigenoFormas.h"
#include "AstraPanelParalelo.h"
#include "AstraCanalENaC.inl"
#include "Misc/FileHelper.h"
#include "HAL/PlatformApplicationMisc.h"

namespace AstraSondaATPasa {
using namespace AstraLienzoParalelo;
using V=FVector;
using S=FAstraViajeOxigeno;
constexpr double Esc=.384;
constexpr int W=97;
constexpr double Lim=12.;
static const TCHAR* const Ids[]={TEXT("7E1Z"),TEXT("7E21"),TEXT("7E20"),TEXT("7E21")};
static const TCHAR* const Em[]={TEXT("30947"),TEXT("30949"),TEXT("30948"),TEXT("30949")};
static const TCHAR* const Siglas[]={TEXT("E1   /   Na⁺"),TEXT("E1   /   ATPγS"),TEXT("E2   /   K⁺"),TEXT("Bolsillo de ATPγS")};
static constexpr double Factores[]={1.,.75,1.25};
static FString Marca(int parte,int j){
    if(parte==3)return j?TEXT("Pγ de ATPγS"):TEXT("Oδ2 de Asp376");
    return FString(parte==2?TEXT("K⁺   "):TEXT("Na⁺   "))+FString::FromInt(1101+j);
}
struct FRegion {
    struct FForma {
        TArray<FVector3f> XYZ,Normales;
        TArray<uint16> Indices;
    } Superficies[3];
    V Desplaza,U,N,Arr;
    int Lx=0,Ly=0,Lz=0,NumSitios=0;
    float Nivel=.0f;
    V P[3];
    float Centro[3]={};
    TArray<float> Datos;
    mutable TArray<float> Acumulada;
    // De un punto tridimensional del visor al vóxel más próximo por abajo.
    // Los ocho vecinos son valores nativos del depósito. No se interpola un PNG.
    double Senal(const V& p)const{
        const V u=Desplaza+p.X*U+p.Y*N+p.Z*Arr;
        const int i=FMath::FloorToInt(u.X),j=FMath::FloorToInt(u.Y),k=FMath::FloorToInt(u.Z);
        if(i<0||j<0||k<0||i+1>=Lx||j+1>=Ly||k+1>=Lz)return .0;
        const double dx=u.X-i,dy=u.Y-j,dz=u.Z-k;
        const float* origen=Datos.GetData()+i+Lx*(j+Ly*k);
        auto fila=[dx](const float* t){return t[0]+dx*(double(t[1])-t[0]);};
        auto hoja=[&](const float* t){return FMath::Lerp(fila(t),fila(t+Lx),dy);};
        return FMath::Lerp(hoja(origen),hoja(origen+Lx*Ly),dz);
    }
};
struct FMuestras {
    FRegion Mapas[4];
    bool Lista=false;
    FMuestras(){
        TArray<uint8> recurso;
        if(!FFileHelper::LoadFileToArray(recurso,*AstraDatos::Ruta(TEXT("origenes/sonda_ciclo.bin")))||recurso.Num()!=7445890)return;
        FMemoryReader f(recurso,true);
        char id[8];int32 t=0;
        f.Serialize(id,8);f<<t;
        if(FMemory::Memcmp(id,"ASTION01",8)||t!=4)return;
        static_assert(sizeof(FVector3f)==12);
        for(int k=0;k<4;++k){
            FRegion& m=Mapas[k];
            int32 numero=0;
            f<<numero<<m.NumSitios<<m.Nivel<<m.Lx<<m.Ly<<m.Lz;
            if(numero!=k||m.NumSitios!=(k<2?3:2)||!FMath::IsNearlyEqual(m.Nivel,k%2?.045f:.03f,.000001f))return;
            if(m.Lx<16||m.Lx>46||m.Ly<16||m.Ly>46||m.Lz<16||m.Lz>46)return;
            for(V* q:{&m.Desplaza,&m.U,&m.N,&m.Arr}){
                double r[3]={};f.Serialize(r,24);
                *q=V(r[0],r[1],r[2]);
                if(q->ContainsNaN()||q->SizeSquared()>3.*46.*46.)return;
            }
            if(FMath::Abs(((m.U^m.N)|m.Arr)+1./(1.087*1.087*1.087))>.00001)return;
            for(int j=0;j<m.NumSitios;++j){
                float r[4]={};f.Serialize(r,16);
                m.P[j]=V(r[0],r[1],r[2]);
                if(m.P[j].ContainsNaN()||m.P[j].Size()>11.||FMath::Abs(m.P[j].Y)>6.||!FMath::IsFinite(r[3]))return;
                m.Centro[j]=r[3];
            }
            const int nv=m.Lx*m.Ly*m.Lz;
            if(f.TotalSize()-f.Tell()<4*nv)return;
            m.Datos.SetNumUninitialized(nv);
            f.Serialize(m.Datos.GetData(),4*nv);
            for(float q:m.Datos)if(!FMath::IsFinite(q)||q>2.f||q< -2.f)return;
            for(int j=0;j<m.NumSitios;++j)if(FMath::Abs(m.Senal(m.P[j])-m.Centro[j])>1.e-6)return;
            for(auto& sup:m.Superficies){
                int32 n=0,ni=0;f<<n<<ni;
                if(n<32||n>=64000||ni<6||ni%3||ni>348000||f.TotalSize()-f.Tell()<24*n+2*ni)return;
                sup.XYZ.SetNumUninitialized(n);sup.Normales.SetNumUninitialized(n);sup.Indices.SetNumUninitialized(ni);
                f.Serialize(sup.XYZ.GetData(),12*n);f.Serialize(sup.Normales.GetData(),12*n);f.Serialize(sup.Indices.GetData(),2*ni);
                for(int j=0;j<n;++j)if(sup.XYZ[j].ContainsNaN()||sup.XYZ[j].GetAbsMax()>11.01f||
                    sup.Normales[j].ContainsNaN()||FMath::Abs(sup.Normales[j].SizeSquared()-1.f)>.005f)return;
                for(uint16 i:sup.Indices)if(i>=n)return;
            }
        }
        Lista=!f.IsError()&&f.AtEnd();
    }
};
#include "AstraFocoATP.inl"
#include "AstraProyeccionATP.inl"
static const FMuestras& Depositos(){static FMuestras datos;return datos;}


static void Plano(FAstraAtlas& a,const FRegion& m,double y,double nivel,bool contorno,const float* promedio=nullptr){
    namespace ME=AstraCanalENaC::Detalle;
    auto& piel=a.E.Piel[0];
    const int inicio=piel.V.Num();
    ME::Reservar(piel,W*W+11000,(W-1)*(W-1)*6+18400);
    constexpr double Lado=2.*Lim/(W-1);
    TArray<double> senal;
    senal.Reserve(W*W);
    const V frente=V::RightVector;
    for(int iz=0;iz<W;++iz)for(int ix=0;ix<W;++ix){
        const V p(ix*Lado-Lim,y,iz*Lado-Lim);
        const double k=promedio?promedio[iz*W+ix]:m.Senal(p);
        senal.Add(k);
        // La paleta varía entre depósitos. Permanece fija al cambiar el nivel de un depósito.
        const int indice=FMath::Clamp(FMath::RoundToInt(4736.*k/m.Nivel),-2048,14336);
        piel.Vertice(p*Esc,frente,ME::Tono(int16(indice)));
    }
    const FColor oro=AstraColor(0xFFD88F).ToFColor(false);
    auto emitir=[&](int i,int j,int k){
        piel.Cara(inicio+i,inicio+j,inicio+k);
        if(!contorno)return;
        bool p=senal[i]>=nivel,q=senal[j]>=nivel,r=senal[k]>=nivel;
        if(p==q&&q==r)return;
        if(p==q)Swap(i,k);else if(p==r)Swap(i,j);
        auto borde=[&](int t){
            const double f=(nivel-senal[i])/(senal[t]-senal[i]);
            return FMath::Lerp(piel.V[inicio+i],piel.V[inicio+t],f);
        };
        ME::Segmento(piel,borde(j),borde(k),frente,Esc*.55,oro);
    };
    for(int j=0;j<W-1;++j)for(int i=0;i<W-1;++i){
        int k=i+j*W;
        emitir(k,k+W,k+1);emitir(k+1,k+W,k+W+1);
    }
}
static void Relieve(FAstraAtlas& a,const FRegion::FForma& m,double y,bool cortar){
    namespace ME=AstraCanalENaC::Detalle;
    auto& p=a.E.Piel[0];
    const int inicio=p.V.Num(),nv=m.XYZ.Num();
    ME::Reservar(p,nv+4500,m.Indices.Num()+6600);
    const FLinearColor tinta=AstraColor(0x4BC2C5);
    const V luz=V(.86,.48,.91).GetSafeNormal();
    for(int j=0;j<nv;++j){
        const V n(m.Normales[j]);
        const float valor=float(.43+.46*FMath::Max(0.,luz|n)+.11*FMath::Abs(n.X));
        auto color=tinta*valor;color.A=1.f;
        p.Vertice(V(m.XYZ[j])*Esc,n,color.ToFColor(false));
    }
    // Comparten arista las caras vecinas. Se conserva sólo la mitad alejada
    // de la cara frontal del corte, sin añadir materia para tapar el borde.
    TMap<uint32,int> cortes;
    auto borde=[&](int i,int j){
        if(i>j)Swap(i,j);
        const uint32 clave=(uint32(i)<<16)|uint32(j);
        if(const int* antes=cortes.Find(clave))return *antes;
        const double t=(y-double(m.XYZ[i].Y))/(double(m.XYZ[j].Y)-m.XYZ[i].Y);
        if(t<1.e-7)return inicio+i;
        if(t>1.-1.e-7)return inicio+j;
        const V q=FMath::Lerp(V(m.XYZ[i]),V(m.XYZ[j]),t);
        const V n=FMath::Lerp(V(m.Normales[i]),V(m.Normales[j]),t).GetSafeNormal();
        int id=p.V.Num();
        p.Vertice(q*Esc,n,AstraColor(0xD4CC9D).ToFColor(false));
        cortes.Add(clave,id);return id;
    };
    for(int j=0;j<m.Indices.Num();j+=3){
        const uint16* tri=m.Indices.GetData()+j;
        int pol[4]={},n=0;
        if(!cortar){p.Cara(inicio+tri[0],inicio+tri[1],inicio+tri[2]);continue;}
        for(int i=0;i<3;++i){
            int k=tri[i],s=tri[(i+1)%3];
            bool q=m.XYZ[k].Y<=y;
            if(q)pol[n++]=inicio+k;
            if(q!=(m.XYZ[s].Y<=y))pol[n++]=borde(k,s);
        }
        for(int i=2;i<n;++i)if(pol[0]!=pol[i-1]&&pol[0]!=pol[i]&&pol[i-1]!=pol[i])p.Cara(pol[0],pol[i-1],pol[i]);
    }
    if(cortar){
        for(int j:{-1,1})for(int k:{-1,1}){
            V q(11.*j,y,11.*k);
            a.E.Tubo({(q-V(j*2.2,0.,0.))*Esc,q*Esc,(q-V(0.,0.,k*2.2))*Esc},Esc*.044,0xE0C17B,6);
        }
    }
}
static void DibujarMarcas(S& s,FAstraAtlas& a,D& d,const FRegion& m,bool relieve,bool cortar){
    namespace ME=AstraCanalENaC::Detalle;
    const bool ATP=s.MapaBomba==3;
    const V hacia=V::RightVector;
    for(int j=0;j<m.NumSitios;++j){
        const bool actual=j==s.IonBomba;
        V q=m.P[j];
        const double profundidad=q.Y-s.PlanoBomba;
        const uint32 tono=ATP?j==0?Coral:Ambar:s.MapaBomba==2?Lila:Celeste;
        FString nombre=Marca(s.MapaBomba,j);
        if(!relieve){
            q.Y=s.PlanoBomba+.21;
            const bool cerca=FMath::Abs(profundidad)<.08;
            const double k=(actual?.62:.47)*Esc;
            if(cerca)ME::Marca(a.E.Piel[0],q*Esc,V(k,0.,0.),V(0.,0.,k),hacia,AstraColor(tono).ToFColor(false));
            else{
                const FColor gris=AstraColor(0xB0C6CA).ToFColor(false);
                for(int i=0;i<20;i+=2){
                    auto pt=[&](int n){
                        double phi=UE_DOUBLE_PI*n/10.;
                        return q*Esc+V(FMath::Cos(phi),0.,FMath::Sin(phi))*k;
                    };
                    ME::Segmento(a.E.Piel[0],pt(i),pt(i+1),hacia,.5*Esc,gris);
                }
                nombre+=TEXT("  ·  proyección");
            }
            if(actual)ME::Marca(a.E.Piel[0],(q+hacia*.043)*Esc,V(.18*Esc,0.,0.),V(0.,0.,.18*Esc),hacia,AstraColor(Blanco).ToFColor(false));
        }else{
            if(cortar&&profundidad>.08)continue;
            a.E.Bola(q*Esc,V((actual?.47:.34)*Esc),tono);
        }
        s.Marcar(d,nombre,q*Esc,actual?Blanco:tono);
    }
    if(ATP&&(!cortar||s.PlanoBomba>=-.05)){
        V x=m.P[0],z=m.P[1];
        if(!relieve)x.Y=z.Y=s.PlanoBomba+.13;
        for(int j=3;j<16;j+=2)
            a.E.Tubo({FMath::Lerp(x,z,double(j)/18.)*Esc,FMath::Lerp(x,z,double(j+1)/18.)*Esc},.044*Esc,0xEDD4A2,6);
        s.Marcar(d,TEXT("4,67 Å"),.5*(x+z)*Esc,Ambar);
    }
}
}

void FAstraViajeOxigeno::DibujarNube(FAstraAtlas& a,FAstraParalelo& d){
    using namespace AstraSondaATPasa;
    const auto& archivo=Depositos();
    if(!archivo.Lista||MapaBomba>3||MapaBomba<0){
        Titulo=TEXT("El mapa no superó el control de datos");
        Observacion=TEXT("Volvé al modelo con Esc y revisá el archivo del experimento.");
        return;
    }
    const auto& m=archivo.Mapas[MapaBomba];
    NivelBomba=FMath::Clamp(NivelBomba,0,2);
    IonBomba=FMath::Clamp(IonBomba,0,m.NumSitios-1);
    const bool volumen=CapaBomba>=3,cortar=CapaBomba==4;
    const double y=PlanoBomba,nivel=m.Nivel*Factores[NivelBomba];
    V punto=m.P[IonBomba];punto.Y=y;
    MuestraBomba=m.Senal(punto);
    if(CapaBomba==5){VerEntorno(*this,a,d);return;}
    if(CapaBomba==6){
        const int radio=FMath::Clamp(FMath::RoundToInt(EspesorBomba*48.),0,48);
        const auto* media=Promedios(m,radio);
        Plano(a,m,.0,nivel,false,media);
        Localizar(a,d,V::ZeroVector,27.5*Esc,27.5*Esc,-90.,0.);
        Fuente=FString(TEXT("EMD-"))+Em[MapaBomba]+TEXT("   /   Media calculada sobre el volumen");
        Dibujo(a,d,TEXT("Superposición en profundidad"),TEXT("PROYECCIÓN DIDÁCTICA"),1.02);
        MuestraBomba=media[(W*W)/2];
        Registro(TEXT("Espesor que se promedia"),Num(radio*.5,1),TEXT("Å"),
            TEXT("La media enseña cómo se pierde la profundidad. Partimos del mapa reconstruido y mantenemos la misma escala de brillo. Una micrografía real incluye además la acción de la óptica y ruido."));
        TipoPlano=TEXT("alv_proyeccion");Segmentos=2*radio+1;
        return;
    }
    if(volumen)Relieve(a,m.Superficies[NivelBomba],y,cortar);
    else Plano(a,m,y,nivel,CapaBomba>=1);
    if(CapaBomba>=2)DibujarMarcas(*this,a,d,m,volumen,cortar);
    const V extremo(10.52,y+.15,-10.32),inicio=extremo-V(5.,0.,0.);
    if(!volumen){
        a.E.Tubo({inicio*Esc,extremo*Esc},Esc*.056,0xF7E6BA,7);
        for(const auto& t:{inicio,extremo})a.E.Tubo({(t-V(0.,0.,.21))*Esc,(t+V(0.,0.,.21))*Esc},Esc*.045,0xF7E6BA,7);
        Marcar(d,TEXT("5 Å"),(inicio+extremo)*(.5*Esc),Ambar);
    }
    Localizar(a,d,volumen?V::ZeroVector:V(0.,y*Esc,0.),(volumen?33.:27.5)*Esc,(volumen?34.:27.5)*Esc,-90.,0.);
    Fuente=FString(TEXT("EMD-"))+Em[MapaBomba]+TEXT("   /   ")+Ids[MapaBomba]+TEXT("    ·    Guo y cols., 2022");
    Escala=volumen?TEXT("RECORTE 3D    /    22 Å"):TEXT("PLANO    /    24 Å");
    const bool cerca=FMath::Abs(y-m.P[IonBomba].Y)<.002;
    FString nota;
    if(CapaBomba==0)nota=TEXT("La zona clara tiene más señal reconstruida. Girá la rueda para ampliar. Cada mapa tiene su propia escala. La interpolación no aumenta la resolución.");
    else if(CapaBomba==1)nota=TEXT("El contorno dorado une puntos de igual señal. Probá subir y bajar el nivel. El modelo y los valores originales no se modifican.");
    else if(CapaBomba==2)nota=MapaBomba==3?
        TEXT("Entre el oxígeno lateral de Asp376 y el fósforo gamma del análogo hay 4,67 Å en el modelo. Esta distancia por sí sola no prueba una reacción."):
        TEXT("El anillo continuo sitúa un ion del modelo en el corte. El punteado proyecta una posición fuera del plano. El tamaño de los anillos es ilustrativo.");
    else if(cortar)nota=TEXT("Arrastrá el plano para retirar la parte situada delante del corte. Los bordes abiertos corresponden a la caja de observación. Girá el volumen para orientarte.");
    else nota=TEXT("Girá el volumen. El relieve representa un nivel de señal y la iluminación es artificial. Un ion modelado podría quedar fuera de la superficie o escondido detrás.");
    Dibujo(a,d,MapaBomba==3?TEXT("Asp376 y el análogo de ATP"):FString(TEXT("Sitios de transporte    /    "))+Siglas[MapaBomba],Escala,volumen?1.1:1.02);
    Registro(cerca?TEXT("En la coordenada del modelo"):TEXT("En el plano proyectado"),Num(MuestraBomba,5),TEXT("unidades del mapa"),nota);
    TipoPlano=TEXT("alv_criome");Segmentos=volumen?m.Superficies[NivelBomba].Indices.Num()/3:(W-1)*(W-1)*2;
}
bool FAstraViajeOxigeno::OrdenNube(FAstraAtlas& a,FAstraParalelo& d,const FString& cod,double frac){
    using namespace AstraSondaATPasa;
    const bool empezar=cod==TEXT("ver.ox.bomba.abrir");
    if(!empezar&&MapaBomba<0)return false;
    auto cerrar=[&](){
        MapaBomba=-1;Enfoque=FocoNube;FocoNube=-1;
        d.Giro=VistaAnterior.X;d.Eleva=VistaAnterior.Y;d.Zoom=VistaAnterior.Z;
    };
    if(d.Curso==7&&(cod.StartsWith(TEXT("ver.ox.bomba."))||cod==TEXT("ver.ox.prueba"))){
        d.Pausar(a,true);Manual=7;
    }
    if(cod==TEXT("ver.ox.bomba.salir")){cerrar();return true;}
    if(cod==TEXT("ver.ox.auto")||cod.StartsWith(TEXT("ver.ox.nivel."))){cerrar();return false;}
    auto& archivo=Depositos();
    if(!archivo.Lista)return true;
    auto plano=[&](int nuevo){
        MapaBomba=FMath::Clamp(nuevo,0,3);
        const auto& m=archivo.Mapas[MapaBomba];
        IonBomba=FMath::Clamp(IonBomba,0,m.NumSitios-1);
        VecinoBomba=0;PlanoBomba=m.P[IonBomba].Y;
    };
    if(empezar){
        d.Pausar(a,true);
        if(MapaBomba<0){VistaAnterior=V(d.Giro,d.Eleva,d.Zoom);FocoNube=Enfoque;}
        d.Giro=d.Eleva=.0;d.Zoom=1.;
        CapaBomba=2;IonBomba=NivelBomba=0;EspesorBomba=1.;Enfoque=-1;
        plano(TemaAlveolo==3&&FMath::Abs(ValorRegla-.5)<.001?3:ValorRegla<.25?0:ValorRegla>.75?2:1);
        return true;
    }
    if(cod.StartsWith(TEXT("ver.ox.bomba.estado."))){plano(FCString::Atoi(*cod.Right(1)));return true;}
    const auto& m=archivo.Mapas[MapaBomba];
    if(cod.StartsWith(TEXT("ver.ox.bomba."))&&d.Aviso==TEXT("Enlace del mapa copiado"))d.Aviso.Reset();
    if(cod.StartsWith(TEXT("ver.ox.bomba.atomo."))){
        IonBomba=FMath::Clamp(FCString::Atoi(*cod.Right(1)),0,m.NumSitios-1);
        VecinoBomba=0;PlanoBomba=m.P[IonBomba].Y;
        if(CapaBomba<2||CapaBomba==6)CapaBomba=2;
    }else if(cod.StartsWith(TEXT("ver.ox.bomba.vecino."))){
        VecinoBomba=FMath::Clamp(FCString::Atoi(*cod.Right(1)),0,MapaBomba==3?0:3);
        CapaBomba=5;
    }else if(cod.StartsWith(TEXT("ver.ox.bomba.capa."))){
        const int t=FMath::Clamp(FCString::Atoi(*cod.Right(1)),0,6);
        if((t==5)!=(CapaBomba==5)){d.Giro=d.Eleva=.0;d.Zoom=1.;}
        CapaBomba=t;
    }else if(cod==TEXT("ver.ox.prueba")){
        if(CapaBomba==6){EspesorBomba=FMath::Clamp(frac,.0,1.);return true;}
        PlanoBomba=FMath::Clamp(frac,.0,1.)*12.-6.;
        if(FMath::Abs(PlanoBomba-m.P[IonBomba].Y)<.087)PlanoBomba=m.P[IonBomba].Y;
        if(CapaBomba==3)CapaBomba=4;
    }else if(cod==TEXT("ver.ox.bomba.centro"))PlanoBomba=m.P[IonBomba].Y;
    else if(cod==TEXT("ver.ox.bomba.nivel")){
        NivelBomba=(NivelBomba+1)%3;
        if(!CapaBomba)CapaBomba=1;
    }else if(cod==TEXT("ver.ox.bomba.enlace")){
        FString ruta=FString(TEXT("https://www.ebi.ac.uk/emdb/EMD-"))+Em[MapaBomba];
        FPlatformApplicationMisc::ClipboardCopy(*ruta);
        d.Aviso=TEXT("Enlace del mapa copiado");
    }else return false;
    return true;
}

void FAstraViajeOxigeno::PanelNube(FAstraPintor& p,double x,double y,double w,double h)const{
    using namespace AstraSondaATPasa;
    p.Caja(x,y,w,h,Base,.97f);p.Caja(x,y,w,2.,Menta);
    if(!Depositos().Lista||MapaBomba<0||MapaBomba>3){
        p.Txt(x+16.,y+19.,TEXT("Faltan los datos del mapa. Volvé al modelo con Esc."),14.,Ambar,true,w-32.);
        return;
    }
    x+=14.;w-=28.;y+=10.;h-=16.;
    const auto& m=Depositos().Mapas[MapaBomba];
    const auto& centro=m.P[IonBomba];
    const double nivel=m.Nivel*Factores[NivelBomba];
    const double diferencia=PlanoBomba-centro.Y;
    const bool exacto=FMath::Abs(diferencia)<.002;
    const bool punto=CapaBomba>=2&&CapaBomba!=6;
    const auto pref=FString(TEXT("ver.ox.bomba."));
    p.Txt(x,y+6.,FString(TEXT("CRIO-ME     /     EMD-"))+Em[MapaBomba]+TEXT("     ·     ")+Ids[MapaBomba],13.,Menta,true,w-281.);
    const auto& curso=*p.A.Vista->Paralelos;
    if(p.A.Grabador.IsValid()&&!Revision){
        p.Txt(x+w-273.,y+5.,curso.Texto(TEXT("rotuloMapa")),12.55,Blanco,true,273.,2);
    }else{
        p.Boton(x+w-270.,y,127.,31.,curso.Aviso==TEXT("Enlace del mapa copiado")?TEXT("Copiado"):TEXT("Copiar enlace"),pref+TEXT("enlace"),false,11.6,Celeste);
        p.Boton(x+w-137.,y,137.,31.,curso.Curso==7?TEXT("Ver la bomba"):TEXT("Al modelo    Esc"),pref+TEXT("salir"),false,11.6);
    }
    const double estado=(w-15.)/4.;
    for(int j=0;j<4;++j)p.Boton(x+j*(estado+5.),y+40.,estado,35.,Siglas[j],pref+TEXT("estado.")+FString::FromInt(j),MapaBomba==j,11.65,Menta);
    const TCHAR* capas[]={TEXT("Señal"),TEXT("Contorno"),TEXT("Modelo"),TEXT("Relieve"),TEXT("Corte 3D"),TEXT("Vecinos"),TEXT("Promedio")};
    const double capa=(w-24.)/7.;
    for(int j=0;j<7;++j){
        int i=(j+6)%7;
        p.Boton(x+j*(capa+4.),y+81.,capa,33.,capas[i],pref+TEXT("capa.")+FString::FromInt(i),CapaBomba==i,11.2,Celeste);
    }
    if(CapaBomba==6){CajaDeProyeccion(*this,p,x,y+130.,w,h-130.);return;}
    p.Txt(x,y+132.,MapaBomba==3?TEXT("ÁTOMO"):TEXT("ION"),11.6,Texto2,true,66.);
    const double ancho=(w-76.-(m.NumSitios-1)*5.)/m.NumSitios;
    for(int j=0;j<m.NumSitios;++j)
        p.Boton(x+76.+j*(ancho+5.),y+122.,ancho,34.,Marca(MapaBomba,j),pref+TEXT("atomo.")+FString::FromInt(j),j==IonBomba&&punto,12.,Blanco);
    if(CapaBomba==5){ListaDeContactos(*this,p,x,y+170.,w,h-170.);return;}
    p.Caja(x,y+169.,w,69.,Hoja1);
    p.Txt(x+12.,y+176.,exacto?TEXT("SEÑAL EN EL SITIO"):TEXT("SEÑAL EN EL PLANO"),10.8,Texto2,true,w*.32-12.);
    p.Txt(x+12.,y+196.,Num(MuestraBomba,5),20.6,Blanco,true,w*.32-12.);
    const double nx=x+w*.33;
    p.Txt(nx,y+176.,TEXT("DESDE EL SITIO"),10.8,Texto2,true,w*.305-12.);
    p.Txt(nx,y+198.,Num(diferencia,2)+TEXT(" Å"),19.,exacto?Menta:Celeste,true,w*.31-8.);
    p.Boton(x+w*.628,y+179.,w*.372-10.,47.,FString(!NivelBomba?TEXT("Nivel "):NivelBomba==1?TEXT("−25 %    "):TEXT("+25 %    "))+Num(nivel,5),pref+TEXT("nivel"),false,12.4,Ambar);
    const double iz=x+4.,der=x+w-4.,alto=y+271.,base=y+h-87.;
    double top=nivel,low=0.;
    TArray<double> linea;linea.Reserve(97);
    for(int j=0;j<=96;++j){
        const double u=-6.+j/8.;
        const double dato=m.Senal(V(centro.X,u,centro.Z));
        linea.Add(dato);top=FMath::Max(top,dato);low=FMath::Min(low,dato);
    }
    top=FMath::Max(top,MuestraBomba);low=FMath::Min(low,MuestraBomba);
    const double espacio=(top-low)*.113;
    auto px=[&](double valor){return FMath::Lerp(iz,der,(valor+6.)/12.);};
    auto py=[&](double valor){return FMath::Lerp(base,alto,(valor-low+espacio)/(top-low+2.*espacio));};
    p.Txt(x,y+246.,TEXT("Perfil de señal    /    de −6 a +6 Å"),12.2,Texto2,true,w*.56);
    p.Txt(x+w*.56,y+246.,FString(MuestraBomba>=nivel?TEXT("Por encima"):TEXT("Por debajo"))+(NivelBomba?TEXT(" del nivel elegido"):TEXT(" del nivel publicado")),11.8,Ambar,true,w*.44,2);
    p.Caja(iz,alto,der-iz,base-alto,Hoja1);
    for(int j=1;j<=5;++j)p.Caja(px(-6.+j*2.),alto,1.,base-alto,Trazo);
    p.Caja(iz,py(nivel),der-iz,1.6,Ambar);
    p.Caja(px(centro.Y),alto,1.7,base-alto,Celeste);
    for(int j=0;j<96;++j)p.Linea2(px(-6.+j/8.),py(linea[j]),px(-6.+(j+1)/8.),py(linea[j+1]),Menta,2.1);
    const double xx=px(PlanoBomba);
    p.Caja(xx-.5,alto,1.6,base-alto,Blanco,.95f);
    Punto(p,xx,py(MuestraBomba),5.6,Blanco);Punto(p,xx,py(MuestraBomba),2.4,Base);
    p.Txt(x,base+7.,TEXT("Blanco    plano móvil"),11.2,Blanco,true,w*.34);
    p.Txt(x+w*.34,base+7.,TEXT("Azul    posición del modelo"),11.2,Celeste,true,w*.36);
    p.Txt(x+w*.7,base+7.,TEXT("Oro    nivel de corte"),11.2,Ambar,true,w*.30,2);
    p.Caja(iz,base+41.,der-iz,2.7,Trazo);p.Caja(iz,base+41.,xx-iz,2.7,Menta);
    Punto(p,xx,base+42.,6.3,Menta);
    p.Hit(iz,alto,der-iz,base-alto+55.,TEXT("ver.ox.prueba"));
    p.Txt(x,base+60.,TEXT("Deslizá el plano o elegí un sitio para centrarlo"),11.6,Texto2,false,w-186.);
    p.Boton(x+w-173.,base+55.,173.,31.,TEXT("Centrar en el sitio"),pref+TEXT("centro"),false,11.6,Menta);
}

void FAstraViajeOxigeno::GuiarNube(FAstraParalelo& d){
    using namespace AstraSondaATPasa;
    const int k=d.Valor(TEXT("mostrarMapa"));
    if(k<0||k>3){MapaBomba=-1;return;}
    auto& datos=Depositos();
    if(!datos.Lista)return;
    const FRegion& m=datos.Mapas[k];
    MapaBomba=k;
    CapaBomba=FMath::Clamp(d.Valor(TEXT("capaMapa")),0,6);
    IonBomba=FMath::Clamp(d.Valor(TEXT("posMapa")),0,m.NumSitios-1);
    NivelBomba=FMath::Clamp(d.Valor(TEXT("nivelMapa")),0,2);
    VecinoBomba=FMath::Clamp(d.Valor(TEXT("vecinoMapa")),0,k==3?0:3);
    const int movimiento=d.Valor(TEXT("barridoMapa"));
    const double s=FMath::SmoothStep(.065,.913,U);
    const double progresion=.5-.5*FMath::Cos(UE_DOUBLE_PI*s);
    const int orbita=d.Valor(TEXT("orbitaMapa"));
    VistaAnterior=V(0.,0.,1.);FocoNube=-1;
    if(CapaBomba==6)EspesorBomba=movimiento==1?progresion:1.;
    else if(movimiento==1)PlanoBomba=-6.+12.*progresion;
    else if(movimiento==3)PlanoBomba=6.-12.*progresion;
    else PlanoBomba=m.P[IonBomba].Y;
    d.Giro=orbita*(progresion-.38);
}
