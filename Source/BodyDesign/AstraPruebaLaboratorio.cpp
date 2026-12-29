#include "AstraProteinas.h"
#include "AstraBohr.h"
#include "AstraReto.h"
#include "AstraBicarbonato.h"
#include "AstraAntebrazo.h"
#include "AstraTriplano.h"
#include "AstraReferencias3D.h"
#include "AstraEvidencia.h"
#include "AstraTaller.h"

bool FAstraProteinas::Verificar(FAstraAtlas& A,TFunctionRef<void(bool,const FString&)> VerificaPaso){
    for(const TCHAR* Caso:{TEXT("estructura"),TEXT("bohr"),TEXT("colageno"),TEXT("bomba"),TEXT("bicarbonato"),TEXT("escucha"),TEXT("falciforme")}){
        auto D=MakeShared<FAstraProteinas>();
        const bool Ok=D->Cargar(Caso);
        VerificaPaso(Ok,FString(TEXT("Datos, voz sincronizada, fuentes y vistas de "))+Caso);if(!Ok)return false;
        bool Crono=true;
        for(int n=0;n<D->Etapas.Num();++n){
            const auto& R=D->Etapas[n];
            const double Dur=(n+1<D->Inicio.Num()?D->Inicio[n+1]:D->Total)-D->Inicio[n];
            if(Dur<2.||R.Etiqueta.IsEmpty()||!D->Enlaces[R.Ref].StartsWith(TEXT("https://")))Crono=false;
        }
        VerificaPaso(Crono&&A.Indice.Contains(D->Capitulo),FString(TEXT("Enlaces y duración de cada frase en "))+Caso);
        if(D->Curso==TEXT("estructura")){
            const auto& Sin=D->Estados.FindChecked(TEXT("desoxi"));const auto& Con=D->Estados.FindChecked(TEXT("oxi"));
            VerificaPaso(Sin.Hebras.Num()==4&&Con.Hebras.Num()==4&&Sin.Atomos.Num()==348&&Con.Atomos.Num()==356,TEXT("Dos tetrámeros de hemoglobina y sus átomos de detalle"));
        }
        if(D->Curso==TEXT("bohr")){
            VerificaPaso(FMath::Abs(AstraBohr::Saturacion(40.,7.24)-75.19)<.01&&FMath::Abs(AstraBohr::Saturacion(40.,7.04)-64.29)<.01,TEXT("Puntos de la curva de saturación"));
        }
        if(D->Curso==TEXT("bicarbonato")){
            VerificaPaso(FMath::Abs(AstraBicarbonato::PH(40.,24.)-7.40103)<.0001&&FMath::Abs(AstraBicarbonato::PH(50.,30.)-7.40103)<.0001,TEXT("Isolínea arterial 40/24 y 50/30"));
        }
        if(D->Curso==TEXT("escucha")){
            int N=0;bool Iguales=true;
            for(int i=0;i<D->Etapas.Num();++i){
                auto& V=D->Etapas[i];double desde=0.,fin=0.;
                if(!V.Datos->TryGetNumberField(TEXT("audioInicio"),desde)||!V.Datos->TryGetNumberField(TEXT("audioFin"),fin))continue;
                TArray<uint8> Raw;
                int Idx=2*FMath::RoundToInt32(desde*22050.);
                bool Copia=FFileHelper::LoadFileToArray(Raw,*AstraDatos::Ruta(TEXT("proteinas/")+V.Id+TEXT(".pcm")));
                if(!Copia||fin-desde<2.||Raw.Num()!=2*FMath::RoundToInt32((fin-desde)*22050.)||
                   Idx<0||Idx+Raw.Num()>D->PCM.Num()||FMemory::Memcmp(Raw.GetData(),D->PCM.GetData()+Idx,Raw.Num())!=0)Iguales=false;
                ++N;
            }
            VerificaPaso(N==6&&Iguales,TEXT("Seis escuchas sin cambios de muestras respecto del PCM segmentado"));
        }
    }
    return true;
}

