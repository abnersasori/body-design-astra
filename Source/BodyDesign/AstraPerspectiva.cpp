#include "AstraPerspectiva.h"
#include "AstraLibroFocal.h"
#include "AstraParalelos.h"
#include "AstraTriplano.h"
#include "AstraReferencias3D.h"
#include "AstraAntebrazo.h"
#include "AstraProteinas.h"
#include "AstraPaseos.h"
#include "AstraPantalla.h"
#include "AstraTaller.h"
#include "AstraRealidad.h"
#include "Circulacion.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "ImageUtils.h"

void FAstraEncuadre::Preparar(const FString& Nombre){
    if(Archivo==Nombre&&Textura.IsValid())return;
    Textura.Reset();Brocha.SetResourceObject(nullptr);Archivo=Nombre;
    if(Nombre.IsEmpty()||Nombre!=FPaths::GetCleanFilename(Nombre)||!Nombre.EndsWith(TEXT(".jpg")))return;
    TArray<uint8> Tmp;
    if(FFileHelper::LoadFileToArray(Tmp,*AstraDatos::Ruta(TEXT("origenes/")+Nombre))){
        Textura.Reset(FImageUtils::ImportBufferAsTexture2D(Tmp));
        if(Textura.IsValid()){
            Brocha.SetResourceObject(Textura.Get());Brocha.DrawAs=ESlateBrushDrawType::Image;
        }
    }
}
void FAstraEncuadre::Pintar(FAstraPintor& P,double X,double Y,double An,double Al){
    P.Caja(X,Y,An,Al,0x050B10);
    if(Textura.IsValid())P.Imagen(Brocha,X,Y,An,Al,double(Textura->GetSizeX())/Textura->GetSizeY());
    else P.Txt(X+14,Y+Al*.46,TEXT("Abrir la escena en 3D"),13,P.Gris,false,An-28,1);
}
void FAstraPerspectiva::Detalle(int32 Pag){
    const auto& V=Ficha->GetArrayField(TEXT("escenas"));
    Pagina=FMath::Clamp(Pag,0,V.Num()-1);Plano=V[Pagina]->AsObject();
    Fotos[1].Preparar(AstraDatos::Cadena(Plano,TEXT("imagen")));
}
bool FAstraPerspectiva::Mostrar(FAstraAtlas& A,const FString& Clave,int32 Frase){
    using namespace AstraDatos;
    if(!A.Orientacion)A.Orientacion=Leer(TEXT("origenes.json"));
    if(!A.Orientacion||!A.Orientacion->HasField(TEXT("clases"))||!A.Orientacion->HasField(TEXT("zonas")))return false;
    Clases=A.Orientacion->GetObjectField(TEXT("clases"));Zonas=A.Orientacion->GetObjectField(TEXT("zonas"));
    if(!Clases||!Clases->HasField(Clave)||!Zonas)return false;
    Id=Clave;Ficha=Clases->GetObjectField(Id);
    if(!Ficha||!Zonas->HasField(Cadena(Ficha,TEXT("zona"))))return false;
    Zona=Zonas->GetObjectField(Cadena(Ficha,TEXT("zona")));if(!Zona)return false;
    IdPieza=Zona->GetIntegerField(TEXT("pieza"));
    Solidos.Reset();
    for(auto& I:Zona->GetArrayField(TEXT("ids")))Solidos.Add(int32(I->AsNumber()));
    if(!Solidos.Num()||!Ficha->GetArrayField(TEXT("escenas")).Num())return false;
    FAstraReferencias3D::Cargar(A,*this);
    const auto& Ancla=Ficha->GetObjectField(TEXT("contexto"));
    Fotos[0].Preparar(Cadena(Ancla,TEXT("imagen")));
    int32 Num=0;
    for(const auto& I:Ficha->GetArrayField(TEXT("escenas")))
        if(I->AsObject()->GetIntegerField(TEXT("desde"))<=Frase)++Num;
    Detalle(Num-1);
    return true;
}
namespace AstraPerspectiva {
using Av=FAstraAtlas;
using Oy=FAstraPerspectiva;
using Pz=FAstraPintor;
using namespace AstraDatos;

double Margen(double An){return FMath::Clamp(.54*An,774.,An-689.);}
static void SoltarEscena(Av& A,Oy& D){
    FAstraLibroFocal::Limpiar(A,D);
    if(!D.Preparado)return;
    if(A.Malla.IsValid())A.Malla->SetVisibility(D.CapaPrevia);
    D.Preparado=false;D.Periodo=-1;
    A.UltimaCapa={-4}; // Fuerza la restauración del material y las transparencias de la clase.
}
void Cerrar(Av& A,bool Continuar){
    if(!A.Vista)return;
    AstraPaseos::Cancelar(A);
    Oy& D=*A.Vista;SoltarEscena(A,D);
    if(D.Reanudar&&Continuar&&A.Sonido.IsValid())A.Sonido->SetPaused(false);
    A.RelojSonoro=-1.;A.Arrastre=false;
    A.Vista.Reset();
}
static int32 Seleccion(const Av& A){
    FString K=A.Cap().Id;
    K.RemoveFromStart(TEXT("fx_"));
    for(int i=0;i<AstraContraste::NCasos;++i)if(K==AstraContraste::Caso(i).Capitulo)return i;
    if(K.StartsWith(TEXT("r_")))return 6;
    if(K.StartsWith(TEXT("m_")))return 4;
    if(K.StartsWith(TEXT("v_endocrino")))return 8;
    if(K.StartsWith(TEXT("k_")))return 5;
    if(K.StartsWith(TEXT("c_"))||K.StartsWith(TEXT("eco_")))return 3;
    if(K==TEXT("p_hematie"))return 2;
    if(K==TEXT("p_micro")||K==TEXT("p_saco")||K==TEXT("p_barrera"))return 1;
    return 0;
}
static void Abrir(Av& A,bool Comparar){
    if(A.Grabador||!A.Capitulos.IsValidIndex(A.Actual))return;
    if(!A.Vista){
        auto N=MakeShared<Oy>();
        N->Retomar.Clave=AstraTaller::Posicion(A,N->Retomar.Frase);
        N->Retomar.Seg=A.Tiempo;
        N->Retomar.Pausa=A.Taller?!AstraTaller::EnMarcha(A):A.Panel.Len()?!A.Restaurando:A.Pausa;
        const int32 Actual=N->Retomar.Frase>=0?N->Retomar.Frase:A.E.Frase;
        if(!N->Mostrar(A,N->Retomar.Clave,Actual)){
            A.Estado=TEXT("El índice de ubicación de esta clase no está disponible.");return;
        }
        N->Reanudar=(AstraTaller::EnMarcha(A)||(!A.Taller&&A.Panel.IsEmpty()&&!A.Pausa));
        if(N->Reanudar&&A.Sonido.IsValid())A.Sonido->SetPaused(true);
        A.RelojSonoro=-1.;A.Vista=N;A.Arrastre=false;
        N->Caso=Seleccion(A);
    }
    auto& D=*A.Vista;
    if(Comparar){
        SoltarEscena(A,D);
        if(D.Orden!=D.Caso)D.Ensayo(D.Caso);
    }
    D.Comparando=Comparar;D.Avanza=false;
    if(!Comparar)FAstraLibroFocal::Iniciar(D);
}
bool Comando(Av& A,const FString& K){
    if(FAstraLibroFocal::Comando(A,K))return true;
    const bool EnParalelo=AstraParalelos::EsNombre(K);
    bool C=(EnParalelo||K==TEXT("comparar")||K==TEXT("comparar escenarios")||K==TEXT("experimento de control"));
    if(!C&&K!=TEXT("donde estoy")&&K!=TEXT("donde estoy?")&&K!=TEXT("¿donde estoy?")&&K!=TEXT("mapa de la clase")&&K!=TEXT("ubicame")&&K!=TEXT("ubicar"))return false;
    if(A.Grabador)return false;
    if(!A.InicioListo)A.Ver(0);
    if(A.Panel==TEXT("buscar")){A.Consulta.Reset();A.Tocar(TEXT("atras"));}
    if(A.Proteinas)FAstraProteinas::Cerrar(A,false);
    if(A.Cruce)FAstraTriplano::Cerrar(A);
    Abrir(A,C);
    if(EnParalelo&&A.Vista)return AstraParalelos::Abrir(A,K);
    return A.Vista.IsValid();
}


bool Ir(Av& A,const FString& Clave,int32 Frase,double Segundo,bool Pausa,bool Retorno){
    // Clave puede pertenecer a un botón del propio panel. Conservamos una copia hasta
    // después de liberarlo. Solo se aceptan destinos del índice empaquetado.
    const FString Id=Clave;
    if(!A.Orientacion||!A.Orientacion->HasField(TEXT("clases"))||A.Grabador)return false;
    auto Lista=A.Orientacion->GetObjectField(TEXT("clases"));
    if(!Lista||!Lista->HasField(Id))return false;
    const auto& J=Lista->GetObjectField(Id);
    const FString Base=Cadena(J,TEXT("base")),Panel=Cadena(J,TEXT("panel"));
    int32* I=A.Indice.Find(Base);
    if(!I||!A.Capitulos.IsValidIndex(*I))return false;
    int32 K=*I;
    if(!Panel.IsEmpty()){
        const bool Valido=Panel==TEXT("piezas")||Panel==TEXT("aumentada")||Panel==TEXT("lupa_arbol")||
            Panel==TEXT("lupa_aire")||Panel==TEXT("lupa_renal")||Panel==TEXT("lupa_musculo")||Panel==TEXT("lupa_cardio")||
            Panel==TEXT("lupa_molecula")||Panel==TEXT("aula.publicacion");
        if(!Valido||!Id.StartsWith(TEXT("taller_")))return false;
    }
    if(!Retorno&&A.Vista)A.Volver=MakeShared<FAstraRetorno>(A.Vista->Retomar);
    Cerrar(A,false);
    if(Retorno)A.Volver.Reset();
    const auto& T=A.Capitulos[K];
    if(!Retorno&&T.Inicio.IsValidIndex(Frase)&&Panel.IsEmpty())Segundo=FMath::Max(0.,T.Inicio[Frase]-.075);
    const bool Sil=A.Silenciar;
    if(!Panel.IsEmpty()||Pausa)A.Silenciar=true;
    A.Ver(K,FMath::Clamp(Segundo,0.,T.Duracion-.05));A.Silenciar=Sil;
    if(!Panel.IsEmpty()){
        A.Pausa=true;A.SigueTaller=false;A.Restaurando=false;A.VistaLimpia=false;
        if(Panel==TEXT("piezas"))A.MandoPieza(TEXT("formas.ir.2242"));
        else A.Tocar(Panel);
        const bool Ok=A.Panel==Panel&&AstraTaller::Iniciar(A,Id,Frase);
        if(Ok&&Pausa)AstraTaller::Tocar(A,TEXT("tutor.pausa"));
        if(!Ok){A.Estado=TEXT("La vista de referencia está abierta. No se pudo iniciar su guía.");return false;}
        if(A.RutaActiva>=0)A.GuiaVista=true;
    }else if(Pausa&&!A.Pausa)A.CambiarPausa();
    return true;
}
static void VolverAlPunto(Av& A){
    if(!A.Volver)return;
    const auto R=*A.Volver;
    Ir(A,R.Clave,R.Frase,R.Seg,R.Pausa,true);
}
FString EnlaceTC(const Oy& D){
    if(!D.Ficha)return FString();
    const FString K=Cadena(D.Ficha,TEXT("zona"));
    if(K==TEXT("renal")){
        if((!D.Libro||!D.Libro->Activo(D))&&D.Referencias&&D.Referencias->Amplia){
            if(D.IdPieza==2172)return TEXT("kidney_left");
            if(D.IdPieza==2174)return TEXT("kidney_right");
        }
        if(D.Libro&&D.Libro->Izq)return TEXT("kidney_left");
        return TEXT("kidney_right");
    }
    static const TMap<FString,FString> Correspondencia={
        {TEXT("pulmon"),TEXT("lung_upper_lobe_right")},{TEXT("bronquios"),TEXT("trachea")},{TEXT("lobulo"),TEXT("lung_upper_lobe_right")},
        {TEXT("corazon"),TEXT("heart")},{TEXT("riego"),TEXT("aorta")},
        {TEXT("encefalo"),TEXT("brain")},{TEXT("cadera"),TEXT("hip_left")},{TEXT("bazo"),TEXT("spleen")},
        {TEXT("higado"),TEXT("liver")},{TEXT("estomago"),TEXT("stomach")},{TEXT("intestino"),TEXT("small_bowel")},
        {TEXT("pancreas"),TEXT("pancreas")},{TEXT("tiroides"),TEXT("thyroid_gland")},{TEXT("pelvis"),TEXT("hip_left")}};
    return Correspondencia.FindRef(K);
}
bool Orden(Av& A,const FString& O,double Frac){
    if(A.Grabador)return false;
    if(A.Vista&&AstraParalelos::Orden(A,O,Frac))return true;
    if(FAstraLibroFocal::Orden(A,O,Frac))return true;
    if(A.Vista&&AstraPaseos::Orden(A,O))return true;
    if(O==TEXT("ver.retorno")){VolverAlPunto(A);return true;}
    if(O==TEXT("ver.ubicacion")||O==TEXT("ver.comparar")){Abrir(A,O==TEXT("ver.comparar"));return true;}
    if(!A.Vista)return false;
    if(O==TEXT("atras")||O==TEXT("ver.cerrar")){Cerrar(A);return true;}
    Oy& D=*A.Vista;
    if(O.StartsWith(TEXT("ver.ir."))){Ir(A,O.Mid(7));return true;}
    if(D.Comparando){Ajustar(A,D,O,Frac);return true;}
    if(D.Referencias&&D.Referencias->Orden(D,O))return true;
    if(O==TEXT("ver.ancla")){
        const auto& F=D.Ficha->GetObjectField(TEXT("contexto"));
        const FString K=Cadena(F,TEXT("id"));int32 I=F->GetIntegerField(TEXT("frase"));
        Ir(A,K,I);return true;
    }
    if(O==TEXT("ver.frase")){const int32 I=D.Plano->GetIntegerField(TEXT("frase"));Ir(A,D.Id,I);return true;}
    if(O==TEXT("ver.primero")||O==TEXT("ver.ultimo")||O==TEXT("ver.doble")){
        D.Destino=O==TEXT("ver.primero")||(O==TEXT("ver.doble")&&D.Destino>.7)?0.:1.;
        D.Reproduce=false;return true;
    }
    if(O==TEXT("ver.piel")&&D.Tejido){D.Tejido->Entera=!D.Tejido->Entera;return true;}
    if(O==TEXT("ver.girar"))return true;
    if(O==TEXT("ver.aislar")){D.Contexto=!D.Contexto;D.Periodo=-1;}
    if(O==TEXT("ver.vuelo")){
        if(!D.Reproduce&&D.Pos>.999)D.Pos=D.Destino=0.;
        D.Reproduce=!D.Reproduce;
    }
    if(O==TEXT("ver.nivel")){D.Destino=FMath::Clamp(Frac,0.,1.);D.Reproduce=false;}
    if(O==TEXT("ver.menos")||O==TEXT("ver.mas"))D.Detalle(D.Pagina+(O==TEXT("ver.mas")?1:-1));
    if(O==TEXT("ver.mpr")){
        const FString Id=EnlaceTC(D);
        const int32* P=A.TC.PorId.Find(Id);if(!P)return true;
        const int32 Ind=*P;
        const auto R=D.Retomar;
        const auto Clave=Cadena(D.Ficha,TEXT("base"));
        if(!A.Indice.Contains(Clave))return true;
        Cerrar(A,false);
        A.Volver=MakeShared<FAstraRetorno>(R);
        const bool Silenciar=A.Silenciar;A.Silenciar=true;
        A.Ver(A.Indice.FindRef(Clave),R.Seg);
        A.Silenciar=Silenciar;A.Pausa=true;A.Restaurando=false;A.VistaLimpia=false;
        A.Tocar(TEXT("tc"));A.TC.Eligir(Ind);
        A.InicioTC=FMath::Max(0,Ind-4);
        FAstraTriplano::Mostrar(A);
        return true;
    }
    if(O==TEXT("ver.ficha")){
        int32 Pieza=D.IdPieza;Cerrar(A,false);
        if(A.Taller)AstraTaller::Cerrar(A);
        if(A.MesaRA)AstraRealidad::Fin(A);
        A.AbrirPiezas(FString::FromInt(Pieza));
    }
    return true;
}
void Rueda(Av& A,double Delta){
    if(AstraParalelos::Rueda(A,Delta)||FAstraLibroFocal::Rueda(A,Delta))return;
    if(!A.Vista)return;
    AstraPaseos::Cancelar(A);
    auto& D=*A.Vista;
    if(D.Comparando){D.Tiempo=FMath::Clamp(D.Tiempo+.2*Delta,0.,60.);D.Avanza=false;}
    else{D.Destino=FMath::Clamp(D.Destino+.078*Delta,0.,1.);D.Reproduce=false;}
}
void Movimiento(Av& A,const FString& O,const FVector2D& Delta){
    if(!A.Vista||A.Vista->Paralelos||O!=TEXT("ver.girar"))return;
    auto& D=*A.Vista;
    if(Delta.SizeSquared()>.04){if(D.Libro&&D.Libro->Activo(D))D.Libro->Detener(D);else AstraPaseos::Cancelar(A);}
    D.Giro+=Delta.X*.32;D.Elevacion=FMath::Clamp(D.Elevacion+Delta.Y*.22,-67.,56.);
}
void Tecla(Av& A,const FKey& K){
    if(AstraParalelos::Tecla(A,K)||FAstraLibroFocal::Tecla(A,K))return;
    if(!A.Vista)return;
    if(K==EKeys::Escape){
        if(!A.Vista->Comparando&&A.Vista->Referencias&&A.Vista->Referencias->Amplia){A.Vista->Referencias->Retirar(*A.Vista);return;}
        Cerrar(A);return;
    }
    if(K==EKeys::N&&!A.Vista->Comparando&&A.Vista->Referencias){A.Vista->Referencias->Orden(*A.Vista,TEXT("ver.nombres"));return;}
    auto& D=*A.Vista;
    if(K==EKeys::M||K==EKeys::D){
        const bool Contraste=(K==EKeys::D);
        AstraPaseos::Cancelar(A);
        if(Contraste==D.Comparando)Cerrar(A);
        else Abrir(A,Contraste);
        return;
    }
    if(K==EKeys::Left||K==EKeys::Right){Rueda(A,K==EKeys::Left?-1.:1.);return;}
    if(K==EKeys::Home||K==EKeys::End){Orden(A,D.Comparando?TEXT("ver.tiempo"):TEXT("ver.nivel"),K==EKeys::Home?0.:1.);return;}
    if(K==EKeys::L||K==EKeys::SpaceBar){
        Orden(A,D.Relato||K==EKeys::L||!D.Comparando?TEXT("paseo.aprender"):TEXT("ver.animar"));return;
    }
    if(K==EKeys::V&&D.Relato){Orden(A,TEXT("paseo.voz"));return;}
    if(K==EKeys::PageDown||K==EKeys::PageUp){
        if(D.Relato){Orden(A,K==EKeys::PageDown?TEXT("paseo.mas"):TEXT("paseo.menos"));return;}
        int32 Paso=K==EKeys::PageDown?1:-1;
        if(D.Comparando)D.Ensayo((D.Caso+Paso+AstraContraste::NCasos)%AstraContraste::NCasos);
        else D.Detalle(D.Pagina+Paso);
    }
    if(!D.Comparando&&K==EKeys::R){AstraPaseos::Cancelar(A);D.Giro=D.Elevacion=0.;D.Destino=0.;D.Reproduce=false;}
    if(!D.Comparando&&K==EKeys::Enter)Orden(A,TEXT("ver.frase"));
}
} // namespace AstraPerspectiva


