#include "AstraLibroFocal.h"
#include "AstraDorso.h"
#include "AstraEstudioCorazon.h"
#include "AstraRelato.h"
#include "AstraRed.h"
#include "AstraPaseos.h"
#include "AstraOjoFocal.h"
#include "AstraReferencias3D.h"
#include "AstraTaller.h"
#include "Misc/FileHelper.h"
#include "HAL/PlatformApplicationMisc.h"

using FLF=FAstraLibroFocal;
void FLF::Detener(D& d){
    if(d.Relato){
        d.Relato->Pausa=true;
        if(d.Relato->Audio.IsValid())d.Relato->Audio->SetPaused(true);
    }
    Libre=true;
}
void FLF::Buscar(D& d,double q,bool manual){
    if(manual)Detener(d);
    if(Ojo&&q>=6.999&&Objetivo<6.999)RelojLocal=0.;
    Objeto.Reset();Quiasma=false;Glosa=false;
    Objetivo=FMath::Clamp(q,0.,Max);d.Destino=Anterior=Normal(Objetivo);
    d.Reproduce=false;ZoomExtra=1.;
    if(manual){
        Plano=-1;
        if(Objetivo<5.6)Lesion=false;
    }
}
void FLF::Ampliar(D& d,int i){
    if(!Anclas.IsValidIndex(i))return;
    Detener(d);
    const auto& s=Anclas[i];
    if(Objeto==s.Texto){Objeto.Reset();Referir=false;return;}
    if(Ojo){
        const int pieza=AstraOjoFocal::IdRotulo(Quiasma?-1:FMath::RoundToInt32(Nivel),s.Texto);
        if(pieza>0)d.IdPieza=pieza;
    }else if(Rinon){
        int id=Izq?2172:2174;
        if(s.Texto==TEXT("Riñón derecho"))id=2174;
        if(s.Texto==TEXT("Riñón izquierdo"))id=2172;
        if(s.Texto==TEXT("Arteria renal"))id=Izq?910:904;
        if(s.Texto==TEXT("Vena renal"))id=Izq?1687:1718;
        if(s.Texto==TEXT("Uréter"))id=Izq?2171:2173;
        if(s.Texto==TEXT("Bazo"))id=2055;
        if(s.Texto==TEXT("Páncreas"))id=1930;
        if(s.Texto==TEXT("Psoas mayor"))id=Izq?103:102;
        if(s.Texto==TEXT("Suprarrenal"))id=Izq?2157:2158;
        if(s.Texto==TEXT("Estómago"))id=2057;
        if(s.Texto==TEXT("Aorta abdominal"))id=879;
        if((id==2172||id==2174)&&Nivel<1.61){
            Izq=id==2172;d.IdPieza=id;Buscar(d,1.86);return;
        }
        d.IdPieza=id;
    }else if(d.Referencias){
        for(auto& z:d.Referencias->Senales)if(s.Texto==z.Nombre)d.IdPieza=z.Id;
    }
    Mirar=s.Ancla;Objeto=s.Texto;Foco=0.;Objetivo=Nivel;Tipo=0;Referir=true;
}
bool FLF::CargarVoz(A& a,D& d,const FString& clave,double inicio){
    using namespace AstraDatos;
    if(clave!=TEXT("libro_")+Zona||clave.Len()>54)return false;
    const auto f=TEXT("origenes/")+clave;
    auto info=Leer(f+TEXT(".json"));
    if(!info||!info->HasField(TEXT("marcas"))||!info->HasField(TEXT("duracion")))return false;
    auto r=MakeShared<FAstraRelato>();
    r->Total=info->GetNumberField(TEXT("duracion"));r->Nombre=clave;r->Voz=a.Voz;
    TArray<FMarca> nuevas;
    for(auto& it:info->GetArrayField(TEXT("marcas"))){
        auto m=it->AsObject();if(!m)return false;
        FMarca u;
        u.Inicio=m->GetNumberField(TEXT("inicio"));u.Final=m->GetNumberField(TEXT("fin"));
        u.A=m->GetNumberField(TEXT("a"));u.B=m->GetNumberField(TEXT("b"));
        u.Plano=m->GetIntegerField(TEXT("plano"));u.Dano=m->GetBoolField(TEXT("lesion"));
        u.Titulo=Cadena(m,TEXT("titulo"));u.Pista=Cadena(m,TEXT("pista"));
        const FString frase=Cadena(m,TEXT("texto"));
        if(u.Inicio<0.||(!nuevas.IsEmpty()&&nuevas.Last().Inicio>=u.Inicio)||u.Final<=u.Inicio||u.A< -1.||u.B>Max+.0001||frase.IsEmpty())return false;
        r->Inicio.Add(u.Inicio);r->Frases.Add(frase);nuevas.Add(MoveTemp(u));
    }
    if(nuevas.Num()<3||r->Inicio.Last()>=r->Total)return false;
    if(!a.Grabador&&!r->PrepararArchivo(Ruta(f+TEXT(".pcm"))))return false;
    if(d.Relato)d.Relato->Parar();
    d.Relato=r;
    d.Giro=d.Elevacion=0.;d.Reproduce=false;d.Contexto=true;d.IdPieza=d.Zona->GetIntegerField(TEXT("pieza"));
    Nombre=Visible=Izq=Guia=true;Quiasma=Libre=Referir=Lesion=false;Objeto.Reset();Foco=0.;ZoomExtra=Aumento=1.;
    Guion=MoveTemp(nuevas);
    r->T=FMath::Clamp(inicio,0.,r->Total-.04);
    for(int i=1;i<r->Inicio.Num()&&r->T>=r->Inicio[i];i++)r->Frase=i;
    Aplicar(d,*r);r->Sonar(a);
    return true;
}
void FLF::Aplicar(D& d,const FAstraRelato& r){
    T=r.T;Libre=false;Congelado=false;
    if(Corazon){Corazon->Aplicar(d,r);return;}
    if(!r.Nombre.StartsWith(TEXT("libro_"))){
        Guia=false;Objeto.Reset();Aumento=ZoomExtra=1.;Quiasma=false;Referir=false;Foco=0.;
        if(r.Inicio.Num()!=5||d.Comparando)return;
        int k=FMath::Clamp(r.Frase,0,4);
        const double a=r.Inicio[k],b=k==4?r.Total-.42:r.Inicio[k+1];
        const double p=FMath::SmoothStep(a,a+.82*(b-a),r.T);
        // Inicio de la vista del lugar y frase que revela profundidad.
        const double q0[]={.55,.74,1.,1.30,1.86,3.};
        const double q1[]={.22,.83,1.,1.56,2.16,4.32};
        const double q2[]={.28,.64,1.,1.92,3.67,5.49};
        const double* q=Rinon?q1:Ojo?q2:q0;
        Nivel=Objetivo=FMath::Lerp(q[k],q[k+1],p);Anterior=d.Destino;
        MarcaActual.Reset();Motivo.Reset();Plano=k;Dano=0.;
        d.Giro=d.Elevacion=0.;return;
    }
    if(!Guion.IsValidIndex(r.Frase))return;
    Guia=true;
    const auto& u=Guion[r.Frase];
    Plano=u.Plano;MarcaActual=u.Titulo;Motivo=u.Pista;
    const double q=FMath::SmoothStep(u.Inicio,u.Inicio+.84*(u.Final-u.Inicio),r.T);
    Nivel=Objetivo=u.B<0.?3.:FMath::Lerp(u.A,u.B,q);
    Quiasma=u.B<0.;Lesion=u.Dano;
    if(Ojo&&Nivel>6.99999){
        double inicial=u.Inicio;
        for(const auto& z:Guion){
            if(z.B>6.99999){inicial=z.Inicio+.84*(z.Final-z.Inicio);break;}
        }
        RelojLocal=FMath::Max(0.,T-inicial);
    }
    const double prev=r.Frase>0&&Guion[r.Frase-1].Dano?1.:0.;
    Dano=FMath::Lerp(prev,double(Lesion),FMath::SmoothStep(u.Inicio,u.Inicio+FMath::Min(2.,.56*(u.Final-u.Inicio)),r.T));
    Anterior=d.Pos=d.Destino=Normal(Nivel);
}
bool FLF::Filmar(A& a,const FString& ruta,double t){
#if !UE_BUILD_SHIPPING
    if(ruta==TEXT("libro_espalda"))return FAstraDorso::Filmar(a,ruta,t);
#endif
    if(!a.Grabador||!a.Capitulos.IsValidIndex(a.Actual)||!ruta.StartsWith(TEXT("libro_")))return false;
    if(!a.Vista){
        auto d=MakeShared<D>();
        if(!d->Mostrar(a,a.Cap().Id,0))return false;
        Iniciar(*d);
        if(ruta==TEXT("libro_corazon")&&!FAstraEstudioCorazon::Abrir(a,*d))return false;
        if(!d->Libro||!d->Libro->CargarVoz(a,*d,ruta))return false;
        a.Vista=d;
    }
    auto& d=*a.Vista;
    if(!d.Libro||!d.Relato||d.Relato->Nombre!=ruta)return false;
    auto& r=*d.Relato;r.T=FMath::Clamp(t,.0,r.Total);r.Frase=0;
    for(int i=1;i<r.Inicio.Num()&&r.Inicio[i]<=r.T;i++)r.Frase=i;
    d.Libro->Aplicar(d,r);
#if !UE_BUILD_SHIPPING
    if(d.Libro->Corazon){
        auto& c=*d.Libro->Corazon;
        c.Revisar=FParse::Param(FCommandLine::Get(),TEXT("AstraRevisarLibro"));
        if(c.Revisar&&c.Hoja==0&&r.Frase>=0){
            int panel=0;FParse::Value(FCommandLine::Get(),TEXT("AstraRevisarHoja="),panel);
            if(panel>=1&&panel<=6){c.IndiceDe(-1);c.HojaDe(d,panel);}
            if(panel>=7&&panel<=9&&c.Es(TEXT("confocal"))){
                d.Libro->Detener(d);
                c.Micro.Tipo=4;c.Micro.Errores=c.Micro.Contorno=true;
                if(panel>7&&c.Micro.Serie==160130){
                    c.Micro.Regiones=true;c.Micro.Modo=1;c.Micro.Z=panel==8?126:186;
                }
            }
            if(panel>=10&&panel<=12){
                c.HojaDe(d,4);
                c.Preflight=panel==11;
                c.Entrada=panel==11?TEXT("Quiero representar el efecto del apixabán en el factor diez activado"):TEXT("¿Cuál de las valvas está en contacto con el tabique?");
                c.Buscar(a,d);
                const double hasta=FPlatformTime::Seconds()+15.;
                while(c.Busqueda.Ocupada()&&FPlatformTime::Seconds()<hasta){
                    if(c.Busqueda.Actualizar())break;
                    FPlatformProcess::Sleep(.037f);
                }
                c.Mensaje=c.Busqueda.Error;
                if(panel==11)c.Resultado=1;
                if(!c.Busqueda.Resultados.IsValidIndex(c.Resultado)){UE_LOG(LogTemp,Error,TEXT("ASTRA Consulta no completada"));}
                else{
                    auto& q=c.Busqueda.Resultados[c.Resultado];
                    UE_LOG(LogTemp,Display,TEXT("ASTRA consulta verificada %s frase=%d marca=%.3f"),*q.Id,q.FraseLocal,c.InicioDeFrase(q));
                    if(c.InicioDeFrase(q)<0.)UE_LOG(LogTemp,Error,TEXT("ASTRA Referencia desincronizada"));
                }
            }
            if(panel==13){c.Rotulos=false;c.Revisar=false;}
            if((panel==14||panel==15)&&c.Es(TEXT("canal"))&&!c.N().Frases.IsEmpty()){
                const bool detalle=panel==14;
                const int punto=c.Actual==29?(detalle?1958:2843):c.Actual==27?(detalle?886:715):(detalle?1743:2244);
                const double u=punto*.01/(c.N().Frases.Num()-.01);
                const FString k=detalle?TEXT("ver.cor.muestra.")+FString::FromInt(punto):FString(TEXT("ver.cor.aj.momento"));
                const bool ok=c.Orden(a,d,k,u)&&c.FraseLocal==punto/100&&FMath::Abs(c.FraseContinua-punto*.01)<.001;
                if(!ok||!d.Libro->Libre){UE_LOG(LogTemp,Error,TEXT("ASTRA barra de clase desincronizada"));}
                else {UE_LOG(LogTemp,Display,TEXT("ASTRA clase %d local %d postura %.3f"),c.Actual,c.FraseLocal,c.FraseContinua);}
            }
        }
    }
#endif
    return true;
}
bool FLF::Comando(A& a,const FString& clave){
    if(FAstraEstudioCorazon::Comando(a,clave))return true;
    if(FAstraDorso::Comando(a,clave))return true;
    if(a.Grabador)return false;
    FString q=clave;double posicion=-1.;FString zona;
    bool habla=q==TEXT("viaje renal")||q==TEXT("viaje ocular")||q==TEXT("clase renal")||q==TEXT("clase ojo");
    if(habla)zona=q.EndsWith(TEXT("renal"))?TEXT("renal"):TEXT("ojo");
    else if(q.StartsWith(TEXT("atlas "))||q.StartsWith(TEXT("libro "))||q.StartsWith(TEXT("corte "))){
        if(q.StartsWith(TEXT("corte ")))posicion=2.59;
        zona=q.Mid(6).TrimStartAndEnd();
        if(zona==TEXT("rinon")||zona==TEXT("rinones")||zona.StartsWith(TEXT("rinon ")))zona=TEXT("renal");
        if(zona==TEXT("ojo")&&posicion>0.)posicion=4.;
    }else if(q==TEXT("nefrona 3d")||q==TEXT("tubulo renal")){zona=TEXT("renal");posicion=3.87;}
    else if(q==TEXT("glomerulo 3d")){zona=TEXT("renal");posicion=5.;}
    else if(q==TEXT("pedicelos 3d")){zona=TEXT("renal");posicion=7.;}
    else if(q==TEXT("nefrina 3d")||q==TEXT("5zys")){zona=TEXT("renal");posicion=8.;}
    else if(q==TEXT("iris 3d")||q==TEXT("retina 3d")||q==TEXT("baston 3d")||q==TEXT("conos y bastones")||q==TEXT("rodopsina 3d")){
        zona=TEXT("ojo");posicion=q==TEXT("iris 3d")?2.:q==TEXT("retina 3d")?5.:q==TEXT("rodopsina 3d")?7.:6.;
    }else return false;
    auto z=AstraDatos::Leer(TEXT("origenes/zona_")+zona+TEXT(".json"));
    if(!z)return false;
    FString k=AstraDatos::Cadena(z,TEXT("capitulo"));
    if(!a.Indice.Contains(k))return false;
    if(!a.InicioListo)a.Ver(0);
    if(a.Panel==TEXT("buscar")){a.Consulta.Reset();a.Tocar(TEXT("atras"));}
    if(a.Vista)AstraPerspectiva::Cerrar(a,false);
    const bool sil=a.Silenciar;a.Silenciar=true;a.Ver(a.Indice.FindRef(k));a.Silenciar=sil;a.Pausa=true;
    AstraPerspectiva::Orden(a,TEXT("ver.ubicacion"));
    if(!a.Vista||!a.Vista->Libro)return false;
    auto& d=*a.Vista;auto& s=*d.Libro;
    if(posicion>=0.){
        s.Nivel=s.Objetivo=FMath::Min(posicion,s.Max);
        d.Pos=d.Destino=s.Normal(s.Nivel);
    }
    if(s.Rinon&&q.Contains(TEXT("derecho"))){s.Izq=false;d.IdPieza=2174;}
    if(habla&&!s.CargarVoz(a,d,TEXT("libro_")+zona))AstraPaseos::Orden(a,TEXT("paseo.aprender"));
    return true;
}


