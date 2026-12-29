#include "AstraReferencias3D.h"
#include "AstraPantalla.h"
#include "AstraRelato.h"

void FAstraReferencias3D::Cargar(FAstraAtlas& A,FAstraPerspectiva& D){
    using namespace AstraDatos;
    D.Referencias.Reset();
    if(!D.Ficha||!D.Zona||!A.Orientacion)return;
    const FString ZonaId=Cadena(D.Ficha,TEXT("zona"));
    if(ZonaId==TEXT("piel")||ZonaId==TEXT("linfa"))return;
    const FString Cargado=TEXT("_rotulos_locales");
    auto B=A.Orientacion->HasField(Cargado)?A.Orientacion->GetObjectField(Cargado):Leer(TEXT("proteinas/regiones.json"));
    if(!B||!B->HasField(ZonaId))return;
    if(!A.Orientacion->HasField(Cargado))A.Orientacion->SetObjectField(Cargado,B);
    const auto& J=B->GetObjectField(ZonaId);
    auto R=MakeShared<FAstraReferencias3D>();R->Zona=ZonaId;
    for(const auto& Obj:J->GetArrayField(TEXT("puntos"))){
        auto P=Obj->AsObject();FSenal Q;
        Q.Id=P->GetIntegerField(TEXT("id"));Q.Nombre=Cadena(P,TEXT("nombre"));
        Q.P=AstraDatos::Vector(P,TEXT("p"));Q.Centro=AstraDatos::Vector(P,TEXT("centro"));Q.D=AstraDatos::Vector(P,TEXT("d"));
        Q.Tinte=uint32(P->GetIntegerField(TEXT("color")));
        if(!D.Solidos.Contains(Q.Id)||Q.Nombre.IsEmpty()||Q.D.GetMax()<.01)return;
        if(((Q.P-Q.Centro).GetAbs()-.5*Q.D).GetMax()>.004)return;
        R->Senales.Add(MoveTemp(Q));
    }
    for(const auto& Obj:J->GetArrayField(TEXT("superficies"))){
        const auto& P=Obj->AsObject();FRealce S;
        S.Id=P->GetIntegerField(TEXT("id"));S.Color=uint32(P->GetIntegerField(TEXT("color")));
        if(!D.Solidos.Contains(S.Id))return;
        const auto& V=P->GetArrayField(TEXT("v"));const auto& N=P->GetArrayField(TEXT("n"));
        if(!V.Num()||V.Num()!=N.Num()||V.Num()%3)return;
        for(int i=0;i<V.Num();i+=3){
            S.V.Emplace(V[i]->AsNumber(),V[i+1]->AsNumber(),V[i+2]->AsNumber());
            S.N.Emplace(N[i]->AsNumber(),N[i+1]->AsNumber(),N[i+2]->AsNumber());
        }
        for(const auto& I:P->GetArrayField(TEXT("i"))){
            const int32 K=int32(I->AsNumber());if(!S.V.IsValidIndex(K))return;
            S.I.Add(K);
        }
        if(!S.I.Num()||S.I.Num()%3)return;
        R->Mallas.Add(MoveTemp(S));
    }
    D.Referencias=R;
}
void FAstraReferencias3D::Retirar(FAstraPerspectiva& D,bool Ahora){
    Amplia=false;D.IdPieza=D.Zona->GetIntegerField(TEXT("pieza"));
    if(Ahora){Cercania=0.;Foco=-1;}
}
bool FAstraReferencias3D::Orden(FAstraPerspectiva& D,const FString& O){
    if(O==TEXT("ver.nombres")){
        Nombres=!Nombres;
        if(!Nombres)Retirar(D);
        return true;
    }
    if(O==TEXT("ver.region")){Retirar(D);return true;}
    if(!O.StartsWith(TEXT("ver.punto.")))return false;
    const int32 I=FCString::Atoi(*O.Mid(10));
    if(!Senales.IsValidIndex(I))return true;
    if(Amplia&&I==Foco){Retirar(D);return true;}
    Foco=I;Amplia=true;D.Destino=1.;D.Reproduce=false;D.IdPieza=Senales[I].Id;
    return true;
}
void FAstraReferencias3D::Preparar(FAstraAtlas& A,FAstraPerspectiva& D,double Dt){
    if(D.Relato||D.Destino<.84)Retirar(D,D.Relato.IsValid());
    if(Foco>=0){
        double U=Amplia?1.:0.;
        Cercania=FMath::Clamp(Cercania+FMath::Clamp(U-Cercania,-Dt*1.45,Dt*1.45),0.,1.);
        if(!Amplia&&Cercania<.00001)Foco=-1;
    }
    if(!A.Malla.IsValid()||!D.Preparado||Mallas.IsEmpty())return;
    const bool Nueva=D.Pos>.77;
    if(Nueva!=Aisla){Aisla=Nueva;D.Periodo=-1;}
    if(!Preparada||!A.Malla->IsVisible()){
        auto& E=A.E;E.Inicia();E.Capa=0;
        for(const auto& S:Mallas)E.Superficie(S.V,S.N,S.I,S.Color,FVector::ZeroVector,FVector(1.,1.,1.));
        for(int k=0;k<2;++k)E.Piel[k].Subir(A.Malla.Get(),k);
        A.Malla->SetVisibility(true);Preparada=true;D.Periodo=-1;
    }
}
bool FAstraReferencias3D::Reemplaza(int32 K)const{
    if(!Preparada)return false;
    if(Aisla){
        if(Zona==TEXT("pulmonar")&&K==1945)return true;
        if(Zona==TEXT("riego"))return true;
    }
    return Mallas.ContainsByPredicate([K](const FRealce& R){return R.Id==K;});
}
void FAstraReferencias3D::Enfoque(FVector& Centro,FVector& Ext)const{
    if(Zona==TEXT("riego")){
        // Aorta de 1258 a 879 y las dos secciones de la cava. La vista general
        // conserva las arterias y venas distales hasta entrar en el tórax.
        Centro=FVector(.25,.35,35.32);Ext=FVector(6.7,7.4,19.24);
    }
    if(Zona==TEXT("pulmonar")){
        Centro=FVector(1.05,.4,48.01);Ext=FVector(8.38,6.15,5.47);
    }
    if(!Senales.IsValidIndex(Foco))return;
    const auto& D=Senales[Foco];
    const double T=FMath::SmoothStep(0.,1.,Cercania);
    Centro=FMath::Lerp(Centro,D.Centro,T);
    const double Piso=FMath::Max(.57,Ext.GetMax()*.14);
    const FVector E=(D.D*.56).ComponentMax(FVector(Piso));
    Ext=FMath::Lerp(Ext,E,T);
}


