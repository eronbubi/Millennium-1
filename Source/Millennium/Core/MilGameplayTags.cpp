#include "Core/MilGameplayTags.h"

namespace MilTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dead, "State.Dead", "The character is dead.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Attacking, "State.Attacking", "A melee attack is in progress.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dodging, "State.Dodging", "A dodge is in progress.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Invulnerable, "State.Invulnerable", "Incoming hits are evaded.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Blocking, "State.Blocking", "Frontal hits are blocked for stamina.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Staggered, "State.Staggered", "The character reels and cannot act.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Shieldwall, "State.Shieldwall", "Hale's ghost shield blocks frontal hits.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_EchoSuppressed, "State.EchoSuppressed", "Echo abilities cannot be used.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Attack, "Ability.Attack", "Any melee attack.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Attack_Light, "Ability.Attack.Light", "Light attack combo.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Attack_Heavy, "Ability.Attack.Heavy", "Heavy attack.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Attack_Slam, "Ability.Attack.Slam", "Ground slam that hits everyone around the attacker.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Attack_Charge, "Ability.Attack.Charge", "Running charge across the arena.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Dodge, "Ability.Dodge", "Dodge with a short invulnerable window.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Block, "Ability.Block", "Hold to block frontal hits.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Echo, "Ability.Echo", "Any echo of the fallen.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Echo_Hale, "Ability.Echo.Hale", "Hale, the Shieldbearer.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Echo_Runa, "Ability.Echo.Runa", "Runa, the Field Medic.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Echo_Hale, "Cooldown.Echo.Hale", "Cooldown of Hale's echo.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Echo_Runa, "Cooldown.Echo.Runa", "Cooldown of Runa's echo.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Slam, "Cooldown.Slam", "Cooldown of the ground slam.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Charge, "Cooldown.Charge", "Cooldown of the charge.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Effect_Mend, "Effect.Mend", "Runa's healing over time is active.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Damage, "Data.Damage", "Health damage of a hit.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Poise, "Data.Poise", "Poise damage of a hit.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Heal, "Data.Heal", "Healing amount, per tick for periodic effects.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Duration, "Data.Duration", "Duration of an effect in seconds.");
}
