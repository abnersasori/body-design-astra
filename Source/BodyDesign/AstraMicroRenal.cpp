// Micrografías de la mesa de medición y guía narrada de Anatomy Astra.
// © 2020 da Silva et al. PLOS ONE 15(11) e0241745, figura 1B/D y tabla 2.
// https://doi.org/10.1371/journal.pone.0241745   CC BY 4.0
// La imagen publicada se conserva intacta. Solo cambian encuadre y superposiciones.
#include "AstraMicroRenal.h"
#include "AstraPantalla.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "HAL/PlatformApplicationMisc.h"

namespace AstraMicroRenal
{
    using V = FVector2D;
    using Pintor = FAstraPintor;

    struct FCorte
    {
        int32 X,Y,An,Al;                // Campo válido de la figura, sin rótulos.
        int32 BarraX,BarraY,Pixeles;     // Bordes externos de la barra publicada.
        int32 Um;                        // Longitud física indicada por los autores.
        int32 FocoX,FocoY;               // Solo encuadre. No son puntos de medición.
        int32 N;
        double Media,DE;                 // Grupo de la tabla 2, no de este único corte.
        double MicrasPorPixel()const{return double(Um)/double(Pixeles);}
        V Centro()const{return V(X+.5*An,Y+.5*Al);}
    };

    // INICIO DATOS VERIFICABLES
    static constexpr int32 AnFigura=2100,AlFigura=1137,Octetos=2325447;
    static constexpr uint32 Huella=0x6E1E87D7u;
    static constexpr FCorte Cortes[6]={
        {803,1,425,365,809,384,63,20,1106,248,18,28.3,4.7},
        {1238,1,426,365,1245,384,43,20,1524,269,22,18.0,7.8},
        {1673,1,426,365,1682,383,53,20,1811,162,27,18.6,6.4},
        {767,641,436,421,1017,1084,78,2,960,939,12,471.0,101.9},
        {1215,641,436,421,1456,1084,78,2,1390,934,22,2503.0,1506.5},
        {1663,641,436,421,1903,1084,78,2,1831,898,27,1488.9,793.4}
    };
    // FIN DATOS VERIFICABLES

    static constexpr uint32 Tinta=0x07111B,Profundo=0x04090F,Violeta=0xC3AEF9;
    static constexpr uint32 Tono[3]={Pintor::Menta,Pintor::Oro,Violeta};
    static const TCHAR* const Grupo[3]={TEXT("Control"),TEXT("GEFS"),TEXT("Cambios mínimos")};

    static FString Coma(double D,int32 Decimales=1)
    {
        const FString S=Decimales==1 ? FString::Printf(TEXT("%.1f"),D) :
            Decimales==2 ? FString::Printf(TEXT("%.2f"),D) : FString::Printf(TEXT("%.4f"),D);
        return S.Replace(TEXT("."),TEXT(","));
    }

    struct FCaja
    {
        double X=0,Y=0,An=0,Al=0;
        V Centro()const{return V(X+An*.5,Y+Al*.5);}
        bool Contiene(const V& P)const{return P.X>=X&&P.Y>=Y&&P.X<X+An&&P.Y<Y+Al;}
    };

    // Los dos puntos y el centro están en coordenadas de la figura, nunca de pantalla.
    struct FCristal
    {
        int32 Id=0,Marcas=0;
        FCaja Ventana,Visible;
        V Centro{0.,0.},A{0.,0.},B{0.,0.};
        double Factor=0.;
        const FCorte& D()const{return Cortes[Id];}
        V DelArchivo(V P)const{return Ventana.Centro()+(P-Centro)*Factor;}
        V AlArchivo(V P)const{return Centro+(P-Ventana.Centro())/Factor;}
        void Seleccionar(int32 K)
        {
            Id=K;Centro=D().Centro();Marcas=0;Factor=0.;Visible={};
        }
        void Proyectar(double Escala)
        {
            const FCorte& C=D();
            Factor=Escala*C.MicrasPorPixel();
            const V Medio=C.Centro();
            const double LimX=FMath::Max(0.,.5*(C.An-Ventana.An/Factor));
            const double LimY=FMath::Max(0.,.5*(C.Al-Ventana.Al/Factor));
            Centro.X=FMath::Clamp(Centro.X,Medio.X-LimX,Medio.X+LimX);
            Centro.Y=FMath::Clamp(Centro.Y,Medio.Y-LimY,Medio.Y+LimY);
            const V Inicio=DelArchivo(V(C.X,C.Y));
            const V Fin=DelArchivo(V(C.X+C.An,C.Y+C.Al));
            Visible.X=FMath::Max(Ventana.X,Inicio.X);
            Visible.Y=FMath::Max(Ventana.Y,Inicio.Y);
            Visible.An=FMath::Max(0.,FMath::Min(Ventana.X+Ventana.An,Fin.X)-Visible.X);
            Visible.Al=FMath::Max(0.,FMath::Min(Ventana.Y+Ventana.Al,Fin.Y)-Visible.Y);
        }
        void Marcar(V P)
        {
            if(Marcas==1){B=AlArchivo(P);Marcas=2;}
            else {A=AlArchivo(P);B=A;Marcas=1;}
        }
    };
}

