// Included by DrivAutumn.cpp. Every plant has a fixed orientation in world
// space. Overlapping branch fans produce parallax and perforated shadows as
// the viewpoint changes. Vertex alpha measures flexibility for the wind shader.
struct FLeafLayer
{
    TArray<FVector> P,N;
    bool bOmit=false;
    TArray<FVector2D> UV;
    TArray<FColor> C;
    TArray<int32> Index;

    void Draw(UProceduralMeshComponent* Parent, UMaterialInterface* Material, float Limit)
    {
        if (Index.IsEmpty()) return;
        // Separate components let the renderer cull each short roadside strip
        // independently. All plants in one strip share a single draw section.
        UProceduralMeshComponent* Part=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
        Part->SetupAttachment(Parent);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetMaterial(0,Material);
        Part->SetCullDistance(Limit);
        const TArray<FProcMeshTangent> Tangents;
        Part->CreateMeshSection(0,P,Index,N,UV,C,Tangents,false);
        Part->RegisterComponent();
        P.Reset(); N.Reset(); C.Reset(); UV.Reset(); Index.Reset();
    }

    void Fan(const FVector& A,const FVector& B,const FVector& Rise,int32 Tile,
             FColor Tint,double Wind)
    {
        if (bOmit) return;
        // UV islands include a transparent gutter for texture filtering.
        const double U=(Tile%4)*.25, V=(Tile/4)*.25;
        constexpr double Lo=.002, Hi=.248;
        const FVector Axis=(B-A).GetSafeNormal();
        const FVector Crown=ZAxis*(Tile>=8 && Tile!=11?2.10:1.32);
        const FVector L=(Crown-Axis*.55).GetSafeNormal();
        const FVector R=(Crown+Axis*.55).GetSafeNormal();
        const int32 I=P.Num();
        P.Add(A); P.Add(B); P.Add(B+Rise); P.Add(A+Rise);
        N.Add(L); N.Add(R); N.Add(R); N.Add(L);
        UV.Emplace(U+Lo,V+Hi); UV.Emplace(U+Hi,V+Hi);
        UV.Emplace(U+Hi,V+Lo); UV.Emplace(U+Lo,V+Lo);
        FColor Root=Tone(Tint,.68), Tip=Tone(Tint,1.12);
        Root.A=0; Tip.A=Byte(255.*Wind);
        C.Add(Root); C.Add(Root); C.Add(Tip); C.Add(Tip);
        Index.Add(I); Index.Add(I+2); Index.Add(I+1);
        Index.Add(I); Index.Add(I+3); Index.Add(I+2);
    }

    // A single bent lateral shoot. Endpoints hug the branch axis and
    // the colour and wind gradient run from bole to tip. Atlas tile 3.
    void Bough(const FVector& Joint,const FVector& Tip,const FVector& Plume,FColor Tint)
    {
        if (bOmit) return;
        const int32 I=P.Num();
        const FVector Radial=(Tip-Joint).GetSafeNormal();
        const FVector A=Joint-Radial*(Plume.Size()*.067);
        const FVector B=Tip-ZAxis*(Plume.Size()*.08);
        const FVector BaseNormal=(ZAxis+Radial*.11).GetSafeNormal();
        const FVector TipNormal=(ZAxis+Radial*.39).GetSafeNormal();
        const FVector RootSpread=Plume*.41, TopSpread=Plume*.54;
        P.Add(A-RootSpread); P.Add(A+RootSpread);
        P.Add(B-TopSpread); P.Add(B+TopSpread);
        FColor Root=Tone(Tint,.91), Light=Tone(Tint,1.09);
        Root.A=15; Light.A=112;
        C.Add(Root); C.Add(Root); C.Add(Light); C.Add(Light);
        N.Add(BaseNormal); N.Add(BaseNormal); N.Add(TipNormal); N.Add(TipNormal);
        UV.Emplace(.753,.247); UV.Emplace(.753,.003);
        UV.Emplace(.997,.247); UV.Emplace(.997,.003);
        Index.Add(I); Index.Add(I+1); Index.Add(I+2);
        Index.Add(I+1); Index.Add(I+3); Index.Add(I+2);
    }

    void Spray(const FVector& Root,const FVector& Tip,const FVector& Lift,
               const FVector& Curve,int32 Tile,FColor Tint,double Wind)
    {
        if (bOmit) return;
        // Two articulated spans let the branch droop and curl naturally.
        // The lighter tips turn towards the sky at the end of the stem.
        const int32 Base=P.Num();
        for (int32 K=0; K<3; ++K)
        {
            const double V=(Tile/4)*.25, U=(Tile%4)*.25+.003+.122*K;
            const FVector Centre=Root+(Tip-Root)*(K==0?-.045:.5*K)+(K==1?Curve:FVector::ZeroVector);
            // Constrict the free end around the slender twig. At the root,
            // overlap the joint slightly so the atlas gutter does not form
            // a gap between the stem and its branches.
            const FVector Span=Lift*(K==1?.64:(K==0?.39:.245));
            const FVector N1=(ZAxis+(Tip-Root).GetSafeNormal()*(.14*K)).GetSafeNormal();
            const FVector N2=(N1+Lift.GetSafeNormal()*.19).GetSafeNormal();
            FColor Dark=Tone(Tint,.84+.08*K), Light=Tone(Tint,.95+.092*K);
            Dark.A=Light.A=Byte(K*127.*Wind);
            P.Add(Centre-Span); P.Add(Centre+Span);
            UV.Emplace(U,V+.247); UV.Emplace(U,V+.003);
            N.Add(N1); N.Add(N2); C.Add(Dark); C.Add(Light);
            if (K>0)
            {
                const int32 I=Base+2*K;
                Index.Add(I-2); Index.Add(I-1); Index.Add(I);
                Index.Add(I-1); Index.Add(I+1); Index.Add(I);
            }
        }
    }

    // An individual spray is laid along a real limb. Its two ends have
    // unequal axes and radii, with the free edge turned towards daylight.
    // The stem sits inside the lower atlas margin and shares the branch joint.
    void LeafSpray(const FVector& Root,const FVector& End,const FVector& Cross,
                   double Roll,int32 Tile,FColor Tint,double Wind)
    {
        if (bOmit) return;
        const int32 I=P.Num();
        const FVector Reach=End-Root;
        const FVector Across=Cross.GetSafeNormal();
        const FVector Out=Reach.GetSafeNormal();
        const FVector Foot=Root-Reach*.065;
        const FVector Axis=(Across+Out*(Roll*.37)).GetSafeNormal();
        const FVector Wide=Axis*Cross.Size()*(1.+.18*Roll);
        const FVector Normal=ZAxis*1.48+Out*.37;
        P.Add(Foot-Cross*.83); P.Add(Foot+Cross*.83);
        P.Add(End-Wide-Reach*(Roll*.12)); P.Add(End+Wide+Reach*(Roll*.12));
        N.Add((Normal-Across*.24).GetSafeNormal());
        N.Add((Normal+Across*.24).GetSafeNormal());
        N.Add((Normal-Axis*.55+Out*.26).GetSafeNormal());
        N.Add((Normal+Axis*.55+Out*.26).GetSafeNormal());
        const double U=(Tile%4)*.25;
        UV.Emplace(U+.003,.497); UV.Emplace(U+.247,.497);
        UV.Emplace(U+.003,.253); UV.Emplace(U+.247,.253);
        FColor Inner=Tone(Tint,.79), Edge=Tone(Tint,1.08);
        Inner.A=Byte(13.*Wind); Edge.A=Byte(255.*Wind);
        C.Add(Inner); C.Add(Inner); C.Add(Edge); C.Add(Edge);
        Index.Add(I); Index.Add(I+3); Index.Add(I+1);
        Index.Add(I); Index.Add(I+2); Index.Add(I+3);
    }

