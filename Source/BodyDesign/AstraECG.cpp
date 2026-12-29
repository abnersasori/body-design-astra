#include "AstraECG.h"
#include "AstraPantalla.h"
#include "AstraVolumen.h"

// Wagner y cols., PTB-XL 1.0.3, registro 03076_hr, CC BY 4.0.
// https://physionet.org/content/ptb-xl/1.0.3/  DOI 10.13026/kfzx-aw45
// No se filtra, suaviza, reordena, rectifica ni sincroniza con una simulación.
// Los cursores y el texto en castellano son aportes docentes. Ver la guía.
namespace AstraECGLector {
constexpr uint32 Fondo=0x07131F,Panel=0x102130,Recinto=0x152B3C,Linea=0x2B4556,
    Blanco=0xF1F7FA,Tenue=0xACC5D4,Menta=0x7DE6CA,Oro=0xFFD18D,Azul=0x99CFFF,
    Papel=0xFFF9F5,PapelAlt=0xFFF4EB,Cuadro=0xEFCFC8,Mayor=0xD99592,
    Tinta=0x152738,Tinta2=0x5E5660,Regla=0x00685F;
constexpr uint32 Colores[4]={0x186A9C,0x963F22,0x006959,0x714497};
constexpr int32 Cantidad=5000,Derivaciones=12,PasoMs=2,MuestrasCuadro=20,MicroCuadro=100;
static const TCHAR* const Nombres[12]={TEXT("I"),TEXT("II"),TEXT("III"),TEXT("aVR"),TEXT("aVL"),TEXT("aVF"),
    TEXT("V1"),TEXT("V2"),TEXT("V3"),TEXT("V4"),TEXT("V5"),TEXT("V6")};
static const TCHAR* const Letras[4]={TEXT("A"),TEXT("B"),TEXT("C"),TEXT("D")};
struct FContacto {const TCHAR* Clave;FVector Punto,Normal;};
// Triángulos y coordenadas baricéntricas en control/electrodos.json.
// No se carga ninguna superficie auxiliar en ejecución.
static const FContacto Contactos[10]={
    { TEXT("RA"), FVector(-24.9667289, 3.5796707, 4.6000000), FVector(0.0385166, 0.9720642, 0.2315332) },
    { TEXT("LA"), FVector(24.9690256, 3.5770916, 4.6000000), FVector(-0.0463816, 0.9684493, 0.2448565) },
    { TEXT("RL"), FVector(-8.5669382, 0.1666050, -73.2000000), FVector(-0.4092285, 0.8984263, 0.1592549) },
    { TEXT("LL"), FVector(8.5608433, 0.0976599, -73.2000000), FVector(0.4509522, 0.8864011, 0.1045718) },
    { TEXT("V1"), FVector(-2.6702641, 12.0403037, 43.4072300), FVector(0.2473990, 0.9534398, 0.1724711) },
    { TEXT("V2"), FVector(2.7110067, 12.1049857, 43.3775139), FVector(-0.2385859, 0.9608562, 0.1408263) },
    { TEXT("V3"), FVector(5.1634450, 12.5319013, 40.9100036), FVector(-0.0027915, 0.9983600, -0.0571796) },
    { TEXT("V4"), FVector(7.6158832, 11.5779310, 38.4424932), FVector(0.1807602, 0.9081064, -0.3777149) },
    { TEXT("V5"), FVector(14.5709392, 5.1067027, 38.4424932), FVector(0.8853995, 0.4568495, -0.0857688) },
    { TEXT("V6"), FVector(16.1855259, 0.3000008, 38.4424932), FVector(0.9581375, 0.2508390, -0.1380304) },
};
static FString Segundos(int32 indice){
    int32 ms=indice*PasoMs;
    return FString::Printf(TEXT("%d,%03d s"),ms/1000,ms%1000);
}
static FString Micro(int32 valor,bool unidad=true){
    return FString::Printf(TEXT("%+d%s"),valor,unidad?TEXT(" µV"):TEXT(""));
}
static FString ConNumero(const TCHAR* prefijo,int32 n){
    return FString::Printf(TEXT("%s%d"),prefijo,n);
}
static FLinearColor Color(uint32 rgb){
    return FLinearColor::FromSRGBColor(FColor(uint8(rgb>>16),uint8(rgb>>8),uint8(rgb)));
}

struct FPunto { int32 Muestra=0; FString Titulo,Guia; };
enum class EVista : uint8 { Doce,Comparar,Detalle,Tres,Diez };

struct FRegistro {
    TArray<uint8> Datos;
    FPunto Marcas[4];
    FString Informe,Limite,Cita,Pregunta,Solucion,NotaInforme;
    int32 InicioCorto=2800,InicioAmplio=2000;
    int32 Negativos[Derivaciones]={},Positivos[Derivaciones]={};
    int32 Leer(int32 indice,int32 canal)const{
        const int32 i=(indice*Derivaciones+canal)*2;
        const int32 u=int32(Datos[i])+int32(Datos[i+1])*256;
        return u<32768?u:u-65536;
    }
    static bool Numero(const AstraDatos::FObjeto& o,const TCHAR* llave,double valor){
        double v=0.;
        return o&&o->TryGetNumberField(llave,v)&&v==valor;
    }
    static bool Par(const AstraDatos::FObjeto& o,const TCHAR* llave,int32 a,int32 b){
        const TArray<TSharedPtr<FJsonValue>>* lista=nullptr;
        double i=0.,j=0.;
        return o&&o->TryGetArrayField(llave,lista)&&lista&&lista->Num()==2
            &&(*lista)[0]&&(*lista)[1]&&(*lista)[0]->TryGetNumber(i)&&(*lista)[1]->TryGetNumber(j)
            &&i==a&&j==b;
    }
    bool Cargar(){
        const auto j=AstraDatos::Leer(TEXT("origenes/ecg/lectura.json"));
        if(!j||AstraDatos::Cadena(j,TEXT("archivo"))!=TEXT("03076_hr.dat")
            ||AstraDatos::Cadena(j,TEXT("licencia"))!=TEXT("CC BY 4.0")
            ||AstraDatos::Cadena(j,TEXT("doi"))!=TEXT("10.13026/kfzx-aw45")
            ||!Numero(j,TEXT("ecg_id"),3076)||!Numero(j,TEXT("muestras"),Cantidad)
            ||!Numero(j,TEXT("hz"),500)||!Numero(j,TEXT("uv_por_cuenta"),1)
            ||!Numero(j,TEXT("cero"),0)||!Numero(j,TEXT("duracion_s"),10)
            ||!Numero(j,TEXT("mm_por_s"),25)||!Numero(j,TEXT("mm_por_mv"),10)
            ||!Numero(j,TEXT("ms_por_cuadro"),PasoMs*MuestrasCuadro)
            ||!Numero(j,TEXT("uv_por_cuadro"),MicroCuadro)
            ||!Par(j,TEXT("ventana"),InicioCorto,InicioCorto+500)
            ||!Par(j,TEXT("ventana_amplia"),InicioAmplio,InicioAmplio+1500))return false;
        const TArray<TSharedPtr<FJsonValue>>* canales=nullptr;
        if(!j->TryGetArrayField(TEXT("canales"),canales)||!canales||canales->Num()!=Derivaciones)return false;
        for(int32 c=0;c<Derivaciones;++c)
            if(!(*canales)[c]||(*canales)[c]->AsString()!=Nombres[c])return false;
        if(!FFileHelper::LoadFileToArray(Datos,*AstraDatos::Ruta(TEXT("origenes/ecg/03076_hr.dat")))
            ||Datos.Num()!=2*Derivaciones*Cantidad)return false;
        // Control de orden de los bytes y sumas modulares WFDB de 03076_hr.hea.
        uint32 huella=2166136261u;
        for(uint8 b:Datos)huella=(huella^uint32(b))*16777619u;
        if(huella!=0x677CD32Cu)return false;
        constexpr int32 Sumas[12]={15011,42475,27439,4600,27205,35543,59699,3453,7721,51739,57109,21258};
        for(int32 c=0;c<Derivaciones;++c){
            int32 suma=0;
            int32 bajo=0,alto=0;
            for(int32 i=0;i<Cantidad;++i){
                const int32 v=Leer(i,c);suma+=v;
                // El encuadre común deja al menos un cuadro más allá de cada extremo.
                if(v>1200||v< -2700)return false;
                bajo=FMath::Min(bajo,v);alto=FMath::Max(alto,v);
            }
            Negativos[c]=1+(-bajo+MicroCuadro-1)/MicroCuadro;
            Positivos[c]=1+(alto+MicroCuadro-1)/MicroCuadro;
            if((suma&65535)!=Sumas[c])return false;
        }
        const TArray<TSharedPtr<FJsonValue>>* marcas=nullptr;
        if(!j->TryGetArrayField(TEXT("marcas"),marcas)||!marcas||marcas->Num()!=4)return false;
        constexpr int32 Esperados[4]={2924,2954,3014,3124};
        for(int32 k=0;k<4;++k){
            const auto& valor=(*marcas)[k];
            if(!valor||valor->Type!=EJson::Object)return false;
            const auto o=valor->AsObject();
            const int32 t=Esperados[k];
            const TArray<TSharedPtr<FJsonValue>>* niveles=nullptr;
            if(!o||AstraDatos::Cadena(o,TEXT("id"))!=Letras[k]||!Numero(o,TEXT("indice"),t)
                ||!Numero(o,TEXT("ms"),t*PasoMs)||!o->TryGetArrayField(TEXT("uv"),niveles)
                ||!niveles||niveles->Num()!=Derivaciones)return false;
            for(int32 c=0;c<Derivaciones;++c){
                double uv=0.;
                if(!(*niveles)[c]||!(*niveles)[c]->TryGetNumber(uv)||uv!=Leer(t,c))return false;
            }
            Marcas[k]={t,AstraDatos::Cadena(o,TEXT("titulo")),AstraDatos::Cadena(o,TEXT("guia"))};
            if(Marcas[k].Titulo.IsEmpty()||Marcas[k].Guia.IsEmpty())return false;
        }
        const TSharedPtr<FJsonObject>* informe=nullptr;
        const TSharedPtr<FJsonObject>* tarea=nullptr;
        bool humano=false;
        if(!j->TryGetObjectField(TEXT("informe"),informe)||!informe||!*informe
            ||!(*informe)->TryGetBoolField(TEXT("validado_por_humano"),humano)||!humano
            ||!j->TryGetObjectField(TEXT("ejercicio"),tarea)||!tarea||!*tarea)return false;
        const int32 a=Marcas[0].Muestra,c=Marcas[2].Muestra;
        if(!Numero(*tarea,TEXT("diferencia_uv"),Leer(c,7)-Leer(a,7))
            ||!Numero(*tarea,TEXT("diferencia_ms"),(c-a)*PasoMs))return false;
        Informe=AstraDatos::Cadena(j,TEXT("lectura"));
        Limite=AstraDatos::Cadena(j,TEXT("limite"));
        NotaInforme=AstraDatos::Cadena(*informe,TEXT("nota"));
        Pregunta=AstraDatos::Cadena(*tarea,TEXT("pregunta"));
        Solucion=AstraDatos::Cadena(*tarea,TEXT("solucion"));
        Cita=AstraDatos::Cadena(j,TEXT("credito"));
        return !Informe.IsEmpty()&&!Limite.IsEmpty()&&!NotaInforme.IsEmpty()
            &&!Pregunta.IsEmpty()&&!Solucion.IsEmpty()&&!Cita.IsEmpty();
    }
};

// Un solo factor para ambos ejes. El tamaño físico del monitor es irrelevante.
struct FMarco {
    FAstraPintor& P;
    double X,Y,U;
    double Ax(double x)const{return X+U*x;}
    double Ay(double y)const{return Y+U*y;}
    void Caja(double x,double y,double w,double h,uint32 color,float alfa=1.f)const{
        P.Caja(Ax(x),Ay(y),w*U,h*U,color,alfa);
    }
    void Txt(double x,double y,double w,const FString& s,double t,uint32 color,bool b=false,int32 al=0)const{
        P.Txt(Ax(x),Ay(y),s,t*U,color,b,w*U,al);
    }
    void Frase(double x,double y,double w,const FString& s,double t,uint32 color,int32 filas)const{
        P.Parrafo(Ax(x),Ay(y),w*U,s,t*U,color,filas);
    }
    void Boton(double x,double y,double w,double h,const FString& s,const FString& clave,bool activo=false,double t=11.,uint32 tinta=0)const{
        P.Boton(Ax(x),Ay(y),w*U,h*U,s,TEXT("ver.ecg.")+clave,activo,t*U,tinta);
    }
    void Hit(double x,double y,double w,double h,const FString& clave)const{
        P.Hit(Ax(x),Ay(y),w*U,h*U,TEXT("ver.ecg.")+clave);
    }
    void Linea2(double x,double y,double a,double b,uint32 color,double grueso=1.)const{
        P.Linea2(Ax(x),Ay(y),Ax(a),Ay(b),color,grueso*U);
    }
    void Borde(double x,double y,double w,double h,uint32 color,double esp=2.)const{
        Linea2(x,y,x+w,y,color,esp);Linea2(x+w,y,x+w,y+h,color,esp);
        Linea2(x+w,y+h,x,y+h,color,esp);Linea2(x,y+h,x,y,color,esp);
    }
    void Medir(double x,double y,double fin,bool horizontal,uint32 color)const{
        if(horizontal){
            Linea2(x,y,fin,y,color,2.2);
            for(double u:{x,fin})Linea2(u,y-4.,u,y+4.,color,1.8);
        }else{
            Linea2(x,y,x,fin,color,2.2);
            for(double u:{y,fin})Linea2(x-4.,u,x+4.,u,color,1.8);
        }
    }
    void Mira(double x,double y,double r,uint32 tinta)const{
        Borde(x-r,y-r,2.*r,2.*r,tinta,1.6);
        Caja(x-2.4,y-2.4,4.8,4.8,tinta);
    }
    FVector2D Punto(double x,double y)const{return FVector2D(Ax(x)*P.S,Ay(y)*P.S);}
    void Trazo(const TArray<FVector2D>& pts,uint32 color,double ancho)const{
        if(pts.Num()>1)FSlateDrawElement::MakeLines(P.L,++P.Z,P.G.ToPaintGeometry(),pts,
            ESlateDrawEffect::None,Color(color),true,float(ancho*U*P.S));
    }
};
} // namespace AstraECGLector

