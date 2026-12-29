#include "AstraRedLocal.h"
#include "AstraVolumen.h"
#include <initializer_list>

// Los títulos y enlaces se leen del catálogo. El índice sólo ordena coincidencias.
// Todas las tablas quedan inmutables al terminar Cargar().
namespace AstraRedLectura
{
    using FJsonLista = TArray<TSharedPtr<FJsonValue>>;
    using FObj = AstraDatos::FObjeto;
    using FR = FAstraRedLocal;

    static const FJsonLista& Campo(const FObj& Obj,const TCHAR* Nombre)
    {
        static const FJsonLista Vacia;
        const FJsonLista* Lista=nullptr;
        return Obj && Obj->TryGetArrayField(Nombre,Lista) && Lista ? *Lista : Vacia;
    }

    static double Numero(const FObj& Obj,const TCHAR* Nombre,double Omision=0.)
    {
        double Valor=Omision;
        return Obj && Obj->TryGetNumberField(Nombre,Valor) ? Valor : Omision;
    }

    static bool Indices(const FObj& Obj,const TCHAR* Nombre,int32 Tope,TArray<int32>& Salida)
    {
        const auto& Lista=Campo(Obj,Nombre);
        Salida.Reserve(Lista.Num());
        for(const auto& V:Lista)
        {
            if(!V || V->Type!=EJson::Number)return false;
            const int32 Id=int32(V->AsNumber());
            if(Id<0 || Id>=Tope)return false;
            Salida.Add(Id);
        }
        return true;
    }

    static TArray<FString> Cadenas(const FObj& Obj,const TCHAR* Nombre)
    {
        TArray<FString> Resultado;
        const auto& Lista=Campo(Obj,Nombre);
        Resultado.Reserve(Lista.Num());
        for(const auto& V:Lista)Resultado.Add(V->AsString());
        return Resultado;
    }

    static FString Plano(const FString& Original)
    {
        FString Entrada=Original.ToLower();
        Entrada.ReplaceInline(TEXT("α"),TEXT(" alfa "));
        Entrada.ReplaceInline(TEXT("β"),TEXT(" beta "));
        Entrada.ReplaceInline(TEXT("γ"),TEXT(" gamma "));
        Entrada.ReplaceInline(TEXT("%"),TEXT(" porciento "));
        static const FString Especial=TEXT("áéíóúüñàèìòùäëïöç₀₁₂₃₄₅₆₇₈₉⁰¹²³⁴⁵⁶⁷⁸⁹");
        static const FString Simple=TEXT("aeiouunaeiouaeioc01234567890123456789");
        FString Salida;
        Salida.Reserve(Entrada.Len());
        bool Espacio=false;
        for(TCHAR C:Entrada)
        {
            if(C>127)
            {
                int32 I=0;
                if(Especial.FindChar(C,I) && I<Simple.Len())C=Simple[I];
            }
            if((C>=TEXT('a') && C<=TEXT('z')) || (C>=TEXT('0') && C<=TEXT('9')))
            {
                if(Espacio)Salida.AppendChar(TEXT(' '));
                Salida.AppendChar(C);
                Espacio=false;
            }
            else Espacio=!Salida.IsEmpty();
        }
        return Salida;
    }

    static void AgregarSet(const FString& Texto,TSet<FString>& Salida)
    {
        TArray<FString> P;
        Texto.ParseIntoArrayWS(P);
        Salida.Reserve(P.Num());
        for(const FString& S:P)Salida.Add(S);
    }

    static bool EsClase(const FString& T)
    {
        return T==TEXT("funcion") || T==TEXT("patologia") || T==TEXT("intervencion") ||
               T==TEXT("historia") || T==TEXT("analisis") || T==TEXT("cirugia");
    }

    static bool EsGuia(const FString& T)
    {
        return T==TEXT("zona") || T==TEXT("ensayo") || T==TEXT("corte") || T==TEXT("proteina");
    }

    static bool EsTaller(const FString& T)
    {
        return T==TEXT("lectura") || T==TEXT("molecula") || T==TEXT("taller");
    }

    static bool Admite(const FString& T,const FString& Filtro)
    {
        if(Filtro.IsEmpty() || Filtro==TEXT("todos") || T==Filtro)return true;
        if(Filtro==TEXT("clases"))return EsClase(T);
        if(Filtro==TEXT("guias"))return EsGuia(T);
        if(Filtro==TEXT("talleres"))return EsTaller(T);
        if(Filtro==TEXT("atlas"))return T==TEXT("pieza") || T==TEXT("tc") || T==TEXT("metodo");
        if(Filtro==TEXT("clinica"))return T==TEXT("estudio") || T==TEXT("lectura") ||
            T==TEXT("intervencion") || T==TEXT("patologia") || T==TEXT("molecula");
        return false;
    }

    struct FPresencia
    {
        int32 Doc=INDEX_NONE;
        uint8 Campos=0;
        uint8 Veces=0;
    };
    struct FTermino
    {
        double Idf=0.;
        int32 Vector=INDEX_NONE;
        TArray<FPresencia> Entradas;
    };
    struct FDocumento
    {
        int32 Nodo=INDEX_NONE;
        int32 N=0;
        int32 Longitud=0;
    };
    struct FAcceso
    {
        int32 Nodo=INDEX_NONE;
        int32 N=0;
    };
    struct FCita
    {
        TArray<int32> Fuentes;
        TArray<FString> Roles;
    };
    struct FOrdenado
    {
        int32 Doc=INDEX_NONE;
        double Puntos=0.;
        static bool Antes(const FOrdenado& A,const FOrdenado& B)
        {
            if(A.Puntos!=B.Puntos)return A.Puntos>B.Puntos;
            return A.Doc<B.Doc;
        }
    };
}

struct FAstraRedInterna
{
    using FR=FAstraRedLocal;
    using FObj=AstraDatos::FObjeto;
    TArray<FR::FNodo> Nodos;
    TArray<FR::FRelacion> Relaciones;
    TArray<FR::FFuente> Fuentes;
    TMap<FString,int32> PorId;
    TMap<FString,TArray<int32>> PorTitulo;
    TMap<FString,AstraRedLectura::FAcceso> Atajos;
    TMap<FString,FString> Alias;
    TSet<FString> Parar,Fuera,Genericas,Entidades;
    TMap<FString,AstraRedLectura::FTermino> Palabras;
    TArray<AstraRedLectura::FDocumento> Documentos;
    TArray<int32> Encabezados;
    TArray<TArray<int32>> Adyacentes;
    TArray<int32> Costes;
    int32 LongitudAlias=1,Filas=0;
    TArray<uint8> Vectores;
    static constexpr int32 Dimension=384;
    static constexpr int32 TamFirma=40;

    int32 Pos(const FString& S)const
    {
        const int32* Indice=PorId.Find(S.ToLower());
        return Indice ? *Indice : INDEX_NONE;
    }

    static bool HayPaso(const FR::FNodo& N,int32 P)
    {
        return P==0 || (P>0 && N.Pasos.IsValidIndex(P-1) && N.Pasos[P-1].N==P);
    }

    const int8* Vector(int32 I)const
    {
        return Vectores.IsEmpty() || I<0 || I>=Filas ? nullptr :
               reinterpret_cast<const int8*>(Vectores.GetData()+TamFirma+Dimension*I);
    }

