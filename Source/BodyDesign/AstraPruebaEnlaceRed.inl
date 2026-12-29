#pragma once

#include "AstraEnlaceRed.h"
#include "AstraRedLocal.h"
#include "AstraAtlas.h"
#include "AstraTaller.h"
#include "AstraSitio.h"
#include "AstraFormas.h"
#include "AstraReto.h"
#include "AstraTriplano.h"
#include "AstraPerspectiva.h"
#include "AstraReferencias3D.h"
#include "AstraProteinas.h"

// Solo para la prueba local del visor. Paso toma un índice de cuadro relativo,
// empezando en cero. El motor sigue avanzando y pintando entre llamadas.
// El resultado true significa fin de la secuencia. Los fallos se notifican en V.
namespace AstraPruebaEnlaceRed
{
    using FPrueba=TFunctionRef<void(bool,const FString&)>;
    using FFoto=TFunctionRef<void(const FString&)>;
    struct FCaso { const TCHAR* Id; int32 N; };
    static constexpr FCaso Casos[]={
        {TEXT("m_paso"),18},
        {TEXT("p_virus"),3},
        {TEXT("fx_m_anemia"),5},
        {TEXT("p_oido"),4},
        {TEXT("p_malpighi"),3},
        {TEXT("p_cirugia"),3},
        {TEXT("sistema:musculo"),0},
        {TEXT("curso:oxigeno"),0},
        {TEXT("estudio:m_anemia"),0},
        {TEXT("taller_estudio_p_bronquio"),2},
        {TEXT("taller_molecula_v_endocrino_hipo"),7},
        {TEXT("taller_musculo"),10},
        {TEXT("taller_formas"),6},
        {TEXT("taller_mesa"),5},
        {TEXT("taller_arbol"),7},
        {TEXT("taller_aire"),6},
        {TEXT("taller_cardio"),7},
        {TEXT("taller_renal"),7},
        {TEXT("pieza:0"),0},
        {TEXT("pieza:2247"),0},
        {TEXT("tc:vertebrae_T8"),0},
        {TEXT("tc:brain"),0},
        {TEXT("tc:kidney_left"),0},
        {TEXT("corte_kidney_right"),11},
        {TEXT("zona_musculo"),4},
        {TEXT("ensayo_radio"),6},
        {TEXT("proteina_bomba"),34},
        {TEXT("proteina_falciforme"),58},
        {TEXT("pregunta:proteina_falciforme:75"),0},
        {TEXT("pregunta:proteina_bomba:34"),0},
        {TEXT("pregunta:zona_musculo:5"),0},
        {TEXT("pregunta:ensayo_radio:7"),0},
        {TEXT("pregunta:corte_vertebrae_T8:10"),0},
        {TEXT("proteina_pepsina"),2},
        {TEXT("metodo:C01"),0},
        {TEXT("p_aire"),0}
    };
    static constexpr int32 CuadrosPorCaso=12;
    static constexpr int32 Cantidad=static_cast<int32>(sizeof(Casos)/sizeof(Casos[0]));

    inline FAstraRelato* Relato(FAstraAtlas& A)
    {
        if(A.Proteinas)return A.Proteinas.Get();
        if(A.Vista)return A.Vista->Relato.Get();
        return AstraVozDeCorte(A);
    }
    inline bool Coincide(FAstraAtlas& A,const FAstraRedLocal& R,const FString& Id,int32 N)
    {
        int32 Actual=INDEX_NONE;
        const FString Visto=AstraEnlaceRed::Aqui(A,R,Actual);
        return Visto.Equals(Id,ESearchCase::CaseSensitive)&&Actual==N;
    }
    inline void Catalogo(const FAstraRedLocal& R,FPrueba V)
    {
        // Contrastar todos los nodos y pasos sin abrir miles de pantallas.
        const auto J=AstraDatos::Leer(TEXT("red_atlas.json"));
        if(!J||!J->HasTypedField<EJson::Array>(TEXT("nodos")))
        {
            V(false,TEXT("No está disponible el índice de la red"));
            return;
        }
        TSet<FString> Tipos;
        int32 Fallos=0,Pasos=0,Nodos=0,Metodos=0;
        for(const auto& Registro:J->GetArrayField(TEXT("nodos")))
        {
            const FString Id=AstraDatos::Cadena(Registro->AsObject(),TEXT("id"));
            const auto* F=R.Nodo(Id);
            if(!F||!F->Id.Equals(Id,ESearchCase::CaseSensitive)){++Fallos;continue;}
            ++Nodos;
            Tipos.Add(F->Tipo);
            const bool Directo=F->Tipo!=TEXT("metodo");
            if(!Directo)++Metodos;
            bool Bien=AstraEnlaceRed::Admite(R,Id,0)==Directo;
            Bien&=!AstraEnlaceRed::Admite(R,Id,-1);
            Bien&=!AstraEnlaceRed::Admite(R,Id,F->Pasos.Num()+1);
            for(const auto& Frase:F->Pasos)
            {
                ++Pasos;
                Bien&=AstraEnlaceRed::Admite(R,Id,Frase.N);
            }
            if(!Bien)
            {
                if(Fallos<8)V(false,FString(TEXT("Revisar admisión de "))+Id);
                ++Fallos;
            }
        }
        V(Fallos==0&&Nodos==R.Cantidad()&&Tipos.Num()==25&&Metodos>0&&Pasos>0,
            FString::Printf(TEXT("Red completa · %d nodos · %d tipos · %d pasos · %d métodos informativos · %d fallos"),
                Nodos,Tipos.Num(),Pasos,Metodos,Fallos));
    }

