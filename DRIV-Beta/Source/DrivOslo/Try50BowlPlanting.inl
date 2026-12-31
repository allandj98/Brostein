// West verge of Holmenkollveien, projected onto the live road bank. The near
// edge of OSM wood W102811105 lies about 11 to 13 m left of the centreline.
// The bank stays low near the arena so both the jump and the entrance read.
// All scatters are independent of the existing road and woodland streams.
static void ArenaWestFlora50(FAutumn& G,UProceduralMeshComponent* Parent)
{
    if(G.Bank.Length<5500. || G.Bank.Start!=0.)return;
    UMaterialInterface* Mat=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/DrivMaterials/M_DrivCanopy.M_DrivCanopy"),nullptr,LOAD_NoWarn);
    if(!Mat)return;
    const auto& Bank=G.Bank;
    const auto Clear=[&](double D,double A,double R){
        // The arena walkway reaches 5.59 m. The dropped curb starts at
        // 2660.9 m. Keep the complete footprint on the grass, including lean.
        if(D-R<2480. || D+R>2659.75 || A-R<5.99 || A+R>44.)return false;
        return Bank.Fits(D,-A,R) && !G.Sites.Occupied(D,-A,R);
    };
    const auto Surface=[&](double D,double A){return Bank.Ground(D,-A);};
    for(int32 Cell=0;Cell<3;++Cell)
    {
        FLeafLayer Greens;
        FRandomStream Seed(718031+Cell*13291);
        const auto R=[&](){return double(Seed.FRand());};
        const double StartD=2480.+60.*Cell;
        // The road verge is mown short. Behind it, broad drifts overlap along
        // the contour. Sample each end on the same ground as the road mesh.
        for(int32 Patch=0;Patch<345;++Patch)
        {
            const double S=StartD+60.*R();
            const double T=R();
            const double Outer=Cell==2?36.:26.;
            const double A0=6.35+Outer*T*T;
            const double Moist=.52*std::sin(.201*S+.49*A0)+.29*std::sin(.85*S-.95*A0)
                              +.19*std::cos(.47*S+.31*A0);
            if(Moist<-.18 && R()<.66)continue;
            const bool Dry=Moist<-.24 || (A0<8.6 && R()<.42);
            const bool Flowers=Moist>.12 && R()<.23;
            const int32 Bloom=Moist>.69?12:(R()<.36?14:13);
            const double Angle=Circle*R();
            const double Width=.19+.28*R();
            const double BaseH=(A0<8.2?17.:A0<12.?24.:33.)*(.84+.66*R());
            const int32 Count=2+int32(4.*R());
            for(int32 N=0;N<Count;++N)
            {
                const double U=Angle+N*2.39996;
                const double D=S+std::cos(U)*(.23+.64*R())*N;
                const double A=A0+std::sin(U)*(.21+.39*R())*N;
                const double Rad=Width*(.77+.64*R());
                if(!Clear(D,A,Rad+.17))continue;
                const double H=BaseH*(.78+.46*R());
                const double Heading=U+.67*R();
                const int32 Tile=Flowers && N==1?Bloom:Dry?10:(R()<.57?8:9);
                const FColor Tint=Tone(Colour(Dry?0xb4a581:Moist>.1?0x97aa75:0xadac86),.82+.25*R());
                const auto Blade=[&](double B,double W,double Height,int32 Kind){
                    const double X=W*std::cos(B),Y=W*std::sin(B);
                    const FVector L=Surface(D-X,A-Y)-ZAxis*4.3;
                    const FVector E=Surface(D+X,A+Y)-ZAxis*4.3;
                    const FVector Rise=ZAxis*Height+Bank.ForwardAt(D)*(Height*(.05+.12*std::sin(B)));
                    Greens.Fan(L,E,Rise,Kind,Tint,.31);
                };
                Blade(Heading,Rad,H,Tile);
                Blade(Heading+1.47,Rad*.77,H*.87,Dry?10:9);
            }
        }
        // Scattered thickets on the mapped woodland side. Higher birch shoots
        // below the bend, only low rowan and willow scrub opposite the stands.
        for(int32 K=0;K<25;++K)
        {
            const double S=StartD+R()*60.;
            const double A0=13.7+R()*25.;
            const double Exposure=.42+.31*std::sin(S*.27+A0*.35)+.25*std::cos(S*.094-A0*.51);
            if(Exposure<.21)continue;
            const double Heading=R()*Circle;
            const int32 Count=3+int32(4.*R());
            for(int32 J=0;J<Count;++J)
            {
                const double U=Heading+J*2.39996;
                const double D=S+std::cos(U)*J*.86;
                const double A=A0+std::sin(U)*J*.62;
                const double H=(47.+96.*R())*(J==0?1.16:.77)*(A>22.?1.:.76);
                const double W=H*(.56+.37*R());
                if(!Clear(D,A,W*.018+.13))continue;
                const FVector Foot=Surface(D,A)-ZAxis*(H*.13);
                const FColor Hue=Tone(Colour(Exposure>.67?0x637e38:0x758f4a),.75+.31*R());
                Greens.Foliage(Foot,W,H,U,7,Hue,4,.40,Direction(U)*(H*.095));
            }
        }
        // A few exposed stems, confined to the lower woodland bank. Emitted
        // after the original mesh so the extra stems cannot affect its budget.
        for(int32 J=0;J<18 && Cell<2 && G.Remaining()>=28;++J)
        {
            const double D=StartD+R()*60., A=17.+R()*23.;
            const double H=(D<2532.?315.:170.)*(.67+.61*R());
            const double W=H*(.28+.12*R()), U=Circle*R();
            if(!Clear(D,A,W*.017+.27))continue;
            const FVector Foot=Surface(D,A)-ZAxis*13.;
            const FVector Axis=ZAxis*H+Direction(U)*(H*.051);
            const FColor Hue=Tone(Colour(R()<.48?0x779646:0x69863e),.83+.23*R());
            G.Limb(Foot,Foot+Axis*.84,H*.013,H*.003,Colour(0x887b69),5);
            Greens.CopseCrown(Foot,Axis,W,U,Hue,true);
            Greens.Foliage(Foot+Axis*.06,W*.67,H*.43,U+.44,7,Tone(Hue,.77),3,.26);
        }
        Greens.Draw(Parent,Mat,20400.f);
    }
}
