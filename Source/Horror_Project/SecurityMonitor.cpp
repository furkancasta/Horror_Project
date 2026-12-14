#include "SecurityMonitor.h"
#include "SecurityCamera.h"
#include "Engine/TextureRenderTarget2D.h"

ASecurityMonitor::ASecurityMonitor()
{
	PrimaryActorTick.bCanEverTick = false;

	MonitorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MonitorMesh"));
	RootComponent = MonitorMesh;
}

void ASecurityMonitor::SwitchCamera(int32 CameraIndex)
{
	if (!Cameras.IsValidIndex(CameraIndex) || !SharedRenderTarget) return;

	if (Cameras.IsValidIndex(CurrentCameraIndex) && Cameras[CurrentCameraIndex])
	{
		Cameras[CurrentCameraIndex]->SetCameraActive(false);
	}

	CurrentCameraIndex = CameraIndex;
	if (Cameras[CurrentCameraIndex])
	{
		Cameras[CurrentCameraIndex]->SetCameraActive(true, SharedRenderTarget);
	}
}

void ASecurityMonitor::TurnOffMonitor()
{
	if (Cameras.IsValidIndex(CurrentCameraIndex) && Cameras[CurrentCameraIndex])
	{
		Cameras[CurrentCameraIndex]->SetCameraActive(false);
	}
	CurrentCameraIndex = -1;
}