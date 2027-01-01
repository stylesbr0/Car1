#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "StormfrayHUD.generated.h"

class AStormfrayCharacter;
class AStormfrayGameMode;
class ATrainingDummy;

// Draws everything directly on the canvas, so no widget assets are needed.
// Nothing sits on a filled panel. Text stays readable over the arena because every label is drawn
// twice, once as a dark shadow and once in its own colour.
UCLASS(NotBlueprintable)
class AStormfrayHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	// Pixels per layout unit; layouts are designed for a 1080-pixel-high view.
	float UnitScale = 1.0f;

	// Width and height of Text drawn Height layout units tall, in pixels.
	bool MeasureLabel(const FString& Text, float Height, float& OutWidth, float& OutHeight) const;

	// X is the left edge, centre or right edge of the text for Align 0, 0.5 and 1. Height is in layout units.
	void DrawLabel(const FString& Text, float X, float Y, float Height, const FLinearColor& Color, float Align = 0.0f);

	// A key-cap outline with its label centred inside. Returns the cap width in pixels.
	float DrawKey(const FString& Key, float X, float Y, float Height, const FLinearColor& Color);

	// A thin line with no backing plate. The unfilled part is a faint dark track.
	void DrawMeter(float X, float Y, float Width, float Height, float Fraction, const FLinearColor& Color);

	void DrawDummyStatus(const ATrainingDummy& Dummy);
	void DrawTargetsLeft(const AStormfrayGameMode& GameMode);
	void DrawCrosshair(const AStormfrayCharacter& Hero);
	void DrawAttacks(const AStormfrayCharacter& Hero);
	void DrawControls();
};
