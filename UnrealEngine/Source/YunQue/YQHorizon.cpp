#include "YQHorizon.h"
#include "YQExplorer.h"
#include "YunQue.h"
#include "Logic/YQLayout.h"
#include "Components/AudioComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

AYQHorizon::AYQHorizon()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
    Axis=CreateDefaultSubobject<USceneComponent>(TEXT("CourtDatum"));
    SetRootComponent(Axis);
    SkyCentre=CreateDefaultSubobject<USceneComponent>(TEXT("Observer"));
    SkyCentre->SetupAttachment(Axis);
    Courier=CreateDefaultSubobject<USceneComponent>(TEXT("DistantFlight"));
    Courier->SetupAttachment(Axis);
    auto Shell=[this](FName Label,USceneComponent* Attach,int32 Layer)
    {
        UStaticMeshComponent* Part=CreateDefaultSubobject<UStaticMeshComponent>(Label);
        Part->SetupAttachment(Attach);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        Part->SetAffectDistanceFieldLighting(false);
        Part->SetTranslucentSortPriority(Layer);
        return Part;
    };
    Vault=Shell(TEXT("UpperSky"),SkyCentre.Get(),0);
    Moon=Shell(TEXT("LunarHighlands"),SkyCentre.Get(),1);
    Wreath=Shell(TEXT("MoonVeil"),SkyCentre.Get(),2);
    Bank=Shell(TEXT("CloudSea"),Axis.Get(),3);
    Gilt=Shell(TEXT("GiltCourier"),Courier.Get(),0);
    Silk=Shell(TEXT("TrailingSilk"),Courier.Get(),0);
    // The composition is defined from the first optical centre. The backgrounds
    // follow translation, never the player's yaw or pitch.
    SkyCentre->SetRelativeLocation(FVector(-1712.9999,0.,323.));
    Moon->SetRelativeLocation(FVector(-612925.1349,-579614.5508,48936.0729));
    Guardian=CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Chizun"));
    Guardian->SetupAttachment(Axis);
    Guardian->SetMobility(EComponentMobility::Movable);
    Guardian->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Guardian->SetGenerateOverlapEvents(false);
    Guardian->SetCanEverAffectNavigation(false);
    Guardian->SetCastShadow(true);
    Guardian->SetVisibility(false);
    Guardian->SetBoundsScale(1.07f);
}

void AYQHorizon::AssembleHorizon()
{
#if WITH_EDITOR
    Modify();
#endif
    const auto Set=[](UStaticMeshComponent& Target,const TCHAR* Name)
    {
#if WITH_EDITOR
        Target.Modify();
#endif
        if (UStaticMesh* Shape=YQ::Resolve<UStaticMesh>(TEXT("Meshes"),Name))
            Target.SetStaticMesh(Shape);
    };
    Set(*Vault,TEXT("SM_Sky_vault"));
    Set(*Bank,TEXT("SM_Sea_of_clouds"));
    Set(*Moon,TEXT("SM_Luna_maria_highlands"));
    Set(*Wreath,TEXT("SM_Wreath_lunar_veils"));
    Set(*Gilt,TEXT("SM_Luminous_courier_golden_head"));
    Set(*Silk,TEXT("SM_Luminous_courier_sea_of_silk"));
    Courier->SetRelativeScale3D(FVector(18.47237));
    Courier->SetVisibility(bShowCourier,true);
    Drift(FVector(-1712.9999,0.,323.),YQ::Hall::Spawn());
}

bool AYQHorizon::IsHorizonReady() const
{
    return Vault->GetStaticMesh() && Bank->GetStaticMesh() && Moon->GetStaticMesh() &&
           Wreath->GetStaticMesh() && Gilt->GetStaticMesh() && Silk->GetStaticMesh();
}

bool AYQHorizon::IsGuardianReady() const
{
    return !bShowGuardian || (Clip.IsReady() && Joints.IsBound() && bPoseValid);
}

bool AYQHorizon::VerifyGuardianPose() const
{
    if (!bShowGuardian) return true;
    if (!IsGuardianReady() || !Event.visible || !bVisibleLast || !Guardian->IsVisible()) return false;
    for (int I=0;I<YQ::CloudSerpent::BoneCount;++I)
    {
        const int32 Index=Guardian->GetBoneIndex(FName(UTF8_TO_TCHAR(Clip.joints[I].name)));
        if (Index==INDEX_NONE) return false;
        const FVector Expected=Guardian->GetComponentTransform().TransformPosition(
            YQ::WorldVector(Gesture[I].point(Clip.joints[I].pivot)));
        if (!Expected.Equals(Guardian->GetBoneTransform(Index).GetTranslation(),1.)) return false;
    }
    return true;
}

