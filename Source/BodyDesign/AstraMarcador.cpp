#include "AstraMarcador.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "PreOpenCVHeaders.h"
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/calib3d.hpp>
#include <opencv2/aruco.hpp>
#include "PostOpenCVHeaders.h"

namespace AstraMarcaCPU
{
    constexpr int Identificador = 23;
    constexpr int Diccionario = cv::aruco::DICT_4X4_50;
    using Matriz = cv::Matx33d;
    using Vector = cv::Vec3d;
    using Poligono = std::vector<cv::Point2f>;

    static bool Formato(const unsigned char* pixeles, int w, int h, double f)
    {
        return pixeles != nullptr && w >= 64 && h >= 64 && w <= 8192 && h <= 8192
            && std::isfinite(f) && f >= 1.0 && f <= 100.0 * (std::max)(w,h);
    }

    static Matriz Intrinseca(int w, int h, double f)
    {
        return Matriz(f,0.0,0.5*w, 0.0,f,0.5*h, 0.0,0.0,1.0);
    }

    // Cuatro puntos convexos, por orden del código impreso y sin reflejo.
    static bool Examinar(const Poligono& p, int w, int h, double& media)
    {
        if (p.size()!=4) return false;
        double perimetro=0.0, corto=1.e20, largo=0.0, dobleArea=0.0;
        for (int i=0; i<4; ++i)
        {
            const cv::Point2d a=p[i], b=p[(i+1)%4], c=p[(i+2)%4];
            if (!(a.x>=3.0 && a.x<=w-4.0 && a.y>=3.0 && a.y<=h-4.0)) return false;
            const cv::Point2d u=b-a, v=c-b;
            const double longitud=std::sqrt(u.dot(u));
            if (u.cross(v)<=0.20*longitud*std::sqrt(v.dot(v))) return false;
            dobleArea+=a.cross(b);
            perimetro+=longitud;
            corto=(std::min)(corto,longitud);
            largo=(std::max)(largo,longitud);
        }
        media=0.25*perimetro;
        return corto>=34.0 && media>=48.0 && dobleArea>=3600.0 && largo<=3.0*corto;
    }

    // Comprobación independiente de las 36 celdas. La orientación la da ArUco.
    // Muestrear sólo el centro de cada celda reduce el efecto de los bordes borrosos.
    static bool VerificarTinta(const cv::Mat& gris, const Poligono& p)
    {
        constexpr unsigned char Patron[6][6]={
            {0,0,0,0,0,0},{0,1,1,0,1,0},{0,1,1,0,1,0},
            {0,1,0,0,0,0},{0,0,0,1,0,0},{0,0,0,0,0,0}
        };
        const cv::Point2f destino[4]={{-.5f,-.5f},{95.5f,-.5f},{95.5f,95.5f},{-.5f,95.5f}};
        cv::Mat lectura;
        cv::warpPerspective(gris,lectura,cv::getPerspectiveTransform(p.data(),destino),
                            cv::Size(96,96),cv::INTER_LINEAR);
        double negroMax=0.0, blancoMin=255.0, negros=0.0, blancos=0.0;
        for (int fila=0; fila<6; ++fila)
        {
            for (int col=0; col<6; ++col)
            {
                int suma=0;
                for (int j=4; j<12; ++j)
                {
                    const unsigned char* linea=lectura.ptr<unsigned char>(16*fila+j)+16*col;
                    for (int k=4; k<12; ++k) suma+=linea[k];
                }
                const double luz=suma/64.0;
                if (Patron[fila][col])
                {
                    blancoMin=(std::min)(blancoMin,luz);
                    blancos+=luz;
                }
                else
                {
                    negroMax=(std::max)(negroMax,luz);
                    negros+=luz;
                }
            }
        }
        const double negro=negros/28.0;
        const double contraste=blancos/8.0-negro;
        return contraste>=35.0 && negroMax+4.0<blancoMin
            && negroMax<negro+0.55*contraste && blancoMin>negro+0.45*contraste;
    }

