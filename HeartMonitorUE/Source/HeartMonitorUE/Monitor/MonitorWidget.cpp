#include "MonitorWidget.h"
#include "Components/TextBlock.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

// ---------------------------------------------------------------------------
// Waveform buffer
// ---------------------------------------------------------------------------

void FWaveTrace::Reset(int32 NumSamples)
{
    Screen.Init(0.f, NumSamples);
    SweepPos = 0;
    bScreenFull = false;
}

void FWaveTrace::Push(float Sample)
{
    Screen[SweepPos] = Sample;
    if (++SweepPos >= Screen.Num())
    {
        SweepPos = 0;
        bScreenFull = true;
    }
}

float FWaveTrace::Latest(int32 SamplesAgo) const
{
    const int32 Num = Screen.Num();
    return Screen[(SweepPos - 1 - SamplesAgo + Num * 2) % Num];
}

// ---------------------------------------------------------------------------
// Drawing helpers. Everything is placed on a 1600 x 1200 design canvas,
// which is scaled to fit whatever size the widget has.
// ---------------------------------------------------------------------------

namespace
{
    constexpr float DesignW = 1600.f;
    constexpr float DesignH = 1200.f;

    const FLinearColor Green(FColor(62, 214, 128));
    const FLinearColor LightGreen(FColor(150, 222, 110));
    const FLinearColor Yellow(FColor(226, 208, 58));
    const FLinearColor Pink(FColor(226, 72, 140));
    const FLinearColor Cyan(FColor(38, 190, 222));
    const FLinearColor White(FColor(226, 228, 230));
    const FLinearColor Grey(FColor(135, 140, 145));
    const FLinearColor DarkGrey(FColor(72, 74, 78));
    const FLinearColor ScreenBlack(FColor(7, 8, 10));

    enum class EAlign { Left, Center, Right };

    struct FMonitorPainter
    {
        FSlateWindowElementList& Out;
        const FGeometry& Geo;
        int32 Layer;
        float Scale = 1.f;
        FVector2f Origin = FVector2f::ZeroVector;

        FMonitorPainter(FSlateWindowElementList& InOut, const FGeometry& InGeo, int32 InLayer)
            : Out(InOut), Geo(InGeo), Layer(InLayer)
        {
            const FVector2f Size(Geo.GetLocalSize());
            Scale = FMath::Min(Size.X / DesignW, Size.Y / DesignH);
            Origin = (Size - FVector2f(DesignW, DesignH) * Scale) * 0.5f;
        }

        FPaintGeometry At(float X, float Y, float W, float H) const
        {
            return Geo.ToPaintGeometry(FVector2f(W, H),
                FSlateLayoutTransform(Scale, Origin + FVector2f(X, Y) * Scale));
        }

        void Box(float X, float Y, float W, float H, const FLinearColor& Color) const
        {
            FSlateDrawElement::MakeBox(Out, Layer, At(X, Y, W, H),
                FCoreStyle::Get().GetBrush("WhiteBrush"), ESlateDrawEffect::None, Color);
        }

        void Lines(const TArray<FVector2f>& Points, const FLinearColor& Color, float Thickness, bool bGlow = false) const
        {
            if (Points.Num() < 2) return;
            const FPaintGeometry PG = At(0.f, 0.f, DesignW, DesignH);
            if (bGlow)
            {
                FSlateDrawElement::MakeLines(Out, Layer, PG, Points, ESlateDrawEffect::None,
                    Color.CopyWithNewOpacity(0.07f), true, Thickness * 5.f * Scale);
                FSlateDrawElement::MakeLines(Out, Layer, PG, Points, ESlateDrawEffect::None,
                    Color.CopyWithNewOpacity(0.16f), true, Thickness * 2.6f * Scale);
            }
            FSlateDrawElement::MakeLines(Out, Layer + 1, PG, Points, ESlateDrawEffect::None,
                Color, true, FMath::Max(1.f, Thickness * Scale));
        }

        void Line(float X1, float Y1, float X2, float Y2, const FLinearColor& Color, float Thickness = 2.5f) const
        {
            Lines({ FVector2f(X1, Y1), FVector2f(X2, Y2) }, Color, Thickness);
        }

