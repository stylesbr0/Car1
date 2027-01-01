#pragma once

// Combat numbers and state rules. Deliberately free of Unreal headers so Tests/CombatRulesTests.cpp
// can exercise them with any C++ compiler.
namespace StormfrayRules
{
	enum class EAttack : unsigned char
	{
		Strike,
		Fire,
		Ice,
		Thunder
	};

	constexpr int NumAttacks = 4;

	constexpr float MaxHealth = 100.0f;

	constexpr float StrikeDamage = 34.0f;
	constexpr float FireDamage = 16.0f;
	constexpr float IceDamage = 10.0f;
	constexpr float ThunderDamage = 22.0f;

	constexpr float BurnSeconds = 4.0f;
	constexpr float BurnDamagePerSecond = 9.0f;
	constexpr float FreezeSeconds = 4.0f;
	constexpr float StunSeconds = 0.7f;

	// Frost freezes standing dummies inside this circle. It is wide enough to see, and short of the
	// gap to the next dummy, about 660 cm.
	constexpr float FrostRadius = 280.0f;

	// Smaller than the old 900 cm circle, and still clearly wider than frost's 280 cm.
	// Thunder hits every standing dummy inside the aimed circle. The circle is the only limit.
	constexpr float ThunderRadius = 480.0f;

	constexpr float DownSeconds = 6.0f;

	constexpr float StrikeCooldownSeconds = 0.42f;
	constexpr float FireCooldownSeconds = 0.55f;
	constexpr float IceCooldownSeconds = 1.4f;
	// The wind-up is 6 seconds. Nothing shows for the first 2 seconds. Then the circle appears
	// where the player is aiming and stays there. The strike lands at 6 seconds.
	// A short 0.4 second cooldown after the strike stops the same press from starting another wind-up.
	constexpr float ThunderWindupSeconds = 6.0f;
	constexpr float ThunderCircleDelaySeconds = 2.0f;
	constexpr float ThunderWarningSeconds = ThunderWindupSeconds - ThunderCircleDelaySeconds;
	constexpr float ThunderRecoverySeconds = 0.4f;
	constexpr float ThunderCooldownSeconds = ThunderWindupSeconds + ThunderRecoverySeconds;

	// Both spells leave the same hand, so each briefly blocks the other.
	constexpr float CastHandSeconds = 0.25f;

	// A press this long before an attack is ready still counts. Must stay shorter than every
	// cooldown, or one tap could fire twice.
	constexpr float InputBufferSeconds = 0.18f;

	enum class ETargetEvent : unsigned char
	{
		None,
		KnockedDown,
		GotUp
	};

	// Health and status of one training dummy. Fire thaws ice and ice puts out fire, so a target is
	// never burning and frozen at once.
	struct FTargetState
	{
		float Health = MaxHealth;
		float BurnRemaining = 0.0f;
		float FreezeRemaining = 0.0f;
		float StunRemaining = 0.0f;
		float DownRemaining = 0.0f;

		bool IsDown() const { return DownRemaining > 0.0f; }
		bool IsBurning() const { return BurnRemaining > 0.0f; }
		bool IsFrozen() const { return FreezeRemaining > 0.0f; }
		bool IsStunned() const { return StunRemaining > 0.0f && !IsDown(); }

		void Reset() { *this = FTargetState(); }

		ETargetEvent ApplyAttack(EAttack Attack)
		{
			if (IsDown())
			{
				return ETargetEvent::None;
			}

			switch (Attack)
			{
			case EAttack::Strike:
				return Damage(StrikeDamage);

			case EAttack::Fire:
				FreezeRemaining = 0.0f;
				BurnRemaining = BurnSeconds;
				return Damage(FireDamage);

			case EAttack::Ice:
				BurnRemaining = 0.0f;
				FreezeRemaining = FreezeSeconds;
				return Damage(IceDamage);

			case EAttack::Thunder:
				return ApplyThunder();
			}

			return ETargetEvent::None;
		}

		// Every standing dummy in the blast takes the same hit and a short stun.
		// Thunder leaves burning and frozen in place.
		ETargetEvent ApplyThunder()
		{
			if (IsDown())
			{
				return ETargetEvent::None;
			}

			StunRemaining = StunSeconds;
			return Damage(ThunderDamage);
		}

		ETargetEvent Advance(float Seconds)
		{
			if (IsDown())
			{
				DownRemaining -= Seconds;
				if (DownRemaining > 0.0f)
				{
					return ETargetEvent::None;
				}
				Reset();
				return ETargetEvent::GotUp;
			}

			FreezeRemaining = CountDown(FreezeRemaining, Seconds);
			StunRemaining = CountDown(StunRemaining, Seconds);

			if (IsBurning())
			{
				const float BurnedFor = Seconds < BurnRemaining ? Seconds : BurnRemaining;
				BurnRemaining = CountDown(BurnRemaining, Seconds);
				return Damage(BurnDamagePerSecond * BurnedFor);
			}

			return ETargetEvent::None;
		}

