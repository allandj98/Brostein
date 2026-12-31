// Included after DrivArena.inl, inside namespace DrivScenery.
// Georeferenced selection from Statens vegvesen, NVDB type 96 (2026-12-28),
// NLOD 2.0 https://data.norge.no/nlod/no/2.0 . Stationing follows the uphill
// line. Heights, panel layout and gap to kerb are adjusted for the model.
namespace Try50Signs
{
struct Face
{
    FBatch& B;
    const FVector O, F, R;
    const FColor Ink=Paint(0x171e22), White=Paint(0xedece3), Grey=Paint(0x8c999c),
        Yellow=Paint(0xeab835), Red=Paint(0xc62f2b), Blue=Paint(0x21589a);
    Face(FBatch& Batch,const FVector& Origin,const FVector& Along):
        B(Batch), O(Origin), F(Along), R(FVector::CrossProduct(Up,Along)) {}
    // X right, Y down, Depth towards viewer, all dimensions in metres.
    FVector P(double X,double Y,double Depth) const { return O+(R*X-Up*Y-F*Depth)*100.; }
    void Rect(double X,double Y,double W,double H,double Depth,FColor C) const
    {
        W*=.5; H*=.5;
        B.Quad(P(X-W,Y-H,Depth),P(X+W,Y-H,Depth),P(X+W,Y+H,Depth),P(X-W,Y+H,Depth),C);
    }
    void Pen(double A,double D,double X,double Y,double T,double Depth,FColor C) const
    {
        const double DX=X-A, DY=Y-D, L=std::sqrt(DX*DX+DY*DY);
        if(L<.00005)return;
        const double U=.5*T*DX/L,V=.5*T*DY/L;
        A-=U*.64; D-=V*.64; X+=U*.64; Y+=V*.64;
        B.Quad(P(A+V,D-U,Depth),P(X+V,Y-U,Depth),P(X-V,Y+U,Depth),P(A-V,D+U,Depth),C);
    }
    void Disc(double X,double Y,double Radius,double Depth,FColor C,int Count=24) const
    {
        const FVector Centre=P(X,Y,Depth);
        FVector Prev=P(X+Radius,Y,Depth);
        for(int I=1;I<=Count;++I){
            const FVector Next=P(X+Radius*std::cos(Turn*I/Count),Y+Radius*std::sin(Turn*I/Count),Depth);
            B.Tri(Centre,Prev,Next,C);Prev=Next;
        }
    }
    // Original stroke alphabet. '@' is a-ring, '#' is capital slashed O.
    static const char* Strokes(char C)
    {
        switch(C){
        case '-':return "0444";
        case '1':return "012027/0737";
        case '0':return "103041463717060110";
        case '3':return "011030414233/23334446371706";
        case '4':return "37300545";
        case '5':return "400003334446371706";
        case ',':return "1608";
        case 'F':return "070040/0333";
        case 'H':return "0007/0343/4047";
        case 'K':return "0007/0440/2347";
        case 'M':return "0700346067";
        case 'P':return "07003041423303";
        case 'R':return "07003041423303/2347";
        case 'S':return "413010010213343646371706";
        case 'T':return "0040/2027";
        case 'V':return "002740";
        case '#':case 'O':return "103041463717060110";
        case 'a':case '@':return "0312324347/440406173746";
        case 'b':return "0007/0312324346371706";
        case 'c':return "4332120306173746";
        case 'd':return "4047/4332120306173746";
        case 'e':return "04444332120306173746";
        case 'g':return "4332120305163645/4248391908";
        case 'i':return "0207/0001";
        case 'j':return "22281909/2021";
        case 'k':return "0007/0542/2447";
        case 'l':return "0007";
        case 'm':return "0207/0312223337/3342526367";
        case 'n':return "0207/0312324347";
        case 'o':return "123243463717060312";
        case 'p':return "0209/0312324346371706";
        case 'r':return "0207/041332";
        case 's':return "43321203143546371706";
        case 't':return "10162737/0232";
        case 'u':return "0206173746/4247";
        case 'v':return "022742";
        case 'y':return "0226/421909";
        default:return "";
        }
    }
    static double Span(char C)
    {
        return (C=='i'||C=='l'||C==',')?2.1:(C=='j'||C==' ')?3.9:(C=='m'||C=='M')?7.8:5.95;
    }
    void Text(const char* String,double X,double Y,double H,double Width,double Depth,FColor Colour) const
    {
        double N=0.;
        for(const char* K=String;*K;++K)N+=Span(*K);
        if(N<.1)return;
        const double V=H/7., U=FMath::Min(V,Width/N), T=FMath::Min(.95*V,1.03*U);
        double L=X-.5*(N-1.75)*U;
        const double Top=Y-.5*H;
        for(const char* K=String;*K;++K){
            const char* Code=Strokes(*K);
            while(*Code){
                if(*Code=='/'){++Code;continue;}
                double A=L+U*(Code[0]-'0'), D=Top+V*(Code[1]-'0');
                Code+=2;
                while(*Code && *Code!='/'){
                    const double End=L+U*(Code[0]-'0'), Low=Top+V*(Code[1]-'0');
                    Pen(A,D,End,Low,T,Depth,Colour); A=End;D=Low;Code+=2;
                }
            }
            if(*K=='#') Pen(L-U*.35,Top+V*7.2,L+U*4.35,Top-V*.2,.77*T,Depth,Colour);
            if(*K=='@') Disc(L+2.*U,Top-.1*V,.8*U,Depth,Colour,8);
            L+=Span(*K)*U;
        }
    }
    void Circle(int Kind,bool Back=true) const
    {
        const bool Limit=Kind==40 || Kind==50, Ceiling=Kind==314;
        const double Size=Ceiling?.385:Limit?.331:.292;
        if(Back) B.Pole(P(0.,0.,.048),P(0.,0.,.020),Size*100.,Size*100.,Grey,20,true);
        Disc(0.,0.,Size,.049,White);
        Disc(0.,0.,Size*.965,.052,Red);
        Disc(0.,0.,Size*.752,.055,(Limit||Ceiling)?White:Blue);
        if(Limit)Text(Kind==40?"40":"50",0.,0.,.24,.394,.060,Ink);
        else if(Ceiling){
            Text("4,3",0.,0.,.17,.397,.060,Ink);
            for(double D:{-1.,1.}){
                Pen(-.064,D*.207,.064,D*.207,.022,.060,Ink);
                Pen(0.,D*.21,0.,D*.137,.021,.060,Ink);
                Pen(-.04,D*.172,0.,D*.128,.022,.060,Ink);
                Pen(.04,D*.172,0.,D*.128,.022,.060,Ink);
            }
        }
        else{
            Pen(-.146,-.146,.146,.146,.053,.059,Red);
            if(Kind==370)Pen(-.146,.146,.146,-.146,.053,.059,Red);
        }
    }
    void Crossing() const
    {
        Rect(0.,0.,.633,.633,.063,White);
        Rect(0.,0.,.605,.605,.066,Blue);
        B.Tri(P(0.,-.269,.069),P(.264,.232,.069),P(-.264,.232,.069),White);
        Disc(.026,-.096,.035,.073,Ink,10);
        Pen(.018,-.047,-.010,.051,.053,.073,Ink);
        Pen(.005,-.045,-.060,-.003,.021,.073,Ink);
        Pen(-.060,-.003,-.077,.049,.019,.073,Ink);
        Pen(.016,-.036,.062,.018,.020,.073,Ink);
        Pen(.062,.018,.118,.031,.019,.073,Ink);
        Pen(-.006,.046,.076,.159,.031,.073,Ink);
        Pen(-.010,.044,-.045,.12,.029,.073,Ink);
        Pen(-.045,.12,-.114,.152,.029,.073,Ink);
        for(int I=-2;I<=2;++I) Rect(.079*I,.197,.048,.023,.073,Ink);
    }
    void Bump(bool Warning) const
    {
        B.Tri(P(0.,-.392,.049),P(.389,.281,.049),P(-.389,.281,.049),Red);
        B.Tri(P(0.,-.258,.054),P(.275,.214,.054),P(-.275,.214,.054),White);
        if(Warning){
            Pen(0.,-.139,0.,.062,.037,.059,Ink);
            Disc(0.,.134,.026,.059,Ink,10);
        }else{
        Rect(0.,.132,.341,.027,.059,Ink);
        B.Quad(P(-.135,.122,.059),P(-.066,.054,.059),P(.066,.054,.059),P(.135,.122,.059),Ink);
        }
        B.Box(O-Up*42.,FVector(3.,75.,20.),Grey,F);
        Rect(0.,.42,.75,.20,.038,Ink);
        Rect(0.,.42,.73,.18,.042,White);
        Text(Warning?"150 m":"50-300 m",0.,.409,.108,.667,.051,Ink);
        B.Tri(P(0.,-.392,.030),P(-.389,.281,.030),P(.389,.281,.030),Grey);
    }
    void Guide(const char* Label,double Width,int Dir,bool Main)const
    {
        const double SignH=.392, Margin=Width*.5-.195;
        const FColor Panel=Main?Yellow:White;
        B.Box(O-F*4.,FVector(4.,Width*100.,SignH*100.),Grey,F);
        Rect(0.,0.,Width,SignH,.064,Ink);
        Rect(0.,0.,Width-.041,SignH-.036,.068,Panel);
        const double Arrow=Dir>0?Margin:-Margin;
        if(Dir){
            Pen(Arrow-.10,0.,Arrow+.10,0.,.039,.074,Ink);
            for(double J:{-1.,1.}) Pen(Arrow+.10*Dir,0.,Arrow-.011*Dir,.099*J,.039,.074,Ink);
        }else{
            Pen(Arrow,-.105,Arrow,.105,.039,.074,Ink);
            for(double J:{-1.,1.}) Pen(Arrow,-.105,Arrow+.097*J,.003,.039,.074,Ink);
        }
        Text(Label,Dir>0?-.146:.146,-.015,.182,Width-.488,.075,Ink);
        for(double J:{-1.,1.})
            B.Box(O+Up*(11.*J)-F*.9,FVector(3.,Width*95.,2.8),Paint(0x778181),F);
    }
};
}

