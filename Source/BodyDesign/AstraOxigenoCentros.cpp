#include "AstraViajeOxigeno.h"
#include "AstraOxigenoFormas.h"
#include "AstraPanelParalelo.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"

int FAstraViajeOxigeno::Proteina(int o){
    switch(o){
    case 17:case 18:case 19:case 20:case 21:case 22:case 23:case 24:
    case 71:case 72:case 103:case 138:return 0;
    case 87:case 88:case 90:case 91:return 1;
    case 89:return 2;
    case 101:case 102:case 106:return 3;
    case 108:case 109:case 110:case 111:case 112:return 4;
    case 115:case 116:case 117:case 118:return 5;
    case 152:case 153:case 157:case 158:return 6;
    case 164:case 165:case 166:case 167:return 7;
    case 170:case 173:case 175:return 8;
    default:return -1;
    }
}
namespace AstraCentrosAtomicos {
using namespace AstraCapaCelular;
using namespace AstraLienzoParalelo;
struct FCartela {
    const TCHAR *Titulo,*Tecnica,*Deposito,*Origen,*A,*B,*Unidad,*Texto;
};
static const FCartela Catalogo[]={
    {TEXT("Bomba de sodio y potasio"),TEXT("CRIO-ME   /   2,9 Å"),TEXT("7E21"),TEXT("Humana"),TEXT("Sodio"),TEXT("ATPγS"),TEXT("iones Na⁺"),
     TEXT("Tres sodios en la zona de membrana. El análogo de ATP se une al otro extremo de la proteína.")},
    {TEXT("Transporte de yoduro"),TEXT("CRIO-ME   /   3,1 Å"),TEXT("7UV0"),TEXT("Rata"),TEXT("Yoduro"),TEXT("Sodio"),TEXT("Na⁺ por I⁻"),
     TEXT("En el simportador de la rata se identificaron un yoduro y dos sodios. El gradiente de sodio favorece la entrada de yoduro.")},
    {TEXT("Receptor de tirotropina"),TEXT("RAYOS X   /   2,55 Å"),TEXT("3G04"),TEXT("Complejo humano"),TEXT("Receptor"),TEXT("Fragmento M22"),TEXT("autoanticuerpo"),
     TEXT("El fragmento M22 se acopla a la superficie externa del receptor. En el cristal solo se observa su dominio de unión.")},
    {TEXT("Transportador intestinal"),TEXT("CRIO-ME   /   3,26 Å"),TEXT("7YNI"),TEXT("Humano"),TEXT("4D4FDG"),TEXT("MAP17"),TEXT("sustrato análogo"),
     TEXT("El análogo del azúcar está encerrado dentro del transportador SGLT1. Esta estructura capta un momento del ciclo.")},
    {TEXT("Canal sensible al ATP"),TEXT("CRIO-ME   /   3,63 Å"),TEXT("6BAA"),TEXT("Rata y hámster"),TEXT("Glibenclamida"),TEXT("ATP"),TEXT("canal KATP"),
     TEXT("El ATP se une en la parte citosólica. La glibenclamida ocupa un sitio diferente en la subunidad reguladora SUR1.")},
    {TEXT("Hemo oxigenasa 1"),TEXT("RAYOS X   /   1,5 Å"),TEXT("1N45"),TEXT("Humana"),TEXT("Hierro del hemo"),TEXT("His25"),TEXT("Å entre Fe y N"),
     TEXT("El anillo encaja en un bolsillo. El hierro queda coordinado al nitrógeno de la histidina 25 antes de la apertura del anillo.")},
    {TEXT("CYP11A1 y colesterol"),TEXT("RAYOS X   /   2,1 Å"),TEXT("3N9Y"),TEXT("Complejo humano"),TEXT("Hierro del hemo"),TEXT("Colesterol"),TEXT("oxidaciones"),
     TEXT("La cadena lateral del colesterol se orienta hacia el hemo. El cristal muestra la posición inicial del sustrato.")},
    {TEXT("Triple hélice del colágeno"),TEXT("RAYOS X   /   1,25 Å"),TEXT("1V7H"),TEXT("Péptido modelo"),TEXT("Hidroxiprolina"),TEXT("Glicina"),TEXT("cadenas"),
     TEXT("El péptido ya contiene hidroxiprolina. La glicina, más pequeña, permite que las cadenas se acerquen al eje.")},
    {TEXT("Mioglobina oxigenada"),TEXT("RAYOS X   /   1,0 Å"),TEXT("1A6M"),TEXT("Cachalote"),TEXT("Hierro"),TEXT("Oxígeno"),TEXT("Å entre Fe y O"),
     TEXT("Distancia en el depósito entre el hierro y el átomo de oxígeno más cercano. El hemo admite una molécula de O₂.")}
};
struct FPunto{FVector P,N;int Parte=0;double Luz=1.;};
struct FAtomo{FVector P;int Elemento=0,Grupo=0,R=0;};
struct FForma {
    int Partes=0;
    TArray<FPunto> V;
    TArray<int> I;
};
struct FCentro {
    FVector Medio,Segundo;
    double Diametro=1.;
    FForma M[2];TArray<FAtomo> At;TArray<FIntPoint> Pares;
    bool Leer(FMemoryReader& r){
        if(r.TotalSize()-r.Tell()<52)return false;
        int ns[6];r.Serialize(ns,24);
        for(int c:ns)if(c<0||c>100000)return false;
        if(ns[0]<20||ns[2]<40||ns[4]>1450||ns[5]>1550||
            r.TotalSize()-r.Tell()<28LL+(ns[0]+ns[2])*32LL+(ns[1]+ns[3])*12LL+ns[4]*24LL+ns[5]*8LL)return false;
        auto pt=[&r]()->FVector{float a[3];r.Serialize(a,12);return FVector(a[0],a[1],a[2]);};
        Medio=pt();Segundo=pt();float w=0.;r<<w;Diametro=w;
        auto bien=[](FVector q){return !q.ContainsNaN()&&q.GetAbsMax()<420.;};
        if(!bien(Medio)||!bien(Segundo)||!(w>10.&&w<256.))return false;
        for(int h=0;h<2;h++){
            int n=ns[2*h];auto& m=M[h];m.V.Reserve(n);
            for(int i=0;i<n;++i){
                const FVector p=pt(),normal=pt();
                float k=0.f,cl=1.f;r<<k<<cl;
                if(!bien(p)||!bien(normal)||!(k>=0.&&k<5.&&cl>0.&&cl<1.01))return false;
                m.V.Add({p,normal,int(k),cl});
            }
            m.I.SetNumUninitialized(3*ns[2*h+1]);r.Serialize(m.I.GetData(),4LL*m.I.Num());
            for(int i:m.I)if(i<0||i>=n)return false;
        }
        At.Reserve(ns[4]);
        for(int i=0;i<ns[4];i++){
            const auto p=pt();float m[3];r.Serialize(m,12);
            if(!bien(p)||!(m[0]>=0&&m[0]<11.&&m[1]>=0.&&m[1]<6.&&m[2]>0.&&m[2]<100000.))return false;
            At.Add({p,int(m[0]),int(m[1]),int(m[2])});
        }
        for(int i=0;i<ns[5];++i){
            int l=0,j=0;r<<l<<j;
            if(!At.IsValidIndex(l)||!At.IsValidIndex(j))return false;
            Pares.Add(FIntPoint(l,j));
        }
        return !r.IsError();
    }
};
struct FMuseo{
    FCentro Q[9];bool Ok=false;
    FMuseo(){
        TArray<uint8> f;
        if(!FFileHelper::LoadFileToArray(f,*AstraDatos::Ruta(TEXT("origenes/maquinas_3d.bin")))||f.Num()<1000)return;
        FMemoryReader r(f,true);char h[8];r.Serialize(h,8);
        if(FMemory::Memcmp(h,"MAQAT001",8))return;
        for(auto& c:Q)if(!c.Leer(r))return;
        Ok=r.AtEnd();
    }
};
}



