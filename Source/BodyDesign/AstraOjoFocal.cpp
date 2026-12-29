#include "AstraOjoFocal.h"
#include "AstraVolumen.h"
#include "Serialization/MemoryReader.h"

namespace AstraOjoFocal
{
namespace OpticaInterna
{
    struct FV_Ojo
    {
        FVector Pos;
        double H, Y, P;
    };
    struct FR_Ojo
    {
        int Nivel, Id;
        FVector Lugar;
        const TCHAR* Nombre;
        int Lado;
        double Altura;
        uint32 Color;
    };

// INICIO DATOS OJO
// Las constantes proceden del mismo atlas que el binario. Regenerar con generar.py.
static const FVector Temporal = FVector(0.998632118392, -0.052286634191, 0.000000000000);
static const FVector Anterior = FVector(0.052268850687, 0.998292467964, -0.026079027108);
static const FVector Superior = FVector(0.001363584550, 0.026043354087, 0.999659884333);
static const FVector CelulaArriba = FVector(0.017055708664, 0.325750141270, 0.945302040760);
static const FVector CelulaLateral = FVector(-0.049426662005, -0.944008979485, 0.326196339243);
static const FV_Ojo Vistas[] = {
    {FVector(-0.065000000000, 1.690000000000, 74.950000000000), 15.04, -90.0, 69.0}, // -1
    {FVector(2.914814092219, 5.114490538836, 73.807740211487), 6.02, -105.0, 3.0}, // 0
    {FVector(2.932721859908, 5.456514313352, 73.898839330703), 6.02, -105.0, 3.0}, // 1
    {FVector(2.973412475540, 6.233671923826, 73.820517416268), 2.25, -96.0, 1.2}, // 2
    {FVector(2.705633824489, 4.944387145743, 73.817458814815), 4.03, -151.0, -1.0}, // 3
    {FVector(2.919885534320, 5.211350951582, 73.806210205742), 3.89, -175.0, 5.0}, // 4
    {FVector(2.900882451721, 4.833107277309, 72.786575529259), 0.73, -182.0, 0.0}, // 5
    {FVector(2.900882451721, 4.833107277309, 72.786575529259), 0.0094, -178.0, 4.0}, // 6
    {FVector(2.900892659174, 4.831160192521, 72.786251917400), 1.15e-06, -182.95, 0.0}, // 7
};
static const FR_Ojo Nombres[] = {
    {-1, 1786, FVector(-2.188917435700, 3.085576929200, 74.533087015200), TEXT("Nervio óptico derecho"), -1, -1.73, 0xF3E1C9},
    {-1, 1768, FVector(1.734579354500, 2.745595201800, 74.645060300800), TEXT("Nervio óptico izquierdo"), 1, -1.73, 0xF7C072},
    {-1, 1833, FVector(0.018855335700, 0.515099288900, 76.169902086300), TEXT("Quiasma óptico"), 1, 0.74, 0x94D5ED},
    {-1, 1927, FVector(-2.281446196100, -1.812588796000, 76.181966066400), TEXT("Tracto óptico derecho"), -1, 2.47, 0x8DE6DB},
    {-1, 1925, FVector(2.145130932300, -1.887971721600, 76.166999340100), TEXT("Tracto óptico izquierdo"), 1, 2.62, 0x8DE6DB},
    {1, 467, FVector(2.228757366500, 6.252307444800, 74.171018600500), TEXT("Globo ocular"), -1, 1.65, 0xF3E1C9},
    {1, 1, FVector(2.687374688700, 5.879615619800, 72.681432962400), TEXT("Recto inferior"), -1, -2.65, 0xEE9D88},
    {1, 2, FVector(4.249609261800, 5.307887122000, 73.703145980800), TEXT("Recto lateral"), 1, -1.02, 0xEE9D88},
    {1, 465, FVector(4.144575446800, 5.643973872100, 75.087672472000), TEXT("Glándula lagrimal"), 1, 2.64, 0xF7C072},
    {2, 463, FVector(2.583648450700, 6.389860808800, 74.277788400700), TEXT("Córnea"), -1, 2.58, 0x94D5ED},
    {2, 464, FVector(2.614293620000, 6.255407631400, 73.616337776200), TEXT("Iris"), -1, -1.73, 0xF7C072},
    {2, 464, FVector(2.973773355800, 6.240564442700, 73.778323068900), TEXT("Pupila"), 1, 1.06, 0x8DE6DB},
    {2, 467, FVector(3.879642859100, 5.991925299200, 73.413211107300), TEXT("Esclera"), 1, -2.49, 0xF3E1C9},
    {3, 463, FVector(3.089788183600, 6.583597511100, 73.908001184500), TEXT("Córnea"), -1, 0.85, 0x94D5ED},
    {3, 467, FVector(3.361640498000, 6.210847944000, 73.111134767500), TEXT("Esclera"), -1, -2.6, 0xF3E1C9},
    {3, 1768, FVector(2.251337841200, 2.943967655300, 74.261945486100), TEXT("Nervio óptico"), 1, 1.77, 0xF7C072},
    {4, 468, FVector(2.963337093300, 6.010639776200, 74.465559048900), TEXT("Fibras zonulares"), -1, 2.65, 0xF7C072},
    {4, 466, FVector(2.959516237500, 5.968265097400, 73.909478706000), TEXT("Cristalino"), -1, 0.7, 0x94D5ED},
    {4, 460, FVector(2.979194758100, 6.344108810900, 73.496523189200), TEXT("Cámara anterior"), -1, -1.74, 0x8DE6DB},
    {4, 469, FVector(2.900476075500, 4.840646099000, 74.032968193900), TEXT("Cuerpo vítreo"), 1, 1.72, 0x94D5ED},
    {4, 1770, FVector(2.900882451700, 4.833107277300, 72.786575529300), TEXT("Retina"), 1, -2.69, 0xF7C072},
    {5, 469, FVector(2.907784571100, 4.980232411200, 72.948954242200), TEXT("Cuerpo vítreo"), -1, 2.84, 0x94D5ED},
    {5, 1770, FVector(2.890901694000, 4.653766889500, 72.918641765700), TEXT("Retina"), 1, 1.92, 0xF7C072},
    {5, 1770, FVector(2.900882451700, 4.833107277300, 72.786575529300), TEXT("Fotorreceptores"), -1, 0.79, 0x8DE6DB},
    {5, 461, FVector(2.888308540200, 4.604239765700, 72.819784710400), TEXT("Coroides"), 1, -0.59, 0xEE9D88},
    {5, 467, FVector(2.903832034600, 4.900725861300, 72.581709543800), TEXT("Esclera"), -1, -2.61, 0xF3E1C9},
    {6, 1770, FVector(2.901196712500, 4.834328065600, 72.786783894500), TEXT("Cono"), -1, 2.2, 0xF7C072},
    {6, 1770, FVector(2.900880191000, 4.831304568300, 72.786667850300), TEXT("Bastón"), 1, 0.46, 0x8DE6DB},
    {6, 1770, FVector(2.901012075300, 4.831184152100, 72.787976401600), TEXT("Segmento interno"), 1, 2.87, 0xF7C072},
    {6, 1770, FVector(2.901007645000, 4.833815335800, 72.785271411200), TEXT("Segmento externo"), -1, -0.81, 0x94D5ED},
    {6, 1770, FVector(2.900932613400, 4.831579028600, 72.784245027300), TEXT("Epitelio pigmentario"), 1, -2.74, 0xEE9D88},
};
static const FVector Guias[3][6] = {
    {
        FVector(3.008296223790, 6.838721988754, 74.504601830628),
        FVector(2.993820724991, 6.562251753983, 74.050710559326),
        FVector(2.990617626467, 6.501075181550, 73.952984932142),
        FVector(2.972120930130, 6.147803349616, 73.712728822493),
        FVector(2.952579903006, 5.774585650400, 73.422456582891),
        FVector(2.900882451721, 4.833107277309, 72.786575529259)
    },
    {
        FVector(3.008428563367, 6.841249566883, 74.601621532927),
        FVector(2.992736107207, 6.541536437876, 74.109571554153),
        FVector(2.989830410037, 6.486039989027, 74.007986279241),
        FVector(2.972382589831, 6.152800836731, 73.756603236747),
        FVector(2.951930887947, 5.762189991476, 73.447698877712),
        FVector(2.900882451721, 4.833107277309, 72.786575529259)
    },
    {
        FVector(3.008564172360, 6.843839588170, 74.701038081647),
        FVector(2.991579464692, 6.519445508081, 74.168468485008),
        FVector(2.988998795408, 6.470156827066, 74.063009778383),
        FVector(2.972618217041, 6.157301124497, 73.800490639655),
        FVector(2.951354155434, 5.751174870305, 73.472905107871),
        FVector(2.900882451721, 4.833107277309, 72.786575529259)
    },
};
static const FVector FocoRetinal = FVector(2.900892664624, 4.831160170398, 72.786251831516);
static constexpr double CampoRetinal = 2.3e-07;
static const FR_Ojo NombresRho[] = {
    {0, 1770, FVector(2.900892718675, 4.831160260541, 72.786252084625), TEXT("Hélice 6"), -1, 2.2, 0xFA9379},
    {0, 1770, FVector(2.900892661929, 4.831160325546, 72.786251857316), TEXT("Rodopsina"), -1, -0.69, 0xB6ACF2},
    {0, 1770, FVector(2.900892640649, 4.831159838717, 72.786252208913), TEXT("Bicapa del disco"), 1, 2.26, 0x9BE0D5},
    {0, 1770, FVector(2.900892709229, 4.831160134698, 72.786251665581), TEXT("Cara intradiscal"), 1, -2.36, 0xA2D1EF},
    {1, 1770, FVector(2.900892672450, 4.831160240216, 72.786251857898), TEXT("Retinal 11-cis"), -1, 1.48, 0xF5C779},
    {1, 1770, FVector(2.900892645721, 4.831160163866, 72.786251820178), TEXT("C11 = C12"), -1, -1.63, 0xFFF1A0},
    {1, 1770, FVector(2.900892677303, 4.831160110127, 72.786251829649), TEXT("Lisina 296"), 1, 1.76, 0x80DAE9},
    {1, 1770, FVector(2.900892663076, 4.831160144802, 72.786251825889), TEXT("C13"), 1, -1.17, 0xF6B564},
    {2, 1770, FVector(2.900892667309, 4.831160258679, 72.786251812323), TEXT("Retinal todo-trans"), -1, 1.48, 0xF5C779},
    {2, 1770, FVector(2.900892652941, 4.831160175605, 72.786251844821), TEXT("C11 = C12"), -1, -1.63, 0xFFF1A0},
    {2, 1770, FVector(2.900892673296, 4.831160119245, 72.786251839329), TEXT("Lisina 296"), 1, 1.76, 0x80DAE9},
    {2, 1770, FVector(2.900892657434, 4.831160151015, 72.786251846443), TEXT("C13"), 1, -1.17, 0xF6B564},
    {3, 1770, FVector(2.900892776843, 4.831160288609, 72.786252081243), TEXT("Hélice 6"), -1, 2.2, 0xFA9379},
    {3, 1770, FVector(2.900892673763, 4.831160328986, 72.786251867357), TEXT("Metarrodopsina II"), -1, -0.69, 0xB6ACF2},
    {3, 1770, FVector(2.900892640649, 4.831159838717, 72.786252208913), TEXT("Bicapa del disco"), 1, 2.26, 0x9BE0D5},
    {3, 1770, FVector(2.900892708027, 4.831160130969, 72.786251670409), TEXT("Cara intradiscal"), 1, -2.36, 0xA2D1EF},
};
// FIN DATOS OJO

