#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "../WebSocket/MonitorWSClient.h"
#include "MonitorTestActor.generated.h"

UCLASS()
class HEARTMONITORUE_API AMonitorTestActor : public AActor
{
    GENERATED_BODY()

public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UPROPERTY()
    UMonitorWSClient* WSClient;

    UFUNCTION()
    void OnVitals(const FVitalsData& V);
};