bool AYQHorizon::OpenClip()
{
    const FString File=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("YunQueMotion"),TEXT("Chizun.yqm"));
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes,*File) || !Clip.Load(Bytes.GetData(),Bytes.Num()))
    {
        UE_LOG(LogYunQue,Error,TEXT("Could not read the 20 s guardian motion from %s."),*File);
        return false;
    }
    USkeletalMesh* Mesh=YQ::Resolve<USkeletalMesh>(TEXT("Actors"),TEXT("SK_Chizun"));
    if (!Mesh) return false;
    TArray<FName> Names;
    TArray<FVector> Pivots;
    for (const auto& J:Clip.joints)
    {
        Names.Emplace(UTF8_TO_TCHAR(J.name));
        Pivots.Add(YQ::WorldVector(J.pivot));
    }
    if (!Joints.Bind(*Guardian,*Mesh,Names,Pivots)) return false;
    return Clip.Sample(0.,Gesture) && Joints.Apply(*Guardian,Gesture.data(),YQ::CloudSerpent::BoneCount);
}

void AYQHorizon::Drift(const FVector& Eye,const YQ::V& Position)
{
    const double T=Elapsed;
    SkyCentre->SetWorldLocation(Eye);
    // No endless spin of the sunlight. Slow counter-motion of distinct cloud layers.
    Vault->SetRelativeRotation(FRotator(0.,1.36*std::sin(.028*T),0.));
    Bank->SetWorldLocationAndRotation(YQ::WorldVector(YQ::BankOrigin(Position)),
                                      FRotator(0.,7.15*std::sin(.036*T)+1.14*std::sin(.079*T),0.));
    Wreath->SetRelativeRotation(FRotator(0.,2.42*std::sin(.057*T),0.));
    if (!bShowCourier) return;
    // This second figure moves independently around the sunken courtyard. Both parts
    // share a pivot. The tail remains below the clouds as the head traces the horizon.
    const double A=-1.73+.0131*T;
    const double R=108500.+3200.*std::sin(.065*T);
    const double H=42100.+6800.*std::sin(.052*T)+755.*std::sin(.193*T);
    const FVector At(-YQ::Hall::Radius+R*std::cos(A),-R*std::sin(A),H);
    const FRotator Turn(0.,83.-A*YQ::Degrees,0.);
    Courier->SetWorldLocationAndRotation(At,Turn);
    Gilt->SetRelativeRotation(FRotator(7.14+3.01*std::sin(.51*T),
                                    3.96+3.8*std::sin(.39*T),-1.68+3.11*std::sin(.64*T)));
    Silk->SetRelativeRotation(FRotator(.42*std::cos(.23*T),-.395+1.39*std::sin(.39*T),0.));
}

void AYQHorizon::Soundscape()
{
    SoundscapeGain=FMath::IsFinite(SoundscapeGain)?FMath::Clamp(SoundscapeGain,0.f,2.f):.78f;
    if (SoundscapeGain<=0.f) return;
    WindVolume=FMath::Clamp(SoundscapeGain,0.f,2.f)*.701f;
    if (USoundBase* Wind=YQ::Resolve<USoundBase>(TEXT("Sound"),TEXT("SW_Air")))
        Air=UGameplayStatics::SpawnSound2D(this,Wind,WindVolume);
    BellSound=YQ::Resolve<USoundBase>(TEXT("Sound"),TEXT("SW_ThreeBells"));
    CallSound=YQ::Resolve<USoundBase>(TEXT("Sound"),TEXT("SW_Chizun"));
    SurfSound=YQ::Resolve<USoundBase>(TEXT("Sound"),TEXT("SW_Wash"));
    Falloff=NewObject<USoundAttenuation>(this);
    Falloff->Attenuation.bAttenuate=true;
    Falloff->Attenuation.bSpatialize=true;
    Falloff->Attenuation.AttenuationShapeExtents=FVector(3560.,0.,0.);
    Falloff->Attenuation.FalloffDistance=14300.f;
}

void AYQHorizon::RingBell(const YQ::V& Position)
{
    if (!BellSound || Elapsed<NextBell) return;
    ++Chime;
    const double Relative=(YQ::Hall::Chainage(Position)-YQ::Promenade::BellAt(0))/YQ::Promenade::BellSpacing;
    const int32 Index=FMath::Clamp(static_cast<int32>(std::round(Relative)),0,YQ::Hall::Bays-1);
    const YQ::V Place=YQ::Hall::Place(YQ::Promenade::BellAt(Index),YQ::Promenade::BellRadius,YQ::Promenade::BellZ);
    constexpr float Tones[5]={1.f,.891f,1.12246f,.74915f,.943874f};
    UGameplayStatics::PlaySoundAtLocation(this,BellSound.Get(),YQ::WorldVector(Place),
        SoundscapeGain*.66f,Tones[(Index+Chime)%5],0.f,Falloff.Get());
    NextBell=Elapsed+14.7+4.58*std::sin(Chime*2.194);
}