struct FAstraEstadoECG {
    using EVista=AstraECGLector::EVista;
    using FMarco=AstraECGLector::FMarco;
    AstraECGLector::FRegistro R;
    bool Disponible=false,Posteriores=false,Explorando=false,Fuentes=false,Siglas=false;
    int32 Paso=0,Canal=1,Cursor=2954,Inicio=2000,Contacto=4;
    EVista Vista=EVista::Doce;

    FAstraEstadoECG(){Disponible=R.Cargar();if(Disponible)Preparar(0);}
    bool Referencia()const{return Paso==9&&!Explorando&&Contacto==2;}
    int32 AltoPapel(int32 canal)const{
        // Campo común para comparar. En las tiras de una sola derivación
        // se ajusta el campo vertical con los extremos de sus diez segundos.
        if(Vista==EVista::Detalle)return FMath::Max(33,R.Positivos[canal]+R.Negativos[canal]);
        if(Vista==EVista::Tres)return FMath::Max(35,13+R.Negativos[canal]);
        if(Vista==EVista::Diez)return FMath::Max(27,13+R.Negativos[canal]);
        return 41;
    }
    int32 CeroPapel(int32 canal)const{
        if(Vista==EVista::Comparar||Vista==EVista::Doce)return 13;
        const int32 filas=AltoPapel(canal);
        if(Vista==EVista::Detalle)return FMath::Clamp(filas/2,R.Positivos[canal],filas-R.Negativos[canal]);
        return FMath::Clamp(filas/2,13,filas-R.Negativos[canal]);
    }
    int32 Largo()const{
        if(Vista==EVista::Diez)return 5000;
        return (Vista==EVista::Detalle||Vista==EVista::Comparar)?500:1500;
    }
    int32 Terna(int32 k)const{
        constexpr int32 Comparaciones[2][3]={{1,7,8},{7,8,9}};
        return Comparaciones[Posteriores?1:0][k];
    }
    int32 LetraActual()const{
        for(int32 k=0;k<4;++k)if(Cursor==R.Marcas[k].Muestra)return k;
        return -1;
    }
    void Ventana(bool centrar=false){
        const int32 n=Largo();
        if(!centrar&&Cursor>=Inicio&&Cursor<Inicio+n&&Inicio+n<=5000)return;
        if(n==5000){Inicio=0;return;}
        if(Cursor>=R.InicioCorto&&Cursor<R.InicioCorto+500){
            Inicio=n==500?R.InicioCorto:R.InicioAmplio;
        }else{
            // 20 muestras por cuadro. El inicio siempre coincide con una línea.
            Inicio=FMath::Clamp(((Cursor-n/2)/20)*20,0,5000-n);
        }
    }
    // El cursor de lectura y los puntos elegidos pertenecen al registro.
    // Las bandas de color son regiones docentes y nunca extremos clínicos.
    double Frase=-1.;
    int32 Focos=0,Desde=-1,Hasta=-1,Recorrido=-1,Positivos=0,Referencias=0;
    static constexpr int32 Picos[9]={196,753,1305,1856,2403,2953,3514,4075,4631};
    bool Relato()const{return Frase>=0.;}
    int32 Voz()const{return Relato()?int32(Frase):-1;}
    double Avance(double inicio,double fin)const{
        const double u=FMath::Clamp((Frase-inicio)/(fin-inicio),0.,1.);
        return u*u*(3.-2.*u);
    }
    static int32 Bit(int32 k){return 1<<k;}
    bool Atiende(int32 c)const{return Relato()&&(Focos&Bit(c))!=0;}
    int32 Entre(int32 a,int32 b,double ini,double fin)const{
        return a+FMath::RoundToInt32((b-a)*Avance(ini,fin));
    }
    void Manual(){
        if(!Relato())return;
        Frase=-1.;Focos=Positivos=Referencias=0;Desde=Hasta=Recorrido=-1;
        // La vuelta manual mantiene el punto alcanzado, inclusive una muestra
        // intermedia en el caso de que el alumno haya pausado el barrido.
        if(Paso!=9&&!Siglas&&LetraActual()<0)Explorando=true;
    }
    void Guiar(double frase){
        using namespace AstraECGLector;
        if(!Disponible)return;
        if(!FMath::IsFinite(frase)||frase<0.){Manual();return;}
        // Cualquier instante puede solicitarse antes o después de otro.
        // Restaurar la etapa evita depender de la velocidad de los fotogramas.
        Preparar(Paso);
        constexpr int32 nFrases[10]={14,14,15,14,15,15,16,15,17,15};
        Frase=FMath::Min(frase,double(nFrases[Paso])-.00001);
        const int32 f=Voz(),a=R.Marcas[0].Muestra,b=R.Marcas[1].Muestra;
        const int32 c=R.Marcas[2].Muestra,d=R.Marcas[3].Muestra;
        const int32 trio=Bit(1)|Bit(7)|Bit(8),anteriores=Bit(7)|Bit(8)|Bit(9);
        auto tomar=[&](int32 k){Canal=k;Focos=Bit(k);};
        auto tramo=[&](int32 u,int32 v){Desde=u;Hasta=v;};
        auto barrer=[&](int32 u,int32 v,double ini,double fin){
            Cursor=Entre(u,v,ini,fin);tramo(FMath::Min(u,Cursor),FMath::Max(u,Cursor));
        };
        switch(Paso){
        case 0:
            if(f>=5)tomar(f>=9?7:1);
            if(f==7){
                // La línea verde de destino permanece en la marca B.
                Recorrido=Entre(Inicio,b,7.06,7.91);tramo(Inicio,Recorrido);
            }else if(f==8||f==9||f==10)tramo(b-16,b+17);
            if(f>=11){Focos=Bit(1)|Bit(7);tramo(b-16,b+17);}
            break;
        case 1:
            tomar(1);break;
        case 2:
            tomar(1);
            if(f==0)Focos=trio;
            if(f==2)barrer(a,2875,2.12,2.88);
            if(f>=3&&f<=5){Cursor=2875;tramo(2850,2910);}
            if(f==6||f==7){Cursor=a;tramo(2910,a);}
            if(f==8)barrer(a,2935,8.31,8.93);
            if(f==9)barrer(2935,2976,9.04,9.92);
            if(f>=10&&f<=12){
                Cursor=b;tramo(2935,2976);
                if(f==12){Focos=trio;Canal=Frase<12.4?1:Frase<12.7?7:8;}
            }
            if(f>=13){Cursor=a;tramo(a-6,a+4);}
            break;
        case 3:
            tomar(f<3?1:f==4?8:f==8?1:7);
            if(f==0||(f>=5&&f<=7)||f>=10)Focos=trio;
            if(f==9)Focos=Bit(7)|Bit(8);
            tramo(f==11?a:2935,f==11?b:2976);break;
        case 4:
            tomar(7);
            if(f==0)barrer(2840,a,.09,.96);
            if(f==1)barrer(a,2998,1.02,1.92);
            if(f==2||f==3)tramo(2969,3004);
            if(f>=4&&f<=5)tramo(2992,3042);
            if(f==7)Cursor=a;
            if(f>=10&&f<=13)tramo(a,c);
            break;
        case 5:
            tomar(7);tramo(a,c);
            if(f==1&&Frase<1.54)Cursor=a;
            if(f==2&&Frase>2.52)Cursor=a;
            if(f==8)Cursor=a;
            break;
        case 6:
            tomar(f==9?7:f==10&&Frase<10.49?8:f==10||f>=13?9:8);
            if(f<=8||f==12)Focos=anteriores;
            if(f==0)Canal=Frase<.35?7:Frase<.68?8:9;
            if(f==1)barrer(c,3070,1.06,1.93);
            if(f==2)barrer(3070,d,2.04,2.92);
            if(f>=3)tramo(3070,3170);
            if(f==12)barrer(3070,3164,12.04,12.96);
            if(f==13)barrer(d,d-6,13.24,13.86);
            if(f==14)Cursor=d-6;
            break;
        case 7:
            if(f==1||f==2){tomar(1);tramo(2850,2910);Cursor=2875;}
            if(f==3||f==4){tomar(Frase<3.56?7:8);Focos=Bit(7)|Bit(8);tramo(2988,3051);}
            if(f==5||f==6){
                tomar(f==5?7:0);Focos=f==5?0xF80:Bit(0)|Bit(4);
                Cursor=d;tramo(3070,3170);
            }
            if(f>=7&&f<=9){
                tomar(7);Cursor=f==7?b:2936;
                if(f==7)tramo(2930,2982);else tramo(2929,2939);
            }
            if(f==10||f==11){
                tomar(Frase<10.49?8:9);Focos=Bit(8)|Bit(9);
                Cursor=b;tramo(2935,2976);
            }
            if(f>=12){tomar(7);Focos=anteriores;tramo(2935,3170);}
            break;
        case 8:
            tomar(1);
            if(f==1)barrer(0,2499,1.04,1.89);
            if(f==2)Cursor=2500;
            if(f==3||f==4)Cursor=Entre(0,4999,3.08,4.82);
            if(f==5)Cursor=Picos[FMath::Clamp(int32((Frase-5.)*10.),0,8)];
            if(f==6||f==7)Cursor=Picos[4];
            if(f==8||f==9)Cursor=Picos[5];
            if(f==10)Cursor=Picos[6];
            if(f>=6&&f<=9)tramo(Picos[4],Picos[5]);
            if(f==10)tramo(Picos[5],Picos[6]);
            if(Frase>=14.68)Cursor=b-1;
            break;
        case 9:{
            constexpr int32 ra=1,la=2,rl=4,ll=8;
            if(f==2||f==3){Contacto=0;Positivos=ra;Focos=0;}
            if(f==4){tomar(0);Contacto=1;Positivos=la;Referencias=ra;}
            if(f==5){tomar(1);Contacto=3;Positivos=ll;Referencias=ra;}
            if(f==6){tomar(2);Contacto=3;Positivos=ll;Referencias=la;}
            if(f==7||f==8){
                constexpr int32 extremidad[3]={0,1,3};
                const int32 j=FMath::Clamp(int32(3.*(Frase-f)),0,2);
                tomar(3+j);Contacto=extremidad[j];Positivos=Bit(Contacto);
                Referencias=(ra|la|ll)^Positivos;
            }
            if(f==9){Contacto=2;Referencias=rl;}
            if(f==10)Focos=63;
            if(f==11||f==12){
                Contacto=4+(f==11?FMath::Clamp(int32(6.*(Frase-11.)),0,5):5);
                tomar(Contacto+2);Positivos=Bit(Contacto);
                Referencias=ra|la|ll;
            }
            break;}
        default:break;
        }
    }
    void Preparar(int32 k){
        Manual();
        if(!Disponible)return;
        Paso=FMath::Clamp(k,0,9);Explorando=false;Fuentes=false;
        Posteriores=Paso==6;Contacto=4;Siglas=false;
        constexpr EVista Vistas[10]={EVista::Doce,EVista::Tres,EVista::Comparar,EVista::Comparar,
            EVista::Detalle,EVista::Detalle,EVista::Comparar,EVista::Doce,EVista::Diez,EVista::Doce};
        constexpr int32 Canales[10]={1,1,1,7,7,7,8,7,1,6};
        constexpr int32 Marcas[10]={1,1,0,1,2,2,3,2,1,1};
        Vista=Vistas[Paso];Canal=Canales[Paso];Cursor=R.Marcas[Marcas[Paso]].Muestra;
        Ventana(true);
    }
    void Cambiar(EVista nueva){
        Vista=nueva;Explorando=true;Fuentes=false;
        if(Vista==EVista::Comparar){
            if(Canal==9)Posteriores=true;
            if(Canal==1)Posteriores=false;
            if(Canal!=Terna(0)&&Canal!=Terna(1)&&Canal!=Terna(2))Canal=Terna(0);
        }
        Ventana(true);
    }
    void Zoom(double delta){
        if(delta==0.||!Disponible)return;
        Manual();
        if(delta>0.)Cambiar(Vista==EVista::Diez?EVista::Tres:EVista::Detalle);
        else Cambiar(Largo()==500?EVista::Tres:EVista::Diez);
    }
    void Ir(int32 n){
        Cursor=FMath::Clamp(n,0,4999);Explorando=true;Fuentes=false;Ventana();
    }
    bool OrdenLocal(const FString& k,double fraccion){
        using namespace AstraECGLector;
        if(k==TEXT("reintentar")){Disponible=R.Cargar();Preparar(Paso);return true;}
        if(!Disponible)return false;
        if(k==TEXT("antes")){Preparar(Paso-1);return true;}
        if(k==TEXT("despues")){Preparar(Paso==9?0:Paso+1);return true;}
        if(k==TEXT("ejemplo")){Preparar(Paso);return true;}
        if(k==TEXT("origen")){Fuentes=!Fuentes;return true;}
        if(k==TEXT("siglas")&&Paso==7){Siglas=!Siglas;Explorando=false;Fuentes=false;return true;}
        if(k==TEXT("doce")){Cambiar(EVista::Doce);return true;}
        if(k==TEXT("trio")){Cambiar(EVista::Comparar);return true;}
        if(k==TEXT("otrotrio")){
            Posteriores=!Posteriores;Canal=7;Cambiar(EVista::Comparar);return true;
        }
        if(k==TEXT("uno")){Cambiar(EVista::Detalle);return true;}
        if(k==TEXT("tres")){Cambiar(EVista::Tres);return true;}
        if(k==TEXT("diez")){Cambiar(EVista::Diez);return true;}
        if(k==TEXT("retroceder")){Ir(Cursor-1);return true;}
        if(k==TEXT("avanzar")){Ir(Cursor+1);return true;}
        if(k==TEXT("reloj")){
            Ir(FMath::RoundToInt32(4999.*fraccion));return true;
        }
        for(int32 i=0;i<10;++i){
            if(k==ConNumero(TEXT("paso."),i)){Preparar(i);return true;}
            if(k==ConNumero(TEXT("electrodo."),i)){
                Preparar(9);Contacto=i;
                constexpr int32 DerivacionIlustrada[10]={1,0,1,2,6,7,8,9,10,11};
                Canal=DerivacionIlustrada[i];return true;
            }
        }
        for(int32 i=0;i<4;++i)if(k==ConNumero(TEXT("marca."),i)){Ir(R.Marcas[i].Muestra);return true;}
        for(int32 i=0;i<12;++i){
            if(k==ConNumero(TEXT("canal."),i)||k==ConNumero(TEXT("tabla."),i)){
                Canal=i;
                if(Vista==EVista::Doce)Cambiar(EVista::Tres);
                else if(Vista==EVista::Comparar)Cambiar(EVista::Detalle);
                else{Explorando=true;Fuentes=false;}
                return true;
            }
            // La posición horizontal de cada muestra es j/n. El extremo
            // derecho coincide con el borde excluido y se recorta al último dato.
            for(int32 fila=0;fila<(Vista==EVista::Diez?2:1);++fila){
                if(k!=ConNumero(TEXT("trazo."),i+12*fila))continue;
                if(Vista==EVista::Comparar&&i!=Terna(0)&&i!=Terna(1)&&i!=Terna(2))return false;
                if(Vista!=EVista::Comparar&&Vista!=EVista::Doce&&Canal!=i)return false;
                const int32 n=Vista==EVista::Diez?2500:Largo();
                Canal=i;Ir(Inicio+fila*n+FMath::Clamp(FMath::RoundToInt32(fraccion*n),0,n-1));
                return true;
            }
        }
        return false;
    }

