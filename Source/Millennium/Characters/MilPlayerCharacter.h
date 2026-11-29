#pragma once

#include "CoreMinimal.h"
#include "Characters/MilCharacterBase.h"
#include "MilPlayerCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
struct FInputActionValue;

/**
 * Eskil. Third-person camera, movement, lock-on and the mapping from input to
 * abilities. All input assets are created in code, so the character works
 * without any Blueprint.
 *
 * The Input* and Press/Release functions are the single entry point for both
 * the real input and the automated smoke test.
 */
UCLASS()
class MILLENNIUM_API AMilPlayerCharacter : public AMilCharacterBase
{
	GENERATED_BODY()

public:
	AMilPlayerCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void FaceAttackDirection() override;
	virtual FVector GetDodgeDirection() const override;
	virtual void OnHitDealt(AMilCharacterBase* Victim, EMilHitResult Result) override;
	virtual void OnHitTaken(const FMilHitInfo& Hit, EMilHitResult Result) override;

	/** Freezes the game for a moment to give a hit weight. Seconds are real time. */
	void RequestHitStop(float RealSeconds);

	/** Shakes the camera. Strength is the largest offset in centimetres. */
	void AddCameraShake(float Strength);

	/** Movement input. X is right, Y is forward, both in the range -1 to 1. */
	void InputMove(const FVector2D& Axis);

	/** Camera input in degrees. X turns right, Y looks up. */
	void InputLook(const FVector2D& Degrees);

	/** An ability input was pressed. Starts the ability, chains it, or buffers the press. */
	void PressAbility(const FGameplayTag& Tag);

	/** An ability input was released. */
	void ReleaseAbility(const FGameplayTag& Tag);

	/** Locks the camera onto the best enemy in view, or releases the lock. */
	void ToggleLockOn();

	AMilCharacterBase* GetLockTarget() const { return LockTarget.Get(); }

	/** Mouse sensitivity in degrees per input unit. */
	UPROPERTY(EditAnywhere, Category = "Camera")
	float MouseSensitivity = 2.5f;

	/** Gamepad turn rate in degrees per second at full tilt. */
	UPROPERTY(EditAnywhere, Category = "Camera")
	FVector2D StickTurnRate = FVector2D(150.f, 95.f);

	UPROPERTY(EditAnywhere, Category = "Camera")
	float LockOnRange = 1800.f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float LockOnBreakRange = 2600.f;

	/** Seconds a failed ability press stays buffered. */
	UPROPERTY(EditAnywhere, Category = "Input")
	float InputBufferTime = 0.35f;

protected:
	virtual void BeginPlay() override;
	virtual void GrantStartupAbilities() override;

private:
	void CreateInputAssets();
	void UpdateLockOn(float DeltaSeconds);
	bool CanMove() const;
	FVector GetInputWorldDirection() const;
	AMilCharacterBase* FindLockTarget() const;
	AMilCharacterBase* FindNearestHostile(float MaxDistance) const;

	void OnMove(const FInputActionValue& Value);
	void OnMoveStopped(const FInputActionValue& Value);
	void OnLookMouse(const FInputActionValue& Value);
	void OnLookStick(const FInputActionValue& Value);
	void OnLookStickStopped(const FInputActionValue& Value);
	void OnLightPressed();
	void OnHeavyPressed();
	void OnDodgePressed();
	void OnBlockPressed();
	void OnBlockReleased();
	void OnEchoHalePressed();
	void OnEchoRunaPressed();
	void OnLockPressed();

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	/** Closer than this to Eskil's chest, the camera no longer shows his body. */
	UPROPERTY(EditAnywhere, Category = "Camera")
	float CameraHideDistance = 85.f;

	bool bBodyHiddenFromCamera = false;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY()
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY()
	TObjectPtr<UInputAction> LookMouseAction;

	UPROPERTY()
	TObjectPtr<UInputAction> LookStickAction;

	UPROPERTY()
	TObjectPtr<UInputAction> LightAction;

	UPROPERTY()
	TObjectPtr<UInputAction> HeavyAction;

	UPROPERTY()
	TObjectPtr<UInputAction> DodgeAction;

	UPROPERTY()
	TObjectPtr<UInputAction> BlockAction;

	UPROPERTY()
	TObjectPtr<UInputAction> EchoHaleAction;

	UPROPERTY()
	TObjectPtr<UInputAction> EchoRunaAction;

	UPROPERTY()
	TObjectPtr<UInputAction> LockAction;

	TWeakObjectPtr<AMilCharacterBase> LockTarget;

	FVector2D MoveAxis = FVector2D::ZeroVector;
	FVector2D StickLookAxis = FVector2D::ZeroVector;

	FGameplayTag BufferedTag;
	double BufferedUntil = 0.0;
	bool bBlockHeld = false;

	FVector BaseCameraOffset = FVector::ZeroVector;
	float CameraShakeStrength = 0.f;
	double HitStopEndRealTime = 0.0;
};
