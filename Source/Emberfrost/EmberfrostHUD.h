#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "EmberfrostHUD.generated.h"

class AEmberfrostCharacter;
class AEmberfrostGameMode;
class ATrainingDummy;

// Draws everything directly on the canvas, so no widget assets are needed.
UCLASS(NotBlueprintable)
class AEmberfrostHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	// Pixels per layout unit; layouts are designed for a 1080-pixel-high view.
	float UnitScale = 1.0f;

	// X is the left edge, centre or right edge of the text for Align 0, 0.5 and 1. Height is in layout units.
	void DrawLabel(const FString& Text, float X, float Y, float Height, const FLinearColor& Color, float Align = 0.0f);
	void DrawBar(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Color);

	void DrawDummyStatus(const ATrainingDummy& Dummy);
	void DrawTargetsLeft(const AEmberfrostGameMode& GameMode);
	void DrawCrosshair(const AEmberfrostCharacter& Hero);
	void DrawAttacks(const AEmberfrostCharacter& Hero);
	void DrawControls();
};
