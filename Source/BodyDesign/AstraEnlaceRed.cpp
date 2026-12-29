#include "AstraEnlaceRed.h"
#include "AstraIndiceNativo.h"
#include "AstraRetornoCardio.h"
#include "AstraRedLocal.h"
#include "AstraAtlas.h"
#include "AstraTaller.h"
#include "AstraRutas.h"
#include "AstraSitio.h"
#include "AstraPerspectiva.h"
#include "AstraPaseos.h"
#include "AstraReferencias3D.h"
#include "AstraReto.h"
#include "AstraProteinas.h"
#include "AstraTriplano.h"

namespace AstraEnlaceRedDetalle
{
    using FRed=FAstraRedLocal;
    using FNodo=FRed::FNodo;

    // Se define junto al inventario privado en AstraEnlaceInventario.inl.
    int32 PiezaActiva(const FAstraAtlas& A);

    struct FInstrumento { const TCHAR* Id; const TCHAR* Panel; };
    static constexpr FInstrumento Instrumentos[]={
        {TEXT("taller_aire"),    TEXT("lupa_aire")},
        {TEXT("taller_arbol"),   TEXT("lupa_arbol")},
        {TEXT("taller_cardio"),  TEXT("lupa_cardio")},
        {TEXT("taller_formas"),  TEXT("piezas")},
        {TEXT("taller_mesa"),    TEXT("aumentada")},
        {TEXT("taller_musculo"), TEXT("lupa_musculo")},
        {TEXT("taller_renal"),   TEXT("lupa_renal")}
    };

    // Una pregunta viaja con su escena. No se interpreta Comando, Instruccion,
    // texto de consulta, URL ni nombre de archivo de la red.
    struct FDestino
    {
        const FNodo* Vista=nullptr;
        const FNodo* Pregunta=nullptr;
        const TCHAR* Panel=nullptr;
        FString Mascara;
        int32 N=0;
        int32 Caso=INDEX_NONE;
    };

