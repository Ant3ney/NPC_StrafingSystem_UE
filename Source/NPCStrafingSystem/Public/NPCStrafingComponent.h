// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Controller.h"
#include "Navigation/PathFollowingComponent.h"
#include "NPCStrafingComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FStrafeStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FStrafeFinished);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FStrafedToPoint);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FStrafePathUpdatedAll);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FStrafePathUpdatedSuccessful);

UENUM(BlueprintType)  // Makes it usable in Blueprints
enum class EStrafeDirection : uint8
{
    Left     UMETA(DisplayName = "Left"),
    Right     UMETA(DisplayName = "Right"),
};

UENUM(BlueprintType)  // Makes it usable in Blueprints
enum class EStrafeState : uint8
{
    Unactive     UMETA(DisplayName = "Unactive"),
    Strafing     UMETA(DisplayName = "Strafing"),
    Exiting     UMETA(DisplayName = "Exiting")
};

class UStrafingComponentSettings;

/*
 * TODO:
 * Add settings UObject to pass in
 * Add blueprint implimentable functions that call during the events
 */

/*
 * Handles and impliments logic needed to get your NPC to strafe from left to right.
 */
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class NPCSTRAFINGSYSTEM_API UNPCStrafingComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UNPCStrafingComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
public:
	UFUNCTION(BlueprintCallable)
	void StrafeNow(UStrafingComponentSettings* InStrafingComponentSettings = nullptr);

	UFUNCTION(BlueprintCallable)
	void ExitStrafe();

	UPROPERTY(BlueprintAssignable, Category="Strafing|Events")
	FStrafeStarted OnStrafeStarted;

	UPROPERTY(BlueprintAssignable, Category="Strafing|Events")
	FStrafeFinished OnStrafeFinished;

	UPROPERTY(BlueprintAssignable, Category="Strafing|Events")
	FStrafedToPoint OnStrafedToPoint;

	// This event will call wather or not the updated strafe path is valid or not
	UPROPERTY(BlueprintAssignable, Category="Strafing|Events")
	FStrafePathUpdatedAll OnStrafePathUpdatedAll;

	// This only calls when the updated strafe path makes strafing invalid
	UPROPERTY(BlueprintAssignable, Category="Strafing|Events")
	FStrafePathUpdatedSuccessful OnStrafePathUpdatedSuccessful;
private:	
	UPROPERTY()
	AActor* Owner = nullptr;

	UPROPERTY()
	class AAIController* AICon = nullptr;

	UPROPERTY()
	AActor* OuterOwner = nullptr;

	UPROPERTY()
	class UCharacterMovementComponent* MoveComp = nullptr;

	UPROPERTY()
	UPathFollowingComponent* PFC = nullptr;

	UPROPERTY()
	UStrafingComponentSettings* StrafingComponentSettings = nullptr;

	UPROPERTY()
	UStrafingComponentSettings* DefaultStrafingComponentSettings = nullptr;


	UPROPERTY()
	UWorld* World = nullptr;

	FVector GetNextPoint();
	bool ValidateStrafePoint(FVector StrafePoint);
	void StrafeToPoint(FVector Point);
	FVector GetCurrentStrafingPointTarget();
	void _OnStrafedToPoint(FAIRequestID RequestID, const FPathFollowingResult& Result);
	void OnPathUpdated(FNavigationPath* Path, ENavPathEvent::Type Event);

	FVector LeftStrafePoint;
	FVector RightStrafePoint;
	EStrafeDirection StrafeDirection = EStrafeDirection::Right;
	EStrafeState StrafeState = EStrafeState::Unactive;
	bool bInitialUseControllerRotationYaw;
	bool bInitialUseRVOAvoidance;
};

UCLASS(BlueprintType, Blueprintable)
class NPCSTRAFINGSYSTEM_API UStrafingComponentSettings : public UObject
{
	GENERATED_BODY()
public:
	// These will show as pins when you construct the object in BP (see ExposeOnSpawn)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ExposeOnSpawn=true))
	float HorizontalStrafeLength = 600;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ExposeOnSpawn=true))
	float VerticalQueryForStrafePointLength = 500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ExposeOnSpawn=true))
	float AcceptanceRadius = 75;
};