    static const FV_Ojo& Camara(int Nivel)
    {
        return Vistas[1 + FMath::Clamp(Nivel, -1, 7)];
    }
    static double Curva(double T, double Inicio, double Fin)
    {
        const double S = FMath::Clamp((T-Inicio)/(Fin-Inicio), 0., 1.);
        return S*S*(3.-2.*S);
    }
    static uint8 Byte(double V)
    {
        return static_cast<uint8>(FMath::Clamp(V+.5, 0., 255.));
    }
    static FColor Mezclar(FColor A, FColor B, double T)
    {
        return FColor(Byte(A.R+(B.R-A.R)*T), Byte(A.G+(B.G-A.G)*T),
                      Byte(A.B+(B.B-A.B)*T), Byte(A.A+(B.A-A.A)*T));
    }

    enum EGrupoOjo : int32
    {
        Exterior = 0, IrisCerca, IrisLejos, Capilares, Domo, Corte, Pared,
        Receptores, Nervio, Via, Trazos, Contralateral, FondoReceptor, Soporte,
        FinOjo, Cubierta=FinOjo, Pila, Discos, Bicapa, Cinta, VentanaRho,
        Cromoforo, Citosol, NumGrupos
    };
    struct FSegmentoOjo
    {
        int32 Indice;
        float Altura;
        float Peso;
    };
    struct FParteOjo
    {
        int32 Grupo = 0, Id = 0, Capa = 0;
        TArray<FVector> P, N;
        TArray<FColor> C;
        TArray<int32> I, Zona, Interior;
        // Se precalculan sólo las coordenadas imprescindibles para cada capa.
        TArray<FVector> Apertura;
        TArray<FVector2f> Plano;
        TArray<FSegmentoOjo> Detalles;

