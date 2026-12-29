#include "AstraIndiceNativo.h"
#include "AstraAtlas.h"
#include "AstraEnParalelo.h"
#include "AstraEscalas.h"
#include "AstraViajeOxigeno.h"
#include "AstraCalculoParalelo.h"
#include "AstraDetalleO2.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Serialization/Archive.h"

#include "AstraIndiceValidacion.inl"
#include "AstraIndiceSello.inl"

namespace AstraIndiceNativo
{
    // No se despachan instrucciones de texto libre desde los datos. Cada familia usa
    // los mismos mandos que sus controles del visor y siempre entra en pausa.
    static bool Modelo(FAstraAtlas& A,FAstraParalelo& D,const FNodo& F)
    {
        const FString& Via=F.Instruccion;
        if(Via==TEXT("centro")||Via==TEXT("bomba")||Via==TEXT("bomba comparar"))
        {
            if(!D.Viaje)return false;
            if(Via==TEXT("centro")&&FAstraViajeOxigeno::Proteina(D.Valor(TEXT("pasoO2")))<0)return false;
            D.Viaje->Orden(A,D,TEXT("ver.ox.nivel.4"),.0);
            if(Via==TEXT("centro"))D.Viaje->Orden(A,D,TEXT("ver.ox.corte"),.62);
            if(Via==TEXT("bomba comparar"))D.Viaje->Orden(A,D,TEXT("ver.ox.comparar"),.0);
        }
        else
        {
            if(!D.DetalleO2||!D.DetalleO2->Lista())return false;
            auto Pulsar=[&](const FString& Codigo){D.DetalleO2->Orden(A,D,Codigo,.0);};
            if(Via==TEXT("matriz"))
            {
                Pulsar(TEXT("ver.mat.guia"));
                Pulsar(TEXT("ver.mat.proteina"));
            }
            if(Via==TEXT("globulo"))Pulsar(TEXT("ver.hb3.guia"));
            if(Via==TEXT("fibra")||Via==TEXT("miosina"))
            {
                Pulsar(TEXT("ver.con.guia"));
                if(Via==TEXT("fibra"))Pulsar(TEXT("ver.con.pdb"));
            }
            if(Via.StartsWith(TEXT("turbina")))
            {
                Pulsar(TEXT("ver.tur.guia"));
                if(Via.StartsWith(TEXT("turbina estado")))
                    Pulsar(TEXT("ver.tur.estado")+Via.Right(1));
            }
        }
        D.Colocar(A,.0);
        return true;
    }

    static bool Seleccionar(FAstraAtlas& A,FAstraParalelo& D,const FNodo& F)
    {
        if(F.Tipo==TEXT("escala"))return true;
        if(F.Tipo==TEXT("estructura"))return Modelo(A,D,F);
        if(F.Tipo==TEXT("practica"))
        {
            const int32 I=Natural(F.Instruccion)-1;
            if(!D.Retos.IsValidIndex(I)||D.Retos[I]->GetIntegerField(TEXT("indiceGlobal"))!=D.N)return false;
            D.Pregunta=I;D.Opcion=-1;D.CambiarPanel(A,5);
            return D.Ejercicio&&D.Pregunta==I;
        }
        D.CambiarPanel(A,3);
        if(!D.Calculo||!D.Grafo)return false;
        if(F.Tipo==TEXT("variable"))
            return D.Grafo->Abrir(F.Instruccion)&&Igual(D.Grafo->Pin(),F.Instruccion);
        // CambiarPanel ha seleccionado la arista del paso, incluso en los ciclos
        // discretos que utilizan un valor procedente del instante anterior.
        return F.Tipo==TEXT("conexion")&&Igual(D.Texto(TEXT("conexion")),F.Instruccion)&&
               D.Grafo->Orden(TEXT("ver.cal.enlace.")+F.Instruccion,.5);
    }

