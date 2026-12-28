// Match handedness on both sides of the road, so light reaches the
// upper surfaces of the paths and both street-facing sections of each fence.
static void DrivYardQuad(FBatch& Batch,int32 Sign,const FVector& A,const FVector& B,
                         const FVector& C,const FVector& D,FColor Colour)
{
    if(Sign>0)Batch.Quad(A,B,C,D,Colour);
    else Batch.Quad(A,D,C,B,Colour);
}
// FWorld's accepted buildings share their footprints with the vegetation.
// The ramp starts at the back of the pavement, not in the carriageway.
static void DrivAccess(FWorld& W,double Station,int32 Side,double EndOffset,
                       const FVector& Threshold,bool Garage,FColor Surface)
{
    const double Inner=Side>0?5.65:3.69;
    const double Width=Garage?1.99:.77;
    const FVector Along=W.ForwardAt(Station);
    const auto Corner=[&](double X,double T)
    {
        const double Offset=(Inner+(EndOffset-Inner)*T)*Side;
        const FVector Terrain=W.Ground(Station+X,Offset);
        const FVector StartPoint=W.Ground(Station+X,Side*Inner)+Up*(Side>0?11.:1.8);
        const FVector Finish=Threshold+Along*(100.*X);
        FVector V=StartPoint+(Finish-StartPoint)*T;
        // Follow the bank while leaving enough fill for the exposed side.
        V.Z=FMath::Max(V.Z,Terrain.Z+2.8);
        return V;
    };
    const FColor Edge=Paint(0x67665c), Border=Paint(0xb3ae9e);
    const int32 Steps=Garage?7:6;
    for (int32 I=0; I<Steps; ++I)
    {
        const double T=double(I)/Steps, U=double(I+1)/Steps;
        const FVector A=Corner(-Width,T),B=Corner(Width,T);
        const FVector C=Corner(Width,U),D=Corner(-Width,U);
        DrivYardQuad(W.Batch,Side,A,B,C,D,Shade(Surface,.96+.05*std::cos(I*2.84+Station)));
        if (!Garage && I)
            DrivYardQuad(W.Batch,Side,A+Up*.45,B+Up*.45,B+(C-B)*.042+Up*.45,A+(D-A)*.042+Up*.45,Edge);
        for (int32 K=-1;K<=1;K+=2)
        {
            const FVector L=K<0?A:B, R=K<0?D:C;
            const FVector Outer=Along*(K*10.);
            const FVector P=L+Outer, Q=R+Outer;
            DrivYardQuad(W.Batch,-K*Side,L,R,Q,P,Border);
            DrivYardQuad(W.Batch,-K*Side,P,Q,Q-Up*260.,P-Up*260.,Edge);
        }
    }
}

