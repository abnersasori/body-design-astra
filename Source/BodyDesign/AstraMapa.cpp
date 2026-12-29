#include "AstraMapa.h"
#include "AstraPantalla.h"

// Una misma curva reversible asigna la frase del recorrido y la escala de
// navegación. Las regiones microscópicas son representativas. No se utilizan
// coordenadas geográficas ni se registran entre sí estudios de otras personas.
void FAstraMapa::Iniciar(FAstraAtlas& A){
    *this=FAstraMapa();
    const auto& C=A.Cap();
    if(C.Via.Num()>=2 && C.Inicio.Num()>=C.Via.Num()){
        N=C.Via.Num()-1;TBase=C.Inicio[N];
    }
}
void FAstraMapa::Avanzar(FAstraAtlas& A,double dt){
    if(!Disponible())return;
    const auto& C=A.Cap();const auto& V=C.Via;
    if(Destino>=0.){
        // La rueda elige una profundidad y la cámara cruza los niveles que la separan.
        // Un salto de tres niveles tarda cerca de 2,25 s con independencia
        // de la frecuencia del monitor. La cola desacelera antes del destino.
        double L=FMath::Min(1.-FMath::Exp(-10.4*dt),dt*1.72/FMath::Max(.001,FMath::Abs(Destino-Actual)));
        Actual=FMath::Lerp(Actual,Destino,L);
        if(FMath::Abs(Actual-Destino)<.001)Actual=Destino;
        if(Actual>=4.99999)A.Tiempo=TBase+.015;
        else{
            int32 j=0;while(j<N-1&&Actual>=V[j+1])++j;
            double u=FMath::Clamp((Actual-V[j])/FMath::Max(.001,V[j+1]-V[j]),0.,1.);
            A.Tiempo=FMath::Lerp(C.Inicio[j],C.Inicio[j+1],u);
        }
    }else{
        int32 j=0;while(j<N&&A.Tiempo>=C.Inicio[j+1])++j;
        Actual=5.;
        if(j<N){
            double x=FMath::Clamp((A.Tiempo-C.Inicio[j])/(C.Inicio[j+1]-C.Inicio[j]),0.,1.);
            // Combinación lineal y cúbica para no frenar por completo entre frases.
            const double u=.60*x+.40*x*x*(3.-2.*x);
            Actual=FMath::Lerp(V[j],V[j+1],u);
        }
    }
    Guiado=A.Tiempo<TBase-.001;
    EsFoto=!Guiado&&C.Id==TEXT("p_micro");
}
void FAstraMapa::Soltar(FAstraAtlas& A,bool Reubicar){
    if(Destino<0.)return;
    if(Reubicar){
        int32 j=0;while(j<N&&Actual>=A.Cap().Via[j+1]-.002)++j;
        A.Tiempo=A.Cap().Inicio[j]+.001;
    }
    Destino=-1.;A.DistActual=0.;A.PararVoz();
}
bool FAstraMapa::Solicitar(FAstraAtlas& A,double Nivel){
    if(!Disponible()||A.Panel.Len())return false;
    A.PararVoz();A.Pausa=true;Destino=FMath::Clamp(Nivel,0.,5.);
    A.Giro=0.;A.Elevacion=0.;A.Zoom=1.;A.MoverFoto=FVector2D::ZeroVector;
    return true;
}
bool FAstraMapa::Rueda(FAstraAtlas& A,double Delta){
    if(!Disponible()||A.Panel.Len())return false;
    const double N0=Destino>=0.?Destino:Actual;
    if(Delta>0.&&N0>=4.999)return false;
    if(Delta<0.&&A.Zoom>1.01)return false;
    return Solicitar(A,N0+.36*Delta);
}
bool FAstraMapa::Mando(FAstraAtlas& A,const FString& Orden,double Frac){
    if(Orden.StartsWith(TEXT("via.vuelta."))&&A.Cap().Id==TEXT("m_paso")){
        int s=FMath::Clamp(FCString::Atoi(*Orden.Mid(11)),0,5);
        static const double u[]={13.12,14.13,14.62,15.11,15.30,15.69};
        double f=u[s];int i=N+9+int(f);
        const auto& c=A.Cap();
        if(c.Inicio.IsValidIndex(i)){
            Soltar(A,false);
            A.MoverTiempo(FMath::Lerp(c.Inicio[i],c.Inicio.IsValidIndex(i+1)?c.Inicio[i+1]:c.Duracion,f-int(f)));
        }
        return true;
    }
    if(Orden==TEXT("via.barra"))return Solicitar(A,Frac*5.);
    if(Orden.StartsWith(TEXT("via.n")))return Solicitar(A,FCString::Atod(*Orden.Mid(5)));
    if(Orden==TEXT("via.origen")){
        const FString& Id=A.Cap().Id;
        FString K=Id.StartsWith(TEXT("p_"))?TEXT("p_micro"):Id.StartsWith(TEXT("r_"))?TEXT("r_barrera"):Id.StartsWith(TEXT("c_"))||Id.StartsWith(TEXT("eco_"))?TEXT("c_calcio"):TEXT("m_paso");
        if(int32* j=A.Indice.Find(K))A.Ver(*j);
        return true;
    }
    if(Orden==TEXT("pulsa")||Orden==TEXT("posfrase")||Orden==TEXT("prevfrase"))Soltar(A,false);
    if(Orden==TEXT("pausa")&&A.Pausa)Soltar(A,true);
    return false;
}
bool FAstraMapa::Dibujar(FAstraAtlas& A){
    auto& E=A.E;
    if(E.Id==TEXT("k_glut")||E.Id==TEXT("k_pliegue")){AstraProteina(A);return true;}
    if(!Disponible())return false;
    const FString Id=E.Id;
    const double t=E.T,u=E.U,f=E.Fase;const int32 j=E.Frase;
    const bool Musculo=Id==TEXT("m_paso"),Corazon=Id==TEXT("c_calcio"),Rinon=Id==TEXT("r_barrera");
    bool Consumido=true;
    if(Guiado){
        if(Musculo)AstraViaMusculo(E,Actual);
        else if(Corazon)AstraViaCardio(A,Actual);
        else if(Rinon)AstraViaRenal(A,Actual);
        else AstraViaPulmon(A,Actual);
    }else if(Musculo||Rinon||Corazon){
        const auto& C=A.Cap();
        const double Tfin=Musculo&&C.Inicio.IsValidIndex(N+9)?C.Inicio[N+9]:C.Duracion;
        E.T=FMath::Max(0.,t-TBase);E.U=FMath::Clamp(E.T/FMath::Max(.1,Tfin-TBase),0.,1.);E.Frase=FMath::Max(0,j-N);
        if(Musculo){
            if(E.Frase<9){
                AstraMusculo(E);
                // Entrar por el costado del vaso. Giro e inclinación orbital
                // en vez de ampliar un recorte del plano.
                const double Q=E.Frase+E.Fase;
                const double ang=FMath::Sin(UE_DOUBLE_PI*FMath::Clamp(Q/9.,0.,1.));
                const double cerca=FMath::SmoothStep(.35,2.8,Q)*(1.-FMath::SmoothStep(6.,8.92,Q));
                E.Camara(FVector(.45*FMath::Sin(Q)*ang,0.,.32*FMath::Cos(Q)*ang),42.-4.4*cerca,-90.+ang*19.*FMath::Cos(.60*Q),ang*(6.+9.*FMath::Sin(.96*Q)));
            }else AstraNutrientes(A,E.Frase-9.+E.Fase);
        }else if(Corazon)AstraCardio(E);else A.Renal();
    }else Consumido=false;
    E.Id=Id;E.Frase=j;E.T=t;E.U=u;E.Fase=f;
    return Consumido;
}