        bool Leer(FMemoryReader& R, const FVector& Origen, int32& NumV, int32& NumF, bool Molecular)
        {
            int32 Nv = 0, Nf = 0;
            if (R.TotalSize()-R.Tell() < 20) return false;
            R << Grupo << Id << Capa << Nv << Nf;
            if ((Grupo>=FinOjo)!=Molecular) return false;
            if (Grupo<0 || Grupo>=NumGrupos || Id<0 || Id>=2248 || Capa<0 || Capa>1 ||
                Nv<1 || Nv>60000 || Nf<1 || Nf>90000 || NumV+Nv>240000 || NumF+Nf>340000 ||
                R.TotalSize()-R.Tell()<28LL*Nv+12LL*Nf) return false;
            NumV+=Nv;
            NumF+=Nf;
            P.Reserve(Nv);
            N.Reserve(Nv);
            C.Reserve(Nv);
            const bool ConPlano = Grupo==Exterior || Grupo==IrisLejos || Grupo==Domo || Grupo==Nervio ||
                                  Grupo==Capilares || Grupo==Soporte;
            const bool ConPupila = Id==464 && (Grupo==Exterior || Grupo==IrisCerca || Grupo==IrisLejos);
            if (ConPlano) Plano.Reserve(Nv);
            if (ConPupila) Apertura.Reserve(Nv);
            for (int32 J=0; J<Nv; ++J)
            {
                float A[6];
                uint8 B[4];
                R.Serialize(A,24);
                R.Serialize(B,4);
                const FVector D(A[0],A[1],A[2]), Normal(A[3],A[4],A[5]);
                if (D.ContainsNaN() || D.GetAbsMax()>32. || Normal.ContainsNaN() ||
                    FMath::Abs(Normal.SizeSquared()-1.)>.035) return false;
                const FVector Pos=Origen+D;
                P.Add(Pos);
                N.Add(Normal);
                C.Add(FColor(B[0],B[1],B[2],B[3]));
                if (ConPlano)
                {
                    Plano.Add(FVector2f(float(D|Temporal),float(D|Anterior)));
                }
                if (ConPupila)
                {
                    const FVector Radial=D-Anterior*(D|Anterior);
                    const double Peso=B[3]==202 ? Curva(Radial.Size(),.625,.159) : 0.;
                    Apertura.Add(Radial.GetSafeNormal()*Peso);
                }
                if (Grupo==Receptores)
                {
                    const FVector Local=(Pos-Camara(6).Pos)*10000.; // µm
                    const double U=Local|CelulaLateral;
                    const double V=Local|CelulaArriba;
                    const double Peso=FMath::Max(Curva(FMath::Abs(U+11.),3.5,2.2),
                                                Curva(FMath::Abs(U-17.32),1.62,.8));
                    if (Peso>0. && V>-22. && V<15.)
                        Detalles.Add(FSegmentoOjo{J,float(V),float(Peso)});
                }
            }
            I.SetNumUninitialized(3*Nf);
            R.Serialize(I.GetData(),12LL*Nf);
            for (int32 Indice:I) if (Indice<0 || Indice>=Nv) return false;
            if (Grupo==Pared)
            {
                const FVector CentroLocal=Camara(6).Pos;
                for (int32 J=0; J<I.Num(); J+=3)
                {
                    const FVector U=P[I[J]]-CentroLocal;
                    const FVector V=P[I[J+1]]-CentroLocal;
                    const FVector W=P[I[J+2]]-CentroLocal;
                    const bool Lejos=FMath::Min3(U.Y,V.Y,W.Y)>.125 || FMath::Max3(U.Y,V.Y,W.Y)<-.125 ||
                                      FMath::Min3(U.Z,V.Z,W.Z)>.105 || FMath::Max3(U.Z,V.Z,W.Z)<-.105;
                    if (!Lejos) Zona.Append(I.GetData()+J,3);
                }
            }
            if (Grupo==Receptores || Grupo==FondoReceptor)
            {
                const FVector OrigenCelular=Camara(6).Pos;
                for (int32 J=0; J<I.Num(); J+=3)
                {
                    const FVector M=(P[I[J]]+P[I[J+1]]+P[I[J+2]])/3.;
                    const FVector T=(M-OrigenCelular)*10000.;
                    const double U=T|CelulaLateral;
                    const double H=T|CelulaArriba;
                    const double D=T|Temporal;
                    const bool Abertura=Grupo==Receptores && FMath::Abs(U-17.32)<1.62 &&
                                        H> -20.59 && H<-.66 && D>-.44;
                    if (!Abertura)
                    {
                        if (Grupo==Receptores) Interior.Append(I.GetData()+J,3);
                        if (FMath::Abs(U-17.32)<11.5 && FMath::Abs(H+9.40)<10.)
                            Zona.Append(I.GetData()+J,3);
                    }
                }
            }
            return !R.IsError();
        }
    };

