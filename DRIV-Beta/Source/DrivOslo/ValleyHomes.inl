// Width, depth and roof direction come from the map. Detailing uses a
// shared palette of painted timber, rendered concrete, slate and metal.
static void Home(Batch& B,const Prop& A)
{
    const V P=A.P,X=Dir(A.Yaw),Y=V::CrossProduct(Z,X);
    const double L=A.A*.5,W=A.B*.5,H=A.C;
    bool Block=A.Kind==6, Barn=A.Kind==5, Small=A.Kind==7;
    const int Seed=int(std::abs(A.P.X*12.+A.P.Y*31.));
    const uint32 Tones[]={0xb74839,0xf6ebd4,0xd6a55b,0xd0d6cc,0x454b4d,0xe5decf,0x889787};
    const uint32 Plaster[]={0xc6bca8,0xdaac81,0xe7ddcb,0xa36351,0x849295,0xd7d2c5,0xa8755f};
    const uint32 RGB=A.Label==TEXT("Bogstad")?0xf1e8cf:Block?Plaster[Seed%7]:Barn?0x9c3026:Tones[Seed%7];
    const Tint Wall=Col(RGB);
    const bool Modern=Block && Seed%3!=1;
    // Recessed terraces, brick walk-ups and commercial ribbon windows
    // alternate with the painted timber houses. Keep their map extents.
    const bool Office=Block && (L>23. || (Seed%5==1 && H>11.));
    const bool Balconies=Block && !Office && Seed%4!=0;
    const bool StoneBase=Block && !Modern;
    const bool Horizontal=!Block && !Barn && Seed%3==1;
    const double Setback=Balconies?(Modern?.08:.42):0.;
    // As on Tryvann, darkness under eaves and reflections of sky on
    // panes are vertex gradients. Each face follows its own outward normal.
    auto Gradient=[&](V Centre,V Across,V Up,Tint Low,Tint High){
        const V N=V::CrossProduct(Across,Up).GetSafeNormal();
        const int J=B.Vertex(Centre-Across-Up,N,Low);
        B.Vertex(Centre+Across-Up,N,Low); B.Vertex(Centre+Across+Up,N,High);
        B.Vertex(Centre-Across+Up,N,High);
        B.Face(J,J+1,J+2);B.Face(J,J+2,J+3);
    };
    const Tint Trim=Col(0xf2ead4),Dark=Col(0x2f343c),Glass=Col(0x385367),Stone=Col(0x8b8c86);
    const uint32 Tiles[]={0x963f28,0x393c42,0x4b504f,0x7e4a37,0x303941,0x5e5953};
    const uint32 TileHue=Barn?0x57595b:Tiles[Seed%6];
    const Tint Roof=Col(TileHue);
    const Tint Corner=Modern?Col(0x686e70):Trim;
    const int Floors=Block?FMath::Clamp(int(H/2.9),2,9):H>5.2&&!Barn?2:1;
    // Only the four faces of the foundation can be seen. The slight
    // offset also removes the coplanar band at the foot of the facade.
    // The measured central elevation can be more than a storey above
    // the downhill corner. Carry the plinth through the full cut bank.
    const double Skirt=FMath::Clamp(2.+.28*(L+W),4.,22.);
    const V Foot=P-Z*(Skirt-.24);
    for(double S:{-1.,1.}){
        Gradient(Foot+X*((L+.013)*S),Y*(S*(W+.013)),Z*Skirt,Col(0x424643),Stone);
        Gradient(Foot+Y*((W+.013)*S),X*(-S*(L+.013)),Z*Skirt,Col(0x424643),Stone);
        if(Block){
            // Expansion joints in the retaining wall on steep sites.
            for(double M=3.;M<2.*L;M+=4.5)
                B.Panel(P+Y*((W+.027)*S)+X*(M-L)-Z*4.55,X*(-S*.042),Z*4.52,Col(0x626360));
            Gradient(P+Y*((W+.029)*S)-Z*2.93,X*(-S*L),Z*.082,Col(0x575950),Col(0x9b9b8e));
        }
    }
    const double Step=H/Floors;
    for(int J=0;J<Floors;++J){
        const double Recess=Setback*J;
        const V C=P+Z*(Step*J);
        const double Deep=FMath::Max(FMath::Min(W,2.),W-Recess);
        const uint32 Facade=!J && StoneBase?0x827b70:RGB;
        const double Shade=J?1.:.86;
        for(double G:{-1.,1.}){
            V End=C+X*(G*L);
            Gradient(End+Z*(Step*.5),Y*(G*Deep),Z*(Step*.5),Col(Facade,Shade*.84),Col(Facade,.98));
            if(Block){
                // End facades carry stairwell glazing or a vertical service
                // reveal, including buildings facing the road end-on.
                const V Stair=End+X*(.017*G)+Z*(Step*.50);
                Gradient(Stair,Y*(G*.71),Z*(Step*.5),Col(0x233342),Col(0x74a0af));
                B.Panel(Stair+X*(.014*G),Y*(G*.75),Z*.055,Dark);
                B.Panel(Stair+X*(.015*G),Y*(G*.032),Z*(Step*.5),Dark);
                // Projecting stairwell frame, with a landing one half-floor
                // above the apartments and a return visible from the road.
                for(double K:{-1.,1.}){
                    const V Jamb=Stair+Y*(.765*K)+X*(.132*G);
                    B.Panel(Jamb,Y*(.067*G),Z*(Step*.5),Corner);
                    B.Panel(Jamb-X*(.066*G)+Y*(.067*K),X*(-.066*K),Z*(Step*.5),Dark);
                }
                B.Panel(Stair+X*(.031*G)-Z*(Step*.25),Y*(.70*G),Z*.062,Corner);
                if(Deep>5.)for(double K:{-1.,1.}){
                    const V CornerBay=Stair+Y*(Deep*.79*K);
                    Gradient(CornerBay,Y*(G*.87),Z*.85,Col(0x2d404d),Col(0x809fa8));
                    B.Panel(CornerBay+X*(.012*G),Y*(G*.026),Z*.86,Trim);
                }
            }
        }
        for(double S:{-1.,1.}){
            V O=Y*S,Q=X*(-S);
            V Side=C+O*Deep;
            Gradient(Side+Z*(Step*.5-.24),Q*L,Z*(Step*.5-.24),Col(Facade,Shade*.90),Col(Facade,1.01));
            Gradient(Side+Z*(Step-.24),Q*L,Z*.24,Col(Facade,1.01),Col(Facade,.60));
            if(!Block && !Small){
                // Repeated clapboards cast narrow shadows. Vertical boards
                // have an irregular paint depth on barns and outbuildings.
                if(Horizontal){
                    const int Courses=FMath::Clamp(int(Step/.18),6,27);
                    for(int K=1;K<Courses;++K)
                        B.Panel(Side+O*.008+Z*(Step*K/Courses),Q*L,Z*.012,Col(RGB,.73));
                }else{
                    const int N=FMath::Clamp(int(A.A/(Barn?.31:.38)),4,56);
                    for(int K=1;K<N;++K){
                        const V Board=Side+Q*(L*(2.*K/N-1.))+O*.012+Z*(Step*.5);
                        const double Gain=.71+.09*std::cos(13.73*K+Seed);
                        Gradient(Board,Q*(Barn?.031:.018),Z*(Step*.5),Col(RGB,.84*Gain),Col(RGB,Gain));
                    }
                }
            }
            if(Block && (!Balconies || !J)){
                const Tint Band=Office?Dark:Col(0xb2ac9e);
                B.Panel(Side+O*.054+Z*(Step-.085),Q*L,Z*.085,Band);
                if(!J && Office){
                    B.Box(Side+O*.38+Z*(Step-.17),X*L,Y*.55,Z*.094,Dark);
                    B.Panel(Side+O*.94+Z*(Step-.17),Q*L,Z*.037,Trim);
                }
            }
            if(Balconies && J){
                B.Box(Side+O*.76+Z*.08,X*(L+.12),Y*.86,Z*.12,Trim);
                if(Modern){
                    Gradient(Side+O*1.56+Z*.61,Q*L,Z*.46,Col(0x39505c),Col(0x809a9e));
                    for(int K=0,N=FMath::Clamp(int(L/1.3),2,18);K<=N;++K)
                        B.Panel(Side+O*1.58+Z*.61+Q*(L*(2.*K/N-1.)),Q*.037,Z*.48,Dark);
                }else B.Box(Side+O*1.56+Z*.58,X*L,Y*.07,Z*.49,Col(0x95968d));
                B.Box(Side+O*1.56+Z*1.08,X*L,Y*.09,Z*.036,Dark);
                for(double E:{-1.,1.}){
                    const V Return=Side+Q*(L*E)+O*.78+Z*.62;
                    Gradient(Return,O*(-.78*E),Z*.45,Col(0x465b61),Col(0x91a3a4));
                }
                if((Seed+J)%3!=0){
                    const V Planter=Side+Q*(L*.57)+O*1.58+Z*.99;
                    B.Box(Planter,X*.54,Y*.139,Z*.091,Col(Seed%2?0x734332:0x3f4a52));
                    B.Box(Planter+Z*.128,X*.49,Y*.11,Z*.055,Col(0x476134));
                }
            }
            const int Bays=FMath::Clamp(int(A.A/(Barn?5.2:3.05)),1,Office?18:12);
            for(int I=0;I<Bays;++I){
                V Mid=Side+Q*(L*((2.*I+1.)/Bays-1.));
                if(I==Bays/2 && S>0. && !J){
                    const double Dw=Barn?FMath::Min(L*.75,1.85):.62;
                    const double Dh=Barn?FMath::Min(H*.45,2.04):1.12;
                    B.Panel(Mid+Z*Dh+O*.026,Q*(Dw+.10),Z*(Dh+.1),Trim);
                    B.Panel(Mid+Z*Dh+O*.04,Q*Dw,Z*Dh,Dark);
                    B.Box(Mid+O*.55+Z*.09,X*(Dw+.28),Y*.56,Z*.12,Stone);
                    if(!Barn){
                        B.Panel(Mid+Z*1.67+O*.06,Q*.36,Z*.29,Glass);
                        B.Panel(Mid+Z*.95+O*.063+Q*.44,Q*.09,Z*.028,Trim);
                        if(!Block && !Small){
                            const V Cap=Mid+Z*2.41+O*.48;
                            if(Seed%3 && Step>2.96){
                                // Painted, cross-gabled porch. Keep the entrance
                                // inside the existing stair and canopy footprint.
                                const V Peak=Cap+Z*.51;
                                for(double K:{-1.,1.}){
                                    const V Eave=Cap+Q*(K*1.23);
                                    B.Panel((Eave+Peak)*.5,O*(-.63*K),(Peak-Eave)*.5,Roof);
                                    const V Verge=(Eave+Peak)*.5+O*.631;
                                    B.Panel(Verge,(Peak-Eave)*.5,Z*(-K*.069),Trim);
                                    B.Panel(Eave,O*(-.63*K),Z*.065,Trim);
                                }
                                B.Tri(Cap+O*.62-Q*1.23,Cap+O*.62+Q*1.23,Peak+O*.62,Wall);
                                B.Panel(Cap+O*.637,Q*1.24,Z*.056,Trim);
                            }else B.Box(Cap,X*1.23,Y*.63,Z*.075,Roof);
                            for(double K:{-1.,1.})
                                B.Pole(Mid+O*.83+Q*(K*.95),Mid+O*.83+Q*(K*.95)+Z*2.38,.063,.063,Trim,4);
                        }
                    }else{
                        B.Panel(Mid+O*.06+Z*Dh,Q*.035,Z*Dh,Trim);
                        for(double Leaf:{-1.,1.}){
                            const V Gate=Mid+O*.066+Z*Dh+Q*(Leaf*Dw*.5);
                            B.Panel(Gate,Q*(Dw*.45),Z*(Dh-.08),Col(0x753321));
                            for(double Slant:{-1.,1.}){
                                const V Brace=Q*(Dw*.43)+Z*((Dh-.11)*Slant);
                                B.Panel(Gate+O*.012,Brace,V::CrossProduct(O,Brace).GetSafeNormal()*.047,Trim);
                            }
                        }
                    }
                    continue;
                }
                const bool Lobby=Block && !J && (Office || Seed%4==0);
                const double R=FMath::Min(L/Bays-.10,Barn?.42:Office?L/Bays-.133:Block?1.16:.69);
                const double Height=FMath::Min(Step*.42,Barn?.44:Lobby?Step*.39:Office?.95:.74);
                V Win=Mid+Z*(Barn?Step*.73:Lobby?Step*.47:Step*.54);
                const double Light=std::sin(Seed*.047+I*1.985+J*3.395+S);
                const Tint Frame=Modern?Dark:Trim;
                B.Panel(Win+O*.022,Q*(R+.105),Z*(Height+.11),Col(RGB,.52));
                B.Panel(Win+O*.027,Q*(R+.075),Z*(Height+.086),Frame);
                Gradient(Win+O*.034,Q*R,Z*Height,Col(Light>.88?0xd9945a:0x253948),Col(0x7babbc,.83+.20*Light));
                if(Light>.27){
                    const double Drop=(.14+.22*Light)*Height;
                    B.Panel(Win+O*.041+Z*(Height-Drop),Q*R,Z*Drop,Col(0xc4bca7));
                }
                B.Panel(Win+O*.05,Q*.032,Z*Height,Frame);
                if(Lobby || !Modern)B.Panel(Win+O*.051+Z*(Height*.37),Q*R,Z*.026,Frame);
                if(Lobby || Office){
                    // Glazed ribbon bays and recessed stone piers.
                    const V Pier=Mid+O*.06+Q*(L/Bays-.063)+Z*(Step*.5);
                    B.Panel(Pier,Q*.064,Z*(Step*.5),Col(0xced0c7));
                    B.Panel(Pier-Q*.064-O*.029,O*.029,Z*(Step*.5),Col(0x626970));
                    if(Lobby && Light<.07)
                        B.Panel(Win+O*.061-Z*(.22*Height),Q*(R*.97),Z*.039,Col(0xd3dedb));
                }
                const V Sill=Win-Z*(Height+.11)+O*.16;
                B.Panel(Sill,Q*(R+.12),Z*.044,Frame);
                B.Panel(Sill+Z*.044-O*.08,Q*(R+.12),-O*.08,Frame);
            }
            for(double End:{-1.,1.}){
                V Gable=C+X*(L*End);
                const V Strip=Gable+Y*(Deep*S)+Z*(Step*.5);
                B.Panel(Strip+X*(End*.032)-Y*(S*.044),Y*(End*.077),Z*(Step*.5),Corner);
                B.Panel(Strip+Y*(S*.032)-X*(End*.044),Q*.077,Z*(Step*.5),Corner);
                if(!Small && Deep>2.45 && (!Barn || Deep*.46>FMath::Min(1.72,W*.32)+.70)){
                    V Win=Gable+X*(.032*End)+Y*(Deep*.46*S)+Z*(Step*.54);
                    B.Panel(Win,Y*(.65*End),Z*.78,Trim);
                    Gradient(Win+X*(.02*End),Y*(.57*End),Z*.69,Col(0x233144),Col(0x86adbb));
                    B.Panel(Win+X*(.03*End),Y*(.03*End),Z*.7,Trim);
                }
            }
        }
    }
    if(A.Label==TEXT("Bogstad")){
        for(double S:{-1.,1.}){
            V O=P+Y*(S*(W+1.3));
            B.Box(O+Z*(H*.8),X*4.1,Y*1.65,Z*.21,Trim);
            for(int J=-3;J<=3;J+=2)B.Pole(O+X*double(J)+Y*S-Z*.1,O+X*double(J)+Y*S+Z*(H*.8),.23,.19,Trim,8);
            V End=O+Y*(S*1.65)+Z*(H*.8+.15);
            B.Tri(End+X*(4.1*S),End-X*(4.1*S),End+Z*2.3,Trim);
        }
    }
    if(Block){
        B.Box(P+Z*(H+.11),X*(L+.16),Y*FMath::Max(2.3,W-Setback*(Floors-1)+.22),Z*.165,Dark);
        const double Top=FMath::Max(2.,W-Setback*(Floors-1));
        const V Plant=P+Z*(H+.6)+X*(L*.34);
        B.Box(Plant,X*(L*.24),Y*1.45,Z*.55,Stone);
        B.Box(Plant+Z*.58,X*(L*.24+.13),Y*1.53,Z*.073,Dark);
        for(double S:{-1.,1.}){
            B.Panel(Plant+Y*(S*1.47),X*(-S*L*.19),Z*.29,Dark);
            for(int J=-1;J<=1;++J)
                B.Panel(Plant+Y*(S*1.483)+Z*(J*.137),X*(-S*L*.19),Z*.025,Col(0x778287));
            const V Coping=P+Z*(H+.36)+Y*((Top+.086)*S);
            B.Panel(Coping,X*(S*(L+.16)),Y*(S*.14),Trim);
            B.Panel(Coping+Y*(S*.14)-Z*.087,X*(-S*(L+.16)),Z*.087,Stone);
        }
        return;
    }
    const double Rise=FMath::Min(5.7,W*.53);
    const V Ridge=P+Z*(H+Rise);
    for(double S:{-1.,1.}){
        const V Edge=P+Y*((W+.43)*S)+Z*(H-.18);
        const V Span=X*((L+.45)*S);
        // Diffuse streaks down the slate, lighter dry ridge and darker
        // eaves. Reverse faces below the overhang close the visible roof.
        const V Slope=Ridge-Edge;
        const V Normal=V::CrossProduct(-Span,Slope).GetSafeNormal();
        const int Panels=Small?3:Barn?9:7;
        for(int K=0;K<=Panels;++K){
            const V Shift=Span*(1.-2.*K/Panels);
            const double Glow=.99+.097*std::sin(Seed+.844*K)+.054*std::cos(2.19*K);
            const int First=B.Vertex(Edge+Shift,Normal,Col(TileHue,Glow*.81));
            B.Vertex(Ridge+Shift,Normal,Col(TileHue,Glow*1.14));
            if(K){ B.Face(First-2,First,First+1);B.Face(First-2,First+1,First-1); }
        }
        const V Underside=Slope*(.43/(W+.43));
        B.Quad(Edge-Span,Edge+Span,Edge+Span+Underside,Edge-Span+Underside,Col(0x53483f));
        if(!Small && !Barn){
            const int Runs=FMath::Clamp(int(Slope.Size()/.39),4,19);
            for(int K=1;K<Runs;++K)
                B.Panel(Edge+Slope*(double(K)/Runs)+Normal*.011,-Span,Slope.GetSafeNormal()*.016,Col(TileHue,.69));
        }
        B.Panel(Ridge-Slope.GetSafeNormal()*.084+Normal*.018,-Span,Slope.GetSafeNormal()*.093,Col(TileHue,1.21));
        B.Box(Edge,X*(L+.48),Y*.08,Z*.105,Trim);
        V End=P+X*(L*S)+Z*H;
        B.Tri(End-Y*(W*S),End+Y*(W*S),End+Z*Rise,Wall);
        for(double K:{-1.,1.})B.Pole(Edge+Span*K,Ridge+Span*K,.102,.102,Trim,4);
        const V Eaves=Edge+Y*(.112*S);
        B.Panel(Eaves,X*(-S*(L+.47)),Z*.059,Dark);
        B.Panel(Eaves+Z*.059,X*(L+.47),Y*.058,Col(0x687072));
        const V Face=End+X*(S*.016),Across=Y*S,Out=X*S;
        if(Barn){
            const int Boards=FMath::Clamp(int(2.*W/.32),8,52);
            for(int I=1;I<Boards;++I){
                const double U=I*2./Boards-1.;
                const double Peak=Rise*(1.-std::abs(U));
                Gradient(Face+Across*(W*U)+Z*(.5*(Peak-H)),Across*.025,Z*(.5*(Peak+H)),Col(RGB,.56),Col(RGB,.86));
            }
            const double DoorW=FMath::Min(1.72,W*.32),DoorH=FMath::Min(1.96,H*.34);
            const V Gate=Face+Out*.066-Z*(H-DoorH);
            B.Panel(Gate,Across*(DoorW+.112),Z*(DoorH+.117),Trim);
            Gradient(Gate+Out*.016,Across*DoorW,Z*DoorH,Col(0x652f27),Col(0x9c3e30));
            B.Panel(Gate+Out*.028,Across*.045,Z*DoorH,Dark);
            for(double Leaf:{-1.,1.}){
                const V Strut=Across*(Leaf*DoorW*.476)+Z*(DoorH*.95);
                B.Panel(Gate+Out*.041+Across*(DoorW*.5*Leaf),Strut,V::CrossProduct(Out,Strut).GetSafeNormal()*.067,Trim);
                for(double K:{-.72,.72})
                    B.Panel(Gate+Out*.055+Across*(DoorW*.78*Leaf)+Z*(K*DoorH),Across*(DoorW*.22),Z*.058,Dark);
            }
            const V Loft=Face+Z*(Rise*.29)+Out*.04;
            B.Panel(Loft,Across*.67,Z*.47,Trim);
            B.Panel(Loft+Out*.02,Across*.6,Z*.39,Dark);
            for(int I=-2;I<=2;++I)B.Panel(Loft+Out*.035+Z*(I*.14),Across*.60,Z*.038,Col(0x656565));
        }else if(Small && W>1.76){
            const V Gate=Face-Z*(H-1.07);
            if(S>0.){
                const double Half=FMath::Min(1.63,W*.81);
                B.Panel(Gate,Across*(Half+.094),Z*1.15,Trim);
                Gradient(Gate+Out*.016,Across*Half,Z*1.07,Col(0x726e64),Col(0xbcb8aa));
                for(int K=-2;K<=2;++K)B.Panel(Gate+Out*.03+Z*(.361*K),Across*Half,Z*.017,Dark);
            }else{
                B.Panel(Gate+Z*.48,Across*.81,Z*.39,Trim);
                Gradient(Gate+Out*.016+Z*.48,Across*.74,Z*.32,Col(0x203742),Col(0x87aaba));
                B.Panel(Gate+Out*.027+Z*.48,Across*.032,Z*.32,Trim);
            }
        }
        if(!Small){
            const V Drain=Edge+X*(S*(L-.16));
            B.Pole(Drain,Drain-Y*(S*.31)-Z*.28,.056,.056,Dark,5);
            B.Pole(Drain-Y*(S*.31)-Z*.28,Drain-Y*(S*.31)-Z*H,.055,.055,Dark,5);
            if(!Barn && W>2.8){
                const V Window=End+X*(.029*S)+Z*(Rise*.37);
                B.Panel(Window,Y*(.56*S),Z*.41,Trim);
                Gradient(Window+X*(.02*S),Y*(.48*S),Z*.34,Col(0x192d3a),Col(0x668c9e));
                B.Panel(Window+X*(.026*S),Y*(.03*S),Z*.36,Trim);
            }
        }
        if(!Small && !Barn && W>3. && L>4.2 && S>0. && Seed%3==0){
            // A dormer grows out of the roof plane, with a sloping zinc cap
            // and two triangular cheeks. Stay below the ridge and above the wall.
            const V Front=Edge+Slope*.24-X*(L*.28);
            const V Back=Edge+Slope*.83-X*(L*.28);
            const V Top=Front+Z*((Back.Z-Front.Z)*.87);
            const V DormerSpan=-X*.982;
            const V Centre=(Front+Top)*.5;
            const V Up=(Top-Front)*.5;
            B.Panel(Centre,DormerSpan,Up,Wall);
            B.Panel(Centre+Y*.021,DormerSpan*.81,Up*.83,Trim);
            Gradient(Centre+Y*.045,DormerSpan*.74,Up*.72,Glass,Col(0x8db1bd));
            B.Panel(Centre+Y*.059,DormerSpan*.043,Up*.79,Trim);
            B.Tri(Front+DormerSpan,Back+DormerSpan,Top+DormerSpan,Wall);
            B.Tri(Front-DormerSpan,Top-DormerSpan,Back-DormerSpan,Wall);
            B.Panel((Back+Top)*.5+Z*.074,DormerSpan*1.13,(Back-Top)*.57,Dark);
            B.Panel(Top+(Top-Back)*.07+Z*.041,DormerSpan*1.13,Z*.079,Trim);
        }
        if(Barn)for(int I=1;I<26;++I){
            V Shift=Span*(I/13.-1.);
            B.Panel(Edge+Shift+Slope*.5+Normal*.024,-Span.GetSafeNormal()*.038,Slope*.5,Col(0x818886));
        }
    }
    if(!Barn&&!Small){
        const V Flue=Ridge+X*(L*.43)-Y*.6;
        B.Box(Flue,X*.29,Y*.31,Z*.94,Col(0x6a4134));
        B.Box(Flue+Z*.95,X*.34,Y*.36,Z*.068,Dark);
        B.Box(Flue+Z*1.075,X*.23,Y*.20,Z*.087,Col(0x252b2c));
    }
}
static void Church(Batch& B,const Prop& A)
{
    V X=Dir(A.Yaw),Y=V::CrossProduct(Z,X);
    Prop Hall=A; Hall.Kind=4;Hall.A=22.;Hall.B=10.;Hall.C=7.;
    Home(B,Hall);
    V O=A.P-X*10.;
    B.Box(O+Z*7.,X*2.7,Y*2.7,Z*7.8,Col(0xb25f46));
    B.Box(O+Z*14.,X*2.86,Y*2.86,Z*.19,Col(0xede1c8));
    B.Pole(O+Z*14.8,O+Z*26.,4.24,.05,Col(0x303b3b),4);
    B.Pole(O+Z*25.6,O+Z*27.2,.06,.06,Col(0xc29952));
    B.Pole(O+Z*26.7-X*.45,O+Z*26.7+X*.45,.06,.06,Col(0xc29952));
}
static void Cabin(Batch& B,const Prop& A)
{
    V X=Dir(A.Yaw),Y=V::CrossProduct(Z,X),O=A.P;
    B.Box(O+Z*1.48,X*2.86,Y*1.16,Z*1.07,Col(0xebe8d7));
    B.Box(O+Z*2.53,X*2.74,Y*1.13,Z*.11,Col(0xd4d4ce));
    B.Box(O+Z*1.11,X*2.88,Y*1.18,Z*.08,Col(0x305468));
    for(double S:{-1.,1.}){
        B.Panel(O+Z*1.76+Y*(S*1.177)-X,X*(-S*1.17),Z*.396,Col(0x263d49));
        B.Panel(O+Z*1.74+X*(S*2.88),Y*(S*.9),Z*.42,Col(0x263d49));
        B.Pole(O+Z*.34+Y*(S*.95),O+Z*.34+Y*(S*1.18),.35,.35,Col(0x191e23),11);
        B.Box(O+Z*.31+Y*(S*1.15),X*.19,Y*.055,Z*.19,Col(0x5f6262));
    }
}
static void Detail(Batch& B,const Prop& A)
{
    const V P=A.P,X=Dir(A.Yaw),Y=V::CrossProduct(Z,X);
    if(A.Kind==14){
        V Q=P+X*A.A+Z*A.B;
        Tint Timber=Col(A.C>0.?0xd8d4bd:0x70503a);
        B.Box(P+Z*.32,X*.06,Y*.06,Z*.78,Timber);
        for(double H:{.43,.92})B.Pole(P+Z*H,Q+Z*H,.058,.058,Timber,4);
    }else if(A.Kind==15){
        B.Pole(P-Z*.35,P+Z*7.3,.093,.052,Col(0x657076),8);
        V Cap=P+Z*7.32+X*1.75;
        B.Pole(P+Z*6.97,Cap,.057,.04,Col(0x777e7f));
        B.Box(Cap,X*.42,Y*.155,Z*.074,Col(0x47535a));
        B.Box(Cap-Z*.07,X*.34,Y*.13,Z*.03,Col(0xf3edd3));
    }else if(A.Kind==17){
        for(double S:{-1.,1.})for(double K:{-1.,1.}){
            V Leg=P+X*(S*1.65)+Y*(K*.8);
            B.Pole(Leg-Z*.1,Leg+Z*2.37,.045,.045,Col(0x364953));
        }
        B.Box(P+Z*2.41,X*1.95,Y*1.02,Z*.102,Col(0x243b45));
        B.Box(P+Z*1.22-Y*.8,X*1.67,Y*.04,Z*1.08,Col(0x718e94));
        B.Box(P+Z*.48-Y*.37,X*1.38,Y*.3,Z*.067,Col(0xb48857));
        for(double S:{-1.,1.})B.Box(P+Z*.21-Y*.37+X*(S*1.15),X*.059,Y*.21,Z*.25,Col(0x33474b));
        // A timetable, enamel header band, route diagram and red stop flag.
        B.Box(P+Z*2.32,X*1.98,Y*1.04,Z*.044,Col(0xc03930));
        const V T=P+Z*1.52-Y*.74-X*.75;
        B.Panel(T,-X*.35,Z*.46,Col(0xf2eee4));
        B.Panel(T+Y*.01+Z*.36,-X*.32,Z*.067,Col(0xbd4135));
        for(int J=0;J<9;++J)B.Panel(T+Y*.012+Z*(.21-.077*J),-X*.29,Z*.011,Col(0x68737a));
        const V Sign=P+X*1.65+Y*.8+Z*2.74;
        B.Box(Sign,X*.036,Y*.32,Z*.26,Col(0xbd312e));
        for(double S:{-1.,1.}){
            const V Centre=Sign+X*(S*.042);
            B.Panel(Centre,Y*(S*.21),Z*.134,Col(0xf6efe2));
            for(int J=-1;J<=1;++J)B.Panel(Centre+X*(S*.008)+Y*(J*.124)+Z*.053,Y*(S*.049),Z*.052,Col(0x39505d));
        }
    }else if(A.Kind==18){
        V Q=P+X*A.A+Z*A.B;
        B.Pole(P-Z*.7,P+Z*.78,.064,.058,Col(0x8e8c81),5);
        B.Pole(P+Z*.71,Q+Z*.71,.14,.14,Col(0x9eabae),6);
    }
}