    void LeafFork(const FVector& Root,double Radius,double Height,double Yaw,
                  int32 Tile,FColor Tint,int32 Count,double Wind,const FVector& Sweep)
    {
        // Build a loose tapering volume instead of two symmetric folds.
        // Each shoot leaves the same stem at a slightly different height.
        const int32 Shoots=2*Count;
        const bool Bush=Tile==7;
        const FVector Rise=ZAxis*Height+Sweep;
        for (int32 J=0;J<Shoots;++J)
        {
            const double A=Yaw+2.39996*J;
            const double F=std::sin(A*3.173+.7*Yaw);
            const double HeightScale=J==0?1.05:(Bush?.80:.91)+F*.156;
            const FVector Offset=Direction(A)*(Radius*(J==0?.21:.56+.12*F));
            const FVector Spread=Direction(A+1.57)*(Radius*(Bush?.75:.70)*(1.+.16*F));
            const FVector Origin=Root+Rise*(.054*(J%3));
            LeafSpray(Origin,Root+Rise*HeightScale+Offset,Spread,F,Tile,
                      Tone(Tint,.976+.075*F),Wind);
        }
    }

    void CopseCrown(const FVector& Base,const FVector& Stem,double Radius,
                    double Angle,FColor Tint,bool Birch)
    {
        if (bOmit) return;
        const double Height=Stem.Size();
        // The surrounding tree line uses sixteen radial shoots rather
        // than several intersecting silhouettes of an entire birch.
        for (int32 J=0;J<16;++J)
        {
            const double F=J/16., A=Angle+2.39996*J;
            const double Q=std::sin(A*2.67+Angle);
            const double Branch=(Birch?.275:.248)+.48*F+.027*Q;
            const double Reach=Radius*(.70-.37*F)*(.92+.19*Q);
            const FVector End=Base+Stem*(Branch+.236+.021*Q)+Direction(A)*Reach;
            const FVector Width=Direction(A+1.54)*(Radius*(.357-.103*F));
            const FColor Shade=Tone(Tint,.811+.268*F+.105*Q);
            LeafSpray(Base+Stem*Branch,End,Width,Q,6,Shade,.49+.19*F);
            if (Birch && J%4==0)
            {
                const FVector Joint=Base+Stem*Branch;
                const FVector Fork=Joint+(End-Joint)*.74;
                LeafSpray(Fork,Fork+Direction(A+.53)*(Reach*.63)-ZAxis*(Height*.155),
                          Width*.81,-Q,6,Tone(Shade,1.09),.72);
            }
        }
    }

    void Foliage(const FVector& Root,double HalfWidth,double Height,double Heading,
                 int32 Tile,FColor Colour,int32 Count,double Wind,
                 const FVector& Sweep=FVector::ZeroVector)
    {
        if (bOmit) return;
        if (Tile==6 || Tile==7)
        {
            LeafFork(Root,HalfWidth,Height,Heading,Tile,Colour,Count,Wind,Sweep);
            return;
        }
        if (Tile<3)
        {
            // No two surfaces share a straight, full-height intersection.
            // The leader keeps its stem. Two shorter, staggered sprays
            // start inside it and bow outwards, each on its own axis.
            // Wind follows height on the common trunk.
            const FVector Tree=ZAxis*Height+Sweep;
            const double Twist=std::sin(Heading*3.41);
            for (int32 J=0;J<(Count==1?2:3);++J)
            {
                const double Angle=Heading+J*1.083+.114*J*Twist;
                const FVector Axis=Direction(Angle), Across=Direction(Angle+Circle*.25);
                const double Bias=std::sin(Angle*4.73);
                const int32 Kind=J==2?(Tile+1)%3:Tile;
                const double Centre=Kind*.25+.125;
                const double Bottom=J==0?0.:(J==1?.114:.246)+Bias*.039;
                const double Top=J==0?1.:(J==1?.922:.814)+Bias*.041;
                const double Width=HalfWidth*(.96-.064*J+.089*Bias);
                const double Bow=Width*(J==0?.052:(J==1?-.305:.354));
                const int32 Start=P.Num();
                for (int32 K=0;K<3;++K)
                {
                    const double T=K==0?0.:(K==2?1.:.507+.072*Bias);
                    const double Altitude=Bottom+(Top-Bottom)*T;
                    const double Side=K==1?Bow:(K==2?-.18*Bow:0.);
                    const FVector Joint=Root+Tree*Altitude+Across*Side;
                    const double Roll=K==1?.137*Bias:(K==0?.023:-.108*Twist);
                    const FVector Reach=(Axis+ZAxis*Roll+Across*(.133*Bias*T))*(Width*.87);
                    const FVector Normal=ZAxis+Across*(K==1?.12*Bias:.0);
                    FColor ToneAtHeight=Tone(Colour,.907+.216*Altitude+.037*Bias);
                    ToneAtHeight.A=Byte(255.*Wind*Altitude);
                    for (int32 Sign=-1;Sign<=1;Sign+=2)
                    {
                        P.Add(Joint+Reach*double(Sign));
                        UV.Emplace(Centre+Sign*(.123*.87),.248-.246*T);
                        N.Add((Normal+Axis*(Sign*.31)).GetSafeNormal());
                        C.Add(ToneAtHeight);
                    }
                    if (K>0)
                    {
                        const int32 I=Start+2*K;
                        Index.Add(I-2); Index.Add(I+1); Index.Add(I-1);
                        Index.Add(I-2); Index.Add(I); Index.Add(I+1);
                    }
                }
            }
            return;
        }
        // For a two-plane tree, use the same eight triangles across four
        // directions. The first pair shares the trunk. Shorter angled
        // crowns start on the stem at different heights to interrupt the
        // straight edge visible when looking along either primary plane.
        if (Tile==4 || Tile==5)
        {

            for (int32 K=0; K<4; ++K)
            {
                const double Angle=Heading+Circle*.25*(K%2)+(K>1?.79:0.);
                const double Vary=std::sin(Angle*3.19);
                const FVector Dir=Direction(Angle), Cross=Direction(Angle+Circle*.25);
                const double Wide=HalfWidth*(K<2?.97:.70)*(1.+.06*Vary);
                const FVector Wing=Dir*Wide;
                const FVector Drift=Cross*(HalfWidth*(K<2?.03:.23)*Vary);
                const double Start=K<2?0.:.37+.18*(K-2);
                const double End=K<2?1.-.012*K:.64+.18*(K-2);
                const FVector Stem=ZAxis*Height+Sweep;
                const FVector Base=Root+Stem*Start;
                const FVector Top=Root+Stem*End+Drift;
                const FVector Tilt=ZAxis*(Wide*(K<2?.025:.12)*Vary);
                const int32 Which=Tile;
                const double U=(Which%4)*.25+.125,V=(Which/4)*.25;
                const int32 I=P.Num();
                FColor Foot=Tone(Colour,.78+.20*Start), Tip=Tone(Colour,.81+.27*End);
                Foot.A=Byte(255.*Wind*Start); Tip.A=Byte(255.*Wind*End);
                // Crop the empty gutters in T_DrivCanopy. The atlas test
                // checks a transparent border of at least 12 source texels.
                // Use the same coordinate for width, UV and normal slope.
                const double Crop=Which==4?.956:.91;
                for(int32 L=-1;L<=1;L+=2)
                {
                    const double Q=Crop*L;
                    const FVector Edge=(ZAxis+Dir*(.51*Q)).GetSafeNormal();
                    P.Add(Base+(Wing+Tilt)*Q);
                    P.Add(Top+(Wing-Tilt+Cross*(Wide*(K<2?.045:.33)))*Q);
                    UV.Emplace(U+.123*Q,V+.248); UV.Emplace(U+.123*Q,V+.002);
                    N.Add(Edge); N.Add(Edge); C.Add(Foot); C.Add(Tip);
                }
                Index.Add(I); Index.Add(I+3); Index.Add(I+2);
                Index.Add(I); Index.Add(I+1); Index.Add(I+3);
            }
            return;
        }
        // Herbaceous tiles have individual, naturally anchored roots.
        // Vary inclination around the clump instead of an aligned cross.
        for (int32 J=0; J<Count; ++J)
        {
            const double Angle=Heading+J*(Circle+.23)/(Count*2.);
            const FVector Span=Direction(Angle)*HalfWidth;
            const FVector Across=Direction(Angle+Circle*.25);
            const double Scale=J==0?1.:.87+.16*std::sin(Angle*2.9);
            Fan(Root-Span,Root+Span,ZAxis*(Height*Scale)+Across*(Height*.12),Tile,Colour,Wind);
        }
    }
};