    bool LeerNodos(const FObj& Json)
    {
        using namespace AstraRedLectura;
        using AstraDatos::Cadena;
        for(const auto& Item:Campo(Json,TEXT("fuentes")))
        {
            const auto& V=Item->AsArray();
            if(V.Num()!=2)return false;
            auto& F=Fuentes.AddDefaulted_GetRef();
            F.Titulo=V[0]->AsString();
            F.Url=V[1]->AsString();
            if(!F.Url.StartsWith(TEXT("https://")) && !F.Url.StartsWith(TEXT("http://")))return false;
        }
        if(Fuentes.IsEmpty())return false;
        const auto& Lista=Campo(Json,TEXT("nodos"));
        if(Lista.IsEmpty())return false;
        Nodos.Reserve(Lista.Num());
        PorId.Reserve(Lista.Num());
        for(const auto& Item:Lista)
        {
            const auto& J=Item->AsObject();
            if(!J)return false;
            const int32 Ind=Nodos.Num();
            auto& F=Nodos.AddDefaulted_GetRef();
            F.Id=Cadena(J,TEXT("id"));
            F.Tipo=Cadena(J,TEXT("tipo"));
            F.Titulo=Cadena(J,TEXT("titulo"));
            F.Grupo=Cadena(J,TEXT("grupo"));
            F.Resumen=Cadena(J,TEXT("resumen"));
            F.Limite=Cadena(J,TEXT("limite"));
            F.Comando=Cadena(J,TEXT("comando"));
            F.Instruccion=Cadena(J,TEXT("instruccion"));
            F.Origen=Cadena(J,TEXT("origen"));
            F.Base=Cadena(J,TEXT("base"));
            F.Panel=Cadena(J,TEXT("panel"));
            F.Zona=Cadena(J,TEXT("zona"));
            F.Patologia=Cadena(J,TEXT("patologia"));
            F.Bloque=Cadena(J,TEXT("bloque"));
            F.Pieza=int32(Numero(J,TEXT("pieza"),-1.));
            F.N=int32(Numero(J,TEXT("n")));
            F.Inicio=Numero(J,TEXT("inicio"),-1.);
            F.Duracion=Numero(J,TEXT("duracion"),-1.);
            J->TryGetBoolField(TEXT("aproximado"),F.Aproximado);
            if(F.Id.IsEmpty() || F.Tipo.IsEmpty() || F.Titulo.IsEmpty() || PorId.Contains(F.Id.ToLower()))return false;
            if(!Indices(J,TEXT("fuentes"),Fuentes.Num(),F.Fuentes) || F.Fuentes.IsEmpty())return false;
            PorId.Add(F.Id.ToLower(),Ind);
            PorTitulo.FindOrAdd(Plano(F.Titulo)).Add(Ind);
            for(const auto& Paso:Campo(J,TEXT("pasos")))
            {
                const auto& P=Paso->AsObject();
                if(!P)return false;
                auto& T=F.Pasos.AddDefaulted_GetRef();
                T.N=int32(Numero(P,TEXT("n")));
                T.Nombre=Cadena(P,TEXT("nombre"));
                T.Texto=Cadena(P,TEXT("texto"));
                T.Comando=Cadena(P,TEXT("comando"));
                T.Inicio=Numero(P,TEXT("inicio"),-1.);
                T.Fin=Numero(P,TEXT("fin"),-1.);
                if(T.N!=F.Pasos.Num() || T.Inicio<0. || T.Fin<=T.Inicio || T.Texto.IsEmpty())return false;
                if(!Indices(P,TEXT("fuentes"),Fuentes.Num(),T.Fuentes))return false;
            }
        }
        for(const auto& F:Nodos)
        {
            if(!F.Base.IsEmpty() && Pos(F.Base)==INDEX_NONE)return false;
            if(!F.Zona.IsEmpty() && Pos(F.Zona)==INDEX_NONE)return false;
            if(!F.Patologia.IsEmpty() && Pos(F.Patologia)==INDEX_NONE)return false;
            if(F.N>0 && (F.Base.IsEmpty() || !HayPaso(Nodos[Pos(F.Base)],F.N)))return false;
        }
        for(const auto& Item:Campo(Json,TEXT("comandos")))
        {
            const auto& V=Item->AsArray();
            if(V.Num()!=3)return false;
            FAcceso A;
            A.Nodo=int32(V[1]->AsNumber());
            A.N=int32(V[2]->AsNumber());
            if(!Nodos.IsValidIndex(A.Nodo) || !HayPaso(Nodos[A.Nodo],A.N))return false;
            Atajos.Add(V[0]->AsString(),A);
        }
        for(const auto& Item:Campo(Json,TEXT("vertices")))
        {
            const auto& V=Item->AsArray();
            if(V.Num()!=9)return false;
            FR::FVertice P;
            P.Zona=V[0]->AsString();
            P.Pieza=V[1]->AsString();
            P.Rotulo=V[2]->AsString();
            P.Archivo=V[3]->AsString();
            P.Vertice=int32(V[4]->AsNumber());
            P.PosicionCm=FVector(V[5]->AsNumber(),V[6]->AsNumber(),V[7]->AsNumber());
            P.SHA256=V[8]->AsString();
            const int32 I=Pos(P.Zona),D=Pos(P.Pieza);
            if(!Nodos.IsValidIndex(I) || !Nodos.IsValidIndex(D) || P.Vertice<0)return false;
            Nodos[I].Vertices.Add(P);
            Nodos[D].Vertices.Add(P);
        }
        return true;
    }

    int32 Prioridad(int32 Nodo,int32 Ind) const
    {
        const auto& F=Nodos[Nodo];
        const auto& R=Relaciones[Ind];
        const FString& C=R.Clase;
        if(F.Tipo==TEXT("pieza"))
        {
            if(C==TEXT("nominal"))return 0;
            if(C==TEXT("entrada"))return 1;
            if(C==TEXT("metodo"))return 2;
            if(C==TEXT("zona"))return 3;
            if(C==TEXT("anatomia"))return 4;
            return 5;
        }
        if(F.Tipo==TEXT("zona") && C==TEXT("zona"))
        {
            for(const auto& P:F.Vertices)if(P.Pieza==R.Hasta)return 1;
            return 9;
        }
        if(C==TEXT("ejercicio") || C==TEXT("publicacion") || C==TEXT("clinica"))return 0;
        if(C==TEXT("ficha") || C==TEXT("taller") || C==TEXT("molecula") || C==TEXT("guia") || C==TEXT("plano"))return 1;
        if(C==TEXT("programa") || C==TEXT("caso") || C==TEXT("contrato") || C==TEXT("nominal"))return 2;
        if(C==TEXT("aula") && R.Desde==F.Id)return 3;
        if(C==TEXT("indice") || C==TEXT("mapa"))return 4;
        if(C==TEXT("entrada") || C==TEXT("secuencia"))return 8;
        return 6;
    }

