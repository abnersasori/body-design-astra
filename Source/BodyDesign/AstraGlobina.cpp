#include "AstraHematologia.h"

// Marco ortonormal. El segundo eje se invierte una sola vez al pasar
// del sistema de coordenadas del PDB a Unreal. Las distancias se conservan.
namespace AstraGlobina {
using H=FAstraHematologia;
using V=FVector;
using J=AstraDatos::FObjeto;
using D=FAstraDibujo;
using A=TSharedPtr<FJsonValue>;
static V Pos(const A& Q){
    const auto& a=Q->AsArray();
    return V(a[0]->AsNumber(),-a[1]->AsNumber(),a[2]->AsNumber());
}
static constexpr uint32 Tonos[]={0x59DCCC,0xFFB660,0x85ACFF,0xF1889E,0x59DCCC,0xFFB660,0x85ACFF,0xF1889E,0x9EDBCC};
static constexpr uint32 Val=0xFFD154,Fen=0x5FE2C1,Leu=0x8DC1FE,Glu=0xD9ACFA;
static double S(double U,double A0,double B){return FMath::SmoothStep(A0,B,U);}
}
bool FAstraHematologia::Coordenadas(){
    using namespace AstraDatos;
    using namespace AstraGlobina;
    J O=AstraDatos::Leer(TEXT("proteinas/contacto_hbs.json"));
    if(!O||!O->HasField(TEXT("origen"))||!O->HasField(TEXT("rejillas")))return false;
    Centro=Pos(O->TryGetField(TEXT("origen")));
    for(auto& Z:O->GetArrayField(TEXT("trazas"))){
        FPolimero C;
        const auto U=Z->AsObject();C.Cadena=Cadena(U,TEXT("c"));
        for(const auto& A0:U->GetArrayField(TEXT("p")))C.CA.Add(Pos(A0));
        for(const auto& A0:U->GetArrayField(TEXT("o")))C.Ox.Add(Pos(A0));
        if(C.CA.Num()!=C.Ox.Num()||(C.CA.Num()!=141&&C.CA.Num()!=146))return false;
        C.Helice.Init(0.,C.CA.Num());
        for(const auto& A0:U->GetArrayField(TEXT("h"))){
            int a=A0->AsArray()[0]->AsNumber()-1,b=A0->AsArray()[1]->AsNumber()-1;
            if(a<0||b>=C.CA.Num())return false;
            if(b-a<3)continue;
            for(int i=a;i<=b;i++)C.Helice[i]=1.;
        }
        Cadenas.Add(MoveTemp(C));
    }
    for(const auto& Z:O->GetArrayField(TEXT("atomos"))){
        const auto U=Z->AsObject();
        FAtomo V0{Pos(U->TryGetField(TEXT("p"))),Cadena(U,TEXT("id")),Cadena(U,TEXT("c")),Cadena(U,TEXT("e")),Cadena(U,TEXT("t")),int(Numero(U,TEXT("r")))};
        Atomos.Add(MoveTemp(V0));
    }
    for(const auto& Z:O->GetArrayField(TEXT("enlaces"))){
        const auto& U=Z->AsArray();
        FIntVector B(int(U[0]->AsNumber()),int(U[1]->AsNumber()),int(U[2]->AsNumber()));
        if(!Atomos.IsValidIndex(B.X)||!Atomos.IsValidIndex(B.Y))return false;
        Enlaces.Add(B);
    }
    for(const auto& Z:O->GetArrayField(TEXT("contactos"))){
        const auto U=Z->AsObject();
        FPar B{int(Numero(U,TEXT("i"))),int(Numero(U,TEXT("j"))),Numero(U,TEXT("ang"))};
        if(!Atomos.IsValidIndex(B.I)||!Atomos.IsValidIndex(B.Jota))return false;
        const auto& V0=Atomos[B.I];const auto& V1=Atomos[B.Jota];
        if(FMath::Abs(V::Dist(V0.Pos,V1.Pos)-B.Ang)>.0001||V0.Residuo!=6||V1.Cadena!=TEXT("B")||V0.Cadena!=TEXT("H"))return false;
        Pares.Add(V1.Residuo,B);
    }
    for(const auto& Z:O->GetArrayField(TEXT("rejillas"))){
        auto U=Z->AsObject();
        FTrama C;C.Clase=Cadena(U,TEXT("z"));C.Sigma=Numero(U,TEXT("h"));
        if(Numero(U,TEXT("n99"))>.11)return false;
        for(const auto& T:U->GetArrayField(TEXT("v"))){
            TArray<V> Tramo;
            for(const auto& Q0:T->AsArray())Tramo.Add(Pos(Q0));
            if(Tramo.Num()<2)return false;
            C.Lineas.Add(MoveTemp(Tramo));
        }
        Mallas.Add(MoveTemp(C));
    }
    Farmaco=O->GetObjectField(TEXT("nhy"));
    return Farmaco&&Farmaco->GetArrayField(TEXT("atomos")).Num()==9&&Cadenas.Num()==13&&Atomos.Num()==379&&Enlaces.Num()==432&&Pares.Contains(85)&&Pares.Contains(88)&&Mallas.Num()==18;
}


