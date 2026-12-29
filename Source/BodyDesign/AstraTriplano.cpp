#include "AstraTriplano.h"
#include "AstraPantalla.h"
#include "AstraTaller.h"
#include "ImageUtils.h"
#include "Rendering/Texture2DResource.h"

namespace AstraMprUI {
using namespace AstraMpr;
static F3 De(FIntVector T){return {T.X,T.Y,T.Z};}
static int Lim(int C,int N){return FMath::Clamp(C,0,FMath::Max(N-1,0));}
static int Lectura(double X,int N){return Lim(FMath::FloorToInt32(X),N);}

static void Zoom(FAstraTriplano& D,double Z){
    D.Aumento=FMath::Clamp(Z,1.,12.);
    D.Completo=D.Aumento<=1.001;
    D.Centro=D.Completo?F3{D.Dim.X/2,D.Dim.Y/2,D.Dim.Z/2}:D.Punto;
}
static void Paso(FAstraTriplano& D,int K,int PasoFijo,bool Relativo){
    FCorte T=Proyectar(D.Dim,K,D.Punto);
    T.Corte=Lim((Relativo?T.Corte:0)+PasoFijo,Plano(D.Dim,K).N);
    D.Reubicar(Desproyectar(D.Dim,K,T),K);
}
}
bool FAstraTriplano::Cargar(FAstraAtlas& A){
    auto& S=A.TC;
    if(!S.Lista.IsValidIndex(S.Activo))return false;
    const auto& R=S.Lista[S.Activo];
    auto* D=S.Dimensiones.Find(R.Caso);
    if(!D||R.Caso!=S.CasoActivo||!S.Busca(R.Id))return false;
    Id=R.Id;Serie=R.Caso;Dim=AstraMprUI::De(*D);
    if(int64(Dim.X)*Dim.Y*Dim.Z*3!=S.Voxel.Num())return false;
    Mascara={S.Mascaras.GetData(),size_t(S.Mascaras.Num()),R.InicioMascara,R.BytesMascara,AstraMprUI::De(R.OrigenMascara),AstraMprUI::De(R.TamMascara)};
    if(!AstraMpr::Valida(Dim,Mascara)||!AstraMpr::Inicial(TCHAR_TO_UTF8(*Serie),TCHAR_TO_UTF8(*Id),Dim,Mascara,Inicio))return false;
    for(int j=0;j<3;++j){
        auto& Q=Hoja[j];
        Q.PerfilN=AstraMpr::Plano(Dim,j).N;
        Q.Areas.SetNumZeroed(Q.PerfilN);Q.PerfilMax=0;
        if(!AstraMpr::Perfil(Dim,Mascara,j,Q.Areas.GetData(),size_t(Q.PerfilN)))return false;
        for(int h:Q.Areas)Q.PerfilMax=FMath::Max(Q.PerfilMax,h);
        Q.Fila=Q.Ajuste=-1;
    }
    Lecciones={TEXT("kidney_right"),TEXT("lung_upper_lobe_right"),TEXT("heart"),TEXT("vertebrae_T8"),TEXT("brain")};
    Eleccion=Lecciones.IndexOfByKey(Id);
    Plano=S.Plano;
    Enfocar(true);
    Imagenes(S);
    return true;
}
void FAstraTriplano::Enfocar(bool Reinicio){
    if(Reinicio){
        Punto=Inicio;
        Giro=Elevacion=0.;EscalaMalla=1.;
        Marca[0]=Marca[1]=FP{-1,-1,-1};
        Recortada=true;
    }
    const FP D=Mascara.Tam;
    double Limite=FMath::Max3(double(D.X),double(D.Y),double(D.Z));
    AstraMprUI::Zoom(*this,FMath::Clamp(.78*FMath::Min(Dim.X,Dim.Y)/FMath::Max(1.,Limite),1.25,6.));
    Reubicar(Punto,Plano);
}
void FAstraTriplano::Reubicar(FP L,int32 Eje){
    if(!AstraMpr::Valido(Dim,L)||Eje<0||Eje>2)return;
    if(Eje!=Plano){Giro=Elevacion=0.;}
    Punto=L;Plano=Eje;
    AstraMpr::Medir(Dim,Mascara,Punto,Medidas);
}
void FAstraTriplano::Imagenes(AstraDatos::FSerie& Vol){
    auto& T=Vol.Lista[Vol.Activo];
    bool Aire=Vol.Ventana==1||(Vol.Ventana==0&&T.Grupo==1);
    bool Hueso=Vol.Ventana==3||(Vol.Ventana==0&&T.Grupo==9);
    Amplitud=Aire?1500.:Hueso?1800.:390.;Nivel=Aire?-500.:Hueso?450.:45.;
    TieneHU=AstraMpr::ConservaHU(TCHAR_TO_UTF8(*Serie),Mascara,Punto)&&AstraMpr::HU(Vol.Voxel.GetData(),size_t(Vol.Voxel.Num()),Dim,Punto,Intensidad);
    for(int j=0;j<3;++j)Textura(Vol,j);
}