    bool LeerRelaciones(const FObj& Json)
    {
        using namespace AstraRedLectura;
        const auto Clases=Cadenas(Json,TEXT("clases"));
        const auto Nombres=Cadenas(Json,TEXT("nombres"));
        const auto Limites=Cadenas(Json,TEXT("limites"));
        const auto Roles=Cadenas(Json,TEXT("roles"));
        TArray<FCita> Apoyos;
        for(const auto& Item:Campo(Json,TEXT("apoyos")))
        {
            auto& C=Apoyos.AddDefaulted_GetRef();
            const auto& V=Item->AsArray();
            if(V.IsEmpty() || V.Num()%2!=0)return false;
            for(int32 I=0;I<V.Num();I+=2)
            {
                const int32 Fuente=int32(V[I]->AsNumber()),Rol=int32(V[I+1]->AsNumber());
                if(!Fuentes.IsValidIndex(Fuente) || !Roles.IsValidIndex(Rol))return false;
                C.Fuentes.Add(Fuente);
                C.Roles.Add(Roles[Rol]);
            }
        }
        const auto& Tabla=Campo(Json,TEXT("relaciones"));
        if(Tabla.IsEmpty())return false;
        Relaciones.Reserve(Tabla.Num());
        Costes.Reserve(Tabla.Num());
        Adyacentes.SetNum(Nodos.Num());
        for(const auto& Item:Tabla)
        {
            const auto& V=Item->AsArray();
            if(V.Num()!=11)return false;
            const int32 I=Relaciones.Num();
            const int32 A=int32(V[1]->AsNumber()),B=int32(V[2]->AsNumber()),T=int32(V[3]->AsNumber());
            const int32 K=int32(V[4]->AsNumber()),L=int32(V[5]->AsNumber()),C=int32(V[7]->AsNumber());
            if(!Nodos.IsValidIndex(A) || !Nodos.IsValidIndex(B) || A==B || !Clases.IsValidIndex(T) ||
               !Nombres.IsValidIndex(K) || !Limites.IsValidIndex(L) || !Apoyos.IsValidIndex(C))return false;
            auto& R=Relaciones.AddDefaulted_GetRef();
            R.Id=V[0]->AsString();
            R.Desde=Nodos[A].Id;
            R.Hasta=Nodos[B].Id;
            R.Clase=Clases[T];
            R.Vinculo=Nombres[K];
            R.Alcance=Limites[L];
            R.Origen=V[6]->AsString();
            R.Fuentes=Apoyos[C].Fuentes;
            R.Roles=Apoyos[C].Roles;
            R.PasoDesde=int32(V[8]->AsNumber());
            R.PasoHasta=int32(V[9]->AsNumber());
            if(!HayPaso(Nodos[A],R.PasoDesde) || !HayPaso(Nodos[B],R.PasoHasta))return false;
            Costes.Add(FMath::Clamp(int32(V[10]->AsNumber()),1,5000));
            Nodos[A].Sale.Add(I);
            Nodos[B].Entra.Add(I);
            Adyacentes[A].Add(I);
            Adyacentes[B].Add(I);
        }
        for(int32 I=0;I<Nodos.Num();++I)
        {
            Adyacentes[I].Sort([this,I](int32 A,int32 B)
            {
                const int32 X=Prioridad(I,A),Y=Prioridad(I,B);
                if(X!=Y)return X<Y;
                if(Costes[A]!=Costes[B])return Costes[A]<Costes[B];
                return A<B;
            });
        }
        return true;
    }

    bool LeerIndice(const FObj& Json)
    {
        using namespace AstraRedLectura;
        using AstraDatos::Cadena;
        if(int32(Numero(Json,TEXT("dimension")))!=Dimension)return false;
        Filas=int32(Numero(Json,TEXT("filas")));
        if(Filas<1 || Filas>1000000)return false;
        AgregarSet(Cadena(Json,TEXT("parar")),Parar);
        AgregarSet(Cadena(Json,TEXT("fuera")),Fuera);
        AgregarSet(Cadena(Json,TEXT("genericas")),Genericas);
        AgregarSet(Cadena(Json,TEXT("entidades")),Entidades);
        for(const auto& Item:Campo(Json,TEXT("alias")))
        {
            const auto& V=Item->AsArray();
            if(V.Num()!=2)return false;
            const FString K=V[0]->AsString();
            TArray<FString> P;
            K.ParseIntoArrayWS(P);
            LongitudAlias=FMath::Max(LongitudAlias,P.Num());
            Alias.Add(K,V[1]->AsString());
        }
        LongitudAlias=FMath::Min(LongitudAlias,8);
        const auto& Vocabulario=Campo(Json,TEXT("lexico"));
        Palabras.Reserve(Vocabulario.Num());
        for(const auto& Item:Vocabulario)
        {
            const auto& V=Item->AsArray();
            if(V.Num()!=3)return false;
            auto& T=Palabras.FindOrAdd(V[0]->AsString());
            T.Idf=V[1]->AsNumber()*.001;
            T.Vector=int32(V[2]->AsNumber());
            if(T.Vector>=Filas || T.Vector<INDEX_NONE)return false;
        }
        const auto& Tabla=Campo(Json,TEXT("documentos"));
        Documentos.Reserve(Tabla.Num());
        Encabezados.Init(INDEX_NONE,Nodos.Num());
        for(const auto& Item:Tabla)
        {
            const auto& V=Item->AsArray();
            if(V.Num()!=5)return false;
            const int32 I=Documentos.Num();
            auto& Doc=Documentos.AddDefaulted_GetRef();
            Doc.Nodo=int32(V[0]->AsNumber());
            Doc.N=int32(V[1]->AsNumber());
            if(!Nodos.IsValidIndex(Doc.Nodo) || !HayPaso(Nodos[Doc.Nodo],Doc.N))return false;
            if(!Doc.N)Encabezados[Doc.Nodo]=I;
            for(int32 CampoI=0;CampoI<3;++CampoI)
            {
                TArray<FString> P;
                V[2+CampoI]->AsString().ParseIntoArrayWS(P);
                Doc.Longitud+=P.Num();
                for(const FString& S:P)
                {
                    auto* T=Palabras.Find(S);
                    if(!T)return false;
                    if(T->Entradas.IsEmpty() || T->Entradas.Last().Doc!=I)
                    {
                        auto& Nueva=T->Entradas.AddDefaulted_GetRef();
                        Nueva.Doc=I;
                    }
                    auto& Presencia=T->Entradas.Last();
                    Presencia.Campos|=uint8(1u<<CampoI);
                    if(Presencia.Veces<255u)++Presencia.Veces;
                }
            }
        }
        if(Encabezados.Contains(INDEX_NONE) || Documentos.Num()>Filas || Palabras.IsEmpty())return false;
        const FString Firma=Cadena(Json,TEXT("cabecera"));
        if(Firma.Len()==TamFirma && FFileHelper::LoadFileToArray(Vectores,*AstraDatos::Ruta(TEXT("red_vectores.bin"))))
        {
            bool Bien=Vectores.Num()==TamFirma+Filas*Dimension;
            for(int32 I=0;Bien && I<TamFirma;++I)Bien=Vectores[I]==uint8(Firma[I]);
            if(!Bien)Vectores.Empty();
        }
        return true;
    }