namespace AstraGlobina {
struct FEncuadre{
    V Centro;
    double Escala;
    V operator()(V P)const{return (P-Centro)*Escala;}
};
static uint32 Interpolar(uint32 A0,uint32 B,double U){
    const double t=FMath::Clamp(U,0.,1.);
    uint32 c=0;
    for(int k=0;k<24;k+=8)c|=uint32(FMath::RoundToInt(FMath::Lerp(double((A0>>k)&255),double((B>>k)&255),t)))<<k;
    return c;
}
// Cintas centradas en la traza alfa. La señal de los oxígenos del esqueleto fija
// el giro de cada plano peptídico. Se suaviza sólo el borde de la cinta.
static void Cinta(D& E,const H::FPolimero& C,const FEncuadre& Q,double K,uint32 Tinte,int Desde,int Hasta){
    if(K<.006)return;
    const int N=C.CA.Num(),H0=8,Pasos=4;
    const int Ini=FMath::Clamp(Desde-1,0,N-2),Fin=FMath::Clamp(Hasta-1,Ini+1,N-1);
    TArray<V> Ejes;
    Ejes.Reserve(N);
    for(int i=0;i<N;i++){
        V U=C.CA[FMath::Min(N-1,i+1)]-C.CA[FMath::Max(0,i-1)];
        U.Normalize();
        V B=C.Ox[i]-C.CA[i];B-=U*(U|B);
        if(!B.Normalize())B=i?Ejes.Last():V(0,0,1);
        if(i&&(B|Ejes.Last())<0.)B=-B;
        Ejes.Add(B);
    }
    auto& G=E.Piel[E.Capa];
    const int Base=G.V.Num();
    const FColor Col=AstraColor(Tinte).ToFColor(false);
    V Ultimo=Ejes[Ini];
    for(int m=0;m<=(Fin-Ini)*Pasos;m++){
        const int i=FMath::Min(Fin-1,m/Pasos+Ini);
        const double t=double(m-(i-Ini)*Pasos)/Pasos;
        const V a=C.CA[FMath::Max(0,i-1)],b=C.CA[i],c=C.CA[i+1],d=C.CA[FMath::Min(N-1,i+2)];
        const V C1=(c-a)*.5,C2=(a*2.-b*5.+c*4.-d)*.5,C3=((b-c)*3.-a+d)*.5;
        V p=b+t*(C1+t*(C2+t*C3));
        const V T=(C1+t*(2.*C2+3.*t*C3)).GetSafeNormal();
        V U=FMath::Lerp(Ejes[i],Ejes[i+1],t);
        if((U|Ultimo)<0.)U=-U;
        U=Ultimo*.28+U*.72;
        U-=T*(U|T);
        V B;
        if(!U.Normalize())T.FindBestAxisVectors(U,B);
        B=T^U;Ultimo=U;
        double G1=FMath::Lerp(C.Helice[i],C.Helice[i+1],t);
        const double An=K*FMath::Lerp(.49,1.32,G1),Al=K*FMath::Lerp(.41,.34,G1);
        for(int w=0;w<H0;w++){
            double angle=UE_DOUBLE_PI*2.*w/H0;
            V R1=U*FMath::Cos(angle),R2=B*FMath::Sin(angle);
            G.Vertice(Q(p+An*R1+Al*R2),(Al*R1+An*R2).GetSafeNormal(),Col);
        }
        if(m>0)for(int w=0;w<H0;w++){
            int z=Base+(m-1)*H0+w,y=Base+(m-1)*H0+(w+1)%H0;
            G.Cara(z,y,y+H0);G.Cara(z,y+H0,z+H0);
        }
    }
}
static V Media(const H::FPolimero& C){
    V P=V::ZeroVector;
    for(V x:C.CA)P+=x;
    return P/double(C.CA.Num());
}
static uint32 Pintura(const H::FAtomo& A0){
    if(A0.Elemento==TEXT("FE"))return 0xFFA448;
    if(A0.Elemento==TEXT("O"))return 0xFE5143;
    if(A0.Elemento==TEXT("N"))return 0x557DFB;
    if(A0.Grupo==TEXT("hemo"))return 0xDD6374;
    if(A0.Grupo==TEXT("a"))return Glu;
    if(A0.Residuo==85)return Fen;
    return A0.Residuo==88?Leu:Val;
}
}
// Tres centros de interés fijos en el modelo de difracción. No se interpola
// una sustitución de aminoácido, un plegamiento ni un acoplamiento de ligandos.
void FAstraHematologia::Cristal(L& Guia,D& E){
    using namespace AstraGlobina;
    double n=F.Nivel;
    if(n<8.00001)return;
    const double Revela=S(n,8.,8.40),Dos=S(n,8.42,9.0),Acerca=S(n,9.02,10.),Solo=S(n,10.06,11.);
    const double Rama=S(n,9.,9.48);
    const V Union(20.22,-45.87,35.55),Valina(22.02,-48.94,35.2);
    const V O0(0.,1.,0.),O1(.789,.614,.05),O2(.56,.57,-.60),O3(.59,.63,-.49);
    const V U0(0.,0.,1.),U2(.17,.63,.75);
    auto Geometria=[&](V a,V b,V c,V d){
        return FMath::Lerp(FMath::Lerp(FMath::Lerp(a,b,Dos),c,Acerca),d,Solo);
    };
    const V Z=Geometria(Centro,V(21.51,-47.03,39.95),Union,Valina);
    const double Tam0=FMath::Lerp(.177,.131,Dos);
    const double K=FMath::Exp(FMath::Lerp(FMath::Lerp(FMath::Loge(Tam0),FMath::Loge(.897),Acerca),FMath::Loge(1.404),Solo));
    const FEncuadre Proy{Z,K};
    Guia.Vista.Centro=V::ZeroVector;
    Guia.Vista.R=6.31;
    Guia.Vista.Ojo=Geometria(O0,O1,O2,O3).GetSafeNormal();
    Guia.Vista.Arriba=FMath::Lerp(U0,U2,Acerca).GetSafeNormal();
    const bool Control=F.Control&&n>10.96;
    const bool Mapa=F.Densidad>.01&&n>9.90;
    const bool Separada=n>10.96;
    const double Cerca=S(n,9.38,9.92);
    const double Brillo=1.-.89*Cerca;
    const double DosV=Dos*Revela;
    if(n>8.05)Guia.Notas.Reset();
    for(int i=0;i<9;i++){
        const auto& Cad=Cadenas[i];
        if((i==8)!=Control)continue;
        const bool Local=i==7||i==8;
        const bool Par=i==1;
        const bool Baja=i<4;
        const double Vis=Baja?Revela:DosV;
        const double Contexto=Local?1.:Par?1.-Solo:1.-S(n,9.21,9.72);
        if(Vis*Contexto<.01)continue;
        uint32 Color=Tonos[i];
        if(i==7)Color=Interpolar(Color,Val,Rama);
        if(i==1)Color=Interpolar(Color,Fen,Rama);
        int L0=1,L1=Cad.CA.Num();
        if(n>9.61&&Local)L1=FMath::RoundToInt(FMath::Lerp(double(L1),11.,S(n,9.61,9.88)));
        if(n>9.61&&Par){
            L0=FMath::RoundToInt(FMath::Lerp(1.,81.,S(n,9.61,9.88)));
            L1=FMath::RoundToInt(FMath::Lerp(double(L1),92.,S(n,9.61,9.88)));
        }
        double An=Vis*Contexto*(1.-.76*Cerca);
        const uint32 Atenuado=Interpolar(0x364957,Color,Brillo);
        if(n>=9.7)E.Capa=1;
        Cinta(E,Cad,Proy,An,Atenuado,L0,L1);
        E.Capa=0;
    }
    const double Mira=S(n,9.25,9.92);
    auto Long=[&](const FAtomo& A0){
        if(A0.Grupo==TEXT("hemo"))return (A0.Cadena[0]<='D'?Revela:DosV)*(1.-S(n,9.2,9.73));
        if(Control!=(A0.Grupo==TEXT("a")))return 0.;
        return (A0.Residuo==6?1.:1.-Solo)*Mira;
    };
    for(const auto& V0:Atomos){
        const double K0=Long(V0);if(K0<.01)continue;
        const bool Grupo=V0.Grupo==TEXT("hemo");
        const bool Fe=V0.Elemento==TEXT("FE");
        const double Radio=K*K0*(Fe?.92:Grupo?.426:Mapa?.247:.378);
        E.Bola(Proy(V0.Pos),V(Radio),Pintura(V0),FRotator::ZeroRotator,Grupo?8:18);
    }
    for(const auto& Z0:Enlaces){
        const auto& A0=Atomos[Z0.X];
        const auto& B=Atomos[Z0.Y];const double K0=Long(A0);if(K0<.01)continue;
        V P0=Proy(A0.Pos),P1=Proy(B.Pos),M=(P0+P1)*.5;
        const double R0=K0*K*(Mapa?.107:.154);
        const int Partes=A0.Grupo==TEXT("hemo")?5:10;
        E.Tubo({P0,M},R0,Pintura(A0),Partes);
        E.Tubo({M,P1},R0,Pintura(B),Partes);
    }


    if(Mapa){
        for(const auto& M:Mallas){
            if(FMath::Abs(M.Sigma-F.Densidad)>.01)continue;
            if((M.Clase==TEXT("a"))!=Control||(Separada&&M.Clase==TEXT("bolsillo")))continue;
            for(const auto& Q:M.Lineas){
                TArray<V> V0;V0.Reserve(Q.Num());
                for(const auto& Y:Q)V0.Add(Proy(Y));
                E.Tubo(V0,K*(Separada?.018:.024),M.Clase==TEXT("bolsillo")?0x82A3FF:0x7DDFF7,4);
            }
        }
    }
    auto Etiqueta=[&](V P0,const FString& Texto,int lado,uint32 Color){Guia.Notas.Add({Proy(P0),Texto,Color,lado});};
    if(n>8.28&&n<8.62){
        Etiqueta(Media(Cadenas[2]),TEXT("Cadena alfa"),-1,Tonos[2]);
        Etiqueta(Media(Cadenas[1]),TEXT("Cadena beta S"),1,Tonos[1]);
        for(const auto& A0:Atomos)if(A0.Elemento==TEXT("FE")&&A0.Cadena==TEXT("D")){
            Etiqueta(A0.Pos,TEXT("Hierro del hemo"),-1,0xF59369);break;
        }
    }else if(n>8.89&&n<9.55){
        Etiqueta(Media(Cadenas[1]),TEXT("Beta de la primera Hb"),-1,Fen);
        Etiqueta(Media(Cadenas[7]),TEXT("Beta de su vecina"),1,Val);
        if(n>9.16)Etiqueta(Union,TEXT("Región de contacto"),-1,0x95DFF5);
    }else if(n>9.67){
        const auto V0=Atomos[Pares.FindChecked(85).I].Pos;
        if(Control){
            for(const auto& Z0:Atomos)if(Z0.Grupo==TEXT("a")&&Z0.Nombre==TEXT("CD")){
                Etiqueta(Z0.Pos,TEXT("Glu 6   ·   glutamato"),1,Glu);break;
            }
        }else Etiqueta(V0,TEXT("Val 6   ·   valina"),1,Val);
        if(!Separada&&Solo<.64){
            Etiqueta(Atomos[Pares.FindChecked(85).Jota].Pos,TEXT("Fenilalanina 85"),-1,Fen);
            Etiqueta(Atomos[Pares.FindChecked(88).Jota].Pos,TEXT("Leucina 88"),-1,Leu);
            if(const auto* Dist=Pares.Find(F.Medir)){
                auto& M=Guia.Medida;
                M.V0=Proy(V0);
                M.V1=Proy(Atomos[Dist->Jota].Pos);
                M.Distancia=Dist->Ang;
                M.Rotulo=L::Num(M.Distancia,2)+TEXT(" Å");
                for(int j=1;j<14;++j)E.Bola(FMath::Lerp(M.V0,M.V1,j/14.),V(.043*K),0xFFD173,FRotator::ZeroRotator,7);
            }
        }else{
            for(const auto& Z0:Atomos)if(Z0.Grupo==(Control?TEXT("a"):TEXT("s"))&&Z0.Nombre==TEXT("CA")){
                Etiqueta(Z0.Pos,TEXT("Carbono alfa"),-1,0xFFFCF4);break;
            }
        }
    }
}

