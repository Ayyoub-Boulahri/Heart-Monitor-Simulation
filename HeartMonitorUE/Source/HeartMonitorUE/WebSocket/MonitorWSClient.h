#pragma once

#include "CoreMinimal.h"
#include "IWebSocket.h"
#include "MonitorWSClient.generated.h"

USTRUCT(BlueprintType)
struct FVitalsData
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) int32 HR = 0;
    UPROPERTY(BlueprintReadOnly) int32 SpO2 = 0;
    UPROPERTY(BlueprintReadOnly) int32 BPSys = 0;
    UPROPERTY(BlueprintReadOnly) int32 BPDia = 0;
    UPROPERTY(BlueprintReadOnly) int32 BPMean = 0;
    UPROPERTY(BlueprintReadOnly) int32 RR = 0;
    UPROPERTY(BlueprintReadOnly) float Temp = 0.f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnVitalsReceived, const FVitalsData&, Vitals);

UCLASS(BlueprintType, Blueprintable)
class HEARTMONITORUE_API UMonitorWSClient : public UObject
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable) void Connect(const FString& URL);
    UFUNCTION(BlueprintCallable) void Disconnect();

    UPROPERTY(BlueprintAssignable) FOnVitalsReceived OnVitalsReceived;

    // Waveform buffers — latest second of data
    TArray<float> ECGBuffer;
    TArray<float> PPGBuffer;
    TArray<float> ABPBuffer;
    TArray<float> RespBuffer;
    TArray<float> ETCO2Buffer;

private:
    TSharedPtr<IWebSocket> WebSocket;
    void OnMessage(const FString& Message);
    void OnConnected();
    void OnConnectionError(const FString& Error);
    void OnClosed(int32 StatusCode, const FString& Reason, bool bWasClean);
};