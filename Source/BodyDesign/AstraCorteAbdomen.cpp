#include "AstraCorteAbdomen.h"
#include "AstraDibujo.h"
#include "AstraPantalla.h"
#include "AstraVolumen.h"
#include "Serialization/MemoryReader.h"
#include "ImageUtils.h"
#include "Math/RotationMatrix.h"

// Anatomy Astra · De una malla anatómica a la lectura de una TC.
// El atlas y las dos figuras clínicas son fuentes independientes.
// Las curvas de barrido no se utilizan para medir ni registrar las TC.
namespace AstraVMS {
using V=FVector;
using V2=FVector2D;
using P=FAstraPintor;
constexpr uint32 Fondo=0x07131E, Superficie=0x0D2030, Campo=0x050F18, Borde=0x29475B,
    Blanco=0xF2F7FA, Gris=0xB2C6D5, Tenue=0x89A5B9, Menta=0x71E7CE,
    Azul=0x9BCBFF, Dorado=0xFFCF81, Rojo=0xFF9B8E, Aguja=0xFDE08C;
constexpr double Inicio[10]={0.,13.,28.,45.,71.,97.,123.,142.,162.,180.};
constexpr double PausaEn[9]={5.,21.,36.,62.,88.,114.,136.,155.,170.};
constexpr int32 Meta=150,Ultimo=192;
constexpr int32 Eje[3]={2,0,1};
constexpr int32 Signo[3]={1,-1,-1};
static const V U[3]={V(1.,0.,0.),V(0.,-1.,0.),V(1.,0.,0.)};
static const V Arriba[3]={V(0.,1.,0.),V(0.,0.,1.),V(0.,0.,1.)};
static const V Mira[3]={V(0.,0.,1.),V(-1.,0.,0.),V(0.,-1.,0.)};
enum Grupo:int32 {Vms,Porta,Esplenica,Cava,Aorta,Ams,Higado,Pancreas,Bazo,Estomago,Duodeno,Colon,Columna,Costilla,Rinon,Vesicula,Grupos};
constexpr uint32 Natural[Grupos]={
    0x50E9CB,0x5C9BD2,0x72B9E8,0x557EAB,0xCA6357,0xE58365,
    0x9A5047,0xE0A272,0x984D63,0xD9978D,0xC78471,0xBC8783,
    0xEBE0CD,0xD2C5AF,0xAC544C,0x89A96B};
constexpr uint32 Plano[Grupos]={
    0x71F5D1,0x83B7E5,0x8FC1DB,0x778CA3,0xE49482,0xECB89A,
    0x935F5B,0xD89F6C,0x9F6879,0xC89185,0xD79F8F,0xB88C8A,
    0xF5EBD5,0xDFD4BE,0xB36C61,0x93A87E};
static const TCHAR* const Titulo[9]={
    TEXT("Ubicar"),TEXT("Vena"),TEXT("Cómo se forma"),TEXT("Axial"),TEXT("Sagital"),
    TEXT("Coronal"),TEXT("Defecto"),TEXT("Tres meses"),TEXT("Interpretar")};
static const TCHAR* const NombrePlano[3]={TEXT("Axial"),TEXT("Sagital"),TEXT("Coronal")};
static const TCHAR* const Letras[3]={TEXT("B"),TEXT("A"),TEXT("C")};
static double Paso(double t,double a,double b){
    const double k=FMath::Clamp((t-a)/(b-a),0.,1.);
    return k*k*k*(10.+k*(-15.+6.*k));
}
static FString Numero(double dato,int32 d=1){
    return FString::Printf(TEXT("%.*f"),d,dato).Replace(TEXT("."),TEXT(","));
}
static FString Reloj(double v){
    const int32 s=FMath::Max(0,FMath::FloorToInt32(v+.00001));
    return FString::Printf(TEXT("%d:%02d"),s/60,s%60);
}
static int32 Fase(double t){
    for(int32 i=0;i<8;i++)if(t<Inicio[i+1])return i;
    return 8;
}
struct FVolumen {
    int32 Id=0,Clase=0;
    V Min=V::ZeroVector,Max=V::ZeroVector;
    TArray<V> X,N;
    TArray<FColor> C;
    TArray<uint16> I;
};
struct FSeccion {
    double Cota=0.;
    TArray<FVector2f> UV;
    TArray<uint8> Clase;
    TArray<uint16> I;
};
struct FFigura {
    TStrongObjectPtr<UTexture2D> Foto;
    FSlateBrush Pincel;
    bool Leida=false,Valida=false;
    int32 An=2892,Al=0;
    bool Cargar(int32 indice){
        if(Leida)return Valida;
        Leida=true;Al=indice==0?959:949;
        const FString ruta=indice==0?TEXT("origenes/abdomen_tc1.jpg"):TEXT("origenes/abdomen_tc2.jpg");
        TArray<uint8> datos;
        if(!FFileHelper::LoadFileToArray(datos,*AstraDatos::Ruta(ruta)))return false;
        Foto.Reset(FImageUtils::ImportBufferAsTexture2D(datos));
        if(!Foto.IsValid()||Foto->GetSizeX()!=An||Foto->GetSizeY()!=Al)return false;
        Pincel.SetResourceObject(Foto.Get());Pincel.DrawAs=ESlateBrushDrawType::Image;
        Valida=true;return true;
    }
};
struct FAngulo {
    V Centro=V(0.,1.,26.3);
    double Alto=51.,Giro=-114.,Elev=13.,X=.337,Y=.435;
    FAngulo Mezclar(const FAngulo& otra,double peso)const{
        return {FMath::Lerp(Centro,otra.Centro,peso),FMath::Lerp(Alto,otra.Alto,peso),
            FMath::Lerp(Giro,otra.Giro,peso),FMath::Lerp(Elev,otra.Elev,peso),
            FMath::Lerp(X,otra.X,peso),FMath::Lerp(Y,otra.Y,peso)};
    }
};
struct FEstadoCorte {
    int32 Indice=-1,PasoMalla=0;
    double Coordenada=0.,Despeje=0.,Lamina=100.;
    V Origen=V::ZeroVector;
    bool SoloSeccion()const{return Lamina<.002;}
};
struct FParte {
    V X,N;
    FColor C;
    int32 Id;
};
static void CaraCortada(FAstraPiel& piel,const FVolumen& m,TArray<int32>& ids,
    int32 a,int32 b,int32 c,int32 eje,double signo,double corte,double espesor){
    const double da=(m.X[a][eje]-corte)*signo,db=(m.X[b][eje]-corte)*signo,dc=(m.X[c][eje]-corte)*signo;
    const double lo=FMath::Min3(da,db,dc),hi=FMath::Max3(da,db,dc);
    if(hi<0.||lo>espesor)return;
    auto copiar=[&](int32 i)->int32 {
        if(ids[i]<0){
            ids[i]=piel.V.Num();piel.Vertice(m.X[i],m.N[i],m.C[i]);
        }
        return ids[i];
    };
    if(lo>=0.&&hi<=espesor){
        const int32 ia=copiar(a),ib=copiar(b),ic=copiar(c);
        piel.Cara(ia,ib,ic);return;
    }
    // Sutherland-Hodgman en dos semiespacios. No se aplana la anatomía.
    FParte origen[8],destino[8];
    int32 n=0;
    for(int32 id:{a,b,c})origen[n++]={m.X[id],m.N[id],m.C[id],id};
    FParte* entrada=origen;
    FParte* salida=destino;
    for(int32 lado=0;lado<2&&n>=3;lado++){
        if((lado==0&&lo>=0.)||(lado==1&&hi<=espesor))continue;
        auto distancia=[&](const V& p){
            const double d=(p[eje]-corte)*signo;
            return lado==0?d:espesor-d;
        };
        int32 usados=0;
        for(int32 j=0;j<n;j++){
            const auto& u=entrada[j];const auto& v=entrada[(j+1)%n];
            const double du=distancia(u.X),dv=distancia(v.X);
            if(du>=0.)salida[usados++]=u;
            if((du>0.&&dv<0.)||(du<0.&&dv>0.)){
                const double q=du/(du-dv);
                salida[usados++]={FMath::Lerp(u.X,v.X,q),FMath::Lerp(u.N,v.N,q).GetSafeNormal(),u.C,-1};
            }
        }
        n=usados;Swap(entrada,salida);
    }
    if(n<3)return;
    int32 indice[8];
    for(int32 j=0;j<n;j++){
        const auto& v=entrada[j];
        if(v.Id>=0)indice[j]=copiar(v.Id);
        else{indice[j]=piel.V.Num();piel.Vertice(v.X,v.N,v.C);}
    }
    for(int32 j=2;j<n;++j)piel.Cara(indice[0],indice[j-1],indice[j]);
}
static void Superponer(FAstraPiel& piel,const FVolumen& m,const FEstadoCorte& recorte,TArray<int32>& ids){
    bool entera=recorte.Indice<0;
    if(!entera){
        const int32 eje=Eje[recorte.Indice];
        const int32 signo=Signo[recorte.Indice];
        const double a=(m.Min[eje]-recorte.Coordenada)*signo,b=(m.Max[eje]-recorte.Coordenada)*signo;
        if(FMath::Max(a,b)<0.||FMath::Min(a,b)>recorte.Lamina)return;
        entera=FMath::Min(a,b)>=0.&&FMath::Max(a,b)<=recorte.Lamina;
        if(!entera){
            ids.Reset();ids.Init(-1,m.X.Num());
            for(int32 i=0;i<m.I.Num();i+=3)CaraCortada(piel,m,ids,m.I[i],m.I[i+1],m.I[i+2],
                eje,double(signo),recorte.Coordenada,recorte.Lamina);
            return;
        }
    }
    const int32 base=piel.V.Num();
    piel.V.Append(m.X);piel.N.Append(m.N);piel.C.Append(m.C);
    for(int32 i=0;i<m.I.Num();i+=3)piel.Cara(base+m.I[i],base+m.I[i+1],base+m.I[i+2]);
}
static void Seccionar(FAstraPiel& piel,const FSeccion& s,int32 k){
    const int32 base=piel.V.Num();
    const V origen=Mira[k]*(s.Cota*Signo[k]);
    for(int32 i=0;i<s.UV.Num();i++){
        const auto& p=s.UV[i];
        const V r=origen+U[k]*double(p.X)+Arriba[k]*double(p.Y);
        piel.Vertice(r,-Mira[k],AstraColor(Plano[s.Clase[i]]).ToFColor(false));
    }
    for(int32 i=0;i<s.I.Num();i+=3)piel.Cara(base+s.I[i],base+s.I[i+1],base+s.I[i+2]);
}
static void PlanoMovil(FAstraDibujo& e,int32 k,V centro,double a,double b,double anchura){
    const int32 previo=e.Capa;
    const V x=U[k]*a,y=Arriba[k]*b;
    auto& g=e.Piel[1];const int32 base=g.V.Num();
    const FColor c=AstraColor(0x5BACC7).ToFColor(false);
    const V esq[4]={centro-x-y,centro+x-y,centro+x+y,centro-x+y};
    for(V v:esq)g.Vertice(v,-Mira[k],c);
    g.Cara(base,base+2,base+1);g.Cara(base,base+3,base+2);
    e.Capa=0;
    for(int32 i=0;i<4;i++)e.Tubo({esq[i],esq[(i+1)%4]},anchura,0x80DAD6,6);
    e.Capa=previo;
}
static void Escaner(FAstraDibujo& e,V centro,double t){
    // Esquema de adquisición angular. Los rayos son solo guía espacial.
    const double theta=2.*UE_PI*t;
    const V r(FMath::Cos(theta),FMath::Sin(theta),0.);
    const V u(-r.Y,r.X,0.);
    const V fuente=centro+r*15.4,detector=centro-r*15.4;
    const int32 anterior=e.Capa;
    e.Capa=0;
    e.Bola(fuente,V(.58,.58,.58),0xFFD272,FRotator::ZeroRotator,18);
    e.Tubo({detector-u*9.,detector+u*9.},.16,0x7FCBFF,10);
    for(int32 i=-5;i<=5;i++){
        const V b=detector+u*(1.75*i);
        e.Bola(b,V(.2),0xABD6FF,FRotator::ZeroRotator,9);
        e.Tubo({fuente,b},i==0?.042:.021,0xF4C36C,6);
    }
    e.Capa=anterior;
}
}

