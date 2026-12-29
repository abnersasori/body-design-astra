#include "AstraPanelParalelo.h"
#include "AstraEscalas.h"
#include "AstraCineTorax.h"
#include "AstraDetalleO2.h"
#include "AstraViajeOxigeno.h"
#include "AstraEstudioOptico.h"
#include "AstraCalculoParalelo.h"
#include "AstraPlanoParalelo.h"

void FAstraParalelo::PintarEspacio(FAstraPintor& p){
    using namespace AstraLienzoParalelo;
    bool video=p.A.Grabador.IsValid()&&!(Viaje&&Viaje->Revision);
    const double l=Corte(p.W),tope=134.,base=p.H-194.;
    p.Hit(17.,tope,l-28.,base-tope,TEXT("ver.par.girar"));
    const bool varios=Texto(TEXT("zona")).Contains(TEXT("+"));
    const auto tot=Fichas[N]->GetArrayField(TEXT("dibujos")).Num();
    p.Caja(23.,tope+5.,l-45.,40.,Base,.84f);
    p.Caja(23.,tope+5.,3.,40.,Menta);
    p.Txt(39.,tope+13.,Viaje?Viaje->Titulo:Curso==3?Texto(TEXT("sistema")):varios?TEXT("Circulación compartida"):Texto(TEXT("principal")),16.,Blanco,true,l-312.);
    p.Txt(l-245.,tope+17.,Viaje?Viaje->Escala:Curso==3?TEXT("TC    /    s0667"):varios?FString::FromInt(tot)+TEXT(" REGIONES   /   ATLAS 3D"):TEXT("ANATOMÍA    /    ATLAS 3D"),11.8,Menta,true,205.,2);
    if(Curso>=6&&Viaje&&Viaje->Actual==8){
        Viaje->LaminaAlveolo(p,23.,tope+51.,l-45.,base-tope-99.);
        p.Caja(19.,base-48.,l-34.,48.,Base);
        p.Txt(33.,base-33.,Viaje->Fuente,12.,Texto2,true,l-298.);
        if(!video)p.Boton(l-245.,base-41.,216.,35.,TEXT("Ver la célula"),TEXT("ver.ox.nivel.5"),false,12.4,Menta);
        else p.Txt(l-245.,base-33.,Texto(TEXT("pelicula")),12.,Menta,true,205.,2);
        return;
    }
    if(ConRotulos&&Focal>0.){
        struct FMarca {FVector2D Lugar;int Indice;};
        TArray<FMarca> marcas;
        for(int i=0;i<Puntos.Num();i++){
            const FVector q=Puntos[i].Centro-Pos;
            double d=q|Frente;if(d<=.1)continue;
            const FVector2D uv(p.W*.5+Focal*(q|Derecha)/d,p.H*.5-Focal*(q|Arriba)/d);
            if(uv.X<28.||uv.X>l-26.||uv.Y<tope+43.||uv.Y>base-28.)continue;
            marcas.Add({uv,i});
        }
        marcas.Sort([](const FMarca& a,const FMarca& b){return a.Lugar.Y<b.Lugar.Y;});
        int cuenta[2]={};
        TArray<int> orden;
        for(auto& m:marcas){
            int lado=m.Lugar.X>l*.5;
            if(FMath::Abs(m.Lugar.X-l*.5)<.075*l&&cuenta[lado]>cuenta[1-lado])lado=1-lado;
            orden.Add(lado);cuenta[lado]++;
        }
        double y0[2]={tope+14.,tope+14.};
        int j=0;
        const bool explora=!video&&AstraEscalas::AdmiteFoco(*this);
        for(auto& m:marcas){
            const int lado=orden[j++];const auto& q=Puntos[m.Indice];
            cuenta[lado]--;
            const double ty=FMath::Clamp(m.Lugar.Y,y0[lado]+48.,base-68.-cuenta[lado]*48.);
            y0[lado]=ty;
            const double w=FMath::Min(.27*l,p.Mide(q.Nombre,12.7,true)+27.);
            const double x=lado?l-w-17.:22.;
            const double fin=lado?x:x+w,unionX=fin+(lado?-16.:16.);
            p.Linea2(m.Lugar.X,m.Lugar.Y,unionX,ty,q.Tinte,1.3,.86f);
            p.Linea2(unionX,ty,fin,ty,q.Tinte,1.4);
            Punto(p,m.Lugar.X,m.Lugar.Y,4.,q.Tinte);
            const bool activo=explora&&(Viaje->Enfoque==m.Indice||Encima(p,x,ty-16.,w,32.)||(p.Cursor-m.Lugar).SizeSquared()<289.);
            p.Caja(x,ty-16.,w,32.,activo?0x175162:0x0B1A27,.94f);
            if(explora){
                const auto cmd=TEXT("ver.esc.foco.")+FString::FromInt(m.Indice);
                p.Hit(x,ty-16.,w,32.,cmd);
                p.Hit(m.Lugar.X-13.,m.Lugar.Y-13.,26.,26.,cmd);
                const double radio=activo?12.9:7.4;
                for(int l0=0;l0<18;++l0){
                    double aa=(2.*UE_DOUBLE_PI)*l0/18.,bb=(2.*UE_DOUBLE_PI)*(l0+1.)/18.;
                    p.Linea2(m.Lugar.X+radio*FMath::Cos(aa),m.Lugar.Y+radio*FMath::Sin(aa),m.Lugar.X+radio*FMath::Cos(bb),m.Lugar.Y+radio*FMath::Sin(bb),q.Tinte,1.2,activo?.95f:.66f);
                }
            }
            p.Caja(lado?x+w-2.:x,ty-16.,2.,32.,q.Tinte);
            p.Txt(x+10.,ty-10.5,q.Nombre,12.7,Blanco,true,w-20.,1);
        }
    }
    if(video){
        p.Caja(22.,base-32.,l-45.,31.,Base,.92f);
        p.Txt(33.,base-27.,Viaje?Viaje->Fuente:Curso==3?TEXT("TC 3D    /    TotalSegmentator"):Curso==1?TEXT("ATLAS 3D    /    BodyParts3D"):TEXT("REFERENCIA ANATÓMICA    /    BodyParts3D"),11.4,Texto2,true,l-240.);
        p.Txt(l-222.,base-27.,Texto(TEXT("pelicula")),12.,Menta,true,184.,2);
    }else{
        const bool practicar=Curso==6&&Viaje&&Viaje->Actual==7;
        p.Txt(30.,base-35.,Viaje?Viaje->Fuente:Curso==1?TEXT("Girá y acercá con la rueda"):TEXT("Arrastrá para girar   ·   Rueda para acercar"),11.6,Texto2,false,l-(practicar?554.:365.));
        if(practicar)p.Boton(l-500.,base-42.,167.,34.,TEXT("Práctica    ·    11 min"),TEXT("ver.esc.criomapa"),false,11.85,Menta);
        p.Boton(l-323.,base-42.,103.,34.,ConRotulos?TEXT("Rótulos"):TEXT("Sin rótulos"),TEXT("ver.par.rotulos"),ConRotulos,11.);
        p.Boton(l-213.,base-42.,39.,34.,TEXT("−"),TEXT("ver.par.alejar"),false,15.);
        p.Boton(l-168.,base-42.,39.,34.,TEXT("+"),TEXT("ver.par.acercar"),false,15.);
        p.Boton(l-123.,base-42.,101.,34.,TEXT("Centrar"),TEXT("ver.par.centrar"),false,11.3);
    }
}
void FAstraParalelo::Dibujar(FAstraPintor& p){
    using namespace AstraLienzoParalelo;
    if(!Fichas.IsValidIndex(N)||!p.A.Vista||!p.A.Vista->Relato)return;
    if(Escalas){AstraEscalas::Mostrar(*this,p);return;}
    if(Ejercicio){AstraEscalas::Reto(*this,p);return;}
    if(Calculo&&Grafo){Grafo->Pintar(p);return;}
    if(Indice){PintarIndice(p);return;}
    if(Detalle){PintarFuentes(p);return;}
    if(Curso==4&&Torax){Torax->Pintar(*this,p);return;}
    bool video=p.A.Grabador.IsValid()&&!(Viaje&&Viaje->Revision);
    auto& r=*p.A.Vista->Relato;
    const double w=p.W,h=p.H,l=DetalleO2&&DetalleO2->Actual?w*.565:Corte(w),b=h-192.;
    const double ax=l+23.,ay=148.,an=w-ax-30.,al=b-ay-14.;
    const FString modo=Texto(TEXT("modo"));
    p.Caja(0.,0.,w,134.,Base);
    p.Caja(0.,134.,17.,b-134.,Base);
    p.Caja(l,134.,w-l,b-134.,Hoja1);
    p.Caja(l,134.,1.,b-134.,Trazo);
    p.Caja(0.,b,w,h-b,Base);
    p.Caja(0.,0.,w,61.,Hoja1);
    p.Txt(28.,18.,TEXT("ANATOMY   /   ASTRA"),13.,Menta,true,195.);
    p.Caja(231.,16.,1.,27.,Trazo);
    if(video)p.Txt(251.,15.,TituloCurso(),16.2,Blanco,true,w-841.);
    else{
        const double espacio=(w-925.)/5.;
        const TCHAR* nombres[]={TEXT("Sistemas"),TEXT("Conexiones"),TEXT("Oxígeno"),TEXT("Diagnóstico"),TEXT("Tórax 3D")};
        const TCHAR* codigo[]={TEXT("ver.par.abrir"),TEXT("ver.par.circuitos"),TEXT("ver.par.destinos"),TEXT("ver.par.diagnostico"),TEXT("ver.par.torax")};
        for(int i=0;i<5;++i)p.Boton(244.+espacio*i,12.,espacio-6.,38.,nombres[i],codigo[i],Curso==i,11.8,Curso==i?Menta:Texto2);
    }
    if(video){
        p.Txt(w-567.,18.,Texto(TEXT("sistema")).ToUpper()+TEXT("    /    ")+Texto(TEXT("breve")).ToUpper(),12.5,Texto2,true,536.,2);
    }else{
        p.Boton(w-675.,12.,103.,38.,TEXT("Índice    I"),TEXT("ver.par.indice"),false,12.);
        p.Boton(w-564.,12.,156.,38.,TEXT("Dependencias  G"),TEXT("ver.par.grafo"),false,12.,Menta);
        p.Boton(w-400.,12.,109.,38.,TEXT("Fuentes  F"),TEXT("ver.par.fuente"),false,12.);
        p.Boton(w-283.,12.,117.,38.,TEXT("En red   F2"),TEXT("ver.par.red"),false,12.,Celeste);
        p.Boton(w-158.,12.,134.,38.,TEXT("Volver   Esc"),TEXT("ver.par.cerrar"),false,12.);
    }
    const int num=Valor(TEXT("orden"));
    p.Txt(29.,84.,Dos(num)+TEXT("  /  ")+Dos(Bloques.Num()),14.,Menta,true,94.);
    p.Caja(133.,84.,1.,28.,Trazo);
    p.Txt(155.,75.,Texto(TEXT("bloque")),24.,Blanco,true,w-520.);
    const auto clase=Texto(TEXT("tipo"));
    uint32 tinte=clase==TEXT("Cálculo")?Menta:clase==TEXT("Estudio")?Lila:clase==TEXT("Medición")?Celeste:Ambar;
    p.Txt(w-350.,86.,Curso==7&&Viaje&&Viaje->MapaBomba>=0?(Viaje->CapaBomba==6?TEXT("MEDIA CALCULADA"):Viaje->CapaBomba==5?TEXT("COORDENADAS DEL MODELO"):TEXT("SEÑAL EXPERIMENTAL")):Curso>=6?(Viaje&&Viaje->Actual==8?Viaje->TemaAlveolo<6?TEXT("CÁLCULO Y LECTURA"):TEXT("DATOS DEL ESTUDIO"):Viaje&&(Viaje->Actual==4||Viaje->Actual==6||Viaje->Actual==7)?TEXT("ESTRUCTURA EXPERIMENTAL"):Viaje&&Viaje->Actual==2?TEXT("MUESTRA DE TEJIDO"):TEXT("REFERENCIA ANATÓMICA")):clase==TEXT("Cálculo")?TEXT("SIMULACIÓN EDUCATIVA"):clase==TEXT("Estudio")?TEXT("ESTUDIO CLÍNICO"):clase==TEXT("Medición")?TEXT("ANÁLISIS INSTRUMENTAL"):clase==TEXT("Esquema")?TEXT("ESCENARIO ILUSTRATIVO"):TEXT("RELACIÓN FISIOLÓGICA"),12.5,tinte,true,321.,2);
    if(DetalleO2&&DetalleO2->Actual){
        p.Hit(0.,134.,l,b-134.,TEXT("ver.par.girar"));
        DetalleO2->Pintar(p,l,134.,w-l,h-326.);
    }else{
    PintarEspacio(p);
    if((Curso==2||Curso==5||Curso>=6)&&Viaje)Viaje->Pintar(*this,p,ax,ay,an,al);
    else if(Curso==3&&Optica)Optica->Mostrar(*this,p,ax,ay,an,al);
    else if(Curso==1)PintarCircuito(p,ax,ay,an,al);
    else if(modo==TEXT("curvas"))PintarMedida(p,ax,ay,an,al);
    else if(modo==TEXT("tejidos"))PintarReparto(p,ax,ay,an,al);
    else if(modo==TEXT("comparar"))PintarComparacion(p,ax,ay,an,al);
    else if(modo==TEXT("clinica"))PintarClinica(p,ax,ay,an,al);
    else PintarLamina(p,ax,ay,an,al);
    }
    p.Caja(0.,b,w,1.,Trazo);
    const bool ensayo=Viaje&&((Curso!=7&&Viaje->MapaBomba>=0)||Viaje->Manual>=0||Viaje->Ajuste>=0.||Viaje->Corte>=0.||Viaje->Comparar||Viaje->Evidencia);
    const bool aparte=RamaLibre>=0||TiempoManual>=0.||ensayo;
    const FString observacion=ensayo?TEXT("Exploración en pausa. Al continuar recuperarás la escena y el instante de la voz.   ·   ")+Texto(TEXT("idea")):aparte?TEXT("Exploración en pausa. Las curvas muestran tu selección. Al continuar vas a recuperar el instante y la rama de la narración."):r.Frases[N];
    const bool grupoActivo=Viaje&&Viaje->Enfoque>=0&&Puntos.IsValidIndex(Viaje->Enfoque);
    p.Parrafo(58.,b+15.,w-116.,grupoActivo?Puntos[Viaje->Enfoque].Nombre+TEXT("    ·    Elegí una de las vistas relacionadas. Esc vuelve al punto de partida."):Curso>=6&&ensayo?TEXT("Exploración en pausa    ·    ")+Viaje->Observacion:observacion,16.7,grupoActivo||aparte?Menta:Blanco,3,true);
    const double inicio=30.,largo=w-60.,barra=b+111.;
    p.Caja(inicio,barra,largo,4.,Trazo);
    p.Caja(inicio,barra,largo*r.T/r.Total,4.,Menta);
    for(const auto& q:Bloques){
        int n=q->GetIntegerField(TEXT("desde"));
        p.Caja(inicio+largo*(n?r.Inicio[n]/r.Total:0.),barra-4.,1.7,12.,0x7CA9BA);
    }
    Punto(p,inicio+largo*r.T/r.Total,barra+2.,5.5,Menta);
    p.Hit(inicio,barra-13.,largo,30.,TEXT("ver.par.tiempo"));
    p.Txt(29.,b+143.,p.Minutos(r.T)+TEXT("  /  ")+p.Minutos(r.Total),13.2,Blanco,true,175.);
    if(video){
        p.Txt(222.,b+145.,TEXT("Siguiente lectura    /    ")+Texto(TEXT("guia")),12.2,Texto2,false,w-673.);
        p.Txt(w-435.,b+145.,TEXT("EN EL MODELO     B     ")+DireccionGrafo(),12.4,Menta,true,404.,2);
    }else{
        const double by=b+135.;
        p.Boton(218.,by,112.,38.,TEXT("Anterior"),TEXT("ver.par.menos"),false,12.);
        p.Boton(337.,by,132.,38.,r.Fin?TEXT("Reiniciar"):r.Pausa?TEXT("Continuar"):TEXT("Pausa"),TEXT("ver.par.pausa"),true,12.);
        p.Boton(476.,by,118.,38.,TEXT("Siguiente"),TEXT("ver.par.mas"),false,12.);
        p.Boton(601.,by,125.,38.,TEXT("Repetir   R"),TEXT("ver.par.repetir"),false,12.);
        p.Boton(733.,by,141.,38.,r.Voz?TEXT("Silenciar   V"):TEXT("Escuchar   V"),TEXT("ver.par.voz"),false,12.,Menta);
        p.Boton(885.,by,150.,38.,TEXT("Ver escalas    E"),TEXT("ver.esc.local"),false,12.,Menta);
        if(Retos.Num())p.Boton(1046.,by,146.,38.,TEXT("Ejercicio    Q"),TEXT("ver.esc.reto"),false,12.,Ambar);
        else p.Txt(1047.,by+9.,FString::FromInt(N+1)+TEXT(" / ")+FString::FromInt(Fichas.Num()),12.,Texto2,false,99.,1);
        p.Boton(w-276.,by,251.,38.,TEXT("Ir a ")+Texto(TEXT("pelicula"))+TEXT("   ·   Enter"),TEXT("ver.par.pelicula"),false,12.,Celeste);
    }
}

