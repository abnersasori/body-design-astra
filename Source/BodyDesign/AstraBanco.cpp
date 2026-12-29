#include "AstraProteinas.h"
#include "AstraHematologia.h"
#include "AstraPepsina.h"
#include "ImageUtils.h"
#include "ImageCore.h"

namespace AstraBanco {
struct FEntrada{const TCHAR* Clave;const TCHAR* Nombre;const TCHAR* Eje;};
static constexpr FEntrada Salas[]={
    {TEXT("estructura"),TEXT("Hemoglobina"),TEXT("SANGRE   /   FORMA Y FUNCIÓN")},
    {TEXT("bohr"),TEXT("Efecto Bohr"),TEXT("MÚSCULO   /   TRANSPORTE DE OXÍGENO")},
    {TEXT("bicarbonato"),TEXT("pH arterial"),TEXT("PULMÓN Y RIÑÓN   /   EQUILIBRIO ÁCIDO-BASE")},
    {TEXT("colageno"),TEXT("Colágeno"),TEXT("PIEL   /   DAÑO TÉRMICO")},
    {TEXT("bomba"),TEXT("Bomba gástrica"),TEXT("ESTÓMAGO   /   FARMACOLOGÍA")},
    {TEXT("pepsina"),TEXT("Pepsina"),TEXT("ESTÓMAGO   /   ENZIMAS Y ACTIVIDAD")},
    {TEXT("escucha"),TEXT("Auscultación"),TEXT("PULMÓN   /   ACÚSTICA")},
    {TEXT("falciforme"),TEXT("Hb S"),TEXT("SANGRE   /   ANEMIA FALCIFORME")}
};
}
void FAstraProteinas::Ficha(Pinta& P,const FString& T1,const FString& V1,const FString& T2,const FString& V2,const FString& Info,uint32 Color){
    const double X=Panel.X+24.,Y=Panel.Y+93.,W=Panel.W-48.;
    P.Linea2(X,Y,X+W,Y,P.Linea);
    P.Txt(X,Y+16,T1,11.5,P.Gris,false,W);
    P.Txt(X,Y+39,V1,20,Color,true,W);
    P.Txt(X,Y+94,T2,11.5,P.Gris,false,W);
    P.Txt(X,Y+117,V2,18,P.Blanco,true,W);
    P.Linea2(X,Y+166,X+W,Y+166,P.Linea);
    P.Parrafo(X,Y+183,W,Info,13.1,P.Gris,5);
}
void FAstraProteinas::Regular(Pinta& P,int I,const FString& T1,const FString& V1,double U,const FString& Accion,uint32 Color){
    const double X=Panel.X+25.,Y=Panel.Y+Panel.H-175.+I*67.,W=Panel.W-50.;
    P.Txt(X,Y,T1,12,P.Gris,false,W*.63);
    P.Txt(X+W*.64,Y,V1,13,Color,true,W*.36,2);
    const double Q=FMath::Clamp(U,0.,1.);
    P.Caja(X,Y+34,W,4,0x344D60);
    if(Q>.0)P.Caja(X,Y+34,W*Q,4,Color);
    P.Caja(X+W*Q-4,Y+27,8,18,Color);
    P.Hit(X,Y+20,W,34,TEXT("pr.valor.")+Accion);
}
void FAstraProteinas::Escala(Pinta& P,double X,double Y,double W,double H,int Nx,int Ny,double Dx,double Dy,int DecX,int DecY,double X0,double Y0){
    for(int n=0;n<=Ny;++n){
        const double U=Y+H*(1.-n/double(Ny));
        P.Linea2(X,U,X+W,U,n?P.Linea:P.Tenue,n?1.:1.6);
        P.Txt(X-68,U-10,Num(Y0+Dy*n,DecY),12,P.Gris,false,58,2);
    }
    for(int i=0;i<=Nx;++i){
        const double U=X+W*i/Nx;
        P.Linea2(U,Y,U,Y+H,i?P.Linea:P.Tenue,i?1.:1.6);
        P.Txt(U-30,Y+H+10,Num(X0+Dx*i,DecX),12,P.Gris,false,60,1);
    }
}
void FAstraProteinas::AlinearImagen(Pinta& P,const FString& NombreImg,double X,double Y,double W,double H,double X0,double Y0,double W0,double H0,double& Ox,double& Oy,double& U){
    U=0.;
    if(NombreImg!=Archivo||!Imagen.IsValid()){
        TArray<uint8> F;
        if(NombreImg!=FPaths::GetCleanFilename(NombreImg)||(!NombreImg.EndsWith(TEXT(".jpg"))&&!NombreImg.EndsWith(TEXT(".png"))))return;
        if(!FFileHelper::LoadFileToArray(F,*AstraDatos::Ruta(TEXT("proteinas/")+NombreImg)))return;
        // Una foto en gris se dibuja en Slate como textura RGB. Si se deja en
        // PF_G8 la muestra llega solo a R y falsea los valores de la placa.
        FImage Original;
        if(!FImageUtils::DecompressImage(F.GetData(),F.Num(),Original))return;
        if(Original.Format==ERawImageFormat::G8)Original.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        Imagen.Reset(FImageUtils::CreateTexture2DFromImage(Original));Archivo=NombreImg;
        if(Imagen.IsValid()){Pincel.SetResourceObject(Imagen.Get());Pincel.DrawAs=ESlateBrushDrawType::Image;}
    }
    if(!Imagen.IsValid()||W0<=0.||H0<=0.)return;
    U=FMath::Min(W/W0,H/H0);
    double x=X+(W-W0*U)*.5,y=Y+(H-H0*U)*.5;
    Ox=x-X0*U;Oy=y-Y0*U;
    P.L.PushClip(FSlateClippingZone(P.Geo(x,y,W0*U,H0*U)));
    FSlateDrawElement::MakeBox(P.L,++P.Z,P.Geo(Ox,Oy,Imagen->GetSizeX()*U,Imagen->GetSizeY()*U),&Pincel,ESlateDrawEffect::None,FLinearColor::White);
    P.L.PopClip();
}
void FAstraProteinas::Rotulos(Pinta& P){
    const auto& L=Lienzo;
    if(Medida.Distancia>.01){
        auto A=SobrePantalla(Medida.V0),B=SobrePantalla(Medida.V1);
        if(L.Contiene(A)&&L.Contiene(B)){
            const FVector2D Delta=B-A;
            const double Long=Delta.Size();
            auto Normal=FVector2D(Delta.Y,-Delta.X).GetSafeNormal();
            if(Normal.Y>0.)Normal*=-1.;
            if(Long<2.)Normal=FVector2D(0.,-1.);
            const auto C=A+Normal*44.,D=B+Normal*44.;
            const auto Medio=(C+D)*.5+Normal*17.;
            P.Linea2(A.X,A.Y,C.X,C.Y,P.Oro,1.5);
            P.Linea2(B.X,B.Y,D.X,D.Y,P.Oro,1.5);
            P.Linea2(C.X,C.Y,D.X,D.Y,P.Oro,2.);
            for(auto Q:{A,B}){
                P.Caja(Q.X-3,Q.Y-3,6,6,P.Oro);
            }
            P.Caja(Medio.X-48,Medio.Y-14,96,28,0x241D19,.94f);
            P.Txt(Medio.X-46,Medio.Y-11,Medida.Rotulo,13,P.Oro,true,92,1);
        }
    }
    TArray<double> Marcadas[2];
    for(const auto& N:Notas){
        const auto M=SobrePantalla(N.Lugar);
        if(!L.Contiene(M))continue;
        bool DerechaN=N.Lado?N.Lado==1:M.X>=L.CX();
        const double w=FMath::Min(201.,P.Mide(N.Texto,12,true)+26.);
        double y=FMath::Clamp(M.Y,L.Y+68,L.Y+L.H-70);
        auto& Bloque=Marcadas[DerechaN?1:0];
        const double y0=y;
        for(int i=1;i<10&&Bloque.ContainsByPredicate([y](double V){return FMath::Abs(y-V)<42.;});++i){
            y=FMath::Clamp(y0+((i%2)?1.:-1.)*46.*((i+1)/2),L.Y+64,L.Y+L.H-68);
        }
        Bloque.Add(y);
        const double x=DerechaN?L.X+L.W-w-19.:L.X+19.;
        const double j=DerechaN?x:x+w;
        P.Linea2(M.X,M.Y,j+(DerechaN?-19.:19.),y,N.Color,1.1,.82f);
        P.Linea2(j+(DerechaN?-19.:19.),y,j,y,N.Color,1.1,.82f);
        P.Caja(M.X-2.5,M.Y-2.5,5,5,N.Color);
        P.Caja(x,y-17,w,34,0x0C1B29,.94f);
        P.Caja(DerechaN?x+w-2:x,y-17,2,34,N.Color);
        P.Txt(x+9,y-10,N.Texto,12,P.Blanco,true,w-18,1);
    }
}