    inline void Negativos(FAstraAtlas& A,const FAstraRedLocal& R,FPrueba V)
    {
        const int32 K=A.Actual;
        const double T=A.Tiempo;
        const FString P=A.Panel;
        const bool Silencio=A.Silenciar;
        const FCaso Invalidos[]={
            {TEXT("pieza:0"),1},{TEXT("pieza:-1"),0},{TEXT("pieza:2248"),0},
            {TEXT("tc:vertebrae_t8"),0},{TEXT("tc:mascara_ausente"),0},
            {TEXT("pregunta:proteina_bomba:34"),34},{TEXT("zona_musculo"),6},
            {TEXT("m_paso"),-1},{TEXT("m_paso"),9999},{TEXT("m_paso@18"),0},
            {TEXT("pieza 2172"),0},{TEXT("metodo:C01"),0},{TEXT(""),0}
        };
        bool Seguro=true;
        for(const auto& X:Invalidos)
        {
            Seguro&=!AstraEnlaceRed::Admite(R,X.Id,X.N);
            Seguro&=!AstraEnlaceRed::Abrir(A,R,X.Id,X.N);
        }
        V(Seguro&&A.Actual==K&&A.Tiempo==T&&A.Panel==P&&A.Silenciar==Silencio,
            TEXT("Los ID no canónicos y pasos inexistentes no mueven el visor"));
    }

