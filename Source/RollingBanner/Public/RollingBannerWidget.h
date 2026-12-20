#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Styling/SlateBrush.h"
#include "RollingBannerWidget.generated.h"

class UTexture2D;
class SRollingBanner;

UENUM(BlueprintType)
enum class ERollingBannerTransition : uint8
{
    Fade,
    SlideLeft,
    SlideRight,
    SlideUp,
    SlideDown,
    ZoomIn,
    ZoomOut,
    FlipHorizontal,
    Random
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRollingBannerChanged, int32, BannerIndex);

/** Two persistent image slots. Only the hidden slot receives the next texture. */
UCLASS(meta = (DisplayName = "Rolling Banner"))
class ROLLINGBANNER_API URollingBannerWidget : public UWidget
{
    GENERATED_BODY()

public:
    URollingBannerWidget(const FObjectInitializer& ObjectInitializer);

    /** Any number of textures; null entries are removed by SetBanners. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rolling Banner")
    TArray<TObjectPtr<UTexture2D>> Banners;

    /** Time at full visibility, excluding the transition. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rolling Banner", meta = (ClampMin = "0.01", Units = "s"))
    float DisplayDuration = 3.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rolling Banner", meta = (ClampMin = "0", Units = "s"))
    float TransitionDuration = 0.6f;

    /** Direction describes image movement. Changes apply to the next transition. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rolling Banner")
    ERollingBannerTransition TransitionEffect = ERollingBannerTransition::Fade;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rolling Banner")
    bool bAutoPlay = true;

    /** Desired size only. The parent UMG layout determines the final size. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rolling Banner")
    FVector2D BannerSize = FVector2D(960.0, 320.0);

    /** Fired after a transition commits. Index refers to the filtered Banners array. */
    UPROPERTY(BlueprintAssignable, Category = "Rolling Banner")
    FRollingBannerChanged OnBannerChanged;

    /** Replaces the list, cancels a fade, and resets to the first valid texture. */
    UFUNCTION(BlueprintCallable, Category = "Rolling Banner")
    void SetBanners(const TArray<UTexture2D*>& NewBanners);

    UFUNCTION(BlueprintCallable, Category = "Rolling Banner")
    void SetTiming(float InDisplayDuration, float InTransitionDuration);

    /** Does not interrupt the current transition. Random chooses once per transition. */
    UFUNCTION(BlueprintCallable, Category = "Rolling Banner")
    void SetTransitionEffect(ERollingBannerTransition InEffect) { TransitionEffect = InEffect; }

    UFUNCTION(BlueprintPure, Category = "Rolling Banner")
    ERollingBannerTransition GetActiveTransitionEffect() const { return ActiveTransitionEffect; }

    UFUNCTION(BlueprintCallable, Category = "Rolling Banner")
    void Play();

    /** Freezes both automatic advance and an in-progress fade. */
    UFUNCTION(BlueprintCallable, Category = "Rolling Banner")
    void Pause();

    /** Cancels the fade, shows the first banner, and disables automatic advance. */
    UFUNCTION(BlueprintCallable, Category = "Rolling Banner")
    void Stop();

    /** Manual navigation resumes the fade but preserves the automatic playback setting. */
    UFUNCTION(BlueprintCallable, Category = "Rolling Banner")
    bool NextBanner();

    UFUNCTION(BlueprintCallable, Category = "Rolling Banner")
    bool PreviousBanner();

    /** Returns false for invalid/current indices or while another fade is active. */
    UFUNCTION(BlueprintCallable, Category = "Rolling Banner")
    bool ShowBanner(int32 BannerIndex);

    UFUNCTION(BlueprintPure, Category = "Rolling Banner")
    int32 GetCurrentBannerIndex() const { return CurrentIndex; }

    UFUNCTION(BlueprintPure, Category = "Rolling Banner")
    bool IsTransitioning() const { return bTransitioning; }

    UFUNCTION(BlueprintPure, Category = "Rolling Banner")
    bool IsPlaying() const { return !bTransitionPaused && (bPlaying || bTransitioning); }

    virtual void SynchronizeProperties() override;
    virtual void ReleaseSlateResources(bool bReleaseChildren) override;

#if WITH_EDITOR
    virtual const FText GetPaletteCategory() override;
#endif

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;

private:
    friend class SRollingBanner;
    friend class FRollingBannerPlaybackTest;
    friend class FRollingBannerEffectsTest;

    void EnsureInitialized();
    void ResetPlayback();
    void TickPlayback(float DeltaSeconds);
    void FinishTransition();
    void UpdateVisuals();

    // Reflected brushes retain their textures even while the Slate widget is rebuilt.
    UPROPERTY(Transient)
    FSlateBrush BottomBrush;

    UPROPERTY(Transient)
    FSlateBrush TopBrush;

    TSharedPtr<SRollingBanner> BannerSlate;
    int32 CurrentIndex = INDEX_NONE;
    int32 TargetIndex = INDEX_NONE;
    float HoldElapsed = 0.0f;
    float FadeElapsed = 0.0f;
    float TopOpacity = 0.0f;
    ERollingBannerTransition ActiveTransitionEffect = ERollingBannerTransition::Fade;
    bool bCurrentIsTop = false;
    bool bTransitioning = false;
    bool bPlaying = false;
    bool bTransitionPaused = false;
    bool bInitialized = false;
};
