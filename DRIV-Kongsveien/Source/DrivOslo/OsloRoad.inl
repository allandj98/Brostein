static void OsloRoad(const TArray<FVector>& Path, FBatch& B,UProceduralMeshComponent* Mesh,UMaterialInterface* Mat,bool bGravel,
                     const FCityTerrain& Ground,FDrivLots& Lots)
{
    using namespace Oslo;
    const FColor White=Paint(0xe4e3d7),Edge=Paint(0xbab6ad),Zinc=Paint(0x899499),Iron=Paint(0x37414a);
    const FVector Nisse(-62581.8,95674.8,1330.);
    B.Pole(Nisse-Up*625.,Nisse,921.,921.,Edge,64,true);
    B.Pole(Nisse+Up,Nisse+Up*13.,882.,881.,Paint(0x719049),64,true);
    B.Pole(Nisse+Up*10.,Nisse+Up*42.,233.,218.,Paint(0x41444a),48,true);
    B.Pole(Nisse+Up*41.,Nisse+Up*49.,219.,219.,Paint(0xbcb6ac),48,true);
    for(int32 K=0;K<72;++K)
    {
        const FVector X=Radial(K*Turn/72.),Y=Radial((K+1)*Turn/72.);
        B.Quad(Nisse+X*905.-Up*49.,Nisse+X*1890.-Up*49.,Nisse+Y*1890.-Up*49.,Nisse+Y*905.-Up*49.,Paint(0x48494e));
        B.Quad(Nisse+X*1890.-Up*49.,Nisse+X*2300.-Up*115.,Nisse+Y*2300.-Up*115.,Nisse+Y*1890.-Up*49.,Paint(0x48494e));
        B.Box(Nisse+X*900.,FVector(38.,77.,17.),Edge,X);
        if(K%3==0)B.Pole(Nisse+X*694.+Up*10.,Nisse+X*694.+Up*53.,90.,68.,Paint(K%2?0x647731:0x4e6d36),8,true);
    }
    TArray<FVector> Across;
    for(int32 K=0;K<Path.Num();++K)
    {
        const FVector U=Path[K+1<Path.Num()?K+1:1]-Path[K?K-1:Path.Num()-2];
        Across.Add(FVector::CrossProduct(Up,U).GetSafeNormal());
    }
    // At the tight downhill hairpin the inside radius is smaller than
    // a full lane plus shoulder. Taper the verge, not the ridden lines.
    TArray<double> Inside;
    Inside.Init(0.,Path.Num());
    for(int32 I=0;I+1<Path.Num();++I){
        const double Bend=FVector::CrossProduct(Across[I],Across[I+1]).Z;
        if(std::abs(Bend)<.31)continue;
        const double Strength=FMath::Clamp((std::abs(Bend)-.31)*2.25,0.,.75);
        for(int32 K=I;K<=I+1;++K)
            if(std::abs(Inside[K])<Strength)Inside[K]=Bend>0.?Strength:-Strength;
    }
    const auto Point=[&](int32 I,double Offset,double Lift=0.)
    {
        if(Inside[I]*Offset>0. && std::abs(Offset)>165.)
            Offset-=Inside[I]*(std::abs(Offset)-165.);
        return Path[I]+Across[I]*Offset+Up*(Lift-2.8*FMath::Square(Offset/335.));
    };
    // Stable station normals across the joins between sections. The two
    // duplicate end samples use the same tangents and road texture.
    auto Normal=[&](int32 I,double Offset)
    {
        const int32 Last=Path.Num()-1;
        const FVector D=Point(I==Last?1:I+1,Offset)-Point(I?I-1:Last-1,Offset);
        const FVector AcrossCamber=Across[I]-Up*(5.6*Offset/(335.*335.));
        const FVector N=FVector::CrossProduct(D,AcrossCamber).GetSafeNormal();
        return N.Z>.65?N:Up;
    };
    FRandomStream Rng(1781);
    for(int32 I=0;I<Path.Num()-1;++I)
    {
        const double S=I*2.;
        const bool Shared=S>=7484. && S<7936.;
        if(Shared)continue;
        const bool LoopSide=FVector::Dist2D(Path[I],Nisse)<3000.;
        const bool Red=S>=Circle+11. && S<School+4.;
        const bool Upper=(S>=2384. && S<3602.) || (S>=3704. && S<3872.);
        const bool Bridge=S>=Circle+65. && S<School-14.;
        const bool Ridge=Bridge || (S>School+82. && S<Summit+55.);
        const bool Mid=S>Top && S<Plain-220.;
        const bool Plaza=S<315.;
        const bool ReturnCity=S>Return-375.;
        const bool Tight=FVector::Dist(Across[I],Across[I+1])>.275;
        const double Left=Red?-268.:Upper?-390.:Mid?-265.:-335.;
        const double Right=Red?252.:Upper?475.:Mid?265.:(S>School && S<3874.)?408.:335.;
        auto Strip=[&](double A,double Z,double B0,double H0,FColor C)
        {
            // The pavement on the left used to face down. The inside face
            // of each kerb should face the road, the skirt the opposite way.
            if(A>B0 || (A==B0 && A<0.))
                B.Quad(Point(I,B0,H0),Point(I+1,B0,H0),Point(I+1,A,Z),Point(I,A,Z),C);
            else B.Quad(Point(I,A,Z),Point(I+1,A,Z),Point(I+1,B0,H0),Point(I,B0,H0),C);
        };
        const double Vary=.975+.024*std::sin(.029*S)+.009*Rng.FRand();
        FColor Tar=Paint(Red?0x464751:0x45474b,Vary); Tar.A=203;
        if(bGravel)
        {
            Tar=Paint(0xad9272,Vary+.023*std::sin(1.73*S));
            Tar.A=238;
        }
        const double Band=Red?52.:Upper?305.:Right;
        // Each lane uses a crowned section with graded wear along both
        // wheel tracks. Vertex alpha carries roughness into UV1 in CommitCity.
        auto Pave=[&](double A,double E,int32 Steps,bool Cycle)
        {
            const int32 Base=B.Points.Num();
            for(int32 J=0;J<=Steps;++J)
            {
                const double D=A+(E-A)*J/Steps, Y=D*.01;
                for(int32 K=I;K<=I+1;++K)
                {
                    const double S0=K+1==Path.Num()?0.:K*2.;
                    const double Cloud=.52+.27*std::sin(.063*S0+.46*Y)+.19*std::cos(.021*S0-.18*Y);
                    const double Grain=.977+.017*std::sin(S0*.94+Y*4.3)+.017*std::cos(Y*12.6-S0*.53);
                    const double Patch=Ease((std::sin(.037*S0+.15*Y)+.24*std::cos(S0*.127-.23*Y)-.74)*7.);
                    const double Side=FMath::Min(D-Left,Right-D);
                    const double Grit=Ease(1.-Side/48.);
                    const double Wander=.088*std::sin(.131*S0)+.043*std::cos(.048*S0+Y);
                    const double Wheel=Cycle?std::abs(Y-(Band+Right)*.005-Wander):
                        std::abs(std::abs(std::abs(Y)-1.64-Wander)-.76);
                    const double Wear=1.-Ease(Wheel/(Cycle?.42:.53));
                    FColor C=Cycle?Mix(Paint(0x803632),Paint(0xb65948),Cloud):
                        Mix(Paint(0x343841),Paint(0x67696c),.26+.52*Cloud-.28*Patch);
                    C=Mix(C,Paint(0x8d7f6e),.56*Grit);
                    if(bGravel)C=Mix(Paint(0x967a5f),Paint(0xb79e7f),Cloud);
                    C=Shade(C,Grain*(1.-.138*Wear-.056*Grit));
                    C.A=bGravel?238:Channel(255.*(.83+.045*Cloud-.132*Wear+.057*Grit));
                    B.Vertex(Point(K,D),Normal(K,D),C);
                }
                if(J==0)continue;
                const int32 Q=Base+(J-1)*2;
                B.Face(Q,Q+1,Q+3); B.Face(Q,Q+3,Q+2);
            }
        };
        Pave(Left,0.,8,false);
        Pave(0.,Band,Red?2:8,false);
        if(LoopSide || Tight)
        {
            Strip(Left-88.,-67.,Left,.1,Tar);
            Strip(Right,0.,Right+88.,-67.,Tar);
        }
        if(Red || Upper)
        {
            Pave(Band,Right,5,true);
            if(!bGravel)Strip(Band-6.,1.4,Band+6.,1.4,White);
        }
        if(!bGravel && (S==1576. || S==1882. || S==2230. || S==2392. || S==2986.))
        {
            const FVector Head=(Path[I+1]-Path[I-1]).GetSafeNormal2D();
            KongshavnCycleSign(B,Point(I,Red?432.:Right+32.,Red?15.:0.),Head);
        }
        if(!bGravel && ((Red && S>Circle+32. && S<School-11.) || Upper) && I%39==9)
        {
            const FVector Axis=(Path[I+1]-Path[I-1])*.0025;
            for(int32 K:{-1,1})
            {
                if(Upper && K<0)continue;
                const FVector O=Point(I,K==1?(Band+Right)*.5:-110.,2.8);
                auto Ink=[&](double X,double Y,double X1,double Y1,double W=7.)
                {
                    const FVector A=O+(Axis*X+Across[I]*Y)*K,C=O+(Axis*X1+Across[I]*Y1)*K;
                    const FVector T=FVector::CrossProduct(Up,C-A).GetSafeNormal()*(W*.5);
                    B.Quad(A-T,C-T,C+T,A+T,White);
                };
                for(int32 J=0;J<18;++J)
                {
                    const double A=Turn*J/18.,C=Turn*(J+1)/18.;
                    for(double Y:{-33.,33.})Ink(-21.+31.*std::cos(A),Y+17.*std::sin(A),-21.+31.*std::cos(C),Y+17.*std::sin(C),5.6);
                }
                Ink(-21.,-33.,-21.,0.);Ink(-21.,0.,24.,-13.);Ink(24.,-13.,-21.,-33.);
                Ink(24.,-13.,26.,21.); Ink(-21.,33.,43.,18.);Ink(43.,18.,43.,31.);
                Ink(24.,-13.,39.,-17.); Ink(39.,-25.,39.,-10.);
                if(K<0)for(double X:{96.,133.})
                {
                    Ink(X-21.,-53.,X,0.,11.);Ink(X,0.,X-21.,53.,11.);
                }
            }
        }
        const bool Crossing=!Tight && !LoopSide && !bGravel && !Plaza &&
                            (S<Circle || S>Top) && !Mid && !Ridge;
        const bool Zebra=Crossing && I%111==36;
        const bool Unpainted=Crossing && (I%111==35 || I%111==36);
        if(!bGravel && !Tight && !Unpainted && !LoopSide && !Plaza){
            // Ragged tar repairs along occasional wheel tracks. The offsets
            // follow the mesh at both ends so steep sections remain flush.
            const int32 Age=I%47;
            if(Age<4){
                const double X0=Red?-182.:(I/47)%2?86.:-194.;
                auto Seam=[&](int32 K,double Width){
                    const double T=K*.2,Q=I*5.+K;
                    const double D=X0+Width+9.*std::sin(Q*.38)+3.*std::sin(Q*2.39);
                    return FMath::Lerp(Point(I,D,.54),Point(I+1,D,.54),T);
                };
                for(int32 J=0;J<5;++J){
                    const double W=.76+.41*std::sin(I+J*.28);
                    B.Quad(Seam(J,-W),Seam(J+1,-W),Seam(J+1,W),Seam(J,W),Paint(0x303338));
                }
            }
            if(I%129==19 && !Red && !Upper){
                auto Lid=[&](double R,double H,FColor Colour){
                    auto At=[&](int32 K){
                        const double T=Turn*K/20.,Y=194.+R*std::sin(T);
                        return FMath::Lerp(Point(I,Y,H),Point(I+1,Y,H),.5+R*.005*std::cos(T));
                    };
                    const FVector O=(Point(I,194.,H)+Point(I+1,194.,H))*.5;
                    for(int32 K=0;K<20;++K)B.Tri(O,At(K),At(K+1),Colour);
                };
                Lid(39.,.63,Paint(0x35383a));Lid(34.,.92,Paint(0x79756b));
                Lid(31.,1.14,Paint(0x2b3032));Lid(28.,1.39,Paint(0x535353));
            }
        }
        if(!bGravel && !LoopSide && !Mid && !Plaza && !Tight && !Unpainted)
        {
            const double Contrast=.972+.024*std::sin(S*.271)+.027*std::cos(S*.0166);
            if(!Red && I%6<3)Strip(-5.,1.4,5.,1.4,Paint(0xf6be32,Contrast));
            if(!Red && !Upper)Strip(Right-37.,1.5,Right-27.,1.5,White);
            Strip(Left+17.,1.6,Left+27.,1.6,White);
        }
        if(!LoopSide && !Tight)
        {
            for(int32 Sign=-1;Sign<=1;Sign+=2)
            {
                const double R=Sign==1?Right:Left;
                const bool Walk=(!Upper && !Mid && !Ridge) || (Red && Sign==1);
                const double W=Walk?(Red?210.:Plaza?145.:184.):47.;
                auto Kerb=[&](int32 J){
                    if(!Walk)return 1.;
                    const int32 Delta=J%111-36;
                    return Crossing && Delta>=-1 && Delta<=1?2.5:16.;
                };
                const double TopZ=Kerb(I),EndZ=Kerb(I+1);
                auto Facing=[&](double X,double Y,double Z0,double Z1,double H0,double H1,FColor Tone)
                {
                    const FVector A=Point(I,X,Z0),D=Point(I+1,X,Z1);
                    const FVector E=Point(I+1,Y,H1),F=Point(I,Y,H0);
                    if(Sign>0)B.Quad(A,D,E,F,Tone);
                    else B.Quad(F,E,D,A,Tone);
                };
                Facing(R,R,-62.,-62.,TopZ,EndZ,Paint(0x888584));
                Facing(R,R+Sign*19.,TopZ,EndZ,TopZ+1.,EndZ+1.,Edge);
                Facing(R+Sign*19.,R+Sign*W,TopZ+1.,EndZ+1.,TopZ+6.,EndZ+6.,
                       Paint(Walk?Plaza?0xb7b4a8:0x999694:0x646362,.98+.04*Rng.FRand()));
                Facing(R+Sign*W,R+Sign*W,TopZ+6.,EndZ+6.,-260.,-260.,Paint(0x827d74));
                const double Outside=R+Sign*W;
                if(!Plaza && !(Red && Sign>0))
                    Ground.Apron(B,Lots,Point(I,Outside,TopZ+4.),Point(I+1,Outside,EndZ+4.),
                        Across[I]*Sign,Across[I+1]*Sign,S,Sign,Walk,!Unpainted);
                if(Walk){
                    // Exposed granite edge, bevel and the mortar gap between stones.
                    Facing(R+Sign*1.,R+Sign*4.,TopZ+.25,EndZ+.25,TopZ+1.6,EndZ+1.6,Paint(0xd1cbc0));
                    Facing(R+Sign*19.,R+Sign*22.,TopZ+1.7,EndZ+1.7,TopZ+1.7,EndZ+1.7,Paint(0x696966));
                    const FVector A=Point(I,R,TopZ+1.5),D=Point(I,R+Sign*19.,TopZ+1.7);
                    const FVector Axis=(Path[I+1]-Path[I]).GetSafeNormal()*Sign;
                    B.Quad(A-Axis,A+Axis,D+Axis,D-Axis,Paint(0x736e69));
                }
                if(Walk && I%2==1)
                {
                    const FVector P=Point(I,R+Sign*19.,TopZ+2.);
                    const FVector Q=Point(I,R+Sign*W,TopZ+7.);
                    B.Pole(P,Q,.66,.66,Paint(0x716f6a),3);
                }
                if(Walk && !bGravel && !Unpainted && (I+(Sign>0?5:17))%24==0)
                {
                    // Cast iron gullies inset flush with the gutter, using
                    // interpolated camber at all corners instead of flat boxes.
                    const double Y=R-Sign*13.;
                    auto Slot=[&](double A,double F,double W,double Lift,FColor Tone)
                    {
                        auto Sample=[&](double T,double Offset)
                        {
                            const FVector P=Point(I,Y+Offset,Lift);
                            return P+(Point(I+1,Y+Offset,Lift)-P)*T;
                        };
                        B.Quad(Sample(A,-W),Sample(F,-W),Sample(F,W),Sample(A,W),Tone);
                    };
                    Slot(.31,.69,11.8,.71,Paint(0x242b31));
                    Slot(.32,.68,10.6,.91,Paint(0x64676a));
                    for(int32 J=0;J<8;++J)Slot(.335+.042*J,.359+.042*J,8.4,1.08,Paint(0x26292a));
                }
                if(Walk && Zebra)
                {
                    // A paired blue pedestrian plate faces each approach.
                    const FVector F=(Path[I+1]-Path[I-1]).GetSafeNormal2D()*Sign;
                    const FVector Rgt=Across[I]*Sign;
                    const FVector Foot=Point(I-Sign,R+Sign*57.,TopZ);
                    const FVector Centre=Foot+Up*244.;
                    B.Pole(Foot-Up*22.,Centre+Up*19.,4.5,3.1,Zinc,7);
                    B.Box(Centre,FVector(6.,65.,65.),Zinc,F);
                    auto Stamp=[&](double X,double H,double W,double Z,double Depth,FColor Colour)
                    {
                        const FVector P=Centre-F*Depth+Rgt*X+Up*H,U=Rgt*W,V=Up*Z;
                        B.Quad(P-U-V,P-U+V,P+U+V,P+U-V,Colour);
                    };
                    Stamp(0.,0.,31.5,31.5,3.32,White);
                    Stamp(0.,0.,30.2,30.2,3.65,Paint(0x164d91));
                    const FVector O=Centre-F*4.;
                    B.Tri(O-Rgt*27.-Up*22.,O+Up*25.,O+Rgt*27.-Up*22.,White);
                    for(int32 J=-2;J<=2;++J)Stamp(J*9.,-18.5,2.8,1.8,4.3,Iron);
                    Stamp(1.,8.1,2.6,2.8,4.51,Iron);
                    B.Pole(O+Up*4.-F*2.,O-Up*6.-F*2.,2.2,2.9,Iron,5);
                    for(double K:{-1.,1.}){
                        B.Pole(O-F*2.-Up*5.,O+Rgt*(6.7*K)-Up*15.-F*2.,1.8,1.4,Iron,5);
                        B.Pole(O-F*2.+Up*2.,O+Rgt*(6.8*K)-Up*3.-F*2.,1.45,1.14,Iron,5);
                    }
                    // A tactile warning surface at the lowered crossing edge.
                    for(int32 J=-1;J<=1;++J){
                        const double Offset=R+Sign*(34.+J*11.);
                        auto Corner=[&](int32 Step,double Width){
                            const FVector P=Point(I,Offset+Width,TopZ+2.82);
                            return P+(Point(I+Step,Offset+Width,TopZ+2.82)-P)*.482;
                        };
                        B.Quad(Corner(-1,-2.),Corner(1,-2.),Corner(1,2.),Corner(-1,2.),Paint(0xd3be87));
                    }
                }
            }
        }
        if(Ridge && !Tight)
        {
            const double Y=Red?457.:Right+36.;
            const FVector A=Point(I,Y,0.),C=Point(I+1,Y,0.);
            const double H=Red?139.:93.;
            B.Pole(A-Up*10.,A+Up*H,5.3,4.4,Iron,5);
            for(double Level:{H,H-37.,H-68.})B.Pole(A+Up*Level,C+Up*Level,3.5,3.5,Zinc,5);
            if(Red)
            {
                for(int32 K=1;K<6;++K)
                {
                    FVector M=A+(C-A)*(K/6.);
                    B.Pole(M+Up*16.,M+Up*H,1.8,1.8,Iron,4);
                }
            }
            if(I%12==1)B.Box(A+Up*(H-15.),FVector(11,11,17),White);
            if(Red && I%10==2)
            {
                const FVector Marker=Point(I,Left-17.,0.);
                B.Pole(Marker,Marker+Up*68.,5.,4.,White,6);
                B.Pole(Marker+Up*67.,Marker+Up*103.,4.,4.,Paint(0xe6b421),6,true);
                B.Pole(Marker+Up*83.,Marker+Up*91.,4.25,4.25,Iron,6);
            }
        }
        if (I%16==3 && !LoopSide && !Plaza && !Tight && !Mid)
        {
            const int32 Side=Red?1:(I%32==3?-1:1);
            const double EdgeY=Side>0?Right:Left;
            const double Shift=Red?421.:EdgeY+Side*(Upper?34.:83.);
            const FVector P=Point(I,Shift,-8.), In=-Side*Across[I];
            const FVector Q=P+Up*702.;
            B.Pole(P-Up*82.,P+Up*60.,13.,11.,Iron,7);
            B.Pole(P+Up*45.,Q,8.4,4.1,Iron,7);
            B.Pole(Q,Q+In*126.+Up*42.,4.4,3.,Zinc,6);
            B.Box(Q+In*143.+Up*42.,FVector(87.,31.,11.),Iron,In);
            B.Box(Q+In*143.+Up*35.,FVector(76.,26.,4.),White,In);
        }
        if(!Tight && (Zebra || S==Gate || S==Summit) && !LoopSide)
        {
            const FVector U=(Path[I+1]-Path[I-1]).GetSafeNormal();
            if (S==Gate || S==Summit)
            {
                for(int32 K=0;K<20;++K)
                {
                    const FVector Q=Point(I,Left+(K+.5)*(Right-Left)/20.,2.5);
                    B.Box(Q,FVector(23.,(Right-Left)/20.,.65),K%2?White:Iron,U);
                }
            }
            else if(Zebra)
            {
                // Interpolate both ends on the lane itself. On a 7% slope
                // a horizontal box would float at one end and sink at the other.
                auto PaintAt=[&](int32 J,double D){
                    const FVector O=Point(I,D,1.95);
                    return O+(Point(I+J,D,1.95)-O)*.57;
                };
                for(int32 K=-5;K<=5;++K){
                    const double D=K*54.;
                    B.Quad(PaintAt(-1,D-14.),PaintAt(1,D-14.),PaintAt(1,D+14.),PaintAt(-1,D+14.),White);
                }
            }
        }
        if (ReturnCity && I%32==8 && !Zebra)
        {
            const FVector P=Point(I,-423.,18.),U=(Path[I+1]-Path[I]).GetSafeNormal2D(),V=Across[I];
            B.Box(P+Up*43.,FVector(58.,53.,94.),Paint(0x334851),U);
            B.Box(P+Up*91.,FVector(61.,57.,6.),Paint(0x1b262d),U);
            B.Box(P+Up*73.+V*27.,FVector(39.,2.,16.),Paint(0x10181b),U);
            B.Box(P+Up*83.+V*28.,FVector(42.,7.,3.),Zinc,U);
            for(int32 J=-2;J<=2;++J)
                B.Box(P+Up*34.+V*27.+U*(J*10.3),FVector(2.,1.7,52.),Paint(0x52616b),U);
        }
        if(B.Points.Num()>85000)CommitCity(B,Mesh,Mat,0,true);
    }
    CommitCity(B,Mesh,Mat,0,true);
}
