#pragma once
#include "CoreMinimal.h"

class USceneComponent;
namespace DrivStreet
{
    // Local coordinates in centimetres. The owner of the scenery also owns
    // the lighting pool, so unloaded routes do not leave lights behind.
    enum class Type : uint8 { Existing, Underpass, Added, Parking };
#if __has_include("Components/SpotLightComponent.h")
    void Add(USceneComponent* Part, const FVector& Lens, const FVector& Inward, Type Model=Type::Existing);
#else
    // Standalone geometry tests are built without the Unreal renderer.
    inline void Add(USceneComponent*, const FVector&, const FVector&, Type=Type::Existing) {}
#endif
}
