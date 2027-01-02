void FAstraCampo45::BotonesInicio(P& p,double x,double y,double w){
    using namespace TintaPuente;
    const double m=(w-16.)/3.;
    p.Boton(x,y,m,44.,TEXT("Piel y hemostasia    H"),TEXT("op.piel"),false,12.55,agua);
    p.Boton(x+m+8.,y,m,44.,TEXT("Campo quirúrgico    J"),TEXT("op.45.campo"),false,12.55,ambar);
    p.Boton(x+2.*m+16.,y,m,44.,TEXT("Disecciones    I"),TEXT("op.45.disecciones"),false,12.55,agua);
}
namespace A45 {
static FString Codigo(const FString& id){return TEXT("op.45.")+id;}
static FString N(int i){return FString::FromInt(i);}
static void Boton(P& p,double x,double y,double w,double h,FString texto,FString id,bool activo=false,double tam=13.,uint32 tintaBoton=papel){
    p.Boton(x,y,w,h,texto,Codigo(id),activo,tam,tintaBoton);
}
static void Banda(P& p,double x,double y,double w,double h,FString nombre,FString orden,bool elegido,uint32 color=agua){
    const bool sobre=Dentro(p,x,y,w,h);
    p.Caja(x,y,w,h,elegido?0x15393D:sobre?0x1F3443:0x112536);
    if(elegido)p.Caja(x,y+h-3.,w,3.,color);
    p.Txt(x+10.,y+h*.5-11.,nombre,13.2,elegido?color:papel,elegido,w-20.,1);
    p.Hit(x,y,w,h,Codigo(orden));
}
static void DibujarFoto(P& p,C& campo,const Foto& item,double x,double y,double w,double h,bool detalle){
    auto& o=*p.A.Operacion;
    p.Caja(x,y,w,h,0x03080D);
    auto* m=o.Imagen(item.Archivo);
    if(!m||!m->Textura.IsValid()||m->W<=0||m->H<=0){
        p.Txt(x+10.,y+h*.5,TEXT("Imagen no disponible. Consultá la fuente."),14.,ambar,true,w-20.,1);return;
    }
    const double ancho=m->W,alto=m->H;
    double zoom=detalle?campo.Lente:1.;
    const double baseZoom=FMath::Min(w/ancho,h/alto);
    double recX=FMath::Min(1.,w/(ancho*baseZoom*zoom));
    double recY=FMath::Min(1.,h/(alto*baseZoom*zoom));
    const double cx=FMath::Clamp(.5+(detalle?campo.Pan.X:0.),.5*recX,1.-.5*recX);
    const double cy=FMath::Clamp(.5+(detalle?campo.Pan.Y:0.),.5*recY,1.-.5*recY);
    if(detalle)campo.Pan=U(cx-.5,cy-.5);
    double iniX=cx-.5*recX,iniY=cy-.5*recY;
    V marca=item.Marca;
    if(campo.Lectura4D()&&item.Orden4D&&!campo.Fuente){
        const FMirada4D detalle4=Mirada(campo,item);
        if(!detalle){
            iniX=detalle4.Desde.X;iniY=detalle4.Desde.Y;
            recX=detalle4.Hasta.X-iniX;recY=detalle4.Hasta.Y-iniY;
        }
        marca=detalle4.Foco;
    }
    const auto r=o.Cuadro(p,item.Archivo,x,y,w,h,-1,iniX,iniY,iniX+recX,iniY+recY);
    if(campo.ConMarcas&&marca.Z>0.){
        const double ax=r.Left+(marca.X-iniX)*(r.Right-r.Left)/recX,ay=r.Top+(marca.Y-iniY)*(r.Bottom-r.Top)/recY;
        const double radio=FMath::Max(10.,marca.Z*FMath::Min((r.Right-r.Left)/recX,(r.Bottom-r.Top)/recY));
        if(ax>x&&ay>y&&ax<x+w&&ay<y+h){
            p.L.PushClip(FSlateClippingZone(p.Geo(x,y,w,h)));
            Aro(p,ax,ay,radio,0x041217,4.,.78f);Aro(p,ax,ay,radio,0x8AFFE4,1.8);
            // Campo izquierdo de la figura 4A de Buffoli. La segunda marca indica
            // la vena (ITV). Ambas coordenadas están en la lámina original.
            if(campo.Visita&&item.Id==TEXT("to02")&&campo.Visita->Pasos[campo.Visita->Paso].Marca==2){
                double venax=r.Left+(.101-iniX)*(r.Right-r.Left)/recX;
                double venay=r.Top+(.335-iniY)*(r.Bottom-r.Top)/recY;
                Aro(p,venax,venay,radio*.61,0x08121C,4.,.79f);
                Aro(p,venax,venay,radio*.61,ambar,1.9);
            }
            p.L.PopClip();
        }
    }
    p.Hit(x,y,w,h,Codigo(detalle?TEXT("modelo"):TEXT("lupa")));
}
}
void FAstraCampo45::VerReferencia(P& p){
    using namespace A45;
    auto& o=*p.A.Operacion;
    if(!Datos->Actas.IsValidIndex(Indice))return;
    const auto& z=Datos->Actas[Indice];
    const double an=o.An,al=o.Al;
    p.Hit(0.,0.,an,al,Codigo(TEXT("nulo")));
    p.Caja(0.,0.,an,al,tinta);
    p.Txt(28.,13.,z.Id.ToUpper()+TEXT("     /     ")+z.Region.ToUpper()+TEXT("     /     ")+z.Tipo.ToUpper(),12.,agua,true,an-430.);
    p.Txt(28.,35.,z.Titulo,22.4,papel,true,an-425.);
    Boton(p,an-198.,18.,169.,44.,TEXT("Volver    Esc"),TEXT("atras"),true,13.);
    Boton(p,an-390.,18.,176.,44.,Fuente?TEXT("Ampliar imagen"):ConMarcas?TEXT("Ocultar marca    N"):TEXT("Señalar    N"),Fuente?TEXT("lupa"):TEXT("marcas"),false);
    if(Lupa){
        DibujarFoto(p,*this,z,26.,86.,an-52.,al-192.,true);
        const double y=al-88.;
        p.Parrafo(28.,y,an-505.,Lectura4D()&&z.Partes.IsValidIndex(Zona4D-1)?z.Partes[Zona4D-1].Pista:z.Pista,14.5,papel,2);
        p.Txt(28.,al-34.,z.Autor+TEXT("  ·  ")+z.Anio+TEXT("  ·  ")+z.Figura+TEXT("  ·  ")+z.Licencia,12.1,gris,false,an-510.);
        Boton(p,an-453.,y,48.,42.,TEXT("–"),TEXT("menos"));
        Boton(p,an-397.,y,95.,42.,Num(Lente,1)+TEXT(" ×"),TEXT("centrar"));
        Boton(p,an-294.,y,48.,42.,TEXT("+"),TEXT("mas"));
        Boton(p,an-228.,y,201.,42.,TEXT("Fuente y contexto"),TEXT("fuente"),false,13.,agua);
        p.Txt(an-451.,y+47.,TEXT("Rueda para ampliar   ·   Arrastrá para mover la foto"),11.9,gris,false,424.,1);
    }else{
        const double x=an*.55,w=an-x-39.;
        DibujarFoto(p,*this,z,27.,87.,x-56.,al-150.,false);
        p.Txt(27.,al-48.,TEXT("Tocá la figura para ampliarla. La marca de lectura se puede ocultar."),12.2,gris,false,x-56.,1);
        p.Caja(x-9.,88.,w+24.,al-121.,panel);
        const double tx=x+15.,tw=w-20.;
        p.Txt(tx,108.,TEXT("PUBLICACIÓN ORIGINAL"),12.1,agua,true);
        double y=p.Parrafo(tx,138.,tw,z.Obra,16.8,papel,4,false,true)+11.;
        p.Txt(tx,y,z.Autor+TEXT("    ·    ")+z.Anio+TEXT("    ·    ")+z.Figura+TEXT("    ·    ")+z.Licencia,14.,gris,false,tw);
        p.Txt(tx,y+31.,TEXT("DOI    ")+z.DOI,13.1,azul,false,tw);
        Boton(p,tx,y+74.,tw,43.,Observacion==z.Id?TEXT("Enlace copiado"):TEXT("Copiar enlace a la publicación"),TEXT("copiar"),false,13.35,agua);
        y+=147.;p.Caja(tx,y,tw,1.,surco);
        p.Txt(tx,y+21.,TEXT("RELACIÓN CON EL MODELO    /    PIEZA ")+N(z.Pieza),12.,agua,true,tw);
        p.Txt(tx,y+47.,Datos->Rotulo.FindRef(z.Pieza),16.,papel,true,tw);
        y=p.Parrafo(tx,y+87.,tw,z.Relacion,14.2,papel,3)+11.;
        y=p.Parrafo(tx,y,tw,z.Limite,13.7,ambar,3)+21.;
        p.Txt(tx,y,TEXT("ESTRUCTURAS PARA SITUARTE"),11.45,gris,true);
        y+=26.;
        for(int i=0;i<FMath::Min(z.Entorno.Num(),5)&&y<al-85.;i++,y+=28.){
            int id=z.Entorno[i];p.Txt(tx,y,N(id),12.,tenue,false,61.);p.Txt(tx+67.,y,Datos->Rotulo.FindRef(id),12.7,papel,false,tw-67.);
        }
    }
}
void FAstraCampo45::VerRegiones(P& p){
    using namespace A45;
    auto& o=*p.A.Operacion;
    const double an=o.An,al=o.Al,l=an*.28,ancho=an-l-61.;
    p.Caja(0.,0.,an,al,tinta);p.Hit(0.,0.,an,al,Codigo(TEXT("nulo")));
    p.Txt(31.,15.,TEXT("ANATOMY   /   ASTRA     ·     ")+N(Numero())+TEXT(" LÁMINAS"),11.7,agua,true,l+50.);
    p.Txt(30.,36.,TEXT("Atlas de disecciones"),23.5,papel,true,l+70.);
    Boton(p,an-198.,19.,169.,44.,TEXT("Volver    Esc"),TEXT("atras"),true);
    p.Txt(l+14.,28.,TEXT("Imágenes reales de disección y cirugía. Cada caso conserva su fuente y su orientación."),13.4,gris,false,an-l-256.);
    p.Caja(28.,85.,an-56.,1.2,surco);
    const double x=32.,w=l-54.;
    p.Txt(x,103.,TEXT("REGIONES"),12.,agua,true);
    const double paso=FMath::Min(54.,(al-205.)/FMath::Max(1,Datos->Regiones.Num()+1));
    for(int j=0;j<=Datos->Regiones.Num();++j){
        const double y=137.+j*paso;
        const FString region=j==0?TEXT("Todas las regiones"):Datos->Regiones[j-1];
        int veces=0;for(auto& z:Datos->Actas)if(!j||z.Region==region)veces++;
        const bool esc=j==Ambito;
        p.Caja(x,y,w,paso-4.,esc?0x16433F:Dentro(p,x,y,w,paso-4.)?0x193344:panel);
        if(esc)p.Caja(x,y,3.,paso-4.,agua);
        p.Txt(x+19.,y+.5*paso-14.,region,14.25,esc?agua:papel,esc,w-101.);
        p.Txt(x+w-77.,y+.5*paso-12.,N(veces),12.5,esc?agua:tenue,true,60.,2);
        p.Hit(x,y,w,paso-4.,Codigo(TEXT("grupo.")+N(j)));
    }
    p.Txt(x,al-44.,TEXT("La región limita los resultados de búsqueda."),12.2,tenue,false,w);
    const double x0=l+25.;
    p.Caja(l,104.,1.,al-133.,surco);
    const double cmp=ancho-221.;
    p.Caja(x0,103.,cmp,52.,0x112634);p.Caja(x0,153.,cmp,2.,BuscarTexto?agua:surco);
    FString pregunta=Pregunta;
    while(pregunta.Len()>1&&p.Mide(pregunta,14.6,false)>cmp-51.)pregunta.RightChopInline(1);
    if(BuscarTexto)pregunta+=TEXT("│");
    p.Txt(x0+16.,118.,pregunta.IsEmpty()?TEXT("Buscar una estructura o escribir una pregunta    F4"):pregunta,14.6,pregunta.IsEmpty()?gris:papel,false,cmp-29.);
    p.Hit(x0,103.,cmp,52.,Codigo(TEXT("buscar")));
    Boton(p,x0+cmp+10.,103.,106.,52.,TEXT("Buscar"),TEXT("pedir"),true);
    Boton(p,x0+cmp+125.,103.,96.,52.,TEXT("Limpiar"),TEXT("borrar"),false,13.,gris);
    FString detalle=Pregunta.IsEmpty()?TEXT("Todas las láminas del grupo"):Buscador->Pendiente?TEXT("Buscando en el índice vectorial local…"):
        Respuesta.IsEmpty()?TEXT("Resultados por título y estructura"):Respuesta;
    p.Txt(x0,173.,detalle,12.6,Buscador->Pendiente?ambar:gris,false,ancho-175.);
    p.Txt(x0+ancho-164.,173.,N(Lista.Num())+TEXT(" láminas"),12.,agua,true,164.,2);
    const double altura=(al-282.)/8.;
    for(int k=0;k<8&&Lista.IsValidIndex(Primera+k);k++){
        const int i=Lista[Primera+k];const auto& z=Datos->Actas[i];
        const double y=206.+k*altura;
        bool activo=Indice==i,dentro=Dentro(p,x0,y,ancho,altura-4.);
        p.Caja(x0,y,ancho,altura-4.,dentro?0x203E4F:activo?0x12303B:panel);
        if(activo)p.Caja(x0,y,3.,altura-4.,agua);
        p.Txt(x0+18.,y+altura*.5-13.,z.Id.ToUpper(),12.75,activo?agua:tenue,true,67.);
        p.Txt(x0+100.,y+.5*altura-26.,z.Titulo,15.85,papel,true,ancho-420.);
        p.Txt(x0+100.,y+.5*altura+3.,z.Region+TEXT("    /    ")+z.Estructura,12.25,gris,false,ancho-420.);
        p.Txt(x0+ancho-309.,y+.5*altura-22.,AdmiteTC(z)?z.Tipo+TEXT("   ·   TC 3D"):z.Tipo,12.35,agua,true,246.,2);
        p.Txt(x0+ancho-309.,y+.5*altura+1.,z.Autor+TEXT("  ·  ")+z.Anio,11.8,gris,false,246.,2);
        p.Txt(x0+ancho-43.,y+altura*.5-20.,TEXT("›"),20.5,agua,true,27.,1);
        p.Hit(x0,y,ancho,altura-4.,Codigo(TEXT("foto.")+N(i)));
    }
    if(Lista.IsEmpty()){
        p.Txt(x0+4.,269.,Buscador->Pendiente?TEXT("Comparando la pregunta con las fichas…"):TEXT("No se encontró una lámina para esta búsqueda."),17.,papel,true,ancho);
        p.Txt(x0+4.,315.,TEXT("Probá con otra región o elegí «Todas las regiones»."),14.4,gris,false,ancho);
    }
    const double by=al-62.;
    p.Txt(x0,by+8.,Lista.IsEmpty()?TEXT(""):N(Primera+1)+TEXT(" – ")+N(FMath::Min(Primera+8,Lista.Num()))+TEXT("  de  ")+N(Lista.Num()),13.8,papel,true,290.);
    if(Primera)Boton(p,an-355.,by,151.,41.,TEXT("‹    Anteriores"),TEXT("volver"));
    if(Primera+8<Lista.Num())Boton(p,an-191.,by,154.,41.,TEXT("Siguientes    ›"),TEXT("avanzar"),false,13.,agua);
}
#include "AstraEcoPanel45.inl"
void FAstraCampo45::MostrarPrograma(P& p){
    using namespace A45;
    auto& o=*p.A.Operacion;
    const double an=o.An,al=o.Al;
    const bool gal=Vista==Coleccion;
    const int serie=SerieInstrumental();
    const bool maniobra=Campo&&(Vista==Toracica||Vista==Coronaria);
    const TCHAR* estaciones[]={TEXT("Tórax abierto"),TEXT("Pared torácica"),TEXT("Coronaria"),TEXT("Puente")};
    const TCHAR* nombres[]={TEXT("El origen del puente"),TEXT("La torácica interna izquierda"),TEXT("La superficie del corazón"),TEXT("La unión con la coronaria")};
    const bool hay=Datos->Actas.IsValidIndex(Indice);
    auto& z=hay?Datos->Actas[Indice]:Datos->Actas[0];
    const int pagina=Lectura4D();
    const FDetalle4D* parte=pagina&&z.Partes.IsValidIndex(Zona4D-1)?&z.Partes[Zona4D-1]:nullptr;
    p.Caja(0.,0.,an,86.,tinta);p.Caja(0.,84.5,an,1.5,surco);
    p.Caja(o.PW-1.,86.,an-o.PW+1.,al-184.,panel);p.Caja(o.PW-1.,86.,1.2,al-184.,surco);
    p.Caja(0.,al-98.,an,98.,tinta);p.Caja(0.,al-98.,an,1.,surco);
    if(gal){
        p.Txt(25.,13.,TEXT("ATLAS DE DISECCIONES     /     ")+z.Region.ToUpper()+TEXT("     /     ")+z.Id.ToUpper(),11.95,agua,true,an-743.);
        p.Txt(24.,34.,z.Titulo,23.,papel,true,an-742.);
        Boton(p,an-699.,20.,145.,44.,TEXT("‹    Anterior"),TEXT("previa"));
        Boton(p,an-544.,20.,145.,44.,TEXT("Siguiente    ›"),TEXT("siguiente"));
        Boton(p,an-383.,20.,195.,44.,TEXT("Buscar láminas   I"),TEXT("catalogo"),false,13.2,agua);
    }else{
        p.Txt(22.,12.,TEXT("BYPASS CORONARIO     /     ")+Dig(Vista+1)+TEXT("  DE  04"),11.8,agua,true,an-895.);
        p.Txt(22.,35.,nombres[Vista],22.35,papel,true,an-895.);
        for(int j=0;j<4;j++)Banda(p,an-885.+j*171.,19.,166.,46.,Dig(j+1)+TEXT("    ")+estaciones[j],TEXT("vista.")+N(j),Vista==j);
    }
    Boton(p,an-176.,20.,153.,44.,gal?TEXT("Volver    Esc"):TEXT("Salir    Esc"),gal?TEXT("atras"):TEXT("salir"),false,13.3,gris);
    o.Modelo(p);
    p.Hit(0.,86.,o.PW,o.PH,Codigo(TEXT("modelo")));
    if(serie)VerOrientacion(p,*this,serie);
    const double fi=al-98.;
    if(gal){
        p.Caja(18.,105.,o.PW-36.,58.,tinta,.84f);
        p.Txt(34.,115.,TEXT("REFERENCIA 3D     /     PIEZA ")+N(z.Pieza),11.45,agua,true,o.PW-225.);
        p.Txt(34.,135.,AdmiteTC(z)?(z.Pieza==1139?TEXT("Tronco coronario izq."):TEXT("Descendente anterior")):Datos->Rotulo.FindRef(z.Pieza),14.,papel,true,o.PW-(AdmiteTC(z)?441.:218.));
        if(AdmiteTC(z))Boton(p,o.PW-405.,115.,211.,38.,TEXT("Tres angio-TC en 3D    T"),TEXT("tomografia"),false,12.6,agua);
        Boton(p,o.PW-182.,115.,149.,38.,Entorno?TEXT("Aislar pieza"):TEXT("Ver vecinos"),TEXT("vecinos"),false,12.7,agua);
        const double cx=22.,cw=(o.PW-64.)/3.;
        p.Caja(14.,fi-95.,o.PW-28.,87.,tinta,.82f);
        p.Txt(cx+4.,fi-86.,TEXT("PARA COMPARAR    /    OTRAS MUESTRAS"),11.25,agua,true,o.PW-45.);
        for(int i=0;i<FMath::Min(3,z.Relacionadas.Num());++i){
            if(auto ind=Datos->PorNombre.Find(z.Relacionadas[i])){
                const auto& otro=Datos->Actas[*ind];
                Boton(p,cx+i*(cw+10.),fi-58.,cw,41.,otro.Id.ToUpper()+TEXT("   ")+otro.Titulo,TEXT("id.")+otro.Id,false,12.4);
            }
        }
    }else{
        p.Caja(18.,103.,317.,52.,tinta,.88f);
        Banda(p,23.,108.,128.,42.,TEXT("Atlas"),TEXT("atlas"),!Campo);
        Banda(p,155.,108.,175.,42.,TEXT("Campo quirúrgico"),TEXT("campo"),Campo,ambar);
        if(Vista==Coronaria||Vista==Puente||Vista==General){
            const double bxTC=Vista==General?(Campo?483.:231.):o.PW-214.;
            Boton(p,bxTC,Vista==Coronaria?166.:fi-63.,192.,42.,TEXT("Angio-TC en 3D    T"),TEXT("tomografia"),false,13.45,agua);
        }
        if(Vista==Puente&&!serie)Boton(p,22.,fi-63.,219.,42.,TEXT("Ecografía de la unión   E"),TEXT("contraste"),false,13.,ambar);
        if(Vista==Coronaria)Boton(p,22.,166.,205.,42.,serie==4?TEXT("Ocultar trazado   E"):TEXT("Termografía    E"),TEXT("contraste"),serie==4,13.,ambar);
        if(Vista==General){
            Boton(p,Campo?276.:22.,fi-63.,194.,42.,TEXT("Clase guiada    G"),TEXT("visita"),false,13.45,agua);
        }
        if(Campo&&Vista==General){
            Boton(p,22.,fi-63.,Etapa?235.:240.,42.,Etapa?TEXT("Ver campo con separador"):TEXT("Ver el origen bajo la pared"),TEXT("acceso"),false,13.45,ambar);
        }
        if(Campo){
            const TCHAR* pasoLuz[]={TEXT("Contraste   L"),TEXT("Neutra   L"),TEXT("Oblicua   L")};
            Boton(p,343.,109.,128.,39.,pasoLuz[Luz],TEXT("luz"),false,12.5,Luz==0?gris:ambar);
        }
        const TCHAR* aviso[]={TEXT("Frente   ·   Izquierda del paciente a tu derecha"),TEXT("Desde dentro   ·   Izquierda del paciente a tu izquierda"),TEXT("Cara anterior del corazón   ·   Antes del puente"),TEXT("Cara anterior del corazón   ·   Puente unido")};
        const FString orienta=FMath::Abs(FMath::UnwindDegrees(double(p.A.Giro)))>46.?TEXT("Vista girada    ·    Centrar para volver"):aviso[Vista];
        const bool estudioDisponible=Datos->Lecturas.Num()>0;
        if(estudioDisponible){
            Boton(p,Campo?481.:343.,109.,151.,39.,pagina?TEXT("Cerrar 4D   V"):TEXT("Estudio 4D   V"),TEXT("estudio"),pagina!=0,12.4,agua);
        }
        const double w=FMath::Clamp(p.Mide(orienta,11.75,true)+34.,235.,o.PW-(Campo?665.:527.));
        p.Caja(o.PW-w-17.,110.,w,37.,tinta,.89f);p.Txt(o.PW-w-7.,119.,orienta,11.75,gris,true,w-20.,1);
        if(maniobra){
            const double bx=20.,by=fi-67.,bw=o.PW-40.;
            p.Caja(bx-5.,by-6.,bw+10.,61.,tinta,.92f);
            const double paso=(bw-6.*7.)/6.;
            Banda(p,bx,by,paso-2.,45.,TEXT("Explorar"),TEXT("explorar"),Instrumento==1,ambar);
            Banda(p,bx+paso+6.,by,paso-2.,45.,TEXT("Girar"),TEXT("girar"),Instrumento==0);
            const TCHAR* niveles[]={TEXT("Capa fina"),TEXT("Capa media"),TEXT("Capa gruesa")};
            Boton(p,bx+2.*(paso+6.),by,paso,45.,niveles[Perfil],TEXT("espesor"),false,12.6,ambar);
            Boton(p,bx+3.*(paso+6.),by,paso,45.,TEXT("Demostración"),TEXT("guia"),false,12.9,agua);
            Boton(p,bx+4.*(paso+6.),by,paso,45.,TEXT("Deshacer"),TEXT("deshacer"),false,12.65);
            Boton(p,bx+5.*(paso+6.),by,bw-5.*(paso+6.),45.,TEXT("Restaurar   R"),TEXT("rehacer"),false,12.65);
            if(Instrumento==1&&Dentro(p,13.,165.,o.PW-26.,fi-253.)){
                Aro(p,p.Cursor.X,p.Cursor.Y,13.2,0x000000,3.4,.62f);
                Aro(p,p.Cursor.X,p.Cursor.Y,13.2,EnContacto?agua:ambar,1.4);
            }
        }
    }
    const double x=o.PW+22.,w=an-x-22.,y=fi;
    const double ht=gal?y-498.:y-468.,fin=182.+ht;
    const FString encabezado=pagina?FString::Printf(TEXT("ESTUDIO 4D    /    %02d DE %02d    /    %s"),pagina,Datos->Lecturas.Num(),*z.Id.ToUpper()):z.Tipo.ToUpper()+TEXT("    /    ")+z.Id.ToUpper();
    p.Txt(x,103.,encabezado,11.45,agua,true,w-247.);
    p.Txt(x,129.,gal?TEXT("Lectura de la imagen"):z.Titulo,16.25,papel,true,w-15.);
    Boton(p,an-235.,96.,102.,32.,TEXT("Ampliar"),TEXT("lupa"),false,11.85,agua);
    Boton(p,an-125.,96.,103.,32.,TEXT("Fuente"),TEXT("fuente"),false,11.85,gris);
    if(pagina){
        const int cantidad=1+z.Partes.Num();
        const double sep=cantidad>6?3.:5.;
        const double paso=(w+sep)/cantidad;
        for(int i=0;i<cantidad;i++){
            FString nombre=i?z.Partes[i-1].Boton:TEXT("Todo");
            Boton(p,x+paso*i,162.,paso-sep,35.,nombre,TEXT("recuadro.")+N(i),i==Zona4D,cantidad>6?10.6:11.85,agua);
        }
        DibujarFoto(p,*this,z,x,203.,w,ht-21.,false);
    }else DibujarFoto(p,*this,z,x,166.,w,ht+16.,false);
    p.Txt(x,fin+8.,z.Autor+TEXT("  ·  ")+z.Anio+TEXT("   /   ")+z.Figura+TEXT("   /   ")+z.Licencia,11.2,tenue,false,w);
    p.Txt(x,fin+40.,TEXT("DÓNDE MIRAR"),11.6,agua,true,w);
    double yy=p.Parrafo(x,fin+62.,w,parte?parte->Pista:z.Pista,13.35,papel,3)+10.;
    p.Txt(x,yy,TEXT("CÓMO SE RELACIONAN"),11.45,agua,true,w);
    yy=p.Parrafo(x,yy+22.,w,parte?parte->Relacion:z.Relacion,13.05,papel,3)+8.;
    if(gal){
        p.Parrafo(x,yy,w,z.Limite,12.25,ambar,2);
        p.Txt(x,y-30.,TEXT("La pieza 3D y la muestra corresponden a cuerpos diferentes."),11.6,gris,false,w);
    }else if(pagina){
        const double col=(w-16.)/3.;
        Boton(p,x,y-51.,col,38.,pagina==1?TEXT("‹    Última"):TEXT("‹    Anterior"),TEXT("previa"),false,12.55);
        Boton(p,x+col+8.,y-51.,col,38.,TEXT("Ver pieza 3D"),TEXT("vinculo"),false,12.55,gris);
        Boton(p,x+2.*(col+8.),y-51.,col,38.,pagina==Datos->Lecturas.Num()?TEXT("Volver al inicio"):TEXT("Siguiente    ›"),TEXT("siguiente"),true,12.5,agua);
    }else{
        Boton(p,x,y-51.,61.,38.,TEXT("‹"),TEXT("previa"),false,18.);
        Boton(p,x+72.,y-51.,w-144.,38.,TEXT("Ver la pieza de referencia en 3D"),TEXT("vinculo"),false,12.3,agua);
        Boton(p,x+w-61.,y-51.,61.,38.,TEXT("›"),TEXT("siguiente"),false,18.);
    }
    const double by=fi+14.;
    if(gal){
        p.Txt(25.,by+4.,TEXT("MODELO DE REFERENCIA    /    ")+FString::FromInt(z.Pieza),11.4,agua,true,o.PW-38.);
        p.Txt(25.,by+32.,TEXT("Arrastrá para girar. Usá la rueda para acercarte."),14.,papel,false,o.PW-35.);
    }else{
        FString modelo=Campo?TEXT("RECONSTRUCCIÓN DIDÁCTICA    /    CAPAS ILUSTRATIVAS"):TEXT("ATLAS    /    ESTRUCTURAS AISLADAS");
        if(serie)modelo=serie==4?TEXT("TRAYECTO DEL MODELO    /    TERMOGRAFÍA DE OTRO CASO"):TEXT("ORIENTACIÓN DEL MODELO    /    ECOGRAFÍA DE OTRO CORAZÓN");
        if(pagina)modelo=pagina==5?TEXT("ASTRA A LA IZQUIERDA    /    CASO 9 A LA DERECHA    /    PERSONAS DIFERENTES"):TEXT("MODELO DE ASTRA    /    ESTUDIO PUBLICADO    /    COMPARACIÓN POR ANATOMÍA");
        p.Txt(22.,by+2.,modelo,11.3,Campo?ambar:agua,true,o.PW-40.);
        const TCHAR* ayuda[]={TEXT("Seguí la rama de la subclavia izquierda hasta el corazón. Cambiá a Pared torácica para ubicar su trayecto original."),
        TEXT("La arteria desciende junto al esternón, cerca de la vena. La vena izquierda y las ramas pequeñas están ilustradas."),
        TEXT("Seguí la descendente anterior sobre el corazón. En la próxima vista, ella recibe la sangre que llega por el puente."),
        TEXT("El injerto sigue unido a la subclavia. Su otro extremo se conecta a la coronaria más allá del estrechamiento.")};
        FString t=ayuda[Vista];
        if(Vista==General&&Campo&&!Etapa)t=TEXT("El separador mantiene abierto el tórax. La pared tapa el origen del injerto. Levantá las capas para seguirlo hasta la subclavia izquierda.");
        if(maniobra&&Instrumento)t=Hallado>0?(Vista==Toracica?TEXT("Observá el vaso rosado y la vena más oscura. En este modelo la vena es ilustrativa. Girá o restaurá la cubierta."):TEXT("La coronaria recorre el surco. Compará su posición con la vista de la unión. Podés deshacer el último movimiento.")):
            TEXT("Arrastrá el tejido hacia los lados para ver qué cubre. Usá «Demostración» para ver el movimiento y «Restaurar» para repetirlo.");
        if(serie==1)t=TEXT("El soporte rodea la unión. Elegí «A lo largo» para retirar la sonda ilustrativa y mirar el plano sin obstáculos.");
        if(serie==2)t=TEXT("La línea turquesa sigue la coronaria. Elegí «De través» para girar el plano sobre la misma unión y comparar las ecografías.");
        if(serie==3)t=TEXT("El plano corta la coronaria de través. Cambió la orientación de la imagen. El vaso y la conexión siguen en su sitio.");
        if(serie==4)t=TEXT("Los guiones turquesa indican el eje oculto del modelo. Apartá la cubierta y compará. La temperatura de la foto pertenece al caso publicado.");
        if(serie&&!ConMarcas)t=TEXT("Marcas ocultas. Intentá ubicar la arteria por sus vecinas. Volvé a pulsar N para ver el trazado.");
        if(pagina==1)t=TEXT("Elegí Pared y Arterias sobre la figura. En el modelo, buscá el origen de la torácica interna izquierda junto al esternón.");
        if(pagina==2)t=TEXT("Seguí A, B, C y D. Después compará Atlas y Campo con Tab para ver qué tramo de la coronaria queda oculto.");
        if(pagina==3)t=TEXT("Compará dos momentos del latido en la figura. Los porcentajes marcan tiempo. El corazón de Astra late de forma independiente.");
        if(pagina==4)t=TEXT("En la imagen B mirá la caja torácica. En C buscá la grasa. En el modelo girá el tórax y comprobá qué estructuras quedan delante.");
        if(pagina==5)t=TEXT("Elegí Angiografía, Volumen y Cirugía. Las tres imágenes de la derecha pertenecen al mismo caso. Seguí dónde se unen los vasos.");
        p.Parrafo(22.,by+26.,o.PW-44.,t,14.,papel,2);
    }
    double pieY=by+3.,tres=(w-18.)/3.;
    Boton(p,x,pieY,tres,39.,TEXT("Centrar"),TEXT("centrar"),false,12.5);
    Boton(p,x+tres+9.,pieY,tres,39.,ConMarcas?TEXT("Ocultar marcas"):TEXT("Ver marcas"),TEXT("marcas"),false,12.2);
    Boton(p,x+(tres+9.)*2.,pieY,tres,39.,gal?(z.Estacion>=0?TEXT("Ver en campo"):TEXT("Volver")):TEXT("Disecciones    I"),gal?(z.Estacion>=0?TEXT("vinculo"):TEXT("atras")):TEXT("catalogo"),false,12.55,agua);
    if(!gal){
        p.Txt(x,pieY+48.,TEXT("Rueda   ·   Zoom      Tab   ·   Comparar      G   ·   Clase"),11.25,gris,false,w-177.);
        p.Txt(x+w-172.,pieY+48.,Detener?TEXT("Reanudar     Espacio"):TEXT("Pausar     Espacio"),11.3,gris,false,172.,2);
        p.Hit(x+w-175.,pieY+42.,175.,32.,Codigo(TEXT("fijar")));
    }else p.Txt(x,pieY+47.,TEXT("N    ·    Marcas        F4    ·    Buscar        Esc    ·    Volver"),11.6,gris,false,w,1);
}
void FAstraCampo45::Pintar(P& p){
    using namespace A45;
    if(!Datos||!Datos->Actas.IsValidIndex(Indice)){
        p.Caja(0.,0.,p.W,88.,tinta);
        p.Txt(22.,24.,TEXT("No se pudo cargar el catálogo de láminas."),16.,ambar,true);
        Boton(p,p.W-160.,23.,141.,39.,TEXT("Volver    Esc"),TEXT("salir"));return;
    }
    if(Angio){VerTC(p);return;}
    if(Visita){VerClase(p);return;}
    if(Regiones){VerRegiones(p);return;}
    if(Lupa||Fuente){VerReferencia(p);return;}
    MostrarPrograma(p);
}
bool FAstraCampo45::FotoCorrecta(A& a)const{
    if(!Datos||!Datos->Actas.IsValidIndex(Indice))return false;
    const auto& foto=Datos->Actas[Indice];
    auto* med=a.Operacion->Imagen(foto.Archivo);
    return med&&med->Textura.IsValid()&&med->W>0&&med->H>0&&Datos->Superficie.Contains(foto.Pieza);
}

