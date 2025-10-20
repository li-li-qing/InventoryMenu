#include "InventoryManagement/Components/Inv_InventoryComponent.h"

#include "Widgets/Inventory/InventoryBase/Inv_InventoryBase.h"
#include "Net/UnrealNetwork.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Items/Fragments/Inv_ItemFragment.h"

/**
 * 拼图式背包组件的构造函数
 * 初始化成员变量，设置Tick、网络复制等属性
 */
UInv_InventoryComponent::UInv_InventoryComponent() : InventoryList(this) // 初始化成员列表
{ 
	// 禁用Tick以提高性能（库存系统不需要每帧更新）
	PrimaryComponentTick.bCanEverTick = false;
	// 启用网络复制（多人游戏必备）
	SetIsReplicatedByDefault(true);
	// 使用注册子对象列表进行复制（优化网络同步）
	bReplicateUsingRegisteredSubObjectList = true;
	// 初始化库存菜单状态为关闭
	bInventoryMenuOpen = false;
}

/**
 * 注册需要进行网络同步的属性
 * @param OutLifetimeProps - 用于收集需要同步的属性
 */
void UInv_InventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 注册InventoryList用于网络同步
	DOREPLIFETIME(ThisClass, InventoryList);
}

/**
 * 尝试向背包中添加物品
 * @param ItemComponent - 需要添加的物品组件
 */
void UInv_InventoryComponent::TryAddItem(UInv_ItemComponent* ItemComponent)
{
	// 检测是否有空间放物品，返回可用空间信息
	FInv_SlotAvailabilityResult Result = InventoryMenu->HasRoomForItem(ItemComponent);

	// 查找背包中是否已有同类型物品
	UInv_InventoryItem* FoundItem = InventoryList.FindFirstItemByType(ItemComponent->GetItemManifest().GetItemType());
	Result.Item = FoundItem;

	// 检查是否有可用空间（TotalRoomToFill == 0 表示没有空间可以放入）
	if (Result.TotalRoomToFill == 0)
	{
		// 如果没有可用空间，触发"库存已满"的广播事件
		NoRoomInInventory.Broadcast();
		return;
	}

	// 实际将物品添加到格子中
	if (Result.Item.IsValid() && Result.bStackable)
	{

		// 背包已有该物品且可堆叠，直接增加堆叠数量
		OnStackChanged.Broadcast(Result);
		Server_AddStacksToItem(ItemComponent, Result.TotalRoomToFill, Result.Remainder);
	}
	else if(Result.TotalRoomToFill > 0)
	{
		// 背包没有该物品或不可堆叠，为新物品创建新格子
		Server_AddNewItem(ItemComponent, Result.bStackable ? Result.TotalRoomToFill : 0);
	}
}

/**
 * 服务器端：为背包添加新物品
 * @param ItemComponent - 需要添加的物品组件
 * @param StackCount - 堆叠数量
 */
void UInv_InventoryComponent::Server_AddNewItem_Implementation(UInv_ItemComponent* ItemComponent, int32 StackCount)
{
	// 调用库存列表的AddEntry函数添加新物品
	// AddEntry会处理物品实例的创建和网络复制注册
	UInv_InventoryItem* NewItem = InventoryList.AddEntry(ItemComponent);
	NewItem->SetTotalStackCount(StackCount);

	// 特殊处理监听服务器(Listen Server)和单机模式(Standalone)的情况
	// 因为这些模式下服务端和客户端是同一个实例
	if (GetOwner()->GetNetMode() == NM_ListenServer || GetOwner()->GetNetMode() == NM_Standalone)
	{
		// 立即触发物品添加事件（不需要等待网络复制）
		OnItemAdded.Broadcast(NewItem);
	}
	// 调用物品的拾取逻辑
	ItemComponent->PickedUp();
}

/**
 * 服务器端：为已有物品增加堆叠数量
 * @param ItemComponent - 需要添加的物品组件
 * @param StackCount - 增加的堆叠数量
 * @param Remainder - 剩余未能添加的堆叠数量
 */
