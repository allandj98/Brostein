// Oslo SL18. Local coordinates in cm from top of rail. Pitch lengths
// 799, 680, 458, 680, 799 including half of each 54 cm articulation.
// Each end of the bellows also has an inset flexible overlap for curves.
static void MakeOsloTram(DrivScenery::FBatch& Batch,int32 Section,bool UpHill)
{
    using namespace DrivScenery;
    if(Section<0 || Section>4) return;
    const bool Cab=Section==0 || Section==4;
    const bool Bogie=(Section%2)==0;
    const double Sign=Section==4?-1.:1.;
    const double Half=Cab?399.5:(Bogie?229.:340.);
    const double Rear=-Half+27., Front=Cab?248.:Half-27.;
    const auto Pt=[&](double X,double Y,double Z){ return FVector(Sign*X,Sign*Y,Z); };
    const auto Brick=[&](double X,double Y,double Z,double L,double B,double H,FColor C){
        Batch.Box(Pt(X,Y,Z),FVector(L,B,H),C);
    };
    constexpr double Ring=6.283185307179586;
    const FColor Oslo=Paint(0x48b9ed), Sun=Paint(0x87d9f9), DarkBlue=Paint(0x2c97d3), HighBlue=Paint(0x67c9f6);
    const FColor Gasket=Paint(0x0c141d), Black=Paint(0x080e16), Rubber=Paint(0x232932), Iron=Paint(0x485362);
    const FColor Steel=Paint(0x818d98), White=Paint(0xf8fcff), Amber=Paint(0xff9a31), Yellow=Paint(0xffdd34);
    const FColor Roof=Paint(0xa4b4bb), Window=Paint(0x254353), Reflection=Paint(0x608294);
    const FColor Cabin=Paint(0x334455), Finish=Paint(0xb7ccd1), Lamp=Paint(0xdefdff);
    const FColor LED=Paint(0xe3ffad), Red=Paint(0xff344b), Seat=Paint(0x185275);
    // Side elevation. The side face under the inserts is a single continuous
    // shell. The dark window band also wraps around the curved end.
    Brick((Rear+Front)*.5,0,24,Front-Rear,221,22,Rubber);
    Brick((Rear+Front)*.5,0,65,Front-Rear,257,90,DarkBlue);
    Brick((Rear+Front)*.5,0,214,Front-Rear,256,209,Black);
    Brick((Rear+Front)*.5,0,327,Front-Rear,226,22,Roof);
    for(int32 S=-1; S<=1; S+=2)
    {
        const auto Plane=[&](double X,double X2,double Z,double Z2,double Y,FColor C){
            if(S<0) { const double Q=X2; X2=X; X=Q; }
            Batch.Quad(Pt(X,S*Y,Z),Pt(X,S*Y,Z2),Pt(X2,S*Y,Z2),Pt(X2,S*Y,Z),C);
        };
        const auto Fold=[&](double Y,double Z,double NextY,double NextZ,FColor C){
            const double A=S>0?Rear:Front, B=S>0?Front:Rear;
            Batch.Quad(Pt(A,S*Y,Z),Pt(A,S*NextY,NextZ),Pt(B,S*NextY,NextZ),Pt(B,S*Y,Z),C);
        };
        Fold(116,16,130,23,Rubber);
        Fold(130,23,130,36,Iron);
        Fold(130,36,131,41,DarkBlue);
        Fold(131,41,131,104,Oslo);
        Fold(131,104,131,108,HighBlue);
        Fold(131,108,131,110,Black);
        Fold(131,110,131,257,Gasket);
        Fold(131,257,131,260,Iron);
        Fold(131,260,131,309,Gasket);
        Fold(131,309,131,324,Oslo);
        Fold(131,324,128,331,HighBlue);
        Fold(128,331,123,336,Sun);
        Fold(123,336,112,338,Finish);
        const auto Disc=[&](double X,double Y,double Z,double R,FColor C){
            Batch.Pole(Pt(X,S*(Y-.55),Z),Pt(X,S*Y,Z),R,R,C,9,true);
        };
        const auto Pane=[&](double A,double B,int32 Seed){
            const double M=(A+B)*.5, D=B-A;
            Plane(A-2,B+2,114,254,131.1,Black);
            Plane(A,B,118,251,131.23,Window);
            Plane(A,B,126,173,131.29,Cabin);
            Plane(A+2,B-2,172,228,131.31,Paint(0x3e616c));
            Plane(A+2,B-2,227,244,131.34,Iron);
            Plane(A+3,B-3,239,242,131.43,Paint(0x9ea89b));
            // The opposite windows, headrests, rail and ceiling lights are
            // painted behind a pair of stylised sky reflections.
            Plane(M-3,M+3,146,231,131.41,Gasket);
            Plane(A+3,B-3,145,148,131.43,Iron);
            for(int32 K=0; K<2; ++K)
            {
                const double X=A+D*(.06+.48*K);
                Plane(X,X+D*.29,119,148+(K?3.:0.),131.52,Seat);
                Plane(X+2,X+D*.29-2,148,151,131.63,Steel);
            }
            const double PoleX=Seed%2?A+.19*D:B-.19*D;
            Plane(PoleX-1.4,PoleX+1.4,121,241,131.69,Paint(0x9b926a));
            const double U=Seed%2?A+.2*D:A+.48*D;
            const double V=U+.18*D;
            const auto Tilt=[&](double X,double Y,FColor C){
                if(S<0){ const double Q=X; X=Y; Y=Q; }
                Batch.Quad(Pt(X-13,S*131.74,122),Pt(X+7,S*131.74,250),
                    Pt(Y+7,S*131.74,250),Pt(Y-13,S*131.74,122),C);
            };
            Tilt(U,V,Paint(Seed%3?0x45616f:0x4a7388));
            Tilt(V+3,V+5,Reflection);
            Plane(A-3,A-.5,116,253,131.77,Rubber);
            Plane(B+1,B+3,117,253,131.78,Black);
        };
        const auto Door=[&](double X){
            Plane(X-83,X+83,25,263,131.1,Black);
            Plane(X-80,X+80,32,257,131.2,Rubber);
            Plane(X-79,X+79,34,255,131.24,Black);
            Plane(X-77,X+77,253,255,131.4,Yellow);
            Plane(X-79,X+79,34,37,132.44,Yellow);
            Plane(X-80,X+80,28,32,131.5,Steel);
            for(int32 K=-1; K<=1; K+=2)
            {
                const double U=X+K*40;
                Plane(U-32,U+32,46,246,131.42,Window);
                Plane(U-30,U+30,49,85,131.5,Cabin);
                Plane(U-31,U+31,86,96,131.51,Rubber);
                Plane(U-31,U+31,98,155,131.52,Paint(0x2b4551));
                Plane(U-31,U+31,157,233,131.59,Paint(0x43616d));
                Plane(U-13,U-10,45,241,131.71,Steel);
                Plane(U+17,U+20,54,233,131.71,Paint(0xaaa07e));
                Plane(U-32,U+32,120,126,131.8,Black);
                Plane(U-31,U+31,233,236,131.8,Paint(0x9faba3));
                Plane(U-31,U-21,129,232,131.88,Reflection);
                Plane(X+K*4-1,X+K*4+1,39,248,132.08,Yellow);
                Plane(U-4,U+4,131,141,131.95,Black);
                Disc(U,132.5,136,3.1,Paint(0xcaff5c));
            }
            Plane(X-1.7,X+1.7,35,254,132.15,Black);
            Plane(X-7,X+7,267,270,131.8,White);
            Plane(X-3,X+3,263,266,131.8,Amber);
        };
        if(Cab)
        {
            Door(79.);
            Pane(-356,-249,Section);
            Pane(-242,-120,Section+1);
            Pane(-113,-13,Section+2);
            Plane(173,245,117,253,131.25,Window);
            Plane(178,242,121,134,131.34,Rubber);
            Plane(187,203,135,249,131.44,Reflection);
            Plane(211,215,116,255,131.45,Black);
            Plane(169,171,32,311,131.47,Rubber);
            Plane(177,200,89,94,131.48,White);
            Disc(195,132.3,69,3.9,Amber);
            Brick(215,132.*S,281,17,9,11,Black);
            Brick(207,135.*S,281,2,5,6,Steel);
        }
        else if(Bogie)
        {
            for(int32 J=0; J<3; ++J) Pane(-192+130*J,-69+130*J,Section+J);
        }
        else
        {
            Door(-196.);
            Door(196.);
            Pane(-103,-4,Section);
            Pane(4,103,Section+1);
            Plane(-84,84,263,301,132.0,Black);
            Disc(S*196,132.4,288,10,White);
            Plane(S*196-2,S*196+2,282,295,132.49,DarkBlue);
            Plane(S*196-6,S*196+6,285,288,132.49,DarkBlue);
        }
        if(Bogie)
        {
            const double Hub=Cab?-181.:0.;
            Plane(Hub-148,Hub+148,60,61,131.71,Paint(0x1f6895));
            Plane(Hub-149,Hub-148,36,61,131.71,Paint(0x1f6895));
            Plane(Hub+148,Hub+149,36,61,131.71,Paint(0x1f6895));
            Plane(Hub-21,Hub-9,78,83,131.72,Rubber);
            Plane(Hub+9,Hub+21,78,83,131.72,Amber);
            for(int32 K=-1;K<=1;K+=2)
            {
                const double X=Hub+K*90.;
                Batch.Pole(Pt(X,54*S,30),Pt(X,72*S,30),30,30,Iron,16,true);
                Batch.Pole(Pt(X,72*S,30),Pt(X,79*S,30),25,25,Rubber,16,true);
                Batch.Pole(Pt(X,79*S,30),Pt(X,85*S,30),12,12,Steel,10,true);
                Brick(X,91*S,19,39,14,12,Gasket);
            }
            Brick(Hub,S*100,19,213,19,17,Black);
        }
        if(Cab || Bogie)
        {
            const double Mark=Rear+49.;
            for(int32 K=-1; K<=1; K+=2)
            {
                Plane(Mark-17,Mark+17,80+K*6-2,80+K*6+2,131.84,White);
                Plane(Mark+K*6-1.75,Mark+K*6+1.75,62,98,131.87,White);
            }
        }
    }

    // Folded gaiters. A sliding black liner covers the opening in a bend.
    for(int32 End=-1;End<=1;End+=2)
    {
        if(Cab && End==1) continue;
        const double Joint=End*Half;
        Brick(Joint-End*7,0,180,60,224,285,Gasket);
        Brick(Joint-End*20,0,182,40,237,307,Rubber);
        for(int32 K=0; K<5; ++K)
        {
            const double X=Joint-End*(2.7+5.4*K);
            Brick(X,0,182,2.6,250,312,K==4?Gasket:Iron);
            Brick(X,0,182,4.,245,309,Rubber);
        }
    }

    // The windscreen and apron share an elliptical cross section. The upper
    // glass slopes back, while the blue bumper curves into the lower skirt.
    const auto Nose=[&](double Y,double Z,double Raise=0.){
        const double Rim=Z<36?130.:(Z<324?131.:131.-(Z-324)*1.2);
        const double Peak=Z<19?374.+(Z-13)*3.:(Z<35?392.+(Z-19)*.46875:
            (Z<308?399.5-(Z-35)*.21:342.17-(Z-308)*.45));
        const double W=Y/131.;
        return Pt(248.+(Peak-248.)*std::sqrt(FMath::Max(0.,1.-W*W))+Raise,W*Rim,Z);
    };
    const auto Patch=[&](double Y,double B,double Z,double H,double Raise,FColor C){
        Batch.Quad(Nose(Y,Z,Raise),Nose(B,Z,Raise),Nose(B,H,Raise),Nose(Y,H,Raise),C);
    };
    // Five by seven matrix. Column-coordinate increases toward the right
    // of the reader on either side and at both driving ends.
    const auto Letter=[](char Ch,int32 Row)->int32{
        const char* Code="0000000";
        switch(Ch)
        {
        case '1':Code="4C4444E";break;
        case '2':Code="EH1248V";break;
        case '3':Code="U11E11U";break;
        case '4':Code="26AIV22";break;
        case '5':Code="VGGU11U";break;
        case 'A':Code="EHHVHHH";break;
        case 'B':Code="UHHUHHU";break;
        case 'E':Code="VGGUGGV";break;
        case 'J':Code="7111HHE";break;
        case 'K':Code="HIKOKIH";break;
        case 'L':Code="GGGGGGV";break;
        case 'O':Code="EHHHHHE";break;
        case 'R':Code="UHHUKIH";break;
        case 'U':Code="HHHHHHE";break;
        case '*':Code="EHIJLHE";break;
        }
        return Code[Row]<'A'?Code[Row]-'0':Code[Row]-'A'+10;
    };
    const auto Label=[&](const char* Word,int32 N,double Pitch,double MidZ,int32 Wall,double Rise,FColor C){
        for(int32 J=0;J<N;++J)
        {
            for(int32 K=0;K<7;++K)
            {
                const int32 Mask=Letter(Word[J],K);
                for(int32 L=0;L<5;++L)
                {
                    if(!(Mask&(16>>L))) continue;
                    const double A=Pitch*(J*6+L-(N*6-1)*.5),B=A+Pitch*.91;
                    const double Z=MidZ+(2.5-K)*Pitch*1.26,H=Z+Pitch*1.18;
                    if(!Wall) Patch(-B,-A,Z,H,Rise,C);
                    else Batch.Quad(Pt(Wall*A,Wall*Rise,Z),Pt(Wall*A,Wall*Rise,H),
                                    Pt(Wall*B,Wall*Rise,H),Pt(Wall*B,Wall*Rise,Z),C);
                }
            }
        }
    };
    const char* Destination=UpHill?"13 LJABRU":"13 *RAKER";
    if(!Bogie)
    {
        for(int32 S=-1;S<=1;S+=2) Label(Destination,9,2.9,282,S,132.42,LED);
    }
    if(Cab)
    {
        const double Heights[]={13,19,26,35,38,58,59,103,108,114,123,148,239,252,261,296,307,313,323,331,338};
        const FColor Shades[]={Rubber,Iron,Rubber,DarkBlue,Oslo,DarkBlue,Oslo,HighBlue,Black,Gasket,
            Cabin,Window,Reflection,Gasket,Gasket,Black,Oslo,HighBlue,HighBlue,Sun};
        for(int32 K=0;K<32;++K)
        {
            const auto PanelY=[](int32 T){return 131.*std::sin(3.141592653589793*(T-16)/32.);};
            const double Y=PanelY(K),B=PanelY(K+1);
            for(int32 J=0; J<20; ++J)
            {
                FColor C=Shades[J];
                if(J>=10 && J<=12)
                {
                    if(K<2 || K>=30 || K==5 || K==26) C=Gasket;
                    else if(K==8 || K==9 || K==21) C=Reflection;
                    else if(K==12 || K==22) C=Paint(0x41677a);
                    else if(K>17 && K<21) C=Paint(0x324e61);
                    else if(J==12) C=Paint(0x365769);
                }
                if(J==14 && K>=9 && K<=22) C=Black;
                Patch(Y,B,Heights[J],Heights[J+1],0.,Shade(C,.92+.11*std::cos(.13*(K-14))));
            }
            const FVector A=Nose(Y,338),B2=Nose(B,338);
            Batch.Tri(Pt(248,0,338),A,B2,Roof);
            Batch.Tri(Pt(248,0,13),Nose(B,13),Nose(Y,13),Gasket);
        }
        Label(Destination,9,2.8,278,0,1.1,LED);
        Label(UpHill?"425":"432",3,2.55,81,0,.9,White);
        // Offset lamp rings follow the face curvature. White at the leading
        // cab, paired red tail lamps at the other end.
        for(int32 S=-1;S<=1;S+=2)
        {
            const double Y=S*74.;
            const auto Lens=[&](double R,double Raise,FColor C){
                const auto Edge=[&](int32 K){
                    const double A=Ring*K/18.;
                    return Nose(Y+R*.90*std::cos(A),82+R*std::sin(A),Raise);
                };
                for(int32 K=0;K<18;++K) Batch.Tri(Nose(Y,82,Raise+.24),Edge(K),Edge(K+1),C);
            };
            Lens(16.4,1.1,Steel); Lens(15.,1.8,Black);
            Lens(13.,2.6,Section==0?Lamp:Red); Lens(11.,3.3,Gasket);
            Lens(7.7,4.,Section==0?White:Paint(0x90162b));
            for(int32 K=0;K<3;++K)
            {
                const double Z=35.+24*K;
                const double V=91.+K*5;
                Batch.Pole(Nose(S*V,Z,.75),Nose(S*(V+5),Z+24,.75),.46,.46,DarkBlue,5);
            }
        }
        // Twin wiper arms and blade with hinges.
        for(int32 K=0;K<2;++K)
        {
            Batch.Pole(Nose(K*6-7,111,4.),Nose(-55+K*5,187,6.),1.65,1.1,Black,6,true);
        }
        Batch.Pole(Nose(-49,136,5.),Nose(-59,228,6.),1.4,1.2,Black,6,true);
        Batch.Pole(Nose(-48,136,6.),Nose(-58,228,7.),.47,.47,Steel,5,true);
        Patch(-5,5,311,315,1.,Section==0?White:Red);
    }

    // Ventilated roof boxes and raised single-arm pantograph.
    const double Deck=Cab?-102.:0.;
    Brick(Deck,0,342,345,200,9,Iron);
    Brick(Deck,0,352,308,184,17,Steel);
    Brick(Deck,0,361,310,186,3,Roof);
    for(int32 S=-1;S<=1;S+=2)
    {
        Brick(Deck,S*93.,352,215,1.5,11,Rubber);
        for(int32 K=0; K<14; ++K) Brick(Deck-100.+K*15.5,S*94.,352,2,2,12,Roof);
        Brick(Deck+S*76.,0,363.,127,142,2.,Iron);
        for(int32 K=0; K<14; ++K) Brick(Deck+S*76.,-65.+K*10.,364.5,126,3,1,Steel);
        if(Cab) Brick(137,S*92.,345,104,18,14,Steel);
    }
    if(Section==2)
    {
        Brick(0,0,368,197,110,8,Rubber);
        for(int32 S=-1;S<=1;S+=2)
        {
            for(int32 K=-1;K<=1;K+=2)
            {
                Batch.Pole(Pt(69*K,42*S,370),Pt(69*K,42*S,384),6,6,Paint(0xac6447),8,true);
                Brick(69*K,42*S,382,16,16,3,Steel);
            }
            Brick(0,42*S,387,175,9,8,Iron);
            Batch.Pole(Pt(-72,S*32,391),Pt(83,S*20,463),4.3,4.3,Gasket,8,true);
            Batch.Pole(Pt(83,S*20,463),Pt(1,S*33,538),3.1,3.1,Rubber,8,true);
            Batch.Pole(Pt(-43,S*34,391),Pt(77,S*20,453),1.8,1.8,Steel,6,true);
            Batch.Pole(Pt(77,S*20,453),Pt(-11,S*30,533),1.7,1.7,Iron,6,true);
            Brick(0,S*30,539,40,5,7,Rubber);
            Brick(S*15,0,546,6,133,5,Iron);
            Brick(S*15,0,549,4,131,2,Gasket);
            for(int32 K=-1;K<=1;K+=2)
                Batch.Pole(Pt(S*15,65*K,546),Pt(S*15,89*K,528),2.,1.5,Iron,7,true);
        }
        Batch.Pole(Pt(-72,-43,391),Pt(-72,43,391),6,6,Rubber,8,true);
        Batch.Pole(Pt(83,-26,463),Pt(83,26,463),6,6,Gasket,8,true);
    }
}
