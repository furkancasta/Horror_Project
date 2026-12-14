#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SecurityCamera.generated.h"

class USceneCaptureComponent2D;
class UTextureRenderTarget2D;

UCLASS()
class HORROR_PROJECT_API ASecurityCamera : public AActor
{
	GENERATED_BODY()

public:
	ASecurityCamera();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* CameraMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneCaptureComponent2D* SceneCapture;

	void SetCameraActive(bool bActive, UTextureRenderTarget2D* TargetTexture = nullptr);
};