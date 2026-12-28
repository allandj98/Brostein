// Race boards are solid geometry in the rider's world. The face looks down
// the approach (-X). Local Y reads left to right and local Z points up.
struct FBoard
{
    Shape& Mesh;
    const C Navy{12,27,43}, Paper{255,255,244};
    static constexpr double X=-13., Z=201.;
    static V Point(double Y,double H,double Depth) { return {X-Depth,Y,Z+H}; }
    void Panel(double L,double B,double R,double T,double Depth,C Colour)
    {
        Mesh.Quad(Point(L,B,Depth),Point(R,B,Depth),Point(R,T,Depth),Point(L,T,Depth),{-1,0,0},Colour);
    }
    // A condensed display alphabet drawn on a 32 x 48 grid. Thicker than the
    // header so the distance is the first thing that resolves on the approach.
    void Glyph(char Ch,double Left,double Base,double Scale,double Weight,C Colour)
    {
        auto At=[&](double A,double B)
        {
            return Point(Left+(A+.055*B)*Scale,Base+B*Scale,.94);
        };
        auto Quad=[&](double A,double B,double D,double E,double F,double G,double H,double J)
        {
            Mesh.Quad(At(A,B),At(D,E),At(F,G),At(H,J),{-1,0,0},Colour);
        };
        auto Rect=[&](double L,double B,double R,double T) { Quad(L,B,R,B,R,T,L,T); };
        auto Stroke=[&](double A,double B,double D,double E)
        {
            const V P=At(A,B), Q=At(D,E);
            const V Unit=(Q-P).GetSafeNormal();
            const V Edge=V::CrossProduct(V(1,0,0),Unit)*(Weight*.5*Scale);
            const V End=Unit*(Weight*.5*Scale);
            Mesh.Quad(P-End-Edge,P-End+Edge,Q+End+Edge,Q+End-Edge,{-1,0,0},Colour);
        };
        auto Loop=[&](double Lo,double Hi,int First=0,int End=24)
        {
            const double Mid=(Lo+Hi)*.5;
            const auto Ring=[&](double T,double W)
            {
                const double U=std::cos(T), V0=std::sin(T);
                const double K=1./std::sqrt(std::sqrt(U*U*U*U+V0*V0*V0*V0));
                return At(16.+(16.-W)*U*K,Mid+(Mid-Lo-W)*V0*K);
            };
            for(int I=First;I<End;++I)
            {
                const double A=UE_TWO_PI*I/24., B=UE_TWO_PI*(I+1)/24.;
                Mesh.Quad(Ring(A,0.),Ring(B,0.),Ring(B,Weight),Ring(A,Weight),{-1,0,0},Colour);
            }
        };
        switch(Ch)
        {
            case '0': Loop(0,48); break;
            case '1':
                Rect(13,0,23,48); Rect(3,0,32,9);
                Quad(1,39,13,48,13,36,5,30); break;
            case '2':
            {
                // Rounded crown with the diagonal tangent to the lower right.
                auto Bend=[&](int I,double R)
                {
                    const double T=I*UE_TWO_PI/32.;
                    return At(16.+R*std::cos(T),32.+R*std::sin(T));
                };
                for(int J=-4;J<16;++J)
                    Mesh.Quad(Bend(J,16),Bend(J+1,16),Bend(J+1,6),Bend(J,6),{-1,0,0},Colour);
                Mesh.Quad(Bend(-4,16),Bend(-4,6),At(0,9),At(11,6),{-1,0,0},Colour);
                Rect(0,0,32,9.5); break;
            }
            case '3':
                Loop(0,28,-6,6); Loop(20,48,-6,6);
                Rect(1,38,16,48); Rect(7,18,16,30); Rect(1,0,16,10); break;
            case '4':
                Rect(17,0,27,48); Rect(0,10,33,19);
                Quad(0,19,16,48,27,48,10,19); break;
            case '5':
                Rect(1,38,31,48); Rect(1,19,11,48); Rect(1,19,16,29);
                Loop(0,29,-6,6); Rect(1,0,16,10); break;
            case '6':
                Loop(0,28); Loop(16,48,6,12); Rect(0,14,Weight,32); Rect(16,48-Weight,26,48); break;
            case '8': Loop(0,28); Loop(20,48); break;
            case 'K':
                Rect(0,0,9,48); Quad(7,13,7,27,22,48,34,48); Quad(12,24,19,32,34,0,23,0); break;
            case 'M':
                Rect(0,0,9,48); Rect(25,0,34,48);
                Quad(1,40,9,48,20,25,17,13); Quad(33,40,25,48,14,25,17,13); break;
            case 'T': Stroke(3,45,29,45); Stroke(16,4,16,44); break;
            case 'R': Stroke(4,4,4,44); Stroke(4,45,26,45); Stroke(27,44,27,25); Stroke(4,24,26,24); Stroke(15,23,28,4); break;
            case 'Y': Stroke(3,44,16,25); Stroke(29,44,16,25); Stroke(16,24,16,4); break;
            case 'V': Stroke(3,44,15,4); Stroke(29,44,17,4); break;
            case 'A': Stroke(3,4,15,44); Stroke(29,4,17,44); Stroke(9,18,23,18); break;
            case 'N': Stroke(4,4,4,44); Stroke(4,44,28,4); Stroke(28,44,28,4); break;
        }
    }

