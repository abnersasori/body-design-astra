#include "AstraPantalla.h"
#include "AstraTriplano.h"
#include "AstraRelato.h"

struct FColeccionMpr {
    using FP=FAstraTriplano::FP;
    struct FEtapa {
        FP I{},A{},B{};
        double Zoom=1.;
        int32 Ventana=0,Plano=0;
        bool Mascara=true;
    };
    FAstraRelato Voz;
    TArray<FEtapa> Tomas;
    TArray<TPair<FString,FString>> Fuentes;
    FString Titulo;
    static FP Pos(const AstraDatos::FObjeto& P,const TCHAR* Nombre){
        const auto& F=P->GetArrayField(Nombre);
        if(F.Num()!=3)return {-1,-1,-1};
        return {int(F[0]->AsNumber()),int(F[1]->AsNumber()),int(F[2]->AsNumber())};
    }
    bool Cargar(FAstraAtlas& A,const FString& Id){
        using namespace AstraDatos;
        Voz.Nombre=TEXT("corte_")+Id;
        const FString F=TEXT("origenes/")+Voz.Nombre;
        auto J=Leer(F+TEXT(".json"));
        if(!J||Cadena(J,TEXT("pieza"))!=Id||!J->HasField(TEXT("vistas"))||!J->HasField(TEXT("frases")))return false;
        Titulo=Cadena(J,TEXT("titulo"));
        for(auto& G:J->GetArrayField(TEXT("frases")))Voz.Frases.Add(G->AsString());
        for(auto& G:J->GetArrayField(TEXT("inicio")))Voz.Inicio.Add(G->AsNumber());
        for(auto& G:J->GetArrayField(TEXT("vistas"))){
            auto V=G->AsObject();if(!V)return false;
            FEtapa T;T.I=Pos(V,TEXT("xyz"));T.A=Pos(V,TEXT("a"));T.B=Pos(V,TEXT("b"));
            T.Zoom=FMath::Clamp(V->GetNumberField(TEXT("zoom")),1.,12.);
            T.Plano=V->GetIntegerField(TEXT("plano"));T.Ventana=V->GetIntegerField(TEXT("ventana"));T.Mascara=V->GetBoolField(TEXT("mascara"));
            if(T.Plano<0||T.Plano>2||T.Ventana<0||T.Ventana>3)return false;
            Tomas.Add(T);
        }
        for(auto& G:J->GetArrayField(TEXT("fuentes"))){
            auto& V=G->AsArray();
            if(V.Num()==2&&V[1]->AsString().StartsWith(TEXT("https://")))Fuentes.Emplace(V[0]->AsString(),V[1]->AsString());
        }
        Voz.Total=J->GetNumberField(TEXT("duracion")); Voz.Voz=A.Voz;Voz.Frase=-1;
        if(Voz.Frases.Num()!=Tomas.Num()||Tomas.Num()!=Voz.Inicio.Num()||Tomas.Num()==0||Voz.Total<=Voz.Inicio.Last())return false;
        if(!A.Grabador&&!FFileHelper::LoadFileToArray(Voz.PCM,*Ruta(F+TEXT(".pcm"))))return false;
        return A.Grabador||FMath::Abs(Voz.PCM.Num()-44100.*Voz.Total)<2.;
    }
};
void FAstraTriplano::PararVoz(){
    if(Curso){Curso->Voz.Parar();Curso.Reset();}
}
void FAstraTriplano::ActivarVoz(FAstraAtlas& A,int32 Muestra){
    if(!Lecciones.IsValidIndex(Muestra))return;
    auto Pieza=A.TC.PorId.Find(Lecciones[Muestra]);if(!Pieza)return;
    auto Nuevo=MakeShared<FColeccionMpr>();
    if(!Nuevo->Cargar(A,Lecciones[Muestra]))return;
    PararVoz();
    A.TC.Eligir(*Pieza);A.InicioTC=FMath::Max(0,*Pieza-4);Actualizado=UltimoPlano=-1;
    if(!Cargar(A))return;
    for(const auto& R:Nuevo->Tomas)if(!AstraMpr::Valido(Dim,R.I))return;
    Curso=Nuevo;Leer=false;
    Referencia(A,0.);Curso->Voz.Sonar(A);
}