    static bool Estimar(const Poligono& p, double ancho, const Matriz& K, FAstraPostura& salida)
    {
        const std::vector<cv::Point3d> modelo={
            {-.5,.5,0.0},{.5,.5,0.0},{.5,-.5,0.0},{-.5,-.5,0.0}
        };
        const std::vector<cv::Point2d> observados(p.begin(),p.end());
        Vector giro, centro;
        if (!cv::solvePnP(modelo,observados,K,cv::noArray(),giro,centro,false,cv::SOLVEPNP_ITERATIVE))
            return false;
        if (!cv::checkRange(giro) || !cv::checkRange(centro) || centro[2]<=0.0) return false;
        Matriz R;
        cv::Rodrigues(giro,R);
        const Vector normal(R(0,2),R(1,2),R(2,2));
        if (!(normal.dot(centro)<-0.20*std::sqrt(centro.dot(centro)))) return false;

        double suma2=0.0;
        FAstraPostura medida;
        for (int i=0; i<4; ++i)
        {
            const Vector cam=R*Vector(modelo[i].x,modelo[i].y,0.0)+centro;
            if (!(cam[2]>0.0)) return false;
            const Vector q=K*cam;
            const double dx=q[0]/q[2]-observados[i].x, dy=q[1]/q[2]-observados[i].y;
            suma2+=dx*dx+dy*dy;
            medida.XY[2*i]=observados[i].x;
            medida.XY[2*i+1]=observados[i].y;
        }
        medida.Error=std::sqrt(suma2*0.25);
        if (!(medida.Error<=(std::min)(3.0,1.0+0.004*ancho))) return false;
        medida.Ancho=ancho;
        for (int fila=0; fila<3; ++fila)
        {
            medida.T[fila]=centro[fila];
            for (int col=0; col<3; ++col) medida.R[3*fila+col]=R(fila,col);
        }
        salida=medida;
        return true;
    }

    static bool Localizar(const unsigned char* pixeles, int w, int h, double f, FAstraPostura& salida)
    {
        // Mat no dispone de una vista const de memoria externa. Sólo se lee la entrada.
        const cv::Mat bgra(h,w,CV_8UC4,const_cast<unsigned char*>(pixeles));
        cv::Mat gris;
        cv::cvtColor(bgra,gris,cv::COLOR_BGRA2GRAY);
        const auto dic=cv::aruco::getPredefinedDictionary(Diccionario);
        auto parametros=cv::aruco::DetectorParameters::create();
        // Buscar candidatos a escala moderada evita procesar contornos de ruido.
        // La estimación final siempre usa los píxeles originales.
        const int dimension=(std::max)(w,h);
        const int factor=dimension>=4608 ? 8 : dimension>=2304 ? 4 : dimension>=1152 ? 2 : 1;
        cv::Mat busqueda;
        if (factor==1) cv::GaussianBlur(gris,busqueda,cv::Size(3,3),.85);
        else cv::resize(gris,busqueda,cv::Size((w+factor-1)/factor,(h+factor-1)/factor),0,0,cv::INTER_AREA);
        parametros->cornerRefinementMethod=cv::aruco::CORNER_REFINE_NONE;
        parametros->errorCorrectionRate=0.0;
        parametros->detectInvertedMarker=false;
        std::vector<Poligono> candidatos;
        std::vector<int> ids;
        cv::aruco::detectMarkers(busqueda,dic,candidatos,ids,parametros);
        Poligono* encontrado=nullptr;
        for (std::size_t i=0; i<ids.size(); ++i)
        {
            if (ids[i]!=Identificador) continue;
            if (encontrado!=nullptr) return false;
            encontrado=&candidatos[i];
        }
        if (!encontrado || encontrado->size()!=4) return false;
        const double sx=static_cast<double>(w)/busqueda.cols;
        const double sy=static_cast<double>(h)/busqueda.rows;
        for (auto& punto:*encontrado)
        {
            punto.x=static_cast<float>((punto.x+0.5)*sx-0.5);
            punto.y=static_cast<float>((punto.y+0.5)*sy-0.5);
        }
        const int radio=(std::max)(4,factor+2);
        cv::cornerSubPix(gris,*encontrado,cv::Size(radio,radio),cv::Size(-1,-1),
                         cv::TermCriteria(cv::TermCriteria::EPS|cv::TermCriteria::COUNT,24,0.02));
        double ancho=0.0;
        if (!Examinar(*encontrado,w,h,ancho) || ancho<0.08*f || !VerificarTinta(gris,*encontrado))
            return false;
        return Estimar(*encontrado,ancho,Intrinseca(w,h,f),salida);
    }


