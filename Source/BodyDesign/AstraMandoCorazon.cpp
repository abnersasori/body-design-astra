#include "AstraEstudioCorazon.h"
#include "AstraOperacion.h"
#include "AstraPantalla.h"
#include "AstraPaseos.h"
#include "AstraRelato.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Misc/Paths.h"

using FCardio=FAstraEstudioCorazon;
#include "AstraMemoriaCardio.inl"
TSharedPtr<FCardio> FCardio::De(A& a){
    if(!a.Vista||!a.Vista->Libro||!a.Vista->Libro->Activo(*a.Vista))return nullptr;
    return a.Vista->Libro->Corazon;
}
bool FCardio::Cargar(){
    using namespace AstraDatos;
    auto raiz=Leer(TEXT("origenes/cardiologia.json"));
    if(!raiz||!raiz->HasField(TEXT("nodos")))return false;
    for(const auto& it:raiz->GetArrayField(TEXT("nodos"))){
        auto j=it->AsObject();if(!j)return false;
        Nodo n;
        n.Orden=j->GetIntegerField(TEXT("orden"));n.Grupo=j->GetIntegerField(TEXT("grupo"));n.Nivel=j->GetIntegerField(TEXT("nivel"));
        n.Id=Cadena(j,TEXT("id"));n.Familia=Cadena(j,TEXT("familia"));
        n.Titulo=Cadena(j,TEXT("titulo"));n.Pregunta=Cadena(j,TEXT("pregunta"));
        n.Corto=Cadena(j,TEXT("corto"));n.Detalle=Cadena(j,TEXT("detalle"));n.Limite=Cadena(j,TEXT("limite"));
        j->TryGetNumberField(TEXT("inicio"),n.Inicio);j->TryGetNumberField(TEXT("fin"),n.Fin);
        j->TryGetStringArrayField(TEXT("fuentes"),n.Fuentes);
        j->TryGetStringArrayField(TEXT("puntos"),n.Puntos);
        j->TryGetStringArrayField(TEXT("relaciones"),n.Relaciones);
        if(n.Orden!=Nodos.Num()||n.Grupo<0||n.Grupo>4||n.Id.IsEmpty()||Indice.Contains(n.Id))return false;
        Indice.Add(n.Id,n.Orden);Nodos.Add(MoveTemp(n));
    }
    if(Nodos.Num()<2)return false;
    for(const auto& n:Nodos)for(const auto& k:n.Relaciones)if(!Indice.Contains(k))return false;
    Tiempos.Init(-1.,Nodos.Num());
    auto info=Leer(TEXT("origenes/libro_corazon.json"));
    int global=0;
    if(info&&info->HasField(TEXT("marcas")))for(const auto& it:info->GetArrayField(TEXT("marcas"))){
        auto m=it->AsObject();if(!m)continue;
        int i=m->GetIntegerField(TEXT("plano"))-1000;
        if(!Tiempos.IsValidIndex(i)||Cadena(m,TEXT("pista"))!=Nodos[i].Id)return false;
        auto& n=Nodos[i];
        const double momento=m->GetNumberField(TEXT("inicio"));
        if(Tiempos[i]<0.){Tiempos[i]=momento;n.Primera=global;}
        if(n.Primera+n.Frases.Num()!=global)return false;
        n.Inicios.Add(momento);n.Frases.Add(Cadena(m,TEXT("texto")));++global;
    }
    return true;
}
bool FCardio::Abrir(A& a,D& d){
    if(d.Libro&&d.Libro->Corazon)return true;
    auto s=MakeShared<FCardio>();
    if(!s->Cargar())return false;
    if(d.Relato)AstraPaseos::Cancelar(a);
    if(d.Libro)d.Libro->Retirar(a,d);
    auto f=MakeShared<FAstraLibroFocal>();
    f->Zona=TEXT("corazon");f->Corazon=s;f->Visible=f->Libre=true;
    f->Nivel=f->Objetivo=1.;f->Id=1945;d.Libro=f;
    d.Contexto=true;d.IdPieza=1945;d.Pos=d.Destino=1.;d.Reproduce=false;d.Periodo=-1;
    s->Cambiar(d,0,false);return true;
}
bool FCardio::Comando(A& a,const FString& q){
    const bool clase=q==TEXT("clase corazon")||q==TEXT("viaje corazon");
    if(a.Grabador||!(clase||q==TEXT("corazon")||q==TEXT("infarto")||q==TEXT("infarto ya")||q.StartsWith(TEXT("corazon "))))return false;
    if(!a.Indice.Contains(TEXT("c_pulso")))return false;
    if(!a.InicioListo)a.Ver(0);
    if(a.Panel==TEXT("buscar")){a.Consulta.Reset();a.Tocar(TEXT("atras"));}
    if(!De(a)){
        if(a.Vista)AstraPerspectiva::Cerrar(a,false);
        const bool prev=a.Silenciar;a.Silenciar=true;a.Ver(a.Indice.FindRef(TEXT("c_pulso")));a.Silenciar=prev;a.Pausa=true;
        AstraPerspectiva::Orden(a,TEXT("ver.ubicacion"));
        if(!a.Vista||!Abrir(a,*a.Vista))return false;
    }
    auto s=De(a);if(!s)return false;
    FString nombre=q==TEXT("infarto ya")?TEXT("trombo"):q==TEXT("infarto")?TEXT("rotura"):q.StartsWith(TEXT("corazon "))?q.Mid(8):TEXT("pulmon");
    nombre.TrimStartAndEndInline();nombre.ReplaceInline(TEXT(" "),TEXT("_"));
    if(const auto* n=s->Indice.Find(nombre))s->Navegar(a,*a.Vista,*n);
    else {s->HojaDe(*a.Vista,4);s->Entrada=q.Mid(8);s->Buscar(a,*a.Vista);}
    if(clase)s->Voz(a,*a.Vista,true);
    return true;
}
void FCardio::Inicio(D& d){
    d.Giro=d.Elevacion=0.;Pieza.Reset();Zoom=Aumento=1.;Centro=0.;Marcador=-1;FaseManual=-1.;
}
void FCardio::Cambiar(D& d,int n,bool recordar){
    if(!Nodos.IsValidIndex(n))return;
    if(recordar&&Actual>=0&&Actual!=n)Recordar(Guardar(d));
    ConHoja=false;
    Anterior=Actual;Actual=n;Inicio(d);
    const int k=N().Nivel;
    Tiempo=Progreso=0.;FraseLocal=-1;FraseContinua=0.;Senalado.Reset();Hoja=0;Consulta=Copia=Parado=false;
    Rotulos=Visible=Vasos=Via=true;Exterior=Es(TEXT("corte"))&&k==0;
    ConSoporte=false;Mensaje.Reset();Capa=-1;Profundidad=0.;Vecinas=true;VistaXa=-1;VistaCiclo=-1;
    d.Reproduce=false;d.Libro->Nombre=true;
    ModeloCa=Es(TEXT("canal"))&&(k==0||k==3||k==1)?1:0;COX=Es(TEXT("farmaco"))||Es(TEXT("xa"))?.72:0.;
    Carga=Es(TEXT("ciclo"))&&k==7?1.42:1.;Dano=Es(TEXT("lesion"))?.43:0.;Oxigeno=.98;
    Hto=Es(TEXT("viscosidad"))?.56:.45;Calcio=1.2;
    Trauma=Es(TEXT("oct"))?(k==0?0.:k==1?.33:.56):Es(TEXT("coronaria"))?(k<3?0.:k==3?.33:k==4?.56:1.):0.;
    PlanoOCT=0;VentanaOCT=0;ImagenReal=Es(TEXT("oct"))&&k==3;
    if(Es(TEXT("confocal"))){Micro.PasoActual=-1;Micro.Etapa(k,.5);}
    if(Es(TEXT("ecg")))Electro.Etapa(k);
    if(Es(TEXT("clinica")))Caso.Etapa(k);
    if(Es(TEXT("abdomen"))){Abdomen.Etapa(k);Abdomen.Pausa(true);Abdomen.Tiempo(FMath::Lerp(N().Inicio,N().Fin,.57));}
    if(Es(TEXT("xenium"))){
        Espacial=FAstraXenium();
        Espacial.Muestra(k>=2?TEXT("histologia"):TEXT("corazon"));Espacial.Orden(TEXT("ver.xen.todo"),0.);
        if(k<2){
            Espacial.Orden(TEXT("ver.xen.paso.")+FString::FromInt(k==1?3:0),0.);
            if(k==1)Espacial.Orden(TEXT("ver.xen.leer"),0.);
        }else Espacial.Orden(k==2?TEXT("ver.xen.agudo"):TEXT("ver.xen.reinfarto"),0.);
    }
}
void FCardio::Navegar(A& a,D& d,int n,bool recordar){
    if(!Nodos.IsValidIndex(n))return;
    if(recordar&&Actual>=0&&(Actual!=n||d.Relato))Recordar(Guardar(d));
    if(d.Relato)AstraPaseos::Cancelar(a);
    d.Libro->Libre=true;d.Libro->Guia=false;
    Cambiar(d,n,false);
}
void FCardio::Aplicar(D& d,const FAstraRelato& r){
    auto& f=*d.Libro;
    if(!f.Guion.IsValidIndex(r.Frase))return;
    const auto& m=f.Guion[r.Frase];int n=m.Plano-1000;
    if(!Nodos.IsValidIndex(n))return;
    if(Actual!=n||r.T<Comienzo-.001)Cambiar(d,n,false);
    // Una toma puede comenzar en cualquier capítulo, incluso al seekear hacia atrás.
    Anterior=n-1;
    int primera=r.Frase;
    while(primera>0&&f.Guion[primera-1].Plano==m.Plano)--primera;
    const int frase=r.Frase-primera;
    const double siguiente=f.Guion.IsValidIndex(r.Frase+1)?f.Guion[r.Frase+1].Inicio:r.Total;
    FraseContinua=frase+FMath::Clamp((r.T-m.Inicio)/FMath::Max(.001,siguiente-m.Inicio),0.,1.);
    if(FraseLocal!=frase){
        FraseLocal=frase;
        Senalado=N().Puntos.IsValidIndex(frase)?N().Puntos[frase]:FString();
        if(Es(TEXT("xa")))VistaXa=frase<10||frase>=27?-1:frase<16?0:frase<19?1:2;
        if(Es(TEXT("xenium"))&&N().Nivel==0){
            const int paso=frase<9?0:frase<12?1:2;
            Espacial.Orden(TEXT("ver.xen.paso.")+FString::FromInt(paso),0.);
        }
        if(Es(TEXT("xenium"))&&N().Nivel==1){
            Espacial.Orden(TEXT("ver.xen.paso.3"),0.);
            if(frase>=15){
                Espacial.Orden(TEXT("ver.xen.comparar"),0.);
                if(frase>=18)Espacial.Orden(TEXT("ver.xen.calculo"),0.);
            }else if(frase>=10)Espacial.Orden(TEXT("ver.xen.leer"),0.);
        }
        if(n==4)ConSoporte=frase>=6&&frase<=9;
    }
    Comienzo=Tiempos[n];Fin=n+1<Tiempos.Num()&&Tiempos[n+1]>Comienzo?Tiempos[n+1]:r.Total;
    Tiempo=FMath::Max(0.,r.T-Comienzo);Progreso=FMath::Clamp(Tiempo/FMath::Max(.001,Fin-Comienzo),0.,1.);
    d.Giro=d.Elevacion=0.;f.T=r.T;f.Guia=true;
    if(Es(TEXT("clinica")))Caso.Guiar(FraseContinua);
    if(Es(TEXT("ecg")))Electro.Guiar(FraseContinua);
    if(n==26)Profundidad=FMath::Clamp((FraseContinua-3.18)/5.53,0.,1.);
    if(Es(TEXT("confocal"))){if(Micro.Tipo==4)Micro.PasoActual=-1;Micro.Etapa(N().Nivel,Progreso);}
    if(Es(TEXT("abdomen")))Abdomen.Tiempo(FMath::Lerp(N().Inicio,N().Fin-.018,Progreso));
    if(Es(TEXT("canal"))&&N().Nivel==4){
        int i=r.Frase;while(i>0&&f.Guion[i-1].Plano==m.Plano)--i;
        if(f.Guion.IsValidIndex(i+16)&&f.Guion[i+16].Plano==m.Plano)
            Calcio=1.20-.60*FMath::SmoothStep(f.Guion[i+14].Inicio,f.Guion[i+16].Inicio,r.T);
    }
    if(Es(TEXT("oct"))){
        int i=r.Frase;while(i>0&&f.Guion[i-1].Plano==m.Plano)--i;
        const int j=r.Frase-i;
        Anatomia=N().Nivel==0?j<3:N().Nivel==1?j<4:N().Nivel==2?j==4:false;
        ImagenReal=N().Nivel==3;VentanaOCT=0;
    }
    if(Es(TEXT("electrodos"))){
        int i=r.Frase;while(i>0&&f.Guion[i-1].Plano==m.Plano)--i;
        Contacto=FMath::Clamp(r.Frase-i,0,9);
    }
    if(Es(TEXT("farmaco"))||Es(TEXT("xa")))COX=.78*FMath::SmoothStep(.27,.53,Progreso);
    if(Es(TEXT("lesion"))&&N().Nivel==11)Dano=.43*FMath::SmoothStep(.15,.42,Progreso);
    if(Es(TEXT("ciclo"))&&N().Nivel==7)Carga=1.+.42*FMath::SmoothStep(4.82,6.08,FraseContinua);
}
void FCardio::MoverVoz(A& a,D& d,double t){
    if(!d.Relato)return;
    auto& r=*d.Relato;r.T=FMath::Clamp(t,0.,r.Total-.04);r.Frase=0;
    for(int i=1;i<r.Inicio.Num()&&r.Inicio[i]<=r.T;i++)r.Frase=i;
    r.Fin=r.Pausa=false;d.Libro->Libre=false;
    d.Libro->Aplicar(d,r);r.Sonar(a);
}
void FCardio::Voz(A& a,D& d,bool iniciar){
    Hoja=0;Consulta=false;
    const bool punto=!iniciar&&d.Libro->Libre&&ConRecorrido()&&N().Inicios.IsValidIndex(FraseLocal);
    if(!d.Relato||d.Relato->Fin||iniciar){
        const double inicio=iniciar?0.:punto?N().Inicios[FraseLocal]:Tiempos[Actual];
        if(inicio<0.||!d.Libro->CargarVoz(a,d,TEXT("libro_corazon"),inicio))Mensaje=TEXT("Este apartado todavía no tiene voz instalada.");
    }else if(d.Libro->Libre){
        Inicio(d);MoverVoz(a,d,punto?N().Inicios[FraseLocal]:d.Relato->T);
    }else AstraPaseos::Orden(a,TEXT("paseo.aprender"));
}
void FCardio::IndiceDe(int g){
    Grupo=g;Salto=0;Lista.Reset();
    for(const auto& n:Nodos)if(g<0||n.Grupo==g)Lista.Add(n.Orden);
    const int pos=Lista.Find(Actual);if(pos>=0)Salto=(pos/10)*10;
}
void FCardio::HojaDe(D& d,int tipo){
    // Un índice o una búsqueda es una pausa temporal. Mantener el plano del relato mientras se lee.
    if(tipo&&!ConHoja){
        ParadoAnterior=Parado;Parado=true;ConHoja=true;
        PausaAnterior=d.Relato&&d.Relato->Pausa;
        if(d.Relato){
            d.Relato->Pausa=true;
            if(d.Relato->Audio.IsValid())d.Relato->Audio->SetPaused(true);
        }
    }else if(!tipo&&ConHoja){
        ConHoja=false;Parado=ParadoAnterior;
        if(d.Relato){
            d.Relato->Pausa=PausaAnterior;
            if(d.Relato->Audio.IsValid())d.Relato->Audio->SetPaused(PausaAnterior);
        }
    }
    Hoja=tipo;Consulta=tipo==4;Copia=false;Mensaje.Reset();
}
double FCardio::InicioDeFrase(const FAstraResultadoCardio& r)const{
    if(!Nodos.IsValidIndex(r.Orden)||r.Plano!=1000+r.Orden)return -1.;
    const auto& destino=Nodos[r.Orden];
    if(destino.Id!=r.Id||destino.Primera<0||!destino.Frases.IsValidIndex(r.FraseLocal)||
       r.FraseGlobal!=destino.Primera+r.FraseLocal||!destino.Frases[r.FraseLocal].Equals(r.TextoRelato,ESearchCase::CaseSensitive))return -1.;
    return destino.Inicios[r.FraseLocal];
}
void FCardio::Buscar(A& a,D& d){
    Entrada=Entrada.TrimStartAndEnd().Left(300);Resultado=0;
    if(Entrada.IsEmpty()){Mensaje=TEXT("Escribí una pregunta o pegala con Ctrl + V.");return;}
    Mensaje.Reset();
    const FString q=AstraNormaliza(Entrada);
    if(!Preflight){
        const bool codigo=q.StartsWith(TEXT("corazon "));
        FString clave=q==TEXT("infarto ya")?TEXT("trombo"):q==TEXT("infarto")?TEXT("rotura"):codigo?q.Mid(8):TEXT("");
        clave.TrimStartAndEndInline();clave.ReplaceInline(TEXT(" "),TEXT("_"));
        if(const int* n=Indice.Find(clave)){Navegar(a,d,*n);return;}
        if(q==TEXT("corazon")||q==TEXT("clase corazon")||q==TEXT("viaje corazon")){
            Navegar(a,d,0);if(q!=TEXT("corazon"))Voz(a,d,true);return;
        }
        if(q==TEXT("espalda")||q==TEXT("espalda fibras")||q==TEXT("espalda antes")||q==TEXT("trapecio")||
            q==TEXT("dorso")||q==TEXT("clase renal")||q==TEXT("clase ojo")){
            HojaDe(d,0);
            a.Ir(q);return;
        }
    }
    if(!Busqueda.Enviar(Entrada,N().Id,6,Preflight))Mensaje=Busqueda.Error;
}
bool FCardio::Escribir(A& a,TCHAR c){
    auto s=De(a);if(!s||!s->Consulta)return false;
    if(c>=32&&c!=127&&s->Entrada.Len()<300)s->Entrada.AppendChar(c);
    return true;
}
bool FCardio::Teclado(A& a,const FKey& k,bool control){
    auto s=De(a);
    if(!s)return false;
    if(k==EKeys::F4){s->HojaDe(*a.Vista,s->Hoja==4?0:4);return true;}
    if(!s->Consulta)return false;
    if(k==EKeys::Escape)s->HojaDe(*a.Vista,0);
    else if(k==EKeys::Enter)s->Buscar(a,*a.Vista);
    else if(k==EKeys::BackSpace&&!s->Entrada.IsEmpty())s->Entrada.LeftChopInline(1);
    else if(k==EKeys::Delete)s->Entrada.Reset();
    else if(k==EKeys::V&&control){
        FString t;FPlatformApplicationMisc::ClipboardPaste(t);t.ReplaceInline(TEXT("\n"),TEXT(" "));t.ReplaceInline(TEXT("\r"),TEXT(" "));
        s->Entrada=t.TrimStartAndEnd().Left(300);
    }
    return true;
}


