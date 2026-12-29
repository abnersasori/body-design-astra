#include "AstraCineTorax.h"
#include "AstraEnParalelo.h"
#include "AstraPanelParalelo.h"
#include "AstraTejidoOptico.h"

struct FAstraCineTorax::FDatos{
    TArray<AstraSuperficie::FParte> Partes;
    TWeakObjectPtr<UProceduralMeshComponent> Modelo;
    TStrongObjectPtr<UMaterialInstanceDynamic> Material;
    TArray<TStrongObjectPtr<UTexture2D>> Mapas;
    bool Listo=false;
    double TPrev=-1.,Anterior=-1.;
    ~FDatos(){if(Modelo.IsValid()){Modelo->SetVisibility(false);Modelo->DestroyComponent();}}
};
bool FAstraCineTorax::Preparar(FAstraAtlas& a){
    using namespace AstraSuperficie;
    Datos=MakeShared<FDatos>();
    FDatos& d=*Datos;
    TArray<uint8> archivo;
    if(!a.A||!FFileHelper::LoadFileToArray(archivo,*AstraDatos::Ruta(TEXT("origenes/torax.bin")))||archivo.Num()<100)return false;
    FMemoryReader ar(archivo,true);
    char inicio[8];int32 version,num;ar.Serialize(inicio,8);ar<<version<<num;
    if(FMemory::Memcmp(inicio,"SERO0667",8)||version!=2||num<10||num>99)return false;
    for(int i=0;i<num;i++)if(!d.Partes.AddDefaulted_GetRef().Leer(ar))return false;
    if(!ar.AtEnd())return false;
    d.Partes.AddDefaulted_GetRef().Entorno(false);
    d.Partes.AddDefaulted_GetRef().Entorno(true);
    auto* base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Astra/M_AstraOptica.M_AstraOptica"));
    if(!base)return false;
    d.Material.Reset(UMaterialInstanceDynamic::Create(base,a.A));
    if(!d.Material.Get())return false;
    const TCHAR* mapas[]={TEXT("pleura"),TEXT("epicardio"),TEXT("relieve")};
    const TCHAR* campos[]={TEXT("Trama"),TEXT("Epi"),TEXT("Relieve")};
    for(int i=0;i<3;i++){
        auto* textura=LeeMapa(mapas[i]);
        if(!textura)return false;
        d.Mapas.Emplace(textura);d.Material->SetTextureParameterValue(campos[i],textura);
    }
    auto* m=NewObject<UProceduralMeshComponent>(a.A);
    m->SetCanEverAffectNavigation(false);
    m->SetMobility(EComponentMobility::Movable);m->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    m->SetCastShadow(false);m->RegisterComponent();m->SetWorldTransform(FTransform(FRotator::ZeroRotator,Origen));
    d.Modelo=m;
    for(int i=0;i<d.Partes.Num();i++){
        auto& p=d.Partes[i];
        p.Animar(.0,.0,.0);
        m->SetMaterial(i,d.Material.Get());
        m->CreateMeshSection(i,p.Vivos,p.I,p.Norm,p.U0,p.U1,p.U2,p.U3,p.Color,p.Tangente,false);
    }
    d.Listo=true;return true;
}
bool FAstraCineTorax::Lista()const{return Datos&&Datos->Listo&&Datos->Modelo.IsValid()&&Datos->Material.Get();}


