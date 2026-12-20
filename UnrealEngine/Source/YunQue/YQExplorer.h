#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Logic/YQRig.h"
#include "YQDeformer.h"
#include "YQExplorer.generated.h"

class UCapsuleComponent;
class UPointLightComponent;
class UPoseableMeshComponent;
class UMaterialInstanceDynamic;
class USoundBase;
class APlayerController;
struct FMinimalViewInfo;

UCLASS(BlueprintType, Blueprintable, Config=Game)
class YUNQUE_API AYQExplorer : public APawn
{
    GENERATED_BODY()

public:
    AYQExplorer();
    void NoticeGuardian(const YQ::V& HeadPosition) {Gaze.Notice(HeadPosition);}
    virtual void Tick(float DeltaSeconds) override;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
    virtual FVector GetPawnViewLocation() const override;
    virtual FRotator GetViewRotation() const override;
    virtual FVector GetVelocity() const override;

    UFUNCTION(BlueprintPure, Category="YunQue|View")
    bool IsFirstPerson() const {return State.first;}

    UFUNCTION(BlueprintPure, Category="YunQue|View")
    float GetViewTransition() const {return static_cast<float>(State.Blend());}

    UFUNCTION(BlueprintPure, Category="YunQue|Walk")
    float GetWalkedMetres() const {return static_cast<float>(State.distance*.01);}

    UFUNCTION(BlueprintCallable, Category="YunQue|View")
    void TogglePerspective();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="YunQue|Player")
    TObjectPtr<UCapsuleComponent> Body;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="YunQue|Player")
    TObjectPtr<UPoseableMeshComponent> Costume;

    UPROPERTY(EditAnywhere, Config, Category="YunQue|Controls", meta=(ClampMin="0.01", ClampMax="1.0"))
    float MouseDegreesPerCount=.115f;

    UPROPERTY(EditAnywhere, Config, Category="YunQue|Controls", meta=(ClampMin="100", ClampMax="280"))
    float WalkSpeed=215.f;

    UPROPERTY(EditAnywhere, Config, Category="YunQue|Controls", meta=(ClampMin="340", ClampMax="750"))
    float SprintSpeed=635.f;

    UPROPERTY(EditAnywhere, Config, Category="YunQue|Controls", meta=(ClampMin="0", ClampMax="1.5"))
    float MotionAmount=1.f;

    UPROPERTY(EditAnywhere, Config, Category="YunQue|Controls", meta=(ClampMin="0.31", ClampMax="0.95"))
    float ViewTravelSeconds=.515f;

    UPROPERTY(EditAnywhere, Config, Category="YunQue|Controls")
    bool bInvertVerticalLook=false;

    UPROPERTY(EditAnywhere, Config, Category="YunQue|Controls")
    bool bUseEntranceView=true;

    UPROPERTY(EditAnywhere, Config, Category="YunQue|Sound", meta=(ClampMin="0.0", ClampMax="2.0"))
    float FootstepGain=.85f;

    UPROPERTY(EditAnywhere, Config, Category="YunQue|Player", meta=(ClampMin="0.0", ClampMax="2.0"))
    float ReflectedLight=1.f;

protected:
    virtual void BeginPlay() override;

private:
    static constexpr double OriginHeight=96.;
    YQ::Walker State;
    YQ::Pose Pose;
    YQ::Attention Gaze;
    FYQDeformer Deformer;

    UPROPERTY(VisibleAnywhere, Category="YunQue|Player")
    TObjectPtr<UPointLightComponent> CloudReturn;

    UPROPERTY(VisibleAnywhere, Category="YunQue|Player")
    TObjectPtr<UPointLightComponent> JadeReturn;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UMaterialInstanceDynamic>> Surface;

    UPROPERTY(Transient)
    TArray<TObjectPtr<USoundBase>> Steps;

    TArray<uint8> Regions;
    float LastCover[3]={-1.f,-1.f,-1.f};
    int32 LastStep=INDEX_NONE;
    bool bPendingToggle=false;
    bool bInputReady=false;
    bool bHasLens=false;
    bool bHeldV=false;
    bool bCostumeBound=false;
    bool bHasCostume=false;

    void Tune();
    void PrepareInput(APlayerController& PC);
    YQ::Controls ReadInput(APlayerController& PC);
    void Follow(bool bSweep);
    bool LoadCostume();
    bool Dress();
    void StepAudio();
    void BounceLight();

    // Only reachable with the explicit -YunQueSelfTest flag in non-shipping builds.
    int32 ProbeFrame=0;
    int32 ProbeFailures=0;
    int32 ProbeRays=0;
    bool bRunProbe=false;
    YQ::Controls ProbeInput() const;
    void Probe();
    void Require(bool bPass,const TCHAR* Detail);
};
