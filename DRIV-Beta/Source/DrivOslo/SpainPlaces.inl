// DPL2, written by DRIV-Beta/Route/HamarSpania/places.py. Geometry uses
// the same metric projection as the rider. Building outlines are permanent
// so a street remains visible across a switchback. Smaller details stream.
namespace DrivAxarquia
{
namespace Town
{
using V = FVector;
using C = FColor;
static const V Z(0.,0.,1.);

inline uint32 U32(const uint8* P)
{
    uint32 X;
    FMemory::Memcpy(&X,P,4);
    return X;
}

inline double Number(const uint8* P)
{
    float X;
    FMemory::Memcpy(&X,P,4);
    return X;
}

inline V Point(const uint8* P)
{
    return V(Number(P),Number(P+4),Number(P+8));
}

inline bool Bounded(const V& P)
{
    return !P.ContainsNaN() && FMath::Abs(P.X)<45000. && FMath::Abs(P.Y)<45000.
        && P.Z>-200. && P.Z<1500.;
}

inline C Tone(uint32 Hex)
{
    return C(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex));
}

inline C Multiply(C A,double Scale)
{
    return C(uint8(FMath::Min(255.,A.R*Scale)),uint8(FMath::Min(255.,A.G*Scale)),
             uint8(FMath::Min(255.,A.B*Scale)));
}

struct Geometry
{
    TArray<V> P,N;
    TArray<C> Colour;
    TArray<int32> I;

    void Vertex(const V& A,const V& Normal,C Ink)
    {
        P.Add(A*100.);
        N.Add(Normal);
        Colour.Add(Ink);
    }

    void Tri(const V& A,const V& B,const V& D,C Ink,const V& Facing)
    {
        const V Normal=V::CrossProduct(B-A,D-A).GetSafeNormal();
        if (Normal.IsNearlyZero()) return;
        const bool Reverse=V::DotProduct(Normal,Facing)<0.;
        const V Face=Reverse?-Normal:Normal;
        const int32 K=P.Num();
        Vertex(A,Face,Ink);
        Vertex(B,Face,Ink);
        Vertex(D,Face,Ink);
        I.Append({K,K+(Reverse?1:2),K+(Reverse?2:1)});
    }

    void Quad(const V& A,const V& B,const V& D,const V& E,const V& Out,C Low,C High)
    {
        const V Normal=V::CrossProduct(B-A,E-A).GetSafeNormal();
        if (Normal.IsNearlyZero()) return;
        const bool Reverse=V::DotProduct(Normal,Out)<0.;
        const V Face=Reverse?-Normal:Normal;
        const int32 K=P.Num();
        Vertex(A,Face,Low);
        Vertex(B,Face,Low);
        Vertex(D,Face,High);
        Vertex(E,Face,High);
        if (Reverse) I.Append({K,K+1,K+2,K,K+2,K+3});
        else I.Append({K,K+2,K+1,K,K+3,K+2});
    }

    // R and H are half extents, not units. The explicit outward direction
    // keeps window glints and the two sides of the same street consistent.
    void Panel(V O,V R,V H,V Out,C Low,C High)
    {
        Quad(O-R-H,O+R-H,O+R+H,O-R+H,Out,Low,High);
    }

    void Box(V O,V R,V Front,V H,C Wall)
    {
        const C Dim=Multiply(Wall,.85);
        for(int32 S:{-1,1})
        {
            Panel(O+R*S,Front,H,R*S,Dim,Wall);
            Panel(O+Front*S,R,H,Front*S,Dim,Wall);
        }
        Panel(O+H,R,Front,H,Wall,Wall);
        Panel(O-H,R,Front,-H,Dim,Dim);
    }

    void Submit(UProceduralMeshComponent* Part,int32 Section,UMaterialInterface* Mat)
    {
        if (I.IsEmpty()) Part->ClearMeshSection(Section);
        else
        {
            Part->CreateMeshSection(Section,P,I,N,TArray<FVector2D>(),Colour,TArray<FProcMeshTangent>(),false);
            if(Mat) Part->SetMaterial(Section,Mat);
        }
        P.Reset();N.Reset();I.Reset();Colour.Reset();
    }
};

struct Footprint
{
    const uint8* Corners=nullptr;
    uint32 Count=0,Style=0,Floors=0;
    bool Pitched=false;
    C Plaster,Roof;
    double Bottom=0.,Ground=0.,Top=0.;

