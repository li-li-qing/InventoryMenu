// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "INV_HoverItem.generated.h"

/**
 * 这个文件主要用来处理,当拖动背包中的物品,可以移动的效果
 */

class UImage;
class UInv_InventoryItem; //基础库存物品类
class UTextBlock;
/**
 * @brief 悬停的物品小部件
 */
UCLASS()
class INVENTORY_API UInv_HoverItem : public UUserWidget
{
	GENERATED_BODY()
	
public:
	// 设置图片的函数
	void SetImageBrush(const FSlateBrush& InBrush) const;

	// 更新堆叠数量
	void UpdateStackCount(const int32 Count)  ;

	// 获得 物品 类型
	FGameplayTag GetItemType() const;

	// 得到物品的堆叠数量
	int32 GetStackCount() const { return StackCount; }

	// 得到物品是否可以堆叠
	bool IsStackable() const { return bIsStackable; }

	// 设置物品是否可以堆叠
	void SetIsStackable(bool bStacks);

	// 获得上一个网格索引
	int32 GetPreviousGridIndex() const { return PreviousGridIndex; }

	// 设置上一个网格索引
	void SetPreviousGridIndex(int32 Index) { PreviousGridIndex = Index; }

	// 获得自己的网格大小
	FIntPoint GetGridDimensions() const { return GridDimensions; }

	// 设置自己的网格大小
	void SetGridDimensions(const FIntPoint& Dimensions) { GridDimensions = Dimensions; }

	// 获得自己的物品类型
	UInv_InventoryItem* GetInventoryItem() const;

	// 设置自己的物品类型
	void SetInventoryItem(UInv_InventoryItem* Item);
private:
	// 悬停的图片
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_Icon;
	// 叠加的数量 (一个小部件)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_StackCount;
	// 获得上一个网格索引,有可能会需要交换物品
	int32 PreviousGridIndex;
	// 获得自己的网格大小
	FIntPoint GridDimensions;
	// 当我拖动物品的时候,我还要获取到我拖动的物品信息
	TWeakObjectPtr<UInv_InventoryItem> InventoryItem;
	// 是否可以叠加
	bool bIsStackable{ false };
	// 当前叠加的数量
	int32 StackCount{0};
};
