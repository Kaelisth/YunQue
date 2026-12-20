#include "YQExplorer.h"
#include "YunQue.h"
#include "Camera/CameraTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/SoundBase.h"

AYQExplorer::AYQExplorer()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PrePhysics;
    bUseControllerRotationYaw=false;
    bUseControllerRotationPitch=false;
    bUseControllerRotationRoll=false;
    SpawnCollisionHandlingMethod=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Body=CreateDefaultSubobject<UCapsuleComponent>(TEXT("PilgrimCapsule"));
    SetRootComponent(Body);
    Body->InitCapsuleSize(static_cast<float>(YQ::Hall::BodyRadius),94.f);
    Body->SetCollisionProfileName(TEXT("Pawn"));
    Body->SetGenerateOverlapEvents(false);
    Body->SetCanEverAffectNavigation(false);

    Costume=CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Xuanyi"));
    Costume->SetupAttachment(Body);
    Costume->SetRelativeLocation(FVector(0.,0.,-OriginHeight));
    Costume->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Costume->SetGenerateOverlapEvents(false);
    Costume->SetCanEverAffectNavigation(false);
    Costume->SetCastShadow(true);
    Costume->SetBoundsScale(1.12f);
    Costume->LightingChannels.bChannel1=true;
    // Restore the two broad sources a small character receives from the cloud bank
    // and the stone column bases. Only the costume sees these lights. In particular,
    // a point highlight must never skate along the marble as the player moves.
    auto Bounce=[this](FName Label,FLinearColor Tone)
    {
        UPointLightComponent* Light=CreateDefaultSubobject<UPointLightComponent>(Label);
        Light->SetupAttachment(Body);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetCastShadows(false);
        Light->SetLightingChannels(false,true,false);
        Light->SetIndirectLightingIntensity(0.f);
        Light->SetVolumetricScatteringIntensity(0.f);
        Light->SetIntensityUnits(ELightUnits::Candelas);
        Light->SetIntensity(0.f);
        Light->SetLightColor(Tone,true);
        Light->SetSourceRadius(32.f);
        Light->SetSoftSourceRadius(53.f);
        Light->SetSourceLength(65.f);
        Light->SetSpecularScale(.42f);
        Light->SetAttenuationRadius(525.f);
        return Light;
    };
    CloudReturn=Bounce(TEXT("CloudReturn"),FLinearColor(1.f,.648f,.388f));
    JadeReturn=Bounce(TEXT("JadeReturn"),FLinearColor(.663f,.731f,.816f));
}

void AYQExplorer::Tune()
{
    if (bRunProbe) {State.tune=YQ::Tuning{};return;}
    State.tune.lookDegrees=MouseDegreesPerCount;
    State.tune.walkSpeed=WalkSpeed;
    State.tune.sprintSpeed=SprintSpeed;
    State.tune.motion=MotionAmount;
    State.tune.viewTravel=ViewTravelSeconds;
    State.tune.reverseY=bInvertVerticalLook;
}

void AYQExplorer::BeginPlay()
{
    Super::BeginPlay();
#if !UE_BUILD_SHIPPING
    bRunProbe=FParse::Param(FCommandLine::Get(),TEXT("YunQueSelfTest"));
#endif
    Tune();
    State.Place();
    if (bUseEntranceView) State.FrameEntrance();
    Follow(false);
    const float LightGain=FMath::IsFinite(ReflectedLight)?FMath::Clamp(ReflectedLight,0.f,2.f):1.f;
    CloudReturn->SetIntensity(4.27f*LightGain);
    JadeReturn->SetIntensity(2.63f*LightGain);
    BounceLight();
    bHasLens=true;
    bCostumeBound=LoadCostume();
    bHasCostume=bCostumeBound && Dress();
    Costume->SetVisibility(bHasCostume);
    if (!bCostumeBound)
        UE_LOG(LogYunQue,Error,TEXT("Xuanyi failed the runtime bind check. See the first failed bone or material in the log."));
    for (int32 I=1;I<=8;++I)
    {
        const FString Key=FString::Printf(TEXT("SW_Step%02d"),I);
        if (USoundBase* Audio=YQ::Resolve<USoundBase>(TEXT("Sound"),*Key)) Steps.Add(Audio);
    }
    if (APlayerController* PC=Cast<APlayerController>(GetController()))
    {
        if (PC->IsLocalPlayerController()) PrepareInput(*PC);
    }
}

void AYQExplorer::PrepareInput(APlayerController& PC)
{
    FInputModeGameOnly Mode;
    Mode.SetConsumeCaptureMouseDown(false);
    PC.SetInputMode(Mode);
    PC.bShowMouseCursor=false;
    PC.SetViewTarget(this);
    PC.SetControlRotation(GetViewRotation());
    AddTickPrerequisiteActor(&PC);
    bInputReady=true;
}