    bool Read(const uint8* P,uint32 Left)
    {
        if(Left<28u) return false;
        Count=U32(P);
        const uint32 Type=U32(P+4);
        Style=Type&255u;
        Floors=(Type>>8)&255u;
        Pitched=Count==4u && (Type&65536u)!=0;
        if(Count<3u || Count>56u || Left<Size() || Style>3u || Floors<1u || Floors>18u) return false;
        Plaster=Tone(U32(P+8));
        Roof=Tone(U32(P+12));
        Bottom=Number(P+16);
        Ground=Number(P+20);
        Top=Number(P+24);
        Corners=P+28;
        return Bottom>-200. && Bottom<Ground && Ground<Top && Top<1500.;
    }
    uint32 Size() const {return 28u+8u*Count+3u*(Count-2u);}
    V At(uint32 J,double Height) const
    {
        const uint8* Q=Corners+8u*J;
        return V(Number(Q),Number(Q+4),Height);
    }

    bool Build(Geometry& G) const
    {
        const C Shadow=Multiply(Plaster,.69);
        for(uint32 J=0;J<Count;++J)
        {
            const V A=At((Count+J-1u)%Count,Bottom),B=At(J,Bottom);
            if(!Bounded(A) || !Bounded(B)) return false;
            const V H=Z*(Top-Bottom);
            G.Quad(A,B,B+H,A+H,V::CrossProduct(B-A,Z),Shadow,Plaster);
        }
        if(Pitched)
        {
            // The short sides of a rectangular tile roof are the eaves at
            // its gables. Leave irregular footprints as triangulated terraces.
            const V A=At(0,Top),B=At(1,Top),D=At(2,Top),E=At(3,Top);
            const V AB=(B-A).GetSafeNormal(),BD=(D-B).GetSafeNormal();
            if(FMath::Abs(V::DotProduct(AB,BD))<.20 &&
                V::DotProduct(AB,(E-D).GetSafeNormal())<-.95 &&
                V::DotProduct(BD,(A-E).GetSafeNormal())<-.95)
            {
                const uint32 K=(B-A).Size()<(D-B).Size()?0u:1u;
                const V L=At(K,Top),R=At(K+1,Top),U=At(K+2,Top),W=At((K+3)%4,Top);
                const V H=Z*FMath::Min(2.2,.162*(R-L).Size());
                const V One=(L+R)*.5+H,Two=(U+W)*.5+H;
                G.Tri(L,R,One,V::DotProduct(H,Z)>1.?Plaster:Roof,V::CrossProduct(R-L,Z));
                G.Tri(U,W,Two,V::DotProduct(H,Z)>1.?Plaster:Roof,V::CrossProduct(W-U,Z));
                G.Quad(R,U,Two,One,Z,Multiply(Roof,.86),Roof);
                G.Quad(W,L,One,Two,Z,Multiply(Roof,.88),Roof);
                return true;
            }
        }
        const uint8* RoofFaces=Corners+8u*Count;
        for(uint32 J=0;J<Count-2u;++J)
        {
            const uint8* Ind=RoofFaces+3u*J;
            if (Ind[0]>=Count || Ind[1]>=Count || Ind[2]>=Count) return false;
            G.Tri(At(Ind[0],Top),At(Ind[1],Top),At(Ind[2],Top),Roof,Z);
        }
        return true;
    }
};

static void Lettering(Geometry& G,V Origin,V Out,double Width,double MaxUnit,
                      const uint8* Data,uint32 Strokes,C Ink)
{
    const V Right=V::CrossProduct(Out,Z);
    double Len=0.;
    for(uint32 K=0;K<Strokes;++K)
    {
        const uint8* S=Data+4*K;
        Len=FMath::Max(Len,double(FMath::Max(S[0],S[2])));
    }
    const double Unit=FMath::Min(MaxUnit,Width/(Len+7.));
    auto Letter=[&](uint8 X,uint8 Y){return Origin+Out*.028+Right*((X-.5*Len)*Unit)+Z*((Y-4.5)*Unit);};
    for(uint32 K=0;K<Strokes;++K)
    {
        const uint8* S=Data+4*K;
        const V A=Letter(S[0],S[1]),D=Letter(S[2],S[3]);
        const V E=(D-A).GetSafeNormal();
        const double Thickness=Unit*.77;
        G.Panel((A+D)*.5,(D-A)*.5+E*Thickness*.71,V::CrossProduct(E,Out)*Thickness,Out,Ink,Ink);
    }
}

// Narrow faces keep their original widths. Balcony bays are distributed
// between the corners instead of stamping the same shop at fixed intervals.
static void Facade(Geometry& G,const Footprint& B,const uint8* Record)
{
    const uint32 J=Record[4],Strokes=Record[5],Seed=U32(Record+8);
    const bool Entrance=Record[6]!=0,Space=Record[7]!=0;
    const double Distance=Number(Record+12);
    const V P0=B.At((J+B.Count-1u)%B.Count,0.),P1=B.At(J,0.);
    const double Width=(P1-P0).Size();
    if(Width<1.3 || Width>370.) return;
    const V Out=V::CrossProduct(P1-P0,Z).GetSafeNormal();
    const V Right=V::CrossProduct(Out,Z);
    const double Base=FMath::Min(Number(Record+16),B.Top-2.23);
    const double Height=B.Top-Base;
    const int32 Rows=FMath::Clamp(int32(B.Floors),1,FMath::Max(1,int32(Height/2.29)));
    const bool Near=Distance<36. && (G.P.Num()<150000 || Distance<16.);
    const bool Close=Distance<21. && G.P.Num()<185000,Shop=Strokes!=0;
    const double Floor=Height/Rows;
    const V Start=(P0+P1)*.5+Z*Base;
    auto Pt=[&](double X,double D,double Y){return Start+Right*X+Out*D+Z*Y;};
    auto Pane=[&](double X,double D,double Y,double W,double H,C Low,C High)
    {
        G.Panel(Pt(X,D,Y),Right*(W*.5),Z*(H*.5),Out,Low,High);
    };
    constexpr uint32 Panels[]={0x1E564E,0x426678,0x713932,0x92532E,0x455852,0x356688};
    const C Wood=Tone(Panels[Seed%UE_ARRAY_COUNT(Panels)]),Iron=Tone(0x343C40);
    const C Frame=Tone(0xF6F0DC),Dark=Tone(0x1F3138),Terra=Tone(0xB76947);
    const C Light=Multiply(B.Plaster,.89);
    const bool Factory=B.Style==1u;
    const int32 Bays=FMath::Clamp(int32(Width/(Factory?5.2:Near?3.35:4.1)),1,Near?24:16);
    const double Step=Width/Bays;
    if(Near)
    {
        Pane(0.,.024,.015,Width,.94,Multiply(B.Plaster,.52),Multiply(B.Plaster,.69));
        Pane(0.,.028,Height-.16,Width,.26,Light,B.Plaster);
        Pane(0.,.04,Height-.026,Width+.04,.092,B.Roof,B.Roof);
        G.Panel(Pt(0.,.081,Height+.022),Right*(Width*.5),Out*.09,Z,B.Roof,B.Roof);
    }
    if(B.Style==3u && Entrance && Width>4.)
    {
        // Bell opening and stepped white gable, only for mapped places of worship.
        const V A=Pt(0.,0.,Height);
        G.Tri(A-Right*Width*.45,A+Right*Width*.45,A+Z*1.8,B.Plaster,Out);
        G.Box(A+Z*2.2,Right*.97,Out*.35,Z*1.35,B.Plaster);
        Pane(0.,.37,Height+2.42,.81,1.37,Dark,Dark);
        Pane(0.,.39,Height+2.28,.44,.44,Terra,Terra);
        G.Box(A+Z*3.6,Right*1.1,Out*.46,Z*.11,Terra);
        G.Box(A+Z*4.15,Right*.045,Out*.05,Z*.57,Iron);
        G.Box(A+Z*4.32,Right*.31,Out*.044,Z*.052,Iron);
    }
    const int32 Door=int32((Seed/13u)%uint32(Bays));
    for(int32 K=0;K<Rows;++K)
    {
        const double H=Floor*K;
        if(K && Near && !Factory) Pane(0.,.018,H,Width,.115,Light,B.Plaster);
        for(int32 L=0;L<Bays;++L)
        {
            const uint32 Mix=Seed+uint32(L)*9733u+uint32(K)*577u;
            const double X=(L+.5-Bays*.5)*Step;
            const bool Entry=K==0 && (Shop || (Entrance && L==Door));
            const bool Balcony=K>0 && Near && !Factory && (L+Seed+K)%3!=0 && Step>2.3;
            const double W=FMath::Min(Entry && Shop ? 3.3 : Factory?2.68:1.49,
                                       Step*(Entry?.84:Balcony?.65:.50));
            const double Sill=Entry?-.27:Balcony?.12:Factory?Floor*.58:.81;
            const double GlassHeight=FMath::Max(.58,FMath::Min(Floor-.44-Sill,
                                        Entry?2.49:Balcony?2.08:Factory?.93:1.39));
            const double Y=H+Sill+GlassHeight*.5;
            const C Glass=Mix%6==0 ? Tone(0x658D93) : Mix%5==1 ? Tone(0x41596B) : Tone(0x527287);
            const C Opaque=Entry && !Shop ? Wood:Dark;
            if(Near) Pane(X,.036,Y,W+.17,GlassHeight+.16,Multiply(B.Plaster,.65),Frame);
            Pane(X,.052,Y,W,GlassHeight,Opaque,Entry && !Shop?Wood:Glass);
            if(!Near) continue;
            if(Close && !Entry && Mix%5==0)
                Pane(X,.069,Y+GlassHeight*.33,W,GlassHeight*.34,Light,Frame);
            if(W>1.11 && (!Entry || Shop))
                Pane(X,.074,Y,.056,GlassHeight,Light,Frame);
            if(Entry && !Shop)
            {
                Pane(X,.073,Y+.16,W*.68,GlassHeight*.56,Multiply(Wood,.77),Wood);
                Pane(X+W*.31,.085,Y,.06,.19,Terra,Frame);
            }
            else if(Close && !Entry && !Balcony && !Factory && Step>2.6 && Mix%3)
            {
                for(int32 S:{-1,1})
                    Pane(X+S*(W*.5+.24),.072,Y,.31,GlassHeight+.12,Multiply(Wood,.73),Wood);
            }
            if(!Entry && !Factory)
                Pane(X,.084,H+Sill-.04,W+.24,.105,Multiply(B.Plaster,.62),Frame);
            if(Balcony)
            {
                if(Close && Mix%5==2 && Step>2.7){
                    // A partly dropped exterior roller shutter. The shade
                    // and vent slats stay inside this bay's actual opening.
                    const double Drop=GlassHeight*(.23+.064*(Mix%6));
                    const double Ledge=H+Sill+GlassHeight-Drop;
                    Pane(X,.082,Ledge+Drop*.5,W*.96,Drop,Multiply(Frame,.73),Frame);
                    for(int32 Slat=1;Slat<6;++Slat)
                        Pane(X,.091,Ledge+Drop*Slat/6.,W*.94,.016,Multiply(Frame,.62),Multiply(Frame,.74));
                }
                const double D=Space?.77:.22;
                const double Half=FMath::Min(W*.5+.39,.45*Step);
                const V A=Pt(X,D,H);
                G.Panel(A-Out*(D*.5),Right*Half,Out*(D*.5),Z,Frame,Frame);
                Pane(X,D,H-.044,Half*2.,.147,Multiply(B.Plaster,.69),Frame);
                Pane(X,D,H+.86,Half*2.,.063,Iron,Iron);
                Pane(X,D,H+.21,Half*2.,.045,Iron,Iron);
                for(int32 U=-3;U<=3;++U)
                    Pane(X+Half*U/3.,D,H+.446,.038,.84,Iron,Iron);
                for(int32 S:{-1,1})
                    G.Panel(A+Z*.86-Out*(D*.5)+Right*(S*Half),Out*(D*.5),Z*.03,Right*S,Iron,Iron);
                if(Close && Mix%4==1)
                {
                    Pane(X,D+.044,H+.77,.69,.23,Tone(0x9D5135),Terra);
                    Pane(X,D+.06,H+.94,.79,.15,Tone(0x355C38),Tone(0x63904C));
                    for(int32 N=-1;N<=1;++N)
                        Pane(X+.26*N,D+.08,H+1.03,.13,.117,Tone(0xB62946),Tone(0xFB6380));
                }
            }
        }
    }
    if(!Shop) return;
    const V Origin=Pt(0.,.137,FMath::Min(Floor-.29,2.71));
    const double W=FMath::Min(Width*.91,9.);
    const C Ink=Tone(0xFFF3D7);
    G.Panel(Origin,Right*(W*.5),Z*.353,Out,Multiply(Wood,.8),Wood);
    Lettering(G,Origin,Out,W,.046,Record+20,Strokes,Ink);
    if(Space && Close && Width>3.8)
    {
        const V Ridge=Origin-Z*.34,Edge=Ridge+Out*1.15-Z*.32;
        for(int32 K=0;K<15;++K)
        {
            const V L=Right*(W*(K/15.-.5)),R=L+Right*(W/15.);
            const C Stripe=K%2?Ink:Wood;
            G.Quad(Ridge+L,Ridge+R,Edge+R,Edge+L,Z,Stripe,Stripe);
            G.Quad(Edge+L,Edge+R,Edge+R-Z*.14,Edge+L-Z*.14,Out,Stripe,Stripe);
        }
    }
}

static void ReferenceSign(Geometry& G,uint32 Type,const V& Anchor,const V& Along,
                           const uint8* Data,uint32 Strokes)
{
    const V R=V::CrossProduct(Z,Along);
    const C White=Tone(0xFFF9EB),Black=Tone(0x282D31);
    const C Board=Type==6u?Tone(0xBA2E35):Type==7u?Tone(0x187451):Tone(0xF6CB41);
    const C Ink=Type==8u?Black:White;
    const V O=Anchor+Z*1.86;
    G.Box(Anchor+Z*.61,Along*.055,R*.052,Z*1.35,Tone(0x989DA0));
    G.Box(O,Along*.046,R*.966,Z*.334,Ink);
    G.Panel(O-Along*.065,R*.925,Z*.297,-Along,Board,Board);
    Lettering(G,O-Along*.065,-Along,1.81,.037,Data,Strokes,Ink);
}

// A-7 over the A-7206. The two carriageways are distinct OSM bridge
// alignments. Arched tunnel routes below the road are never emitted here.
static bool Overpass(Geometry& G,V O,V T,const uint8* Ends)
{
    const V R=V::CrossProduct(Z,T);
    const double Back=Number(Ends),Ahead=Number(Ends+8);
    if(!(Back>=12. && Back<=35. && Ahead>=12. && Ahead<=35.)) return false;
    const V Mid=O+T*((Ahead-Back)*.5),Length=T*((Ahead+Back)*.5);
    const C Cement=Tone(0xC4BBA8),Soffit=Tone(0x817D76),Rust=Tone(0xAC8263);
    const C Steel=Tone(0x87959B),Kerb=Tone(0xCDCABF),Asphalt=Tone(0x494D50);
    G.Box(Mid-Z*.457,Length,R*5.89,Z*.457,Cement);
    G.Panel(Mid+Z*.006,Length,R*5.58,Z,Asphalt,Asphalt);
    for(int32 Beam=-2;Beam<=2;++Beam)
    {
        G.Box(Mid+R*(Beam*2.16)-Z*1.25,Length,R*.28,Z*.35,Soffit);
        G.Box(Mid+R*(Beam*2.16)-Z*1.58,Length,R*.51,Z*.066,Cement);
    }
    for(double X=-Back+1.5;X<Ahead-1.;X+=3.5)
        G.Panel(O+T*X+Z*.021,T*.94,R*.065,Z,Kerb,Kerb);
    for(int32 Side:{-1,1})
    {
        const V N=R*Side;
        G.Box(Mid+N*5.62+Z*.14,Length,R*.28,Z*.16,Kerb);
        G.Box(Mid+N*5.89-Z*.08,Length,R*.078,Z*.105,Rust);
        G.Box(Mid+N*5.68+Z*.61,Length,R*.092,Z*.118,Steel);
        G.Box(Mid+N*5.68+Z*.93,Length,R*.064,Z*.061,Steel);
        for(double X=-Back;X<=Ahead;X+=1.86)
            G.Box(O+T*X+N*5.63+Z*.61,T*.059,R*.057,Z*.32,Steel);
        G.Panel(Mid+N*5.12+Z*.021,Length,R*.104,Z,Kerb,Kerb);
        // A shallow blue route identifier on the concrete fascia.
        const V Sign=O+N*5.94-Z*.495;
        G.Panel(Sign,T*1.04,Z*.31,N,Kerb,Kerb);
        G.Panel(Sign+N*.019,T*1.,Z*.278,N,Tone(0x1165A0),Tone(0x156BA8));
        static constexpr uint8 Ref[]={0,0,3,9,3,9,6,0,1,4,5,4,10,4,15,4,18,9,24,9,24,9,20,0};
        Lettering(G,Sign+N*.021,N,1.97,.046,Ref,6,Kerb);
    }
    for(int32 End:{-1,1})
    {
        const V Out=T*End;
        const double D=End<0?Back:Ahead;
        const double Valley=Number(Ends+(End<0?4:12));
        if(!(Valley>-200. && Valley<1500. && FMath::Abs(Valley-O.Z)<80.)) return false;
        const V A=O+Out*D;
        G.Box(A-Z*1.76,T*.91,R*5.61,Z*.19,Soffit);
        for(int32 K:{-1,1})
        {
            const V Axis=A+R*(K*3.49);
            G.Box(Axis-Z*8.92,T*.61,R*.78,Z*7.05,Cement);
            G.Box(Axis-Z*2.22,T*.76,R*1.11,Z*.31,Kerb);
            G.Box(Axis-Z*6.92,T*.68,R*.86,Z*.16,Rust);
        }
        // Return to the sampled terrain along both approach embankments.
        const V B=A+Out*60.+Z*(Valley-O.Z-.14);
        const V W=R*5.86;
        G.Quad(A-W,A+W,B+W,B-W,Z,Asphalt,Asphalt);
        G.Quad(A-W-Z*1.78,A+W-Z*1.78,A+W,A-W,-Out,Soffit,Cement);
        const V Abut=A+Out*1.08;
        G.Quad(Abut-W-Z*20.,Abut+W-Z*20.,Abut+W-Z*1.6,Abut-W-Z*1.6,-Out,Soffit,Rust);
        for(int32 Side:{-1,1})
        {
            const V N=R*Side,F=A+N*5.86,L=B+N*5.86;
            G.Quad(F-Z*20.,L-Z*20.,L,F,N,Tone(0x79766B),Cement);
            for(double H:{.36,.66})
                G.Quad(F+Z*H,L+Z*H,L+Z*(H+.13),F+Z*(H+.13),N,Steel,Kerb);
            for(int32 K=0;K<24;++K)
                G.Box(F+(L-F)*(K/24.)+Z*.39,T*.06,R*.074,Z*.41,Steel);
        }
    }
    return true;
}

static void Equipment(Geometry& G,uint32 Type,const V& Anchor,const V& Along)
{
    const V R=V::CrossProduct(Z,Along);
    const C Zinc=Tone(0x9CA6AC),White=Tone(0xF5F1DD),Black=Tone(0x2F3331);
    const C Blue=Tone(0x136498);
    const double H=Type==4?6.5:Type==1?3.85:2.76;
    if(Type==5)
    {
        // A tapering masonry tower at an OSM lighthouse, with a glazed lantern.
        auto Ring=[&](int32 K,double Width,double Up)
        {
            const double A=K*UE_TWO_PI/16.;
            return Anchor+V(FMath::Cos(A)*Width,FMath::Sin(A)*Width,Up);
        };
        for(int32 J=0;J<16;++J)
        {
            const V Dir=Ring(J,1.,0.)-Anchor;
            auto Tier=[&](double R0,double R1,double L,double U,C Colour)
            {
                G.Quad(Ring(J,R0,L),Ring(J+1,R0,L),Ring(J+1,R1,U),Ring(J,R1,U),Dir,
                       Multiply(Colour,.83),Colour);
            };
            Tier(3.22,2.13,-5.,18.,White);
            Tier(2.13,2.73,18.,18.49,Black);
            Tier(2.73,1.67,18.49,18.62,White);
            Tier(1.67,1.67,18.62,20.73,J%2?Blue:Black);
            Tier(1.85,.12,20.73,22.,Black);
        }
        return;
    }
    G.Box(Anchor+Z*(H*.5-.51),R*.055,Along*.055,Z*(H*.5+.56),Zinc);
    const V Top=Anchor+Z*H;
    if(Type==4)
    {
        G.Box(Top-R*.74,Along*.052,R*.78,Z*.05,Zinc);
        G.Box(Top-R*1.49,Along*.23,R*.46,Z*.097,White);
    }
    else if(Type==2)
    {
        // Blue roadside transit marker with a bus pictogram.
        G.Box(Top,R*.32,Along*.047,Z*.39,Blue);
        const V O=Top-Along*.06;
        G.Panel(O,R*.269,Z*.294,-Along,White,White);
        G.Panel(O-Along*.01,R*.174,Z*.169,-Along,Blue,Blue);
        G.Panel(O-Along*.02+Z*.046,R*.145,Z*.071,-Along,White,White);
        for(int32 J:{-1,1})
            G.Panel(O+R*(J*.12)-Along*.023-Z*.156,R*.023,Z*.064,-Along,Blue,Blue);
    }
    else
    {
        G.Box(Top-Z*.38,R*.196,Along*.146,Z*.519,Black);
        const V Centre=Top-Along*.16-Z*.38;
        for(int32 J=-1;J<=1;++J)
        {
            const V Eye=Centre+Z*(J*.313);
            const C Lens=J==-1?Tone(0x29CF87):J==0?Tone(0x785332):Tone(0x763F37);
            for(int32 K=0;K<10;++K)
            {
                auto Rim=[&](int32 N){
                    const double A=N*UE_TWO_PI/10.;
                    return Eye+R*(.114*FMath::Cos(A))+Z*(.114*FMath::Sin(A));
                };
                G.Tri(Eye,Rim(K),Rim(K+1),Lens,-Along);
            }
        }
    }
}
} // namespace Town

