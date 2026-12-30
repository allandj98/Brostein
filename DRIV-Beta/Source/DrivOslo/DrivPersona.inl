// Shared by the UE rider and the desktop dressing room. IDs are stable in Ryttervalg.cs.
// Cache skin, textile and muscle masks once on the verified 23,563-vertex rig.
struct FSignature {
    uint32 Skin,Hair,Top,Side,Edge,Pants,Shoes;
};
static constexpr FSignature Looks[]={
    {0xe2a27e,0x37251f,0xbd2422,0x4d101e,0xffebcf,0x191a23,0x50212a},
    {0x85442f,0xf3fbff,0x17cde4,0x1273ac,0xf3ffff,0x16bcd5,0xf2fbff},
    {0xffdb24,0x312219,0xfffef6,0xc0cee2,0xf5fcff,0x346be4,0x252235},
    {0xffc5a2,0x713819,0xfdfbf6,0xb3c4cd,0xeff4ff,0x196231,0x573725},
    {0xffcca6,0xeab574,0xff83bb,0xb72379,0xffecfc,0xff81bd,0xffc4df},
    {0x6044a5,0x46307b,0x8051ef,0x23183f,0xff8436,0x271951,0xff6829},
    {0x884631,0x2e1d1a,0x292933,0x0c131b,0xffc340,0x1b1c27,0xf2c252},
    {0xe7ac84,0xa33e1d,0x107654,0x0a3939,0xffe8bc,0x103a35,0xe9d9b6}
};
static constexpr double Shape[]={1.04,.95,1.22,1.30,.88,1.,1.08,.94};
static FColor HexColour(uint32 Value){return FSwatch::Colour(Value);}
static double Bell(double X){return std::exp(-X*X);}
static double BlendAt(double V){ V=Sat(V);return V*V*(3.-2.*V); }
struct FReveal { int32 Index; FColor Cloth,Skin; float At; };
struct FRelief { int32 Index; float HeightCm,At; };
std::vector<FReveal> Jacket[2];
std::vector<FRelief> Relief;
double OpenJacket=0.;

// Bind-time pattern pieces, in the UV space of the moving torso. The two
// edges share a centreline to keep the zipper shut through the pedal stroke.
struct FLeather { FColor Dye; double Raised; };
std::vector<float> LeatherCm;
std::vector<FSeam> BodySurface;
struct FArmPatch {int32 I,A,B; float Along,At;};
std::vector<FArmPatch> UpperArms;
std::vector<FRelief> LeatherSleeves;
struct FArmContour {int32 Index,Prev,Next,Above,Below,UL,UR,DL,DR; float HeightCm,At;};
std::vector<FArmContour> ArmTone;
std::vector<int32> SkinGrid;
std::vector<float> CollarBlend;
int32 NeckRings[2][18]={};
FLeather Leather(double Back,double V) const
{
    const double Front=2.-Back,Flank=std::abs(Back-1.);
    const double Mouth=std::max(0.,V-.335)*(.40+.10*BlendAt((V-.54)*2.8));
    const double Distance=Front-Mouth;
    const double Rise=BlendAt((V-.32)*7.);
    const double Yoke=V-.72+.089*Back*Back;
    const double Waist=BlendAt((V-.01)*11.)*BlendAt((.59-V)*4.);
    const double Folds=Waist*(.47*std::sin(V*54.-Back*7.+1.7*std::sin(V*22.+Back*6.))
        +.53*std::cos(V*89.+Back*8.))*Bell(Flank/.57);
    const double BackPanel=BlendAt((.92-Back)*12.);
    const double Cut=BlendAt((Yoke+.016)*32.)*BackPanel;
    const double Ridge=Bell((Yoke-.018)/.021)*BackPanel;
    const double Gusset=Bell(Flank/.215);
    const double Shoulder=Bell((V-.833)/.068);
    const double Panel=Bell((Flank-.216)/.042);
    const double Hem=BlendAt((.085-V)*51.);
    const double Grain=.745+.075*std::cos(Back*7.)+.085*std::sin(V*11.+Back*5.)
        +.22*Folds+.15*Shoulder-.65*Gusset-.62*Hem-.35*Cut-.37*Panel;
    FColor C=Mix(HexColour(0x610817),HexColour(0xf12a23),Grain);
    C=Mix(C,HexColour(0xff7760),.32*Ridge+.22*Bell((Flank-.265)/.041)+.24*Bell((V-.075)/.01));
    C=Mix(C,HexColour(0x3c0813),.8*Bell((Yoke+.011)/.018)*BackPanel);
    double H=.63+.49*Folds+.44*Cut+.29*Ridge+.49*Shoulder-.22*Panel-.18*Gusset-.3*Hem;
    // Shallow welt pockets, with recessed piping and brass pulls.
    const double Welt=V-.37+.19*(Front-.36);
    const double Pocket=BlendAt((Front-.272)*23.)*BlendAt((.773-Front)*23.);
    C=Mix(C,HexColour(0x270e14),Pocket*Bell(Welt/.018));
    C=Mix(C,HexColour(0xfc6d51),.47*Pocket*Bell((Welt+.026)/.018));
    C=Mix(C,HexColour(0xffdda4),Bell((Front-.344)/.04)*Bell(Welt/.018));
    H+=Pocket*.35*Bell((Welt+.024)/.019);
    // Notched lapels ride above the shirt. The wider tip folds back
    // under the collar and catches a narrow line of light.
    const double Width=(.024+.185*BlendAt((V-.38)*2.35)
        +.069*Bell((V-.739)/.04)-.104*Bell((V-.791)/.03))*Rise;
    const double Outside=Distance-Width;
    const double Flap=BlendAt((.033-Outside)*18.)*Rise;
    const double Val=BlendAt((Distance+.029)*18.);
    const double Seam=Bell(Distance/.026);
    C=Mix(C,HexColour(0x300c16),.8*Bell((Outside-.022)/.043));
    C=Mix(C,Mix(HexColour(0x720f19),HexColour(0xed4c39),.83-2.4*Distance+.18*Shoulder),Flap);
    C=Mix(C,HexColour(0xffd59e),.95*Bell((Distance-.163)/.042)*Bell((V-.74)/.021));
    C=Mix(C,HexColour(0x290f16),.86*Bell(Distance/.053));
    C=Mix(C,HexColour(0x450c18),Seam*(.90-.42*Rise));
    C=Mix(C,HexColour(0xffedce),.8*Bell((V-.335)/.024)*Bell(Front/.055));
    const double Neck=V-.908-.55*Front*Front;
    const double Rib=.027*std::cos(Front*90.)+.044*std::cos(V*21.+Front*1.5);
    FColor Tee=Dim(HexColour(0xffedce),.98+Rib-.18*Bell((Distance+.017)/.084)-.28*Bell(Neck/.018));
    Tee=Mix(Tee,Mix(HexColour(0xc78662),HexColour(0x754036),BlendAt((V-.93)*18.)),BlendAt(Neck*39.));
    C=Mix(Tee,C,1.-Rise*(1.-Val));
    H+=.66*Bell((Back-.42)/.31)*Bell((V-.625)/.21)+.81*Bell((V-.82)/.092)*Bell((Back-.64)/.42);
    
    const double Drape=V-.217-.089*Flank-.041*std::cos(7.3*Back);
    const double Crease=Bell((Back-.578)/.342)*(Bell((Drape-.133)/.037)-.71*Bell((Drape-.176)/.031));
    const double Pouch=BlendAt((.595-Back)*15.)*BlendAt((V-.071)*23.)*BlendAt((.229-.02*Back*Back-V)*46.);
    const double Quilt=.5+.5*std::sin(169.*(V+.114*Back*Back));
    const double PanelTop=BlendAt((V-.735+.114*Back*Back)*32.)*BlendAt((.88-.114*Back*Back-V)*32.)*BackPanel;
    H+=.47*Crease+.73*Pouch+.198*PanelTop*Quilt;
    C=Mix(C,HexColour(0xff7941),.22*Crease+.145*Pouch);
    C=Mix(C,HexColour(0x37102a),PanelTop*(.77-.23*Quilt));
    C=Mix(C,HexColour(0x680d20),.67*Bell((Drape-.175)/.032)*Bell((Back-.599)/.31));
    H=H*Val+Flap*(.44+.76*Rise)*Val+.35*Seam-.28*Bell((Outside-.048)/.055);
    const double Tuck=Bell((V-.988)/.026)*Bell(Front/.221);
    return {C,H*BlendAt(V*32.)*BlendAt((1.-V)*18.)-.67*Tuck};
}