    TArray<FString> Terminos(const TArray<FString>& Crudas,int32& Desconocidas)const
    {
        TArray<FString> Salida;
        Desconocidas=0;
        for(int32 I=0;I<Crudas.Num() && Salida.Num()<24;)
        {
            FString K=Crudas[I],S;
            int32 Consumo=1;
            for(int32 N=1;N<=LongitudAlias && I+N<=Crudas.Num();++N)
            {
                if(N>1)S.AppendChar(TEXT(' '));
                S+=Crudas[I+N-1];
                if(const auto* Equiv=Alias.Find(S)){K=*Equiv;Consumo=N;}
            }
            I+=Consumo;
            if(K.Len()<2 || Parar.Contains(K))continue;
            const auto* T=Palabras.Find(K);
            if((!T || T->Entradas.IsEmpty()) && K.Len()>4)
            {
                // Normalizar sólo voces desconocidas que tienen una variante indexada.
                const FString Original=K;
                auto Existe=[this,&T,&K](const FString& Candidata)
                {
                    const auto* Equivalente=Alias.Find(Candidata);
                    const FString& V=Equivalente?*Equivalente:Candidata;
                    const auto* Entrada=Palabras.Find(V);
                    if(!Entrada || Entrada->Entradas.IsEmpty())return false;
                    T=Entrada;
                    K=V;
                    return true;
                };
                if(Original.EndsWith(TEXT("s")) && !Existe(Original.Left(Original.Len()-1)) && Original.EndsWith(TEXT("es")))
                    Existe(Original.Left(Original.Len()-2));
                if((!T || T->Entradas.IsEmpty()) && Original.Len()>7)
                {
                    for(const TCHAR* Final:{TEXT("torio"),TEXT("toria"),TEXT("torios"),TEXT("torias")})
                        if(Original.EndsWith(Final))
                        {
                            Existe(Original.Left(Original.Len()-FString(Final).Len())+TEXT("r"));
                            break;
                        }
                    for(const TCHAR* Final:{TEXT("izar"),TEXT("iza"),TEXT("izan"),TEXT("izas"),TEXT("izaba"),TEXT("izando"),TEXT("izado"),TEXT("izada")})
                        if(Original.EndsWith(Final))
                        {
                            const FString Raiz=Original.Left(Original.Len()-FString(Final).Len());
                            if(!Existe(Raiz+TEXT("izacion")) && !Existe(Raiz+TEXT("isis")) && Raiz.EndsWith(TEXT("t")))
                                Existe(Raiz.Left(Raiz.Len()-1)+TEXT("sis"));
                            break;
                        }
                }
            }
            if(T && !T->Entradas.IsEmpty())Salida.AddUnique(K);
            else if(K.Len()>=4 && !K.IsNumeric())++Desconocidas;
        }
        return Salida;
    }

    static double Norma(const int8* P)
    {
        int32 Q=0;
        for(int32 I=0;I<Dimension;++I)Q+=int32(P[I])*int32(P[I]);
        return FMath::Sqrt(double(Q));
    }

    bool Proyeccion(const TArray<FString>& Consulta,TArray<double>& Salida)const
    {
        if(Vectores.IsEmpty())return false;
        Salida.Init(0.,Dimension);
        for(int32 I=0;I<Consulta.Num();++I)
        {
            FString Frase;
            for(int32 N=0;N<3 && I+N<Consulta.Num();++N)
            {
                if(N)Frase.AppendChar(TEXT(' '));
                Frase+=Consulta[I+N];
                const auto* Term=Palabras.Find(Frase);
                const int8* X=Term ? Vector(Term->Vector) : nullptr;
                if(!X)continue;
                const double Largo=Norma(X);
                if(Largo<=0.)continue;
                const double W=FMath::Sqrt(FMath::Max(.5,Term->Idf))*(N?1.25:1.)/Largo;
                for(int32 J=0;J<Dimension;++J)Salida[J]+=double(X[J])*W;
            }
        }
        double Q=0.;
        for(double X:Salida)Q+=X*X;
        if(Q<=1.e-8)return false;
        Q=1./FMath::Sqrt(Q);
        for(double& X:Salida)X*=Q;
        return true;
    }

    double Similitud(int32 I,const TArray<double>& Consulta)const
    {
        const int8* P=Vector(I);
        if(!P)return 0.;
        const double Largo=Norma(P);
        if(Largo<=0.)return 0.;
        double Prod=0.;
        for(int32 J=0;J<Dimension;++J)Prod+=Consulta[J]*double(P[J]);
        return FMath::Clamp(Prod/Largo,-.2,.95);
    }
};

namespace AstraRedLectura
{
    static int32 Cuenta(uint32 M)
    {
        int32 C=0;
        while(M){M&=M-1u;++C;}
        return C;
    }

    static bool EsNumero(const FString& S)
    {
        if(S.IsEmpty() || S.Len()>6)return false;
        for(TCHAR C:S)if(C<TEXT('0') || C>TEXT('9'))return false;
        return true;
    }

    struct FHuella
    {
        uint32 Visto=0,Encabezado=0;
        double Peso=0.;
    };

