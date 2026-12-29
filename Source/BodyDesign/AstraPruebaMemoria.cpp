#include "AstraPruebaMemoria.h"
#include "AstraEstudioCorazon.h"
#include "AstraRelato.h"
#include "AstraPaseos.h"
#include "AstraPerspectiva.h"

namespace AstraPruebaMemoria {
bool Verificar(FAstraAtlas& a,int32 paso,TFunctionRef<void(bool,const FString&)> constatar,TFunctionRef<void(const FString&)> captura){
    using C=FAstraEstudioCorazon;
    static double posicion=0.;
    static FString muestra;
    if(paso==0){
        constatar(C::Comando(a,TEXT("corazon gasto")),TEXT("Atajo interno del libro"));
        return false;
    }
    const auto c=C::De(a);
    if(!c||!a.Vista||!a.Vista->Libro||c->Nodos.Num()<112){
        constatar(false,TEXT("Libro cardíaco inaccesible o incompleto"));return true;
    }
    auto& d=*a.Vista;auto& f=*d.Libro;
    const auto tocar=[&](const TCHAR* codigo,double u=0.){
        constatar(c->Orden(a,d,codigo,u),FString(TEXT("Acción "))+codigo);
    };
    auto f4=[&](){constatar(C::Teclado(a,EKeys::F4,false),TEXT("F4 en el libro del corazón"));};
    if(paso==5){
        constatar(c->Actual==22,TEXT("Del latido al minuto"));
        c->Navegar(a,d,17);c->Parado=true;c->Rotulos=false;
        c->Zoom=1.23;c->FaseManual=.577;d.Giro=7.25;d.Elevacion=-3.5;
        f4();f4();
        constatar(c->Parado&&c->Hoja==0&&f.Libre,TEXT("Consulta conserva pausa manual"));
    }
    if(paso==9)captura(TEXT("01_Mitral_inicial"));
    if(paso==11){
        f4();tocar(TEXT("ver.cor.ir.57"));tocar(TEXT("ver.cor.volver"));
        constatar(c->Actual==17&&c->Parado&&!c->Rotulos&&FMath::Abs(c->Zoom-1.23)<.0005&&
            FMath::Abs(c->FaseManual-.577)<.0005&&FMath::Abs(d.Giro-7.25)<.001&&FMath::Abs(d.Elevacion+3.5)<.001,
            TEXT("Se recuperan fase, orientación, zoom, rótulos y pausa manual"));
    }
    if(paso==15)captura(TEXT("02_Mitral_recuperada"));
    if(paso==17){
        c->Navegar(a,d,55);tocar(TEXT("ver.ecg.otrotrio"));tocar(TEXT("ver.ecg.avanzar"));
        muestra=c->Electro.Seleccion();
        constatar(!muestra.IsEmpty(),TEXT("Derivación disponible"));
    }
    if(paso==20)captura(TEXT("03_ECG_inicial"));
    if(paso==22){
        c->Navegar(a,d,57);
        tocar(TEXT("ver.ecg.retroceder"));
        constatar(!muestra.Equals(c->Electro.Seleccion()),TEXT("Se ha cambiado de muestra"));
        tocar(TEXT("ver.cor.volver"));
        constatar(c->Actual==55&&c->Electro.PasoActual()==3&&muestra==c->Electro.Seleccion(),TEXT("El cursor y la derivación reaparecen tras la comparación"));
    }
    if(paso==26)captura(TEXT("04_ECG_recuperado"));
    if(paso==28){
        c->Navegar(a,d,30);
        tocar(TEXT("ver.cor.muestra.932"));
        const double marca=c->FraseContinua;
        c->Navegar(a,d,29);tocar(TEXT("ver.cor.volver"));
        constatar(c->Actual==30&&FMath::Abs(marca-9.32)<.001&&FMath::Abs(c->FraseContinua-9.32)<.001,TEXT("Posición en criomicroscopía"));
        c->Navegar(a,d,96);c->Voz(a,d);
        if(!d.Relato||!d.Relato->Lector||d.Relato->Frases.Num()<1500){
            constatar(false,TEXT("Narración definitiva no disponible en disco"));return true;
        }
        constatar(d.Relato->Lector->TotalSize()>300000000,TEXT("Audio de larga duración abierto"));
        c->MoverVoz(a,d,c->N().Inicios[4]+.4);
        c->Voz(a,d);
        posicion=d.Relato->T;
        constatar(!f.Libre&&d.Relato->Pausa&&c->FraseLocal==4,TEXT("Pausa sobre una cifra del estudio de troponina"));
        f4();
    }
    if(paso==34){
        constatar(c->Hoja==4&&d.Relato&&FMath::Abs(d.Relato->T-posicion)<.001,TEXT("La consulta no consume tiempo"));
        f4();
        constatar(!f.Libre&&d.Relato&&d.Relato->Pausa&&FMath::Abs(d.Relato->T-posicion)<.001,TEXT("Cerrar F4 conserva la pausa y la escena narrada"));
    }
    if(paso==37)captura(TEXT("05_Troponina_inicial"));
    if(paso==40){
        f4();tocar(TEXT("ver.cor.ir.104"));
        constatar(!d.Relato&&f.Libre&&c->Actual==104,TEXT("El foco sigue la referencia elegida"));
        tocar(TEXT("ver.cor.volver"));
        constatar(c->Actual==96&&c->Caso.PasoActual()==2&&d.Relato&&d.Relato->Pausa&&!f.Libre&&
            c->FraseLocal==4&&FMath::Abs(d.Relato->T-posicion)<.0001,TEXT("Retorno a la frase exacta desde otro tema"));
    }
    if(paso==44)captura(TEXT("06_Troponina_recuperada"));
    if(paso==46){c->Voz(a,d);f4();}
    if(paso==51){
        constatar(d.Relato&&d.Relato->Pausa&&FMath::Abs(d.Relato->T-posicion)<.001,TEXT("El buscador suspende el relato que estaba activo"));
        f4();constatar(d.Relato&&!d.Relato->Pausa&&!f.Libre,TEXT("Reanudar solo si antes estaba en marcha"));
    }
    if(paso==60){
        constatar(d.Relato&&d.Relato->T>posicion,TEXT("El reloj vuelve a avanzar"));
        if(!d.Relato)return true;
        c->MoverVoz(a,d,c->Tiempos[110]+5.);
        constatar(c->Actual==110&&d.Relato->PCM.Num()<=176400,TEXT("Salto al tramo final con una memoria de audio acotada"));
        c->MoverVoz(a,d,c->Tiempos[11]+1.);
        constatar(c->Actual==11&&d.Relato->Frase==c->N().Primera,TEXT("Retroceso desde el final hasta la válvula pulmonar"));
        c->Voz(a,d);
        if(d.Relato->Onda.IsValid()){
            constatar(d.Relato->Siguiente>int64(d.Relato->T*44100.)&&d.Relato->PCM.Num()>0,TEXT("Lectura real del flujo de sonido tras el salto"));
        }
    }
    if(paso==65)captura(TEXT("07_Pulmonar"));
    if(paso==68){
        c->Navegar(a,d,35);c->Micro.Z=131;c->Micro.Contraste=.79;c->Micro.Ampliacion=1.64;
        c->Navegar(a,d,43);tocar(TEXT("ver.cor.volver"));
        constatar(c->Actual==35&&c->Es(TEXT("confocal"))&&c->Micro.Z==131&&c->Micro.Serie==160129&&
            c->Micro.Datos.IsValid()&&FMath::Abs(c->Micro.Contraste-.79)<.001&&FMath::Abs(c->Micro.Ampliacion-1.64)<.001,TEXT("Restaurar corte de microscopía, serie, zoom y contraste"));
    }
    if(paso==73)captura(TEXT("08_Microscopio"));
    if(paso==76){
        c->Navegar(a,d,89);c->Abdomen.Tiempo(64.2);c->Abdomen.Pausa(true);
        posicion=c->Abdomen.Tiempo();c->Navegar(a,d,88);tocar(TEXT("ver.cor.volver"));
        constatar(c->Abdomen.EnPausa()&&FMath::Abs(c->Abdomen.Tiempo()-posicion)<.001,TEXT("Conservar el instante de la tomografía"));
    }
    if(paso==80)captura(TEXT("09_Abdomen"));
    if(paso==84){
        c->Navegar(a,d,0);
        tocar(TEXT("ver.cor.muestra.805"));
        constatar(c->FraseLocal==8&&FMath::Abs(c->FraseContinua-8.05)<.001&&f.Libre,
            TEXT("El botón Alvéolos selecciona el plano de la micro-TC en la primera clase"));
    }
    if(paso==88){
        constatar(c->MuestraAire&&c->AcinoListo&&f.Campo>28.&&f.Campo<740.,TEXT("Micro-TC de CTR2 cargada y ampliada en la aplicación"));
        captura(TEXT("10_Alveolos"));
    }
    if(paso==91){
        tocar(TEXT("ver.cor.muestra.1048"));
        c->Parado=true;
        c->Navegar(a,d,74);
        tocar(TEXT("ver.cor.volver"));
        constatar(c->Actual==0&&c->Parado&&f.Libre&&c->FraseLocal==10&&FMath::Abs(c->FraseContinua-10.48)<.001,
            TEXT("Regresar de las plaquetas a la barrera sin perder la frase ni la pausa"));
    }
    if(paso==95){
        constatar(c->MuestraAire&&!c->AcinoListo&&!c->Hemoglobina&&f.Campo<30.,TEXT("La barrera se abre en escala celular"));
        captura(TEXT("11_Barrera"));
    }
    if(paso==98)tocar(TEXT("ver.cor.muestra.1198"));
    if(paso==102){
        constatar(c->MuestraAire&&c->Hemoglobina&&f.Campo<.015,TEXT("La hemoglobina se abre a escala nanométrica"));
        captura(TEXT("12_Hemoglobina"));
    }
    if(paso==106){
        tocar(TEXT("ver.cor.voz"));
        constatar(d.Relato&&!f.Libre&&FMath::Abs(d.Relato->T-c->N().Inicios[11])<.002,
            TEXT("El relato se reanuda en la frase elegida en la barra"));
    }
    if(paso==109)tocar(TEXT("ver.cor.vena.2"));
    if(paso==112){
        constatar(c->Vena==2&&c->FraseLocal<0&&!c->Hemoglobina&&!c->MuestraAire&&f.Campo>25.,
            TEXT("La selección de otra vena devuelve su escala del atlas"));
        c->Navegar(a,d,77);
        tocar(TEXT("ver.cor.aj.momento"),5.52/(c->N().Frases.Num()-.01));
    }
    if(paso==116){
        constatar(c->Actual==77&&c->FraseLocal==5&&FMath::Abs(c->FraseContinua-5.52)<.001,
            TEXT("La barra muestra la actina en la plaqueta"));
        captura(TEXT("13_Actina"));
    }
    if(paso==119){
        c->Navegar(a,d,83);
        tocar(TEXT("ver.cor.aj.momento"),5.62/(c->N().Frases.Num()-.01));
    }
    if(paso==122){
        constatar(c->COX>.15&&c->COX<.81,TEXT("Bloqueo ilustrativo sincronizado con la clase"));
        tocar(TEXT("ver.cor.aj.cox"),.23);
    }
    if(paso==126)constatar(FMath::Abs(c->COX-.23)<.001&&c->FraseLocal<0,TEXT("La regulación manual sustituye la ilustración guiada"));
    return paso>129;
}
}

