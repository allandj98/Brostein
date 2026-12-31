// Included inside DrivScenery. Uphill left shoulder. Sweep a folded steel
// section on every second metre, with support posts at the original 4 m pitch.
static void DrivGuardrail(FWorld& W)
{
    struct FFold { double Depth,Height,Gain; };
    // Cross-section in cm, CCW in (across, up). The front ridges face
    // the road. Darker return folds close the back side of the beam.
    constexpr FFold Section[]={
        {-2.,-16.,.62},{1.,-16.,.72},{8.,-11.,.94},{8.,-7.,1.07},
        {2.,-1.,.73},{2.,1.,.81},{8.,7.,.96},{8.,11.,1.14},
        {1.,16.,1.10},{-2.,16.,.72}
    };
    constexpr int32 Count=UE_ARRAY_COUNT(Section);
    FBatch& Mesh=W.Batch;
    const FColor Steel=Paint(0xa7afad), Post=Paint(0x6b7478);
    for (double First=2460.-W.Start;First<W.Length-120.;First+=4.)
    {
        if (!W.Frame.RailSpan(First)) continue;
        double Last=First+4.;
        while (W.Frame.RailSpan(Last)) Last+=4.;
        const int32 Spans=FMath::RoundToInt32((Last-First)/4.);
        // Allow for two sweeps, one post and bolt, and an occasional
        // reflector per span. Never leave a partial run in a full batch.
        if (!Mesh.Fits(Spans*(4*Count+24)+((Spans+3)/4)*16)) break;
        FVector Previous[Count];
        for (int32 I=0;I<=2*Spans;++I)
        {
            const double S=First+2.*I;
            const double EndDist=FMath::Min(S-First,Last-S);
            const double Ramp=Ease(EndDist/8.);
            const FVector Along=W.ForwardAt(S), Across=W.Right(S);
            // Sink both ends into the bank. Pass behind the parking sign
            // at 4886 m without moving the original landmark.
            const double Bypass=Ease(1.-std::abs(S+W.Start-4886.)/6.);
            const double Offset=-3.98-(S+W.Start>4550.?1.18:0.)-.13*(1.-Ramp)-.11*Bypass;
            const FVector Ground=W.Ground(S,Offset);
            const FVector Seat=Ground+Up*(90.*Ramp-25.);
            FVector Current[Count];
            for (int32 J=0;J<Count;++J)
                Current[J]=Seat+Across*Section[J].Depth+Up*Section[J].Height;
            if (I)
            {
                // Each pair of faces shares the exact edge of its neighbour.
                const double Zinc=.97+.03*std::sin(.143*S);
                for (int32 J=0;J<Count;++J)
                {
                    const int32 K=(J+1)%Count;
                    Mesh.Quad(Previous[J],Previous[K],Current[K],Current[J],
                        Shade(Steel,Zinc*Section[J].Gain));
                }
            }
            for (int32 J=0;J<Count;++J) Previous[J]=Current[J];
            if (I%2 || EndDist<=0.) continue;
            const double Top=90.*Ramp-13.;
            Mesh.Box(Ground-Across*7.+Up*((Top-27.)*.5),FVector(9.,11.,Top+27.),Post,Along);
            Mesh.Pole(Seat+Across*1.4,Seat+Across*4.2,2.5,1.85,Paint(0x596369),4,true);
            if (I%8==4 && EndDist>=8.)
            {
                // Two small cat's eyes visible from opposite directions.
                const FVector P=Seat-Across*6.+Up*20.;
                Mesh.Box(P,FVector(3.,10.,18.),Paint(0x373c3d),Along);
                for (int32 Sign=-1;Sign<=1;Sign+=2)
                {
                    const FVector R=P+Along*(2.*Sign)+Up*4.;
                    const FVector A=Across*(3.6*Sign),B=Up*3.6;
                    Mesh.Quad(R-A-B,R+A-B,R+A+B,R-A+B,Paint(Sign<0?0xf0b052:0xf3f1d7));
                }
            }
        }
        First=Last-4.;
    }
}
