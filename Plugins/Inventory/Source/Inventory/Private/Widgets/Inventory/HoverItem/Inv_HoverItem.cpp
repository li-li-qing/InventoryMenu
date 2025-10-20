// Fill out your copyright notice in the Description page of Project Settings.


#include "Widgets/Inventory/HoverItem/INV_HoverItem.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Items/Inv_InventoryItem.h"


void UInv_HoverItem::SetImageBrush(const FSlateBrush& InBrush) const
{
	// 设置图片
	Image_Icon->SetBrush(InBrush);
}

void UInv_HoverItem::UpdateStackCount(const int32 Count) 
{
	// 保存当前的堆叠数量
	StackCount = Count;
	// 如果堆叠数量大于0
	if (Count > 0)
	{
		// 更新堆叠数量文本
		Text_StackCount->SetText(FText::AsNumber(Count));
		// 设置为可见
		Text_StackCount->SetVisibility(ESlateVisibility::Visible);
	}
	else
	{
		// 隐藏堆叠数量文本
		Text_StackCount->SetVisibility(ESlateVisibility::Collapsed);
	}
}

FGameplayTag UInv_HoverItem::GetItemType() const
{
	if (InventoryItem.IsValid())
	{
		// 获得物品类型
		return InventoryItem->GetItemManifest().GetItemType();
	}
	// 如果无效,就返回空的
	return FGameplayTag();
}

void UInv_HoverItem::SetIsStackable(bool bStacks)
{
	// 设置是否可以叠加
	bIsStackable = bStacks;
	if(!bStacks)
	{
		// 如果不可以叠加,就隐藏掉
		Text_StackCount->SetVisibility(ESlateVisibility::Collapsed);
	}
}

UInv_InventoryItem* UInv_HoverItem::GetInventoryItem() const
{
	// 返回自身拖动的是什么物品
	return InventoryItem.Get();
}

void UInv_HoverItem::SetInventoryItem(UInv_InventoryItem* Item)
{
	// 设置物品
	InventoryItem = Item;
}
