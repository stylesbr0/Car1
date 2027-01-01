// Engine-independent checks for Source/Stormfray/CombatRules.h. From the Stormfray folder:
//   g++ -std=c++20 -Wall -Wextra Tests/CombatRulesTests.cpp -o Tests/CombatRulesTests && Tests/CombatRulesTests
// or, in a Visual Studio "Developer Command Prompt":
//   cl /std:c++20 /EHsc /W4 Tests\CombatRulesTests.cpp /Fe:Tests\CombatRulesTests.exe && Tests\CombatRulesTests.exe

#include "../Source/Stormfray/CombatRules.h"

#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace StormfrayRules;

static int Failures = 0;

#define EXPECT(Condition) \
	do \
	{ \
		if (!(Condition)) \
		{ \
			std::printf("FAILED line %d: %s\n", __LINE__, #Condition); \
			++Failures; \
		} \
	} while (false)

static bool Near(float A, float B)
{
	return std::fabs(A - B) < 0.01f;
}

static void ThreeStrikesKnockDown()
{
	FTargetState Target;
	EXPECT(Target.ApplyAttack(EAttack::Strike) == ETargetEvent::None);
	EXPECT(Target.ApplyAttack(EAttack::Strike) == ETargetEvent::None);
	EXPECT(Target.ApplyAttack(EAttack::Strike) == ETargetEvent::KnockedDown);
	EXPECT(Target.IsDown());
	EXPECT(Target.ApplyAttack(EAttack::Strike) == ETargetEvent::None);
}

static void BurnDamageIsFrameRateIndependent()
{
	for (const float Step : {1.0f / 240.0f, 1.0f / 30.0f, 3.0f, 10.0f})
	{
		FTargetState Target;
		Target.ApplyAttack(EAttack::Fire);
		EXPECT(Target.IsBurning());
		for (float Time = 0.0f; Time < BurnSeconds + 1.0f; Time += Step)
		{
			Target.Advance(Step);
		}
		EXPECT(!Target.IsBurning());
		EXPECT(Near(Target.Health, MaxHealth - FireDamage - BurnSeconds * BurnDamagePerSecond));
	}
}

static void BurnCanKnockDown()
{
	FTargetState Target;
	Target.ApplyAttack(EAttack::Strike);
	Target.ApplyAttack(EAttack::Strike);
	Target.ApplyAttack(EAttack::Fire);
	EXPECT(!Target.IsDown());
	EXPECT(Target.Advance(3.0f) == ETargetEvent::KnockedDown);
	EXPECT(!Target.IsBurning());
}

static void FireAndIceCancel()
{
	FTargetState Target;
	Target.ApplyAttack(EAttack::Fire);
	Target.ApplyAttack(EAttack::Ice);
	EXPECT(Target.IsFrozen() && !Target.IsBurning());
	Target.ApplyAttack(EAttack::Fire);
	EXPECT(Target.IsBurning() && !Target.IsFrozen());
}

static void FreezeWearsOff()
{
	FTargetState Target;
	Target.ApplyAttack(EAttack::Ice);
	Target.Advance(FreezeSeconds - 0.1f);
	EXPECT(Target.IsFrozen());
	Target.Advance(0.2f);
	EXPECT(!Target.IsFrozen());
	EXPECT(Near(Target.Health, MaxHealth - IceDamage));
}

static void DownTargetGetsUpHealed()
{
	FTargetState Target;
	for (int Hit = 0; Hit < 3; ++Hit)
	{
		Target.ApplyAttack(EAttack::Strike);
	}
	EXPECT(Target.Advance(DownSeconds - 0.1f) == ETargetEvent::None);
	EXPECT(Target.Advance(0.2f) == ETargetEvent::GotUp);
	EXPECT(!Target.IsDown() && Near(Target.Health, MaxHealth));
}

// Runs a key pattern at 100 fps and counts how often the attack starts.
template <typename FHeldAt>
static int CountStarts(EAttack Attack, float Seconds, FHeldAt HeldAt)
{
	FAttackTimers Timers;
	int Starts = 0;
	const int Frames = static_cast<int>(Seconds * 100.0f);
	for (int Frame = 0; Frame < Frames; ++Frame)
	{
		if (HeldAt(static_cast<float>(Frame) / 100.0f))
		{
			Timers.NotifyHeld(Attack);
		}
		Timers.Advance(0.01f);
		Starts += Timers.TryStart(Attack) ? 1 : 0;
	}
	return Starts;
}

static void InputFeel()
{
	for (const EAttack Attack : {EAttack::Strike, EAttack::Fire, EAttack::Ice, EAttack::Thunder})
	{
		const float Cooldown = FAttackTimers::Cooldown(Attack);
		const float Window = Cooldown + 1.0f;
		EXPECT(InputBufferSeconds < Cooldown);

		// One tap is one attack, even a slow tap.
		EXPECT(CountStarts(Attack, Window, [](float T) { return T < 0.02f; }) == 1);
		EXPECT(CountStarts(Attack, Window, [=](float T) { return T < Cooldown - 0.05f; }) == 1);

		// A tap slightly early is remembered; a tap far too early is not.
		EXPECT(CountStarts(Attack, Window, [=](float T) { return T < 0.02f || (T > Cooldown - 0.1f && T < Cooldown - 0.07f); }) == 2);
		EXPECT(CountStarts(Attack, Window, [=](float T) { return T < 0.02f || (T > 0.06f && T < 0.09f); }) == 1);

		// Holding repeats.
		EXPECT(CountStarts(Attack, Cooldown * 3.5f, [](float) { return true; }) == 4);
	}
}

static void ThunderStunsAndDamages()
{
	FTargetState Target;
	Target.ApplyAttack(EAttack::Thunder);
	EXPECT(Target.IsStunned());
	EXPECT(!Target.IsBurning() && !Target.IsFrozen());
	EXPECT(Near(Target.Health, MaxHealth - ThunderDamage));
}

static void FrostArmsPlacesAndCancels()
{
	FFrostArm Frost;
	Frost.PressFrost(false);
	EXPECT(!Frost.bArmed);

	Frost.PressFrost(true);
	EXPECT(Frost.bArmed);
	Frost.PressFrost(true);
	EXPECT(!Frost.bArmed);

	Frost.PressFrost(true);
	EXPECT(Frost.Confirm());
	EXPECT(!Frost.bArmed);
	EXPECT(!Frost.Confirm());
}

static void ThunderArmsPlacesAndCancels()
{
	FThunderArm Thunder;
	Thunder.PressThunder(false);
	EXPECT(!Thunder.bArmed);

	Thunder.PressThunder(true);
	EXPECT(Thunder.bArmed);
	Thunder.PressThunder(true);
	EXPECT(!Thunder.bArmed);

	Thunder.PressThunder(true);
	EXPECT(!Thunder.TryPlace(false));
	EXPECT(Thunder.bArmed);
	EXPECT(Thunder.TryPlace(true));
	EXPECT(!Thunder.bArmed);
}

static void PlacingFrostStartsItsCooldown()
{
	FAttackTimers Timers;
	EXPECT(Timers.StartNow(EAttack::Ice));
	EXPECT(!Timers.IsReady(EAttack::Ice));
	EXPECT(!Timers.StartNow(EAttack::Ice));
}

static void ThunderLeavesFireAndIce()
{
	FTargetState Burning;
	Burning.ApplyAttack(EAttack::Fire);
	Burning.ApplyAttack(EAttack::Thunder);
	EXPECT(Burning.IsBurning() && Burning.IsStunned());

	FTargetState Frozen;
	Frozen.ApplyAttack(EAttack::Ice);
	Frozen.ApplyAttack(EAttack::Thunder);
	EXPECT(Frozen.IsFrozen() && Frozen.IsStunned());
}

static void StunWearsOff()
{
	FTargetState Target;
	Target.ApplyAttack(EAttack::Thunder);
	Target.Advance(StunSeconds - 0.05f);
	EXPECT(Target.IsStunned());
	Target.Advance(0.1f);
	EXPECT(!Target.IsStunned());
	EXPECT(Near(Target.Health, MaxHealth - ThunderDamage));
}

static void FrostDamageFreezeAndTimingStayTheSame()
{
	EXPECT(Near(IceDamage, 10.0f));
	EXPECT(Near(FreezeSeconds, 4.0f));
	EXPECT(Near(IceCooldownSeconds, 1.4f));
	EXPECT(Near(FrostRadius, 280.0f));
}

static void ThunderCastTakesSixSeconds()
{
	EXPECT(Near(ThunderWindupSeconds, 6.0f));
	EXPECT(Near(ThunderCircleDelaySeconds, 2.0f));
	EXPECT(Near(ThunderWarningSeconds, 4.0f));
	EXPECT(Near(ThunderRecoverySeconds, 0.4f));
	EXPECT(Near(FAttackTimers::Cooldown(EAttack::Thunder), ThunderWindupSeconds + ThunderRecoverySeconds));
	EXPECT(ThunderRadius > FrostRadius);
	EXPECT(ThunderRadius < 900.0f);
	// Frost stays inside the gap to the next dummy.
	EXPECT(FrostRadius < 660.0f);
}

static void ThunderDoesNotShareTheCastingHand()
{
	FAttackTimers Timers;
	Timers.NotifyHeld(EAttack::Fire);
	Timers.NotifyHeld(EAttack::Thunder);
	Timers.Advance(0.01f);
	EXPECT(Timers.TryStart(EAttack::Fire));
	EXPECT(Timers.TryStart(EAttack::Thunder));
	EXPECT(!Timers.IsReady(EAttack::Thunder));
	// Fire still holds the casting hand, so ice waits even though thunder already went off.
	EXPECT(!Timers.IsReady(EAttack::Ice));
}

static void SpellsShareAHand()
{
	FAttackTimers Timers;
	Timers.NotifyHeld(EAttack::Fire);
	Timers.NotifyHeld(EAttack::Ice);
	Timers.NotifyHeld(EAttack::Strike);
	Timers.Advance(0.01f);
	EXPECT(Timers.TryStart(EAttack::Fire));
	EXPECT(!Timers.TryStart(EAttack::Ice));
	EXPECT(Timers.TryStart(EAttack::Strike));
	EXPECT(Timers.ReadyFraction(EAttack::Ice) >= 0.0f && Timers.ReadyFraction(EAttack::Ice) < 1.0f);

	Timers.NotifyHeld(EAttack::Ice);
	Timers.Advance(CastHandSeconds + 0.01f);
	EXPECT(Timers.IsReady(EAttack::Ice));
	EXPECT(Timers.TryStart(EAttack::Ice));
	EXPECT(Timers.ReadyFraction(EAttack::Ice) == 0.0f);
}

int main()
{
	ThreeStrikesKnockDown();
	BurnDamageIsFrameRateIndependent();
	BurnCanKnockDown();
	FireAndIceCancel();
	FreezeWearsOff();
	DownTargetGetsUpHealed();
	InputFeel();
	ThunderStunsAndDamages();
	FrostArmsPlacesAndCancels();
	ThunderArmsPlacesAndCancels();
	PlacingFrostStartsItsCooldown();
	ThunderLeavesFireAndIce();
	StunWearsOff();
	FrostDamageFreezeAndTimingStayTheSame();
	ThunderCastTakesSixSeconds();
	ThunderDoesNotShareTheCastingHand();
	SpellsShareAHand();

	std::printf(Failures == 0 ? "All combat rule checks passed.\n" : "%d check(s) failed.\n", Failures);
	return Failures == 0 ? 0 : 1;
}
