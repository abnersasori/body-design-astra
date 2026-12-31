#include "AstraOperacionTinta.h"
#include "HAL/PlatformApplicationMisc.h"

using OP=FAstraOperacion;
namespace EvidenciaPuente {
using Item=OP::LecturaFigura;
// La ruta se obtiene exclusivamente de la edición instalada. Los documentos recuperados sólo la identifican.
static bool Admision(const Item& r){
    const auto& d=r.PasoID;
    if(r.Acceso==TEXT("escena"))return true;
    if(r.Acceso==TEXT("eco"))return d==TEXT("via")||d==TEXT("sonda")||d==TEXT("plano")||d==TEXT("latido");
    if(r.Acceso==TEXT("curva"))return d==TEXT("inversion")||d==TEXT("relectura");
    if(r.Acceso==TEXT("foto"))return d==TEXT("relectura");
    if(r.Acceso==TEXT("caso"))return d==TEXT("espasmo")||d==TEXT("nitrato")||d==TEXT("reevaluacion");
    if(r.Acceso==TEXT("estudio"))return d==TEXT("mediciones")||d==TEXT("externa");
    return false;
}
static FString MarcaDePelicula(double segundos){
    using namespace TintaPuente;
    const int t=FMath::Max(0,int(segundos));
    return Dig(t/3600)+TEXT(":")+Dig(t/60%60)+TEXT(":")+Dig(t%60);
}
}
void OP::CargarFiguras(const A& a){
    // Un catálogo incompleto no impide entrar en la clase ni consultar el índice de texto.
    auto raiz=AstraDatos::Leer(TEXT("operacion/figuras.json"));
    double version=0.;
    if(!raiz||!raiz->TryGetNumberField(TEXT("version"),version)||version!=1.||!raiz->HasTypedField<EJson::Array>(TEXT("figuras")))return;
    const auto& datos=raiz->GetArrayField(TEXT("figuras"));
    if(datos.IsEmpty()||datos.Num()>500)return;
    TArray<LecturaFigura> leidas;
    TArray<int32> grupos;
    TSet<FString> ids;
    int32 resto=0;
    for(const auto& valor:datos){
        if(!valor.IsValid()||valor->Type!=EJson::Object)return;
        const auto j=valor->AsObject();if(!j)return;
        auto lee=[&](const TCHAR* id,FString& texto,int lim){
            if(!j->TryGetStringField(id,texto)||texto.IsEmpty()||texto.Len()>lim)return false;
            for(int k=0;k<texto.Len();k++)if(texto[k]<32)return false;
            return true;
        };
        auto natural=[&](const TCHAR* id,int32& n){
            double x0=0.;
            if(!j->TryGetNumberField(id,x0)||!FMath::IsFinite(x0)||x0<0.||x0>9999.)return false;
            n=int32(x0);return x0==double(n);
        };
        LecturaFigura r;
        if(!lee(TEXT("id"),r.Id,96)||ids.Contains(r.Id)||!lee(TEXT("nombre"),r.Nombre,60)
          ||!lee(TEXT("pregunta"),r.Pregunta,128)||!lee(TEXT("familia"),r.Familia,56)||!lee(TEXT("fuente"),r.Fuente,300)
          ||!lee(TEXT("enlace"),r.Enlace,768)||!r.Enlace.StartsWith(TEXT("https://"))||r.Enlace.Contains(TEXT(" "))
          ||!lee(TEXT("leyenda"),r.Leyenda,1500)||!lee(TEXT("voz"),r.Voz,1600)
          ||!lee(TEXT("paso"),r.PasoID,64)||!lee(TEXT("acceso"),r.Acceso,16)||!lee(TEXT("previo"),r.Previo,26)
          ||!natural(TEXT("grupo"),r.Grupo)||!natural(TEXT("numero"),r.Numero)||!natural(TEXT("total"),r.Total)
          ||!natural(TEXT("frase"),r.Frase)||!natural(TEXT("orden"),r.Orden)
          ||!j->TryGetNumberField(TEXT("tiempo"),r.Tiempo)||!FMath::IsFinite(r.Tiempo)||r.Tiempo<0.||r.Tiempo>86400.
          ||!EvidenciaPuente::Admision(r))return;
        if(!r.Previo.Equals(FString::Printf(TEXT("Ficha%02d_%02d.jpg"),r.Orden,r.Frase),ESearchCase::CaseSensitive))return;
        const int32* idx=PorID.Find(r.PasoID);
        if(!idx||!Pasos.IsValidIndex(*idx)||Pasos[*idx].Orden!=r.Orden||!a.Capitulos.IsValidIndex(Pasos[*idx].Indice))return;
        const auto& curso=a.Capitulos[Pasos[*idx].Indice];
        if(!curso.Inicio.IsValidIndex(r.Frase)||!curso.Frases.IsValidIndex(r.Frase)||!curso.Frases[r.Frase].Equals(r.Voz,ESearchCase::CaseSensitive))return;
        if(resto==0){
            if(r.Grupo!=grupos.Num()||!r.Total||r.Numero)return;
            grupos.Add(leidas.Num());resto=r.Total;
        }
        if(r.Grupo!=grupos.Num()-1||r.Numero!=leidas.Num()-grupos.Last()||r.Total-r.Numero!=resto)return;
        resto--;ids.Add(r.Id);leidas.Add(MoveTemp(r));
    }
    if(resto!=0||grupos.IsEmpty())return;
    Figuras=MoveTemp(leidas);PrimerasFiguras=MoveTemp(grupos);
}
int32 OP::FiguraDe(const FAstraResultadoCardio& r)const{
    if(r.Origen!=TEXT("bypass")||r.FraseOperacion<0||r.LeyendaOperacion.IsEmpty()||r.AccesoOperacion.IsEmpty())return INDEX_NONE;
    return Figuras.IndexOfByPredicate([&](const LecturaFigura& u){
        return u.PasoID==r.Id&&r.Comando==TEXT("bypass ")+u.PasoID&&u.Frase==r.FraseOperacion
            &&r.AccesoOperacion==u.Acceso&&r.Fuente==u.Enlace&&u.Voz.Equals(r.TextoRelato,ESearchCase::CaseSensitive)
            &&u.Leyenda.Equals(r.LeyendaOperacion,ESearchCase::CaseSensitive);
    });
}


