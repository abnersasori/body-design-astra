// Oxihemoglobina humana • PDB 2DN1, ensamblaje 1. Park y cols., 2006.
// Los cuatro hierros y sus oxígenos mantienen posiciones cristalográficas.
// La cámara, el espesor de la cinta y el detalle visible dependen de la frase.
// El porcentaje de la sangre se toma del flujo. El cristal siempre tiene 4 O₂.
#include "AstraEscena.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"

namespace AstraOxihemoglobina
{
using V=FVector;
constexpr uint32 Hierro=0xFFC352, Oxigeno=0x55F3E9, Marfil=0xF2EDDF;
constexpr uint32 Cadena[4]={0x8BB7E5,0xD58991,0x6799D1,0xBD687B};
constexpr uint32 Elemento[7]={Hierro,Oxigeno,0xE9AB82,0x718AF7,0xE65D56,0xB7BFCB,0x8AA5FF};

struct FCorteHb
{
    V Centro,Ancho,Grosor;
};
struct FSitioHb
{
    TArray<FCorteHb> Cinta;
    TArray<int32> Triangulos;
    TArray<V> Atomos;
    TArray<uint8> Tipo;
    TArray<uint8> Pares;
};
struct FCristalHb
{
    FQuat Acercamiento=FQuat::Identity;
    TArray<FSitioHb> Partes;
};

static FCristalHb LeerCristal()
{
    const FString RutaHb=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("Datos/Astra/hemoglobina.bin"));
    TArray<uint8> BytesHb;
    if(!FFileHelper::LoadFileToArray(BytesHb,*RutaHb) || BytesHb.Num()!=85204)return {};
    FMemoryReader Lector(BytesHb,true);
    uint32 Marca=0,Cuenta=0;
    float Qx=0,Qy=0,Qz=0,Qw=0;
    Lector<<Marca<<Cuenta<<Qx<<Qy<<Qz<<Qw;
    if(Marca!=0x31304841u || Cuenta!=4u)return {};
    FCristalHb Hb;
    Hb.Acercamiento=FQuat(Qx,Qy,Qz,Qw);
    if(Hb.Acercamiento.ContainsNaN() || !Hb.Acercamiento.IsNormalized())return {};
    Hb.Acercamiento.Normalize();
    Hb.Partes.Reserve(4);
    auto Punto=[&Lector](){
        float X=0,Y=0,Z=0;
        Lector<<X<<Y<<Z;
        return V(X,Y,Z);
    };
    for(int32 i=0;i<4;++i)
    {
        uint32 Ns=0,Na=0,Np=0;
        Lector<<Ns<<Na<<Np;
        if(Ns!=(i%2==0?557u:577u) || Na!=57u || Np!=65u || Lector.IsError())return {};
        FSitioHb S;
        S.Cinta.Reserve(int32(Ns));
        for(int32 j=0;j<int32(Ns);++j)
        {
            const FCorteHb C{Punto(),Punto(),Punto()};
            if(C.Centro.ContainsNaN() || C.Ancho.ContainsNaN() || C.Grosor.ContainsNaN() ||
               C.Centro.SizeSquared()>2500. || C.Ancho.SizeSquared()>4. || C.Grosor.SizeSquared()>1.)return {};
            S.Cinta.Add(C);
        }
        S.Atomos.Reserve(int32(Na));
        for(int32 j=0;j<int32(Na);++j)
        {
            const V A=Punto();
            if(A.ContainsNaN() || A.SizeSquared()>2500.)return {};
            S.Atomos.Add(A);
        }
        S.Tipo.SetNumUninitialized(int32(Na));
        S.Pares.SetNumUninitialized(2*int32(Np));
        Lector.Serialize(S.Tipo.GetData(),S.Tipo.Num());
        Lector.Serialize(S.Pares.GetData(),S.Pares.Num());
        if(Lector.IsError())return {};
        for(uint8 Clase:S.Tipo)if(Clase>6u)return {};
        for(uint8 Indice:S.Pares)if(uint32(Indice)>=Na)return {};
        // Ocho muestras por sección. El orden sigue el eje de la hélice.
        S.Triangulos.Reserve((int32(Ns)-1)*48+36);
        for(int32 j=0;j<int32(Ns)-1;++j)
        {
            for(int32 k=0;k<8;++k)
            {
                const int32 A=8*j+k,B=8*j+(k+1)%8;
                S.Triangulos.Append({A,B,B+8,A,B+8,A+8});
            }
        }
        const int32 Final=8*(int32(Ns)-1);
        for(int32 j=1;j<7;++j)S.Triangulos.Append({0,j+1,j,Final,Final+j,Final+j+1});
        Hb.Partes.Add(MoveTemp(S));
    }
    if(Lector.IsError() || Lector.Tell()!=Lector.TotalSize())return {};
    return Hb;
}

