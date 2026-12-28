// Included inside DrivScenery. No collision, waypoints or turn input.
using FDrivArm = FDrivJunctions::FTurn;
using EDrivArm = FDrivJunctions::EKind;

// Intersect the flared approach with each actual triangle of the terrain.
// This avoids bridging coarse grass quads or cutting into a bank on a bend.
struct FApproachVertex
{
    double S,T;
    FVector P,N;
};

template<class FDistance>
static int32 ClipApproach(const FApproachVertex* Input,int32 Count,FApproachVertex* Output,FDistance Dist)
{
    if (Count<3) return 0;
    int32 Written=0;
    FApproachVertex A=Input[Count-1];
    double DA=Dist(A);
    for (int32 I=0;I<Count;++I)
    {
        const FApproachVertex& B=Input[I];
        const double DB=Dist(B);
        if ((DA<0.)!=(DB<0.))
        {
            const double U=DA/(DA-DB);
            Output[Written++]={A.S+(B.S-A.S)*U,A.T+(B.T-A.T)*U,
                A.P+(B.P-A.P)*U,A.N+(B.N-A.N)*U};
        }
        if (DB>=0.) Output[Written++]=B;
        A=B; DA=DB;
    }
    return Written;
}

static void PaveApproach(FWorld& W,const FDrivArm& J,bool bPaved)
{
    constexpr int32 Half=FDrivRoadFrame::Half, Columns=2*Half+1;
    const FVector Origin=W.Centre(J.Station-W.Start);
    const int32 First=W.Frame.RowAt(J.Station-42.-W.Start);
    const int32 Last=W.Frame.RowAt(J.Station+42.-W.Start);
    const FColor Tar=Paint(J.Kind==EDrivArm::Trail ? 0x786d5b :
        J.Kind==EDrivArm::Parking ? 0x555556 : 0x47484c);
    const auto Emit=[&](const FApproachVertex& A,const FApproachVertex& B,const FApproachVertex& C)
    {
        const FVector Area=FVector::CrossProduct(B.P-A.P,C.P-A.P);
        if (Area.Z<.05 || !W.Batch.Fits(1)) return;
        constexpr double Bias=.76; // centimetres, constant over the whole cut
        if (!bPaved)
        {
            W.Batch.Tri(A.P+Up*Bias,B.P+Up*Bias,C.P+Up*Bias,Tar);
            return;
        }
        for (const auto* V:{&A,&B,&C})
        {
            const double U=V->T/J.Depth;
            const double Lateral=std::abs(V->S-J.Middle(V->T))/J.Width(V->T);
            const double Track=Ease(1.-std::abs(Lateral-.62)*4.5);
            const double Fade=Ease((U-.64)/.36);
            const double Grain=.99+.044*std::sin(.58*V->T+.33*V->S)-.048*Track;
            const FColor Turf=Mix(Paint(0x56583a),Paint(0x495d30),Fade);
            const FColor Colour=Mix(Shade(Tar,Grain),Turf,Fade);
            const FVector Local=V->P-Origin;
            W.BranchPoints.Add(FWorld::FBranchPoint{V->P+Up*Bias,V->N.GetSafeNormal(),
                FVector2D(Local.X/512.,Local.Y/512.),Colour});
        }
        ++W.Batch.PavedTriangles;
    };
    // Radial knots are shared by adjacent strips. Their linear sides leave
    // no seams, including where the approach cuts across a grid diagonal.
    constexpr double Knots[]={-.08,0.,.14,.34,.66,1.15,1.80,2.65,4.,6.,9.,13.,18.,24.,31.,39.,47.};
    for (int32 I=First;I<=Last;++I)
    {
        const double S=(I-FDrivRoadFrame::Before)*2.+W.Start;
        for (int32 K=3;K<Half;++K)
        {
            const int32 X=J.Sign>0. ? Half+K : Half-K-1;
            const auto GridPoint=[&](int32 Row,int32 Col)
            {
                const int32 Index=Row*Columns+Col;
                const double Offset=FDrivRoadFrame::Profile[Col>Half ? Col-Half : Half-Col];
                const double T=std::abs(W.Frame.Offset(Row,Offset*J.Sign))-RoadRadius;
                return FApproachVertex{S+(Row-I)*2.,T,W.Batch.Points[Index],W.Batch.Normals[Index]};
            };
            const FApproachVertex P=GridPoint(I,X), Q=GridPoint(I+1,X);
            const FApproachVertex R=GridPoint(I+1,X+1), T=GridPoint(I,X+1);
            const double Low=FMath::Min(FMath::Min(P.T,Q.T),FMath::Min(R.T,T.T));
            const double High=FMath::Max(FMath::Max(P.T,Q.T),FMath::Max(R.T,T.T));
            if (Low>=J.Depth) break;
            for (int32 L=1;L<int32(UE_ARRAY_COUNT(Knots));++L)
            {
                const double A=Knots[L-1],B=FMath::Min(Knots[L],J.Depth);
                if (A>=High || A>=J.Depth) break;
                if (B<=Low) continue;
                const double Centre0=J.Middle(A),Centre1=J.Middle(B);
                const double H0=J.Width(A),H1=J.Width(B);
                const double Left=Centre0-H0, Right=Centre0+H0;
                const double DL=(Centre1-H1-Left)/(B-A),DR=(Centre1+H1-Right)/(B-A);
                if (S>FMath::Max(Right,Centre1+H1) || S+2.<FMath::Min(Left,Centre1-H1)) continue;
                for (int32 Diagonal=0;Diagonal<2;++Diagonal)
                {
                    FApproachVertex V[10]={P,Diagonal ? R : Q,Diagonal ? T : R}, U[10];
                    int32 N=ClipApproach(V,3,U,[&](const FApproachVertex& E){return E.T-A;});
                    N=ClipApproach(U,N,V,[&](const FApproachVertex& E){return B-E.T;});
                    N=ClipApproach(V,N,U,[&](const FApproachVertex& E){return E.S-Left-DL*(E.T-A);});
                    N=ClipApproach(U,N,V,[&](const FApproachVertex& E){return Right+DR*(E.T-A)-E.S;});
                    for (int32 F=2;F<N;++F) Emit(V[0],V[F-1],V[F]);
                }
            }
        }
    }
}

