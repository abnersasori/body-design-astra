#include "AstraOperacionTinta.h"
#include "AstraRed.h"
#include "AstraQuirurgicoDatos.h"
#include "HAL/PlatformApplicationMisc.h"
using OP=FAstraOperacion;

bool OP::CargarQuirofano(TArray<FAstraTexto>& caps){
    namespace AQ=AstraQuirofano;
    const auto clase=AstraDatos::Leer(TEXT("operacion/quirofano.json"));
    const auto grafo=AstraDatos::Leer(TEXT("operacion/quirofano_mapa.json"));
    if(!clase||!grafo)return false;
    FAstraTexto t;
    t.Id=TEXT("by_quirofano");t.Grupo=TEXT("Operación");t.Seccion=TEXT("bypass");
    t.Titulo=clase->GetStringField(TEXT("titulo"));t.Duracion=clase->GetNumberField(TEXT("duracion"));
    t.Bajada=TEXT("De la obesidad al quirófano y a la lectura de una radiografía");
    for(const auto& v:clase->GetArrayField(TEXT("frases")))t.Frases.Add(v->AsString());
    for(const auto& v:clase->GetArrayField(TEXT("inicio"))){
        const double seg=v->AsNumber();
        if(!FMath::IsFinite(seg)||seg<0.||(t.Inicio.Num()&&seg<=t.Inicio.Last()))return false;
        t.Inicio.Add(seg);
    }
    const auto& niveles=clase->GetArrayField(TEXT("focos"));
    const auto& fichas=clase->GetArrayField(TEXT("fichas"));
    if(t.Frases.Num()!=AQ::Total||t.Inicio.Num()!=AQ::Total||niveles.Num()!=AQ::Total||fichas.Num()!=AQ::Total||
       t.Inicio[0]!=0.||!FMath::IsFinite(t.Duracion)||t.Duracion<=t.Inicio.Last())return false;
    TArray<AQ::Nodo> tmp;
    TMap<FString,int32> ids;
    for(const auto& v:grafo->GetArrayField(TEXT("nodos"))){
        const auto& r=v->AsObject();const int32 i=tmp.Num();
        if(!r||i>=AQ::Total||r->GetNumberField(TEXT("frase"))!=i||niveles[i]->AsNumber()!=AQ::Plano(i))return false;
        auto& n=tmp.AddDefaulted_GetRef();
        n.Id=r->GetStringField(TEXT("id"));n.Titulo=r->GetStringField(TEXT("nombre"));n.Pregunta=r->GetStringField(TEXT("pregunta"));
        n.Tipo=r->GetStringField(TEXT("tipo"));n.Grupo=r->GetStringField(TEXT("grupo"));n.Clave=r->GetStringField(TEXT("clave"));
        const auto& ficha=fichas[i]->AsArray();
        if(n.Id.IsEmpty()||ids.Contains(n.Id)||n.Pregunta.IsEmpty()||ficha.Num()!=2||ficha[0]->AsString()!=n.Titulo||ficha[1]->AsString()!=n.Clave)return false;
        ids.Add(n.Id,i);
        for(const auto& z:r->GetArrayField(TEXT("organos")))n.Organos.Add(z->AsString());
        for(const auto& z:r->GetArrayField(TEXT("fuentes"))){
            const auto& d=z->AsObject();if(!d)return false;
            const auto url=d->GetStringField(TEXT("url")),nombre=d->GetStringField(TEXT("nombre"));
            if(!url.StartsWith(TEXT("https://"))||nombre.IsEmpty())return false;
            n.Fuentes.Add(nombre);n.Urls.Add(url);
            if(!t.Urls.Contains(url)){t.Fuentes.Add(nombre);t.Urls.Add(url);}
        }
        if(!n.Urls.Num()||!n.Organos.Num())return false;
    }
    if(tmp.Num()!=AQ::Total)return false;
    const auto glosa=AstraDatos::Leer(TEXT("operacion/quirofano_glosario.json"));
    if(!glosa||glosa->GetArrayField(TEXT("fichas")).Num()!=tmp.Num())return false;
    for(int i=0;i<tmp.Num();++i){
        auto& nodo=tmp[i];
        const auto& entrada=glosa->GetArrayField(TEXT("fichas"))[i]->AsObject();
        if(!entrada||entrada->GetNumberField(TEXT("frase"))!=i||entrada->GetStringField(TEXT("id"))!=nodo.Id)return false;
        nodo.Termino=entrada->GetStringField(TEXT("termino"));nodo.PreguntaInicial=entrada->GetStringField(TEXT("pregunta"));
        nodo.Explicacion=entrada->GetStringField(TEXT("explicacion"));nodo.CitaInicial=entrada->GetStringField(TEXT("fuente"));
        if(nodo.Termino.IsEmpty()||nodo.PreguntaInicial.IsEmpty()||nodo.Explicacion.IsEmpty()||!nodo.Urls.Contains(nodo.CitaInicial))return false;
    }
    TSet<int32> orden,vistas;
    for(const auto& v:grafo->GetArrayField(TEXT("aristas"))){
        const auto& r=v->AsObject();if(!r)return false;
        const auto* x=ids.Find(r->GetStringField(TEXT("desde")));const auto* y=ids.Find(r->GetStringField(TEXT("hasta")));
        const FString verbo=r->GetStringField(TEXT("relacion"));
        if(!x||!y||*x>=*y||verbo.IsEmpty()||vistas.Contains((*x)*AQ::Total+*y))return false;
        vistas.Add((*x)*AQ::Total+*y);
        // La sucesión editorial no justifica una relación clínica.
        if(verbo==TEXT("siguiente")){if(*x+1!=*y)return false;orden.Add(*x);continue;}
        const AQ::Relacion rel{*x,*y,verbo};
        tmp[*x].Arcos.Add(rel);tmp[*y].Arcos.Add(rel);
    }
    if(orden.Num()!=AQ::Total-1)return false;
    Q.Nodos=MoveTemp(tmp);caps.Add(MoveTemp(t));return true;
}

