#include "AstraProteinas.h"
#include "AstraHematologia.h"
#include "AstraPepsina.h"
#include "AstraBohr.h"
#include "AstraBicarbonato.h"
#include "AstraTaller.h"
#include "AstraPerspectiva.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "AudioDevice.h"

namespace AstraLecturaMolecular {
using J=AstraDatos::FObjeto;
static double Val(const J& O,const TCHAR* K,double Def=0.){
    double D=0.;return O&&O->TryGetNumberField(K,D)?D:Def;
}
static bool Permitido(const FString& C){
    return C==TEXT("estructura")||C==TEXT("bohr")||C==TEXT("colageno")||C==TEXT("bomba")||C==TEXT("bicarbonato")||C==TEXT("escucha")||C==TEXT("falciforme")||C==TEXT("pepsina");
}
static FString Codigo(const FString& K){
    if(K==TEXT("pepsina")||K==TEXT("pepsina humana"))return TEXT("pepsina");
    if(K==TEXT("falciforme")||K==TEXT("hemoglobina s")||K==TEXT("drepanocitosis")||K==TEXT("hbs")||K==TEXT("eritrocito 3d"))return TEXT("falciforme");
    if(K==TEXT("proteinas")||K==TEXT("estructura proteica")||K==TEXT("hemoglobina 3d")||K==TEXT("plegamiento 3d"))return TEXT("estructura");
    if(K==TEXT("efecto bohr")||K==TEXT("bohr")||K==TEXT("curva de saturacion"))return TEXT("bohr");
    if(K==TEXT("desnaturalizacion")||K==TEXT("colageno")||K==TEXT("triple helice"))return TEXT("colageno");
    if(K==TEXT("bomba gastrica")||K==TEXT("bomba de protones")||K==TEXT("vonoprazan")||K==TEXT("omeprazol 3d"))return TEXT("bomba");
    if(K==TEXT("regular ph")||K==TEXT("ph arterial")||K==TEXT("ph y bicarbonato")||K==TEXT("bicarbonato arterial"))return TEXT("bicarbonato");
    if(K==TEXT("escuchar pulmon")||K==TEXT("auscultacion real")||K==TEXT("estetoscopio real")||K==TEXT("sonidos respiratorios"))return TEXT("escucha");
    return TEXT("");
}
}
FString FAstraProteinas::Contexto(const FString& K){
    if(K==TEXT("p_oido")||K==TEXT("p_clinica")||K.Contains(TEXT("p_bronquio"))||K.Contains(TEXT("p_asma")))return TEXT("escucha");
    if(K==TEXT("v_linfa_asplenia")||K==TEXT("fx_v_linfa_asplenia"))return TEXT("falciforme");
    if(K.Contains(TEXT("r_acid"))||K.Contains(TEXT("r_balance"))||K==TEXT("p_equilibrio"))return TEXT("bicarbonato");
    if(K.Contains(TEXT("n_piel"))||K.Contains(TEXT("quemadura")))return TEXT("colageno");
    if(K.Contains(TEXT("digestivo"))||K.Contains(TEXT("reflujo")))return TEXT("bomba");
    if(K.StartsWith(TEXT("m_"))||K.StartsWith(TEXT("fx_m_")))return TEXT("bohr");
    return TEXT("estructura");
}
bool FAstraProteinas::Cargar(const FString& Clave){
    using namespace AstraDatos;
    if(!AstraLecturaMolecular::Permitido(Clave))return false;
    Curso=Clave;Nombre=TEXT("proteina_")+Curso;
    const FString S=TEXT("origenes/")+Nombre;
    J O=Leer(S+TEXT(".json"));
    if(!O||!O->HasField(TEXT("vistas"))||!O->HasField(TEXT("fuentes")))return false;
    Capitulo=Cadena(O,TEXT("capitulo"));Titulo=Cadena(O,TEXT("titulo"));
    const auto& V=O->GetArrayField(TEXT("vistas"));
    const auto& F=O->GetArrayField(TEXT("frases"));
    const auto& I=O->GetArrayField(TEXT("inicio"));
    if(F.IsEmpty()||V.Num()!=F.Num()||I.Num()!=F.Num())return false;
    Total=AstraLecturaMolecular::Val(O,TEXT("duracion"));
    if(Total<1.||AstraLecturaMolecular::Val(O,TEXT("hz"))!=22050.)return false;
    if(!FFileHelper::LoadFileToArray(PCM,*Ruta(S+TEXT(".pcm")))||FMath::Abs(PCM.Num()-Total*44100.)>1.)return false;
    for(const auto& Q:O->GetArrayField(TEXT("fuentes"))){
        const auto& R=Q->AsArray();if(R.Num()!=2)return false;
        Fuentes.Add(R[0]->AsString());Enlaces.Add(R[1]->AsString());
    }
    if(Curso==TEXT("estructura")&&!LeerModelos(TEXT("bohr")))return false;
    if(Curso==TEXT("bomba")&&!LeerModelos(TEXT("bomba")))return false;
    if(Curso==TEXT("colageno")){
        Conexion=Leer(TEXT("proteinas/colageno.json"));
        if(!Conexion||!LeerModelos(TEXT("triple")))return false;
    }
    if(Curso==TEXT("escucha")){
        AudioDatos=Leer(TEXT("proteinas/escucha.json"));if(!AudioDatos)return false;
    }
    for(int n=0;n<V.Num();++n){
        J D=V[n]->AsObject();if(!D)return false;
        FMuestra E;E.Datos=D;E.Id=Cadena(D,TEXT("id"));
        E.Estado=Cadena(D,TEXT("estado"));E.Modo=Cadena(D,TEXT("modo"));
        E.Etiqueta=Cadena(D,TEXT("nombre"));E.Ref=int(AstraLecturaMolecular::Val(D,TEXT("ref")));
        E.PH=AstraLecturaMolecular::Val(D,TEXT("ph"),7.24);E.Bic=AstraLecturaMolecular::Val(D,TEXT("hco3"),24.);
        E.Gas=AstraLecturaMolecular::Val(D,Curso==TEXT("bicarbonato")?TEXT("paco2"):TEXT("po2"),40.);
        if(!Fuentes.IsValidIndex(E.Ref)||E.Id.IsEmpty())return false;
        if(E.Estado.Len()){
            const auto* Modelo3=Estados.Find(E.Estado);if(!Modelo3)return false;
            const FFoco* Pos=Modelo3->Focos.Find(E.Id);if(!Pos)return false;
            E.F=*Pos;
        }
        const double Ti=I[n]->AsNumber();if(Ti>=Total||Ti<0.||(n&&Ti<=Inicio.Last()))return false;
        Etapas.Add(MoveTemp(E));Inicio.Add(Ti);Frases.Add(F[n]->AsString());
    }
    if(Curso==TEXT("falciforme")){
        SangreViva=MakeShared<FAstraHematologia>();
        if(!SangreViva->Leer(*this,O))return false;
    }
    return true;
}
bool FAstraProteinas::Abrir(FAstraAtlas& A,FString Clave){
    if(A.Cruce||A.MesaRA||!A.Capitulos.IsValidIndex(A.Actual))return false;
    if(Clave.IsEmpty())Clave=Contexto(A.Cap().Id);
    auto D=MakeShared<FAstraProteinas>();
    if(!D->Cargar(Clave)){
        UE_LOG(LogTemp,Warning,TEXT("ASTRA El recorrido %s no está completo"),*Clave);
        return false;
    }
    if(A.Panel==TEXT("buscar")){A.Consulta.Reset();A.Tocar(TEXT("atras"));}
    if(A.Panel.Len()&&!A.Vista)return false;
    if(A.Taller&&!A.Vista)AstraTaller::Cerrar(A);
    if(A.Proteinas)Cerrar(A,false);
    D->MallaAnterior=!A.Malla.IsValid()||A.Malla->IsVisible();
    A.Arrastre=false;A.Proteinas=D;A.UltimaCapa={-4};
    if(A.Vista){
        if(A.Vista->Relato&&A.Vista->Relato->Audio.IsValid())A.Vista->Relato->Audio->SetPaused(true);
    }else A.PararVoz();
    A.RelojSonoro=-1.;
    D->Voz=A.Voz;D->Sonar(A);D->Actualizar(A,0.);
    return true;
}
void FAstraProteinas::Cerrar(FAstraAtlas& A,bool Continuar){
    if(!A.Proteinas)return;
    A.Proteinas->Parar();
    if(A.Malla.IsValid())A.Malla->SetVisibility(A.Proteinas->MallaAnterior);
    A.Proteinas.Reset();A.UltimaCapa.Reset();A.UltimaCapa.Add(-3);
    A.RelojSonoro=-1.;A.Arrastre=false;
    if(A.Vista){
        A.Vista->Periodo=-1;
        if(A.Vista->Preparado&&A.Malla.IsValid())A.Malla->SetVisibility(false);
        if(Continuar&&A.Vista->Relato&&A.Vista->Relato->Audio.IsValid()&&!A.Vista->Relato->Pausa)A.Vista->Relato->Audio->SetPaused(false);
    }else if(Continuar)A.IniciarVoz();
}
bool FAstraProteinas::Comando(FAstraAtlas& A,const FString& K){
    FString NombreCurso=AstraLecturaMolecular::Codigo(K);
    if(!A.Grabador&&(K==TEXT("pepstatina")||K==TEXT("actividad de la pepsina")||K==TEXT("1psn")||K==TEXT("1pso")||K==TEXT("lipasa gastrica")||K==TEXT("1hlg")||K==TEXT("carga y ph"))){
        if(!A.InicioListo)A.Ver(0);
        if(!Abrir(A,TEXT("pepsina")))return false;
        auto& D=*A.Proteinas;
        const FString Marca=K==TEXT("1psn")?TEXT("identidad"):K==TEXT("actividad de la pepsina")?TEXT("otra"):
            K==TEXT("lipasa gastrica")||K==TEXT("1hlg")?TEXT("lipasa"):K==TEXT("carga y ph")?TEXT("cambio"):TEXT("inhibidor");
        for(int i=0;i<D.Etapas.Num();i++)if(D.Etapas[i].Id==Marca){D.Posicionar(A,D.Inicio[i]);break;}
        return true;
    }
    if(!A.Grabador&&(K==TEXT("ensayo hidroxiurea")||K==TEXT("ensayo msh")||K==TEXT("sindrome toracico agudo")||K==TEXT("celulas f")||K==TEXT("intervalo msh"))){
        if(!A.InicioListo)A.Ver(0);
        if(!Abrir(A,TEXT("falciforme")))return false;
        const int PanelMSH=K==TEXT("celulas f")?1:K==TEXT("sindrome toracico agudo")?3:K==TEXT("intervalo msh")?4:2;
        auto& D=*A.Proteinas;
        const FString InicioMSH=PanelMSH==1?TEXT("gamma"):TEXT("cuartiles");
        for(int i=0;i<D.Etapas.Num();i++)if(D.Etapas[i].Id==InicioMSH){
            D.Posicionar(A,D.Inicio[i],false);
            return D.SangreViva&&D.SangreViva->Orden(D,A,FString(TEXT("hb.msh."))+FString::FromInt(PanelMSH),0.);
        }
        return false;
    }
    if(!A.Grabador&&(K==TEXT("hidroxiurea")||K==TEXT("densidad electronica")||K==TEXT("hplc")||K==TEXT("2hbs")||K==TEXT("frotis")||K==TEXT("crisis falciforme"))){
        if(!A.InicioListo)A.Ver(0);
        if(!Abrir(A,TEXT("falciforme")))return false;
        const FString Marca=K==TEXT("hidroxiurea")?TEXT("medula"):K==TEXT("hplc")?TEXT("hplc"):K==TEXT("densidad electronica")?TEXT("densidad"):
            K==TEXT("frotis")?TEXT("frotis"):K==TEXT("2hbs")?TEXT("helices"):TEXT("venula");
        auto& D=*A.Proteinas;
        for(int i=0;i<D.Etapas.Num();i++)if(D.Etapas[i].Id==Marca){D.Posicionar(A,D.Inicio[i]);break;}
        return true;
    }
    if(!A.Grabador&&(K==TEXT("antiacido")||K==TEXT("antiacidos")||K==TEXT("impedancia")||K==TEXT("impedancia esofagica")||K==TEXT("estudio vela"))){
        if(!A.InicioListo)A.Ver(0);
        if(!Abrir(A,TEXT("bomba")))return false;
        auto& D=*A.Proteinas;
        const FString Objetivo=K.StartsWith(TEXT("anti"))?TEXT("retorno"):K.StartsWith(TEXT("estudio"))?TEXT("vela"):TEXT("cateter");
        for(int i=0;i<D.Etapas.Num();++i)if(D.Etapas[i].Id==Objetivo){D.Posicionar(A,D.Inicio[i]);break;}
        return true;
    }
    if(NombreCurso.IsEmpty()||A.Grabador)return false;
    if(!A.InicioListo)A.Ver(0);
    return Abrir(A,NombreCurso);
}
bool FAstraProteinas::Filmar(FAstraAtlas& A,const FString& Clave,double Tiempo){
    if(!A.Proteinas||A.Proteinas->Nombre!=Clave){
        if(!Clave.StartsWith(TEXT("proteina_"))||!Abrir(A,Clave.Mid(9)))return false;
    }
    A.Proteinas->T=FMath::Clamp(Tiempo,0.,A.Proteinas->Total-.001);
    A.Proteinas->Actualizar(A,0.);
    return true;
}

