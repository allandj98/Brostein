#pragma once
#include "CoreMinimal.h"

// The jump lies well outside the normal forward view. Only use this
// sideline angle for photos and the offline demo, never in a live ride.
inline bool DrivPhotoAngle(double Station, const FVector& Base, const FVector& Forward,
                           FVector& Eye, FVector& Focus, double& Fov, bool bMoving=false)
{
    if (!bMoving && (Station<2589. || Station>2591.)) return false;
    const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward).GetSafeNormal();
    Eye=Base-Forward*305.+Right*528.+FVector::UpVector*215.;
    Focus=Base+FVector::UpVector*150.;
    Fov=83.;
    return true;
}
