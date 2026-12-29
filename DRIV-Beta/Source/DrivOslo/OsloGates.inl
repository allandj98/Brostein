// The road centreline and the pad are shared by both directions. The gate
// faces the climbing rider. All supports sit outside the ridden line.
static void OsloGate(USceneComponent* Root,UMaterialInterface* Material,const TArray<V>& Path,int Index,const TCHAR* Label,bool Reverse)
{
    FOsloFrame F(Path,Index);
    V X=Reverse?-F.X:F.X, Y=Reverse?-F.Y:F.Y;
    const Tint Coal=Col(0x102943),Trim=Col(0x5de4f1),White=Col(0xf4f8eb),Sand=Col(0xffc04d);
    Batch B;
    if(!Reverse){
        const V O=Path.Last()*.01-Z*.038;
        for(int I=0;I<48;I++){
            auto Rim=[&](int J){const double A=J*UE_TWO_PI/48.;return O+V(8.*std::cos(A),8.*std::sin(A),0.);};
            V L=Rim(I),R=Rim(I+1);
            B.Tri(O,L,R,Col(0x54585a));
            B.Quad(R,L,L-Z*1.2,R-Z*1.2,Col(0x797c76));
            if(I%2==0)B.Pole(L+Z*.045,R+Z*.045,.049,.049,White,5);
        }
    }
    const V O=F.O;
    for(double S:{-1.,1.}){
        const V Base=O+Y*(3.88*S);
        B.Box(Base+Z*1.97,X*.24,Y*.22,Z*2.54,Coal);
        for(double H:{.63,.92,1.21,3.82,4.11})B.Box(Base+Z*H,X*.249,Y*.226,Z*.051,H>2.?Sand:Trim);
        for(int J=0;J<3;J++){
            V Q=O+Y*(S*4.31)-X*(4.+5.2*J);
            B.Pole(Q-Z*1.,Q+Z*3.18,.06,.043,Coal);
            B.Box(Q+Z*2.12-X*.31,X*.32,Y*.043,Z*1.05,(J%2)?Sand:Trim);
            for(double K:{1.59,1.88})B.Box(Q+Z*K-X*.31,X*.323,Y*.046,Z*.037,Coal);
        }
    }
    B.Box(O+Z*4.58,X*.29,Y*4.11,Z*.53,Coal);
    B.Box(O+Z*4.12,X*.30,Y*4.11,Z*.051,Trim);
    Sign(B,{25,O-X*.308+Z*2.58,std::atan2(X.Y,X.X),0.,2.,0.,Label});
    for(int J=-10;J<10;J++)for(int K=-1;K<=1;K++){
        double Offset=(J+.5)*.30;
        V P=O+Y*Offset+X*(K*.30)+Z*(.025-.028*FMath::Square(Offset/3.35));
        B.Panel(P,X*.151,Y*.151,(K+J)%2?White:Coal);
    }
    B.Submit(Root,Material,600.);
}
