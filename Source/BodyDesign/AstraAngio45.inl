// Tres estudios de entrenamiento, separados del corazón del bypass.
// ImageCAS-X v3. Crédito completo y cambios en arterias45.json y en la propia ficha.
struct FAngio45 {
    using V=FVector;
    using C=FAstraCampo45;
    using A=FAstraAtlas;
    struct Tramo {uint16 X=0,Y=0;uint8 Ancho=0,Id=0;};
    struct Marca {V Punto=V::ZeroVector;uint16 X=0,Y=0,K=0;double Largo=0.;};
    struct Caso {
        int32 Numero=0;
        TArray<V> P,N;
        TArray<uint8> Id;
        TArray<int32> Tri;
        TArray<Marca> DA;
        TArray<TArray<Tramo>> Cortes;
        double MM=0.;
        V Base=V::ZeroVector;
        TArray<int32> Islas;
        V Margen=V::ZeroVector;
        V CM(int x,int y,int k)const{return (Base+V(MM*x,-MM*y,.50*k))*.1;}
        bool Leer(FMemoryReader& r,int buscado){
            int32 np=0,nt=0,nm=0,nz=0;float mm=0,dx=0,dy=0,dz=0;
            r<<Numero<<np<<nt<<nm<<nz<<mm<<dx<<dy<<dz;
            if(Numero!=buscado||np<10000||np>65000||nt<20000||nt>140000||nm<55||nm>600||nz<100||nz>512||
                !FMath::IsFinite(mm+dx+dy+dz)||mm<.25f||mm>.55f||r.Tell()+10*np+6*nt+22*nm+2*nz>r.TotalSize())return false;
            MM=mm;Base=V(dx,dy,dz);
            P.Reserve(np);N.Reserve(np);Id.Reserve(np);
            FBox caja(ForceInit);
            for(int j=0;j<np;j++){
                int16 x=0,y=0,z=0;int8 i0=0,i1=0,i2=0;uint8 t=0;
                r<<x<<y<<z<<i0<<i1<<i2<<t;
                if(t>14)return false;
                P.Emplace(x*.0005,y*.0005,z*.0005);
                caja+=P.Last();
                N.Add(V(i0,i1,i2).GetSafeNormal());
                Id.Add(t);
            }
            Margen=caja.GetExtent();
            Tri.Reserve(nt*3);
            for(int j=0;j<3*nt;++j){uint16 i=0;r<<i;if(i>=np)return false;Tri.Add(int32(i));}
            for(int j=0;j<nm;j++){
                float x=0,y=0,z=0,dist=0;
                auto& a=DA.AddDefaulted_GetRef();r<<x<<y<<z<<a.X<<a.Y<<a.K<<dist;
                a.Punto=V(x,y,z)*.1;a.Largo=dist;
                if(a.X>=512||a.Y>=512||a.K>=nz||!FMath::IsFinite(x+y+z+dist)||
                   (a.Punto-CM(a.X,a.Y,a.K)).Size()>.046||(j>0&&DA[j-1].Largo>=dist))return false;
            }
            Cortes.SetNum(nz);
            for(auto& plano:Cortes){
                uint16 n=0;r<<n;
                if(n>4096||r.Tell()+6*n>r.TotalSize())return false;
                plano.SetNum(n);
                for(auto& t:plano){
                    r<<t.X<<t.Y<<t.Ancho<<t.Id;
                    if(t.X+t.Ancho>512||t.Y>=512||!t.Id||t.Id>14||!t.Ancho)return false;
                }
            }
            // Componentes 8-conexas de la etiqueta en cada lámina. Un segmento
            // curvo puede reaparecer en el corte. El conteo no identifica ramas.
            for(const auto& plano:Cortes){
                TArray<int32> raiz;
                for(int j=0;j<plano.Num();++j){
                    raiz.Add(j);
                    if(plano[j].Id!=2)continue;
                    for(int i=j-1;i>=0&&plano[i].Y+1>=plano[j].Y;--i){
                        if(plano[i].Id!=2||plano[j].X>plano[i].X+plano[i].Ancho||plano[i].X>plano[j].X+plano[j].Ancho)continue;
                        int ri=raiz[i],si=raiz[j];
                        while(raiz[ri]!=ri)ri=raiz[ri];while(raiz[si]!=si)si=raiz[si];
                        if(ri!=si)raiz[si]=ri;
                    }
                }
                int grupos=0;for(int j=0;j<raiz.Num();++j)if(raiz[j]==j&&plano[j].Id==2)++grupos;
                Islas.Add(grupos);
            }
            // Verificar la correspondencia en el propio lector, incluso en la versión empaquetada.
            for(const auto& a:DA)if(!Cortes[a.K].ContainsByPredicate([&](const Tramo& t){return t.Id==2&&t.Y==a.Y&&t.X<=a.X&&a.X<t.X+t.Ancho;}))return false;
            return !r.IsError();
        }
        int MarcaPor(double avance)const{
            double q=FMath::Clamp(avance,0.,1.)*DA.Last().Largo;
            int j=0;while(j+1<DA.Num()&&DA[j+1].Largo+DA[j].Largo<2.*q)++j;
            return j;
        }
    };
    struct Datos {
        Caso Casos[3];
        bool Listo=false;
        Datos(){
            TArray<uint8> b;
            if(!FFileHelper::LoadFileToArray(b,*AstraDatos::Ruta(TEXT("operacion/laminas/arterias45.bin")))||
              b.Num()!=2368736||FMemory::Memcmp(b.GetData(),"X3TC0045",8))return;
            FMemoryReader r(b,true);r.Seek(8);
            if(!Casos[0].Leer(r,7)||!Casos[1].Leer(r,329)||!Casos[2].Leer(r,648))return;
            Listo=!r.IsError()&&r.Tell()==r.TotalSize();
        }
    };
    static const Datos& Series(){static const Datos s;return s;}
    const Caso& Muestra()const{return Series().Casos[Actual];}
    int Actual=0;
    bool Auto=false,Cerca=false,Ampliar=false,Ficha=false,Copia=false;
    bool Axial=false;
    // Ejercicio local. La distancia se refiere al centro del vóxel del eje.
    // Conservamos la respuesta en mm para que resista un cambio de tamaño.
    bool Pregunta=false,Resuelto=false,Manual=false,PistasAntes=true,LupaAntes=false;
    FVector2D Minimo=FVector2D::ZeroVector,Maximo=FVector2D::ZeroVector,Diana2D=FVector2D::ZeroVector;
    FVector2D Diferencia=FVector2D::ZeroVector;
    double PorPixel=0.;
    int EnPantalla=-1,EstudioMostrado=-1,IdPulsado=-1;
    bool Ocultar()const{return Pregunta&&!Resuelto;}
    void CambiarPunto(){
        Resuelto=Manual=Auto=Ampliar=false;
        IdPulsado=-1;Diferencia=FVector2D::ZeroVector;EnPantalla=-1;
    }
    void Nuevo(){
        CambiarPunto();
        const auto& m=Muestra();
        int desde=m.MarcaPor(Punto),paso=FMath::Max(1,int(.382*m.DA.Num()));
        for(int j=0;j<m.DA.Num();++j){
            const int i=(desde+paso+j)%m.DA.Num();
            const auto& b=m.DA[i];
            if(FMath::Abs(int(b.K)-int(m.DA[desde].K))<4||b.Largo<.09*m.DA.Last().Largo||b.Largo>.90*m.DA.Last().Largo)continue;
            if(m.Cortes[b.K].Num()<10)continue;
            Punto=b.Largo/m.DA.Last().Largo;return;
        }
        Punto=m.DA[(desde+paso)%m.DA.Num()].Largo/m.DA.Last().Largo;
    }
    void Alternar(C& c){
        if(Pregunta){
            Pregunta=Resuelto=Manual=false;
            Ampliar=LupaAntes;c.ConMarcas=PistasAntes;return;
        }
        PistasAntes=c.ConMarcas;LupaAntes=Ampliar;
        Pregunta=c.ConMarcas=true;Nuevo();
    }
    bool Elegir(FVector2D pos){
        if(!Ocultar()||Ficha||EnPantalla<0||EstudioMostrado!=Actual||PorPixel<=0.)return false;
        const auto& m=Muestra();
        if(m.MarcaPor(Punto)!=EnPantalla||pos.X<Minimo.X||pos.X>Maximo.X||pos.Y<Minimo.Y||pos.Y>Maximo.Y)return false;
        const auto& b=m.DA[EnPantalla];
        Diferencia=(pos-Diana2D)*PorPixel;
        const int x=b.X+FMath::RoundToInt(Diferencia.X/m.MM);
        const int y=b.Y+FMath::RoundToInt(Diferencia.Y/m.MM);
        IdPulsado=0;
        for(const auto& t:m.Cortes[b.K])if(t.Y==y&&t.X<=x&&x<t.X+t.Ancho){IdPulsado=t.Id;break;}
        Manual=Resuelto=true;
        return true;
    }
    double Punto=.31,Centro=0.,Plano=0.;
    double ZoomPre=1.,AcercarPre=1.,GiroPre=0.,ElevPre=0.;
    bool MarcasPre=true;
    void Iniciar(C& c,A& a){
        ZoomPre=a.Zoom;AcercarPre=a.Operacion->Acercar;GiroPre=a.Giro;ElevPre=a.Elevacion;MarcasPre=c.ConMarcas;
        c.Reiniciar(a);c.ConMarcas=true;
    }
    void Volver(C& c,A& a)const{
        c.Reiniciar(a);
        a.Zoom=ZoomPre;a.Operacion->Acercar=AcercarPre;a.Giro=GiroPre;a.Elevacion=ElevPre;c.ConMarcas=MarcasPre;
    }
    void Avanzar(double dt){
        if(Auto&&!Ficha){Punto=FMath::Min(1.,Punto+FMath::Min(dt,.09)/28.);if(Punto>=1.)Auto=false;}
        Centro+=((Cerca?1.:0.)-Centro)*(1.-FMath::Exp(-6.*dt));
        Plano=FMath::Clamp(Plano+(Axial?1.:-1.)*FMath::Min(.083,dt)*.82,0.,1.);
    }
    void Mover(int paso){
        Auto=false;
        const auto& m=Muestra();
        int j=FMath::Clamp(m.MarcaPor(Punto)+paso,0,m.DA.Num()-1);
        Punto=m.DA[j].Largo/m.DA.Last().Largo;
    }
    bool Accion(C& c,A& a,const FString& k,double f){
        if(k==TEXT("atras")||k==TEXT("op.atras")||k==TEXT("op.cerrar")||k==TEXT("tomografia")){
            if(Ficha&&k!=TEXT("tomografia")){Ficha=false;return true;}
            Volver(c,a);return false;
        }
        if(k==TEXT("datos")){Ficha=!Ficha;Auto=false;return true;}
        if(Ficha){
            if(k==TEXT("cita")){FPlatformApplicationMisc::ClipboardCopy(TEXT("https://doi.org/10.5281/zenodo.23894668"));Copia=true;}
            return true;
        }
        if(k==TEXT("reto")){Alternar(c);return true;}
        const bool otroCaso=k.StartsWith(TEXT("caso."));
        if(Pregunta){
            if(k==TEXT("marcas")){
                if(Resuelto)Nuevo();
                else {Resuelto=true;Manual=false;}
                return true;
            }
            if(k==TEXT("reproducir"))Alternar(c);
            else if(k==TEXT("mascara")&&Ocultar())return true;
            else if(otroCaso||k==TEXT("anterior")||k==TEXT("siguiente")||k==TEXT("punto")||k==TEXT("origen")||k==TEXT("final"))CambiarPunto();
        }
        if(otroCaso){
            Actual=FMath::Clamp(FCString::Atoi(*k.Mid(5)),0,2);Auto=false;
        }else if(k==TEXT("punto")){Punto=FMath::Clamp(f,0.,1.);Auto=false;}
        else if(k==TEXT("anterior"))Mover(-1);
        else if(k==TEXT("siguiente"))Mover(1);
        else if(k==TEXT("origen")){Punto=0.;Auto=false;}
        else if(k==TEXT("final")){Punto=1.;Auto=false;}
        else if(k==TEXT("reproducir")){if(Punto>=.999)Punto=0.;Auto=!Auto;}
        else if(k==TEXT("centrar")){Axial=Cerca=false;if(c.Comprobar)Plano=Centro=0.;c.Reiniciar(a);}
        else if(k==TEXT("axial")){
            Axial=!Axial;Auto=false;
            if(c.Comprobar)Plano=Axial?1.:0.;
            c.Reiniciar(a);
        }
        else if(k==TEXT("cerca")){Cerca=!Cerca;if(c.Comprobar)Centro=Cerca?1.:0.;c.Reiniciar(a);}
        else if(k==TEXT("mascara"))Ampliar=!Ampliar;
        else if(k==TEXT("marcas"))c.ConMarcas=!c.ConMarcas;
        return true;
    }
    void Formar(C& c,A& a,V& centro,double& alto,double& giro,double& eleva)const{
        auto& e=a.E;e.Id=TEXT("by_pared");
        const auto& m=Muestra();
        const auto& meta=m.DA[m.MarcaPor(Punto)];
        auto& g=e.Piel[0];
        g.V=m.P;g.N=m.N;g.I=m.Tri;
        const double plano=m.CM(0,0,meta.K).Z;
        g.C.SetNumUninitialized(m.P.Num());
        const bool marcas=c.ConMarcas;
        for(int j=0;j<g.V.Num();++j){
            double cerca=FMath::Abs(g.V[j].Z-plano);
            g.C[j]=FColor(marcas&&m.Id[j]==2?255:0,marcas&&cerca<.055?255:0,0,168);
        }
        centro=meta.Punto*Centro;
        double t=Plano*Plano*(3.-2.*Plano);
        giro=FMath::Lerp(-109.,-90.,t);eleva=FMath::Lerp(13.5,-89.99,t);
        // Asegurar que el eje completo y las ramas queden entre las dos barras.
        auto& o=*a.Operacion;
        const double focal=.5*o.An/FMath::Tan(FMath::DegreesToRadians(a.Cam->GetCameraComponent()->FieldOfView*.5));
        FRotator rot(-eleva,giro,0.);
        FRotationMatrix base(rot);
        const auto delante=base.GetScaledAxis(EAxis::X);
        const auto lateral=base.GetScaledAxis(EAxis::Y)-delante*((o.PX-.5*o.An)/focal);
        const auto superior=base.GetScaledAxis(EAxis::Z)-delante*((.5*o.Al-o.PY)/focal);
        double proporcion=FMath::Max(1.,o.PH*1.04/o.PW);
        double kx=focal/FMath::Max(80.,.5*o.PW-58.),ky=focal/FMath::Max(80.,.5*o.PH-108.);
        double distancia=0.;
        for(const auto& q:m.P)distancia=FMath::Max(distancia,FMath::Max(kx*FMath::Abs(q|lateral),ky*FMath::Abs(q|superior))-(q|delante));
        alto=FMath::Lerp(distancia*o.PH/(focal*proporcion),5.36,Centro);
        c.Sitio=meta.Punto;
    }
};
double FAstraCampo45::DistanciaPrueba()const{
    if(!Angio||!Angio->Pregunta)return -3.;
    if(Angio->Ocultar())return -2.;
    if(!Angio->Manual)return -1.;
    return Angio->Diferencia.Size();
}
bool FAstraCampo45::VerificarPulsacion(A& a,double x,double y){
    if(!Comprobar||!Angio||!Angio->Ocultar()||Angio->PorPixel<=0.)return false;
    const auto p=Angio->Diana2D+U(x,y)/Angio->PorPixel;
    Toque(a,p,0);Toque(a,p,2);
    return Angio->Manual&&((x!=0.||y!=0.)||Angio->IdPulsado==2);
}
int FAstraCampo45::CasoTC()const{return Angio?Angio->Muestra().Numero:-1;}
bool FAstraCampo45::AbrirTC(A& a){
    if(Vista==Coleccion&&!(Datos&&Datos->Actas.IsValidIndex(Indice)&&A45::AdmiteTC(Datos->Actas[Indice])))return false;
    if(Visita||Regiones||Fuente||Lupa||!FAngio45::Series().Listo)return false;
    Angio=MakeShared<FAngio45>();Angio->Iniciar(*this,a);
    return true;
}