    // Los dos lienzos se construyen a partir de fórmulas. Sólo se conserva memoria estándar.
    using Pixel = cv::Vec4b;
    using Lienzo = std::vector<Pixel>;
    constexpr int MesaW=1024, MesaH=576, Textura=1152, Lado=624;

    static unsigned char Canal(double v) { return cv::saturate_cast<unsigned char>(v); }

    static double Grano(unsigned int& semilla)
    {
        semilla=1664525u*semilla+1013904223u;
        return static_cast<double>(semilla>>24)/128.0-1.0;
    }

    static Lienzo CrearMesa()
    {
        Lienzo fondo(MesaW*MesaH);
        unsigned int semilla=72801u;
        for (int y=0; y<MesaH; ++y)
        {
            const double v=static_cast<double>(y)/MesaH;
            const double veta=0.9*std::sin(0.19*y)+1.9*std::sin(0.039*y)+0.65*Grano(semilla);
            for (int x=0; x<MesaW; ++x)
            {
                const double u=static_cast<double>(x)/MesaW;
                const double luz=13.0-36.0*(u-.30)*(u-.30)-18.0*(v-.18)*(v-.18);
                const double nivel=luz+veta+1.5*Grano(semilla);
                fondo[y*MesaW+x]=Pixel(Canal(58.0+nivel),Canal(52.0+nivel),Canal(41.0+nivel),255);
            }
        }
        return fondo;
    }

    static Lienzo CrearLamina()
    {
        cv::Mat patron;
        cv::aruco::drawMarker(cv::aruco::getPredefinedDictionary(Diccionario),Identificador,Lado,patron,1);
        Lienzo papel(Textura*Textura);
        constexpr int margen=(Textura-Lado)/2;
        constexpr double centro=(Textura-1)*0.5;
        unsigned int semilla=49291u;
        for (int y=0; y<Textura; ++y)
        {
            for (int x=0; x<Textura; ++x)
            {
                const double u=x-centro, v=y-centro;
                Pixel& p=papel[y*Textura+x];
                if (std::abs(u)>480.0 || std::abs(v)>433.0)
                {
                    const double dx=(std::max)(0.0,std::abs(u-16.0)-480.0);
                    const double dy=(std::max)(0.0,std::abs(v-23.0)-433.0);
                    const double sombra=(std::max)(0.0,1.0-(dx*dx+dy*dy)/4096.0);
                    p=Pixel(12,10,8,Canal(142.0*sombra*sombra));
                    continue;
                }
                const double luz=-.012*u-.008*v+1.7*Grano(semilla);
                const bool tinta=x>=margen && x<margen+Lado && y>=margen && y<margen+Lado
                    && patron.at<unsigned char>(y-margen,x-margen)==0;
                if (tinta) p=Pixel(Canal(28.0+.5*luz),Canal(25.0+.5*luz),Canal(22.0+.5*luz),255);
                else if (u< -451.0 && u> -461.0 && v> -406.0 && v< -314.0)
                    p=Pixel(151,143,34,255);
                else p=Pixel(Canal(231.0+luz),Canal(239.0+luz),Canal(242.0+luz),255);
            }
        }
        cv::Mat auxiliar(Textura,Textura,CV_8UC4,papel.data());
        cv::GaussianBlur(auxiliar,auxiliar,cv::Size(7,7),0.90);
        return papel;
    }

