#include "AstraOperacionTinta.h"
#include "HAL/PlatformApplicationMisc.h"

using OP=FAstraOperacion;
bool OP::CargarEfectos(const A& a){
    // La narración y las mallas siguen disponibles si faltara este documento opcional.
    const auto raiz=AstraDatos::Leer(TEXT("operacion/efectos.json"));
    double v=0.;
    if(!raiz||!raiz->TryGetNumberField(TEXT("version"),v)||v!=1.||!raiz->HasTypedField<EJson::Array>(TEXT("pasos")))return false;
    const auto& lista=raiz->GetArrayField(TEXT("pasos"));
    if(lista.Num()!=Pasos.Num()-1)return false;
    TMap<FString,FRelacionPaso> verificado;
    for(int32 i=0;i<lista.Num();++i){
        if(!lista[i].IsValid()||lista[i]->Type!=EJson::Object)return false;
        const auto j=lista[i]->AsObject();
        if(!j)return false;
        FRelacionPaso ficha;
        auto lee=[&](const TCHAR* k,FString& z,int32 lim){
            return j->TryGetStringField(k,z)&&!z.IsEmpty()&&z.Len()<=lim&&!z.Contains(TEXT("\n"))&&!z.Contains(TEXT("\r"));
        };
        FString id,voz;
        double orden=0.,frase=-1.;
        if(!lee(TEXT("id"),id,65)||id!=Pasos[i+1].Id||!j->TryGetNumberField(TEXT("orden"),orden)||orden!=i||
           !lee(TEXT("pregunta"),ficha.Pregunta,95)||!lee(TEXT("sitio"),ficha.Sitio,175)||!lee(TEXT("local"),ficha.Local,195)||
           !lee(TEXT("alcance"),ficha.Alcance,195)||!lee(TEXT("pendiente"),ficha.Pendiente,158)||
           !lee(TEXT("destino"),ficha.Destino,65)||id==ficha.Destino||!lee(TEXT("fuente"),ficha.Fuente,180)||
           !lee(TEXT("enlace"),ficha.URL,880)||!ficha.URL.StartsWith(TEXT("https://"))||
           !lee(TEXT("transcripcion"),voz,1800)||!j->TryGetNumberField(TEXT("frase"),frase)||!FMath::IsFinite(frase)||
           frase<0.||frase>=1000.||frase!=int32(frase))return false;
        const int32* k=PorID.Find(ficha.Destino);
        if(!k||*k<=0||!Pasos.IsValidIndex(*k)||!a.Capitulos.IsValidIndex(Pasos[*k].Indice))return false;
        const auto& c=a.Capitulos[Pasos[*k].Indice];
        ficha.Frase=int32(frase);
        if(!c.Inicio.IsValidIndex(ficha.Frase)||!c.Frases.IsValidIndex(ficha.Frase)||c.Frases[ficha.Frase]!=voz)return false;
        verificado.Add(id,MoveTemp(ficha));
    }
    Efectos=MoveTemp(verificado);return true;
}
bool OP::EnLecturaRelacionada()const{
    return !Pila.IsEmpty()&&Pila.Last().VerEfectos;
}
int OP::PracticaDelPaso()const{
    // El resultado del buscador y la escena llaman al mismo experimento.
    FAstraResultadoCardio r;
    r.Comando=TEXT("bypass ")+N().Id;
    return PracticaDe(r);
}
bool OP::OrdenEfectos(A& a,const FString& cmd){
    if(Portada()||Enlace>=0||Lector.Activa())return false;
    const auto* z=Efectos.Find(N().Id);
    if(cmd==TEXT("op.efectos")){
        if(!Panel.IsEmpty()&&!EfectosActivos())return true;
        if(MomentoVuelta>=0.)return true;
        Menu(a,z?TEXT("efectos"):TEXT("detalle"));return true;
    }
    if(!z||!EfectosActivos())return false;
    if(cmd==TEXT("op.probarEfecto")){
        const int numero=PracticaDelPaso();
        if(numero>0)AbrirPractica(a,numero);
        return true;
    }
    if(cmd==TEXT("op.fuenteEfecto")){
        FPlatformApplicationMisc::ClipboardCopy(*z->URL);
        Estado=TEXT("Enlace copiado");return true;
    }
    if(cmd==TEXT("op.relacion")){
        // Solo se navega entre pasos y marcas registrados por el atlas.
        const auto* destino=PorID.Find(z->Destino);
        if(!destino||!Pasos.IsValidIndex(*destino))return true;
        const int32 k=Pasos[*destino].Indice;
        if(!a.Capitulos.IsValidIndex(k)||!a.Capitulos[k].Inicio.IsValidIndex(z->Frase))return true;
        const double t=a.Capitulos[k].Inicio[z->Frase];
        if(EnLecturaRelacionada()&&Pila.Last().Id==z->Destino&&FMath::Abs(Pila.Last().Tiempo-t)<.02){
            const Registro r=Pila.Pop();Restaurar(a,r);return true;
        }
        Pila.Add(Guardar(a));if(Pila.Num()>64)Pila.RemoveAt(0);
        Cambiar(a,z->Destino,t);
        return true;
    }
    return false;
}

