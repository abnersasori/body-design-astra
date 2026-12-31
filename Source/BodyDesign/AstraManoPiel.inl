// Incluido en AstraAccesoTorax::Pared. La punta, la piel, la zona de observación
// y la lámina de aumento dependen de la misma coordenada del tórax.
namespace Tejido {
namespace R=AstraInstantePiel;
static V Zona(const FEstado& s,double z=R::Nivel){
    return PielLocal(s,1,.012,z);
}
static V Punto(const FEstado& s,double z,double x=0.){
    return V(x,s.Ypiel(FMath::Abs(x),z),z);
}
struct Pose {
    V punta,atras,lado,normal;
    double elevar,contacto;
    explicit Pose(const FEstado& s){
        const double u=s.U,b=R::Fraccion(u),z=R::Altura(u),fuera=R::Retirar(u);
        contacto=R::Sombra(u);elevar=1.-contacto;
        const double entrada=1.-S(.033,.105,u);
        // El último vértice del filo sigue a la superficie, incluida la respiración.
        punta=Punto(s,z)+V(-19.8*(entrada*entrada+fuera*fuera),2.6*elevar+.012,-2.72*entrada-.96*fuera);
        atras=V(-.842+.042*b,.396+.070*elevar,.39-.175*b).GetSafeNormal();
        normal=((atras^V(0.,0.,-1.)).GetSafeNormal());
        lado=(normal^atras).GetSafeNormal();
        normal=lado^atras;
    }
    V Sitio(double h,double l=0.,double n=0.)const{return punta+atras*h+lado*l+normal*n;}
    V Regla(double t)const{return Sitio((1.-t)*12.92);}
};
// Volúmenes continuos con pliegues en los nudillos y en el puño. Los dedos
// envuelven el mango por ambos lados. No se fijan al espacio de pantalla.
static void Guante(M& g,const Pose& m){
    const FColor goma=C(0xA5D6DB),azul=C(0x6AABB7);
    // h a lo largo del mango, l hacia los pies, n hacia la cámara.
    auto forma=[&](int id,int n,const V* pts,double radio,double aplasta){
        Perfil(g,33,18,m.lado,.90,false,[&](double t)->FTramo{
            const V p=CurvaV(pts,n,t);
            const double cabeza=FMath::Sqrt(Sat(1.-Cuad(FMath::Min(0.,(t-.156)/.156))))*.995+.005;
            const double piel=.032*FMath::Cos(90.*t+id*.76)*Bulto((t-.58)*4.7);
            const double nudillo=.083*Bulto((t-.504)*10.)+.064*Bulto((t-.766)*13.);
            const double r=radio*cabeza*(.91+.19*t+nudillo+piel);
            const double luz=.96+.116*Bulto((t-.23)*4.)-.10*Bulto((t-.43)*32.)-.079*Bulto((t-.69)*37.)+piel;
            return {m.Sitio(p.X,p.Y,p.Z),r,r*aplasta,Luz(Mez(goma,azul,.19+.22*t+.09*id),luz)};
        });
    };
    // La primera falange rodea la zona estriada. La palma recoge los otros dedos.
    const V pulgar[]={{4.59,.19,.55},{5.60,.25,.91},{6.89,.56,1.07},{7.79,1.38,1.28},{9.59,2.20,1.18},{11.5,2.61,.78}};
    const V indice[]={{3.62,-.45,-.12},{4.67,-1.01,-.09},{6.43,-1.52,.07},{8.04,-1.53,.12},{9.63,-.93,.195},{11.23,-.40,.16}};
    const V medio[]={{4.49,.83,-.48},{5.44,1.25,-.61},{6.83,1.38,-.49},{8.25,1.32,-.57},{10.92,.40,-.94}};
    const V anular[]={{6.46,2.85,-.52},{7.69,3.23,-.74},{8.67,3.44,-.80},{9.44,3.11,-.85},{10.90,2.05,-.74}};
    const V menique[]={{8.14,4.28,-.50},{9.15,4.57,-.76},{10.02,4.47,-.84},{11.73,3.26,-.53}};
    Perfil(g,36,27,m.lado,.73,false,[&](double t)->FTramo{
        const double q=S(.0,.39,t),d=1.-.31*S(.59,1.,t);
        const double ancho=(.02+3.29*FMath::Sqrt(q))*d;
        const double curva=1.64+1.93*S(.21,.92,t);
        return {m.Sitio(8.18+8.5*t,curva,.03+1.05*t),ancho,(.03+1.63*q)*(.84+.16*d),
                Luz(Mez(goma,azul,.42),.90+.085*FMath::Sin(8.*t)+.034*FMath::Cos(99.*t))};
    });
    forma(2,UE_ARRAY_COUNT(medio),medio,.743,.985);
    forma(3,UE_ARRAY_COUNT(anular),anular,.76,.91);
    forma(4,UE_ARRAY_COUNT(menique),menique,.677,.908);
    forma(1,UE_ARRAY_COUNT(indice),indice,.75,.98);
    forma(0,UE_ARRAY_COUNT(pulgar),pulgar,.932,.815);
    Perfil(g,48,29,m.lado,.92,false,[&](double t)->FTramo{
        const double q=S(.09,.18,t),h=.12*FMath::Sin(57.*t)*Bulto((t-.25)*5.)+.135*Bulto(52.*(t-.07));
        return {m.Sitio(14.+15.*t,3.05+5.71*t,.94+.19*t),2.79+.71*q+h,1.85+1.42*q+h,
                Luz(Mez(azul,C(0x236175),q),.98+h)};
    });
}
static void Herramienta(FAstraDibujo& e,M& g,const FEstado& s){
    if(s.U<.031||s.U>.385)return;
    const Pose m(s);
    const FColor mango=C(0xB1C5CA),hoja=C(0xE2EDF2);
    const V eje=m.lado;
    auto regla=[&](double t){return m.Regla(t);};
    Perfil(g,72,22,eje,.29,true,[&](double t)->FTramo{
        const double rebaje=.18*S(.65,.93,t),punta=.31*S(.94,1.,t);
        const double ancho=(.485-rebaje)*(1.-punta)*(.73+.27*S(0.,.08,t));
        return {regla(.704*t),ancho,.107,Luz(mango,1.-.17*S(.31,.56,t)*(.5+.5*FMath::Cos(106.*t)))};
    });
    for(int j=0;j<14;j++){
        const V o=regla(.37+.022*j)+m.normal*.108;
        e.Tubo({o-eje*.263,o+eje*.263},.019,0x586F80,7);
    }
    Barra(g,regla(.687),regla(.849),eje,.172,.077,0x849DA9);
    auto ancho=[](double t){return (.012+.381*FMath::Sqrt(FMath::Max(0.,1.-t*t)))*(.43+.57*S(0.,.21,t));};
    auto centro=[&](double t){return regla(.732+.268*t)+eje*(.177*FMath::Sin(3.141592653589793*t));};
    Perfil(g,47,20,eje,.52,true,[&](double t)->FTramo{return {centro(t),ancho(t),.037*(1.-.78*t),hoja};});
    Barra(g,regla(.746)+m.normal*.082,regla(.866)+m.normal*.082,eje,.057,.016,0x4A5F6A);
    TArray<V> bisel;
    for(int i=0;i<=36;i++){
        const double t=.098+.902*i/36.;
        bisel.Add(centro(t)+eje*(ancho(t)*.88)+m.normal*.016);
    }
    e.Tubo(bisel,.015,0xFFFCEF,7);
    Guante(g,m);
}
// El canal sigue el frente de la hoja. El fondo es continuo mientras la
// apertura de la piel aún no ha expuesto el plano más profundo.
static void Hendidura(M& g,const FEstado& s){
    if(s.U<=R::Inicio||s.Partes>.255)return;
    const double h=1.-S(.17,.255,s.Partes);
    Pano(g,16,258,-1,[&](double u,double v)->FPunto{
        const double z=R::Nivel-R::Mitad-.14+v*(2.*R::Mitad+.28),k=R::Avance(s.U,z);
        const double x=2.*u-1.,d=s.Borde(1,z),zeta=Cuad(1.-Cuad(x));
        const double y=s.Ypiel(0.,z)-zeta*(.146+.94*s.Partes)*k+.008*k-.022*(1.-k);
        return {V(x*d*1.038,y,z),Luz(Mez(C(0xB55C4B),C(0x711D23),.24+.76*zeta),.77+.078*FMath::Sin(17.*z)+.1*h)};
    });
}


static V Gota(const FEstado& s){
    return Zona(s)+V(-.019,.015,0.);
}
static void Halo(FAstraDibujo& e,const FEstado& s,double cerca,bool corte,double visible,bool muestra){
    const double h=R::Guia(s.U);
    const V ancla=Zona(s);
    const double fluido=FMath::Clamp(visible,0.,1.)*S(R::Centro,R::Centro+.00037,s.U);
    if(fluido>.002){
        const double r=(.109+.005*FMath::Sin(1.92*s.T))*FMath::Sqrt(fluido);
        const V a=Gota(s);
        e.Bola(a,V(.95,.79,1.26)*r,0xB41523,FRotator(-8.,0.,0.),24);
        e.Bola(a+V(-.261,.687,.453)*r,V(.091,.041,.213)*r,0xF0A399,FRotator(23.,0.,0.),15);
        e.Bola(a+V(-.375,.603,.668)*r,V(.055,.029,.071)*r,0xFFE7D9,FRotator(19.,0.,0.),11);
    }
    if(h<.006)return;
    // El anillo señala material del borde derecho en la imagen. Cuando la
    // piel se separa, la posición cambia con ese borde, no con el ratón.
    const double radio=L(.943,.204,cerca);
    const double cx=ancla.X;
    auto sup=[&](double x,double z){
        const double local=FMath::Max(0.,FMath::Abs(x)-s.Borde(x<0.?-1:1,z));
        return V(x,s.Ypiel(local,z)+.064+.05*(1.-cerca),z);
    };
    for(int k=0;k<4;++k){
        TArray<V> r;
        for(int j=0;j<=16;j++){
            const double a=(k+.08+.84*j/16.)*Tau*.25;
            r.Add(sup(cx+radio*FMath::Cos(a),R::Nivel+radio*FMath::Sin(a)));
        }
        TArray<V> sombra;
        for(const auto& punto:r)sombra.Add(punto-V(0.,radio*.049,.0));
        e.Tubo(sombra,radio*L(.093,.059,cerca)*h,0x124940,8);
        e.Tubo(r,radio*L(.075,.043,cerca)*h,0x63F8DA,9);
    }
    if(corte||muestra){
        const double ancho=L(1.967,.318,cerca);
        for(int lado:{-1,1}){
            TArray<V> base;
            for(int j=0;j<=20;j++){
                const double x=cx+lado*L(.105*radio,ancho,j/20.);
                base.Add(sup(x,R::Nivel)+V(0.,.023,0.));
            }
            e.Tubo(base,.045*radio*h,0xFFDD78,9);
            e.Bola(base.Last(),V(1.,.64,1.)*radio*.088*h,0xFFEEBB,FRotator::ZeroRotator,10);
        }
    }
}
static void Nombres(FAstraDibujo& e,const FEstado& s,double cerca,bool plano,double sangre){
    const bool visita=s.U>=R::Inicio&&s.U<=R::Fin;
    const V z=Zona(s);
    if(s.U>.071&&s.U<R::Fin+.032&&cerca<.2){
        const Pose m(s);
        e.Rotulo(m.Sitio(1.81,.155,.043),TEXT("Bisturí"),-1,1.1,Acero);
    }
    if(s.U<.168&&!plano){
        e.Rotulo(V(0.,s.Ypiel(0.,46.25)+.071,46.25),TEXT("Línea media"),1,.47,Ocre);
        e.Rotulo(PielLocal(s,1,4.99,41.91),TEXT("Piel intacta"),1,-.88,Marfil);
    }else if(s.Partes<.33){
        if(plano){
            e.Rotulo(z+V(L(1.967,.318,cerca),.1,.0),TEXT("Plano de vista"),1,.13,Ocre);
            if(cerca<.87)e.Rotulo(PielLocal(s,-1,.021,R::Nivel+.98),TEXT("Borde de piel"),-1,.41,Marfil);
        }else if(sangre>.011){
            e.Rotulo(z+V(.025,.13,.056),TEXT("Primera gota"),1,.29,Menta);
            if(!visita&&cerca<.6)e.Rotulo(PielLocal(s,-1,.0,48.01),TEXT("Borde de piel"),-1,.49,Marfil);
        }else e.Rotulo(z+V(0.,.07,0.),TEXT("Punto de interés"),1,-.46,Menta);
        if(visita&&s.U<.27)e.Rotulo(PielLocal(s,1,.014,51.51),TEXT("Abertura"),1,.48,Marfil);
        if(!plano&&!visita)e.Rotulo(PielLocal(s,1,2.18,43.21),TEXT("Piel vecina"),1,-.49,Marfil);
    }else{
        e.Rotulo(z,TEXT("Mismo borde"),1,.38,Menta);
        const double y=s.Ypiel(.0,48.2);
        e.Rotulo(V(-s.Borde(-1,48.2),y-.73,48.2),TEXT("Tejido graso"),-1,.63,Ocre);
        const auto est=Esternon(44.04);
        e.Rotulo(s.Hueso(1,.11,est.Frente,44.04),TEXT("Esternón intacto"),-1,-.38,Marfil);
    }
}
static void Lente(const FEstado& s,V& centro,double& alto,double& giro,double& elev,double cerca,double guiado){
    const double salida=S(.781,.974,s.U);
    const double t=(1.-guiado)*S(.190,.376,s.U)*(1.-S(.770,.968,s.U));
    const double q=(1.-guiado)*S(.510,.618,s.U)*(1.-S(.728,.867,s.U));
    const double z=Sat(cerca);
    const V foco=Zona(s);
    const V posicion=V(0.,L(9.04,9.11,salida),L(46.60,46.38,salida));
    centro=FMath::Lerp(FMath::Lerp(posicion,V(0.,foco.Y-.55,R::Nivel),t),foco,.53*q);
    centro=FMath::Lerp(centro,foco,z);
    const double base=L(24.8,23.3,salida)*FMath::Pow(.51,t)*FMath::Pow(.51,q);
    alto=base*FMath::Pow(.976/base,z);
    giro=L(-90.-2.*salida-7.2*t+12.*q,-90.,z);
    elev=L(20.+5.5*t-9.*q,4.6,z);
}
} // Tejido
