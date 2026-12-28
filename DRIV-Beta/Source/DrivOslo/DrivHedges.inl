// Garden planting uses the accepted house list, not a second route layout.
// Work in metres on the surveyed side of each bend. Emit one shrub into
// exactly one existing near cell so a cell edge never doubles the hedge.
template<class Emit>
static void DrivHedgeSites(const FAutumn& G,double First,double Last,Emit Plant)
{
    if (First>=2020.) return;
    constexpr uint32 Colours[]={0x557033,0x426440,0x937137,0x8b4732,0x718033};
    for (const auto& Lot:G.Sites.Sites)
    {
        if (Lot.Garage || Lot.Station<First-16. || Lot.Station>=Last+16.) continue;
        const double Home=Lot.Station;
        const bool Right=Lot.Offset>0.;
        const double Y=Right?7.94:-6.65;
        const int32 Seed=FMath::RoundToInt32(std::abs(Home)*10.);
        if (Seed%6==0) continue; // Some lawns open to the street.
        const FColor Leaf=Colour(Colours[Seed%5]);
        for (int32 K : {-1,1})
        {
            if (K>0 && Seed%4==0) continue;
            const double End=K>0 ? Lot.HalfWidth+2. : 9.+Seed%7;
            const double H=102.+Seed%62;
            for (int32 J=0; ; ++J)
            {
                const double X=2.80+J*.94;
                if (X>End) break;
                const double S=Home+K*X;
                if (S<First || S>=Last || S<0. || S>=G.Bank.Length) continue;
                if (FDrivJunctions::Blocks(S+G.Bank.Start,Y,.9) || G.Sites.Occupied(S,Y,1.32) || !G.Bank.Fits(S,Y,1.32)) continue;
                const double F=std::sin(2.6*S);
                const double Top=H*(.975+.064*F)*(J==0 || X+.94>End?.80:1.);
                Plant(S,Y,Top,.38*S,Tone(Leaf,.94+.12*std::cos(S*1.7)));
            }
        }
    }
}
static void DrivHedges(const FAutumn& G,FLeafLayer& Layer,double First,double Last)
{
    DrivHedgeSites(G,First,Last,[&](double S,double Y,double H,double A,FColor C)
    {
        // The wide base sits below the sloping lawn. Only the tips sway.
        Layer.Foliage(G.Bank.Ground(S,Y)-ZAxis*26.,79.,H+26.,A,7,C,3,.17);
    });
}
