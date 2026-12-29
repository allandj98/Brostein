// Included within ValleyArt. OSM site geometry, sampled in the same metre
// frame and on the same terrain triangles as the Enebakk road.
namespace MarikollenArt
{
#include "EnebakkParkData.inl"
static const Tint Chalk=Col(0xfafae8),Steel=Col(0x818f95),Coal=Col(0x263844),Brick=Col(0xa73e32);
static void Rod(Batch& G,V A,V B,double R,Tint Ink)
{
    G.Pole(A,B,R,R,Ink,5);
}
static void Goal(Batch& G,V C,V X,V Y)
{
    auto Net=[&](double W,double H){
        return C+Y*W+Z*H+X*(1.97-.38*H);
    };
    for(double Sign:{-1.,1.}){
        const V Post=C+Y*(Sign*3.66);
        Rod(G,Post,Post+Z*2.44,.093,Chalk);
        Rod(G,Post,Net(Sign*3.66,0.),.057,Steel);
        Rod(G,Post+Z*2.44,Net(Sign*3.66,2.44),.057,Chalk);
        Rod(G,Net(Sign*3.66,0.),Net(Sign*3.66,2.44),.047,Steel);
    }
    Rod(G,C+Z*2.44-Y*3.66,C+Z*2.44+Y*3.66,.094,Chalk);
    for(int I=-9;I<=9;I++){
        const double W=I*3.66/9.;
        Rod(G,Net(W,0.),Net(W,2.44),.018,Chalk);
        Rod(G,Net(W,2.44),C+Y*W+Z*2.44,.018,Chalk);
    }
    for(int I=0;I<=6;I++){
        const double H=I*2.44/6.;
        Rod(G,Net(-3.66,H),Net(3.66,H),.018,Chalk);
        for(double Sign:{-1.,1.})Rod(G,Net(3.66*Sign,H),C+Y*(3.66*Sign)+Z*H,.018,Chalk);
    }
}
static void Floodlight(Batch& G,V Base,V X,V Y)
{
    const V Head=Base+Z*18.5;
    G.Pole(Base-Z*3.,Head,.24,.112,Steel,8);
    G.Pole(Base-Z*2.6,Base+Z*.86,.42,.37,Col(0x84827b));
    G.Box(Head,X*.18,Y*1.96,Z*.092,Coal);
    const V U=X*.88-Z*.475,H=Z*.88+X*.475;
    for(int I=-2;I<=2;I++){
        const V Lamp=Head+Y*(I*.79)+Z*.43;
        G.Box(Lamp,U*.285,Y*.362,H*.346,Coal);
        G.Panel(Lamp+U*.30,Y*.314,H*.274,Col(0xf8edce));
    }
}
static void Stand(Batch& G,V Centre,V X,V Y)
{
    const V Rear=Centre-Y*6.8;
    const Tint Seat=Col(0x225980);
    for(int I=0;I<8;I++){
        const V Row=Centre-Y*(.8*I)+Z*(.43*I);
        G.Box(Row-Z*2.7,X*22.,Y*.408,Z*2.7,Col(0x969892));
        for(int J=-2;J<=2;J++){
            const V Seats=Row+X*(J*8.76)+Z*.21;
            const Tint Colour=I==3 || I==4 ? Chalk:Seat;
            G.Box(Seats,X*3.55,Y*.23,Z*.077,Colour);
            G.Box(Seats-Y*.204+Z*.147,X*3.55,Y*.042,Z*.166,Colour);
        }
    }
    G.Box(Rear+Z*2.,X*22.2,Y*.14,Z*4.,Coal);
    const V Span=Y*4.56+Z*.52;
    G.Box(Rear+Y*3.71+Z*6.58,X*23.2,Span,Z*.136,Steel);
    G.Box(Rear+Y*8.32+Z*7.,X*23.2,Y*.084,Z*.345,Brick);
    for(int J=-3;J<=3;J++){
        const V Mast=Rear+Y*.4+X*(J*7.24);
        Rod(G,Mast-Z*3.,Mast+Z*6.,.148,Chalk);
        Rod(G,Mast+Z*4.,Mast+Y*5.8+Z*6.76,.103,Chalk);
        Rod(G,Mast+Z*6.,Mast+Y*7.8+Z*6.91,.118,Coal);
    }
    OsloStoreArt::Line(G,Rear+Y*8.43+Z*7.,Y,TEXT("MARIKOLLEN"),11.,.615,Chalk,true);
}
static void Pitch(Batch& G,int Index)
{
    const auto& S=Fields[Index];
    const V X=Dir(S.Heading),Y=V::CrossProduct(Z,X),C=S.Centre;
    const double L=S.Length*.5,W=S.Width*.5;
    const Tint Earth=Col(0x646d58);
    G.Box(C-Z*1.675,X*(L+3.),Y*(W+2.4),Z*1.64,Earth);
    const V Grass=C-Z*.012;
    for(int I=0;I<16;I++){
        const auto Green=Index==2?0x548538:Index==1?0x378352:0x368647;
        G.Panel(Grass+X*((I-7.5)*(L+2.9)/8.),X*((L+2.9)/16.),Y*(W+2.3),Col(Green,(I%2)?.94:1.067));
    }
    auto Paint=[&](V A,V B){
        const V R=V::CrossProduct(Z,B-A).GetSafeNormal();
        G.Panel((A+B)*.5+Z*.039,(B-A)*.5,R*.108,Chalk);
    };
    Paint(C-W*Y,C+W*Y);
    G.Panel(C+Z*.04,X*.24,Y*.24,Chalk);
    for(int I=0;I<48;I++){
        auto Point=[&](int K){return C+Dir(S.Heading+K*UE_TWO_PI/48.)*9.15;};
        Paint(Point(I),Point(I+1));
    }
    for(double End:{-1.,1.}){
        const V Front=C+X*(End*L),Out=X*End;
        Goal(G,Front,Out,Y);
        Paint(Front-Y*W,Front+Y*W);
        Paint(C+End*Y*W-X*L,C+End*Y*W+X*L);
        for(double Size:{5.5,16.5}){
            if(Index==4 && Size>10.)continue;
            const V Delta=Y*(Size+3.66),Inner=Front-Out*Size;
            Paint(Inner-Delta,Inner+Delta);
            Paint(Front-Delta,Inner-Delta);Paint(Front+Delta,Inner+Delta);
        }
        G.Panel(Front-Out*11.+Z*.04,X*.22,Y*.22,Chalk);
        for(double Side:{-1.,1.}){
            const V Corner=Front+Y*(Side*W);
            Rod(G,Corner,Corner+Z*1.62,.033,Chalk);
            const V Flag=Corner+Z*1.63;
            G.Tri(Flag,Flag+X*.71-Z*.24,Flag-Z*.47,Col(0xffc538));
            G.Tri(Flag,Flag-Z*.47,Flag+X*.71-Z*.24,Col(0xffc538));
            if(Index<2){
                const V Base=C+Out*(L-7.1)+Y*(Side*(W+3.46));
                Floodlight(G,Base,-Side*Y,Side*X);
            }
        }
    }
    if(Index==0)Stand(G,C-Y*(W+3.8),X,Y);
}
static void Hall(Batch& G)
{
    const auto& S=Fields[3];
    const V X=Dir(S.Heading),Y=V::CrossProduct(Z,X),C=S.Centre;
    const Tint Glass=Col(0x345260),Timber=Col(0xb88852),Roof=Col(0x50616a);
    // The mapped hall has two stepped ends, including a shallower annex.
    const V Main=C-X*3.66+Y*4.33,Annex=C+X*3.21-Y*13.62;
    G.Box(Main+Z*3.94,X*22.39,Y*13.62,Z*7.2,Col(0x934539));
    G.Box(Annex+Z*1.93,X*22.84,Y*4.33,Z*5.03,Timber);
    G.Box(Main+Z*11.18,X*22.97,Y*14.16,Z*.29,Roof);
    G.Box(Annex+Z*7.05,X*23.18,Y*4.86,Z*.21,Coal);
    for(int I=-3;I<=3;I++){
        const V Seam=Main+X*(I*6.4)+Z*11.53;
        G.Box(Seam,X*.055,Y*14.08,Z*.097,Steel);
        if(!(I%2))G.Box(Seam+Y*4.5+Z*.31,X*1.46,Y*.85,Z*.42,Steel);
    }
    for(double Sign:{-1.,1.}){
        const V Outer=Annex+Sign*Y*4.36;
        for(int I=-7;I<=7;I++){
            const V Window=Outer+X*(I*2.94);
            G.Box(Window+Z*3.67,X*1.29,Y*.122,Z*1.74,Coal);
            G.Box(Window+Z*3.67,X*1.185,Y*.144,Z*1.63,I%3?Glass:Col(0x77949a));
            G.Box(Window+Z*3.28,X*1.21,Y*.164,Z*.066,Steel);
        }
        G.Box(Main+Sign*Y*13.66+Z*9.1,X*21.8,Y*.08,Z*1.26,Glass);
        for(int I=-11;I<=11;I++){
            G.Box(Main+Sign*Y*13.75+Z*9.1+X*(I*1.94),X*.079,Y*.055,Z*1.32,Steel);
        }
    }
    const V Door=Main+X*22.46;
    G.Box(Door+Z*4.24,X*.09,Y*12.97,Z*2.91,Glass);
    for(int I=-8;I<=8;I++){
        const V Mullion=Door+Y*(I*1.52);
        G.Box(Mullion+X*.15+Z*3.8,X*.118,Y*.086,Z*3.69,Timber);
    }
    for(int I=0;I<4;I++)G.Box(Door+X*.24+Z*(I*1.84+1.53),X*.105,Y*12.9,Z*.064,Steel);
    G.Box(Door+X*2.+Z*4.06,X*2.53,Y*7.76,Z*.165,Coal);
    G.Box(Door+X*3.72-Z*1.49,X*3.78,Y*8.91,Z*1.69,Col(0x97988e));
    for(double Sign:{-1.,1.})Rod(G,Door+X*4.+Y*(Sign*7.26),Door+X*4.+Y*(Sign*7.26)+Z*4.,.112,Steel);
    G.Box(Door+Z*9.12,X*.18,Y*12.65,Z*1.33,Coal);
    OsloStoreArt::Line(G,Door+X*.22+Z*9.12,X,TEXT("MARIKOLLHALLEN"),22.3,2.07,Chalk,true);
    OsloStoreArt::Line(G,Annex-Y*4.49+Z*5.99,-Y,TEXT("MARIKOLLHALLEN"),21.,1.24,Coal,true);
}
static void Lift(Batch& G)
{
    // A drag lift on the actual 465 m alignment, with two runs of cable.
    // The summer grass lies directly on the triangles in the scene file.
    constexpr uint32 Shades[]={0x80964d,0xb5ac69,0x93a651,0x829e50};
    for(const auto& T:Meadow){
        const V D=Z*.165;
        G.Tri(T.A+D,T.B+D,T.C+D,Col(Shades[T.Strip],.98+.024*std::sin(.1*T.C.X)));
    }
    const V X=(Towers[10]-Towers[0]).GetSafeNormal2D(),Y=V::CrossProduct(Z,X);
    const Tint Paint=Col(0xd75d31),Wire=Col(0x293336);
    for(int I=0;I<=10;I++){
        const V Base=Towers[I],Head=Base+Z*8.4;
        G.Pole(Base-Z*.5,Base+Z*1.,.69,.59,Steel);
        G.Pole(Base+Z*.65,Head,.434,.245,Coal,8);
        G.Pole(Base+Z*.55,Base+Z*3.,.54,.49,Paint,8);
        G.Box(Head,X*.24,Y*2.81,Z*.183,Steel);
        for(double Sign:{-1.,1.}){
            const V End=Head+Y*(Sign*2.07);
            Rod(G,Head-Z*1.79,End,.144,Coal);
            G.Box(End,X*1.23,Y*.173,Z*.244,Coal);
            if(!I)continue;
            const V A=End+(Towers[I-1]-Base)+Z*.29,B=End+Z*.29;
            auto Cable=[&](double U){return A+(B-A)*U-Z*(4.4*U*(1.-U));};
            for(int K=0;K<8;K++)Rod(G,Cable(.125*K),Cable(.125*(K+1)),.075,Wire);
            for(double S:{.29,.78}){
                const V Top=Cable(S),Bottom=Top-Z*2.52-X*.47;
                Rod(G,Top,Bottom,.088,Steel);
                Rod(G,Bottom-Y*.82,Bottom+Y*.82,.13,Paint);
            }
        }
        if(I==0 || I==10){
            G.Box(Head+Z*.49,X*2.61,Y*2.49,Z*.815,Paint);
            G.Box(Head+Z*1.38,X*2.72,Y*2.57,Z*.14,Coal);
            G.Box(Head+X*2.63+Z*.44,X*.09,Y*2.33,Z*.183,Chalk);
        }
    }
}
}
static bool EnebakkParkClear(const V& P,bool Tree)
{
    if(P.X < -3720. || P.X > -2730. || P.Y < 21000. || P.Y > 21892.)return false;
    for(const auto& S:MarikollenArt::Fields){
        const V Delta=P-S.Centre,X=Dir(S.Heading),Y=V::CrossProduct(Z,X);
        const double Buffer=Tree?11.:8.;
        if(FMath::Abs(V::DotProduct(Delta,X))<S.Length*.5+Buffer &&
           FMath::Abs(V::DotProduct(Delta,Y))<S.Width*.5+Buffer)return true;
    }
    if(!Tree)return false;
    const V Lower=MarikollenArt::Towers[0];
    const V Axis=(MarikollenArt::Towers[10]-Lower).GetSafeNormal2D();
    const double Along=V::DotProduct(P-Lower,Axis),Across=V::DotProduct(P-Lower,V::CrossProduct(Z,Axis));
    if(Along> -56. && Along<487. && Across> -32. && Across<76.)return true;
    // Preserve the view across the pitch and up to the lift from the bend.
    if(P.X < -3335. || P.X > -2760. || P.Y < 21436. || P.Y > 21889.)return false;
    if(P.X < -3080. && P.Y>21788.)return true;
    if(P.Y>21740. && P.X> -3030.)return false;
    return P.Y<21675.+FMath::Max(0.,-P.X-2960.)*1.61 && P.Y>21448.+FMath::Max(0.,P.X+3060.)*.55;
}
static void EnebakkPark(USceneComponent* Root,UMaterialInterface* Mat,const TArray<V>& Path)
{
    if(!Path.IsValidIndex(12704))return;
    Batch Grounds,Venue,Alpine;
    for(int I=0;I<3;I++)MarikollenArt::Pitch(Grounds,I);
    MarikollenArt::Pitch(Grounds,4);
    MarikollenArt::Hall(Venue);
    MarikollenArt::Lift(Alpine);
    Grounds.Submit(Root,Mat,1350.);
    Venue.Submit(Root,Mat,1270.);
    Alpine.Submit(Root,Mat,2350.);
}
