// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Widgets/Utils/Inv_WidgetUtils.h"
#include "Inv_InventoryStatics.generated.h"

class UInv_InventoryComponent;
class UInv_WidgetUtils;
class UInv_HoverItem;
class UInv_InventoryBase;
/**
 *  封装关于 背包仓库的函数
 */
UCLASS()
class INVENTORY_API UInv_InventoryStatics : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	// 获取玩家控制器的库存组件
	UFUNCTION(BlueprintCallable,Category = "Inventory")
	static UInv_InventoryComponent* GetInventoryComponent(const APlayerController* PlayerController);


	// 从物品组件中获得物品类别
	UFUNCTION(BlueprintCallable,Category = "Inventory")
	static EInv_ItemCategory GetItemCategoryFromItemComp(UInv_ItemComponent* ItemComp);

	
	/**
	 * 在二维网格布局的数组上执行区域遍历
	 * @tparam T 数组元素类型
	 * @tparam FuncT 可调用对象类型（lambda、函数对象等）
	 * @param Array 目标数组（一维形式存储的二维网格）
	 * @param Index 起始位置的线性索引
	 * @param Range2D 要遍历的区域大小（X=宽度，Y=高度）
	 * @param GridColumns 网格总列数（决定二维布局）
	 * @param Function 对每个元素执行的操作（接受T类型参数）
	 */
	template<typename T,typename FuncT>
	static void ForEach2D(TArray<T>& Array, int32 Index, const FIntPoint& Range2D, int32 GridColumns, const FuncT& Function);


	/**
	 * @brief 当鼠标停留在物品上时调用
	 * @param APlayerController * PlayerController 玩家控制器
	 * @param UInv_InventoryItem * Item 物品实例
	 * @return void
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	static void ItemHovered(APlayerController* PlayerController, UInv_InventoryItem* Item);

	/**
	 * @brief 当鼠标离开物品时调用
	 * @param APlayerController * PlayerController 玩家控制器
	 * @param UInv_InventoryItem * Item 物品实例
	 * @return void
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	static void ItemUnhovered(APlayerController* PlayerController);
	/**
	 * @brief 获得当前悬浮的物品
	 * @param APlayerController * PlayerController
	 * @return UInv_HoverItem*
	 */
	UFUNCTION(BlueprintCallable,Category = "Inventory")
	static UInv_HoverItem* GetHoverItem(APlayerController* PlayerController);

	/**
	 * @brief 获得背包的实例
	 * @param APlayerController * PlayerController
	 * @return UInv_InventoryBase*
	 */
	static UInv_InventoryBase* GetInventoryWidget(APlayerController* PlayerController);
};


template<typename T, typename FuncT>
void UInv_InventoryStatics::ForEach2D(
	TArray<T>& Array,         // 目标数组（一维数组表示的二维网格）
	int32 Index,              // 起始线性索引
	const FIntPoint& Range2D, // 遍历区域尺寸(X=宽,Y=高)
	int32 GridColumns,        // 网格总列数
	const FuncT& Function)    // 对每个元素执行的操作
{
	// 双重循环遍历指定区域
	for (int32 j = 0; j < Range2D.Y; j++)      // 外层循环：垂直方向（行）
	{
		for (int32 i = 0; i < Range2D.X; i++)  // 内层循环：水平方向（列）
		{
			// 1. 计算当前网格坐标：
			//  - 先获取起始位置的二维坐标
			//  - 然后加上当前偏移(i,j)
			const FIntPoint Coordinates =
				UInv_WidgetUtils::GetPositionFromIndex(Index, GridColumns) +
				FIntPoint(i, j);

			// 2. 将二维坐标转换回一维索引
			const int32 TileIndex =
				UInv_WidgetUtils::GetIndexFromPosition(Coordinates, GridColumns);

			// 3. 执行操作（带数组边界检查）
			if (Array.IsValidIndex(TileIndex))  // 确保索引有效
			{
				Function(Array[TileIndex]);     // 对元素执行传入的操作
			}
		}
	}
}
