#pragma once
// Núcleo portátil de recuperación de las guías. El visor y las pruebas ejecutan el mismo código.
// Las claves y el texto del índice son UTF-8. Los campos publicados se conservan literalmente.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace AstraIndiceTalleres {
using Cad = std::string;
using U = std::uint32_t;
using Oct = std::uint8_t;
constexpr U Dimension = 384;
using Vector = std::array<float,Dimension>;

struct Fuente { Cad Nombre, URL; };
struct Fragmento {
    Cad Voz, Categoria;
    U Milisegundos=0, Cita=0, Prioridad=0;
    std::vector<std::pair<U,U>> Pesos;
    Vector Semantica{};
};
struct Documento {
    Cad Id, Base, Grupo, Panel, Titulo, Medicion;
    Cad Pdb,Em,Nombre;
    std::vector<Fuente> Citas;
    std::vector<Oct> Pesos;
    std::vector<Fragmento> Frases;
};
struct Acierto {
    int Doc=0, Frase=0;
    double Total=0.;
};
struct Diccionario {
    Cad Texto;
    Vector Semantica{};
    U Frecuencia=0;
    double Peso=1.;
};

inline bool Digito(char C) { return C>='0' && C<='9'; }
inline bool Letras(char C) { return C>='a' && C<='z'; }
inline U Adler(const Oct* P, std::size_t Tam) {
    U A=1, B=0;
    for (std::size_t I=0; I<Tam; ++I) { A=(A+P[I])%65521U; B=(B+A)%65521U; }
    return A|(B<<16U);
}
struct Lector {
    const Oct* Bytes=nullptr;
    std::size_t Restan=0;
    bool Bien=true;
    U Numero(U Tope=0xffffffffU) {
        if(!Bien || Restan<4) { Bien=false; return 0; }
        const U V=U(Bytes[0])|(U(Bytes[1])<<8U)|(U(Bytes[2])<<16U)|(U(Bytes[3])<<24U);
        Bytes+=4;Restan-=4;
        if(V>Tope) { Bien=false;return 0; }
        return V;
    }
    Cad Texto(U Tope=2048) {
        const U N=Numero(Tope);
        if(!Bien||!N||N>Restan||std::memchr(Bytes,0,N)!=nullptr){ Bien=false;return {}; }
        Cad R(reinterpret_cast<const char*>(Bytes),N);
        Bytes+=N; Restan-=N;
        return R;
    }
    void Embedding(Vector& V) {
        if(!Bien||Restan<Dimension) { Bien=false;return; }
        float S=0.f;
        for(U I=0; I<Dimension; ++I){ const float T=float(Bytes[I])-128.f;V[I]=T;S+=T*T; }
        Bytes+=Dimension;Restan-=Dimension;
        if(S<1.f) { Bien=false;return; }
        const float N=1.f/std::sqrt(S);
        for(float& T:V) T*=N;
    }
};

// Sólo cambian las claves para emparejar. La frase y el crédito se muestran sin normalizar.
inline Cad Plano(const Cad& Entrada) {
    Cad R;
    for(std::size_t J=0;J<Entrada.size();++J) {
        const unsigned char C=static_cast<unsigned char>(Entrada[J]);
        if(C<128) {
            R+=C>='A'&&C<='Z'?char(C+32):char(C);continue;
        }
        if((C&0xc0U)==0x80U)continue;
        if(J+1>=Entrada.size())break;
        const unsigned char D=static_cast<unsigned char>(Entrada[J+1]);
        if(C==0xc3) {
            switch(D|0x20) {
                case 0xa0: case 0xa1: case 0xa2: case 0xa3: case 0xa4: R+='a';break;
                case 0xa8: case 0xa9: case 0xaa: case 0xab: R+='e';break;
                case 0xac: case 0xad: case 0xae: case 0xaf: R+='i';break;
                case 0xb1: R+='n';break;
                case 0xb2: case 0xb3: case 0xb4: case 0xb5: case 0xb6: R+='o';break;
                case 0xb9: case 0xba: case 0xbb: case 0xbc: R+='u';break;
                default: R+=' ';
            }
        }else if(C==0xce&&(D==0xb2||D==0x92)){R+="beta";}
        else if(C==0xce&&(D==0xb1||D==0x91)){R+="alfa";}
        else if((C==0xc2&&D==0xb5)||(C==0xce&&D==0xbc)){R+='u';}
        else if(C==0xc2&&(D==0xb2||D==0xb3)){R+=D==0xb2?'2':'3';}
        else if(C==0xe2&&D==0x82&&J+2<Entrada.size()&&static_cast<unsigned char>(Entrada[J+2])==0x82){R+='2';}
        else if(C!=0xcc){R+=' ';}
    }
    return R;
}
inline std::vector<Cad> Palabras(const Cad& S,bool TodasLasLetras=false) {
    std::vector<Cad> V;
    for(std::size_t I=0;I<S.size();) {
        if(!Digito(S[I])&&!Letras(S[I])){++I;continue;}
        Cad X;
        while(I<S.size()&&(Digito(S[I])||Letras(S[I])))X+=S[I++];
        if(I+1<S.size()&&(S[I]=='.'||S[I]==',')&&Digito(S[I+1])&&Digito(X[0])) {
            char Sep=S[I++]; Cad F;
            while(I<S.size()&&Digito(S[I]))F+=S[I++];
            if(Sep=='.'&&F.size()==3&&X[0]!='0'&&X.size()<=3)X+=F;
            else {
                while(!F.empty()&&F.back()=='0')F.pop_back();
                if(!F.empty()){X+='p';X+=F;}
            }
        }
        if(TodasLasLetras||X.size()>1||Digito(X[0]))V.push_back(X);
    }
    return V;
}
inline bool AUnaLetra(const Cad& A, const Cad& B) {
    if(A.size()>B.size())return AUnaLetra(B,A);
    if(A.size()+1<B.size()||A.empty()||A[0]!=B[0])return false;
    std::size_t I=0;
    while(I<A.size()&&A[I]==B[I])++I;
    if(I==A.size())return true;
    if(A.size()==B.size()&&I+1<A.size()&&A[I+1]==B[I]&&A[I]==B[I+1]&&A.compare(I+2,Cad::npos,B,I+2,Cad::npos)==0)return true;
    return A.compare(I+(A.size()==B.size()?1:0),Cad::npos,B,I+1,Cad::npos)==0;
}

