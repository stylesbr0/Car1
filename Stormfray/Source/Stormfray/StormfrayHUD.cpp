#include "StormfrayHUD.h"

#include "CombatRules.h"
#include "StormfrayCharacter.h"
#include "StormfrayGameMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "TrainingDummy.h"

using namespace StormfrayRules;

namespace
{
	const FLinearColor TextColor(0.96f, 0.94f, 0.88f);
	const FLinearColor QuietColor(0.78f, 0.76f, 0.7f);
	const FLinearColor StrikeColor(0.98f, 0.84f, 0.52f);
	const FLinearColor FireColor(1.0f, 0.42f, 0.12f);
	const FLinearColor IceColor(0.42f, 0.82f, 1.0f);
	const FLinearColor ThunderColor(0.78f, 0.7f, 1.0f);
	const FLinearColor HealthColor(0.78f, 0.88f, 0.55f);
	const FLinearColor KnockdownColor(1.0f, 0.28f, 0.16f);
	const FLinearColor KeyRim(0.96f, 0.94f, 0.88f, 0.92f);
}

void AStormfrayHUD::DrawHUD()
{
	Super::DrawHUD();

	const UWorld* World = GetWorld();
	if (!Canvas || !World)
	{
		return;
	}

	UnitScale = FMath::Max(0.55f, Canvas->ClipY / 1080.0f);

	if (const AStormfrayGameMode* GameMode = World->GetAuthGameMode<AStormfrayGameMode>())
	{
		for (const ATrainingDummy* Dummy : GameMode->GetDummies())
		{
			if (Dummy)
			{
				DrawDummyStatus(*Dummy);
			}
		}
		DrawTargetsLeft(*GameMode);
	}

	if (const AStormfrayCharacter* Hero = Cast<AStormfrayCharacter>(GetOwningPawn()))
	{
		DrawCrosshair(*Hero);
		DrawAttacks(*Hero);
		if (Hero->IsFrostArmed())
		{
			DrawLabel(TEXT("FROST ARMED"), Canvas->ClipX / 2.0f, Canvas->ClipY / 2.0f + 28.0f * UnitScale, 22.0f, IceColor, 0.5f);
			DrawLabel(TEXT("Left click places it    Frost key cancels"), Canvas->ClipX / 2.0f, Canvas->ClipY / 2.0f + 54.0f * UnitScale, 16.0f, TextColor, 0.5f);
		}
		else if (Hero->IsThunderArmed())
		{
			DrawLabel(TEXT("THUNDER ARMED"), Canvas->ClipX / 2.0f, Canvas->ClipY / 2.0f + 28.0f * UnitScale, 22.0f, ThunderColor, 0.5f);
			DrawLabel(TEXT("Left click the ground    E cancels"), Canvas->ClipX / 2.0f, Canvas->ClipY / 2.0f + 54.0f * UnitScale, 16.0f, TextColor, 0.5f);
		}
	}
	DrawControls();
}

bool AStormfrayHUD::MeasureLabel(const FString& Text, float Height, float& OutWidth, float& OutHeight) const
{
	// Measuring first keeps the layout right whatever size the engine font is.
	UFont* Font = GEngine->GetLargeFont();
	float NativeWidth = 0.0f;
	float NativeHeight = 0.0f;
	GetTextSize(Text, NativeWidth, NativeHeight, Font, 1.0f);
	if (NativeHeight <= 0.0f)
	{
		return false;
	}

	const float Scale = Height * UnitScale / NativeHeight;
	OutWidth = NativeWidth * Scale;
	OutHeight = NativeHeight * Scale;
	return true;
}

void AStormfrayHUD::DrawLabel(const FString& Text, float X, float Y, float Height, const FLinearColor& Color, float Align)
{
	float Width = 0.0f;
	float DrawnHeight = 0.0f;
	if (!MeasureLabel(Text, Height, Width, DrawnHeight))
	{
		return;
	}

	UFont* Font = GEngine->GetLargeFont();
	float NativeWidth = 0.0f;
	float NativeHeight = 0.0f;
	GetTextSize(Text, NativeWidth, NativeHeight, Font, 1.0f);
	const float FontScale = Height * UnitScale / NativeHeight;
	const float Left = X - Width * Align;
	const float Shadow = FMath::Max(1.5f, 2.0f * UnitScale);
	// A second, softer shadow keeps the letters readable on both bright stone and dark mortar.
	DrawText(Text, FLinearColor(0.0f, 0.0f, 0.0f, 0.55f * Color.A), Left + Shadow * 1.6f, Y + Shadow * 1.6f, Font, FontScale);
	DrawText(Text, FLinearColor(0.0f, 0.0f, 0.0f, 0.85f * Color.A), Left + Shadow, Y + Shadow, Font, FontScale);
	DrawText(Text, Color, Left, Y, Font, FontScale);
}