    struct FModeloOjo
    {
        TArray<FParteOjo> Partes;
        bool Listo=false;

        explicit FModeloOjo(bool Molecular=false)
        {
            TArray<uint8> Datos;
            const FString Ruta=AstraDatos::Ruta(Molecular ? TEXT("origenes/ojo_rodopsina.bin") : TEXT("origenes/ojo_focal.bin"));
            if (!FFileHelper::LoadFileToArray(Datos,*Ruta) ||
                Datos.Num()<36 || Datos.Num()>22*1024*1024) return;
            FMemoryReader R(Datos);
            uint32 Firma=0, Version=0;
            int32 N=0;
            R << Firma << Version << N;
            if (Firma!=0x4F545341u || Version!=1 || N<(Molecular ? NumGrupos-FinOjo : FinOjo) || N>160) return;
            double XYZ[3];
            R.Serialize(XYZ,24);
            const FVector Origen(XYZ[0],XYZ[1],XYZ[2]);
            if (Origen.ContainsNaN() || (Origen-Camara(Molecular ? 7:0).Pos).Size()>(Molecular ? 1.e-10 : 1.e-6)) return;
            Partes.Reserve(N);
            int32 Nv=0, Nf=0;
            uint32 Grupos=0;
            for (int32 J=0; J<N; ++J)
            {
                FParteOjo& B=Partes.AddDefaulted_GetRef();
                if (!B.Leer(R,Origen,Nv,Nf,Molecular)) { Partes.Reset(); return; }
                Grupos|=1u<<B.Grupo;
            }
            const uint32 Esperados=Molecular ? ((1u<<NumGrupos)-(1u<<FinOjo)) : ((1u<<FinOjo)-1u);
            Listo=!R.IsError() && R.Tell()==R.TotalSize() && Grupos==Esperados;
            if (!Listo) Partes.Reset();
        }
    };
    static const FModeloOjo& Modelo()
    {
        static const FModeloOjo Datos;
        return Datos;
    }
    static const FModeloOjo& Moleculas()
    {
        static const FModeloOjo Datos(true);
        return Datos;
    }
    static double Reloj(double Tiempo)
    {
        if (!FMath::IsFinite(Tiempo)) return 0.;
        const double T=FMath::Fmod(Tiempo,24.);
        return T<0. ? 24.+T : T;
    }
    static double Acercamiento(double Tiempo)
    {
        const double T=Reloj(Tiempo);
        return Curva(T,4.6,6.)*Curva(T,19.4,18.);
    }

