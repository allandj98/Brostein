// Brostein, Tryvann. Post-skin finishing pass on the local DRV2 mesh.
// All displacements are in centimetres. Keep the rig's dimensions, IK,
// wheelbase, phase and user-selected colours. No extra mesh or material.
#pragma once

namespace BrosteinTryRider
{
    inline double Smooth01(double V)
    {
        V=std::clamp(V,0.,1.);
        return V*V*(3.-2.*V);
    }
    inline double Weight(const ADrivPawn& Rider)
    {
        double Hill=Rider.Metres;
        if(Rider.Tour.Active)
        {
            // Tours include the return over the car park in their OUTBOUND
            // path. Their final reverse path starts on a different mountain.
            if(Rider.bReturning) return 0.;
            Hill-=Rider.Tour.Climb();
            constexpr double BackJoin=FDrivValley::Finish+628.;
            if(Hill>FDrivValley::Finish)
                Hill=FDrivValley::Access+(BackJoin-Hill)*(Hill<BackJoin?FDrivValley::SummitLength/628.:1.);
        }
        else if(Rider.bValley) Hill-=Rider.Valley.Climb;
        else if(Rider.bFree)
        {
            // Holmenkollveien to Tryvann, initial 800 m shared with edge 4.
            if(Rider.Roam.Current!=28) return 0.;
            Hill=800.+(Rider.Roam.Reverse?Rider.RouteLength()-Hill:Hill);
        }
        else if(!Rider.IsTryvann()) return 0.;
        return Smooth01((Hill-1750.)/70.);
    }

    // Apply the climbing correction before the existing shoulder and wrist
    // solve. Never feed these visual offsets back to the integrator, camera,
    // drivetrain, cadence or ride journal. At a standstill the pose freezes.
    inline FDrivBodyDrive Posture(const FDrivBodyDrive& Source,double Blend)
    {
        FDrivBodyDrive Out=Source;
        if(Blend<=0.) return Out;
        const double Grade=Smooth01((Source.Slope-2.3)/7.6);
        const double Seated=Source.Climb*Grade;
        Out.Climb+=Blend*Seated*(.36+.38*Source.Press);
        Out.Tuck*=1.-.28*Blend*Seated;
        Out.Descent+=.18*Blend*Source.Descent*(1.-Source.Press);
        return Out;
    }

    // Work in bind space so seam and relief masks never swim over the body.
    // Only the full, signature-verified mesh is accepted. The immutable table
    // retains indices and coefficients only, no pointers into a ride.
    struct FPattern
    {
        struct FNode
        {
            int32 I,Left,Right,Low,High;
            float Offset,Breath,Load,Value,Silver;
        };
        struct FFoil { int32 I; float Value,Silver; };
        std::vector<FNode> Body,Jersey;
        std::vector<FFoil> Finish,Shell;

