#include "AstraRed.h"
#include "AstraProteinas.h"
#include "AstraTriplano.h"
// Recuperación local de Anatomy Astra. Las relaciones de estudio no sustituyen al
// grafo fisiológico de AstraModelo. Nunca se envían preguntas, señales o datos a la red.
#include "AstraAtlas.h"
#include "AstraPerspectiva.h"
#include "AstraFormas.h"
#include "Misc/Base64.h"

namespace AstraEvidencia
{
constexpr int32 Dim=384;
struct FTermino
{
    double Idf=0;
    int32 Vec=-1;
};
struct FReferencia
{
    FString Claves,Clase,Codigo;
    double Peso=0;
    int32 Fuente=-1,Vec=-1;
};
struct FSegmento
{
    FString Id;
    int32 Frase=-1;
};
struct FPasaje
{
    TArray<FString> Grupos;
    TArray<int32> Lineas;
    int32 Fuente=-1;
};
struct FDocumento
{
    int32 Cap=-1,Vec=-1;
    TArray<int32> VFrase;
    TArray<FString> Frase;
    TMap<FString,double> BM;
    TMap<int32,double> Nexo;
    FString Cabeza,Seccion,Entrada,Salida,Introduccion,Titulo,Literal;
    TArray<FReferencia> Referencias;
    TArray<FSegmento> Recorrido;
    TArray<FPasaje> Pasajes;
    TArray<int32> Etapas,RefFx,Estudios;
    FString Patologia,Intervencion;
    bool EsFicha()const{return Seccion==TEXT("farmacologia");}
};
struct FCoincidencia
{
    int32 Doc=-1,Frase=-1,Fuente=-1,Pasaje=-1;
    bool Enlace=false;
    double Base=0,Nota=0,Lectura=0,Tema=0;
};
struct FPregunta
{
    TArray<FString> Terminos;
    TArray<double> Pesos;
    TArray<double> Direccion;
    double Peso=0,Tema=0;
    bool Historia=false,Prueba=false,Clinica=false,Medicion=false,Fuentes=false,Relacion=false,Recibe=false,Via=false;
    bool Farmaco=false,Agente=false,Limite=false,Transformacion=false,Invencion=false,Causal=false;
    FString Fecha,Literal,Formato;
    int32 NombreFx=-1;
};
static FString Normal(const FString& S)
{
    FString X;
    for(TCHAR C:AstraNormaliza(S.Left(800)))
    {
        if(C==TEXT('β')||C==TEXT('Β')){X+=TEXT("beta");continue;}
        if(C==TEXT('α')||C==TEXT('Α')){X+=TEXT("alfa");continue;}
        if(C>=TEXT('₀')&&C<=TEXT('₉'))C=TCHAR(TEXT('0')+int32(C)-int32(TEXT('₀')));
        if(C==TEXT('¹'))C=TEXT('1');
        if(C==TEXT('²'))C=TEXT('2');
        if(!((C>=TEXT('a')&&C<=TEXT('z'))||(C>=TEXT('0')&&C<=TEXT('9'))))C=TEXT(' ');
        X.AppendChar(C);
    }
    return X;
}
static FString Comparable(const FString& S)
{
    TArray<FString> Partes;
    Normal(S).ParseIntoArrayWS(Partes);
    FString R;
    for(const auto& Parte:Partes){if(!R.IsEmpty())R+=TEXT(" ");R+=Parte;}
    return R;
}
static FString Acolchar(const FString& S){return FString(TEXT(" "))+S+TEXT(" ");}
static bool Contiene(const FString& S,const FString& W)
{
    return S.Contains(Acolchar(W),ESearchCase::CaseSensitive);
}
// Distancia <= 1, incluidas dos letras adyacentes intercambiadas. No se fuerza
// ninguna corrección cuando hay dos candidatos de la misma distancia.
static bool Vecino(const FString& A,const FString& B)
{
    if(FMath::Abs(A.Len()-B.Len())>1)return false;
    const FString& L=A.Len()>=B.Len()?A:B;
    const FString& C=A.Len()>=B.Len()?B:A;
    int32 i=0;
    while(i<C.Len()&&L[i]==C[i])++i;
    if(i>=C.Len())return true;
    if(L.Len()==C.Len())
    {
        if(i+1<C.Len()&&L[i]==C[i+1]&&L[i+1]==C[i])++i;
        for(++i;i<C.Len();++i)if(L[i]!=C[i])return false;
    }
    else for(;i<C.Len();++i)if(L[i+1]!=C[i])return false;
    return true;
}
static double Acotar(double X){return FMath::Clamp(X,0.,1.);}
}