    // Formato proporcional en todas las celdas. Los cuatro lotes de líneas
    // recorren los bordes de ida y vuelta para no dibujar diagonales interiores.
    static void Reticula(const FMarco& m,double x,double y,double q,int32 nx,int32 ny,int32 origen){
        using namespace AstraECGLector;
        const double w=nx*q,h=ny*q;
        for(int32 dir=0;dir<2;++dir)for(int32 grande=0;grande<2;++grande){
            const int32 n=dir==0?nx:ny;
            TArray<FVector2D> lineas;lineas.Reserve(2*(n+1));
            bool volver=false;
            for(int32 j=0;j<=n;++j){
                const bool mayor=(j-(dir==0?0:origen))%5==0;
                if(mayor!=(grande==1))continue;
                for(int32 lado=0;lado<2;++lado){
                    const double a=(volver?1-lado:lado);
                    lineas.Add(m.Punto(x+(dir==0?j*q:a*w),y+(dir==0?a*h:j*q)));
                }
                volver=!volver;
            }
            m.Trazo(lineas,grande?Mayor:Cuadro,grande?.86:.55);
        }
        const double cero=y+origen*q;
        m.Linea2(x,cero,x+w,cero,0xAF7274,1.);
    }
    static void Pulso(const FMarco& m,double x,double cero,double q){
        using namespace AstraECGLector;
        // Calibrador dibujado, 1 mV × 200 ms. No es parte del archivo.
        TArray<FVector2D> linea;
        linea.Add(m.Punto(x,cero));linea.Add(m.Punto(x+q,cero));
        linea.Add(m.Punto(x+q,cero-10*q));linea.Add(m.Punto(x+6*q,cero-10*q));
        linea.Add(m.Punto(x+6*q,cero));linea.Add(m.Punto(x+7*q,cero));
        m.Trazo(linea,Regla,1.8);
    }
    // Los cinco pasos horizontales y los diez verticales se cuentan con la
    // misma función en el calibrador del papel y en su ampliación lateral.
    double CuentaEscala()const{
        const int32 f=Voz();
        if(f<3)return 0.;
        if(f==3)return 5.*Avance(3.07,3.94);
        if(f==4)return 5.;
        if(f==5||f==6)return 1.;
        if(f==7)return 1.+4.*Avance(7.05,7.88);
        if(f==8)return 10.*Avance(8.05,8.95);
        if(f==9)return 10.;
        if(f==10)return 1.;
        return f==11?5.:5.*Avance(12.,12.78);
    }
    void Cuadros(const FMarco& m,double x,double y,double q,double cuenta,bool vertical)const{
        constexpr uint32 relleno[2]={0x67CCB2,0xFFE09B};
        constexpr uint32 frente[2]={0x016E66,0x984619};
        const int32 n=vertical?10:5;
        for(int32 j=0;j<n;++j){
            const double u=FMath::Clamp(cuenta-j,0.,1.);
            if(u<.001)continue;
            const double a=x+(vertical?0.:j*q),b=y+(vertical?-(j+u)*q:0.);
            m.Caja(a,b,vertical?q:q*u,vertical?q*u:q,relleno[j%2],.92f);
            if(q>15.&&u>.78)m.Txt(a,b+.04*q,q,ConNumeroLocal(j+1),q*.48,frente[j%2],true,1);
        }
    }
    static FString ConNumeroLocal(int32 n){return AstraECGLector::ConNumero(TEXT(""),n);}
    void Escalon(const FMarco& m,double x,double cero,double q)const{
        const double margen=x+q;
        Reticula(m,margen,cero-10*q,q,5,10,10);
        if(Voz()>=3&&Voz()<=10){
            const bool vertical=Voz()>=8;
            Cuadros(m,margen,vertical?cero:cero-10*q,q,CuentaEscala(),vertical);
        }
        Pulso(m,x,cero,q);
    }
    bool CeldaActiva(int32 canal,int32 desde,int32 n)const{
        if(!Atiende(canal))return false;
        if(Vista!=EVista::Diez)return true;
        if((Voz()>=3&&Voz()<=6)||Voz()==9)return true;
        return Cursor>=desde&&Cursor<desde+n;
    }
    bool DestacarValor()const{
        const int32 f=Voz();
        return (Paso==0&&f>=8)||(Paso==3&&(f>=1&&f<=10))||
            (Paso==4&&f>=6)||(Paso==5&&f<=6)||(Paso==6&&f>=8&&f<=14)||
            (Paso==8&&f>=14);
    }
    void NivelV2(const FMarco& m,double dx,double y0,double q,double ancho)const{
        using namespace AstraECGLector;
        const int32 f=Voz();
        const bool tiempo=Paso==5&&f>=7&&f<=10;
        const int32 a=R.Marcas[0].Muestra,c=R.Marcas[2].Muestra;
        const double xa=dx+(a-Inicio)*q/MuestrasCuadro,xc=dx+(c-Inicio)*q/MuestrasCuadro;
        const double ya=y0-R.Leer(a,7)*q/MicroCuadro,yc=y0-R.Leer(c,7)*q/MicroCuadro;
        if((Paso==4&&f>=7)||(Paso==5&&!tiempo)){
            const double final=dx+ancho-1.5*q;
            if(Paso!=4||f!=8)m.Linea2(xa,ya,final,ya,Colores[0],1.5);
            if(Paso!=4||f!=7)m.Linea2(xc,yc,final,yc,Colores[2],1.5);
            if(Paso==5||f>=10){
                const double inicial=(Paso==5&&(f==11||f==12))?y0-q:ya;
                if(inicial!=ya)m.Linea2(xa,inicial,final,inicial,Colores[1],1.7);
                m.Medir(final,yc,inicial,false,Tinta);
            }
        }
    }
    void PicosEnPapel(const FMarco& m,double dx,double y0,double q,double arriba,double pie,int32 desde,int32 n)const{
        using namespace AstraECGLector;
        const int32 f=Voz();
        auto sitio=[&](int32 i){return dx+(i-desde)*q/MuestrasCuadro;};
        if(f>=5&&f<=10){
            for(int32 j=0;j<9;++j){
                const int32 i=Picos[j];
                if(i<desde||i>=desde+n)continue;
                if(f==5&&i>Cursor)continue;
                if(f>=6&&f<=9&&j!=4&&j!=5)continue;
                if(f==10&&j!=5&&j!=6)continue;
                const double px=sitio(i),py=y0-R.Leer(i,1)*q/MicroCuadro;
                const uint32 tinta=desde==0?Colores[0]:Colores[2];
                m.Mira(px,py,6.,tinta);
                m.Caja(px+8.,arriba+2.,18.,18.,tinta);
                m.Txt(px+8.,arriba+2.,18.,ConNumeroLocal(j+1),10.3,Blanco,true,1);
            }
        }
        if(f>=6&&f<=10){
            const int32 iz=FMath::Max(desde,Desde),de=FMath::Min(desde+n,Hasta);
            if(iz<de){
                const double a=sitio(iz),b=sitio(de);
                m.Medir(a,pie-10.,b,true,Colores[1]);
                const double centro=FMath::Clamp(.5*(a+b),dx+45.,dx+n*q/MuestrasCuadro-45.);
                m.Txt(centro-45.,pie-32.,90.,FString::Printf(TEXT("%d ms"),(de-iz)*PasoMs),10.,Colores[1],true,1);
            }
        }
    }
    void PapelECG(const FMarco& m,double x,double y,double w,double h,
        int32 canal,int32 desde,int32 n,int32 fila=0)const{
        using namespace AstraECGLector;
        const bool grupo=Vista==EVista::Doce,uno=Vista==EVista::Detalle;
        const bool terna=Vista==EVista::Comparar,largo=Vista==EVista::Diez;
        const bool contiene=Cursor>=desde&&Cursor<desde+n;
        const bool foco=CeldaActiva(canal,desde,n);
        const bool elegido=Relato()?foco:(canal==Canal&&contiene&&!Referencia());
        const int32 nx=n/MuestrasCuadro,ny=AltoPapel(canal),origen=CeroPapel(canal);
        const double margen=grupo?25.:(largo?94.:70.);
        const double cab=grupo?23.:(largo?29.:42.);
        const double q=FMath::Min((w-margen)/nx,(h-cab-(grupo?4.:9.))/ny);
        const double ancho=nx*q,alto=ny*q;
        const double dx=x+(w-ancho)*.5,dy=y+cab+(h-cab-alto-(grupo?4.:9.))*.5;
        const double cero=dy+origen*q;
        const auto tx=[&](int32 i){return dx+(i-desde)*q/MuestrasCuadro;};
        const auto ty=[&](int32 i){return cero-R.Leer(i,canal)*q/MicroCuadro;};
        m.Caja(x,y,w,h,elegido?PapelAlt:Papel);
        m.Caja(x,y,w,grupo?2.:3.,elegido?Regla:0xEACCC9);
        Reticula(m,dx,dy,q,nx,ny,origen);
        const int32 iz=FMath::Max(desde,Desde),de=FMath::Min(desde+n-1,Hasta);
        const bool zona=foco&&iz<de;
        const bool antesJ=Paso==4&&(Voz()==2||Voz()==3);
        if(foco){
            m.Borde(x+1.,y+1.,w-2.,h-2.,Regla,2.2);
            m.Caja(x+3.,y+3.,grupo?36.:41.,grupo?17.:20.,Oro);
            if(DestacarValor()&&contiene)m.Caja(x+w-101.,y+3.,97.,grupo?17.:20.,Oro);
            if(zona&&Paso!=8){
                m.Caja(tx(iz),dy,FMath::Max(1.,tx(de)-tx(iz)),alto,antesJ?0x99CFFF:0xFFD383,antesJ?.38f:.24f);
            }
        }
        const double t=grupo?10.3:12.4;
        m.Txt(x+9.,y+4.,45.,Nombres[canal],t,elegido?Regla:Tinta,true);
        if(contiene){
            m.Txt(x+55.,y+4.,w-64.,Micro(R.Leer(Cursor,canal)),t,elegido?Regla:Tinta2,true,2);
        }
        if(largo){
            const FString intervalo=fila==0?TEXT("0 a 5 s  ·  primera mitad"):TEXT("5 a 10 s  ·  continuación");
            m.Txt(x+115,y+4,w-230.,intervalo,11.6,Tinta2,true,1);
        }
        if(!grupo){
            const double hueco=dx-x;
            if(hueco>=80.&&!largo){
                const double origenPulso=x+(hueco-7*q)*.5;
                if(Paso==1&&Relato()){
                    Escalon(m,origenPulso,cero,q);
                    if(Voz()>=11){
                        const double u=dx+5*q,v=cero+10*q;
                        m.Borde(u,v-5*q,5*q,5*q,Regla);
                        Cuadros(m,u,v,q,CuentaEscala(),true);
                    }
                }else Pulso(m,origenPulso,cero,q);
                m.Txt(x+3.,cero-10*q-25.,hueco-6.,TEXT("1 mV"),10.,Regla,true,1);
                m.Txt(x+3.,cero+6.,hueco-6.,TEXT("200 ms"),10.,Regla,true,1);
                m.Txt(x+3.,cero+31.,hueco-6.,TEXT("Calibrador"),9.7,Tinta2,false,1);
            }
            if(hueco>=31.){
                for(int32 mv=-2;mv<=1;++mv){
                    if(origen-mv*10>=ny||origen-mv*10<=0)continue;
                    const FString et=mv==0?FString(TEXT("0")):FString::Printf(TEXT("%+d"),mv);
                    m.Txt(dx+ancho+2.,cero-mv*10*q-8.,hueco-4.,et,10.4,Tinta2,true,1);
                }
                m.Txt(dx+ancho+2.,dy-4.,hueco-4.,TEXT("mV"),9.5,Tinta2,true,1);
            }
        }
        const int32 actual=LetraActual();
        if((uno||terna)&&actual>=0&&contiene){
            static const TCHAR* const Fase[4]={TEXT("A   Antes del QRS"),TEXT("B   QRS"),TEXT("C   Zona ST"),TEXT("D   Onda T")};
            m.Txt(x+51.,y+5.,w-161.,Fase[actual],10.7,Colores[actual],true,1);
        }
        const bool marcas=uno||terna||Vista==EVista::Tres;
        if(marcas){
            for(int32 k=0;k<4;++k){
                const int32 i=R.Marcas[k].Muestra;
                if(i<desde||i>=desde+n)continue;
                const double mx=tx(i);
                m.Caja(mx-.55,dy,1.1,alto,Colores[k],.43f);
                m.Caja(mx-6.5,dy-17.,13.,17.,Colores[k]);
                m.Txt(mx-6.,dy-16.,12.,Letras[k],8.8,Blanco,true,1);
            }
        }
        if(foco&&Paso==3&&Voz()>=1&&Voz()<=10){
            const double a=tx(Cursor),b=ty(Cursor),z=a+3.7*q;
            const uint32 signo=b<cero?Colores[2]:Colores[1];
            m.Linea2(a,b,z,b,signo,1.45);m.Medir(z,cero,b,false,signo);
            for(int32 j=1;j<=27;++j){
                const double v=cero+(b<cero?-j:j)*q;
                if((b<cero&&v<b)||(b>=cero&&v>b))break;
                const double r=j%5==0?4.:2.;m.Linea2(z-r,v,z+r,v,signo,1.3);
            }
        }
        if(foco&&(Paso==4||Paso==5))NivelV2(m,dx,cero,q,ancho);
        if(foco&&((Paso==3&&Voz()==11)||(Paso==4&&Voz()==13)||(Paso==5&&Voz()>=7&&Voz()<=10))){
            const double xa=tx(R.Marcas[0].Muestra),xb=tx(R.Marcas[Paso==3?1:2].Muestra);
            m.Medir(xa,dy+alto-10.,xb,true,Colores[1]);
            if(Paso==5){
                const double t6=tx(3000);
                m.Linea2(t6,dy+alto-48.,t6,dy+alto-5.,Colores[1],1.5);
                m.Txt(t6+18.,dy+alto-38.,52.,TEXT("6 s"),10.,Colores[1],true);
            }
        }
        if(contiene)m.Caja(tx(Cursor)-.7,dy,1.4,alto,Regla,.82f);
        // Cada vértice es una muestra real. Todos los originales, también
        // cuando varias muestras consecutivas comparten píxel de salida.
        TArray<FVector2D> onda;onda.Reserve(n);
        for(int32 i=desde;i<desde+n;++i)onda.Add(m.Punto(tx(i),ty(i)));
        m.Trazo(onda,Tinta,grupo?1.18:1.77);
        if(zona&&Paso!=8&&(!(Paso==4||Paso==5)||(Voz()<6&&Paso==4))){
            TArray<FVector2D> seleccion;seleccion.Reserve(de-iz+1);
            for(int32 i=iz;i<=de;++i)seleccion.Add(m.Punto(tx(i),ty(i)));
            m.Trazo(seleccion,antesJ?Colores[0]:Regla,grupo?2.1:2.72);
        }
        if(marcas){
            for(int32 k=0;k<4;++k){
                const int32 i=R.Marcas[k].Muestra;
                if(i>=desde&&i<desde+n){
                    m.Caja(tx(i)-3.5,ty(i)-3.5,7.,7.,Papel);
                    m.Caja(tx(i)-2.5,ty(i)-2.5,5.,5.,Colores[k]);
                }
            }
        }
        if(contiene){
            const double a=tx(Cursor),b=ty(Cursor);
            const double radio=grupo?3.2:5.;
            m.Caja(a-radio,b-radio,2.*radio,2.*radio,Regla);
            m.Caja(a-radio*.48,b-radio*.48,.96*radio,.96*radio,Blanco);
        }
        if(foco&&contiene&&!antesJ&&!(Paso==1&&Voz()>0)&&
            !(Paso==8&&Voz()>=3&&Voz()<=10)&&!(Paso==4&&Voz()==6)){
            const int32 i=Recorrido>=0?Recorrido:Cursor;
            m.Mira(tx(i),ty(i),grupo?5.8:7.8,Colores[1]);
        }
        if(Relato()&&Paso==8)PicosEnPapel(m,dx,cero,q,dy,dy+alto,desde,n);
        if(!grupo&&!largo&&!terna&&!uno){
            m.Txt(dx,y+3.,ancho,Segundos(desde)+TEXT("    a    ")+Segundos(desde+n),10.9,Tinta2,true,1);
        }
        m.Hit(dx,dy,ancho,alto,ConNumero(TEXT("trazo."),canal+fila*12));
    }

