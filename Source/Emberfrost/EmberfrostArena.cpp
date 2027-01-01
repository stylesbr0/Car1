#include "EmberfrostArena.h"

#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EmberfrostVisuals.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"

namespace
{
	constexpr double HalfArena = 1600.0;
	constexpr double WallHeight = 440.0;
	constexpr double WallThickness = 120.0;
	constexpr double PillarSpot = 1080.0;
	constexpr double PillarWidth = 150.0;
	constexpr double PillarHeight = 330.0;
	constexpr double Mortar = 4.0;
}

AEmberfrostArena::AEmberfrostArena()
{
	PrimaryActorTick.bCanEverTick = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	CubeMesh = EmberfrostVisuals::FindShape(EEmberfrostShape::Cube);
	SphereMesh = EmberfrostVisuals::FindShape(EEmberfrostShape::Sphere);

	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(GetRootComponent());

	// A low, warm sun leaves the stone dim enough for fire and ice to stand out.
	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(GetRootComponent());
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetRelativeRotation(FRotator(-32.0, 35.0, 0.0));
	Sun->SetIntensity(4.0f);
	Sun->SetLightColor(FLinearColor(1.0f, 0.86f, 0.7f));
	Sun->SetAtmosphereSunLight(true);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(GetRootComponent());
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;

	AddBlocker(TEXT("FloorBlocker"), FVector(0.0, 0.0, -50.0), FVector(HalfArena + WallThickness, HalfArena + WallThickness, 50.0));

	const double WallCenter = HalfArena + WallThickness / 2.0;
	const FVector WallX(WallThickness / 2.0, HalfArena + WallThickness, WallHeight / 2.0);
	const FVector WallY(HalfArena + WallThickness, WallThickness / 2.0, WallHeight / 2.0);
	AddBlocker(TEXT("WallBlockerNorth"), FVector(WallCenter, 0.0, WallHeight / 2.0), WallX);
	AddBlocker(TEXT("WallBlockerSouth"), FVector(-WallCenter, 0.0, WallHeight / 2.0), WallX);
	AddBlocker(TEXT("WallBlockerEast"), FVector(0.0, WallCenter, WallHeight / 2.0), WallY);
	AddBlocker(TEXT("WallBlockerWest"), FVector(0.0, -WallCenter, WallHeight / 2.0), WallY);

	for (int32 Corner = 0; Corner < 4; ++Corner)
	{
		const double X = (Corner & 1) ? PillarSpot : -PillarSpot;
		const double Y = (Corner & 2) ? PillarSpot : -PillarSpot;
		AddBlocker(FString::Printf(TEXT("PillarBlocker%d"), Corner), FVector(X, Y, PillarHeight / 2.0),
			FVector(PillarWidth / 2.0, PillarWidth / 2.0, PillarHeight / 2.0));

		UPointLightComponent* Lamp = CreateDefaultSubobject<UPointLightComponent>(FName(*FString::Printf(TEXT("PillarLight%d"), Corner)));
		Lamp->SetupAttachment(GetRootComponent());
		Lamp->SetMobility(EComponentMobility::Movable);
		Lamp->SetRelativeLocation(FVector(X, Y, PillarHeight + 120.0));
		Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Lamp->SetIntensity(45.0f);
		Lamp->SetAttenuationRadius(1100.0f);
		Lamp->SetCastShadows(false);
		Lamp->SetLightColor((Corner & 2) ? EmberfrostVisuals::IceLight : EmberfrostVisuals::FireLight);
	}
}

TArray<FVector> AEmberfrostArena::GetDummySpots()
{
	return {
		FVector(-450.0, -330.0, 0.0),
		FVector(-450.0, 330.0, 0.0),
		FVector(50.0, -780.0, 0.0),
		FVector(150.0, 0.0, 0.0),
		FVector(50.0, 780.0, 0.0),
		FVector(850.0, 280.0, 0.0)};
}

void AEmberfrostArena::BeginPlay()
{
	Super::BeginPlay();

	for (const float Shade : {0.13f, 0.17f, 0.21f, 0.26f})
	{
		StoneMaterials.Add(EmberfrostVisuals::MakeSurface(this, FLinearColor(Shade, Shade * 0.95f, Shade * 0.87f)));
	}

	// Fixed seed: the arena looks the same every time.
	const FRandomStream Random(7);
	BuildFloor(Random);
	BuildWalls(Random);
	BuildPillars(Random);
}

UBoxComponent* AEmberfrostArena::AddBlocker(const FString& Name, const FVector& Center, const FVector& HalfSize)
{
	UBoxComponent* Blocker = CreateDefaultSubobject<UBoxComponent>(FName(*Name));
	Blocker->SetupAttachment(GetRootComponent());
	Blocker->SetRelativeLocation(Center);
	Blocker->InitBoxExtent(HalfSize);
	Blocker->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	return Blocker;
}

UStaticMeshComponent* AEmberfrostArena::AddStone(UStaticMesh* Mesh, UMaterialInstanceDynamic* Material, const FVector& Center, const FVector& SizeCm, double Yaw)
{
	UStaticMeshComponent* Stone = NewObject<UStaticMeshComponent>(this);
	Stone->SetupAttachment(GetRootComponent());
	Stone->SetStaticMesh(Mesh);
	Stone->SetMaterial(0, Material);
	Stone->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Stone->SetRelativeLocation(Center);
	Stone->SetRelativeRotation(FRotator(0.0, Yaw, 0.0));
	Stone->SetRelativeScale3D(SizeCm / 100.0);
	Stone->RegisterComponent();
	Stones.Add(Stone);
	return Stone;
}