    // El reflejo cambia de lugar al orbitar. El iris conserva las criptas y
    // el color anclados al tejido. Estos dos términos no comparten normales.
    static FVector HaciaCamara(double Nivel)
    {
        if (Nivel<0.) return -FRotator(-Camara(-1).P,Camara(-1).Y,0.).Vector();
        const int J=FMath::Clamp(FMath::FloorToInt(Nivel),0,5);
        const auto& A=Camara(J);
        const auto& B=Camara(J+1);
        const double T=Curva(Nivel,J,J+1.);
        return -FRotator(-FMath::Lerp(A.P,B.P,T),FMath::Lerp(A.Y,B.Y,T),0.).Vector();
    }
    static void Reflejo(FAstraPiel& G, int32 Base, const FParteOjo& B, const FVector& Vista)
    {
        for (int32 J=0; J<B.N.Num(); ++J)
        {
            const FVector N=B.N[J];
            const double Cos=FMath::Clamp(N|Vista,0.,1.);
            const FVector R=N*(2.*Cos)-Vista;
            const double X=R|Temporal;
            const double Z=R|Superior;
            const double F=Curva(R|Anterior,.08,.42);
            // Reflejos suaves de un panel rectangular y una fuente secundaria.
            const double U=(X+.445)+.24*(Z-.457);
            const double V=(Z-.457)-.24*(X+.445);
            const double W=FMath::Abs(U), H=FMath::Abs(V);
            const double Panel=Curva(W,.157,.104)*Curva(H,.096,.057)*
                               (.48+.52*Curva(FMath::Abs(U-.032),.005,.026));
            const double Halo=1./(1.+28.*U*U+42.*V*V);
            const double A=X-.562, D=Z+.291;
            const double Foco=1./(1.+322.*A*A+693.*D*D);
            const double Destello=F*FMath::Min(1.,Panel*.91+Halo*.20+Foco*.81);
            const double T=1.-Cos, Borde=T*T*T*T;
            FColor C=Mezclar(FColor(41,71,90,8),FColor(249,253,255,247),Destello);
            C.A=Byte(C.A+45.*Borde+4.*Halo);
            G.C[Base+J]=C;
        }
    }
    static void Iluminar(FAstraPiel& G, int32 Base, const FParteOjo& B, double Tiempo)
    {
        if (B.Grupo==Trazos)
        {
            const double Viaje=FMath::Frac(Tiempo/5.4)*1.35-.14;
            for (int32 J=0; J<B.P.Num(); ++J)
            {
                const double T=(4.-B.P[J].Y)/6.75;
                const double S=Curva(FMath::Abs(T-Viaje),.090,.012);
                const FColor C=B.C[J];
                G.C[Base+J]=Mezclar(C,FColor(255,251,208,C.A),.88*S);
            }
        }
        else if (B.Grupo==Receptores)
        {
            // La banda de lectura va del lado vítreo al segmento externo.
            // No representa propagación de potenciales de acción en el receptor.
            const double Frente=27.-95.*FMath::Frac(Tiempo/5.75);
            for (const FSegmentoOjo& D : B.Detalles)
            {
                const double Luz=Curva(FMath::Abs(D.Altura-Frente),9.,1.5)*D.Peso;
                if (Luz>.0005)
                {
                    const FColor C=B.C[D.Indice];
                    G.C[Base+D.Indice]=Mezclar(C,FColor(255,245,177,C.A),.34*Luz);
                }
            }
        }
    }