static bool LoadPlaces(const FString& Course,TArray<uint8>& Bytes,int32 Tiles,bool Split,
                       UProceduralMeshComponent* Surface,UMaterialInterface* Paint)
{
    using namespace Town;
    if(!Surface || !Paint || Tiles<1 || Tiles>3000) return false;
    const FString Name=Course+(Split?TEXT("-places.base"):TEXT("-places.bin"));
    FString File=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData")/Name;
    if(!FPaths::FileExists(File)) File=FPaths::ProjectContentDir()/TEXT("DrivData")/Name;
    const int64 Size=IFileManager::Get().FileSize(*File);
    if(Size<20+4*Tiles || Size>110000000 || !FFileHelper::LoadFileToArray(Bytes,*File) ||
        Bytes.Num()!=Size) return false;
    const uint8* Data=Bytes.GetData();
    if(U32(Data)!=0x324c5044u || U32(Data+4)!=uint32(Tiles)) return false;
    const uint32 Count=U32(Data+8),ShellBytes=U32(Data+12);
    const uint32 Header=20u+4u*uint32(Tiles);
    if(Count>75000u || ShellBytes>uint32(Size)-Header || U32(Data+16)!=Header+ShellBytes ||
        U32(Data+16+4*Tiles)!=uint32(Size)) return false;
    for(int32 J=0;J<Tiles;++J)
    {
        const uint32 A=U32(Data+16+4*J),B=U32(Data+20+4*J);
        if(B>uint32(Size) || A>=B || B-A<12u) return false;
    }

    Geometry G;
    int32 Sector=INDEX_NONE;
    const auto SubmitBlock=[&]()
    {
        if(G.P.IsEmpty()) return;
        // Unlike the distant hill mesh, houses need to shade the rider
        // and their courtyards. Limit that cost to the visible districts.
        auto* Block=NewObject<UProceduralMeshComponent>(Surface->GetOwner());
        Block->SetupAttachment(Surface);
        Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Block->SetCanEverAffectNavigation(false);
        Block->SetCastShadow(true);
        G.Submit(Block,0,Paint);
        Block->RegisterComponent();
    };
    uint32 Pos=0,TotalCorners=0;
    for(uint32 J=0;J<Count;++J)
    {
        Footprint F;
        if(!F.Read(Data+Header+Pos,ShellBytes-Pos)) return false;
        TotalCorners+=F.Count;
        if(TotalCorners>400000u) return false;
        const int32 Region=int32(U32(Data+Header+Pos+4)>>17);
        if(Sector!=Region || G.P.Num()>125000) SubmitBlock();
        Sector=Region;
        if(!F.Build(G)) return false;
        Pos+=F.Size();
    }
    if(Pos!=ShellBytes) return false;
    SubmitBlock();
    return true;
}

