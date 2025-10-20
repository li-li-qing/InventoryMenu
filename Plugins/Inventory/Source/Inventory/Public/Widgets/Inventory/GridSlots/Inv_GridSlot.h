// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Inv_GridSlot.generated.h"


class UImage;	// 图片
class UInv_InventoryItem;
class UInv_ItemPopUp;



/**
 * @brief  当鼠标移动到格子上,设置格子的高亮. 动态多播 用于在网格槽事件发生时广播通知多个监听者
 * @param  FGridSlotEvent 委托类型名称（生成的委托类名）
 * @param  int32,GridIndex 第一个参数类型（网格索引）
 * @param  const FPointerEvent&, MouseEvent 第二个参数类型（鼠标事件引用）
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FGridSlotEvent, int32, GridIndex, const FPointerEvent&, MouseEvent);

/**
 * 这个 用户UI 类 主要处理,背包中小格子的逻辑,可以动态调整格子是多少个数量
 */

 // 处理当鼠标放置到格子上的时候,显示不同的Image
UENUM(BlueprintType)
enum class EInv_GridSlotState : uint8
{
	Unoccupied,	// 正常状态
	Occupied,	// 鼠标悬停状态
	Selected,	// 点击后的状态
	GrayedOut	// 变灰
};

/**
 * @brief  小格子的UI类
 */
UCLASS()
class INVENTORY_API UInv_GridSlot : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * @brief 当鼠标进入自身这个UserWidget的时候调用
	 * @param InGeometry FGeometry存储了 UI 元素的几何变换和布局信息，主要包括：位置和尺寸、变换信息
	 * @param InMouseEvent 包含与鼠标/触摸输入相关的所有信息
	 */
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/**
	 * @brief 鼠标离开自身这个UserWidget的时候调用
	 * @param InMouseEvent 包含与鼠标/触摸输入相关的所有信息
	 */
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

	/**
	 * @brief 当鼠标按下时调用
	 * @param FGeometry存储了 UI 元素的几何变换和布局信息，主要包括：位置和尺寸、变换信息
	 * @param InMouseEvent 包含与鼠标/触摸输入相关的所有信息
	 * @hint FReply是 Unreal Engine Slate UI 框架中用于处理输入事件响应的重要类，它决定了输入事件如何被处理和传播。
	 * @return 空
	 */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	// 设置当前格子的线性索引值
	void SetTileIndex(int32 Index) { TileIndex = Index; }
	// 获取存储的索引值
	int32 GetTileIndex() const { return TileIndex; }
	// 得到格子的状态
	EInv_GridSlotState GetGridSlotState() const { return GridSlotState; }
	// 获取当前槽位关联的库存物品  物品的弱引用指针（避免循环引用）
	TWeakObjectPtr<UInv_InventoryItem> GetInventoryItem() const { return InventoryItem; }
	// 设置当前槽位关联的库存物品
	void SetInventoryItem(UInv_InventoryItem* Item);
	// 获取当前堆叠数量
	int32 GetStackCount()const { return StackCount; }
	// 设置物品堆叠数量
	void SetStackCount(int32 Count) { StackCount = Count; }
	// 获取实际存储索引值
	int32 GetIndex()const { return TileIndex; }
	// 设置索引值
	void SetIndex(INT32 Index) { TileIndex = Index; }
	// 获取左上角网格索引
	int32 GetUpperLeftIndex()const { return UpperLeftIndex; }
	// 设置左上角网格索引
	void SetUpperLeftIndex(int32 Index) { UpperLeftIndex = Index; }
	// 获取当前的格子是否可用
	bool IsAvailable() const { return bAvailable; }
	// 设置当前是否可用
	void SetAvailable(bool bIsAvailable) { bAvailable = bIsAvailable; }
	// 设置下拉菜单
	void SetItemPopUp(UInv_ItemPopUp* PopUp);
	// 得到下拉菜单
	UInv_ItemPopUp* GetItemPopUp()const;


	// 设置 正常格子 的状态
	void SetOccupiedTexture();

	// 设置 悬停格子 的状态
	void SetUnoccupiedTexture();

	// 设置 选中格子 的状态
	void SetSelectedTexture();

	// 设置 无法使用格子 的状态
	void SetGrayedOutTexture();

	// 动态多播委托 当点击插槽的时候广播
	FGridSlotEvent GridSlotClicked;
	// 动态多播委托 当悬停插槽的时候广播
	FGridSlotEvent GridSlotHovered;
	// 动态多播委托 当取消悬停的时候广播
	FGridSlotEvent GridSlotUnhovered;
private:
	// 实际存储索引值
	int32 TileIndex{ INDEX_NONE };
	// 堆叠的数量
	int32 StackCount{ 0 };
	// 物品左上角网格索引（INDEX_NONE表示空槽
	int32 UpperLeftIndex{ INDEX_NONE };
	// 当前槽位关联的物品（弱引用避免内存泄漏）
	TWeakObjectPtr<UInv_InventoryItem> InventoryItem;
	// 保存下拉菜单
	TWeakObjectPtr<UInv_ItemPopUp> ItemPopUp;

	// 判断槽位是否可用
	bool bAvailable{ true };

	// 功能: 制作一个小格子,这个是图片,背景板
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_GridSlot;

	// 设置格子的画刷状态 (正常状态)
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FSlateBrush Brush_Unoccupied;

	// 设置格子的画刷状态 (鼠标悬停状态)
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FSlateBrush Brush_Occupied;

	// 设置格子的画刷状态 (点击后的状态)
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FSlateBrush Brush_Selected;

	// 设置格子的画刷状态 (变灰状态 - 无法使用)
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FSlateBrush Brush_GrayedOut;

	// 格子的状态 
	EInv_GridSlotState GridSlotState;

	
	
	/**
	 * @brief 当下拉菜单销毁的时候调用
	 * @param UUserWidget * Menu 要销毁的组件
	 * @return void
	 */
	UFUNCTION()
	void OnItemPopUpDestruct(UUserWidget* Menu);

};