// Las fichas describen grupos de un estudio. No hay precios, indicaciones para una
// persona ni predicciones individuales. Las expresiones se leen antes de descartar nexos.
inline bool FueraDelCatalogo(const std::vector<Cad>& Pal) {
    bool Persona=false,Riesgo=false,Medicacion=false,Directa=false,SiPrevio=false,Peticion=false,Clinica=false;
    for(const Cad& P:Pal) {
        if(P=="precio"||P=="presupuesto"||P=="comprar"||P=="comprarlo"||P=="cuesta"||
           P=="costaria"||P=="costo"||P=="garantia"||P=="pagar"||P=="cotizar")return true;
        if(P=="recetame"||P=="prescribeme"||P=="recetas"||P=="prescribis"||P=="recomendame")return true;
        if(SiPrevio&&(P=="tengo"||P=="sufro"||P=="padezco"))return true;
        SiPrevio=P=="si";
        Peticion=Peticion||P=="debo"||P=="deberia"||P=="conviene"||P=="necesito"||P=="recomendas"||
                 P=="recomiendas"||P=="recomendarias"||P=="tendre"||P=="recetarias"||P=="prescribeme";
        Clinica=Clinica||P=="diagnosticar"||P=="diagnosticarme"||P=="diagnosticas"||P=="recetar"||
                P=="receta"||P=="posologia"||P=="medicarme"||P=="sustituir"||P=="aumentarme"||
                P=="cirugia"||P=="operar"||P=="operarme"||P=="intervencion"||P=="operacion";
        Persona=Persona||P=="mi"||P=="mis"||P=="yo"||P=="tengo"||P=="tendre"||P=="duele"||P=="sufro";
        Riesgo=Riesgo||P=="riesgo"||P=="riesgos"||P=="probabilidad"||P=="pronostico"||P=="normal"||P=="diagnostico"||
                P=="duele"||P=="padezco"||P=="sufro";
        Medicacion=Medicacion||P=="dosis"||P=="medicamento"||P=="tomar"||P=="tomo"||P=="tratamiento"||P=="medicar"||
                    P=="tomarme"||P=="usar"||P=="tomarlo"||P=="darle";
        Directa=Directa||P=="me"||P=="debo"||P=="deberia"||P=="puedo"||P=="conviene"||P=="recomiendas";
    }
    return (Persona&&Riesgo)||(Medicacion&&(Persona||Directa))||
           (Clinica&&(Persona||Directa||Peticion))||(Peticion&&(Persona||Medicacion||Directa));
}

// Duraciones exactas. Se mantienen separados los meses de calendario y el tiempo
// de reloj. Por ejemplo, tres meses no se equiparan a noventa días.
inline int NumeroBreve(const Cad& S) {
    static const std::unordered_map<Cad,int> Numeros{
        {"un",1},{"una",1},{"uno",1},{"primer",1},{"primero",1},{"primera",1},{"dos",2},{"tres",3},
        {"cuatro",4},{"cinco",5},{"seis",6},{"siete",7},{"ocho",8},{"nueve",9},{"diez",10},
        {"once",11},{"doce",12},{"trece",13},{"catorce",14},{"quince",15},{"dieciseis",16},
        {"diecisiete",17},{"dieciocho",18},{"diecinueve",19},{"veinte",20},{"veintiuno",21},
        {"veintiun",21},{"veintiuna",21},{"veintidos",22},{"veintitres",23},{"veinticuatro",24},
        {"veinticinco",25},{"veintiseis",26},{"veintisiete",27},{"veintiocho",28},{"veintinueve",29},
        {"treinta",30},{"cuarenta",40},{"cincuenta",50},{"sesenta",60},{"setenta",70},
        {"ochenta",80},{"noventa",90},{"cien",100}
    };
    if(S.empty())return 0;
    if(!Digito(S[0])){
        auto X=Numeros.find(S);
        return X==Numeros.end()?0:X->second;
    }
    if(S.size()>3)return 0;
    int V=0;
    for(char C:S){if(!Digito(C))return 0;V=V*10+int(C-'0');}
    return V;
}
inline int DuracionUnica(const std::vector<Cad>& P) {
    static const std::unordered_map<Cad,int> Unidades{
        {"minuto",1},{"minutos",1},{"hora",60},{"horas",60},{"dia",1440},{"dias",1440},
        {"semana",10080},{"semanas",10080},{"mes",-1},{"meses",-1},{"ano",-12},{"anos",-12}
    };
    int Plazo=0;
    for(std::size_t I=1;I<P.size();++I) {
        const auto UMedida=Unidades.find(P[I]);
        if(UMedida==Unidades.end())continue;
        int N=NumeroBreve(P[I-1]);if(!N)continue;
        // Una fracción, una cifra decimal o una segunda duración no son equivalencias seguras.
        if(I>=2&&(Digito(P[I-2][0])||P[I-2]=="coma"||P[I-2]=="punto"||P[I-2]=="medio"))return 0;
        if(I+2<P.size()&&P[I+1]=="y"&&(P[I+2]=="media"||P[I+2]=="medio"))return 0;
        if(I>=3&&(P[I-2]=="a"||P[I-2]=="o"||P[I-2]=="hasta")&&NumeroBreve(P[I-3]))return 0;
        if(I>=3&&P[I-2]=="de"&&(P[I-3]=="menos"||P[I-3]=="mas"))return 0;
        if(I>=3&&P[I-2]=="y"){
            const int X=NumeroBreve(P[I-3]);
            if(X>=30&&X<100&&X%10==0&&N<10)N+=X;
            else if(X)return 0;
        }
        const int T=N*UMedida->second;
        if(Plazo&&Plazo!=T)return 0;
        Plazo=T;
    }
    return Plazo;
}