// Capturar cada ejercicio en su vista auténtica, con su propia clave de guía.
// La tabla es una prueba con resultados esperados, independiente de lectura.json.
// Cotejo independiente del atlas. La guía se comprueba en marcha, ya pausada y sin voz activa.
bool AstraEnsayaCaminos(FAstraAtlas&,int32,TFunctionRef<void(bool,const FString&)>,TFunctionRef<void(const FString&)>);
static bool EnsayarEvidenciaClinica(FAstraAtlas& A,int F,TFunctionRef<void(bool,const FString&)> Valida,TFunctionRef<void(const FString&)> Foto){
    constexpr int Ventana=27;
    const int J=F/Ventana,Tramo=F%Ventana;
    static const TCHAR* const Ids[]={
        TEXT("p_virus"),
        TEXT("p_bronquio"),
        TEXT("p_clinica"),
        TEXT("p_edema"),
        TEXT("c_isquemia"),
        TEXT("c_embolia"),
        TEXT("c_estenosis"),
        TEXT("c_regurgitacion"),
        TEXT("c_congestion"),
        TEXT("c_bloqueo"),
        TEXT("m_distrofia"),
        TEXT("m_bomba"),
        TEXT("m_anemia"),
        TEXT("m_ictus"),
        TEXT("m_encefalo"),
        TEXT("m_miastenia"),
        TEXT("m_miopatia"),
        TEXT("k_deficit"),
        TEXT("k_bombeo"),
        TEXT("k_miopatia"),
        TEXT("r_proteina"),
        TEXT("r_perfusion"),
        TEXT("r_anemia"),
        TEXT("r_glucosuria"),
        TEXT("r_concentracion"),
        TEXT("r_acidosis"),
        TEXT("n_nervio_esclerosis"),
        TEXT("n_ojo_edema"),
        TEXT("n_hueso_osteoporosis"),
        TEXT("n_piel_calor_extremo"),
        TEXT("n_piel_quemadura"),
        TEXT("v_digestivo_reflujo"),
        TEXT("v_digestivo_celiaquia"),
        TEXT("v_digestivo_diabetes"),
        TEXT("v_endocrino_hipo"),
        TEXT("v_linfa_edema"),
        TEXT("v_linfa_asplenia"),
        TEXT("v_reproductor_hipo"),
        TEXT("v_reproductor_insuf"),
        TEXT("c_reserva")
    };
    if(J>=UE_ARRAY_COUNT(Ids))return AstraEnsayaCaminos(A,F-int(UE_ARRAY_COUNT(Ids))*Ventana,Valida,Foto);
    const FString Caso=Ids[J],Titulo=FString::Printf(TEXT("%02d_%s"),J+1,*Caso);
    auto Area=[&](const TCHAR* K)->const FAstraPick*{
        return A.Areas.FindByPredicate([&](const FAstraPick& R){return R.Codigo==K;});
    };
    auto Punto=[&](const TCHAR* K)->bool{
        if(const auto* z=Area(K)){
            auto u=z->Caja;
            return FAstraEvidencia::Pulsar(A,FVector2D((u.Left+u.Right)*.5,(u.Top+u.Bottom)*.5));
        }
        return false;
    };
    const bool Guia=(J%3)!=0,Sonaba=(J%3)==1;
    if(Tramo==0){
        A.Ver(A.Indice.FindRef(FString(TEXT("fx_"))+Caso),0.);
        if(!A.Pausa)A.CambiarPausa();
        A.Tocar(TEXT("aula.publicacion"));
        if(Guia) {
            AstraTaller::Iniciar(A,FString(TEXT("taller_estudio_"))+Caso,1);
            if(!Sonaba)AstraTaller::Tocar(A,TEXT("tutor.pausa"));
        }else A.Tocar(TEXT("publicacion.b"));
    }
    if(Tramo==4){
        Valida(Area(TEXT("evidencia.abrir"))&&A.Vinculo(TEXT("alteracion"))==Caso&&AstraTaller::EnMarcha(A)==Sonaba,TEXT("Acceso clínico desde el caso ")+Titulo);
        Foto(TEXT("est_")+Titulo);
    }
    if(Tramo==5){
        if(J%2==0)A.Tecla(EKeys::I);
        else Punto(TEXT("evidencia.abrir"));
    }
    if(Tramo==8){
        auto R=A.Evidencia;
        Valida(R&&R->Pagina==0&&R->Datos&&R->Continuar==Sonaba&&!AstraTaller::EnMarcha(A)&&
          R->Datos->GetStringField(TEXT("numero"))==FString::Printf(TEXT("%02d"),J+1)&&
          R->Datos->GetStringField(TEXT("url")).StartsWith(TEXT("https://"))&&
          Area(TEXT("evidencia.fuente"))&&Area(TEXT("evidencia.extra"))&&!Area(TEXT("publicacion.a")),TEXT("Lectura clínica, pausa y fuente ")+Titulo);
        Foto(TEXT("lee_")+Titulo);
    }
    if(Tramo==9)Punto(TEXT("evidencia.hoja1"));
    if(Tramo==12){
        Valida(A.Evidencia&&A.Evidencia->Pagina==1&&Area(TEXT("evidencia.volver"))&&!Area(TEXT("evidencia.danos")),TEXT("Cifras e incertidumbre ")+Titulo);
        Foto(TEXT("datos_")+Titulo);
    }
    if(Tramo==13)A.Tecla(EKeys::Right);
    if(Tramo==16){
        Valida(A.Evidencia&&A.Evidencia->Pagina==2&&Area(TEXT("evidencia.danos"))&&Area(TEXT("evidencia.metodo")),TEXT("Diccionario clínico ")+Titulo);
        if(!J)Foto(TEXT("glosario_clinico"));
    }
    if(Tramo==17)A.Tecla(EKeys::One);
    if(Tramo==20){
        if(J%2)A.Tecla(EKeys::Escape);
        else Punto(TEXT("evidencia.volver"));
    }
    if(Tramo==24){
        int32 n=0;auto donde=AstraTaller::Posicion(A,n);
        Valida(!A.Evidencia&&A.Panel==TEXT("aula.publicacion")&&AstraTaller::EnMarcha(A)==Sonaba&&
            (Guia?(donde==FString(TEXT("taller_estudio_"))+Caso&&n==1):A.PaginaRelacion==2)&&Area(TEXT("evidencia.abrir")),TEXT("Regreso al gráfico, respuesta y tiempo ")+Titulo);
    }
    return false;
}

