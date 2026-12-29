#include "AstraCamaraLocal.h"
#include "Async/Async.h"
#include "Misc/ScopeLock.h"
#include "PreOpenCVHeaders.h"
#include "opencv2/videoio.hpp"
#include "opencv2/imgproc.hpp"
#include "PostOpenCVHeaders.h"

bool FAstraCamaraLocal::Iniciar(){
    if(Hilo.IsValid())return false;
    Parada.Store(false);
    Hilo=Async(EAsyncExecution::Thread,[this](){Procesar();});
    return Hilo.IsValid();
}
void FAstraCamaraLocal::Detener(){
    Parada.Store(true);
    if(Hilo.IsValid()){Hilo.Wait();Hilo=TFuture<void>();}
    FScopeLock lock(&Seguro);
    Ultima.Empty();Estado=0;
}
int32 FAstraCamaraLocal::Leer(TArray<FColor>& salida,int32& ancho,int32& alto){
    FScopeLock lock(&Seguro);
    if(Estado==1){
        Swap(Ultima,salida);ancho=W;alto=H;Estado=2;return 1;
    }
    return Estado;
}
void FAstraCamaraLocal::Procesar(){
    // Sin enumeración de fuentes. El índice 0 se pide sólo tras la pulsación
    // en el segundo paso de consentimiento. No hay rutas de vídeo o de red.
    try{
        cv::VideoCapture lector(0,cv::CAP_DSHOW);
        if(!Parada.Load()&&!lector.isOpened())lector.open(0,cv::CAP_MSMF);
        if(!Parada.Load()&&lector.isOpened()){
            lector.set(cv::CAP_PROP_FRAME_WIDTH,1280);
            lector.set(cv::CAP_PROP_FRAME_HEIGHT,720);
            cv::Mat cuadro,copia,adaptado;
            int fallos=0;
            while(!Parada.Load()){
                if(!lector.read(cuadro)||cuadro.empty()){
                    if(++fallos>8)break;
                    FPlatformProcess::Sleep(.04f);
                    continue;
                }
                if(Parada.Load())break;
                if(cuadro.cols<240||cuadro.rows<180||cuadro.depth()!=CV_8U)break;
                fallos=0;
                const double factor=FMath::Min(1.,FMath::Min(1280./cuadro.cols,960./cuadro.rows));
                if(factor<.999)cv::resize(cuadro,copia,cv::Size(),factor,factor,cv::INTER_AREA);
                else copia=cuadro;
                if(copia.channels()==3)cv::cvtColor(copia,adaptado,cv::COLOR_BGR2BGRA);
                else if(copia.channels()==1)cv::cvtColor(copia,adaptado,cv::COLOR_GRAY2BGRA);
                else if(copia.channels()==4)adaptado=copia;
                else break;
                if(!adaptado.isContinuous())adaptado=adaptado.clone();
                {
                    FScopeLock lock(&Seguro);
                    W=adaptado.cols;H=adaptado.rows;
                    Ultima.SetNumUninitialized(W*H);
                    FMemory::Memcpy(Ultima.GetData(),adaptado.data,W*H*4);
                    Estado=1;
                }
            }
            lector.release();
        }
    }catch(...){ /* La ventana sigue abierta para continuar en el ensayo. */ }
    FScopeLock lock(&Seguro);
    Estado=-1;
}
