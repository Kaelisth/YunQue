#include "YQPromenade.h"
#include "YunQue.h"
#include "Logic/YQLayout.h"
#include "Components/SceneComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

AYQPromenade::AYQPromenade()
{
    PrimaryActorTick.bCanEverTick=false;
    Datum=CreateDefaultSubobject<USceneComponent>(TEXT("CourtOrigin"));
    SetRootComponent(Datum);
    Datum->SetMobility(EComponentMobility::Static);
    for(int32 I=0;I<YQ::SectionCount;++I)
    {
        const bool Solid=YQ::CollisionOnly(static_cast<YQ::Section>(I));
        const FName GroupName(UTF8_TO_TCHAR(YQ::ComponentName[I]));
        UInstancedStaticMeshComponent* Part=CreateDefaultSubobject<UInstancedStaticMeshComponent>(GroupName);
        Part->SetupAttachment(Datum);
        Part->SetMobility(EComponentMobility::Static);
        Part->SetCanEverAffectNavigation(false);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCollisionProfileName(Solid?FName(TEXT("BlockAll")):FName(TEXT("NoCollision")));
        Part->SetCollisionEnabled(Solid?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
        Part->SetCastShadow(!Solid);
        if (Solid)
        {
            // Keep collision and the physics bodies. Neither the depth pass, shadows,
            // reflections nor the player should ever see the underlying cube mesh.
            Part->SetCollisionObjectType(ECC_WorldStatic);
            Part->SetCollisionResponseToAllChannels(ECR_Block);
            Part->SetAffectDistanceFieldLighting(false);
            Part->SetHiddenInGame(true);
            Part->SetVisibility(false);
        }
        Groups.Add(Part);
    }
}

void AYQPromenade::RebuildWalkway()
{
    if (Groups.Num()!=YQ::SectionCount) return;
    TArray<TArray<FTransform>> Batches;
    Batches.SetNum(YQ::SectionCount);
    YQ::Promenade::Build([&Batches](const YQ::Instance& I)
    {
        Batches[static_cast<int32>(I.section)].Emplace(
            FQuat(FVector::UpVector,I.yaw),YQ::WorldVector(I.origin),YQ::WorldVector(I.scale));
    });
    UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!Cube)
    {
        UE_LOG(LogYunQue,Error,TEXT("The Engine collision cube was not found."));
        return;
    }
    // Resolve every group first. A failed reimport should never empty a working level.
    TArray<UStaticMesh*> Shapes;
    for(int32 I=0;I<Groups.Num();++I)
    {
        UStaticMesh* Shape=YQ::CollisionOnly(static_cast<YQ::Section>(I))?Cube:
            YQ::Resolve<UStaticMesh>(TEXT("Meshes"),UTF8_TO_TCHAR(YQ::StaticAsset[I]));
        if (!Shape || !Groups[I]) return;
        Shapes.Add(Shape);
    }
#if WITH_EDITOR
    Modify();
#endif
    for(int32 I=0;I<Groups.Num();++I)
    {
        UInstancedStaticMeshComponent* Part=Groups[I].Get();
#if WITH_EDITOR
        Part->Modify();
#endif
        Part->ClearInstances();
        Part->SetStaticMesh(Shapes[I]);
        Part->AddInstances(Batches[I],false,false,false);
        Part->UpdateBounds();
        Part->MarkRenderStateDirty();
    }
    UE_LOG(LogYunQue,Display,TEXT("Court built, %d visible instances, %d collision shapes."),
           GetVisibleInstanceCount(),GetCollisionShapeCount());
}

int32 AYQPromenade::GetCollisionShapeCount() const
{
    int32 Num=0;
    for(int32 I=0;I<Groups.Num();++I)
        if (Groups[I] && YQ::CollisionOnly(static_cast<YQ::Section>(I))) Num+=Groups[I]->GetInstanceCount();
    return Num;
}

int32 AYQPromenade::GetVisibleInstanceCount() const
{
    int32 Num=0;
    for(int32 I=0;I<Groups.Num();++I)
        if (Groups[I] && !YQ::CollisionOnly(static_cast<YQ::Section>(I))) Num+=Groups[I]->GetInstanceCount();
    return Num;
}

bool AYQPromenade::IsWalkwayReady() const
{
    if (Groups.Num()!=YQ::SectionCount || !GetActorTransform().Equals(FTransform::Identity,.0001)) return false;
    int32 Expected[YQ::SectionCount]={};
    YQ::Promenade::Build([&Expected](const YQ::Instance& I){++Expected[static_cast<int32>(I.section)];});
    for(int32 I=0;I<Groups.Num();++I)
    {
        const UInstancedStaticMeshComponent* Part=Groups[I].Get();
        if (!Part || !Part->GetStaticMesh() || Part->GetInstanceCount()!=Expected[I]) return false;
        if (YQ::CollisionOnly(static_cast<YQ::Section>(I)))
        {
            if (Part->GetCollisionEnabled()==ECollisionEnabled::NoCollision ||
                Part->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
                Part->GetCollisionResponseToChannel(ECC_Camera)!=ECR_Block) return false;
        }
    }
    return true;
}

void AYQPromenade::BeginPlay()
{
    Super::BeginPlay();
    if (!IsWalkwayReady())
    {
        UE_LOG(LogYunQue,Warning,TEXT("Missing promenade instances or an altered datum. Checking the imported groups."));
        RebuildWalkway();
    }
}
