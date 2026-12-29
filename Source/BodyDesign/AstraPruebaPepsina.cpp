#include "AstraPepsina.h"
#include "AstraReto.h"
#include "AstraTaller.h"

void AstraEnsayaPepsina(FAstraAtlas& a,int32 f,TFunctionRef<void(bool,const FString&)> ver,TFunctionRef<void(const FString&)> foto){
    using L=FAstraProteinas;
    using P=FAstraPepsina;
    auto nombre=[](const TCHAR* t){return FString(TEXT("Enzimas del estómago   "))+t;};
    auto tiene=[&](const TCHAR* o){
        return a.Areas.ContainsByPredicate([&](const FAstraPick& q){
            return q.Codigo==o&&q.Caja.Left>=-.01&&q.Caja.Right<a.Ancho+1.&&q.Caja.Bottom<a.Alto+1.;
        });
    };
    if(f==0){
        if(a.Taller)AstraTaller::Cerrar(a);
        if(a.Proteinas)L::Cerrar(a,false);
        a.Ver(a.Indice.FindRef(TEXT("v_digestivo_acido")),0.);
        if(!a.Pausa)a.CambiarPausa();
        a.Ir(TEXT("pepsina"));
        ver(a.Proteinas&&a.Proteinas->Curso==TEXT("pepsina"),nombre(TEXT("barra de comandos")));
    }
    if(f==99){
        if(a.Proteinas)L::Cerrar(a,false);
        a.Ir(TEXT("1pso"));
    }
    if(f==103){
        if(a.Proteinas)L::Cerrar(a,false);
        a.Ir(TEXT("lipasa gastrica"));
    }
    if(f==107){
        if(a.Proteinas)L::Cerrar(a,false);
        a.Ir(TEXT("carga y ph"));
    }
    if(f==111){
        if(a.Proteinas)L::Cerrar(a,false);
        a.Ir(TEXT("actividad de la pepsina"));
    }
    if(f==117){
        if(a.Proteinas)L::Cerrar(a,false);
        a.Ver(a.Indice.FindRef(TEXT("p_aire")),0.);
        return;
    }
    if(!a.Proteinas||a.Proteinas->Curso!=TEXT("pepsina")){
        if(f==3||f==101||f==105||f==109||f==113)ver(false,nombre(TEXT("curso disponible después del cambio")));
        return;
    }
    auto& d=*a.Proteinas;
    auto ir=[&](int paso,double u=.77){
        if(!d.Inicio.IsValidIndex(paso-1)){ver(false,nombre(TEXT("paso inexistente")));return;}
        double x=d.Inicio[paso-1],y=d.Inicio.IsValidIndex(paso)?d.Inicio[paso]:d.Total;
        d.Posicionar(a,FMath::Lerp(x,y,u),false);
    };
    auto cerca=[&](double x){return FMath::Abs(d.Medida.Distancia-x)<.00004;};
    if(f==3){
        ver(d.Capitulo==TEXT("v_digestivo_acido")&&d.Inicio.Num()==66&&d.Fuentes.Num()==28&&d.PCM.Num()==FMath::RoundToInt(d.Total*22050.)*2,nombre(TEXT("66 pasos con voz y 28 referencias")));
        ver(tiene(TEXT("pr.ver.pepsina"))&&tiene(TEXT("pr.girar"))&&d.Es3D(),nombre(TEXT("anatomía inicial en el visor")));
        foto(TEXT("pepsina_01_estomago"));
    }
    if(f==4)ir(8);
    if(f==7){
        ver(FMath::Abs(d.PH-4.)<.0001&&P::Fraccion(4.)==.5&&tiene(TEXT("pr.valor.equilibrio")),nombre(TEXT("pH igual al pKa")));
        a.Tocar(TEXT("pr.valor.equilibrio"),1./6.);
    }
    if(f==9){
        ver(d.Ajuste&&d.Pausa&&d.Referencia()==6&&FMath::Abs(P::Fraccion(d.PH)-100./101.)<.0001,nombre(TEXT("protonación a pH 2")));
        foto(TEXT("pepsina_02_carga"));
        a.Tocar(TEXT("pr.valor.equilibrio"),5./6.);
    }
    if(f==11){
        ver(d.Ajuste&&FMath::Abs(P::Fraccion(d.PH)-1./101.)<.0001,nombre(TEXT("grupo negativo a pH 6")));
        ir(13);
    }
    if(f==14){
        ver(d.Notas.Num()>=4&&d.Es3D()&&!d.Ajuste,nombre(TEXT("desplegar y conservar la continuidad")));
        foto(TEXT("pepsina_03_cadena"));
    }
    if(f==15)ir(15);
    if(f==18){
        ver(tiene(TEXT("pr.pep.regla"))&&tiene(TEXT("pr.pep.complejo"))&&!P::Ocupada(d),nombre(TEXT("modelo humano libre")));
        foto(TEXT("pepsina_04_lobulos"));
    }
    if(f==19)ir(21,.38);
    if(f==22){
        ver(cerca(2.973365),nombre(TEXT("HOH 363 a OD1 de Asp 32")));
        foto(TEXT("pepsina_05_agua"));
    }
    if(f==23)ir(21,.77);
    if(f==25){
        ver(cerca(2.964456),nombre(TEXT("HOH 363 a OD2 de Asp 215")));
        d.Girar({13.,-5.});d.Acercar(1.);a.Tocar(TEXT("pr.pep.complejo"));
    }
    if(f==28){
        ver(d.Ajuste&&d.Pausa&&d.Manual&&d.Zoom>1.&&d.Referencia()==9&&P::Ocupada(d)&&cerca(2.688420),nombre(TEXT("comparación manual y distancia a Asp 215")));
        foto(TEXT("pepsina_06_pepstatina"));a.Tocar(TEXT("pr.pep.libre"));
    }
    if(f==31){
        ver(d.Referencia()==8&&!P::Ocupada(d)&&cerca(2.964456),nombre(TEXT("regreso sin mover la cámara")));
        a.Tocar(TEXT("pr.pep.regla"));
    }
    if(f==33){ver(!P::Reglas(d)&&d.Medida.Distancia==0.,nombre(TEXT("ocultar regla")));ir(30,.21);}
    if(f==36){ver(P::Ocupada(d)&&cerca(2.680765),nombre(TEXT("STA 4 a OD1 de Asp 32")));ir(24);}
    if(f==39){ver(d.Notas.Num()>=3&&d.Es3D(),nombre(TEXT("balance de hidrólisis")));foto(TEXT("pepsina_07_reaccion"));}
    if(f==40)ir(37);
    if(f==43){
        ver(!d.Es3D()&&!tiene(TEXT("pr.girar"))&&!tiene(TEXT("pr.pep.regla")),nombre(TEXT("lectura de un registro de absorbancia")));
        foto(TEXT("pepsina_08_lectura"));
    }
    if(f==44)ir(43);
    if(f==47){ver(!d.Es3D()&&d.Referencia()==14,nombre(TEXT("error estándar de la actividad recuperada")));foto(TEXT("pepsina_09_actividad"));}
    if(f==48)ir(47);
    if(f==51){ver(d.Es3D()&&d.Referencia()==19,nombre(TEXT("otra especie y otro estudio de plegamiento")));foto(TEXT("pepsina_10_plegado"));}
    if(f==52)ir(50,.19);
    if(f==55){
        ver(!P::SinTapa(d)&&tiene(TEXT("pr.pep.tapa")),nombre(TEXT("cubierta de la lipasa")));
        foto(TEXT("pepsina_11_lipasa"));
    }
    if(f==56)a.Tocar(TEXT("pr.pep.tapa"));
    if(f==59){
        ver(P::SinTapa(d)&&d.Ajuste&&d.Notas.Num()==3&&d.Referencia()==16,nombre(TEXT("tríada sin tapa, sin desplazar coordenadas")));
        foto(TEXT("pepsina_12_triada"));
    }
    if(f==60)a.Tocar(TEXT("pr.pep.tapa"));
    if(f==62){ver(!P::SinTapa(d)&&d.Notas.Num()>=1,nombre(TEXT("restaurar cubierta")));ir(52);}
    if(f==65){ver(!d.Es3D(),nombre(TEXT("principio del pH-stat")));foto(TEXT("pepsina_13_base"));}
    if(f==66)ir(55);
    if(f==69){ver(!d.Es3D(),nombre(TEXT("cota de 24 horas frente a minutos")));foto(TEXT("pepsina_14_duracion"));}
    if(f==70)ir(56);
    if(f==73){ver(!d.Es3D(),nombre(TEXT("señal de un anticuerpo")));foto(TEXT("pepsina_15_bandas"));}
    if(f==74)ir(61);
    if(f==77){ver(d.Es3D()&&d.Notas.Num()>=1,nombre(TEXT("bomba de la célula parietal")));foto(TEXT("pepsina_16_bomba"));}
    if(f==78)ir(62);
    if(f==81){ver(d.Es3D(),nombre(TEXT("regreso a la anatomía del esófago")));foto(TEXT("pepsina_17_sonda"));}
    if(f==82)ir(63);
    if(f==85){ver(!d.Es3D()&&d.Referencia()==25,nombre(TEXT("porcentajes del ensayo de Vela")));foto(TEXT("pepsina_18_porcentajes"));}
    if(f==86)ir(64);
    if(f==89){ver(!d.Es3D()&&tiene(TEXT("reto.abrir")),nombre(TEXT("comparar cantidades totales")));foto(TEXT("pepsina_19_episodios"));}
    if(f==90)a.Tocar(TEXT("reto.abrir"));
    if(f==93){
        ver(FAstraReto::Activo(a)&&tiene(TEXT("reto.siguiente")),nombre(TEXT("práctica guiada")));
        foto(TEXT("pepsina_20_pregunta"));
    }
    if(f==94)a.Tocar(TEXT("reto.volver"));
    if(f==96)ver(!FAstraReto::Activo(a)&&d.Frase==63,nombre(TEXT("regreso desde la práctica")));
    if(f==101)ver(d.Frase==26,nombre(TEXT("acceso por 1PSO")));
    if(f==105)ver(d.Frase==47,nombre(TEXT("acceso por lipasa")));
    if(f==109)ver(d.Frase==6,nombre(TEXT("acceso por pH")));
    if(f==113)ver(d.Frase==33,nombre(TEXT("acceso por actividad")));
}
