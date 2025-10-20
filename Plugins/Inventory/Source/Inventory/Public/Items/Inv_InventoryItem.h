// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
// 包含UObject基类
#include "UObject/Object.h"
// 包含物品清单定义
#include "Items/Manifest/Inv_ItemManifest.h"

#include "Inv_InventoryItem.generated.h"


struct FInv_ItemManifest;
class UInv_InventoryItem;
/**
 * 功能：基础库存物品类
 * 用途：作为所有可放入库存物品的基类
 */
UCLASS()
class INVENTORY_API UInv_InventoryItem : public UObject
{
	GENERATED_BODY()
	
public:
	/**
	 * 网络复制属性声明
	 * @param OutLifetimeProps 生命周期属性数组
	 */
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps)const  override;

	//	网络复制白名单​
	//	决定该UObject是否可以被：
	//	复制到远程客户端
	//	作为RPC参数传递
	//	通过bReplicateUsingRegisteredSubObjectList管理
	virtual bool IsSupportedForNetworking() const override { return true; }

	/**
     * 设置物品清单
     * @param Manifest 要设置的基础物品数据
     */
	void SetItemManifest(const FInv_ItemManifest& Manifest);

	// 用于安全访问 ItemManifest 数据的关键方法 (获得项目清单)
	const FInv_ItemManifest& GetItemManifest() const { return ItemManifest.Get<FInv_ItemManifest>(); }
	// 根据情况获取可变项目清单
	FInv_ItemManifest& GetItemManifestMutable() { return ItemManifest.GetMutable<FInv_ItemManifest>(); }

	/**
	* 判断该物品是否可堆叠
	* @return true 表示可堆叠，false 表示不可堆叠
	*/
	bool IsStackable() const;

	/**
	 * @brief 判断该物品是否是消耗品
	 * @return bool
	 */
	bool IsConsumable()const;

	// 获取最大堆叠数量
	int GetTotalStackCount()const { return TotalStackCount; }
	// 设置最大堆叠数量
	void SetTotalStackCount(int32 Count) { TotalStackCount = Count; }

private:


	/**
	 * 物品基础数据（实例化结构体）
	 * - VisibleAnywhere：在所有编辑场合可见但不可编辑
	 * - BaseStruct ：指定基础结构体类型（需完整路径）
	 * - Replicated ：支持网络同步
	 */
	UPROPERTY(VisibleAnywhere,meta = (BaseStruct = "/Script/Inventory.Inv_ItemMnifest"),Replicated)
	FInstancedStruct ItemManifest;

	// 追踪总堆栈
	UPROPERTY(Replicated)
	int32 TotalStackCount{ 0 };

};

/**
 * @brief 模板函数：从物品实例中获取指定类型的Fragment数据
 *
 * @tparam FragmentType 要获取的Fragment类型（必须是FInv_ItemFragment的派生类）
 * @param Item 要查询的物品实例指针
 * @param Tag 要匹配的GameplayTag标签
 * @return 找到的Fragment指针，未找到返回nullptr
 *
 * 功能说明：
 * 1. 提供类型安全的Fragment查询接口
 * 2. 通过GameplayTag精确匹配特定Fragment
 * 3. 作为物品系统的核心数据访问接口
 *
 * 调用流程：
 * Item -> Manifest -> Fragments -> 按类型和标签筛选
 */
template <typename FragmentType>
const FragmentType* GetFragment(const UInv_InventoryItem* Item, const FGameplayTag& Tag)
{
	// 安全检查：确保物品实例有效
	if (!IsValid(Item)) return nullptr;
	// 从物品获取清单数据
	const FInv_ItemManifest& Manifest = Item->GetItemManifest();

	// 委托给清单的查找方法
	return Manifest.GetFragmentOfTypeWithTag<FragmentType>(Tag);
}