    inline void ComprobarVista(FAstraAtlas& A,const FAstraRedLocal& R,const FAstraRedLocal::FNodo& F,int32 N,FPrueba V)
    {
        const FString Id=F.Id;
        const auto Tiene=[&](const TCHAR* Codigo)
        {
            return A.Areas.ContainsByPredicate([&](const FAstraPick& Seleccion){return Seleccion.Codigo==Codigo;});
        };
        if(F.Tipo==TEXT("curso"))
        {
            V(A.RutaActiva>=0&&A.Itinerario.Num()>1&&A.Itinerario[0]==A.Actual&&
                Coincide(A,R,F.Base,1),TEXT("La ruta inicia su clase ")+F.Base);
            return;
        }
        const int32 Paso=N>0?N:F.Pasos.IsEmpty()?0:1;
        V(Coincide(A,R,Id,Paso),FString::Printf(TEXT("Destino y paso visibles %s · %d"),*Id,Paso));
        if(F.Tipo==TEXT("pregunta"))
        {
            const auto* G=Relato(A);
            V(G&&G->Nombre==F.Base&&G->Pausa&&G->Frase==F.N-1&&G->Ejercicio&&G->Ejercicio->Opcion==INDEX_NONE&&
                Tiene(TEXT("reto.op.0"))&&Tiene(TEXT("reto.op.1"))&&Tiene(TEXT("reto.op.2"))&&!Tiene(TEXT("reto.copiar")),
                TEXT("La pregunta mantiene su imagen y oculta la solución ")+Id);
        }
        else if(F.Tipo==TEXT("pieza"))
        {
            V(A.Panel==TEXT("piezas")&&A.FiltroPieza==FString::FromInt(F.Pieza)&&
                (F.Pieza==2247||A.E.Organos.Contains(F.Pieza)),TEXT("Inventario y superficie o corte de referencia ")+Id);
        }
        else if(F.Tipo==TEXT("tc")||F.Tipo==TEXT("corte"))
        {
            const FString Mascara=Id.Mid(F.Tipo==TEXT("tc")?3:6);
            bool Bien=A.Panel==TEXT("tc")&&A.Cruce&&A.TC.Lista.IsValidIndex(A.TC.Activo)&&
                A.Cruce->Id.Equals(Mascara,ESearchCase::CaseSensitive)&&
                A.TC.Lista[A.TC.Activo].Id.Equals(Mascara,ESearchCase::CaseSensitive)&&
                A.Cruce->Serie==A.TC.CasoActivo;
            if(Bien)for(const auto& Hoja:A.Cruce->Hoja)Bien&=Hoja.Foto.IsValid();
            if(Bien&&F.Tipo==TEXT("tc"))Bien=A.TC.Mascara&&!A.Cruce->Curso;
            if(Bien&&F.Tipo==TEXT("corte"))
            {
                const auto* G=Relato(A);
                Bien=G&&G->Nombre==Id&&G->Frase==N-1;
                if(Id==TEXT("corte_kidney_right")&&N==11)
                    Bien&=A.Cruce->Plano==1&&!A.TC.Mascara&&A.Cruce->Punto.Z==229&&
                        FMath::IsNearlyEqual(AstraMpr::Distancia(A.Cruce->Marca[0],A.Cruce->Marca[1]),19.5,.0001);
            }
            V(Bien,TEXT("Serie exacta y tres imágenes de la TC ")+Id);
        }
        else if(F.Tipo==TEXT("sistema"))
            V(A.Panel==TEXT("ficha")&&A.Cap().Id==F.Base&&A.Contratos.Contains(A.Cap().Grupo),TEXT("Entradas y salidas ")+Id);
        else if(F.Tipo==TEXT("estudio"))
            V(A.Panel==TEXT("aula.publicacion")&&!A.Taller&&A.Vinculo(TEXT("alteracion"))==F.Patologia&&
                A.PaginaRelacion==0,TEXT("Ficha clínica sin selección previa ")+Id);
        else if(F.Tipo==TEXT("lectura")||F.Tipo==TEXT("molecula")||F.Tipo==TEXT("taller"))
        {
            int32 I=INDEX_NONE;
            const FString EnCurso=AstraTaller::Posicion(A,I);
            bool Bien=A.Taller&&A.Panel==F.Panel&&EnCurso==Id&&A.Cap().Id==F.Base&&I==N-1;
            if(F.Tipo==TEXT("molecula"))Bien&=AstraSitio::Comprobar(A)&&AstraSitio::Clave(A)==F.Base;
            if(F.Id==TEXT("taller_formas"))Bien&=AstraFormas::Leer(A).Valida;
            if(F.Id==TEXT("taller_mesa"))Bien&=A.MesaRA.IsValid();
            V(Bien,TEXT("Guía activa sobre el instrumento o gráfico ")+Id);
        }
        else if(F.Tipo==TEXT("zona")||F.Tipo==TEXT("ensayo")||F.Tipo==TEXT("proteina"))
        {
            const auto* G=Relato(A);
            bool Bien=G&&G->Nombre==Id&&G->Frase==N-1&&!G->Ejercicio&&A.Cap().Id==F.Base;
            if(F.Tipo==TEXT("ensayo"))Bien&=A.Vista&&A.Vista->Comparando&&
                Id==FString(TEXT("ensayo_"))+AstraContraste::Caso(A.Vista->Caso).Clave;
            if(F.Tipo==TEXT("zona"))Bien&=A.Vista&&!A.Vista->Comparando;
            if(F.Tipo==TEXT("proteina"))Bien&=A.Proteinas.IsValid();
            if(Id==TEXT("proteina_pepsina"))Bien&=A.Proteinas&&A.Proteinas->Curso==TEXT("pepsina")&&
                A.Proteinas->Capitulo==TEXT("v_digestivo_acido");
            V(Bien,TEXT("Imagen y tiempo local del recorrido ")+Id);
        }
        else V(A.Cap().Id==Id&&A.E.Frase==Paso-1&&A.Panel.IsEmpty()&&!A.Taller&&!A.Cruce&&!A.Vista&&!A.Proteinas,
               TEXT("Clase en su escena sin paneles heredados ")+Id);
    }