static void DressApproach(FWorld& W,const FDrivArm& J)
{
    FBatch& Mesh=W.Batch;
    const auto Ground=[&](double Station,double T)
    {
        return W.Ground(Station-W.Start,J.Sign*(RoadRadius+T));
    };
    const auto At=[&](double T,double Across)
    {
        return Ground(J.Middle(T)+Across/(1.+J.Fan*T),T)+Up*1.55;
    };
    const auto Patch=[&](FVector A,FVector B,FVector C,FVector D,FColor Colour)
    {
        if (FVector::CrossProduct(B-A,C-A).Z>0.) Mesh.Quad(A,B,C,D,Colour);
        else Mesh.Quad(D,C,B,A,Colour);
    };
    const FColor White=Paint(0xdcd9c7), Metal=Paint(0x8b9391);
    if (J.Kind==EDrivArm::Trail)
    {
        // Footpath at the lake, with a clear central gap between bollards.
        for (int32 I=-1;I<=1;I+=2)
        {
            const FVector Base=At(3.4,I*1.08);
            Mesh.Pole(Base-Up*15.,Base+Up*85.,6.5,6.5,Paint(0x454744),7,true);
            Mesh.Pole(Base+Up*66.,Base+Up*76.,6.8,6.8,White,7);
        }
        return;
    }
    // Follow the return curves of the pavement with a dropped granite edge.
    // The top of each wedge joins the existing 16 mm end cap.
    if (J.Sign>0. && J.Station<3460.)
    {
        for (int32 Side=-1;Side<=1;Side+=2)
        {
            const auto Corner=[&](double T,double Lateral)
            {
                const double Edge=J.Middle(T)+Side*(J.Width(T)+.12);
                const double End=J.Station+Side*J.Opening();
                const double Boundary=Side>0 ? FMath::Min(End,Edge) : FMath::Max(End,Edge);
                return Ground(Boundary+(End-Boundary)*Lateral,T)+Up*(1.65+4.*Ease(T/2.3)*(1.-Lateral));
            };
            for (int32 K=0;K<12;++K)
            {
                const double A=.21+K*.174, B=A+.174;
                const FVector P=Corner(A,0.),Q=Corner(B,0.);
                Patch(P,Q,Corner(B,1.),Corner(A,1.),Paint(0x646566));
                const FVector X=W.ForwardAt(J.Station-W.Start)*double(Side);
                Patch(P+Up*.25,Q+Up*.25,Q+X*15.+Up*.25,P+X*15.+Up*.25,Paint(0x96948b));
                Mesh.Quad(P-Up*8.,Q-Up*8.,Q,P,Paint(0x68665d));
                Mesh.Quad(Q-Up*8.,P-Up*8.,P,Q,Paint(0x68665d));
            }
        }
    }
    // A timber fence follows the access road across the graded bank. Clip
    // individual spans at excessive steps so no cross-bars bridge a cliff.
    if (J.Station<2250. || J.Station==4550.)
    {
        const double Side=J.Sign;
        const FColor Wood=Paint(J.Station==570. ? 0xc6c5b5 : J.Station==1374. ? 0x484138 : 0x6d5a49);
        FVector Prev=FVector::ZeroVector;
        for (int32 I=0;I<=9;++I)
        {
            const double T=5.6+2.16*I;
            const FVector P=At(T,Side*(J.HalfWidth+1.88))-Up*1.55;
            Mesh.Box(P+Up*41.,FVector(12.,12.,129.),Wood,W.ForwardAt(J.Station-W.Start));
            if (I>0 && std::abs(P.Z-Prev.Z)<95.)
            {
                for (int32 Level=0;Level<2;++Level)
                {
                    const FVector H=Up*(45.+43.*Level);
                    Mesh.Pole(Prev+H,P+H,8.,8.,Shade(Wood,1.12),4);
                }
                if (J.Station==1502. || J.Station==796.){
                    const FVector Dir=FDrivRoadFrame::Flat(P-Prev);
                    const FVector Half=Dir*((P-Prev).Size2D()*.51);
                    const FVector In=FVector::CrossProduct(Up,Dir)*26.;
                    const FVector Bottom=(P+Prev)*.5-Up*37.;
                    Mesh.Box(Bottom,FVector(Half.Size()*2.,In.Size()*2.,116.),Paint(0x696961,.87+.15*std::sin(1.9*I)),Dir);
                    Mesh.Box(Bottom+Up*60.,FVector(Half.Size()*1.99,59.,7.),Paint(0x92918a),Dir);
                }
            }
            Prev=P;
        }
    }
    // A street name is readable on approach even when looking at the back
    // of the give-way sign. The housing and lettering cast their own shadows.
    const char* Name=J.Station==570. ? "KRAGS VEI" :
        J.Station==796. ? "ANKERVEIEN" : J.Station==1502. ? "SETRA VEI" : nullptr;
    if(Name)
    {
        static constexpr uint8 Rows[][7]={
            {14,17,17,31,17,17,17}, {31,16,16,30,16,16,31}, {14,17,16,23,17,17,14},
            {14,4,4,4,4,4,14}, {17,18,20,24,20,18,17}, {17,25,25,21,19,19,17},
            {30,17,17,30,20,18,17}, {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4},
            {17,17,17,17,17,10,4}
        };
        const char* Alphabet="AEGIKNRSTV";
        int32 Count=0;
        while(Name[Count]) ++Count;
        const FVector BasePoint=At(4.10,J.HalfWidth+1.74);
        const FVector Dir=FDrivRoadFrame::Flat(W.Centre(J.Station-W.Start)-W.Centre(J.Station-W.Start-11.));
        const FVector Out=FVector::CrossProduct(Up,Dir);
        const FVector Mid=BasePoint+Up*(J.Sign>0. ? 284. : 248.);
        const double Unit=2.17;
        const double Width=Unit*(6.*Count+6.);
        Mesh.Pole(BasePoint-Up*42.,Mid+Up*15.,3.7,3.2,Metal,7,true);
        Mesh.Box(Mid-Dir*4.,FVector(3.3,Width,29.),Paint(0x243741),Dir);
        const FVector Face=Mid-Dir*6.0;
        Mesh.Box(Face,FVector(.55,Width-2.4,26.),Paint(0xebebde),Dir);
        for (int32 I=0;I<Count;++I)
        {
            int32 Glyph=0;
            while(Alphabet[Glyph] && Alphabet[Glyph]!=Name[I])++Glyph;
            if(!Alphabet[Glyph]) continue;
            for(int32 Y=0;Y<7;++Y)for(int32 L=0;L<5;++L){
                if(!(Rows[Glyph][Y] & (16>>L))) continue;
                const FVector Q=Face-Dir*.84+Out*(Unit*(I*6.+L+.5-3.*Count))+Up*(Unit*(3.-Y));
                const FVector A=Out*(.515*Unit), V=Up*(.515*Unit);
                Mesh.Quad(Q-A-V,Q-A+V,Q+A+V,Q+A-V,Paint(0x1a2025));
            }
        }
    }
    const bool bParking=J.Kind==EDrivArm::Parking;
    const double Inbound=J.Sign;
    if (!bParking)
    {
        // Teeth face traffic approaching the main road. A short divider
        // separates the exit lane from vehicles turning into the road.
        const int32 Count=J.Kind==EDrivArm::Main ? 5 : 4;
        for (int32 I=0;I<Count;++I)
        {
            const double M=Inbound*(I+.62)*J.HalfWidth/Count;
            const FVector A=At(1.38,M-.192), B=At(1.38,M+.192), C=At(2.01,M);
            if (J.Sign>0.) Mesh.Tri(A,B,C,White); else Mesh.Tri(B,A,C,White);
        }
        for (int32 I=0;I<15;++I)
        {
            const double T=1.28+.47*I;
            Patch(At(T,-.053),At(T,.053),At(T+.47,.053),At(T+.47,-.053),
                Shade(Paint(0xd3ac51),.95+.04*std::sin(T)));
        }
    }
    // Sign set back from the mouth on the incoming driver's right.
    const double Depth=J.Sign>0. && J.Station<3460. ? 3.4 : 2.55;
    const FVector Base=At(Depth,Inbound*(J.HalfWidth+1.1));
    const FVector N=bParking ? -W.ForwardAt(J.Station-W.Start) :
        FDrivRoadFrame::Flat(At(Depth+1.,0.)-At(Depth-1.,0.));
    const FVector X=FVector::CrossProduct(N,Up);
    const FVector Centre=Base+Up*211.;
    Mesh.Pole(Base-Up*32.,Centre,4.1,3.4,Metal,7);
    if (bParking)
    {
        Mesh.Box(Centre,FVector(5.,57.,63.),White,N);
        Mesh.Box(Centre+N*2.8,FVector(1.,52.,58.),Paint(0x175b99),N);
        const auto Bar=[&](double L,double Z,double Width,double Height)
        { Mesh.Box(Centre+N*3.7+X*L+Up*Z,FVector(.9,Width,Height),White,N); };
        Bar(-10.,0.,6.,39.); Bar(1.,16.5,20.,6.); Bar(1.,1.,20.,6.); Bar(10.,9.,6.,14.);
    }
    else
    {
        const auto Sign=[&](double Offset,double Radius,FColor Colour,bool bRear)
        {
            const FVector C=Centre+N*Offset;
            const FVector A=C-X*Radius+Up*(.577*Radius),B=C+X*Radius+Up*(.577*Radius);
            const FVector Tip=C-Up*(1.154*Radius);
            if (bRear) Mesh.Tri(B,A,Tip,Colour); else Mesh.Tri(A,B,Tip,Colour);
        };
        Sign(4.,38.,Metal,true);
        Sign(5.,38.,Paint(0xb42022),false);
        Sign(5.7,27.,White,false);
    }
}

static void AddJunctions(FWorld& W,bool bPaved)
{
    for (const auto& J:FDrivJunctions::Turns)
    {
        if (J.Station-W.Start<12. || J.Station-W.Start>W.Length-12.) continue;
        PaveApproach(W,J,bPaved);
        DressApproach(W,J);
    }
}