static void Spruce(FAutumn& G,FLeafLayer& Leaves,const FVector& Root,
                   double H,double Width,double Angle,FColor Tint,int32 Species)
{
    const FVector Lean=Direction(Angle)*(.025*H);
    const FVector Stem=ZAxis*H+Lean;
    // Tall spruce in a stand shed their shaded lower boughs. The top of
    // the slim inner crown coincides with the leader, never the ground.
    const double Bare=(Species==2?.256:(Species==1?.378:.321))+.045*std::sin(Angle*4.23);
    Width*=.892+.121*std::sin(Angle*6.19);
    const double Girth=H*(.0087+.0017*std::cos(Angle*2.16));
    const FColor Bark=Tone(Colour(0x6d5541),.68+G.Random()*.35);
    G.Bole(Root,Root+Stem*.36,Girth,Bark,Angle);
    G.Limb(Root+Stem*.358,Root+Stem*.99,Girth*.83,H*.00085,Tone(Bark,.84),5);
    // Short, broken snags are concentrated below the live crown.
    for(int32 J=0;J<5;++J)
    {
        const double V=J*.149+.211;
        const FVector Start=Root+Stem*(Bare*V);
        const FVector Twig=Direction(Angle+2.4*J)-ZAxis*(.12+.28*std::cos(Angle+J));
        const double Reach=Girth*(1.75+V*(3.98+1.39*std::sin(Angle*5.+J)));
        G.Limb(Start,Start+Twig*Reach,Girth*.217,1.15,Tone(Bark,.75),3);
    }
    // Restrict the compact leader to the last few years of growth. The
    // majority of the visible crown consists of independent 3D whorls.
    const double Core=.692+.044*std::sin(Angle*3.3);
    Leaves.Foliage(Root+Stem*Core,Width*.352,H*(1.-Core),Angle,Species,
                   Tone(Tint,1.07),1,.58,Lean*(1.-Core));
    const int32 Count=G.Stream.RandRange(58,77);
    for (int32 I=0; I<Count; ++I)
    {
        const double F=(I+G.Random())/Count;
        // Annual branch whorls with distinct pools of shade between them.
        const double Tier=std::floor(F*14.);
        const double Local=(Tier+.22+.50*(14.*F-Tier))/14.;
        const double T=Bare+(1.-Bare)*Local;
        const double Heading=Angle+I*2.399963+G.Random()*.38;
        const FVector Axis=Direction(Heading), Cross=Direction(Heading+Circle*.25);
        const double BendOut=.93+.119*std::cos(Heading*2.+Angle)+.182*std::sin(31.*F+Angle);
        const double R=Width*BendOut*(.69+G.Random()*.44)*(.043+.956*std::pow(1.-F,.71));
        const FVector A=Root+Stem*T;
        const FVector B=A+Axis*R+ZAxis*(R*(-.58+.63*F+.24*G.Random()));
        const double Flex=.32+.5*F;
        const FColor Variant=Tone(Tint,(.88+.26*F)*(.91+.22*G.Random()));
        const FVector UpFan=(ZAxis+Cross*((G.Random()-.5)*1.46))*(R*.68);
        const double Bend=G.Random()-.5;
        const FVector Curve=(Cross*(.28*Bend)-ZAxis*(.023+.041*F))*R;
        if (I%4!=1)
            Leaves.Spray(A,B,UpFan,Curve,3,Variant,Flex);
        else
        {
            const FVector SideTip=B+Cross*(R*.47*Bend)-ZAxis*(R*.065);
            const FVector SideLift=(ZAxis*.39+Cross*(Bend>0.?.55:-.55))*R;
            Leaves.Spray(A,SideTip,SideLift,Curve,11,Variant,Flex);
        }
        // Narrow sprays on the sides of lower branches make their ends
        // read as divided twigs from the road instead of solid wings.
        if (F<.69 && I%2==0)
        {
            const double Sign=I%4==0?1.:-1.;
            const FVector Joint=A+(B-A)*.46+Curve*.94;
            const FVector Split=A+(B-A)*.86+Cross*(Sign*R*.244)-ZAxis*(.24*R);
            Leaves.Spray(Joint,Split,(ZAxis*.35+Cross*(Sign*.17))*R,
                         Curve*.22,3,Tone(Variant,1.09),Flex);
        }
        if (I%3==0 && F<.86)
        {
            const double Shift=I%2==0?1.:-1.;
            const FVector Fork=A+(B-A)*.33+Curve*.64;
            const FVector Hanging=A+(B-A)*.786-Cross*(Shift*R*.27)-ZAxis*(R*.23);
            Leaves.Bough(Fork,Hanging,(ZAxis*.48-Cross*(Shift*.27))*R,Tone(Variant,1.05));
        }
        if (F<.52 && I%4==0)
            G.Limb(A,A+(B-A)*.68,.021*R,.004*R,Bark,3);
    }
}