YQ::Controls AYQExplorer::ReadInput(APlayerController& PC)
{
    YQ::Controls Input;
    if (!bInputReady) PrepareInput(PC);
    if (!GIsEditor && PC.WasInputKeyJustPressed(EKeys::Escape))
    {
        UKismetSystemLibrary::QuitGame(this,&PC,EQuitPreference::Quit,false);
        return Input;
    }
    const auto Down=[&PC](const FKey& Key){return PC.IsInputKeyDown(Key);};
    if (!PC.IsMoveInputIgnored())
    {
        Input.forward=static_cast<int>(Down(EKeys::W))-static_cast<int>(Down(EKeys::S));
        Input.right=static_cast<int>(Down(EKeys::D))-static_cast<int>(Down(EKeys::A));
        Input.sprint=Down(EKeys::LeftShift) || Down(EKeys::RightShift);
    }
    const bool bDown=Down(EKeys::V);
    if (!PC.IsLookInputIgnored())
    {
        // No axis bindings are needed in a new project. Mouse travel is a frame delta.
        double Right=0.,Up=0.;
        PC.GetInputMouseDelta(Right,Up);
        Input.mouseRight=Right;
        Input.mouseUp=Up;
        Input.wheel=static_cast<int>(PC.WasInputKeyJustPressed(EKeys::MouseScrollUp))-
                    static_cast<int>(PC.WasInputKeyJustPressed(EKeys::MouseScrollDown));
        // The up and down events of a second tap can occur in the
        // same frame. An explicit press wins over the last sampled state.
        Input.toggle=PC.WasInputKeyJustPressed(EKeys::V) || (bDown && !bHeldV);
    }
    bHeldV=bDown;
    return Input;
}

void AYQExplorer::TogglePerspective()
{
    bPendingToggle=!bPendingToggle;
}

void AYQExplorer::Follow(bool bSweep)
{
    const FVector Target=YQ::WorldVector(State.feet)+FVector(0.,0.,OriginHeight);
    const FRotator Facing(0.,State.face*YQ::Degrees,0.);
    FHitResult Hit;
    SetActorLocationAndRotation(Target,Facing,bSweep,&Hit,
        bSweep?ETeleportType::None:ETeleportType::TeleportPhysics);
    // At least 20 cm separate the capsule surface and physical barrier. A blocking hit is a
    // user-added obstacle. Do not allow the simulated feet or camera to pass through it.
    if (bSweep && (Hit.bBlockingHit || !GetActorLocation().Equals(Target,.05)))
    {
        const YQ::V At=YQ::LocalVector(GetActorLocation()).flat();
        State.feet=YQ::Hall::Project(At);
        const YQ::V Normal=YQ::LocalVector(Hit.Normal).flat().unit({0.,0.,0.});
        const double Inward=State.velocity.dot(Normal);
        if (Inward<0.) State.velocity=State.velocity-Normal*Inward;
        State.speed=State.velocity.len();
        State.UpdateLens(0.);
        if (Hit.bStartPenetrating || (State.feet-At).len()>.05)
        {
            SetActorLocation(YQ::WorldVector(State.feet)+FVector(0.,0.,OriginHeight),
                             false,nullptr,ETeleportType::TeleportPhysics);
        }
    }
}

bool AYQExplorer::LoadCostume()
{
    USkeletalMesh* Mesh=YQ::Resolve<USkeletalMesh>(TEXT("Actors"),TEXT("SK_Xuanyi"));
    if (!Mesh) return false;
    TArray<FName> JointNames;
    TArray<FVector> Pivots;
    for (int I=0;I<YQ::Count;++I)
    {
        JointNames.Emplace(UTF8_TO_TCHAR(YQ::Names[I]));
        Pivots.Add(YQ::WorldVector(YQ::Pivot(I)));
    }
    if (!Deformer.Bind(*Costume,*Mesh,JointNames,Pivots)) return false;
    uint8 Covered=0;
    for (int32 I=0;I<Costume->GetNumMaterials();++I)
    {
        UMaterialInterface* Source=Costume->GetMaterial(I);
        if (!Source) return false;
        const FString Label=Source->GetName();
        const uint8 Part=Label.Contains(TEXT("_Head_"))?2u:(Label.Contains(TEXT("_Torso_"))?1u:0u);
        Covered=static_cast<uint8>(Covered | (1u<<Part));
        UMaterialInstanceDynamic* Instance=Costume->CreateDynamicMaterialInstance(I,Source);
        if (!Instance) return false;
        Surface.Add(Instance);
        Regions.Add(Part);
    }
    if (Covered!=7)
    {
        UE_LOG(LogYunQue,Error,TEXT("Expected Xuanyi Body, Torso and Head materials, mask %d."),static_cast<int32>(Covered));
        return false;
    }
    return true;
}

