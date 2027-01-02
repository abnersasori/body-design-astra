// La misma visita se ejecuta en la app y en el rodaje del editor.
// El tiempo es absoluto. Volver a un cuadro no acumula el arrastre anterior.
struct FVisita45 {
    using A=FAstraAtlas;
    using C=FAstraCampo45;
    using U=FVector2D;
    struct Plano {
        double Desde=0.,Hasta=0.,Demo=-1.;
        int Vista=0,Modo=1,Marca=1,Foto=-1;
        FString Voz,Titulo,Orienta,Pista;
        U Zoom=U(1.,1.),Giro=U::ZeroVector,Ruta=U(-1.,-1.),Lente=U(1.,1.),Pan=U::ZeroVector;
    };
    TArray<Plano> Pasos;
    int Paso=-1;
    double Pos=0.,Fin=0.,Progreso=0.,Sim=-1.;
    bool Pausa=false,Voz=true;
    TArray<uint8> Sonido;
    TStrongObjectPtr<UAudioComponent> Canal;
    TStrongObjectPtr<USoundWaveProcedural> Onda;
    bool Leer(A& a,C& c){
        using namespace A45;
        if(!c.Datos||!c.Datos->Correcto)return false;
        auto json=AstraDatos::Leer(TEXT("operacion/laminas/visita45.json"));
        if(!json||S(json,TEXT("titulo")).IsEmpty()||!json->HasField(TEXT("escenas")))return false;
        int frames=json->GetIntegerField(TEXT("frames"));
        if(frames<=48||frames>24*900||json->GetIntegerField(TEXT("fps"))!=24||json->GetIntegerField(TEXT("frecuencia"))!=24000)return false;
        for(const auto& fila:json->GetArrayField(TEXT("escenas"))){
            auto j=fila->AsObject();if(!j)return false;
            auto q=c.Datos->PorNombre.Find(S(j,TEXT("foto")));if(!q)return false;
            auto& p=Pasos.AddDefaulted_GetRef();
            p.Foto=*q;p.Voz=S(j,TEXT("voz"));p.Titulo=S(j,TEXT("titulo"));p.Orienta=S(j,TEXT("orienta"));p.Pista=S(j,TEXT("pista"));
            p.Desde=j->GetNumberField(TEXT("inicio"));p.Hasta=j->GetNumberField(TEXT("fin"));p.Demo=j->GetNumberField(TEXT("demo"));
            p.Vista=j->GetIntegerField(TEXT("vista"));p.Modo=j->GetIntegerField(TEXT("modo"));p.Marca=j->GetIntegerField(TEXT("marca"));
            if(p.Voz.IsEmpty()||p.Vista<0||p.Vista>3||p.Hasta<=p.Desde||FMath::Abs(Fin-p.Desde)>.0001)return false;
            auto par=[&](const TCHAR* k,U& u,int z=0){
                const TArray<TSharedPtr<FJsonValue>>* arr=nullptr;
                if(!j->TryGetArrayField(k,arr)||!arr||arr->Num()<z+2)return false;
                u=U((*arr)[z]->AsNumber(),(*arr)[z+1]->AsNumber());
                return !u.ContainsNaN();
            };
            if(!par(TEXT("zoom"),p.Zoom)||!par(TEXT("giro"),p.Giro)||!par(TEXT("ruta"),p.Ruta)||
               !par(TEXT("imagen"),p.Lente)||!par(TEXT("imagen"),p.Pan,2))return false;
            if(p.Zoom.X<.3||p.Zoom.Y<.3||p.Zoom.GetMax()>3.2||p.Ruta.GetMax()>22.||p.Lente.GetMax()>5.)return false;
            Fin=p.Hasta;
        }
        if(Pasos.IsEmpty()||FMath::Abs(frames-Fin*24.)>.0001)return false;
        if(!a.Grabador){
            TArray<uint8> comprimido;
            if(FFileHelper::LoadFileToArray(comprimido,*AstraDatos::Ruta(TEXT("operacion/laminas/narracion45.bin")))&&!comprimido.IsEmpty()){
                Sonido.SetNumUninitialized(frames*2000);
                if(!FCompression::UncompressMemory(NAME_Zlib,Sonido.GetData(),Sonido.Num(),comprimido.GetData(),comprimido.Num()))Sonido.Reset();
            }
        }
        Voz=a.Voz&&!a.Silenciar&&Sonido.Num()>0;
        return true;
    }
    void Parar(){
        if(Canal.IsValid()){Canal->Stop();Canal->DestroyComponent();}
        Canal.Reset();Onda.Reset();
    }
    void Reproducir(A& a){
        Parar();
        if(!Voz||Pausa||a.Grabador||!a.A||Sonido.IsEmpty())return;
        int desde=FMath::RoundToInt32(Pos*24000.)*2;
        if(!Sonido.IsValidIndex(desde))return;
        Onda.Reset(NewObject<USoundWaveProcedural>(a.A));
        Onda->NumChannels=1;Onda->SetSampleRate(24000);Onda->Duration=float(Fin-Pos+.17);
        Onda->bLooping=false;Onda->SoundGroup=SOUNDGROUP_Voice;
        Onda->QueueAudio(Sonido.GetData()+desde,Sonido.Num()-desde);
        Canal.Reset(UGameplayStatics::CreateSound2D(a.A,Onda.Get(),1.f,1.f,0.f,nullptr,false,false));
        if(Canal.IsValid()){Canal->bIsUISound=true;Canal->Play();}
    }
    void Mostrar(A& a,C& c,double t){
        using namespace A45;
        Pos=FMath::Clamp(t,0.,Fin);
        int k=0;
        while(k+1<Pasos.Num()&&Pasos[k+1].Desde<=Pos+1.e-6)++k;
        const auto& p=Pasos[k];
        if(Paso!=k){
            c.Seleccionar(a,p.Vista,p.Modo!=0,true);
            c.Indice=p.Foto;c.Etapa=p.Modo==2?1:0;c.ConMarcas=p.Marca!=0;
            Paso=k;Sim=-1.;
        }
        c.Detener=true;c.Reloj=.37+Pos;
        const double seg=Pos-p.Desde;
        Progreso=Sat(seg/(p.Hasta-p.Desde));
        const double curva=Rampa(.015,.955,Progreso);
        auto entre=[&](const U& u){return FMath::Lerp(u.X,u.Y,curva);};
        c.Recorrido=p.Ruta.X<0.?-1.:FMath::Lerp(p.Ruta.X,p.Ruta.Y,FMath::Min(.999999,Progreso));
        a.Zoom=a.Operacion->Acercar=entre(p.Zoom);
        a.Giro=entre(p.Giro);a.Elevacion=0.;
        c.Lente=entre(p.Lente);c.Pan=p.Pan-U(.5,.5);
        if(p.Demo>=0.){
            // Paso fijo a 120 Hz, incluso después de un salto a mitad de escena.
            double ahora=FMath::Min(6.33,p.Demo+seg);
            if(Sim<0.||ahora<Sim-1.e-6){
                c.Separador=MakeShared<FSeparacion45>();c.Separador->Demo=true;
                Sim=c.Tiempo=0.;c.Hallado=-1;
            }
            int fin=FMath::RoundToInt32(ahora*120.);
            for(int j=FMath::RoundToInt32(Sim*120.)+1;j<=fin;j++){
                c.Tiempo=j/120.;c.Separador->Tick(c,1./120.);
            }
            Sim=fin/120.;
        }else c.Tiempo=Pos;
    }
    void Avanzar(A& a,C& c,double dt){
        if(a.Grabador||Pausa)return;
        double t=Pos+dt;
        if(Voz&&Onda.IsValid()&&Canal.IsValid()&&Canal->IsPlaying()){
            const double leido=(Sonido.Num()-Onda->GetAvailableAudioByteCount())/48000.;
            if(leido>t+.32)t=leido-.084;
            if(t>leido+.23&&leido>0.)t=FMath::Max(Pos,leido+.23);
        }
        Mostrar(a,c,t);
        if(Pos>=Fin){Pausa=true;Parar();}
    }
};
bool FAstraCampo45::GuiaConAudio()const{return Visita&&!Visita->Sonido.IsEmpty();}
int FAstraCampo45::PasoGuiado()const{return Visita?Visita->Paso:-1;}
bool FAstraCampo45::IniciarClase(A& a,double segundo){
    if(!Visita){
        auto r=MakeShared<FVisita45>();
        if(!r->Leer(a,*this))return false;
        Visita=r;Visita->Mostrar(a,*this,segundo);Visita->Reproducir(a);
    }else Visita->Mostrar(a,*this,segundo);
    return true;
}
bool FAstraCampo45::MandarClase(A& a,const FString& k){
    if(!Visita)return false;
    auto& r=*Visita;
    if(k==TEXT("atras")||k==TEXT("op.atras")||k==TEXT("op.cerrar")||k==TEXT("explora")){
        r.Parar();
        const bool fuera=Recorrido>=0.;
        Visita.Reset();Recorrido=-1.;ConMarcas=true;Detener=false;
        Lente=1.;Pan=U::ZeroVector;
        Separador->Demo=false;Animando=false;
        if(fuera)Seleccionar(a,Vista,true,true);
        return true;
    }
    if(k==TEXT("fijar")){
        if(r.Pos>=r.Fin){r.Pausa=false;r.Mostrar(a,*this,0.);}
        else r.Pausa=!r.Pausa;
        r.Reproducir(a);
    }else if(k==TEXT("narrar")){
        r.Voz=!r.Voz&&!r.Sonido.IsEmpty();r.Reproducir(a);
    }else if(k==TEXT("retrocede")||k==TEXT("sigue")||k==TEXT("repite")){
        int z=FMath::Clamp(r.Paso+(k==TEXT("retrocede")?-1:k==TEXT("sigue")?1:0),0,r.Pasos.Num()-1);
        r.Pausa=false;r.Mostrar(a,*this,r.Pasos[z].Desde);r.Reproducir(a);
    }
    return true;
}
#if !UE_BUILD_SHIPPING
bool AstraFilmar45(FAstraAtlas& a,double t){
    if(!a.Operacion||!a.Grabador||a.Cap().Id!=TEXT("by_inicio"))return false;
    if(!a.Operacion->Campo45&&!FAstraCampo45::Entrar(a,TEXT("campo")))return false;
    return a.Operacion->Campo45->IniciarClase(a,t);
}
#endif
