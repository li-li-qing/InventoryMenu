// Fill out your copyright notice in the Description page of Project Settings.


#include "Widgets/Inventory/Spatial/Inv_SpatialInventory.h"
#include "Components/WidgetSwitcher.h"
#include "Components/Button.h"
#include "Widgets/Inventory/Spatial/Inv_InventoryGrid.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "InventoryManagement/Utils/Inv_InventoryStatics.h"
#include "Inventory.h"
#include "Components/CanvasPanel.h"
#include "Widgets/ItemDescription/Inv_ItemDescription.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanelSlot.h"
#include "Items/Inv_InventoryItem.h"
#include "Widgets/Inventory/GridSlots/Inv_EquippedGridSlot.h"
#include "Blueprint/WidgetTree.h"
#include "Widgets/Inventory/HoverItem/INV_HoverItem.h"
#include "Widgets/Inventory/SlottedItems/Inv_EquippedSlottedItem.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"

void UInv_SpatialInventory::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 绑定按钮的回调函数
	Button_Equippables->OnClicked.AddDynamic(this, &ThisClass::ShowEquippables);
	Button_Consumables->OnClicked.AddDynamic(this, &ThisClass::ShowConsumables);
	Button_Craftables->OnClicked.AddDynamic(this, &ThisClass::ShowCraftables);

	Grid_Equippables->SetOwningCanvas(CanvasPanel);
	Grid_Consumables->SetOwningCanvas(CanvasPanel);
	Grid_Craftables->SetOwningCanvas(CanvasPanel);

	// 默认打开背包显示的是装备
	ShowEquippables();

	// 遍历组件树下的所有Widget,然后尝试转换成装备插槽,如果成功了就添加到数组中
	WidgetTree->ForEachWidget([this](UWidget* Widget)
		{
			UInv_EquippedGridSlot* EquippedGridSlot = Cast<UInv_EquippedGridSlot>(Widget);
			if (IsValid(EquippedGridSlot))
			{
				EquippedGridSlots.Add(EquippedGridSlot);
				// 绑定每个插槽的点击事件
				EquippedGridSlot->EquippedGridSlotClicked.AddDynamic(this, &ThisClass::EquippedGridSlotClicked);
			}
		});

}

void UInv_SpatialInventory::EquippedGridSlotClicked(UInv_EquippedGridSlot* EquippedGridSlot, const FGameplayTag& EquipmentTypeTag)
{
	// 1. 检查是否可以装备当前悬停的物品
	// 如果不能装备则直接返回
	if (!CanEquipHoverItem(EquippedGridSlot, EquipmentTypeTag)) return;
	// 2. 获取当前悬停的物品
	UInv_HoverItem* HoverItem = GetHoverItem();
	// 3. 获取背包UI中每个格子的尺寸
	const float TileSize = UInv_InventoryStatics::GetInventoryWidget(GetOwningPlayer())->GetTileSize();
	// 4. 在装备格中创建并装备物品
	// 调用装备格的OnItemEquipped函数，传入悬停物品、装备类型和格子尺寸
	UInv_EquippedSlottedItem* EquippedSlottedItem = EquippedGridSlot->OnItemEquipped(
		HoverItem->GetInventoryItem(),
		EquipmentTypeTag,
		TileSize
	);
	// 5. 绑定装备物品的点击事件
	// 当装备物品被点击时，调用EquippedSlottedItemClicked函数
	EquippedSlottedItem->OnEquippedSlottedItemClicked.AddDynamic(this, &ThisClass::EquippedSlottedItemClicked);

	// 6. 通知服务器装备操作
	// 获取玩家的背包组件
	UInv_InventoryComponent* InventoryComponent = UInv_InventoryStatics::GetInventoryComponent(GetOwningPlayer());
	// 确保背包组件有效
	check(IsValid(InventoryComponent));
	// 调用服务器端的装备函数 
	InventoryComponent->Server_EquipSlotClicked(HoverItem->GetInventoryItem(), nullptr);
	// 7. 如果不是专用服务器，广播装备事件
	if (GetOwningPlayer()->GetNetMode() != NM_DedicatedServer)
	{
		// 广播物品装备事件
		InventoryComponent->OnItemEquipped.Broadcast(HoverItem->GetInventoryItem());
	}
	// 8. 清除当前悬停物品的显示
	Grid_Equippables->ClearHoverItem();
}