static bool EnsayarLecturaCompleta(FAstraAtlas& A,int F,TFunctionRef<void(bool,const FString&)> Valida,TFunctionRef<void(const FString&)> Foto){
    struct FCaso{
        const TCHAR* Nombre;const TCHAR* Base;
        int Sala,Visita,Pregunta,Frase,Respuesta;
    };
    static const FCaso Casos[]={
        {TEXT("zona_pulmon"),TEXT("p_micro"),0,0,0,4,0},
        {TEXT("zona_bronquios"),TEXT("p_ramas"),0,1,0,3,2},
        {TEXT("zona_lobulo"),TEXT("p_cirugia"),0,2,0,4,1},
        {TEXT("zona_corazon"),TEXT("c_pulso"),0,3,0,3,1},
        {TEXT("zona_pulmonar"),TEXT("c_embolia"),0,4,0,3,0},
        {TEXT("zona_riego"),TEXT("c_arterias"),0,5,0,4,2},
        {TEXT("zona_musculo"),TEXT("m_paso"),0,6,0,4,0},
        {TEXT("zona_energia"),TEXT("k_sintasa"),0,7,0,4,0},
        {TEXT("zona_renal"),TEXT("r_barrera"),0,8,0,3,2},
        {TEXT("zona_encefalo"),TEXT("n_nervio_corteza"),0,9,0,3,1},
        {TEXT("zona_ojo"),TEXT("n_ojo_capas"),0,10,0,4,0},
        {TEXT("zona_cadera"),TEXT("n_hueso_cadera"),0,11,0,3,2},
        {TEXT("zona_piel"),TEXT("n_piel_barrera"),0,12,0,4,1},
        {TEXT("zona_linfa"),TEXT("v_linfa_flujo"),0,13,0,1,2},
        {TEXT("zona_bazo"),TEXT("v_linfa_bazo"),0,14,0,4,0},
        {TEXT("zona_estomago"),TEXT("v_digestivo_acido"),0,15,0,4,1},
        {TEXT("zona_intestino"),TEXT("v_digestivo_absorcion"),0,16,0,4,2},
        {TEXT("zona_pancreas"),TEXT("v_digestivo_pancreas"),0,17,0,3,2},
        {TEXT("zona_higado"),TEXT("m_hepatico"),0,18,0,2,0},
        {TEXT("zona_tiroides"),TEXT("v_endocrino_tiroides"),0,19,0,3,2},
        {TEXT("zona_testiculo"),TEXT("v_reproductor_testiculo"),0,20,0,3,1},
        {TEXT("zona_pelvis"),TEXT("v_reproductor_ovario"),0,21,0,4,1},
        {TEXT("zona_rana"),TEXT("p_rana"),0,22,0,4,0},
        {TEXT("ensayo_radio"),TEXT("p_bronquio"),1,0,0,6,2},
        {TEXT("ensayo_difusion"),TEXT("p_edema"),1,1,0,4,0},
        {TEXT("ensayo_hb"),TEXT("m_anemia"),1,2,0,6,2},
        {TEXT("ensayo_bomba"),TEXT("m_bomba"),1,3,0,6,1},
        {TEXT("ensayo_trabajo"),TEXT("k_bombeo"),1,4,0,5,0},
        {TEXT("ensayo_oxidacion"),TEXT("m_miopatia"),1,5,0,6,1},
        {TEXT("ensayo_renal"),TEXT("r_anemia"),1,6,0,4,2},
        {TEXT("ensayo_isquemia"),TEXT("c_isquemia"),1,7,0,6,0},
        {TEXT("ensayo_tiroides"),TEXT("v_endocrino_hipo"),1,8,0,3,1},
        {TEXT("corte_kidney_right"),TEXT("r_tc"),2,0,0,10,1},
        {TEXT("corte_lung_upper_lobe_right"),TEXT("p_tc"),2,1,0,10,0},
        {TEXT("corte_heart"),TEXT("c_resonancia"),2,2,0,7,2},
        {TEXT("corte_vertebrae_T8"),TEXT("n_hueso_tomografia"),2,3,0,9,1},
        {TEXT("corte_brain"),TEXT("n_nervio_corteza"),2,4,0,9,0},
        {TEXT("proteina_estructura"),TEXT("p_hematie"),3,0,0,17,2},
        {TEXT("proteina_estructura"),TEXT("p_hematie"),3,0,1,19,1},
        {TEXT("proteina_bohr"),TEXT("m_paso"),3,1,0,5,1},
        {TEXT("proteina_bohr"),TEXT("m_paso"),3,1,1,13,2},
        {TEXT("proteina_colageno"),TEXT("n_piel_quemadura"),3,2,0,18,2},
        {TEXT("proteina_colageno"),TEXT("n_piel_quemadura"),3,2,1,28,0},
        {TEXT("proteina_bomba"),TEXT("v_digestivo_acido"),3,3,0,10,1},
        {TEXT("proteina_bomba"),TEXT("v_digestivo_acido"),3,3,1,20,0},
        {TEXT("proteina_bomba"),TEXT("v_digestivo_acido"),3,3,2,28,2},
        {TEXT("proteina_bomba"),TEXT("v_digestivo_acido"),3,3,3,33,1},
        {TEXT("proteina_bomba"),TEXT("v_digestivo_acido"),3,3,4,38,0},
        {TEXT("proteina_bicarbonato"),TEXT("r_acido"),3,4,0,5,0},
        {TEXT("proteina_bicarbonato"),TEXT("r_acido"),3,4,1,22,1},
        {TEXT("proteina_escucha"),TEXT("p_oido"),3,5,0,8,2},
        {TEXT("proteina_escucha"),TEXT("p_oido"),3,5,1,11,0},
        {TEXT("proteina_falciforme"),TEXT("p_hematie"),3,6,0,10,1},
        {TEXT("proteina_falciforme"),TEXT("p_hematie"),3,6,1,29,2},
        {TEXT("proteina_falciforme"),TEXT("p_hematie"),3,6,2,32,0},
        {TEXT("proteina_falciforme"),TEXT("p_hematie"),3,6,3,42,1},
        {TEXT("proteina_falciforme"),TEXT("p_hematie"),3,6,4,63,2},
        {TEXT("proteina_falciforme"),TEXT("p_hematie"),3,6,5,74,0},
        {TEXT("proteina_falciforme"),TEXT("p_hematie"),3,6,6,77,1},
        {TEXT("proteina_falciforme"),TEXT("p_hematie"),3,6,7,90,2},
        {TEXT("proteina_falciforme"),TEXT("p_hematie"),3,6,8,95,0},
        {TEXT("proteina_falciforme"),TEXT("p_hematie"),3,6,9,102,1},
        {TEXT("proteina_falciforme"),TEXT("p_hematie"),3,6,10,115,2},
        {TEXT("proteina_falciforme"),TEXT("p_hematie"),3,6,11,120,0},
    };
    constexpr int Ventana=23;
    const int J=F/Ventana,P=F%Ventana;
    if(J>=UE_ARRAY_COUNT(Casos))return EnsayarEvidenciaClinica(A,F-int(UE_ARRAY_COUNT(Casos))*Ventana,Valida,Foto);
    const auto& C=Casos[J];
    const FString K=C.Nombre;
    const FString Id=FString::Printf(TEXT("%02d_%s"),J+1,C.Nombre);
    auto Guia=[&]() -> FAstraRelato* {
        if(A.Proteinas)return A.Proteinas.Get();
        if(A.Vista)return A.Vista->Relato.Get();
        if(A.Cruce)return AstraVozDeCorte(A);
        return nullptr;
    };
    auto Tiene=[&](const FString& O){
        return A.Areas.ContainsByPredicate([&](const FAstraPick& Hit){
            return Hit.Codigo==O&&Hit.Caja.Left>=-.01&&Hit.Caja.Right<A.Ancho+1&&Hit.Caja.Bottom<A.Alto+1.;
        });
    };
    if(P==0){
        if(FAstraReto::Activo(A))A.Tocar(TEXT("reto.volver"));
        if(A.Proteinas)FAstraProteinas::Cerrar(A,false);
        if(A.Vista)AstraPerspectiva::Cerrar(A,false);
        if(A.Cruce)FAstraTriplano::Cerrar(A);
        A.Ver(A.Indice.FindRef(C.Base),0.);if(!A.Pausa)A.CambiarPausa();
        if(C.Sala==0){
            A.Tocar(TEXT("ver.ubicacion"));
            if(A.Vista)A.Vista->Pos=A.Vista->Destino=1.;
        }else if(C.Sala==1){
            A.Tocar(TEXT("ver.comparar"));
            if(A.Vista)A.Tocar(TEXT("ver.caso.")+FString::FromInt(C.Visita));
        }else if(C.Sala==2){
            A.Tocar(TEXT("tc"));
            if(A.Panel==TEXT("tc")){
                if(!A.Cruce)FAstraTriplano::Mostrar(A);
                if(A.Cruce)A.Tocar(TEXT("mpr.guia.")+FString::FromInt(C.Visita));
            }
        }else FAstraProteinas::Abrir(A,K.Mid(9));
    }
    if(P==2&&C.Sala==0&&A.Vista&&A.Vista->Libro){
        Valida(Tiene(TEXT("ver.libro.indice")),TEXT("Acceso a En esta clase desde el detalle 3D de ")+K);
        A.Tocar(TEXT("ver.libro.indice"));
        A.Vista->Pos=A.Vista->Destino=1.;
    }
    if(P==4&&C.Sala==0&&A.Vista&&K!=TEXT("zona_piel")&&K!=TEXT("zona_linfa")){
        auto& R=A.Vista->Referencias;bool Bien=R&&R->Senales.Num()>0;
        if(Bien){
            for(int i=0;i<R->Senales.Num();++i)Bien&=Tiene(TEXT("ver.punto.")+FString::FromInt(i));
            Bien&=R->Mallas.Num()==0||R->Preparada;
        }
        Valida(Bien,TEXT("Nombres proyectados en ")+K);
        if(Bien){
            A.Tocar(TEXT("ver.punto.0"));
            Valida(R->Amplia&&A.Vista->IdPieza==R->Senales[0].Id,TEXT("Selección desde la superficie en ")+K);
            A.Tocar(TEXT("ver.region"));
            Valida(!R->Amplia&&A.Vista->IdPieza==A.Vista->Zona->GetIntegerField(TEXT("pieza")),TEXT("Encuadre de la región recuperado en ")+K);
        }
    }
    if(P==5&&C.Sala<2)A.Tocar(TEXT("paseo.aprender"));
    if(P==8){
        const auto V=Guia();
        Valida(V&&V->Nombre==K&&Tiene(TEXT("reto.abrir")),TEXT("Recorrido correcto y práctica visible ")+Id);
        if(V){
            A.Tocar(TEXT("reto.abrir"));
            for(int n=0;n<C.Pregunta;++n)A.Tocar(TEXT("reto.siguiente"));
        }
    }
    if(P==12){
        auto V=Guia();
        Valida(V&&V->Pausa&&V->Frase==C.Frase&&V->Ejercicio&&V->Ejercicio->Indice==C.Pregunta&&
            Tiene(TEXT("reto.op.0"))&&Tiene(TEXT("reto.op.1"))&&Tiene(TEXT("reto.op.2"))&&!Tiene(TEXT("reto.copiar")),TEXT("Tres opciones sin solución visible en ")+Id);
        Foto(TEXT("ej_")+Id);
    }
    if(P==13)A.Tocar(TEXT("reto.op.")+FString::FromInt(C.Respuesta));
    if(P==17){
        auto V=Guia();
        Valida(V&&V->Ejercicio&&V->Ejercicio->Opcion==C.Respuesta&&
            V->Ejercicio->Lista[V->Ejercicio->Indice]->GetIntegerField(TEXT("correcta"))==C.Respuesta&&
            Tiene(TEXT("reto.copiar"))&&Tiene(TEXT("reto.volver")),TEXT("Revelación, referencia y botón de regreso ")+Id);
        Foto(TEXT("sol_")+Id);
    }
    if(P==18)A.Tocar(TEXT("reto.volver"));
    if(P==21){
        auto V=Guia();
        Valida(!FAstraReto::Activo(A)&&V&&V->Nombre==K&&V->T<3.&&Tiene(TEXT("reto.abrir")),TEXT("Regreso al inicio de la clase en curso ")+Id);
    }
    return false;
}