struct FAstraLupaRenal
{
    TStrongObjectPtr<UTexture2D> Foto;
    FSlateBrush Pincel;
    AstraMicroRenal::FCristal Cristal[2];
    bool Electronica=true,Calibrar=false,Arrastrando=false;
    int32 GrupoDerecho=1,Presionado=-1;
    double Zoom=1.,Ajuste=0.;
    FVector2D Inicio{0.,0.},Origen{0.,0.};
    FString Aviso;

    bool Cargar()
    {
        if(Foto.IsValid())return true;
        TArray<uint8> Datos;
        const FString Archivo=AstraDatos::Ruta(TEXT("renal/podocitos.png"));
        if(!FFileHelper::LoadFileToArray(Datos,*Archivo)||Datos.Num()!=AstraMicroRenal::Octetos)return false;
        // Detecta el reemplazo accidental de la edición calibrada. No es una firma de seguridad.
        uint32 Suma=2166136261u;
        for(uint8 B:Datos)Suma=(Suma^uint32(B))*16777619u;
        if(Suma!=AstraMicroRenal::Huella)return false;
        UTexture2D* Nueva=FImageUtils::ImportBufferAsTexture2D(Datos);
        if(!Nueva||Nueva->GetSizeX()!=AstraMicroRenal::AnFigura||Nueva->GetSizeY()!=AstraMicroRenal::AlFigura)return false;
        Foto.Reset(Nueva);
        Pincel.SetResourceObject(Nueva);
        Pincel.DrawAs=ESlateBrushDrawType::Image;
        return true;
    }
    void Reiniciar(bool MET,int32 Grupo)
    {
        Electronica=MET;
        GrupoDerecho=Grupo;
        Presionado=-1;Arrastrando=false;Zoom=1.;Ajuste=0.;
        Cristal[0].Seleccionar(MET?3:0);
        Cristal[1].Seleccionar((MET?3:0)+Grupo);
    }
    void Proyectar()
    {
        if(Ajuste>0.)for(auto& C:Cristal)C.Proyectar(Ajuste*Zoom);
    }
    void Encuadrar(bool Detalle)
    {
        Presionado=-1;
        for(auto& C:Cristal)C.Centro=Detalle?FVector2D(C.D().FocoX,C.D().FocoY):C.D().Centro();
        Zoom=Detalle?2.4:1.;
        Proyectar();
    }
    void Ampliar(double Multiplicador,const FVector2D* Ancla=nullptr)
    {
        if(Ajuste<=0.||Presionado>=0)return;
        const double Nuevo=FMath::Clamp(Zoom*Multiplicador,1.,5.);
        if(Ancla)for(auto& C:Cristal)if(C.Visible.Contiene(*Ancla))
            C.Centro+=(*Ancla-C.Ventana.Centro())*((1.-Zoom/Nuevo)/C.Factor);
        Zoom=Nuevo;Proyectar();
    }
};

namespace AstraMicroRenal
{
    static bool Activo(const FAstraAtlas& A)
    {
        return A.Panel==TEXT("lupa_renal");
    }

