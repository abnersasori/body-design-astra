#include "AstraProteinas.h"
#include "AstraHematologia.h"
#include "AstraPepsina.h"
#include "Camera/CameraComponent.h"

// En el PDB el eje Z sale de la pantalla. Esta permutación invierte la orientación
// de los ejes al pasar a Unreal y conserva la quiralidad aparente de las moléculas.
namespace AstraCristales {
using Laboratorio=FAstraProteinas;
using Objeto=AstraDatos::FObjeto;
static FVector AUnreal(FVector V){return FVector(-V.Z,V.X,V.Y);}
static FVector Pos(const TSharedPtr<FJsonValue>& V){
    const auto& Q=V->AsArray();return AUnreal(FVector(Q[0]->AsNumber(),Q[1]->AsNumber(),Q[2]->AsNumber()));
}
static uint32 Paleta(const FString& K){
    return K==TEXT("A")?0x50D5C1:K==TEXT("B")?0xF3AF71:K==TEXT("C")?0x80A9FD:0xE485A0;
}
static uint32 Elemento(const Laboratorio::FAtomo& A){
    if(A.Elemento==TEXT("N"))return 0x6098FF;
    if(A.Elemento==TEXT("O"))return 0xFE5F4D;
    if(A.Elemento==TEXT("S"))return 0xFBDC45;
    if(A.Elemento==TEXT("F"))return 0x9DDE73;
    if(A.Elemento==TEXT("FE"))return 0xF08339;
    if(A.Grupo==TEXT("farmaco"))return 0xFFD164;
    if(A.Grupo==TEXT("hemo"))return 0xC18F9D;
    if(A.Grupo==TEXT("bolsillo"))return 0x8EB1BC;
    return Paleta(A.Cadena);
}
static void Cinta(FAstraDibujo& E,const TArray<FVector>& P,double An,uint32 Color){
    // Centro de la cinta interpolado entre los carbonos alfa consecutivos.
    // Ni la anchura ni el color representan una magnitud experimental.
    if(P.Num()<2)return;
    TArray<FVector> Curva;
    for(int k=0;k+1<P.Num();++k){
        const auto A=P[FMath::Max(k-1,0)],B=P[k],C=P[k+1],D=P[FMath::Min(k+2,P.Num()-1)];
        for(int s=0;s<5;++s){
            const double u=s*.2;
            Curva.Add(B+(.5*u)*((C-A)+u*((A*2.-B*5.+C*4.-D)+u*(B*3.-A-C*3.+D))));
        }
    }
    Curva.Add(P.Last());
    TArray<FVector> V,N;TArray<int32> I;
    const int H=10;
    FVector X=FVector(0.,0.,1.);
    for(int k=0;k<Curva.Num();++k){
        const auto A=Curva[FMath::Max(k-1,0)],B=Curva[k],C=Curva[FMath::Min(Curva.Num()-1,k+1)];
        FVector T=(C-A).GetSafeNormal();
        FVector Y;
        X-=T*(X|T);
        if(!X.Normalize())T.FindBestAxisVectors(X,Y);
        FVector Bisel=(B-A)^(C-B);
        if(Bisel.Normalize()){
            if((X|Bisel)<0.)Bisel=-Bisel;
            X=(X*.78+Bisel*.22).GetSafeNormal();
        }
        Y=T^X;
        for(int j=0;j<H;++j){
            double u=j*(2.*UE_DOUBLE_PI)/H;
            const FVector A1=FMath::Cos(u)*X,B1=FMath::Sin(u)*Y;
            V.Add(B+An*(A1+.36*B1));
            N.Add((A1*.36+B1).GetSafeNormal());
            if(k>0){
                int a=(k-1)*H+j,b=(k-1)*H+(j+1)%H;
                I.Add(a);I.Add(b);I.Add(a+H);
                I.Add(b);I.Add(b+H);I.Add(a+H);
            }
        }
    }
    E.Superficie(V,N,I,Color,FVector::ZeroVector,FVector(1.));
}
}
bool FAstraProteinas::LeerModelos(const FString& RutaModelo){
    using namespace AstraCristales;
    using namespace AstraDatos;
    J Of=Leer(TEXT("proteinas/")+RutaModelo+TEXT(".json"));
    if(!Of||!Of->HasField(TEXT("estados")))return false;
    for(auto& V:Of->GetArrayField(TEXT("estados"))){
        auto O=V->AsObject();FEstado D;
        D.Id=Cadena(O,TEXT("id"));D.Pdb=Cadena(O,TEXT("pdb"));D.Resolucion=O->GetNumberField(TEXT("resolucion"));
        for(auto& C:O->GetArrayField(TEXT("cadenas"))){
            J K=C->AsObject();FHebra H;H.Id=Cadena(K,TEXT("id"));
            for(auto& V1:K->GetArrayField(TEXT("ca")))H.P.Add(Pos(V1));
            for(auto& V1:K->GetArrayField(TEXT("resi")))H.R.Add(int(V1->AsNumber()));
            if(H.P.Num()!=H.R.Num()||H.P.Num()<3)return false;
            D.Hebras.Add(MoveTemp(H));
        }
        for(auto& C:O->GetArrayField(TEXT("atomos"))){
            J K=C->AsObject();FAtomo M;
            M.P=AUnreal(Vector(K,TEXT("p")));M.Grupo=Cadena(K,TEXT("grupo"));M.R=int(K->GetNumberField(TEXT("r")));
            M.Residuo=Cadena(K,TEXT("res"));M.Cadena=Cadena(K,TEXT("c"));M.Nombre=Cadena(K,TEXT("n"));M.Elemento=Cadena(K,TEXT("e"));
            D.Atomos.Add(MoveTemp(M));
        }
        for(auto& C:O->GetArrayField(TEXT("enlaces"))){
            const auto& Z=C->AsArray();
            const FIntVector K(int(Z[0]->AsNumber()),int(Z[1]->AsNumber()),int(Z[2]->AsNumber()));
            if(!D.Atomos.IsValidIndex(K.X)||!D.Atomos.IsValidIndex(K.Y))return false;
            D.Enlaces.Add(K);
        }
        for(auto& C:O->GetArrayField(TEXT("contactos"))){
            J K=C->AsObject();
            const int i=int(K->GetNumberField(TEXT("i"))),j=int(K->GetNumberField(TEXT("j")));
            if(!D.Atomos.IsValidIndex(i)||!D.Atomos.IsValidIndex(j))return false;
            if(FMath::Abs(FVector::Dist(D.Atomos[i].P,D.Atomos[j].P)-K->GetNumberField(TEXT("d")))>.0006)return false;
            D.Pares.Add(Cadena(K,TEXT("id")),FIntPoint(i,j));
        }
        if(O->HasField(TEXT("planos"))){
            const auto& K=O->GetArrayField(TEXT("planos"))[1]->AsObject();
            D.Altura=K->GetNumberField(TEXT("altura"));
            for(auto& I:K->GetArrayField(TEXT("n")))D.Plano.Add(int(I->AsNumber()));
        }
        auto Campos=O->GetObjectField(TEXT("focos"));
        for(const auto& Par:Campos->Values){
            const auto& K=Par.Value->AsObject();
            D.Focos.Add(FString(*Par.Key),FFoco{AUnreal(Vector(K,TEXT("p"))),AUnreal(Vector(K,TEXT("v"))),AUnreal(Vector(K,TEXT("u"))),K->GetNumberField(TEXT("r"))});
        }
        const FString Key=D.Id;Estados.Add(Key,MoveTemp(D));
    }
    return !Estados.IsEmpty();
}

