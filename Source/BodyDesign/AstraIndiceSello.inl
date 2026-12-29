// Comprueba el par de esta edición una sola vez. Funciona con archivos sueltos y UFS.
namespace AstraDatos
{
    static bool CoincideEdicionRed(const TCHAR* Nombre,int64 Largo,int64 Pos)
    {
        static const uint8 SelloRed[]={65,83,84,82,65,82,69,68,49,45,56,99,49,97,98,57,55,53,53,52,54,50,48,57,99,57,101,56,48,54,57,98,101,48,102,100,52,55,48,56};
        const FString Archivo=FPaths::ProjectContentDir()/TEXT("Datos/Astra")/Nombre;
        TUniquePtr<FArchive> Lector(IFileManager::Get().CreateFileReader(*Archivo));
        if(!Lector||Lector->TotalSize()!=Largo)return false;
        uint8 Primeros[sizeof(SelloRed)]={};
        Lector->Seek(Pos);
        Lector->Serialize(Primeros,sizeof(Primeros));
        return !Lector->IsError()&&FMemory::Memcmp(Primeros,SelloRed,sizeof(SelloRed))==0;
    }
    FString ArchivoRed(const FString& Rel)
    {
        static const bool Visitas=CoincideEdicionRed(TEXT("red_visitas.json"),6846742,204111)&&
                                  CoincideEdicionRed(TEXT("red_visitas.bin"),5844136,0);
        if(!Visitas)return Rel;
        return Rel==TEXT("red_atlas.json")?FString(TEXT("red_visitas.json")):FString(TEXT("red_visitas.bin"));
    }
}