bool OP::IniciarQuirofano(A& a,int32 n){
    const auto* ix=a.Indice.Find(TEXT("by_quirofano"));
    if(!ix||!Q.Nodos.Num()||(n!=INDEX_NONE&&!Q.Nodos.IsValidIndex(n)))return false;
    const bool regreso=Activa(a)&&ClaseAbdomen&&Q.Regreso>=0.&&n==INDEX_NONE;
    const auto& c=a.Capitulos[*ix];
    const double s=regreso?Q.Regreso:c.Inicio[FMath::Max(0,n)];
    const bool pausa=regreso&&Q.VolverSonido;
    TArray<double> ruta;if(regreso)ruta=Q.Rastro;
    Busca.Cancelar();Visitando=false;a.Salir=false;Panel.Reset();
    if(FAstraCaminos::Activo(a))a.Caminos.Reset();
    if(Activa(a)&&ClaseQ){
        if(FMath::Abs(s-a.Tiempo)>.25)Q.Rastro.Add(a.Tiempo);
        if(Q.Rastro.Num()>40)Q.Rastro.RemoveAt(0);
        a.Pausa=false;a.MoverTiempo(s);
    }else{a.Ver(*ix,s);Q.Rastro=MoveTemp(ruta);}
    if(a.Pausa!=pausa)a.CambiarPausa();
    a.Zoom=Acercar=1.;a.Giro=a.Elevacion=0.;Pieza=-1;Foco=0.;
    ActualizarQuirofano(a,0.);
    return true;
}
void OP::ActualizarQuirofano(A& a,double dt){
    const auto& c=a.Cap();int j=0;
    while(j+1<c.Inicio.Num()&&c.Inicio[j+1]<=a.Tiempo)++j;
    if(j!=Frase){
        Frase=j;Pieza=-1;NombreParte.Reset();Foco=0.;Estado.Reset();
        if(Panel.IsEmpty()&&!ClaseT)Q.Grupo=AstraQuirofano::Plano(j);
        a.Giro=a.Elevacion=0.;a.Zoom=Acercar=1.;
    }
    Local=a.Tiempo-c.Inicio[j];
    const double dur=(j+1<c.Inicio.Num()?c.Inicio[j+1]:c.Duracion)-c.Inicio[j];
    U=FMath::Clamp(Local/dur,0.,1.);Reloj=a.Tiempo;
    a.E.Id=c.Id;a.E.T=a.Tiempo;a.E.U=U;a.E.Frase=Frase;a.E.Fase=ClaseT?OrigenVaso[j].Grupo:AstraQuirofano::Plano(j);
    const double k=a.Grabador?1.:1.-FMath::Exp(-11.*dt);
    Acercar+=(a.Zoom-Acercar)*k;Foco+=((Pieza>=0?1.:0.)-Foco)*k;
}



bool OP::TeclaQuirofano(A& a,const FKey& k){
    if(Panel==TEXT("buscar")||Panel==TEXT("figuras"))return false;
    auto pulso=[&](const TCHAR* s){return Orden(a,s,.5);};
    if(k==EKeys::Home)return pulso(TEXT("op.inicio"));
    if(k==EKeys::F4)return pulso(TEXT("op.buscar"));
    if(k==EKeys::Escape)return pulso(Panel.IsEmpty()?TEXT("op.q.volver"):TEXT("op.cerrar"));
    if(k==EKeys::Tab||k==EKeys::M)return pulso(TEXT("op.q.mapa"));
    if(k==EKeys::F)return pulso(TEXT("op.q.fuentes"));
    if(k==EKeys::E)return pulso(TEXT("op.q.entender"));
    if(!Panel.IsEmpty())return true;
    if(k==EKeys::SpaceBar)return pulso(TEXT("op.q.pausa"));
    if(k==EKeys::N)return pulso(TEXT("op.rotulos"));
    if(k==EKeys::C)return pulso(TEXT("op.centrar"));
    if(k==EKeys::Left)return pulso(TEXT("op.q.menos"));
    if(k==EKeys::Right)return pulso(TEXT("op.q.mas"));
    if(k==EKeys::R)return pulso(TEXT("op.q.repetir"));
    if(k==EKeys::F7)return pulso(TEXT("op.q.mesa"));
    if(k==EKeys::BackSpace)return pulso(TEXT("op.q.volver"));
    return true;
}
bool OP::MandarQuirofano(A& a,const FString& c,double f){
    namespace AQ=AstraQuirofano;
    if(c==TEXT("op.inicio")||c==TEXT("op.cerrar")||c==TEXT("op.buscar")||c==TEXT("op.voz"))return false;
    if(Panel==TEXT("buscar")||Panel==TEXT("figuras"))return false;
    if(c==TEXT("op.q.entender")){Menu(a,TEXT("entenderQ"));return true;}
    if(c==TEXT("op.q.enlace")){FPlatformApplicationMisc::ClipboardCopy(*Q.Nodos[Frase].CitaInicial);Estado=TEXT("Enlace copiado");return true;}
    if(c==TEXT("op.q.mapa")||c==TEXT("op.q.fuentes")){
        Q.Grupo=AQ::Plano(Frase);Q.Pagina=0;
        Menu(a,c==TEXT("op.q.mapa")?TEXT("mapaQ"):TEXT("fuentesQ"));return true;
    }
    if(c.StartsWith(TEXT("op.q.ir.")))return IniciarQuirofano(a,FCString::Atoi(*c.Mid(8)));
    if(c.StartsWith(TEXT("op.q.grupo."))){
        Q.Grupo=FMath::Clamp(FCString::Atoi(*c.Mid(11)),0,AQ::Grupos-1);return true;
    }
    if(c.StartsWith(TEXT("op.q.ficha."))){
        const int j=FCString::Atoi(*c.Mid(11));
        if(Q.Nodos[Frase].Urls.IsValidIndex(j)){
            FPlatformApplicationMisc::ClipboardCopy(*Q.Nodos[Frase].Urls[j]);
            Estado=TEXT("Referencia copiada");
        }return true;
    }
    if(!Panel.IsEmpty())return true;
    if(c==TEXT("op.rotar")||c==TEXT("op.centrar")||c==TEXT("op.rotulos")||c==TEXT("zoom+")||c==TEXT("zoom-"))return false;
    if(c.StartsWith(TEXT("op.pieza."))){if(!a.Pausa)a.CambiarPausa();return false;}
    if(c==TEXT("op.q.pausa")){
        if(a.Pausa&&a.Tiempo>=a.Cap().Duracion-.09)return IniciarQuirofano(a,0);
        a.CambiarPausa();
    }else if(c==TEXT("op.q.t")){a.MoverTiempo(a.Cap().Duracion*f);ActualizarQuirofano(a,0.);}
    else if(c==TEXT("op.q.menos")||c==TEXT("op.q.mas")||c==TEXT("op.q.repetir")){
        const int delta=c==TEXT("op.q.menos")?-1:c==TEXT("op.q.mas")?1:0;
        const int j=FMath::Clamp(Frase+delta,0,AQ::Total-1);
        a.Pausa=false;a.MoverTiempo(a.Cap().Inicio[j]);ActualizarQuirofano(a,0.);
    }else if(c==TEXT("op.q.volver")){
        if(Q.Rastro.Num()){const double t=Q.Rastro.Pop();a.Pausa=false;a.MoverTiempo(t);ActualizarQuirofano(a,0.);}
        else Cambiar(a,TEXT("inicio"));
    }else if(c==TEXT("op.q.mesa")){
        Q.Regreso=a.Tiempo;Q.VolverSonido=a.Pausa;
        Derivar(a,TEXT("bypass abdomen"),AQ::Laboratorio[Frase]);
    }
    return true;
}


