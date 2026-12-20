#include "RollingBannerWidget.h"

#include "Engine/Texture2D.h"
#include "RollingBannerTransition.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"

class SRollingBanner : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SRollingBanner) {}
    SLATE_END_ARGS()

    void Construct(const FArguments&, URollingBannerWidget* InOwner)
    {
        Owner = InOwner;
        SetCanTick(true);
        SetClipping(EWidgetClipping::ClipToBoundsAlways);
        ChildSlot
        [
            SNew(SOverlay)
            .Clipping(EWidgetClipping::ClipToBoundsAlways)
            + SOverlay::Slot()
            [ SAssignNew(BottomImage, SImage).Image(&InOwner->BottomBrush) ]
            + SOverlay::Slot()
            [ SAssignNew(TopImage, SImage).Image(&InOwner->TopBrush) ]
        ];
        BottomImage->SetRenderTransformPivot(FVector2D(0.5, 0.5));
        TopImage->SetRenderTransformPivot(FVector2D(0.5, 0.5));
        ApplyVisuals();
    }

    virtual void Tick(const FGeometry& AllottedGeometry, double CurrentTime, float DeltaTime) override
    {
        SCompoundWidget::Tick(AllottedGeometry, CurrentTime, DeltaTime);
        const FVector2D NewSize = AllottedGeometry.GetLocalSize();
        const bool bResized = !NewSize.Equals(AllottedSize);
        AllottedSize = NewSize;
        if (URollingBannerWidget* Widget = Owner.Get(); Widget && !Widget->IsDesignTime())
        {
            Widget->TickPlayback(DeltaTime);
        }
        if (bResized)
        {
            ApplyVisuals();
        }
    }

    void ApplyVisuals()
    {
        if (URollingBannerWidget* Widget = Owner.Get())
        {
            BottomImage->SetImage(&Widget->BottomBrush);
            TopImage->SetImage(&Widget->TopBrush);
            FRollingBannerTransitionVisual Visual;
            Visual.Outgoing.Opacity = Widget->CurrentIndex == INDEX_NONE ? 0.0f : 1.0f;
            Visual.Incoming.Opacity = 0.0f;
            if (Widget->bTransitioning)
            {
                const float Progress = Widget->bCurrentIsTop ? 1.0f - Widget->TopOpacity : Widget->TopOpacity;
                Visual = EvaluateBannerTransition(Widget->ActiveTransitionEffect, Progress);
            }
            ApplyLayer(BottomImage, Widget->bCurrentIsTop ? Visual.Incoming : Visual.Outgoing);
            ApplyLayer(TopImage, Widget->bCurrentIsTop ? Visual.Outgoing : Visual.Incoming);
            Invalidate(EInvalidateWidgetReason::Paint | EInvalidateWidgetReason::Layout);
        }
    }

private:
    void ApplyLayer(const TSharedPtr<SImage>& Image, const FRollingBannerLayerVisual& Visual)
    {
        Image->SetColorAndOpacity(FLinearColor(1, 1, 1, Visual.Opacity));
        Image->SetRenderTransform(FSlateRenderTransform(
            FScale2D(static_cast<float>(Visual.Scale.X), static_cast<float>(Visual.Scale.Y)),
            FVector2f(Visual.Offset.X * AllottedSize.X, Visual.Offset.Y * AllottedSize.Y)));
    }

    FVector2D AllottedSize = FVector2D::ZeroVector;
    TWeakObjectPtr<URollingBannerWidget> Owner;
    TSharedPtr<SImage> BottomImage;
    TSharedPtr<SImage> TopImage;
};

URollingBannerWidget::URollingBannerWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    SetVisibility(ESlateVisibility::HitTestInvisible);
    BottomBrush.DrawAs = ESlateBrushDrawType::Image;
    TopBrush.DrawAs = ESlateBrushDrawType::Image;
}

void URollingBannerWidget::EnsureInitialized()
{
    if (!bInitialized)
    {
        Banners.RemoveAll([](const TObjectPtr<UTexture2D>& Texture) { return !IsValid(Texture.Get()); });
        bInitialized = true;
        bPlaying = bAutoPlay;
        ResetPlayback();
    }
}

void URollingBannerWidget::ResetPlayback()
{
    CurrentIndex = Banners.IsEmpty() ? INDEX_NONE : 0;
    TargetIndex = INDEX_NONE;
    HoldElapsed = FadeElapsed = TopOpacity = 0.0f;
    bCurrentIsTop = bTransitioning = bTransitionPaused = false;
    BottomBrush.SetResourceObject(Banners.IsEmpty() ? nullptr : Banners[0].Get());
    TopBrush.SetResourceObject(nullptr);
    UpdateVisuals();
}

TSharedRef<SWidget> URollingBannerWidget::RebuildWidget()
{
    EnsureInitialized();
    BannerSlate = SNew(SRollingBanner, this);
    return BannerSlate.ToSharedRef();
}

void URollingBannerWidget::SynchronizeProperties()
{
    Super::SynchronizeProperties();
    EnsureInitialized();
    if (IsDesignTime())
    {
        ResetPlayback();
    }
    UpdateVisuals();
}

