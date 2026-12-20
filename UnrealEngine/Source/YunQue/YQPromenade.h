#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "YQPromenade.generated.h"

class UInstancedStaticMeshComponent;
class USceneComponent;

// One native root with fully serialized, editable instanced mesh components.
// The editor builder places it at the world origin. The polar solver uses that datum.
UCLASS(BlueprintType, Blueprintable)
class YUNQUE_API AYQPromenade : public AActor
{
    GENERATED_BODY()
public:
    AYQPromenade();

    UFUNCTION(CallInEditor, BlueprintCallable, Category="YunQue|Promenade")
    void RebuildWalkway();

    UFUNCTION(BlueprintPure, Category="YunQue|Promenade")
    bool IsWalkwayReady() const;

    UFUNCTION(BlueprintPure, Category="YunQue|Promenade")
    int32 GetCollisionShapeCount() const;

    UFUNCTION(BlueprintPure, Category="YunQue|Promenade")
    int32 GetVisibleInstanceCount() const;

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere, Category="YunQue|Structure")
    TObjectPtr<USceneComponent> Datum;

    UPROPERTY(VisibleAnywhere, Category="YunQue|Structure")
    TArray<TObjectPtr<UInstancedStaticMeshComponent>> Groups;
};