    void Abrir(FAstraAtlas& A)
    {
        if(!Activo(A))return;
        if(!A.LupaRenal.IsValid())A.LupaRenal=MakeShared<FAstraLupaRenal>();
        auto& R=*A.LupaRenal;
        R.Reiniciar(A.Cap().Id!=TEXT("r_glomerulo"),1);
        R.Calibrar=false;R.Aviso.Reset();
        R.Cargar();
    }

    bool Mando(FAstraAtlas& A,const FString& Codigo)
    {
        if(!Activo(A)||!Codigo.StartsWith(TEXT("lupa.")))return false;
        if(!A.LupaRenal.IsValid())
        {
            if(Codigo!=TEXT("lupa.reintentar"))return false;
            Abrir(A);return true;
        }
        auto& R=*A.LupaRenal;
        R.Aviso.Reset();
        if(Codigo==TEXT("lupa.doi")||Codigo==TEXT("lupa.cc"))
        {
            const bool Articulo=Codigo==TEXT("lupa.doi");
            FPlatformApplicationMisc::ClipboardCopy(Articulo?
                TEXT("https://doi.org/10.1371/journal.pone.0241745"):TEXT("https://creativecommons.org/licenses/by/4.0/"));
            R.Aviso=Articulo?TEXT("DOI copiado"):TEXT("Licencia copiada");
        }
        else if(Codigo==TEXT("lupa.reintentar"))R.Cargar();
        else if(Codigo==TEXT("lupa.wt1")||Codigo==TEXT("lupa.met"))
        {
            const bool MET=Codigo==TEXT("lupa.met");
            if(R.Electronica!=MET)R.Reiniciar(MET,R.GrupoDerecho);
        }
        else if(Codigo==TEXT("lupa.gefs")||Codigo==TEXT("lupa.ecm"))
        {
            const int32 Elegido=Codigo==TEXT("lupa.gefs")?1:2;
            if(Elegido!=R.GrupoDerecho)R.Reiniciar(R.Electronica,Elegido);
        }
        else if(R.Electronica&&(Codigo==TEXT("lupa.marca1")||Codigo==TEXT("lupa.marca2"))){
            // Calibración: 78 px, la longitud de la barra original. Coordenadas en
            // el archivo publicado, nunca un ancho anatómico o una media clínica.
            auto& C=R.Cristal[0];R.Presionado=-1;
            C.A=V(921.,932.);C.B=V(999.,932.);
            C.Marcas=Codigo==TEXT("lupa.marca2")?2:1;
        }
        else if(Codigo==TEXT("lupa.borrar")){R.Presionado=-1;for(auto& C:R.Cristal)C.Marcas=0;}
        else if(Codigo==TEXT("lupa.acercar"))R.Ampliar(1.25);
        else if(Codigo==TEXT("lupa.alejar"))R.Ampliar(.8);
        else if(Codigo==TEXT("lupa.ajustar"))R.Encuadrar(false);
        else if(Codigo==TEXT("lupa.foco"))R.Encuadrar(true);
        else if(Codigo==TEXT("lupa.medias"))R.Calibrar=false;
        else if(Codigo==TEXT("lupa.barras"))R.Calibrar=true;
        return true;
    }

    bool Pulsar(FAstraAtlas& A,const V& Pos)
    {
        if(!Activo(A)||!A.LupaRenal.IsValid())return false;
        auto& R=*A.LupaRenal;
        R.Presionado=-1;R.Arrastrando=false;
        for(int32 J=0;J<2;++J)if(R.Cristal[J].Visible.Contiene(Pos))
        {
            R.Presionado=J;R.Inicio=Pos;R.Origen=R.Cristal[J].Centro;
            return true;
        }
        return false;
    }

    bool Mover(FAstraAtlas& A,const V& Pos)
    {
        if(!Activo(A)||!A.LupaRenal.IsValid()||A.LupaRenal->Presionado<0)return false;
        auto& R=*A.LupaRenal;
        auto& C=R.Cristal[R.Presionado];
        const V Delta=Pos-R.Inicio;
        if(Delta.SizeSquared()>16.)R.Arrastrando=true;
        if(R.Arrastrando&&C.Factor>0.){C.Centro=R.Origen-Delta/C.Factor;R.Proyectar();}
        return true;
    }

