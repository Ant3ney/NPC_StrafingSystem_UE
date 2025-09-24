// Fill out your copyright notice in the Description page of Project Settings.


#include "NPCStrafingComponent.h"
#include "Math/UnrealMathUtility.h"
#include "AIController.h"
#include "NavigationPath.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Character.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "NavigationSystem.h"


// Sets default values for this component's properties
UNPCStrafingComponent::UNPCStrafingComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UNPCStrafingComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
	Owner = GetOwner();
	if (Owner == nullptr || !IsValid(Owner)) {
		UE_LOG(LogTemp, Error, TEXT("UNPCStrafingComponent::BeginPlay Owner = nullptr || !IsValid(Owner)"));
		return;
	}

	AICon = Cast<AAIController>(Owner);
	if (AICon == nullptr || !IsValid(AICon)) {
		UE_LOG(LogTemp, Error, TEXT("UNPCStrafingComponent::BeginPlay AICon = nullptr || !IsValid(AICon)"));
		return;
	}


	OuterOwner = Cast<AActor>(AICon->GetPawn());
	if (OuterOwner == nullptr || !IsValid(OuterOwner)) {
		UE_LOG(LogTemp, Error, TEXT("UNPCStrafingComponent::BeginPlay OuterOwner = nullptr || !IsValid(OuterOwner)"));
		return;
	}

	MoveComp = OuterOwner->FindComponentByClass<UCharacterMovementComponent>();
	if (MoveComp == nullptr || !IsValid(MoveComp)) {
		UE_LOG(LogTemp, Error, TEXT("UNPCStrafingComponent::BeginPlay MoveComp == nullptr || !IsValid(MoveComp)"));
		return;
	}


	World = OuterOwner->GetWorld();
	if (World == nullptr || !IsValid(World)) {
		UE_LOG(LogTemp, Error, TEXT("UNPCStrafingComponent::BeginPlay World = nullptr || !IsValid(World)"));
		return;
	}
	PFC = AICon->GetPathFollowingComponent();
	if (PFC == nullptr || !IsValid(PFC)) {
		UE_LOG(LogTemp, Error, TEXT("UNPCStrafingComponent::BeginPlay PFC = nullptr || !IsValid(PFC)"));
		return;
	}

	DefaultStrafingComponentSettings = NewObject<UStrafingComponentSettings>();
	if (DefaultStrafingComponentSettings == nullptr) {
		UE_LOG(LogTemp, Error, TEXT("UNPCStrafingComponent::BeginPlay DefaultStrafingComponentSettings == nullptr"));
		return;
	}

	PFC->OnRequestFinished.AddUObject(this, &UNPCStrafingComponent::_OnStrafedToPoint);
}


// Called every frame
void UNPCStrafingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}