// Un número, una unidad o un nexo gramatical pueden precisar una medición.
// Por sí solos no identifican una segunda entidad independiente.
inline bool EsConcepto(const Cad& S) {
    static const std::unordered_set<Cad> Funcion{
        "ante","bajo","cabe","con","contra","de","desde","durante","en","entre","hacia","hasta","mediante",
        "para","por","segun","sin","sobre","tras","versus","via","aunque","porque","pero","cuando","donde",
        "antes","despues","mientras","mas","menos","mayor","menor","igual","todos","cada","ambos","otras","otros",
        "ser","estar","haber","hace","tiene","hay","fue","era","mismo","otra","otro","nueva","nuevo","total",
        "primero","segundo","tercero","hora","horas","minuto","minutos","dia","dias","mes","meses",
        "semana","semanas","ano","anos"
    };
    return !S.empty()&&!Digito(S[0])&&!NumeroBreve(S)&&!Funcion.count(S);
}
// En «medida de una cosa» la última palabra puede determinar de qué se habla.
// Si falta y la consulta ya contiene otras dudas, exigimos más respaldo en la voz.
inline bool ComplementoFinal(const std::vector<Cad>& P) {
    if(P.size()<2)return false;
    const auto& X=P[P.size()-2];
    if(X=="del"||X=="al")return true;
    if(P.size()<3||(X!="el"&&X!="la"&&X!="los"&&X!="las"&&X!="un"&&X!="una"&&X!="unos"&&X!="unas"))return false;
    const auto& Y=P[P.size()-3];
    return Y=="de"||Y=="en"||Y=="para"||Y=="sobre";
}

