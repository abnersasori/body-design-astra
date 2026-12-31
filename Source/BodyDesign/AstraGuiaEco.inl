// Incluido por AstraOperacionEco.cpp para compartir los puntos revisados y la transformación del recorte.
bool OP::IniciarGuiaEco(A& a,int32 frase){
    const int32* indice=a.Indice.Find(TEXT("by_ecoguia"));
    if(!indice)return false;
    const int32 capGuia=*indice;
    const auto& guia=a.Capitulos[capGuia];
    const bool destino=frase!=INDEX_NONE;
    if(destino&&!guia.Inicio.IsValidIndex(frase))return false;
    if(ClaseEco&&Activa(a)){
        if(Panel==TEXT("buscar")){Panel.Reset();a.Pausa=false;}
        if(destino){a.MoverTiempo(guia.Inicio[frase]);ActualizarGuiaEco(a);}
        return true;
    }
    MemoriaEco vuelta;
    if(Activa(a)&&EcoAbierta()){
        if(RetornoEco.Valida&&RetornoEco.Continuar>=0.)vuelta=RetornoEco;
        else{
            vuelta.Paso=AntesDeLeer;vuelta.Camara=Guardar(a);vuelta.Origen=Eco;vuelta.Valida=true;
        }
    }
    const double entrada=destino?guia.Inicio[frase]:FMath::Max(0.,vuelta.Continuar);
    Busca.Cancelar();Visitando=false;a.Salir=false;
    if(FAstraCaminos::Activo(a))a.Caminos.Reset();
    a.Ver(capGuia,entrada);RetornoEco=vuelta;
    if(a.Pausa)a.CambiarPausa();
    return true;
}
void OP::DejarGuiaEco(A& a,bool conservarPunto){
    const double t=a.Tiempo;
    const auto guardado=RetornoEco;
    const auto punto=Eco;
    const bool devolver=guardado.Valida;
    a.PararVoz();
    if(devolver){
        Registro r=guardado.Paso;r.Pausa=true;
        Restaurar(a,r);
    }else{
        Cambiar(a,TEXT("latido"),0.);
    }
    a.PararVoz();a.Pausa=true;
    MandoDeCaso(a,TEXT("op.estudio.abrir"),0.);
    if(devolver)AntesDeLeer=guardado.Paso;
    if(conservarPunto){
        RetornoEco=guardado;
        if(!devolver){
            RetornoEco.Valida=true;RetornoEco.Paso=AntesDeLeer;
            RetornoEco.Camara=Guardar(a);RetornoEco.Origen=Eco;
        }
        RetornoEco.Continuar=t;
        Eco=punto;
        // En los tres ejemplos de cálculo solo el reloj del atlas está especificado.
        // En el lector queda el último cuadro del estudio, sin asignarle un estado clínico.
        Eco.Detener();Eco.Origen=Eco.Vista;
    }else if(devolver){
        Eco=guardado.Origen;
        a.Zoom=Acercar=guardado.Camara.Zoom;a.Giro=guardado.Camara.Giro;a.Elevacion=guardado.Camara.Elev;
    }
    Lector.Reloj=Eco.Vista.Atlas;
}
bool OP::MandarGuiaEco(A& a,const FString& c,double f){
    const auto& q=a.Cap();
    if(c==TEXT("op.guia.salir")||c==TEXT("op.volver")||c==TEXT("atras")){
        DejarGuiaEco(a,false);return true;
    }
    if(c==TEXT("op.guia.explorar")){DejarGuiaEco(a,true);return true;}
    if(c==TEXT("op.guia.fuente")){
        const TCHAR* enlace=(AstraGuiaEco::EsCalculo(Frase)||Frase==4)?TEXT("https://assets.cambridge.org/97818411/00425/excerpt/9781841100425_excerpt.pdf"):
            AstraGuiaEco::EsModelo(Frase)||Frase==18?TEXT("https://pmc.ncbi.nlm.nih.gov/articles/PMC2390899/"):EcoDeCuatroCamaras::referencias[Eco.Vista.Plano];
        FPlatformApplicationMisc::ClipboardCopy(enlace);
        Estado=TEXT("Enlace copiado");return true;
    }
    if(c==TEXT("op.guia.pausa")){
        if(a.Pausa&&a.Tiempo>=q.Duracion-.05){a.MoverTiempo(0.);if(a.Pausa)a.CambiarPausa();}
        else a.CambiarPausa();
        return true;
    }
    double ir=-1.;
    if(c==TEXT("op.tiempo"))ir=FMath::Clamp(f,0.,1.)*(q.Duracion-.02);
    if(c==TEXT("op.guia.atras"))ir=q.Inicio[FMath::Max(0,Frase-1)];
    if(c==TEXT("op.guia.siguiente"))ir=q.Inicio[FMath::Min(Frase+1,q.Inicio.Num()-1)];
    if(c==TEXT("op.guia.repetir"))ir=q.Inicio[Frase];
    if(c.StartsWith(TEXT("op.guia.grupo."))){
        const int32 grupo=FCString::Atoi(*c.Right(1));
        if(grupo>=0&&grupo<6)ir=q.Inicio[AstraGuiaEco::Inicios[grupo]];
    }
    if(ir>=0.){
        a.MoverTiempo(ir);
        if(c==TEXT("op.guia.repetir")&&a.Pausa)a.CambiarPausa();
        ActualizarGuiaEco(a);
    }
    return true;
}
void OP::ActualizarGuiaEco(A& a){
    const auto& q=a.Cap();
    EscenaEco=AstraGuiaEco::Leer(a.Tiempo,q.Inicio.GetData(),q.Duracion);
    if(Frase!=EscenaEco.Frase)Estado.Reset();
    Eco=EscenaEco.Mesa;
    Frase=EscenaEco.Frase;Local=EscenaEco.Local;U=Eco.Vista.Recorrido;
    Pulso=Reloj=Lector.Reloj=Eco.Vista.Atlas;
    a.E.Id=q.Id;a.E.T=Reloj;a.E.U=U;a.E.Frase=Frase;a.E.Fase=EscenaEco.Posicion;
    if(Frase>=12){
        for(int i=0;i<4;++i){
            const auto archivo=FString::Printf(TEXT("Eco%02d.jpg"),i);
            if(!Archivo.Contains(archivo)){Imagen(archivo);break;}
        }
    }
}