    bool Columna(int32 k)const{
        if(!Relato()||(k!=0&&k!=2))return false;
        const int32 f=Voz();
        if(Paso==4)return (f==7&&k==0)||(f==8&&k==2)||(f>=9&&f<=13);
        if(Paso==5){
            if(f==8)return k==0;
            if(f==9||f==11||f==12)return k==2;
            if(f==1||f==2)return Cursor==R.Marcas[k].Muestra;
            return f>=3;
        }
        return false;
    }
    void Tabla(const FMarco& m,double x,double y,double w,double h)const{
        using namespace AstraECGLector;
        const double paso=(w-20.)/6.;
        m.Caja(x,y,w,h,Panel);m.Caja(x,y,w,3.,Menta);
        m.Txt(x+16.,y+10.,w-185.,TEXT("Doce medidas en cada instante"),14.1,Blanco,true);
        m.Txt(x+w-158.,y+13.,145.,TEXT("microvoltios  ·  µV"),10.9,Menta,true,2);
        m.Txt(x+10.,y+47.,paso,TEXT("Vista"),10.6,Tenue,true,1);
        for(int32 k=0;k<5;++k){
            const double a=x+10.+paso*(k+1);
            const int32 pos=k==4?Cursor:R.Marcas[k].Muestra;
            m.Caja(a+2.,y+40.,paso-4.,44.,k==4?Menta:Recinto);
            if(Columna(k)){
                const bool tiempo=(Paso==4&&Voz()==13)||(Paso==5&&Voz()>=7&&Voz()<=10);
                m.Borde(a+2.,y+40.,paso-4.,44.,k==0?Azul:Menta,2.2);
                if(tiempo)m.Caja(a+5.,y+60.,paso-10.,21.,Oro,.21f);
            }
            m.Txt(a+4.,y+43.,paso-8.,k==4?TEXT("Cursor"):Letras[k],10.6,k==4?Tinta:Blanco,true,1);
            m.Txt(a+4.,y+62.,paso-8.,Segundos(pos),9.7,k==4?Tinta:Tenue,false,1);
            if(k<4)m.Hit(a+2.,y+40.,paso-4.,44.,ConNumero(TEXT("marca."),k));
        }
        const double salto=(h-94.)/12.;
        for(int32 c=0;c<12;++c){
            const double b=y+90.+salto*c;
            const bool fila=c==Canal;
            m.Caja(x+10.,b,w-20.,salto-1.,fila?0x1C494D:(c%2?Recinto:Panel));
            if(Relato()&&fila&&Paso==4&&Voz()==6)m.Borde(x+10.,b,w-20.,salto-1.,Oro);
            m.Txt(x+10.,b+4.,paso,Nombres[c],11.3,fila?Menta:Blanco,true,1);
            for(int32 k=0;k<5;++k){
                const int32 pos=k==4?Cursor:R.Marcas[k].Muestra;
                const bool ac=(Paso==4||Paso==5)&&!Explorando&&c==7&&(k==0||k==2);
                if(ac&&Columna(k)){
                    m.Caja(x+12.+paso*(k+1),b+1.,paso-4.,salto-3.,Oro,.14f);
                    m.Borde(x+12.+paso*(k+1),b+1.,paso-4.,salto-3.,Oro,1.8);
                }
                m.Txt(x+14.+paso*(k+1),b+4.,paso-8.,Micro(R.Leer(pos,c),false),11.2,
                    ac?Oro:(k==4?Menta:(fila?Blanco:Tenue)),fila||k==4,1);
            }
            m.Hit(x+10.,b,w-20.,salto-1.,ConNumero(TEXT("tabla."),c));
        }
    }

    void Izquierda(const FMarco& m)const{
        using namespace AstraECGLector;
        constexpr double x=12.,y=100.,w=992.,h=436.;
        m.Txt(x,13.,153.,TEXT("Electrocardiograma"),12.5,Menta,true);
        m.Boton(177.,9.,116.,34.,TEXT("12 vistas"),TEXT("doce"),Vista==EVista::Doce);
        m.Boton(297.,9.,129.,34.,TEXT("Comparar"),TEXT("trio"),Vista==EVista::Comparar);
        m.Boton(430.,9.,74.,34.,TEXT("1 s"),TEXT("uno"),Vista==EVista::Detalle);
        m.Boton(508.,9.,74.,34.,TEXT("3 s"),TEXT("tres"),Vista==EVista::Tres);
        m.Boton(586.,9.,74.,34.,TEXT("10 s"),TEXT("diez"),Vista==EVista::Diez);
        if(Vista==EVista::Comparar){
            m.Boton(672.,9.,160.,34.,Posteriores?TEXT("Ver II, V2 y V3"):TEXT("Ver V2, V3 y V4"),TEXT("otrotrio"),false,10.5,Azul);
        }else{
            m.Txt(672.,16.,160.,TEXT("25 mm/s  ·  10 mm/mV"),10.6,Tenue,true,1);
        }
        m.Boton(843.,9.,161.,34.,Explorando?TEXT("Volver al ejemplo"):TEXT("Reiniciar paso"),TEXT("ejemplo"),false,10.9,Explorando?Oro:Tenue);
        constexpr double paso=(w+4.)/12.;
        for(int32 c=0;c<12;++c){
            m.Boton(x+paso*c,53.,paso-4.,34.,Nombres[c],ConNumero(TEXT("canal."),c),Relato()?Atiende(c):Canal==c&&!Referencia(),12.3,
                c>=6?Azul:Blanco);
        }
        if(Vista==EVista::Doce){
            // Cuatro columnas, cada una con las mismas 1.500 muestras.
            for(int32 c=0;c<12;++c){
                const double cw=(w+4.)*.25,ch=(h+4.)/3.;
                PapelECG(m,x+(c/3)*cw,y+(c%3)*ch,cw-4.,ch-4.,c,Inicio,1500);
            }
        }else if(Vista==EVista::Comparar){
            for(int32 k=0;k<3;++k){
                const double cw=(w+4.)/3.;
                PapelECG(m,x+k*cw,y,cw-4.,h,Terna(k),Inicio,500);
            }
        }else if(Vista==EVista::Detalle){
            PapelECG(m,x,y,360.,h,Canal,Inicio,500);
            Tabla(m,x+366.,y,w-366.,h);
        }else if(Vista==EVista::Diez){
            for(int32 k=0;k<2;++k)PapelECG(m,x,y+220*k,w,216.,Canal,k*2500,2500,k);
        }else{
            PapelECG(m,x,y,w,h,Canal,Inicio,1500);
        }

        // La tira completa permite llegar a cualquier muestra sin perder la ventana.
        constexpr double iz=213.,an=665.;
        const double a=iz+an*Inicio/5000.,b=iz+an*(Inicio+Largo())/5000.;
        m.Caja(x,546.,w,79.,Panel);
        const FString lectura=Referencia()?FString(TEXT("RL   Control de ruido")):FString(Nombres[Canal])+TEXT("   ")+Micro(R.Leer(Cursor,Canal));
        m.Txt(x+11.,552.,193.,lectura,14.8,Menta,true);
        m.Txt(x+11.,584.,181.,Segundos(Cursor)+TEXT("  ·  ")+ConNumero(TEXT("muestra "),Cursor),10.6,Blanco,true);
        if(Vista==EVista::Diez){
            m.Txt(iz,551.,an,TEXT("Los 10 segundos completos  ·  tocá abajo para mover el cursor"),10.6,Tenue,true,1);
        }else{
            const FString r=Segundos(Inicio)+TEXT("   a   ")+Segundos(Inicio+Largo());
            m.Txt(iz,551.,an,r+TEXT("     ·     tocá la escala para cambiar de intervalo"),10.6,Tenue,true,1);
        }
        m.Caja(iz,580.,an,9.,Linea);
        m.Caja(a,578.,b-a,13.,0x398F85);
        for(int32 s=0;s<=10;++s){
            const double u=iz+an*s/10.;
            m.Caja(u-.55,575.,1.1,19.,Tenue);
            m.Txt(u-16.,596.,32.,ConNumero(TEXT(""),s)+TEXT(" s"),9.6,Tenue,false,1);
        }
        const double px=iz+an*Cursor/4999.;
        m.Caja(px-1.8,573.,3.6,23.,Oro);
        m.Hit(iz,571.,an,43.,TEXT("reloj"));
        m.Boton(905.,555.,43.,59.,TEXT("−"),TEXT("retroceder"),false,16.,Blanco);
        m.Boton(952.,555.,43.,59.,TEXT("+"),TEXT("avanzar"),false,16.,Blanco);
        if(Relato()&&Paso==8){
            const int32 f=Voz();
            if(f==11)m.Borde(iz-7.,573.,an+14.,46.,Oro);
            if(f==13)m.Borde(903.,553.,94.,63.,Oro);
            if(f==14||f==15)m.Borde(903.,553.,47.,63.,Oro);
        }
        if(Relato()&&Paso==1&&(Voz()==4||Voz()==5))
            m.Borde(681.,11.,145.,29.,Oro);
    }

