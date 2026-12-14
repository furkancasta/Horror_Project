// Copyright Epic Games, Inc. All Rights Reserved.

#include "Horror_ProjectCharacter.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Door.h"
#include "GameFramework/PlayerController.h"
#include "DrawDebugHelpers.h"
#include "SecurityMonitor.h"
#include "Horror_Project.h"

AHorror_ProjectCharacter::AHorror_ProjectCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);
	
	// Create the first person mesh that will be viewed only by this character's owner
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));

	FirstPersonMesh->SetupAttachment(GetMesh());
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));

	// Create the Camera Component	
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("First Person Camera"));
	FirstPersonCameraComponent->SetupAttachment(FirstPersonMesh, FName("head"));
	FirstPersonCameraComponent->SetRelativeLocationAndRotation(FVector(-2.8f, 5.89f, 0.0f), FRotator(0.0f, 90.0f, -90.0f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;
	FirstPersonCameraComponent->bEnableFirstPersonFieldOfView = true;
	FirstPersonCameraComponent->bEnableFirstPersonScale = true;
	FirstPersonCameraComponent->FirstPersonFieldOfView = 70.0f;
	FirstPersonCameraComponent->FirstPersonScale = 0.6f;

	// configure the character comps
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	GetCapsuleComponent()->SetCapsuleSize(34.0f, 96.0f);

	// Configure character movement
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->AirControl = 0.5f;

	PrimaryActorTick.bCanEverTick = true;
	CurrentStamina = MaxStamina;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;

	// FlashlightArm ayarlari
	FlashlightSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("FlashlightSpringArm"));
	FlashlightSpringArm->SetupAttachment(FirstPersonCameraComponent);
	FlashlightSpringArm->SetRelativeLocation(FVector(22.0f, 14.0f, -16.0f));
	FlashlightSpringArm->TargetArmLength = 0.0f;
	FlashlightSpringArm->bDoCollisionTest = false;
	FlashlightSpringArm->bEnableCameraRotationLag = true;
	FlashlightSpringArm->CameraRotationLagSpeed = 8.5f;

	// Crouch ayarlari
	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;
	GetCharacterMovement()->SetCrouchedHalfHeight(45.0f);
	GetCharacterMovement()->MaxWalkSpeedCrouched = 150.0f;
}

void AHorror_ProjectCharacter::BeginPlay()
{
	Super::BeginPlay();

	DefaultCameraZ = FirstPersonCameraComponent->GetRelativeLocation().Z;
	CrouchedCameraZ = DefaultCameraZ - 85.0f;
}