struct FAstraAbdomenInterno {
    using V=FVector;
    using V2=FVector2D;
    using P=FAstraPintor;
    TArray<AstraVMS::FVolumen> Partes;
    TArray<AstraVMS::FSeccion> Sec[3];
    TArray<V> Ruta[2];
    TArray<int32> Reindexar;
    AstraVMS::FFigura Fotos[2];
    AstraVMS::FAngulo Cam;
    AstraVMS::FEstadoCorte Corte;
    V Diana=V(-.89348278,3.45441697,25.07);
    V Fuente=V::ZeroVector,Detector=V::ZeroVector;
    double T=0.,Zoom=1.,Lupa=1.,Distancia=0.,Velocidad=1.;
    bool Pausa=false,Optico=false,Leido=false,Cargado=false,Guias=true;
    bool TresMeses=false,AlternarCapas=false,AutoLupa=true;
    // Reloj solo de dibujo. La rueda, las preguntas y el ajuste manual tienen prioridad.
    double Leccion=-1.;
    bool Pelicula=false;
    bool Leyendo()const{return Guias&&Leccion>=0.&&AutoLupa&&Lupa==1.&&Manual<0&&PlanoTC==0&&!TresMeses;}
    double Lente(int foto,double manual)const{
        using namespace AstraVMS;
        if(!Leyendo())return manual;
        const auto visita=[&](double a,double b,double c,double d){
            return Paso(Leccion,a,b)*(1.-Paso(Leccion,c,d));
        };
        switch(Actual()){
        case 3:return 1.+.84*visita(5.70,6.52,7.03,7.99);
        case 4:return 1.+.91*visita(4.10,4.97,5.56,6.65);
        case 5:return 1.+.80*visita(3.66,4.47,6.24,7.55);
        case 6:return 1.+.65*visita(.38,1.60,8.98,10.48)+1.15*visita(2.76,3.85,6.91,8.24);
        case 7:return 1.+.48*visita(foto?1.24:.90,foto?2.10:1.52,2.94,3.77)
                            +1.03*visita(5.46,6.30,7.35,7.99);
        case 8:return 1.+1.16*visita(1.85,2.68,3.81,4.67);
        default:return manual;
        }
    }
    int32 Manual=-1,PlanoTC=0,Pregunta=-1;
    int32 Actual()const{return AstraVMS::Fase(T);}
    int32 Clinica()const{return Actual()>=3&&Actual()<=5?Actual()-3:PlanoTC;}
    bool Cargar();
    void Resolver();
    void Construir(FAstraDibujo& e,double dt);
    void Ir(int32 etapa);
    void Fijar(double t);
    void CambiarZoom(double delta);
    V2 Proyectar(P& p,V mundo,double x,double y,double w,double h)const;
    void Marco(P& p,double x,double y,double w,double h);
    void Atlas(P& p,double x,double y,double w,double h);
    void Panel(P& p,double x,double y,double w,double h);
    void Imagen(P& p,int32 foto,int32 plano,double x,double y,double w,double h,double aumento,bool referencias);
    void Lamina(P& p,double x,double y,double w,double h);
    void Final(P& p,double x,double y,double w,double h);
    void Dibujar(P& p,double x,double y,double w,double h);
};

bool FAstraAbdomenInterno::Cargar(){
    using namespace AstraVMS;
    TArray<uint8> datos;
    if(!FFileHelper::LoadFileToArray(datos,*AstraDatos::Ruta(TEXT("origenes/abdomen_glb.bin")))||
        datos.Num()<64||datos.Num()>20000000||FMemory::Memcmp(datos.GetData(),"ASTABD01",8)!=0)return false;
    FMemoryReader r(datos,true);r.Seek(8);
    auto leer=[&](void* destino,int64 n)->bool{
        if(n<0||r.IsError()||r.Tell()+n>r.TotalSize())return false;
        if(n>0)r.Serialize(destino,n);
        return !r.IsError();
    };
    int32 nPartes=0,nGrupos=0,meta=0,ultimo=0;
    r<<nPartes<<nGrupos<<meta<<ultimo;
    if(nPartes!=42||nGrupos!=Grupos||meta!=Meta||ultimo!=Ultimo)return false;
    r<<Diana.X<<Diana.Y<<Diana.Z;
    if(Diana.ContainsNaN()||(Diana-V(-.89348,3.45442,25.07)).Size()>.005)return false;
    TArray<FVector3f> tmp;
    int32 nCaras=0;
    for(int32 j=0;j<nPartes;j++){
        auto& m=Partes.AddDefaulted_GetRef();
        int32 nv=0,nt=0;
        r<<m.Id<<m.Clase<<nv<<nt;
        if(m.Clase<0||m.Clase>=Grupos||nv<3||nv>22000||nt<1||nt>30000)return false;
        tmp.SetNumUninitialized(nv);
        if(!leer(tmp.GetData(),int64(nv)*12))return false;
        m.Min=V(500.);m.Max=V(-500.);
        m.X.Reserve(nv);m.N.Reserve(nv);m.C.Reserve(nv);
        const FLinearColor base=AstraColor(Natural[m.Clase]);
        for(const auto& dato:tmp){
            const V v(dato);
            if(v.ContainsNaN()||v.SizeSquared()>10000.)return false;
            m.X.Add(v);
            m.Min=m.Min.ComponentMin(v);m.Max=m.Max.ComponentMax(v);
            // Tonos del atlas únicamente. El JPEG clínico no pasa por este sombreado.
            double brillo=1.;
            if(m.Clase>=Higado&&m.Clase!=Costilla&&m.Clase!=Columna){
                brillo+=.055*FMath::Sin(v.X*3.2+v.Z*2.1)*FMath::Cos(v.Y*2.6-v.Z*.8)
                    +.036*FMath::Sin(v.Y*7.5-v.X*9.3+v.Z*1.1);
            }
            FColor tinte=(base*float(brillo)).ToFColor(false);tinte.A=255;
            m.C.Add(tinte);
        }
        if(!leer(tmp.GetData(),int64(nv)*12))return false;
        for(const auto& dato:tmp){
            V v(dato);
            if(v.ContainsNaN())return false;
            m.N.Add(v.GetSafeNormal());
        }
        m.I.SetNumUninitialized(nt*3);
        if(!leer(m.I.GetData(),int64(nt)*6))return false;
        for(uint16 id:m.I)if(id>=nv)return false;
        nCaras+=nt;
    }
    if(nCaras!=53494)return false;
    for(auto& camino:Ruta){
        int32 n=0;r<<n;if(n!=53)return false;
        tmp.SetNumUninitialized(n);
        if(!leer(tmp.GetData(),int64(n)*12))return false;
        for(const auto& v:tmp)camino.Add(V(v));
    }
    for(int32 k=0;k<3;k++){
        Sec[k].Reserve(Ultimo+1);
        for(int32 i=0;i<=Ultimo;i++){
            auto& s=Sec[k].AddDefaulted_GetRef();
            uint16 nv=0,nt=0;r<<s.Cota<<nv<<nt;
            if(nv>3000||nt>3000||!FMath::IsFinite(s.Cota)||FMath::Abs(s.Cota)>50.)return false;
            if(i==Meta&&FMath::Abs(Diana[Eje[k]]-s.Cota)>.00001)return false;
            s.UV.SetNumUninitialized(nv);s.Clase.SetNumUninitialized(nv);s.I.SetNumUninitialized(int32(nt)*3);
            if(!leer(s.UV.GetData(),int64(nv)*8)||!leer(s.Clase.GetData(),int64(nv))||!leer(s.I.GetData(),int64(nt)*6))return false;
            for(uint8 id:s.Clase)if(id>=Grupos)return false;
            for(uint16 id:s.I)if(id>=nv)return false;
        }
    }
    return !r.IsError()&&r.Tell()==r.TotalSize();
}

