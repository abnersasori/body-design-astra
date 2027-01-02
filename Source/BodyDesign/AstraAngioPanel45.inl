// Comparación de una superficie 3D y su propia sección NIfTI conservando el origen del estudio.
void FAstraCampo45::VerTC(P& p){
    using namespace A45;
    auto& tc=*Angio;const auto& m=tc.Muestra();auto& o=*p.A.Operacion;
    const double an=o.An,al=o.Al,fi=al-98.,x=o.PW+23.,w=an-x-23.;
    const int idx=m.MarcaPor(tc.Punto);
    const auto& a=m.DA[idx];
    p.Caja(0.,0.,an,86.,tinta);p.Caja(0.,84.5,an,1.5,surco);
    p.Caja(o.PW-1.,86.,an-o.PW+1.,fi-86.,panel);p.Caja(o.PW-1.,86.,1.2,fi-86.,surco);
    p.Caja(0.,fi,an,98.,tinta);p.Caja(0.,fi,an,1.,surco);
    p.Txt(23.,12.,TEXT("CORONARIAS    /    ANGIO-TC    /    TRES ESTUDIOS INDEPENDIENTES"),11.8,agua,true,an-886.);
    p.Txt(22.,33.,TEXT("La descendente anterior, corte a corte"),22.2,papel,true,an-886.);
    int numeros[]={7,329,648};
    for(int j=0;j<3;++j)Banda(p,an-867.+j*153.,19.,146.,46.,TEXT("Estudio  ")+N(numeros[j]),TEXT("caso.")+N(j),tc.Actual==j);
    Boton(p,an-400.,20.,169.,44.,tc.Ficha?TEXT("Ver corte"):TEXT("Origen de los datos"),TEXT("datos"),tc.Ficha,12.65,agua);
    Boton(p,an-222.,20.,198.,44.,tc.Ficha?TEXT("Cerrar ficha   Esc"):TEXT("Volver   Esc"),TEXT("atras"),false,12.65);
    p.Hit(0.,86.,o.PW,o.PH,Codigo(TEXT("modelo")));
    const auto proyectar=[&](const V& q){
        const V v=q-Ojo;double d=FVector::DotProduct(v,Frente);
        if(d<=.001)return U(-10.,-10.);
        return U(.5*an+Focal*(v|Derecha)/d,.5*al-Focal*(v|Arriba)/d);
    };
    if(ConMarcas&&Focal>1.){
        // El recuadro en el volumen es la extensión exacta del recorte local de 40 mm.
        const double dim=2.;
        const auto orig=m.CM(a.X,a.Y,a.K);
        const auto linea=[&](U desde,U hasta,float op,double ancho=1.){
            if(FMath::Min(desde.X,hasta.X)<1.||FMath::Max(desde.X,hasta.X)>o.PW-2.||
               FMath::Min(desde.Y,hasta.Y)<87.||FMath::Max(desde.Y,hasta.Y)>fi-2.)return;
            p.Linea2(desde.X,desde.Y,hasta.X,hasta.Y,agua,ancho,op);
        };
        for(int lado:{-1,1}){
            for(int j=-3;j<=3;j++){
                double g=dim*j/3.;
                const U i=proyectar(orig+V(dim*lado,g,0.));
                const U k=proyectar(orig+V(g,dim*lado,0.));
                if(j>-3){linea(i,proyectar(orig+V(dim*lado,g-dim/3.,0.)),.85f,1.45);
                          linea(k,proyectar(orig+V(g-dim/3.,dim*lado,0.)),.85f,1.45);}
                if(lado==1&&FMath::Abs(j)<3){
                    linea(i,proyectar(orig+V(-dim,g,0.)),.19f);
                    linea(k,proyectar(orig+V(g,-dim,0.)),.19f);
                }
            }
        }
        // Las marcas pertenecen al corte de este mismo estudio. Se superponen
        // solo al solicitar el plano axial y no se atribuyen al corazón del puente.
        if(tc.Plano>.25){
            const float alpha=float(FMath::Clamp((tc.Plano-.25)*1.31,0.,.98));
            for(const auto& h:m.Cortes[a.K]){
                U desde=proyectar(m.CM(h.X,h.Y,a.K)),hasta=proyectar(m.CM(h.X+h.Ancho-1,h.Y,a.K));
                if(FMath::Min(desde.X,hasta.X)<5.||FMath::Max(desde.X,hasta.X)>o.PW-5.||
                   FMath::Min(desde.Y,hasta.Y)<160.||FMath::Max(desde.Y,hasta.Y)>fi-92.)continue;
                const double paso=(proyectar(m.CM(h.X+1,h.Y,a.K))-desde).Size();
                const U ux=(proyectar(m.CM(h.X+1,h.Y,a.K))-desde)*.5;
                p.Linea2(desde.X-ux.X,desde.Y-ux.Y,hasta.X+ux.X,hasta.Y+ux.Y,h.Id==2?0xFFCE86:0x91FBF1,FMath::Max(.65,paso+.18),alpha);
            }
        }
        U c=proyectar(a.Punto);
        if(c.X>=27&&c.X<=o.PW-27.&&c.Y>=114.&&c.Y<fi-26.)Diana(p,c.X,c.Y,agua,13.+1.7*Onda(3.*Tiempo));
        const auto& raiz=m.DA[0];
        auto prox=proyectar(raiz.Punto);
        const auto& ult=m.DA.Last();
        auto lejos=proyectar(ult.Punto);
        auto indicar=[&](U at,int sign,const TCHAR* ley){
            if(at.X<136.||at.X>o.PW-136.||at.Y<180.||at.Y>fi-92.||(at-c).Size()<52.)return;
            const double dx=at.X+sign*41.;
            const double dy=FMath::Clamp(at.Y+sign*26.,184.,fi-116.);
            p.Linea2(at.X,at.Y,dx,dy,ambar,1.15,.90f);A45::Punto(p,at.X,at.Y,ambar,3.);
            p.Caja(sign<0?dx-91.:dx,dy-15.,91.,30.,tinta,.92f);
            p.Txt(sign<0?dx-86.:dx+5.,dy-10.,ley,12.,papel,true,81.,1);
        };
        if(!tc.Cerca){indicar(prox,-1,TEXT("Inicio DA"));indicar(lejos,1,TEXT("Último punto"));}
    }
    p.Caja(20.,105.,300.,57.,tinta,.9f);
    p.Caja(29.,116.,10.,10.,ConMarcas?0xF7A35B:gris);
    p.Txt(48.,110.,TEXT("DA    /    Descendente anterior"),12.35,papel,true,262.);
    p.Caja(29.,138.,10.,10.,0xA6B9C8);
    p.Txt(48.,132.,ConMarcas?TEXT("Resto del árbol coronario"):TEXT("Árbol sin resaltar"),12.3,gris,false,262.);
    Boton(p,o.PW-514.,109.,174.,40.,tc.Axial?TEXT("Volver al frente   A"):TEXT("Alinear el corte   A"),TEXT("axial"),tc.Axial,12.5,agua);
    Boton(p,o.PW-332.,109.,164.,40.,tc.Cerca?TEXT("Todo el árbol  Z"):TEXT("Seguir de cerca  Z"),TEXT("cerca"),tc.Cerca,12.5,agua);
    Boton(p,o.PW-160.,109.,138.,40.,TEXT("Centrar"),TEXT("centrar"),false,12.55);
    const double ix=173.,ln=o.PW-363.,y=fi-55.;
    p.Caja(18.,y-34.,o.PW-36.,70.,tinta,.94f);
    Boton(p,27.,y-22.,122.,45.,tc.Auto?TEXT("Pausa"):tc.Punto>=.999?TEXT("Repetir"):TEXT("Recorrer"),TEXT("reproducir"),true,13.6);
    p.Txt(ix,y-29.,TEXT("Inicio del eje"),11.55,tenue,true,143.);
    p.Txt(ix+ln-151.,y-29.,TEXT("Extremo anotado"),11.55,tenue,true,151.,2);
    p.Caja(ix,y+6.,ln,3.,surco);p.Caja(ix,y+6.,ln*tc.Punto,3.,ambar);
    p.Caja(ix+ln*tc.Punto-3.,y-1.,7.,18.,ambar);
    p.Hit(ix,y-15.,ln,41.,Codigo(TEXT("punto")));
    Boton(p,o.PW-164.,y-22.,63.,45.,TEXT("‹"),TEXT("anterior"),false,19.);
    Boton(p,o.PW-95.,y-22.,66.,45.,TEXT("›"),TEXT("siguiente"),false,19.);
    p.Txt(24.,fi+13.,TEXT("SEGMENTACIÓN DE LA LUZ    /    OTRO CORAZÓN    /    MISMA RAMA"),11.85,agua,true,o.PW-42.);
    const bool vistaPie=tc.Axial&&FMath::Abs(p.A.Giro)<.05&&FMath::Abs(p.A.Elevacion)<.05;
    p.Parrafo(24.,fi+37.,o.PW-49.,vistaPie?TEXT("Ves el árbol desde los pies. Las zonas brillantes señalan dónde pasa el corte de la derecha. Las otras partes de los vasos están a distinta altura."):TEXT("La luz es el espacio por donde circula la sangre. Seguí el punto del árbol y buscalo en el corte. El recorrido tiene velocidad didáctica."),14.05,papel,2);
    p.Txt(x,fi+14.,TEXT("ImageCAS-X v3   ·   Bransby y Paulsen   ·   CC BY 4.0"),12.,gris,true,w);
    p.Txt(x,fi+43.,TEXT("Arrastrá para girar. Rueda para acercar. Flechas para avanzar."),11.9,gris,false,w);
    if(tc.Ficha){
        double yp=115.;
        p.Txt(x,yp,TEXT("DE DÓNDE VIENE LA FORMA"),12.,agua,true,w);
        p.Txt(x,yp+29.,TEXT("Estudio  ")+N(m.Numero)+TEXT("   /   ImageCAS-X v3"),19.4,papel,true,w);
        yp=p.Parrafo(x,yp+73.,w,TEXT("Una angio-TC obtiene cortes con rayos X y contraste. Los autores marcaron el espacio interior de las arterias. A la izquierda ves la superficie de ese volumen."),14.55,papel,5)+18.;
        p.Txt(x,yp,TEXT("QUÉ ES DEL MISMO ESTUDIO"),12.,agua,true,w);
        yp=p.Parrafo(x,yp+27.,w,TEXT("La superficie, el eje y el corte provienen de este mismo estudio. La señal del escáner, la grasa y la pared del vaso no forman parte de la máscara."),14.,papel,4)+12.;
        const TCHAR* codigo[]={TEXT("R  ·  derecha"),TEXT("L  ·  izquierda"),TEXT("Co  ·  codominancia")};
        p.Txt(x,yp,TEXT("Dominancia registrada     ")+FString(codigo[tc.Actual]),13.3,ambar,true,w);
        yp=p.Parrafo(x,yp+29.,w,tc.Actual==2?TEXT("Es un dato de la ficha. En este ejemplo, el archivo de ejes no individualiza las ramas posteriores derechas. Conservamos esa incertidumbre."):TEXT("Es un dato del estudio sobre el origen de ramas que irrigan la cara inferior del corazón. No se determina por el lado de la pantalla."),13.,gris,4)+18.;
        p.Txt(x,yp,TEXT("PROCEDENCIA Y CAMBIOS"),12.,agua,true,w);
        yp=p.Parrafo(x,yp+26.,w,TEXT("Kit Mills Bransby y Rasmus Reinhold Paulsen. CC BY 4.0. Ajustamos ejes, unidades, encuadre y colores. El naranja sobre la superficie es aproximado en las bifurcaciones."),12.85,papel,4)+15.;
        p.Txt(x,yp,TEXT("doi.org/10.5281/zenodo.23894668"),12.7,gris,false,w);
        Boton(p,x,FMath::Min(fi-60.,yp+36.),w,43.,tc.Copia?TEXT("Enlace copiado"):TEXT("Copiar enlace al conjunto de datos"),TEXT("cita"),false,13.45,agua);
        return;
    }
    p.Txt(x,105.,TEXT("CORTE AXIAL    /    PUNTO ")+N(idx+1)+TEXT(" DE ")+N(m.DA.Num())+TEXT(" DEL EJE"),11.7,agua,true,w-175.);
    p.Txt(x,131.,TEXT("Sección ")+N(a.K+1)+TEXT(" de ")+N(m.Cortes.Num()),18.3,papel,true,w-160.);
    if(tc.Ocultar())p.Txt(an-193.,125.,TEXT("ELEGÍ UN PUNTO"),12.,ambar,true,168.,1);
    else Boton(p,an-191.,111.,168.,43.,tc.Ampliar?TEXT("Vista general  M"):TEXT("Acercar corte  M"),TEXT("mascara"),tc.Ampliar,12.75,agua);
    const double y0=175.,h=fi-y0-257.;
    const double cx=x+w*.50,cy=y0+h*.50;
    const double mmPorPixel=tc.Ampliar?40./FMath::Min(w-48.,h-61.):128./FMath::Min(w-53.,h-60.);
    const double escala=m.MM/mmPorPixel;
    const double ccx=tc.Ampliar?a.X:-m.Base.X/m.MM,ccy=tc.Ampliar?a.Y:m.Base.Y/m.MM;
    p.Caja(x,y0,w,h,0x030C16);
    for(int j=1;j<5;++j){
        p.Caja(x+w*j/5.,y0,1.,h,surco,.24f);p.Caja(x,y0+h*j/5.,w,1.,surco,.24f);
    }
    const bool pistas=ConMarcas&&!tc.Ocultar();
    for(const auto& t:m.Cortes[a.K]){
        const double yi=cy+(t.Y-ccy-.5)*escala;
        const double x0=cx+(t.X-ccx-.5)*escala;
        double l=FMath::Max(x,x0),r=FMath::Min(x+w,x0+t.Ancho*escala);
        if(yi<y0||yi+escala>=y0+h||l>=r)continue;
        const bool da=t.Id==2&&pistas;
        p.Caja(l,yi,r-l,escala+.22,da?0xFFAC69:0xA7BDCD);
    }
    const double mx=cx+(a.X-ccx)*escala,my=cy+(a.Y-ccy)*escala;
    if(tc.Ocultar()){
        tc.Minimo=U(x,y0);tc.Maximo=U(x+w,y0+h);tc.Diana2D=U(mx,my);
        tc.PorPixel=mmPorPixel;tc.EnPantalla=idx;tc.EstudioMostrado=tc.Actual;
        p.Hit(x,y0,w,h,Codigo(TEXT("modelo")));
    }
    if(pistas){
        {
            const double borde=20./mmPorPixel;
            double iz=FMath::Max(x,mx-borde),der=FMath::Min(x+w,mx+borde);
            double sup=FMath::Max(y0,my-borde),inf=FMath::Min(y0+h,my+borde);
            for(double j:{mx-borde,mx+borde})if(j>x&&j<x+w)p.Caja(j,sup,1.,inf-sup,agua,.45f);
            for(double j:{my-borde,my+borde})if(j>y0&&j<y0+h)p.Caja(iz,j,der-iz,1.,agua,.45f);
        }
        Diana(p,mx,my,agua,tc.Ampliar?27.:15.);
        if(tc.Ampliar)A45::Punto(p,mx,my,agua,2.);
        if(tc.Pregunta&&tc.Manual){
            const U marca=U(mx,my)+tc.Diferencia/mmPorPixel;
            if(marca.X>=x+2.&&marca.X<x+w-2.&&marca.Y>=y0+2.&&marca.Y<y0+h-2.){
                p.Linea2(mx,my,marca.X,marca.Y,0xFF9A87,1.8,.8f);
                const double sep=FMath::Min(9.,FMath::Min(FMath::Min(marca.X-x,x+w-marca.X),FMath::Min(marca.Y-y0,y0+h-marca.Y)));
                for(double lado:{-1.,1.})p.Linea2(marca.X-sep,marca.Y-lado*sep,marca.X+sep,marca.Y+lado*sep,0xFF9A87,2.2,1.f);
            }
        }
    }
    p.Txt(cx-76.,y0+6.,TEXT("Anterior"),11.5,gris,true,152.,1);
    p.Txt(cx-76.,y0+h-28.,TEXT("Posterior"),11.5,gris,true,152.,1);
    p.Txt(x+9.,cy-11.,TEXT("D"),12.3,gris,true,15.);
    p.Txt(x+w-22.,cy-11.,TEXT("I"),12.3,gris,true,15.);
    const int escalaMm=tc.Ampliar?5:20;
    const double rr=x+w-15.,larr=escalaMm/mmPorPixel;
    p.Txt(rr-larr-13.,y0+h-44.,N(escalaMm)+TEXT(" mm"),11.25,papel,true,larr+26.,1);
    p.Caja(rr-larr,y0+h-19.,larr,2.,papel);p.Caja(rr-larr,y0+h-23.,1.,6.,papel);p.Caja(rr-1.,y0+h-23.,1.,6.,papel);
    double base=y0+h+14.;
    if(tc.Pregunta){
        FString titulo=tc.Ocultar()?TEXT("¿DÓNDE CRUZA LA DA ESTE PLANO?"):TEXT("RESPUESTA   /   PUNTO TURQUESA");
        FString texto,nota;
        if(tc.Ocultar()){
            texto=TEXT("Mirá la marca turquesa del árbol. Señalá con un clic el mismo lugar en la imagen de arriba.");
            nota=TEXT("Podés alinear el árbol con A. En el corte, la izquierda del paciente queda a tu derecha.");
        }else if(tc.Manual){
            titulo=TEXT("DISTANCIA AL PUNTO DEL EJE     ")+Num(tc.Diferencia.Size(),1)+TEXT(" mm");
            texto=tc.IdPulsado==2?TEXT("Señalaste una zona de la DA. Una misma arteria puede atravesar este plano varias veces."):tc.IdPulsado>0?TEXT("Señalaste otra rama. Seguí la DA naranja y fijate en qué lugar cruza la cuadrícula."):TEXT("Tu marca quedó fuera de las ramas segmentadas. Compará la cruz rosa con el centro del círculo.");
            nota=tc.Ampliar?TEXT("Si la cruz queda fuera del recorte, usá M. La distancia se mide en este plano."):TEXT("La cruz rosa es tu elección. La distancia en este plano no mide el calibre del vaso.");
        }else{
            texto=TEXT("El círculo turquesa marca el punto del eje en el corte. No elegiste una respuesta.");
            nota=TEXT("Fijate en la forma de las ramas vecinas. Volvé a probar con otro corte.");
        }
        p.Txt(x,base,titulo,11.95,agua,true,w);
        base=p.Parrafo(x,base+24.,w,texto,13.25,papel,3)+7.;
        p.Parrafo(x,base,w,nota,12.75,tc.Ocultar()?gris:ambar,3);
        Boton(p,x,fi-61.,w*.50-5.,40.,tc.Ocultar()?TEXT("Ver respuesta  N"):TEXT("Otro corte  N"),TEXT("marcas"),false,12.8,agua);
        Boton(p,x+w*.50+5.,fi-61.,w*.50-5.,40.,TEXT("Terminar prueba   P"),TEXT("reto"),false,12.8);
        return;
    }
    p.Txt(x,base,TEXT("MÁSCARA DE LA LUZ   /   PÍXEL DE ")+Num(m.MM,3)+TEXT(" mm"),11.55,agua,true,w);
    base=p.Parrafo(x,base+24.,w,tc.Ampliar?TEXT("Cada cuadrado representa un píxel etiquetado. El marco de 40 mm del árbol delimita esta zona. Un corte oblicuo del vaso puede alargar su perfil."):TEXT("Mirá desde los pies hacia la cabeza. La izquierda del paciente (I) queda a tu derecha. El corte cruza varias ramas a la vez."),13.7,papel,4)+10.;
    const bool varias=m.Islas[a.K]>1;
    p.Parrafo(x,base,w,varias&&ConMarcas?TEXT("¿Varias manchas naranjas? La DA se curva y puede cruzar un mismo plano varias veces. El color señala la misma etiqueta."):TEXT("El color identifica una rama. No mide flujo ni indica una obstrucción. La imagen muestra etiquetas del estudio."),12.7,varias&&ConMarcas?ambar:gris,3);
    Boton(p,x,fi-61.,w*.50-5.,40.,ConMarcas?TEXT("Ocultar pistas  N"):TEXT("Ver pistas  N"),TEXT("marcas"),false,12.8);
    Boton(p,x+w*.50+5.,fi-61.,w*.50-5.,40.,TEXT("Probarme  P"),TEXT("reto"),false,12.8,ambar);
}