    void Puntos(const FMarco& m)const{
        using namespace AstraECGLector;
        const int32 k=LetraActual();
        m.Txt(1036.,399.,374.,FString(TEXT("Cursores docentes en "))+Nombres[Canal]+TEXT("  ·  µV"),11.4,Tenue,true);
        for(int32 j=0;j<4;++j){
            const double p=1036.+j*95.;
            const int32 indice=R.Marcas[j].Muestra;
            const bool foco=j==k;
            m.Caja(p,429.,90.,59.,foco?Menta:Recinto);
            m.Txt(p+5.,435.,80.,FString(Letras[j])+TEXT("  ")+Micro(R.Leer(indice,Canal),false),11.5,foco?Tinta:Blanco,true,1);
            m.Txt(p+5.,461.,80.,Segundos(indice),9.5,foco?Tinta:Tenue,false,1);
            m.Hit(p,429.,90.,59.,ConNumero(TEXT("marca."),j));
        }
    }
    static void MiniRegla(const FMarco& m,bool ejercicio){
        using namespace AstraECGLector;
        constexpr double ax=1048.,ay=290.,q=17.;
        m.Caja(ax-5.,ay-5.,5*q+10.,5*q+10.,Papel);
        for(int32 i=0;i<=5;++i){
            m.Linea2(ax+i*q,ay,ax+i*q,ay+5*q,Mayor,.87);
            m.Linea2(ax,ay+i*q,ax+5*q,ay+i*q,Mayor,.87);
        }
        if(ejercicio){
            const double a=ay+5*q-.65*q,c=ay+5*q-2.85*q;
            m.Linea2(ax,a,ax+5*q,a,Colores[0],2.);
            m.Linea2(ax,c,ax+5*q,c,Colores[2],2.);
            m.Linea2(ax+2.5*q,c,ax+2.5*q,a,Tinta,2.);
            m.Txt(1152.,282.,249.,TEXT("V2   ·   altura en papel"),11.,Tenue,true);
            m.Txt(1152.,313.,249.,TEXT("C     +285 µV"),12.,Menta,true);
            m.Txt(1152.,346.,249.,TEXT("A       +65 µV"),12.,Azul,true);
        }else{
            m.Caja(ax,ay+4*q,q,q,Regla,.76f);
            m.Txt(1152.,282.,249.,TEXT("Cuadro pequeño"),11.,Menta,true);
            m.Txt(1152.,311.,249.,TEXT("40 ms de ancho"),11.5,Blanco,true);
            m.Txt(1152.,344.,249.,TEXT("100 µV de alto"),11.5,Blanco,true);
        }
    }