void FAstraAbdomenInterno::Resolver(){
    using namespace AstraVMS;
    const int32 etapa=Actual();
    const double t=T-Inicio[etapa];
    const FAngulo base{V(0.,1.,26.45),52.,-108.,14.,.335,.435};
    const FAngulo venas{V(-.2,2.3,26.8),43.5,-100.,7.,.335,.435};
    const FAngulo barrido{V(.0,.5,26.6),57.,-117.,22.,.335,.435};
    const FAngulo oblicua{V(.0,.5,26.6),54.,-121.,-23.,.236,.435};
    Corte=FEstadoCorte();
    if(etapa==0){
        Cam=base;Cam.Giro=-126.+18.*Paso(t,0.,13.);
    }else if(etapa==1){
        Cam=base.Mezclar(venas,Paso(t,0.,4.5));
        Cam.Giro+=11.*FMath::Sin(UE_PI*Paso(t,4.5,15.));
    }else if(etapa==2){
        Cam=venas.Mezclar(barrido,Paso(t,0.,4.));
        Cam=Cam.Mezclar(oblicua,Paso(t,13.,17.));
    }else if(etapa<=5){
        const int32 k=etapa-3;
        const bool libre=Manual>=0;
        const double entra=libre?1.:Paso(t,.4,13.);
        const double salir=libre?0.:Paso(t,22.,26.);
        const double giro=entra*(1.-salir);
        const double avance=libre?1.:Paso(t,.8,10.5)*(1.-Paso(t,23.,26.));
        const int32 numero=libre?Manual:FMath::RoundToInt32(Meta*avance);
        const int32 eje=Eje[k];
        const double cota=Cargado?Sec[k][numero].Cota:Diana[eje];
        const V centro=k==0?V(0.,.2,Diana.Z):(k==1?V(Diana.X,.3,26.6):V(0.,Diana.Y,26.6));
        const FAngulo alineado{centro,k==0?39.5:47.,k==1?-180.:-90.,k==0?-90.:0.,.236,.435};
        Cam=oblicua.Mezclar(alineado,giro);
        if(libre)Cam.Centro[eje]=cota;
        Corte.Indice=k;Corte.PasoMalla=numero;Corte.Coordenada=cota;
        Corte.Origen=centro;Corte.Origen[eje]=cota;
        Corte.Despeje=libre?1.:Paso(t,9.8,14.5)*(1.-Paso(t,22.,23.));
        Corte.Lamina=42.*FMath::Square(1.-Corte.Despeje);
    }else Cam=oblicua;
    const double aumento=FMath::Clamp(Zoom,.82,2.35);
    if(etapa<6&&aumento>1.){
        const V meta=Corte.Indice>=0&&Manual>=0?Corte.Origen:Diana;
        Cam.Centro=FMath::Lerp(Cam.Centro,meta,.77*Paso(aumento,1.,2.35));
    }
    Cam.Alto/=aumento;
}

void FAstraAbdomenInterno::Construir(FAstraDibujo& e,double dt){
    using namespace AstraVMS;
    if(!Leido){Leido=true;Cargado=Cargar();}
    const int32 previa=Actual();
    if(!Pausa&&FMath::IsFinite(dt)&&dt>0.){
        T=FMath::Min(Inicio[9],T+dt*Velocidad);
        if(T>=Inicio[9])Pausa=true;
        if(Actual()!=previa){
            Manual=-1;Zoom=1.;Lupa=1.;AutoLupa=true;AlternarCapas=false;TresMeses=false;
            if(Actual()==6)PlanoTC=0;
        }
    }
    Resolver();
    const int32 etapa=Actual();
    if(etapa>=6||!Cargado)return;
    const double t=T-Inicio[etapa];
    auto& op=e.Piel[0];auto& velo=e.Piel[1];
    op.V.Reserve(37000);op.C.Reserve(37000);op.N.Reserve(37000);op.I.Reserve(174000);
    const bool aislar=(etapa==1)!=AlternarCapas;
    if(!Corte.SoloSeccion()){
        for(const auto& m:Partes){
            if(aislar&&m.Clase==Porta&&m.Id!=1356)continue;
            if(aislar&&m.Clase!=Vms&&m.Clase!=Porta&&m.Clase!=Esplenica&&m.Clase!=Pancreas&&
                m.Clase!=Bazo&&m.Clase!=Rinon&&m.Clase!=Columna)continue;
            const bool tenue=aislar&&(m.Clase==Pancreas||m.Clase==Bazo||m.Clase==Rinon||m.Clase==Columna);
            Superponer(tenue?velo:op,m,Corte,Reindexar);
        }
    }
    if(Corte.Indice>=0){
        const int32 k=Corte.Indice;
        Seccionar(op,Sec[k][Corte.PasoMalla],k);
        if(Corte.Despeje<.98&&Corte.PasoMalla>0){
            const double ancho=k==1?10.8:13.;
            const double alto=k==0?10.1:14.3;
            PlanoMovil(e,k,Corte.Origen,ancho,alto,.034*(1.-.8*Corte.Despeje));
        }
    }
    const int32 antes=e.Capa;
    e.Capa=0;
    if(etapa==1&&aislar){
        // Indicadores externos que recorren el eje. No son hematíes a escala.
        for(int32 j=0;j<2;j++){
            const auto& linea=Ruta[j];
            const double u=FMath::Fmod(.25*t+(j==0?0.:.38),1.);
            const double f=u*(linea.Num()-1);
            const int32 i=FMath::Clamp(FMath::FloorToInt32(f),0,linea.Num()-2);
            const V pos=FMath::Lerp(linea[i],linea[i+1],f-i);
            const double r=j==0?.33:.43;
            e.Bola(pos,V(r),0xFFDB84,FRotator::ZeroRotator,18);
        }
    }
    if(etapa==2){
        const V centro(.0,.5,Diana.Z);
        const double giro=1.4*Paso(t,2.,14.);
        const V d(FMath::Cos(2.*UE_PI*giro),FMath::Sin(2.*UE_PI*giro),0.);
        Fuente=centro+15.4*d;Detector=centro-15.4*d;
        PlanoMovil(e,0,centro,13.3,10.3,.035);
        Escaner(e,centro,giro);
    }
    e.Capa=antes;
}
void FAstraAbdomenInterno::Fijar(double t){
    using namespace AstraVMS;
    if(!FMath::IsFinite(t))return;
    const int32 anterior=Actual();
    T=FMath::Clamp(t,0.,Inicio[9]);Manual=-1;
    if(anterior!=Actual()){
        Zoom=Lupa=1.;AutoLupa=true;TresMeses=false;AlternarCapas=false;
        if(Actual()<=6)PlanoTC=0;
    }
    Resolver();
}
void FAstraAbdomenInterno::Ir(int32 etapa){
    Pausa=true;Manual=-1;Zoom=Lupa=1.;AutoLupa=true;TresMeses=false;AlternarCapas=false;
    Fijar(AstraVMS::PausaEn[FMath::Clamp(etapa,0,8)]);
}
void FAstraAbdomenInterno::CambiarZoom(double delta){
    if(Actual()==6&&AutoLupa){Lupa=1.+1.12*AstraVMS::Paso(T-AstraVMS::Inicio[6],1.8,8.);AutoLupa=false;}
    const double s=FMath::Pow(1.23,FMath::Clamp(delta,-5.,5.));
    if(Actual()<3)Zoom=FMath::Clamp(Zoom*s,.82,2.35);
    else if(Actual()<6){Zoom=FMath::Clamp(Zoom*s,1.,2.35);Lupa=FMath::Clamp(Lupa*s,1.,2.35);}
    else Lupa=FMath::Clamp(Lupa*s,1.,3.2);
    Resolver();
}
FVector2D FAstraAbdomenInterno::Proyectar(P& p,V mundo,double x,double y,double w,double h)const{
    const FRotator rot(-Cam.Elev,Cam.Giro,0.);
    const FRotationMatrix matriz(rot);
    const V derecha=matriz.GetScaledAxis(EAxis::Y),arriba=matriz.GetScaledAxis(EAxis::Z);
    const V frente=rot.Vector();
    const double cx=x+w*Cam.X,cy=y+h*Cam.Y;
    const double ax=Optico?cx:p.W*.5,ay=Optico?cy:p.H*.5;
    const double dist=Distancia>.01?Distancia:Cam.Alto*2.8;
    const double f=h*dist/Cam.Alto;
    const V rel=mundo-Cam.Centro;
    const double z=FMath::Max(.01,dist+(rel|frente));
    return V2(ax+((rel|derecha)*f+(cx-ax)*dist)/z,ay+((cy-ay)*dist-(rel|arriba)*f)/z);
}

