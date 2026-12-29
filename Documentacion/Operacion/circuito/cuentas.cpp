#include "AstraEnlaceFisiologico.h"
#include <cstdio>
int main(){using namespace AstraEnlaceFisiologico;
auto s=[](Mandos u){
auto m=Resolver(u);
printf("r %.2f injerto %.3f nativa %.3f region %.3f GC %.2f DO2 %.1f pulm %.3f Renal %.2f Grel %.2f\n",m.Radio,m.Ciclo.Media,m.Ciclo.MediaNativa,m.Ciclo.MediaLecho,m.Gasto,m.Aporte,m.Pulmonar,m.Gradiente,m.ConductanciaLocal*100.);};
Mandos v;s(v);v.Tono=.5/.705;s(v);v={};v.Nativa=1.;s(v);v={};v.Sistole=50.;s(v);v.Auricula=14.;s(v);v={};v.Venosa=16.;s(v);v.Aorta=85.;s(v);v={};v.Diferencia=-33.;s(v);}