void UInv_InventoryComponent::Server_AddStacksToItem_Implementation(UInv_ItemComponent* ItemComponent, int32 StackCount, int32 Remainder)
{
	// 获取物品类型标签，如果ItemComponent无效则使用空标签
	const FGameplayTag ItemType = IsValid(ItemComponent) ? ItemComponent->GetItemManifest().GetItemType() : FGameplayTag::EmptyTag;
	// 在库存列表中查找第一个匹配该类型的物品
	UInv_InventoryItem* Item = InventoryList.FindFirstItemByType(ItemType);
	if(!IsValid(Item))
	{
		// 如果没有找到物品,直接返回
		return;
	}

	// 增加物品的堆叠数量
	Item->SetTotalStackCount(Item->GetTotalStackCount() + StackCount);

	if (Remainder == 0)
	{
		// 物品已完全添加，调用拾取逻辑
		ItemComponent->PickedUp();
	}
	else if (FInv_StackableFragment* StackableFragment = ItemComponent->GetItemManifest().GetFragmentOfTypeMutable<FInv_StackableFragment>())
	{
		// 更新剩余堆叠数量
		StackableFragment->SetStackCount(Remainder);
	}
}

void UInv_InventoryComponent::Server_DropItem_Implementation(UInv_InventoryItem* Item, int32 StackCount)
{
	// 新的堆叠数量 = 得到这个物品的最大堆叠数量 - 要掉落的堆叠数量
	const int32 NewStackCount = Item->GetTotalStackCount() - StackCount;
	if(NewStackCount <= 0)
	{
		// 如果新的堆叠数量小于等于0,则直接从背包中移除这个物品
		InventoryList.RemoveEntry(Item);
	}
	else
	{
		// 否则,更新物品的堆叠数量
		Item->SetTotalStackCount(NewStackCount);
	}

	// 生成一个掉落物品 在世界中显示
	SpawnDroppedItem(Item, StackCount);
}

void UInv_InventoryComponent::Server_ConsumeItem_Implementation(UInv_InventoryItem* Item)
{
	const int32 NewStackCount = Item->GetTotalStackCount() - 1;
	if(NewStackCount <= 0)
	{
		// 如果新的堆叠数量小于等于0,则直接从背包中移除这个物品
		InventoryList.RemoveEntry(Item);
	}
	else
	{
		// 否则,更新物品的堆叠数量
		Item->SetTotalStackCount(NewStackCount);
	}

	// 调用消耗片段中的逻辑
	if(FInv_ConsumableFragment* ConsumeableFragment = Item->GetItemManifestMutable().GetFragmentOfTypeMutable<FInv_ConsumableFragment>())
	{
		ConsumeableFragment->OnConsume(OwningController.Get());
	}
}

void UInv_InventoryComponent::Server_EquipSlotClicked_Implementation(UInv_InventoryItem* ItemToEquip, UInv_InventoryItem* ItemToUnequip)
{
	Multicast_EquipSlotClicked(ItemToEquip, ItemToUnequip);
}

void UInv_InventoryComponent::Multicast_EquipSlotClicked_Implementation(UInv_InventoryItem* ItemToEquip, UInv_InventoryItem* ItemToUnequip)
{
	OnItemEquipped.Broadcast(ItemToEquip);
	OnItemUnequipped.Broadcast(ItemToUnequip);
}

void UInv_InventoryComponent::SpawnDroppedItem(UInv_InventoryItem* Item, int32 StackCount)
{
	// 获取拥有该库存组件的控制器所控制的Pawn（玩家角色）
	const APawn* OwningPawn = OwningController->GetPawn();
	if (!IsValid(OwningPawn)) return; // 安全检查：确保Pawn有效
	// 获取玩家当前的向前向量（即玩家面朝的方向）
	FVector RotatedForward = OwningPawn->GetActorForwardVector();
	// 在玩家前方随机角度范围内旋转这个向前向量
	// FMath::FRandRange: 在DropSpawnAngleMin和DropSpawnAngleMax之间生成一个随机角度
	// RotateAngleAxis: 绕垂直轴(Y 轴)旋转向量
	RotatedForward = RotatedForward.RotateAngleAxis(FMath::FRandRange(DropSpawnAngleMin, DropSpawnAngleMax), FVector::UpVector);
	// 计算物品生成位置：
    // 1. 从玩家当前位置开始
    // 2. 沿着旋转后的方向向量移动
    // 3. 移动距离在DropSpawnDistanceMin和DropSpawnDistanceMax之间随机
	FVector SpawnLocation = OwningPawn->GetActorLocation() + RotatedForward * FMath::FRandRange(DropSpawnDistanceMin, DropSpawnDistanceMax);
	// 调整生成位置的Z轴高度（降低一定高度）
	SpawnLocation.Z -= RelativeSpawnElevation;
	// 设置物品生成时的旋转角度为零（不旋转）
	const FRotator SpawnRotaton = FRotator::ZeroRotator;

	// 获取物品的可变清单（用于修改物品数据）
	FInv_ItemManifest& ItemManifest = Item->GetItemManifestMutable();
	 
	// 尝试获取物品的可堆叠片段（如果物品支持堆叠）
	if (FInv_StackableFragment* StackableFragment = ItemManifest.GetFragmentOfTypeMutable<FInv_StackableFragment>())
	{
		// 设置物品的堆叠数量
		StackableFragment->SetStackCount(StackCount);
	}

	// 生成可拾取的物品Actor
	ItemManifest.SpawnPickupActor(this, SpawnLocation, SpawnRotaton);
}

