// Race-day furniture. Alternating host/sponsor panels, spectator pens,
// removable grandstand tents and flags are placed only along the road edge.
namespace DrivFlanders::Art
{
static void Flag(Gfx& G,V O,V Fly,double Size,double Wave,bool Belgium)
{
    const V Wind=V::CrossProduct(Fly,Up);
    auto Pt=[&](double X,double Y)
    {
        return O+(Fly*X-Up*(Y+.14*X*X)+Wind*(X*.136*std::sin(8.*X+Y+Wave)))*Size;
    };
    const C Stripes[]={Ink,Sun,Red};
    for(int J=0;J<9;++J)
    {
        const V A=Pt(J/9.,0.),B=Pt((J+1)/9.,0.),D=Pt((J+1)/9.,.76),E=Pt(J/9.,.76);
        const C Dye=Belgium?Stripes[J/3]:Sun;
        for(int S:{-1,1})G.Quad(A,B,D,E,Wind*S,Dye,Multiply(Dye,.91));
    }
    if(Belgium)return;
    // A rearing black lion rendered directly on the folded yellow fabric.
    for(int S:{-1,1})
    {
        auto Mark=[&](double X,double Y,double X2,double Y2,double Radius,C InkColour)
        {
            const V A=Pt(X,Y),B=Pt(X2,Y2),Dir=(B-A).GetSafeNormal();
            Face(G,(A+B)*.5+Wind*(.022*S*Size),(B-A)*.5+Dir*(Radius*Size*.53),
                 V::CrossProduct(Wind,Dir)*(Radius*Size),Wind*S,InkColour);
        };
        Mark(.53,.42,.42,.26,.086,Ink);
        Mark(.44,.29,.398,.159,.077,Ink);
        Mark(.44,.15,.326,.164,.049,Ink);
        Mark(.31,.19,.245,.206,.018,Red);
        Mark(.462,.266,.277,.326,.033,Ink);
        Mark(.286,.326,.204,.25,.027,Ink);
        Mark(.452,.285,.284,.166,.029,Ink);
        Mark(.28,.16,.25,.099,.024,Ink);
        Mark(.528,.436,.366,.473,.062,Ink);
        Mark(.37,.47,.34,.614,.038,Ink);
        Mark(.345,.61,.25,.61,.026,Ink);
        Mark(.523,.44,.604,.571,.049,Ink);
        Mark(.604,.571,.512,.66,.034,Ink);
        Mark(.51,.66,.44,.643,.02,Ink);
        Mark(.552,.395,.744,.29,.033,Ink);
        Mark(.74,.3,.682,.149,.023,Ink);
        Mark(.684,.15,.783,.083,.041,Ink);
    }
}

struct Ad {const TCHAR* Name;uint32 Cloth,Print,Stripe;};
static constexpr Ad Signs[]={
    {TEXT("KBC"),0xf9fbfa,0x094990,0x11aede},
    {TEXT("PROXIMUS"),0x59338c,0xffffff,0xdb4591},
    {TEXT("DE RONDE"),0xffd51b,0x171921,0x171921},
    {TEXT("KWAREMONT"),0x192b47,0xfff7dc,0xe99743},
    {TEXT("KBC"),0x00a7d4,0xffffff,0x023e89},
    {TEXT("FLANDERS"),0x151820,0xffda1f,0xffda1f},
    {TEXT("LOTTO"),0xd72435,0xffffff,0xffcf21},
    {TEXT("LIDL"),0xffdf23,0x0e4791,0xdf242e},
    {TEXT("ENECO"),0xfffaf2,0xd3292b,0xfc801b},
    {TEXT("MAES"),0x0e4076,0xf6f6f5,0xde333c},
    {TEXT("TUDOR"),0x17191d,0xffffff,0xb10c25},
    {TEXT("SHIMANO"),0x0478b8,0xffffff,0x163670}
};
static void Fence(Gfx& G,V A,V B,V N,int ID,bool Norsk47=false)
{
    const V Along=(B-A)*.5;
    const V O=(A+B)*.5;
    const V Right=V::CrossProduct(N,Up);
    const V H=V::DotProduct(Right,Along)>0.?Along:-Along;
    G.Box(A+Up*.505,N*.029,Right*.034,Up*.613,Steel);
    G.Box(A+Up*.067,N*.36,Right*.061,Up*.052,Steel);
    for(double U:{.193,1.106})G.Box(O+Up*U,H,N*.032,Up*.03,Steel);
    if(ID%9==0)
    {
        for(int K=-8;K<=8;++K)G.Box(O+H*(K/9.)+Up*.655,Right*.012,N*.016,Up*.454,Steel);
        return;
    }
    static constexpr Ad Signs47[]={
        {TEXT("BROSTEIN"),0x171717,0xf0efec,0xbcf577},
        {TEXT("BROSTEIN"),0x171717,0xf0efec,0xbcf577},
        {TEXT("NORGE"),0xbf263d,0xffffff,0x1b3457},
        {TEXT("HEIA"),0xf2f6f5,0x183652,0xe32845},
        {TEXT("BROSTEIN"),0xf0efec,0x171717,0x434343},
        {TEXT("BROSTEIN"),0xf0efec,0x171717,0x434343},
        {TEXT("NORGE"),0x1b3457,0xf8f8fa,0xe32845},
        {TEXT("HEIA"),0xf2f6f5,0x183652,0xe32845}
    };
    const Ad& AdBoard=Norsk47?Signs47[ID%8]:Signs[ID%UE_ARRAY_COUNT(Signs)];
    const V Ctr=O+Up*.655+N*.046;
    const C Cloth=Tone(AdBoard.Cloth);
    G.Panel(Ctr,H*.993,Up*.434,N,Multiply(Cloth,.84),Cloth);
    Face(G,Ctr-N*.007,H*.993,Up*.434,-N,Cloth);
    Face(G,Ctr+N*.009-Up*.392,H*.993,Up*.041,N,Tone(AdBoard.Stripe));
    Label(G,Ctr+Up*.033+N*.022,H.GetSafeNormal(),N,AdBoard.Name,Norsk47?1.64:3.45,Norsk47?.36:.497,Tone(AdBoard.Print),.092);
}

// Low-poly spectators in shared batches. Four poses including raised phones.
// Do not instantiate the full animated Tryvann rig for every roadside fan.
static void Fan(Gfx& G,V O,V Forward,int ID,bool Rear)
{
    const V A=Forward,B=V::CrossProduct(A,Up);
    const double Scale=.905+.029*(ID%7)+(Rear?.075:0.);
    const V H=Up*Scale;
    static constexpr uint32 Kits[]={0x262537,0x244873,0xe9b433,0x4d7575,0xbfc8bc,0x222732,0x1e3243,0x882637,0x744c87,0xe74235,0xe9e4d0};
    const C Jacket=Tone(Kits[ID%UE_ARRAY_COUNT(Kits)]);
    const C Skin=DrivSupporters::Wardrobe[ID%9].Skin;
    const C Cap=ID%3?DrivSupporters::Wardrobe[ID%9].Hair:Tone(Kits[(ID+2)%11]);
    const V Chest=O+A*.056+H*1.19,Head=O+A*.087+H*1.646;
    {
        for(int S:{-1,1})
        {
            const V Shoes=O+B*(S*.126)+A*(S*.079);
            Shaft(G,Shoes-Up*.071,O+B*(S*.081)+H*.97,.059,.11,Slate,4);
        }
    }
    Shaft(G,Chest-H*.31,Chest+H*.132,.171,.211,Jacket,7);
    Shaft(G,Chest+H*.132,Chest+H*.24,.211,.106,Jacket,7,true);
    Shaft(G,Chest+H*.22,Head-H*.082,.074,.069,Skin,5);
    Shaft(G,Chest+H*.221,Chest+H*.272,.132,.097,ID%3?Jacket:Sun,7);
    if(ID%4==0)Face(G,Chest+A*.201+H*.058,B*.176,H*.039,A,Snow);
    Shaft(G,Head-H*.13,Head+H*.097,.08,.127,Skin,6);
    Shaft(G,Head+H*.046,Head+H*.157,.127,.071,Cap,6,true);
    if(Rear){
        for(int S:{-1,1})Shaft(G,Chest+B*(.15*S)+H*.11,Chest+B*(.317*S)+A*.246+H*.504,.082,.044,Jacket,5);
        return;
    }
    if(ID%3==0)Face(G,Head+A*.143+H*.057,B*.128,A*.099,Up,Cap);
    if(ID%3==1)Face(G,Head+A*.122+H*.017,B*.094,H*.024,A,Ink);
    else for(int S:{-1,1})Face(G,Head+A*.118+B*(.047*S)+H*.014,B*.013,H*.012,A,Ink);
    Shaft(G,Head+A*.089-H*.018,Head+A*.128-H*.028,.019,.012,Skin,4,true);
    Face(G,Chest+A*.204,B*.009,H*.22,A,Snow);
    const bool Phone=ID%5==2;
    for(int S:{-1,1})
    {
        const V Shoulder=Chest+B*(S*.167)+H*.179;
        const bool High=(ID+S)%3!=0;
        const V Elbow=Shoulder+A*.184+B*(S*.104)+H*(High && !Phone?.181:-.185);
        const V Hand=Phone?Head+B*(S*.105)+A*.299:Elbow+A*.172+B*(S*.074)+H*(High?.241:.114);
        Shaft(G,Shoulder,Elbow,.095,.076,Jacket,4);
        Shaft(G,Elbow,Hand,.079,.048,Jacket,4);
        Shaft(G,Hand,Hand+H*.079,.057,.047,Skin,4,true);
    }
    if(Phone)G.Box(Head+A*.293+H*.037,A*.019,B*.102,H*.057,Ink);
}

static void Marquee(Gfx& G,V O,V N,V Y)
{
    const V Top=O+Up*4.67;
    for(int J=0;J<4;++J)
    {
        const V A=J==0?N:J==1?Y:J==2?-N:-Y,B=V::CrossProduct(A,Up);
        const V P=O+A*3.14+Up*2.9;
        G.Tri(P-B*3.14,P+B*3.14,Top,Snow,Up);
        G.Box(P-Up*.199,B*3.14,A*.05,Up*.205,Ink);
        Label(G,P+A*.068-Up*.203,B,A,TEXT("FLANDERS CLASSICS"),4.87,.223,Sun);
        G.Box(P-B*3.08-Up*1.83,B*.05,A*.05,Up*1.83,Steel);
        if(J==2)G.Panel(P-Up*1.63,B*3.14,Up*1.29,-A,Slate,Ink);
    }
    G.Box(O+Up*.421,N*.72,Y*2.52,Up*.48,Sand);
    G.Box(O+Up*.937,N*.81,Y*2.64,Up*.049,Ink);
    for(int I=-6;I<=6;++I)
        Shaft(G,O+Y*(I*.342)+Up*.994,O+Y*(I*.342)+Up*1.184,.058,.05,I%2?Sun:Snow,6,true);
}

static void Feather(Gfx& G,V Base,V X,V Y,int K)
{
    const C FlagColour=K%3==0?Tone(0x159ed0):K%3==1?Sun:Ink;
    const C Accent=K%3==1?Ink:Snow;
    Shaft(G,Base-Up*.24,Base+Up*4.34,.043,.018,Steel);
    auto Q=[&](double J,double U)
    {
        const double Bend=FMath::Max(0.,J-.77)*4.34;
        return Base+Up*(.93+J*3.45+.16*U*(1.-J))+Y*(.65*(U+(1.-U)*Bend*Bend))+X*(.07*U*std::sin(K+J*9.));
    };
    for(int I=0;I<14;++I)for(int S:{-1,1})
    {
        const C Dye=I==2 || I==3 || I==10?Accent:FlagColour;
        G.Quad(Q(I/14.,0.),Q(I/14.,1.),Q((I+1)/14.,1.),Q((I+1)/14.,0.),X*S,Dye,Dye);
    }
}

static void Gate(Gfx& G,const Frame& F,C LoopColour)
{
    const V A=F.X,B=F.Y,Top=F.P+Up*5.18;
    const double W=F.W+.876;
    for(int S:{-1,1})
    {
        const V O=F.P+B*(W*S);
        G.Box(O+Up*2.53,A*.536,B*.476,Up*2.78,Ink);
        G.Box(O+Up*1.78,A*.55,B*.492,Up*.637,Sun);
        for(int I=0;I<3;++I)G.Box(O+Up*(3.015+.232*I),A*.56,B*.493,Up*.063,LoopColour);
        for(int I=0;I<2;++I)
        {
            const V P=O-Up*.05+Up*(I*3.3+1.07);
            const Ad& L=Signs[(S+1)/2+I];
            G.Box(P,A*.59,B*.636,Up*.32,Tone(L.Cloth));
            Label(G,P-A*.61,B,-A,L.Name,1.12,.231,Tone(L.Print));
        }
    }
    G.Box(Top,A*.645,B*(W+.58),Up*.702,Sun);
    G.Box(Top+Up*.961,A*.33,B*2.97,Up*.325,Ink);
    G.Box(Top-Up*.69,A*.68,B*(W+.58),Up*.068,Ink);
    for(int S:{-1,1})
    {
        Label(G,Top+A*(S*.661),B*(-S),A*S,TEXT("RONDE VAN VLAANDEREN"),2.*W+.51,.733,Ink,.096);
        Label(G,Top+Up*.961+A*(S*.35),B*(-S),A*S,TEXT("OUDENAARDE"),5.3,.36,Sun);
    }
    for(int J=-12;J<12;++J)for(int K=0;K<3;++K)
    {
        const double D=(J+.5)*(F.W-.13)/12.;
        const V Q=F.P+B*D-A*(K*.234)+Up*(.043-.026*D*D/(F.W*F.W));
        Face(G,Q,B*((F.W-.13)/24.),A*.117,Up,(J+K)%2?Ink:Snow);
    }
}
}