namespace AstraVMS {
static void Foco2D(P& p,V2 lugar,double rx,double ry,uint32 tono){
    const double largo=FMath::Clamp(rx*.52,5.,15.);
    for(double i:{-1.,1.})for(double j:{-1.,1.}){
        const double a=lugar.X+i*rx,b=lugar.Y+j*ry;
        p.Linea2(a,b,a-i*largo,b,0x062033,4.4);p.Linea2(a,b,a,b-j*largo,0x062033,4.4);
        p.Linea2(a,b,a-i*largo,b,tono,2.2);p.Linea2(a,b,a,b-j*largo,tono,2.2);
    }
}
static void Rotular(P& p,V2 punto,const FString& texto,bool der,double y,double x,double w,uint32 color){
    const double ancho=FMath::Clamp(p.Mide(texto,11.6,true)+19.,52.,FMath::Min(172.,w*.36));
    const double a=der?x+w-ancho-8.:x+8.;
    const double px=der?a:a+ancho;
    const V2 salida(px+(der?-10.:10.),y);
    const V2 d=(punto-salida).GetSafeNormal();
    const V2 final=punto-d*5.;
    for(int32 i=0;i<2;i++){
        const uint32 c=i?color:Fondo;
        const double g=i?1.25:3.5;
        p.Linea2(px,y,salida.X,y,c,g);
        p.Linea2(salida.X,y,final.X,final.Y,c,g);
    }
    p.Caja(punto.X-3.3,punto.Y-3.3,6.6,6.6,Fondo);
    p.Caja(punto.X-2.,punto.Y-2.,4.,4.,color);
    p.Caja(a,y-12.,ancho,25.,Fondo,.96f);
    p.Caja(a+(der?ancho-2.:0.),y-12.,2.,25.,color);
    p.Txt(a+6.,y-9.,texto,11.6,color,true,ancho-12.,1);
}
static void Bordes(P& p,int32 k,double x,double y,double w,double h,bool bajo=false){
    const TCHAR* lados[3][4]={
        {TEXT("Anterior"),TEXT("Posterior"),TEXT("D"),TEXT("I")},
        {TEXT("Cabeza"),TEXT("Pies"),TEXT("A"),TEXT("P")},
        {TEXT("Cabeza"),TEXT("Pies"),TEXT("D"),TEXT("I")}
    };
    for(int32 j=0;j<4;j++){
        const double a=j<2?77.:21.;
        const double ix=j<2?x+(w-a)*.5-(j==1&&bajo?w*.25:0.):(j==2?x+4.:x+w-25.);
        const double iy=j<2?(j==0?y+3.:y+h-23.):y+h*.5-10.;
        p.Caja(ix,iy,a,20.,Campo,.87f);
        p.Txt(ix+1.,iy+1.,lados[k][j],10.4,Blanco,true,a-2.,1);
    }
}
struct FCuadro{
    double X,Y,W,H;
    V2 Objetivo;
};
static const FCuadro TC[2][3]={
    {{1007.,6.,968.,948.,V2(1452.,347.)},{5.,6.,965.,947.,V2(381.,255.)},{2015.,6.,872.,947.,V2(2447.,235.)}},
    {{981.,7.,943.,937.,V2(1424.,455.)},{6.,7.,935.,937.,V2(345.,903.)},{1964.,7.,921.,937.,V2(2488.,906.)}}
};
static void Aviso(P& p,double x,double y,double w,double h,const FString& texto){
    p.Caja(x,y,w,h,Campo);
    p.Txt(x+12.,y+h*.47,texto,13.,Dorado,true,w-24.,1);
}
static void TextoGuia(P& p,double x,double y,double w,const FString& titulo,const FString& texto,uint32 tono){
    p.Txt(x,y,titulo,13.1,tono,true,w);
    p.Parrafo(x,y+27.,w,texto,12.1,Blanco,4);
}
}

void FAstraAbdomenInterno::Imagen(P& p,int32 foto,int32 plano,double x,double y,double w,double h,double aumento,bool referencias){
    using namespace AstraVMS;
    FFigura& original=Fotos[foto];
    if(!original.Cargar(foto)){Aviso(p,x,y,w,h,TEXT("No se pudo cargar la figura del caso."));return;}
    const auto& f=TC[foto][plano];
    const bool relato=Leyendo();
    aumento=Lente(foto,aumento);
    p.Caja(x,y,w,h,Campo);
    const double e0=FMath::Min(w/f.W,h/f.H);
    const double e=e0*FMath::Max(1.,aumento);
    const double dw=FMath::Min(w,f.W*e),dh=FMath::Min(h,f.H*e);
    const double ix=x+(w-dw)*.5,iy=y+(h-dh)*.5;
    const double mv=FMath::Max(0.,f.W*e-dw),mh=FMath::Max(0.,f.H*e-dh);
    const double ox=ix-f.X*e-FMath::Clamp((f.Objetivo.X-f.X)*e-dw*.5,0.,mv);
    const double oy=iy-f.Y*e-FMath::Clamp((f.Objetivo.Y-f.Y)*e-dh*.5,0.,mh);
    // La vista es un recorte de pantalla. Nunca se sintetizan píxeles de TC.
    p.L.PushClip(FSlateClippingZone(p.Geo(ix,iy,dw,dh)));
    FSlateDrawElement::MakeBox(p.L,++p.Z,p.Geo(ox,oy,original.An*e,original.Al*e),
        &original.Pincel,ESlateDrawEffect::None,FLinearColor::White);
    p.L.PopClip();
    auto ubicar=[&](V2 q){return V2(ox+q.X*e,oy+q.Y*e);};
    if(Guias){
        // Anclas independientes en los píxeles de las figuras 1 y 2 de Ahmad.
        // Se conserva el rectángulo del original aunque aumente el recorte.
        const int escena=Actual();
        const bool higado=relato&&((escena==3&&Leccion>=4.&&Leccion<5.)||
                 (escena==5&&Leccion>=2.&&Leccion<3.)||
                 (escena==7&&Leccion>=4.&&Leccion<5.41));
        const bool columna=relato&&(escena==3||escena==4)&&Leccion>=3.&&Leccion<4.07;
        if(relato&&aumento>1.09&&escena<8){
            const double a=x+w-149.,b=y+6.;
            p.Caja(a,b,143.,23.,Fondo,.92f);
            p.Txt(a+3.,b+2.,TEXT("Ampliación   × ")+Numero(aumento),11.4,Menta,true,137.,1);
        }
        if((referencias||higado)&&aumento<1.45){
            auto marca=[&](double a,double b,const TCHAR* txt,bool der,double t){
                const V2 pos=ubicar({a,b});
                const bool foco=(higado&&FCString::Strcmp(txt,TEXT("Hígado"))==0)||
                       (columna&&(FCString::Strcmp(txt,TEXT("Columna"))==0||FCString::Strcmp(txt,TEXT("Vértebra"))==0));
                if((higado||columna)&&!foco)return;
                if(pos.X>ix&&pos.X<ix+dw&&pos.Y>iy&&pos.Y<iy+dh){
                    Rotular(p,pos,txt,der,y+h*t,x,w,foco?Menta:Azul);
                    if(foco){
                        const double r=18.+3.*FMath::Sin(Leccion*9.);
                        Foco2D(p,pos,r*1.2,r,Menta);
                    }
                }
            };
            if(foto==0&&plano==0){
                marca(1163.,432.,TEXT("Hígado"),false,.32);
                marca(1424.,567.,TEXT("Vértebra"),false,.76);
                marca(1617.,552.,TEXT("Riñón"),true,.7);
            }else if(foto==0&&plano==1){
                marca(350.,145.,TEXT("Hígado"),false,.15);
                marca(545.,330.,TEXT("Columna"),true,.57);
            }else if(foto==0&&plano==2){
                marca(2282.,181.,TEXT("Hígado"),false,.32);
                marca(2566.,401.,TEXT("Asas"),true,.62);
            }else if(foto==1&&plano==0){
                marca(1227.,481.,TEXT("Hígado"),false,.31);
                marca(1448.,642.,TEXT("Vértebra"),false,.76);
                marca(1635.,673.,TEXT("Riñón"),true,.73);
            }else if(foto==1&&plano==1){
                marca(280.,705.,TEXT("Hígado"),false,.54);
                marca(667.,446.,TEXT("Columna"),true,.51);
            }else{
                marca(2274.,771.,TEXT("Hígado"),false,.61);
                marca(2572.,569.,TEXT("Corazón"),true,.43);
            }
        }
        const V2 pos=ubicar(f.Objetivo);
        const double ancho=FMath::Clamp((foto==0&&plano==2?65.:35.)*e,16.,79.);
        const double alto=FMath::Min(FMath::Clamp(32.*e,13.,64.),FMath::Max(8.,iy+dh-pos.Y-2.));
        const bool destino=relato&&((escena==3&&Leccion>=5.9&&Leccion<7.)||
                 (escena==4&&Leccion>=4.03&&Leccion<5.85)||
                 (escena==5&&Leccion>=3.97&&Leccion<5.7)||
                 (escena==6&&((Leccion>=3.1&&Leccion<5.)||(Leccion>=7.&&Leccion<8.)))||
                 (escena==7&&Leccion>=4.69&&Leccion<5.44));
        const double escala=destino?1.10+.06*FMath::Cos(10.4*Leccion):1.;
        if(!columna&&(!higado||Leccion>=4.69))Foco2D(p,pos,ancho*escala,alto*escala,Aguja);
        if(destino&&escena!=6&&plano==0&&aumento<=1.45){
            const V2 ancla(pos.X+ancho*escala,pos.Y);
            Rotular(p,ancla,TEXT("VMS"),true,y+h*.27,x,w,Aguja);
        }
        if(aumento<1.5)Bordes(p,plano,x,y,w,h,foto==1&&plano>0);
    }
    p.Hit(x,y,w,h,TEXT("ver.abd.lupa"));
}

