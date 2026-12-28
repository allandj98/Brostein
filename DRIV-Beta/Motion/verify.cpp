// Validate all packed coordinates against the authored positional streams.
#include "../Source/DrivOslo/DrivMotion.h"
#include <cassert>
#include <vector>
#include <iostream>
#include <fstream>
using B=std::vector<std::uint8_t>;
B load(const std::string& name){
  std::ifstream f(name,std::ios::binary|std::ios::ate);assert(f.good());B b(f.tellg());f.seekg(0);f.read((char*)b.data(),b.size());return b;
}
int main(){
 auto bytes=load("Content/DrivData/rider.drv");FDrivMotion m;
 assert(m.Open(bytes.data(),bytes.size()));
 std::cout<<m.Verts<<" "<<m.Indices<<" "<<m.Frames<<" "<<m.Split<<"\n";
 assert(m.Indices==122874&&m.Frames==32&&m.Split==118650);
 float delta=0,normDelta=0;
 std::vector<FDrivMotion::FPoint> p(m.Verts);
 for(int mode=0;mode<=1;mode++){
  const auto raw=load(mode?"Forhandsvisning/export/stand.drv":"Forhandsvisning/export/rider.drv");
  assert(raw.size()==12u+3u*m.Indices+6u*m.Indices*m.Frames);
  for(unsigned k=0;k<m.Frames;k++){
    m.Evaluate(double(k)/m.Frames,0.,float(mode),0.f,[&](unsigned i,const auto& v){p[i]=v;});
    for(unsigned j=0;j<m.Indices;j++){
      const auto& v=p[m.Index(j)];
      std::int16_t xyz[3]; std::memcpy(xyz,raw.data()+12+3*m.Indices+6*(k*m.Indices+j),6);
      delta=std::max({delta,std::abs(v.X-.01f*xyz[0]),std::abs(v.Y-.01f*xyz[1]),std::abs(v.Z-.01f*xyz[2])});
      const float len2=v.NX*v.NX+v.NY*v.NY+v.NZ*v.NZ;
      assert(std::isfinite(len2));
      normDelta=std::max(normDelta,std::abs(1.f-len2));
    }
  }
 }
 std::cout<<"Max cm delta "<<delta<<", max squared normal error "<<normDelta<<"\n";
 assert(delta<.0001f&&normDelta<.00001f);
}