    // Estas clases de consulta sólo modifican la prioridad. No añaden aristas al grafo.
    struct FIntencion
    {
        bool Pregunta=false,Actividad=false,ConsignaFisica=false;
        TMap<FString,double> Preferidos;
        explicit FIntencion(const FString& S)
        {
            const FString T=TEXT(" ")+S+TEXT(" ");
            auto Hay=[&T](std::initializer_list<const TCHAR*> Lista)
            {
                for(const TCHAR* Q:Lista)if(T.Contains(Q,ESearchCase::CaseSensitive))return true;
                return false;
            };
            auto Sube=[this](double Valor,std::initializer_list<const TCHAR*> Lista)
            {
                for(const TCHAR* Tipo:Lista)
                {
                    double& X=Preferidos.FindOrAdd(FString(Tipo));
                    X=FMath::Max(X,Valor);
                }
            };
            // Una consigna explícita conserva la búsqueda de ejercicios del aula.
            // Sin ella, el esfuerzo físico tiene prioridad sobre «ejercicio de…».
            const bool Ejercicio=Hay({TEXT(" ejercicio "),TEXT(" ejercicios ")});
            const bool Consigna=Hay({TEXT(" pregunta "),TEXT(" cuestionario "),TEXT(" evaluacion "),TEXT(" consigna ")}) ||
                (Ejercicio && Hay({TEXT(" resolv"),TEXT(" resuelv"),TEXT(" solucion "),TEXT(" contest"),TEXT(" responder ")}));
            const bool Modalidad=Ejercicio && Hay({TEXT(" fuerza "),TEXT(" pesas "),TEXT(" resistencia "),
                TEXT(" bicicleta "),TEXT(" bici "),TEXT(" aerob"),TEXT(" correr "),TEXT(" carrera "),TEXT(" fisico "),TEXT(" fisica ")}) &&
                !Hay({TEXT(" ejercicio sobre "),TEXT(" ejercicio del "),TEXT(" resistencia a "),TEXT(" resistencia vascular "),
                      TEXT(" resistencia bronquial "),TEXT(" fuerza de contraccion ")});
            Actividad=Modalidad && !Consigna;
            ConsignaFisica=Modalidad && Consigna;
            Pregunta=Consigna || (!Actividad && (Hay({TEXT(" ejercicio de "),TEXT(" ejercicio del "),
                                                     TEXT(" ejercicio sobre ")}) || S==TEXT("ejercicio")));
            if(Hay({TEXT(" historia"),TEXT(" descubr"),TEXT(" invent"),TEXT(" quien "),TEXT(" siglo "),TEXT(" primera vez ")}))
            {
                Sube(.265,{TEXT("historia")});
                Sube(.065,{TEXT("proteina")});
            }
            if(Hay({TEXT(" estructur"),TEXT(" proteina"),TEXT(" ligando"),TEXT(" receptor"),TEXT(" mapa "),TEXT(" molecular"),TEXT(" criomicroscop")}))
            {
                Sube(.135,{TEXT("molecula")});
                Sube(.048,{TEXT("proteina")});
            }
            if(Hay({TEXT(" pdb "),TEXT(" emdb "),TEXT(" emd ")}))Sube(.325,{TEXT("molecula")});
            if(Hay({TEXT(" medicamento"),TEXT(" farmac"),TEXT(" tratamiento"),TEXT(" diana "),TEXT(" bloquea"),TEXT(" inhib"),TEXT(" actua "),TEXT(" intervencion")}))
                Sube(.26,{TEXT("intervencion")});
            if(Hay({TEXT(" ensayo"),TEXT(" estudio"),TEXT(" articulo"),TEXT(" paciente"),TEXT(" resultado"),TEXT(" grupo"),TEXT(" publicacion"),TEXT(" placebo "),TEXT(" controlado ")}))
                Sube(.235,{TEXT("estudio"),TEXT("lectura")});
            if(Hay({TEXT(" simul"),TEXT(" escenario"),TEXT(" comparador"),TEXT(" biofisica"),TEXT(" modelo "),TEXT(" si el "),TEXT(" si la "),TEXT(" ocurre si "),TEXT(" pasa si "),TEXT(" al bajar ")}))
                Sube(.25,{TEXT("ensayo")});
            if(Hay({TEXT(" experiment"),TEXT(" modelo ")}))Sube(.118,{TEXT("historia"),TEXT("ensayo"),TEXT("proteina")});
            if(Hay({TEXT(" tomograf"),TEXT(" tc "),TEXT(" tac "),TEXT(" corte "),TEXT(" cortes "),TEXT(" hu "),TEXT(" voxel")}))
            {
                Sube(.175,{TEXT("tc"),TEXT("corte")});
                Sube(.065,{TEXT("analisis"),TEXT("taller")});
            }
            if(Hay({TEXT(" mpr "),TEXT(" multiplanar"),TEXT(" tres planos "),TEXT(" coronal "),TEXT(" sagital "),TEXT(" axial "),TEXT(" ijk "),TEXT(" mascara"),TEXT(" s0")}))
                Sube(.28,{TEXT("tc"),TEXT("corte")});
            if(Hay({TEXT(" tecnica"),TEXT(" metodo de imagen "),TEXT(" contrastar ")}))
            {
                Sube(.24,{TEXT("metodo")});
                Sube(.11,{TEXT("analisis")});
            }
            if(Hay({TEXT(" taller"),TEXT(" medir "),TEXT(" medicion"),TEXT(" instrumento"),TEXT(" regla "),TEXT(" comparar "),TEXT(" practica ")}))
            {
                Sube(.148,{TEXT("taller")});
                Sube(.067,{TEXT("analisis"),TEXT("corte")});
            }
            if(Hay({TEXT(" guia "),TEXT(" paso "),TEXT(" recorrido"),TEXT(" laboratorio "),TEXT(" video "),TEXT(" oir "),TEXT(" escucha")}))
                Sube(.15,{TEXT("proteina"),TEXT("corte"),TEXT("zona"),TEXT("ensayo")});
            if(Hay({TEXT(" region "),TEXT(" donde esta"),TEXT(" donde ubic"),TEXT(" donde queda "),TEXT(" ubicar "),TEXT(" ubicacion ")}))
            {
                Sube(.27,{TEXT("zona")});
                Sube(.068,{TEXT("pieza")});
            }
            if(Hay({TEXT(" pieza"),TEXT(" inventario "),TEXT(" glb "),TEXT(" vertice"),TEXT(" rotulo")}))Sube(.30,{TEXT("pieza")});
            if(Hay({TEXT(" contrato"),TEXT(" entrada"),TEXT(" salida"),TEXT(" sistema")}))Sube(.192,{TEXT("sistema")});
            if(Hay({TEXT(" curso "),TEXT(" documental ")}))Sube(.285,{TEXT("curso")});
        }

        double Valor(const FString& Tipo)const
        {
            double V=Preferidos.FindRef(Tipo);
            if(Tipo==TEXT("pregunta"))return Pregunta ? .34 : -.47;
            if(Tipo==TEXT("funcion"))V+=.062;
            else if(Tipo==TEXT("patologia"))V+=.044;
            else if(Tipo==TEXT("analisis"))V+=.05;
            else if(Tipo==TEXT("historia"))V+=.013;
            else if(Tipo==TEXT("lectura"))V-=.081;
            else if(Tipo==TEXT("estudio"))V-=.104;
            else if(Tipo==TEXT("molecula"))V-=.048;
            else if(Tipo==TEXT("curso") || Tipo==TEXT("sistema"))V-=.12;
            else if(Tipo==TEXT("metodo"))V-=V>0. ? .13 : .255;
            else if(Tipo==TEXT("pieza"))V-=.105;
            else if(Tipo==TEXT("tc"))V-=.097;
            else if(Tipo==TEXT("zona"))V-=.032;
            else if(Tipo==TEXT("corte") || Tipo==TEXT("intervencion") || Tipo==TEXT("ensayo"))V-=.016;
            return V;
        }
    };
}

bool FAstraRedLocal::Cargar()
{
    using namespace AstraRedLectura;
    if(Lista())return true;
    auto Json=AstraDatos::Leer(TEXT("red_atlas.json"));
    if(!Json || Numero(Json,TEXT("version"))!=1.)return false;
    auto Fichero=MakeShared<FAstraRedInterna>();
    if(!Fichero->LeerNodos(Json) || !Fichero->LeerRelaciones(Json) || !Fichero->LeerIndice(Json))return false;
    Datos=Fichero;
    return true;
}
bool FAstraRedLocal::Lista()const{return Datos.IsValid() && !Datos->Nodos.IsEmpty();}
bool FAstraRedLocal::ConVectores()const{return Lista() && !Datos->Vectores.IsEmpty();}
int32 FAstraRedLocal::Cantidad()const{return Lista()?Datos->Nodos.Num():0;}
int32 FAstraRedLocal::Enlaces()const{return Lista()?Datos->Relaciones.Num():0;}
int32 FAstraRedLocal::Referencias()const{return Lista()?Datos->Fuentes.Num():0;}

FString FAstraRedLocal::IdPieza(int32 Numero)
{
    return Numero>=0 ? FString::Printf(TEXT("pieza:%d"),Numero) : FString();
}
FString FAstraRedLocal::IdTC(const FString& Mascara)
{
    return Mascara.IsEmpty() || Mascara.StartsWith(TEXT("tc:")) ? Mascara : TEXT("tc:")+Mascara;
}
FString FAstraRedLocal::IdEstudio(const FString& Patologia)
{
    FString K=Patologia.ToLower().TrimStartAndEnd();
    if(K.StartsWith(TEXT("estudio:")))return K;
    K.RemoveFromStart(TEXT("taller_estudio_"));
    K.RemoveFromStart(TEXT("taller_molecula_"));
    K.RemoveFromStart(TEXT("fx_"));
    return K.IsEmpty() ? FString() : TEXT("estudio:")+K;
}
FString FAstraRedLocal::IdPregunta(const FString& Guia,int32 Numero)
{
    return Guia.IsEmpty() || Numero<1 ? FString() : FString::Printf(TEXT("pregunta:%s:%d"),*Guia,Numero);
}
FString FAstraRedLocal::Resolver(const FString& Clave,int32* Numero)const
{
    using namespace AstraRedLectura;
    if(Numero)*Numero=0;
    if(!Lista() || Clave.IsEmpty() || Clave.Len()>800)return FString();
    FString K=Clave.ToLower().TrimStartAndEnd();
    int32 At=INDEX_NONE,N=0;
    if(K.FindLastChar(TEXT('@'),At))
    {
        const FString PasoTexto=K.Mid(At+1);
        if(!EsNumero(PasoTexto))return FString();
        N=FCString::Atoi(*PasoTexto);
        if(N<=0)return FString();
        K=K.Left(At).TrimStartAndEnd();
    }
    int32 I=Datos->Pos(K);
    if(I==INDEX_NONE)
    {
        const FString Q=Plano(K);
        const auto* A=Datos->Atajos.Find(K);
        if(!A)A=Datos->Atajos.Find(Q);
        if(A)
        {
            I=A->Nodo;
            if(!N)N=A->N;
        }
        else
        {
            FString Cod=Q;
            Cod.RemoveFromStart(TEXT("pieza "));
            if(EsNumero(Cod))I=Datos->Pos(IdPieza(FCString::Atoi(*Cod)));
        }
    }
    if(!Datos->Nodos.IsValidIndex(I) || !Datos->HayPaso(Datos->Nodos[I],N))return FString();
    if(Numero)*Numero=N;
    return Datos->Nodos[I].Id;
}

