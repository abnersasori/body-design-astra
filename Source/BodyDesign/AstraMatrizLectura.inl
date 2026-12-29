// Lectura por tema y controles. Los límites de cada referencia quedan visibles en la propia vista.
void FLectorMatriz::Respiracion()const
{
    const int n=N();
    if(n==42||n==80)
    {
        const TCHAR* pasos[]={TEXT("ETF"),TEXT("Centro Fe–S"),TEXT("FAD de la enzima"),TEXT("Q")};
        Cadena(147.,pasos,4,Frac(T()*1.999));
        Franja(207.,TEXT("Ruta propuesta"),TEXT("Una entrega de un electrón cada vez"),Menta);
        Nota(260.,TEXT("PDB 1EFV y 2GMH   ·   Posición relativa ilustrativa"));
        return;
    }
    if(n==81)
    {
        Texto(16.,140.,W-32.,TEXT("Tres rutas para reducir la quinona"),12.8);
        const TCHAR* fuentes[]={TEXT("Complejo I"),TEXT("Complejo II"),TEXT("ETF y su enzima")};
        for(int i=0;i<3;++i)
        {
            const double y=177.+i*42.;
            Texto(26.,y,176.,fuentes[i],12.2,i==0?Azul:i==1?Lila:Oro);
            Flecha(194.,y+9.,W-165.,y+9.,Regla,2.45);
            Punto2(Mix(194.,W-165.,Liso(T(),.11*i,.67+.12*i)),y+9.,5.,Menta);
        }
        Texto(W-158.,205.,142.,TEXT("Q  a  QH₂"),14.3,Menta,true,1);
        return;
    }
    if(n<=79)
    {
        const bool uno=n<=77;
        const TCHAR* pasos1[]={TEXT("NADH"),TEXT("FMN"),TEXT("7 centros Fe–S"),TEXT("QH₂")};
        const TCHAR* pasos2[]={TEXT("Succinato"),TEXT("FAD"),TEXT("3 centros Fe–S"),TEXT("QH₂")};
        const double fase=n==74?.04+.39*T():n==75?.41+.32*T():n==78?.04+.92*T():.91;
        Cadena(144.,uno?pasos1:pasos2,4,fase);
        Cifras(207.,TEXT("Por cada par"),TEXT("2 electrones"),TEXT("En el quinol"),TEXT("2 H⁺"),
            TEXT("Bombeados"),uno?TEXT("4 H⁺"):TEXT("0 H⁺"));
        Nota(264.,uno?TEXT("La flavina recibe el par y los centros lo reparten de uno en uno."):
            TEXT("Los protones incorporados a la quinona proceden de la matriz."));
        return;
    }
    if(n<=86)
    {
        const bool segundo=n==85||(n==86&&T()>=.5);
        const double u=n==86?(segundo?2.*T()-1.:2.*T()):T();
        const double x=.5*W;
        Texto(14.,140.,W*.55,n==86?TEXT("Balance del ciclo de Q"):segundo?TEXT("Segunda pasada"):TEXT("Primera pasada"),12.5,Blanco);
        Texto(W*.51,140.,W*.49-14.,n==86?TEXT("Dos quinoles oxidados"):TEXT("Un quinol entrega dos electrones"),11.2,Gris,true,2);
        const TCHAR* alcance[2]={TEXT("Citocromo c"),segundo?TEXT("QH₂ regenerado"):TEXT("Q parcialmente reducida")};
        const TCHAR* pasos[2]={TEXT("Rieske y hemo c1"),TEXT("Grupos bL y bH")};
        for(int j=0;j<2;++j)
        {
            const uint32 col=j==0?Menta:Lila;
            const double y=191.+42.*j;
            Texto(16.,y-11.,116.,j?TEXT("Segundo e⁻"):TEXT("Primer e⁻"),11.5,col);
            Flecha(124.,y,x-69.,y,col);
            Texto(x-74.,y-10.,148.,pasos[j],11.5,Blanco,true,1);
            Flecha(x+75.,y,W-178.,y,col);
            Texto(W-176.,y-10.,164.,alcance[j],11.8,col,true,2);
            const double q=n==83&&j==1?.08:n==84&&j==0?1.:u;
            if(q<.5)Punto2(Mix(126.,x-73.,q*2.),y,4.35,Blanco);
            else Punto2(Mix(x+81.,W-184.,(q-.5)*2.),y,4.35,Blanco);
        }
        Nota(261.,n==86?TEXT("Total de dos pasadas   ·   4 H⁺ fuera y 2 H⁺ tomados de la matriz"):
            segundo?TEXT("La quinona interior recibe el segundo electrón y dos H⁺ de la matriz."):
            TEXT("Dos H⁺ se liberan al espacio entre membranas."));
        return;
    }
    const TCHAR* pasos[]={TEXT("Citocromo c"),TEXT("Cobre A"),TEXT("Hemo a"),TEXT("Hemo a₃ y Cu B")};
    Cadena(143.,pasos,4,n==87?.86:n==88?Frac(4.*FMath::Min(.9999,T()/.76)):.89);
    Cifras(204.,TEXT("Forman agua"),TEXT("4 H⁺"),TEXT("Atraviesan"),TEXT("4 H⁺"),TEXT("Se forman"),TEXT("2 H₂O"));
    Nota(263.,TEXT("Por cada O₂ se reciben cuatro electrones, uno por transferencia."));
}
void FLectorMatriz::Estructura()const
{
    const int id=Viso.Registro;
    const auto& r=Registros[id];
    Texto(15.,142.,W*.72,r.Nombre,14.1,Blanco);
    Texto(W*.73,143.,W*.27-14.,FString(TEXT("PDB "))+r.Codigo,12.3,Menta,true,2);
    const int numero=id==P6CT0?60:r.NCadenas;
    Cifras(176.,TEXT("Cadenas mostradas"),FString::FromInt(numero),TEXT("Origen"),r.Especie,TEXT("Método"),r.Metodo);
    if(Viso.Perfil==2&&r.NReal>0)
    {
        FString lig;
        for(int i=0;i<r.NReal;++i)
        {
            const FString codigo=Sitio(id,i).Nombre;
            int veces=0;bool previo=false;
            for(int j=0;j<r.NReal;++j)if(codigo==Sitio(id,j).Nombre)
            {
                if(j<i)previo=true;
                ++veces;
            }
            if(previo)continue;
            if(i>0)lig+=TEXT("  ·  ");
            lig+=codigo;
            if(veces>1)lig+=FString(TEXT(" ("))+FString::FromInt(veces)+TEXT(")");
        }
        Franja(236.,TEXT("Ligandos y cofactores"),lig,Oro);
    }
    else if(id==P6CT0)Franja(236.,TEXT("Ensamblaje"),TEXT("60 copias del dominio de E2"),Menta);
    else if(Viso.EsMPC())Franja(236.,TEXT("Cavidad"),r.Motivo,Azul);
    else Franja(236.,TEXT("Punto de interés"),r.Motivo,Menta);
}
void FLectorMatriz::Controles()const
{
    const bool estructura=Viso.HayModelo();
    const bool sitio=estructura&&Registros[Viso.Registro].NSeg>0;
    const bool comparar=estructura&&(Viso.EsMPC()||(N()>=46&&N()<=50)||(N()>=55&&N()<=58)||N()==42||N()==80);
    const bool marcas=Viso.Modo<=1&&((Viso.EsInserto()&&EsKrebs(N())&&N()!=58)||N()==67);
    struct FBotonMini{const TCHAR *Etiqueta,*Orden;bool Elegido;};
    TArray<FBotonMini> botones;
    botones.Add({TEXT("Guía"),TEXT("ver.mat.guia"),Viso.Modo==0&&!Viso.ManualCorte&&!Viso.ManualTiempo&&Viso.Forma==0});
    if(Viso.EsInserto())botones.Add({TEXT("Reacción"),TEXT("ver.mat.molecula"),Viso.Modo==1});
    if(estructura)botones.Add({TEXT("Proteína"),TEXT("ver.mat.proteina"),Viso.Modo==2});
    if(sitio)botones.Add({TEXT("Sitio"),TEXT("ver.mat.sitio"),Viso.Modo==3});
    if(estructura&&Viso.Modo!=1)botones.Add({TEXT("Cintas"),TEXT("ver.mat.cinta"),Viso.EsCinta()});
    if(comparar&&Viso.Modo!=1)botones.Add({TEXT("Comparar"),TEXT("ver.mat.siguiente"),Viso.IdDetalle>=0});
    else if(marcas)botones.Add({Viso.Marca==0?TEXT("Ver A1"):Viso.Marca==1?TEXT("Ver A2"):TEXT("Ver par"),TEXT("ver.mat.marca"),Viso.Marca!=0});
    botones.Add({TEXT("Rótulos"),TEXT("ver.mat.rotulos"),Viso.MostrarGuias});
    const double ancho=(W+6.)/botones.Num();
    for(int i=0;i<botones.Num();++i)
    {
        const auto& b=botones[i];
        P.Boton(X0+i*ancho,Y0+446.,ancho-6.,34.,b.Etiqueta,b.Orden,b.Elegido,11.15);
    }
    const bool corte=estructura&&Viso.Modo!=1;
    Barra(0.,493.,corte?W*.485:W,TEXT("ver.mat.fase"),TEXT("Avance de la escena"),T(),Menta);
    if(corte)Barra(W*.524,493.,W*.476,TEXT("ver.mat.corte"),TEXT("Corte de la proteína"),Viso.Corte,Oro);
    Texto(0.,540.,W,TEXT("Arrastrá para girar   ·   Rueda para acercar   ·   Guía restablece la escena"),11.1,Tenue,false,1);
}
void FLectorMatriz::Cuerpo()const
{
    Encabezado();
    const bool ver=Viso.HayModelo()&&Viso.Modo!=1;
    const bool laboratorio=ver&&Viso.Modo>=2;
    if(laboratorio)Estructura();
    else if(N()<=16)Glucosa();
    else if(N()<=22)Lactato();
    else if(N()<=33)Transporte();
    else if(N()<=41)Oxidacion();
    else if(N()==42||EsCadena(N()))Respiracion();
    else if(EsKrebs(N())&&N()!=64)Ciclo();
    else Datos();
    const auto& ficha=F();
    const FString mira=laboratorio?Registros[Viso.Registro].Lectura:ficha.Mirar;
    P.Parrafo(X0,Y0+308.,W,mira,13.45,Blanco,3);
    Caja(0.,384.,W,1.,Regla);
    const FString etiquetado=ver?FString(Registros[Viso.Registro].Nombre)+TEXT("   ·   ")+Registros[Viso.Registro].Especie:
        FString(ficha.Fuente);
    const FString metodo=ver?FString(Registros[Viso.Registro].Metodo)+TEXT("   /   ")+Registros[Viso.Registro].Codigo:TEXT("LECTURA");
    if(laboratorio&&Viso.Perfil==2)
    {
        const auto& r=Registros[Viso.Registro];
        const TCHAR* clave=r.NReal>2?TEXT("Los códigos identifican compuestos. El número entre paréntesis cuenta las copias."):
            TEXT("En un residuo, el número indica la posición y la letra que sigue identifica la cadena.");
        Texto(0.,397.,W,clave,12.2,Menta);
    }
    else
    {
        Texto(0.,397.,W*.64,etiquetado,12.7,Menta);
        Texto(W*.645,397.,W*.355,metodo,11.8,Azul,true,2);
    }
    if(Vivo)
    {
        Controles();return;
    }
    const FString nota=ver?FString(Registros[Viso.Registro].Lectura):FString(ficha.Idea);
    P.Parrafo(X0,Y0+433.,W,nota,12.8,Gris,3);
    Caja(0.,522.,W,1.,Regla);
    const FString base=ver?FString(TEXT("Lectura   /   "))+ficha.Fuente:
        FString(TEXT("Qué se estudia   /   "))+ficha.Proceso;
    Texto(0.,537.,W,base,11.6,Tenue,true);
}
void FVisor::Pintar(FAstraPintor& p,double x,double y,double w,double h)const
{
    PintarModelo(p);
    p.Caja(x,y,w,h,Fondo);p.Caja(x,y,1.,h,Regla);
    const double margen=FMath::Max(21.,(w-824.)*.5);
    const FLectorMatriz lector{*this,p,x+margen,y+9.+FMath::Max(0.,h-574.)*.43,w-margen*2.,!Grabando};
    lector.Cuerpo();
}