namespace EcografiaConVoz {
using namespace TintaPuente;
static void PulsoYDistancia(Pintor& p,double x,double y,double w,double h,const AstraGuiaEco::Muestra& m){
    // El tiempo de tránsito que se enseña aquí es un número supuesto. El haz completo del atlas no lleva esa escala.
    const double ini=x+48.,fin=x+w-65.,centro=y+h*.346;
    const double a=m.Pulso,t=a*26.;
    const double nivel=h*.102;
    p.Caja(x,y,w,h,0x06111B);
    p.Txt(ini-29.,y+18.,TEXT("Transductor"),13.6,papel,true,190.);
    p.Txt(fin-240.,y+18.,TEXT("Interfaz entre dos tejidos"),13.6,papel,true,277.,2);
    p.Caja(ini-16.,centro-nivel-23.,17.,nivel*2.+46.,0x386580);
    p.Caja(ini-3.,centro-nivel-23.,4.,nivel*2.+46.,azul);
    p.Caja(fin,centro-nivel-42.,14.,nivel*2.+84.,0x8F5538);
    p.Caja(fin-2.,centro-nivel-42.,4.,nivel*2.+84.,ambar);
    const uint32 col=a<.5?agua:ambar;
    for(int i=0;i<2;++i){
        const double q=centro+(i==0?-nivel:nivel),a0=i?fin-4.:ini+4.,a1=i?ini+4.:fin-4.;
        Flecha(p,V2(a0,q),V2(a1,q),surco,1.9,11.);
        const double r=FMath::Clamp(2.*a-i,0.,1.);
        const uint32 trazo=i==0?agua:ambar;
        if(r>.03)Flecha(p,V2(a0,q),V2(a0+r*(a1-a0),q),trazo,2.25,11.);
        p.Txt(ini,q-40.,i?TEXT("Vuelta del eco"):TEXT("Ida del pulso"),13.6,trazo,true,fin-ini,1);
        if(r>0.&&r<1.){
            for(int j=-3;j<=3;++j){
                const double tx=a0+FMath::Clamp(r+(i?-.011:.011)*j,0.,1.)*(a1-a0);
                const double th=17.*FMath::Exp(-.27*j*j);
                p.Linea2(tx,q-th,tx,q+th,trazo,2.8);
            }
        }
    }
    const double pie=centro+nivel+54.;
    p.Linea2(ini,pie,fin,pie,gris,1.25);
    for(int i=0;i<=10;++i){const double l=ini+(fin-ini)*i/10.,q=i%5==0?9.:4.;p.Linea2(l,pie-q,l,pie+q,gris,1.1);}
    p.Txt(ini-10.,pie+12.,TEXT("0"),11.6,gris,true,25.,1);
    p.Txt(ini+20.,pie+12.,m.Frase==8?TEXT("Profundidad  ≈  2 cm"):TEXT("Profundidad que queremos conocer"),13.5,papel,true,fin-ini-40.,1);
    const double d=y+h-96.,an=(w-54.)/3.;
    Dato(p,x+21.,d,an,TEXT("TIEMPO TOTAL"),Num(t,1)+TEXT(" µs"),col);
    Dato(p,x+21.+an,d,an,TEXT("VELOCIDAD MEDIA"),TEXT("1.540 m/s"),azul);
    Dato(p,x+21.+2.*an,d,an,TEXT("TRAYECTO ACUMULADO"),Num(AstraGuiaEco::ProfundidadMM(t)*.2,1)+TEXT(" cm"),papel);
    p.Txt(x+18.,y+h-35.,m.Frase==8?TEXT("Profundidad   ≈   4 cm  ÷  2   =   2 cm"):TEXT("Tiempo de ida y vuelta en cámara lenta"),14.4,ambar,true,w-36.,1);
}
static void Fuerzas(Pintor& p,double x,double y,double w,double h,const AstraGuiaEco::Muestra& z){
    const double t=z.Mesa.Vista.Atlas;
    const auto m=AstraInjerto::DatosETE(t);
    const double aorta=AstraInjerto::PresionAortaETE(t);
    p.Caja(x,y,w,h,0x06111B);
    const double an=(w-56.)/3.;
    Dato(p,x+19.,y+17.,an,TEXT("AURÍCULA IZQUIERDA"),Num(m.PAuricula)+TEXT(" mmHg"),agua,16.8);
    Dato(p,x+19.+an,y+17.,an,TEXT("VENTRÍCULO IZQ."),Num(m.PVentriculo)+TEXT(" mmHg"),sangre,16.8);
    Dato(p,x+19.+2.*an,y+17.,an,TEXT("AORTA"),Num(aorta)+TEXT(" mmHg"),azul,16.8);
    const double iz=x+54.,der=x+w-26.,arr=y+93.,pie=y+h-110.;
    const auto nivel=[&](double valor){return pie-(pie-arr)*valor/130.;};
    const auto pos=[&](double seg){return iz+(der-iz)*seg/.48;};
    for(int i=0;i<=4;++i){
        const double l=nivel(30.*i);
        p.Linea2(iz,l,der,l,surco,1.1);
        p.Txt(x,l-9.,Num(30.*i,0),11.3,tenue,false,iz-x-9.,2);
    }
    for(int i=0;i<5;++i){
        const double l=pos(i*.1);
        p.Linea2(l,arr,l,pie,surco,1.1,.65f);
        p.Txt(l-29.,pie+10.,Num(i*.1)+TEXT(" s"),11.4,tenue,false,58.,1);
    }
    const uint32 colores[]={agua,sangre,azul};
    double previo[3]={};
    for(int j=0;j<=240;++j){
        const double ts=j*.002;
        const auto r=AstraInjerto::DatosETE(ts);
        const double ahora[]={r.PAuricula,r.PVentriculo,AstraInjerto::PresionAortaETE(ts)};
        for(int k=0;k<3;++k){
            if(j)p.Linea2(pos(ts-.002),nivel(previo[k]),pos(ts),nivel(ahora[k]),colores[k],2.1,ts<=t?1.f:.38f);
            previo[k]=ahora[k];
        }
    }
    p.Linea2(pos(t),arr-6.,pos(t),pie+6.,papel,1.35,.86f);
    Punto(p,pos(t),nivel(m.PAuricula),agua,4.6);
    Punto(p,pos(t),nivel(m.PVentriculo),sangre,4.6);
    Punto(p,pos(t),nivel(aorta),azul,4.6);
    const bool entra=m.QMitral>1.e-4,sale=m.QAorta>1.e-4;
    Dato(p,x+20.,y+h-64.,w*.51,TEXT("FLUJO ACTUAL"),entra?TEXT("Entra por la mitral"):sale?TEXT("Sale a la aorta"):TEXT("Ambas válvulas cerradas"),ambar,15.2);
    Dato(p,x+20.+w*.51,y+h-64.,w*.45-20.,TEXT("VOLUMEN DEL VENTRÍCULO"),Num(m.Volumen)+TEXT(" mL"),papel,15.6);
}
}