void UNPCStrafingComponent::StrafeNow(UStrafingComponentSettings* InStrafingComponentSettings) 
{
	if (StrafeState != EStrafeState::Unactive) {
		return;
	}

	if (World == nullptr || !IsValid(World)) {
		UE_LOG(LogTemp, Error, TEXT("UStrafingComponentTest::StrafeNow World == nullptr || !IsValid(World)"));
		return;
	}

	if (DefaultStrafingComponentSettings == nullptr) {
		UE_LOG(LogTemp, Error, TEXT("UStrafingComponentTest::StrafeNow DefaultStrafingComponentSettings == nullptr)"));
		return;
	}

	if (MoveComp == nullptr || !IsValid(MoveComp)) {
		UE_LOG(LogTemp, Error, TEXT("UStrafingComponentTest::StrafeNow MoveComp == nullptr || !IsValid(MoveComp)"));
		return;
	}

	bInitialUseRVOAvoidance = MoveComp->bUseRVOAvoidance;
	/*
	 *  Makes it so that NPCs will try and move out the way a little if they are in eachothers way
	 *  Yes, if avoidance is required it should call the OnPathUpdated method and that method should handle weather to allow the avoidence by determining if the new path is a valid strafe path.
	 *  UE does not have ways to hook into weather or not avoidence is being used so that will have to be implimented at a future time.
	 */
	MoveComp->SetAvoidanceEnabled(true);

	if (InStrafingComponentSettings == nullptr) StrafingComponentSettings = DefaultStrafingComponentSettings;
	else StrafingComponentSettings = InStrafingComponentSettings;

	FVector CurrentLocation = OuterOwner->GetActorLocation();
	FVector LineTraceStartLocation = CurrentLocation + (OuterOwner->GetActorRightVector() * StrafingComponentSettings->HorizontalStrafeLength);
	FVector LineTraceEndLocation = LineTraceStartLocation + (OuterOwner->GetActorUpVector() * StrafingComponentSettings->VerticalQueryForStrafePointLength * -1);

	FCollisionQueryParams TraceParams;
	TraceParams.AddIgnoredActor(OuterOwner);
	TraceParams.bTraceComplex = true;

	FHitResult OutHit;
	World->LineTraceSingleByChannel(
			OutHit,
			LineTraceStartLocation,
			LineTraceEndLocation,
			ECC_Visibility, 
			TraceParams
			);

	LeftStrafePoint = OutHit.Location;

	LineTraceStartLocation = CurrentLocation + (OuterOwner->GetActorRightVector() * StrafingComponentSettings->HorizontalStrafeLength * -1);
	LineTraceEndLocation = LineTraceStartLocation + (OuterOwner->GetActorUpVector() * StrafingComponentSettings->VerticalQueryForStrafePointLength * -1);


	World->LineTraceSingleByChannel(
			OutHit,
			LineTraceStartLocation,
			LineTraceEndLocation,
			ECC_Visibility, 
			TraceParams
			);

	RightStrafePoint = OutHit.Location;

	FVector NextStrafePoint = GetNextPoint();

	if (ValidateStrafePoint(NextStrafePoint)) {
		OnStrafeStarted.Broadcast();
		StrafeToPoint(NextStrafePoint);
		StrafeState = EStrafeState::Strafing;
	} else {
		ExitStrafe();
	}
}

void UNPCStrafingComponent::ExitStrafe()
{
	EStrafeState InitialStrafeState = StrafeState;
	StrafeState = EStrafeState::Unactive;

	if (InitialStrafeState == EStrafeState::Strafing) {
		OnStrafeFinished.Broadcast();
		if (AICon == nullptr || !IsValid(AICon)) {
			UE_LOG(LogTemp, Error, TEXT("UNPCStrafingComponent::ExitStrafe AICon == nullptr || !IsValid(AICon)"));
			return;
		}

		AICon->StopMovement();
		ACharacter* Character = Cast<ACharacter>(OuterOwner);
		if (Character == nullptr || !IsValid(Character)) {
			UE_LOG(LogTemp, Error, TEXT("UNPCStrafingComponent::ExitStrafe Character == nullptr || !IsValid(Character)"));
			return;
		}

		Character->bUseControllerRotationYaw = bInitialUseControllerRotationYaw;

		if (MoveComp == nullptr || !IsValid(MoveComp)) {
			UE_LOG(LogTemp, Error, TEXT("UNPCStrafingComponent::ExitStrafe MoveComp == nullptr || !IsValid(MoveComp)"));
			return;
		}

		MoveComp->SetAvoidanceEnabled(bInitialUseRVOAvoidance);

	}
}

FVector UNPCStrafingComponent::GetNextPoint() 
{
	FVector NextStrafePoint;
	if (StrafeState == EStrafeState::Strafing) {
		if (StrafeDirection == EStrafeDirection::Right) {
			StrafeDirection = EStrafeDirection::Left;
			NextStrafePoint = LeftStrafePoint;
		} else {
			StrafeDirection = EStrafeDirection::Right;
			NextStrafePoint = RightStrafePoint; 
		}
	} else { // Direction calcualtion when initalizing.
		bool bUseRight = (FMath::FRand() < 0.5f);
		if (bUseRight){
			StrafeDirection = EStrafeDirection::Right;
			NextStrafePoint = RightStrafePoint;
		}
		else { 
			StrafeDirection = EStrafeDirection::Left;
			NextStrafePoint = LeftStrafePoint;
		}
	}

	return NextStrafePoint;
}

