if(Bike->Island)
{
    const auto& S=*Bike->Island;
    const auto& G=*S.Map;
    const float L=28.f,Top=218.f;
    Box(L,Top,211,202,Ink,17.f);
    IslandChart(L+105.f,Top+102,178.f,false);
    if(S.Open)
    {
        const float X1=W-332.f,Y1=292.f;
        const bool Locked=Bike->Metres<S.LastGate && S.LastNode>=0;
        const int32 Junction=S.Launch?0:Locked?S.LastNode:G.To(S.Current);
        if(Locked)
        {
            Box(X1,Y1,304,77,Ink);
            Label(X1+17,Y1+12,G.Names[Junction],Ash,14.f);
            Label(X1+17,Y1+37,TEXT("Mot ")+G.Names[G.To(S.Current)],Green,20.f,270.f);
        }
        else
        {
            Box(X1,Y1,304,88+S.Choices.Num()*49,Ink);
            Label(X1+17,Y1+14,S.Launch?TEXT("START FRA"):TEXT("NESTE KRYSS"),Ash,13.f);
            Label(X1+131,Y1+13,G.Names[Junction],Ice,16.f,164.f,true,true);
            for(int32 I=0;I<S.Choices.Num();++I)
            {
                float V=Y1+43+I*49;
                const auto& Opt=S.Choices[I];const int32 Id=Opt.Id;
                bool Selected=Id==S.Chosen;
                Box(X1+9,V,286,44,Selected?DrivMarine::Hot:DrivMarine::Soft,9);
                Box(X1+17,V+8,28,28,Selected?Green:DrivMarine::Face,7);
                Label(X1+17,V+13,Whole(I+1),Selected?Ink:Ice,17.f,28,true,true);
                Label(X1+56,V+6,G.Names[G.To(Id)],Selected?Green:Ice,16.f,163,false,true);
                const auto& E=G.Edge(Id);
                Label(X1+56,V+25,E.Name,Ash,12.f,159.f);
                Label(X1+216,V+15,Decimal(E.Length()*.001)+TEXT(" km"),Ash,13.f,72,true);
            }
            float V=Y1+S.Choices.Num()*49+53;
            if(S.Launch) Label(X1+18,V,TEXT("Velg første vei med mus eller talltast"),Ash,13.f,271);
            else if(S.Chosen==-S.Current) Label(X1+18,V,TEXT("U    Snur i neste kryss"),Green,14.f);
            else Label(X1+18,V,TEXT("U    Snu      /      Valget låses 32 m før"),Ash,13.f,272);
        }
    }
}