void FAstraAbdomenInterno::Atlas(P& p,double x,double y,double w,double h){
    using namespace AstraVMS;
    const int32 etapa=Actual();
    const double iw=w*(etapa<3?.67:.472)-6.,iy=y+83.,ih=h-256.;
    if(!Cargado){Aviso(p,x,iy,iw,ih,TEXT("No se encontró la malla verificada de abdomen."));return;}
    if(!Guias)return;
    auto rotulo=[&](V v,const TCHAR* t,bool der,double yy,uint32 c){
        const V2 u=Proyectar(p,v,x,y,w,h);
        if(u.X>x+8.&&u.X<x+iw-8.&&u.Y>iy+7.&&u.Y<iy+ih-7.)
            Rotular(p,u,t,der,iy+ih*yy,x,iw,c);
    };
    const bool solo=(etapa==1)!=AlternarCapas;
    if(etapa<2&&!solo){
        rotulo(V(-5.9251,9.1978,31.2755),TEXT("Hígado"),false,.22,Dorado);
        rotulo(V(4.9895,9.4253,30.1636),TEXT("Estómago"),true,.23,Azul);
        rotulo(V(9.9704,4.0667,28.5747),TEXT("Bazo al fondo"),true,.51,Gris);
        rotulo(V(-4.49,8.4226,24.0574),TEXT("Colon transverso"),false,.74,Gris);
        rotulo(V(-1.3187,4.4514,23.0252),TEXT("VMS en profundidad"),true,.79,Menta);
    }else if(etapa<2){
        rotulo(V(-1.198,3.7947,30.946),TEXT("Vena porta"),false,.14,Azul);
        rotulo(V(4.0636,.5844,29.2319),TEXT("Vena esplénica"),true,.25,Azul);
        rotulo(V(2.5115,2.7818,28.7443),TEXT("Páncreas"),true,.61,Dorado);
        rotulo(Diana,TEXT("Mesentérica superior"),false,.69,Menta);
    }else if(etapa==2){
        rotulo(Fuente,TEXT("Fuente de rayos X"),false,.19,Dorado);
        rotulo(Detector,TEXT("Detectores"),true,.75,Azul);
        rotulo(V(-10.,3.,Diana.Z),TEXT("Nivel axial"),false,.77,Menta);
    }else{
        const int32 k=etapa-3;
        if(Corte.Despeje<.94){
            rotulo(Corte.Origen+U[k]*(k==1?9.5:11.),TEXT("Plano de corte"),true,.30,Menta);
            return;
        }
        Bordes(p,k,x,iy,iw,ih);
        if(Corte.PasoMalla==Meta){
            if(k==0){
                rotulo(V(-6.67,-1.75,Diana.Z),TEXT("Riñón derecho"),false,.68,Azul);
                rotulo(V(-.06,-.5,Diana.Z),TEXT("Columna"),true,.79,Blanco);
                rotulo(V(-3.68,2.47,Diana.Z),TEXT("Páncreas"),false,.26,Dorado);
            }else if(k==1){
                rotulo(V(Diana.X,7.04,36.51),TEXT("Hígado"),false,.16,Dorado);
                rotulo(V(Diana.X,-.24,20.95),TEXT("Columna"),true,.8,Blanco);
                rotulo(V(Diana.X,3.4,27.29),TEXT("Páncreas"),false,.37,Dorado);
            }else{
                rotulo(V(-8.19,Diana.Y,36.45),TEXT("Hígado"),false,.18,Dorado);
                rotulo(V(-1.4,Diana.Y,30.79),TEXT("Vena porta"),true,.19,Azul);
                rotulo(V(-.02,Diana.Y,26.94),TEXT("Páncreas"),true,.4,Dorado);
            }
            const V2 foco=Proyectar(p,Diana,x,y,w,h);
            rotulo(Diana,TEXT("VMS"),k==0,k==0?.22:.71,Menta);
            Foco2D(p,foco,12.+4.*Zoom,11.+4.*Zoom,Menta);
        }
    }
}

void FAstraAbdomenInterno::Panel(P& p,double x,double y,double w,double h){
    using namespace AstraVMS;
    const int32 etapa=Actual();
    const double ix=x+18.,iw=w-36.;
    p.Caja(x,y,w,h,Superficie);
    const bool solo=(etapa==1)!=AlternarCapas;
    const TCHAR* titulo[]={TEXT("Orientarse en el abdomen"),TEXT("Seguir el drenaje venoso"),TEXT("De rayos X a un corte")};
    p.Txt(ix,y+14.,titulo[etapa],17.,Blanco,true,iw);
    p.Caja(ix,y+51.,iw,1.,Borde);
    if(etapa==0){
        TextoGuia(p,ix,y+65.,iw,TEXT("01    Primero, la derecha del paciente"),
            TEXT("En una vista frontal, el hígado queda a la izquierda de la pantalla. El estómago se extiende hacia el otro lado."),Dorado);
        TextoGuia(p,ix,y+185.,iw,TEXT("02    Después, la profundidad"),
            TEXT("La columna está detrás del abdomen. Los riñones quedan a sus lados. La vena mesentérica superior, o VMS, pasa cerca del páncreas."),Menta);
    }else if(etapa==1){
        TextoGuia(p,ix,y+65.,iw,TEXT("01    Del intestino hacia el hígado"),
            TEXT("Seguí la vena verde desde abajo. La VMS recoge sangre del intestino y asciende hacia la vena esplénica, que viene del bazo."),Menta);
        TextoGuia(p,ix,y+185.,iw,TEXT("02    Confluencia portal"),
            TEXT("Ambas venas forman la porta detrás del cuello del páncreas. Los puntos dorados indican el sentido del drenaje. La velocidad es ilustrativa."),Azul);
    }else{
        TextoGuia(p,ix,y+65.,iw,TEXT("01    Lo que mide el detector"),
            TEXT("Una radiografía superpone estructuras en una proyección. En una TC, la fuente gira y los detectores miden cuánta radiación atraviesa el cuerpo desde muchos ángulos."),Dorado);
        TextoGuia(p,ix,y+185.,iw,TEXT("02    Lo que reconstruye el equipo"),
            TEXT("Con esas medidas estima la atenuación en cada región. El volumen permite ver cortes axiales y reconstrucciones sagitales y coronales."),Azul);
    }
    p.Caja(ix,y+h-112.,iw,1.,Borde);
    if(etapa<2){
        if(!Pelicula)p.Boton(ix,y+h-96.,iw,33.,solo?TEXT("Recuperar vísceras vecinas"):TEXT("Despejar el trayecto de la vena"),TEXT("ver.abd.capas"),solo,12.);
        p.Parrafo(ix,y+h-52.,iw,TEXT("Las mallas del atlas son independientes y algunas se superponen cerca de la unión."),11.2,Gris,2);
    }else{
        p.Txt(ix,y+h-92.,TEXT("Guía geométrica del haz"),12.5,Menta,true,iw);
        p.Parrafo(ix,y+h-61.,iw,TEXT("El barrido es esquemático. El atlas solo aporta superficies, sin mediciones de atenuación."),11.7,Gris,3);
    }
}

void FAstraAbdomenInterno::Lamina(P& p,double x,double y,double w,double h){
    using namespace AstraVMS;
    const int32 k=Clinica();
    const bool detalle=Actual()==6;
    if(detalle){
        const double campo=w*.565;
        const double factor=!AutoLupa?Lupa:1.+1.12*Paso(T-Inicio[6],1.8,8.);
        Imagen(p,TresMeses?1:0,k,x,y,campo-8.,h,factor,false);
        const double ix=x+campo+20.,iw=w-campo-40.;
        p.Caja(x+campo,y,w-campo,h,Superficie);
        p.Txt(ix,y+12.,TEXT("Qué significa un defecto de llenado"),16.6,Blanco,true,iw);
        p.Caja(ix,y+49.,iw,1.,Borde);
        TextoGuia(p,ix,y+62.,iw,TEXT("1    Seguí el interior de la vena"),
            TEXT("La luz es el espacio por donde circula la sangre. El contraste yodado aumenta la atenuación de los rayos X y hace más visible la sangre opacificada."),Azul);
        TextoGuia(p,ix,y+179.,iw,TresMeses?TEXT("2    Localizá la flecha del seguimiento"):TEXT("2    Mirá dónde termina la flecha roja"),
            TresMeses?TEXT("El informe describe la vena permeable, sin defecto residual. El nivel y el contraste de la captura son distintos al estudio inicial."):
            TEXT("La flecha señala una zona dentro del vaso que se realza menos que la sangre de alrededor. Los autores la interpretaron como un trombo que no cerraba toda la luz."),Dorado);
        if(Leyendo()){
            const bool primero=Leccion<3.,ultimo=Leccion>=8.;
            const double yy=primero?y+62.:ultimo?y+h-101.:y+179.;
            p.Caja(ix-10.,yy,3.,ultimo?85.:99.,primero?Azul:ultimo?Menta:Dorado);
            if(h>490.){
                const TCHAR* puntos[]={TEXT("Buscá la vena señalada"),TEXT("Luz   ·   Interior del vaso"),
                    TEXT("Contraste yodado   ·   Más atenuación"),TEXT("La flecha roja pertenece a la publicación"),
                    TEXT("Compará el realce dentro del vaso"),TEXT("Defecto de llenado"),
                    TEXT("El informe describe paso parcial"),TEXT("El recuadro orienta la lectura"),
                    TEXT("Importa la fase del contraste"),TEXT("Hacen falta los cortes vecinos"),
                    TEXT("Acá vemos figuras seleccionadas")};
                const int i=FMath::Clamp(int(Leccion),0,10);
                p.Caja(ix,y+h-177.,iw,47.,Campo);
                p.Txt(ix+12.,y+h-165.,puntos[i],13.7,Blanco,true,iw-22.);
                p.Caja(ix,y+h-130.,iw*Paso(Leccion,i,i+1.),2.,i<3?Azul:i>=8?Menta:Dorado);
            }
        }
        p.Caja(ix,y+h-112.,iw,1.,Borde);
        p.Txt(ix,y+h-98.,TEXT("Cómo evitar una lectura apresurada"),12.4,Menta,true,iw);
        p.Parrafo(ix,y+h-69.,iw,TEXT("Un tono oscuro aislado no basta. Hay que seguir el vaso en cortes contiguos y revisar la fase de contraste. Aquí solo se dispone de figuras publicadas."),11.8,Gris,3);
        return;
    }
    const double anchoTexto=FMath::Clamp(w*.37,270.,335.);
    const double img=w-anchoTexto-8.;
    Imagen(p,TresMeses?1:0,k,x,y,img,h,Lupa,true);
    p.Caja(x+img+8.,y,anchoTexto,h,Superficie);
    const double iy=y+13.,tx=x+img+22.,tw=anchoTexto-28.;
    p.Txt(tx,iy,TEXT("TC   ·   FIG. ")+FString::FromInt(TresMeses?2:1)+Letras[k],11.4,Azul,true,tw);
    p.Txt(tx,iy+26.,TresMeses?TEXT("A los tres meses"):TEXT("Estudio inicial"),15.1,Blanco,true,tw);
    const TCHAR* angulo[]={
        TEXT("Mirá desde los pies. La parte anterior queda arriba. Tu izquierda muestra la derecha del paciente."),
        TEXT("Mirá el perfil. La pared anterior queda a la izquierda y la columna a la derecha. La cabeza queda arriba."),
        TEXT("Mirá de frente. La cabeza queda arriba. La derecha del paciente aparece a la izquierda de la imagen.")
    };
    const TCHAR* referencia[]={
        TEXT("Buscá la vértebra clara atrás y el hígado a tu izquierda. Seguí la flecha hasta la vena."),
        TEXT("La vena queda por delante de la columna, cerca de la unión con la esplénica."),
        TEXT("Reconocé primero el hígado. Las flechas dirigen la vista hacia el sistema venoso mesentérico.")
    };
    p.Parrafo(tx,iy+65.,tw,angulo[k],11.8,Blanco,5);
    p.Caja(tx,iy+171.,tw,1.,Borde);
    p.Txt(tx,iy+184.,TEXT("Dónde mirar"),12.3,Dorado,true,tw);
    p.Parrafo(tx,iy+212.,tw,TresMeses?TEXT("La flecha del control está en otro encuadre. En este estudio los autores describen la vena abierta, sin defecto residual."):referencia[k],11.6,Gris,5);
    if(!Pelicula)p.Boton(tx,y+h-85.,tw,32.,TresMeses?TEXT("Volver a la TC inicial"):TEXT("Ver TC de tres meses"),TEXT("ver.abd.control"),TresMeses,11.8);
    p.Txt(tx,y+h-41.,Pelicula?TEXT("VMS   ·   Vena mesentérica superior"):TEXT("Clic en la TC para ampliar"),11.,Tenue,false,tw,1);
}