void FAstraTriplano::Textura(AstraDatos::FSerie& Vol,int32 Eje){
    auto& T=Hoja[Eje];
    const auto K=AstraMpr::Plano(Dim,Eje);
    const int Corte=AstraMpr::Proyectar(Dim,Eje,Punto).Corte;
    if(T.Fila==Corte&&T.Ajuste==Vol.Ventana&&T.Pintada==Vol.Mascara&&T.Foto.IsValid())return;
    const bool Nueva=!T.Foto.IsValid()||T.Foto->GetSizeX()!=K.W||T.Foto->GetSizeY()!=K.H;
    if(Nueva){
        T.Foto.Reset(UTexture2D::CreateTransient(K.W,K.H,PF_B8G8R8A8));
        if(!T.Foto.IsValid())return;
        T.Foto->SRGB=true; T.Foto->NeverStream=true;
        T.Foto->Filter=TextureFilter::TF_Nearest;
        T.Foto->AddressX=TA_Clamp;T.Foto->AddressY=TA_Clamp;
        T.Pincel.SetResourceObject(T.Foto.Get());T.Pincel.DrawAs=ESlateBrushDrawType::Image;
    }
    TArray<FColor> Pixels;Pixels.SetNumUninitialized(K.W*K.H);
    const bool Protegida=Serie==TEXT("s0187");
    const auto* HU=reinterpret_cast<const int16*>(Vol.Voxel.GetData());
    for(int f=0;f<K.H;++f)for(int c=0;c<K.W;++c){
        FP V=AstraMpr::Desproyectar(Dim,Eje,{c,f,Corte});
        const int Valor=HU[(V.X*Dim.Y+V.Y)*Dim.Z+V.Z];
        int g=FMath::Clamp(FMath::RoundToInt32(255.*((Valor-Nivel)/Amplitud+.5)),0,255);
        FColor Color(g,g,g);
        if(Protegida&&!AstraMpr::ConservaHU("s0187",Mascara,V))Color=FColor(5,13,20);
        else if(Vol.Mascara&&AstraMpr::Contiene(Mascara,V)){
            bool Borde=f==0||f==K.H-1||c==0||c==K.W-1;
            if(!Borde){
                for(const int d:{-1,1})
                    Borde|=!AstraMpr::Contiene(Mascara,AstraMpr::Desproyectar(Dim,Eje,{c+d,f,Corte}))
                         ||!AstraMpr::Contiene(Mascara,AstraMpr::Desproyectar(Dim,Eje,{c,f+d,Corte}));
            }
            Color=Borde?FColor(91,247,216):FColor(int(g*.80+6.),int(g*.80+48.),int(g*.80+37.));
        }
        Pixels[f*K.W+c]=Color;
    }
    auto& Bulk=T.Foto->GetPlatformData()->Mips[0].BulkData;
    void* Dest=Bulk.Lock(LOCK_READ_WRITE);
    FMemory::Memcpy(Dest,Pixels.GetData(),Pixels.Num()*sizeof(FColor));
    Bulk.Unlock();T.Foto->UpdateResource();
    T.Fila=Corte;T.Ajuste=Vol.Ventana;T.Pintada=Vol.Mascara;
}
bool FAstraTriplano::Mostrar(FAstraAtlas& A){
    if(A.Panel!=TEXT("tc")||A.MesaRA||A.Vista)return false;
    if(A.Taller)AstraTaller::Cerrar(A);
    auto Nuevo=MakeShared<FAstraTriplano>();
    if(!Nuevo->Cargar(A))return false;
    if(A.Cruce)A.Cruce->PararVoz();
    A.Cruce=Nuevo;A.Arrastre=false;
    return true;
}
void FAstraTriplano::Cerrar(FAstraAtlas& A){
    auto D=A.Cruce;
    if(!D)return;
    D->PararVoz();
    if(A.TC.Lista.IsValidIndex(A.TC.Activo)&&A.TC.Lista[A.TC.Activo].Id==D->Id){
        A.TC.Plano=D->Plano;A.TC.Pos=AstraMpr::Proyectar(D->Dim,D->Plano,D->Punto).Corte;
        A.TC.Actualizar();
    }
    A.Cruce.Reset();A.Arrastre=false;A.DistActual=0.;
}
bool FAstraTriplano::Comando(FAstraAtlas& A,const FString& Consulta){
    FString Clave=Consulta;
    if(!(Clave.RemoveFromStart(TEXT("tres planos"))||Clave.RemoveFromStart(TEXT("3 planos"))||Clave.RemoveFromStart(TEXT("mpr"))))return false;
    Clave=Clave.TrimStartAndEnd();
    static const TMap<FString,FString> Destinos={
        {TEXT(""),TEXT("kidney_right")},{TEXT("rinon"),TEXT("kidney_right")},{TEXT("rinon derecho"),TEXT("kidney_right")},
        {TEXT("rinon izquierdo"),TEXT("kidney_left")},{TEXT("pulmon"),TEXT("lung_upper_lobe_right")},{TEXT("corazon"),TEXT("heart")},
        {TEXT("vertebra"),TEXT("vertebrae_T8")},{TEXT("t8"),TEXT("vertebrae_T8")},{TEXT("encefalo"),TEXT("brain")},
        {TEXT("cerebro"),TEXT("brain")},{TEXT("higado"),TEXT("liver")},{TEXT("pancreas"),TEXT("pancreas")},
        {TEXT("estomago"),TEXT("stomach")},{TEXT("aorta"),TEXT("aorta")},{TEXT("bazo"),TEXT("spleen")}};
    FString ClaveID=Destinos.Contains(Clave)?Destinos[Clave]:Clave;
    if(!A.TC.PorId.Contains(ClaveID))return false;
    const bool Inicio=!A.InicioListo;
    if(Inicio)A.Ver(0);
    if(A.Panel==TEXT("buscar")){A.Consulta.Reset();A.Tocar(TEXT("atras"));}
    if(A.Panel!=TEXT("tc"))A.Tocar(TEXT("tc"));
    A.TC.Eligir(A.TC.PorId.FindRef(ClaveID));A.InicioTC=FMath::Max(0,A.TC.Activo-4);
    return Mostrar(A);
}
bool FAstraTriplano::Orden(FAstraAtlas& A,const FString& Codigo,double Fraccion){
    if(Codigo==TEXT("mpr.abrir"))return Mostrar(A);
    auto D=A.Cruce;
    if(!D)return false;
    if(Codigo==TEXT("atras")||Codigo==TEXT("tc")||Codigo==TEXT("mpr.volver")){Cerrar(A);return true;}
    if(!Codigo.StartsWith(TEXT("mpr."))){Cerrar(A);return false;}
    if(Codigo==TEXT("mpr.voz")){Hablar(A);return true;}
    if(Codigo==TEXT("mpr.curso")){D->Leer=!D->Leer;return true;}
    if(Codigo.StartsWith(TEXT("mpr.guia."))){D->ActivarVoz(A,FCString::Atoi(*Codigo.Mid(9)));return true;}
    if(Codigo==TEXT("mpr.pausa")){D->Saltar(A,0);return true;}
    if(Codigo==TEXT("mpr.antes")||Codigo==TEXT("mpr.despues")){D->Saltar(A,Codigo==TEXT("mpr.antes")?-1:1);return true;}
    if(Codigo==TEXT("mpr.detener")){D->PararVoz();D->Leer=false;return true;}
    if(Codigo==TEXT("mpr.girar")||Codigo==TEXT("mpr.tocar"))return true;
    if(D->Curso)D->PararVoz();
    auto& S=A.TC;
    int H=D->Plano;
    if(Codigo==TEXT("mpr.foco"))D->Enfocar(true);
    if(Codigo==TEXT("mpr.encajar"))AstraMprUI::Zoom(*D,1.);
    if(Codigo==TEXT("mpr.centrar"))AstraMprUI::Zoom(*D,FMath::Max(1.5,D->Aumento));
    if(Codigo==TEXT("mpr.mas")||Codigo==TEXT("mpr.menos"))
        AstraMprUI::Zoom(*D,D->Aumento*(Codigo==TEXT("mpr.mas")?1.42:1/1.42));
    if(Codigo==TEXT("mpr.etiqueta"))S.Mascara=!S.Mascara;
    if(Codigo==TEXT("mpr.partir"))D->Recortada=!D->Recortada;
    if(Codigo==TEXT("mpr.reglaa")||Codigo==TEXT("mpr.reglab"))D->Marca[Codigo==TEXT("mpr.reglaa")?0:1]=D->Punto;
    if(Codigo==TEXT("mpr.borrar"))D->Marca[0]=D->Marca[1]=FP{-1,-1,-1};
    if(Codigo==TEXT("mpr.ira")||Codigo==TEXT("mpr.irb")){
        auto Q=D->Marca[Codigo==TEXT("mpr.ira")?0:1];
        if(AstraMpr::Valido(D->Dim,Q)){D->Reubicar(Q,H);if(!D->Completo)D->Centro=Q;}
    }
    if(Codigo.StartsWith(TEXT("mpr.ventana.")))S.Ventana=FMath::Clamp(FCString::Atoi(*Codigo.Right(1)),0,3);
    if(Codigo.StartsWith(TEXT("mpr.plano.")))D->Reubicar(D->Punto,FCString::Atoi(*Codigo.Right(1)));
    if(Codigo==TEXT("mpr.paso-")||Codigo==TEXT("mpr.paso+"))AstraMprUI::Paso(*D,H,Codigo==TEXT("mpr.paso-")?-1:1,true);
    if(Codigo==TEXT("mpr.perfil"))AstraMprUI::Paso(*D,H,FMath::RoundToInt32(Fraccion*(D->Hoja[H].PerfilN-1)),false);
    if(Codigo.StartsWith(TEXT("mpr.barra."))){
        int J=FMath::Clamp(FCString::Atoi(*Codigo.Right(1)),0,2);
        AstraMprUI::Paso(*D,J,FMath::RoundToInt32(Fraccion*(D->Hoja[J].PerfilN-1)),false);
    }
    return true;
}
bool FAstraTriplano::Tecla(FAstraAtlas& A,FKey K){
    if(K==EKeys::U&&A.Panel==TEXT("tc")&&!A.MesaRA){if(A.Cruce)Cerrar(A);else Mostrar(A);return true;}
    if(!A.Cruce)return false;
    if(K==EKeys::Escape||K==EKeys::T){Cerrar(A);return true;}
    if(K==EKeys::One||K==EKeys::Two||K==EKeys::Three)
        A.Tocar(K==EKeys::One?TEXT("mpr.plano.0"):K==EKeys::Two?TEXT("mpr.plano.1"):TEXT("mpr.plano.2"));
    if(K==EKeys::Home)A.Tocar(TEXT("mpr.foco"));
    if(K==EKeys::A)A.Tocar(TEXT("mpr.reglaa"));
    if(K==EKeys::B)A.Tocar(TEXT("mpr.reglab"));
    if(K==EKeys::Delete)A.Tocar(TEXT("mpr.borrar"));
    if(K==EKeys::M)A.Tocar(TEXT("mpr.etiqueta"));
    if(K==EKeys::SpaceBar&&A.Cruce->Curso)A.Tocar(TEXT("mpr.pausa"));
    if(K==EKeys::Left||K==EKeys::Right)
        A.Tocar(A.Cruce->Curso?(K==EKeys::Left?TEXT("mpr.antes"):TEXT("mpr.despues")):(K==EKeys::Left?TEXT("mpr.paso-"):TEXT("mpr.paso+")));
    return true;
}
int32 FAstraTriplano::PlanoBajo(const FAstraAtlas& A,FVector2D M,bool Barras){
    if(A.Cruce)for(int j=0;j<3;j++)if((Barras?A.Cruce->Hoja[j].Rango:A.Cruce->Hoja[j].Recuadro).Contiene(M))return j;
    return -1;
}
bool FAstraTriplano::Seleccionar(FAstraAtlas& A,FVector2D M,FString& Accion){
    if(!A.Cruce)return false;
    if(A.Cruce->Modelo.Contiene(M)){Accion=TEXT("mpr.girar");return true;}
    const int32 j=PlanoBajo(A,M);
    if(j<0)return false;
    Accion=TEXT("mpr.punto.")+FString::FromInt(j);
    return Mover(A,M,FVector2D::ZeroVector,Accion);
}
bool FAstraTriplano::Mover(FAstraAtlas& A,FVector2D M,FVector2D Delta,const FString& Accion){
    auto D=A.Cruce;if(!D)return false;
    if(Accion==TEXT("mpr.girar")){
        D->Giro=FMath::UnwindDegrees(D->Giro+Delta.X*.36);
        D->Elevacion=FMath::Clamp(D->Elevacion+Delta.Y*.3,-80.,80.);
    }
    if(Accion.StartsWith(TEXT("mpr.punto."))){
        int j=FMath::Clamp(FCString::Atoi(*Accion.Right(1)),0,2);
        auto& R=D->Hoja[j];
        if(!R.Recuadro.Contiene(M))return true;
        auto PlanoR=AstraMpr::Plano(D->Dim,j);
        double C=(M.X-R.X)/R.L, F=(M.Y-R.Y)/R.L;
        if(C<0.||C>=PlanoR.W||F<0.||F>=PlanoR.H)return true;
        if(D->Curso)D->PararVoz();
        auto Q=AstraMpr::Proyectar(D->Dim,j,D->Punto);
        Q.Col=AstraMprUI::Lectura(C,PlanoR.W);Q.Fila=AstraMprUI::Lectura(F,PlanoR.H);
        D->Reubicar(AstraMpr::Desproyectar(D->Dim,j,Q),j);
        if(!D->Completo){
            for(int i=0;i<3;++i)if(i!=j){
                auto& H=D->Hoja[i];auto S=AstraMpr::Proyectar(D->Dim,i,D->Punto);
                if(!H.Recuadro.Contiene(H.Centro(S.Col,S.Fila))){
                    auto Dest=AstraMpr::Proyectar(D->Dim,j,D->Centro);
                    Dest.Corte=Q.Corte;
                    D->Centro=AstraMpr::Desproyectar(D->Dim,j,Dest);
                }
            }
        }
    }
    if(Accion==TEXT("mpr.perfil")||Accion.StartsWith(TEXT("mpr.barra."))){
        auto& Q=Accion==TEXT("mpr.perfil")?D->Barras:D->Hoja[FMath::Clamp(FCString::Atoi(*Accion.Right(1)),0,2)].Rango;
        A.Tocar(Accion,FMath::Clamp((M.X-Q.X)/FMath::Max(1.,Q.W),0.,1.));
    }
    return true;
}
bool FAstraTriplano::Rueda(FAstraAtlas& A,FVector2D M,double Signo,bool Zoom){
    auto D=A.Cruce;if(!D)return false;
    const int j=PlanoBajo(A,M);
    if(D->Modelo.Contiene(M)){
        D->EscalaMalla=FMath::Clamp(D->EscalaMalla*(Signo>0.?1.2:1./1.2),.45,3.);
    }else if(j>=0){
        if(D->Curso)D->PararVoz();
        if(Zoom){
            FString Campo;
            Seleccionar(A,M,Campo);
            AstraMprUI::Zoom(*D,D->Aumento*(Signo>0.?1.22:1./1.22));
        }else AstraMprUI::Paso(*D,j,Signo>0.?1:-1,true);
    }
    return true;
}