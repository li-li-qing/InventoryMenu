#pragma once

/*
 * 文件说明:
 * 本文件定义了 FInv_ItemManifest 结构体, 用于描述和管理物品的清单数据。
 *
 * 功能总结:
 * 1. 物品分类与类型管理：
 *    - 通过 ItemCategory 字段标识物品的分类（如装备、消耗品等），便于系统对物品进行分组和逻辑处理。
 *    - 通过 ItemType 字段（FGameplayTag）标识物品的具体类型，支持灵活的标签系统，便于扩展和查询。
 * 2. 片段化扩展机制：
 *    - Fragments 字段存储一组 TInstancedStruct<FInv_ItemFragment>，每个片段可描述物品的某一方面属性（如耐久、附加效果等）。
 *    - 支持通过类型和标签灵活查询片段，实现物品属性的模块化、可扩展和复用。
 *    - 片段查询接口支持只查类型、查类型+标签、可变/只读等多种方式。
 * 3. 物品实例生成：
 *    - Manifest 方法可根据清单数据动态生成物品实例（UInv_InventoryItem），便于运行时创建和管理物品对象。
 * 4. 适用场景：
 *    - 背包、道具、装备等系统，支持复杂物品属性的组合、查询与运行时实例化。
 *
 * 主要接口说明:
 * - UInv_InventoryItem* Manifest(UObject* NewOuter): 生成物品实例。
 * - EInv_ItemCategory GetItemCategory() const: 获取物品分类。
 * - FGameplayTag GetItemType() const: 获取物品类型标签。
 * - template<typename T> const T* GetFragmentOfTypeWithTag(const FGameplayTag& FragmentTag) const: 查询指定类型且标签完全匹配的片段。
 * - template<typename T> const T* GetFragmentOfType() const: 查询指定类型的片段（不关心标签）。
 * - template<typename T> T* GetFragmentOfTypeMutable(): 查询指定类型的可变片段。
 */

#include "CoreMinimal.h"
#include "Types/Inv_GridTypes.h"
#include "StructUtils/InstancedStruct.h"
#include "GameplayTagContainer.h"
#include "Inv_ItemManifest.generated.h"

class UInv_InventoryItem;
struct FInv_ItemFragment;
class UInv_CompositeBase;
/**
 * 物品清单结构体
 * 用途: 用于生成和管理物品实例, 支持片段化扩展
 * INVENTORY_API: 标记该结构体可被其他模块访问
 */
USTRUCT(BlueprintType)
struct INVENTORY_API FInv_ItemManifest
{
	GENERATED_BODY()

public:
	/**
	 * @brief 获取物品的可修改片段数组
	 * @return TArray<TInstancedStruct<FInv_ItemFragment>>  包含物品所有片段的可修改数组
	 */
	TArray<TInstancedStruct<FInv_ItemFragment>>&GetFragmentsMutable() { return Fragments; }

	/**
  * 创建物品实例
  * @param NewOuter 物品的外层对象
  * @return 新创建的物品实例指针
  */
	UInv_InventoryItem* Manifest(UObject* NewOuter);

	/**
  * 获取物品分类
  * @return 物品分类枚举值
  */
	EInv_ItemCategory GetItemCategory() const { return ItemCategory; }

	/**
	  * 获取物品类型标签
	  * @return 物品类型的 GameplayTag
	  */
	FGameplayTag GetItemType() const { return ItemType; }

	/**
	 * @brief 将库存物品片段(Fragment)同化(Assimilate)到指定的UI组件(Composite)中
	 * @param UInv_CompositeBase * Composite 要应用Fragment的UI组件指针
	 * @return void
	 */
	 void AssimilateInventoryFragments(UInv_CompositeBase* Composite) const ;

	/**
	  * 查询指定类型且标签完全匹配的片段
	  * @tparam T 片段类型(需继承自FInv_ItemFragment)
	  * @param FragmentTag 需要匹配的片段标签
	  * @return 匹配的片段指针, 未找到返回nullptr
	  */
	template<typename T>  requires std::derived_from<T, FInv_ItemFragment>
	const T* GetFragmentOfTypeWithTag(const FGameplayTag& FragmentTag) const;

	/**
  * 查询指定类型的片段(不关心标签)
  * @tparam T 片段类型(需继承自FInv_ItemFragment)
  * @return 匹配的片段指针, 未找到返回nullptr
  */
	template<typename T>  requires std::derived_from<T, FInv_ItemFragment>
	const T* GetFragmentOfType() const;

	/**
  * 查询指定类型的可变片段(不关心标签)
  * @tparam T 片段类型(需继承自FInv_ItemFragment)
  * @return 匹配的片段指针, 未找到返回nullptr
  */
	template<typename T>  requires std::derived_from<T, FInv_ItemFragment>
	T* GetFragmentOfTypeMutable();