static double Fundido(double Inicio,double Fin,double T)
{
    const double F=FMath::Clamp((T-Inicio)/(Fin-Inicio),0.,1.);
    return F*F*F*(10.-15.*F+6.*F*F);
}

struct FTomaHb
{
    FQuat Giro;
    V Centro;
    double Escala;
    V Mundo(const V& P)const{return Giro.RotateVector(P-Centro)*Escala+V(0.,0.,.05);}
};

static void DibujarCinta(FAstraEscena& E,const FSitioHb& S,const FTomaHb& Cam,double Mostrar,uint32 Tinte)
{
    if(Mostrar<.04)return;
    TArray<V> Vertices;
    Vertices.Reserve(S.Cinta.Num()*8);
    constexpr double K=.70710678118654752;
    constexpr double X[8]={1.,K,0.,-K,-1.,-K,0.,K};
    constexpr double Y[8]={0.,K,1.,K,0.,-K,-1.,-K};
    for(const FCorteHb& C:S.Cinta)
    {
        const V P=Cam.Mundo(C.Centro);
        const V A=Cam.Giro.RotateVector(C.Ancho)*(Mostrar*Cam.Escala);
        const V B=Cam.Giro.RotateVector(C.Grosor)*(Mostrar*Cam.Escala);
        for(int32 i=0;i<8;++i)Vertices.Add(P+A*X[i]+B*Y[i]);
    }
    E.Malla(Vertices,S.Triangulos,Tinte);
}

static void DibujarGrupo(FAstraEscena& E,const FSitioHb& S,const FTomaHb& Cam,double Ver,double Detalle)
{
    if(Ver<.04)return;
    const bool PrimerPlano=Detalle>.43;
    const double His=Fundido(.37,.73,Detalle);
    const double Radio=Cam.Escala*Ver;
    V Atomos[57];
    for(int32 i=0;i<57;++i)Atomos[i]=Cam.Mundo(S.Atomos[i]);
    for(int32 i=0;i<S.Pares.Num();i+=2)
    {
        const int32 A=S.Pares[i],B=S.Pares[i+1];
        const bool Histidina=S.Tipo[A]>=5 || S.Tipo[B]>=5;
        if(Histidina && His<.006)continue;
        const bool Gas=A==1 && B==2;
        const bool Fe=A==0;
        const uint32 Tinte=Gas?Oxigeno:(Fe?0xE3BB76u:(Histidina?0x929CB0u:0xD0906Cu));
        const double R=(Gas?.198:(Fe?.139:.115))*(Histidina?His:1.)*Radio;
        E.Tubo({Atomos[A],Atomos[B]},R,Tinte,PrimerPlano?12:6);
    }
    // Los radios y colores son recursos de lectura, no radios de van der Waals.
    constexpr double Radios[7]={.635,.49,.245,.320,.326,.238,.307};
    for(int32 i=0;i<57;++i)
    {
        const uint8 T=S.Tipo[i];
        if(T>=5 && His<.006)continue;
        const double R=Radios[T]*(T>=5?His:1.)*Radio;
        const int32 N=T<=1?(PrimerPlano?28:16):(PrimerPlano?18:8);
        E.Bola(Atomos[i],V(R),Elemento[T],FRotator::ZeroRotator,N);
    }
}

static FString ValorSangre(double Numero,const TCHAR* Unidad)
{
    return FString::Printf(TEXT("%.1f"),Numero).Replace(TEXT("."),TEXT(","))+Unidad;
}

