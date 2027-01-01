#pragma once

#include "CoreMinimal.h"

class AActor;
class UMaterialInstanceDynamic;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

enum class EStormfrayShape : uint8
{
	Cube,
	Sphere,
	Cylinder,
	Cone
};

// Everything on screen is built from the engine's basic shapes (100 cm across, pivot in the middle).
namespace StormfrayVisuals
{
	// Call only from a UObject constructor.
	UStaticMesh* FindShape(EStormfrayShape Shape);

	// Creates a mesh part without collision. Call only from Owner's constructor. SizeCm is the full size.
	UStaticMeshComponent* AddPart(AActor& Owner, USceneComponent* Parent, const FString& Name, EStormfrayShape Shape,
		const FVector& Location, const FRotator& Rotation, const FVector& SizeCm);

	// Ordinary lit surface.
	UMaterialInstanceDynamic* MakeSurface(UObject* Outer, const FLinearColor& Color);

	// Self-lit surface; values above 1 bloom.
	UMaterialInstanceDynamic* MakeGlow(UObject* Outer, const FLinearColor& Color);

	void SetColor(UMaterialInstanceDynamic* Material, const FLinearColor& Color);

	extern const FLinearColor FireGlow;
	extern const FLinearColor FlameGlow;
	extern const FLinearColor IceGlow;
	extern const FLinearColor ThunderGlow;
	extern const FLinearColor FireLight;
	extern const FLinearColor IceLight;
	extern const FLinearColor ThunderLight;
}
