// Fill out your copyright notice in the Description page of Project Settings.


#include "Widgets/HUD/Inv_HUDWidget.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "InventoryManagement/Utils/Inv_InventoryStatics.h"
#include "Widgets/HUD/Inv_InfoMessage.h"



void UInv_HUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 获取到玩家下的背包组件
	UInv_InventoryComponent* InventoryComponent = UInv_InventoryStatics::GetInventoryComponent(GetOwningPlayer());

	if (IsValid(InventoryComponent))
	{
		// 广播 没有空间的信息
		InventoryComponent->NoRoomInInventory.AddDynamic(this, &ThisClass::OnNoRoom);
	}

}

void UInv_HUDWidget::OnNoRoom()
{
	if (!IsValid(InfoMessage)) return;
	// 设置InfoMessage的文本为背包没有空间
	InfoMessage->SetMessage(FText::FromString(TEXT("背包没有空间")));

}
