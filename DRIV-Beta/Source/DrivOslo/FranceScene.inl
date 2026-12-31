// Loaded by Norway47.inl after FrameAt, Terrain and Margin.
#include "FranceCore.inl"
#include "FranceTown.inl"
#include "FranceParis.inl"
#include "FranceHorizon.inl"
#include "FranceRoad.inl"
#include "FranceSites.inl"

static bool Seaward(const Terrain& T,V P,V X,V Y){
    // Read a broad horizon on both sides rather than assuming the rider's
    // right. This reverses through the headlands and on the return journey.
    double Score=0.;
    for(double W:{36.,134.,365.,860.})for(int S:{-1,1}){
        V Q=P+Y*(S*W);
        double H=T.Z(Q.X,Q.Y);
        Score+=S*(H<.5?1.2:-FMath::Clamp(H/135.,.0,.92));
    }
    if(FMath::Abs(Score)<.08)Score=Y.Y+.24*Y.X+.01*X.X;
    return Score>0.;
}
static bool CentralParis(V O){
    const V Arc((2.29503-2.33)*73340.,(48.87-48.87379)*111210.,0.);
    const V Concorde((2.32113-2.33)*73340.,(48.87-48.86563)*111210.,0.);
    return (O-Arc).SizeSquared2D()<115.*115. || (O-Concorde).SizeSquared2D()<136.*136.;
}
static void Chair(Gfx& G,V O,V X,V Y){
    C Blue=Tone(0x186cba);
    G.Box(O+Up*.42,X*.316,Y*.247,Up*.038,Blue);
    for(int J:{-1,1}){
        G.Box(O+X*(J*.278)+Up*.307,X*.026,Y*.239,Up*.028,Blue);
        for(int K:{-1,1})G.Box(O+X*(J*.277)+Y*(K*.209)+Up*.259,X*.024,Y*.025,Up*.23,Blue);
    }
    for(int J=0;J<4;++J)G.Box(O-Y*(.23+.018*J)+Up*(.546+.107*J),X*.316,Y*.035,Up*.038,Blue);
}
static void EdgeGuard(Gfx& G,V P,V Q,V Y,int I,bool Mountain){
    V X=(Q-P)*.502;
    if(Mountain){
        C Stone=Tone((I/4)%2?0x938376:0xa0927c);
        G.Box((P+Q)*.5+Up*.145,X,Y*.24,Up*.51,Stone);
        G.Box((P+Q)*.5+Up*.686,X*.987,Y*.277,Up*.069,Tone(0xc9c1ac));
        if(I%3==1)G.Box(P+Up*.674,X.GetSafeNormal()*.21,Y*.259,Up*.274,Stone);
    }else{
        G.Box(P+Up*.295,X.GetSafeNormal()*.059,Y*.073,Up*.514,Slate);
        G.Box((P+Q)*.5+Up*.69,X,Y*.068,Up*.129,Steel);
        G.Box((P+Q)*.5+Up*.72,X,Y*.079,Up*.023,ZincFR);
        if(I%4==0)Face(G,P-Y*.094+Up*.71,X.GetSafeNormal()*.109,Up*.043,-Y,Snow);
    }
}
static void StreetFR(Gfx& G,const FNetwork47& N,const TArray<V>& Road,int Start,int End,double Seconds){
    const Terrain T(N);
    const LandType RegionFR=Area(N);
    const bool Paris=RegionFR==LandType::Paris,North=RegionFR==LandType::Nord,Sea=RegionFR==LandType::Coast,Provence=RegionFR==LandType::Provence;
    const bool Alps=RegionFR==LandType::Oisans || RegionFR==LandType::Savoie;
    const auto& Options=U3::Get();
    const int Month=Season();
    const bool Race=N.FrRace,Fans=Options.Crowd>0 && Race;
    const double Dusk=N.FrNight?FMath::SmoothStep(65.,980.,Seconds):Options.Night;
    const int Last=Road.Num()-1;
    Frame A=FrameAt(N,Road,Start*2.);
    for(int I=Start;I<End;++I){
        const Frame B=FrameAt(N,Road,I*2.+2.);
        const double M=I*2.,Left=(Last-I)*2.;
        const auto& Q=N.At(M+.73);
        const auto& Z=Q.Zone;
        const int Seed=FMath::Abs(FMath::RoundToInt(A.P.X*116.38+A.P.Y*58.48+A.P.Z*3.74))%85113;
        bool Lit=Dusk>.27+.61*((Seed%14)/14.);
        bool Pave=Q.Rock>0,Plaza=Paris && CentralParis(A.P),Avenue=Z==TEXT("champs"),Monument=Z==TEXT("montmartre");
        bool Balcony=Z==TEXT("cliff") || Z==TEXT("ridge"),Harbour=Z==TEXT("port"),Beach=Z==TEXT("coast"),River=Z==TEXT("seine");
        bool Port=Harbour||Beach||River;
        bool Town=(Paris && Z!=TEXT("park")) || Port || Z==TEXT("town") || Z==TEXT("medtown") || Z==TEXT("village") || Z==TEXT("ski") || Z==TEXT("stadium");
        bool Forest=Z==TEXT("forest"),Fields=Z==TEXT("field") || Z==TEXT("farm"),Lavender=Z==TEXT("lavender"),Vines=Z==TEXT("vineyard");
        bool Scree=Z==TEXT("moon") || Z==TEXT("stone") || Z==TEXT("snow") || (Provence && A.P.Z>1540.) || (Alps && A.P.Z>2080.);
        bool Snowdrift=(Alps && (Z==TEXT("snow") || A.P.Z>2370.)) || (Month==2 && A.P.Z>1360.);
        if(Z==TEXT("track")){
            if(!RepeatedTrack(N,Road,I))StadiumEdge(G,A,B,I,Left,Fans,Camber(N,Road,I),Camber(N,Road,I+1));
            A=B;continue;
        }
        // The incoming city road joins an existing concrete oval.
        // No curb, building, or fence is allowed to bisect the last lap.
        if(North && Z==TEXT("stadium") && Left<835. && N.At(Last*2.).Zone==TEXT("track")){
            G.Quad(A.P-A.Y*A.W-Up*.08,B.P-B.Y*B.W-Up*.08,B.P+B.Y*B.W-Up*.08,A.P+A.Y*A.W-Up*.08,
                Up,Tone(0x898583),Tone(0x9b968e));
            A=B;continue;
        }
        bool TunnelNow=Z==TEXT("tunnel"),Orange=false,SiteLeft=false,SiteRight=false,Finish=Left<126.;
        bool ForestEntrance=false;
        for(const auto& Site0:N.Places){
            double D=FMath::Abs(Site0.S-M);
            if(D>123.)continue;
            if(Site0.Kind==TEXT("finish") && D<92.)Finish=true;
            if(Site0.Kind==TEXT("crowd") && D<81.)Orange=true;
            if(Site0.Kind==TEXT("hairpin") && D<75. && Site0.Name.EndsWith(TEXT(" 7")))Orange=true;
            if(Site0.Kind==TEXT("tunnel") && (Sea || RegionFR==LandType::Oisans) && D<19.)TunnelNow=true;
            if(Site0.Kind==TEXT("railbridge") && D<48.)ForestEntrance=true;
            if(D<(Site0.Kind==TEXT("louvre") || Site0.Kind==TEXT("opera")?66.:18.)){
                if(Site0.Side<0.)SiteLeft=true;else SiteRight=true;
            }
        }
        if(TunnelNow)Tunnel(G,A,B,I);
        bool Park=Z==TEXT("park");
        int WaterSide=0;
        if(Sea && (Port || Balcony || Z==TEXT("medtown")))WaterSide=Seaward(T,A.P,A.X,A.Y)?1:-1;
        if(River)WaterSide=A.Y.Y>0.?1:-1;
        auto Stripe=[&](double DA,double DB,double Radius,C Tint){
            V U=A.P+A.Y*DA+Up*.013,W=B.P+B.Y*DB+Up*.013;
            G.Quad(U-A.Y*Radius,U+A.Y*Radius,W+B.Y*Radius,W-B.Y*Radius,Up,Tint,Tint);
        };
        if(!Pave && !Q.Gravel && !Plaza && !Monument && A.W>2.83 && I%6<2)Stripe(0.,0.,.053,Snow);
        if(Avenue && A.W>4.88 && I%9<3)for(int K:{-1,1})Stripe(A.W*K*.54,B.W*K*.54,.047,Snow);
        for(int S:{-1,1}){
            int Key=Seed+(S>0?149:22);
            bool SiteGap=S>0?SiteRight:SiteLeft;
            bool Shore=(WaterSide==S && Port) || (River && Q.Edge==TEXT("iena"));
            V X=A.X,Y=A.Y*S,Y1=B.Y*S;
            V P=A.P+Y*A.W,E=B.P+Y1*B.W;
            if(!Pave && !Q.Gravel && !Plaza)Stripe(S*(A.W-.16),S*(B.W-.16),.054,Snow);
            // Clip each half bench to the closer side of a hairpin.
            double Clear=Margin(Road,I,A.P,Y,A.W),ClearNext=Margin(Road,I+1,B.P,Y1,B.W);
            double Walk=Town?(Monument?1.84:Avenue?5.53:3.6):Pave?.46:.89;
            const double Lip=Town?.114:-.027;
            double W=FMath::Min(Clear,Walk),W1=FMath::Min(ClearNext,Walk);
            V A0=P+Up*Lip,B0=E+Up*Lip,A1=A0+Y*W,B1=B0+Y1*W1;
            C Kerb=Town?Tone(0xb7aea1):Scree?Tone(0xb4ad9f):Pave?Tone(0x88745c):Tone(0x9d8e77);
            G.Quad(A0-Up*.46,B0-Up*.46,B0,A0,-Y,Slate,Kerb);
            G.Quad(A0,B0,B1,A1,Up,Kerb,Multiply(Kerb,1.028));
            if(Town){
                G.Quad(A0+Up*.007,B0+Up*.007,B0+Up*.007+Y1*.24,A0+Up*.007+Y*.24,Up,Sand,Sand);
                G.Quad(A0,A1,A1+X*.023,A0+X*.023,Up,Slate,Slate);
            }
            const double Reach=Town?34.:58.;
            double D0=FMath::Min(Clear,Reach),D1=FMath::Min(ClearNext,Reach);
            V Outer=P+Y*D0,Next=E+Y1*D1;
            auto Bank=[&](V& Pt,double H,double Dist){
                double Level=T.Z(Pt.X,Pt.Y);
                if(Shore && RegionFR==LandType::Coast && H<21.)Level=FMath::Min(Level,.01);
                if(River && Shore)Level=26.45;
                if(Paris && !Shore)Level=FMath::Clamp(Level,H-2.1,H+1.91);
                else if(Town && !Shore)Level=FMath::Max(Level,H-3.24);
                Pt.Z=FMath::Clamp(Level,H-Dist*1.14,H+Dist*.97);
            };
            Bank(Outer,P.Z,D0);Bank(Next,E.Z,D1);
            C GrassTone=Tone(Month==1?0xa99051:Month==2?0x9a9e81:Month==3?0x83a84d:0x839d4a);
            C Ground=Town?Tone(0xb6ae9b):Forest?Tone(0x486337):Scree?(Snowdrift?Tone(0xc7c5b5):Provence?Tone(0xd0c4aa):Tone(0x898279)):GrassTone;
            if(Shore && Beach)Ground=Tone(0xd8be95);
            if(Shore && River){
                Ground=Tone(0x93826c);
                V EndQuay=A1,NextQuay=B1;
                EndQuay.Z=NextQuay.Z=26.2;
                G.Quad(A1,B1,NextQuay,EndQuay,Y,Tone(0xb8ad9f),Slate);
                V SeaA=EndQuay+Up*.88,SeaB=NextQuay+Up*.88;
                G.Quad(SeaA,SeaB,SeaB+Y1*D1,SeaA+Y*D0,Up,Tone(0x385d72),Tone(0x608599));
                if(I%3==0)Face(G,SeaA+Y*(1.9+Seed%17)+Up*.052,X*(.94+Seed%4),Y*.065,Up,Tone(0x98bac2));
            }
            if(TunnelNow)Ground=Slate;
            if(!(Shore && River))G.Quad(A1,B1,Next,Outer,Up,Ground,Multiply(Ground,.877));
            V A2=Outer,B2=Next;
            A2.Z=FMath::Min(Outer.Z-.05,T.Z(Outer.X,Outer.Y)-3.6);
            B2.Z=FMath::Min(Next.Z-.05,T.Z(Next.X,Next.Y)-3.6);
            G.Quad(Outer,Next,B2,A2,Y,Ground,Slate);
            if(!Shore || !River)G.Quad(A1,B1,B1-Up*12.,A1-Up*12.,Y,Tone(0x95897e),Slate);
            if(TunnelNow)continue;
            bool Open=Clear>11.2 && ClearNext>9.9;
            if(Alps && Z==TEXT("village") && I%44<9)Open=false;
            const bool Crowd=Fans && (Finish || Orange || (North && Pave && (I%79<14 || ForestEntrance)) ||
                (Paris && (I%64<13 || Monument || Avenue)) || (Alps && A.P.Z>900. && I%263<14));
            if(Race && (Finish || Orange || (Paris && (Avenue || I%52<39 || Monument)) || (Pave && North && I%79<14)))
                Rail(G,P+Y*.28,E+Y1*.28,-Y,I+(S+1)*7,Orange);
            if(Crowd && Clear>2.11 && (Finish || Orange || (I+S)%2==0 || Seed%4==1)){
                V FanPos=P+Y*1.015+Up*Lip;
                Fan(G,FanPos,-Y,Key,false);
                if(Orange){
                    G.Box(FanPos+Up*1.118-Y*.03,X*.185,Y*.183,Up*.247,Tone(0xff6417));
                    Face(G,FanPos+Up*1.171-Y*.221,X*.151,Up*.029,-Y,Snow);
                }
                if(Options.Crowd>=2 && (Finish || Orange) && Clear>3.)Fan(G,FanPos+Y*.69+X*.64,-Y,Key+1,true);
                if(I%8==2)Drape(G,FanPos+Y*.45,X,.88,Orange?2:0);
            }
            if(Shore && Clear>3.8){
                EdgeGuard(G,A1,B1,Y,I,River || Harbour);
                if(Beach && I%11<3)Chair(G,P+Y*2.18+Up*.115,X,Y);
            }else if(!Town && !Crowd && Clear>1.3 && (Outer.Z<A.P.Z-4. || Balcony || (Alps && A.P.Z>900.)))
                EdgeGuard(G,P+Y*.38,E+Y1*.38,Y,I,Balcony || (Alps && A.P.Z>1735.));
            const bool AlpinePasture=Alps && !Town && !Forest && !Scree && !Balcony;
            if(AlpinePasture && Clear>6.5 && I%98<61){
                V Fence=P+Y*4.86,Far=E+Y1*4.86;
                Fence.Z=FMath::Lerp(A1.Z,Outer.Z,FMath::Clamp((4.86-W)/FMath::Max(.2,D0-W),0.,1.));
                Far.Z=FMath::Lerp(B1.Z,Next.Z,FMath::Clamp((4.86-W1)/FMath::Max(.2,D1-W1),0.,1.));
                G.Box(Fence+Up*.412,X*.057,Y*.071,Up*.683,Oak);
                for(double H0:{.44,.89})Beam(G,Fence+Up*H0,Far+Up*H0,.021,Steel);
            }
            if(Snowdrift && Clear>5.6 && std::sin(P.X*.031+P.Y*.012)>.01)
                SnowCut(G,P,E,Y,Y1);
            if(Paris && Z==TEXT("montmartre") && S<0 && (A.P-V(955.61,-1857.21,0.)).SizeSquared2D()<132.*132.)SiteGap=true;
            const bool StadiumGate=North && Z==TEXT("stadium") && Left<892.;
            if(!SiteGap && Town && !Shore && !Plaza && !StadiumGate && I%7==0 && Open){
                V Plot=P+Y*(W+.94)+Up*.092;
                if(DrivFlanders::Art::ClearPlot(Road,M,Plot+Y*4.3,Y,X,4.45,6.88,A.W+.57))
                    Pavillon(G,Plot,-Y,RegionFR,Key,6.79,Lit,Monument || Z==TEXT("village"),Paris||Sea||Key%4==0);
            }
            if(!SiteGap && !Town && !Scree && !Forest && !Park && !Balcony && I%64==3 && Clear>25. && FMath::Abs(Outer.Z-P.Z)<11.
               && DrivFlanders::Art::ClearPlot(Road,M,P+Y*18.3,Y,X,4.6,5.5,A.W+.81))
                Pavillon(G,P+Y*14.-Up*.37,-Y,RegionFR,Key,5.4,Lit,true,false);
            if(Town && !Monument && !SiteGap && Clear>2.2 && I%15==5)
                Lamp(G,P+Y*(Crowd?2.03:1.18)+Up*Lip,-Y,Lit,Paris);
            if(Fields || Lavender || Vines)Cultures(G,P,E,Y,Y1,FMath::Min(Clear,ClearNext),I,Lavender,Fields,Month==0);
            if(!Options.Plants || Clear<2.22 || SiteGap || Plaza)continue;
            auto GroundAt=[&](double D){
                V O=P+Y*D;
                O.Z=FMath::Lerp(A1.Z,Outer.Z,FMath::Clamp((D-W)/FMath::Max(.2,D0-W),0.,1.));
                return O;
            };
            if(Paris && Park && Clear>8.4){
                // Clipped box hedges and flower borders around the Tuileries.
                V L=GroundAt(5.81);
                V Hx=(E-P)*.507;
                G.Box(L+Up*.22,Hx,Y*.614,Up*.57,Tone((I/15)%2?0x49692b:0x4a6934));
                if(I%19<12){
                    V J0=GroundAt(4.41);
                    G.Box(J0,Hx,Y*.472,Up*.163,Tone(0x41622f));
                    for(int J=-3;J<=3;++J){
                        V Flower=J0+X*(J*.298)+Y*(.11*(J%3))+Up*(.31+.062*(J%2));
                        Shaft(G,Flower-Up*.18,Flower,.122,.178,J%3?Red:CreamFR,5,true);
                    }
                }
                if(Clear>21. && I%5==0)PlaneTree(G,GroundAt(15.2),Key+9,10.68+.65*(Key%5),Month==1);
            }
            if(Sea && (Beach || Harbour || Z==TEXT("medtown")) && I%9==4 && Clear>3.5)
                Palm(G,P+Y*2.69+Up*Lip,Key,5.17+.81*(Key%5));
            else if(Paris && !Monument && !River && I%(Park?4:Avenue?6:11)==2 && Clear>4.1)
                PlaneTree(G,GroundAt(Avenue?3.5:2.76),Key,8.7+.55*(Key%7),Month==1);
            else if(!Town && !Scree && !Snowdrift && Clear>5. && (Forest || Park || Key%17==2)){
                int Layers=Forest && Options.Plants>1?3:1;
                for(int J=0;J<Layers;++J){
                    if(Forest && ((I+J*2)%(North?3:4))!=0)continue;
                    double D=2.88+J*6.43+.31*(Key%6);
                    if(D+1.>Clear)continue;
                    V Tree=GroundAt(D);
                    if(Sea && Tree.Z<.9)continue;
                    double H=(Forest?11.5:6.75)+.87*((Key+J)%8);
                    if((Alps||Provence) && (A.P.Z>750. || Key%3)){
                        if(!J || Key%4==1)Fir(G,Tree,H,Key+J);
                        else Fjord47::Tree(G,Tree,H,Key+J);
                    }
                    else PlaneTree(G,Tree,Key+J,H,Month==1,!Forest && North);
                }
            }
            if(!Town && !Scree && !Snowdrift && Key%3)Grass(G,GroundAt(W+.17),X,Y,Key,GrassTone);
            if((Forest || (Alps && A.P.Z<1890. && !Town && !Balcony)) && Clear>6.4 && Key%4!=0){
                V O=GroundAt(W+1.64+.27*(Key%8));
                double D=.38+.13*(Key%8);
                Crown(G,O+Up*(D*.28),D,D*.79,Tone(Key%4==2?0x527639:0x3c603a),Key);
                Grass(G,GroundAt(W+.64),X,Y,Key+23,GrassTone);
            }
            if(Scree || Balcony){
                for(int J=0;J<(Options.Plants>1?3:1);++J){
                    int Shape=Key+J*113;
                    const double Noise=std::sin(P.X*.087+P.Y*.092+J*3.2);
                    if(J && Noise<-.39)continue;
                    double D=W+.82+.124*(Shape%14)+J*(2.78+Noise*1.2);
                    if(D+1.15>Clear)continue;
                    V O=GroundAt(D)+X*(.68*std::sin(Shape*.783));
                    if(Sea && O.Z<.6)continue;
                    double Width=(.16+.056*(Shape%8))*(1.+J*1.13)*(.86+.37*Noise);
                    if(Balcony && Outer.Z>P.Z+6.)Width*=1.64;
                    C RockTone=Provence?Tone(0xd6c9ad):Sea?Tone(0xbc9378):Tone(0x9e9588);
                    Granite(G,O,Shape,Width,Multiply(RockTone,.87+.035*(Shape%8)));
                    if(!J && (Shape%3))Granite(G,O+X*.39-Y*.24,Shape+23,Width*.48,RockTone);
                }
            }
        }
        A=B;
    }
    bool PortalPlaced=false;
    if(Paris && Race)for(int J=0;J<N.Times.Num();++J){
        const auto& L=N.Times[J];
        if(!L.Key.StartsWith(TEXT("lap-")) || L.B<Start*2. || L.B>=End*2. || L.B>=Last*2.-4.)continue;
        const auto F=FrameAt(N,Road,L.B);
        int Remaining=0;
        for(int K=J+1;K<N.Times.Num();++K)if(N.Times[K].Key.StartsWith(TEXT("lap-montmartre")))++Remaining;
        Archway(G,F,TEXT("PARIS"),true);
        if(Remaining)Panneau(G,FrameAt(N,Road,FMath::Max(0.,L.B-65.)),1,TEXT("MONTMARTRE"),FString::Printf(TEXT("%d X"),Remaining),true);
    }
    for(const auto& M:N.Places){
        if(M.S<Start*2. || (M.S>=End*2. && End!=Last))continue;
        Frame F=FrameAt(N,Road,M.S);
        Site(G,F,M,RegionFR,Dusk>.39);
        if(M.Kind==TEXT("finish") && Paris && Race){
            Archway(G,F,TEXT("PARIS"),true);
            if(M.S>=Last*2.-8.)PortalPlaced=true;
        }
    }
    for(const auto& Q:N.Roads){
        if(!North || !Q.Rock || Q.A-72.<Start*2. || Q.A-72.>=End*2.)continue;
        Panneau(G,FrameAt(N,Road,Q.A-72.),1,Q.Street,FString::Printf(TEXT("PAVE  %d/5"),Q.Rock),true);
    }
    for(int D:{1000,500,300,200,100}){
        double S=Last*2.-D;
        if(S>=Start*2. && S<End*2. && Race && N.At(S).Zone!=TEXT("track"))
            Panneau(G,FrameAt(N,Road,S),1,FString::Printf(TEXT("%d M"),D),TEXT("BROSTEIN"),true);
    }
    if(Start==0 && Paris && Race && N.At(0.).Zone==TEXT("champs")){
        Frame F=FrameAt(N,Road,0.);
        Archway(G,F,TEXT("PARIS"),true);
        G.Panel(F.P-F.X*16.-Up*.031,F.X*16.04,F.Y*F.W,Up,Tone(0x56595d),Slate);
    }
    if(End==Last){
        Frame F=FrameAt(N,Road,Last*2.);
        if(!PortalPlaced)Archway(G,F,Paris?TEXT("PARIS"):North?TEXT("ROUBAIX"):Sea?TEXT("COTE D'AZUR"):
            Provence?TEXT("VENTOUX"):RegionFR==LandType::Oisans?TEXT("OISANS"):TEXT("SAVOIE"),true);
        if(N.At(Last*2.).Zone!=TEXT("track")){
            if(Paris && N.At(Last*2.).Zone==TEXT("champs")){
                // Continue the perspective of the Champs beyond the time mat.
                V Dir=F.X+Up*.0148;
                G.Panel(F.P+Dir*104.-Up*.039,Dir*104.02,F.Y*F.W,Up,Tone(0x676461),Slate);
                for(int S:{-1,1}){
                    V Across=F.Y*S,Base=F.P+Across*F.W;
                    G.Box(Base+Dir*104.+Across*7.-Up*2.44,Dir*104.,Across*7.,Up*2.55,Tone(0xbeb4a4));
                    for(int J=0;J<14;++J){
                        V Foot=Base+Dir*(J*14.+7.);
                        Pavillon(G,Foot+Across*6.49,-Across,RegionFR,39+J+S,6.79,Dusk>.42,false,true);
                        if(Options.Plants)PlaneTree(G,Foot+Across*3.51,129+J+S,10.1+.48*(J%4),Month==1);
                        if(J%2)Lamp(G,Foot+Across*1.7,-Across,Dusk>.34,true);
                    }
                    if(Race)for(int J=0;J<48;++J){
                        V A0=Base+Across*.28+Dir*(J*2.);
                        Rail(G,A0,A0+Dir*2.,-Across,J+9,false);
                        if(Fans && J%2)Fan(G,A0+Across*.93,-Across,J+217,false);
                    }
                }
                return;
            }
            // Keep a visible paved run-off after the precise timing line.
            G.Panel(F.P+F.X*11.4-Up*.019,F.X*11.43,F.Y*F.W,Up,Tone(0x56595d),Slate);
            for(int S:{-1,1})G.Box(F.P+F.X*11.4+F.Y*(S*(F.W+.71))-Up*.448,F.X*11.44,F.Y*.714,Up*.395,Slate);
        }
    }
}
static void WeatherFR(Gfx& G,const FNetwork47& N,const TArray<V>& Road,double Station,double Time,double Speed){
    if(U3::Get().Wet<.18 || !N.At(Station).Rock || Speed<1.4)return;
    Frame F=FrameAt(N,Road,Station);
    V Wheel=F.P+F.Y*(FMath::Min(1.52,.42*F.W))-F.X*.53;
    for(int I=0;I<31;++I){
        double T=std::fmod(I*.691+Time*2.96,1.);
        V D=-F.X*(.56+.23*(I%7))+F.Y*std::sin(I*3.712)*.68;
        V P=Wheel+(D*T+Up*(T*(1.-T)*(.61+.23*(I%7))))*FMath::Clamp(Speed/8.,.4,1.25);
        Face(G,P,F.Y*.014,Up*.024,F.X,I%2?Tone(0x795836):Tone(0xa7967c));
    }
}
} // France48

