#include "AstraViajeOxigeno.h"
#include "AstraCamaraDeEstudio.h"
#include "AstraPanelParalelo.h"
#include "AstraTejidoOptico.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "AstraEscalas.h"
#include "HAL/PlatformApplicationMisc.h"

struct FAstraViajeOxigeno::FSuperficie {
    TWeakObjectPtr<UProceduralMeshComponent> Malla;
    TStrongObjectPtr<UMaterialInstanceDynamic> Material;
    TArray<TStrongObjectPtr<UTexture2D>> Mapas;
    TArray<FVector2D> U0,U1,U2,U3;
    TArray<FProcMeshTangent> Tangentes;
    uint32 Suma=0;
    int Ant=-1;
    bool Lista=false;
    ~FSuperficie(){if(Malla.IsValid()){Malla->SetVisibility(false);Malla->DestroyComponent();}}
    void Crear(FAstraAtlas& a){
        if(!a.A||!a.Malla.IsValid())return;
        auto* base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Astra/M_AstraOptica.M_AstraOptica"));
        if(!base)return;
        Material.Reset(UMaterialInstanceDynamic::Create(base,a.A));
        if(!Material.Get())return;
        const TCHAR* di[]={TEXT("pleura"),TEXT("epicardio"),TEXT("relieve")};
        const TCHAR* ke[]={TEXT("Trama"),TEXT("Epi"),TEXT("Relieve")};
        for(int i=0;i<3;i++){
            auto* m=AstraSuperficie::LeeMapa(di[i]);if(!m)return;
            Mapas.Emplace(m);Material->SetTextureParameterValue(ke[i],m);
        }
        auto* m=NewObject<UProceduralMeshComponent>(a.A,NAME_None,RF_Transient);
        m->SetCanEverAffectNavigation(false);
        m->SetMobility(EComponentMobility::Movable);
        m->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        m->SetCastShadow(false);m->RegisterComponent();
        m->SetWorldTransform(FTransform::Identity);
        Malla=m;
        m->SetMaterial(0,Material.Get());
        m->SetMaterial(1,a.Malla->GetMaterial(1));
        Lista=true;
    }
    void Presentar(FAstraAtlas& a,double brillo){
        if(!Lista||!Malla.IsValid()){AstraEncuadre::Subir(a);return;}
        auto& q=a.E.Piel[0];int n=q.V.Num();
        auto* m=Malla.Get();
        m->SetVisibility(true);
        if(!n||!q.I.Num()){if(Ant>0)m->ClearMeshSection(0);Ant=0;}
        else{
            U0.SetNumUninitialized(n);U1.SetNumUninitialized(n);U2.SetNumUninitialized(n);U3.SetNumUninitialized(n);
            Material->SetScalarParameterValue(TEXT("Luz"),float(brillo));
            for(int i=0;i<n;++i){
                const auto& v=q.V[i];const auto& normal=q.N[i];
                U0[i]=FVector2D(v.X*7.2,v.Y*7.2);
                U1[i]=FVector2D(v.Z*7.2,16.);
                U2[i]=FVector2D(normal.X,normal.Y);
                double a0=FMath::Min(.97,.854+.077*normal.Y+.036*normal.Z+.035*FMath::Clamp(v.Y,-4.,2.));
                U3[i]=FVector2D(normal.Z,a0);
            }
            const uint32 hash=FCrc::MemCrc32(q.I.GetData(),q.I.Num()*sizeof(int32));
            if(n==Ant&&hash==Suma)m->UpdateMeshSection(0,q.V,q.N,U0,U1,U2,U3,q.C,Tangentes);
            else m->CreateMeshSection(0,q.V,q.I,q.N,U0,U1,U2,U3,q.C,Tangentes,false);
            Suma=hash;Ant=n;
        }
        // La caché de secciones de la malla general no se toca aquí.
        auto& velado=a.E.Piel[1];
        if(velado.V.Num())m->CreateMeshSection(1,velado.V,velado.I,velado.N,{},velado.C,{},false);
        else if(m->GetProcMeshSection(1))m->ClearMeshSection(1);
    }
};
void FAstraViajeOxigeno::Marcar(FAstraParalelo& d,const FString& s,V v,uint32 c){
    if(!v.ContainsNaN()&&!s.IsEmpty()&&d.Puntos.Num()<6)d.Puntos.Add({s,v,c});
}
void FAstraViajeOxigeno::Localizar(FAstraAtlas& a,FAstraParalelo& d,V v,double dx,double dz,double az,double alt){
    AstraEncuadre::Apuntar(a,d,d.Corte(a.Ancho),v,dx,dz,az,alt);
}
// PDB/EMDB suministran coordenadas diestras. La escena de UE es zurda.
// La transformación isométrica debe alcanzar por igual las dos referencias
// y sus rótulos, sin invertir las letras ni los controles de navegación.
// El plano de reflexión contiene el eje óptico hacia el panel izquierdo.
// Se usa la pose de presentación, sin el giro ni la elevación del usuario.
void FAstraViajeOxigeno::CoordenadasPDB(FAstraAtlas& a,FAstraParalelo& d,V centro,double az,double alt){
    if(d.Focal<1.)return;
    FRotator rot(-alt,az,0.);
    const double dx=(d.XMax-a.Ancho)*.5/d.Focal;
    const V n=(FRotationMatrix(rot).GetScaledAxis(EAxis::Y)-rot.Vector()*dx).GetSafeNormal();
    auto reflejo=[&n](V p){return p-n*(2.*(p|n));};
    for(auto& zona:a.E.Piel){
        for(auto& q:zona.V)q=centro+reflejo(q-centro);
        for(auto& u:zona.N)u=reflejo(u);
        for(int32 k=0;k+2<zona.I.Num();k+=3)Swap(zona.I[k],zona.I[k+1]);
    }
    for(auto& m:d.Puntos)m.Centro=centro+reflejo(m.Centro-centro);
    for(auto& m:a.E.Rotulos)m.Ancla=centro+reflejo(m.Ancla-centro);
}
void FAstraViajeOxigeno::Registro(const FString& linea,const FString& valor,const FString& dim,const FString& texto){
    Medida=linea;Numero=valor;Unidad=dim;Observacion=texto;
}
void FAstraViajeOxigeno::Dibujo(FAstraAtlas& a,FAstraParalelo& d,const FString& nombre,const FString& unidad,double luz){
    Titulo=nombre;Escala=unidad;
    for(const auto& tag:a.E.Rotulos)if(d.Puntos.Num()<4)Marcar(d,tag.Texto,tag.Ancla,tag.Color);
    if(!Superficie){Superficie=MakeShared<FSuperficie>();Superficie->Crear(a);}
    Superficie->Presentar(a,luz);
}
namespace AstraNiveles {
static int Automatico(const FAstraParalelo& d,int o,int b,double t){
    if(b)return 3;
    if(t>3.42&&FAstraViajeOxigeno::Proteina(o)>=0){
        switch(o){
        case 72:case 87:case 89:case 102:case 103:case 109:case 112:case 117:
        case 153:case 158:case 165:case 170:return 4;
        default:break;
        }
    }
    if(o<5)return o==1&&t<3.9?0:1;
    if(o<=9)return 1;
    if(o<=16)return 3;
    if(o==17)return t<2.8?1:2;
    if(o==18||o==19)return o==18&&t<2.25?2:3;
    if(o==20||o==25||o==27||o==29||o==30)return 1;
    if(o<=53)return 3;
    if(o<=61)return 3;
    const auto fase=d.Texto(TEXT("fase"));
    if(d.Valor(TEXT("numeroGrupo"))==0&&t<3.62)return 0;
    if(fase==TEXT("arteria")||fase==TEXT("vena"))return 1;
    if(fase==TEXT("estudio")&&!d.Texto(TEXT("tc")).IsEmpty()&&t<2.68)return 2;
    return 3;
}
}
void FAstraViajeOxigeno::Actualizar(FAstraAtlas& a,FAstraParalelo& d){
    const int o=d.Valor(TEXT("pasoO2")),b=d.Valor(TEXT("pasoBio"));
    auto& e=a.E;
    auto& r=*a.Vista->Relato;
    if(d.N!=N){
        Manual=-1;MapaBomba=-1;Enfoque=-1;Seguimiento=0.;CapasCanal=-1;Evidencia=false;Comparar=false;Ajuste=-1.;Corte=-1.;Anterior=-1;N=d.N;Especial=-1;
    }
    T=r.T;U=d.Fase;
    Local=FMath::Max(.0,T-r.Inicio[d.N]);
    Reloj=T-d.Fichas[d.N]->GetNumberField(TEXT("desdeGrupo"));
    ProgresoGuiado=-1.;ModoGuiado=-1;NivelGuiado=0;
    Actual=Manual>=0?Manual:AstraNiveles::Automatico(d,o,b,Local);
    if(d.Curso>=6){
        const int elegido=d.Valor(TEXT("nivelAlv"));
        if(Manual<0)Actual=elegido;
        TemaAlveolo=Actual==elegido?d.Valor(TEXT("temaAlv")):Actual==7?7:Actual==8?2:Actual==5?1:0;
        DatoAlveolo=Actual==elegido?d.Fichas[d.N]->GetNumberField(TEXT("fijoAlv")):-1.;
        if(d.Curso==7&&Manual<0&&Actual==7)GuiarNube(d);
        if(Actual==4&&Manual<0)ProgresoGuiado=FMath::Lerp(.1,.941,FMath::SmoothStep(.02,.73,U));
    }
    if(d.Curso==5&&Manual<0){
        Actual=d.Valor(TEXT("nivelSenal"));
        const auto seccion=d.Texto(TEXT("seccionMapa"));
        ModoGuiado=d.Valor(TEXT("senal"));
        NivelGuiado=d.Valor(TEXT("umbral"));
        const double avance=FMath::SmoothStep(.049,.89,U);
        ProgresoGuiado=seccion==TEXT("forma")?.025+.38*avance:seccion==TEXT("cadenas")?.42+.27*avance:.78+.205*avance;
        if(b==141)Comparar=true;
    }
    if(Actual!=Anterior){
        d.Region.Reset();d.VistaId.Reset();
        if(a.Malla.IsValid())a.Malla->SetVisibility(false);
        if(Superficie&&Superficie->Malla.IsValid())Superficie->Malla->SetVisibility(false);
        Anterior=Actual;Especial=-1;
    }
    d.Puntos.Reset();d.XMax=d.Corte(a.Ancho);
    a.A->Modo=0;
    auto& v=*a.Vista;
    if(!v.Preparado){v.CapaPrevia=a.Malla.IsValid()&&a.Malla->IsVisible();v.Preparado=true;}
    Segmentos=0;Observacion.Reset();Numero.Reset();Unidad.Reset();Medida.Reset();TipoPlano.Reset();
    Escala=TEXT("ATLAS 3D");Titulo=d.Texto(TEXT("territorioNom"));
    Fuente=TEXT("BodyParts3D    /    referencia anatómica");
    TieneRegla=false;SoloAtlas=false;ValorRegla=Ajuste>=0.?Ajuste:U;
    e.Inicia();e.Id=d.Texto(TEXT("clave"));e.T=T;e.U=U;e.Frase=d.Valor(TEXT("numero"))-1;e.Fase=U;
    e.Flujo=FAstraFlujo();
    if(o>=62)Medicion(a,d,o,b);
    if(Actual==0||(Actual==1&&o>=20)){Organos(a,d,Actual==0);return;}
    if(Actual==1&&b){Organos(a,d,false);return;}
    AstraEncuadre::Iniciar(a);
    if(a.Malla.IsValid())a.Malla->SetVisibility(false);
    d.Region.Reset();
    if(d.Curso>=6){
        if(Actual==5){Epitelio(a,d);return;}
        if(Actual==6){VerCanal(a,d);return;}
        if(Actual==7){if(MapaBomba>=0)DibujarNube(a,d);else VerATPasa(a,d);return;}
        if(Actual==8){MedirAlveolo(a,d);return;}
        if(Actual==3&&Manual<0&&DatoAlveolo>=0.&&Ajuste<0.)ValorRegla=DatoAlveolo;
    }
    if(Actual==4&&Proteina(o)>=0){Destacar(a,d,o);}
    else if(b&&Actual==3){Trabajo(a,d,b);}
    if((Actual==4&&Proteina(o)>=0)||(b&&Actual==3)){
        if(d.Curso==5&&Manual<0){
            Registro(d.Texto(TEXT("marco")),d.Texto(TEXT("lecturaMapa")),d.Texto(TEXT("unidadMapa")),d.Texto(TEXT("idea")));
            if(ModoGuiado>0)Fuente=d.Texto(TEXT("origenMapa"))+TEXT("    /    ")+Fuente;
            else if(ModoGuiado==0)Fuente=TEXT("PDB ")+d.Texto(TEXT("clavePDB"))+TEXT("    ·    Modelo atómico");
        }
        return;
    }
    if(Actual==2&&o>0&&o<=30){
        Respiracion(a,d,17);return;
    }
    if(Actual==2&&!d.Texto(TEXT("tc")).IsEmpty()){
        Tomografia(a,d,o);return;
    }
    if(Actual==2&&o>30&&o<=61){Circulacion(a,d,o);return;}
    Fuente=TEXT("Recreación anatómica    /    escalas ilustrativas");
    if(b)Trabajo(a,d,b);
    else if(o<=30)Respiracion(a,d,d.Curso>=6&&Manual==3&&d.Valor(TEXT("nivelAlv"))!=3?21:o);
    else if(o<=61)Circulacion(a,d,o);
    else Tejido(a,d,o);
}
bool FAstraViajeOxigeno::Orden(FAstraAtlas& a,FAstraParalelo& d,const FString& cod,double frac){
    if(!cod.StartsWith(TEXT("ver.ox.")))return false;
    if(d.Curso>=6&&Actual==7&&OrdenNube(a,d,cod,frac))return true;
    if(cod==TEXT("ver.ox.auto")){
        Manual=-1;MapaBomba=-1;Enfoque=-1;Seguimiento=0.;CapasCanal=-1;Evidencia=false;Comparar=false;Ajuste=-1.;Corte=-1.;Anterior=-1;
        d.Giro=d.Eleva=.0;d.Zoom=1.;
    }else if(cod.StartsWith(TEXT("ver.ox.nivel."))){
        d.Pausar(a,true);MapaBomba=-1;Enfoque=-1;Seguimiento=0.;Manual=FMath::Clamp(FCString::Atoi(*cod.Right(1)),0,d.Curso>=6?8:4);
        Evidencia=false;Comparar=false;Ajuste=-1.;Corte=-1.;d.Giro=d.Eleva=0.;d.Zoom=1.;
    }else if(cod==TEXT("ver.ox.capas")&&d.Curso>=6&&Actual==6){
        d.Pausar(a,true);Manual=6;
        if(CapasCanal<0)CapasCanal=TemaAlveolo==2?0:2;
        CapasCanal=(CapasCanal+1)%3;
    }else if(cod==TEXT("ver.ox.evidencia")){
        d.Pausar(a,true);Evidencia=!Evidencia;Senal=1;Umbral=0;
    }else if(cod==TEXT("ver.ox.senal")&&Evidencia){
        Senal=(Senal+1)%5;
    }else if(cod==TEXT("ver.ox.umbral")&&Evidencia){
        Umbral=(Umbral+1)%3;
        if(!Senal)Senal=1;
    }else if(cod==TEXT("ver.ox.cita")||cod==TEXT("ver.ox.modelo")||cod==TEXT("ver.ox.mapa")){
        auto l=AstraDatos::Leer(TEXT("origenes/midiendo_proteinas.json"));
        auto k=Deposito(d);
        if(l&&l->HasField(k)){
            auto link=AstraDatos::Cadena(l->GetObjectField(k),cod==TEXT("ver.ox.mapa")?TEXT("archivo"):cod==TEXT("ver.ox.modelo")?TEXT("estudio"):TEXT("articulo"));
            if(link.StartsWith(TEXT("https://"))){
                FPlatformApplicationMisc::ClipboardCopy(*link);
                d.Aviso=TEXT("Enlace copiado");
            }
        }
    }else if(cod==TEXT("ver.ox.comparar")){
        d.Pausar(a,true);if(d.Curso==5||d.Curso>=6)Manual=Actual;Comparar=!Comparar;Corte=-1.;if(d.Curso>=6&&Actual==6)Ajuste=-1.;d.Giro=d.Eleva=0.;d.Zoom=1.;
    }else if(cod==TEXT("ver.ox.prueba")){
        d.Pausar(a,true);if(d.Curso>=6)Manual=Actual;Ajuste=FMath::Clamp(frac,0.,1.);
    }else if(cod==TEXT("ver.ox.corte")){
        d.Pausar(a,true);if(d.Curso==5||d.Curso>=6)Manual=Actual;Corte=FMath::Clamp(frac,0.,1.);
    }
    return true;
}
