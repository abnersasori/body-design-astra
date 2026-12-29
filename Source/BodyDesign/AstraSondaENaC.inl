#pragma once
// Extensión opcional. Usar después de DibujarMapa en la misma escena.
#include "AstraCanalENaC.inl"

namespace AstraCanalENaC
{
// Índices físicos enteros en Å del marco de Unreal. Conserva el signo de la señal.
inline bool Muestra(int32 X, int32 Y, int32 Z, double& Valor)
{
    const auto& D = Detalle::Obtener();
    if (!D.Listo || X < Detalle::XLocal || X >= Detalle::XLocal+Detalle::NX ||
        Y < Detalle::Y0 || Y >= Detalle::Y0+Detalle::NY ||
        Z < Detalle::Z0 || Z >= Detalle::Z0+Detalle::NZ) return false;
    const int32 I = ((Y-Detalle::Y0)*Detalle::NZ+(Z-Detalle::Z0))*Detalle::NX + (X-Detalle::XLocal);
    Valor = double(D.Mapa[I])/double(Detalle::Divisor);
    return true;
}

// La mira ocupa la capa de anotación delante del corte. El centro permanece visible.
// El ejemplo documentado usa X=0, Z=68 y tres valores de Y, a -12, 0 y +12 Å.
inline bool Sonda(FAstraDibujo& E, FVector Centro, double Escala, FRotator Rot,
                  double Y, double& Valor, int32 X = 0, int32 Z = 68)
{
    const int32 Plano = PlanoY(Y);
    if (!Detalle::TransformacionValida(Centro, Escala, Rot) || !Muestra(X, Plano, Z, Valor)) return false;
    const FQuat Q = Rot.Quaternion();
    const FVector N = Q.RotateVector(FVector::RightVector);
    const FVector Horizontal = Q.RotateVector(FVector::ForwardVector)*Escala;
    const FVector Vertical = Q.RotateVector(FVector::UpVector)*Escala;
    const FVector O = Centro + Horizontal*double(X) + Vertical*double(Z) + N*((Plano+.39)*Escala);
    auto& P = E.Piel[E.Capa];
    constexpr int32 Pasos = 40;
    Detalle::Reservar(P, 2*(Pasos*2+4*4), 2*(Pasos*6+4*6));
    for (int32 Capa = 0; Capa < 2; ++Capa)
    {
        const FColor Tinta = AstraColor(Capa ? 0xFBD086u : 0x061021u).ToFColor(false);
        const double Ancho = Capa ? .18 : .46;
        const FVector Origen = O + N*(Escala*.11*double(Capa));
        const int32 Base = P.V.Num();
        for (int32 I = 0; I < Pasos; ++I)
        {
            const double Angulo = 2.*UE_DOUBLE_PI*double(I)/Pasos;
            const FVector R = Horizontal*FMath::Cos(Angulo) + Vertical*FMath::Sin(Angulo);
            P.Vertice(Origen+R*(4.4-Ancho), N, Tinta);
            P.Vertice(Origen+R*(4.4+Ancho), N, Tinta);
        }
        for (int32 I = 0; I < Pasos; ++I)
        {
            const int32 A = Base+2*I, B = Base+2*((I+1)%Pasos);
            P.Cara(A, B, A+1);
            P.Cara(A+1, B, B+1);
        }
        const FVector Direcciones[] = {Horizontal, Vertical, -Horizontal, -Vertical};
        for (const auto& Dir : Direcciones)
        {
            const FVector W = (N ^ Dir)*Ancho;
            const FVector Cerca = Origen + Dir*1.95;
            const FVector Lejos = Origen + Dir*7.1;
            const int32 K = P.V.Num();
            P.Vertice(Cerca-W, N, Tinta);
            P.Vertice(Lejos-W, N, Tinta);
            P.Vertice(Cerca+W, N, Tinta);
            P.Vertice(Lejos+W, N, Tinta);
            P.Cara(K, K+1, K+2);
            P.Cara(K+2, K+1, K+3);
        }
    }
    return true;
}
} // AstraCanalENaC

