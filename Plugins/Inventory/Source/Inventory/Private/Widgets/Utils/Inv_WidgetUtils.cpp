// Fill out your copyright notice in the Description page of Project Settings.


#include "Widgets/Utils/Inv_WidgetUtils.h"
#include "Components/Widget.h"
#include "Blueprint/SlateBlueprintLibrary.h"


int32 UInv_WidgetUtils::GetIndexFromPosition(const FIntPoint& Position, const int32 Columns)
{
	return Position.X + Position.Y * Columns;
}

bool UInv_WidgetUtils::IsWithInBounds(const FVector2D& BoundaryPos, const FVector2D& WidgetSize, const FVector2D& MousePos)
{
	return MousePos.X >= BoundaryPos.X && MousePos.X <= (BoundaryPos.X + WidgetSize.X) &&
		MousePos.Y >= BoundaryPos.Y && MousePos.Y <= (BoundaryPos.Y + WidgetSize.Y);
	// 数学原理说明：
	// 边界区域可以表示为：
	// X 轴范围：[BoundaryPos.X, BoundaryPos.X + WidgetSize.X]
	// Y 轴范围：[BoundaryPos.Y, BoundaryPos.Y + WidgetSize.Y]

	// 示例：
	// 假设：
	// BoundaryPos = (100, 200) ← 左上角坐标
	// WidgetSize = (300, 400) ← 宽300，高400
	// 那么有效区域就是：
	// X: 100到400 (100+300)
	// Y: 200到600 (200+400)

	// 如果MousePos = (150, 250) → 返回true（在区域内）
	// 如果MousePos = (50, 250) → 返回false（X太小）
	// 如果MousePos = (150, 700) → 返回false（Y太大）
}

FIntPoint UInv_WidgetUtils::GetPositionFromIndex(const int32 Index, const int32 Columns)
{
	// 从一维索引转换为二维网格坐标
	return FIntPoint(Index % Columns, Index / Columns);

	// 假设 3x3 网格（Columns=3）：
	// GetPositionFromIndex(5, 3) → 返回 FIntPoint(2, 1)
	// 因为：
	// 5 % 3 = 2（第2列）
	// 5 / 3 = 1（第1行）
}

FVector2D UInv_WidgetUtils::GetWidgetPosition(UWidget* Widget)
{
	// 获取 Widget 的几何信息（位置、大小、变换等）
	const FGeometry Geometry = Widget->GetCachedGeometry();
	FVector2D PixelPosition;
	FVector2D ViewportPosition;
	// 将 Widget 的本地坐标转换为视口坐标
	USlateBlueprintLibrary::LocalToViewport(
		Widget,                       // 目标 Widget
		Geometry,                     // Widget 的几何信息
		USlateBlueprintLibrary::GetLocalTopLeft(Geometry),  // Widget 的本地左上角坐标
		PixelPosition,                // 输出：屏幕像素坐标
		ViewportPosition              // 输出：视口坐标
	);
	return ViewportPosition;

}

FVector2D UInv_WidgetUtils::GetWidgetSize(UWidget* Widget)
{
	// 获取控件的缓存几何信息
	// GetCachedGeometry()返回控件的当前几何状态
	const FGeometry Geometry = Widget->GetCachedGeometry();
	// 从几何信息中提取本地空间尺寸
	// GetLocalSize()返回控件在自身坐标系中的原始尺寸（不受缩放、旋转等变换影响）
	return Geometry.GetLocalSize();
	// 注意：这个尺寸不包含控件可能应用的任何变换（如缩放、旋转）
    // 如果需要渲染尺寸，应该使用GetAbsoluteSize()或GetRenderTransform()
}

FVector2D UInv_WidgetUtils::GetClampedWidgetPosition(const FVector2D& Boundary, const FVector2D& WidgetSize, const FVector2D& MousePosition)
{
	// 初始化结果为鼠标当前位置
	FVector2D ClampedPosition = MousePosition;
	// ===== 水平方向(X轴)边界检查 =====
	// 检查右侧边界：如果控件右边缘超出边界
	if (MousePosition.X + WidgetSize.X > Boundary.X)
	{
		// 将控件右边缘对齐到边界
		ClampedPosition.X = Boundary.X - WidgetSize.X;
	}
	// 检查左侧边界：如果控件左边缘超出边界(小于0)
	if (MousePosition.X < 0.f)
	{
		// 将控件左边缘对齐到边界(0位置)
		ClampedPosition.X = 0.f;
	}
	// ===== 垂直方向(Y轴)边界检查 =====
	// 检查底部边界：如果控件底部超出边界
	if (MousePosition.Y + WidgetSize.Y > Boundary.Y)
	{
		// 将控件底部对齐到边界
		ClampedPosition.Y = Boundary.Y - WidgetSize.Y;
	}
	// 检查顶部边界：如果控件顶部超出边界(小于0)
	if (MousePosition.Y < 0.f)
	{
		// 将控件顶部对齐到边界(0位置)
		ClampedPosition.Y = 0.f;
	}
	// 返回经过边界限制后的位置
	return ClampedPosition;
}

