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
    const int32 Steps=Garage?7:9;
    for (int32 I=0; I<Steps; ++I)
    {
        const double T=double(I)/Steps, U=double(I+1)/Steps;
        const FVector A=Corner(-Width,T),B=Corner(Width,T);
        const FVector C=Corner(Width,U),D=Corner(-Width,U);
        W.Batch.Quad(A,B,C,D,Shade(Surface,.96+.05*std::cos(I*2.84+Station)));
        if (!Garage && I)
            W.Batch.Quad(A+Up*.45,B+Up*.45,B+(C-B)*.042+Up*.45,A+(D-A)*.042+Up*.45,Edge);
        for (int32 K=-1;K<=1;K+=2)
        {
            const FVector L=K<0?A:B, R=K<0?D:C;
            const FVector Outer=Along*(K*10.);
            const FVector P=L+Outer, Q=R+Outer;
            W.Batch.Quad(L,R,Q,P,Border);
            W.Batch.Quad(P,Q,Q-Up*260.,P-Up*260.,Edge);
        }
    }
}

// Low painted rails step with the lawn on either side of the walk.
// Keep the garage opening and pedestrian path clear.
static void DrivGarden(FWorld& W,double Station,int32 Side,double Width,FColor Trim)
{
    const double Offset=Side>0?6.74:-5.36;
    const double H=76.+7.*std::sin(Station);
    const FColor Wood=std::sin(Station*.23)>.1?Shade(Trim,.89):Paint(0x725141);
    for (int32 K=-1;K<=1;K+=2)
    {
        FVector Previous=FVector::ZeroVector;
        for (int32 J=0;J<=4;++J)
        {
            const double S=Station+K*(1.13+J*(Width-1.25)*.25);
            if (!W.Frame.Fits(S,Offset,.28)) break;
            const FVector Foot=W.Ground(S,Offset);
            W.Batch.Box(Foot+Up*(H*.5-10.),FVector(10.,10.,H+20.),Wood,W.ForwardAt(S));
            W.Batch.Box(Foot+Up*(H+1.),FVector(13.,13.,4.),Shade(Wood,1.11),W.ForwardAt(S));
            if (J>0)
                for (double Z : {.38,.83})
                {
                    const FVector A=Previous+Up*(H*Z), B=Foot+Up*(H*Z);
                    W.Batch.Pole(A,B,6.,6.,Wood,4);
                }
            Previous=Foot;
        }
    }
}

// Freestanding letterbox beside the pedestrian entrance, facing the road.
// Mount it behind the pavement and in front of the garden rail.
static void DrivPost(FWorld& W,double Station,int32 Side)
{
    const double S=Station-1.72, Y=Side>0?6.28:-4.91;
    const int32 Seed=FMath::RoundToInt32(std::abs(Station+W.Start)*10.);
    if (Seed%4==0 || !W.Frame.Fits(S,Y,.35)) return;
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
