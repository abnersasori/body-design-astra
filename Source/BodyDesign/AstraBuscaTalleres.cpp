#include "AstraBuscaTalleres.h"
#include "AstraPantalla.h"
#include "AstraRealidad.h"
#include "AstraTaller.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Misc/FileHelper.h"
#include "AstraIndiceTalleres.h"

// La caché pertenece a la instancia del atlas. Ningún fragmento de la práctica se agrega
// a Capitulos, Coincidencias ni Respuesta. El atlas sigue resolviendo sus consultas de siempre.
struct FAstraIndiceGuias {
    AstraIndiceTalleres::Indice Datos;
    TArray<AstraIndiceTalleres::Acierto> Filas;
    FString Texto,Aviso,PanelVisita,BaseVisita,TextoVisita;
    int32 Tipo=0,Posicion=0,Frase=0;
    bool Abierto=false,Calculado=false,Retomar=false,Traspaso=false;
};

namespace AstraBuscaTalleres {
using A=FAstraAtlas;
using P=FAstraPintor;
using B=FAstraIndiceGuias;
using D=AstraIndiceTalleres::Documento;
static constexpr int32 Pagina=5;
static FString S(const std::string& V){return FString(UTF8_TO_TCHAR(V.c_str()));}
static const D* Elegido(const B& I){
    if(!I.Filas.IsValidIndex(I.Posicion))return nullptr;
    return &I.Datos.Docs[std::size_t(I.Filas[I.Posicion].Doc)];
}
static void Seleccionar(B& I,int32 J){
    I.Posicion=FMath::Clamp(J,0,FMath::Max(0,I.Filas.Num()-1));
    I.Frase=I.Filas.IsValidIndex(I.Posicion)?I.Filas[I.Posicion].Frase:0;
    I.Aviso.Reset();
}
static void Filtrar(A& Atlas,B& I){
    if(I.Calculado&&Atlas.Consulta==I.Texto)return;
    I.Texto=Atlas.Consulta;I.Calculado=true;I.Filas.Reset();
    const FString Entrada=I.Texto.TrimStartAndEnd();
    const auto R=I.Datos.Buscar(TCHAR_TO_UTF8(*Entrada));
    for(const auto& F:R){
        const auto& Doc=I.Datos.Docs[std::size_t(F.Doc)];
        const bool Clinica=Doc.Panel=="aula.publicacion";
        if((I.Tipo==1&&!Clinica)||(I.Tipo==2&&Clinica))continue;
        I.Filas.Add(F);
    }
    Seleccionar(I,0);
}
static bool Leer(A& Atlas,B& I){
    if(!I.Datos.Docs.empty())return true;
    TArray<uint8> Bin;
    if(!FFileHelper::LoadFileToArray(Bin,*AstraDatos::Ruta(TEXT("indice_talleres.bin")))||
       !I.Datos.Cargar(Bin.GetData(),std::size_t(Bin.Num())))return false;
    for(const D& Doc:I.Datos.Docs){
        if(!Atlas.Indice.Contains(S(Doc.Base))){
            I.Datos=AstraIndiceTalleres::Indice();
            return false;
        }
    }
    I.Calculado=false;
    return true;
}
bool Activo(const A& Atlas){
    return Atlas.Panel==TEXT("buscar")&&Atlas.IndiceGuias&&Atlas.IndiceGuias->Abierto;
}
bool ConRegreso(const A& Atlas){
    if(Atlas.Grabador||!Atlas.IndiceGuias)return false;
    const auto& I=*Atlas.IndiceGuias;
    return !I.PanelVisita.IsEmpty()&&Atlas.Panel==I.PanelVisita&&Atlas.Cap().Id==I.BaseVisita;
}
static void LimpiarVisita(B& I){
    I.PanelVisita.Reset();I.BaseVisita.Reset();I.TextoVisita.Reset();I.Traspaso=false;
}
static void Volver(A& Atlas,B& I){
    // En realidad aumentada, Esc cancela antes la petición de cámara si estaba abierta.
    if(Atlas.MesaRA){
        AstraRealidad::Tocar(Atlas,TEXT("atras"),.5);
        if(Atlas.MesaRA)return;
    }
    AstraTaller::Cerrar(Atlas);Atlas.PararVoz();
    // Cerrar la mesa restaura el filtro y la cámara guardados al entrar. Los cortes
    // de la TC son una visita anidada y tienen su propio regreso al comparador.
    if(I.PanelVisita==TEXT("piezas")){
        if(Atlas.Panel==TEXT("tc"))Atlas.MandoPieza(TEXT("atras"));
        if(Atlas.Panel==TEXT("piezas"))Atlas.MandoPieza(TEXT("formas.volver"));
    }
    Atlas.SigueTaller=false;Atlas.Pausa=true;Atlas.Restaurando=I.Retomar;
    Atlas.ContextoPrevio.Reset();Atlas.Estado.Reset();Atlas.RelojMesa=-1.;
    Atlas.PaginaRelacion=0;Atlas.Arrastre=false;Atlas.Panel=TEXT("buscar");
    Atlas.Consulta=I.TextoVisita;
    I.Abierto=true;LimpiarVisita(I);
}
static void Visitar(A& Atlas,B& I,bool Clase,bool Desde){
    const D* Doc=Elegido(I);if(!Doc||Atlas.Grabador)return;
    const FString Base=S(Doc->Base);
    const int32* K=Atlas.Indice.Find(Base);
    if(!K||!Atlas.Capitulos.IsValidIndex(*K))return;
    I.Aviso.Reset();I.Abierto=false;
    if(Clase){LimpiarVisita(I);Atlas.Ver(*K);return;}
    const FString Panel=S(Doc->Panel),Id=S(Doc->Id);
    const bool Retomar=Atlas.Restaurando;
    const FString Entrada=Atlas.Consulta;
    // Ver actualiza el historial y llama a AstraRutas::Preparar. Al salir de una ruta
    // se descarta su itinerario, sin reproducir la primera sílaba de la clase de destino.
    const bool Silencio=Atlas.Silenciar;
    Atlas.Silenciar=true;
    if(Atlas.Actual!=*K||Atlas.RutaActiva>=0)Atlas.Ver(*K);
    else {Atlas.PararVoz();Atlas.Panel.Reset();Atlas.ContextoPrevio.Reset();}
    Atlas.Silenciar=Silencio;Atlas.Pausa=true;Atlas.SigueTaller=false;Atlas.Restaurando=false;
    Atlas.PaginaRelacion=0;Atlas.Estado.Reset();Atlas.RelojMesa=-1.;
    I.Retomar=Retomar;I.TextoVisita=Entrada;
    // El panel se obtiene de una lista validada, nunca del texto de la consulta.
    // La mesa AR arranca con la demostración sintética y no solicita ningún dispositivo.
    if(Panel==TEXT("piezas"))Atlas.MandoPieza(TEXT("formas.ir.2242"));
    else Atlas.Tocar(Panel);
    I.PanelVisita=Panel;I.BaseVisita=Base;
    const bool Liga=Atlas.Panel==Panel&&Atlas.Cap().Id==Base&&
        (Panel!=TEXT("aula.publicacion")||Atlas.Vinculo(TEXT("alteracion"))==Base.Mid(3));
    if(!Liga||!AstraTaller::Iniciar(Atlas,Id,Desde?I.Frase:-1)){
        Volver(Atlas,I);
        I.Aviso=TEXT("No se pudo iniciar esta guía. Podés abrir la clase relacionada.");
        return;
    }
    Atlas.SigueTaller=false;
    if(Atlas.RutaActiva>=0)Atlas.GuiaVista=true;
}
bool Mando(A& Atlas,const FString& O){
    if(Atlas.Grabador)return false;
    if(Atlas.IndiceGuias&&!Atlas.IndiceGuias->PanelVisita.IsEmpty()){
        auto& I=*Atlas.IndiceGuias;
        // El visor cambia de lección y abre su destino con una segunda llamada a Tocar.
        // Se mantiene la primera consulta sólo para ese destino, ya validado en el atlas.
        if(I.Traspaso){
            I.Traspaso=false;
            if(Atlas.Cap().Id==I.BaseVisita&&O==I.PanelVisita)return false;
        }
        const bool Dentro=ConRegreso(Atlas);
        const bool DesdeEstudio=I.PanelVisita==TEXT("aula.publicacion")&&Atlas.Panel==TEXT("lupa_molecula")&&
            Atlas.Cap().Id==I.BaseVisita&&Atlas.ContextoPrevio==I.PanelVisita;
        if((Dentro||DesdeEstudio)&&Atlas.Panel==TEXT("lupa_molecula")){
            if(O==TEXT("mol.tratamiento")||O==TEXT("mol.enfermedad")){LimpiarVisita(I);return false;}
            if(O==TEXT("mol.estudio")||O.StartsWith(TEXT("mol.abrir."))){
                const bool Estudio=O==TEXT("mol.estudio");
                const FString Base=I.BaseVisita.StartsWith(TEXT("fx_"))?I.BaseVisita.Mid(3):I.BaseVisita;
                const FString Destino=Estudio?FString(TEXT("fx_"))+Base:O.Mid(10);
                // Al reelegir la diana del mismo caso el visor conserva el capítulo fx_
                // y su publicación de origen. El primer cierre vuelve a esa publicación.
                if(!Estudio&&Destino==Base)return false;
                const FString Panel=Estudio?TEXT("aula.publicacion"):TEXT("lupa_molecula");
                for(const auto& Doc:I.Datos.Docs){
                    if(S(Doc.Base)==Destino&&S(Doc.Panel)==Panel&&Atlas.Indice.Contains(Destino)){
                        I.Traspaso=true;I.PanelVisita=Panel;I.BaseVisita=Destino;
                        return false;
                    }
                }
            }
        }
        const bool Formas=I.PanelVisita==TEXT("piezas")&&Atlas.Cap().Id==I.BaseVisita;
        const bool DesdeTC=Formas&&Atlas.Panel==TEXT("tc");
        // El primer Esc en la TC vuelve a la misma comparación. Un segundo Esc,
        // el botón Volver o la orden de búsqueda recuperan la selección del taller.
        if(!DesdeTC&&!DesdeEstudio&&!Dentro)LimpiarVisita(I);
        else if(O==TEXT("buscar")||O==TEXT("gt.volver")||
                (!DesdeTC&&!DesdeEstudio&&(O==TEXT("atras")||(Formas&&(O==TEXT("formas.volver")||O==TEXT("piezas")))))){
            Volver(Atlas,I);return true;
        }
    }
    if(Atlas.Panel!=TEXT("buscar")){
        if(Atlas.IndiceGuias)Atlas.IndiceGuias->Abierto=false;
        return false;
    }
    if(O==TEXT("gt.abrir")){
        if(!Atlas.IndiceGuias)Atlas.IndiceGuias=MakeShared<B>();
        B& I=*Atlas.IndiceGuias;I.Abierto=true;
        Leer(Atlas,I);Filtrar(Atlas,I);return true;
    }
    if(!Activo(Atlas))return false;
    B& I=*Atlas.IndiceGuias;
    if(O==TEXT("gt.atlas")){
        I.Abierto=false;
        if(Atlas.Consulta.TrimStartAndEnd().IsEmpty()){Atlas.Coincidencias.Reset();Atlas.Respuesta.Reset();}
        else Atlas.Consultar(Atlas.Consulta);
        return true;
    }
    if(O==TEXT("atras")||O==TEXT("buscar")){
        if(Atlas.Consulta.TrimStartAndEnd().IsEmpty()){Atlas.Coincidencias.Reset();Atlas.Respuesta.Reset();}
        I.Abierto=false;return false;
    }
    if(O==TEXT("borrar")){
        Atlas.Consulta.Reset();Atlas.Coincidencias.Reset();Atlas.Respuesta.Reset();
        I.Calculado=false;Filtrar(Atlas,I);return true;
    }
    if(O==TEXT("consultar")){I.Calculado=false;Filtrar(Atlas,I);return true;}
    if(O==TEXT("gt.todos")||O==TEXT("gt.estudios")||O==TEXT("gt.instrumentos")){
        I.Tipo=O==TEXT("gt.todos")?0:O==TEXT("gt.estudios")?1:2;I.Calculado=false;Filtrar(Atlas,I);return true;
    }
    if(!(O.StartsWith(TEXT("gt."))||O==TEXT("arriba")||O==TEXT("abajo")))return false;
    if(I.Texto!=Atlas.Consulta){Filtrar(Atlas,I);return true;}
    if(O.StartsWith(TEXT("gt.fila."))){
        const int32 J=FCString::Atoi(*O.Mid(8));
        if(I.Filas.IsValidIndex(J))Seleccionar(I,J);
        return true;
    }
    if(O==TEXT("gt.subir")||O==TEXT("gt.bajar")){
        Seleccionar(I,I.Posicion+(O==TEXT("gt.subir")?-1:1));return true;
    }
    if(O==TEXT("gt.sig")||O==TEXT("gt.ant")||O==TEXT("arriba")||O==TEXT("abajo")){
        const int32 Dir=O==TEXT("gt.sig")||O==TEXT("abajo")?1:-1;
        const int32 J=(I.Posicion/Pagina+Dir)*Pagina;
        if(I.Filas.IsValidIndex(J))Seleccionar(I,J);
        return true;
    }
    const D* Doc=Elegido(I);if(!Doc)return true;
    if(O==TEXT("gt.menos")||O==TEXT("gt.mas")){
        I.Frase=FMath::Clamp(I.Frase+(O==TEXT("gt.menos")?-1:1),0,int32(Doc->Frases.size())-1);
        I.Aviso.Reset();return true;
    }
    if(O==TEXT("gt.cita")){
        const auto& F=Doc->Frases[std::size_t(I.Frase)];
        const auto& Fuente=Doc->Citas[F.Cita];
        FPlatformApplicationMisc::ClipboardCopy(*S(Fuente.URL));
        I.Aviso=TEXT("Enlace copiado");return true;
    }
    if(O==TEXT("gt.clase")||O==TEXT("gt.inicio")||O==TEXT("gt.fragmento")){
        Visitar(Atlas,I,O==TEXT("gt.clase"),O==TEXT("gt.fragmento"));return true;
    }
    return true;
}
bool RotuloRegreso(P& Pincel){
    if(!ConRegreso(Pincel.A))return false;
    Pincel.Boton(17.,11.,214.,42.,TEXT("‹   Volver a los talleres"),TEXT("gt.volver"),false,12,Pincel.Menta);
    return true;
}

static void Detalle(P& Pincel,B& I,const D& Doc,double X,double W){
    const auto& F=Doc.Frases[std::size_t(I.Frase)];
    const auto& Ref=Doc.Citas[F.Cita];
    const bool Clinica=Doc.Panel=="aula.publicacion";
    const uint32 Color=Clinica?Pincel.Oro:Pincel.Menta;
    const double Y=293.,L=X+25.,An=W-50.,Derecha=L+An;
    const int32 K=I.Frase+1,N=int32(Doc.Frases.size());
    auto& Atlas=Pincel.A;
    const FString Reloj=Pincel.Minutos(double(F.Milisegundos)*.001);
    Pincel.Caja(X,Y,W,555.,Pincel.Tarjeta);
    Pincel.Caja(X,Y,4.,555.,Color);
    const FString Tipo=Clinica?TEXT("LECTURA DE UN ESTUDIO"):
        Doc.Panel=="lupa_molecula"?TEXT("PRÁCTICA INSTRUMENTAL   ·   MOLÉCULA"):TEXT("PRÁCTICA INSTRUMENTAL");
    Pincel.Txt(L,Y+17.,Tipo+TEXT("     /     ")+S(Doc.Grupo),11,Color,true,An);
    Pincel.Txt(L,Y+43.,S(Doc.Titulo),18,Pincel.Blanco,true,An);
    Pincel.Parrafo(L,Y+83.,An,S(Doc.Medicion),12,Pincel.Gris,3);
    Pincel.Caja(L,Y+157.,An,1.,Pincel.Linea);
    const FString Pos=FString::Printf(TEXT("GUÍA   %02d / %02d     ·     "),K,N)+Reloj+TEXT("     ·     ")+S(F.Categoria);
    Pincel.Txt(L,Y+178.,Pos,11,Pincel.Menta,true,An-112.);
    if(K>1)Pincel.Boton(Derecha-97.,Y+170.,44.,33.,TEXT("‹"),TEXT("gt.menos"),false,15);
    if(K<N)Pincel.Boton(Derecha-44.,Y+170.,44.,33.,TEXT("›"),TEXT("gt.mas"),false,15);
    Pincel.Parrafo(L,Y+217.,An,S(F.Voz),14,Pincel.Blanco,4);
    Pincel.Caja(L,Y+325.,An,1.,Pincel.Linea);
    Pincel.Txt(L,Y+346.,TEXT("REFERENCIA DE LA GUÍA"),10,Pincel.Tenue,true,An-163.);
    Pincel.Boton(Derecha-153.,Y+337.,153.,35.,I.Aviso==TEXT("Enlace copiado")?I.Aviso:TEXT("Copiar enlace"),TEXT("gt.cita"),false,11,Pincel.Menta);
    Pincel.Txt(L,Y+378.,S(Ref.Nombre),12,Pincel.Blanco,true,An);
    Pincel.Txt(L,Y+404.,S(Ref.URL),11,Pincel.Gris,false,An);
    Pincel.Caja(L,Y+438.,An,1.,Pincel.Linea);
    const int32 J=Atlas.Indice.FindRef(S(Doc.Base));
    if(Atlas.Capitulos.IsValidIndex(J)){
        const auto& Cap=Atlas.Capitulos[J];
        Pincel.Txt(L,Y+451.,TEXT("Clase relacionada   ·   ")+Cap.Titulo,12,Pincel.Gris,false,An);
    }
    const double BAn=(An-22.)/3.;
    Pincel.Boton(L,Y+491.,BAn,43.,TEXT("Abrir práctica"),TEXT("gt.inicio"),true,12);
    Pincel.Boton(L+BAn+11.,Y+491.,BAn,43.,TEXT("Desde ")+Reloj,TEXT("gt.fragmento"),false,12,Pincel.Menta);
    Pincel.Boton(L+2.*(BAn+11.),Y+491.,BAn,43.,TEXT("Ir a la clase"),TEXT("gt.clase"),false,12);
}
bool Mostrar(P& Pincel){
    auto& Atlas=Pincel.A;
    const double W=Pincel.W;
    const bool Elegida=Activo(Atlas);
    Pincel.Boton(W-757.,99.,187.,41.,TEXT("Red de fuentes   F2"),TEXT("red.abrir"),false,12,Pincel.Menta);
    Pincel.Boton(W-560.,99.,175.,41.,TEXT("Atlas   ·   ")+FString::FromInt(Atlas.Capitulos.Num()),TEXT("gt.atlas"),!Elegida,12);
    Pincel.Boton(W-375.,99.,184.,41.,TEXT("Talleres"),TEXT("gt.abrir"),Elegida,12);
    if(!Elegida)return false;
    B& I=*Atlas.IndiceGuias;
    Filtrar(Atlas,I);
    Pincel.Txt(60,109,TEXT("Buscar en los talleres"),20,Pincel.Menta,true,W-849.);
    if(I.Datos.Docs.empty()){
        Pincel.Parrafo(60.,194.,W-140.,TEXT("No se pudo leer el índice de talleres de esta edición. Las clases se pueden consultar en la pestaña Atlas."),15,Pincel.Gris,3);
        return true;
    }
    const bool Error=!I.Aviso.IsEmpty()&&I.Aviso!=TEXT("Enlace copiado");
    Pincel.Txt(60,159,Error?I.Aviso:TEXT("Buscá por estudio, instrumento, medición o autor. Los fragmentos pertenecen a la guía narrada de cada taller."),13,Error?Pincel.Oro:Pincel.Gris,false,W-129.);
    Pincel.Caja(60,212,W-383,54,Pincel.Clara);
    Pincel.Txt(77,227,Atlas.Consulta.IsEmpty()?TEXT("Probá con  «fracción de eyección»,  «DOSE»  o  «PDB 7VSI»."):Atlas.Consulta+TEXT(" |"),14,Atlas.Consulta.IsEmpty()?Pincel.Tenue:Pincel.Blanco,false,W-422.);
    Pincel.Boton(W-307.,212.,126.,54.,TEXT("Buscar"),TEXT("consultar"),true,12);
    Pincel.Boton(W-168.,212.,106.,54.,TEXT("Limpiar"),TEXT("borrar"),false,12);
    const double L=60.,An=FMath::Min(604.,W*.353),X=L+An+24.,Der=W-62.;
    const int32 Num=I.Filas.Num(),Suma=int32(I.Datos.Docs.size());
    int32 Estudios=0;
    for(auto& Doc:I.Datos.Docs)if(Doc.Panel=="aula.publicacion")++Estudios;
    Pincel.Boton(L,293.,An*.26-6.,41.,FString::Printf(TEXT("Todos   %d"),Suma),TEXT("gt.todos"),I.Tipo==0,11);
    Pincel.Boton(L+An*.26,293.,An*.34-6.,41.,FString::Printf(TEXT("Estudios   %d"),Estudios),TEXT("gt.estudios"),I.Tipo==1,11);
    Pincel.Boton(L+An*.60,293.,An*.40,41.,FString::Printf(TEXT("Instrumentos   %d"),Suma-Estudios),TEXT("gt.instrumentos"),I.Tipo==2,11);
    if(!Num){
        Pincel.Parrafo(L,381.,An,TEXT("No hay talleres que coincidan con esta búsqueda y este filtro."),14,Pincel.Blanco,3);
        Pincel.Parrafo(L,462.,An,TEXT("Probá con un nombre de estudio o de una variable. También podés consultar las explicaciones del atlas."),12,Pincel.Gris,4);
        Pincel.Boton(L,583.,An,45.,TEXT("Buscar en las clases del atlas"),TEXT("gt.atlas"),true,12);
        return true;
    }
    const int32 Ini=(I.Posicion/Pagina)*Pagina;
    for(int32 J=Ini;J<FMath::Min(Ini+Pagina,Num);++J){
        const auto& Fila=I.Filas[J];
        const auto& Doc=I.Datos.Docs[std::size_t(Fila.Doc)];
        const auto& F=Doc.Frases[std::size_t(Fila.Frase)];
        const double Y=350.+(J-Ini)*88.;
        const bool Seleccionada=I.Posicion==J;
        const bool Encima=Pincel.Cursor.X>=L&&Pincel.Cursor.X<L+An&&Pincel.Cursor.Y>=Y&&Pincel.Cursor.Y<Y+81.;
        const uint32 C=Doc.Panel=="aula.publicacion"?Pincel.Oro:Pincel.Menta;
        Pincel.Caja(L,Y,An,81.,Seleccionada?0x184039:Encima?Pincel.Clara:Pincel.Tarjeta);
        if(Seleccionada)Pincel.Caja(L,Y,4.,81.,Pincel.Menta);
        Pincel.Txt(L+16.,Y+12.,S(Doc.Titulo),14,Pincel.Blanco,true,An-46.);
        Pincel.Txt(L+16.,Y+46.,S(Doc.Citas[F.Cita].Nombre),11,C,false,An-45.);
        Pincel.Txt(L+An-25.,Y+23.,TEXT("›"),17,C,true);
        Pincel.Hit(L,Y,An,81.,TEXT("gt.fila.")+FString::FromInt(J));
    }
    Pincel.Txt(L,807.,FString::Printf(TEXT("%d – %d  de  %d"),Ini+1,FMath::Min(Ini+Pagina,Num),Num),12,Pincel.Gris,true,An-155.);
    if(Ini>0)Pincel.Boton(L+An-133.,799.,61.,38.,TEXT("‹"),TEXT("gt.ant"),false,15);
    if(Ini+Pagina<Num)Pincel.Boton(L+An-61.,799.,61.,38.,TEXT("›"),TEXT("gt.sig"),false,15);
    if(const auto* Doc=Elegido(I))Detalle(Pincel,I,*Doc,X,Der-X);
    return true;
}
}