    static bool Igual(const FString& X,const FString& Y)
    {
        return X.Equals(Y,ESearchCase::CaseSensitive);
    }
    static bool Clave(const FString& S)
    {
        if(S.IsEmpty()||S.Len()>120)return false;
        for(TCHAR C:S)
        {
            if((C>=TEXT('a')&&C<=TEXT('z'))||(C>=TEXT('A')&&C<=TEXT('Z'))||
               (C>=TEXT('0')&&C<=TEXT('9'))||C==TEXT('_'))continue;
            return false;
        }
        return true;
    }
    static const FNodo* Exacto(const FRed& Red,const FString& Id)
    {
        // Nodo también admite alias. La navegación solo acepta el ID canónico.
        if(Id.IsEmpty()||Id.Len()>180)return nullptr;
        const FNodo* F=Red.Nodo(Id);
        return F&&Igual(F->Id,Id) ? F : nullptr;
    }
    static bool Clase(const FNodo& F)
    {
        return F.Tipo==TEXT("funcion")||F.Tipo==TEXT("patologia")||
               F.Tipo==TEXT("intervencion")||F.Tipo==TEXT("analisis")||
               F.Tipo==TEXT("historia")||F.Tipo==TEXT("cirugia");
    }
    static bool ConEjercicios(const FNodo& F)
    {
        return F.Tipo==TEXT("corte")||F.Tipo==TEXT("proteina")||
               F.Tipo==TEXT("zona")||F.Tipo==TEXT("ensayo");
    }
    static FString IdEnsayo(int32 I)
    {
        if(I<0||I>=AstraContraste::NCasos)return {};
        return FString(TEXT("ensayo_"))+AstraContraste::Caso(I).Clave;
    }
    static bool Resolver(const FRed& Red,const FString& Id,int32 N,FDestino& D)
    {
        if(N<0||!Red.Lista())return false;
        const FNodo* P=Exacto(Red,Id);
        if(!P||P->Tipo==TEXT("metodo"))return false;
        if(P->Tipo==TEXT("pregunta"))
        {
            if(N!=0||P->N<1||!Igual(P->Id,FRed::IdPregunta(P->Base,P->N)))return false;
            D.Pregunta=P;
            N=P->N;
            P=Exacto(Red,P->Base);
            if(!P||!ConEjercicios(*P))return false;
        }
        const FNodo& F=*P;
        if(N>0&&(!F.Pasos.IsValidIndex(N-1)||F.Pasos[N-1].N!=N))return false;
        D.Vista=P;
        D.N=N;
        if(AstraIndiceNativo::Es(F))return AstraIndiceNativo::Admite(Red,F,N);
        if(Clase(F))return Clave(F.Id)&&Igual(F.Base,F.Id)&&!F.Pasos.IsEmpty();
        if(F.Tipo==TEXT("tc"))
        {
            D.Mascara=F.Id.Mid(3);
            return N==0&&F.Panel==TEXT("tc")&&Clave(D.Mascara)&&Igual(FRed::IdTC(D.Mascara),F.Id);
        }
        const FNodo* Base=Exacto(Red,F.Base);
        if(!Base||!Clase(*Base)||!Clave(F.Base))return false;
        if(F.Tipo==TEXT("pieza"))
            return N==0&&F.Pieza>=0&&F.Pieza<2248&&Igual(F.Id,FRed::IdPieza(F.Pieza))&&F.Panel==TEXT("piezas");
        if(F.Tipo==TEXT("sistema"))
            return N==0&&F.Id.StartsWith(TEXT("sistema:"),ESearchCase::CaseSensitive)&&
                   Clave(F.Id.Mid(8))&&Igual(F.Grupo,Base->Grupo);
        if(F.Tipo==TEXT("curso"))
            return N==0&&F.Id.StartsWith(TEXT("curso:"),ESearchCase::CaseSensitive)&&Clave(F.Id.Mid(6));
        if(F.Tipo==TEXT("estudio")||F.Tipo==TEXT("lectura"))
        {
            D.Panel=TEXT("aula.publicacion");
            if(!Igual(F.Panel,D.Panel)||!Clave(F.Patologia)||!Igual(F.Base,TEXT("fx_")+F.Patologia)||
               Base->Tipo!=TEXT("intervencion"))return false;
            if(F.Tipo==TEXT("estudio"))return N==0&&Igual(F.Id,FRed::IdEstudio(F.Patologia));
            return !F.Pasos.IsEmpty()&&Igual(F.Id,TEXT("taller_estudio_")+F.Patologia);
        }
        if(F.Pasos.IsEmpty())return false;
        if(F.Tipo==TEXT("molecula"))
        {
            D.Panel=TEXT("lupa_molecula");
            return Igual(F.Panel,D.Panel)&&Igual(F.Id,TEXT("taller_molecula_")+F.Base);
        }
        if(F.Tipo==TEXT("taller"))
        {
            for(const FInstrumento& I:Instrumentos)
            {
                if(!Igual(F.Id,I.Id))continue;
                D.Panel=I.Panel;
                return Igual(F.Panel,D.Panel);
            }
            return false;
        }
        if(F.Tipo==TEXT("corte"))
        {
            D.Mascara=F.Id.Mid(6);
            const FNodo* M=Exacto(Red,FRed::IdTC(D.Mascara));
            return Clave(D.Mascara)&&Igual(F.Id,TEXT("corte_")+D.Mascara)&&M&&M->Tipo==TEXT("tc");
        }
        if(F.Tipo==TEXT("zona"))
            return F.Id.StartsWith(TEXT("zona_"),ESearchCase::CaseSensitive)&&
                   Clave(F.Id.Mid(5))&&Igual(Base->Zona,F.Id);
        if(F.Tipo==TEXT("ensayo"))
        {
            for(int32 I=0;I<AstraContraste::NCasos;++I)
            {
                if(!Igual(F.Id,IdEnsayo(I)))continue;
                D.Caso=I;
                return Igual(F.Base,AstraContraste::Caso(I).Capitulo);
            }
            return false;
        }
        if(F.Tipo==TEXT("proteina"))
            return F.Id==TEXT("proteina_bicarbonato")||F.Id==TEXT("proteina_bohr")||
                   F.Id==TEXT("proteina_bomba")||F.Id==TEXT("proteina_colageno")||
                   (Igual(F.Id,TEXT("proteina_pepsina"))&&Igual(F.Base,TEXT("v_digestivo_acido")))||
                   F.Id==TEXT("proteina_escucha")||F.Id==TEXT("proteina_estructura")||F.Id==TEXT("proteina_falciforme");
        return false;
    }