void FAstraProteinas::DibujarMolecula(FAstraAtlas& A){
    using namespace AstraCristales;
    auto& E=A.E;const auto& D=Estados.FindChecked(Modelo());const auto& K=PasoActual();
    const FString& S=K.Id;
    const bool Hb=Curso==TEXT("estructura"),Bomba=Curso==TEXT("bomba");
    const bool G=S==TEXT("global"),Mb=S==TEXT("membrana"),Eje=S==TEXT("eje"),Hel=S==TEXT("cadenas");
    const bool Cys=S==TEXT("cisteina"),Heme=S==TEXT("hemo_B"),His=S==TEXT("bohr_B");
    const bool Simple=G||Mb||Hel||Eje;
    if(Simple){
        for(const auto& C:D.Hebras){
            TArray<FVector> Q;
            const double An=Hb?1.10:Bomba?1.25:.95;
            const uint32 Color=Paleta(C.Id);
            auto Acabar=[&](){
                if(Q.Num()>=2)Cinta(E,Q,An,Color);
                Q.Reset();
            };
            if(K.Modo==TEXT("hemo")||Mb)E.Capa=1;
            const int Medio=C.P.Num()/2;
            for(int n=0;n<C.P.Num();++n){
                if(n&&(C.R[n]!=C.R[n-1]+1||FVector::DistSquared(C.P[n-1],C.P[n])>20.25))Acabar();
                if((Mb||Hel||Eje)&&FVector::Dist(C.P[n],K.F.Centro)>K.F.R*(Eje?1.05:1.3)){Acabar();continue;}
                Q.Add(C.P[n]);
            }
            Acabar();E.Capa=0;
            if((G&&K.Modo!=TEXT("hemo"))||Hel||Eje){
                FString Etiq=C.Id;
                if(Hb||Bomba)Etiq+=C.Id==TEXT("A")||C.Id==TEXT("C")?TEXT("  ·  alfa"):TEXT("  ·  beta");
                int j=Medio;
                if(Hb||Bomba){
                    double maximo=-1.e6;
                    for(int n=0;n<C.P.Num();++n){
                        const auto R=C.P[n]-K.F.Centro;
                        const double Puntaje=.55*(R|K.F.Ojo)+FMath::Abs(R|K.F.Arriba)*.47+.36*R.Length();
                        if(Puntaje>maximo){maximo=Puntaje;j=n;}
                    }
                }
                Notas.Add({C.P[j],Etiq,Color,0});
            }
        }
    }
    auto Mostrar=[&](const FAtomo& M){
        if(Hb){
            if(G)return M.Grupo==TEXT("hemo")||M.Grupo==TEXT("o2");
            if(M.Cadena!=TEXT("B"))return false;
            return His?(M.Grupo==TEXT("his")||M.Grupo==TEXT("asp")):
              (M.Grupo==TEXT("hemo")||M.Grupo==TEXT("o2")||M.Grupo==TEXT("proximal")||M.Grupo==TEXT("distal"));
        }
        if(Bomba){
            if(G||Mb)return M.Grupo==TEXT("farmaco");
            if(Cys)return M.Grupo!=TEXT("farmaco")&&M.R!=892&&FVector::Dist(M.P,K.F.Centro)<8.6;
            return M.Grupo==TEXT("farmaco")||M.R==339||FVector::Dist(M.P,K.F.Centro)<K.F.R*.85;
        }
        if(G)return false;
        if(Hel||Eje)return FVector::Dist(M.P,K.F.Centro)<K.F.R*1.05;
        return FVector::Dist(M.P,K.F.Centro)<K.F.R*1.08;
    };
    auto Color=[&](const FAtomo& M){
        if(!Bomba&&!Hb&&(Eje||Hel)&&M.Elemento==TEXT("C"))return Paleta(M.Cadena);
        return Elemento(M);
    };
    auto Atenuar=[&](const FAtomo& M){
        if(Cys)return M.R!=813;
        if(Bomba)return M.Grupo!=TEXT("farmaco")&&M.R!=339;
        if(Hb&&Heme)return M.Grupo==TEXT("distal");
        if(!Hb&&!Bomba&&!Simple)return !(M.Cadena==TEXT("A")&&M.R==13)&&!(M.Cadena==TEXT("B")&&M.R==11);
        return false;
    };
    for(const auto& I:D.Enlaces){
        const auto& Q=D.Atomos[I.X];const auto& R=D.Atomos[I.Y];
        if(!Mostrar(Q)||!Mostrar(R))continue;
        E.Capa=Atenuar(Q)||Atenuar(R)?1:0;
        const auto M=(Q.P+R.P)*.5;
        const double AnchoEnlace=I.Z==2?.082:G?.25:.135;
        E.Tubo({Q.P,M},AnchoEnlace,Color(Q),8);E.Tubo({M,R.P},AnchoEnlace,Color(R),8);
    }
    for(const auto& Q:D.Atomos){
        if(!Mostrar(Q))continue;
        E.Capa=Atenuar(Q)?1:0;
        const bool Fe=Q.Elemento==TEXT("FE"),Ox=Q.Grupo==TEXT("o2"),Azufre=Q.Nombre==TEXT("SG");
        const double Radio=Fe?(G?1.25:.66):Ox?.46:Azufre?.53:Q.Grupo==TEXT("farmaco")?(Mb?.65:G?.9:.39):(G?.38:Eje?.49:.318);
        E.Bola(Q.P,FVector(Radio),Color(Q),FRotator::ZeroRotator,Fe||Ox||Azufre?18:G||Simple?7:11);
        if(Fe&&Heme)Notas.Add({Q.P,TEXT("Hierro"),0xFFB479,-1});
        if(Fe&&G&&K.Modo==TEXT("hemo"))Notas.Add({Q.P,TEXT("Hemo  ")+Q.Cadena,0xFFB479,0});
        if(Heme&&Q.Grupo==TEXT("proximal")&&Q.Nombre==TEXT("NE2"))Notas.Add({Q.P,TEXT("His 92"),0x95BFFF,1});
        if(Heme&&Ox&&Q.Nombre==TEXT("O1"))Notas.Add({Q.P,TEXT("Oxígeno"),0xFF9285,1});
        if(His&&Q.R==146&&Q.Nombre==TEXT("NE2"))Notas.Add({Q.P,TEXT("His 146"),0x95BFFF,-1});
        if(His&&Q.R==94&&Q.Nombre==TEXT("OD1"))Notas.Add({Q.P,TEXT("Asp 94"),0xFFA997,1});
        if(Cys&&Azufre&&Q.R==813)Notas.Add({Q.P,TEXT("Cys 813  ·  S"),0xFFDD62,1});
        if(Bomba&&!Cys&&!G&&Q.Nombre==TEXT("NAK"))Notas.Add({Q.P,TEXT("Vonoprazán"),0xF7CB68,-1});
        if(Bomba&&!Simple&&!Cys&&Q.R==339&&Q.Nombre==TEXT("O"))Notas.Add({Q.P,TEXT("Ala 339"),0xFFA997,1});
        if(!Hb&&!Bomba&&S==TEXT("contacto")){
            if(Q.Cadena==TEXT("A")&&Q.R==13&&Q.Nombre==TEXT("N"))Notas.Add({Q.P,TEXT("Gly 13  ·  A"),0x95BFFF,-1});
            if(Q.Cadena==TEXT("B")&&Q.R==11&&Q.Nombre==TEXT("O"))Notas.Add({Q.P,TEXT("Pro 11  ·  B"),0xFFA997,1});
        }
    }
    E.Capa=0;
    if(K.Modo==TEXT("plano")&&D.Plano.Num()==4){
        FVector C(0.);for(int I:D.Plano)C+=D.Atomos[I].P*.25;
        FVector X=(D.Atomos[D.Plano[0]].P-C).GetSafeNormal(),Y=(D.Atomos[D.Plano[1]].P-C).GetSafeNormal();
        for(int s=-4;s<=4;++s){
            E.Tubo({C+X*s-Y*4.,C+X*s+Y*4.},.032,0x7ACAB9,6);
            E.Tubo({C+Y*s-X*4.,C+Y*s+X*4.},.032,0x7ACAB9,6);
        }
        Notas.Add({C+X*3.+Y*3.,TEXT("Plano de los 4 N"),0x95F1DA,-1});
    }
    FString Par;
    if(His)Par=TEXT("bohr_B");
    if(Heme&&K.Modo.IsEmpty())Par=D.Id==TEXT("oxi")?TEXT("oxigeno_B"):TEXT("proximal_B");
    if(S==TEXT("contacto"))Par=Bomba?TEXT("cerca_339"):TEXT("glicina_A13");
    if(auto* Q=D.Pares.Find(Par)){
        Medida.V0=D.Atomos[Q->X].P;Medida.V1=D.Atomos[Q->Y].P;
        Medida.Distancia=FVector::Dist(Medida.V0,Medida.V1);
        Medida.Rotulo=Num(Medida.Distancia,2)+TEXT(" Å");
    }
}
void FAstraProteinas::Componer(FAstraAtlas& A){
    if(Curso==TEXT("pepsina")){FAstraPepsina::Componer(*this,A);return;}
    if(SangreViva){SangreViva->Componer(*this,A);return;}
    if(!A.Malla.IsValid())return;
    bool Dibuja=Es3D();
    A.Malla->SetVisibility(Dibuja);
    if(!Dibuja){Actualizada.Reset();return;}
    const auto& K=PasoActual();
    const FString Nueva=K.Id+TEXT("/")+Modelo()+TEXT("/")+K.Modo;
    if(Cristal()){
        Vista=Estados.FindChecked(Modelo()).Focos.FindChecked(K.Id);
        if(Frase>0&&Paso<1.&&Etapas[Frase-1].Estado.Len()&&!Manual&&!Pausa){
            const auto Antes=Etapas[Frase-1].F;
            Vista.Centro=FMath::Lerp(Antes.Centro,Vista.Centro,Paso);
            Vista.R=Antes.R*FMath::Pow(Vista.R/Antes.R,Paso);
            const FQuat Q=FRotationMatrix::MakeFromXZ(-Antes.Ojo,Antes.Arriba).ToQuat();
            const FQuat Q2=FRotationMatrix::MakeFromXZ(-Vista.Ojo,Vista.Arriba).ToQuat();
            const FQuat F=FQuat::Slerp(Q,Q2,Paso);
            Vista.Ojo=-F.GetAxisX();Vista.Arriba=F.GetAxisZ();
        }
        if(K.Modo==TEXT("plano")&&!Manual){
            const auto& N=Estados.FindChecked(Modelo());
            if(N.Plano.Num()==4){
                const auto X=N.Atomos[N.Plano[0]].P-N.Atomos[N.Plano[2]].P;
                const auto Y=N.Atomos[N.Plano[1]].P-N.Atomos[N.Plano[3]].P;
                FVector Per=(X^Y).GetSafeNormal();if((Per|Vista.Arriba)<0.)Per=-Per;
                FVector O=(X.GetSafeNormal()+Y.GetSafeNormal()*.65+Per*.23).GetSafeNormal();
                const double A0=(Pausa||(Frase>0&&Etapas[Frase-1].Modo==TEXT("plano")))?1.:Paso;
                Vista.Ojo=FMath::Lerp(Vista.Ojo,O,A0).GetSafeNormal();
                Vista.Arriba=FMath::Lerp(Vista.Arriba,Per,A0).GetSafeNormal();
                Vista.R=FMath::Lerp(Vista.R,6.85,A0);
            }
        }
    }
    if(!Cristal()||Nueva!=Actualizada){
        Notas.Reset();Medida=FMedida{};
        A.E.Inicia();A.Anatomia();
        if(Cristal())DibujarMolecula(A);else DibujarEsquema(A);
        for(int i=0;i<2;++i)A.E.Piel[i].Subir(A.Malla.Get(),i);
        Actualizada=Nueva;
    }
    Camara(A);
}
void FAstraProteinas::Camara(FAstraAtlas& A){
    if(!A.Cam.IsValid())return;
    FVector O=Vista.Ojo.GetSafeNormal(),U=Vista.Arriba.GetSafeNormal();
    const double Oscila=(Manual||SangreViva||Curso==TEXT("pepsina"))?0.:(Cristal()&&PasoActual().Id==TEXT("global")?12.:4.2)*FMath::Sin(T*.25);
    O=O.RotateAngleAxis(Giro+Oscila,U);
    auto R=FRotationMatrix::MakeFromXZ(-O,U);
    const auto Y=R.GetScaledAxis(EAxis::Y);
    O=O.RotateAngleAxis(Altura,Y);U=U.RotateAngleAxis(Altura,Y);
    R=FRotationMatrix::MakeFromXZ(-O,U);
    Frente=R.GetScaledAxis(EAxis::X);Derecha=R.GetScaledAxis(EAxis::Y);Arriba=R.GetScaledAxis(EAxis::Z);
    Focal=.5*A.Ancho/FMath::Tan(FMath::DegreesToRadians(A.Cam->GetCameraComponent()->FieldOfView*.5));
    const double Ratio=Vista.R/(FMath::Min(Lienzo.H,Lienzo.W)*.414*Zoom);
    Distancia=Focal*Ratio;
    CentroOjo=Vista.Centro-Frente*Distancia+Derecha*((.5*A.Ancho-Lienzo.CX())*Ratio)+Arriba*((Lienzo.CY()-.5*A.Alto)*Ratio);
    A.Cam->SetActorLocationAndRotation(CentroOjo,R.Rotator());
}
FVector2D FAstraProteinas::SobrePantalla(FVector V)const{
    FVector R=V-CentroOjo;
    const double Esc=Focal/FMath::Max(.2,R|Frente);
    const auto C=Vista.Centro-CentroOjo;
    return FVector2D(Lienzo.CX()+Esc*(R|Derecha)-Focal*(C|Derecha)/Distancia,Lienzo.CY()-Esc*(R|Arriba)+Focal*(C|Arriba)/Distancia);
}