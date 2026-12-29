#pragma once
#include "AstraVolumen.h"
#include "AstraMapa.h"
#include "AstraModelo.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Styling/SlateBrush.h"
#include "GameFramework/Actor.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraActor.h"

class ACirculacion;
class SAstraPantalla;
struct FAstraPintor;
namespace AstraSitio{struct FEstado;}
struct FAstraTexto {
    FString Id,Titulo,Bajada,Tipo,Seccion,Caso,Imagen,Grupo,Credito,Alteracion,Evidencia;
    TArray<FString> Frases,Fuentes,Urls;
    TArray<double> Inicio,Via;
    TArray<int32> Etapa;
    double Duracion=0;
};
struct FAstraPick { FSlateRect Caja; FString Codigo; };
struct FAstraConsulta;
struct FAstraGrabador;
struct FAstraAtlas : TSharedFromThis<FAstraAtlas>
{
    ACirculacion* A=nullptr;
    TWeakObjectPtr<ACameraActor> Cam;
    TWeakObjectPtr<UProceduralMeshComponent> Malla;
    TWeakObjectPtr<UStaticMeshComponent> S[10],G[10];
    TStrongObjectPtr<UMaterialInterface> Mats[10],PrevMats[10];
    TStrongObjectPtr<UMaterialInterface> FibrasMusculo;
    bool FibrasActivas=true;
    bool AcabadoMuscular(bool nuevo);
    TArray<int32> UltimaCapa;
    bool FueVisible[10]={},FueFantasma[10]={};
    FTransform PreCam;
    double PreRapidez=0,PreEst=1,PreGrado=0,PreFC=72;
    int32 PreModo=0;
    bool PreIsq=false;
    TSharedPtr<class SWidget> Pantalla;
    TMap<FString,AstraDatos::FObjeto> Contratos;
    TArray<FAstraTexto> Capitulos;
    TMap<FString,int32> Indice;
    TArray<int32> Menu;
    TArray<AstraDatos::FObjeto> Temas;
    TMap<FString,AstraDatos::FObjeto> Practicas;
    TArray<int32> Itinerario;
    int32 RutaActiva=-1,TemaSeleccionado=0;
    bool ContinuoPrevio=true,GuiaVista=false,SigueTaller=false;
    TArray<TPair<int32,double>> Historial;
    int32 Actual=0,Origen=0,Desplazamiento=0,InicioTC=0,InicioRecursos=0;
    FAstraDibujo E;
    FAstraMapa Mapa;
    TSharedPtr<struct FAstraLupaRenal> LupaRenal;
    TSharedPtr<struct FAstraLupaMusculo> LupaMusculo;
    TSharedPtr<struct FAstraCineRM> CineRM;
    TSharedPtr<struct FAstraPlano> Inserto;
    TSharedPtr<struct FAstraArbol> Arbol;
    TSharedPtr<struct FAstraAire> LupaAire;
    TSharedPtr<struct FAstraCaminos> Caminos;
    TSharedPtr<struct FAstraEvidencia> Evidencia;
    TSharedPtr<struct FAstraTaller> Taller;
    TSharedPtr<struct FAstraMesaRA> MesaRA;
    TMap<FString,AstraDatos::FObjeto> Vinculos,Medicacion;
    FString Contexto,ContextoPrevio;
    TArray<FString> RegistroContexto;
    int32 PaginaRelacion=0;
    double RelojMesa=-1.,SondaPH=-1.;
    bool CompararPH=true;
    FString Vinculo(const FString& Nombre)const;
    bool Explorar(const FString& Orden,double Frac);
    AstraDatos::FSerie TC;
    TSharedPtr<struct FAstraTriplano> Cruce;
    TSharedPtr<struct FAstraProteinas> Proteinas;
    AstraVital::FSistema Sistema;
    AstraVital::FAjuste Base;
    TSharedPtr<FAstraConsulta> Indagador;
    TSharedPtr<struct FAstraIndiceGuias> IndiceGuias;
    TSharedPtr<FAstraGrabador> Grabador;
    TArray<TPair<float,float>> Traza;
    TArray<double> FuerzaRana,DebilRana;
    int32 Frame=0;
    double RelojSonoro=-1.;
    double Tiempo=0,Deuda=0,Zoom=1,Giro=0,Elevacion=0,PanelW=0,Precarga=0,Tasa=1,
        Ancho=1600,Alto=900,Columna=275,Alfa=0,Vuelo=0,Rana=0;
    FVector2D MoverFoto=FVector2D::ZeroVector;
    FVector CentroActual=FVector::ZeroVector;
    double DistActual=0,YawActual=-90,PitchActual=0;
    bool Pausa=false,Voz=true,Auto=true,Salir=false,IgnorarEsc=false,Restaurando=false,
        Fijar=false,Silenciar=false,Arrastre=false,VistaLimpia=false,OcultarTexto=false,VerCapas=true,
        Estudio=false,VistaCompleta=false,Manual=false,InicioListo=false,Ayuda=false;
    FString GrupoActual,SeccionActual,Panel,Consulta,Estado,IdFoto,ClaveForzada,CodigoDirecto;
    TArray<int32> Coincidencias;
    TArray<FString> Respuesta;
    TArray<uint8> Audio;
    TStrongObjectPtr<UAudioComponent> Sonido;
    TStrongObjectPtr<USoundWaveProcedural> Onda;
    TStrongObjectPtr<UTexture2D> Foto;
    FSlateBrush PincelFoto,PincelTC;
    TStrongObjectPtr<UTexture2D> TexturaRM;
    FSlateBrush PincelRM;
    FString LeyendaRM;
    int32 CorteRM=-1;
    bool MascaraRM=true;
    double PasoSangre=0.;
    bool CapaConjunto(const FString& Clave)const;
    void Conjunto();
    TSharedPtr<AstraSitio::FEstado> Sitio;
    TSharedPtr<struct FAstraInventario> Inventario;
    FString FiltroPieza;
    void AbrirPiezas(const FString& Entrada);
    void FiltrarPiezas();
    void Pieza3D();
    bool MandoPieza(const FString& Codigo);
    void MicroTC();
    void Resonancia();
    void Ecografia();
    TSharedPtr<struct FAstraPerspectiva> Vista;
    TSharedPtr<struct FAstraOperacion> Operacion;
    bool CicloAislado(TArray<FAstraFlujo>& Serie)const;
    void MostrarZonaParalela(FAstraPerspectiva& Region,int Esqueleto);
    TSharedPtr<struct FAstraOrigenParalelo> EscalaVolver;
    TSharedPtr<struct FAstraRetorno> Volver;
    // Las visitas externas al libro no reemplazan el regreso del visor de destino.
    TArray<TSharedPtr<struct FAstraRegresoCardio>> RegresosCardio;
    AstraDatos::FObjeto Orientacion;
    void Orientar(double Dt);
    int32 NumeroDePiezasFoco()const;
    void ActualizarPiezasFoco(TArray<FColor>&& Colores);
    TArray<FAstraPick> Areas;
    TMap<FString,bool> Capas;
    FAstraTexto& Cap(){return Capitulos[Actual];}
    const FAstraTexto& Cap()const{return Capitulos[Actual];}
    bool Abrir(ACirculacion* Actor,const FString& Clave);
    void Cerrar();
    void Paso(double Dt);
    void Ver(int32 K,double Desde=0);
    void Ir(const FString& Clave);
    void Tocar(const FString& Codigo,double Frac=.5);
    void PararVoz();
    void IniciarVoz();
    void CambiarPausa();
    void MoverTiempo(double Ahi);
    void PrepararMenu();
    void CargarImagen(const FString& Key);
    void ConfigurarMundo();
    void Dibujar();
    void Escenario(double Dt);
    void Proyectar(double Dt);
    void Anatomia();
    void Ensayar(double Dt);
    void IniciarPrueba();
    void Capturar(int32 W,int32 H,const TArray<FColor>& Pix);
    void FinalizarCaptura();
    void Consultar(const FString& Texto);
    void Procedimiento();
    void Renal();
    void Respiracion();
    void Banco();
    void BibliotecaTC();
    void EscucharRana();
    void ActualizarSeleccion();
    void Tecla(FKey K);
    bool Capaz(const FString& C)const{auto* B=Capas.Find(C);return !B||*B;}
};
FString AstraNormaliza(const FString& X);
TSharedRef<SWidget> AstraCreaPantalla(const TSharedRef<FAstraAtlas>& Atlas);
