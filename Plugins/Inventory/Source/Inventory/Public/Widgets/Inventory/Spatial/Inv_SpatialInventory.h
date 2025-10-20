// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/Inventory/InventoryBase/Inv_InventoryBase.h"
#include "Inv_SpatialInventory.generated.h"

/**
 * 这个主要是大背包的逻辑
 */

class UInv_InventoryGrid;	// 方格 UI
class UWidgetSwitcher;		// 动态切换多个子控件
class UButton;	// 按钮组件
class UCanvasPanel;
class UInv_ItemDescription;
class UInv_EquippedGridSlot;
class UInv_HoverItem;
class UInv_EquippedSlottedItem;
UCLASS()
class INVENTORY_API UInv_SpatialInventory : public UInv_InventoryBase
{
	GENERATED_BODY()

public:


	/**
	 * @brief 初始化
	 * @return void
	 */
	virtual void NativeOnInitialized() override;

	/**
	 * @brief 当鼠标按下时调用
	 * @param const FGeometry & InGeometry 鼠标的位置信息
	 * @param const FPointerEvent & InMouseEvent 鼠标事件信息
	 * @return FReply
	 */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)override;


	/**
	 * @brief 每帧执行的函数
	 * @param const FGeometry & MyGeometry
	 * @param float InDeltaTime
	 * @return void
	 */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// 库存空间检查
	virtual  FInv_SlotAvailabilityResult HasRoomForItem(UInv_ItemComponent* ItemComponent)const override;

	/**
	 * @brief 当悬停在某个物品上时调用
	 * @param UInv_InventoryItem * Item
	 * @return void
	 */
	virtual void OnItemHovered(UInv_InventoryItem* Item) override;

	/**
	 * @brief 当鼠标离开某个物品时调用
	 * @return void
	 */
	virtual void OnItemUnhovered() override;


	/**
	 * @brief 检查是否有悬停的物品
	 * @return bool
	 */
	virtual bool HasHoverItem()const override;

	/**
	 * @brief 获取当前悬停的物品
	 * @return UInv_HoverItem*
	 */
	virtual UInv_HoverItem* GetHoverItem()const override;

	/**
	 * @brief 获得每个格子的大小(单位:像素)
	 * @return float
	 */
	virtual float GetTileSize() const override;