void FAstraAbdomenInterno::Final(P& p,double x,double y,double w,double h){
    using namespace AstraVMS;
    const int32 etapa=Actual(),k=Clinica();
    if(etapa==7){
        const double col=(w-13.)*.5;
        for(int32 n=0;n<2;++n){
            const double ix=x+n*(col+13.);
            p.Caja(ix,y,col,h,Superficie);
            const FString cab=FString::Printf(TEXT("FIG. %d%s   ·   %s"),n+1,Letras[k],
                n==0?TEXT("INICIO"):TEXT("TRES MESES"));
            p.Txt(ix+13.,y+6.,cab,12.2,n?Menta:Dorado,true,col-24.);
            Imagen(p,n,k,ix,y+35.,col,h-79.,Lupa,false);
            if(Leyendo()){
                const double z=Leccion;
                const bool destacar=(z<1.||z>=2.&&z<3.)||
                                    (n==0&&(z>=1.&&z<1.42||z>=5.&&z<5.48))||
                                    (n==1&&(z>=1.42&&z<2.||z>=5.48&&z<7.));
                if(destacar){
                    const double largo=FMath::Clamp((z-FMath::FloorToDouble(z))/.25,.1,1.);
                    p.Caja(ix,y+32.,col*largo,3.,n?Menta:Dorado);
                }
                if(z>=3.&&z<4.){
                    p.Caja(ix+7.,y+43.,col-14.,32.,Fondo,.96f);
                    p.Txt(ix+14.,y+49.,n?TEXT("Tratamiento posterior citado   ·   Apixabán"):TEXT("Durante la internación   ·   Heparina"),12.2,n?Menta:Dorado,true,col-28.,1);
                }
            }
            p.Txt(ix+10.,y+h-34.,n?TEXT("Vena permeable según el informe. El defecto ya no se observa."):
                TEXT("Defecto de llenado con paso parcial de contraste."),12.2,Blanco,false,col-20.,1);
        }
        return;
    }
    const double izq=w*.48;
    const double col=(izq-11.)*.5;
    const double fotos=FMath::Min(h-99.,col*1.04);
    p.Caja(x,y,izq,h,Superficie);
    for(int32 n=0;n<2;n++){
        const double ix=x+n*(col+11.);
        p.Txt(ix+11.,y+9.,n?TEXT("TC   ·   3 MESES"):TEXT("TC   ·   INICIAL"),11.8,n?Menta:Dorado,true,col-20.);
        Imagen(p,n,k,ix,y+38.,col,fotos,Lupa,false);
    }
    p.Parrafo(x+12.,y+fotos+48.,izq-24.,TEXT("El caso describe resolución radiológica a los tres meses tras anticoagulación con apixabán. Los dos encuadres son distintos."),11.7,Gris,2,true);
    p.Caja(x+izq+14.,y,w-izq-14.,h,Superficie);
    const double tx=x+izq+34.,tw=w-izq-54.;
    p.Txt(tx,y+12.,TEXT("¿Qué se puede concluir de estas imágenes?"),16.2,Blanco,true,tw);
    p.Parrafo(tx,y+54.,tw,TEXT("El informe describe una variante hereditaria de la protrombina, G20210A. Predispone a trombosis. ¿Cuál de estas afirmaciones se apoya en la TC?"),12.,Gris,4);
    const TCHAR* opciones[]={TEXT("A    El color del vaso revela la variante genética."),
        TEXT("B    El defecto descrito al inicio ya no se aprecia en el control."),
        TEXT("C    La comparación demuestra qué fármaco es superior.")};
    const bool explica=Leyendo()&&Leccion>=2.&&Pregunta<0;
    const int32 respuesta=explica?1:Pregunta;
    for(int32 i=0;i<3;++i)p.Boton(tx,y+143.+44.*i,tw,35.,opciones[i],
        FString::Printf(TEXT("ver.abd.resp.%d"),i),respuesta==i,11.8);
    p.Caja(tx,y+287.,tw,1.,Borde);
    const TCHAR* razones[]={
        TEXT("La variante se conoce por el estudio genético. No se distingue en una imagen de los vasos."),
        TEXT("Correcto. El informe compara el defecto inicial con su resolución. El cambio es radiológico y está documentado en esta persona."),
        TEXT("Un caso describe una evolución. Para comparar tratamientos se necesitan datos de grupos comparables y un diseño adecuado.")
    };
    const int razon=explica?(Leccion<4.?1:Leccion<5.?0:2):respuesta;
    const TCHAR* concepto[]={TEXT("A    /    Qué exige un estudio genético"),
        TEXT("B    /    Evidencia del seguimiento"),TEXT("C    /    Qué exige comparar tratamientos")};
    const uint32 tono=razon==1?Menta:Dorado;
    if(explica&&razon!=1)p.Caja(tx-6.,y+143.+razon*44.,3.,35.,Dorado);
    p.Txt(tx,y+301.,razon<0?TEXT("Separá imagen, predisposición y causalidad"):concepto[razon],12.6,tono,true,tw);
    p.Parrafo(tx,y+331.,tw,razon<0?TEXT("Elegí una afirmación. Podés volver a los otros planos sin salir del caso."):razones[razon],12.,Blanco,4);
    if(explica&&h>482.){
        const TCHAR* vinculos[]={TEXT("Variante hereditaria    /    Análisis genético"),
             TEXT("Cambio del vaso    /    Dos estudios de una persona"),
             TEXT("Efecto comparativo    /    Estudios de grupos")};
        p.Caja(tx,y+h-67.,tw,46.,Campo);
        p.Txt(tx+12.,y+h-54.,vinculos[razon],13.3,tono,true,tw-24.);
    }
}

