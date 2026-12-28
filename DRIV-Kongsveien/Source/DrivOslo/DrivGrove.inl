// The landmark clearings are much larger than their actual sightlines.
// Place small, broken stands at the edges and low scrub across their feet.
// Heights in metres. Each patch has its own seed and belongs to a single cell.
struct FDrivGrovePatch
{
    double Station,Side,Radius,Height;
    int32 Count;
};

template<class Emit>
static void DrivGroveSites(const FDrivRoadFrame& Bank,double First,double Last,Emit Add)
{
    static constexpr FDrivGrovePatch Patches[]={
        {2082,14,6,9,4},{2129,19,7,12,8},{2165,10,3,4,3},
        {2208,11,3,1.7,8},{2224,13,4,1.9,9},{2253,21,7,8,4},
        {2276,14,4,2,7},{2301,39,9,12,8},{2318,14,4,1.3,7},
        {2375,17,6,8,4},{2414,26,11,13,10},
        {2536,-20,7,9,5},{2563,-45,14,12,12},{2592,-14,5,1.5,10},
        {2624,-29,8,6,5},{2665,-12,5,2,9},{2680,-49,8,7,6},
        {2716,-17,8,1.7,14},{2750,-37,10,10,8},{2787,-13,5,2,8},
        {2828,-19,6,6,4},{2842,-59,19,13,18},{2871,-11,3,1.9,6},
        {2914,-34,12,6,8},{2935,-77,16,17,21},{2961,-13,5,1.6,8},
        {2978,-54,10,9,7},{2994,-17,4,1.4,8},
        {3003,-37,4,3,4},{3011,-33,7,2,12},{3033,-22,5,1.4,11},{3055,-25,6,1.7,10},
        {3079,-16,4,1.5,7},{3110,-16,7,5,5},
        {3009,33,12,13,10},{3031,15,4,1.8,7},{3052,50,17,16,24},
        {3058,22,7,9,5},{3083,14,5,1.7,9},{3099,32,9,13,8},
        {3113,15,5,6,4},{3126,45,12,13,12},{3141,11,3,1.6,7},
        {3167,11,3,1.4,7},{3184,20,6,6,5},{3207,48,11,12,13},
        {3226,15,6,9,5},{3240,40,16,15,18},{3266,13,5,8,6},
        {5022,126,17,13,20},{5058,148,17,16,22},{5108,138,21,18,26},
        {5146,119,20,11,20},{5183,103,19,15,20},
        {5012,23,10,11,8},{5037,12,3,1.6,6},{5083,13,4,1.3,7},
        {5138,14,4,2,9},{5172,21,6,7,4},{5215,14,5,9,4},{5244,40,12,16,13}
    };
    if (Bank.Length<3300.) return;
    const FVector Church=Bank.Centre(3024.)-Bank.Right(3024.)*5800.;
    const FVector Inn=Bank.Centre(2340.)+Bank.Right(2340.)*4110.;
    const FVector Gate=Bank.Ground(3154.,18.5);
    const FVector Ramp=Direction(.286*Circle);
    const FVector Stair=Church+Direction(.23*Circle)*2080.;
    const FVector Lamps[]={Bank.Ground(3131.,13.7),Bank.Ground(3177.,13.7),
                           Bank.Ground(3108.,32.),Bank.Ground(3200.,32.)};
    for (const auto& Patch:Patches)
    {
        if (Patch.Station<First || Patch.Station>=Last || Patch.Station>Bank.Length) continue;
        FRandomStream Rand(9831+int32(Patch.Station));
        const double Phase=Rand.FRand()*Circle;
        for (int32 K=0;K<Patch.Count;++K)
        {
            const double Angle=Phase+K*2.399963;
            const double R=Patch.Radius*std::sqrt(double(K)/Patch.Count);
            const double S=Patch.Station+std::cos(Angle)*R*1.35;
            const double Side=Patch.Side+std::sin(Angle)*R;
            const double H=Patch.Height*(.70+.52*Rand.FRand())*(1.-.24*R/Patch.Radius);
            const bool Shrub=Patch.Height<=2.;
            const bool Leaf=Rand.FRand()<(H>10.?.28:.61);
            const double W=H*(Shrub?.99:(Leaf?.36:.25));
            const double Margin=1.48*W+.18;
            if (std::abs(Side)-Margin<6. || !Bank.Fits(S,Side,Margin)) continue;
            const FVector Ground=Bank.Ground(S,Side);
            const auto Close=[&](const FVector& P,double D){
                const double Limit=100.*(D+Margin);
                return FVector::DistSquared2D(Ground,P)<Limit*Limit;
            };
            if (Close(Church,19.) || Close(Inn,28.) || Close(Gate,11.)) continue;
            // Use world coordinates here. The projected inrun crosses
            // several road strips and the light towers stand on both sides.
            const double Along=FMath::Clamp(FVector::DotProduct(Ground-Gate,Ramp),0.,7780.);
            if (Close(Gate+Ramp*Along,4.8) || Close(Stair,5.)) continue;
            if (Close(Lamps[0],2.5) || Close(Lamps[1],2.5) ||
                Close(Lamps[2],2.5) || Close(Lamps[3],2.5)) continue;
            if (Bank.bHasLake && Bank.LakeRadiusSquared(Ground)<1.30) continue;
            Add(Ground,H*100.,W*100.,Angle,Shrub,Leaf,std::abs(Side));
        }
    }
}

static void DrivGrove(FAutumn& G,FLeafLayer& Leaves,double First,double Last)
{
    const int32 Before=G.Faces.Num();
    DrivGroveSites(G.Bank,First,Last,[&](const FVector& Ground,double H,double Width,
        double Heading,bool Small,bool Leaf,double Offset)
    {
        const double V=.5+.5*std::sin(Heading*2.17);
        if (Small)
        {
            Leaves.Foliage(Ground-ZAxis*(.22*H),Width,H,Heading,7,
                Tone(Colour(V>.65?0x898739:0x5d763c),.86+.24*V),3,.26);
            return;
        }
        const FVector Base=Ground-ZAxis*FMath::Min(45.,H*.069);
        const FVector Lean=Direction(Heading)*(.047*H);
        const uint32 Shade=Leaf?(V>.77?0xc2752c:(V<.33?0xd3ad44:0x919c3e)):(V>.45?0x4d754d:0x3d624b);
        const FColor Tint=Tone(Colour(Shade),.85+.27*V);
        const int32 Tile=Leaf?(V>.5?4:5):int32(V*2.99);
        if (Offset<20.)
        {
            // Keep the primary forest, flowers and litter deterministic.
            const FRandomStream Saved=G.Stream;
            G.Stream=FRandomStream(19331+int32(Heading*819.));
            if (Leaf) Broadleaf(G,Leaves,Base,H,Width,Heading,Tint,Tile==4);
            else Spruce(G,Leaves,Base,H,Width,Heading,Tint,Tile);
            G.Stream=Saved;
        }
        else
        {
            Leaves.Foliage(Base,Width,H,Heading,Tile,Tint,3,.47,Lean);
            G.Limb(Base,Base+(ZAxis*H+Lean)*.58,.012*H,.004*H,Colour(Tile==4?0xb5aa96:0x594632),5);
        }
        Leaves.Foliage(Ground-ZAxis*23.,135.,106.,Heading+.77,7,Colour(0x597342),2,.22);
    });
    G.GroveFaces+=(G.Faces.Num()-Before)/3;
}
