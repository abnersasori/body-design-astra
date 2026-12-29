#include "AstraRed.h"
#include "AstraOperacion.h"
#include "AstraRetornoCardio.h"
#include "AstraEscalas.h"
#include "AstraEvidencia.h"
#include "AstraReto.h"
#include "AstraProteinas.h"
#include "AstraTriplano.h"
#include "AstraAtlas.h"
#include "AstraPerspectiva.h"
#include "AstraBuscaTalleres.h"
#include "AstraRutas.h"
#include "AstraRealidad.h"
#include "AstraTaller.h"
#include "InputCoreTypes.h"
#include "HAL/PlatformApplicationMisc.h"

void FAstraAtlas::Tocar(const FString& Codigo,double Frac){
    if(FAstraOperacion::Orden(*this,Codigo,Frac))return;
    if(FAstraCaminos::Orden(*this,Codigo))return;
    if(Codigo==TEXT("pr.diagnostico")||Codigo==TEXT("pr.escalas")||Codigo.StartsWith(TEXT("pr.escala."))){
        if(!Grabador&&!MesaRA)AstraEscalas::Iniciar(*this,Codigo==TEXT("pr.diagnostico"),Codigo.StartsWith(TEXT("pr.escala."))?Codigo.Mid(10):FString());
        return;
    }
    if(Codigo==TEXT("pr.regresar")){AstraEscalas::Retornar(*this);return;}
    if(FAstraEvidencia::Orden(*this,Codigo))return;
    if(FAstraReto::Orden(*this,Codigo))return;
    if(AstraRetornoCardio::Orden(*this,Codigo))return;
    if(FAstraProteinas::Orden(*this,Codigo,Frac))return;
    if(FAstraTriplano::Orden(*this,Codigo,Frac))return;
    if(AstraPerspectiva::Orden(*this,Codigo,Frac))return;
    if(AstraBuscaTalleres::Mando(*this,Codigo))return;
    if(AstraRealidad::Tocar(*this,Codigo,Frac))return;
    if(AstraTaller::Tocar(*this,Codigo))return;
    if(Codigo==TEXT("plano.saltar")){
        MoverTiempo(Cap().Id==TEXT("c_venas")?6.86:Cap().Id==TEXT("p_oido")?5.21:8.015);return;
    }
    if(Mapa.Mando(*this,Codigo,Frac))return;
    if(AstraRutas::Mando(*this,Codigo))return;
    if(Explorar(Codigo,Frac))return;
    if(MandoPieza(Codigo))return;
    const int32 N=FCString::Atoi(*Codigo.Mid(1));
    if(Codigo==TEXT("salir")){Salir=true;return;}
    if(Codigo==TEXT("volvercap")){
        if(Historial.Num()){
            auto Dest=Historial.Pop();if(RegistroContexto.Num())Contexto=RegistroContexto.Pop();
            InicioListo=false;Ver(Dest.Key,FMath::Min(Dest.Value,Capitulos[Dest.Key].Duracion-1.));InicioListo=true;
        }
        return;
    }
    if(Codigo==TEXT("atras")){
        if(Panel.IsEmpty()){Salir=true;return;}
        if(Panel.StartsWith(TEXT("lupa_"))||Panel.StartsWith(TEXT("aula."))){
            if(Panel.StartsWith(TEXT("lupa_"))&&ContextoPrevio.StartsWith(TEXT("aula."))){Panel=ContextoPrevio;ContextoPrevio.Reset();return;}
            Panel.Reset();Estado.Reset();ContextoPrevio.Reset();
            if(Restaurando&&Pausa)CambiarPausa();else if(!Pausa)IniciarVoz();
            Restaurando=false;return;
        }
        Panel.Reset();Zoom=1;Giro=Elevacion=0;DistActual=0;Estado.Reset();
        if(Restaurando&&Pausa)CambiarPausa();
        else if(!Pausa)IniciarVoz();
        Restaurando=false;
        return;
    }
    if(Codigo==TEXT("rm_auto")){CorteRM=-1;return;}
    if(Codigo==TEXT("rm_nivel")){CorteRM=FMath::RoundToInt32(100.*Frac);return;}
    if(Codigo==TEXT("rm_mascara")){MascaraRM=!MascaraRM;return;}
    if(Codigo==TEXT("pausa")){CambiarPausa();return;}
    if(Codigo==TEXT("voz")){Voz=!Voz;IniciarVoz();return;}
    if(Codigo==TEXT("sub")){OcultarTexto=!OcultarTexto;return;}
    if(Codigo==TEXT("auto")){Auto=!Auto;return;}
    if(Codigo==TEXT("cine")){VistaLimpia=!VistaLimpia;return;}
    if(Codigo==TEXT("rotulos")){VerCapas=!VerCapas;return;}
    if(Codigo.StartsWith(TEXT("O"),ESearchCase::CaseSensitive)&&Cap().Id==TEXT("p_oido")){
        int32 K=2+2*FMath::Clamp(N,0,3);
        if(Cap().Inicio.IsValidIndex(K)){Pausa=false;MoverTiempo(Cap().Inicio[K]-8.22);}return;
    }
    if(Codigo==TEXT("reinicia")){Ver(Actual);return;}
    if(Codigo==TEXT("pulsa")){MoverTiempo(Frac*Cap().Duracion);return;}
    if(Codigo==TEXT("anterior")||Codigo==TEXT("siguiente")){
        int32 Dir=Codigo==TEXT("anterior")?-1:1;
        if(AstraRutas::Paso(*this,Dir,false))return;
        Ver(FMath::Clamp(Actual+Dir,0,Capitulos.Num()-1));return;
    }
    if(Codigo==TEXT("prevfrase")||Codigo==TEXT("posfrase")){
        int32 I=FMath::Clamp(E.Frase+(Codigo==TEXT("prevfrase")?-1:1),0,Cap().Frases.Num()-1);
        MoverTiempo(Cap().Inicio[I]-.22);return;
    }
    if(Codigo==TEXT("reiniciacam")){Zoom=1;Giro=Elevacion=0.;MoverFoto=FVector2D::ZeroVector;DistActual=0;return;}
    if(Codigo==TEXT("zoom+")||Codigo==TEXT("zoom-")){Zoom=FMath::Clamp(Zoom*(Codigo==TEXT("zoom+")?1.16:1/1.16),.55,Foto.IsValid()?5.:2.7);return;}
    if(Codigo==TEXT("ficha")||Codigo==TEXT("grafo")||Codigo==TEXT("tc")||Codigo==TEXT("buscar")||Codigo==TEXT("fuentes")||Codigo==TEXT("indice")||Codigo==TEXT("explica")){
        if(Panel==Codigo){Tocar(TEXT("atras"));return;}
        if(Panel.IsEmpty())Restaurando=!Pausa;
        Panel=Codigo;Estado.Reset();InicioRecursos=0;
        if(Panel!=TEXT("grafo")&&!Pausa)CambiarPausa();
        if(Panel==TEXT("grafo")){
            if(Pausa&&Restaurando)CambiarPausa();
            if(Sonido.IsValid())Sonido->SetPaused(true);
        }
        if(Panel==TEXT("tc")){
            int32 Idx=0;
            if(GrupoActual==TEXT("Riñón"))Idx=TC.PorId.FindRef(TEXT("kidney_left"));
            else if(GrupoActual==TEXT("Corazón"))Idx=TC.PorId.FindRef(TEXT("heart"));
            else if(GrupoActual==TEXT("Músculo"))Idx=TC.PorId.FindRef(TEXT("iliopsoas_left"));
            else if(TC.CasoActivo.Len())Idx=TC.Activo;
            TC.Eligir(Idx);InicioTC=FMath::Max(0,Idx-4);Zoom=1;Giro=Elevacion=0;DistActual=0;
        }
        if(Panel==TEXT("buscar")&&!Consulta.IsEmpty())Consultar(Consulta);
        return;
    }
    if(Codigo==TEXT("consultar")){Consultar(Consulta);return;}
    if(Codigo==TEXT("borrar")){Consulta.Reset();Coincidencias.Reset();Respuesta.Reset();return;}
    if(Codigo==TEXT("inicial")){Base=AstraVital::FAjuste();ClaveForzada.Reset();Manual=false;Sistema=AstraVital::FSistema();Traza.Reset();return;}
    if(Codigo.StartsWith(TEXT("variable."))){
        if(!Manual)Base=Sistema.salidas.condicion.datos;
        Manual=true;ClaveForzada.Reset();const FString K=Codigo.Mid(9);
        if(K==TEXT("radio"))Base.radio=.6+.4*Frac;
        if(K==TEXT("hb"))Base.hb=7.+9.*Frac;
        if(K==TEXT("trabajo"))Base.esfuerzo=1.+4.*Frac;
        if(K==TEXT("bomba"))Base.bomba=Frac;
        if(K==TEXT("renal"))Base.nefropatia=Frac;
        if(K==TEXT("oxidacion"))Base.oxidacion=.35+.65*Frac;
        if(Pausa)CambiarPausa();
        return;
    }
    if(Codigo.StartsWith(TEXT("caso."))){
        Manual=true;ClaveForzada=Codigo.Mid(5);if(Pausa)CambiarPausa();return;
    }
    if(Codigo.StartsWith(TEXT("ir."))){
        FString K=Codigo.Mid(3);
        if(Panel==TEXT("grafo")&&!Manual){Base=Sistema.salidas.condicion.datos;Manual=true;}
        Ir(K);return;
    }
    if(Codigo.StartsWith(TEXT("organo."))){
        FString Clave=Codigo.Mid(7);
        Capas.Add(Clave,!CapaConjunto(Clave));Zoom=1.;return;
    }
    if(Codigo==TEXT("reunir")){
        for(auto* Capa:{TEXT("pulmon"),TEXT("corazon"),TEXT("vasos"),TEXT("rinon"),TEXT("musculo")})Capas.Add(Capa,true);
        Zoom=1.;
        return;
    }
    if(Codigo==TEXT("pleuraauto")){Capas.Remove(TEXT("pleuraderrame"));return;}
    if(Codigo==TEXT("capa.pleuraderrame")){
        const bool* Previa=Capas.Find(TEXT("pleuraderrame"));
        const double F=E.Frase+E.Fase;
        const bool Nueva=Previa?!*Previa:!(F>=6.34&&F<8.31);
        Capas.Add(TEXT("pleuraderrame"),Nueva);return;
    }
    if(Codigo.StartsWith(TEXT("capa."))){
        FString K=Codigo.Mid(5);Capas.Add(K,!Capaz(K));return;
    }
    if(Codigo.StartsWith(TEXT("seccion."))){
        FString Secc=Codigo.Mid(8);
        if(Secc==TEXT("patologias")&&Indice.Contains(Cap().Alteracion)){
            Ver(Indice[Cap().Alteracion]);return;
        }
        for(int32 j=0;j<Capitulos.Num();++j)
            if(Capitulos[j].Grupo==GrupoActual&&Capitulos[j].Seccion==Secc){Ver(j);return;}
        return;
    }
    if(Codigo.StartsWith(TEXT("C"),ESearchCase::CaseSensitive)){Ver(N);return;}
    if(Codigo.StartsWith(TEXT("U"),ESearchCase::CaseSensitive)&&Cap().Urls.IsValidIndex(N)){
        FPlatformApplicationMisc::ClipboardCopy(*Cap().Urls[N]);
        Estado=TEXT("Enlace copiado");return;
    }
    if(Codigo==TEXT("arriba")||Codigo==TEXT("abajo")){
        int32 Z=Codigo==TEXT("arriba")?-1:1;
        if(Panel==TEXT("tc"))InicioTC=FMath::Clamp(InicioTC+Z*9,0,FMath::Max(0,TC.Lista.Num()-11));
        else if(Panel==TEXT("fuentes")||Panel==TEXT("explica"))InicioRecursos=FMath::Max(0,InicioRecursos+Z);
        else Desplazamiento=FMath::Clamp(Desplazamiento+Z*6,0,FMath::Max(0,Menu.Num()-9));
        return;
    }
    if(Codigo.StartsWith(TEXT("T"),ESearchCase::CaseSensitive)){TC.Eligir(N);Zoom=1.;Giro=Elevacion=0;return;}
    if(Codigo.StartsWith(TEXT("P"),ESearchCase::CaseSensitive)){TC.CambiarPlano(N);return;}
    if(Codigo.StartsWith(TEXT("W"),ESearchCase::CaseSensitive)){TC.Ventana=N;TC.Actualizar();return;}
    if(Codigo==TEXT("corte")){TC.Desplazar(FMath::RoundToInt32(Frac*(TC.Limite()-1))-TC.Pos);return;}
    if(Codigo==TEXT("menoscorte")||Codigo==TEXT("mascorte")){TC.Desplazar(Codigo==TEXT("menoscorte")?-1:1);return;}
    if(Codigo==TEXT("mascara")){TC.Mascara=!TC.Mascara;TC.Actualizar();return;}
    if(Codigo==TEXT("contexto")){TC.Contexto=!TC.Contexto;return;}
}
void FAstraAtlas::Tecla(FKey K){
    if(FAstraCaminos::Tecla(*this,K))return;
    if(FAstraEvidencia::Tecla(*this,K))return;
    if(FAstraReto::Tecla(*this,K))return;
    if(K==EKeys::F6&&!RegresosCardio.IsEmpty()){Tocar(TEXT("volver.corazon"));return;}
    if(Proteinas){FAstraProteinas::Tecla(*this,K);return;}
    if(!Vista&&!Grabador&&!MesaRA&&Panel.IsEmpty()&&K==EKeys::E){Tocar(TEXT("pr.escalas"));return;}
    if(!Vista&&!Grabador&&!MesaRA&&Panel.IsEmpty()&&K==EKeys::P){Tocar(TEXT("pr.abrir"));return;}
    if(!Vista&&FAstraTriplano::Tecla(*this,K))return;
    if(Vista){AstraPerspectiva::Tecla(*this,K);return;}
    if(!Grabador&&Panel!=TEXT("buscar")&&Panel!=TEXT("piezas")){
        if(K==EKeys::M){Tocar(TEXT("ver.ubicacion"));return;}
        if(K==EKeys::D){Tocar(TEXT("ver.comparar"));return;}
    }
    if(K==EKeys::Escape&&AstraBuscaTalleres::ConRegreso(*this)){Tocar(TEXT("atras"));return;}
    if(AstraRealidad::Tecla(*this,K))return;
    if(K==EKeys::Escape){
        if(VistaLimpia&&Panel.IsEmpty()){VistaLimpia=false;return;}
        Tocar(TEXT("atras"));return;
    }
    if(Panel==TEXT("piezas")){
        if(K==EKeys::BackSpace&&!FiltroPieza.IsEmpty()){FiltroPieza.LeftChopInline(1);FiltrarPiezas();}
        if(K==EKeys::Down)Tocar(TEXT("maspieza"));
        if(K==EKeys::Up)Tocar(TEXT("menospieza"));
        if(K==EKeys::PageDown)Tocar(TEXT("abajo"));
        if(K==EKeys::PageUp)Tocar(TEXT("arriba"));
        if(K==EKeys::Enter)Tocar(TEXT("reiniciacam"));
        return;
    }
    if(Panel==TEXT("buscar")){
        if(AstraBuscaTalleres::Activo(*this)){
            if(K==EKeys::Enter)Tocar(TEXT("consultar"));
            if(K==EKeys::Up)Tocar(TEXT("gt.subir"));
            if(K==EKeys::Down)Tocar(TEXT("gt.bajar"));
            if(K==EKeys::Left)Tocar(TEXT("gt.menos"));
            if(K==EKeys::Right)Tocar(TEXT("gt.mas"));
            if(K==EKeys::PageUp)Tocar(TEXT("gt.ant"));
            if(K==EKeys::PageDown)Tocar(TEXT("gt.sig"));
        }else if(K==EKeys::Enter)Consultar(Consulta);
        if(K==EKeys::BackSpace&&!Consulta.IsEmpty())Consulta.LeftChopInline(1);
        return;
    }
    if(K==EKeys::SpaceBar&&(Panel.IsEmpty()||Panel==TEXT("grafo"))){Tocar(TEXT("pausa"));return;}
    if(K==EKeys::Left||K==EKeys::Right){
        if(Panel==TEXT("tc"))TC.Desplazar(K==EKeys::Right?1:-1);
        else Tocar(K==EKeys::Right?TEXT("posfrase"):TEXT("prevfrase"));return;
    }
    if(K==EKeys::G)Tocar(TEXT("grafo"));
    if(K==EKeys::B)Tocar(TEXT("buscar"));
    if(K==EKeys::R)Tocar(TEXT("reiniciacam"));
    if(K==EKeys::V)Tocar(TEXT("voz"));
    if(K==EKeys::C)Tocar(TEXT("cine"));
    if(K==EKeys::T)Tocar(TEXT("tc"));
    if(K==EKeys::PageDown)Tocar(TEXT("siguiente"));
    if(K==EKeys::PageUp)Tocar(TEXT("anterior"));
}