void URollingBannerWidget::ReleaseSlateResources(bool bReleaseChildren)
{
    Super::ReleaseSlateResources(bReleaseChildren);
    BannerSlate.Reset();
}

void URollingBannerWidget::SetBanners(const TArray<UTexture2D*>& NewBanners)
{
    Banners.Reset(NewBanners.Num());
    for (UTexture2D* Texture : NewBanners)
    {
        if (IsValid(Texture))
        {
            Banners.Add(Texture);
        }
    }
    if (!bInitialized)
    {
        bPlaying = bAutoPlay;
    }
    bInitialized = true;
    ResetPlayback();
}

void URollingBannerWidget::SetTiming(float InDisplayDuration, float InTransitionDuration)
{
    DisplayDuration = FMath::IsFinite(InDisplayDuration) ? FMath::Max(0.01f, InDisplayDuration) : 3.0f;
    TransitionDuration = FMath::IsFinite(InTransitionDuration) ? FMath::Max(0.0f, InTransitionDuration) : 0.6f;
}

void URollingBannerWidget::Play()
{
    EnsureInitialized();
    bPlaying = true;
    bTransitionPaused = false;
}

void URollingBannerWidget::Pause()
{
    EnsureInitialized();
    bPlaying = false;
    bTransitionPaused = true;
}

void URollingBannerWidget::Stop()
{
    EnsureInitialized();
    bPlaying = false;
    ResetPlayback();
}

bool URollingBannerWidget::NextBanner()
{
    EnsureInitialized();
    return Banners.Num() > 1 && ShowBanner((CurrentIndex + 1) % Banners.Num());
}

bool URollingBannerWidget::PreviousBanner()
{
    EnsureInitialized();
    return Banners.Num() > 1 && ShowBanner((CurrentIndex + Banners.Num() - 1) % Banners.Num());
}

bool URollingBannerWidget::ShowBanner(int32 BannerIndex)
{
    EnsureInitialized();
    if (bTransitioning || !Banners.IsValidIndex(BannerIndex) || BannerIndex == CurrentIndex)
    {
        return false;
    }

    // The visible slot is never modified here. Alternate the hidden slot each time.
    FSlateBrush& HiddenBrush = bCurrentIsTop ? BottomBrush : TopBrush;
    HiddenBrush.SetResourceObject(Banners[BannerIndex].Get());
    TargetIndex = BannerIndex;
    ActiveTransitionEffect = TransitionEffect == ERollingBannerTransition::Random
        ? static_cast<ERollingBannerTransition>(FMath::RandRange(0, static_cast<int32>(ERollingBannerTransition::Random) - 1))
        : TransitionEffect;
    FadeElapsed = HoldElapsed = 0.0f;
    bTransitioning = true;
    bTransitionPaused = false;
    UpdateVisuals();

    if (TransitionDuration <= 0.0f)
    {
        FinishTransition();
    }
    return true;
}

void URollingBannerWidget::TickPlayback(float DeltaSeconds)
{
    if (!FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.0f || bTransitionPaused)
    {
        return;
    }
    if (bTransitioning)
    {
        FadeElapsed += DeltaSeconds;
        const float Duration = FMath::IsFinite(TransitionDuration) ? FMath::Max(0.0f, TransitionDuration) : 0.6f;
        const float Alpha = Duration > 0.0f ? FMath::Clamp(FadeElapsed / Duration, 0.0f, 1.0f) : 1.0f;
        const float EasedAlpha = Alpha * Alpha * (3.0f - 2.0f * Alpha);
        TopOpacity = bCurrentIsTop ? 1.0f - EasedAlpha : EasedAlpha;
        if (Alpha >= 1.0f)
        {
            FinishTransition();
            return;
        }
        UpdateVisuals();
    }
    else if (bPlaying && Banners.Num() > 1)
    {
        HoldElapsed += DeltaSeconds;
        const float Duration = FMath::IsFinite(DisplayDuration) ? FMath::Max(0.01f, DisplayDuration) : 3.0f;
        if (HoldElapsed >= Duration)
        {
            NextBanner();
        }
    }
}

void URollingBannerWidget::FinishTransition()
{
    CurrentIndex = TargetIndex;
    TargetIndex = INDEX_NONE;
    bCurrentIsTop = !bCurrentIsTop;
    TopOpacity = bCurrentIsTop ? 1.0f : 0.0f;
    bTransitioning = false;
    HoldElapsed = FadeElapsed = 0.0f;
    UpdateVisuals();
    // Commit all state first: Blueprint callbacks may replace the list or stop playback.
    OnBannerChanged.Broadcast(CurrentIndex);
}

void URollingBannerWidget::UpdateVisuals()
{
    BottomBrush.ImageSize = TopBrush.ImageSize = FVector2D(
        FMath::IsFinite(BannerSize.X) ? FMath::Max(1.0, BannerSize.X) : 960.0,
        FMath::IsFinite(BannerSize.Y) ? FMath::Max(1.0, BannerSize.Y) : 320.0);
    if (BannerSlate.IsValid())
    {
        BannerSlate->ApplyVisuals();
    }
}

#if WITH_EDITOR
const FText URollingBannerWidget::GetPaletteCategory()
{
    return NSLOCTEXT("RollingBanner", "PaletteCategory", "UI Utilities");
}
#endif
