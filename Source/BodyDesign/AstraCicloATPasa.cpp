#include "AstraViajeOxigeno.h"
#include "AstraOxigenoFormas.h"
#include "AstraPanelParalelo.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"

// Comparación didáctica de tres preparaciones independientes de la ATPasa humana.
// El espacio numérico conserva Å hasta proyectar la escena. El origen está en
// el sitio transmembrana de 7E21. No se simulan fuerzas ni afinidades de unión.
namespace AstraCicloDeSodio {
using namespace AstraCapaCelular;
using namespace AstraLienzoParalelo;
struct FAt {
    V P;
    int Grupo,Pos,Elemento,Marca;
};
struct FToma {
    TArray<V> Eje;
    TArray<FAt> Atom;
};
struct FSerie {
    TArray<uint16> Pos;
    TArray<uint8> Cad,Tramo;
    FToma Forma[3];
    bool Lista=false;
    int Asp=-1,Phe=-1;
    FSerie(){
        TArray<uint8> f;
        if(!FFileHelper::LoadFileToArray(f,*AstraDatos::Ruta(TEXT("origenes/ciclo_sodio.bin")))||f.Num()!=57820)return;
        FMemoryReader r(f,true);char cab[8];r.Serialize(cab,8);
        int32 n=0,m=0;r<<n<<m;
        if(FMemory::Memcmp(cab,"ASTCIC01",8)||n!=1302||m!=3)return;
        Pos.SetNumUninitialized(n);Cad.SetNumUninitialized(n);Tramo.SetNumUninitialized(n);
        r.Serialize(Pos.GetData(),n*2);r.Serialize(Cad.GetData(),n);r.Serialize(Tramo.GetData(),n);
        for(int i=0;i<n;i++){
            if(Cad[i]>2||Tramo[i]>10||Pos[i]>1100)return;
            if(!Cad[i]&&Pos[i]==376)Asp=i;
            if(!Cad[i]&&Pos[i]==482)Phe=i;
        }
        if(Asp<0||Phe<0)return;
        auto punto=[&r](){float a[3]={};r.Serialize(a,12);return V(-a[0],a[1],a[2]);};
        constexpr int Ns[]={58,89,57};
        constexpr double Ds[]={21.058,18.891,33.440};
        for(int u=0;u<3;u++){
            auto& s=Forma[u];s.Eje.Reserve(n);
            for(int j=0;j<n;j++){
                V q=punto();if(q.ContainsNaN()||q.SizeSquared()>22500.)return;
                s.Eje.Add(q);
            }
            if(FMath::Abs(V::Dist(s.Eje[Asp],s.Eje[Phe])-Ds[u])>.002)return;
            r<<m;if(m!=Ns[u])return;
            int sitios=0;
            for(int j=0;j<m;j++){
                V q=punto();float t[4]={};r.Serialize(t,16);
                if(q.ContainsNaN()||q.SizeSquared()>22500.||!(t[0]>=1&&t[0]<=5&&t[1]>=0&&t[1]<1500&&t[2]>=0&&t[2]<8&&t[3]>=0&&t[3]<4))return;
                if(t[0]<=2.1){if(int(t[0])!=(u==2?2:1)||q.Size()>13.)return; ++sitios;}
                s.Atom.Add({q,int(t[0]),int(t[1]),int(t[2]),int(t[3])});
            }
            if(sitios!=(u==2?2:3))return;
        }
        Lista=!r.IsError()&&r.AtEnd();
    }
};
static const FSerie& Depositos(){static const FSerie datos;return datos;}
static uint32 Tinte(const FSerie& s,int j){
    if(s.Cad[j])return s.Cad[j]==1?0xB383CEu:0xD3656Au;
    if(s.Tramo[j])return s.Tramo[j]>=7?0x6F9DD4u:0x48B4AFu;
    const int r=s.Pos[j];
    if(r>=405&&r<=608)return 0xE59A5Cu;
    if((r>=348&&r<405)||(r>608&&r<=763))return 0xD96659u;
    return 0x65ACA8u;
}
// El trazo interpolado para la cinta pasa por los centros Cα. La continuidad
// se corta si falta un residuo o si la distancia viola el límite geométrico.
static void Cintas(E& e,const FSerie& s,const TArray<V>& pts,V origen,double esc,double ancho,int plano,int fantasma=-1){
    TArray<V> hilo;hilo.Reserve(240);
    uint32 previo=0;int anterior=-2;double radio=ancho;
    auto cerrar=[&](){if(hilo.Num()>1)e.Tubo(hilo,esc*radio,previo,fantasma<0?8:5);hilo.Reset();};
    auto unido=[&](int j){
        return j>0&&j<pts.Num()&&s.Cad[j]==s.Cad[j-1]&&s.Pos[j]==s.Pos[j-1]+1&&V::DistSquared(pts[j],pts[j-1])<23.04;
    };
    for(int j=0;j<pts.Num();++j){
        const auto rel=pts[j]-origen;
        double r=FMath::Sqrt(rel.X*rel.X+rel.Z*rel.Z);
        bool fuera=plano==1?(FMath::Abs(rel.Z)>32.||(rel.Y>4.&&r<13.5)):
            plano==2?(rel.Size()>21.||(rel.Y>-1.6&&r<12.9)):
            plano==3?(rel.Size()>39.||(rel.Y>.3&&r<23.)):false;
        if(fuera){cerrar();anterior=-2;continue;}
        uint32 color=fantasma==0?0xD89B72u:fantasma==2?0xAC82D9u:Tinte(s,j);
        if(plano==4&&s.Tramo[j]>=7)color=0x60E7BD;
        double grosor=ancho*(s.Tramo[j]?1.18:1.);
        bool continuidad=anterior==j-1&&unido(j);
        if(!continuidad||color!=previo){
            cerrar();previo=color;radio=grosor;
            if(continuidad)hilo.Add(pts[j-1]*esc);
        }
        if(continuidad&&fantasma<0){
            V p0=unido(j-1)?pts[j-2]:pts[j-1],p1=pts[j-1],p2=pts[j],p3=unido(j+1)?pts[j+1]:pts[j];
            hilo.Add(((p1+p2)*.5625-(p0+p3)*.0625)*esc);
        }
        hilo.Add(pts[j]*esc);anterior=j;
    }
    cerrar();
}
static void Bicapa(E& e,double esc){
    for(double sg:{-1.,1.}){
        auto posicion=[&](double u,double w){
            const double x=(u-.5)*148.,y=-31.+w*55.;
            return V(x,y,sg*16.5-2.+.67*C(x*.16+.08*y)+.31*S(.13*y))*esc;
        };
        e.Capa=1;
        Parche(e,44,19,posicion,[](double u,double w){return Color(0xA77849,0xD8AC74,.5+.32*S(22.*u+4.*w));},sg<0.);
        e.Capa=0;
        for(int j=-12;j<=12;j++){
            if(FMath::Abs(j)<5)continue;
            const V p=posicion(.5+j*.04,.97);
            e.Bola(p,V(2.42,2.53,2.1)*esc,0xD9A568,FRotator::ZeroRotator,9);
            for(double h:{-1.,1.}){
                V q=p+V(h*1.,0.,-sg*2.)*esc;
                e.Tubo({q,q+V(.23*h,.12,-sg*7.)*esc,q+V(.71*h,-.3,-sg*12.4)*esc},.45*esc,0xA76F4E,6);
            }
        }
    }
}
static void Uniones(E& e,const FToma& s,double esc,bool bolsillo,bool detalle,bool verIones){
    const uint32 paleta[]={0x6DC0CA,0x72A3FE,0xF26954,0xFFD359,0xFF993F,0x9DDB8C,0x5CDCF2,0xCF90FA};
    auto ver=[&](const FAt& q){
        if(q.Grupo<=2)return verIones;
        if(q.Grupo==3)return true;
        if(q.Grupo==4)return bolsillo;
        return bolsillo&&(q.Pos==376||q.Pos==482||(detalle&&(q.Pos==508||q.Pos==450||q.Pos==698)));
    };
    for(int j=0;j<s.Atom.Num();j++){
        const auto& q=s.Atom[j];if(!ver(q))continue;
        const double radio=q.Grupo<3?1.67:q.Grupo==4?.97:q.Grupo==3?.53:.41;
        const uint32 tono=q.Grupo==3&&q.Elemento==0?0xF4D284u:paleta[q.Elemento];
        e.Bola(q.P*esc,V(radio*esc),tono,FRotator::ZeroRotator,q.Grupo<=2?23:11);
        if(q.Grupo<=2||q.Grupo==4)continue;
        for(int h=0;h<j;h++){
            const auto& u=s.Atom[h];if(u.Pos!=q.Pos||!ver(u))continue;
            const double dis=(q.P-u.P).Size();
            if(dis<.73||dis>(u.Elemento==3||q.Elemento==3?2.14:1.89))continue;
            e.Tubo({u.P*esc,q.P*esc},(q.Grupo==3?.19:.144)*esc,0xD8CFBF,8);
        }
    }
}
}