// Cámara independiente. Aporta profundidad real y paralaje en las mallas del atlas.
// El rectángulo de referencia se centra en el volumen envolvente y jamás identifica
// una biopsia o la posición de un átomo en otro estudio.
void FAstraAtlas::Orientar(double Dt){
    if(!Vista||!A)return;
    auto& D=*Vista;
    Frame++;
    if(Frame==2&&Pantalla)FSlateApplication::Get().SetKeyboardFocus(Pantalla,EFocusCause::SetDirectly);
    A->Rapidez=0.;
    if(D.Paralelos){AstraParalelos::Actualizar(*this,Dt);return;}
    AstraPaseos::Avanzar(*this,Dt);
    const double delta=FMath::Clamp(Dt,0.,.20);
    if(D.Comparando){
        if(D.Avanza){
            D.Tiempo=FMath::Min(60.,D.Tiempo+delta);
            if(D.Tiempo>=60.)D.Avanza=false;
        }
        return;
    }
    if(!Cam.IsValid()||!D.Zona)return;
    int32 X=0,Y=0;
    if(auto* PC=A->GetWorld()->GetFirstPlayerController())PC->GetViewportSize(X,Y);
    if(X<=0||Y<=0)return;
    const double Escala=FMath::Min(X/1480.,Y/900.);
    const double W=X/Escala,H=Y/Escala;
    Ancho=W;Alto=H;
    A->Modo=0;
    if(!D.Preparado){
        D.CapaPrevia=Malla.IsValid()&&Malla->IsVisible();
        if(Malla.IsValid())Malla->SetVisibility(false);
        D.Preparado=true;
    }
    if(FAstraLibroFocal::Actualizar(*this,D,delta,W,H))return;
    if(D.Reproduce){
        D.Destino=FMath::Min(1.,D.Destino+delta/5.8);
        if(D.Destino>=1.)D.Reproduce=false;
    }
    double Dif=D.Destino-D.Pos;
    if(FMath::Abs(Dif)<.0005)D.Pos=D.Destino;
    else D.Pos+=FMath::Clamp(Dif*(1.-FMath::Exp(-10.*delta)),-delta*.75,delta*.75);
    // La opacidad del esqueleto se reduce al acercar. El sistema seleccionado
    // queda aislado al final del recorrido y el usuario puede aislarlo antes.
    if(D.Referencias)D.Referencias->Preparar(*this,D,delta);
    const int32 Grado=D.Contexto?FMath::Clamp(FMath::RoundToInt32((1.-FMath::SmoothStep(.28,.94,D.Pos))*12.),0,12):0;
    if(Grado!=D.Periodo){
        D.Periodo=Grado;
        TArray<FColor> C;C.Init(FColor(0,0,0,255),A->Org.Num());
        if(Grado>0){
            for(int32 I=432;I<722&&C.IsValidIndex(I);++I)C[I]=FColor(0,Grado*6,6,255);
        }
        for(int32 K:D.Solidos)if(C.IsValidIndex(K)&&(!D.Referencias||!D.Referencias->Reemplaza(K)))C[K]=FColor(255,0,26,255);
        A->CapaAstra(MoveTemp(C));
        static constexpr int32 Off[]={0,432,722,1356,1759,1903,2182,2224,2230,2247,2248};
        for(int32 I=0;I<10;++I){
            bool Hay=false;
            for(int32 K:D.Solidos)if(K>=Off[I]&&K<Off[I+1]){Hay=true;break;}
            if(S[I].IsValid())S[I]->SetVisibility(Hay);
            if(G[I].IsValid())G[I]->SetVisibility(I==1&&Grado>0);
        }
    }
    FTejidoAstra::Actualizar(*this,D,Dt);
    const double Iz=AstraPerspectiva::Margen(W);
    const double U=D.Pos*D.Pos*(3.-2.*D.Pos);
    const double Yaw=D.Zona->GetNumberField(TEXT("giro"));
    double Inicial=FMath::Abs(FMath::FindDeltaAngleDegrees(-90.,Yaw))>105.?90.:-90.;
    const FRotator R(-FMath::Clamp(D.Elevacion+U*D.Zona->GetNumberField(TEXT("altura")),-73.,78.),
        Inicial+U*FMath::FindDeltaAngleDegrees(Inicial,Yaw)+D.Giro,0.);
    const FRotationMatrix Mat(R);
    const FVector V=R.Vector(),Der=Mat.GetScaledAxis(EAxis::Y),Arr=Mat.GetScaledAxis(EAxis::Z);
    const double Focal=.5*W/FMath::Tan(FMath::DegreesToRadians(Cam->GetCameraComponent()->FieldOfView*.5));
    FVector Centro=AstraDatos::Vector(D.Zona,TEXT("centro"));
    FVector Ext=D.Tejido?FVector(6.9,6.9,13.8):AstraDatos::Vector(D.Zona,TEXT("tam"))*.5;
    if(D.Referencias)D.Referencias->Enfoque(Centro,Ext);
    const FVector2D Eje(.5*Iz,.5*H-85.5);
    const double dx=(Eje.X-W*.5)/Focal,dy=(H*.5-Eje.Y)/Focal;
    const double availW=.383*Iz,availH=.414*(H-355.);
    auto Encuadre=[&](FVector Radio,double Correccion){
        double T=0.;
        for(int32 i=0;i<8;i++){
            const FVector Vt((i&1)?Radio.X:-Radio.X,(i&2)?Radio.Y:-Radio.Y,(i&4)?Radio.Z:-Radio.Z);
            const double z=Vt|V;
            const double px=FMath::Abs((Vt|Der)-dx*z),py=FMath::Abs((Vt|Arr)-dy*z);
            T=FMath::Max(T,Focal*FMath::Max(px/availW,py/availH)-z);
        }
        return FMath::Max(5.,T*Correccion);
    };
    const double d0=Encuadre(FVector(31.,12.,86.),.98),d1=Encuadre(Ext,.99);
    // Repartir el giro y la distancia por escala evita perder el punto al
    // viajar hacia el ojo o la pantorrilla.
    const double distancia=d0*FMath::Pow(d1/d0,U);
    const FVector Mirar=Centro*(1.-(1.-U)*distancia/d0);
    const FVector Pos=Mirar-distancia*(V+Der*dx+Arr*dy);
    Cam->SetActorLocationAndRotation(Pos,R);
    auto Proyecta=[&](FVector Punto){
        const FVector Dist=Punto-Pos;
        double K=Focal/FMath::Max(.25,Dist|V);
        return FVector2D(W*.5+K*(Dist|Der),H*.5-K*(Dist|Arr));
    };
    if(D.Referencias){
        for(auto& Sen:D.Referencias->Senales){
            Sen.Delante=((Sen.P-Pos)|V)>.35;
            if(Sen.Delante)Sen.En=Proyecta(Sen.P);
        }
    }
    D.Eje=Eje;D.Objetivo=Proyecta(Centro);
    D.Radio=FMath::Clamp(Focal*Ext.GetMax()/FMath::Max(1.,(Centro-Pos)|V)+9.,16.,.405*(H-300.));
}

