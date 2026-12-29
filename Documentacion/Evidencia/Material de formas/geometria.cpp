/* Distancia euclídea a una superficie triangular y recuento por rayos.
   C++17, doble precisión, una sola hebra, sin modificar la malla de entrada. */
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <utility>
#include <vector>

#ifdef _WIN32
#define EXPORT extern "C" __declspec(dllexport)
#else
#define EXPORT extern "C" __attribute__((visibility("default")))
#endif

namespace {
using V = std::array<double,3>;
using std::size_t;
constexpr double inf=std::numeric_limits<double>::infinity();
V load3(const double* p){return {p[0],p[1],p[2]};}
V operator-(const V& x,const V& y){return {x[0]-y[0],x[1]-y[1],x[2]-y[2]};}
V operator*(const V& x,double y){return {x[0]*y,x[1]*y,x[2]*y};}
double dot(const V& x,const V& y){return x[0]*y[0]+x[1]*y[1]+x[2]*y[2];}
V cross(const V& x,const V& y){
    return {x[1]*y[2]-x[2]*y[1],x[2]*y[0]-x[0]*y[2],x[0]*y[1]-x[1]*y[0]};
}
double sq(const V& v){return dot(v,v);}

struct Box{
    V lo{inf,inf,inf},hi{-inf,-inf,-inf};
    void add(const V& v){
        for(int k=0;k<3;++k){
            lo[k]=std::min(lo[k],v[k]); hi[k]=std::max(hi[k],v[k]);
        }
    }
    double distance2(const V& p) const{
        double d2=0;
        for(int k=0;k<3;++k){
            const double d=std::max(0.0,std::max(lo[k]-p[k],p[k]-hi[k]));
            d2+=d*d;
        }
        return d2;
    }
};

struct Triangle{
    V p[3],edge[3],inward[3],normal;
    double inv[3],invnormal;
    explicit Triangle(const double* data){
        for(int k=0;k<3;++k)p[k]=load3(data+3*k);
        normal=cross(p[1]-p[0],p[2]-p[0]);
        const double nn=sq(normal);
        invnormal=nn>0.0?1.0/nn:0.0;
        for(int k=0;k<3;++k){
            edge[k]=p[(k+1)%3]-p[k];
            const double q=sq(edge[k]);
            inv[k]=q>0.0?1.0/q:0.0;
            inward[k]=cross(normal,edge[k]);
        }
    }
    double distance2(const V& v) const{
        const V u[3]={v-p[0],v-p[1],v-p[2]};
        if(invnormal>0 && dot(inward[0],u[0])>=0 &&
           dot(inward[1],u[1])>=0 && dot(inward[2],u[2])>=0){
            const double h=dot(u[0],normal);
            return h*h*invnormal;
        }
        double best=inf;
        for(int k=0;k<3;++k){
            const double t=std::clamp(dot(edge[k],u[k])*inv[k],0.0,1.0);
            best=std::min(best,sq(u[k]-edge[k]*t));
        }
        return best;
    }
};

struct Node{
    Box box;
    int a=0,b=0,l=-1,r=-1;
};
struct Tree{
    std::vector<Node> nodes;
    std::vector<Triangle> tri;
    std::vector<V> centers;
    std::vector<int> order;
    int build(const double* src,int a,int b){
        const int id=static_cast<int>(nodes.size());
        nodes.emplace_back();
        Box cb;
        for(int i=a;i<b;++i){
            const int t=order[i];
            cb.add(centers[t]);
            for(int j=0;j<3;++j)nodes[id].box.add(load3(src+9*t+3*j));
        }
        if(b-a<=6){
            nodes[id].a=a; nodes[id].b=b;
            for(int i=a;i<b;++i)tri.emplace_back(src+9*order[i]);
            return id;
        }
        const V d=cb.hi-cb.lo;
        const int axis=static_cast<int>(std::max_element(d.begin(),d.end())-d.begin());
        const int split=a+(b-a)/2;
        std::nth_element(order.begin()+a,order.begin()+split,order.begin()+b,[&](int m,int n){
            const double x=centers[m][axis],y=centers[n][axis];
            return x==y?m<n:x<y;
        });
        const int l=build(src,a,split),r=build(src,split,b);
        nodes[id].l=l; nodes[id].r=r;
        return id;
    }
    Tree(const double* data,int n):centers(n),order(n){
        tri.reserve(n); nodes.reserve(n);
        std::iota(order.begin(),order.end(),0);
        for(int i=0;i<n;++i)for(int j=0;j<3;++j)
            centers[i][j]=(data[9*i+j]+data[9*i+3+j]+data[9*i+6+j])/3.;
        build(data,0,n);
    }
    double nearest(const V& p,int ix,double best) const{
        const Node& e=nodes[ix];
        if(e.l<0){
            for(int k=e.a;k<e.b;++k)best=std::min(best,tri[k].distance2(p));
            return best;
        }
        int x=e.l,y=e.r;
        double dx=nodes[x].box.distance2(p),dy=nodes[y].box.distance2(p);
        if(dx>dy){std::swap(dx,dy);std::swap(x,y);}
        if(dx<best)best=nearest(p,x,best);
        if(dy<best)best=nearest(p,y,best);
        return best;
    }
};
double edge_function(const V& a,const V& b,double x,double y){
    return (b[0]-a[0])*(y-a[1])-(b[1]-a[1])*(x-a[0]);
}
bool contains_edge(double h,const V& a,const V& b){
    // Convención semiabierta. Dos triángulos contiguos no cuentan la misma arista dos veces.
    if(h!=0.0)return h>0.0;
    return b[1]>a[1] || (b[1]==a[1] && b[0]<a[0]);
}
}