FColor Signature(double U,double V) const
{
    const auto& L=Looks[Persona-1];
    const FColor Main=HexColour(L.Top),Side=HexColour(L.Side),Edge=HexColour(L.Edge);
    const double X=(U-.5)*4.,Back=std::abs(X),Front=2.-Back;
    const double SideMark=std::abs(Back-1.);
    FColor C=Main;
    switch(Persona){
        case 1: return Main; // Dressed with the matching height field below.
        case 2:{
            const double Arch=.55+.34*std::min(Back,Front);
            C=Mix(Side,Main,1.-.73*Bell(SideMark/.18));
            if(V>Arch) C=Mix(HexColour(0xa7e2fa),Edge,(V-Arch)*9.);
            break;
        }
        case 3: case 4:{
            C=Mix(Main,Side,.37*Bell(SideMark/.18)+.2*Bell((V-.16)/.065));
            if(Front<.4 && std::abs(V-.78-Front*.46)<.05) C=Side;
            if(V>.935 && Front<.32) C=HexColour(L.Skin);
            if(Front<.045 && V>.68 && V<.9) C=HexColour(0x939fab);
            if(Persona==4 && Front<.028 && std::sin(37.*V)>.4) C=HexColour(0x74808b);
            if(Persona==4 && V<.052) C=Front<.2?HexColour(0xffb52b):HexColour(0x392121);
            if(V>.84 && Back<1.08 && V<.88) C=Mix(Side,Main,.28);
            break;
        }
        case 5:{
            const double Glint=std::sin(U*851.+V*319.)*std::cos(U*176.+V*634.);
            C=Mix(Side,Main,.78+.2*std::sin(7.*X)+.12*std::cos(V*6.));
            if(Glint>.77) C=Edge;
            if(V<.104 || (V>.22 && V<.287)) C=Mix(Edge,HexColour(0xc5c5e5),.5+.4*std::cos(X*40.));
            const double Neck=.696+.21*std::min(Front,Back);
            if(V>Neck && std::abs(std::min(Front,Back)-.52)>.079) C=V<Neck+.03?Edge:HexColour(L.Skin);
            break;
        }
        case 6:{
            C=Mix(Side,Main,1.32*V);
            const double Chevron=V-.29*std::min(Back,Front);
            if(Chevron>.325 && Chevron<.482) C=Side;
            if(std::abs(Chevron-.53)<.03 || std::abs(Chevron-.625)<.015) C=Edge;
            if(SideMark<.11 || V<.048) C=Side;
            break;
        }
        case 7:{
            const double Z=V+.43*X;
            C=Mix(Side,Main,Sat(.62+.32*std::cos(X*7.)));
            if((Z>.52&&Z<.64)||(Z>.69&&Z<.735)||SideMark<.036) C=Edge;
            if(V>.89) C=Side;
            break;
        }
        case 8:{
            const double Ridge=.62-.21*std::abs(std::sin(6.*X+.37))+.069*std::cos(14.*X);
            C=V>Ridge?Main:(V>Ridge-.07?Edge:Mix(Side,Main,V*.84));
            if(V>.893 || V<.05) C=Edge;
            break;
        }
    }
    return C;
}

#include "DrivJacket.inl"