void UInv_SpatialInventory::EquippedSlottedItemClicked(UInv_EquippedSlottedItem* EquipmentSlottedItem)
{
	// 1. 清除物品悬停描述UI
	UInv_InventoryStatics::ItemUnhovered(GetOwningPlayer());
	// 2. 特殊处理：如果当前悬停的是可堆叠物品则直接返回
	// (可堆叠物品不通过点击装备槽交互)
	if (IsValid(GetHoverItem()) && GetHoverItem()->IsStackable()) return;
	// 3. 获取要装备的新物品（来自悬浮物品）
	UInv_InventoryItem* ItemToEquip = IsValid(GetHoverItem()) ?
		GetHoverItem()->GetInventoryItem() : nullptr;
	// 4. 获取要卸下的旧物品（来自被点击的装备槽）
	UInv_InventoryItem* ItemToUnequip = EquipmentSlottedItem->GetInventoryItem();
	// 5. 查找旧物品所在的装备格槽
	UInv_EquippedGridSlot* EquippedGridSlot = FindSlotWithEquippedItem(ItemToUnequip);
	// 6. 清空原装备格槽的引用
	if (EquippedGridSlot)
	{
		ClearSlotOfItem(EquippedGridSlot);
	}
	// 7. 将卸下的物品设为悬停状态（便于后续操作）
	Grid_Equippables->AssignHoverItem(ItemToUnequip);
	// 8. 从UI层级移除旧的装备物品
	RemoveEquippedSlottedItem(EquipmentSlottedItem);
	// 9. 创建新的装备物品UI（如果存在要装备的新物品）
	if (ItemToEquip && EquippedGridSlot)
	{
		MakeEquippedSlottedItem(EquipmentSlottedItem, EquippedGridSlot, ItemToEquip);
	}

	// 10. 广播装备变更事件
	BroadcastSlotClickedDelegates(ItemToEquip, ItemToUnequip);
}

bool UInv_SpatialInventory::CanEquipHoverItem(UInv_EquippedGridSlot* EquippedGridSlot, const FGameplayTag& EquipmentTypeTag) const
{
	// 检查装备槽位是否有效，或者槽位中是否已经有物品
	// 如果槽位无效或已有物品，则不能装备
	if (!IsValid(EquippedGridSlot) || EquippedGridSlot->GetInventoryItem().IsValid()) return false;

	// 获取当前悬停的物品
	UInv_HoverItem* HoverItem = GetHoverItem();
	// 如果悬停物品无效，则不能装备
	if (!IsValid(HoverItem)) return false;

	// 获取悬停物品持有的库存物品
	UInv_InventoryItem* HeldItem = HoverItem->GetInventoryItem();

	// 检查以下条件是否全部满足:
	// 1. 当前有悬停物品
	// 2. 持有的物品有效
	// 3. 物品不是可堆叠的
	// 4. 物品类别是可装备的
	// 5. 物品类型与装备槽位类型匹配
	return HasHoverItem() && IsValid(HeldItem) &&
		!HeldItem->IsStackable()
		&& HeldItem->GetItemManifest().GetItemCategory() == EInv_ItemCategory::Equippable &&
		HeldItem->GetItemManifest().GetItemType().MatchesTag(EquipmentTypeTag);
}

UInv_EquippedGridSlot* UInv_SpatialInventory::FindSlotWithEquippedItem(UInv_InventoryItem* EquippedItem) const
{
	// 1. 在装备格槽数组中查找包含指定物品的格槽
	// 使用FindByPredicate算法查找满足条件的装备格槽
	const TObjectPtr<UInv_EquippedGridSlot>* FoundEquippedGridSlot = EquippedGridSlots.FindByPredicate(
		[EquippedItem](const UInv_EquippedGridSlot* GridSlot)
		{
			// 2. 判断条件：格槽中的物品是否与要查找的物品匹配
			return GridSlot->GetInventoryItem() == EquippedItem;
		});

	// 3. 返回查找结果
	// 如果找到则返回对应的装备格槽指针，否则返回nullptr
	return FoundEquippedGridSlot ? *FoundEquippedGridSlot : nullptr;
}