    static Matriz Plano(int w, int h, double f, double t)
    {
        const double a=-.275+.060*std::sin(.31*t);
        const double b=.137*std::sin(.47*t+.75);
        const double c=.040*std::sin(.39*t-.2);
        const double ca=std::cos(a), sa=std::sin(a);
        const double cb=std::cos(b), sb=std::sin(b);
        const double cc=std::cos(c), sc=std::sin(c);
        const Matriz Rx(1,0,0, 0,ca,-sa, 0,sa,ca);
        const Matriz Ry(cb,0,sb, 0,1,0, -sb,0,cb);
        const Matriz Rz(cc,-sc,0, sc,cc,0, 0,0,1);
        // La textura crece hacia abajo. Sus ejes en el plano son X y -Y del marcador.
        Matriz plano=Rz*Ry*Rx;
        const double base=(std::min)({static_cast<double>(w),h*16.0/9.0,2.0*f});
        const double z=f/((.286+.003*std::sin(.37*t+.17))*base);
        plano(0,2)=.044*w*std::sin(.29*t)*z/f;
        plano(1,2)=(.015+.012*std::sin(.25*t-.3))*h*z/f;
        plano(2,2)=z;
        constexpr double medio=(Textura-1)*0.5;
        const Matriz aPlano(1.0/Lado,0,-medio/Lado, 0,1.0/Lado,-medio/Lado, 0,0,1);
        return Intrinseca(w,h,f)*plano*aPlano;
    }

    static void Dibujar(unsigned char* pixeles, int w, int h, double f, double t)
    {
        static const Lienzo mesa=CrearMesa();
        static const Lienzo hoja=CrearLamina();
        const cv::Mat fondo(MesaH,MesaW,CV_8UC4,const_cast<Pixel*>(mesa.data()));
        const cv::Mat impreso(Textura,Textura,CV_8UC4,const_cast<Pixel*>(hoja.data()));
        cv::Mat destino(h,w,CV_8UC4,pixeles);
        cv::resize(fondo,destino,destino.size(),0.0,0.0,cv::INTER_LINEAR);
        Matriz paso=Plano(w,h,f,t);
        int x0=w, y0=h, x1=0, y1=0;
        for (int i=0; i<4; ++i)
        {
            const Vector q=paso*Vector((i&1) ? Textura-1.0 : 0.0,(i&2) ? Textura-1.0 : 0.0,1.0);
            const int x=static_cast<int>(q[0]/q[2]), y=static_cast<int>(q[1]/q[2]);
            x0=(std::min)(x0,x-2); x1=(std::max)(x1,x+3);
            y0=(std::min)(y0,y-2); y1=(std::max)(y1,y+3);
        }
        x0=(std::max)(x0,0); y0=(std::max)(y0,0);
        x1=(std::min)(x1,w); y1=(std::min)(y1,h);
        if (x1<=x0 || y1<=y0) return;
        paso=Matriz(1,0,-x0, 0,1,-y0, 0,0,1)*paso;
        cv::Mat capa;
        cv::warpPerspective(impreso,capa,paso,cv::Size(x1-x0,y1-y0),cv::INTER_LINEAR);
        for (int y=0; y<capa.rows; ++y)
        {
            const Pixel* src=capa.ptr<Pixel>(y);
            Pixel* dst=destino.ptr<Pixel>(y0+y)+x0;
            for (int x=0; x<capa.cols; ++x)
            {
                const int opacidad=src[x][3];
                if (opacidad==255) dst[x]=src[x];
                else if (opacidad!=0)
                {
                    for (int k=0; k<3; ++k)
                        dst[x][k]=static_cast<unsigned char>((src[x][k]*opacidad+dst[x][k]*(255-opacidad)+127)/255);
                }
            }
        }
    }
}

bool AstraLocalizar(const unsigned char* BGRA, int W, int H, double focalPx, FAstraPostura& salida)
{
    salida=FAstraPostura{};
    if (!AstraMarcaCPU::Formato(BGRA,W,H,focalPx)) return false;
#if defined(_CPPUNWIND) || defined(__cpp_exceptions)
    try
    {
#endif
        return AstraMarcaCPU::Localizar(BGRA,W,H,focalPx,salida);
#if defined(_CPPUNWIND) || defined(__cpp_exceptions)
    }
    catch (const cv::Exception&)
    {
        return false;
    }
#endif
}

void AstraEnsayo(unsigned char* BGRA, int W, int H, double focalPx, double tiempo)
{
    if (!AstraMarcaCPU::Formato(BGRA,W,H,focalPx)) return;
    AstraMarcaCPU::Dibujar(BGRA,W,H,focalPx,std::isfinite(tiempo) ? tiempo : 0.0);
}