    inline void ComprobarCambio(FAstraAtlas& A,const FAstraRedLocal& R,const FAstraRedLocal::FNodo& F,FPrueba V)
    {
        const FString Id=F.Id;
        if(F.Tipo==TEXT("pregunta")&&FAstraReto::Activo(A))
        {
            A.Tocar(TEXT("reto.ver"));
            const auto* G=Relato(A);
            V(G&&!G->Ejercicio&&G->Inicio.IsValidIndex(F.N-1)&&FMath::Abs(G->T-G->Inicio[F.N-1])<.001&&
                Coincide(A,R,F.Base,F.N),TEXT("Desde el ejercicio a su frase exacta ")+Id);
        }
        else if(Id==TEXT("pieza:0"))
        {
            A.Tocar(TEXT("pieza.2172"));
            V(A.FiltroPieza==TEXT("0")&&Coincide(A,R,TEXT("pieza:2172"),0),
                TEXT("La selección de inventario prevalece sobre el filtro anterior"));
        }
        else if(F.Tipo==TEXT("curso"))
        {
            A.Tocar(TEXT("aula.rutas"));
            V(Coincide(A,R,Id,0),TEXT("El selector de cursos devuelve la ruta activa"));
        }
        else if(F.Tipo==TEXT("estudio"))
        {
            A.Tocar(TEXT("evidencia.abrir"));
            V(A.Evidencia&&Coincide(A,R,Id,0),TEXT("El detalle conserva la publicación activa"));
        }
        else if(F.Tipo==TEXT("tc"))
        {
            A.Tocar(TEXT("mpr.volver"));
            V(!A.Cruce&&Coincide(A,R,Id,0),TEXT("La biblioteca conserva la misma máscara ")+Id);
        }
        else if(F.Tipo==TEXT("corte"))
        {
            A.Tocar(TEXT("mpr.detener"));
            V(Coincide(A,R,FAstraRedLocal::IdTC(Id.Mid(6)),0),TEXT("Del relato a la máscara libre ")+Id);
        }
        else if(F.Tipo==TEXT("zona")||F.Tipo==TEXT("ensayo"))
        {
            A.Tocar(TEXT("paseo.libre"));
            V(Coincide(A,R,Id,0),TEXT("El modelo sin voz conserva su identidad ")+Id);
            if(F.Tipo==TEXT("zona")&&A.Vista&&A.Vista->Referencias&&!A.Vista->Referencias->Senales.IsEmpty())
            {
                const int32 Pieza=A.Vista->Referencias->Senales[0].Id;
                A.Tocar(TEXT("ver.punto.0"));
                V(Coincide(A,R,FAstraRedLocal::IdPieza(Pieza),0),TEXT("Reconoce la pieza enfocada en la región"));
            }
        }
        else if(A.Taller)
        {
            A.Tocar(TEXT("tutor.libre"));
            FString Esperado=Id;
            if(F.Tipo==TEXT("lectura"))Esperado=FAstraRedLocal::IdEstudio(F.Patologia);
            else if(Id==TEXT("taller_formas"))Esperado=FAstraRedLocal::IdPieza(AstraFormas::Leer(A).Id);
            else if(Id==TEXT("taller_mesa")&&A.TC.Lista.IsValidIndex(A.TC.Activo))
                Esperado=FAstraRedLocal::IdTC(A.TC.Lista[A.TC.Activo].Id);
            V(!A.Taller&&!Esperado.IsEmpty()&&Coincide(A,R,Esperado,0),TEXT("Exploración manual después de ")+Id);
        }
    }

    inline bool Paso(FAstraAtlas& A,const FAstraRedLocal& R,int32 F,FPrueba V,FFoto Foto,bool Completa=false)
    {
        if(F<0)return false;
        if(F>=CuadrosPorCaso*Cantidad)return true;
        if(!R.Lista()||!A.Capitulos.IsValidIndex(A.Actual)||A.Grabador)
        {
            V(false,TEXT("La prueba requiere visor y red cargados, sin grabador"));
            return true;
        }
        if(F==0)
        {
            if(Completa)Catalogo(R,V);
            Negativos(A,R,V);
        }
        const int32 I=F/CuadrosPorCaso;
        const int32 Momento=F%CuadrosPorCaso;
        const FCaso& C=Casos[I];
        const FString Id=C.Id;
        const auto* Nodo=R.Nodo(Id);
        if(!Nodo)
        {
            if(Momento==0)V(false,TEXT("Falta el destino de prueba ")+Id);
            return false;
        }
        if(Momento==0)
        {
            const bool DebeAbrir=Nodo->Tipo!=TEXT("metodo");
            const bool Silencio=A.Silenciar;
            const bool Voz=A.Voz;
            const bool Admite=AstraEnlaceRed::Admite(R,Id,C.N);
            const bool Abre=AstraEnlaceRed::Abrir(A,R,Id,C.N);
            V(Admite==DebeAbrir&&Abre==DebeAbrir&&A.Silenciar==Silencio&&A.Voz==Voz,
                TEXT("Acceso y estado de voz ")+Nodo->Tipo+TEXT(" · ")+Id);
            if(Abre&&C.N>0)
            {
                const auto* P=R.Paso(Id,C.N);
                const auto* G=Relato(A);
                const double T=G?G->T:A.Taller?A.RelojMesa:A.Tiempo;
                V(P&&FMath::Abs(P->Inicio-T)<.002&&Coincide(A,R,Id,C.N),
                    FString::Printf(TEXT("Tiempo local al entrar en %s · frase %d"),*Id,C.N));
            }
        }
        if(Nodo->Tipo==TEXT("metodo"))return false;
        if(Momento==7)
        {
            ComprobarVista(A,R,*Nodo,C.N,V);
            // El llamador decide si recoge una imagen o utiliza un callback vacío.
            Foto(FString::Printf(TEXT("red_%02d_%s"),I,*Id.Replace(TEXT(":"),TEXT("_"))));
        }
        if(Momento==10)ComprobarCambio(A,R,*Nodo,V);
        return false;
    }
}
