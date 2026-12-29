#pragma once
#include "AstraEnParalelo.h"
#include "Camera/CameraComponent.h"
#include "Math/RotationMatrix.h"

// Conserva en el centro del panel un punto 3D. Los destinos están en el
// espacio del mundo y la altura solicitada en las mismas unidades.
namespace AstraEncuadre {
using V=FVector;
inline void Iniciar(FAstraAtlas& a){
    auto& v=*a.Vista;
    if(!v.Preparado){v.CapaPrevia=a.Malla.IsValid()&&a.Malla->IsVisible();v.Preparado=true;}
    for(int i=0;i<10;i++){
        if(a.S[i].IsValid())a.S[i]->SetVisibility(false);
        if(a.G[i].IsValid())a.G[i]->SetVisibility(false);
    }
}
inline void Subir(FAstraAtlas& a){
    if(a.Malla.IsValid()){
        for(int k=0;k<2;++k)a.E.Piel[k].Subir(a.Malla.Get(),k);
        a.Malla->SetVisibility(true);
    }
}
inline void Apuntar(FAstraAtlas& a,FAstraParalelo& d,double ancho,V punto,double anchoReal,double altoReal,double angulo=-90.,double alt=0.,double dy=0.){
    FRotator rot(-FMath::Clamp(alt+d.Eleva,-83.,83.),angulo+d.Giro,0.);
    const FRotationMatrix mat(rot);
    d.Frente=rot.Vector();d.Derecha=mat.GetScaledAxis(EAxis::Y);d.Arriba=mat.GetScaledAxis(EAxis::Z);
    d.Focal=a.Ancho*.5/FMath::Tan(FMath::DegreesToRadians(a.Cam->GetCameraComponent()->FieldOfView*.5));
    const double dx=(ancho-a.Ancho)*.5/d.Focal;
    const double h=a.Alto-420.;
    const double dist=FMath::Max(4.,d.Focal*FMath::Max(anchoReal/(ancho-74.),altoReal/h)/d.Zoom);
    d.Pos=punto-(d.Frente+d.Derecha*dx+d.Arriba*((28.-dy)/d.Focal))*dist;
    a.Cam->SetActorLocationAndRotation(d.Pos,rot);
}
inline FVector2D Proyectar(const FAstraParalelo& d,const FAstraPintor& p,V pt){
    const auto q=pt-d.Pos;const double z=q|d.Frente;
    if(z<.1)return FVector2D(-180.,-180.);
    return FVector2D(p.W*.5+(q|d.Derecha)*d.Focal/z,p.H*.5-(q|d.Arriba)*d.Focal/z);
}
}