    void Soltar(FAstraAtlas& A,const V& Pos)
    {
        if(!Mover(A,Pos))return;
        auto& R=*A.LupaRenal;
        auto& C=R.Cristal[R.Presionado];
        if(!R.Arrastrando&&C.Visible.Contiene(Pos))C.Marcar(Pos);
        R.Presionado=-1;R.Arrastrando=false;
    }

    bool Rueda(FAstraAtlas& A,const V& Pos,double Delta)
    {
        if(!Activo(A)||!A.LupaRenal.IsValid())return false;
        if(Pos.Y>=65.&&Delta!=0.)A.LupaRenal->Ampliar(Delta>0.?1.25:.8,&Pos);
        return true;
    }

    // Se proyecta siempre el mismo PNG, sin remuestreos intermedios.
    static void VerRecorte(Pintor& P,FSlateBrush& B,const FCaja& R,V Origen,double Factor)
    {
        if(R.An<1.||R.Al<1.||Factor<=0.)return;
        P.L.PushClip(FSlateClippingZone(P.Geo(R.X,R.Y,R.An,R.Al)));
        FSlateDrawElement::MakeBox(P.L,++P.Z,P.Geo(Origen.X,Origen.Y,AnFigura*Factor,AlFigura*Factor),
                                    &B,ESlateDrawEffect::None,FLinearColor::White);
        P.L.PopClip();
    }

    static void Extremo(Pintor& P,const V& Pos,uint32 Color)
    {
        for(int32 J=0;J<2;++J)
        {
            const uint32 RGB=J==0?Profundo:Color;
            const double G=J==0?5.:2.;
            P.Linea2(Pos.X-8,Pos.Y,Pos.X+8,Pos.Y,RGB,G);
            P.Linea2(Pos.X,Pos.Y-8,Pos.X,Pos.Y+8,RGB,G);
        }
        P.Caja(Pos.X-1.5,Pos.Y-1.5,3,3,Profundo);
    }

    static void Escala(Pintor& P,double X,double Y,double An,double PxPorUm)
    {
        double Um=.1;
        for(double Paso:{.1,.2,.5,1.,2.,5.,10.,20.,50.,100.})
            if(Paso*PxPorUm<=An*.235)Um=Paso;
        const double D=Um*PxPorUm;
        P.Linea2(X,Y,X+D,Y,P.Blanco,2.);
        P.Linea2(X,Y-5,X,Y+5,P.Blanco,2.);
        P.Linea2(X+D,Y-5,X+D,Y+5,P.Blanco,2.);
        const FString T=Um>=1.?FString::FromInt(int32(Um)):Coma(Um);
        P.Txt(X+D+10,Y-10,T+TEXT(" µm"),12,P.Blanco,true,74);
    }

