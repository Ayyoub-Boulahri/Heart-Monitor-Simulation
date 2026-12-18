#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "../WebSocket/MonitorWSClient.h"
#include "MonitorWidget.generated.h"

// One sweeping waveform
struct FWaveTrace
{
    TArray<float> Screen;      // samples currently on screen
    int32 SweepPos = 0;        // where the next sample is drawn
    bool bScreenFull = false;  // true after the first complete sweep

    void Reset(int32 NumSamples);
    void Push(float Sample);
    float Latest(int32 SamplesAgo) const;  // 0 = newest
    int32 NumValid() const { return bScreenFull ? Screen.Num() : SweepPos; }
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHeartbeat);

UCLASS()
class HEARTMONITORUE_API UMonitorWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
    virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
    const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
    int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

    UPROPERTY(BlueprintReadOnly)
    UMonitorWSClient* WSClient;

    UPROPERTY(BlueprintAssignable)
    FOnHeartbeat OnHeartbeat;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Monitor")
    FString ServerURL = TEXT("ws://localhost:8765");

    // Old text blocks. The whole screen is now drawn in NativePaint, so these are hidden.
    UPROPERTY(meta = (BindWidgetOptional)) class UTextBlock* HRText;
    UPROPERTY(meta = (BindWidgetOptional)) class UTextBlock* SpO2Text;
    UPROPERTY(meta = (BindWidgetOptional)) class UTextBlock* BPText;
    UPROPERTY(meta = (BindWidgetOptional)) class UTextBlock* RRText;
    UPROPERTY(meta = (BindWidgetOptional)) class UTextBlock* TempText;

private:
    static constexpr int32 SampleRate = 125;  // samples per second

    // Samples received from the server, waiting to be shown
    TArray<float> ECGQueue;
    TArray<float> PPGQueue;
    TArray<float> ETCO2Queue;

    FWaveTrace ECG;
    FWaveTrace PPG;
    FWaveTrace ETCO2;

    FVitalsData Vitals;
    bool bHasVitals = false;
    bool bPlaying = false;
    float SampleClock = 0.f;
    float LastECG = 0.f;
    int32 SamplesSinceBeat = 0;

    UFUNCTION()
    void OnVitals(const FVitalsData& V);
};
