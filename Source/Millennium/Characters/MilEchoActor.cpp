#include "Characters/MilEchoActor.h"

#include "Animation/AnimSequenceBase.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/MilAssetPaths.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AMilEchoActor::AMilEchoActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Body = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Root);
	Body->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -96.f), FRotator(0.f, -90.f, 0.f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(MilAssets::ShapeCube);

	Shield = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shield"));
	Shield->SetupAttachment(Root);
	Shield->SetRelativeLocation(FVector(55.f, 0.f, 0.f));
	Shield->SetRelativeScale3D(FVector(0.08f, 1.5f, 1.8f));
	Shield->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shield->SetCastShadow(false);
	Shield->SetVisibility(false);
	if (CubeMesh.Succeeded())
	{
		Shield->SetStaticMesh(CubeMesh.Object);
	}

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Root);
	Glow->SetRelativeLocation(FVector(20.f, 0.f, 30.f));
	Glow->SetIntensityUnits(ELightUnits::Candelas);
	Glow->SetIntensity(35.f);
	Glow->SetAttenuationRadius(420.f);
	Glow->SetLightColor(FLinearColor(0.55f, 0.75f, 1.f));
	Glow->SetCastShadows(false);
}

void AMilEchoActor::InitEcho(FName InEchoName, bool bWithShield, float Lifetime)
{
	EchoName = InEchoName;

	UMaterialInterface* EchoMaterial = MilAssets::Load<UMaterialInterface>(MilAssets::EchoMaterial);

	if (USkeletalMesh* BodyMesh = MilAssets::Load<USkeletalMesh>(MilAssets::PlayerMesh))
	{
		Body->SetSkeletalMeshAsset(BodyMesh);
		if (UAnimSequenceBase* Idle = MilAssets::Load<UAnimSequenceBase>(MilAssets::AnimIdle))
		{
			Body->PlayAnimation(Idle, true);
		}
		if (EchoMaterial)
		{
			for (int32 Index = 0; Index < Body->GetNumMaterials(); ++Index)
			{
				Body->SetMaterial(Index, EchoMaterial);
			}
		}
	}

	Shield->SetVisibility(bWithShield);
	if (EchoMaterial)
	{
		Shield->SetMaterial(0, EchoMaterial);
	}

	SetLifeSpan(FMath::Max(0.1f, Lifetime));
}

void AMilEchoActor::Lunge(float Distance, float Duration)
{
	if (Distance <= 0.f || Duration <= 0.f)
	{
		return;
	}
	LungeSpeed = Distance / Duration;
	LungeTimeLeft = Duration;
	SetActorTickEnabled(true);
}

void AMilEchoActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Step = FMath::Min(DeltaSeconds, LungeTimeLeft);
	if (Step > 0.f)
	{
		AddActorLocalOffset(FVector(LungeSpeed * Step, 0.f, 0.f));
	}
	LungeTimeLeft -= DeltaSeconds;
	if (LungeTimeLeft <= 0.f)
	{
		SetActorTickEnabled(false);
	}
}

// --- Pulse -------------------------------------------------------------------

AMilEchoPulse::AMilEchoPulse()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(MilAssets::ShapeCylinder);

	Ring = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ring"));
	Ring->SetupAttachment(Root);
	Ring->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Ring->SetCastShadow(false);
	Ring->SetRelativeScale3D(FVector(0.2f, 0.2f, 0.02f));
	if (CylinderMesh.Succeeded())
	{
		Ring->SetStaticMesh(CylinderMesh.Object);
	}

	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(Root);
	Flash->SetRelativeLocation(FVector(0.f, 0.f, 90.f));
	Flash->SetIntensityUnits(ELightUnits::Candelas);
	Flash->SetAttenuationRadius(900.f);
	Flash->SetCastShadows(false);
}

void AMilEchoPulse::InitPulse(float Radius, float Duration, const FLinearColor& Color, float LightIntensity)
{
	TargetRadius = FMath::Max(10.f, Radius);
	TotalTime = FMath::Max(0.05f, Duration);
	StartIntensity = LightIntensity;
	Age = 0.f;

	if (UMaterialInterface* EchoMaterial = MilAssets::Load<UMaterialInterface>(MilAssets::EchoMaterial))
	{
		// The ring takes the colour of the flash: blue for echoes, red for warnings.
		UMaterialInstanceDynamic* Tinted = UMaterialInstanceDynamic::Create(EchoMaterial, this);
		Tinted->SetVectorParameterValue(TEXT("EchoColor"), Color);
		Ring->SetMaterial(0, Tinted);
	}
	Flash->SetLightColor(Color);
	Flash->SetIntensity(StartIntensity);
	SetLifeSpan(TotalTime + 0.05f);
}

void AMilEchoPulse::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;
	const float Alpha = FMath::Clamp(Age / TotalTime, 0.f, 1.f);
	// Fast at first, slowing down as it spreads. The engine cylinder is 100 cm wide.
	const float Eased = 1.f - FMath::Square(1.f - Alpha);
	const float Scale = FMath::Lerp(0.2f, TargetRadius / 50.f, Eased);
	Ring->SetRelativeScale3D(FVector(Scale, Scale, FMath::Lerp(0.03f, 0.004f, Alpha)));
	Flash->SetIntensity(StartIntensity * FMath::Square(1.f - Alpha));
}

AMilEchoPulse* AMilEchoPulse::Spawn(UWorld* World, const FVector& Location, float Radius, float Duration, const FLinearColor& Color, float LightIntensity)
{
	if (!World)
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AMilEchoPulse* Pulse = World->SpawnActor<AMilEchoPulse>(AMilEchoPulse::StaticClass(), Location, FRotator::ZeroRotator, Params);
	if (Pulse)
	{
		Pulse->InitPulse(Radius, Duration, Color, LightIntensity);
	}
	return Pulse;
}