const FAstraRedLocal::FNodo* FAstraRedLocal::Nodo(const FString& Id)const
{
    if(!Lista())return nullptr;
    int32 I=Datos->Pos(Id);
    if(I==INDEX_NONE)I=Datos->Pos(Resolver(Id));
    return Datos->Nodos.IsValidIndex(I) ? &Datos->Nodos[I] : nullptr;
}
const FAstraRedLocal::FPaso* FAstraRedLocal::Paso(const FString& Id,int32 N)const
{
    const FNodo* F=Nodo(Id);
    return F && N>0 && F->Pasos.IsValidIndex(N-1) ? &F->Pasos[N-1] : nullptr;
}
const FAstraRedLocal::FRelacion* FAstraRedLocal::Relacion(int32 Indice)const
{
    return Lista() && Datos->Relaciones.IsValidIndex(Indice) ? &Datos->Relaciones[Indice] : nullptr;
}
const FAstraRedLocal::FFuente* FAstraRedLocal::Fuente(int32 Indice)const
{
    return Lista() && Datos->Fuentes.IsValidIndex(Indice) ? &Datos->Fuentes[Indice] : nullptr;
}
TArray<int32> FAstraRedLocal::Vecinos(const FString& Id,const FString& Clase)const
{
    TArray<int32> Salida;
    const FNodo* F=Nodo(Id);
    if(!F)return Salida;
    const auto& En=Datos->Adyacentes[Datos->Pos(F->Id)];
    if(Clase.IsEmpty())return En;
    for(int32 I:En)if(Datos->Relaciones[I].Clase==Clase)Salida.Add(I);
    return Salida;
}