void OP::MapaQuirofano(P& p){
    using namespace TintaPuente;
    namespace AQ=AstraQuirofano;
    const bool cita=Panel==TEXT("fuentesQ");
    const auto& actual=Q.Nodos[Frase];
    p.Caja(0.,0.,An,Al,0x020810,.81f);p.Hit(0.,0.,An,Al,TEXT("op.cerrar"));
    const double x=35.,y=28.,w=An-2.*x,h=Al-y*2.;
    p.Caja(x,y,w,h,tinta);p.Hit(x,y,w,h,TEXT("op.q.nada"));
    p.Txt(x+28.,y+21.,TEXT("ESTÓMAGO     /     MANGA GÁSTRICA     /     ")+actual.Tipo.ToUpper(),12.,agua,true,w-350.);
    p.Txt(x+28.,y+47.,cita?TEXT("De dónde viene esta explicación"):actual.Pregunta,22.,papel,true,w-263.);
    p.Boton(x+w-195.,y+24.,164.,43.,TEXT("Volver     Esc"),TEXT("op.cerrar"),false,13.8,agua);
    p.Caja(x,y+104.,w,1.,surco);
    const double f=y+127.;
    if(cita){
        p.Txt(x+32.,f,actual.Pregunta,17.,papel,true,w-64.);
        p.Parrafo(x+32.,f+42.,w-64.,p.A.Cap().Frases[Frase],15.5,gris,3);
        for(int i=0;i<actual.Urls.Num();++i){
            const double yy=f+148.+i*122.;
            p.Caja(x+32.,yy,w-64.,108.,pizarra);p.Caja(x+32.,yy,3.,108.,agua);
            p.Txt(x+54.,yy+18.,actual.Fuentes[i],16.,papel,true,w-298.);
            p.Parrafo(x+54.,yy+56.,w-298.,actual.Urls[i],12.6,azul,2);
            p.Boton(x+w-233.,yy+29.,173.,48.,TEXT("Copiar enlace"),TEXT("op.q.ficha.")+FString::FromInt(i),false,13.,azul);
        }
        p.Parrafo(x+32.,y+h-137.,w-380.,TEXT("Las imágenes de pacientes y los resultados de estudios pertenecen a sus fuentes originales. La escena 3D y el caso inicial sirven para aprender. No permiten diagnosticar ni elegir un tratamiento individual."),14.5,gris,3);
        p.Txt(x+w-345.,y+h-130.,Estado,13.,agua,true,315.,2);
        p.Boton(x+32.,y+h-64.,278.,40.,TEXT("Ver relaciones     Tab"),TEXT("op.q.mapa"),true,13.5);
        return;
    }
    const int k=FMath::Clamp(Q.Grupo,0,AQ::Grupos-1);
    const double w1=w*.221,w2=w*.40,r=x+w1+19.,g=r+w2+32.,fw=x+w-g-24.;
    p.Txt(x+25.,f,TEXT("RECORRIDO"),12.6,gris,true,w1-16.);
    p.Txt(r,f,Q.Nodos[AQ::Inicios[k]].Grupo.ToUpper(),12.6,agua,true,w2-10.);
    p.Txt(g,f,TEXT("DESDE TU POSICIÓN"),12.6,ambar,true,fw);
    const double m=f+38.,lim=y+h-32.,line=(lim-m)/AQ::Grupos;
    for(int i=0;i<AQ::Grupos;i++){
        const auto& a=Q.Nodos[AQ::Inicios[i]];
        const double yy=m+i*line;
        const bool foco=i==k;
        const uint32 color=i==AQ::Plano(Frase)?ambar:agua;
        const bool hi=Dentro(p,x+21.,yy,w1-21.,line-4.);
        p.Caja(x+21.,yy,w1-21.,line-4.,foco?0x1E474F:hi?pizarra:panel);
        if(foco)p.Caja(x+21.,yy,3.,line-4.,color);
        p.Txt(x+35.,yy+line*.5-12.,Dig(i+1),12.2,color,true,25.);
        p.Txt(x+68.,yy+line*.5-13.,a.Grupo,13.4,papel,true,w1-79.);
        p.Hit(x+21.,yy,w1-21.,line-4.,TEXT("op.q.grupo.")+FString::FromInt(i));
    }
    const int ini=AQ::Inicios[k],fin=AQ::Limite(k);
    const double card=FMath::Min((lim-m)/(fin-ini),109.);
    for(int i=ini;i<fin;i++){
        const auto& a=Q.Nodos[i];const double yy=m+(i-ini)*card;
        const bool hi=Dentro(p,r,yy,w2,card-5.);
        p.Caja(r,yy,w2,card-5.,hi?0x1B3546:i==Frase?0x123642:pizarra);
        if(i==Frase)p.Caja(r,yy,3.,card-5.,ambar);
        p.Txt(r+14.,yy+7.,Tiempo(p.A.Cap().Inicio[i])+TEXT("     /     ")+a.Tipo,11.2,i==Frase?ambar:agua,true,w2-55.);
        p.Parrafo(r+14.,yy+27.,w2-44.,a.Pregunta,card<82.?12.9:14.1,papel,2);
        p.Txt(r+w2-28.,yy+.5*card-15.,TEXT("›"),20.,agua,true);
        p.Hit(r,yy,w2,card-5.,TEXT("op.q.ir.")+FString::FromInt(i));
    }
    p.Caja(g,m,fw,111.,0x233137);p.Caja(g,m,3.,111.,ambar);
    p.Txt(g+15.,m+14.,Dig(Frase+1)+TEXT("    /    ")+actual.Titulo,15.2,papel,true,fw-29.);
    p.Parrafo(g+15.,m+53.,fw-32.,FString::Join(actual.Organos,TEXT("   ·   ")),13.6,ambar,2);
    const double hi=FMath::Min((lim-m-194.)/FMath::Max(1,actual.Arcos.Num()),89.);
    int linea=0;
    for(const auto& z:actual.Arcos){
        const bool con=z.A==Frase;const int d=con?z.B:z.A;
        const auto& a=Q.Nodos[d];const double yy=m+128.+linea++*hi;
        p.Linea2(g+16.,yy-hi*.5,g+16.,yy+hi*.45,surco,2.);
        Punto(p,g+16.,yy+hi*.45,con?agua:azul,4.);
        p.Linea2(g+21.,yy+hi*.45,g+35.,yy+hi*.45,con?agua:azul,1.);
        const bool marca=Dentro(p,g+34.,yy,fw-34.,hi-5.);
        p.Caja(g+34.,yy,fw-34.,hi-5.,marca?0x1B3546:pizarra);
        p.Txt(g+46.,yy+9.,con?z.Verbo:TEXT("Origen   ·   ")+a.Tipo,12.,con?agua:azul,true,fw-66.);
        p.Txt(g+46.,yy+33.,a.Titulo,14.6,papel,true,fw-66.);
        p.Hit(g+34.,yy,fw-34.,hi-5.,TEXT("op.q.ir.")+FString::FromInt(d));
    }
    if(!linea)p.Parrafo(g+19.,m+139.,fw-37.,actual.Clave,15.,papel,3);
    p.Boton(g,lim-51.,fw*.49,48.,TEXT("Fuentes    F"),TEXT("op.q.fuentes"),false,13.,azul);
    p.Boton(g+fw*.51,lim-51.,fw*.49,48.,TEXT("Buscar    F4"),TEXT("op.buscar"),false,13.,agua);
}


