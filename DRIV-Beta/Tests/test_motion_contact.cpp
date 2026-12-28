#include "../Source/DrivOslo/DrivMotion.h"
#include "../Source/DrivOslo/DrivCadence.h"
#include "../Source/DrivOslo/DrivShowcase.h"
#include <cassert>
#include <vector>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <array>
using Point=FDrivMotion::FPoint;
using B=std::vector<std::uint8_t>;
B load(const std::string& name){
  std::ifstream f(name,std::ios::binary|std::ios::ate);assert(f.good());B b(f.tellg());f.seekg(0);f.read((char*)b.data(),b.size());return b;
}
constexpr double tau=6.283185307179586;
struct Vec { double x=0,y=0,z=0; };
double d3(const Point& a,const Point& b){return std::sqrt((a.X-b.X)*(a.X-b.X)+(a.Y-b.Y)*(a.Y-b.Y)+(a.Z-b.Z)*(a.Z-b.Z));}
int main(){
 auto bytes=load("Content/DrivData/rider.drv");FDrivMotion m;
 assert(m.Open(bytes.data(),bytes.size()));
 assert(m.Indices==122874&&m.Frames==32&&m.Split==118650);
 std::vector<Point> p(m.Verts),base(m.Verts),prev(m.Verts);
 auto set=[&](double phase,double dist,float stand,float steer){
   m.Evaluate(phase,dist,stand,steer,[&](unsigned i,const auto& v){p[i]=v;});
 };
 set(0.,0.,0.f,0.f);base=p;
 auto center=[&](int offset,int n){ Vec q; for(int i=0;i<n;i++){const Point& pt=p[m.Index(i+offset)];q.x+=pt.X;q.y+=pt.Y;q.z+=pt.Z;} q.x/=n;q.y/=n;q.z/=n;return q;};
 auto point=[&](int idx)->const Point&{return p[m.Index(idx)];};
 double wheelLow=100,wheelHigh=-1,wheelErr=0,pedalMax=0,clearance=100,radiusErr=0,soleTrack=0,garment=0,phaseErr=0,norm=0;
 const int step=160;
 for(int f=0;f<5;f++){
   double stand=f*.25;
   for(int k=0;k<step;k++){
     const double phase=double(k)/step;
     const double distance=42.38+17.3*k/step;
     const double steer=.14*std::sin(tau*phase);
     set(phase,distance,float(stand),float(steer));
     for(unsigned w=0;w<2;w++){
       const unsigned start=w?m.Rear:0,end=w?m.Front:m.Rear;
       const double hub=w?51.4:-51.4;
       const double turn=w?steer:0;
       const double a=std::fmod(distance/.34,tau);
       double low=999;
       for(unsigned i=start;i<end;i++){
         low=std::min(low,double(p[i].Z));
         const double x=base[i].X-hub,y=base[i].Y,z=base[i].Z-34;
         const double tx=x*std::cos(a)+z*std::sin(a);
         const double tz=z*std::cos(a)-x*std::sin(a);
         wheelErr=std::max({wheelErr,std::abs(p[i].X-(hub+tx*std::cos(turn)-y*std::sin(turn))),
                             std::abs(p[i].Y-(tx*std::sin(turn)+y*std::cos(turn))),std::abs(p[i].Z-(34+tz))});
       }
       wheelLow=std::min(low,wheelLow);wheelHigh=std::max(low,wheelHigh);
     }
     for(int side=0;side<2;side++){
       // The first bead of each shoe is centered on the cleat spindle.
       const int begin=86898+3240*side;
       const auto shoe=center(begin,10*6*6);
       // Chainrings 52 and 42 longitudinal steps, 4 radial steps. Then
       // four 6-sided spokes followed by a 12-sided three-segment arm.
       const int pinOffset=51798+6*((52+42)*4+4*6+3*12)+426*side;
       const auto pin=center(pinOffset,7*6);
       const double s=side?1.:-1.;
       pedalMax=std::max(pedalMax,std::hypot(shoe.x-pin.x,shoe.z-pin.z));
       radiusErr=std::max(radiusErr,std::abs(std::hypot(shoe.x+10.5,shoe.z-27.2)-17.3));
       soleTrack=std::max({soleTrack,std::abs(shoe.x-(-10.5+17.3*s*std::sin(tau*phase))),
                                      std::abs(shoe.y-11.3*s),std::abs(shoe.z-(27.2+17.3*s*std::cos(tau*phase)))});
       for(int j=begin;j<begin+3240;j++)clearance=std::min(clearance,double(point(j).Z));
     }
     for(int r=0;r<22;r++){
       int a=m.Split+r*32*6,b=a+31*6;
       garment=std::max({garment,d3(point(a),point(b+1)),d3(point(a+2),point(b+4))});
     }
     for(const auto& v:p){
       const double n=std::abs(1.-v.NX*v.NX-v.NY*v.NY-v.NZ*v.NZ);
       assert(std::isfinite(n+v.X+v.Y+v.Z));
       norm=std::max(norm,n);
     }
     if(!k){prev=p;set(phase+1,distance,float(stand),float(steer));for(unsigned i=0;i<m.Verts;i++)phaseErr=std::max(phaseErr,d3(p[i],prev[i]));}
   }
 }
 std::cout<<"800 poses: wheel z "<<wheelLow<<":"<<wheelHigh<<" rolling error "<<wheelErr<<" shoe-pin "<<pedalMax<<" radius "<<radiusErr<<" sole "<<soleTrack<<" shoe clearance "<<clearance<<" jersey seam "<<garment<<" phase "<<phaseErr<<" cm norm "<<norm<<std::endl;
 for(double rpm: {24.,56.,60.,72.,84.,90.,97.,112.,130.}){
   int level=0;
   double maxDuration=0.;
   for(int k=0;k<1000;k++){
     FDrivCadence c;c.Rpm=rpm;
     double p=k/1000.;
     for(int i=0;i<90;i++){
       double q=c.AdvanceBy(1./60.,0.,10.,p);
       double delta=q-p;if(delta<-.5)delta+=1;
       assert(delta>=-1e-10&&delta<=rpm/3600.+1e-10);p=q;
     }
     if(std::abs(p-.25)<1.e-8||std::abs(p-.75)<1.e-8)level++;
     maxDuration=std::max(maxDuration,c.Duration);
   }
   std::cout<<rpm<<"rpm:"<<level<<"/1000 level, max "<<maxDuration<<"s\n";
 }
 for(auto fps:{24,30,60,120,144}){
   FDrivCadence c;
   DrivShowcase::Timeline run;
   int clip=0;double p=0.;
   for(int i=0;i<21*fps;i++)
     run.Advance(1./fps,[&](const DrivShowcase::Shot& shot){clip++;c={};c.Rpm=shot.Rpm;p=.615;},[&](double dt,double cadence,double watts){(void)watts;p=c.AdvanceBy(dt,cadence,13.,p);});
   std::cout<<"Showcase "<<fps<<" fps, clip "<<clip<<", phase "<<p<<", rpm "<<c.Rpm<<"\n";
   assert(clip==5&&std::abs(p-.75)<1e-8&&c.Rpm==0.);
 }
 assert(wheelLow>=-.01&&wheelHigh<.06&&wheelErr<.001&&pedalMax<.01&&radiusErr<.01&&soleTrack<.01&&clearance>7&&garment<.01&&phaseErr<.001&&norm<.0001);
}
