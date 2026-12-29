// Include after MaridalenArt.inl in ValleyArt. The geometry shares the
// existing terrain-cell batch, coordinate axes, culling and vertex colours.
struct FGrefsenSite : FMaridalenSite
{
    using FMaridalenSite::FMaridalenSite;

    void Pitch()
    {
        constexpr uint32 White=0xedeedf, Steel=0x738188, Rim=0x31433d;
        // The pitch surface is inset from the surveyed rectangle to allow
        // for the goal nets, runoff and floodlights. All dimensions are metres.
        Block(0.,0.,-3.5,105.,68.,.035,Rim);
        for(int I=0;I<14;++I)
            Mesh.Panel(At(-48.75+I*7.5,0.,.043),X*3.75,Y*34.,Col(I%2?0x38855a:0x438e61));
        auto Line=[&](double A,double B,double L,double W){
            Mesh.Panel(At(A,B,.063),X*(L*.5),Y*(W*.5),Col(White));
        };
        Line(0.,0.,.16,64.);
        Line(0.,0.,.44,.44);
        for(int I=0;I<42;++I){
            const double T=(I+.5)*UE_TWO_PI/42.;
            V N=X*std::cos(T)+Y*std::sin(T);
            Mesh.Panel(At(0.,0.,.065)+N*9.15,N*.079,(Y*std::cos(T)-X*std::sin(T))*.692,Col(White));
        }
        for(double S:{-1.,1.}){
            Line(S*50.,0.,.16,64.);Line(0.,S*32.,100.,.16);Line(S*39.,0.,.4,.4);
            for(double Depth:{5.5,16.5}){
                double Half=Depth+3.66;
                Line(S*(50.-Depth),0.,.16,2.*Half);
                for(double Side:{-1.,1.})Line(S*(50.-Depth*.5),Side*Half,Depth,.16);
            }
            for(double Side:{-1.,1.}){
                Block(S*50.,Side*3.66,.05,.133,.133,2.51,White);
                Block(S*52.,Side*3.66,.05,.072,.072,2.34,Steel);
                Block(S*51.,Side*3.66,2.28,2.,.07,2.35,Steel);
                // Two banks of high mounted lamps over the touchlines.
                V Base=At(S*31.,Side*33.44,.04);
                Mesh.Pole(Base,Base+Z*16.2,.195,.109,Col(Steel));
                Block(S*31.,Side*33.44,15.65,3.6,.38,16.77,0x34404b);
                for(int I=-2;I<=2;++I)for(int J=0;J<2;++J)
                    Block(S*31.+I*.7,Side*33.21,15.73+J*.51,.593,.15,16.14+J*.51,0xf4efcf);
            }
            Block(S*50.,0.,2.38,.13,7.44,2.51,White);
            Block(S*52.,0.,2.28,.07,7.42,2.35,Steel);
            for(int I=-7;I<=7;++I)Block(S*52.,I*.47,.06,.028,.028,2.31,0xcdd5d1);
            for(int I=1;I<=4;++I)Block(S*52.,0.,I*.47,.024,7.3,I*.47+.024,0xcdd5d1);
        }
    }