    // Las mallas ya vienen con el orden de FAstraPiel::Cara. Para la ventana
    // reversible se mueve un único plano de recorte en la dirección anterior.
    // Sólo se interpolan los bordes cortados. Se conserva la posición original.
    static int32 Cruce(FAstraPiel& G, int32 A, int32 B, double Da, double Db)
    {
        const double T=FMath::Clamp(Da/(Da-Db),0.,1.);
        const FVector P=FMath::Lerp(G.V[A],G.V[B],T);
        FVector N=FMath::Lerp(G.N[A],G.N[B],T);
        if (!N.Normalize()) N=G.N[A];
        FColor C=Mezclar(G.C[A],G.C[B],T);
        C.A=G.C[A].A;
        const int32 J=G.V.Num();
        G.Vertice(P,N,C);
        return J;
    }
    static void Abrir(FAstraPiel& G, int32 Base, const FParteOjo& B, double Tope, bool Inversa=false)
    {
        const bool Frente=B.Grupo!=Soporte && B.Grupo!=Nervio;
        const double Sentido=Inversa ? -1. : 1.;
        for (int32 J=0; J<B.I.Num(); J+=3)
        {
            const int32 A=B.I[J], K=B.I[J+1], L=B.I[J+2];
            const FVector2f PA=B.Plano[A], PK=B.Plano[K], PL=B.Plano[L];
            if (Frente && PA.X<=0.f && PK.X<=0.f && PL.X<=0.f) continue;
            const double D0=Sentido*(Tope-PA.Y), D1=Sentido*(Tope-PK.Y), D2=Sentido*(Tope-PL.Y);
            if (D0<0. && D1<0. && D2<0.) continue;
            if (D0>=0. && D1>=0. && D2>=0.)
            {
                G.I.Add(Base+A); G.I.Add(Base+K); G.I.Add(Base+L);
                continue;
            }
            const double D[3]={D0,D1,D2};
            const int32 I[3]={Base+A,Base+K,Base+L};
            int32 F[4], N=0;
            for (int32 H=0; H<3; ++H)
            {
                const int32 S=H==2 ? 0:H+1;
                if (D[H]>=0.) F[N++]=I[H];
                if ((D[H]>=0.)!=(D[S]>=0.)) F[N++]=Cruce(G,I[H],I[S],D[H],D[S]);
            }
            for (int32 H=2; H<N; ++H)
            {
                G.I.Add(F[0]); G.I.Add(F[H-1]); G.I.Add(F[H]);
            }
        }
    }

    static bool Mostrar(const FParteOjo& B, double S)
    {
        if (S<0.)
        {
            return B.Grupo==Nervio || B.Grupo==Exterior || B.Grupo==IrisLejos ||
                   B.Grupo==Domo || B.Grupo==Via || B.Grupo==Trazos || B.Grupo==Contralateral;
        }
        switch (B.Grupo)
        {
        case Soporte: return S<1.62;
        case Nervio: return S<4.74;
        case Exterior:
        case Domo: return S<3.91;
        case Capilares: return S>.55 && S<3.91;
        case IrisCerca: return S>=1.18 && S<3.085;
        case IrisLejos: return S<1.18 || (S>=3.085 && S<3.91);
        case Corte: return S>=3.09 && S<5.51 &&
                           (S<4.94 || B.Id==461 || B.Id==467 || B.Id==469 || B.Id==1770);
        case Pared: return S>=4.64 && S<6.17 && (S<5.51 || B.Id!=467);
        case FondoReceptor: return S>=4.97 && S<6.55;
        case Receptores: return S>=5.51 && S<6.55;
        default: return false;
        }
    }

    static bool MostrarDisco(const FParteOjo& B, double S, int Paso, double Acerca)
    {
        switch (B.Grupo)
        {
        case Cubierta: return S>=6.13 && S<6.59;
        case Pila: return S>=6.13 && S<6.30;
        case Discos:
            return S>=6.30 && (B.Id==0 || (B.Id==1 && S<6.73) || (B.Id==2 && S<6.57) ||
                               (B.Id==3 && S<6.48) || (B.Id==4 && S<6.42));
        case Citosol: return S>=6.53;
        case Bicapa: return S>=6.795;
        case Cinta:
        case VentanaRho:
        case Cromoforo:
            return S>=6.78 && B.Id==(Paso>=2 ? 1:0) && (B.Grupo!=VentanaRho || Acerca<.24);
        default: return false;
        }
    }
    static const TArray<int32>& IndicesDe(const FParteOjo& B, double S)
    {
        if (B.Grupo==Pared && S>=5.51) return B.Zona;
        if ((B.Grupo==Receptores || B.Grupo==FondoReceptor) && S>=6.28) return B.Zona;
        if (B.Grupo==Receptores && S>=6.13) return B.Interior;
        return B.I;
    }

