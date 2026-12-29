#include "AstraRetornoCardio.h"
#include "AstraAtlas.h"
#include "AstraBuscaTalleres.h"
#include "AstraEstudioCorazon.h"
#include "AstraPantalla.h"
#include "AstraRelato.h"
#if !UE_BUILD_SHIPPING
#include "AstraCineRM.h"
#include "AstraEnlaceRed.h"
#include "AstraRed.h"
#include "AstraTaller.h"
#endif

// El atlas es el único dueño de la pila. Cada entrada conserva los lectores y
// sus instrumentos por identidad. Cerrar desvincula el relato de la perspectiva,
// por lo que lo retenemos aparte, sin conservar el componente de audio.
struct FAstraRegresoCardio
{
    TSharedPtr<FAstraPerspectiva> Vista;
    TSharedPtr<FAstraRelato> Relato;
    TSharedPtr<FAstraRetorno> Previo;
    TSharedPtr<FAstraOrigenParalelo> Escala;
    TSharedPtr<FAstraIndiceGuias> Guias;
    FString BaseId,Contexto,ContextoPrevio,ClaveForzada,Consulta,Estado;
    FString CapituloVisitado,PanelVisitado;
    TArray<TPair<int32,double>> Historial;
    TArray<FString> RegistroContexto,Respuesta;
    TArray<int32> Itinerario,Menu,Coincidencias;
    TMap<FString,bool> Capas;
    TArray<TPair<float,float>> Traza;
    int32 RutaActiva,TemaSeleccionado,Desplazamiento,PaginaRelacion;
    double Seg,Deuda,PasoSangre;
    bool Pausa,Voz,Auto,ContinuoPrevio,GuiaVista,SigueTaller;
    bool Manual,Restaurando,VistaLimpia,Preparado;
    AstraVital::FSistema Sistema;
    AstraVital::FAjuste Base;

    explicit FAstraRegresoCardio(const FAstraAtlas& A)
        : Vista(A.Vista),Relato(A.Vista->Relato),Previo(A.Volver),Escala(A.EscalaVolver),
          Guias(A.IndiceGuias),BaseId(A.Cap().Id),Contexto(A.Contexto),ContextoPrevio(A.ContextoPrevio),
          ClaveForzada(A.ClaveForzada),Consulta(A.Consulta),Estado(A.Estado),Historial(A.Historial),
          RegistroContexto(A.RegistroContexto),Respuesta(A.Respuesta),Itinerario(A.Itinerario),Menu(A.Menu),
          Coincidencias(A.Coincidencias),Capas(A.Capas),Traza(A.Traza),
          RutaActiva(A.RutaActiva),TemaSeleccionado(A.TemaSeleccionado),
          Desplazamiento(A.Desplazamiento),PaginaRelacion(A.PaginaRelacion),
          Seg(A.Tiempo),Deuda(A.Deuda),PasoSangre(A.PasoSangre),
          Pausa(A.Pausa),Voz(A.Voz),Auto(A.Auto),ContinuoPrevio(A.ContinuoPrevio),
          GuiaVista(A.GuiaVista),SigueTaller(A.SigueTaller),Manual(A.Manual),
          Restaurando(A.Restaurando),VistaLimpia(A.VistaLimpia),Preparado(A.Vista->Preparado),
          Sistema(A.Sistema),Base(A.Base) {}

    void ContextoOriginal(FAstraAtlas& A)const
    {
        A.Volver=Previo;A.EscalaVolver=Escala;A.IndiceGuias=Guias;
        A.Historial=Historial;A.RegistroContexto=RegistroContexto;
        A.Contexto=Contexto;A.ContextoPrevio=ContextoPrevio;A.ClaveForzada=ClaveForzada;
        A.Consulta=Consulta;A.Estado=Estado;A.Respuesta=Respuesta;A.Coincidencias=Coincidencias;
        A.Itinerario=Itinerario;A.Menu=Menu;A.Desplazamiento=Desplazamiento;
        A.RutaActiva=RutaActiva;A.TemaSeleccionado=TemaSeleccionado;A.PaginaRelacion=PaginaRelacion;
        A.Auto=Auto;A.ContinuoPrevio=ContinuoPrevio;A.GuiaVista=GuiaVista;A.SigueTaller=SigueTaller;
        A.Pausa=Pausa;A.Restaurando=Restaurando;A.VistaLimpia=VistaLimpia;A.Voz=Voz;
        A.Sistema=Sistema;A.Base=Base;A.Deuda=Deuda;A.Manual=Manual;
        A.Capas=Capas;A.Traza=Traza;A.PasoSangre=PasoSangre;
    }