double FLF::Siguiente(int paso)const{
    constexpr double clave[]={0.,1.,1.13,1.25,1.4,1.63,1.98,2.61,3.,4.,5.,6.,7.,7.58,8.};
    if(Rinon){
        if(paso>0){for(double x:clave)if(x>Objetivo+.003)return x;return Max;}
        double n=0.;for(double x:clave)if(x<Objetivo-.003)n=x;
        return n;
    }
    return FMath::Clamp(paso>0?double(FMath::FloorToInt32(Objetivo+.003)+1):double(FMath::CeilToInt32(Objetivo-.003)-1),0.,Max);
}

bool FLF::Orden(A& a,const FString& k,double u){
    if(!a.Grabador&&k==TEXT("ver.cardio"))return FAstraEstudioCorazon::Comando(a,TEXT("corazon"));
    if(!a.Grabador&&k==TEXT("ver.espalda"))return FAstraDorso::Comando(a,TEXT("espalda"));
    if(!a.Vista||!a.Vista->Libro||a.Grabador)return false;
    D& d=*a.Vista;auto& s=*d.Libro;
    if(k==TEXT("ver.libro.volver")&&!d.Paralelos&&!d.Comparando){
        if(d.Relato)AstraPaseos::Cancelar(a);
        s.Visible=true;s.Libre=true;s.ActualizarCapa=true;
        d.Destino=s.Anterior=s.Normal(s.Objetivo);d.Pos=s.Normal(s.Nivel);d.Reproduce=false;
        return true;
    }
    if(!s.Activo(d))return false;
    if(s.Corazon)return s.Corazon->Orden(a,d,k,u);
    if(s.Dorso)return s.Dorso->Orden(a,d,k,u);
    if(k==TEXT("ver.girar"))return true;
    if(k==TEXT("ver.nombres")){s.Nombre=!s.Nombre;return true;}
    if(k==TEXT("ver.aislar")){d.Contexto=!d.Contexto;s.ActualizarCapa=true;return true;}
    if(k==TEXT("ver.nivel")||k==TEXT("ver.libro.nivel")){
        const double x=FMath::Clamp(u,0.,1.);
        s.Buscar(d,x*(k==TEXT("ver.nivel")?s.Region():s.Max));
        return true;
    }
    if(k==TEXT("ver.primero")||k==TEXT("ver.ultimo")){
        s.Buscar(d,k==TEXT("ver.primero")?0.:s.Region());d.Giro=d.Elevacion=0.;return true;
    }
    if(k==TEXT("ver.doble")||k==TEXT("ver.libro.mas")||k==TEXT("ver.libro.menos")){
        const bool avanzar=k!=TEXT("ver.libro.menos");
        if(s.Objetivo>=s.Max-.002&&avanzar){s.Detener(d);s.ZoomExtra=FMath::Min(2.6,s.ZoomExtra*1.3);return true;}
        s.Buscar(d,s.Siguiente(avanzar?1:-1));d.Giro=d.Elevacion=0.;return true;
    }
    if(k==TEXT("paseo.mas")||k==TEXT("paseo.menos")){
        s.Objeto.Reset();s.Referir=s.Libre=false;s.ZoomExtra=s.Aumento=1.;d.Giro=d.Elevacion=0.;
        return false;
    }
    if(!k.StartsWith(TEXT("ver.libro.")))return false;
    FString q=k.Mid(10);
    if(q==TEXT("voz")){
        if(!d.Relato||d.Relato->Fin){
            if(!s.CargarVoz(a,d,TEXT("libro_")+s.Zona))AstraPaseos::Orden(a,TEXT("paseo.aprender"));
        }else{
            if(s.Libre){
                s.Libre=s.Congelado=s.Referir=false;d.Giro=d.Elevacion=0.;
                s.Objeto.Reset();s.ZoomExtra=s.Aumento=1.;
                s.Aplicar(d,*d.Relato);
            }
            AstraPaseos::Orden(a,TEXT("paseo.aprender"));
        }
        return true;
    }
    if(q==TEXT("manual")){
        s.Detener(d);AstraPaseos::Cancelar(a);
        s.Guia=false;s.MarcaActual.Reset();s.Motivo.Reset();s.Objetivo=s.Nivel;return true;
    }
    if(q==TEXT("indice")){
        s.Detener(d);AstraPaseos::Cancelar(a);
        s.Visible=false;s.Retirar(a,d);d.Pos=d.Destino=s.Normal(s.Nivel);d.Reproduce=false;return true;
    }
    if(q==TEXT("seguir")){
        s.Detener(d);
        if(FAstraCaminos::Abrir(a,d.Id))return true;
        d.Aviso=TEXT("No hay otra lectura asociada a este punto.");return true;
    }
    if(q==TEXT("ver")){s.Referir=!s.Referir;s.Tipo=0;s.Glosa=false;return true;}
    if(q==TEXT("fin")){
        s.Objeto.Reset();s.Referir=s.Glosa=false;s.ZoomExtra=1.;return true;
    }
    if(q==TEXT("centro")){
        s.Detener(d);d.Giro=d.Elevacion=0.;s.Objeto.Reset();s.ZoomExtra=1.;s.Quiasma=false;return true;
    }
    if(q==TEXT("zoom")||q==TEXT("lejos")){
        s.Detener(d);s.ZoomExtra=FMath::Clamp(s.ZoomExtra*(q==TEXT("zoom")?1.22:1./1.22),.7,2.6);return true;
    }
    if(q==TEXT("reloj")){
        if(d.Relato&&!s.Libre)return Orden(a,TEXT("ver.libro.voz"),0.);
        s.Congelado=!s.Congelado;return true;
    }
    if(q.StartsWith(TEXT("paso."))){
        s.Buscar(d,FCString::Atod(*q.Mid(5)));d.Giro=d.Elevacion=0.;s.Referir=false;return true;
    }
    if(q.StartsWith(TEXT("id."))){s.Ampliar(d,FCString::Atoi(*q.Mid(3)));return true;}
    if(q.StartsWith(TEXT("tema."))){s.Tipo=FMath::Clamp(FCString::Atoi(*q.Mid(5)),0,3);s.Glosa=false;s.Referir=true;return true;}
    if(q==TEXT("bloque"))return true;
    if(q==TEXT("copiar")){
        FString enlace=s.Estudio();
        if(enlace.StartsWith(TEXT("https://"))){FPlatformApplicationMisc::ClipboardCopy(*enlace);s.Glosa=true;}
        return true;
    }
    if(q==TEXT("lado")&&s.Rinon){
        s.Izq=!s.Izq;d.IdPieza=s.Izq?2172:2174;s.Buscar(d,1.63);s.Foco=0.;d.Giro=d.Elevacion=0.;return true;
    }
    if(q==TEXT("lesion")&&s.Rinon){
        bool mostrar=!s.Lesion;s.Buscar(d,FMath::Clamp(s.Nivel,6.17,7.));s.Lesion=mostrar;
        if(mostrar){s.Referir=true;s.Tipo=2;}
        return true;
    }
    if(q==TEXT("via")&&s.Ojo){
        const bool ver=!s.Quiasma;s.Buscar(d,3.);s.Quiasma=ver;s.Foco=0.;s.Referir=false;d.Giro=d.Elevacion=0.;return true;
    }
    if(q.StartsWith(TEXT("estado."))&&s.Ojo&&s.Max>=7.){
        s.Buscar(d,7.);s.RelojLocal=6.*FMath::Clamp(FCString::Atoi(*q.Mid(7)),0,3)+.25;s.Congelado=true;return true;
    }
    return false;
}
bool FLF::Tecla(A& a,const FKey& k){
    if(!a.Vista||!a.Vista->Libro||!a.Vista->Libro->Activo(*a.Vista))return false;
    auto& s=*a.Vista->Libro;
    if(s.Corazon)return s.Corazon->Tecla(a,*a.Vista,k);
    if(s.Dorso)return s.Dorso->Tecla(a,*a.Vista,k);
    if(k==EKeys::Escape&&(s.Referir||!s.Objeto.IsEmpty()))return Orden(a,TEXT("ver.libro.fin"),0.);
    if(k==EKeys::SpaceBar||k==EKeys::L)return Orden(a,TEXT("ver.libro.voz"),0.);
    if(k==EKeys::N)return Orden(a,TEXT("ver.nombres"),0.);
    if(k==EKeys::R)return Orden(a,TEXT("ver.libro.centro"),0.);
    if(k==EKeys::I)return Orden(a,TEXT("ver.libro.ver"),0.);
    if(k==EKeys::P)return Orden(a,TEXT("ver.libro.reloj"),0.);
    if(k==EKeys::Home||k==EKeys::End)return Orden(a,TEXT("ver.libro.nivel"),k==EKeys::Home?0.:1.);
    if(k==EKeys::Left||k==EKeys::Right)return Orden(a,k==EKeys::Left?TEXT("ver.libro.menos"):TEXT("ver.libro.mas"),0.);
    if(k==EKeys::Up||k==EKeys::Down)return Orden(a,k==EKeys::Up?TEXT("ver.libro.zoom"):TEXT("ver.libro.lejos"),0.);
    return false;
}
bool FLF::Rueda(A& a,double delta){
    if(!a.Vista||!a.Vista->Libro||!a.Vista->Libro->Activo(*a.Vista))return false;
    auto& d=*a.Vista;auto& s=*d.Libro;
    if(s.Corazon)return s.Corazon->Rueda(a,d,delta);
    if(s.Dorso)return s.Dorso->Rueda(delta);
    if(!s.Objeto.IsEmpty()||s.Quiasma||(s.Objetivo>=s.Max-.0001&&(delta>0.||s.ZoomExtra>1.01))){
        s.Detener(d);
        s.ZoomExtra=FMath::Clamp(s.ZoomExtra*FMath::Pow(1.2,delta),s.Objeto.IsEmpty()?1.:.7,2.6);return true;
    }
    double salto=s.Rinon&&s.Objetivo>=.92&&s.Objetivo<2.31?.1:.21;
    s.Buscar(d,s.Objetivo+delta*salto);return true;
}
