#include "AstraCampo45.h"
#include "AstraOperacionTinta.h"
#include "AstraPreguntas.h"
#include "AstraSensorACT.h"
using OP=FAstraOperacion;
void OP::Inicio(P& p){
    using namespace TintaPuente;
    const double x=PW+54.,w=An-x-68.,m=Al*.5;
    p.Caja(PW,0.,An-PW,Al,tinta);
    p.Caja(PW,0.,1.,Al,surco);
    p.Txt(32.,25.,TEXT("ANATOMY     /     ASTRA"),16.,papel,true);
    p.Txt(33.,60.,TEXT("ATLAS HUMANO     ·     3D"),10.5,agua,true);
    p.Txt(36.,Al-53.,TEXT("VISTA ANTERIOR"),11.,gris,true);
    p.Txt(PW-330.,Al-53.,TEXT("BodyParts3D     /     CC BY 4.0"),11.,gris,false,291.,2);
    if(Anclas.Num()){
        const V2 a=Anclas.Last();
        const double r=11.+2.*FMath::Sin(Reloj*7.854);
        Diana(p,a.X,a.Y,agua,r);
        const double q=PW*.72;
        p.Linea2(a.X+r+6.,a.Y,q,a.Y-31.,agua,1.,.85f);
        p.Caja(q,a.Y-32.,6.,3.,agua);
        p.Txt(q+11.,a.Y-47.,TEXT("Corazón"),14.,papel,true,PW-q-23.);
        p.Txt(q+11.,a.Y-20.,TEXT("Tórax"),11.5,gris);
    }
    p.Txt(x,m-319.,TEXT("ELEGÍ UN RECORRIDO"),12.,agua,true);
    p.Txt(x,m-283.,TEXT("El cuerpo en acción"),34.,papel,true,w);
    p.Parrafo(x,m-213.,w,TEXT("Explorá cómo funciona el cuerpo o seguí una intervención en el mismo modelo anatómico."),15.,gris,2);
    auto tarjeta=[&](double y,bool op){
        const uint32 color=op?ambar:agua;
        CajaActiva(p,x,y,w,157.,op?TEXT("op.iniciar"):TEXT("op.cuerpo"),color);
        p.Txt(x+27.,y+22.,op?TEXT("02"):TEXT("01"),13.,color,true);
        p.Txt(x+79.,y+13.,op?TEXT("Operación"):TEXT("Fisiología"),24.,papel,true,w-155.);
        Flecha(p,V2(x+w-68.,y+37.),V2(x+w-35.,y+37.),color,2.,11.);
        p.Txt(x+79.,y+62.,op?TEXT("Bypass coronario con el corazón latiendo"):TEXT("Sistemas, órganos, células y proteínas"),15.,color,true,w-109.);
        p.Parrafo(x+79.,y+99.,w-112.,op?TEXT("Seguí el injerto, leé las mediciones y volvé al punto donde cambió el flujo."):TEXT("Relacioná estructuras y funciones con estudios, enfermedades y fármacos."),13.1,gris,2);
    };
    tarjeta(m-132.,false);
    if(!Q.Nodos.IsEmpty()){
        const double y=m+42.;
        p.Caja(x,y,w,157.,panel);p.Caja(x,y,3.,157.,ambar);
        p.Txt(x+27.,y+21.,TEXT("02"),13.,ambar,true);
        p.Txt(x+79.,y+11.,TEXT("Operación"),24.,papel,true,w-100.);
        p.Txt(x+79.,y+55.,TEXT("Del problema al quirófano y a los monitores"),13.4,gris,false,w-88.);
        p.Boton(x+22.,y+91.,w*.45,47.,TEXT("Corazón   ·   Bypass"),TEXT("op.iniciar"),false,14.,ambar);
        p.Boton(x+w*.45+33.,y+91.,w*.55-55.,47.,TEXT("Estómago   ·   Manga     Q"),TEXT("op.quirofano"),true,14.);
    }else tarjeta(m+42.,true);
    p.Boton(x,m+229.,260.,43.,TEXT("Mapa de la operación     Tab"),TEXT("op.mapa"),false,12.,ambar);
    p.Boton(x+274.,m+229.,w-274.,43.,TEXT("Buscar en el atlas     F4"),TEXT("op.buscar"),false,12.,agua);
    FAstraCampo45::BotonesInicio(p,x,m+291.,w);
    p.Parrafo(x,Al-76.,w,TEXT("Para estudiar anatomía y fisiología. Las simulaciones ilustran principios generales y requieren supervisión docente para su uso clínico."),11.,tenue,2);
}
void OP::Modelo(P& p){
    using namespace TintaPuente;
    const bool cine=Cine(p);
    const double arriba=PY-.5*PH,abajo=PY+.5*PH;
    const auto& regs=p.A.E.Rotulos;
    if(!cine)p.Hit(0.,arriba,PW,PH,TEXT("op.rotar"));
    const double baseY=abajo-48.;
    if(Etiquetas){
        struct Eti{int32 I;double Y;V2 A;};
        for(int lado:{-1,1}){
            const bool iz=lado<0;
            TArray<Eti> lista;
            for(int i=0;i<regs.Num()&&i<Anclas.Num();i++){
                const auto& v=regs[i];
                const V2 pt=Anclas[i];
                if((v.Lado<0)!=iz||pt.X<8.||pt.X>PW-7.||pt.Y<arriba+9.||pt.Y>baseY-3.)continue;
                const double alto=FMath::Clamp(v.Altura*PH/AltoCM,-PH*.16,PH*.16);
                lista.Add(Eti{i,pt.Y-alto,pt});
            }
            lista.StableSort([](const Eti& i,const Eti& j){return i.A.Y<j.A.Y;});
            const double tope=baseY-(Campo45?(Campo45->Vista==FAstraCampo45::Coleccion?112.:84.):25.),min=arriba+(Campo45?(Campo45->Vista==FAstraCampo45::Coleccion?101.:92.):31.),sep=FMath::Min(48.,(tope-min)/FMath::Max(1,lista.Num()-1));
            double prev=min-sep;
            for(int j=0;j<lista.Num();j++){
                auto& dato=lista[j];
                const auto& rot=regs[dato.I];const V2 a=dato.A;
                const double yt=FMath::Clamp(dato.Y,prev+sep,tope-(lista.Num()-1-j)*sep);
                prev=yt;
                const double t=cine?12.35:12.05;
                const double ancho=FMath::Clamp(p.Mide(rot.Texto,t,true)+24.,58.,PW*.304);
                const double x=iz?16.:PW-ancho-16.;
                const uint32 color=rot.Color?rot.Color:agua;
                const bool activo=(!Campo45&&Pieza==dato.I)||(!cine&&Dentro(p,x,yt-18.,ancho,36.));
                const double hasta=iz?x+ancho:x;
                p.Linea2(a.X,a.Y,hasta,yt,0x01070A,2.5,.61f);
                p.Linea2(a.X,a.Y,hasta,yt,color,activo?1.9:1.1,.93f);
                Punto(p,a.X,a.Y,color,activo?4.5:3.2);
                p.Caja(x,yt-17.,ancho,34.,activo?0x233F4B:0x071420,.95f);
                p.Caja(iz?x:x+ancho-3.,yt-17.,3.,34.,color);
                p.Txt(x+10.,yt-10.2,rot.Texto,t,activo?color:papel,true,ancho-20.,1);
                if(!cine)p.Hit(x,yt-18.,ancho,36.,TEXT("op.pieza.")+FString::FromInt(dato.I));
            }
        }
    }
    if(ClaseQ||ClaseT||ClasePiel||Campo45)return;
    if(Anclas.Num()==regs.Num()+6){
        int indice=EcoAbierta()?Eco.Vista.Parte:Parte;
        if(indice<0&&Es(TEXT("plano")))indice=Frase<4?0:Frase==4?1:Frase==5?2:3;
        if(indice>=0&&indice<6){
            const auto& pt=Anclas[regs.Num()+indice];
            if(pt.X>15.&&pt.X<PW-15.&&pt.Y>arriba+14.&&pt.Y<baseY-3.)Diana(p,pt.X,pt.Y,ambar,18.);
        }
    }
    const bool tono=Enlace<0&&N().Modelo==TEXT("tono");
    FString fuente=tono?TEXT("Mecanismo ilustrado"):N().Modelo==TEXT("organos")?TEXT("Atlas y modelo funcional"):Es(TEXT("cuerpo"))&&Local<1.75?TEXT("BodyParts3D   /   CC BY 4.0"):TEXT("Reconstrucción 3D");
    if(tono&&Es(TEXT("moleculas")))fuente=U<.24?TEXT("RCSB PDB    /    4FR8    ·    ALDH2"):U<.72?TEXT("RCSB PDB    /    6JT2    ·    Ciclasa"):TEXT("RCSB PDB    /    4Z07    ·    PKG");
    if(Enlace<0&&Es(TEXT("esternon"))&&U>=.58&&U<.9)fuente=TEXT("Hueso en transparencia");
    if(Es(TEXT("segmento"))||Es(TEXT("latido"))||Es(TEXT("plano")))fuente=TEXT("Plano del modelo   /   75 latidos por minuto");
    if(Es(TEXT("reevaluacion")))fuente=TEXT("Referencia anatómica   /   ECG inicial de Vyas");
    if(Enlace>=0)fuente=Enlace==1?TEXT("Corte ideal del tramo de estudio"):Enlace==5?TEXT("Sensor de flujo   /   Simulación"):Enlace>=2?TEXT("Atlas   /   Modelo circulatorio"):TEXT("Unión de las dos vías   /   Simulación");
    if(Enlace==2&&CorteRed&&Vivo.U.Acoplar){
        // Volumen del circuito, en fase con la geometría. Escala idéntica en ambos ensayos.
        namespace Red=AstraOrganosEnRed;
        constexpr double ciclo=AstraCircuitoPuente::Periodo;
        const auto& r=ResultadoCiclo;
        const double alto=104.,w=FMath::Min(219.,PW*.259),x=17.,y=arriba+18.;
        p.Caja(x,y,w,alto,0x071823,.94f);
        p.Txt(x+12.,y+8.,TEXT("VENTRÍCULO IZQUIERDO"),11.,agua,true,w-24.);
        const double v=Red::Volumen(r,Reloj);
        p.Txt(x+12.,y+27.,Num(v,0)+TEXT(" mL"),16.5,papel,true,w*.58);
        p.Txt(x+w*.55,y+31.,TEXT("0,8 s"),11.,gris,false,w*.45-12.,2);
        const double l=x+12.,ancho=w-24.,pie=y+alto-10.;
        const auto altura=[pie](double a){return pie-42.*FMath::Clamp(a/200.,0.,1.);};
        p.Caja(l,pie,ancho,1.,surco);
        p.Caja(l,altura(100.),ancho,1.,surco,.7f);
        const double t=Reloj/ciclo-FMath::FloorToDouble(Reloj/ciclo);
        constexpr int32 divisiones=84;
        for(int32 i=0;i<divisiones;i++){
            const double u=i/double(divisiones),z=(i+1)/double(divisiones);
            p.Linea2(l+ancho*u-.38,altura(Red::Volumen(r,ciclo*u)),l+ancho*z+.38,altura(Red::Volumen(r,ciclo*z)),u<t?agua:0x659CA5,2.2);
        }
        p.Caja(l+t*ancho-1.,y+51.,1.6,43.,ambar,.83f);
        Punto(p,l+t*ancho,altura(v),ambar,3.8);
        fuente=TEXT("Modelo   /   Lleno ≈ ")+Num(r.VTD,0)+TEXT(" mL    ·    Al final ≈ ")+Num(r.VTS,0)+TEXT(" mL");
    }
    const int actGrupo=Enlace<0&&Es(TEXT("heparina"))?AstraSensorACT::Grupo(Local):0;
    if(actGrupo==1)fuente=p.A.E.Piel[0].V.IsEmpty()?TEXT("PDB 1TB6   /   Estructura no disponible"):TEXT("PDB 1TB6  ·  Rayos X, 2,5 Å  ·  Li y cols., 2004");
    if(actGrupo==2)fuente=TEXT("Corte del aparato    ·    Tiempo ilustrativo");
    if(ClaseAbdomen)fuente=TEXT("Atlas 3D   /   Desplazamiento ilustrativo");
    if(Lector.Activa())fuente=Lector.Gong?TEXT("Atlas    ·    Latido independiente del registro"):Lector.Pared?TEXT("Capa media    ·    Esquema sin escala"):Lector.Angio()?TEXT("Ejemplo de calibre    ·    Sin ajuste al caso"):TEXT("Territorio anatómico    ·    Atlas");
    if(Enlace<0&&!Lector.Activa()&&GrupoEstudio())fuente=Narrado.Grupo==0?TEXT("Aporte nativo interrumpido    /    Simulación"):TEXT("Vía nativa abierta   ·   Simulación a velocidad 1/6");
    if(Lector.Activa()&&GrupoEstudio())fuente=Estudio.Retroceso>0.?TEXT("REBOBINANDO   /   Inicio de la comparación"):TEXT("Modelo    /    Un ciclo de 0,95 s a velocidad 1/6");
    if(EcoAbierta())fuente=Eco.Vista.Plano==0?TEXT("Perfil del atlas    /    Orientación anatómica"):TEXT("Modelo   ·   75 latidos/min   ·   Ritmo independiente");
    if(EcoAbierta()&&Eco.Vista.SalidaVI>=0.)fuente=Eco.Vista.SalidaVI>.698?TEXT("Modelo   ·   Desde la raíz aórtica"):TEXT("Modelo   ·   Salida del ventrículo izquierdo");
    if(EnRetorno||MomentoVuelta>=0.||VueltaRed>=0.)fuente=TEXT("REBOBINANDO   /   Vuelta a la referencia");
    if(!cine&&TienePiel())p.Boton(14.,baseY,353.,37.,TEXT("Piel    ·    ¿Por qué sangra?     H"),TEXT("op.piel"),false,12.7,agua);
    else if(!cine&&TieneTrayecto())p.Boton(14.,baseY,337.,37.,TEXT("¿De dónde viene el puente?     T"),TEXT("op.trayecto"),false,12.4,agua);
    else{
        if(TieneTrayecto()&&MomentoVuelta<0.&&!EnRetorno){
            if(Es(TEXT("mamaria")))fuente=TEXT("Mamaria izquierda   /   Cara interna del pecho");
            if(Es(TEXT("conducto")))fuente=TEXT("Origen fijo   /   Extremo móvil en turquesa");
            if(Es(TEXT("dos_vias")))fuente=TEXT("Puente   /   Viene de la subclavia izquierda");
        }
        p.Caja(14.,baseY,394.,37.,0x06121C,.90f);
        p.Txt(26.,baseY+9.,fuente,11.7,EnRetorno||MomentoVuelta>=0.?ambar:gris,true,371.);
    }
    if(actGrupo!=2&&!ClaseAbdomen&&(Lector.Activa()?(Lector.Gong||!Lector.Angio()):(!tono||Es(TEXT("moleculas"))))&&AltoCM>0.){
        const double cm=AltoCM*83./PH;
        const double exp=FMath::Pow(10.,FMath::FloorToDouble(FMath::LogX(10.,cm)));
        const double barra=exp*(cm/exp>=5.?5.:cm/exp>=2.?2.:1.);
        const double l=barra*PH/AltoCM,x=PW-83.;
        const FString distancia=barra>=1.?Num(barra,0)+TEXT(" cm"):barra>=.1?Num(barra*10.,0)+TEXT(" mm"):barra>=.0001?Num(barra*1.e4,0)+TEXT(" µm"):barra>=1.e-7?Num(barra*1.e7,0)+TEXT(" nm"):Num(barra*1.e8,barra<1.e-8?1:0)+TEXT(" Å");
        p.Caja(x-63.,baseY-8.,126.,47.,0x06121C,.90f);
        p.Txt(x-53.,baseY-4.,TEXT("≈ ")+distancia,11.,papel,true,106.,1);
        p.Caja(x-l*.5,baseY+26.,l,2.,papel);
        p.Caja(x-l*.5,baseY+21.,2.,7.,papel);p.Caja(x+l*.5-2.,baseY+21.,2.,7.,papel);
    }
    if(!cine){
        p.Boton(PW-365.,baseY,110.,36.,TEXT("Rótulos   N"),TEXT("op.rotulos"),false,11.3,Etiquetas?agua:gris);
        p.Boton(PW-249.,baseY,95.,36.,TEXT("Centrar"),TEXT("op.centrar"),false,11.3);
        if(ClaseAbdomen)p.Boton(PW-148.,baseY,132.,36.,TEXT("Fuentes"),TEXT("op.gas.fuentes"),false,11.9,azul);
    }
}


