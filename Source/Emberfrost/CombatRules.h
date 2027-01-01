#pragma once

// Combat numbers and state rules. Deliberately free of Unreal headers so Tests/CombatRulesTests.cpp
// can exercise them with any C++ compiler.
namespace EmberfrostRules
{
	enum class EAttack : unsigned char
	{
		Strike,
		Fire,
		Ice
	};

	constexpr int NumAttacks = 3;

	constexpr float MaxHealth = 100.0f;

	constexpr float StrikeDamage = 34.0f;
	constexpr float FireDamage = 16.0f;
	constexpr float IceDamage = 10.0f;

	constexpr float BurnSeconds = 4.0f;
	constexpr float BurnDamagePerSecond = 9.0f;
	constexpr float FreezeSeconds = 4.0f;

	constexpr float DownSeconds = 6.0f;

	constexpr float StrikeCooldownSeconds = 0.42f;
	constexpr float FireCooldownSeconds = 0.55f;
	constexpr float IceCooldownSeconds = 1.4f;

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
		float DownRemaining = 0.0f;

		bool IsDown() const { return DownRemaining > 0.0f; }
		bool IsBurning() const { return BurnRemaining > 0.0f; }
		bool IsFrozen() const { return FreezeRemaining > 0.0f; }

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
			}

			return ETargetEvent::None;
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
			DownRemaining = DownSeconds;
			return ETargetEvent::KnockedDown;
		}
	};

	// Cooldowns plus press buffering for the player's three attacks.
	// Each frame: NotifyHeld for every attack whose key is down, then Advance, then TryStart.
	struct FAttackTimers
	{
		static constexpr float Cooldown(EAttack Attack)
		{
			return Attack == EAttack::Strike ? StrikeCooldownSeconds
				: Attack == EAttack::Fire ? FireCooldownSeconds
				: IceCooldownSeconds;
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

			if (Attack != EAttack::Strike)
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
}