void FAstraViajeOxigeno::VerATPasa(FAstraAtlas& a,FAstraParalelo& d){
    using namespace AstraCicloDeSodio;
    auto& e=a.E;
    const auto& s=Depositos();
    if(!s.Lista){Titulo=TEXT("Falta la referencia de la ATPasa");return;}
    const int m=TemaAlveolo;
    const double c=AnimarEntre(.027,.876,U);
    // Dos pausas en los extremos y una en el centro. No hay un PDB en los intervalos.
    const double anim=.5*AnimarEntre(.115,.394,c)+.5*AnimarEntre(.561,.876,c);
    double k=Ajuste>=0.?Ajuste:DatoAlveolo>=0.?DatoAlveolo:Manual>=0?.5:anim;
    if(k<.043)k=.0;
    if(FMath::Abs(k-.5)<.052)k=.5;
    if(k>.957)k=1.;
    const int es=k==.0?0:k==.5?1:k==1.?2:-1;
    const int i=k<=.5?0:1;
    const double frac=2.*k-i;
    const double esc=.146;
    TArray<V> pts;pts.Reserve(s.Pos.Num());
    for(int j=0;j<s.Pos.Num();++j)pts.Add(FMath::Lerp(s.Forma[i].Eje[j],s.Forma[i+1].Eje[j],frac));
    const V as=pts[s.Asp],fe=pts[s.Phe],foco=(as+fe)*.5;
    const double dist=V::Dist(as,fe);
    int plano=m==1||m==4?1:m==3?2:m==6?3:m==5?4:0;
    if(Comparar)plano=plano?0:3;
    if(plano==2&&es!=1)plano=3;
    if(!plano||plano==4)Bicapa(e,esc);
    V centro(1.,0.,15.);
    double campo=185.,az=-87.+9.*S(Reloj*.17),el=6.1*C(Reloj*.107);
    if(plano==1){centro=V::ZeroVector;campo=57.-8.*c;az=-83.+13.*C(U*2.2);el=6.-26.*c;}
    if(plano==2){centro=foco;campo=34.-7.*c;az=-85.+22.*S(c*2.-.67);el=4.;}
    if(plano==3){centro=foco;campo=62.;az=-79.+8.*S(U*2.6);el=6.;}
    if(!plano&&m==2){centro=FMath::Lerp(centro,foco,.73*c);campo*=1.-.46*c;}
    if(plano==4){
        e.Capa=1;
        Cintas(e,s,s.Forma[0].Eje,centro,esc,.67,4,0);
        Cintas(e,s,s.Forma[2].Eje,centro,esc,.67,4,2);
        e.Capa=0;
    }
    Cintas(e,s,pts,centro,esc,plano==1?.89:plano==2?.49:plano==3?.82:1.48,plano);
    if(es>=0)Uniones(e,s.Forma[es],esc,plano==2||plano==3,plano==2,plano!=2&&plano!=3);
    const TCHAR* ids[]={TEXT("7E1Z"),TEXT("7E21"),TEXT("7E20")};
    const TCHAR* forma[]={TEXT("E1   ·   3 Na⁺"),TEXT("E1   ·   3 Na⁺ y ATPγS"),TEXT("E2   ·   2 K⁺ ocluidos")};
    const TCHAR* res[]={TEXT("3,2 Å"),TEXT("2,9 Å"),TEXT("2,7 Å")};
    FString rotulo=TEXT("Bomba de sodio y potasio");
    if(plano==2){
        rotulo=TEXT("Bolsillo del nucleótido");
        Marcar(d,TEXT("Asp376"),as*esc,Coral);
        Marcar(d,TEXT("Phe482"),fe*esc,Ambar);
        for(const auto& q:s.Forma[1].Atom){
            if(q.Marca==2)Marcar(d,TEXT("Fosfato γ"),q.P*esc,Ambar);
            if(q.Grupo==3&&q.Elemento==3)Marcar(d,TEXT("Azufre"),q.P*esc,Menta);
        }
    }else if(plano==3){
        rotulo=TEXT("Distancia dentro de la cabeza");
        Marcar(d,TEXT("Asp376 · Cα"),as*esc,Coral);Marcar(d,TEXT("Phe482 · Cα"),fe*esc,Ambar);
        e.Bola(as*esc,V(.212),0xFF7867);e.Bola(fe*esc,V(.212),0xFFCA64);
        if(es>=0){
            for(int j=2;j<21;j+=2)e.Tubo({FMath::Lerp(as,fe,j/22.)*esc,FMath::Lerp(as,fe,(j+1.)/22.)*esc},.034,0xFFF0B1,7);
            Marcar(d,Num(dist,1)+TEXT(" Å"),foco*esc,0xFFECC1);
        }
    }else if(plano==1){
        rotulo=TEXT("Sitios dentro de la membrana");
        if(es>=0){
            int num=0;for(const auto& pt:s.Forma[es].Atom)if(pt.Grupo<=2){
                Marcar(d,FString(es==2?TEXT("K⁺  "):TEXT("Na⁺  "))+FString::FromInt(++num),pt.P*esc,es==2?Lila:Celeste);
            }
        }
    }else{
        Marcar(d,TEXT("Dominio de unión"),fe*esc,Ambar);
        Marcar(d,TEXT("Asp376"),as*esc,Coral);
        if(plano==4){
            int j=0;for(uint8 h:s.Tramo){if(h==9){Marcar(d,TEXT("Hélices de ajuste"),pts[j]*esc,Menta);break;}++j;}
        }else{
            if(es>=0)Marcar(d,es==2?TEXT("Potasio"):TEXT("Sodio"),V(0,0,0),es==2?Lila:Celeste);
            Marcar(d,TEXT("Bicapa"),V(43,18,-17)*esc,Menta);
        }
    }
    Localizar(a,d,centro*esc,(campo+7.)*esc,campo*esc,az,el);
    Fuente=es>=0?FString(TEXT("Crio-ME   /   PDB "))+ids[es]+TEXT("    ·    ")+res[es]+TEXT("    /    α1 β1 FXYD2"):FString(TEXT("Interpolación geométrica    ·    sin posiciones iónicas"));
    Dibujo(a,d,rotulo,es>=0?FString(forma[es]):FString(TEXT("INTERPOLACIÓN")),1.1);
    TipoPlano=TEXT("alv_ciclo");TieneRegla=true;ValorRegla=k;Segmentos=s.Pos.Num();
    if(es<0){
        Registro(TEXT("Comparación de las formas"),TEXT("Intermedio"),TEXT("sin medición"),
            TEXT("La cinta une puntos equivalentes. No conocemos la trayectoria de cada átomo ni el tiempo que tardó en cambiar de posición."));
    }else if(m==6||plano==3||m==7||Ajuste>=0.){
        Registro(FString(TEXT("Separación Asp376 y Phe482   /   "))+ids[es],Num(dist,1),TEXT("Å entre carbonos alfa"),
            TEXT("La distancia se calcula con las coordenadas publicadas. Compará los tres estados. La regla no representa un enlace químico."));
    }else if(plano==4){
        Registro(TEXT("Alineación sin deformación"),TEXT("90"),TEXT("carbonos alfa"),
            TEXT("Usamos el criterio M7 a M10 del estudio en α3. Aquí alineamos 90 Cα de α1 según P05023. Hay 1.302 Cα comunes en el conjunto."));
    }else if(plano==2){
        Registro(TEXT("Asp376 y el análogo de ATP"),TEXT("4,7"),TEXT("Å   ·   O próximo a Pγ"),
            TEXT("Entre los dos oxígenos laterales de Asp376 elegimos el más próximo al fósforo terminal del análogo. Es una distancia del modelo."));
    }else if(plano==1&&es!=2){
        Registro(FString(TEXT("Sitios de transporte    /    "))+ids[es],TEXT("3 Na⁺"),TEXT("asignados"),
            TEXT("Las tres posiciones son propuestas del modelo. En ambos estados E1 la señal del Na⁺ en el sitio II es menos clara."));
    }else if(plano==1&&es==2){
        Registro(TEXT("E2 ocluida    /    7E20"),TEXT("2 K⁺"),TEXT("en transporte"),
            TEXT("El depósito incluye además un K⁺ citosólico, fuera de estos dos sitios. Excluimos ese ion del balance del ciclo."));
    }else Registro(FString(TEXT("Estructura publicada    /    PDB "))+ids[es],es==2?TEXT("2 K⁺"):TEXT("3 Na⁺"),es==1?TEXT("con ATPγS"):es==0?TEXT("acceso citoplasmático"):TEXT("ocluidos"),m==0?TEXT("Bomba humana recombinante con subunidades α1, β1 y FXYD2. Ilustra el mecanismo. Esta preparación no procede del alvéolo representado."):d.Texto(TEXT("idea")));
}