    bool Reponer(FAstraAtlas& A)const
    {
        const int32* K=A.Indice.Find(BaseId);
        if(!K||!A.Capitulos.IsValidIndex(*K)||A.Capitulos[*K].Id!=BaseId||
           A.Capitulos[*K].Inicio.IsEmpty()||A.Capitulos[*K].Duracion<=0.||
           A.Grabador||A.Salir||!Vista||!Vista->Libro||!Vista->Libro->Corazon)return false;
        {
            // Apagar primero el taller y su visor, sin emitir la clase de fondo.
            TGuardValue<bool> Silencio(A.Silenciar,true);
            TGuardValue<bool> SinHistoria(A.InicioListo,false);
            A.Ver(*K,Seg);
        }
        ContextoOriginal(A); // Ver puede cambiar la ruta y el historial.
        const auto& C=A.Cap();
        int32 I=0;
        while(C.Inicio.IsValidIndex(I+1)&&Seg>=C.Inicio[I+1])++I;
        const double Desde=C.Inicio[I],Hasta=C.Inicio.IsValidIndex(I+1)?C.Inicio[I+1]:C.Duracion;
        A.E.Id=BaseId;A.E.T=Seg;A.E.U=FMath::Clamp(Seg/C.Duracion,0.,1.);A.E.Frase=I;
        A.E.Fase=Hasta>Desde?FMath::Clamp((Seg-Desde)/(Hasta-Desde),0.,1.):0.;
        A.Arrastre=false;A.Areas.Reset();A.RelojSonoro=-1.;
        if(Preparado&&A.Malla.IsValid())A.Malla->SetVisibility(Vista->CapaPrevia);
        A.Vista=Vista;Vista->Relato=Relato;
        Vista->Libro->Corazon->Capa=-1;A.UltimaCapa={-4};
        // Sonar busca el segundo del libro, respeta Voz y prepara también la
        // pausa para que Continuar tenga una fuente. El reloj de la clase es otro.
        if(Relato&&!Relato->Fin)Relato->Sonar(A);
        return true;
    }
};