TArray<FAstraRedLocal::FResultado> FAstraRedLocal::Buscar(const FString& Texto,int32 CantidadMax,const FString& Tipo)const
{
    using namespace AstraRedLectura;
    TArray<FResultado> Salida;
    if(!Lista() || CantidadMax<=0 || Texto.IsEmpty() || Texto.Len()>650)return Salida;
    const int32 Maximo=FMath::Min(500,CantidadMax);
    const auto& Base=*Datos;
    const FString S=Plano(Texto);
    if(S.IsEmpty())return Salida;
    FString Filtro=Plano(Tipo);
    if(Filtro==TEXT("todos"))Filtro.Reset();
    if(const auto* Iguales=Base.PorTitulo.Find(S))
    {
        if(!Filtro.IsEmpty() || (S.Contains(TEXT(" ")) && !Base.Atajos.Contains(S)))
        {
            for(int32 I:*Iguales)
            {
                const auto& F=Base.Nodos[I];
                if(Admite(F.Tipo,Filtro))Salida.Add(FResultado{F.Id,0,2.});
                if(Salida.Num()>=Maximo)break;
            }
            if(!Salida.IsEmpty())return Salida;
        }
    }
    int32 PasoExacto=0;
    const FString Clave=Resolver(Texto,&PasoExacto);
    if(const auto* F=!Clave.IsEmpty() ? Nodo(Clave) : nullptr)
    {
        if(Admite(F->Tipo,Filtro))
        {
            Salida.Add(FResultado{F->Id,PasoExacto,2.});
            return Salida;
        }
    }
    TArray<FString> Crudas;
    S.ParseIntoArrayWS(Crudas);
    for(const FString& P:Crudas)if(Base.Fuera.Contains(P))return Salida;
    const FString Acolchado=TEXT(" ")+S+TEXT(" ");
    for(const TCHAR* Fuera:{TEXT(" que tengo "),TEXT(" tengo sintomas "),TEXT(" tengo asma "),TEXT(" me recomiendas "),
        TEXT(" me recomendas "),TEXT(" debo tomar "),TEXT(" tengo que tomar "),TEXT(" puedo tomar "),TEXT(" mi tratamiento "),
        TEXT(" me pasa "),TEXT(" tengo dolor "),TEXT(" recetame "),TEXT(" mi diagnostico "),TEXT(" diagnosticarme ")})
        if(Acolchado.Contains(Fuera,ESearchCase::CaseSensitive))return Salida;
    // Es distinta una decisión terapéutica personal de pedir una explicación
    // o preguntar cómo se usa una herramienta del visor.
    auto Frase=[&Acolchado](std::initializer_list<const TCHAR*> Expresiones)
    {
        for(const TCHAR* Q:Expresiones)if(Acolchado.Contains(Q,ESearchCase::CaseSensitive))return true;
        return false;
    };
    if(Frase({TEXT(" me "),TEXT(" yo "),TEXT(" necesito "),TEXT(" deberia "),TEXT(" debo "),TEXT(" mi ")}))
    {
        const bool Consejo=Frase({TEXT(" recomiend"),TEXT(" recomenda"),TEXT(" aconsej"),TEXT(" convien"),TEXT(" convendr")});
        const bool Decision=Frase({TEXT(" tratamiento"),TEXT(" medicament"),TEXT(" medicin"),TEXT(" farmaco"),TEXT(" medicacion"),
                         TEXT(" empezar "),TEXT(" iniciar "),TEXT(" tomar "),TEXT(" tome "),TEXT(" usar "),TEXT(" uso ")});
        const bool Peticion=Frase({TEXT(" necesito "),TEXT(" deberia "),TEXT(" debo "),TEXT(" indicar"),TEXT(" indiques "),
                         TEXT(" empiece "),TEXT(" mejor que "),TEXT(" para mi ")});
        const bool ConsultaEducativa=Frase({TEXT(" explic"),TEXT(" aprend"),TEXT(" entend"),TEXT(" repas"),TEXT(" observar "),
                         TEXT(" estudi"),TEXT(" simulac"),TEXT(" guia "),TEXT(" ejercicio "),TEXT(" taller "),TEXT(" clase "),
                         TEXT(" lectura "),TEXT(" imagen "),TEXT(" visor "),TEXT(" recorrido "),TEXT(" herramienta ")});
        if(!ConsultaEducativa && (Consejo || (Decision && Peticion)))return Salida;
    }
    const FIntencion Quiere(S);
    if(Filtro.IsEmpty())
    {
        if(Quiere.Pregunta)Filtro=TEXT("pregunta");
        else if(Acolchado.Contains(TEXT(" contrato ")))Filtro=TEXT("sistema");
        else if(Acolchado.Contains(TEXT(" curso ")))Filtro=TEXT("curso");
    }
    int32 Desconocidas=0;
    if(Quiere.Actividad && Filtro!=TEXT("pregunta"))
    {
        // Conservar la modalidad y añadir el proceso fisiológico, sin elegir un capítulo.
        bool Fuerza=false;
        for(auto& Termino:Crudas)
        {
            if(Termino==TEXT("pesas"))Termino=TEXT("fuerza");
            if(Termino==TEXT("bici"))Termino=TEXT("bicicleta");
            if(Termino==TEXT("fisico") || Termino==TEXT("fisica") || Termino==TEXT("resistencia"))Termino=TEXT("esfuerzo");
            if(Termino==TEXT("fuerza"))Fuerza=true;
        }
        Crudas.Add(Fuerza ? TEXT("contraccion") : TEXT("esfuerzo"));
        Crudas.Add(TEXT("muscular"));
    }
    auto Pal=Base.Terminos(Crudas,Desconocidas);
    // El mismo término «motor» puede designar un consumidor de ATP o una máquina
    // que lo produce. La segunda interpretación necesita una mención de síntesis.
    if(Pal.Contains(TEXT("atp")) && !Pal.Contains(TEXT("atpsintasa")) && Pal.Num()<24)
    {
        const bool Maquina=Frase({TEXT(" motor"),TEXT(" rotor"),TEXT(" maquina"),TEXT(" giratori"),TEXT(" rotatori")});
        const bool Fabrica=Frase({TEXT(" produc"),TEXT(" fabric"),TEXT(" gener"),TEXT(" sintetiz"),TEXT(" sintesis "),TEXT(" forma "),TEXT(" formacion ")});
        const bool Consume=Frase({TEXT(" consum"),TEXT(" gast"),TEXT(" usa "),TEXT(" hidrol"),TEXT(" actina "),TEXT(" miosina "),TEXT(" contraccion ")});
        if(Maquina && !Consume && Fabrica)
        {
            const auto* Termino=Base.Palabras.Find(TEXT("atpsintasa"));
            if(Termino && !Termino->Entradas.IsEmpty())Pal.Add(TEXT("atpsintasa"));
        }
    }
    if(Pal.IsEmpty())return Salida;
    TArray<FHuella> Rastros;
    Rastros.SetNum(Base.Documentos.Num());
    TArray<uint32> Temas;
    Temas.Init(0u,Base.Nodos.Num());
    TArray<double> Pesos;
    double Total=0.,MaxPeso=0.;
    uint32 Fuertes=0,Anclas=0,Entidades=0,Cifras=0,Distintivas=0;
    for(int32 N=0;N<Pal.Num();++N)
    {
        const uint32 Bit=1u<<N;
        const auto& T=Base.Palabras.FindChecked(Pal[N]);
        double W=FMath::Clamp(T.Idf/4.1,.48,1.65);
        if(Base.Genericas.Contains(Pal[N]))W*=.28;
        else if(Pal[N].IsNumeric()){W*=.57;Cifras|=Bit;}
        else
        {
            Fuertes|=Bit;
            if(Base.Entidades.Contains(Pal[N]))Entidades|=Bit;
            if((Entidades&Bit) || T.Idf>=5.7)Anclas|=Bit;
        }
        Total+=W;
        Pesos.Add(W);
        // Una palabra clave específica de una sola ficha discrimina mejor que
        // un término común repartido por muchas. Solo se usa para ordenar.
        if((Anclas&Bit) && T.Idf>=5.7 && !T.Entradas.IsEmpty())
        {
            const int32 Ficha=Base.Documentos[T.Entradas[0].Doc].Nodo;
            bool Unica=true,ClaveFicha=false;
            for(const auto& R:T.Entradas)
            {
                const auto& Doc=Base.Documentos[R.Doc];
                if(Doc.Nodo!=Ficha){Unica=false;break;}
                if(!Doc.N && (R.Campos&2u))ClaveFicha=true;
            }
            if(Unica && ClaveFicha)Distintivas|=Bit;
        }
        for(const auto& R:T.Entradas)
        {
            const auto& Doc=Base.Documentos[R.Doc];
            auto& H=Rastros[R.Doc];
            H.Visto|=Bit;
            if(R.Campos&1u)H.Encabezado|=Bit;
            Temas[Doc.Nodo]|=Bit;
            const double Mayor=(R.Campos&1u)?6.5:((R.Campos&2u)?2.1:1.3);
            const double Freq=Mayor+.6*double(R.Veces-1);
            H.Peso+=T.Idf*Freq/(Freq+1.2*(.38+.62*double(Doc.Longitud)/18.));
            MaxPeso=FMath::Max(MaxPeso,H.Peso);
        }
    }
    const int32 Especiales=Cuenta(Fuertes),Principales=Cuenta(Anclas);
    if((!Especiales && Desconocidas) || (Especiales<2 && Desconocidas>=2) ||
       Desconocidas>=Especiales+2 || MaxPeso<=0. || Total<=0.)return Salida;
    auto Cubrir=[&Pesos,Total](uint32 Mascara)
    {
        double X=0.;
        for(int32 I=0;I<Pesos.Num();++I)if(Mascara&(1u<<I))X+=Pesos[I];
        return X/Total;
    };
    TArray<FOrdenado> Posibles;
    Posibles.Reserve(256);
    for(int32 I=0;I<Base.Documentos.Num();++I)
    {
        const auto& P=Rastros[I];
        if(!P.Visto)continue;
        const auto& Doc=Base.Documentos[I];
        const auto& F=Base.Nodos[Doc.Nodo];
        if(!Admite(F.Tipo,Filtro))continue;
        const auto& H=Rastros[Base.Encabezados[Doc.Nodo]];
        uint32 Juntos=P.Visto|H.Visto;
        // Cuando se pide un ejercicio, dos coincidencias propias permiten usar
        // la guía vinculada como contexto. No se confunden sus fuentes.
        if(F.Tipo==TEXT("pregunta") && Filtro==TEXT("pregunta") && Cuenta(P.Visto&(Fuertes|Cifras))>=2)
        {
            if(const int32* Guia=Base.PorId.Find(F.Base.ToLower()))
            {
                Juntos|=Temas[*Guia];
                Temas[Doc.Nodo]|=Temas[*Guia];
            }
        }
        // Un término aislado como «fuerza» no identifica por sí solo un ejercicio del aula.
        if(Quiere.ConsignaFisica && F.Tipo==TEXT("pregunta") && Cuenta(P.Visto&Fuertes)<2)continue;
        const int32 Hits=Cuenta(Juntos&Fuertes);
        if((Anclas && !(Anclas&Juntos)) || (Fuertes && !Hits))continue;
        if(Especiales>=3 && Hits<2 && !(H.Encabezado&Anclas))continue;
        if(Especiales>=2 && !(Fuertes&P.Visto))continue;
        if(Desconocidas)
        {
            if(Hits<FMath::Min(2,Especiales) || Hits<Desconocidas)continue;
            if(Cuenta(Fuertes&(H.Encabezado|P.Encabezado))<2)
            {
                if(!(Anclas&Juntos))continue;
                if(Hits==Desconocidas && (Hits>=2 || !(Fuertes&Juntos&(H.Encabezado|P.Encabezado|Entidades))))continue;
            }
        }
        const double Local=Cubrir(P.Visto),Cobertura=Cubrir(Juntos),Grupo=Cubrir(Temas[Doc.Nodo]);
        if(Grupo<.44 || Cobertura<.33)continue;
        const uint32 Titulos=P.Encabezado|H.Encabezado;
        double Valor=.25*Local+.27*Cobertura+.12*Grupo+.075*Cubrir(Titulos)+.055*Cubrir(P.Encabezado)+.13*P.Peso/MaxPeso;
        if(Principales)
        {
            Valor+=.19*double(Cuenta(Anclas&Juntos))/double(Principales);
            Valor+=.10*double(Cuenta(Anclas&Titulos))/double(Principales);
        }
        if(F.Tipo==TEXT("molecula") && Especiales>=2 && (H.Visto&Distintivas))Valor+=.18;
        if(Doc.N && Local>.38)Valor+=.056;
        if(Doc.N && EsGuia(F.Tipo) && Local>.45)Valor+=.044;
        if(Filtro.IsEmpty())
        {
            Valor+=Quiere.Valor(F.Tipo);
            if((F.Tipo==TEXT("pieza") || F.Tipo==TEXT("tc")) && Especiales>1 && Cobertura<.9)Valor-=.12;
        }
        if(F.Tipo==TEXT("pieza") || F.Tipo==TEXT("tc") || F.Tipo==TEXT("corte"))
        {
            bool Contrario=false;
            const FString Nombre=TEXT(" ")+Plano(F.Titulo)+TEXT(" ");
            auto Lado=[&](const TCHAR* A,const TCHAR* B)
            {
                if(Pal.Contains(FString(A)) && Nombre.Contains(B) && !Nombre.Contains(A))Contrario=true;
            };
            Lado(TEXT("derecho"),TEXT("izquierd"));Lado(TEXT("izquierdo"),TEXT("derech"));
            Lado(TEXT("superior"),TEXT("inferior"));Lado(TEXT("inferior"),TEXT("superior"));
            Lado(TEXT("anterior"),TEXT("posterior"));Lado(TEXT("posterior"),TEXT("anterior"));
            if(Contrario)continue;
        }
        Posibles.Add(FOrdenado{I,Valor});
    }
    if(Posibles.IsEmpty())return Salida;
    Posibles.Sort([](const FOrdenado& A,const FOrdenado& B){return FOrdenado::Antes(A,B);});
    const int32 NumeroPosibles=FMath::Min(Posibles.Num(),FMath::Max(90,Maximo*2));
    if(Posibles.Num()>NumeroPosibles)Posibles.SetNum(NumeroPosibles,EAllowShrinking::No);
    TArray<double> Proyectada;
    if(Base.Proyeccion(Pal,Proyectada))
    {
        for(auto& P:Posibles)P.Puntos+=.215*Base.Similitud(P.Doc,Proyectada);
        Posibles.Sort([](const FOrdenado& A,const FOrdenado& B){return FOrdenado::Antes(A,B);});
    }
    TSet<int32> Presentados;
    const double Umbral=FMath::Max(.40,Posibles[0].Puntos-.39);
    for(const auto& P:Posibles)
    {
        if(P.Puntos<Umbral || Salida.Num()>=Maximo)break;
        const auto& Doc=Base.Documentos[P.Doc];
        if(Presentados.Contains(Doc.Nodo))continue;
        Presentados.Add(Doc.Nodo);
        int32 N=Doc.N;
        const auto& F=Base.Nodos[Doc.Nodo];
        if(!N && !F.Pasos.IsEmpty())
        {
            for(const auto& Otra:Posibles)
            {
                if(Otra.Puntos<P.Puntos-.225)break;
                const auto& PasoDoc=Base.Documentos[Otra.Doc];
                if(PasoDoc.Nodo==Doc.Nodo && PasoDoc.N && (Rastros[Otra.Doc].Visto&Fuertes))
                {
                    N=PasoDoc.N;
                    break;
                }
            }
        }
        Salida.Add(FResultado{F.Id,N,P.Puntos});
    }
    return Salida;
}

