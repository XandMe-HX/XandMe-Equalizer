#include "MonitorClock.h"
#include <cstdio>
#include <cmath>
int main(){
  for(int n:{441,480})for(double ppm:{-2000.,2000.}){
    xm::MonitorClock mc;double time=0;int arrivals=0,q=3,minQ=100,maxQ=0;
    for(int j=0;j<180000;++j){
      if(q<=0){std::printf("underrun %d %.0f at %d\n",n,ppm,j);return 1;}
      --q;time+=mc.length(n,unsigned(q))*(1+ppm/1000000.)/n;
      // jitter arrival phase up to 4 ms (not a true Windows device simulator).
      int next=int(std::floor(time+.4*sin(j*.21)));
      if(next>arrivals){q+=next-arrivals;arrivals=next;}
      if(j>300){minQ=std::min(minQ,q);maxQ=std::max(maxQ,q);}
    }
    std::printf("%d %.0f ppm: queue %d..%d\n",n,ppm,minQ,maxQ);
    if(minQ<1||maxQ>6)return 2;
  }
}
