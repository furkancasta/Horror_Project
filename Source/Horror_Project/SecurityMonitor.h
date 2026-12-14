#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SecurityCamera.h"
#include "SecurityMonitor.generated.h"

class UTextureRenderTarget2D;

UCLASS()
class HORROR_PROJECT_API ASecurityMonitor : public AActor
{
	GENERATED_BODY()

public:
	ASecurityMonitor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* MonitorMesh;

	// Haritadaki 5 kamerayı bu diziye ekleyeceğiz
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Security")
	TArray<ASecurityCamera*> Cameras;

	// Görüntünün aktarılacağı tek Render Target
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Security")
	UTextureRenderTarget2D* SharedRenderTarget;

	// UI butonlarından çağıracağımız kamera değiştirme fonksiyonu
	UFUNCTION(BlueprintCallable, Category = "Security")
	void SwitchCamera(int32 CameraIndex);

	// Monitörü tamamen kapatmak için
	UFUNCTION(BlueprintCallable, Category = "Security")
	void TurnOffMonitor();

	UFUNCTION(BlueprintImplementableEvent, Category = "Security")
	void OpenMonitorUI();

private:
	int32 CurrentCameraIndex = -1;
};