        explicit FPattern(const FDrivMotion& Clip)
        {
            constexpr double Tau=6.283185307179586;
            auto Bell=[](double X){return std::exp(-X*X);};
            auto Material=[&](int32 Start,int32 Stop,auto Emit)
            {
                std::vector<bool> Picked(Clip.Shirt,false);
                for(int32 F=Start;F<Stop;++F)
                {
                    const int32 I=int32(Clip.Index(F));
                    if(Picked[I])continue;
                    Picked[I]=true;
                    const auto* A=Clip.Samples+9*I;
                    const auto* Colour=Clip.RGB+3*I;
                    Emit(I,FVector(.01*FDrivMotion::Coord(A),.01*FDrivMotion::Coord(A+2),
                        .01*FDrivMotion::Coord(A+4)),Colour);
                }
            };
            auto Woven=[&](int32 Start,int32 Span,int32 Last,int32 Row,int32 Q,
                           double Offset,double Load,double Value,double Silver)
            {
                const auto At=[&](int32 R,int32 X)
                {
                    return int32(Clip.Index(Start+6*(std::min(Last-1,R)*Span+(X+Span)%Span)+(R==Last?2:0)));
                };
                Body.push_back({At(Row,Q),At(Row,Q-1),At(Row,Q+1),At(Row-1,Q),At(Row+1,Q),
                    float(Offset),0.f,float(Load),float(Value),float(Silver)});
            };

            // Bib panels run from the lumbar edge around each hip. Keep the
            // central saddle seam, waistband boundary and inner thigh intact.
            for(int32 R=1;R<16;++R)for(int32 Q=1;Q<32;++Q)
            {
                const double U=std::abs(Q-16.);
                if(U>11.)continue;
                const double Side=Q<16?1.:-1.;
                const double Join=Bell((U-5.9-.085*(R-8.))/.57);
                const double Back=Bell((R-7.)/6.7)*Bell((U-3.8)/4.1);
                const double Pull=Bell((R-4.4-.27*U)/1.41)*Back;
                const double Fold=Bell((R-11.8+.29*U)/.92)*Back;
                const double Piping=Join*Bell((R-8.)/7.);
                const double Value=1.+.12*Back-.28*Pull-.23*Fold-.18*Piping-.14*Bell((R-14.)/1.4);
                Woven(93378,32,16,R,Q,.09*Piping-.11*Fold-.13*Pull+.07*Back,
                    Side*(.17*Pull+.045*Back),Value,.104*Piping);
            }
            for(int32 S=0;S<2;++S)
            {
                const double Side=S?1.:-1.;
                const int32 Leg=96774+10938*S,Arm=102054+10938*S;
                const int32 Shoe=86898+3240*S;
                for(int32 R=2;R<38;++R)for(int32 Q=0;Q<22;++Q)
                {
                    const double A=Tau*Q/22.;
                    const double Out=-Side*std::sin(A),Rear=std::cos(A);
                    const double Facing=Smooth01((Rear+.17)*1.16);
                    // Model the groove between the calf heads, the edge of
                    // the soleus, popliteal crease and taut Achilles tendon.
                    const double Pit=Facing*Bell((R-17.1-.35*Out)/1.49);
                    const double Twin=Facing*Bell((R-22.3-.63*Out)/2.15);
                    const double Split=Twin*Bell((Out-.04)/.21);
                    const double Soleus=Bell((R-24.)/2.57)*Bell((Out-.9)/.31);
                    const double Tendon=Facing*Bell((R-32.8)/3.35)*Bell(Out/.28);
                    const double Rib=Bell((R-33.)/3.5)*std::cos(8.*A);
                    const double Hem=Bell((R-7.1)/.8)*Facing;
                    const double Inside=Smooth01(-Out)*Bell((R-5.)/6.5);
                    const double LegPanel=Bell((Out-.751)/.114)*Facing*Bell((R-4.6)/2.5);
                    Woven(Leg,22,40,R,Q,.105*Twin-.128*Split+.076*Soleus-.083*Pit+
                        .063*Tendon+.024*Rib-.10*Hem,.092*Side*(Twin+.58*Soleus),
                        1.-.178*Pit-.149*Split+.046*Twin-.11*Hem+.049*Rib-.23*Inside-.06*Tendon,
                        .155*LegPanel);
                }
                for(int32 R=2;R<=27;++R)for(int32 Q=0;Q<18;++Q)
                {
                    const double A=Tau*Q/18.;
                    const double Rear=std::cos(A),Out=-Side*std::sin(A);
                    const double Cap=Smooth01(Out+.3)*Bell((R-4.6)/2.41);
                    const double Elbow=Smooth01(Rear+.35)*Bell((R-21.)/1.2);
                    const double Tuck=Smooth01(-Rear+.18)*Bell((R-21.)/1.45);
                    const double Cuff=Bell((R-13.8+.23*Rear)/.76);
                    const double Triceps=Smooth01(.31+Rear)*Bell((R-7.)/2.44);
                    Woven(Arm,18,32,R,Q,.073*Cap+.103*Triceps-.076*Cuff-.062*Tuck+.067*Elbow,
                        -.045*Side*Triceps,1.-.23*Tuck+.042*Cap-.115*Cuff-.06*Elbow,0.);
                }
                // Moulded heel cup and reflective strip. Sole, cleat, pedal
                // spindle and hand grip retain every original coordinate.
                for(int32 R=1;R<10;++R)for(int32 Q=0;Q<14;++Q)
                {
                    const double Wall=std::abs(std::sin(Tau*Q/14.));
                    const double Heel=Bell((R-1.55)/1.21);
                    const double Strap=Bell((R-4.9)/.7)*Wall;
                    Woven(Shoe+1392,14,10,R,Q,.102*Heel*Wall+.067*Strap,0.,
                         1.-.29*Heel-.10*Strap-.09*Bell((R-8.)/.9),.214*Heel*Wall);
                }
                // Anodised spoke bed and a fine unpainted brake-side lip.
                for(int32 Q=0;Q<88;++Q)for(int32 R:{0,1,3,6,9,13,16,19,21})
                {
                    const int32 I=int32(Clip.Index(16674*S+6*(88*R+Q)));
                    const int32 E=std::min(22-R,R);
                    Finish.push_back({I,E==0?.79f:E==1?.87f:E==3?1.18f:.93f,E==6?.165f:0.f});
                }
            }
            Material(65718,86898,[&](int32 I,FVector Pt,const uint8* RGB)
            {
                const double Y=std::abs(Pt.Y+1.20);
                const double Lower=Smooth01((153.1-Pt.Z)/4.8);
                const double Crown=Bell((Y-4.75)/1.24)*Smooth01((Pt.Z-151.)/2.9);
                const double Inset=RGB[1]<48?.68:1.-.20*Lower-.19*Crown;
                const double Bead=Bell((Pt.Z-150.45)/.41)*Smooth01((31.-Pt.X)/5.)*Smooth01((Y-2.3)/.8);
                Shell.push_back({I,float(Inset),float(.35*Bead)});
            });
            // A narrow bevel on the stays and the rear edge of the
            // seatpost, with restrained occlusion where they meet the hub.
            Material(33348,39132,[&](int32 I,FVector Pt,const uint8*)
            {
                const auto* A=Clip.Samples+9*I+6;
                const double NZ=FDrivMotion::Normal(A+2)/127.;
                const double NX=FDrivMotion::Normal(A)/127.;
                const double Side=FDrivMotion::Normal(A+1)/127.;
                const double Rim=Bell((std::abs(Side)-.68)/.164)*Smooth01(.60-.79*NX);
                const double Heel=Bell((Pt.Z-33.)/4.3);
                Finish.push_back({I,float(.94+.112*NZ-.165*Heel),float(.128*Rim)});
            });
            Material(51798,55050,[&](int32 I,FVector Pt,const uint8* RGB)
            {
                const double Side=Smooth01((std::abs(Pt.Y)-4.9)/1.43);
                Finish.push_back({I,float(.76+.29*Side),float((RGB[0]>60?.18:.047)*Side)});
            });
            // Skinned jersey grid. Restrict the relief to the rear panels.
            // Keep the zip and existing logos attached to the original grid.
            for(int32 R=4;R<=79;++R)for(int32 Q=28;Q<=100;++Q)
            {
                const int32 Row=R/4;
                const auto Rise=[&](int32 K){
                    const int32 I=int32(Clip.Index(Clip.Split+6*32*K))-int32(Clip.Shirt);
                    return 1.-FDrivMotion::Real(Clip.UV+8*I+4);
                };
                const double V=Rise(Row)+(Rise(Row+1)-Rise(Row))*(R%4)*.25;
                const double X=(Q-64.)/32.,U=std::abs(X);
                const double Side=Smooth01((U-.13)/.46);
                const double Scapula=Bell((U-.432)/.264)*Bell((V-.71-.10*U)/.153);
                const double Spine=Bell(X/.113)*Bell((V-.765)/.103);
                const double Gusset=Bell((U-.786-.097*std::sin(V*5.8))/.035);
                const double Dart=Bell((V-.765+.225*U*U)/.018)*Side;
                const double Wrinkle=Side*Bell((V-.402)/.183)*
                   std::sin(69.*V-11.*U+1.6*std::sin(4.27*X+5.21*V));
                const double Lip=Bell((V-.321-.007*std::cos(13.9*X))/.010)*Smooth01((.69-U)/.103);
                const double Shadow=Bell((V-.341)/.017)*Smooth01((.69-U)/.09);
                const double Press=Bell((U-.239)/.016)*Smooth01((.326-V)/.035);
                const double Hem=Bell((V-.045)/.012);
                const double Mid=Smooth01((1.12-U)/.17)*Smooth01((V-.018)/.06)*Smooth01((.953-V)/.095);
                const double Fold=.187*Scapula-.182*Spine+.114*Gusset-.11*Dart+.143*Wrinkle+
                    .123*Lip-.103*Shadow-.14*Press+.081*Hem;
                const double Shade=1.+Mid*(.042*Scapula-.083*Spine-.196*Gusset-.129*Dart+
                    .049*Wrinkle+.079*Lip-.30*Shadow-.17*Press-.126*Hem);
                if(Mid>.001)
                {
                    const int32 J=R*128+Q;
                    Jersey.push_back({6*J,6*(J-1),6*(J+1),6*(J-128),6*(J+128),
                        float(Mid*Fold),float(.067*Mid*Wrinkle),
                        float(.094*Mid*Scapula*(X<0.?1.:-1.)),float(Shade),float(Mid*(.148*Lip+.09*Dart))});
                }
            }
        }
    };

