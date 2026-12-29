#pragma once
// Anatomy Astra | ENaC humano, PDB 6BQN / EMD-7130. Véase LEEME.md.
// Unidades locales en Å. +Z exterior. Frente desde +Y. El giro es rígido.
#include "AstraVolumen.h"
#include "Serialization/MemoryReader.h"

namespace AstraCanalENaC
{
inline uint32 Color(int32 Subunidad, bool SinAsignar = false)
{
    // A = α, B = β, C = γ. El tono apagado identifica los tramos UNK.
    static constexpr uint32 Exterior[] = {0x68C7BDu, 0xE89E64u, 0xB490E6u};
    static constexpr uint32 Membrana[] = {0x8AACADu, 0xBAA190u, 0xA59CB5u};
    if (Subunidad < 0 || Subunidad > 2) return 0xBFCAD2u;
    return SinAsignar ? Membrana[Subunidad] : Exterior[Subunidad];
}

namespace Detalle
{
constexpr int32 NX = 109, NY = 33, NZ = 145;
constexpr int32 X0 = -50, Y0 = -16, Z0 = -32;
constexpr int32 XLocal = -(X0+NX-1); // -58 Å tras pasar al sistema zurdo de Unreal.
constexpr int32 Divisor = 1024;
constexpr double Contorno = 2.8;

struct FVertice
{
    float X, Y, Z, NXv, NYv, NZv, Luz;
    FVector Posicion() const { return FVector(X, Y, Z); }
    FVector Normal() const { return FVector(NXv, NYv, NZv); }
};
static_assert(sizeof(FVertice) == 28, "Formato del canal ENaC");

struct FSuperficie
{
    TArray<FVertice> V;
    TArray<uint16> I;
};
struct FTramo
{
    int32 Cadena = 0, Primero = 0;
    bool SinAsignar = false;
    TArray<FVector> CA;
    FSuperficie Nivel[2];
};
struct FDatos
{
    bool Listo = false;
    FVector Etiquetas[3];
    FTramo Tramos[15];
    TArray<int16> Mapa;

