// Carga local íntegra y mallas transitorias. Cada pantalla conserva solo el conjunto activo.
static uint16 U16(const uint8* p){return uint16(uint16(p[0])|(uint16(p[1])<<8));}
static uint32 U32(const uint8* p){return uint32(U16(p))|(uint32(U16(p+2))<<16);}
static V Pos16(const uint8* p){return V(int16(U16(p))*.001,int16(U16(p+2))*.001,int16(U16(p+4))*.001);}
static void Quitar(Puntero& p){if(Malla* c=p.Get())c->DestroyComponent();p.Reset();}
void FVisor::Liberar()
{
    for(auto& s:Esculturas){Quitar(s.Comp);Quitar(s.Detalle);}
    Quitar(Carga);Quitar(Difuso);Quitar(Bicapa);
    Archivo.Reset();Atomos.Empty();Enlaces.Empty();Valido=false;
}
Malla* FVisor::Crear(bool transparente,bool sombras)
{
    AActor* actor=Propietario.Get();
    UMaterialInterface* mat=transparente?Velado.Get():Opaco.Get();
    if(!actor||!mat)return nullptr;
    Malla* m=NewObject<Malla>(actor,NAME_None,RF_Transient);
    if(!m)return nullptr;
    m->SetMobility(EComponentMobility::Movable);
    m->SetCanEverAffectNavigation(false);
    m->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    m->SetCastShadow(sombras&&!transparente);
    m->SetMaterial(0,mat);m->SetVisibility(false);
    m->RegisterComponent();m->SetWorldTransform(FTransform::Identity);
    return m;
}
bool FVisor::Leer(int32 posicion,void* destino,int32 tamano)
{
    if(!Archivo||!destino||posicion<0||tamano<0||posicion>BytesMatriz-tamano)return false;
    if(Archivo->Tell()!=posicion)Archivo->Seek(posicion);
    if(Archivo->IsError())return false;
    Archivo->Serialize(destino,tamano);
    return !Archivo->IsError()&&Archivo->Tell()==posicion+tamano;
}
bool FVisor::Preparar(FAstraAtlas& a)
{
    if(Intentado)return Valido;
    if(!a.Cam.IsValid()||!a.Malla.IsValid()||!a.Malla->GetOwner())return false;
    Intentado=true;Propietario=a.Malla->GetOwner();
    Opaco=a.Malla->GetMaterial(0);Velado=a.Malla->GetMaterial(1);
    if(!Opaco.IsValid()||!Velado.IsValid())return false;
    const FString archivo=AstraDatos::Ruta(TEXT("origenes/matriz_3d.bin"));
    Archivo.Reset(IFileManager::Get().CreateFileReader(*archivo));
    if(!Archivo||Archivo->TotalSize()!=BytesMatriz)return false;
    // Verificación secuencial. Al navegar por el curso solo permanece residente
    // una cadena binaria de trabajo, además de las mallas que se están viendo.
    TArray<uint8> auxiliar;
    auxiliar.SetNumUninitialized(65536);
    uint32 h=2166136261u;
    for(int i=0;i<BytesMatriz;i+=auxiliar.Num())
    {
        const int n=FMath::Min(auxiliar.Num(),BytesMatriz-i);
        if(!Leer(i,auxiliar.GetData(),n))return false;
        for(int j=0;j<n;++j)h=(h^uint32(auxiliar[j]))*16777619u;
    }
    uint8 cabecera[32]={};
    if(!Leer(0,cabecera,32))return false;
    const uint8* p=cabecera;
    if(h!=FirmaMatriz||U32(p)!=0x3354414Du||U32(p+4)!=3||U32(p+8)!=uint32(NModelos)||
       U32(p+12)!=NPartes||U32(p+16)!=NSitios||U32(p+20)!=NAtomos||U32(p+24)!=NEnlaces||U32(p+28)!=2)return false;
    int off=32;
    for(int i=0;i<NPartes;++i)for(int k=0;k<2;++k)
    {
        if(off+12>BytesMatriz)return false;
        uint8 cab[12]={};
        if(!Leer(off,cab,12))return false;
        if(U16(cab)!=i||U16(cab+2)!=k)return false;
        FFragmento& f=Bloques[i][k];
        f.Nv=int32(U32(cab+4));f.Nt=int32(U32(cab+8));
        if(f.Nv<3||f.Nv>=65000||f.Nt<1||f.Nt>130000)return false;
        off+=12;f.Inicio=off;
        off+=12*f.Nv+6*f.Nt;
        if(off>BytesMatriz)return false;
    }
    if(off+10*NAtomos+6*NEnlaces!=BytesMatriz)return false;
    auxiliar.SetNumUninitialized(BytesMatriz-off);
    if(!Leer(off,auxiliar.GetData(),auxiliar.Num()))return false;
    p=auxiliar.GetData();off=0;
    Atomos.Reserve(NAtomos);Enlaces.Reserve(NEnlaces);
    for(int i=0;i<NAtomos;++i,off+=10)
    {
        const uint8* a0=p+off;
        if(U16(a0+8)>=NSitios||a0[6]==0)return false;
        Atomos.Add({Pos16(a0),int(a0[6]),int(a0[7]),int(U16(a0+8))});
    }
    for(int i=0;i<NEnlaces;++i,off+=6)
    {
        const uint8* e=p+off;
        if(U16(e)>=NAtomos||U16(e+2)>=NAtomos||e[4]>3||e[4]<1)return false;
        Enlaces.Add({int(U16(e)),int(U16(e+2)),int(e[4])});
    }
    for(const FReferencia& r:Registros)
    {
        if(r.Parte<0||r.NCadenas<1||r.Parte+r.NCadenas>NPartes||r.Sitio<0||
           r.Sitio+r.NSeg>NSitios||r.NReal>r.NSeg)return false;
    }
    for(const FPuntoSitio& g:Sitios)
    {
        if(g.Atomo<0||g.Atomo+g.NAtom>NAtomos||g.Enlace0<0||g.Enlace0+g.NEnl>NEnlaces)return false;
        for(int i=g.Enlace0;i<g.Enlace0+g.NEnl;++i)
        {
            const auto& e=Enlaces[i];
            if(e.I<g.Atomo||e.J<g.Atomo||e.I>=g.Atomo+g.NAtom||e.J>=g.Atomo+g.NAtom)return false;
        }
    }
    for(int i=9;i<=91;++i)if(Textos[i-9].Paso!=i)return false;
    Carga=Crear(false,false);Difuso=Crear(true,false);
    Valido=Carga.IsValid()&&Difuso.IsValid();
    return Valido;
}


