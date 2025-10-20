// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/Inventory/GridSlots/Inv_GridSlot.h"
#include "GameplayTagContainer.h"
#include "Inv_EquippedGridSlot.generated.h"

class UImage;
class UOverlay;
class UInv_EquippedSlottedItem;
/**
 * @brief 多播委托 当点击装备插槽的时候广播
 * @param GridSlot 被点击的装备插槽
 * @param EquipmentTypeTag 装备类型标签
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEquippedGridSlotClicked, UInv_EquippedGridSlot*, GridSlot, const FGameplayTag&, EquipmentTypeTag);
/**
 * @brief 装备的插槽
 */
UCLASS()
class INVENTORY_API UInv_EquippedGridSlot : public UInv_GridSlot
{
	GENERATED_BODY()
	
public:
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/**
	 * @brief 物品被装备到该槽位时调用的函数
	 * @param UInv_InventoryItem * Item 要装备的库存物品
	 * @param const FGameplayTag & EquipmentTag 装备类型标签，用于验证是否匹配槽位类型
	 * @return UInv_EquippedSlottedItem* 返回创建的装备物品实例指针，如果装备失败则返回nullptr
	 */ 
	UInv_EquippedSlottedItem* OnItemEquipped(UInv_InventoryItem* Item, const FGameplayTag& EquipmentTag,float TileSize);
	/**
	 * @brief 设置装备插槽中的装备物品
	 * @param UInv_EquippedSlottedItem * Item
	 * @return void
	 */
	void SetEquippedSlottedItem(UInv_EquippedSlottedItem* Item) { EquippedSlottedItem = Item; }
	FEquippedGridSlotClicked EquippedGridSlotClicked; // 当点击装备插槽的时候广播

private:
	UPROPERTY(EditAnywhere, Category = "Inventory",meta = (Categories="GameItems.Equipment"))
	FGameplayTag EquipmentTypeTag; // 装备类型标签

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_GrayedOutIcon; // 变灰的图标

	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UInv_EquippedSlottedItem> EquippedSlottedItemClass; // 装备物品类

	UPROPERTY()
	TObjectPtr<UInv_EquippedSlottedItem> EquippedSlottedItem; // 当前装备的物品实例

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UOverlay> Overlay_Root; // 装备中的图标
};