    void EscalaGrande(const FMarco& m)const{
        using namespace AstraECGLector;
        const int32 f=Voz();
        m.Txt(1036.,110.,374.,TEXT("Cómo contar los cuadros"),16.8,Blanco,true);
        const FString guia=f==0?TEXT("Mirá II. El papel avanza con el tiempo hacia la derecha. La altura representa voltaje."):
            f<=2?TEXT("El visor añade este escalón de control a la izquierda. Es una referencia de escala."):
            f<=7?TEXT("Seguí el lado superior de izquierda a derecha. Cada división mide el mismo tiempo."):
            f<=10?TEXT("Leé la altura desde la base. Los cuadros verticales miden cambios de voltaje."):
            TEXT("Las líneas más gruesas encierran un cuadrado de cinco divisiones por lado.");
        m.Frase(1036.,150.,374.,guia,12.1,Blanco,4);
        const double q=20.,x=1059.,y=458.;
        m.Caja(1036.,246.,145.,221.,Papel);
        if(f<11){
            Escalon(m,x-q,y,q);
        }else{
            Reticula(m,x,y-10*q,q,5,10,10);
            m.Borde(x,y-5*q,5*q,5*q,Regla,2.4);
            Cuadros(m,x,y,q,CuentaEscala(),true);
        }
        const bool ancho=f>=3&&f<=7;
        const double n=CuentaEscala();
        const int32 cuenta=FMath::Clamp(FMath::RoundToInt32(n+.499),0,10);
        if(f>=3){
            if(ancho)m.Medir(x,y-10*q-7.,x+n*q,true,Oro);
            else m.Medir(x-7.,y,y-n*q,false,Oro);
        }
        m.Txt(1196.,250.,214.,f<3?TEXT("CALIBRADOR"):ancho?TEXT("TIEMPO   →"):TEXT("VOLTAJE   ↑"),11.7,Azul,true);
        FString valor,calculo,resultado;
        if(f<=2){valor=TEXT("II");calculo=TEXT("200 ms de ancho");resultado=TEXT("1 mV de alto");}
        else if(f==3||f==7){valor=FString::Printf(TEXT("%d de 5"),cuenta);
            calculo=f==3?TEXT("cuadros pequeños"):FString::Printf(TEXT("%d × 40 ms"),cuenta);
            resultado=f==3?TEXT("1 mm por cuadro"):FString::Printf(TEXT("%d ms"),40*cuenta);}
        else if(f==4){valor=TEXT("25 mm/s");calculo=TEXT("25 cuadros en 1 s");resultado=TEXT("1 s = 1000 ms");}
        else if(f==5||f==6){valor=TEXT("1 cuadro");calculo=TEXT("1000 ms ÷ 25");resultado=TEXT("40 ms");}
        else if(f<=9){valor=FString::Printf(TEXT("%d de 10"),cuenta);calculo=TEXT("cuadros pequeños");resultado=f==9?TEXT("1 mV"):TEXT("Desde la base");}
        else if(f==10){valor=TEXT("1 cuadro");calculo=TEXT("1000 µV ÷ 10");resultado=TEXT("100 µV");}
        else{valor=TEXT("1 grande");calculo=FString::Printf(TEXT("%d × 100 µV"),cuenta);resultado=FString::Printf(TEXT("%d µV"),100*cuenta);}
        m.Txt(1196.,282.,214.,valor,20.,Menta,true);
        m.Txt(1196.,337.,214.,calculo,13.,Blanco,true);
        m.Caja(1196.,381.,214.,1.,Linea);
        m.Txt(1196.,396.,214.,resultado,17.,Oro,true);
        m.Frase(1036.,499.,374.,f>=11?TEXT("Un cuadro grande mide 200 ms de ancho y 500 µV de alto. El aumento conserva esa proporción."):
            TEXT("Las reglas valen para este registro a 25 mm/s y 10 mm/mV. La escala impresa en pantalla puede variar."),10.8,Tenue,3);
    }
    static void FraccionEnPapel(const FMarco& m,double x,double y,double tam,double d,bool vertical){
        // Cada tramo se pinta solo hasta su fracción real. Los bordes de la
        // cuadrícula permanecen visibles debajo de la regla de medida.
        for(int32 i=0;i<5;++i){
            const double u=FMath::Clamp(d-i,0.,1.);
            if(u<=.0001)continue;
            const double a=x+(vertical?0.:i*tam),b=y-(vertical?(i+u)*tam:0.);
            m.Caja(a,b,vertical?tam:tam*u,vertical?tam*u:tam,i%2?0xF1BE69:0x62C8B4,.9f);
            if(u>.97)m.Txt(a,b+1.,tam,ConNumeroLocal(i+1),10.4,AstraECGLector::Tinta,true,1);
        }
    }
    void Diferencia(const FMarco& m)const{
        using namespace AstraECGLector;
        const int32 f=Voz(),a=R.Marcas[0].Muestra,c=R.Marcas[2].Muestra;
        const int32 va=R.Leer(a,7),vc=R.Leer(c,7);
        const bool tiempo=f>=7&&f<=10,alternativa=f==11||f==12;
        const double q=24.,x=1046.,y=244.;
        m.Caja(x-5.,y-5.,5*q+10.,5*q+10.,Papel);
        Reticula(m,x,y,q,5,5,5);
        FString superior,centro,valor;
        if(tiempo){
            const int32 corte=3000;
            const double xa=x+(a-2920)*q/MuestrasCuadro,xc=x+(c-2920)*q/MuestrasCuadro;
            const double xs=x+4.*q;
            m.Linea2(xa,y,xa,y+5*q,Colores[0],2.);
            m.Linea2(xc,y,xc,y+5*q,Colores[2],2.);
            m.Linea2(xs,y,xs,y+5*q,Colores[1],1.6);
            if(f==8)m.Medir(xa,y+q*2.5,xa+(xs-xa)*Avance(8.06,8.9),true,Colores[0]);
            if(f==9){
                m.Medir(xa,y+q*2.5,xs,true,Colores[0]);
                m.Medir(xs,y+q*2.5,xs+(xc-xs)*Avance(9.05,9.8),true,Colores[2]);
            }
            if(f==10)FraccionEnPapel(m,xa,y+q*2.,q,4.5*Avance(10.04,10.9),false);
            superior=f==7?TEXT("A y C en la tabla"):f==8?TEXT("De A a 6 s"):f==9?TEXT("De 6 s a C"):TEXT("De A a C");
            if(f==7){centro=Segundos(a);valor=Segundos(c);}
            if(f==8){centro=TEXT("6000 − 5848");valor=FString::Printf(TEXT("%d ms"),(corte-a)*PasoMs);}
            if(f==9){centro=TEXT("6028 − 6000");valor=FString::Printf(TEXT("%d ms"),(c-corte)*PasoMs);}
            if(f==10){centro=FString::Printf(TEXT("%d + %d = %d ms"),(corte-a)*PasoMs,(c-corte)*PasoMs,(c-a)*PasoMs);valor=TEXT("4,5 cuadros");}
        }else{
            const double ya=y+5*q-q*va/MicroCuadro,yc=y+5*q-q*vc/MicroCuadro;
            const double ref=alternativa?y+4*q:ya;
            m.Linea2(x,ya,x+5*q,ya,Colores[0],2.);
            m.Linea2(x,yc,x+5*q,yc,Colores[2],2.);
            if(alternativa)m.Linea2(x,ref,x+5*q,ref,Colores[1],2.);
            if(f>=2)m.Medir(x+q*1.5,ref,yc,false,Tinta);
            if(f==6)FraccionEnPapel(m,x+q*2.,ya,q,2.2*Avance(6.06,6.9),true);
            superior=alternativa?TEXT("Referencia supuesta"):TEXT("V2   ·   voltaje");
            if(f<2||f>=13){centro=FString(TEXT("C    "))+Micro(vc);valor=FString(TEXT("A    "))+Micro(va);}
            else if(f==2||f==3){centro=FString::Printf(TEXT("%d − %d"),vc,va);valor=f==2?TEXT("¿Cuántos µV?"):Micro(vc-va);}
            else if(f<=5){centro=TEXT("220 µV ÷ 1000");valor=TEXT("0,22 mV");}
            else if(f==6){centro=TEXT("220 µV ÷ 100");valor=TEXT("2,2 cuadros");}
            else{centro=TEXT("285 − 100");valor=f==11?TEXT("¿Qué cambia?"):Micro(vc-MicroCuadro);}
        }
        m.Txt(1192.,237.,216.,superior,11.9,Tenue,true);
        m.Txt(1192.,277.,216.,centro,13.6,Menta,true);
        m.Txt(1192.,319.,216.,valor,16.4,f<2||f>=13?Azul:Oro,true);
    }
    // Ventana de las muestras originales. Se mantiene la razón de 40 ms
    // por 100 µV, también al subdividir el papel para el detalle de V4.
    void Ampliar(const FMarco& m,int32 canal,int32 a,int32 b,int32 techo,int32 piso,
        int32 muestra,int32 division,double y)const{
        using namespace AstraECGLector;
        const double nx=double(b-a)/division,ny=double(techo-piso)/(division*5.);
        const double q=FMath::Min(245./nx,110./ny);
        const double x=1047.+(245.-nx*q)*.5;
        const auto tx=[&](int32 i){return x+q*(i-a)/division;};
        const auto ty=[&](int32 i){return y+q*(techo-R.Leer(i,canal))/(division*5.);};
        m.Caja(x-4.,y-4.,nx*q+8.,ny*q+8.,Papel);
        for(int32 i=0;i<=int32(nx);++i)m.Linea2(x+i*q,y,x+i*q,y+ny*q,i%5==0?Mayor:Cuadro,.76);
        for(int32 i=0;i<=int32(ny);++i)m.Linea2(x,y+i*q,x+nx*q,y+i*q,i%5==0?Mayor:Cuadro,.76);
        TArray<FVector2D> trazo;trazo.Reserve(b-a+1);
        for(int32 i=a;i<=b;++i)trazo.Add(m.Punto(tx(i),ty(i)));
        m.Trazo(trazo,Regla,2.);
        if(canal==9){
            const int32 d=R.Marcas[3].Muestra;
            m.Mira(tx(d),ty(d),4.6,Colores[3]);m.Mira(tx(d-6),ty(d-6),4.6,Colores[1]);
        }
        if(muestra>=a&&muestra<=b)m.Mira(tx(muestra),ty(muestra),6.1,Colores[1]);
        m.Txt(1306.,y+1.,102.,TEXT("División"),11.4,Tenue,true);
        m.Txt(1306.,y+31.,102.,FString::Printf(TEXT("%d ms"),2*division),13.,Azul,true);
        m.Txt(1306.,y+62.,102.,FString::Printf(TEXT("%d µV"),5*division),13.,Menta,true);
    }
    void CompararSignos(const FMarco& m)const{
        using namespace AstraECGLector;
        const bool dos=Paso==0;
        const int32 marca=R.Marcas[1].Muestra;
        const double cero=1284.;
        m.Txt(1036.,229.,374.,Segundos(marca)+TEXT("    ·    desde cero"),11.4,Tenue,true);
        for(int32 j=0;j<(dos?2:3);++j){
            const int32 canal=j==0?1:6+j;
            const int32 voltaje=R.Leer(marca,canal);
            const bool hacia=voltaje>=0;
            const double y=270.+39.*j;
            const uint32 co=hacia?Menta:Oro;
            m.Txt(1036.,y-12.,36.,Nombres[canal],12.4,Blanco,true);
            m.Txt(1073.,y-12.,100.,Micro(voltaje),11.7,co,true);
            const double final=cero+voltaje*.041;
            m.Linea2(cero,y-13.,cero,y+13.,Tenue,1.);
            m.Linea2(cero,y,final,y,co,3.);
            const double cuello=final+(hacia?-6.:6.);
            m.Linea2(cuello,y-5.,final,y,co,2.);m.Linea2(cuello,y+5.,final,y,co,2.);
        }
        m.Txt(1176.,dos?338.:369.,224.,TEXT("−                 0                 +"),11.,Tenue,true,1);
    }
    void DistanciaAB(const FMarco& m)const{
        using namespace AstraECGLector;
        const int32 a=R.Marcas[0].Muestra,b=R.Marcas[1].Muestra;
        const double lado=52.,x=1052.,y=267.;
        m.Caja(x-4.,y-4.,3.*lado+8.,lado+8.,Papel);
        Reticula(m,x,y,lado,3,1,1);
        FraccionEnPapel(m,x,y,lado,double(b-a)/MuestrasCuadro*Avance(11.08,11.85),false);
        m.Txt(x-10.,y-28.,40.,TEXT("A"),11.2,Azul,true);
        m.Txt(x+1.5*lado-7.,y-28.,40.,TEXT("B"),11.2,Oro,true);
        m.Txt(1228.,253.,180.,TEXT("1,5 cuadros"),14.,Blanco,true);
        m.Txt(1228.,287.,180.,FString::Printf(TEXT("%d ms"),(b-a)*PasoMs),18.,Menta,true);
        m.Txt(1036.,345.,374.,TEXT("Dos cursores de práctica dentro del latido"),11.4,Tenue,true);
    }
    void PicosPanel(const FMarco& m)const{
        using namespace AstraECGLector;
        const int32 f=Voz(),b=R.Marcas[1].Muestra;
        if(f>=11){
            m.Txt(1036.,224.,374.,TEXT("II   ·   2 ms entre muestras"),11.4,Tenue,true);
            for(int32 i=0;i<7;++i){
                const int32 pos=b-4+i;
                const int32 u=R.Leer(pos,1);
                const double x=1037.+i*53.;
                const double alto=u*.065;
                const uint32 color=pos==Cursor?Oro:(pos==b?Menta:Azul);
                m.Caja(x+15.,347.-alto,20.,alto,color,pos==Cursor?1.f:.62f);
                m.Txt(x,320.-alto,50.,ConNumeroLocal(u),10.,color,true,1);
                m.Txt(x,350.,50.,ConNumeroLocal(pos),9.9,Blanco,false,1);
            }
            m.Txt(1036.,376.,374.,TEXT("Arriba, µV. Abajo, número de muestra."),10.4,Tenue);
        }else if(f>=6&&f<=10){
            const int32 i=f==10?5:4;
            m.Txt(1036.,225.,374.,TEXT("De un pico al siguiente"),11.4,Tenue,true);
            m.Txt(1036.,257.,166.,Segundos(Picos[i]),15.2,Azul,true);
            m.Txt(1232.,257.,166.,Segundos(Picos[i+1]),15.2,Menta,true);
            m.Linea2(1040.,300.,1390.,300.,Tenue,1.5);
            if(i==4){
                const double px=1040.+350.*(2500-Picos[4])/(Picos[5]-Picos[4]);
                m.Linea2(px,292.,px,310.,Oro,2.);
                m.Txt(px-15.,310.,50.,TEXT("5 s"),10.2,Oro,true);
            }
            m.Txt(1036.,342.,374.,FString::Printf(TEXT("%d ms entre picos"),(Picos[i+1]-Picos[i])*PasoMs),16.5,Oro,true);
            if(f==10)m.Txt(1036.,310.,374.,TEXT("22 ms más que en el intervalo anterior"),11.,Tenue,true);
        }else{
            const int32 n=FMath::Clamp(int32((Frase-5.)*10.)+1,0,9);
            for(int32 j=0;j<2;++j){
                const double y=243.+58.*j;
                m.Txt(1036.,y+4.,127.,j?TEXT("5 a 10 s"):TEXT("0 a 5 s"),12.,Blanco,true);
                const int32 vistos=j?FMath::Max(0,n-5):FMath::Min(5,n);
                if(f==5){
                    for(int32 i=0;i<vistos;++i){
                        m.Caja(1164.+i*43.,y,36.,30.,j?Menta:Azul);
                        m.Txt(1164.+i*43.,y+3.,36.,ConNumeroLocal(i+1),12.2,Tinta,true,1);
                    }
                }else{
                    const double a=FMath::Clamp(double(Cursor-j*2500)/2500.,0.,1.);
                    m.Caja(1164.,y+12.,224.,6.,Linea);
                    if(a>0.)m.Caja(1164.,y+12.,224.*a,6.,j?Menta:Azul);
                }
            }
            if(f==5)m.Txt(1036.,355.,374.,ConNumeroLocal(n)+(n==1?TEXT(" pico contado"):TEXT(" picos contados")),13.2,Oro,true);
        }
    }
    void DerivacionesPanel(const FMarco& m)const{
        using namespace AstraECGLector;
        const int32 f=Voz();
        m.Txt(1036.,110.,374.,TEXT("Diez contactos, doce vistas"),16.3,Blanco,true);
        static const TCHAR* const formulas[6]={
            TEXT("I   =   LA − RA"),TEXT("II   =   LL − RA"),TEXT("III   =   LL − LA"),
            TEXT("aVR   =   RA − (LA + LL) / 2"),TEXT("aVL   =   LA − (RA + LL) / 2"),
            TEXT("aVF   =   LL − (RA + LA) / 2")};
        const FString texto=f<2?TEXT("Las doce curvas son comparaciones de potencial. Buscá los diez contactos en los botones de abajo."):
            f<4?TEXT("RA indica el contacto del brazo derecho. Al comparar dos potenciales se obtiene una diferencia."):
            f<=6?TEXT("En verde se indica el contacto positivo. En azul, el potencial que se resta."):
            f<=8?TEXT("En cada derivación aumentada interviene una extremidad y el promedio de las otras dos."):
            f==9?TEXT("La pierna derecha ayuda a reducir las interferencias. No aporta una derivación adicional."):
            f==10?TEXT("Las primeras dos columnas contienen las seis derivaciones de las extremidades."):
            f<=12?TEXT("Cada contacto del pecho se compara con la media de los tres potenciales de las extremidades."):
            TEXT("En el atlas, la derecha y la izquierda son las de la persona representada.");
        m.Frase(1036.,149.,374.,texto,12.,Blanco,4);
        const FString formula=f<=1?FString(TEXT("10 electrodos   →   12 derivaciones")):
            f<=3?FString(TEXT("RA   ·   Brazo derecho")):
            f<=8?FString(formulas[Canal]):
            f==9?FString(TEXT("RL   ·   Pierna derecha")):
            f==10?FString(TEXT("I    II    III    aVR    aVL    aVF")):
            f<=12?FString(Nombres[Canal])+TEXT("   frente a   (RA + LA + LL) / 3"):
            FString(TEXT("4 extremidades    +    6 del tórax"));
        m.Caja(1036.,248.,374.,64.,Recinto);
        m.Txt(1045.,264.,356.,formula,14.3,Menta,true,1);
        if(f>=4&&f<=12&&f!=9&&f!=10){
            m.Txt(1036.,335.,161.,TEXT("Contacto positivo"),10.9,Menta,true);
            m.Txt(1201.,335.,209.,TEXT("Referencia"),10.9,Azul,true,2);
        }else m.Txt(1036.,335.,374.,TEXT("CONTACTOS EN LA PIEL"),11.,Tenue,true);
        for(int32 i=0;i<10;++i){
            const bool positivo=(Positivos&Bit(i))!=0,ref=(Referencias&Bit(i))!=0;
            const double x=1036.+(i%5)*76.,y=393.+(i/5)*47.;
            m.Boton(x,y,70.,40.,Contactos[i].Clave,ConNumero(TEXT("electrodo."),i),positivo,11.2,ref?Azul:Blanco);
            if(ref)m.Borde(x+1.,y+1.,68.,38.,Azul,2.);
        }
        if(f==0)m.Borde(1033.,390.,380.,94.,Oro,1.7);
        m.Frase(1036.,503.,374.,TEXT("Las posiciones del atlas son aproximadas. La grabación corresponde a otra persona."),10.8,Tenue,3);
    }
    void InformePanel(const FMarco& m)const{
        using namespace AstraECGLector;
        const int32 f=Voz();
        m.Txt(1036.,110.,374.,TEXT("Qué dice el informe"),16.8,Blanco,true);
        m.Frase(1036.,149.,374.,R.Informe,11.7,Blanco,7);
        if(f==8||f==9){
            m.Txt(1036.,292.,374.,TEXT("V2  ·  R pequeña en el complejo QRS"),12.,Menta,true);
            Ampliar(m,7,2880,2939,150,0,2936,1,330.);
        }else{
            const FString apartado=f<3?TEXT("Ritmo sinusal"):f<=4?TEXT("ST   ·   V2 y V3"):f==5?TEXT("Ondas T   ·   V2 a V6"):
                f==6?TEXT("Ondas T   ·   I y aVL"):f==7?TEXT("Complejo rápido en V2"):
                f<=11?TEXT("QS   ·   V3 y V4"):TEXT("Antigüedad incierta");
            const FString nota=f<3?TEXT("El informe atribuye el origen de los impulsos al marcapasos natural de la aurícula derecha."):
                f<=4?TEXT("Ubicá las dos vistas en la tercera columna. La elevación la señala el informe del registro."):
                f<=6?TEXT("Seguí la deflexión ancha después del QRS. Su orientación se compara entre derivaciones."):
                f<=7?TEXT("La pequeña onda R de V2 precede a una caída mucho más pronunciada."):
                f<=11?TEXT("El informe describe complejos negativos sin una onda R visible. El cero del archivo es una referencia instrumental."):
                TEXT("La lectura orienta sobre la región afectada. Por sí sola no establece cuándo ocurrió la lesión ni identifica su causa.");
            m.Txt(1036.,303.,374.,apartado,14.2,Oro,true);
            m.Frase(1036.,345.,374.,nota,11.6,Azul,5);
        }
        m.Boton(1036.,465.,196.,31.,TEXT("Entender las siglas"),TEXT("siglas"),false,10.5);
        m.Boton(1238.,465.,172.,31.,TEXT("Revisar C en V2"),TEXT("paso.4"),false,10.5);
        m.Frase(1036.,507.,374.,TEXT("Los colores señalan regiones de lectura. Las marcas A–D son ayudas docentes y el informe corresponde al caso 03076."),10.8,Tenue,3);
    }
    void Narracion(const FMarco& m)const{
        using namespace AstraECGLector;
        constexpr double x=1036.,w=374.;
        const int32 f=Voz();
        auto titulo=[&](const FString& s){m.Txt(x,110.,w,s,16.5,Blanco,true);};
        auto ver=[&](const FString& s){m.Frase(x,149.,w,s,11.9,Blanco,3);};
        auto dato=[&](const FString& s,const FString& v,const FString& pista){
            m.Caja(x,229.,w,152.,Recinto);
            m.Txt(x+14.,242.,w-28.,s,11.8,Tenue,true);
            m.Txt(x+14.,275.,w-28.,v,18.4,Menta,true);
            m.Frase(x+14.,321.,w-28.,pista,11.,Blanco,2);
        };
        auto cuidado=[&](const FString& s){m.Frase(x,504.,w,s,10.8,Tenue,3);};
        switch(Paso){
        case 0:
            titulo(TEXT("Un latido, doce miradas"));
            ver(f<=3?TEXT("Cada derivación recoge una diferencia de potencial desde la piel. El mismo latido aparece en las doce vistas."):
                f<9?TEXT("Fijate en II, la fila central de la primera columna. Seguí el trazo hacia la línea verde."):
                TEXT("Ahora compará II con V2, en el centro de la tercera columna. La línea verde fija el mismo instante."));
            if(f<=4)dato(TEXT("PTB-XL  ·  1.0.3"),TEXT("Registro 03076"),TEXT("El número identifica este caso en el pie de la pantalla."));
            else if(f<=7)dato(TEXT("COLUMNA 1    /    FILA 2"),TEXT("II   ·   dos"),TEXT("La señal va de izquierda a derecha. El cursor verde está en 5,908 s."));
            else CompararSignos(m);
            cuidado(TEXT("Cada columna muestra de 4 a 7 s. Cambiar de derivación permite mirar el mismo instante desde otra dirección."));
            break;
        case 1:EscalaGrande(m);return;
        case 2:
            titulo(f<8?TEXT("Antes del cambio rápido"):TEXT("De la marca A al QRS"));
            ver(f<3?TEXT("Los tres recuadros corresponden al mismo segundo. En II, retrocedé desde la marca A."):
                f<=5?TEXT("Antes del QRS se aprecia una elevación menor. La onda P refleja la activación eléctrica de las aurículas."):
                f<=7?TEXT("El retraso de la conducción hacia los ventrículos favorece el llenado. La señal en la piel resume varias fuentes."):
                f<=12?TEXT("Seguí el cambio rápido. El conjunto QRS refleja la activación eléctrica de los ventrículos."):
                TEXT("La primera marca se eligió para una resta. Identificar los límites del QRS es otra tarea."));
            if(f<8){
                m.Txt(x,225.,w,TEXT("II   ·   Detalle anterior al QRS"),11.7,Azul,true);
                Ampliar(m,1,2820,2940,100,-200,Cursor,20,263.);
            }else dato(f<=12?TEXT("ACTIVACIÓN VENTRICULAR"):TEXT("REFERENCIA DOCENTE"),
                f<=12?TEXT("Complejo QRS"):TEXT("A    ·    5,848 s"),
                f==12?TEXT("Mismo tramo en II, V2 y V3. Cambia el signo de la deflexión."):TEXT("El color señala una región para explorar, sin fijar sus límites clínicos."));
            cuidado(f<8?TEXT("La demora del nodo auriculoventricular se explica por fisiología. Esta curva no mide su actividad de forma aislada."):
                TEXT("El trazado registra voltaje. La duración del complejo completo requiere localizar su inicio y su final."));
            break;
        case 3:
            titulo(f==11?TEXT("Entre A y B"):TEXT("B   ·   Un mismo instante"));
            ver(f<5?TEXT("La cifra sobre cada curva es el valor de esa derivación cuando la línea verde cruza el trazo."):
                f<10?TEXT("El signo cambia según la orientación de la derivación. La flecha representa una proyección simplificada."):
                f==11?TEXT("Seguí el intervalo horizontal. Cada cuadro mide 40 ms."):
                TEXT("El complejo QRS refleja la despolarización de los ventrículos. Sus límites y la fuerza requieren otras mediciones."));
            if(f==11)DistanciaAB(m);
            else if(f<=4)dato(FString(TEXT("MARCA B    /    "))+Nombres[Canal],Micro(R.Leer(Cursor,Canal)),
                TEXT("La regla vertical parte del cero del archivo. Cada división equivale a 100 µV."));
            else CompararSignos(m);
            cuidado(TEXT("A y B son marcas de práctica. La altura del trazo no mide la fuerza de contracción del corazón."));
            break;
        case 4:
            titulo(f<6?TEXT("V2   ·   Del QRS al ST"):TEXT("Dos alturas en V2"));
            ver(f<2?TEXT("En la señal de la izquierda, seguí la caída, el ascenso y el cambio de pendiente."):
                f<=5?TEXT("El punto J une el final del QRS con el inicio del segmento ST. C se eligió para practicar una medición."):
                f<=9?TEXT("Seguí la fila V2. A y C son muestras de la misma derivación obtenidas en instantes distintos."):
                TEXT("Calculá cuánto cambia el voltaje y cuánto tiempo transcurre entre las marcas A y C."));
            if(f<4)dato(TEXT("CAMBIO DE PENDIENTE"),TEXT("QRS    →    ST"),TEXT("La banda de color orienta la lectura. El punto J exacto queda por determinar."));
            else if(f==6)dato(TEXT("FILA DE LA TABLA"),TEXT("V2"),TEXT("Ubicá las dos cifras doradas en las columnas A y C."));
            else if(f<=9)dato(f==7?TEXT("MARCA A"):TEXT("MARCA C"),Micro(R.Leer(Cursor,7)),Segundos(Cursor)+TEXT("    ·    muestra ")+ConNumeroLocal(Cursor));
            else if(f<=12)dato(TEXT("DIFERENCIA DE ALTURA"),TEXT("285 − 65 = ?"),TEXT("Dividí la diferencia por 100 µV para expresarla en cuadros."));
            else dato(TEXT("TIEMPO TRANSCURRIDO"),TEXT("6,028 s − 5,848 s"),TEXT("Primero intentá resolverlo. Después elegí Ver solución."));
            cuidado(TEXT("Estas marcas ilustran dos posiciones sobre la señal original. No son una línea basal ni un punto J validados."));
            break;
        case 5:
            titulo(f>=7&&f<=10?TEXT("V2   ·   El tiempo"):TEXT("V2   ·   La altura"));
            ver(f<4?TEXT("La línea azul corresponde a A y la verde a C. Restá el valor de partida al de llegada."):
                f<=6?TEXT("La misma diferencia se puede expresar en milivoltios o en cuadros pequeños."):
                f<=10?TEXT("Leé el recorrido hacia la derecha. La línea de referencia intermedia está en 6 s. Cada cuadro son 40 ms."):
                f<=12?TEXT("La referencia de 100 µV es un supuesto. Fijate en la línea adicional. La señal y las marcas originales siguen intactas."):
                TEXT("Medir el desnivel clínico del ST exige elegir una referencia y localizar el punto J."));
            Diferencia(m);
            cuidado(TEXT("El ejercicio compara dos muestras elegidas para aprender la escala. Esta resta no diagnostica un infarto."));
            break;
        case 6:
            titulo(f>=13?TEXT("V4   ·   Seis muestras antes"):TEXT("D   ·   La onda T"));
            ver(f<4?TEXT("Mirá la deflexión ancha que aparece después del complejo rápido. La marca D cae sobre la onda T."):
                f<8?TEXT("La onda T refleja la recuperación eléctrica conjunta de las células musculares de los ventrículos."):
                f<=12?TEXT("Compará V2, V3 y V4 en D. Para localizar el mínimo de cada onda hay que recorrer cada señal por separado."):
                TEXT("La ampliación conserva ambas muestras. El punto anterior de V4 se encuentra 12 ms a la izquierda de D."));
            if(f>=13){
                m.Txt(x,225.,w,TEXT("Antes   −760 µV      /      En D   −751 µV"),11.7,Oro,true);
                Ampliar(m,9,3117,3127,-720,-770,Cursor,1,263.);
            }else if(f<=7)dato(TEXT("RECUPERACIÓN ELÉCTRICA"),TEXT("Repolarización"),TEXT("En estas tres vistas, la onda ancha se dirige hacia abajo."));
            else dato(FString(Nombres[Canal])+TEXT("    /    ")+Segundos(Cursor),Micro(R.Leer(Cursor,Canal)),
                f==11?TEXT("En D, V3 es la más negativa de las tres derivaciones."):TEXT("Cada encabezado muestra el valor del trazo en la línea verde."));
            cuidado(f>=13?TEXT("Una muestra cada 2 ms. Seis pasos hacia atrás llevan de 6,248 s a 6,236 s. El descenso adicional es de 9 µV."):
                TEXT("El signo de la onda T se interpreta junto con las demás derivaciones y el contexto del caso."));
            break;
        case 7:InformePanel(m);return;
        case 8:
            titulo(f<6?TEXT("II   ·   Diez segundos"):f<=10?TEXT("Separación entre picos"):TEXT("II   ·   Muestra a muestra"));
            ver(f<=2?TEXT("Leé la fila superior hasta el final. La segunda comienza en 5 s y continúa la misma señal."):
                f<=5?TEXT("Contá los picos altos y estrechos en cada fila. El trazado conserva las 5.000 muestras de II."):
                f<=10?TEXT("Contá el tiempo desde la cima de una onda R hasta la cima de la siguiente. El cambio de fila no interrumpe el tiempo."):
                f<=13?TEXT("El equipo registró 500 muestras por segundo y derivación. Cada paso equivale a 2 ms."):
                TEXT("Volvé un paso desde B. El valor sube al retroceder porque B estaba después de la cima."));
            PicosPanel(m);
            cuidado(f<6?TEXT("La segunda fila retoma el registro exactamente donde termina la primera."):
                f==10?TEXT("De 5,906 s a 7,028 s hay 1122 ms. En el intervalo anterior contamos 1100 ms."):
                f<=9?TEXT("Cada cuadro horizontal sigue valiendo 40 ms. La línea de 5 s divide el primer intervalo entre las dos filas."):
                TEXT("La marca B está en 5,908 s. La muestra anterior está en 5,906 s. Usá los botones − y + para comprobar los dos valores."));
            break;
        case 9:DerivacionesPanel(m);return;
        default:return;
        }
        Puntos(m);
    }
    void Guia(const FMarco& m)const{
        using namespace AstraECGLector;
        constexpr double x=1036.,w=374.;
        m.Caja(1016.,9.,412.,616.,Panel);
        m.Txt(x,16.,239.,FString::Printf(TEXT("%s  ·  %d / 10"),Explorando?TEXT("Exploración"):TEXT("Lectura guiada"),Paso+1),12.6,Menta,true);
        m.Boton(1290.,15.,120.,29.,Fuentes?TEXT("Volver"):TEXT("Fuente"),TEXT("origen"),Fuentes,10.5);
        for(int32 k=0;k<10;++k)
            m.Boton(x+38.*k,53.,33.,31.,ConNumero(TEXT(""),k+1),ConNumero(TEXT("paso."),k),k==Paso,10.3);
        m.Caja(x,97.,w,1.,Linea);
        auto titulo=[&](const FString& s){m.Txt(x,110.,w,s,16.8,Blanco,true);};
        auto primero=[&](const FString& s){m.Frase(x,150.,w,s,12.3,Blanco,5);};
        auto segundo=[&](const FString& s){m.Frase(x,271.,w,s,12.1,Azul,5);};
        auto consejo=[&](const FString& s){m.Frase(x,503.,w,s,10.8,Tenue,3);};
        if(Relato())Narracion(m);
        else if(Fuentes){
            titulo(TEXT("De dónde viene este ECG"));
            primero(R.Cita);
            segundo(TEXT("El archivo contiene 5.000 instantes por derivación. Conservamos la señal original y añadimos la lectura en español, cuatro cursores y el ejercicio."));
            m.Txt(x,392.,w,TEXT("PhysioNet  ·  DOI 10.13026/kfzx-aw45"),11.1,Menta,true);
            m.Txt(x,426.,w,TEXT("physionet.org/content/ptb-xl/1.0.3/"),11.1,Blanco);
            m.Txt(x,460.,w,TEXT("creativecommons.org/licenses/by/4.0/"),11.1,Blanco);
            consejo(TEXT("El atlas y las imágenes clínicas ilustran anatomía. La grabación es independiente de esas personas y del corazón simulado."));
        }else if(Explorando){
            const int32 k=LetraActual();
            if(k>=0){
                titulo(FString(Letras[k])+TEXT("   ")+R.Marcas[k].Titulo);
                primero(R.Marcas[k].Guia);
            }else{
                titulo(FString(TEXT("Derivación "))+Nombres[Canal]);
                primero(TEXT("Elegí un instante en el papel. Los valores de todas las vistas se obtienen en ese mismo instante. Los botones − y + mueven una muestra, es decir, 2 ms."));
            }
            const int32 ahora=R.Leer(Cursor,Canal);
            m.Caja(x,267.,w,117.,Recinto);
            m.Txt(x+12.,279.,w-24.,FString(Nombres[Canal])+TEXT("     ")+Segundos(Cursor),12.4,Tenue,true);
            m.Txt(x+12.,307.,w-24.,Micro(ahora),17.8,Menta,true);
            if(k>=0){
                constexpr int32 Ejemplo[4]={2,3,4,6};
                m.Boton(x+9.,344.,w-18.,31.,TEXT("Abrir el ejemplo de esta marca"),ConNumero(TEXT("paso."),Ejemplo[k]),false,10.5,Azul);
            }else m.Txt(x+12.,348.,w-24.,FString::Printf(TEXT("Muestra %d de 0 a 4999  ·  500 Hz"),Cursor),10.9,Blanco);
            Puntos(m);
            consejo(TEXT("La rueda cambia la escala. Tocá una letra para volver a su instante. A y C no son puntos clínicos de referencia."));
        }else{
            switch(Paso){
            case 0:
                titulo(TEXT("Un latido, doce miradas"));
                primero(TEXT("El corazón genera señales eléctricas que llegan a la piel. Cada derivación muestra una diferencia de voltaje desde una dirección distinta."));
                segundo(TEXT("Todas las celdas muestran los mismos tres segundos. Seguí la línea verde. En ese instante, II sube y V2 baja. Cambia la perspectiva del registro."));
                consejo(TEXT("Tocá una curva para leer su voltaje. Elegí su nombre arriba para verla sola. El tiempo avanza a la derecha."));
                break;
            case 1:
                titulo(TEXT("Primero leé la escala"));
                primero(TEXT("Leé el tiempo hacia la derecha y el voltaje hacia arriba. El escalón de referencia mide 1 mV por 200 ms. La cuadrícula cambia de tamaño al ampliar."));
                MiniRegla(m,false);
                consejo(TEXT("Cinco cuadros pequeños forman el lado de uno grande. Son 200 ms en horizontal y 500 µV en vertical."));
                break;
            case 2:
                titulo(TEXT("A   Antes del QRS"));
                primero(TEXT("La onda P corresponde a la activación de las aurículas. Después aparece el QRS, una serie de cambios rápidos que acompaña la activación ventricular."));
                segundo(R.Marcas[0].Guia);
                consejo(TEXT("A está en el instante 5,848 s. Lo elegimos para practicar una resta. La curva que ves registra voltaje en la piel."));
                break;
            case 3:
                titulo(TEXT("B   Un mismo instante"));
                primero(R.Marcas[1].Guia);
                segundo(TEXT("A los 5,908 s, II marca +1034 µV y V2 marca −2516 µV. El signo depende de cómo se proyecta la actividad eléctrica sobre cada derivación."));
                consejo(TEXT("El QRS registra despolarización ventricular. Para conocer la fuerza de contracción haría falta medir otra magnitud."));
                break;
            case 4:
                titulo(TEXT("C   Medí con el papel"));
                primero(R.Pregunta+TEXT(" Fijate en la fila V2 de la tabla. Buscá los valores de A y C. Restá el valor inicial al final."));
                segundo(TEXT("C cae en la zona del segmento ST, entre el QRS y la onda T. El ejercicio compara dos voltajes elegidos a mano. Cada cuadro vertical equivale a 100 µV."));
                consejo(TEXT("Usá los tiempos de A y C para calcular también el intervalo. Después revelá la solución."));
                break;
            case 5:
                titulo(TEXT("V2   De A hasta C"));
                primero(R.Solucion);
                MiniRegla(m,true);
                consejo(TEXT("Esta diferencia no es una medida clínica del ST. A y C son cursores docentes, sin línea basal ni punto J validados."));
                break;
            case 6:
                titulo(TEXT("D   La onda T"));
                primero(R.Marcas[3].Guia);
                segundo(TEXT("La onda T muestra la repolarización ventricular, cuando las células recuperan su estado eléctrico. Su forma se interpreta junto con el resto del registro."));
                consejo(TEXT("A los 6,248 s, V2, V3 y V4 presentan valores diferentes. El signo de una onda por sí solo no identifica la causa."));
                break;
            case 7:
                if(Siglas){
                    titulo(TEXT("Cómo se leen las siglas"));
                    m.Frase(x,150.,w,TEXT("La R es la primera subida por encima de la línea de base dentro del QRS. Cuando todo el complejo es negativo, sin una R visible, se llama QS. La forma depende de la derivación."),11.7,Blanco,7);
                    m.Frase(x,305.,w,R.NotaInforme,11.5,Azul,7);
                }else{
                    titulo(TEXT("Qué dice el informe"));
                    m.Frase(x,150.,w,R.Informe,11.7,Blanco,7);
                    m.Frase(x,321.,w,R.Limite,11.5,Azul,7);
                }
                m.Boton(x,465.,196.,31.,Siglas?TEXT("Ver el informe"):TEXT("Entender las siglas"),TEXT("siglas"),Siglas,10.5);
                m.Boton(x+202.,465.,172.,31.,TEXT("Revisar C en V2"),TEXT("paso.4"),false,10.5);
                consejo(TEXT("La antigüedad queda abierta. Este registro no demuestra trombosis ni confirma infarto tipo 1. Pertenece a otro caso."));
                break;
            case 8:
                titulo(TEXT("Diez segundos en II"));
                primero(TEXT("Leé la tira superior de izquierda a derecha y continuá en la inferior. La segunda empieza a los 5 s. Seguí los picos del QRS para comparar los intervalos."));
                segundo(TEXT("Hay una muestra cada 2 ms. La primera es la número 0. La última, la 4999, corresponde a 9,998 s. La escala inferior recorre todo el archivo."));
                consejo(TEXT("Tocá un instante y ampliá con la rueda. El tamaño de los cuadros se ajusta a la derivación y al tiempo visible."));
                break;
            case 9:{
                titulo(TEXT("Diez electrodos, doce vistas"));
                primero(TEXT("Un electrodo capta potencial en la piel. Una derivación compara potenciales. Las extremidades aportan seis vistas. Las otras seis miran desde el tórax."));
                segundo(FString(Contactos[Contacto].Clave)+TEXT("   ")+FAstraECG::ReferenciaElectrodo(Contacto));
                for(int32 i=0;i<10;++i){
                    m.Boton(x+(i%5)*76.,393.+(i/5)*47.,70.,40.,Contactos[i].Clave,ConNumero(TEXT("electrodo."),i),i==Contacto,11.2);
                }
                consejo(TEXT("La derecha y la izquierda son las del paciente. Las posiciones del atlas son aproximadas y ajenas a esta grabación."));
                break;}
            default:break;
            }
            if(Paso!=7&&Paso!=9)Puntos(m);
        }
        m.Boton(x,576.,126.,37.,Paso==0?TEXT("Inicio"):TEXT("Anterior"),TEXT("antes"),false,11.);
        const FString siguiente=Paso==4?TEXT("Ver solución"):(Paso==9?TEXT("Volver al inicio"):TEXT("Siguiente"));
        m.Boton(x+133.,576.,241.,37.,siguiente,TEXT("despues"),true,11.6);
        if(Paso==4&&Voz()==14)m.Borde(x+130.,573.,247.,43.,Oro);
    }
    void Dibujar(const FMarco& m)const{
        using namespace AstraECGLector;
        m.Caja(0.,0.,1440.,680.,Fondo);
        if(Disponible){Izquierda(m);Guia(m);}
        else{
            m.Txt(120.,210.,1200.,TEXT("No se pudo verificar el electrocardiograma"),21.,Oro,true,1);
            m.Txt(120.,276.,1200.,TEXT("Revisá 03076_hr.dat y lectura.json en origenes/ecg. No se dibujó una señal de reemplazo."),14.,Blanco,false,1);
            m.Boton(595.,350.,250.,47.,TEXT("Volver a leer"),TEXT("reintentar"),true,12.4);
        }
        m.Caja(12.,637.,1416.,1.,Linea);
        if(Paso==0&&Voz()==1)m.Caja(224.,644.,94.,29.,Oro,.24f);
        if(Paso==8&&Voz()==12)m.Borde(796.,645.,86.,28.,Oro);
        m.Txt(12.,650.,550.,TEXT("Wagner y cols.  ·  PTB-XL 1.0.3  ·  03076_hr  ·  CC BY 4.0"),11.,Tenue,true);
        m.Txt(565.,650.,403.,TEXT("25 mm/s  ·  10 mm/mV  ·  500 Hz"),11.,Azul,true,1);
        m.Txt(975.,650.,453.,TEXT("Registro independiente  ·  Uso educativo"),11.,Oro,true,2);
    }
};

