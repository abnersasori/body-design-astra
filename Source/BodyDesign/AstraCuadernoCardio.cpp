#include "AstraEstudioCorazon.h"
#include "AstraPantalla.h"

using CCuaderno=FAstraEstudioCorazon;
namespace CardioCuaderno {
static const TCHAR* Grupos[]={TEXT("Anatomía"),TEXT("Funcionamiento"),TEXT("Diagnóstico"),TEXT("Patologías"),TEXT("Farmacología")};
static FString BotonDeNodo(int o){return TEXT("ver.cor.ir.")+FString::FromInt(o);}
static FString Lugar(FString u){
    u.RemoveFromStart(TEXT("https://"));u.RemoveFromStart(TEXT("www."));
    int32 i;if(u.FindChar(TCHAR('/'),i))u=u.Left(i);
    if(u.Contains(TEXT("openstax")))return TEXT("OpenStax");
    if(u.Contains(TEXT("rcsb")))return TEXT("Protein Data Bank");
    if(u.Contains(TEXT("pubmed")))return TEXT("PubMed");
    if(u.Contains(TEXT("pmc.ncbi")))return TEXT("PubMed Central");
    if(u.Contains(TEXT("zenodo")))return TEXT("Zenodo");
    if(u.Contains(TEXT("physionet")))return TEXT("PhysioNet");
    if(u.Contains(TEXT("ncbi")))return TEXT("NCBI Bookshelf");
    if(u.Contains(TEXT("perlego")))return TEXT("Perlego");
    if(u==TEXT("doi.org"))return TEXT("Artículo   /   DOI");
    return u;
}
}
void CCuaderno::Cuaderno(P& p,D& d){
    using namespace CardioCuaderno;
    const double w=FMath::Min(1290.,p.W-146.),h=FMath::Min(849.,p.H-86.);
    const double l=(p.W-w)*.5,t=(p.H-h)*.5;
    p.Caja(0.,0.,p.W,p.H,0x030910,.82f);
    p.Hit(0.,0.,p.W,p.H,TEXT("ver.cor.cerrar"));
    p.Caja(l,t,w,h,0x0A1825);p.Hit(l,t,w,h,TEXT("ver.cor.ignorar"));
    p.Caja(l,t,w,3.,P::Menta);
    const auto& n=N();
    const double x=l+35.,y=t+99.,an=w-70.;
    FString subtitulo=Hoja==1?TEXT("Índice de cardiología"):Hoja==2?TEXT("Lectura guiada"):Hoja==3?TEXT("Estudios y referencias"):Hoja==4?TEXT("Consulta del atlas"):TEXT("Relaciones de esta vista");
    p.Txt(x,t+16.,TEXT("ANATOMY    /    ASTRA       ·       CORAZÓN"),10.6,P::Menta,true,471.);
    p.Txt(x,t+39.,subtitulo,20.,P::Blanco,true,w*.6);
    p.Boton(l+w-229.,t+24.,193.,42.,TEXT("Volver al modelo   Esc"),TEXT("ver.cor.cerrar"),false,12.);
    p.Caja(x,t+85.,an,1.,P::Linea);
    if(Hoja==4){Consultas(p,x,y,an,h-129.);return;}
    if(Hoja==1||Hoja==3){
        const bool indice=Hoja==1;
        int num=indice?Lista.Num():n.Fuentes.Num();
        if(indice){
            for(int i=-1;i<5;i++)p.Boton(x+(i+1)*an/6.,y+5.,an/6.-6.,38.,i<0?TEXT("Clase completa"):Grupos[i],TEXT("ver.cor.grupo.")+FString::FromInt(i),i==Grupo,12.);
        }else{
            p.Txt(x,y+6.,n.Titulo,16.,P::Blanco,true,an-296.);
            p.Boton(x+an-248.,y,248.,39.,Copia?TEXT("Copiado"):TEXT("Copiar ficha y fuentes"),TEXT("ver.cor.copiar"),Copia,12.1);
        }
        for(int j=0;j<10&&j+Salto<num;j++){
            const int i=j+Salto;
            double top=y+62.+j*54.;
            if(indice){
                const auto& q=Nodos[Lista[i]];
                const bool actual=q.Orden==Actual;
                p.Caja(x,top,an,50.,actual?0x163B45:j%2?0x0F1F2E:0x122536);
                p.Caja(x,top,3.,50.,actual?P::Menta:P::Linea);
                p.Txt(x+20.,top+13.,FString::Printf(TEXT("%03d"),q.Orden+1),12.4,actual?P::Menta:P::Tenue,true);
                p.Txt(x+82.,top+12.,q.Titulo,13.5,actual?P::Menta:P::Blanco,true,an*.325);
                p.Txt(x+an*.412,top+13.,q.Pregunta,12.6,P::Gris,false,an*.531);
                p.Txt(x+an-39.,top+9.,TEXT("›"),18.,P::Menta,true);
                p.Hit(x,top,an,50.,BotonDeNodo(q.Orden));
            }else{
                p.Caja(x,top,an,49.,j%2?0x0F1F2E:0x122536);
                p.Txt(x+15.,top+13.,Lugar(n.Fuentes[i]),12.,P::Menta,true,an*.16);
                p.Txt(x+an*.186,top+13.,n.Fuentes[i],12.3,P::Blanco,false,an*.701);
                p.Boton(x+an-110.,top+5.,99.,38.,TEXT("Copiar"),TEXT("ver.cor.url.")+FString::FromInt(i),false,11.7);
            }
        }
        const double bottom=t+h-73.;
        if(num>10){
            if(Salto)p.Boton(x,bottom,136.,38.,TEXT("‹   Anteriores"),TEXT("ver.cor.pag-"),false,12.);
            if(Salto+10<num)p.Boton(x+an-146.,bottom,146.,38.,TEXT("Siguientes   ›"),TEXT("ver.cor.pag+"),false,12.);
        }
        p.Txt(x+155.,bottom+7.,FString::Printf(TEXT("%d a %d de %d     ·     %s"),num>0?Salto+1:0,FMath::Min(num,Salto+10),num,
            indice?TEXT("Elegí una pregunta para situarte en el modelo."):TEXT("Copiá un enlace para consultarlo cuando quieras.")),12.3,P::Gris,false,an-310.,1);
        return;
    }
    const double col=an*.555;
    p.Txt(x,y+12.,n.Titulo,21.,P::Menta,true,col-37.);
    double ty=p.Parrafo(x,y+69.,col-38.,n.Pregunta,17.,P::Blanco,3,false,true)+20.;
    ty=p.Parrafo(x,ty,col-38.,n.Detalle,14.3,P::Blanco,10)+25.;
    p.Caja(x,ty,col-38.,1.,P::Linea);
    p.Txt(x,ty+17.,TEXT("ALCANCE DE LO QUE VES"),10.6,P::Oro,true,col-38.);
    p.Parrafo(x,ty+45.,col-38.,n.Limite,13.4,P::Gris,6);
    p.Boton(x,t+h-76.,217.,42.,FString::Printf(TEXT("Fuentes   ·   %d"),n.Fuentes.Num()),TEXT("ver.cor.fuentes"),false,12.3,P::Menta);
    p.Boton(x+226.,t+h-76.,207.,42.,Copia?TEXT("Ficha copiada"):TEXT("Copiar ficha"),TEXT("ver.cor.copiar"),Copia,12.);
    double b=x+col+23.,u=an-col-24.;
    p.Caja(b-26.,y+7.,1.,h-146.,P::Linea);
    p.Txt(b,y+14.,TEXT("DESDE ESTA MISMA ESTRUCTURA"),11.,P::Menta,true,u);
    int j=0;
    for(auto& k:n.Relaciones){
        if(!Indice.Contains(k)||j>=6)continue;
        const auto& otra=Nodos[Indice.FindRef(k)];
        p.Caja(b,y+57.+j*89.,u,80.,P::Tarjeta);
        p.Caja(b,y+57.+j*89.,3.,80.,P::Menta);
        p.Txt(b+17.,y+66.+j*89.,Grupos[otra.Grupo],11.,P::Menta,true,u-55.);
        p.Txt(b+17.,y+92.+j*89.,otra.Titulo,14.1,P::Blanco,true,u-64.);
        p.Txt(b+u-37.,y+77.+j*89.,TEXT("›"),19.,P::Menta,true);
        p.Hit(b,y+57.+j*89.,u,80.,BotonDeNodo(otra.Orden));j++;
    }
    if(n.Id==TEXT("filtro")||n.Id==TEXT("contacto")||n.Id==TEXT("viscosidad")||n.Id==TEXT("gasto")){
        p.Txt(b,t+h-126.,TEXT("BASE FISICOQUÍMICA"),10.8,P::Oro,true,u);
        p.Boton(b,t+h-85.,u,45.,n.Id==TEXT("filtro")?TEXT("Gradiente electroquímico y Nernst"):n.Id==TEXT("contacto")?TEXT("Geometría de unión y afinidad"):n.Id==TEXT("gasto")?TEXT("Presión, caudal y concentración"):TEXT("Resistencia y viscosidad aparente"),TEXT("ver.cor.base"),false,12.5,P::Oro);
    }else p.Txt(b,t+h-66.,TEXT("Comando    ·    corazon ")+n.Id,12.,P::Gris,false,u);
    if(Hoja==6){
        p.Caja(x,y,col-20.,h-219.,0x0A1825);
        p.Txt(x,y+15.,TEXT("FÍSICA Y QUÍMICA"),11.2,P::Oro,true,col-55.);
        const bool ca=n.Id==TEXT("filtro"),lig=n.Id==TEXT("contacto"),flu=n.Id==TEXT("gasto");
        p.Txt(x,y+63.,ca?TEXT("E = (RT / 2F) ln (a exterior / a interior)"):lig?TEXT("Kd = [P] [L] / [PL]"):flu?TEXT("Aporte = gasto × contenido arterial de O₂"):TEXT("Q = ΔP / R"),20.5,P::Blanco,true,col-61.);
        ty=p.Parrafo(x,y+139.,col-47.,ca?TEXT("El calcio lleva dos cargas positivas. Moverlo de un lado al otro cambia tanto la energía química como la eléctrica. En equilibrio, el cambio total por mol es cero. De ahí surge el factor dos en el denominador. A 37 °C, multiplicar por diez la razón de actividades aumenta el potencial de equilibrio en unos 31 milivoltios."):
        lig?TEXT("En el modelo reversible más sencillo, una proteína libre P y un ligando libre L forman un complejo PL. En equilibrio, una Kd menor indica mayor afinidad. La geometría, la distribución de carga y el agua del entorno contribuyen a la unión. Una forma que encaja en una figura no basta para medir la afinidad."):
        flu?TEXT("El gasto cardíaco es un volumen por minuto. El contenido arterial indica cuánto oxígeno transporta cada volumen de sangre. Al multiplicarlos obtenés oxígeno ofrecido por minuto. Si el gasto está en litros y el contenido en mililitros por decilitro, convertí cada litro en diez decilitros."):
        TEXT("Una diferencia de presión impulsa el flujo. Si la resistencia aumenta con la misma presión, pasa menos volumen por segundo. El hematocrito modifica la viscosidad aparente. La sangre es una suspensión de células y su comportamiento depende también del diámetro y de la velocidad de deformación."),15.,P::Blanco,11)+23.;
        p.Parrafo(x,ty,col-49.,ca?TEXT("El voltaje de equilibrio no indica si la compuerta está abierta. Volvé al filtro y cambiá el calcio exterior."):
            lig?TEXT("En las plaquetas, muchas uniones simultáneas y los cambios de conformación de la integrina modifican la estabilidad del agregado."):
            flu?TEXT("El aporte tampoco indica cuánto consume el tejido. Para estimar consumo se necesita también el contenido de la sangre venosa."):
            TEXT("Este ejemplo aísla la viscosidad. El riesgo de trombosis requiere más información."),14.,P::Gris,6);
    }
}



