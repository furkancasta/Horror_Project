#include "SecurityCamera.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"

ASecurityCamera::ASecurityCamera()
{
	PrimaryActorTick.bCanEverTick = false;

	CameraMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CameraMesh"));
	RootComponent = CameraMesh;

	SceneCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("SceneCapture"));
	SceneCapture->SetupAttachment(CameraMesh);

	SceneCapture->bCaptureEveryFrame = false;
	SceneCapture->bCaptureOnMovement = false;
}

void ASecurityCamera::SetCameraActive(bool bActive, UTextureRenderTarget2D* TargetTexture)
{
	if (bActive && TargetTexture)
	{
		SceneCapture->TextureTarget = TargetTexture;
		SceneCapture->bCaptureEveryFrame = true;
	}
	else
	{
		SceneCapture->bCaptureEveryFrame = false;
		SceneCapture->TextureTarget = nullptr;
	}
}