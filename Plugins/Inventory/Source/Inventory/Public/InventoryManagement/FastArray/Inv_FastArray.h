// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Net/Serialization/FastArraySerializer.h"	// 网络序列化系统
#include "Inv_FastArray.generated.h"

class UInv_InventoryComponent; // 背包组件
class UInv_InventoryItem;	// 物品类型
class UInv_ItemComponent;	// 物品类型组件

struct FGameplayTag;
/**
 *  用于专门为网络同步和属性复制优化设计。游戏开发中处理频繁变化数据
 */


 /**
  * 仓库条目结构体，表示背包中的单个物品槽位
  * 继承自 FFastArraySerializerItem 以获得增量同步能力
  */
USTRUCT(BlueprintType)
struct FInv_InventoryEntry : public FFastArraySerializerItem
{
	GENERATED_BODY()

public:
	
	FInv_InventoryEntry() {}

	// 实际物品对象
	UPROPERTY()
	TObjectPtr<UInv_InventoryItem> Item = nullptr;

private:

	// 友元声明，允许 FInv_InventoryArray 和 UInv_InventoryComponent 访问私有成员
	friend struct FInv_InventoryArray;
	friend UInv_InventoryComponent;

	
};


/**
 * 仓库物品列表结构体
 * 继承自 FFastArraySerializer 以实现高效的网络同步
 */
USTRUCT(BlueprintType)
struct FInv_InventoryFastArray : public FFastArraySerializer  // 继承高效同步基类
{
	GENERATED_BODY()

public:
	FInv_InventoryFastArray() : OwnerComponent(nullptr) {}
	// 带参数的构造函数
	FInv_InventoryFastArray(UActorComponent* InOwnerComponent) : OwnerComponent(InOwnerComponent) {}

	// 获取所有物品的便捷方法
	TArray<UInv_InventoryItem*>GetAllItems()const;

	// 调用 FFastArraySerializer 自己的 添加 删除方法
	// 当我们从数组中删除一个物品之前,它会自动调用这个东西来处理 
	// 此函数会在网络同步的预处理阶段被自动调用
	void PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize);

	// 当我们从数组中添加一个物品之后,它会自动调用这个东西来处理 
	void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);

	// 网络同步的核心函数
	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParams)
	{
		return FastArrayDeltaSerialize<FInv_InventoryEntry, FInv_InventoryFastArray>(Entries, DeltaParams, *this);
	}

	// 添加物品（通过组件创建新物品）
	UInv_InventoryItem* AddEntry(UInv_ItemComponent* ItemComponent);

	// 添加已有物品到库存
	UInv_InventoryItem* AddEntry(UInv_InventoryItem* Item);

	// 从库存移除物品
	void RemoveEntry(UInv_InventoryItem* Item);

	// 根据物品类型标签查找第一个匹配的物品
	UInv_InventoryItem* FindFirstItemByType(const FGameplayTag& ItemType);


private:
	// 友元声明，仅允许 UInv_InventoryComponent 访问私有成员
	friend UInv_InventoryComponent;

	// 实际存储的物品条目数组
	// 标记为可网络复制的属性
	UPROPERTY()
	TArray<FInv_InventoryEntry> Entries;

	// 所属组件指针（通常是 UInv_InventoryComponent）
   // NotReplicated 表示不参与网络同步
	UPROPERTY(NotReplicated)
	TObjectPtr<UActorComponent> OwnerComponent;
};

// 这个 TStructOpsTypeTraits 模板特化是 ​UE 网络同步系统的核心配置，专门用于启用 FInv_InventoryFastArray 结构体的增量序列化功能
/*
* 核心的几个东西
* // 三者缺一不可
	class FInv_InventoryFastArray : public FFastArraySerializer {...
	bool NetDeltaSerialize(...) {...
	template<> TStructOpsTypeTraits<...> { WithNetDeltaSerializer = true };
*/
template<>
struct TStructOpsTypeTraits<FInv_InventoryFastArray> : public TStructOpsTypeTraitsBase2<FInv_InventoryFastArray>
{
	/*激活网络增量序列化​
		通过设置 WithNetDeltaSerializer = true ,告诉 UE 引擎：

		•
		此结构体需要使用 NetDeltaSerialize 方法进行同步
		•
		仅同步变化的部分（而非完整数据）*/
	enum { WithNetDeltaSerializer = true };
};