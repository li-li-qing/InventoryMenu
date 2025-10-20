// Fill out your copyright notice in the Description page of Project Settings.


#include "Widgets/Inventory/GridSlots/Inv_EquippedGridSlot.h"
#include "Widgets/Inventory/HoverItem/INV_HoverItem.h"
#include "InventoryManagement/Utils/Inv_InventoryStatics.h"
#include "Components/Image.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Fragments/Inv_FragmentTags.h"
#include "Widgets/Inventory/SlottedItems/Inv_EquippedSlottedItem.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Blueprint/WidgetLayoutLibrary.h"

void UInv_EquippedGridSlot::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!IsAvailable())return;
	// 获取到当前悬停的物品
	UInv_HoverItem* HoverItem = UInv_InventoryStatics::GetHoverItem(GetOwningPlayer());
	if (!IsValid(HoverItem)) return;

	if (HoverItem->GetItemType().MatchesTag(EquipmentTypeTag))
	{
		SetOccupiedTexture();
		Image_GrayedOutIcon->SetVisibility(ESlateVisibility::Collapsed);
	}

}

void UInv_EquippedGridSlot::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	if (!IsAvailable())return;
	// 获取到当前悬停的物品
	UInv_HoverItem* HoverItem = UInv_InventoryStatics::GetHoverItem(GetOwningPlayer());
	if (!IsValid(HoverItem)) return;

	// 如果当前插槽的位置有东西了,就不需要切换网格的材质
	if (IsValid(EquippedSlottedItem)) return;
	if (HoverItem->GetItemType().MatchesTag(EquipmentTypeTag))
	{
		SetUnoccupiedTexture();
		Image_GrayedOutIcon->SetVisibility(ESlateVisibility::Visible);
	}


}

FReply UInv_EquippedGridSlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 当鼠标按下时广播
	EquippedGridSlotClicked.Broadcast(this, EquipmentTypeTag);
	return FReply::Handled();
}

UInv_EquippedSlottedItem* UInv_EquippedGridSlot::OnItemEquipped(UInv_InventoryItem* Item, const FGameplayTag& EquipmentTag, float TileSize)
{
    // ===== 1. 装备条件验证 =====
    // 检查传入的装备标签是否精确匹配槽位的装备类型标签
    if (!EquipmentTag.MatchesTagExact(EquipmentTypeTag)) return nullptr;

    // 获取物品的网格布局数据
    const FInv_GridFragment* GridFragment = GetFragment<FInv_GridFragment>(Item, FragmentTags::GridFragment);
    if (!GridFragment) return nullptr;

    // ===== 2. 计算显示尺寸 =====
    // 获取物品在网格中的占位尺寸（如2x2、1x3等）
    const FIntPoint GridDimensions = GridFragment->GetGridSize();

    // 计算单个图块的实际显示宽度（考虑内边距）
    const float IconTileWidth = TileSize - GridFragment->GetGridPadding() * 2;

    // 计算物品图标的最终显示尺寸
    const FVector2D DrawSize = GridDimensions * IconTileWidth;

    // ===== 3. 创建装备物品UI控件 =====
    // 创建装备物品的UI控件实例
    EquippedSlottedItem = CreateWidget<UInv_EquippedSlottedItem>(GetOwningPlayer(), EquippedSlottedItemClass);

    // 设置物品数据和装备类型
    EquippedSlottedItem->SetInventoryItem(Item);
    EquippedSlottedItem->SetEquippedTypeTag(EquipmentTypeTag);
    EquippedSlottedItem->UpdateStackCount(0);  // 初始化堆叠数量为0（非堆叠物品）
    SetInventoryItem(Item);  // 更新槽位当前持有的物品

    // ===== 4. 设置物品图标 =====
    // 获取物品的图标数据
    const FInv_ImageFragment* ImageFragment = GetFragment<FInv_ImageFragment>(Item, FragmentTags::IconFragment);
    if (!ImageFragment) return nullptr;

    // 创建Slate画刷并设置图标资源
    FSlateBrush Brush;
    Brush.SetResourceObject(ImageFragment->GetIcon());
    Brush.DrawAs = ESlateBrushDrawType::Image;  // 设置为图片绘制模式
    Brush.ImageSize = DrawSize;  // 应用之前计算的显示尺寸

    // 将画刷应用到UI控件
    EquippedSlottedItem->SetImageBrush(Brush);

    // ===== 5. 布局定位 =====
    // 将控件添加到Overlay面板
    Overlay_Root->AddChildToOverlay(EquippedSlottedItem);

    // 获取Overlay面板的几何信息
    FGeometry OverlayGeometry = Overlay_Root->GetCachedGeometry();
    FVector2f OverlayPos = OverlayGeometry.Position;
    FDeprecateSlateVector2D OverlaySize = OverlayGeometry.Size;

    // 计算居中定位所需的边距
    const float LeftPadding = OverlaySize.X / 2 - DrawSize.X / 2;
    const float TopPadding = OverlaySize.Y / 2 - DrawSize.Y / 2;

    // 获取控件的Overlay插槽并设置边距实现居中
    UOverlaySlot* OverlaySlot = UWidgetLayoutLibrary::SlotAsOverlaySlot(EquippedSlottedItem);
    OverlaySlot->SetPadding(FMargin(LeftPadding, TopPadding));

    return EquippedSlottedItem;
}
