#include "AstraHematologia.h"
#include "AstraReto.h"
#include "AstraTaller.h"

void AstraEnsayaSangre(FAstraAtlas& A,int32 f,TFunctionRef<void(bool,const FString&)> Ver,TFunctionRef<void(const FString&)> Foto){
    using L=FAstraProteinas;
    auto Tiene=[&](const TCHAR* O){
        return A.Areas.ContainsByPredicate([&](const FAstraPick& Q){
            return Q.Codigo==O&&Q.Caja.Left>=-.01&&Q.Caja.Right<A.Ancho+1.&&Q.Caja.Bottom<A.Alto+1.;
        });
    };
    auto Nombre=[](const TCHAR* V){return FString(TEXT("Sangre y medicamento   "))+V;};
    if(f==0){
        if(A.Taller)AstraTaller::Cerrar(A);
        A.Ver(A.Indice.FindRef(TEXT("p_hematie")),0.);
        if(!A.Pausa)A.CambiarPausa();
        const bool Listo=L::Comando(A,TEXT("falciforme"));
        Ver(Listo&&A.Proteinas&&A.Proteinas->SangreViva,Nombre(TEXT("acceso directo")));
    }
    if(f==108){
        const int32* Ind=A.Indice.Find(TEXT("v_linfa_filtrado"));
        Ver(Ind&&!A.Proteinas&&A.Actual==*Ind&&A.Tiempo<1.5,Nombre(TEXT("desde la arteria esplénica hasta el filtro del bazo")));
        if(!A.Proteinas)Foto(TEXT("sangre_12_filtro"));
        else L::Cerrar(A,false);
        return;
    }
    if(f==110){
        Ver(L::Comando(A,TEXT("ensayo hidroxiurea")),Nombre(TEXT("comando del ensayo")));
    }
    if(f==130){
        Ver(L::Comando(A,TEXT("celulas f")),Nombre(TEXT("entrada por células F")));
    }
    if(!A.Proteinas||!A.Proteinas->SangreViva)return;
    auto& D=*A.Proteinas;auto& H=*D.SangreViva;
    auto Salto=[&](int n){
        double X=D.Inicio[n-1],Y=D.Inicio.IsValidIndex(n)?D.Inicio[n]:D.Total;
        D.Posicionar(A,FMath::Lerp(X,Y,.78),false);
    };
    if(f==3){
        Ver(D.Inicio.Num()==131&&D.Fuentes.Num()==39&&D.PCM.Num()==FMath::RoundToInt(D.Total*22050.)*2,Nombre(TEXT("voz, referencias y tiempo")));
        Ver(H.Atomos.Num()==379&&H.Cadenas.Num()==13&&H.Mallas.Num()==18&&H.Farmaco,Nombre(TEXT("trazas, átomos y contornos de los mapas")));
        Ver(Tiene(TEXT("pr.ver.falciforme"))&&Tiene(TEXT("pr.valor.hb.nivel")),Nombre(TEXT("selector de laboratorio y control de escala")));
        Foto(TEXT("sangre_01_inicio"));
    }
    if(f==5)Salto(33);
    if(f==9){
        Ver(FMath::Abs(D.Medida.Distancia-3.9504)<.0001&&Tiene(TEXT("pr.hb.88")),Nombre(TEXT("distancia CG2 CE1")));
        Foto(TEXT("sangre_02_phe"));
    }
    if(f==10){
        A.Tocar(TEXT("pr.hb.88"));
    }
    if(f==12){
        Ver(D.Pausa&&D.Ajuste&&FMath::Abs(D.Medida.Distancia-4.17613)<.0001&&D.Referencia()==H.Fuentes.FindRef(TEXT("2hbs")),Nombre(TEXT("distancia CG2 CD1 y fuente")));
        A.Tocar(TEXT("pr.hb.glu"));
    }
    if(f==14)L::Orden(A,TEXT("pr.valor.hb.mapa"),1./3.);
    if(f==18){
        Ver(H.F.Control&&FMath::Abs(H.F.Densidad-1.)<.01&&D.Referencia()==H.Fuentes.FindRef(TEXT("2dn2")),Nombre(TEXT("mapa del control")));
        Ver(D.Medida.Distancia==0.&&A.E.Piel[0].V.Num()>1000,Nombre(TEXT("sin distancia ni vecinos ajenos al control")));
        Foto(TEXT("sangre_03_glu"));
    }
    if(f==19){A.Tocar(TEXT("pr.hb.val"));L::Orden(A,TEXT("pr.valor.hb.mapa"),1.);}
    if(f==22){
        Ver(!H.F.Control&&FMath::Abs(H.F.Densidad-2.5)<.01,Nombre(TEXT("contorno a 2,5 sigma")));
        A.Tocar(TEXT("reto.abrir"));
    }
    if(f==25){
        Ver(FAstraReto::Activo(A)&&D.Ejercicio&&D.Ejercicio->Lista.Num()==12,Nombre(TEXT("doce preguntas del recorrido")));
        A.Tocar(TEXT("reto.volver"));
    }
    if(f==29){
        Ver(D.Ajuste&&D.Pausa&&H.Libre&&!H.F.Control&&FMath::Abs(H.F.Densidad-2.5)<.01,Nombre(TEXT("recuperar el contorno después de practicar")));
        A.Tocar(TEXT("pr.restaurar"));
    }
    if(f==30)Salto(58);
    if(f==35){
        Ver(H.F.Oclusion>.9&&H.F.Carga>.77&&Tiene(TEXT("pr.valor.hb.adhesion")),Nombre(TEXT("adhesión venular")));
        Foto(TEXT("sangre_04_venula"));
    }
    if(f==36){
        L::Orden(A,TEXT("pr.valor.hb.nivel"),7./11.);
        L::Orden(A,TEXT("pr.valor.hb.carga"),1.);
    }
    if(f==39){
        Ver(H.F.Carga>.99&&FMath::Abs(H.F.Nivel-7.)<.001&&Tiene(TEXT("pr.valor.hb.carga")),Nombre(TEXT("regreso a la célula y fibras")));
        Foto(TEXT("sangre_05_celula"));
    }
    if(f==40)Salto(62);
    if(f==44){
        L::Orden(A,TEXT("pr.valor.hb.transito"),.92);
        L::Orden(A,TEXT("pr.valor.hb.demora"),.06);
        Ver(H.F.Transito>H.F.Demora&&Tiene(TEXT("pr.valor.hb.transito")),Nombre(TEXT("dos tiempos independientes")));
    }
    if(f==48)Foto(TEXT("sangre_06_duracion"));
    if(f==49)Salto(74);
    if(f==53){
        Ver(D.Imagen.IsValid()&&H.F.Transito==225.&&Tiene(TEXT("pr.valor.hb.regla")),Nombre(TEXT("regla sobre la imagen original")));
        Foto(TEXT("sangre_07_calibracion"));
    }
    if(f==54){
        L::Orden(A,TEXT("pr.valor.hb.regla"),167./300.);
    }
    if(f==55)Ver(D.Explicacion().Contains(TEXT("5,00")),Nombre(TEXT("distinguir píxeles de micrómetros")));
    if(f==57)Salto(100);
    if(f==61){
        Ver(A.E.Piel[0].V.Num()>3000&&D.Es3D()&&D.PasoActual().Id==TEXT("diana"),Nombre(TEXT("modelo ideal de hidroxiurea")));
        Foto(TEXT("sangre_08_farmaco"));
    }
    if(f==62)Salto(102);
    if(f==66){
        Ver(D.Notas.Num()==4&&D.Es3D()&&H.Cadenas[10].Cadena==TEXT("G"),Nombre(TEXT("cuatro cadenas de hemoglobina fetal")));
        Foto(TEXT("sangre_09_gamma"));
    }
    if(f==67)Salto(107);
    if(f==71){
        Ver(A.E.Organos.Contains(2055)&&A.E.Organos.Contains(1744)&&Tiene(TEXT("pr.hb.esplenico")),Nombre(TEXT("conexión al filtro esplénico")));
        Foto(TEXT("sangre_10_bazo"));
    }
    if(f==72)Salto(116);
    if(f==76){
        Ver(!D.Es3D()&&H.Pruebas->GetObjectField(TEXT("msh"))->GetIntegerField(TEXT("n"))==299&&D.PasoActual().Id==TEXT("cuartiles"),Nombre(TEXT("ensayo de 299 adultos")));
        Foto(TEXT("sangre_11_resultado"));
    }
    static const TCHAR* Ordenes[]={TEXT("hidroxiurea"),TEXT("hplc"),TEXT("2hbs"),TEXT("densidad electronica"),TEXT("frotis"),TEXT("crisis falciforme")};
    constexpr int Destinos[]={98,86,19,40,71,57};
    if(f>=78&&f<102&&f%4==2){
        int n=(f-78)/4;
        const bool ok=L::Comando(A,Ordenes[n]);
        Ver(ok&&A.Proteinas&&A.Proteinas->Frase+1==Destinos[n],Nombre(Ordenes[n]));
    }
    if(f==102)Salto(107);
    if(f==106){
        if(Tiene(TEXT("pr.hb.esplenico")))A.Tocar(TEXT("pr.hb.esplenico"));
        else L::Cerrar(A,false);
        return;
    }
    if(f==114){
        Ver(D.Pausa&&D.Ajuste&&!D.Es3D()&&D.Frase==115&&H.F.Estudio==2&&Tiene(TEXT("pr.hb.msh.3"))&&D.Referencia()==H.Fuentes.FindRef(TEXT("tabla")),Nombre(TEXT("mediana y tramos")));
        Foto(TEXT("sangre_13_medianas"));
    }
    if(f==115){
        A.Tocar(TEXT("pr.hb.msh.3"));
    }
    if(f==118){
        Ver(H.F.Estudio==3&&D.Explicacion().Contains(TEXT("persona"))&&Tiene(TEXT("pr.hb.msh.4")),Nombre(TEXT("personas con complicación torácica")));
        Foto(TEXT("sangre_14_torax"));
    }
    if(f==119){
        A.Tocar(TEXT("pr.hb.msh.4"));
    }
    if(f==122){
        Ver(H.F.Estudio==4&&D.Explicacion().Contains(TEXT("logarítmica"))&&D.Frase==115&&D.Pausa,Nombre(TEXT("intervalo aproximado y reloj en pausa")));
        Foto(TEXT("sangre_15_intervalo"));
    }
    if(f==123){
        A.Tocar(TEXT("pr.hb.msh.1"));
    }
    if(f==126){
        Ver(H.F.Estudio==1&&D.Explicacion().Contains(TEXT("denominadores"))&&Tiene(TEXT("pr.hb.msh.0")),Nombre(TEXT("descripción de la fracción fetal")));
        Foto(TEXT("sangre_16_porcentajes"));
    }
    if(f==127){
        A.Tocar(TEXT("pr.hb.msh.0"));
    }
    if(f==129){
        Ver(!D.Ajuste&&D.Pausa&&!H.F.Estudio&&D.Frase==115&&FMath::Abs(D.T-D.Inicio[115])<.05,Nombre(TEXT("volver a las tasas sin mover el reloj")));
        L::Cerrar(A,false);return;
    }
    if(f==134){
        Ver(D.Pausa&&D.Ajuste&&!D.Es3D()&&H.F.Estudio==1&&D.Frase==101,Nombre(TEXT("desde el fármaco a las mediciones")));
        A.Tocar(TEXT("pr.hb.msh.0"));
    }
    if(f==138){
        Ver(D.Pausa&&!D.Ajuste&&D.Es3D()&&Tiene(TEXT("pr.hb.msh.1"))&&D.Notas.Num()==4,Nombre(TEXT("retorno a las cuatro cadenas")));
        D.Girar({15.,-7.});D.Acercar(1.);
        A.Tocar(TEXT("pr.hb.msh.1"));
    }
    if(f==141)A.Tocar(TEXT("reto.abrir"));
    if(f==144)A.Tocar(TEXT("reto.volver"));
    if(f==148){
        Ver(!D.Ejercicio&&H.F.Estudio==1&&D.Pausa&&D.Ajuste&&D.Manual&&D.Zoom>1.11&&FMath::Abs(D.Giro+4.8)<.001,Nombre(TEXT("restauración de la medición y la cámara al practicar")));
        A.Tocar(TEXT("pr.hb.msh.0"));
    }
    if(f==151){
        Ver(D.Es3D()&&D.Manual&&D.Zoom>1.11&&D.Frase==101&&FMath::Abs(D.T-D.Inicio[101])<.05,Nombre(TEXT("volver a la escala molecular original")));
        Salto(5);
    }
    if(f==155){
        Ver(D.Notas.Num()>=3&&D.PasoActual().Id==TEXT("entrada")&&D.Notas.ContainsByPredicate([](const auto& V){return V.Texto.Contains(TEXT("Rama al sóleo"));}),Nombre(TEXT("rama arterial visible al entrar")));
        Foto(TEXT("sangre_17_rama"));
    }
    if(f==156){
        D.Girar({-33.,26.});D.Acercar(1.);
        L::Orden(A,TEXT("pr.valor.hb.nivel"),3.34/11.);
    }
    if(f==159){
        Ver(D.Manual&&D.Zoom>1.11&&D.Altura>7.7&&FMath::Abs(D.Giro-10.56)<.001&&FMath::Abs(H.F.Nivel-3.34)<.01,Nombre(TEXT("giro y acercamiento manual sobre capilares")));
        Foto(TEXT("sangre_18_redmusculo"));
    }
    if(f>=160&&f<176){
        const int n=(f-160)/4;
        if(f%4==0)Salto(36+n);
        if(f%4==3){
            Ver(D.Es3D()&&!D.Manual&&!D.Ajuste&&D.Frase==35+n,Nombre(TEXT("lectura del registro de difracción "))+FString::FromInt(n+1));
            Foto(FString::Printf(TEXT("sangre_%02d_difraccion"),n+19));
        }
    }
    if(f==176){D.Girar({40.,10.});D.Acercar(1.);}
    if(f==180){
        Ver(D.Es3D()&&D.Manual&&D.Notas.Num()>=3&&D.Frase==38,Nombre(TEXT("regresar al modelo después de la difracción")));
        Foto(TEXT("sangre_23_cristal"));
    }
    if(f==181){
        L::Cerrar(A,false);return;
    }
}
