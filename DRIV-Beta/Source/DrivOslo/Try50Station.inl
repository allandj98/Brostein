// Holmenkollen, W120101892 + W120101946. Track axes and building corners
// from OSM, platform datum fitted to the 10 m DTM on both sides of the cut.
static void Try50Station(FWorld& W)
{
    const double S=2208.-W.Start;
    if(S<0. || S>W.Length || !W.Batch.Fits(15900)) return;
    FBatch& M=W.Batch;
    const FVector Datum=Up*(W.Centre(S).Z-27932.);
    const FVector Origin=FVector(82830.,-56654.,27732.)+Datum;
    const FVector Axis=Radial(Turn*(297.3/360.));
    const FArenaSpace A(M,Origin,Axis);
    const FColor Cream=Paint(0xdbcdb6),Cast=Paint(0x94958e),White=Paint(0xd6d6ce);
    const FColor Metal=Paint(0x758287),Dark=Paint(0x444a4c),Iron=Paint(0x333538);
    const FColor Glass=Paint(0x586e78),Roof=Paint(0x94472f),Beam=Paint(0x755441);
    const auto P=[&](double X,double Y,double H){return A.P(X,Y,H+.011*X);};
    const auto Panel=[&](double X,double End,double L,double R,double H,FColor Color){
        M.Quad(P(X,L,H),P(End,L,H),P(End,R,H),P(X,R,H),Color);
    };
    // Twin track with insulated conductor rails. Rails maintain the track
    // gauge even where the line curves under Lillevannsveien.
    const FVector Nodes[]={
        FVector(77609.,-50455.,27140.)+Datum,FVector(80374.,-53579.,27365.)+Datum,
        FVector(81169.,-54489.,27467.)+Datum,FVector(81753.,-55267.,27532.)+Datum,
        FVector(82244.,-56049.,27568.)+Datum,FVector(82636.,-56738.,27615.)+Datum,
        P(126.,-2.11,-1.17),P(153.,-2.11,-.23)};
    for(int32 I=0;I<7;++I)
    {
        const FVector D=Nodes[I+1]-Nodes[I];
        const FVector Side=FVector::CrossProduct(Up,FDrivRoadFrame::Flat(D));
        const auto Pt=[&](double T,double Y,double H){return Nodes[I]+D*T+(Side*Y+Up*H)*100.;};
        const int32 Count=FMath::CeilToInt32(D.Size()/73.);
        for(double Y:{.0,4.21})
        {
            M.Quad(Pt(.0,Y-1.85,-.2),Pt(1.,Y-1.85,-.2),
                   Pt(1.,Y+1.85,-.2),Pt(.0,Y+1.85,-.2),Paint(0x665e54));
            for(double L:{-.7175,.7175})
                M.Pole(Pt(0.,Y+L,.0),Pt(1.,Y+L,.0),7.,7.,Metal,4);
            M.Pole(Pt(0.,Y+(Y>2.?-1.27:1.27),.15),Pt(1.,Y+(Y>2.?-1.27:1.27),.15),8.,8.,White,4);
            for(int32 J=0;J<Count;++J)
            {
                const double T=double(J)/Count,U=(J+.28)/Count;
                M.Quad(Pt(T,Y-1.34,-.061),Pt(U,Y-1.34,-.061),
                       Pt(U,Y+1.34,-.061),Pt(T,Y+1.34,-.061),Shade(Cast,.78+.078*std::cos(J)));
            }
        }
    }
    for(double Side:{-1.,1.})
    {
        const double End=Side>0.?116.:126.;
        const double L=Side>0.?3.77:-7.68,R=Side>0.?7.68:-3.77;
        Panel(0.,End,L,R,.0,Paint(0x8e8a82));
        Panel(0.,End,L+(Side>0.?0.:3.32),R-(Side>0.?3.32:0.),.021,White);
        Panel(0.,End,L+(Side>0.?.68:3.10),R-(Side>0.?3.10:.68),.022,Paint(0xd1ad62));
        for(double Y:{L,R})
        {
            const double First=Y==L?0.:End,Last=End-First;
            M.Quad(P(First,Y,-4.1),P(Last,Y,-4.1),P(Last,Y,0.),P(First,Y,0.),Cast);
        }
        M.Quad(P(0.,R,-3.5),P(0.,L,-3.5),P(0.,L,0.),P(0.,R,0.),Cast);
        const double Y=7.36*Side;
        for(int32 I=0;I<=14;++I)
        {
            const double X=I*8.;
            A.Block(X,Y,.54+.011*X,.085,.085,1.1,Dark);
            if(I%2==0)
            {
                A.Block(X,Y,1.91+.011*X,.144,.144,3.93,Metal);
                A.Block(X,Y-1.26*Side,3.88+.011*X,.24,2.82,.116,Metal);
                for(double D:{.45,1.33,2.21})
                    A.Block(X,Y-D*Side,3.78+.011*X,.33,.68,.135,White);
                M.Pole(P(X,Y,3.34),P(X,Y-Side*1.45,3.85),4.,4.,Metal,5);
            }
            if(I%4==1)
            {
                A.Block(X,Y-.52*Side,.46+.011*X,3.19,.47,.12,Beam);
                A.Block(X,Y-.27*Side,.72+.011*X,3.19,.085,.44,Beam);
                for(double J:{-1.2,1.2})A.Block(X+J,Y-.52*Side,.22+.011*X,.11,.41,.54,Iron);
            }
        }
        M.Pole(P(.0,Y,1.03),P(112.,Y,1.03),5.,5.,Dark,5);
        M.Pole(P(.0,Y,.4),P(112.,Y,.4),3.,3.,Metal,4);
    }
    for(double X:{13.,58.,92.})
    {
        const FArenaSpace Shelter(M,P(X,-6.89,0.),Axis);
        Shelter.Block(0.,.59,2.73,6.4,2.6,.17,Dark);
        Shelter.Block(0.,.59,2.84,6.37,2.56,.06,Metal);
        for(int32 J=-2;J<=2;++J)
        {
            Shelter.Block(J*1.35,0.,1.36,.1,.14,2.72,Metal);
            if(J<2)Shelter.Block(J*1.35+.67,0.,1.41,1.26,.053,2.31,J==0?White:Glass);
        }
        Shelter.Block(.0,.0,1.48,5.55,.117,.092,White);
    }
    // The red tile roof, wood brackets and timber station house W149942123.
    const FArenaSpace Ticket(M,Datum+FVector(87357.,-67955.,27855.),A.Width);
    Ticket.Block(0.,0.,-3.6,9.5,10.4,7.35,Cast);
    Ticket.Gable(0.,0.,.08,4.71,5.12,3.52,7.93,Beam,Roof,Cream,13);
    Ticket.Block(-1.47,-1.24,7.5,.77,.67,3.54,Dark);
    for(double Side:{-1.,1.})
    {
        Ticket.Block(0.,Side*5.14,2.76,9.54,.22,.24,Cream);
        for(int32 I=-2;I<=2;++I)
        {
            Ticket.Block(I*1.87,Side*5.14,1.61,1.2,.14,1.85,Cream);
            Ticket.Block(I*1.87,Side*5.24,1.61,.99,.08,1.61,Glass);
            Ticket.Block(I*1.87,Side*5.3,1.61,.06,.065,1.66,Cream);
            M.Pole(Ticket.P(I*1.87+.76,Side*5.12,2.61),
                   Ticket.P(I*1.87+.76,Side*5.68,3.31),8.,9.,Beam,4);
        }
    }
    // Apartments W163290178 step up with the hill above the inbound track.
    for(int32 I=0;I<5;++I)
    {
        const FVector Start(86184.+515.*I,-57567.-1490.*I,28008.+58.*I);
        const FArenaSpace Home(M,Datum+Start,Radial((289./360.)*Turn));
        const FColor Render=I%2?Paint(0x605951):Paint(0x534c45);
        Home.Block(0.,0.,-3.68,15.96,12.32,7.56,Cast);
        Home.Block(0.,0.,6.,15.94,12.37,12.,Render);
        Home.Block(0.,0.,12.17,16.22,12.8,.42,Dark);
        if(I==0)
        {
            // Dark horizontal rainscreen around a projecting glazed bay
            // with cream structural surround and open rooftop pergola.
            Home.Block(-8.06,.0,6.11,.19,5.78,12.23,Iron);
            for(int32 K=0;K<42;++K)
            {
                Home.Block(-8.022,.0,.23+.282*K,.091,12.38,.043,Paint(0x827566));
            }
            for(double Edge:{-1.,1.})
            {
                Home.Block(-8.5,Edge*2.75,6.32,1.21,.41,12.76,Cream);
                Home.Block(-8.16,Edge*6.08,6.07,.51,.21,12.2,Dark);
                M.Pole(Home.P(-8.31,Edge*5.76,-.63),Home.P(-8.31,Edge*5.76,12.36),7.,7.,Metal,7);
                Home.Block(-8.68,Edge*2.74,12.76,2.57,.43,.29,White);
                Home.Block(-9.86,Edge*2.74,6.41,.25,.21,12.87,Metal);
            }
            for(int32 K=0;K<7;++K)
                Home.Block(-7.92-.33*K,0.,12.79,.17,5.57,.26,Paint(0xb89571));
            Home.Block(-8.86,.0,2.83,2.2,5.38,.26,Metal);
            Home.Block(-8.65,.0,1.4,.24,3.69,2.84,Dark);
            Home.Block(-8.82,.0,1.38,.17,2.95,2.57,Paint(0x637986));
            Home.Block(-8.95,.0,1.39,.09,.102,2.57,White);
            Home.Block(-9.39,.0,.02,2.06,4.96,.36,Cast);
            for(int32 K=1;K<4;++K)
            {
                const double F=K*3.;
                Home.Block(-8.56,.0,F+.02,2.88,5.43,.26,White);
                Home.Block(-8.21,.0,F+1.46,.29,5.17,2.77,Paint(K==2?0x71808a:0x526e7f));
                Home.Block(-8.41,.0,F+1.99,.14,5.09,.096,Metal);
                Home.Block(-9.98,.0,F+.64,.072,5.49,.89,Paint(0x637883));
                Home.Block(-9.98,.0,F+1.11,.14,5.63,.079,Iron);
                Home.Block(-9.97,.0,F+.29,.14,5.52,.063,Metal);
                for(int32 J=-2;J<=2;++J)
                {
                    Home.Block(-8.4,J*1.21,F+1.49,.11,.09,2.86,Metal);
                    Home.Block(-10.01,J*1.21,F+.63,.082,.071,.99,White);
                }
                for(double Side:{-1.,1.})
                    Home.Block(-9.04,Side*2.57,F+.61,1.89,.08,.97,Glass);
            }
            Home.Block(-6.6,-3.93,12.85,1.44,1.08,1.22,Dark);
            Home.Block(-6.6,-3.93,13.49,1.64,1.23,.145,Metal);
        }
        for(double Sign:{-1.,1.})
        {
            Home.Block(.0,Sign*6.22,5.96,6.88,.15,12.1,Iron);
            for(int32 Floor=0;Floor<4;++Floor)
            {
                const double H=1.53+Floor*3.;
                for(int32 J=-2;J<=2;++J)
                {
                    Home.Block(3.08*J,Sign*6.26,H,2.05,.17,2.27,Dark);
                    Home.Block(3.08*J,Sign*6.38,H,1.83,.05,2.07,Shade(Glass,1.+.13*std::sin(J+I*3.+Floor*2.3)));
                    Home.Block(3.08*J+.34,Sign*6.43,H,.079,.094,2.09,White);
                    if(I==0 && Sign<0. && std::abs(J)==2)
                    {
                        Home.Block(-8.04,J*2.34,H,.15,1.60,1.87,Dark);
                        Home.Block(-8.14,J*2.34,H,.07,1.39,1.71,
                            Paint((J==2 && Floor==1)?0xb6a48a:(Floor%2?0x687e89:0x4e697d)));
                        Home.Block(-8.23,J*2.34,H-.97,.42,1.93,.13,Cream);
                        Home.Block(-8.23,J*2.34,H+.24,.12,1.56,.066,White);
                        Home.Block(-8.24,J*2.25,H,.13,.077,1.83,Metal);
                        Home.Block(-8.24,J*1.86,H,.14,.098,2.02,Metal);
                        Home.Block(-8.26,J*1.81,H,.088,.12,2.94,Paint(0xac8867));
                    }
                }
                Home.Block(.0,Sign*7.14,H-1.36,6.94,2.07,.25,White);
                Home.Block(.0,Sign*8.12,H-.84,6.79,.09,.84,Glass);
                Home.Block(.0,Sign*8.12,H-.34,6.84,.12,.073,Dark);
                for(double Side:{-1.,1.})
                {
                    Home.Block(Side*3.4,Sign*8.14,H-(Floor==3?.38:0.),.21,.24,Floor==3?2.26:3.05,Metal);
                    Home.Block(Side*3.4,Sign*7.11,H-.84,.09,2.09,.82,Glass);
                }
            }
        }
    }
}