static void Broadleaf(FAutumn& G,FLeafLayer& Leaves,const FVector& Root,
                      double H,double Width,double Angle,FColor Tint,bool bBirch)
{
    const FVector Lean=Direction(Angle)*(H*.057), Stem=ZAxis*H+Lean;
    const FColor Bark=Colour(bBirch?0xc5beb0:0x634837);
    const FColor Twig=Colour(bBirch?0x776756:0x524136);
    // Avoid round stamped crowns: use smaller sprays, a tall exposed
    // bole and a strong windward/leeward difference for each individual.
    Width*=.875+.096*std::cos(Angle*2.3);
    const double Radius=H*(bBirch?.0078:.0098);
    const FVector Elbow=Root+Stem*.37;
    G.Bole(Root,Elbow,Radius,Bark,Angle);
    G.Limb(Elbow,Root+Stem*.93,Radius*.84,Radius*.07,Twig,7);
    if (bBirch)
    {
        for (int32 K=0; K<17; ++K)
        {
            const double T=.13+.84*G.Random(), A=Angle+K*2.4;
            const FVector P=Root+Stem*(T*.37)+Direction(A)*(Radius*(1.34-.48*T));
            const FVector Side=Direction(A+Circle*.25)*(Radius*(.20+.48*G.Random()));
            G.Tri(P-Side,P+Side,P+ZAxis*(Radius*.33),Twig,Twig);
        }
    }
    const int32 Count=G.Stream.RandRange(10,14);
    for (int32 J=0; J<Count; ++J)
    {
        const double F=double(J)/Count, T=.31+.455*F+.039*std::sin(J*5.68+Angle);
        const double Heading=Angle+J*2.4+.246*std::sin(J*1.48+Angle);
        const FVector Axis=Direction(Heading);
        const FVector Joint=Root+Stem*T;
        const double Aspect=1.08+.20*std::cos(Heading+Angle)+.19*std::sin(Angle-3.*Heading);
        const double Spread=Width*Aspect*(.56+G.Random()*.24)*(1.-.57*F);
        const FVector Mid=Joint+Axis*(Spread*.53)+ZAxis*(H*(.089+.021*std::sin(Angle+J*3.6)));
        const FVector End=Mid+Axis*(Spread*.47)+ZAxis*(H*(.045+.076*G.Random()));
        G.Limb(Joint,Mid,Radius*(.45-.25*F),.19*Radius,Twig,4);
        G.Limb(Mid,End,Radius*.22,.05*Radius,Twig,3);
        const double Size=Width*(.245+.199*G.Random())*(1.-.162*F);
        const double Lift=Size*(bBirch?.98:.82);
        // Tile 6 includes the terminal twig. Grow it from the actual
        // fork, instead of stamping a vertical cut stem below the leaves.
        const FVector Start=Joint+(Mid-Joint)*.72;
        const FVector Reach=End-Start;
        Leaves.Foliage(Start,Size,Reach.Z+Lift,Heading,6,
                       Tone(Tint,.68+.28*F+G.Random()*.22),2,.37+.39*F,
                       Axis*(Spread*.62));
        const FVector Tip=Mid+Direction(Heading+1.38)*(.87*Size)+ZAxis*(.37*Lift);
        G.Limb(Mid,Tip,Radius*.18,Radius*.051,Twig,3);
        const FVector Lateral=Direction(Heading+1.38);
        Leaves.Foliage(Mid,Size*.65,Lift*1.18,Heading+.86,6,
                       Tone(Tint,.75+.29*F+G.Random()*.20),2,.32+.39*F,
                       Lateral*(.98*Size));
        // Small descending sprays hang from the ends of the outer birch
        // limbs. The stem starts on the limb even on the downward cards.
        if (J%2==0 && (bBirch || F<.74))
            Leaves.Foliage(Tip,Size*.56,-1.16*Lift,Heading+.51,6,
                           Tone(Tint,.84+.29*F),1,.57,Lateral*(Size*.52));
    }
}