bool FAstraCineTorax::Mostrar(FAstraAtlas& a,FAstraParalelo& d){
    using namespace AstraSuperficie;
    if(!a.Cam.IsValid()||!a.A||!a.Vista||!a.Vista->Relato)return false;
    if(!Datos)Preparar(a);
    if(!Lista())return false;
    int32 w=0,h=0;
    if(auto* pc=a.A->GetWorld()->GetFirstPlayerController())pc->GetViewportSize(w,h);
    if(w<=0||h<=0)return false;
    const double esc=FMath::Min(w/1480.,h/900.);
    a.Ancho=w/esc;a.Alto=h/esc;a.A->Modo=0;
    auto& vista=*a.Vista;
    if(!vista.Preparado){vista.CapaPrevia=a.Malla.IsValid()&&a.Malla->IsVisible();vista.Preparado=true;}
    if(a.Malla.IsValid())a.Malla->SetVisibility(false);
    for(int i=0;i<10;i++){
        if(a.S[i].IsValid())a.S[i]->SetVisibility(false);
        if(a.G[i].IsValid())a.G[i]->SetVisibility(false);
    }
    d.XMax=Panel?a.Ancho-422.:a.Ancho;
    auto& info=*Datos;
    UProceduralMeshComponent* m=info.Modelo.Get();
    const double t=vista.Relato->T;
    const double fase=FMath::Frac((t+.27)/4.8);
    const double aire=fase<.405?FMath::SmoothStep(.0,.405,fase):1.-FMath::SmoothStep(.405,.987,fase);
    const double ciclo=FMath::Frac(t*1.1435+.72);
    const double pulso=ciclo<.335?FMath::SmoothStep(.0,.335,ciclo):1.-FMath::SmoothStep(.335,.825,ciclo);
    const int k=FMath::Max(0,d.N);
    const double avance=FMath::SmoothStep(.016,.626,d.Fase);
    auto campo=[&](const TCHAR* nombre,double defecto){
        auto leer=[&](int j){double v=defecto;d.Fichas[j]->TryGetNumberField(nombre,v);return v;};
        return FMath::Lerp(leer(FMath::Max(0,k-1)),leer(k),avance);};
    const double espacio=EscalaReal?0.:Separar>=0.?Separar:campo(TEXT("separacion"),.0);
    const bool animar=FMath::Abs(t-info.TPrev)>.0001||FMath::Abs(info.Anterior-espacio)>.0001;
    for(int i=0;i<info.Partes.Num();i++){
        auto& q=info.Partes[i];
        const int f=q.Familia;
        bool ver=f==1||f==2?ConPulmon:f==3?ConCorazon:f==4||f==5?ConVasos:f!=9;
        if(m->IsMeshSectionVisible(i)!=ver)m->SetMeshSectionVisible(i,ver);
        if(!ver||f==11||f==8)continue;
        if(animar){
            q.Animar(aire,pulso,espacio);
            m->UpdateMeshSection(i,q.Vivos,q.Norm,q.U0,q.U1,q.U2,q.U3,q.Color,q.Tangente);
        }
    }
    info.TPrev=t;info.Anterior=espacio;
    const int ch=Canal>0||CanalManual?Canal:d.Valor(TEXT("canalPbr"));
    info.Material->SetScalarParameterValue(TEXT("Canal"),float(ch));
    info.Material->SetScalarParameterValue(TEXT("Luz"),float(Exposicion));
    info.Material->SetScalarParameterValue(TEXT("Orientacion"),float(Luz+campo(TEXT("focoLuz"),.0)));
    info.Material->SetScalarParameterValue(TEXT("Textura"),float(Aspereza));
    const double az=-90.+d.Giro+campo(TEXT("az"),0.)+3.25*FMath::Sin(.163*t);
    const double alt=FMath::Clamp(d.Eleva+campo(TEXT("alt"),0.)+.77*FMath::Sin(.253*t),-81.,81.);
    const FRotator rot(-alt,az,0.);
    FRotationMatrix mat(rot);
    d.Frente=rot.Vector();d.Derecha=mat.GetScaledAxis(EAxis::Y);d.Arriba=mat.GetScaledAxis(EAxis::Z);
    d.Focal=.5*a.Ancho/FMath::Tan(FMath::DegreesToRadians(a.Cam->GetCameraComponent()->FieldOfView*.5));
    V centro=Origen+V(campo(TEXT("cx"),4.),campo(TEXT("cy"),36.),campo(TEXT("cz"),155.));
    const double span=campo(TEXT("ancho"),320.)*(1.-.027*FMath::Sin(UE_DOUBLE_PI*d.Fase));
    double radio=FMath::Max(104.,span*d.Focal/a.Ancho/FMath::Clamp(d.Zoom,.55,3.95));
    const double corr=Panel&&!a.Grabador?a.Ancho*.121:0.;
    d.Pos=centro-(d.Frente-corr/d.Focal*d.Derecha)*radio;
    a.Cam->SetActorLocationAndRotation(d.Pos,rot);
    return true;
}
bool FAstraCineTorax::Orden(FAstraAtlas& a,FAstraParalelo& d,const FString& c,double frac){
    if(!c.StartsWith(TEXT("ver.pbr.")))return false;
    if(c==TEXT("ver.pbr.panel"))Panel=!Panel;
    if(c==TEXT("ver.pbr.pulmon"))ConPulmon=!ConPulmon;
    if(c==TEXT("ver.pbr.corazon"))ConCorazon=!ConCorazon;
    if(c==TEXT("ver.pbr.vasos"))ConVasos=!ConVasos;
    if(c==TEXT("ver.pbr.liso"))Liso=!Liso;
    if(c==TEXT("ver.pbr.registro")){EscalaReal=!EscalaReal;Separar=-1.;}
    if(c==TEXT("ver.pbr.apartar")){EscalaReal=false;Separar=Separar>0.?-1.:1.;}
    if(c==TEXT("ver.pbr.datos"))Medidas=!Medidas;
    if(c==TEXT("ver.pbr.luz"))Luz=FMath::Clamp(frac,0.,1.)*1.8-.9;
    if(c==TEXT("ver.pbr.fuerza"))Exposicion=.25+1.50*FMath::Clamp(frac,0.,1.);
    if(c==TEXT("ver.pbr.rugoso"))Aspereza=.5+FMath::Clamp(frac,0.,1.);
    if(c.StartsWith(TEXT("ver.pbr.mapa."))){CanalManual=true;Canal=FMath::Clamp(FCString::Atoi(*c.Right(1)),0,6);}
    if(c==TEXT("ver.pbr.inicio")){
        Separar=-1.;CanalManual=false;Canal=0;Liso=false;ConPulmon=ConCorazon=ConVasos=true;EscalaReal=false;
        Exposicion=Aspereza=1.;Luz=0.;d.Zoom=1.;d.Giro=d.Eleva=0.;
    }
    if(Datos)Datos->TPrev=-2.;
    return true;
}
void FAstraCineTorax::Pintar(FAstraParalelo& d,FAstraPintor& p){
    using namespace AstraLienzoParalelo;
    const bool film=p.A.Grabador.IsValid();
    const auto r=p.A.Vista->Relato;
    const double w=p.W,h=p.H;
    if(!Lista()){
        p.Caja(0,0,w,h,Base);p.Txt(54,117,TEXT("No se pudo cargar la superficie del tórax."),20.,Coral,true,810.);
        p.Boton(54,242,195,46,TEXT("Volver"),TEXT("ver.par.cerrar"),false,14.);
        return;
    }
    p.Hit(0.,0.,w,h,TEXT("ver.par.girar"));
    if(!film&&Liso){
        p.Boton(w-173.,h-64.,148.,39.,TEXT("Controles"),TEXT("ver.pbr.liso"),false,13.);
        return;
    }
    #if !UE_BUILD_SHIPPING
    if(film&&FString(FCommandLine::Get()).Contains(TEXT("ensayo_torax")))return;
#endif
    if(!film){
        p.Caja(0.,0.,w,65.,Base,.975f);
        p.Txt(24.,17.,TEXT("ANATOMY   /   ASTRA"),13.,Menta,true,209.);
        p.Boton(246.,13.,204.,38.,TEXT("Elegir una escala   E"),TEXT("ver.esc.local"),false,12.5,Menta);
        p.Boton(w-944.,13.,144.,38.,TEXT("Funcionamiento"),TEXT("ver.esc.funcion"),false,11.9);
        p.Boton(w-792.,13.,137.,38.,TEXT("Diagnóstico"),TEXT("ver.esc.diag"),false,11.9);
        p.Boton(w-647.,13.,128.,38.,TEXT("Superficies"),TEXT("ver.pbr.panel"),Panel,12.,Menta);
        p.Boton(w-509.,13.,127.,38.,TEXT("Solo modelo"),TEXT("ver.pbr.liso"),false,11.6);
        p.Boton(w-373.,13.,101.,38.,TEXT("Fuente"),TEXT("ver.par.fuente"),false,12.);
        p.Boton(w-264.,13.,101.,38.,TEXT("Índice"),TEXT("ver.par.indice"),false,12.);
        p.Boton(w-155.,13.,130.,38.,TEXT("Volver    Esc"),TEXT("ver.par.cerrar"),false,12.);
    }
    if(!film&&Panel){
        const double x=w-404.,an=355.,y=102.;
        p.Caja(x-19.,y-21.,an+43.,h-263.,Base,.94f);
        Sello(p,x,y,an,TEXT("TÓRAX    /    COMPONENTES"),Menta);
        const TCHAR* a[]={TEXT("Pulmones"),TEXT("Corazón"),TEXT("Vasos")};
        const TCHAR* b[]={TEXT("ver.pbr.pulmon"),TEXT("ver.pbr.corazon"),TEXT("ver.pbr.vasos")};
        const bool on[]={ConPulmon,ConCorazon,ConVasos};
        for(int i=0;i<3;i++)p.Boton(x+120.*i,y+41.,114.,38.,a[i],b[i],on[i],12.);
        Sello(p,x,y+101.,an,TEXT("APARIENCIA DEL TEJIDO"),Ambar);
        const TCHAR* mapas[]={TEXT("Completo"),TEXT("Color"),TEXT("Rugosidad"),TEXT("Relieve"),TEXT("Vasos finos"),TEXT("Oclusión"),TEXT("Seudocolor")};
        for(int i=0;i<7;i++)p.Boton(x+(i%3)*120.,y+143.+42.*(i/3),114.,36.,mapas[i],TEXT("ver.pbr.mapa.")+FString::FromInt(i),(CanalManual?Canal:d.Valor(TEXT("canalPbr")))==i,11.4);
        p.Boton(x,y+583.,an*.5-3.,36.,TEXT("Posición TC"),TEXT("ver.pbr.registro"),EscalaReal,11.8);
        p.Boton(x+an*.5+3.,y+583.,an*.5-3.,36.,TEXT("Apartar pulmones"),TEXT("ver.pbr.apartar"),Separar>0.,11.8);
        p.Boton(x+120.,y+227.,234.,36.,TEXT("Restablecer"),TEXT("ver.pbr.inicio"),false,11.7);
        auto curva=[&](double py,const TCHAR* lab,double t,const TCHAR* id,const FString& val){
            p.Txt(x,py,lab,12.8,Texto2,true,221.);
            p.Txt(x+228.,py,val,12.8,Menta,true,122.,2);
            p.Caja(x,py+36.,an,3.,Trazo);p.Caja(x,py+36.,t*an,3.,Menta);Punto(p,x+t*an,py+38.,6.1,Menta);
            p.Hit(x,py+24.,an,30.,id);
        };
        curva(y+286.,TEXT("Luz lateral"),.5+Luz/1.8,TEXT("ver.pbr.luz"),Num(Luz,2));
        curva(y+350.,TEXT("Intensidad"),(Exposicion-.25)/1.5,TEXT("ver.pbr.fuerza"),Num(Exposicion,2)+TEXT(" ×"));
        curva(y+414.,TEXT("Rugosidad"),Aspereza-.5,TEXT("ver.pbr.rugoso"),Num(Aspereza,2)+TEXT(" ×"));
        p.Parrafo(x,y+484.,an,TEXT("Las superficies proceden de TC. El color, el brillo, la deformación y los vasos finos son una recreación visual. El seudocolor resalta el relieve del modelo."),13.2,Texto2,6);
    }
    const double pie=h-(film?121.:158.);
    if(film){
        p.Caja(26.,23.,510.,65.,Base,.79f);
        p.Txt(40.,29.,TEXT("TÓRAX    /    RECONSTRUCCIÓN 3D    ·    TC s0667"),11.8,Menta,true,478.);
        p.Txt(40.,50.,d.Texto(TEXT("bloque")),16.3,Blanco,true,477.);
        if(d.Texto(TEXT("breve")).Len()){
            p.Caja(w-416.,23.,390.,65.,Base,.79f);
            p.Txt(w-402.,29.,TEXT("LUZ Y MOVIMIENTO RECREADOS"),11.2,Texto2,true,358.,2);
            p.Txt(w-402.,51.,d.Texto(TEXT("breve")),15.5,Ambar,true,358.,2);
        }
    }else{
        p.Caja(24.,90.,464.,64.,Base,.845f);
        p.Txt(40.,98.,TEXT("TC s0667    /    ASPECTO Y MOVIMIENTO RECREADOS"),11.5,Menta,true,433.);
        p.Txt(40.,121.,d.Texto(TEXT("bloque")),15.,Blanco,true,431.);
    }
    p.Caja(0.,pie,w,h-pie,Base,.905f);
    p.Parrafo(53.,pie+11.,w-106.,r->Frases[d.N],15.6,Blanco,3,true);
    const double bx=27.,by=pie+92.,longitud=w-54.;
    p.Caja(bx,by,longitud,2.,Trazo);p.Caja(bx,by,longitud*r->T/r->Total,3.,Menta);
    if(!film){
        Punto(p,bx+longitud*r->T/r->Total,by+1.,5.,Menta);p.Hit(bx,by-13.,longitud,27.,TEXT("ver.par.tiempo"));
        p.Txt(25.,pie+117.,p.Minutos(r->T)+TEXT("   /   ")+p.Minutos(r->Total),13.1,Texto2,true,179.);
        p.Boton(220.,pie+108.,110.,37.,TEXT("Anterior"),TEXT("ver.par.menos"),false,12.);
        p.Boton(338.,pie+108.,135.,37.,r->Fin?TEXT("Reiniciar"):r->Pausa?TEXT("Continuar"):TEXT("Pausa"),TEXT("ver.par.pausa"),true,12.);
        p.Boton(482.,pie+108.,115.,37.,TEXT("Siguiente"),TEXT("ver.par.mas"),false,12.);
        p.Boton(606.,pie+108.,126.,37.,r->Voz?TEXT("Silenciar"):TEXT("Escuchar"),TEXT("ver.par.voz"),false,11.8);
        p.Boton(742.,pie+108.,118.,37.,TEXT("Centrar"),TEXT("ver.par.centrar"),false,12.);
        p.Txt(w-572.,pie+116.,TEXT("Doble clic en un órgano para estudiarlo"),11.8,Texto2,false,342.);
        p.Boton(w-218.,pie+108.,192.,37.,TEXT("Estudio en red   F2"),TEXT("ver.par.red"),false,11.7,Menta);
    }else{
        p.Txt(w-333.,pie+95.,TEXT("ANATOMY   /   ASTRA     ·     ")+d.Direccion(),10.9,Texto2,false,301.,2);
    }
}