void OP::MostrarQuirofano(P& p){
    using namespace TintaPuente;
    namespace AQ=AstraQuirofano;
    auto& a=p.A;const auto& cap=a.Cap();const auto& n=Q.Nodos[Frase];
    const bool cine=Cine(p);const double y=PY-.5*PH,bajo=PY+.5*PH;
    const int seg=AQ::Plano(Frase);
    p.Caja(0.,0.,An,y,tinta);p.Caja(0.,y-1.,An,1.,surco);
    const double zona=cine?An*.57:An-817.;
    p.Txt(24.,10.,TEXT("ESTÓMAGO     /     MANGA GÁSTRICA      ·      ")+Dig(seg+1)+TEXT("    ")+n.Grupo.ToUpper(),11.7,agua,true,zona-31.);
    p.Txt(24.,cine?29.:37.,n.Titulo,22.,papel,true,zona-34.);
    if(cine){
        p.Txt(zona,10.,TEXT("ANATOMY   /   ASTRA      ·      ")+Dig(Frase+1)+TEXT("   DE   81"),11.3,gris,true,An-zona-24.,2);
        p.Txt(zona,34.,n.Clave,14.4,ambar,true,An-zona-24.,2);
    }else{
        const double t=An-795.;
        p.Boton(t,16.,114.,49.,TEXT("Inicio"),TEXT("op.inicio"),false,13.4);
        p.Boton(t+126.,16.,184.,49.,TEXT("Mapa de la clase   Tab"),TEXT("op.q.mapa"),false,13.3,agua);
        p.Boton(t+321.,16.,125.,49.,TEXT("Fuentes    F"),TEXT("op.q.fuentes"),false,13.3,azul);
        p.Boton(t+457.,16.,136.,49.,TEXT("Buscar    F4"),TEXT("op.buscar"),false,13.3,azul);
        p.Boton(t+604.,16.,168.,49.,TEXT("Laboratorio   F7"),TEXT("op.q.mesa"),false,13.3,ambar);
    }
    for(int i=0;i<Q.Vista.Nombres.Num()&&i<Q.Vista.Imagen.Num();++i){
        const auto& item=Q.Vista.Nombres[i];const auto& xy=Q.Vista.Imagen[i];
        const double ancho=p.Mide(item.Texto,item.Tam,true)+8.;
        const double x=xy.X-item.Alineacion*.5*ancho;
        if(x<2.||x+ancho>PW-2.||xy.Y<y+item.Tam||xy.Y>bajo-58.)continue;
        p.Txt(x+1.,xy.Y-.66*item.Tam+1.,item.Texto,item.Tam,0x04141B,true,ancho,1);
        p.Txt(x,xy.Y-.66*item.Tam,item.Texto,item.Tam,item.Color,true,ancho,1);
    }
    if(AQ::Foto(Frase))PlacaQuirofano(p);
    else if(AQ::Datos(Frase))DatosQuirofano(p);
    Modelo(p);
    const TCHAR* procedencia=Frase==9?TEXT("Célula L   ·   esquema de secreción"):
        Frase==10||Frase==11?TEXT("Crio-ME    /    PDB 6X18    ·    2,10 Å"):
        Frase==12?TEXT("BodyParts3D   ·   señales esquemáticas"):
        Frase==13?TEXT("Crio-ME    /    PDB 7KI0    ·    2,50 Å"):
        Frase==14?TEXT("6X18 y 7KI0   ·   regiones resueltas a igual escala"):
        Frase<20?TEXT("Caso simulado    /    Vista de enseñanza"):
        Frase==23||Frase==36||Frase==43||(Frase>=75&&Frase<=78)?TEXT("Atlas de referencia    /    Otro caso en la imagen"):
        Frase>=25&&Frase<=30?TEXT("Acceso abierto    /    Una técnica posible"):
        Frase>=37&&Frase<=39?TEXT("Modelo relativo    /    Sin ajustes clínicos"):
        Frase>=40&&Frase<=46?TEXT("Reconstrucción    /    Maniobras seleccionadas"):
        Frase>60&&Frase<66?TEXT("Experimento simulado   ·   mismo volumen y flujo"):
        Frase==73?TEXT("PA    /    De la espalda al detector"):
        Frase==74?TEXT("Anatomía 3D    /    Proyección calculada del atlas"):
        TEXT("Modelo 3D    /    Recreación docente");
    const double largo=FMath::Min(PW-(cine?35.:460.),p.Mide(procedencia,11.9,true)+30.);
    p.Caja(15.,bajo-41.,largo,31.,tinta,.91f);
    p.Txt(27.,bajo-34.,procedencia,11.9,gris,true,largo-20.);
    if(!cine){
        p.Boton(PW-433.,bajo-46.,144.,37.,TEXT("Entender    E"),TEXT("op.q.entender"),true,12.5);
        p.Boton(PW-276.,bajo-46.,133.,37.,TEXT("Rótulos    N"),TEXT("op.rotulos"),false,12.,Etiquetas?agua:gris);
        p.Boton(PW-133.,bajo-46.,115.,37.,TEXT("Centrar   C"),TEXT("op.centrar"),false,12.);
    }
    p.Caja(0.,bajo,An,Al-bajo,tinta);p.Caja(0.,bajo,An,1.,surco);
    const double tam=cine?17.:15.8;const double ancho=An-104.;
    const bool dos=p.Mide(cap.Frases[Frase],tam)>ancho-8.;
    p.Parrafo(52.,bajo+(cine?(dos?13.:28.):(dos?9.:21.)),ancho,cap.Frases[Frase],tam,papel,2,true);
    const double pos=FMath::Clamp(a.Tiempo/cap.Duracion,0.,1.);
    if(cine){p.Caja(0.,Al-3.,An*pos,3.,agua);return;}
    p.Txt(23.,Al-95.,Tiempo(a.Tiempo),12.,papel,true);
    p.Txt(An-88.,Al-95.,Tiempo(cap.Duracion),12.,gris,true,66.,2);
    Barra(p,95.,Al-83.,An-190.,TEXT("op.q.t"),pos);
    for(const int i:AQ::Inicios)if(i>0&&FMath::Abs(cap.Inicio[i]/cap.Duracion-pos)>.008)p.Caja(94.+(An-190.)*cap.Inicio[i]/cap.Duracion,Al-89.,2.,12.,gris);
    const double b=(An-105.)/6.;
    const TCHAR* tit[]={TEXT("‹    Frase anterior"),a.Pausa?(pos>.999?TEXT("Reiniciar"):TEXT("Continuar   Espacio")):TEXT("Pausa   Espacio"),TEXT("Frase siguiente    ›"),TEXT("Repetir    R"),a.Voz?TEXT("Silenciar voz"):TEXT("Activar voz"),Q.Rastro.Num()?TEXT("Volver al punto    Esc"):TEXT("Salir    Esc")};
    const TCHAR* cmd[]={TEXT("op.q.menos"),TEXT("op.q.pausa"),TEXT("op.q.mas"),TEXT("op.q.repetir"),TEXT("op.voz"),TEXT("op.q.volver")};
    for(int i=0;i<6;i++)p.Boton(24.+i*(b+11.),Al-59.,b,43.,tit[i],cmd[i],i==1,13.3,i==5?ambar:agua);
    if(Panel==TEXT("entenderQ"))Entender(p);
    else if(Panel==TEXT("mapaQ")||Panel==TEXT("fuentesQ"))MapaQuirofano(p);
    else if(!Panel.IsEmpty())Paneles(p);
}