void FAstraCampo45::VerClase(P& p){
    using namespace A45;
    auto& o=*p.A.Operacion;
    const auto& r=*Visita;const auto& plano=r.Pasos[r.Paso];
    const auto& z=Datos->Actas[Indice];
    const double an=o.An,al=o.Al,fin=al-98.,x=o.PW+23.,w=an-x-23.;
    const bool cine=bool(p.A.Grabador);
    p.Caja(0.,0.,an,86.,tinta);p.Caja(0.,84.,an,2.,surco);
    p.Caja(o.PW-1.,86.,an-o.PW+1.,al-184.,panel);p.Caja(o.PW-1.,86.,1.,al-184.,surco);
    p.Caja(0.,fin,an,98.,tinta);p.Caja(0.,fin,an,1.,surco);
    p.Txt(25.,12.,TEXT("BYPASS CORONARIO    /    EL VIAJE DE LA ARTERIA    /    ")+Dig(r.Paso+1)+TEXT("  DE  ")+Dig(r.Pasos.Num()),12.35,agua,true,an-691.);
    p.Txt(24.,33.,plano.Titulo,24.,papel,true,an-683.);
    if(cine)p.Txt(an-338.,28.,TEXT("ANATOMY   /   ASTRA"),15.,gris,true,311.,2);
    else{
        double b=an-670.;
        Boton(p,b,23.,53.,41.,TEXT("‹"),TEXT("retrocede"),false,17.);
        Boton(p,b+61.,23.,126.,41.,r.Pos>=r.Fin?TEXT("Reiniciar"):r.Pausa?TEXT("Continuar"):TEXT("Pausa"),TEXT("fijar"),true,13.4,agua);
        Boton(p,b+195.,23.,53.,41.,TEXT("›"),TEXT("sigue"),false,17.);
        Boton(p,b+256.,23.,114.,41.,TEXT("Repetir   R"),TEXT("repite"),false,13.);
        if(!r.Sonido.IsEmpty())Boton(p,b+378.,23.,99.,41.,r.Voz?TEXT("Silenciar"):TEXT("Con voz"),TEXT("narrar"),false,12.75);
        Boton(p,b+485.,23.,162.,41.,TEXT("Explorar   Esc"),TEXT("explora"),false,13.3,ambar);
    }
    o.Modelo(p);
    const FString tipo=Campo?TEXT("CAMPO 3D"):TEXT("ATLAS 3D");
    const uint32 color=Campo?ambar:agua;
    p.Caja(21.,105.,119.,34.,tinta,.90f);
    p.Txt(26.,112.,tipo,12.35,color,true,109.,1);
    const double ancho=FMath::Clamp(p.Mide(plano.Orienta,12.45,true)+32.,185.,o.PW-207.);
    p.Caja(o.PW-ancho-22.,105.,ancho,34.,tinta,.9f);
    p.Txt(o.PW-ancho-12.,112.,plano.Orienta,12.45,papel,true,ancho-20.,1);
    p.Txt(x,107.,z.Tipo.ToUpper()+TEXT("    /    ")+z.Id.ToUpper(),12.25,agua,true,w);
    p.Txt(x,133.,z.Titulo,18.25,papel,true,w);
    double bajo=fin-182.;
    DibujarFoto(p,*this,z,x,174.,w,bajo-174.,true);
    p.Txt(x,bajo+8.,z.Autor+TEXT("  ·  ")+z.Anio+TEXT("  /  ")+z.Figura+TEXT("  /  ")+z.Licencia,11.6,gris,false,w);
    p.Txt(x,bajo+43.,TEXT("CLAVE DE LECTURA"),11.9,agua,true,w);
    p.Parrafo(x,bajo+66.,w,plano.Pista,14.25,papel,4);
    p.Txt(x,fin-35.,TEXT("Imagen publicada de otro caso. Reconstrucción ilustrativa."),11.4,ambar,false,w);
    double tam=18.;
    if(p.Mide(plano.Voz,tam,false)>an-126.)tam=17.2;
    bool doble=p.Mide(plano.Voz,tam,false)>an-126.;
    p.Parrafo(62.,fin+(doble?18.:31.),an-124.,plano.Voz,tam,papel,2,true);
    p.Caja(0.,al-4.,an,4.,surco);p.Caja(0.,al-4.,an*(r.Pos/r.Fin),4.,agua);
    if(!cine){
        p.Txt(22.,fin-33.,TintaPuente::Tiempo(r.Pos)+TEXT("   /   ")+TintaPuente::Tiempo(r.Fin),12.8,papel,true,181.);
        p.Txt(210.,fin-33.,TEXT("Espacio    ·    Pausa           ←  →    ·    Anterior y siguiente"),11.95,gris,false,o.PW-241.,2);
    }
}
