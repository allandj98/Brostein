// Local coordinates in cm, +X towards the front wheel. Surfaces are
// created once, movement thereafter uses rigid component transforms.
namespace DrivStreetArt
{
using V=FVector;
using C=FColor;
static const C Red(224,19,23), Wine(145,10,21), Ink(19,23,33), Steel(145,158,177),
    Ice(231,238,242), Skin(211,147,108), Gold(255,188,33), Glass(43,70,89);
struct Shape
{
    TArray<V> P,N;
    TArray<C> Paint;
    TArray<int32> Id;
    void Quad(V A,V B,V D,V E,V Out,C Col)
    {
        V Normal=V::CrossProduct(D-A,B-A).GetSafeNormal();
        if(V::DotProduct(Normal,Out)<0.) { Swap(B,E); Normal=-Normal; }
        const int32 I=P.Num();
        for(V Q:{A,B,D,E}) { P.Add(Q); N.Add(Normal); Paint.Add(Col); }
        for(int32 K:{0,1,2,0,2,3}) Id.Add(K+I);
    }
    void Tube(V A,V B,double R,double S,C Col,int32 Sides=12)
    {
        const V Axis=(B-A).GetSafeNormal();
        V U,W;
        Axis.FindBestAxisVectors(U,W);
        V Prev=U;
        for(int32 J=1;J<=Sides;++J)
        {
            const double T=UE_TWO_PI*J/Sides;
            const V Next=U*std::cos(T)+W*std::sin(T);
            Quad(A+Prev*R,B+Prev*S,B+Next*S,A+Next*R,Prev+Next,Col);
            Quad(A+Prev*R,A+Next*R,A,A,-Axis,Col);
            Quad(B+Prev*S,B+Next*S,B,B, Axis,Col);
            Prev=Next;
        }
    }
    void Oval(V Mid,V Size,C Col,int32 Sides=14)
    {
        auto Point=[&](double A,double B)
        {
            return Mid+V(std::cos(A)*std::cos(B)*Size.X,
                         std::cos(A)*std::sin(B)*Size.Y,std::sin(A)*Size.Z);
        };
        for(int32 I=0;I<8;++I)
        for(int32 J=0;J<Sides;++J)
        {
            const double A=UE_PI*(I*.125-.5),B=UE_TWO_PI*J/Sides;
            const double X=A+UE_PI/8.,Y=B+UE_TWO_PI/Sides;
            const V U=Point(A,B),W=Point(X,B),Q=Point(X,Y),R=Point(A,Y);
            const int32 Start=P.Num();
            Quad(U,W,Q,R,(U+W+Q+R)*.25-Mid,Col);
            for(int32 K=Start;K<Start+4;++K)
            {
                const V D=P[K]-Mid;
                N[K]=V(D.X/(Size.X*Size.X),D.Y/(Size.Y*Size.Y),D.Z/(Size.Z*Size.Z)).GetSafeNormal();
            }
        }
    }
    void Submit(UProceduralMeshComponent* M,int32 Part=0)
    {
        M->CreateMeshSection(Part,P,Id,N,{},Paint,{},false);
    }
};

static void Speedster(UProceduralMeshComponent* Body,UProceduralMeshComponent* Hand,
    UProceduralMeshComponent* Wheels[4])
{
    // Sculpted waist, cut-off tail and twin flying buttresses.
    Shape Car;
    struct Station {double X,Width,Shoulder,Deck;};
    const Station Line[]={
        {-221,75,66,69},{-210,90,72,76},{-174,98,78,76},{-133,98,82,74},
        {-76,96,74,70},{-42,91,70,66},{40,89,68,66},{91,95,73,70},
        {134,97,76,67},{167,94,70,58},{202,84,52,48},{223,65,39,42}};
    for(double H:{-1.,1.})
    {
        auto Section=[&](Station S,V (&O)[6])
        {
            O[0]={S.X,0.,12.}; O[1]={S.X,H*S.Width*.91,13.};
            O[2]={S.X,H*S.Width*.94,21.}; O[3]={S.X,H*S.Width,.7*S.Shoulder};
            O[4]={S.X,H*S.Width*.89,S.Shoulder}; O[5]={S.X,0.,S.Deck};
        };
        V A[6],B[6];
        Section(Line[0],A);
        for(int32 I=1;I<int32(UE_ARRAY_COUNT(Line));++I)
        {
            Section(Line[I],B);
            for(int32 K=0;K<5;++K)
            {
                const V Out=K==0?V(0,0,-1):V(0,H,K==4?5.:0.);
                Car.Quad(A[K],B[K],B[K+1],A[K+1],Out,K<2?Ink:K==2?Wine:Red);
            }
            for(int32 K=0;K<6;++K)A[K]=B[K];
        }
        for(int32 J:{0,int32(UE_ARRAY_COUNT(Line))-1})
        {
            Section(Line[J],A);
            const V Out(J?1.:-1.,0.,0.);
            Car.Quad(A[0],A[1],A[2],A[3],Out,Ink);
            Car.Quad(A[0],A[3],A[4],A[5],Out,Red);
        }
        Car.Oval({-15,38*H,68},{79,39,6},Ink);
        Car.Oval({-56,39*H,80},{13,22,20},Ink);
        Car.Oval({-91,42*H,76},{50,21,15},Red);
        Car.Tube({39,H*83,65},{31,H*103,81},2.6,2.3,Ink);
        Car.Oval({31,H*104,81},{10,7,4},Red);
        Car.Quad({85,0,69},{75,75*H,68},{22,65*H,99},{23,0,105},{1,0,1},Glass);
        Car.Tube({75,75*H,68},{22,65*H,99},3.,2.,Ink);
        Car.Tube({22,65*H,99},{23,0,105},2.,1.7,Ink);
        Car.Tube({-171,H*89,68},{-171,H*89,86},2.4,2.4,Ink);
        Car.Tube({-171,H*89,86},{-212,H*89,81},3.5,2.,Red);
        Car.Oval({-220,43*H,49},{4,31,13},Ink);
        for(double J:{29.,57.})
        {
            Car.Tube({-222,J*H,52},{-226,J*H,52},10.,9.,C(255,53,26),24);
            Car.Tube({-226,J*H,52},{-227,J*H,52},6.,6.,Wine,24);
        }
        Car.Tube({-221,H*52,24},{-228,H*52,24},6.,6.,Steel);
        Car.Tube({-228,H*52,24},{-229,H*52,24},4.,4.,Ink);
        Car.Oval({210,H*56,46},{11,14,3.5},Ice);
        Car.Oval({220,H*34,25},{6,27,6},Ink);
        Car.Tube({-75,H*93,54},{-56,H*91,19},5.,2.,Ink);
        Car.Tube({-40,H*91,38},{59,H*91,61},1.8,1.,C(249,72,52));
    }
    Car.Tube({-224,0,51},{-227,0,51},5.,5.,Gold);
    Car.Quad({-223,-17,28},{-223,17,28},{-223,17,38},{-223,-17,38},{-1,0,0},Ice);
    Car.Quad({-206,-96,83},{-206,96,83},{-179,96,83},{-179,-96,83},{0,0,1},Red);
    // Open cockpit, helmet, visor and raised hand seen from the rear.
    Car.Oval({-27,-36,86},{17,24,22},Glass);
    Car.Oval({-19,-36,109},{13,12,14},Ice);
    Car.Oval({-12,-35,111},{9,12,6},Ink);
    Car.Tube({-23,-54,97},{-2,-59,83},7.,6.,Glass);
    Car.Tube({-2,-59,83},{12,-46,89},5.,4.,Skin);
    Car.Tube({-23,-17,97},{-17,4,109},8.,6.,Glass);
    Car.Submit(Body);
    Shape Arm;
    Arm.Tube({0,0,0},{2,12,25},6.2,3.6,Skin);
    Arm.Oval({2,12,30},{4.2,6.2,6.5},Skin);
    for(int32 I=0;I<4;++I)
    {
        const double Y=7.8+I*2.8;
        Arm.Tube({1,Y,32},{I==1?1.:4.,Y,I==1?46.:36.},1.72,1.45,Skin,9);
        if(I!=1)Arm.Tube({4,Y,36},{6,Y,32},1.5,1.55,Skin,8);
    }
    Arm.Tube({4,18,30},{7,12,33},2.6,2.1,Skin);
    Arm.Submit(Hand);
    for(int32 I=0;I<4;++I)
    {
        Shape Tire;
        const double H=(I%2)?1.:-1.;
        Tire.Tube({0,-7*H,0},{0,8*H,0},34.,34.,Ink,32);
        Tire.Tube({0,8*H,0},{0,9*H,0},25.,25.,Steel,32);
        Tire.Tube({0,9*H,0},{0,10*H,0},23.,23.,Ink,32);
        for(int32 J=0;J<5;++J)
        {
            const double T=UE_TWO_PI*J/5.;
            Tire.Tube({0,10*H,0},{24*std::sin(T),10*H,24*std::cos(T)},3.5,1.9,Steel,7);
        }
        Tire.Tube({0,10*H,0},{0,14*H,0},5.,5.,Gold);
        Tire.Submit(Wheels[I]);
    }
}

static void Rest(UProceduralMeshComponent* Figure,UProceduralMeshComponent* Stream,
    UProceduralMeshComponent* Parked,UProceduralMeshComponent* Rider,FDrivRiders& Pack,const FDrivRoadBike& Model)
{
    C Shirt(252,86,36);
    const FProcMeshSection* Main=Rider->GetProcMeshSection(0);
    const FProcMeshSection* Kit=Rider->GetProcMeshSection(1);
    if(Main && Kit && Model.CanPark(Main->ProcVertexBuffer.Num(),Main->ProcIndexBuffer.Num()))
    {
        if(Kit->ProcVertexBuffer.Num()) Shirt=Kit->ProcVertexBuffer[0].Color;
        // Preserve the rider’s own bike, including deep wheels and aero extensions.
        FProcMeshSection Bicycle=*Main;
        Bicycle.ProcIndexBuffer.SetNum(Model.ParkedIndices(Bicycle.ProcIndexBuffer));
        Parked->SetProcMeshSection(0,Bicycle);
    }
    else if(Pack.Clip.Verts==6164)
    {
        Pack.Sample(.25,0.,0.,0.);
        TArray<int32> BikeIndices;
        BikeIndices.Append(Pack.Indices[0].GetData(),14160);
        Parked->CreateMeshSection(0,Pack.Positions[0],BikeIndices,Pack.Normals[0],Pack.UVs[0],Pack.Kit[1][0],{},false);
    }
    Shape Person;
    const C Navy(27,35,56);
    Person.Oval({0,0,94},{13,17,16},Navy);
    Person.Oval({2,0,119},{13,17,25},Shirt);
    Person.Oval({4,0,135},{13,21,18},Shirt);
    Person.Oval({-9,0,110},{4,15,8},Navy);
    Person.Tube({4,0,144},{6,0,158},7.,6.,Skin);
    Person.Oval({8,0,163},{10,8.8,12},Skin);
    Person.Oval({6,0,170},{14.,11.3,8.},Ice);
    Person.Oval({13,0,164},{7,10,4},Glass);
    for(double H:{-1.,1.})
    {
        Person.Oval({4,5*H,176},{7.,1.5,1.2},Ink);
        Person.Tube({6,9*H,167},{8,6*H,153},.8,.8,Ink);
        Person.Tube({0,8*H,96},{3,10*H,57},10.,7.,Navy);
        Person.Tube({3,10*H,57},{4,10*H,46},7.,5.6,Skin);
        Person.Oval({4,10*H,47},{5.7,5.6,7},Skin);
        Person.Tube({4,10*H,47},{0,11*H,33},5.6,6.6,Skin);
        Person.Tube({0,11*H,33},{0,13*H,8},6.7,4.2,Ice);
        Person.Tube({0,11*H,31},{0,11*H,29},6.8,6.6,Navy);
        Person.Oval({7,13*H,5},{13,5.3,5},Ice);
        Person.Tube({4,16*H,139},{8,21*H,118},7.,5.7,Shirt);
        Person.Oval({4,16*H,139},{7.1,7.2,7.2},Shirt);
        Person.Tube({8,21*H,118},{10,22*H,111},5.6,4.6,Skin);
        Person.Tube({10,22*H,111},{18,5*H,96},5.,3.,Skin);
        Person.Oval({18,5*H,96},{4,5,5},Navy);
    }
    Person.Submit(Figure);
    // A small arc towards the verge. The camera remains behind the fully
    // dressed rider, never crossing to the other side of the shoulder.
    Shape Water;
    const auto Arc=[](double T){return V(18.+84.*T,0.,90.+22.*T-114.*T*T);};
    for(int32 I=0;I<16;++I)Water.Tube(Arc(I/16.),Arc((I+1)/16.),.33,.3,C(219,194,108),6);
    Water.Submit(Stream);
}
}