static void Wood(FAutumn& G,FLeafLayer& Leaves,FLeafLayer& Detail,double First,double Last)
{
    constexpr uint32 Needle[]={0x506a4d,0x455e4c,0x56704f,0x576e4c,0x40634f};
    constexpr uint32 Leaf[]={0x65824e,0x849252,0x899553,0x92925a,0x6c8657,0x7d8a47,0xa18c56,0x916b41};
    constexpr double Stride[]={9.55,5.6,2.2,3.6};
    constexpr double Inner[]={7.3,16.,35.,60.}, Outer[]={16.,35.,59.,104.};
    for (int32 Band=0; Band<4; ++Band)
    {
        for (int32 Side=-1; Side<=1; Side+=2)
        {
            for (double S=First; S<Last; S+=Stride[Band])
            {
                const double D=S+Stride[Band]*G.Random();
                const double Left=G.Bank.Length-D;
                const double Offset=Side*(Inner[Band]+(Outer[Band]-Inner[Band])*G.Random());
                if(D>4260. && D<4520. && Side>0 && Band==0 && std::sin(.075*D)>.4)continue;
                if (D>Last || (Left<120. && std::abs(Offset)<29.)) continue;
                if (Left<0. && Side<0 && Offset>-171.) continue;
                if (D<2010. && std::abs(Offset)<29. && (Band!=0 || G.Random()<.80)) continue;
                if (FDrivRoadFrame::Clearing(D,Offset)) continue;
                // Thin the upper road and leave a clear view up to the tower.
                if (Band==0 && Left<350. && G.Random()<.60) continue;
                const bool bLeaf=G.Random() < (Band==0?.53:.34)+.15*std::sin(.028*D+Side);
                const double OriginalH=(861.+G.Random()*884.+Band*157.)*(bLeaf?.792:1.014)*
                    (Left<370.?(Band==0?.69:.82):1.);
                const double Desired=OriginalH*(bLeaf?.253+.103*G.Random():.185+.080*G.Random());
                const double Limit=(std::abs(Offset)-3.60)*80.;
                const double OriginalW=FMath::Min(Desired,Limit);
                if (!G.Bank.Fits(D,Offset,OriginalW*.011)) continue;
                // Mature stands form a ragged canopy above the young trees.
                // Test the wider footprint independently so a tight bend never
                // displaces the next tree or its original ground sample.
                const double Stand=.5+.28*std::sin(D*.056+Side*2.1)+.22*std::cos(D*.17+Offset*.29);
                const double Growth=Left<370.?1.28+.29*Stand:1.01+.18*Stand;
                const double Spread=Band<2?1.57+.34*Stand:(Left<470.?1.57+.33*Stand:1.19+.21*Stand);
                const double Wide=FMath::Min(Desired*Spread,Limit);
                const double Width=(G.Bank.Fits(D,Offset,Wide*.011)?Wide:OriginalW)*(D>1940.?(bLeaf?.82:.69):1.);
                const double H=OriginalH*FMath::Min(Growth,(D>1940.?1.33:1.)*Width/OriginalW);
                const FVector Ground=G.Bank.Ground(D,Offset);
                if (G.Bank.bHasLake && G.Bank.LakeRadiusSquared(Ground)<1.11) continue;
                const FVector Base=Ground-ZAxis*(Band==0?19.:(Band==1?55.:149.));
                const double Heading=G.Random()*Circle;
                const int32 Kind=bLeaf?G.Stream.RandRange(4,5):G.Stream.RandRange(0,2);
                // Keep two stream draws but mix the palette with position.
                // This avoids repeated same-colour stands on regular rows.
                const int32 Choice=G.Stream.RandRange(0,bLeaf?7:4);
                const double Gain=(D>=1890.?.75:.86)+.23*G.Random();
                const double Patch=.5+.29*std::sin(D*.019+Side)+.21*std::cos(.041*D+Offset*.13);
                const int32 Index=(Choice+int32(Heading*2.3))%(bLeaf?8:5);
                const FColor Hue=Colour(bLeaf?Leaf[Index]:Needle[Index]);
                const double Warm=D>=1890. ? .025 : bLeaf ? FMath::Clamp((Patch-.46)*1.05,0.,.41) : 0.;
                const FColor Autumn=Colour(Kind==4?0xc69e4e:0xad6633);
                const FColor Paint=Tone(FColor(Byte(Hue.R+(Autumn.R-Hue.R)*Warm),
                    Byte(Hue.G+(Autumn.G-Hue.G)*Warm),Byte(Hue.B+(Autumn.B-Hue.B)*Warm),255),Gain);
                // Suppress geometry only. Keep all random draws so clearing
                // a driveway never changes the trees further up the route.
                // Keep the farther rows intact behind long, irregular openings.
                // A real gap in the near row reveals stems, forest floor and parallax.
                const double Opening=.54*std::sin(.037*D+Side*1.6)+.29*std::sin(.112*D+Offset*.21)
                                      +.17*std::cos(.193*D-Side);
                const bool Glade=D>2020. && (Band==0 ? Opening>.52 : (Band==1 && Opening>.75));
                G.bOmit=Leaves.bOmit=Detail.bOmit=Glade || ArenaPaving50(D+G.Bank.Start,Offset,Width*.012) || G.Sites.Occupied(D,Offset,.65+Width*.004) ||
                    FDrivJunctions::Blocks(D+G.Bank.Start,Offset,.52+Width*.005);
                // Preserve the procedural random sequence for all subsequent
                // trees even when a local model replaces the geometry here.
                const bool GardenRow=Band==2 && D<2010. && std::abs(Offset)<48.;
                const bool Ridgeline=Left<440. && Band>=2 && (Band==2?Stand>.32:Stand>.69);
                const bool Model=!G.bOmit && (Band<2 || GardenRow || Ridgeline) &&
                    (!bLeaf || Kind==4 || Stand>.51) &&
                    G.Models.Place(bLeaf,Ground-ZAxis*12.,H,Width,Heading);
                if (Model) G.bOmit=Leaves.bOmit=Detail.bOmit=true;
                if (Band==0)
                {
                    if (bLeaf) Broadleaf(G,Leaves,Base,H,Width,Heading,Paint,Kind==4);
                    else Spruce(G,Leaves,Base,H,Width,Heading,Paint,Kind);
                }
                else
                {
                    // Age and exposure vary both the canopy line and how
                    // far the lowest living boughs sit above the forest floor.
                    const double Phase=std::sin(D*.48+Heading*3.1);
                    const double High=H*(.98+.154*Phase+.087*std::sin(D*.081+Offset));
                    const FVector Lean=Direction(Heading*2.73)*(High*(.021+.034*std::sin(D*.219)));
                    const FVector Stem=ZAxis*High+Lean;
                    // Gardens have a much longer clear sightline through
                    // their low foreground. Keep projecting boughs on the
                    // exposed first row behind roofs and driveways.
                    const bool GardenEdge=GardenRow;
                    const bool Near=Band==1 || GardenEdge;
                    const double Girth=Width*(.95+.13*std::cos(Heading*4.53));
                    if (!bLeaf && Near)
                    {
                        // Only the leader uses the full silhouette. Separate
                        // descending whorls expose the trunk between branches.
                        const double Bare=(Kind==1?.312:(Kind==2?.155:.214))+.039*Phase;
                        const double Crown=Bare+(1.-Bare)*.39;
                        Leaves.Foliage(Base+Stem*Crown,Girth*.703,High*(1.-Crown),Heading,
                            Kind,Tone(Paint,1.08),1,.58,Lean*(1.-Crown));
                        const int32 ShootCount=GardenEdge?17:28;
                        for (int32 J=0;J<ShootCount;++J)
                        {
                            const double F=(J+.5)/ShootCount;
                            const double Yaw=Heading+2.4*J+.35*std::sin(J*3.7+Heading);
                            const double Reach=Girth*(1.12-.88*F)*(.93+.21*std::sin(Yaw*3.7));
                            const FVector Joint=Base+Stem*(Bare+(.895-Bare)*F);
                            const FVector Lateral=Direction(Yaw+Circle*.25);
                            const FVector Lift=(ZAxis+Lateral*std::sin(Yaw*1.84))*(.78*Reach);
                            const FVector End=Joint+(Direction(Yaw)-ZAxis*(.39-.27*F+.081*std::cos(Yaw)))*Reach;
                            FLeafLayer& Layer=J%3==0?Leaves:Detail;
                            Layer.Bough(Joint,End,Lift,Tone(Paint,.97+.22*F+.13*std::sin(J+Heading)));
                        }
                    }
                    else if (bLeaf && Near)
                    {
                        Leaves.CopseCrown(Base,Stem,Girth*1.15,Heading,Paint,Kind==4);
                    }
                    else
                    {
                        const double WidthFactor=bLeaf?.943:(Kind==1?1.34:1.18);
                        Leaves.Foliage(Base,Girth*WidthFactor,High,Heading,Kind,Paint,
                            Band==3 && !bLeaf?1:2,.63,Lean);
                    }
                    if (Near)
                    {
                        G.Limb(Base,Base+Stem*(bLeaf?.844:.66),H*.010,H*.0021,
                            Colour(Kind==4?0xb1ada3:0x5d4c40),GardenEdge?4:6);
                    }
                }
                // Anchor trunks on a small clump of shade-loving
                // scrub. Only up close, with the existing component and seed.
                if (Model) G.bOmit=Leaves.bOmit=Detail.bOmit=false;
                if (Band<=1 && D>2010. && Left>110. && !Leaves.bOmit)
                {
                    const double High=52.+28.*std::sin(Heading*3.);
                    const FVector Under=Ground-ZAxis*(High*.23);
                    Detail.Foliage(Under,High*1.13,High,Heading+1.3,7,Colour(0x52653e),2,.18);
                }
                G.bOmit=Leaves.bOmit=Detail.bOmit=false;
            }
        }
    }
}