void UInv_SpatialInventory::ClearSlotOfItem(UInv_EquippedGridSlot* EquippedGridSlot)
{
	// 1. 安全检查：确保传入的装备格槽有效
	if (IsValid(EquippedGridSlot))
	{
		// 2. 清空装备格槽中的已装备插槽物品
		EquippedGridSlot->SetEquippedSlottedItem(nullptr);

		// 3. 清空装备格槽中的库存物品引用
		EquippedGridSlot->SetInventoryItem(nullptr);
	}
}

void UInv_SpatialInventory::RemoveEquippedSlottedItem(UInv_EquippedSlottedItem* EquippedSlottedItem)
{
	// 1. 安全检查：确保传入的已装备插槽物品有效
	if (!IsValid(EquippedSlottedItem)) return;

	// 2. 检查并解除点击事件绑定
	// 防止重复解绑或解绑未绑定的委托
	if (EquippedSlottedItem->OnEquippedSlottedItemClicked.IsAlreadyBound(this, &ThisClass::EquippedSlottedItemClicked))
	{
		// 使用RemoveDynamic安全解除动态委托绑定
		EquippedSlottedItem->OnEquippedSlottedItemClicked.RemoveDynamic(this, &ThisClass::EquippedSlottedItemClicked);
	}

	// 3. 从父级组件中移除UI元素
	// 这会销毁UI控件并释放相关资源
	EquippedSlottedItem->RemoveFromParent();
}

void UInv_SpatialInventory::MakeEquippedSlottedItem(UInv_EquippedSlottedItem* EquippedSlottedItem, UInv_EquippedGridSlot* EquippedGridSlot, UInv_InventoryItem* ItemToEquip)
{
	// 1. 安全检查：确保模板物品有效
	if (!IsValid(EquippedSlottedItem)) return;
	// 2. 在目标格槽中创建新的装备物品UI
	// 使用格槽的OnItemEquipped方法创建新物品
	// 参数说明：
	// - ItemToEquip: 要装备的实际物品数据
	// - GetEquippedTypeTag(): 从模板物品获取装备类型标签
	// - GetTileSize(): 获取背包格子标准尺寸
	UInv_EquippedSlottedItem* SlottedItem = EquippedGridSlot->OnItemEquipped(
		ItemToEquip,
		EquippedSlottedItem->GetEquippedTypeTag(),
		UInv_InventoryStatics::GetInventoryWidget(GetOwningPlayer())->GetTileSize()
	);
	// 3. 绑定点击事件委托
	// 当玩家点击这个装备物品时，会调用EquippedSlottedItemClicked函数
	if (IsValid(SlottedItem))
	{
		SlottedItem->OnEquippedSlottedItemClicked.AddDynamic(
			this,
			&ThisClass::EquippedSlottedItemClicked);
	}
	// 4. 更新格槽的装备物品引用
	// 将新创建的装备物品UI设置到格槽中
	EquippedGridSlot->SetEquippedSlottedItem(SlottedItem);
}