    static int32 IndiceClase(const FAstraAtlas& A,const FString& Id)
    {
        const int32* K=A.Indice.Find(Id);
        return K&&A.Capitulos.IsValidIndex(*K)&&Igual(A.Capitulos[*K].Id,Id) ? *K : INDEX_NONE;
    }
    static int32 IndiceTC(const FAstraAtlas& A,const FRed& Red,const FString& Mascara)
    {
        const FNodo* M=Exacto(Red,FRed::IdTC(Mascara));
        const int32* I=A.TC.PorId.Find(Mascara);
        if(!M||!I||!A.TC.Lista.IsValidIndex(*I))return INDEX_NONE;
        const auto& T=A.TC.Lista[*I];
        return Igual(T.Id,Mascara)&&Igual(T.Caso,M->Grupo)&&T.InicioMascara>=0&&T.BytesMascara>0 ? *I : INDEX_NONE;
    }
    static bool Publicacion(const FAstraAtlas& A,const FString& Caso)
    {
        const auto* F=A.Medicacion.Find(Caso);
        return F&&F->IsValid()&&(*F)->HasTypedField<EJson::Object>(TEXT("publicacion"));
    }

    // La selección puede ocurrir antes de que llegue el próximo cuadro a Paso().
    // Evaluamos el reloj que consume el visor, nunca la posición en una película.
    static int32 FraseActual(const FAstraAtlas& A)
    {
        const auto& Inicio=A.Cap().Inicio;
        int32 I=0;
        while(Inicio.IsValidIndex(I+1)&&A.Tiempo>=Inicio[I+1])++I;
        return I;
    }
    static void Sincronizar(FAstraAtlas& A)
    {
        const FAstraTexto& C=A.Cap();
        const int32 I=FraseActual(A);
        const double Desde=C.Inicio[I];
        const double Hasta=C.Inicio.IsValidIndex(I+1)?C.Inicio[I+1]:C.Duracion;
        A.E.Id=C.Id;
        A.E.T=A.Tiempo;
        A.E.U=FMath::Clamp(A.Tiempo/C.Duracion,0.,1.);
        A.E.Frase=I;
        A.E.Fase=Hasta>Desde?FMath::Clamp((A.Tiempo-Desde)/(Hasta-Desde),0.,1.):0.;
    }
    static void Desvincular(FAstraAtlas& A)
    {
        A.Arrastre=false;
        A.VistaLimpia=false;
        A.Volver.Reset();
        A.SigueTaller=false;
        // El regreso del buscador pertenece a la visita anterior, incluso si el
        // nuevo destino coincide en panel y clase. Ver cierra las vistas y audios.
        A.IndiceGuias.Reset();
    }
    static bool Curso(FAstraAtlas& A,const FNodo& F)
    {
        const FString Tema=F.Id.Mid(6);
        const int32 Previo=A.TemaSeleccionado;
        AstraRutas::Mando(A,TEXT("aula.rutas")); // Prepara el catálogo local.
        A.TemaSeleccionado=Previo;
        for(int32 I=0;I<A.Temas.Num();++I)
        {
            const auto& T=A.Temas[I];
            if(!Igual(AstraDatos::Cadena(T,TEXT("id")),Tema))continue;
            if(!T->HasTypedField<EJson::Array>(TEXT("clases")))return false;
            const auto& Clases=T->GetArrayField(TEXT("clases"));
            if(Clases.IsEmpty()||!Igual(Clases[0]->AsString(),F.Base))return false;
            for(const auto& C:Clases)if(IndiceClase(A,C->AsString())==INDEX_NONE)return false;
            Desvincular(A);
            // Solo un tema del catálogo puede entrar en el despachador de cursos.
            if(!AstraRutas::Abrir(A,TEXT("curso ")+Tema)||A.RutaActiva!=I||!Igual(A.Cap().Id,F.Base))return false;
            Sincronizar(A);
            return true;
        }
        return false;
    }

