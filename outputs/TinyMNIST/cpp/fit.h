// Apple Accelerate supplies matrix products and the positive-definite solver.
#define ACCELERATE_NEW_LAPACK
#include <Accelerate/Accelerate.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <vector>
#include <stdexcept>
#include <type_traits>
using namespace std;
using Mat=vector<float>;
using Gram=vector<double>;
using Labels=vector<unsigned char>;
constexpr int D=128,K=10,N=93*93*93;
void require(bool ok,const char*why){if(!ok)throw runtime_error(why);}

Mat product(const Mat& x,const Mat& w,int rows,int cols=K){
    Mat y(rows*cols);
    cblas_sgemm(CblasRowMajor,CblasNoTrans,CblasNoTrans,rows,cols,D,1,x.data(),D,w.data(),cols,0,y.data(),cols);
    return y;
}
Mat transposeProduct(const Mat& x,const Mat& y,int rows,int cols){
    Mat z(D*cols);
    cblas_sgemm(CblasRowMajor,CblasTrans,CblasNoTrans,D,cols,rows,1,x.data(),D,y.data(),cols,0,z.data(),cols);
    return z;
}
Gram inverse(const Gram& c,double reg){
    Gram a=c,b(D*D);
    for(int i=0;i<D;i++){a[i*D+i]+=reg;b[i*D+i]=1;}
    int n=D,info=0;
    char u='U';
    dposv_(&u,&n,&n,a.data(),&n,b.data(),&n,&info);
    require(info==0,"covariance solve failed");
    return b;
}
struct Fit {Mat weights;Gram covariance;};
Fit fit(const Mat& x,const Labels& y,bool extra,bool full,const Mat& objective={}){
    int n=y.size(),count=n*K;
    Mat c=transposeProduct(x,x,n,D);
    Gram inv=inverse(Gram(c.begin(),c.end()),extra?75:30);
    Mat pre(inv.begin(),inv.end()),w(D*K),prev=w,u=w;
    // Apply the inverse in feature coordinates. This is the original whitened
    // gradient update with the two whitening factors multiplied together.
    for(int it=0;it<(extra||full?130:85);it++){
        for(int k=0;k<D*K;k++)u[k]=w[k]+(w[k]-prev[k])*(float(it)/(it+3));
        Mat p=product(x,u,n);
        for(int i=0;i<n;i++){
            float *r=p.data()+i*K,m=*max_element(r,r+K);
            for(int j=0;j<K;j++)r[j]-=m;
        }
        vvexpf(p.data(),p.data(),&count);
        for(int i=0;i<n;i++){
            float *r=p.data()+i*K,s=accumulate(r,r+K,0.f);
            for(int j=0;j<K;j++)r[j]/=s;
            float weight=objective.empty()?1.f:objective[int(r[y[i]]*65536)];
            r[y[i]]-=1;
            if(!objective.empty())for(int j=0;j<K;j++)r[j]*=weight;
        }
        auto grad=product(pre,transposeProduct(x,p,n,K),D);
        prev.swap(w);
        for(int k=0;k<D*K;k++)w[k]=u[k]*.99985f-5.5f*grad[k];
    }
    auto z=product(x,w,n);
    Mat weighted(x.size()),importance(n);
    double total=0;
    for(int i=0;i<n;i++){
        float *r=z.data()+i*K;
        sort(r,r+K);
        total+=importance[i]=expf(-.45f*(r[9]-r[8]));
    }
    for(int i=0;i<n;i++){
        float factor=importance[i]*n/total;
        for(int j=0;j<D;j++)weighted[i*D+j]=factor*x[i*D+j];
    }
    auto cov=transposeProduct(x,weighted,n,D);
    Gram C(cov.begin(),cov.end());
    for(double& a:C)a/=extra?5:2;
    return {std::move(w),std::move(C)};
}
struct Model {Mat w;string seeds;};
template<class Update=std::nullptr_t>
Model quantize(const Fit& fit,const Mat& book,const Mat& norms,double reg,double scale,Update update=nullptr){
    const auto& C=fit.covariance;
    Gram b=inverse(C,reg);
    Mat w=fit.weights;
    // (C + reg I)^-1 C = I - reg (C + reg I)^-1
    for(int i=0;i<D;i++)for(int j=0;j<K;j++){
        double sum=0;
        for(int k=0;k<D;k++)sum+=b[i*D+k]*fit.weights[k*K+j];
        w[i*K+j]-=reg*sum;
    }
    double mean=accumulate(w.begin(),w.end(),0.)/w.size(),ss=0;
    for(float a:w)ss+=(a-mean)*(a-mean);
    double temperature=scale*sqrt(ss/w.size());
    for(float& a:w)a/=temperature;
    array<int,D> order;
    iota(order.begin(),order.end(),0);
    sort(order.begin(),order.end(),[&](int a,int b){return C[a*D+a]>C[b*D+b];});
    string alphabet,seeds(D*3,' ');
    for(int i=32;i<=126;i++)if(i!=34&&i!=92)alphabet+=char(i);
    Mat dist(N);
    [[maybe_unused]] int remaining=D;
    for(int h:order){
        dist=norms;
        cblas_sgemv(CblasRowMajor,CblasNoTrans,N,K,-2,book.data(),K,&w[h*K],1,1,dist.data(),1);
        float minval;vDSP_Length id;
        vDSP_minvi(dist.data(),1,&minval,&id,N);
        for(int j=0;j<3;j++)seeds[3*(D-1-h)+j]=alphabet[id/(j==0?8649:j==1?93:1)%93];
        float delta[K];
        for(int j=0;j<K;j++)delta[j]=book[id*K+j]-w[h*K+j];
        // Update the remaining targets before eliminating this feature.
        for(int i=0;i<D;i++)if(i!=h){
            double ratio=b[i*D+h]/b[h*D+h];
            for(int j=0;j<K;j++)w[i*K+j]+=ratio*delta[j];
            for(int j=0;j<D;j++)b[i*D+j]-=ratio*b[h*D+j];
            b[i*D+h]=0;
        }
        fill_n(&b[h*D],D,0.);
        copy_n(&book[id*K],K,&w[h*K]);
        if constexpr(!is_same_v<Update,std::nullptr_t>)
            if(--remaining)update(w,b,remaining,temperature);
    }
    return {std::move(w),std::move(seeds)};
}
struct Score {int errors;double loss;};
Score score(const Mat& x,const Labels& y,const Mat& w){
    auto z=product(x,w,y.size());
    Score result{};
    for(size_t i=0;i<y.size();i++){
        float *r=&z[i*K],*best=max_element(r,r+K);
        result.errors+=best-r!=y[i];
        double sum=0;
        for(int j=0;j<K;j++)sum+=expf(90*(r[j]-*best));
        result.loss+=log(sum)+90*(*best-r[y[i]]);
    }
    return result;
}
