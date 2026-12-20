#include "YQExplorer.h"
#include "YQHorizon.h"
#include "YQPromenade.h"
#include "YunQue.h"
#include "Logic/YQScenario.h"
#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// Optional deterministic runtime smoke test. Use -game -YunQueSelfTest on the generated map.
// This exercises the same pawn, movement sweep, mesh palette and trace queries as Play.
YQ::Controls AYQExplorer::ProbeInput() const
{
    return YQ::ProbeControls(ProbeFrame);
}

void AYQExplorer::Require(bool bPass,const TCHAR* Detail)
{
    if (bPass) return;
    if (++ProbeFailures<=16)
        UE_LOG(LogYunQue,Error,TEXT("Runtime test, tick %d. %s"),ProbeFrame,Detail);
}

void AYQExplorer::Probe()
{
    const int32 K=ProbeFrame;
    Require(YQ::Hall::Contains(State.feet,YQ::Hall::BodyPad),TEXT("Player escaped the arc"));
    Require(YQ::Hall::Contains(State.lens.eye,YQ::Hall::CameraPad),TEXT("Eye escaped the arc"));
    Require(State.lens.eye.z>=28.94,TEXT("Eye under floor"));
    Require(GetActorLocation().Equals(YQ::WorldVector(State.feet)+FVector(0.,0.,OriginHeight),.12),
            TEXT("Capsule diverged from solver"));
    if (K==2)
    {
        const auto* Gallery=Cast<AYQPromenade>(UGameplayStatics::GetActorOfClass(this,AYQPromenade::StaticClass()));
        const auto* Sky=Cast<AYQHorizon>(UGameplayStatics::GetActorOfClass(this,AYQHorizon::StaticClass()));
        Require(Gallery && Gallery->IsWalkwayReady(),TEXT("Walkway component audit"));
        Require(Sky && Sky->IsHorizonReady() && Sky->IsGuardianReady(),TEXT("Horizon and guardian audit"));
        Require(!State.first && State.lens.arm>510.,TEXT("Default third person"));
        Require(Steps.Num()==8,TEXT("Eight footstep variations"));
        Require(Body && Body->GetCollisionEnabled()!=ECollisionEnabled::NoCollision,TEXT("Player collision disabled"));
        Require(bHasCostume && Deformer.IsBound() && Surface.Num()==22,TEXT("Player appearance"));
        const FCollisionQueryParams Query(FName(TEXT("PromenadeProbe")),false,this);
        const auto TestRay=[this,Gallery,&Query](YQ::V From,YQ::V To,ECollisionChannel Channel)
        {
            ++ProbeRays;
            FHitResult Hit;
            const bool bHit=GetWorld()->LineTraceSingleByChannel(Hit,YQ::WorldVector(From),YQ::WorldVector(To),
                                                               Channel,Query);
            Require(bHit && Hit.bBlockingHit && Hit.GetActor()==Gallery,TEXT("Collision trace missed promenade"));
        };
        for (int32 Bay=0;Bay<YQ::Hall::Bays;++Bay)
        {
            const double S=YQ::Hall::Start+(Bay+.5)*YQ::Hall::Bay;
            const YQ::V P=YQ::Hall::Place(S,YQ::Hall::SpawnR,115.);
            TestRay(P,P-YQ::Hall::Normal(S)*2110.,ECC_Pawn);
            TestRay(P,P+YQ::Hall::Normal(S)*2110.,ECC_Camera);
            TestRay(P,P-YQ::Z*220.,ECC_Visibility);
        }
        for(int End=0;End<2;++End)
        {
            const double S=End?YQ::Hall::End-220.:YQ::Hall::Start+220.;
            const YQ::V P=YQ::Hall::Place(S,YQ::Hall::SpawnR,115.);
            TestRay(P,P+YQ::Hall::Forward(S)*(End?350.:-350.),ECC_Pawn);
        }
    }
    // Spread the seam tests across frames so a local Verify covers
    // the whole arc without a single burst of thousands of physics queries.
    const int32 Seam=K-31;
    if (Seam>0 && Seam<YQ::Hall::WallSlices)
    {
        const AActor* Court=UGameplayStatics::GetActorOfClass(this,AYQPromenade::StaticClass());
        const FCollisionQueryParams Query(FName(TEXT("SeamCheck")),false,this);
        const double S=YQ::Hall::Start+YQ::Hall::WallStep*Seam;
        const YQ::V Radial=YQ::Hall::Normal(S);
        const auto CheckAt=[this,Court,&Query,S](double Height,YQ::V Direction,double Expected,
                                                 ECollisionChannel Channel)
        {
            ++ProbeRays;
            const YQ::V From=YQ::Hall::Place(S,YQ::Hall::SpawnR,Height);
            const YQ::V To=From+Direction*(Expected+65.);
            FHitResult Hit;
            const bool bHit=GetWorld()->LineTraceSingleByChannel(Hit,YQ::WorldVector(From),YQ::WorldVector(To),
                                                               Channel,Query);
            Require(Court && bHit && Hit.bBlockingHit && Hit.GetActor()==Court &&
                    std::abs(Hit.Distance-Expected)<2.5,TEXT("Open or displaced seam in walkway collision"));
        };
        for (const auto Channel:{ECC_Pawn,ECC_Camera})
        {
            const double Height=Channel==ECC_Pawn?96.:168.;
            CheckAt(Height,-Radial,YQ::Hall::SpawnR-YQ::Hall::Inside,Channel);
            CheckAt(Height,Radial,YQ::Hall::Outside-YQ::Hall::SpawnR,Channel);
        }
        CheckAt(96.,-YQ::Z,96.,ECC_Visibility);
    }
    // Read back the actual player view in two settled intervals. A correct
    // CalcCamera result alone cannot detect an unpossessed pawn or an
    // unrelated camera winning the view target during level startup.
    if (K==260 || K==827)
    {
        APlayerController* PC=Cast<APlayerController>(GetController());
        APlayerCameraManager* Manager=UGameplayStatics::GetPlayerCameraManager(this,0);
        Require(PC && PC->IsLocalPlayerController() && PC->GetViewTarget()==this &&
                bInputReady && !PC->ShouldShowMouseCursor(),TEXT("Local player or view target mismatch"));
        if (PC)
        {
            FVector Eye;
            FRotator Aim;
            PC->GetPlayerViewPoint(Eye,Aim);
            Require(Eye.Equals(GetPawnViewLocation(),1.) && Aim.Equals(GetViewRotation(),.2),
                    TEXT("Controller camera pose mismatch"));
        }
        Require(Manager && std::abs(Manager->GetFOVAngle()-State.lens.fov)<.2,
                TEXT("Active field of view mismatch"));
        Require((K==260)==State.first,TEXT("Wrong perspective at camera checkpoint"));
    }
    if (K>=300 && K<=780 && K%60==0)
    {
        const auto* Sky=Cast<AYQHorizon>(UGameplayStatics::GetActorOfClass(this,AYQHorizon::StaticClass()));
        Require(Sky && Sky->VerifyGuardianPose(),TEXT("Flying guardian visibility or bone transform"));
    }
    Require(bHasCostume && Costume->IsVisible(),TEXT("Lost the playable character"));
    if (K%30==0 && bHasCostume)
    {
        for (int I=0;I<YQ::Count;++I)
        {
            const int32 Index=Costume->GetBoneIndex(FName(UTF8_TO_TCHAR(YQ::Names[I])));
            Require(Index!=INDEX_NONE,TEXT("Bone missing at runtime"));
            if (Index==INDEX_NONE) continue;
            const FVector Expected=Costume->GetComponentTransform().TransformPosition(
                YQ::WorldVector(Pose.bones[I].point(YQ::Pivot(I))));
            const FVector Measured=Costume->GetBoneTransform(Index).GetTranslation();
            Require(Expected.Equals(Measured,1.0),TEXT("In-engine bone transform diverged from reference"));
        }
    }
    // Validate the parameter that actually drives the masked material in the engine.
    // The scalar in the portable solver is not enough to detect a missing graph pin.
    const bool bTravel=State.Blend()>.02 && State.Blend()<.999;
    if (bHasCostume && (K%30==0 || bTravel))
    {
        static const FName MaskName(TEXT("Visibility"));
        const double Expected[3]={State.lens.legOpacity,State.lens.torsoOpacity,State.lens.headOpacity};
        for (int32 I=0;I<Surface.Num();++I)
        {
            const int32 Part=Regions[I];
            UMaterialInstanceDynamic* Dynamic=Surface[I].Get();
            Require(Dynamic && Part<3 &&
                    std::abs(Dynamic->K2_GetScalarParameterValue(MaskName)-Expected[Part])<.001,
                    TEXT("Hero material coverage did not follow the lens"));
        }
    }
    if (K==75) Require(State.speed>200. && State.contacts>1,TEXT("Walking or foot contact missing"));
    if (K==118) Require(State.speed>570.,TEXT("Shift dash"));
    if (K==220)
    {
        Require(State.first && State.lens.arm<.03 && State.lens.headOpacity<.001,TEXT("First person incomplete"));
        Require(std::abs(YQ::Hall::Radial(State.feet)-YQ::Hall::Inside-YQ::Hall::BodyPad)<.15,TEXT("Inner stop"));
    }
    if (K==330) Require(State.speed>360. && State.speed<470.,TEXT("Tangential wall slide"));
    if (K==606) Require(std::abs(YQ::Hall::Outside-YQ::Hall::BodyPad-YQ::Hall::Radial(State.feet))<.15,
                        TEXT("Outer stop"));
    if (K==699) Require(std::abs(YQ::Wrap(State.yaw-YQ::Hall::Facing(YQ::Hall::Chainage(State.feet))))>.64,
                        TEXT("Orbit did not move"));
    if (K==829)
    {
        Require(ProbeRays==110+5*(YQ::Hall::WallSlices-1),TEXT("Incomplete collision coverage"));
        Require(!State.first && State.lens.headOpacity>.99,TEXT("Repeated view switches"));
        FMinimalViewInfo View;
        CalcCamera(1.f/60.f,View);
        Require(View.Location.Equals(GetPawnViewLocation(),.01),TEXT("Camera output mismatch"));
        const FString Status=FString::Printf(TEXT("%s | frames 830 | failures %d | bind %.6f cm | steps %d | path %.1f cm | queries %d"),
            ProbeFailures?TEXT("FAIL"):TEXT("PASS"),ProbeFailures,Deformer.BindError(),State.contacts,State.distance,ProbeRays);
        const FString File=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("YunQue_Runtime.txt"));
        const bool bSaved=FFileHelper::SaveStringToFile(Status,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        UE_LOG(LogYunQue,Display,TEXT("YunQueSelfTest %s"),*Status);
        bRunProbe=false;
        if (!GIsEditor) FPlatformMisc::RequestExitWithStatus(false,static_cast<uint8>(ProbeFailures || !bSaved),
                                                              TEXT("YunQueRuntimeTest"));
    }
    ++ProbeFrame;
}
