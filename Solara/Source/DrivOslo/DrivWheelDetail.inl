// The common front and rear rotating groups. Each side of the brake has
// its own brushed track and face normal. Leave the cooling windows empty.
const bool Knob=Model==1;
const double RotorRadius=Knob ? 8. : 7.4;
for(double FaceSign:{-1.,1.})
{
    const int32 FirstTrack=P.Num();
    constexpr int32 Segments=72;
    for(int32 Arc=0;Arc<Segments;++Arc)
    {
        const double Angle=FaceSign*6.283185307179586*Arc/Segments;
        const FVector Radial(std::cos(Angle),0.,std::sin(Angle));
        const FVector CentrePoint=Brake+Y*(FaceSign*.083);
        const FColor Alloy=Arc%12<2 ? FColor(152,157,160,192):FColor(185,190,194,192);
        const double Rim=RotorRadius-(Arc%6==1?.085:0.);
        Vertex(CentrePoint+Radial*5.70,Y*FaceSign,Brushed);
        Vertex(CentrePoint+Radial*6.12,Y*FaceSign,Alloy);
        Vertex(CentrePoint+Radial*(Rim-.47),Y*FaceSign,Alloy);
        Vertex(CentrePoint+Radial*Rim,Y*FaceSign,Brushed);
    }
    for(int32 Arc=0;Arc<Segments;++Arc)
    for(int32 Band=0;Band<3;++Band)
    {
        if(Band==1 && Arc%6==3)continue;
        const int32 A=FirstTrack+4*Arc+Band,B=FirstTrack+4*((Arc+1)%Segments)+Band;
        Tri(A,B,B+1);Tri(A,B+1,A+1);
    }
}
// Alternating shoulder chevrons on the gravel tyre. These follow its
// steered rolling basis. Their outer radius never exceeds the tread crown.
if(Knob)for(int32 K=0;K<72;++K)for(double Side:{-1.,1.})
{
    const double Angle=6.283185307179586*(K+.19*Side)/72.;
    const FVector R(std::cos(Angle),0.,std::sin(Angle)),T(-R.Z,0.,R.X);
    const FVector Base=Hub+Y*(1.226*Side)+R*33.694;
    const FVector Out=(R+Y*(Side*.45)).GetSafeNormal();
    const FVector Across=(Y*Side-R*.45+T*.44).GetSafeNormal();
    const int32 StartKnob=P.Num();
    for(int32 Edge=0;Edge<2;++Edge)for(int32 End=0;End<2;++End){
        const FVector CentreLine=Base+Across*(End?.41:-.41)+T*(Edge?.52:-.52);
        Vertex(CentreLine,Out,FColor(50,51,50));
        Vertex(CentreLine-R*.31,Out,FColor(28,29,32));
    }
    auto Plate=[&](int32 A,int32 B,int32 C,int32 E) {
        if(Side>0.)std::swap(B,E);
        Tri(StartKnob+A,StartKnob+B,StartKnob+C);
        Tri(StartKnob+C,StartKnob+E,StartKnob+A);
    };
    Plate(0,4,6,2);Plate(0,2,3,1);Plate(0,1,5,4);
    Plate(4,5,7,6);Plate(2,6,7,3);
}
// Valve stems are visible from the side during a slow roll. Preserve the
// wheel test's symmetric vertex counts even on the solid rear disc.
const double Seat=31.5-(J ? Profiles[Model].FrontDepth : Profiles[Model].RearDepth);
const FVector Valve=FVector(.6,0.,.8);
const FVector ValveBase=Hub+Valve*(Seat+.19);
Link(ValveBase,ValveBase-Valve*2.11,.24,.205,Brushed);
Link(ValveBase-Valve*2.09,ValveBase-Valve*2.51,.254,.242,Graphite);
