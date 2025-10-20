

#include "Items/Inv_InventoryItem.h"
#include "Net/UnrealNetwork.h"
#include "Items/Fragments/Inv_ItemFragment.h"
void UInv_InventoryItem::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// 注册ItemManifest属性为同步属性
	DOREPLIFETIME(ThisClass,ItemManifest);
	DOREPLIFETIME(ThisClass, TotalStackCount);
	
}

void UInv_InventoryItem::SetItemManifest(const FInv_ItemManifest& Manifest)
{
	// 创建新的实例化结构体并拷贝数据
	ItemManifest = FInstancedStruct::Make<FInv_ItemManifest>(Manifest);
}

bool UInv_InventoryItem::IsStackable() const
{
	const FInv_StackableFragment* Stackable = GetItemManifest().GetFragmentOfType<FInv_StackableFragment>();
	return Stackable != nullptr;
}

bool UInv_InventoryItem::IsConsumable() const
{
	return GetItemManifest().GetItemCategory() == EInv_ItemCategory::Consumable;
}
