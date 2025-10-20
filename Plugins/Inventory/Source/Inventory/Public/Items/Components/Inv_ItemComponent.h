/**
 * @file Inv_ItemComponent.h
 * @brief 物品基础组件，提供物品属性、拾取提示及网络同步支持。
 * 
 * 该组件用于附加到可拾取或可交互的Actor上，实现物品的基础数据管理、拾取提示显示、
 * 以及物品属性的网络同步。适用于Unreal Engine 的物品系统开发。
 */

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Inv_ItemComponent.generated.h"

// 前置声明：物品清单结构体
struct FInv_ItemManifest;

/**
 * @class UInv_ItemComponent
 * @brief 物品基础组件
 * 
 * 用途：附加到可拾取/可交互的Actor上，管理物品属性与拾取提示，并支持网络同步。
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent), Blueprintable)
class INVENTORY_API UInv_ItemComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/**
  * 构造函数
  */
	UInv_ItemComponent();

	/**
  * @brief 获取拾取提示文字
  * @return 当前设置的提示信息
  */
	FString GetPickupMessage() const { return PickupMessage; }

	/**
  * @brief 注册网络同步属性
  * @param OutLifetimeProps 用于注册的属性数组
  */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;


	/**
	 * @brief 初始化这个物品的清单数据(当丢弃物品的时候,会生成一个物品,我想要这个物品的Manifest是一个copy过来的新清单,而不是直接引用旧的)
	 * @param FInv_ItemManifest CopyOfManifest
	 * @return void
	 */
	void InitItemManifest(FInv_ItemManifest CopyOfManifest);

	/**
  * @brief 获取物品清单数据
  * @return 当前物品的基础属性
  */
	FInv_ItemManifest GetItemManifest() const { return ItemManifest; }

	/**
  * @brief 物品被拾取时调用的逻辑
  */
	void PickedUp();

protected:
    /**
    * @brief 物品被拾取时触发的蓝图事件
    * @details
    * - 可在蓝图中实现自定义拾取逻辑（如播放特效、音效等）
    * - 仅声明，无默认实现
    */
	UFUNCTION(BlueprintImplementableEvent, Category = "Inventory")
	void OnPickedUp();

private:
	/**
  * @brief 物品基础数据
  * @details
  * - Replicated ：支持网络同步
  * - EditAnywhere ：在编辑器所有位置可编辑
  * - Category ：在编辑器中的"Inventory"分类下显示
  */
	UPROPERTY(Replicated, EditAnywhere, Category = "Inventory")
	FInv_ItemManifest ItemManifest;

	/**
  * @brief 拾取时的提示信息
  * @details
  * - EditAnywhere：在编辑器所有位置可编辑
  * - Category ：在编辑器中的"Inventory"分类下显示
  */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FString PickupMessage;
};