private:
	// 装备的插槽数量
	UPROPERTY()
	TArray<TObjectPtr<UInv_EquippedGridSlot>> EquippedGridSlots;

	// 画布组件
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> CanvasPanel;

	// 创建切换器组件  用于切换三种类型
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> Switcher;

	// 创建格子组件  可装备的
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UInv_InventoryGrid> Grid_Equippables;

	// 创建格子组件 可消耗的
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UInv_InventoryGrid> Grid_Consumables;

	// 创建格子组件 可制作的
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UInv_InventoryGrid> Grid_Craftables;

	// 添加3个按钮,用于点击之后切换不同的背包

	// 可装备 的仓库
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_Equippables;

	// 可消耗 仓库
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_Consumables;

	// 可制作的 仓库
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_Craftables;

	// 鼠标停留在物品上的详细描述界面
	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UInv_ItemDescription> ItemDescriptionClass;

	// 鼠标停留在物品上的详细描述界面
	UPROPERTY()
	TObjectPtr<UInv_ItemDescription> ItemDescription;

	// 描述信息显示的延迟时间
	FTimerHandle DescriptionTimer;
	// 延迟的时间
	UPROPERTY(EditAnywhere, Category = "Inventory")
	float DescriptionDelay = 0.5f;

	// 获得物品描述组件
	UInv_ItemDescription* GetItemDescription();

	// 点击 装备 按钮后执行的函数
	UFUNCTION()
	void ShowEquippables();

	// 点击 消耗 按钮后执行的函数
	UFUNCTION()
	void ShowConsumables();

	// 点击 制作 按钮后执行的函数
	UFUNCTION()
	void ShowCraftables();

	// 点击某个按钮,切换到对应的 背包
	// 功能: 当点击某个按钮的时候,我要禁用掉这个按钮,就不会出现重复点击一个按钮的情况了
	void SetActiveGrid(UInv_InventoryGrid* Grid, UButton* Button);

	// 禁用按钮
	void DisableButton(UButton* Button);

	/**
	 * @brief 设置物品描述组件的位置和大小
	 * @param UInv_ItemDescription * Description
	 * @param UCanvasPanel * Canvas
	 * @return void
	 */
	void SetItemDescriptionSizeAndPosition(UInv_ItemDescription* Description, UCanvasPanel* Canvas)const;

	/**
	 * @brief 绑定Inv_EquippedGridSlot文件中的多播委托的点击事件
	 * @param UInv_EquippedGridSlot * EquippedGridSlot 被点击的装备格子
	 * @param const FGameplayTag & EquipmentTypeTag 装备类型标签
	 * @return void
	 */
	UFUNCTION()
	void EquippedGridSlotClicked(UInv_EquippedGridSlot* EquippedGridSlot, const FGameplayTag& EquipmentTypeTag);

	/**
	 * @brief 处理已装备物品槽的点击事件（装备/卸下物品的核心逻辑）
	 * @param UInv_EquippedSlottedItem * SlottedItem 被点击的已装备物品槽
	 * @return void
	 */
	UFUNCTION()
	void EquippedSlottedItemClicked(UInv_EquippedSlottedItem* EquipmentSlottedItem);

	// 当前激活的背包
	TWeakObjectPtr<UInv_InventoryGrid> ActiveGrid;


	/**
	 * @brief 检查当前悬停的物品是否可以装备到指定的装备槽位
	 * @param UInv_EquippedGridSlot * EquippedGridSlot 被点击的装备格子
	 * @param const FGameplayTag & EquipmentTypeTag 装备类型标签
	 * @return bool
	 */
	bool CanEquipHoverItem(UInv_EquippedGridSlot* EquippedGridSlot, const FGameplayTag& EquipmentTypeTag) const;
	/**
	 * @brief 查找包含指定装备物品的装备格槽
	 * @param UInv_InventoryItem * EquippedItem 要查找的装备物品
	 * @return UInv_EquippedGridSlot* 包含该物品的装备格槽指针，如果未找到则返回nullptr
	 */
	UInv_EquippedGridSlot* FindSlotWithEquippedItem(UInv_InventoryItem* EquippedItem) const;
	/**
	 * @brief 清空指定装备格槽中的物品
	 * @param UInv_EquippedGridSlot * EquippedGridSlot 要清空的装备格槽指针
	 * @return void
	 */
	void ClearSlotOfItem(UInv_EquippedGridSlot* EquippedGridSlot);
	/**
	 * @brief 移除已装备的插槽物品
	 * @param UInv_EquippedSlottedItem * EquippedSlottedItem 要移除的已装备插槽物品指针
	 * @return void
	 */
	void RemoveEquippedSlottedItem(UInv_EquippedSlottedItem* EquippedSlottedItem);
	/**
	 * @brief 创建并设置一个已装备的插槽物品
	 * @param UInv_EquippedSlottedItem * EquippedSlottedItem 模板物品（用于获取装备类型）
	 * @param UInv_EquippedGridSlot * EquippedGridSlot 目标装备格槽
	 * @param UInv_InventoryItem * ItemToEquip 要装备的库存物品
	 * @return void
	 */
	void MakeEquippedSlottedItem(UInv_EquippedSlottedItem* EquippedSlottedItem, UInv_EquippedGridSlot* EquippedGridSlot, UInv_InventoryItem* ItemToEquip);

	/**
	 * @brief 装备/卸下物品的网络同步与事件广播处理
	 * @param UInv_InventoryItem * ItemToEquip 要装备的物品
	 * @param UInv_InventoryItem * ItemToUnequip 要卸下的物品（可为nullptr）
	 * @return void
	 */
	void BroadcastSlotClickedDelegates( UInv_InventoryItem* ItemToEquip, UInv_InventoryItem* ItemToUnequip) const;
};