static void Verge(FAutumn& G,FLeafLayer& Layer,double First,double Last)
{
    // The old shrub layer stopped at ten metres, leaving closely mown
    // slopes beneath the middle row of trees. Scatter low groups, using
    // the existing short-range component and a separate local random stream.
    if (Last>2010. && First<G.Bank.Length-110.)
    {
        FRandomStream Local(61231+FMath::RoundToInt32(First));
        for (int32 Side=-1;Side<=1;Side+=2)
        for (double S=First; S<Last; S+=9.+Local.FRand()*6.)
        {
            if (S<2010. || S>G.Bank.Length-110. || FDrivRoadFrame::Clearing(S,Side)) continue;
            const double Dist=11.+Local.FRand()*21.;
            for (int32 J=0;J<5;++J)
            {
                const double Station=S+J*1.44;
                const double Offset=Side*(Dist+4.*Local.FRand());
                if (FDrivJunctions::Blocks(Station+G.Bank.Start,Offset,1.) || !G.Bank.Fits(Station,Offset,2.2) || FDrivRoadFrame::Clearing(Station,Side)) continue;
                const FVector Floor=G.Bank.Ground(Station,Offset);
                if (G.Bank.bHasLake && G.Bank.LakeRadiusSquared(Floor)<1.18) continue;
                const double H=(44.+Local.FRand()*86.)*(1.-.18*std::abs(J-2));
                const double A=Local.FRand()*Circle;
                const FColor Shade=Tone(Colour(Side*std::sin(.17*S)>.3?0x789546:0x506f3c),.74+.32*Local.FRand());
                if(ArenaPaving50(Station+G.Bank.Start,Offset,.012*H))continue;
                Layer.Foliage(Floor-ZAxis*(.26*H),H*.95,H,A,7,Shade,2,.32);
            }
        }
    }
    // Low, wind-swept tussocks bridge the bands of mown grass and the
    // forest. Their clusters use the existing short-distance draw section.
    FRandomStream Hummocks(73917+FMath::RoundToInt32(First));
    for (int32 Side=-1; Side<=1; Side+=2)
    {
        for (double S=First; S<Last; S+=1.4+Hummocks.FRand()*2.8)
        {
            if (S<2010. || S>G.Bank.Length-110.) continue;
            const double Dist=6.7+Hummocks.FRand()*12.3;
            for (int32 J=0;J<4;++J)
            {
                const double D=S+J*.77, Off=Side*(Dist+Hummocks.FRand()*2.3);
                if (!G.Bank.Fits(D,Off,1.) || FDrivJunctions::Blocks(G.Bank.Start+D,Off,.84)) continue;
                if (FDrivRoadFrame::InRockCut(D,Side) || (D>4732. && D<4766.)) continue;
                const FVector P=G.Bank.Ground(D,Off);
                if (G.Bank.bHasLake && G.Bank.LakeRadiusSquared(P)<1.16) continue;
                const double H=(32.+Hummocks.FRand()*45.)*(1.-.16*std::abs(J-1));
                const double A=Hummocks.FRand()*Circle;
                const double U=H*.011*std::cos(A), V=H*.011*std::sin(A);
                const bool Dry=std::sin(S*.19+.6*Dist)>.33;
                if(ArenaPaving50(G.Bank.Start+D,Off,H*.012))continue;
                Layer.Fan(G.Bank.Ground(D-U,Off-V)-ZAxis*7.,G.Bank.Ground(D+U,Off+V)-ZAxis*8.,
                    ZAxis*H+G.Bank.ForwardAt(D)*(H*.15),Dry?10:8,Colour(Dry?0xb4af99:0x9fa694),.31);
            }
        }
        for (double S=First; S<Last; S+=.36)
        {
            const double D=S+.32*G.Random();
            if (D<0. || D>G.Bank.Length-10.) continue;
            const bool bFootpath=(D<3460. && Side>0) || (Side<0 && D>=2458. && D<=2914.);
            const double Inner=bFootpath?6.08:FDrivRoadFrame::TryWidth(D)+.39;
            const bool Rail=Side<0 && G.Bank.NearRail(D);
            const double Patch=.46*std::sin(.21*D+Side)+.29*std::cos(.36*D+Side*3.)+
                               .25*std::cos(.047*D);
            const double Lawn=D<2010.?.7:(FDrivRoadFrame::Clearing(D,Side)?.91:1.);
            if (Lawn<.8 && G.Random()<.16) continue;
            for (int32 J=0; J<3; ++J)
            {
                const double Scale=J==0?.48:(J==1?1.67:5.1);
                const double Offset=Side*(Inner+Scale*G.Random());
                const double Half=.22+.125*J+.24*G.Random();
                if (!G.Bank.Fits(D,Offset,.20)) continue;
                const FVector Ground=G.Bank.Ground(D,Offset);
                if (G.Bank.bHasLake && G.Bank.LakeRadiusSquared(Ground)<1.) continue;
                const double Dry=.13+.17*std::cos(D*.12);
                const int32 Kind=G.Random()<Dry?10:G.Stream.RandRange(8,9);
                // Close-mown edge, then long, wind-bent grasses. Clumps follow
                // the terrain, not a straight, uniformly tall wall of flowers.
                const double H=Lawn*(16.+G.Random()*21.+J*18.)*(1.+.28*Patch)*
                    (Rail && Offset>-4.58?.47:1.);
                // Randomise the orientation around each clump. Clip the
                // cross-road radius against the pavement edge, keeping
                // tilted fans independently planted on the bank.
                const double Spin=G.Random()*Circle;
                const double Ahead=std::cos(Spin), Out=std::sin(Spin);
                const double Spread=Half*(.89+.14*std::sin(.67*D+Offset));
                const double Limit=FMath::Max(.012,std::abs(Offset)-Inner+.055);
                const double Diagonal=FMath::Clamp(Out*Spread,-Limit,Limit);
                const double Reach=Ahead*Spread;
                const FVector RootA=G.Bank.Ground(D-Reach,Offset-Diagonal)-ZAxis*(4.9+J);
                const FVector RootB=G.Bank.Ground(D+Reach,Offset+Diagonal)-ZAxis*(5.2+J);
                const FColor Tint=Tone(Colour(0xb3b897),.82+G.Random()*.16);
                Layer.bOmit=ArenaPaving50(G.Bank.Start+D,Offset,Half+.24) || G.Sites.Occupied(D,Offset,Half+.12) || FDrivJunctions::Blocks(D+G.Bank.Start,Offset,Half) ||
                    (FDrivRoadFrame::InRockCut(D,Side) && std::abs(Offset)>4.12);
                const FVector Breeze=G.Bank.ForwardAt(D)*(H*(.082+.065*std::sin(.69*D+Offset)));
                Layer.Fan(RootA,RootB,ZAxis*H+Breeze,Kind,Tint,.22);
                // Blend a few lower tufts into the outer shoulder. They
                // borrow the clump centre but face across the main fan.
                if (J>0 && Out>.19)
                {
                    const double Drift=Spread*(.54*Ahead+.43*Out);
                    const double Shift=FMath::Clamp(Spread*(.54*Out-.43*Ahead),-Limit,Limit);
                    Layer.Fan(G.Bank.Ground(D+Drift,Offset+Shift)-ZAxis*6.,
                              G.Bank.Ground(D-Drift,Offset-Shift)-ZAxis*7.,
                              ZAxis*(H*.72)+Breeze*.87,Kind,Tone(Tint,1.08),.18);
                }
                if (J==0 || G.Random()<.37)
                {
                    const double Delta=Half*(.54+.22*G.Random());
                    const double Width=FMath::Clamp(Ahead*Delta,-Limit,Limit);
                    Layer.Fan(G.Bank.Ground(D+Out*Delta,Offset-Width)-ZAxis*4.,
                              G.Bank.Ground(D-Out*Delta,Offset+Width)-ZAxis*5.,
                              ZAxis*(H*(.84+.18*Ahead))+Breeze*.81,Kind,Tint,.25);
                }
                if (J>0 && Patch>-.22 && G.Random()<.53+.37*Patch)
                {
                    const int32 Bloom=Patch>.50?12:(Patch>.37?14:(Patch>.22?13:15));
                    // Keep tall flowers off the beam, without changing the
                    // sequence of random draws along the rest of the climb.
                    const double Bed=Rail?FMath::Min(Offset,-4.44-Half-.24):Offset;
                    if (Patch>.06 && std::sin(D*.34+Side*2.4)>-.38 && !FDrivRoadFrame::InRockCut(D,Side) && (!Rail || G.Bank.Fits(D,Bed,Half)))
                    {
                        const FVector Foot=Bed==Offset?Ground:G.Bank.Ground(D,Bed);
                        Layer.Foliage(Foot-ZAxis*5.,Half*78.,H*.96,2.41*S,
                            Bloom,Colour(0xacae9f),2,.38);
                    }
                }
                Layer.bOmit=false;
            }
        }
        // Extend meadow patches across open slopes, leaving sightlines to
        // the arena, restaurant, pond and summit intact.
        for (double D=First; D<Last; D+=.31)
        {
            if (D<0. || D>G.Bank.Length-26.) continue;
            if (!FDrivRoadFrame::Clearing(D,Side) && D<5160.) continue;
            const double Dist=7.4+15.6*G.Random(), Y=Side*Dist;
            if (!G.Bank.Fits(D,Y,.8)) continue;
            const FVector Site=G.Bank.Ground(D,Y);
            if (G.Bank.bHasLake && G.Bank.LakeRadiusSquared(Site)<1.01) continue;
            if (Side>0 && D>2090. && D<2460. && Dist>12.) continue;
            const double Z=.63*std::cos(.17*D+.58*Dist)+.54*std::cos(.31*D-.71*Dist);
            if (Z<-.32) continue;
            const int32 Tile=Z>.97?12:(Z>.84?15:(Z>.73?13:(Z<.18?10:9)));
            const double H=43.+G.Random()*53.;
            if (ArenaPaving50(D+G.Bank.Start,Y,.90) || FDrivJunctions::Blocks(D+G.Bank.Start,Y,.78)) continue;
            const double Phi=Dist*3.27+D*.037;
            const double A=.85*std::cos(Phi), B=.85*std::sin(Phi);
            Layer.Fan(G.Bank.Ground(D-A,Y-B)-ZAxis*8.,G.Bank.Ground(D+A,Y+B)-ZAxis*8.,
                      ZAxis*H,Tile,Colour(0xb2b69e),.34);
            Layer.Fan(G.Bank.Ground(D+B,Y-A)-ZAxis*7.,G.Bank.Ground(D-B,Y+A)-ZAxis*7.,
                      ZAxis*(H*.78),Z<.25?10:8,Colour(0xb3b598),.33);
        }
        // Irregular scrub and shrubs soften the bank beyond the verge.
        for (double S=First; S<Last; S+=1.3+G.Random()*2.72)
        {
            const double Y=Side*((S<3460. && Side>0?6.65:5.54)+G.Random()*4.04);
            if (S<0. || S>G.Bank.Length-75. || FDrivRoadFrame::Clearing(S,Y)) continue;
            if (!G.Bank.Fits(S,Y,1.27)) continue;
            const double H=37.+G.Random()*77.;
            const double Pad=Side<0 && G.Bank.NearRail(S)?FMath::Min(Y,-4.4-H*.014):Y;
            const FVector P=G.Bank.Ground(S,Pad)-ZAxis*(.21*H);
            Layer.bOmit=ArenaPaving50(S+G.Bank.Start,Pad,H*.012) || FDrivJunctions::Blocks(S+G.Bank.Start,Pad,H*.008) || G.Sites.Occupied(S,Y,H*.011) || FDrivRoadFrame::InRockCut(S,Side) || (Pad!=Y && !G.Bank.Fits(S,Pad,1.27));
            Layer.Foliage(P,H*(.58+G.Random()*.54),H,Circle*G.Random(),7,
                Tone(Colour(G.Random()<.69?0x6a8a35:0x85913e),.72+.29*G.Random()),3,.40);
            Layer.bOmit=false;
        }
    }
}