class Coleccion {
    std::vector<Diccionario> Vocab;
    std::unordered_map<Cad,U> Mapa;
    std::unordered_set<Cad> Ignorar;
    std::size_t Desde=0,Hasta=0;
    bool Molecular=false;
    bool Leer(Lector& L,std::vector<Documento>& Docs) {
        if(L.Numero()!=Dimension)return false;
        const U Nt=L.Numero(12000), Na=L.Numero(50000), Ns=L.Numero(5000), Nd=L.Numero(500);
        if(!L.Bien||!Nt||!Na||!Nd)return false;
        Vocab.resize(Nt);Mapa.reserve(Na);
        for(auto& T:Vocab){
            T.Texto=L.Texto(256);L.Embedding(T.Semantica);
            if(!L.Bien)return false;
        }
        for(U I=0;I<Na;++I) {
            Cad K=L.Texto(256);const U N=L.Numero(Nt-1);
            if(!L.Bien||!Mapa.emplace(std::move(K),N).second)return false;
        }
        for(U I=0;I<Ns;++I) {
            const Cad K=L.Texto(256);if(!L.Bien)return false;Ignorar.insert(K);
        }
        std::unordered_set<Cad> Ids,Bases;
        U Originales=0;
        for(U I=0;I<Nd;++I) {
            Docs.emplace_back();
            auto& D=Docs.back();
            D.Id=L.Texto(120);D.Base=L.Texto(120);D.Grupo=L.Texto();D.Panel=L.Texto(40);
            D.Titulo=L.Texto();D.Medicion=L.Texto();
            if(!L.Bien||!Ids.insert(D.Id).second||!Bases.insert(D.Base).second)return false;
            const bool Clinica=D.Panel=="aula.publicacion"&&D.Base.rfind("fx_",0)==0&&D.Id=="taller_estudio_"+D.Base.substr(3);
            if(Molecular){
                if(D.Panel!="lupa_molecula"||D.Id!="taller_molecula_"+D.Base)return false;
                D.Pdb=L.Texto(4);D.Em=L.Texto(10);D.Nombre=L.Texto(220);
                if(!L.Bien)return false;
            }else if(!Clinica&&!( (D.Id=="taller_aire"&&D.Panel=="lupa_aire"&&D.Base=="p_presion")||
                (D.Id=="taller_formas"&&D.Panel=="piezas"&&D.Base=="p_organo")||
                (D.Id=="taller_arbol"&&D.Panel=="lupa_arbol"&&D.Base=="p_ramas")||
                (D.Id=="taller_cardio"&&D.Panel=="lupa_cardio"&&D.Base=="c_resonancia")||
                (D.Id=="taller_musculo"&&D.Panel=="lupa_musculo"&&D.Base=="m_fibras")||
                (D.Id=="taller_renal"&&D.Panel=="lupa_renal"&&D.Base=="r_barrera")||
                (D.Id=="taller_mesa"&&D.Panel=="aumentada"&&D.Base=="p_tc")))return false;
            const bool BaseDeFrecuencia=D.Id!="taller_formas";
            if(BaseDeFrecuencia)++Originales;
            const U Nc=L.Numero(Molecular?32:8);
            if(!Nc)return false;
            for(U C=0;C<Nc;++C){
                D.Citas.push_back({L.Texto(),L.Texto(4096)});
                if(!L.Bien||D.Citas.back().URL.rfind("https://",0)!=0)return false;
            }
            D.Pesos.assign(Nt,0);
            const U Nap=L.Numero(Nt);
            for(U J=0;J<Nap;++J){
                const U Term=L.Numero(Nt-1), Valor=L.Numero(7);
                if(!L.Bien||!Valor||D.Pesos[Term])return false;
                D.Pesos[Term]=static_cast<Oct>(Valor);
                if(BaseDeFrecuencia)++Vocab[Term].Frecuencia;
            }
            const U Nf=L.Numero(500);
            if(!Nf)return false;
            U Ultima=0;
            for(U J=0;J<Nf;++J){
                D.Frases.emplace_back(); auto& F=D.Frases.back();
                F.Voz=L.Texto(4096);F.Categoria=L.Texto();
                F.Milisegundos=L.Numero(3600000);F.Cita=L.Numero(Nc-1);F.Prioridad=L.Numero(8);
                if(!L.Bien||(J>0&&F.Milisegundos<=Ultima))return false;
                Ultima=F.Milisegundos;
                const U Np=L.Numero(Nt);
                for(U K=0;K<Np;++K) {
                    const U Id=L.Numero(Nt-1), Valor=L.Numero(2);
                    if(!L.Bien||!Valor||!D.Pesos[Id])return false;
                    F.Pesos.emplace_back(Id,Valor);
                }
                L.Embedding(F.Semantica);
                if(!L.Bien)return false;
            }
        }
        for(auto& T:Vocab){
            // Los términos ya publicados retienen el peso de su colección de origen.
            // Para las voces exclusivas del comparador se usa la colección ampliada.
            const double N=T.Frecuencia?double(Originales):double(Nd);
            const double F=T.Frecuencia?double(T.Frecuencia):1.;
            T.Peso=.34+std::log((N+1.)/(F+.5));
            if(Digito(T.Texto[0])&&T.Texto.size()<=2)T.Peso*=.83;
        }
        return L.Bien&&L.Restan==0;
    }
    int Termino(const Cad& X) const {
        auto It=Mapa.find(X);
        if(It!=Mapa.end())return int(It->second);
        if(X.size()<7||Digito(X[0]))return -1;
        int Elegido=-1;
        for(const auto& Par:Mapa) {
            if(!AUnaLetra(X,Par.first))continue;
            if(Elegido>=0&&Elegido!=int(Par.second))return -1;
            Elegido=int(Par.second);
        }
        return Elegido;
    }
    static double Coseno(const Vector& A,const Vector& B) {
        float V=0.f;
        for(U J=0;J<Dimension;++J)V+=A[J]*B[J];
        return double(V);
    }
    static int Representativa(const Documento& D) {
        for(std::size_t I=0;I<D.Frases.size();++I)if(D.Frases[I].Prioridad>=5)return int(I);
        return 0;
    }
public:
    std::size_t Cantidad()const{return Hasta-Desde;}
    bool Cargar(const Oct* B,std::size_t Tam,std::vector<Documento>& Docs,bool EsMolecular) {
        Desde=Docs.size();Molecular=EsMolecular;
        const char* Firma=Molecular?"ATMOLE01":"ATGUIA02";
        if(!B||Tam<32||Tam>33554432||std::memcmp(B,Firma,8)!=0)return false;
        Lector P{B+Tam-4,4,true};
        if(P.Numero()!=Adler(B,Tam-4))return false;
        Lector L{B+8,Tam-12,true};
        if(!Leer(L,Docs))return false;
        Hasta=Docs.size();
        return true;
    }

