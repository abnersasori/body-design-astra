#include "AstraHematologia.h"
#include "Camera/CameraComponent.h"

void AstraViaMusculo(FAstraDibujo& E,double Nivel,bool Seguir);

double FAstraHematologia::Numero(const J& O,const TCHAR* Nombre,double Def){
    double V0=Def;if(O)O->TryGetNumberField(Nombre,V0);return V0;
}
bool FAstraHematologia::Leer(L& Guia,const J& Datos){
    using namespace AstraDatos;
    if(!Datos||!Datos->HasField(TEXT("claves"))||!Datos->HasField(TEXT("pruebas")))return false;
    Pruebas=Datos->GetObjectField(TEXT("pruebas"));
    const auto& Claves=Datos->GetArrayField(TEXT("claves"));
    if(!Pruebas||Claves.Num()!=Guia.Fuentes.Num())return false;
    for(int i=0;i<Claves.Num();i++)Fuentes.Add(Claves[i]->AsString(),i);
    Fases.Reset();
    bool Foco=false;
    T5=-1.;
    for(int i=0;i<Guia.Etapas.Num();i++){
        auto& M=Guia.Etapas[i];const auto& O=M.Datos;
        FFase V0;
        V0.Nivel=Numero(O,TEXT("nivel"));V0.Carga=Numero(O,TEXT("carga"));V0.Oclusion=Numero(O,TEXT("oclusion"));
        V0.Densidad=Numero(O,TEXT("densidad"));V0.Medir=int(Numero(O,TEXT("medir")));
        V0.Transito=Numero(O,TEXT("paso"),.35);V0.Demora=Numero(O,TEXT("demora"),.68);
        V0.Control=Cadena(O,TEXT("hb"))==TEXT("a");
        V0.Par=V0.Nivel>8.96&&V0.Nivel<10.7;
        V0.Imagen=Cadena(O,TEXT("imagen"));
        if(V0.Nivel<0.||V0.Nivel>11.01||V0.Carga<0.||V0.Carga>1.||V0.Oclusion<0.||V0.Oclusion>1.)return false;
        if(V0.Control&&V0.Nivel<10.99)return false;
        if(M.Id==TEXT("arribo")){T5=Guia.Inicio[i];Foco=true;}
        Fases.Add(MoveTemp(V0));
    }
    return Foco&&T5>0.&&Coordenadas();
}
bool FAstraHematologia::TresD(const L& Guia)const{
    if(Guia.Ajuste&&Libre&&F.Estudio>0)return false;
    return Guia.PasoActual().Modo==TEXT("viaje")||Guia.PasoActual().Modo==TEXT("medula");
}
void FAstraHematologia::Posicion(L& Guia){
    const int n=Guia.Frase;
    if(!Guia.Ajuste||n!=Anterior)Libre=false;
    Anterior=n;
    if(!Libre){
        F=Fases[n];
        const double Delta=Guia.T-Guia.Inicio[n];
        const double Dura=(n+1<Guia.Inicio.Num()?Guia.Inicio[n+1]:Guia.Total)-Guia.Inicio[n];
        const double DurMov=FMath::Max(.001,Numero(Guia.PasoActual().Datos,TEXT("via"),FMath::Min(Dura*.64,5.6)));
        const double U=FMath::SmoothStep(0.,1.,Delta/DurMov);
        if(n>0&&Guia.Etapas[n-1].Modo==Guia.PasoActual().Modo){
            FFase G=Fases[n-1];
            const bool Corte=Numero(Guia.PasoActual().Datos,TEXT("corte"))>0.;
            if(!Corte){
                F.Nivel=FMath::Lerp(G.Nivel,F.Nivel,U);
                F.Carga=FMath::Lerp(G.Carga,F.Carga,U);
                F.Oclusion=FMath::Lerp(G.Oclusion,F.Oclusion,U);
            }
        }
        if(Numero(Guia.PasoActual().Datos,TEXT("regla"))>1.)F.Transito=225.;
        Seg=Guia.T-T5;
        if(Seg>30.&&F.Nivel<6.15&&TresD(Guia)){
            int vuelta=INDEX_NONE,panorama=INDEX_NONE;
            for(int i=Guia.Etapas.Num()-1;i>=0;--i){
                if(Guia.Etapas[i].Id==TEXT("panorama"))panorama=i;
                if(Guia.Etapas[i].Id==TEXT("retorno")){vuelta=i;break;}
            }
            if(vuelta>=0&&n>=vuelta&&panorama>=vuelta)Seg=Guia.T-Guia.Inicio[panorama]+4.58;
        }
        Instante=Guia.Fase;
    }
    if(F.Nivel<10.96)F.Control=false;
    if(F.Nivel<9.95)F.Densidad=0.;
}
void FAstraHematologia::Componer(L& Guia,FAstraAtlas& A){
    Posicion(Guia);
    if(!A.Malla.IsValid())return;
    const bool Hace3D=TresD(Guia);
    A.Malla->SetVisibility(Hace3D);
    Guia.Notas.Reset();Guia.Medida=L::FMedida{};
    auto& E=A.E;
    E.Inicia();
    if(!Hace3D){A.Anatomia();Guia.Actualizada.Reset();return;}
    TGuardValue<double> TmpT(E.T,Seg);
    TGuardValue<FAstraFlujo> TmpF(E.Flujo,FAstraFlujo{});
    if(Guia.PasoActual().Id==TEXT("bazo")||Guia.PasoActual().Id==TEXT("defensas")){
        const double U=(Guia.PasoActual().Id==TEXT("bazo")?0.:.5)+.5*Guia.Fase;
        E.Anatomia({2055,1080,1353,1263,1311,1744},V(5.4,.3,30.4),41.);
        Guia.Vista.Centro=E.CentroCam;
        Guia.Vista.Ojo=V(-.57+.57*U,1.,.26-.4*U).GetSafeNormal();
        Guia.Vista.Arriba=V(0.,0.,1.);
        Guia.Vista.R=6.27;
        // Piezas 2055, 1080, 1744. Vértices 58754, 74456, 96263 de sus archivos GLB.
        Guia.Notas.Add({V(10.233781,1.019172,31.849766),TEXT("Bazo"),0xF6A58B,1});
        Guia.Notas.Add({V(4.579626,1.353767,29.73043),TEXT("Arteria esplénica"),0xFA8C7C,-1});
        Guia.Notas.Add({V(1.194272,2.077875,28.216699),TEXT("Vena esplénica"),0xA4B4FF,-1});
    }
    else if(Guia.PasoActual().Modo==TEXT("medula"))Medula(Guia,E);
    else if(F.Nivel<8.4){
        if(F.Nivel>1.28&&F.Nivel<2.04)AstraViaMusculo(E,F.Nivel,true);
        else AstraHematieVivo(E,FMath::Min(8.,F.Nivel),F.Carga,F.Oclusion,FMath::SmoothStep(8.,8.40,F.Nivel));
        for(const auto& Nota:E.Rotulos)Guia.Notas.Add({Nota.Ancla,Nota.Texto,Nota.Color,Nota.Lado});
        const FRotator Dir(-E.PitchCam,E.YawCam,0.);
        Guia.Vista.Ojo=-Dir.Vector();
        Guia.Vista.Arriba=FRotationMatrix(Dir).GetScaledAxis(EAxis::Z);
        Guia.Vista.R=E.DistanciaCam*(6.31/42.);
        Guia.Vista.Centro=E.CentroCam;
    }
    if(F.Nivel>8.)Cristal(Guia,E);
    A.Anatomia();
    for(int j=0;j<2;j++)E.Piel[j].Subir(A.Malla.Get(),j);
    if(!Guia.Manual&&F.Nivel>8.28&&F.Nivel<10.03){
        const double C=FMath::SmoothStep(8.28,8.47,F.Nivel)*(1.-FMath::SmoothStep(9.5,10.03,F.Nivel));
        Guia.Vista.Ojo=Guia.Vista.Ojo.RotateAngleAxis(C*4.*FMath::Sin(Guia.T*.37),Guia.Vista.Arriba);
    }
    Guia.Camara(A);
}
int FAstraHematologia::Referencia(const L& Guia)const{
    if(!Libre)return Guia.PasoActual().Ref;
    if(F.Estudio>0)return Fuentes.FindRef(TEXT("tabla"));
    FString Clave;
    if(TresD(Guia)){
        if(F.Nivel>=8.)Clave=F.Control?TEXT("2dn2"):F.Densidad>0.?TEXT("mapa"):TEXT("2hbs");
        else if(F.Nivel>6.4)Clave=TEXT("fibra");
        else if(F.Nivel>5.15)Clave=TEXT("endotelio");
        else Clave=TEXT("soleo");
    }else if(Guia.PasoActual().Modo==TEXT("tiempo"))Clave=TEXT("demora");
    if(const auto* V0=Fuentes.Find(Clave))return *V0;
    return Guia.PasoActual().Ref;
}
FString FAstraHematologia::Explicar(const L& Guia)const{
    if(!Libre)return Guia.Frases[Guia.Frase];
    if(F.Estudio>0)return NotaEnsayo();
    if(TresD(Guia)){
        if(F.Nivel>9.96){
            if(F.Densidad>0.)return FString(F.Control?TEXT("2DN2. "):TEXT("2HBS. "))+TEXT("El contorno azul pasa por puntos con la misma densidad. Cambiar el umbral conserva la posición de todos los átomos.");
            if(F.Control)return TEXT("Estructura 2DN2. El glutamato de la cadena D se ve en el mismo marco local que la valina de la cadena H de 2HBS. Son dos cristales distintos.");
            if(F.Nivel>10.64)return TEXT("Estructura 2HBS. La valina ocupa el sexto lugar de la cadena beta madura. Su extremo lateral presenta dos grupos metilo.");
            if(Pares.Contains(F.Medir))return TEXT("En 2HBS, dos átomos de carbono de moléculas vecinas están a ")+L::Num(Pares.FindChecked(F.Medir).Ang,2)+TEXT(" Å. La línea punteada es una regla de distancia.");
            return TEXT("El sitio de contacto es un recorte de dos moléculas de hemoglobina S en el cristal. Los colores distinguen tres aminoácidos.");
        }
        if(F.Nivel>=8.)return TEXT("Deslizá hacia la derecha para seguir las cintas de las cadenas y encontrar la zona de contacto entre dos moléculas.");
        if(F.Nivel>=5.25)return TEXT("Las fibras y la obstrucción son ilustrativas. El tamaño, el número de moléculas y la velocidad cambian de escala para ver el mecanismo.");
        return TEXT("Ubicá el sóleo profundo en la pantorrilla izquierda. El vaso fino es una representación local dentro de la región seleccionada.");
    }
    if(Numero(Guia.PasoActual().Datos,TEXT("regla"))>1.)return TEXT("Con la calibración de este campo, ")+L::Num(F.Transito,0)+TEXT(" píxeles corresponden a ")+L::Num(F.Transito*5./167.,2)+TEXT(" µm en el plano de la muestra. Mové el extremo y compará ambas líneas.");
    if(Guia.PasoActual().Modo==TEXT("tiempo")){
        if(FMath::Abs(F.Transito-F.Demora)<.01)return TEXT("Ambos relojes llegan juntos en este ejemplo. La demora real varía de una célula a otra.");
        return F.Transito>F.Demora?TEXT("La célula permanece en la zona con poco oxígeno cuando comienza la formación de fibras. El ejemplo ilustra una posibilidad."):
            TEXT("La célula sale de la zona con poco oxígeno antes de que aparezcan fibras en este ejemplo.");
    }
    return Guia.Frases[Guia.Frase];
}


