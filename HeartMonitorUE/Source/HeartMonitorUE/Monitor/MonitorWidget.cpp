#include "MonitorWidget.h"
#include "Components/TextBlock.h"

void UMonitorWidget::NativeConstruct()
{
    Super::NativeConstruct();

    WSClient = NewObject<UMonitorWSClient>(this);
    WSClient->OnVitalsReceived.AddDynamic(this, &UMonitorWidget::OnVitals);
    WSClient->Connect(TEXT("ws://localhost:8765"));
}

void UMonitorWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);
}

void UMonitorWidget::OnVitals(const FVitalsData& V)
{
    // Append new samples to history

    ECGHistory.Append(WSClient->ECGBuffer);
    PPGHistory.Append(WSClient->PPGBuffer);
    ETCO2History.Append(WSClient->ETCO2Buffer);

    // Trim to max points
    if (ECGHistory.Num() > MaxPoints)
        ECGHistory.RemoveAt(0, ECGHistory.Num() - MaxPoints);
    if (PPGHistory.Num() > MaxPoints)
        PPGHistory.RemoveAt(0, PPGHistory.Num() - MaxPoints);
    if (ETCO2History.Num() > MaxPoints)
        ETCO2History.RemoveAt(0, ETCO2History.Num() - MaxPoints);

    if (HRText) HRText->SetText(FText::FromString(FString::Printf(TEXT("%d"), V.HR)));
    if (SpO2Text) SpO2Text->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), V.SpO2)));
    if (BPText) BPText->SetText(FText::FromString(FString::Printf(TEXT("%d/%d (%d)"), V.BPSys, V.BPDia, V.BPMean)));
    if (RRText) RRText->SetText(FText::FromString(FString::Printf(TEXT("%d"), V.RR)));
    if (TempText) TempText->SetText(FText::FromString(FString::Printf(TEXT("%.1f°C"), V.Temp)));
}

void UMonitorWidget::NativeDestruct()
{
    if (WSClient)
    {
        WSClient->OnVitalsReceived.RemoveDynamic(this, &UMonitorWidget::OnVitals);
        WSClient->Disconnect();
        WSClient = nullptr;
    }
    Super::NativeDestruct();
}