    void Draw(int Remaining)
    {
        // The last kilometre changes from sunflower yellow to DRIV lime.
        const C Field=Remaining>1000?C(255,214,42):C(207,254,63);
        const V Rim[]={{0,-78,0},{0,78,0},{0,84,6},{0,84,82},{0,78,88},{0,-78,88},{0,-84,82},{0,-84,6}};
        const V Origin(X,0,Z), Behind(4.4,0,0);
        for(int I=0;I<8;++I)
        {
            const V A=Origin+Rim[I], B=Origin+Rim[(I+1)%8];
            Mesh.Quad(A,B,B+Behind,A+Behind,(A+B)*.5-Origin-V(0,0,44),Navy);
        }
        for(double Side:{0.,4.4})
        {
            const V Out(Side==0.?-1.:1.,0,0), Move=Origin+V(Side,0,0);
            const auto Fill=[&](int A,int B,int D,int E)
            {
                Mesh.Quad(Move+Rim[A],Move+Rim[B],Move+Rim[D],Move+Rim[E],Out,Navy);
            };
            Fill(0,1,2,7); Fill(7,2,3,6); Fill(6,3,4,5);
        }
        // A plain Norwegian cross on the reverse. No misleading countdown
        // for riders descending the same road.
        auto Back=[&](double L,double B,double R,double T,double Depth,C Colour)
        {
            auto Corner=[&](double Y,double H){return Point(-Y,H,-4.4-Depth);};
            Mesh.Quad(Corner(L,B),Corner(R,B),Corner(R,T),Corner(L,T),{1,0,0},Colour);
        };
        Back(-44,12,44,76,.2,C(206,26,48));
        Back(-20,12,-4,76,.4,Paper); Back(-44,36,44,52,.4,Paper);
        Back(-16,12,-8,76,.7,Navy); Back(-44,40,44,48,.7,Navy);

        Panel(-80,5,80,67,.35,Field);
        const char Heading[]="TRYVANN";
        for(int I=0;I<7;++I) Glyph(Heading[I],-40.+11.85*I,71.5,.254,8.,Paper);
        for(double Side:{-1.,1.})
        {
            Panel(Side*48,76,Side*77,79,.5,Field);
        }
        if(Remaining>=1000)
        {
            Glyph(char('0'+Remaining/1000),-59,11,1.04,10.,Navy);
            Glyph('K',-11,11,.86,9.,Navy);
            Glyph('M',23,11,.86,9.,Navy);
        }
        else
        {
            for(int I=0;I<3;++I)
                Glyph(I==0?char('0'+Remaining/100):'0',-73.+37.*I,12,1.,9.4,Navy);
            Glyph('M',46,12,.78,9.,Navy);
        }
    }
};