float AStormfrayHUD::DrawKey(const FString& Key, float X, float Y, float Height, const FLinearColor& Color)
{
	float TextWidth = 0.0f;
	float TextHeight = 0.0f;
	if (!MeasureLabel(Key, Height * 0.52f, TextWidth, TextHeight))
	{
		return Height * UnitScale;
	}

	const float CapHeight = Height * UnitScale;
	const float Pad = 9.0f * UnitScale;
	const float CapWidth = FMath::Max(CapHeight, TextWidth + Pad * 2.0f);
	const float Rim = FMath::Max(1.5f, 1.75f * UnitScale);
	FLinearColor RimColor = KeyRim;
	RimColor.A *= Color.A;

	// A dark key face, not a panel: just large enough for the binding, so the letter stays readable
	// on bright stone. The rim is the only edge.
	DrawRect(FLinearColor(0.02f, 0.02f, 0.025f, 0.62f * Color.A), X, Y, CapWidth, CapHeight);
	DrawRect(RimColor, X, Y, CapWidth, Rim);
	DrawRect(RimColor, X, Y + CapHeight - Rim, CapWidth, Rim);
	DrawRect(RimColor, X, Y, Rim, CapHeight);
	DrawRect(RimColor, X + CapWidth - Rim, Y, Rim, CapHeight);

	DrawLabel(Key, X + CapWidth * 0.5f, Y + (CapHeight - TextHeight) * 0.5f, Height * 0.52f, Color, 0.5f);
	return CapWidth;
}

void AStormfrayHUD::DrawMeter(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Color)
{
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), X, Y, Width, Height);
	DrawRect(Color, X, Y, Width * FMath::Clamp(Fraction, 0.0f, 1.0f), Height);
}

void AStormfrayHUD::DrawDummyStatus(const ATrainingDummy& Dummy)
{
	const FVector Screen = Project(Dummy.GetLabelLocation());
	if (Screen.Z <= 0.0)
	{
		return;
	}

	const float X = static_cast<float>(Screen.X);
	const float Y = static_cast<float>(Screen.Y);
	const float Width = 110.0f * UnitScale;
	const float Height = 7.0f * UnitScale;
	const float Left = X - Width / 2.0f;
	const float LabelY = Y - 28.0f * UnitScale;
	const FTargetState& State = Dummy.GetState();

	if (State.IsDown())
	{
		DrawLabel(FString::Printf(TEXT("DOWN  %d"), FMath::CeilToInt32(State.DownRemaining)), X, LabelY, 22.0f, QuietColor, 0.5f);
		DrawMeter(Left, Y, Width, Height * 0.7f, 1.0f - State.DownRemaining / DownSeconds, QuietColor);
		return;
	}

	FLinearColor BarColor = HealthColor;
	if (State.IsBurning())
	{
		BarColor = FireColor;
		DrawLabel(TEXT("BURNING"), X, LabelY, 22.0f, FireColor, 0.5f);
		DrawMeter(Left, Y + Height * 2.1f, Width, Height * 0.55f, State.BurnRemaining / BurnSeconds, FireColor);
	}
	else if (State.IsFrozen())
	{
		BarColor = IceColor;
		DrawLabel(TEXT("FROZEN"), X, LabelY, 22.0f, IceColor, 0.5f);
		DrawMeter(Left, Y + Height * 2.1f, Width, Height * 0.55f, State.FreezeRemaining / FreezeSeconds, IceColor);
	}
	else if (State.IsStunned())
	{
		BarColor = ThunderColor;
		DrawLabel(TEXT("STUNNED"), X, LabelY, 22.0f, ThunderColor, 0.5f);
		DrawMeter(Left, Y + Height * 2.1f, Width, Height * 0.55f, State.StunRemaining / StunSeconds, ThunderColor);
	}
	DrawMeter(Left, Y, Width, Height, State.Health / MaxHealth, BarColor);
}

