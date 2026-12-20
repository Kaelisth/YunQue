#include "YQDeformer.h"
#include "YunQue.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkinnedMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "ReferenceSkeleton.h"

bool FYQDeformer::Bind(UPoseableMeshComponent& Component,USkeletalMesh& Source,
                       const TArray<FName>& Names,const TArray<FVector>& Expected)
{
    NumDrivers=0;
    MaxError=0.;
    if (Names.IsEmpty() || Expected.Num()!=Names.Num()) return false;
    const FReferenceSkeleton& Skeleton=Source.GetRefSkeleton();
    const int32 Num=Skeleton.GetNum();
    Rest=Skeleton.GetRefBonePose();
    if (Rest.Num()!=Num) return false;
    Driver.Init(INDEX_NONE,Num);
    Parent.SetNum(Num);
    Posed.SetNum(Num);
    Reference.SetNum(Num);
    for (int32 I=0;I<Num;++I)
    {
        const int32 ParentIndex=Skeleton.GetParentIndex(I);
        if (ParentIndex>=I || ParentIndex<INDEX_NONE) return false;
        Parent[I]=ParentIndex;
        Reference[I]=ParentIndex==INDEX_NONE?Rest[I]:Rest[I]*Reference[ParentIndex];
        Reference[I].NormalizeRotation();
    }
    for (int32 I=0;I<Names.Num();++I)
    {
        const int32 Index=Skeleton.FindBoneIndex(Names[I]);
        if (!Driver.IsValidIndex(Index) || Driver[Index]!=INDEX_NONE)
        {
            UE_LOG(LogYunQue,Error,TEXT("%s needs a unique bone named %s"),*Source.GetName(),*Names[I].ToString());
            return false;
        }
        Driver[Index]=I;
        const double Error=FVector::Distance(Reference[Index].GetTranslation(),Expected[I]);
        if (Error>MaxError) MaxError=Error;
        if (!FMath::IsFinite(Error) || Error>.9)
        {
            UE_LOG(LogYunQue,Error,TEXT("%s / %s bind position %s expected %s. Check axes and centimetres."),
                *Source.GetName(),*Names[I].ToString(),
                *Reference[Index].GetTranslation().ToString(),*Expected[I].ToString());
            return false;
        }
    }
    Component.SetSkinnedAssetAndUpdate(&Source,true);
    Component.bComponentUseFixedSkelBounds=true;
    Component.SetComponentTickEnabled(false);
    // The binding is independent of transient component storage. A newly
    // registered component can allocate its local pose on a later tick.
    // Apply() checks both registration and capacity before every write.
    if (Component.BoneSpaceTransforms.Num()<Num)
    {
        UE_LOG(LogYunQue,Warning,TEXT("Awaiting the pose buffer for %s. Registered = %d"),
               *Source.GetName(),Component.IsRegistered()?1:0);
    }
    NumDrivers=Names.Num();
    UE_LOG(LogYunQue,Display,TEXT("%s ready, %d drivers, maximum bind error %.5f cm"),
           *Source.GetName(),NumDrivers,MaxError);
    return true;
}

bool FYQDeformer::Apply(UPoseableMeshComponent& Component,const YQ::Skin* Deltas,int32 Count)
{
    if (Count!=NumDrivers || Count<=0 || !Deltas || !Component.IsRegistered()) return false;
    TArray<FTransform>& Local=Component.BoneSpaceTransforms;
    if (Local.Num()<Rest.Num()) return false;
    for (int32 I=0;I<Rest.Num();++I)
    {
        const int32 ParentIndex=Parent[I];
        if (Driver[I]!=INDEX_NONE)
        {
            // UE applies transforms left to right. Apply the authored delta AFTER the
            // reference CS transform. Undo the posed parent only after accumulating in CS.
            Posed[I]=Reference[I]*YQ::BoneDelta(Deltas[Driver[I]]);
            Local[I]=ParentIndex==INDEX_NONE?Posed[I]:Posed[I].GetRelativeTransform(Posed[ParentIndex]);
            Local[I].NormalizeRotation();
        }
        else
        {
            Local[I]=Rest[I];
            Posed[I]=ParentIndex==INDEX_NONE?Rest[I]:Rest[I]*Posed[ParentIndex];
        }
    }
    USkinnedMeshComponent& Skinned=Component;
    Skinned.RefreshBoneTransforms(nullptr);
    Skinned.MarkRenderDynamicDataDirty();
    return true;
}
