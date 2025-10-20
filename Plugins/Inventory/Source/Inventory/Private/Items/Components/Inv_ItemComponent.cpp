

#include "Items/Components/Inv_ItemComponent.h"
#include "Net/UnrealNetwork.h"

UInv_ItemComponent::UInv_ItemComponent()
{
	
	PrimaryComponentTick.bCanEverTick = false;
	// 设置默认拾取提示
	PickupMessage = FString("E - pickup 拾取"); 
	// 设置为可复制的
	SetIsReplicatedByDefault(true);
}

void UInv_ItemComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// 注册ItemManifest属性为同步属性
	DOREPLIFETIME(ThisClass, ItemManifest);
}

void UInv_ItemComponent::InitItemManifest(FInv_ItemManifest CopyOfManifest)
{
	// 物品清单数据赋值
	ItemManifest = CopyOfManifest;
}

void UInv_ItemComponent::PickedUp()
{
	// 调用拾取的逻辑,这个在蓝图上实现
	OnPickedUp();;
	GetOwner()->Destroy(); // 销毁拥有这个组件的Actor
}

