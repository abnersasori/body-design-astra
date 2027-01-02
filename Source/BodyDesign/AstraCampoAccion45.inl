#include "AstraLectura4D45.inl"
namespace A45 {
FString Clave(FString k){
    k=BuscarPor(k);
    k.RemoveFromStart(TEXT("bypass "));
    return k;
}
bool EsFicha(const FString& k){return k==TEXT("laminas")||k==TEXT("disecciones")||k==TEXT("diseccion")||k.StartsWith(TEXT("diseccion "))||k.StartsWith(TEXT("laminas "))||k.StartsWith(TEXT("disecciones "));}
}
bool FAstraCampo45::Comando(const FString& nombre){
    const FString k=A45::Clave(nombre);
    return A45::EsFicha(k)||k==TEXT("estudio 4d")||k==TEXT("caso 9")||k==TEXT("angio tc")||k==TEXT("angio tc coronaria")||k==TEXT("campo")||k==TEXT("atlas toracico")||k==TEXT("campo quirurgico")||k==TEXT("campo realista");
}
void FAstraCampo45::ActivarMalla(A& a,bool activar){
    if(!a.Malla.IsValid())return;
    auto& o=*a.Operacion;
    if(activar&&o.Material.IsValid())AnteriorMaterial=o.Material->GetPathName();
    UMaterialInterface* elegido=activar?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Astra/M_AstraCampo.M_AstraCampo")):
        (!AnteriorMaterial.IsEmpty()?LoadObject<UMaterialInterface>(nullptr,*AnteriorMaterial):nullptr);
    if(elegido){o.Material.Reset(elegido);a.Malla->SetMaterial(0,elegido);}
}
bool FAstraCampo45::Entrar(A& a,const FString& pedido){
    using namespace A45;
    if(!a.Operacion)return false;
    if(a.Grabador&&(a.Cap().Id!=TEXT("by_inicio")||pedido!=TEXT("campo")))return false;
    auto& o=*a.Operacion;
    FString k=Clave(pedido);
    auto c=o.Campo45;
    if(!c){
        c=MakeShared<FAstraCampo45>();
        if(!c->Preparar(a)&&EsFicha(k))return false;
        c->AnteriorPausa=o.Panel.IsEmpty()?a.Pausa:o.PausaMenu;
        c->AnteriorZoom=a.Zoom;c->AnteriorGiro=a.Giro;c->AnteriorEleva=a.Elevacion;
        c->AnteriorAcercar=o.Acercar;c->AnteriorFoco=o.Foco;c->AnteriorEtiqueta=o.Etiquetas;
        if(!a.Pausa&&!a.Grabador)a.CambiarPausa();
        o.Panel.Reset();o.Campo45=c;
        c->ActivarMalla(a,true);o.Etiquetas=true;o.Foco=0.;
        c->Separador=MakeShared<FSeparacion45>();
        c->Reloj=.37;
        c->Seleccionar(a,General,true,true);
    }
    if(c->Angio){c->Angio->Volver(*c,a);c->Angio.Reset();}
    if(k==TEXT("angio tc")||k==TEXT("angio tc coronaria")){
        c->Seleccionar(a,Coronaria,true);return c->AbrirTC(a);
    }
    if(k==TEXT("estudio 4d")||k==TEXT("caso 9")){
        c->Seleccionar(a,General,true,true);
        return c->ElegirEstudio(a,k==TEXT("caso 9")?5:1);
    }
    if(EsFicha(k)){
        FString q;
        int32 i=INDEX_NONE;
        if(k.FindChar(' ',i))q=k.Mid(i+1);
        c->Ambito=0;
        if(c->Datos->PorNombre.Contains(q))c->AbrirFicha(a,c->Datos->PorNombre[q]);
        else{
            c->AbrirFicha(a,0,true);
            c->Buscar(a,q);
            c->Regiones=true;
        }
    }else c->Seleccionar(a,General,k!=TEXT("atlas toracico"),true);
    return true;
}
void FAstraCampo45::Reiniciar(A& a){
    a.Zoom=a.Operacion->Acercar=1.;a.Giro=a.Elevacion=0.;a.Arrastre=false;
    Origen=Cursor=U(-1.,-1.);EnContacto=false;
    Lente=1.;Pan=U::ZeroVector;
}
void FAstraCampo45::Seleccionar(A& a,int plano,bool real,bool forzar){
    const int cual=FMath::Clamp(plano,0,int(Puente));
    if(Vista==Coleccion){
        Vista=Anterior;
        a.Zoom=Detalle;a.Operacion->Acercar=Intencion;a.Giro=Offset;a.Elevacion=Realce;
    }
    const bool cambio=Vista!=cual||forzar;
    Campo=real;Lupa=Regiones=BuscarTexto=Fuente=false;
    if(cambio){
        Vista=cual;Zona4D=0;Cambio4D=-1.;
        Reiniciar(a);
        Instrumento=(Vista==Toracica||Vista==Coronaria)?1:0;Etapa=0;
        Abertura=Avance=0.;Animando=false;Hallado=-1;
        Separador=MakeShared<FSeparacion45>();
        int indiceFoto=0;
        for(int i=0;i<Numero();++i)if(Datos->Actas[i].Estacion==Vista){indiceFoto=i;break;}
        Indice=indiceFoto;
    }
    Anterior=cual;
}
void FAstraCampo45::AbrirFicha(A& a,int indice,bool conservar){
    if(!Datos->Actas.IsValidIndex(indice))return;
    if(Vista!=Coleccion){
        Anterior=Vista;Activa=Indice;Detalle=a.Zoom;Intencion=a.Operacion->Acercar;Realce=a.Elevacion;Offset=a.Giro;
        if(!conservar){Ambito=0;Primera=0;Pregunta.Empty();Lista.Reset();for(int i=0;i<Numero();i++)Lista.Add(i);}
        Vista=Coleccion;
    }
    Indice=indice;Zona4D=0;Cambio4D=-1.;
    Regiones=Fuente=Lupa=BuscarTexto=false;
    Reiniciar(a);
    const int pos=Lista.IndexOfByKey(Indice);if(pos>=0)Primera=pos/8*8;
}
void FAstraCampo45::AbrirContexto(A& a){
    if(Vista==Coleccion){
        const int est=Datos->Actas[Indice].Estacion;
        const int foto=Indice;
        Seleccionar(a,est<0?Anterior:est,true);
        Indice=est<0?FMath::Max(0,Activa):foto;
    }else AbrirFicha(a,Indice);
}
void FAstraCampo45::Salir(A& a){
    auto conservar=AsShared();
    auto& o=*a.Operacion;
    if(Visita){Visita->Parar();Visita.Reset();}
    ActivarMalla(a,false);
    for(const auto& nombre:Antes)o.Archivo.Remove(nombre);Antes.Reset();
    a.Zoom=AnteriorZoom;a.Giro=AnteriorGiro;a.Elevacion=AnteriorEleva;
    o.Acercar=AnteriorAcercar;o.Foco=AnteriorFoco;o.Etiquetas=AnteriorEtiqueta;
    a.Arrastre=false;a.UltimaCapa.Reset();o.Campo45.Reset();
    if(a.Pausa!=AnteriorPausa)a.CambiarPausa();
}
bool FAstraCampo45::Orden(A& a,const FString& uso,double f){
    using namespace A45;
    FString k=uso;
    k.RemoveFromStart(TEXT("op.45."));
    auto numero=[&](const TCHAR* pref){return FCString::Atoi(*k.Mid(FCString::Strlen(pref)));};
    if(k==TEXT("salir")){Salir(a);return true;}
    if(Visita)return MandarClase(a,k);
    if(Angio){
        if(!Angio->Accion(*this,a,k,f))Angio.Reset();
        return true;
    }
    if(k==TEXT("estudio")){
        if(Lectura4D())return ElegirEstudio(a,0);
        return ElegirEstudio(a,Vista==Puente?5:Vista==Coronaria?2:1);
    }
    if(k.StartsWith(TEXT("estudio.")))return ElegirEstudio(a,numero(TEXT("estudio.")));
    if(k.StartsWith(TEXT("recuadro.")))return AmpliarDetalle(numero(TEXT("recuadro.")));
    if(k==TEXT("tomografia"))return AbrirTC(a);
    if(k==TEXT("contraste")||k.StartsWith(TEXT("eco."))){
        int paso=SerieInstrumental();
        if(Vista!=Puente&&Vista!=Coronaria)return false;
        int nuevo=k==TEXT("contraste")?(Vista==Puente?(paso+1)%4:(paso==4?0:4)):numero(TEXT("eco."));
        if(nuevo<0||nuevo>4||(nuevo>0&&(Vista==Coronaria)!=(nuevo==4)))return false;
        FString id=nuevo?FString::Printf(TEXT("ex%02d"),nuevo):(Vista==Puente?TEXT("to16"):TEXT("to12"));
        if(auto p=Datos->PorNombre.Find(id)){
            Indice=*p;Zona4D=0;Cambio4D=-1.;Fuente=Lupa=Regiones=false;
            return true;
        }
        return false;
    }
    if(k==TEXT("visita")&&Vista!=Coleccion)return IniciarClase(a);
    if(k==TEXT("atras")||k==TEXT("op.atras")||k==TEXT("op.cerrar")){
        if(BuscarTexto)BuscarTexto=false;
        else if(Fuente)Fuente=false;
        else if(Lupa){Lupa=false;Lente=1.;Pan=U::ZeroVector;}
        else if(Regiones)Regiones=false;
        else if(Vista==Coleccion){Seleccionar(a,Anterior,Campo);Indice=FMath::Max(0,Activa);}
        else if(Lectura4D())return ElegirEstudio(a,0);
        else Salir(a);
        return true;
    }
    if(k==TEXT("catalogo")||k==TEXT("disecciones")){
        if(Vista!=Coleccion){Buscador->Cancelar();Respuesta.Empty();AbrirFicha(a,Indice);}
        if(Vista==Coleccion){Regiones=!Regiones;Lupa=Fuente=BuscarTexto=false;}
    }else if(k==TEXT("vinculo"))AbrirContexto(a);
    else if(k==TEXT("campo")||k==TEXT("atlas"))Seleccionar(a,Anterior,k==TEXT("campo"));
    else if(k.StartsWith(TEXT("vista.")))Seleccionar(a,numero(TEXT("vista.")),Campo);
    else if(k==TEXT("luz")&&Campo&&Vista!=Coleccion)Luz=(Luz+1)%3;
    else if(k==TEXT("acceso"))Etapa=1-Etapa;
    else if(k==TEXT("cotejo"))Seleccionar(a,Vista,!Campo);
    else if(k==TEXT("marcas"))ConMarcas=!ConMarcas;
    else if(k==TEXT("vecinos"))Entorno=!Entorno;
    else if(k==TEXT("fijar"))Detener=!Detener;
    else if(k==TEXT("fuente")){Fuente=!Fuente;Lupa=Regiones=BuscarTexto=false;}
    else if(k==TEXT("copiar")&&Datos->Actas.IsValidIndex(Indice)){
        FPlatformApplicationMisc::ClipboardCopy(*Datos->Actas[Indice].Url);Observacion=Datos->Actas[Indice].Id;
    }else if(k==TEXT("lupa")){
        Lupa=!Lupa;Fuente=Regiones=BuscarTexto=false;Lente=1.;Pan=U::ZeroVector;
        if(Lupa&&Lectura4D()&&Datos->Actas[Indice].Partes.IsValidIndex(Zona4D-1)){
            const auto& r=Datos->Actas[Indice].Partes[Zona4D-1];
            const V centro=(r.Minimo+r.Maximo)*.5;
            Lente=FMath::Clamp(1./FMath::Max(r.Maximo.X-r.Minimo.X,r.Maximo.Y-r.Minimo.Y),1.,4.);
            Pan=U(centro.X-.5,centro.Y-.5);
        }
    }else if(k==TEXT("centrar"))Reiniciar(a);
    else if(k==TEXT("explorar")||k==TEXT("girar")){Instrumento=k==TEXT("explorar")?1:0;EnContacto=false;}
    else if(k==TEXT("rehacer"))Rehacer(0);
    else if(k==TEXT("guia"))Rehacer(1);
    else if(k==TEXT("deshacer"))Rehacer(-1);
    else if(k==TEXT("espesor")){Perfil=(Perfil+1)%3;Rehacer(0);}
    else if(k==TEXT("siguiente")||k==TEXT("previa")){
        const int d=k==TEXT("siguiente")?1:-1;
        if(int pg=Lectura4D()){
            const int n=Datos->Lecturas.Num();
            return ElegirEstudio(a,1+((pg-1+d+n)%n));
        }
        if(Vista==Coleccion&&!Lista.IsEmpty())AbrirFicha(a,Lista[(FMath::Max(0,Lista.IndexOfByKey(Indice))+d+Lista.Num())%Lista.Num()],true);
        else{
            const int n=Numero();
            for(int i=1;i<=n;++i){
                int z=(Indice+d*i+n)%FMath::Max(n,1);
                if(Datos->Actas[z].Estacion==Vista){Indice=z;Zona4D=0;Cambio4D=-1.;Fuente=false;break;}
            }
        }
    }else if(k==TEXT("buscar")){
        if(Vista!=Coleccion)AbrirFicha(a,Indice);
        if(Vista==Coleccion){Regiones=BuscarTexto=true;Lupa=Fuente=false;}
    }else if(k==TEXT("pedir")||k==TEXT("borrar")){
        BuscarTexto=false;Buscar(a,k==TEXT("borrar")?FString():Pregunta);Regiones=true;
    }else if(k.StartsWith(TEXT("grupo."))){
        int num=numero(TEXT("grupo."));
        if(num>=0&&num<=Datos->Regiones.Num()){Ambito=num;BuscarTexto=false;Buscar(a,TEXT(""));Regiones=true;}
    }else if(k.StartsWith(TEXT("foto."))){
        int ii=numero(TEXT("foto."));if(Datos->Actas.IsValidIndex(ii))AbrirFicha(a,ii,true);
    }else if(k.StartsWith(TEXT("id."))){
        if(auto e=Datos->PorNombre.Find(k.Mid(3))){
            if(!Lista.Contains(*e)){Ambito=0;Pregunta.Empty();Lista.Reset();for(int i=0;i<Numero();i++)Lista.Add(i);}
            AbrirFicha(a,*e,true);
        }
    }else if(k==TEXT("avanzar")||k==TEXT("volver")){
        Primera=FMath::Clamp(Primera+(k==TEXT("avanzar")?8:-8),0,FMath::Max(0,((Lista.Num()-1)/8)*8));
    }else if(k==TEXT("mas")||k==TEXT("menos")||k==TEXT("zoom+")||k==TEXT("zoom-")){
        Rueda(a,k==TEXT("mas")||k==TEXT("zoom+")?1.:-1.,U::ZeroVector);
    }
    return true;
}
bool FAstraCampo45::Letra(TCHAR c){
    if(BuscarTexto&&c>=32&&c!=127&&Pregunta.Len()<159)Pregunta.AppendChar(c);
    return true;
}
bool FAstraCampo45::Tecla(A& a,FKey k,bool ctrl){
    auto cmd=[&](const TCHAR* t){return Orden(a,t,.5);};
    if(k==EKeys::Escape)return cmd(TEXT("atras"));
    if(Angio){
        if(k==EKeys::SpaceBar)return cmd(TEXT("reproducir"));
        if(k==EKeys::Left||k==EKeys::Right)return cmd(k==EKeys::Right?TEXT("siguiente"):TEXT("anterior"));
        if(k==EKeys::N)return cmd(TEXT("marcas"));
        if(k==EKeys::T)return cmd(TEXT("tomografia"));
        if(k==EKeys::Home)return cmd(TEXT("centrar"));
        if(k==EKeys::Z)return cmd(TEXT("cerca"));
        if(k==EKeys::M)return cmd(TEXT("mascara"));
        if(k==EKeys::A)return cmd(TEXT("axial"));
        if(k==EKeys::P)return cmd(TEXT("reto"));
        return true;
    }
    if(Visita){
        if(k==EKeys::SpaceBar)return cmd(TEXT("fijar"));
        if(k==EKeys::Left)return cmd(TEXT("retrocede"));
        if(k==EKeys::Right)return cmd(TEXT("sigue"));
        if(k==EKeys::R)return cmd(TEXT("repite"));
        if(k==EKeys::M)return cmd(TEXT("narrar"));
        return true;
    }
    if(BuscarTexto){
        if(k==EKeys::BackSpace&&!Pregunta.IsEmpty())Pregunta.LeftChopInline(1);
        if(k==EKeys::Enter)return cmd(TEXT("pedir"));
        if(k==EKeys::V&&ctrl){FString t;FPlatformApplicationMisc::ClipboardPaste(t);Pregunta=t.Left(159).Replace(TEXT("\r"),TEXT(" ")).Replace(TEXT("\n"),TEXT(" "));}
        return true;
    }
    if(k==EKeys::V&&!ctrl&&!Regiones&&!Fuente&&!Lupa&&Vista!=Coleccion)return cmd(TEXT("estudio"));
    if(k==EKeys::T&&!Regiones&&!Fuente&&!Lupa)return cmd(TEXT("tomografia"));
    if(k==EKeys::F4)return cmd(TEXT("buscar"));
    if(k==EKeys::E&&!Regiones&&!Fuente&&!Lupa&&(Vista==Puente||Vista==Coronaria))return cmd(TEXT("contraste"));
    if(k==EKeys::G&&Vista!=Coleccion&&!Fuente&&!Lupa&&!Regiones)return cmd(TEXT("visita"));
    if(k==EKeys::N)return cmd(TEXT("marcas"));
    if(k==EKeys::I)return cmd(TEXT("catalogo"));
    if(k==EKeys::J)return cmd(TEXT("campo"));
    if(k==EKeys::L&&Campo&&!Lupa&&!Fuente&&!Regiones&&Vista!=Coleccion)return cmd(TEXT("luz"));
    if(k==EKeys::Home)return cmd(TEXT("centrar"));
    if(k==EKeys::SpaceBar)return cmd(TEXT("fijar"));
    if(k==EKeys::Tab&&Vista!=Coleccion)return cmd(TEXT("cotejo"));
    if(k==EKeys::R)return cmd(TEXT("rehacer"));
    if(k==EKeys::Z&&ctrl)return cmd(TEXT("deshacer"));
    if(k==EKeys::Right||k==EKeys::Left){
        if(Regiones)return cmd(k==EKeys::Right?TEXT("avanzar"):TEXT("volver"));
        if(Vista==Coleccion||Lupa||Fuente)return cmd(k==EKeys::Right?TEXT("siguiente"):TEXT("previa"));
        Seleccionar(a,(Vista+(k==EKeys::Right?1:3))%4,Campo);
    }
    return true;
}
bool FAstraCampo45::Rueda(A& a,double paso,U cursor){
    if(Visita)return true;
    if(Angio&&Angio->Ficha)return true;
    if(Regiones)return Orden(a,paso<0?TEXT("avanzar"):TEXT("volver"),.5);
    if(Lupa){
        Lente=FMath::Clamp(Lente*FMath::Pow(1.24,paso),1.,5.);
        if(Lente<=1.)Pan=U::ZeroVector;
    }else a.Zoom=FMath::Clamp(a.Zoom*FMath::Pow(1.156,paso),.58,Vista==Coleccion?2.72:Vista==General?3.2:2.64);
    return true;
}
void FAstraCampo45::Toque(A& a,U pos,int tipo){
    if(Visita)return;
    Cursor=pos;
    if(tipo==2){EnContacto=false;Origen=U(-1.,-1.);return;}
    if(tipo==0)Origen=pos;
    if(Fuente||Regiones||(Angio&&Angio->Ficha))return;
    if(Angio&&(pos.X>=a.Operacion->PW||Origen.X>=a.Operacion->PW)){
        if(tipo==0)Angio->Elegir(pos);
        return;
    }
    if(Lupa){Pan+=(Origen-pos)/FMath::Max(200.,FMath::Min(a.Operacion->Al,a.Operacion->An)*Lente);}
    else if(!Angio&&(Vista==Toracica||Vista==Coronaria)&&Campo&&Instrumento==1)MoverPunta(a,pos,tipo==0);
    else if(tipo==1&&Origen.X>=0.)Arrastre(a,TEXT("op.45.modelo"),.5,pos-Origen);
    Origen=pos;
}
void FAstraCampo45::Arrastre(A& a,const FString& uso,double f,U d){
    if(Visita)return;
    if(Angio&&uso==TEXT("op.45.punto")){Angio->Accion(*this,a,TEXT("punto"),f);return;}
    if(uso==TEXT("op.45.modelo")){
        a.Giro+=d.X*.157;
        a.Elevacion=FMath::Clamp(a.Elevacion-d.Y*.143,-68.,68.);
    }
}
void FAstraCampo45::Paso(A& a,double dt){
    auto& o=*a.Operacion;
    if(Visita){Visita->Avanzar(a,*this,dt);dt=0.;}
    Tiempo+=dt;
    if(Angio)Angio->Avanzar(dt);
    else{
        const int modo=SerieInstrumental();
        const double fin=modo==3?1.:0.;
        GiroEco=Comprobar||modo<2?fin:FMath::Clamp(GiroEco+FMath::Clamp(fin-GiroEco,-1.35*dt,1.35*dt),0.,1.);
    }
    if(!Angio&&!Detener&&Vista!=Coleccion&&!EnContacto&&!Regiones&&!Lupa&&!Fuente)Reloj+=dt;
    const double k=1.-FMath::Exp(-11.*dt);
    o.Acercar+=(a.Zoom-o.Acercar)*k;
    if(Separador&&!Visita&&!Angio){
        if((Vista==Coleccion||!Campo||Fuente||Lupa)&&Separador->Demo)Separador->Comienza+=dt;
        Separador->Tick(*this,FMath::Clamp(dt,0.,.16));
    }
    if(Buscador->Avanzar()&&Vista==Coleccion&&Buscador->Para==Pregunta){
        Respuesta=Buscador->Fallo?TEXT("Índice vectorial sin respuesta. Mostrando coincidencias directas."):Buscador->Orden.IsEmpty()?TEXT("Sin sugerencias semánticas firmes. Revisá el título o la región."):TEXT("Coincidencias y sugerencias del grafo    ·    Verificá lado, muestra y fase");
        for(auto& id:Buscador->Orden){
            auto i=Datos->PorNombre.Find(id);
            if(i&&(Ambito==0||Datos->Actas[*i].Region==Datos->Regiones[Ambito-1]))Lista.AddUnique(*i);
        }
        if(Regiones)Primera=0;
    }
    if(Datos->Actas.IsValidIndex(Indice)){
        FString foto=Datos->Actas[Indice].Archivo;
        if(foto.StartsWith(TEXT("laminas/"))&&(Antes.IsEmpty()||Antes.Last()!=foto)){
            Antes.Remove(foto);Antes.Add(foto);
            while(Antes.Num()>4){o.Archivo.Remove(Antes[0]);Antes.RemoveAt(0);}
        }
    }
    a.E.Inicia();a.E.Id=TEXT("by_pared");a.E.T=Reloj;a.A->Rapidez=0.;
    o.Geometria(a);
}
bool FAstraCampo45::Toma(A& a,const FString& desc){
    if(!a.Operacion)return false;
    if(!a.Operacion->Campo45&&!Entrar(a,TEXT("campo")))return false;
    auto c=a.Operacion->Campo45;
    c->Detener=true;c->Reloj=.37;c->Comprobar=true;
    TArray<FString> partes;
    desc.ParseIntoArray(partes,TEXT("|"),true);
    for(const FString& t:partes){
        if(t.StartsWith(TEXT("q="))){c->Buscar(a,t.Mid(2));c->Regiones=true;}
        else if(t.StartsWith(TEXT("z=")))a.Zoom=a.Operacion->Acercar=FCString::Atod(*t.Mid(2));
        else if(t.StartsWith(TEXT("g=")))a.Giro=FCString::Atod(*t.Mid(2));
        else if(t.StartsWith(TEXT("e=")))a.Elevacion=FCString::Atod(*t.Mid(2));
        else if(t.StartsWith(TEXT("p=")))c->Orden(a,TEXT("punto"),FCString::Atod(*t.Mid(2)));
        else if(t.StartsWith(TEXT("t=")))c->Reloj=FCString::Atod(*t.Mid(2));
        else c->Orden(a,t,.5);
    }
    return true;
}