bool FCardio::Orden(A& a,D& d,const FString& k,double u){
    if(k==TEXT("ver.cerrar")||k==TEXT("atras"))return false;
    if(k==TEXT("ver.girar"))return true;
    if(k==TEXT("ver.doble"))return Rueda(a,d,1.);
    if(k.StartsWith(TEXT("paseo.")))return false;
    if(!k.StartsWith(TEXT("ver.cor."))){
        if(Hoja)return true;
        if(!k.StartsWith(TEXT("ver.")))return false;
        d.Libro->Detener(d);
        if(Es(TEXT("confocal"))){
            if(k==TEXT("ver.mic.a")||k==TEXT("ver.mic.b")){
                const int nivel=N().Nivel%8+(k==TEXT("ver.mic.b")?8:0);
                for(const auto& n:Nodos)if(n.Familia==TEXT("confocal")&&n.Nivel==nivel){
                    const bool rev=Micro.Tipo==4;Navegar(a,d,n.Orden);if(rev){Micro.Tipo=4;Micro.Errores=true;}return true;}
            }
            if(k.StartsWith(TEXT("ver.mic.tipo."))){
                const int tipo=FMath::Clamp(FCString::Atoi(*k.Mid(13)),0,4);
                const int nivel=Micro.Serie==160130?8:0;
                for(const auto& n:Nodos)if(n.Familia==TEXT("confocal")&&n.Nivel==nivel+(tipo==4?6:tipo?4+tipo:1)){
                    int z=Micro.Z,modo=Micro.Modo;Navegar(a,d,n.Orden);Micro.Z=z;Micro.Modo=modo;
                    Micro.Tipo=tipo;Micro.Errores=tipo>0;return true;
                }
            }
            return Micro.Orden(k,u);
        }
        if(Es(TEXT("ecg"))){
            Electro.Manual();
            bool ok=Electro.Orden(k,u);
            if(ok&&Electro.PasoActual()!=N().Nivel)Navegar(a,d,Indice.FindRef(TEXT("ecg_")+FString::FromInt(Electro.PasoActual())));
            return ok;
        }
        if(Es(TEXT("xenium"))){
            if(k==TEXT("ver.xen.he")||k==TEXT("ver.xen.agudo")||k==TEXT("ver.xen.reinfarto")||k==TEXT("ver.xen.mapa")){
                auto id=k==TEXT("ver.xen.mapa")?TEXT("tejido_arn"):k==TEXT("ver.xen.reinfarto")?TEXT("cicatriz"):TEXT("histologia");
                if(Indice.Contains(id)){Navegar(a,d,Indice.FindRef(id));return true;}
            }
            return Espacial.Orden(k,u);
        }
        if(Es(TEXT("clinica"))){
            Caso.Manual();
            if(!Caso.Orden(k,u))return false;
            if(Caso.PasoActual()!=N().Nivel)Navegar(a,d,Indice.FindRef(TEXT("clinica_")+FString::FromInt(Caso.PasoActual())));
            return true;
        }
        if(Es(TEXT("abdomen"))){
            if(!Abdomen.Orden(k,u))return false;
            int nuevo=Abdomen.Etapa();
            if(nuevo!=N().Nivel){
                auto id=TEXT("abdomen_")+FString::FromInt(nuevo);
                if(Indice.Contains(id)){Actual=Indice.FindRef(id);Inicio(d);}
            }
            return true;
        }
        return false;
    }
    const FString q=k.Mid(8);
    auto sufijo=[&](int i){return FCString::Atoi(*q.Mid(i));};
    if(q==TEXT("cerrar"))HojaDe(d,0);
    else if(q==TEXT("indice")){IndiceDe(-1);HojaDe(d,1);}
    else if(q.StartsWith(TEXT("grupo."))){IndiceDe(sufijo(6));HojaDe(d,1);}
    else if(q==TEXT("veroct")&&Es(TEXT("coronaria"))&&N().Nivel>=2&&N().Nivel<6){
        // El control de etapa manda. Conservá también los valores intermedios
        // del deslizador al pasar al corte. El caso clínico tiene origen propio.
        const double etapaLocal=Trauma;
        const FString destinoLocal=etapaLocal<.16?TEXT("oct_normal"):etapaLocal<.45?TEXT("oct_placa"):
            etapaLocal<.84?TEXT("oct_rotura"):TEXT("oct_real");
        if(const auto* siguienteLocal=Indice.Find(destinoLocal)){
            const int objetivoLocal=*siguienteLocal;
            Navegar(a,d,objetivoLocal);
            Trauma=etapaLocal;
        }
    }
    else if(q==TEXT("ficha"))HojaDe(d,2);
    else if(q==TEXT("base"))HojaDe(d,6);
    else if(q==TEXT("fuentes")){Salto=0;HojaDe(d,3);}
    else if(q==TEXT("buscar"))HojaDe(d,4);
    else if(q==TEXT("consulta"))Buscar(a,d);
    else if(q==TEXT("detener"))Busqueda.Cancelar();
    else if(q==TEXT("estudiar")||q==TEXT("ampliar")){Preflight=q==TEXT("ampliar");if(!Entrada.IsEmpty()&&!Busqueda.Ocupada())Buscar(a,d);}
    else if(q==TEXT("borrar"))Entrada.Reset();
    else if(q==TEXT("pregunta"))Entrada=N().Pregunta;
    else if(q==TEXT("copiar")){
        FString t=N().Titulo+TEXT("\n")+N().Pregunta+TEXT("\n")+N().Detalle+TEXT("\n")+N().Limite+TEXT("\n");
        for(const auto& b:N().Fuentes)t+=TEXT("\n")+b;
        t+=TEXT("\n\nAnatomy Astra  ·  corazon ")+N().Id;FPlatformApplicationMisc::ClipboardCopy(*t);Copia=true;
    }else if(q.StartsWith(TEXT("url."))){
        int i=sufijo(4);if(N().Fuentes.IsValidIndex(i)){FPlatformApplicationMisc::ClipboardCopy(*N().Fuentes[i]);Copia=true;}
    }else if(q.StartsWith(TEXT("res."))){
        const int i=sufijo(4);if(Busqueda.Resultados.IsValidIndex(i))Resultado=i;
    }else if(q==TEXT("escuchar")&&Busqueda.Resultados.IsValidIndex(Resultado)){
        const auto& r=Busqueda.Resultados[Resultado];
        const double marca=InicioDeFrase(r);
        if(marca<0.)Mensaje=TEXT("La frase ya cambió. Consultá la versión actual del tema.");
        else{
            // Solo sustituir la escena y su historial una vez abiertos los datos y el audio.
            auto previo=Guardar(d);
            if(d.Libro->CargarVoz(a,d,TEXT("libro_corazon"),marca)){
                Recordar(MoveTemp(previo));
                Cambiar(d,r.Orden,false);
                Aplicar(d,*d.Relato);
            }else{
                HojaDe(d,4);Mensaje=TEXT("La voz de esta versión no está disponible.");
            }
        }
    }else if(q==TEXT("destino")&&Busqueda.Resultados.IsValidIndex(Resultado)){
        const auto& r=Busqueda.Resultados[Resultado];
        if(r.Comando.StartsWith(TEXT("corazon "))&&Indice.Contains(r.Comando.Mid(8)))Navegar(a,d,Indice.FindRef(r.Comando.Mid(8)));
        else if(r.Comando.StartsWith(TEXT("bypass "))){
            const auto resultado=r;
            if(FAstraOperacion::Cargar(a)){
                HojaDe(d,0);a.Operacion->Derivar(a,resultado.Comando,resultado.FraseOperacion);
                auto& op=*a.Operacion;
                const int32 i=op.FiguraDe(resultado);
                if(i!=INDEX_NONE&&FAstraOperacion::Activa(a)&&op.N().Id==resultado.Id){
                    op.Menu(a,TEXT("figuras"));op.Figura=i;op.ConsultaExterna=true;
                }
            }
            return true;
        }else if(r.Comando.StartsWith(TEXT("red "))&&r.Comando.Len()<=120){
            const FString txt=r.Comando;HojaDe(d,0);a.Ir(txt);
        }else Mensaje=TEXT("Este destino ya no figura en la biblioteca.");
    }else if(q.StartsWith(TEXT("ir.")))Navegar(a,d,sufijo(3));
    else if(q==TEXT("vinculos"))HojaDe(d,5);
    else if(q==TEXT("anterior")||q==TEXT("siguiente"))Navegar(a,d,Actual+(q==TEXT("anterior")?-1:1));
    else if(q==TEXT("volver")){
        if(!Recuerdo.IsEmpty())Recuperar(a,d,Recuerdo.Pop(EAllowShrinking::No));
        else if(Actual>0)Navegar(a,d,Actual-1,false);
    }else if(q==TEXT("pag-")||q==TEXT("pag+")){
        int num=Hoja==3?N().Fuentes.Num():Lista.Num();
        Salto=FMath::Clamp(Salto+(q==TEXT("pag+")?10:-10),0,10*FMath::Max(0,(num-1)/10));
    }else if(q==TEXT("voz"))Voz(a,d);
    else if(q==TEXT("curso"))Voz(a,d,true);
    else if(q==TEXT("aj.voz")&&d.Relato)MoverVoz(a,d,u*d.Relato->Total);
    else if(q==TEXT("frase-")||q==TEXT("frase+")){
        if(d.Relato)AstraPaseos::Orden(a,q==TEXT("frase-")?TEXT("paseo.menos"):TEXT("paseo.mas"));
    }else if(q==TEXT("rotulos"))Rotulos=!Rotulos;
    else if(q==TEXT("ignorar"))return true;
    else{
        d.Libro->Detener(d);
        if(q==TEXT("reposo"))Parado=!Parado;
        else if(q==TEXT("centro"))Inicio(d);
        else if(q==TEXT("reset"))Cambiar(d,Actual,false);
        else if(q==TEXT("mas")||q==TEXT("menos"))return Rueda(a,d,q==TEXT("mas")?1.:-1.);
        else if(q==TEXT("trayecto"))Via=!Via;
        else if(q==TEXT("corte")){Exterior=!Exterior;Inicio(d);}
        else if(q==TEXT("soporte")){ConSoporte=!ConSoporte;Capa=-1;}
        else if(q==TEXT("vasos"))Vasos=!Vasos;
        else if(q==TEXT("real")){
            ImagenReal=true;VentanaOCT=0;FraseLocal=-1;FraseContinua=0.;
        }
        else if(q.StartsWith(TEXT("lecturaoct."))&&ImagenReal&&Es(TEXT("oct"))){
            const int marcaOCT=FMath::Clamp(sufijo(11),1,3);
            VentanaOCT=VentanaOCT==marcaOCT?0:marcaOCT;
            FraseLocal=-1;FraseContinua=0.;
        }
        else if(q==TEXT("anatomia")||q==TEXT("simular")){ImagenReal=false;VentanaOCT=0;Anatomia=q==TEXT("anatomia");}
        else if(q==TEXT("contorno"))Anatomia=!Anatomia;
        else if(q.StartsWith(TEXT("vena."))){FraseLocal=-1;Senalado.Reset();Vena=FMath::Clamp(sufijo(5),0,3);Inicio(d);}
        else if(q.StartsWith(TEXT("ca.")))ModeloCa=FMath::Clamp(sufijo(3),0,2);
        else if(q.StartsWith(TEXT("contacto."))){Contacto=FMath::Clamp(sufijo(9),0,9);Inicio(d);}
        else if(q.StartsWith(TEXT("oct.")))PlanoOCT=FMath::Clamp(sufijo(4),-1,1);
        else if(q.StartsWith(TEXT("id."))){
            const int i=sufijo(3);
            if(d.Libro->Anclas.IsValidIndex(i)){
                if(Marcador==i)Inicio(d);
                else {Marcador=i;Pieza=d.Libro->Anclas[i].Texto;Destino=d.Libro->Anclas[i].Ancla;Zoom=1.;}
            }
        }else if(q==TEXT("aj.carga"))Carga=.70+.95*u;
        else if(q==TEXT("aj.oxigeno"))Oxigeno=.65+.35*u;
        else if(q==TEXT("aj.dano"))Dano=.58*u;
        else if(q==TEXT("aj.latido")){FaseManual=.79999*u;Parado=true;}
        else if(q==TEXT("aj.flujo"))Hto=.35+.25*u;
        else if(q==TEXT("aj.cox")){FraseLocal=-1;Senalado.Reset();COX=u;}
        else if(q==TEXT("aj.trauma"))Trauma=u;
        else if(q==TEXT("vecinas")){Vecinas=!Vecinas;Inicio(d);}
        else if(q==TEXT("aj.tejido")){Profundidad=u;Inicio(d);Exterior=false;}
        else if(q.StartsWith(TEXT("mira."))){VistaCiclo=FMath::Clamp(sufijo(5),0,7);Inicio(d);Exterior=false;}
        else if(q.StartsWith(TEXT("xa."))){VistaXa=FMath::Clamp(sufijo(3),-1,2);Inicio(d);}
        else if(ConRecorrido()&&(q==TEXT("aj.momento")||q.StartsWith(TEXT("muestra.")))&&!N().Frases.IsEmpty()){
            const double fin=N().Frases.Num()-.01;
            Inicio(d);
            FraseContinua=FMath::Clamp(q==TEXT("aj.momento")?u*fin:sufijo(8)*.01,0.,fin);
            if(Es(TEXT("venas")))Vena=1;
            FraseLocal=int(FraseContinua);
            Senalado=N().Puntos.IsValidIndex(FraseLocal)?N().Puntos[FraseLocal]:FString();
            if(N().Inicios.IsValidIndex(FraseLocal)){
                double t0=N().Inicios[FraseLocal];
                double t1=N().Inicios.IsValidIndex(FraseLocal+1)?N().Inicios[FraseLocal+1]:Tiempos.IsValidIndex(Actual+1)?Tiempos[Actual+1]:t0+1.;
                Tiempo=FMath::Lerp(t0,t1,FraseContinua-FraseLocal)-Tiempos[Actual];
                Comienzo=Tiempos[Actual];
            }
        }
        else if(q==TEXT("aj.calcio"))Calcio=.5+1.5*u;
        if(!Parado)FaseManual=-1.;
    }
    return true;
}
bool FCardio::Tecla(A& a,D& d,const FKey& k){
    if(k==EKeys::Escape){
        if(Hoja){HojaDe(d,0);return true;}
        if(Marcador>=0){Inicio(d);return true;}
        return false;
    }
    if(Hoja){
        if(k==EKeys::Right||k==EKeys::Left)Orden(a,d,k==EKeys::Right?TEXT("ver.cor.pag+"):TEXT("ver.cor.pag-"),0.);
        return true;
    }
    if(k==EKeys::Right||k==EKeys::Left)Navegar(a,d,Actual+(k==EKeys::Right?1:-1));
    else if(k==EKeys::BackSpace)Orden(a,d,TEXT("ver.cor.volver"),0.);
    else if(k==EKeys::R)Orden(a,d,TEXT("ver.cor.centro"),0.);
    else if(k==EKeys::N)Rotulos=!Rotulos;
    else if(k==EKeys::I)Orden(a,d,TEXT("ver.cor.indice"),0.);
    else if(k==EKeys::P)Orden(a,d,TEXT("ver.cor.reposo"),0.);
    else if(k==EKeys::Up||k==EKeys::Down)Rueda(a,d,k==EKeys::Up?1.:-1.);
    else if(k==EKeys::SpaceBar||k==EKeys::L)Voz(a,d);
    else if(k==EKeys::Home)Navegar(a,d,0);
    else if(k==EKeys::B)HojaDe(d,4);
    else if(k==EKeys::Tab)HojaDe(d,5);
    return true;
}
bool FCardio::Rueda(A& a,D& d,double delta){
    if(Hoja){
        if(Hoja==1||Hoja==3)Orden(a,d,delta<0.?TEXT("ver.cor.pag+"):TEXT("ver.cor.pag-"),0.);
        return true;
    }
    d.Libro->Detener(d);
    if(Es(TEXT("ecg"))){Electro.Manual();return Electro.Rueda(delta);}
    if(Es(TEXT("confocal")))return Micro.Rueda(delta);
    if(Es(TEXT("abdomen")))return Abdomen.Rueda(delta);
    if(Es(TEXT("xenium")))return Espacial.Rueda(delta);
    if(Es(TEXT("clinica"))&&!Caso.Par3D()){Navegar(a,d,Actual+(delta<0.?1:-1));return true;}
    Zoom=FMath::Clamp(Zoom*FMath::Pow(1.18,delta),.67,3.6);return true;
}
