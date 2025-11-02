#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/PrimitiveComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "GridManager.h"

#include "GDMovementComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class UNREALCHALLENGE_API UGDMovementComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGDMovementComponent();

protected:
	virtual void BeginPlay() override;

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION()
	void MoveActorX(const FInputActionValue& Value);

	UFUNCTION()
	void MoveActorY(const FInputActionValue& Value);

	UFUNCTION()
	void Interact();

	// Jump function
	UFUNCTION()
	void Jump();

	// Check if ball is on ground using physics
	bool IsGrounded();

	UPROPERTY(EditAnywhere, Category = "Pawn")
	APawn* SnowmanPawn;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputMappingContext* MappingContext;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* InputAxisX;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* InputAxisY;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* InputActionInteract;

	// Jump input action (separate from interact)
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* InputActionJump;

	// Physics-based movement settings
	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	float MOVE_FORCE = 2000.0f;  // Force applied to move the ball

	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	float MAX_SPEED = 1000.0f;  // Maximum velocity

	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	float AIR_CONTROL = 0.3f;  // How much control you have in air (0-1)

	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	float DRAG_COEFFICIENT = 0.5f;  // Air resistance

	// Jump settings
	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	float JUMP_IMPULSE = 75.0f;  // Upward impulse for jumping

	// Ground detection
	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	float GROUND_TRACE_DISTANCE = 70.0f;

	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	float SPHERE_RADIUS = 50.0f;

	// Coyote time - allows jumping shortly after leaving platform
	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	float COYOTE_TIME = 0.15f;

	// Camera
	UPROPERTY(EditAnywhere, Category = "Camera")
	class USpringArmComponent* SpringArm;

	// Debug
	UPROPERTY(EditAnywhere, Category = "Debug")
	bool bShowDebugTraces = true;

	UPROPERTY(EditAnywhere, Category = "Debug")
	bool bShowVelocityInfo = false;

	float xMoveInput = 0.0f;
	float yMoveInput = 0.0f;

private:
	AGridManager* GridManager = nullptr;

	// Physics component reference
	UPrimitiveComponent* PhysicsComponent = nullptr;

	// Jump state
	bool bIsGrounded = false;
	float timeSinceGrounded = 0.0f;
	bool bJumpRequested = false;
};