#include "AstraLatido.h"
#include <cstdio>
int main(){using namespace AstraLatido;
    for(double d:{0.,.3,.58})for(double r:{.86,1.,1.18}){
    Entrada x;x.Deterioro=d;x.Resistencia=r;Ciclo c;c.Resolver(x,76);double a[8]={},q[8]={};
    for(auto& z:c.Pasos)for(int i=0;i<8;i++){a[i]+=z.P[i]/800.;q[i]+=z.Q[i]*.06/800.;}
    printf("%.2f %.2f VS%.2f GC%.2f Ao%.1f AI%.2f cava%.2f AP%.2f PVR%.2f Rsef%.3f EQ%.6f\n",d,r,c.R.VolSistolico,c.R.Gasto,a[Aorta],a[AI],a[Cavas],a[AP],(a[AP]-a[AI])/c.R.Gasto,q[AP],c.R.Diferencia);
}
}
