// En la copia del campo vista desde atrás, se ven dos secciones de la aorta.
// Se utiliza el eje del mismo cayado que continúa la aorta de AstraInjerto.
// No es un corte operatorio. Solo delimita la región que se está estudiando.
#include "AstraParedVascular.h"
void AstraParedVascular::SeccionDelArco(FAstraPiel& G){
    using namespace AstraInjerto::GeometriaPuente;
    constexpr int n=46,m=58;
    constexpr double inicio=.72,fin=7.916;
    const Ruta arco=Arco();
    V a(1.,0.,0.),b{},eje{};Nodo z{};
    struct Borde { V a,b,eje;Nodo nudo; };
    Borde borde[2];
    Tela(G,m,n,[&](int i,int j,double u){
        if(j==0){
            z=arco.Leer(L(inicio,fin,double(i)/m),0.);
            eje=arco.Tangente(z.s,0.);a=Perp(a,eje);b=eje^a;
            if(i==0||i==m)borde[i==m?1:0]={a,b,eje,z};
        }
        const V normal=a*std::cos(Tau*u)+b*std::sin(Tau*u);
        const double brillo=.49-.17*normal.Y+.11*std::cos(z.s*3.2-u*Tau*2.)+.09*std::cos(u*Tau*5.+z.s*7.);
        Color c=Mez(T(0x741B29),T(0xB9524B),brillo);
        c.A=190;G.Vertice(z.p+z.r*normal,normal,c);
    });
    for(int l=0;l<2;l++){
        const auto& r=borde[l];const V tangente=r.eje*(l?1.:-1.);
        constexpr double radios[]={1.,.994,.954,.889,.861,.85,.811,.766,.677,.21};
        constexpr double fondo[]={.0,-.019,-.028,-.018,.0,.042,.19,.43,.62,.75};
        constexpr uint32 tintas[]={0x752D31,0xA74845,0xC3675A,0xC48270,0xAC4B4D,0x8B2E36,0x63222B,0x4C121E,0x36151F,0x270B10};
        Tela(G,9,n,[&](int i,int,double u){
            const double phi=Tau*(l?u:1.-u);
            const V dir=r.a*std::cos(phi)+r.b*std::sin(phi);
            const V p=r.nudo.p+r.nudo.r*radios[i]*dir-tangente*fondo[i];
            const V normal=i==0?dir:i==1?Unidad(tangente+dir):i<4?tangente:i==4?Unidad(tangente-dir):i>=8?tangente:-dir;
            Color c=Luz(T(tintas[i]),.966+.034*std::cos(phi*5.));
            c.A=i<6?190:241;G.Vertice(p,normal,c);
        });
        const int32 ultima=G.V.Num()-n-1;
        for(int j=1;j<n-1;j++)G.Cara(ultima,ultima+j,ultima+j+1);
    }
}

