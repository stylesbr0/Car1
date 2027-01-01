#include "EmberfrostHUD.h"

#include "CombatRules.h"
#include "EmberfrostCharacter.h"
#include "EmberfrostGameMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "TrainingDummy.h"

using namespace EmberfrostRules;

namespace
{
	const FLinearColor PanelColor(0.01f, 0.012f, 0.018f, 0.62f);
	const FLinearColor TextColor(0.93f, 0.9f, 0.84f);
	const FLinearColor QuietColor(0.62f, 0.6f, 0.56f);
	const FLinearColor StrikeColor(0.95f, 0.8f, 0.5f);
	const FLinearColor FireColor(1.0f, 0.36f, 0.08f);
	const FLinearColor IceColor(0.3f, 0.75f, 1.0f);
	const FLinearColor HealthColor(0.75f, 0.85f, 0.55f);
	const FLinearColor KnockdownColor(1.0f, 0.25f, 0.15f);
}

void AEmberfrostHUD::DrawHUD()
{
	Super::DrawHUD();

	const UWorld* World = GetWorld();
	if (!Canvas || !World)
	{
		return;
	}

	UnitScale = FMath::Max(0.55f, Canvas->ClipY / 1080.0f);

	if (const AEmberfrostGameMode* GameMode = World->GetAuthGameMode<AEmberfrostGameMode>())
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

	if (const AEmberfrostCharacter* Hero = Cast<AEmberfrostCharacter>(GetOwningPawn()))
	{
		DrawCrosshair(*Hero);
		DrawAttacks(*Hero);
	}
	DrawControls();
}

void AEmberfrostHUD::DrawLabel(const FString& Text, float X, float Y, float Height, const FLinearColor& Color, float Align)
{
	// Measuring first keeps the layout right whatever size the engine font is.
	UFont* Font = GEngine->GetLargeFont();
	float Width = 0.0f;
	float NativeHeight = 0.0f;
	GetTextSize(Text, Width, NativeHeight, Font, 1.0f);
	if (NativeHeight <= 0.0f)
	{
		return;
	}

	const float Scale = Height * UnitScale / NativeHeight;
	const float Left = X - Width * Scale * Align;
	const float Shadow = FMath::Max(1.0f, 1.5f * UnitScale);
	DrawText(Text, FLinearColor(0.0f, 0.0f, 0.0f, 0.8f * Color.A), Left + Shadow, Y + Shadow, Font, Scale);
	DrawText(Text, Color, Left, Y, Font, Scale);
}

void AEmberfrostHUD::DrawBar(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Color)
{
	const float Edge = FMath::Max(1.0f, 2.0f * UnitScale);
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.7f), X - Edge, Y - Edge, Width + Edge * 2.0f, Height + Edge * 2.0f);
	DrawRect(Color, X, Y, Width * FMath::Clamp(Fraction, 0.0f, 1.0f), Height);
}

void AEmberfrostHUD::DrawDummyStatus(const ATrainingDummy& Dummy)
{
	const FVector Screen = Project(Dummy.GetLabelLocation());
	if (Screen.Z <= 0.0)
	{
		return;
	}

	const float X = static_cast<float>(Screen.X);
	const float Y = static_cast<float>(Screen.Y);
	const float Width = 110.0f * UnitScale;
	const float Height = 9.0f * UnitScale;
	const float Left = X - Width / 2.0f;
	const float LabelY = Y - 30.0f * UnitScale;
	const FTargetState& State = Dummy.GetState();

	if (State.IsDown())
	{
		DrawLabel(FString::Printf(TEXT("DOWN  %d"), FMath::CeilToInt32(State.DownRemaining)), X, LabelY, 24.0f, QuietColor, 0.5f);
		DrawBar(Left, Y, Width, Height * 0.6f, 1.0f - State.DownRemaining / DownSeconds, QuietColor);
		return;
	}

	FLinearColor BarColor = HealthColor;
	if (State.IsBurning())
	{
		BarColor = FireColor;
		DrawLabel(TEXT("BURNING"), X, LabelY, 24.0f, FireColor, 0.5f);
		DrawBar(Left, Y + Height * 1.9f, Width, Height * 0.5f, State.BurnRemaining / BurnSeconds, FireColor);
	}
	else if (State.IsFrozen())
	{
		BarColor = IceColor;
		DrawLabel(TEXT("FROZEN"), X, LabelY, 24.0f, IceColor, 0.5f);
		DrawBar(Left, Y + Height * 1.9f, Width, Height * 0.5f, State.FreezeRemaining / FreezeSeconds, IceColor);
	}
	DrawBar(Left, Y, Width, Height, State.Health / MaxHealth, BarColor);
}

