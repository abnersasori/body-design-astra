// Los antecedentes guardan parámetros de estudio, nunca una copia de las texturas o del audio largo.
FCardio::FVisita FCardio::Guardar(const D& d)const{
    FVisita v;
    v.Punto=static_cast<const FAstraPuntoCardio&>(*this);
    v.Punto.Parado=ConHoja?ParadoAnterior:Parado;
    v.Punto.Capa=-1;
    v.Giro=d.Giro;v.Elevacion=d.Elevacion;
    v.Libre=d.Libro->Libre;v.Guia=d.Libro->Guia;v.Reloj=d.Libro->T;
    if(d.Relato&&d.Relato->Nombre==TEXT("libro_corazon")){
        v.Relato=true;v.Instante=d.Relato->T;
        v.Pausa=ConHoja?PausaAnterior:d.Relato->Pausa;
        v.Fin=d.Relato->Fin;v.Voz=d.Relato->Voz;
    }
    if(Es(TEXT("confocal"))){
        auto m=Micro;m.Datos.Reset();
        v.Lectura=[m](FCardio& q){
            auto datos=q.Micro.Datos;q.Micro=m;q.Micro.Datos=datos;
        };
    }else if(Es(TEXT("ecg"))){
        v.Lectura=[aplicar=Electro.MemoriaDeLectura()](FCardio& q){if(aplicar)aplicar(q.Electro);};
    }else if(Es(TEXT("clinica"))){
        v.Lectura=[aplicar=Caso.MemoriaDeLectura()](FCardio& q){if(aplicar)aplicar(q.Caso);};
    }else if(Es(TEXT("xenium"))){
        v.Lectura=[aplicar=Espacial.MemoriaDeLectura()](FCardio& q){if(aplicar)aplicar(q.Espacial);};
    }else if(Es(TEXT("abdomen"))){
        v.Lectura=[aplicar=Abdomen.MemoriaDeLectura()](FCardio& q){if(aplicar)aplicar(q.Abdomen);};
    }
    return v;
}
void FCardio::Recordar(FVisita&& punto){
    if(!Nodos.IsValidIndex(punto.Punto.Actual))return;
    Recuerdo.Add(MoveTemp(punto));
    if(Recuerdo.Num()>96)Recuerdo.RemoveAt(0);
}
void FCardio::Recuperar(A& a,D& d,FVisita&& v){
    if(!Nodos.IsValidIndex(v.Punto.Actual))return;
    Navegar(a,d,v.Punto.Actual,false);
    if(v.Relato){
        TGuardValue<bool> silencio(a.Silenciar,true);
        if(!d.Libro->CargarVoz(a,d,TEXT("libro_corazon"),v.Instante))
            Mensaje=TEXT("Se recuperó el lugar. Falta la narración en esta edición.");
    }
    static_cast<FAstraPuntoCardio&>(*this)=MoveTemp(v.Punto);
    if(v.Lectura)v.Lectura(*this);
    d.Giro=v.Giro;d.Elevacion=v.Elevacion;
    d.Libro->Libre=v.Libre||!d.Relato;d.Libro->Guia=v.Guia&&d.Relato.IsValid();d.Libro->T=v.Reloj;
    if(v.Relato&&d.Relato){
        auto& r=*d.Relato;
        r.Pausa=v.Pausa||v.Libre;r.Fin=v.Fin;r.Voz=v.Voz;
        if(v.Fin)r.T=r.Total;
        if(!v.Libre&&!r.Fin)r.Sonar(a);
    }
}