bool AYQExplorer::Dress()
{
    Pose.Sample(State,Gaze);
    if (!Deformer.Apply(*Costume,Pose.bones.data(),YQ::Count)) return false;
    const float Cover[3]={static_cast<float>(State.lens.legOpacity),static_cast<float>(State.lens.torsoOpacity),
                          static_cast<float>(State.lens.headOpacity)};
    static const FName OpacityName(TEXT("Visibility"));
    for (int32 I=0;I<Surface.Num();++I)
    {
        const int32 K=Regions[I];
        if (!FMath::IsNearlyEqual(LastCover[K],Cover[K],.0001f))
            Surface[I]->SetScalarParameterValue(OpacityName,Cover[K]);
    }
    for(int32 I=0;I<3;++I) LastCover[I]=Cover[I];
    return true;
}

void AYQExplorer::BounceLight()
{
    // Tied to the courtyard and its wall, independent of the orbit and facing.
    const double S=YQ::Hall::Chainage(State.feet);
    const YQ::V N=YQ::Hall::Normal(S);
    const YQ::V F=YQ::Hall::Forward(S);
    CloudReturn->SetWorldLocation(YQ::WorldVector(State.feet+F*146.-N*143.+YQ::Z*217.));
    JadeReturn->SetWorldLocation(YQ::WorldVector(State.feet-F*162.+N*115.+YQ::Z*163.));
}

void AYQExplorer::StepAudio()
{
    if (State.stepEvents<=0 || Steps.IsEmpty() || FootstepGain<=0.f || bRunProbe) return;
    // Alternating heel samples. Pick a different take on successive strides.
    const int32 Step=State.contacts;
    const int32 I=State.Footstep(LastStep)%Steps.Num();
    LastStep=I;
    // Level-match the first 300 ms after K-weighting, leaving about two dB
    // of natural variation between consecutive contacts at the same speed.
    constexpr float Trim[8]={.9547f,1.0959f,1.135f,.9852f,.757f,.8772f,.9616f,.9083f};
    const float StepGain=FMath::IsFinite(FootstepGain)?FMath::Clamp(FootstepGain,0.f,2.f):.85f;
    const float Gain=StepGain*Trim[I]*static_cast<float>(State.contactWeight*.866);
    const float Pitch=static_cast<float>(.949+.116*State.running+.019*std::sin(Step*2.157));
    UGameplayStatics::PlaySound2D(this,Steps[I].Get(),Gain,Pitch);
}

void AYQExplorer::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    APlayerController* PC=Cast<APlayerController>(GetController());
    YQ::Controls Input;
    if (bRunProbe)
    {
        if (!bInputReady && PC && PC->IsLocalPlayerController()) PrepareInput(*PC);
        Input=ProbeInput();
    }
    else
    {
        if (!PC || !PC->IsLocalPlayerController()) return;
        Input=ReadInput(*PC);
    }
    Tune();
    Input.toggle=Input.toggle!=bPendingToggle;
    bPendingToggle=false;
    State.Advance(Input,bRunProbe?1./60.:static_cast<double>(DeltaSeconds));
    Follow(true);
    Gaze.Update(State,bRunProbe?1./60.:static_cast<double>(DeltaSeconds));
    BounceLight();
    if (PC) PC->SetControlRotation(GetViewRotation());
    if (bCostumeBound)
    {
        // Registration or a render-state refresh can temporarily remove
        // the component's pose buffer. Never leave a frozen visible mesh.
        const bool bValidPose=Dress();
        if (bValidPose!=bHasCostume)
        {
            bHasCostume=bValidPose;
            Costume->SetVisibility(bValidPose);
            if (!bValidPose) UE_LOG(LogYunQue,Error,TEXT("Lost the Xuanyi pose buffer, retrying next tick."));
        }
    }
    StepAudio();
    if (bRunProbe) Probe();
}

void AYQExplorer::CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult)
{
    if (!bHasLens)
    {
        Super::CalcCamera(DeltaTime,OutResult);
        return;
    }
    OutResult=FMinimalViewInfo();
    OutResult.Location=GetPawnViewLocation();
    OutResult.Rotation=GetViewRotation();
    OutResult.FOV=static_cast<float>(State.lens.fov);
    OutResult.DesiredFOV=OutResult.FOV;
    OutResult.AspectRatio=16.f/9.f;
    OutResult.bConstrainAspectRatio=false;
    OutResult.PerspectiveNearClipPlane=2.5f;
    OutResult.ProjectionMode=ECameraProjectionMode::Perspective;
    OutResult.PostProcessBlendWeight=0.f;
}

FVector AYQExplorer::GetPawnViewLocation() const
{
    return bHasLens?YQ::WorldVector(State.lens.eye):Super::GetPawnViewLocation();
}

FRotator AYQExplorer::GetViewRotation() const
{
    if (!bHasLens) return Super::GetViewRotation();
    return FRotator(State.lens.pitch*YQ::Degrees,State.lens.yaw*YQ::Degrees,State.lens.roll*YQ::Degrees);
}

FVector AYQExplorer::GetVelocity() const
{
    return YQ::WorldVector(State.velocity);
}
