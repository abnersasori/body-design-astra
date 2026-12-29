#include "AstraPepsina.h"
#include "AstraSitioPepsina.h"
#include "AstraSitioLipasa.h"
#include "AstraSecundariaDigestiva.h"

namespace AstraVolumenEnzima {
using V=FVector;
using L=FAstraProteinas;
using E=FAstraDibujo;
using F=L::FFoco;
namespace Pep=AstraPepsina;
namespace Lip=AstraLipasa;
namespace Sec=AstraCintasDigestivas;
constexpr uint32 Cian=0x51D5C4,Azul=0x7B9AF3,Oro=0xFFC665,Rojo=0xF46B5C,Agua=0x56D9FC,
    Gris=0x9FAFBC,Blanco=0xE1EDEF,Carbono=0xBEC4D7,Cobre=0xED9966,Nitro=0x5E8EFF,Verde=0x8ECA95;
// El cristal está en un marco diestro. Como en la otra vista molecular de Astra, Z hacia el
// observador se convierte en -X en Unreal. No mezclar el marco anatómico con las medidas en Å.
template<class U>static V Q(const U& p){return V(-p.Z,p.X,p.Y);}
static V Giro(const V& a,const V& b,double u){return FMath::Lerp(a,b,u).GetSafeNormal();}
static F Mover(const F& a,const F& b,double u){
    F f;
    f.Ojo=Giro(a.Ojo,b.Ojo,u);f.Arriba=Giro(a.Arriba,b.Arriba,u);
    f.Centro=FMath::Lerp(a.Centro,b.Centro,u);f.R=a.R*FMath::Pow(b.R/a.R,u);
    return f;
}
static void Bol(E& e,const V& p,double r,uint32 color,int cortes=10){
    e.Bola(p,V(r),color,FRotator::ZeroRotator,cortes);
}
static void Unir(E& e,const V& a,const V& b,double r,uint32 col){e.Tubo({a,b},r,col,9);}
static void Puntear(E& e,const V& a,const V& b){
    for(int k=1;k<10;++k){
        const double t=k*.1;
        Unir(e,FMath::Lerp(a,b,t-.021),FMath::Lerp(a,b,t+.021),.041,0xFFCC74);
    }
}
// Catmull-Rom pasa por cada Cα. Ninguna muestra interpolada se usa para medir distancias.
static V Curva(const V& a,const V& b,const V& c,const V& d,double u){
    return b+.5*u*((c-a)+u*((a*2.-b*5.+c*4.-d)+u*(b*3.-a-c*3.+d)));
}
static void Anillo(FAstraPiel& g,V p,V tang,V& x,const V& ref,double mitad,double grosor,FColor mat,bool inicio){
    constexpr int32 K=10;
    int32 b=g.V.Num();
    tang=tang.GetSafeNormal();
    V el=ref-(ref|tang)*tang;
    if(!el.Normalize())el=x;
    if((x|el)<0.)el=-el;
    V pX=x-(x|tang)*tang;
    V temp;
    if(!pX.Normalize())tang.FindBestAxisVectors(pX,temp);
    x=Giro(pX,el,inicio?.96:.24);
    const V y=(tang^x).GetSafeNormal();
    for(int32 k=0;k<K;++k){
        const double a=2.*UE_DOUBLE_PI*k/K,co=FMath::Cos(a),si=FMath::Sin(a);
        const V n=(x*(co/mitad)+y*(si/grosor)).GetSafeNormal();
        g.Vertice(p+x*(mitad*co)+y*(grosor*si),n,mat);
    }
    if(!inicio)for(int32 k=0;k<K;++k){
        int32 i=b-K+k,j=b-K+(k+1)%K;g.Cara(i,j,j+K);g.Cara(i,j+K,i+K);
    }
}
template<class U,class Color,class Filtro>static void Cinta(E& e,const U* tr,int n,const char* sec,Color color,Filtro visible,double escala){
    auto& g=e.Piel[e.Capa];
    V eje=V::UpVector;
    bool principio=true;
    for(int i=0;i<n-1;++i){
        const int32 id=tr[i].N;
        const V a=Q(tr[i].P),b=Q(tr[i+1].P);
        if(tr[i+1].N!=id+1||!visible(id,a)||!visible(id+1,b)){
            principio=true;continue;
        }
        const V prev=(i&&tr[i-1].N==id-1)?Q(tr[i-1].P):a*2.-b;
        const V sig=i+2<n&&tr[i+2].N==id+2?Q(tr[i+2].P):b*2.-a;
        const bool hebra=sec[id]=='E',hel=sec[id]=='H';
        const bool flecha=hebra&&sec[id+1]!='E';
        const uint32 c=color(id);
        const FColor mat=AstraColor(c).ToFColor(false);
        const V curv=(b-a).GetSafeNormal()-(a-prev).GetSafeNormal();
        V ref=hel?((b-a)^curv):curv;
        if(ref.SizeSquared()<1.e-7)ref=eje;
        if(principio)eje=ref.GetSafeNormal();
        for(int j=principio?0:1;j<=5;++j){
            const double t=j*.2;
            const V p=Curva(prev,a,b,sig,t);
            const V tang=Curva(prev,a,b,sig,t+.01)-Curva(prev,a,b,sig,t-.01);
            double ancho=hebra?1.06:hel?.93:.30;
            double alto=hebra?.22:hel?.24:.30;
            if(flecha)ancho=t<.21?1.62:FMath::Lerp(1.62,.25,(t-.21)/.79);
            else if(sec[id]!=sec[id+1]){
                const double k=FMath::SmoothStep(.1,.98,t);
                ancho=FMath::Lerp(ancho,sec[id+1]=='.'?.30:.96,k);
                alto=FMath::Lerp(alto,sec[id+1]=='.'?.30:.24,k);
            }
            Anillo(g,p,tang,eje,ref,ancho*escala,alto*escala,mat,principio);
            principio=false;
        }
    }
}
static uint32 Elemento(const char* e,uint32 carbono){
    return *e=='O'?Rojo:*e=='N'?Nitro:*e=='S'?0xE6C24E:carbono;
}
static void Nota(L& d,V p,const TCHAR* t,uint32 c,int lado){d.Notas.Add({p,t,c,lado});}
static void Medida(L& d,V a,V b){
    const double largo=(b-a).Size();
    d.Medida={a,b,L::Num(largo,2)+TEXT(" Å"),largo};
}


static void ComplejoHumano(L& d,E& e){
    const bool con=FAstraPepsina::Ocupada(d),medidas=FAstraPepsina::Reglas(d);
    const auto& k=d.PasoActual().Id;
    const Pep::CAlfa* ca=con?Pep::ComplejoCA:Pep::LibreCA;
    const int nc=con?Pep::ComplejoNumCA:Pep::LibreNumCA;
    const Pep::Atomo* at=con?Pep::Complejo:Pep::Libre;
    const int nat=con?Pep::ComplejoNumAtomos:Pep::LibreNumAtomos;
    const Pep::Enlace* en=con?Pep::ComplejoEnlaces:Pep::LibreEnlaces;
    const int nen=con?Pep::ComplejoNumEnlaces:Pep::LibreNumEnlaces;
    const int p0=con?Pep::ComplejoOH:Pep::LibreAgua;
    const V central=Q(at[p0].P),as1=Q(at[Pep::Asp32OD1].P),as2=Q(at[Pep::Asp215OD2].P);
    const V obs=Q(Pep::Frente),up=Q(Pep::ArribaFrente);
    const F global{Q(Pep::CentroGlobal),obs,up,27.25};
    const F boca{Q(Pep::CentroHendidura),obs,up,12.5};
    const F cerca{Q(Pep::CentroDetalle),obs,up,5.15};
    const F lateral{Q(Pep::CentroHendidura),Q(Pep::Lateral),Q(Pep::ArribaLateral),12.6};
    const double a=FMath::SmoothStep(.025,.64,d.Fase);
    F foco=cerca;
    if(k==TEXT("identidad")||k==TEXT("cristal")||k==TEXT("resolucion")){
        foco=global;
        double u=(d.Frase-14+d.Fase)/3.;
        foco.Ojo=obs.RotateAngleAxis(-39.+39.*FMath::SmoothStep(0.,1.,u),up);
    }else if(k==TEXT("hendidura"))foco=Mover(global,boca,a);
    else if(k==TEXT("dosasp"))foco=Mover(boca,cerca,a*.64);
    else if(k==TEXT("sitio"))foco=Mover(boca,cerca,.64+.36*a);
    else if(k==TEXT("inhibidor"))foco=Mover(global,boca,a);
    else if(k==TEXT("inhibidor2"))foco=Mover(boca,lateral,a);
    else if(k==TEXT("hidroxilo"))foco=Mover(lateral,cerca,a);
    else if(k==TEXT("diferencia"))foco=Mover(cerca,boca,a);
    // La comparación conserva el encuadre de la hendidura. No hay interpolación entre cristales.
    if(d.Ajuste&&medidas&&foco.R>7.4)foco=cerca;
    d.Vista=foco;
    const double r=foco.R;
    const bool conjunto=r>18.3;
    const double fondo=FMath::SmoothStep(5.3,19.,r);
    if(r>8.05){
        auto color=[&](int j)->uint32{
            if(j==326)return Gris;
            if(j==32||j==215)return Oro;
            return conjunto?(j<=170?Cian:Azul):(j<=170?0x366C6B:0x495B89);
        };
        auto visible=[&](int j,V v){
            if(conjunto)return true;
            const double z=(v-foco.Centro)|foco.Ojo;
            const double x=V::Dist(v,foco.Centro);
            return z<(.2+fondo*16.)&&x<r*1.55;
        };
        Cinta(e,ca,nc,con?Sec::P1PSO:Sec::P1PSN,color,visible,.5+fondo*.65);
        if(k==TEXT("identidad")){
            for(int i=0;i<nc;++i)Bol(e,Q(ca[i].P),.57,ca[i].N<171?0x94F4E2:0xB0C7FF,6);
        }
    }
    const double detalle=FMath::SmoothStep(.1,1.,(22.-r)/13.);
    auto clase=[&](int i){
        if(i==p0)return 3;
        if(con&&i>=Pep::LigandoInicio)return 2;
        if(at[i].N==32||at[i].N==215)return 1;
        return 0;
    };
    auto colorAt=[&](int i)->uint32{
        const int tipo=clase(i);
        if(tipo==3)return con?0xFFE591:Agua;
        if(tipo==2)return conjunto?Oro:Elemento(at[i].Elemento,0xF6B448);
        if(tipo==1)return Elemento(at[i].Elemento,at[i].N==32?Cian:Azul);
        return *at[i].Elemento=='O'?0xAF6562:*at[i].Elemento=='N'?0x626BA2:0x5F737E;
    };
    auto ver=[&](int i){
        const int tipo=clase(i);
        if(tipo==3||tipo==1||tipo==2)return true;
        const V p=Q(at[i].P);
        return r<=18.3&&r>=8.05&&((p-foco.Centro)|foco.Ojo)<3.;
    };
    for(int i=0;i<nen;++i){
        const int u=en[i].I,v=en[i].J;
        if(!ver(u)||!ver(v))continue;
        const V x=Q(at[u].P),y=Q(at[v].P),med=(x+y)*.5;
        const double grosor=clase(u)==0?.064:clase(u)==2?FMath::Lerp(.35,.138,detalle):FMath::Lerp(.20,.115,detalle);
        Unir(e,x,med,grosor,colorAt(u));Unir(e,med,y,grosor,colorAt(v));
    }
    for(int i=0;i<nat;++i)if(ver(i)){
        int tipo=clase(i);
        const double radio=tipo==3?.409:tipo==2?.317:tipo==1?.3:.159;
        const double tam=tipo>0?radio*FMath::Lerp(1.7,1.,detalle):radio;
        Bol(e,Q(at[i].P),tam,colorAt(i),tipo==3?17:tipo>0?12:7);
    }
    if(conjunto){
        int ladoA=-1,ladoB=1;
        double minA=1.e4,maxB=-1.e4;
        const V der=(foco.Arriba^(-foco.Ojo)).GetSafeNormal();
        int ia=0,ib=nc-1;
        for(int i=0;i<nc;++i){
            V p=Q(ca[i].P);
            if(ca[i].N<=170&&p.Y<minA){minA=p.Y;ia=i;}
            if(ca[i].N>170&&p.Y>maxB){maxB=p.Y;ib=i;}
        }
        if(((Q(ca[ia].P)-Q(ca[ib].P))|der)>0.){ladoA=1;ladoB=-1;}else {ladoA=-1;ladoB=1;}
        Nota(d,Q(ca[ia].P),TEXT("Primer lóbulo"),Cian,ladoA);
        Nota(d,Q(ca[ib].P),TEXT("Segundo lóbulo"),Azul,ladoB);
        if(con)Nota(d,central,TEXT("Pepstatina"),Oro,-1);
    }else{
        Nota(d,as1,TEXT("Asp 32"),Cian,-1);
        Nota(d,as2,TEXT("Asp 215"),Azul,1);
        Nota(d,central,con?TEXT("Oxígeno de la pepstatina"):TEXT("Oxígeno del agua 363"),con?Oro:Agua,0);
        if(con&&r>8.05)Nota(d,Q(at[Pep::LigandoInicio+3].P),TEXT("Pepstatina"),Oro,-1);
        if(medidas){
            Puntear(e,as1,central);Puntear(e,as2,central);
            const V x=(d.Fase<.5)?as1:as2;
            Medida(d,central,x);
        }
    }
}
static void LipasaHumana(L& d,E& e){
    const bool sin=FAstraPepsina::SinTapa(d);
    const auto& k=d.PasoActual().Id;
    auto foco=[](const Lip::Vista& v){
        return F{Q(v.Blanco),Q(v.Observador),Q(v.Arriba),FMath::Max(.5*v.Alto,.315*v.Ancho)};
    };
    const F todo=foco(Lip::Conjunto),tapa=foco(Lip::Tapa),zona=foco(Lip::Sitio);
    const double u=FMath::SmoothStep(.04,.8,d.Fase);
    F f=todo;
    if(k==TEXT("lipasa")){
        f=Mover(todo,tapa,.46*u);
        f.Ojo=f.Ojo.RotateAngleAxis(-24.*(1.-u),f.Arriba);
    }else if(k==TEXT("triada"))f=Mover(Mover(todo,tapa,.46),zona,u);
    else if(k==TEXT("tapa")){
        f=sin?Mover(tapa,zona,d.Ajuste?1.:FMath::SmoothStep(.52,.91,d.Fase)):tapa;
    }
    if(d.Ajuste)f=sin?zona:tapa;
    d.Vista=f;
    const auto esTapa=[](int nr){return nr>=Lip::InicioTapa&&nr<=Lip::FinTapa;};
    const auto esCentro=[](int nr){return nr==153||nr==324||nr==353;};
    auto color=[&](int nr)->uint32{
        if(esTapa(nr))return Oro;
        if(esCentro(nr))return Cian;
        return nr<Lip::InicioCap||nr>Lip::FinCap?0x5687B4:0xA5699C;
    };
    auto visible=[&](int nr,V p){
        if(sin&&esTapa(nr))return false;
        if(f.R<15.&&((p-f.Centro)|f.Ojo)>2.4)return false;
        return V::Dist(f.Centro,p)<f.R*1.93;
    };
    Cinta(e,Lip::Traza,UE_ARRAY_COUNT(Lip::Traza),Sec::P1HLG,color,visible,f.R<14.?.6:1.);
    auto marca=[](int nr)->uint32{return nr==153?Cian:nr==353?0xD094FD:Azul;};
    auto sigue=[&](int i){int n=Lip::Atomos[i].N;return esCentro(n)||(!sin&&(n==227||n==236));};
    for(const auto& a:Lip::Enlaces)if(sigue(a.I)&&sigue(a.J)){
        const auto& x=Lip::Atomos[a.I];const auto& y=Lip::Atomos[a.J];
        const V A=Q(x.P),B=Q(y.P),M=(A+B)*.5;
        const uint32 c=esTapa(x.N)?Oro:marca(x.N);
        Unir(e,A,M,.108,Elemento(x.Elemento,c));Unir(e,B,M,.108,Elemento(y.Elemento,c));
    }
    for(int32 i=0;i<int32(UE_ARRAY_COUNT(Lip::Atomos));i++)if(sigue(i)){
        const auto& a=Lip::Atomos[i];
        Bol(e,Q(a.P),.296,Elemento(a.Elemento,esTapa(a.N)?Oro:marca(a.N)),12);
    }
    if(sin){
        const V s=Q(Lip::Atomos[Lip::Ser153OG].P),ne=Q(Lip::Atomos[Lip::His353NE2].P);
        const V nd=Q(Lip::Atomos[Lip::His353ND1].P),o=Q(Lip::Atomos[Lip::Asp324OD2].P);
        Nota(d,s,TEXT("Serina 153"),Cian,0);
        Nota(d,(ne+nd)*.5,TEXT("Histidina 353"),0xD094FD,0);
        Nota(d,o,TEXT("Aspartato 324"),Azul,0);
        Puntear(e,s,ne);Puntear(e,nd,o);
    }else{
        const V sg=Q(Lip::Atomos[Lip::Cys227SG].P);
        Nota(d,sg,TEXT("Tapa sobre el sitio"),Oro,1);
        for(const auto& r:Lip::Traza)if(r.N==201)Nota(d,Q(r.P),TEXT("Región de la cubierta"),0xE0A0CA,-1);
    }
}
}
void FAstraPepsina::Estructura(L& d,FAstraDibujo& e){
    if(d.PasoActual().Modo==TEXT("lipasa"))AstraVolumenEnzima::LipasaHumana(d,e);
    else AstraVolumenEnzima::ComplejoHumano(d,e);
}