static bool Places(const TArray<uint8>& Bytes,int32 TileIndex,UProceduralMeshComponent* Destination,
                   const FDrivDetailCell* Detail=nullptr)
{
    using namespace Town;
    const uint8* Base=Bytes.GetData();
    if(Bytes.Num()<20 || !Destination || uint32(TileIndex)>=U32(Base+4)) return false;
    const uint32 Header=20u+4u*U32(Base+4),ShellBytes=U32(Base+12);
    const uint8* Data=Detail?Detail->Faces.GetData():Base;
    uint32 Pos=Detail?0u:U32(Base+16+4*TileIndex);
    const uint32 Limit=Detail?uint32(Detail->Faces.Num()):U32(Base+20+4*TileIndex);
    Geometry G;
    for(int32 Pass=0;Pass<3;++Pass)
    {
        if(Limit-Pos<4u) return false;
        const uint32 Length=U32(Data+Pos);
        Pos+=4;
        if(Length>Limit-Pos || Length>10000000u) return false;
        const uint32 End=Pos+Length;
        while(Pos<End)
        {
            const uint8* Q=Data+Pos;
            if(G.P.Num()>500000) return false;
            if(Pass==0)
            {
                if(End-Pos<40u) return false;
                const V A=Point(Q+4),B=Point(Q+16),D=Point(Q+28);
                if(!Bounded(A) || !Bounded(B) || !Bounded(D)) return false;
                G.Tri(A,B,D,Tone(U32(Q)),Z);
                Pos+=40;
            }
            else if(Pass==1)
            {
                if(End-Pos<20u) return false;
                const uint32 RecordSize=20u+4u*uint32(Q[5]),Index=U32(Q);
                Footprint F;
                if(RecordSize>End-Pos || Index>=ShellBytes || !F.Read(Base+Header+Index,ShellBytes-Index) ||
                   Q[4]>=F.Count || !(Number(Q+12)>=0. && Number(Q+12)<66.) ||
                   !(Number(Q+16)>-200. && Number(Q+16)<1500.) ||
                   !Bounded(F.At(Q[4],F.Top)) || !Bounded(F.At((Q[4]+F.Count-1u)%F.Count,F.Top))) return false;
                Facade(G,F,Q);
                Pos+=RecordSize;
            }
            else
            {
                if(End-Pos<24u) return false;
                const V P=Point(Q+4),Direction(Number(Q+16),Number(Q+20),0.);
                if(!Bounded(P) || Direction.ContainsNaN() || FMath::Abs(Direction.SizeSquared()-1.)>.001)
                    return false;
                const uint32 Type=U32(Q);
                Pos+=24;
                if(Type==9u)
                {
                    if(End-Pos<16u || !Overpass(G,P,Direction,Data+Pos)) return false;
                    Pos+=16;
                }
                else if(Type>=6u)
                {
                    if(Type>8u || End-Pos<4u) return false;
                    const uint32 Size=U32(Data+Pos);
                    Pos+=4;
                    if(Size>1020u || Size%4u || Size>End-Pos) return false;
                    ReferenceSign(G,Type,P,Direction,Data+Pos,Size/4u);
                    Pos+=Size;
                }
                else Equipment(G,Type,P,Direction);
            }
        }
    }
    if(Pos!=Limit) return false;
    G.Submit(Destination,3,Destination->GetMaterial(0));
    return true;
}
} // namespace DrivAxarquia
