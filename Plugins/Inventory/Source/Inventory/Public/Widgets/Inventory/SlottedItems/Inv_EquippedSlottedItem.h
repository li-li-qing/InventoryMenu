// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/Inventory/SlottedItems/Inv_SlottedItem.h"
#include "GameplayTagContainer.h"
#include "Inv_EquippedSlottedItem.generated.h"

class UInv_EquippedSlottedItem;
// 当这个物品被点击时  参数1:被点击的装备槽位物品控件
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEquippedSlottedItemClicked, UInv_EquippedSlottedItem*, SlottedItem);
/**
 * 当一个物品被装备到角色身上时,这个控件就会被创建出来
 */
UCLASS()
class INVENTORY_API UInv_EquippedSlottedItem : public UInv_SlottedItem
{
	GENERATED_BODY()

public:

	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	void SetEquippedTypeTag(const FGameplayTag& InTag) { EquippedTypeTag = InTag; }
	FGameplayTag GetEquippedTypeTag() const { return EquippedTypeTag; }


	FEquippedSlottedItemClicked  OnEquippedSlottedItemClicked;
private:

	UPROPERTY()
	FGameplayTag EquippedTypeTag;
};