void OP::Trazar(P& p){
    using namespace TintaPuente;
    if(!Pasos.IsValidIndex(Actual))return;
    if(Campo45){Campo45->Pintar(p);return;}
    if(ClasePiel){MostrarPiel(p);return;}
    if(ClaseT){MostrarTrayecto(p);return;}
    if(ClaseQ){MostrarQuirofano(p);return;}
    if(ClaseEco){MostrarGuiaEco(p);if(Panel==TEXT("buscar")||Panel==TEXT("figuras"))Paneles(p);return;}
    if(Lector.Activa()){if(EsEco())MostrarEco(p);else if(GrupoEstudio())MostrarEstudio(p);else MostrarCaso(p);return;}
    if(Portada()){Inicio(p);Paneles(p);return;}
    if(ClaseAbdomen){PintarAbdomen(p);if(Panel==TEXT("buscar")||Panel==TEXT("figuras"))Paneles(p);return;}
    if(Enlace>=0){if(Demostracion)MostrarPractica(p);else Red(p);if(Panel==TEXT("buscar")||Panel==TEXT("figuras"))Paneles(p);return;}
    const bool cine=Cine(p);
    auto& a=p.A;
    const auto& n=N();const auto& cap=a.Cap();
    if(EfectosActivos()&&!cine){DibujarEfectos(p);return;}
    const bool principal=n.Principal();
    const double y0=PY-.5*PH,y1=PY+.5*PH;
    const uint32 col=principal?agua:ambar;
    const auto* etapa=PorID.Find(n.Padre);
    const auto& padre=etapa?Pasos[*etapa]:n;
    p.Caja(0.,0.,An,y0,tinta);
    p.Caja(0.,y0-1.,An,1.,surco);
    p.Caja(0.,y0-2.,An*(padre.Local+1.)/Principal.Num(),2.,col);
    const FString serie=TEXT("BYPASS CORONARIO    /    ")+n.Grupo.ToUpper()+TEXT("    /    ")+Dig(padre.Local+1)+TEXT(" DE ")+Dig(Principal.Num());
    p.Txt(24.,cine?6.:11.,serie,11.1,col,true,PW-45.);
    p.Txt(24.,cine?24.:33.,n.Nombre,cine?21.5:23.5,papel,true,PW-49.);
    if(cine){
        if(principal){
            p.Txt(PW+22.,10.,TEXT("RECORRIDO PRINCIPAL"),11.,col,true,An-PW-253.);
            const bool propia=Grafica()||EsSistema()||n.Modelo==TEXT("via")||Es(TEXT("plano"))||Es(TEXT("latido"))||Es(TEXT("control"));
            const FString clave=propia?n.Pregunta:TEXT("Frase   ")+Dig(Frase+1)+TEXT("  /  ")+Dig(cap.Frases.Num())+TEXT("      ·      ")+Tiempo(a.Tiempo)+TEXT("   /   ")+Tiempo(cap.Duracion);
            p.Txt(PW+22.,31.,clave,13.5,gris,false,An-PW-63.);
        }else{
            p.Txt(PW+22.,10.,TEXT("DESVÍO    /    ")+n.Rama.ToUpper()+TEXT("    ")+Dig(n.Local+1)+TEXT(" / ")+Dig(n.Total),11.,col,true,An-PW-243.);
            p.Txt(PW+22.,31.,TEXT("Desde «")+padre.Nombre+TEXT("»"),14.,gris,false,An-PW-54.);
        }
        p.Txt(An-228.,10.,TEXT("ANATOMY   /   ASTRA"),11.,tenue,true,200.,2);
    }else{
        if(EnLecturaRelacionada()){
            if(const int32* padreDeEfecto=PorID.Find(Pila.Last().Id))
                p.Boton(PW+18.,2.,An-PW-243.,31.,TEXT("‹    Volver a ")+Pasos[*padreDeEfecto].Nombre+TEXT("    Esc"),TEXT("op.volver"),false,11.6,ambar);
        }else p.Txt(PW+18.,12.,principal?TEXT("RECORRIDO PRINCIPAL"):TEXT("DESVÍO    /    ")+n.Rama.ToUpper()+TEXT("    ")+Dig(n.Local+1)+TEXT(" / ")+Dig(n.Total),11.,col,true,An-PW-255.);
        p.Txt(An-220.,12.,TEXT("ANATOMY   /   ASTRA"),10.9,gris,true,196.,2);
        const double w=(An-PW-59.)/5.;
        auto nav=[&](int k,const FString& txt,const FString& cmd,bool res=false){
            p.Boton(PW+18.+k*(w+6.),39.,w,37.,txt,cmd,res,11.6);
        };
        nav(0,TEXT("Inicio"),TEXT("op.inicio"));nav(1,TEXT("Mapa   Tab"),TEXT("op.mapa"),true);
        nav(2,TEXT("Fisiología   F2"),TEXT("op.fisio"));
        nav(3,TEXT("Fuentes"),TEXT("op.fuentes"));nav(4,TEXT("Buscar   F4"),TEXT("op.buscar"));
    }
    Modelo(p);
    if(EsPasoBorde())MostrarBorde(p);
    else if(PanelPared())MostrarPared(p);
    else{
        p.Caja(PW,y0,An-PW,PH,panel);
        p.Caja(PW,y0,1.,PH,surco);
        Lectura(p,PW+24.,y0+19.,An-PW-48.,PH-38.);
    }
    p.Caja(0.,y1,An,Al-y1,tinta);
    p.Caja(0.,y1,An,1.,surco);
    const double tam=cine?17.:15.8;
    const double ancho=An-104.;
    const bool dos=p.Mide(cap.Frases[Frase],tam)>ancho-8.;
    if(!Manual)p.Parrafo(52.,y1+(cine?(dos?13.:28.):(dos?9.:21.)),ancho,cap.Frases[Frase],tam,papel,2,true);
    else{
        p.Txt(29.,y1+13.,TEXT("EXPLORACIÓN LIBRE"),12.,ambar,true,224.);
        p.Txt(29.,y1+35.,Fijo?TEXT("Tiempo detenido"):TEXT("Modelo en marcha"),11.8,gris);
        p.Txt(262.,y1+23.,Estado.IsEmpty()?TEXT("La voz está en pausa. Podés comparar el cambio o volver a la lección."):Estado,14.2,papel,false,An-585.);
        p.Boton(An-296.,y1+11.,266.,42.,TEXT("Volver a la narración"),TEXT("op.reanudar"),true,13.);
    }
    if(cine){
        p.Caja(0.,Al-3.,An*(Frase+FMath::Clamp(Local-Frase,0.,1.))/cap.Frases.Num(),3.,col);
    }else{
        const double pos=FMath::Clamp(a.Tiempo/cap.Duracion,0.,1.);
        p.Txt(23.,Al-95.,Tiempo(a.Tiempo),12.,papel,true);
        p.Txt(An-88.,Al-95.,Tiempo(cap.Duracion),12.,gris,true,66.,2);
        Barra(p,95.,Al-83.,An-190.,TEXT("op.tiempo"),pos,col);
        for(double t:cap.Inicio)if(t>0.&&FMath::Abs(t/cap.Duracion-pos)>.009)p.Caja(94.+(An-190.)*t/cap.Duracion,Al-88.,2.,10.,gris);
        const double uy=Al-60.;
        double xx=22.;
        auto b=[&](double w,const FString& txt,const FString& cmd,bool act=false,uint32 color=papel){
            p.Boton(xx,uy,w,43.,txt,cmd,act,11.65,color);xx+=w+7.;
        };
        b(119.,principal&&Pila.IsEmpty()?TEXT("Inicio   Esc"):TEXT("Volver   Esc"),TEXT("op.volver"));
        b(86.,TEXT("Anterior"),TEXT("op.ant"));
        b(121.,(Manual?Fijo:a.Pausa)?TEXT("Continuar"):TEXT("Pausa"),TEXT("op.pausa"),true);
        b(109.,n.Despues.IsEmpty()?principal?TEXT("Ver mapa"):TEXT("Volver al paso"):TEXT("Siguiente"),TEXT("op.sig"));
        b(133.,TEXT("Rebobinar   R"),TEXT("op.rebobinar"),false,ambar);
        b(90.,a.Voz?TEXT("Con voz"):TEXT("Sin voz"),TEXT("op.voz"),false,a.Voz?agua:gris);
        b(114.,Auto?TEXT("Automático"):TEXT("Paso a paso"),TEXT("op.auto"),false,Auto?agua:gris);
        b(134.,TEXT("Anatomía   F3"),TEXT("op.anatomia"));
        b(158.,TEXT("Conexiones   F5"),TEXT("op.red"),false,azul);
        const double derecha=An-24.;
        const bool desvios=padre.Ramas.Num()>0;
        const bool conEfectos=Efectos.Contains(n.Id);
        p.Boton(xx,uy,(derecha-xx)*(desvios?.478:1.),43.,conEfectos?TEXT("Efectos   E"):TEXT("Ficha del paso"),conEfectos?TEXT("op.efectos"):TEXT("op.detalle"),false,12.,agua);
        if(desvios){
            const double desde=xx+(derecha-xx)*.478+7.;
            p.Boton(desde,uy,derecha-desde,43.,TEXT("Explorar desvíos     /    ")+FString::FromInt(padre.Ramas.Num()),TEXT("op.desvios"),false,12.,ambar);
            p.Caja(desde,uy,3.,43.,ambar);
        }
    }
    Paneles(p);
}
void OP::Paneles(P& p){
    if(Panel.IsEmpty()||TintaPuente::Cine(p))return;
    p.A.Areas.Reset();
    p.Caja(0.,0.,p.W,p.H,0x020910,.88f);
    p.Hit(0.,0.,p.W,p.H,TEXT("op.cerrar"));
    if(Panel==TEXT("mapa"))Mapa(p);
    else if(Panel==TEXT("figuras"))PresentarFiguras(p);
    else Informacion(p);
}

