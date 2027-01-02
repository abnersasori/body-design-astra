// Consulta sin red, sin pasar la pregunta como código ni como argumento del intérprete.
struct FBusqueda45 {
    FString Entrada,Salida,Para;
    TArray<FString> Orden;
    bool Pendiente=false,Fallo=false;
    double Inicio=0.;
    FProcHandle Proceso;
    ~FBusqueda45(){Cancelar();}
    void Cancelar(){
        if(Proceso.IsValid()){
            if(FPlatformProcess::IsProcRunning(Proceso))FPlatformProcess::TerminateProc(Proceso,false);
            FPlatformProcess::CloseProc(Proceso);Proceso=FProcHandle();
        }
        auto& fs=IFileManager::Get();
        if(!Entrada.IsEmpty()){fs.Delete(*Entrada,false,false,true);Entrada.Reset();}
        if(!Salida.IsEmpty()){fs.Delete(*Salida,false,false,true);Salida.Reset();}
        Pendiente=false;
    }
    bool Iniciar(const FString& q,const FString& region){
        Cancelar();Orden.Reset();Para=q;Fallo=false;
        const FString base=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Coordinacion"));
        const FString raiz=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Lectura45"));
        auto& fs=IFileManager::Get();
        const FString uid=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString inp=raiz/(uid+TEXT(".consulta"));
        const FString out=raiz/(uid+TEXT(".result"));
        if(!fs.MakeDirectory(*raiz,true)||fs.FileExists(*inp)||fs.FileExists(*out))return false;
        const FString motor=fs.ConvertToAbsolutePathForExternalAppForRead(*(base/TEXT("motor/python.exe")));
        const FString codigo=fs.ConvertToAbsolutePathForExternalAppForRead(*(base/TEXT("Laminas/consultar45.py")));
        if(!fs.FileExists(*motor)||!fs.FileExists(*codigo))return false;
        Entrada=inp;Salida=out;
        FString texto=region+TEXT("\n")+q.Left(170).Replace(TEXT("\n"),TEXT(" ")).Replace(TEXT("\r"),TEXT(" "));
        if(!FFileHelper::SaveStringToFile(texto,*Entrada,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&fs,FILEWRITE_NoReplaceExisting)){
            Entrada.Reset();Salida.Reset();return false;
        }
        const FString origen=fs.ConvertToAbsolutePathForExternalAppForRead(*Entrada);
        const FString destino=fs.ConvertToAbsolutePathForExternalAppForWrite(*Salida);
        for(const FString* p:{&codigo,&motor,&origen,&destino,&base})
            if(p->Contains(TEXT("\""))||p->Contains(TEXT("\r"))||p->Contains(TEXT("\n"))){Cancelar();return false;}
        const FString args=FString::Printf(TEXT("-I -B -X utf8 \"%s\" --entrada \"%s\" --salida \"%s\""),*codigo,*origen,*destino);
        Inicio=FPlatformTime::Seconds();
        Proceso=FPlatformProcess::CreateProc(*motor,*args,false,true,true,nullptr,0,*base,nullptr,nullptr);
        Pendiente=Proceso.IsValid();
        if(!Pendiente)Cancelar();
        return Pendiente;
    }
    bool Avanzar(){
        if(!Pendiente)return false;
        if(FPlatformProcess::IsProcRunning(Proceso)){
            if(FPlatformTime::Seconds()-Inicio<80.)return false;
            Cancelar();Fallo=true;return true;
        }
        int32 retorno=-1;FString resp;
        TArray<FString> r;
        const auto bytes=IFileManager::Get().FileSize(*Salida);
        if(FPlatformProcess::GetProcReturnCode(Proceso,&retorno)&&!retorno&&bytes>0&&bytes<800&&FFileHelper::LoadFileToString(resp,*Salida))resp.ParseIntoArrayLines(r,true);
        Cancelar();
        Fallo=r.IsEmpty()||r[0]!=TEXT("ASTRA45");
        if(!Fallo)for(int i=1;i<r.Num()&&i<25;i++)if(r[i].Len()==4)Orden.AddUnique(r[i]);
        return true;
    }
};
int FAstraCampo45::Numero()const{return Datos?Datos->Actas.Num():0;}
int FAstraCampo45::Seleccion()const{return Datos&&Datos->Actas.IsValidIndex(Indice)?Datos->Actas[Indice].Pieza:-1;}
bool FAstraCampo45::Preparar(A& a){
    if(!Datos){static auto catalogo=MakeShared<FAstraCampo45Datos>();Datos=catalogo;}
    Buscador=MakeShared<FBusqueda45>();
    for(int i=0;i<Numero();++i)Lista.Add(i);
    return Datos->Correcto;
}
void FAstraCampo45::Buscar(A& a,const FString& consulta){
    using namespace A45;
    Pregunta=consulta.TrimStartAndEnd().Left(158);
    Buscador->Cancelar();Respuesta.Reset();
    Lista.Reset();Primera=0;
    const FString q=BuscarPor(Pregunta);
    for(int i=0;i<Datos->Actas.Num();i++){
        auto& l=Datos->Actas[i];
        if(Ambito>0&&l.Region!=Datos->Regiones[Ambito-1])continue;
        if(q.IsEmpty()||l.Normal.Contains(q))Lista.Add(i);
    }
    if(!Lista.IsEmpty())AbrirFicha(a,Lista[0],true);
    if(!q.IsEmpty()){
        const FString grupo=Ambito>0?Datos->Regiones[Ambito-1]:FString();
        if(!Buscador->Iniciar(Pregunta,grupo))Respuesta=TEXT("Índice local no disponible. Filtrando por título y pieza.");
    }
}