void AEmberfrostHUD::DrawTargetsLeft(const AEmberfrostGameMode& GameMode)
{
	const int32 Total = GameMode.GetDummies().Num();
	const int32 Standing = GameMode.CountStanding();
	const float Middle = Canvas->ClipX / 2.0f;
	const float Top = 22.0f * UnitScale;

	DrawRect(PanelColor, Middle - 150.0f * UnitScale, Top, 300.0f * UnitScale, 78.0f * UnitScale);
	DrawLabel(FString::Printf(TEXT("TARGETS LEFT  %d / %d"), Standing, Total), Middle, Top + 8.0f * UnitScale, 32.0f, TextColor, 0.5f);

	const float Pip = 18.0f * UnitScale;
	const float Gap = 10.0f * UnitScale;
	float PipX = Middle - (static_cast<float>(Total) * (Pip + Gap) - Gap) / 2.0f;
	for (const ATrainingDummy* Dummy : GameMode.GetDummies())
	{
		const bool bStanding = Dummy && !Dummy->GetState().IsDown();
		DrawRect(bStanding ? StrikeColor : FLinearColor(0.2f, 0.2f, 0.2f, 0.8f), PipX, Top + 50.0f * UnitScale, Pip, Pip * 0.7f);
		PipX += Pip + Gap;
	}

	if (Total > 0 && Standing == 0)
	{
		DrawLabel(TEXT("ALL TARGETS DOWN"), Middle, Top + 110.0f * UnitScale, 46.0f, StrikeColor, 0.5f);
	}
}

void AEmberfrostHUD::DrawCrosshair(const AEmberfrostCharacter& Hero)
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

void AEmberfrostHUD::DrawAttacks(const AEmberfrostCharacter& Hero)
{
	struct FAttackPanel
	{
		EAttack Attack;
		const TCHAR* Name;
		const TCHAR* Keys;
		FLinearColor Color;
	};
	const FAttackPanel Panels[] = {
		{EAttack::Strike, TEXT("STRIKE"), TEXT("Left click"), StrikeColor},
		{EAttack::Fire, TEXT("FIRE"), TEXT("Right click / 1"), FireColor},
		{EAttack::Ice, TEXT("ICE"), TEXT("Q / 2 / Middle click"), IceColor}};

	const float Width = 210.0f * UnitScale;
	const float Height = 92.0f * UnitScale;
	const float Gap = 14.0f * UnitScale;
	const float Pad = 12.0f * UnitScale;
	const float Top = Canvas->ClipY - Height - 24.0f * UnitScale;
	float X = (Canvas->ClipX - Width * NumAttacks - Gap * (NumAttacks - 1)) / 2.0f;

	for (const FAttackPanel& Panel : Panels)
	{
		const bool bReady = Hero.GetAttackTimers().IsReady(Panel.Attack);
		const FLinearColor Color = bReady ? Panel.Color : Panel.Color * 0.45f;

		DrawRect(PanelColor, X, Top, Width, Height);
		DrawRect(Color, X, Top, Width, 4.0f * UnitScale);
		DrawLabel(Panel.Name, X + Pad, Top + 12.0f * UnitScale, 30.0f, bReady ? Panel.Color : QuietColor);
		DrawLabel(bReady ? TEXT("READY") : TEXT("..."), X + Width - Pad, Top + 16.0f * UnitScale, 22.0f, bReady ? TextColor : QuietColor, 1.0f);
		DrawLabel(Panel.Keys, X + Pad, Top + 44.0f * UnitScale, 19.0f, QuietColor);
		DrawBar(X + Pad, Top + 74.0f * UnitScale, Width - Pad * 2.0f, 7.0f * UnitScale, Hero.GetAttackTimers().ReadyFraction(Panel.Attack), Color);
		X += Width + Gap;
	}
}

void AEmberfrostHUD::DrawControls()
{
	const TCHAR* const Lines[] = {
		TEXT("WASD - move"),
		TEXT("Mouse - look"),
		TEXT("Space - jump"),
		TEXT("R - reset targets"),
		TEXT("Esc - stop playing")};

	const float LineHeight = 25.0f * UnitScale;
	const float Left = 24.0f * UnitScale;
	const float LinesHeight = LineHeight * static_cast<float>(UE_ARRAY_COUNT(Lines));
	float Y = Canvas->ClipY - 24.0f * UnitScale - LinesHeight;
	DrawRect(PanelColor, Left, Y - 8.0f * UnitScale, 190.0f * UnitScale, LinesHeight + 14.0f * UnitScale);
	for (const TCHAR* Line : Lines)
	{
		DrawLabel(Line, Left + 12.0f * UnitScale, Y, 20.0f, TextColor);
		Y += LineHeight;
	}
}