UMaterialInstanceDynamic* AEmberfrostArena::PickStone(const FRandomStream& Random) const
{
	return StoneMaterials[Random.RandRange(0, StoneMaterials.Num() - 1)];
}

void AEmberfrostArena::BuildFloor(const FRandomStream& Random)
{
	UMaterialInstanceDynamic* Grout = EmberfrostVisuals::MakeSurface(this, FLinearColor(0.035f, 0.033f, 0.03f));
	AddStone(CubeMesh, Grout, FVector(0.0, 0.0, -14.0), FVector(HalfArena * 2.0, HalfArena * 2.0, 20.0));

	constexpr int32 TilesPerSide = 10;
	constexpr double TileSize = HalfArena * 2.0 / TilesPerSide;
	for (int32 Row = 0; Row < TilesPerSide; ++Row)
	{
		for (int32 Column = 0; Column < TilesPerSide; ++Column)
		{
			const double Sink = Random.GetFraction() * 1.5;
			const FVector Center(-HalfArena + (Row + 0.5) * TileSize, -HalfArena + (Column + 0.5) * TileSize, -10.0 - Sink);
			AddStone(CubeMesh, PickStone(Random), Center, FVector(TileSize - Mortar, TileSize - Mortar, 20.0));
		}
	}
}

void AEmberfrostArena::BuildWalls(const FRandomStream& Random)
{
	UMaterialInstanceDynamic* Grout = EmberfrostVisuals::MakeSurface(this, FLinearColor(0.035f, 0.033f, 0.03f));

	constexpr int32 Courses = 4;
	constexpr int32 BlocksPerCourse = 9;
	constexpr double CourseHeight = WallHeight / Courses;
	constexpr double WallLength = HalfArena * 2.0 + WallThickness * 2.0;
	constexpr double BlockLength = WallLength / BlocksPerCourse;

	for (int32 Side = 0; Side < 4; ++Side)
	{
		const double Yaw = Side * 90.0;
		const FRotator Turn(0.0, Yaw, 0.0);
		const double Distance = HalfArena + WallThickness / 2.0;

		AddStone(CubeMesh, Grout, Turn.RotateVector(FVector(Distance, 0.0, WallHeight / 2.0)),
			FVector(WallThickness - 16.0, WallLength - 16.0, WallHeight - 8.0), Yaw);

		for (int32 Course = 0; Course < Courses; ++Course)
		{
			// Alternate courses shift by half a block and close each end with a half block.
			const bool bShifted = Course % 2 == 1;
			const int32 Count = bShifted ? BlocksPerCourse + 1 : BlocksPerCourse;
			double Start = -WallLength / 2.0;
			for (int32 Block = 0; Block < Count; ++Block)
			{
				const bool bHalf = bShifted && (Block == 0 || Block == Count - 1);
				const double Length = bHalf ? BlockLength / 2.0 : BlockLength;
				const double Jut = Random.GetFraction() * 6.0;
				const FVector Center(Distance - Jut / 2.0, Start + Length / 2.0, (Course + 0.5) * CourseHeight);
				AddStone(CubeMesh, PickStone(Random), Turn.RotateVector(Center),
					FVector(WallThickness - Jut, Length - Mortar, CourseHeight - Mortar), Yaw);
				Start += Length;
			}
		}

		constexpr int32 Merlons = 8;
		for (int32 Merlon = 0; Merlon < Merlons; ++Merlon)
		{
			const double Along = (Merlon + 0.5) / Merlons * WallLength - WallLength / 2.0;
			AddStone(CubeMesh, PickStone(Random), Turn.RotateVector(FVector(Distance, Along, WallHeight + 40.0)),
				FVector(WallThickness, 190.0, 80.0), Yaw);
		}
	}
}

void AEmberfrostArena::BuildPillars(const FRandomStream& Random)
{
	UMaterialInstanceDynamic* Ember = EmberfrostVisuals::MakeGlow(this, EmberfrostVisuals::FireGlow);
	UMaterialInstanceDynamic* Frost = EmberfrostVisuals::MakeGlow(this, EmberfrostVisuals::IceGlow);

	constexpr int32 Drums = 3;
	constexpr double DrumHeight = PillarHeight / Drums;
	for (int32 Corner = 0; Corner < 4; ++Corner)
	{
		const FVector Base((Corner & 1) ? PillarSpot : -PillarSpot, (Corner & 2) ? PillarSpot : -PillarSpot, 0.0);
		for (int32 Drum = 0; Drum < Drums; ++Drum)
		{
			const double Width = PillarWidth - Drum * 12.0;
			AddStone(CubeMesh, PickStone(Random), Base + FVector(0.0, 0.0, (Drum + 0.5) * DrumHeight),
				FVector(Width, Width, DrumHeight - Mortar));
		}

		UStaticMeshComponent* Orb = AddStone(SphereMesh, (Corner & 2) ? Frost : Ember, Base + FVector(0.0, 0.0, PillarHeight + 34.0), FVector(64.0));
		Orb->SetCastShadow(false);
	}
}
