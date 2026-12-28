// Low heather, wind-bent shrubs and seed heads on the final open stretch.
// Reuse the last verge cell. No new draw section or change to forest RNG.
static void DrivSummitMeadow(FAutumn& G,FLeafLayer& Layer)
{
    if (G.Bank.Length<5500.) return;
    FRandomStream Local(2264963);
    const auto R=[&](){return double(Local.FRand());};
    for (int32 Side=-1;Side<=1;Side+=2)
    {
        // Leave the parking turn and the timing sign open.
        const double End=98.;
        for (double D=-85.;D<End;D+=.47)
        {
            if (Side<0 && D>-2. && D<42.) continue;
            const double S=G.Bank.Length+D+.35*R();
            const double A=Side*(5.6+R()*10.6);
            const double Patch=.51+.27*std::sin(D*.31+Side)+.22*std::cos(D*.17+A*.7);
            const double H=42.+120.*Patch*R();
            const FVector Centre=G.Bank.Ground(S,A);
            if (Patch>.34)
            {
                const FColor Leaves=Tone(Colour(Patch>.64?0x536335:0x6e8948),.84+.31*R());
                Layer.Foliage(Centre-ZAxis*(.16*H),.84*H,H,D*1.71,7,Leaves,3,.44);
            }
            if (D<-11.) continue;
            for(int32 J=0;J<4;++J)
            {
                const double Offset=Side*(4.18+R()*(.46+J*1.56));
                const FVector Root=G.Bank.Ground(S,Offset)-ZAxis*5.;
                const double High=21.+21.*R()+J*6.;
                Layer.Foliage(Root,31.+J*6.,High,R()*Circle,Patch>.61?10:8,
                    Tone(Colour(0xb6b686),.78+.25*R()),2,.25);
                if(J>0 && Patch>.44 && R()<.58)
                    Layer.Foliage(Root,43.,High*1.64,D*2.9,Patch>.68?14:13,Colour(0xdadacb),2,.37);
            }
        }
    }
}
