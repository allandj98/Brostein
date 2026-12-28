#include "../Source/DrivOslo/DrivPath.h"
#include <algorithm>
#include <vector>
#include <cassert>
#include <iostream>
#include <fstream>
struct Pos{
    double x,y,z;
    Pos operator+(Pos b) const {return {x+b.x,y+b.y,z+b.z};}
    Pos operator-(Pos b) const {return {x-b.x,y-b.y,z-b.z};}
    Pos operator*(double t) const {return {x*t,y*t,z*t};}
    double dist() const {return std::sqrt(x*x+y*y+z*z);}
    double len2d() const {return std::hypot(x,y);}
};
int main(){
 std::ifstream csv("Content/DrivData/tryvann.csv");
 double x,y,z;char c;
 std::vector<Pos> path;
 while(csv>>x>>c>>y>>c>>z)path.push_back({x,y,z});
 assert(path.size()==2796);
 double maxSlopeChange=0., maxY=0., maxHeight=0., maxLost=0.;
 for(double side:{-1.,1.}){
  std::vector<Pos> lane;
  for(int i=0;i<int(path.size());i++){
   const Pos a=path[std::min(i+1,2795)]-path[std::max(0,i-1)];
   lane.push_back(path[i]+Pos{-a.y,a.x,0.}*(side*1.52/a.len2d()));
  }
  const auto road=[&](double s){
   const int k=std::clamp(int(std::floor(.5*s)),0,2794);
   return lane[k]+(lane[k+1]-lane[k])*(.5*s-k);
  };
  const auto trace=[&](double s){return DrivPath::Smooth(road,s);};
  for(int i=0;i<=55900;i++){
   const double s=i*.1;
   const Pos mid=trace(s);
   const Pos offset=mid-road(s);
   maxY=std::max(maxY,offset.len2d());
   maxHeight=std::max(maxHeight,std::abs(offset.z));
   if(i%20==0){
    assert(offset.dist()<1.e-8);
    const double h=.0001;
    const Pos velocityJump=(trace(s+h)-mid)-(mid-trace(s-h));
    maxSlopeChange=std::max(maxSlopeChange,velocityJump.dist()/h);
   }
   const double half=.514/std::clamp((road(s+1.)-road(s-1.)).dist()*.5,.70,1.30);
   const double floor=.5*(road(s-half).z+road(s+half).z);
   maxLost=std::max(maxLost,std::abs(floor-mid.z));
  }
 }
 std::cout<<"111802 stations. Max speed discontinuity "<<maxSlopeChange<<", lateral correction "<<maxY<<" m, vertical correction "<<maxHeight<<" m, wheel correction "<<maxLost<<" m\n";
 assert(maxSlopeChange<.0001 && maxY<.10 && maxHeight<.015 && maxLost<.015);
}
