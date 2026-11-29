#pragma once

#include "CoreMinimal.h"

/**
 * Paths of the placeholder assets used by the graybox.
 *
 * The mannequin content is copied from the engine by Tools/Setup-EpicContent.ps1
 * and is not part of the repository. Every user of these paths has to cope with
 * a missing asset.
 */
namespace MilAssets
{
	inline const TCHAR* const PlayerMesh = TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple");
	inline const TCHAR* const EnemyMesh = TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple");
	inline const TCHAR* const AnimClass = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C");

	inline const TCHAR* const AnimIdle = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle");
	inline const TCHAR* const AnimAttack1 = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01");
	inline const TCHAR* const AnimAttack2 = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_02.MM_Attack_02");
	inline const TCHAR* const AnimAttack3 = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_03.MM_Attack_03");
	inline const TCHAR* const AnimHeavyAttack = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_ChargedAttack.MM_ChargedAttack");
	inline const TCHAR* const AnimDodge = TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Dash.MM_Dash");
	inline const TCHAR* const AnimHitLight = TEXT("/Game/Characters/Mannequins/Anims/Rifle/HitReact/MM_HitReact_Front_Lgt_01.MM_HitReact_Front_Lgt_01");
	inline const TCHAR* const AnimHitHeavy = TEXT("/Game/Characters/Mannequins/Anims/Rifle/HitReact/MM_HitReact_Front_Hvy_01.MM_HitReact_Front_Hvy_01");
	inline const TCHAR* const AnimDeath = TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01.MM_Death_Front_01");

	inline const TCHAR* const ShapeCube = TEXT("/Engine/BasicShapes/Cube.Cube");
	inline const TCHAR* const ShapeCylinder = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	inline const TCHAR* const ShapeCone = TEXT("/Engine/BasicShapes/Cone.Cone");

	inline const TCHAR* const BrazierMesh = TEXT("/Game/Millennium/Props/SM_Brazier.SM_Brazier");
	inline const TCHAR* const FlameMaterial = TEXT("/Game/Millennium/Materials/M_Flame.M_Flame");

	/** Translucent material of the echoes. Created by Tools/unreal/build_content.py. */
	inline const TCHAR* const EchoMaterial = TEXT("/Game/Millennium/Materials/M_Echo.M_Echo");

	/** Recordings of the dialogue lines, imported by Tools/unreal/import_voices.py. */
	inline const TCHAR* const VoiceFolder = TEXT("/Game/Millennium/Audio/VO");

	/** Material of the stand-in guard marker. */
	inline const TCHAR* const GuardMaterial = TEXT("/Game/Millennium/Materials/M_Steel.M_Steel");

	/** Weapons modelled in Blender by Tools/blender/make_weapons.py. */
	inline const TCHAR* const SwordMesh = TEXT("/Game/Millennium/Props/SM_ArmingSword.SM_ArmingSword");
	inline const TCHAR* const ShieldMesh = TEXT("/Game/Millennium/Props/SM_RoundShield.SM_RoundShield");

	/**
	 * Bones of the character skeleton that hold the weapons. The matching grip
	 * offsets are measured by Tools/unreal/measure_hand_grip.py.
	 */
	inline const FName RightHandSocket = TEXT("hand_r");
	inline const FName LeftHandSocket = TEXT("hand_l");

	/** Loads an asset by path and returns null without a warning if it does not exist. */
	template <typename T>
	T* Load(const TCHAR* Path)
	{
		return Cast<T>(StaticLoadObject(T::StaticClass(), nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet));
	}
}
