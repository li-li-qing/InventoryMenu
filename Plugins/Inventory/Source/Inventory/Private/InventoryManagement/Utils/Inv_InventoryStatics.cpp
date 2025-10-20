

#include "InventoryManagement/Utils/Inv_InventoryStatics.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Types/Inv_GridTypes.h"
#include "Widgets/Utils/Inv_WidgetUtils.h"
#include "Widgets/Inventory/InventoryBase/Inv_InventoryBase.h"
#include "Widgets/Inventory/InventoryBase/Inv_InventoryBase.h"


UInv_InventoryComponent* UInv_InventoryStatics::GetInventoryComponent(const APlayerController* PlayerController)
{
	// 安全检查：验证玩家控制器有效性
	if (!IsValid(PlayerController)) return nullptr;
	// 查找组件：通过模板函数直接获取指定类型组件
	UInv_InventoryComponent* InventoryComponent = PlayerController->FindComponentByClass<UInv_InventoryComponent>();

	// 返回结果（可能为nullptr）
	return InventoryComponent;
}

EInv_ItemCategory UInv_InventoryStatics::GetItemCategoryFromItemComp(UInv_ItemComponent* ItemComp)
{


	// 安全检查：确保物品组件有效
	if (!IsValid(ItemComp)) return EInv_ItemCategory::None;   // 无效组件时返回默认None值
	// 从组件获取物品清单并返回其中的类别信息
	return ItemComp->GetItemManifest().GetItemCategory();
}

void UInv_InventoryStatics::ItemHovered(APlayerController* PlayerController, UInv_InventoryItem* Item)
{
	// 先获得库存组件
	UInv_InventoryComponent* InventoryComp = GetInventoryComponent(PlayerController);
	if (!IsValid(InventoryComp)) return;

	// 获得背包的实例
	UInv_InventoryBase* InventoryBase = InventoryComp->GetInventoryMenu();
	if (!IsValid(InventoryBase)) return;

	// 如果现在有悬停的物品,就直接返回
	if (InventoryBase->HasHoverItem()) return;

	// 调用背包的悬停处理函数
	InventoryBase->OnItemHovered(Item);

}

void UInv_InventoryStatics::ItemUnhovered(APlayerController* PlayerController)
{
	// 先获得库存组件
	UInv_InventoryComponent* InventoryComp = GetInventoryComponent(PlayerController);
	if (!IsValid(InventoryComp)) return;

	// 获得背包的实例
	UInv_InventoryBase* InventoryBase = InventoryComp->GetInventoryMenu();
	if (!IsValid(InventoryBase)) return;

	// 调用背包的取消悬停处理函数
	InventoryBase->OnItemUnhovered();
}

UInv_HoverItem* UInv_InventoryStatics::GetHoverItem(APlayerController* PlayerController)
{
	// 先获得库存组件
	UInv_InventoryComponent* InventoryComponent = GetInventoryComponent(PlayerController);
	if (!IsValid(InventoryComponent)) return nullptr;

	// 获得背包的实例
	UInv_InventoryBase* InventoryBase = InventoryComponent->GetInventoryMenu();
	if (!IsValid(InventoryBase)) return nullptr;

	return InventoryBase->GetHoverItem();
}

UInv_InventoryBase* UInv_InventoryStatics::GetInventoryWidget(APlayerController* PlayerController)
{
	UInv_InventoryComponent* InventoryComponent = GetInventoryComponent(PlayerController);
	if (!IsValid(InventoryComponent)) return nullptr;

	// 获得背包的实例
	return InventoryComponent->GetInventoryMenu();
}
