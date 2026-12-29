#include "AstraPantalla.h"

// Las mallas proceden del mismo estudio s0667 (1,5 mm). Se conserva el origen común.
// Las dos ramas renales y las líneas luminosas son trayectos esquemáticos superpuestos,
// sin correspondencia con la segmentación individual de esos vasos más pequeños.
namespace AstraConjunto
{
using V=FVector;
static constexpr double Pi=UE_DOUBLE_PI;
static constexpr uint32 Oxi=0xFA7158,Ven=0x7194CD,Verde=0x79DCCA;
static bool Comparar(const FAstraEscena& E){return E.Id==TEXT("c_reserva");}
static bool Visible(const FAstraAtlas& A,const FString& Clave)
{
    if(const auto* Manual=A.Capas.Find(Clave))return *Manual;
    if(Comparar(A.E)||A.Manual)return true;
    if(Clave==TEXT("corazon")||Clave==TEXT("vasos"))return A.E.Frase>=2;
    if(Clave==TEXT("rinon"))return A.E.Frase>=3;
    if(Clave==TEXT("musculo"))return A.E.Frase>=4;
    return true;
}
static FString Decimal(double X,int32 N=1)
{
    return FString::Printf(TEXT("%.*f"),N,X).Replace(TEXT("."),TEXT(","));
}
static TArray<V> Spline(const TArray<V>& R)
{
    TArray<V> P;
    for(int i=0;i<R.Num()-1;++i)
    {
        const V A=R[FMath::Max(i-1,0)],B=R[i],C=R[i+1],D=R[FMath::Min(i+2,R.Num()-1)];
        for(int j=0;j<8;++j)
        {
            double U=j/8.,U2=U*U;
            P.Add(.5*(2.*B+U*(C-A)+U2*(2.*A-5.*B+4.*C-D)+(U*U2)*(3.*B-A-3.*C+D)));
        }
    }
    P.Add(R.Last());return P;
}
static void Via(FAstraDibujo& E,const TArray<V>& Ruta,bool Salida,double Fase,int Num,double R,bool Muro)
{
    const auto P=Spline(Ruta);
    if(Muro)E.Tubo(P,R,Salida?0xA23538:0x505894,11);
    const double Q=FMath::Clamp((Salida?E.Flujo.CaO2:E.Flujo.SvO2*E.Flujo.Hb*1.34)/20.,.2,1.);
    for(int i=0;i<Num;++i)
    {
        const double U=FMath::Frac(Fase+i/double(Num))*(P.Num()-1);
        const int32 K=FMath::Min(P.Num()-2,int32(U));
        V Punto=FMath::Lerp(P[K],P[K+1],U-K);
        Punto.Y+=1.06*R;
        E.Bola(Punto,V(.028+R*.41*Q),Salida?0xFFB67E:0x9CCEF1,FRotator::ZeroRotator,9);
    }
}
}
void FAstraAtlas::Conjunto()
{
    using namespace AstraConjunto;
    const bool Comparacion=Comparar(E);
    const bool Cor=Visible(*this,TEXT("corazon")),Pul=Visible(*this,TEXT("pulmon")),
        Vas=Visible(*this,TEXT("vasos")),Ren=Visible(*this,TEXT("rinon")),Mus=Visible(*this,TEXT("musculo"));
    const auto& F=E.Flujo;
    const V OrigenTC(0,0,26.);
    const double Esc=.0245;
    const double Z=E.Frase+E.Fase;
    const double Prox=Comparacion?0.:(1.-FMath::SmoothStep(2.4,4.25,Z));
    const double EnRinon=Comparacion?FMath::SmoothStep(5.6,6.2,Z)*(1.-FMath::SmoothStep(6.85,7.4,Z)):0.;
    const double Ultima=Comparacion?FMath::SmoothStep(9.,10.,Z):0.;
    V Centro(0,0,(Prox*158.+(1.-Prox)*26.)*Esc-26.*Esc-EnRinon*1.3);
    auto Pos=[&](V X){return (X-OrigenTC)*Esc;};
    auto DibujarParte=[&](const TCHAR* Key,uint32 C,V FactorLocal){
        const auto* O=TC.Busca(Key);
        if(!O||O->Caso!=TEXT("s0667"))return;
        TC.Dibujar(E,Key,OrigenTC,FactorLocal*Esc,C,(O->Centro-OrigenTC)*Esc*(V(1.)-FactorLocal));
    };
    if(Pul)
    {
        const double L=FMath::Clamp(F.Volumen/.5,.0,1.4);
        E.Capa=Cor&&Vas?1:0;
        for(const TCHAR* Key:{TEXT("lung_upper_lobe_right"),TEXT("lung_middle_lobe_right"),TEXT("lung_lower_lobe_right"),
            TEXT("lung_upper_lobe_left"),TEXT("lung_lower_lobe_left")})
            DibujarParte(Key,E.Capa?0xDD9B81:0xD98269,V(.989+.023*L,.982+.035*L,.973+.055*L));
        E.Capa=0;
        DibujarParte(TEXT("trachea"),0xCF9D8A,V(1.));
    }
    if(Cor)
    {
        const double Contraccion=.5-.5*FMath::Cos(2.*Pi*F.Latido);
        DibujarParte(TEXT("heart"),0xD14945,V(1.-.06*Contraccion,1.-.082*Contraccion,1.-.046*Contraccion));
    }
    if(Mus)for(auto* Key:{TEXT("iliopsoas_right"),TEXT("iliopsoas_left")})
        DibujarParte(Key,F.Esfuerzo>1.4?0xDB5F4F:0x9B4F48,V(1.));
    if(Ren)for(auto* Key:{TEXT("kidney_left"),TEXT("kidney_right")})
        DibujarParte(Key,F.Filtrado<80.?0x935579:0xB95853,V(1.));
    if(Vas)
    {
        DibujarParte(TEXT("aorta"),0xBC403A,V(1.));
        DibujarParte(TEXT("pulmonary_vein"),0xB65751,V(1.));
        DibujarParte(TEXT("superior_vena_cava"),0x566D9A,V(1.));
        DibujarParte(TEXT("inferior_vena_cava"),0x566D9A,V(1.));
        for(auto* Key:{TEXT("iliac_artery_right"),TEXT("iliac_artery_left")})DibujarParte(Key,0xB8343D,V(1.));
        const double Curso=.277*PasoSangre+.012*FMath::Sin(2.*Pi*F.Latido);
        // La trayectoria luminosa se eleva hacia la cámara para que sea legible en proyección.
        Via(E,{Pos(V(23,88,122)),Pos(V(6,74,168)),Pos(V(4,53,215)),Pos(V(29,19,214)),Pos(V(17,21,156)),
            Pos(V(13,19,82)),Pos(V(12,16,19)),Pos(V(10,13,-66)),Pos(V(1,14,-117))},true,Curso,19,.112,true);
        Via(E,{Pos(V(-2,13,-121)),Pos(V(-18,17,-74)),Pos(V(-19,20,-33)),Pos(V(-18,18,18)),
            Pos(V(-20,12,66)),Pos(V(-18,53,120))},false,Curso*1.3,12,.118,true);
        for(int FactorLocal:{-1,1})
        {
            if(Ren)
            {
                Via(E,{Pos(V(12,16,9)),Pos(V(FactorLocal*31,18,12)),Pos(V(FactorLocal*50,7,-6)),Pos(V(FactorLocal*70,-2,-14))},true,Curso*2.4,5,.071,true);
                Via(E,{Pos(V(FactorLocal*71,1,-23)),Pos(V(FactorLocal*42,18,-16)),Pos(V(FactorLocal*14,21,-10)),Pos(V(-18,21,-8))},false,Curso*2.2,5,.071,true);
            }
            if(Mus)
            {
                Via(E,{Pos(V(1,14,-117)),Pos(V(FactorLocal*32,14,-156)),Pos(V(FactorLocal*64,21,-190)),Pos(V(FactorLocal*92,13,-227))},true,Curso*1.5,7,.088,true);
                Via(E,{Pos(V(FactorLocal*82,18,-228)),Pos(V(FactorLocal*42,26,-189)),Pos(V(FactorLocal*22,31,-161)),Pos(V(-2,13,-121))},false,Curso*1.5,7,.08,true);
            }
            if(Pul)
            {
                Via(E,{Pos(V(-15,73,134)),Pos(V(-16,76,197)),Pos(V(FactorLocal*31,54,201)),Pos(V(FactorLocal*59,26,171))},false,Curso*1.75,6,.118,true);
                Via(E,{Pos(V(FactorLocal*61,26,145)),Pos(V(FactorLocal*47,65,140)),Pos(V(12,73,152))},true,Curso*2.4,5,.09,true);
            }
        }
    }
    if(Pul)E.Rotulo(Pos(V(-85,28,201)),TEXT("Pulmón derecho"),-1,5.,Verde);
    if(Cor)E.Rotulo(Pos(V(12,61,136)),TEXT("Corazón"),-1,2.1,Oxi);
    if(Ren)E.Rotulo(Pos(V(-73,-11,-19)),TEXT("Riñón derecho"),-1,-.4,0xF6B880);
    if(Mus)E.Rotulo(Pos(V(-76,12,-182)),TEXT("Iliopsoas"),-1,-2.9,Oxi);
    E.Dato(TEXT("Entrega total de O₂"),Decimal(F.DO2,0)+TEXT(" ml/min"),0xFFAB88);
    E.Dato(TEXT("Consumo muscular de O₂"),Decimal(F.VO2Musculo,1)+TEXT(" ml/min"));
    E.Dato(TEXT("Filtrado glomerular"),Decimal(F.Filtrado,1)+TEXT(" ml/min"),0xF4C387);
    const double Alejar=FMath::SmoothStep(4.,5.,Z);
    double Distancia=52.-23.*Prox-11.*EnRinon+4.*Ultima;
    if(!Capas.IsEmpty()||Manual){
        FBox Encuadre(ForceInit);
        auto Sumar=[&](const TCHAR* Id){
            if(const auto* P=TC.Busca(Id)){
                Encuadre+=Pos(P->Centro-P->Tam*.5);
                Encuadre+=Pos(P->Centro+P->Tam*.5);
            }
        };
        if(Pul)for(const auto* Key:{TEXT("lung_upper_lobe_right"),TEXT("lung_middle_lobe_right"),TEXT("lung_lower_lobe_right"),
            TEXT("lung_upper_lobe_left"),TEXT("lung_lower_lobe_left"),TEXT("trachea")})Sumar(Key);
        if(Cor)Sumar(TEXT("heart"));
        if(Mus){Sumar(TEXT("iliopsoas_right"));Sumar(TEXT("iliopsoas_left"));}
        if(Ren){Sumar(TEXT("kidney_right"));Sumar(TEXT("kidney_left"));}
        if(Vas)for(const auto* Key:{TEXT("aorta"),TEXT("superior_vena_cava"),TEXT("inferior_vena_cava"),TEXT("iliac_artery_left"),TEXT("iliac_artery_right")})Sumar(Key);
        if(Encuadre.IsValid){
            Centro=Encuadre.GetCenter();const V Tam=Encuadre.GetSize();
            Distancia=FMath::Clamp(FMath::Max3(Tam.X*3.25,Tam.Z*3.78,Tam.Y*3.4),17.,63.);
        }
    }
    E.Camara(Centro,Distancia,
        -91.+(9.+8.*Alejar)*FMath::Sin(E.T*.112)+EnRinon*21.,7.+3.*FMath::Sin(E.T*.092));
}

