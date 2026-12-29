#include "AstraProteinas.h"

// 3 escalas distintas. Cada una conserva su propia unidad y su procedencia.
// 1. Balance neto de CaCO3 en exceso de ácido. No es dinámica molecular.
// 2. Señales didácticas sin procedencia clínica, ligadas a la altura del bolo.
// 3. Resúmenes que sí se midieron en Vela y cols., 2001, PMID 11375942.
// Nunca se atribuye la señal dibujada a las personas estudiadas.
namespace AstraReflujo {
constexpr uint32 Protones=0xFF8B67,Calcio=0x75DDD4,Oxigeno=0xE04B49,Carbono=0x8095AD;
constexpr uint32 Niveles[]={0x8FBFFF,0x71DABC,0xEABA78};
static double Paso(double a,double b,double t){return FMath::SmoothStep(a,b,t);}
static double Centro(int i,bool Descenso){
    const double k=Descenso?i:2-i;
    return .225+.245*k;
}
static double Presencia(double U,double t){
    return Paso(t-.128,t-.023,U)*(1.-Paso(t+.023,t+.128,U));
}
static double Z(double U,bool Descenso){
    double a=(U-.225)/.245;
    return Descenso?5.2-4.6*a:-4.+4.6*a;
}
static FVector Punto(double z){return FVector(.06*FMath::Cos(z*.66),.25*FMath::Sin(z*.51),z);}
static void Enlace(FAstraDibujo& E,const FVector& A,const FVector& B,double r,uint32 c=0xA4B7BF){
    if(FVector::DistSquared(A,B)>.004)E.Tubo({A,B},r,c,10);
}
static void Balance(FAstraProteinas& D,FAstraDibujo& E){
    // Cuatro pares iniciales. Cada una de las tres unidades puede consumir uno.
    // Se sigue C, O, H y Ca por colores. El cloruro es espectador.
    const auto& Id=D.PasoActual().Id;
    const bool Cuenta=Id==TEXT("balance"), Inicio=Id==TEXT("grano");
    const double R=Inicio?0.:Id==TEXT("protones")?Paso(.12,.84,D.Fase)*.4:
        Id==TEXT("productos")?.4+.6*Paso(.03,.75,D.Fase):1.;
    const double Otro=Paso(.43,.91,R);
    const int n=Cuenta?4:1;
    D.Vista={FVector::ZeroVector,FVector(-1.,.07,.13),FVector::UpVector,Cuenta?7.45:6.92};
    for(int i=0;i<n;++i){
        const double Y=Cuenta?(i-1.5)*5.85:0.;
        const double S=Cuenta?.69:1.;
        const bool Ya=Cuenta&&i<D.Carbonatos();
        const bool HayUnidad=!Cuenta||i<3;
        const double Abre=Cuenta?(Ya?1.:0.):Otro;
        const double J=Cuenta?(Ya?1.:0.):Paso(.04,.42,R);
        auto Sitio=[&](const FVector& p){return FVector(0.,Y,0.)+p*S;};
        const FVector Ca=Sitio(FMath::Lerp(FVector(.55,-.41,-2.86),FVector(0.,-3.86,-2.9),Abre));
        const FVector C=Sitio(FMath::Lerp(FVector(0.,0.,-.86),FVector(0.,2.26,1.75),Abre));
        const FVector Agua=Sitio(FMath::Lerp(FVector(.13,0.,.72),FVector(.01,-2.48,2.16),Abre));
        if(HayUnidad){
            E.Bola(Ca,FVector(.94*S),Calcio,FRotator::ZeroRotator,18);
            E.Bola(C,FVector(.61*S),Carbono,FRotator::ZeroRotator,18);
            E.Bola(Agua,FVector(.67*S),Oxigeno,FRotator::ZeroRotator,18);
            if(Abre<.14)Enlace(E,C,Agua,.145*S);
            for(double Sign:{-1.,1.}){
                const FVector O=Sitio(FMath::Lerp(FVector(-.1,Sign*1.48,-1.58),FVector(.02,2.26+Sign*1.38,1.75),Abre));
                E.Bola(O,FVector(.635*S),Oxigeno,FRotator::ZeroRotator,18);
                Enlace(E,C,O,.16*S);
            }
        }
        for(double Sign:{-1.,1.}){
            const FVector Aire=Sitio({-.07,Sign*2.48,3.78+.2*FMath::Cos(D.T*1.4+Sign+i)});
            const FVector H=FMath::Lerp(Aire,Agua+FVector(-.27,.89*Sign,.67)*S,J);
            if(J>.79)Enlace(E,Agua,H,.11*S);
            E.Bola(H,FVector(.405*S),Protones,FRotator::ZeroRotator,15);
            if(!Cuenta&&Abre<.32)D.Notas.Add({H,TEXT("H⁺"),Protones,Sign<0.?-1:1});
        }
        if(!Cuenta){
            D.Notas.Add({Ca,Abre<.5?TEXT("Calcio en el sólido"):TEXT("Ca²⁺ en solución"),Calcio,-1});
            D.Notas.Add({C,Abre<.5?TEXT("Carbonato"):TEXT("Dióxido de carbono"),0xBFDAF0,1});
            if(Abre>.5)D.Notas.Add({Agua,TEXT("Agua"),0xFF9E8A,-1});
        }else if(i==3){
            D.Notas.Add({Sitio({0.,2.48,3.78}),TEXT("H⁺ libre"),Protones,1});
        }
    }
}


static void Sonda3D(FAstraProteinas& D,FAstraDibujo& E){
    const auto& Id=D.PasoActual().Id;
    const bool Baja=Id==TEXT("baja"), Guion=Id==TEXT("cateter")||Id==TEXT("anillos");
    D.Vista={FVector(0.,(D.Lienzo.W/D.Lienzo.H)*4.9,.1),FVector(-1.,-.035,.045),FVector::UpVector,10.2};
    const double r=2.48;
    // Corte longitudinal. Se deja visible la cara posterior del esófago.
    for(int n=0;n<=23;++n){
        double ang=UE_DOUBLE_PI*(n/23.-.5);
        TArray<FVector> Cad;
        for(int j=0;j<=27;++j){
            double h=10.28-j*.65;
            const bool Distal=h<-5.8;
            double an=r+(Distal?.65*(-h-5.8):0.)-.5*Paso(-6.7,-6.,h)*(1.-Paso(-6.,-4.9,h));
            Cad.Add(Punto(h)+FVector(an*FMath::Cos(ang),an*FMath::Sin(ang),0.));
        }
        E.Tubo(Cad,.204,n%3==0?0xAF5954:0x964541,7);
    }
    E.Capa=1;E.Bola({2.,1.93,-9.9},{3.04,5.91,3.33},0xBE624D,FRotator(0.,0.,-16.),22);E.Capa=0;
    TArray<FVector> sonda;
    for(int j=0;j<60;++j)sonda.Add(Punto(10.7-.286*j));
    E.Tubo(sonda,.284,0xD0DEEB,11);
    const double U=D.InstanteSonda();
    for(int i=0;i<3;++i){
        const double h=Z(Centro(i,true),true);
        const double R=Guion?0.:Presencia(U,Centro(i,Baja));
        for(double Sign:{-1.,1.}){
            const double H=h+Sign*.93;
            E.Tubo({Punto(H-.18),Punto(H+.18)},.47+.14*R,Niveles[i],19);
        }
        D.Notas.Add({Punto(h+.93),i==0?TEXT("1   Alto"):i==1?TEXT("2   Medio"):TEXT("3   Bajo"),Niveles[i],-1});
    }
    E.Bola(Punto(-2.21),FVector(.368),0xF7868B,FRotator::ZeroRotator,15);
    if(Guion)D.Notas.Add({Punto(-2.21),TEXT("Sensor de pH"),0xFFA1A2,-1});
    if(!Guion){
        const double h=Z(U,Baja);
        E.Capa=1;
        for(int j=0;j<9;++j){
            const double off=(j-4)*.51;
            const double Radio=.32+1.55*FMath::Sqrt(FMath::Max(0.,1.-FMath::Square(off/2.25)));
            E.Bola(Punto(h+off),{Radio,Radio,.59},Id==TEXT("acido")?0xEF925B:0x6CD8EE,FRotator::ZeroRotator,16);
        }
        E.Capa=0;
    }
}
}
bool FAstraProteinas::Sonda()const{
    const FString& K=PasoActual().Id;
    return Curso==TEXT("bomba")&&(K==TEXT("cateter")||K==TEXT("anillos")||K==TEXT("baja")||K==TEXT("sube")||K==TEXT("acido")||K==TEXT("debil"));
}
bool FAstraProteinas::MedirReflujo()const{
    const FString& K=PasoActual().Id;
    return Curso==TEXT("bomba")&&(Sonda()||K==TEXT("retorno")||K==TEXT("grano")||K==TEXT("protones")||K==TEXT("productos")||K==TEXT("balance")||K==TEXT("comparar"));
}
int FAstraProteinas::Carbonatos()const{
    return Grado>=0.?FMath::Clamp(FMath::RoundToInt(Grado*3.),0,3):FMath::Clamp(FMath::FloorToInt(Fase*5.),0,3);
}
double FAstraProteinas::InstanteSonda()const{
    return Grado>=0.?Grado:FMath::Clamp(.08+1.05*Fase,.08,1.);
}
void FAstraProteinas::ReaccionYMedida(FAstraDibujo& E){
    if(Sonda())AstraReflujo::Sonda3D(*this,E);
    else AstraReflujo::Balance(*this,E);
}
void FAstraProteinas::PanelReflujo(Pinta& P){
    using namespace AstraReflujo;
    const auto& K=PasoActual().Id;
    const auto& L=Lienzo;
    const auto Mensaje=[&](const FString& S){
        P.Parrafo(Panel.X+24,Panel.Y+Panel.H-145.,Panel.W-48.,S,12.,P.Oro,4);
    };
    if(Sonda()){
        const bool Trago=K==TEXT("baja");
        const bool Inicial=K==TEXT("cateter")||K==TEXT("anillos");
        const bool Ac=K==TEXT("acido"),Dos=Ac||K==TEXT("debil");
        const double x=L.X+L.W*.503,W=L.W*.497,H=L.H-60.,y=L.Y;
        P.Caja(x,y,W,H,0x0C1C29,.974f);
        P.Txt(x+22,y+18,TEXT("SEÑALES ILUSTRATIVAS   /   TIEMPO RELATIVO"),11.4,P.Menta,true,W-44.);
        P.Txt(x+22,y+54,Inicial?TEXT("Tres pares de anillos"):Trago?TEXT("Al tragar    ↓"):TEXT("Reflujo líquido    ↑"),17.,P.Blanco,true,W-44.);
        const double U=InstanteSonda();
        const double X=x+76.,B=W-104.,Y=y+135.,Alt=(H-211.)/4.;
        P.Txt(x+22,y+98,TEXT("Impedancia   ·   descenso al pasar líquido conductor"),11.4,P.Gris,false,W-44.);
        const double ZpH=.225+(Trago?5.2+2.21:4.-2.21)*.245/4.6;
        for(int i=0;i<4;++i){
            const bool EsPH=i==3;
            const double y0=Y+i*Alt;
            P.Txt(x+21,y0+4,EsPH?TEXT("pH"):FString::Printf(TEXT("%d"),i+1),14.,EsPH?0xFFA7A0:Niveles[i],true,42.);
            P.Linea2(X,y0+Alt*.21,X+B,y0+Alt*.21,P.Linea);
            P.Linea2(X,y0+Alt*.84,X+B,y0+Alt*.84,P.Linea,1,.52f);
            if(EsPH&&!Dos){
                P.Txt(X+7,y0+Alt*.35,Inicial?TEXT("El sensor mide acidez."):TEXT("Primero observá el orden de las caídas."),11.6,P.Gris,false,B-10.);
                continue;
            }
            const double Medio=EsPH?ZpH:Centro(i,Trago);
            auto valor=[&](double t){
                const double v=EsPH?AstraReflujo::Paso(Medio-.074,Medio+.032,t)*(1.-AstraReflujo::Paso(.76,.99,t))*(Ac?.94:.19):Presencia(t,Medio);
                return y0+Alt*(.21+(Inicial?0.:.585*v));
            };
            double b0=valor(0.);
            for(int j=1;j<=118;++j){
                const double t=j/118.;
                const double b=valor(t);
                P.Linea2(X+B*(j-1)/118.,b0,X+B*t,b,EsPH?0xFFA7A0:Niveles[i],2.3,Inicial?.5f:t<=U?1.f:.23f);
                b0=b;
            }
            if(!Inicial)P.Caja(X+B*U-3.,valor(U)-3.,6.,6.,P.Blanco);
        }
        if(!Inicial)P.Linea2(X+B*U,Y-3.,X+B*U,Y+4.*Alt,P.Blanco,1.,.85f);
        P.Txt(X,Y+4.*Alt+11,TEXT("Inicio"),11.5,P.Gris,false,B*.46);
        P.Txt(X+B*.46,Y+4.*Alt+11,TEXT("Tiempo    →"),11.5,P.Gris,false,B*.54,2);
        P.Txt(x+21,y+H-38,TEXT("Esquema de lectura sin escala clínica"),11,P.Oro,false,W-44.);
        if(Inicial){
            Ficha(P,TEXT("Entre anillos"),TEXT("Impedancia"),TEXT("Sensor rosado"),TEXT("pH local"),K==TEXT("cateter")?
                TEXT("El esófago lleva el alimento al estómago. Mirá por dónde pasa cada señal a lo largo de esa vía."):
                TEXT("La impedancia es la oposición al paso de corriente alterna. El líquido conductor la reduce entre un par de anillos."));
            Mensaje(TEXT("Un equipo real puede tener más canales. Al dibujar tres se aprecia el orden sin perder la orientación."));
        }else{
            Ficha(P,TEXT("Secuencia de las caídas"),Trago?TEXT("1    →    2    →    3"):TEXT("3    →    2    →    1"),
                Dos?TEXT("Cuarto trazo"):TEXT("Sentido del movimiento"),
                Dos?(Ac?TEXT("Mayor caída del pH"):TEXT("Menor caída del pH")):Trago?TEXT("Hacia el estómago"):TEXT("Hacia la garganta"),
                Dos?TEXT("Los sensores responden a variables distintas. Se puede registrar el ascenso de líquido aunque cambie poco la acidez."):
                    TEXT("La línea vertical sigue al líquido. La primera caída indica cuál de los tres niveles atravesó primero."));
            Regular(P,1,TEXT("Instante de lectura"),Num(U*100.,0)+TEXT(" %"),U,TEXT("sonda"));
        }
        return;
    }
    if(MedirReflujo()){
        const bool Compara=K==TEXT("comparar"),Vuelta=K==TEXT("retorno");
        P.Caja(L.X+13,L.Y+14,386.,33.,0x0B1824,.92f);
        P.Txt(L.X+24,L.Y+21,Compara||Vuelta?TEXT("CÉLULA PARIETAL   /   VISTA ESQUEMÁTICA"):TEXT("LUZ GÁSTRICA   /   BALANCE QUÍMICO"),11.,P.Oro,true,358.);
        if(Compara||Vuelta){
            Ficha(P,TEXT("Dónde estamos"),Vuelta?TEXT("La glándula gástrica"):TEXT("Membrana de la célula"),
                TEXT("Qué se modifica"),Vuelta?TEXT("Ácido ya secretado"):TEXT("La secreción de H⁺"),
                Vuelta?TEXT("Arriba está la luz de la glándula. Ahí se mezcla la secreción con el contenido gástrico. La bomba está en la membrana."):
                    TEXT("Si la bomba queda inhibida, entrega menos protones. El ácido que ya salió permanece en el líquido hasta que se neutraliza o se elimina."));
            Mensaje(TEXT("El esquema representa una de muchas bombas. La inhibición del conjunto depende del fármaco y de su exposición."));
            return;
        }
        const bool C=K==TEXT("balance"),Ini=K==TEXT("grano"),Prod=K==TEXT("productos");
        const int Disponible=8-2*Carbonatos();
        const double X=L.CX()-324.,Y=L.Y+L.H-92.;
        P.Caja(X,Y,648.,48.,0x0D1B29,.96f);
        P.Txt(X+8,Y+11,TEXT("CaCO₃   +   2 H⁺          →          Ca²⁺   +   CO₂   +   H₂O"),16.2,P.Blanco,true,632.,1);
        if(C){
            Ficha(P,TEXT("H⁺ consumidos"),FString::Printf(TEXT("2 × %d   =   %d"),Carbonatos(),8-Disponible),
                TEXT("H⁺ que quedan en el dibujo"),FString::Printf(TEXT("8 − %d   =   %d"),8-Disponible,Disponible),
                TEXT("Cada reacción completa consume dos protones. El cloruro permanece en solución y se omite en la ecuación neta."),P.Oro);
            Regular(P,1,TEXT("Unidades que reaccionan"),FString::FromInt(Carbonatos())+TEXT(" / 3"),Carbonatos()/3.,TEXT("moles"),P.Oro);
        }else{
            Ficha(P,TEXT("Lugar de la reacción"),TEXT("Contenido gástrico"),
                Ini?TEXT("Componente de un antiácido"):Prod?TEXT("Productos"):TEXT("Relación por unidad de CaCO₃"),
                Ini?TEXT("Carbonato de calcio"):Prod?TEXT("Ca²⁺, CO₂ y H₂O"):TEXT("2 protones consumidos"),
                Ini?TEXT("Una unidad del sólido aparece ampliada. El calcio es turquesa, el carbono es gris y los tres oxígenos son rojos."):
                Prod?TEXT("Seguí el carbono gris en el CO₂ y los dos hidrógenos naranja en el agua. El ion calcio queda en el líquido."):
                TEXT("Los dos puntos naranja representan protones en el medio acuoso. En realidad esos protones están hidratados."),P.Oro);
            Mensaje(TEXT("La animación resume el balance neto. Se omiten el disolvente, la red del sólido y los pasos intermedios."));
        }
        return;
    }

    const bool N=K==TEXT("episodios"),G=K==TEXT("vela");
    const double A=L.X+48.,B=L.W-96.,Y=L.Y;
    P.Txt(A,Y+24,TEXT("VELA Y COLABORADORES   /   GASTROENTEROLOGY   /   2001"),12.1,P.Menta,true,B);
    P.Txt(A,Y+66,G?TEXT("El mismo grupo en dos visitas"):N?TEXT("Episodios de reflujo en el grupo"):TEXT("Qué proporción se clasificó como ácida"),22.,P.Blanco,true,B);
    const TCHAR* V[]={TEXT("Antes"),TEXT("Después")};
    if(G){
        for(int k=0;k<12;++k){
            const double x=A+13.+k*(B-44.)/12.,y=Y+L.H*.32;
            P.Caja(x,y,21.,38.,0x5FC6B7);
            P.Caja(x+4.,y-21.,13.,13.,0x5FC6B7);
            P.Txt(x-6.,y+47,FString::FromInt(k+1),11.,P.Gris,true,33.,1);
        }
        for(int i=0;i<2;++i){
            const double y=Y+L.H*(.55+.18*i);
            P.Caja(A,y,B,L.H*.139,0x142B3B);
            P.Caja(A,y,4.,L.H*.139,i?P.Oro:P.Menta);
            P.Txt(A+23,y+L.H*.04,V[i],16.,P.Blanco,true,B*.2);
            P.Txt(A+B*.244,y+L.H*.045,i?TEXT("Tras una semana con omeprazol"):TEXT("Sin el tratamiento"),13.,P.Gris,false,B*.48);
            P.Txt(A+B*.73,y+L.H*.042,TEXT("2 h después de comer"),12.8,i?P.Oro:P.Menta,true,B*.25,2);
        }
        Ficha(P,TEXT("Participantes"),TEXT("12 con ardor"),TEXT("Estudio después de comer"),TEXT("Dos visitas por persona"),TEXT("Se registraron a la vez la impedancia y el pH del esófago. Las personas estaban acostadas sobre el lado derecho."));
        Mensaje(TEXT("Los símbolos cuentan personas. No disponemos de los trazos individuales de este estudio."));
    }else{
        const double X=A+127.,W=B-227.,h=L.H*.125;
        const int Top=N?300:100,Pasos=N?6:5;
        const double ybase=Y+L.H*.285;
        for(int j=0;j<=Pasos;++j){
            const double x=X+j*W/Pasos;
            P.Linea2(x,ybase-11.,x,ybase+L.H*.43,P.Linea);
            P.Txt(x-31.,ybase+L.H*.46,FString::FromInt(j*Top/Pasos)+(N?TEXT(""):TEXT(" %")),12.,P.Gris,false,62.,1);
        }
        for(int i=0;i<2;++i){
            const double y=ybase+i*L.H*.25;
            const int val=N?(i?261:217):(i?3:45);
            const double longi=W*val/Top;
            const uint32 color=i?P.Oro:P.Menta;
            P.Txt(A,y+h*.5-13.,V[i],15.,P.Blanco,true,112.);
            P.Caja(X,y,longi,h,color);
            P.Txt(X+longi+11.,y+h*.5-14.,FString::FromInt(val)+(N?TEXT(""):TEXT(" %")),17.,color,true,90.);
        }
        P.Txt(A,Y+L.H*.863,N?TEXT("Cada persona puede aportar varios episodios."):TEXT("El porcentaje se refiere a episodios de reflujo, no a personas."),13.8,P.Blanco,false,B);
        P.Txt(A,Y+L.H*.93,TEXT("Resumen publicado    ·    PMID 11375942    ·    Dos horas de observación por visita"),11.4,P.Gris,false,B);
        Ficha(P,N?TEXT("Total en cada visita"):TEXT("Proporción de episodios ácidos"),
            N?TEXT("217 y 261 episodios"):TEXT("45 %    →    3 %"),N?TEXT("Contraste informado"):TEXT("Cambio absoluto"),
            N?TEXT("p > 0,05"):TEXT("−42 puntos porcentuales"),
            N?TEXT("No hubo una diferencia estadísticamente significativa en el recuento. El estudio tampoco demuestra que las dos cifras sean equivalentes."):
            TEXT("Los autores informaron p = 0,02 para el cambio en la proporción ácida. El número de episodios y su acidez son medidas distintas."));
        Mensaje(K==TEXT("limite")?TEXT("Para evaluar el alivio interesa registrar síntomas y su relación temporal con el reflujo."):TEXT("Estudio pequeño después de comer. El resultado describe al grupo observado en esas condiciones."));
    }
}