bool FVisor::EsInserto()const
{
    return (Paso>=9&&Paso<=19)||(Paso>=28&&Paso<=41)||(Paso>=43&&Paso<=63&&!EsVentana()&&Paso!=59)||Paso==65;
}
bool FVisor::SoloEstudio()const{return Modo==2||Modo==3||(Modo==0&&EsVentana());}
void FVisor::Reiniciar()
{
    Modo=0;Forma=0;Marca=0;ManualTiempo=false;ManualCorte=false;MostrarGuias=true;
    ManualU=0.;CorteFijo=0.;IdDetalle=-1;
}
void FVisor::Seleccionar()
{
    Registro=Ficha().Modelo;
    if(EsMPC())Registro=U<.325?P9KNY:U<.632?P9KNX:P8YW9;
    if(Paso==49&&U>=.56)Registro=P1C97;
    if(Paso==57&&U>=.55)Registro=P7JFP;
    if(Paso==56&&U>=.58)Registro=P2FP4;
    if(Paso==42||Paso==80)Registro=U<.43?P1EFV:P2GMH;
    if(IdDetalle>=0&&Modo>=2)Registro=IdDetalle;
    Doble=EsInserto()&&Modo==0&&HayModelo();
    Perfil=SoloEstudio()?(Modo==2?0:2):Doble?1:(EsCadena(Paso)||Paso==42||EsMPC()||Paso==59)?3:0;
    if(HayModelo()&&Registros[Registro].NSeg==0&&Perfil==2)Perfil=0;
    if(Paso==57&&Modo==0)Perfil=2;
    if(HayModelo())
    {
        const auto& r=Registros[Registro];
        const double n=FMath::Max(.01,r.Maxi.Y-r.Mini.Y+.45);
        const double p=Perfil==3?(Registro==P7QSK?4.65:Registro==P8GS8?-1.18:Registro==P5XTE?-.62:
            Registro==P5IY5?-2.08:-.13):Perfil==2?r.Foco.Y-.3:Perfil==1?r.Foco.Y+.16:r.Maxi.Y+.35;
        Corte=ManualCorte?CorteFijo:Lim((r.Maxi.Y+.35-p)/n);
        if(Registro==P6CT0&&!ManualCorte)Corte=0.;
    }
    else Corte=0.;
    CentroQuimico=Doble?V(-3.57,.3,-.13):V::ZeroVector;
    EscalaQuimica=Doble?1.:1.32;
}
void FVisor::Encuadrar()
{
    Toma={};
    const double t=Liso(U,.03,.96);
    Toma.Yaw=-93.75+7.5*t;Toma.Eleva=6.8-4.1*t;
    if(SoloEstudio()&&HayModelo())
    {
        const auto& r=Registros[Registro];
        if(Registro==P6CT0){Toma={V::ZeroVector,26.8,-111.+27.*t,15.};return;}
        if(Perfil==0)
        {
            Toma={r.Centro,FMath::Max((r.Maxi.Z-r.Mini.Z)*1.15,1.53*r.Radio),-107.+30.*t,8.8};
            return;
        }
        if(Paso==57&&Modo==0)
        {
            Toma={V(.75,.22,0.),6.8-2.7*Liso(U,.04,.39)+1.1*Liso(U,.80,.99),-95.+8.*t,3.7};
            return;
        }
        const double alto=Registro==P1C96||Registro==P1C97?2.15:
            Registro==P9KNY||Registro==P8YW9||Registro==P9KNX?3.15:
            Registro==P5IY5?2.45:2.86;
        Toma={r.Foco,alto*(1.08-.12*t),-98.+16.*t,4.-7.*t};
        if(Paso==48&&Modo==0)Toma.Alto+=4.96*(1.-Liso(U,.01,.54));
        return;
    }
    if(EsInserto()){Toma.Alto=(Doble?10.45:10.2)-.35*t;return;}
    if(Paso>=20&&Paso<=22){Toma={V(0.,0.,.18),10.7-1.1*t,-97.+11.*t,8.};return;}
    if(Paso>=23&&Paso<=25){Toma={V::ZeroVector,11.2,-94.+8.*t,6.-3.*t};return;}
    if(EsMPC()){Toma={V(0.,0.,.35),8.85-1.1*t,-101.+17.*t,4.+2.*t};return;}
    if(Paso==42||Paso==80){Toma={V(.1,.1,-1.),12.5,-95.+11.*t,4.2};return;}
    if(Paso==59||Paso==78||Paso==79)
    {
        Toma={V(0.,-.2,-2.6),Paso==79?16.:14.7,-98.+13.*t,4.};
        if(Paso==59){Toma.Objetivo=Mix(Toma.Objetivo,V(-.42,-.5,-4.6),t);Toma.Alto=Mix(15.2,9.2,t);}
        return;
    }
    if(Paso==64||(Paso>=66&&Paso<=73)||Paso>=90)
    {
        Toma={V::ZeroVector,10.4,-94.+8.*t,6.-2.*t};
        if(Paso==66)Toma.Eleva=10.-4.*t;
        return;
    }
    if(Paso>=74&&Paso<=77)
    {
        switch(Paso)
        {
            case 74:Toma={Mix(V(-3.,2.,-3.6),V(-11.,6.,-9.5),t),Mix(22.8,7.2,t),-94.+7.*t,4.};break;
            case 75:Toma={Mix(V(-10.9,6.,-8.4),V(-9.5,4.,-5.88),t),9.82,-95.+7.*t,2.};break;
            case 76:Toma={V(-8.8,2.7,-3.),7.5+1.9*t,-92.+9.*t,7.};break;
            default:Toma={V(-2.8,2.3,-3.3),21.9,-98.+12.*t,5.};break;
        }
        return;
    }
    if(Paso==81){Toma={V::ZeroVector,12.5,-93.+6.*t,6.};return;}
    if(Paso>=82&&Paso<=86)
    {
        Toma={V(-1.,.4,.33),17.5,-98.+12.*t,4.};
        if(Paso==82){Toma.Objetivo=Mix(V(0.,.2,-1.),V(-1.8,.2,2.4),t);Toma.Alto=Mix(19.5,12.5,t);}
        if(Paso==83){Toma.Objetivo=V(-2.14,.25,4.52);Toma.Alto=10.8;}
        if(Paso==84){Toma.Objetivo=V(-1.6,.25,1.01);Toma.Alto=10.;}
        if(Paso==85){Toma.Objetivo=V(-2.,.2,1.45);Toma.Alto=15.8;}
        return;
    }
    if(Paso>=87&&Paso<=89)
    {
        Toma={V(.2,-.45,.3),15.1,-95.+8.*t,4.};
        if(Paso==87){Toma.Objetivo=Mix(V(0.,0.,.22),V(.94,-.8,1.1),t);Toma.Alto=Mix(14.8,6.95,t);}
        if(Paso==88){Toma.Objetivo=V(.53,-.8,1.08);Toma.Alto=10.8-.7*t;}
    }
}
void FVisor::MostrarRegistro()
{
    if(!HayModelo()||Modo==1)return;
    const auto& r=Registros[Registro];
    const bool e2=Registro==P6CT0;
    int estilo=EsCinta()?1:0;
    if(e2)estilo|=2;
    if(Perfil>=2)estilo|=4;
    int plano=ManualCorte?FMath::RoundToInt(Corte*128.):Perfil==3?-3:Perfil==2?-2:
        Perfil==1&&r.NReal>0?FMath::RoundToInt(Corte*128.):-1;
    if(e2&&ManualCorte)plano=FMath::RoundToInt(Corte*128.);
    if(Doble)
    {
        const double alto=FMath::Max(r.Maxi.Z-r.Mini.Z,1.55*r.Radio);
        const double escala=e2?.281:FMath::Min(6.45/alto,3.95/r.Radio);
        const FQuat q=FRotator(0.,-11.+22.*Liso(U),e2?16.:0.).Quaternion();
        const V lugar=V(4.66,-.38,-.04)-q.RotateVector((e2?V::ZeroVector:r.Centro)*escala);
        Montar(0,Registro,lugar,escala,q,estilo,plano,1);
        if(!Valido)return;
        const V foco=Esculturas[0].Tf.TransformPosition(e2?V::ZeroVector:r.Foco);
        if(r.NSeg>0)
        {
            const double rad=FMath::Clamp(.61*escala,.33,.85);
            Aro(foco+Y(.05),rad,.023,Menta,-.1,1.64*Pi);
            Guia(foco,r.Motivo,Menta,1,.17);
        }
        else Guia(foco,r.Motivo,Menta,1,.17);
        return;
    }
    if(SoloEstudio()||EsMPC()||Paso==59||(EsCadena(Paso)&&Paso!=80&&Paso!=81))
    {
        Montar(0,Registro,V::ZeroVector,1.,FQuat(0.,0.,0.,1.),estilo,plano,Perfil==2?2:Perfil==3?3:1);
    }
}
void FVisor::LecturaActiva()
{
    const auto& r=Registros[Registro];
    // Un foco puede ser el átomo de un residuo, un ligando o una cavidad.
    // Usar el nombre completo solo si coincide con el ancla de esas coordenadas.
    const TCHAR* foco=r.Motivo;
    for(int j=0;j<r.NReal;++j)if((PuntoReal(Registro,j)-r.Foco).Length()<.00001)
    {
        foco=NombreSitio[r.Sitio+j];break;
    }
    if(Perfil!=2)
    {
        if(Registro==P6CT0)
        {
            Guia(V(-7.,6.,5.),TEXT("Núcleo de E2"),Azul,-1,.22);
            Guia(V(7.,5.,-6.),TEXT("60 dominios"),Menta,1,.75);
            return;
        }
        Guia(r.Foco,foco,Oro,-1,.35);
        if(r.NReal>1)Guia(Sitio(Registro,1).Centro,NombreSitio[r.Sitio+1],Lila,1,.71);
        return;
    }
    if(Paso==57&&Modo==0)
    {
        const V a=Registros[P2FP4].Foco,b=Registros[P7JFP].Foco;
        const V t0=Y(.35)+Z(.65);
        const double k=Liso(U,.27,.74);
        for(int i=0;i<16;i+=2)Tubo(Mix(a,b,i/16.)+t0,Mix(a,b,(i+1)/16.)+t0,.019,Azul);
        Tubo(a,a+t0,.018,Azul);Tubo(b,b+t0,.018,Azul);
        Bola(a,.095,Azul);Bola(b,.095,Lila);
        Nube(U<.55?a:b,.21,Menta);
        const V q=Mix(a,b,k)+t0;
        Bola(q,.105,Oro);Nube(q,.151,Oro);
        Etiqueta((a+b)*.5+t0,Numero(DistanciaHisA,1)+TEXT(" Å"),Blanco,1,-27.);
        Guia(a,TEXT("Sitio I"),Azul,-1,.32);Guia(b,TEXT("Sitio II"),Lila,1,.32);
        Guia(U<.55?a:b,TEXT("N de His259"),Menta,U<.55?-1:1,.73);
        return;
    }
    if(r.NReal>0)
    {
        Guia(r.Foco,foco,Oro,-1,.19);
        if(Registro!=P1C96&&Registro!=P1C97&&r.NReal>1&&(PuntoReal(Registro,1)-r.Foco).Length()<1.53)
            Guia(PuntoReal(Registro,1),NombreSitio[r.Sitio+1],Lila,1,.25);
    }
    if(Registro==P1C96||Registro==P1C97)
    {
        const auto& g=Sitio(Registro,0);
        for(int i=g.Atomo;i<g.Atomo+g.NAtom;++i)if(Atomos[i].Marca==1)
        {
            const V ox=Atomos[i].Pos;
            Nube(ox,.15,Coral);
            Guia(ox,TEXT("Oxígeno del OH"),Coral,-1,.74);
        }
        Guia(PuntoReal(Registro,1),NombreSitio[r.Sitio+1],Oro,1,.76);
        return;
    }
    if(Registro==P5IY5)
    {
        Guia(PuntoReal(Registro,4),NombreSitio[r.Sitio+4],Lila,1,.73);
        return;
    }
    int n=0;
    for(int j=r.NReal;j<r.NSeg&&n<2;++j)
    {
        const auto& g=Sitio(Registro,j);
        if((g.Centro-r.Foco).Length()>1.07)continue;
        Guia(g.Centro,NombreSitio[r.Sitio+j],Menta,n?1:-1,n?.72:.66);++n;
    }
}
void FVisor::Activar(FAstraAtlas& a,double giro,double eleva,double zoom)
{
    D.Inicia();Guias.Reset();Etiquetas.Reset();UsarBicapa=false;
    for(auto& s:Esculturas)s.Usa=false;
    Seleccionar();Encuadrar();
    Vista.Situar(a,Toma,giro,eleva,zoom);
    MostrarRegistro();
    if(!Valido)return;
    if(SoloEstudio()&&HayModelo())LecturaActiva();
    else if(EsInserto())Soluble();
    else if(Paso<=22)EstudioLactato();
    else if(Paso<=25)Relevo();
    else if(EsMPC())Transportador();
    else if(Paso==42)RedETF();
    else if(Paso==59)ComplejoII();
    else if(Paso==64)Manometro();
    else if(Paso==66)FlechasCiclo();
    else if(Paso<=69)Rastro();
    else if(Paso<=73)Espectro();
    else if(Paso<=89)Complejos();
    else OxigenoMarcado();
    if(!Valido)return;
    for(auto& s:Esculturas)if(!s.Usa)
    {
        Quitar(s.Comp);Quitar(s.Detalle);
        s.Id=-1;s.DetalleId=-1;
    }
    if(Bicapa.IsValid()&&Bicapa->IsVisible()!=UsarBicapa)Bicapa->SetVisibility(UsarBicapa);
    D.Piel[0].Subir(Carga.Get(),0);D.Piel[1].Subir(Difuso.Get(),0);
    const bool luz=D.Piel[0].I.Num()>0,velo=D.Piel[1].I.Num()>0;
    if(Carga->IsVisible()!=luz)Carga->SetVisibility(luz);
    if(Difuso->IsVisible()!=velo)Difuso->SetVisibility(velo);
}
bool FVisor::Orden(const FString& o,double frac)
{
    const FString k=o.Mid(8);
    if(k==TEXT("guia")){Reiniciar();return true;}
    if(k==TEXT("fase")){ManualTiempo=true;ManualU=frac;return true;}
    if(k==TEXT("rotulos")){MostrarGuias=!MostrarGuias;return true;}
    if(k==TEXT("marca")){Marca=(Marca+1)%3;return true;}
    if(k==TEXT("recorrido")){Modo=0;IdDetalle=-1;return true;}
    if(!HayModelo())return false;
    if(k==TEXT("corte")){ManualCorte=true;CorteFijo=frac;return true;}
    if(k==TEXT("cinta")){Forma=EsCinta()?2:1;return true;}
    if(k==TEXT("molecula")&&EsInserto()){Modo=Modo==1?0:1;return true;}
    if(k==TEXT("proteina")){Modo=Modo==2?0:2;ManualCorte=false;IdDetalle=-1;return true;}
    if(k==TEXT("sitio")){Modo=Modo==3?0:3;ManualCorte=false;IdDetalle=-1;return true;}
    if(k==TEXT("siguiente"))
    {
        const int id=Registro;
        if(EsMPC())IdDetalle=id==P9KNY?P9KNX:id==P9KNX?P8YW9:P9KNY;
        else if(Paso>=46&&Paso<=50)IdDetalle=id==P1C96?P1C97:P1C96;
        else if(Paso>=55&&Paso<=58)IdDetalle=id==P5CAE?P2FP4:id==P2FP4?P7JFP:P5CAE;
        else if(Paso==42||Paso==80)IdDetalle=id==P1EFV?P2GMH:P1EFV;
        else return false;
        Modo=3;ManualCorte=false;return true;
    }
    return false;
}
static uint32 ColorPolimero(int modelo,int i,int tipo,int zona,int estilo)
{
    static constexpr uint32 Paleta[]={0x368EA3,0x7566AD,0x4C8FC8,0xB17D7B,0x4DA395,0x526EA3,
        0xA46287,0x3299B8,0x6276AF,0x568884,0x718EC4,0xBA8558};
    uint32 c=Paleta[(i+(modelo*7)%12)%12];
    if(modelo==P1C96||modelo==P1C97)c=0x348D97;
    if(modelo==P2FP4||modelo==P7JFP||modelo==P5CAE)c=i==0?0x4C9FB8:0x836BA7;
    if(modelo==P9KNY||modelo==P9KNX||modelo==P8YW9)c=i==0?0x4AA29A:0x8072B6;
    if(modelo==P6DV2)c=i<2?0x8874BB:0x409C9C;
    if(modelo==P6CT0)c=(i%3)==0?0x308E8A:(i%3)==1?0x5089A9:0x576ABE;
    if(modelo==P7QSK)c=i<7?(i%2?0x4976AC:0x228797):i<14?(i%2?0x7862A1:0xA0708E):Paleta[(i+5)%12];
    if(modelo==P5XTE)c=i>=11?0x516F89:i==8?0x317F89:Paleta[(i+2)%12];
    if(modelo==P5IY5)c=i==13?0xEC9650:i==0?0x348296:i==1?0x9672A8:Paleta[(i+8)%12];
    if(modelo==P8GS8)c=i==0?0x3B94AB:i==1?0x4C7DAF:i==2?0x8A6DBE:0xAC738E;
    if(modelo==P2B4Z)c=0xD98953;
    const bool cinta=(estilo&1)!=0;
    if(cinta)
    {
        c=tipo==1?Matiz(c,0x7EDACD,.28):tipo==2?Matiz(c,0xDAB4FB,.56):Matiz(c,0xCDD7EE,.19);
    }
    else
    {
        if(zona==1)c=Matiz(c,0x3CBDB3,.13);
        if(zona==2)c=Matiz(c,0xA3B2ED,.16);
        if(zona==3)c=Matiz(c,0xB1E0F7,.07);
    }
    if((estilo&4)!=0)c=Matiz(c,0x183344,cinta?.29:.35);
    return c;
}
static uint32 ColorAtomo(int z,uint32 carbono=0x87D5ED)
{
    switch(z)
    {
        case 6:return carbono;case 7:return Nitro;case 8:return Oxi;
        case 11:return Lila;case 12:return 0xA6D48D;case 15:return Fosforo;case 16:return Azufre;
        case 17:return 0x79C780;case 19:return Lila;case 20:return 0xC9DFA4;
        case 25:return 0xAB86C9;case 26:return Hierro;case 29:return 0xDD884C;
        default:return 0xDFE3EE;
    }
}
// Distancia firmada al plano elegido. En guía se abre una ventana local para
// poder seguir los cofactores. El control manual siempre usa un plano recto.
static double DistPlano(int id,int plano,V p)
{
    const auto& r=Registros[id];
    // En una estructura sin ligandos, reservar una franja del fondo al final
    // del control. En las demás se pueden aislar por completo los ligandos.
    if(plano>=0&&id==P6CT0)return p.Y-Mix(12.5,-9.25,plano/128.);
    if(plano>=0&&r.NSeg==0)return p.Y-Mix(r.Maxi.Y+.35,Mix(r.Mini.Y,r.Maxi.Y,.16),plano/128.);
    if(plano>=0)return p.Y-Mix(r.Maxi.Y+.35,r.Mini.Y-.1,plano/128.);
    if(plano==-4)return p.Y-Mix(12.,-12.,.305);
    if(plano==-1)return -1.;
    if(plano==-3)
    {
        if(id==P7QSK)
        {
            const double y=2.15+.53*FMath::Max(0.,-p.Z-3.1);
            return FMath::Min(p.Y-y,-p.X-6.1);
        }
        if(id==P8GS8)return FMath::Min(p.Y+1.18,2.43-FMath::Abs(p.X));
        if(id==P5XTE)return FMath::Min(p.Y+.62,.24-p.X);
        if(id==P5IY5)return FMath::Min(p.Y+2.08,2.65-FMath::Abs(p.X-.06));
        if(id==P2GMH)return p.Y-r.Foco.Y+.27;
        if(id==P9KNY||id==P9KNX||id==P8YW9)return FMath::Min(p.Y+.13,.85-FMath::Abs(p.X));
    }
    if(id==P2FP4||id==P7JFP)return p.Y+.18;
    return p.Y-r.Foco.Y+.32;
}
static void MontarCorte(FAstraPiel& piel,const TArray<double>& d,int a,int b,int c)
{
    // Un triángulo que atraviesa el corte se recorta por intersección de aristas.
    // La cinta estrecha de color en el borde permite leer la profundidad del corte.
    const double da=d[a],db=d[b],dc=d[c];
    if(da>0.&&db>0.&&dc>0.)return;
    if(da<=0.&&db<=0.&&dc<=0.)
    {
        piel.I.Add(a);piel.I.Add(b);piel.I.Add(c);return;
    }
    const int k[3]={a,b,c};
    int pol[5]={},borde[2]={},n=0,e=0;
    for(int j=0;j<3;++j)
    {
        const int i=k[j],l=k[(j+1)%3];
        if(d[i]<=0.)pol[n++]=i;
        if((d[i]>0.)==(d[l]>0.))continue;
        const double f=Lim(d[i]/(d[i]-d[l]));
        const V p=Mix(piel.V[i],piel.V[l],f),norm=Mix(piel.N[i],piel.N[l],f).GetSafeNormal();
        const int indice=piel.V.Num();
        piel.Vertice(p,norm,AstraColor(0x70A5AD).ToFColor(false));
        pol[n++]=indice;if(e<2)borde[e++]=indice;
    }
    for(int j=1;j+1<n;++j){piel.I.Add(pol[0]);piel.I.Add(pol[j]);piel.I.Add(pol[j+1]);}
    if(e==2)
    {
        const V p=piel.V[borde[0]],q=piel.V[borde[1]];
        const V nv=V::RightVector;
        const int k0=piel.V.Num();const FColor color=AstraColor(0x658692).ToFColor(false);
        piel.Vertice(p,nv,color);piel.Vertice(q,nv,color);
        piel.Vertice(q-piel.N[borde[1]]*.032,nv,color);piel.Vertice(p-piel.N[borde[0]]*.032,nv,color);
        piel.Cara(k0,k0+1,k0+2);piel.Cara(k0,k0+2,k0+3);
    }
}

