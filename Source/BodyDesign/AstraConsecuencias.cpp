#include "AstraEscena.h"

// Comparaciones docentes. Las superficies de TC conservan su procedencia; los
// procesos microscópicos y los chorros son esquemas. No cambian la simulación
// basal ni asignan al sujeto de la TC patología, gravedad, volumen o pronóstico.
namespace AstraConsecuenciaLocal
{
using Escena=FAstraEscena;
using V=FVector;
using Linea=TArray<V>;
constexpr double Pi=3.14159265358979323846,Tau=2.*Pi;
constexpr uint32 Coral=0xFF9484,Marfil=0xFFE3B8,Ambar=0xF8BA64,
    Verde=0x74DBBB,Azul=0x78C1F4,Fucsia=0xE5AEDC,Gris=0xB3BCCF;
double S(double x){return FMath::Sin(x);}
double C(double x){return FMath::Cos(x);}
double Ciclo(double x){return x-FMath::FloorToDouble(x);}
double Inter(double a,double b,double t){return a+(b-a)*t;}
double Paso(double a,double b,double t){return FMath::SmoothStep(a,b,t);}
double Edad(const Escena& e){return e.Frase+e.Fase;}
double Rampa(const Escena& e,double a,double b){return Paso(a,b,Edad(e));}
void Esfera(Escena& e,V pos,double r,uint32 color,int32 n=10)
{
    e.Bola(pos,V(r),color,FRotator::ZeroRotator,n);
}
V Ruta(const Linea& v,double t)
{
    if(v.Num()<2)return v.Num()?v[0]:V::ZeroVector;
    const int32 n=v.Num()-1;
    const double q=FMath::Clamp(t,0.,1.)*n;
    const int32 k=FMath::Min(static_cast<int32>(q),n-1);
    const double u=q-k;
    const V a=v[FMath::Max(0,k-1)],b=v[k],c=v[k+1],d=v[FMath::Min(n,k+2)];
    return b+.5*u*(c-a+u*(2.*a-5.*b+4.*c-d+u*(3.*(b-c)+d-a)));
}
void Tubo(Escena& e,const Linea& v,double r,uint32 tono,int32 n=32,int32 caras=9)
{
    Linea p;
    p.Reserve(n+1);
    for(int32 j=0;j<=n;++j)p.Add(Ruta(v,double(j)/n));
    e.Tubo(p,r,tono,caras);
}
void Anillo(Escena& e,V p,double rx,double rz,double grosor,uint32 tono,int32 n=44)
{
    Linea v;v.Reserve(n+1);
    for(int32 k=0;k<=n;++k)v.Add(p+V(rx*C(Tau*k/n),0.,rz*S(Tau*k/n)));
    e.Tubo(v,grosor,tono,8);
}
void Sangre(Escena& e,const Linea& camino,double t,double radio,int32 cantidad,double sat=.96)
{
    for(int32 i=0;i<cantidad;++i)
    {
        const double a=Ciclo(t+double(i)/cantidad);
        const double r=radio*Paso(0.,.07,FMath::Min(a,1.-a));
        if(r>.01)e.Hematie(Ruta(camino,a),r,sat,FRotator(9.*C(a*13.),8.*S(i+5.*a),69.+13.*S(a*17.+i)));
    }
}
// Pared posterior de una luz curva en sección longitudinal.
void Luz(Escena& e,const Linea& camino,double r,uint32 tono,uint32 labio)
{
    constexpr int32 N=14;
    Linea v,borde1,borde2;TArray<int32> f;
    for(int32 i=0;i<=35;++i)
    {
        const double t=i/35.;
        const V p=Ruta(camino,t),dir=Ruta(camino,t+.001)-Ruta(camino,t-.001);
        const V arriba=V(-dir.Z,0.,dir.X).GetSafeNormal();
        borde1.Add(p+r*arriba);borde2.Add(p-r*arriba);
        for(int32 j=0;j<=N;++j)
        {
            const double a=Pi*j/N;
            v.Add(p+r*(arriba*C(a)-V(0.,S(a),0.)));
            const int32 u=v.Num()-1;
            if(i&&j)f.Append({u-N-2,u-1,u,u-N-2,u,u-N-1});
        }
    }
    e.Malla(v,f,tono);
    e.Tubo(borde1,.12*r,labio,10);e.Tubo(borde2,.12*r,labio,10);
}
void Separador(Escena& e)
{
    e.Tubo({{0.,-.2,-5.23},{0.,-.2,5.46}},.039,0x547583,5);
}

// Bazo. La eliminación de restos nucleares y la defensa frente a bacterias
// encapsuladas se animan por separado. Ningún símbolo representa una frecuencia.
void Frotis(Escena& e)
{
    for(int32 j:{-1,1})
    {
        const V centro(j*4.68,-.54,.12);
        const double radio=4.37;
        e.Bola(centro,{radio,.71,radio},0xE1B5A7,FRotator::ZeroRotator,42);
        Anillo(e,centro+V(0.,.4,.0),radio,radio,.153,0x526C80,72);
        for(int32 k=0;k<19;++k)
        {
            const int32 n=k<7?6:12;
            const double a=Tau*k/n+.33+.09*j,r=k==0?0.:k<7?1.64:3.19;
            const V p=centro+V(r*C(a),1.05+.02*S(a),r*S(a));
            e.Hematie(p,.777,.67,FRotator(8.*S(a),0.,84.+4.*C(a)));
            if(k==0 && j>0)
            {
                const V inclusion=p+V(.26,.36,.34);
                Esfera(e,inclusion,.147,0x63326C,14);
                Anillo(e,inclusion+V(0.,.11,0.),.42,.42,.041,Ambar);
                e.Rotulo(inclusion,TEXT("Resto nuclear"),1,3.96,Ambar);
            }
        }
    }
    e.Rotulo({-4.69,.65,0.},TEXT("Sin inclusión"),-1,3.93,Verde);
    e.Dato(TEXT("Frotis"),TEXT("Recreación"));
    e.Dato(TEXT("Inclusión"),TEXT("Howell-Jolly"),Fucsia);
    e.Dato(TEXT("Alcance"),TEXT("Pista cualitativa"),Ambar);
}
void Macrofago(Escena& e,V p,double recoge)
{
    e.Bola(p,{1.94,1.24,1.43},0x6AAB9C,FRotator::ZeroRotator,23);
    for(int32 k=0;k<13;++k)
    {
        const double ang=Tau*k/13.;
        const V podio(1.63*C(ang),.12*C(3.*ang),1.17*S(ang));
        const double radio=.43+.08*S(e.T*1.7+k);
        e.Bola(p+podio,{radio,radio+.15,radio},0x6EB1A1,FRotator::ZeroRotator,12);
    }
    e.Bola(p+V(.18,1.07,-.23),{.89,.44,.57},0x78618D,FRotator(-19.,0.,0.),18);
    for(int32 j:{-1,1})
    {
        const Linea brazo={p+V(j*1.41,.35,.49),p+V(j*1.66,.39,1.15),
            p+V(j*1.22,.44,1.55+.48*recoge),p+V(j*(.95-.73*recoge),.45,1.87+.61*recoge)};
        Tubo(e,brazo,.265,0x77BBAB,18,10);
        Esfera(e,brazo.Last(),.265,0x77BBAB,12);
    }
}
void Asplenia(Escena& e)
{
    if(e.Frase==0)
    {
        const double gira=Rampa(e,0.,1.);
        e.Anatomia({},{0.,0.,0.},45.-3.*gira,-108.+25.*gira,-4.);
        e.Tomografia(TEXT("spleen"),{0.,0.,.0},10.3,0xA14554);
        e.Rotulo({-.5,.71,.2},TEXT("Bazo"),-1,3.93,Coral);
        e.Dato(TEXT("Anatomía"),TEXT("TC · s0667"));
        e.Dato(TEXT("Asplenia"),TEXT("Física o funcional"),Ambar);
        return;
    }
    if(e.Frase==3 || e.Frase==4){Frotis(e);return;}
    if(e.Frase>=8)
    {
        // Piezas a escalas independientes para ilustrar repercusión orgánica.
        const V izq(-5.3,.08,.28);
        e.Tomografia(TEXT("lung_upper_lobe_left"),izq,8.46,0xD48B7B);
        e.Tomografia(TEXT("lung_lower_lobe_left"),izq+V(17.25,-47.25,-21.75)*(8.46/279.),229.5*8.46/279.,0xB76465);
        e.Tomografia(TEXT("kidney_left"),{5.37,.0,.0},6.82,0xA7564E);
        const Linea tronco={{.1,0.,5.31},{-.26,0.,3.45},{.15,0.,.07},{.04,0.,-4.89}};
        Luz(e,tronco,.69,0x863549,0xD6847B);
        Sangre(e,tronco,e.T*.18,.35,7);
        // Señales aisladas de riesgo. Las dos piezas pertenecen a distintos
        // territorios y no comparten una bifurcación arterial en esta vista.
        const double enfasis=.5-.5*C(2.16*e.T);
        for(int32 j:{-1,1})for(int32 k=0;k<3;++k)
        {
            const V marca((1.45+.47*k)*j,.17,.41);
            const V ala(-.21*j,.0,.0),alto(.0,.0,.31);
            e.Tubo({marca+ala+alto,marca,marca+ala-alto},.054+.019*enfasis,Ambar,7);
        }
        e.Rotulo(izq,TEXT("Pulmón"),-1,4.13,Coral);
        e.Rotulo({5.04,.34,-.23},TEXT("Riñón"),1,3.72,Coral);
        e.Dato(TEXT("Sepsis"),TEXT("Riesgo sistémico"),Coral);
        e.Dato(TEXT("Señales en ámbar"),TEXT("Posible disfunción"),Ambar);
        e.Dato(TEXT("Órganos"),TEXT("Escalas distintas"));
        return;
    }
    Separador(e);
    const bool defensa=e.Frase>=5;
    const double t=Ciclo(e.T*.16);
    for(int32 j:{-1,1})
    {
        const bool pierde=j>0;
        const V centro(4.97*j,.0,.0);
        const Linea via={centro+V(-4.12,.0,2.34),centro+V(-2.04,.0,2.14),
            centro+V(.0,.0,2.06),centro+V(1.49,.0,2.42),centro+V(4.02,.0,2.34)};
        Luz(e,via,1.39,0x753448,0xD68479);
        const double u=pierde?t:FMath::Min(t,.50);
        const double retiro=pierde?.0:Paso(.48,.75,t);
        if(!pierde)Macrofago(e,centro+V(.0,-.21,-1.65),S(Pi*Paso(.24,.85,t)));
        const double aparece=Paso(.0,.09,t)*(1.-Paso(.88,1.,t));
        if(!defensa)
        {
            const V globulo=Ruta(via,t)+V(0.,.17,.18);
            e.Hematie(globulo,1.013*aparece,.78,FRotator(3.,0.,79.));
            const V resto=Ruta(via,u)+V(.18,.76,-.18-3.28*retiro);
            Esfera(e,resto,.214*aparece*(1.-retiro),0x9F63B5,13);
            if(pierde)e.Rotulo(resto,TEXT("Inclusión retenida"),1,4.19,Fucsia);
        }
        else
        {
            const V par=Ruta(via,u)+V(.0,.43,-3.24*retiro);
            const double r=aparece*(1.-retiro);
            if(r>.02)
            {
                for(int32 lado:{-1,1})e.Bola(par+V(.281*lado*r,0.,0.),{.36*r,.44*r,.51*r},0x9182B7,FRotator(9.*lado,0.,0.),15);
                Anillo(e,par+V(.0,.09,.0),.84*r,.76*r,.078*r,Marfil);
                if(!pierde && e.Frase>=6)
                {
                    for(int32 k=0;k<4;++k)
                    {
                        const double a=Tau*k/4.+.64;
                        const V radial(C(a),0.,S(a)),lat(-S(a),.0,C(a));
                        const V q=par+r*radial*1.07;
                        e.Tubo({q,q+r*.39*radial},.052*r,Verde,6);
                        e.Tubo({q+r*(-.28*radial+.16*lat),q,q-r*(.28*radial+.16*lat)},.052*r,Verde,6);
                    }
                }
            }
            if(pierde)e.Rotulo(par,TEXT("Neumococo"),1,4.06,Fucsia);
            else e.Rotulo(centro+V(.11,.59,-1.77),TEXT("Macrófago"),-1,-3.86,Verde);
        }
        if(!pierde)e.Rotulo(centro+V(-1.99,.1,1.14),TEXT("Con filtro esplénico"),-1,4.48,Verde);
    }
    e.Dato(TEXT("Con bazo"),defensa?TEXT("Captura"):TEXT("Filtración"),Verde);
    e.Dato(TEXT("Sin función"),defensa?TEXT("Menor defensa"):TEXT("Puede persistir"),Fucsia);
    e.Dato(TEXT("Vista"),TEXT("Esquema"),Gris);
}


// Vellosidades de duodeno. El corte compara superficie, tránsito cualitativo
// de hierro y capilares. No se estima una tasa de absorción de la altura.
void Vellosidad(Escena& e,double x,double z,double h,double lesion,int32 k)
{
    const V pie(x,.0,z),cima(x,.0,z+h);
    // Corte sagital abierto, con pared posterior y epitelio de altura visible.
    const double r=1.09+.12*lesion;
    const double curva=FMath::Min(h*.42,r);
    Linea borde;
    borde.Reserve(29);
    for(int32 n=0;n<29;++n)
    {
        const double t=n/28.,angulo=Pi*Paso(.28,.72,t);
        const double nivel=FMath::Min(1.,FMath::Min(t,1.-t)/.28);
        const double lomo=(h-curva)*nivel+curva*S(angulo);
        const double inclinacion=.12*S(k*1.24+.9)*lomo/h;
        borde.Add(pie+V(inclinacion-r*C(angulo),.0,lomo));
    }
    Linea v;TArray<int32> indices;
    v.Add(pie+V(.0,-.43,.43*h));
    for(int32 n=0;n<borde.Num();++n)
    {
        v.Add(borde[n]);
        if(n)indices.Append({0,n,n+1});
    }
    indices.Append({0,borde.Num(),1});
    e.Malla(v,indices,lesion>.55?0xA05B53:0xCA8871);
    e.Tubo(borde,.22,lesion>.55?0xDF826A:0xE7AE84,9);
    for(int32 n=1;n<28;++n)
    {
        if(h<3. && n%2==0)continue;
        const V dir=borde[n+1]-borde[n-1];
        const V q=borde[n]+V(.0,.219,.0);
        const FRotator ang(FMath::RadiansToDegrees(FMath::Atan2(dir.Z,dir.X)),.0,.0);
        e.Bola(q,{.065,.061,.12},0x92505A,ang,8);
    }
    // Asa capilar visible detrás del epitelio de la vellosidad.
    const double apex=FMath::Max(.77,h-.64);
    const Linea capilar={pie+V(-.51,.25,-.63),pie+V(-.5,.27,.44*apex),
        pie+V(-.42,.26,apex-.25),pie+V(.0,.26,apex),pie+V(.48,.26,apex-.29),
        pie+V(.55,.26,.46*apex),pie+V(.52,.26,-.6)};
    Tubo(e,capilar,.126,0xB24B50,28,8);
    for(int32 i=0;i<3;++i)
    {
        const V p=Ruta(capilar,Ciclo(e.T*.24+k*.37+i/3.));
        e.Bola(p+V(.0,.08,.0),{.119,.114,.15},0xF1766A,FRotator::ZeroRotator,8);
    }
    if(lesion>.08)
    {
        // Infiltrado ilustrativo, sin conteos histológicos ni clasificación Marsh.
        for(int32 i=0;i<8;++i)
        {
            const double a=Tau*i/8.;
            const V q=pie+V(.72*C(a),.42,(.47+.38*S(2.4*a+k))*h);
            Esfera(e,q,.155*lesion,0xB585B6,9);
            Esfera(e,q+V(.0,.117*lesion,.0),.087*lesion,0x784680,7);
        }
    }
    for(int32 i=0;i<3;++i)
    {
        const double t=Ciclo(.17*e.T+i/3.+k*.27);
        const bool dentro=lesion<.45 || (k==1 && i==1);
        const double radio=.133*Paso(.0,.04,FMath::Min(t,1.-t));
        if(radio<.005)continue;
        const V q=cima+V(.41*S(5.3*t+k+i),.45,Inter(1.49,.25,Paso(.0,.53,t)));
        if(dentro)
        {
            const V flujo=Ruta(capilar,.51+.47*Paso(.71,1.,t))+V(.0,.24,.0);
            Esfera(e,FMath::Lerp(q,flujo,Paso(.5,.71,t)),radio,0xFFCB56,9);
        }
        else Esfera(e,q+V((i-1)*.45,.0,1.29*Paso(.52,1.,t)),radio,0xFFCB56,9);
    }
}
void Mucosa(Escena& e)
{
    const double dano=Rampa(e,2.08,3.81);
    Separador(e);
    for(int32 lado:{-1,1})
    {
        const double mitad=4.95*lado,lesion=lado<0?.0:dano;
        e.Caja({mitad,-.55,-3.68},{4.33,.57,.93},0xB26761);
        const Linea horizontal={{mitad-4.31,.21,-3.4},{mitad-1.34,.21,-3.38},
            {mitad+1.56,.21,-3.41},{mitad+4.31,.21,-3.4}};
        Tubo(e,horizontal,.235,0xA44147);
        Sangre(e,horizontal,e.T*.19,.19,5,.73);
        for(int32 k=0;k<3;++k)
        {
            const double x=mitad+(k-1)*2.82;
            const double alto=Inter(5.62+.34*C(k*2.),1.59+.22*S(k*2.),lesion);
            Vellosidad(e,x,-2.8,alto,lesion,k);
        }
    }
    e.Rotulo({-4.98,.11,2.7},TEXT("Vellosidad"),-1,4.37,Marfil);
    e.Rotulo({-7.72,.12,-3.37},TEXT("Vaso sanguíneo"),-1,-4.06,Coral);
    if(dano>.05)e.Rotulo({4.95,.27,2.68-3.75*dano},TEXT("Lesión de mucosa"),1,3.73,Fucsia);
    if(e.Frase==8)
    {
        e.Dato(TEXT("Sangre"),TEXT("IgA anti-tTG"),Ambar);
        e.Dato(TEXT("Duodeno"),TEXT("Biopsia"),Coral);
        e.Dato(TEXT("Imagen"),TEXT("Esquema"));
    }
    else
    {
        e.Dato(TEXT("En ámbar"),TEXT("Hierro"),Ambar);
        e.Dato(TEXT("Superficie"),dano>.4?TEXT("Disminuida"):TEXT("Conservada"),Marfil);
        e.Dato(TEXT("Flujo"),TEXT("Ilustrativo"),Gris);
    }
}
void Hemoglobina(Escena& e)
{
    Separador(e);
    for(int32 lado:{-1,1})
    {
        const double x=4.9*lado;
        const bool anemia=lado>0;
        const Linea via={{x-4.27,.0,1.78},{x-1.57,.0,1.95},{x+1.42,.0,1.94},{x+4.23,.0,1.78}};
        Luz(e,via,1.74,0x833347,0xCE7770);
        // El color de oxigenación es el mismo a ambos lados. Las áreas
        // pálidas representan menor hemoglobina por eritrocito, no hipoxemia.
        for(int32 j=0;j<5;++j)
        {
            const double t=Ciclo(.107*e.T+j*.2);
            const V p=Ruta(via,t)+V(.0,.12,.51*S(Tau*t*2.));
            const double r=(anemia?.69:.905)*Paso(.0,.08,FMath::Min(t,1.-t));
            if(r<.03)continue;
            e.Hematie(p,r,.97,FRotator(.0,.0,86.));
            if(anemia)e.Bola(p+V(.0,.287*r,.0),{.61*r,.09*r,.61*r},0xECAC9D,FRotator::ZeroRotator,14);
        }
        for(int32 j=0;j<3;++j)
        {
            const double z=-1.59-j*.99;
            const V c(x,-.13,z);
            e.Bola(c,{4.1,.73,.58},j%2?0xA45256:0xB86660,FRotator::ZeroRotator,19);
            for(int32 n=0;n<12;++n)
            {
                const double a=(n-5.5)*.58;
                const double r=.93*FMath::Sqrt(1.-a*a/16.81);
                e.Tubo({c+V(a,.79*r,-.29*r),c+V(a,.79*r,.29*r)},.047,0xDE9581,6);
            }
        }
        // Menos capacidad de transporte por volumen de sangre, sin convertir
        // puntos ni recuentos en consumo o aporte de oxígeno de un paciente.
        if(e.Frase>5)
        {
            const int32 n=anemia?5:9;
            for(int32 k=0;k<n;++k)
            {
                const double t=Ciclo(.27*e.T+k*.382);
                const double r=.102*Paso(.0,.11,FMath::Min(t,1.-t));
                if(r<.005)continue;
                const V q(x+6.21*(double(k)/(n-1)-.5)+.12*C(7.*t+k),.97,Inter(1.45,-1.79,t));
                Esfera(e,q,r,Azul,8);Esfera(e,q+V(1.36*r,.0,.24*r),r,0xA8E3F9,8);
            }
        }
        e.Rotulo({x,.1,1.95},anemia?TEXT("Déficit de hierro"):TEXT("Referencia"),lado,4.1,anemia?Ambar:Verde);
    }
    e.Rotulo({-4.84,.2,-2.91},TEXT("Músculo"),-1,-4.44,Coral);
    e.Dato(TEXT("Comparación"),TEXT("Mismo volumen"));
    e.Dato(TEXT("Anemia"),TEXT("Menor hemoglobina"),Ambar);
    e.Dato(TEXT("Oxígeno"),TEXT("Menor capacidad"),Azul);
}
void Metaanalisis(Escena& e)
{
    // Mahadev y cols., análisis ponderado. No se transforma el porcentaje
    // agregado en un recuento de casos ni se supone que sea riesgo individual.
    auto X=[](double porcentaje){return -8.+3.2*porcentaje;};
    constexpr double inf=2.6,sup=3.9,media=3.2;
    const double a=X(inf),b=X(sup),p=X(media);
    const double q=Rampa(e,9.04,9.79);
    for(int32 i=0;i<=50;++i)
    {
        const double x=X(i*.1),h=i%10==0?.38:i%5==0?.235:.119;
        e.Tubo({{x,.0,-2.44},{x,.0,-2.44+h}},.037,Gris,6);
    }
    e.Tubo({{-8.,.0,-2.44},{8.,.0,-2.44}},.048,0x92A4BF,8);
    for(double x:{a,p,b})
    {
        for(int32 k=0;k<7;++k)
        {
            const V t(x,.0,-2.03+k*.39);
            e.Tubo({t,t+V(.0,.0,.18)},.038,0x758990,6);
        }
    }
    const double iza=Inter(p,a,q),der=Inter(p,b,q);
    if(q>.002)e.Tubo({{iza,.0,.94},{der,.0,.94}},.138,Verde,10);
    for(double x:{iza,der})e.Tubo({{x,.0,.45},{x,.0,1.43}},.071,Verde,8);
    const V centro(p,.21,.94);
    Esfera(e,centro,.337,Ambar,19);
    Anillo(e,centro,.61,.61,.048,Ambar);
    e.Rotulo({-8.,.0,-2.44},TEXT("0 %"),-1,-3.45,Gris);
    e.Rotulo({8.,.0,-2.44},TEXT("5 %"),1,-3.45,Gris);
    e.Rotulo(centro,TEXT("Celiaquía · 3,2 %"),-1,3.28,Ambar);
    e.Rotulo({der,.0,1.43},TEXT("IC 95 % · 2,6–3,9 %"),1,3.28,Verde);
    e.Dato(TEXT("Población"),TEXT("Anemia ferropénica"),Coral);
    e.Dato(TEXT("Estudios"),TEXT("18"));
    e.Dato(TEXT("Personas"),TEXT("2 998"));
}
void Celiaquia(Escena& e)
{
    if(e.Frase==0)
    {
        // Tomografía en coordenadas comunes de s0667. Se preserva escala y orientación.
        const V foco(6.,.0,-11.);
        const double escala=.055;
        e.Anatomia({},{.0,.0,.0},46.,-97.+11.*e.Fase,-5.);
        const V duodeno=(V(-7.5,6.75,-33.)-foco)*escala;
        const V estomago=(V(34.5,16.5,18.75)-foco)*escala;
        e.Tomografia(TEXT("duodenum"),duodeno,109.5*escala,0xDEC277);
        e.Tomografia(TEXT("stomach"),estomago,160.5*escala,0xB3625A);
        e.Rotulo(duodeno+V(-1.5,.22,-.68),TEXT("Duodeno"),-1,-3.57,Ambar);
        e.Rotulo(estomago+V(1.61,.0,.38),TEXT("Estómago"),1,3.59,Coral);
        e.Dato(TEXT("Anatomía"),TEXT("TC · s0667"));
        e.Dato(TEXT("Hierro"),TEXT("Absorción intestinal"),Ambar);
    }
    else if(e.Frase>=9)Metaanalisis(e);
    else if(e.Frase>=5 && e.Frase<=7)Hemoglobina(e);
    else Mucosa(e);
}


// Insuficiencia mitral. Se descompone un ciclo lento en llenado, coaptación,
// fuga y eyección. Es un modelo geométrico independiente de los caudales
// basales Qmi y Qao. El color y los tamaños no cuantifican la insuficiencia.
void Camara(Escena& e,const Linea& perfil,V centro,double grueso,uint32 pared,uint32 fondo)
{
    Linea v,borde;TArray<int32> tri;
    v.Add(centro);
    for(int32 k=0;k<=56;++k)
    {
        const V p=Ruta(perfil,k/56.);
        v.Add(p);borde.Add(p);
        if(k)tri.Append({0,k,k+1});
    }
    tri.Append({0,57,1});
    e.Malla(v,tri,fondo);e.Tubo(borde,grueso,pared,16);
}
void Valva(Escena& e,V base,V borde,double panza,double fondo)
{
    Linea v,filo;TArray<int32> tri;
    const V eje=borde-base,normal=V(-eje.Z,.0,eje.X).GetSafeNormal();
    for(int32 k=0;k<=16;++k)
    {
        const double t=k/16.;
        for(int32 j=0;j<=8;++j)
        {
            const double d=(j-4.)/4.;
            const V p=base+t*eje+V(.0,d*fondo,.07*t*d*d)+normal*(panza*4.*t*(1.-t));
            v.Add(p);
            if(j==8)filo.Add(p);
            if(k&&j)
            {
                const int32 a=v.Num()-1;
                tri.Append({a-10,a,a-9,a-10,a-1,a});
            }
        }
    }
    e.Malla(v,tri,0xD7A47F);e.Tubo(filo,.095,Marfil,9);
}
void Congestion(Escena& e,double s)
{
    const double edema=Rampa(e,8.,8.74);
    const double presion=Rampa(e,7.08,7.85);
    const Linea via={{11.03,-.21,.52},{11.33,-.12,2.76},{9.24,-.05,3.62},{6.32,.13,3.49},{4.71,.18,3.33}};
    Luz(e,via,.58+.16*presion*(.71+.29*s),0x973D50,0xCC736A);
    Sangre(e,via,e.T*.18,.233,7);
    const V centro(9.48,.31,-1.46);
    // Un alvéolo en otra escala con un capilar que drena hacia la vénula.
    Linea vaso;
    for(int32 k=0;k<=58;++k)
    {
        const double a=2.32+4.84*k/58.;
        vaso.Add(centro+V(2.54*C(a),-.33,2.5*S(a)));
    }
    e.Tubo(vaso,.336+.102*presion,0xAC4C51,12);
    Sangre(e,vaso,e.T*.118,.256,9);
    e.Bola(centro+V(.0,-.41,.0),{2.07,.59,2.06},0x492E40,FRotator::ZeroRotator,32);
    Anillo(e,centro,2.10,2.11,.186,0xE49881,60);
    if(edema>.015)
    {
        // El líquido queda limitado por el contorno epitelial. No se
        // representan hematíes dentro del espacio aéreo.
        const double alto=1.99*edema;
        const double z=-1.97+alto;
        const double maxX=FMath::Sqrt(FMath::Max(.0,1.97*1.97-z*z));
        Linea fluido;TArray<int32> caras;
        for(int32 k=0;k<=34;++k)
        {
            const double x=maxX*(k/17.-1.);
            const double inf=-FMath::Sqrt(FMath::Max(.0,1.97*1.97-x*x));
            const double sup=z+.058*S(.37*k+e.T*1.19)*S(Pi*k/34.);
            fluido.Add(centro+V(x,.38,inf));fluido.Add(centro+V(x,.38,sup));
            const int32 a=2*k;
            if(k)caras.Append({a-2,a-1,a,a-1,a+1,a});
        }
        e.Malla(fluido,caras,0x59AECB);
        for(int32 i=0;i<6;++i)
        {
            const double ang=Pi*(1.14+.71*i/5.);
            const double t=Ciclo(e.T*.39+i*.31);
            const V q=centro+V(C(ang)*(2.45-1.13*t),.62,S(ang)*(2.45-1.13*t));
            Esfera(e,q,.116*edema*S(Pi*t),0x9CE3F0,9);
        }
    }
    e.Rotulo(Ruta(via,.52),TEXT("Vena pulmonar"),1,4.82,Coral);
    e.Rotulo(centro+V(.0,.0,-1.31),edema>.09?TEXT("Líquido alveolar"):TEXT("Alvéolo ampliado"),1,-4.34,edema>.09?Azul:Marfil);
}
void Chorro(Escena& e,const Linea& camino,double fuerza,bool color)
{
    const double ajuste=(e.Frase==10?.76+.29*C(Tau*e.Fase):1.);
    if(fuerza<.025)return;
    // La parte estrecha coincide con el paso entre ambas hojas.
    if(!color)
    {
        for(int32 j:{-1,1})
        {
            Linea linea;
            for(int32 i=0;i<=30;++i)
            {
                const double t=i/30.;
                const double amplitud=.217+.59*Paso(.32,1.,t);
                linea.Add(Ruta(camino,t)+V(j*amplitud,.0,.0));
            }
            e.Tubo(linea,.046*fuerza,Ambar,7);
        }
    }
    const int32 n=color?16:5;
    for(int32 j=0;j<n;++j)
    {
        const double off=2.*j/(n-1.)-1.;
        const int32 puntos=color?22:4;
        for(int32 i=0;i<puntos;++i)
        {
            const double t=Ciclo(.69*e.T+double(i)/puntos+.16*j);
            const double amplitud=(.15+.69*Paso(.22,1.,t))*ajuste;
            const double temblor=S(Tau*(i*.69+j*.51+t+.52*e.T));
            const V q=Ruta(camino,t)+V(amplitud*(off+.11*temblor),.47+.021*j,.072*temblor);
            const double r=(color?.118:.086)*fuerza*Paso(.0,.08,FMath::Min(t,1.-t));
            if(r<.004)continue;
            if(color)
            {
                // Patrón de color cualitativo. No es una medición de velocidad.
                const uint32 tono=temblor>.5?0xFF6B47:temblor>.08?0xF3CC51:
                    temblor>-.64?0x418EDB:0x75CED2;
                e.Caja(q,{r,.047,.89*r},tono);
            }
            else Esfera(e,q,r,Ambar,7);
        }
    }
}
double FaseValvular(const Escena& e)
{
    // En la primera demostración, la narración desacelera el cierre para
    // comparar los bordes en contacto y separados sin perder la referencia.
    constexpr double t[]={.02,.42,.535,.593,.767,1.};
    if(e.Frase<0)return .02;
    if(e.Frase<5)return Inter(t[e.Frase],t[e.Frase+1],e.Fase);
    if(e.Frase<9)return e.Fase;
    // Doppler esquemático durante la eyección, para comparar ajustes.
    return .738-.091*C(Tau*e.Fase);
}
void Regurgitacion(Escena& e)
{
    const double f=FaseValvular(e);
    const double m= Paso(.0,.079,f)*(1.-Paso(.406,.516,f));
    const double a= Paso(.55,.61,f)*(1.-Paso(.872,.93,f));
    const double contraccion=1.-Paso(.0,.423,f)+Paso(.531,.933,f);
    const double s=1.-.18*contraccion;
    const double insuficiente=Rampa(e,2.04,2.81);
    const double fuga=insuficiente*Paso(.521,.595,f)*(1.-Paso(.876,.961,f));
    const bool pulmon=e.Frase>=6 && e.Frase<=8;
    const bool color=e.Frase>=9;
    const double vista=Rampa(e,6.,6.42)*(1.-Rampa(e,8.77,9.));
    e.Anatomia({},V(2.66*vista,.0,.0),45.+1.9*vista);
    const Linea vent={{-3.47,.0,1.13},{-3.84*s,.0,-.31},{-2.64*s,.0,-2.44*s},
        {-.06,.0,-4.33*s},{2.42*s,.0,-4.93*s},{4.29*s,.0,-3.66*s},
        {4.75*s,.0,-.45},{4.26,.0,1.14}};
    const Linea atrio={{1.11,.0,1.14},{.67,.0,3.09},{1.68,.0,4.91},{4.15,.0,5.11},
        {5.88,.0,3.51},{5.51,.0,2.24},{4.26,.0,1.14}};
    Camara(e,vent,{.61,-2.48,-1.64*s},.592+.112*contraccion,0xAD514E,0x70263A);
    Camara(e,atrio,{3.09,-1.81,3.46},.247,0xC2756C,0x8B3446);
    for(int32 i:{-1,1})
    {
        Linea fibras;
        for(int32 j=0;j<=56;++j)
            fibras.Add(Ruta(vent,j/56.)+V(.18*i,.575+.116*contraccion,.036*S(j*1.4)));
        e.Tubo(fibras,.054,i>0?0xC76962:0xD67D75,6);
    }
    const Linea aorta={{-2.27,.0,1.12},{-2.62,.0,3.06},{-4.23,.0,4.28},{-6.46,.0,4.29}};
    Luz(e,aorta,1.16,0x933745,0xDA8375);
    Tubo(e,{{-1.13,.0,1.12},{-.23,.0,1.28},{1.12,.0,1.14}},.251,0xD6897B,14);
    for(int32 lado:{-1,1})
    {
        // La fuga se mantiene entre los bordes incluso durante la sístole.
        const V insercion(2.68+1.57*lado,.0,1.14);
        const V borde(2.68+lado*(1.16*m+.334*insuficiente*(1.-m)),.0,.76-1.03*m);
        Valva(e,insercion,borde,.228*lado,.45);
        const V papilar(1.28+2.32*s*lado,.0,-2.35*s);
        e.Bola(papilar,{.367,.36,.72},0xBE665E,FRotator(11.*lado,.0,.0),15);
        for(int32 j=-1;j<=1;++j)
            Tubo(e,{papilar+V(.03*j,.06*j,.38),FMath::Lerp(papilar,borde,.48)+V(.29*lado*m,.26*j,.12),
                 borde+V(.07*lado,.33*j,.02)},.032,0xDDBAA7,12,6);
        const V baseAorta(-2.27+lado*1.16,.0,1.12),extremo(-2.27+lado*.93*a,.0,1.33+.81*a);
        Valva(e,baseAorta,extremo,-.17*lado,.39);
    }
    for(int32 j=0;j<6;++j)
    {
        const double theta=Tau*(.113*e.T+j/6.);
        e.Hematie({3.26+1.67*C(theta),-.11,3.34+1.16*S(theta)},.219,.97,FRotator(.0,.0,57.+25.*S(theta)));
    }
    for(int32 j=0;j<7;++j)
    {
        const double theta=Tau*(-.132*e.T+j/7.);
        e.Hematie({.64+2.02*s*C(theta),.1,-1.43*s+1.56*s*S(theta-.44)},.246,.97,FRotator(5.,.0,63.+21.*C(theta)));
    }
    const Linea llenado={{2.69,.03,3.62},{2.62,.02,1.29},{2.68,.06,-.28},{1.78,.08,-2.83*s},{-.44,.14,-1.92*s}};
    const Linea avance={{1.15,.15,-2.65*s},{-1.39,.14,-.94},{-2.26,.14,1.15},
        {-2.64,.21,2.98},{-4.17,.16,4.18},{-6.45,.04,4.21}};
    const Linea retro={{2.58,.2,-.51},{2.68,.2,.76},{2.73,.17,1.41},{2.94,.14,2.74},{3.48,.12,4.63}};
    if(m>.02)Sangre(e,llenado,e.T*.31,.286*m,7);
    if(a>.02)Sangre(e,avance,e.T*.32,.286*a,8);
    if(fuga>.02)
    {
        if(!color)Sangre(e,retro,.47*e.T,.194*fuga,4);
        Chorro(e,retro,fuga,color);
    }
    if(pulmon)
    {
        Congestion(e,contraccion);
        e.Rotulo({2.04,.0,3.26},TEXT("Aurícula izquierda"),-1,3.4,Coral);
        e.Rotulo({2.66,.0,.84},TEXT("Válvula mitral"),-1,-2.71,Marfil);
    }
    else
    {
        e.Rotulo({-4.63,.0,4.24},TEXT("Aorta"),-1,4.41,Coral);
        e.Rotulo({-.48,.0,-2.51},TEXT("Ventrículo izquierdo"),-1,-3.69,Coral);
        if(fuga>.035)e.Rotulo({2.97,.54,2.87},color?TEXT("Chorro simulado"):TEXT("Flujo de regreso"),1,4.08,color?Azul:Ambar);
        else e.Rotulo({3.19,.0,3.36},TEXT("Aurícula izquierda"),1,4.08,Coral);
        e.Rotulo({2.71,.0,.74-1.06*m},TEXT("Válvula mitral"),1,-1.48,Marfil);
    }
    if(color)
    {
        e.Dato(TEXT("Imagen"),TEXT("Doppler simulado"),Azul);
        e.Dato(TEXT("Fase"),TEXT("Sístole"));
        e.Dato(TEXT("Tamaño"),TEXT("Sin cuantificar"),Ambar);
    }
    else
    {
        e.Dato(TEXT("Fase"),m>.07?TEXT("Llenado"):a>.07?TEXT("Eyección"):f>.93?TEXT("Relajación"):TEXT("Contracción"));
        e.Dato(TEXT("Mitral"),insuficiente>.11?TEXT("Insuficiencia"):TEXT("Referencia"),insuficiente>.11?Ambar:Verde);
        e.Dato(TEXT("Modelo"),pulmon?TEXT("Dos escalas"):TEXT("Ciclo lento"),Gris);
    }
}
} // namespace AstraConsecuenciaLocal

void AstraConsecuencias(FAstraEscena& E)
{
    if(E.Id==TEXT("v_linfa_asplenia"))AstraConsecuenciaLocal::Asplenia(E);
    else if(E.Id==TEXT("v_digestivo_celiaquia"))AstraConsecuenciaLocal::Celiaquia(E);
    else if(E.Id==TEXT("c_regurgitacion"))AstraConsecuenciaLocal::Regurgitacion(E);
}

