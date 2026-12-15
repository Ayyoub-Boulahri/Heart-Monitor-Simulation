#include "MonitorTestActor.h"
#include "Engine/Engine.h"

void AMonitorTestActor::BeginPlay()
{
    Super::BeginPlay();

    WSClient = NewObject<UMonitorWSClient>(this);
    WSClient->OnVitalsReceived.AddDynamic(this, &AMonitorTestActor::OnVitals);
    WSClient->Connect(TEXT("ws://localhost:8765"));
}

void AMonitorTestActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (WSClient) WSClient->Disconnect();
    Super::EndPlay(EndPlayReason);
}

void AMonitorTestActor::OnVitals(const FVitalsData& V)
{
    FString Msg = FString::Printf(
        TEXT("HR:%d SpO2:%d BP:%d/%d RR:%d ECG samples:%d"),
        V.HR, V.SpO2, V.BPSys, V.BPDia, V.RR, WSClient->ECGBuffer.Num()
    );

    GEngine->AddOnScreenDebugMessage(-1, 1.f, FColor::Green, Msg);
    UE_LOG(LogTemp, Log, TEXT("%s"), *Msg);
}