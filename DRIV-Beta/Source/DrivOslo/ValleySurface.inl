static void tile(Batch& Soil,const Prop& A)
{
    // Four sampled corners, stored once per cell. Positive X is north.
    double S=A.Yaw;
    V P=A.P,Q(P.X+S,P.Y,A.A),R(P.X+S,P.Y+S,A.B),T(P.X,P.Y+S,A.C);
    int32 Surface=FCString::Atoi(*A.Label);
    const uint32 Palette[]={0x688447,0x32553e,0x889947,0x467d38,0x65a14d,0x73ad57,0xd9c18c,0x467a89,0x74894b,0x657756,0x83984a};
    const bool Water=Surface==7;
    double Gain=Water?1.:.94+.04*std::sin(P.X*.043)+.06*std::cos(P.Y*.053);
    if(Surface==3 || Surface==4) Gain*=std::sin(.31*P.X+.24*P.Y)>0?1.055:.97;
    if(Water && std::abs(Q.Z-P.Z)+std::abs(R.Z-P.Z)+std::abs(T.Z-P.Z)<.02){
        // Continuous colour at shared corners; hints of sky across the deeper water.
        const int I=Soil.P.Num();
        for(V Corner:{P,Q,R,T}){
            const double G=.89+.069*std::sin(Corner.Y*.28+Corner.X*.076)+.042*std::sin(Corner.X*.199-Corner.Y*.31);
            Soil.Vertex(Corner,Z,Col(0x467e96,G),FVector2D(Corner.X*.20,Corner.Y*.20));
        }
        Soil.Face(I,I+1,I+2);Soil.Face(I,I+2,I+3);
        if((P.Z<1.5 && S<=20. && std::sin(.19*P.X-.37*P.Y)>.19) || (P.X>1450. && P.X<2130. && P.Y>-2440. && P.Y<-2030.) || (P.Z>148. && S<21.)){
            FRandomStream Wave(int(P.X*107+P.Y*1513));
            for(int K=0;K<2;K++){
                V Mid=P+V(S*Wave.FRand(),S*Wave.FRand(),.038);
                V Long=V(.25,-1.,0.)*(.23+1.20*Wave.FRand()), Across=V(1.,.25,0.)*(.017+.062*Wave.FRand());
                Soil.Quad(Mid-Long,Mid-Across,Mid+Long,Mid+Across,Col(K?0x70adba:0x6297ac,.9+.22*Wave.FRand()));
            }
        }
        return;
    }
    Soil.Quad(P,Q,R,T,Col(Palette[FMath::Clamp(Surface,0,10)],Gain,Water?255:0));
}
static void Road(USceneComponent* Root,UMaterialInterface* Ground,UMaterialInterface* Paint,const TArray<V>& Path,const TArray<FDrivValley::FSpan>& Rows,int KongOffset=-1)
{
    if(Rows.Num()<2)return;
    // Only the long Kongsveien strip has a local zero in the free
    // network. The short final roundabout on Dawn remains unstriped.
    const int KongBase=KongOffset==1540 && Rows.Num()>970?Rows[0].Index:0;
    auto KongAt=[&](int I){return KongOffset<0?-1:KongOffset+2*(Rows[I].Index-KongBase);};
    auto BikeLane=[&](int I){
        const int Meter=KongAt(I);
        return (Meter>=1548 && Meter<2296) || (Meter>=2384 && Meter<3476);
    };
    auto WidthAt=[&](int I){return BikeLane(I)?2.52:Rows[I].Width;};
    const auto Centre=[&](int I){return Path[Rows[FMath::Clamp(I,0,Rows.Num()-1)].Index]*.01;};
    auto Tangent=[&](int I){return (Centre(I+1)-Centre(I-1)).GetSafeNormal();};
    auto At=[&](int I,double D,double Lift=0.){
        const auto& Row=Rows[I];
        const V Across=V::CrossProduct(Z,Tangent(I)).GetSafeNormal();
        double A=FMath::Abs(D);
        double H=-.028*FMath::Square(FMath::Min(A/3.35,1.));
        const double W=WidthAt(I);
        if(A>W)H-=.044*FMath::Min(1.,(A-W)/.47);
        if(A>W+.47)H+=FMath::Clamp((A-W-.47)/(14.-W-.47),0.,1.)*(D<0?Row.Left:Row.Right);
        return Centre(I)+Across*D+Z*(H+Lift);
    };
    bool TwinBore=false;
    for(int Start=0;Start<Rows.Num()-1;Start+=96){
        Batch Roadway,Verge,Structures,WestRoad;
        const int End=FMath::Min(Start+96,Rows.Num()-1);
        for(int I=Start;I<=End;++I){
            const auto& Row=Rows[I];
            const V F=Tangent(I),Side=V::CrossProduct(Z,F).GetSafeNormal();
            const double Width=WidthAt(I);
            const bool Cycle=BikeLane(I);
            const int Meter=KongAt(I);
            const bool Bridge=Cycle && Meter<2296;
            const int Flags=Cycle?32:Row.Flags;
            const double Station=(Row.Index-KongBase)*2.+FMath::Max(0,KongOffset);
            const double TileBase=std::floor(((Rows[Start].Index-KongBase)*2.+FMath::Max(0,KongOffset))/5.12);
            const double Tone=.968+.037*std::sin(I*.13)+.021*std::cos(I*.37);
            // Split the profile along the white stripe so red asphalt and
            // blacktop have a clean edge and independent material attributes.
            constexpr int Columns=14;
            const int First=Roadway.P.Num();
            for(int J=0;J<Columns;++J){
                const double D=Cycle?(J<9?FMath::Lerp(-Width,.52,J/8.):.52+.5*(J-9)):
                                     (J<9?-Width+Width*(J/8.)*1.20:Width*(.20+.20*(J-9)));
                OsloPave(Roadway,At(I,D),F,Side,Station,D,Width,TileBase,Cycle && J>=9,(Flags&32)!=0);
                if(I!=End && J!=8 && J+1<Columns){
                    const int K=First+J;
                    Roadway.Face(K,K+Columns,K+Columns+1);Roadway.Face(K,K+Columns+1,K+1);
                }
            }
            if(I==End)continue;
            if(I>=2 && I+2<Rows.Num() && Width==WidthAt(I-1) && Width==WidthAt(I+1)){
                OsloStreetFinish(Structures,int(Station*.5),Flags,Cycle,Width,[&](double S,double D,double Lift){
                    const int L=S<0.?I-1:I;
                    return FMath::Lerp(At(L,D,Lift),At(L+1,D,Lift),S*.5+(S<0.?1.:0.));
                });
            }
            auto Strip=[&](double D,double E,double D2,double E2,double Lift,Tint T){
                Verge.Quad(At(I,D,Lift),At(I+1,D2,Lift),At(I+1,E2,Lift),At(I,E,Lift),T);
            };
            const double Next=WidthAt(I+1);
            if(Cycle){
                Strip(.46,.58,.46,.58,.012,Col(0xf3efdc,Tone));
                Strip(-Width+.14,-Width+.24,-Next+.14,-Next+.24,.013,Col(0xefe9d7,Tone));
                if(Meter%70==8){
                    OsloCycleMark(Structures,At(I,1.52,.022),F,Side);
                    if(Bridge)OsloCycleMark(Structures,At(I,-1.11,.022),-F,-Side);
                }
                const double D=Bridge?4.57:4.36;
                const double H=Bridge?1.39:1.06;
                const V A=At(I,Width)+Side*(D-Width),C=At(I+1,Next)+V::CrossProduct(Z,Tangent(I+1)).GetSafeNormal()*(D-Next);
                const Tint Coal=Col(0x303b45),Steel=Col(0x869599);
                Structures.Pole(A-Z*.16,A+Z*H,.054,.045,Coal,5);
                for(double L:{H,H-.39,.31})Structures.Pole(A+Z*L,C+Z*L,.033,.033,Steel,5);
                if(Bridge)for(int K=1;K<6;++K){
                    const V R=FMath::Lerp(A,C,K/6.);
                    Structures.Pole(R+Z*.31,R+Z*H,.015,.015,Coal,4);
                }
                if(Meter%22==0)Structures.Box(A+Z*(H-.14),F*.052,Side*.057,Z*.081,Col(0xf1ebe1));
                if(Bridge && Meter%20==10){
                    const V R=At(I,-Width)-Side*.32;
                    Structures.Pole(R,R+Z*.98,.052,.043,Col(0xf3ead6),6);
                    Structures.Pole(R+Z*.69,R+Z*.98,.055,.046,Col(0xeab331),6);
                    Structures.Pole(R+Z*.82,R+Z*.89,.057,.055,Coal,6);
                }
            }
            if(Flags&3072){
                const bool Entrance=I==0 || !(Rows[I-1].Flags&2048);
                if(Entrance)TwinBore=(Flags&1024)!=0;
                RingSection(Structures,WestRoad,Path,Row,Rows[I+1],Entrance,I+2==Rows.Num(),TwinBore);
            }
            if(((Flags&1) && I%4!=3) || ((Flags&2) && I%4==0))
                Strip(-.055,.055,-.055,.055,.012,Col(0xf4bc32,.97+.035*std::sin(I)));
            for(int K:{-1,1}){
                double D=Width*K,E=Next*K;
                if(((Flags&(K<0?4:8)) || ((Flags&16) && I%3==0)) && !(K<0 && (Flags&1024) && (Row.Index<2570 || Row.Index>=6875)))
                    Strip(D-.18*K-.05,D-.18*K+.05,E-.18*K-.05,E-.18*K+.05,.011,Col(0xe8e5d8,Tone));
                if(K<0 && (Flags&1024))continue;
                const bool Access=(Flags&(K<0?4096:8192))!=0;
                if((Flags&32) && !Access){
                    const double Run=Bridge?2.10:1.84;
                    auto Footway=[&](int J){
                        if(J<0 || J>=Rows.Num()-1)return false;
                        const int Mask=Rows[J].Flags;
                        return BikeLane(J) || ((Mask&32) && !(Mask&(K<0?4096:8192)));
                    };
                    const bool Begin=!Footway(I-1),Finish=!Footway(I+1);
                    const double A=Begin || (Flags&512)?.023:!Footway(I-2)?.082:.139;
                    const double C=Finish || ((Rows[I+1].Flags&512) && !Cycle)?.023:!Footway(I+2)?.082:.139;
                    const V B0=At(I,D),B1=At(I+1,E);
                    const V Y0=Side*K,Y1=V::CrossProduct(Z,Tangent(I+1)).GetSafeNormal()*K;
                    // Keep the sidewalk level across steep slopes. Old
                    // surfaces copied the terrain's pitch over the full width.
                    auto Pave=[&](double X0,double L0,double X1,double L1,Tint T){
                        const V P=B0+Y0*X0+Z*(A+L0),Q=B1+Y1*X0+Z*(C+L0);
                        const V R=B1+Y1*X1+Z*(C+L1),S=B0+Y0*X1+Z*(A+L1);
                        if(K>0)Verge.Quad(P,Q,R,S,T);else Verge.Quad(S,R,Q,P,T);
                    };
                    const double Slab=Tone*(.964+.056*std::sin(Station*3.733));
                    Pave(0.,-.22,0.,-.021,Col(0x8e8a83,Slab));
                    Pave(0.,-.021,.025,.008,Col(0xccc6b8,Slab));
                    Pave(.025,.008,.16,.014,Col(0xbab4a7,Slab));
                    Pave(.16,.014,Run,.044,Col(Bridge?0x9b9894:0x88898a,Tone));
                    if(!Cycle && !(Flags&512)){
                        const V T0=B0+Z*(A+.018),T1=B1+Z*(C+.018);
                        const V Mid=(T0+T1)*.5;
                        const V Fine=(T1-T0)*.004;
                        Structures.Panel(Mid+(Y0+Y1)*.044,Fine,(Y0+Y1)*(.039*K),Col(0x62625c));
                    }
                    Pave(Run,.044,Run,-1.68,Col(0x817f7b,Tone));
                    // Transition onto the gravel shoulder over the last
                    // metre. Keep openings clear for the branching street.
                    if(!Bridge && (Begin || Finish)){
                        const int J=Begin?I:I+1;
                        const V L=Begin?B0:B1,R=Begin?Y0:Y1;
                        const V Extension=Tangent(J)*(Begin?-.96:.96);
                        const V Lip=L+R*.025+Z*.031;
                        const V Apron=L+R*Run+Z*.067;
                        const V Tip=L+Extension+R*(Run*.76)-Z*.052;
                        const V Inner=L+Extension+R*.22-Z*.015;
                        if((K>0)==Begin)Verge.Quad(Inner,Lip,Apron,Tip,Col(0x928e83,Tone));
                        else Verge.Quad(Tip,Apron,Lip,Inner,Col(0x928e83,Tone));
                    }
                    // Close the visible cross-cut where a drop kerb meets a
                    // driveway. The underside used to disappear at the join.
                    auto Cap=[&](V Foot,V Outward,double Height,double Facing){
                        const V NearPt=Foot+Z*Height,FarPt=NearPt+Outward*Run+Z*.044;
                        const V Low=Foot-Z*.46,Outer=Low+Outward*Run;
                        if(Facing>0.)Verge.Quad(Low,Outer,FarPt,NearPt,Col(0x7d7a73));
                        else Verge.Quad(Outer,Low,NearPt,FarPt,Col(0x7d7a73));
                    };
                    if(Begin)Cap(B0,Y0,A,-K);
                    if(Finish)Cap(B1,Y1,C,K);
                    if(I%2==0){
                        const V Joint=B0+Y0*.17+Z*(A+.018),EndJoint=B0+Y0*Run+Z*(A+.048);
                        Structures.Panel((Joint+EndJoint)*.5,F*.009,(EndJoint-Joint)*(.5*K),Col(0x676563));
                    }
                    if(!Cycle && !(Flags&512) && (I+(K>0?5:17))%24==0){
                        const double G=D-K*.155,H=E-K*.155;
                        auto Grate=[&](double L,double R,double W,double Lift,uint32 Hue){
                            const V P=At(I,G,Lift),Q=At(I+1,H,Lift);
                            const V Left=FMath::Lerp(P,Q,L),Right=FMath::Lerp(P,Q,R),Cross=Side*W;
                            Structures.Quad(Left-Cross,Right-Cross,Right+Cross,Left+Cross,Col(Hue));
                        };
                        Grate(.31,.69,.126,.006,0x2a3035);
                        Grate(.32,.68,.112,.008,0x707374);
                        for(int J=0;J<8;++J)Grate(.334+.042*J,.36+.042*J,.094,.011,0x282d31);
                    }
                    if(Flags&512){
                        for(int J=0;J<5;++J){
                            const double D0=.24+.09*J;
                            Pave(D0,.024,D0+.033,.024,Col(0xd5b76e));
                        }
                    }
                }else Strip(FMath::Min(D,D+.48*K),FMath::Max(D,D+.48*K),FMath::Min(E,E+.48*K),FMath::Max(E,E+.48*K),0.,Col(0x857b69,Tone));
                if((Flags&2048) || (K<0 && (Flags&1024)))continue;
                // The wide grass strip folds through itself on hairpins.
                // Pull both sides back into the hillside before the bend,
                // retaining a continuous shoulder at the road edge.
                auto Reach=[&](int J){
                    for(int Dst=0;Dst<6;++Dst){
                        if((J-Dst-1>=0 && (Rows[J-Dst-1].Flags&256)) ||
                           (J+Dst<Rows.Num() && (Rows[J+Dst].Flags&256)))
                            return FMath::SmoothStep(0.,6.,double(Dst));
                    }
                    return 1.;
                };
                const double R0=Reach(I),R1=Reach(I+1);
                const double Off[]={0.,.48,2.,4.,7.,12.};
                for(int J=0;J<5;++J){
                    double Lo=Off[J],Hi=Off[J+1];
                    double L=K>0?Lo:-Hi,H=K>0?Hi:-Lo;
                    if(J==0 && (!(Flags&32) || Access))continue;
                    const bool Dark=(Flags&(K>0?128:64))!=0;
                    auto Q=[&](int S,double W,double O){
                        const double Fade=S==I?R0:R1;
                        const double Edge=K*FMath::Min(.48,std::abs(O));
                        const double Reduced=Edge+(O-Edge)*(.096+.904*Fade);
                        V R=At(S,W+Reduced);
                        R.Z-=FMath::Max(std::abs(O)-.48,0.)*(1.-Fade)*.23;
                        if(!Access && (Flags&32) && std::abs(O)<=2.)R.Z=FMath::Min(R.Z,At(S,W).Z-.014);
                        if(Access && std::abs(O)<=4.)R.Z-=.17;
                        if(std::abs(O)>7.) R.Z-=2.1;
                        return R;
                    };
                    // Ground variation is anchored to the world instead of
                    // the strip index. Shared edges keep the same colour.
                    const int Base=Verge.P.Num();
                    for(V Loc:{Q(I,D,L),Q(I+1,E,L),Q(I+1,E,H),Q(I,D,H)}){
                        const double A=.5+.23*std::sin(.71*Loc.X-.22*Loc.Y)
                                         +.17*std::cos(.19*Loc.X+.69*Loc.Y)+.10*std::sin(1.5*Loc.Y);
                        const Tint Grass=Col(Dark?0x526931:0x839744,.73+.41*A,0);
                        Verge.Vertex(Loc,Z,Grass,FVector2D(Loc.X/5.12-std::floor(Centre(I).X/5.12),
                                                          Loc.Y/5.12-std::floor(Centre(I).Y/5.12)));
                    }
                    Verge.Face(Base,Base+1,Base+2);Verge.Face(Base,Base+2,Base+3);
                }
            }
            if(Flags&512)for(double D=-Width+.48;D<Width-.25;D+=.88)
                Strip(D-.235,D+.235,D-.235,D+.235,.018,Col(0xeeeade));
        }
        WestRoad.Submit(Root,Ground);
        Roadway.Submit(Root,Ground);Verge.Submit(Root,Ground);Structures.Submit(Root,Paint);
    }
}
