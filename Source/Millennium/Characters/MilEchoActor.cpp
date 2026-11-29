#include "Characters/MilEchoActor.h"

#include "Animation/AnimSequenceBase.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/MilAssetPaths.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AMilEchoActor::AMilEchoActor()
{
	PrimaryActorTick.bCanEverTick = false;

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
	Glow->SetIntensity(900.f);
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