namespace AstraPosicion {
// Esquema corporal de referencia. Los puntos se refieren al lado del sujeto,
// no al lado del espectador. Se mantiene orientado durante las órbitas.
static void Localizar(FAstraPintor& P,int32 Ruta,double X,double Y,double Esc,double Pulso){
    auto lin=[&](double a,double b,double c,double d,double g,uint32 tinta,float op=1.f){
        P.Linea2(X+a*Esc,Y+b*Esc,X+c*Esc,Y+d*Esc,tinta,g*Esc,op);
    };
    auto aro=[&](double a,double b,double r,uint32 tinta,double g,float op=1.f){
        TArray<FVector2D> v;v.Reserve(33);
        for(int32 i=0;i<=32;i++){
            double t=i*UE_DOUBLE_PI/16.;v.Emplace((X+(a+r*FMath::Cos(t))*Esc)*P.S,(Y+(b+r*FMath::Sin(t))*Esc)*P.S);
        }
        FSlateDrawElement::MakeLines(P.L,++P.Z,P.G.ToPaintGeometry(),v,ESlateDrawEffect::None,AstraColor(tinta,op),true,float(g*P.S*Esc));
    };
    constexpr uint32 Cu=0x8AA5B4,Ce=0x58778B;
    for(int i:{-1,1}){
        lin(1*i,19,13*i,24,6.,Cu);
        lin(13*i,23,17*i,39,5.,Cu);lin(17*i,38,22*i,52,4.,Cu);
        lin(22*i,51,22*i,56,3.7,Cu);
        lin(5.5*i,49,6.4*i,73,9.,Cu);
        lin(6.4*i,71,6.6*i,81,6.,Cu);
        lin(6.6*i,77,6.6*i,88,7.,Cu);
        lin(6.6*i,86,6.3*i,100,4.5,Cu);
        lin(6.4*i,99,9*i,102,5.,Cu);
        lin(4.3*i,22,5*i,35,12.,Cu);
        lin(4.9*i,33,3.8*i,45,8.,Cu);
        lin(4*i,42,5*i,53,11.,Cu);
    }
    lin(0,12,0,22,6,Cu);lin(0,21,0,53,8.,Cu);
    lin(0,3,0,14,10.,Cu);aro(0,8.4,5.5,Cu,2.);
    lin(0,21,0,51,1.2,Ce);
    const double x=Ruta==0?-5.1:Ruta==1?2.3:Ruta==2?-6.6:5.4;
    const double y=Ruta==0?26.:Ruta==1?30.:Ruta==2?83.:39.;
    lin(x,y-4,x,y+4,6.,0xEE8466);
    aro(x,y,7.6,0xFDD584,1.8);
    aro(x,y,9.7+2.*Pulso,0xFDD584,1.3,float(.8-.46*Pulso));
}
}
void FAstraMapa::Pintar(FAstraPintor& P,double Iz,double Arr,double An,double Ab){
    auto& A=P.A;
    if(!Disponible()||!A.Panel.IsEmpty()||(!A.VerCapas&&!A.VistaLimpia))return;
    const bool Cine=A.VistaLimpia;
    const auto& ID=A.Cap().Id;
    int r=ID==TEXT("p_micro")?0:ID==TEXT("c_calcio")?1:ID==TEXT("m_paso")?2:3;
    const TCHAR* const Rutas[][6]={
        {TEXT("Tórax"),TEXT("Pulmón D"),TEXT("Lóbulo"),TEXT("Bronquiolo"),TEXT("Alvéolos"),TEXT("Tabique")},
        {TEXT("Tórax"),TEXT("Corazón"),TEXT("Aurícula"),TEXT("Ventrículo"),TEXT("Miocardio"),TEXT("Miocito")},
        {TEXT("Cuerpo"),TEXT("Pierna izq."),TEXT("Sóleo"),TEXT("Fascículo"),TEXT("Fibra"),TEXT("Capilar")},
        {TEXT("Abdomen"),TEXT("Riñón izq."),TEXT("Corteza"),TEXT("Nefrona"),TEXT("Glomérulo"),TEXT("Barrera")},
        {TEXT("Capilar"),TEXT("Vénula"),TEXT("Venas"),TEXT("Cava inf."),TEXT("Corazón D"),TEXT("Pulmón D")}};
    double Nivel=Actual;
    const double ruta=A.E.Frase+A.E.Fase-N-9.;
    const bool retorno=r==2&&ruta>=13.;
    if(retorno){
        const double tiempos[]={13.98,14.23,14.68,15.135,15.34,15.60};
        Nivel=0.;
        for(int i=0;i<5;i++)Nivel+=FMath::SmoothStep(tiempos[i],tiempos[i+1],ruta);
    }
    int32 J=FMath::Clamp(FMath::RoundToInt32(Nivel),0,5);
    const double W0=Cine?FMath::Min(710.,An-910.):FMath::Min(709.,An-240.);
    const double x=Cine?P.W-W0-274.:Iz+(An-W0)*.5;
    const double y=Cine?27.:Arr+50.;
    const double paso=W0/6.;
    P.Caja(x,y,W0,53,P.Fondo,.92f);
    for(int32 i=0;i<6;i++){
        double pos=x+i*paso;
        if(i==J)P.Caja(pos,y,paso,36,0x173935);
        P.Txt(pos+3,y+8,Rutas[retorno?4:r][i],11,i==J?P.Menta:i<J?P.Blanco:P.Tenue,i==J,paso-7,1);
        if(!Cine)P.Hit(pos,y,paso,32,FString(retorno?TEXT("via.vuelta."):TEXT("via.n"))+FString::FromInt(i));
    }
    P.Caja(x+paso*.5,y+42,5.*paso,2,P.Linea);
    P.Caja(x+paso*.5,y+42,Nivel*paso,2,P.Menta);
    for(int32 i=0;i<6;i++)P.Caja(x+paso*(.5+i)-1.7,y+40.5,3.4,5,i<=J?P.Menta:P.Tenue);
    P.Caja(x+paso*(.5+Nivel)-3.,y+37.,6.,11.,P.Menta);
    if(!Cine&&!retorno)P.Hit(x+paso*.5,y+33,5.*paso,24,TEXT("via.barra"));
    const double ax=Iz+23.,ay=Cine?Ab-180.:Ab-155.;
    P.Caja(ax,ay,86,136,P.Fondo,.91f);
    const int pos=retorno&&ruta>15.136?(ruta<15.445?1:0):r;
    AstraPosicion::Localizar(P,pos,ax+43.,ay+8,1.,.5+.5*FMath::Sin(A.Tiempo*3.2));
    P.Txt(ax+4,ay+114,pos==2?TEXT("POSTERIOR"):TEXT("FRONTAL"),8.8,P.Gris,true,78.,1);
    if(!Cine)P.Hit(ax,ay,86,136,TEXT("via.n0"));
    if(Guiado){
        const bool Aproximada=Nivel>(r==2?2.12:r==0?1.8:r==1?1.45:1.58);
        const TCHAR* Lic=Aproximada?TEXT("Ampliación ilustrativa"):r==2?TEXT("Atlas   ·   BodyParts3D"):TEXT("TC   ·   s0667");
        P.Caja(Iz+122,Ab-59,219,32,P.Fondo,.94f);
        P.Txt(Iz+135,Ab-53,Lic,11,Aproximada?P.Oro:P.Menta,true,193);
    }
}