void CCuaderno::Consultas(P& p,double x,double y,double w,double h){
    const double ancho=w-278.;
    const bool curso=Busqueda.Ocupada();
    const auto& rs=Busqueda.Resultados;
    p.Caja(x,y+7.,ancho,69.,0x132C3D);p.Caja(x,y+75.,ancho,2.,P::Menta);
    if(Entrada.IsEmpty())p.Txt(x+17.,y+27.,TEXT("Escribí lo que querés entender. Podés pegar una pregunta con Ctrl + V."),14.,P::Gris,false,ancho-35.);
    else p.Parrafo(x+17.,y+16.,ancho-35.,Entrada+TEXT("  |"),14.1,P::Blanco,2);
    p.Boton(x+ancho+12.,y+8.,257.,36.,curso?TEXT("Detener la consulta"):TEXT("Buscar   Enter"),curso?TEXT("ver.cor.detener"):TEXT("ver.cor.consulta"),true,12.5);
    p.Boton(x+ancho+12.,y+49.,123.,31.,TEXT("Borrar"),TEXT("ver.cor.borrar"),false,11.1);
    p.Boton(x+ancho+140.,y+49.,129.,31.,TEXT("Usar ejemplo"),TEXT("ver.cor.pregunta"),false,11.1);
    p.Boton(x,y+99.,189.,38.,TEXT("Estudiar"),TEXT("ver.cor.estudiar"),!Preflight,12.);
    p.Boton(x+197.,y+99.,263.,38.,TEXT("Revisar antes de añadir"),TEXT("ver.cor.ampliar"),Preflight,12.);
    p.Txt(x+483.,y+107.,Preflight?TEXT("Revisá las vistas que ya explican el mecanismo antes de crear otra."):TEXT("Buscá por significado dentro del atlas. Los datos se procesan en este equipo."),12.1,P::Gris,false,w-500.);
    double t=y+165.;
    if(curso){p.Txt(x,t,TEXT("Consultando el índice local y sus conexiones…"),16.,P::Menta,true,w);return;}
    if(!Mensaje.IsEmpty()){p.Parrafo(x,t,w,Mensaje,14.,P::Oro,4);return;}
    if(rs.IsEmpty()){
        const bool nueva=Busqueda.PreguntaActual.IsEmpty();
        p.Txt(x,t+8.,nueva?TEXT("Una pregunta para empezar"):TEXT("Sin coincidencias suficientes"),16.,P::Blanco,true,w);
        p.Parrafo(x,t+68.,w-75.,nueva?N().Pregunta:Busqueda.Aviso,16.,P::Menta,4);
        p.Parrafo(x,t+180.,w-.15*w,TEXT("Los resultados permiten volver al modelo, consultar su fuente y recorrer sus relaciones. Una coincidencia de contenido debe revisarse antes de asumir que dos funciones son idénticas."),14.6,P::Gris,4);return;
    }
    p.Parrafo(x,t,w,Busqueda.Aviso.IsEmpty()?TEXT("Abrí el resultado para inspeccionar la estructura y sus fuentes."):Busqueda.Aviso,13.,P::Oro,2);
    t+=56.;
    const double col=w*.43;
    for(int i=0;i<FMath::Min(rs.Num(),6);i++){
        const auto& r=rs[i];double ty=t+i*70.;
        p.Caja(x,ty,col-25.,64.,i==Resultado?0x183C4B:P::Tarjeta);
        p.Caja(x,ty,4.,64.,i==Resultado?P::Menta:P::Linea);
        p.Txt(x+18.,ty+9.,r.Titulo,13.5,P::Blanco,true,col-60.);
        p.Txt(x+18.,ty+35.,r.Comando,11.1,P::Menta,false,col-60.);
        p.Hit(x,ty,col-25.,64.,TEXT("ver.cor.res.")+FString::FromInt(i));
    }
    if(rs.IsValidIndex(Resultado)){
        const auto& r=rs[Resultado];
        const double u=x+col+14.,an=w-col-20.;
        p.Txt(u,t+6.,r.Titulo,18.,P::Menta,true,an);
        const double momento=InicioDeFrase(r);
        double z=t+51.;
        if(momento>=0.){
            const int seg=FMath::FloorToInt(momento);
            p.Txt(u,z,FString::Printf(TEXT("EN LA CLASE     %02d:%02d:%02d    ·    FRASE %d"),seg/3600,(seg/60)%60,seg%60,r.FraseLocal+1),11.,P::Oro,true,an);
            z=p.Parrafo(u,z+25.,an,r.TextoRelato,15.,P::Blanco,3)+18.;
        }
        const bool conPie=r.Origen==TEXT("bypass")&&!r.LeyendaOperacion.IsEmpty();
        if(conPie){
            p.Txt(u,z,TEXT("LECTURA DE LA FIGURA"),11.,P::Oro,true,an);
            z=p.Parrafo(u,z+23.,an,r.LeyendaOperacion,14.,P::Blanco,6)+17.;
        }else z=p.Parrafo(u,z,an,r.Texto,14.,momento>=0.?P::Gris:P::Blanco,momento>=0.?3:6)+16.;
        if(z+82.<y+h-73.)z=p.Parrafo(u,z,an,r.Detalle,13.3,P::Gris,momento>=0.?3:6)+18.;
        if(z+74.<y+h-68.)p.Parrafo(u,z,an,r.Limite,12.2,P::Oro,3);
        p.Boton(u,y+h-51.,235.,43.,conPie?TEXT("Lectura y modelo    ›"):TEXT("Abrir en el modelo    ›"),TEXT("ver.cor.destino"),true,12.5);
        if(momento>=0.)p.Boton(u+247.,y+h-51.,FMath::Min(an-249.,238.),43.,TEXT("Escuchar desde aquí"),TEXT("ver.cor.escuchar"),false,12.);
        else p.Txt(u+254.,y+h-40.,FString::Printf(TEXT("%d conexiones   ·   %d fuentes"),r.Relaciones.Num(),r.Fuentes.Num()),12.,P::Gris,false,an-259.);
    }
}