struct FAstraConsulta
{
    using FTerm=AstraEvidencia::FTermino;
    using FDoc=AstraEvidencia::FDocumento;
    using FHit=AstraEvidencia::FCoincidencia;
    using FAsk=AstraEvidencia::FPregunta;
    static constexpr int32 N=AstraEvidencia::Dim;
    TMap<FString,FTerm> Vocab;
    TMap<FString,FString> Alias;
    TSet<FString> Parar,Generico,Temario,FueraDeAlcance,Entidades,Agentes,Indicadores;
    TMap<FString,int32> Combinaciones;
    TArray<float> Matriz;
    TArray<FDoc> Docs;
    TMap<FString,int32> PorId;
    bool Listo=false;
    explicit FAstraConsulta(const TArray<FAstraTexto>& Catalogo)
    {
        using namespace AstraEvidencia;
        auto J=AstraDatos::Leer(TEXT("indice.json"));
        if(!J||J->GetNumberField(TEXT("version"))!=1||J->GetNumberField(TEXT("dim"))!=N)return;
        const int32 Filas=int32(J->GetNumberField(TEXT("nvec")));
        TArray<uint8> Datos;
        if(Filas<=0||Filas>120000||!FBase64::Decode(J->GetStringField(TEXT("vectores")),Datos)||Datos.Num()!=Filas*N)return;
        // Descuantizar y normalizar una sola vez. El índice empaquetado contiene
        // vectores de texto, no el ejecutable ONNX ni los pesos de MiniLM.
        Matriz.SetNumUninitialized(Datos.Num());
        for(int32 j=0;j<Filas;++j)
        {
            double Norma=0;
            for(int32 d=0;d<N;++d)
            {
                const int32 k=j*N+d;
                const double val=double(int32(Datos[k])-(Datos[k]>=128?256:0));
                Norma+=val*val;
                Matriz[k]=float(val);
            }
            const float Inv=float(1./FMath::Sqrt(FMath::Max(Norma,1.e-8)));
            for(int32 d=0;d<N;++d)Matriz[j*N+d]*=Inv;
        }
        for(const auto& K:J->GetObjectField(TEXT("alias"))->Values)Alias.Add(FString(K.Key),K.Value->AsString());
        for(const auto& K:J->GetArrayField(TEXT("parar")))Parar.Add(K->AsString());
        for(const auto& K:J->GetArrayField(TEXT("genericos")))Generico.Add(K->AsString());
        if(J->HasField(TEXT("indicadores")))for(const auto& K:J->GetArrayField(TEXT("indicadores")))Indicadores.Add(K->AsString());
        if(J->HasField(TEXT("agentes")))for(const auto& K:J->GetArrayField(TEXT("agentes")))Agentes.Add(K->AsString());
        if(J->HasField(TEXT("entidades")))for(const auto& K:J->GetArrayField(TEXT("entidades")))Entidades.Add(K->AsString());
        if(J->HasField(TEXT("fuera")))for(const auto& K:J->GetArrayField(TEXT("fuera")))FueraDeAlcance.Add(K->AsString());
        if(J->HasField(TEXT("temas")))for(const auto& K:J->GetArrayField(TEXT("temas")))Temario.Add(K->AsString());
        for(const auto& K:J->GetObjectField(TEXT("vocab"))->Values)
        {
            const auto& Valor=K.Value->AsArray();
            if(Valor.Num()==2)Vocab.Add(FString(K.Key),FTerm{Valor[0]->AsNumber(),int32(Valor[1]->AsNumber())});
        }
        for(const auto& K:J->GetObjectField(TEXT("combos"))->Values)Combinaciones.Add(FString(K.Key),int32(K.Value->AsNumber()));
        TMap<FString,int32> Capitulos;
        for(int32 i=0;i<Catalogo.Num();++i)Capitulos.Add(Catalogo[i].Id,i);
        for(const auto& Item:J->GetArrayField(TEXT("capitulos")))
        {
            const auto& A=Item->AsObject();
            const FString Id=A->GetStringField(TEXT("id"));
            const int32* P=Capitulos.Find(Id);
            if(!P||Catalogo[*P].Fuentes.IsEmpty())continue;
            FDoc D;
            D.Cap=*P;D.Vec=int32(A->GetNumberField(TEXT("v")));
            D.Seccion=A->GetStringField(TEXT("sec"));
            D.Literal=Comparable(Catalogo[*P].Titulo);
            if(A->HasField(TEXT("entrada")))D.Introduccion=Acolchar(A->GetStringField(TEXT("entrada")));
            if(A->HasField(TEXT("titulo")))D.Titulo=Acolchar(A->GetStringField(TEXT("titulo")));
            D.Cabeza=Acolchar(A->GetStringField(TEXT("head")));
            for(const auto& K:A->GetObjectField(TEXT("tf"))->Values)D.BM.Add(FString(K.Key),K.Value->AsNumber());
            for(const auto& K:A->GetArrayField(TEXT("x")))D.Frase.Add(Acolchar(K->AsString()));
            for(const auto& K:A->GetArrayField(TEXT("f")))D.VFrase.Add(int32(K->AsNumber()));
            if(D.Frase.Num()!=Catalogo[D.Cap].Frases.Num()||D.VFrase.Num()!=D.Frase.Num()||D.Frase.IsEmpty())continue;
            // Los títulos se contrastan con el catálogo instalado. Un índice
            // anterior sin estos campos sigue permitiendo consultar capítulos.
            if(A->HasField(TEXT("citas")))
            {
                int32 IndRef=0;
                for(const auto& F:A->GetArrayField(TEXT("citas")))
                {
                    const auto& V=F->AsArray();
                    if(V.Num()==6&&Catalogo[*P].Fuentes.IsValidIndex(IndRef)&&
                       Catalogo[*P].Urls.IsValidIndex(IndRef)&&V[4]->AsString()==Catalogo[*P].Fuentes[IndRef])
                    {
                        if(A->HasField(TEXT("refs")))
                        {
                            const auto& Refs=A->GetArrayField(TEXT("refs"));
                            if(Refs.IsValidIndex(IndRef))D.Estudios.Add(int32(Refs[IndRef]->AsNumber()));
                        }
                        D.Referencias.Add(FReferencia{Acolchar(V[0]->AsString()),V[1]->AsString(),V[2]->AsString(),
                            V[3]->AsNumber(),IndRef,int32(V[5]->AsNumber())});
                    }
                    ++IndRef;
                }
            }
            if(A->HasField(TEXT("ruta")))
            {
                const auto& Ruta=A->GetArrayField(TEXT("ruta"));
                if(Ruta.Num()==3)
                {
                    D.Entrada=Acolchar(Ruta[0]->AsString());
                    D.Salida=Acolchar(Ruta[1]->AsString());
                    for(const auto& C:Ruta[2]->AsArray())
                    {
                        const auto& F=C->AsArray();
                        if(F.Num()==2)D.Recorrido.Add(FSegmento{F[0]->AsString(),int32(F[1]->AsNumber())});
                    }
                }
            }

            if(A->HasField(TEXT("patologia"))&&A->HasField(TEXT("etapas"))&&A->HasField(TEXT("ref_fx")))
            {
                D.Patologia=A->GetStringField(TEXT("patologia"));
                D.Intervencion=Comparable(Catalogo[D.Cap].Bajada);
                for(const auto& JEtapa:A->GetArrayField(TEXT("etapas")))D.Etapas.Add(int32(JEtapa->AsNumber()));
                for(const auto& JRef:A->GetArrayField(TEXT("ref_fx")))D.RefFx.Add(int32(JRef->AsNumber()));
                if(D.Etapas.Num()!=D.Frase.Num()){D.Etapas.Reset();D.RefFx.Reset();}
            }
            if(A->HasField(TEXT("pasajes")))for(const auto& Parte:A->GetArrayField(TEXT("pasajes")))
            {
                const auto& V=Parte->AsArray();
                if(V.Num()!=3||V[0]->AsArray().IsEmpty())continue;
                FPasaje Pas;
                for(const auto& U:V[0]->AsArray())Pas.Grupos.Add(Acolchar(U->AsString()));
                Pas.Fuente=int32(V[1]->AsNumber());
                for(const auto& U:V[2]->AsArray())Pas.Lineas.Add(int32(U->AsNumber()));
                if(Pas.Lineas.IsEmpty()||Pas.Lineas.Num()>3)continue;
                bool Valido=false;
                for(const auto& Ref:D.Referencias)if(Ref.Fuente==Pas.Fuente){Valido=true;break;}
                for(int32 Linea:Pas.Lineas)if(!D.Frase.IsValidIndex(Linea))Valido=false;
                if(Valido)D.Pasajes.Add(MoveTemp(Pas));
            }
            PorId.Add(Id,Docs.Num());Docs.Add(MoveTemp(D));
        }
        // Tanto los enlaces temáticos como las citas comunes tienen evidencia
        // comprobable. Descartar toda arista sin referencias o con destino ausente.
        const int32 Estudios=J->GetArrayField(TEXT("estudios")).Num();
        for(const auto& Item:J->GetArrayField(TEXT("aristas")))
        {
            const auto& Enlace=Item->AsArray();
            if(Enlace.Num()<5||Enlace[4]->AsArray().IsEmpty())continue;
            const int32* A=PorId.Find(Enlace[0]->AsString());
            const int32* B=PorId.Find(Enlace[1]->AsString());
            if(!A||!B||*A==*B)continue;
            bool Valido=true,CubreA=false,CubreB=false;
            for(const auto& Fuente:Enlace[4]->AsArray())
            {
                const int32 Ref=int32(Fuente->AsNumber());
                const bool EnA=Docs[*A].Estudios.Contains(Ref),EnB=Docs[*B].Estudios.Contains(Ref);
                if(Ref<0||Ref>=Estudios||(!EnA&&!EnB)){Valido=false;break;}
                CubreA|=EnA;CubreB|=EnB;
            }
            if(!Valido||!CubreA||!CubreB)continue;
            const double Peso=Acotar(Enlace[3]->AsNumber());
            Docs[*A].Nexo.Add(*B,Peso);Docs[*B].Nexo.Add(*A,Peso);
        }
        Listo=!Docs.IsEmpty()&&!Matriz.IsEmpty()&&!Vocab.IsEmpty();
    }
    void Agregar(FAsk& Q,int32 Fila,double Peso)const
    {
        if(Fila<0||Fila>=Matriz.Num()/N)return;
        const float* F=Matriz.GetData()+Fila*N;
        for(int32 j=0;j<N;j++)Q.Direccion[j]+=Peso*double(F[j]);
    }
    double Afinidad(const FAsk& Q,int32 Fila)const
    {
        if(Fila<0||Fila>=Matriz.Num()/N)return 0.;
        const float* F=Matriz.GetData()+Fila*N;
        double C=0.;
        for(int32 j=0;j<N;j++)C+=Q.Direccion[j]*double(F[j]);
        return C;
    }
    FString Corregir(const FString& T)const
    {
        if(T.Len()<6||T.IsNumeric()||Vocab.Contains(T))return T;
        FString Unico;
        for(const auto& K:Vocab)if(AstraEvidencia::Vecino(T,K.Key))
        {
            if(!Unico.IsEmpty()&&Unico!=K.Key)return T;
            Unico=K.Key;
        }
        for(const auto& K:Alias)if(!K.Key.Contains(TEXT(" "))&&Vocab.Contains(K.Value)&&AstraEvidencia::Vecino(T,K.Key))
        {
            if(!Unico.IsEmpty()&&Unico!=K.Value)return T;
            Unico=K.Value;
        }
        return Unico.IsEmpty()||Agentes.Contains(Unico)||(!Temario.IsEmpty()&&!Temario.Contains(Unico))?T:Unico;
    }
    bool Pregunta(const FString& Texto,FAsk& Q)const
    {
        using namespace AstraEvidencia;
        TArray<FString> Palabras;
        Normal(Texto).ParseIntoArrayWS(Palabras);
        bool Movimiento=false,PasoPor=false;
        // Separar el mecanismo de una solicitud personal de tratamiento.
        // Una intervención descrita en un estudio no prescribe qué tomar.
        bool Personal=false,Eleccion=false,Finalidad=false,Explicacion=false;
        bool Instrumento=false,Control=false,Estructura=false;

        for(int32 j=0;j<Palabras.Num();++j)
        {
            const auto& W=Palabras[j];
            Personal|=W==TEXT("mi")||W==TEXT("mis")||W==TEXT("yo")||W==TEXT("tengo")||
                W==TEXT("tomo")||W==TEXT("toma")||W==TEXT("toman")||W==TEXT("tomar")||W==TEXT("tome")||W==TEXT("tomarme")||
                W==TEXT("debo")||W==TEXT("deberia")||W==TEXT("necesito")||W==TEXT("puedo")||
                W==TEXT("recomiendas")||W==TEXT("recomendas")||W==TEXT("recomendame");
            Eleccion|=W==TEXT("sirven")||W==TEXT("recetan")||W==TEXT("conviene")||
                W==TEXT("elijo")||W==TEXT("mejor")||W==TEXT("dame")||W==TEXT("recomiendan");
            Finalidad|=W==TEXT("para")&&(j+1==Palabras.Num()||Palabras[j+1]!=TEXT("que"));
            Control|=W==TEXT("control");
            Q.Causal|=W==TEXT("porque")||W==TEXT("funciona")||W==TEXT("mecanismo")||
                W==TEXT("actua")||W==TEXT("actuan")||W==TEXT("bloquea")||W==TEXT("diana")||
                (W==TEXT("por")&&j+1<Palabras.Num()&&Palabras[j+1]==TEXT("que"));
            Explicacion|=W==TEXT("mecanismo")||W==TEXT("diana")||W==TEXT("mide")||
                W==TEXT("inhibe")||W==TEXT("bloquea")||W==TEXT("efecto")||W==TEXT("actua")||
                W==TEXT("estudio")||W==TEXT("evidencia")||W==TEXT("limites");
            Instrumento|=W==TEXT("aparato")||W==TEXT("instrumento")||W==TEXT("equipo");
            Q.Transformacion|=W==TEXT("transforma")||W==TEXT("transforman")||
                W==TEXT("convierte")||W==TEXT("convierten");

            if(j>0&&Palabras[j-1]==TEXT("cuanto")&&(W==TEXT("cuesta")||W==TEXT("cuestan")))return false;
            Movimiento|=W==TEXT("entra")||W==TEXT("entran")||W==TEXT("entrar")||
                W==TEXT("cruza")||W==TEXT("atraviesa")||W==TEXT("fluye");
            PasoPor|=W==TEXT("por")&&j+1<Palabras.Num()&&Palabras[j+1]!=TEXT("que");
            if(W==TEXT("recibe")||W==TEXT("reciben"))Q.Recibe=true;
            if(W.Len()==4&&W.IsNumeric()&&(W[0]==TEXT('1')||W[0]==TEXT('2')))Q.Fecha=W;
            if(FueraDeAlcance.Contains(W))return false;
            Q.Relacion|=W==TEXT("como")||W==TEXT("que")||W==TEXT("entre")||W==TEXT("cuando")||
                W==TEXT("si")||W==TEXT("relacion")||W==TEXT("conexion")||W==TEXT("vinculo")||
                W==TEXT("conexiones")||W==TEXT("desde");
        }
        Q.Via=Movimiento&&PasoPor;
        Q.Direccion.SetNumZeroed(N);
        int32 Fuera=0,Temas=0;bool Ancla=false;
        for(int32 i=0;i<Palabras.Num()&&Q.Terminos.Num()<40;)
        {
            FString Raiz=Palabras[i],Cadena,Mejor;
            int32 Paso=1;
            for(int32 j=i;j<FMath::Min(i+5,Palabras.Num());++j)
            {
                if(j>i)Cadena+=TEXT(" ");
                Cadena+=Palabras[j];
                if(const auto* X=Alias.Find(Cadena)){Mejor=*X;Paso=j-i+1;}
            }
            i+=Paso;
            if(!Mejor.IsEmpty())Raiz=Mejor;
            if(Raiz.Len()<2||Parar.Contains(Raiz))continue;
            const bool Literal=Vocab.Contains(Raiz);
            Raiz=Corregir(Raiz);

            if(Raiz==TEXT("pdb")||Raiz==TEXT("rcsb")||Raiz==TEXT("emdb")||Raiz==TEXT("ligando"))
            {
                Q.Formato=Raiz==TEXT("rcsb")?TEXT("pdb"):Raiz;
                Q.Fuentes=true;continue;
            }
            Estructura|=Raiz==TEXT("estructura")||Raiz==TEXT("criomicroscopia")||
                Raiz==TEXT("cristalografia")||Raiz==TEXT("rx");
            if(Agentes.Contains(Raiz)){Q.Agente=true;Q.Farmaco=true;}
            Q.Farmaco|=Raiz==TEXT("farmacologia")||Raiz==TEXT("diana")||Raiz==TEXT("reposicion")||
                Raiz==TEXT("rehabilitacion")||Raiz==TEXT("descongestiva")||Raiz==TEXT("reparacion");
            Q.Limite|=Raiz==TEXT("riesgo")||Raiz==TEXT("persistencia");
            if(Raiz==TEXT("efectofx")){Explicacion=true;continue;}
            Q.Historia|=Raiz==TEXT("historia");
            Q.Prueba|=Raiz==TEXT("experimento");
            Q.Fuentes|=Raiz==TEXT("evidencia");
            Q.Clinica|=Raiz==TEXT("patologia");
            Q.Medicion|=Raiz==TEXT("medicion");
            if(Raiz==TEXT("evidencia"))continue;
            const auto* F=Vocab.Find(Raiz);
            if(!F)
            {
                // No responder a una petición de tratamiento con una frase sobre
                // anatomía solo porque también contiene el nombre de la enfermedad.
                if(Raiz==TEXT("tratamiento")||Raiz==TEXT("medicamento")||Raiz==TEXT("dosis")||
                   Raiz==TEXT("receta")||Raiz==TEXT("cura")||Raiz==TEXT("farmaco"))return false;
                ++Fuera;continue;
            }
            if(Q.Terminos.Contains(Raiz))continue;
            const bool Esp=!Generico.Contains(Raiz);
            const double W=FMath::Clamp(F->Idf,.73,4.22)*(Esp?1.:.52);
            Q.Terminos.Add(Raiz);Q.Pesos.Add(W);Q.Peso+=W;
            if(Esp){++Temas;Q.Tema+=W;Ancla=Ancla||(Literal&&Temario.Contains(Raiz))||Raiz.IsNumeric();}
            Agregar(Q,F->Vec,W);
        }
        // Una palabra no explicada puede cambiar por completo el referente
        // ("corazón" y "corazón de un coche"). Las variantes y erratas
        // inequívocas se han resuelto antes de llegar a este punto.

        Q.Farmaco|=(Q.Terminos.Contains(TEXT("marcapasos"))&&Q.Terminos.Contains(TEXT("bloqueo")))||
            (Q.Terminos.Contains(TEXT("compresion"))&&Q.Terminos.Contains(TEXT("linfedema")))||
            (Q.Terminos.Contains(TEXT("calor"))&&Q.Terminos.Contains(TEXT("activo")));
        if(Q.Farmaco&&(Personal||Eleccion||(Finalidad&&!Explicacion&&!Q.Agente&&!Q.Causal&&Q.NombreFx<0)))return false;
        Q.Invencion=Q.Historia&&Instrumento;
        Q.Medicion|=Q.Farmaco&&Control;
        if(Q.Agente&&Estructura&&Q.Formato.IsEmpty()){Q.Formato=TEXT("pdb");Q.Fuentes=true;}
        if(Q.Terminos.IsEmpty()||Temas==0||Fuera>0)return false;
        if(!Ancla&&!Temario.IsEmpty()&&Q.Terminos.Num()==1&&Q.Terminos[0].Len()<4)return false;
        for(int32 i=0;i+1<Q.Terminos.Num();i++)
        {
            FString Cadena=Q.Terminos[i];double S=Q.Pesos[i];
            for(int32 j=i+1;j<FMath::Min(i+3,Q.Terminos.Num());j++)
            {
                Cadena+=TEXT(" ");Cadena+=Q.Terminos[j];S+=Q.Pesos[j];
                if(const int32* V=Combinaciones.Find(Cadena))Agregar(Q,*V,.81*S);
            }
        }
        double Magnitud=0;
        for(double F:Q.Direccion)Magnitud+=F*F;
        if(Magnitud>1.e-12)
        {
            const double Inv=1./FMath::Sqrt(Magnitud);
            for(double& F:Q.Direccion)F*=Inv;
        }
        return true;
    }