void OP::PlacaQuirofano(P& p){
    using namespace TintaPuente;
    const int j=Frase;
    const double x=PW+21.,y=PY-PH*.5,w=An-PW-42.;
    p.Caja(PW,y,An-PW,PH,panel);p.Caja(PW,y,1.,PH,surco);
    const bool rx=j>=75,caso=j>=77;
    const TCHAR* titulo=j==23?TEXT("La posición de la cámara"):j==36?TEXT("Un corte horizontal del abdomen"):j==43?TEXT("La luz de la cámara"):j==75?TEXT("El borde del diafragma"):j==76?TEXT("Gas dentro del estómago"):TEXT("Gas bajo el diafragma");
    const TCHAR* ref=j==23?TEXT("Öner y cols.    /    Fig. 1C"):j==36?TEXT("Wang y cols.    /    Fig. 1A"):j==43?TEXT("Tish y Corcelles    /    Fig. 2a"):caso?TEXT("Sang Wook Yi    /    Fig. 2, panel izquierdo"):TEXT("Mikael Häggström    /    Placa PA de referencia");
    const TCHAR* tipo=rx?(caso?TEXT("RAYOS X    /    OTRA LAPAROSCOPIA"):TEXT("RAYOS X    /    REFERENCIA")):j==23?TEXT("FOTOGRAFÍA    /    OTRO QUIRÓFANO"):j==36?TEXT("TOMOGRAFÍA    /    OTRO ESTUDIO"):TEXT("LAPAROSCOPIA    /    OTRA OPERACIÓN");
    p.Txt(x,y+14.,tipo,11.6,agua,true,w);
    p.Txt(x,y+39.,titulo,19.3,papel,true,w);
    const double alto=PH-203.,arriba=y+83.;
    p.Caja(x,arriba,w,alto,0x020609);
    const double s=FMath::SmoothStep(.52,.95,U);
    double x0=0.,y0=0.,x1=1.,y1=1.;
    const TCHAR* foto=TEXT("Q31_Pa.jpg");double iw=1929.,ih=2207.;
    if(j==23){foto=TEXT("Q31_Sala.jpg");iw=725.;ih=302.;x0=484.;x1=iw-3.;y0=5.;y1=ih-5.;}
    else if(j==36){foto=TEXT("Q31_Tc.jpg");iw=660.;ih=650.;x0=1.;y0=1.;x1=326.;y1=321.;}
    else if(j==43){foto=TEXT("Q31_Optica.jpg");iw=719.;ih=764.;x0=19.;y0=16.;x1=352.;y1=240.;}
    else if(caso){
        foto=TEXT("Q31_Despues.jpg");iw=1000.;ih=499.;
        const double ac=j==78?.58+.42*FMath::SmoothStep(.0,.38,U):.58*s;
        x0=70.*ac;x1=532.-259.*ac;y0=265.*ac;y1=499.-47.*ac;
    }else{
        const double ac=j==75?s:FMath::SmoothStep(.06,.59,U);
        x0=(j==75?60.:1057.)*ac;x1=iw-(j==75?980.:72.)*ac;
        y0=1309.*ac;y1=ih-50.*ac;
    }
    const auto a=Cuadro(p,foto,x,arriba,w,alto,-1,x0/iw,y0/ih,x1/iw,y1/ih);
    auto punto=[&](double x2,double y2){return V2(a.Left+(x2-x0)*(a.Right-a.Left)/(x1-x0),a.Top+(y2-y0)*(a.Bottom-a.Top)/(y1-y0));};
    auto rotulo=[&](const V2& pos,const TCHAR* texto,bool der,bool abajo,uint32 color){
        const double largo=p.Mide(texto,12.8,true)+24.;
        const double xx=der?x+w-largo-6.:x+6.;
        const double yy=abajo?arriba+alto-41.:arriba+8.;
        const V2 ancla(der?xx:xx+largo,yy+16.);
        const V2 fin=pos+(ancla-pos).GetSafeNormal()*14.;
        p.Linea2(ancla.X,ancla.Y,fin.X,fin.Y,0x03090B,3.2,.85f);
        p.Linea2(ancla.X,ancla.Y,fin.X,fin.Y,color,1.65);
        Aro(p,pos.X,pos.Y,13.,color,2.);
        p.Caja(xx,yy,largo,33.,tinta,.96f);p.Txt(xx+10.,yy+6.,texto,12.8,color,true,largo-20.,1);
    };
    const auto curva=[&](const TArray<V2>& puntos,double avance,uint32 color){
        for(int i=1;i<puntos.Num();++i){
            const double u=FMath::Clamp(avance*(puntos.Num()-1)-i+1.,0.,1.);if(u<=0.)break;
            const V2 desde=puntos[i-1],hasta=FMath::Lerp(desde,puntos[i],u);
            const auto iz=punto(desde.X,desde.Y),dr=punto(hasta.X,hasta.Y);
            p.Linea2(iz.X,iz.Y,dr.X,dr.Y,0x050A11,3.4,.77f);
            p.Linea2(iz.X,iz.Y,dr.X,dr.Y,color,1.85);
            if(u<1.)Punto(p,dr.X,dr.Y,color,3.);
        }
    };
    if(j==23){
        if(U>.11)rotulo(punto(536.,94.),TEXT("Guante"),false,true,azul);
        if(U>.41)rotulo(punto(605.,115.),TEXT("Óptica"),true,false,agua);
        if(U>.69)rotulo(punto(640.,145.),TEXT("Acceso"),true,true,ambar);
    }else if(j==36){
        if(U>.19)rotulo(punto(169.,70.),TEXT("Pared"),false,false,agua);
        if(U>.38)rotulo(punto(148.,99.),TEXT("Gas"),true,false,ambar);
        if(U>.64)rotulo(punto(161.,168.),TEXT("Vísceras"),false,true,azul);
    }else if(j==43){
        if(U>.13)rotulo(punto(138.,74.),TEXT("Hígado"),true,false,ambar);
        if(U>.47)rotulo(punto(132.,157.),TEXT("Estómago"),true,true,agua);
        if(U>.67)rotulo(punto(104.,174.),TEXT("Vasos"),false,true,azul);
    }else if(j==75){
        if(U>.06)rotulo(punto(525.,1580.),TEXT("Pulmón derecho"),false,false,azul);
        curva({V2(430,1796),V2(500,1773),V2(550,1761),V2(600,1751),V2(650,1743)},FMath::SmoothStep(.39,.87,U),ambar);
        if(U>.59)rotulo(punto(510.,1960.),TEXT("Sombra hepática"),true,true,ambar);
    }else if(j==76){
        if(U>.12)rotulo(punto(1520.,1819.),TEXT("Diafragma"),true,false,agua);
        if(U>.36)rotulo(punto(1570.,1890.),TEXT("Burbuja de gas"),false,true,ambar);
    }else{
        if((U>.18||j==78)&&j!=78)rotulo(punto(169.,334.),TEXT("Diafragma"),true,false,agua);
        if(U>.49||j==78)rotulo(punto(169.,369.),TEXT("Gas libre"),true,true,ambar);
        if(j==78){
            curva({V2(120,371),V2(126,364),V2(133,355),V2(140,348),V2(148,344),V2(156,339),V2(162,336),V2(169,334),V2(178,332),V2(185,331)},FMath::SmoothStep(.04,.54,U),agua);
            curva({V2(120,405),V2(126,399),V2(133,389),V2(140,383),V2(148,377),V2(156,370)},FMath::SmoothStep(.16,.66,U),ambar);
        }
    }
    const double yy=arriba+alto;
    p.Txt(x,yy+12.,FString(ref)+(!caso&&rx?TEXT("    ·    CC0"):TEXT("    ·    CC BY 4.0")),11.4,gris,false,w);
    const TCHAR* como=j==23?TEXT("Fotografía desde fuera del campo. Buscá el mismo trayecto en el modelo."):j==36?TEXT("La TC reúne medidas de rayos X desde varios ángulos para obtener un corte. Arriba está la pared anterior."):j==43?TEXT("El laparoscopio ilumina el tejido. La cámara recoge la luz reflejada y lleva esa vista al monitor."):j==75?TEXT("Derecha de la persona a tu izquierda. La proyección suma estructuras que en el modelo estaban separadas."):j==76?TEXT("La pared del tubo digestivo contiene esta burbuja. La zona oscura se ve bajo la cúpula izquierda."):j==77?TEXT("Otra persona, tras cirugía ginecológica. El gas aparece entre la cúpula derecha y el hígado."):TEXT("El borde oscuro ayuda a ubicar el gas. Una placa aislada no confirma de qué gas se trata ni su causa.");
    p.Parrafo(x,yy+43.,w,como,13.8,papel,3);
}


