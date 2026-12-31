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
        {2198,-15,4,9.8,4},{2202,-24,4,7.6,4},{2226,-29,7,11.8,6},{2228,-12,3,4.8,4},
        {2208,11,3,1.7,8},{2224,13,4,1.9,9},{2253,21,7,8,4},
        {2276,14,4,2,7},{2301,39,9,12,8},{2318,14,4,1.3,7},
        {2375,17,6,8,4},{2414,26,11,13,10},
        {2544,-39,10,8,8},{2536,-20,7,9,5},{2563,-45,14,12,12},{2592,-14,5,1.5,10},
        {2624,-29,8,6,1},{2665,-12,5,2,9},{2656,-27,6,4.7,8},{2680,-49,8,7,1},
        {2716,-17,8,1.7,14},{2750,-37,10,10,8},{2763,-52,8,8,11},{2787,-13,5,2,8},
        {2828,-19,6,6,4},{2842,-59,19,13,18},{2871,-11,3,1.9,6},{2890,-24,6,5,4},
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
            if (ArenaPaving50(Bank.Start+S,Side,Margin) || FDrivJunctions::Blocks(Bank.Start+S,Side,.62*Margin)) continue;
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
        const uint32 Shade=Leaf?(V>.77?0xab723d:(V<.33?0xb09b51:0x889451)):(V>.45?0x4d754d:0x3d624b);
        const FColor Tint=Tone(Colour(Shade),.85+.27*V);
        const int32 Tile=Leaf?(V>.5?4:5):int32(V*2.99);
        const bool Model=Offset<30. && (!Leaf || Tile==4) &&
            G.Models.Place(Leaf,Ground-ZAxis*12.,H,Width,Heading);
        if (!Model && Offset<20.)
        {
            // Keep the primary forest, flowers and litter deterministic.
            const FRandomStream Saved=G.Stream;
            G.Stream=FRandomStream(19331+int32(Heading*819.));
            if (Leaf) Broadleaf(G,Leaves,Base,H,Width,Heading,Tint,Tile==4);
            else Spruce(G,Leaves,Base,H,Width,Heading,Tint,Tile);
            G.Stream=Saved;
        }
        else if (!Model)
        {
            if (Leaf && Offset<58.)
                Leaves.CopseCrown(Base,ZAxis*H+Lean,Width,Heading,Tint,Tile==4);
            else
                Leaves.Foliage(Base,Width*(Leaf?.94:.87),H,Heading,Tile,Tint,2,.47,Lean);
            if (!Leaf && Offset<57.)
            {
                for (int32 I=0;I<11;++I)
                {
                    const double F=I/11., A=Heading+2.4*I;
                    const FVector Start=Base+(ZAxis*H+Lean)*(.29+.49*F);
                    const double L=Width*(1.-.68*F)*(.96+.18*std::sin(A*1.32));
                    Leaves.Bough(Start,Start+(Direction(A)-ZAxis*(.45-.29*F))*L,
                        (ZAxis+Direction(A+1.57)*std::cos(A*3.))*L*.78,Tone(Tint,.97+.2*F));
                }
            }
            G.Limb(Base,Base+(ZAxis*H+Lean)*(Leaf?.84:.58),.012*H,.002*H,Colour(Tile==4?0xb5aa96:0x594632),5);
        }
        Leaves.Foliage(Ground-ZAxis*23.,135.,106.,Heading+.77,7,Colour(0x597342),2,.22);
    });
    G.GroveFaces+=(G.Faces.Num()-Before)/3;
}