void FAstraTriplano::Referencia(FAstraAtlas& A,double Tiempo){
    if(!Curso)return;
    auto& R=Curso->Voz;
    R.T=FMath::Clamp(Tiempo,0.,R.Total);
    int j=0;
    while(R.Inicio.IsValidIndex(j+1)&&R.Inicio[j+1]<=R.T)++j;
    const auto& T=Curso->Tomas[j];
    if(j!=R.Frase){
        R.Frase=j;Marca[0]=T.A;Marca[1]=T.B;
        Reubicar(T.I,T.Plano);
        A.TC.Ventana=T.Ventana;A.TC.Mascara=T.Mascara;Giro=Elevacion=0.;
    }
    // La lectura sigue el vóxel elegido. El encuadre sí se interpola, en escala logarítmica.
    const double U=j?FMath::SmoothStep(.0,1.15,R.T-R.Inicio[j]):1.;
    const double Z0=j?Curso->Tomas[j-1].Zoom:T.Zoom;
    Transicion=U;GeneralAnt=Z0<=1.001;
    CentroAnt=j?Curso->Tomas[j-1].I:T.I;
    Aumento=FMath::Exp(FMath::Lerp(FMath::Loge(Z0),FMath::Loge(T.Zoom),U));
    Completo=Aumento<=1.001;
    Centro=Completo?FP{Dim.X/2,Dim.Y/2,Dim.Z/2}:T.I;
    if(R.T>=R.Total){R.Pausa=R.Fin=true;R.Parar();}
}
void FAstraTriplano::Saltar(FAstraAtlas& A,int32 Paso){
    if(!Curso)return;
    auto& R=Curso->Voz;
    if(!Paso&&!R.Fin){R.Pausa=!R.Pausa;if(R.Audio.IsValid())R.Audio->SetPaused(R.Pausa);return;}
    int I=Paso==0?0:FMath::Clamp(R.Frase+Paso,0,R.Inicio.Num()-1);
    R.Pausa=R.Fin=false;Referencia(A,R.Inicio[I]+.001);R.Sonar(A);
}
void FAstraTriplano::Hablar(FAstraAtlas& A){
    if(A.Cruce&&A.Cruce->Curso){
        auto& R=A.Cruce->Curso->Voz;R.Voz=!R.Voz;R.Sonar(A);
    }
}
void FAstraTriplano::Avanzar(FAstraAtlas& A,double DT){
    if(!A.Cruce||A.Grabador)return;
    if(A.Panel!=TEXT("tc")){Cerrar(A);return;}
    if(!A.Cruce->Curso)return;
    auto& R=A.Cruce->Curso->Voz;
    if(R.Pausa||R.Fin)return;
    double T=R.T+FMath::Clamp(DT,0.,.25);
    if(R.Audio.IsValid()&&R.Audio->IsPlaying()&&R.Onda.IsValid()){
        const double Lee=(R.PCM.Num()-R.Onda->GetAvailableAudioByteCount())/44100.;
        T=FMath::Clamp(T,Lee-.30,Lee+.24);
    }
    A.Cruce->Referencia(A,T);
}
bool FAstraTriplano::Filmar(FAstraAtlas& A,const FString& Clave,double T){
    if(!Clave.StartsWith(TEXT("corte_")))return false;
    const FString K=Clave.Mid(6);
    if(!A.Cruce){
        if(!A.TC.PorId.Contains(K))return false;
        A.Panel=TEXT("tc");
        A.TC.Eligir(A.TC.PorId.FindRef(K));
        if(!Mostrar(A))return false;
    }
    auto& M=*A.Cruce;
    if(!M.Curso||M.Id!=K)M.ActivarVoz(A,M.Lecciones.IndexOfByKey(K));
    if(!M.Curso||M.Id!=K)return false;
    M.Referencia(A,T);
    double Z=M.Curso->Voz.Inicio[M.Curso->Voz.Frase];
    M.Giro=8.*FMath::Sin((T-Z)*.52);
    return true;
}
void FAstraTriplano::ControlesVoz(FAstraPintor& P){
    const double X=Hoja[0].Recuadro.X+Hoja[0].Recuadro.W+12.;
    const double W=P.W-X-18.,H=P.H-176.,L=X+19.,An=W-38.,Y=137.;
    if(Leer){
        P.Caja(X,Y,W,H,P.Tarjeta);
        P.Txt(L,Y+18,TEXT("APRENDER A LEER UNA TC"),11,P.Menta,true);
        P.Txt(L,Y+48,TEXT("Cinco recorridos"),19,P.Blanco,true,An);
        P.Parrafo(L,Y+94,An,TEXT("Seguí el mismo punto en los cortes y en la pieza. Tocá un corte para explorar por tu cuenta."),12,P.Gris,3);
        const TCHAR* Tema[]={TEXT("Riñón derecho"),TEXT("Lóbulo superior derecho"),TEXT("Corazón"),TEXT("Octava vértebra del tórax"),TEXT("Encéfalo")};
        const TCHAR* Meta[]={TEXT("De una distancia plana a una distancia 3D"),TEXT("Aire, tejido y volumen parcial"),TEXT("Una altura distinta o un latido distinto"),TEXT("Cómo distinguir los grises del hueso"),TEXT("El borde y los datos ausentes")};
        for(int k=0;k<5;++k){
            double F=Y+172.+82*k;
            bool C=k==Eleccion;
            bool V=P.Cursor.X>L&&P.Cursor.X<L+An&&P.Cursor.Y>F&&P.Cursor.Y<F+74.;
            P.Caja(L,F,An,74.,C?0x144043:V?0x264A59:P.Clara);
            P.Caja(L,F,4,74,C?P.Menta:P.Linea);
            P.Txt(L+15.,F+11.,FString::FromInt(k+1)+TEXT("    ")+Tema[k],13,C?P.Menta:P.Blanco,true,An-25.);
            P.Txt(L+15.,F+41.,Meta[k],11,P.Gris,false,An-25.);
            P.Hit(L,F,An,74.,TEXT("mpr.guia.")+FString::FromInt(k));
        }
        P.Parrafo(L,Y+591,An,TEXT("El encéfalo proviene de otro estudio. El cambio de pieza borra las marcas anteriores."),11,P.Gris,3);
        P.Boton(L,Y+H-58.,An,37.,TEXT("‹   Volver a las mediciones"),TEXT("mpr.curso"),false,12,P.Menta);
    }
    if(!Curso)return;
    auto& R=Curso->Voz;
    const double B=P.H-138.,I=18.,U=X-29.;
    P.Caja(I,B,U,99.,P.Tarjeta);
    P.Caja(I,B,U,3.,P.Linea);P.Caja(I,B,U*R.T/R.Total,3.,P.Menta);
    P.Txt(I+14,B+10,FString::Printf(TEXT("%02d / %02d     "),R.Frase+1,R.Frases.Num())+Curso->Titulo,11,P.Menta,true,U-(P.A.Grabador?445.:553.));
    if(!P.A.Grabador){
        double O=X-436.;
        P.Boton(O-112,B+7.,104,28,TEXT("Practicar"),TEXT("reto.abrir"),false,11,P.Oro);
        P.Boton(O,B+7.,40,28,TEXT("‹"),TEXT("mpr.antes"),false,14);
        P.Boton(O+45,B+7.,113,28,R.Fin?TEXT("Repetir"):R.Pausa?TEXT("Continuar"):TEXT("Pausa"),TEXT("mpr.pausa"),true,11);
        P.Boton(O+163,B+7.,40,28,TEXT("›"),TEXT("mpr.despues"),false,14);
        P.Boton(O+208,B+7.,73,28,TEXT("Voz"),TEXT("mpr.voz"),R.Voz,10);
        P.Boton(O+286,B+7.,125,28,TEXT("Explorar solo"),TEXT("mpr.detener"),false,11);
    }else P.Txt(X-165.,B+10.,P.Minutos(R.T)+TEXT("  /  ")+P.Minutos(R.Total),11,P.Gris,false,131.,2);
    if(R.Frases.IsValidIndex(R.Frase))P.Parrafo(I+16.,B+42.,U-32.,R.Frases[R.Frase],14,P.Blanco,2,true);
}
FAstraRelato* AstraVozDeCorte(FAstraAtlas& A){
    if(A.Cruce&&A.Cruce->Curso)return &A.Cruce->Curso->Voz;
    return nullptr;
}