    inline bool Apply(FDrivRiders& Rig,double Blend,double Cycle,const FDrivBodyDrive& Effort,
                      double RollDegrees,TArray<FColor>* Finish)
    {
        if(Rig.Clip.Verts!=23563 || Rig.Clip.Split!=118650 ||
           !Rig.RoadBike.CanPark(Rig.Positions[0].Num(),Rig.Indices[0].Num())) return false;
        // bFirst warms the coefficients during level loading.
        static const FPattern Mask(Rig.Clip);
        if(Blend<=0.)return false;
        Finish[0]=Rig.Kit[0][0];
        Finish[1]=Rig.Kit[0][1];
        const double Breath=std::sin(Effort.Phase)*(.25+.75*Effort.Strain);
        const double Loaded=Effort.Press*std::sin(6.283185307179586*Cycle-.49);
        const auto Dye=[&](FColor& C,double Value,double Trim)
        {
            const double Gain=1.+Blend*(Value*(1.-Trim)-1.);
            const auto Ink=[&](uint8 A,double B){return uint8(std::clamp(.5+A*Gain+B*Trim*Blend,0.,255.));};
            C=FColor(Ink(C.R,205.),Ink(C.G,217.),Ink(C.B,224.),C.A);
        };
        const auto FinishCloth=[&](int32 J,const std::vector<FPattern::FNode>& Patch)
        {
            auto& P=Rig.Positions[J];auto& N=Rig.Normals[J];auto& DyeSet=Finish[J];
            const auto At=[&](int32 ID){return J?Rig.Indices[1][ID]:ID;};
            for(const auto& A:Patch)
            {
                const int32 I=At(A.I);
                P[I]=P[I]+N[I]*(Blend*(A.Offset+Breath*A.Breath+Loaded*A.Load));
                Dye(DyeSet[I],A.Value,A.Silver);
            }
            for(const auto& A:Patch)
            {
                auto& Normal=N[At(A.I)];
                const FVector Across=P[At(A.Right)]-P[At(A.Left)];
                const FVector Along=P[At(A.High)]-P[At(A.Low)];
                const FVector Surface=FVector::CrossProduct(Across,Along).GetSafeNormal();
                const double Sign=FVector::DotProduct(Surface,Normal)<0.?-1.:1.;
                Normal=(Normal+Surface*(Blend*Sign*.83)).GetSafeNormal();
            }
        };
        FinishCloth(0,Mask.Body);
        if(Rig.Style.Persona==1)Rig.Style.AdjustCuff(Rig.Positions,Rig.Normals);
        if(Rig.Style.Enabled && Rig.Style.Persona==0 && Rig.Indices[1].Num()==128*88*6)
            FinishCloth(1,Mask.Jersey);
        for(const auto& V:Mask.Finish)Dye(Finish[0][V.I],V.Value,V.Silver);
        if(Rig.Style.Persona==0 && Rig.Style.Helmet<10)
            for(const auto& V:Mask.Shell)Dye(Finish[0][V.I],V.Value,V.Silver);

        // Compute each rolling tyre's contact patch after steering and lean.
        // Unreal roll is positive when the right side drops. Project along
        // the road normal in bicycle space. A continuous 2.4 mm deflection
        // avoids alternating between two points on the 88-segment tyre.
        const double Roll=RollDegrees*.017453292519943295;
        const FVector Up(0.,-std::sin(Roll),std::cos(Roll));
        auto& P=Rig.Positions[0];
        for(int32 I=0;I<int32(Rig.Clip.Front);++I)
        {
            if(P[I].Z>2.6)continue;
            const double Height=FVector::DotProduct(P[I],Up);
            if(Height>=2.4)continue;
            const double Press=Smooth01((2.4-Height)/2.2);
            const double H=std::max(0.,Height-.24);
            P[I]=P[I]+Up*((.078+H-Height)*Press*Blend);
            Dye(Finish[0][I],1.-.55*Press,0.);
        }
        return true;
    }
}