void OP::DatosQuirofano(P& p){
    using namespace TintaPuente;
    namespace AP=AstraPresionAbdominal;
    const int n=Frase;
    const double x=PW+27.,y=PY-.5*PH,w=An-PW-54.,bajo=y+PH;
    p.Caja(PW,y,An-PW,PH,panel);p.Caja(PW,y,1.,PH,surco);
    auto titulo=[&](const TCHAR* fuente,const TCHAR* q){
        p.Txt(x,y+24.,fuente,11.9,agua,true,w);
        p.Txt(x,y+55.,q,20.6,papel,true,w);
    };
    if(n==16||n==17){
        titulo(TEXT("ENSAYO STEP 1     /     WILDING Y COLS."),n==16?TEXT("Qué recibió cada grupo"):TEXT("Reducción media del peso"));
        const double av=n==17?AP::Rampa(U,.06,.71):0.;
        p.Parrafo(x,y+118.,w,n==17?TEXT("A las 68 semanas, en porcentaje respecto al peso inicial. Las dos barras usan la misma escala."):TEXT("Personas adultas con sobrepeso u obesidad y sin diabetes. El estudio distribuyó a los participantes al azar."),15.8,gris,3);
        for(int i=0;i<2;i++){
            const double yy=y+PH*(.333+.207*i);
            const double cantidad=i==0?14.9:2.4;
            const uint32 color=i==0?agua:azul;
            p.Txt(x,yy,i==0?TEXT("Semaglutida"):TEXT("Placebo"),17.,color,true,w*.71);
            if(n==17){
                if(av>.998)p.Txt(x+.68*w,yy,Num(cantidad)+TEXT(" %"),19.,papel,true,w*.32,2);
                p.Caja(x,yy+45.,w,21.,surco);if(av>.0001)p.Caja(x,yy+45.,w*av*cantidad/16.,21.,color);
            }else{
                const double tt=AP::Rampa(U,.05+i*.36,.38+i*.36);
                if(tt>.005)p.Caja(x,yy+40.,tt*w,4.,color);
                if(tt>.35)p.Txt(x,yy+55.,TEXT("También recibió apoyo para cambiar hábitos"),14.2,papel,false,w);
            }
        }
        Ficha(p,x,bajo-137.,w,109.,n==16?TEXT("QUÉ ES EL PLACEBO"):TEXT("CÓMO LEER EL RESULTADO"),n==16?TEXT("Una comparación sin el principio activo. La otra parte del programa se ofreció a ambos grupos."):TEXT("Cada barra resume a un grupo. El resultado medio no predice la respuesta individual ni compara el medicamento con la operación."),ambar,14.);
        return;
    }
    if(n==18){
        titulo(TEXT("DECISIÓN COMPARTIDA    /    CASO SIMULADO"),TEXT("Qué falta antes de elegir"));
        const TCHAR* preg[]={TEXT("¿Cuál es el objetivo de la persona?"),TEXT("¿Qué beneficios y riesgos tiene cada opción?"),TEXT("¿Qué seguimiento será posible?")};
        const TCHAR* sub[]={TEXT("Salud, bienestar y preferencias."),TEXT("Un efecto adverso posible son las náuseas."),TEXT("La valoración y el apoyo continúan después de elegir.")};
        for(int i=0;i<3;i++){
            const double yy=y+121.+i*PH*.196;
            Ficha(p,x,yy,w,PH*.166,preg[i],sub[i],U>.12+.25*i?agua:gris,14.);
        }
        p.Parrafo(x,bajo-110.,w,TEXT("En esta historia se eligió una alternativa quirúrgica. Haber visto un medicamento no significa que se haya administrado o que haya fallado."),14.7,ambar,3);
        return;
    }
    const auto z=AstraQuirofano::Medir(n,U,Reloj);
    const auto v=z.Pulso;
    if(n==57||n==71){
        titulo(TEXT("SÜMER Y COLS.    /    GRUPO DE CONTROL    ·    30 PERSONAS"),TEXT("Cuatro mediciones separadas"));
        p.Txt(x,y+110.,TEXT("Presiones medias de la vía aérea en cm H₂O"),14.3,gris,false,w);
        const double yy=y+178.;
        const TCHAR* instantes[]={TEXT("Antes de introducir gas"),TEXT("Diez min con gas"),TEXT("Cinco min tras retirarlo"),TEXT("Quince min tras retirarlo")};
        p.Txt(x,yy,TEXT("Momento"),13.2,gris,true,w*.48);
        p.Txt(x+.53*w,yy,TEXT("Pico"),13.2,azul,true,w*.18,1);
        p.Txt(x+.74*w,yy,TEXT("Meseta"),13.2,ambar,true,w*.26,1);
        for(int i=0;i<4;i++){
            const double cy=yy+39.+i*PH*.102;
            const auto pp=AP::Registro(i);
            const bool foco=n==71?i==3:U*4.>=i&&U*4.<i+1.;
            p.Caja(x,cy,w,PH*.091,foco?0x173949:pizarra);
            p.Txt(x+12.,cy+15.,instantes[i],13.8,papel,foco,w*.5);
            p.Txt(x+.53*w,cy+12.,Num(pp.Pico),17.,azul,true,.18*w,1);
            p.Txt(x+.74*w,cy+12.,Num(pp.Meseta),17.,ambar,true,.26*w,1);
        }
        Ficha(p,x,bajo-125.,w,106.,TEXT("AL INTERPRETAR LA TABLA"),TEXT("Son promedios de un grupo. No hay una curva continua registrada entre estas cuatro mediciones."),agua,14.);
        return;
    }
    const bool ocultar=n==61;
    const TCHAR* pregunta=n==54?TEXT("Seguí el punto hasta el pico"):n==55?TEXT("El flujo se detiene"):n==56?TEXT("Buscá el tramo horizontal"):
        n==58?TEXT("Antes de introducir gas"):n==60?TEXT("Diez minutos después"):n==61?TEXT("¿Qué falta para interpretar el pico?"):
        n==62?TEXT("Más resistencia al paso del aire"):n==63?TEXT("Volvemos al punto de partida"):n==64?TEXT("Cuesta más expandir el tórax"):
        n==65?TEXT("Dos curvas con el mismo pico"):TEXT("Cinco minutos después del retiro");
    titulo(z.Ensayo?TEXT("MODELO IDEAL    /    MISMO VOLUMEN Y FLUJO"):n<57?TEXT("VENTILADOR    /    UNA RESPIRACIÓN ILUSTRADA"):TEXT("SÜMER Y COLS.    /    MEDIAS    ·    GRUPO C"),pregunta);
    const double x0=x+45.,xa=x+w-12.,l=xa-x0,top=y+144.,base=y+PH*.511;
    auto xy=[&](double t,double pa){return V2(x0+t*l,base-(base-top)*(pa-5.)/30.);};
    p.Txt(x0,y+106.,TEXT("Presión    ·    cm H₂O"),12.5,gris,true,w*.60);
    for(int i:{10,20,30}){const double uy=xy(0.,i).Y;p.Linea2(x0,uy,xa,uy,surco,1.);p.Txt(x,uy-12.,FString::FromInt(i),12.,gris,true,31.,2);}
    if(!ocultar)p.Caja(x0+l*.452,top,.138*l,base-top,ambar,.074f);
    auto dibujar=[&](AP::Punto valor,uint32 color,double fin,double op){
        V2 ant=xy(0.,AP::Curva(valor,0.));
        for(int i=1;i<=200;i++){
            const double seg=FMath::Min(fin,i/200.);
            const auto a=xy(seg,AP::Curva(valor,seg));
            p.Linea2(ant.X,ant.Y,a.X,a.Y,color,2.7,op);
            if(seg>=fin)break;
            ant=a;
        }
    };
    if(n==65)dibujar(AP::Hipotesis(0.),azul,1.,1.);
    else if(n==60||n==62||n==63||n==64||n==70)dibujar(AP::Registro(n==70?1:0),gris,1.,.43);
    dibujar(v,n==65?ambar:agua,ocultar?.42:1.,.47);
    dibujar(v,n==65?ambar:agua,z.Fase,1.);
    const auto marca=xy(z.Fase,z.Presion());
    p.Linea2(marca.X,marca.Y,marca.X,base,agua,1.1,.7f);Aro(p,marca.X,marca.Y,5.,papel,2.8);
    p.Txt(x0,base+9.,TEXT("Inspiración"),12.6,gris,false,l*.38);
    if(!ocultar)p.Txt(x0+.42*l,base+9.,TEXT("Pausa"),12.6,ambar,true,.17*l,1);
    p.Txt(x0+.64*l,base+9.,TEXT("Espiración"),12.6,gris,false,l*.36,2);
    if(n>=54&&n<=56){
        const double y0=base+87.;
        p.Txt(x,y0-21.,TEXT("Flujo"),12.7,gris,true,54.);
        p.Linea2(x0,y0,xa,y0,surco,1.8);
        V2 ant(x0,y0);
        for(int j=1;j<=200;j++){
            const double s=j/200.;
            const V2 v2(x0+s*l,y0+(s<.42?-26.:s<.59?0.:26.*FMath::Exp(-7.7*(s-.59))));
            p.Linea2(ant.X,ant.Y,v2.X,v2.Y,azul,2.3,s<=z.Fase?1.f:.34f);ant=v2;
        }
        p.Txt(x0+.46*l,y0+12.,TEXT("Cero"),11.7,azul,true);
        Punto(p,marca.X,y0+(z.Fase<.42?-26.:0.),papel,4.);
    }else{
        Dato(p,x+11.,base+49.,w*.46,TEXT("Pico"),Num(v.Pico)+TEXT(" cm H₂O"),azul,18.);
        Dato(p,x+.53*w,base+49.,w*.47,TEXT("Meseta"),ocultar?FString(TEXT("¿?")):n==65?Num(AP::Hipotesis(0.).Meseta)+TEXT("   /   ")+Num(v.Meseta):Num(v.Meseta)+TEXT(" cm H₂O"),ambar,18.);
    }
    const TCHAR* pie=n==65?TEXT("Azul, más resistencia. Ámbar, menor distensibilidad. Un mismo pico puede acompañar mesetas diferentes."):n==61?TEXT("Ahora solo conocemos el valor máximo. ¿Qué parte se debe al paso del aire y qué parte a la expansión?"):n==62?TEXT("Se necesita más presión para mover el aire. La diferencia desaparece al detener el flujo."):n==64?TEXT("Con el mismo volumen final, también aumenta la presión necesaria para mantener la expansión."):
        z.Ensayo?TEXT("El tubo recupera su calibre de referencia. Volvemos a partir de las mismas condiciones."):n<57?TEXT("La curva se ha dibujado para leer las fases. El tramo horizontal se interpreta aquí durante una pausa sin esfuerzo respiratorio."):TEXT("El pico y la meseta son medias publicadas. La curva entre los valores es una ilustración. En gris, la referencia anterior.");
    Ficha(p,x,bajo-138.,w,115.,z.Ensayo?TEXT("QUÉ CAMBIÓ EN EL MODELO"):TEXT("CÓMO SE LEE"),n==58?TEXT("Las dos presiones son promedios de treinta personas. La forma de la curva es una ilustración didáctica."):pie,agua,13.9);
}