bool UNPCStrafingComponent::ValidateStrafePoint(FVector StrafePoint)
{
	if (OuterOwner == nullptr || !IsValid(OuterOwner)) {
		UE_LOG(LogTemp, Error, TEXT("UNPCStrafingComponent::ValidateStrafePoint OuterOwner == nullptr || !IsValid(OuterOwner)"));
		return false;
	}

	if (World == nullptr || !IsValid(World)) {
		UE_LOG(LogTemp, Error, TEXT("UNPCStrafingComponent::ValidateStrafePoint World == nullptr || !IsValid(World)"));
		return false;
	}

	FVector CurrentLocation = OuterOwner->GetActorLocation();
	UNavigationPath* NavPath = UNavigationSystemV1::FindPathToLocationSynchronously(World, CurrentLocation, StrafePoint, nullptr, nullptr);
	if(NavPath == nullptr) {
		UE_LOG(LogTemp, Error, TEXT("UNPCStrafingComponent::ValidateStrafePoint Path.Num() > 2 || Path.Num() <= 0"));
		return false;
	}

	TArray<FVector> Path = NavPath->PathPoints;
	if (Path.Num() > 2 || Path.Num() <= 0) { // Having more than 3 means for sure the strafing path to target is not a straght line. having less than 1 means navigation could not find a path
		//TOOD: Bradcast failure or call failure function
		UE_LOG(LogTemp, Error, TEXT("UNPCStrafingComponent::ValidateStrafePoint Path.Num() > 2 || Path.Num() <= 0"));
		UE_LOG(LogTemp, Warning, TEXT("UStrafingComponentTest::StrafeNow Num points: %d"), Path.Num());
		return false;
	}

	return true;
}

void UNPCStrafingComponent::StrafeToPoint(FVector StrafePoint)
{
	ACharacter* Character = Cast<ACharacter>(OuterOwner);
	if (Character == nullptr || !IsValid(Character))
	{
		UE_LOG(LogTemp, Error, TEXT("UNPCStrafingComponent::StrafeToPoint Character == nullptr || !IsValid(Character)"));
		return;
	}

	bInitialUseControllerRotationYaw = Character->bUseControllerRotationYaw;
	Character->bUseControllerRotationYaw = false;

	FAIMoveRequest Req(StrafePoint);
	Req.SetUsePathfinding(true);
	Req.SetAllowPartialPath(false);
	Req.SetAcceptanceRadius(StrafingComponentSettings->AcceptanceRadius);
	Req.SetCanStrafe(true); 
	AICon->MoveTo(Req);

	if(PFC->GetPath() == nullptr) {
		UE_LOG(LogTemp, Error, TEXT("UNPCStrafingComponent::StrafeToPoint PFC->GetPath() == nullptr"));
		return;
	}

	// Yes this needs to be done every time you send the NPC to strafe to a point.
	PFC->GetPath()->AddObserver(
			FNavigationPath::FPathObserverDelegate::FDelegate::CreateUObject(
				this, &UNPCStrafingComponent::OnPathUpdated));

}

FVector UNPCStrafingComponent::GetCurrentStrafingPointTarget()
{
		if (StrafeDirection == EStrafeDirection::Right) {
			return RightStrafePoint;
		} else {
			return LeftStrafePoint; 
		}
}

void UNPCStrafingComponent::_OnStrafedToPoint(FAIRequestID RequestID, const FPathFollowingResult& Result)
{
	if ( StrafeState != EStrafeState::Strafing) {
		ExitStrafe();
		return;
	}

	OnStrafedToPoint.Broadcast();
	FVector NextStrafePoint = GetNextPoint();

	if (ValidateStrafePoint(NextStrafePoint)) {
		StrafeToPoint(NextStrafePoint);
	} else {
		ExitStrafe();
	}
}

// Something happoned where the direct strafe line was interuped so rather than have the NPC take a new possibly long (non strafing) route, consider to exit strafing
// Even though this boud method is called, that does not confirm weather or not the strafing will be affected. Simply re grab the current strafe point and check if it's valid acording to this system
void UNPCStrafingComponent::OnPathUpdated(FNavigationPath* Path, ENavPathEvent::Type Event)
{
	if (StrafeState == EStrafeState::Strafing) {
		OnStrafePathUpdatedAll.Broadcast();
		FVector CurrentStrafingPointTarget = GetCurrentStrafingPointTarget();
		if (ValidateStrafePoint(CurrentStrafingPointTarget)) {
			StrafeToPoint(CurrentStrafingPointTarget);
		} else {
			OnStrafePathUpdatedSuccessful.Broadcast();
			ExitStrafe();
		}

	} else {
		ExitStrafe();
	}
}