    static bool TresPlanos(FAstraAtlas& A,const FDestino& D,int32 I)
    {
        // No pasar por las equivalencias de texto libre de «mpr ...». El lóbulo,
        // el lado, la serie de origen y las mayúsculas de T8 ya están comprobados.
        A.Tocar(TEXT("tc"));
        if(A.Panel!=TEXT("tc"))return false;
        A.TC.Plano=0;
        A.TC.Mascara=true;
        A.TC.Contexto=false;
        A.TC.Ventana=0;
        A.TC.Eligir(I);
        A.InicioTC=FMath::Max(0,I-4);
        if(A.TC.Activo!=I||!FAstraTriplano::Mostrar(A)||!A.Cruce||!Igual(A.Cruce->Id,D.Mascara))return false;
        if(D.Vista->Tipo==TEXT("tc"))return true;
        const int32 Guia=A.Cruce->Lecciones.IndexOfByKey(D.Mascara);
        if(Guia==INDEX_NONE)return false;
        A.Cruce->ActivarVoz(A,Guia);
        return A.Cruce->Curso.IsValid()&&Igual(A.Cruce->Id,D.Mascara);
    }

    static bool PanelGuiado(FAstraAtlas& A,const FDestino& D)
    {
        const FNodo& F=*D.Vista;
        if(!D.Panel)return false;
        if(F.Id==TEXT("taller_formas"))A.MandoPieza(TEXT("formas.ir.2242"));
        else A.Tocar(D.Panel); // Constante de Instrumentos, publicación o visor molecular.
        if(!Igual(A.Panel,D.Panel)||!Igual(A.Cap().Id,F.Base))return false;
        if(F.Tipo==TEXT("estudio")||F.Tipo==TEXT("lectura"))
        {
            if(!Igual(A.Vinculo(TEXT("alteracion")),F.Patologia))return false;
            if(F.Tipo==TEXT("estudio"))return !A.Taller&&A.PaginaRelacion==0;
        }
        if(F.Tipo==TEXT("molecula")&&(!Igual(AstraSitio::Clave(A),F.Base)||!AstraSitio::Comprobar(A)))return false;
        // Iniciar aplica los eventos de la guía en orden hasta el paso pedido.
        // Así se mueven la cámara, el instrumento y las barras junto con el audio.
        if(!AstraTaller::Iniciar(A,F.Id,D.N-1))return false;
        A.SigueTaller=false;
        if(A.RutaActiva>=0)A.GuiaVista=true;
        int32 I=INDEX_NONE;
        const FString Activo=AstraTaller::Posicion(A,I);
        return Igual(Activo,F.Id)&&I==FMath::Max(0,D.N-1);
    }

