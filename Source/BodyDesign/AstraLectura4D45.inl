// Las coordenadas se aplican solo al rectángulo de la lámina. El modelo
// y la imagen publicada conservan procedencia y espacio independientes.
int FAstraCampo45::Lectura4D()const{
    if(!Datos||Visita||Angio||Vista==Coleccion||!Datos->Actas.IsValidIndex(Indice))return 0;
    auto& ficha=Datos->Actas[Indice];
    return Vista==ficha.Estacion?ficha.Orden4D:0;
}
bool FAstraCampo45::ElegirEstudio(A& a,int pagina){
    if(!Datos||Vista==Coleccion||Visita||Angio||Datos->Lecturas.IsEmpty())return false;
    if(pagina==0){
        for(int i=0;i<Datos->Actas.Num();i++){
            const auto& f=Datos->Actas[i];
            if(f.Estacion==Vista&&f.Orden4D==0){
                Indice=i;Zona4D=0;Cambio4D=-1.;
                Fuente=Lupa=Regiones=BuscarTexto=false;
                return true;
            }
        }
        return false;
    }
    if(const int* ind=Datos->Lecturas.Find(pagina)){
        int nueva=Datos->Actas[*ind].Estacion;
        Seleccionar(a,nueva,Campo);
        Indice=*ind;
        Zona4D=0;Cambio4D=-1.;
        return true;
    }
    return false;
}
namespace A45 {
struct FMirada4D {
    V Desde=V::ZeroVector,Hasta=V(1.),Foco=V::ZeroVector;
};
static FMirada4D Mirada(const C& c,const Foto& f){
    FMirada4D m;
    m.Foco=f.Marca;
    if(!c.Lectura4D())return m;
    if(f.Partes.IsValidIndex(c.Zona4D-1)){
        const auto& s=f.Partes[c.Zona4D-1];
        m.Desde=s.Minimo;m.Hasta=s.Maximo;m.Foco=s.Marca;
    }
    if(c.Cambio4D>=0.&&!c.Comprobar){
        double t=FMath::Clamp((c.Tiempo-c.Cambio4D)/.46,0.,1.);
        if(t<1.){
            t=t*t*(3.-2.*t);
            m.Desde=FMath::Lerp(c.InicioCorte,m.Desde,t);
            m.Hasta=FMath::Lerp(c.FinCorte,m.Hasta,t);
            // El aro señala solo una zona leída. No se interpola un blanco
            // de forma que parezca atravesar los tejidos de otro panel.
            m.Foco.Z*=FMath::Clamp((t-.88)/.12,0.,1.);
        }
    }
    return m;
}
}
bool FAstraCampo45::AmpliarDetalle(int zona){
    if(!Lectura4D()||zona<0||zona>Datos->Actas[Indice].Partes.Num())return false;
    const auto r=A45::Mirada(*this,Datos->Actas[Indice]);
    InicioCorte=r.Desde;FinCorte=r.Hasta;
    Cambio4D=Tiempo;
    Zona4D=zona;
    return true;
}
