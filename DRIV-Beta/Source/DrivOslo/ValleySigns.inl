// Road signs face the approaching lane. On both sides there is a galvanized
// back plate, so a limit for the other direction does not read in reverse.
static void Sign(Batch& B,const Prop& A)
{
    V X=Dir(A.Yaw),Y=V::CrossProduct(Z,X),P=A.P+Z*(A.B>0.?A.B:2.16);
    Tint White=Col(0xf8f8f1),Red=Col(0xc71626),Ink=Col(0x10171b),Blue=Col(0x115096),Metal=Col(0x899396);
    if(A.Kind!=25) B.Pole(A.P-Z*.32,P,.044,.031,Metal,8);
    auto Disk=[&](double R,double Offset,Tint T,bool Back=false){
        V C=P-X*Offset;
        for(int I=0;I<36;++I){
            auto At=[&](int J){double Angle=UE_TWO_PI*J/36.;return C+Y*(R*std::cos(Angle))+Z*(R*std::sin(Angle));};
            B.Tri(C,At(Back?I:I+1),At(Back?I+1:I),T);
        }
    };
    auto Panel=[&](double U,double H,double W,double D,Tint T,double Depth=.054){
        B.Panel(P+Y*U+Z*H-X*Depth,Z*(D*.5),Y*(W*.5),T);
    };
    if(A.Kind==10){
        Disk(.333,-.005,Metal,true);Disk(.333,.044,Red);Disk(.269,.05,White);
        // Vector digits from the existing race-board font.
        DrivStreetArt::Shape Mesh;
        DrivSupporters::FBoard Display{Mesh};
        for(int I=0;I<2;++I)Display.Glyph(char('0'+(I?int(A.A)%10:int(A.A)/10)),I?1.7:-17.8,-12.,.51,6.4,Ink);
        for(int I=0;I<Mesh.Id.Num();I+=3){
            auto Map=[&](int K){V Q=Mesh.P[Mesh.Id[I+K]];return P-X*.059+Y*(Q.Y*.01)+Z*((Q.Z-201.)*.01);};
            B.Tri(Map(0),Map(2),Map(1),Ink);
        }
    }else if(A.Kind==11){
        // Norwegian bus stop, with route symbol visible from both approaches.
        B.Box(P,X*.038,Y*.24,Z*.306,Blue);
        for(double S:{-1.,1.}){
            V C=P+X*(.044*S);
            B.Panel(C,Y*(.209*S),Z*.202,White);
            B.Panel(C+X*(.007*S),Y*(.153*S),Z*.078,Ink);
            for(int I=0;I<5;++I)B.Panel(C+X*(.014*S)+Y*((I-2)*.054)+Z*.027,Y*(.019*S),Z*.032,White);
        }
    }else if(A.Kind==12){
        // Priority, pedestrian crossing and warning plates.
        if(A.A==206. || A.A==208.){
            V U=(Z+Y)*.212,W=(Z-Y)*.212;
            B.Box(P,U,W,X*.033,White);
            B.Panel(P-X*.045,W*.79,U*.79,Col(0xffc516));
            if(A.A==208.)B.Panel(P-X*.05,W,U*.09,Ink);
        }else if(A.A==516.){
            B.Box(P,X*.038,Y*.31,Z*.31,Blue);
            V C=P-X*.044;
            B.Tri(C-Z*.22-Y*.26,C+Z*.24,C-Z*.22+Y*.26,White);
            B.Pole(C-Z*.08,C+Z*.067,.036,.025,Ink);
            B.Pole(C-Z*.19-Y*.08,C-Z*.08,.021,.025,Ink);
            B.Pole(C-Z*.19+Y*.08,C-Z*.08,.021,.025,Ink);
        }else{
            double S=A.A==202.?-1.:1.;
            auto Triangle=[&](double R,double O,Tint T){
                V C=P-X*O; B.Tri(C-Y*R-Z*(R*.59*S),C+Z*(R*1.14*S),C+Y*R-Z*(R*.59*S),T);
                B.Tri(C+Y*R-Z*(R*.59*S),C+Z*(R*1.14*S),C-Y*R-Z*(R*.59*S),T);
            };
            Triangle(.409,.044,Red);Triangle(.315,.05,White);
            if(S>0){
                if(A.A==109.){Panel(0.,-.09,.35,.05,Ink);Panel(0.,-.05,.17,.075,Ink);}
                else{Panel(0.,.06,.055,.204,Ink);Panel(0.,-.10,.061,.062,Ink);}
            }
        }
    }else if(A.Kind==22){
        // Pin, pennant and cup on the green.
        B.Tri(P,P+Y*.56-Z*.14,P-Z*.32,Red);B.Tri(P,P-Z*.32,P+Y*.56-Z*.14,Red);
        B.Pole(A.P,P,.018,.016,White);
    }else if(A.Kind==23){
        Disk(.31,-.003,Metal,true);Disk(.31,.042,Red);Disk(.25,.047,Blue);
        B.Panel(P-X*.06,(Z-Y)*.21,(Z+Y)*.022,Red);
    }else{
        // Compact sans-serif alphabet for place-name plates.
        static constexpr uint8 Font[][7]={
          {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{15,16,16,16,16,16,15},
          {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
          {15,16,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
          {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
          {17,27,21,21,17,17,17},{17,25,25,21,19,19,17},{14,17,17,17,17,17,14},
          {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
          {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
          {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
          {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},{15,19,21,21,21,25,30},{4,10,4,14,17,31,17},{30,1,1,14,1,1,30},{15,20,20,31,20,20,23}};
        double U=A.Kind==25?.060:.029,Width=(6*A.Label.Len()+4)*U;
        Tint Paper=A.Kind==24?Col(0xffcc28):White;
        B.Box(P,X*.034,Y*(Width*.5+.066),Z*(A.Kind==25?.304:.224),Metal);
        Panel(0,0,Width+.13,A.Kind==25?.604:.446,Ink,.044);Panel(0,0,Width+.078,A.Kind==25?.55:.39,Paper,.05);
        for(int I=0;I<A.Label.Len();++I){
            TCHAR Ch=A.Label[I];int G=Ch==TEXT('Ø')?26:Ch==TEXT('Å')?27:Ch==TEXT('3')?28:Ch==TEXT('Æ')?29:int(Ch)-65;
            if(G<0 || G>=int(UE_ARRAY_COUNT(Font)))continue;
            for(int J=0;J<7;++J)for(int K=0;K<5;++K)if(Font[G][J]&(16>>K)){
                Panel(-Width*.5+(I*6+K+2.85)*U,(3-J)*U,U*1.06,U*1.07,Ink,.062);
            }
        }
    }
}