void FAstraViajeOxigeno::Destacar(FAstraAtlas& a,FAstraParalelo& d,int o){
    using namespace AstraCentrosAtomicos;
    auto& e=a.E;
    static const FMuseo museo;
    const int p=Proteina(o);
    if(p<0||p>=9||!museo.Ok){Titulo=TEXT("Faltan las coordenadas moleculares");return;}
    const auto& s=museo.Q[p];const auto& ficha=Catalogo[p];
    const bool atp=p==4&&o!=112;
    const double u=Ajuste>=.0?Ajuste:AnimarEntre(.0,.928,FMath::Clamp((Local-3.42)/FMath::Max(2.,Local/FMath::Max(.002,U)-3.42),.0,1.));
    const bool malla=ModoDeMapa()>=0&&p!=7;
    const bool solo=ConSenal(p)&&(ModoDeMapa()==2||ModoDeMapa()==3);
    const double f=malla?.953:Corte>=0.?Corte:ProgresoGuiado>=0.?ProgresoGuiado:Manual==4&&Ajuste<0.?.54:AnimarEntre(.03,.83,u);
    const bool cinta=Comparar||p==7||(f>.41&&f<.75);
    const double coef=.391;
    auto pos=[](const FVector& q){return q*.391;};
    const FVector objetivo=atp?s.Segundo:p==6?s.Segundo*.45:FVector::ZeroVector;
    const double alto=(s.Diametro*1.33)*FMath::Pow((p==7?13.4:p==0?21.:p==2?34.:p==4?25.:p==6?23.:p==5?18.:p==8?12.:14.5)/(s.Diametro*1.33),f);
    const double fa=FMath::Clamp(alto/(s.Diametro*1.33),.025,1.);
    const FVector centro=pos(FMath::Lerp(objetivo,s.Medio,fa*(1.-f)));
    const double az=-94.+(1.-f)*21.+8.*S(.297*(ModoGuiado>=0?5.:T));
    const double el=(p==4?7.:14.)+4.*C(.32*(ModoGuiado>=0?5.:T));
    const FVector vista=-FRotator(-el,az,0.).Vector();
    const double abertura=AnimarEntre(.10,.82,f);
    const double corte=Mezcla(.83*s.Diametro,1.02,abertura);
    const uint32 tonos[]={0x4C96A6,0xB46652,0x8066AA,0x77AC95,0x996459};
    const uint32 cintaCol[]={0x6DCCCA,0xDE8A64,0xA789E1,0x8BCE95,0xD9A16F};
    auto piel=[&](int m){
        const auto& g=s.M[m];
        auto& out=e.Piel[0];
        const int i0=out.V.Num();
        out.V.Reserve(i0+g.V.Num());out.N.Reserve(i0+g.V.Num());out.C.Reserve(i0+g.V.Num());
        out.I.Reserve(out.I.Num()+g.I.Num());
        for(const auto& q:g.V){
            const double r=(q.P-objetivo).Size();
            auto col=AstraColor((m?cintaCol:tonos)[q.Parte]);
            col*=float(q.Luz*(m?.71:.91)*(.98+.13*C(q.P.X*.44+q.P.Z*.57))*(1.-.39*AnimarEntre(.29,.76,f)*AnimarEntre(5.,25.,r)));
            out.Vertice(pos(q.P),q.N,col.ToFColor(false));
        }
        for(int k=0;k<g.I.Num();k+=3){
            int x=g.I[k],y=g.I[k+1],z=g.I[k+2];
            V punto=(g.V[x].P+g.V[y].P+g.V[z].P)/3.-objetivo;
            const double a0=punto|vista;
            const double r=(punto-vista*a0).Size();
            if(!m&&a0>corte-4.4&&r<(5.+abertura*(p==2?15.:8.5)))continue;
            if(m&&p!=7&&a0>corte+.9&&r<9.6)continue;
            if(m&&p!=7&&abertura>.79&&punto.Size()<(p==2?10.7:5.1))continue;
            out.I.Add(i0+x);out.I.Add(i0+y);out.I.Add(i0+z);
        }
    };
    if(!malla&&(!cinta||(p==4&&f<.32)))piel(0);
    if(!malla&&cinta&&p!=7)piel(1);
    const uint32 elementos[]={0xBDC0C5,0x528DEC,0xF35747,0xE9BD36,0xF39546,0xF67A41,0xC187E4,0x8AB7EB,0x75DC84,0x73E393,0x62E5BF};
    auto color=[&](const FAtomo& v){
        if(p==8&&v.Grupo==2)return 0x6EF2F6u;
        if(v.Elemento!=0)return elementos[v.Elemento];
        if(p==7)return (v.Grupo==1?0xD19257u:v.Grupo==2?0x5CA7B8u:0xC27997u);
        if(p==2)return v.Grupo==1?0xDFAC64u:0x5FC6DAu;
        if(!v.Grupo)return 0x7E91A5u;
        return (v.Grupo==1?0xF5C860u:0xA3CA74u);
    };
    auto ver=[&](const FAtomo& q){
        if(p==7)return true;
        const V rel=q.P-objetivo;
        if(q.Grupo==0&&(f<.37||((rel|vista)>3.83&&rel.Size()>4.6)||rel.Size()>14.))return false;
        if(p==2&&(rel|vista)>corte+2.7)return false;
        return true;
    };
    if(!solo){
    for(const auto& j:s.Pares){
        const auto& g=s.At[j.X];const auto& q=s.At[j.Y];
        if(!ver(g)||!ver(q))continue;
        V mid=pos(.5*(q.P+g.P));
        const double z=(q.Grupo?.144:.097)*coef;
        e.Tubo({pos(q.P),mid},z,color(q),7);e.Tubo({mid,pos(g.P)},z,color(g),7);
    }
    V ala=V::ZeroVector,marca=V::ZeroVector;bool conOx=false;
    for(const auto& q:s.At){
        if(!ver(q))continue;
        double radio=q.Grupo?.338:.251;
        if(q.Elemento==5)radio=.759;
        if(q.Elemento==7||q.Elemento==6)radio=.99;
        if(p==8&&q.Grupo==2)radio=.47;
        if(p==8&&q.Grupo==2&&q.P.Size()<2.){ala=V::ZeroVector;marca=q.P;conOx=true;}
        e.Bola(pos(q.P),V(radio*coef),color(q),FRotator::ZeroRotator,radio>.40?16:q.Grupo?10:7);
    }
    if(p==5){ala=V::ZeroVector;marca=s.Segundo;conOx=true;}
    if(conOx)e.Tubo({pos(ala),pos(marca)},.036,0xFAD58B,8);
    if(p==2){
        Marcar(d,ficha.A,pos(V(.0,.0,7.)),Menta);
        Marcar(d,ficha.B,pos(f>.54?V(.0,.0,-6.):s.Segundo),Ambar);
    }else{
        Marcar(d,ficha.A,V::ZeroVector,p==1?Lila:Ambar);
        Marcar(d,ficha.B,pos(s.Segundo),p==4||p==3?Menta:Celeste);
    }
    if(p==6&&f<.34)for(const auto& r0:s.At)if(r0.Grupo==3&&r0.Elemento==5){
        Marcar(d,TEXT("Adrenodoxina"),pos(r0.P),Coral);break;
    }
    }
    Localizar(a,d,centro,coef*alto,coef*alto,az,el);
    Fuente=FString(TEXT("PDB "))+ficha.Deposito+TEXT("   ·   ")+ficha.Origen+TEXT("   ·   ")+(cinta?TEXT("Cadenas y sitio de unión"):TEXT("Envolvente recreada"));
    if(malla){
        Fuente=FString(TEXT("PDB "))+ficha.Deposito+TEXT("    ·    Coordenadas del modelo");
        DibujarSenal(a,p,atp?1:0,coef);
    }
    CoordenadasPDB(a,d,centro,az,el);
    Dibujo(a,d,ficha.Titulo,ficha.Tecnica,1.22);
    const TCHAR* datos[]={TEXT("3"),TEXT("2"),TEXT("M22"),TEXT("4D4FDG"),atp?TEXT("ATP"):TEXT("SUR1"),TEXT("1,99"),TEXT("3"),TEXT("3"),TEXT("1,81")};
    Registro(FString(TEXT("PDB "))+ficha.Deposito+TEXT("   ·   ")+ficha.Origen,datos[p],ficha.Unidad,ficha.Texto);
    TieneRegla=true;ValorRegla=f;TipoPlano=TEXT("pdb");
}