    // El texto vacío enumera. Una consulta sin ancla textual no selecciona evidencia.
    // El vector de consulta interpola embeddings de términos y siempre queda subordinado al léxico.
    std::vector<Acierto> Buscar(const std::vector<Documento>& Docs,const Cad& Entrada,bool UsarVectores,bool Rescate=false)const {
        std::vector<Acierto> R;
        const Cad Limpia=Plano(Entrada);
        const bool Todas=Limpia.find_first_not_of(" \n\t\r")==Cad::npos;
        for(std::size_t I=Desde;I<Hasta;++I) {
            const auto& D=Docs[I];
            if(Todas||Limpia==D.Id||Limpia==D.Base||(D.Base.rfind("fx_",0)==0&&Limpia==D.Base.substr(3)))
                R.push_back({int(I),Representativa(D),1.});
        }
        if(Todas||!R.empty())return R;
        auto Pals=Palabras(Limpia);
        if(FueraDelCatalogo(Pals))return R;
        if(Molecular){
            std::vector<Cad> Compuestas;
            for(const auto& T:Pals){
                if(!Compuestas.empty()&&(T=="1"||T=="2"||T=="uno"||T=="dos")){
                    auto& Ultima=Compuestas.back();
                    if(Ultima=="beta"||Ultima=="sglt"||Ultima=="at"||Ultima=="oct"){
                        Ultima+=(T=="1"||T=="uno")?'1':'2';continue;
                    }
                }
                Compuestas.push_back(T);
            }
            Pals=std::move(Compuestas);
        }
        U Correcciones=0;
        std::vector<U> Q;
        std::vector<double> Valor(Vocab.size(),0.);
        std::unordered_set<Cad> Desconocidas;
        double Suma=0.;
        Vector Proyeccion{};
        for(std::size_t Pal=0;Pal<Pals.size();++Pal) {
            const auto& P=Pals[Pal];
            // «Qué dice el estudio» usa el verbo. «Coeficiente de Dice» nombra una medida.
            if(P=="dice"&&Pal==1&&Pals[0]=="que")continue;
            if(Ignorar.count(P))continue;
            const int N=Termino(P);
            if(N<0){ Desconocidas.insert(P);continue; }
            const U Id=U(N);if(Valor[Id]>0.)continue;
            if(Mapa.find(P)==Mapa.end())++Correcciones;
            const auto& T=Vocab[Id];
            Q.push_back(Id); Valor[Id]=T.Peso;Suma+=T.Peso;
            if(UsarVectores&&!Digito(T.Texto[0]))
                for(U J=0;J<Dimension;++J)Proyeccion[J]+=float(T.Peso)*T.Semantica[J];
        }
        std::size_t SinExplicar=0;
        for(const auto& P:Desconocidas)if(P.size()>1&&!Digito(P[0]))++SinExplicar;
        if(Q.empty()||(!Rescate&&Desconocidas.size()>=Q.size()))return R;
        if(Rescate&&(Q.size()<2||SinExplicar>Q.size()||Correcciones>1))return R;
        const int Plazo=Rescate?DuracionUnica(Palabras(Limpia,true)):0;
        const bool Complemento=SinExplicar&&ComplementoFinal(Pals)&&!Ignorar.count(Pals.back())&&EsConcepto(Pals.back());
        const int Ultima=Complemento?Termino(Pals.back()):-1;
        if(Correcciones>1&&Q.size()<std::size_t(Correcciones)+2)return R;
        float M=0.f;for(float V:Proyeccion)M+=V*V;
        if(M>0.f){
            const float Inv=1.f/std::sqrt(M);
            for(float& V:Proyeccion)V*=Inv;
        }
        for(std::size_t I=Desde;I<Hasta;++I){
            const auto& D=Docs[I];
            double Lex=0.,Cubierto=0.;U Cuenta=0,Raras=0,Conceptos=0;bool Distintiva=false;bool Ancla=false,Principal=false;
            bool Especifica=!Molecular&&D.Id!="taller_formas";
            for(U Id:Q) {
                const U W=D.Pesos[Id];if(W==0)continue;
                const double V=Valor[Id];
                Lex+=V*(.58+.097*double(W));
                Cubierto+=V; ++Cuenta;
                if(W>=3&&(V>=1.18||W>=5))Ancla=true;
                if(W>=6)Principal=true;
                if(W==7)Especifica=true;
                if(W>=5&&EsConcepto(Vocab[Id].Texto))++Conceptos;
                if(W>=3&&Vocab[Id].Frecuencia<=2&&!Digito(Vocab[Id].Texto[0])){
                    Distintiva=true;
                    if(W>=5)++Raras;
                }
            }
            const double Cobertura=Cubierto/Suma;
            const std::size_t Ausentes=Q.size()-Cuenta;
            // Si el contexto omitido pesa al menos tanto como el reconocido,
            // comprobamos que lo reconocido forme una relación en la fuente.
            const bool Incierto=Ausentes&&(SinExplicar||Ausentes>=2)&&SinExplicar+Ausentes>=Cuenta;
            bool OmiteClave=false;
            if(Incierto&&SinExplicar)for(U Id:Q)if(!D.Pesos[Id]&&Vocab[Id].Frecuencia<=2&&!Digito(Vocab[Id].Texto[0])){
                OmiteClave=true;break;
            }
            if(!Ancla)continue;
            if(!Rescate){
                if(!Especifica||Cobertura<.50||(!Desconocidas.empty()&&Cuenta<2))continue;
                if(Q.size()==2&&Cuenta<2)continue;
            }else{
                // No basta con la proximidad del vector. Se exige al menos una palabra
                // distintiva de la guía o una medida junto al plazo de la pregunta.
                if((!Plazo&&(!Raras||Cuenta<2))||SinExplicar>Cuenta)continue;
                if(!Plazo&&Cobertura<.44)continue;
            }
            const bool ObjetoAjeno=Complemento&&(Ultima<0||!D.Pesos[U(Ultima)]);
            if(ObjetoAjeno&&(Cuenta<3||(Ultima<0&&Conceptos<3))){
                // Si el referente final no está documentado, un par de palabras genéricas
                // no basta. Un identificador inequívoco permite entrar a su ficha.
                bool ConNombre=false;
                if(!D.Nombre.empty())for(const auto& Pal:Palabras(Plano(D.Nombre))){
                    if(std::find(Pals.begin(),Pals.end(),Pal)!=Pals.end()){ConNombre=true;break;}
                }
                if(!ConNombre)continue;
            }
            if(Incierto&&SinExplicar&&!Conceptos)continue;
            bool Respaldo=false,Rotulo=false,EnCita=false,EnTitulo=false;
            std::unordered_set<U> Sujetos;
            if(Incierto||Rescate){
                auto Coincide=[&](const Cad& S,bool EsFuente){
                    for(const auto& P:Palabras(Plano(S))){
                        const auto J=Mapa.find(P);
                        if(J==Mapa.end()||Valor[J->second]==0.)continue;
                        const auto X=J->second;
                        if(D.Pesos[X]<5||Digito(P[0]))continue;
                        Sujetos.insert(X);
                        if(!EsFuente)Rotulo=true;
                        if(Vocab[X].Frecuencia<=2){Respaldo=true;if(EsFuente)EnCita=true;}
                    }
                };
                Coincide(D.Titulo,false);EnTitulo=Rotulo;
                Coincide(D.Medicion,false);
                for(const auto& C:D.Citas)Coincide(C.Nombre,true);
                // Una formulación larga puede rodear de palabras ajenas la misma medida.
                // Tres conceptos, un término del título y dos palabras dichas juntas la respaldan.
                if(SinExplicar>=2&&!Respaldo&&!(Conceptos>=3&&Rotulo))continue;
            }
            bool Literal=false;
            // Con vocabulario ajeno y pocos términos de voz, exigimos que sean
            // vecinos en una frase o que haya un título, medición o fuente explícita.
            bool Coherente=Principal||Desconocidas.empty()||Cuenta>3;
            double Mejor=-1.,Apoyo=0.,Sem=0.;int Jmejor=Representativa(D);
            for(std::size_t J=0;J<D.Frases.size();++J) {
                const auto& F=D.Frases[J];
                double EnFrase=0.;U Aciertos=0,Voz=0;bool Tema=false;
                for(const auto& T:F.Pesos) {
                    if(Valor[T.first]<=0.)continue;
                    if(++Aciertos>=2)Coherente=true;
                    const bool Cifra=Digito(Vocab[T.first].Texto[0]);
                    if(T.second==2){++Voz;if(!Cifra&&D.Pesos[T.first]>=5&&Vocab[T.first].Frecuencia<=3&&!NumeroBreve(Vocab[T.first].Texto))Tema=true;}
                    EnFrase+=Valor[T.first]*(Cifra?1.55:T.second==2?1.:.92);
                }
                if(Voz>=2)Literal=true;
                if(Rescate){
                    const bool ConPlazo=Plazo&&Tema&&Voz&&DuracionUnica(Palabras(Plano(F.Voz),true))==Plazo;
                    const bool Autor=EnCita&&D.Panel=="aula.publicacion"&&Raras>=2;
                    const bool ConTexto=Conceptos>=2&&(Voz>=2||(Voz&&(Sujetos.size()>=2||Autor)));
                    const bool Destino=Especifica||(Aciertos>=2&&Voz>=2&&Cuenta>=3);
                    if(!Destino||(!ConPlazo&&!ConTexto))continue;
                    if(!ConPlazo&&Cobertura<((Raras>=2||Sujetos.size()>=2)?.44:.60))continue;
                    if(Voz>=2)EnFrase+=.24*Suma;
                    if(Autor&&Voz<2){
                        if(Mejor<0.){Jmejor=Representativa(D);Mejor=.01;Coherente=true;}
                        continue;
                    }
                    if(ConPlazo){EnFrase+=.35*Suma;Coherente=true;}
                }
                const double Similar=M>0.f?Coseno(Proyeccion,F.Semantica):0.;
                const double Puntos=EnFrase/Suma+.19*Similar+.056*double(F.Prioridad);
                if(Puntos>Mejor){Mejor=Puntos;Jmejor=int(J);Apoyo=EnFrase/Suma;Sem=Similar;}
            }
            if((Incierto||Rescate)&&SinExplicar>=2&&!Respaldo&&!Literal)continue;
            if(Incierto&&ObjetoAjeno&&!Literal)continue;
            if(!Coherente||Mejor<0.||((Incierto&&!Respaldo&&!EnTitulo)&&!(Rotulo&&Distintiva&&!OmiteClave)&&!Literal))continue;
            if(Apoyo==0.)Jmejor=Representativa(D);
            R.push_back({int(I),Jmejor,Lex/Suma+.15*Apoyo+.11*Sem+.075*Cubierto/Suma});
        }
        std::sort(R.begin(),R.end(),[](const Acierto& X,const Acierto& Y){
            return X.Total>Y.Total||(X.Total==Y.Total&&X.Doc<Y.Doc);
        });
        if(!R.empty())while(R.back().Total<R.front().Total*.58)R.pop_back();
        return R;
    }
};

