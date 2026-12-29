#include "AstraFocosAtlas.h"
#include "AstraVolumen.h"
#include "Containers/StringConv.h"
#include "Misc/FileHelper.h"
#include <cmath>
#include <cstring>

namespace AstraFocosAtlas
{
namespace Interno
{
struct FLector
{
    const uint8* P;
    int64 Restante;
    bool Bien=true;

    const uint8* Bloque(int64 N)
    {
        if (!Bien || N<0 || Restante<N)
        {
            Bien=false;
            return nullptr;
        }
        const uint8* Q=P;
        P+=N;
        Restante-=N;
        return Q;
    }
    template<typename T> T Dato()
    {
        T X{};
        if (const uint8* Q=Bloque(sizeof(T))) std::memcpy(&X,Q,sizeof(T));
        return X;
    }
    int32 Cuenta(int32 Maximo)
    {
        const int32 N=Dato<int32>();
        if (N<0 || N>Maximo) { Bien=false;return 0; }
        return N;
    }
    FVector Vector()
    {
        const double X=Dato<double>(),Y=Dato<double>(),Z=Dato<double>();
        if (!std::isfinite(X+Y+Z) || std::abs(X)+std::abs(Y)+std::abs(Z)>10000.) Bien=false;
        return FVector(X,Y,Z);
    }
    FVector Corto()
    {
        const float X=Dato<float>(),Y=Dato<float>(),Z=Dato<float>();
        if (!std::isfinite(X+Y+Z) || std::abs(X)+std::abs(Y)+std::abs(Z)>10000.f) Bien=false;
        return FVector(X,Y,Z);
    }
    FString Nombre()
    {
        const int32 N=Cuenta(256);
        const uint8* Texto=Bloque(N);
        if (!Texto || N<1) { Bien=false; return {}; }
        const FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Texto),N);
        return FString(Conv.Length(),Conv.Get());
    }
};
static uint32 Control(const uint8* P,int32 N)
{
    // Adler-32, también en la cabecera y en cada bloque de mallas.
    uint32 A=1,B=0;
    while (N>0)
    {
        int32 L=N>5552?5552:N;
        N-=L;
        while (L-->0) { A+=*P++;B+=A; }
        A%=65521u;
        B%=65521u;
    }
    return (B<<16)|A;
}
struct FRotulo
{
    FVector P;
    int32 Lado;
    double Altura;
    uint32 Color;
    FString Nombre;
};
struct FZona
{
    FString Nombre;
    FVector Centro[2];
    double Giro,Elevacion,Alto[2];
    TArray<FRotulo> Marcas[2];
    int32 Inicio,Tam;
    uint32 Sello;
    bool Leer(FLector& R)
    {
        Nombre=R.Nombre();
        Centro[0]=R.Vector();Centro[1]=R.Vector();
        Giro=R.Dato<double>();Elevacion=R.Dato<double>();
        Alto[0]=R.Dato<double>();Alto[1]=R.Dato<double>();
        if (!R.Bien || !(std::abs(Giro)<=360. && std::abs(Elevacion)<=89.
            && Alto[0]>.1 && Alto[0]<350. && Alto[1]>.1 && Alto[1]<=Alto[0])) return false;
        for (auto& Plano:Marcas)
        {
            const int32 N=R.Cuenta(4);
            if (N<1) return false;
            for (int32 J=0;J<N;++J)
            {
                FRotulo T;
                T.P=R.Vector();
                T.Lado=R.Dato<int32>();T.Altura=R.Dato<float>();T.Color=R.Dato<uint32>();
                T.Nombre=R.Nombre();
                if (!R.Bien || (T.Lado!=-1 && T.Lado!=1) || !(std::abs(T.Altura)<=4.)) return false;
                Plano.Add(MoveTemp(T));
            }
        }
        Inicio=R.Cuenta(128*1024*1024);Tam=R.Cuenta(12*1024*1024);Sello=R.Dato<uint32>();
        return R.Bien && Tam>16;
    }
};
struct FAfin
{
    FVector X,Y,Z,O;
    FVector Punto(const FVector& P) const { return O+X*P.X+Y*P.Y+Z*P.Z; }
    FVector Normal(const FVector& N) const { return (X*N.X+Y*N.Y+Z*N.Z).GetSafeNormal(1.e-28); }
};
struct FVerticeCorto
{
    float X,Y,Z;
    int16 NX,NY,NZ;
    uint8 R,G,B,A;
    uint16 Relleno;
};
static_assert(sizeof(FVerticeCorto)==24,"El formato de focos requiere 24 bytes");
struct FGrupo
{
    TArray<FVector> V,Normales;
    TArray<FColor> Color;
    TArray<int32> I;
    TArray<FAfin> Claves;
    double Periodo,Fase;
    int32 Capa;
    bool Leer(FLector& R,int32& Vertices,int32& Caras)
    {
        const int32 NV=R.Cuenta(120000),NF=R.Cuenta(100000),N=R.Cuenta(256);
        Capa=R.Cuenta(1);
        Periodo=R.Dato<float>();Fase=R.Dato<float>();
        Vertices+=NV;Caras+=NF;
        if (!R.Bien || NV<3 || NF<1 || Vertices>145000 || Caras>100000
            || (N && !(Periodo>.02 && Periodo<300.)) || !(std::abs(Fase)<1000.)) return false;
        Claves.Reserve(N);
        for (int32 B=0;B<N;++B)
        {
            FAfin K;
            K.X=R.Corto();K.Y=R.Corto();K.Z=R.Corto();K.O=R.Corto();
            if (!R.Bien) return false;
            Claves.Add(K);
        }
        const uint8* Filas=R.Bloque(int64(NV)*sizeof(FVerticeCorto));
        const uint8* Indices=R.Bloque(int64(NF)*3*sizeof(int32));
        if (!R.Bien || !Filas || !Indices) return false;
        V.Reserve(NV);Normales.Reserve(NV);Color.Reserve(NV);
        for (int32 J=0;J<NV;++J)
        {
            FVerticeCorto U;
            std::memcpy(&U,Filas+J*sizeof(FVerticeCorto),sizeof(FVerticeCorto));
            if (!(std::abs(U.X)+std::abs(U.Y)+std::abs(U.Z)<10000.f)) return false;
            V.Add(FVector(U.X,U.Y,U.Z));
            Normales.Add(FVector(U.NX,U.NY,U.NZ)*(1./32767.));
            Color.Add(FColor(U.R,U.G,U.B,U.A));
        }
        I.SetNumUninitialized(NF*3);
        std::memcpy(I.GetData(),Indices,int64(NF)*3*sizeof(int32));
        for (int32 J:I) if (J<0 || J>=NV) return false;
        return true;
    }
    void Dibujar(FAstraPiel& P,double Tiempo) const
    {
        const int32 Base=P.V.Num();
        P.C.Append(Color);
        const int32 N=Claves.Num();
        if (!N)
        {
            P.V.Append(V);
            P.N.Append(Normales);
        }
        else
        {
            const double T=Tiempo/Periodo+Fase;
            const double K=(T-std::floor(T))*N;
            const int32 A=int32(K)%N,B=(A+1)%N;
            const double U=K-std::floor(K);
            const FAfin& M=Claves[A];const FAfin& Q=Claves[B];
            const FAfin Puntos{M.X+(Q.X-M.X)*U,M.Y+(Q.Y-M.Y)*U,M.Z+(Q.Z-M.Z)*U,M.O+(Q.O-M.O)*U};
            // Matriz de cofactores para mantener las normales incluso al variar el calibre.
            const FAfin Norm{Puntos.Y^Puntos.Z,Puntos.Z^Puntos.X,Puntos.X^Puntos.Y,FVector::ZeroVector};
            for (int32 J=0;J<V.Num();++J)
            {
                P.V.Add(Puntos.Punto(V[J]));
                P.N.Add(Norm.Normal(Normales[J]));
            }
        }
        if (!Base) P.I.Append(I);
        else for (int32 Ind:I) P.I.Add(Base+Ind);
    }
};
// INICIO CONTORNO VENTRICULAR
// Datos derivados de BodyParts3D, © The Database Center for Life Science, CC BY 4.0.
// Generado por limite.py. Usa el mismo recorte del detalle, con 1945/15499 como semilla.
// La malla se conserva entera. Sólo el color de la marca tiene un sesgo de 0.10 mm para evitar parpadeo.
struct FPuntoVentricular { FVector P,N; };
static void DelimitarMiocardio(FAstraDibujo& E,double Nivel)
{
    if (Nivel<1.60 || Nivel>=2.70) return;
    static const FPuntoVentricular M[]={
    {{6.7091086731,6.4798089997,42.9819393667},{0.5337405727,0.8139211271,0.2294632868}},
    {{6.6639612841,6.4837284405,43.0666211525},{0.5052989655,0.8304084383,0.2347227752}},
    {{6.6495473711,6.4746821010,43.1314717267},{0.5012617774,0.8304887080,0.2429508931}},
    {{6.7101470815,6.4795061131,42.9807728602},{0.5344916311,0.8134248604,0.2294748197}},
    {{6.6437314017,6.4711333200,43.1559011569},{0.4982615525,0.8315131384,0.2456040024}},
    {{6.6459466884,6.4476845316,43.2266951070},{0.5012207976,0.8266838269,0.2556786312}},
    {{6.8394131958,6.3180357218,43.2140558958},{0.6138688375,0.7397906243,0.2754539571}},
    {{6.7635888344,6.4622828439,42.9172408807},{0.5647089003,0.7934928754,0.2268764305}},
    {{6.6729603745,6.3993694231,43.3273998207},{0.4877345325,0.8248662965,0.2858506931}},
    {{6.6772460938,6.3980154693,43.3238059282},{0.4876450751,0.8258505126,0.2831487446}},
    {{6.6713364483,6.4008722427,43.3239900044},{0.4843078173,0.8276500246,0.2836218872}},
    {{6.6680392662,6.4081326584,43.3107669113},{0.4865413945,0.8279745065,0.2788112048}},
    {{6.6468835583,6.4415658037,43.2456082278},{0.4955688569,0.8286241091,0.2603720296}},
    {{6.6718096251,6.3957405595,43.3320088453},{0.5063670508,0.8084251279,0.3000686961}},
    {{6.6716939749,6.3902004125,43.3371958929},{0.5317552529,0.7846697012,0.3186374287}},
    {{6.8001676749,6.2285064794,43.5034167791},{0.6079952089,0.7181189042,0.3385957257}},
    {{6.8060355168,6.2196083013,43.5090529670},{0.6125978315,0.7146965649,0.3375392081}},
    {{6.8239688873,6.2166061252,43.4909284115},{0.6225105612,0.7091892462,0.3309550034}},
    {{6.8138459400,6.2128294250,43.5143133286},{0.6177033594,0.7102174567,0.3376887975}},
    {{6.7819757660,6.4542733860,42.8966853973},{0.5859973893,0.7825290804,0.2103694321}},
    {{6.8694442511,6.3685975969,42.9621249437},{0.6674523873,0.7224190152,0.1806047538}},
    {{6.8264388261,6.4280297499,42.8515995619},{0.6541431143,0.7378018020,0.1665691659}},
    {{6.7734924435,6.4585257779,42.9042581822},{0.5764119683,0.7877026959,0.2174251724}},
    {{6.9526731968,6.2408145517,43.1267529726},{0.7167132036,0.6615814095,0.2205271464}},
    {{6.7096947171,6.3324458588,43.4110225788},{0.5574097360,0.7622338245,0.3290805113}},
    {{6.7562077096,6.2767980941,43.4644245731},{0.5856942457,0.7384414810,0.3341652731}},
    {{6.7709271832,6.2589276920,43.4814913883},{0.5929054648,0.7314249444,0.3368689071}},
    {{6.8417909620,6.1731747498,43.5399504019},{0.6318897278,0.6971288562,0.3387133447}},
    {{6.8460402820,6.1679422013,43.5424128012},{0.6340141257,0.6952788215,0.3385460808}},
    {{7.0132092190,6.2866341463,42.7218178869},{0.6976696524,0.7042715809,0.1313719775}},
    {{7.0128084429,6.2870097534,42.7219831189},{0.6975491800,0.7043994752,0.1313260099}},
    {{6.9919416490,6.3053742181,42.7346747744},{0.6915743379,0.7104336908,0.1304181969}},
    {{7.1320019662,6.1396911740,42.7950024605},{0.7399969219,0.6455292209,0.1889353872}},
    {{6.9234101044,6.3585237824,42.7710238200},{0.6760459386,0.7227644575,0.1434344030}},
    {{6.8434857222,6.4167471891,42.8326488104},{0.6579318515,0.7355078553,0.1617215931}},
    {{7.0727974176,6.0116015375,43.3736950159},{0.7335580311,0.6310176612,0.2524070645}},
    {{6.9162987519,6.0758351575,43.5847735021},{0.6636987989,0.6696141618,0.3333478344}},
    {{6.9863187225,5.9928101360,43.6100210132},{0.6914677930,0.6458446482,0.3236618323}},
    {{7.0972524963,6.1988257022,42.6819587334},{0.7416385802,0.6598549350,0.1206800774}},
    {{7.1395591848,6.1531859728,42.6700511974},{0.7616179725,0.6368710997,0.1197216203}},
    {{7.1645980048,6.1196046237,42.6600851437},{0.7846116890,0.6125238127,0.0959118155}},
    {{7.2178050876,5.9938281775,42.9197221994},{0.8022796082,0.5663150070,0.1887716690}},
    {{7.1448720992,5.8556262404,43.5058951378},{0.7921142114,0.5411473603,0.2823377597}},
    {{7.3267742991,5.8041453362,42.9920583963},{0.8434353076,0.4966021001,0.2049469103}},
    {{7.0013615154,5.9746290494,43.6155055787},{0.6977245048,0.6401057932,0.3216288061}},
    {{7.0098272741,5.9651435825,43.6169707330},{0.7012713496,0.6369785323,0.3201200456}},
    {{7.0161456572,5.9567672472,43.6181594617},{0.7061874162,0.6314974667,0.3201722704}},
    {{7.0759804993,5.8730984670,43.6297356975},{0.7557962000,0.5711010233,0.3203368934}},
    {{7.0812601348,5.8645604628,43.6308419715},{0.7588847289,0.5674622313,0.3195005232}},
    {{7.1367319352,5.7827847518,43.6307908326},{0.7900189764,0.5300737589,0.3080451705}},
    {{7.1577290283,5.7499191546,43.6307331882},{0.7956180694,0.5174738776,0.3149804338}},
    {{7.2233851268,5.6558545328,43.6178540632},{0.8120454150,0.4790228626,0.3333456781}},
    {{7.2692863643,5.6880068034,43.4659838676},{0.8243221081,0.4710412047,0.3140274598}},
    {{7.2854127236,5.9683372175,42.6421315605},{0.8285855750,0.5505595062,0.1016374683}},
    {{7.2665894755,5.9938800787,42.6418211319},{0.8220732537,0.5606452187,0.0993604764}},
    {{7.2455478037,6.0220662558,42.6456435863},{0.8146695717,0.5715764037,0.0980505155}},
    {{7.2804413736,5.9723779559,42.6727801561},{0.8269767605,0.5513178602,0.1102635691}},
    {{7.4323125184,5.7116020471,42.6977247000},{0.8666523467,0.4805981093,0.1339371765}},
    {{7.1816684809,6.0996007833,42.6545748342},{0.7911113511,0.6041645618,0.0955406321}},
    {{7.3542319238,5.5948507041,43.3537393808},{0.8510271106,0.4727928227,0.2285165285}},
    {{7.2350222623,5.6379709921,43.6154375562},{0.8166656200,0.4727273231,0.3310379784}},
    {{7.2958097575,5.5528771233,43.5912795063},{0.8394908393,0.4407322164,0.3178210883}},
    {{7.3086919521,5.5301074787,43.5851976314},{0.8480012685,0.4289457013,0.3112867392}},
    {{7.3730129027,5.4256779171,43.5403701779},{0.8876190867,0.3690100895,0.2756155126}},
    {{7.3930232108,5.3962869729,43.5215874493},{0.8988727208,0.3500963266,0.2635533988}},
    {{7.4160099030,5.3922973573,43.4535145760},{0.9119169977,0.3301768399,0.2437019568}},
    {{7.4079432326,5.7595891093,42.6507264822},{0.8612901879,0.4943701704,0.1173769432}},
    {{7.3393662826,5.8774194284,42.6389186117},{0.8435022562,0.5264553576,0.1065302780}},
    {{7.4193403712,5.7395936735,42.6555770537},{0.8640862044,0.4888242645,0.1200244552}},
    {{7.4459281856,5.6921101571,42.6668643110},{0.8699340732,0.4774856936,0.1233779590}},
    {{7.4517137399,5.6784368330,42.6692071096},{0.8786127781,0.4606260014,0.1259494860}},
    {{7.5279053955,5.5075257869,42.7252216962},{0.9070471885,0.3946623725,0.1466526834}},
    {{7.5190214360,5.5284795731,42.7144535087},{0.9043671653,0.4020994927,0.1429546371}},
    {{7.4684384213,5.6422301021,42.6760922006},{0.8857641361,0.4458878558,0.1288639408}},
    {{7.5292699039,5.5023074150,42.7351385355},{0.9067212828,0.3942266356,0.1498061251}},
    {{7.4752137065,5.4505199194,43.1392252445},{0.8964159046,0.4010281929,0.1887191417}},
    {{7.5713135302,5.3199790418,42.8847998381},{0.9412705705,0.2902250826,0.1725662613}},
    {{7.4690143677,5.2584676131,43.4219799165},{0.9201710198,0.3148234283,0.2327477248}},
    {{7.4757562323,5.2457992221,43.4114840405},{0.9212975791,0.3129399469,0.2308232232}},
    {{7.5161048278,5.1816035606,43.3313587802},{0.9281392803,0.3018180018,0.2178608964}},
    {{7.5497875038,5.1413601626,43.2445923653},{0.9338934690,0.2926879857,0.2053697438}},
    {{7.5754425230,5.1269135383,43.1543686294},{0.9384272791,0.2859597407,0.1938588884}},
    {{7.5851076799,5.1339331122,43.1018169893},{0.9403263314,0.2836214496,0.1880033612}},
    {{7.4237864749,5.3408032088,43.4883519004},{0.9114573460,0.3304355401,0.2450670527}},
    {{7.4291284228,5.3298570547,43.4820254657},{0.9124435494,0.3286963978,0.2437323268}},
    {{7.5315855183,5.4981724272,42.7298240774},{0.9081430415,0.3913609622,0.1487037774}},
    {{7.5550194606,5.4182573394,42.7634149720},{0.9263900759,0.3441453984,0.1528573584}},
    {{7.5788636327,5.3270132763,42.8203843826},{0.9433262714,0.2903954606,0.1606425288}},
    {{7.5907375764,5.1373769402,43.0636327883},{0.9413412299,0.2823465266,0.1848164704}},
    {{7.5959350330,5.1733788338,42.9759666171},{0.9428417251,0.2817522609,0.1779470284}},
    {{7.5927144286,5.2355508302,42.8953805109},{0.9433667474,0.2836220710,0.1720979395}},
    {{7.5885694259,5.2666843272,42.8697269578},{0.9432073966,0.2851615253,0.1704192229}},
    {{7.5802767018,5.3198761300,42.8244323161},{0.9433789610,0.2897641275,0.1614710079}},
    };
    static const uint16 Caras[][3]={
    {0,1,2},{0,2,3},{4,5,6},{4,6,7},{4,7,3},{4,3,2},{8,9,10},{11,10,9},
    {6,5,12},{6,12,11},{6,11,9},{8,13,14},{8,14,6},{8,6,9},{15,16,17},{18,17,16},
    {19,20,21},{20,19,22},{20,22,7},{20,7,6},{20,6,23},{24,25,17},{24,17,6},{24,6,14},
    {25,26,15},{25,15,17},{27,28,17},{27,17,18},{29,30,31},{29,31,20},{29,20,32},{31,33,34},
    {31,34,21},{31,21,20},{23,32,20},{23,6,35},{32,23,35},{35,6,17},{36,37,17},{36,17,28},
    {38,29,32},{38,32,39},{40,39,32},{40,32,41},{35,41,32},{41,35,42},{43,41,42},{37,44,45},
    {37,45,35},{37,35,17},{35,45,46},{35,46,42},{47,42,46},{48,49,42},{48,42,47},{49,50,51},
    {49,51,52},{49,52,42},{53,54,55},{53,55,56},{56,41,57},{58,40,41},{58,41,56},{58,56,55},
    {41,43,57},{52,59,42},{60,61,52},{60,52,51},{62,63,64},{62,64,65},{62,65,52},{62,52,61},
    {66,67,53},{66,53,56},{66,56,57},{66,57,68},{68,57,69},{69,57,70},{71,72,73},{71,73,70},
    {71,70,57},{71,57,74},{75,74,57},{75,57,43},{42,59,43},{75,43,59},{59,52,65},{59,65,75},
    {65,76,75},{77,78,79},{77,79,80},{77,80,81},{77,81,82},{77,82,76},{77,76,65},{83,84,77},
    {83,77,65},{83,65,64},{74,75,76},{71,74,85},{86,85,74},{86,74,76},{86,76,87},{82,88,89},
    {82,89,90},{82,90,91},{82,91,76},{92,87,76},{92,76,91},
    };
    static const uint16 Lazo[]={
    0,1,2,4,5,12,11,10,8,13,14,24,25,26,15,16,18,27,
    28,36,37,44,45,46,47,48,49,50,51,60,61,62,63,64,83,84,
    77,78,79,80,81,82,88,89,90,91,92,87,86,85,71,72,73,70,
    69,68,66,67,53,54,55,58,40,39,38,29,30,31,33,34,21,19,
    22,7,3,
    };
    if (Nivel<=2.05)
    {
        auto& P=E.Piel[0];
        const int32 Base=P.V.Num();
        const FColor Tinte(183,59,32,255);
        for (const auto& V:M) P.Vertice(V.P+V.N*.010,V.N,Tinte);
        for (const auto& C:Caras) P.Cara(Base+C[0],Base+C[1],Base+C[2]);
    }
    // El contorno se atenúa al ocupar el campo de visión. Ningún tramo une el vaso con la pared.
    const double K=Nivel<=2.05 ? 1. : (.13+.87*(2.70-Nivel)/.65);
    TArray<FVector> Puntos;
    Puntos.Reserve(1+int32(sizeof(Lazo)/sizeof(uint16)));
    for (uint16 I:Lazo) Puntos.Add(M[I].P+M[I].N*(.013+.011*K));
    Puntos.Add(M[Lazo[0]].P+M[Lazo[0]].N*(.013+.011*K));
    E.Tubo(Puntos,.016*K,0x70E6D2,9);
}
// FIN CONTORNO VENTRICULAR
struct FIndice
{
    TArray<uint8> Archivo;
    TArray<FZona> Zonas;
    TArray<FGrupo> Grupos;
    int32 Actual=-1;
    int32 NV[2]{},NF[2]{};
    bool Abierto=false;
    FIndice()
    {
        Abierto=Iniciar();
        if (!Abierto) { Archivo.Empty();Zonas.Empty(); }
    }
    bool Iniciar()
    {
        if (!FFileHelper::LoadFileToArray(Archivo,*AstraDatos::Ruta(TEXT("origenes/focos_atlas.bin")))
            || Archivo.Num()<16 || Archivo.Num()>128*1024*1024) return false;
        FLector R{Archivo.GetData(),Archivo.Num()};
        const uint8* Cabecera=R.Bloque(8);
        if (!Cabecera || std::memcmp(Cabecera,"AFZOOM04",8)!=0) return false;
        const int32 Longitud=R.Cuenta(256*1024);
        const uint32 Sello=R.Dato<uint32>();
        const uint8* Directorio=R.Bloque(Longitud);
        if (!Directorio || Control(Directorio,Longitud)!=Sello) return false;
        FLector D{Directorio,Longitud};
        const int32 Cuenta=D.Cuenta(64);
        if (!D.Bien || Cuenta<1) return false;
        int64 Siguiente=16+Longitud;
        Zonas.Reserve(Cuenta);
        for (int32 J=0;J<Cuenta;++J)
        {
            FZona Z;
            if (!Z.Leer(D) || Z.Inicio!=Siguiente) return false;
            Siguiente+=Z.Tam;
            if (Siguiente>Archivo.Num()) return false;
            for (const auto& K:Zonas) if (K.Nombre==Z.Nombre) return false;
            Zonas.Add(MoveTemp(Z));
        }
        return D.Bien && !D.Restante && Siguiente==Archivo.Num();
    }
    int32 Buscar(const FString& Nombre) const
    {
        for (int32 J=0;J<Zonas.Num();++J) if (Zonas[J].Nombre==Nombre) return J;
        return -1;
    }
    bool Activar(int32 Id)
    {
        if (Id<0 || Id>=Zonas.Num()) return false;
        if (Actual==Id) return true;
        Actual=-1;
        Grupos.Reset();
        NV[0]=NV[1]=NF[0]=NF[1]=0;
        const FZona& Z=Zonas[Id];
        const uint8* P=Archivo.GetData()+Z.Inicio;
        if (Control(P,Z.Tam)!=Z.Sello) return false;
        FLector R{P,Z.Tam};
        const int32 N=R.Cuenta(512);
        if (N<1) return false;
        Grupos.Reserve(N);
        int32 TotalV=0,TotalF=0;
        for (int32 J=0;J<N;++J)
        {
            FGrupo G;
            if (!G.Leer(R,TotalV,TotalF)) return false;
            NV[G.Capa]+=G.V.Num();
            NF[G.Capa]+=G.I.Num();
            Grupos.Add(MoveTemp(G));
        }
        if (!R.Bien || R.Restante) return false;
        Actual=Id;
        return true;
    }
    void Dibujar(FAstraDibujo& E,const FZona& Zona,double Nivel,double Tiempo)
    {
        if (Nivel>2.05)
        {
            for (int32 B=0;B<2;++B)
            {
                FAstraPiel& P=E.Piel[B];
                if (NV[B]>0)
                {
                    P.V.Reserve(P.V.Num()+NV[B]);
                    P.N.Reserve(P.N.Num()+NV[B]);
                    P.C.Reserve(P.C.Num()+NV[B]);
                    P.I.Reserve(P.I.Num()+NF[B]);
                }
            }
            for (const auto& G:Grupos) G.Dibujar(E.Piel[G.Capa],Tiempo);
        }
        const bool Corazon=Zona.Nombre==TEXT("corazon") && std::abs(Zona.Centro[0].X-7.22981716)<.00001;
        if (Corazon) DelimitarMiocardio(E,Nivel);
        if (Nivel>=1.5 && (Nivel<=2.05 || Nivel>=2.43))
        {
            const int32 Plano=Nivel>2.05?1:0;
            int32 J=0;
            for (const auto& Marca:Zona.Marcas[Plano])
            {
                if (!(Corazon && Plano==0 && J==2 && Nivel<1.60))
                    E.Rotulo(Marca.P,Marca.Nombre,Marca.Lado,Marca.Altura,Marca.Color);
                ++J;
            }
        }
    }
};
static FIndice& Indice() { static FIndice Base;return Base; }
static const FZona* Buscar(const FString& Zona)
{
    auto& I=Indice();const int32 J=I.Buscar(Zona);
    return J>=0 ? &I.Zonas[J] : nullptr;
}
} // Interno