namespace AstraPerspectiva {
static bool Encima(const Pz& P,double X,double Y,double W,double H){
    return P.Cursor.X>=X&&P.Cursor.X<=X+W&&P.Cursor.Y>=Y&&P.Cursor.Y<=Y+H;
}
static void Corchetes(Pz& P,double X,double Y,double An,double Al,uint32 C,double D){
    for(int32 sx:{-1,1})for(int32 sy:{-1,1}){
        double a=X+sx*An,b=Y+sy*Al;
        P.Linea2(a,b,a-sx*D,b,C,2.);P.Linea2(a,b,a,b-sy*D,C,2.);
    }
}
static void Portada(Pz& P,Oy& D){
    const double W=P.W,H=P.H,L=Margen(W),B=H-122.;
    const double An=W-L,X=L+27.,F=B-122.;
    const auto& Act=D.Ficha;
    const auto& Z=D.Zona;
    const auto& Pos=Act->GetObjectField(TEXT("contexto"));
    const bool Llegada=D.Pos>.91;
    P.Caja(0,0,W,91,P.Fondo);
    P.Caja(0,90,W,1,P.Linea);
    P.Caja(0,B,W,H-B,P.Fondo);
    P.Caja(L,91,An,B-91,P.Fondo);
    P.Caja(L,91,1,B-91,P.Linea);
    P.Txt(30,11,TEXT("ANATOMY   /   ASTRA      ·      DÓNDE ESTOY"),11,P.Menta,true,550);
    P.Txt(28,36,Cadena(Act,TEXT("nombre")),22,P.Blanco,true,W-843.);
    P.Txt(W-799,12,Cadena(Act,TEXT("seccion")),12,P.Gris,true,259.);
    P.Txt(W-799,41,TEXT("Película   ")+Cadena(Act,TEXT("comienzo"))+TEXT("    ·    pág. ")+FString::FromInt(Act->GetIntegerField(TEXT("pag"))),12,P.Oro,true,266.);
    if(P.A.Volver)P.Boton(W-526,26,177,39,TEXT("Volver a mi punto"),TEXT("ver.retorno"),false,12,P.Oro);
    P.Boton(W-337,26,157,39,TEXT("Comparar   D"),TEXT("ver.comparar"),false,12,P.Azul);
    P.Boton(W-169,26,141,39,TEXT("Cerrar   Esc"),TEXT("ver.cerrar"),true,12);
    // El visor mantiene el modelo interactivo. La ayuda y los recuadros se proyectan
    // a partir del mismo encuadre que la cámara del atlas.
    P.Hit(0,92,L,F-92,TEXT("ver.girar"));
    const double Cx=D.Objetivo.X,Cy=D.Objetivo.Y;
    if(D.Preparado&&Cx>20.&&Cx<L-20.&&Cy>112&&Cy<F){
        const double Radio=FMath::Clamp(D.Radio,17.,FMath::Max(17.,FMath::Min3(FMath::Min(Cx,L-Cx)-13.,Cy-103.,F-Cy-6.)));
        if(!Llegada){
            const double dx=FMath::Min(Radio,.233*L);
            Corchetes(P,Cx,Cy,dx,Radio,P.Menta,FMath::Clamp(Radio*.31,9.,24.));
        }
    }
    const FString Region=Cadena(Z,TEXT("nombre"));
    double AnLabel=FMath::Clamp(P.Mide(Region,18,true)+66.,235.,L*.62);
    P.Caja(20,106,AnLabel,75,0x07111C,.91f);P.Caja(20,106,3,75,P.Menta);
    P.Txt(36,116,TEXT("01    /    REFERENCIA  3D"),10,P.Menta,true,AnLabel-29.);
    P.Txt(35,138,Region,18,P.Blanco,true,AnLabel-26.);
    if(!D.Relato||!D.Relato->Ejercicio)P.Boton(L-183,108,158,35,TEXT("Contexto óseo"),TEXT("ver.aislar"),D.Contexto,11);
    if(!D.Relato||!D.Relato->Ejercicio)if(auto* Ix=P.A.TC.PorId.Find(EnlaceTC(D))){
        const FString Nombre=P.A.TC.Lista[*Ix].Nombre;
        P.Boton(L-183,151,158,36,TEXT("TC de referencia"),TEXT("ver.mpr"),false,11,P.Menta);
        P.Txt(L-196.,193.,Nombre,10,P.Gris,false,182.,1);
    }
    FTejidoAstra::Vista(P,D,L);
    if(D.Libro&&!D.Libro->Visible&&!P.A.Grabador)P.Boton(L-183,286,158,38,TEXT("Volver al modelo"),TEXT("ver.libro.volver"),true,11);
    if(!P.A.Grabador&&D.Pos>.46&&(!D.Relato||!D.Relato->Ejercicio)){
        const auto Lugar=Cadena(Act,TEXT("zona"));
        FString Guia,Texto;
        if(Lugar==TEXT("piel")){Guia=TEXT("colageno");Texto=TEXT("Ver colágeno");}
        if(Lugar==TEXT("pulmon")||Lugar==TEXT("bronquios")){Guia=TEXT("escucha");Texto=TEXT("Auscultar");}
        if(Lugar==TEXT("lobulo")||Lugar==TEXT("pulmonar")){Guia=TEXT("estructura");Texto=TEXT("Hemoglobina 3D");}
        if(Lugar==TEXT("musculo")){Guia=TEXT("bohr");Texto=TEXT("Efecto Bohr");}
        if(Lugar==TEXT("renal")){Guia=TEXT("bicarbonato");Texto=TEXT("Regular el pH");}
        if(Lugar==TEXT("estomago")){Guia=TEXT("bomba");Texto=TEXT("Bomba gástrica");}
        if(Guia.Len())P.Boton(L-183,242,158,36,Texto,TEXT("pr.ver.")+Guia,false,11,P.Menta);
    }
    if(D.Referencias)D.Referencias->Pintar(P,D,L,F);
    P.Caja(0,F-19.,L,B-F+19.,0x081520,.98f);
    if(!D.Relato)P.Txt(24,F-10,D.Referencias&&D.Pos>=.8?TEXT("Elegí un nombre para acercarte   ·   Arrastrá para girar   ·   N muestra u oculta los nombres"):TEXT("Arrastrá para girar     ·     Rueda para acercarte     ·     Doble clic para cambiar de escala"),11,P.Gris,false,L-50.);
    const double Yt=F+20.,Xu=198.,Wd=L-405.;
    P.Boton(23,Yt,157,38,AstraPaseos::Etiqueta(D),TEXT("paseo.aprender"),true,12);
    P.Boton(Xu,Yt,76,38,TEXT("Cuerpo"),TEXT("ver.primero"),false,11);
    P.Caja(Xu+94,Yt+17,Wd-171.,4,P.Linea);
    P.Caja(Xu+94,Yt+17,(Wd-171.)*D.Pos,4,P.Menta);
    P.Caja(Xu+90+(Wd-171.)*D.Pos,Yt+11,8,16,P.Menta);
    P.Hit(Xu+94,Yt,Wd-171.,38,TEXT("ver.nivel"));
    P.Boton(Xu+Wd-58,Yt,67,38,TEXT("Zona"),TEXT("ver.ultimo"),false,11);
    P.Boton(L-178,Yt,155,38,FString::Printf(TEXT("Pieza   %04d"),D.IdPieza),TEXT("ver.ficha"),false,12,P.Azul);
    if(D.Relato)AstraPaseos::Narrar(P,false,0.,F,L);
    else P.Parrafo(24,Yt+51,L-52,Cadena(Z,TEXT("nota")),12.25,P.Blanco,2);

    const double Cell=(B-154.)*.5,Iw=FMath::Min((An-74.)*.52,(Cell-56.)*16./9.);
    const double Der=X+Iw+18.,Tex=W-Der-23.;
    const double Y1=113.,Y2=Y1+Cell;
    auto Imagen=[&](int i,double y,const FString& Code){
        const double alto=Iw*9./16.,top=y+39.;
        bool esta=Encima(P,X,top,Iw,alto);
        if(esta)P.Caja(X-2.,top-2.,Iw+4.,alto+4.,P.Menta);
        D.Fotos[i].Pintar(P,X,top,Iw,alto);P.Hit(X,top,Iw,alto,Code);
    };
    P.Txt(X,Y1,TEXT("02    /    ")+Cadena(Pos,TEXT("nombre")),15,P.Menta,true,An-66.);
    Imagen(0,Y1,TEXT("ver.ancla"));
    auto Puente=D.Clases->GetObjectField(Cadena(Pos,TEXT("id")));
    P.Txt(Der,Y1+40,Cadena(Puente,TEXT("nombre")),14,P.Blanco,true,Tex);
    P.Parrafo(Der,Y1+76,Tex,Cadena(Puente,TEXT("subtitulo")),12.5,P.Gris,3);
    const double pie=Y1+38.+Iw*9./16.;
    P.Txt(Der,pie-74.,TEXT("Película    ")+Cadena(Pos,TEXT("reloj")),11,P.Oro,true,Tex);
    P.Boton(Der,pie-40.,Tex,40,TEXT("Abrir referencia"),TEXT("ver.ancla"),false,12,P.Menta);
    P.Caja(X,Y2-11,An-51.,1,P.Linea);
    P.Txt(X,Y2+3,TEXT("03    /    Dentro de la clase"),15,P.Menta,true,An-245.);
    const int32 N=Act->GetArrayField(TEXT("escenas")).Num();
    if(N>1){
        P.Boton(W-201,Y2-3,42.,33.,TEXT("‹"),TEXT("ver.menos"),false,15);
        P.Txt(W-153,Y2+1,FString::Printf(TEXT("%d   /   %d"),D.Pagina+1,N),12,P.Gris,true,76,1);
        P.Boton(W-68,Y2-3,42.,33.,TEXT("›"),TEXT("ver.mas"),false,15);
    }
    Imagen(1,Y2,TEXT("ver.frase"));
    P.Parrafo(Der,Y2+36.,Tex,Cadena(D.Plano,TEXT("texto")),12.2,P.Blanco,6);
    const double e=Y2+38.+Iw*9./16.;
    FString Reloj=Cadena(D.Plano,TEXT("reloj"));
    P.Boton(Der,e-39,Tex,39,TEXT("Ir a la frase    /    ")+Reloj,TEXT("ver.frase"),true,11.5);
    const FString Via=Cadena(Act,TEXT("via"));
    const double Wnota=An-(Via.Len()?267.:57.);
    const double nota=B-64.;
    P.Caja(X,nota-7.,An-52.,1,P.Linea);
    P.Parrafo(X,nota+1.,Wnota,TEXT("Las escalas se relacionan por anatomía. Las muestras de distintos estudios pueden proceder de personas o especies diferentes."),10.6,P.Gris,3);
    if(Via.Len())P.Boton(W-232,nota+5,208,40,TEXT("Recorrido 3D guiado"),TEXT("ver.ir.")+Via,false,12,P.Menta);

    P.Caja(0,B,W,1,P.Linea);
    P.Txt(27,B+12,TEXT("PARA SEGUIR DESDE ESTA CLASE"),10,P.Tenue,true);
    const double Paso=(W-44.)/3.;
    int32 i=0;
    for(const auto& V:Act->GetArrayField(TEXT("opciones"))){
        auto U=V->AsObject();FString Id=Cadena(U,TEXT("id"));
        const double X0=26.+Paso*i++,A0=Paso-10.;
        const auto& T=D.Clases->GetObjectField(Id);
        bool sobre=Encima(P,X0,B+37.,A0,65.);
        P.Caja(X0,B+37.,A0,65.,sobre?P.Clara:P.Tarjeta);
        P.Caja(X0,B+37.,3,65.,sobre?P.Blanco:P.Menta);
        P.Txt(X0+16,B+43,Cadena(U,TEXT("tipo")),10.5,P.Menta,true,A0-70.);
        P.Txt(X0+16,B+66,Cadena(T,TEXT("nombre")),13,P.Blanco,true,A0-70.);
        P.Txt(X0+A0-33.,B+48,TEXT("›"),20,P.Menta,true);
        P.Hit(X0,B+37.,A0,65.,TEXT("ver.ir.")+Id);
    }
}
void Pintar(Pz& P){
    if(P.A.Vista&&P.A.Vista->Paralelos){AstraParalelos::Pintar(P);return;}
    if(!P.A.Vista)return;
    auto& D=*P.A.Vista;
    if(FAstraLibroFocal::Cabecera(P,D))return;
    if(D.Comparando)DibujarContraste(P,D);else Portada(P,D);
}
}
