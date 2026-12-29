#include "AstraDorsal.h"
#include "AstraVolumen.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include <cmath>
#include <cstring>

// BodyParts3D, © The Database Center for Life Science licensed under CC Attribution 4.0 International.
// Edición 3.0. FMA13358 y FMA13359, registro, separación, remallado e iluminación de Anatomy Astra.
// Véase la procedencia y las limitaciones del suplemento antes de mostrarlo.
namespace AstraDorsal
{
namespace DatosDorsal
{
struct FLado
{
    TArray<FVector> Vertices, Normales;
    TArray<FColor> Tintes;
    TArray<int32> Indices;
    FVector Punto = FVector::ZeroVector;
    FVector NormalPunto = FVector::ZeroVector;
};

struct FLector
{
    const TArray<uint8>& Bytes;
    int32 Pos = 0;
    bool Correcto = true;

    template <class T> T Lee()
    {
        T Valor{};
        if (!Correcto || Pos < 0 || Pos > Bytes.Num() - int32(sizeof(T)))
        {
            Correcto = false;
            return Valor;
        }
        std::memcpy(&Valor, Bytes.GetData() + Pos, sizeof(T));
        Pos += int32(sizeof(T));
        return Valor;
    }

    FVector Vector()
    {
        const float X = Lee<float>();
        const float Y = Lee<float>();
        const float Z = Lee<float>();
        if (!std::isfinite(X) || !std::isfinite(Y) || !std::isfinite(Z))
        {
            Correcto = false;
            return FVector::ZeroVector;
        }
        return FVector(X, Y, Z);
    }
};

static bool PosicionValida(const FVector& P, int32 Lado)
{
    const double Lateral = Lado ? P.X : -P.X;
    return Lateral > 0. && Lateral < 26. && P.Y > -20. && P.Y < 5. && P.Z > 2. && P.Z < 58.;
}

static bool NormalValida(const FVector& N)
{
    return FMath::Abs(N.SizeSquared() - 1.) < .002;
}

static bool LeerLado(FLector& R, FLado& Salida, int32 Lado)
{
    const uint32 Orden = R.Lee<uint32>();
    const uint32 Fma = R.Lee<uint32>();
    const uint32 NV = R.Lee<uint32>();
    const uint32 NT = R.Lee<uint32>();
    if (!R.Correcto || Orden != uint32(Lado) || Fma != uint32(13358 + Lado) ||
        NV < 3 || NV > 80000 || NT < 1 || NT > 140000)
        return false;
    const int64 Necesarios = 24 + int64(NV)*28 + int64(NT)*12;
    if (Necesarios > int64(R.Bytes.Num() - R.Pos))
        return false;

    Salida.Punto = R.Vector();
    Salida.NormalPunto = R.Vector();
    if (!R.Correcto || !PosicionValida(Salida.Punto, Lado) || !NormalValida(Salida.NormalPunto))
        return false;

    Salida.Vertices.Reserve(int32(NV));
    Salida.Normales.Reserve(int32(NV));
    Salida.Tintes.Reserve(int32(NV));
    for (uint32 J = 0; J < NV; ++J)
    {
        const FVector P = R.Vector();
        const FVector N = R.Vector();
        const uint8 Rojo = R.Lee<uint8>();
        const uint8 Verde = R.Lee<uint8>();
        const uint8 Azul = R.Lee<uint8>();
        const uint8 Clase = R.Lee<uint8>();
        if (!R.Correcto || !PosicionValida(P, Lado) || !NormalValida(N) || Clase != 242)
            return false;
        Salida.Vertices.Add(P);
        Salida.Normales.Add(N);
        Salida.Tintes.Add(FColor(Rojo, Verde, Azul, Clase));
    }
    Salida.Indices.Reserve(int32(NT)*3);
    for (uint32 J = 0; J < NT; ++J)
    {
        const uint32 A = R.Lee<uint32>();
        const uint32 B = R.Lee<uint32>();
        const uint32 C = R.Lee<uint32>();
        if (!R.Correcto || A >= NV || B >= NV || C >= NV || A == B || B == C || C == A)
            return false;
        const FVector& P = Salida.Vertices[int32(A)];
        const FVector Cruz = FVector::CrossProduct(Salida.Vertices[int32(B)] - P, Salida.Vertices[int32(C)] - P);
        if (Cruz.SizeSquared() <= 1.e-18)
            return false;
        // El archivo y el OBJ usan el orden matemático exterior. FAstraPiel::Cara invierte B y C.
        Salida.Indices.Add(int32(A));
        Salida.Indices.Add(int32(B));
        Salida.Indices.Add(int32(C));
    }
    return true;
}

struct FSuplemento
{
    FLado Lados[2];
    bool Valido = false;
    FSuplemento()
    {
        TArray<uint8> Bin;
        if (!FFileHelper::LoadFileToArray(Bin, *AstraDatos::Ruta(TEXT("origenes/dorsal_complemento.bin"))) ||
            Bin.Num() < 28 || Bin.Num() > 8*1024*1024 || std::memcmp(Bin.GetData(), "ASTRDORS", 8) != 0)
            return;
        FLector R{Bin, 8, true};
        const uint32 Version = R.Lee<uint32>();
        const uint32 Mitades = R.Lee<uint32>();
        const uint32 TamVertice = R.Lee<uint32>();
        const uint32 BytesCarga = R.Lee<uint32>();
        const uint32 Control = R.Lee<uint32>();
        if (!R.Correcto || Version != 1 || Mitades != 2 || TamVertice != 28 ||
            BytesCarga != uint32(Bin.Num() - R.Pos) || FCrc::MemCrc32(Bin.GetData() + R.Pos, int32(BytesCarga)) != Control)
            return;
        if (!LeerLado(R, Lados[0], 0) || !LeerLado(R, Lados[1], 1) || R.Pos != Bin.Num())
            return;
        Valido = true;
    }
};

static const FSuplemento& Datos()
{
    static const FSuplemento Cache;
    return Cache;
}

static void Agregar(FAstraPiel& D, const FLado& M)
{
    const int32 Inicio = D.V.Num();
    D.V.Append(M.Vertices);
    D.N.Append(M.Normales);
    D.C.Append(M.Tintes);
    D.I.Reserve(D.I.Num() + M.Indices.Num());
    for (int32 J = 0; J < M.Indices.Num(); J += 3)
        D.Cara(Inicio + M.Indices[J], Inicio + M.Indices[J + 1], Inicio + M.Indices[J + 2]);
}
}

bool Disponible()
{
    return DatosDorsal::Datos().Valido;
}

FVector Ancla(bool Izquierdo)
{
    const auto& B = DatosDorsal::Datos();
    return B.Valido ? B.Lados[Izquierdo ? 1 : 0].Punto : FVector::ZeroVector;
}

FVector Normal(bool Izquierdo)
{
    const auto& B = DatosDorsal::Datos();
    return B.Valido ? B.Lados[Izquierdo ? 1 : 0].NormalPunto : FVector::ZeroVector;
}

void Construir(FAstraDibujo& E, bool Izquierdo, bool Derecho)
{
    if (!Izquierdo && !Derecho)
        return;
    const auto& B = DatosDorsal::Datos();
    if (!B.Valido)
        return;
    if (Derecho)
        DatosDorsal::Agregar(E.Piel[0], B.Lados[0]);
    if (Izquierdo)
        DatosDorsal::Agregar(E.Piel[0], B.Lados[1]);
}
}