    // Un identificador apunta a una publicación concreta. Si falta en la
    // colección, no reemplazarlo por otra con palabras o números parecidos.
    bool Identificador(const TArray<FAstraTexto>& Catalogo,const FString& Texto,
                       TArray<int32>& Resultado,TArray<FString>& Extractos)const
    {
        using namespace AstraEvidencia;
        TArray<FString> W;
        Normal(Texto).ParseIntoArrayWS(W);
        FString Clase,Clave;
        for(int32 j=0;j<W.Num();++j)
        {
            if(FueraDeAlcance.Contains(W[j]))return true;
            if(W[j]==TEXT("pmid")||W[j]==TEXT("pubmed"))Clase=TEXT("pmid");
            if(W[j]==TEXT("doi"))Clase=TEXT("doi");
            if(W[j]==TEXT("pdb")||W[j]==TEXT("rcsb"))Clase=TEXT("pdb");
            if((Clase==TEXT("pdb")||W[j]==TEXT("ligando"))&&j+1<W.Num()&&
                (W[j]==TEXT("pdb")||W[j]==TEXT("ligando"))&&W[j+1].Len()==3&&j+2==W.Num())
            {
                Clase=TEXT("ligando");Clave=W[j+1];break;
            }
            if(W[j]==TEXT("emdb")||W[j]==TEXT("emd"))Clase=TEXT("emdb");
            if((Clase==TEXT("pdb")||W.Num()==1)&&W[j].Len()==4&&
               W[j][0]>=TEXT('0')&&W[j][0]<=TEXT('9')&&!W[j].IsNumeric())
            {
                Clase=TEXT("pdb");Clave=W[j];break;
            }
            if(Clase==TEXT("emdb")&&W[j].IsNumeric()){Clave=W[j];break;}
            if(W[j]==TEXT("10")&&j+2<W.Num()&&W[j+1].Len()>=4&&W[j+1].IsNumeric())
            {
                Clase=TEXT("doi");
                Clave=TEXT("10");
                for(int32 k=j+1;k<W.Num();++k)Clave+=FString(TEXT(" "))+W[k];
                break;
            }
            if(W[j].Len()>4&&(W[j].StartsWith(TEXT("pmc"))||W[j].StartsWith(TEXT("nbk")))&&W[j].Mid(3).IsNumeric())
            {
                Clase=W[j].StartsWith(TEXT("pmc"))?TEXT("pmc"):TEXT("libro");
                Clave=W[j];break;
            }
            if(Clase==TEXT("pmid")&&W[j].IsNumeric()){Clave=W[j];break;}
        }
        if(Clase.IsEmpty()||(Clave.IsEmpty()&&(Clase==TEXT("pdb")||Clase==TEXT("emdb"))))return false;
        if(Clave.IsEmpty())return true;
        for(const auto& D:Docs)
        {
            for(const auto& F:D.Referencias)
            {
                if(F.Clase!=Clase||F.Codigo!=Clave)continue;
                const int32 K=Resultado.Add(D.Cap);
                if(K==0)
                {
                    Extractos.Add(FString::Printf(TEXT("[1] Fuente · %s"),*Catalogo[D.Cap].Fuentes[F.Fuente]));
                    const bool Modelo=Clase==TEXT("pdb")||Clase==TEXT("ligando")||Clase==TEXT("emdb");
                    if(!Modelo&&Catalogo[D.Cap].Frases.IsValidIndex(0))
                    {
                        double Mejor=-1.;
                        int32 Cual=0;
                        // Seleccionar una explicación relacionada con el título de la fuente.
                        // La referencia es de capítulo, no una atribución de autoría de la frase.
                        TArray<FString> Tokens;
                        F.Claves.ParseIntoArrayWS(Tokens);
                        for(int32 j=0;j<D.Frase.Num();++j)
                        {
                            double Valor=.1/(1.+j);
                            for(const auto& T:Tokens)
                                if(!Generico.Contains(T)&&Contiene(D.Frase[j],T))Valor+=1.;
                            if(Catalogo[D.Cap].Frases[j].Contains(TEXT("¿")))Valor-=.22;
                            if(Valor>Mejor){Mejor=Valor;Cual=j;}
                        }
                        if(Mejor>=1.)Extractos.Add(FString::Printf(TEXT("[1] %s"),*Catalogo[D.Cap].Frases[Cual]));
                    }
                }
                break;
            }
            if(Resultado.Num()==6)break;
        }
        return true;
    }