// Material generation can be unavailable on a machine that opens the C++
// project without Python. There is no opaque-quad stand-in in that case.
static void GeometricWood(FAutumn& G)
{
    for (double D=3.; D<G.Bank.Length; D+=5.3+G.Random()*5.1)
    {
        const double Side=G.Random()<.5?1.:-1.;
        const double Y=Side*((D<2010.?27.:9.)+G.Random()*24.);
        if (FDrivJunctions::Blocks(D+G.Bank.Start,Y,1.4) || FDrivRoadFrame::Clearing(D,Y) || !G.Bank.Fits(D,Y,2.9)) continue;
        if (G.Remaining()<13200) return;
        const FVector Root=G.Bank.Ground(D,Y)-ZAxis*55.;
        const double H=790.+G.Random()*1050., A=G.Random()*Circle;
        const FColor Tint=Tone(Colour(0x47683e),.76+G.Random()*.46);
        G.bOmit=ArenaPaving50(G.Bank.Start+D,Y,H*.002);
        G.Limb(Root,Root+ZAxis*H,H*.011,H*.0008,Colour(0x59453d),5);
        for (int32 I=0; I<38; ++I)
        {
            const double T=(I+G.Random())/38., Angle=A+I*2.399;
            const FVector O=Root+ZAxis*(H*(.15+.85*T));
            const double Reach=H*(.018+.163*(1.-T));
            const FVector Tip=O+Direction(Angle)*Reach-ZAxis*(.26*Reach);
            const FVector M=(O+Tip)*.5;
            const FVector U=Direction(Angle+Circle*.25)*(.52*Reach);
            const FColor C=Tone(Tint,.71+.4*T);
            G.Tri(O,M+U,Tip,C,Tone(C,1.14));
            G.Tri(O,Tip,M-U,C,Tone(C,1.09));
            G.Tri(O,Tip,M-ZAxis*(Reach*.45),C,Tone(C,.68));
        }
        G.bOmit=false;
    }
}

