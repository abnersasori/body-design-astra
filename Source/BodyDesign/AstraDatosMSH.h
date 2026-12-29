#pragma once
// Charache y cols. 1995. DOI 10.1056/NEJM199505183322001. Tablas 1, 2 y resultados del seguimiento.
// En el orden del ensayo: hidroxiurea y placebo. No contiene datos individuales.
namespace AstraResultadoMSH {
struct FGrupoMSH {
    int32 Total,Torax;
    double Fetal,CelulasF,Minimo,P25,Mediana,P75,P90,Maximo;
};
static constexpr FGrupoMSH GruposMSH[]={
    {152, 25, 5, 33, 0, 0.6, 2.5, 7, 12.7, 49.5},
    {147, 51, 5.2, 33, 0, 2, 4.5, 10.2, 16.3, 57},
};
}