bool Disponible(const FString& Zona) { return Interno::Buscar(Zona)!=nullptr; }
FVector Centro(const FString& Zona,int Nivel)
{
    const auto* Z=Interno::Buscar(Zona);
    return Z?Z->Centro[Nivel>=3?1:0]:FVector::ZeroVector;
}
double Alto(const FString& Zona,int Nivel)
{
    const auto* Z=Interno::Buscar(Zona);
    return Z?Z->Alto[Nivel>=3?1:0]:20.;
}
double Giro(const FString& Zona,int Nivel)
{
    (void)Nivel;
    const auto* Z=Interno::Buscar(Zona);
    return Z?Z->Giro:-90.;
}
double Elevacion(const FString& Zona,int Nivel)
{
    (void)Nivel;
    const auto* Z=Interno::Buscar(Zona);
    return Z?Z->Elevacion:0.;
}
void Construir(FAstraDibujo& E,const FString& Zona,double Nivel,double Tiempo)
{
    if (!std::isfinite(Nivel) || !std::isfinite(Tiempo) || Nivel<1.5) return;
    auto& Ind=Interno::Indice();
    const int32 J=Ind.Buscar(Zona);
    if (J>=0 && Ind.Activar(J)) Ind.Dibujar(E,Ind.Zonas[J],Nivel,Tiempo);
}
} // AstraFocosAtlas