void AYQHorizon::MoveGuardian(float DeltaSeconds,const YQ::V& Position)
{
    if (!bShowGuardian || !Joints.IsBound()) return;
    Event.Update(DeltaSeconds,Position);
    // Resolve delayed registration while the dragon is still below the clouds.
    // A successful pose write must never make it visible before its cue.
    if (Event.visible || !bPoseValid)
    {
        if (!Clip.Sample(Event.Seconds(),Gesture) ||
            !Joints.Apply(*Guardian,Gesture.data(),YQ::CloudSerpent::BoneCount))
        {
            if (bPoseValid) UE_LOG(LogYunQue,Error,TEXT("Chizun lost its pose buffer, retrying next tick."));
            Guardian->SetVisibility(false);
            bVisibleLast=false;
            bPoseValid=false;
            return;
        }
        bPoseValid=true;
        if (Event.surge && SurfSound)
            UGameplayStatics::PlaySoundAtLocation(this,SurfSound.Get(),FVector(-6560.,-5230.,-768.),
                                                  SoundscapeGain*.83f,1.f,0.f,Falloff.Get());
        if (Event.call && CallSound)
        {
            const YQ::V Head=Gesture[1].point(Clip.joints[1].pivot);
            UGameplayStatics::PlaySoundAtLocation(this,CallSound.Get(),YQ::WorldVector(Head),
                                                  SoundscapeGain,1.f,0.f,Falloff.Get());
        }
    }
    if (Event.visible!=bVisibleLast) Guardian->SetVisibility(Event.visible);
    bVisibleLast=Event.visible;
}

void AYQHorizon::BeginPlay()
{
    Super::BeginPlay();
    if (!IsHorizonReady()) AssembleHorizon();
    Courier->SetVisibility(bShowCourier,true);
#if !UE_BUILD_SHIPPING
    bTestFlight=FParse::Param(FCommandLine::Get(),TEXT("YunQueSelfTest"));
#endif
    if (bShowGuardian)
    {
        bPoseValid=OpenClip();
        if (!Joints.IsBound()) UE_LOG(LogYunQue,Error,TEXT("Guardian initialization failed."));
    }
    if (APawn* Player=UGameplayStatics::GetPlayerPawn(this,0)) AddTickPrerequisiteActor(Player);
    Soundscape();
}

void AYQHorizon::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (IsValid(Air.Get())) Air->Stop();
    Super::EndPlay(EndPlayReason);
}

void AYQHorizon::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    // Use the pawn's fixed test clock, even if the host drops frames or
    // renders faster than the 4.2 s entrance delay. Play uses real time.
    const float Step=bTestFlight?1.f/60.f:(FMath::IsFinite(DeltaSeconds)?DeltaSeconds:0.f);
    Elapsed+=YQ::Bound(Step,0.,.2);
    if (bTestFlight && !GIsEditor && Elapsed>30.)
    {
        // Never let a missing or inactive player leave Verify running forever.
        bTestFlight=false;
        const FString Result=TEXT("FAIL | No completion after 1800 horizon ticks. Check PlayerStart and YQGameMode.");
        const FString Report=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("YunQue_Runtime.txt"));
        FFileHelper::SaveStringToFile(Result,*Report,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        UE_LOG(LogYunQue,Error,TEXT("%s"),*Result);
        FPlatformMisc::RequestExitWithStatus(false,1,TEXT("YunQueTestTimeout"));
        return;
    }
    APawn* Player=UGameplayStatics::GetPlayerPawn(this,0);
    if (!Player) return;
    const YQ::V P=YQ::LocalVector(Player->GetActorLocation());
    Drift(Player->GetPawnViewLocation(),P);
    // The columns shelter the inner side. Let the wind open out gently
    // as the player approaches the rail, without restarting the stereo loop.
    if (IsValid(Air.Get()))
    {
        const double Open=YQ::Smooth(YQ::Hall::Outside-80.,YQ::Hall::Inside+125.,YQ::Hall::Radial(P));
        const float Volume=FMath::Clamp(SoundscapeGain,0.f,2.f)*static_cast<float>(.472+.248*Open);
        if (std::abs(Volume-WindVolume)>.0025f)
        {
            WindVolume=Volume;
            Air->SetVolumeMultiplier(WindVolume);
        }
    }
    MoveGuardian(Step,P);
    if (bShowGuardian && Event.visible && bVisibleLast && Clip.IsReady())
        if (AYQExplorer* Explorer=Cast<AYQExplorer>(Player))
            Explorer->NoticeGuardian(Gesture[1].point(Clip.joints[1].pivot));
    RingBell(P);
}