    static void Campo(Pintor& P,FAstraLupaRenal& R,int32 J,double X,double Y,double An,double Al)
    {
        const auto& C=R.Cristal[J];
        const auto& D=C.D();
        const int32 G=J==0?0:R.GrupoDerecho;
        const uint32 Color=Tono[G];
        P.Caja(X,Y,An,Al,P.Tarjeta);
        P.Caja(X,Y,An,2.5,Color);
        const FString Nombre=G==0?TEXT("Control del estudio"):G==1?
            TEXT("Glomeruloesclerosis focal y segmentaria"):TEXT("Enfermedad de cambios mínimos");
        P.Txt(X+16,Y+11,Nombre,16,P.Blanco,true,An-87);
        P.Txt(X+An-74,Y+14,FString::Printf(TEXT("n = %d"),D.N),12,Color,true,58,2);
        const FString Origen=J==0?(R.Electronica?TEXT("Control clínico de microscopía electrónica"):
            TEXT("Control de autopsia para microscopía óptica")):
            (R.Electronica?TEXT("Corte de barrera glomerular · transmisión"):TEXT("Corte glomerular · tinción de WT1"));
        P.Txt(X+16,Y+40,Origen,11,P.Gris,false,An-32);
        P.Caja(C.Ventana.X,C.Ventana.Y,C.Ventana.An,C.Ventana.Al,Profundo);
        VerRecorte(P,R.Pincel,C.Visible,C.DelArchivo(V(0.,0.)),C.Factor);
        const bool Dentro=C.Visible.Contiene(P.Cursor);
        const bool Provisional=C.Marcas==1&&Dentro&&R.Presionado<0&&!P.A.Taller;
        const V ExtremoB=Provisional?C.AlArchivo(P.Cursor):C.B;
        const bool Segmento=C.Marcas==2||Provisional;
        P.L.PushClip(FSlateClippingZone(P.Geo(C.Visible.X,C.Visible.Y,C.Visible.An,C.Visible.Al)));
        if(C.Marcas>0)
        {
            const V A=C.DelArchivo(C.A);
            const V B=C.DelArchivo(ExtremoB);
            if(Segmento)
            {
                P.Linea2(A.X,A.Y,B.X,B.Y,Profundo,5.);
                P.Linea2(A.X,A.Y,B.X,B.Y,P.Oro,2.);
                Extremo(P,B,P.Menta);
            }
            Extremo(P,A,P.Oro);
        }
        if(Dentro&&R.Presionado<0&&!Provisional)Extremo(P,P.Cursor,P.Blanco);
        P.L.PopClip();
        const double Base=Y+Al-81.;
        Escala(P,X+18,Base+23,An,R.Zoom*R.Ajuste);
        const double Info=X+An*.47;
        const double Disp=An*.53-18;
        if(Segmento)
        {
            const double Px=(ExtremoB-C.A).Size();
            const int32 Decimales=R.Electronica?2:1;
            const double Um=Px*D.MicrasPorPixel();
            const FString Etiqueta=FString(Provisional?TEXT("Vista previa   "):TEXT("Distancia   "))+
                Coma(Um,Decimales)+TEXT(" µm");
            P.Txt(Info,Base+9,Etiqueta,15,P.Menta,true,Disp,2);
            const double Menor=FMath::Max(0.,Px-2.)*D.Um/(D.Pixeles+2.);
            const double Mayor=(Px+2.)*D.Um/(D.Pixeles-2.);
            FString Variacion=FString(TEXT("Al variar ±2 px   "))+
                Coma(Menor,Decimales)+TEXT(" – ")+Coma(Mayor,Decimales)+TEXT(" µm");
            if(Px<6.)Variacion=TEXT("Tramo muy corto. La posición de los extremos domina la lectura.");
            P.Txt(X+17,Base+47,Variacion,11,Px<6.?P.Oro:P.Gris,false,An-34);
        }
        else
        {
            P.Txt(Info,Base+10,C.Marcas?TEXT("Marcá el segundo punto"):TEXT("Dos clics para medir"),12,C.Marcas?P.Oro:P.Menta,true,Disp,2);
            const FString Ref=FString(TEXT("Figura publicada   "))+Coma(D.MicrasPorPixel(),4)+TEXT(" µm/px");
            P.Txt(X+17,Base+47,Ref,11,P.Gris,false,An-34);
        }
    }

    static void Medias(Pintor& P,const FAstraLupaRenal& R,double X,double Y,double An)
    {
        const bool MET=R.Electronica;
        P.Txt(X,Y,MET?TEXT("Ancho de pedicelos"):TEXT("Podocitos marcados con WT1"),16,P.Blanco,true,An);
        P.Txt(X,Y+33,MET?TEXT("Media ± DE en nanómetros · tabla 2"):TEXT("Recuento medio ± DE · tabla 2"),11,P.Gris,false,An);
        const double Maximo=MET?3000.:30.;
        for(int32 K=0;K<3;++K)
        {
            const auto& D=Cortes[(MET?3:0)+K];
            const double Fila=Y+77.+67.*K;
            const FString Nombre=FString(Grupo[K])+FString::Printf(TEXT("   n=%d"),D.N);
            const FString Valor=Coma(D.Media)+TEXT(" ± ")+Coma(D.DE);
            const bool Resaltar=K==0||K==R.GrupoDerecho;
            P.Txt(X,Fila,Nombre,11,Resaltar?Tono[K]:P.Gris,true,An*.52);
            P.Txt(X+An*.52,Fila,Valor,11,Resaltar?P.Blanco:P.Gris,true,An*.48,2);
            P.Caja(X,Fila+28.,An,6.,P.Linea);
            P.Caja(X,Fila+28.,An*D.Media/Maximo,6.,Tono[K],Resaltar?1.f:.48f);
        }
        P.Txt(X,Y+272,MET?TEXT("Escala de 0 a 3 000 nm"):TEXT("Escala de 0 a 30 podocitos"),10,P.Gris,false,An);
        P.Caja(X,Y+307,An,1,P.Linea);
        P.Txt(X,Y+324,TEXT("Cómo leer el corte"),14,P.Blanco,true,An);
        const FString Nota=MET?
            TEXT("Los pedicelos son prolongaciones de los podocitos. Compará los perfiles separados con los tramos más anchos y continuos."):
            TEXT("Las flechas originales señalan podocitos marcados. La intensidad de la tinción no basta para contar las células.");
        const double Fin=P.Parrafo(X,Y+357,An,Nota,12,P.Gris,4);
        P.Parrafo(X,Fin+12,An,TEXT("DE indica la dispersión del grupo. La regla mide un tramo de un corte. El filtrado requiere otra prueba."),11,P.Menta,4);
    }

