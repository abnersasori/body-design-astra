#include "AstraEnParalelo.h"
#include "AstraViajeOxigeno.h"
#include "AstraRed.h"
#include "AstraCalculoParalelo.h"

namespace AstraRelojParalelo {
struct FAcceso {
    const TCHAR* Nombre;
    int O2,Bio,Nivel;
};
static const FAcceso* Entrada(const FString& s){
    static constexpr FAcceso lista[]={
        {TEXT("proteinas en accion"),0,118,-1},{TEXT("atp sintasa"),0,118,-1},
        {TEXT("turbina"),0,118,-1},{TEXT("rotacion"),0,123,-1},{TEXT("motor molecular"),0,123,-1},
        {TEXT("gradiente de protones"),0,92,-1},{TEXT("sintesis de proteinas"),0,109,-1},
        {TEXT("fabricar la turbina"),0,109,-1},{TEXT("mitocondria 3d"),0,76,-1},
        {TEXT("respiracion celular"),0,9,-1},{TEXT("glucolisis 3d"),0,9,-1},
        {TEXT("krebs 3d"),0,44,-1},{TEXT("ciclo de krebs 3d"),0,44,-1},
        {TEXT("cadena respiratoria"),0,75,-1},{TEXT("contraccion 3d"),0,146,-1},
        {TEXT("miosina 3d"),0,153,-1},{TEXT("pulmon a musculo"),1,0,-1},
        {TEXT("alveolo 3d"),17,0,2},{TEXT("surfactante 3d"),18,0,3},
        {TEXT("tabique alveolar"),21,0,3},{TEXT("reynolds"),13,0,3},{TEXT("peclet"),16,0,3},
        {TEXT("hemoglobina 3d"),31,0,-1},{TEXT("latido 3d"),54,0,3},
        {TEXT("flujo coronario"),63,0,3},{TEXT("sangre y oxigeno"),51,0,3},
        {TEXT("7e21"),72,0,4},{TEXT("bomba sodio potasio"),72,0,4},
        {TEXT("7uv0"),87,0,4},{TEXT("yoduro"),87,0,4},{TEXT("3g04"),89,0,4},{TEXT("m22"),89,0,4},
        {TEXT("7yni"),102,0,4},{TEXT("sglt1"),102,0,4},{TEXT("6baa"),112,0,4},
        {TEXT("glibenclamida"),112,0,4},{TEXT("katp"),109,0,4},
        {TEXT("1n45"),117,0,4},{TEXT("hemo oxigenasa"),117,0,4},
        {TEXT("3n9y"),153,0,4},{TEXT("cyp11a1"),153,0,4},{TEXT("1v7h"),165,0,4},
        {TEXT("colageno 3d"),165,0,4},{TEXT("1a6m"),170,0,4},{TEXT("mioglobina 3d"),170,0,4},
        {TEXT("6jxh"),0,138,3},{TEXT("5ylu"),0,141,3},{TEXT("vonoprazan"),0,141,3},
        {TEXT("bomba gastrica 3d"),0,136,3},{TEXT("impedancia 3d"),0,144,3},{TEXT("sonda esofagica"),0,144,3}
    };
    for(const auto& q:lista)if(s==q.Nombre)return &q;return nullptr;
}
static bool LeerTiempo(const FString& s,double& t){
    FString m,se;
    if(!s.Split(TEXT(":"),&m,&se)||!m.Len()||m.Len()>3||se.Len()!=2)return false;
    auto cifras=[](const FString& numero){for(TCHAR q:numero)if(q<TCHAR('0')||q>TCHAR('9'))return false;return true;};
    if(!cifras(m)||!cifras(se)||FCString::Atoi(*se)>=60)return false;
    t=FCString::Atoi(*m)*60.+FCString::Atoi(*se);return true;
}

// El recorrido largo mantiene los cortes originales en unidades de 1/24 s.
// Una consulta a la edición integral puede entrar en una clase, un capítulo
// del documental o en el segundo exacto de una de las presentaciones.
static bool Resolver(FString orden,FString& curso,FString& referencia,double& t){
    if(!orden.RemoveFromStart(TEXT("integral ")))return false;
    orden.TrimStartAndEndInline();
    FString h,ms;
    if(!orden.Split(TEXT(":"),&h,&ms)||h.IsEmpty()||h.Len()>2||!LeerTiempo(ms,t)||t>=3600.)return false;
    for(TCHAR q:h)if(q<TCHAR('0')||q>TCHAR('9'))return false;
    t+=3600.*FCString::Atoi(*h);
    const int fotograma=FMath::RoundToInt(t*24.);
    auto tabla=AstraDatos::Leer(TEXT("origenes/edicion_integral.json"));
    if(!tabla||!tabla->HasField(TEXT("tomas")))return false;
    for(auto& x:tabla->GetArrayField(TEXT("tomas"))){
        auto z=x->AsObject();
        if(!z||!z->HasField(TEXT("i"))||!z->HasField(TEXT("f")))return false;
        const int desde=z->GetIntegerField(TEXT("i"));
        if(fotograma<desde||fotograma>=z->GetIntegerField(TEXT("f")))continue;
        curso=AstraDatos::Cadena(z,TEXT("curso"));
        t=double(fotograma-desde)/24.;
        if(z->HasField(TEXT("origen")))t+=z->GetNumberField(TEXT("origen"))/24.;
        if(z->HasField(TEXT("minimo")))t=FMath::Max(t,z->GetNumberField(TEXT("minimo")));
        referencia=AstraDatos::Cadena(z,TEXT("ficha"));
        if(!referencia.Len())return curso==TEXT("criomapa")||curso==TEXT("alveolar")||curso==TEXT("senales")||curso==TEXT("destinos")||curso==TEXT("paralelos")||curso==TEXT("circuitos")||curso==TEXT("diagnostico")||curso==TEXT("torax");
        if(z->HasField(TEXT("tiempos"))){
            int i=1;
            for(auto& sec:z->GetArrayField(TEXT("tiempos"))){
                if(sec->AsNumber()<=t+.00001)++i;else break;
            }
            referencia+=TEXT("@")+FString::FromInt(i);
        }
        return true;
    }
    return false;
}
}
bool AstraParalelos::EsNombre(const FString& k){
    if(AstraRelojParalelo::Entrada(k))return true;
    if(k==TEXT("crio bomba")||k==TEXT("mapa 7e1z")||k==TEXT("mapa 7e21")||k==TEXT("mapa 7e20")||k==TEXT("bolsillo atp"))return true;
    if(k==TEXT("enac")||k==TEXT("bomba alveolar")||k==TEXT("maquinaria alveolar")||k==TEXT("canal alveolar"))return true;
    if(k==TEXT("sistemas en paralelo")||k==TEXT("endoscopia")||k==TEXT("interior del torax")||k==TEXT("pbr")||k==TEXT("proteinas en accion"))return true;
    for(auto s:{TEXT("criomapa"),TEXT("alveolar"),TEXT("paralelos"),TEXT("dependencias"),TEXT("circuitos"),TEXT("destinos"),TEXT("diagnostico"),TEXT("torax"),TEXT("senales"),TEXT("señales"),TEXT("integral")})
        if(k==s||k.StartsWith(FString(s)+TEXT(" ")))return true;
    return false;
}
bool AstraParalelos::Abrir(FAstraAtlas& a,const FString& orden){
    if(!a.Vista||!EsNombre(orden))return false;
    FString clave=orden,referencia;
    clave.ReplaceInline(TEXT("señales"),TEXT("senales"));
    const int sonda=clave==TEXT("mapa 7e1z")?0:clave==TEXT("mapa 7e21")||clave==TEXT("crio bomba")?1:
                    clave==TEXT("mapa 7e20")?2:clave==TEXT("bolsillo atp")?3:-1;
    if(sonda>=0)clave=TEXT("alveolar ")+FString::FromInt(sonda==0?34:sonda==1?36:sonda==2?40:37);
    if(clave==TEXT("maquinaria alveolar"))clave=TEXT("alveolar");
    if(clave==TEXT("enac")||clave==TEXT("canal alveolar"))clave=TEXT("alveolar 24");
    if(clave==TEXT("bomba alveolar"))clave=TEXT("alveolar 33");
    if(clave==TEXT("endoscopia"))clave=TEXT("diagnostico");
    if(clave==TEXT("pbr")||clave==TEXT("interior del torax"))clave=TEXT("torax");
    const auto* acceso=AstraRelojParalelo::Entrada(clave);
    if(acceso)clave=TEXT("destinos");
    bool consulta=clave==TEXT("integral")||clave.StartsWith(TEXT("integral "));
    double t=0.;
    bool buscaMal=false;
    if(consulta){
        if(clave==TEXT("integral"))clave=TEXT("integral 00:00:00");
        if(!AstraRelojParalelo::Resolver(clave,clave,referencia,t)){
            buscaMal=true;clave=TEXT("paralelos");
        }else if(referencia.Len()){
            AstraPerspectiva::Cerrar(a);
            return FAstraCaminos::Abrir(a,referencia);
        }
    }
    const int modalidad=clave.StartsWith(TEXT("circuitos"))||clave.StartsWith(TEXT("dependencias "))?1:clave.StartsWith(TEXT("destinos"))?2:
        clave.StartsWith(TEXT("diagnostico"))?3:clave.StartsWith(TEXT("torax"))?4:clave.StartsWith(TEXT("senales"))?5:clave.StartsWith(TEXT("alveolar"))?6:clave.StartsWith(TEXT("criomapa"))?7:0;
    auto& v=*a.Vista;
    if(!v.Paralelos||v.Paralelos->Curso!=modalidad){
        auto nuevo=MakeShared<FAstraParalelo>();nuevo->Curso=modalidad;
        if(!nuevo->Cargar(a)){
            a.Estado=TEXT("No se pudo leer la presentación. Revisá los datos locales de Anatomy Astra.");
            if(v.Paralelos)v.Paralelos->Aviso=a.Estado;
            return false;
        }
        v.Paralelos=nuevo;v.Comparando=true;v.Avanza=v.Reproduce=false;
    }
    auto& d=*v.Paralelos;
    FString comando,valor;
    bool objetivo=!consulta&&clave!=TEXT("sistemas en paralelo")&&clave.Split(TEXT(" "),&comando,&valor);
    bool mapa=clave.StartsWith(TEXT("dependencias"));
    bool valida=!buscaMal;
    if(acceso){
        const int i=d.Fichas.IndexOfByPredicate([&](auto& f){
            return f->GetIntegerField(TEXT("pasoO2"))==acceso->O2&&f->GetIntegerField(TEXT("pasoBio"))==acceso->Bio;
        });
        valida=i!=INDEX_NONE;
        if(valida){
            double inicio=v.Relato->Inicio[i],fin=v.Relato->Inicio.IsValidIndex(i+1)?v.Relato->Inicio[i+1]:v.Relato->Total;
            t=inicio+(fin-inicio)*(acceso->Nivel<0?.0002:acceso->Nivel==4?.76:.57);
        }
        objetivo=acceso->Nivel>=0;
    }else if(objetivo){
        valor.TrimStartAndEndInline();
        if(modalidad>=6&&valor.StartsWith(TEXT("capitulo "))){
            const FString s=valor.Mid(9);
            const int k=s.Len()==1?FCString::Atoi(*s)-1:-1;
            valida=d.Bloques.IsValidIndex(k);
            if(valida)t=v.Relato->Inicio[d.Bloques[k]->GetIntegerField(TEXT("desde"))]+.002;
        }else if(modalidad>=6&&!valor.Contains(TEXT(":"))){
            bool cifras=valor.Len()>0&&valor.Len()<=3;
            for(TCHAR n:valor)if(n<TCHAR('0')||n>TCHAR('9'))cifras=false;
            const int pos=cifras?FCString::Atoi(*valor)-1:-1;
            valida=d.Fichas.IsValidIndex(pos)&&v.Relato->Inicio.IsValidIndex(pos);
            if(valida)t=v.Relato->Inicio[pos]+.002;
            objetivo=modalidad==7||orden.StartsWith(TEXT("alveolar "));
        }else if(modalidad==5&&valor.Len()==4&&!valor.Contains(TEXT(":"))){
            valor.ToUpperInline();
            const int idx=d.Fichas.IndexOfByPredicate([&](auto& f){return AstraDatos::Cadena(f,TEXT("clavePDB"))==valor;});
            valida=idx!=INDEX_NONE;
            if(valida)t=v.Relato->Inicio[idx]+.001;
            objetivo=false;
        }else if(modalidad==1&&valor.StartsWith(TEXT("c"))){
            valor.ToUpperInline();
            const int i=d.Fichas.IndexOfByPredicate([&](auto& f){return AstraDatos::Cadena(f,TEXT("conexion"))==valor;});
            valida=i!=INDEX_NONE;
            if(valida)t=v.Relato->Inicio[i]+.001;
        }else if(modalidad==2&&valor.Len()>1&&valor.Len()<=4&&(valor[0]==TCHAR('o')||valor[0]==TCHAR('b'))){
            FString indice=valor.RightChop(1);
            bool cif=true;
            for(TCHAR n:indice)if(n<TCHAR('0')||n>TCHAR('9'))cif=false;
            const int paso=cif?FCString::Atoi(*indice):0;
            const auto campo=valor[0]==TCHAR('o')?TEXT("pasoO2"):TEXT("pasoBio");
            int i=d.Fichas.IndexOfByPredicate([&](auto& f){return f->GetIntegerField(campo)==paso;});
            valida=paso>0&&i!=INDEX_NONE;
            if(valida)t=v.Relato->Inicio[i]+.001;
        }else valida=AstraRelojParalelo::LeerTiempo(valor,t);
    }
    if(sonda>=0)objetivo=true;
    valida=valida&&t>=0.&&t<v.Relato->Total;
    d.Saltar(a,valida?t:0.,valida&&!objetivo&&!mapa&&!consulta);
    if(!valida){
        d.Aviso=consulta?TEXT("Usá el tiempo de la edición integral. Ejemplo, integral 01:30:00."):
            modalidad==7?TEXT("Escribí criomapa seguido del paso del 1 al 39, o del minuto y segundo. Por ejemplo, criomapa 18."):
            modalidad==6?TEXT("Usá un paso de 1 a 68 o minutos y segundos. Por ejemplo, alveolar 49."):
            modalidad==1?TEXT("Usá un código entre C001 y C177, o los minutos y segundos de esta presentación."):
            TEXT("Usá minutos y segundos de esta presentación. Ejemplo, ")+d.OrdenCurso()+TEXT(" 02:53.");
        d.CambiarPanel(a,1);
    }else if(mapa)d.CambiarPanel(a,3);
    else if(sonda>=0){
        d.Colocar(a,.0);
        if(!d.Viaje)return false;
        d.Viaje->Orden(a,d,TEXT("ver.ox.bomba.abrir"),.0);
        d.Viaje->Orden(a,d,TEXT("ver.ox.bomba.estado.")+FString::FromInt(sonda),.0);
        d.Colocar(a,.0);
    }else if(acceso&&acceso->Nivel>=0){
        d.Colocar(a,.0);
        if(d.Viaje){
            d.Viaje->Orden(a,d,TEXT("ver.ox.nivel.")+FString::FromInt(acceso->Nivel),.0);
            d.Viaje->Comparar=orden==TEXT("5ylu")||orden==TEXT("vonoprazan");
            d.Colocar(a,.0);
        }
    }
    return true;
}