    static void Agregar(FAstraDibujo& E,const FParteOjo& B,double S,double Tiempo,
                        const FVector& Vista,double Variacion)
    {
        FAstraPiel& G=E.Piel[B.Capa];
        const int32 Base=G.V.Num();
        G.V.Append(B.P);
        G.N.Append(B.N);
        G.C.Append(B.C);
        if (B.Apertura.Num()>0 && FMath::Abs(Variacion)>1.e-7)
        {
            for (int32 J=0; J<B.Apertura.Num(); ++J) G.V[Base+J]+=B.Apertura[J]*Variacion;
        }
        if (B.Grupo==Domo) Reflejo(G,Base,B,Vista);
        if (B.Grupo==Trazos || B.Grupo==Receptores) Iluminar(G,Base,B,Tiempo);
        if (B.Grupo==Nervio && S>1.19 && S<2.84)
        {
            // En la vista frontal un extremo posterior no debe aparecer
            // suspendido detrás del globo. Se recupera al girar al nervio.
            const double Ventana=Curva(S,1.19,1.61)*Curva(S,2.84,2.05);
            Abrir(G,Base,B,FMath::Lerp(-5.22,-1.49,Ventana),true);
        }
        else if (B.Grupo==Nervio && S>=3.09)
        {
            Abrir(G,Base,B,FMath::Lerp(-.795,-.984,Curva(S,3.09,3.85)));
        }
        else if (B.Grupo==Soporte && S>1.23)
        {
            Abrir(G,Base,B,FMath::Lerp(1.52,-3.42,Curva(S,1.23,1.62)));
        }
        else if (B.Plano.Num()>0 && S>=3.09)
        {
            Abrir(G,Base,B,FMath::Lerp(1.53,-1.295,Curva(S,3.09,3.91)));
        }
        else
        {
            const TArray<int32>& Indices=IndicesDe(B,S);
            const int32 Inicio=G.I.AddUninitialized(Indices.Num());
            int32* Salida=G.I.GetData()+Inicio;
            const int32* Origen=Indices.GetData();
            for (int32 J=0; J<Indices.Num(); ++J) Salida[J]=Base+Origen[J];
        }
    }

