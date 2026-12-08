// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#define CUSTOM_DEPTH_RED 250
#define ECC_Projectile ECollisionChannel::ECC_GameTraceChannel1
// 点击射线专用通道：项目设置 → Collision → Trace Channels 里名为 "Click" 的自定义通道（GameTraceChannel2）。
// 与 Visibility 分开是为了不动 AI 视线等依赖 Visibility 的逻辑：
// 淡出的墙"能不能点穿"由 UAuraFadeSubsystem 在射线命中时按距离判定，
// 穿透的做法是把该组件临时加入这条射线的忽略列表，不需要把它的 Click 响应改成 Ignore。
#define ECC_Click ECollisionChannel::ECC_GameTraceChannel2