    // Las dos entradas temáticas deben estar presentes en la consulta. Si
    // se cruza de capítulo se exige además una arista con evidencia válida.
    bool Recorrer(const TArray<FAstraTexto>& Catalogo,const FDoc& D,
                  TArray<int32>& Resultado,TArray<FString>& Extractos)const
    {
        if(D.Recorrido.IsEmpty()||D.Recorrido.Num()>3)return false;
        TArray<int32> Orden;
        Orden.Add(D.Cap);
        TArray<FString> Citas;
        for(const auto& Seg:D.Recorrido)
        {
            const int32* I=PorId.Find(Seg.Id);
            if(!I||!Docs.IsValidIndex(*I)||(Docs[*I].Cap!=D.Cap&&!D.Nexo.Contains(*I)))return false;
            const auto& Otro=Docs[*I];
            if(!Catalogo[Otro.Cap].Frases.IsValidIndex(Seg.Frase))return false;
            const int32 K=Orden.AddUnique(Otro.Cap);
            Citas.Add(FString::Printf(TEXT("[%d] %s"),K+1,*Catalogo[Otro.Cap].Frases[Seg.Frase]));
        }
        Resultado=MoveTemp(Orden);
        Extractos=MoveTemp(Citas);
        return true;
    }

    // Los pasos de una ficha y los pasajes de una lección larga conservan su
    // orden local. Los intervalos no mezclan hallazgos de capítulos distintos.
    static bool Citar(const FDoc& D,const FAstraTexto& T,int32 Fuente,TArray<FString>& Extractos)
    {
        if(!T.Fuentes.IsValidIndex(Fuente)||Extractos.Num()>=3)return false;
        for(const auto& Ref:D.Referencias)if(Ref.Fuente==Fuente)
        {
            Extractos.Add(FString::Printf(TEXT("[1] Fuente · %s"),*T.Fuentes[Fuente]));
            return true;
        }
        return false;
    }
    static bool LeerPasaje(const FDoc& D,const FAstraTexto& T,const FHit& H,
                          const FAsk& Q,TArray<int32>& Resultado,TArray<FString>& Extractos)
    {
        if(!D.Pasajes.IsValidIndex(H.Pasaje))return false;
        const auto& P=D.Pasajes[H.Pasaje];
        if(P.Lineas.IsEmpty())return false;
        Resultado.AddUnique(D.Cap);
        const bool VerFuente=Q.Fuentes||Q.Prueba||Q.Medicion;
        for(int32 K:P.Lineas)
        {
            if(VerFuente&&Extractos.Num()==2)break;
            Extractos.Add(FString::Printf(TEXT("[1] %s"),*T.Frases[K]));
        }
        if(VerFuente)Citar(D,T,P.Fuente,Extractos);
        return true;
    }
    bool LeerFicha(const FDoc& D,const FAstraTexto& T,const FAsk& Q,
                   TArray<int32>& Resultado,TArray<FString>& Extractos)const
    {
        using namespace AstraEvidencia;
        if(!D.EsFicha()||D.Etapas.Num()!=D.Frase.Num())return false;
        // 0 introduce la pregunta, 1 es la alteración, 2 la intervención,
        // 3 el modo de evaluar el efecto y 4 las limitaciones.
        int32 Seccion=Q.Limite?4:(Q.Medicion?3:2);
        if(Seccion==2&&!Q.Causal)
        {
            // Una medida o un riesgo pueden ser el asunto de la pregunta sin
            // un verbo explícito. El nombre del fármaco por sí solo no alcanza.
            double PesoPorEtapa[5]={};
            for(int32 i=0;i<Q.Terminos.Num();++i)
            {
                const FString& Pal=Q.Terminos[i];
                if(!Indicadores.Contains(Pal))continue;
                for(int32 j=0;j<D.Frase.Num();++j)if(Contiene(D.Frase[j],Pal))
                {
                    const int32 Et=D.Etapas[j];
                    if(Et>=2&&Et<=4)PesoPorEtapa[Et]+=Q.Pesos[i];
                }
            }
            for(int32 Et=3;Et<=4;++Et)
                if(PesoPorEtapa[Et]>PesoPorEtapa[Seccion]+1.6)Seccion=Et;
        }
        TArray<int32> Lineas;
        for(int32 j=0;j<D.Frase.Num();++j)if(D.Etapas[j]==Seccion)
        {
            // La primera frase de la intervención vuelve a enunciar el subtítulo.
            if(Seccion==2&&Lineas.IsEmpty()&&Comparable(T.Frases[j])==D.Intervencion)continue;
            Lineas.Add(j);
        }
        if(Lineas.IsEmpty())return false;
        double Mejor=-1.;
        int32 Inicio=0;
        for(int32 j=0;j<FMath::Max(1,Lineas.Num()-1);++j)
        {
            double Valor=.04/(1.+j);
            for(int32 i=0;i<Q.Terminos.Num();++i)
            {
                const FString& W=Q.Terminos[i];
                for(int32 k=j;k<FMath::Min(Lineas.Num(),j+2);++k)
                    if(Contiene(D.Frase[Lineas[k]],W)){Valor+=Q.Pesos[i]*(k==j?1.05:1.);break;}
            }
            if(Valor>Mejor){Mejor=Valor;Inicio=j;}
        }
        Resultado.AddUnique(D.Cap);
        for(int32 j=Inicio;j<FMath::Min(Lineas.Num(),Inicio+2);++j)
            Extractos.Add(FString::Printf(TEXT("[1] %s"),*T.Frases[Lineas[j]]));
        if(D.RefFx.IsValidIndex(Seccion-2))Citar(D,T,D.RefFx[Seccion-2],Extractos);
        return true;
    }
    FHit Puntuar(const TArray<FAstraTexto>& Catalogo,int32 Indice,const FAsk& Q)const
    {
        using namespace AstraEvidencia;
        const FDoc& D=Docs[Indice];
        const FAstraTexto& T=Catalogo[D.Cap];
        FHit Hit;Hit.Doc=Indice;
        if(D.EsFicha()&&!Q.Farmaco)return Hit;
        if(!D.EsFicha()&&Q.Farmaco&&(!Q.Agente||Q.NombreFx>=0))return Hit;
        double BM=0,Encabezado=0,Tema=0;
        for(int32 i=0;i<Q.Terminos.Num();i++)
        {
            const FString& W=Q.Terminos[i];
            if(const double* P=D.BM.Find(W))
            {
                BM+=*P*Q.Pesos[i];
                if(Contiene(D.Cabeza,W))Encabezado+=Q.Pesos[i];
                if(!Generico.Contains(W))Tema+=Q.Pesos[i];
            }
        }
        const double Lex=(.76*BM+.24*Encabezado)/Q.Peso;
        Hit.Tema=Q.Tema>0?Tema/Q.Tema:BM/Q.Peso;
        const double DocSim=Afinidad(Q,D.Vec);
        double MaxSim=0;
        Hit.Lectura=-1.;
        const FReferencia* Referencia=nullptr;
        if(Q.Fuentes||Q.Prueba)
        {
            double Mejor=-2.;
            for(const auto& Ref:D.Referencias)
            {
                double Menciones=0.;
                bool Acceso=false;
                for(int32 j=0;j<Q.Terminos.Num();++j)
                {
                    const FString& Clave=Q.Terminos[j];
                    if(!Contiene(Ref.Claves,Clave))continue;
                    Menciones+=Q.Pesos[j];
                    if(Clave.Len()>=4&&Ref.Claves.StartsWith(Acolchar(Clave))&&
                       (Contiene(Ref.Claves,TEXT("col"))||Contiene(Ref.Claves,TEXT("cols"))||
                        Contiene(Ref.Claves,TEXT("et"))))Acceso=true;
                    if(Clave.Len()>=4&&!Clave.IsNumeric())
                        for(TCHAR C:Clave)if(C>=TEXT('0')&&C<=TEXT('9'))Acceso=true;
                }
                const double Valor=.55*Menciones/Q.Peso+.16*Afinidad(Q,Ref.Vec)+
                    .28/(1.+Ref.Fuente)+Ref.Peso+(Acceso?.52:0.)+
                    (!Q.Fecha.IsEmpty()&&Contiene(Ref.Claves,Q.Fecha)?.55:0.);
                if(Valor>Mejor){Mejor=Valor;Hit.Fuente=Ref.Fuente;Referencia=&Ref;}
            }
        }
        if(!Q.Formato.IsEmpty())
        {
            // Una coordenada depositada y una medición de efecto son objetos
            // distintos. Exigir que exista el tipo de registro solicitado.
            Hit.Fuente=-1;
            for(const auto& Ref:D.Referencias)if(Ref.Clase==Q.Formato)
            {
                // Un capítulo sobre una diana puede citar una estructura de
                // referencia sin el fármaco. Para atribuir un ligando exigir su
                // nombre en la ficha estructural y descartar ausencias explícitas.
                bool Vinculo=true;
                for(const auto& W:Q.Terminos)if(Agentes.Contains(W))
                {
                    bool Incluido=false;
                    for(const auto& Ident:D.Referencias)
                    {
                        if(Ident.Fuente!=Ref.Fuente&&!(Q.Formato==TEXT("emdb")&&Ident.Clase==TEXT("pdb")))continue;
                        if(!Contiene(Ident.Claves,W))continue;
                        const FString Nom=Acolchar(Comparable(T.Fuentes[Ident.Fuente]));
                        if(!Contiene(Nom,FString(TEXT("sin "))+W)){Incluido=true;break;}
                    }
                    if(!Incluido){Vinculo=false;break;}
                }
                if(Vinculo){Hit.Fuente=Ref.Fuente;break;}
            }
            if(Hit.Fuente<0){Hit.Tema=0.;return Hit;}
        }
        for(int32 j=0;j<D.Frase.Num();++j)
        {
            const double Sim=Afinidad(Q,D.VFrase[j]);
            MaxSim=FMath::Max(Sim,MaxSim);
            double Directo=0;
            for(int32 i=0;i<Q.Terminos.Num();i++)
            {
                if(Contiene(D.Frase[j],Q.Terminos[i]))Directo+=Q.Pesos[i];
            }
            const FString& Fragmento=T.Frases[j];
            double S=.48*Directo/Q.Peso+.47*Sim+.044/(1.+j);
            if(Fragmento.Contains(TEXT("¿"))||Fragmento.EndsWith(TEXT("?")))S-=.18;
            if(Fragmento.Len()<39)S-=.12;
            if(Fragmento.StartsWith(TEXT("Observá"))||Fragmento.StartsWith(TEXT("Empezá"))||Fragmento.StartsWith(TEXT("Recordá"))||
                Fragmento.StartsWith(TEXT("Sigamos"))||Fragmento.StartsWith(TEXT("Fijate"))||Fragmento.StartsWith(TEXT("Vamos a"))||
                Fragmento.StartsWith(TEXT("Seguí"))||Fragmento.StartsWith(TEXT("Ahora "))||Fragmento.StartsWith(TEXT("Tomá ")))S-=.15;
            if(Fragmento.StartsWith(TEXT("Esto "))||Fragmento.StartsWith(TEXT("Aquí "))||Fragmento.StartsWith(TEXT("Acá ")))S-=.05;
            if(Referencia)
            {
                if(Contiene(D.Frase[j],TEXT("evidencia")))S+=.24;
                if(!Q.Fecha.IsEmpty()&&Contiene(D.Frase[j],Q.Fecha))S+=.53;
                if(Fragmento.StartsWith(TEXT("Este es otro"))||Fragmento.StartsWith(TEXT("En el segundo caso")))S-=.18;
                for(int32 k=0;k<Q.Terminos.Num();++k)
                {
                    const auto& Palabra=Q.Terminos[k];
                    if(Contiene(Referencia->Claves,Palabra)&&Contiene(D.Frase[j],Palabra))S+=.12*Q.Pesos[k]/Q.Peso;
                }
            }
            if(S>Hit.Lectura){Hit.Lectura=S;Hit.Frase=j;}
        }
        const double Cercania=Acotar((.43*DocSim+.57*MaxSim-.10)/.61);
        Hit.Base=.57*Lex+.32*Cercania+.11*Hit.Tema;
        if(Q.Historia||Q.Prueba)
        {
            if(D.Seccion==TEXT("historia"))Hit.Base+=.155;
            else if(Q.Prueba&&AstraNormaliza(T.Tipo)==TEXT("experimento"))Hit.Base+=.108;
            else Hit.Base-=.039;
        }
        if(Q.Medicion&&(D.Seccion==TEXT("analisis")||D.Seccion==TEXT("historia")))Hit.Base+=.093;
        if(Q.Clinica)Hit.Base+=D.Seccion==TEXT("patologias")?.16:-.04;
        if(Q.Fuentes&&D.Seccion==TEXT("analisis"))Hit.Base+=.026;
        if(!(Q.Clinica||Q.Historia||Q.Prueba||Q.Medicion||Q.Fuentes)&&
           (D.Seccion.IsEmpty()||D.Seccion==TEXT("normal")))Hit.Base+=.026;
        if(Q.Terminos.Num()==1&&Contiene(D.Introduccion,Q.Terminos[0]))Hit.Base+=.145;
        if(Q.Terminos.Num()>=2&&!Q.Fuentes&&!D.Titulo.IsEmpty())
        {
            bool Completo=true;
            for(const auto& W:Q.Terminos)if(!Contiene(D.Titulo,W)){Completo=false;break;}
            if(Completo)Hit.Base+=.122;
        }
        // El recorrido aporta una secuencia concreta cuando coinciden ambos
        // extremos de una relación descrita en las narraciones.
        if(!D.Recorrido.IsEmpty()&&Q.Relacion&&!Q.Fuentes&&!Q.Historia&&!Q.Prueba&&!Q.Medicion)
        {
            int32 Desde=-1,Hasta=-1;
            for(int32 k=0;k<Q.Terminos.Num();++k)
            {
                if(Desde<0&&Contiene(D.Entrada,Q.Terminos[k]))Desde=k;
                if(Hasta<0&&Contiene(D.Salida,Q.Terminos[k]))Hasta=k;
            }
            if(Desde>=0&&Hasta>=0&&Desde!=Hasta&&Hit.Tema>.27)
            {
                Hit.Enlace=true;
                Hit.Base+=.15+((Desde<Hasta)!=Q.Recibe?.078:0.);
            }
        }

        // Un pasaje específico necesita todas sus familias de conceptos.
        // La similitud vectorial, por sí sola, nunca elige una cita.
        double Aporte=0.;
        for(int32 j=0;j<D.Pasajes.Num();++j)
        {
            const auto& P=D.Pasajes[j];
            bool Valido=true;
            double Valor=0.;
            for(const auto& Grupo:P.Grupos)
            {
                double Alcance=0.;
                for(int32 i=0;i<Q.Terminos.Num();++i)
                    if(Contiene(Grupo,Q.Terminos[i]))Alcance+=Q.Pesos[i];
                if(Q.Fuentes&&Contiene(Grupo,TEXT("evidencia")))Alcance+=1.;
                if(Alcance<=0.){Valido=false;break;}
                Valor+=Alcance;
            }
            if(!Valido)continue;
            const double Extra=.085+.066*P.Grupos.Num()+.085*Acotar(Valor/Q.Peso);
            if(Extra>Aporte){Aporte=Extra;Hit.Pasaje=j;}
        }
        Hit.Base+=Aporte;
        if(D.EsFicha())Hit.Base+=((Q.Medicion||Q.Prueba||Q.Fuentes)?.145:.25);
        else if(Q.Farmaco&&Q.Medicion&&D.Seccion!=TEXT("analisis"))Hit.Base-=.19;
        if(D.EsFicha())
        {
            if(Q.NombreFx==D.Cap)Hit.Base+=.75;
            else if(Contiene(Q.Literal,D.Literal))Hit.Base+=.26;
        }
        if(Q.Invencion&&D.Seccion!=TEXT("historia"))Hit.Tema=0.;
        if(!Q.Fecha.IsEmpty()&&!D.BM.Contains(Q.Fecha))Hit.Tema=0.;
        // Comprobar cobertura antes de propagar el resultado a los vecinos.
        // Solo un recorrido documentado puede aportar un concepto ausente
        // en este capítulo. Una afinidad estadística no demuestra la relación.
        for(const auto& W:Q.Terminos)
        {
            if(!Entidades.Contains(W)||D.BM.Contains(W))continue;
            bool Cubierta=false;
            if(Hit.Enlace)
            {
                for(const auto& Seg:D.Recorrido)
                {
                    const int32* Otro=PorId.Find(Seg.Id);
                    if(Otro&&D.Nexo.Contains(*Otro)&&Docs[*Otro].BM.Contains(W)){Cubierta=true;break;}
                }
            }
            if(!Cubierta){Hit.Tema=0.;break;}
        }
        if((Q.Via||Q.Transformacion)&&!Hit.Enlace&&Hit.Tema>0)
        {
            // Compartir capítulo no demuestra que una sustancia atraviese dos
            // estructuras. Para una vía física se pide una mención conjunta.
            int32 NumEntidades=0;
            for(const auto& W:Q.Terminos)if(Entidades.Contains(W))++NumEntidades;
            if(NumEntidades>=2)
            {
                bool Juntas=false;
                for(const auto& F:D.Frase)
                {
                    int32 Cuenta=0;
                    for(const auto& W:Q.Terminos)if(Entidades.Contains(W)&&Contiene(F,W))++Cuenta;
                    if(Cuenta>=2){Juntas=true;break;}
                }
                if(!Juntas)Hit.Tema=0.;
            }
        }
        if(Hit.Tema<=0)Hit.Base*=.37;
        Hit.Nota=Hit.Base;
        return Hit;
    }
    void Resolver(const TArray<FAstraTexto>& Catalogo,const FString& Texto,
                  TArray<int32>& Resultado,TArray<FString>& Extractos)const
    {
        if(Identificador(Catalogo,Texto,Resultado,Extractos))return;
        FAsk Q;
        const FString Literal=AstraEvidencia::Comparable(Texto);
        Q.Literal=AstraEvidencia::Acolchar(Literal);
        // Reconocer el nombre completo de una intervención también dentro de
        // una pregunta. «Riesgo» en su título no convierte una pregunta sobre
        // la medición en una pregunta sobre los efectos adversos.
        for(const FDoc& D:Docs)if(D.EsFicha()&&!D.Intervencion.IsEmpty()&&
            AstraEvidencia::Contiene(Q.Literal,D.Intervencion))
        {
            Q.Farmaco=true;Q.NombreFx=D.Cap;break;
        }
        const bool ConTema=Pregunta(Texto,Q);
        if(Q.NombreFx>=0)
        {
            const FString Sub=AstraEvidencia::Acolchar(AstraEvidencia::Comparable(Catalogo[Q.NombreFx].Bajada));
            const int32 Lugar=Q.Literal.Find(Sub,ESearchCase::CaseSensitive);
            if(Lugar>=0)
            {
                FAsk Resto;
                Pregunta(Q.Literal.Left(Lugar)+TEXT(" ")+Q.Literal.Mid(Lugar+Sub.Len()),Resto);
                Q.Medicion=Resto.Medicion;Q.Limite=Resto.Limite;Q.Causal=true;
            }
        }
        // Un título literal es navegación directa, incluso si está compuesto
        // solo por palabras generales (por ejemplo «De la imagen al modelo»).
        if(!Literal.IsEmpty())
        {
            for(int32 j=0;j<Docs.Num();++j)
            {
                const FDoc& D=Docs[j];
                // El título de farmacología se comparte con la patología.
                // El subtítulo propio permite ir directamente a la intervención.
                if(D.EsFicha())
                {
                    if(D.Intervencion!=Literal)continue;
                    if(LeerFicha(D,Catalogo[D.Cap],Q,Resultado,Extractos))return;
                }
                else if(D.Literal!=Literal)continue;
                const int32 Orden=Resultado.Add(D.Cap);
                const int32 K=ConTema?Puntuar(Catalogo,j,Q).Frase:0;
                if(Orden<3&&Catalogo[D.Cap].Frases.IsValidIndex(K))
                    Extractos.Add(FString::Printf(TEXT("[%d] %s"),Orden+1,*Catalogo[D.Cap].Frases[K]));
                if(Resultado.Num()==6)break;
            }
        }
        if(!Resultado.IsEmpty()||!ConTema)return;
        TArray<FHit> Hallados;Hallados.Reserve(Docs.Num());
        TArray<double> Paso;Paso.SetNumZeroed(Docs.Num());
        for(int32 i=0;i<Docs.Num();i++)Hallados.Add(Puntuar(Catalogo,i,Q));
        // Difusión acotada y basada en el mejor camino. Así, una revisión muy
        // citada no domina por el mero hecho de tener más vecinos.
        for(int32 i=0;i<Docs.Num();i++)
        {
            if(Hallados[i].Tema<=0||Hallados[i].Base<.21)continue;
            for(const auto& Vecino:Docs[i].Nexo)
                Paso[Vecino.Key]=FMath::Max(Paso[Vecino.Key],Hallados[i].Base*Vecino.Value);
        }
        for(FHit& H:Hallados)
        {
            double Salto=Paso[H.Doc];
            for(const auto& Ady:Docs[H.Doc].Nexo)
                Salto=FMath::Max(Salto,.41*Paso[Ady.Key]*Ady.Value);
            H.Nota+=Salto*(H.Tema>0?.146:.082);
        }
        Hallados.Sort([](const FHit& A,const FHit& B){
            if((A.Tema>0)!=(B.Tema>0))return A.Tema>0;
            return A.Nota==B.Nota?A.Doc<B.Doc:A.Nota>B.Nota;
        });
        if(Hallados.IsEmpty()||Hallados[0].Nota<.23||Hallados[0].Tema<.34)return;
        const double Tope=Hallados[0].Nota;
        const FDoc& Principal=Docs[Hallados[0].Doc];
        const bool Deposito=!Q.Formato.IsEmpty()&&Citar(Principal,Catalogo[Principal.Cap],Hallados[0].Fuente,Extractos);
        const bool Guiada=Deposito||LeerFicha(Principal,Catalogo[Principal.Cap],Q,Resultado,Extractos)||
            LeerPasaje(Principal,Catalogo[Principal.Cap],Hallados[0],Q,Resultado,Extractos)||
            (Hallados[0].Enlace&&Recorrer(Catalogo,Principal,Resultado,Extractos));
        for(const FHit& H:Hallados)
        {
            if(Resultado.Num()>=6||H.Nota<FMath::Max(.145,.32*Tope))break;
            if(H.Tema<=0)continue;
            const FDoc& D=Docs[H.Doc];
            const int32 Ind=Resultado.AddUnique(D.Cap);
            if(Guiada||((Q.Fuentes||Q.Prueba)&&Ind>0))continue;
            if(Extractos.Num()>=3||H.Tema<=0||H.Nota<FMath::Max(.222,.64*Tope))continue;
            if(Ind>0&&(H.Tema<.40||H.Lectura<.182))continue;
            // Las patologías relacionadas pueden seguir visibles como capítulos,
            // sin mezclar sus síntomas con una respuesta sobre fisiología normal.
            if(Ind>0&&!Q.Clinica&&Principal.Seccion!=TEXT("patologias")&&D.Seccion==TEXT("patologias"))continue;
            if(Ind>0&&!Principal.Nexo.Contains(H.Doc)&&H.Tema<.73)continue;
            if(Ind>0&&Q.Historia&&D.Seccion!=TEXT("historia")&&!D.BM.Contains(TEXT("historia")))continue;
            if(Ind>0&&Q.Clinica&&(D.Seccion!=TEXT("patologias")||H.Tema<.7))continue;
            if(!Catalogo[D.Cap].Frases.IsValidIndex(H.Frase))continue;
            const FString& F=Catalogo[D.Cap].Frases[H.Frase];
            bool Repetido=false;
            for(const FString& Anterior:Extractos)if(Anterior.EndsWith(F))Repetido=true;
            if(!Repetido)Extractos.Add(FString::Printf(TEXT("[%d] %s"),Ind+1,*F));
            if(Ind==0&&H.Fuente>=0&&Catalogo[D.Cap].Fuentes.IsValidIndex(H.Fuente))
                Extractos.Add(FString::Printf(TEXT("[1] Fuente · %s"),*Catalogo[D.Cap].Fuentes[H.Fuente]));
        }
        // Una segunda vista puede documentar solo un extremo del pasaje.
        // Se ofrece para explorar, sin atribuirle una frase de la respuesta.
        // Por ejemplo, desde la captación de glucosa en una fibra se accede
        // al mapa estructural del transportador y al PET de todo el músculo.
        if(Guiada&&!Deposito&&Hallados[0].Pasaje>=0&&!Q.Farmaco&&Resultado.Num()<3)
        {
            for(const FHit& H:Hallados)
            {
                if(Resultado.Num()>=3)break;
                const FDoc& D=Docs[H.Doc];
                if(D.Seccion!=TEXT("analisis")||Principal.Nexo.FindRef(H.Doc)<.90)continue;
                for(const auto& W:Q.Terminos)
                {
                    if(Entidades.Contains(W)&&AstraEvidencia::Contiene(D.Cabeza,W))
                    {
                        Resultado.AddUnique(D.Cap);break;
                    }
                }
            }
        }
        if(Principal.EsFicha())
        {
            const int32* Otra=PorId.Find(Principal.Patologia);
            if(Otra&&Principal.Nexo.Contains(*Otra)&&Resultado.Num()<6)
                Resultado.AddUnique(Docs[*Otra].Cap);
        }
    }
};