void AStormfrayHUD::DrawTargetsLeft(const AStormfrayGameMode& GameMode)
{
	const int32 Total = GameMode.GetDummies().Num();
	const int32 Standing = GameMode.CountStanding();
	const float Middle = Canvas->ClipX / 2.0f;
	const float Top = 28.0f * UnitScale;

	DrawLabel(TEXT("TARGETS LEFT"), Middle, Top, 18.0f, QuietColor, 0.5f);
	DrawLabel(FString::Printf(TEXT("%d  /  %d"), Standing, Total), Middle, Top + 24.0f * UnitScale, 36.0f, TextColor, 0.5f);

	const float Pip = 14.0f * UnitScale;
	const float Gap = 8.0f * UnitScale;
	const float PipY = Top + 70.0f * UnitScale;
	float PipX = Middle - (static_cast<float>(Total) * (Pip + Gap) - Gap) / 2.0f;
	for (const ATrainingDummy* Dummy : GameMode.GetDummies())
	{
		const bool bStanding = Dummy && !Dummy->GetState().IsDown();
		const FLinearColor PipColor = bStanding ? StrikeColor : FLinearColor(0.15f, 0.14f, 0.13f, 0.85f);
		DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f), PipX - 1.0f, PipY - 1.0f, Pip + 2.0f, Pip * 0.45f + 2.0f);
		DrawRect(PipColor, PipX, PipY, Pip, Pip * 0.45f);
		PipX += Pip + Gap;
	}

	if (Total > 0 && Standing == 0)
	{
		DrawLabel(TEXT("ALL TARGETS DOWN"), Middle, Top + 92.0f * UnitScale, 40.0f, StrikeColor, 0.5f);
	}
}

void AStormfrayHUD::DrawCrosshair(const AStormfrayCharacter& Hero)
{
	const float X = Canvas->ClipX / 2.0f;
	const float Y = Canvas->ClipY / 2.0f;
	const float Dot = FMath::Max(3.0f, 4.0f * UnitScale);
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), X - Dot / 2.0f - 1.0f, Y - Dot / 2.0f - 1.0f, Dot + 2.0f, Dot + 2.0f);
	DrawRect(FLinearColor::White, X - Dot / 2.0f, Y - Dot / 2.0f, Dot, Dot);

	const float Marker = Hero.GetHitMarker();
	if (Marker <= 0.0f)
	{
		return;
	}

	const bool bKnockdown = Hero.WasLastHitKnockdown();
	FLinearColor Color = bKnockdown ? KnockdownColor : FLinearColor::White;
	Color.A = Marker;
	const float Inner = (8.0f + 6.0f * (1.0f - Marker)) * UnitScale;
	const float Outer = Inner + (bKnockdown ? 18.0f : 12.0f) * UnitScale;
	const float Thickness = (bKnockdown ? 4.0f : 3.0f) * UnitScale;
	for (const float SignX : {-1.0f, 1.0f})
	{
		for (const float SignY : {-1.0f, 1.0f})
		{
			DrawLine(X + SignX * Inner, Y + SignY * Inner, X + SignX * Outer, Y + SignY * Outer, Color, Thickness);
		}
	}
}