void OP::MostrarGuiaEco(P& p){
    using namespace TintaPuente;
    using namespace EcoDeCuatroCamaras;
    const auto& z=EscenaEco;const auto& v=Eco.Vista;
    const int j=z.Frase,g=AstraGuiaEco::Grupo(j);
    const auto& cap=p.A.Cap();
    const bool cine=Cine(p);
    const bool cuenta=AstraGuiaEco::EsCalculo(j),fuerza=AstraGuiaEco::EsModelo(j);
    const double y=PY-.5*PH,abajo=y+PH,x=PW+23.,w=An-PW-46.,ty=y+15.,top=ty+43.;
    const bool perfil=v.Plano==0,corte=v.Plano==1,video=v.Plano==2,par=video&&v.Par>=0;
    const TCHAR* pasos[]={TEXT("Sonda"),TEXT("Eco"),TEXT("Corte"),TEXT("Ritmos"),TEXT("Válvula"),TEXT("Práctica")};
    p.Caja(0.,0.,An,y,tinta);p.Caja(0.,y-2.,An,2.,surco);
    p.Txt(22.,cine?6.:11.,TEXT("OPERACIÓN   /   LEER UN LATIDO    ·    ")+Dig(j+1)+TEXT(" DE ")+Dig(cap.Frases.Num()),11.45,agua,true,PW-42.);
    p.Txt(22.,cine?25.:37.,TitulosEco[j],cine?21.5:22.,papel,true,PW-46.);
    if(!cine){
        p.Boton(x,4.,122.,30.,TEXT("Buscar   F4"),TEXT("op.buscar"),false,11.8,agua);
        p.Boton(x+w-340.,4.,150.,30.,Estado.IsEmpty()?TEXT("Copiar fuente"):Estado,TEXT("op.guia.fuente"),false,11.6,azul);
        p.Boton(x+w-182.,4.,182.,30.,TEXT("Salir de la guía    C"),TEXT("op.guia.salir"),false,11.6);
    }
    const double seg=(w-25.)/6.;
    for(int i=0;i<6;++i){
        const double iz=x+i*(seg+5.);
        if(cine){
            p.Txt(iz,21.,pasos[i],12.7,g==i?papel:gris,g==i,seg,1);
            p.Caja(iz,49.,seg,3.,g>=i?agua:surco);
        }else p.Boton(iz,42.,seg,35.,pasos[i],TEXT("op.guia.grupo.")+FString::FromInt(i),i==g,11.95,i==g?agua:gris);
    }
    Modelo(p);
    p.Caja(PW,y,An-PW,PH,panel);
    p.Caja(PW,y,1.,PH,surco);
    const double hh=PH-258.;
    const bool prueba=j==23;
    const double fin=top+hh;
    if(cuenta){
        Franja(p,x,ty,w,TEXT("TIEMPO DE VUELO   /   EJEMPLO"),TEXT("Escala temporal ampliada"),azul);
        EcografiaConVoz::PulsoYDistancia(p,x,top,w,hh,z);
        p.Txt(x,fin+19.,TEXT("Ejemplo numérico de propagación en tejidos blandos"),13.8,azul,true,w);
        p.Txt(x,fin+49.,TEXT("El aparato asigna una profundidad a cada eco a partir del tiempo medido."),12.8,gris,false,w);
    }else if(fuerza){
        Franja(p,x,ty,w,TEXT("PRESIONES    /    MODELO DEL ATLAS"),TEXT("75 latidos/min"));
        EcografiaConVoz::Fuerzas(p,x,top,w,hh,z);
        p.Txt(x,fin+18.,TEXT("Tiempo en el modelo    ")+Num(v.Atlas,3)+TEXT(" s     /     Ciclo de 0,800 s"),14.,agua,true,w);
        p.Txt(x,fin+49.,j==21?TEXT("Cambiamos el plano del modelo para ver la salida del ventrículo."):j==22?TEXT("El volumen de sangre que queda en el ventrículo se expresa en mL."):TEXT("Las curvas cubren los primeros 0,48 s. Seguí la línea vertical."),12.8,gris,false,w);
    }else if(perfil){
        Franja(p,x,ty,w,TEXT("ESÓFAGO    /    PERFIL ANATÓMICO"),TEXT("NHLBI   ·   NIH"));
        p.Caja(x,top,w,hh,0x010508);
        Cuadro(p,TEXT("Trayecto.jpg"),x,top,w,hh);
        p.Txt(x,fin+17.,j<2?TEXT("Orientación de los dos perfiles"):j==2?TEXT("Tráquea    ·    Esófago    ·    Columna"):TEXT("El cabezal queda junto al corazón"),15.5,agua,true,w);
        p.Txt(x,fin+49.,TEXT("El esquema ilustra la vecindad entre el esófago y la aurícula izquierda."),12.85,gris,false,w);
    }else{
        Franja(p,x,ty,w,corte?TEXT("TORRE Y PIRRI    /    FIGURA 3B"):TEXT("JAN Y COLS.    /    VIDEO 2"),corte?TEXT("0°   ·   CC BY 4.0"):TEXT("29°   ·   CC BY 4.0"));
        p.Caja(x,top,w,hh,0x010508);
        const V2 fijo=video&&!par?V2(385.5/768.,146.5/420.):Referencia(v.Parte,v.Par);
        const Ventana zona(fijo,Eco.Lupa);
        const auto marco=Cuadro(p,corte?TEXT("Plano.png"):TEXT(""),x,top,w,hh,video?v.Cuadro():-1,zona.X,zona.Y,zona.X+zona.W,zona.Y+zona.H);
        if(marco.Right>marco.Left&&marco.Bottom>marco.Top){
            if(video&&(!par||prueba))Area(p,zona,marco);
            else{
                const V2 pos=zona.Punto2D(marco,fijo);
                Diana(p,pos.X,pos.Y,ambar,v.Parte==0?9.:13.);
            }
        }
        if(corte){
            const double dz=(w-18.)/4.;
            for(int i=0;i<4;i++){
                const double xx=x+(dz+6.)*i;
                p.Caja(xx,fin+13.,dz,3.,i==v.Parte?ambar:surco);
                p.Txt(xx,fin+27.,nombres[i],13.2,i==v.Parte?ambar:gris,i==v.Parte,dz,1);
            }
            p.Txt(x,fin+58.,TEXT("Marcas del atlas sobre el corte publicado"),11.6,gris,false,w,1);
        }else if(prueba){
            p.Txt(x,fin+20.,TEXT("¿Se parece al instante A o al B?"),16.2,ambar,true,w);
            p.Txt(x,fin+51.,TEXT("Compará los trazos claros y la zona oscura junto a ellos."),13.,gris,false,w);
        }else if(j==18){
            const auto q=AstraInjerto::DatosETE(v.Atlas);
            const double dw=(w-12.)/3.;
            Dato(p,x,fin+15.,dw,TEXT("MODELO   ·   AURÍCULA IZQ."),Num(q.PAuricula)+TEXT(" mmHg"),agua,17.);
            Dato(p,x+dw+6.,fin+15.,dw,TEXT("VENTRÍCULO IZQUIERDO"),Num(q.PVentriculo)+TEXT(" mmHg"),sangre,17.);
            Dato(p,x+2.*dw+12.,fin+15.,dw,TEXT("DIFERENCIA"),Num(q.PAuricula-q.PVentriculo)+TEXT(" mmHg"),ambar,17.);
        }else{
            const FString donde=par?(v.Par==0?TEXT("Instante A"):TEXT("Instante B")):TEXT("Video a un cuarto de velocidad");
            p.Txt(x,fin+18.,donde,14.2,par?ambar:agua,true,w*.56);
            p.Txt(x+w*.56,fin+18.,TEXT("Cuadro ")+FString::FromInt(v.Cuadro()+1)+TEXT(" de 136     ·     ")+Num(v.Cuadro()/25.,2)+TEXT(" s"),12.85,papel,true,w*.44,2);
            p.Txt(x,fin+49.,TEXT("Registro independiente tras drenaje pericárdico    ·    104 latidos/min"),12.5,gris,false,w);
        }
    }
    Ficha(p,x,abajo-115.,w,101.,prueba?TEXT("TU TURNO"):cuenta?TEXT("CÓMO HACER LA CUENTA"):fuerza?TEXT("QUÉ CAMBIA EN EL MODELO"):TEXT("EN QUÉ FIJARTE"),NotasEco[j],prueba?ambar:agua,14.15);
    p.Caja(0.,abajo,An,Al-abajo,tinta);p.Caja(0.,abajo,An,1.,surco);
    const double tam=cine?17.:15.8;
    const double ancho=An-104.;
    const bool dos=p.Mide(cap.Frases[j],tam)>ancho-8.;
    p.Parrafo(52.,abajo+(cine?(dos?13.:28.):(dos?9.:21.)),ancho,cap.Frases[j],tam,papel,2,true);
    const double pos=FMath::Clamp(p.A.Tiempo/cap.Duracion,0.,1.);
    if(cine){p.Caja(0.,Al-3.,An*pos,3.,agua);return;}
    p.Txt(23.,Al-95.,Tiempo(p.A.Tiempo),12.,papel,true);
    p.Txt(An-88.,Al-95.,Tiempo(cap.Duracion),12.,gris,true,66.,2);
    Barra(p,95.,Al-83.,An-190.,TEXT("op.tiempo"),pos);
    for(double t:cap.Inicio)if(t>0.&&FMath::Abs(t/cap.Duracion-pos)>.009)p.Caja(94.+(An-190.)*t/cap.Duracion,Al-88.,2.,10.,gris);
    const double col=(An-84.)/5.;
    const TCHAR* titulo[]={TEXT("‹    Anterior"),p.A.Pausa?(pos>.999?TEXT("Desde el inicio"):TEXT("Continuar    Espacio")):TEXT("Pausa    Espacio"),TEXT("Siguiente    ›"),TEXT("Repetir frase    R"),TEXT("Explorar aquí    G")};
    const TCHAR* orden[]={TEXT("atras"),TEXT("pausa"),TEXT("siguiente"),TEXT("repetir"),TEXT("explorar")};
    for(int i=0;i<5;++i)p.Boton(22.+(col+10.)*i,Al-60.,col,42.,titulo[i],FString(TEXT("op.guia."))+orden[i],i==4,13.1,i==3?ambar:agua);
}