static void MostrarHemoglobina(FAstraEscena& E)
{
    // Recurso inmutable, reconstruido una sola vez. Se puede pausar, retroceder y
    // saltar de frase sin integrar pasos ni modificar las coordenadas depositadas.
    static const FCristalHb Cristal=LeerCristal();
    if(Cristal.Partes.Num()!=4)
    {
        E.Dato(TEXT("Oxihemoglobina"),TEXT("Falta el archivo 2DN1"),0xF58B73);
        return;
    }
    const double T=(E.Frase==4?1.:0.)+FMath::Clamp(E.Fase,0.,1.);
    const double Aislar=Fundido(.186,.342,T)*(1.-Fundido(1.725,1.89,T));
    const double Reencuadre=Fundido(.323,.449,T)*(1.-Fundido(1.605,1.748,T));
    const double Zoom=Fundido(.455,.825,T)*(1.-Fundido(1.205,1.60,T));
    const double Otros=1.-Fundido(.035,.19,Zoom);
    const FSitioHb& Alfa=Cristal.Partes[0];
    const double Orbita=(1.-Zoom)*(.18*FMath::Sin((T-.32)*4.1))+
                         Zoom*(.14*FMath::Sin((T-.96)*4.8));
    const FQuat Giro=FQuat(V::UpVector,Orbita)*FQuat::Slerp(FQuat::Identity,Cristal.Acercamiento,Zoom);
    const double Escala=(.184+.126*Reencuadre)*FMath::Pow(3.51,Zoom);
    const FTomaHb Cam{Giro,Alfa.Atomos[0]*(Zoom*(2.-Zoom)),Escala};
    for(int32 i=0;i<4;++i)
    {
        const FSitioHb& S=Cristal.Partes[i];
        DibujarCinta(E,S,Cam,1.-Aislar,Cadena[i]);
        DibujarGrupo(E,S,Cam,i==0?1.:Otros,i==0?Zoom:0.);
    }
    // Referencia independiente del giro. Una barra visible en ambas escalas
    // representa cinco ångström en el plano de enfoque de la toma.
    const V Izq(-11.1,0.,-5.05),Der=Izq+V(5.*Escala,0.,0.);
    E.Tubo({Izq,Der},.036,Marfil,8);
    for(const V& P:{Izq,Der})E.Tubo({P-V(0.,0.,.153),P+V(0.,0.,.153)},.037,Marfil,8);

    if(Zoom<.055)
    {
        const TCHAR* Nombres[4]={TEXT("Hemo de α1"),TEXT("Hemo de β1"),TEXT("Hemo de α2"),TEXT("Hemo de β2")};
        for(int32 i=0;i<4;++i)
        {
            const FSitioHb& S=Cristal.Partes[i];
            E.Rotulo(Cam.Mundo(S.Atomos[0]),Nombres[i],i%2==0?1:-1,i<2?4.1:-3.95,
                     Aislar>.75?Hierro:Cadena[i]);
        }
    }
    else if(Zoom>.735)
    {
        E.Rotulo(Cam.Mundo(Alfa.Atomos[2]),TEXT("O₂ unido"),-1,4.18,Oxigeno);
        E.Rotulo(Cam.Mundo(Alfa.Atomos[4]),TEXT("Histidina 58"),1,4.53,0xB6C4FF);
        E.Rotulo(Cam.Mundo(Alfa.Atomos[0]),TEXT("Hierro del hemo"),-1,-2.75,Hierro);
        E.Rotulo(Cam.Mundo(Alfa.Atomos[3]),TEXT("Histidina 87"),1,-3.79,0xB6C4FF);
    }
    else E.Rotulo(Cam.Mundo(Alfa.Atomos[0]),TEXT("Hierro de α1"),1,2.65,Hierro);

    if(T>1.55)
    {
        E.Dato(TEXT("2DN1 · barra de 5 Å"),TEXT("4 de 4 sitios"),Hierro);
        E.Dato(TEXT("Saturación arterial"),ValorSangre(E.Flujo.SaO2*100.,TEXT(" %")),Oxigeno);
        E.Dato(TEXT("Hemoglobina en sangre"),ValorSangre(E.Flujo.Hb,TEXT(" g/dl")),Marfil);
    }
    else
    {
        E.Dato(TEXT("Rayos X · 2DN1"),TEXT("1,25 Å de resolución"),Marfil);
        if(Zoom>.65)
        {
            const double Distancia=(Alfa.Atomos[1]-Alfa.Atomos[0]).Size();
            E.Dato(TEXT("Distancia Fe–O en α1"),FString::Printf(TEXT("%.2f Å"),Distancia).Replace(TEXT("."),TEXT(",")),Hierro);
        }
        else E.Dato(TEXT("Oxihemoglobina"),TEXT("4 grupos hemo"),Hierro);
        E.Dato(TEXT("Barra blanca"),TEXT("5 Å = 0,5 nm"),Oxigeno);
    }
}
}

void AstraHemoglobina(FAstraEscena& E)
{
    AstraOxihemoglobina::MostrarHemoglobina(E);
}

