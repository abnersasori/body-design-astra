#include "AstraMesaAire.h"
#include "AstraRedAerea.h"
#include "AstraPantalla.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformTime.h"

struct FAstraAire {
    struct FRegistro {
        TArray<FVector2D> PQ;
        double picoP=-1000.,picoI=-1000.,picoE=1000.,alto=-1000.;
        double Duracion()const{return FMath::Max(0,PQ.Num()-1)*.01;}
    };
    FRegistro Ciclo[4];
    AstraRed::FCiclo Banco;
    bool Leido=false,Valido=false,Sim=false,Superponer=true,EnPausa=false,Lento=false;
    int32 Caso=3;
    double T=0.,Reloj=0.,Copiado=-1.;
    void Cargar(){
        if(Leido)return;
        Leido=true;
        TArray<uint8> Bits;
        if(!FFileHelper::LoadFileToArray(Bits,*AstraDatos::Ruta(TEXT("aire.astra")))||Bits.Num()!=12984||FMemory::Memcmp(Bits.GetData(),"ASTPRQ10",8)!=0)return;
        int32 Off=8;
        const int32 Cant[]={390,216,571,443};
        for(int32 k=0;k<4;k++){
            int32 N=0;FMemory::Memcpy(&N,Bits.GetData()+Off,4);Off+=4;
            if(N!=Cant[k])return;
            auto& C=Ciclo[k];C.PQ.Reserve(N);
            for(int32 j=0;j<N;j++,Off+=8){
                float P,Q;FMemory::Memcpy(&P,Bits.GetData()+Off,4);
                FMemory::Memcpy(&Q,Bits.GetData()+Off+4,4);
                if(!FMath::IsFinite(P)||!FMath::IsFinite(Q)||P< -10||P>25||Q< -1.5||Q>1.5)return;
                C.PQ.Emplace(P,Q);C.picoP=FMath::Max(C.picoP,double(P));
                C.picoI=FMath::Max(C.picoI,double(Q));C.picoE=FMath::Min(C.picoE,double(Q));
            }
        }
        Valido=Off==Bits.Num();
    }
    double Fin()const{return Sim?Banco.par.periodo():Ciclo[Caso].Duracion();}
    void Iniciar(double Fijo){Reloj=Fijo>=0.?Fijo:FPlatformTime::Seconds();T=0.;EnPausa=false;}
    void Actualizar(double Fijo){
        const double Ahora=Fijo>=0.?Fijo:FPlatformTime::Seconds();
        if(!EnPausa&&Fin()>0.)T=FMath::Fmod(T+FMath::Clamp(Ahora-Reloj,0.,.22)*(Lento?.25:1.),Fin());
        Reloj=Ahora;
    }
};
namespace AstraMesaAire {
using FPaleta=FAstraPintor;
using Punto=FVector2D;
using Lista=TArray<Punto>;
static constexpr uint32 Azul=0x83CCF4,Verde=0x76E2C8,Mostaza=0xFFB07E,Papel=0x0D1C2A,Eje=0x283E4F,Rosado=0xF38680,Blanco=0xEEF4FA,Gris=0xA3BACE;
static FString Dec(double V,int32 Dig=2){
    FString R=Dig==0?FString::Printf(TEXT("%.0f"),V):Dig==1?FString::Printf(TEXT("%.1f"),V):Dig==2?FString::Printf(TEXT("%.2f"),V):FString::Printf(TEXT("%.3f"),V);
    return R.Replace(TEXT("."),TEXT(","));
}
static void Lineal(FPaleta& P,Lista& Pts,uint32 Color,double An=2.,float Op=1.f){
    if(Pts.Num()<2)return;
    for(Punto& V:Pts)V*=P.S;
    FSlateDrawElement::MakeLines(P.L,++P.Z,P.G.ToPaintGeometry(),Pts,ESlateDrawEffect::None,AstraColor(Color,Op),true,float(An*P.S));
}
static void Anillo(FPaleta& P,double x,double y,double R,uint32 Color,double An=1.6,float Op=1.f,double a=0.,double b=1.){
    Lista C;int32 n=R>14?56:21;C.Reserve(n+1);
    for(int32 i=0;i<=n;i++){
        const double t=(a+(b-a)*double(i)/n)*AstraRed::Circulo;
        C.Emplace(x+R*FMath::Cos(t),y+R*FMath::Sin(t));
    }
    Lineal(P,C,Color,An,Op);
}
static void Marca(FPaleta& P,double x,double y,uint32 Color,double R=4.){
    P.Linea2(x-R*.5,y,x+R*.5,y,Color,R,1.f);Anillo(P,x,y,R,Color,1.7);
}
static void Dato(FPaleta& P,double X,double Y,double W,const FString& titulo,const FString& valor,uint32 color){
    P.Caja(X,Y,W,75,0x112435);
    P.Txt(X+16,Y+10,titulo,10.5,Gris,false,W-31);
    P.Txt(X+16,Y+31,valor,17,color,true,W-31);
}
static void Desliza(FPaleta& P,double x,double y,double w,const FString& nom,const FString& valor,const FString& codigo,double frac){
    P.Txt(x,y,nom,11,Gris,false,w*.62);
    P.Txt(x+w*.63,y,valor,12,Blanco,true,w*.37,2);
    P.Caja(x,y+36,w,3,Eje);P.Caja(x,y+36,w*frac,3,Verde);P.Caja(x+w*frac-4,y+29,8,17,Verde);
    P.Hit(x,y+19,w,37,codigo);
}
void Abrir(FAstraAtlas& A,bool Modelo){
    if(!A.LupaAire)A.LupaAire=MakeShared<FAstraAire>();
    auto& S=*A.LupaAire;
    S.Cargar();S.Sim=Modelo;S.Banco.resolver();S.Iniciar(A.RelojMesa);
}
bool Verificar(FAstraAtlas& A){
    if(!A.LupaAire)return false;auto& S=*A.LupaAire;
    return S.Valido&&FMath::Abs(S.Ciclo[3].picoP-22.389)<.002&&S.Ciclo[3].PQ.Num()==443&&
        S.Banco.errorCierre<1.e-9&&S.Banco.volumenCorriente>.1;
}
bool Tocar(FAstraAtlas& A,const FString& Cod,double Frac){
    if(A.Panel!=TEXT("lupa_aire")||!Cod.StartsWith(TEXT("aire."))||!A.LupaAire)return false;
    auto& S=*A.LupaAire;const FString C=Cod.Mid(5);
    if(C==TEXT("fisica")||C==TEXT("registro")){S.Sim=C==TEXT("fisica");S.Iniciar(A.RelojMesa);}
    else if(C==TEXT("pausa"))S.EnPausa=!S.EnPausa;
    else if(C==TEXT("velocidad"))S.Lento=!S.Lento;
    else if(C==TEXT("control"))S.Superponer=!S.Superponer;
    else if(C==TEXT("indice")){S.T=S.Fin()*FMath::Clamp(Frac,0.,1.);S.EnPausa=true;}
    else if(C==TEXT("mas")||C==TEXT("menos")){
        S.T=FMath::Clamp(S.T+(C==TEXT("mas")?.01:-.01),0.,S.Fin());S.EnPausa=true;
    }
    else if(C==TEXT("cita")){
        const TCHAR* URL=S.Sim?TEXT("https://doi.org/10.1186/s12938-026-01537-2"):TEXT("https://doi.org/10.13026/xczc-3662");
        FPlatformApplicationMisc::ClipboardCopy(URL);S.Copiado=FPlatformTime::Seconds();
    }
    else if(C.StartsWith(TEXT("caso"))){S.Caso=FMath::Clamp(FCString::Atoi(*C.Mid(4)),0,3);S.Iniciar(A.RelojMesa);}
    else{
        double fase=S.Fin()>0?S.T/S.Fin():0.;auto& b=S.Banco.par;
        if(C==TEXT("parejo"))b={1.,1.,12.};
        else if(C==TEXT("estrecho"))b={.55,1.,12.};
        else if(C==TEXT("rigido"))b={1.,.45,12.};
        else if(C==TEXT("radio"))b.radioB=.45+.55*Frac;
        else if(C==TEXT("cedencia"))b.cedenciaB=.4+.6*Frac;
        else if(C==TEXT("frecuencia"))b.frecuencia=FMath::RoundToDouble(12.+12.*Frac);
        else return false;
        S.Banco.resolver();S.T=fase*S.Fin();
    }
    return true;
}
struct FPlot {
    double X,Y,W,H,MinX,MaxX,MinY,MaxY;
    double x(double q)const{return X+W*(q-MinX)/(MaxX-MinX);}
    double y(double q)const{return Y+H-H*(q-MinY)/(MaxY-MinY);}
    void Base(FPaleta& P,const FString& Nombre,const FString& EjeX,int32 NX=5,int32 NY=4,int32 DX=0,int32 DY=1)const{
        P.Txt(X-7,Y-36,Nombre,13,Blanco,true,W*.84);
        P.Txt(X+W*.84,Y-33,EjeX,10,Gris,false,W*.16,2);
        for(int32 i=0;i<=NX;++i){
            const double T=MinX+(MaxX-MinX)*i/NX;
            P.Linea2(x(T),Y,x(T),Y+H,FMath::Abs(T)<.00001?0x537687:Eje,1.);
            P.Txt(x(T)-25,Y+H+9,Dec(T,DX),10,Gris,false,50,1);
        }
        for(int32 i=0;i<=NY;++i){
            const double T=MinY+(MaxY-MinY)*i/NY;
            P.Linea2(X,y(T),X+W,y(T),FMath::Abs(T)<.00001?0x537687:Eje,FMath::Abs(T)<.00001?1.8:1.);
            P.Txt(X-56,y(T)-8,Dec(T,DY),10,Gris,false,41,2);
        }
    }
    void Aguja(FPaleta& P,double t)const{P.Linea2(x(t),Y,x(t),Y+H,Blanco,1.5,.7f);}
};
static void Registro(FPaleta& P,FAstraAire& S){
    const double W=P.W,H=P.H;
    if(!S.Valido){P.Txt(45,240,TEXT("No se pudo leer el registro de presión y flujo."),18,Rosado,true);return;}
    P.Txt(32,175,TEXT("CASO 01    /    DISPOSITIVO EXTERNO"),10,Gris,true,290);
    const TCHAR* Etiquetas[]={TEXT("Sin carga"),TEXT("200 ml"),TEXT("250 ml"),TEXT("300 ml")};
    for(int32 i=0;i<4;i++)P.Boton(332+i*119,162,109,40,Etiquetas[i],TEXT("aire.caso")+FString::FromInt(i),S.Caso==i);
    if(S.Caso>0)P.Boton(828,162,185,40,TEXT("Comparar sin carga"),TEXT("aire.control"),S.Superponer,11);
    P.Txt(W-435,175,TEXT("SEÑAL MEDIDA    /    100 MUESTRAS POR SEGUNDO"),10,Verde,true,403,2);
    const auto& V=S.Ciclo[S.Caso];
    int32 idx=FMath::Clamp(FMath::RoundToInt32(S.T*100.),0,V.PQ.Num()-1);
    const auto pt=V.PQ[idx];
    const double Av=(W-62.)/5.;
    Dato(P,31,220,Av-7,TEXT("Instante del ciclo"),Dec(idx/100.)+TEXT(" s   /   ")+Dec(V.Duracion())+TEXT(" s"),Blanco);
    Dato(P,31+Av,220,Av-7,TEXT("Presión del sensor"),Dec(pt.X)+TEXT(" cmH₂O"),Azul);
    Dato(P,31+Av*2,220,Av-7,TEXT("Flujo en la boca"),Dec(pt.Y,3)+TEXT(" L/s"),Verde);
    Dato(P,31+Av*3,220,Av-7,TEXT("Presión máxima registrada"),Dec(V.picoP)+TEXT(" cmH₂O"),Mostaza);
    Dato(P,31+Av*4,220,Av,TEXT("Flujo espiratorio máximo en valor absoluto"),Dec(-V.picoE,3)+TEXT(" L/s"),Blanco);
    const double B=H-220.,C=310.,semi=(B-C-13.)*.5,Wa=(W-75.)*.52;
    const double xb=44+Wa,wb=W-31-xb;
    P.Caja(31,C,Wa,semi,Papel);P.Caja(31,C+semi+13.,Wa,semi,Papel);P.Caja(xb,C,wb,B-C,Papel);
    FPlot prs{94.,C+48.,Wa-89.,semi-84.,0.,6.,-10.,25.};
    FPlot q{94.,C+semi+13.+48.,Wa-89.,semi-84.,0.,6.,-1.,1.5};
    FPlot bucle{xb+64.,C+48.,wb-95.,B-C-126.,-10.,25.,-1.,1.5};
    prs.Base(P,TEXT("Presión   /   cmH₂O"),TEXT("Tiempo   s"),6,5,0,0);
    q.Base(P,TEXT("Flujo   /   L/s"),TEXT("Tiempo   s"),6,5);
    bucle.Base(P,TEXT("Flujo   /   L/s    frente a    presión   /   cmH₂O"),TEXT("cmH₂O"),7,5);
    auto trazar=[&](const auto& fila,bool comparar){
        Lista pres,flu,pq,activo;
        for(int32 i=0;i<fila.PQ.Num();i++){
            const Punto u=fila.PQ[i];double t=i/100.;
            pres.Emplace(prs.x(t),prs.y(u.X));flu.Emplace(q.x(t),q.y(u.Y));pq.Emplace(bucle.x(u.X),bucle.y(u.Y));
            if(!comparar&&i<=idx)activo.Add(pq.Last());
        }
        const float alpha=comparar?.62f:.97f;
        Lineal(P,pres,comparar?Mostaza:Azul,comparar?1.5:2.1,alpha);Lineal(P,flu,comparar?Mostaza:Verde,comparar?1.5:2.1,alpha);
        Lineal(P,pq,comparar?Mostaza:Azul,1.7,comparar?.8f:.48f);
        if(!comparar)Lineal(P,activo,Verde,2.3);
    };
    const bool comp=S.Caso!=0&&S.Superponer;
    if(comp)trazar(S.Ciclo[0],true);
    trazar(V,false);
    prs.Aguja(P,idx/100.);q.Aguja(P,idx/100.);
    Marca(P,prs.x(idx/100.),prs.y(pt.X),Blanco);
    Marca(P,q.x(idx/100.),q.y(pt.Y),Blanco);
    const double x=bucle.x(pt.X),y=bucle.y(pt.Y);
    Anillo(P,x,y,12,Verde,2.5);Marca(P,x,y,Blanco,6.);
    P.Txt(xb+22,B-46,comp?TEXT("Naranja    ·    ciclo sin carga"):TEXT("Cada punto reúne dos lecturas simultáneas"),11,comp?Mostaza:Gris,false,wb*.56);
    P.Txt(xb+wb*.62,B-46,pt.Y>0?TEXT("Entra aire"):pt.Y<0?TEXT("Sale aire"):TEXT("Flujo cero"),12,Verde,true,wb*.38-24,2);
    P.Hit(prs.X,prs.Y,prs.W*V.Duracion()/6.,prs.H,TEXT("aire.indice"));
    P.Hit(q.X,q.Y,q.W*V.Duracion()/6.,q.H,TEXT("aire.indice"));
    P.Parrafo(34,B+14,W-68.,TEXT("Misma persona en ensayos distintos. El número indica el volumen libre del dispositivo que modifica la salida del aire. Las trazas proceden del primer ciclo delimitado en cada ensayo. La obstrucción se simuló con un dispositivo externo. Estas señales no demuestran una enfermedad."),12,Gris,2);
}

static void Ensayo(FPaleta& P,FAstraAire& S){
    auto& r=S.Banco;const auto& a=r.par;
    const double t=FMath::Clamp(S.T/S.Fin(),0.,1.);
    const auto c=r.leer(t);
    const double W=P.W,B=P.H-220.,H=B-298.,X=30.,L=FMath::Clamp(W*.43,594.,880.);
    P.Txt(32,166,TEXT("DOS REGIONES PULMONARES EN PARALELO"),10.6,Gris,true,327);
    P.Boton(384,155,159,39,TEXT("Mismo calibre"),TEXT("aire.parejo"),a.radioB==1.&&a.cedenciaB==1.);
    P.Boton(552,155,151,39,TEXT("Estrechar B"),TEXT("aire.estrecho"),a.radioB<1.&&a.cedenciaB==1.);
    P.Boton(712,155,156,39,TEXT("Endurecer B"),TEXT("aire.rigido"),a.cedenciaB<1.);
    P.Txt(W-555,166,TEXT("SIMULACIÓN   /   Un ciclo al estabilizarse el modelo"),11,Mostaza,true,524.,2);
    const double An=(W-60.)/5.;
    Dato(P,X,208,An-7,TEXT("Presión impulsora"),Dec(c.presion)+TEXT(" cmH₂O"),Blanco);
    Dato(P,X+An,208,An-7,TEXT("Flujo A + B"),Dec(c.caudal(),3)+TEXT(" L/s"),Verde);
    Dato(P,X+2.*An,208,An-7,TEXT("Volumen corriente total"),Dec(1000*r.volumenCorriente,0)+TEXT(" ml"),Blanco);
    Dato(P,X+3.*An,208,An-7,TEXT("Rama B    ·    resistencia"),Dec(a.Rb(),1)+TEXT(" cmH₂O·s/L"),Mostaza);
    Dato(P,X+4.*An,208,An,TEXT("Trabajo contra la resistencia"),Dec(1000*r.trabajoRes,1)+TEXT(" mJ por ciclo"),Azul);
    P.Caja(X,298,L,H,Papel);
    double D=X+L+14.,Al=(H-14)*.5,Wd=W-D-30.;
    P.Caja(D,298,Wd,Al,Papel);P.Caja(D,312+Al,Wd,Al,Papel);
    FPlot q{D+70,348.,Wd-102.,Al-88.,0.,S.Fin(),-1.,1.};
    FPlot v{D+70,362.+Al,Wd-102.,Al-88.,0.,S.Fin(),0.,300.};
    q.Base(P,TEXT("Flujo por rama   /   L/s"),TEXT("Tiempo   s"),5,4,1,1);
    v.Base(P,TEXT("Volumen sobre el reposo   /   ml"),TEXT("Tiempo   s"),5,3,1,0);
    const double mitad=X+L*.5,origen=316.,bif=origen+(H-105)*.237,final=origen+(H-105)*.606;
    P.Linea2(mitad,origen,mitad,bif,0x48657C,24.);P.Linea2(mitad,origen,mitad,bif,0x09141F,17.);
    P.Txt(mitad+30,origen+7,TEXT("Vía común"),11,Gris,true,142);
    P.Txt(mitad-182,origen+7,Dec(c.nodo)+TEXT(" cmH₂O"),11,Azul,false,155,2);
    for(int i=0;i<2;i++){
        const uint32 color=i?Mostaza:Verde;
        const double x=mitad+(i?1.:-1.)*.262*L,volumen=i?c.vb:c.va,flujo=i?c.qb:c.qa;
        const double radio=FMath::Min(60.,H*.114)+FMath::Clamp(volumen*80.-8.,-8.,13.);
        const double ancho=i?a.radioB*18.:18.;
        Punto Inicio(mitad,bif),Fin(x,final-radio+2.);
        auto Paso=[&](double u){
            return Inicio+(Fin-Inicio)*u+Punto(0.,-12.*FMath::Sin(u*UE_DOUBLE_PI));
        };
        for(int j=0;j<2;j++){
            Lista arr;for(int e=0;e<=19;e++)arr.Add(Paso(double(e)/19.));
            Lineal(P,arr,j?0x09141F:color,j?ancho:ancho+5.,j?1.f:.81f);
        }
        for(int j=0;j<6;j++){
            double s=FMath::Fmod(volumen*5.6+j/6.+2.,1.);
            Punto m=Paso(s);Marca(P,m.X,m.Y,color,2.6);
        }
        auto k0=Paso(.48),k1=Paso(.48+(flujo>=0?.09:-.09));Punto f=(k1-k0).GetSafeNormal();
        if(FMath::Abs(flujo)>.012){
            for(double e:{-1.,1.}){
                auto h=k1-f*11.+Punto(-f.Y,f.X)*5.*e;
                P.Linea2(k1.X,k1.Y,h.X,h.Y,Blanco,2.);
            }
        }
        Anillo(P,x,final,radio+6.,color,1.4,.3f);
        Anillo(P,x,final,radio,color,3.);
        Anillo(P,x,final,radio*.85,color,radio*.16,.16f);
        P.Txt(x-63.,final-24.,i?TEXT("Rama B"):TEXT("Rama A"),11,color,true,126.,1);
        P.Txt(x-63.,final-3.,Dec(1000*volumen,0)+TEXT(" ml"),14,Blanco,true,126.,1);
        P.Txt(x-85.,final+radio+9.,Dec(flujo,3)+TEXT(" L/s"),12,color,true,170.,1);
        Lista q1,v1;
        for(int j=0;j<=AstraRed::Puntos;++j){
            auto& m=r.datos[j];double u0=j*S.Fin()/AstraRed::Puntos;
            q1.Emplace(q.x(u0),q.y(i?m.qb:m.qa));v1.Emplace(v.x(u0),v.y((i?m.vb:m.va)*1000.));
        }
        Lineal(P,q1,color,i?1.8:3.4,i?1.f:.75f);Lineal(P,v1,color,i?1.8:3.4,i?1.f:.75f);
        Marca(P,q.x(S.T),q.y(flujo),color);Marca(P,v.x(S.T),v.y(volumen*1000.),color);
    }
    q.Aguja(P,S.T);v.Aguja(P,S.T);
    P.Hit(q.X,q.Y,q.W,q.H,TEXT("aire.indice"));P.Hit(v.X,v.Y,v.W,v.H,TEXT("aire.indice"));
    double ancho=(L-73.)/3.;
    Desliza(P,X+15,B-73,ancho,TEXT("Radio B"),Dec(100*a.radioB,0)+TEXT(" %"),TEXT("aire.radio"),(a.radioB-.45)/.55);
    Desliza(P,X+35+ancho,B-73,ancho,TEXT("Distensibilidad B"),Dec(100*a.cedenciaB,0)+TEXT(" %"),TEXT("aire.cedencia"),(a.cedenciaB-.4)/.6);
    Desliza(P,X+55+2*ancho,B-73,ancho,TEXT("Respiraciones"),Dec(a.frecuencia,0)+TEXT(" / min"),TEXT("aire.frecuencia"),(a.frecuencia-12.)/12.);
    FString texto=a.radioB<.95?TEXT("En la rama estrecha aumenta la resistencia. El aire tarda más en entrar y salir. Mirá dónde llegan los máximos de cada curva."):a.cedenciaB<.95?TEXT("Para una misma presión, una región menos distensible se expande menos. Compará el cambio de volumen de la rama B con la rama A."):TEXT("En condiciones iguales las curvas se superponen. Reducí el radio de B y observá cómo cambia el reparto del flujo.");
    if(a.radioB<.95&&a.cedenciaB<.95)texto=TEXT("En B cambiaste el calibre y la distensibilidad. Volvé a «Mismo calibre» para probar una sola causa por vez.");
    P.Parrafo(32,B+14,W-63,texto+TEXT("   Un valor de flujo negativo representa aire que sale de esa región."),12,Gris,2);
}
void Pintar(FAstraPintor& P){
    auto& A=P.A;if(!A.LupaAire)Abrir(A,false);
    auto& S=*A.LupaAire;S.Actualizar(A.RelojMesa);
    const double W=P.W,H=P.H;
    P.Caja(0,65,W,H-65,0x08131D);
    P.Txt(31,80,TEXT("BIOFÍSICA    /    PULMÓN    /    VENTILACIÓN"),10,Verde,true);
    P.Txt(30,101,TEXT("Presión, flujo y volumen"),20,Blanco,true,485.);
    P.Boton(548,91,209,40,TEXT("Señal experimental"),TEXT("aire.registro"),!S.Sim);
    P.Boton(767,91,215,40,TEXT("Modelo de dos ramas"),TEXT("aire.fisica"),S.Sim);
    P.Boton(W-156,90,124,40,TEXT("Cerrar   ×"),TEXT("atras"));
    if(S.Sim)Ensayo(P,S);else Registro(P,S);
    if(S.Fin()>0.){
        const double Y=H-146.;
        P.Boton(31,Y,136,36,S.EnPausa?TEXT("Continuar"):TEXT("Pausa"),TEXT("aire.pausa"),true);
        P.Boton(176,Y,102,36,TEXT("0,25 ×"),TEXT("aire.velocidad"),S.Lento);
        P.Boton(290,Y,105,36,TEXT("−0,01 s"),TEXT("aire.menos"));
        P.Boton(406,Y,105,36,TEXT("+0,01 s"),TEXT("aire.mas"));
        double ancho=W-779.;
        P.Caja(548,Y+16,ancho,3,Eje);P.Caja(548,Y+16,ancho*S.T/S.Fin(),3,Verde);
        P.Caja(544+ancho*S.T/S.Fin(),Y+9,8,18,Blanco);P.Hit(548,Y,ancho,36,TEXT("aire.indice"));
        P.Txt(W-221,Y+7,Dec(S.T)+TEXT(" s  /  ")+Dec(S.Fin())+TEXT(" s"),12,Blanco,true,187,2);
    }
    P.Caja(30,H-90,W-60,1,Eje);
    P.Txt(30,H-76,S.Sim?TEXT("Modelo reducido    ·    Dos unidades elásticas, una vía común y dos resistencias en paralelo. Se recalcula al mover los controles."):TEXT("Clifton, Guy, Caljé-van der Klei, Knopp y Chase    ·    PhysioNet 1.0.0    ·    CC BY 4.0    ·    DOI 10.13026/xczc-3662"),11,Gris,true,W-295);
    P.Txt(30,H-49,S.Sim?TEXT("Los parámetros son ejemplos para explorar el mecanismo. El modelo no está ajustado a la persona del registro."):TEXT("El signo del flujo indica el sentido. El sensor de presión registra la vía aérea y no mide la presión del interior de los alvéolos."),11,Gris,false,W-295);
    P.Boton(W-230,H-72,194,40,FPlatformTime::Seconds()-S.Copiado<3.?TEXT("Referencia copiada"):TEXT("Copiar referencia"),TEXT("aire.cita"),false,11,Azul);
}
}

