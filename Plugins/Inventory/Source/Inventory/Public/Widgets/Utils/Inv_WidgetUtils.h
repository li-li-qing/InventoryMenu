// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Inv_WidgetUtils.generated.h"

class UWidget;
/**
 * 把一些针对于Widget的东西放到这里
 */
UCLASS()
class INVENTORY_API UInv_WidgetUtils : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	// 将二维网格坐标转换为线性数组索引
	// 参数：
	//   - Position: 网格中的(X,Y)坐标（FIntPoint是包含 X/Y 的整型结构体）
	//   - Columns: 网格总列数（行优先存储的关键参数）
	// 返回值：计算出的线性数组索引（从0开始）
	static int32 GetIndexFromPosition(const FIntPoint& Position, const int32 Columns);

	/**
	 * @brief 检测鼠标位置是否在指定的矩形边界范围内
	 * @param const FVector2D & BoundaryPos 表示矩形区域的左上角坐标（起点）
	 * @param const FVector2D & WidgetSize	表示矩形区域的宽高尺寸
	 * @param const FVector2D & MousePos	表示当前鼠标的坐标位置
	 * @return bool	true 表示鼠标在边界内，false 表示在边界外
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	static bool IsWithInBounds(const FVector2D& BoundaryPos,const FVector2D& WidgetSize,const FVector2D& MousePos);
	
	/**
	 * @brief 将一维数组索引转换为二维网格坐标位置
	 * @param const int32 Index 一维数组中的索引位置
	 * @param const int32 Columns 网格的列数（每行的格子数量）
	 * @return FIntPoint 包含转换后的X(列)和Y(行)坐标
	 */
	static FIntPoint GetPositionFromIndex(const int32 Index, const int32 Columns);

	
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	/**
	 * @brief 获取一个 UWidget 在屏幕上的位置（Viewport 坐标）
	 * @param UWidget * Widget Widget 组件
	 * @return FVector2D UWidget 在屏幕上的位置
	 */
	static FVector2D GetWidgetPosition(UWidget* Widget);

	/**
	 * @brief 获取一个 UWidget 在屏幕上的大小
	 * @param UWidget * Widget Widget 组件
	 * @return FVector2D UWidget 在屏幕上的大小
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	static FVector2D GetWidgetSize(UWidget* Widget);

	/**
	 * @brief 获取一个经过边界限制的控件位置
	 * 这个函数用于确保控件在屏幕上完全可见，不会超出指定的边界范围。
	 * 它会根据控件大小和鼠标位置，自动调整控件位置使其保持在边界内。
	 *
	 * @param Boundary 边界尺寸 (通常为屏幕或父容器的尺寸)
	 * @param WidgetSize 控件自身的尺寸
	 * @param MousePosition 鼠标当前位置 (通常也是控件的初始位置)
	 * @return FVector2D 经过边界限制后的控件位置
	 */
	static FVector2D GetClampedWidgetPosition(const FVector2D& Boundary, const FVector2D& WidgetSize, const FVector2D& MousePosition);
};