    void Lodge()
    {
        // A west-facing timber hall, a lower service wing to the northeast
        // and the glazed end of the restaurant visible from the hairpin.
        constexpr uint32 Slate=0x51423b, Fir=0x372d29, Siding=0x443833, Stone=0x78695a;
        constexpr uint32 Red=0xb23525, Trim=0xefe9d6, Pane=0x446071, Deck=0xb29979;
        auto Wing=[&](double U,double W,double HalfU,double HalfW,double Eave,double Ridge){
            Block(U,W,-6.,2.*HalfU+.16,2.*HalfW+.16,.05,Stone);
            Block(U,W,.03,2.*HalfU,2.*HalfW,Eave,Fir);
            for(double S:{-1.,1.}){
                V Peak=At(U,W,Ridge),Edge=At(U+S*(HalfU+.63),W,Eave-.2);
                const V Run=Y*(S*(HalfW+.67));
                Mesh.Quad(Edge-Run,Edge+Run,Peak+Run,Peak-Run,Col(Slate));
                Mesh.Box(Edge,X*.098,Y*(HalfW+.68),Z*.129,Col(Red));
                V End=At(U,W+S*HalfW,Eave);
                Mesh.Tri(End+X*(HalfU*S),End-X*(HalfU*S),End+Z*(Ridge-Eave),Col(Siding));
                for(double Side:{-1.,1.}){
                    V A=Peak+Run*Side,B=Edge+Run*Side;
                    Mesh.Pole(A,B,.112,.112,Col(Fir),5);
                }
            }
            Mesh.Box(At(U,W,Ridge),X*.144,Y*(HalfW+.72),Z*.111,Col(0x524c45));
        };
        Wing(-11.63,0.,5.36,20.45,4.05,6.97);
        Wing(4.32,-12.19,10.55,4.64,3.85,5.63);
        Wing(19.61,-8.89,4.76,7.91,4.05,6.74);
        Wing(-11.67,0.,6.02,4.76,6.95,8.91);
        for(double S:{-1.,1.}){
            Block(-11.61,S*12.85,5.64,.78,.89,8.32,0xb3a695);
            Block(-11.61,S*12.85,8.26,.94,1.05,8.56,0x605b54);
            for(int I=0;I<29;++I)
                Block(-17.02,S*(4.99+I*.525),0.,.065,.06,3.86,Siding);
        }
        // White painted muntins stand clear of the glazing on each face.
        auto Window=[&](V Mid,V Out,V Across,double H,double W){
            Mesh.Panel(Mid,Across*(W+.074),Z*(H+.081),Col(Trim));
            Mesh.Panel(Mid+Out*.022,Across*W,Z*H,Col(Pane));
            Mesh.Box(Mid+Out*.05,Across*.036,Z*H,Out*.034,Col(Trim));
            for(double T:{-.32,.34})
                Mesh.Box(Mid+Out*.06+Z*(H*T),Across*W,Z*.028,Out*.033,Col(Trim));
        };
        for(double S:{-1.,1.}){
            for(int I=0;I<5;++I)
                Window(At(-17.11,S*(6.18+I*2.93),2.04),-X,-Y,.966,.737);
            for(int I=-2;I<=2;++I)
                Window(At(-11.63+I*1.92,S*20.53,2.11),Y*S,X*(-S),1.3,.796);
            Window(At(-17.78,S*3.46,2.01),-X,-Y,.94,.59);
            for(double T:{1.1,3.37})Window(At(-17.78,S*T,5.28),-X,-Y,.86,.755);
            Block(-17.02,S*20.51,-.02,.25,.29,3.96,Red);
            Block(-6.26,S*20.51,-.02,.25,.29,3.96,Red);
            Block(-17.84,S*1.55,.02,.32,.276,2.89,Red);
            Block(-17.84,S*.64,.1,.14,1.11,2.66,0x773d22);
            Window(At(-17.93,S*.64,1.87),-X,-Y,.59,.38);
            V Cap=At(-18.01,S*1.86,2.82);
            Mesh.Pole(Cap,At(-18.01,0.,3.69),.137,.134,Col(Red));
        }
        Block(-17.91,0.,2.69,.42,3.82,2.95,Red);
        Block(-17.85,0.,3.05,.09,1.22,3.27,0xcb9e56);
        // The road circles past the courtyard. Glaze the wings that face
        // the finish and carry the granite plinth around the near gable.
        for(int I=-2;I<=2;++I){
            Window(At(4.33+I*4.18,-7.46,2.16),Y,-X,.84,.93);
            Window(At(19.61+I*1.74,-.91,2.16),Y,-X,.89,.62);
            Window(At(-6.19,I*3.+10.,2.08),X,Y,.95,.84);
        }
        for(double S:{-1.,1.}){
            Block(19.61+S*4.72,-.92,0.,.24,.25,4.02,Red);
            Block(19.61+S*4.72,-8.89,3.86,.27,16.05,4.01,Red);
        }
        Block(-11.63,20.59,-.16,10.91,.52,.07,Red);
        Block(-11.63,20.52,-2.85,2.13,.24,-.21,0x85402a);
        Block(-11.63,20.67,-2.85,.083,.09,-.21,0x4f3626);
        for(int I=-3;I<=3;++I)
            Block(-11.63+I*1.53,20.59,-.21,1.44,.24,-.02,0x564a3d);

        // Rough stone undercroft and the stepped terrace on the downhill
        // side. Staggered courses reach below grade on the steep approach.
        Block(-24.,0.,-7.,14.6,40.84,-2.75,0x675b53);
        Block(-24.,0.,-2.78,14.62,40.88,-2.61,0xab9c84);
        Block(-19.,-.2,-2.66,5.1,25.5,.06,Stone);
        Block(-19.,-.2,.06,5.18,25.6,.23,Slate);
        FRandomStream Ashlar(372);
        for(int J=0;J<10;++J){
            for(double T=-17.;T<-6.35;){
                double Next=FMath::Min(-6.29,T+.46+.96*Ashlar.FRand());
                if(Next-T>.051&&(T>-10.53||Next<-12.74||J<3))
                    Mesh.Panel(At((T+Next)*.5,20.56,-3.89+.381*J),
                               -X*((Next-T)*.5-.021),Z*.174,Col(0xa2957f,.57+.54*Ashlar.FRand()));
                T=Next;
            }
        }
        for(int J=0;J<7;++J){
            for(double Offset=-12.83;Offset<12.5;){
                double Next=FMath::Min(12.59,Offset+.44+1.12*Ashlar.FRand());
                if(Next-Offset>.05)
                    Mesh.Panel(At(-21.575,(Offset+Next)*.5,-2.415+.376*J),
                               -Y*((Next-Offset)*.5-.021),Z*.17,Col(0x9e8e7d,.62+.58*Ashlar.FRand()));
                Offset=Next;
            }
        }
        for(double S:{-1.,1.}){
            for(int Step=0;Step<14;++Step){
                double H=.19-Step*.2;
                Block(-19.23,S*(12.8+Step*.425),-2.7,4.52,.44,H,Stone);
                Block(-19.23,S*(12.8+Step*.425),H-.051,4.58,.46,H+.018,Deck);
            }
        }
        Block(-23.44,0.,-.24,4.27,23.23,-.055,Slate);
        for(int I=-3;I<=3;++I){
            Block(-25.26,I*3.71,-2.63,.177,.19,-.15,Red);
            Block(-25.26,I*3.71,-2.64,.29,.35,-2.29,Stone);
        }
        for(int I=-4;I<=4;++I){
            double B=I*3.84;
            Block(-28.,B,-1.99,1.33,2.29,-1.88,Deck);
            for(double S:{-1.,1.}){
                Block(-28.,B+.76*S,-2.64,1.04,.13,-1.93,Fir);
                Block(-28.+S*.95,B,-2.32,.33,2.29,-2.22,Deck);
                for(double T:{-.76,.76})Block(-28.+S*.95,B+T,-2.64,.14,.14,-2.28,Fir);
            }
        }
        // Norwegian flag over the approach. Fold both visible faces through
        // the same three sections so there are no gaps between the colours.
        const V Foot=At(-29.28,18.85,-2.58);
        Mesh.Pole(Foot,Foot+Z*13.6,.111,.055,Col(Trim),8);
        static constexpr double Across[]={0.,6.,7.,9.,10.,16.,22.};
        static constexpr double Down[]={0.,6.,7.,9.,10.,16.};
        auto Flag=[&](double U,double H){
            return Foot+(Y-X)*(U*.136)+(X+Y)*(.191*std::sin(.326*U))+Z*(13.36-H*.192-.022*U);
        };
        for(int I=0;I<6;++I)for(int J=0;J<5;++J){
            const Tint Paint=Col(I==2||J==2?0x102b55:(I>0&&I<4)||(J>0&&J<4)?0xffffff:0xc82b3f);
            V A=Flag(Across[I],Down[J]),B=Flag(Across[I+1],Down[J]);
            V C=Flag(Across[I+1],Down[J+1]),D=Flag(Across[I],Down[J+1]);
            Mesh.Quad(A,B,C,D,Paint);Mesh.Quad(A,D,C,B,Paint);
        }
    }
};

static void GrefsenSite(Batch& B,const Prop& A)
{
    if(A.Label==TEXT("PITCH"))FGrefsenSite(B,A,105.,68.).Pitch();
    else if(A.Label==TEXT("SPORTSSTUE"))FGrefsenSite(B,A,48.91,41.09).Lodge();
}