/**
 * 切换背包菜单的显示/隐藏状态
 */
void UInv_InventoryComponent::ToggleInventoryMenu()
{
	if (bInventoryMenuOpen)
	{
		// 关闭背包
		CloseInventoryMenu();
	}
	else
	{
		// 打开背包
		OpenInventoryMenu();
	}
	OnInventoryMenuToggled.Broadcast(bInventoryMenuOpen);
}

/**
 * 添加需要网络同步的子对象
 * @param SubObj - 需要同步的子对象
 */
void UInv_InventoryComponent::AddRepSubObj(UObject* SubObj)
{
	// 检查是否使用注册子对象列表、组件是否准备好复制、子对象是否有效
	if (IsUsingRegisteredSubObjectList() && IsReadyForReplication() && IsValid(SubObj))
	{
		// 将有效的子对象添加到复制列表
		AddReplicatedSubObject(SubObj);
	}
}

/**
 * 组件开始时调用，初始化背包
 */
void UInv_InventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	// 构建背包
	ConstructInventory();
}

/**
 * 构建背包UI和相关逻辑
 */
void UInv_InventoryComponent::ConstructInventory()
{
	// 获取到当前拥有的Controller
	OwningController = Cast<APlayerController>(GetOwner());
	checkf(OwningController.IsValid(), TEXT("InventoryComponent shoud have a Player Controller as Owner \\ InventoryComponent 应该被Player Controller 所拥有"));
	// 如果拥有的控制器不是本地控制器,直接返回
	if (!OwningController->IsLocalController()) return;

	// 创建 Widget 实例
	InventoryMenu = CreateWidget<UInv_InventoryBase>(
		OwningController.Get(),  // 使用弱指针解引用获取 PlayerController
		InventoryMenuClass       // 背包 的蓝图类
	);

	// 将背包添加到视口
	InventoryMenu->AddToViewport();

	// 当背包构建完成后,先关闭掉背包
	CloseInventoryMenu();
}

/**
 * 打开背包菜单，切换输入模式为游戏+UI，显示鼠标
 */
void UInv_InventoryComponent::OpenInventoryMenu()
{
	// 如果背包菜单为空直接返回
	if (!IsValid(InventoryMenu)) return;

	// 设置背包菜单为可见
	InventoryMenu->SetVisibility(ESlateVisibility::Visible);
	// 设置背包的状态为打开
	bInventoryMenuOpen = true;

	// 如果角色控制器为空直接返回
	if (!OwningController.IsValid()) return; 

	// 创建一个游戏+UI的输入模式结构体
	FInputModeGameAndUI InputMode;

	// 设置游戏模式为 游戏 + UI
	OwningController->SetInputMode(InputMode); 
	// 设置鼠标出现
	OwningController->SetShowMouseCursor(true);
}

/**
 * 关闭背包菜单，切换输入模式为仅游戏，隐藏鼠标
 */
void UInv_InventoryComponent::CloseInventoryMenu()
{
	// 如果背包菜单为空直接返回
	if (!IsValid(InventoryMenu)) return;

	// 设置背包菜单为不可见（Collapsed: 不可见且不占用布局空间）
	InventoryMenu->SetVisibility(ESlateVisibility::Collapsed);
	// 设置背包的状态为关闭
	bInventoryMenuOpen = false;

	// 如果角色控制器为空直接返回
	if (!OwningController.IsValid())return;

	// 创建一个仅游戏的输入模式结构体
	FInputModeGameOnly InputMode;
	// 设置游戏模式为仅游戏
	OwningController->SetInputMode(InputMode);
	// 隐藏鼠标
	OwningController->SetShowMouseCursor(false);
}