void AHorror_ProjectCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{	
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AHorror_ProjectCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AHorror_ProjectCharacter::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AHorror_ProjectCharacter::MoveInput);

		// Looking/Aiming
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AHorror_ProjectCharacter::LookInput);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AHorror_ProjectCharacter::LookInput);
		// Sprinting
	if (SprintAction)
		{
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &AHorror_ProjectCharacter::StartSprinting);
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &AHorror_ProjectCharacter::StopSprinting);
		}

	// Crouching
	if (CrouchAction)
	    {
		EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &AHorror_ProjectCharacter::ToggleCrouch);
	    }

	// Flashlight & Interaction
	if (InteractAction)
	{
		EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &AHorror_ProjectCharacter::Interact);
	}
	if (DropAction)
	{
		EnhancedInputComponent->BindAction(DropAction, ETriggerEvent::Started, this, &AHorror_ProjectCharacter::DropItem);
	}
	if (FlashlightAction)
	{
		EnhancedInputComponent->BindAction(FlashlightAction, ETriggerEvent::Started, this, &AHorror_ProjectCharacter::ToggleFlashlight);
	}
	}
	else
	{
		UE_LOG(LogHorror_Project, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}


void AHorror_ProjectCharacter::MoveInput(const FInputActionValue& Value)
{
	// get the Vector2D move axis
	FVector2D MovementVector = Value.Get<FVector2D>();

	// pass the axis values to the move input
	DoMove(MovementVector.X, MovementVector.Y);

}

void AHorror_ProjectCharacter::LookInput(const FInputActionValue& Value)
{
	// get the Vector2D look axis
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// pass the axis values to the aim input
	DoAim(LookAxisVector.X, LookAxisVector.Y);

}

void AHorror_ProjectCharacter::DoAim(float Yaw, float Pitch)
{
	if (GetController())
	{
		// pass the rotation inputs
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
		LastYawInput = Yaw;
	}
}

void AHorror_ProjectCharacter::DoMove(float Right, float Forward)
{
	if (GetController())
	{
		// pass the move inputs
		AddMovementInput(GetActorRightVector(), Right);
		AddMovementInput(GetActorForwardVector(), Forward);
	}
}

void AHorror_ProjectCharacter::DoJumpStart()
{
	// pass Jump to the character
	Jump();
}

void AHorror_ProjectCharacter::DoJumpEnd()
{
	// pass StopJumping to the character
	StopJumping();
}

void AHorror_ProjectCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Handle crouch camera movement
	float TargetZ = bIsCrouched ? CrouchedCameraZ : DefaultCameraZ;
	FVector CurrentLoc = FirstPersonCameraComponent->GetRelativeLocation();
	CurrentLoc.Z = FMath::FInterpTo(CurrentLoc.Z, TargetZ, DeltaTime, 10.0f);
	FirstPersonCameraComponent->SetRelativeLocation(CurrentLoc);

	// Handle stamina drain and regeneration
	if (bIsSprinting && GetVelocity().SizeSquared() > 0.0f)
	{
		CurrentStamina -= StaminaDrainRate * DeltaTime;
		if (CurrentStamina <= 0.0f)
		{
			CurrentStamina = 0.0f;
			bIsExhausted = true;
			StopSprinting();
		}
	}
	else if (CurrentStamina < MaxStamina)
	{
		CurrentStamina += StaminaRegenRate * DeltaTime;
		if (CurrentStamina >= MaxStamina)
		{
			CurrentStamina = MaxStamina;
		}
		if (bIsExhausted && CurrentStamina >= (MaxStamina * 0.3f))
		{
			bIsExhausted = false;
		}
	}
	// Camera sway hesaplama
	float TargetRoll = LastYawInput * MouseSwayMultiplier;
	TargetRoll = FMath::Clamp(TargetRoll, -3.0f, 3.0f);
	CurrentSwayRoll = FMath::FInterpTo(CurrentSwayRoll, TargetRoll, DeltaTime, SwayInterpSpeed);

	if (FirstPersonCameraComponent)
	{
		FRotator CurrentRot = FirstPersonCameraComponent->GetRelativeRotation();
		FirstPersonCameraComponent->SetRelativeRotation(FRotator(CurrentRot.Pitch, CurrentRot.Yaw, CurrentSwayRoll));
	}

	LastYawInput = 0.0f;

	// Camera shake uygulama
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		TSubclassOf<UCameraShakeBase> TargetShake = nullptr;

		if (GetCharacterMovement()->IsMovingOnGround())
		{
			if (GetVelocity().SizeSquared() > 2500.0f)
			{
				if (bIsCrouched)
				{
					TargetShake = CrouchWalkCameraShake;
				}
				else
				{
					TargetShake = bIsSprinting ? SprintCameraShake : WalkCameraShake;
				}
			}
			else
			{
				TargetShake = IdleCameraShake;
			}
		}

		if (TargetShake != CurrentCameraShake)
		{
			if (CurrentCameraShake)
			{
				PC->ClientStopCameraShake(CurrentCameraShake, false);
			}
			if (TargetShake)
			{
				PC->ClientStartCameraShake(TargetShake);
			}
			CurrentCameraShake = TargetShake;
		}
	}
}

void AHorror_ProjectCharacter::StartSprinting()
{
	if (bIsExhausted || CurrentStamina <= 0.0f || bIsCrouched) return;
	{
		bIsSprinting = true;
		GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
	}
}

void AHorror_ProjectCharacter::StopSprinting()
{
	bIsSprinting = false;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void AHorror_ProjectCharacter::Interact()
{
	FVector Start = FirstPersonCameraComponent->GetComponentLocation();
	FVector End = Start + (FirstPersonCameraComponent->GetForwardVector() * 220.0f);

	FHitResult HitResult;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	if (GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, Params))
	{
		// Fener kontrolu (220 birim mesafeye kadar alabilir)
		if (AFlashlight* HitFlashlight = Cast<AFlashlight>(HitResult.GetActor()))
		{
			if (EquippedFlashlight == nullptr)
			{
				EquippedFlashlight = HitFlashlight;
				EquippedFlashlight->PickUp(FlashlightSpringArm);
			}
		}
		// Kapi kontrolu (Sadece 170 birim ve daha yakindaysa acar)
		else if (ADoor* HitDoor = Cast<ADoor>(HitResult.GetActor()))
		{
			if (HitResult.Distance <= 170.0f)
			{
				HitDoor->ToggleDoor(GetActorLocation());
			}
		}

		else if (ASecurityMonitor* HitMonitor = Cast<ASecurityMonitor>(HitResult.GetActor()))
		{
			if (HitResult.Distance <= 170.0f)
			{
				HitMonitor->OpenMonitorUI();
			}
		}
	}
}

void AHorror_ProjectCharacter::DropItem()
{
	if (EquippedFlashlight)
	{
		EquippedFlashlight->Drop(FirstPersonCameraComponent->GetForwardVector());
		EquippedFlashlight = nullptr;
	}
}

void AHorror_ProjectCharacter::ToggleFlashlight()
{
	if (EquippedFlashlight)
	{
		EquippedFlashlight->ToggleFlashlight();
	}
}

void AHorror_ProjectCharacter::ToggleCrouch()
{
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		if (bIsSprinting) StopSprinting();
		Crouch();
	}
}