void FAstraAbdomenInterno::Marco(P& p,double x,double y,double w,double h){
    using namespace AstraVMS;
    const int32 etapa=Actual(),k=Clinica();
    p.Caja(x,y,w,82.,Fondo);
    const double col=(w-4.-8.*5.)/9.;
    for(int32 i=0;i<9;i++){
        const double ix=x+2.+i*(col+5.);
        const FString etiqueta=FString::Printf(TEXT("%d   %s"),i+1,Titulo[i]);
        const bool puntero=p.Cursor.X>ix&&p.Cursor.X<ix+col&&p.Cursor.Y>y+2.&&p.Cursor.Y<y+39.;
        if(i==etapa||puntero)p.Caja(ix,y+2.,col,35.,Superficie);
        p.Txt(ix+5.,y+9.,etiqueta,11.7,i==etapa?Menta:puntero?Blanco:Gris,i==etapa,col-10.,1);
        p.Caja(ix,y+38.,col,i==etapa?2.6:1.,i==etapa?Menta:Borde);
        p.Hit(ix,y+2.,col,39.,FString::Printf(TEXT("ver.abd.etapa.%d"),i));
    }
    if(etapa<3){
        const TCHAR* nombres[]={TEXT("Abdomen superior   /   Referencias anatómicas"),TEXT("Vena mesentérica superior   /   Sistema porta"),
             TEXT("Adquisición de una TC   /   Haz de rayos X")};
        p.Txt(x+7.,y+50.,nombres[etapa],14.5,Blanco,true,w*.66);
        p.Txt(x+w*.68,y+52.,TEXT("ATLAS 3D   ·   REPRESENTACIÓN DIDÁCTICA"),11.,Azul,true,w*.31,2);
    }else if(etapa<6){
        p.Txt(x+7.,y+50.,FString(TEXT("Atlas 3D    /    Plano "))+NombrePlano[k],14.5,Blanco,true,w*.28);
        const bool libre=Manual>=0&&Manual!=Meta;
        p.Txt(x+w*.29,y+51.,libre?TEXT("Plano desplazado"):Corte.Despeje<.98?TEXT("Corte en movimiento"):TEXT("Sección de la malla"),11.7,libre?Dorado:Menta,true,w*.17,2);
        p.Txt(x+w*.482,y+51.,TEXT("Caso publicado   ·   TC abdominal con contraste"),13.5,Blanco,true,w*.302);
        p.Txt(x+w*.789,y+52.,TEXT("Muestra ajena al atlas"),11.,Gris,false,w*.2,2);
    }else{
        const TCHAR* nombres[]={TEXT("Lectura del contraste"),TEXT("Evolución del hallazgo"),TEXT("Trombofilia y límites del caso")};
        p.Txt(x+7.,y+50.,nombres[etapa-6],14.6,Blanco,true,w*.4);
        p.Txt(x+w*.43,y+52.,FString(TEXT("Plano "))+NombrePlano[k]+TEXT("   ·   Flechas rojas de los autores"),11.6,Gris,false,w*.38,2);
        if(!Pelicula)p.Boton(x+w-226.,y+45.,220.,31.,TEXT("Volver al corte 3D"),FString::Printf(TEXT("ver.abd.etapa.%d"),3+k),false,11.6);
    }
    const double ay=y+h-172.;
    p.Caja(x,ay,w,172.,Fondo);
    p.Caja(x,ay,w,1.,Borde);
    if(etapa>=3&&etapa<=5){
        const double l=x+13.,r=w*.297;
        const int32 indice=Corte.PasoMalla;
        p.Txt(l,ay+6.,TEXT("Plano del atlas"),11.3,Menta,true,r*.46);
        const double mm=(Corte.Coordenada-Diana[Eje[k]])*10.;
        p.Txt(l+r*.47,ay+6.,indice==Meta?TEXT("Centro de la VMS"):Numero(mm,1)+TEXT(" mm desde la diana"),11.2,Gris,false,r*.53,2);
        p.Caja(l,ay+38.,r,3.,Borde);p.Caja(l,ay+38.,r*indice/Ultimo,3.,Menta);
        p.Caja(l+r*Meta/Ultimo-1.,ay+31.,2.,17.,Dorado);
        p.Caja(l+r*indice/Ultimo-3.,ay+32.,6.,15.,Blanco);
        p.Hit(l,ay+25.,r,28.,TEXT("ver.abd.corte"));
        if(!Pelicula)p.Boton(l+r+16.,ay+12.,115.,35.,TEXT("Ir a la VMS"),TEXT("ver.abd.diana"),indice==Meta,11.5);
        if(!Pelicula)p.Boton(l+r+137.,ay+12.,98.,35.,TEXT("Repetir"),TEXT("ver.abd.repetir"),false,11.4);
        if(Pelicula)p.Txt(l+r+22.,ay+17.,TEXT("Corte geométrico"),12.3,Blanco,true,211.,1);
        const double ix=l+r+257.;
        p.Parrafo(ix,ay+7.,x+w-ix-13.,Manual>=0&&Manual!=Meta?
            TEXT("Cambiaste el nivel del atlas. La figura publicada sigue fija. Volvé a la diana para ubicar la vena."):
            TEXT("Buscá la vena verde en el atlas y la flecha roja en la TC. Muestran el mismo vaso en cuerpos distintos y a niveles que pueden variar."),11.8,Gris,2);
    }else if(etapa>=6){
        for(int32 i=0;i<3;i++)p.Boton(x+5.+i*117.,ay+13.,111.,34.,NombrePlano[i],
            FString::Printf(TEXT("ver.abd.plano.%d"),i),k==i,11.6);
        const double iz=x+(etapa==6&&!Pelicula?567.:377.);
        if(etapa==6&&!Pelicula)p.Boton(x+369.,ay+13.,180.,34.,TresMeses?TEXT("Ver TC inicial"):TEXT("Ver a tres meses"),TEXT("ver.abd.control"),TresMeses,11.6);
        const TCHAR* limites[]={
            TEXT("Las flechas son de la publicación. La ventana dorada es solo una guía de lectura. No delimita ni mide el coágulo."),
            TEXT("El seguimiento corresponde a la misma persona. Cambian el nivel, el encuadre y el realce. Compará el hallazgo descrito, no los píxeles."),
            TEXT("La variante heredada favorece la coagulación. El informe no permite atribuirle por sí sola el evento ni comparar tratamientos.")
        };
        p.Parrafo(iz,ay+8.,x+w-iz-12.,limites[etapa-6],12.,Gris,2);
    }else{
        const TCHAR* nota[]={
            TEXT("Las imágenes clínicas que siguen proceden de otra persona. El atlas enseña dónde buscar la vena. No reconstruye su abdomen."),
            TEXT("El corte de referencia atraviesa la VMS por debajo de la unión portal. La posición del marcador se conserva al cambiar de plano."),
            TEXT("En la TC, el equipo reconstruye un volumen a partir de muchas proyecciones. Mover el plano del atlas solo enseña la geometría.")
        };
        p.Txt(x+8.,ay+16.,nota[etapa],12.4,Gris,false,w-197.);
        if(!Pelicula)p.Boton(x+w-172.,ay+12.,166.,34.,TEXT("Ver el corte axial"),TEXT("ver.abd.etapa.3"),false,11.5);
    }
    if(Pelicula){
        // El vídeo tiene un único reloj. Esta banda muestra el cambio de
        // referencia al recorrer los pasos, en vez de dibujar un segundo control.
        static const TCHAR* A[]={TEXT("Vista anterior"),TEXT("Vena mesentérica superior"),
            TEXT("Fuente"),TEXT("Vista desde los pies"),TEXT("Perfil"),TEXT("Vista de frente"),
            TEXT("Luz del vaso"),TEXT("Estudio inicial"),TEXT("Hallazgo en la TC")};
        static const TCHAR* B[]={TEXT("Hígado y páncreas"),TEXT("Vena esplénica"),
            TEXT("Atenuación"),TEXT("Columna e hígado"),TEXT("Columna"),TEXT("Hígado y porta"),
            TEXT("Flecha del artículo"),TEXT("Otro nivel de corte"),TEXT("Prueba genética")};
        static const TCHAR* C[]={TEXT("Posición de la vena"),TEXT("Vena porta"),
            TEXT("Reconstrucción del corte"),TEXT("Vena mesentérica superior"),TEXT("Vaso por delante"),TEXT("Venas del mesenterio"),
            TEXT("Límites de la imagen"),TEXT("Informe del control"),TEXT("Comparación de grupos")};
        const TCHAR* textos[]={A[etapa],B[etapa],C[etapa]};
        const double reloj=(T-Inicio[etapa])/(Inicio[etapa+1]-Inicio[etapa]);
        const int orden=etapa==3?int(Leccion>=3.)+int(Leccion>=5.):
            etapa==4?int(Leccion>=3.)+int(Leccion>=4.):
            etapa==5?int(Leccion>=2.)+int(Leccion>=4.):
            etapa==6?int(Leccion>=3.)+int(Leccion>=8.):
            etapa==7?int(Leccion>=4.)+int(Leccion>=6.):
            etapa==8?int(Leccion>=4.)+int(Leccion>=5.):FMath::Clamp(int(reloj*3.),0,2);
        const double paso=(w-44.)/3.;
        for(int32 j=0;j<3;j++){
            const double inicio=x+11.+j*(paso+11.);
            p.Caja(inicio,ay+68.,paso,54.,j==orden?0x143542:Superficie);
            p.Caja(inicio,ay+68.,3.,54.,j==orden?Menta:Borde);
            p.Txt(inicio+15.,ay+84.,FString::Printf(TEXT("0%d"),j+1),12.5,j==orden?Menta:Tenue,true,36.);
            p.Txt(inicio+54.,ay+83.,textos[j],13.8,j==orden?Blanco:Gris,true,paso-69.);
        }
    }else{
    const double sx=x+8.,sw=w-16.,sy=ay+68.;
    p.Caja(sx,sy,sw,3.,Borde);p.Caja(sx,sy,sw*T/Inicio[9],3.,Menta);
    for(int32 i=1;i<9;i++)p.Caja(sx+sw*Inicio[i]/Inicio[9],sy-3.,1.4,9.,Gris);
    p.Caja(sx+sw*T/Inicio[9]-2.5,sy-5.,5.,13.,Blanco);
    p.Hit(sx,sy-9.,sw,21.,TEXT("ver.abd.t"));
    const double by=ay+88.;
    p.Boton(x+5.,by,42.,36.,TEXT("<"),TEXT("ver.abd.prev"),false,14.);
    p.Boton(x+53.,by,124.,36.,T>=Inicio[9]?TEXT("Reiniciar"):Pausa?TEXT("Continuar"):TEXT("Pausa"),TEXT("ver.abd.play"),true,12.);
    p.Boton(x+183.,by,42.,36.,TEXT(">"),TEXT("ver.abd.next"),false,14.);
    p.Txt(x+244.,by+7.,Reloj(T)+TEXT("   /   ")+Reloj(Inicio[9]),12.7,Blanco,true,127.);
    p.Boton(x+383.,by,82.,36.,Numero(Velocidad,Velocidad==1.?0:1)+TEXT("×"),TEXT("ver.abd.vel"),false,12.);
    p.Boton(x+472.,by,118.,36.,TEXT("Repetir paso"),TEXT("ver.abd.repetir"),false,11.6);
    const double derecha=x+w-481.;
    p.Boton(derecha,by,121.,36.,TEXT("Rótulos"),TEXT("ver.abd.guias"),Guias,11.5);
    p.Boton(derecha+137.,by,39.,36.,TEXT("−"),TEXT("ver.abd.menos"),false,14.);
    const double muestra=Lente(0,etapa<6?Zoom:etapa==6&&AutoLupa?1.+1.12*Paso(T-Inicio[6],1.8,8.):Lupa);
    p.Txt(derecha+182.,by+7.,TEXT("Zoom  ")+Numero(muestra)+TEXT("×"),12.1,Blanco,true,104.,1);
    p.Boton(derecha+292.,by,39.,36.,TEXT("+"),TEXT("ver.abd.mas"),false,14.);
    p.Boton(derecha+339.,by,136.,36.,TEXT("Encuadrar"),TEXT("ver.abd.ajustar"),false,11.5);
    }
    p.Caja(x,y+h-34.,w,1.,Borde);
    p.Txt(x+7.,y+h-27.,TEXT("TC   ·   Ahmad y cols.   ·   Cureus 2026   ·   Fig. 1 y 2   ·   DOI 10.7759/cureus.106724   ·   CC BY 4.0   ·   Encuadres y guías de Astra"),10.6,Tenue,false,w*.69);
    p.Txt(x+w*.706,y+h-27.,TEXT("Atlas   ·   BodyParts3D, DBCLS   ·   Cortes de Astra"),10.6,Tenue,false,w*.286,2);
}