// La locución y la marcha del medidor usan relojes propios. Entrar al lector conserva el punto de la clase.
void OP::VerFigura(A& a,bool interactiva){
    if(!Figuras.IsValidIndex(Figura)||Panel!=TEXT("figuras"))return;
    const auto r=Figuras[Figura];
    const int* destino=PorID.Find(r.PasoID);
    if(!destino||!a.Capitulos.IsValidIndex(Pasos[*destino].Indice))return;
    const auto& cap=a.Capitulos[Pasos[*destino].Indice];
    if(!cap.Inicio.IsValidIndex(r.Frase)||!cap.Frases.IsValidIndex(r.Frase)||cap.Frases[r.Frase]!=r.Voz)return;
    Derivar(a,TEXT("bypass ")+r.PasoID,r.Frase);
    if(!Activa(a)||N().Id!=r.PasoID)return;
    if(!interactiva||r.Acceso==TEXT("escena")||!HabilitaCaso())return;
    // Determinar la frase antes del primer cuadro evita abrir el estado del capítulo anterior.
    Calcular(a,0.);
    if(Frase!=r.Frase)return;
    MandoDeCaso(a,TEXT("op.estudio.abrir"),0.);
    if(!Lector.Activa())return;
    if(GrupoEstudio()){
        if(Es(TEXT("externa"))){
            Estudio.Elegir(2,r.Frase==4?0:r.Frase==6?2:1);
            Estudio.Medida=(r.Frase==1||r.Frase==6)?2:0;
        }else{
            Estudio.Elegir(r.Frase==1?0:1,1);Estudio.Medida=r.Frase==6?1:0;
        }
        Lector.Reloj=Estudio.Reloj();
    }
    // La foto de cirugía sigue detrás del mando explícito «Ver foto quirúrgica».
}
bool OP::MandarFigura(A& a,const FString& c){
    auto pos=[&](const FString& pre)->int32{
        const FString s=c.Mid(pre.Len());
        if(!c.StartsWith(pre)||s.IsEmpty()||s.Len()>3||!s.IsNumeric())return INDEX_NONE;
        const int n=FCString::Atoi(*s);
        return FString::FromInt(n)==s?n:INDEX_NONE;
    };
    if(Panel==TEXT("buscar")){
        if(Figuras.IsEmpty())return true;
        if(c==TEXT("op.fig.abrir")){
            if(!Figuras.IsValidIndex(Figura))Figura=0;
            Panel=TEXT("figuras");
        }else{
            const int i=pos(TEXT("op.fig.leer."));
            if(Busca.Resultados.IsValidIndex(i)){
                const int v=FiguraDe(Busca.Resultados[i]);
                if(v!=INDEX_NONE){Figura=v;Panel=TEXT("figuras");}
            }
        }
        return true;
    }
    if(Panel!=TEXT("figuras")||!Figuras.IsValidIndex(Figura))return true;
    const auto& r=Figuras[Figura];
    if(c==TEXT("op.fig.atras")||c==TEXT("op.volver")||c==TEXT("op.cerrar")||c==TEXT("atras")){
        if(ConsultaExterna){ConsultaExterna=false;Menu(a,TEXT(""));}else Panel=TEXT("buscar");
        return true;
    }
    if(c==TEXT("op.fig.voz")||c==TEXT("op.fig.estudiar")){VerFigura(a,c==TEXT("op.fig.estudiar"));return true;}
    if(c==TEXT("op.fig.copiar")){
        FPlatformApplicationMisc::ClipboardCopy(*r.Enlace);Estado=TEXT("Enlace copiado");return true;
    }
    const int tam=PrimerasFiguras.Num(),n=Figuras.Num();
    const int sel=pos(TEXT("op.fig.grupo."));
    const int ant=Figura;
    if(PrimerasFiguras.IsValidIndex(sel))Figura=PrimerasFiguras[sel];
    else if(c==TEXT("op.fig.anterior"))Figura=(ant+n-1)%n;
    else if(c==TEXT("op.fig.siguiente"))Figura=(ant+1)%n;
    else if(c==TEXT("op.fig.arriba"))Figura=PrimerasFiguras[(r.Grupo+tam-1)%tam];
    else if(c==TEXT("op.fig.abajo"))Figura=PrimerasFiguras[(r.Grupo+1)%tam];
    else if(c==TEXT("op.fig.bloqueantes"))Figura=PrimerasFiguras[FMath::Max(0,(r.Grupo/14-1)*14)];
    else if(c==TEXT("op.fig.bloquedespues"))Figura=PrimerasFiguras[FMath::Min(tam-1,(r.Grupo/14+1)*14)];
    if(Figura!=ant&&Estado==TEXT("Enlace copiado"))Estado.Reset();
    return true;
}

