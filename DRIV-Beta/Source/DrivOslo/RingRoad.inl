#include "OsloPaving.inl"

// Axis and units agree with the OSM paths and road ribbons: X forward,
// Y right, Z up, lengths in metres. Build into the existing 192 m sections.
struct FOsloFrame
{
    V O,X,Y;
    FOsloFrame(const TArray<V>& Path,int I)
    {
        O=Path[I]*.01;
        const int L=I>0 && V::DistSquared(Path[I-1],Path[I])<160000.?I-1:I;
        const int R=I+1<Path.Num() && V::DistSquared(Path[I+1],Path[I])<160000.?I+1:I;
        X=(Path[R]-Path[L]).GetSafeNormal();
        Y=V::CrossProduct(Z,X).GetSafeNormal();
    }
    V Pt(double D,double H) const {return O+Y*D+Z*H;}
    double Heading() const {return std::atan2(X.Y,X.X);}
};

static void MuseumGate(USceneComponent* Root,UMaterialInterface* Mat,const TArray<V>& Path,bool Ring)
{
    Batch B;
    const FOsloFrame F(Path,Path.Num()-2);
    const auto X=F.X,Y=F.Y;
    const Tint Dark=Col(0x14263a),Blue=Col(0x25a7ce),Paper=Col(0xecf5f5);
    for(int Side:{-1,1}){
        B.Box(F.Pt(3.96*Side,2.25),X*.23,Y*.17,Z*2.55,Dark);
        for(int J=0;J<3;J++) B.Box(F.Pt(3.96*Side,.54+.31*J),X*.242,Y*.18,Z*.064,Blue);
    }
    B.Box(F.Pt(0.,4.47),X*.242,Y*4.15,Z*.43,Dark);
    B.Box(F.Pt(0.,4.067),X*.254,Y*4.17,Z*.047,Blue);
    Sign(B,{25,F.Pt(0.,4.47)-X*.26-Z*2.,F.Heading(),0.,2.,0.,TEXT("TEKNISK MUSEUM")});
    for(int K=0;K<32;K++)for(int J=0;J<2;J++){
        const double Offset=(K-15.5)*.18;
        B.Panel(F.Pt(Offset,.018-.028*FMath::Square(Offset/3.35))+X*((J-.5)*.18),X*.091,Y*.091,(J+K)%2?Paper:Dark);
    }
    if(Ring){
        // The arrival path faces the start of the next ride. Cap the asphalt
        // beyond the timing gate so the rider never looks over a cut edge.
        for(int I=0;I<17;I++){
            const V Q=F.Pt(0.,-.048)+X*(3.5+3.*I);
            B.Panel(Q,X*1.52,Y*3.02,Col(0x515460));
            for(int Side:{-1,1})B.Panel(Q+Y*(2.82*Side)+Z*.012,X*1.51,Y*.05,Paper);
        }
    }
    B.Submit(Root,Mat,420.);
}

