// Fill out your copyright notice in the Description page of Project Settings.


#include "Widgets/Inventory/GridSlots/Inv_GridSlot.h"
#include "Components/Image.h"
#include "Items/Inv_InventoryItem.h"
#include "Widgets/ItemPopUp/Inv_ItemPopUp.h"

void UInv_GridSlot::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

	// 当鼠标进入这个格子的时候,广播这个事件 (传递当前格子的索引值 和 鼠标事件)
	GridSlotHovered.Broadcast(TileIndex, InMouseEvent);
}

void UInv_GridSlot::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	// 当鼠标离开这个格子的时候,广播这个事件 (传递当前格子的索引值 和 鼠标事件)
	GridSlotUnhovered.Broadcast(TileIndex, InMouseEvent);
}

FReply UInv_GridSlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 当鼠标按下这个格子的时候,广播这个事件 (传递当前格子的索引值 和 鼠标事件)
	GridSlotClicked.Broadcast(TileIndex, InMouseEvent);
	// 返回Handled表示这个事件已经被处理,不会继续传递给其他元素
	return FReply::Handled();
}

void UInv_GridSlot::SetInventoryItem(UInv_InventoryItem* Item)
{
	InventoryItem = Item;
}

void UInv_GridSlot::SetItemPopUp(UInv_ItemPopUp* PopUp)
{
	// 设置下拉菜单
	ItemPopUp = PopUp;
	// 设置格子的下标
	ItemPopUp->SetGridIndex(GetIndex());
	// 绑定当组件销毁时的回调委托
	ItemPopUp->OnNativeDestruct.AddUObject(this, &ThisClass::OnItemPopUpDestruct);

}

UInv_ItemPopUp* UInv_GridSlot::GetItemPopUp() const
{
	return ItemPopUp.Get();
}

void UInv_GridSlot::SetOccupiedTexture()
{
	// 设置当前的格子的状态 为 正常状态 (Brush_Occupied 为编辑器中设置的Image)
	GridSlotState = EInv_GridSlotState::Occupied;
	// 设置格子的 图片 为 Brush_Occupied
	Image_GridSlot->SetBrush(Brush_Occupied);
}

void UInv_GridSlot::SetUnoccupiedTexture()
{
	// 设置当前的格子的状态 为 悬停 状态 (Brush_Unoccupied 为编辑器中设置的Image)
	GridSlotState = EInv_GridSlotState::Unoccupied;
	// 设置格子的 图片 为 Brush_Unoccupied
	Image_GridSlot->SetBrush(Brush_Unoccupied);
}

void UInv_GridSlot::SetSelectedTexture()
{
	// 设置当前的格子的状态 为 选中 状态 (Brush_Selected 为编辑器中设置的Image)
	GridSlotState = EInv_GridSlotState::Selected;
	// 设置格子的 图片 为 Brush_Selected
	Image_GridSlot->SetBrush(Brush_Selected);
}

void UInv_GridSlot::SetGrayedOutTexture()
{
	// 设置当前的格子的状态 为 无法使用 状态 (Brush_GrayedOut 为编辑器中设置的Image)
	GridSlotState = EInv_GridSlotState::GrayedOut;
	// 设置格子的 图片 为 Brush_GrayedOut
	Image_GridSlot->SetBrush(Brush_GrayedOut);
}

void UInv_GridSlot::OnItemPopUpDestruct(UUserWidget* Menu)
{
	ItemPopUp.Reset();
}

