#include "AstraVolumen45.inl"
#include "AstraTejido45.inl"
#include "AstraEpicardio45.inl"
#include "AstraEscena45.inl"
#include "AstraCorteEco45.inl"
namespace A45 {
static void Formar(FAstraCampo45& v,FAstraAtlas& a,V& centro,double& alto,double& giro,double& eleva){
    auto& e=a.E;
    const double t=v.Reloj;
    e.Id=TEXT("by_pared");
    if(v.Vista==C::Toracica){
        AstraParedVascular::Posterior(e,0.,t,false);
        centro=AstraParedVascular::Arteria(1,45.64);
        alto=6.85;giro=95.;eleva=-4.;
        e.Rotulo(AstraParedVascular::Arteria(1,46.02),TEXT("Torácica interna izq."),-1,.45,agua);
        e.Rotulo(AstraParedVascular::Rama(1,44.24,1.,.44),TEXT("Rama"),-1,-.45,ambar);
    }else{
        if(v.Campo){
            AstraInjerto::CampoDeTorax(e,t,v.Vista!=C::Coronaria,v.Vista==C::Puente);
            if(v.Vista==C::General)AstraAccesoTorax::HombroIzquierdo(e);
        }
        else if(v.Vista==C::Coronaria)AstraInjerto::AntesDeConectar(e,t);
        else{
            AstraInjerto::Construir(e,5,.36,t,centro,alto,giro,eleva);
            if(v.Vista==C::General)AstraAccesoTorax::HombroIzquierdo(e);
        }
        e.Rotulos.Reset();
        if(v.Vista==C::General){
            centro=V(1.85,6.51,47.73);alto=23.1;giro=-88.;eleva=6.;
            e.Rotulo(AstraParedVascular::Arteria(1,57.2),TEXT("Subclavia izquierda"),1,-1.82,ambar);
            double radio=0.;
            e.Rotulo(AstraInjerto::RecorridoMamaria(AstraCircuitoPuente::Contraccion(t),0.,.60,radio),TEXT("Arteria del puente"),1,.06,agua);
            e.Rotulo(AstraInjerto::PuntoDA(t,7.2),TEXT("Unión"),1,-.53,agua);
        }else{
            centro=AstraInjerto::PuntoDA(t,6.42)+V(-.29,.25,.26);
            alto=6.93;giro=-120.;eleva=14.;
            e.Rotulo(AstraInjerto::PuntoDA(t,5.275),TEXT("Descendente anterior"),1,.47,ambar);
            if(v.Vista==C::Puente)e.Rotulo(AstraInjerto::PuntoDA(t,7.2),TEXT("Unión"),1,-.41,agua);
        }
    }
    v.Sitio=centro;
    if(v.Campo)Escena(v,e);
    if(v.Vista==C::Puente)CampoEco(v,e,centro,alto,giro,eleva);
}
}
void FAstraCampo45::GuardarCamara(A& a,V ojo,V frente,V derecha,V arriba,double focal){
    Ojo=ojo;Frente=frente;Derecha=derecha;Arriba=arriba;Focal=focal;
}
void FAstraCampo45::Modelo(A& a,V& centro,double& alto,double& giro,double& eleva){
    auto& o=*a.Operacion;
    o.PW=o.An*(Vista==Coleccion&&!Angio?.504:.647);o.PH=o.Al-184.;
    o.PX=o.PW*.5;o.PY=o.PH*.5+86.;
    if(Angio)Angio->Formar(*this,a,centro,alto,giro,eleva);
    else if(Visita&&Recorrido>=0.){
        a.E.Id=TEXT("by_pared");
        int k=FMath::FloorToInt32(Recorrido);
        AstraQuirofano::Trayecto(a.E,k,Recorrido-k,Reloj,centro,alto,giro,eleva);
    }else if(Vista==Coleccion&&Datos->Actas.IsValidIndex(Indice)){
        auto& z=Datos->Actas[Indice];auto& e=a.E;
        if((A45::AdmiteTC(z)||z.Id.StartsWith(TEXT("ex")))&&AstraInjerto::BifurcacionIzquierda(e,z.Pieza,Entorno,ConMarcas)){
            const bool tronco=z.Pieza==1139;
            if(tronco){
                centro=Entorno?V(3.59,2.,46.6):V(2.9,2.,47.77);
                alto=Entorno?7.19:2.08;giro=Entorno?-142.:-103.;eleva=22.;
            }else{
                centro=V(4.94,3.5,43.95);
                alto=13.63;giro=-130.;eleva=18.;
            }
            Sitio=centro;
            return;
        }
        e.Organos.Add(z.Pieza);
        if(Entorno)e.Organos.Append(z.Entorno);
        centro=z.Centro;alto=FMath::Max(2.4,z.Tam.GetMax()*(Entorno?1.75:1.23));giro=z.Giro;eleva=z.Elev;
        if(ConMarcas&&Datos->Superficie.Contains(z.Pieza))e.Rotulo(Datos->Superficie[z.Pieza],Datos->Rotulo.FindRef(z.Pieza),1,.31,0x6FE2D3);
    }else A45::Formar(*this,a,centro,alto,giro,eleva);
    if(!ConMarcas)a.E.Rotulos.Reset();
}
void FAstraCampo45::MoverPunta(A& a,U pos,bool inicio){
    using namespace A45;
    if(!Separador||Focal<=1.||(!inicio&&!EnContacto))return;
    const auto& o=*a.Operacion;
    const V r=Frente+Derecha*((pos.X-o.An*.5)/Focal)+Arriba*((.5*o.Al-pos.Y)/Focal);
    double div=r|Normal;
    if(div>-.20)return;
    auto& sim=*Separador;
    Paso45 seccion(Vista==Toracica,Reloj);
    const V q=Ojo+r*(((Sitio+Normal*.37-Ojo)|Normal)/div);
    double mejor=1.e5,fr=.5;
    for(int j=0;j<=96;j++){
        const double u=j/96.;
        const double dif=FMath::Abs(seccion.Centro(u).Z-q.Z);
        if(dif<mejor){mejor=dif;fr=u;}
    }
    double delta=(q-seccion.Centro(fr))|seccion.x;
    if(inicio){
        if(fr<.089||fr>.911||FMath::Abs(delta)>(Vista==Toracica?2.27:1.83))return;
        sim.Demo=false;sim.X=0.;sim.Origen=delta;sim.Punto=sim.U=fr;
        sim.Punta=V::ZeroVector;sim.Lado=delta>0.?1:0;
        EnContacto=true;return;
    }
    double dx=delta-sim.Origen;
    if(FMath::Abs(dx)<.023)return;
    if(sim.X==0.)sim.Guardar();
    sim.X=dx;sim.Lado=dx>0.?1:0;
    sim.U=FMath::Clamp(fr,.12,.88);
    sim.Deseo(sim.U,Sat(FMath::Abs(dx)/.99),sim.Lado);
}
void FAstraCampo45::Rehacer(int accion){
    if(!Separador||(Vista!=Toracica&&Vista!=Coronaria))return;
    auto& sim=*Separador;EnContacto=false;sim.Demo=false;
    if(accion<0){
        if(!sim.Estados.IsEmpty())sim.Pedido=sim.Estados.Pop();
        else sim.Pedido=FCubierta45{};
        return;
    }
    sim.Guardar();sim.Pedido=FCubierta45{};
    if(accion>0){
        sim.Comienza=Tiempo;sim.Demo=true;
        if(Comprobar){
            for(int i=0;i<=110;i++)sim.Ampliar(.05*i);
            sim.Comienza-=5.50;
        }
    }
}
