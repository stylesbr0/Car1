#include "StormfrayVisuals.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Stormfray.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace StormfrayVisuals
{
	const FLinearColor FireGlow(9.0f, 2.2f, 0.25f);
	const FLinearColor FlameGlow(8.0f, 4.5f, 0.6f);
	const FLinearColor IceGlow(0.9f, 4.5f, 9.0f);
	const FLinearColor ThunderGlow(6.5f, 5.2f, 12.0f);
	const FLinearColor FireLight(1.0f, 0.42f, 0.12f);
	const FLinearColor IceLight(0.35f, 0.75f, 1.0f);
	const FLinearColor ThunderLight(0.72f, 0.62f, 1.0f);

	static const FName ColorParameter(TEXT("Color"));

	UStaticMesh* FindShape(EStormfrayShape Shape)
	{
		static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
		static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));

		switch (Shape)
		{
		case EStormfrayShape::Sphere:
			return Sphere.Object;
		case EStormfrayShape::Cylinder:
			return Cylinder.Object;
		case EStormfrayShape::Cone:
			return Cone.Object;
		default:
			return Cube.Object;
		}
	}

	UStaticMeshComponent* AddPart(AActor& Owner, USceneComponent* Parent, const FString& Name, EStormfrayShape Shape,
		const FVector& Location, const FRotator& Rotation, const FVector& SizeCm)
	{
		UStaticMeshComponent* Part = Owner.CreateDefaultSubobject<UStaticMeshComponent>(FName(*Name));
		Part->SetupAttachment(Parent);
		Part->SetStaticMesh(FindShape(Shape));
		Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Part->SetRelativeLocation(Location);
		Part->SetRelativeRotation(Rotation);
		Part->SetRelativeScale3D(SizeCm / 100.0);
		return Part;
	}

	static UMaterialInterface* GetSurfaceMaterial()
	{
		return LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}

	// The engine ships no documented glowing material with a colour parameter. This unlit one is what
	// the editor tints for its level-colouring view. If it is missing or changes, glow falls back to a
	// plain lit surface, and the point lights beside every effect still carry the look.
	static UMaterialInterface* GetGlowMaterial()
	{
		UMaterialInterface* Candidate = GEngine ? GEngine->LevelColorationUnlitMaterial.Get() : nullptr;
		if (Candidate)
		{
			TArray<FMaterialParameterInfo> Parameters;
			TArray<FGuid> Ids;
			Candidate->GetAllVectorParameterInfo(Parameters, Ids);
			for (const FMaterialParameterInfo& Parameter : Parameters)
			{
				if (Parameter.Name == ColorParameter)
				{
					return Candidate;
				}
			}
		}

		static bool bWarned = false;
		if (!bWarned)
		{
			bWarned = true;
			UE_LOG(LogStormfray, Warning, TEXT("No tintable unlit engine material found; glowing parts will use a lit material."));
		}
		return GetSurfaceMaterial();
	}

	static UMaterialInstanceDynamic* MakeTinted(UMaterialInterface* Parent, UObject* Outer, const FLinearColor& Color)
	{
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Parent, Outer);
		SetColor(Material, Color);
		return Material;
	}

	UMaterialInstanceDynamic* MakeSurface(UObject* Outer, const FLinearColor& Color)
	{
		return MakeTinted(GetSurfaceMaterial(), Outer, Color);
	}

	UMaterialInstanceDynamic* MakeGlow(UObject* Outer, const FLinearColor& Color)
	{
		return MakeTinted(GetGlowMaterial(), Outer, Color);
	}

	void SetColor(UMaterialInstanceDynamic* Material, const FLinearColor& Color)
	{
		if (Material)
		{
			Material->SetVectorParameterValue(ColorParameter, Color);
		}
	}
}