void FAstraHematologia::Medula(L& Guia,D& E){
    using namespace AstraGlobina;
    using namespace AstraDatos;
    const int Paso=int(Numero(Guia.PasoActual().Datos,TEXT("fase")));
    double u=FMath::SmoothStep(.02,.82,Guia.Fase),t=Guia.T;
    Guia.Vista.R=6.2;Guia.Vista.Centro=V::ZeroVector;
    Guia.Vista.Arriba=V(0.,0.,1.);Guia.Vista.Ojo=V(0.,1.,.065);
    auto Nota=[&](V X,const TCHAR* Etiq,int Lado,uint32 Color){Guia.Notas.Add({X,Etiq,Color,Lado});};
    if(Paso==2){
        // Molécula aislada. Coordenadas ideales del diccionario de componentes,
        // sin pose de unión estimada ni posición inferida dentro de una proteína.
        TArray<V> X;TArray<uint32> Col;
        const auto& Lista=Farmaco->GetArrayField(TEXT("atomos"));
        FRotator R(12.+4.*FMath::Sin(.3*t),-19.+38.*u,-78.);
        for(const auto& Val0:Lista){
            const J W=Val0->AsObject();
            const auto P0=R.RotateVector(2.32*Pos(W->TryGetField(TEXT("p"))));
            X.Add(P0);
            const auto Sim=Cadena(W,TEXT("e"));
            uint32 Color=Sim==TEXT("C")?0x647487:Sim==TEXT("N")?0x608CFC:Sim==TEXT("O")?0xFE5144:0xF5F3E1;
            Col.Add(Color);
            E.Bola(P0,V(Sim==TEXT("H")?.50:.91),Color,FRotator::ZeroRotator,36);
            const FString Nom=Cadena(W,TEXT("n"));
            if(Nom==TEXT("C"))Nota(P0,TEXT("Carbono"),-1,0xB8C3D1);
            if(Nom==TEXT("N2"))Nota(P0,TEXT("Nitrógeno"),1,0x82A9FF);
            if(Nom==TEXT("O1"))Nota(P0,TEXT("Oxígeno"),-1,0xFF9587);
        }
        for(const auto& Val0:Farmaco->GetArrayField(TEXT("enlaces"))){
            const auto& B=Val0->AsArray();
            const int i=int(B[0]->AsNumber()),j=int(B[1]->AsNumber()),m=int(B[2]->AsNumber());
            V Per=((X[i]-X[j])^V(0.,1.,.04)).GetSafeNormal();
            for(int l=0;l<m;l++){
                V dir=(l-(m-1)*.5)*.44*Per;
                const auto C0=X[i]+dir,C1=X[j]+dir,Mid=(C0+C1)*.5;
                E.Tubo({C0,Mid},m==1?.187:.137,Col[i],12);E.Tubo({Mid,C1},m==1?.187:.137,Col[j],12);
            }
        }
        return;
    }
    if(Paso==4){
        V centro=V::ZeroVector;
        for(int i=9;i<13;i++)centro+=Media(Cadenas[i]);
        centro*=.25;
        const FEncuadre Proy{centro,.174};
        uint32 Col[]={0x6AD9BF,0xFFC574,0x67ADD7,0xF2A559};
        for(int i=9;i<13;i++){
            const auto& M=Cadenas[i];
            Cinta(E,M,Proy,1.,Col[i-9],1,M.CA.Num());
            V X=Proy(Media(M));
            Nota(X,(i==9||i==11)?TEXT("Alfa"):TEXT("Gamma"),X.X>0.?1:-1,Col[i-9]);
        }
        Guia.Vista.Ojo=V(-.32+.73*u,1.,.37).GetSafeNormal();
        return;
    }
    auto Hemoglobina=[&](V C,double R0,double Ang,bool Fetal){
        FRotator Rot(Ang*.7,Ang,9.+32.*FMath::Sin(Ang));
        for(int l=0;l<4;l++){
            V X((l&1)?.52:-.52,(l==1||l==2)?.25:-.25,(l&2)?.45:-.45);
            E.Bola(C+Rot.RotateVector(X)*R0,V(.57,.49,.60)*R0,(l==1||l==2)?(Fetal?0xFFC45C:0xED7774):0x79CFC5,Rot,14);
        }
    };
    if(Paso>=5){
        const V C(0.,-2.,0.);
        E.Capa=1;E.Hematie(C,5.9,.62,FRotator(4.,-17.,81.));E.Capa=0;
        for(int j=0;j<29;j++){
            const double a=2.399963*j+.021*t,r=.80*FMath::Sqrt(double(j)+.6);
            V x(1.53*r*FMath::Cos(a),1.5*FMath::Cos(a*3),r*FMath::Sin(a));
            x+=V(.145*FMath::Sin(t+j),0.,.12*FMath::Cos(.7*t+j));
            bool g=(j%4==2||j%7==0);
            Hemoglobina(x,.61,34.*j+t*7.,g);
            if(j==6||j==1)Nota(x,g?TEXT("Hb F"):TEXT("Hb S"),x.X<0.?-1:1,g?0xFFC46C:0xFF9896);
        }
        Guia.Vista.Ojo=V(.16*FMath::Sin(t*.19),1.,.14).GetSafeNormal();
        return;
    }
    // Secuencia de maduración representativa. Se dibuja una región medular
    // ampliada con trabéculas de fondo. Los estadios no comparten escala temporal.
    for(int j=0;j<7;j++){
        TArray<V> Tray;
        double z0=(j-3)*2.8;
        for(int i=0;i<31;i++){
            double x=-16.+i*1.06,y=-7.+FMath::Sin(.55*x+j)*1.15;
            Tray.Add(V(x,y,z0+FMath::Cos(x*.51+j*1.6)*1.17));
        }
        E.Tubo(Tray,.32+.18*(j%2),0xAC795C,9);
    }
    for(int j=0;j<95;j++){
        double a=j*2.399963,r=FMath::Sqrt(1.+j);
        V x(1.65*r*FMath::Cos(a),-4.87+.62*FMath::Sin(j*3.01),r*FMath::Sin(a));
        E.Bola(x,V(.55+.07*(j%4)),j%3?0x8F4348:0x774A6C,FRotator::ZeroRotator,13);
    }
    auto Precursor=[&](V C,double r,double Est){
        E.Capa=1;E.Bola(C,V(r),0xE88580,FRotator::ZeroRotator,36);E.Capa=0;
        V N=C+V(-.27*r,.04,.38*r*Est);
        E.Bola(N,V(r*(.60-.22*Est)),0x835DAF,FRotator::ZeroRotator,34);
        for(int j=0;j<15;j++){
            double a=j*2.399963+.032*t;
            V U(C+V(.67*r*FMath::Cos(a),.4*r*FMath::Sin(a*3.),.68*r*FMath::Sin(a)));
            Hemoglobina(U,r*.146,j*20+t*5.,Paso==3&&j%3==0);
        }
        return N;
    };
    auto N=Precursor(V(-6.,0.,.6),2.72,.08);
    Precursor(V(-.60,0.,.23),2.17,.83);
    const V Sal(4.6+.78*u,.2,.1+.15*FMath::Sin(t));
    E.Hematie(Sal,2.29,.67,FRotator(6.,-19.,73.+8.*FMath::Sin(t*.44)));
    Nota(N,TEXT("Núcleo"),-1,0xCFACFF);
    Nota(V(-.5,0.,-1.12),TEXT("Precursor eritroide"),-1,0xFFBD9F);
    Nota(Sal,TEXT("Eritrocito"),1,0xFF9883);
    Guia.Vista.Ojo=V(.10*FMath::Sin(t*.275),1.,.12).GetSafeNormal();
}