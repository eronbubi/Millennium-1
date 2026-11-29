#include "World/MilGate.h"

#include "Components/StaticMeshComponent.h"
#include "Core/MilAssetPaths.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Game/MilRunState.h"
#include "Materials/MaterialInterface.h"
#include "Millennium.h"
#include "UObject/ConstructorHelpers.h"

AMilGate::AMilGate()
{
	PrimaryActorTick.bCanEverTick = true;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	LeftHinge = CreateDefaultSubobject<USceneComponent>(TEXT("LeftHinge"));
	LeftHinge->SetupAttachment(RootComponent);
	RightHinge = CreateDefaultSubobject<USceneComponent>(TEXT("RightHinge"));
	RightHinge->SetupAttachment(RootComponent);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(MilAssets::ShapeCube);
	LeftLeaf = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftLeaf"));
	LeftLeaf->SetupAttachment(LeftHinge);
	RightLeaf = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightLeaf"));
	RightLeaf->SetupAttachment(RightHinge);
	for (UStaticMeshComponent* Leaf : { LeftLeaf.Get(), RightLeaf.Get() })
	{
		Leaf->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		if (CubeMesh.Succeeded())
		{
			Leaf->SetStaticMesh(CubeMesh.Object);
		}
	}
}

void AMilGate::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Layout();
}

void AMilGate::Layout()
{
	const float Half = Width * 0.5f;
	LeftHinge->SetRelativeLocation(FVector(0.f, -Half, 0.f));
	RightHinge->SetRelativeLocation(FVector(0.f, Half, 0.f));

	// The engine cube is one metre wide with its origin in the middle.
	const FVector Scale(Thickness / 100.f, Half / 100.f, Height / 100.f);
	LeftLeaf->SetRelativeLocationAndRotation(FVector(0.f, Half * 0.5f, Height * 0.5f), FRotator::ZeroRotator);
	RightLeaf->SetRelativeLocationAndRotation(FVector(0.f, -Half * 0.5f, Height * 0.5f), FRotator::ZeroRotator);
	LeftLeaf->SetRelativeScale3D(Scale);
	RightLeaf->SetRelativeScale3D(Scale);
	if (LeafMaterial)
	{
		LeftLeaf->SetMaterial(0, LeafMaterial);
		RightLeaf->SetMaterial(0, LeafMaterial);
	}
}

void AMilGate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bOpening)
	{
		const float Now = GetWorld()->GetTimeSeconds();
		if (Now < NextCheckTime)
		{
			return;
		}
		NextCheckTime = Now + 0.25f;
		const UGameInstance* GameInstance = GetGameInstance();
		const UMilRunState* RunState = GameInstance ? GameInstance->GetSubsystem<UMilRunState>() : nullptr;
		if (!RunState || RequiredFlag.IsNone() || !RunState->HasFlag(RequiredFlag))
		{
			return;
		}
		bOpening = true;
		UE_LOG(LogMillennium, Log, TEXT("MIL_GATE %s opens (flag %s)."), *GetName(), *RequiredFlag.ToString());
	}

	OpenAmount = FMath::Min(1.f, OpenAmount + DeltaSeconds / FMath::Max(0.1f, OpenTime));
	// Heavy leaves: slow start, slow stop.
	const float Angle = 100.f * FMath::InterpEaseInOut(0.f, 1.f, OpenAmount, 2.f);
	LeftHinge->SetRelativeRotation(FRotator(0.f, -Angle, 0.f));
	RightHinge->SetRelativeRotation(FRotator(0.f, Angle, 0.f));
	if (IsOpen())
	{
		SetActorTickEnabled(false);
	}
}