FAstraEstadoECG& FAstraECG::Abrir(){
    if(!Estado)Estado=MakeShared<FAstraEstadoECG>();
    return *Estado;
}
void FAstraECG::Pintar(FAstraPintor& p,double x,double y,double ancho,double alto){
    if(!FMath::IsFinite(x)||!FMath::IsFinite(y)||!FMath::IsFinite(ancho)||!FMath::IsFinite(alto)
        ||ancho<=0.||alto<=0.)return;
    const double u=FMath::Min(ancho/1440.,alto/680.);
    const AstraECGLector::FMarco m{p,x+(ancho-1440.*u)*.5,y+(alto-680.*u)*.5,u};
    Abrir().Dibujar(m);
}
bool FAstraECG::Orden(const FString& codigo,double fraccion){
    if(!codigo.StartsWith(TEXT("ver.ecg."))||!FMath::IsFinite(fraccion))return false;
    auto& e=Abrir();
    const bool ok=e.OrdenLocal(codigo.Mid(8),FMath::Clamp(fraccion,0.,1.));
    if(ok)e.Manual();
    return ok;
}
bool FAstraECG::Rueda(double delta){
    if(!FMath::IsFinite(delta)||delta==0.)return false;
    auto& estado=Abrir();
    if(!estado.Disponible)return false;
    estado.Zoom(delta);return true;
}
FString FAstraECG::Seleccion()const{
    using namespace AstraECGLector;
    if(!Estado||!Estado->Disponible)return FString();
    const auto& e=*Estado;
    if(e.Paso==9&&!e.Explorando)return FString(TEXT("Electrodo "))+Contactos[e.Contacto].Clave;
    return FString(Nombres[e.Canal])+TEXT("  ·  ")+Segundos(e.Cursor)+TEXT("  ·  ")+Micro(e.R.Leer(e.Cursor,e.Canal));
}
int32 FAstraECG::PasoActual()const{return Estado?Estado->Paso:0;}
void FAstraECG::Etapa(int32 k){Abrir().Preparar(k);}
void FAstraECG::Guiar(double fraseContinua){Abrir().Guiar(fraseContinua);}
void FAstraECG::Manual(){if(Estado)Estado->Manual();}
FVector FAstraECG::Electrodo(int32 indice){
    return indice>=0&&indice<10?AstraECGLector::Contactos[indice].Punto:FVector::ZeroVector;
}
FVector FAstraECG::NormalElectrodo(int32 indice){
    return indice>=0&&indice<10?AstraECGLector::Contactos[indice].Normal:FVector::ZeroVector;
}
FString FAstraECG::NombreElectrodo(int32 indice){
    return indice>=0&&indice<10?FString(AstraECGLector::Contactos[indice].Clave):FString();
}
FString FAstraECG::ReferenciaElectrodo(int32 indice){
    static const TCHAR* const Sitios[10]={
        TEXT("Muñeca derecha. La derivación II compara el potencial de la pierna izquierda con el del brazo derecho."),
        TEXT("Muñeca izquierda. La derivación I compara el brazo izquierdo con el derecho."),
        TEXT("Tobillo derecho. La conexión de la pierna derecha ayuda a reducir la interferencia común."),
        TEXT("Tobillo izquierdo. La derivación III compara la pierna izquierda con el brazo izquierdo."),
        TEXT("Cuarto espacio entre costillas, junto al borde derecho del esternón."),
        TEXT("Cuarto espacio entre costillas, junto al borde izquierdo del esternón."),
        TEXT("A mitad de camino entre V2 y V4 sobre la pared anterior del tórax."),
        TEXT("Quinto espacio en la línea vertical que pasa por la mitad de la clavícula izquierda."),
        TEXT("Línea axilar anterior izquierda, a la misma altura que V4."),
        TEXT("Línea axilar media izquierda, a la misma altura que V4.")
    };
    return indice>=0&&indice<10?FString(Sitios[indice]):FString();
}
int32 FAstraECG::ElectrodoActivo()const{
    return Estado&&Estado->Disponible&&Estado->Paso==9&&!Estado->Explorando?Estado->Contacto:-1;
}