void UInv_SpatialInventory::BroadcastSlotClickedDelegates(UInv_InventoryItem* ItemToEquip, UInv_InventoryItem* ItemToUnequip) const
{
	// 1. 获取玩家的库存组件
	// 通过静态方法获取当前玩家的库存组件
	UInv_InventoryComponent* InventoryComponent = UInv_InventoryStatics::GetInventoryComponent(GetOwningPlayer());
	// 2. 安全检查确保组件有效
	// 使用check宏确保在开发时能立即发现问题
	check(IsValid(InventoryComponent));
	// 3. 通知服务器装备/卸下操作
	// 调用服务器RPC函数，同步装备状态
	InventoryComponent->Server_EquipSlotClicked(ItemToEquip, ItemToUnequip);
	// 4. 在客户端广播装备/卸下事件
	// 检查当前不是专用服务器（即客户端或监听服务器）
	if (GetOwningPlayer()->GetNetMode() != NM_DedicatedServer)
	{
		// 广播装备事件（如果装备物品有效）
		if (IsValid(ItemToEquip))
		{
			InventoryComponent->OnItemEquipped.Broadcast(ItemToEquip);
		}

		// 广播卸下事件（如果卸下物品有效）
		if (IsValid(ItemToUnequip))
		{
			InventoryComponent->OnItemUnequipped.Broadcast(ItemToUnequip);
		}
	}
}

FReply UInv_SpatialInventory::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 激活这个背包的丢弃功能
	ActiveGrid->DropItem();
	// 返回已处理
	return FReply::Handled();
}

void UInv_SpatialInventory::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!IsValid(ItemDescription)) return;
	// 设置物品描述组件的位置和大小
	SetItemDescriptionSizeAndPosition(GetItemDescription(), CanvasPanel);
}
void UInv_SpatialInventory::SetItemDescriptionSizeAndPosition(UInv_ItemDescription* Description, UCanvasPanel* Canvas) const
{
	// 获取物品描述组件在画布中的位置
	UCanvasPanelSlot* ItemDescriptionCanvasPanelSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(Description);
	if (!IsValid(ItemDescriptionCanvasPanelSlot)) return;

	// 获得信息描述组件的大小
	const FVector2D ItemDescriptionSize = Description->GetBoxSize();
	ItemDescriptionCanvasPanelSlot->SetSize(ItemDescriptionSize);

	// 获得物品描述组件在画布中的位置
	FVector2D ClampedPosition = UInv_WidgetUtils::GetClampedWidgetPosition(
		UInv_WidgetUtils::GetWidgetSize(Canvas),
		ItemDescriptionSize,
		UWidgetLayoutLibrary::GetMousePositionOnViewport(GetOwningPlayer())
	);
	// 设置物品描述组件在画布中的位置
	ItemDescriptionCanvasPanelSlot->SetPosition(ClampedPosition);


}


FInv_SlotAvailabilityResult UInv_SpatialInventory::HasRoomForItem(UInv_ItemComponent* ItemComponent) const
{
	switch (UInv_InventoryStatics::GetItemCategoryFromItemComp(ItemComponent))
	{
	case EInv_ItemCategory::Equippable:
		return Grid_Equippables->HasRoomForItem(ItemComponent);
		break;
	case EInv_ItemCategory::Consumable:
		return Grid_Consumables->HasRoomForItem(ItemComponent);
		break;
	case EInv_ItemCategory::Craftable:
		return Grid_Craftables->HasRoomForItem(ItemComponent);
		break;
	default:
		UE_LOG(LogInventory, Error, TEXT("物品组件没有有效的物品类型"));
		FInv_SlotAvailabilityResult();

	}

	FInv_SlotAvailabilityResult Result;
	Result.TotalRoomToFill = 1;

	return Result;
}