TArray<int32> FAstraRedLocal::Ruta(const FString& Inicio,const FString& Fin,int32 MaxEnlaces,bool SoloAnatomia,bool Dirigida)const
{
    TArray<int32> Camino;
    const auto* A=Nodo(Inicio);
    const auto* B=Nodo(Fin);
    if(!A || !B || A==B || MaxEnlaces<1)return Camino;
    if(SoloAnatomia && (A->Tipo!=TEXT("pieza") || B->Tipo!=TEXT("pieza")))return Camino;
    const auto& Base=*Datos;
    const int32 N=Base.Nodos.Num(),Origen=Base.Pos(A->Id),Destino=Base.Pos(B->Id);
    const int32 Max=FMath::Min(16,MaxEnlaces),Infinito=100000000;
    TArray<int32> Anterior,Siguiente,FuentesPrevias,Previas;
    Anterior.Init(Infinito,N);
    Anterior[Origen]=0;
    FuentesPrevias.Init(INDEX_NONE,(Max+1)*N);
    Previas.Init(INDEX_NONE,(Max+1)*N);
    int32 Mejor=Infinito,Etapa=0;
    for(int32 PasoN=1;PasoN<=Max;++PasoN)
    {
        Siguiente.Init(Infinito,N);
        bool Avance=false;
        for(int32 I=0;I<N;++I)
        {
            if(Anterior[I]>=Mejor || I==Destino)continue;
            for(int32 J:Base.Adyacentes[I])
            {
                const auto& R=Base.Relaciones[J];
                const bool Inversa=R.Hasta==Base.Nodos[I].Id;
                if(Dirigida && Inversa)continue;
                if(SoloAnatomia && R.Clase!=TEXT("anatomia"))continue;
                const int32 D=Base.Pos(Inversa?R.Desde:R.Hasta);
                if(D==Origen || D==INDEX_NONE)continue;
                if(!SoloAnatomia)
                {
                    const FString& Tipo=Base.Nodos[D].Tipo;
                    if(D!=Destino && (Tipo==TEXT("curso") || Tipo==TEXT("metodo") || Tipo==TEXT("pregunta") ||
                        Tipo==TEXT("zona") || Tipo==TEXT("sistema")))continue;
                    const FString& C=R.Clase;
                    if(I!=Origen && D!=Destino && (C==TEXT("secuencia") || C==TEXT("referencia") || C==TEXT("conjunto") ||
                        C==TEXT("contexto") || C==TEXT("opcion") || C==TEXT("entrada") || C==TEXT("mapa") ||
                        C==TEXT("metodo") || C==TEXT("zona")))continue;
                    if(C==TEXT("anatomia") && A->Tipo!=TEXT("pieza") && B->Tipo!=TEXT("pieza"))continue;
                }
                const int32 Costo=Anterior[I]+Base.Costes[J]+(Inversa?8:0);
                if(Costo>=Mejor || Costo>=Siguiente[D])continue;
                Siguiente[D]=Costo;
                FuentesPrevias[PasoN*N+D]=I;
                Previas[PasoN*N+D]=J;
                Avance=true;
                if(D==Destino){Mejor=Costo;Etapa=PasoN;}
            }
        }
        if(!Avance)break;
        Swap(Anterior,Siguiente);
    }
    if(Etapa>0)
    {
        Camino.SetNum(Etapa);
        int32 D=Destino;
        for(int32 PasoN=Etapa;PasoN>0;--PasoN)
        {
            Camino[PasoN-1]=Previas[PasoN*N+D];
            D=FuentesPrevias[PasoN*N+D];
        }
    }
    return Camino;
}