// Short mixed stands flank the first five access roads. Keep a gap at
// the approach and break the line of the topsoil behind each shoulder.
// The short grass is in the near cell. Branch tips are visible beyond it.
static void DrivJunctionGrove(FAutumn& G,FLeafLayer& Trees,FLeafLayer& VergeLayer,
                              double First,double Last)
{
    const int32 Before=G.Faces.Num();
    for (const auto& Road : FDrivJunctions::Turns)
    {
        if (Road.Station>2250. || Road.Station<First+G.Bank.Start || Road.Station>=Last+G.Bank.Start) continue;
        FRandomStream Seed(93471+int32(Road.Station));
        auto R=[&](){return double(Seed.FRand());};
        for (int32 Side=-1;Side<=1;Side+=2)
        {
            for (int32 K=0;K<12;++K)
            {
                const double Dist=10.8+K*2.97+R()*2.4;
                const double Offset=Road.Sign*Dist;
                const double U=FMath::Min(Road.Depth,Dist-3.35);
                const double Along=Road.Middle(U)-G.Bank.Start;
                const double Setback=Road.Width(U)+5.8+R()*7.;
                const double S=Along+Side*Setback;
                const bool Birch=R()<(K<4?.68:.37);
                const double H=(K<3?4.4:7.2)+R()*(Birch?5.4:8.1);
                const double Width=H*(Birch?.233:.195)*(.89+.24*R());
                const double A=Circle*R();
                if (G.Bank.Fits(S,Offset,Width+1.) && !G.Sites.Occupied(S,Offset,Width+1.) &&
                    !FDrivJunctions::Blocks(S+G.Bank.Start,Offset,Width+1.))
                {
                    // Trunk and branch sprays replace intersecting full-size
                    // tree cutouts around these exposed bends.
                    const FVector Ground=G.Bank.Ground(S,Offset);
                    const FVector Base=Ground-ZAxis*19.;
                    const FVector Stem=(ZAxis+Direction(A)*(.053*std::cos(A*3.7)))*(H*100.);
                    const FColor Bark=Colour(Birch?0xa6a696:0x634e3c);
                    const int32 Branches=Birch?11:29;
                    const FColor Tint=Tone(Colour(Birch?(K%3==0?0xa0934d:0x85914b):
                        (K%2==0?0x4b6751:0x4b6742)),.92+.19*R());
                    G.Limb(Base,Base+Stem*.951,H*1.06,H*.118,Bark,6);
                    for (int32 J=0;J<Branches;++J)
                    {
                        const double V=(J+.42)/Branches;
                        const double Spin=A+J*2.39996+.37*std::sin(3.*J+A);
                        const FVector Out=Direction(Spin), Across=Direction(Spin+Circle*.25);
                        const FVector Joint=Base+Stem*(Birch?.295+.519*V:.195+.714*V);
                        const double L=Width*100.*(.78+.35*R())*(1.-(Birch?.57:.75)*V);
                        const FColor Leaf=Tone(Tint,.9+.22*V+.081*std::sin(3.*Spin));
                        if (Birch)
                        {
                            const FVector Rise=Out*(.76*L)+ZAxis*(H*8.4);
                            const FVector Mid=Joint+Rise*.69;
                            G.Limb(Joint,Mid,H*.257,H*.046,Colour(0x634f43),3);
                            Trees.Foliage(Mid,Width*39.,H*(14.+R()*6.),Spin+.6,6,
                                Leaf,2,.42,Out*(L*.37)+Across*(L*.16));
                            if (J%2==0)
                                Trees.Foliage(Mid+Rise*.39,Width*27.,-H*10.8,Spin+1.53,6,
                                    Tone(Leaf,1.07),1,.51,Out*(L*.32));
                        }
                        else
                        {
                            const FVector End=Joint+(Out-ZAxis*(.4-.26*V))*L;
                            Trees.Bough(Joint,End,(ZAxis+Across*std::cos(Spin*2.38))*L*.81,Leaf);
                        }
                    }
                    if (!Birch)
                        Trees.Foliage(Base+Stem*.32,Width*62.,H*68.,A,K%3,Tint,1,.42,
                                      (Stem-ZAxis*(H*100.))*.68);
                }
                // Stagger the lower layer independently of accepted trunks,
                // tapering into short grasses near the fences and signs.
                for (int32 J=0;J<9;++J)
                {
                    const double Y=Offset+R()*4.2-2.1;
                    const double D=Along+Side*(Road.Width(U)+2.68+R()*5.7);
                    const bool Low=J%3!=0;
                    const double Height=Low?29.+R()*44.:71.+R()*99.;
                    const double Pad=Low?.71:Height*.0088;
                    if (std::abs(Y)<8. || !G.Bank.Fits(D,Y,Pad) ||
                        G.Sites.Occupied(D,Y,Pad) || FDrivJunctions::Blocks(D+G.Bank.Start,Y,Pad)) continue;
                    const FVector Foot=G.Bank.Ground(D,Y);
                    if (Low)
                    {
                        const double X=.67*std::cos(A+J), Z=.67*std::sin(A+J);
                        VergeLayer.Fan(G.Bank.Ground(D-X,Y-Z)-ZAxis*7.,
                            G.Bank.Ground(D+X,Y+Z)-ZAxis*7.,ZAxis*Height,
                            J%2?8:10,Colour(0xb8b4a1),.31);
                    }
                    else
                        VergeLayer.Foliage(Foot-ZAxis*(Height*.24),Height*.78,Height,A+J,7,
                                            Colour(K%3==0?0x6b783d:0x566e41),2,.31);
                }
            }
        }
    }
    G.GroveFaces+=(G.Faces.Num()-Before)/3;
}
