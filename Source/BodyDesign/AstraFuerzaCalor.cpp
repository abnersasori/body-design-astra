// Anatomy Astra • Dos secuencias de patología. Las formas de tórax y corazón
// proceden de la TC s0667 y el encéfalo de s0187. Son vistas independientes.
// La excursión y las curvas son ilustrativas. Los resultados experimentales
// escritos en pantalla se identifican por estudio y no alteran el grafo clínico.
#include "AstraEscena.h"

namespace AstraFuerzaYCalor
{
using V=FVector;
using S=FAstraEscena;
constexpr uint32 Ambar=0xF3B557, Azul=0x79BCE9, Aire=0x85E1D7, Blanco=0xF4E2C6,
    Rosa=0xF18879, Sangre=0xB74449, Vena=0x657EAE, Fondo=0x28384C, Gris=0x8199B1;
constexpr double Vuelta=6.28318530717958648;
static double Fase(double X){return X-FMath::FloorToDouble(X);}
static double Curva(double T,double A,double B)
{
    const double U=FMath::Clamp((T-A)/(B-A),0.,1.);
    return U*U*(3.-2.*U);
}
static double Pulso(double U){return .5-.5*FMath::Cos(Vuelta*U);}
static void Punto(S& E,const V& P,double R,uint32 C,int32 N=9)
{
    E.Bola(P,V(R),C,FRotator::ZeroRotator,N);
}
static void Linea(S& E,V A,V B,double R,uint32 C,int32 N=7)
{
    E.Tubo({A,B},R,C,N);
}
static void Flecha(S& E,V A,V B,uint32 C)
{
    const V D=(B-A).GetSafeNormal();
    const V L=V(D.Z,0.,-D.X)*.17;
    const V P=B-D*.33;
    Linea(E,A,B,.052,C);
    E.Tubo({P+L,B,P-L},.054,C,7);
}

// Un sarcómero y la vía lateral de transmisión en el costámero.
// Se distinguen actina del filamento contráctil y actina cortical.
static void MembranaMuscular(S& E,double Q)
{
    const double Falta=Curva(Q,1.99,2.43);
    const double Actividad=Pulso(E.T*.39);
    const double Extremo=7.55-1.08*Actividad;
    const double Respuesta=1.-.81*Falta;
    const double Aumento=Curva(Q,.54,1.27);
    auto Vista=[Aumento](double X,double Y,double Z){
        const double K=1.+.186*Aumento;
        return V(K*X,K*Y,K*(Z-.49*Aumento));
    };
    for(int32 Lado:{-1,1})
    {
        const double Zeta=Lado*Extremo;
        E.Caja(Vista(Zeta,-.08,-3.97),V(.093,.43,1.18),0xCCD7CB);
        for(int32 j=0;j<3;++j)
        {
            const double Z=-4.84+.865*j;
            Linea(E,Vista(0.,-.22,Z),Vista(4.36*Lado,-.22,Z),.126,0xA56069);
            Linea(E,Vista(Zeta,.12,Z+.23),Vista(Zeta-4.91*Lado,.12,Z+.23),.081,0xED9A74);
            for(int32 i=0;i<8;++i)
            {
                const double X=Lado*(.69+.49*i);
                const double Tirar=.16*FMath::Sin(Vuelta*(E.T*.88-.08*i));
                const V A=Vista(X,-.12,Z),B=Vista(X+Lado*Tirar,.14,Z+.195);
                Linea(E,A,B,.045,Ambar,5);Punto(E,B,.076,Ambar,7);
            }
        }
        E.Tubo({Vista(Zeta,.02,-2.86),Vista(Zeta*.98,.01,-2.36),Vista(Zeta*.92,.06,-1.76)},.084,Blanco,8);
    }
    // Actina cortical de dos hebras en el lado citoplasmático.
    for(int32 j=0;j<2;++j)
    {
        TArray<V> Hilo;
        for(int32 i=0;i<=76;++i)
        {
            const double X=(i-38)*.246*(1.-.103*Actividad);
            const double A=i*.64+j*Vuelta*.5;
            const V P=Vista(X,.46+.12*FMath::Cos(A),-1.72+.12*FMath::Sin(A));
            Hilo.Add(P);
            if(i%2==0)Punto(E,P,.161,0xD97D6C,7);
        }
        E.Tubo(Hilo,.113,0xD97D6C,6);
    }
    // Membrana, complejo transmembrana y matriz extracelular.
    for(int32 i=-24;i<=24;++i)
    {
        const double X=i*.411*(1.-.032*Actividad*Respuesta);
        const double Onda=.068*FMath::Sin(X*.98+E.T)+Falta*.23*Actividad*FMath::Cos(X*1.35);
        const V P=Vista(X,-.34,1.15+Onda);
        E.Bola(P,V(.254,.285,.266),0xA75559,FRotator::ZeroRotator,8);
        for(int32 J:{-1,1})Punto(E,P+V(0.,.32,.253*J),.173,0xD79680,7);
    }
    for(int32 j=0;j<4;++j)
    {
        TArray<V> Fibras;
        for(int32 i=-36;i<=36;++i)
        {
            const double X=i*.30*(1.-.071*Actividad*Respuesta);
            const double Z=3.37+j*.42+.173*FMath::Sin(X*1.42+j*1.25);
            Fibras.Add(Vista(X,-.63+.22*j,Z));
        }
        E.Tubo(Fibras,.126,j%2?0xA3978B:0xE2C397,8);
    }
    for(int32 j=-1;j<=1;++j)
    {
        const double X=j*5.35*(1.-.077*Actividad*Respuesta);
        const V P=Vista(X,.19,1.14+.047*FMath::Cos(X));
        E.Bola(P,V(.34,.39,.89),Azul,FRotator::ZeroRotator,12);
        for(int32 k:{-1,1})
        {
            E.Tubo({P+V(0.,0.,.27),Vista(X,.21,2.46),Vista(X+k*1.11,-.05,3.66)},.102,Aire,7);
        }
        const double Origen=j*5.35*(1.-.11*Actividad)-1.79;
        if(Falta<.985)
        {
            const V A=Vista(Origen,.53,-1.69);
            const V B=P-V(0.,0.,.54);
            TArray<V> Puente;
            for(int32 k=0;k<=11;++k)
            {
                const V Pos=FMath::Lerp(A,B,k/11.)+V(0.,.047*FMath::Sin(k*1.67),.069*FMath::Sin(k*1.86));
                Puente.Add(Pos);
                Punto(E,Pos,.156*(1.-Falta),Ambar,8);
            }
            E.Tubo(Puente,.103*(1.-Falta),Ambar,7);
        }
        if(Falta>.5)
        {
            for(int32 k=0;k<3;++k)Punto(E,Vista(X-1.3+.37*k,.68,-.95+.51*k),.074,Rosa,7);
        }
    }
    E.Rotulo(Vista(-5.5,.06,-1.67),TEXT("Actina cortical"),-1,-1.78,Rosa);
    E.Rotulo(Vista(4.9,.1,3.7),TEXT("Matriz exterior"),1,4.21,Blanco);
    if(Q<.96)
    {
        E.Rotulo(Vista(-Extremo,.08,-3.71),TEXT("Disco Z"),-1,-4.03,Blanco);
        Flecha(E,Vista(2.49,.5,-1.33),Vista(2.49,.5,2.39),Aire);
        E.Rotulo(Vista(2.49,.5,2.37),TEXT("Fuerza lateral"),1,1.76,Aire);
    }
    else
    {
        E.Rotulo(Vista(-.80,.65,-.51),Falta>.55?TEXT("Enlace alterado"):TEXT("Distrofina"),1,-.82,Falta>.55?Rosa:Ambar);
        E.Rotulo(Vista(-5.32,.19,1.29),TEXT("Complejo de membrana"),-1,2.03,Azul);
    }
    E.Dato(TEXT("Escala"),TEXT("Fibra muscular"),Blanco);
    E.Dato(TEXT("Distrofina"),Falta>.55?TEXT("Sin función"):TEXT("Funcional"),Falta>.55?Rosa:Ambar);
    E.Dato(TEXT("Transmisión lateral"),Falta>.55?TEXT("Reducida"):TEXT("Conservada"),Aire);
}

// Recreación de la observación de Petrof et al. (1993). El colorante
// fluorescente penetra donde se pierde la integridad de la membrana.
// Se enseña un ejemplo por condición, sin inventar porcentajes de lesión.
static void Tincion(S& E)
{
    const double Avance=Curva(E.Fase,.11,.69);
    for(int32 Lado:{-1,1})
    {
        const double X=5.06*Lado;
        const bool Fisura=Lado>0;
        const V Centro(X,-.36,.19);
        E.Bola(Centro,V(4.12,.41,4.12),0x253744,FRotator::ZeroRotator,36);
        E.Bola(Centro+V(0.,.26,0.),V(3.23,.43,3.21),0x463D51,FRotator::ZeroRotator,34);
        TArray<V> Aro,Membrana;
        for(int32 k=0;k<=80;++k)
        {
            const double A=Vuelta*k/80.;
            const V H(FMath::Sin(A),0.,FMath::Cos(A));
            Aro.Add(Centro+H*4.15+V(0.,.42,0.));
            if(!Fisura || k<2 || k>=6)
            {
                Membrana.Add(Centro+H*(3.23+.082*FMath::Cos(A*5.))+V(0.,.61,0.));
            }
            if(Fisura && k==1){E.Tubo(Membrana,.11,Aire,7);Membrana.Reset();}
        }
        E.Tubo(Aro,.113,Gris,8);E.Tubo(Membrana,.113,Aire,8);
        for(int32 k=0;k<50;++k)
        {
            const double A=Vuelta*(k*.381966+E.T*.012);
            const double R=3.69+.243*FMath::Sin(5.14*k+E.T);
            const V P=Centro+V(R*FMath::Sin(A),.69,R*FMath::Cos(A));
            Punto(E,P,.061+.052*Fase(k*.71),Ambar,7);
        }
        for(int32 k=0;k<62;++k)
        {
            const double A=k*2.39996;
            const double R=2.87*FMath::Sqrt((k+.5)/62.);
            const V P=Centro+V(R*FMath::Sin(A),.66+.08*FMath::Cos(A*3.),R*FMath::Cos(A));
            Punto(E,P,.186,0x65516A,7);
            if(Fisura)
            {
                const V Foco=Centro+V(.84,.68,3.15);
                const double F=Curva(Avance,.006*k,.53+.007*k);
                if(F>.01)Punto(E,FMath::Lerp(Foco,P,F)+V(0.,.25,0.),.145*F,0xFF9636,8);
            }
        }
        E.Rotulo(Centro+V(.07,.81,-.9),Fisura?TEXT("Entra el colorante"):TEXT("Interior sin teñir"),Lado,-2.52,
                 Fisura?Ambar:Aire);
        E.Rotulo(Centro+V(.84,.65,3.14),Fisura?TEXT("Sin distrofina · lesión"):TEXT("Control · fibra intacta"),Lado,3.69,Fisura?Rosa:Aire);
    }
    E.Dato(TEXT("Petrof y cols. · 1993"),TEXT("Diafragma de ratón"),Blanco);
    E.Dato(TEXT("Trazador fluorescente"),TEXT("Procion Orange"),Ambar);
    E.Dato(TEXT("Corte transversal"),TEXT("Recreación"),Aire);
}

// Se repite el pulmón izquierdo de s0667 a ambos lados para comparar
// excursiones. Se conserva el ápex y la misma transformación de ambos lóbulos.
// Las amplitudes y los marcadores de CO₂ no son una medición clínica de DMD.
static void Ventilar(S& E)
{
    const double Ciclo=FMath::Clamp(E.Flujo.Volumen/.51,0.,1.);
    const bool Salida=E.Flujo.Caudal<0.;
    const bool Tos=E.Frase==6;
    for(int32 Lado:{-1,1})
    {
        const bool Debil=Lado>0;
        const double Centro=Lado*4.64;
        const double Expansion=Ciclo*(Debil?.32:1.);
        const double Escala=.0298+.00292*Expansion;
        auto EnEscena=[Escala,Centro](V P){return V(Centro,0.,4.88)+(P-V(75.,-14.,315.))*Escala;};
        E.Tomografia(TEXT("lung_upper_lobe_left"),EnEscena(V(65.25,12.75,175.5)),279.*Escala,0xC9766A);
        E.Tomografia(TEXT("lung_lower_lobe_left"),EnEscena(V(82.5,-34.5,153.75)),229.5*Escala,0xA75254);
        auto Cupula=[Escala,Centro,Expansion](double Radio,double A)
        {
            const double X=FMath::Cos(A)*Radio,Y=FMath::Sin(A)*Radio;
            return V(Centro+.3+X*2.76,-.17+Y*3.16,4.88-227.*Escala-(1.82-.47*Expansion)*Radio*Radio-.24*X);
        };
        TArray<V> Vert;
        TArray<int32> Caras;
        Vert.Add(Cupula(0.,0.));
        constexpr int32 Sectores=32;
        for(int32 j=1;j<=8;++j)
        {
            for(int32 k=0;k<Sectores;++k)
            {
                Vert.Add(Cupula(j/8.,Vuelta*k/Sectores));
                const int32 A=1+(j-1)*Sectores+k,B=1+(j-1)*Sectores+(k+1)%Sectores;
                if(j==1)Caras.Append({0,A,B});
                else Caras.Append({A-Sectores,A,B,A-Sectores,B,B-Sectores});
            }
        }
        E.Malla(Vert,Caras,0xBD5947);
        for(int32 k=0;k<20;++k)
        {
            TArray<V> Lineas;
            for(int32 j=0;j<=10;++j)Lineas.Add(Cupula(.18+.082*j,Vuelta*k/20.)+V(0.,.02,.046));
            E.Tubo(Lineas,.026,k%2?0xE1946F:0x843F3B,5);
        }
        const V Inicio(Centro-2.79,.7,4.52),Final(Centro-.31,1.52,1.11);
        const V Medio(Centro-2.52,1.23,1.66);
        auto Bronquio=[Inicio,Medio,Final](double U){
            return FMath::Lerp(FMath::Lerp(Inicio,Medio,U),FMath::Lerp(Medio,Final,U),U);
        };
        TArray<V> Via;
        for(int32 j=0;j<=18;++j)Via.Add(Bronquio(j/18.));
        E.Tubo(Via,.34,0x9D6861,12);
        for(int32 k=0;k<13;++k)
        {
            const double U=Fase(k/13.+(Tos?-E.T*(Debil?.15:.56):.87*Expansion));
            const V P=Bronquio(U);
            Punto(E,P+V(.035*FMath::Sin(k*2.1),.46,0.),.097,Tos?Ambar:(Salida?0xF2B178:Aire),8);
        }
        if(Tos && Debil)for(int32 j=0;j<6;++j)
        {
            const V P=Bronquio(.56+.037*j)+V(0.,.36,.09*FMath::Sin(j*2.1+E.T));
            Punto(E,P,.204,0xD8AA53,9);
        }
        const V Borde=Cupula(.91,1.12);
        E.Rotulo(Borde,Debil?TEXT("Menor descenso"):TEXT("Diafragma"),Lado,-3.83,Debil?Rosa:Blanco);
        E.Rotulo(Tos?Bronquio(.71):EnEscena(V(49.,48.,238.)),Tos?(Debil?TEXT("Retención de moco"):TEXT("Tos eficaz")):
                 (Debil?TEXT("Debilidad muscular"):TEXT("Referencia")),Lado,2.71,Tos?Ambar:Aire);
    }
    E.Dato(TEXT("Misma TC en ambos lados"),TEXT("Pulmón izquierdo"),Blanco);
    E.Dato(TEXT("Excursión diafragmática"),TEXT("Comparación visual"),Aire);
    E.Dato(TEXT("Posible consecuencia"),Tos?TEXT("Tos débil"):(E.Frase==5?TEXT("Retención de CO₂"):TEXT("Menos ventilación")),Rosa);
}

static void Medicion(S& E)
{
    const bool Noche=E.Frase==8;
    const double U=Curva(E.Fase,-.32,.94);
    // Instrumento a la izquierda, registro cualitativo a la derecha.
    if(Noche)
    {
        E.Caja(V(-5.51,-.44,-1.12),V(3.21,.62,1.86),0xAC655F);
        for(int32 i=0;i<15;++i)
        {
            const double X=-8.58+.44*i;
            E.Bola(V(X,.21,.74),V(.34,.31,.27),0xE6A384,FRotator::ZeroRotator,9);
            E.Bola(V(X,.28,-2.94),V(.38,.32,.36),0xD29F60,FRotator::ZeroRotator,9);
        }
        E.Tubo({V(-8.65,.35,-1.93),V(-7.41,.38,-1.66),V(-6.,.4,-.81),V(-5.08,.4,-.74),V(-3.2,.4,-1.48),V(-2.31,.4,-1.54)},.236,Vena,10);
        E.Caja(V(-5.51,.29,1.32),V(1.76,.85,.39),0xC4D9E2);
        E.Caja(V(-5.51,.29,1.79),V(1.19,.67,.39),0x637C94);
        E.Tubo({V(-5.5,.31,2.04),V(-5.5,.2,2.99),V(-4.97,.2,3.54),V(-2.42,.13,3.54),V(-1.53,.14,2.76)},.134,Gris,10);
        for(int32 i=0;i<16;++i)
        {
            const double F=Fase(E.T*.28+.132*i);
            Punto(E,V(-6.42+.144*i+.05*FMath::Sin(F*9.+i),.84,-.97+2.*F),.076,Ambar,8);
        }
        E.Rotulo(V(-5.8,.73,1.54),TEXT("Sensor transcutáneo"),-1,3.02,Aire);
        E.Rotulo(V(-5.47,.62,-.84),TEXT("Capilar de la piel"),-1,-2.81,Azul);
    }
    else
    {
        for(int32 i=0;i<6;++i)
        {
            Linea(E,V(-8.83,-.32+i*.12,.43),V(-7.26,-.32+i*.12,.43),.287,Blanco);
        }
        Linea(E,V(-7.4,0.,.43),V(-4.75,0.,.43),.55,0x779CAF,18);
        E.Caja(V(-4.55,-.08,.36),V(1.44,.67,1.74),0xC4D8D4);
        E.Caja(V(-4.55,.64,.45),V(1.19,.17,1.17),Fondo);
        const V Centro(-4.55,.89,.45);
        const double Giro=11.3*(1.-FMath::Exp(-4.2*U));
        for(int32 j=0;j<6;++j)
        {
            const double A=Giro+Vuelta*j/6.;
            Linea(E,Centro,Centro+V(.861*FMath::Cos(A),0.,.861*FMath::Sin(A)),.101,Gris,7);
        }
        Punto(E,Centro,.177,Aire,9);
        for(int32 i=0;i<13;++i)
        {
            Punto(E,V(-9.71+3.52*Fase(i*.17+Giro*.36),.73,.42+.19*FMath::Sin(i*1.3)),.078,Aire,7);
        }
        E.Rotulo(V(-7.98,.42,.46),TEXT("Aire espirado"),-1,2.45,Aire);
        E.Rotulo(Centro,TEXT("Sensor de flujo"),-1,-1.85,Azul);
    }
    auto Registro=[Noche](double F,bool Afectado)
    {
        const double Rel=Noche?(.28+.04*FMath::Sin(F*12.)+(Afectado?.56*Curva(F,.17,.78):.0)):
                            ((1.-FMath::Exp(-6.8*F))*(Afectado?.56:.89));
        return V(-.53+9.42*F,.28,-3.23+7.11*Rel);
    };
    for(int32 j=0;j<5;++j)Linea(E,V(-.55,-.12,-3.26+j*1.78),V(8.91,-.12,-3.26+j*1.78),.016,Fondo,5);
    Flecha(E,V(-.54,.02,-3.29),V(-.54,.02,4.43),Gris);
    Flecha(E,V(-.54,.02,-3.29),V(9.32,.02,-3.29),Gris);
    for(int32 j=0;j<2;++j)
    {
        const bool Afectado=j!=0;
        const uint32 C=Afectado?Ambar:Aire;
        TArray<V> Trazo;
        for(int32 i=0;i<=76;++i)Trazo.Add(Registro(i*U/76.,Afectado));
        E.Tubo(Trazo,.063,C,7);Punto(E,Trazo.Last(),.144,C,10);
        E.Rotulo(Trazo.Last(),Afectado?(Noche?TEXT("Retención de CO₂"):TEXT("Menor capacidad")):TEXT("Referencia"),
                 1,Afectado?(Noche?3.86:-.61):(Noche?-1.84:3.45),C);
    }
    E.Dato(TEXT("Técnica"),Noche?TEXT("Monitor nocturno"):TEXT("Espirometría"),Blanco);
    E.Dato(TEXT("Eje vertical"),Noche?TEXT("CO₂ transcutáneo"):TEXT("Volumen espirado"),Ambar);
    E.Dato(TEXT("Tiempo · ejemplo"),Noche?TEXT("Durante el sueño"):TEXT("Espiración forzada"),Aire);
}

// Corte cutáneo con conducto ecrino y plexo. La evaporación y el goteo
// tienen recorridos separados. Las partículas no representan tasas medidas.
static void CorteCutaneo(S& E,double X,double K,double Humedad)
{
    auto P=[X,K](double L,double Y,double Z){return V(X+L*K,Y*K,Z*K);};
    const double Ritmo=.95+.1*Pulso(E.Flujo.Latido);
    E.Caja(P(0.,-.62,-1.38),V(3.72,.7,2.21)*K,0x9B5555);
    for(int32 j=0;j<13;++j)
    {
        const double L=-3.43+.568*j;
        E.Bola(P(L,.18,-3.57+.1*FMath::Sin(j*1.35)),V(.423,.4,.44)*K,j%2?0xE3A755:0xC89352,FRotator::ZeroRotator,9);
        for(int32 k=0;k<3;++k)
        {
            E.Bola(P(L+(k%2?.078:0.),.29,.52+.39*k+.064*FMath::Sin(L*1.66)),
                   V(.384,.32,.301)*K,k==2?0xF0B08C:0xCD7F6F,FRotator::ZeroRotator,8);
        }
    }
    TArray<V> Plexo;
    for(int32 i=0;i<=39;++i)
    {
        const double L=-3.56+i*7.12/39.;
        Plexo.Add(P(L,.53,-2.62+.17*FMath::Sin(L*1.6)));
    }
    E.Tubo(Plexo,.175*K*Ritmo,Sangre,9);
    for(int32 i=0;i<11;++i)
    {
        const double L=-3.47+6.96*Fase(E.T*.21+.163*i);
        Punto(E,P(L,.704,-2.62+.17*FMath::Sin(L*1.6)),.083*K,Rosa);
    }
    for(double L:{-2.91,-1.71,2.04,3.09})
    {
        TArray<V> Lazo;
        for(int32 j=0;j<=22;++j)
        {
            const double T=j/22.;
            Lazo.Add(P(L+.23*FMath::Cos(T*Vuelta*.5),.37,-2.52+2.71*FMath::Sin(T*Vuelta*.5)));
        }
        E.Tubo(Lazo,.065*K,L<0.?0xBC5054u:0x8175A0u,6);
    }
    TArray<V> Glandula;
    for(int32 i=0;i<=114;++i)
    {
        const double A=i/114.*Vuelta*6.27;
        const double R=.62+.23*FMath::Cos(A*.724);
        Glandula.Add(P(R*FMath::Cos(A),.58+.28*FMath::Sin(A*.91),-1.23+R*FMath::Sin(A)));
    }
    for(int32 i=0;i<=25;++i)
    {
        const double T=i/25.;
        Glandula.Add(P(.132*FMath::Sin(T*19.),.69,-.52+2.08*T));
    }
    E.Tubo(Glandula,.127*K,Azul,8);
    const V Poro=P(0.,.7,1.55);
    const double Llenado=Fase(.33*E.T);
    const double Base=.26+.13*Pulso(E.T*.33)+.21*Humedad;
    E.Bola(Poro+V(0.,0.,.092*K),V(Base*1.28,Base,Base*.77)*K,Aire,FRotator::ZeroRotator,15);
    for(int32 j=0;j<18;++j)
    {
        const double U=Fase(.53*E.T+.149*j);
        const double Cruz=.23*FMath::Sin(2.39*j+U*2.1)+U*FMath::Sin(j*1.71);
        const double Alta=1.83+U*(2.46-1.55*Humedad);
        if(j>=5 && j*Humedad>3.6)continue;
        Punto(E,P(Cruz,.73+.24*FMath::Cos(j*.74),Alta),K*.097*(1.-.66*U),Aire,7);
    }
    if(Humedad>.16)
    {
        const double R=.16*K*Humedad;
        for(int32 j=0;j<3;++j)
        {
            const double L=Fase(Llenado+.33*j);
            const double B=Curva(L,.38,1.);
            const V Gota=P(.32+1.65*Curva(L,.01,.56),.71+.54*Curva(L,.22,.53),1.61-.28*L-4.91*B*B);
            E.Bola(Gota,V(R,R,R*(1.03+.87*B)),Aire,FRotator::ZeroRotator,10);
        }
    }
}

static void HumedadAmbiente(S& E,double Q)
{
    if(Q<3.)
    {
        const double Alta=Curva(Q,1.87,2.54);
        const double Acerca=Curva(Q,.73,1.18);
        CorteCutaneo(E,0.,1.18+.16*Acerca,Alta);
        for(int32 j=0;j<4;++j)
        {
            const double X=-3.58+2.42*j;
            const double T=Fase(E.T*.21+j*.261);
            if(Q<1.18)Punto(E,V(X+.13*FMath::Sin(12.*T),1.2,-3.49+5.6*T),.124,Ambar,8);
        }
        E.Rotulo(V(-2.35,.81,-3.31),TEXT("Plexo vascular"),-1,-3.46,Rosa);
        E.Rotulo(V(.13,.74,-1.45),TEXT("Glándula ecrina"),1,-1.81,Azul);
        E.Rotulo(V(.15,1.01,2.19),TEXT("Sudor"),-1,2.53,Aire);
        E.Rotulo(Alta>.52?V(2.55,1.31,1.4):V(.09,1.,4.34),Alta>.52?TEXT("Goteo"):TEXT("Evaporación"),1,4.16,Aire);
        E.Dato(TEXT("Entrada"),TEXT("Calor muscular"),Ambar);
        E.Dato(TEXT("Humedad ambiental"),Alta>.52?TEXT("Alta"):TEXT("Moderada"),Azul);
        E.Dato(TEXT("Pérdida por evaporación"),Alta>.52?TEXT("Limitada"):TEXT("Mayor"),Aire);
        return;
    }
    for(int32 Lado:{-1,1})
    {
        const double X=5.07*Lado;
        CorteCutaneo(E,X,1.09,Lado<0?0.:1.);
        E.Rotulo(V(X,.88,2.03),Lado<0?TEXT("Humedad del 23 %"):TEXT("Humedad del 71 %"),Lado,3.43,Aire);
        E.Rotulo(V(X,.82,-2.82),Lado<0?TEXT("Referencia"):TEXT("Temperatura mayor"),Lado,-3.71,Lado<0?Azul:Ambar);
    }
    E.Dato(TEXT("Ensayo a 31 °C"),TEXT("11 corredores"),Blanco);
    E.Dato(TEXT("Ritmo constante"),TEXT("60 minutos"),Aire);
    E.Dato(Q<4.?TEXT("Humedad del 71 %"):TEXT("Sudor · 5 humedades"),Q<4.?TEXT("Mayor carga térmica"):TEXT("p = 0,183"),Ambar);
}

// González-Alonso et al., J Appl Physiol 82 (1997). Los cocientes publicados
// se representan frente al control de ese estudio, no frente al usuario.
// Q = FC · VS. Se deduce la frecuencia relativa a partir de valores redondeados.
static void LatidoConCalor(S& E)
{
    for(int32 Lado:{-1,1})
    {
        const bool Carga=Lado>0;
        const double X=4.97*Lado;
        const double Volumen=Carga?.80:1.;
        const double Salida=Carga?.87:1.;
        const double Velocidad=Salida/Volumen;
        const double U=Fase(E.T*.91*Velocidad);
        const double Sistolico=Curva(U,.06,.34)*(1.-Curva(U,.38,.89));
        E.Tomografia(TEXT("heart"),V(X,-.12,.68+.13*Sistolico),5.84-.41*Volumen*Sistolico,0xC35D57);
        // La franja de abajo representa el volumen expulsado por cada latido.
        // No se atribuye el tamaño de una cavidad a la TC de corazón completo.
        constexpr double Ancho=6.56;
        const V Cero(X-Ancho*.5,.21,-3.72);
        E.Caja(Cero+V(Ancho*.5,0.,0.),V(Ancho*.5,.19,.32),Fondo);
        const double Largo=Ancho*Volumen;
        E.Caja(Cero+V(Largo*.5,.28,0.),V(Largo*.5,.16,.235),Carga?0xDA8A53:0x4E9F9C);
        const V Marca=Cero+V(Largo*Curva(U,.06,.34),.53,0.);
        Linea(E,Marca-V(0.,0.,.419),Marca+V(0.,0.,.419),.075,Blanco,8);
        E.Rotulo(V(X,1.12,2.15),Carga?TEXT("Calor y deshidratación"):TEXT("Control del estudio"),Lado,3.66,Carga?Rosa:Aire);
        E.Rotulo(Cero+V(Largo*.87,.3,0.),Carga?TEXT("80 % por latido"):TEXT("100 % por latido"),Lado,-3.96,Carga?Ambar:Aire);
    }
    E.Dato(TEXT("Ensayo de 1997"),TEXT("Frente al control"),Blanco);
    if(E.Frase==5)
    {
        E.Dato(TEXT("Volumen por latido"),TEXT("−20 %"),Ambar);
        E.Dato(TEXT("Factor combinado"),TEXT("Calor y falta de agua"),Rosa);
    }
    else
    {
        E.Dato(TEXT("Gasto cardíaco"),TEXT("−13 %"),Ambar);
        E.Dato(TEXT("Presión arterial media"),TEXT("−5 %"),Rosa);
    }
}
static void AlarmaTermica(S& E)
{
    CorteCutaneo(E,-5.33,.89,.97);
    E.Tomografia(TEXT("brain"),V(4.31,0.,.15),9.52,0xDEC0A1);
    // El encéfalo es una referencia anatómica. No se colorea una región
    // específica como si el caso de TC hubiera sufrido un golpe de calor.
    E.Rotulo(V(-5.3,.73,1.49),TEXT("Puede seguir sudando"),-1,2.91,Aire);
    E.Rotulo(V(4.46,1.51,1.76),TEXT("Alteración de conciencia"),1,3.74,Ambar);
    E.Dato(TEXT("Riesgo"),TEXT("Golpe de calor"),Ambar);
    E.Dato(TEXT("Signo de alarma"),TEXT("Confusión o desmayo"),Rosa);
    E.Dato(TEXT("Emergencia médica"),TEXT("Pedir ayuda ahora"),Blanco);
}

static void Dibujar(S& E)
{
    const double Q=E.Frase+FMath::Clamp(E.Fase,0.,.999999);
    if(E.Id==TEXT("m_distrofia"))
    {
        if(E.Frase<3)MembranaMuscular(E,Q);
        else if(E.Frase==3)Tincion(E);
        else if(E.Frase<7)Ventilar(E);
        else Medicion(E);
    }
    else if(E.Id==TEXT("n_piel_calor_extremo"))
    {
        if(E.Frase<5)HumedadAmbiente(E,Q);
        else if(E.Frase<7)LatidoConCalor(E);
        else AlarmaTermica(E);
    }
}
}

void AstraFuerzaCalor(FAstraEscena& E)
{
    AstraFuerzaYCalor::Dibujar(E);
}

