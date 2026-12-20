#pragma once

#include "RollingBannerWidget.h"

// Offsets are fractions of the actual allotted widget size, not BannerSize.
struct FRollingBannerLayerVisual
{
    FVector2D Offset = FVector2D::ZeroVector;
    FVector2D Scale = FVector2D(1.0, 1.0);
    float Opacity = 1.0f;
};

struct FRollingBannerTransitionVisual
{
    FRollingBannerLayerVisual Outgoing;
    FRollingBannerLayerVisual Incoming;
};

inline FRollingBannerTransitionVisual EvaluateBannerTransition(ERollingBannerTransition Effect, float Progress)
{
    const float Alpha = FMath::Clamp(Progress, 0.0f, 1.0f);
    FRollingBannerTransitionVisual Result;
    Result.Outgoing.Opacity = 1.0f - Alpha;
    Result.Incoming.Opacity = Alpha;
    FVector2D Direction = FVector2D::ZeroVector;
    switch (Effect)
    {
    case ERollingBannerTransition::SlideLeft: Direction.X = -1.0; break;
    case ERollingBannerTransition::SlideRight: Direction.X = 1.0; break;
    case ERollingBannerTransition::SlideUp: Direction.Y = -1.0; break;
    case ERollingBannerTransition::SlideDown: Direction.Y = 1.0; break;
    case ERollingBannerTransition::ZoomIn:
        Result.Outgoing.Scale = FVector2D(1.0 + 0.15 * Alpha);
        Result.Incoming.Scale = FVector2D(0.75 + 0.25 * Alpha);
        break;
    case ERollingBannerTransition::ZoomOut:
        Result.Outgoing.Scale = FVector2D(1.0 - 0.25 * Alpha);
        Result.Incoming.Scale = FVector2D(1.15 - 0.15 * Alpha);
        break;
    case ERollingBannerTransition::FlipHorizontal:
        // A 2D card flip: collapse the outgoing card, then expand the incoming card.
        // Never use a singular transform, including at the invisible midpoint.
        Result.Outgoing.Scale.X = FMath::Max(0.001f, 1.0f - 2.0f * Alpha);
        Result.Incoming.Scale.X = FMath::Max(0.001f, 2.0f * Alpha - 1.0f);
        Result.Outgoing.Opacity = Alpha < 0.5f ? 1.0f : 0.0f;
        Result.Incoming.Opacity = Alpha > 0.5f ? 1.0f : 0.0f;
        break;
    default: break;
    }
    if (!Direction.IsZero())
    {
        Result.Outgoing.Offset = Direction * Alpha;
        Result.Incoming.Offset = Direction * (Alpha - 1.0f);
        Result.Outgoing.Opacity = Alpha < 1.0f ? 1.0f : 0.0f;
        Result.Incoming.Opacity = Alpha > 0.0f ? 1.0f : 0.0f;
    }
    return Result;
}
