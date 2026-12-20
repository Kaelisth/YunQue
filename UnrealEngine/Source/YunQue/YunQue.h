#pragma once
#include "CoreMinimal.h"
#include "Logic/YQSpatial.h"
#include "UObject/UObjectGlobals.h"

DECLARE_LOG_CATEGORY_EXTERN(LogYunQue, Log, All);

namespace YQ
{
inline FVector WorldVector(V p) { return FVector(p.x,p.y,p.z); }
inline V LocalVector(const FVector& p) { return {p.X,p.Y,p.Z}; }
inline FTransform BoneDelta(const Skin& pose)
{
    return FTransform(FQuat(pose.q.x,pose.q.y,pose.q.z,pose.q.w),WorldVector(pose.t));
}
template<class Asset> Asset* Resolve(const TCHAR* Folder,const TCHAR* Name)
{
    const FString Path=FString::Printf(TEXT("/Game/YunQue/%s/%s.%s"),Folder,Name,Name);
    Asset* Loaded=LoadObject<Asset>(nullptr,*Path);
    if (!Loaded) UE_LOG(LogYunQue,Error,TEXT("Missing %s. Run the YunQue editor build once."),*Path);
    return Loaded;
}
} // namespace YQ
