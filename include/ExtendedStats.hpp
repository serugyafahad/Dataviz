#pragma once
#include <vector>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <numeric>
namespace dv {
inline void validate(const std::vector<double>& v) {
 if(v.empty() || !std::all_of(v.begin(),v.end(),[](double x){return std::isfinite(x);})) throw std::invalid_argument("Finite nonempty data required");
}
inline double quantile(std::vector<double> v,double p) {
 validate(v); if(!std::isfinite(p)||p<0||p>1) throw std::invalid_argument("Invalid quantile");
 std::sort(v.begin(),v.end()); double k=p*(v.size()-1); auto i=static_cast<size_t>(k);
 return v[i]+(v[std::min(i+1,v.size()-1)]-v[i])*(k-i);
}
struct Box {double low,q1,median,q3,high; std::vector<double> outliers;};
inline Box box(std::vector<double> v) {
 validate(v); std::sort(v.begin(),v.end()); double a=quantile(v,.25), b=quantile(v,.75), d=1.5*(b-a);
 Box z{*std::lower_bound(v.begin(),v.end(),a-d),a,quantile(v,.5),b,*std::prev(std::upper_bound(v.begin(),v.end(),b+d)),{}};
 for(double x:v) if(x<z.low||x>z.high) z.outliers.push_back(x); return z;
}
struct Fit {double slope,intercept,r,r2;};
inline Fit regression(const std::vector<double>& x,const std::vector<double>& y) {
 validate(x);validate(y);if(x.size()!=y.size()||x.size()<2) throw std::invalid_argument("Paired observations required");
 long double a=0,b=0; for(size_t i=0;i<x.size();++i){a+=x[i];b+=y[i];} a/=x.size();b/=y.size();
 long double xx=0,yy=0,xy=0; for(size_t i=0;i<x.size();++i){auto u=x[i]-a,v=y[i]-b;xx+=u*u;yy+=v*v;xy+=u*v;}
 if(xx==0||yy==0) throw std::invalid_argument("Constant variable");
 double m=xy/xx,r=xy/std::sqrt(xx*yy);return {m,double(b-m*a),r,r*r};
}
inline std::vector<double> ranks(const std::vector<double>& v) {
 validate(v);std::vector<size_t> idx(v.size());std::iota(idx.begin(),idx.end(),0);std::sort(idx.begin(),idx.end(),[&](size_t a,size_t b){return v[a]<v[b];});
 std::vector<double> out(v.size());for(size_t i=0;i<idx.size();){size_t j=i+1;while(j<idx.size()&&v[idx[j]]==v[idx[i]])++j;for(size_t k=i;k<j;++k)out[idx[k]]=(i+j+1)/2.0;i=j;}return out;
}
inline double spearman(const std::vector<double>& x,const std::vector<double>& y){return regression(ranks(x),ranks(y)).r;}
}