void DressPersona(const FDrivMotion& Clip,TArray<FVector2D>* UV,TArray<FColor>* Swatches,TArray<int32>* Faces,TArray<FVector>* P,TArray<FVector>* N)
{
    const auto& L=Looks[Persona-1];
    const FColor Skin=HexColour(L.Skin),Main=HexColour(L.Top),Side=HexColour(L.Side),
                 Edge=HexColour(L.Edge),Pants=HexColour(L.Pants),Feet=HexColour(L.Shoes);
    const auto ID=[&](int32 I){return int32(Clip.Index(I));};
    auto& C=Swatches[0];
    auto Dye=[&](int32 Start,int32 End,FColor Tint){
        for(int32 I=Start;I<End;++I) C[ID(I)]=Tint;
    };
    // Keep the sampled head vertices as bone anchors. Hide only their draw indices.
    if(Persona<=5){
        TArray<int32> Kept;
        Kept.Reserve(Faces[0].Num());
        for(int32 I=0;I<Faces[0].Num();++I){
            if(I>=55050 && I<86898 && (Persona==1||Persona==3||Persona==4||
                (I>=61992 && I<62574)||I>=63264)) continue;
            Kept.Add(Faces[0][I]);
        }
        Faces[0]=std::move(Kept);
    }
    std::vector<bool> Used(Clip.Shirt,false);
    auto Complexion=[&](int32 Start,int32 End){
        for(int32 J=Start;J<End;++J){
            const int32 I=ID(J);
            if(Used[I]) continue;
            Used[I]=true;
            const uint8* Original=Clip.RGB+I*3;
            if(Original[0]>142 && Original[1]>83 && Original[0]>Original[1]*1.18 && Original[2]>63)
                C[I]=Dim(Skin,double(Original[0])/226.);
        }
    };
    Complexion(55050,63846); Complexion(96450,96774);
    Dye(56898,58614,HexColour(L.Hair));
    if(Persona>=6){
        for(int32 J=65718;J<86898;++J){
            const int32 I=ID(J);
            const uint8* Org=Clip.RGB+I*3;
            if(Org[0]>155 && Org[1]<112) C[I]=Edge;
            else C[I]=Org[1]<54?Dim(Side,.73):Dim(Main,.38+.62*Org[1]/224.);
        }
        for(int32 J=63846;J<65502;++J){
            const int32 I=ID(J);
            const double Z=.01*FDrivMotion::Coord(Clip.Samples+9*I+4);
            C[I]=Mix(Side,Edge,.15+Bell((Z-148.1)/1.35));
        }
        Dye(65502,65718,Side);
    }
    Jacket[0].clear(); Jacket[1].clear(); Relief.clear(); OpenJacket=0.;
    SkinGrid.clear(); CollarBlend.clear(); LeatherCm.clear(); BodySurface.clear(); LeatherSleeves.clear(); ArmTone.clear(); AnatomyBias.clear(); UpperArms.clear();
    const bool Toon=Persona==3 || Persona==4;
    const bool Suit=Persona==2 || Persona==6;
    Dye(93378,96450,Pants);
    if(Persona==1){
        for(int32 R=0;R<=16;++R) for(int32 Q=0;Q<32;++Q){
            const int32 I=ID(93378+6*(32*std::min(15,R)+Q)+(R==16?2:0));
            const double Y=std::abs(std::sin(Q*6.28318530718/32.));
            UV[0][I]=FVector2D(Q/32.,R/16.);
            C[I]=Mix(HexColour(0x110f1f),HexColour(0x343a53),.14+.32*Y+.14*std::cos(7.*Y));
            C[I].A=96;
        }
        for(int32 R=0;R<=3;++R) for(int32 Q=0;Q<18;++Q){
            const int32 I=ID(96450+6*(18*std::min(2,R)+Q)+(R==3?2:0));
            const double Jaw=std::cos(Q*6.28318530718/18.);
            C[I]=Mix(HexColour(0x874133),Skin,.75-.27*Jaw-.18*(R==2));
            C[I].A=128;
            UV[0][I]=FVector2D(4.+Q/18.,.27+.31*R/3.);
            // When the collar opens, match the trapezius at the root of the neck.
            const double Tendon=Bell((std::abs(Q-9.)-6.-.44*R)/1.17);
            if(R<2) NeckRings[R][Q]=I;
            const double NeckLight=.90-.037*R-.186*BlendAt(Jaw)*(.67+.11*R)+.054*Tendon
                -.056*Bell((std::abs(Q-9.)-4.6+.44*R)/1.21);
            Jacket[0].push_back({I,C[I],Dim(HexColour(0xd99379),NeckLight),.15f});
            AnatomyBias.push_back({I,float(-.55*R/3.-1.24*Bell(R/.92)*BlendAt((Jaw-.3)*2.)+.26*Bell((std::abs(Q-9)-6.)/1.)),0.f});
        }
    }
    for(int32 S=0;S<2;++S){
        const int32 Shoe=86898+3240*S,Leg=96774+10938*S,Arm=102054+10938*S,Glove=Arm+3456;
        Dye(Shoe,Shoe+3240,Feet);
        Dye(Shoe+720,Shoe+1392,Dim(Feet,.49));
        if(!Toon) Dye(Shoe+2232,Shoe+2292,Edge);
        for(int32 R=0;R<=40;++R) for(int32 Q=0;Q<22;++Q){
            const int32 I=ID(Leg+6*(22*std::min(39,R)+Q)+(R==40?2:0));
            const double Y=std::abs(std::sin(Q*6.2831853/22.));
            FColor K=R<=9?Pants:(R<27?Skin:Edge);
            if(Persona==1 && R>=27) K=R<29?Side:Pants;
            if(Persona==5 && R>=27) K=R<30?Main:Edge;
            if(Persona>=7 && R==9) K=Edge;
            if(Toon) K=R<36?Pants:HexColour(0xf9f5ec);
            if(Suit) K=R>24?Edge:(Y>.9?Mix(Pants,Side,.37):Pants);
            C[I]=Dim(K,.965+.035*Y);
            if(Persona==1){
                UV[0][I]=FVector2D(Q/22.,R/40.);
                const double A=Q*6.28318530718/22.,Outer=(S?-1.:1.)*std::sin(A),Front=-std::cos(A);
                const double Quad=Bell((R-6.)/4.)*(.38+.4*Outer+.53*Front);
                const double Shin=Bell((R-24.)/3.)*Bell((Front+.49)/.6);
                const double Knee=Bell((R-17.5)/2.1)*BlendAt((Front-.35)*1.6);
                const double Raised=.79*Quad+.68*Shin+.36*Knee;
                AnatomyBias.push_back({I,float(Raised),0.f});
                if(R<=9){
                    C[I]=Mix(HexColour(0x10101e),HexColour(0x3a4059),.22+.28*Outer+.13*Front+.14*Quad);
                    if(Outer>.78)C[I]=HexColour(0x141422);
                    if(R==6||R==7)C[I]=HexColour(0x701327);
                    if(R==8)C[I]=HexColour(0x15111d);
                    if(R==9)C[I]=HexColour(0x15121b);
                }else if(R<27){
                    C[I]=Mix(HexColour(0x9c4937),HexColour(0xffba8b),.61+.18*Front+.126*Outer+.13*Raised-.19*Bell((R-10.)/1.4));
                }else{
                    C[I]=Mix(HexColour(0x141222),HexColour(0x394058),.33+.24*Outer+.22*Front);
                    if(R==27||R==28) C[I]=HexColour(0x951a25);
                    if(R==30||R==31) C[I]=HexColour(0xf72d1b);
                    if(R==33) C[I]=HexColour(0xffd89a);
                }
                C[I].A=R>9&&R<27?128:96;
            }
        }
        for(int32 R=0;R<=32;++R) for(int32 Q=0;Q<18;++Q){
            const int32 I=ID(Arm+6*(18*std::min(31,R)+Q)+(R==32?2:0));
            FColor Sleeve=R>=15?Skin:Main;
            if(Persona==1){
                UV[0][I]=FVector2D(4.+Q/18.,R/32.);
                if(R<=28){
                    const double A=Q*6.28318530718/18.;
                    const double Outer=(S?-1.:1.)*std::sin(A),Front=-std::cos(A);
                    const double Fold=std::cos((R-11.)*.93+Front*2.)*Bell((R-14.)/5.);
                    const double Shoulder=Bell((R-4.)/3.15);
                    const double Biceps=Bell((R-10.)/6.)*(.57+.43*Front);
                    const double Forearm=Bell((R-24.3)/1.83);
                    const double ShapeCm=1.21*Shoulder+.76*Biceps+.56*Forearm;
                    AnatomyBias.push_back({I,float(ShapeCm),0.f});
                    Sleeve=Mix(HexColour(0x4c0d1f),HexColour(0xea321e),.47+.243*Outer+.11*Front+.12*Fold+.058*Shoulder+.128*std::cos(A*4.-.5*R));
                    if(R<=7){
                        const double Raglan=R-(1.32+2.18*(1.-Outer)+.77*Front);
                        const double Beam=std::cos(A+.125*R);
                        Sleeve=Mix(Sleeve,HexColour(0x641021),.75*Bell(Raglan/1.29));
                        Sleeve=Mix(Sleeve,HexColour(0xf54629),.68*Bell((Raglan-1.6)/.90));
                        Sleeve=Mix(Sleeve,HexColour(0x5a0c1b),.41*Bell((Beam+.35)/.21));
                    }
                    if(R>=9&&R<=16){
                        constexpr uint32 Bands[]={0x7b1320,0x4c0c1c,0x251325,0x171426,0x1a1723,0x641322,0x811223,0x9a181d};
                        Sleeve=Dim(HexColour(Bands[R-9]),.84+.145*Outer);
                    }
                    if(R>=20&&R<=27&&Outer>.64)
                        Sleeve=Mix(Sleeve,HexColour(0x281323),.72);
                    if(R==27||R==28) Sleeve=HexColour(R==27?0x251525:0x10101c);
                    const float At=float(.44+.445*R/28.);
                    // Suppress the short-sleeve cuff rings in the base animation on bare skin.
                    if(R>=7 && R<=17){
                        const double Along=(R-6.)/12.;
                        UpperArms.push_back({I,ID(Arm+6*(18*6+Q)),ID(Arm+6*(18*18+Q)),float(Along),At});
                    }
                    // Three heads of the deltoid taper towards the lateral insertion.
                    // Q=9 faces the crook of either elbow on this rig.
                    const double Fwd=-Front;
                    const double Out=BlendAt(.32+1.27*Outer);
                    const double Tip=8.92-3.14*std::abs(Fwd)-.68*Fwd;
                    const double ShoulderMass=Bell((R-4.6)/2.71)*Out;
                    const double Anterior=Bell((Fwd-.6+.052*(R-4.))/.43)*Out*Bell((R-4.84)/2.33);
                    const double EdgeLine=Bell((R-Tip)/1.27)*Out;
                    const double Flute=Bell((Fwd-.28+.09*(R-5.))/.231)*ShoulderMass;
                    // The two upper arm volumes pass one another on the outer face.
                    const double ArmBase=Bell((R-11.4)/4.16);
                    const double Flex=Bell((R-12.3)/4.23)*BlendAt((Fwd-.044)*1.4);
                    const double LongHead=Bell((R-11.86)/4.65)*BlendAt((.097-Fwd)*1.98);
                    const double Lateral=Bell((R-10.3)/3.7)*Bell((Fwd+.33-.038*(R-10.))/.39)*Out;
                    const double Channel=Bell((Fwd-.199+.033*(R-11.))/.305)*ArmBase*Out;
                    const double Brachial=Bell((R-15.2)/3.41)*Bell((Fwd-.189)/.387)*Out;
                    const double Tendon=Bell((R-17.9)/1.69)*BlendAt((Fwd-.081)*1.77);
                    // Carry the radius diagonally from above the joint to the thumb.
                    const double Crook=Bell((R-20.6-.98*Outer)/1.14)*BlendAt((Fwd-.47)*2.41);
                    const double Point=Bell((R-21.75)/1.38)*BlendAt((-Fwd-.34)*1.82);
                    const double Radius=Bell((R-23.)/3.61)*Bell((Fwd-.55+.119*(R-23.))/.411)*Out;
                    const double Extensor=Bell((R-24.)/2.56)*Bell((Fwd+.34+.096*(R-24.))/.45)*Out;
                    const double Split=Bell((R-24.)/2.74)*Bell((Fwd-.08+.126*(R-24.))/.225)*Out;
                    const double Pit=Bell((R-5.9)/3.1)*BlendAt(-Outer+.14);
                    const double Shaft=Bell((R-21.)/3.52);
                    const double Hollow=Bell((Fwd+.398-.14*(R-14.))/.34)*Out*Bell((R-15.)/3.1);
                    const double Elbow=Bell((Fwd+.63)/.29)*Out*Bell((R-20.3)/1.38);
                    const double Notch=Bell((Fwd-.597+.074*(R-15.))/.242)*Bell((R-16.)/2.96)*Out;
                    const double Rise=-.29*Notch-.28*Hollow+.27*Elbow+.71*ShoulderMass+.7*Anterior-.36*EdgeLine-.24*Flute
                        +.069*ArmBase+1.79*Flex+.8*LongHead+.75*Lateral-.34*Channel+.72*Brachial-.42*Tendon
                        +.42*Shaft+.41*Point-.27*Crook+.81*Radius+.72*Extensor-.33*Split;
                    const double Tint=.556-.201*Notch-.221*Hollow-.133*Elbow+.074*Fwd+.043*Outer+.138*ShoulderMass+.114*Anterior
                        -.317*EdgeLine-.17*Flute+.245*Flex+.039*LongHead+.106*Lateral-.331*Channel
                        +.122*Brachial-.26*Tendon-.286*Crook+.198*Radius+.151*Extensor-.285*Split
                        -.33*Pit-.27*Bell((R-28.)/1.2);
                    FColor Flesh=Mix(HexColour(0x863a34),HexColour(0xffb99a),Tint);
                    const double Vein=Bell((R-24.)/3.)*Bell((Outer-.65-.22*std::cos(.97*R))/.16)*BlendAt(Fwd+.15);
                    Flesh=Mix(Flesh,HexColour(0x8b8585),.124*Vein);
                    Flesh=Mix(Flesh,HexColour(0xc35641),.29*Point+.09*Shaft);
                    auto Node=[&](int32 Row,int32 U){return ID(Arm+6*(18*Row+(U+18)%18));};
                    ArmTone.push_back({I,Node(R,Q-1),Node(R,Q+1),Node(std::max(0,R-1),Q),
                        Node(R+1,Q),Node(std::max(0,R-1),Q-1),Node(std::max(0,R-1),Q+1),
                        Node(R+1,Q-1),Node(R+1,Q+1),float(Rise),At});

                    Jacket[0].push_back({I,Sleeve,Flesh,At});
                    LeatherSleeves.push_back({I,float(.71+.28*Fold+.24*Shoulder+.23*std::cos(2.47*R+.63*std::sin(A*3.))*Bell((R-20.)/3.2)+.26*(R==27)+.18*std::cos(A*3.)*Bell((R-5.)/6.)),At});
                }else Sleeve=HexColour(R==31?0xe93221:0x1a192b);
            }
            if(Persona==2) Sleeve=R<8||R>18?Edge:Main;
            if(Toon) Sleeve=R<12?(R==11?Mix(Main,Side,.63):Main):Skin;
            if(Persona==5) Sleeve=Skin;
            if(Persona==6) Sleeve=R>=17?Side:(R==9||R==12?Edge:Main);
            if(Persona>=7) Sleeve=R>27?Side:(R>14?Skin:(R==12||R==13?Edge:Main));
            C[I]=Sleeve;
            if(Persona==1) C[I].A=96;
        }
        Dye(Glove,Glove+2202,Suit?Edge:(Persona<6?Skin:Side));
        if(Persona==1){
            Dye(Glove,Glove+360,HexColour(0x27263a));
            Dye(Glove+360,Glove+630,HexColour(0x13121e));
            Dye(Glove+630,Glove+1782,HexColour(0x201f30));
            Dye(Glove+1782,Glove+2142,HexColour(0xa8211d));
            Dye(Glove+2142,Glove+2202,HexColour(0xffdc91));
            Dye(Shoe,Shoe+1392,HexColour(0x171527));
            for(int32 R=0;R<=10;++R)for(int32 Q=0;Q<14;++Q){
                const int32 I=ID(Shoe+1392+6*(14*std::min(9,R)+Q)+(R==10?2:0));
                C[I]=Mix(HexColour(0x681124),HexColour(0xf4371f),.71+.24*std::cos(Q*6.28318530718/14.));
                if(R<3||R==6)C[I]=HexColour(0x261929);
            }
            Dye(Shoe+2232,Shoe+2292,HexColour(0xffdb9c));
            Dye(Shoe+2292,Shoe+2532,HexColour(0x191626));
            Dye(Shoe+2532,Shoe+2700,HexColour(0xf83921));
            Dye(Shoe+2700,Shoe+3240,HexColour(0x292132));
            for(int32 J=Glove;J<Glove+2202;++J) C[ID(J)].A=J<Glove+2142?96:192;
            for(int32 J=Shoe;J<Shoe+3240;++J) C[ID(J)].A=J>=Shoe+2232&&J<Shoe+2292?192:160;
        }
        if(Persona>=6) Dye(Glove+1782,Glove+2142,Main);
    }
    // Reuse the subdivided triangles as a regular grid for smooth lighting.
    if(Persona==1){
        constexpr int32 Cols=128,Rows=88;
        if(Faces[1].Num()==Cols*Rows*6){
            const auto& Grid=Faces[1];
            // Preserve the two UV endpoints. The front normal is continuous.
            SkinGrid.resize((Cols+1)*(Rows+1));
            CollarBlend.resize((Cols+1)*(Rows+1));
            for(int32 R=0;R<=Rows;++R)for(int32 Q=0;Q<=Cols;++Q){
                const int32 K=(std::min(R,Rows-1)*Cols+std::min(Q,Cols-1))*6;
                const int32 I=Grid[K+(R<Rows?(Q<Cols?0:1):(Q<Cols?2:4))];
                SkinGrid[R*129+Q]=I;
                CollarBlend[I]=float(BlendAt((R-65.)/23.));
            }
            for(int32 R=1;R<Rows;++R) for(int32 Q=1;Q<Cols;++Q){
                const int32 K=(R*Cols+Q)*6;
                BodySurface.push_back({Grid[K],Grid[K-6],Grid[K+1],Grid[K-Cols*6],Grid[K+2],0.f});
            }
        }
    }
    for(int32 I=0;I<Swatches[1].Num();++I){
#ifdef DRIV_KIT_EXTERNAL
        const double U=UV[1][I].x,V=1.-UV[1][I].y;
#else
        const double U=UV[1][I].X,V=1.-UV[1][I].Y;
#endif
        const double Back=std::abs((U-.5)*4.), Front=2.-Back;
        if(Persona==1){
            // Skin follows the exact moving zipper seam as it opens, then the sleeves.
            // Unwrap muscle shading separately from the head and bibs.
            UV[1][I]=FVector2D(U+2.,1.-V);
            const double At=.065+.36*Front/2.+.37*(1.-V);
            // Define the sternum, collar and pectoral planes in the moving skin grid.
            const auto MusclePlane=[](double T){return std::exp(-T*T*T*T);};
            const double ChestEdge=.565+.25*(Front-.202)*(Front-.202)+.064*BlendAt((Front-.38)*4.);
            const double UnderPec=Bell((V-ChestEdge)/.024)*MusclePlane((Front-.283)/.278);
            const double Sternum=Bell(Front/.047)*Bell((V-.664)/.156);
            const double Pec=MusclePlane((Front-.296)/.277)*MusclePlane((V-ChestEdge-.135)/.131);
            const double ArmPit=Bell((Front-.65+.48*(V-.65))/.115)*Bell((V-.666)/.138);
            const double CollarCurve=(V-.84-.042*BlendAt(Front*2.8)+.046*BlendAt((Front-.52)*3.))/.029;
            const double CollarEdge=Bell(CollarCurve)*MusclePlane(Front/.656);
            const double CollarDip=Bell(CollarCurve+.99)*MusclePlane(Front/.656);
            const double Throat=Bell((V-.952)/.069)*Bell(Front/.42);
            // Slight offset between the tendinous intersections either side of the midline.
            const double HipLine=.262+.062*Bell((V-.392)/.157);
            const double FlankCut=Bell((Front-HipLine)/.069)*Bell((V-.323)/.236);
            const double Midline=Bell(Front/.031)*Bell((V-.336)/.23);
            const double Belly=Bell(Front/.053)*Bell((V-.202)/.022);
            const double Stagger=(U<.5?1.:-1.)*BlendAt(Front/.12);
            double SixPack=0.,Inscription=0.;
            for(int32 Band=0;Band<3;++Band){
                const double HeightAt=.481-.113*Band+.007*Stagger*(Band==1?-1.:1.)
                    -(.126-.055*Band)*(Front-.15);
                const double Island=MusclePlane((Front-.157+.006*Band)/(.144-.007*Band));
                SixPack+=Island*Bell((V-HeightAt)/.052);
                Inscription+=Island*Bell((V-HeightAt+.055)/.021);
            }
            const double Oblique=Bell((Front-.39-.67*(V-.19))/.161)*Bell((V-.301)/.17);
            const double HipCut=Bell((V-.043-.314*Front)/.029)*Bell((Front-.525)/.27);
            const double Serratus=Bell((Front-.59)/.182)*Bell((V-.471)/.114)*std::sin((V-.315*Front)*64.);
            // The trapezius fans out over the shoulder and runs down to the lower thoracic spine.
            const double Spine=Bell(Back/.048)*Bell((V-.562)/.397);
            const double TrapEdge=.075+.707*BlendAt((V-.419)*1.875)-.62*BlendAt((V-.779)*5.4);
            const double Trap=MusclePlane(Back/(.048+TrapEdge))*Bell((V-.712)/.237);
            const double TrapCut=Bell((Back-TrapEdge)/.089)*Bell((V-.663)/.22);
            const double Scapula=.585+.235*Back;
            const double Blade=Bell((Back-.579)/.201)*Bell((V-Scapula)/.097);
            const double BladeCut=Bell((Back-.554)/.223)*Bell((V-Scapula+.113)/.054);
            const double Dorsi=Bell((Back-.583-.76*(V-.46))/.292)*Bell((V-.492)/.216);
            const double DorsiCut=Bell((Back-.279-.42*(V-.46))/.075)*Bell((V-.404)/.187);
            const double Erectors=Bell((Back-.143-.139*(V-.36))/.101)*Bell((V-.365)/.29);
            const double LowerBack=Bell((Back-.25)/.081)*Bell((V-.104)/.041);
            const double CapEdge=Bell((V-.855+.142*Back)/.042)*Bell((Back-.476)/.256);
            const double Rake=Bell((V-.228-.371*Back)/.044)*Bell((Back-.615)/.228);
            const double Lumbar=Bell((V-.026-.277*Back)/.049)*Bell((Back-.416)/.325);
            const double Rhomboid=Bell((Back-.267-.429*(V-.644))/.109)*Bell((V-.678)/.149);
            const double Shoulder=Bell((Back-.692)/.182)*Bell((V-.787)/.155);
            const double PectoralFan=Bell((Front-.291)/.154)*Bell((V-.677-.14*(Front-.25))/.093);
            const double H=(1.96*Pec+.57*PectoralFan+.52*Rhomboid+.53*Shoulder-.33*UnderPec-.28*Sternum+.34*CollarEdge-.20*ArmPit
                +.94*SixPack-.18*Inscription-.25*Midline-.25*FlankCut-.28*Belly
                +.91*Oblique-.21*HipCut+.155*Serratus
                +1.51*Trap-.16*TrapCut-.65*Spine+1.28*Blade-.075*BladeCut-.25*CapEdge-.31*Rake
                +1.86*Dorsi-.14*DorsiCut+1.06*Erectors-.17*LowerBack+.22*Rhomboid)
                *BlendAt(V*9.)*BlendAt((1.-V)*10.)-.73*Bell((V-.988)/.028);
            const FLeather JacketPiece=Leather(Back,V);
            Swatches[1][I]=JacketPiece.Dye;
            Swatches[1][I].A=96;
            LeatherCm.push_back(float(JacketPiece.Raised));
            
            // Warm blood flow across the shoulders and chest, cooler occlusion beneath each overhang.
            const double Warmth=.42*Bell((V-.714)/.24)+.29*Oblique+.32*Dorsi+.22*Erectors;
            const double Light=.415*Pec+.55*CollarEdge+.33*SixPack+.26*Oblique+.235*Serratus
                +.35*Blade+.318*Dorsi+.286*Trap+.32*Erectors+.28*Shoulder+.19*PectoralFan;
            const double Depth=.56*Throat+.55*UnderPec+.38*CollarDip+.32*Sternum+.47*ArmPit
                +.25*FlankCut+.23*Midline+.41*Inscription+.66*Belly+.26*HipCut
                +.44*Spine+.33*TrapCut+.31*BladeCut+.33*DorsiCut+.134*LowerBack
                +.29*CapEdge+.38*Rake+.28*Lumbar+.355*Rhomboid;
            FColor Chest=Mix(HexColour(0xd4947b),HexColour(0xb76751),Sat(Warmth));
            Chest=Mix(Chest,HexColour(0xffc098),Sat(Light));
            Chest=Mix(Chest,HexColour(0x6d3435),Sat(Depth));
            Chest=Mix(Chest,HexColour(0xbc7361),.47*BlendAt((V-.884)*9.)*(1.-.53*Bell(Front/.4)));
            Jacket[1].push_back({I,Swatches[1][I],Chest,float(At)});
            Relief.push_back({I,float(H),float(At)});
        } else if(Toon){
            double H=(Persona==3?8.1:9.4)*Bell(Front/.76)*Bell((V-.323)/.34)
                +2.4*Bell(Back/.9)*Bell((V-.47)/.39);
            Relief.push_back({I,float(H*BlendAt(V*11.)*BlendAt((1.-V)*7.)),0.f});
        }
    }
    if(Persona==1 && !SkinGrid.empty()){
        // Match the tone of each side of the junction to the same neck ring.
        for(int32 Q=0;Q<=128;++Q){
            const double K=Q*18./128.;
            const int32 FirstRing=int32(K)%18, R=(FirstRing+1)%18;
            const FColor NeckColour=Mix(Jacket[0][18+FirstRing].Skin,Jacket[0][18+R].Skin,K-int32(K));
            for(int32 J=66;J<=88;++J){
                const int32 I=SkinGrid[J*129+Q];
                auto& D=Jacket[1][I].Skin;
                const double Fade=CollarBlend[I];
                D=Mix(D,NeckColour,Fade);
            }
        }
    }
    CutTrim(Clip,UV,Swatches,Faces,P,N);
}