		static float CountDown(float Remaining, float Seconds)
		{
			return Remaining > Seconds ? Remaining - Seconds : 0.0f;
		}

	private:
		ETargetEvent Damage(float Amount)
		{
			Health -= Amount;
			if (Health > 0.0f)
			{
				return ETargetEvent::None;
			}

			Health = 0.0f;
			BurnRemaining = 0.0f;
			FreezeRemaining = 0.0f;
			StunRemaining = 0.0f;
			DownRemaining = DownSeconds;
			return ETargetEvent::KnockedDown;
		}
	};

	// Cooldowns plus press buffering for the player's four attacks.
	// Each frame: NotifyHeld for every attack whose key is down, then Advance, then TryStart.
	struct FAttackTimers
	{
		static constexpr float Cooldown(EAttack Attack)
		{
			switch (Attack)
			{
			case EAttack::Strike:
				return StrikeCooldownSeconds;
			case EAttack::Fire:
				return FireCooldownSeconds;
			case EAttack::Thunder:
				return ThunderCooldownSeconds;
			case EAttack::Ice:
			default:
				return IceCooldownSeconds;
			}
		}

		void NotifyHeld(EAttack Attack) { Slot(Attack).bHeldThisFrame = true; }

		void Advance(float Seconds)
		{
			for (FSlot& Each : Slots)
			{
				Each.CooldownRemaining = FTargetState::CountDown(Each.CooldownRemaining, Seconds);
				Each.BufferRemaining = FTargetState::CountDown(Each.BufferRemaining, Seconds);

				if (Each.bHeldThisFrame && !Each.bHeldLastFrame)
				{
					Each.BufferRemaining = InputBufferSeconds;
				}
				Each.bWanted = Each.bHeldThisFrame || Each.BufferRemaining > 0.0f;
				Each.bHeldLastFrame = Each.bHeldThisFrame;
				Each.bHeldThisFrame = false;
			}
		}

		// True when the attack is both wanted and ready; starts its cooldown.
		bool TryStart(EAttack Attack)
		{
			FSlot& Started = Slot(Attack);
			if (!Started.bWanted || Started.CooldownRemaining > 0.0f)
			{
				return false;
			}

			Started.CooldownRemaining = Cooldown(Attack);
			Started.BufferRemaining = 0.0f;
			Started.bWanted = false;

			// Thunder does not use the casting hand, so it does not delay fire or ice.
			if (Attack == EAttack::Fire || Attack == EAttack::Ice)
			{
				FSlot& OtherSpell = Slot(Attack == EAttack::Fire ? EAttack::Ice : EAttack::Fire);
				if (OtherSpell.CooldownRemaining < CastHandSeconds)
				{
					OtherSpell.CooldownRemaining = CastHandSeconds;
				}
			}
			return true;
		}

		bool IsReady(EAttack Attack) const { return Slot(Attack).CooldownRemaining <= 0.0f; }

		// Starts the cooldown without waiting for a buffered press. Used when frost is placed with a click.
		bool StartNow(EAttack Attack)
		{
			if (!IsReady(Attack))
			{
				return false;
			}
			Slot(Attack).CooldownRemaining = Cooldown(Attack);
			Slot(Attack).BufferRemaining = 0.0f;
			Slot(Attack).bWanted = false;
			return true;
		}

		// 0 just after use, 1 when ready.
		float ReadyFraction(EAttack Attack) const
		{
			return 1.0f - Slot(Attack).CooldownRemaining / Cooldown(Attack);
		}

	private:
		struct FSlot
		{
			float CooldownRemaining = 0.0f;
			float BufferRemaining = 0.0f;
			bool bHeldThisFrame = false;
			bool bHeldLastFrame = false;
			bool bWanted = false;
		};

		FSlot& Slot(EAttack Attack) { return Slots[static_cast<int>(Attack)]; }
		const FSlot& Slot(EAttack Attack) const { return Slots[static_cast<int>(Attack)]; }

		FSlot Slots[NumAttacks];
	};

	// Frost is armed by its key, then placed with a click. Pressing the same frost key again cancels.
	struct FFrostArm
	{
		bool bArmed = false;

		void PressFrost(bool bReady)
		{
			if (bArmed)
			{
				bArmed = false;
			}
			else if (bReady)
			{
				bArmed = true;
			}
		}

		// True when a click should place the frost. The arm clears either way.
		bool Confirm()
		{
			const bool bPlace = bArmed;
			bArmed = false;
			return bPlace;
		}
	};

	// Thunder is armed by E, then placed with a click on the ground. Pressing E again cancels before the click.
	struct FThunderArm
	{
		bool bArmed = false;

		void PressThunder(bool bReady)
		{
			if (bArmed)
			{
				bArmed = false;
			}
			else if (bReady)
			{
				bArmed = true;
			}
		}

		// A click on the ground places it. A click anywhere else leaves it armed.
		bool TryPlace(bool bGround)
		{
			if (!bArmed || !bGround)
			{
				return false;
			}
			bArmed = false;
			return true;
		}
	};
}