    static void Barras(Pintor& P,FAstraLupaRenal& R,double X,double Y,double An)
    {
        P.Txt(X,Y,TEXT("Calibración de la figura"),16,P.Blanco,true,An);
        P.Txt(X,Y+32,TEXT("Barras de escala originales ampliadas"),11,P.Gris,false,An);
        for(int32 K=0;K<2;++K)
        {
            const auto& D=R.Cristal[K].D();
            const double Fila=Y+69+K*130.;
            const int32 G=K?R.GrupoDerecho:0;
            P.Txt(X,Fila,Grupo[G],12,Tono[G],true,An*.55);
            const FString Ref=FString::Printf(TEXT("%d µm / %d px"),D.Um,D.Pixeles);
            P.Txt(X+An*.55,Fila,Ref,11,P.Blanco,true,An*.45,2);
            const bool MET=R.Electronica;
            const FCaja Muestra{X,Fila+29,An,56.};
            P.Caja(X,Fila+29,An,56.,Profundo);
            const double FuenteX=double(D.BarraX)-3.;
            const double FuenteY=MET?1079.:378.;
            const double AltoFuente=MET?12.:24.;
            const double AnFuente=double(D.Pixeles)+6.;
            const double Factor=FMath::Min(Muestra.An/AnFuente,Muestra.Al/AltoFuente);
            const double Izq=X+(An-Factor*AnFuente)*.5;
            const double Sup=Fila+29.+(56.-Factor*AltoFuente)*.5;
            VerRecorte(P,R.Pincel,{Izq,Sup,AnFuente*Factor,AltoFuente*Factor},V(Izq-FuenteX*Factor,Sup-FuenteY*Factor),Factor);
            P.Txt(X,Fila+93,Coma(D.MicrasPorPixel(),4)+TEXT(" µm por píxel de origen"),11,P.Gris,false,An,1);
        }
        P.Caja(X,Y+338,An,1,P.Linea);
        P.Txt(X,Y+355,TEXT("Qué mide la regla"),14,P.Blanco,true,An);
        const double Fin=P.Parrafo(X,Y+388,An,TEXT("Multiplica la distancia en píxeles del archivo por la escala de ese campo. Ampliar conserva la medida."),11,P.Gris,3);
        P.Parrafo(X,Fin+8,An,TEXT("Variar ±2 px en el tramo y en la barra muestra la sensibilidad de la lectura. No es un intervalo estadístico."),11,P.Menta,4);
    }

