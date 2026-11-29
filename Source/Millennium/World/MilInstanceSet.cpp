#include "World/MilInstanceSet.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

AMilInstanceSet::AMilInstanceSet()
{
	PrimaryActorTick.bCanEverTick = false;

	Instances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("Instances"));
	Instances->SetMobility(EComponentMobility::Static);
	SetRootComponent(Instances);
}

void AMilInstanceSet::SetInstances(UStaticMesh* Mesh, const TArray<FTransform>& Transforms, float CullDistance, bool bCollision, bool bCastShadow)
{
	Instances->ClearInstances();
	Instances->SetStaticMesh(Mesh);
	Instances->SetCollisionProfileName(bCollision ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
	Instances->SetCastShadow(bCastShadow);
	Instances->SetCullDistances(CullDistance > 0.f ? FMath::RoundToInt32(CullDistance * 0.8f) : 0, FMath::RoundToInt32(CullDistance));
	Instances->AddInstances(Transforms, false, true);
	Modify();
}

int32 AMilInstanceSet::GetInstanceCount() const
{
	return Instances->GetInstanceCount();
}
