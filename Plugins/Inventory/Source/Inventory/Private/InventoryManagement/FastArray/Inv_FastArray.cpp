// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryManagement/FastArray/Inv_FastArray.h"
#include "Items/Inv_InventoryItem.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Components/Inv_ItemComponent.h"

TArray<UInv_InventoryItem*> FInv_InventoryFastArray::GetAllItems() const
{
	// 创建返回数组
	TArray<UInv_InventoryItem*> Results;
	// 预分配内存（优化性能）
	Results.Reserve(Entries.Num());
	// 遍历所有条目
	for (const auto& Entry : Entries)
	{
		// 跳过无效物品（防止野指针）
		if (!IsValid(Entry.Item)) continue;
		// 添加有效物品到结果数组
		Results.Add(Entry.Item);
	}
	return Results;  // 返回拷贝的数组
}


void FInv_InventoryFastArray::PreReplicatedRemove(const TArrayView<int32>& RemovedIndices, int32 FinalSize)
{
	// 获取并验证所属库存组件
	// 使用Cast确保类型安全，IsValid检查组件是否未被垃圾回收
	UInv_InventoryComponent* IC = Cast<UInv_InventoryComponent>(OwnerComponent);
	if (!IsValid(IC)) return;

	// 遍历所有需要移除的索引
	// 注意：此时 Entries 尚未被修改，可以安全访问待移除数据 (因为是在删除之前调用的这个函数,所以要删除的物品是还在的)
	for (int32 Index : RemovedIndices)
	{
		// 3. 广播物品移除事件
		// 注意：不检查Entries[Index].Item 的有效性，因为：
		// - FastArraySerializer会保证索引有效性
		// - 即使Item为nullptr也应通知系统有数据移除
		IC->OnItemRemoved.Broadcast(Entries[Index].Item);
	}

}

void FInv_InventoryFastArray::PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize)
{
	// 在网络同步添加物品后触发，用于处理新增物品的逻辑

	// 安全获取 仓库 组件实例
	UInv_InventoryComponent* IC = Cast<UInv_InventoryComponent>(OwnerComponent);
	if (!IsValid(IC)) return;

	// 遍历新增物品索引
	for (int32 Index : AddedIndices)
	{
		// 确保条目有效后广播事件
 		IC->OnItemAdded.Broadcast(Entries[Index].Item);
	}
}

UInv_InventoryItem* FInv_InventoryFastArray::AddEntry(UInv_ItemComponent* ItemComponent)
{
	// 检查所有者组件有效性
	check(OwnerComponent);
	// 获取拥有者Actor
	AActor* OwningActor = OwnerComponent->GetOwner();
	// 确保在服务端执行
	check(OwningActor->HasAuthority());

	// 尝试转换为库存组件
	UInv_InventoryComponent* IC = Cast<UInv_InventoryComponent>(OwnerComponent);
	// 转换失败则返回空指针
	if (!IsValid(IC)) return nullptr;
	// 在数组中创建新条目并获取引用
	FInv_InventoryEntry& NewEntry = Entries.AddDefaulted_GetRef();
	// 从物品组件获取清单并生成物品实例
	NewEntry.Item = ItemComponent->GetItemManifest().Manifest(OwningActor);
	// 将新创建的子物品对象添加到网络复制系统
   // 这样客户端会自动获取这个物品的复制
	IC->AddRepSubObj(NewEntry.Item);
	// 标记这个条目为"脏"(已修改)，确保会被复制到客户端
	MarkItemDirty(NewEntry);

	// 返回生成的物品实例
	return NewEntry.Item;
}

UInv_InventoryItem* FInv_InventoryFastArray::AddEntry(UInv_InventoryItem* Item)
{
	// 检查OwnerComponent是否有效(非空)
	check(OwnerComponent);
	// 获取拥有该组件的Actor
	AActor* OwningActor = OwnerComponent->GetOwner();
	// 检查当前是否在服务端(有权限)执行
	check(OwningActor->HasAuthority());

	// 在Entries数组中添加一个默认构造的条目,并获取其引用
	FInv_InventoryEntry& NewEntry = Entries.AddDefaulted_GetRef();

	// 设置新条目的Item为传入的物品
	NewEntry.Item = Item;

	// 标记该条目为"脏"(已修改),以便网络同步
	// MarkItemDirty 是 UE 的网络同步系统的一部分，用于标记某个条目已被修改，需要同步到客户端。
	/*
		UE 的 FastArraySerializer（快速数组序列化）用于高效同步数组数据（如物品栏、技能列表等）。
		默认情况下，UE ​不会自动检测数组内的变化，必须手动调用 MarkItemDirty()告诉引擎：
		“这个条目被修改了，下次网络更新时要同步它！”*/
	MarkItemDirty(NewEntry);
	// 返回添加的物品
	return Item;


}

void FInv_InventoryFastArray::RemoveEntry(UInv_InventoryItem* Item)
{
	/* 从快速数组（FInv_InventoryFastArray）中移除指定的物品（Item）​，并确保这个变更能正确同步到客户端 */

	// 遍历数组中的所有条目
	// CreateIterator  迭代器能安全删除当前元素，并自动调整后续遍历逻辑
	for (auto EntryIt = Entries.CreateIterator(); EntryIt; EntryIt++)
	{
		// 获取当前条目的引用
		FInv_InventoryEntry& Entry = *EntryIt;
		// 检查当前条目是否匹配要删除的物品
		if (Entry.Item == Item)
		{
			// 删除当前条目
			EntryIt.RemoveCurrent();
			// 标记整个数组为“脏”（已修改），以便同步
			MarkArrayDirty();
		}
	}
}

UInv_InventoryItem* FInv_InventoryFastArray::FindFirstItemByType(const FGameplayTag& ItemType)
{
	auto* FoundItem = Entries.FindByPredicate([ItemType = ItemType](const FInv_InventoryEntry& Entry)
	{
		return IsValid(Entry.Item) && Entry.Item->GetItemManifest().GetItemType().MatchesTagExact(ItemType);
	});

	return FoundItem ? FoundItem->Item : nullptr;
}