void FVisor::CargarCadena(FSoporte& s,int id,int plano,int estilo)
{
    if(s.Comp.IsValid()&&s.Id==id&&s.Plano==plano&&s.Modo==estilo)return;
    if(!s.Comp.IsValid())s.Comp=Crear(false,true);
    if(!s.Comp.IsValid()){Valido=false;return;}
    const auto& r=Registros[id];
    const bool e2=id==P6CT0&&(estilo&2)!=0;
    const int tipo=estilo&1,num=e2?60:r.NCadenas;
    TArray<uint8> cadena;
    int nv=0,nt=0;
    for(int i=0;i<num;++i)
    {
        const auto& f=Bloques[r.Parte+(e2?0:i)][tipo];nv+=f.Nv;nt+=f.Nt;
    }
    FAstraPiel piel;
    piel.V.Reserve(nv+nv/10);piel.N.Reserve(nv+nv/10);
    piel.C.Reserve(nv+nv/10);piel.I.Reserve(nt*3+nt/6);
    TArray<double> dist;
    if(plano!=-1)dist.Reserve(nv+nv/10);
    for(int i=0;i<num;++i)
    {
        const auto& f=Bloques[r.Parte+(e2?0:i)][tipo];
        if(!e2||i==0)
        {
            cadena.SetNumUninitialized(f.Nv*12+f.Nt*6);
            if(!Leer(f.Inicio,cadena.GetData(),cadena.Num())){Valido=false;return;}
        }
        const uint8* b=cadena.GetData();
        const FQuat q=e2?EnsambleE2[i].Rot():FQuat(0.,0.,0.,1.);
        const V desplaz=e2?EnsambleE2[i].P:V::ZeroVector;
        const int base=piel.V.Num();
        if(plano!=-1)while(dist.Num()<base)dist.Add(-1.);
        FLinearColor tonos[3][4];
        for(int j=0;j<3;++j)for(int z=0;z<4;++z)tonos[j][z]=AstraColor(ColorPolimero(id,i,j,z,estilo));
        for(int j=0;j<f.Nv;++j,b+=12)
        {
            const V p=q.RotateVector(Pos16(b))+desplaz;
            const V n=q.RotateVector(V(double(int8(b[6])),double(int8(b[7])),double(int8(b[8]))).GetSafeNormal());
            const float g=float(b[9])*(tipo?.00431f:.00392f);
            FLinearColor c=tonos[FMath::Min(2,int(b[10]))][FMath::Min(3,int(b[11]))]*g;
            c.A=1.f;piel.Vertice(p,n,c.ToFColor(false));
            if(plano!=-1)dist.Add(DistPlano(id,plano,p));
        }
        for(int j=0;j<f.Nt;++j,b+=6)
        {
            const int a=U16(b),d=U16(b+2),e=U16(b+4);
            if(a>=f.Nv||d>=f.Nv||e>=f.Nv){Valido=false;return;}
            if(plano==-1){piel.I.Add(base+a);piel.I.Add(base+d);piel.I.Add(base+e);}
            else MontarCorte(piel,dist,base+a,base+d,base+e);
        }
    }
    s.Comp->CreateMeshSection(0,piel.V,piel.I,piel.N,{},piel.C,{},false);
    s.Id=id;s.Plano=plano;s.Modo=estilo;
}
void FVisor::Detallar(FSoporte& s,int id,int estilo)
{
    if(s.Detalle.IsValid()&&s.DetalleId==id*10+estilo)return;
    if(!s.Detalle.IsValid())s.Detalle=Crear(false,false);
    if(!s.Detalle.IsValid()){Valido=false;return;}
    const FReferencia& r=Registros[id];
    FAstraDibujo g;g.Inicia();
    const bool lupa=estilo==2,respira=estilo==3;
    for(int j=0;j<r.NSeg;++j)
    {
        const auto& a=Sitio(id,j);
        const bool vecino=j>=r.NReal;
        const bool histidina=(id==P7JFP||id==P2FP4||id==P5CAE)&&j==r.NReal;
        const bool mpc=id==P8YW9||id==P9KNX||id==P9KNY;
        if(vecino&&!lupa&&!histidina&&!(mpc&&j<2))continue;
        if(lupa&&!histidina&&(a.Centro-r.Foco).Length()>2.05)continue;
        uint32 carbono=vecino?0x6A899C:0xF9C465;
        if(histidina)carbono=0xA8E975;
        else if(id==P5XTE||id==P5IY5||id==P2B4Z)carbono=vecino?0x79A4AF:0xDD8561;
        else if(id==P1C96||id==P1C97)carbono=vecino?0x74A9AD:0xA4DFF5;
        const double k=vecino&&!histidina?.71:respira?1.2:1.;
        for(int i=a.Enlace0;i<a.Enlace0+a.NEnl;++i)
        {
            const auto& e=Enlaces[i];
            const auto& u=Atomos[e.I];const auto& v=Atomos[e.J];
            const V medio=(u.Pos+v.Pos)*.5;
            const double rad=(u.Elemento>=16||v.Elemento>=16?.031:.025)*k;
            if((u.Pos-v.Pos).Length()<1.e-5)continue;
            g.Tubo({u.Pos,medio},rad,ColorAtomo(u.Elemento,carbono),7);
            g.Tubo({medio,v.Pos},rad,ColorAtomo(v.Elemento,carbono),7);
        }
        for(int i=a.Atomo;i<a.Atomo+a.NAtom;++i)
        {
            const auto& u=Atomos[i];
            const bool metal=u.Elemento>=19;
            const double rad=(metal?.103:u.Elemento>=15?.085:u.Marca?.088:.063)*k;
            g.Bola(u.Pos,V(rad),ColorAtomo(u.Elemento,carbono),FRotator::ZeroRotator,
                lupa&&!vecino?16:metal?14:respira?9:8);
        }
    }
    auto& piel=g.Piel[0];
    s.Detalle->CreateMeshSection(0,piel.V,piel.I,piel.N,{},piel.C,{},false);
    s.DetalleId=id*10+estilo;
}
void FVisor::Montar(int slot,int id,V lugar,double escala,FQuat rot,int estilo,int plano,int detalle)
{
    if(slot<0||slot>=4||id<0||id>=NModelos||escala<.001)return;
    auto& s=Esculturas[slot];
    s.Usa=true;s.Tf=FTransform(rot,lugar,V(escala));
    CargarCadena(s,id,plano,estilo);
    if(!Valido)return;
    if(!s.Comp->GetComponentTransform().Equals(s.Tf,1.e-7))s.Comp->SetWorldTransform(s.Tf);
    if(!s.Comp->IsVisible())s.Comp->SetVisibility(true);
    const bool conLigando=detalle>0&&Registros[id].NSeg>0;
    if(conLigando)
    {
        Detallar(s,id,detalle);
        if(!Valido)return;
        if(!s.Detalle->GetComponentTransform().Equals(s.Tf,1.e-7))s.Detalle->SetWorldTransform(s.Tf);
    }
    if(s.Detalle.IsValid()&&s.Detalle->IsVisible()!=conLigando)s.Detalle->SetVisibility(conLigando);
}