void AStormfrayHUD::DrawAttacks(const AStormfrayCharacter& Hero)
{
	struct FAttackRow
	{
		EAttack Attack;
		const TCHAR* Name;
		const TCHAR* Keys[3];
		int32 KeyCount;
		FLinearColor Color;
	};
	const FAttackRow Rows[] = {
		{EAttack::Strike, TEXT("Strike"), {TEXT("LMB"), nullptr, nullptr}, 1, StrikeColor},
		{EAttack::Fire, TEXT("Fire"), {TEXT("RMB"), TEXT("1"), nullptr}, 2, FireColor},
		{EAttack::Ice, TEXT("Frost"), {TEXT("Q"), TEXT("2"), TEXT("MMB")}, 3, IceColor},
		{EAttack::Thunder, TEXT("Thunder"), {TEXT("E"), nullptr, nullptr}, 1, ThunderColor}};

	const float KeyHeight = 30.0f;
	const float RowHeight = 52.0f * UnitScale;
	const float Right = Canvas->ClipX - 36.0f * UnitScale;
	float Y = Canvas->ClipY - 28.0f * UnitScale - RowHeight * static_cast<float>(UE_ARRAY_COUNT(Rows));

	for (const FAttackRow& Row : Rows)
	{
		const bool bReady = Hero.GetAttackTimers().IsReady(Row.Attack);
		const bool bArmed = (Row.Attack == EAttack::Ice && Hero.IsFrostArmed())
			|| (Row.Attack == EAttack::Thunder && Hero.IsThunderArmed());
		FLinearColor Color = (bReady || bArmed) ? Row.Color : Row.Color * 0.55f;
		Color.A = (bReady || bArmed) ? 1.0f : 0.8f;
		const FLinearColor NameColor = (bReady || bArmed) ? TextColor : QuietColor;

		// Lay the row out from the right edge so the three rows share a right margin.
		float NameWidth = 0.0f;
		float NameHeight = 0.0f;
		MeasureLabel(Row.Name, 22.0f, NameWidth, NameHeight);
		const float StatusWidth = 64.0f * UnitScale;
		float KeysWidth = 0.0f;
		for (int32 Index = 0; Index < Row.KeyCount; ++Index)
		{
			float KeyTextWidth = 0.0f;
			float KeyTextHeight = 0.0f;
			MeasureLabel(Row.Keys[Index], KeyHeight * 0.52f, KeyTextWidth, KeyTextHeight);
			KeysWidth += FMath::Max(KeyHeight * UnitScale, KeyTextWidth + 16.0f * UnitScale);
			if (Index + 1 < Row.KeyCount)
			{
				KeysWidth += 6.0f * UnitScale;
			}
		}

		const float RowWidth = KeysWidth + 14.0f * UnitScale + NameWidth + 16.0f * UnitScale + StatusWidth;
		float X = Right - RowWidth;
		const float KeyY = Y + (RowHeight - KeyHeight * UnitScale) * 0.35f;
		for (int32 Index = 0; Index < Row.KeyCount; ++Index)
		{
			X += DrawKey(Row.Keys[Index], X, KeyY, KeyHeight, Color) + 6.0f * UnitScale;
		}
		X += 8.0f * UnitScale;
		DrawLabel(Row.Name, X, KeyY + 4.0f * UnitScale, 22.0f, NameColor);
		const TCHAR* Status = bArmed ? TEXT("Armed") : bReady ? TEXT("Ready") : TEXT("Wait");
		DrawLabel(Status, Right, KeyY + 6.0f * UnitScale, 16.0f, (bReady || bArmed) ? Color : QuietColor, 1.0f);

		const float MeterY = KeyY + KeyHeight * UnitScale + 6.0f * UnitScale;
		DrawMeter(Right - RowWidth, MeterY, RowWidth, 3.0f * UnitScale, Hero.GetAttackTimers().ReadyFraction(Row.Attack), Color);
		Y += RowHeight;
	}
}

void AStormfrayHUD::DrawControls()
{
	struct FControlRow
	{
		const TCHAR* Keys[4];
		int32 KeyCount;
		const TCHAR* Action;
	};
	const FControlRow Rows[] = {
		{ {TEXT("W"), TEXT("A"), TEXT("S"), TEXT("D")}, 4, TEXT("Move") },
		{ {TEXT("Mouse"), nullptr, nullptr, nullptr}, 1, TEXT("Look") },
		{ {TEXT("Space"), nullptr, nullptr, nullptr}, 1, TEXT("Jump") },
		{ {TEXT("R"), nullptr, nullptr, nullptr}, 1, TEXT("Reset targets") },
		{ {TEXT("Esc"), nullptr, nullptr, nullptr}, 1, TEXT("Stop") }};

	const float KeyHeight = 30.0f;
	const float RowStep = 42.0f * UnitScale;
	const float Left = 36.0f * UnitScale;
	float Y = Canvas->ClipY - 32.0f * UnitScale - RowStep * static_cast<float>(UE_ARRAY_COUNT(Rows));

	for (const FControlRow& Row : Rows)
	{
		float X = Left;
		const float KeyY = Y;
		for (int32 Index = 0; Index < Row.KeyCount; ++Index)
		{
			X += DrawKey(Row.Keys[Index], X, KeyY, KeyHeight, TextColor) + 5.0f * UnitScale;
		}
		DrawLabel(Row.Action, X + 8.0f * UnitScale, KeyY + 5.0f * UnitScale, 18.0f, TextColor);
		Y += RowStep;
	}
}
