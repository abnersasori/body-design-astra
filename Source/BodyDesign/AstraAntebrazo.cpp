#include "AstraAntebrazo.h"
#include "AstraPantalla.h"
#include "AstraRelato.h"

FTejidoAstra::FTejidoAstra(){
    for(int i=0;i<2;++i){
        auto O=AstraDatos::Leer(i?TEXT("proteinas/antebrazo.json"):TEXT("proteinas/antebrazo_abierto.json"));
        if(!O||O->GetObjectField(TEXT("meta"))->GetIntegerField(TEXT("pieza"))!=2247)return;
        auto& R=M[i];const auto& V=O->GetArrayField(TEXT("v"));const auto& N=O->GetArrayField(TEXT("n"));
        if(V.Num()%3||N.Num()!=V.Num())return;
        for(int k=0;k<V.Num();k+=3){
            R.P.Emplace(V[k]->AsNumber(),V[k+1]->AsNumber(),V[k+2]->AsNumber());
            R.N.Emplace(N[k]->AsNumber(),N[k+1]->AsNumber(),N[k+2]->AsNumber());
        }
        for(const auto& J:O->GetArrayField(TEXT("i"))){
            int k=int(J->AsNumber());if(!R.P.IsValidIndex(k))return;
            R.I.Add(k);
        }
        if(R.I.Num()!=(i?1175:866)*3)return;
    }
    Cargado=true;
}
void FTejidoAstra::Actualizar(FAstraAtlas& A,FAstraPerspectiva& D,double Dt){
    if(!A.Malla.IsValid()||!D.Preparado||!D.Ficha)return;
    const auto K=AstraDatos::Cadena(D.Ficha,TEXT("zona"));
    const bool Linfa=K==TEXT("linfa");
    if((!Linfa&&K!=TEXT("piel"))||D.Pos<.47){
        if(D.Tejido){A.Malla->SetVisibility(false);D.Tejido->Modo=-1;}
        return;
    }
    if(!D.Tejido)D.Tejido=MakeShared<FTejidoAstra>();
    auto& D1=*D.Tejido;if(!D1.Cargado)return;
    D1.Reloj=D.Relato?D.Relato->T:D1.Reloj+Dt;
    const bool Completa=(D.Relato?D.Pos<.78:D1.Entera);
    const int Nuevo=(Linfa?2:0)+(Completa?1:0);
    if(Nuevo!=D1.Modo||Nuevo==2||!A.Malla->IsVisible()){
        D1.Modo=Nuevo;
        auto& E=A.E;E.Inicia();
        auto& R=D1.M[Completa?1:0];
        E.Superficie(R.P,R.N,R.I,0xC9886B,FVector::ZeroVector,FVector(1.,1.,1.));
        if(Linfa&&!Completa){
            // Esquema de sentido del drenaje en el espacio de la ventana.
            // No se asignan territorios personales ni se finge una linfangiografía.
            auto Punto=[](double t){
                return FVector(25.6-3.85*t+.42*FMath::Sin(t*15.),3.52-3.74*t+.15*FMath::Sin(t*9.),4.7+20.8*t);
            };
            TArray<FVector> Curva;
            for(int j=0;j<=55;++j)Curva.Add(Punto(j/55.));
            E.Tubo(Curva,.137,0x67B989,9);
            for(int j=1;j<=5;++j){
                double u=j*.164;
                const double signo=j%2?-1.:1.;
                E.Tubo({Punto(u),Punto(u-.063)+FVector(signo*.91,-.25,0.),Punto(u-.128)+FVector(signo*1.75,-.65,.23)},.083,0x659F74,8);
            }
            for(int j=0;j<4;++j){
                auto Q=Punto(FMath::Frac(D1.Reloj*.112+j*.25));
                E.Bola(Q,FVector(.216),0xB8F0AA,FRotator::ZeroRotator,10);
            }
        }
        for(int i=0;i<2;++i)E.Piel[i].Subir(A.Malla.Get(),i);
        A.Malla->SetVisibility(true);
    }
}
void FTejidoAstra::Vista(FAstraPintor& P,FAstraPerspectiva& D,double L){
    if(!D.Tejido||D.Tejido->Modo<0||D.Pos<.47)return;
    const auto& Q=*D.Tejido;
    const bool Abierta=Q.Modo%2==0;
    P.Caja(20,192,249,Q.Modo==2?103:68,0x07111C,.92f);
    P.Txt(33,201,TEXT("Piel   /   Superficie 2247"),11,P.Oro,true,223.);
    P.Txt(33,227,Abierta?TEXT("Abertura anterior"):TEXT("Contorno completo"),12,P.Blanco,true,223.);
    if(Q.Modo==2)P.Txt(33,259,TEXT("Verde   ·   Drenaje ilustrado"),11.4,P.Menta,true,220.);
    if(!D.Relato)P.Boton(L-183,196,158,36,Abierta?TEXT("Cerrar abertura"):TEXT("Abrir la piel"),TEXT("ver.piel"),false,11,P.Oro);
}
