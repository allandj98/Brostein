// Compact metre-stationed encounters. Local shape coordinates use cm,
// X is the subject's forward axis and positive Y is its right hand.
namespace OsloLife
{
using V=FVector;
using C=FColor;
const V Up(0.,0.,1.),Along(1.,0.,0.),Side(0.,1.,0.);
const C White(240,242,226),Ink(25,35,48),Steel(139,154,158),Navy(32,63,92);
const C Red(222,43,47),Blue(24,139,189),Lime(199,223,59),Gold(253,171,51),Skin(222,150,104);
enum Kind { Jogger,Dogwalker,Ski,Flag,Repair,Cafe,Moose,Deer,Horses,Sheep,Ferry,Launch,Plane,Helicopter,Rotor,Total };

static double RingStation(const ADrivPawn& P,double S){
    if(P.bFree && P.Roam.Current==7)return P.Roam.Reverse?P.RouteLength()-S:S;
    return P.Tour.Active?P.Tour.RingAt(S,P.bReturning):P.bRing3?S:-1.;
}

struct Model : DrivStreetArt::Shape
{
    void Box(V O,V H,C Colour){
        const V X=Along*H.X,Y=Side*H.Y,Z=Up*H.Z;
        auto Panel=[&](V Axis,V Width,V Height){
            const V T=O+Axis;
            Quad(T-Width-Height,T+Width-Height,T+Width+Height,T-Width+Height,Axis,Colour);
        };
        for(double S:{-1.,1.}){Panel(X*S,Y,Z);Panel(Y*S,X,Z);Panel(Z*S,X,Y);}
    }
    void Rod(V A,V B,double R,double End,C Colour,int Count=6){
        const V Axis=(B-A).GetSafeNormal();
        V X,Y;Axis.FindBestAxisVectors(X,Y);
        V Last=X;
        for(int J=1;J<=Count;++J){
            const double Angle=UE_TWO_PI*J/Count;
            const V D=X*std::cos(Angle)+Y*std::sin(Angle);
            Quad(A+Last*R,A+D*R,B+D*End,B+Last*End,D+Last,Colour);
            Last=D;
        }
    }
    void Ball(V P0,V D,C Colour,int Count=8){Oval(P0,D,Colour,Count);}
    void Ring(V O,double Radius,double Width,C Colour,int Steps=18){
        auto R=[&](int K){double A=UE_TWO_PI*K/Steps;return V(std::sin(A)*Radius,0.,std::cos(A)*Radius);};
        for(int K=0;K<Steps;++K){
            Rod(O+R(K),O+R(K+1),Width,Width,Colour,4);
            if(K%3==0)Rod(O,O+R(K),.44,.44,Steel,3);
        }
    }
    void Head(V Neck,C Hat){
        Rod(Neck-Up*4.,Neck+Up*11.,6.,5.,Skin);
        const V H=Neck+V(2.,0.,16.);
        Ball(H,{10.,8.4,12.},Skin,10);
        Ball(H+V(-2.,0.,6.),{10.6,9.2,8.},Hat,10);
        Ball(H+V(7.4,0.,5.),{9.9,8.2,1.25},Hat);
        Ball(H+V(8.4,0.,.7),{3.,8.8,3.4},Ink);
        Rod(H+V(9.,0.,-1.),H+V(12.,0.,-3.),1.8,1.1,Skin);
    }
    void Athlete(V O,double Time,bool Roller,bool Walking){
        const double Phase=Time*(Roller?5.4:Walking?5.9:8.87);
        const double Bend=Roller?.39:Walking?.038:.16;
        const V Hips=O+Up*(Walking?91.:Roller?81.+6.*std::cos(Phase):90.+4.*std::cos(2.*Phase));
        const V Chest=Hips+V(49.*Bend,0.,47.-14.*Bend);
        const C Top=Roller?Red:Walking?Blue:Gold;
        Ball(Hips,{12.,16.,11.},Ink);
        Rod(Hips,Chest,14.,19.,Top,10);
        Rod(FMath::Lerp(Hips,Chest,.65),FMath::Lerp(Hips,Chest,.77),18.1,18.5,White,10);
        Ball(Chest,{12.,20.,9.},Top);
        Head(Chest+V(4.,0.,5.),Roller?White:Ink);
        for(double S:{-1.,1.}){
            const double Swing=std::sin(Phase)*S,Lift=FMath::Max(0.,std::cos(Phase)*S);
            const V Hip=Hips+Side*(S*9.);
            const V Foot=O+V(Swing*(Roller?21.:Walking?26.:37.),S*(Roller?21.:11.),(Roller?10.:7.)+Lift*(Roller?6.:Walking?11.:32.));
            const V Axis=(Foot-Hip).GetSafeNormal();
            const V BendAxis=V::CrossProduct(Axis,Side).GetSafeNormal();
            const V Knee=(Hip+Foot)*.5+BendAxis*std::sqrt(FMath::Max(10.,46.*46.-.25*(Hip-Foot).SizeSquared()));
            Rod(Hip,Knee,9.6,6.5,Ink);
            Ball(Knee,{6.5,6.5,6.5},Ink,6);
            Rod(Knee,Foot,6.9,3.9,Roller?Navy:Skin);
            Rod(FMath::Lerp(Knee,Foot,.69),Foot,5.6,4.7,White);
            Ball(Foot+Along*5.,{13.,5.6,5.},Roller?Lime:Red);
            const V Joint=Chest+Side*(17.*S);
            const double Arm=Roller?std::cos(Phase):-Swing;
            const V Elbow=Joint+V(Arm*19.-5.,S*6.,-23.);
            const V Hand=Elbow+V(Walking?11.:23.,-S*6.,Walking?-24.:Arm*18.+6.);
            Rod(Joint,Elbow,7.,5.4,Top);Rod(Elbow,Hand,5.5,3.9,Roller?Red:Skin);
            Ball(Hand,{4.8,4.1,5.2},Roller?Ink:Skin,6);
            if(Roller){
                Box(Foot-Up*5.+Along*5.,{34.,2.4,2.1},Gold);
                for(double K:{-1.,1.}){
                    const V Wheel=Foot+Along*(5.+K*33.)-Up*5.;
                    Tube(Wheel-Side*2.,Wheel+Side*2.,5.,5.,Ink,8);
                }
                const V Tip=O+V(-49.+Arm*41.,S*37.,FMath::Max(1.,Arm*32.));
                Rod(Hand,Tip,1.3,.85,Ink); Rod(Hand,Hand+Up*8.,2.,2.,Lime);
                Rod(FMath::Lerp(Hand,Tip,.86),Tip,1.2,.8,Gold);
            }
        }
    }
    void Dog(double T){
        const V O(103.,26.,0.);
        const C Golden(175,105,48);
        const V H=O+V(33.,0.,62.+3.*std::cos(T*7.));
        Ball(O+Up*43.,{34.,13.,15.},Golden);
        Rod(O+V(21.,0.,41.),H,12.,8.,Golden);
        Ball(H,{12.,10.,10.},Golden);
        Ball(H+Along*13.-Up*3.,{10.,7.,5.},White);
        Ball(H+Along*21.-Up*2.,{3.,4.,3.},Ink,6);
        Rod(O+V(-30.,0.,48.),O+V(-55.,14.*std::sin(T*6.),58.),5.,2.,Golden);
        Rod(O+V(24.,0.,51.),O+V(27.,0.,56.),11.,10.,Red);
        for(double S:{-1.,1.}){
            Ball(H+V(-3.,S*9.,-4.),{5.,3.,9.},C(100,57,30),6);
            for(double L:{-1.,1.}){
                const V Foot=O+V(L*21.+std::sin(T*7.)*L*S*14.,S*9.,3.+FMath::Max(0.,L*S*std::cos(T*7.)*8.));
                Rod(O+V(L*22.,S*8.,41.),Foot,6.,2.6,Golden);
                Ball(Foot,{6.,3.,3.},White,6);
            }
        }
        const V Hand(8.-19.*std::sin(T*5.9),17.,90.);
        Rod(Hand,O+V(24.,0.,56.),1.1,1.1,Red);
    }
    void Pasture(V O,Kind Type,double T){
        const bool Elk=Type==Moose,Stag=Type==Deer,Lamb=Type==Sheep;
        const C Coat=Elk?C(91,63,50):Stag?C(180,112,65):Lamb?White:C(124,62,35);
        const C Dark(53,36,28);
        const double H=Elk?154.:Stag?87.:Lamb?49.:129.,L=H*.69,W=.24*H;
        const double Feed=.5+.5*std::sin(.72*T);
        const V Shoulder=O+V(L*.57,0.,H);
        Ball(O+Up*H,{L,W,H*.293},Coat,11);
        Ball(Shoulder,{W*1.47,W*1.04,H*(Elk?.41:.32)},Coat);
        if(Lamb)for(int J=0;J<7;++J)Ball(O+V((J-3)*9.,0.,H+9.),{12.,15.,12.},C(236,225,202));
        for(double S:{-1.,1.})for(double F:{-1.,1.}){
            const V Hip=O+V(F*L*.62,S*W*.56,H*.94);
            const V Knee=O+V(F*L*.71,S*W*.64,H*.44);
            const V Hoof=O+V(F*L*.65+S*H*.055,S*W*.63,H*.045);
            Rod(Hip,Knee,H*.133,H*.046,Coat,8);
            Rod(Knee,Hoof,H*.046,H*.028,Coat);
            Ball(Hoof,{H*.061,H*.043,H*.051},Dark,6);
        }
        const double Angle=Elk||Stag?.41+.13*Feed:.38-1.24*Feed;
        const V Poll=Shoulder+V(std::cos(Angle)*H*.66,0.,std::sin(Angle)*H*.86);
        const V Muzzle=Poll+V(H*(Elk?.285:.23),0.,-H*(Lamb?.15:.26));
        Rod(Shoulder,Poll,H*.23,H*.112,Coat,10);
        Ball(Poll,{H*.16,H*.114,H*.144},Coat);
        Rod(Poll,Muzzle,H*.13,H*.086,Coat,8);
        Ball(Muzzle,{H*.111,H*.087,H*.083},Dark);
        const V Tail=O+V(-L*.85,0.,H*1.10);
        Rod(Tail,Tail+V(-H*.18,H*.09*std::sin(T*3.),-H*(Type==Horses?.68:.17)),.079*H,.04*H,Dark);
        if(Type==Horses)Rod(Shoulder+Up*(H*.18),Poll+Up*(H*.08),H*.077,H*.054,Dark);
        for(double S:{-1.,1.}){
            Ball(Poll+V(.086*H,S*H*.101,.006*H),{2.4,2.,2.},Ink,6);
            Rod(Poll+Up*(.08*H),Poll+V(-.12*H,S*H*.14,.21*H),.057*H,.018*H,Coat);
            if(!Elk && !Stag)continue;
            const C Horn(196,164,122);
            const V Root=Poll+Up*(.106*H),Tip=Root+V(-.07*H,.44*H*S,.27*H);
            Rod(Root,Tip,.044*H,.019*H,Horn);
            if(Elk)Ball(FMath::Lerp(Root,Tip,.72),{.097*H,.117*H,.06*H},Horn);
            for(int J=0;J<4;++J){
                const V A=FMath::Lerp(Root,Tip,.33+.19*J);
                Rod(A,A+V((.09-.054*J)*H,S*H*.063,(.14+.057*std::sin(J))*H),.022*H,.002*H,Horn);
            }
        }
    }
    void Crowd(double T){
        for(int I=0;I<3;++I){
            const V Base((I-1)*91.,0.,0.);
            const C Top=I==1?Red:I?Blue:White;
            const V Waist=Base+Up*90.,Chest=Base+V(6.*std::sin(T*3.+I),0.,136.);
            Ball(Waist,{18.,11.,10.},Navy);Rod(Waist,Chest,15.,21.,Top,9);
            Rod(Waist+Up*18.,Waist+Up*27.,19.,20.,I==2?Red:Ink);
            Head(Chest+Up*5.,Red);
            for(double S:{-1.,1.}){
                const V Foot=Base+Along*(S*17.)+Up*6.;
                Rod(Waist+Along*(S*9.),Foot,9.,5.2,Navy);
                Ball(Foot,{7.,14.,5.},White);
                const V Arm=Chest+Along*(S*16.);
                const V Hand=Arm+V(S*(13.+11.*std::cos(T*4.+I)),8.,43.+7.*std::sin(T*5.+I));
                Rod(Arm,Hand,8.,5.,Top);Ball(Hand,{5.,5.,6.},Skin,6);
            }
        }
        const V Mast(146.,0.,0.);
        Rod(Mast,Mast+Up*329.,2.1,1.4,White);
        auto Fly=[&](double X,double Z){
            return Mast+V(X*8.,X*1.22*std::sin(T*4.-X*.37+Z*.04),320.-Z*8.-X*.39);
        };
        for(int I=0;I<22;I++)for(int J=0;J<16;J++){
            const bool Cross=(I>=7 && I<9)||(J>=7 && J<9);
            const bool Trim=(I>=6 && I<10)||(J>=6 && J<10);
            const C Colour=Cross?C(18,41,93):Trim?White:Red;
            const V A=Fly(I,J),B=Fly(I+1,J),D=Fly(I+1,J+1),E=Fly(I,J+1);
            Quad(A,B,D,E,Side,Colour);Quad(E,D,B,A,-Side,Colour);
        }
    }
    void Puncture(double T){
        // Inverted road bike with the front wheel out, pump and tool roll.
        const V Rear(-57.,0.,43.),Crank(-15.,0.,46.),Seat(-27.,0.,6.),Headset(27.,0.,10.),Drop(46.,0.,41.);
        Ring(Rear,34.,2.2,Ink,28);
        Ring(V(86.,4.,34.),33.,2.4,Ink,28);
        for(const auto& Pair:{TPair<V,V>(Rear,Crank),TPair<V,V>(Rear,Seat),TPair<V,V>(Seat,Crank),TPair<V,V>(Seat,Headset),TPair<V,V>(Headset,Crank),TPair<V,V>(Headset,Drop)})
            Rod(Pair.Key,Pair.Value,1.8,1.4,Red);
        Ball(Seat,{14.,6.,4.},Ink);Ring(Crank,8.,1.2,Steel,12);
        Rod(Headset-Side*20.,Headset+Side*20.,2.2,2.2,Navy);
        Box(V(47.,-13.,4.),{15.,8.,4.},Gold);
        const V Pump(120.,1.,2.);
        const double Z=68.+17.*std::sin(T*4.);
        Box(Pump,{8.,13.,2.},Steel);
        Rod(Pump,Pump+Up*47.,3.,3.,Red);
        Rod(Pump+Up*47.,Pump+Up*Z,1.6,1.6,Steel);
        Rod(Pump+Up*Z-Side*18.,Pump+Up*Z+Side*18.,2.,2.,Ink);
        Rod(Pump,V(107.,5.,11.),.9,.9,Ink);
        const V Hips(155.,0.,88.),Shoulder(129.,0.,Z+43.);
        Rod(Hips,Shoulder,14.,19.,Blue,10);
        Head(Shoulder+V(-5.,0.,4.),White);
        for(double S:{-1.,1.}){
            const V Foot(153.+S*13.,S*18.,6.),Knee=Foot+V(-13.,0.,41.);
            Rod(Hips+Side*S*8.,Knee,10.,7.,Ink);
            Rod(Knee,Foot,7.,4.,Skin);Ball(Foot,{14.,5.,5.},White);
            Rod(Shoulder+Side*S*18.,Pump+V(0.,S*14.,Z),6.,4.,Skin);
        }
    }
    void Terrace(){
        const C Timber(148,98,63);
        Box(V(0.,0.,-22.),{288.,113.,22.},Timber);
        for(int J=0;J<2;++J){
            const V Base(J*235.-116.,0.,0.);
            Rod(Base,Base+Up*214.,3.,3.,White);
            Tube(Base+Up*74.,Base+Up*79.,53.,53.,Timber,12);
            for(int I=0;I<14;++I){
                const double A=I*UE_TWO_PI/14.,B=(I+1)*UE_TWO_PI/14.;
                const V U=Base+V(116.*std::cos(A),103.*std::sin(A),210.);
                const V W=Base+V(116.*std::cos(B),103.*std::sin(B),210.);
                const V Peak=Base+Up*261.;
                const C Cloth=I%2?White:J?Blue:Red;
                Quad(U,W,Peak,Peak,Up,Cloth);Quad(U,W,Peak,Peak,-Up,Cloth);
                Quad(U,W,W-Up*13.,U-Up*13.,U-Base-Up*210.,Cloth);
            }
            for(double S:{-1.,1.}){
                const V Stool=Base+Along*(S*78.);
                Box(Stool+Up*47.,{21.,20.,3.},Timber);Rod(Stool,Stool+Up*46.,4.,4.,Steel);
                Rod(Stool+Up*59.,Stool+Up*95.,14.,18.,S>0.?Blue:Gold);
                Head(Stool+Up*101.,Ink);
                for(double L:{-1.,1.}){
                    V Knee=Stool+V(-34.*S,11.*L,50.);
                    Rod(Stool+Up*56.,Knee,9.,7.,Ink);Rod(Knee,Knee-Up*46.,7.,4.,Navy);
                    Rod(Stool+V(0.,L*15.,91.),Base+V(S*39.,L*12.,81.),6.,3.9,Skin);
                }
                Tube(Base+Along*(S*29.)+Up*79.,Base+Along*(S*29.)+Up*91.,4.,5.,White,7);
            }
        }
    }
    void Boat(bool Large){
        const double L=Large?1810.:480.,W=Large?434.:155.;
        const V O(0.,0.,0.);
        Ball(O,{L,W,W*.49},Navy,16);
        Box(O+Up*(W*.41),{L*.83,W*.94,W*.17},White);
        Box(O+Up*(W*.63),{L*.81,W*.93,W*.059},Red);
        Box(O+Up*(W*.95),{L*.69,W*.81,W*.28},White);
        for(double S:{-1.,1.}){
            for(int I=-7;I<=7;++I)Box(V(I*L*.089,S*W*.814,W*.98),{L*.036,5.,W*.14},Ink);
            const V Stern(-L*.87,S*W*.82,12.);
            const V Wake(-L*2.1,S*W*2.,8.);
            Quad(Stern,Wake,Wake+Side*(S*W*.09),Stern+Side*(S*W*.22),Up,C(177,218,217));
        }
        if(Large){
            Box(V(L*.28,0.,W*1.38),{L*.27,W*.79,W*.19},Navy);
            Box(V(L*.28,0.,W*1.61),{L*.29,W*.87,W*.051},White);
            Rod(V(0.,0.,W),V(0.,0.,W*2.27),13.,7.,Steel);
            Box(V(-L*.43,0.,W*1.58),{120.,114.,177.},Red);
        }else{
            const V Pole(0.,0.,1470.);
            Rod(O,Pole,6.,3.,White);
            for(double S:{-1.,1.}){
                const V A=O+Up*220.,B=A+Along*(S*432.);
                Quad(A,B,Pole,Pole,Side,S>0.?Gold:White);
                Quad(A,B,Pole,Pole,-Side,S>0.?Gold:White);
            }
        }
    }
    void Aircraft(bool Heli){
        if(Heli){
            Ball({0.,0.,0.},{320.,132.,143.},Red,14);
            Ball({165.,0.,22.},{186.,127.,118.},Navy,12);
            Rod({-170.,0.,12.},{-865.,0.,103.},85.,21.,Red);
            Rod({-860.,0.,76.},{-930.,0.,256.},30.,17.,White);
            Rod({0.,0.,110.},{0.,0.,197.},16.,11.,Steel);
            for(double S:{-1.,1.}){
                Rod({-174.,S*117.,-167.},{202.,S*117.,-167.},7.,7.,Ink);
                for(double F:{-1.,1.})Rod({F*120.,S*84.,-84.},{F*120.,S*117.,-166.},6.,6.,Steel);
            }
        }else{
            Ball({0.,0.,0.},{1960.,199.,211.},White,18);
            Ball({1710.,0.,60.},{173.,131.,92.},Navy,10);
            for(double S:{-1.,1.}){
                const V Root(150.,S*101.,-41.),End(-490.,S*1780.,127.);
                const V A=Root+Along*293.,B=End+Along*85.,D=End-Along*94.,E=Root-Along*328.;
                Quad(A,B,D,E,Up,White);Quad(A,B,D,E,-Up,Steel);
                Rod({-1450.,S*63.,40.},{-1820.,S*620.,76.},108.,40.,White);
                Ball({124.,S*624.,-143.},{217.,112.,113.},Red);
                for(int I=-10;I<=10;++I)Ball({126.*I,S*188.,47.},{20.,13.,21.},Navy,5);
            }
            Rod({-1480.,0.,54.},{-1840.,0.,542.},144.,41.,Red);
        }
    }
};
}