    static FAstraRelato* Relato(FAstraAtlas& A)
    {
        if(A.Proteinas)return A.Proteinas.Get();
        if(A.Vista)return A.Vista->Relato.Get();
        return A.Cruce?AstraVozDeCorte(A):nullptr;
    }
    static int32 PasoPregunta(const FAstraReto& R)
    {
        if(!R.Lista.IsValidIndex(R.Indice)||!R.Lista[R.Indice])return INDEX_NONE;
        return R.Lista[R.Indice]->GetIntegerField(TEXT("n"));
    }
    static bool Ejercicio(FAstraAtlas& A,FAstraRelato& R,int32 N)
    {
        if(!FAstraReto::Orden(A,TEXT("reto.abrir"))||!R.Ejercicio)return false;
        // Una guía puede tener varios ejercicios. El índice del ejercicio no es
        // el número de frase. El mando nativo inmoviliza la cámara en la muestra.
        const int32 Cantidad=R.Ejercicio->Lista.Num();
        for(int32 I=0;I<Cantidad;++I)
        {
            if(!R.Ejercicio)return false;
            if(PasoPregunta(*R.Ejercicio)==N)
                return R.Frase==N-1&&R.Pausa&&R.Ejercicio->Opcion==INDEX_NONE;
            if(I+1<Cantidad&&!FAstraReto::Orden(A,TEXT("reto.siguiente")))return false;
        }
        if(R.Ejercicio)FAstraReto::Orden(A,TEXT("reto.volver"));
        return false;
    }
    static bool PrepararRelato(FAstraAtlas& A,const FDestino& D,int32 I)
    {
        const FNodo& F=*D.Vista;
        if(F.Tipo==TEXT("corte"))
        {
            if(!TresPlanos(A,D,I))return false;
        }
        else if(F.Tipo==TEXT("proteina"))
        {
            if(!FAstraProteinas::Abrir(A,F.Id.Mid(9))||!A.Proteinas||!Igual(A.Proteinas->Capitulo,F.Base))return false;
        }
        else
        {
            const bool Comparar=F.Tipo==TEXT("ensayo");
            AstraPerspectiva::Orden(A,Comparar?TEXT("ver.comparar"):TEXT("ver.ubicacion"));
            if(!A.Vista||A.Vista->Comparando!=Comparar)return false;
            if(Comparar)
            {
                if(D.Caso<0||D.Caso>=AstraContraste::NCasos)return false;
                if(A.Vista->Orden!=D.Caso)A.Vista->Ensayo(D.Caso);
            }
            if(!AstraPaseos::Orden(A,TEXT("paseo.aprender")))return false;
        }
        FAstraRelato* R=Relato(A);
        if(!R||!Igual(R->Nombre,F.Id)||R->Inicio.Num()!=F.Pasos.Num()||R->Inicio.IsEmpty())return false;
        const double T=D.N>0 ? R->Inicio[D.N-1] : 0.;
        if(!FMath::IsFinite(T)||T<0.||T>=R->Total)return false;
        R->Voz=A.Voz;
        if(A.Proteinas)A.Proteinas->Posicionar(A,T,true);
        else if(A.Cruce)A.Cruce->Referencia(A,T);
        else AstraFraseDeUbicacion(A,T);
        if(R->Frase!=FMath::Max(0,D.N-1))return false;
        return !D.Pregunta||Ejercicio(A,*R,D.N);
    }