    static void LuzGuia(FAstraDibujo& E, double S, double Tiempo)
    {
        if (S<=3.91 || S>=5.29) return;
        const double Peso=Curva(S,3.91,3.995)*Curva(S,5.29,5.055);
        const double T=FMath::Clamp(S-4.,0.,1.);
        const double H=Camara(4).H*FMath::Pow(Camara(5).H/Camara(4).H,T);
        const double Radio=H*.00089*Peso;
        if (Radio<=.000025) return;
        const int32 AnteriorCapa=E.Capa;
        E.Capa=0;
        TArray<FVector> Guia;
        Guia.Reserve(6);
        for (int32 J=0; J<3; ++J)
        {
            Guia.Reset();
            for (int32 K=0; K<6; ++K) Guia.Add(Guias[J][K]);
            E.Tubo(Guia,Radio*(J==1 ? 1.28:.78),J==1 ? 0xFFF4AA : 0xE5B360,6);
        }
        // El avance sigue longitud de arco para que el pulso siempre se
        // dirija hacia la pared. No reproduce tiempo de vuelo óptico.
        double L[6]={};
        for (int32 J=1; J<6; ++J) L[J]=L[J-1]+(Guias[1][J]-Guias[1][J-1]).Size();
        const double Pos=FMath::Frac(Tiempo/4.65)*1.18*L[5];
        for (int32 J=1; J<6; ++J)
        {
            if (Pos<=L[J])
            {
                const double U=(Pos-L[J-1])/(L[J]-L[J-1]);
                const FVector CentroLuz=FMath::Lerp(Guias[1][J-1],Guias[1][J],U);
                E.Bola(CentroLuz,FVector(Radio*3.26),0xFFFCDB,FRotator::ZeroRotator,12);
                break;
            }
        }
        E.Capa=AnteriorCapa;
    }
} // namespace OpticaInterna

FVector Centro(int Nivel) { return OpticaInterna::Camara(Nivel).Pos; }
double Alto(int Nivel) { return OpticaInterna::Camara(Nivel).H; }
double Giro(int Nivel) { return OpticaInterna::Camara(Nivel).Y; }
double Elevacion(int Nivel) { return OpticaInterna::Camara(Nivel).P; }
FVector Retina() { return Centro(6); }
bool Preparado() { return OpticaInterna::Modelo().Listo; }
bool RodopsinaLista() { return OpticaInterna::Moleculas().Listo; }
int Fase(double Tiempo)
{
    return FMath::Clamp(FMath::FloorToInt(OpticaInterna::Reloj(Tiempo)/6.),0,3);
}
double InicioFase(int Indice)
{
    return 6.*FMath::Clamp(Indice,0,3);
}
FString TituloFase(double Tiempo)
{
    const TCHAR* Titulos[] = {TEXT("Rodopsina en reposo"), TEXT("Retinal 11-cis"),
                              TEXT("Retinal todo-trans"), TEXT("Metarrodopsina II")};
    return Titulos[Fase(Tiempo)];
}
FString LeyendaFase(double Tiempo)
{
    const TCHAR* Texto[] = {
        TEXT("1F88 · La rodopsina atraviesa siete veces la membrana del disco. El retinal está dentro."),
        TEXT("1F88 · El retinal se une a la lisina 296. Observá la curva junto al doble enlace C11=C12."),
        TEXT("3PXO · Tras absorber luz, el retinal cambia de forma. Comparamos dos estructuras de origen bovino."),
        TEXT("3PXO · Al desplazarse la hélice 6, queda lugar para la transducina en la cara citosólica.")
    };
    return Texto[Fase(Tiempo)];
}
FVector CentroFase(double Tiempo)
{
    const double T=(Alto(7)-AltoFase(Tiempo))/(Alto(7)-OpticaInterna::CampoRetinal);
    return FMath::Lerp(Centro(7),OpticaInterna::FocoRetinal,T);
}
double AltoFase(double Tiempo)
{
    return Alto(7)*FMath::Pow(OpticaInterna::CampoRetinal/Alto(7),OpticaInterna::Acercamiento(Tiempo));
}
int IdRotulo(int Nivel, const FString& Nombre)
{
    if (Nivel==7)
        for (const auto& R:OpticaInterna::NombresRho)
            if (Nombre.Equals(R.Nombre,ESearchCase::IgnoreCase)) return R.Id;
    for (const auto& R:OpticaInterna::Nombres)
        if (R.Nivel==Nivel && Nombre.Equals(R.Nombre,ESearchCase::IgnoreCase)) return R.Id;
    return INDEX_NONE;
}
void Construir(FAstraDibujo& E, double Nivel, double Tiempo)
{
    using namespace OpticaInterna;
    if (!FMath::IsFinite(Nivel)) return;
    const auto& M=Modelo();
    if (!M.Listo)
    {
        E.Dato(TEXT("Ojo izquierdo"),TEXT("Falta la geometría del atlas"),0xF6A46B);
        return;
    }
    if (!FMath::IsFinite(Tiempo)) Tiempo=0.;
    const double S=Nivel<-.5 ? -1. : FMath::Clamp(Nivel,0.,7.);
    if (S>=6.13 && !RodopsinaLista())
    {
        E.Dato(TEXT("Disco del bastón"),TEXT("Faltan las coordenadas moleculares"),0xF6A46B);
        return;
    }
    const double RelojLocal=S>=6.999999 ? Reloj(Tiempo):0.;
    const int Paso=Fase(RelojLocal);
    const double Aprox=Acercamiento(RelojLocal);
    const FVector Vista=HaciaCamara(S);
    // Oscilación discreta de la apertura sin desplazar el limbo.
    const double Dilatacion=(.0118*FMath::Sin(Tiempo*.91)+.0028*FMath::Sin(Tiempo*1.41))*
                            Curva(S,.62,1.68)*Curva(S,3.09,2.64);
    int32 Nv[2]={}, Ni[2]={};
    for (const auto& B:M.Partes) if (Mostrar(B,S))
    {
        Nv[B.Capa]+=B.P.Num();
        Ni[B.Capa]+=IndicesDe(B,S).Num();
    }
    if (S>=6.13) for (const auto& B:Moleculas().Partes) if (MostrarDisco(B,S,Paso,Aprox))
    {
        Nv[B.Capa]+=B.P.Num();
        Ni[B.Capa]+=B.I.Num();
    }
    for (int32 J=0; J<2; ++J)
    {
        auto& G=E.Piel[J];
        const int32 Reserva=G.V.Num()+Nv[J]+(Nv[J]>0 ? 768:0);
        G.V.Reserve(Reserva); G.N.Reserve(Reserva); G.C.Reserve(Reserva);
        G.I.Reserve(G.I.Num()+Ni[J]+(Ni[J]>0 ? 1536:0));
    }
    for (const auto& B:M.Partes) if (Mostrar(B,S)) Agregar(E,B,S,Tiempo,Vista,Dilatacion);
    if (S>=6.13)
    {
        for (const auto& B:Moleculas().Partes) if (MostrarDisco(B,S,Paso,Aprox))
        {
            auto& G=E.Piel[B.Capa];
            const int32 Base=G.V.Num();
            Agregar(E,B,S,Tiempo,Vista,0.);
            if (Aprox>.001 && (B.Grupo==Cinta || B.Grupo==Discos))
            {
                for (int32 K=0; K<B.C.Num(); ++K)
                {
                    const FColor C=B.C[K];
                    G.C[Base+K]=Mezclar(C,FColor(2,5,9,C.A),.73*Aprox);
                }
            }
        }
    }
    LuzGuia(E,S,Tiempo);
    const int32 J=FMath::RoundToInt(S);
    if (S>=6.975 && (Aprox<.025 || Aprox>.98))
    {
        const int Etapa=Aprox>.98 ? (Paso>=2 ? 2:1) : (Paso>=2 ? 3:0);
        for (const auto& R:NombresRho)
            if (R.Nivel==Etapa) E.Rotulo(R.Lugar,R.Nombre,R.Lado,R.Altura,R.Color);
    }
    else if (FMath::Abs(S-J)<.22 && S<6.085)
    {
        for (const auto& R:Nombres)
            if (R.Nivel==J) E.Rotulo(R.Lugar,R.Nombre,R.Lado,R.Altura,R.Color);
    }
}
} // namespace AstraOjoFocal

