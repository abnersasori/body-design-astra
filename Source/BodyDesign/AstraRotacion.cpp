// Anatomy Astra · ATP sintasa humana durante k_sintasa.
// Superficie de 8H9S ya incluida en el atlas. Las posturas de referencia se
// ajustan a 8H9S, 8H9T, 8H9V y 8H9U, archivos PDB CC0. Lai y cols., 2023,
// https://doi.org/10.1016/j.molcel.2023.04.029. Parámetros en generar_rotor.py.
// Esta interpolación pedagógica no es una película experimental ni una simulación
// atomística. La membrana, el tránsito y los transportadores son esquemáticos.
// La cadena K (IF1 en 8H9S) sólo se conserva en la vista experimental k_crio.
#include "AstraAtlas.h"
#include "Serialization/MemoryReader.h"

namespace AstraRotorHumano
{
    using V=FVector;
    using Ruta=TArray<V>;
    using Indices=TArray<int32>;
    static constexpr double Pi=3.14159265358979323846;
    static constexpr uint32 Cobre=0xD79B65,Oro=0xFBC269,Turquesa=0x70EAC8,Azul=0x8FCAF0;
    static constexpr uint32 Fosfato=0xF7CA68,Proton=0xFFA170,Lavanda=0xD4ACFF,Claro=0xFFF1B9;

