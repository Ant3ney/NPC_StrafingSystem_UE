// Fill out your copyright notice in the Description page of Project Settings.


#include "StrafingComponentTest.h"
#include "AIController.h"
#include "NavigationPath.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Character.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "NavigationSystem.h"

// Sets default values for this component's properties
UStrafingComponentTest::UStrafingComponentTest()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;
	// ...
	
}


// Called when the game starts
void UStrafingComponentTest::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
	Owner = GetOwner();
	if (Owner == nullptr || !IsValid(Owner)) {
		UE_LOG(LogTemp, Warning, TEXT("UStrafingComponentTest::BeginPlay Owner = nullptr || !IsValid(Owner)"));
		return;
	}

	AICon = Cast<AAIController>(Owner);
	if (AICon == nullptr || !IsValid(AICon)) {
		UE_LOG(LogTemp, Warning, TEXT("UStrafingComponentTest::BeginPlay AICon = nullptr || !IsValid(AICon)"));
		return;
	}


	OuterOwner = Cast<AActor>(AICon->GetPawn());
	if (OuterOwner == nullptr || !IsValid(OuterOwner)) {
		UE_LOG(LogTemp, Warning, TEXT("UStrafingComponentTest::BeginPlay OuterOwner = nullptr || !IsValid(OuterOwner)"));
		return;
	}

	World = OuterOwner->GetWorld();
	if (World == nullptr || !IsValid(World)) {
		UE_LOG(LogTemp, Warning, TEXT("UStrafingComponentTest::BeginPlay World = nullptr || !IsValid(World)"));
		return;
	}
}


// Called every frame
void UStrafingComponentTest::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UStrafingComponentTest::StrafeNow()
{
	if (World == nullptr || !IsValid(World)) {
		UE_LOG(LogTemp, Warning, TEXT("UStrafingComponentTest::StrafeNow World = nullptr || !IsValid(World)"));
		return;
	}

	FVector CurrentLocation = OuterOwner->GetActorLocation();
	FVector StartLineTraceDown = CurrentLocation + (OuterOwner->GetActorRightVector() * 600);
	FVector EndLineTraceDown = StartLineTraceDown + (OuterOwner->GetActorUpVector() * -500);

	FCollisionQueryParams TraceParams;
	TraceParams.AddIgnoredActor(OuterOwner); // Ignore the actor performing the trace
	TraceParams.bTraceComplex = true;

	FHitResult OutHit;
	bool bHit = World->LineTraceSingleByChannel(
			OutHit,
			StartLineTraceDown,
			EndLineTraceDown,
			ECC_Visibility, // Or other ECollisionChannel like ECC_WorldStatic, ECC_Pawn, etc.
			TraceParams
			);

	if (bHit)
	{
		// A hit occurred, process OutHit data
		UE_LOG(LogTemp, Warning, TEXT("Hit Actor: %s"), *OutHit.GetActor()->GetName());
		// You can access other information like OutHit.Location, OutHit.ImpactPoint, etc.
	}

	// Optional: Draw a debug line to visualize the trace
	DrawDebugLine(World, StartLineTraceDown, EndLineTraceDown, bHit ? FColor::Green : FColor::Red, false, 5.f);
	// 
	//


	UNavigationPath* NavPath = UNavigationSystemV1::FindPathToLocationSynchronously(World, CurrentLocation, OutHit.Location, nullptr, nullptr);
	TArray<FVector> Path = NavPath->PathPoints;;

	if (Path.Num() > 2)
	{
		//TOOD: Bradcast failure or call failure function
		UE_LOG(LogTemp, Warning, TEXT("UStrafingComponentTest::StrafeNow Failed point"));
		UE_LOG(LogTemp, Warning, TEXT("UStrafingComponentTest::StrafeNow Num points: %d"), Path.Num());
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("UStrafingComponentTest::StrafeNow Successfull point"));
	const float AcceptanceRadius = 75.f;


	AICon->ClearFocus(EAIFocusPriority::Default);
	AICon->ClearFocus(EAIFocusPriority::Gameplay);
	AICon->ClearFocus(EAIFocusPriority::Move);

	if (ACharacter* C = Cast<ACharacter>(OuterOwner))
	{
		C->bUseControllerRotationYaw = false;
		const UCharacterMovementComponent* M = C->GetCharacterMovement();
		UE_LOG(LogTemp, Warning, TEXT("Strafe Debug — bUseControllerRotationYaw:%d, bOrientRotationToMovement:%d, bUseControllerDesiredRotation:%d"),
				C->bUseControllerRotationYaw,
				M ? (int)M->bOrientRotationToMovement : -1,
				M ? (int)M->bUseControllerDesiredRotation : -1);
	}

	UE_LOG(LogTemp, Warning, TEXT("HasFocus:%d  FocusActor:%s"),
			AICon->GetFocusActor()!=nullptr,
			*GetNameSafe(AICon->GetFocusActor()));

	AICon->GetPathFollowingComponent()->OnRequestFinished.AddUObject(this, &UStrafingComponentTest::OnMoveCompleted);

	FAIMoveRequest Req(OutHit.Location);
	Req.SetUsePathfinding(true);
	Req.SetAllowPartialPath(false);
	Req.SetAcceptanceRadius(AcceptanceRadius);
	Req.SetCanStrafe(true);                 // <-- key
	AICon->MoveTo(Req);

	//AICon->MoveToLocation(OutHit.Location, AcceptanceRadius, bStopOnOverlap,
	//		bUsePathfinding, bProjectToNav, bCanStrafe);
	//UAIBlueprintHelperLibrary::SimpleMoveToLocation(AICon, OutHit.Location);
}

void UStrafingComponentTest::OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result)
{

	UE_LOG(LogTemp, Warning, TEXT("UStrafingComponentTest::OnMoveCompleted"));
}