void ChangeJacket(double Watts,TArray<FColor>* Swatches,double Dt){
    if(Persona!=1 || !Enabled) return;
    const double Next=std::clamp(OpenJacket+(Watts>250.?1.:-1.)*std::max(0.,Dt)*2.0,0.,1.);
    if(Next==OpenJacket) return;
    OpenJacket=Next;
    for(int32 I=0;I<2;++I) for(const FReveal& Mark:Jacket[I]){
        const double Ratio=BlendAt((Next-Mark.At)*11.);
        auto& Dye=Swatches[I][Mark.Index];
        Dye=Mix(Mark.Cloth,Mark.Skin,Ratio);
        Dye.A=Mark.Cloth.A==128?128:uint8(96+int32(32.*Ratio+.5));
    }
}
void Sculpt(TArray<FVector>* P,TArray<FVector>* N) const{
    if(Persona==1) for(const auto& B:AnatomyBias)
        P[0][B.Index]=P[0][B.Index]+N[0][B.Index]*B.HeightCm;
    if(Persona==1 && OpenJacket<1.) for(const auto& Arm:LeatherSleeves)
        P[0][Arm.Index]=P[0][Arm.Index]+N[0][Arm.Index]*(Arm.HeightCm*(1.-BlendAt((OpenJacket-Arm.At)*11.)));
    if(Persona==1 && OpenJacket>.46) for(const FArmPatch& V:UpperArms){
        const double Fade=BlendAt((OpenJacket-V.At)*11.);
        const double A=V.Along;
        const FVector SurfaceNormal=(N[0][V.A]*(1.-A)+N[0][V.B]*A).GetSafeNormal();
        const FVector SkinPoint=P[0][V.A]*(1.-A)+P[0][V.B]*A+SurfaceNormal*(.03*std::sin(A*3.14159265));
        P[0][V.I]=P[0][V.I]*(1.-Fade)+SkinPoint*Fade;
        N[0][V.I]=(N[0][V.I]*(1.-Fade)+SurfaceNormal*Fade).GetSafeNormal();
    }
    if(Persona==1 && OpenJacket>.44){
        for(const auto& T:ArmTone){
            P[0][T.Index]=P[0][T.Index]+N[0][T.Index]*(T.HeightCm*BlendAt((OpenJacket-T.At)*11.));
        }
        // Recompute a continuous tangent frame across every ring after steering
        // and the sleeve-to-skin blend. Keep the original normals under leather.
        for(const auto& T:ArmTone){
            const double W=.93*BlendAt((OpenJacket-T.At)*11.);
            if(W<=0.) continue;
            const FVector D1=P[0][T.DR]-P[0][T.UL],D2=P[0][T.UR]-P[0][T.DL];
            const FVector Around=P[0][T.Next]-P[0][T.Prev]+(D1+D2)*.44;
            const FVector Along=P[0][T.Below]-P[0][T.Above]+(D1-D2)*.44;
            const FVector Cross=FVector::CrossProduct(Around,Along).GetSafeNormal();
            FVector& Original=N[0][T.Index];
            Original=(Original*(1.-W)+Cross*(FVector::DotProduct(Original,Cross)<0.?-W:W)).GetSafeNormal();
        }
    }

    for(const FRelief& Part:Relief){
        const double Progress=Persona==1?BlendAt((OpenJacket-Part.At)*11.):1.;
        const double Fold=Progress*(1.-Progress)*5.;
        const double Cloth=Persona==1?LeatherCm[Part.Index]*(1.-Progress):0.;
        P[1][Part.Index]=P[1][Part.Index]+N[1][Part.Index]*(Part.HeightCm*Progress+Fold+Cloth);
    }
    const double Bare=Persona==1?BlendAt((OpenJacket-.43)*2.72):0.;
    if(Bare>0. && !SkinGrid.empty()){
        // Ease the last rings into the animated neck. Tangents are taken
        // from both surfaces each frame rather than a fixed reference pose.
        const auto At=[&](int32 R,int32 Q){return SkinGrid[R*129+Q];};
        for(int32 Q=0;Q<=128;++Q){
            const double K=Q*18./128.;
            const int32 L=int32(K)%18,M=(L+1)%18;
            const auto NeckAt=[&](const TArray<FVector>& A,int32 R){
                return A[NeckRings[R][L]]*(1.-(K-int32(K)))+A[NeckRings[R][M]]*(K-int32(K));
            };
            const FVector Start=P[1][At(65,Q)];
            const FVector Root=NeckAt(P[0],0),Top=NeckAt(P[0],1);
            const FVector Outward=NeckAt(N[0],1).GetSafeNormal();
            const FVector Tangent=(Top-Root).GetSafeNormal();
            const FVector End=Top-Outward*.12;
            const double Span=(End-Start).Size();
            const FVector From=(Start-P[1][At(62,Q)]).GetSafeNormal()*(Span*.49);
            const FVector To=Tangent*std::min(3.4,Span*.28);
            const FVector Delta=End-Start;
            const double Width=1.0+.41*Bell((std::abs(Q-64.)-33.)/15.);
            for(int32 R=66;R<=88;++R){
                const int32 I=At(R,Q);
                const double U=(R-65.)/23.,V=1.-U;
                const FVector Curve=Start+Delta*(U*U*(3.-2.*U))+From*(3.*U*V*V)-To*(3.*U*U*V)
                    +Outward*(Width*16.*U*U*V*V);
                P[1][I]=P[1][I]*(1.-Bare)+Curve*Bare;
            }
            const int32 Last=At(88,Q);
            N[1][Last]=(N[1][Last]*(1.-Bare)+Outward*Bare).GetSafeNormal();
        }
        // The base of the low-resolution neck is now hidden under the blend.
        for(int32 I:NeckRings[0]) P[0][I]=P[0][I]-N[0][I]*(1.15*Bare);
    }
    if(Persona==1) for(const auto& S:BodySurface){
        FVector& Normal=N[1][S.I];
        const FVector Cross=FVector::CrossProduct(P[1][S.Right]-P[1][S.Left],
            P[1][S.Upper]-P[1][S.Lower]).GetSafeNormal();
        const double Gain=.95+Bare*(2.7+5.*CollarBlend[S.I]);
        Normal=(Normal+Cross*(FVector::DotProduct(Cross,Normal)<0.?-Gain:Gain)).GetSafeNormal();
    }
    if(Bare>0. && !SkinGrid.empty())for(int32 R=1;R<88;++R){
        const int32 I=R*129;
        const FVector Middle=(N[1][SkinGrid[I+1]]+N[1][SkinGrid[I+127]]).GetSafeNormal();
        for(int32 Q:{0,128}){
            FVector& V=N[1][SkinGrid[I+Q]];
            V=(V*(1.-Bare)+Middle*Bare).GetSafeNormal();
        }
    }
    // The shoulder rolls with the bars. Use a shared moving normal field near
    // the cap where the separate torso and arm meshes meet, retaining the
    // underarm crease and the sharper lateral insertion below the deltoid.
    if(Bare>0. && !SkinGrid.empty() && ArmTone.size()==2*29*18)for(int32 S=0;S<2;++S){
        auto ArmIndex=[&](int32 R,int32 Q){return ArmTone[(S*29+R)*18+Q].Index;};
        const FVector Hub=(P[0][ArmIndex(4,0)]+P[0][ArmIndex(4,9)]
            +P[0][ArmIndex(6,0)]+P[0][ArmIndex(6,9)])*.25+FVector(0.,S?-1.2:1.2,0.);
        auto DeltoidNormal=[&](int32 J,int32 I){
            const FVector D=P[J][I]-Hub;
            const double Weight=.82*Bare*BlendAt((D.Z+5.4)/6.4)*BlendAt((155.-FVector::DotProduct(D,D))/77.)
                *BlendAt((std::abs(P[J][I].Y)-8.)*.19);
            if(Weight<.001)return;
            const FVector Guide=FVector(D.X,D.Y*.84,D.Z*1.08).GetSafeNormal();
            if(FVector::DotProduct(Guide,N[J][I])<-.2)return;
            N[J][I]=(N[J][I]*(1.-Weight)+Guide*Weight).GetSafeNormal();
        };
        for(int32 R=0;R<=8;++R)for(int32 Q=0;Q<18;++Q)DeltoidNormal(0,ArmIndex(R,Q));
        for(int32 R=42;R<=77;++R)for(int32 Q=10+64*S;Q<=54+64*S;++Q)DeltoidNormal(1,SkinGrid[R*129+Q]);
    }
    PoseContour(P[0],N[0]);
    if(Persona==1) PoseTrim(P,N);
}

