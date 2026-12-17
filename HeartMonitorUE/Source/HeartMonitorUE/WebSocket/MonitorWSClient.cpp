#include "MonitorWSClient.h"
#include "WebSocketsModule.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

void UMonitorWSClient::Connect(const FString& URL)
{
    FModuleManager::Get().LoadModuleChecked<FWebSocketsModule>("WebSockets");

    WebSocket = FWebSocketsModule::Get().CreateWebSocket(URL, TEXT("ws"));

    WebSocket->OnConnected().AddWeakLambda(this, [this]() { OnConnected(); });
    WebSocket->OnConnectionError().AddWeakLambda(this, [this](const FString& Err) { OnConnectionError(Err); });
    WebSocket->OnClosed().AddWeakLambda(this, [this](int32 Code, const FString& Reason, bool Clean) { OnClosed(Code, Reason, Clean); });
    WebSocket->OnMessage().AddWeakLambda(this, [this](const FString& Msg) { OnMessage(Msg); });

    WebSocket->Connect();
}

void UMonitorWSClient::Disconnect()
{
    if (WebSocket.IsValid() && WebSocket->IsConnected())
    {
        WebSocket->Close();
    }
}

void UMonitorWSClient::OnConnected()
{
    UE_LOG(LogTemp, Log, TEXT("WebSocket connected"));
}

void UMonitorWSClient::OnConnectionError(const FString& Error)
{
    UE_LOG(LogTemp, Error, TEXT("WebSocket error: %s"), *Error);
}

void UMonitorWSClient::OnClosed(int32 StatusCode, const FString& Reason, bool bWasClean)
{
    UE_LOG(LogTemp, Log, TEXT("WebSocket closed: %s"), *Reason);
}

void UMonitorWSClient::OnMessage(const FString& Message)
{
    TSharedPtr<FJsonObject> Json;
    TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Message);

    if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid()) return;

    // Parse waveform arrays
    auto ParseArray = [&](const FString& Key, TArray<float>& Buffer)
    {
        const TArray<TSharedPtr<FJsonValue>>* Arr;
        if (Json->TryGetArrayField(Key, Arr))
        {
            Buffer.Empty();
            for (auto& Val : *Arr)
            {
                Buffer.Add(Val->AsNumber());
            }
        }
    };

    ParseArray(TEXT("ecg"), ECGBuffer);
    ParseArray(TEXT("ppg"), PPGBuffer);
    ParseArray(TEXT("abp"), ABPBuffer);
    ParseArray(TEXT("resp"), RespBuffer);
    ParseArray(TEXT("etco2"), ETCO2Buffer);

    // Parse vitals
    const TSharedPtr<FJsonObject>* VitalsObj;
    if (Json->TryGetObjectField(TEXT("vitals"), VitalsObj))
    {
        FVitalsData V;
        V.HR = (*VitalsObj)->GetIntegerField(TEXT("hr"));
        V.SpO2 = (*VitalsObj)->GetIntegerField(TEXT("spo2"));
        V.BPSys = (*VitalsObj)->GetIntegerField(TEXT("bp_sys"));
        V.BPDia = (*VitalsObj)->GetIntegerField(TEXT("bp_dia"));
        V.BPMean = (*VitalsObj)->GetIntegerField(TEXT("bp_mean"));
        V.RR = (*VitalsObj)->GetIntegerField(TEXT("rr"));
        V.Temp = (*VitalsObj)->GetNumberField(TEXT("temp"));

        OnVitalsReceived.Broadcast(V);
    }
}