#include "AstraProteinas.h"
#include "AstraPantalla.h"
#include "AstraSitio.h"
#include "AstraArbol.h"
#include "AstraMesaAire.h"
#include "AstraRutas.h"
#include "AstraCineRM.h"
#include "AstraMicroRenal.h"
#include "HAL/PlatformApplicationMisc.h"

bool AstraMandoLupaMusculo(FAstraAtlas&,const FString&,double);
void AstraPintaEstudio(FAstraPintor&);
bool AstraTieneEstudio(const FAstraAtlas&);
bool AstraMandoEstudio(FAstraAtlas&,const FString&);
void AstraPintaLupaMusculo(FAstraPintor&);

namespace AstraClases {
using namespace AstraDatos;
using Atlas=FAstraAtlas;
using P=FAstraPintor;
static const TCHAR* const paneles[]={TEXT("aula.analisis"),TEXT("aula.experimento"),TEXT("aula.fisica")};
static const TCHAR* const titulos[]={TEXT("Análisis instrumental"),TEXT("Biología experimental"),TEXT("Biofísica")};
static const TCHAR* const codFarm[]={TEXT("celula"),TEXT("mecanismo"),TEXT("diana"),TEXT("observacion"),TEXT("limite")};
static const TCHAR* const fasesFarm[]={TEXT("Dónde ocurre"),TEXT("Qué se altera"),TEXT("Dónde interviene"),TEXT("Qué se mide"),TEXT("Qué queda pendiente")};
static FString nombre(const Atlas& a,const FString& id){
    if(const int32* j=a.Indice.Find(id))return a.Capitulos[*j].Titulo;
    return TEXT("");
}
static FString modulo(const FString& id){
    if(id==TEXT("lupa_cardio"))return TEXT("Medir el ventrículo en RM");
    if(id==TEXT("lupa_renal"))return TEXT("Medir el filtro renal");
    if(id==TEXT("lupa_musculo"))return TEXT("Medir sarcómeros");
    if(id==TEXT("lupa_arbol"))return TEXT("Localizar la carina");
    if(id==TEXT("lupa_aire"))return TEXT("Leer presión y flujo");
    if(id==TEXT("lupa_fisica"))return TEXT("Probar dos ramas");
    return TEXT("");
}
static bool admite(const Atlas& a,const FString& base,const FString& id){
    if(!base.Len()||!id.Len())return false;
    if(auto* r=a.Vinculos.Find(id))return (*r)->GetArrayField(TEXT("origenes")).ContainsByPredicate([&](const auto& t){return t->AsString()==base;});
    return false;
}
static FObjeto formulario(const Atlas& a){
    if(auto* o=a.Vinculos.Find(a.Cap().Id))return *o;
    return {};
}
static FObjeto centro(const Atlas& a){
    if(admite(a,a.Contexto,a.Cap().Id))if(const auto* t=a.Vinculos.Find(a.Contexto))return *t;
    return formulario(a);
}
static FString leccionFarm(const Atlas& a){
    if(a.Cap().Id.StartsWith(TEXT("fx_")))return a.Cap().Id;
    if(a.Cap().Seccion==TEXT("patologias"))return TEXT("fx_")+a.Cap().Id;
    if(a.Cap().Id==TEXT("m_paso")&&a.E.Frase<17)return TEXT("fx_m_bomba");
    return TEXT("fx_")+a.Vinculo(TEXT("alteracion"));
}
}
FString FAstraAtlas::Vinculo(const FString& Clave)const{
    using namespace AstraClases;
    const auto& c=Cap();
    if(c.Id==TEXT("k_pliegue")&&E.Frase>=8&&E.Frase<=15){
        if(Clave==TEXT("alteracion"))return TEXT("n_piel_calor_extremo");
        if(Clave==TEXT("funcion"))return TEXT("n_piel_calor");
        if(Clave==TEXT("estudio"))return TEXT("k_pliegue");
        if(Clave==TEXT("experimento"))return TEXT("k_pliegue");
        if(Clave==TEXT("panel")||Clave==TEXT("mapa")||Clave==TEXT("corte"))return TEXT("");
        if(auto* via=Vinculos.Find(TEXT("n_piel_calor")))return AstraDatos::Cadena(*via,*Clave);
    }
    if(Clave==TEXT("funcion")&&admite(*this,Contexto,c.Id))return Contexto;
    if(Clave==TEXT("alteracion")){
        if(c.Seccion==TEXT("farmacologia"))return c.Id.Mid(3);
        if(c.Seccion==TEXT("patologias"))return c.Id;
        if(c.Id==TEXT("m_paso")&&E.Frase<17)return TEXT("m_bomba");
    }
    // El mismo capilar enlaza primero con intercambio de oxígeno y después
    // con glucosa y transporte. La escala de la clase conserva el significado.
    if(c.Id==TEXT("m_paso")){
        if(Clave==TEXT("estudio")&&E.Frase<17)return TEXT("m_resonancia");
        if(Clave==TEXT("experimento")&&E.Frase<17)return TEXT("k_pliegue");
        if((Clave==TEXT("pregunta")||Clave==TEXT("lectura")||Clave==TEXT("ensayo")||Clave==TEXT("proceso")||Clave==TEXT("celula")||Clave==TEXT("limite")||Clave==TEXT("ley")||Clave==TEXT("variable"))&&E.Frase<17){
            if(auto* t=Vinculos.Find(TEXT("m_balance")))return AstraDatos::Cadena(*t,*Clave);
        }
    }
    if(Clave==TEXT("funcion")||Clave==TEXT("estudio")||Clave==TEXT("experimento")||Clave==TEXT("panel")||Clave==TEXT("mapa")||Clave==TEXT("corte")||Clave==TEXT("alteracion")){
        const auto o=formulario(*this);
        if((c.Seccion==TEXT("patologias")||c.Seccion==TEXT("farmacologia")||c.Seccion==TEXT("cirugia"))&&Clave!=TEXT("funcion"))return AstraDatos::Cadena(o,*Clave);
        if((Clave==TEXT("estudio")&&c.Seccion==TEXT("analisis"))||(Clave==TEXT("experimento")&&c.Seccion==TEXT("historia")))return c.Id;
        if((c.Id==TEXT("p_rontgen")&&Clave==TEXT("estudio"))||((c.Id==TEXT("p_rx")||c.Id==TEXT("p_lateral"))&&Clave==TEXT("experimento")))return AstraDatos::Cadena(o,*Clave);
        if(Clave==TEXT("panel")&&(c.Seccion==TEXT("analisis")||c.Seccion==TEXT("historia")||AstraDatos::Cadena(o,*Clave).Len()))return AstraDatos::Cadena(o,*Clave);
    }
    return AstraDatos::Cadena(centro(*this),*Clave);
}
bool FAstraAtlas::Explorar(const FString& Orden,double Frac){
    using namespace AstraClases;
    if(AstraSitio::Tocar(*this,Orden,Frac))return true;
    if(AstraMandoEstudio(*this,Orden))return true;
    if(AstraArbol::Orden(*this,Orden,Frac))return true;
    if(Panel==TEXT("lupa_musculo")&&AstraMandoLupaMusculo(*this,Orden,Frac))return true;
    if(AstraMesaAire::Tocar(*this,Orden,Frac)||AstraCineRM::Tocar(*this,Orden,Frac)||AstraMicroRenal::Mando(*this,Orden))return true;
    if(Orden==TEXT("ph.nivel")){SondaPH=FMath::RoundToDouble((1.+Frac*5.)*10.)*.1;return true;}
    if(Orden==TEXT("ph.auto")){SondaPH=-1.;CompararPH=true;return true;}
    if(Orden==TEXT("ph.compara")){
        bool muestra=(E.Frase+E.Fase>=(E.Frase<6?4.58:7.34)||SondaPH>=0.)&&CompararPH;
        SondaPH=0.;CompararPH=!muestra;return true;
    }
    if(Orden==TEXT("aula.farmaco")||Orden==TEXT("seccion.farmacologia")){
        if(auto* j=Indice.Find(leccionFarm(*this)))Ver(*j);
        return true;
    }
    if(Orden==TEXT("seccion.normal")||Orden==TEXT("seccion.patologias")||Orden==TEXT("seccion.analisis")||Orden==TEXT("seccion.historia")){
        const TCHAR* tipo=Orden==TEXT("seccion.normal")?TEXT("funcion"):Orden==TEXT("seccion.patologias")?TEXT("alteracion"):Orden==TEXT("seccion.analisis")?TEXT("estudio"):TEXT("experimento");
        if(auto* j=Indice.Find(Vinculo(tipo))){Ver(*j);return true;}
    }
    if(Orden.StartsWith(TEXT("punto."))&&Cap().Etapa.Num()){
        const int32 etapa=FCString::Atoi(*Orden.Mid(6));int32 pos=Cap().Etapa.Find(etapa);
        if(Cap().Inicio.IsValidIndex(pos))MoverTiempo(Cap().Inicio[pos]+.01);
        return true;
    }
    if(Orden.StartsWith(TEXT("ubicacion."))){
        if(auto* j=Indice.Find(Orden.Mid(10)))Ver(*j);
        return true;
    }
    if(Orden==TEXT("ubicacion")){
        if(auto* j=Indice.Find(Vinculo(TEXT("mapa")))){Ver(*j);return true;}
        return true;
    }
    if(Orden.StartsWith(TEXT("vercorte."))){
        int32* i=TC.PorId.Find(Orden.Mid(9));
        if(i){Tocar(TEXT("tc"));TC.Eligir(*i);InicioTC=FMath::Max(0,*i-4);}
        return true;
    }
    if(Orden.StartsWith(TEXT("mesa.cita."))){
        const int32 j=FCString::Atoi(*Orden.Mid(10));
        const bool esBio=Panel==TEXT("aula.experimento");
        const bool clinica=Panel==TEXT("aula.analisis")&&(Cap().Seccion==TEXT("patologias")||Cap().Seccion==TEXT("farmacologia"));
        const FString K=clinica?leccionFarm(*this):Vinculo(esBio?TEXT("experimento"):Panel==TEXT("aula.analisis")?TEXT("estudio"):TEXT("funcion"));
        if(auto* k=Indice.Find(K)){
            const auto& Texto=Capitulos[*k];if(Texto.Urls.IsValidIndex(j)){FPlatformApplicationMisc::ClipboardCopy(*Texto.Urls[j]);Estado=TEXT("Enlace copiado");}
        }
        return true;
    }
    if(Orden==TEXT("mesa.menos")||Orden==TEXT("mesa.mas")){
        PaginaRelacion=FMath::Max(0,PaginaRelacion+(Orden==TEXT("mesa.mas")?1:-1));Estado.Reset();return true;
    }
    if(Orden.StartsWith(TEXT("aula."))||Orden==TEXT("lupa_arbol")||Orden==TEXT("lupa_aire")||Orden==TEXT("lupa_fisica")||Orden==TEXT("lupa_cardio")||Orden==TEXT("lupa_renal")||Orden==TEXT("lupa_musculo")){
        if(Panel.IsEmpty())Restaurando=!Pausa;
        if(!Pausa)CambiarPausa();
        Estado.Reset();PaginaRelacion=0;
        if(Panel.StartsWith(TEXT("aula."))&&Orden.StartsWith(TEXT("lupa_")))ContextoPrevio=Panel;
        else ContextoPrevio.Reset();
        Panel=Orden==TEXT("lupa_fisica")?TEXT("lupa_aire"):Orden;
        if(Panel==TEXT("lupa_arbol"))AstraArbol::Abrir(*this);
        if(Panel==TEXT("lupa_renal"))AstraMicroRenal::Abrir(*this);
        if(Panel==TEXT("lupa_cardio"))AstraCineRM::Abrir(*this);
        if(Panel==TEXT("lupa_aire"))AstraMesaAire::Abrir(*this,Orden==TEXT("lupa_fisica"));
        return true;
    }
    return false;
}
void AstraFilaClases(FAstraPintor& P){
    auto& a=P.A;
    const FString& sec=a.Cap().Seccion;
    double x=300;
    struct FC{const TCHAR* n;const TCHAR* c;bool sel;};
    FC grupos[]={
        {TEXT("Anatomía"),TEXT("seccion.normal"),sec==TEXT("normal")},
        {TEXT("Análisis instrumental"),TEXT("aula.analisis"),sec==TEXT("analisis")},
        {TEXT("Biología experimental"),TEXT("aula.experimento"),sec==TEXT("historia")},
        {TEXT("Biofísica"),TEXT("aula.fisica"),false},
        {TEXT("Patologías"),TEXT("seccion.patologias"),sec==TEXT("patologias")},
        {TEXT("Farmacología"),TEXT("aula.farmaco"),sec==TEXT("farmacologia")},
        {TEXT("Cirugía"),TEXT("seccion.cirugia"),sec==TEXT("cirugia")}
    };
    const int n=a.Cap().Grupo==TEXT("Pulmón")?7:6;
    double total=0;
    for(int i=0;i<n;i++)total+=P.Mide(grupos[i].n,12,true)+31.;
    const bool Lab=a.Panel.IsEmpty()&&!a.MesaRA;
    const double esc=FMath::Min(1.,(P.W-(Lab?623.:470.))/total);
    for(int i=0;i<n;i++){
        const auto& f=grupos[i];const double wd=esc*(P.Mide(f.n,12,true)+31.);
        P.Txt(x+7,81,f.n,12,f.sel?P.Menta:P.Gris,f.sel,wd-16,1);
        if(f.sel)P.Caja(x,116,wd-3,3,P.Menta);
        P.Hit(x,66,wd-2,49,f.c);
        x+=wd;
    }
    if(Lab)P.Boton(P.W-310,74,145,34,TEXT("Laboratorio   P"),TEXT("pr.abrir"),false,11,P.Menta);
    if(a.Panel.IsEmpty())P.Boton(P.W-154,74,133,34,TEXT("Modo cine"),TEXT("cine"),false,11);
}