void FAstraReferencias3D::Pintar(FAstraPintor& P,FAstraPerspectiva& D,double L,double Fin){
    if(D.Pos<.80||Senales.IsEmpty())return;
    const bool Interactivo=!P.A.Grabador&&(!D.Relato||!D.Relato->Ejercicio);
    if(Interactivo){
        if(Amplia)P.Boton(23.,Fin-68.,175.,37.,TEXT("Volver a la región"),TEXT("ver.region"),true,11);
        else if(!D.Relato)P.Boton(23.,Fin-62.,170.,33.,Nombres?TEXT("Ocultar nombres   N"):TEXT("Ver nombres   N"),TEXT("ver.nombres"),false,10.5);
    }
    if(!Nombres)return;
    // El punto se proyecta con la misma matriz de vista de la malla; no se
    // trata de coordenadas 2D grabadas. El orden de las tarjetas sigue la altura.
    TArray<int32> Iz,Der;
    for(int i=0;i<Senales.Num();++i){
        const auto& Sen=Senales[i];
        if(!Sen.Delante||Sen.En.X<4.||Sen.En.X>L-4.||Sen.En.Y<94.||Sen.En.Y>Fin-20.)continue;
        if(Cercania>.1&&Foco!=i)continue;
        (Sen.En.X<L*.5?Iz:Der).Add(i);
    }
    for(int lado=0;lado<2;++lado){
        auto& Lista=lado==0?Iz:Der;
        if(!Lista.Num())continue;
        Lista.Sort([&](int32 a,int32 b){return Senales[a].En.Y<Senales[b].En.Y;});
        const bool Dr=lado==1;
        const double Inf=Fin-(Dr||!Interactivo||D.Relato?52.:100.);
        const double Sup=FMath::Min(Inf-42.*(Lista.Num()-1),Dr&&Interactivo?302.:218.);
        double Ant=Sup-42.;
        for(int j=0;j<Lista.Num();++j){
            const int32 idx=Lista[j];
            const auto& Sen=Senales[idx];const auto& M=Sen.En;
            const double y=FMath::Clamp(M.Y,Ant+42.,Inf-(Lista.Num()-j-1)*42.);Ant=y;
            const double An=FMath::Clamp(P.Mide(Sen.Nombre,11.3,true)+27.,92.,.225*L);
            const double x=Dr?L-An-21.:21.;
            const bool Hover=Interactivo&&P.Cursor.X>=x&&P.Cursor.X<=x+An&&P.Cursor.Y>=y-17&&P.Cursor.Y<=y+17;
            const uint32 Tinte=Sen.Tinte;
            const double Mando=Dr?x:x+An;
            const double J=Mando+(Dr?-15.:15.);
            P.Linea2(M.X,M.Y,J,y,Tinte,1.18,.84f);
            P.Linea2(J,y,Mando,y,Tinte,1.18,.84f);
            P.Caja(M.X-3.5,M.Y-3.5,7.,7.,0x061420);
            P.Caja(M.X-2.4,M.Y-2.4,4.8,4.8,Tinte);
            P.Caja(x,y-17.,An,34.,Hover||idx==Foco?0x1A404A:0x071725,.956f);
            P.Caja(Dr?x+An-2.:x,y-17.,2.,34.,Tinte);
            P.Txt(x+9.,y-9.5,Sen.Nombre,11.3,P.Blanco,true,An-18.,1);
            if(Interactivo)P.Hit(x,y-17.,An,34.,TEXT("ver.punto.")+FString::FromInt(idx));
        }
    }
}