        void Dashed(float X1, float X2, float Y, const FLinearColor& Color) const
        {
            for (float X = X1; X < X2; X += 14.f)
            {
                Box(X, Y, FMath::Min(8.f, X2 - X), 2.5f, Color);
            }
        }

        void Frame(float X, float Y, float W, float H, float Radius, const FLinearColor& Color, float Thickness = 2.5f) const
        {
            TArray<FVector2f> Points;
            const FVector2f Centers[4] = {
                { X + W - Radius, Y + Radius }, { X + W - Radius, Y + H - Radius },
                { X + Radius, Y + H - Radius }, { X + Radius, Y + Radius } };
            for (int32 Corner = 0; Corner < 4; ++Corner)
            {
                for (int32 Step = 0; Step <= 4; ++Step)
                {
                    const float Angle = (-0.5f + 0.5f * Corner + 0.125f * Step) * UE_PI;
                    Points.Add(Centers[Corner] + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
                }
            }
            Points.Add(FVector2f(Points[0]));
            Points.Add(FVector2f(Points[1]));  // overlap a little so the corner closes cleanly
            Lines(Points, Color, Thickness);
        }

        // Draws text centered vertically on Y. Returns its width.
        float Text(const FString& String, float X, float Y, int32 FontSize, const FLinearColor& Color,
            EAlign Align = EAlign::Left, bool bGlow = false, const ANSICHAR* Weight = "Regular") const
        {
            FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(Weight, FontSize);
            const FVector2f Size(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(String, Font));
            if (Align == EAlign::Center) X -= Size.X * 0.5f;
            if (Align == EAlign::Right) X -= Size.X;
            const FPaintGeometry PG = At(X, Y - Size.Y * 0.5f, Size.X, Size.Y);

            if (bGlow)
            {
                for (const int32 Outline : { 9, 5 })
                {
                    FSlateFontInfo GlowFont = Font;
                    GlowFont.OutlineSettings = FFontOutlineSettings(Outline, Color.CopyWithNewOpacity(0.07f));
                    // The outline pushes the text down-right by its own size, so shift it back
                    const FPaintGeometry GlowPG = At(X - Outline, Y - Size.Y * 0.5f - Outline, Size.X, Size.Y);
                    FSlateDrawElement::MakeText(Out, Layer, GlowPG, String, GlowFont, ESlateDrawEffect::None,
                        Color.CopyWithNewOpacity(0.07f));
                }
            }
            FSlateDrawElement::MakeText(Out, Layer + 1, PG, String, Font, ESlateDrawEffect::None, Color);
            return Size.X;
        }

        // Sweeping waveform with an erased gap ahead of the newest sample
        void Sweep(const FWaveTrace& Trace, float X, float Y, float W, float H, float Min, float Max,
            const FLinearColor& Color, float Thickness) const
        {
            const int32 Num = Trace.Screen.Num();
            if (Num < 2) return;
            const int32 Step = FMath::Max(1, Num / 375);  // average neighbours on long traces

            auto Range = [&](int32 Start, int32 End)
            {
                TArray<FVector2f> Points;
                for (int32 i = Start; i < End; i += Step)
                {
                    const int32 Last = FMath::Min(i + Step, End);
                    float Sum = 0.f;
                    for (int32 j = i; j < Last; ++j) Sum += Trace.Screen[j];
                    const float Value = FMath::Clamp((Sum / (Last - i) - Min) / (Max - Min), 0.f, 1.f);
                    Points.Add(FVector2f(X + W * i / (Num - 1), Y + H * (1.f - Value)));
                }
                Lines(Points, Color, Thickness, true);
            };

            Range(0, Trace.SweepPos);
            if (Trace.bScreenFull) Range(Trace.SweepPos + Num / 25, Num);
        }

        // Small waveform that scrolls, newest sample on the right
        void Scroll(const FWaveTrace& Trace, int32 Count, float X, float Y, float W, float H, float Min, float Max,
            const FLinearColor& Color, float Thickness) const
        {
            const int32 Valid = FMath::Min(Count, Trace.NumValid());
            TArray<FVector2f> Points;
            for (int32 Ago = Valid - 1; Ago >= 0; --Ago)
            {
                const float Value = FMath::Clamp((Trace.Latest(Ago) - Min) / (Max - Min), 0.f, 1.f);
                Points.Add(FVector2f(X + W * (1.f - float(Ago) / (Count - 1)), Y + H * (1.f - Value)));
            }
            Lines(Points, Color, Thickness, true);
        }

        void Heart(float CX, float CY, float Size, const FLinearColor& Color) const
        {
            // Filled with horizontal strips
            for (float Row = -1.f; Row <= 1.f; Row += 0.08f)
            {
                float Inner = 0.f, Outer = 0.f;
                if (Row < -0.25f)
                {
                    const float D = FMath::Sqrt(FMath::Max(0.f, 0.25f - FMath::Square(Row + 0.4f) * 0.7f));
                    Inner = FMath::Max(0.f, 0.48f - D);
                    Outer = 0.48f + D;
                }
                else
                {
                    Outer = 0.98f * (1.f - (Row + 0.25f) / 1.25f);
                }
                const float H = Size * 0.09f;
                Box(CX - Outer * Size, CY + Row * Size, (Outer - Inner) * Size, H, Color);
                Box(CX + Inner * Size, CY + Row * Size, (Outer - Inner) * Size, H, Color);
            }
        }
    };
}

// ---------------------------------------------------------------------------
// Widget
// ---------------------------------------------------------------------------

void UMonitorWidget::NativeConstruct()
{
    Super::NativeConstruct();

    for (UTextBlock* OldText : { HRText, SpO2Text, BPText, RRText, TempText })
    {
        if (OldText) OldText->SetVisibility(ESlateVisibility::Collapsed);
    }

    ECGQueue.Empty();
    PPGQueue.Empty();
    ETCO2Queue.Empty();
    ECG.Reset(SampleRate * 4);     // 4 seconds across
    PPG.Reset(SampleRate * 4);
    ETCO2.Reset(SampleRate * 12);  // breathing is slow, so show 12 seconds
    bHasVitals = false;
    bPlaying = false;
    SampleClock = 0.f;

    WSClient = NewObject<UMonitorWSClient>(this);
    WSClient->OnVitalsReceived.AddDynamic(this, &UMonitorWidget::OnVitals);
    WSClient->Connect(TEXT("ws://localhost:8765"));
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

void UMonitorWidget::OnVitals(const FVitalsData& V)
{
    if (!WSClient) return;

    ECGQueue.Append(WSClient->ECGBuffer);
    PPGQueue.Append(WSClient->PPGBuffer);
    ETCO2Queue.Append(WSClient->ETCO2Buffer);

    Vitals = V;
    bHasVitals = true;
}

void UMonitorWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    const int32 Available = FMath::Min3(ECGQueue.Num(), PPGQueue.Num(), ETCO2Queue.Num());

    // Wait for 2 seconds of data before starting, so playback stays smooth
    if (!bPlaying)
    {
        if (Available < SampleRate * 2) return;
        bPlaying = true;
    }

    // Slightly adjust the speed to stay in step with the server
    float Speed = 1.f;
    if (Available < SampleRate) Speed = 0.97f;
    else if (Available > SampleRate * 3) Speed = 1.05f;

    SampleClock += InDeltaTime * SampleRate * Speed;
    const int32 Wanted = FMath::FloorToInt32(SampleClock);
    SampleClock -= Wanted;

    const int32 Count = FMath::Min(Wanted, Available);
    for (int32 i = 0; i < Count; ++i)
    {
        const float Sample = ECGQueue[i];
        ECG.Push(Sample);

        // Beep when the ECG rises through 0.6, at most once every 0.2 s
        ++SamplesSinceBeat;
        if (LastECG < 0.6f && Sample >= 0.6f && SamplesSinceBeat > 25)
        {
            SamplesSinceBeat = 0;
            OnHeartbeat.Broadcast();
        }
        LastECG = Sample;
        
        PPG.Push(PPGQueue[i]);
        ETCO2.Push(ETCO2Queue[i]);
    }
    ECGQueue.RemoveAt(0, Count);
    PPGQueue.RemoveAt(0, Count);
    ETCO2Queue.RemoveAt(0, Count);

    if (Wanted > Available) bPlaying = false;  // ran out of data: buffer again
}

int32 UMonitorWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
    const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
    int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
    LayerId = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements,
        LayerId, InWidgetStyle, bParentEnabled) + 1;

    FMonitorPainter P(OutDrawElements, AllottedGeometry, LayerId);
    auto Number = [this](int32 Value) { return bHasVitals ? FString::FromInt(Value) : FString(TEXT("--")); };

    P.Box(0.f, 0.f, DesignW, DesignH, ScreenBlack);
    P.Layer += 1;

    // --- Header -----------------------------------------------------------
    P.Lines({ {34, 44}, {42, 44}, {47, 26}, {54, 56}, {59, 40}, {68, 40} }, White, 2.5f);
    P.Text(TEXT("ECG MONITORING"), 82, 40, 20, White);
    P.Text(TEXT("MOVED: YES"), 800, 40, 20, White);
    P.Box(985, 29, 22, 22, White);
    P.Text(TEXT("INTUBATED"), 1018, 40, 20, White);
    P.Box(1208, 29, 22, 22, White);
    const float RespondedW = P.Text(TEXT("RESPONDED: "), 1241, 40, 20, White);
    P.Text(TEXT("YES"), 1241 + RespondedW, 40, 20, Green);
    for (int32 Bar = 0; Bar < 5; ++Bar)
    {
        const float H = 6.f + Bar * 5.f;
        P.Box(1520 + Bar * 10, 53 - H, 7, H, White);
    }
    P.Line(25, 75, 1575, 75, Grey);

    // --- ECG and SpO2 waveforms -------------------------------------------
    P.Sweep(ECG, 30, 95, 995, 225, -0.5f, 1.6f, Green, 4.f);
    P.Dashed(25, 1030, 335, Grey);
    P.Sweep(PPG, 30, 365, 995, 180, 0.f, 4.f, Yellow, 4.f);

    // --- Heart rate box, small ECG and buttons ----------------------------
    P.Frame(1050, 98, 312, 212, 4, Grey);
    P.Text(TEXT("HR"), 1066, 134, 30, LightGreen, EAlign::Left, false, "Bold");
    P.Text(TEXT("bpm"), 1066, 176, 19, White);
    P.Text(Number(Vitals.HR), 1350, 208, Vitals.HR >= 100 ? 88 : 108, LightGreen, EAlign::Right, true);

    P.Frame(1050, 375, 312, 165, 4, Grey);
    P.Scroll(ECG, 190, 1062, 392, 288, 132, -0.5f, 1.6f, Green, 2.5f);

    P.Line(1386, 95, 1386, 555, Grey);
    const TCHAR* Buttons[4] = { TEXT("ALARM"), TEXT("FREEZE"), TEXT("RECORD"), TEXT("NIBP") };
    for (int32 i = 0; i < 4; ++i)
    {
        const float Y = 98.f + i * 98.f;
        P.Frame(1408, Y, 164, 76, 12, Grey);
        P.Text(Buttons[i], 1490, Y + 38, 20, White, EAlign::Center);
    }

    P.Line(25, 576, 1575, 576, Grey);
    P.Line(25, 586, 1575, 586, Grey);

    // --- NIBP ---------------------------------------------------------------
    P.Text(TEXT("NIBP"), 34, 630, 28, Pink, EAlign::Left, false, "Bold");
    P.Text(TEXT("mmHg"), 34, 676, 19, White);
    P.Text(TEXT("AUTO"), 34, 716, 19, White);
    P.Heart(52, 792, 20, Pink);
    float X = 150.f;
    X += P.Text(Number(Vitals.BPSys), X, 666, 68, Pink, EAlign::Left, true);
    X += P.Text(TEXT("/"), X, 666, 68, White);
    P.Text(Number(Vitals.BPDia), X, 666, 68, Pink, EAlign::Left, true);
    P.Text(TEXT("/") + Number(Vitals.BPMean), 300, 780, 54, White, EAlign::Center, true);
    P.Line(530, 604, 530, 832, Grey);

    // --- SpO2 ---------------------------------------------------------------
    const float SpW = P.Text(TEXT("SpO"), 556, 630, 28, Cyan, EAlign::Left, false, "Bold");
    P.Text(TEXT("2"), 558 + SpW, 644, 16, Cyan, EAlign::Left, false, "Bold");
    P.Text(TEXT("%"), 556, 676, 19, White);
    P.Text(Number(Vitals.SpO2), 830, 715, 108, Cyan, EAlign::Center, true);
    P.Line(1036, 604, 1036, 832, Grey);

    // --- Respiration ----------------------------------------------------------
    P.Text(TEXT("RESP"), 1062, 630, 28, Yellow, EAlign::Left, false, "Bold");
    P.Text(TEXT("/min"), 1062, 676, 19, White);
    P.Text(Number(Vitals.RR), 1290, 690, 84, Yellow, EAlign::Center, true);
    P.Dashed(1062, 1572, 800, Grey);

    P.Line(25, 848, 1575, 848, Grey);

    // --- ETCO2: highest value of the last 5 seconds (about one breath) --------
    float EndTidal = 0.f;
    const int32 Recent = FMath::Min(SampleRate * 5, ETCO2.NumValid());
    for (int32 i = 0; i < Recent; ++i) EndTidal = FMath::Max(EndTidal, ETCO2.Latest(i));

    const float EtW = P.Text(TEXT("ETCO"), 34, 892, 28, White, EAlign::Left, false, "Bold");
    P.Text(TEXT("2"), 36 + EtW, 906, 16, White, EAlign::Left, false, "Bold");
    P.Text(Recent > 0 ? FString::FromInt(FMath::RoundToInt32(EndTidal)) : FString(TEXT("--")),
        290, 940, 78, White, EAlign::Center, true);
    P.Text(TEXT("mmHg"), 382, 950, 22, White);
    P.Line(530, 862, 530, 1006, Grey);

    for (int32 i = 0; i < 3; ++i) P.Box(632 + i * 100, 930, 66, 12, White);
    P.Line(950, 862, 950, 1006, Grey);

    P.Dashed(985, 1572, 872, Grey);
    P.Sweep(ETCO2, 985, 884, 585, 104, 0.f, 44.f, White, 3.f);
    P.Dashed(985, 1572, 998, Grey);

    P.Line(25, 1018, 1575, 1018, Grey);
    P.Line(25, 1028, 1575, 1028, Grey);

    // --- Footer -------------------------------------------------------------
    const float VentW = P.Text(TEXT("VENTILATOR: "), 34, 1062, 19, White);
    P.Text(TEXT("ON"), 34 + VentW, 1062, 19, Green);
    P.Text(TEXT("ALERT: LUCID & RESPONSIVE"), 1110, 1062, 19, White, EAlign::Right);
    P.Line(1134, 1040, 1134, 1084, Grey);
    const FString Temp = bHasVitals ? FString::Printf(TEXT("%.1f"), Vitals.Temp) : FString(TEXT("--"));
    P.Text(FString::Printf(TEXT("TEMP %s \u00B0C"), *Temp), 1250, 1062, 19, White, EAlign::Center);
    P.Line(1366, 1040, 1366, 1084, Grey);
    P.Text(TEXT("PAIN: 4 / 10"), 1470, 1062, 19, White, EAlign::Center);

    // --- Bottom buttons -------------------------------------------------------
    for (int32 i = 0; i < 12; ++i)
    {
        const float BX = 25.f + i * 129.6f;
        const FLinearColor Color = i < 2 ? Yellow : (i >= 10 ? Cyan : DarkGrey);
        P.Box(BX, 1104, 121, 74, Color);

        // Simple icon: a patient with a small mark that changes per button
        FMonitorPainter Icon(OutDrawElements, AllottedGeometry, P.Layer + 2);
        const float CX = BX + 60.f;
        if (i == 2 || i == 9)
        {
            Icon.Lines({ {CX - 7, 1130}, {CX + 7, 1141}, {CX - 7, 1152} }, White, 4.f);
            continue;
        }
        Icon.Box(CX - 17, 1150, 34, 12, White);
        Icon.Box(CX - 6, 1136, 12, 11, White);
        switch (i % 4)
        {
        case 0: Icon.Lines({ {CX - 16, 1127}, {CX - 5, 1127}, {CX, 1116}, {CX + 5, 1130}, {CX + 16, 1127} }, White, 2.5f); break;
        case 1: Icon.Line(CX, 1114, CX, 1130, White, 3.f); Icon.Line(CX - 8, 1122, CX + 8, 1122, White, 3.f); break;
        case 2: Icon.Frame(CX - 8, 1114, 16, 16, 7, White, 2.5f); break;
        default: Icon.Line(CX - 16, 1122, CX + 16, 1122, White, 3.f); break;
        }
    }

    return P.Layer + 6;
}
