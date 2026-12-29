#include "AstraRed.h"
#include "AstraRelojCine.h"
#include "AstraPantalla.h"
#include "AstraPruebaEnlaceRed.inl"
#include "AstraEvidencia.h"

void AstraEnsayaZoom(FAstraAtlas&,int32,TFunctionRef<void(bool,const FString&)>,TFunctionRef<void(const FString&)>);
void AstraEnsayaParalelos(FAstraAtlas&,int32,TFunctionRef<void(bool,const FString&)>,TFunctionRef<void(const FString&)>);
void AstraEnsayaPepsina(FAstraAtlas&,int32,TFunctionRef<void(bool,const FString&)>,TFunctionRef<void(const FString&)>);
void AstraEnsayaSangre(FAstraAtlas&,int32,TFunctionRef<void(bool,const FString&)>,TFunctionRef<void(const FString&)>);
bool AstraEnsayaCaminos(FAstraAtlas& a,int32 f,TFunctionRef<void(bool,const FString&)> v,TFunctionRef<void(const FString&)> foto){
    if(f<186){AstraEnsayaParalelos(a,f,v,foto);return false;}
    f-=186;
    if(f<704){AstraEnsayaZoom(a,f,v,foto);return false;}
    f-=704;
    if(f<184){AstraEnsayaSangre(a,f,v,foto);return false;}
    f-=184;
    if(f<120){AstraEnsayaPepsina(a,f,v,foto);return false;}
    f-=120;
    using C=FAstraCaminos;
    if(f==0){
        a.Ver(a.Indice.FindRef(TEXT("p_barrera")),9.);
        if(!a.Pausa)a.CambiarPausa();
        a.Tecla(EKeys::F2);
        v(C::Activo(a),TEXT("Red de fuentes   carga local y tecla F2"));
        if(!C::Activo(a))return true;
        auto& r=a.Caminos->Red;
        v(r.Lista()&&r.ConVectores()&&r.Cantidad()==3418&&r.Enlaces()>=17322&&r.Referencias()>=1566,TEXT("Red de fuentes   fichas, conexiones y vectores"));
        int n=0;
        for(int j=0;j<=2247;j++)if(r.Nodo(FAstraRedLocal::IdPieza(j)))n++;
        v(n==2248,TEXT("Red de fuentes   piezas del atlas localizables"));
    }
    if(!a.Caminos)return true;
    auto& d=*a.Caminos;
    auto area=[&](const FString& k){return a.Areas.FindByPredicate([&](const FAstraPick& z){return z.Codigo==k;});};
    auto tocar=[&](const FString& k){
        if(auto* z=area(k)){
            auto u=z->Caja;return C::Pulsar(a,FVector2D(u.Left+(u.Right-u.Left)*.5,u.Top+(u.Bottom-u.Top)*.5));
        }
        return false;
    };
    if(f==6){
        v(d.Pos.Id==TEXT("p_barrera")&&d.Inicio==TEXT("p_barrera")&&d.Pos.Paso>0&&area(TEXT("red.ir"))&&
            area(TEXT("red.seccion.3"))&&d.Vinculos.Num()>0,TEXT("Red de fuentes   relaciones de la frase abierta"));
        foto(TEXT("navegar_01_origen"));
    }
    if(f==7)v(tocar(TEXT("red.seccion.1")),TEXT("Red de fuentes   ratón a pasos"));
    if(f==11){
        v(d.Pos.Hoja==1&&area(TEXT("red.paso.1")),TEXT("Red de fuentes   marcas del relato renal o respiratorio"));
        foto(TEXT("navegar_02_pasos"));
    }
    if(f==12){a.Tecla(EKeys::Three);}
    if(f==16){
        v(d.Pos.Hoja==2&&d.CantFuentes()>=4,TEXT("Red de fuentes   bibliografía de la barrera"));
        foto(TEXT("navegar_03_fuentes"));
    }
    if(f==17){
        v(tocar(TEXT("red.editar")),TEXT("Red de fuentes   entrada de otra consulta"));
        for(TCHAR u:FString(TEXT("7DHI")))C::Letra(a,u);
        a.Tecla(EKeys::Enter);a.Tocar(TEXT("red.filtro.talleres"));
    }
    if(f==22){
        v(d.VerConsulta&&d.Lista.Num()&&d.Pos.Id==TEXT("taller_molecula_p_bronquio")&&area(TEXT("red.buscar.0")),
          TEXT("Red de fuentes   receptor en 7DHI"));
        foto(TEXT("navegar_04_instrumento"));
    }
    if(f==24){
        d.Ver(TEXT("pieza:2242"));a.Tocar(TEXT("red.fijar"));d.Ver(TEXT("pieza:1590"));
        a.Tocar(TEXT("red.seccion.3"));a.Tocar(TEXT("red.anatomia"));
    }
    if(f==29){
        v(d.Camino.Num()==1&&d.Trayecto.Num()==2&&d.Trayecto[0]==TEXT("pieza:2242")&&
          d.Trayecto[1]==TEXT("pieza:1590")&&area(TEXT("red.ruta.1")),TEXT("Red de fuentes   camino entre el lóbulo y la vena"));
        foto(TEXT("navegar_05_circulacion"));
    }
    if(f==31){a.Tocar(TEXT("red.anatomia"));a.Tocar(TEXT("red.soltar"));d.Ver(TEXT("proteina_bomba"),34,1);}
    if(f==36){
        v(d.Pos.Paso==34&&d.Pos.Pag==6&&d.CantFuentes()>1&&area(TEXT("red.paso.33")),TEXT("Red de fuentes   llegada al paso 34 del esófago"));
        foto(TEXT("navegar_06_sonda"));
    }
    if(f==37){a.Tocar(TEXT("red.atras"));v(d.Pos.Id==TEXT("pieza:1590"),TEXT("Red de fuentes   historial hacia atrás"));a.Tocar(TEXT("red.adelante"));}
    if(f==39){v(d.Pos.Paso==34&&d.Pos.Hoja==1,TEXT("Red de fuentes   historial de paso y pestaña"));a.Tecla(EKeys::Escape);}
    if(f==43){
        v(!C::Activo(a)&&a.Cap().Id==TEXT("p_barrera")&&a.Pausa&&FMath::Abs(9.-a.Tiempo)<.01,TEXT("Red de fuentes   misma lección y posición tras cerrar"));
        a.Tocar(TEXT("grafo"));
    }
    if(f==47)v(tocar(TEXT("red.abrir"))&&C::Activo(a),TEXT("Red de fuentes   enlace desde el grafo de la simulación"));
    if(f==48){a.Tocar(TEXT("atras"));a.Tocar(TEXT("atras"));a.Tocar(TEXT("buscar"));}
    if(f==53){
        v(area(TEXT("red.abrir"))!=nullptr,TEXT("Red de fuentes   acceso en buscador"));
        a.Consulta=TEXT("red impedancia");a.Tocar(TEXT("consultar"));
    }
    if(f==58){
        v(C::Activo(a)&&d.Consulta==TEXT("impedancia")&&d.Lista.Num()&&d.Pos.Id==TEXT("proteina_bomba"),TEXT("Red de fuentes   consulta de impedancia"));
        foto(TEXT("navegar_07_busqueda"));
    }
    if(f==59){d.Ver(TEXT("estudio:m_anemia"));a.Tocar(TEXT("red.ir"));}
    if(f==65){
        v(!C::Activo(a)&&a.Panel==TEXT("aula.publicacion")&&a.Vinculo(TEXT("alteracion"))==TEXT("m_anemia"),TEXT("Red de fuentes   gráfico de anemia desde la red"));
        a.Tecla(EKeys::I);a.Tecla(EKeys::F2);
    }
    if(f==70){
        v(C::Activo(a)&&d.Inicio==TEXT("estudio:m_anemia")&&a.Evidencia,TEXT("Red de fuentes   el lector clínico abre el estudio correspondiente"));
        foto(TEXT("navegar_08_estudio"));
    }
    if(f==71){a.Tecla(EKeys::F2);a.Tecla(EKeys::Escape);a.Tocar(TEXT("atras"));a.Ver(a.Indice.FindRef(TEXT("p_aire")),0.);}
    if(f==74){a.Tecla(EKeys::F2);d.Ver(TEXT("pieza:2242"));d.Fijado=TEXT("p_aire");d.HallarCamino();a.Tocar(TEXT("red.seccion.3"));}
    if(f==78){foto(TEXT("navegar_09_camino"));v(C::Activo(a)&&d.Camino.Num()>0,TEXT("Red de fuentes   conexión entre clase y superficie"));}
    if(f==80){a.Tocar(TEXT("red.soltar"));a.Tocar(TEXT("red.cerrar"));}
    if(f==81){
        FString id,nota;int32 paso=0,previstas=0;
        int32 leidas=AstraRelojCine::Comprobar(d.Red,previstas);
        v(leidas==previstas&&leidas==5820,FString::Printf(TEXT("Reloj de vídeo   %d de %d destinos de voz en 30 películas"),leidas,previstas));
        v(AstraRelojCine::Resolver(d.Red,TEXT("00:00:00"),id,paso,nota)&&id==TEXT("p_aire")&&paso==1&&!nota.IsEmpty(),TEXT("Reloj de vídeo   apertura con aviso de transición"));
        v(AstraRelojCine::Resolver(d.Red,TEXT("D 06:36:59"),id,paso,nota)&&id==TEXT("taller_estudio_c_reserva")&&paso==15&&!nota.IsEmpty(),TEXT("Reloj de vídeo   crédito final y última lectura"));
        v(AstraRelojCine::Resolver(d.Red,TEXT("R00 01:21"),id,paso,nota)&&id.IsEmpty()&&paso==0&&!nota.IsEmpty(),TEXT("Reloj de vídeo   recorrido inexistente"));
        v(AstraRelojCine::Resolver(d.Red,TEXT("L05 09:60"),id,paso,nota)&&id.IsEmpty()&&!nota.IsEmpty(),TEXT("Reloj de vídeo   segundos fuera de rango"));
        v(AstraRelojCine::Resolver(d.Red,TEXT("D 06:37:01"),id,paso,nota)&&id.IsEmpty()&&!nota.IsEmpty(),TEXT("Reloj de vídeo   límite del documental"));
        v(!AstraRelojCine::Resolver(d.Red,TEXT("pieza:2242"),id,paso,nota)&&!AstraRelojCine::Resolver(d.Red,TEXT("estudio:m_anemia"),id,paso,nota),TEXT("Reloj de vídeo   no intercepta códigos del grafo"));
        a.Ir(TEXT("red r20 2:12"));
    }
    if(f==83){
        v(C::Activo(a)&&d.Pos.Id==TEXT("v_digestivo_acido")&&d.Pos.Paso==9&&d.Pos.Hoja==1&&d.Pos.Pag==1,TEXT("Reloj de vídeo   entrada desde la barra en el paso de desnaturalización"));
        foto(TEXT("reloj_01_proteina"));
    }
    if(f==84){d.ConsultaNueva(TEXT("D 05:26:07"));}
    if(f==85){v(d.Pos.Id==TEXT("v_digestivo_acido")&&d.Pos.Paso==9&&d.Lista.Num()==1,TEXT("Reloj de vídeo   misma frase en documental y recorrido"));a.Tocar(TEXT("red.ir"));}
    if(f==87){
        v(!C::Activo(a)&&a.Cap().Id==TEXT("v_digestivo_acido")&&d.Red.Paso(TEXT("v_digestivo_acido"),9)&&FMath::Abs(a.Tiempo-d.Red.Paso(TEXT("v_digestivo_acido"),9)->Inicio)<1.,TEXT("Reloj de vídeo   apertura del modelo en la frase elegida"));
        foto(TEXT("reloj_02_modelo"));
    }
    if(f==89){a.Ir(TEXT("red L05 05:54"));}
    if(f==91){v(C::Activo(a)&&d.Pos.Id==TEXT("proteina_falciforme")&&d.Pos.Paso==38&&d.Pos.Pag==7,TEXT("Reloj de vídeo   paso del laboratorio de difracción"));foto(TEXT("reloj_03_difraccion"));}
    if(f==92)d.ConsultaNueva(TEXT("R23 13:59"));
    if(f==93)a.Tecla(EKeys::Enter);
    if(f==94){v(C::Activo(a)&&d.Teclado&&d.Lista.Num()==0&&d.Aviso.Contains(TEXT("10:55")),TEXT("Reloj de vídeo   informa del límite sin saltar a otra clase"));foto(TEXT("reloj_04_limite"));}
    if(f==95)d.ConsultaNueva(TEXT("R04 00:01"));
    if(f==97)v(d.Pos.Id==TEXT("p_ramas")&&d.Pos.Paso==1&&d.Aviso.Len()>0,TEXT("Reloj de vídeo   una transición selecciona la siguiente clase"));
    if(f==98)d.ConsultaNueva(TEXT("L06 07:23"));
    if(f==100){
        v(d.Pos.Id==TEXT("proteina_pepsina")&&d.Pos.Paso==40,TEXT("Reloj de vídeo   separar exposición de actividad de la pepsina"));
        foto(TEXT("reloj_05_pepsina"));
    }
    if(f==101)d.ConsultaNueva(TEXT("¿Puedo dejar de tomar mi omeprazol?"));
    if(f==103){
        v(d.Teclado&&!d.Lista.Num()&&d.Aviso.Contains(TEXT("Material educativo"))&&area(TEXT("red.ejemplo.proteina_bomba")),TEXT("Red de fuentes   distinguir una consulta personal de una explicación"));
        foto(TEXT("navegar_10_educacion"));
    }
    if(f==104)tocar(TEXT("red.ejemplo.proteina_bomba"));
    if(f==106){
        v(d.Pos.Id==TEXT("proteina_bomba")&&d.Lista.Num()&&!d.Teclado,TEXT("Red de fuentes   acceso docente a la bomba gástrica"));
        d.ConsultaNueva(TEXT("¿Cómo se mide la actividad de la pepsina?"));
        v(d.Lista.Num()>0&&!d.Teclado,TEXT("Red de fuentes   búsqueda sobre actividad de la pepsina"));
    }
    if(f==107)d.ConsultaNueva(TEXT("¿Cómo se une el omeprazol a la bomba gástrica?"));
    if(f==108)v(d.Lista.Num()>0&&!d.Teclado,TEXT("Red de fuentes   búsqueda sobre el mecanismo del omeprazol"));
    if(f==109){a.Tocar(TEXT("red.cerrar"));a.Ver(a.Indice.FindRef(TEXT("p_aire")),0.);}
    return f>=113?AstraPruebaEnlaceRed::Paso(a,d.Red,f-113,v,foto,true):false;
}
