#include "GDMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "DrawDebugHelpers.h"
#include "Components/StaticMeshComponent.h"

UGDMovementComponent::UGDMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UGDMovementComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!SnowmanPawn)
	{
		SnowmanPawn = Cast<APawn>(GetOwner());
		if (!SnowmanPawn)
		{
			UE_LOG(LogTemp, Error, TEXT("UGDMovementComponent: SnowmanPawn is null and owner is not a pawn."));
			return;
		}
	}

	// CHANGED: Find the physics-enabled component (no longer assumes root is physics-enabled)
	TArray<UPrimitiveComponent*> PrimitiveComponents;
	SnowmanPawn->GetComponents<UPrimitiveComponent>(PrimitiveComponents);

	for (UPrimitiveComponent* Comp : PrimitiveComponents)
	{
		if (Comp->IsSimulatingPhysics())
		{
			PhysicsComponent = Comp;
			break;
		}
	}

	if (!PhysicsComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("UGDMovementComponent: No physics-enabled PrimitiveComponent found!"));
		return;
	}

	// Check if physics is enabled
	if (!PhysicsComponent->IsSimulatingPhysics())
	{
		UE_LOG(LogTemp, Warning, TEXT("UGDMovementComponent: Physics not enabled! Enable 'Simulate Physics' on your mesh/collision component."));
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("UGDMovementComponent: Physics simulation detected and ready!"));

		// Set up physics properties for better control
		PhysicsComponent->SetLinearDamping(DRAG_COEFFICIENT);
		PhysicsComponent->SetAngularDamping(0.5f);

		// Auto-detect sphere radius
		if (UStaticMeshComponent* MeshComp = Cast<UStaticMeshComponent>(PhysicsComponent))
		{
			FVector BoxExtent = MeshComp->Bounds.BoxExtent;
			SPHERE_RADIUS = FMath::Max3(BoxExtent.X, BoxExtent.Y, BoxExtent.Z);
		}
	}

	// Find the Spring Arm component
	TArray<USpringArmComponent*> SpringArms;
	SnowmanPawn->GetComponents<USpringArmComponent>(SpringArms);
	if (SpringArms.Num() > 0)
	{
		SpringArm = SpringArms[0];
		UE_LOG(LogTemp, Log, TEXT("UGDMovementComponent: Spring Arm found!"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("UGDMovementComponent: Spring Arm not found!"));
	}

	for (TActorIterator<AGridManager> It(GetWorld()); It; ++It)
	{
		GridManager = *It;
		break;
	}
	if (!GridManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("UGDMovementComponent: GridManager not found in level."));
	}

	APlayerController* PlayerController = Cast<APlayerController>(SnowmanPawn->GetController());
	if (!PlayerController)
	{
		UE_LOG(LogTemp, Warning, TEXT("UGDMovementComponent: No PlayerController found."));
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer());

	if (Subsystem && MappingContext)
	{
		Subsystem->ClearAllMappings();
		Subsystem->AddMappingContext(MappingContext, 0);
	}

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerController->InputComponent);
	if (EnhancedInput)
	{
		if (InputAxisX)
			EnhancedInput->BindAction(InputAxisX, ETriggerEvent::Triggered, this, &UGDMovementComponent::MoveActorX);
		if (InputAxisY)
			EnhancedInput->BindAction(InputAxisY, ETriggerEvent::Triggered, this, &UGDMovementComponent::MoveActorY);

		if (InputActionInteract)
			EnhancedInput->BindAction(InputActionInteract, ETriggerEvent::Triggered, this, &UGDMovementComponent::Interact);
		else
			UE_LOG(LogTemp, Warning, TEXT("UGDMovementComponent: InputActionInteract not assigned!"));

		if (InputActionJump)
			EnhancedInput->BindAction(InputActionJump, ETriggerEvent::Triggered, this, &UGDMovementComponent::Jump);
		else
			UE_LOG(LogTemp, Warning, TEXT("UGDMovementComponent: InputActionJump not assigned!"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("UGDMovementComponent: EnhancedInputComponent not found."));
	}
}

// NEW FUNCTION: Check if grounded using sphere trace
bool UGDMovementComponent::IsGrounded()
{
	if (!PhysicsComponent)
		return false;

	FVector StartLocation = PhysicsComponent->GetComponentLocation();
	FVector EndLocation = StartLocation - FVector(0, 0, GROUND_TRACE_DISTANCE);

	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(SnowmanPawn);

	// Sphere trace downward to check for ground
	bool bHit = GetWorld()->SweepSingleByChannel(
		HitResult,
		StartLocation,
		EndLocation,
		FQuat::Identity,
		ECC_Visibility,
		FCollisionShape::MakeSphere(SPHERE_RADIUS * 0.95f),
		QueryParams
	);

	// Debug visualization
	if (bShowDebugTraces)
	{
		DrawDebugLine(GetWorld(), StartLocation, EndLocation, bHit ? FColor::Green : FColor::Red, false, 0.1f, 0, 2.0f);
		if (bHit)
		{
			DrawDebugSphere(GetWorld(), HitResult.Location, 10.0f, 12, FColor::Green, false, 0.1f);
		}
	}

	return bHit;
}

void UGDMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// CHANGED: Check if physics component exists and is simulating
	if (!PhysicsComponent || !PhysicsComponent->IsSimulatingPhysics())
		return;

	// CHANGED: Use IsGrounded() function instead of Z position check
	bool bWasGrounded = bIsGrounded;
	bIsGrounded = IsGrounded();

	// CHANGED: Track time since grounded for coyote time
	if (bIsGrounded)
	{
		timeSinceGrounded = 0.0f;
	}
	else
	{
		timeSinceGrounded += DeltaTime;
	}

	// Log landing
	if (!bWasGrounded && bIsGrounded)
	{
		UE_LOG(LogTemp, Log, TEXT("Ball landed!"));
	}

	// CHANGED: Apply forces instead of directly setting position
	if (xMoveInput != 0.0f || yMoveInput != 0.0f)
	{
		FVector MoveDirection = FVector(xMoveInput, yMoveInput, 0.0f).GetSafeNormal();

		// Apply air control modifier
		float controlMultiplier = bIsGrounded ? 1.0f : AIR_CONTROL;
		FVector Force = MoveDirection * MOVE_FORCE * controlMultiplier;

		// Apply force to physics body
		PhysicsComponent->AddForce(Force, NAME_None, true);

		// CHANGED: Limit maximum speed instead of applying deceleration
		FVector Velocity = PhysicsComponent->GetPhysicsLinearVelocity();
		FVector HorizontalVelocity = FVector(Velocity.X, Velocity.Y, 0.0f);

		if (HorizontalVelocity.Size() > MAX_SPEED)
		{
			FVector ClampedVelocity = HorizontalVelocity.GetSafeNormal() * MAX_SPEED;
			PhysicsComponent->SetPhysicsLinearVelocity(FVector(ClampedVelocity.X, ClampedVelocity.Y, Velocity.Z));
		}
	}

	// CHANGED: Handle jump with impulse instead of velocity
	if (bJumpRequested)
	{
		if (bIsGrounded || timeSinceGrounded < COYOTE_TIME)
		{
			// Apply upward impulse
			PhysicsComponent->AddImpulse(FVector(0, 0, JUMP_IMPULSE), NAME_None, true);
			timeSinceGrounded = COYOTE_TIME;  // Prevent double jump
			UE_LOG(LogTemp, Log, TEXT("Jump applied! Impulse: %f"), JUMP_IMPULSE);
		}
		bJumpRequested = false;
	}

	// Update Spring Arm position to follow the ball
	if (SpringArm && PhysicsComponent)
	{
		FVector BallLocation = PhysicsComponent->GetComponentLocation();
		SpringArm->SetWorldLocation(BallLocation);
	}

	// NEW: Debug velocity info on screen
	if (bShowVelocityInfo)
	{
		FVector Velocity = PhysicsComponent->GetPhysicsLinearVelocity();
		GEngine->AddOnScreenDebugMessage(1, 0.0f, FColor::Cyan,
			FString::Printf(TEXT("Velocity: %.1f, %.1f, %.1f | Speed: %.1f"),
				Velocity.X, Velocity.Y, Velocity.Z, Velocity.Size()));
		GEngine->AddOnScreenDebugMessage(2, 0.0f, FColor::Yellow,
			FString::Printf(TEXT("Grounded: %s"), bIsGrounded ? TEXT("YES") : TEXT("NO")));
	}

	// CHANGED: Reset input instead of applying deceleration
	xMoveInput = 0.0f;
	yMoveInput = 0.0f;
}

// CHANGED: Store input instead of directly setting speed
void UGDMovementComponent::MoveActorX(const FInputActionValue& Value)
{
	float Input = Value.Get<float>();
	xMoveInput = FMath::Clamp(Input, -1.0f, 1.0f);
}

// CHANGED: Store input instead of directly setting speed
void UGDMovementComponent::MoveActorY(const FInputActionValue& Value)
{
	float Input = Value.Get<float>();
	yMoveInput = FMath::Clamp(Input, -1.0f, 1.0f);
}

void UGDMovementComponent::Interact()
{
	if (!GridManager || !SnowmanPawn)
	{
		UE_LOG(LogTemp, Warning, TEXT("UGDMovementComponent: Cannot interact — GridManager or SnowmanPawn missing."));
		return;
	}

	FVector Loc = SnowmanPawn->GetActorLocation() - GridManager->GetActorLocation();
	int32 X = FMath::RoundToInt(Loc.X / GridManager->TileSize);
	int32 Y = FMath::RoundToInt(Loc.Y / GridManager->TileSize);

	GridManager->RevealTileAt(X, Y);
}

// CHANGED: Set jump request flag instead of directly setting velocity
void UGDMovementComponent::Jump()
{
	bJumpRequested = true;
}