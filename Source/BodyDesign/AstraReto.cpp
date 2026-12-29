#include "AstraReto.h"
#include "AstraProteinas.h"
#include "AstraHematologia.h"
#include "AstraPerspectiva.h"
#include "AstraTriplano.h"
#include "HAL/PlatformApplicationMisc.h"

namespace AstraAprender {
static FAstraRelato* Voz(FAstraAtlas& A){
    if(A.Grabador)return nullptr;
    if(A.Proteinas)return A.Proteinas.Get();
    if(A.Vista)return A.Vista->Relato.Get();
    if(A.Cruce)return AstraVozDeCorte(A);
    return nullptr;
}
static void Recordar(FAstraAtlas& A,FAstraReto& E){
    // Solo valores. El ejercicio vive en el relato, de modo que ninguna
    // referencia a ese relato puede quedar capturada por esta devolución.
    if(A.Proteinas){
        const auto& D=*A.Proteinas;
        const auto Valor=D.EstadoManual;
        const FAstraHematologia::FFase HbF=D.SangreViva?D.SangreViva->F:FAstraHematologia::FFase{};
        const double HbT=D.SangreViva?D.SangreViva->Seg:0., HbI=D.SangreViva?D.SangreViva->Instante:0.;
        const bool HbL=D.SangreViva&&D.SangreViva->Libre;
        const double H=D.PH,G=D.Gas,B=D.Bic,R=D.Grado,T=D.Hasta;
        const double Elev=D.Altura,Gi=D.Giro,Z=D.Zoom;
        const bool M=D.Manual,Val=D.Ajuste;
        E.Recuperar=[=](FAstraAtlas& Q){
            if(!Q.Proteinas)return;
            auto& R2=*Q.Proteinas;R2.EstadoManual=Valor;R2.Ajuste=Val;R2.Manual=M;
            R2.PH=H;R2.Gas=G;R2.Bic=B;R2.Grado=R;R2.Hasta=T;
            R2.Altura=Elev;R2.Giro=Gi;R2.Zoom=Z;R2.Actualizada.Reset();
            if(HbL&&R2.SangreViva){
                auto& Hem=*R2.SangreViva;Hem.Libre=true;Hem.Instante=HbI;Hem.F=HbF;Hem.Seg=HbT;Hem.Anterior=R2.Frase;
            }
            R2.Actualizar(Q,0.);
        };
    }else if(A.Cruce){
        const auto& D=*A.Cruce;
        const auto L=D.Punto,M=D.Marca[0],N=D.Marca[1],C=D.Centro;
        const int I=D.Plano,V=A.TC.Ventana;
        const double G=D.Giro,H=D.Elevacion,U=D.Aumento;
        const bool Global=D.Completo,Forma=A.TC.Mascara;
        E.Recuperar=[=](FAstraAtlas& Q){
            if(!Q.Cruce)return;
            auto& D2=*Q.Cruce;D2.Reubicar(L,I);D2.Marca[0]=M;D2.Marca[1]=N;
            Q.TC.Ventana=V;Q.TC.Mascara=Forma;
            D2.Giro=G;D2.Elevacion=H;D2.Aumento=U;D2.Centro=C;D2.Completo=Global;
        };
    }else if(A.Vista){
        const auto& D=*A.Vista;
        const double G=D.Giro,H=D.Elevacion,P=D.Pos,Z=D.Destino,T=D.Tiempo;
        const int M=D.Medida;
        E.Recuperar=[=](FAstraAtlas& Q){
            if(!Q.Vista)return;
            auto& D2=*Q.Vista;
            D2.Giro=G;D2.Elevacion=H;D2.Pos=P;D2.Destino=Z;D2.Tiempo=T;D2.Medida=M;
        };
    }
}
static void Preparar(FAstraAtlas& A,FAstraRelato& R,double T,bool Pausa,bool Fin){
    R.Parar();
    R.Pausa=Pausa;R.Fin=Fin;
    if(A.Proteinas){
        auto& D=*A.Proteinas;
        D.Hasta=0.;D.Reiniciar();D.Reloj=-1.;D.T=FMath::Min(T,D.Total-.001);D.Actualizar(A,0.);
    }else if(A.Vista)AstraFraseDeUbicacion(A,T);
    else if(A.Cruce)A.Cruce->Referencia(A,T);
    R.Sonar(A);
}
static void Ubicar(FAstraAtlas& A,FAstraRelato& R,FAstraReto& E){
    E.Opcion=-1;E.Copiado=false;
    int N=E.Lista[E.Indice]->GetIntegerField(TEXT("n"))-1;
    const double Hasta=R.Inicio.IsValidIndex(N+1)?R.Inicio[N+1]:R.Total;
    double Momento=R.Inicio[N]+.62*(Hasta-R.Inicio[N]);
    Preparar(A,R,Momento,true,false);
}
}
bool FAstraReto::Activo(FAstraAtlas& A){
    auto R=AstraAprender::Voz(A);
    return R&&R->Ejercicio;
}
bool FAstraReto::Orden(FAstraAtlas& A,const FString& Codigo){
    using namespace AstraAprender;
    auto R=Voz(A);
    if(!R)return false;
    if(!R->Ejercicio){
        if(Codigo!=TEXT("reto.abrir"))return false;
        auto IndiceL=AstraDatos::Leer(TEXT("lectura.json"));
        if(!IndiceL||!IndiceL->HasField(R->Nombre))return true;
        auto Nueva=MakeShared<FAstraReto>();
        for(auto& V:IndiceL->GetArrayField(R->Nombre)){
            auto Q=V->AsObject();
            if(!Q||!R->Inicio.IsValidIndex(Q->GetIntegerField(TEXT("n"))-1))continue;
            if(Q->GetArrayField(TEXT("opciones")).Num()!=3)continue;
            Nueva->Lista.Add(Q);
        }
        if(Nueva->Lista.IsEmpty())return true;
        Recordar(A,*Nueva);
        Nueva->Segundo=R->T;Nueva->Pausa=R->Pausa;Nueva->Fin=R->Fin;R->Ejercicio=Nueva;
        Ubicar(A,*R,*Nueva);return true;
    }
    auto E=R->Ejercicio;
    if(Codigo==TEXT("reto.volver")||Codigo==TEXT("atras")){
        R->Ejercicio.Reset();
        Preparar(A,*R,E->Segundo,E->Pausa,E->Fin);
        if(E->Recuperar)E->Recuperar(A);
        return true;
    }
    if(Codigo==TEXT("reto.siguiente")){E->Indice=(E->Indice+1)%E->Lista.Num();Ubicar(A,*R,*E);return true;}
    if(Codigo==TEXT("reto.ver")){
        const double T0=R->Inicio[E->Lista[E->Indice]->GetIntegerField(TEXT("n"))-1];
        R->Ejercicio.Reset();Preparar(A,*R,T0,false,false);return true;
    }
    if(Codigo==TEXT("reto.copiar")){
        const auto& Fuente=E->Lista[E->Indice]->GetObjectField(TEXT("fuente"));
        FPlatformApplicationMisc::ClipboardCopy(*AstraDatos::Cadena(Fuente,TEXT("url")));
        E->Copiado=true;return true;
    }
    if(Codigo.StartsWith(TEXT("reto.op.")))E->Opcion=FMath::Clamp(FCString::Atoi(*Codigo.Mid(8)),0,2);
    return true;
}
bool FAstraReto::Tecla(FAstraAtlas& A,FKey K){
    if(!Activo(A))return false;
    if(K==EKeys::Escape)Orden(A,TEXT("reto.volver"));
    if(K==EKeys::One)Orden(A,TEXT("reto.op.0"));
    if(K==EKeys::Two)Orden(A,TEXT("reto.op.1"));
    if(K==EKeys::Three)Orden(A,TEXT("reto.op.2"));
    if(K==EKeys::Enter)Orden(A,TEXT("reto.ver"));
    return true;
}
bool FAstraReto::Pulsar(FAstraAtlas& A,FVector2D M){
    if(!Activo(A))return false;
    for(int i=A.Areas.Num()-1;i>=0;--i){
        auto& Zona=A.Areas[i];if(!Zona.Codigo.StartsWith(TEXT("reto.")))continue;
        const auto& R=Zona.Caja;
        if(M.X>=R.Left&&M.X<=R.Right&&M.Y>=R.Top&&M.Y<=R.Bottom){
            Orden(A,Zona.Codigo);break;
        }
    }
    return true;
}