namespace AstraClases {
static void mostrar(P& p){
    auto& a=p.A;const int modo=a.Panel==paneles[0]?0:a.Panel==paneles[1]?1:2;
    const FString base=a.Vinculo(TEXT("funcion")),caso=a.Vinculo(TEXT("alteracion"));
    const FString estudio=a.Vinculo(TEXT("estudio")),bio=a.Vinculo(TEXT("experimento"));
    const FString k=modo==0?estudio:modo==1?bio:base;
    const bool clinica=modo==0&&(a.Cap().Seccion==TEXT("patologias")||a.Cap().Seccion==TEXT("farmacologia"));
    const bool metodo=clinica&&(k.StartsWith(TEXT("rm_"))||k==TEXT("m_pet")||k==TEXT("c_resonancia"));
    const bool inicioO2=base==TEXT("m_paso")&&a.Cap().Id==base&&a.E.Frase<17;
    const FObjeto* origen=a.Vinculos.Find(inicioO2?TEXT("m_balance"):base);
    bool distinto=modo!=2&&origen&&Cadena(*origen,modo?TEXT("experimento"):TEXT("estudio"))!=k;
    if(a.Cap().Seccion==TEXT("cirugia")&&modo<2)distinto=true;
    if(a.Cap().Id==k&&modo<2)distinto=true;
    const auto* detalle=a.Vinculos.Find(clinica?a.Cap().Id:k);
    const bool propio=(clinica||distinto)&&detalle!=nullptr;
    auto lee=[&](const TCHAR* clave){
        if(propio){
            const FString nombreLocal=FString(FCString::Strcmp(clave,TEXT("ensayo"))==0?TEXT("lectura"):clave)+TEXT("Local");
            FString valor; if((*detalle)->TryGetStringField(nombreLocal,valor)&&!valor.IsEmpty())return valor;
        }
        return a.Vinculo(clave);
    };
    const int32* n=a.Indice.Find(k);const double w=p.W,h=p.H;
    const double iz=38.,m=FMath::Min(w*.267,420.),cx=iz+m+46.,an=w-iz-cx;
    const uint32 fondo=0x081521,verde=p.Menta,gris=p.Gris,azul=p.Azul;
    p.Caja(0,65,w,h-65,fondo);
    p.Caja(0,65,m+iz,h-65,0x0E2130);
    p.Txt(iz,97,TEXT("FUNCIÓN DE REFERENCIA"),11,verde,true,m-25);
    p.Parrafo(iz,126,m-29,nombre(a,base),19,p.Blanco,2,false,true);
    p.Caja(iz,203,m-28,1,p.Linea);
    p.Txt(iz,229,TEXT("ZONA DE ESTUDIO"),10,p.Tenue,true,m-27);
    p.Parrafo(iz,252,m-30,lee(TEXT("celula")),14,p.Blanco,3);
    p.Txt(iz,355,TEXT("ACERCAMIENTOS"),10,p.Tenue,true,m-30);
    for(int j=0;j<3;j++){
        double y=384+j*52.;
        p.Boton(iz,y,m-32,44,titulos[j],paneles[j],modo==j,13);
    }
    p.Txt(iz,582,TEXT("MISMO PROCESO"),10,p.Tenue,true,m-28);
    p.Boton(iz,611,m-32,42,TEXT("Anatomía     /     ")+nombre(a,base),TEXT("ir.")+base,false,11);
    p.Boton(iz,662,m-32,42,TEXT("Patología     /     ")+nombre(a,caso),TEXT("ir.")+caso,false,11,p.Rojo);
    p.Boton(iz,713,m-32,42,TEXT("Farmacología y tratamiento"),TEXT("aula.farmaco"),false,12,p.Oro);
    if(AstraTieneEstudio(a))p.Boton(iz,763,m-32,38,TEXT("Leer un estudio del caso"),TEXT("aula.publicacion"),false,12,p.Menta);
    p.Parrafo(iz,h-86,m-30,TEXT("Al cerrar recuperás el mismo instante de la clase. Los enlaces se copian al portapapeles."),11,p.Gris,3);
    p.Txt(cx,89,a.Cap().Grupo.ToUpper()+TEXT("    /    ")+FString(titulos[modo]).ToUpper(),11,verde,true,an-179.);
    p.Boton(w-176,86,137,38,TEXT("Cerrar   ×"),TEXT("atras"),false,12);
    p.Parrafo(cx,127,an-32,lee(TEXT("pregunta")),21,p.Blanco,2,false,true);
    if(!n){p.Txt(cx,265,TEXT("Sin lección vinculada."),16,p.Rojo,true);return;}
    const auto& c=a.Capitulos[*n];
    auto bloque=[&](double y,const FString& num,const FString& tema,const FString& frase,uint32 color){
        p.Caja(cx,y,3,91,color);
        p.Txt(cx+23,y-2,num+TEXT("   /   ")+tema,11,color,true,an-48);
        p.Parrafo(cx+23,y+24,an-48,frase,14,p.Blanco,3);
    };
    bloque(217,TEXT("01"),modo==2?TEXT("MAGNITUD O PRINCIPIO"):clinica?TEXT("QUÉ SE PUEDE MEDIR"):modo==0?TEXT("CÓMO SE LEE"):propio?TEXT("OBSERVACIÓN"):TEXT("QUÉ SE COMPARÓ"),
        lee(modo==2?TEXT("ley"):modo==0?TEXT("lectura"):TEXT("ensayo")),modo==2?p.Oro:verde);
    bloque(328,TEXT("02"),modo==2?TEXT("CONSECUENCIA"):clinica?TEXT("QUÉ SE ALTERA"):propio?TEXT("CÓMO SE INTERPRETA"):TEXT("QUÉ EXPLICA"),lee(TEXT("proceso")),azul);
    bloque(439,TEXT("03"),propio&&!clinica?TEXT("PARA RECORDAR"):TEXT("LÍMITE DE LA INTERPRETACIÓN"),lee(TEXT("limite")),p.Oro);
    const double altura=FMath::Max(0.,h-900.);
    const double y0=560.+.28*altura;
    p.Caja(cx,y0,an,121,0x112B37);
    p.Txt(cx+19,y0+10,FString(metodo?TEXT("OTRA MUESTRA    /    EJEMPLO DEL MÉTODO    /    "):clinica?TEXT("CLASE DE CONTEXTO     /     "):TEXT("CLASE RELACIONADA     /     "))+c.Grupo.ToUpper(),10,verde,true,an-226.);
    p.Txt(cx+18,y0+33,c.Titulo,17,p.Blanco,true,an-245.);
    p.Txt(cx+18,y0+70,c.Bajada,12,gris,false,an-245.);
    p.Boton(cx+an-213,y0+16,190,40,a.Cap().Id==k?TEXT("Repetir la clase"):TEXT("Ver la clase   ›"),TEXT("ir.")+k,true,12);
    auto panel=lee(TEXT("panel"));if(modo==2&&panel==TEXT("lupa_aire"))panel=TEXT("lupa_fisica");
    if(modulo(panel).Len())p.Boton(cx+an-213,y0+65,190,39,modulo(panel),panel,false,11,verde);
    else if(lee(TEXT("mapa")).Len())p.Boton(cx+an-213,y0+65,190,39,TEXT("Ubicar en el cuerpo"),TEXT("ubicacion"),false,11,azul);
    else if(a.TC.PorId.Contains(lee(TEXT("corte"))))p.Boton(cx+an-213,y0+65,190,39,TEXT("Ver órgano en TC"),TEXT("vercorte.")+lee(TEXT("corte")),false,11,azul);
    const double y1=y0+147.;
    const int32* respaldo=clinica?a.Indice.Find(leccionFarm(a)):n;
    const auto& fuente=respaldo?a.Capitulos[*respaldo]:c;
    p.Txt(cx,y1,clinica?TEXT("FUENTES DEL CASO Y DEL TRATAMIENTO   /   CLIC PARA COPIAR EL ENLACE"):TEXT("FUENTES DE LA CLASE   /   CLIC PARA COPIAR EL ENLACE"),10,p.Tenue,true,an-265.);
    if(a.Estado.Len())p.Txt(cx+an-221,y1,a.Estado,11,verde,true,218,2);
    const int32 nf=FMath::Clamp(int((h-y1-79.)/34.),1,8),np=FMath::Max(1,(fuente.Fuentes.Num()+nf-1)/nf);
    const int32 pagina=FMath::Clamp(a.PaginaRelacion,0,np-1);
    for(int i=0;i<nf;i++){
        const int32 j=pagina*nf+i;if(!fuente.Fuentes.IsValidIndex(j))break;
        const double y=y1+30+i*34;
        p.Caja(cx,y,an,1,p.Linea);
        p.Txt(cx+6,y+6,FString::FromInt(j+1),11,verde,true,34);
        p.Txt(cx+43,y+5,fuente.Fuentes[j],12,p.Blanco,false,an-149);
        p.Txt(cx+an-96,y+6,TEXT("Copiar"),11,azul,true,89.,2);
        p.Hit(cx,y,an,33,TEXT("mesa.cita.")+FString::FromInt(j));
    }
    if(np>1){
        const double baseY=h-42;
        if(pagina>0)p.Boton(cx,baseY,69,29,TEXT("‹"),TEXT("mesa.menos"));
        p.Txt(cx+77,baseY+5,FString::Printf(TEXT("%d / %d"),pagina+1,np),11,p.Gris,true,99.,1);
        if(pagina+1<np)p.Boton(cx+184,baseY,69,29,TEXT("›"),TEXT("mesa.mas"));
    }
}
}
bool AstraMesa(FAstraPintor& p){
    const auto& s=p.A.Panel;
    if(s==TEXT("lupa_molecula"))AstraSitio::Pintar(p);
    else if(s==TEXT("lupa_renal"))AstraMicroRenal::Pintar(p);
    else if(s==TEXT("lupa_arbol"))AstraArbol::Mostrar(p);
    else if(s==TEXT("lupa_aire"))AstraMesaAire::Pintar(p);
    else if(s==TEXT("lupa_cardio"))AstraCineRM::Pintar(p);
    else if(s==TEXT("lupa_musculo"))AstraPintaLupaMusculo(p);
    else if(s==TEXT("aula.publicacion"))AstraPintaEstudio(p);
    else if(s==TEXT("aula.rutas"))AstraRutas::Mostrar(p);
    else if(s.StartsWith(TEXT("aula.")))AstraClases::mostrar(p);
    else return false;
    return true;
}
void AstraLateralUbicar(FAstraPintor& p,double Y){
    auto& a=p.A;
    const auto id=a.Vinculo(TEXT("mapa")),prueba=a.Vinculo(TEXT("panel"));
    if(AstraSitio::Tiene(a.Cap().Id)){
        p.Boton(19,Y,114,36,TEXT("Molécula 3D"),TEXT("lupa_molecula"),false,10,p.Menta);
        if(id.Len()&&a.Cap().Id!=id)p.Boton(141,Y,121,36,TEXT("Ubicar"),TEXT("ubicacion"),false,11);
        else p.Boton(141,Y,121,36,TEXT("Explicación"),TEXT("explica"),false,11);
    }else if(a.Cap().Id==TEXT("p_organo")){
        p.Boton(19,Y,114,36,TEXT("Dos modelos"),TEXT("formas.ir.2242"),false,10,p.Menta);
        p.Boton(141,Y,121,36,TEXT("Ubicar"),TEXT("ubicacion"),false,11);
    }else if(a.Cap().Id==TEXT("p_ramas")){
        p.Boton(19,Y,114,36,TEXT("Carina en TC"),TEXT("lupa_arbol"),false,10,p.Menta);
        p.Boton(141,Y,121,36,TEXT("Ubicar"),TEXT("ubicacion"),false,11);
    }else if(id.Len()&&a.Cap().Id!=id){
        p.Boton(19,Y,114,36,TEXT("Ubicar"),TEXT("ubicacion"),false,11,p.Menta);
        p.Boton(141,Y,121,36,TEXT("Explicación"),TEXT("explica"),false,11);
    }else if(AstraClases::modulo(prueba).Len()){
        p.Boton(19,Y,114,36,TEXT("Medir"),prueba,false,11,p.Menta);
        p.Boton(141,Y,121,36,TEXT("Explicación"),TEXT("explica"),false,11);
    }else p.Boton(19,Y,243,36,TEXT("Explicación completa"),TEXT("explica"),false,12);
}
void AstraLeccionFarmaco(FAstraPintor& p,double iz,double t,double an,double b){
    using namespace AstraClases;
    auto& a=p.A;const auto& c=a.Cap();
    if(c.Seccion!=TEXT("farmacologia")||!a.Panel.IsEmpty()||!a.VerCapas)return;
    const FString id=c.Id.Mid(3);
    const auto* f=a.Medicacion.Find(id);if(!f)return;
    int fase=c.Etapa.IsValidIndex(a.E.Frase)?FMath::Clamp(c.Etapa[a.E.Frase],0,4):0;
    double x=iz+an*.573,w=an*.427-24.,y=t+(a.VistaLimpia?122.:61.),alto=b-y-23.;
    p.Caja(x,y,w,alto,0x0B1B28,.976f);
    p.Caja(x,y,3,alto,0x3F6172);
    p.Txt(x+22,y+15,TEXT("CASO    /    ")+nombre(a,id).ToUpper(),11,p.Menta,true,w-42);
    p.Parrafo(x+22,y+40,w-47,AstraDatos::Cadena(*f,TEXT("intervencion")),17,p.Blanco,2,false,true);
    const double d=FMath::Clamp((alto-305.)/5.,36.,56.);
    const double y0=y+116.;
    double incremento=0.;
    for(int i=0;i<5;i++){
        const bool activa=i==fase;
        double yy=y0+d*i+incremento;
        const uint32 clr=i==4?p.Oro:i==1?p.Rojo:p.Menta;
        if(activa){
            const FString texto=AstraDatos::Cadena(*f,codFarm[i]);
            const double disponible=alto-173.-5.*d;
            const double h=FMath::Clamp(disponible,107.,168.);
            p.Caja(x+12,yy-6,w-24,d+h,0x173241);
            p.Caja(x+12,yy-6,3,d+h,clr);
            p.Parrafo(x+57,yy+d-4,w-90,texto,a.VistaLimpia?15.:13.5,p.Blanco,6);
            incremento+=h+4.;
        }
        p.Txt(x+23,yy+5,FString::Printf(TEXT("%02d"),i+1),11,activa?clr:p.Tenue,true,31);
        p.Txt(x+57,yy+4,fasesFarm[i],13,activa?clr:p.Gris,true,w-86.);
        if(!a.VistaLimpia)p.Hit(x+14,yy-5,w-28,d,TEXT("punto.")+FString::FromInt(i));
    }
    if(!a.VistaLimpia&&AstraTieneEstudio(a)){
        if(AstraSitio::Tiene(id))p.Boton(x+17.,b-69.,w-222.,35.,TEXT("Molécula 3D"),TEXT("lupa_molecula"),false,12,p.Oro);
        else p.Txt(x+19,b-59,TEXT("Material educativo"),10,p.Tenue,true,w-219.);
        p.Boton(x+w-196.,b-69.,180.,35.,TEXT("Leer un estudio"),TEXT("aula.publicacion"),false,12,p.Menta);
    }else p.Txt(x+22,b-61,TEXT("Material educativo     /     Sin indicación individual"),10,p.Tenue,true,w-44.);
    p.Caja(iz+28,b-64,an*.53,39,p.Fondo,.91f);
    FString fuente=TEXT("Referencia anatómica     /     ")+AstraDatos::Cadena(*f,TEXT("celula"));
    if(fase==2&&AstraSitio::Tiene(id))fuente=AstraSitio::NombreCorto(id);
    if(fase==2&&id==TEXT("p_bronquio"))fuente=TEXT("7DHI    /    Receptor β₂ humano modificado y salbutamol");
    if(fase==2&&id==TEXT("c_embolia"))fuente=TEXT("2P16    /    Factor Xa humano y apixabán");
    p.Txt(iz+40,b-57,fuente,12,p.Menta,true,an*.52-22);
}

