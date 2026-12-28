#include "../Source/DrivOslo/DrivCadence.h"
#include <cassert>
#include <iostream>
int main(){
 int checks=0;
 for(int hz : {24,30,60,90,144}){
  for(int rpm : {40,55,75,90,120})for(int j=0;j<120;j++){
   FDrivCadence drive;
   drive.Rpm=rpm;
   double phase=j/120.;
   for(int n=0;n<2*hz;n++){
    const double old=phase, speed=drive.Rpm;
    phase=drive.AdvanceBy(1./hz,0.,7.,phase);
    assert(drive.Rpm<=speed && drive.Rpm>=0.);
    double step=phase-old;
    if(step<-.5)step+=1.;
    assert(step>=-1.e-9 && step<=speed/60./hz+1.e-9);
   }
   assert(drive.Rpm==0.); if(rpm>=55)assert(std::abs(phase-.25)<1.e-8 || std::abs(phase-.75)<1.e-8);
   const double hold=phase;
   phase=drive.AdvanceBy(.25,0.,9.,phase);
   assert(phase==hold);
   for(int n=0;n<hz;n++)phase=drive.AdvanceBy(1./hz,rpm,8.,phase);
   assert(std::abs(drive.Rpm-rpm)<.001);
   ++checks;
  }
 }
 std::cout<<checks<<" coast and resume tests passed\n";
}