// El modelo y la frase que originaron la pregunta conservan su punto de lectura.
void OP::DibujarEfectos(P& p){
    using namespace TintaPuente;
    const auto& n=N();
    const auto& z=Efectos.FindChecked(n.Id);
    const int32 ruta=PorID.FindRef(z.Destino);
    const auto& otro=Pasos[ruta];
    const auto& cap=p.A.Cap();
    const double inicio=PY-.5*PH,fin=inicio+PH;
    const double x=PW+24.,w=An-PW-48.;
    p.Caja(0.,0.,An,inicio,tinta);
    p.Caja(0.,inicio-2.,An,2.,surco);
    p.Txt(23.,12.,TEXT("OPERACIÓN    /    ")+n.Grupo.ToUpper()+TEXT("     ·     EFECTOS DEL PASO"),11.8,agua,true,PW-45.);
    p.Txt(23.,39.,n.Nombre,23.6,papel,true,PW-45.);
    p.Txt(x,12.,TEXT("FRASE   ")+Dig(Frase+1)+TEXT(" DE ")+Dig(cap.Frases.Num())+TEXT("    ·    ")+Tiempo(p.A.Tiempo),11.5,gris,true,w-186.);
    p.Txt(x,44.,z.Pregunta,16.4,papel,true,w);
    p.Boton(x+w-168.,5.,168.,30.,TEXT("Cerrar     E   /   Esc"),TEXT("op.efectos"),false,11.8,agua);
    Modelo(p);
    p.Caja(PW,inicio,An-PW,PH,panel);
    p.Caja(PW,inicio,1.,PH,surco);
    const double paso=(PH-145.)*.25;
    const double base=inicio+15.;
    const double cx=x+14.,txt=x+49.,tamanio=15.25;
    const uint32 tintas[]={gris,agua,azul,ambar};
    const TCHAR* nombres[]={TEXT("REFERENCIA ANATÓMICA"),TEXT("QUÉ CAMBIA EN ESTA ZONA"),TEXT("CON QUÉ SE RELACIONA"),TEXT("QUÉ FALTA COMPROBAR")};
    const FString* parrafos[]={&z.Sitio,&z.Local,&z.Alcance,&z.Pendiente};
    for(int32 i=0;i<4;++i){
        const double y=base+i*paso;
        const auto color=tintas[i];
        if(i!=3)Flecha(p,V2(cx,y+28.),V2(cx,y+paso-8.),0x406678,1.8,7.5);
        Aro(p,cx,y+10.,13.3,color,1.45);
        p.Txt(x,y+1.8,FString::FromInt(i+1),11.65,color,true,28.,1);
        const FString titulo=i==0&&(n.Orden==14||n.Orden>=32)?FString(TEXT("DE DÓNDE PARTIMOS")):FString(nombres[i]);
        p.Txt(txt,y,titulo,11.8,color,true,w-55.);
        p.Parrafo(txt,y+25.,w-55.,*parrafos[i],tamanio,papel,3);
    }
    const double ley=fin-122.;
    p.Linea2(x,ley,x+w,ley,surco,1.3);
    p.Txt(x,ley+13.,z.Fuente,12.25,gris,false,w-182.);
    p.Boton(x+w-172.,ley+8.,172.,32.,Estado.IsEmpty()?TEXT("Copiar fuente"):Estado,TEXT("op.fuenteEfecto"),false,11.25,azul);
    CajaActiva(p,x,ley+51.,w,56.,TEXT("op.relacion"),agua,true);
    p.Txt(x+18.,ley+57.,TEXT("SEGUIR LA RELACIÓN    /    FRASE ")+Dig(z.Frase+1),10.3,agua,true,w-180.);
    p.Txt(x+18.,ley+78.,otro.Nombre,15.3,papel,true,w-152.);
    p.Txt(x+w-115.,ley+68.,TEXT("Enter   ›"),13.15,agua,true,93.,2);
    p.Caja(0.,fin,An,Al-fin,tinta);
    p.Caja(0.,fin,An,1.,surco);
    p.Txt(24.,fin+14.,TEXT("EN LA ESCENA"),11.75,gris,true,169.);
    const FString pausa=Manual?TEXT("Exploración detenida. Podés girar o ampliar la estructura sin cambiar la lectura."):cap.Frases[Frase];
    p.Parrafo(195.,fin+11.,An-224.,pausa,14.75,papel,2);
    p.Txt(24.,fin+67.,TEXT("El salto conserva este instante. Volvé con Esc para contrastar lo que observaste."),12.9,gris,false,An-48.);
    const double cada=(An-88.)/5.;
    const TCHAR* titulos[]={TEXT("Volver al paso    E"),TEXT("Ficha completa"),TEXT("Anatomía    F3"),TEXT("Fisiología    F2"),TEXT("Fuentes del paso")};
    const TCHAR* mandos[]={TEXT("op.efectos"),TEXT("op.detalle"),TEXT("op.anatomia"),TEXT("op.fisio"),TEXT("op.fuentes")};
    const int practica=PracticaDelPaso();
    const bool caso=HabilitaCaso();
    if(caso){
        titulos[4]=EsEco()?TEXT("Leer ecografía    C"):GrupoEstudio()?TEXT("Leer datos    C"):TEXT("Explorar caso    C");
        mandos[4]=TEXT("op.estudio.abrir");
    }else if(practica>0){
        titulos[4]=TEXT("Probar el efecto    F8");
        mandos[4]=TEXT("op.probarEfecto");
    }else if(n.Orden==0||Es(TEXT("vigilancia"))){
        titulos[4]=TEXT("Conexiones    F5");mandos[4]=TEXT("op.red");
    }
    for(int32 i=0;i<5;++i)p.Boton(24.+i*(cada+10.),Al-61.,cada,43.,titulos[i],mandos[i],i==0,12.3,i==4&&(caso||practica>0)?azul:agua);
}