void FAstraAbdomenInterno::Dibujar(P& p,double x,double y,double w,double h){
    const int32 etapa=Actual();
    const double cy=y+83.,ch=h-256.;
    if(etapa<6)Atlas(p,x,y,w,h);
    if(etapa<3)Panel(p,x+.67*w+6.,cy,.33*w-6.,ch);
    else if(etapa<6)Lamina(p,x+.472*w+6.,cy,.528*w-6.,ch);
    else if(etapa==6)Lamina(p,x,cy,w,ch);
    else Final(p,x,cy,w,ch);
    Marco(p,x,y,w,h);
}

FAstraAbdomenInterno& FAstraCorteAbdomen::Abrir(){
    if(!Estado)Estado=MakeShared<FAstraAbdomenInterno>();
    return *Estado;
}
void FAstraCorteAbdomen::Construir(FAstraDibujo& e,double dt,double,double,double,double){
    Abrir().Construir(e,dt);
}
void FAstraCorteAbdomen::Pintar(FAstraPintor& p,double x,double y,double ancho,double alto,double frase,bool pelicula){
    auto& estado=Abrir();
    estado.Leccion=frase;estado.Pelicula=pelicula;
    estado.Dibujar(p,x,y,ancho,alto);
    estado.Leccion=-1.;estado.Pelicula=false;
}
bool FAstraCorteAbdomen::Rueda(double delta){
    if(!FMath::IsFinite(delta))return false;
    Abrir().CambiarZoom(delta);
    return true;
}
bool FAstraCorteAbdomen::Orden(const FString& codigo,double fraccion){
    using namespace AstraVMS;
    if(!codigo.StartsWith(TEXT("ver.abd.")))return false;
    auto& d=Abrir();
    const FString k=codigo.Mid(8);
    const int32 actual=d.Actual();
    if(k==TEXT("play")){
        if(d.T>=Inicio[9]){
            d.Fijar(0.);d.Pausa=false;d.Pregunta=-1;
        }else{
            d.Pausa=!d.Pausa;
            if(!d.Pausa&&d.Manual>=0){d.Manual=-1;d.Fijar(PausaEn[actual]);}
        }
    }else if(k==TEXT("prev"))d.Ir(actual-1);
    else if(k==TEXT("next"))d.Ir(actual+1);
    else if(k==TEXT("vel"))d.Velocidad=d.Velocidad==1.?.5:(d.Velocidad==.5?1.5:1.);
    else if(k==TEXT("repetir")){
        d.Fijar(Inicio[actual]);d.Pausa=false;d.Zoom=d.Lupa=1.;d.AutoLupa=true;
        d.TresMeses=false;d.AlternarCapas=false;
    }else if(k==TEXT("guias"))d.Guias=!d.Guias;
    else if(k==TEXT("capas")&&actual<2)d.AlternarCapas=!d.AlternarCapas;
    else if(k==TEXT("control"))d.TresMeses=!d.TresMeses;
    else if(k==TEXT("t")&&FMath::IsFinite(fraccion)){
        d.Fijar(Inicio[9]*FMath::Clamp(fraccion,0.,1.));d.Pausa=true;
    }else if(k==TEXT("corte")&&actual>=3&&actual<=5&&FMath::IsFinite(fraccion)){
        d.Pausa=true;
        d.Manual=FMath::Clamp(FMath::RoundToInt32(Ultimo*FMath::Clamp(fraccion,0.,1.)),0,Ultimo);
        d.Zoom=d.Lupa=1.;
    }else if(k==TEXT("diana")&&actual>=3&&actual<=5){
        d.Ir(actual);d.Guias=true;
    }else if(k==TEXT("mas"))d.CambiarZoom(1.);
    else if(k==TEXT("menos"))d.CambiarZoom(-1.);
    else if(k==TEXT("ajustar")){d.Zoom=d.Lupa=1.;d.AutoLupa=false;}
    else if(k==TEXT("lupa")){
        const double actualLupa=actual==6&&d.AutoLupa?1.+1.12*Paso(d.T-Inicio[6],1.8,8.):d.Lupa;
        d.AutoLupa=false;d.Lupa=actualLupa>1.4?1.:2.15;
        if(actual<6)d.Zoom=d.Lupa;
    }else if(k.StartsWith(TEXT("etapa.")))d.Ir(FCString::Atoi(*k.Mid(6)));
    else if(k.StartsWith(TEXT("plano."))){
        d.PlanoTC=FMath::Clamp(FCString::Atoi(*k.Mid(6)),0,2);
        if(actual<6)d.Ir(3+d.PlanoTC);
    }else if(k.StartsWith(TEXT("resp."))){
        d.Pregunta=FMath::Clamp(FCString::Atoi(*k.Mid(5)),0,2);d.Pausa=true;
    }else return false;
    d.Resolver();return true;
}
FString FAstraCorteAbdomen::Seleccion()const{
    const int32 fase=Etapa();
    if(fase<=5)return AstraVMS::Titulo[fase];
    const int32 k=Estado?Estado->Clinica():0;
    return FString::Printf(TEXT("%s   ·   %s"),AstraVMS::Titulo[fase],AstraVMS::NombrePlano[k]);
}
FVector FAstraCorteAbdomen::Centro()const{return Estado?Estado->Cam.Centro:FVector(0.,1.,26.45);}
double FAstraCorteAbdomen::Alto()const{return Estado?Estado->Cam.Alto:52.;}
double FAstraCorteAbdomen::Giro()const{return Estado?Estado->Cam.Giro:-126.;}
double FAstraCorteAbdomen::Elevacion()const{return Estado?Estado->Cam.Elev:14.;}
double FAstraCorteAbdomen::FraccionX()const{return Estado?Estado->Cam.X:.335;}
double FAstraCorteAbdomen::FraccionY()const{return Estado?Estado->Cam.Y:.435;}
void FAstraCorteAbdomen::Optica(double distanciaCm,bool centroOptico){
    auto& d=Abrir();
    d.Distancia=FMath::IsFinite(distanciaCm)?FMath::Max(0.,distanciaCm):0.;
    d.Optico=centroOptico;
}
void FAstraCorteAbdomen::Tiempo(double segundos){Abrir().Fijar(segundos);}
double FAstraCorteAbdomen::Tiempo()const{return Estado?Estado->T:0.;}
double FAstraCorteAbdomen::Duracion()const{return AstraVMS::Inicio[9];}
void FAstraCorteAbdomen::Pausa(bool detenida){Abrir().Pausa=detenida;}
bool FAstraCorteAbdomen::EnPausa()const{return Estado&&Estado->Pausa;}
void FAstraCorteAbdomen::Etapa(int32 indice){Abrir().Ir(indice);}
int32 FAstraCorteAbdomen::Etapa()const{return Estado?Estado->Actual():0;}

// Conservar las selecciones y la escala sin duplicar señales, mallas ni mapas.
TFunction<void(FAstraCorteAbdomen&)> FAstraCorteAbdomen::MemoriaDeLectura()const{
    if(!Estado)return {};
    const auto& previo=*Estado;
    return [
        valorT=previo.T,
        valorZoom=previo.Zoom,
        valorLupa=previo.Lupa,
        valorVelocidad=previo.Velocidad,
        valorPausa=previo.Pausa,
        valorGuias=previo.Guias,
        valorTresMeses=previo.TresMeses,
        valorAlternarCapas=previo.AlternarCapas,
        valorAutoLupa=previo.AutoLupa,
        valorManual=previo.Manual,
        valorPlanoTC=previo.PlanoTC,
        valorPregunta=previo.Pregunta
    ](FAstraCorteAbdomen& destino){
        auto& receptor=destino.Abrir();
        receptor.T=valorT;
        receptor.Zoom=valorZoom;
        receptor.Lupa=valorLupa;
        receptor.Velocidad=valorVelocidad;
        receptor.Pausa=valorPausa;
        receptor.Guias=valorGuias;
        receptor.TresMeses=valorTresMeses;
        receptor.AlternarCapas=valorAlternarCapas;
        receptor.AutoLupa=valorAutoLupa;
        receptor.Manual=valorManual;
        receptor.PlanoTC=valorPlanoTC;
        receptor.Pregunta=valorPregunta;
        receptor.Resolver();
    };
}


// Lectura complementaria de la evolución. Reutiliza los recortes axiales, la
// flecha de la publicación y las anclas que ya se estudiaron en el abdomen.
void FAstraCorteAbdomen::ConsultaAxial(FAstraPintor& p,int32 indice,double x,double y,double w,double h,double lupa){
    using namespace AstraVMS;
    auto& original=Abrir().Fotos[indice==0?0:1];
    if(!original.Cargar(indice)){Aviso(p,x,y,w,h,TEXT("Falta la TC del caso"));return;}
    const auto& f=TC[indice][0];
    const double e=FMath::Max(1.,lupa)*FMath::Min(w/f.W,h/f.H);
    const double dw=FMath::Min(w,f.W*e),dh=FMath::Min(h,f.H*e);
    const double ix=x+.5*(w-dw),iy=y+.5*(h-dh);
    const double ox=ix-f.X*e-FMath::Clamp((f.Objetivo.X-f.X)*e-dw*.5,0.,FMath::Max(0.,f.W*e-dw));
    const double oy=iy-f.Y*e-FMath::Clamp((f.Objetivo.Y-f.Y)*e-dh*.5,0.,FMath::Max(0.,f.H*e-dh));
    p.Caja(x,y,w,h,Campo);
    p.L.PushClip(FSlateClippingZone(p.Geo(ix,iy,dw,dh)));
    FSlateDrawElement::MakeBox(p.L,++p.Z,p.Geo(ox,oy,original.An*e,original.Al*e),
        &original.Pincel,ESlateDrawEffect::None,FLinearColor::White);
    const FVector2D v(ox+f.Objetivo.X*e,oy+f.Objetivo.Y*e);
    Foco2D(p,v,42.*e,40.*e,Aguja);
    p.L.PopClip();
}