void OP::Entender(P& p){
    using namespace TintaPuente;
    const auto& n=Q.Nodos[Frase];const int j=n.Urls.Find(n.CitaInicial);
    const double ancho=FMath::Min(628.,An*.407),x=An-23.-ancho,y=PY-.5*PH+22.,h=FMath::Min(504.,PH-47.);
    p.Hit(0.,0.,An,Al,TEXT("op.cerrar"));p.Caja(x,y,ancho,h,tinta,.994f);p.Hit(x,y,ancho,h,TEXT("op.q.nada"));
    p.Caja(x,y,4.,h,agua);p.Txt(x+28.,y+22.,TEXT("PRIMERA LECTURA    /    ")+Dig(Frase+1),12.,agua,true);
    p.Boton(x+ancho-129.,y+12.,110.,35.,TEXT("Cerrar   E"),TEXT("op.cerrar"),false,12.2);
    p.Txt(x+27.,y+64.,n.Termino.ToUpper(),13.3,ambar,true,ancho-52.);
    p.Parrafo(x+27.,y+94.,ancho-52.,n.PreguntaInicial,20.,papel,3);
    p.Parrafo(x+27.,y+188.,ancho-52.,n.Explicacion,16.2,papel,6);
    p.Caja(x+27.,y+h-155.,ancho-54.,1.,surco);
    if(n.Fuentes.IsValidIndex(j))p.Parrafo(x+27.,y+h-140.,ancho-54.,n.Fuentes[j],13.,gris,3);
    p.Boton(x+27.,y+h-68.,ancho*.47-32.,43.,Estado.IsEmpty()?TEXT("Copiar fuente"):Estado,TEXT("op.q.enlace"),false,13.1,azul);
    p.Boton(x+ancho*.47+6.,y+h-68.,ancho*.53-33.,43.,TEXT("Volver al mismo punto"),TEXT("op.cerrar"),true,13.);
}
