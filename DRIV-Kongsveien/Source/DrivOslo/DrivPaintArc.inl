// One surveyed two-metre span. Keep the asphalt and all the route knots.
// Between knots, use just the lateral part of the cubic tangent correction
// for the paint and kerb. Ground() still supplies the actual road height.
struct FPaintArc
{
    double A,B,Peak;
    FPaintArc(const FDrivRoadFrame& Frame,double S)
    {
        const FVector Chord=Frame.Centre(S+2.)-Frame.Centre(S);
        A=FVector::DotProduct(Chord-(Frame.Centre(S)-Frame.Centre(S-2.)),Frame.Right(S));
        B=FVector::DotProduct(Frame.Centre(S+4.)-Frame.Centre(S+2.)-Chord,Frame.Right(S+2.));
        Peak=.125*FMath::Max(std::abs(A),std::abs(B)); // cm
    }
    int32 PaintSteps() const { return Peak>2.5?3:(Peak>.75?2:1); }
    int32 KerbSteps() const { return Peak>2.5?3:(Peak>1.5?2:1); }
    double Shift(double T) const
    {
        return -.005*T*(1.-T)*(A*(1.-T)+B*T); // m
    }
};
