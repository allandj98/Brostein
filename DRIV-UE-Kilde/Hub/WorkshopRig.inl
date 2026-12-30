#pragma once
// Model.Sample(0.,0.,0.f,0.f) provides the immutable reference pose. P, N and
// Indices are independent copies. The bike, crank and pedals stay on the stand.
namespace WorkshopRig
{
    struct FBasis
    {
        FVector X, Y, Z;
        explicit FBasis(double Pitch)
            : X(0.,-std::cos(Pitch),std::sin(Pitch)), Y(1.,0.,0.),
              Z(0.,std::sin(Pitch),std::cos(Pitch)) {}
        FVector Apply(const FVector& A) const { return X*A.X+Y*A.Y+Z*A.Z; }
    };

    static double Ease(double T)
    {
        T=std::clamp(T,0.,1.);
        return T*T*(3.-2.*T);
    }

    static FVector Joint(FVector A,FVector B,FVector Pole,double Upper,double Lower)
    {
        const double Length=std::max(.001,(B-A).Size());
        const FVector Axis=(B-A)/Length;
        const FVector Out=(Pole-Axis*FVector::DotProduct(Pole,Axis)).GetSafeNormal();
        // If a tall profile reaches the end of the tool stroke, split any
        // extra reach between the two bones rather than detaching a glove.
        const double Span=std::clamp(Length,std::abs(Upper-Lower)+.001,Upper+Lower-.001);
        const double Along=.5*(Span+(Upper*Upper-Lower*Lower)/Span);
        return A+Axis*(Along+(Length-Span)*.5)+Out*std::sqrt(std::max(0.,Upper*Upper-Along*Along));
    }