    static bool Mostrar(FAstraAtlas& A,const FRed& Red,const FDestino& D)
    {
        const FNodo& F=*D.Vista;
        if(AstraIndiceNativo::Es(F))
        {
            if(!A.Vista||!A.Vista->Paralelos)
            {
                const FNodo* Guia=F.Tipo==TEXT("escala")?&F:Exacto(Red,F.Base);
                if(!Guia)return false;
                const int32 BaseID=IndiceClase(A,Guia->Base);
                if(!A.Capitulos.IsValidIndex(BaseID)||A.Capitulos[BaseID].Inicio.IsEmpty())return false;
                Desvincular(A);
                {
                    TGuardValue<bool> SinVoz(A.Silenciar,true);
                    A.Ver(BaseID,0.);
                }
                Sincronizar(A);
                A.Pausa=true;
                A.Restaurando=false;
            }
            return AstraIndiceNativo::Abrir(A,Red,F,D.N);
        }
        if(F.Tipo==TEXT("curso"))return Curso(A,F);
        const bool EsClase=Clase(F);
        // Una máscara sin guía es una visita sobre la lección de origen.
        const int32 K=F.Tipo==TEXT("tc")?A.Actual:IndiceClase(A,EsClase?F.Id:F.Base);
        if(!A.Capitulos.IsValidIndex(K))return false;
        const auto& C=A.Capitulos[K];
        if(C.Inicio.IsEmpty()||C.Frases.Num()!=C.Inicio.Num()||C.Duracion<=0.)return false;
        if(EsClase&&C.Inicio.Num()!=F.Pasos.Num())return false;
        if(F.Tipo==TEXT("sistema"))
        {
            const auto* Contrato=A.Contratos.Find(C.Grupo);
            if(!Contrato||!Igual(AstraDatos::Cadena(*Contrato,TEXT("clave")),F.Base))return false;
        }
        if((F.Tipo==TEXT("estudio")||F.Tipo==TEXT("lectura"))&&!Publicacion(A,F.Patologia))return false;
        if(F.Tipo==TEXT("molecula")&&!AstraSitio::Tiene(F.Base))return false;
        const int32 I=D.Mascara.IsEmpty()?INDEX_NONE:IndiceTC(A,Red,D.Mascara);
        if(!D.Mascara.IsEmpty()&&I==INDEX_NONE)return false;
        const double Desde=EsClase&&D.N>0 ? C.Inicio[D.N-1] :
            (!EsClase&&A.Actual==K ? FMath::Clamp(A.Tiempo,0.,C.Duracion-.05) : 0.);
        if(!FMath::IsFinite(Desde)||Desde<0.||Desde>=C.Duracion)return false;

        Desvincular(A);
        const bool Silencio=A.Silenciar;
        A.Silenciar=Silencio||!EsClase;
        A.Ver(K,Desde);
        A.Silenciar=Silencio;
        Sincronizar(A);
        if(EsClase)return A.Actual==K&&A.E.Frase==FMath::Max(0,D.N-1);
        A.Pausa=true;
        A.Restaurando=false;
        if(F.Tipo==TEXT("sistema"))
        {
            A.Tocar(TEXT("ficha"));
            return A.Panel==TEXT("ficha");
        }
        if(F.Tipo==TEXT("pieza"))
        {
            A.AbrirPiezas(FString::FromInt(F.Pieza));
            return PiezaActiva(A)==F.Pieza;
        }
        if(F.Tipo==TEXT("tc"))return TresPlanos(A,D,I);
        if(ConEjercicios(F))
        {
            // La visualización tiene su propio reloj. Solo emitir la toma final,
            // nunca las primeras sílabas mientras se localiza la escena.
            A.Silenciar=true;
            const bool Listo=PrepararRelato(A,D,I);
            A.Silenciar=Silencio;
            if(!Listo)return false;
            if(!D.Pregunta)Relato(A)->Sonar(A);
            return true;
        }
        return PanelGuiado(A,D);
    }

    static FString Sistema(const FAstraAtlas& A,const FRed& Red)
    {
        const auto* F=A.Contratos.Find(A.Cap().Grupo);
        if(!F)return {};
        const FString Base=AstraDatos::Cadena(*F,TEXT("clave"));
        for(int32 I:Red.Vecinos(Base))
        {
            const auto* Enlace=Red.Relacion(I);
            const auto* Otro=Enlace?Exacto(Red,Enlace->Otro(Base)):nullptr;
            if(Otro&&Otro->Tipo==TEXT("sistema")&&Igual(Otro->Base,Base))return Otro->Id;
        }
        return {};
    }