static void TrySigns(FWorld& W)
{
    using Try50Signs::Face;
    FBatch& B=W.Batch;
    const FColor Galv=Paint(0x969f9f),Foot=Paint(0x566264);
    const auto Pole=[&](const FVector& P,double Height){
        B.Pole(P-Up*21.,P+Up*(Height*100.),3.85,3.79,Galv,7,true);
        B.Pole(P-Up*12.,P+Up*17.,6.1,5.7,Foot,7,true);
    };
    // Vary kerb clearance up to 0.8 m where the visual road is wider than
    // survey. Forward/back fields encode the face visible each direction.
    struct Plate {double D,Y;int Forward,Back;};
    static constexpr Plate Plates[]={
        {2129.,5.9,516,516},{2133.,-6.2,516,516},
        {2186.,-9.7,0,40},{2240.,4.9,40,0},
        {2409.,5.7,516,516},{2588.,6.8,40,372},{2627.3,6.,109,0},{2710.9,7.2,156,0},
        {2941.,7.,516,516},{2947.,-5.1,516,516},
        {2989.,7.2,50,40},{2989.,-6.1,50,40},
        {3639.,-4.6,0,50},{3733.,6.6,50,0},
        {4099.,-5.8,0,50},{4299.,8.6,50,0},{4459.,-8.3,0,50},
        {4608.,6.2,50,0},{4976.,-4.6,40,50},{4975.,7.,40,50},
        {5040.,4.5,109,0},{5369.,5.,50,40},{5393.,-4.6,0,40},
        {2118.,-6.4,372,372},{2299.,-6.9,370,370},
        {2531.,7.,370,370},{2564.,-7.6,370,370},
        {2655.,-7.5,370,370},{2677.,7.4,372,372},{2757.,6.1,372,372},
        {3226.,8.3,372,372},{3293.,-4.9,370,370},{3340.,7.2,372,372},
        {3412.,7.4,372,372},{3438.,-5.9,370,370},{3515.,-6.7,370,370},
        {3818.,-4.6,370,370},{3875.,-4.7,370,370},{3950.,-4.6,370,370},
        {4057.,-4.6,370,370},{4205.,-7.2,370,370},{4354.,-6.3,372,372},
        {4669.,-5.3,372,372},{4702.,5.9,372,372},{4746.,5.2,372,372},
        {4820.,-5.7,372,372},{4903.,-5.6,372,372},{4927.,8.6,372,372},
        {5021.,-4.5,372,372},{5083.,5.3,372,372},{5250.,-4.6,372,372},
        {5336.,-4.6,372,372},{5353.,4.6,372,372},{5454.,-4.,372,372}
    };
    for(const Plate& Mark:Plates){
        const double S=Mark.D-W.Start;
        if(S<0. || S>W.Length || !B.Fits(420))continue;
        const FVector Feet=W.Ground(S,Mark.Y), Run=W.ForwardAt(S);
        const double H=Mark.Forward==516?2.34:(Mark.Forward==109 || Mark.Forward==156)?2.29:2.07;
        Pole(Feet,H+.12);
        for(const int Walk:{1,-1}){
            const int Code=Walk>0?Mark.Forward:Mark.Back;
            if(!Code)continue;
            const FVector Front=Run*double(Walk);
            const Face Surface(B,Feet+Up*(100.*H)-Front*2.45,Front);
            if(Code==516){
                Surface.Crossing();
                if(Walk>0)B.Box(Feet+Up*(100.*H),FVector(14.,63.,63.),Galv,Run);
            }else if(Code==109 || Code==156)Surface.Bump(Code==156);
            else Surface.Circle(Code,!(Mark.Forward && Mark.Back));
        }
    }
    // 4.3 m height restrictions on outside faces of the two arena decks.
    for(const int Dir:{1,-1}){
        const double S=(Dir>0?2807.85:2912.15)-W.Start;
        if(S<0. || S>W.Length || !B.Fits(300))continue;
        const FVector Axis=W.ForwardAt(S)*double(Dir);
        Face(B,W.Centre(S)+Up*533.-Axis*6.+W.Right(S)*(Dir>0?170.:-310.),Axis).Circle(314);
        // NVDB 96, 1027549548. On the face of the deck above the right footway.
        if(Dir>0)Face(B,W.Centre(S)+Up*535.-Axis*4.+W.Right(S)*570.,Axis)
            .Guide("Voksenkollen",2.56,0,true);
    }
    struct Guide { double D,Y,Width; int Approach; const char* Labels[4];int Arrows[4];int Amber; };
    static constexpr Guide Boards[]={
        {2418.,6.6,3.44,1,{"Holmenkollbakken","Scandic Holmenkollen Park"},{-1,-1},0},
        {2943.,-7.,3.20,1,{"Holmenkollen kapell"},{-1},0},
        {2943.,-7.,3.20,-1,{"Holmenkollen kapell"},{1},0},
        {3632.,8.3,2.71,1,{"Voksenkollen","Voksen@sen","Soria Moria"},{0,0,-1},1},
        {4267.,11.7,3.18,1,{"Voksenkollen","Tryvannst@rnet","Roseslottet","Frognerseteren"},{-1,-1,-1,1},1},
        {4474.,12.1,3.04,-1,{"Frognerseteren"},{-1},0},
        {4935.,7.4,2.75,1,{"#vresetertjern"},{-1},0}
    };
    for(const auto& Board:Boards){
        const double S=Board.D-W.Start;
        if(S<0. || S>W.Length || !B.Fits(2000))continue;
        const FVector Base=W.Ground(S,Board.Y);
        const FVector Axis=W.ForwardAt(S)*double(Board.Approach);
        const FVector Side=FVector::CrossProduct(Up,Axis);
        int Count=0;
        while(Count<4 && Board.Labels[Count])++Count;
        const double H=1.86+.412*(Count-1);
        if(Board.D!=2943. || Board.Approach>0)
            for(double J:{-1.,1.}){
                const double Delta=J*Board.Width*.345;
                FVector Point=Base+Side*(100.*Delta);
                Point.Z=W.Ground(S,Board.Y+Delta*Board.Approach).Z;
                Pole(Point,H+.15+(Base.Z-Point.Z)*.01);
            }
        for(int I=0;I<Count;++I)
            Face(B,Base+Up*(100.*(H-.412*I))-Axis*6.,Axis)
                .Guide(Board.Labels[I],Board.Width,Board.Arrows[I],(Board.Amber & (1<<I))!=0);
    }
}