// Conservar las selecciones y la escala sin duplicar señales, mallas ni mapas.
TFunction<void(FAstraECG&)> FAstraECG::MemoriaDeLectura()const{
    if(!Estado)return {};
    const auto& previo=*Estado;
    if(previo.Frase>=0.)return [valor=previo.Frase](FAstraECG& destino){destino.Guiar(valor);};
    return [
        valorPaso=previo.Paso,
        valorCanal=previo.Canal,
        valorCursor=previo.Cursor,
        valorInicio=previo.Inicio,
        valorContacto=previo.Contacto,
        valorVista=previo.Vista,
        valorPosteriores=previo.Posteriores,
        valorExplorando=previo.Explorando,
        valorFuentes=previo.Fuentes,
        valorSiglas=previo.Siglas,
        valorFrase=previo.Frase
    ](FAstraECG& destino){
        auto& receptor=destino.Abrir();
        receptor.Paso=valorPaso;
        receptor.Canal=valorCanal;
        receptor.Cursor=valorCursor;
        receptor.Inicio=valorInicio;
        receptor.Contacto=valorContacto;
        receptor.Vista=valorVista;
        receptor.Posteriores=valorPosteriores;
        receptor.Explorando=valorExplorando;
        receptor.Fuentes=valorFuentes;
        receptor.Siglas=valorSiglas;
        receptor.Frase=valorFrase;
    };
}
