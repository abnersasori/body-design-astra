#include "AstraProteinas.h"
void FAstraProteinas::DibujarCortes(Pinta& P){
    using namespace AstraDatos;
    const auto& K=PasoActual();auto L=Lienzo;
    const double x=L.X+92.,y=L.Y+119.,w=L.W-154.,h=L.H-240.;
    if(K.Id==TEXT("termico")){
        double orden=Grado>=0.?Grado:Frase==21?FMath::SmoothStep(.05,.94,Fase):Frase==22?.93:1.;
        P.Caja(L.X+13,L.Y+15,342,31,0x0B1824,.91f);
        P.Txt(L.X+22,L.Y+22,TEXT("ESQUEMA 3D   /   DESNATURALIZACIÓN"),11,P.Oro,true,322.);
        Ficha(P,TEXT("Estado ilustrado"),orden>.7?TEXT("Cadenas separadas"):orden>.18?TEXT("Pérdida de orden"):TEXT("Triple hélice"),
            TEXT("Enlaces peptídicos"),TEXT("Se conservan"),TEXT("La animación representa una pérdida de orden. La posición del control no corresponde a una temperatura ni a una fracción medida."),P.Oro);
        Regular(P,0,TEXT("Hélice ordenada"),TEXT("Desplegada"),orden,TEXT("orden"),P.Oro);
        return;
    }
    if(K.Id==TEXT("shg")){
        P.Txt(L.X+24,L.Y+17,TEXT("MICROSCOPÍA ÓPTICA   /   ESQUEMA DEL SEGUNDO ARMÓNICO"),12,P.Menta,true,L.W-48.);
        const double dx=x+.43*w,fin=x+w;
        for(int j=0;j<2;++j){
            const double C=y+h*(j?.82:.17);
            P.Txt(x,C-92,j?TEXT("Fibrillas con pérdida de orden"):TEXT("Fibrillas ordenadas"),14,P.Blanco,true,w*.69);
            for(int a=0;a<6;++a){
                const uint32 Col=a%2?0xE6A986:0xAB7D72;
                double InicioY=0.;
                for(int i=0;i<80;++i){
                    const double t=i/79.;
                    double Z=C+12.*(a-2.5)+4.*FMath::Cos(t*14.+a*.3);
                    if(j)Z+=17.*FMath::Sin(t*12.+a*2.)+12.*FMath::Cos(t*8.+a);
                    if(i)P.Linea2(dx+w*.155*(i-1)/79.,InicioY,dx+w*.155*t,Z,Col,4.);
                    InicioY=Z;
                }
            }
            auto OndaLuz=[&](double a,double b,double n,double u,uint32 Color){
                double previo=0.;
                for(int i=0;i<=180;++i){
                    const double t=i/180.;
                    const double z=C+u*FMath::Sin((t-T*.21)*2.*UE_DOUBLE_PI*n);
                    if(i)P.Linea2(a+(b-a)*(i-1)/180.,previo,a+(b-a)*t,z,Color,2.4);
                    previo=z;
                }
            };
            OndaLuz(x,dx-16.,4.,27.,P.Rojo);
            OndaLuz(dx+w*.155+16.,fin,8.,j?4.:27.,P.Azul);
            P.Txt(x,C+44,TEXT("Luz incidente   ·   f"),12,P.Rojo,true,w*.38);
            P.Txt(dx+w*.175,C+44,j?TEXT("Señal débil   ·   2f"):TEXT("Segundo armónico   ·   2f"),12,P.Azul,true,w*.38);
        }
        P.Txt(x,L.Y+L.H-42,TEXT("Dibujo conceptual   ·   El color identifica las señales, no la longitud de onda real."),11,P.Gris,false,w,1);
        Ficha(P,TEXT("Señal óptica"),TEXT("Doble frecuencia"),TEXT("Segunda observación"),TEXT("Sonda fluorescente"),TEXT("La organización y la orientación afectan la señal. Una sonda que reconoce cadenas desplegadas aporta evidencia adicional."));
        P.Parrafo(Panel.X+24,Panel.Y+Panel.H-143,Panel.W-48.,TEXT("Las dos observaciones permiten contrastar una misma región del tejido."),12,P.Oro,3);
        return;
    }
    if(K.Id==TEXT("ps_oct")){
        J Datos=Conexion->GetObjectField(TEXT("grafico"));const auto& M=Datos->GetArrayField(TEXT("muestras"));
        P.Txt(L.X+24,L.Y+17,TEXT("TOMOGRAFÍA ÓPTICA SENSIBLE A LA POLARIZACIÓN    /    PS-OCT"),12,P.Menta,true,L.W-48.);
        P.Txt(x,y-58,TEXT("Desfase medio de la luz por micrómetro de profundidad   ·   °/µm"),13,P.Gris,true,w);
        for(int i=0;i<=5;++i){
            double yy=y+h-i*h*.2;
            P.Txt(x-60,yy-10,Num(i*.1,1),12,P.Gris,false,48,2);
            P.Linea2(x,yy,x+w,yy,P.Linea);
        }
        for(int i=0;i<2;++i){
            auto O=M[i]->AsObject();
            double valor=O->GetNumberField(TEXT("media")),error=O->GetNumberField(TEXT("ee"));
            const double a=x+w*(.26+.48*i),b=y+h-valor*h*2.;
            uint32 Color=i?P.Oro:P.Menta;
            P.Caja(a-w*.123,b,w*.246,h+y-b,Color,.73f);
            P.Linea2(a,b-error*h*2.,a,b+error*h*2.,P.Blanco,2.);
            for(double r:{-1.,1.})P.Linea2(a-12.,b+error*r*h*2.,a+12.,b+error*r*h*2.,P.Blanco,2);
            P.Txt(a-w*.21,b-error*h*2.-38,Cadena(O,TEXT("rotulo")),15,Color,true,w*.42,1);
            P.Txt(a-w*.21,y+h+17,Cadena(O,TEXT("grupo")),13,P.Blanco,true,w*.42,1);
        }
        P.Txt(x,y+h+69,TEXT("Pierce y cols.   ·   Burns, 2004   /   Media y error estándar   /   26 sitios por grupo"),11,P.Gris,false,w,1);
        Ficha(P,TEXT("Medición  ·  media de cada grupo"),TEXT("0,401 frente a 0,249 °/µm"),TEXT("Cambio relativo de la señal"),TEXT("−37,9 %"),TEXT("Las barras verticales indican el error estándar de cada media. Se midieron sitios de piel y el número de pacientes puede ser distinto."),P.Oro);
        P.Parrafo(Panel.X+24,Panel.Y+Panel.H-143,Panel.W-48.,TEXT("Esta diferencia óptica no indica el porcentaje de colágeno desnaturalizado."),12,P.Menta,3);
        return;
    }

    J R=Conexion->GetObjectField(TEXT("regiones"))->GetObjectField(K.Id);
    const auto ArchivoLamina=Cadena(R,TEXT("archivo"));const auto& Q=R->GetArrayField(TEXT("xywh"));
    const bool Art1=Cadena(R,TEXT("fuente"))==TEXT("hofmann");
    const FString Autores=Art1?TEXT("Hofmann y cols."):TEXT("von Müller, Bulman y cols.");
    const double Mic=R->GetNumberField(TEXT("barra_um"));
    const FString Barra=Num(Mic,Mic<1.?1:0)+TEXT(" µm");
    P.Txt(L.X+22,L.Y+12,TEXT("PIEL HUMANA   /   ")+Cadena(R,TEXT("tecnica")).ToUpper(),11.7,P.Menta,true,L.W-45.);
    double X0=Q[0]->AsNumber(),Y0=Q[1]->AsNumber(),W0=Q[2]->AsNumber(),H0=Q[3]->AsNumber();
    double ox=0.,oy=0.,u=0.;
    const bool Alt=K.Id==TEXT("control")||K.Id==TEXT("lesion")||K.Id.StartsWith(TEXT("tem_"));
    if(Frase>0&&Paso<1.&&K.Id!=Etapas[Frase-1].Id){
        auto AnteriorR=Conexion->GetObjectField(TEXT("regiones"))->GetObjectField(Etapas[Frase-1].Id);
        if(Cadena(AnteriorR,TEXT("archivo"))==ArchivoLamina&&K.Id!=TEXT("conservada")&&K.Id!=TEXT("alterada")){
            auto& Ant=AnteriorR->GetArrayField(TEXT("xywh"));
            X0=FMath::Lerp(Ant[0]->AsNumber(),X0,Paso);Y0=FMath::Lerp(Ant[1]->AsNumber(),Y0,Paso);
            W0=FMath::Lerp(Ant[2]->AsNumber(),W0,Paso);H0=FMath::Lerp(Ant[3]->AsNumber(),H0,Paso);
        }
    }
    AlinearImagen(P,ArchivoLamina,L.X+21.,L.Y+51.,L.W-42.,L.H-108.,X0,Y0,W0,H0,ox,oy,u);
    int pt=int(K.Datos->GetNumberField(TEXT("punto")));
    if(pt<0&&K.Id==TEXT("conservada"))pt=0;
    if(pt<0&&K.Id==TEXT("alterada"))pt=Frase==9?0:1;
    const auto& Hits=R->GetArrayField(TEXT("puntos"));
    if(Hits.IsValidIndex(pt)&&u>0.&&Paso>.68){
        const auto& V=Hits[pt]->AsArray();
        const double ax=ox+V[1]->AsNumber()*u,ay=oy+V[2]->AsNumber()*u;
        const bool Izq=Alt||ax>L.CX();
        const double rb=FMath::Min(221.,P.Mide(V[0]->AsString(),12,true)+29.);
        const double bx=Izq?L.X+17.:L.X+L.W-rb-17.,by=FMath::Clamp(ay+(ay<L.CY()?-54.:54.),L.Y+69.,L.Y+L.H-91.);
        const double finalX=Izq?bx+rb:bx;
        P.Linea2(finalX,by,ax,ay,0x162A39,3.);
        P.Linea2(finalX,by,ax,ay,P.Oro,1.5);
        P.Caja(ax-5,ay-5,10,10,0x142333);P.Caja(ax-3,ay-3,6,6,P.Oro);
        P.Caja(bx,by-18.,rb,36.,0x102232,.96f);
        P.Txt(bx+7,by-10.,V[0]->AsString(),12,P.Oro,true,rb-14.,1);
    }
    P.Txt(L.X+22,L.Y+L.H-36.,Autores+TEXT("   ·   Scientific Reports   ·   CC BY 4.0   ·   Recorte con rótulos de Astra"),10.6,P.Gris,false,L.W-44.);
    Ficha(P,TEXT("Método"),Cadena(R,TEXT("tecnica")),TEXT("Longitud de la barra de referencia"),Barra,Cadena(R,TEXT("pie")));
    P.Parrafo(Panel.X+24,Panel.Y+Panel.H-170,Panel.W-48.,Cadena(R,TEXT("limite")),11.7,P.Oro,5);
}
void FAstraProteinas::DibujarBomba(Pinta& P){
    const auto& K=PasoActual();const auto& L=Lienzo;
    if(MedirReflujo()||K.Id==TEXT("vela")||K.Id==TEXT("episodios")||K.Id==TEXT("porcentaje")||K.Id==TEXT("limite")){PanelReflujo(P);return;}
    if(K.Id==TEXT("escala")){
        const double bruto=Grado>=0.?Grado*4.:Frase==4?3.:3.-2.*FMath::SmoothStep(.03,.75,Fase);
        const double ph=FMath::RoundToDouble(bruto*100.)/100.;
        const double factor=FMath::Pow(10.,3.-ph);
        P.Txt(L.X+24,L.Y+17,TEXT("ACIDEZ   /   ACTIVIDAD DE LOS IONES HIDRÓGENO"),12,P.Menta,true,L.W-48.);
        const double x=L.X+92.,y=L.Y+L.H*.71,w=L.W-184.;
        for(int i=0;i<=4;++i){
            const double a=x+w*i/4.;
            P.Linea2(a,L.Y+99,a,y,P.Linea);
            P.Caja(a-2,y-6,4,15,P.Gris);
            P.Txt(a-45,y+21,TEXT("pH ")+Num(i,0),13,P.Blanco,true,90,1);
            P.Txt(a-78,L.Y+61,Num(FMath::Pow(10.,3.-i),i==4?1:0)+TEXT(" ×"),12,P.Oro,true,156,1);
        }
        for(int j=0;j<90;++j){
            const double t=(j+.5)/90.;
            P.Caja(x+j*w/90.,y-204.,w/90.+.5,153.,t<.5?0xC76754:0x56AFA2,float(.93-.59*t));
        }
        P.Linea2(x,y,x+w,y,P.Gris,1.5);
        P.Linea2(x+w*.75,L.Y+109.,x+w*.75,y,P.Oro,2.5);
        const double ax=x+w*ph/4.;
        P.Linea2(ax,L.Y+117.,ax,y+7.,P.Blanco,3.);
        P.Caja(ax-59,y-151.,118.,47.,0x091B25);
        P.Txt(ax-54,y-141.,TEXT("pH ")+Num(ph,2),16,P.Blanco,true,108.,1);
        P.Txt(x,y+92.,TEXT("Actividad relativa frente a pH 3     =     10 elevado a (3 − pH)"),14,P.Gris,true,w,1);
        Ficha(P,TEXT("pH seleccionado"),Num(ph,2),TEXT("Actividad de H⁺ relativa a pH 3"),Num(factor,2)+TEXT(" ×"),TEXT("El valor relativo compara actividades. La escala es logarítmica. Dos pasos de una unidad equivalen a dos factores de diez."),P.Oro);
        Regular(P,0,TEXT("Más ácido"),TEXT("Menos ácido"),ph/4.,TEXT("acidez"),P.Oro);
        return;
    }
    P.Caja(L.X+13,L.Y+14,359.,33.,0x0B1824,.91f);
    P.Txt(L.X+24,L.Y+21,TEXT("ESQUEMA 3D   /   ESCALA ILUSTRATIVA"),11,P.Oro,true,330.);
    if(K.Id==TEXT("pared")){
        Ficha(P,TEXT("Membrana de la célula parietal"),TEXT("Cara hacia la luz"),TEXT("Intercambio mediante ATP"),TEXT("Sale H⁺   /   Entra K⁺"),TEXT("La luz es el interior de la glándula que comunica con la cavidad del estómago. Las vías de salida de cloruro se dibujan por separado."));
        P.Parrafo(Panel.X+24,Panel.Y+Panel.H-144,Panel.W-48,TEXT("La animación muestra el sentido del transporte. Las cantidades y los tiempos son ilustrativos."),12,P.Oro,4);
    }else if(K.Id==TEXT("alimento")){
        Ficha(P,TEXT("Proteína de la comida"),Frase<9?TEXT("Cambio de forma"):TEXT("Corte de la cadena"),TEXT("Causa destacada"),Frase<9?TEXT("Protonación de grupos"):TEXT("Hidrólisis por pepsina"),TEXT("El ácido puede cambiar el estado de carga y las atracciones. La pepsina facilita la rotura de enlaces peptídicos con agua."),P.Oro);
        P.Parrafo(Panel.X+24,Panel.Y+Panel.H-148,Panel.W-48,TEXT("Las esferas indican partes de la cadena. Es un ejemplo genérico de digestión, sin una secuencia molecular concreta."),12,P.Gris,4);
    }else{
        Ficha(P,TEXT("Dirección del movimiento"),TEXT("Estómago a esófago"),TEXT("Contenido del reflujo"),Frase<22?TEXT("Ácido"):TEXT("Menos ácido"),TEXT("En el esquema conservamos el movimiento hacia arriba y modificamos la acidez para distinguir los dos efectos."),P.Oro);
        P.Parrafo(Panel.X+24,Panel.Y+Panel.H-150,Panel.W-48,TEXT("La vista ilustra el mecanismo del tratamiento. La respuesta clínica depende de cada caso."),12,P.Gris,3);
    }
}