// The bicycle circuit ends before the two upper chairlift stations.
// W30790451 and W45897795 run north and north-west off the crest. In
// summer park detachable chairs on their hanger rail. The fixed-grip
// Hyttli chairs remain on the line and hang vertically at rest.
static void SummerLifts(Batch& B,Batch& Ground,const V& Origin)
{
    const Tint Ink=Col(0x172638),Steel=Col(0x82959e),Silver=Col(0xc3d1d3),Rubber=Col(0x1d2528);
    const Tint Red=Col(0xab4135),White=Col(0xe9eddf),Glass=Col(0x335c72),Concrete=Col(0x92918a);
    auto Soil=[&](double A,double E){return Origin+V(A,E,Try50AnchorHeight(A,E));};
    auto BaseOf=[&](V P){return Soil(P.X-Origin.X,P.Y-Origin.Y);};
    auto BuildSummerLift=[&](V Start,V End,const TCHAR* Name,bool Express){
        const V D=(End-Start).GetSafeNormal2D(),S=V::CrossProduct(Z,D);
        const double Span=V::Dist2D(Start,End);
        const double Rail=2.65;
        const Tint Accent=Express?Red:Col(0x586b73);
        auto GroundAt=[&](double T,double U=0.){return BaseOf(Start+D*T+S*U);};
        // Mown summer corridor. Sample the same grade as the arrival area.
        const int Rows=FMath::CeilToInt(Span/4.);
        for(int I=0;I<Rows;++I){
            const double A=Span*I/Rows,C=Span*(I+1)/Rows;
            for(int K=-3;K<3;++K){
                const double U=K*2.45;
                const V Lift=Z*.052;
                Ground.Quad(GroundAt(A,U)+Lift,GroundAt(C,U)+Lift,
                    GroundAt(C,U+2.45)+Lift,GroundAt(A,U+2.45)+Lift,Col(K&1?0x77854e:0x7a894e,1.+.017*std::sin(.55*I)));
            }
        }
        // A detachable terminal with a rounded machinery hood, service
        // windows, a concrete plinth and the exposed horizontal bullwheel.
        auto Terminal=[&](V Centre,V F,V R,bool Upper){
            const double Height=Upper?5.36:5.15;
            const double Half=Express?5.65:2.65;
            const V Pad=Centre+Z*(Upper?.82:.72);
            auto Box=[&](double A,double H,double L,double U,double W,double T,Tint C){
                B.Box(Pad+F*A+R*H+Z*L,F*U,R*W,Z*T,C);
            };
            Box(0.,0.,-1.82,Half+3.7,5.34,1.82,Concrete);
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
            B.Box(Booth+Z*.1,F*2.22,R*1.52,Z*1.94,Col(0x594a40));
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
        // The real return is in the valley, out of this scene.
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
        if(Express)
        {
            const V Storage=BaseOf(Start-D*6.+S*7.33);
            const V Beam=Storage+Z*4.63;
            B.Box(Beam,D*6.4,S*.13,Z*.12,Steel);
            B.Box(Beam+Z*.67,D*7.25,S*2.27,Z*.17,Ink);
            for(double A:{-6.16,6.16})for(double K:{-1.88,1.88})
            {
                const V Head=Beam+D*A+S*K+Z*.55;
                B.Pole(Head-Z*7.61,Head,.13,.12,Steel,7);
            }
            for(int K=-3;K<=3;++K)Chair(Beam+D*(K*1.63),1.);
        }
        constexpr int Sections=3;
        auto Support=[&](int I){
            const double T=I==0?0.:I==Sections?Span:I==1?(Express?23.23:15.02):(Express?130.51:150.83);
            const V Base=GroundAt(T);
            const double H=I==0?5.36:I==1?7.31:I==2?13.19:11.87;
            const V Top=Base+Z*H;
            if(I>0){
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
            const double Sag=I==1?.18:1.71;
            for(double Side:{-1.,1.}){
                auto Point=[&](double T){return From+(To-From)*T+S*(Rail*Side)-Z*(4.*Sag*T*(1.-T));};
                for(int K=0;K<16;++K)B.Pole(Point(K/16.),Point((K+1)/16.),.055,.055,Ink,5);
                if(Express || I==1)continue;
                for(int K:{2,5,8,11,14}){
                    const double U=(K+(Side>0.?1:-1))/16.;
                    if((I==1 && U*V::Dist2D(From,To)<12.) || (I==Sections && (1.-U)*V::Dist2D(From,To)<8.))continue;
                    Chair(Point(U),Side);
                }
            }
            From=To;
        }
    };
    BuildSummerLift(Soil(486.34,-6.06),Soil(713.8,-32.34),TEXT("TRYVANN EKSPRESS"),true);
    BuildSummerLift(Soil(453.27,-58.61),Soil(614.3,-279.6),TEXT("HYTTLIHEISEN"),false);
    // Platter lifts at W129560981 and W129560983. The exposed upper
    // wheels sit at the eastern edge of the road, facing downhill.
    auto SurfaceTow=[&](V Top,V Bottom){
        const V F=(Bottom-Top).GetSafeNormal2D(),R=V::CrossProduct(Z,F);
        const double Span=V::Dist2D(Top,Bottom);
        const auto Foot=[&](int K){return BaseOf(Top+F*(Span*K*.25));};
        const auto Axis=[&](int K){return Foot(K)+Z*(K==0?4.64:K==4?4.35:5.93);};
        for(int I=0;I<=4;++I)
        {
            const V C=Foot(I),Hub=Axis(I);
            const double Sign=I==0?1.:-1.;
            const bool End=I==0 || I==4;
            const V Brace=End?F*(Sign*1.27):V::ZeroVector;
            const V Hinge=Hub+Brace+Z*.33;
            B.Box(C+Brace-Z*.35,F*.81,R*.68,Z*.84,Concrete);
            B.Pole(C+Brace,Hinge,.274,.218,Steel,9);
            B.Pole(C+Brace+Z*.46,C+Brace+Z*1.96,.307,.285,Silver,9);
            B.Box(Hinge,F*.42,R*1.47,Z*.14,Steel);
            B.Box(Hinge+Z*.27,F*.51,R*1.46,Z*.084,Ink);
            for(double Side:{-1.,1.})
            {
                B.Pole(C+Brace+Z*2.82,Hinge+R*(Side*1.36),.084,.084,Steel);
                const V Wheel=Hinge+R*(Side*1.08)-Z*.185;
                for(double T:{-.26,.28})
                    B.Pole(Wheel+F*T-R*.066,Wheel+F*T+R*.066,.174,.174,Rubber,10);
                B.Pole(C+Brace+R*(Side*.21)-F*.29,Hinge+R*(Side*.21)-F*.29+Z*.72,.034,.034,Steel,5);
            }
            for(double J=.63;J<Hinge.Z-C.Z+.71;J+=.34)
            {
                const V A=C+Brace-F*.29+Z*J;
                B.Pole(A-R*.21,A+R*.21,.029,.029,Silver,4);
            }
            if(End)
            {
                B.Box(Hinge-Brace*.55,F*.96,R*.419,Z*.19,Steel);
                B.Pole(Hub-Z*.08,Hub+Z*.55,.24,.24,Steel,12);
                for(int J=0;J<24;++J)
                {
                    auto Rim=[&](int K){return Hub+(F*std::cos(K*UE_TWO_PI/24.)+R*std::sin(K*UE_TWO_PI/24.))*1.08;};
                    B.Pole(Rim(J),Rim(J+1),.108,.108,Rubber,6);
                    B.Pole(Rim(J)+Z*.079,Rim(J+1)+Z*.079,.055,.055,Silver,5);
                    if(J%4==0)B.Pole(Hub,Rim(J),.061,.061,Steel,5);
                }
            }
            if(I==4)continue;
            for(double Side:{-1.,1.})
            {
                const V Q=Hub+R*(Side*1.08);
                auto Rope=[&](double T){return Q+(Axis(I+1)-Hub)*T-Z*(T*(1.-T)*.56);};
                for(int K=0;K<5;++K)B.Pole(Rope(K*.2),Rope((K+1)*.2),.031,.031,Ink,5);
                for(double T:{.32,.74})
                {
                    const V Grip=Rope(T+Side*.073),Tip=Grip-Z*2.03+F*(Side*.23);
                    B.Pole(Grip-R*.084-Z*.11,Grip+R*.084-Z*.11,.184,.184,Ink,9);
                    B.Pole(Grip,Tip,.037,.044,Steel);
                    B.Pole(Tip-Z*.05,Tip+Z*.05,.212,.212,Red,10);
                    B.Panel(Tip-Z*.055,R*.15,F*.15,Red);
                }
            }
        }
        const V Cabinet=BaseOf(Top-F*.84+R*2.75);
        B.Box(Cabinet+Z*.41,F*.64,R*.45,Z*.67,White);
        B.Box(Cabinet+Z*1.1,F*.67,R*.49,Z*.079,Steel);
    };
    SurfaceTow(Soil(280.5,-25.5),Soil(269.9,88.6));
    SurfaceTow(Soil(239.9,-16.2),Soil(201.7,68.6));
    // Dry belt lifts in the nursery area. Bend each handrail and box
    // skirt with the terrain instead of hanging them over a falling slope.
    auto Belt=[&](V A,V C)
    {
        const V F=(C-A).GetSafeNormal2D(),R=V::CrossProduct(Z,F);
        const int Count=FMath::CeilToInt(V::Dist2D(A,C)/2.43);
        for(int K=0;K<Count;++K)
        {
            const V U=BaseOf(A+(C-A)*(double(K)/Count))+Z*.37;
            const V T=BaseOf(A+(C-A)*(double(K+1)/Count))+Z*.37;
            B.Quad(U-R*.53,T-R*.53,T+R*.53,U+R*.53,Rubber);
            for(double Side:{-1.,1.})
            {
                const V L=U+R*(Side*.53),H=T+R*(Side*.53);
                B.Pole(L,H,.075,.075,Steel,5);
                B.Pole(L+Z*.45,H+Z*.45,.031,.031,Silver,4);
                B.Pole(L-Z*1.14,L+Z*.47,.051,.051,Steel,4);
                B.Quad(L,H,H-Z*.71,L-Z*.71,Concrete);
                B.Quad(L-Z*.71,H-Z*.71,H,L,Concrete);
            }
        }
    };
    Belt(Soil(350.8,-89.6),Soil(432.7,-61.4));
    Belt(Soil(345.9,-87.5),Soil(296.9,-44.1));
    Belt(Soil(154.,29.6),Soil(161.7,1.2));
}


