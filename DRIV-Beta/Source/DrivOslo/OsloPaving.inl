// Same aggregate, resurfacing bands and two wheel tracks as the Tryvann
// climb. Keep positions in road space so the grain bends with the route.
// Both directions of the ring use their own crown and track coordinates.
static void OsloPave(Batch& B,V Location,V Forward,V Right,double Station,double D,
                     double Width,double TileBase,bool Red=false,bool Kerb=false)
{
    const double A=std::abs(D);
    const double Warm=.49+.29*std::sin(.164*Station+D*.64)+.22*std::cos(.054*Station-D*.92);
    const double Patch=.5+.30*std::sin(.073*Station+D*.38)+.20*std::cos(.019*Station-D*.16);
    const double Drift=.085*std::sin(.171*Station+D)+.055*std::cos(.056*Station);
    const double Gap=Red?std::abs(D-1.52-Drift):std::abs(std::abs(A-.493*Width-Drift)-.75);
    const double Wear=(1.-FMath::SmoothStep(0.,.48,Gap))*(.65+.35*Warm);
    const double Edge=FMath::SmoothStep(-.53,.33,A-Width+.10*std::sin(.73*Station+D));
    const double Overlay=FMath::SmoothStep(.70,.81,std::sin(.034*Station+.09*D)+.26*std::cos(.129*Station-.25*D));
    const double Tone=(1.+.024*std::sin(.86*Station+4.39*D))*(1.-.151*Wear);
    const double Blend=FMath::Clamp(.52*Patch+.31*Warm-.28*Overlay,0.,1.);
    const double Dust=(Kerb?.29:.88)*Edge;
    auto Channel=[&](double Lo,double Hi,double Grit){
        return uint8(FMath::Clamp(Tone*FMath::Lerp(FMath::Lerp(Lo,Hi,Blend),Grit,Dust),0.,255.));
    };
    const Tint Colour=Red ? Tint(Channel(131.,197.,142.),Channel(48.,93.,119.),Channel(40.,74.,93.)) :
                            Tint(Channel(47.,103.,147.),Channel(53.,103.,132.),Channel(65.,104.,106.));
    const V N=V::CrossProduct(Forward,Right-Z*(A<3.35?.056*D/(3.35*3.35):0.)).GetSafeNormal();
    // Both sides of a chunk seam get the same displacement before UV wrapping.
    const double LongWave=.127*std::sin(Station*.167+D*.33)+.052*std::cos(Station*.037);
    B.Vertex(Location,N,Colour,FVector2D(Station/5.12-TileBase+LongWave,D/5.12+.14*std::cos(.1201*Station-.17*D)));
    B.Param.Emplace(1.,-.017-.040*Patch+.142*Wear-.069*Edge);
    B.T.Emplace(Forward,false);
}

// White bicycle and paired chevrons painted on the slope, facing the
// appropriate direction. The Kongsveien ascent and descent share one mesh.
static void OsloCycleMark(Batch& B,V Mid,V Forward,V Right)
{
    const Tint Ink=Col(0xece9d9);
    auto Stroke=[&](double X,double Y,double U,double W,double Pen=.065){
        const V P=Mid+Forward*X+Right*Y,Q=Mid+Forward*U+Right*W;
        const V R=V::CrossProduct(Z,Q-P).GetSafeNormal()*(.5*Pen);
        B.Quad(P-R,Q-R,Q+R,P+R,Ink);
    };
    for(double C:{-.33,.33})for(int I=0;I<16;++I){
        const double A=I*UE_TWO_PI/16.,T=(I+1)*UE_TWO_PI/16.;
        Stroke(-.21+.30*std::cos(A),C+.17*std::sin(A),-.21+.30*std::cos(T),C+.17*std::sin(T),.051);
    }
    Stroke(-.21,-.33,-.21,0.);Stroke(-.21,0.,.24,-.13);Stroke(.24,-.13,-.21,-.33);
    Stroke(.24,-.13,.26,.21);Stroke(-.21,.33,.43,.18);Stroke(.43,.18,.43,.31);
    Stroke(.24,-.13,.39,-.17);Stroke(.39,-.25,.39,-.10);
    for(double Height:{.96,1.33}){
        Stroke(Height-.22,-.5,Height,0.,.098);Stroke(Height,0.,Height-.22,.5,.098);
    }
}

// A detail pass shared by every road strip. The point sampler interpolates
// the actual two-metre cross sections, including bends, camber and grade.
// Indexed rings and two vertices per seal knot keep the network affordable.
template<class Sample>
static void OsloStreetFinish(Batch& B,int Index,int Flags,bool Cycle,double Width,Sample Point)
{
    if(Flags&(256|512|2048|4096|8192))return;
    const bool City=(Flags&32)!=0;
    const bool Arterial=(Flags&1024)!=0;
    FRandomStream Rand(41311+Index*1867);
    auto R=[&](){return double(Rand.FRand());};
    const double Draw=R();
    if(City && !Cycle && Draw<.024){
        const double Off=(R()<.5?-1.:1.)*(.72+.3*R());
        const V Mid=Point(0.,Off,.007);
        const V N=V::CrossProduct(Point(.33,Off,.007)-Mid,Point(0.,Off+.33,.007)-Mid).GetSafeNormal();
        const int Start=B.Vertex(Mid,N,Col(0x373938));
        constexpr int Sides=16;
        const double Radius[]={.285,.315,.374};
        const uint32 Cast[]={0x474942,0x222424,0x74736a};
        for(int Ring=0;Ring<3;++Ring){
            for(int K=0;K<Sides;++K){
                const double T=UE_TWO_PI*K/Sides;
                B.Vertex(Point(Radius[Ring]*std::cos(T),Off+Radius[Ring]*std::sin(T),.007),
                    N,Col(Cast[Ring],.94+.09*std::sin(T)));
                const int A=Start+1+Ring*Sides+K,C=Start+1+Ring*Sides+(K+1)%Sides;
                if(!Ring)B.Face(Start,A,C);
                else{ B.Face(A-Sides,A,C);B.Face(A-Sides,C,C-Sides); }
            }
        }
        for(int J=-3;J<=3;++J){
            const double L=.264-.014*J*J,D=Off+.063*J;
            B.Quad(Point(-L,D,.009),Point(L,D,.009),Point(L,D+.013,.009),Point(-L,D+.013,.009),Col(0x68675d));
        }
    }else if(Draw>.85 && Draw<(Arterial?.895:.963)){
        const double Sign=Cycle || R()<.48?-1.:1.;
        const double Offset=Sign*(.41+(Width-.98)*R());
        const Tint Tar=Col(0x2b2e31,.86+.34*R());
        double D=Offset,Half=.011;
        for(int K=0;K<13;++K){
            const double S=(K-6)*.317;
            const int A=B.P.Num();
            B.Vertex(Point(S,D-Half,.005),Z,Tar);
            B.Vertex(Point(S,D+Half,.005),Z,Tar);
            if(K){B.Face(A-2,A,A+1);B.Face(A-2,A+1,A-1);}
            D+=.38*(Offset-D)+.128*(R()-.5);Half=.009+.014*R();
        }
    }
}