void FAstraPintor::PanelConjunto(double Iz,double T,double An,double B)
{
    using namespace AstraConjunto;
    const auto& F=A.E.Flujo;
    if(!A.VistaLimpia)
    {
        const TCHAR* Etiqueta[]={TEXT("Pulmón"),TEXT("Corazón"),TEXT("Vasos"),TEXT("Riñón"),TEXT("Músculo")};
        const TCHAR* Clave[]={TEXT("pulmon"),TEXT("corazon"),TEXT("vasos"),TEXT("rinon"),TEXT("musculo")};
        bool Alguna=false;
        for(const auto* K:Clave)Alguna|=Visible(A,K);
        if(!Alguna)Txt(Iz,H*.46,TEXT("Activá una capa para volver a verla"),17,Gris,true,An,1);
        const double X=Iz+27;
        Txt(X,B-163,TEXT("CAPAS VISIBLES"),10,Gris,true,226);
        for(int32 i=0;i<5;++i)
            Boton(X+(i%3)*91,B-141+(i/3)*34,86,30,Etiqueta[i],TEXT("organo.")+FString(Clave[i]),Visible(A,Clave[i]),10);
        Boton(X+182,B-107,86,30,TEXT("Todas"),TEXT("reunir"),false,10);
    }
    if(!A.VerCapas)return;
    const double Med=FMath::Min(324.,An*.24),X=W-Med-32.;double Y=T+FMath::Max(71.,(B-T-352.)*.38);
    const uint32 Amarillo=0xEEBF79;
    FString Caso=TEXT("Referencia");
    if(F.FallaBomba>.05)Caso=TEXT("Bombeo reducido");
    else if(F.Hb<14.8)Caso=TEXT("Menos hemoglobina");
    else if(F.Esfuerzo>1.1)Caso=TEXT("Esfuerzo");
    if(A.Manual)Caso=TEXT("Ajuste manual");
    Caja(X,Y,Med,A.VistaLimpia?304:351,Fondo,.935f);
    Caja(X,Y,Med,3,Menta);
    Txt(X+15,Y+15,TEXT("MODELO   /   ")+Caso.ToUpper(),11,Menta,true,Med-30.);
    Txt(X+15,Y+44,TEXT("Sangre arterial"),14,Blanco,true,Med-30.);
    auto LineaValor=[&](int32 J,FString Concepto,FString Valor,uint32 Color){
        const double Pos=Y+81.+38.*J;
        Txt(X+15,Pos,Concepto,11,Gris,false,Med*.52);
        Txt(X+Med*.5,Pos-2.,Valor,12,Color,true,Med*.5-14.,2);
        Caja(X+15,Pos+26.,Med-30.,1,Linea,.84f);
    };
    LineaValor(0,TEXT("Hemoglobina"),Decimal(F.Hb)+TEXT(" g/dl"),F.Hb<14.?Amarillo:Blanco);
    LineaValor(1,TEXT("Saturación"),Decimal(100.*F.SaO2)+TEXT(" %"),Menta);
    LineaValor(2,TEXT("Contenido de O₂"),Decimal(F.CaO2)+TEXT(" ml/dl"),Blanco);
    LineaValor(3,TEXT("Gasto cardíaco"),Decimal(F.Gasto,2)+TEXT(" l/min"),F.FallaBomba>.15?Amarillo:Blanco);
    Txt(X+15,Y+240,TEXT("Entrega = contenido × gasto × 10"),11,Blanco,true,Med-25.);
    Txt(X+15,Y+269,TEXT("TC s0667   ·   trayectos ilustrados"),10,Tenue,false,Med-25.);
    if(!A.VistaLimpia)Boton(X+14,Y+300,Med-28.,35,TEXT("Modificar condiciones"),TEXT("grafo"),false,11,Menta);
}
bool FAstraAtlas::CapaConjunto(const FString& Clave)const{return AstraConjunto::Visible(*this,Clave);}

