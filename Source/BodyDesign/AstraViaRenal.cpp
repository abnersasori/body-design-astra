// Anatomy Astra. Un solo encuadre frontal en cinco acercamientos reversibles.
// Cuerpo y superficies renales de TotalSegmentator v2 s0667, CC BY 4.0.
// DOI 10.5281/zenodo.10047292. El corte sigue la malla de la serie a escala común.
// Trayectos hiliares y detalles internos representativos. No son segmentaciones.
// Se invoca tras E.Inicia() en lugar del despacho normal. El atlas controla el reloj.
#include "AstraAtlas.h"

namespace AstraRutaRinon
{
    using V=FVector;
    using Ruta=TArray<V>;
    using Pieza=AstraDatos::FPiezaTC;
    static constexpr double Pi=3.14159265358979323846;
    static constexpr double Plano=-42.; // mm, sistema local de la serie s0667
    static constexpr double UnidadG=.066,UnidadB=.075; // proporciones de dibujo, no calibres medidos
    static constexpr uint32 Arteria=0xC44A40,Vena=0x6964B5,Sal=0xF6CF83,Agua=0x81DAD6;
    static constexpr uint32 Sangre=0xFF9580,Azul=0xB1B0FF,Oro=0xFFCE86,Fondo=0x09131F;
    static V CentroNefrona(){return V(70.,-40.7,11.4);}
    static V CentroGlom(){return CentroNefrona()+V(-1.6,.40,2.40);}
    // El borde inferior del asa capilar frontal desemboca en el plano de r_barrera.
    static V CentroPared(){return V(0.,2.55,-2.095);}
    static double Paso(double X,double A,double B)
    {
        const double T=FMath::Clamp((X-A)/(B-A),0.,1.);
        return T*T*(3.-2.*T);
    }
    static uint32 Mezcla(uint32 A,uint32 B,double T)
    {
        const auto C=[&](int32 Bit)
        {
            const double X=double((A>>Bit)&255u),Y=double((B>>Bit)&255u);
            return uint32(.5+X+(Y-X)*T)<<Bit;
        };
        return C(16)|C(8)|C(0);
    }
    struct FMarco
    {
        V O;
        double S;
        V operator()(const V& P)const{return O+P*S;}
        FMarco Hijo(const V& P,double K)const{return {(*this)(P),S*K};}
    };
    // La escala es logarítmica. El objetivo del tramo viaja en pantalla sin
    // sobrepasar el centro. Los derivados se anulan en cada parada de la guía.
    static FMarco Encuadre(double Nivel)
    {
        const V Centros[]={
            V(0.,-22.,0.),V(52.,-34.,-22.5),V(82.,Plano,1.8),
            CentroNefrona(),CentroGlom(),CentroGlom()+CentroPared()*UnidadG
        };
        const double Escalas[]={.0163,.107,.276,1.08,1./UnidadG,1./(UnidadG*UnidadB)};
        const int32 J=FMath::Clamp(int32(Nivel),0,4);
        const double T=Paso(Nivel,double(J),double(J+1));
        const double S=Escalas[J]*FMath::Pow(Escalas[J+1]/Escalas[J],T);
        const V Ancla=Centros[J+1];
        const V Anterior=(Ancla-Centros[J])*Escalas[J];
        const V Pantalla=Anterior*(1.-T)+(J==4?V(0.,0.,.35*T):V::ZeroVector);
        return {Pantalla-Ancla*S,S};
    }
    static void Curva(Ruta& R,V A,V B,V C,V D,int32 N=12)
    {
        for(int32 I=R.Num()?1:0;I<=N;++I)
        {
            const double T=double(I)/N,U=1.-T;
            R.Add(A*(U*U*U)+B*(3.*U*U*T)+C*(3.*U*T*T)+D*(T*T*T));
        }
    }
    static V Sobre(const Ruta& P,double T)
    {
        const double X=FMath::Clamp(T,0.,1.)*(P.Num()-1);
        const int32 I=FMath::Min(int32(X),P.Num()-2);
        return P[I]+(P[I+1]-P[I])*(X-I);
    }
    static void Canal(FAstraDibujo& E,const FMarco& M,const Ruta& P,double Radio,
        uint32 Tinte,uint32 Pulso=0,double Avance=0.,int32 Cantidad=0,int32 Lados=9)
    {
        const double R=Radio*M.S;
        if(P.Num()<2||R<.0015)return;
        Ruta Q;Q.Reserve(P.Num());
        for(const V& Punto:P)Q.Add(M(Punto));
        E.Tubo(Q,R,Tinte,Lados);
        if(!Pulso||Cantidad<1||R<.012)return;
        // Bandas de dirección. Su paso ilustra el trayecto, no estima una velocidad.
        for(int32 J=0;J<Cantidad;++J)
        {
            const double T=FMath::Fmod(Avance+double(J)/Cantidad,1.);
            const double A=FMath::Max(0.,T-.020),B=FMath::Min(1.,T+.020);
            E.Tubo({Sobre(Q,A),Sobre(Q,(A+B)*.5),Sobre(Q,B)},R*1.055,Pulso,7);
        }
    }
    static void Localiza(FAstraDibujo& E,V Centro,double Radio,uint32 Color=Oro)
    {
        // Cuatro arcos abiertos conservan visible el detalle que se va a ampliar.
        for(int32 J=0;J<4;++J)
        {
            Ruta Q;
            for(int32 I=0;I<=6;++I)
            {
                const double T=(.12+.5*J+.26*I/6.)*Pi;
                Q.Add(Centro+V(FMath::Cos(T),0.,FMath::Sin(T))*Radio);
            }
            E.Tubo(Q,.026,Color,6);
        }
    }
    // Reducción determinista para el contexto periférico. Se agrupan vértices
    // vecinos del mismo órgano. Ningún riñón ni vaso central usa esa reducción.
    static void ContextoPieza(FAstraDibujo& E,const FMarco& M,const Pieza& P,double PasoMm,uint32 Color)
    {
        if(!P.V.Num()||P.N.Num()!=P.V.Num())return;
        const V Minimo=P.Centro-P.Tam*.5-V(PasoMm);
        const int32 NX=3+int32(P.Tam.X/PasoMm),NY=3+int32(P.Tam.Y/PasoMm),NZ=3+int32(P.Tam.Z/PasoMm);
        TArray<int32> Celdas,Mapa,Cuenta,Indices;
        Celdas.Init(-1,NX*NY*NZ);Mapa.Reserve(P.V.Num());
        Ruta Pos,Normales;
        for(int32 J=0;J<P.V.Num();++J)
        {
            const V Q=(P.V[J]-Minimo)/PasoMm;
            const int32 X=FMath::Clamp(int32(Q.X),0,NX-1);
            const int32 Y=FMath::Clamp(int32(Q.Y),0,NY-1);
            const int32 Z=FMath::Clamp(int32(Q.Z),0,NZ-1);
            int32& K=Celdas[X+NX*(Y+NY*Z)];
            if(K<0){K=Pos.Add(P.V[J]);Normales.Add(P.N[J]);Cuenta.Add(1);}
            else {Pos[K]+=P.V[J];Normales[K]+=P.N[J];++Cuenta[K];}
            Mapa.Add(K);
        }
        for(int32 J=0;J<Pos.Num();++J)
        {
            Pos[J]=Pos[J]/double(Cuenta[J]);
            if(!Normales[J].Normalize())Normales[J]=V::UpVector;
        }
        Indices.Reserve(Pos.Num()*6);
        for(int32 J=0;J+2<P.I.Num();J+=3)
        {
            const int32 I=Mapa[P.I[J]],K=Mapa[P.I[J+1]],L=Mapa[P.I[J+2]];
            if(I!=K&&K!=L&&L!=I){Indices.Add(I);Indices.Add(K);Indices.Add(L);}
        }
        E.Superficie(Pos,Normales,Indices,Color,M.O,V(M.S));
    }
    static void Tronco(FAstraAtlas& A,const FMarco& M,double Nivel)
    {
        if(Nivel>=.88)return;
        auto& E=A.E;
        const double Atenuar=Paso(Nivel,.24,.86);
        for(const auto& P:A.TC.Lista)
        {
            if(P.Caso!=TEXT("s0667"))continue;
            const V Centro=M(P.Centro),Tam=P.Tam*(.5*M.S);
            if(FMath::Abs(Centro.X)-Tam.X>14.||FMath::Abs(Centro.Z)-Tam.Z>8.3)continue;
            const FString& Id=P.Id;
            double K=0.;uint32 Color=0xA5ACB2;
            E.Capa=1;
            if(Id.StartsWith(TEXT("rib_")))K=9.;
            else if(Id.StartsWith(TEXT("vertebrae_")))K=14.;
            else if(Id.StartsWith(TEXT("hip_"))||Id==TEXT("sternum")||Id==TEXT("sacrum"))K=11.;
            else if(Id.StartsWith(TEXT("clavicula_")))K=9.;
            else if(Id.StartsWith(TEXT("lung_"))){K=14.;Color=0x577D91;}
            else if(Id==TEXT("heart")){K=9.;Color=0xBF675E;E.Capa=0;}
            else if(Id.StartsWith(TEXT("iliac_"))){K=7.;Color=Id.StartsWith(TEXT("iliac_artery"))?0x994442:0x625F92;E.Capa=0;}
            if(K>0.)if(const Pieza* D=A.TC.Busca(Id))ContextoPieza(E,M,*D,K,Mezcla(Color,Fondo,Atenuar));
        }
        E.Capa=0;
    }
    static void Conexion(FAstraDibujo& E,const FMarco& M,int32 Lado,double Nivel)
    {
        const bool Izq=Lado>0;
        const double R=Izq?1.-Paso(Nivel,1.40,1.94):1.-Paso(Nivel,.72,.97);
        if((!Izq&&Nivel>1.10)||R<=.001)return;
        Ruta Ar,Ve,Ur;
        if(Izq)
        {
            Curva(Ar,V(17.,-22.,-10.),V(37.,-26.,-7.),V(51.,-35.,-11.),V(82.,-42.,-12.),20);
            Curva(Ve,V(82.,-39.,-19.),V(60.,-30.,-18.),V(42.,-6.,-21.),V(12.,-4.,-21.));
            Curva(Ve,V(12.,-4.,-21.),V(0.,-4.,-21.),V(-6.,-9.,-20.),V(-15.,-12.,-19.));
            Curva(Ur,V(82.,-42.,-28.),V(54.,-41.,-30.),V(41.,-38.,-57.),V(42.,-32.,-104.));
            Curva(Ur,V(42.,-32.,-104.),V(46.,-3.,-149.),V(57.,-65.,-183.),V(20.,-52.,-233.));
        }
        else
        {
            Curva(Ar,V(8.,-31.,-8.),V(-18.,-43.,-8.),V(-47.,-43.,-9.),V(-67.,-46.,-14.),20);
            Curva(Ve,V(-68.,-41.,-20.),V(-43.,-32.,-20.),V(-34.,-19.,-19.),V(-19.,-17.,-18.));
            Curva(Ur,V(-69.,-45.,-27.),V(-45.,-36.,-33.),V(-41.,-35.,-64.),V(-42.,-32.,-112.));
            Curva(Ur,V(-42.,-32.,-112.),V(-48.,-4.,-147.),V(-59.,-63.,-183.),V(-20.,-52.,-233.));
        }
        const double T=E.T*FMath::Clamp(E.Flujo.PerfusionRenal/1100.,0.,1.6);
        Canal(E,M,Ar,2.9*R,Arteria,Sangre,T*.29,3,12);
        Canal(E,M,Ve,3.7*R,Vena,Azul,T*.235,3,12);
        Canal(E,M,Ur,1.95*R,0xDEA870,Sal,E.T*.081,5,10);
        E.Bola(M(Ur[0]+V(-Lado*5.,0.,0.)),V(9.,4.4,5.1)*(M.S*R),0xDB985E,FRotator(15.*Lado,0.,0.),12);
    }
    struct FSegmento
    {
        V A,B;
        V En(double Z)const{return A+(B-A)*((Z-A.Z)/(B.Z-A.Z));}
    };
    struct FTramo{V Abajo,Arriba;};
    static void Rellenar(FAstraDibujo& E,const FMarco& M,const TArray<FSegmento>& Lineas,uint32 Color)
    {
        // El corte puede ser cóncavo o contener varias islas. Una banda entre dos
        // alturas consecutivas sólo tiene aristas lineales, ordenadas por X.
        TArray<double> Alturas;
        for(const FSegmento& L:Lineas){Alturas.Add(L.A.Z);Alturas.Add(L.B.Z);}
        Alturas.Sort();TArray<FTramo> Cruces;
        Ruta Puntos;TArray<int32> Indices;
        for(int32 J=1;J<Alturas.Num();++J)
        {
            const double Z0=Alturas[J-1],Z1=Alturas[J],Zi=(Z0+Z1)*.5;
            if(Z1-Z0<1.e-7)continue;
            Cruces.Reset();
            for(const FSegmento& L:Lineas)if((L.A.Z<Zi)!=(L.B.Z<Zi))Cruces.Add(FTramo{L.En(Z0),L.En(Z1)});
            Cruces.Sort([](const FTramo& A,const FTramo& B){return A.Abajo.X+A.Arriba.X<B.Abajo.X+B.Arriba.X;});
            for(int32 I=0;I+1<Cruces.Num();I+=2)
            {
                const int32 B=Puntos.Num();
                Puntos.Add(M(Cruces[I].Abajo));Puntos.Add(M(Cruces[I].Arriba));
                Puntos.Add(M(Cruces[I+1].Arriba));Puntos.Add(M(Cruces[I+1].Abajo));
                Indices.Add(B);Indices.Add(B+1);Indices.Add(B+2);
                Indices.Add(B);Indices.Add(B+2);Indices.Add(B+3);
            }
        }
        if(Puntos.Num())E.Malla(Puntos,Indices,Color);
    }
    static void Seccion(FAstraDibujo& E,const FMarco& M,const Pieza& P,double Nivel)
    {
        const double Y=-8.+(Plano+8.)*Paso(Nivel,1.04,1.69);
        const double Apaga=Paso(Nivel,2.08,3.30);
        Ruta Pos,Norm;TArray<int32> Indices;TArray<FSegmento> Lineas;
        Pos.Reserve(P.NT*2);Norm.Reserve(P.NT*2);Indices.Reserve(P.I.Num());
        for(int32 J=0;J+2<P.I.Num();J+=3)
        {
            const int32 B=Pos.Num();
            V Cortes[2]={V::ZeroVector,V::ZeroVector};int32 N=0;
            for(int32 K=0;K<3;++K)
            {
                const int32 I=P.I[J+K],L=P.I[J+(K+1)%3];
                const V A=P.V[I],D=P.V[L];
                if(A.Y<=Y){Pos.Add(A);Norm.Add(P.N[I]);}
                if((A.Y<=Y)!=(D.Y<=Y))
                {
                    const double U=(Y-A.Y)/(D.Y-A.Y);
                    const V C=A+(D-A)*U;
                    Cortes[N++]=C;Pos.Add(C);
                    Norm.Add((P.N[I]+(P.N[L]-P.N[I])*U).GetSafeNormal());
                }
            }
            if(N==2)Lineas.Add(FSegmento{Cortes[0],Cortes[1]});
            for(int32 K=B+2;K<Pos.Num();++K){Indices.Add(B);Indices.Add(K-1);Indices.Add(K);}
        }
        E.Superficie(Pos,Norm,Indices,Mezcla(0xB05A46,Fondo,Apaga),M.O,V(M.S));
        Rellenar(E,M,Lineas,Mezcla(0xB86350,Fondo,Apaga));
    }
    static void Organos(FAstraAtlas& A,const FMarco& M,double Nivel)
    {
        auto& E=A.E;
        const auto Mostrar=[&](const TCHAR* Nombre,uint32 Color)
        {
            if(const auto* P=A.TC.Busca(Nombre))if(P->Caso==TEXT("s0667"))
                E.Superficie(P->V,P->N,P->I,Color,M.O,V(M.S));
        };
        Tronco(A,M,Nivel);
        if(Nivel<.70)Mostrar(TEXT("urinary_bladder"),0xCC976C);
        if(Nivel<.97)Mostrar(TEXT("kidney_right"),Mezcla(0x8F5247,Fondo,Paso(Nivel,.69,.96)));
        if(Nivel<1.78)
        {
            const double Atenuar=Paso(Nivel,1.10,1.76);
            Mostrar(TEXT("aorta"),Mezcla(0xAC373A,Fondo,Atenuar));
            Mostrar(TEXT("inferior_vena_cava"),Mezcla(0x534E90,Fondo,Atenuar));
        }
        if(Nivel<=1.04)Mostrar(TEXT("kidney_left"),0xB05A46);
        else if(Nivel<3.30)
        {
            if(const auto* P=A.TC.Busca(TEXT("kidney_left")))if(P->Caso==TEXT("s0667"))Seccion(E,M,*P,Nivel);
        }
        Conexion(E,M,1,Nivel);Conexion(E,M,-1,Nivel);
    }
    static void Piramide(FAstraDibujo& E,const FMarco& M,V Base,V Papila,double Ancho,double Ganancia)
    {
        // Conos medulares y sus estrías se representan sobre la cara del corte.
        // La TC aporta el borde de la superficie, no la identificación de cada cono.
        const V Eje=Papila-Base;
        const V Lado=V(-Eje.Z,0.,Eje.X).GetSafeNormal();
        Ruta Puntos;TArray<int32> Indices;
        constexpr int32 Bandas=8,N=16;
        for(int32 J=0;J<=Bandas;++J)
        {
            const double U=double(J)/Bandas;
            const double R=Ancho*(.93-.80*U+.08*FMath::Sin(U*Pi));
            for(int32 K=0;K<N;++K)
            {
                const double A=K*2.*Pi/N;
                const V P=Base+Eje*U+Lado*(R*FMath::Cos(A))+V(0.,.055+.36*FMath::Sin(A)*Ganancia,0.);
                Puntos.Add(M(P));
                if(J>0)
                {
                    const int32 I=(J-1)*N+K,H=(J-1)*N+(K+1)%N;
                    Indices.Add(I);Indices.Add(H+N);Indices.Add(H);
                    Indices.Add(I);Indices.Add(I+N);Indices.Add(H+N);
                }
            }
        }
        E.Malla(Puntos,Indices,Mezcla(Fondo,0x7E3842,Ganancia));
        for(int32 K=-3;K<=3;++K)
        {
            const V A=Base+Lado*(K*Ancho*.20)+V(0.,.08+.36*Ganancia,0.);
            const V B=Papila+Lado*(K*Ancho*.025)+V(0.,.08+.36*Ganancia,0.);
            Canal(E,M,{A,B},.12*Ganancia,0xD78E71,0,0.,0,6);
        }
        E.Bola(M(Papila+V(0.,.30,0.)),V(.86,.30,.70)*(Ganancia*M.S),0xECBB82,FRotator::ZeroRotator,8);
    }
    static void Corteza(FAstraDibujo& E,const FMarco& M,double Nivel)
    {
        const double G=Paso(Nivel,1.60,1.87)*(1.-Paso(Nivel,2.31,2.96));
        if(G<.042)return;
        const auto P=[](double X,double Z){return V(X,Plano,Z);};
        Piramide(E,M,P(69.8,9.5),P(71.1,2.1),5.05,G);
        Piramide(E,M,P(82.,6.1),P(77.,.2),4.38,G);
        Piramide(E,M,P(91.3,-1.6),P(81.4,-5.3),4.71,G);
        Piramide(E,M,P(96.6,-12.),P(83.2,-14.),4.29,G);
        Piramide(E,M,P(98.7,-23.8),P(83.,-23.),4.5,G);
        const double W=Plano+.64;
        Ruta Pelvis;Curva(Pelvis,V(71.,W,2.),V(78.,W,1.),V(76.,W,-14.),V(81.,W,-28.));
        Canal(E,M,Pelvis,1.02*G,0xEBB778,Sal,E.T*.22,4);
        for(const V& Papila:{V(77.,W,.2),V(81.4,W,-5.3),V(83.2,W,-14.),V(83.,W,-23.)})
        {
            const V Fin=Sobre(Pelvis,.24+(.2-Papila.Z)*.026);
            Canal(E,M,{Papila,Fin},.65*G,0xEBB778);
        }
        // Arteria interlobar, arco en la base de una pirámide y ramas corticales.
        Ruta Ar;
        Curva(Ar,V(80.,W,-12.),V(78.,W,-4.),V(76.,W,5.),V(75.,W,9.4));
        Curva(Ar,Ar.Last(),V(71.,W,10.4),V(68.,W,10.3),V(63.6,W,9.45));
        Canal(E,M,Ar,.38*G,0x9B363E,0xF18362,E.T*.19,4);
        for(int32 J=0;J<6;++J)
        {
            const V Inicio=Sobre(Ar,.54+J*.087);
            const double Altura=J==0?13.2:15.+FMath::Sin(1.4*J)*.83;
            const V Fin(Inicio.X-.45,W,Altura);
            Canal(E,M,{Inicio,Fin},.138*G,0x9B363E);
            for(int32 K=0;K<3;++K)
            {
                const V Pie=Inicio+(Fin-Inicio)*(.29+K*.31);
                const V O=Pie+V(.64,.065,.23);
                if((O-CentroGlom()).Size()<1.65)continue;
                Canal(E,M,{Pie,O},.062*G,0x9B363E,0,0.,0,6);
                E.Bola(M(O),V(.235,.17,.219)*(G*M.S),0xE79976,FRotator::ZeroRotator,8);
            }
        }
    }
    static V Empalme(V P){return V(-1.6,.4,2.4)+P*UnidadG;}
    static V Llegada(){return V(-6.0,0.,2.48);}
    static V Retorno(){return V(-6.0,0.,-2.26);}
    static V Salida(){return V(4.86,0.,-.35);}
    static void Nefrona(FAstraDibujo& E,const FMarco& N,double Nivel)
    {
        const double Abre=Paso(Nivel,1.88,2.44);
        const double Cerca=1.-Paso(Nivel,3.43,3.96);
        if(Abre*Cerca<.001)return;
        const double Perf=FMath::Clamp(E.Flujo.PerfusionRenal/1100.,0.,1.6);
        const double Filtro=FMath::Clamp(E.Flujo.Filtrado/120.,0.,1.6);
        const double T=E.T*Perf,F=E.T*Filtro;
        const double Grosor=Abre*(1.-.72*Paso(Nivel,3.,3.68))*Cerca;
        const V Entrada=Empalme(Llegada()),Fin=Empalme(Retorno());
        Ruta Aferente,Eferente,Vuelta;
        Curva(Aferente,V(-4.1,-.15,-2.3),V(-4.7,-.11,-.8),V(-4.1,.03,1.6),V(-3.94,.1,2.68));
        Curva(Aferente,Aferente.Last(),V(-3.70,.3,3.18),V(-2.93,.4,2.86),Entrada);
        Canal(E,N,Aferente,.095*Grosor,Arteria,Sangre,T*.21,4);
        Curva(Eferente,Fin,V(-2.82,.21,2.13),V(-3.02,.41,1.15),V(-2.53,.19,.24));
        Curva(Eferente,Eferente.Last(),V(-2.12,.09,-.46),V(-2.81,-.13,-1.23),V(-3.27,-.23,-1.43));
        Canal(E,N,Eferente,.069*Grosor,0xAA4144,Sangre,T*.30,3);
        Curva(Vuelta,V(3.12,-.23,1.23),V(1.10,-.21,1.29),V(-1.02,-.17,1.44),V(-2.62,-.17,-.92));
        Curva(Vuelta,Vuelta.Last(),V(-3.33,-.19,-1.70),V(-3.32,-.11,-2.58),V(-3.44,-.10,-3.08));
        Canal(E,N,Vuelta,.072*Grosor,Vena,Azul,T*.16,3);
        // Malla peritubular detrás de los túbulos. La eferente sigue siendo arterial.
        for(int32 J=0;J<5;++J)
        {
            const V A=Sobre(Eferente,.13+J*.116),B=Sobre(Vuelta,.08+J*.094);
            Ruta R;
            Curva(R,A,V(-1.52,-.20,1.81-J*.35),V(.2,-.42,3.31-J*.90),V(1.14,-.26,2.46-J*.77));
            Curva(R,R.Last(),V(2.2,-.22,2.99-J*.45),V(2.53,-.36,.85-J*.48),B);
            Canal(E,N,R,.026*Grosor,Mezcla(0xBF514E,0x6B5990,J*.19),0,0.,0,6);
        }
        // Una sola luz continua desde el espacio de Bowman al conducto colector.
        Ruta Prox,Asa,Distal;
        Curva(Prox,Empalme(Salida()),V(-.93,.43,2.19),V(.14,.38,3.28),V(.80,.31,2.88));
        Curva(Prox,Prox.Last(),V(1.44,.29,2.33),V(-.72,.40,2.10),V(-.69,.46,1.47));
        Curva(Prox,Prox.Last(),V(-.58,.54,.63),V(2.15,.16,2.27),V(2.20,.17,1.28));
        Curva(Prox,Prox.Last(),V(2.32,.22,.32),V(.83,.43,1.01),V(-.19,.38,.36));
        Curva(Prox,Prox.Last(),V(-.51,.36,.10),V(-.33,.25,-.52),V(-.29,.22,-1.46));
        Canal(E,N,Prox,.146*Grosor,0xD89759,0xFFE0A1,F*.084,7,11);
        Curva(Asa,Prox.Last(),V(-.16,.18,-2.82),V(-.53,.21,-4.46),V(.17,.19,-4.45));
        Curva(Asa,Asa.Last(),V(.77,.15,-4.45),V(.55,.16,-2.59),V(.72,.12,-1.61));
        Canal(E,N,Asa,.084*Grosor,0x96C8C0,0xC0FCF1,F*.16,4,10);
        // El ramo ascendente se acerca de nuevo al polo vascular de su glomérulo.
        Curva(Distal,Asa.Last(),V(.82,.05,-.43),V(-.79,-.05,.08),V(-1.64,-.09,.69));
        Curva(Distal,Distal.Last(),V(-2.01,-.10,1.07),V(-2.27,.02,1.78),V(-1.95,.01,2.33));
        Curva(Distal,Distal.Last(),V(-1.98,-.04,3.65),V(-.75,-.16,3.86),V(.72,-.06,3.72));
        Curva(Distal,Distal.Last(),V(2.71,-.06,3.71),V(2.32,.05,2.56),V(1.60,.09,2.73));
        Curva(Distal,Distal.Last(),V(.97,.10,2.18),V(2.62,.23,1.83),V(3.05,.27,1.36));
        Curva(Distal,Distal.Last(),V(3.56,.26,.87),V(3.01,.23,.06),V(4.09,.26,-.46));
        Canal(E,N,Distal,.112*Grosor,0x65B6B5,0xC8FFF4,F*.074,8,10);
        Ruta Colector;
        Curva(Colector,V(3.75,.19,3.18),V(4.04,.18,2.83),V(4.09,.20,.85),Distal.Last());
        Curva(Colector,Colector.Last(),V(4.11,.22,-1.48),V(4.19,.20,-3.12),V(3.74,.17,-4.63));
        Canal(E,N,Colector,.168*Grosor,0xD8B073,0xFFE8AC,F*.112,4,11);
        for(int32 J=0;J<3;++J)
        {
            const V D=Sobre(Colector,.15+J*.26);
            Ruta Union;
            Curva(Union,D+V(1.76,-.19,.92),D+V(.7,-.27,.94),D+V(.49,.02,.34),D,8);
            Canal(E,N,Union,.085*Grosor,0xA0825C);
        }
    }
    static void Ovillo(FAstraDibujo& E,const FMarco& G,double Nivel)
    {
        if(Nivel<1.92||Nivel>=4.89)return;
        const double L=1.-Paso(Nivel,4.12,4.63);
        const double T=E.T*FMath::Clamp(E.Flujo.PerfusionRenal/1100.,0.,1.6);
        const V In(-2.34,0.,1.07),Out(-2.34,0.,-1.02);
        if(L>.008)
        {
            E.Capa=1;
            E.Bola(G(V::ZeroVector),V(4.23,3.86,4.23)*G.S,Mezcla(Fondo,0x6EB1BD,L),FRotator::ZeroRotator,26);
            E.Capa=0;
            Ruta Capsula;
            for(int32 J=0;J<=78;++J)
            {
                const double A=.098+J*(2.*Pi-.36)/78.;
                Capsula.Add(V(4.22*FMath::Cos(A),0.,4.22*FMath::Sin(A)));
            }
            Canal(E,G,Capsula,.102*L,0xEAB786,0,0.,0,10);
            Ruta Ar,Ve,Orina;
            Curva(Ar,Llegada(),V(-4.33,0.,2.48),V(-3.60,.1,1.66),In);
            Curva(Ve,Out,V(-3.42,.08,-1.66),V(-4.60,0.,-2.26),Retorno());
            Curva(Orina,V(3.70,0.,-.14),V(4.16,0.,-.17),V(4.38,0.,-.33),Salida());
            Canal(E,G,Ar,.411*L,Arteria,Sangre,T*.24,3,12);
            Canal(E,G,Ve,.316*L,0xAC3E41,Sangre,T*.30,3,12);
            Canal(E,G,Orina,.423*L,0x82BEBC,0xC3EBE4,E.T*.32,2,12);
            // Asas con aportes y retornos comunes, separadas en profundidad.
            const V Vertices[]={
                V(-1.62,.61,3.18),V(.66,1.28,2.91),V(2.39,.82,1.89),
                V(3.10,-.23,-.44),V(1.73,.24,-2.64),V(-.61,-.16,-3.13),
                V(-2.45,-.28,-2.02),V(.33,-2.72,1.23),V(1.77,-2.02,-.76)
            };
            for(int32 J=0;J<9;++J)
            {
                const V Q=Vertices[J];
                const V A=V(Q.Z,.37,-Q.X).GetSafeNormal();
                Ruta R;
                Curva(R,In,V(-1.56,-.65+.21*J,1.09),Q-A*1.50,Q,13);
                Curva(R,Q,Q+A*1.42,V(-.47,-1.04+.13*J,-.60),Out,13);
                const double Brillo=Paso(L,.06,.97);
                Canal(E,G,R,.259*(.44+.56*L),Mezcla(Fondo,J%2?0xB03F44:0x9C363E,Brillo),
                    Mezcla(Fondo,0xE16757,Brillo),T*.105+J*.053,3,10);
            }
            if(Nivel>3.05)
            {
                const double U=Paso(Nivel,3.03,3.50)*L;
                for(int32 J=0;J<16;++J)
                {
                    const double F=FMath::Fmod(E.T*.129+J*.617,1.);
                    const double A=(J%2?1.:-1.)*(1.-F)*1.8-.06;
                    const V P((3.34+.55*F)*FMath::Cos(A),.61+.29*FMath::Sin(J*3.11),(3.34+.55*F)*FMath::Sin(A));
                    E.Bola(G(P),V(.068*G.S*U),Agua,FRotator::ZeroRotator,7);
                }
            }
        }
        // Asa frontal. El segmento horizontal mantiene sangre arriba y filtrado abajo.
        const double W=1.-Paso(Nivel,4.16,4.57);
        if(W>.002)
        {
            Ruta Frente;
            Curva(Frente,In,V(-2.34,1.65,-.06),V(-2.44,2.54,-1.78),V(-1.40,2.55,-1.78));
            Curva(Frente,Frente.Last(),V(-.5,2.55,-1.78),V(.5,2.55,-1.78),V(1.40,2.55,-1.78));
            Curva(Frente,Frente.Last(),V(3.51,2.55,-1.78),V(2.66,1.51,.23),V(1.13,.28,.11));
            Curva(Frente,Frente.Last(),V(-.37,-.64,-.19),V(-.91,-.36,-.66),Out);
            E.Capa=1;
            Canal(E,G,Frente,.338*W,0xF58662,0,0.,0,14);
            E.Capa=0;
            if(Nivel>3.18)
            {
                for(int32 J=0;J<8;++J)
                {
                    const double F=FMath::Fmod(.117*T+J*.125,1.);
                    const double Rad=.194*G.S*W*Paso(Nivel,3.18,3.62)*(1.-Paso(Nivel,4.07,4.22));
                    E.Hematie(G(Sobre(Frente,F)),Rad,E.Flujo.SaO2,FRotator(6.,20.,58.+7.*FMath::Sin(T+J)));
                }
            }
            Ruta Borde;
            Curva(Borde,V(-1.75,2.56,-2.02),V(-1.,2.55,-2.12),V(1.,2.55,-2.12),V(1.75,2.56,-2.02));
            Canal(E,G,Borde,.052*W,0xEDAF77);
            for(auto& P:Borde)P.Z=-3.56-P.Z;
            Canal(E,G,Borde,.041*W,0xD67D66);
        }
    }
    static void Barrera(FAstraAtlas& A,const FMarco& G,double Nivel)
    {
        auto& E=A.E;
        const FString Id=E.Id;
        const int32 Frase=E.Frase,Capa=E.Capa;
        const double Fase=E.Fase,Progreso=E.U;
        const int32 V0=E.Piel[0].V.Num(),V1=E.Piel[1].V.Num();
        const int32 R0=E.Rotulos.Num(),D0=E.Valores.Num();
        E.Id=TEXT("r_barrera");E.Frase=0;E.Fase=0.;E.U=0.;E.Capa=0;
        A.Renal();
        E.Id=Id;E.Frase=Frase;E.Fase=Fase;E.U=Progreso;E.Capa=Capa;
        if(Nivel>=5.)return; // último encuadre idéntico a la clase original
        const double Apertura=UnidadB*(.035+.965*Paso(Nivel,4.15,4.36));
        const FMarco B=G.Hijo(CentroPared()-V(0.,0.,.35*Apertura),Apertura);
        for(int32 J=0;J<2;++J)
        {
            auto& P=E.Piel[J].V;
            for(int32 K=J?V1:V0;K<P.Num();++K)P[K]=B(P[K]);
        }
        if(Nivel<4.76)
        {
            E.Rotulos.SetNum(R0,EAllowShrinking::No);
            E.Valores.SetNum(D0,EAllowShrinking::No);
        }
        else for(int32 J=R0;J<E.Rotulos.Num();++J)E.Rotulos[J].Ancla=B(E.Rotulos[J].Ancla);
        const double T=Paso(Nivel,4.,5.);
        E.Camara(V(0.,0.,.35*T),39.,-90.+(E.YawCam+90.)*T,2.+(E.PitchCam-2.)*T);
    }
    static void Indicaciones(FAstraAtlas& A,const FMarco& M,const FMarco& N,const FMarco& G,double L)
    {
        auto& E=A.E;
        if(L<.58)
        {
            E.Rotulo(M(V(-75.,-21.,-21.75)),TEXT("Riñón derecho"),-1,1.75,0xF3AE95);
            E.Rotulo(M(V(85.,-15.,-22.5)),TEXT("Riñón izquierdo"),1,2.05,Oro);
            E.Rotulo(M(V(10.,-8.,38.)),TEXT("Aorta"),-1,4.45,Sangre);
            if(L<.33)E.Rotulo(M(V(0.,28.,-230.)),TEXT("Vejiga"),1,-4.25,Sal);
            E.Dato(TEXT("Referencia"),TEXT("TC · s0667"));
            E.Dato(TEXT("Orientación"),TEXT("Vista frontal"));
            Localiza(E,M(V(82.,-4.,-22.5)),FMath::Max(1.05,M.S*55.));
        }
        else if(L<1.43)
        {
            E.Rotulo(M(V(42.,-31.,-9.)),TEXT("Entra por la arteria"),-1,4.05,Sangre);
            E.Rotulo(M(V(27.,-7.,-21.)),TEXT("Sale por la vena"),-1,.22,Azul);
            E.Rotulo(M(V(54.,-40.,-41.)),TEXT("Uréter · orina"),-1,-4.03,Sal);
            E.Rotulo(M(V(81.,-24.,6.)),TEXT("Riñón izquierdo"),1,4.0,Oro);
            if(const auto* R=A.TC.Busca(TEXT("kidney_left")))
                E.Dato(TEXT("Volumen de máscara"),FString::Printf(TEXT("%.0f ml"),R->Ml),Oro);
            E.Dato(TEXT("Vasos y uréter"),TEXT("Trayecto ilustrativo"));
        }
        else if(L<2.38)
        {
            E.Rotulo(M(V(67.,Plano,14.2)),TEXT("Corteza renal"),-1,4.86,Oro);
            if(L>=1.66)
            {
                E.Rotulo(M(V(89.,Plano,-2.)),TEXT("Pirámide medular"),1,-2.50,Sal);
                E.Rotulo(M(V(76.,Plano,-5.)),TEXT("Hacia la pelvis renal"),-1,-3.63,Sal);
                Localiza(E,M(V(70.,-39.7,12.8)),M.S*4.45,Agua);
            }
            E.Dato(TEXT("Contorno"),TEXT("Corte de la TC"));
            E.Dato(TEXT("Interior"),TEXT("Modelo anatómico"));
        }
        else if(L<3.46)
        {
            E.Rotulo(N(V(-1.6,.67,2.4)),TEXT("Glomérulo"),-1,4.65,Oro);
            E.Rotulo(N(V(1.88,.19,1.44)),TEXT("Túbulo proximal"),1,3.75,Sal);
            if(L<3.11)
            {
                E.Rotulo(N(V(.17,.19,-4.45)),TEXT("Asa de Henle"),-1,-4.35,Agua);
                E.Rotulo(N(V(4.02,.22,-2.9)),TEXT("Conducto colector"),1,-3.45,Sal);
            }
            Localiza(E,G(V(0.,4.34,0.)),FMath::Max(.52,4.69*G.S));
            E.Dato(TEXT("Unidad"),TEXT("Nefrona cortical"));
            E.Dato(TEXT("Detalle"),TEXT("Representativo"));
        }
        else if(L<4.21)
        {
            E.Rotulo(G(V(-3.54,0.,1.75)),TEXT("Arteriola aferente"),-1,4.61,Sangre);
            E.Rotulo(G(V(-3.47,0.,-1.72)),TEXT("Arteriola eferente"),-1,-3.21,Sangre);
            E.Rotulo(G(V(2.19,0.,3.61)),TEXT("Cápsula de Bowman"),1,4.22,Agua);
            E.Rotulo(G(CentroPared()),TEXT("Pared de un capilar"),1,-4.11,Oro);
            Localiza(E,G(CentroPared()+V(0.,.60,0.)),FMath::Max(.37,.74*G.S));
            E.Dato(TEXT("Ovillo capilar"),TEXT("Representativo"));
        }
        else if(L<4.76)
        {
            E.Rotulo(G(CentroPared()+V(0.,0.,.27)),TEXT("Sangre en el capilar"),-1,3.35,Sangre);
            E.Rotulo(G(CentroPared()-V(0.,0.,.24)),TEXT("Hacia la cápsula"),1,-3.35,Agua);
            E.Dato(TEXT("Ampliación"),TEXT("Pared del capilar"));
        }
    }
    static void Recorrer(FAstraAtlas& A,double Nivel)
    {
        auto& E=A.E;
        const double L=FMath::Clamp(Nivel,0.,5.);
        const FMarco M=Encuadre(L),N=M.Hijo(CentroNefrona(),1.),G=M.Hijo(CentroGlom(),UnidadG);
        const int32 Capa=E.Capa;
        E.Capa=0;E.Camara(V::ZeroVector,39.,-90.,2.);
        if(L<2.70)
        {
            if(!A.TC.Lista.Num())A.TC.Abrir();
            Organos(A,M,L);
            Corteza(E,M,L);
        }
        if(L>1.87&&L<3.96)Nefrona(E,N,L);
        if(L>=1.92&&L<4.89)Ovillo(E,G,L);
        if(L>=4.15)Barrera(A,G,L);
        Indicaciones(A,M,N,G,L);
        E.Capa=Capa;
    }
}

void AstraViaRenal(FAstraAtlas& A,double Nivel)
{
    AstraRutaRinon::Recorrer(A,Nivel);
}