	/**
	 * @brief 这是一个模板函数声明，用于获取所有指定类型的Fragment  模板参数T必须派生自FInv_ItemFragment
	 * @return  TArray<const T*> - 包含所有找到的T类型Fragment的常量指针数组
	 */
	template<typename T>  requires std::derived_from<T, FInv_ItemFragment>
	TArray<const T*> GetAllFragmentOfType() const;

	/**
	 * @brief 生成可以拾取的物品实例
	 * @param UObject * WorldContextObject 上下文对象, 用于获取世界信息
	 * @param const FVector & SpawnLocation 生成位置
	 * @param const FRotator & SpawnRotation 生成旋转
	 * @return void
	 */
	void SpawnPickupActor(UObject* WorldContextObject, const FVector& SpawnLocation, const FRotator& SpawnRotation);



private:
	/**
  * 片段列表, 存储所有与该物品相关的片段数据
  * meta = (ExcludeBaseStruct): 禁止直接添加基类FInv_ItemFragment实例
  */
	UPROPERTY(EditAnywhere, Category = "Inventory", meta = (ExcludeBaseStruct))
	TArray<TInstancedStruct<FInv_ItemFragment>> Fragments;

	/**
  * 物品分类
  * EditAnywhere: 可在编辑器任意位置编辑
  * Category: 在编辑器中的"Inventory"分类下显示
  */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	EInv_ItemCategory ItemCategory{ EInv_ItemCategory::None };

	/**
  * 物品类型标签
  */
	UPROPERTY(EditAnywhere, Category = "Inventory", meta = (Categories = "GameItems"))
	FGameplayTag ItemType;

	// 可以拾取的物品类
	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<AActor> PickupActorClass;

	/**
	 * @brief 清除所有片段
	 * @return void
	 */
	void ClearFragments();
};


// 片段查询实现

/**
 * 查询指定类型且标签完全匹配的片段
 * @tparam T 片段类型(需继承自FInv_ItemFragment)
 * @param FragmentTag 需要匹配的片段标签
 * @return 匹配的片段指针, 未找到返回nullptr
 */
template<typename T>  requires std::derived_from<T, FInv_ItemFragment>
const T* FInv_ItemManifest::GetFragmentOfTypeWithTag(const FGameplayTag& FragmentTag) const
{
	for (const TInstancedStruct<FInv_ItemFragment>& Fragment : Fragments)
	{
		// 尝试将片段转换为目标类型T
		if (const T* FragmentPtr = Fragment.GetPtr<T>())
		{
			// 检查片段标签是否与目标标签完全匹配
			if (!FragmentPtr->GetFragmentTag().MatchesTagExact(FragmentTag)) continue;
			return FragmentPtr;
		}
	}
	return nullptr;
}

/**
 * 查询指定类型的片段(不关心标签)
 * @tparam T 片段类型(需继承自FInv_ItemFragment)
 * @return 匹配的片段指针, 未找到返回nullptr
 */
template<typename T>  requires std::derived_from<T, FInv_ItemFragment>
const T* FInv_ItemManifest::GetFragmentOfType() const
{
	for (const TInstancedStruct<FInv_ItemFragment>& Fragment : Fragments)
	{
		// 尝试将片段转换为目标类型T
		if (const T* FragmentPtr = Fragment.GetPtr<T>())
		{
			return FragmentPtr;
		}
	}
	return nullptr;
}

/**
 * 查询指定类型的可变片段(不关心标签)
 * @tparam T 片段类型(需继承自FInv_ItemFragment)
 * @return 匹配的片段指针, 未找到返回nullptr
 */
template<typename T>  requires std::derived_from<T, FInv_ItemFragment>
T* FInv_ItemManifest::GetFragmentOfTypeMutable()
{
	for (TInstancedStruct<FInv_ItemFragment>& Fragment : Fragments)
	{
		// 尝试将片段转换为目标类型T（可变指针）
		if (T* FragmentPtr = Fragment.GetMutablePtr<T>())
		{
			return FragmentPtr;
		}
	}
	return nullptr;
}

/**
* @brief 这是一个模板函数声明，用于获取所有指定类型的Fragment  模板参数T必须派生自FInv_ItemFragment
* @return  TArray<const T*> - 包含所有找到的T类型Fragment的常量指针数组
*/
template<typename T>  requires std::derived_from<T, FInv_ItemFragment>
TArray<const T*> FInv_ItemManifest::GetAllFragmentOfType() const
{
	TArray<const T*> Result;
	for (const TInstancedStruct<FInv_ItemFragment>& Fragment : Fragments)
	{
		if (const T* FragmentPtr = Fragment.GetPtr<T>())
		{
			Result.Add(FragmentPtr);
		}
	}
	return Result;
}
