#include "ExtendedStats.hpp"
#include <cassert>
int main(){assert(dv::quantile({1,2,3,4},.5)==2.5);auto b=dv::box({1,2,3,4,100});assert(b.high==4&&b.outliers.size()==1);auto f=dv::regression({1,2,3},{3,5,7});assert(f.slope==2&&f.intercept==1&&f.r2==1);assert(dv::spearman({1,2,3},{9,5,1})==-1);auto r=dv::ranks({2,2,4});assert(r[0]==1.5&&r[1]==1.5&&r[2]==3);bool bad=false;try{dv::regression({1,1},{2,3});}catch(const std::invalid_argument&){bad=true;}assert(bad);}
