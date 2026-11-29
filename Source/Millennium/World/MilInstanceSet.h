#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MilInstanceSet.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UStaticMesh;

/**
 * Many copies of one mesh drawn together: a forest, a field of rocks, grass.
 * Filled by the level script (Tools/unreal/build_content.py); the instances
 * are saved with the level.
 */
UCLASS()
class MILLENNIUM_API AMilInstanceSet : public AActor
{
	GENERATED_BODY()

public:
	AMilInstanceSet();

	/**
	 * Replaces all instances.
	 * @param Mesh         The mesh every instance shows.
	 * @param Transforms   One transform per instance, in world space.
	 * @param CullDistance Instances farther away than this are not drawn, in cm. Zero draws all.
	 * @param bCollision   Characters collide with the instances.
	 * @param bCastShadow  The instances cast shadows.
	 */
	UFUNCTION(BlueprintCallable, Category = "Instances")
	void SetInstances(UStaticMesh* Mesh, const TArray<FTransform>& Transforms, float CullDistance, bool bCollision, bool bCastShadow);

	UFUNCTION(BlueprintPure, Category = "Instances")
	int32 GetInstanceCount() const;

private:
	UPROPERTY(VisibleAnywhere, Category = "Instances")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Instances;
};