namespace AstraRetornoCardio
{
bool Origen(const FAstraAtlas& A)
{
    if(A.Grabador||A.Salir||A.Evidencia||A.Proteinas||A.Cruce||A.Taller||A.MesaRA||
       !A.Panel.IsEmpty()||!A.Capitulos.IsValidIndex(A.Actual))return false;
    return A.Vista&&A.Vista->Libro&&A.Vista->Libro->Corazon&&A.Vista->Libro->Activo(*A.Vista);
}

bool Visitar(FAstraAtlas& A,TFunctionRef<bool()> Abrir)
{
    if(!Origen(A))return Abrir();
    const auto R=MakeShared<FAstraRegresoCardio>(A);
    A.Volver.Reset();A.EscalaVolver.Reset();A.IndiceGuias.Reset();
    const bool Ok=Abrir();
    if(A.Vista==R->Vista){
        // La validación interna pudo fallar antes de desmontar el libro.
        R->ContextoOriginal(A);
        return Ok;
    }
    if(!Ok&&R->Reponer(A))return false;
    if(A.Capitulos.IsValidIndex(A.Actual))R->CapituloVisitado=A.Cap().Id;
    R->PanelVisitado=A.Panel;
    // El capítulo de fondo carece de la selección del lector. Solo esta
    // entrada puede volver a él. El historial de la visita empieza vacío.
    A.Historial.Reset();A.RegistroContexto.Reset();
    A.RegresosCardio.Add(R);
    return Ok;
}

bool Orden(FAstraAtlas& A,const FString& Codigo)
{
    if(A.RegresosCardio.IsEmpty()||(Codigo!=TEXT("atras")&&Codigo!=TEXT("volver.corazon")))return false;
    const auto R=A.RegresosCardio.Last();
    if(Codigo==TEXT("atras")){
        // Esc conserva la prioridad del visor, mapa, búsqueda o panel interno.
        if(A.Vista||A.Cruce||A.Proteinas||A.MesaRA||AstraBuscaTalleres::ConRegreso(A))return false;
        if(!A.Panel.IsEmpty()&&(A.Volver||A.EscalaVolver||!A.ContextoPrevio.IsEmpty()||
           !A.Capitulos.IsValidIndex(A.Actual)||A.Cap().Id!=R->CapituloVisitado||A.Panel!=R->PanelVisitado))
            return false;
    }
    if(R->Reponer(A))A.RegresosCardio.Pop(EAllowShrinking::No);
    else A.Estado=TEXT("No se pudo volver al corazón. Se conservó el punto de lectura.");
    return true;
}

bool Boton(FAstraPintor& P,bool Guia)
{
    if(P.A.Grabador||P.A.RegresosCardio.IsEmpty())return false;
    P.Boton(16,Guia?26:11,Guia?214:232,Guia?30:42,TEXT("‹   Volver al corazón    F6"),
            TEXT("volver.corazon"),false,11.5,P.Oro);
    return true;
}

#if !UE_BUILD_SHIPPING
bool Verificar(FAstraAtlas& A,int32 F,TFunctionRef<void(bool,const FString&)> Verifica,
               TFunctionRef<void(const FString&)> Foto)
{
    // Las referencias débiles permiten detectar que se perdieron los lectores
    // durante la visita. La prueba no puede mantenerlos vivos por accidente.
    struct FPrueba
    {
        TWeakPtr<FAstraPerspectiva> Vista;
        TWeakPtr<FAstraRelato> Relato;
        TWeakPtr<FAstraRetorno> Previo;
        FString ECG,Pieza;
        double T=0.,Giro=0.,Elevacion=0.,Zoom=0.,Fase=0.;
        int32 Frase=-1,Historial=0,Memoria=0,Marcador=-1;
        bool ConVoz=false;
    };
    static FPrueba P;
    auto Nodo=[&](const TCHAR* Id){
        auto C=FAstraEstudioCorazon::De(A);
        return C&&C->Nodos.IsValidIndex(C->Actual)&&C->N().Id==Id;
    };
    auto Visible=[&](const TCHAR* Codigo){
        return A.Areas.ContainsByPredicate([&](const FAstraPick& H){
            return H.Codigo==Codigo&&H.Caja.Top>=0.&&H.Caja.Bottom<=65.;
        });
    };
    auto Marcar=[&](){
        const auto C=FAstraEstudioCorazon::De(A);
        if(!C)return;
        P.Vista=A.Vista;P.Relato=A.Vista->Relato;
        P.T=A.Vista->Relato?A.Vista->Relato->T:0.;
        P.Frase=A.Vista->Relato?A.Vista->Relato->Frase:INDEX_NONE;
        P.Historial=A.Historial.Num();P.Memoria=C->Recuerdo.Num();
    };
    auto MismoLibro=[&](const TCHAR* Id){
        return Nodo(Id)&&P.Vista.Pin()==A.Vista&&A.RegresosCardio.IsEmpty()&&!A.Taller&&
            !A.Salir&&!A.Sonido.IsValid()&&A.Panel.IsEmpty()&&A.Historial.Num()==P.Historial&&
            A.Vista->Libro->Corazon->Recuerdo.Num()==P.Memoria;
    };
    auto MismoRelato=[&](bool Pausa,bool Voz){
        const auto R=P.Relato.Pin();
        return R&&A.Vista&&A.Vista->Relato==R&&R->Frase==P.Frase&&FMath::Abs(R->T-P.T)<.002&&
            R->Pausa==Pausa&&R->Voz==Voz&&R->Audio.IsValid()==Voz&&R->Onda.IsValid()==Voz;
    };
    auto Destino=[&](const TCHAR* Id,int32 N){
        return FAstraCaminos::Activo(A)&&A.Caminos->Pos.Id==Id&&A.Caminos->Pos.Paso==N;
    };
    auto Taller=[&](const TCHAR* Id,int32 N,const TCHAR* Panel){
        int32 I=INDEX_NONE;
        const auto* Marca=A.Caminos?A.Caminos->Red.Paso(Id,N):nullptr;
        return Marca&&A.Taller&&!A.Vista&&!FAstraCaminos::Activo(A)&&A.Panel==Panel&&
            AstraTaller::Posicion(A,I)==Id&&I==N-1&&FMath::Abs(A.RelojMesa-Marca->Inicio)<.002&&
            A.RegresosCardio.Num()==1&&A.Sonido.IsValid()&&A.Onda.IsValid();
    };
    if(F==0){
        P=FPrueba();
        A.Ir(TEXT("corazon mitral"));
        Verifica(Nodo(TEXT("mitral"))&&Origen(A),TEXT("Apertura de la mitral dentro del libro"));
        if(!Nodo(TEXT("mitral")))return true;
    }
    if(F==3){
        const auto C=FAstraEstudioCorazon::De(A);
        if(!C){Verifica(false,TEXT("Libro activo antes de la locución"));return true;}
        const auto& Inicios=C->N().Inicios;
        P.ConVoz=Inicios.IsValidIndex(7)&&A.Vista->Libro->CargarVoz(A,*A.Vista,TEXT("libro_corazon"),
            FMath::Lerp(Inicios[6],Inicios[7],.35));
        Verifica(P.ConVoz&&A.Vista->Relato&&A.Vista->Relato->Audio.IsValid()&&
            A.Vista->Relato->Frase==C->N().Primera+6,TEXT("Locución instalada dentro de la séptima frase de la mitral"));
        Marcar();
        A.Ir(TEXT("red taller_cardio@16"));
        Verifica(Destino(TEXT("taller_cardio"),16)&&A.RegresosCardio.IsEmpty(),
            TEXT("Consultar la ficha de cine RM todavía no crea un regreso"));
        A.Tecla(EKeys::Escape);
        Verifica(MismoLibro(TEXT("mitral"))&&!FAstraCaminos::Activo(A)&&(!P.ConVoz||MismoRelato(false,true)),
            TEXT("Esc en la red conserva la voz y el punto de lectura"));
    }
    if(F==6){
        const auto C=FAstraEstudioCorazon::De(A);
        if(!C){Verifica(false,TEXT("Libro activo antes de F4"));return true;}
        Marcar();
        FAstraEstudioCorazon::Teclado(A,EKeys::F4,false);
        Verifica(C->Hoja==4&&C->Consulta&&(!P.ConVoz||MismoRelato(true,true)),
            TEXT("F4 pone en pausa el relato durante la lectura"));
        // Respuesta local de prueba. Se usa el botón de resultados sin enviar consultas.
        C->Busqueda.Resultados.Reset();C->Entrada=TEXT("cine RM");C->Resultado=0;
        auto& R=C->Busqueda.Resultados.AddDefaulted_GetRef();
        R.Id=TEXT("taller_cardio");R.Origen=TEXT("atlas");R.Orden=16;
        R.Titulo=TEXT("Cine RM");R.Comando=TEXT("red taller_cardio@16");
        A.Tocar(TEXT("ver.cor.destino"));
        Verifica(Destino(TEXT("taller_cardio"),16)&&C->Hoja==0&&
            (!P.ConVoz||(A.Caminos->Reanudar&&MismoRelato(false,true))),
            TEXT("Abrir el resultado F4 conserva el instante y la intención de continuar"));
        if(!Destino(TEXT("taller_cardio"),16))return true;
    }
    if(F==8){
        A.Tecla(EKeys::Enter);
        const auto R=P.Relato.Pin();
        Verifica(Taller(TEXT("taller_cardio"),16,TEXT("lupa_cardio"))&&A.Cap().Id==TEXT("c_resonancia")&&
            (!P.ConVoz||(R&&!R->Audio.IsValid()&&!R->Onda.IsValid()&&R->T==P.T)),
            TEXT("Cine RM en la frase 16 con audio exclusivo del taller"));
        if(!A.Taller)return true;
        A.Tocar(TEXT("tutor.pausa"));
    }
    if(F==11){
        Verifica(Visible(TEXT("volver.corazon"))&&Visible(TEXT("tutor.libre")),
            TEXT("Cabecera de la guía con regreso al corazón y exploración libre"));
        Foto(TEXT("retorno_01_cine_guia"));
    }
    if(F==13){
        const int32 Antes=AstraCineRM::FaseDePrueba(A);
        A.Tocar(TEXT("tutor.libre"));
        const int32 Despues=AstraCineRM::FaseDePrueba(A);
        Verifica(!A.Taller&&A.RelojMesa<0.&&Antes==15&&Antes==Despues,
            FString::Printf(TEXT("Cine RM al soltar la guía, fase %d antes y %d después"),Antes,Despues));
    }
    if(F==16){
        Verifica(Visible(TEXT("volver.corazon"))&&Visible(TEXT("tutor.iniciar")),
            TEXT("La exploración libre ofrece regreso y reinicio de la guía"));
        A.Tocar(TEXT("volver.corazon"));
        const auto C=FAstraEstudioCorazon::De(A);
        Verifica(MismoLibro(TEXT("mitral"))&&C&&C->Entrada==TEXT("cine RM")&&
            C->Busqueda.Resultados.IsValidIndex(C->Resultado)&&
            C->Busqueda.Resultados[C->Resultado].Comando==TEXT("red taller_cardio@16"),
            TEXT("El botón recupera la mitral, el historial y el resultado elegido en F4"));
        if(P.ConVoz)Verifica(MismoRelato(false,true),TEXT("El relato recupera frase, segundo y fuente de audio"));
    }
    if(F==19){
        if(P.ConVoz)Verifica(A.Vista&&A.Vista->Relato&&A.Vista->Relato->T>P.T,
            TEXT("El reloj de la mitral avanza después de regresar"));
        Foto(TEXT("retorno_02_mitral"));
    }
    if(F==22){
        A.Ir(TEXT("corazon ecg_3"));
        Verifica(Nodo(TEXT("ecg_3")),TEXT("Apertura de la etapa 3 del ECG"));
        if(!Nodo(TEXT("ecg_3")))return true;
        A.Tocar(TEXT("ver.ecg.canal.7"));A.Tocar(TEXT("ver.ecg.reloj"),.643);
        P.ECG=A.Vista->Libro->Corazon->Electro.Seleccion();Marcar();
        Verifica(!P.ECG.IsEmpty()&&!A.Vista->Relato,TEXT("Canal y muestra del ECG bajo control manual"));
    }
    if(F==25){
        A.Ir(TEXT("red taller_aire@7"));A.Tocar(TEXT("red.ir"));
        Verifica(Taller(TEXT("taller_aire"),7,TEXT("lupa_aire"))&&A.LupaAire&&A.Cap().Id==TEXT("p_presion"),
            TEXT("Desde el ECG al taller de aire en la frase 7"));
        if(!A.Taller)return true;
    }
    if(F==28){
        A.Tocar(TEXT("ver.ubicacion"));
        Verifica(A.Vista&&A.Taller&&A.RegresosCardio.Num()==1,TEXT("Mapa superpuesto al taller de aire"));
        if(A.Vista)A.Tecla(EKeys::Escape);
        Verifica(!A.Vista&&A.Taller&&A.RegresosCardio.Num()==1,TEXT("Esc cierra primero el mapa"));
    }
    if(F==30){
        A.Tecla(EKeys::Escape);
        Verifica(MismoLibro(TEXT("ecg_3"))&&!A.Vista->Relato&&
            A.Vista->Libro->Corazon->Electro.PasoActual()==3&&A.Vista->Libro->Corazon->Electro.Seleccion()==P.ECG,
            TEXT("El segundo Esc recupera el mismo canal, muestra y etapa del ECG sin iniciar una voz"));
    }
    if(F==33)Foto(TEXT("retorno_03_ecg"));
    if(F==35)A.Ir(TEXT("corazon mitral"));
    if(F==38){
        if(!Nodo(TEXT("mitral"))){Verifica(false,TEXT("Mitral activa para el control manual"));return true;}
        const auto C=FAstraEstudioCorazon::De(A);
        if(!A.Vista->Libro->Anclas.IsEmpty())A.Tocar(TEXT("ver.cor.id.0"));
        A.Tocar(TEXT("ver.cor.mas"));A.Tocar(TEXT("ver.cor.aj.latido"),.43);
        AstraPerspectiva::Movimiento(A,TEXT("ver.girar"),FVector2D(31.,-15.));
        P.Giro=A.Vista->Giro;P.Elevacion=A.Vista->Elevacion;P.Zoom=C->Zoom;
        P.Pieza=C->Pieza;P.Marcador=C->Marcador;P.Fase=C->FaseManual;Marcar();
        Verifica(P.Fase>0.&&P.Zoom>1.&&P.Giro!=0.&&P.Elevacion!=0.&&C->Parado,
            TEXT("Mitral ampliada, girada y detenida en una fase manual"));
        A.Ir(TEXT("red taller_musculo@14"));A.Tocar(TEXT("red.ir"));
        Verifica(Taller(TEXT("taller_musculo"),14,TEXT("lupa_musculo"))&&A.LupaMusculo&&
            A.Cap().Id==TEXT("m_fibras"),TEXT("La regla del músculo ya existe al entrar directamente en la frase 14"));
        if(!A.Taller)return true;
    }
    if(F==41)Foto(TEXT("retorno_04_musculo"));
    if(F==43){
        A.Tecla(EKeys::F6);
        const auto C=FAstraEstudioCorazon::De(A);
        Verifica(MismoLibro(TEXT("mitral"))&&C&&C->FaseManual==P.Fase&&C->Parado&&C->Zoom==P.Zoom&&
            C->Marcador==P.Marcador&&C->Pieza==P.Pieza&&A.Vista->Giro==P.Giro&&A.Vista->Elevacion==P.Elevacion,
            TEXT("F6 devuelve la selección, giro, aumento y fase manual de la mitral"));
    }
    if(F==46){
        if(!Nodo(TEXT("mitral"))){Verifica(false,TEXT("Libro activo para probar el regreso previo"));return true;}
        if(P.ConVoz){A.Tocar(TEXT("ver.cor.voz"));A.Tocar(TEXT("ver.cor.voz"));}
        Marcar();
        A.Volver=MakeShared<FAstraRetorno>();A.Volver->Clave=TEXT("p_aire");A.Volver->Seg=23.25;
        P.Previo=A.Volver;
        A.Ir(TEXT("red p_aire@6"));
        Verifica(Destino(TEXT("p_aire"),6)&&!A.Caminos->Reanudar&&(!P.ConVoz||MismoRelato(true,true)),
            TEXT("La red respeta una pausa solicitada antes de abrirla"));
        A.Tocar(TEXT("red.ir"));
        Verifica(!A.Volver&&A.RegresosCardio.Num()==1&&A.Cap().Id==TEXT("p_aire")&&
            A.E.Frase==5&&A.Sonido.IsValid(),TEXT("Clase de aire en la frase 6 con regreso independiente"));
    }
    if(F==49){
        A.Tecla(EKeys::Escape);
        Verifica(MismoLibro(TEXT("mitral"))&&A.Volver&&P.Previo.Pin()==A.Volver&&A.Volver->Seg==23.25&&
            (!P.ConVoz||MismoRelato(true,true)),TEXT("Se recuperan el regreso anterior y la locución pausada"));
        A.Volver.Reset();
    }
    if(F==52){
        if(!Nodo(TEXT("mitral"))||!A.Caminos){Verifica(false,TEXT("Punto de partida para fallos controlados"));return true;}
        if(P.ConVoz){
            Verifica(MismoRelato(true,true),TEXT("El reloj sigue inmóvil hasta pedir Continuar"));
            A.Tocar(TEXT("ver.cor.voz"));
            Verifica(MismoRelato(false,true),TEXT("Continuar usa la voz recuperada desde el segundo guardado"));
        }
        const bool Invalido=AstraEnlaceRed::Abrir(A,A.Caminos->Red,TEXT("taller_cardio"),999);
        Verifica(!Invalido&&MismoLibro(TEXT("mitral")),TEXT("Un paso inválido no altera el libro ni crea un regreso"));
        const bool Abierto=Visitar(A,[&](){
            TGuardValue<bool> Silencio(A.Silenciar,true);
            A.Ver(A.Indice.FindRef(TEXT("p_aire")),1.);
            return false; // Fallo simulado tras desmontar la perspectiva.
        });
        Verifica(!Abierto&&MismoLibro(TEXT("mitral"))&&(!P.ConVoz||MismoRelato(false,true)),
            TEXT("Una apertura fallida después de Ver repone el libro y la voz sin dejar una visita"));
    }
    if(F==55&&P.ConVoz){
        A.Tocar(TEXT("paseo.voz"));Marcar();
        A.Ir(TEXT("red taller_cardio@7"));A.Tocar(TEXT("red.ir"));
        Verifica(Taller(TEXT("taller_cardio"),7,TEXT("lupa_cardio")),TEXT("El silencio local del libro no silencia el taller"));
        A.Tocar(TEXT("atras"));
        Verifica(MismoLibro(TEXT("mitral"))&&MismoRelato(false,false),TEXT("El regreso respeta la voz silenciada del libro"));
    }
    return F>=58;
}
#endif
}
