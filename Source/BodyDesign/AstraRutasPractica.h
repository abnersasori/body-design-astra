#pragma once
// Rutas del grafo a experiencias que ya existen en esta edición.
// Solo se usan los identificadores estables y la frase del resultado.
// Sin interpretar el texto libre, cambiar la puntuación ni asignar diagnósticos.
namespace AstraRutasPractica {
enum class Serie { Laboratorio, Vinculo, Abdomen };
struct Arco { Serie De; int Inicio,Fin,Practica; };
inline constexpr Arco Pasos[]={
    {Serie::Laboratorio,0,5,1},
    {Serie::Laboratorio,6,12,2},
    {Serie::Laboratorio,13,16,3},
    {Serie::Laboratorio,17,21,4},
    {Serie::Laboratorio,22,25,6},
    {Serie::Laboratorio,26,30,7},
    {Serie::Vinculo,0,0,5},
    {Serie::Vinculo,1,5,4},
    {Serie::Vinculo,6,7,1},
    {Serie::Vinculo,8,13,4},
    {Serie::Vinculo,14,16,6},
    {Serie::Vinculo,17,19,7},
    {Serie::Vinculo,20,30,5},
    {Serie::Vinculo,31,35,2},
    {Serie::Abdomen,11,19,8},
    {Serie::Abdomen,20,24,9},
    {Serie::Abdomen,31,31,8}
};
inline constexpr int Buscar(Serie serie,int frase){
    for(const auto& a:Pasos)if(serie==a.De&&a.Inicio<=frase&&frase<=a.Fin)return a.Practica;
    return 0;
}
inline constexpr int Total=9;
}