void FAstraProteinas::Reiniciar(){
    Zoom=1.;Giro=0.;Altura=0.;Grado=-1.;EstadoManual.Reset();
    Ajuste=false;Manual=false;Anterior=-1;Actualizada.Reset();Aviso.Reset();
}
void FAstraProteinas::Pausar(bool Q){
    Pausa=Q;Reloj=-1.;if(Audio.IsValid())Audio->SetPaused(Q);
}
void FAstraProteinas::Posicionar(FAstraAtlas& A,double Tiempo,bool Reproducir){
    T=FMath::Clamp(Tiempo,0.,Total-.01);
    Hasta=0.;Pausa=!Reproducir;Fin=false;Fuente=false;Reiniciar();Reloj=-1.;
    Sonar(A);Actualizar(A,0.);
}
void FAstraProteinas::Girar(FVector2D Delta){
    if(!Es3D()||Fuente)return;
    Giro=FMath::Fmod(Giro-.32*Delta.X,360.);Altura=FMath::Clamp(Altura+.3*Delta.Y,-84.,84.);
    Manual=true;
}
void FAstraProteinas::Acercar(double Signo){
    if(Fuente||!Es3D())return;
    Zoom=FMath::Clamp(Zoom*FMath::Pow(1.13,Signo),.58,3.4);Manual=true;
}
void FAstraProteinas::Tecla(FAstraAtlas& A,FKey K){
    if(!A.Proteinas)return;
    FString C;
    if(K==EKeys::Escape||K==EKeys::P)C=A.Proteinas->Fuente?TEXT("fuente"):TEXT("fin");
    else if(K==EKeys::SpaceBar)C=TEXT("pausa");
    else if(K==EKeys::Right)C=TEXT("mas");
    else if(K==EKeys::Left)C=TEXT("menos");
    else if(K==EKeys::Home)C=TEXT("inicio");
    else if(K==EKeys::R)C=TEXT("repetir");
    else if(K==EKeys::V)C=TEXT("voz");
    else if(K==EKeys::F)C=TEXT("fuente");
    else if(K==EKeys::Zero)C=TEXT("restaurar");
    if(C.Len())Orden(A,TEXT("pr.")+C,0.);
}
bool FAstraProteinas::Orden(FAstraAtlas& A,const FString& Codigo,double Frac){
    if(!A.Proteinas&&!Codigo.StartsWith(TEXT("pr.")))return false;
    if(Codigo==TEXT("pr.abrir"))return Abrir(A,TEXT(""));
    if(Codigo.StartsWith(TEXT("pr.ver.")))return Abrir(A,Codigo.Mid(7));
    if(!A.Proteinas)return false;
    auto Ptr=A.Proteinas;auto& D=*Ptr;
    const FString O=Codigo.Mid(3);
    if(O==TEXT("fin")||Codigo==TEXT("atras")){
        if(D.Fuente)return Orden(A,TEXT("pr.fuente"),0.);
        Cerrar(A);return true;
    }
    if(O==TEXT("fuente")){
        if(!D.Fuente){D.Retomar=!D.Pausa&&!D.Fin;D.Pausar(true);}
        else if(D.Retomar)D.Pausar(false);
        D.Fuente=!D.Fuente;D.Aviso.Reset();return true;
    }
    if(O==TEXT("copiar")){
        FPlatformApplicationMisc::ClipboardCopy(*D.Enlaces[D.Referencia()]);
        D.Aviso=TEXT("Enlace copiado");return true;
    }
    if(D.Fuente)return true;
    if(D.Curso==TEXT("pepsina")&&FAstraPepsina::Orden(D,A,O,Frac))return true;
    if(D.SangreViva&&D.SangreViva->Orden(D,A,O,Frac))return true;
    if(O==TEXT("oir")&&D.Curso==TEXT("escucha")){
        for(const auto& K:D.Etapas){
            double X=0.,Y=0.;
            if(K.Id==D.PasoActual().Id&&K.Datos->TryGetNumberField(TEXT("audioInicio"),X)&&K.Datos->TryGetNumberField(TEXT("audioFin"),Y)){
                D.Voz=true;D.Posicionar(A,X);D.Hasta=Y+.07;return true;
            }
        }
    }
    if(O==TEXT("pausa")){
        if(D.Fin)D.Posicionar(A,0.);
        else if(D.Pausa&&D.Ajuste){D.Posicionar(A,D.Inicio[D.Frase]);return true;}
        else D.Pausar(!D.Pausa);
    }else if(O==TEXT("tiempo"))D.Posicionar(A,Frac*D.Total,!D.Pausa||D.Fin);
    else if(O==TEXT("voz")){D.Voz=!D.Voz;D.Reloj=-1.;D.Sonar(A);}
    else if(O==TEXT("inicio"))D.Posicionar(A,0.);
    else if(O==TEXT("restaurar"))D.Reiniciar();
    else if(O==TEXT("repetir")||O==TEXT("mas")||O==TEXT("menos")||O.StartsWith(TEXT("ir."))){
        const int N=O.StartsWith(TEXT("ir."))?FCString::Atoi(*O.Mid(3)):D.Frase+(O==TEXT("menos")?-1:O==TEXT("mas")?1:0);
        const int L=FMath::Clamp(N,0,D.Inicio.Num()-1);
        D.Posicionar(A,D.Inicio[L]);
    }else if(O==TEXT("girar"))return true;
    else if(O==TEXT("alejar")||O==TEXT("acercar"))D.Acercar(O==TEXT("alejar")?-1.:1.);
    else if(O==TEXT("oxi")||O==TEXT("desoxi")){
        if(D.Curso==TEXT("estructura")){
            D.Pausar(true);D.Ajuste=true;D.EstadoManual=O;D.Actualizada.Reset();
        }
    }else if(O.StartsWith(TEXT("valor."))){
        D.Pausar(true);D.Ajuste=true;
        double U=FMath::Clamp(Frac,0.,1.);
        if(O==TEXT("valor.ph"))D.PH=FMath::RoundToDouble(704.+40.*U)*.01;
        if(O==TEXT("valor.gas"))D.Gas=FMath::RoundToDouble(U*1200.)*.1;
        if(O==TEXT("valor.bic"))D.Bic=FMath::RoundToDouble(160.+160.*U)*.1;
        if(O==TEXT("valor.co2"))D.Gas=FMath::RoundToDouble(280.+260.*U)*.1;
        if(O==TEXT("valor.orden"))D.Grado=U;
        if(O==TEXT("valor.moles"))D.Grado=FMath::RoundToDouble(3.*U)/3.;
        if(O==TEXT("valor.sonda"))D.Grado=U;
        if(O==TEXT("valor.acidez"))D.Grado=FMath::RoundToDouble(40.*U)*.025;
    }else if(O==TEXT("clase")){
        const int* K=A.Indice.Find(D.Capitulo);
        if(K){Cerrar(A,false);A.Ver(*K);}
        return true;
    }
    D.Actualizar(A,0.);
    return true;
}
void FAstraProteinas::Disponer(double W,double H){
    const double An=FMath::Clamp(W*.258,390.,452.);
    Lienzo={26.,139.,W-An-68.,H-335.};
    Panel={W-An-25.,139.,An,H-335.};
}
bool FAstraProteinas::Es3D()const {
    if(Curso==TEXT("pepsina"))return FAstraPepsina::TresD(*this);
    if(SangreViva)return SangreViva->TresD(*this);
    const FString& K=PasoActual().Id;
    return Cristal()||K==TEXT("termico")||K==TEXT("alimento")||K==TEXT("pared")||K==TEXT("reflujo")||MedirReflujo();
}
void FAstraProteinas::Actualizar(FAstraAtlas& A,double Dt){
    if(!A.A||Etapas.IsEmpty())return;
    if(!A.Grabador&&!Pausa&&!Fin&&Dt>0.){
        double D=FMath::Min(.35,Dt);
        if(Audio.IsValid()&&Audio->IsPlaying()&&Onda.IsValid()){
            if(auto* AD=A.A->GetWorld()->GetAudioDeviceRaw()){
                const double Registro=AD->GetInterpolatedAudioClock();
                if(Reloj>=0.&&Registro>=Reloj)D=FMath::Min(Registro-Reloj,2.);
                Reloj=Registro;
                const double Leido=(PCM.Num()-Onda->GetAvailableAudioByteCount())/44100.;
                if(Leido>T+D+.55)D=FMath::Max(D,Leido-.18-T);
                if(T+D>Leido+.38)D=FMath::Max(0.,Leido+.38-T);
            }
        }
        T+=D;
        if(Hasta>0.&&T>=Hasta){T=Hasta;Hasta=0.;Pausar(true);}
        if(T>=Total-.001){T=Total-.001;Fin=Pausa=true;Parar();}
    }
    int n=0;
    while(n+1<Inicio.Num()&&T>=Inicio[n+1])++n;
    if(Frase!=n){Frase=n;Reiniciar();}
    const auto& E=PasoActual();
    const double InicioN=Inicio[n];
    const double Final=Inicio.IsValidIndex(n+1)?Inicio[n+1]:Total;
    Fase=FMath::Clamp((T-InicioN)/(Final-InicioN),0.,1.);
    Paso=FMath::SmoothStep(0.,1.,(T-InicioN)/FMath::Min(2.4,(Final-InicioN)*.34));
    if(Anterior!=n){PH=E.PH;Gas=E.Gas;Bic=E.Bic;Anterior=n;}
    if(Grado<0.&&!Ajuste&&n>0){
        const auto& Previa=Etapas[n-1];
        if(E.Id==TEXT("curva")&&Previa.Id==E.Id){
            PH=FMath::Lerp(Previa.PH,E.PH,Paso);Gas=FMath::Lerp(Previa.Gas,E.Gas,Paso);
        }
        if(Curso==TEXT("bicarbonato")){
            Bic=FMath::Lerp(Previa.Bic,E.Bic,Paso);Gas=FMath::Lerp(Previa.Gas,E.Gas,Paso);
        }
    }
    int X=0,Y=0;
    if(auto* PC=A.A->GetWorld()->GetFirstPlayerController())PC->GetViewportSize(X,Y);
    if(X>0&&Y>0){
        const double S=FMath::Min(X/1480.,Y/900.);
        A.Ancho=X/S;A.Alto=Y/S;
    }
    Disponer(FMath::Max(A.Ancho,1480.),FMath::Max(A.Alto,900.));
    A.A->Rapidez=0.;A.A->Modo=0;
    Componer(A);
}
FString FAstraProteinas::Num(double V,int N){
    return FString::Printf(TEXT("%.*f"),N,V).Replace(TEXT("."),TEXT(","));
}
// La lectura manual puede apartarse del ejemplo narrado. Mantener juntos
// el valor numérico, la evidencia y el modelo, también con la voz pausada.
int FAstraProteinas::Referencia()const{
    if(Curso==TEXT("pepsina"))return FAstraPepsina::Referencia(*this);
    if(SangreViva)return SangreViva->Referencia(*this);
    const int R=PasoActual().Ref;
    if(!Ajuste)return R;
    const int Elegida=Curso==TEXT("estructura")?(Modelo()==TEXT("oxi")?2:1):
        Curso==TEXT("bohr")?6:Curso==TEXT("bicarbonato")?0:PasoActual().Id==TEXT("escala")?9:R;
    return Fuentes.IsValidIndex(Elegida)?Elegida:R;
}
FString FAstraProteinas::Explicacion()const{
    if(Curso==TEXT("pepsina"))return FAstraPepsina::Explicar(*this);
    if(SangreViva)return SangreViva->Explicar(*this);
    if(!Ajuste)return Frases[Frase];
    const auto& K=PasoActual();
    if(Curso==TEXT("estructura")){
        const bool Ox=Modelo()==TEXT("oxi");
        const FString S=Ox?TEXT("2DN1 con oxígeno. "):TEXT("2DN2 sin oxígeno. ");
        if(K.Id==TEXT("bohr_B"))return S+TEXT("Entre el nitrógeno de la histidina 146 y el oxígeno del aspartato 94 hay ")+Num(Medida.Distancia)+TEXT(" Å. Alterná los cristales y compará este mismo par.");
        if(K.Id==TEXT("hemo_B")){
            if(K.Modo==TEXT("plano"))return S+TEXT("El hierro se sitúa a ")+Num(Estados.FindChecked(Modelo()).Altura,3)+TEXT(" Å del plano de los cuatro nitrógenos. El signo indica el lado del plano.");
            return S+(Ox?TEXT("Del hierro al primer átomo del oxígeno unido hay "):TEXT("Del hierro al nitrógeno de la histidina 92 hay "))+Num(Medida.Distancia)+TEXT(" Å. En los dos cristales cambia el par que se destaca.");
        }
        return S+TEXT("Las cuatro cadenas rodean sus respectivos grupos hemo. Al alternar se muestran dos modelos obtenidos por separado.");
    }
    if(Curso==TEXT("bohr"))return TEXT("Con pH intracelular de ")+Num(PH)+TEXT(" y una presión de oxígeno de ")+Num(Gas,1)+TEXT(" mmHg, el modelo estima una saturación de ")+Num(AstraBohr::Saturacion(Gas,PH))+TEXT(" %.");
    if(Curso==TEXT("bicarbonato"))return TEXT("Con ")+Num(Gas,1)+TEXT(" mmHg de dióxido de carbono y ")+Num(Bic,1)+TEXT(" mmol/L de bicarbonato, la relación química da un pH de ")+Num(AstraBicarbonato::PH(Gas,Bic))+TEXT(" a 37 °C.");
    if(K.Id==TEXT("escala"))return TEXT("Tu punto corresponde a pH ")+Num(4.*Grado,1)+TEXT(". La actividad de los iones hidrógeno es ")+Num(FMath::Pow(10.,3.-4.*Grado))+TEXT(" veces la actividad a pH 3.");
    if(K.Id==TEXT("balance"))return TEXT("Con ")+FString::FromInt(Carbonatos())+TEXT(" de las tres unidades de carbonato consumidas, quedan ")+FString::FromInt(8-2*Carbonatos())+TEXT(" de los ocho protones iniciales. Este recuento no mide el pH.");
    if(Sonda())return TEXT("La línea vertical indica el instante elegido. Seguí el líquido por los tres pares de anillos y comprobá qué señal cambia primero.");
    if(K.Id==TEXT("termico"))return TEXT("Mové el control para comparar el orden de las tres cadenas. El recorrido del control es ilustrativo y no representa una temperatura.");
    return Frases[Frase];
}