static void RingSection(Batch& B,Batch& Pavement,const TArray<V>& Path,const FDrivValley::FSpan& R,const FDrivValley::FSpan& Next,
                        bool Entrance,bool LastSpan,bool TwinBore)
{
    const int I=R.Index;
    const bool Motor=R.Flags&1024, Inside=R.Flags&2048;
    const bool Through=Path.Num()==9450;
    const double Start=2.*I;
    // At either end of the through route the two directions rejoin a
    // conventional road. Match the 120 m tapers baked into the riding lines.
    auto Divide=[&](double S){
        return FMath::SmoothStep(5020.,5140.,S)*(Through?1.-FMath::SmoothStep(13750.,13870.,S):1.);
    };
    const bool Divided=Start>=5140. && (!Through || Start<13750.);
    const FOsloFrame A(Path,I),C(Path,Next.Index);
    const V& X=A.X;const V& Y=A.Y;
    const Tint Steel=Col(0x65727c),Stone=Col(0xa6a8a4),Ice=Col(0xecf3f4),Dark=Col(0x293342);
    auto Band=[&](double L,double H,double D,double T,Tint Colour){
        B.Quad(A.Pt(L,H),C.Pt(L,H),C.Pt(D,T),A.Pt(D,T),Colour);
    };
    if(Motor){
        // The original road is eastbound. Add real asphalt for the entire
        // westbound side, including the tunnel floors. Maintain local crown,
        // texture scale and tyre heights independently of the opposing road.
        auto WestStrip=[&](const FOsloFrame& F,double S,double Width){
            const double K=Divide(S);
            const double Outside=-4.16-10.54*K;
            for(int J=0;J<=12;J++){
                const double L=FMath::Lerp(Outside,-Width,J/12.);
                const double Depth=-.028*FMath::Square(FMath::Min(1.,std::abs(L+10.27)/3.35));
                const double H=J==12?-.028:FMath::Lerp(-.036,Depth,K);
                OsloPave(Pavement,F.Pt(L,H),F.X,F.Y,S,L+10.27*K,4.23,
                         std::floor((I/96)*192./5.12));
            }
        };
        const int Base=Pavement.P.Num();
        WestStrip(A,Start,R.Width);WestStrip(C,Start+2.,Next.Width);
        for(int J=Base;J<Base+12;J++){
            Pavement.Face(J,J+13,J+14);Pavement.Face(J,J+14,J+1);
        }
        if(Divided){
            if(I%6<2){
                Band(-.068,.014,.068,.014,Ice);
                Band(-10.338,.014,-10.202,.014,Ice);
            }
            if(I%6==0){
                for(double W:{0.,-10.27})B.Box(A.Pt(W,.019),X*.048,Y*.063,Z*.012,Ice);
            }
            for(double D:{-14.18,-6.36}) Band(D-.056,.001,D+.056,.001,Ice);
        }else{
            auto Edge=[&](double D,double H,double Half,Tint T){
                const double A0=D*Divide(Start),A1=D*Divide(Start+2.);
                B.Quad(A.Pt(A0-Half,H),C.Pt(A1-Half,H),C.Pt(A1+Half,H),A.Pt(A0+Half,H),T);
            };
            Edge(-5.24,.022,.083,Col(0xf1c35e));
            if(I%3==0 && Divide(Start)>.32)Edge(-3.90,.017,.056,Ice);
            const double A0=-3.92-10.26*Divide(Start),A1=-3.92-10.26*Divide(Start+2.);
            B.Quad(A.Pt(A0-.058,.012),C.Pt(A1-.058,.012),C.Pt(A1+.058,.012),A.Pt(A0+.058,.012),Ice);
        }
        if(!Inside && Divided){
            Band(-21.,-1.91,-14.7,-.03,Col(0x64783c,1.,0));
            Band(-5.76,.006,-4.44,.006,Stone);
            Band(-5.40,.83,-5.17,.83,Stone);
            Band(-5.17,.83,-4.98,.16,Col(0x90969a));
            Band(-4.98,.16,-4.62,-.09,Steel);
            Band(-5.57,-.1,-5.40,.83,Steel);
            if(I%8==0)B.Box(A.Pt(-5.03,.58),X*.062,Y*.055,Z*.089,Ice);
            if(I%19==0){
                V Top=A.Pt(-5.31,9.4);
                B.Pole(A.Pt(-5.31,.75),Top,.108,.067,Steel);
                for(double D:{-1.,1.}){
                    V Lamp=Top+Y*(D*3.2)+Z*.54;
                    B.Pole(Top,Lamp,.059,.043,Steel);
                    B.Box(Lamp,X*.215,Y*.552,Z*.083,Dark);
                    B.Panel(Lamp-Z*.086,Y*.48,X*.188,Ice);
                }
            }
            // Galvanized barriers with two flutes and regular anchor posts.
            for(double Edge:{4.55,-14.48}){
                const double Side=Edge>0.?1.:-1.;
                for(double H:{.58,.77}){
                    Band(Edge,H-.105,Edge-Side*.085,H,Steel);
                    Band(Edge-Side*.085,H,Edge,H+.105,Stone);
                    Band(Edge,H+.105,Edge-Side*.085,H,Stone);
                    Band(Edge-Side*.085,H,Edge,H-.105,Steel);
                }
                B.Box(A.Pt(Edge+.085*Side,.34),X*.065,Y*.056,Z*.49,Steel);
            }
        }
    }
    if(!Inside){
        // Advance direction boards on the express section.
        if(I==3130 || I==4060 || I==5015 || I==3600){
            for(int Direction:{1,-1}){
                FOsloFrame Gantry=A;
                if(Direction<0){Gantry.O=Gantry.Pt(-10.27,0.);Gantry.X=-X;Gantry.Y=-Y;}
                for(double D:{-4.85,4.89})B.Pole(Gantry.Pt(D,-.12),Gantry.Pt(D,6.18),.097,.087,Steel);
                B.Box(Gantry.Pt(0.,6.09),X*.067,Y*5.06,Z*.125,Steel);
                const TCHAR* Label=Direction<0 ? (I==5015?TEXT("ULLEV�L"):I==4060?TEXT("SMESTAD"):I==3600?TEXT("RING 3"):TEXT("R�A")) : I==3130?TEXT("SMESTAD"):I==4060?TEXT("ULLEV�L"):I==3600?TEXT("RING 3"):TEXT("NYDALEN");
                B.Box(Gantry.Pt(0.,6.),X*.092,Y*3.18,Z*.784,Col(0x164984));
                Sign(B,{25,Gantry.Pt(0.,4.27)-Gantry.X*.132,Gantry.Heading(),0.,2.,0.,Label});
                for(double D:{-1.9,1.9}){
                    V P=Gantry.Pt(D,5.56)-Gantry.X*.099;
                    B.Panel(P,Z*.183,Gantry.Y*.055,Ice);
                    B.Tri(P-Gantry.Y*.197,P+Gantry.Y*.197,P-Z*.223,Ice);
                }
            }
        }
        return;
    }
    // A network junction can be the final row of a bore even though its
    // road flag is still set. Keep the portal flush with the section end.
    const bool Exit=LastSpan || !(Next.Flags&2048);
    constexpr double U[]={-4.95,-4.95,-4.90,-4.90,-4.60,-4.05,-3.13,-1.96,0.,1.96,3.13,4.05,4.60,4.90,4.90,4.95,4.95};
    constexpr double H[]={-.28,.44,.46,3.65,4.56,5.18,5.63,5.89,6.,5.89,5.63,5.18,4.56,3.65,.46,.44,-.28};
    for(int Bore=0;Bore<(TwinBore?2:1);++Bore){
        FOsloFrame From=A,To=C;
        if(Bore){From.O=A.Pt(-10.27,0.);To.O=C.Pt(-10.27,0.);}
        auto Ledge=[&](double L,double H0,double D,double T,Tint Colour){
            B.Quad(From.Pt(L,H0),To.Pt(L,H0),To.Pt(D,T),From.Pt(D,T),Colour);
        };
        // A closed twin-skinned vault blocks sunlight from above. The exposed
        // inner face is a tiled dado, an equipment channel and a curved roof.
        for(int J=0;J<16;J++){
            V P=From.Pt(U[J],H[J]),Q=From.Pt(U[J+1],H[J+1]),R1=To.Pt(U[J+1],H[J+1]),S=To.Pt(U[J],H[J]);
            const bool Lining=J==2 || J==13;
            // Continuous strip lighting across the concrete arches.
            const int StartVertex=B.P.Num();
            const V Normal=V::CrossProduct(R1-P,S-Q).GetSafeNormal();
            auto ArchLight=[&](int Station,int Rim){
                const double Lamp=.5+.5*std::cos(Station*UE_PI*.5);
                const double Rise=FMath::Clamp(H[Rim]/5.45,0.,1.);
                const double Glow=Lamp*(.082+.21*Rise);
                const double Dirt=Rim==2 || Rim==14?.71:1.;
                return Col(Lining?0xb9c2bc:J<2||J>13?0x606f78:0x58616a,
                    (.66+.12*Rise+Glow)*Dirt);
            };
            B.Vertex(P,Normal,ArchLight(I,J));B.Vertex(Q,Normal,ArchLight(I,J+1));
            B.Vertex(R1,Normal,ArchLight(I+1,J+1));B.Vertex(S,Normal,ArchLight(I+1,J));
            B.Face(StartVertex,StartVertex+1,StartVertex+2);B.Face(StartVertex,StartVertex+2,StartVertex+3);
            auto Shell=[&](const FOsloFrame& F,int K){
                return F.Pt(U[K]*1.029,H[K]*1.028);
            };
            B.Quad(Shell(To,J),Shell(To,J+1),Shell(From,J+1),Shell(From,J),Dark);
            if(Entrance || Exit){
                const auto& EntryFrame=Entrance?From:To;
                auto Outer=[&](int K){return EntryFrame.Pt(U[K]*1.14,H[K]*1.11);};
                V Up1=Outer(J),Up2=Outer(J+1);
                if(Entrance)B.Quad(P,Up1,Up2,Q,Stone);
                else B.Quad(S,R1,Up2,Up1,Stone);
            }
        }
        for(double Side:{-1.,1.}){
            double L=Side*4.88;
            const V Out=Y*Side;
            Ledge(FMath::Min(Side*4.21,L),.09,FMath::Max(Side*4.21,L),.09,Steel);
            if(I%2==0)B.Panel(From.Pt(L,2.06),X*(.019*Side),Z*1.59,Col(0x687474));
            for(double Height:{.79,3.34}){
                B.Quad(From.Pt(L,Height),To.Pt(L,Height),To.Pt(L,Height+.071),From.Pt(L,Height+.071),Steel);
                B.Quad(From.Pt(L,Height+.071),To.Pt(L,Height+.071),To.Pt(L,Height),From.Pt(L,Height),Steel);
            }
            // The raised escape walkway has a vertical nosing where it
            // meets the tarmac. White reflectors lead into the curve.
            const double Edge=Side*4.21;
            if(Side>0.)Ledge(Edge,-.082,Edge,.09,Stone);else Ledge(Edge,.09,Edge,-.082,Stone);
            if(I%8==0)B.Panel(From.Pt(4.87*Side,1.01),X*(.123*Side),Z*.065,Ice);
            if(I%16==0){
                B.Box(From.Pt(3.22*Side,5.34),X*.047,Y*.084,Z*.24,Steel);
                B.Box(From.Pt(4.67*Side,3.16),X*.064,Y*.21,Z*.042,Steel);
            }
            B.Pole(From.Pt(3.22*Side,5.25),To.Pt(3.22*Side,5.25),.046,.046,Dark,5);
            if(I%4==0){
                V P=From.Pt(2.84*Side,5.32);
                B.Box(P,X*1.42,Out*.226,Z*.11,Steel);
                B.Panel(P-Z*.115,Out*.20*Side,X*1.39,Col(0xfff8e0));
                B.Box(From.Pt(4.48*Side,.52),X*.074,Out*.072,Z*.096,Col(0xffde75));
            }
            if(I%41==0){
                V P=From.Pt(L,1.2);
                B.Box(P,X*.80,Out*.08,Z*1.14,Col(0x236b61));
                B.Box(P-Out*.08+Z*1.47,X*.65,Out*.105,Z*.22,Col(0x67ffb1));
                B.Box(P+X*1.35-Out*.10,X*.26,Y*.16,Z*.50,Col(0xb42824));
                B.Panel(P-Out*.092,X*(Side*.55),Z*.039,Ice);
                // Photoluminescent direction arrow and recessed door.
                const V Latch=P-Out*.104;
                B.Panel(Latch+Z*.53,X*(Side*.54),Z*.27,Col(0x173d42));
                B.Box(Latch+X*.46-Z*.15,X*.09,Y*.044,Z*.027,Stone);
                const V Mark=Latch+Z*1.47-Out*.09;
                B.Panel(Mark,X*(Side*.31),Z*.036,Col(0x205e4a));
                B.Tri(Mark+X*(Side*.20)-Z*.149,Mark+X*(Side*.45),Mark+X*(Side*.20)+Z*.149,Col(0x205e4a));
            }
        }
    }
    if(Entrance || Exit){
        const auto& E=Entrance?A:C;
        if(TwinBore){
            // Both continuous tunnel bores share one lintel and cut slope.
            const V In=E.X*(Entrance?1.:-1.);
            auto P=[&](double L,double W,double Height){return E.Pt(W,Height)+In*L;};
            auto Both=[&](V P0,V P1,V P2,V P3,Tint T){
                B.Quad(P0,P1,P2,P3,T); B.Quad(P3,P2,P1,P0,T);
            };
            for(double W:{-16.1,-5.18,6.35}){
                const double Half=W<-10.?1.09:W>0.?1.43:.39;
                B.Box(E.Pt(W,2.82),E.X*.61,E.Y*Half,Z*3.27,Stone);
                for(int J=0;J<4;J++)
                    B.Box(E.Pt(W,.47+1.35*J),E.X*.625,E.Y*(Half+.01),Z*.031,Steel);
            }
            B.Box(P(0.,-4.67,6.19),E.X*.67,E.Y*12.64,Z*.20,Steel);
            B.Box(P(0.,-4.67,6.57),E.X*.71,E.Y*12.75,Z*.21,Stone);
            B.Box(P(0.,-4.67,6.84),E.X*.74,E.Y*12.84,Z*.069,Steel);
            for(int J=0;J<16;J++){
                if(H[J+1]>3. || H[J]>3.)for(double W:{-10.27,0.}){
                    auto Arch=[&](int K,double T){return P(.21,W+U[K],T);};
                    Both(Arch(J,H[J]-.056),Arch(J+1,H[J+1]-.056),Arch(J+1,6.12),Arch(J,6.12),Steel);
                }
            }
            // Sod above the cut. Top and side returns meet the hillside,
            // leaving both lanes and all camera positions clear.
            auto Hill=[&](double L,double W){
                const double D=FMath::Max(0.,std::abs(W+4.65)-12.30);
                double Elev=6.80+FMath::Min(8.,L*.51)+(.8*std::sin(.31*W)+.53*std::cos(.66*L+.22*W))*FMath::Clamp(L*.16,0.,1.);
                // Stop above the vault. A descending back face would cross the bore.
                return P(L,W,Elev-D*.63);
            };
            for(int J=-11;J<9;J++){
                double A0=J*4.,A1=A0+4.;
                for(int K=0;K<6;K++){
                    double L=K*4.;
                    const Tint Turf=Col(K<2?0x718844:0x476a38,.93+.08*std::cos(.8*J+K),0);
                    Both(Hill(L,A0),Hill(L+4.,A0),Hill(L+4.,A1),Hill(L,A1),Turf);
                }
                if(A0>=8. || A1<=-16.){
                    double Side=A0>=8.?1.:-1.;
                    const V W0=Hill(0.,A0),W1=Hill(0.,A1);
                    Both(W0,W1,W1-In*8.-Z*10.,W0-In*8.-Z*10.,Col(0x667b43,1.,0));
                    if(A0==8. || A1==-16.){
                        V Q=Side>0.?W0:W1;
                        const V D=Q-In*12.-Z*7.;
                        Both(Q,D,D-Z*4.,Q-Z*9.,Steel);
                    }
                }
                if(J>=-8 && J<=6)for(int K=0;K<2;K++){
                    const double L=5.+K*10.+2.3*std::cos(J*1.31);
                    const V Centre=Hill(L,A0+2.1+.95*std::cos(J))-Z*.76;
                    Tree(B,{(J+K)%3?2:1,Centre,.357*J,6.9+1.9*std::sin(J*2.+K),2.49+.56*std::cos(J*3.),double(531+J*17+K),TEXT("")});
                }
            }
        }else{
            for(double D:{-1.,1.})B.Box(E.Pt(D*7.,2.89),E.X*.47,E.Y*1.91,Z*3.25,Stone);
            B.Box(E.Pt(0.,6.19),E.X*.52,E.Y*8.9,Z*.20,Steel);
            B.Box(E.Pt(0.,6.57),E.X*.55,E.Y*9.09,Z*.21,Stone);
        }
    }
}