    bool Abrir(FAstraAtlas& A,const FRed& Red,const FNodo& F,int32 N)
    {
        if(A.Grabador||!Admite(Red,F,N))return false;
        const FNodo* C=Capitulo(Red,F);
        if(!C)return false;
        const int32 Numero=C==&F?FMath::Max(1,N):F.N;
        const auto& Frase=C->Pasos[Numero-1];
        const double T=C==&F?Frase.Inicio:F.Inicio;
        TArray<FAstraParalelo::FRegreso> Historial;
        const bool Dentro=A.Vista&&A.Vista->Paralelos&&A.Vista->Relato;
        if(Dentro)
        {
            auto& Previo=*A.Vista->Paralelos;
            Historial=Previo.Regresos;
            if(Historial.Num()>13)Historial.RemoveAt(0);
            Historial.Add(FAstraParalelo::FRegreso{Previo.OrdenCurso(),A.Vista->Relato->T,Previo.Giro,
                Previo.Eleva,Previo.Zoom,Previo.ConRotulos,Previo.RamaLibre,Previo.SenalLibre,Previo.TiempoManual});
            AstraEscalas::Guardar(Previo,Historial.Last());
        }
        if(!Dentro||!Igual(A.Vista->Paralelos->OrdenCurso(),C->Panel))
        {
            // El cambio inicial de visor no emite la primera frase de otro capítulo.
            TGuardValue<bool> SinVoz(A.Silenciar,true);
            const FString Curso=C->Panel+TEXT(" 00:00");
            if(Dentro?!AstraParalelos::Abrir(A,Curso):!AstraPerspectiva::Comando(A,Curso))return false;
        }
        if(!A.Vista||!A.Vista->Paralelos||!A.Vista->Relato)return false;
        auto& D=*A.Vista->Paralelos;
        const auto& R=*A.Vista->Relato;
        const int32 B=Natural(C->Bloque)-1;
        if(!Igual(D.OrdenCurso(),C->Panel)||!D.Bloques.IsValidIndex(B))return false;
        const int32 Pos=D.Bloques[B]->GetIntegerField(TEXT("desde"))+Numero-1;
        if(!D.Fichas.IsValidIndex(Pos)||!R.Inicio.IsValidIndex(Pos)||
           D.Fichas[Pos]->GetIntegerField(TEXT("orden"))!=B+1||
           FMath::Abs(R.Inicio[Pos]-Frase.Inicio)>.001)return false;
        const double Fin=R.Inicio.IsValidIndex(Pos+1)?R.Inicio[Pos+1]:R.Total;
        if(T<Frase.Inicio||T>=Fin||FMath::Abs(Fin-Frase.Fin)>.001)return false;
        D.Regresos=MoveTemp(Historial);
        D.Tema.Reset();D.FichaRed.Reset();D.PasoRed=INDEX_NONE;
        D.Giro=D.Eleva=0.;D.Zoom=1.;D.ConRotulos=true;
        D.Saltar(A,FMath::Min(T+.0001,Fin-.001),false);
        if(D.N!=Pos||!R.Pausa)return false;
        D.Colocar(A,.0);
        if(!Seleccionar(A,D,F))return false;
        D.FichaRed=F.Id;D.PasoRed=Pos;
        return true;
    }

    // F2 mantiene la referencia de clase habitual. Una visita iniciada desde
    // el nuevo índice puede volver a su ficha de proteína, variable o ejercicio.
    FString Aqui(const FAstraAtlas& A,const FRed& Red,int32& N,bool SoloSiVisitada)
    {
        N=0;
        if(!A.Vista||!A.Vista->Paralelos||!A.Vista->Relato)return {};
        const auto& D=*A.Vista->Paralelos;
        // En la visita alveolar y la práctica de crio-ME cada pregunta y cada
        // plano tienen destino propio, incluso al llegar desde la célula en 3D.
        const bool TieneDetalleLocal=D.OrdenCurso()==TEXT("alveolar")||D.OrdenCurso()==TEXT("criomapa");
        if((SoloSiVisitada&&!TieneDetalleLocal&&D.FichaRed.IsEmpty())||!D.Fichas.IsValidIndex(D.N))return {};
        const int32 B=D.Valor(TEXT("orden"));
        if(B<1||!D.Bloques.IsValidIndex(B-1))return {};
        const FString Id=Escena(D.OrdenCurso(),B);
        const int32 P=D.N-D.Bloques[B-1]->GetIntegerField(TEXT("desde"))+1;
        if(!Red.Paso(Id,P))return {};
        if(SoloSiVisitada&&D.Ejercicio&&D.Retos.IsValidIndex(D.Pregunta))
        {
            const FString ClaveReto=Prueba(D.OrdenCurso(),D.Pregunta+1);
            if(Red.Nodo(ClaveReto))return ClaveReto;
        }
        if(SoloSiVisitada&&D.PasoRed==D.N)
        {
            const FNodo* Anterior=Red.Nodo(D.FichaRed);
            if(Anterior&&Igual(Anterior->Base,Id)&&Anterior->N==P)
            {
                if(Anterior->Tipo==TEXT("estructura")&&!D.Calculo&&
                   FMath::Abs(A.Vista->Relato->T-Anterior->Inicio)<.002)return Anterior->Id;
                if(D.Calculo&&D.Grafo)
                {
                    if(Anterior->Tipo==TEXT("variable")&&Igual(D.Grafo->Pin(),Anterior->Instruccion))return Anterior->Id;
                    if(Anterior->Tipo==TEXT("conexion")&&Igual(D.Grafo->Pin(),D.Texto(TEXT("pin"))))return Anterior->Id;
                }
            }
        }
        N=P;
        return Id;
    }
}