void FAstraReto::Ver(FAstraPintor& P){
    using namespace AstraDatos;
    auto& A=P.A;auto R=AstraAprender::Voz(A);
    if(!R||!R->Ejercicio)return;
    const auto& E=*R->Ejercicio;const auto& Q=E.Lista[E.Indice];
    const int Buena=Q->GetIntegerField(TEXT("correcta"));bool Dada=E.Opcion>=0;
    const bool Graf=A.Vista&&A.Vista->Comparando;
    const double X=Graf?P.W-FMath::Clamp(.31*P.W,428.,560.):A.Proteinas?A.Proteinas->Panel.X-16.:A.Vista?AstraPerspectiva::Margen(P.W):A.Cruce->Hoja[0].Recuadro.X+A.Cruce->Hoja[0].Recuadro.W+9.;
    const double W=P.W-X,Y=76.,H=P.H-99.,L=X+25.,An=W-50.;
    // Apartar la explicación y las barras de reproducción. La esquina inferior
    // de una imagen nunca queda cubierta por una fracción de su propio subtítulo.
    P.A.Areas.Reset();
    const double Suelo=A.Proteinas?A.Proteinas->Lienzo.Y+A.Proteinas->Lienzo.H:
        A.Cruce?P.H-139.:Graf?P.H-120.:P.H-263.;
    const double Techo=A.Cruce?137.:A.Proteinas?64.:Graf?77.:91.;
    P.Caja(0,0,P.W,Techo,P.Fondo);
    P.Txt(26.,16.,TEXT("ANATOMY   /   ASTRA     ·     PRÁCTICA"),12.,P.Menta,true,368.);
    P.Txt(419.,16.,Graf?TEXT("Comparar escenarios"):A.Cruce?TEXT("Tomografía    /    Tres planos"):
         A.Proteinas?TEXT("Laboratorio"):TEXT("Anatomía regional"),12.,P.Gris,true,X-445.);
    if(A.Cruce)P.Txt(26.,76.,P.A.TC.Lista[P.A.TC.Activo].Nombre,20,P.Blanco,true,X-68.);
    if(A.Vista&&!Graf)P.Txt(26.,47.,Cadena(A.Vista->Ficha,TEXT("nombre")),18.,P.Blanco,true,X-68.);
    P.Caja(0,Suelo,X,P.H-Suelo,P.Fondo);
    P.Caja(26.,Suelo+11.,X-53.,1.,P.Linea);
    P.Txt(26.,Suelo+30.,TEXT("IMAGEN EN PAUSA"),11.4,P.Menta,true,X-64.);
    P.Parrafo(26.,Suelo+58.,X-70.,Dada?TEXT("Elegí otra opción para comparar. Al cerrar la práctica volvés a tu punto de partida."):
         TEXT("Buscá la pista en la imagen. Si querés oír la explicación, elegí «Escuchar este paso»."),13,P.Gris,2);
    P.Caja(X-9.,Y,9.,H,0x050E16,.88f);P.Caja(X,Y,W,H,0x0F2030);P.Caja(X,Y,3.,H,P.Menta);
    P.Txt(L,Y+19,FString::Printf(TEXT("LECTURA    /    %02d DE %02d    ·    PASO %02d"),E.Indice+1,E.Lista.Num(),Q->GetIntegerField(TEXT("n"))),11,P.Menta,true,An-112.);
    P.Boton(X+W-131.,Y+12.,106.,32.,TEXT("Cerrar   Esc"),TEXT("reto.volver"),false,10.7);
    P.Parrafo(L,Y+66.,An,Cadena(Q,TEXT("pregunta")),14.1,P.Blanco,5,false,true);
    const auto& Opciones=Q->GetArrayField(TEXT("opciones"));
    for(int i=0;i<3;++i){
        const double y=Y+211.+60.*i;
        bool Elegida=i==E.Opcion;
        bool Hover=P.Cursor.X>=L&&P.Cursor.X<=L+An&&P.Cursor.Y>=y&&P.Cursor.Y<=y+52.;
        const uint32 Color=Dada&&i==Buena?P.Menta:Elegida?P.Rojo:P.Gris;
        P.Caja(L,y,An,52.,Dada&&i==Buena?0x163C3C:Elegida?0x402631:Hover?0x2B4455:0x192F41);
        P.Caja(L,y,3.,52.,Color);
        P.Txt(L+12.,y+15.,FString::FromInt(i+1),13,Color,true,25.);
        P.Txt(L+39.,y+15.,Opciones[i]->AsString(),12.8,Color,Elegida||i==Buena&&Dada,An-50.);
        P.Hit(L,y,An,52.,FString(TEXT("reto.op."))+FString::FromInt(i));
    }
    if(Dada){
        const bool Bien=E.Opcion==Buena;
        P.Txt(L,Y+413.,Bien?TEXT("Correcto"):TEXT("Revisá la opción ")+FString::FromInt(Buena+1),14.,Bien?P.Menta:P.Oro,true,An);
        P.Parrafo(L,Y+454.,An,Cadena(Q,TEXT("explicacion")),12.5,P.Gris,7);
        const auto& F=Q->GetObjectField(TEXT("fuente"));
        P.Parrafo(L,Y+H-164.,An,Cadena(F,TEXT("titulo")),11,P.Azul,2);
        P.Boton(L,Y+H-111.,An,31.,E.Copiado?TEXT("Enlace copiado"):TEXT("Copiar enlace de la lectura"),TEXT("reto.copiar"),false,10.8,P.Azul);
    }else{
        P.Parrafo(L,Y+423.,An,TEXT("Mirá la vista que quedó en pausa. Elegí una respuesta para ver el razonamiento y la fuente."),13,P.Gris,4);
        P.Txt(L,Y+H-130.,TEXT("También podés responder con 1, 2 o 3."),11,P.Menta,false,An);
    }
    const double B=E.Lista.Num()>1?An*.49:An;
    P.Boton(L,Y+H-59.,B,39.,TEXT("Escuchar este paso"),TEXT("reto.ver"),true,11.4);
    if(E.Lista.Num()>1)P.Boton(L+An-B,Y+H-59.,B,39.,E.Indice+1==E.Lista.Num()?TEXT("Volver a la primera"):TEXT("Otra pregunta"),TEXT("reto.siguiente"),false,11.4);
}