void FAstraProteinas::Trazar(Pinta& P){
    using namespace AstraBanco;
    Disponer(P.W,P.H);
    const bool Video=P.A.Grabador.IsValid();
    const auto& K=PasoActual();const auto& L=Lienzo;
    const double SX=Panel.X,SY=Panel.Y,SW=Panel.W;
    const double Barra=P.H-177.;
    int sel=0;for(int j=0;j<int(UE_ARRAY_COUNT(Salas));++j)if(Curso==Salas[j].Clave)sel=j;
    if(!Es3D())P.Caja(0.,0.,P.W,P.H,P.Fondo);
    else{
        P.Caja(0.,0.,P.W,L.Y,P.Fondo);
        P.Caja(0.,L.Y,L.X,L.H,P.Fondo);
        P.Caja(0.,L.Y+L.H,P.W,P.H-L.Y-L.H,P.Fondo);
        P.Caja(L.X+L.W,L.Y,P.W-L.X-L.W,L.H,P.Fondo);
        P.Hit(L.X,L.Y,L.W,L.H,TEXT("pr.girar"));
        Rotulos(P);
        if(!Video&&!Ejercicio){
            P.Boton(L.X+L.W-235,L.Y+L.H-45,39,32,TEXT("−"),TEXT("pr.alejar"),false,14);
            P.Boton(L.X+L.W-190,L.Y+L.H-45,39,32,TEXT("+"),TEXT("pr.acercar"),false,14);
            P.Boton(L.X+L.W-145,L.Y+L.H-45,130,32,TEXT("Centrar"),TEXT("pr.restaurar"),false,11);
        }
    }
    P.Caja(0.,0.,P.W,61.,0x0D1C29);
    P.Txt(27.,18.,TEXT("ANATOMY  /  ASTRA"),13,P.Blanco,true,184.);
    if(!Video){
        const double PasoX=(P.W-421.)/double(UE_ARRAY_COUNT(Salas));
        for(int j=0;j<int(UE_ARRAY_COUNT(Salas));++j){
            double XX=214.+j*PasoX;
            if(j==sel)P.Caja(XX+11,57.,PasoX-22.,4.,P.Menta);
            P.Txt(XX+7.,18.,Salas[j].Nombre,12,j==sel?P.Menta:P.Gris,j==sel,PasoX-14.,1);
            P.Hit(XX,2.,PasoX,58.,FString(TEXT("pr.ver."))+Salas[j].Clave);
        }
        P.Boton(P.W-191,12,166,37,P.A.Vista?TEXT("Volver a la zona"):TEXT("Volver a la clase"),TEXT("pr.fin"),false,11.7);
    }else{
        P.Txt(217.,18.,TEXT("LABORATORIO"),12,P.Menta,true,190.);
        P.Txt(P.W-704,18,Salas[sel].Eje,12,P.Gris,true,675.,2);
    }
    P.Txt(L.X,78,Titulo,22,P.Blanco,true,L.W-251.);
    if(!Ejercicio)P.Txt(L.X+L.W-235.,86.,FString::Printf(TEXT("PASO  %02d   /   %02d"),Frase+1,Etapas.Num()),12,P.Menta,true,234.,2);
    P.Caja(SX,SY,SW,Panel.H,P.Tarjeta);
    P.Caja(SX,SY,4,50.,P.Menta);
    P.Txt(SX+24,SY+14,TEXT("QUÉ OBSERVAR"),11,P.Menta,true,SW-48.);
    const FString NombrePaso=Ajuste?FString(TEXT("Tu comparación")):K.Etiqueta;
    const double TamPaso=FMath::Clamp(17.*(SW-51.)/FMath::Max(1.,double(P.Mide(NombrePaso,17,true))),13.,17.);
    P.Txt(SX+24,SY+42,NombrePaso,TamPaso,P.Blanco,true,SW-48.);
    if(!Es3D())P.Caja(L.X,L.Y,L.W,L.H,0x0E1C2B);
    if(Curso==TEXT("pepsina"))FAstraPepsina::Dibujar(*this,P);
    else if(SangreViva)SangreViva->Dibujar(*this,P);
    else if(Cristal())CristalFicha(P);
    else if(Curso==TEXT("bohr"))DibujarBohr(P);
    else if(Curso==TEXT("bomba"))DibujarBomba(P);
    else if(Curso==TEXT("colageno"))DibujarCortes(P);
    else if(Curso==TEXT("bicarbonato"))DibujarEquilibrio(P);
    else if(Curso==TEXT("escucha"))DibujarEscucha(P);
    if(!Video){
        const double Media=(SW-52.)*.5;
        P.Boton(SX+22,SY+Panel.H-43.,Media,32.,TEXT("Fuente    F"),TEXT("pr.fuente"),false,11,P.Menta);
        P.Boton(SX+30+Media,SY+Panel.H-43.,Media,32.,TEXT("Practicar"),TEXT("reto.abrir"),false,11,P.Oro);
    }else{
        P.Txt(SX+22,SY+Panel.H-38.,Fuentes[Referencia()],10.,P.Gris,false,SW-44.);
    }
    P.Caja(0.,Barra,P.W,177.,0x0C1926);
    P.Parrafo(65.,Barra+16.,P.W-130.,Explicacion(),17.,Ajuste?P.Menta:P.Blanco,2,true);
    P.Caja(27.,Barra+90.,P.W-54.,4.,0x36516A);
    P.Caja(27.,Barra+90.,(P.W-54.)*T/Total,4.,P.Menta);
    for(double I:Inicio)P.Caja(27.+I*(P.W-54.)/Total,Barra+87.,1.,10.,0x6EA7B2);
    P.Caja(24.+T*(P.W-54.)/Total,Barra+85.,6.,14.,P.Menta);
    P.Hit(27.,Barra+77.,P.W-54.,29.,TEXT("pr.tiempo"));
    const double Y=Barra+116.;
    P.Txt(27.,Y+8.,P.Minutos(T)+TEXT("  /  ")+P.Minutos(Total),13,P.Blanco,true,145.);
    if(!Video){
        P.Boton(192,Y,101,38,TEXT("Anterior"),TEXT("pr.menos"),false,12);
        P.Boton(301,Y,125,38,Fin?TEXT("Reiniciar"):Ajuste?TEXT("Volver al paso"):Pausa?TEXT("Continuar"):TEXT("Pausa"),TEXT("pr.pausa"),true,12);
        P.Boton(434,Y,102,38,TEXT("Siguiente"),TEXT("pr.mas"),false,12);
        P.Boton(544,Y,126,38,TEXT("Repetir   R"),TEXT("pr.repetir"),false,12);
        P.Boton(678,Y,130,38,Voz?TEXT("Silenciar   V"):TEXT("Sonido   V"),TEXT("pr.voz"),false,12,Voz?P.Menta:P.Gris);
        if(Es3D())P.Txt(832,Y+8,TEXT("Arrastrá para girar   ·   Rueda para acercar"),11.6,P.Gris,false,P.W-1120.);
        else if(K.Id==TEXT("curva")||Curso==TEXT("bicarbonato"))P.Txt(832,Y+8,TEXT("Mover un control pausa la guía"),11.6,P.Gris,false,P.W-1120.);
        P.Boton(P.W-264,Y,237,38,TEXT("Ir al capítulo del órgano"),TEXT("pr.clase"),false,11.6);
    }else{
        P.Txt(198.,Y+8.,Salas[sel].Nombre,13,P.Menta,true,280.);
        P.Txt(484.,Y+8.,P.A.Cap().Titulo,12,P.Gris,false,P.W-512.,2);
    }
    if(Fuente){
        P.A.Areas.Reset();P.Caja(0.,0.,P.W,P.H,0x02090E,.82f);
        const double X=(P.W-870.)*.5,Y0=(P.H-395.)*.5;
        P.Caja(X,Y0,870.,395.,P.Tarjeta);P.Caja(X,Y0,870.,3.,P.Menta);
        P.Txt(X+37,Y0+29,TEXT("LECTURA DEL PASO  ")+FString::FromInt(Frase+1),12,P.Menta,true);
        const int MuestraMSH=SangreViva&&SangreViva->Libre?SangreViva->F.Estudio:0;
        const FString TituloRef=MuestraMSH==1?FString(TEXT("Charache y cols. · Tabla 1, hemoglobina fetal y células F al inicio del ensayo MSH, 1995")):
            MuestraMSH>=3?FString(TEXT("Charache y cols. · Resultados, síndrome torácico agudo. Ensayo MSH, 1995")):Fuentes[Referencia()];
        P.Parrafo(X+37,Y0+75,795.,TituloRef,19.,P.Blanco,3,false,true);
        P.Txt(X+37,Y0+203,Enlaces[Referencia()],12.7,P.Azul,false,791.);
        P.Txt(X+37,Y0+259,Aviso.IsEmpty()?TEXT("Podés copiar la referencia sin salir del recorrido."):Aviso,12.,P.Gris);
        P.Boton(X+37,Y0+317,235,44,TEXT("Copiar enlace"),TEXT("pr.copiar"),false,13);
        P.Boton(X+584,Y0+317,249,44,TEXT("Volver al paso"),TEXT("pr.fuente"),true,13);
    }
}
void FAstraProteinas::CristalFicha(Pinta& P){
    const auto& K=PasoActual();const auto& E=Estados.FindChecked(Modelo());
    const bool Hem=Curso==TEXT("estructura"),Col=Curso==TEXT("colageno");
    const bool Ox=E.Id==TEXT("oxi");
    const auto& L=Lienzo;
    P.Caja(L.X+12,L.Y+12,337,36,0x0C1B29,.92f);
    P.Txt(L.X+23,L.Y+19,TEXT("PDB  ")+E.Pdb+TEXT("    ·    Rayos X    ·    ")+Num(E.Resolucion)+TEXT(" Å"),12,P.Menta,true,315.);
    FString Etiq,Valor,Nota;
    if(Hem){
        Etiq=TEXT("Estado del modelo");
        Valor=Ox?TEXT("Con oxígeno"):TEXT("Sin oxígeno");
        Nota=TEXT("Dos estructuras humanas distintas. Cada cinta sigue una cadena. El color cobrizo identifica el hierro del hemo.");
        if(K.Id==TEXT("hemo_B")){
            Etiq=K.Modo==TEXT("plano")?TEXT("Desnivel del hierro respecto a los 4 N"):Ox?TEXT("Hierro a oxígeno  ·  O1"):TEXT("Hierro a histidina 92  ·  N");
            Valor=K.Modo==TEXT("plano")?Num(E.Altura,3)+TEXT(" Å"):Medida.Rotulo;
            Nota=K.Modo==TEXT("plano")?TEXT("El signo indica el lado del plano de los nitrógenos. El plano verde es una construcción geométrica."):TEXT("Azul para nitrógeno, rojo para oxígeno. Las esferas se dibujan a escala reducida para ver los enlaces.");
        }else if(K.Id==TEXT("bohr_B")){
            Etiq=TEXT("Distancia N a O  ·  cadena beta B");Valor=Medida.Rotulo;
            Nota=Ox?TEXT("El extremo de la histidina está peor definido en este cristal. La distancia por sí sola no determina su carga."):TEXT("Este contacto puede estabilizar la forma sin oxígeno. Los protones no están representados.");
        }
        Ficha(P,TEXT("Hemoglobina humana"),E.Pdb+TEXT("   /   ")+(Ox?TEXT("oxigenada"):TEXT("desoxigenada")),Etiq,Valor,Nota);
        const double ww=(Panel.W-55.)*.5;
        if(!P.A.Grabador){
            P.Boton(Panel.X+23,Panel.Y+Panel.H-155,ww,41,TEXT("Sin oxígeno"),TEXT("pr.desoxi"),!Ox,12);
            P.Boton(Panel.X+32+ww,Panel.Y+Panel.H-155,ww,41,TEXT("Con oxígeno"),TEXT("pr.oxi"),Ox,12);
            P.Txt(Panel.X+23,Panel.Y+Panel.H-96,TEXT("Alterná entre los dos cristales."),11.6,P.Gris,false,Panel.W-46.);
        }else{
            P.Txt(Panel.X+23,Panel.Y+Panel.H-137,Ox?TEXT("2DN1    ·    Con oxígeno"):TEXT("2DN2    ·    Sin oxígeno"),14.,P.Menta,true,Panel.W-46.);
            P.Txt(Panel.X+23,Panel.Y+Panel.H-99,TEXT("1 Å equivale a 0,1 nanómetros."),12,P.Gris,false,Panel.W-46.);
        }
    }else if(Col){
        Ficha(P,TEXT("Péptido modelo  ·  3B0S"),TEXT("3 cadenas de 27 residuos"),
            Medida.Distancia?TEXT("Glicina A13 a prolina B11"):TEXT("Unidad que se repite"),
            Medida.Distancia?Medida.Rotulo:TEXT("Gly   ·   Pro   ·   Hyp"),
            Medida.Distancia?TEXT("Medimos entre un nitrógeno y un oxígeno. Este modelo no resuelve el hidrógeno del contacto."):TEXT("Los colores separan cadenas. En los detalles, los átomos azules son nitrógenos y los rojos son oxígenos."));
        P.Parrafo(Panel.X+24,Panel.Y+Panel.H-147,Panel.W-48.,TEXT("Cristal de un péptido sintético. Cambiamos de muestra al dejar la microscopía de piel."),12,P.Oro,3);
    }else{
        const bool Cys=K.Id==TEXT("cisteina");
        Ficha(P,TEXT("Bomba gástrica  ·  5YLU"),TEXT("H⁺ / K⁺ ATPasa"),
             Medida.Distancia?TEXT("Alanina 339  ·  O a N del inhibidor"):Cys?TEXT("Grupo señalado"):TEXT("Inhibidor en el cristal"),
             Medida.Distancia?Medida.Rotulo:Cys?TEXT("Cisteína 813"):TEXT("Vonoprazán"),
             Cys?TEXT("Se ocultó el inhibidor del cristal para examinar el sitio. La unión de omeprazol se investigó por separado."):
             K.Id==TEXT("global")?TEXT("Las cadenas alfa y beta se muestran en verde y naranja. Se omiten las partes sin coordenadas."):TEXT("El ligando HKT ocupa parte de una cavidad. El color dorado señala sus carbonos. Los de la proteína se ven gris azulados."),P.Oro);
        P.Parrafo(Panel.X+24,Panel.Y+Panel.H-147,Panel.W-48.,TEXT("Modelo porcino con tres cambios de aminoácido. La estructura por sí sola no predice el efecto clínico."),12,P.Oro,3);
    }
    if(Distancia>0.&&Focal>0.){
        const double a=Focal/Distancia;
        const double Real=a<4.?20.:a<9.?10.:a<21.?5.:a<55.?2.:1.;
        const double X=L.X+29.,Y=L.Y+L.H-23;
        P.Caja(X-10,Y-32,Real*a+27.,45.,0x0B1824,.86f);
        P.Linea2(X,Y,X+Real*a,Y,P.Blanco,2);
        P.Linea2(X,Y-5,X,Y+4,P.Blanco,2);P.Linea2(X+Real*a,Y-5,X+Real*a,Y+4,P.Blanco,2);
        P.Txt(X-2,Y-27,Num(Real,0)+TEXT(" Å"),11,P.Gris,true,68);
        P.Txt(X+Real*a+26,Y-13,TEXT("Escala en el centro del plano"),10,P.Tenue,false,224.);
    }
}