void UInv_SpatialInventory::OnItemHovered(UInv_InventoryItem* Item)
{
	// 获取物品的数据清单(Manifest)，包含物品的所有属性片段(Fragments)
	// 使用const引用避免不必要的拷贝
	const FInv_ItemManifest& Manifest = Item->GetItemManifest();

	// 获取物品描述UI组件
	// GetItemDescription()可能是创建或从池中获取描述组件的函数
	UInv_ItemDescription* DescriptionWidget = GetItemDescription();

	// 初始化时先隐藏描述组件
	// 使用Collapsed完全隐藏而非Hidden，节省渲染资源
	DescriptionWidget->SetVisibility(ESlateVisibility::Collapsed);

	// 清除之前可能存在的描述显示定时器
	// 防止多次悬停导致定时器堆积
	GetOwningPlayer()->GetWorldTimerManager().ClearTimer(DescriptionTimer);

	// 创建定时器委托，用于延迟显示物品描述
	FTimerDelegate DescriptionTimerDelegate;

	// 绑定Lambda函数到定时器委托
	// 捕获this指针、Manifest引用和DescriptionWidget指针
	DescriptionTimerDelegate.BindLambda([this, &Manifest, DescriptionWidget]()
		{
			// 当定时器触发时，将物品的所有属性片段同化到描述组件中
			// AssimilateInventoryFragments会遍历所有片段并应用到UI
			Manifest.AssimilateInventoryFragments(DescriptionWidget);

			// 设置描述组件为可见并可以交互
			// 使用HitTestInvisible而非Visible，使组件可交互但不会阻挡下层UI
			GetItemDescription()->SetVisibility(ESlateVisibility::HitTestInvisible);
		});

	// 设置定时器，延迟显示物品描述
	// 参数说明：
	// - DescriptionTimer: 定时器句柄
	// - DescriptionTimerDelegate: 要执行的委托
	// - DescriptionDelay: 延迟时间(秒)
	// - false: 不循环，只执行一次
	GetOwningPlayer()->GetWorldTimerManager().SetTimer(
		DescriptionTimer,
		DescriptionTimerDelegate,
		DescriptionDelay,
		false
	);
}

void UInv_SpatialInventory::OnItemUnhovered()
{
	GetItemDescription()->SetVisibility(ESlateVisibility::Collapsed);
	// 然后清除定时器
	GetOwningPlayer()->GetWorldTimerManager().ClearTimer(DescriptionTimer);
}


bool UInv_SpatialInventory::HasHoverItem() const
{
	if (Grid_Equippables->HasHoverItem()) return true;
	if (Grid_Consumables->HasHoverItem()) return true;
	if (Grid_Craftables->HasHoverItem()) return true;
	return false;
}

UInv_HoverItem* UInv_SpatialInventory::GetHoverItem() const
{
	// 优先从当前激活的背包中获取悬停物品
	if (!ActiveGrid.IsValid()) return nullptr;
	// 返回当前激活背包的悬停物品
	return ActiveGrid->GetHoverItem();
}

float UInv_SpatialInventory::GetTileSize() const
{
	return Grid_Equippables->GetTileSize();
}

UInv_ItemDescription* UInv_SpatialInventory::GetItemDescription()
{
	if (!IsValid(ItemDescription))
	{
		// 创建物品描述组件
		ItemDescription = CreateWidget<UInv_ItemDescription>(GetOwningPlayer(), ItemDescriptionClass);
		CanvasPanel->AddChild(ItemDescription);
	}
	return ItemDescription;
}

void UInv_SpatialInventory::ShowEquippables()
{
	SetActiveGrid(Grid_Equippables, Button_Equippables);

}

void UInv_SpatialInventory::ShowConsumables()
{
	SetActiveGrid(Grid_Consumables, Button_Consumables);
}

void UInv_SpatialInventory::ShowCraftables()
{
	SetActiveGrid(Grid_Craftables, Button_Craftables);
}

void UInv_SpatialInventory::SetActiveGrid(UInv_InventoryGrid* Grid, UButton* Button)
{
	// 当切换背包的时候,ActiveGrid是有效的,先隐藏掉当前背包的光标
	if (ActiveGrid.IsValid())
	{
		ActiveGrid->HideCursor();
		ActiveGrid->OnHide();
	}
	// 切换当前背包
	ActiveGrid = Grid;
	// 显示当前背包的光标
	if (ActiveGrid.IsValid()) ActiveGrid->ShowCursor();
	// 禁用这个按钮
	DisableButton(Button);

	// 选择这个 Grid 组件
	Switcher->SetActiveWidget(Grid);
}

void UInv_SpatialInventory::DisableButton(UButton* Button)
{
	// ​​启用指定的按钮交互功能​​
	Button_Equippables->SetIsEnabled(true);
	Button_Consumables->SetIsEnabled(true);
	Button_Craftables->SetIsEnabled(true);
	// 禁用掉当前点击的按钮
	Button->SetIsEnabled(false);
}

