#include "AstraViajeOxigeno.h"
#include "AstraCamaraDeEstudio.h"
#include "AstraPanelParalelo.h"
#include "AstraReferencias3D.h"
#include "AstraRiegoRegional.h"
#include "AstraAntebrazo.h"

namespace AstraMapaOxigeno {
using namespace AstraDatos;
using namespace AstraLienzoParalelo;
using V=FVector;
using J=FAstraParalelo::J;
static TArray<int> Ids(const J& f,const TCHAR* k){
    TArray<int> r;
    for(auto& g:f->GetArrayField(k)){
        const int n=int(g->AsNumber());
        if(n>=0&&n<2248)r.AddUnique(n);
    }
    return r;
}
static FString NombreCorto(FString s,int n){
    // No se convierte una referencia ósea en una etiqueta del tejido que orienta.
    static const TMap<int,FString> claves={
        {35,TEXT("Gastrocnemio")},{41,TEXT("Cabeza medial")},{431,TEXT("Diafragma")},
        {615,TEXT("Coxal izquierdo")},{719,TEXT("Sacro")},{584,TEXT("Hueso de la mano")},
        {1848,TEXT("Corteza frontal")},{1770,TEXT("Retina")},{2138,TEXT("Lóbulo caudado")},
        {1356,TEXT("Vena porta")},{1747,TEXT("V. mesentérica sup.")},{1744,TEXT("Vena esplénica")},
        {1945,TEXT("Pared ventricular")},{2242,TEXT("Lóbulo superior D")},
        {1941,TEXT("Aurícula derecha")},{1942,TEXT("Aurícula izq.")},
        {1940,TEXT("Ventrículo D")},{2054,TEXT("Tráquea")},{1967,TEXT("Árbol bronquial")},
        {2067,TEXT("Íleon")},{2122,TEXT("Páncreas")},{2172,TEXT("Riñón izquierdo")},
        {1258,TEXT("Aorta ascendente")},{1257,TEXT("Arco de la aorta")},{1265,TEXT("Aorta descendente")},
        {1675,TEXT("Cava inferior")},{1745,TEXT("Cava superior")},{1236,TEXT("A. pulmonar D")},
        {1590,TEXT("V. pulmonar D")},{2140,TEXT("Tronco pulmonar")}
    };
    if(auto k=claves.Find(n))return *k;
    s.ReplaceInline(TEXT("Arteria "),TEXT("A. "));
    s.ReplaceInline(TEXT("Vena "),TEXT("V. "));
    s.ReplaceInline(TEXT(" izquierda"),TEXT(" izq."));
    s.ReplaceInline(TEXT(" izquierdo"),TEXT(" izq."));
    s.ReplaceInline(TEXT(" derecha"),TEXT(" der."));
    s.ReplaceInline(TEXT(" derecho"),TEXT(" der."));
    s.ReplaceInline(TEXT("Parte "),TEXT("P. "));
    s.ReplaceInline(TEXT("superior"),TEXT("sup."));
    s.ReplaceInline(TEXT("inferior"),TEXT("inf."));
    s.ReplaceInline(TEXT("Rama segmentaria"),TEXT("R. segmentaria"));
    return s;
}
}
void FAstraViajeOxigeno::Organos(FAstraAtlas& a,FAstraParalelo& d,bool cuerpo){
    using namespace AstraMapaOxigeno;
    const auto& f=d.Fichas[d.N];
    const auto organos=Ids(f,TEXT("piezas"));
    const auto arterial=Ids(f,TEXT("arterias")),venoso=Ids(f,TEXT("venas"));
    const auto ac=Ids(f,TEXT("arteriasCerca")),vc=Ids(f,TEXT("venasCerca"));
    const auto& datos=f->GetArrayField(TEXT("geometria"));
    const auto grupo=d.Texto(TEXT("territorio")),fase=d.Texto(TEXT("fase"));
    const bool local=!cuerpo;
    bool conPierna=grupo==TEXT("musculo")||grupo==TEXT("hueso");
    const bool general=grupo==TEXT("superficie");
    if(!d.Region){
        d.Region=MakeShared<FAstraPerspectiva>();
        auto& m=*d.Region;
        m.Periodo=-1;
        m.Solidos=organos;
        for(auto& sel:{arterial,venoso})for(int j:sel)m.Solidos.AddUnique(j);
        m.Preparado=true;
    }
    const auto& riego=AstraAtlasRiego::Registro();
    const bool tejido=local&&riego.Completo;
    if(tejido){
        AstraEncuadre::Iniciar(a);
        // La onda señala la dirección sobre la malla de cada pieza.
        // Un tramo termina en su borde, aun cuando falte una rama vecina.
        const bool vascular=arterial.Num()+venoso.Num()>0;
        for(int i:d.Region->Solidos){
            auto* m=riego.Pieza(i);if(!m)continue;
            const bool resaltar=arterial.Contains(i)||venoso.Contains(i);
            const bool transparente=vascular&&!resaltar&&(grupo==TEXT("pulmonar")||grupo==TEXT("coronaria")||
                grupo==TEXT("bomba")||grupo==TEXT("sangre")||grupo==TEXT("alveolo")||grupo==TEXT("higado")||
                grupo==TEXT("intestino")||grupo==TEXT("rinon")||grupo==TEXT("musculo")||grupo==TEXT("ojo")||
                grupo==TEXT("hueso")||grupo==TEXT("derecho")||grupo==TEXT("izquierdo"));
            m->Dibujar(a.E,T,transparente,ac.Contains(i)||vc.Contains(i));
        }
    }else a.MostrarZonaParalela(*d.Region,cuerpo?6:(general||grupo==TEXT("ovario")?0:1));
    SoloAtlas=true;
    FBox cerca(ForceInit),lejano(ForceInit);
    TMap<int,J> porId;
    for(const auto& g:datos){
        auto dato=g->AsObject();const int id=dato->GetIntegerField(TEXT("id"));
        const auto pt=Vector(dato,TEXT("centro")),r=Vector(dato,TEXT("tam"))*.5;
        lejano+=pt+r;lejano+=pt-r;
        if(organos.Contains(id)||ac.Contains(id)||vc.Contains(id)){
            cerca+=pt+r;cerca+=pt-r;
        }
        porId.Add(id,dato);
    }
    if(!cerca.IsValid||!lejano.IsValid)return;
    auto marca=[&](int k,uint32 tinte){
        auto g=porId.Find(k);if(!g)return;
        const auto* m=riego.Pieza(k);
        Marcar(d,NombreCorto(Cadena(*g,TEXT("rotulo")),k),m?m->P[m->Marca]:Vector(*g,TEXT("centro")),tinte);
    };
    if(organos.Num())marca(organos[0],Ambar);
    if(!cuerpo){
        if(ac.Num())marca(ac[0],Coral);
        else if(arterial.Num())marca(arterial.Last(),Coral);
        if(vc.Num())marca(vc[0],Celeste);
        else if(venoso.Num())marca(venoso[0],Celeste);
        if(grupo==TEXT("porta")&&vc.Num()>1)marca(vc[1],Lila);
        if(grupo==TEXT("pulmonar"))marca(1942,Menta);
        if(grupo==TEXT("bomba"))marca(1940,Menta);
        if(grupo==TEXT("torax"))marca(431,Menta);
    }
    double k=Manual<0?FMath::SmoothStep(cuerpo?.4:1.,cuerpo?3.62:8.,Local):1.;
    if(d.Valor(TEXT("numeroGrupo"))==0&&Manual<0&&!cuerpo&&d.Valor(TEXT("pasoO2"))>=62)
        k=FMath::SmoothStep(3.62,8.,Local);
    const V objetivo=cerca.GetCenter(),objetivo2=lejano.GetCenter();
    const double ang=conPierna?90.:grupo==TEXT("rinon")?-112.:grupo==TEXT("ojo")?-72.:-90.;
    const bool focalizado=grupo==TEXT("porta")||grupo==TEXT("coronaria")||grupo==TEXT("bomba")||grupo==TEXT("pulmonar");
    const double arriba=conPierna?-6.:grupo==TEXT("cerebro")?21.:6.;
    auto abrir=[](V ext){
        const double z=FMath::Max(ext.Z*1.17,ext.X*.635+ext.Y*.46);
        return FMath::Max(6.2,z+ext.Y*.19);
    };
    const double h0=cuerpo?202.:abrir(lejano.GetSize());
    const double h1=cuerpo?abrir(lejano.GetSize()):abrir(cerca.GetSize());
    const double avanc=cuerpo?k:k*(focalizado?.80:1.);
    const double alto=h0*FMath::Pow(h1/h0,avanc);
    const V centro=cuerpo?objetivo2*(1.-(1.-avanc)*alto/h0):objetivo+(objetivo2-objetivo)*((1.-avanc)*alto/h0);
    const double angulo=ang+(cuerpo?10.*(1.-k):7.*FMath::Sin(.21*Local));
    Localizar(a,d,centro,alto,alto,angulo,arriba*avanc);
    Titulo=d.Texto(TEXT("territorioNom"));
    Escala=cuerpo?TEXT("CUERPO    /    ATLAS"):TEXT("ÓRGANO    /    VASOS");
    if(grupo==TEXT("ovario")||grupo==TEXT("tiroides")||grupo==TEXT("piel"))
        Escala=TEXT("REFERENCIA    /    ATLAS");
    Fuente=TEXT("BodyParts3D   ·   Localización por regiones");
    if(tejido){
        Fuente=arterial.Num()+venoso.Num()?TEXT("BodyParts3D   ·   Dirección ilustrada en cada segmento"):TEXT("BodyParts3D   ·   Referencia regional");
        Dibujo(a,d,Titulo,Escala,1.125);
    }
}
void FAstraViajeOxigeno::Tomografia(FAstraAtlas& a,FAstraParalelo& d,int32 o){
    using namespace AstraMapaOxigeno;
    const auto id=d.Texto(TEXT("tc"));
    auto* pieza=a.TC.Abrir()?a.TC.Busca(id):nullptr;
    if(!pieza){Organos(a,d,false);return;}
    const FString org=d.Texto(TEXT("organo"));
    const double escala=17.6/FMath::Max(8.,pieza->TamVista.GetMax());
    const V centro=pieza->CentroVista;
    auto incluir=[&](const TCHAR* k,uint32 c,bool velada,const FString& nom){
        auto* p=a.TC.Busca(k);
        if(!p||p->Caso!=pieza->Caso)return;
        a.E.Capa=velada?1:0;
        a.TC.Dibujar(a.E,k,centro,V(escala),c);
        if(nom.Len()){
            V ancla=p->CentroVista;
            const V candidato=ancla+V(.13,.29,.09)*p->TamVista;
            double dist=DBL_MAX;
            for(const auto& v:p->V){
                const double d2=V::DistSquared(v,candidato);
                if(d2<dist){dist=d2;ancla=v;}
            }
            Marcar(d,nom,(ancla-centro)*escala,velada?Celeste:Ambar);
        }
    };
    incluir(*id,pieza->Color,false,pieza->Nombre);
    if(id==TEXT("thyroid_gland")){incluir(TEXT("trachea"),0xDFA080,true,TEXT("Tráquea"));incluir(TEXT("common_carotid_artery_left"),0xDF483C,false,TEXT("Carótida izq."));}
    if(id==TEXT("heart")){incluir(TEXT("pulmonary_vein"),0xBD6688,false,TEXT("Venas pulm."));incluir(TEXT("aorta"),0xD04C31,false,TEXT("Aorta"));}
    if(id==TEXT("kidney_left")){incluir(TEXT("aorta"),0xC4392B,true,TEXT("Aorta"));incluir(TEXT("inferior_vena_cava"),0x5B92B8,true,TEXT("Cava inferior"));}
    if(id==TEXT("stomach")||id==TEXT("pancreas")||id==TEXT("liver")||id==TEXT("spleen"))
        incluir(TEXT("portal_vein_and_splenic_vein"),0x8459A4,id==TEXT("stomach"),TEXT("Porta y esplénica"));
    if(id==TEXT("hip_left"))incluir(TEXT("sacrum"),0xEBCEAC,true,TEXT("Sacro"));
    if(id==TEXT("femur_left"))incluir(TEXT("hip_left"),0xEFD5B8,true,TEXT("Coxal izquierdo"));
    if(id==TEXT("brachiocephalic_vein_left"))incluir(TEXT("superior_vena_cava"),0x697BB4,true,TEXT("Cava superior"));
    a.E.Capa=0;
    const double giro=id==TEXT("brain")?-34.:id==TEXT("pancreas")?-78.:id==TEXT("kidney_left")?97.:-98.;
    const double mult=1.25-.22*FMath::SmoothStep(.06,.66,U);
    Localizar(a,d,V::ZeroVector,25.*mult,21.*mult,giro+13.*FMath::Sin(.19*Local),10.);
    Fuente=TEXT("TotalSegmentator    /    TC  ")+pieza->Caso+TEXT("   ·   Color recreado");
    Dibujo(a,d,pieza->Nombre,TEXT("TC    /    SUPERFICIE 3D"),1.03);
    if(!Medida.Len())Registro(TEXT("Volumen de la máscara"),Num(pieza->Ml,1),TEXT("mL"),TEXT("Medida en el estudio de referencia. El color y el movimiento de la escena son ilustrativos."));
}
