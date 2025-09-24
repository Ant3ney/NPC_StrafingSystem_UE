// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Controller.h"
#include "Navigation/PathFollowingComponent.h"
#include "StrafingComponentTest.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class NPCSTRAFINGSYSTEM_API UStrafingComponentTest : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UStrafingComponentTest();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable)
	void StrafeNow();
		
private:
	UPROPERTY()
	AActor* OuterOwner = nullptr;
	
	UPROPERTY()
	AActor* Owner = nullptr;

	UPROPERTY()
	class AAIController* AICon = nullptr;

	UPROPERTY()
	UWorld* World = nullptr;

	void OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result);
};