void FAstraAtlas::Consultar(const FString& Texto)
{
    Coincidencias.Reset();Respuesta.Reset();
    if(Panel==TEXT("buscar")&&(AstraNormaliza(Texto)==TEXT("red")||AstraNormaliza(Texto).StartsWith(TEXT("red ")))){
        FAstraCaminos::Abrir(*this,Texto.TrimStartAndEnd().Mid(3).TrimStartAndEnd());return;
    }
    if(Panel==TEXT("buscar")&&FAstraProteinas::Comando(*this,AstraNormaliza(Texto))){Consulta.Reset();return;}
    if(Panel==TEXT("buscar")&&FAstraTriplano::Comando(*this,AstraNormaliza(Texto))){Consulta.Reset();return;}
    if(Panel==TEXT("buscar")&&AstraPerspectiva::Comando(*this,AstraNormaliza(Texto))){Consulta.Reset();return;}
    if(Panel==TEXT("buscar")&&AstraFormas::Atajo(*this,Texto)){Consulta.Reset();return;}
    if(Texto.TrimStartAndEnd().IsEmpty())return;
    if(!Indagador.IsValid())Indagador=MakeShared<FAstraConsulta>(Capitulos);
    if(!Indagador->Listo)
    {
        Respuesta.Add(TEXT("Índice local no disponible. Los capítulos siguen accesibles desde el menú."));
        return;
    }
    Indagador->Resolver(Capitulos,Texto,Coincidencias,Respuesta);
    if(Coincidencias.IsEmpty())
        Respuesta.Add(TEXT("No encontré evidencia suficiente en las fuentes de este atlas. Probá con un órgano, una técnica o el nombre de un estudio."));
}