// Granite retaining walls or painted rails, following the actual gradient.
// Use two openings instead of drawing continuous fencing over a path.
static void DrivGarden(FWorld& W,double Station,int32 Side,double Width,FColor Trim)
{
    const double Offset=Side>0?6.68:-5.28;
    const double Seed=Station+W.Start;
    const bool Wall=std::sin(Seed*.193)<.23;
    const double Height=Wall?68.+18.*std::sin(Seed*.79):89.+6.*std::cos(Seed);
    const FColor Timber=std::sin(Seed*.235)>.18?Shade(Trim,.91):Paint(0x51443a);
    const FColor Stone=Mix(Paint(0x676661),Paint(0x999894),.47+.29*std::cos(Seed));
    for(int32 K : {-1,1})
    {
        const int32 Count=Wall?8:4;
        FVector Last=FVector::ZeroVector, PreviousIn=Last;
        for(int32 J=0;J<=Count;++J)
        {
            const double S=Station+K*(1.18+J*(Width-1.25)/Count);
            if(!W.Frame.Fits(S,Offset,.32) || FDrivJunctions::Blocks(W.Start+S,Offset,.5))break;
            const FVector Foot=W.Ground(S,Offset);
            const FVector Inner=Foot+W.Right(S)*(Side*31.);
            const FVector X=W.ForwardAt(S);
            if(Wall)
            {
                if(!J || J==Count)
                    W.Batch.Box(Foot+(Inner-Foot)*.5+Up*(.5*Height-7.),FVector(16.,35.,Height+21.),
                                Shade(Stone,.86),X);
                if(J>0)
                {
                    const FColor Face=Shade(Stone,.91+.10*std::cos(S*4.55));
                    const FVector Top=Up*Height,Low=Up*(Height*.43);
                    const FVector Gap=(Foot-Last)*.014;
                    const FVector A=Last+Gap,B=Foot-Gap;
                    DrivYardQuad(W.Batch,K*Side,Last-Up*22.,Foot-Up*22.,Foot+Top,Last+Top,Shade(Stone,.67));
                    const FVector Out=W.Right(S)*(-Side*2.);
                    DrivYardQuad(W.Batch,K*Side,A+Out-Up*20.,B+Out-Up*20.,B+Out+Low,A+Out+Low,Shade(Face,.88));
                    DrivYardQuad(W.Batch,K*Side,A+Out+Low+Up*2.,B+Out+Low+Up*2.,B+Out+Top,A+Out+Top,Face);
                    DrivYardQuad(W.Batch,K*Side,Last+Top,Foot+Top,Inner+Top,PreviousIn+Top,Shade(Face,1.15));
                    DrivYardQuad(W.Batch,K*Side,Inner-Up*14.,PreviousIn-Up*14.,PreviousIn+Top,Inner+Top,Shade(Face,.84));
                }
            }
            else
            {
                W.Batch.Box(Foot+Up*(.5*Height-8.),FVector(10.,10.,Height+16.),Timber,X);
                if(J>0)
                {
                    const FVector Out=W.Right(S)*(-Side*3.);
                    for(double Lift : {.28,.56,.85})
                    {
                        const FVector A=Last+Up*(Height*Lift),B=Foot+Up*(Height*Lift);
                        DrivYardQuad(W.Batch,K*Side,A+Out,B+Out,B+Out+Up*12.,A+Out+Up*12.,Timber);
                        DrivYardQuad(W.Batch,K*Side,A+Out+Up*12.,B+Out+Up*12.,B-Out+Up*12.,A-Out+Up*12.,Shade(Timber,1.09));
                    }
                }
            }
            Last=Foot;PreviousIn=Inner;
        }
    }
}
// Freestanding letterbox beside the pedestrian entrance, facing the road.
// Mount it behind the pavement and in front of the garden rail.
static void DrivPost(FWorld& W,double Station,int32 Side)
{
    const double S=Station-1.72, Y=Side>0?6.28:-4.91;
    const int32 Seed=FMath::RoundToInt32(std::abs(Station+W.Start)*10.);
    if (Seed%4==0 || !W.Frame.Fits(S,Y,.35) || FDrivJunctions::Blocks(W.Start+S,Y,.45)) return;
    if (Side<0 && std::abs(std::remainder(S-7.,42.))<.72) return;
    const FVector P=W.Ground(S,Y), X=W.ForwardAt(S), Out=W.Right(S)*(-Side);
    const uint32 Tones[]={0xa33726,0x324753,0x386055,0xf1e6cd,0x82342b};
    const FColor Enamel=Paint(Tones[Seed%5]), Rim=Paint(0x384042);
    W.Batch.Box(P+Up*47.,FVector(9.,9.,126.),Paint(0x755845),X);
    W.Batch.Box(P+Out*17.+Up*103.,FVector(38.,26.,45.),Enamel,X);
    W.Batch.Box(P+Out*17.+Up*127.,FVector(43.,32.,5.),Rim,X);
    const auto Label=[&](double H,double Width,double Height,FColor Tint)
    {
        const FVector L=P+Out*30.6+Up*H-X*(Width*.5*Side);
        W.Batch.Quad(L,L+X*(Width*Side),L+X*(Width*Side)+Up*Height,L+Up*Height,Tint);
    };
    Label(114.,31.,4.,Rim);
    Label(97.,18.,7.,Paint(0xeae2c8));
}