    struct FPostura
    {
        double X,Y,Z,W,DX,DY,DZ;
        V Aplicar(const V& P)const
        {
            const V Q(X,Y,Z);
            const V U=(Q^P)*2.;
            return P+U*W+(Q^U)+V(DX,DY,DZ);
        }
    };
    // INICIO COORDENADAS · generar_rotor.py · 8H9S T V U S
    static constexpr FPostura Anillo[5]={
        {0.,0.,0.,1.,0.,0.,0.},
        {0.01018938,0.01117850,0.88699820,0.46152508,-0.12311287,-0.04292116,-0.08517508},
        {0.01623018,0.02208630,0.91035510,-0.41291933,-0.06187031,-0.21249319,-0.01539966},
        {0.02522767,0.04299602,0.76945753,-0.63674957,0.05479270,-0.33327946,0.01638136},
        {0.,0.,0.,-1.,0.,0.,0.}
    };
    static constexpr FPostura Eje[5]={
        {0.,0.,0.,1.,0.,0.,0.},
        {0.00361826,-0.00327226,0.87842394,0.47785728,-0.08039796,-0.02473384,-0.09850869},
        {0.01850031,0.00115610,0.91161420,-0.41062874,-0.10524939,-0.14718834,-0.01973158},
        {0.02923033,0.01846982,0.78462140,-0.61901027,-0.01513385,-0.27746168,0.00873110},
        {0.,0.,0.,-1.,0.,0.,0.}
    };
    static constexpr double Cabeza[3][6][10][3]={
        {
            {{-0.14779028,-0.15370567,-0.22865173},{0.01573664,0.01002291,0.02184380},{-0.01360106,0.00475447,0.01584832},{-0.04568944,-0.07750590,-0.02671636},{-0.00098569,0.00607749,-0.00824797},{0.00563314,-0.00554158,0.01157116},{0.00002929,-0.01334685,-0.00109458},{-0.01016280,-0.00814810,-0.00211060},{0.00248325,-0.00372165,-0.00271315},{0.00584703,-0.00220726,0.01556971}},
            {{-0.19299717,0.32867580,-0.38387527},{0.01564352,0.03044754,-0.03286606},{-0.01551727,-0.10748998,-0.22325548},{-0.00805862,0.17568420,-0.01600857},{-0.00315386,-0.01258300,-0.00240589},{-0.00120480,-0.01532932,-0.01226933},{0.00993096,0.01431392,0.00520929},{0.01246947,-0.00674142,-0.01593196},{-0.00241782,0.01176356,-0.02459291},{0.00065016,-0.01746156,-0.00614156}},
            {{0.07029899,0.18143482,0.12832893},{0.03203369,0.00588446,-0.14584516},{0.01392219,-0.00871882,-0.07462157},{0.06050515,0.05122991,0.00641807},{-0.00831796,0.00554823,0.02233499},{-0.01142621,0.00004869,0.00797320},{0.00710208,-0.00049378,-0.00124123},{-0.01219392,0.00298775,0.00974145},{0.00071563,0.00713116,-0.00994563},{0.00000046,0.00115851,0.01268765}},
            {{0.62365905,-0.08717218,-1.04193130},{-0.14145091,-0.17126966,-0.35849745},{0.42987500,-0.00804422,-0.25196661},{0.53826486,0.01252734,-0.37055688},{-0.02957759,0.02690126,-0.02111858},{-0.01643405,-0.01149785,0.00913447},{0.09822394,0.01689651,-0.02921845},{0.09286873,0.06093507,0.02324626},{-0.02309690,-0.08931808,-0.12157710},{0.08971819,-0.03073279,-0.08516718}},
            {{0.68356809,-0.91466641,0.75306590},{-0.24778267,0.40852862,-0.38261097},{-0.38684236,0.07124441,0.41854395},{0.52697286,-0.49344452,0.16839068},{0.04018170,-0.02025937,-0.01902927},{-0.04342870,0.02778078,0.03638288},{0.09130303,-0.06271945,-0.00854321},{-0.00256633,-0.01911880,-0.05384444},{-0.05045741,0.11206421,-0.11627785},{-0.09126488,-0.00537021,0.10063034}},
            {{-0.13809950,-0.14836991,-0.35133909},{0.02002702,-0.01660884,0.12013189},{-0.03386993,-0.01160209,0.10334125},{-0.05853342,-0.08678077,-0.05883857},{-0.00305878,0.01797345,-0.00253602},{0.00387282,0.00215887,-0.00275023},{-0.00410755,-0.01452053,-0.00271915},{-0.01345757,0.01183419,-0.02897179},{0.00040678,-0.00256868,0.01230949},{-0.00053605,0.00003018,0.02845345}},
        },
        {
            {{-0.47290411,-0.05595216,0.10484622},{0.04307148,-0.02339101,0.09864505},{-0.06350083,0.02538233,-0.12977050},{-0.12994588,0.11768556,-0.02720347},{0.00556278,-0.01902469,0.00057771},{0.01162535,-0.00560102,0.00508338},{-0.00812540,0.01666610,-0.00688097},{-0.00502279,0.00531418,-0.00162753},{0.01459019,-0.00838282,-0.01520771},{0.00586355,0.00557347,-0.01810589}},
            {{-0.07386666,0.21305757,-0.42007493},{0.01956116,0.07323652,-0.10468874},{-0.10664374,-0.11651917,-0.22166402},{0.10046400,0.21472055,-0.04881784},{-0.00112474,-0.00429112,-0.00037035},{-0.01094631,-0.01632458,-0.01004406},{0.01991528,0.02314755,0.00080303},{0.00957370,0.01028196,0.01091617},{-0.00005343,0.00735283,-0.04094683},{-0.01263437,-0.02430550,-0.00940220}},
            {{-0.18264207,-0.37461146,-0.10907249},{0.01187790,0.04633675,0.07943467},{-0.11882686,0.00912425,0.00611675},{-0.04315092,-0.06649317,-0.02921232},{-0.00538711,0.01436975,-0.00928418},{0.00691489,0.00279029,0.01142655},{-0.00452457,-0.00518261,0.00029061},{0.01156415,-0.01153791,0.01259442},{0.00098282,0.00518248,0.01509247},{-0.00021106,-0.00221932,0.00431931}},
            {{0.56904484,-0.18243558,-1.15397953},{-0.22508696,-0.16387165,-0.45406265},{0.34764052,0.03534975,-0.22770775},{0.57240526,0.06129087,-0.42452021},{-0.02405474,0.02531897,-0.02414691},{0.00563580,-0.00019695,0.03949272},{0.10375292,0.02659827,-0.03609118},{0.05387805,0.05880465,0.03091980},{-0.06225467,-0.10547685,-0.13452118},{0.09905781,-0.01252713,-0.08141414}},
            {{1.08191411,-1.73182121,0.89252525},{-0.41038859,0.70082950,-0.46059795},{-0.30078118,-0.11636409,0.56709416},{0.67339672,-0.65709300,0.15347580},{0.05427502,-0.05141601,-0.01406582},{-0.02492763,0.01075552,0.03640321},{0.09983496,-0.06712683,-0.01864463},{-0.03147383,0.04258335,-0.04409625},{-0.07796558,0.14808299,-0.12750662},{-0.08785712,-0.02829769,0.13196576}},
            {{0.21464531,0.84426118,0.63238577},{0.03429235,0.60171799,-0.10364537},{-0.35561334,-0.23623480,-0.47804351},{0.11243211,0.65790136,0.12803793},{0.00886968,-0.00560955,-0.01110275},{0.00000279,0.03416902,0.01135974},{-0.00040337,0.09833770,-0.01235453},{-0.03449152,-0.09890070,0.05415617},{-0.00669764,0.11950987,-0.02413695},{-0.09500554,-0.05243578,-0.13087629}},
        },
        {
            {{-0.36991494,-0.25132735,0.17742861},{0.04459088,0.10752245,0.07976693},{-0.17999325,-0.00800068,-0.16088921},{-0.12208643,0.12409959,-0.01421641},{0.01063097,-0.01594796,0.00120569},{0.01030151,-0.00302028,0.00588802},{-0.00998732,0.01708336,-0.00582051},{-0.00537001,0.00312852,-0.00554402},{0.01546022,-0.00917018,-0.01541178},{0.00765663,0.00237964,-0.02314196}},
            {{-0.16213281,-0.14917485,-0.24095093},{-0.02902053,0.17859314,-0.03774921},{-0.21875362,-0.09140940,-0.19651458},{0.00424400,0.12004378,0.00275682},{-0.01072345,-0.01457597,-0.00080148},{-0.01234380,-0.01620204,-0.02156596},{0.00222489,0.00648070,0.00340881},{-0.00183869,0.00814879,-0.00121559},{-0.00122504,0.00561625,-0.00998728},{-0.00181483,-0.00846779,0.00157364}},
            {{-0.11944038,-0.36995247,-0.00647650},{-0.01908501,0.13922953,0.02208947},{-0.21248114,-0.02591265,-0.06987868},{-0.04470412,0.01674444,-0.00714869},{-0.00434310,0.01054923,0.00216977},{-0.00451024,-0.00092790,0.00513119},{-0.01107200,0.00107258,0.00107898},{0.01065359,-0.00322337,0.01140017},{-0.00660625,0.00205872,0.00955693},{-0.01009325,-0.00792431,-0.01546741}},
            {{0.67559029,-0.34812436,-1.11847887},{-0.21467437,-0.06621964,-0.45850667},{0.22004897,0.08632151,-0.24537249},{0.58207579,0.10384550,-0.43437383},{-0.02729703,0.02326141,-0.02118022},{0.00008117,0.00115802,0.02832941},{0.09958014,0.03459656,-0.03883627},{0.05315688,0.06642638,0.02704256},{-0.04771722,-0.11491356,-0.13004550},{0.09871148,0.00506278,-0.08487741}},
            {{0.10231619,-0.45761473,0.23748090},{-0.05494929,0.14038741,-0.10813237},{-0.17993834,-0.01895690,0.10134696},{0.09178161,-0.05381787,0.05938360},{0.00490349,0.01102238,0.00622373},{-0.01275471,0.00802435,0.01768043},{0.01055906,-0.01119019,0.00342802},{-0.00870195,0.01798488,-0.00897488},{-0.00805258,-0.00198855,-0.02047603},{-0.00469697,-0.00523305,0.02022308}},
            {{0.23966364,0.64855934,0.63895478},{-0.05867413,0.72907740,-0.15206040},{-0.44340438,-0.26732215,-0.46586750},{0.08001527,0.64645687,0.11823763},{0.01249022,-0.00780897,-0.01173960},{-0.00810835,0.02799086,0.01119008},{-0.00896744,0.09225870,-0.01160597},{-0.02086997,-0.09607687,0.06048259},{-0.02295085,0.12361308,-0.02702034},{-0.09136036,-0.06275848,-0.12178420}},
        },
    };
    static constexpr double Glutamatos[8][3]={
        {0.44626397,-0.89713798,3.81210948},
        {0.92782540,-0.27657326,3.75295975},
        {0.89547686,0.40899383,3.73963587},
        {0.26003931,0.81901742,3.77580326},
        {-0.45503411,0.88880731,3.74281529},
        {-0.87956460,0.25283765,3.84831713},
        {-0.88036703,-0.43800858,3.82187295},
        {-0.31361697,-0.94539537,3.81294824},
    };
    // FIN COORDENADAS
    static double Fase(double X){return X-FMath::FloorToDouble(X);}
    static double Paso(double X,double Inicio,double Fin)
    {
        const double T=FMath::Clamp((X-Inicio)/(Fin-Inicio),0.,1.);
        return T*T*(3.-2.*T);
    }
    static V Mezcla(V P,V Q,double T){return P+(Q-P)*T;}
    static double Mezcla(double P,double Q,double T){return P+(Q-P)*T;}
    static FPostura Enlace(const FPostura& A,const FPostura& B,double U)
    {
        // Los signos de los cuaterniones siguen una vuelta completa sin invertirla.
        const double X=Mezcla(A.X,B.X,U),Y=Mezcla(A.Y,B.Y,U),Z=Mezcla(A.Z,B.Z,U),W=Mezcla(A.W,B.W,U);
        const double S=1./FMath::Sqrt(X*X+Y*Y+Z*Z+W*W);
        return {X*S,Y*S,Z*S,W*S,Mezcla(A.DX,B.DX,U),Mezcla(A.DY,B.DY,U),Mezcla(A.DZ,B.DZ,U)};
    }
    struct FCiclo
    {
        int32 Tramo=0;
        double U=0.,Vueltas=0.;
        FPostura Aro{},Vastago{};
        explicit FCiclo(double Tiempo)
        {
            // La frase sobre una revolución completa abarca exactamente una vuelta.
            Vueltas=Tiempo<3.?.25*Paso(Tiempo,2.4,3.):Tiempo<5.?.25+.875*(Tiempo-3.):Tiempo-3.;
            constexpr double Referencias[]={0.,122.91,228.51,256.56,360.};
            const double Grados=Fase(Vueltas)*360.;
            while(Tramo<3&&Grados>=Referencias[Tramo+1])++Tramo;
            const double T=(Grados-Referencias[Tramo])/(Referencias[Tramo+1]-Referencias[Tramo]);
            U=.39*T+.61*Paso(T,0.,1.);
            Aro=Enlace(Anillo[Tramo],Anillo[Tramo+1],U);
            Vastago=Enlace(Eje[Tramo],Eje[Tramo+1],U);
        }
    };
    struct FParte
    {
        uint32 Color=0;
        Ruta Pos[4];
        Indices Caras;
    };
    static V Deformar(V P,int32 Pieza,int32 Estado)
    {
        // Ajuste espacial independiente en cada subunidad alfa o beta. Conserva
        // su posición en el conjunto aunque cambien las etiquetas de autor.
        const double X=P.X,Y=P.Y,Z=P.Z;
        const double Q[]={1.,X,Y,Z,X*X,Y*Y,Z*Z,X*Y,X*Z,Y*Z};
        V D=V::ZeroVector;
        for(int32 K=0;K<10;++K)
        {
            const double* C=Cabeza[Estado][Pieza][K];
            D+=V(C[0],C[1],C[2])*Q[K];
        }
        return P+D;
    }
    static TArray<FParte> LeerComplejo()
    {
        TArray<uint8> Datos;
        const FString Archivo=AstraDatos::Ruta(TEXT("8h9s.bin"));
        if(!FFileHelper::LoadFileToArray(Datos,*Archivo)||Datos.Num()!=776612)return {};
        // La edición exacta fija la correspondencia de las 28 cadenas y sus vértices.
        uint32 Suma=2166136261u;
        for(uint8 B:Datos)Suma=(Suma^uint32(B))*16777619u;
        if(Suma!=0xCCFD9F32u)return {};
        FMemoryReader Ar(Datos,true);
        uint32 Firma=0,Cantidad=0;
        Ar<<Firma<<Cantidad;
        if(Firma!=0x31305341u||Cantidad!=28u)return {};
        TArray<FParte> Piezas;
        Piezas.Reserve(28);
        for(int32 J=0;J<28;++J)
        {
            FParte Parte;
            uint32 NV=0,NT=0;
            Ar<<Parte.Color<<NV<<NT;
            if(Ar.IsError()||NV<4||NT<4||NV>10000||NT>10000||Ar.TotalSize()-Ar.Tell()<12ll*(NV+NT))return {};
            Parte.Pos[0].Reserve(int32(NV));
            for(int32 I=0;I<int32(NV);++I)
            {
                float X=0,Y=0,Z=0;Ar<<X<<Y<<Z;
                if(!FMath::IsFinite(X)||!FMath::IsFinite(Y)||!FMath::IsFinite(Z))return {};
                Parte.Pos[0].Add(V(double(X),double(Y),double(Z)));
            }
            Parte.Caras.SetNumUninitialized(int32(3*NT));
            for(int32& I:Parte.Caras)
            {
                Ar<<I;
                if(I<0||I>=int32(NV))return {};
            }
            if(J<6)for(int32 L=0;L<3;++L)
            {
                Parte.Pos[L+1].Reserve(int32(NV));
                for(const V& P:Parte.Pos[0])Parte.Pos[L+1].Add(Deformar(P,J,L));
            }
            Piezas.Add(MoveTemp(Parte));
        }
        if(Ar.IsError()||Ar.Tell()!=Ar.TotalSize())return {};
        return Piezas;
    }
    static void Camara(FAstraDibujo& E,double P)
    {
        // Foco y ángulo se mantienen continuos al pausar o invertir la narración.
        struct FPlano{double Tiempo;V Centro;double Distancia,Yaw,Vertical;};
        const FPlano Tomas[]={
            {0.,V(-.32,.02,.63),48.5,-111.,10.},
            {1.44,V(.0,.05,.80),47.5,-96.,7.},
            {2.16,V(.16,0.,.96),45.5,-89.,6.},
            {2.91,V(.38,0.,3.48),24.8,-103.,16.},
            {3.53,V(.37,.05,3.85),19.9,-113.,31.},
            {3.94,V(.33,.03,3.72),21.7,-118.,22.},
            {4.42,V(.27,.0,1.27),32.7,-101.,9.},
            {4.96,V(.34,.0,-.45),44.6,-81.,4.},
            {5.51,V(.03,.0,-1.97),28.2,-100.,-26.},
            {5.95,V(.0,.0,-2.19),30.5,-114.,-43.},
            {6.36,V(.12,.0,-.50),44.6,-101.,-14.},
            {6.91,V(.12,.0,.28),47.8,-90.,6.},
            {7.36,V(-3.15,.0,2.16),35.6,-96.,12.},
            {7.91,V(-3.19,.0,2.18),35.8,-105.,8.},
            {8.51,V(-1.54,.0,.24),48.1,-98.,5.},
            {9.,V(-.35,.0,.25),47.7,-90.,7.}
        };
        for(int32 J=1;J<int32(sizeof(Tomas)/sizeof(Tomas[0]));++J)
        {
            const auto& A=Tomas[J-1];const auto& B=Tomas[J];
            if(P>B.Tiempo)continue;
            const double U=Paso(P,A.Tiempo,B.Tiempo);
            E.Camara(Mezcla(A.Centro,B.Centro,U),Mezcla(A.Distancia,B.Distancia,U),
                Mezcla(A.Yaw,B.Yaw,U),Mezcla(A.Vertical,B.Vertical,U));
            return;
        }
    }
    static void Recorte(FAstraDibujo& E,const Ruta& P,const Indices& Tri,uint32 Color,double Apertura,bool Superior)
    {
        if(Apertura<.001){E.Malla(P,Tri,Color);return;}
        // Un corte de visualización. Las cadenas siguen enteras y las caras
        // delanteras pasan a la capa translúcida para revelar la zona central.
        const double Y=E.YawCam*Pi/180.,Z=E.PitchCam*Pi/180.;
        const V Frente(-FMath::Cos(Y)*FMath::Cos(Z),-FMath::Sin(Y)*FMath::Cos(Z),FMath::Sin(Z));
        const V Centro(0.,0.,Superior?3.72:-2.14);
        const double Limite=Superior?5.-5.87*Apertura:4.18-4.60*Apertura;
        Indices Opaco,Traslucido;
        Opaco.Reserve(Tri.Num());Traslucido.Reserve(Tri.Num());
        for(int32 I=0;I<Tri.Num();I+=3)
        {
            const int32 J=Tri[I],K=Tri[I+1],L=Tri[I+2];
            const V C=(P[J]+P[K]+P[L])/3.;
            Indices& D=V::DotProduct(C-Centro,Frente)>Limite?Traslucido:Opaco;
            D.Add(J);D.Add(K);D.Add(L);
        }
        if(Opaco.Num())E.Malla(P,Opaco,Color);
        if(Traslucido.Num())
        {
            E.Capa=1;E.Malla(P,Traslucido,Color);E.Capa=0;
        }
    }
    static void Complejo(FAstraDibujo& E,const TArray<FParte>& Sub,const FCiclo& F,double P)
    {
        const double Ventana=Paso(P,3.96,4.43)*(1.-Paso(P,6.43,6.94));
        const double Canales=Paso(P,2.43,2.96)*(1.-Paso(P,3.92,4.25));
        Ruta Q;
        for(int32 J=0;J<Sub.Num();++J)
        {
            if(J==7)continue; // IF1, cadena K de 8H9S
            const FParte& Parte=Sub[J];
            uint32 Color=Parte.Color;
            const bool AnilloC=J>=9&&J<=16;
            const bool Central=J==6||J==17||J==18; // gamma, delta, épsilon
            if(J<6)
            {
                const Ruta& A=Parte.Pos[F.Tramo];
                const Ruta& B=Parte.Pos[(F.Tramo+1)%4];
                Q.Reset();Q.Reserve(A.Num());
                for(int32 I=0;I<A.Num();++I)Q.Add(Mezcla(A[I],B[I],F.U));
                Recorte(E,Q,Parte.Caras,Color,Ventana,false);
            }
            else if(AnilloC||Central)
            {
                if(J==9)Color=0xA4FFDB;
                if(J==6)Color=0xFFB43D;
                const FPostura& G=Central?F.Vastago:F.Aro;
                Q.Reset();Q.Reserve(Parte.Pos[0].Num());
                for(const V& X:Parte.Pos[0])Q.Add(G.Aplicar(X));
                E.Malla(Q,Parte.Caras,Color);
            }
            else
            {
                if(J==19)Color=0xD37565; // a, adyacente al anillo c
                if(J==8)Color=0xB68468;  // OSCP
                Recorte(E,Parte.Pos[0],Parte.Caras,Color,J>=19?Canales:0.,true);
            }
        }
    }
    static void Lipido(FAstraDibujo& E,V C,double Altura,double A)
    {
        // Dos caras hidrófilas y una zona hidrófoba en el espesor de la bicapa.
        const V Des(.05*FMath::Cos(A),.048*FMath::Sin(A),0.);
        const V Superior=C+V(0.,0.,Altura)+Des,Inferior=C-V(0.,0.,Altura)-Des;
        E.Bola(Superior,V(.276,.271,.197),0x528495,FRotator::ZeroRotator,6);
        E.Bola(Inferior,V(.27,.268,.195),0x42667C,FRotator::ZeroRotator,6);
        for(int32 I:{-1,1})
        {
            const V L(.124*I,.032*I,0.);
            const V Dentro=C+L+V(.061*I,.116*FMath::Cos(A),0.);
            E.Tubo({Superior+L,Dentro+V(0.,.0,.043)},.106,0x35505D,4);
            E.Tubo({Inferior+L,Dentro-V(.012,.01,.043)},.106,0x314B61,4);
        }
    }
    static double AlturaBicapa(double X,double Y){return 3.74+.0098*X*X+.034*X-.014*Y*Y;}
    static void Membrana(FAstraDibujo& E)
    {
        // Perspectiva de sección abierta hacia el observador. No se asignan
        // composiciones lipídicas, espesores ni límites moleculares de un paciente.
        for(int32 I=-14;I<=12;++I)for(int32 J=-5;J<=1;++J)
        {
            const double X=I*.743+((J+6)%2)*.365,Y=J*.677;
            if(X>-1.80&&X<4.41&&Y>-.21)continue;
            if((X*X+Y*Y)<2.66)continue;
            if((X-2.21)*(X-2.21)+Y*Y<2.11)continue;
            if((X+5.10)*(X+5.10)+Y*Y<1.43||(X+8.01)*(X+8.01)+Y*Y<1.10)continue;
            const double A=.76*I+J*.81;
            Lipido(E,V(X,Y,AlturaBicapa(X,Y)),.91+.05*FMath::Sin(A),A);
        }
    }
    static void Gradiente(FAstraDibujo& E,double P)
    {
        const double D=1.-Paso(P,2.30,3.21)*.65+.30*Paso(P,6.51,7.15);
        for(int32 J=0;J<20;++J)
        {
            const double X=-9.39+18.45*Fase(J*.373+.0052*E.T);
            if(X>-1.62&&X<1.98)continue;
            const double Y=-1.87+.79*FMath::Sin(.59*E.T+1.78*J);
            const double Z=AlturaBicapa(X,Y)+1.48+.82*Fase(J*.151)+.16*FMath::Cos(J*2.+.7*E.T);
            E.Bola(V(X,Y,Z),V(.115*D),Proton,FRotator::ZeroRotator,7);
        }
        for(int32 J=0;J<3;++J)
            E.Bola(V(-6.9+J*5.35,-1.82,1.83+.31*FMath::Cos(J+E.T*.25)),V(.089*D),Proton,FRotator::ZeroRotator,7);
    }
    static V Curva(V A,V B,V C,double U)
    {
        return Mezcla(Mezcla(A,B,U),Mezcla(B,C,U),U);
    }
    static void Protones(FAstraDibujo& E,const FCiclo& F,double P)
    {
        const double Visibilidad=Paso(P,2.32,2.77)*(1.-.46*Paso(P,4.32,4.8));
        if(Visibilidad<.01)return;
        const V E1(1.63,.86,5.90),E2(1.76,.82,4.15);
        const V S1(1.29,-.83,3.02),S2(.99,-.91,1.86);
        // Cada marcador sigue una c. El átomo de referencia de Glu58 se
        // proyecta hacia fuera para que el dibujo se lea sobre la superficie.
        const V Centro=F.Aro.Aplicar(V(0.,0.,3.81));
        for(int32 J=0;J<8;++J)
        {
            const double* Q=Glutamatos[J];
            const V Ref=F.Aro.Aplicar(V(Q[0],Q[1],Q[2]));
            const V Radial=V(Ref.X-Centro.X,Ref.Y-Centro.Y,0.).GetSafeNormal();
            const double T=FMath::Atan2(Radial.Y,Radial.X);
            V Pos=Centro+Radial*1.37;
            Pos.Z=Ref.Z;
            double R=.127*Visibilidad;
            // Semicanales separados. Un marcador sale del lado de la matriz
            // antes de representar la unión del siguiente protón en el lado opuesto.
            if(T>-.52&&T<0.)
            {
                const double U=1.+T/.52;
                Pos=Curva(Pos,S1,S2,U);
                R*=1.-Paso(U,.75,1.);
            }
            else if(T>=0.&&T<.52)
            {
                const double U=T/.52;
                Pos=Curva(E1,E2,Pos,U);
                R*=Paso(U,0.,.25);
            }
            E.Bola(Pos,V(R),Proton,FRotator::ZeroRotator,9);
        }
        const double Ventana=Paso(P,2.36,2.91)*(1.-Paso(P,3.82,4.16));
        if(Ventana<=.01)return;
        for(int32 J=0;J<=7;++J)
        {
            const double T=J/7.;
            E.Bola(Curva(E1,E2,V(1.17,.66,3.78),T),V(.041*Ventana),0xEE9658,FRotator::ZeroRotator,6);
            E.Bola(Curva(V(1.17,-.66,3.78),S1,S2,T),V(.041*Ventana),0xEE9658,FRotator::ZeroRotator,6);
        }
    }
    static V Marca(const FCiclo& F){return F.Aro.Aplicar(V(.44,-1.02,5.78));}
    static void ReferenciaGiro(FAstraDibujo& E,const FCiclo& F,double P)
    {
        const double Muestra=Paso(P,6.16,6.36)*(1.-Paso(P,6.83,7.12));
        const double Velo=Paso(P,2.44,2.76)*(1.-Paso(P,4.38,4.83))+.75*Muestra;
        const double Giro=Paso(P,3.78,4.18)*(1.-Paso(P,4.91,5.11))+.85*Muestra;
        if(Giro>.01)
        {
            // Una marca independiente en el costado de delta gira con el eje.
            E.Bola(F.Vastago.Aplicar(V(-.33,1.66,1.68)),V(.159*Giro),Claro,FRotator::ZeroRotator,10);
            Ruta Rastro;
            for(int32 J=0;J<=16;++J)
            {
                const double T=1.77+(J-16)*.069;
                Rastro.Add(F.Vastago.Aplicar(V(1.91*FMath::Cos(T),1.91*FMath::Sin(T),1.68)));
            }
            E.Tubo(Rastro,.037*Giro,Oro,6);
        }
        if(Velo<.01)return;
        // La flecha y la marca pertenecen al visor, no a la proteína.
        const V C=F.Aro.Aplicar(V(0.,0.,5.80)),M=Marca(F);
        const V R=(M-C).GetSafeNormal();
        const V S=F.Aro.Aplicar(V(1.02,.44,5.78))-C;
        Ruta Arco;
        for(int32 J=0;J<=24;++J)
        {
            const double T=(J-24)*.062;
            Arco.Add(C+(R*FMath::Cos(T)+S.GetSafeNormal()*FMath::Sin(T))*1.54);
        }
        E.Tubo(Arco,.034*Velo,Turquesa,7);
        const V Punta=Arco.Last()+S.GetSafeNormal()*.20;
        E.Tubo({Arco.Last()+R*.12,Punta,Arco.Last()-R*.12},.043*Velo,Turquesa,7);
        E.Bola(M,V(.116*Velo),Claro,FRotator::ZeroRotator,9);
    }
    static void Nucleotido(FAstraDibujo& E,V Pos,V Tangente,double S,int32 Cantidad)
    {
        if(S<.001)return;
        const V PasoX=Tangente.GetSafeNormal()*S;
        E.Bola(Pos-PasoX*.37,V(.19,.17,.157)*S,0x81CDE4,FRotator::ZeroRotator,8);
        E.Tubo({Pos-PasoX*.36,Pos+PasoX*(.22*Cantidad-.32)},.056*S,0xEADBB5,6);
        for(int32 J=0;J<Cantidad;++J)
            E.Bola(Pos+PasoX*(J*.22-.127),V(.113*S),J==2?Claro:Fosfato,FRotator::ZeroRotator,7);
    }
    static double FaseSitio(const FCiclo& F,int32 J){return Fase(F.Vueltas-J/3.);}
    static V Boca(int32 J)
    {
        // Marcadores exteriores de las tres interfaces beta/alfa, no sitios atómicos.
        const V Direccion[]={V(-.99,.14,0.),V(.34,-.94,0.),V(.65,.76,0.)};
        return Direccion[J].GetSafeNormal();
    }
    static void Catalisis(FAstraDibujo& E,const FCiclo& F,double P)
    {
        const double Anima=Paso(P,4.30,4.99)*(1.-.65*Paso(P,7.,7.44));
        if(Anima<.01)return;
        for(int32 J=0;J<3;++J)
        {
            const double T=FaseSitio(F,J);
            const V H=Boca(J),Normal(-H.Y,H.X,0.);
            const V Sitio=H*2.84+V(0.,0.,-1.83);
            const V Entrada=H*4.14+V(0.,0.,-2.96);
            const V Salida=H*4.48+V(0.,0.,-3.65);
            const double Fija=Paso(T,.015,.276),Libera=Paso(T,.701,.962);
            const V Centro=Mezcla(Mezcla(Entrada,Sitio,Fija),Salida,Libera);
            const double Tamano=Anima*Paso(T,.0,.077)*(1.-Paso(T,.922,1.));
            Nucleotido(E,Centro,Normal,1.20*Tamano,T<.555?2:3);
            if(T<.555)
            {
                const V PiLibre=Entrada+Normal*.48+V(0.,0.,.71);
                E.Bola(Mezcla(PiLibre,Sitio+Normal*.376,Paso(T,.14,.555)),V(.139*Tamano),Claro,FRotator::ZeroRotator,7);
            }
        }
    }
    static void Portador(FAstraDibujo& E,double X,double P,bool Intercambio)
    {
        // Transportadores esquemáticos distintos de la ATP sintasa.
        const V C(X,0.,AlturaBicapa(X,0.));
        const double R=Intercambio?.75:.64;
        const uint32 Color=Intercambio?0x547AB8:0x8676B0;
        for(int32 J=0;J<6;++J)
        {
            const double Ang=J*(Pi/3.)+.155;
            Ruta Helice;
            for(int32 K=0;K<=12;++K)
            {
                const double U=K/12.,A=Ang+.72*(U-.5);
                const double Radio=R*(1.-.28*FMath::Sin(Pi*U))+.035*FMath::Cos(U*18.+J);
                Helice.Add(C+V(Radio*FMath::Cos(A),Radio*FMath::Sin(A),-1.26+2.52*U));
            }
            E.Capa=P>6.78&&FMath::Sin(Ang)>.05?1:0;
            E.Tubo(Helice,.192,Color,8);
        }
        E.Capa=0;
        if(P<6.75)return;
        const double U=Fase(E.T*.194+(Intercambio?0.:.371)),T=Paso(U,0.,1.);
        const double K=Paso(P,6.76,7.08)*Paso(U,0.,.08)*(1.-Paso(U,.92,1.));
        if(Intercambio)
        {
            // Un evento de exportación alterna con un evento de importación.
            const double L=Fase(E.T*.097);
            const V Pos=C+V(.0,.03,(L<.5?1.:-1.)*(5.15*T-2.575));
            Nucleotido(E,Pos,V(.85,.0,.42),1.09*K,L<.5?3:2);
        }
        else E.Bola(C+V(.0,.07,2.47-4.94*T),V(.165*K),Fosfato,FRotator::ZeroRotator,8);
    }
    static void Lectura(FAstraDibujo& E,const FCiclo& F,double P)
    {
        if(P<2.48)
        {
            E.Rotulo(V(-3.4,-1.,5.5),TEXT("Más protones · H⁺"),-1,4.8,Proton);
            E.Rotulo(V(-3.05,0.,3.61),TEXT("Membrana interna"),-1,1.87,Azul);
            E.Rotulo(V(2.82,.48,.56),TEXT("ATP sintasa"),1,1.31,Oro);
            E.Rotulo(V(2.37,.61,-3.14),TEXT("Hacia la matriz"),1,-3.68,Lavanda);
            E.Dato(TEXT("Base geométrica"),TEXT("PDB 8H9S · sin IF1"),Azul);
            E.Dato(TEXT("Fuerza protón-motriz"),TEXT("Concentración y voltaje"),Proton);
        }
        else if(P<4.08)
        {
            E.Rotulo(V(1.60,.85,5.27),TEXT("Entran protones"),1,4.42,Proton);
            E.Rotulo(V(1.00,-.84,2.42),TEXT("Salida a la matriz"),1,-3.75,Proton);
            E.Rotulo(F.Aro.Aplicar(V(.0,.0,4.42))+V(-.86,.13,.0),TEXT("Anillo de ocho piezas"),-1,2.76,Turquesa);
            E.Rotulo(V(1.59,.18,3.67),TEXT("Subunidad a · fija"),-1,-2.49,Cobre);
        }
        else if(P<5.11)
        {
            E.Rotulo(F.Aro.Aplicar(V(.0,.0,3.79))+V(-.62,.47,.0),TEXT("Anillo en rotación"),-1,4.38,Turquesa);
            E.Rotulo(F.Vastago.Aplicar(V(-.33,1.66,1.68)),TEXT("Eje central"),-1,-.64,Oro);
            E.Rotulo(V(3.2,-.15,.58),TEXT("Soporte lateral"),1,1.58,Cobre);
            if(P>=4.35)E.Rotulo(V(1.65,.26,-2.33),TEXT("Cabeza catalítica"),1,-3.46,Lavanda);
        }
        else if(P<6.14)
        {
            constexpr int32 Lado[]={-1,1,1};constexpr double Altura[]={-.75,3.44,-3.62};
            for(int32 J=0;J<3;++J)
            {
                const double T=FaseSitio(F,J);
                const TCHAR* Estado=T<1./3.?TEXT("Admite ADP y fosfato"):T<2./3.?TEXT("Se forma ATP"):TEXT("Libera ATP");
                E.Rotulo(Boca(J)*2.83+V(0.,0.,-1.83),Estado,Lado[J],Altura[J],T<1./3.?Azul:T<2./3.?Fosfato:Turquesa);
            }
            E.Rotulo(F.Vastago.Aplicar(V(.08,.18,-1.43)),TEXT("Giro del eje"),-1,3.81,Oro);
        }
        else if(P<6.99)
        {
            E.Rotulo(F.Aro.Aplicar(V(.0,.0,3.74))+V(-.89,.09,.0),TEXT("Anillo c"),-1,4.05,Turquesa);
            E.Rotulo(F.Vastago.Aplicar(V(.19,.21,.85)),TEXT("Una vuelta"),-1,.54,Oro);
            E.Rotulo(V(3.08,.2,.41),TEXT("El soporte no gira"),1,2.65,Cobre);
            E.Rotulo(V(1.79,.71,-2.04),TEXT("Tres sitios catalíticos"),1,-3.86,Lavanda);
        }
        else if(P<8.12)
        {
            E.Rotulo(V(-8.01,.13,4.05),TEXT("Entrada de fosfato"),-1,4.04,Lavanda);
            E.Rotulo(V(-5.10,.18,3.83),TEXT("Intercambio ATP / ADP"),-1,-1.63,Azul);
            E.Rotulo(V(.43,.42,3.47),TEXT("ATP sintasa"),1,3.01,Turquesa);
            E.Rotulo(V(-.7,.64,-1.67),TEXT("Matriz mitocondrial"),1,-3.62,Oro);
        }
        else
        {
            E.Rotulo(V(-5.10,.21,3.83),TEXT("ATP hacia el exterior"),-1,4.37,Azul);
            E.Rotulo(V(-5.10,-.05,2.53),TEXT("ADP hacia la matriz"),-1,.44,Lavanda);
            E.Rotulo(V(1.65,.29,-2.48),TEXT("Síntesis de ATP"),1,-3.71,Fosfato);
        }
        if(P<2.48)return;
        static const TCHAR* const Codigo[]={TEXT("8H9S"),TEXT("8H9T"),TEXT("8H9V"),TEXT("8H9U"),TEXT("8H9S")};
        const FString Par=FString(Codigo[F.Tramo])+TEXT(" · ")+Codigo[F.Tramo+1];
        E.Dato(TEXT("Referencias PDB"),Par,Azul);
        E.Dato(TEXT("Giro ilustrativo"),TEXT("Lento · sin IF1"),Turquesa);
        if(P>=8.0)
        {
            const double Relativo=100.*FMath::Clamp(E.Flujo.FraccionATP,0.,1.);
            E.Dato(TEXT("ATP aeróbico muscular"),FString::Printf(TEXT("%.0f %% de demanda"),Relativo),Oro);
        }
        else if(P>=6.99)E.Dato(TEXT("Transportadores"),TEXT("Esquemas de intercambio"),Oro);
        else if(P>=5.)E.Dato(TEXT("Por vuelta"),TEXT("3 ATP"),Oro);
        else E.Dato(TEXT("Rotor"),TEXT("Anillo c y eje central"),Oro);
    }
    static void Dibujar(FAstraDibujo& E)
    {
        // La única caché compartida contiene geometría inmutable. El tiempo y los
        // indicadores clínicos pertenecen a cada instancia de FAstraAtlas.
        static const TArray<FParte> Subunidades=LeerComplejo();
        if(Subunidades.Num()!=28)
        {
            AstraKrebs(E);
            E.Valores.Reset();
            E.Dato(TEXT("Vista de reserva"),TEXT("Esquema sin coordenadas"),Proton);
            return;
        }
        const int32 Capa=E.Capa;
        const double P=FMath::Clamp(double(E.Frase)+E.Fase,0.,9.);
        const FCiclo F(P);
        E.Capa=0;
        Camara(E,P);
        Membrana(E);
        Portador(E,-5.10,P,true);
        Portador(E,-8.01,P,false);
        Gradiente(E,P);
        Complejo(E,Subunidades,F,P);
        Protones(E,F,P);
        ReferenciaGiro(E,F,P);
        Catalisis(E,F,P);
        Lectura(E,F,P);
        E.Capa=Capa;
    }
}

void AstraRotacion(FAstraAtlas& A)
{
    AstraRotorHumano::Dibujar(A.E);
}

