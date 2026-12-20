#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Logic/YQEncounter.h"
#include "YQDeformer.h"
#include "YQHorizon.generated.h"

class UAudioComponent;
class USceneComponent;
class UStaticMeshComponent;
class UPoseableMeshComponent;
class USoundBase;
class USoundAttenuation;

UCLASS(BlueprintType, Blueprintable, Config=Game)
class YUNQUE_API AYQHorizon : public AActor
{
    GENERATED_BODY()
public:
    AYQHorizon();
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(CallInEditor, BlueprintCallable, Category="YunQue|Horizon")
    void AssembleHorizon();

    UFUNCTION(BlueprintPure, Category="YunQue|Horizon")
    bool IsHorizonReady() const;

    UFUNCTION(BlueprintPure, Category="YunQue|Horizon")
    bool IsGuardianReady() const;

    // In-engine test only. Query the component-space result, including its
    // root and the end of the 44-link spine, after the pose buffer was filled.
    bool VerifyGuardianPose() const;

    UPROPERTY(EditAnywhere, Config, Category="YunQue|Horizon")
    bool bShowGuardian=true;

    UPROPERTY(EditAnywhere, Config, Category="YunQue|Horizon")
    bool bShowCourier=true;

    UPROPERTY(EditAnywhere, Config, Category="YunQue|Sound", meta=(ClampMin="0.0", ClampMax="2.0"))
    float SoundscapeGain=.78f;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UPROPERTY(VisibleAnywhere, Category="YunQue|Horizon")
    TObjectPtr<USceneComponent> Axis;

    UPROPERTY(VisibleAnywhere, Category="YunQue|Horizon")
    TObjectPtr<USceneComponent> SkyCentre;

    UPROPERTY(VisibleAnywhere, Category="YunQue|Horizon")
    TObjectPtr<UStaticMeshComponent> Vault;

    UPROPERTY(VisibleAnywhere, Category="YunQue|Horizon")
    TObjectPtr<UStaticMeshComponent> Moon;

    UPROPERTY(VisibleAnywhere, Category="YunQue|Horizon")
    TObjectPtr<UStaticMeshComponent> Wreath;

    UPROPERTY(VisibleAnywhere, Category="YunQue|Horizon")
    TObjectPtr<UStaticMeshComponent> Bank;

    UPROPERTY(VisibleAnywhere, Category="YunQue|Horizon")
    TObjectPtr<USceneComponent> Courier;

    UPROPERTY(VisibleAnywhere, Category="YunQue|Horizon")
    TObjectPtr<UStaticMeshComponent> Gilt;

    UPROPERTY(VisibleAnywhere, Category="YunQue|Horizon")
    TObjectPtr<UStaticMeshComponent> Silk;

    UPROPERTY(VisibleAnywhere, Category="YunQue|Horizon")
    TObjectPtr<UPoseableMeshComponent> Guardian;

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> Air;

    UPROPERTY(Transient)
    TObjectPtr<USoundAttenuation> Falloff;

    UPROPERTY(Transient)
    TObjectPtr<USoundBase> CallSound;

    UPROPERTY(Transient)
    TObjectPtr<USoundBase> SurfSound;

    UPROPERTY(Transient)
    TObjectPtr<USoundBase> BellSound;

    YQ::CloudSerpent Clip;
    YQ::CloudSerpent::Palette Gesture{};
    YQ::Encounter Event;
    FYQDeformer Joints;

    double Elapsed=0.;
    double NextBell=2.35;
    float WindVolume=0.f;
    int32 Chime=0;
    bool bVisibleLast=false;
    bool bPoseValid=false;
    bool bTestFlight=false;
    bool OpenClip();
    void Drift(const FVector& Eye,const YQ::V& Position);
    void Soundscape();
    void MoveGuardian(float DeltaSeconds, const YQ::V& Position);
    void RingBell(const YQ::V& Position);
};