void FOsloWeather::Street(ADrivPawn& P,double Time)
{
    using namespace OsloLife;
    const double S=P.Metres,Length=P.RouteLength();
    const V Origin=P.At(S);
    const double Direction=P.bReturning?-1.:1.;
    const V View=(P.At(S+2.)-P.At(S-2.)).GetSafeNormal2D()*Direction;
    auto Update=[&](Kind Which,V Point,FRotator Rotation,bool Animate){
        auto* M=Extras[int(Which)].Get();
        if(!M)return;
        M->SetWorldLocationAndRotation(Point,Rotation);
        const bool First=M->GetNumSections()==0;
        if(First || Animate){
            Model B;
            switch(Which){
                case Jogger: B.Athlete(V::ZeroVector,Time,false,false);break;
                case Ski: B.Athlete(V::ZeroVector,Time,true,false);break;
                case Dogwalker:B.Athlete(V::ZeroVector,Time,false,true);B.Dog(Time);break;
                case Flag:B.Crowd(Time);break;
                case Repair:B.Puncture(Time);break;
                case Cafe:B.Terrace();break;
                case Sheep:
                    B.Pasture(V(-102.,0.,0.),Sheep,Time+2.);B.Pasture(V(76.,0.,0.),Sheep,Time);break;
                case Horses:case Moose:case Deer: B.Pasture(V::ZeroVector,Which,Time);break;
                case Plane:case Helicopter: B.Aircraft(Which==Helicopter);break;
                case Rotor:
                    B.Box(V::ZeroVector,V(566.,10.,2.3),Ink);
                    B.Box(V::ZeroVector,V(10.,566.,2.3),Ink);
                    break;
                case Ferry:case Launch:B.Boat(Which==Ferry);break;
                default:return;
            }
            if(First)B.Submit(M);
            else M->UpdateMeshSection(0,B.P,B.N,{},B.Paint,{});
        }
        if(!M->IsVisible())M->SetVisibility(true);
    };
    auto Hide=[&](int I){if(auto* M=Extras[I].Get())if(M->IsVisible())M->SetVisibility(false);};
    auto Toot=[&](int Type){
        if(Time-LastHorn<47. || P.bPausedRide || P.bMuted)return;
        LastHorn=Time;HornType=Type;
        AudioHorn=Type==1?1.42:.48;HornUntil=Time+AudioHorn;
    };
    if(P.bEnebakk)return; // Closed course with its own marshals, animals and supporters.
    const double Ring=RingStation(P,S);
    const int Edge=P.bFree?P.Roam.Current:-1;
    // Keep optional encounters out of a clean ride. Do not alter the rider,
    // multiplayer, recording or route timing.
    const double Hill50=S-(P.Tour.Active?P.Tour.Climb():P.bValley?P.Valley.Climb:0.);
    if(!U3::Get().Crowd && (P.IsTryvann() || Edge==28 || (P.bValley && Hill50>0.) ||
       (P.Tour.Active && Hill50>=0. && Hill50<=12230.))){
        for(int K=0;K<Extras.Num();K++)Hide(K);
        return;
    }
    const bool GreenEdge=Edge==6 || Edge==10 || Edge==18 || (Edge>=20 && Edge<=26) || Edge==28;
    const bool CoastEdge=Edge==6 || Edge==10;
    if((Ring>6070. && Ring<6094.) || (Ring>9672. && Ring<9698.))Toot(2);
    if(Indoors){
        for(int I=0;I<Total;++I)Hide(I);
        return;
    }
    // Each individual is advanced by ride time, independent of rider
    // speed. Resolve a periodic station close to the rider. Recycling
    // only occurs well outside the visible interval.
    auto Around=[&](double Base,double Gap){
        return Base+Gap*std::round((S-Base)/Gap);
    };
    auto Place=[&](Kind Type,double D,double SideSign,bool Village,bool ActiveHere=true){
        const double Distance=std::abs(D-S);
        const double Section=RingStation(P,D);
        const bool Motion=Type==Jogger || Type==Dogwalker || Type==Ski;
        if(!ActiveHere || Distance>145. || D<12. || D>Length-12. ||
            (P.Tour.Active && P.bReturning && D<P.Tour.Stop()+12.) ||
            (Section>4630. && Section<(P.Tour.Active?14030.:11920.))){
            Hide(Type);return;
        }
        const V Base=P.At(D);
        const V Forward=(P.At(D+1.)-P.At(D-1.)).GetSafeNormal2D();
        const V Right=V::CrossProduct(Up,Forward);
        const bool Animals=Type==Moose || Type==Deer || Type==Horses || Type==Sheep;
        const bool Bridge=(P.bDawn && D<770.) || (P.Tour.Special && D>1540. && D<2300.)
             || (Edge==3 && (P.Roam.Reverse?Length-D:D)<770.);
        double Shift=Bridge?351.:Type==Cafe?535.:Animals?476.:Village?403.:Type==Ski?301.:355.;
        // The toured courses store an already-offset riding line.
        const double Offset=P.Tour.Active?(P.bReturning?-152.:152.):0.;
        double Height=Bridge?15.:Village?10.:Animals?-12.:Type==Ski?-2.:-6.;
        // Corrections from the two-metre terrain survey, including the
        // sloping side of the road chosen for the fixed pastures.
        if(Animals){
            if(P.bDawn)Height=Type==Moose?7.:Type==Horses?-25.:Type==Deer?6.:19.;
            if(P.bMaridalen)Height=Type==Moose?19.:Type==Horses?5.:Type==Deer?-31.:-10.;
            if(P.bValley)Height=Type==Moose?-14.:Type==Horses?-14.:Type==Deer?-25.:-32.;
        }
        if(Type==Cafe)Height=P.bDawn?12.:P.bValley?27.:-8.;
        const V Point=Base+Right*(Shift*SideSign-Offset)+Up*Height;
        const V Face=Motion?(Type==Jogger?-Forward:Forward):Type==Flag?Forward*(-SideSign):
                   Animals?(Forward*.87-Right*(.49*SideSign)):Forward;
        Update(Type,Point,Face.Rotation(),Type!=Cafe && Distance<83.);
    };
    auto City=[&](double D){
        if(P.bFree)return !GreenEdge;
        if(P.bDawn)return D<12060. || D>28020.;
        if(P.bMaridalen)return D<1100. || D>16500.;
        if(P.bValley)return D>18100. && D<22830.;
        if(P.Tour.Active)return !P.Tour.InTraffic(D,P.bReturning) && (D<P.Tour.Climb() || D>P.Tour.Climb()+12500.);
        return P.bRing3;
    };
    const double Runner=Around(136.-3.35*Time,890.),Walker=Around(394.+1.45*Time,1660.);
    const double Racer=Around(545.+4.14*Time,2860.);
    Place(Jogger,Runner,1.,City(Runner));
    Place(Dogwalker,Walker,1.,City(Walker));
    Place(Ski,Racer,1.,false,!City(Racer) && Season!=2);
    // Fixed scenes use the same survey stations as the route signs and
    // the traffic controller. Keep pedestrians clear of the motorway.
    double Support=Around(106.,2390.);
    if(P.bDawn)Support=Around(746.,3580.);
    if(P.bFree)Support=P.Roam.Kongsveien?(P.Roam.Reverse?Length-746.:746.):
        FMath::Min(Length-42.,Around(96.+(Edge%6)*114.,2550.));
    if(P.IsTryvann())Support=S>4500.?5480.:S>1640.?2530.:108.;
    if(P.Tour.Active && std::abs(S-P.Tour.Peak())<230.)Support=P.Tour.Peak()-74.;
    Place(Flag,Support,1.,City(Support));
    const double Service=Around(P.bDawn?1581.:715.,4730.);
    Place(Repair,Service,1.,City(Service));
    const double Kiosk=P.bDawn?18224.:P.bMaridalen?8416.:P.bValley?553.:P.IsTryvann()?1950.:P.bRing3?3080.:P.Tour.Special?7180.:1280.;
    Place(Cafe,P.bFree?Length-181.:Kiosk,1.,false,!P.bFree || Edge==6 || Edge==21 || Edge==28);
    const double A=P.bDawn?16672.:P.bValley?4870.:P.bMaridalen?6748.:P.IsTryvann()?4240.:P.Tour.Climb()+4270.;
    const double B=P.bDawn?21220.:P.bValley?7090.:P.bMaridalen?10630.:P.IsTryvann()?4906.:P.Tour.Climb()+4906.;
    Place(Moose,P.bFree?.64*Length:A,-1.,false,!P.bRing3 && (!P.bFree || GreenEdge));
    Place(Deer,P.bFree?.24*Length:B,1.,false,!P.bRing3 && (!P.bFree || GreenEdge));
    Place(Horses,P.bDawn?17520.:P.bMaridalen?5620.:2980.,-1.,false,P.bDawn || P.bValley || P.bMaridalen || Edge==24 || Edge==20);
    Place(Sheep,P.bDawn?18750.:P.bMaridalen?12200.:5830.,1.,false,P.bDawn || P.bValley || P.bMaridalen || Edge==24);
    if((P.bDawn && S>19600. && S<25800.) || CoastEdge){
        // The ferries and sailing boat remain in mapped Oslofjord water
        // northwest of the diving platform at Ingierstrand bad.
        for(int I=0;I<2;++I){
            const double Angle=(I?.008:.012)*Time+I*2.16;
            const V Location(-15100.+1240.*std::sin(Angle),3540.+593.*std::sin(Angle)+160.*std::cos(Angle),.12*std::sin(Time*1.55+I));
            const V Heading(1240.*std::cos(Angle),593.*std::cos(Angle)-160.*std::sin(Angle),0.);
            FRotator Tilt=Heading.Rotation();Tilt.Roll=1.67*std::sin(Time+I);
            Update(I?Launch:Ferry,Location*100.,Tilt,false);
        }
        if((P.bDawn && S>23030. && S<23068.) || (CoastEdge && (Origin-V(-1512073.,422788.,1777.)).Size()<6800.))Toot(1);
    }else{Hide(Ferry);Hide(Launch);}
    // Each flight is anchored once on the ground. It keeps its heading
    // around bends, crosses the field of view and then leaves the scene.
    for(int I=0;I<2;++I){
        const Kind Object=I?Helicopter:Plane;
        const double Duration=I?186.:269.;
        const double Age=std::fmod(Time+(I?4.:173.),Duration);
        if(Age>51. || Mist>.88){Hide(Object);if(I)Hide(Rotor);continue;}
        if(FlightStart[I]<0. || Age<FlightStart[I] || (Origin-FlightOrigin[I]).Size()>220000.){
            FlightOrigin[I]=Origin;
            FlightDirection[I]=View;
        }
        FlightStart[I]=Age;
        const V Track=FlightDirection[I];
        const V Across=V::CrossProduct(Up,Track);
        const V Pos=FlightOrigin[I]+Track*(I?34100.:127000.)
            +Across*((Age-24.)*(I?1950.:-7800.))+Up*(I?6550.+760.*std::sin(Age*.21):34500.);
        FRotator Heading=(Across*(I?1.:-1.)).Rotation();Heading.Roll=I?4.:8.;
        Update(Object,Pos,Heading,false);
        if(I)Update(Rotor,Pos+Heading.RotateVector(Up*197.),FRotator(0.,Time*1042.,0.),false);
    }
}