class Indice {
    Coleccion Guias,Estructuras;
    static bool EsPDB(const Cad& P) {
        if(P.size()!=4||!Digito(P[0]))return false;
        for(const auto C:P)if(!Digito(C)&&!Letras(C))return false;
        return true;
    }
    static int Primera(const Documento& D,int Cita=-1) {
        for(std::size_t J=0;J<D.Frases.size();++J) {
            const auto& F=D.Frases[J];
            if(Cita<0?F.Prioridad>=5:int(F.Cita)==Cita)return int(J);
        }
        return 0;
    }
    bool Abrir(const Oct* B,std::size_t Tam) {
        if(!B||Tam<32||Tam>33554432)return false;
        if(std::memcmp(B,"ATGUIA02",8)==0)return Guias.Cargar(B,Tam,Docs,false);
        if(std::memcmp(B,"ATGUIA03",8)!=0)return false;
        Lector Pie{B+Tam-4,4,true},Cab{B+8,8,true};
        if(Pie.Numero()!=Adler(B,Tam-4))return false;
        const U NG=Cab.Numero(33554432),NE=Cab.Numero(33554432);
        if(!Cab.Bien||NG<32||NE<32||std::size_t(NG)+NE+20!=Tam)return false;
        if(!Guias.Cargar(B+16,NG,Docs,false)||!Estructuras.Cargar(B+16+NG,NE,Docs,true))return false;
        std::unordered_set<Cad> Condiciones,Codigos,Mapas;
        for(const auto& D:Docs){
            if(D.Panel=="aula.publicacion")Condiciones.insert(D.Base.substr(3));
            if(D.Panel!="lupa_molecula")continue;
            if(!Condiciones.count(D.Base)||!EsPDB(D.Pdb)||!Codigos.insert(D.Pdb).second)return false;
            if(D.Em!="-"){
                for(const auto C:D.Em)if(!Digito(C))return false;
                if(!Mapas.insert(D.Em).second)return false;
            }
            if(D.Citas.size()<2||Plano(D.Citas[0].URL).find("/structure/"+D.Pdb)==Cad::npos)return false;
            if(D.Em!="-"&&Plano(D.Citas[1].URL).find(D.Em)==Cad::npos)return false;
        }
        return true;
    }
public:
    std::vector<Documento> Docs;
    bool Cargar(const Oct* B,std::size_t Tam) {
        *this=Indice();
        if(Abrir(B,Tam))return true;
        *this=Indice();return false;
    }
    std::vector<Acierto> Buscar(const Cad& Entrada,bool UsarVectores=true)const {
        // El bloque de las guías previas se lee sin alterar sus palabras, pesos ni vectores.
        if(!Estructuras.Cantidad())return Guias.Buscar(Docs,Entrada,UsarVectores);
        const Cad Q=Plano(Entrada);
        const bool Lista=Q.find_first_not_of(" \n\t\r")==Cad::npos;
        std::vector<Acierto> Directos;
        for(std::size_t I=0;I<Docs.size();++I) {
            const auto& D=Docs[I];
            if(Lista||Q==D.Id||Q==D.Base||(!D.Pdb.empty()&&Q==Plano(D.Titulo))||
               (D.Base.rfind("fx_",0)==0&&Q==D.Base.substr(3)))
                Directos.push_back({int(I),Primera(D),1.});
        }
        if(Lista||!Directos.empty())return Directos;
        // Un identificador completo distingue siempre los dos destinos. El ID de la
        // patología conserva el ensayo previo y añade su práctica molecular a continuación.
        if(Q.rfind("taller_",0)==0||Q.rfind("fx_",0)==0)return {};
        const auto Tokens=Palabras(Q);
        if(FueraDelCatalogo(Tokens))return {};
        Cad Registro,Mapa;
        bool Incompatibles=false;
        auto Fijar=[&](Cad& Actual,const Cad& Clave){
            if(!Actual.empty()&&Actual!=Clave)Incompatibles=true;
            Actual=Clave;
        };
        bool Estructural=false,Personal=false,VerMapa=false;
        static const std::unordered_set<Cad> Terminos{
            "pdb","emd","emdb","pdbe","rcsb","mmcif","cif","mapa","mapas","estructura","estructuras",
            "estructural","estructurales","resolucion","difraccion","cristal","cristales","cristalografia",
            "crioem","criomicroscopia","densidadexperimental","diana","dianas","receptor","receptores",
            "molecula","moleculas","molecular","moleculares","union","une","unen","unido","unida","bolsillo",
            "ligando","ligandos","atomo","atomos","atomico","atomica","cadena","cadenas","coordenadas","sitio",
            "residuo","residuos","angstrom","angstroms","afinidad","contacto","contactos","inhibicion","enzima",
            "mecanismo","aminoacido","aminoacidos","complejo","cristalino","subunidad","transportador","dominio",
            "actua","actuan","bloquea","inhibe","antagoniza","activa","reconoce","interaccion","acoplamiento",
            "unirse","funciona","cotransportador","especie","xa","sglt2","oct1","ncc","at1","sintasa","farnesil",
            "beta1","beta2","agonista","antagonista","bloqueo","inhibicion"
        };
        for(std::size_t I=0;I<Tokens.size();++I){
            const Cad& T=Tokens[I];
            if(Terminos.count(T))Estructural=true;
            if(T=="mapa"||T=="mapas"||T=="pdbe"||T=="emdb"||T=="emd")VerMapa=true;
            if(T=="dosis"||T=="recetame"||T=="posologia"||T=="tomarme"||T=="recetar"||T=="prescribir")Personal=true;
            if((T=="pdb"||T=="rcsb"||T=="pdbe")&&I+1<Tokens.size()&&EsPDB(Tokens[I+1]))Fijar(Registro,Tokens[I+1]);
            if((T=="emdb"||T=="emd")&&I+1<Tokens.size()&&Digito(Tokens[I+1][0]))Fijar(Mapa,Tokens[I+1]);
            if(T.rfind("emd",0)==0&&T.size()>3&&Digito(T[3]))Fijar(Mapa,T.substr(3));
            if(T.rfind("pdb",0)==0&&T.size()==7&&EsPDB(T.substr(3)))Fijar(Registro,T.substr(3));
            if(EsPDB(T)){
                for(const auto& D:Docs)if(!D.Pdb.empty()&&D.Pdb==T)Fijar(Registro,T);
            }
        }
        if(Incompatibles)return {};
        if(Tokens.size()==2&&Tokens[0]=="beta")Estructural=true;
        if(!Mapa.empty()||!Registro.empty()){
            if(Personal)return {};
            for(const auto& D:Docs){
                if(D.Pdb.empty()||((Registro.empty()||D.Pdb==Registro)&&(Mapa.empty()||D.Em==Mapa)))continue;
                for(const auto& Sustancia:Palabras(Plano(D.Nombre)))
                    for(const auto& T:Tokens)if(T==Sustancia)return {};
            }
            for(std::size_t J=0;J<Docs.size();++J){
                const auto& D=Docs[J];
                if(!D.Pdb.empty()&&(Registro.empty()||Registro==D.Pdb)&&(Mapa.empty()||Mapa==D.Em))
                    return {{int(J),Primera(D,VerMapa||!Mapa.empty()?1:0),1.}};
            }
            return {};
        }
        auto G=Guias.Buscar(Docs,Entrada,UsarVectores);
        if(Personal)return G;
        const bool General=Q=="moleculas"||Q=="molecula"||Q=="mapas moleculares"||Q=="estructuras moleculares"||
            Q=="pdb"||Q=="estructuras"||Q=="ligandos"||Q=="mapas de densidad"||Q=="emdb"||Q=="pdbe";
        std::vector<Acierto> M;
        if(General){
            for(std::size_t J=0;J<Docs.size();++J){
                const auto& D=Docs[J];
                if(D.Pdb.empty()||(Q=="emdb"&&D.Em=="-")||(Q=="pdbe"&&D.Em!="-"))continue;
                M.push_back({int(J),Primera(D,(Q=="emdb"||Q=="pdbe"||Q=="mapas de densidad")?1:0),1.});
            }
        }else M=Estructuras.Buscar(Docs,Entrada,UsarVectores);
        if(G.empty()&&M.empty()&&!General){
            // La segunda lectura sólo se activa después de una abstención completa.
            G=Guias.Buscar(Docs,Entrada,UsarVectores,true);
            // No se deduce una diana molecular de magnitudes físicas compartidas
            // con otros dominios. La consulta tiene que pedir esa clase de evidencia.
            if(Estructural)M=Estructuras.Buscar(Docs,Entrada,UsarVectores,true);
            if(G.size()+M.size()>1)return {};
        }
        // «Sin» conserva el sentido de una etiqueta de comparación. La coincidencia
        // debe incluir el rótulo completo de una única barra de la publicación.
        // No se selecciona otra guía ni se modifica el crédito de la frase.
        if(std::find(Tokens.begin(),Tokens.end(),"sin")!=Tokens.end()){
            for(auto& A:G){
                const auto& D=Docs[std::size_t(A.Doc)];
                if(D.Panel!="aula.publicacion")continue;
                int N=-1;
                for(std::size_t J=0;J<D.Frases.size();++J){
                    const auto& F=D.Frases[J];
                    if(F.Categoria!="Resultado")continue;
                    const auto Fin=F.Voz.find(". ");
                    if(Fin==Cad::npos)continue;
                    const auto Etiqueta=Palabras(Plano(F.Voz.substr(0,Fin)));
                    if(Etiqueta.size()<2||Etiqueta.front()!="sin")continue;
                    if(std::search(Tokens.begin(),Tokens.end(),Etiqueta.begin(),Etiqueta.end())==Tokens.end())continue;
                    if(N>=0){N=-1;break;}
                    N=int(J);
                }
                if(N>=0)A.Frase=N;
            }
        }
        if(VerMapa)for(auto& R:M)R.Frase=Primera(Docs[std::size_t(R.Doc)],1);
        // Son dos espacios de puntuación. No se comparan valores absolutos de vocabularios distintos.
        // Por defecto se conserva el estudio clínico. Una pregunta de estructura invierte la prioridad.
        if(!G.empty()&&!M.empty()){
            const auto& H=Docs[std::size_t(G[0].Doc)];
            const auto& D=Docs[std::size_t(M[0].Doc)];
            // Una intervención que sólo aparece en las limitaciones de la ficha
            // no fue necesariamente investigada en ese estudio.
            if(Q==Plano(D.Nombre)&&H.Base=="fx_"+D.Base&&
               H.Frases[std::size_t(G[0].Frase)].Categoria=="Límites del estudio")Estructural=true;
        }
        if(Estructural||General){M.insert(M.end(),G.begin(),G.end());return M;}
        G.insert(G.end(),M.begin(),M.end());return G;
    }
};
}