void OP::Informacion(P& p){
    using namespace TintaPuente;
    const auto& cap=p.A.Cap();
    const auto& q=N();
    const double w=FMath::Min(p.W-150.,1290.),x=(p.W-w)*.5,h=796.,y=(p.H-h)*.5;
    const double l=x+35.,an=w-70.;
    p.Caja(x,y,w,h,panel);
    p.Caja(x,y,w,3.,agua);p.Hit(x,y,w,h,TEXT("op.nada"));
    const bool fuentes=Panel==TEXT("fuentes"),buscar=Panel==TEXT("buscar"),detalle=Panel==TEXT("detalle");
    const bool guia=buscar&&!Propuesta&&TieneTrayecto();
    const double anchoTitulo=buscar?w-(guia?646.:455.):w-265.;
    const FString desde=Propuesta||Portada()?FString(TEXT("ATLAS   /   ÍNDICE LOCAL")):TEXT("DESDE   /   ")+cap.Titulo.ToUpper();
    p.Txt(l,y+21.,buscar?desde:TEXT("BYPASS CORONARIO   /   ")+q.Grupo.ToUpper(),12.,agua,true,anchoTitulo);
    p.Txt(l,y+46.,buscar?TEXT("Buscar en el atlas"):fuentes?TEXT("Fuentes de la etapa"):detalle?q.Nombre:Panel==TEXT("anatomia")?TEXT("Ubicar en el cuerpo"):TEXT("¿Qué querés poner a prueba?"),23.,papel,true,anchoTitulo);
    p.Boton(x+w-205.,y+25.,172.,44.,TEXT("Cerrar     Esc"),TEXT("op.cerrar"),true,13.);
    p.Caja(l,y+100.,an,1.,surco);
    if(buscar){
        if(guia)p.Boton(x+w-611.,y+25.,189.,44.,TEXT("Origen del injerto    ›"),TEXT("op.trayecto"),false,12.8,agua);
        if(!Figuras.IsEmpty())p.Boton(x+w-410.,y+25.,193.,44.,TEXT("Leer las figuras"),TEXT("op.fig.abrir"),false,13.,agua);
        p.Caja(l,y+120.,an-413.,63.,0x020B13);
        p.Caja(l,y+181.,an-413.,2.,agua);
        if(Texto.IsEmpty())p.Txt(l+16.,y+139.,TEXT("Preguntá o escribí un minuto del bypass, por ejemplo 11:47."),13.3,gris,false,an-437.);
        else p.Parrafo(l+15.,y+128.,an-442.,Texto+TEXT(" |"),11.95,papel,2);
        p.Boton(l+an-396.,y+121.,136.,61.,TEXT("Buscar"),TEXT("op.enviar"),!Propuesta,13.);
        p.Boton(l+an-250.,y+121.,250.,61.,TEXT("Comprobar propuesta"),TEXT("op.propuesta"),Propuesta,13.);
        if(FAstraPreguntas::Pintar(*this,p,l,y,an))return;
        if(!Dudas||Dudas->Banco.IsEmpty())
        p.Txt(l,y+197.,Estado.IsEmpty()?TEXT("El tiempo de la edición integrada abre la frase en el modelo. Para buscar un tema, escribí con tus palabras."):Estado,12.5,ambar,false,an);
        if(Busca.Resultados.IsEmpty()&&!Busca.Ocupada()){
            p.Txt(l,y+293.,TEXT("Cómo usar el índice"),19.,papel,true);
            Ficha(p,l,y+357.,an*.49,160.,TEXT("PARA ESTUDIAR"),TEXT("Preguntá con tus palabras. Elegí un resultado para ver el modelo, la evidencia y el contexto que le dan sentido."),agua,15.);
            Ficha(p,l+an*.51,y+357.,an*.49,160.,TEXT("PARA AMPLIAR EL ATLAS"),TEXT("Describí el procedimiento que querés agregar. Revisá primero qué partes ya están representadas y qué relaciones faltan."),ambar,15.);
        }
        for(int32 j=0;j<FMath::Min(Busca.Resultados.Num(),6);j++){
            const auto& r=Busca.Resultados[j];
            const double yj=y+236.+j*86.;
            const bool by=r.Comando.StartsWith(TEXT("bypass "));
            const int practica=PracticaDe(r);
            const int32 il=FiguraDe(r);
            const double fila=an-((practica||il!=INDEX_NONE)?197.:0.);
            CajaActiva(p,l,yj,fila,79.,TEXT("op.hallado.")+FString::FromInt(j),by?ambar:agua);
            if(practica>0){
                const double u=l+fila+9.;
                p.Caja(u,yj,188.,79.,0x102B34);
                p.Txt(u+3.,yj+9.,TEXT("PRÁCTICA RELACIONADA"),10.6,agua,true,182.,1);
                p.Boton(u+8.,yj+31.,172.,39.,FString(NombrePractica(practica))+TEXT("    ›"),TEXT("op.practicar.")+FString::FromInt(j),false,12.4,agua);
            }
            else if(il!=INDEX_NONE){
                const double u=l+fila+9.;
                p.Caja(u,yj,188.,79.,0x102B34);
                p.Txt(u+4.,yj+9.,TEXT("LECTURA DE LA FIGURA"),10.6,agua,true,180.,1);
                p.Boton(u+8.,yj+31.,172.,39.,TEXT("Ver evidencia    ›"),TEXT("op.fig.leer.")+FString::FromInt(j),false,12.4,agua);
            }
            p.Txt(l+16.,yj+8.,by?TEXT("OPERACIÓN"):TEXT("FISIOLOGÍA"),11.1,by?ambar:agua,true,126.);
            p.Txt(l+16.,yj+31.,r.Nivel,10.8,gris,false,128.);
            p.Txt(l+165.,yj+7.,r.Titulo,14.,papel,true,fila-204.);
            const FString& resumen=il!=INDEX_NONE?r.LeyendaOperacion:(r.TextoRelato.IsEmpty()?r.Pregunta:r.TextoRelato);
            p.Parrafo(l+165.,yj+33.,fila-220.,resumen,11.45,gris,2);
            Flecha(p,V2(l+fila-45.,yj+39.),V2(l+fila-23.,yj+39.),by?ambar:agua);
        }
        return;
    }
    if(Panel==TEXT("anatomia")){
        p.Txt(l,y+126.,q.Nombre,17.,papel,true,an);
        p.Txt(l,y+163.,TEXT("Seleccioná una estructura para abrir su ficha del atlas. Con F2 volvés al mismo instante de la operación."),13.1,gris,false,an);
        for(int j=0;j<q.Piezas.Num()&&j<6;j++){
            const double yj=y+218.+j*80.;
            const FString nom=q.Organos.IsValidIndex(j)?q.Organos[j]:TEXT("Ver pieza en el cuerpo");
            CajaActiva(p,l,yj,an,67.,TEXT("op.atlas.")+FString::FromInt(j),azul);
            p.Txt(l+19.,yj+23.,TEXT("PIEZA   ")+FString::FromInt(q.Piezas[j]),12.,azul,true,129.);
            p.Txt(l+174.,yj+20.,nom,15.6,papel,true,an-276.);
            Flecha(p,V2(l+an-72.,yj+33.),V2(l+an-33.,yj+33.),agua,1.75,10.);
        }
        p.Txt(l,y+h-61.,TEXT("La identificación corresponde al atlas de referencia. Los cortes y los movimientos de la operación son reconstrucciones."),12.2,ambar,false,an);
        return;
    }
    if(fuentes){
        p.Txt(l,y+127.,q.Nombre,17.,papel,true,an);
        p.Txt(l,y+163.,TEXT("Seleccioná una publicación para copiar su enlace. La lectura de la etapa permanece en pausa."),13.3,gris,false,an);
        for(int j=0;j<cap.Fuentes.Num()&&j<5;j++){
            const double yj=y+219.+j*91.;
            CajaActiva(p,l,yj,an,78.,TEXT("op.fuente.")+FString::FromInt(j),agua);
            p.Txt(l+21.,yj+13.,Dig(j+1),14.,agua,true);
            p.Txt(l+76.,yj+9.,cap.Fuentes[j],14.5,papel,true,an-264.);
            p.Txt(l+76.,yj+42.,cap.Urls[j],11.6,gris,false,an-264.);
            p.Txt(l+an-173.,yj+27.,TEXT("Copiar enlace"),12.7,agua,true,145.,2);
        }
        p.Txt(l,y+h-85.,Estado.IsEmpty()?TEXT("Los casos clínicos citados pertenecen a personas distintas del modelo."):Estado,13.,ambar,true,an);
        return;
    }
    if(detalle){
        p.Txt(l,y+123.,q.Pregunta,18.,papel,true,an);
        const double mitad=an*.49;
        Ficha(p,l,y+193.,mitad,132.,TEXT("01    /    QUÉ CAMBIA"),q.Entrada,agua,15.);
        Ficha(p,l+an-mitad,y+193.,mitad,132.,TEXT("02    /    CON QUÉ SE OBSERVA"),q.Instrumento,azul,15.);
        Ficha(p,l,y+343.,an,136.,TEXT("03    /    QUÉ PODEMOS OBSERVAR"),q.Resultado,agua,15.);
        Ficha(p,l,y+496.,an,136.,TEXT("04    /    HASTA DÓNDE LLEGA ESA CONCLUSIÓN"),q.Limite,ambar,15.);
        p.Boton(l,y+668.,239.,46.,TEXT("Abrir fisiología     F2"),TEXT("op.fisio"),true,13.);
        p.Boton(l+252.,y+668.,218.,46.,TEXT("Leer fuentes"),TEXT("op.fuentes"),false,13.);
        p.Boton(l+482.,y+668.,207.,46.,TEXT("Ver en el mapa"),TEXT("op.mapa"),false,13.);
        p.Boton(l+702.,y+668.,190.,46.,TEXT("Anatomía   F3"),TEXT("op.anatomia"),false,13.);
        p.Txt(l+910.,y+680.,TEXT("bypass ")+q.Id,12.,gris,false,an-914.,2);
        p.Txt(l,y+h-52.,TEXT("Modelo educativo. Las mediciones simuladas no anticipan la evolución de una persona."),11.5,tenue,false,an);
        return;
    }
    const auto& par=q.Principal()?q:Pasos[PorID.FindRef(q.Padre)];
    p.Txt(l,y+127.,TEXT("Punto de partida    /    ")+par.Nombre,16.5,papel,true,an);
    p.Txt(l,y+165.,TEXT("Al volver se recuperan la posición, la cámara y la medición de esta etapa."),13.5,gris,false,an);
    for(int j=0;j<par.Ramas.Num();j++){
        const auto& paso=Pasos[PorID.FindRef(par.Ramas[j])];
        const double yj=y+222.+j*105.;
        CajaActiva(p,l,yj,an,91.,TEXT("op.ir.")+paso.Id,ambar);
        p.Txt(l+20.,yj+26.,Dig(j+1),17.,ambar,true);
        p.Txt(l+79.,yj+13.,paso.Rama,16.,papel,true,an-259.);
        p.Txt(l+79.,yj+49.,paso.Pregunta,13.3,gris,false,an-259.);
        p.Txt(l+an-177.,yj+33.,paso.Total==1?TEXT("Una escena"):FString::FromInt(paso.Total)+TEXT(" escenas"),12.,ambar,true,110.,2);
        Flecha(p,V2(l+an-49.,yj+45.),V2(l+an-24.,yj+45.),ambar);
    }
}
