#include "AstraRed.h"
#include "AstraOperacion.h"
#include "AstraProteinas.h"
#include "AstraTriplano.h"
#include "Circulacion.h"
#include "AstraPerspectiva.h"
#include "AstraRutas.h"
#include "AstraRealidad.h"
#include "AstraTaller.h"
#include "AstraAtlas.h"
#include "AstraSitio.h"
#include "AudioDevice.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformApplicationMisc.h"

bool AstraMotorMiosina(FAstraDibujo&);
bool AstraDianaCardio(FAstraDibujo&,const FString&,double);

void FAstraAtlas::Escenario(double Dt){
    AstraVital::FAjuste Entrada=Base;
    auto& C=A->Ci;
    const FString K=Manual?ClaveForzada:Cap().Caso;
    const double Curso=Manual?1.:FMath::SmoothStep(.08,.43,E.U);
    if(K==TEXT("bronquitis"))Entrada.radio=1.-.24*Curso;
    if(K==TEXT("hipoxia"))Entrada.difusion=1.-.50*Curso;
    if(K==TEXT("anemia"))Entrada.hb=15.-7.*Curso;
    if(K==TEXT("miopatia"))Entrada.oxidacion=1.-.58*Curso;
    if(K==TEXT("estenosis"))Entrada.estenosis=Curso;
    if(K==TEXT("bomba"))Entrada.bomba=Curso;
    if(K==TEXT("infarto"))Entrada.isquemia=Curso;
    if(K==TEXT("renal")){Entrada.nefropatia=Curso;Entrada.hb=15.-4.*Curso;}
    if(K==TEXT("glomerulo"))Entrada.glomerulo=Curso;
    if(K==TEXT("reseccion"))Entrada.reseccion=Curso;
    if(K==TEXT("diabetes"))Entrada.diabetes=Curso;
    if(K==TEXT("hipotiroidismo"))Entrada.tiroides=1.-.4*Curso;
    if(K==TEXT("linfedema"))Entrada.linfa=1.-.72*Curso;
    if(K==TEXT("hipogonadismo"))Entrada.gonada=1.-.6*Curso;
    if(!Manual&&Cap().Id==TEXT("k_bombeo"))Entrada.esfuerzo=1.+4.*FMath::SmoothStep(.43,.76,E.U);
    if(!Manual&&Cap().Id==TEXT("m_pierna"))Entrada.esfuerzo=1.+2.*FMath::SmoothStep(.62,.87,E.U);
    if(!Manual&&E.Id==TEXT("c_conjunto")){
        const double CursoActual=E.Frase+E.Fase;
        Entrada.esfuerzo=1.+2.25*FMath::SmoothStep(5.,5.85,CursoActual)*(1.-FMath::SmoothStep(7.72,8.37,CursoActual));
    }
    if(!Manual&&E.Id==TEXT("c_reserva")){
        const double CursoActual=E.Frase+E.Fase;
        Entrada.hb=15.-7.*FMath::SmoothStep(2.,2.75,CursoActual)*(1.-FMath::SmoothStep(4.,4.45,CursoActual));
        Entrada.bomba=.87*FMath::SmoothStep(5.,5.67,CursoActual)*(1.-FMath::SmoothStep(8.,8.49,CursoActual));
    }
    if(Entrada.isquemia>0.){
        if(FMath::Abs(C.grado-Entrada.isquemia)>.002||C.isq<=0)A->Infarto(Entrada.isquemia);
    }else if(C.isq>0)A->Infarto(0.);
    C.estA=1.+49.*Entrada.estenosis;
    C.fc=FMath::Clamp(PreFC+11.*(Entrada.esfuerzo-1.)+5.*(Sistema.salidas.siguiente.datos.tono-1.),45.,150.);
    const AstraVital::FEntradaHemodinamica Nativa{
        C.ult.gc>0?C.ult.gc:5.,C.ult.pm>0?C.ult.pm:91.5,60./FMath::Max(.3,C.T)};
    Deuda+=FMath::Min(Dt,.20);
    if(!Sistema.ahora.paso)Sistema.Paso(.01,Entrada,Nativa);
    while(Deuda>=.01){Sistema.Paso(.01,Entrada,Nativa);Deuda-=.01;}
    const auto& R=Sistema.salidas;auto& F=E.Flujo;
    const auto& P=R.pulmon.datos;const auto& Ren=R.rinon.datos;
    const auto& Sang=R.sangre.datos;const auto& T=R.tejidos.datos;
    F.Radio=Entrada.radio;F.Esfuerzo=Entrada.esfuerzo;F.Frecuencia=R.corazon.datos.lpm;
    F.Volumen=P.volumen;F.Caudal=P.flujo;F.PAO2=P.PAO2;F.SaO2=P.Sat;F.CaO2=Sang.arterial;
    F.Gasto=R.corazon.datos.gasto;F.DO2=Sang.entrega;F.VO2=T.consumo;F.SvO2=T.satVenosa;
    PasoSangre+=FMath::Min(.2,Dt)*F.Gasto/5.;
    F.VO2Musculo=T.musculo.consumo;F.OfertaMusculo=T.musculo.oferta;F.FraccionATP=T.suministroATP;
    F.Latido=FMath::Clamp(C.t/FMath::Max(C.T,.01),0.,1.);F.Estimulo=R.siguiente.datos.estimulo;
    F.Calcio=C.Mi.mCa;F.Pvi=C.Plv;F.Pai=C.Pla;F.Pao=C.P[0];F.Vvi=C.V;F.Pvd=C.Pvd;F.Pad=C.Pra;F.Pap=C.Ppa;
    F.Qmi=C.Qm;F.Qao=C.Qa;
    F.Isquemia=Entrada.isquemia;F.FallaBomba=Entrada.bomba;F.Estenosis=Entrada.estenosis;
    F.CapacidadOxidativa=Entrada.oxidacion;F.Hb=Sang.hb;
    F.Filtrado=Ren.filtrado;F.PerfusionRenal=Ren.sangre;F.Diuresis=Ren.orina;F.NaFiltrado=Ren.sodio;
    F.VO2Renal=Ren.consumo;F.O2Renal=Ren.aporte;F.Ventilacion=P.VA;F.PCO2=P.PCO2;
    F.PH=Ren.ph;F.DanioRenal=Entrada.nefropatia;
    F.PerfusionDigestiva=T.higadoDigestivo.mlMin;F.OfertaDigestiva=T.higadoDigestivo.oferta;
    F.VO2Digestivo=T.higadoDigestivo.consumo;F.OfertaCerebro=T.cerebro.oferta;F.VO2Cerebro=T.cerebro.consumo;
    auto& H=R.endocrino.datos;F.Insulina=H.insulina;F.Glicemia=H.glucosa;F.Tiroidea=H.tiroides;
    F.Linfa=H.linfa;F.Gonadal=H.gonada;
    if(Dt>0&&(Traza.Num()==0||Sistema.ahora.s-Traza.Last().Key>.049)){
        Traza.Emplace(float(Sistema.ahora.s),float(P.flujo));
        if(Traza.Num()>160)Traza.RemoveAt(0,Traza.Num()-160,EAllowShrinking::No);
    }
}
int32 AstraAtenuada(const FAstraAtlas& A);
void FAstraAtlas::Anatomia(){
    A->Modo=E.ModoCam;
    if(UltimaCapa==E.Organos)return;
    UltimaCapa=E.Organos;
    TArray<FColor> Col;Col.Init(FColor(0,0,0,255),A->Org.Num());
    for(int32 Id:E.Organos)if(Col.IsValidIndex(Id))Col[Id]=FColor(255,0,0,255);
    if(Panel==TEXT("piezas")){
        for(int32 i=0;i<E.Organos.Num();++i){
            int32 K=E.Organos[i];if(Col.IsValidIndex(K))Col[K].B=i>0?89:9;
        }
    }
    const int32 Transparente=AstraAtenuada(*this);
    if(Col.IsValidIndex(Transparente)){
        Col[Transparente]=FColor(0,54,4,255);
        for(int32 K:E.Organos)if(K!=Transparente&&Col.IsValidIndex(K))Col[K].B=153;
    }
    A->CapaAstra(MoveTemp(Col));
    static int32 Off[]={0,432,722,1356,1759,1903,2182,2224,2230,2247,2248};
    for(int32 i=0;i<10;i++)if(S[i].IsValid()){
        bool VerCapa=false;
        for(int32 K:E.Organos)if(K>=Off[i]&&K<Off[i+1]){VerCapa=true;break;}
        S[i]->SetVisibility(VerCapa);
        if(G[i].IsValid())G[i]->SetVisibility(Transparente>=Off[i]&&Transparente<Off[i+1]);
    }
}
void AstraAnclasTorax(FAstraDibujo& E,const FVector& P,const FRotationMatrix& M,double Fov,double Aspecto);
void FAstraAtlas::Proyectar(double Dt){
    if(!Cam.IsValid())return;
    int32 W=0,H=0;
    if(auto* PC=A->GetWorld()->GetFirstPlayerController())PC->GetViewportSize(W,H);
    if(W<=0||H<=0)return;
    double Factor=FMath::Min(W/1480.,H/900.);
    Ancho=W/Factor;Alto=H/Factor;Columna=VistaLimpia?0.:282.;
    if(Cruce&&Panel==TEXT("tc")){Cruce->Proyectar(*this);return;}
    const bool Dual=Panel==TEXT("tc");
    const bool Cat=Panel==TEXT("piezas");
    const bool SitioVisible=Panel==TEXT("lupa_molecula");
    const double Izq=SitioVisible?AstraSitio::Margen:Cat?354.:(Dual?312.:Columna);
    const bool Farm=Cap().Seccion==TEXT("farmacologia")&&VerCapas;
    const double Derecha=SitioVisible?AstraSitio::Franja(Ancho):Cat?FMath::Clamp(Ancho*.30,405.,505.):(Dual?(Ancho-Izq)*.48:Farm?(Ancho-Izq)*.427:0.);
    const double AnchoUtil=Ancho-Izq-Derecha;
    const double Margen=VistaLimpia?100.:310.;
    const double Valor=FMath::Max(Ancho/AnchoUtil*.765,Ancho/(Alto-Margen)*.358);
    double D=SitioVisible?E.DistanciaCam:E.DistanciaCam*Valor/Zoom;
    double Movimiento=E.Organos.Num()||FMath::Abs(E.PitchCam)>0.?0.:1.;
    const double Destino=SitioVisible?E.YawCam:E.YawCam+Giro+Movimiento*1.3*FMath::Sin(.13*Tiempo);
    const double Picado=FMath::Clamp(E.PitchCam+(SitioVisible?0.:Elevacion),-87.,87.);
    if(DistActual<=0||Dt<=0||Grabador){
        CentroActual=E.CentroCam;DistActual=D;YawActual=Destino;PitchActual=Picado;
    }else{
        double L=1.-FMath::Exp(-10.*Dt);
        CentroActual=FMath::Lerp(CentroActual,E.CentroCam,L);DistActual=FMath::Lerp(DistActual,D,L);
        YawActual+=FMath::FindDeltaAngleDegrees(YawActual,Destino)*L;
        PitchActual=FMath::Lerp(PitchActual,Picado,L);
    }
    const FRotator R(-PitchActual,YawActual,0.);
    const FRotationMatrix M(R);
    const double Escala=DistActual*2*FMath::Tan(FMath::DegreesToRadians(Cam->GetCameraComponent()->FieldOfView*.5))/Ancho;
    FVector P=CentroActual-R.Vector()*DistActual-M.GetScaledAxis(EAxis::Y)*((Izq-Derecha)*.5*Escala)-M.GetScaledAxis(EAxis::Z)*((VistaLimpia?18.:26.)*Escala);
#if !UE_BUILD_SHIPPING
    if(Grabador&&Cap().Seccion==TEXT("cine")){
        P-=M.GetScaledAxis(EAxis::Y)*(.207*Ancho*Escala);
        P-=M.GetScaledAxis(EAxis::Z)*(22.*Escala);
    }
#endif
    if(E.Id==TEXT("p_pleura")&&Panel!=TEXT("piezas")&&!Dual){
        P-=M.GetScaledAxis(EAxis::Y)*(.19*AnchoUtil*Escala);
        P-=M.GetScaledAxis(EAxis::Z)*(12.*Escala);
    }
    Cam->SetActorLocationAndRotation(P,R);
    if(Cap().Seccion==TEXT("cirugia")&&E.Id!=TEXT("p_hilio")&&Panel.IsEmpty())
        AstraAnclasTorax(E,P,M,Cam->GetCameraComponent()->FieldOfView,Alto/Ancho);
}
void AstraFuerzaCalor(FAstraEscena& E);
void AstraTubulos(FAstraEscena& E);
void AstraConsecuencias(FAstraEscena& E);
void AstraPleura3D(FAstraAtlas& A);
FString AstraLaminaVisceral(const FAstraEscena& E);
void AstraEvidenciaVisceral(FAstraEscena& E);
#if !UE_BUILD_SHIPPING
void AstraObjetoCine(FAstraAtlas& A);
#endif
void AstraRotacion(FAstraAtlas& A);
void AstraFibrina(FAstraAtlas& A);
void AstraGastrico(FAstraAtlas& A);
void FAstraAtlas::Dibujar(){
    // En la lección complementaria se conserva la escala del órgano y su estado alterado.
    // La demostración es de mecanismo. No se introduce un efecto terapéutico cuantitativo
    // supuesto en el simulador por el mero hecho de abrir una ficha de tratamiento.
    const bool Fx=E.Id.StartsWith(TEXT("fx_"));
    const FString CodigoPrevio=E.Id;const double t=E.T,u=E.U,ff=E.Fase;const int32 j=E.Frase;
    const int etapa=Cap().Etapa.IsValidIndex(j)?Cap().Etapa[j]:0;
    double fTrat=0.;bool DianaActiva=false;
    if(Fx){
        E.Id=CodigoPrevio.Mid(3);
        if(auto* clave=Indice.Find(E.Id)){
            const auto& Modelo=Capitulos[*clave];
            int32 ini=Cap().Etapa.Find(etapa),fin=Cap().Etapa.Find(etapa+1);
            if(ini<0)ini=0;
            const double fi=fin<0?Cap().Duracion:Cap().Inicio[fin];
            fTrat=FMath::Clamp((t-Cap().Inicio[ini])/FMath::Max(.05,fi-Cap().Inicio[ini]),0.,1.);
            double fase=FMath::Clamp(.083+.788*u+.075*FMath::Sin(u*UE_DOUBLE_PI),0.,.983);
            if(E.Id==TEXT("v_digestivo_reflujo")){
                static const double Itin[]={.04,1.,4.,8.,8.68,9.93};
                double q=FMath::Lerp(Itin[etapa],Itin[etapa+1],fTrat);
                int32 pos=FMath::Clamp(int32(q),0,Modelo.Inicio.Num()-1);
                fase=FMath::Lerp(Modelo.Inicio[pos],Modelo.Inicio.IsValidIndex(pos+1)?Modelo.Inicio[pos+1]:Modelo.Duracion,q-pos)/Modelo.Duracion;
            }
            E.U=fase;E.T=fase*Modelo.Duracion;
            E.Frase=0;while(Modelo.Inicio.IsValidIndex(E.Frase+1)&&E.T>=Modelo.Inicio[E.Frase+1])E.Frase++;
            const double t0=Modelo.Inicio[E.Frase],t1=Modelo.Inicio.IsValidIndex(E.Frase+1)?Modelo.Inicio[E.Frase+1]:Modelo.Duracion;
            E.Fase=FMath::Clamp((E.T-t0)/FMath::Max(.01,t1-t0),0.,1.);
        }
    }
    E.Inicia();
#if !UE_BUILD_SHIPPING
    if(Grabador&&Cap().Seccion==TEXT("cine"))AstraObjetoCine(*this);else
#endif
    if(Panel==TEXT("piezas"))Pieza3D();
    else if(Panel==TEXT("tc"))BibliotecaTC();
    else if(Panel==TEXT("lupa_molecula")&&AstraSitio::Escena(*this)){DianaActiva=true;}
    else if(Fx&&etapa==2&&AstraDianaCardio(E,E.Id,fTrat)){DianaActiva=true;}
    else if(Fx&&etapa==2&&AstraSitio::Escena(*this,fTrat)){DianaActiva=true;}
    else if(Fx&&E.Id.StartsWith(TEXT("p_")))Banco();
    else if(Mapa.Dibujar(*this)){}
    else if(E.Id==TEXT("k_sintasa"))AstraRotacion(*this);
    else if(E.Id==TEXT("c_fibrina"))AstraFibrina(*this);
    else if(E.Id==TEXT("v_digestivo_acido")||E.Id==TEXT("v_digestivo_reflujo")||E.Id==TEXT("v_digestivo_ph"))AstraGastrico(*this);
    else if(E.Id==TEXT("m_fdg"))E.Camara(FVector::ZeroVector,42.,-90.,0.);
    else if(E.Id==TEXT("r_glucosuria")||E.Id==TEXT("r_concentracion")||E.Id==TEXT("r_acidosis"))AstraTubulos(E);
    else if(E.Id==TEXT("m_distrofia")||E.Id==TEXT("n_piel_calor_extremo"))AstraFuerzaCalor(E);
    else if(E.Id==TEXT("c_regurgitacion")||E.Id==TEXT("v_digestivo_celiaquia")||E.Id==TEXT("v_linfa_asplenia"))AstraConsecuencias(E);
    else if(E.Id==TEXT("c_conjunto")||E.Id==TEXT("c_reserva"))Conjunto();
    else if(E.Id.StartsWith(TEXT("c_")))AstraCardio(E);
    else if(E.Id==TEXT("m_motor")&&AstraMotorMiosina(E)){}
    else if(E.Id.StartsWith(TEXT("m_")))AstraMusculo(E);
    else if(E.Id.StartsWith(TEXT("k_")))AstraKrebs(E);
    else if(E.Id.StartsWith(TEXT("r_")))Renal();

    else if(E.Id==TEXT("p_pleura"))AstraPleura3D(*this);
    else if(E.Id.StartsWith(TEXT("eco_")))Ecografia();
    else if(E.Id==TEXT("p_microtc")||(E.Id==TEXT("p_saco")&&E.Frase>=1&&E.Frase<=2))MicroTC();
    else if(E.Id.StartsWith(TEXT("rm_")))Resonancia();
    else if(E.Id.StartsWith(TEXT("n_")))AstraNeuro(E);


    else if(E.Id==TEXT("v_digestivo_mucosa")||E.Id==TEXT("v_linfa_filtrado")){
        CargarImagen(AstraLaminaVisceral(E));
        AstraEvidenciaVisceral(E);
    }
    else if(E.Id.StartsWith(TEXT("v_")))AstraVisceras(E);

    else if(Cap().Seccion==TEXT("cirugia"))Procedimiento();
    else if(Cap().Seccion==TEXT("historia")||Cap().Seccion==TEXT("analisis"))Banco();
    else Respiracion();
    if(Fx){
        E.Id=CodigoPrevio;E.T=t;E.U=u;E.Fase=ff;E.Frase=j;
        if(!DianaActiva&&!E.Organos.Num()&&!E.Id.EndsWith(TEXT("digestivo_reflujo"))){
            E.YawCam+=8.*FMath::Sin(2.*UE_DOUBLE_PI*u);E.PitchCam+=3.*FMath::Cos(2.*UE_DOUBLE_PI*u);
        }
    }
    Anatomia();
    for(int32 v=0;v<2;++v)E.Piel[v].Subir(Malla.Get(),v);
}
void FAstraAtlas::BibliotecaTC(){
    if(Cruce){Cruce->Reconstruir(*this);return;}
    if(!TC.Lista.IsValidIndex(TC.Activo))return;
    const auto& P=TC.Lista[TC.Activo];
    const double Medida=13./P.TamVista.GetMax();
    const double L=TC.Contexto?Medida*.78:Medida;
    TC.Dibujar(E,P.Id,P.CentroVista,FVector(L),0xD3826B);
    if(TC.Contexto){
        E.Capa=1;
        int32 Num=0;
        for(const auto& O:TC.Lista){
            if(O.Id==P.Id||P.Caso!=O.Caso)continue;
            if(FVector::Distance(O.Centro,P.CentroVista)>FMath::Max(90.,P.TamVista.GetMax()*.8))continue;
            if(O.Grupo!=P.Grupo&&Num>5)continue;
            TC.Dibujar(E,O.Id,P.CentroVista,FVector(L),0x7298A6);if(++Num>12)break;
        }
        E.Capa=0;
    }
    if(VerCapas){
        const int32 J=TC.Eje();const int32 Dim=TC.Limite();
        double D=((TC.Pos-(Dim-1)*.5)*(J==0?-1.5:1.5)-P.CentroVista[J])*L;
        if(FMath::Abs(D)<9.){
            FVector Q(0.),R(7.2);Q[J]=D;R[J]=.02; E.Capa=1;E.Caja(Q,R,0x45EAD2);E.Capa=0;
        }
    }
    E.Camara(FVector::ZeroVector,44.,-60.,16.);
}
void FAstraAtlas::Paso(double Dt){
    if(!Grabador&&(FAstraCaminos::Activo(*this)||Evidencia))return;
    if(Proteinas&&!Grabador){Proteinas->Actualizar(*this,Dt);return;}
    if(Cruce)FAstraTriplano::Avanzar(*this,Dt);
    if(Vista&&!Grabador){Orientar(Dt);return;}
    if(Grabador){Ensayar(Dt);if(Proteinas)return;if(Vista){Orientar(0.);return;}}
    else if(Taller)AstraTaller::Paso(*this,Dt);
    if(FAstraOperacion::Activa(*this)){Operacion->Actualizar(*this,Dt);return;}
    if(SigueTaller)AstraRutas::EsFinal(*this);
    if(Salir)return;
    Frame++;
    if(Frame==2&&Pantalla)FSlateApplication::Get().SetKeyboardFocus(Pantalla,EFocusCause::SetDirectly);
    if(!Grabador && !Pausa && Panel.IsEmpty()){
        // El reloj de salida del mezclador avanza por muestras. Un cuadro largo de la GPU
        // no debe adelantar los rótulos respecto de las sílabas que todavía no se oyeron.
        double Avance=FMath::Min(.35,Dt);
        if(Sonido.IsValid()&&Sonido->IsPlaying()&&Onda.IsValid()){
            if(auto* Dispositivo=A->GetWorld()->GetAudioDeviceRaw()){
                double Marca=Dispositivo->GetInterpolatedAudioClock();
                if(RelojSonoro>=0.&&Marca>=RelojSonoro)Avance=FMath::Min(Marca-RelojSonoro,2.);
                RelojSonoro=Marca;
                const double Leido=(Audio.Num()-Onda->GetAvailableAudioByteCount())/44100.;
                if(Leido>Tiempo+Avance+.56)Avance=FMath::Max(Avance,Leido-.18-Tiempo);
                if(Tiempo+Avance>Leido+.38)Avance=FMath::Max(0.,Leido+.38-Tiempo);
            }
        }else RelojSonoro=-1.;
        Tiempo+=Avance;
        if(Tiempo>=Cap().Duracion){
            if(Auto&&AstraRutas::Paso(*this,1,true)){}
            else if(Auto&&Actual+1<Capitulos.Num())Ver(Actual+1);
            else {Tiempo=Cap().Duracion-.02;Pausa=true;PararVoz();}
        }
    }
    Alfa=FMath::Max(0.,Alfa-Dt);
    Mapa.Avanzar(*this,Dt);
    AstraSitio::Mover(*this,Dt);
    const FAstraTexto& C=Cap();E.Id=C.Id;E.T=Tiempo;E.U=FMath::Clamp(Tiempo/C.Duracion,0.,1.);
    E.Frase=0;
    for(int32 i=1;i<C.Inicio.Num()&&Tiempo>=C.Inicio[i];++i)E.Frase=i;
    const double A0=C.Inicio[E.Frase],A1=E.Frase+1<C.Inicio.Num()?C.Inicio[E.Frase+1]:C.Duracion;
    E.Fase=FMath::Clamp((Tiempo-A0)/(A1-A0),0.,1.);
    double D=Pausa?0.:Dt;
    const bool DetalleLatido=E.Id==TEXT("c_pulso")||E.Id==TEXT("c_mitral")||E.Id==TEXT("c_aorta")||E.Id==TEXT("c_calcio")||E.Id==TEXT("c_estenosis")||E.Id==TEXT("c_coronarias");
    Tasa=DetalleLatido?.20:1.;
    A->Rapidez=Pausa?0.:Tasa;
    Escenario(D);Dibujar();Proyectar(Dt);
    if(MesaRA)AstraRealidad::Actualizar(*this,Dt);
}

