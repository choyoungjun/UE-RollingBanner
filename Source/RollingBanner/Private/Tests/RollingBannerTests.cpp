#include "RollingBannerWidget.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/Texture2D.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRollingBannerPlaybackTest, "RollingBanner.Playback.TwoSlotLifecycle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRollingBannerPlaybackTest::RunTest(const FString& Parameters)
{
    URollingBannerWidget* Widget = NewObject<URollingBannerWidget>();
    UTexture2D* A = NewObject<UTexture2D>();
    UTexture2D* B = NewObject<UTexture2D>();
    UTexture2D* C = NewObject<UTexture2D>();
    Widget->SetBanners({ A, nullptr, B, C });
    Widget->SetTiming(1.0f, 1.0f);
    TestEqual(TEXT("Null entries removed"), Widget->Banners.Num(), 3);
    TestEqual(TEXT("Initial banner"), Widget->GetCurrentBannerIndex(), 0);
    TestTrue(TEXT("A occupies bottom"), Widget->BottomBrush.GetResourceObject() == A);

    Widget->TickPlayback(1.0f);
    TestTrue(TEXT("Hold starts fade"), Widget->IsTransitioning());
    TestTrue(TEXT("Visible A unchanged"), Widget->BottomBrush.GetResourceObject() == A);
    TestTrue(TEXT("Hidden top receives B"), Widget->TopBrush.GetResourceObject() == B);
    TestFalse(TEXT("Navigation during fade rejected"), Widget->NextBanner());
    Widget->TickPlayback(0.5f);
    TestEqual(TEXT("Half fade"), Widget->TopOpacity, 0.5f);
    Widget->Pause();
    Widget->TickPlayback(10.0f);
    TestEqual(TEXT("Pause freezes fade"), Widget->TopOpacity, 0.5f);
    Widget->Play();
    Widget->TickPlayback(0.5f);
    TestEqual(TEXT("B committed"), Widget->GetCurrentBannerIndex(), 1);

    Widget->NextBanner();
    TestTrue(TEXT("Visible top remains B"), Widget->TopBrush.GetResourceObject() == B);
    TestTrue(TEXT("Only hidden bottom replaced with C"), Widget->BottomBrush.GetResourceObject() == C);
    Widget->TickPlayback(1.0f);
    TestEqual(TEXT("C committed"), Widget->GetCurrentBannerIndex(), 2);
    TestEqual(TEXT("Top fully hidden"), Widget->TopOpacity, 0.0f);
    Widget->NextBanner();
    Widget->TickPlayback(1.0f);
    TestEqual(TEXT("Wrap to first"), Widget->GetCurrentBannerIndex(), 0);
    Widget->PreviousBanner();
    Widget->TickPlayback(1.0f);
    TestEqual(TEXT("Reverse wraps to last"), Widget->GetCurrentBannerIndex(), 2);
    TestFalse(TEXT("Invalid index rejected"), Widget->ShowBanner(123));

    Widget->NextBanner();
    Widget->SetBanners({ B });
    TestFalse(TEXT("List replacement cancels fade"), Widget->IsTransitioning());
    Widget->TickPlayback(1000.0f);
    TestEqual(TEXT("Single banner stable"), Widget->GetCurrentBannerIndex(), 0);
    TestFalse(TEXT("Single banner never transitions"), Widget->NextBanner());
    Widget->SetBanners({});
    TestEqual(TEXT("Empty list has no current index"), Widget->GetCurrentBannerIndex(), INDEX_NONE);
    TestFalse(TEXT("Empty list navigation safe"), Widget->PreviousBanner());

    Widget->SetBanners({ A, B, C });
    Widget->Stop();
    Widget->SetTiming(1.0f, 0.0f);
    Widget->NextBanner();
    TestEqual(TEXT("Zero duration commits immediately"), Widget->GetCurrentBannerIndex(), 1);
    TestFalse(TEXT("Manual next does not enable autoplay"), Widget->IsPlaying());
    Widget->TickPlayback(100.0f);
    TestEqual(TEXT("Stopped autoplay remains stopped"), Widget->GetCurrentBannerIndex(), 1);

    TArray<UTexture2D*> Many;
    for (int32 Index = 0; Index < 257; ++Index)
    {
        Many.Add(Index % 2 ? A : B);
    }
    Widget->SetBanners(Many);
    for (int32 Index = 0; Index < 257; ++Index)
    {
        TestTrue(TEXT("Arbitrary list navigation"), Widget->NextBanner());
    }
    TestEqual(TEXT("257 banners wrap correctly"), Widget->GetCurrentBannerIndex(), 0);
    Widget->SetTiming(-1.0f, -1.0f);
    TestTrue(TEXT("Display duration sanitized"), Widget->DisplayDuration > 0.0f);
    TestEqual(TEXT("Fade duration sanitized"), Widget->TransitionDuration, 0.0f);
    return true;
}
#endif
