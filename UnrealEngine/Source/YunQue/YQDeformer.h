#pragma once
#include "CoreMinimal.h"
#include "Logic/YQSpatial.h"

class UPoseableMeshComponent;
class USkeletalMesh;

// Roll independent, bind-space linear skinning. No dependency on AnimBP, retarget chains
// or FBX bone order. Unmapped helper nodes preserve their imported parent-relative pose.
class FYQDeformer
{
public:
    bool Bind(UPoseableMeshComponent& Component,USkeletalMesh& Source,
              const TArray<FName>& Names,const TArray<FVector>& Expected);
    bool Apply(UPoseableMeshComponent& Component,const YQ::Skin* Deltas,int32 Count);
    bool IsBound() const {return NumDrivers>0;}
    double BindError() const {return MaxError;}
private:
    TArray<int32> Parent;
    TArray<int32> Driver;
    TArray<FTransform> Rest;
    TArray<FTransform> Reference;
    TArray<FTransform> Posed;
    int32 NumDrivers=0;
    double MaxError=0.;
};