EXPORT int distances(int nf,const double* faces,int np,const double* pts,double* out){
    if(nf<1 || np<1 || !faces || !pts || !out)return -1;
    try{
        const Tree bvh(faces,nf);
        for(int j=0;j<np;++j)out[j]=std::sqrt(bvh.nearest(load3(pts+3*j),0,inf));
    }catch(...){return -2;}
    return 0;
}

EXPORT int raster(int nf,const double* faces,int ni,int nj,int nk,
                  double dx,double dy,std::uint8_t* grid){
    if(nf<1 || !faces || ni<1 || nj<1 || nk<1 || !grid)return -1;
    try{
        const size_t cols=static_cast<size_t>(ni)*nj;
        std::vector<std::int16_t> events(cols*nk,0);
        for(int q=0;q<nf;++q){
            V a=load3(faces+9*q),b=load3(faces+9*q+3),c=load3(faces+9*q+6);
            double total=edge_function(a,b,c[0],c[1]);
            if(total==0.0)continue;
            const int delta=total>0.0?-1:1;
            if(total<0.0){std::swap(b,c);total=-total;}
            const int ia=static_cast<int>(std::ceil(std::min({a[0],b[0],c[0]})-dx));
            const int ib=static_cast<int>(std::floor(std::max({a[0],b[0],c[0]})-dx));
            const int ja=static_cast<int>(std::ceil(std::min({a[1],b[1],c[1]})-dy));
            const int jb=static_cast<int>(std::floor(std::max({a[1],b[1],c[1]})-dy));
            if(ia<0 || ib>=ni || ja<0 || jb>=nj)return -3;
            for(int i=ia;i<=ib;++i)for(int j=ja;j<=jb;++j){
                const double x=i+dx,y=j+dy;
                const double w0=edge_function(b,c,x,y);
                if(!contains_edge(w0,b,c))continue;
                const double w1=edge_function(c,a,x,y);
                if(!contains_edge(w1,c,a))continue;
                const double w2=edge_function(a,b,x,y);
                if(!contains_edge(w2,a,b))continue;
                const double z=(w0*a[2]+w1*b[2]+w2*c[2])/total;
                const int k=static_cast<int>(std::ceil(z));
                if(k<0 || k>=nk)return -4;
                events[(static_cast<size_t>(i)*nj+j)*nk+k]+=static_cast<std::int16_t>(delta);
            }
        }
        for(size_t c=0;c<cols;++c){
            int value=0;
            for(int k=0;k<nk;++k){
                const size_t t=c*nk+k;
                value+=events[t];
                if(value<0 || value>1)return -5;
                grid[t]=static_cast<std::uint8_t>(value);
            }
            if(value!=0)return -6;
        }
    }catch(...){return -2;}
    return 0;
}