#include "DrivSummit.inl"
#include "DrivGrove.inl"
#include "DrivHedges.inl"

// Groups on the skyline, in the open area deliberately left between the
// main forest and the access road. Distances are relative to the summit.
// Keep the parking fork, lamp posts and the line to the tower clear.
static void SummitStands(FAutumn& G,FLeafLayer& Leaves,double First,double Last)
{
    if (G.Bank.Length<5500. || Last<G.Bank.Length-340.) return;
    struct FStand { double D,Side,Height,Spread; int32 Count; };
    static constexpr FStand Groups[]={
        {-292.,-12.,15.,5.,4},{-248.,20.,18.,7.,7},{-217.,-16.,16.,6.,4},
        {-158.,12.,15.,5.,4},{-113.,-18.,17.,7.,6},{-94.,11.,11.,4.,3},
        {-71.,20.,17.,6.,5},{-54.,-15.,14.,6.,4},{-35.,17.,15.,5.,3},
        {-16.,-13.,13.,4.,3},{-9.,14.,17.,5.,4},{-4.,-21.,18.,5.,4},
        {9.,-14.,14.,3.,3},{19.,19.,15.,8.,5},{47.,13.,18.,5.,4},
        {75.,-24.,21.,6.,6},{84.,21.,13.,8.,5},{112.,-27.,15.,7.,6},
        {131.,13.,21.,5.,4},{163.,-22.,17.,6.,5},{199.,18.,19.,9.,8},
        {239.,-28.,18.,8.,4},{270.,22.,23.,7.,6},{316.,14.,20.,7.,5}
    };
    const FVector Eye=G.Bank.Centre(G.Bank.Length-40.);
    const FVector Axis=G.Bank.Path.Last()+FVector(39000.,-3500.,0.)-Eye;
    const double LengthXY=std::sqrt(Axis.X*Axis.X+Axis.Y*Axis.Y);
    const FRandomStream Prior=G.Stream;
    const int32 FacesBefore=G.Faces.Num();
    for (const FStand& Stand:Groups)
    {
        const double Centre=G.Bank.Length+Stand.D;
        if (Centre<First || Centre>=Last) continue;
        FRandomStream Local(161983+int32(Stand.D*157.));
        const double Phase=Circle*Local.FRand();
        for (int32 I=0; I<Stand.Count; ++I)
        {
            const double Angle=Phase+I*2.399963;
            const double Distance=Stand.Spread*std::sqrt(double(I)/Stand.Count);
            const double D=Centre+Distance*1.38*std::cos(Angle);
            const double Side=Stand.Side+Distance*std::sin(Angle);
            if(D>G.Bank.Length && Side<4.)continue;
            const bool Leaf=I==1 || (I>=3 && Local.FRand()<.35);
            const double Height=Stand.Height*(I==0?1.:.48+.38*Local.FRand());
            const double R=FMath::Min(Height*(Leaf?.49:.365),.83*(std::abs(Side)-5.));
            if (R<1.1 || !G.Bank.Fits(D,Side,R*1.10) || G.Sites.Occupied(D,Side,R*.64) ||
                FDrivJunctions::Blocks(D+G.Bank.Start,Side,R*.65)) continue;
            const FVector Ground=G.Bank.Ground(D,Side);
            const FVector V=Ground-Eye;
            const double FromTower=std::abs(V.X*Axis.Y-V.Y*Axis.X)/LengthXY;
            const double Along=(V.X*Axis.X+V.Y*Axis.Y)/(LengthXY*LengthXY);
            if (Along>0. && FromTower<110.*R+190.+960.*Along) continue;
            if (G.Models.Place(Leaf,Ground-ZAxis*13.,Height*100.,R*100.,Angle)) continue;
            // Keep the same stands in portable installs without the local meshes.
            G.Stream=FRandomStream(78391+int32(Stand.D*143.)+I);
            if (Leaf) Broadleaf(G,Leaves,Ground-ZAxis*18.,Height*100.,R*83.,Angle,
                Colour(I==1?0x99a250:0xc7a355),true);
            else Spruce(G,Leaves,Ground-ZAxis*18.,Height*100.,R*90.,Angle,
                Colour(I%2?0x587347:0x405e49),I%3);
        }
    }
    G.GroveFaces+=(G.Faces.Num()-FacesBefore)/3;
    G.Stream=Prior;
}

#include "Try50Woods.inl"
static void Plant(FAutumn& G,UProceduralMeshComponent* Parent)
{
    UMaterialInterface* Mat=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/DrivMaterials/M_DrivCanopy.M_DrivCanopy"),nullptr,LOAD_NoWarn);
    if (!Mat) { GeometricWood(G); return; }
    FLeafLayer Branches, Grass;
    G.Models.Read(Parent);
    // Short cells limit overdraw and shadow work. Forest strips stay visible
    // across long bends. Grass is culled after the blades are subpixel.
    for (double S=-21.; S<G.Bank.Length+418.; S+=112.)
    {
        // Preserve the complete crown beyond the last verge cell.
        Wood(G,Branches,S<G.Bank.Length?Grass:Branches,S,S+112.);
        DrivGrove(G,Branches,S,S+112.);
        SummitStands(G,Branches,S,S+112.);
        if(S+112.>=2010.) Nordmarka50(G,Branches,Grass,S,S+112.);
        if (S<G.Bank.Length) DrivJunctionGrove(G,Branches,Grass,S,S+112.);
        Branches.Draw(Parent,Mat,92000.f);
        if (S<G.Bank.Length)
        {
            Verge(G,Grass,S,S+112.);
            DrivHedges(G,Grass,S,S+112.);
            if (S+112.>=G.Bank.Length) DrivSummitMeadow(G,Grass);
            Grass.Draw(Parent,Mat,16200.f);
        }
    }
    G.Models.Commit();
}