// Intersección con la superficie ya deformada por el aliento y el pulso.
// Se calcula al hacer doble clic. No se usan rectángulos fijos sobre la pantalla.
FString FAstraCineTorax::Escoger(FAstraAtlas& a,FAstraParalelo& d,FVector2D uv)const{
    using namespace AstraSuperficie;
    if(!Lista()||!Datos->Modelo.IsValid()||d.Focal<1.||(!Liso&&(uv.Y<=65.||uv.Y>=a.Alto-158.))||uv.X>d.XMax)return {};
    auto origen=d.Pos-Origen;
    auto rayo=(d.Frente+d.Derecha*((uv.X-.5*a.Ancho)/d.Focal)+d.Arriba*((.5*a.Alto-uv.Y)/d.Focal)).GetSafeNormal();
    double minimo=1.e12;
    FString id;
    for(int j=0;j<Datos->Partes.Num();++j){
        const auto& q=Datos->Partes[j];
        if((q.Familia>5&&q.Familia!=10)||!Datos->Modelo->IsMeshSectionVisible(j))continue;
        for(int i=0;i+2<q.I.Num();i+=3){
            const V p=q.Vivos[q.I[i]],b=q.Vivos[q.I[i+1]]-p,c=q.Vivos[q.I[i+2]]-p;
            const V r=rayo^c;
            const double det=b|r;
            if(FMath::Abs(det)<1.e-9)continue;
            const V v=origen-p;
            const double u=(v|r)/det;
            if(u<0.||u>1.)continue;
            const V w=v^b;
            const double t=(rayo|w)/det;
            if(t<0.||t+u>1.)continue;
            const double dist=(c|w)/det;
            if(dist<.01||dist>=minimo)continue;
            minimo=dist;
            id=q.Familia<=2?TEXT("pulmon"):q.Familia==3?TEXT("corazon"):q.Familia==10?TEXT("diafragma"):TEXT("sangre");
        }
    }
    return id;
}