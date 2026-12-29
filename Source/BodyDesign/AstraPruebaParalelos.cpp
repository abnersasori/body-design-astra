#include "AstraEnParalelo.h"
#include "AstraPruebaCalculoParalelo.h"
#include "AstraPlanoParalelo.h"
#include "AstraRed.h"
#include "AstraTaller.h"

void AstraEnsayaParalelos(FAstraAtlas& a,int32 f,TFunctionRef<void(bool,const FString&)> v,TFunctionRef<void(const FString&)> foto){
    using C=FAstraCaminos;
    auto ok=[&](bool valor,const FString& lectura){v(valor,TEXT("Sistemas en paralelo   ")+lectura);};
    auto visible=[&](const TCHAR* o){
        return a.Areas.ContainsByPredicate([&](const FAstraPick& l){
            return l.Codigo.Equals(o,ESearchCase::CaseSensitive)&&l.Caja.Left>=-.01&&l.Caja.Right<a.Ancho+1.&&l.Caja.Top>=-.01&&l.Caja.Bottom<a.Alto+1.;
        });
    };
    if(f==0){
        if(a.Taller)AstraTaller::Cerrar(a);
        if(a.Vista)AstraPerspectiva::Cerrar(a,false);
        a.Ver(a.Indice.FindRef(TEXT("p_aire")),1.);
        if(!a.Pausa)a.CambiarPausa();
        int32 puntos=0;double error=1.;
        const bool medido=AstraParalelos::ComprobarCalculos(puntos,error);
        ok(medido,FString::Printf(TEXT("%d mediciones y error %.8g"),puntos,error));
        FString mensaje;
        const bool probado=AstraProbarCalculoParalelo(mensaje);
        ok(probado,mensaje);
        a.Ir(TEXT("paralelos 02:53"));
        ok(a.Vista&&a.Vista->Paralelos,TEXT("comando con el minuto del documental"));
    }
    if(f==129){
        a.Tecla(EKeys::Escape);
        ok(!a.Vista&&a.Cap().Id==TEXT("p_aire"),TEXT("regreso a la vista anterior"));
        a.Tecla(EKeys::D);
    }
    if(f==133){
        ok(a.Vista&&a.Vista->Comparando&&visible(TEXT("ver.par.abrir")),TEXT("enlace desde Comparar"));
        foto(TEXT("paralelos_23_comparar"));
    }
    if(f==134)a.Tocar(TEXT("ver.par.abrir"));
    if(f==139){
        a.Tecla(EKeys::Escape);
        a.Ir(TEXT("dependencias"));
    }
    if(f==144){
        a.Tecla(EKeys::Escape);a.Tecla(EKeys::Escape);
        a.Ir(TEXT("paralelos 65:90"));
    }
    if(f==150){
        a.Tecla(EKeys::Escape);a.Tecla(EKeys::Escape);
        a.Ir(TEXT("dependencias C025"));
    }
    if(f==151&&(!a.Vista||!a.Vista->Paralelos||a.Vista->Paralelos->Curso!=1))ok(false,TEXT("comando de acceso a la conexión"));
    if(f==183){
        if(C::Activo(a))a.Tecla(EKeys::Escape);
        if(a.Vista)AstraPerspectiva::Cerrar(a,false);
        a.Ver(a.Indice.FindRef(TEXT("p_aire")),0.);
        return;
    }
    if(f>=150){
        if(a.Vista&&a.Vista->Paralelos&&a.Vista->Relato){
            auto& m=*a.Vista->Paralelos;auto& au=*a.Vista->Relato;
            if(f==154){
                ok(m.Curso==1&&m.Calculo&&m.Grafo&&m.Grafo->Pin()==TEXT("p.flujo")&&m.Texto(TEXT("conexion"))==TEXT("C025")&&au.Pausa,TEXT("comando de acceso a la conexión con memoria"));
                foto(TEXT("paralelos_24_directo"));
            }
            if(f==155)a.Tecla(EKeys::Escape);
            if(f==159){
                ok(!m.Calculo&&m.Fichas.Num()==196&&m.Bloques.Num()==18&&m.Valor(TEXT("desfase"))==10&&visible(TEXT("ver.par.entrada")),TEXT("consulta de cada conexión por su código"));
                foto(TEXT("paralelos_25_aire"));
            }
            if(f==160)a.Tocar(TEXT("ver.par.entrada"));
            if(f==163){
                ok(m.Calculo&&m.Grafo&&m.Grafo->Pin().Equals(m.Texto(TEXT("pinA")),ESearchCase::CaseSensitive),TEXT("navegación al extremo de entrada"));
                a.Tecla(EKeys::Escape);a.Ir(TEXT("circuitos C038"));
            }
            if(f==168){
                ok(m.Texto(TEXT("conexion"))==TEXT("C038")&&!m.Calculo&&au.Pausa&&m.Pin().Equals(TEXT("p.PaO2"),ESearchCase::CaseSensitive),TEXT("oxígeno en el capítulo y en la red"));
                foto(TEXT("paralelos_26_arterial"));
            }
            if(f==169)a.Tecla(EKeys::F2);
            if(f==172){ok(C::Activo(a)&&a.Caminos->Pos.Id==TEXT("ensayo_difusion")&&a.Caminos->Pos.Paso==3,TEXT("acceso del código al ensayo en pantalla"));a.Tecla(EKeys::Escape);}
            if(f==173)a.Tocar(TEXT("ver.par.abrir"));
            if(f==176)ok(m.Curso==0&&m.N==0,TEXT("regreso a sistemas desde conexiones"));
            if(f==177)a.Tocar(TEXT("ver.par.circuitos"));
            if(f==181){
                ok(m.Curso==1&&m.N==0&&!au.Pausa,TEXT("voz del recorrido de conexiones"));
                foto(TEXT("paralelos_27_portada"));
            }
        }
        return;
    }
    if(!a.Vista||!a.Vista->Paralelos||!a.Vista->Relato){
        if(f==4||f==137||f==143||f==148)ok(false,TEXT("la vista de la clase debe estar abierta"));
        return;
    }
    auto& d=*a.Vista->Paralelos;
    auto& r=*a.Vista->Relato;
    if(r.Inicio.Num()!=124||d.Fichas.Num()!=124||d.Bloques.Num()!=25){if(f==3)ok(false,TEXT("124 pasos y 25 bloques"));return;}
    auto paso=[&](int n){d.Saltar(a,r.Inicio[n]+6.,false);};
    auto pin=[&](const TCHAR* k){return d.Calculo&&d.Grafo&&d.Grafo->Pin().Equals(k,ESearchCase::CaseSensitive);};
    auto red=[&](const TCHAR* k,int n){return C::Activo(a)&&a.Caminos->Pos.Id==k&&a.Caminos->Pos.Paso==n;};
    if(f==4){
        ok(d.N==13&&FMath::Abs(r.T-173.)<.001&&r.Pausa&&d.Texto(TEXT("modo"))==TEXT("medicion")&&visible(TEXT("ver.par.girar")),TEXT("estudio en el segundo 173"));
        ok(d.Puntos.Num()>0&&d.Focal>0.&&d.Region.IsValid(),TEXT("referencia 3D y etiquetas sobre el pulmón"));
        foto(TEXT("paralelos_01_experimento"));
    }
    if(f==5)a.Tecla(EKeys::F);
    if(f==9){
        ok(d.Detalle&&visible(TEXT("ver.par.copiar"))&&d.Texto(TEXT("url")).Contains(TEXT("jappl.1982")),TEXT("referencia de Whipp con la frase"));
        foto(TEXT("paralelos_02_referencia"));
    }
    if(f==10){a.Tecla(EKeys::Escape);a.Tecla(EKeys::F2);}
    if(f==14){
        ok(red(TEXT("p_espira"),2),TEXT("F2 conserva la frase del ensayo de ventilación"));
        foto(TEXT("paralelos_03_red"));
    }
    if(f==15){a.Tecla(EKeys::Escape);a.Tecla(EKeys::I);}
    if(f==19){
        ok(d.Indice&&visible(TEXT("ver.par.ir.1"))&&r.Pausa,TEXT("índice y conservación de la pausa"));
        foto(TEXT("paralelos_04_indice"));
    }
    if(f==20){a.Tecla(EKeys::Right);a.Tecla(EKeys::Right);}
    if(f==23){
        ok(d.Hoja==2&&visible(TEXT("ver.par.ir.24"))&&!visible(TEXT("ver.par.ir.25")),TEXT("última página del índice"));
        foto(TEXT("paralelos_05_finales"));
    }
    if(f==24){a.Tecla(EKeys::Left);a.Tecla(EKeys::Left);a.Tocar(TEXT("ver.par.ir.1"));}
    if(f==26){ok(!d.Indice&&d.N==6&&!r.Pausa,TEXT("salto al segundo bloque por su marca"));a.Tocar(TEXT("ver.par.reloj"),.20);}
    if(f==30){
        ok(r.Pausa&&FMath::Abs(d.Segundos-12.)<.01&&visible(TEXT("ver.par.canal.1"))&&visible(TEXT("ver.par.reloj")),TEXT("reloj del ensayo independiente del audio"));
        foto(TEXT("paralelos_06_curvas"));
    }
    if(f==31)a.Tocar(TEXT("ver.par.rama.0"));
    if(f==34){
        ok(d.Grupo()==0&&d.UltimoCuadro==60&&FMath::Abs(d.Segundos-12.)<.01,TEXT("comparar el mismo segundo sin mover la narración"));
        foto(TEXT("paralelos_07_referencia"));
    }
    if(f==35)a.Tocar(TEXT("ver.par.canal.1"));
    if(f==39){
        ok(pin(TEXT("t.musculo.consumo"))&&visible(TEXT("ver.cal.red")),TEXT("entradas y salidas de la señal elegida"));
        foto(TEXT("paralelos_08_variable"));
    }
    if(f==40)a.Tocar(TEXT("ver.cal.pin.p.PAO2"));
    if(f==43){
        ok(pin(TEXT("p.PAO2"))&&visible(TEXT("ver.cal.s.C038")),TEXT("oxígeno alveolar"));
        foto(TEXT("paralelos_09_alveolo"));
    }
    if(f==44)a.Tocar(TEXT("ver.cal.s.C038"));
    if(f==47){
        ok(pin(TEXT("p.PaO2")),TEXT("oxígeno arterial sin confundir los identificadores"));
        foto(TEXT("paralelos_10_arteria"));
    }
    if(f==48){a.Tecla(EKeys::Left);a.Tocar(TEXT("ver.cal.enlace.C025"));}
    if(f==52){
        ok(pin(TEXT("p.flujo")),TEXT("historial y cambio de enlace"));
        foto(TEXT("paralelos_11_flujo"));
    }
    if(f==53)a.Tocar(TEXT("ver.cal.pin.s.arterial"));
    if(f==57){
        ok(pin(TEXT("s.arterial"))&&visible(TEXT("ver.cal.cerrar")),TEXT("ocho salidas del contenido arterial"));
        foto(TEXT("paralelos_12_salidas"));
    }
    if(f==58)a.Tecla(EKeys::Enter);
    if(f==61){
        ok(red(TEXT("c_fick"),3),TEXT("fuente del cálculo de contenido arterial"));
        a.Tecla(EKeys::Escape);
    }
    if(f==62)a.Tocar(TEXT("ver.cal.pin.r.ph"));
    if(f==65){ok(pin(TEXT("r.ph")),TEXT("regla del pH"));foto(TEXT("paralelos_13_ph"));}
    if(f==66)a.Tocar(TEXT("ver.cal.pin.p.volumen"));
    if(f==69){ok(pin(TEXT("p.volumen")),TEXT("memoria de volumen"));foto(TEXT("paralelos_14_memoria"));}
    if(f==70){a.Tecla(EKeys::Escape);ok(r.Pausa&&d.Grupo()==0,TEXT("después del mapa se conserva el ensayo"));a.Tecla(EKeys::SpaceBar);}
    if(f==73){ok(!r.Pausa&&d.TiempoManual<0.&&d.RamaLibre==-1,TEXT("volver al guion después de explorar"));paso(0);}
    if(f==78){
        ok(d.Inserto&&d.Inserto->Listo()&&d.Inserto->Cantidad()>1&&d.Inserto->Indice()>1,TEXT("acercamiento ligado a la voz"));
        foto(TEXT("paralelos_15_acercamiento"));
    }
    if(f==79){AstraParalelos::Girar(a,{79.,12.});a.Tocar(TEXT("ver.par.acercar"));a.Tocar(TEXT("ver.par.rotulos"));}
    if(f==82){
        ok(d.Giro>15.&&d.Zoom>1.&&!d.ConRotulos,TEXT("giro, zoom y rótulos del cuerpo"));
        a.Tecla(EKeys::Home);a.Tocar(TEXT("ver.par.rotulos"));
        ok(d.Zoom==1.&&d.Giro==0.&&d.ConRotulos,TEXT("restablecer el encuadre"));
    }
    if(f==83)paso(25);
    if(f==87){
        ok(d.Texto(TEXT("modo"))==TEXT("tejidos")&&!d.Inserto->Listo(),TEXT("reparto por lechos desde un solo estado"));
        foto(TEXT("paralelos_16_reparto"));
    }
    if(f==88)paso(45);
    if(f==92){
        ok(visible(TEXT("ver.par.intervencion"))&&visible(TEXT("ver.par.trabajo"))&&visible(TEXT("ver.par.patologia")),TEXT("tres salidas desde la lectura clínica"));
        foto(TEXT("paralelos_17_estudio"));
    }
    if(f==93)a.Tocar(TEXT("ver.par.intervencion"));
    if(f==96){ok(red(TEXT("fx_k_miopatia"),1),TEXT("farmacología en su propio contexto"));a.Tecla(EKeys::Escape);a.Tocar(TEXT("ver.par.patologia"));}
    if(f==99){ok(red(TEXT("k_miopatia"),1),TEXT("patología en su propio contexto"));a.Tecla(EKeys::Escape);a.Tocar(TEXT("ver.par.trabajo"));}
    if(f==102){ok(red(TEXT("taller_estudio_k_miopatia"),1),TEXT("lectura experimental en su contexto"));a.Tecla(EKeys::Escape);paso(50);}
    if(f==106){ok(d.Texto(TEXT("modo"))==TEXT("red"),TEXT("respuesta con retardo"));foto(TEXT("paralelos_18_retorno"));}
    if(f==107)paso(61);
    if(f==111){ok(d.Texto(TEXT("modo"))==TEXT("comparar")&&visible(TEXT("ver.par.canal.1")),TEXT("tres estados al minuto"));foto(TEXT("paralelos_19_tres"));}
    if(f==112)paso(70);
    if(f==116){ok(d.N==70&&d.Pin()==TEXT("r.filtrado"),TEXT("riñón y filtrado"));foto(TEXT("paralelos_20_renal"));}
    if(f==117)a.Tocar(TEXT("ver.par.tiempo"),1.);
    if(f==120){
        ok(d.N==123&&r.Pausa,TEXT("llegar al último paso por la barra"));
        foto(TEXT("paralelos_21_cierre"));
    }
    if(f==121){d.Aplicar(a,r.Total);ok(r.Fin&&r.Pausa,TEXT("cierre del audio"));a.Tocar(TEXT("ver.par.pausa"));}
    if(f==126){ok(!r.Pausa&&!r.Fin&&d.N==0,TEXT("reinicio"));foto(TEXT("paralelos_22_inicio"));}
    if(f==137)ok(d.N==0&&!r.Pausa,TEXT("ingreso por el botón de Comparar"));
    if(f==143)ok(pin(TEXT("esfuerzo"))&&r.Pausa,TEXT("acceso directo a dependencias"));
    if(f==148)ok(d.Indice&&d.Aviso.Len()>0&&r.Pausa,TEXT("minuto imposible lleva al índice, en pausa"));
}

