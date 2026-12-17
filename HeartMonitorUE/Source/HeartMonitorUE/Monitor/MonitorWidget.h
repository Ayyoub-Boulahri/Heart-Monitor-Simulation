#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "../WebSocket/MonitorWSClient.h"
#include "MonitorWidget.generated.h"

UCLASS()
class HEARTMONITORUE_API UMonitorWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

    UPROPERTY(BlueprintReadOnly)
    UMonitorWSClient* WSClient;

    // Vitals display
    UPROPERTY(meta = (BindWidget)) class UTextBlock* HRText;
    UPROPERTY(meta = (BindWidget)) class UTextBlock* SpO2Text;
    UPROPERTY(meta = (BindWidget)) class UTextBlock* BPText;
    UPROPERTY(meta = (BindWidget)) class UTextBlock* RRText;
    UPROPERTY(meta = (BindWidget)) class UTextBlock* TempText;

    // Waveform buffers for drawing
    TArray<float> ECGHistory;
    TArray<float> PPGHistory;
    TArray<float> ETCO2History;

    int32 MaxPoints = 500;

private:
    UFUNCTION()
    void OnVitals(const FVitalsData& V);
};
