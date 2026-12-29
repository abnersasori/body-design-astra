// También se ejecuta en el banco aislado contra las dos versiones de la red.
namespace AstraIndiceNativo
{
    using FRed=FAstraRedLocal;
    using FNodo=FAstraRedLocal::FNodo;
    static bool Igual(const FString& A,const FString& B)
    {
        return A.Equals(B,ESearchCase::CaseSensitive);
    }
    static int32 Natural(const FString& T)
    {
        if(T.IsEmpty()||T.Len()>4)return INDEX_NONE;
        for(TCHAR Letra:T)if(Letra<TCHAR('0')||Letra>TCHAR('9'))return INDEX_NONE;
        return FCString::Atoi(*T);
    }
    static bool EsCurso(const FString& S)
    {
        return Igual(S,TEXT("paralelos"))||Igual(S,TEXT("circuitos"))||Igual(S,TEXT("destinos"))||
               Igual(S,TEXT("diagnostico"))||Igual(S,TEXT("torax"))||Igual(S,TEXT("senales"))||
               Igual(S,TEXT("alveolar"))||Igual(S,TEXT("criomapa"));
    }
    static FString Escena(const FString& Curso,int32 I)
    {
        return FString::Printf(TEXT("vista_%s_%02d"),*Curso,I);
    }
    static FString Prueba(const FString& Curso,int32 I)
    {
        return FString::Printf(TEXT("practica_%s_%02d"),*Curso,I);
    }
    bool Es(const FNodo& F)
    {
        return F.Tipo==TEXT("escala")||F.Tipo==TEXT("variable")||F.Tipo==TEXT("conexion")||
               F.Tipo==TEXT("practica")||F.Tipo==TEXT("estructura");
    }
    FString Clave(const FNodo& F,int32 N)
    {
        FString C=TEXT("red ")+F.Id;
        if(F.Tipo==TEXT("escala")&&N>0)C+=TEXT("@")+FString::FromInt(N);
        return C;
    }
    static bool EsProteina(const FNodo& F)
    {
        if(F.Panel!=TEXT("destinos")||F.Id.Len()!=8||!F.Id.StartsWith(TEXT("pdb_"),ESearchCase::CaseSensitive))return false;
        for(TCHAR C:F.Id.Mid(4))
            if(!(C>=TCHAR('a')&&C<=TCHAR('z'))&&!(C>=TCHAR('0')&&C<=TCHAR('9')))return false;
        for(const TCHAR* S:{TEXT("centro"),TEXT("bomba"),TEXT("bomba comparar"),TEXT("matriz"),
            TEXT("turbina"),TEXT("turbina estado0"),TEXT("turbina estado1"),TEXT("turbina estado2"),TEXT("turbina estado3"),
            TEXT("globulo"),TEXT("fibra"),TEXT("miosina")})if(Igual(F.Instruccion,S))return true;
        return false;
    }
    static const FNodo* Capitulo(const FRed& Red,const FNodo& F)
    {
        return F.Tipo==TEXT("escala")?&F:Red.Nodo(F.Base);
    }
    bool Admite(const FRed& Red,const FNodo& F,int32 N)
    {
        if(!Es(F)||N<0||!EsCurso(F.Panel))return false;
        const FNodo* C=Capitulo(Red,F);
        if(!C||C->Tipo!=TEXT("escala")||!Igual(C->Panel,F.Panel)||!Igual(C->Bloque,F.Bloque))return false;
        const int32 B=Natural(C->Bloque);
        if(B<1||B>99||!Igual(C->Id,Escena(C->Panel,B)))return false;
        const FNodo* Referencia=Red.Nodo(C->Base);
        if(!Referencia||Es(*Referencia)||!Igual(Referencia->Id,C->Base)||!Igual(Referencia->Base,C->Base))return false;
        if(C->Pasos.IsEmpty()||C->Inicio!=C->Pasos[0].Inicio)return false;
        const int32 P=C==&F?(N?N:1):F.N;
        if(P<1||!C->Pasos.IsValidIndex(P-1))return false;
        const auto& Paso=C->Pasos[P-1];
        if(Paso.N!=P||!(Paso.Inicio>=0.&&Paso.Inicio<Paso.Fin&&Paso.Fin<=9000.)||Paso.Fuentes.IsEmpty())return false;
        if(C==&F)return true;
        if(N!=0||!F.Pasos.IsEmpty()||!Igual(F.Base,C->Id)||!(F.Inicio>=Paso.Inicio&&F.Inicio<Paso.Fin))return false;
        if(F.Tipo==TEXT("estructura"))return EsProteina(F);
        if(F.Tipo==TEXT("practica"))
        {
            const int32 I=Natural(F.Instruccion);
            return I>0&&I<=99&&Igual(F.Id,Prueba(F.Panel,I));
        }
        if(F.Panel!=TEXT("circuitos"))return false;
        if(F.Tipo==TEXT("variable"))
        {
            const int32 I=Natural(F.Id.Mid(9));
            return I>=1&&I<=106&&Igual(F.Id,FString::Printf(TEXT("variable_%03d"),I))&&!F.Instruccion.IsEmpty();
        }
        if(F.Tipo==TEXT("conexion"))
        {
            const int32 I=Natural(F.Instruccion.Mid(1));
            return I>=1&&I<=177&&Igual(F.Instruccion,FString::Printf(TEXT("C%03d"),I))&&
                   Igual(F.Id,FString::Printf(TEXT("conexion_c%03d"),I));
        }
        return false;
    }
    // Una petición con un título literal se dirige a su tipo. Si la parte
    // sustantiva no coincide por completo, queda la búsqueda híbrida normal.
    FString Peticion(const FRed& Red,const FString& Texto,int32& N,FString& Alternativa)
    {
        N=0;
        Alternativa.Reset();
        if(Texto.IsEmpty()||Texto.Len()>256)return FString();
        FString Llana=AstraNormaliza(Texto);
        for(const TCHAR* Marca:{TEXT("¿"),TEXT("?"),TEXT("¡"),TEXT("!"),TEXT("«"),TEXT("»"),TEXT("\""),TEXT(",")})
            Llana.ReplaceInline(Marca,TEXT(" "));
        TArray<FString> Palabras;
        Llana.ParseIntoArrayWS(Palabras);
        const FString Inicio=TEXT(" quiero quisiera necesito puedo podemos me podrias podes puedes podriamos favor por como que donde cual en a al se hay la el las los de esta estan del ahora ")
            TEXT(" vamos ver veo ve veria entrar ir vuelvo volver abrir abri abre investigar acercarme acercanos acercame hacer zoom encontrar encuentro buscar busca buscarme buscame consultar ")
            TEXT(" mostrar muestra mostrarme mostrame ensename verifiquemos indica identificar observa observar observo entiendo entender estudiar ")
            TEXT(" aprender explica explicame explicas explicar funciona significa es sirve para resolver resolvamos practicar explorar modelo revisar ");
        for(int32 I=0;I<12&&Palabras.IsValidIndex(I);++I)
        {
            const FString& W=Palabras[I];
            FString Alias,Esperado;
            if(W==TEXT("variable")||W==TEXT("magnitud"))
            {
                Alias=Esperado=TEXT("variable");
            }
            else if(W==TEXT("conexion")||W==TEXT("relacion")||W==TEXT("relacionan")||W==TEXT("conectan")||W==TEXT("relaciona")||W==TEXT("conecta"))
            {
                Alias=Esperado=TEXT("conexion");
                if(Palabras.IsValidIndex(I+1)&&(Palabras[I+1]==TEXT("hay")||Palabras[I+1]==TEXT("existe")))++I;
                if(Palabras.IsValidIndex(I+1)&&Palabras[I+1]==TEXT("entre"))++I;
            }
            else if(W==TEXT("vista")||W==TEXT("capitulo"))
            {
                Alias=TEXT("vista");Esperado=TEXT("escala");
            }
            else if(W==TEXT("ejercicio")||W==TEXT("pregunta")||W==TEXT("reto")||W==TEXT("practica"))
            {
                Alias=TEXT("ejercicio");Esperado=TEXT("practica");
            }
            else if(W==TEXT("pdb")||W==TEXT("deposito")||W==TEXT("estructura")||W==TEXT("proteina")||W==TEXT("molecula"))
            {
                Alias=TEXT("pdb");Esperado=TEXT("estructura");
                if(Palabras.IsValidIndex(I+1)&&Palabras[I+1]==TEXT("pdb"))++I;
            }
            else if(W==TEXT("fuente")||W==TEXT("referencia")||W==TEXT("cita"))
            {
                Alias=TEXT("fuente");
            }
            else if(EsCurso(W)||W==TEXT("mapa")||W==TEXT("celula")||W==TEXT("atomos")||W==TEXT("umbral")||W==TEXT("medir")||W==TEXT("oxigeno")||W==TEXT("metabolismo"))
            {
                Alias=W;Esperado=TEXT("escala");
            }
            else if(Inicio.Contains(TEXT(" ")+W+TEXT(" ")))continue;
            else break;
            if(!Palabras.IsValidIndex(I+1))break;
            bool InicioMagnitud=true;
            for(int32 K=I+1;K<Palabras.Num();++K)
            {
                const FString& Termino=Palabras[K];
                if(Esperado==TEXT("conexion")&&InicioMagnitud&&
                   (Termino==TEXT("la")||Termino==TEXT("el")||Termino==TEXT("las")||Termino==TEXT("los")))continue;
                if((Esperado==TEXT("estructura")||(Esperado==TEXT("escala")&&Alias!=TEXT("vista")))&&
                   K+2==Palabras.Num()&&(Termino==TEXT("de")||Termino==TEXT("del")))continue;
                Alias.AppendChar(' ');
                if(Esperado==TEXT("conexion")&&Termino==TEXT("con"))Alias+=TEXT("y");
                else Alias+=Termino;
                InicioMagnitud=Termino==TEXT("y")||Termino==TEXT("con");
            }
            int32 P=0;
            const FString Id=Red.Resolver(Alias,&P);
            if(Id.IsEmpty()&&Esperado==TEXT("conexion"))
            {
                const auto* A=Red.Nodo(TEXT("opcion 1 ")+Alias);
                const auto* B=Red.Nodo(TEXT("opcion 2 ")+Alias);
                if(!A||!B||A==B||A->Tipo!=Esperado||B->Tipo!=Esperado||!Admite(Red,*A,0)||!Admite(Red,*B,0))break;
                Alternativa=B->Id;
                return A->Id;
            }
            const auto* Ficha=Id.IsEmpty()?nullptr:Red.Nodo(Id);
            if(!Ficha||!Es(*Ficha)||(!Esperado.IsEmpty()&&Esperado!=Ficha->Tipo)||!Admite(Red,*Ficha,P))break;
            N=P;
            return Id;
        }
        return FString();
    }
}