void FAstraParalelo::PintarIndice(FAstraPintor& p){
    using namespace AstraLienzoParalelo;
    const double w=p.W,h=p.H,l=FMath::Max(53.,.058*w),an=w-2*l,alto=(h-270.)/10.;
    int num=Valor(TEXT("orden")),paginas=(Bloques.Num()+9)/10;
    const auto& r=*p.A.Vista->Relato;
    p.Caja(0.,0.,w,h,Base);
    p.Txt(l,33.,TEXT("ANATOMY    /    ASTRA       ·       ")+TituloCurso().ToUpper(),13.,Menta,true,an-328.);
    p.Boton(w-l-239.,33.,239.,41.,TEXT("Volver al instante    Esc"),TEXT("ver.par.volver"),false,12.5);
    p.Txt(l,77.,TEXT("Elegí una parte de la presentación"),24.,Blanco,true,an-89.);
    p.Txt(l,129.,Aviso.Len()?Aviso:TEXT("El tiempo se cuenta desde el inicio de esta presentación. El reloj de cada ensayo es independiente."),14.,Aviso.Len()?Ambar:Texto2,false,an);
    const int ini=Hoja*10;
    for(int j=ini;j<ini+10&&j<Bloques.Num();++j){
        const auto& item=Bloques[j];
        const int paso=item->GetIntegerField(TEXT("desde"));
        double y=176.+alto*(j-ini);
        bool activo=j==num-1;
        p.Caja(l,y,an,alto-5.,activo?0x163C40:Encima(p,l,y,an,alto-5.)?0x1B3544:Hoja1);
        p.Caja(l,y,3.,alto-5.,activo?Menta:Trazo);
        const double t=y+alto*.5-14.;
        p.Txt(l+23.,t,Dos(j+1),14.,activo?Menta:Texto2,true,50.);
        p.Txt(l+96.,t,Fichas[paso]->GetStringField(TEXT("local")),14.,Menta,true,95.);
        p.Txt(l+207.,t,AstraDatos::Cadena(item,TEXT("bloque")),15.,Blanco,true,an-593.);
        p.Txt(w-l-363.,t+1.,AstraDatos::Cadena(item,TEXT("sistema")),13.,Texto2,false,228.);
        p.Txt(w-l-116.,t+1.,TEXT("Abrir    ›"),13.,Menta,true,91.,2);
        p.Hit(l,y,an,alto-5.,TEXT("ver.par.ir.")+FString::FromInt(j));
    }
    p.Txt(l,h-64.,TEXT("En pausa     ")+p.Minutos(r.T)+TEXT("    /    ")+p.Minutos(r.Total),13.,Menta,true,344.);
    p.Boton(w-l-399.,h-74.,142.,41.,TEXT("‹    Anterior"),TEXT("ver.par.anterior"),false,12.);
    p.Txt(w-l-248.,h-66.,FString::FromInt(Hoja+1)+TEXT("    /    ")+FString::FromInt(paginas),13.,Blanco,true,98.,1);
    p.Boton(w-l-142.,h-74.,142.,41.,TEXT("Siguiente    ›"),TEXT("ver.par.siguiente"),false,12.);
}
void FAstraParalelo::PintarFuentes(FAstraPintor& p){
    using namespace AstraLienzoParalelo;
    const double w=p.W,h=p.H,l=w*.054,an=w-2*l;
    p.Caja(0.,0.,w,h,Base);
    const auto& r=*p.A.Vista->Relato;
    p.Txt(l,35.,TituloCurso().ToUpper()+TEXT("    /    EN PAUSA EN ")+p.Minutos(r.T),13.,Menta,true,an-326.);
    p.Boton(w-l-235.,30.,235.,42.,TEXT("Volver al instante    Esc"),TEXT("ver.par.volver"),false,12.5);
    p.Txt(l,81.,Texto(TEXT("bloque")),25.,Blanco,true,an-50.);
    p.Parrafo(l,149.,an*.941,r.Frases[N],17.,Texto2,4);
    double x1=l+an*.515,dw=an*.485;
    p.Caja(l,292.,dw,h-402.,Hoja1);
    p.Caja(x1,292.,dw,h-402.,Hoja2);
    Sello(p,l+26.,317.,dw-52.,TEXT("ORIGEN DE ESTA EXPLICACIÓN"),Menta);
    p.Parrafo(l+26.,365.,dw-56.,Texto(TEXT("fuente")),17.,Blanco,4,false,true);
    p.Parrafo(l+26.,490.,dw-56.,!Texto(TEXT("alcance")).IsEmpty()?Texto(TEXT("alcance")):Curso==1?
        TEXT("Las cifras proceden de dos ejecuciones completas de AstraVital. Un paso dura 10 ms. La conexión señala cómo se usa una entrada en el modelo. La bibliografía aporta contexto fisiológico."):
        Texto(TEXT("tipo"))==TEXT("Cálculo")?
        TEXT("Las cifras se calculan en el equipo. La publicación aporta contexto fisiológico. El modelo resuelve un paso cada 10 ms y presenta una muestra cada 0,2 s."):
        Texto(TEXT("modo"))==TEXT("clinica")?Texto(TEXT("limite")):
        TEXT("La anatomía se usa para orientarse. Los experimentos y los acercamientos proceden de otra escala o de otras muestras. En la red podés consultar las fuentes de cada vista."),
        14.8,Texto2,5);
    p.Boton(l+26.,h-195.,223.,41.,TEXT("Copiar el enlace"),TEXT("ver.par.copiar"),false,13.,Menta);
    p.Txt(l+268.,h-186.,Aviso,12.5,Ambar,true,dw-284.);
    Sello(p,x1+26.,317.,dw-52.,TEXT("SEGUIR EN EL MODELO"),Celeste);
    p.Parrafo(x1+26.,365.,dw-56.,Texto(TEXT("guia")),18.,Blanco,3,false,true);
    p.Txt(x1+26.,466.,TEXT("En la barra B    ·    red ")+Texto(TEXT("pelicula")),15.,Celeste,true,dw-52.);
    if(!Texto(TEXT("urlMedio")).IsEmpty()){
        p.Parrafo(x1+26.,500.,dw-54.,Texto(TEXT("fuenteMedio"))+TEXT("   ·   ")+Texto(TEXT("credito")),13.5,Texto2,3);
        p.Boton(x1+26.,h-260.,dw-52.,41.,TEXT("Copiar la fuente del registro clínico"),TEXT("ver.opt.medio"),false,13.,Menta);
    }else p.Parrafo(x1+26.,511.,dw-52.,TEXT("La vista de fuentes se abre en esta aplicación. Podés revisar la frase o entrar en la clase con Enter."),14.6,Texto2,4);
    p.Boton(x1+26.,h-195.,dw-52.,41.,TEXT("Ver la frase en la red"),TEXT("ver.par.red"),false,13.,Celeste);
    p.Txt(l,h-67.,TEXT("Para volver por tiempo a esta explicación, escribí en B"),13.,Texto2,false,664.);
    p.Txt(w-l-317.,h-70.,Direccion(),17.,Menta,true,317.,2);
}