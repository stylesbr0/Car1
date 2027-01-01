#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "StormfrayGameMode.generated.h"

class ATrainingDummy;

// Builds the whole level when play starts, so it works in any empty map.
UCLASS()
class AStormfrayGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AStormfrayGameMode();

	virtual void StartPlay() override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	void ResetDummies();

	const TArray<TObjectPtr<ATrainingDummy>>& GetDummies() const { return Dummies; }
	int32 CountStanding() const;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<ATrainingDummy>> Dummies;

	UPROPERTY(Transient)
	TObjectPtr<AActor> ArenaStart;
};
