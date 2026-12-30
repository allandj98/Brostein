// The playable summit is compressed into 422 metres. Model the upper
// reaches and a return wheel on each service clearing, not the full valley.
// Tryvann ekspress and Hyttli are both four-seat chairlifts. In summer
// the line is stopped, with unloaded chairs hanging vertically from the haul rope.
static void SummerLifts(Batch& B,Batch& Ground,const V& Origin)
{
    const V East(0.,1.,0.),North(1.,0.,0.);
    const Tint Ink=Col(0x172638),Steel=Col(0x82959e),Silver=Col(0xc3d1d3),Rubber=Col(0x1d2528);
    const Tint Red=Col(0xc43a2b),White=Col(0xe9eddf),Glass=Col(0x335c72),Concrete=Col(0x92918a);
    auto Soil=[&](double A,double E){return Origin+V(A,E,TopRise(A)-.23);};
    auto BaseOf=[&](V P){return Soil(P.X-Origin.X,P.Y-Origin.Y);};
    auto BuildSummerLift=[&](V Start,V End,const TCHAR* Name,bool Express){
        const V D=(End-Start).GetSafeNormal2D(),S=V::CrossProduct(Z,D);
        const double Span=V::Dist2D(Start,End);
        const double Rail=2.65;
        const Tint Accent=Express?Red:Col(0x197db4);
        auto GroundAt=[&](double T,double U=0.){return BaseOf(Start+D*T+S*U);};
        // Mown summer corridor. Sample the same grade as the arrival area.
        const int Rows=FMath::CeilToInt(Span/4.);
        for(int I=0;I<Rows;++I){
            const double A=Span*I/Rows,C=Span*(I+1)/Rows;
            for(int K=-3;K<3;++K){
                const double U=K*2.45;
                const V Lift=Z*.052;
                Ground.Quad(GroundAt(A,U)+Lift,GroundAt(C,U)+Lift,
                    GroundAt(C,U+2.45)+Lift,GroundAt(A,U+2.45)+Lift,Col(K&1?0x758c49:0x7d9651,1.+.017*std::sin(.55*I)));
            }
        }
        // A detachable terminal with a rounded machinery hood, service
        // windows, a concrete plinth and the exposed horizontal bullwheel.
        auto Terminal=[&](V Centre,V F,V R,bool Upper){
            const double Height=Upper?5.36:5.15;
            const double Half=Upper?5.65:2.65;
            const V Pad=Centre+Z*(Upper?.82:.72);
            auto Box=[&](double A,double H,double L,double U,double W,double T,Tint C){
                B.Box(Pad+F*A+R*H+Z*L,F*U,R*W,Z*T,C);
            };
            Box(0.,0.,-.94,Half+3.7,5.34,.94,Concrete);
            Box(0.,0.,.015,Half+3.72,5.36,.025,Col(0x747f81));
            for(double Side:{-1.,1.}){
                Box(0.,Side*4.55,.058,Half+3.48,.1,.02,Col(0xf5ce3a));
                Box(Side*Half*.68,0.,1.85,.56,.85,1.86,Steel);
                Box(Side*Half*.68,0.,.55,.69,.98,.56,Accent);
                Box(Side*Half*.68,0.,3.76,.54,3.52,.35,Ink);
            }
            const V Axle=Centre+Z*Height;
            B.Pole(Pad,Axle+Z*.62,.48,.39,Ink,12);
            for(int J=0;J<32;++J){
                auto Circle=[&](int K){return F*std::cos(K*UE_TWO_PI/32.)+R*std::sin(K*UE_TWO_PI/32.);};
                const V A=Circle(J),C=Circle(J+1);
                B.Quad(Axle+A*Rail-Z*.21,Axle+C*Rail-Z*.21,Axle+C*Rail+Z*.21,Axle+A*Rail+Z*.21,Rubber);
                B.Quad(Axle+A*Rail-Z*.21,Axle+A*2.21-Z*.21,Axle+C*2.21-Z*.21,Axle+C*Rail-Z*.21,Accent);
                if(J%4==0)B.Pole(Axle,Axle+A*Rail,.15,.15,Steel,5);
            }
            // Ribbed oblong shell. The window strip wraps around both ends.
            const int N=24;
            auto Edge=[&](int J,double Radius,double Lift){
                const double Theta=(J+.5)*UE_TWO_PI/N;
                const double U=std::cos(Theta),V0=std::sin(Theta);
                return Axle+F*((U>0.?Half:-Half)+Radius*U)+R*(Radius*V0)+Z*Lift;
            };
            for(int J=0;J<N;++J){
                auto Ring=[&](double A,double H,double C,double K,Tint Colour){
                    B.Quad(Edge(J,A,H),Edge(J+1,A,H),Edge(J+1,C,K),Edge(J,C,K),Colour);
                };
                Ring(3.68,-.64,4.07,-.24,Ink);
                Ring(4.07,-.24,4.07,.06,Accent);
                Ring(4.07,.06,4.11,1.12,J%4==0?Col(0x43738b):Glass);
                Ring(4.11,1.12,4.14,1.49,White);
                Ring(4.14,1.49,3.68,1.85,Silver);
                B.Tri(Axle+Z*1.85,Edge(J,3.68,1.85),Edge(J+1,3.68,1.85),Silver);
                B.Pole(Edge(J,4.075,.03),Edge(J,4.115,1.16),.067,.067,Ink,4);
            }
            if(!Upper)return;
            for(double Side:{-1.,1.}){
                for(int K=-2;K<=2;++K)
                    B.Pole(Axle+R*(Side*4.05)+F*(K*1.85),Axle+R*(Side*4.08)+F*(K*1.85)+Z*1.18,.053,.06,Ink,4);
                const V Face=R*Side;
                Sign(B,{25,Centre+Face*4.13,std::atan2(-Face.Y,-Face.X),0.,Height+.63,0.,Name});
            }
            Sign(B,{25,Centre+F*(Half+4.13),std::atan2(-F.Y,-F.X),0.,Height+.63,0.,Name});
            // Gate rails and a timber operator booth on the outside apron.
            const double Side=Express?-1.:1.;
            const V Booth=BaseOf(Centre+R*(Side*7.08));
            B.Box(Booth+Z*.9,F*2.22,R*1.52,Z*1.15,Col(0x854735));
            B.Box(Booth+Z*2.47,F*2.18,R*1.5,Z*.56,Glass);
            B.Box(Booth+Z*3.04,F*2.57,R*1.85,Z*.15,Ink);
            for(int K=-2;K<=2;++K)for(double W:{-1.,1.}){
                B.Box(Booth+F*(K*1.05)+R*(W*1.5)+Z*2.48,F*.051,R*.06,Z*.49,Silver);
            }
            for(int K=0;K<5;++K){
                const V A=Pad-F*(Half+1.)+R*(K-2.);
                B.Pole(A,A+Z*1.1,.079,.079,Steel);
                B.Pole(A-F*2.1,A-F*2.1+Z*1.1,.079,.079,Steel);
                B.Pole(A+Z*1.1,A-F*2.1+Z*1.1,.069,.069,Accent);
            }
        };
        Terminal(Start,D,S,true);
        Terminal(End,-D,-S,false);
        // Cable and chairs share the same parabolic span interpolation.
        auto Chair=[&](V Grip,double Direction){
            const V F=D*Direction,R=S*Direction;
            const V Seat=Grip-Z*3.47;
            const V Bend=Grip-F*.63-Z*1.43;
            B.Box(Grip,F*.34,R*.115,Z*.105,Ink);
            B.Pole(Grip,Grip+Z*.25,.063,.065,Steel);
            B.Pole(Grip,Bend,.076,.068,Silver,7);
            B.Pole(Bend,Bend-Z*.49,.067,.067,Silver,7);
            const V Beam=Bend-Z*.48;
            B.Pole(Beam-R*1.26,Beam+R*1.26,.075,.075,Silver);
            for(double Side:{-1.,1.}){
                const V Joint=Seat-F*.39+R*(Side*1.28);
                B.Pole(Beam+R*(Side*1.24),Joint,.065,.065,Silver);
                B.Pole(Joint,Joint+F*.78,.059,.06,Silver);
                B.Pole(Joint+Z*.9,Seat+F*.59+Z*.43+R*(Side*1.28),.047,.047,Steel);
            }
            B.Pole(Seat+F*.59+Z*.43-R*1.28,Seat+F*.59+Z*.43+R*1.28,.051,.051,Rubber);
            B.Box(Seat-Z*.075,F*.384,R*1.29,Z*.085,Ink);
            B.Box(Seat-F*.39+Z*.5,F*.058,R*1.28,Z*.36,Accent);
            for(int K=0;K<4;++K){
                const V C=Seat+R*((K-1.5)*.635);
                B.Box(C+Z*.085,F*.34,R*.296,Z*.079,Rubber);
                B.Box(C-F*.319+Z*.48,F*.068,R*.295,Z*.334,Ink);
                B.Box(C-F*.32+Z*.79,F*.074,R*.294,Z*.052,Accent);
            }
            for(double Side:{-1.,1.}){
                const V A=Seat+F*.59+Z*.43+R*(Side*.62);
                B.Pole(A,A-Z*.89,.031,.031,Steel);
                B.Pole(A-Z*.89-R*.42,A-Z*.89+R*.42,.048,.048,Rubber);
            }
        };
        const int Sections=Express?6:3;
        auto Support=[&](int I){
            const double T=I==0?0.:I==Sections?Span:Span*(I-.29)/(Sections-.52);
            const V Base=GroundAt(T);
            const double H=I==0?5.36:I==Sections?5.15:10.55+1.35*std::sin(I*1.71);
            const V Top=Base+Z*H;
            if(I>0 && I<Sections){
                B.Box(Base,D*1.08,S*1.08,Z*.53,Concrete);
                B.Pole(Base+Z*.37,Top+Z*.39,.51,.32,Steel,12);
                B.Pole(Base+Z*.43,Base+Z*2.4,.565,.55,Accent,10);
                B.Box(Top+Z*.36,D*.26,S*3.44,Z*.21,Ink);
                for(double Side:{-1.,1.}){
                    B.Pole(Top-Z*1.46,Top+S*(2.13*Side)+Z*.28,.114,.114,Steel);
                    const V RailBase=Top+S*(Side*Rail);
                    B.Box(RailBase-Z*.25,D*1.72,S*.128,Z*.097,Steel);
                    for(int J=0;J<6;++J){
                        const V C=RailBase-Z*.188+D*((J-2.5)*.576);
                        B.Pole(C-S*.13,C+S*.13,.196,.196,Rubber,8);
                        B.Pole(C-S*.15,C+S*.15,.078,.078,Silver,6);
                    }
                    const V L=Base-D*.52+S*(Side*.23);
                    B.Pole(L,L+Z*(H+1.42),.041,.041,Silver,4);
                }
                for(double H0=.78;H0<H+1.4;H0+=.42){
                    const V Rung=Base-D*.52+Z*H0;
                    B.Pole(Rung-S*.23,Rung+S*.23,.026,.026,Silver,4);
                }
                B.Box(Top+Z*.65,D*.71,S*3.55,Z*.062,Steel);
                for(double Side:{-1.,1.}){
                    const V F=Top+Z*.64+D*(Side*.61);
                    B.Pole(F+Z*.94-S*3.46,F+Z*.94+S*3.46,.043,.043,Col(0xfac338),4);
                    for(double J:{-3.42,-1.14,1.14,3.42})
                        B.Pole(F+S*J,F+S*J+Z*.94,.043,.043,Silver,4);
                }
            }
            return Top;
        };
        V From=Support(0);
        for(int I=1;I<=Sections;++I){
            const V To=Support(I);
            const double Sag=(I==1 || I==Sections)?.25:1.02;
            for(double Side:{-1.,1.}){
                auto Point=[&](double T){return From+(To-From)*T+S*(Rail*Side)-Z*(4.*Sag*T*(1.-T));};
                for(int K=0;K<16;++K)B.Pole(Point(K/16.),Point((K+1)/16.),.055,.055,Ink,5);
                for(int K:{4,8,12}){
                    const double U=(K+(Side>0.?1:-1))/16.;
                    if((I==1 && U*V::Dist2D(From,To)<12.) || (I==Sections && (1.-U)*V::Dist2D(From,To)<8.))continue;
                    Chair(Point(U),Side);
                }
            }
            From=To;
        }
    };
    BuildSummerLift(Soil(360.,-4.),Soil(89.,-8.),TEXT("TRYVANN EKSPRESS"),true);
    BuildSummerLift(Soil(316.,-56.),Soil(289.,-165.),TEXT("HYTTLIHEISEN"),false);
    // Short surface tow beside the parking loop. The hangers, spring
    // drums and platters are stowed above head height for the summer.
    const V Tow=Soil(106.,-159.);
    for(int J=0;J<=4;++J){
        const V C=Tow+North*(30.*J);
        const bool Wheel=J==0 || J==4;
        B.Box(C,North*.71,East*.71,Z*.43,Concrete);
        B.Pole(C,C+Z*5.38,.27,.21,Steel,9);
        B.Pole(C+Z*.42,C+Z*1.99,.32,.31,Red,9);
        B.Box(C+Z*5.15,North*(Wheel?1.47:.39),East*1.44,Z*(Wheel?.32:.16),Wheel?Red:Ink);
        const V Hub=C+Z*4.72;
        if(Wheel){
            B.Pole(Hub-Z*.12,Hub+Z*.12,1.08,1.08,Rubber,24);
            for(int K=0;K<5;++K){
                const double H=K*UE_TWO_PI/5.;
                B.Pole(Hub,Hub+North*std::cos(H)+East*std::sin(H),.075,.075,Silver);
            }
        }
        for(double Side:{-1.,1.}){
            const V Q=Hub+East*(Side*1.08);
            B.Pole(Q,Q+Z*.45,.072,.072,Steel);
            if(J==4)continue;
            B.Pole(Q,Q+North*30.,.042,.042,Ink,5);
            for(double A:{5.,15.,25.}){
                const V Grip=Q+North*(A+Side*1.8),Tip=Grip-Z*2.03+North*(Side*.23);
                B.Pole(Grip-East*.12-Z*.11,Grip+East*.12-Z*.11,.21,.21,Ink,9);
                B.Pole(Grip,Tip,.04,.047,Silver);
                B.Pole(Tip-Z*.05,Tip+Z*.05,.234,.234,Red,10);
                B.Panel(Tip-Z*.055,East*.17,North*.17,Red);
            }
        }
    }
    Sign(B,{25,Tow+North*120.+East*1.5,-.5*UE_PI,0.,5.15,0.,TEXT("ELGETREKKET")});
    // Direction signs and summer trail boards on both approaches.
    Sign(B,{24,Soil(110.,-23.),0.,0.,2.31,0.,TEXT("TRYVANN EKSPRESS")});
    Sign(B,{24,Soil(320.,-47.),UE_PI,0.,2.31,0.,TEXT("HYTTLIHEISEN")});
    for(int J=0;J<2;++J){
        const V C=J?Soil(302.,-46.):Soil(335.,-13.);
        const V D=North*(J?-1.:1.),S=East*(J?-1.:1.);
        const Tint Oak=Col(0x7b5336);
        for(double A:{-1.,1.})B.Box(C+S*(1.66*A)+Z*1.35,D*.105,S*.11,Z*1.59,Oak);
        B.Box(C+Z*1.85,D*.083,S*1.57,Z*.95,Ink);
        B.Box(C+Z*2.91,D*.44,S*1.9,Z*.081,Oak);
        Sign(B,{25,C-D*.1,J?UE_PI:0.,0.,2.43,0.,TEXT("SKIMORE")});
        for(int K=0;K<3;++K){
            const V R=C-D*.09+S*(K*.86-.86)+Z*1.48;
            B.Box(R,D*.022,S*.35,Z*.44,Col(0xc5d4bc));
            const Tint Colour=K==0?Col(0x258a4e):K==1?Col(0x176ca2):Red;
            V Last=R-D*.05+Z*.36;
            for(int I=1;I<8;++I){
                const V Next=R-D*.05+Z*(.36-I*.106)+S*(.19*std::sin(I*1.6+K));
                B.Pole(Last,Next,.03,.03,Colour,5);
                Last=Next;
            }
        }
    }
}
