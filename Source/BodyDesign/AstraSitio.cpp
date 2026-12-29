#include "AstraSitio.h"
#include "AstraBuscaTalleres.h"
#include "AstraPantalla.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraActor.h"
#include "HAL/PlatformApplicationMisc.h"
#include "GameFramework/PlayerController.h"
#include "Circulacion.h"

// Visor de moléculas. Solo lee complejos observados y contornos precalculados.
// El mapa y las coordenadas tienen bases diferentes y comparten el mismo encuadre.
// No simula el encuentro entre moléculas ni deduce afinidad a partir de la distancia.
namespace AstraSitio
{
using A=FAstraAtlas;
using P=FAstraPintor;
using V=FVector;
using V2=FVector2D;
using JO=TSharedPtr<FJsonObject>;
static constexpr uint32 Oro=0xFFC673,Verde=0x71DBCA,Lila=0xBB9BE9,Trama=0x76CEF3;
static const uint32 Elementos[]={0xffb74c,0x669DFF,0xF35745,0x60D884,0xE3934C,0xFFDC4A,0x6DDB85,0xB980F3,0xB9C4D1,0x8CCC97,0xB04E43,0xBAC2FA,0xA599F1,0xA3D3A3,0xCE9244,0xD47443,0xA5A6B1,0xC48660};
static const double Tam[]={.375,.348,.326,.31,.418,.425,.426,.5,.467,.424,.44,.42,.425,.456,.46,.461,.457,.46};
static FString Numero(double valor,int32 cifras=2){
    return FString::Printf(TEXT("%.*f"),cifras,valor).Replace(TEXT("."),TEXT(","));
}
static FString Base(const FString& Id){
    return Id.StartsWith(TEXT("fx_"))?Id.Mid(3):Id;
}
struct FRegistro{
    FString Caso,Archivo,PDB,EM,Nombre,Proteina,Especie,Tecnica,Titulo,Texto[4],Elemento[2],Ident;
    int32 Dentro[3]={0,0,0},Cantidad=0,Residuos=0,Vecinos=0,Tramos=0;
    double Resolucion=0.,Nivel=0.,Distancia=0.;
    TArray<FString> URLs,Autores;
    bool Desde(const JO& o){
        if(!o)return false;
        auto S=[&](const TCHAR* K){return AstraDatos::Cadena(o,K);};
        Caso=S(TEXT("caso"));Archivo=S(TEXT("archivo"));PDB=S(TEXT("pdb"));EM=S(TEXT("em"));
        for(const TCHAR Simbolo:PDB)if(!FChar::IsAlnum(Simbolo))return false;
        if(PDB.Len()!=4||Archivo!=TEXT("sitio_")+PDB.ToLower()+TEXT(".astra"))return false;
        Nombre=S(TEXT("nombre"));Proteina=S(TEXT("proteina"));Especie=S(TEXT("especie"));Tecnica=S(TEXT("tecnica"));
        Titulo=S(TEXT("titulo"));Texto[0]=S(TEXT("lectura"));Texto[1]=S(TEXT("detalle"));
        Texto[2]=S(TEXT("mecanismo"));Texto[3]=S(TEXT("limite"));
        Cantidad=o->GetIntegerField(TEXT("atomos"));Residuos=o->GetIntegerField(TEXT("aa"));
        Vecinos=o->GetIntegerField(TEXT("residuos"));Tramos=o->GetIntegerField(TEXT("tramos"));
        Resolucion=o->GetNumberField(TEXT("resolucion"));Nivel=o->GetNumberField(TEXT("referencia"));
        Distancia=o->GetNumberField(TEXT("distancia"));
        const auto& dentro=o->GetArrayField(TEXT("dentro"));if(dentro.Num()!=3)return false;
        for(int32 i=0;i<3;i++){Dentro[i]=int32(dentro[i]->AsNumber());if(Dentro[i]<0||Dentro[i]>Cantidad)return false;}
        const auto& n=o->GetArrayField(TEXT("etiquetas"));if(n.Num()!=2)return false;
        for(int32 i=0;i<2;i++)Elemento[i]=n[i]->AsString();
        const auto& Ligando=o->GetArrayField(TEXT("ligando"));
        if(Ligando.Num()!=3)return false;
        Ident=Ligando[1]->AsString();
        for(auto& par:o->GetArrayField(TEXT("fuentes"))){
            const auto& v=par->AsArray();
            if(v.Num()==2&&v[1]->AsString().StartsWith(TEXT("https://"))){
                Autores.Add(v[0]->AsString());URLs.Add(v[1]->AsString());
            }
        }
        return Cantidad>0&&Residuos>0&&!Nombre.IsEmpty()&&!Caso.IsEmpty()&&Resolucion>0.&&Nivel>0.&&URLs.Num()>=2;
    }
};
struct FCatalogo{
    TArray<FRegistro> Filas;
    TMap<FString,int32> Indice;
    FCatalogo(){
        JO datos=AstraDatos::Leer(TEXT("sitios.json"));
        if(!datos||!datos->HasField(TEXT("sitios")))return;
        for(const auto& sitio:datos->GetArrayField(TEXT("sitios"))){
            FRegistro v;
            if(!v.Desde(sitio->AsObject())||Indice.Contains(v.Caso))continue;
            Indice.Add(v.Caso,Filas.Num());Filas.Add(MoveTemp(v));
        }
    }
    const FRegistro* Buscar(const FString& caso)const{
        const int32* i=Indice.Find(Base(caso));
        return i?&Filas[*i]:nullptr;
    }
};
static const FCatalogo& Catalogo(){static const FCatalogo c;return c;}
bool Tiene(const FString& caso){return Catalogo().Buscar(caso)!=nullptr;}
FString Clave(const A& a){return Base(a.Cap().Id);}
FString NombreCorto(const FString& caso){
    if(const auto* r=Catalogo().Buscar(caso))return r->PDB+TEXT("    /    ")+r->Nombre+TEXT("    ·    ")+r->Proteina;
    return {};
}
struct FAtomo{V X;uint8 Elemento=0,Tipo=0,Grupo=0;};
struct FTrazo{TArray<V> Vectores;};
struct FArchivo{
    TArray<uint8> Bin;
    int32 N=0;
    bool Bien=true;
    template<typename T> T Tomar(){
        T x{};
        if(N<0||int64(N)+int64(sizeof(T))>Bin.Num()){Bien=false;return x;}
        FMemory::Memcpy(&x,Bin.GetData()+N,sizeof(T));N+=sizeof(T);return x;
    }
    float Real(){
        float x=Tomar<float>();if(!FMath::IsFinite(x)||FMath::Abs(x)>1000.f)Bien=false;return x;
    }
    V Punto(){double x=Real();double y=Real();double z=Real();return V(x,y,z);}
    int32 Largo(){return Tomar<int32>();}
};
struct FDatos{
    const FRegistro* Fila=nullptr;
    V Centro{0.,0.,0.}; double R=0.,RDet=0.,Medida=0.;
    int32 Exterior=0,Interior=0,Ligando=0;
    TArray<V> Vertices,Normales;
    TArray<FColor> Colores;
    TArray<int32> Indices;
    TArray<FAtomo> Atomos;
    TArray<FIntPoint> Uniones;
    TArray<FTrazo> Contornos[3];
    bool Cargar(const FRegistro& r){
        FArchivo f;
        if(!FFileHelper::LoadFileToArray(f.Bin,*AstraDatos::Ruta(r.Archivo))||f.Bin.Num()<60||f.Bin.Num()>32000000)return false;
        if(FMemory::Memcmp(f.Bin.GetData(),"ASLIG002",8)!=0)return false;
        f.N=8;
        const int32 nv=f.Largo(),ni=f.Largo(),na=f.Largo(),nb=f.Largo();
        Ligando=f.Largo();Interior=f.Largo();Exterior=f.Largo();
        Centro=f.Punto();R=f.Real();RDet=f.Real();Medida=f.Real();
        if(nv<50||nv>190000||ni<6||ni>1200000||ni%3||na<4||na>1400||nb<1||nb>3900||RDet<1.||RDet>=R||R>=140.)return false;
        if(Ligando<1||Ligando>na||Ligando!=r.Cantidad||Interior<0||Interior>=Ligando||Exterior<Ligando||Exterior>=na||Medida<=0.)return false;
        if(f.Bin.Num()<60+nv*20+ni*4+na*16+nb*4+12)return false;
        Vertices.Reserve(nv);Normales.Reserve(nv);Colores.Reserve(nv);
        for(int32 i=0;i<nv;i++){
            Vertices.Add(f.Punto());
            const double x=f.Tomar<int8>(),y=f.Tomar<int8>(),z=f.Tomar<int8>();
            const V n(x,y,z);if(n.Size()<122.||n.Size()>128.)return false;
            Normales.Add(n.GetSafeNormal());
            const uint32 a=f.Tomar<uint8>(),b=f.Tomar<uint8>(),c=f.Tomar<uint8>();
            Colores.Add(AstraColor((a<<16)|(b<<8)|c).ToFColor(false));
            f.Tomar<uint16>();
        }
        Indices.Reserve(ni);
        for(int32 i=0;i<ni;i+=3){
            const int32 x=f.Largo(),y=f.Largo(),z=f.Largo();
            if(!Vertices.IsValidIndex(x)||!Vertices.IsValidIndex(y)||!Vertices.IsValidIndex(z))return false;
            // La base del PDB ya se convirtió una vez en preparar_modelos.py.
            Indices.Add(x);Indices.Add(z);Indices.Add(y);
        }
        for(int32 i=0;i<na;i++){
            auto& t=Atomos.AddDefaulted_GetRef();
            t.X=f.Punto();t.Elemento=f.Tomar<uint8>();t.Tipo=f.Tomar<uint8>();t.Grupo=f.Tomar<uint8>();f.Tomar<uint8>();
            if(t.Elemento>=UE_ARRAY_COUNT(Elementos)||t.Tipo>2||((i<Ligando)!=(t.Tipo==1)))return false;
        }
        if(FMath::Abs(V::Dist(Atomos[Interior].X,Atomos[Exterior].X)-Medida)>.0001||FMath::Abs(r.Distancia-Medida)>.0001)return false;
        for(int32 i=0;i<nb;i++){
            const int32 x=f.Tomar<uint16>(),y=f.Tomar<uint16>();
            if(!Atomos.IsValidIndex(x)||!Atomos.IsValidIndex(y)||Atomos[x].Tipo!=Atomos[y].Tipo||x==y)return false;
            Uniones.Emplace(x,y);
        }
        for(auto& tramos:Contornos){
            const int32 n=f.Largo();if(n<1||n>6000)return false;
            for(int32 i=0;i<n;i++){
                const int32 j=f.Largo();if(j<2||j>6000||j*12>f.Bin.Num()-f.N)return false;
                auto& linea=tramos.AddDefaulted_GetRef().Vectores;linea.Reserve(j);
                for(int32 k=0;k<j;k++)linea.Add(f.Punto());
            }
        }
        if(!f.Bien||f.N!=f.Bin.Num())return false;
        Fila=&r;return true;
    }
};
struct FEstado{
    TSharedPtr<FDatos> Datos;
    double Cerca=0.,Giro=0.,Altura=0.,Zoom=1.,Desde=0.,Hasta=0.,Avance=1.;
    int32 Modo=0,Nivel=1,InicioFuentes=0;
    bool Senal=false,Medir=false,Ocultar=false,Entorno=true,Enlaces=false;
    FString Aviso;
    void Reiniciar(){
        Cerca=Giro=Altura=0.;Zoom=1.;Avance=1.;Modo=0;Nivel=1;InicioFuentes=0;
        Senal=Medir=Ocultar=Enlaces=false;Entorno=true;Aviso.Reset();
    }
    bool Usar(const FString& caso){
        const auto* fila=Catalogo().Buscar(caso);
        if(!fila)return false;
        if(Datos&&Datos->Fila==fila)return true;
        auto nuevos=MakeShared<FDatos>();
        if(!nuevos->Cargar(*fila))return false;
        Datos=nuevos;Reiniciar();return true;
    }
    void Vista(int32 modo){
        Modo=FMath::Clamp(modo,0,2);Cerca=Modo>0?1.:0.;
        Giro=Altura=0.;Zoom=1.;Nivel=1;Avance=1.;
        Senal=Modo==2;Medir=Ocultar=Enlaces=false;Entorno=Modo==1;
        Aviso.Reset();
    }
};
static FEstado* Preparar(A& a){
    if(!Tiene(a.Cap().Id))return nullptr;
    if(!a.Sitio)a.Sitio=MakeShared<FEstado>();
    return a.Sitio->Usar(a.Cap().Id)?a.Sitio.Get():nullptr;
}
bool Comprobar(const A& a,int32 modo,int32 nivel){
    if(a.Panel!=TEXT("lupa_molecula")||!a.Sitio||!a.Sitio->Datos)return false;
    const auto& m=*a.Sitio;const auto& g=*m.Datos;
    return g.Fila&&g.Fila->Caso==Clave(a)&&(modo<0||m.Modo==modo)&&(nivel<0||m.Nivel==nivel)&&
           g.Contornos[m.Nivel].Num()>0&&g.Ligando==g.Fila->Cantidad&&g.Vertices.Num()>=200&&g.Uniones.Num()>0;
}
double Franja(double W){return FMath::Clamp(.283*W,418.,490.);}



bool Atajo(A& a,const FString& texto){
    FString k=AstraNormaliza(texto).TrimStartAndEnd();
    const bool esGuia=k.StartsWith(TEXT("guia de molecula "))||k.StartsWith(TEXT("guia molecular "));
    bool buscar=false;
    for(const TCHAR* Pre:{TEXT("guia de molecula"),TEXT("guia molecular"),TEXT("moleculas"),TEXT("molecula"),TEXT("diana"),TEXT("pdb")}){
        const FString p=Pre;
        if(k==p||k.StartsWith(p+TEXT(" "))){k=k.Mid(p.Len()).TrimStartAndEnd();buscar=true;break;}
    }
    if(!buscar||!Catalogo().Filas.Num())return false;
    for(const auto& f:Catalogo().Filas){
        const FString n=AstraNormaliza(f.Nombre);
        if(!k.IsEmpty()&&k!=n&&!n.StartsWith(k+TEXT(" "))&&k!=f.PDB.ToLower()&&k!=AstraNormaliza(f.Caso)&&k!=AstraNormaliza(f.Proteina)&&
           !(k==TEXT("levotiroxina")&&f.PDB==TEXT("1XZX")))continue;
        const int32* id=a.Indice.Find(f.Caso);
        if(!id)return false;
        a.Ver(*id);a.Tocar(TEXT("lupa_molecula"));if(esGuia)a.Tocar(TEXT("tutor.iniciar"));return true;
    }
    return false;
}
bool Tocar(A& a,const FString& o,double fr){
    if(o==TEXT("lupa_molecula")){
        FEstado* s=Preparar(a);if(!s)return false;
        if(a.Panel.IsEmpty())a.Restaurando=!a.Pausa;
        if(a.Panel.StartsWith(TEXT("aula.")))a.ContextoPrevio=a.Panel;
        else if(a.Panel!=o)a.ContextoPrevio.Reset();
        if(!a.Pausa)a.CambiarPausa();
        a.Panel=o;a.Estado.Reset();a.Arrastre=false;
        s->Reiniciar();a.DistActual=0.;return true;
    }
    if(a.Panel!=TEXT("lupa_molecula")||!o.StartsWith(TEXT("mol."))||!a.Sitio||!a.Sitio->Datos)return false;
    auto& s=*a.Sitio;const auto& r=*s.Datos->Fila;
    const double v=FMath::Clamp(fr,0.,1.);
    const double CercaPrevia=s.Cerca;
    if(o.StartsWith(TEXT("mol.abrir."))){
        const FString caso=o.Mid(10);
        if(auto* i=a.Indice.Find(caso)){
            if(caso!=Clave(a))a.Ver(*i);
            a.Tocar(TEXT("lupa_molecula"));
        }
    }else if(o==TEXT("mol.tratamiento")||o==TEXT("mol.enfermedad")||o==TEXT("mol.estudio")){
        const FString k=o==TEXT("mol.enfermedad")?r.Caso:TEXT("fx_")+r.Caso;
        if(const int32* id=a.Indice.Find(k)){
            a.Ver(*id);
            if(o==TEXT("mol.estudio"))a.Tocar(TEXT("aula.publicacion"));
        }
    }else if(o==TEXT("mol.cinta")||o==TEXT("mol.detalle")||o==TEXT("mol.mapa")){
        s.Vista(o==TEXT("mol.cinta")?0:o==TEXT("mol.detalle")?1:2);
        if(!a.Taller&&!a.Grabador&&FMath::Abs(s.Cerca-CercaPrevia)>.02){
            s.Hasta=s.Cerca;s.Desde=CercaPrevia;s.Cerca=CercaPrevia;s.Avance=0.;
        }
    }else if(o==TEXT("mol.via")){
        s.Avance=1.;s.Cerca=v;s.Modo=v<.64?0:1;s.Senal=s.Enlaces=s.Medir=s.Ocultar=false;s.Entorno=true;
    }else if(o==TEXT("mol.angulo")){s.Giro=v*360.-180.;}
    else if(o==TEXT("mol.altura")){s.Altura=v*140.-70.;}
    else if(o==TEXT("mol.menos")||o==TEXT("mol.mas"))s.Zoom=FMath::Clamp(s.Zoom*(o==TEXT("mol.mas")?1.125:1./1.125),.65,2.);
    else if(o==TEXT("mol.orientar")){s.Zoom=1.;s.Giro=0.;s.Altura=0.;}
    else if(o==TEXT("mol.medida")){
        const bool previo=s.Medir;s.Vista(1);s.Medir=!previo;
    }else if(o==TEXT("mol.entorno")){
        if(s.Cerca<.64){s.Vista(1);}
        else{s.Entorno=!s.Entorno;s.Medir=false;if(!s.Entorno&&!s.Senal)s.Ocultar=false;}
    }else if(o==TEXT("mol.ligando")){
        if(s.Cerca<.64)s.Vista(1);
        s.Ocultar=!s.Ocultar;s.Medir=false;
        if(s.Ocultar&&!s.Senal&&!s.Entorno)s.Entorno=true;
    }else if(o==TEXT("mol.senal")){
        if(s.Cerca<.64)s.Vista(2);
        else{s.Senal=!s.Senal;s.Medir=false;if(!s.Senal)s.Ocultar=false;}
    }else if(o.StartsWith(TEXT("mol.nivel."))){
        if(s.Cerca<.64)s.Vista(2);
        s.Modo=2;s.Medir=false;s.Senal=true;s.Nivel=FMath::Clamp(FCString::Atoi(*o.Mid(10)),0,2);
    }else if(o==TEXT("mol.enlaces")){s.Enlaces=!s.Enlaces;s.Aviso.Reset();s.InicioFuentes=0;}
    else if(o==TEXT("mol.masfuentes"))s.InicioFuentes=s.InicioFuentes+5<r.URLs.Num()?s.InicioFuentes+5:0;
    else if(o.StartsWith(TEXT("mol.cita."))){
        const int32 j=FCString::Atoi(*o.Mid(9));
        if(r.URLs.IsValidIndex(j)){
            FPlatformApplicationMisc::ClipboardCopy(*r.URLs[j]);s.Aviso=TEXT("Enlace copiado");
        }
    }
    return true;
}
void Mover(A& a,double dt){
    if(!a.Sitio||a.Panel!=TEXT("lupa_molecula")||a.Sitio->Avance>=1.)return;
    auto& s=*a.Sitio;s.Avance=FMath::Min(1.,s.Avance+FMath::Clamp(dt,0.,.2)/.94);
    s.Cerca=FMath::Lerp(s.Desde,s.Hasta,FMath::SmoothStep(0.,1.,s.Avance));
}
bool Arrastrar(A& a,const FString& uso,const V2& delta){
    if(a.Panel!=TEXT("lupa_molecula")||!a.Sitio||uso!=TEXT("mol.arrastrar"))return false;
    a.Sitio->Giro=FMath::UnwindDegrees(a.Sitio->Giro+delta.X*.32);
    a.Sitio->Altura=FMath::Clamp(a.Sitio->Altura+delta.Y*.26,-70.,70.);return true;
}
static double Focal(const A& a){
    double fov=50.8;
    if(a.Cam.IsValid())if(const auto* c=a.Cam->GetCameraComponent())fov=c->FieldOfView;
    return .5*a.Ancho/FMath::Tan(FMath::DegreesToRadians(fov*.5));
}
struct FTransformacion{
    double U=0.,Giro=0.,Altura=0.,Radio=0.,S=1.,Distancia=0.;
    bool Solo=false,Entorno=false,Senal=false,Regla=false;
    int Nivel=1;V Centro{0.,0.,0.};
    FTransformacion(const A& a,const FEstado& m,double fase){
        const auto& g=*m.Datos;
        Solo=fase>=0.;
        U=Solo?FMath::SmoothStep(.18,.70,fase):m.Cerca;
        Entorno=Solo||m.Entorno;Senal=!Solo&&m.Senal;Regla=!Solo&&m.Medir;
        Nivel=m.Nivel;
        Giro=Solo?FMath::Lerp(-38.,20.,FMath::SmoothStep(.02,1.,fase)):m.Giro;
        Altura=Solo?7.*FMath::Sin(fase*UE_DOUBLE_PI):m.Altura;
        Centro=g.Centro*(1.-FMath::SmoothStep(.03,.91,U));
        Radio=g.R*FMath::Pow(g.RDet/g.R,U);
        if(Regla){
            FBox limites(ForceInit);
            const auto grupo=g.Atomos[g.Exterior].Grupo;
            for(const auto& part:g.Atomos)if(part.Tipo||part.Grupo==grupo)limites+=part.X;
            Centro=limites.GetCenter();Radio=0.;
            for(const auto& part:g.Atomos)if(part.Tipo||part.Grupo==grupo)
                Radio=FMath::Max(Radio,(part.X-Centro).Size()+1.35);
        }
        S=9./Radio;
        const double W=a.Ancho,H=a.Alto;
        if(!Solo){
            const double Util=W-Margen-Franja(W);
            const double maximo=FMath::Max(120.,FMath::Min(Util*.455,(H-334.)*.45));
            const double factor=Regla?1.:FMath::Lerp(1.075,Senal?1.275:1.13,U);
            Distancia=Focal(a)*9./maximo/m.Zoom/factor;
        }else{
            // La proyección del capítulo de tratamiento ya tiene un panel de texto.
            Distancia=34.5;
        }
    }
    V Mundo(const V& p)const{return (p-Centro)*S;}
};
static uint32 Tinte(const FAtomo& atom,bool resaltar){
    if(atom.Tipo==1)return Elementos[atom.Elemento];
    if(atom.Tipo==2)return 0xCEC9F2;
    if(resaltar)return atom.Elemento==0?0x9DD5D6:Elementos[atom.Elemento];
    if(atom.Elemento==1)return 0x6D91BA;
    if(atom.Elemento==2)return 0xAF7B78;
    if(atom.Elemento==5)return 0xA49C68;
    return 0x57868F;
}
static void PintarCinta(FAstraDibujo& E,const FDatos& g,const FTransformacion& t){
    if(t.U>=.895)return;
    // Se retira la parte de la cinta situada delante del sitio al acercarse.
    // Es un corte de visualización. Los átomos originales no se desplazan.
    const double corte=FMath::SmoothStep(.08,.88,t.U);
    const V ojo=FRotator(-t.Altura,-90.+t.Giro,0.).Vector()*-1.;
    auto& h=E.Piel[0];
    const int32 n=g.Vertices.Num();
    h.V.SetNumUninitialized(n);h.N=g.Normales;h.C=g.Colores;
    TArray<uint8> Oculta;Oculta.SetNumUninitialized(n);
    for(int32 i=0;i<n;i++){
        const V& q=g.Vertices[i];
        const V p=t.Mundo(q);
        const double z=q|ojo;
        const double c=FMath::Max(0.,q.SizeSquared()-z*z);
        const double r=t.Radio*(.11+.34*corte);
        Oculta[i]=(p.SizeSquared()>22.*22.||(z>0.&&c<r*r))?1:0;
        h.V[i]=Oculta[i]?V::ZeroVector:p;
    }
    const int32 ni=g.Indices.Num();h.I.Reserve(ni);
    for(int32 i=0;i<ni;i+=3){
        const int32 a=g.Indices[i],b=g.Indices[i+1],c=g.Indices[i+2];
        if(!Oculta[a]&&!Oculta[b]&&!Oculta[c]){h.I.Add(a);h.I.Add(b);h.I.Add(c);}
    }
}
bool Escena(A& a,double fase){
    FEstado* s=Preparar(a);if(!s)return false;
    auto& E=a.E;
    const auto& g=*s->Datos;
    const FTransformacion t(a,*s,fase);
    E.Camara(V::ZeroVector,t.Distancia,-90.+t.Giro,t.Altura);
    PintarCinta(E,g,t);
    const double cerca=FMath::SmoothStep(.46,.85,t.U);
    const int32 Grupo=g.Atomos[g.Exterior].Grupo;
    auto radio=[&](int i)->double{
        const auto& part=g.Atomos[i];
        if(part.Tipo==1){
            if(!t.Solo&&s->Ocultar)return 0.;
            return Tam[part.Elemento]*FMath::Lerp(1.5,1.,cerca);
        }
        if(!t.Entorno||cerca<.01||(!part.Tipo&&t.Regla&&part.Grupo!=Grupo))return 0.;
        if(part.Tipo==2)return Tam[part.Elemento]*cerca;
        if(t.Regla)return Tam[part.Elemento]*.9;
        return .205*cerca;
    };
    for(int i=0;i<g.Atomos.Num();i++){
        const double r=radio(i);if(r<=.001)continue;
        const auto& part=g.Atomos[i];
        const bool Prota=part.Tipo||t.Regla;
        const V p=t.Mundo(part.X);
        if(p.SizeSquared()>22.*22.)continue;
        E.Bola(p,V(r*t.S),Tinte(part,t.Regla),FRotator::ZeroRotator,Prota?16:8);
    }
    for(const auto& enlace:g.Uniones){
        const int32 i=enlace.X,j=enlace.Y;
        if(FMath::Min(radio(i),radio(j))<=.001)continue;
        const auto& x=g.Atomos[i];const auto& y=g.Atomos[j];
        const V p=t.Mundo(x.X),q=t.Mundo(y.X);
        if(FMath::Max(p.SizeSquared(),q.SizeSquared())>22.*22.)continue;
        const V medio=(p+q)*.5;
        const double r=(x.Tipo?.162*FMath::Lerp(1.3,1.,cerca):t.Regla?.115:.084*cerca)*t.S;
        const bool resaltar=x.Tipo||t.Regla;
        const int32 pasos=resaltar?10:6;
        const uint32 c1=Tinte(x,t.Regla),c2=Tinte(y,t.Regla);
        if(c1==c2)E.Tubo({p,q},r,c1,pasos);
        else{E.Tubo({p,medio},r,c1,pasos);E.Tubo({medio,q},r,c2,pasos);}
    }
    if(t.Regla){
        const V p=t.Mundo(g.Atomos[g.Interior].X),q=t.Mundo(g.Atomos[g.Exterior].X);
        for(int k=2;k<=8;k++)E.Tubo({FMath::Lerp(p,q,k/10.),FMath::Lerp(p,q,(k+.51)/10.)},.035*t.S,0xFFECAC,8);
    }
    if(t.Senal&&t.U>.55){
        for(const auto& linea:g.Contornos[t.Nivel]){
            TArray<V> pol;pol.Reserve(linea.Vectores.Num());
            for(const auto& q:linea.Vectores)pol.Add(t.Mundo(q));
            E.Tubo(pol,(s->Ocultar?.052:.036)*t.S,0x93E5FF,8);
        }
    }
    return true;
}



static void FilaArticulos(P& p,const FRegistro& r,FEstado& e,double x,double y,double w){
    p.Txt(x,y,TEXT("FUENTES   /   CLIC PARA COPIAR"),11,Verde,true,w-126.);
    if(!e.Aviso.IsEmpty())p.Txt(x+w-130.,y,e.Aviso,10,P::Oro,true,130.,2);
    for(int32 i=0;i<5;i++){
        int j=e.InicioFuentes+i;if(!r.URLs.IsValidIndex(j))break;
        const double yy=y+32.+i*76.;
        p.Caja(x,yy,w,68.,P::Tarjeta);
        p.Caja(x,yy,3,68.,i==0?Oro:Verde);
        p.Parrafo(x+12.,yy+7,w-28.,r.Autores[j],11.5,P::Blanco,2,false,true);
        p.Txt(x+12.,yy+46,r.URLs[j],9.6,P::Gris,false,w-24.);
        p.Hit(x,yy,w,68.,TEXT("mol.cita.")+FString::FromInt(j));
    }
    if(r.URLs.Num()>5)p.Boton(x,y+420.,w,34.,e.InicioFuentes+5<r.URLs.Num()?TEXT("Más referencias   ›"):TEXT("‹   Primeras referencias"),TEXT("mol.masfuentes"),false,11.);
}
static const TCHAR* Quimica(int i){
    static const TCHAR* Letras[]={TEXT("C"),TEXT("N"),TEXT("O"),TEXT("F"),TEXT("P"),TEXT("S"),TEXT("Cl"),TEXT("I"),TEXT("Zn"),TEXT("Mg"),TEXT("Br"),TEXT("Na"),TEXT("K"),TEXT("Ca"),TEXT("Se"),TEXT("Fe"),TEXT("Mn"),TEXT("Cu")};
    return Letras[i];
}
static FString Tipo(const FRegistro& f){return f.EM.IsEmpty()?TEXT("Rayos X"):TEXT("Crio-ME");}
static FString Leyenda(const FRegistro& f,int n){
    if(n==0)return f.EM.IsEmpty()?TEXT("0,72 σ"):TEXT("72 %");
    if(n==2)return f.EM.IsEmpty()?TEXT("1,35 σ"):TEXT("135 %");
    return f.EM.IsEmpty()?TEXT("1,00 σ"):TEXT("100 %");
}
static bool Proyectar(P& p,const V& punto,V2& meta){
    if(!p.A.A)return false;
    const auto* pc=p.A.A->GetWorld()->GetFirstPlayerController();
    if(!pc||!pc->ProjectWorldLocationToScreen(punto,meta,true))return false;
    meta/=p.S;return meta.X>Margen+30&&meta.X<p.W-Franja(p.W)-30&&meta.Y>166.&&meta.Y<p.H-179.;
}
static void Anillo(P& p,V2 centro,double R,uint32 tinta,bool completo=true){
    for(int j=0;j<48;j++){
        if(!completo&&(j+3)%12<5)continue;
        double a=j*UE_DOUBLE_PI/24.,b=(j+1)*UE_DOUBLE_PI/24.;
        p.Linea2(centro.X+R*FMath::Cos(a),centro.Y+R*FMath::Sin(a),
                 centro.X+R*FMath::Cos(b),centro.Y+R*FMath::Sin(b),tinta,1.7f,.95f);
    }
}
static void Referencia(P& p,const FDatos& g,const FTransformacion& t){
    if(t.Regla){
        V2 u,v;
        if(!Proyectar(p,t.Mundo(g.Atomos[g.Interior].X),u)||!Proyectar(p,t.Mundo(g.Atomos[g.Exterior].X),v))return;
        Anillo(p,u,19.,Oro,false);Anillo(p,v,18.,Verde,false);
        V2 pos=(u+v)*.5;
        pos.Y=FMath::Max(181.,FMath::Min(u.Y,v.Y)-58.);
        pos.X=FMath::Clamp(pos.X,Margen+56.,p.W-Franja(p.W)-56.);
        p.Caja(pos.X-47.,pos.Y-2.,94.,32.,P::Fondo,.97f);
        p.Txt(pos.X-45.,pos.Y+3.,Numero(g.Medida)+TEXT(" Å"),13,P::Blanco,true,90.,1);
    }else if(t.U<.31){
        V2 o;
        if(Proyectar(p,t.Mundo(V::ZeroVector),o)){
            const double delta=FMath::Clamp(Focal(p.A)*t.S*g.RDet*.82/t.Distancia,26.,72.);
            const double x=FMath::Clamp(o.X+delta+20.,Margen+20.,p.W-Franja(p.W)-168.);
            const double y=FMath::Clamp(o.Y-delta-17.,166.,p.H-218.);
            Anillo(p,o,delta,Oro,false);
            p.Linea2(o.X+.70*delta,o.Y-.70*delta,x+5.,y+16.,P::Oro,1.5f);
            p.Caja(x,y,144.,33.,P::Fondo,.94f);p.Caja(x,y,3.,33.,Oro);
            p.Txt(x+11,y+6.,TEXT("Sitio de unión"),12.,P::Oro,true,127.,1);
        }
    }
}
static void Lista(P& p,const FRegistro& r){
    p.Caja(0.,65.,Margen,p.H-65.,P::Fondo,.997f);
    p.Caja(Margen-1.,65.,1.,p.H-65.,P::Linea);
    p.Txt(20.,86.,TEXT("FARMACOLOGÍA   /   ESTRUCTURA"),10.5,Verde,true,250.);
    p.Txt(19.,111.,TEXT("Moléculas en 3D"),20,P::Blanco,true,258.);
    p.Txt(20.,152.,TEXT("Elegí una molécula para explorar"),11.,P::Gris,false,253.);
    const auto& fil=Catalogo().Filas;
    double salto=FMath::Min(60.,(p.H-264.)/FMath::Max(1,fil.Num()));
    for(int j=0;j<fil.Num();j++){
        const auto& m=fil[j];double y=185.+j*salto;
        const bool activa=&m==&r;
        const bool cursor=p.Cursor.X<Margen&&p.Cursor.Y>=y&&p.Cursor.Y<y+salto;
        if(activa||cursor)p.Caja(9.,y,266.,salto-2.,activa?0x143934:P::Clara);
        p.Caja(9.,y,3.,salto-2.,activa?Verde:P::Linea);
        p.Txt(20.,y+5.,m.Nombre,12.3,activa?Verde:P::Blanco,true,183.);
        p.Txt(202.,y+5.,m.PDB,10.8,activa?P::Blanco:P::Gris,true,60.,2);
        p.Txt(20.,y+27.,m.Proteina,10.45,P::Gris,false,242.);
        p.Hit(9,y,266.,salto-2.,TEXT("mol.abrir.")+m.Caso);
    }
    p.Boton(18.,p.H-60.,249.,38.,AstraBuscaTalleres::ConRegreso(p.A)?TEXT("‹   Volver a los talleres"):TEXT("‹   Volver a la clase"),TEXT("atras"),false,12.,Verde);
}
static void Inspector(P& p,FEstado& s,const FRegistro& f,double X,double W){
    const double x=X+21.,w=W-42.;
    p.Caja(X,65.,W,p.H-65.,P::Fondo,.997f);p.Caja(X,65.,1.,p.H-65.,P::Linea);
    p.Txt(x,85.,TEXT("PDB    /    ")+f.PDB,11.,Verde,true,w-165.);
    p.Boton(x+w-144.,78.,144.,32.,s.Enlaces?TEXT("Ver explicación"):TEXT("Ver fuentes"),TEXT("mol.enlaces"),s.Enlaces,11.);
    p.Txt(x,117.,f.Titulo,17.,P::Blanco,true,w);
    p.Txt(x,152.,f.Proteina+TEXT("   ·   ")+f.Especie,11.5,P::Gris,true,w);
    p.Caja(x,184.,w,69.,P::Tarjeta);
    p.Txt(x+13.,191.,f.Tecnica,11.,P::Gris,false,w-26.);
    p.Txt(x+13.,215.,TEXT("Resolución global"),12.,P::Blanco,true,w-126.);
    p.Txt(x+w-102.,211.,Numero(f.Resolucion)+TEXT(" Å"),15.5,Oro,true,89.,2);
    if(s.Enlaces)FilaArticulos(p,f,s,x,275.,w);
    else if(s.Medir){
        p.Txt(x,277.,TEXT("DISTANCIA ENTRE DOS ÁTOMOS"),11.,Verde,true,w);
        p.Txt(x,305.,Numero(f.Distancia)+TEXT(" Å"),22.,P::Blanco,true,w);
        p.Txt(x,352.,TEXT("MOLÉCULA    /    ")+f.Elemento[0],11.5,Oro,true,w);
        p.Txt(x,382.,TEXT("ENTORNO    /    ")+f.Elemento[1],11.5,Verde,true,w);
        p.Parrafo(x,425.,w,TEXT("Leé cada etiqueta de izquierda a derecha. Primero están el grupo y su número. Después vienen la cadena y el nombre del átomo dentro de ese grupo."),12.5,P::Blanco,5);
        p.Txt(x,553.,TEXT("CÓMO INTERPRETARLA"),10.8,Verde,true,w);
        const FString aviso=f.PDB==TEXT("9EAI")?TEXT("El punto de la cadena B está en el fragmento de anticuerpo empleado en este experimento."):TEXT("La línea discontinua une las dos posiciones del modelo. Un ángstrom equivale a una décima de nanómetro.");
        p.Parrafo(x,579.,w,aviso,12.,P::Gris,4);
        p.Parrafo(x,674.,w,TEXT("Los decimales del modelo no indican precisión experimental. La cercanía por sí sola no demuestra un enlace."),12.,P::Oro,4);
    }else{
        static const TCHAR* Modos[]={TEXT("DÓNDE ACTÚA ESTA PROTEÍNA"),TEXT("QUÉ HAY EN LA CAVIDAD"),TEXT("CÓMO LEER EL MAPA")};
        p.Txt(x,272.,Modos[s.Modo],11.,Verde,true,w);
        const FString lectura=s.Modo==2?(f.EM.IsEmpty()?TEXT("Las líneas unen puntos del mapa de densidad electrónica con un mismo valor. El nivel se expresa en desviaciones estándar respecto a la media del mapa."):
            TEXT("Las líneas unen puntos del mapa de potencial con el mismo valor. El cien por ciento marca el nivel de referencia de los autores en la reconstrucción.")):f.Texto[s.Modo];
        p.Parrafo(x,299.,w,lectura,12.25,P::Blanco,5);
        p.Caja(x,428.,w,1.,P::Linea);
        p.Txt(x,442.,s.Modo==2?TEXT("PROCEDENCIA DEL RECORTE"):TEXT("CÓMO CAMBIA LA FUNCIÓN"),11.,Verde,true,w);
        const FString origen=f.EM.IsEmpty()?TEXT("Mapa de PDBe para ")+f.PDB+TEXT(". Se muestran contornos del volumen calculado, cerca de la molécula. El mapa y el ajuste de coordenadas comparten información."):
            f.EM+TEXT("   ·   Nivel de los autores ")+Numero(f.Nivel,3)+TEXT(". Recorte cercano a la molécula. La resolución puede variar de un lugar a otro.");
        p.Parrafo(x,466.,w,s.Modo==2?origen:f.Texto[2],12.25,P::Blanco,5);
        p.Caja(x,597.,w,1.,P::Linea);
        p.Txt(x,614.,TEXT("LÍMITES DE LA IMAGEN"),11.,P::Oro,true,w);
        p.Parrafo(x,640.,w,f.Texto[3],12.,P::Gris,5);
    }
    const double y=p.H-118.;
    p.Caja(x,y-12.,w,1.,P::Linea);
    p.Boton(x,y,w*.44-3.,39.,TEXT("Patología"),TEXT("mol.enfermedad"),false,11.5);
    p.Boton(x+w*.44+3.,y,w*.56-3.,39.,TEXT("Intervención"),TEXT("mol.tratamiento"),false,11.5,Verde);
    p.Boton(x,y+48.,w,40.,TEXT("Leer el estudio clínico del caso   ›"),TEXT("mol.estudio"),false,11.5,Verde);
}
static void Mandos(P& p,FEstado& s,const FRegistro& f,double x,double w){
    double y=p.H-160.;
    p.Caja(x-7.,y-4.,w+14.,157.,P::Fondo,.966f);
    p.Txt(x+2.,y+6.,TEXT("Proteína"),10.6,Verde,true,78.);
    p.Txt(x+w-100.,y+6.,TEXT("Sitio de unión"),10.6,Oro,true,98.,2);
    double L=x+82.,an=w-190.;
    p.Caja(L,y+14.,an,4.,P::Linea);p.Caja(L,y+14.,an*s.Cerca,4.,Verde);
    p.Caja(L+an*s.Cerca-3.,y+6.,6.,20.,P::Blanco);p.Hit(L,y,an,32.,TEXT("mol.via"));
    p.Boton(x,y+37.,39.,35.,TEXT("−"),TEXT("mol.menos"),false,15.);
    p.Boton(x+45.,y+37.,39.,35.,TEXT("+"),TEXT("mol.mas"),false,15.);
    p.Boton(x+90.,y+37.,108.,35.,TEXT("Centrar"),TEXT("mol.orientar"),false,11.);
    const double m=(w-218.)/3.;
    p.Boton(x+205.,y+37.,m,35.,TEXT("Molécula"),TEXT("mol.ligando"),!s.Ocultar,11.,P::Oro);
    p.Boton(x+211.+m,y+37.,m,35.,TEXT("Entorno"),TEXT("mol.entorno"),s.Entorno,11.,Verde);
    p.Boton(x+217.+2.*m,y+37.,m,35.,TEXT("Señal"),TEXT("mol.senal"),s.Senal,11.,P::Azul);
    if(s.Senal||s.Modo==2){
        p.Txt(x+4.,y+91.,TEXT("Nivel de contorno"),11.2,P::Gris,true,158.);
        const double u=(w-173.)/3.;
        for(int i=0;i<3;i++)p.Boton(x+160.+i*(u+6.),y+82.,u,34.,Leyenda(f,i),TEXT("mol.nivel.")+FString::FromInt(i),s.Nivel==i&&s.Senal,11.5,Trama);
    }else{
        p.Boton(x,y+82.,198.,35.,s.Medir?TEXT("Cerrar medición"):TEXT("Medir en el modelo"),TEXT("mol.medida"),s.Medir,11.3,Oro);
        p.Txt(x+208.,y+91.,s.Medir?TEXT("Se aísla el grupo próximo al punto elegido."):TEXT("Arrastrá para girar. Usá la rueda para acercar."),11.,P::Gris,false,w-212.);
    }
    p.Txt(x+2.,y+127.,s.Senal?TEXT("Contornos locales  ·  Se cuentan centros de átomos del ligando. El recuento no mide la ocupación."):
        s.Cerca<.69?TEXT("Cinta simplificada  ·  Se abre una ventana visual hacia el sitio de unión."):TEXT("Modelo de átomos y enlaces  ·  Hidrógenos omitidos  ·  Tamaños ilustrativos"),10.5,P::Tenue,false,w-4.,1);
}
void Pintar(P& p){
    if(!p.A.Sitio||!p.A.Sitio->Datos)return;
    auto& s=*p.A.Sitio;const auto& g=*s.Datos;const auto& f=*g.Fila;
    const double wDer=Franja(p.W),der=p.W-wDer;
    Lista(p,f);Inspector(p,s,f,der,wDer);
    const double x=Margen+17.,w=der-x-17.,k=(w-14.)/3.;
    p.Hit(Margen,155.,der-Margen,p.H-320.,TEXT("mol.arrastrar"));
    p.Caja(x-7.,76.,w+14.,74.,P::Fondo,.94f);
    p.Boton(x,81.,k,36.,TEXT("1   ·   Proteína"),TEXT("mol.cinta"),s.Modo==0,11.8,Verde);
    p.Boton(x+k+7.,81.,k,36.,TEXT("2   ·   Sitio de unión"),TEXT("mol.detalle"),s.Modo==1,11.8,Oro);
    p.Boton(x+2.*(k+7.),81.,k,36.,TEXT("3   ·   Mapa experimental"),TEXT("mol.mapa"),s.Modo==2,11.8,Trama);
    const FString largo=FString::Printf(TEXT("%d aminoácidos    ·    %d tramos"),f.Residuos,f.Tramos);
    const FString recuento=FString::Printf(TEXT("Centros en el nivel o por encima    %d / %d"),f.Dentro[s.Nivel],f.Cantidad);
    const FString corto=FString::Printf(TEXT("%s   ·   %d átomos   ·   %d grupos vecinos"),*f.Ident,f.Cantidad,f.Vecinos);
    p.Txt(x+1.,124.,s.Modo==0?largo:s.Senal?recuento:corto,10.4,P::Gris,false,w*.528);
    if(s.Modo==0){
        p.Txt(x+w*.49,124.,TEXT("Hélices"),10.2,Verde,true,w*.16,1);
        p.Txt(x+w*.65,124.,TEXT("Láminas"),10.2,P::Azul,true,w*.16,1);
        p.Txt(x+w*.81,124.,TEXT("Otras cadenas"),10.2,Lila,true,w*.19,2);
    }else{
        bool presentes[UE_ARRAY_COUNT(Elementos)]={};
        for(auto& b:g.Atomos)if(b.Tipo)presentes[b.Elemento]=true;
        double prev=x+w;
        for(int i=UE_ARRAY_COUNT(Elementos)-1;i>=0;--i)if(presentes[i]){
            prev-=i>5?51.:40.;
            p.Caja(prev,130.,9.,9.,Elementos[i]);p.Txt(prev+14.,124.,Quimica(i),10.8,P::Blanco,true,30.);
        }
    }
    const FTransformacion t(p.A,s,-1.);
    Referencia(p,g,t);
    const double uno=Focal(p.A)*t.S/t.Distancia;
    double regla=uno<5?20.:uno<10?10.:uno<22.?5.:uno<48.?2.:1.;
    const double base=p.H-195.,longitud=regla*uno;
    p.Caja(x,base-12.,longitud+24.,37.,P::Fondo,.86f);
    p.Caja(x+12.,base,longitud,1.8,P::Gris);
    for(int i=0;i<=4;i++)p.Caja(x+12.+longitud*i*.25,base-(i%4?2.:5.),1.4,i%4?6.:12.,P::Gris);
    p.Txt(x+3.,base+5.,Numero(regla,0)+TEXT(" Å"),9.,P::Blanco,false,longitud+18.,1);
    p.Txt(x+longitud+36.,base+1.,TEXT("Escala en el centro"),9.8,P::Gris,false,182.);
    Mandos(p,s,f,x,w);
}
bool Foco(P& p,const FString& clave,V2& pos,V2& lado){
    if(!clave.StartsWith(TEXT("dato.")))return false;
    const double w=Franja(p.W)-42.,x=p.W-w-21.;
    if(clave==TEXT("dato.cuenta")){pos=V2(Margen+174.,134.);lado=V2(316.,26.);}
    else if(clave==TEXT("dato.resolucion")){pos=V2(x+w*.5,218.);lado=V2(w+11.,78.);}
    else if(clave==TEXT("dato.pdb")){pos=V2(x+70.,94.);lado=V2(150.,29.);}
    else if(clave==TEXT("dato.lectura")){pos=V2(x+w*.5,343.);lado=V2(w+12.,149.);}
    else if(clave==TEXT("dato.efecto")){pos=V2(x+w*.5,511.);lado=V2(w+12.,151.);}
    else if(clave==TEXT("dato.limite")){pos=V2(x+w*.5,682.);lado=V2(w+12.,157.);}
    else if(clave==TEXT("dato.medida")){pos=V2(x+w*.5,341.);lado=V2(w+10.,148.);}
    else if(clave==TEXT("dato.elementos")){pos=V2(x-185.,134.);lado=V2(292.,25.);}
    else return false;
    return true;
}
}