bool FAstraHematologia::Orden(L& Guia,FAstraAtlas& A,const FString& Codigo,double Frac){
    if(!Codigo.StartsWith(TEXT("hb."))&&!Codigo.StartsWith(TEXT("valor.hb.")))return false;
    FString Accion=Codigo.Mid(Codigo.StartsWith(TEXT("valor."))?9:3);
    if(Accion.StartsWith(TEXT("msh."))){
        if(A.Grabador||Guia.Ejercicio||(Guia.PasoActual().Modo!=TEXT("medula")&&Guia.PasoActual().Modo!=TEXT("ensayo")))return true;
        const int IndiceMSH=FCString::Atoi(*Accion.Mid(4));
        if(IndiceMSH<0||IndiceMSH>4)return true;
        Guia.Pausar(true);
        Guia.Ajuste=Libre=IndiceMSH>0;
        F.Estudio=IndiceMSH;
        Guia.Actualizada.Reset();
        Guia.Actualizar(A,0.);
        return true;
    }
    if(Accion==TEXT("esplenico")){
        if(const auto* Ind=A.Indice.Find(TEXT("v_linfa_filtrado"))){
            int i=*Ind;
            L::Cerrar(A,false);
            A.Ver(i,0.);
        }
        return true;
    }
    if(Accion.StartsWith(TEXT("salto."))){
        for(int i=0;i<Guia.Etapas.Num();i++)if(Guia.Etapas[i].Id==Accion.Mid(6)){
            Guia.Posicionar(A,Guia.Inicio[i]);
            break;
        }
        return true;
    }
    Guia.Pausar(true);Guia.Ajuste=Libre=true;
    double u=FMath::Clamp(Frac,0.,1.);
    if(Accion==TEXT("nivel")){
        const double NivelAntes=F.Nivel;
        F.Nivel=u*11.;
        F.Medir=0;F.Control=false;F.Densidad=0.;
        if(F.Nivel<5.6)Seg=(F.Nivel-5.)*8.333333;
        else if(NivelAntes<5.6)Seg=5.;
        // Una exploración continua conserva el giro y la escala elegidos. Centrar vuelve a la vista de referencia.
    }
    else if(Accion==TEXT("adhesion"))F.Oclusion=u;
    else if(Accion==TEXT("carga"))F.Carga=u;
    else if(Accion==TEXT("regla"))F.Transito=FMath::RoundToDouble(u*300.);
    else if(Accion==TEXT("transito"))F.Transito=.14+u*.72;
    else if(Accion==TEXT("demora"))F.Demora=.14+u*.72;
    else if(Accion==TEXT("mapa")){
        constexpr double Umbrales[]={0.,.7,1.,1.3,1.6,2.,2.5};
        F.Densidad=Umbrales[FMath::RoundToInt(6.*u)];
        if(F.Nivel<9.95)F.Nivel=10.;
        F.Medir=0;
    }
    else if(Accion==TEXT("glu")||Accion==TEXT("val")){
        F.Nivel=11.;F.Control=Accion==TEXT("glu");F.Medir=0;
    }
    else if(Accion==TEXT("85")||Accion==TEXT("88")||Accion==TEXT("contacto")){
        F.Nivel=10.;F.Control=false;F.Medir=FCString::Atoi(*Accion);F.Densidad=0.;
    }
    Guia.Actualizar(A,0.);
    return true;
}