    static FString Actual(FAstraAtlas& A,const FRed& Red,int32& N)
    {
        const FString Visita=AstraIndiceNativo::Aqui(A,Red,N,true);
        if(!Visita.IsEmpty())return Visita;
        if(FAstraRelato* R=Relato(A))
        {
            if(R->Ejercicio)
            {
                const int32 Paso=PasoPregunta(*R->Ejercicio);
                const FString Id=FRed::IdPregunta(R->Nombre,Paso);
                if(Paso>0&&Exacto(Red,Id))return Id;
            }
            N=R->Frase+1;
            return R->Nombre;
        }
        if(A.Vista)
        {
            const auto& V=*A.Vista;
            if(V.Comparando)return IdEnsayo(V.Caso);
            if(V.Referencias&&V.Referencias->Amplia)return FRed::IdPieza(V.IdPieza);
            return TEXT("zona_")+AstraDatos::Cadena(V.Ficha,TEXT("zona"));
        }
        if(A.Cruce)return FRed::IdTC(A.Cruce->Id);

        // El detalle clínico es una superposición del estudio. La lectura
        // guiada puede seguir cargada y en pausa por debajo.
        if(A.Evidencia&&A.Panel==TEXT("aula.publicacion"))
            return FRed::IdEstudio(A.Vinculo(TEXT("alteracion")));
        if(A.Taller)
        {
            int32 I=INDEX_NONE;
            const FString Id=AstraTaller::Posicion(A,I);
            if(I>=0){N=I+1;return Id;}
        }
        if(A.Panel==TEXT("piezas"))return FRed::IdPieza(PiezaActiva(A));
        if(A.Panel==TEXT("tc")||(A.Panel==TEXT("aumentada")&&A.MesaRA))
        {
            if(A.TC.Lista.IsValidIndex(A.TC.Activo))return FRed::IdTC(A.TC.Lista[A.TC.Activo].Id);
            return {};
        }
        if(A.Panel==TEXT("lupa_molecula"))return TEXT("taller_molecula_")+AstraSitio::Clave(A);
        if(A.Panel==TEXT("aula.publicacion"))return FRed::IdEstudio(A.Vinculo(TEXT("alteracion")));
        for(const FInstrumento& I:Instrumentos)if(A.Panel==I.Panel)return I.Id;
        if(A.Panel==TEXT("aula.rutas")&&A.Temas.IsValidIndex(A.TemaSeleccionado))
            return TEXT("curso:")+AstraDatos::Cadena(A.Temas[A.TemaSeleccionado],TEXT("id"));
        if(A.Panel==TEXT("ficha"))
        {
            const FString Id=Sistema(A,Red);
            if(!Id.IsEmpty())return Id;
        }
        if(A.Panel==TEXT("aula.analisis")||A.Panel==TEXT("aula.experimento")||A.Panel==TEXT("aula.fisica"))
        {
            const FString Id=A.Vinculo(A.Panel==TEXT("aula.analisis")?TEXT("estudio"):
                                       A.Panel==TEXT("aula.experimento")?TEXT("experimento"):TEXT("funcion"));
            if(Exacto(Red,Id))return Id;
        }
        // El buscador, el índice, las fuentes y el grafo de variables no
        // sustituyen la clase que se está viendo ni su punto de reproducción.
        N=FraseActual(A)+1;
        return A.Cap().Id;
    }
}

namespace AstraEnlaceRed
{
    bool Admite(const FAstraRedLocal& Red,const FString& Id,int32 N)
    {
        AstraEnlaceRedDetalle::FDestino D;
        return AstraEnlaceRedDetalle::Resolver(Red,Id,N,D);
    }

    bool Abrir(FAstraAtlas& A,const FAstraRedLocal& Red,const FString& Id,int32 N)
    {
        if(!IsInGameThread()||!A.A||A.Grabador||A.Salir||!A.Capitulos.IsValidIndex(A.Actual))return false;
        AstraEnlaceRedDetalle::FDestino D;
        if(!AstraEnlaceRedDetalle::Resolver(Red,Id,N,D))return false;
        return AstraRetornoCardio::Visitar(A,[&](){
            return AstraEnlaceRedDetalle::Mostrar(A,Red,D);
        });
    }

    FString Aqui(FAstraAtlas& A,const FAstraRedLocal& Red,int32& N)
    {
        N=0;
        if(!Red.Lista()||!A.Capitulos.IsValidIndex(A.Actual))return {};
        int32 Paso=0;
        const FString Id=AstraEnlaceRedDetalle::Actual(A,Red,Paso);
        const auto* F=AstraEnlaceRedDetalle::Exacto(Red,Id);
        if(!F)return {};
        if(Paso>=1&&F->Pasos.IsValidIndex(Paso-1)&&F->Pasos[Paso-1].N==Paso)N=Paso;
        return F->Id;
    }
}