    FDatos()
    {
        // Destino Win64. Cabecera de 16 bytes seguida por un bloque little endian.
        TArray<uint8> Datos;
        if (!FFileHelper::LoadFileToArray(Datos, *AstraDatos::Ruta(TEXT("origenes/canal_enac.bin")))) return;
        if (Datos.Num() <= 1100000 || Datos.Num() >= 4000000 ||
            FMemory::Memcmp(Datos.GetData(), "ASTENAC1", 8) != 0) return;
        uint32 Cab[2];
        FMemory::Memcpy(Cab, Datos.GetData()+8, 8);
        if (Cab[0] != uint32(Datos.Num()-16)) return;
        uint32 Huella = 2166136261u;
        for (int32 I = 16; I < Datos.Num(); ++I) Huella = (Huella ^ uint32(Datos[I])) * 16777619u;
        if (Huella != Cab[1]) return;
        FMemoryReader R(Datos, true);
        R.Seek(16);
        auto Leer = [&R](void* Destino, int64 N) -> bool
        {
            if (R.IsError() || N < 0 || R.TotalSize()-R.Tell() < N) return false;
            R.Serialize(Destino, N);
            return !R.IsError();
        };
        auto Punto = [&Leer](FVector& Destino) -> bool
        {
            float A[3];
            if (!Leer(A, 12)) return false;
            // Del marco diestro del depósito al marco zurdo del motor. Se conserva +Z.
            Destino = FVector(-A[0], A[1], A[2]);
            return !Destino.ContainsNaN() && Destino.GetAbsMax() < 140.;
        };
        for (auto& P : Etiquetas) if (!Punto(P)) return;
        static constexpr int32 Primeros[] = {78,111,183,223,546,48,73,136,179,516,49,78,154,200,525};
        static constexpr int32 Cantidades[] = {29,54,8,321,27,25,57,33,337,27,29,52,10,325,27};
        for (int32 J = 0; J < 15; ++J)
        {
            auto& T = Tramos[J];
            int32 A[4];
            if (!Leer(A, 16) || A[0] != J/5 || A[1] != int32(J%5 == 0 || J%5 == 4) ||
                A[2] != Primeros[J] || A[3] != Cantidades[J]) return;
            T.Cadena = A[0];
            T.SinAsignar = A[1] != 0;
            T.Primero = A[2];
            T.CA.Reserve(A[3]);
            for (int32 K = 0; K < A[3]; ++K)
            {
                FVector P;
                if (!Punto(P)) return;
                if (K > 0)
                {
                    const double D = (P-T.CA.Last()).Size();
                    if (!(D > 3.6 && D < 4.)) return;
                }
                T.CA.Add(P);
            }
            for (auto& M : T.Nivel)
            {
                int32 N[2];
                if (!Leer(N, 8) || N[0] < 12 || N[0] > 6000 || N[1] < 20 || N[1] > 12000) return;
                M.V.SetNumUninitialized(N[0]);
                M.I.SetNumUninitialized(3*N[1]);
                if (!Leer(M.V.GetData(), 28LL*N[0]) || !Leer(M.I.GetData(), 6LL*N[1])) return;
                for (auto& V : M.V)
                {
                    V.X = -V.X;
                    V.NXv = -V.NXv;
                    if (V.Posicion().ContainsNaN() || V.Posicion().GetAbsMax() >= 140. ||
                        !(FMath::Abs(V.Normal().SizeSquared()-1.) < .0002) ||
                        !(V.Luz >= .5f && V.Luz <= 1.f)) return;
                }
                for (int32 I = 0; I < M.I.Num(); I += 3)
                {
                    const int32 X = M.I[I], Y = M.I[I+1], Z = M.I[I+2];
                    if (X >= N[0] || Y >= N[0] || Z >= N[0] || X == Y || X == Z || Y == Z) return;
                    // La inversión de X exige invertir también el sentido de cada cara.
                    Swap(M.I[I+1], M.I[I+2]);
                }
            }
        }
        int32 Bloque[8];
        static constexpr int32 Esperado[] = {X0, Y0, Z0, NX, NY, NZ, Divisor, 2800};
        if (!Leer(Bloque, 32) || FMemory::Memcmp(Bloque, Esperado, 32) != 0) return;
        Mapa.SetNumUninitialized(NX*NY*NZ);
        if (!Leer(Mapa.GetData(), 2LL*Mapa.Num()) || R.Tell() != R.TotalSize()) return;
        for (int16 S : Mapa) if (S <= -7*Divisor || S >= 19*Divisor) return;
        for (int32 I = 0; I < Mapa.Num(); I += NX)
            for (int32 J = 0; J < NX/2; ++J) Swap(Mapa[I+J], Mapa[I+NX-1-J]);
        Listo = true;
    }
};

inline const FDatos& Obtener()
{
    static const FDatos Datos;
    return Datos;
}
inline bool TransformacionValida(const FVector& Centro, double Escala, const FRotator& Rot)
{
    return !Centro.ContainsNaN() && !Rot.ContainsNaN() && Escala > 1.e-5 && Escala < 1.e6;
}
inline void Reservar(FAstraPiel& P, int32 V, int32 I)
{
    P.V.Reserve(P.V.Num()+V);
    P.N.Reserve(P.N.Num()+V);
    P.C.Reserve(P.C.Num()+V);
    P.I.Reserve(P.I.Num()+I);
}
} // Detalle

inline bool Disponible() { return Detalle::Obtener().Listo; }

inline FVector Ancla(int32 Subunidad, FVector Centro, double Escala, FRotator Rot = FRotator::ZeroRotator)
{
    const auto& D = Detalle::Obtener();
    if (!D.Listo || Subunidad < 0 || Subunidad > 2 ||
        !Detalle::TransformacionValida(Centro, Escala, Rot)) return Centro;
    return Centro + Rot.RotateVector(D.Etiquetas[Subunidad]*Escala);
}

// Máscara de bits. 1 = α, 2 = β, 4 = γ, 7 = las tres. Centro es el origen en la membrana.
inline bool Dibujar(FAstraDibujo& E, FVector Centro, double Escala,
                    FRotator Rot = FRotator::ZeroRotator, bool Compacto = false, int32 Mascara = 7)
{
    const auto& D = Detalle::Obtener();
    if (!D.Listo || (Mascara & 7) == 0 || !Detalle::TransformacionValida(Centro, Escala, Rot)) return false;
    const FQuat Q = Rot.Quaternion();
    auto& P = E.Piel[E.Capa];
    int32 NV = 0, NI = 0;
    for (const auto& T : D.Tramos)
    {
        if (!(Mascara & (1 << T.Cadena))) continue;
        const auto& M = T.Nivel[Compacto ? 1 : 0];
        NV += M.V.Num();
        NI += M.I.Num();
    }
    Detalle::Reservar(P, NV, NI);
    for (const auto& T : D.Tramos)
    {
        if (!(Mascara & (1 << T.Cadena))) continue;
        const auto& M = T.Nivel[Compacto ? 1 : 0];
        const FLinearColor Base = AstraColor(Color(T.Cadena, T.SinAsignar));
        const int32 Inicio = P.V.Num();
        for (const auto& V : M.V)
        {
            FLinearColor C = Base * V.Luz;
            C.A = 1.f;
            P.Vertice(Centro+Q.RotateVector(V.Posicion())*Escala, Q.RotateVector(V.Normal()), C.ToFColor(false));
        }
        // FAstraPiel::Cara adapta el sentido de la cara al motor.
        for (int32 I = 0; I < M.I.Num(); I += 3)
            P.Cara(Inicio+M.I[I], Inicio+M.I[I+1], Inicio+M.I[I+2]);
    }
    return true;
}

inline bool DibujarTrazo(FAstraDibujo& E, FVector Centro, double Escala,
                         FRotator Rot = FRotator::ZeroRotator, int32 Mascara = 7)
{
    const auto& D = Detalle::Obtener();
    if (!D.Listo || (Mascara & 7) == 0 || !Detalle::TransformacionValida(Centro, Escala, Rot)) return false;
    const FQuat Q = Rot.Quaternion();
    TArray<FVector> Puntos;
    Puntos.Reserve(337);
    for (const auto& T : D.Tramos)
    {
        if (!(Mascara & (1 << T.Cadena))) continue;
        Puntos.Reset();
        for (const FVector& V : T.CA) Puntos.Add(Centro+Q.RotateVector(V)*Escala);
        // Cada llamada queda separada en las zonas sin coordenadas y en los límites de UNK.
        E.Tubo(Puntos, Escala*(T.SinAsignar ? .56 : .81), Color(T.Cadena, T.SinAsignar), 8);
    }
    return true;
}

namespace Detalle
{
inline FColor Tono(int16 Senal)
{
    // Intensidad en unidades del mapa, con saturación sólo en la rampa de color.
    // La curva dorada se obtiene del valor sin saturar.
    struct FRampa
    {
        FColor C[4097];
        FRampa()
        {
            constexpr float Clave[] = {-2.f, 0.f, 2.8f, 6.3f, 9.5f, 14.f};
            const FLinearColor Paleta[] = {
                AstraColor(0x061021), AstraColor(0x0D243C), AstraColor(0x236279),
                AstraColor(0x34B5B5), AstraColor(0xAAE7D6), AstraColor(0xFFF9DD)
            };
            for (int32 I = 0; I <= 4096; ++I)
            {
                const float X = float(I)/256.f - 2.f;
                int32 K = 0;
                while (K < 4 && X > Clave[K+1]) ++K;
                const float F = (X-Clave[K])/(Clave[K+1]-Clave[K]);
                C[I] = (Paleta[K]*(1.f-F)+Paleta[K+1]*F).ToFColor(false);
            }
        }
    };
    static const FRampa Rampa;
    return Rampa.C[FMath::Clamp((int32(Senal)+2048+2)/4, 0, 4096)];
}

inline void Segmento(FAstraPiel& P, FVector A, FVector B, const FVector& N, double Escala, FColor ColorLinea)
{
    const FVector Delta = B-A;
    const double Longitud = Delta.Size();
    if (Longitud < .00001 * Escala) return;
    const FVector W = (N ^ Delta) * (.115*Escala/Longitud);
    const FVector Frente = N * (.10*Escala);
    A += Frente;
    B += Frente;
    const int32 K = P.V.Num();
    P.Vertice(A-W, N, ColorLinea);
    P.Vertice(B-W, N, ColorLinea);
    P.Vertice(A+W, N, ColorLinea);
    P.Vertice(B+W, N, ColorLinea);
    P.Cara(K, K+1, K+2);
    P.Cara(K+2, K+1, K+3);
}

inline void Marca(FAstraPiel& P, FVector Centro, const FVector& X, const FVector& Z,
                  const FVector& N, FColor ColorAnillo)
{
    // El diámetro del anillo facilita la lectura y carece de significado atómico.
    constexpr int32 Lados = 14;
    const int32 Base = P.V.Num();
    const FColor Borde = AstraColor(0x061021).ToFColor(false);
    for (int32 I = 0; I < Lados; ++I)
    {
        const double A = 2.*UE_DOUBLE_PI*double(I)/Lados;
        const FVector R = X*FMath::Cos(A)+Z*FMath::Sin(A);
        P.Vertice(Centro+R*.44, N, Borde);
        P.Vertice(Centro+R*.65, N, ColorAnillo);
        P.Vertice(Centro+R*1.00, N, ColorAnillo);
        P.Vertice(Centro+R*1.21, N, Borde);
    }
    for (int32 I = 0; I < Lados; ++I)
    {
        for (int32 J = 0; J < 3; ++J)
        {
            const int32 A = Base+4*I+J, B = Base+4*((I+1)%Lados)+J;
            P.Cara(A, B, A+1);
            P.Cara(A+1, B, B+1);
        }
    }
}
} // Detalle

// Plano seleccionado en Å. Los cortes están remuestreados cada 1 Å.
inline int32 PlanoY(double Y)
{
    return FMath::IsFinite(Y) ? FMath::RoundToInt(FMath::Clamp(Y, -16., 16.)) : 0;
}

// Corte frontal XZ de EMD-7130. Cámara recomendada desde +Y, yaw -90° sin rotación.
// Marcas señala los Cα a ±0,665 Å. Curva dibuja el nivel 2,8 indicado por los autores.
inline bool DibujarMapa(FAstraDibujo& E, FVector Centro, double Escala,
                        FRotator Rot = FRotator::ZeroRotator, double Y = 0.,
                        bool Marcas = true, bool Curva = true)
{
    const auto& D = Detalle::Obtener();
    if (!D.Listo || !Detalle::TransformacionValida(Centro, Escala, Rot)) return false;
    constexpr int32 Ancho = Detalle::NX, Alto = Detalle::NZ;
    const int32 Plano = PlanoY(Y);
    const int16* S = D.Mapa.GetData() + (Plano-Detalle::Y0)*Ancho*Alto;
    auto& P = E.Piel[E.Capa];
    const int32 Base = P.V.Num();
    const FQuat Q = Rot.Quaternion();
    const FVector X = Q.RotateVector(FVector::ForwardVector)*Escala;
    const FVector N = Q.RotateVector(FVector::RightVector);
    const FVector Z = Q.RotateVector(FVector::UpVector)*Escala;
    const FVector Origen = Centro + X*double(Detalle::XLocal) + N*(Plano*Escala) + Z*double(Detalle::Z0);
    Detalle::Reservar(P, Ancho*Alto + (Curva ? 10500 : 0) + (Marcas ? 3300 : 0),
                      (Ancho-1)*(Alto-1)*6 + (Curva ? 15750 : 0) + (Marcas ? 14900 : 0));
    for (int32 Fila = 0; Fila < Alto; ++Fila)
    {
        const FVector Comienzo = Origen + Z*double(Fila);
        for (int32 Columna = 0; Columna < Ancho; ++Columna)
            P.Vertice(Comienzo + X*double(Columna), N, Detalle::Tono(S[Fila*Ancho+Columna]));
    }

    const FColor Dorado = AstraColor(0xFBD086).ToFColor(false);
    auto Triangulo = [&](int32 A, int32 B, int32 C)
    {
        P.Cara(Base+A, Base+B, Base+C);
        if (!Curva) return;
        constexpr double U = Detalle::Contorno * Detalle::Divisor;
        const bool Va = S[A] >= U, Vb = S[B] >= U, Vc = S[C] >= U;
        if (Va == Vb && Vb == Vc) return;
        // El vértice A queda del lado opuesto al par BC. Se interpola en las aristas.
        if (Va == Vb) Swap(A,C);
        else if (Va == Vc) Swap(A,B);
        const FVector P0 = P.V[Base+A];
        const FVector P1 = P0 + (P.V[Base+B]-P0)*((U-S[A])/double(S[B]-S[A]));
        const FVector P2 = P0 + (P.V[Base+C]-P0)*((U-S[A])/double(S[C]-S[A]));
        Detalle::Segmento(P, P1, P2, N, Escala, Dorado);
    };
    for (int32 Fila = 0; Fila < Alto-1; ++Fila)
    {
        for (int32 Columna = 0; Columna < Ancho-1; ++Columna)
        {
            const int32 I = Fila*Ancho + Columna;
            Triangulo(I, I+Ancho, I+1);
            Triangulo(I+1, I+Ancho, I+Ancho+1);
        }
    }
    if (Marcas)
    {
        for (const auto& T : D.Tramos)
        {
            const FColor C = AstraColor(Color(T.Cadena, T.SinAsignar)).ToFColor(false);
            for (const FVector& A : T.CA)
            {
                if (FMath::Abs(A.Y-double(Plano)) > .665) continue;
                const FVector Punto = Centro + X*A.X + Z*A.Z + N*((Plano+.24)*Escala);
                Detalle::Marca(P, Punto, X, Z, N, C);
            }
        }
    }
    return true;
}
} // AstraCanalENaC