void OP::PresentarFiguras(P& p){
    using namespace TintaPuente;
    if(!Figuras.IsValidIndex(Figura))return;
    const auto& r=Figuras[Figura];
    const bool foto=r.Acceso==TEXT("foto"),solo=r.Acceso==TEXT("escena");
    const double w=FMath::Min(1500.,p.W-72.),x=.5*(p.W-w),h=816.,y=.5*(p.H-h);
    const double l=x+30.,an=FMath::Min(316.,w*.224),der=x+w-30.,u=l+an+32.,rw=der-u;
    p.Caja(x,y,w,h,panel);p.Caja(x,y,w,3.,agua);p.Hit(x,y,w,h,TEXT("op.nada"));
    p.Txt(l,y+22.,TEXT("OPERACIÓN    /    ÍNDICE DE EVIDENCIA"),11.8,agua,true,an);
    p.Txt(l,y+46.,TEXT("Leer las figuras"),23.,papel,true,an);
    p.Boton(der-201.,y+23.,201.,45.,ConsultaExterna?TEXT("‹   A la clase      Esc"):TEXT("‹   Buscar         Esc"),TEXT("op.fig.atras"),false,13.);
    p.Txt(u,y+22.,r.Familia.ToUpper(),12.,agua,true,rw-214.);
    p.Txt(u,y+44.,r.Pregunta,20.,papel,true,rw-211.);
    p.Caja(l,y+94.,der-l,1.,surco);
    const int32 inicio=(r.Grupo/14)*14,fin=FMath::Min(inicio+14,PrimerasFiguras.Num());
    for(int i=inicio;i<fin;i++){
        const auto& v=Figuras[PrimerasFiguras[i]];
        const double z=y+108.+(i-inicio)*45.25;
        const bool actual=r.Grupo==i,hover=Dentro(p,l,z,an,42.);
        p.Caja(l,z,an,42.,actual?0x174039:hover?pizarra:0x0E202F);
        if(actual)p.Caja(l,z,3.,42.,agua);
        p.Txt(l+13.,z+12.,Dig(i+1),11.8,actual?agua:gris,true,32.);
        p.Txt(l+47.,z+2.,v.Nombre,12.95,actual?agua:papel,true,an-56.);
        p.Txt(l+47.,z+22.,v.Familia+TEXT("   ·   ")+FString::FromInt(v.Total)+TEXT(" lecturas"),10.8,gris,false,an-55.);
        p.Hit(l,z,an,42.,TEXT("op.fig.grupo.")+FString::FromInt(i));
    }
    p.Caja(l+an+15.,y+108.,1.,679.,surco);
    if(PrimerasFiguras.Num()>14){
        if(inicio>0)p.Boton(l,y+753.,an*.47,35.,TEXT("‹   Anteriores"),TEXT("op.fig.bloqueantes"),false,12.);
        if(fin<PrimerasFiguras.Num())p.Boton(l+an*.51,y+753.,an*.49,35.,TEXT("Siguientes   ›"),TEXT("op.fig.bloquedespues"),false,12.);
    }else p.Txt(l,y+763.,FString::FromInt(Figuras.Num())+TEXT(" lecturas    ·    Flechas para recorrer"),11.5,gris,false,an);
    const double pw=FMath::Min(668.,rw*.612),ph=pw*9./16.,gx=u+pw+25.,gw=der-gx,sy=y+143.;
    p.Txt(u,y+111.,TEXT("PLANO DE LA CLASE    /    ")+EvidenciaPuente::MarcaDePelicula(r.Tiempo),11.6,agua,true,pw*.7);
    p.Txt(u+pw*.7,y+111.,TEXT("Frase ")+FString::FromInt(r.Frase+1),11.6,gris,false,pw*.3,2);
    p.Caja(u,sy,pw,ph,tinta);
    Cuadro(p,r.Previo,u,sy,pw,ph);
    p.Hit(u,sy,pw,ph,TEXT("op.fig.voz"));
    p.Txt(gx,y+111.,TEXT("LO QUE SE OYE"),11.7,agua,true,gw);
    const double finalVoz=p.Parrafo(gx,sy,gw,r.Voz,15.,papel,7);
    const double z=FMath::Max(sy+143.,finalVoz+16.);
    p.Caja(gx,z,gw,1.,surco);
    p.Txt(gx,z+19.,TEXT("FUENTE DE LA LECTURA"),11.7,ambar,true,gw);
    p.Parrafo(gx,z+47.,gw,r.Fuente,13.3,gris,5);
    p.Boton(gx,y+468.,gw,39.,Estado==TEXT("Enlace copiado")?TEXT("Enlace copiado"):TEXT("Copiar enlace de la fuente"),TEXT("op.fig.copiar"),false,12.5,ambar);
    p.Caja(u,y+538.,rw,148.,pizarra);p.Caja(u,y+538.,3.,148.,agua);
    p.Txt(u+18.,y+551.,TEXT("CÓMO LEERLA"),12.,agua,true,rw*.43);
    p.Txt(u+rw*.54,y+551.,r.Nombre+TEXT("    /    ")+Dig(r.Numero+1)+TEXT(" de ")+Dig(r.Total),11.6,gris,true,rw*.46-17.,2);
    p.Parrafo(u+18.,y+579.,rw-36.,r.Leyenda,15.5,papel,4);
    if(foto)p.Txt(u+18.,y+657.,TEXT("La foto se abre solo si elegís «Ver foto quirúrgica» dentro de la lectura del caso."),12.,ambar,true,rw-36.);
    const double base=y+728.;
    p.Boton(u,base,49.,49.,TEXT("‹"),TEXT("op.fig.anterior"),false,19.);
    p.Txt(u+54.,base+14.,Dig(Figura+1)+TEXT("  /  ")+Dig(Figuras.Num()),13.2,papel,true,92.,1);
    p.Boton(u+151.,base,49.,49.,TEXT("›"),TEXT("op.fig.siguiente"),false,19.);
    const FString rot=r.Acceso==TEXT("eco")?TEXT("Leer el eco     C"):r.Acceso==TEXT("curva")?TEXT("Leer la curva     C"):r.Acceso==TEXT("estudio")?TEXT("Comparar datos     C"):foto?TEXT("Ver caso y curvas     C"):TEXT("Explorar el caso     C");
    const double anc=FMath::Min(249.,(rw-235.)*.5);
    p.Boton(der-(solo?anc:anc*2.+11.),base,anc,49.,TEXT("Ir a la frase    Enter"),TEXT("op.fig.voz"),solo,13.5);
    if(!solo)p.Boton(der-anc,base,anc,49.,rot,TEXT("op.fig.estudiar"),true,13.5);
}