bool AstraEvaluaLaboratorio(FAstraAtlas& A,int F,TFunctionRef<void(bool,const FString&)> Evalua,TFunctionRef<void(const FString&)> Foto){
    using Lab=FAstraProteinas;
    auto Existe=[&](const FString& Clave){return A.Areas.ContainsByPredicate([&](const FAstraPick& Zona){return Zona.Codigo==Clave;});};
    auto Es=[&](const FString& K){return A.Proteinas&&A.Proteinas->Curso==K;};
    if(F==0){
        A.Ver(A.Indice.FindRef(TEXT("p_hematie")),12.35);if(!A.Pausa)A.CambiarPausa();
        if(!Lab::Verificar(A,Evalua))return true;
    }
    if(F==7){
        Evalua(Existe(TEXT("pr.abrir")),TEXT("Botón del laboratorio disponible en la clase"));
        A.Tecla(EKeys::P);Evalua(Es(TEXT("estructura")),TEXT("P abre el laboratorio"));
    }
    if(F==10){
        Evalua(Existe(TEXT("pr.fuente"))&&Existe(TEXT("pr.girar")),TEXT("Escena 3D y control de bibliografía"));
        A.Tocar(TEXT("pr.ir.15"));A.Tocar(TEXT("pr.desoxi"));
    }
    if(F==16){
        Evalua(Es(TEXT("estructura"))&&A.Proteinas->Pausa&&FMath::Abs(A.Proteinas->Medida.Distancia-2.59918)<.0001,TEXT("Lectura β146 a β94 sin oxígeno"));
        Foto(TEXT("lab_01_desoxi"));
    }
    if(F==17)A.Tocar(TEXT("pr.oxi"));
    if(F==21){
        Evalua(Es(TEXT("estructura"))&&FMath::Abs(A.Proteinas->Medida.Distancia-12.25845)<.0001,TEXT("Mismo par en otro cristal"));
        Evalua(A.Proteinas&&A.Proteinas->Explicacion().Contains(TEXT("12,26"))&&A.Proteinas->Referencia()==2,TEXT("Explicación y referencia pasan a 2DN1 al alternar"));
        Foto(TEXT("lab_02_oxi"));
        if(A.Proteinas){A.Proteinas->Girar({27.,-15.});A.Proteinas->Acercar(1.);}
    }
    if(F==22){
        Evalua(A.Proteinas&&A.Proteinas->Zoom>1.&&A.Proteinas->Giro<0.,TEXT("Rotación y acercamiento en el modelo de hemoglobina"));
        A.Tecla(EKeys::F);
    }
    if(F==25){
        Evalua(A.Proteinas&&A.Proteinas->Fuente&&Existe(TEXT("pr.copiar"))&&!Existe(TEXT("pr.girar")),TEXT("Referencia del paso superpuesta y captura de clics"));
        Foto(TEXT("lab_03_fuente"));
    }
    if(F==26){A.Tecla(EKeys::Escape);A.Tocar(TEXT("pr.ver.bohr"));A.Tocar(TEXT("pr.ir.13"));}
    if(F==31){
        Evalua(Es(TEXT("bohr"))&&Existe(TEXT("pr.valor.ph"))&&Existe(TEXT("pr.valor.gas")),TEXT("Curva con dos controles independientes"));
        A.Tocar(TEXT("pr.valor.ph"),0.);A.Tocar(TEXT("pr.valor.gas"),1./3.);
    }
    if(F==34){
        Evalua(Es(TEXT("bohr"))&&A.Proteinas->Pausa&&FMath::Abs(A.Proteinas->Gas-40.)<.01&&FMath::Abs(A.Proteinas->PH-7.04)<.001,TEXT("Pausa para comparar a igual presión"));
        Evalua(A.Proteinas&&A.Proteinas->Explicacion().Contains(TEXT("64,29"))&&A.Proteinas->Referencia()==6,TEXT("El pie se recalcula al mover el pH"));
        Foto(TEXT("lab_04_curva"));
    }
    if(F==35){A.Tocar(TEXT("pr.pausa"));
        Evalua(A.Proteinas&&!A.Proteinas->Ajuste&&!A.Proteinas->Pausa&&A.Proteinas->Explicacion()==A.Proteinas->Frases[13],TEXT("Volver a la locución del ejemplo con sus valores originales"));
        A.Tocar(TEXT("pr.ver.colageno"));A.Tocar(TEXT("pr.ir.2"));}
    if(F==40){
        Evalua(Es(TEXT("colageno"))&&A.Proteinas->Imagen.IsValid(),TEXT("Lámina humana de colágeno"));
        A.Tocar(TEXT("pr.ir.19"));
    }
    if(F==46){
        Evalua(Es(TEXT("colageno"))&&FMath::Abs(A.Proteinas->Medida.Distancia-2.9313)<.001,TEXT("Separación en 3B0S"));
        A.Tocar(TEXT("pr.ir.21"));A.Tocar(TEXT("pr.valor.orden"),.77);
    }
    if(F==50){
        Evalua(Es(TEXT("colageno"))&&A.E.Piel[0].V.Num()>300&&Existe(TEXT("pr.valor.orden")),TEXT("Cambio ilustrativo de orden molecular"));
        Foto(TEXT("lab_05_helice"));
    }

    if(F==51){A.Tocar(TEXT("pr.ver.bomba"));A.Tocar(TEXT("pr.ir.17"));}
    if(F==58){
        Evalua(Es(TEXT("bomba"))&&FMath::Abs(A.Proteinas->Medida.Distancia-2.7288)<.001,TEXT("Distancia O a N en 5YLU"));
        A.Tocar(TEXT("pr.ver.bicarbonato"));A.Tocar(TEXT("pr.ir.11"));A.Tocar(TEXT("pr.valor.co2"),22./26.);A.Tocar(TEXT("pr.valor.bic"),.5);
    }
    if(F==64){
        Evalua(Es(TEXT("bicarbonato"))&&A.Proteinas->Gas==50.&&A.Proteinas->Bic==24.,TEXT("Edición de presiones y bicarbonato"));
        Foto(TEXT("lab_06_ph"));
    }
    if(F==65){A.Tocar(TEXT("pr.ver.escucha"));A.Tocar(TEXT("pr.ir.7"));}
    if(F==71){
        Evalua(Es(TEXT("escucha"))&&A.Proteinas->Banda==TEXT("sibilancia")&&A.Proteinas->Espectro.IsValid()&&Existe(TEXT("pr.oir")),TEXT("Textura del segundo ciclo y repetición"));
        A.Tocar(TEXT("pr.oir"));
    }
    if(F==74){
        Evalua(Es(TEXT("escucha"))&&A.Proteinas->Hasta>A.Proteinas->T,TEXT("Cursor temporal en audio pulmonar"));
        Foto(TEXT("lab_07_escucha"));
    }
    if(F==75){
        A.Tecla(EKeys::Escape);Evalua(!A.Proteinas&&A.Cap().Id==TEXT("p_hematie")&&A.Pausa&&FMath::Abs(A.Tiempo-12.35)<.01,TEXT("Regreso al instante exacto y al estado de pausa"));
        A.Ver(A.Indice.FindRef(TEXT("n_piel_quemadura")),8.);if(!A.Pausa)A.CambiarPausa();
        A.Tocar(TEXT("ver.ubicacion"));
        if(A.Vista)A.Vista->Pos=A.Vista->Destino=1.;
    }
    if(F==78&&A.Vista&&A.Vista->Libro){
        Evalua(Existe(TEXT("ver.libro.indice")),TEXT("Abrir las prácticas desde el modelo de antebrazo"));
        A.Tocar(TEXT("ver.libro.indice"));
        A.Vista->Pos=A.Vista->Destino=1.;
    }
    if(F==83){
        Evalua(A.Vista&&A.Vista->Tejido&&A.Vista->Tejido->Cargado&&A.Vista->Tejido->Modo==0&&Existe(TEXT("ver.piel"))&&Existe(TEXT("pr.ver.colageno")),TEXT("Antebrazo con ventana, enlace y piel de la pieza 2247"));
        Foto(TEXT("lab_08_antebrazo"));
    }
    if(F==84)A.Tocar(TEXT("ver.piel"));
    if(F==89){
        Evalua(A.Vista&&A.Vista->Tejido&&A.Vista->Tejido->Modo==1&&A.E.Piel[0].I.Num()==3*1175,TEXT("Contorno del antebrazo con 1.175 caras"));
        Foto(TEXT("lab_09_contorno"));
    }
    if(F==90){A.Tocar(TEXT("pr.ver.colageno"));Evalua(A.Vista&&Es(TEXT("colageno")),TEXT("Desde el antebrazo a la lámina humana"));}
    if(F==93)A.Tocar(TEXT("pr.fin"));
    if(F==98){
        Evalua(!A.Proteinas&&A.Vista&&A.Vista->Tejido&&A.Vista->Tejido->Modo==1&&A.Vista->Pos>.99,TEXT("Regreso al mismo acercamiento y posición de piel"));
        A.Tocar(TEXT("ver.cerrar"));
        A.Ir(TEXT("efecto bohr"));Evalua(Es(TEXT("bohr")),TEXT("Acceso mediante la barra de comandos"));
        A.Tocar(TEXT("pr.fin"));
    }
    if(F==102)A.Tocar(TEXT("ver.ubicacion"));
    if(F==103&&A.Vista&&A.Vista->Libro){
        Evalua(Existe(TEXT("ver.libro.indice")),TEXT("Acceso a la clase regional desde el visor"));
        A.Tocar(TEXT("ver.libro.indice"));
    }
    if(F==104){
        Evalua(Existe(TEXT("paseo.aprender")),TEXT("La práctica regional ofrece reproducir la guía"));
        A.Tocar(TEXT("paseo.aprender"));
    }
    if(F==106){Evalua(Existe(TEXT("reto.abrir")),TEXT("Acceso a práctica desde el recorrido regional"));A.Tocar(TEXT("reto.abrir"));}
    if(F==110){Evalua(Existe(TEXT("reto.op.1")),TEXT("Tres opciones para la zona"));A.Tocar(TEXT("reto.op.1"));}
    if(F==114){
        Evalua(Existe(TEXT("reto.copiar")),TEXT("Explicación y enlace del ejercicio"));
        Foto(TEXT("lab_10_pregunta"));
    }
    if(F==115){A.Tocar(TEXT("reto.volver"));A.Tocar(TEXT("ver.cerrar"));A.Ir(TEXT("proteinas"));A.Tocar(TEXT("reto.abrir"));}
    if(F==119){
        Evalua(Es(TEXT("estructura"))&&FAstraReto::Activo(A)&&Existe(TEXT("reto.siguiente")),TEXT("Dos ejercicios de hemoglobina"));
        A.Tocar(TEXT("reto.siguiente"));A.Tecla(EKeys::Two);
    }
    if(F==123){Foto(TEXT("lab_11_lector"));}
    if(F==124){A.Tocar(TEXT("reto.volver"));A.Tocar(TEXT("pr.fin"));}
    if(F==125)A.Ir(TEXT("antiacido"));
    if(F==128){
        Evalua(Es(TEXT("bomba"))&&A.Proteinas->PasoActual().Id==TEXT("retorno"),TEXT("Entrada al antiácido desde el comando"));
        A.Tocar(TEXT("pr.ir.28"));
    }
    if(F==133){
        Evalua(Es(TEXT("bomba"))&&Existe(TEXT("pr.valor.moles")),TEXT("Balance neto de carbonato de calcio"));
        A.Tocar(TEXT("pr.valor.moles"),2./3.);
        if(A.Proteinas)A.Proteinas->Girar({31.,-5.});
    }
    if(F==136){
        Evalua(Es(TEXT("bomba"))&&A.Proteinas->Carbonatos()==2&&A.Proteinas->Explicacion().Contains(TEXT("quedan 4")),TEXT("Se conservan cuatro protones sin neutralizar"));
        Foto(TEXT("lab_12_calcio"));A.Tocar(TEXT("reto.abrir"));
    }
    if(F==139){
        for(int i=0;i<3;++i)A.Tocar(TEXT("reto.siguiente"));
        Evalua(Es(TEXT("bomba"))&&A.Proteinas->PasoActual().Id==TEXT("sube"),TEXT("Cuarto ejercicio y dirección del reflujo"));
        A.Tocar(TEXT("reto.volver"));
    }
    if(F==141){
        Evalua(Es(TEXT("bomba"))&&A.Proteinas->Carbonatos()==2&&A.Proteinas->Ajuste&&A.Proteinas->Giro<-1.&&A.Proteinas->Pausa,TEXT("Cerrar la práctica devuelve la cámara y los valores"));
        A.Tocar(TEXT("pr.fin"));A.Ir(TEXT("impedancia"));
    }
    if(F==144){
        Evalua(Es(TEXT("bomba"))&&A.Proteinas->Sonda(),TEXT("Entrada directa a la sonda"));
        A.Tocar(TEXT("pr.ir.34"));A.Tocar(TEXT("pr.valor.sonda"),.47);
    }
    if(F==148){
        Evalua(Es(TEXT("bomba"))&&Existe(TEXT("pr.valor.sonda"))&&FMath::Abs(A.Proteinas->InstanteSonda()-.47)<.01&&A.Proteinas->Pausa,TEXT("Mismo instante en la sonda y los trazos"));
        Foto(TEXT("lab_13_sonda"));
    }
    if(F==149){A.Tocar(TEXT("pr.fin"));A.Ir(TEXT("estudio vela"));}
    if(F==153){
        Evalua(Es(TEXT("bomba"))&&A.Proteinas->PasoActual().Id==TEXT("vela")&&A.Proteinas->Enlaces[A.Proteinas->Referencia()].Contains(TEXT("11375942")),TEXT("Lectura de Vela vinculada con el estudio"));
        A.Tocar(TEXT("pr.ir.38"));
    }
    if(F==157){Foto(TEXT("lab_14_porcentaje"));}
    if(F==158){A.Tocar(TEXT("pr.fin"));}
    return F>=161?EnsayarLecturaCompleta(A,F-161,Evalua,Foto):false;
}
