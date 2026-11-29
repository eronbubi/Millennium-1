#include "World/MilBrazier.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/MilAssetPaths.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AMilBrazier::AMilBrazier()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Bowl = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bowl"));
	Bowl->SetupAttachment(Root);
	Bowl->SetMobility(EComponentMobility::Movable);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(MilAssets::ShapeCone);

	Flame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Flame"));
	Flame->SetupAttachment(Root);
	Flame->SetMobility(EComponentMobility::Movable);
	Flame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Flame->SetCastShadow(false);
	if (ConeMesh.Succeeded())
	{
		Flame->SetStaticMesh(ConeMesh.Object);
	}

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Root);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetLightColor(FLinearColor(1.f, 0.60f, 0.30f));
	Light->SetSourceRadius(12.f);
}

void AMilBrazier::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplySettings();

	// Every fire flickers on its own.
	Seed = FMath::Fmod(FMath::Abs(static_cast<float>(Transform.GetLocation().X * 0.013 + Transform.GetLocation().Y * 0.029)), 100.f);
}

void AMilBrazier::ApplySettings()
{
	UStaticMesh* BowlMesh = bShowBowl ? MilAssets::Load<UStaticMesh>(MilAssets::BrazierMesh) : nullptr;
	Bowl->SetStaticMesh(BowlMesh);
	Bowl->SetVisibility(BowlMesh != nullptr);
	Bowl->SetCollisionEnabled(BowlMesh ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);

	if (UMaterialInterface* FlameMaterial = MilAssets::Load<UMaterialInterface>(MilAssets::FlameMaterial))
	{
		Flame->SetMaterial(0, FlameMaterial);
	}

	// The engine cone is one metre high and wide, with its origin in the middle.
	FlameBaseScale = FVector(FlameHeight * 0.0042f, FlameHeight * 0.0042f, FlameHeight * 0.01f);
	Flame->SetRelativeScale3D(FlameBaseScale);
	Flame->SetRelativeLocation(FVector(0.f, 0.f, FireOffset + FlameHeight * 0.5f));

	Light->SetRelativeLocation(FVector(0.f, 0.f, FireOffset + FlameHeight * 0.6f));
	Light->SetIntensity(LightIntensity);
	Light->SetAttenuationRadius(LightRadius);
	Light->SetCastShadows(bCastShadows);
}

void AMilBrazier::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Time = GetWorld()->GetTimeSeconds() + Seed;
	const float Slow = FMath::PerlinNoise1D(Time * 2.3f);
	const float Fast = FMath::PerlinNoise1D(Time * 9.1f + 17.f);

	Light->SetIntensity(LightIntensity * (0.86f + 0.14f * Slow + 0.08f * Fast));

	const float Width = 1.f + 0.10f * Fast;
	const float Height = 1.f + 0.22f * Slow + 0.10f * Fast;
	Flame->SetRelativeScale3D(FlameBaseScale * FVector(Width, Width, Height));
	Flame->SetRelativeLocation(FVector(0.f, 0.f, FireOffset + FlameHeight * 0.5f * Height));
}
