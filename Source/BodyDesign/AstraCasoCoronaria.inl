// Figura 2 de Dhawan y cols. (2022), doi 10.3389/fcvm.2022.834676.
// Una referencia anatómica para tres adquisiciones. Las fechas y las imágenes pertenecen al panel.
// La geometría del atlas y los ejemplos cualitativos nunca se ajustan a los píxeles de la figura.
#include <algorithm>

namespace AstraCoronariaFocal
{
namespace Caso
{
using namespace Detalle;
struct FCamara
{
    V Centro;
    double Campo,Yaw,Pitch;
    void Hasta(const FCamara& B,double T)
    {
        if(T<=0.) return;
        if(T>=1.) { *this=B;return; }
        const double H=Campo*std::pow(B.Campo/Campo,T);
        const double Peso=std::abs(Campo-B.Campo)<1.e-6?T:(Campo-H)/(Campo-B.Campo);
        Centro=Centro+(B.Centro-Centro)*Peso;
        Campo=H;Yaw=Interp(Yaw,B.Yaw,T);Pitch=Interp(Pitch,B.Pitch,T);
    }
};

// Base común del VI. Es la de FAstraCorazonCorte::HaciaPlano en reposo.
const V BaseVI(1.24,2.48,43.76),DerVI(.79863551,-.60181502,0.);
const V SupVI(-.34518692,-.45807851,.81915204),AntVI(.49297801,.65420391,.57357644);
static V VI(double X,double Y,double Z) { return BaseVI+DerVI*X+SupVI*Y+AntVI*Z; }
static V EnVI(V P) { const V L=P-BaseVI;return V(L|DerVI,L|SupVI,L|AntVI); }

// Estación 35 de camino_1081. La estación 94 del ejercicio de rotura queda aguas abajo.
// Esta sección precede a la primera diagonal de la pieza 1092. El eje Z apunta al origen de la DA.
const V FocoDA(4.824785891,3.490310075,47.008108435);
const V DerechaDA(.873530611645,-.446055214051,-.194882058018);
const V FrenteDA(.354236679563,.307933247592,.883002542397);
const V ProxDA(-.333857223033,-.840364124083,.426998236042);
static V EnDA(V P)
{
    const V L=(P-FocoDA)*10000.;
    return V(L|DerechaDA,L|FrenteDA,L|ProxDA);
}
static V EjesDA(V P) { return DerechaDA*P.X+FrenteDA*P.Y+ProxDA*P.Z; }
static V EnAtlas(V P) { return FocoDA+EjesDA(P)*Esc; }

// Extracción local del contorno de la DA directamente de la malla registrada, en µm.
// Un rayo en cada dirección corta una arista del polígono de esa misma sección.
struct FPerfilDA
{
    static constexpr int32 Rayos=40;
    V Centro;
    double Distancia[Rayos]{};
    double Radio(double A) const
    {
        const double Z=Frac(A/Vuelta)*Rayos;
        const int32 J=int32(Z)%Rayos;
        return Interp(Distancia[J],Distancia[(J+1)%Rayos],Z-std::floor(Z));
    }
};
struct FCanalDA
{
    static constexpr int32 Ultimo=24;
    FPerfilDA Planos[Ultimo+1];
    bool Valido=false;
    FCanalDA()
    {
        const auto& F=Archivo();
        if(!F.Listo) return;
        struct FTri { V P[3]; };
        TArray<FTri> Caras;
        for(int32 J=0;J<F.Indices.Num();J+=3)
        {
            const FPunto& A=F.Puntos[F.Indices[J]];
            if(A.Pieza!=1081 || A.Arco<.06 || A.Arco>4.1) continue;
            Caras.Add(FTri{{EnDA(A.P),EnDA(F.Puntos[F.Indices[J+1]].P),EnDA(F.Puntos[F.Indices[J+2]].P)}});
        }
        for(int32 K=0;K<=Ultimo;++K)
        {
            FPerfilDA& P=Planos[K];
            const double Z=500.*K-6000.;
            struct FBorde { V A,B; };
            TArray<FBorde> Bordes;
            V Media(0.,0.,0.);
            for(const auto& T:Caras)
            {
                V I[2];
                int32 N=0;
                for(int32 H=0;H<3;++H)
                {
                    const V A=T.P[H],B=T.P[(H+1)%3];
                    if((A.Z<Z)!=(B.Z<Z)) I[N++]=A+(B-A)*((Z-A.Z)/(B.Z-A.Z));
                }
                if(N==2) { Bordes.Add(FBorde{I[0],I[1]});Media=Media+I[0]+I[1]; }
            }
            if(Bordes.Num()<3) return;
            Media=Media*(.5/Bordes.Num());
            // Centroide de área, sin depender del orden de las caras ni de la densidad del mallado.
            double Area=0.;
            V Suma(0.,0.,0.);
            for(const auto& B:Bordes)
            {
                const double A=std::abs(((B.A-Media)^(B.B-Media)).Z);
                Area+=A;Suma=Suma+(B.A+B.B+Media)*(A/3.);
            }
            if(Area<1.) return;
            P.Centro=Suma*(1./Area);
            for(int32 H=0;H<FPerfilDA::Rayos;++H)
            {
                const double A=H*Vuelta/FPerfilDA::Rayos;
                const V Rayo(std::cos(A),std::sin(A),0.);
                double Minimo=1.e12;
                for(const auto& B:Bordes)
                {
                    const V Base=B.A-P.Centro,L=B.B-B.A;
                    const double D=(Rayo^L).Z;
                    if(std::abs(D)<1.e-10) continue;
                    const double Fila=(Base^Rayo).Z/D,Longitud=(Base^L).Z/D;
                    if(Fila>=-1.e-7 && Fila<=1.0000001 && Longitud>0.) Minimo=Menor(Minimo,Longitud);
                }
                if(Minimo<=R+50. || Minimo>=2200.) return;
                P.Distancia[H]=Minimo;
            }
        }
        Valido=true;
    }
    V Eje(double Z) const
    {
        const double X=Acota(0.,Ultimo,(Z+6000.)*.002);
        const int32 J=int32(Menor(Ultimo-1.,X));
        return Planos[J].Centro+(Planos[J+1].Centro-Planos[J].Centro)*(X-J);
    }
    double Radio(double Z,double A) const
    {
        const double X=Acota(0.,Ultimo,(Z+6000.)*.002);
        const int32 J=int32(Menor(Ultimo-1.,X));
        return Interp(Planos[J].Radio(A),Planos[J+1].Radio(A),X-J);
    }
};
static const FCanalDA& Conducto() { static const FCanalDA F;return F; }

// Se conservan los vértices originales y su pigmento. Las caras atravesadas se recortan
// contra semiespacios; una misma arista da la misma intersección en los dos triángulos.
struct FPoligono
{
    FMarco P[7];
    int32 N=0;
    FPoligono()=default;
    FPoligono(FMarco A,FMarco B,FMarco C):P{A,B,C},N(3){}
    FPoligono Cortar(V Normal,double Limite) const
    {
        FPoligono Resto;
        for(int32 J=0;J<N;++J)
        {
            const FMarco& A=P[J];const FMarco& B=P[(J+1)%N];
            const double X=((A.P-BaseVI)|Normal)-Limite,Y=((B.P-BaseVI)|Normal)-Limite;
            if(X<=0.) Resto.P[Resto.N++]=A;
            if((X<0. && Y>0.) || (X>0. && Y<0.))
            {
                const double T=X/(X-Y);
                Resto.P[Resto.N++]=FMarco{A.P+(B.P-A.P)*T,(A.N+(B.N-A.N)*T).GetSafeNormal(),Mezcla(A.C,B.C,T)};
            }
        }
        return Resto;
    }
    void Emitir(FAstraPiel& G) const
    {
        if(N<3) return;
        int32 IDs[7];
        for(int32 J=0;J<N;++J)
        {
            IDs[J]=P[J].Referencia;
            if(IDs[J]<0)
            {
                IDs[J]=G.V.Num();
                G.Vertice(P[J].P,P[J].N,P[J].C);
            }
        }
        for(int32 J=1;J+1<N;++J)
        {
            const V Area=(P[J].P-P[0].P)^(P[J+1].P-P[0].P);
            if((Area|Area)>1.e-20) G.Cara(IDs[0],IDs[J],IDs[J+1]);
        }
    }
};

// La ventana longitudinal sólo retira pared lateral distal. El techo y el canto de la
// ventana se rellenan hasta el borde de la cavidad, a partir de intersecciones reales.
// El tono claro representa el alcance del realce, no una medida de viabilidad.
constexpr double Techo=-.91;
struct FLineaVI
{
    double A,B,ZA,ZB;
    double Prof(double S) const {return Interp(ZA,ZB,(S-A)/(B-A));}
};
struct FSeccionVI
{
    const bool Longitudinal;
    const double CorteX;
    TArray<FLineaVI> Lineas;
    TArray<double> Pasos;
    FSeccionVI(bool EsLongitudinal,double X):Longitudinal(EsLongitudinal),CorteX(X){}
    void Intersecar(const V (&P)[3])
    {
        V Q[2];int32 N=0;
        for(int32 J=0;J<3;++J)
        {
            const V A=P[J],B=P[(J+1)%3];
            const double U0=Longitudinal?A.X-CorteX:A.Y-Techo;
            const double U1=Longitudinal?B.X-CorteX:B.Y-Techo;
            if((U0<0.)!=(U1<0.)) Q[N++]=A+(B-A)*(U0/(U0-U1));
        }
        if(N!=2) return;
        auto S=[&](V L){return Longitudinal?L.Y:L.X;};
        const int32 I=S(Q[0])>S(Q[1])?1:0;
        const double A=S(Q[I]),B=S(Q[1-I]);
        if(B-A<1.e-9 || (Longitudinal?A>=Techo:B<=CorteX)) return;
        Lineas.Add(FLineaVI{A,B,Q[I].Z,Q[1-I].Z});
        Pasos.Add(Longitudinal?A:Mayor(A,CorteX));
        Pasos.Add(Longitudinal?Menor(B,Techo):B);
    }
    static double RealceTardio(double Y,double DesdeDentro,bool Seguimiento)
    {
        const double Borde=.08*std::sin(Y*7.)+.05*std::sin(Y*16.+.6);
        const double HaciaAfuera=Seguimiento?1.-Suave(.47+Borde,.58+Borde,DesdeDentro):1.;
        return HaciaAfuera*Suave(-4.42,-3.94,Y+.14*DesdeDentro)*(1.-Suave(-2.13,-1.69,Y+Borde));
    }
    void Banda(FAstraPiel& G,double S0,double S1,const FLineaVI& Inferior,const FLineaVI& Superior,bool Seguimiento,double Brillo) const
    {
        const V Normal=Longitudinal?DerVI:SupVI*(-1.);
        const bool Anterior=Longitudinal && Inferior.Prof(.5*(S0+S1))>2.25;
        const int32 N=Anterior?32:12;
        const int32 B=G.V.Num();
        for(int32 K=0;K<=N;++K)
        {
            const double F=double(K)/N;
            for(int32 T=0;T<2;++T)
            {
                const double S=T==0?S0:S1;
                const double D=Interp(Inferior.Prof(S),Superior.Prof(S),F);
                const V Pos=Longitudinal?VI(CorteX,S,D):VI(S,Techo,D);
                const double H=Ruido(6.2*S+1.5*D,38.*D+2.*S);
                const double Veta=.47+.28*std::cos(82.*D+5.1*S+2.1*H)+.25*std::sin(34.*D-4.*S);
                const double Tono=Unitaria(.57*H+.43*Veta);
                const double Borde=Suave(.83,.99,std::abs(2.*F-1.));
                FColor M=Mezcla(Pigmento(0x9C4141),Pigmento(0xE99074),Tono);
                M=Mezcla(M,Pigmento(0x7A3439),.45*Borde);
                if(Anterior)
                {
                    const double Indice=RealceTardio(S,F,Seguimiento)*Brillo;
                    const FColor Claro=Mezcla(Pigmento(0xFDBA7A),Pigmento(0xFFF5CE),Tono);
                    M=Mezcla(M,Claro,Indice);
                }
                G.Vertice(Pos,Normal,Material(M,233));
            }
        }
        for(int32 K=0;K<N;++K)
        {
            const int32 J=B+2*K;
            if(Superior.Prof(S1)-Inferior.Prof(S1)>1.e-8) G.Cara(J,J+3,J+1);
            if(Superior.Prof(S0)-Inferior.Prof(S0)>1.e-8) G.Cara(J,J+2,J+3);
        }
    }
    void Pintar(FAstraPiel& G,bool Seguimiento,double Brillo)
    {
        if(Pasos.Num()<2) return;
        std::sort(Pasos.GetData(),Pasos.GetData()+Pasos.Num());
        TArray<FLineaVI> Activas;
        for(int32 I=1;I<Pasos.Num();++I)
        {
            const double A=Pasos[I-1],B=Pasos[I],M=.5*(A+B);
            if(B-A<1.e-7) continue;
            Activas.Reset();
            for(const auto& L:Lineas) if(L.A<=M && M<L.B) Activas.Add(L);
            if(Activas.Num()<2 || (Activas.Num()%2)!=0) continue;
            std::sort(Activas.GetData(),Activas.GetData()+Activas.Num(),[M](const FLineaVI& P,const FLineaVI& Q){return P.Prof(M)<Q.Prof(M);});
            const int32 N=1+int32((B-A)/.044);
            for(int32 J=0;J<Activas.Num();J+=2)
                for(int32 K=0;K<N;++K)
                    Banda(G,Interp(A,B,double(K)/N),Interp(A,B,double(K+1)/N),Activas[J],Activas[J+1],Seguimiento,Brillo);
        }
    }
    V BordeAnterior(double S,double F) const
    {
        double D1=-10.,D0=-10.;
        for(const auto& L:Lineas) if(L.A<=S && L.B>S)
        {
            const double D=L.Prof(S);
            if(D>D1){D0=D1;D1=D;} else D0=Mayor(D0,D);
        }
        return VI(CorteX,S,Interp(D0,D1,F));
    }
};

// El color oscuro representa el molde de contraste. Su perfil estrecho pertenece a la
// luz ilustrada; no se atribuye una deformación de la adventicia a la angiografía.
static V Columna(V Q,bool Seguimiento)
{
    const double K=1.-Suave(350.,4730.,std::abs(Q.Z));
    if(K<=0.) return Q;
    const V Base=Conducto().Eje(Q.Z);
    const double Delta=(Seguimiento?.18:.77)*K;
    return V(Base.X+(Q.X-Base.X)*(1.-Delta)+885.*Delta,
             Base.Y+(Q.Y-Base.Y)*(1.-Delta)+185.*Delta,Q.Z);
}
static void Estrechar(FAstraPiel& G,const FMarco& A,const FMarco& B,const FMarco& C,bool Seguimiento)
{
    // La malla original espacia algunas aristas más de 1 cm. Subdividir antes de
    // deformar mantiene el contorno de cada triángulo y evita una pinza poligonal.
    constexpr int32 N=12;
    for(int32 J=0;J<=N;++J)
    {
        const int32 Indice=G.V.Num();
        for(int32 K=0;K<=N-J;++K)
        {
            const double X=double(J)/N,Y=double(K)/N;
            const V P=A.P+(B.P-A.P)*X+(C.P-A.P)*Y;
            const V Q=EnDA(P),L=Columna(Q,Seguimiento);
            const V N0=(A.N+(B.N-A.N)*X+(C.N-A.N)*Y).GetSafeNormal();
            // Transporte de la normal con el diferencial de la transformación local.
            const V DZ=(Columna(Q+V(0.,0.,2.),Seguimiento)-Columna(Q-V(0.,0.,2.),Seguimiento))*.25;
            const double KZ=1.-(Seguimiento?.18:.77)*(1.-Suave(350.,4730.,std::abs(Q.Z)));
            const V NY=V(N0|DerechaDA,N0|FrenteDA,N0|ProxDA);
            const V NS=EjesDA(V(NY.X,NY.Y,KZ*NY.Z-DZ.X*NY.X-DZ.Y*NY.Y)).GetSafeNormal();
            G.Vertice(EnAtlas(L),NS,A.C);
            if(J==0) continue;
            const int32 U0=Indice+K,U1=U0-(N-J+2);
            G.Cara(U1,U0,U1+1);
            if(K>0) G.Cara(U1,U0-1,U0);
        }
    }
}

// Estados de la angiografía. El eje y la bifurcación se mantienen al cambiar de estudio.
static FCamara VistaDA(double Frase)
{
    FCamara C{Cero,16.85,-126.,20.};
    if(Frase<0.) return {FocoDA,5.32,-142.,40.};
    C.Hasta({VI(1.52,-.23,4.02),10.75,-134.,31.},Suave(.88,2.24,Frase));
    C.Hasta({FocoDA,4.92,-140.,40.},Suave(2.58,3.94,Frase));
    C.Hasta({FocoDA,2.58,-139.,49.},Suave(4.05,5.,Frase));
    return C;
}
static void AnclasDA(FAstraDibujo& E,const FCamara& C,bool Seguimiento)
{
    auto Superficie=[&](double Z)
    {
        const V P=Conducto().Eje(Z)+V(0.,Conducto().Radio(Z,.5*PiC),0.);
        return EnAtlas(Columna(P,Seguimiento));
    };
    const bool Abierto=C.Campo>=7.8;
    const bool Origen=C.Campo>=4.8;
    const V Tramo=Superficie(0.);
    E.Rotulo(Tramo,Seguimiento?TEXT("Lesión residual"):TEXT("Estrechez proximal"),1,1.35,0xFFD390);
    E.Rotulo(Origen?V(3.85382,2.42473,47.64878):Superficie(5260.),Origen?TEXT("Origen de la DA"):TEXT("Luz proximal"),-1,2.52,0xFFD9AA);
    E.Rotulo(Abierto?V(5.38972,6.49171,44.14440):Origen?V(5.10609,4.66503,46.30161):Superficie(-5460.),
             Abierto?TEXT("Descendente anterior"):TEXT("Luz distal"),-1,-2.46,0xF2B194);
}
static FCamara VistaVI(double Frase)
{
    FCamara C{V(2.16,2.48,44.21),16.39,-123.,17.};
    const FCamara CorteRM{VI(1.65,-2.75,2.84),7.58,-181.,16.};
    if(Frase<0.) return CorteRM;
    C.Hasta({VI(1.52,-2.49,3.79),10.64,-150.,21.},Suave(.35,1.70,Frase));
    C.Hasta(CorteRM,Suave(1.65,2.87,Frase));
    C.Hasta({VI(1.89,-2.87,4.02),5.23,-190.,13.},Suave(4.61,5.93,Frase));
    C.Hasta({VI(1.02,-1.96,1.31),11.02,-181.,16.},Suave(8.00,9.28,Frase));
    return C;
}
static void Contexto(FAstraDibujo& E,bool Angio,FCamara C,double F,bool Seguimiento)
{
    auto& G=E.Piel[0];
    const auto& D=Archivo();
    const int32 B=G.V.Num();
    const double Ventana=Angio?0.:(F<0.?1.:Suave(1.12,2.37,F));
    const double CorteX=Interp(5.91,1.965,Ventana);
    const double Intensidad=F<0.?1.:.47+.53*Suave(3.4,4.84,F);
    FSeccionVI Canto(true,CorteX),TechoVI(false,CorteX);
    const int32 Total=B+D.Puntos.Num()+(Angio?13500:39000);
    G.V.Reserve(Total);G.N.Reserve(Total);G.C.Reserve(Total);
    G.I.Reserve(G.I.Num()+D.Indices.Num()+(Angio?52500:130000));
    const FColor Contraste=Pigmento(0x522232),Rama=Pigmento(0x78373C);
    const FColor Riego=Pigmento(0xEF965F),Epicardica=Pigmento(0xFF9848);
    for(const auto& Q:D.Puntos)
    {
        FColor M=Realce(Q);
        if(Angio)
        {
            if(Q.Pieza==1081 || Q.Pieza==1139) M=Material(Contraste,241);
            else if(Q.Pieza!=0) M=Material(Rama,241);
            else
            {
                const double L=Unitaria((Q.C.R+.64*Q.C.G)/180.);
                M=Mezcla(M,Pigmento(0xE9B8A0),.19+.35*L);
            }
        }
        else
        {
            if(Q.Pieza==1081) M=Mezcla(M,Epicardica,.78);
            if(Q.Tipo==1) M=Mezcla(M,Riego,Q.Peso*(.58-.38*Ventana));
        }
        G.Vertice(Q.P,Q.N,M);
    }
    auto Marco=[&](int32 I){return FMarco{G.V[B+I],G.N[B+I],G.C[B+I],B+I};};
    for(int32 J=0;J<D.Indices.Num();J+=3)
    {
        const int32 I0=D.Indices[J],I1=D.Indices[J+1],I2=D.Indices[J+2];
        const FPunto& A=D.Puntos[I0];
        if(Angio)
        {
            // La orejuela izquierda (pieza 1952 de ACORON03) normalmente cubre el tramo proximal.
            // Se aparta sólo su extremo anterior. La cámara sigue viendo la base y el miocardio.
            if(I0>=15706 && I0<=17312)
            {
                FPoligono(Marco(I0),Marco(I1),Marco(I2)).Cortar(AntVI,2.02).Emitir(G);
                continue;
            }
            if(A.Pieza==1081 && A.Arco<4.1)
            {
                const double Z0=EnDA(A.P).Z,Z1=EnDA(D.Puntos[I1].P).Z,Z2=EnDA(D.Puntos[I2].P).Z;
                if(Menor(Z0,Menor(Z1,Z2))<4730. && Mayor(Z0,Mayor(Z1,Z2))>-4730.)
                {
                    Estrechar(G,Marco(I0),Marco(I1),Marco(I2),Seguimiento);
                    continue;
                }
            }
        }
        else if(Ventana>0.)
        {
            const V Locales[3]={EnVI(A.P),EnVI(D.Puntos[I1].P),EnVI(D.Puntos[I2].P)};
            const double X=Mayor(Locales[0].X,Mayor(Locales[1].X,Locales[2].X));
            const double Y=Menor(Locales[0].Y,Menor(Locales[1].Y,Locales[2].Y));
            if(A.Tipo==1) { Canto.Intersecar(Locales);TechoVI.Intersecar(Locales); }
            if(X>CorteX && Y<Techo)
            {
                const FPoligono T(Marco(I0),Marco(I1),Marco(I2));
                T.Cortar(DerVI,CorteX).Emitir(G);
                T.Cortar(DerVI*(-1.),-CorteX).Cortar(SupVI*(-1.),-Techo).Emitir(G);
                continue;
            }
        }
        G.Cara(B+I0,B+I1,B+I2);
    }
    if(Angio) { AnclasDA(E,C,Seguimiento);return; }
    if(Ventana>0.)
    {
        Canto.Pintar(G,Seguimiento,Intensidad);
        TechoVI.Pintar(G,Seguimiento,Intensidad);
    }
    if(Ventana<.68)
    {
        E.Rotulo(V(5.38972,6.49171,44.14440),TEXT("Descendente anterior"),-1,2.26,0xFFB17C);
        E.Rotulo(V(7.22982,5.88453,43.13923),TEXT("Territorio de la DA"),1,.47,0xFFD9A1);
        E.Rotulo(V(5.52950,6.77179,41.59438),TEXT("Tramo distal"),-1,-2.21,0xF9B091);
    }
    else if(F>=8.85)
    {
        E.Rotulo(V(5.38972,6.49171,44.14440),TEXT("Descendente anterior"),-1,2.24,0xFFB17C);
        E.Rotulo(Canto.BordeAnterior(-3.18,Seguimiento?.26:.54),
                 Seguimiento?TEXT("Realce parcial"):TEXT("Realce transmural"),-1,-1.31,0xFFE3A2);
        E.Rotulo(VI(1.53,-2.74,3.18),TEXT("Cavidad del VI"),1,-1.67,0xFFC4AD);
    }
    else
    {
        E.Rotulo(Canto.BordeAnterior(-2.24,.94),TEXT("Pared anterior del VI"),-1,2.16,0xFFB187);
        E.Rotulo(Canto.BordeAnterior(-3.18,Seguimiento?.26:.54),
                 Seguimiento?TEXT("Realce parcial"):TEXT("Realce transmural"),1,.65,0xFFE3A2);
        E.Rotulo(Canto.BordeAnterior(-4.02,.04),TEXT("Borde interno"),1,-2.31,0xFFC4AD);
    }
}

// Segunda adquisición: tras la primera aspiración. La placa y el trombo se construyen
// por separado. Ninguna muestra usa la transición placa -> fisura -> cierre del otro relato.
struct FEstudioOCT
{
    FEstado Estado;
    FSecciones S;
    bool Seguimiento;
    explicit FEstudioOCT(bool ControlActual):Estado(0.),S(Estado,1.),Seguimiento(ControlActual)
    {
        for(auto& Q:S.P) Completar(Q);
        // Para los trazadores basta una coordenada acumulada del paso libre de este corte.
        // No inferir velocidades del porcentaje de estenosis de otra adquisición.
        S.Longitud=0.;
        for(int32 J=1;J<S.P.Num();++J)
        {
            const auto& A=S.P[J-1];const auto& B=S.P[J];
            S.Longitud+=.5*(B.Z-A.Z)*(A.Visible+B.Visible);
            S.Integral[J]=S.Longitud;
        }
    }
    void Completar(FPlano& Q) const
    {
        const V C=Conducto().Eje(Q.Z);
        Q.X=C.X;Q.Y=C.Y;
        Q.Q=515.*Cuadrado(Mayor(0.,1.-Cuadrado(Q.Z/3370.)));
        Q.Grueso=Menor(Q.Q,203.+12.*std::cos(.007*Q.Z));
        Q.Cap=Q.Grueso;
        Q.Retiro=0.; // cubierta continua, sin simular pérdida celular ni una cavidad
        const double U0=Q.Z-120.;
        const double M=Mayor(0.,1.-Cuadrado(U0/(U0<0.?1430.:1200.)));
        const double Veta=.064*std::sin(.012*Q.Z)+.053*std::cos(.021*Q.Z)+.022*std::cos(.048*Q.Z);
        Q.Tapon=Seguimiento?0.:.365*std::sqrt(M)*(1.+Veta);
        Q.Prof=0.;Q.Visible=(Q.Derecha(1.)-Q.Borde(1.,0.))/(2.*R);
    }
    FPlano Seccion(double Z) const {FPlano Q(Z,Estado,1.);Completar(Q);return Q;}
};

static void Envoltura(FSuperficies& G,const FSecciones& S,const FAbertura& A)
{
    constexpr int32 Pasos=32;
    G.Empezar(Pasos+1,S.P.Num());
    for(const FPlano& P:S.P)
    {
        for(int32 J=0;J<=Pasos;++J)
        {
            const double Ang=A.Angulo(P.Z,double(J)/Pasos);
            const double L=Conducto().Radio(P.Z,Ang);
            const double K=.44+.21*std::sin(9.*Ang+.003*P.Z)+.14*std::cos(24.*Ang-.002*P.Z);
            G.Punto(P.P(L*std::cos(Ang),L*std::sin(Ang)),Mezcla(Pigmento(0x9E483C),Pigmento(0xDA8065),K));
        }
    }
    G.Pintar(false);
    ParedInterior(G,S,A);
    G.Acabado=233;
    for(int32 Lado=0;Lado<2;++Lado)
    {
        // Corte material. Adventicia y media en las dos paredes. La placa fibroadiposa
        // conserva el mismo volumen bajo la cubierta al comparar las dos adquisiciones.
        constexpr int32 N=16,NP=12;
        G.Empezar(1+N+(Lado==0?NP:0),S.P.Num());
        for(const FPlano& P:S.P)
        {
            const double Ang=A.Angulo(P.Z,Lado);
            const double X=std::cos(Ang),Y=std::sin(Ang);
            const double Externo=Conducto().Radio(P.Z,Ang);
            for(int32 J=0;J<=N;++J)
            {
                const double T=double(J)/N,D=Interp(Externo,R,T);
                const double Fibra=Ruido(P.Z*.0045,T*24.)+.16*std::sin(.027*P.Z+T*25.);
                const bool Intima=J>=N-2;
                const FColor Medio=Mezcla(Pigmento(0x9E4347),Pigmento(0xDB8068),Unitaria(Fibra));
                const FColor B=Intima?Pigmento(J==N-2?0x853B40:0xF3BC96):J==5?Pigmento(0x934843):J<5?Pigmento(0xCD896B):Medio;
                G.Punto(P.P(X*D,Y*D+5.*Fibra*std::sin(PiC*T)),Luz(B,.77+.36*Fibra));
            }
            if(Lado!=0) continue;
            for(int32 J=1;J<=NP;++J)
            {
                const bool EsCubierta=J>=8;
                const double T=EsCubierta?(J-7.)/5.:J/7.;
                const double Prof=EsCubierta?P.Q-P.Cap+P.Cap*T:(P.Q-P.Cap)*T;
                const double Fibra=Ruido(Prof*.029,P.Z*.0067);
                const double K=Unitaria(.25+.36*Fibra+.34*Ruido(P.Z*.015,Prof*.011));
                FColor Mat=EsCubierta?Mezcla(Pigmento(0xD49373),Pigmento(0xFFDFAB),K):
                                      Mezcla(Pigmento(0xA85A3A),Pigmento(0xE8AE69),K);
                if(J==NP) Mat=Pigmento(0xFFE3B2);
                const double Altura=std::sin(PiC*T)*Suave(0.,74.,EsCubierta?P.Cap:P.Q-P.Cap)*(4.+5.*Fibra);
                G.Punto(P.P(X*R+X*X*Prof,Y*R+Altura),Mat);
            }
        }
        G.Pintar(Lado==0);
    }
}

static void Textura(FAstraPiel& G,const FEstudioOCT& D)
{
    for(uint32 I=0;I<1670;++I)
    {
        const uint32 Sem=5417u+I*37u;
        const bool Ag=I>=880;
        if(Ag && D.Seguimiento) break;
        const double Z=(Semilla(Sem)-.5)*(Ag?2670.:8410.);
        const FPlano P=D.Seccion(Z);
        const double T=.07+.86*Semilla(Sem+2u);
        const double Base=P.Izquierda(1.,0.),Paso=P.Borde(1.,0.)-Base;
        const double Signo=I%2u==1u?1.:-1.;
        const double X=Ag?Base+T*Paso:P.X+Signo*Interp(R,Conducto().Radio(Z,Signo>0.?0.:PiC),T);
        const double Y=P.Y+(Ag?RelieveTrombo(X,Z)*std::sin(PiC*T)+1.4:3.5);
        const double R0=2.1+(Ag?14.8:5.3)*Semilla(Sem+3u);
        if(Ag && (Paso*T<22. || Paso*(1.-T)<22.)) continue;
        const double Veta=Ruido(X*.016,Z*.005);
        const FColor Mat=Ag?Mezcla(Pigmento(0x7F1926),Pigmento(0xEDC1A4),Unitaria(.45*Veta+.55*Semilla(Sem+6u))):
                             Mezcla(Pigmento(0x78303B),Pigmento(0xF2AD89),Semilla(Sem+6u));
        Islote(G,V(X,Y,Z),R0,5.+15.*Semilla(Sem+7u),Ag?4.5:1.4,2.2*Semilla(Sem+8u)-1.1,Mat,Sem,7);
    }
}

static void VecinosDA(FAstraPiel& G)
{
    const auto& F=Archivo();
    // Plano de disección por detrás del vaso. En la pared inclinada que cubre el vaso
    // se presenta la cara del corte y se conserva la continuidad del lecho miocárdico.
    constexpr double Plano=-1320.;
    auto Punto=[&](V P,V N,FColor C)
    {
        const V Q=EnDA(P);
        const double Corte=Suave(Plano-400.,Plano,Q.Y);
        const double Veta=Ruido(.006*Q.X+.0024*Q.Z,.0015*Q.Z);
        const double M=Ruido(.0023*Q.X+.001*Q.Z,.00063*Q.Z);
        const V Normal=(N+(FrenteDA-N)*Corte+DerechaDA*(.13*Veta-.065)).GetSafeNormal();
        const FColor Rojo=Mezcla(C,Pigmento(0x8A3738),Corte*.56);
        G.Vertice(P+FrenteDA*(Menor(0.,Plano-Q.Y)*Esc),Normal,Luz(Rojo,.28+.17*Veta+.11*M));
    };
    for(int32 J=0;J<F.Indices.Num();J+=3)
    {
        const FPunto& A=F.Puntos[F.Indices[J]];
        if(A.Tipo!=1) continue;
        const V Delta=A.P-FocoDA;
        if((Delta|Delta)>3.1) continue;
        const FPunto& B=F.Puntos[F.Indices[J+1]];
        const FPunto& C=F.Puntos[F.Indices[J+2]];
        constexpr int32 N=6;
        for(int32 X=0;X<=N;++X)
        {
            const int32 Inicio=G.V.Num();
            for(int32 Y=0;Y<=N-X;++Y)
            {
                const double I=double(X)/N,L=double(Y)/N;
                const FColor T=Mezcla(A.C,Mezcla(B.C,C.C,L/Mayor(.001,I+L)),I+L);
                Punto(A.P+(B.P-A.P)*I+(C.P-A.P)*L,A.N+(B.N-A.N)*I+(C.N-A.N)*L,T);
                if(X==0) continue;
                const int32 U0=Inicio+Y,U1=U0-(N-X+2);
                G.Cara(U1,U0,U1+1);
                if(Y>0) G.Cara(U1,U0-1,U0);
            }
        }
    }
}
static FCamara Longitudinal(FAstraDibujo& E,double F,double Segundos,bool Seguimiento)
{
    FAstraPiel& G=E.Piel[0];
    const FEstudioOCT D(Seguimiento);
    const FAbertura Abierta(1.);
    VecinosDA(G);
    const int32 B=G.V.Num();
    FSuperficies H(G);
    Envoltura(H,D.S,Abierta);
    H.Acabado=241;
    const double Camino=Desplazamiento(Segundos)*1350.;
    const bool Introducir=F>=.92 && F<3.18;
    const double InstanteSonda=Suave(.92,1.84,F)*(1.-Suave(2.78,3.18,F));
    const bool Sonda=Introducir && InstanteSonda>.54;
    const int32 BFluido=G.V.Num();
    Sangre(H,D.S,Camino,.45);
    if(Introducir)
        for(int32 J=BFluido;J<G.V.Num();++J) G.C[J]=Mezcla(G.C[J],Pigmento(0x411C25),.89*InstanteSonda);
    if(!Seguimiento) Trombo(H,D.S);
    Textura(G,D);
    if(!Sonda) Eritrocitos(G,D.S,Camino,2.1,.45);
    // Las rutinas del material trabajan en la base original de Detalle::Desde.
    // Transportar una sola vez la sección y sus normales a la estación proximal.
    for(int32 I=B;I<G.V.Num();++I)
    {
        G.V[I]=EnAtlas(Local(G.V[I]));
        const V N=G.N[I];
        G.N[I]=EjesDA(V(N|U,N|Ojo,N|W));
    }
    const auto CentroLuz=[&](double Z,double T)
    {
        const auto P=D.Seccion(Z);
        const double A=P.Borde(1.,0.),Ancho=P.Derecha(1.)-A;
        return EnAtlas(V(A+T*Ancho,P.Y+FormaFluida(T,Ancho),Z));
    };
    const auto Superficie=[&](double Z,double Retiro)
    {
        const auto P=D.Seccion(Z);
        return EnAtlas(V(P.Izquierda(1.,0.)-Retiro,P.Y+4.,Z));
    };
    const FPlano M=D.Seccion(120.);
    const V Ancla=EnAtlas(V(Interp(M.Izquierda(1.,0.),M.Borde(1.,0.),.62),M.Y+18.,M.Z));
    const double Zoom=F<0.?.49:Suave(3.82,5.08,F)*(1.-.59*Suave(8.39,9.04,F));
    const double Entrada=F<0.?1.:Suave(0.,1.,F);
    const FCamara Global{FocoDA,.818,-139.,58.};
    FCamara C=Global;
    C.Hasta({FocoDA,.719,-139.,62.00670695},Entrada);
    C.Hasta({EnAtlas(V(-290.,0.,0.)),.448,-139.,62.00670695},Zoom);
    if(Introducir)
    {
        // Sólo durante la explicación del instrumento. La trayectoria evita la superficie del trombo.
        const double Z=Interp(4970.,100.,InstanteSonda);
        auto Pos=[](double A)
        {
            const V Base=Conducto().Eje(A);
            return EnAtlas(Base+V(491.,3.,0.));
        };
        TArray<V> Tubo;
        for(int32 J=0;J<=28;++J) Tubo.Add(Pos(Interp(Z,5540.,J/28.)));
        E.Tubo(Tubo,.032,0x73ADB5,18);
        TArray<V> Cabeza;
        Cabeza.Add(Pos(Z));Cabeza.Add(Pos(Z+320.));
        E.Tubo(Cabeza,.035,0xD6EFDF,18);
        if(Sonda) E.Rotulo(Pos(Z+160.)+FrenteDA*.035,TEXT("Sonda de OCT"),1,2.18,0x98E8E2);
    }
    if(!Sonda)
    {
        E.Rotulo(Seguimiento?Superficie(878.,306.):Ancla,Seguimiento?TEXT("Placa estable"):TEXT("Trombo mural"),1,1.45,0xFFC49D);
    }
    E.Rotulo(Superficie(-930.,65.),TEXT("Cubierta continua"),-1,-1.23,0xFFDB9D);
    if(Sonda) E.Rotulo(CentroLuz(-1320.,.64),TEXT("Luz arterial"),1,-2.19,0xFFAC96);
    else if(!Seguimiento && (F<0. || F>=4.45))
        E.Rotulo(Superficie(754.,295.),TEXT("Placa"),-1,2.08,0xFFBB7A);
    else E.Rotulo(CentroLuz(-1090.,.66),TEXT("Luz arterial"),1,-2.16,0xFFAC96);
    return C;
}
} // Caso

void ConstruirCaso(FAstraDibujo& E,int32 K,double Segundos,double Frase,bool Control,
                   FVector& CentroCM,double& AltoCM,double& GiroGrados,double& ElevGrados)
{
    const double F=std::isfinite(Frase)?Frase:-1.;
    const double T=std::isfinite(Segundos)?Segundos:0.;
    Caso::FCamara C{Detalle::Cero,16.85,-126.,20.};
    if(Detalle::Archivo().Listo && K>=4 && K<=6)
    {
        if(K==6)
        {
            C=Caso::VistaVI(F);
            Caso::Contexto(E,false,C,F,Control);
        }
        else if(Caso::Conducto().Valido)
        {
            if(K==4)
            {
                C=Caso::VistaDA(F);
                Caso::Contexto(E,true,C,F,Control);
            }
            else C=Caso::Longitudinal(E,F,T,Control);
        }
    }
    CentroCM=C.Centro;AltoCM=C.Campo;GiroGrados=C.Yaw;ElevGrados=C.Pitch;
}
} // AstraCoronariaFocal