    void Pintar(Pintor& P)
    {
        auto& A=P.A;
        if(!Activo(A))return;
        // La cabecera general ocupa Y=0..65 y conserva sus áreas activas.
        P.Caja(0,65,P.W,P.H-65,Tinta);
        const double An=FMath::Min(1860.,P.W-48.);
        const double X=(P.W-An)*.5;
        P.Txt(X,79,TEXT("El filtro renal al microscopio"),20,P.Blanco,true,An-782);
        P.Boton(X+An-118,87,118,38,TEXT("Cerrar   ×"),TEXT("atras"),false,12);
        if(!A.LupaRenal.IsValid()||!A.LupaRenal->Foto.IsValid())
        {
            P.Txt(X,121,TEXT("La figura no está disponible o no coincide con la edición calibrada. La medición queda desactivada."),14,P.Oro,false,An-50);
            P.Boton(X,183,196,40,TEXT("Reintentar lectura"),TEXT("lupa.reintentar"));
            return;
        }
        auto& R=*A.LupaRenal;
        const bool MET=R.Electronica;
        P.Txt(X,115,MET?TEXT("Microscopía electrónica de transmisión  ·  figura 1D"):
            TEXT("Microscopía óptica con marca de WT1  ·  figura 1B"),11,P.Menta,false,An-782);
        double BX=X+An-765;
        P.Boton(BX,87,157,38,TEXT("Glomérulo  ·  WT1"),TEXT("lupa.wt1"),!MET,11);
        P.Boton(BX+162,87,160,38,TEXT("Pedicelos  ·  MET"),TEXT("lupa.met"),MET,11);
        BX+=343;
        P.Boton(BX,87,86,38,TEXT("GEFS"),TEXT("lupa.gefs"),R.GrupoDerecho==1,11);
        P.Boton(BX+91,87,185,38,TEXT("Cambios mínimos"),TEXT("lupa.ecm"),R.GrupoDerecho==2,11);

        const double Der=FMath::Min(394.,An*.25);
        const double Y=150.,Al=P.H-264.,Lado=(An-Der-32.)*.5;
        const double Later=X+An-Der;
        R.Ajuste=1.e6;
        for(int32 J=0;J<2;++J)
        {
            auto& C=R.Cristal[J];
            C.Ventana={X+J*(Lado+16.)+12.,Y+67.,Lado-24.,Al-150.};
            const double Escala=FMath::Min(C.Ventana.An/C.D().An,C.Ventana.Al/C.D().Al)/C.D().MicrasPorPixel();
            R.Ajuste=FMath::Min(R.Ajuste,Escala);
        }
        R.Proyectar();
        for(int32 J=0;J<2;++J)Campo(P,R,J,X+J*(Lado+16.),Y,Lado,Al);
        P.Caja(Later,Y,Der,Al,P.Tarjeta);
        const double D=(Der-36.)*.5;
        P.Boton(Later+15,Y+14,D,35,TEXT("Datos del estudio"),TEXT("lupa.medias"),!R.Calibrar,11);
        P.Boton(Later+21+D,Y+14,D,35,TEXT("Ver escalas"),TEXT("lupa.barras"),R.Calibrar,11);
        if(R.Calibrar)Barras(P,R,Later+18,Y+68,Der-36.);
        else Medias(P,R,Later+18,Y+68,Der-36.);

        const double Pie=P.H-99.;
        P.Boton(X,Pie,40,35,TEXT("−"),TEXT("lupa.alejar"),false,15);
        P.Txt(X+42,Pie+5,Coma(R.Zoom,2)+TEXT(" ×"),13,P.Blanco,true,80,1);
        P.Boton(X+124,Pie,40,35,TEXT("+"),TEXT("lupa.acercar"),false,15);
        P.Boton(X+174,Pie,92,35,TEXT("Ajustar"),TEXT("lupa.ajustar"),false,11);
        P.Boton(X+274,Pie,167,35,MET?TEXT("Acercar a pedicelos"):TEXT("Acercar a la tinción"),TEXT("lupa.foco"),false,11);
        P.Boton(X+449,Pie,138,35,TEXT("Borrar medidas"),TEXT("lupa.borrar"),false,11);
        P.Txt(X+608,Pie+7,TEXT("Misma escala física   ·   Rueda para ampliar   ·   Arrastrá para mover   ·   Marcá dos puntos en un mismo corte"),11,P.Gris,false,An-608,2);
        P.Caja(X,Pie+46,An,1,P.Linea);
        P.Txt(X,Pie+63,TEXT("da Silva y cols.  ·  PLOS ONE 2020  ·  10.1371/journal.pone.0241745  ·  CC BY 4.0  ·  Recortes de la figura 1, regla y gráficos añadidos"),10,P.Gris,false,An-454);
        P.Txt(X+An-440,Pie+63,R.Aviso,11,P.Menta,true,158,2);
        P.Boton(X+An-266,Pie+57,118,32,TEXT("Copiar DOI"),TEXT("lupa.doi"),false,10);
        P.Boton(X+An-140,Pie+57,140,32,TEXT("Copiar licencia"),TEXT("lupa.cc"),false,10);
    }
}