    static void Pose(const FDrivRiders& Model,FVector Hip,double Bend,FVector Left,
                     FVector Right,double Nod,bool Pumping,TArray<FVector> (&P)[2],
                     TArray<FVector> (&N)[2],TArray<int32> (&Indices)[2],
                     const FVector* FittingAnkle=nullptr,double WristAngle=0.)
    {
        const FDrivMotion& Clip=Model.Clip;
        if(Clip.Verts!=23563 || Clip.Split!=118650 || Clip.Shirt!=22804 || !Clip.Faces) return;
        // Outfit binding can remove the original visor/helmet faces and add
        // entirely new ones. Use the DRV2 layout only to identify skin weights.
        for(int32 Section=0;Section<2;++Section)
        {
            if(P[Section].Num()!=Model.Positions[Section].Num()) P[Section]=Model.Positions[Section];
            if(N[Section].Num()!=Model.Normals[Section].Num()) N[Section]=Model.Normals[Section];
            if(Indices[Section].Num()!=Model.Indices[Section].Num()) Indices[Section]=Model.Indices[Section];
        }
        const auto Id=[&](int32 Corner){ return int32(Clip.Index(Corner)); };
        const auto RingId=[&](int32 First,int32 Sides,int32 Rows,int32 Row,int32 Column)
        {
            return Id(First+6*(Sides*std::min(Row,Rows-1)+Column)+(Row==Rows?2:0));
        };
        const auto& Source=Model.Positions[0];
        const auto& Normals=Model.Normals[0];
        const FVector Hinge(-26.,-.3,101.6);
        const FBasis Torso(Bend),Head(Nod),Turn(0.);
        const auto Spine=[&](const FVector& V){ return Hip+Torso.Apply(V-Hinge); };
        for(int32 I=0;I<P[1].Num();++I)
        {
            P[1][I]=Spine(Model.Positions[1][I]);
            N[1][I]=Torso.Apply(Model.Normals[1][I]);
        }
        for(int32 K=93378;K<96450;++K)
        {
            const int32 I=Id(K);
            P[0][I]=Spine(Source[I]);
            N[0][I]=Torso.Apply(Normals[I]);
        }
        // The first neck ring is already fitted to the rider's reach and
        // height. Use it as the hinge for glasses, hair, head and helmet.
        FVector Neck=FVector::ZeroVector;
        for(int32 K=0;K<18;++K) Neck=Neck+Source[RingId(96450,18,3,0,K)]/18.;
        const FVector Pivot=Spine(Neck);
        const auto OrientHead=[&](int32 I)
        {
            P[0][I]=Pivot+Head.Apply(Source[I]-Neck);
            N[0][I]=Head.Apply(Normals[I]);
        };
        for(int32 K=55050;K<86898;++K) OrientHead(Id(K));
        const int32 Portrait=Model.Style.WorkshopHead();
        if(Portrait>0) for(int32 I=Portrait;I<Source.Num();++I) OrientHead(I);
        for(int32 Row=0;Row<=3;++Row) for(int32 K=0;K<18;++K)
        {
            const int32 I=RingId(96450,18,3,Row,K);
            const double T=Ease(Row/3.);
            OrientHead(I);
            P[0][I]=Spine(Source[I])*(1.-T)+P[0][I]*T;
            N[0][I]=(Torso.Apply(Normals[I])*(1.-T)+N[0][I]*T).GetSafeNormal();
        }

        // Each ring keeps its sampled cross-section, including the selected
        // kit, build and muscle relief. Blend the axes around knees and elbows.
        const auto Limb=[&](int32 First,int32 Rows,int32 Sides,int32 Mid,
                             const FVector& End,const FVector& Pole,bool Leg)
        {
            FVector Rest[41],Guide[41];
            for(int32 R=0;R<=Rows;++R)
            {
                Rest[R]=FVector::ZeroVector;
                for(int32 K=0;K<Sides;++K)
                    Rest[R]=Rest[R]+Source[RingId(First,Sides,Rows,R,K)]/double(Sides);
            }
            const FVector A=Spine(Rest[0]);
            const double L1=(Rest[Mid]-Rest[0]).Size(), L2=(Rest[Rows]-Rest[Mid]).Size();
            const FVector B=Joint(A,End,Pole,L1,L2);
            const FVector From1=(Rest[Mid]-Rest[0]).GetSafeNormal();
            const FVector From2=(Rest[Rows]-Rest[Mid]).GetSafeNormal();
            const FVector To1=(B-A).GetSafeNormal(),To2=(End-B).GetSafeNormal();
            for(int32 R=0;R<=Rows;++R)
            {
                const double T=R<=Mid ? (Rest[R]-Rest[0]).Size()/std::max(.001,L1)
                                      : (Rest[R]-Rest[Mid]).Size()/std::max(.001,L2);
                Guide[R]=R<=Mid ? A+(B-A)*T : B+(End-B)*T;
            }
            for(int32 R=0;R<=Rows;++R)
            {
                const double T=Ease((R-Mid+3.)/6.);
                const double Weight=Ease(R/(Leg?3.:2.5));
                const FVector Centre=std::abs(R-Mid)<=2?
                    Guide[R]*.55+(Guide[R-1]+Guide[R+1])*.225:Guide[R];
                const FVector From=Turn.Apply((From1*(1.-T)+From2*T).GetSafeNormal());
                const FVector To=(To1*(1.-T)+To2*T).GetSafeNormal();
                const FVector Axis=FVector::CrossProduct(From,To);
                const double Denominator=std::max(.000001,1.+FVector::DotProduct(From,To));
                const auto Rotate=[&](const FVector& Local)
                {
                    const FVector V=Turn.Apply(Local);
                    const FVector Cross=FVector::CrossProduct(Axis,V);
                    return V+Cross+FVector::CrossProduct(Axis,Cross)/Denominator;
                };
                for(int32 K=0;K<Sides;++K)
                {
                    const int32 I=RingId(First,Sides,Rows,R,K);
                    const FVector Target=Centre+Rotate(Source[I]-Rest[R]);
                    P[0][I]=Spine(Source[I])*(1.-Weight)+Target*Weight;
                    N[0][I]=(Torso.Apply(Normals[I])*(1.-Weight)+Rotate(Normals[I])*Weight).GetSafeNormal();
                }
            }
            return Rest[Rows];
        };
        for(int32 Side=0;Side<2;++Side)
        {
            const double S=Side?1.:-1.;
            const FVector Grip=Side?Right:Left;
            const FVector GripRest(54.,S*19.65,85.7);
            const int32 Arm=102054+10938*Side;
            // The hand closes over the dial. Move the IK wrist pivot with
            // the glove while the fingers roll it through a short arc.
            const FBasis Palm(FittingAnkle && Side?WristAngle:0.);
            const FVector Wrist=Grip+Palm.Apply(FVector(49.5,S*19.8,90.8)-GripRest);
            Limb(Arm,32,18,21,Wrist,FVector(.72*S,1.,-.13),false);
            for(int32 K=Arm+3456;K<Arm+5658;++K)
            {
                const int32 I=Id(K);
                P[0][I]=Grip+Palm.Apply(Source[I]-GripRest);
                N[0][I]=Palm.Apply(Normals[I]);
            }
            const FVector Ankle=FittingAnkle?
                (Side?*FittingAnkle:FVector(Hip.X-14.,31.,3.98)):
                FVector(Hip.X+(Pumping?12.:18.)*S,Pumping?12.:55.,
                        (Pumping?2.25:.53)+(Side?3.20:3.45));
            const FVector ShoeRest=Limb(96774+10938*Side,40,22,16,Ankle,FVector(.38*S,-1.,0.),true);
            const FBasis Shoe(Side?.115:.252);
            // The first 360 corners in each shoe group belong to the pedal.
            for(int32 K=87258+3240*Side;K<90138+3240*Side;++K)
            {
                const int32 I=Id(K);
                // The close-up uses a separate hollow shoe and sock. Collapse
                // just the original right shoe, leaving the pedal on its crank.
                P[0][I]=FittingAnkle && Side?Ankle:Ankle+Shoe.Apply(Source[I]-ShoeRest);
                N[0][I]=Shoe.Apply(Normals[I]);
            }
        }
        // Reproject the zipper, sleeve stripes, hem and collar onto the posed
        // surfaces through the same barycentric anchors as the cycling model.
        Model.Style.WorkshopTrim(P,N);
    }
}
