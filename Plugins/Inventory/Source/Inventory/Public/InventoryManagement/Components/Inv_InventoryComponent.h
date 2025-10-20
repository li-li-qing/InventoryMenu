// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventoryManagement/FastArray/Inv_FastArray.h"
#include "Inv_InventoryComponent.generated.h"

class UInv_InventoryBase;
class UInv_InventoryItem;
struct FInv_InventoryFastArray;
// 当物品删除或者增加的时候广播
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FInventoryItemChange, UInv_InventoryItem*, Item);

// 当背包没有空间的时候广播
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNoRoomInInventory);

// 当物品堆叠数量改变的时候广播
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FStackChange, const FInv_SlotAvailabilityResult&, Result);

// 当物品装备状态改变的时候广播
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FItemEquipStatusChanged, UInv_InventoryItem*, Item);

// 当切换菜单的时候调用
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FInventoryMenuToggled, bool, bOpen);


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent),Blueprintable ) // Blueprintable 让编辑器里面可以选择这个类创建蓝图
class INVENTORY_API UInv_InventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UInv_InventoryComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps)const override;
	// 尝试添加物品到背包中.因为有可能会出现背包满的情况,所以要尝试,而不是直接添加进去
	// BlueprintAuthorityOnly:添加背包的操作要由服务器来执行
	UFUNCTION(BlueprintCallable,BlueprintAuthorityOnly,Category = "Inventory")
	void TryAddItem(UInv_ItemComponent* ItemComponent);

	/**
	 * @brief 服务端RPC函数，用于向库存中添加新物品
	 * @param ItemComponent 要添加的物品组件，包含物品配置数据
	 * @param StackCount 物品的堆叠数量
	 *
	 * 这是一个只能在服务端执行的函数，客户端调用会通过RPC转发到服务asas端。
	 * 函数会通过库存列表(InventoryList)添加新物品条目。
	 * 注意：实际物品实例由AddEntry函数创建并管理。
	 */
	UFUNCTION(Server,Reliable)
	void Server_AddNewItem(UInv_ItemComponent* ItemComponent,int32 StackCount);

	/**
	 * 服务端RPC：向已有物品追加堆叠数量
	 * @param ItemComponent 目标物品组件
	 * @param StackCount 要增加的堆叠数
	 * @param Remainder 添加后剩余无法放入的数量（输出参数）
	 * 同步特性：
	 *   - 客户端预测时可先本地修改，服务端最终裁决
	 *   - Remainder 参数会自动从服务端复制回客户端
	 */
	UFUNCTION(Server,Reliable)
	
	void Server_AddStacksToItem(UInv_ItemComponent* ItemComponent,int32 StackCount,int32 Remainder);

	/**
	 * @brief 服务器端RPC函数，掉落指定物品
	 * @param UInv_InventoryItem * Item 要掉落的物品实例
	 * @param int32 StackCount 要掉落的堆叠数量
	 * @return void
	 */
	UFUNCTION(Server, Reliable)
	void Server_DropItem(UInv_InventoryItem* Item,int32 StackCount);

	
	/**
	 * @brief 服务器端RPC函数，消耗指定物品
	 * @param UInv_InventoryItem * Item 要消耗的物品实例
	 * @return void
	 */
	UFUNCTION(Server, Reliable)
	void Server_ConsumeItem(UInv_InventoryItem* Item);

	
	/**
	 * @brief 服务器端RPC函数，处理装备栏物品的点击事件
	 * @param UInv_InventoryItem * ItemToEquip 装备的物品
	 * @param UInv_InventoryItem * ItemToUnequip 卸下的物品
	 * @return void
	 */
	UFUNCTION(Server,Reliable)
	void Server_EquipSlotClicked(UInv_InventoryItem* ItemToEquip,UInv_InventoryItem* ItemToUnequip);

	/**
	 * @brief 多播RPC函数，通知所有客户端装备栏物品的点击事件
	 * @param UInv_InventoryItem * ItemToEquip
	 * @param UInv_InventoryItem * ItemToUnequip
	 * @return void
	 */
	UFUNCTION(NetMulticast,Reliable)
	void Multicast_EquipSlotClicked(UInv_InventoryItem* ItemToEquip, UInv_InventoryItem* ItemToUnequip);

	// 切换背包菜单
	void ToggleInventoryMenu();
	
	// 添加需要复制的子对象
	void AddRepSubObj(UObject* SubObj);

	/**
	 * @brief 生成掉落的物品
	 * @param UInv_InventoryItem * Item 物品的实例
	 * @param int32 StackCount 堆叠数量
	 * @return void
	 */
	void SpawnDroppedItem(UInv_InventoryItem* Item, int32 StackCount);

	/**
	 * @brief 获得当前的背包菜单实例
	 * @return UInv_InventoryBase*
	 */
	UInv_InventoryBase* GetInventoryMenu()const { return InventoryMenu; }
	/**
	 * @brief 菜单是否打开
	 * @return 
	 */
	bool IsMenuOpen()const {return bInventoryMenuOpen;}
	// 物品添加 事件
	FInventoryItemChange OnItemAdded;
	// 物品移除 事件
	FInventoryItemChange OnItemRemoved;
	// 当背包没有空间的时候 事件
	FNoRoomInInventory NoRoomInInventory;

	// 当物品堆叠数量改变的时候 事件
	FStackChange OnStackChanged;

	// 当装备的物品改变的时候 事件
	FItemEquipStatusChanged OnItemEquipped;
	// 当卸下的物品改变的时候 事件
	FItemEquipStatusChanged OnItemUnequipped;

	// 当切换菜单的时候调用
	FInventoryMenuToggled OnInventoryMenuToggled;


protected:
	virtual void BeginPlay() override;

private:
	// 构建背包系统
	void ConstructInventory();

	// 快速数组序列化
	UPROPERTY(Replicated)
	FInv_InventoryFastArray InventoryList;

	// 当前拥有的控制器
	TWeakObjectPtr<APlayerController> OwningController;
	
	//  背包 的实例
	UPROPERTY()
	TObjectPtr<UInv_InventoryBase> InventoryMenu;

	//  背包 的类
	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UInv_InventoryBase> InventoryMenuClass;

	// 背包的状态 (是否打开)
	bool bInventoryMenuOpen;
	// 打开背包
	void OpenInventoryMenu();
	// 关闭背包
	void CloseInventoryMenu();

	// 丢弃物品时生成物品的最小角度
	UPROPERTY(EditAnywhere,Category = "Inventory")
	float DropSpawnAngleMin = -85.f;

	// 丢弃物品时生成物品的最大角度
	UPROPERTY(EditAnywhere,Category = "Inventory")
	float DropSpawnAngleMax = 85.f;
	// 丢弃物品时生成物品的最小距离
	UPROPERTY(EditAnywhere,Category = "Inventory")
	float DropSpawnDistanceMin = 50.f;
	// 丢弃物品时生成物品的最大距离
	UPROPERTY(EditAnywhere,Category = "Inventory")
	float DropSpawnDistanceMax = 125.f;
	// 丢弃物品相对于角色的高度
	UPROPERTY(EditAnywhere, Category = "Inventory")
	float RelativeSpawnElevation = 70.f;
};
