// Holmenkollen. All dimensions relative to the original landing hill.
// The outer faces are visible in profile from the road and the photo tour.
static void DrivStands(const FArenaSpace& A)
{
    const FColor Stone=Paint(0x737a7b), Silver=Paint(0xb6c2c5), Zinc=Paint(0xd4d9d8);
    const FColor Steel=Paint(0x354353), Blue=Paint(0x2e6172), Pine=Paint(0x986743);
    const FColor Window=Paint(0x3e5968), Reflector=Paint(0xffebcd);
    FBatch& B=A.Mesh;
    for (int32 I=-1;I<=1;I+=2)
    {
        const double Side=I;
        // Retain the stand footprint. Expose the steps, recess the service
        // level and carry the deck down into the arena on a solid plinth.
        A.Block(-78.,Side*20.3,-8.52,86.,18.3,18.,Stone);
        for (int32 J=0;J<12;++J)
        {
            const double L=12.+J*1.56,Z=2.60+.68*J;
            A.Block(-78.,Side*L,Z*.5,86.,1.565,Z,J%2?Silver:Stone);
            A.Block(-78.,Side*(L-.59),Z+.09,86.,.39,.18,Blue);
        }
        // Glazed gallery and shadow line below the roof lip.
        A.Block(-78.,Side*29.92,4.99,86.2,.68,10.3,Steel);
        A.Block(-78.,Side*30.33,8.21,86.,.38,2.41,Window);
        A.Block(-78.,Side*30.15,10.26,87.,2.16,.43,Zinc);
        A.Block(-78.,Side*30.51,6.87,86.4,1.01,.37,Silver);
        A.Block(-78.,Side*30.51,1.45,86.4,1.01,.53,Stone);
        for (int32 Bay=0;Bay<16;++Bay)
        {
            const double X=-121.+Bay*5.375;
            A.Block(X,Side*30.64,5.64,.31,.59,8.64,Silver);
            A.Block(X+2.6875,Side*30.65,8.2,.15,.23,2.36,Zinc);
            if (Bay%5==2)
                A.Block(X+2.6875,Side*30.33,4.17,4.98,.31,4.82,Blue);
            else
            {
                const auto Stain=Shade(Pine,.89+.11*std::cos(Bay*1.36));
                // Wider panels keep the seams stable from 130–240 m.
                for (int32 Panel=0;Panel<3;++Panel)
                    A.Block(X+1.04+1.645*Panel,Side*30.32,4.19,1.47,.24,4.94,
                        Shade(Stain,Panel==1?.85:1.));
            }
        }
        A.Block(-35.,Side*30.64,5.64,.31,.59,8.64,Silver);
        // Railings, stair nosings and end buttresses on the stepped gables.
        for (int32 End=-1;End<=1;End+=2)
        {
            const double X=-78.+43.*End;
            for (int32 J=0;J<12;++J)
            {
                const double L=12.+J*1.56,Z=2.60+.68*J;
                A.Block(X+.11*End,Side*L,Z-.27,.25,1.58,.54,Zinc);
                A.Block(X+.09*End,Side*L,(Z-1.)*.5,.25,.32,Z+1.,Steel);
                B.Pole(A.P(X,Side*L,Z),A.P(X,Side*L,Z+1.24),6.,6.,Silver,4);
            }
            B.Pole(A.P(X,Side*12.,3.84),A.P(X,Side*29.16,11.32),10.,10.,Steel,5);
        }
        for (int32 J=0;J<3;++J)
        {
            const double X=-113.+42.*J;
            B.Pole(A.P(X,Side*31.,-5.7),A.P(X,Side*31.,21.5),37.,16.,Stone,6);
            A.Block(X,Side*31.,21.8,4.8,.99,2.15,Steel);
            for (int32 Column=-2;Column<=2;++Column)
                for (int32 Row=-1;Row<=1;Row+=2)
                    A.Block(X+.89*Column,Side*30.48,21.8+.45*Row,.74,.12,.70,Reflector);
            A.Block(X,Side*31.55,21.8,4.36,.17,1.64,Stone);
            B.Pole(A.P(X,Side*31.,19.2),A.P(X-2.,Side*31.,20.98),11.,8.,Steel,4);
            B.Pole(A.P(X,Side*31.,19.2),A.P(X+2.,Side*31.,20.98),11.,8.,Steel,4);
        }
    }
    // Taper the summer landing mat into the run-out. The old single
    // floating quad left a daylight slot between the terraces and takeoff.
    auto Top=[&](double T,double Side)
    {
        const double U=T*T*(2.-T);
        return A.P(-133.+104.*T,Side*(9.-5.*T),.6+12.4*U);
    };
    for (int32 J=0;J<24;++J)
    {
        const double T=J/24.,U=(J+1)/24.;
        B.Quad(Top(T,-1.),Top(U,-1.),Top(U,1.),Top(T,1.),Paint(J%2?0x53926b:0x4e8762));
        for (int32 I=-1;I<=1;I+=2)
        {
            const FVector L=Top(I>0?U:T,I),R=Top(I>0?T:U,I);
            const FVector Foot=Up*2600.;
            B.Quad(L-Foot,R-Foot,R,L,Stone);
            B.Pole(L,R,13.,13.,Zinc,4);
            B.Pole(L+Up*95.,R+Up*95.,7.,7.,Steel,4);
            B.Pole(L,L+Up*95.,6.,6.,Silver,4);
        }
    }
}
