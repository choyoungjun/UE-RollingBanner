#include "RollingBannerTransition.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/Texture2D.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRollingBannerEffectsTest, "RollingBanner.Effects.DirectionsAndLifecycle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRollingBannerEffectsTest::RunTest(const FString& Parameters)
{
    const FVector2D Directions[] = { FVector2D(-1, 0), FVector2D(1, 0), FVector2D(0, -1), FVector2D(0, 1) };
    for (int32 Index = 0; Index < 4; ++Index)
    {
        const auto Effect = static_cast<ERollingBannerTransition>(Index + 1);
        const auto Half = EvaluateBannerTransition(Effect, 0.5f);
        TestTrue(TEXT("Outgoing moves in named direction"), Half.Outgoing.Offset.Equals(Directions[Index] * 0.5));
        TestTrue(TEXT("Incoming starts on opposite side"), Half.Incoming.Offset.Equals(Directions[Index] * -0.5));
        TestEqual(TEXT("Slide does not fade"), Half.Incoming.Opacity, 1.0f);
    }
    TestTrue(TEXT("Zoom in starts smaller"), EvaluateBannerTransition(ERollingBannerTransition::ZoomIn, 0.25f).Incoming.Scale.X < 1.0);
    TestTrue(TEXT("Zoom out starts larger"), EvaluateBannerTransition(ERollingBannerTransition::ZoomOut, 0.25f).Incoming.Scale.X > 1.0);
    TestEqual(TEXT("Flip hides incoming during first half"), EvaluateBannerTransition(ERollingBannerTransition::FlipHorizontal, 0.25f).Incoming.Opacity, 0.0f);
    TestEqual(TEXT("Flip hides outgoing during second half"), EvaluateBannerTransition(ERollingBannerTransition::FlipHorizontal, 0.75f).Outgoing.Opacity, 0.0f);

    URollingBannerWidget* Widget = NewObject<URollingBannerWidget>();
    UTexture2D* A = NewObject<UTexture2D>();
    UTexture2D* B = NewObject<UTexture2D>();
    Widget->SetBanners({ A, B });
    Widget->SetTiming(1.0f, 1.0f);
    for (int32 Index = 0; Index <= static_cast<int32>(ERollingBannerTransition::Random); ++Index)
    {
        const auto Effect = static_cast<ERollingBannerTransition>(Index);
        if (Effect != ERollingBannerTransition::Random)
        {
            const auto Start = EvaluateBannerTransition(Effect, 0.0f);
            const auto End = EvaluateBannerTransition(Effect, 1.0f);
            TestEqual(TEXT("Start hides incoming"), Start.Incoming.Opacity, 0.0f);
            TestTrue(TEXT("Start shows untransformed outgoing"), Start.Outgoing.Offset.IsZero() && Start.Outgoing.Scale.Equals(FVector2D(1, 1)));
            TestEqual(TEXT("End hides outgoing"), End.Outgoing.Opacity, 0.0f);
            TestTrue(TEXT("End shows untransformed incoming"), End.Incoming.Offset.IsZero() && End.Incoming.Scale.Equals(FVector2D(1, 1)));
        }
        Widget->Stop();
        Widget->SetTransitionEffect(Effect);
        for (int32 Pass = 0; Pass < 2; ++Pass)
        {
            TestTrue(TEXT("Either slot can receive an effect"), Widget->NextBanner());
            const auto ActiveEffect = Widget->GetActiveTransitionEffect();
            TestTrue(TEXT("Random resolves to a real effect"), ActiveEffect != ERollingBannerTransition::Random);
            if (Effect != ERollingBannerTransition::Random)
            {
                TestTrue(TEXT("Selected effect used"), ActiveEffect == Effect);
            }
            Widget->TickPlayback(0.25f);
            Widget->SetTransitionEffect(ERollingBannerTransition::Fade);
            TestTrue(TEXT("Mid-transition setting does not change active effect"), Widget->GetActiveTransitionEffect() == ActiveEffect);
            const float BeforePause = Widget->TopOpacity;
            Widget->Pause();
            Widget->TickPlayback(2.0f);
            TestEqual(TEXT("Pause freezes every effect"), Widget->TopOpacity, BeforePause);
            Widget->Play();
            Widget->TickPlayback(0.75f);
            TestFalse(TEXT("Effect finishes"), Widget->IsTransitioning());
            TestEqual(TEXT("Both slot directions commit"), Widget->GetCurrentBannerIndex(), Pass == 0 ? 1 : 0);
            Widget->SetTransitionEffect(Effect);
        }
        Widget->NextBanner();
        Widget->TickPlayback(0.25f);
        Widget->Stop();
        TestFalse(TEXT("Stop cancels effect"), Widget->IsTransitioning());
        TestEqual(TEXT("Stop restores first banner"), Widget->GetCurrentBannerIndex(), 0);
    }
    return true;
}
#endif
