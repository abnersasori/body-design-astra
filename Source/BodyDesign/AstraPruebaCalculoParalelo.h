#pragma once
#include "AstraCalculoParalelo.h"
#include "AstraVolumen.h"

// Opcional. Instanciar solo desde una comprobación interna del proyecto.
// No necesita un viewport y no modifica la pantalla ni la simulación del usuario.
inline bool AstraProbarCalculoParalelo(FString& Mensaje)
{
    FAstraCalculoParalelo Panel;
    auto Exigir=[&](bool Cumple,const FString& Prueba)
    {
        if(!Cumple)Mensaje=Prueba+TEXT("  /  ")+Panel.Pin()+TEXT("  /  ")+Panel.Ruta();
        return Cumple;
    };
    auto Coincide=[&](const FString& Pin){return Panel.Pin().Equals(Pin,ESearchCase::CaseSensitive);};
    auto Ordenar=[&](const FString& Codigo){return Panel.Orden(Codigo,0.);};
    if(!Exigir(Panel.Abrir(TEXT(""))&&Panel.Variables()==106&&Panel.Enlaces()==177&&
        Coincide(TEXT("s.arterial"))&&Panel.Ruta()==TEXT("c_fick@3"),TEXT("Inicio")))return false;

    const auto Raiz=AstraDatos::Leer(TEXT("origenes/calculo_paralelo.json"));
    if(!Exigir(Raiz.IsValid(),TEXT("Carga")))return false;
    const auto& Variables=Raiz->GetArrayField(TEXT("variables"));
    const auto& Aristas=Raiz->GetArrayField(TEXT("enlaces"));
    if(!Exigir(Variables.Num()==106&&Aristas.Num()==177,TEXT("Inventario")))return false;

    TArray<FString> PorGrupo[15];
    for(const auto& Fila:Variables)
    {
        const auto V=Fila->AsObject();
        const int32 Grupo=V->GetIntegerField(TEXT("grupo"));
        const FString Id=AstraDatos::Cadena(V,TEXT("pin"));
        if(!Exigir(Grupo>=0&&Grupo<15,TEXT("Grupo ")+Id))return false;
        PorGrupo[Grupo].Add(Id);
        if(!Exigir(Ordenar(TEXT("ver.cal.pin.")+Id)&&Coincide(Id)&&
            Panel.Ruta()==AstraDatos::Cadena(V,TEXT("ruta")),TEXT("Variable ")+Id))return false;
    }
    for(int32 I=0;I<15;++I)
    {
        const auto& Lista=PorGrupo[I];
        if(!Exigir(!Lista.IsEmpty()&&Ordenar(TEXT("ver.cal.grupos"))&&
            Ordenar(FString::Printf(TEXT("ver.cal.grupo.%d"),I))&&
            Ordenar(TEXT("ver.cal.pin.")+Lista[0]),TEXT("Selector de grupo")))return false;
        for(int32 J=0;J<Lista.Num();++J)
        {
            if(!Exigir(Coincide(Lista[J]),TEXT("Recorrido en orden ")+Lista[J]))return false;
            Panel.Rueda(-1.);
        }
        if(!Exigir(Coincide(Lista[0]),TEXT("Vuelta al inicio del grupo")))return false;
        Panel.Rueda(1.);
        if(!Exigir(Coincide(Lista.Last())&&Ordenar(TEXT("ver.cal.siguiente"))&&Coincide(Lista[0])&&
            Ordenar(TEXT("ver.cal.anterior"))&&Coincide(Lista.Last()),TEXT("Recorrido inverso")))return false;
    }
    int32 Anteriores=0,Memorias=0;
    for(const auto& Fila:Aristas)
    {
        const auto E=Fila->AsObject();
        const FString Id=AstraDatos::Cadena(E,TEXT("id"));
        const FString A=AstraDatos::Cadena(E,TEXT("desde"));
        const FString B=AstraDatos::Cadena(E,TEXT("hasta"));
        if(E->GetIntegerField(TEXT("ms"))==10)++Anteriores;
        if(A.Equals(B,ESearchCase::CaseSensitive))++Memorias;
        if(!Exigir(Ordenar(TEXT("ver.cal.enlace.")+Id)&&Coincide(B)&&
            Ordenar(TEXT("ver.cal.e.")+Id)&&Coincide(A)&&
            Ordenar(TEXT("ver.cal.s.")+Id)&&Coincide(B)&&
            Ordenar(TEXT("ver.cal.atras"))&&Coincide(A)&&
            Ordenar(TEXT("ver.cal.adelante"))&&Coincide(B),TEXT("Enlace ")+Id))return false;
    }
    if(!Exigir(Anteriores==19&&Memorias==11,TEXT("Desfases")))return false;

    if(!Exigir(Panel.Abrir(TEXT("p.PAO2"))&&Panel.Ruta()==TEXT("p_barrera@1")&&
        Ordenar(TEXT("ver.cal.s.C038"))&&Coincide(TEXT("p.PaO2"))&&Panel.Ruta()==TEXT("ensayo_difusion@3")&&
        Ordenar(TEXT("ver.cal.atras"))&&Coincide(TEXT("p.PAO2"))&&
        Ordenar(TEXT("ver.cal.enlace.C025"))&&Coincide(TEXT("p.flujo"))&&
        Ordenar(TEXT("ver.cal.adelante"))&&Coincide(TEXT("p.flujo"))&&
        Ordenar(TEXT("ver.cal.inicio"))&&Coincide(TEXT("p.PAO2")),TEXT("Historial y mayúsculas")))return false;
    if(!Exigir(!Panel.Abrir(TEXT("p.pao2"))&&!Ordenar(TEXT("ver.cal.pin.p.pao2"))&&
        !Ordenar(TEXT("ver.cal.grupo.15"))&&!Ordenar(TEXT("ver.cal.enlace.C178"))&&
        !Ordenar(TEXT("ver.cal.e.C025"))&&!Ordenar(TEXT("ver.cal.s.C025"))&&
        !Ordenar(TEXT("ver.cal.red"))&&!Ordenar(TEXT("ver.cal.cerrar"))&&
        Coincide(TEXT("p.PAO2")),TEXT("Órdenes ajenas o inexistentes")))return false;

    Mensaje=TEXT("15 grupos, 106 variables y 177 enlaces en ambos sentidos. 19 retardos, 11 de memoria propia.");
    return true;
}

