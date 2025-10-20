// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Inv_SlottedItem.generated.h"

class UImage;
class UInv_InventoryItem;
class FSlateBurush;
class UTextBlock;

// 当这个物品被点击时  参数1:网格索引  参数2:鼠标事件
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSlottedItemClicked, int32, GridIndex, const FPointerEvent&, MouseEvent);


/**
 * 网格槽位物品控件
 * 当一个物品被放入到一个槽位时,这个控件就会被创建出来
 */
UCLASS()
class INVENTORY_API UInv_SlottedItem : public UUserWidget
{
	GENERATED_BODY()
public:

	// 这里实现一个物品被拖动的效果
	/**
	 * 处理鼠标按键按下事件的本地原生函数。
	 * 当用户在此控件区域内按下任何鼠标按钮时，由Slate框架自动调用。
	 *
	 * @param InGeometry   事件发生时，本控件的几何布局信息（位置、大小、变换等）。
	 *                   
	 *                     用于坐标转换（例如，将屏幕坐标转换为控件本地坐标）。
	 * @param InMouseEvent 包含此次鼠标事件详细信息的对象（如按键、位置、修饰键状态）。
	 *                     
	 *
	 * @return FReply      一个响应对象，指示事件是否已被处理以及后续传播行为。
	 *                     - 返回 FReply::Handled() 表示事件已处理，停止传播。
	 *                     - 返回 FReply::Unhandled() 表示事件未处理，继续传播给父控件。
	 *
	 * @note 此函数是虚函数，使用 override 关键字确保正确重写基类(SWidget)中的方法。
	 * @see SWidget::OnMouseButtonDown
	 */
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;


	/**
	 * @brief 当鼠标进入控件区域时调用的本地原生函数。
	 * @param const FGeometry & InGeometry
	 * @param const FPointerEvent & InMouseEvent
	 * @return void
	 */
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/**
	 * @brief 当鼠标离开控件区域时调用的本地原生函数。
	 * @param const FPointerEvent & InMouseEvent
	 * @return void
	 */
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

	// 检查是否可堆叠
	bool IsStackable()const { return bIsStackable; }
	// 设置物品是否可堆叠
	void SetIsStackable(bool bStackable) { bIsStackable = bStackable; }
	// 获取图标控件
	UImage* GetImageIcon() const { return Image_Icon; }
	// 设置网格索引
	void SetGridIndex(int32 Index) { GridIndex = Index; }
	// 获取网格索引
	int32 GetGridIndex() const { return GridIndex; }
	// 设置网格尺寸
	void SetFridDimesions(const FIntPoint& Dimensions) { GridDimensions = Dimensions; }
	// 获取网格尺寸
	FIntPoint GetFridDimensions() const { return GridDimensions; }
	// 设置关联的库存物品
	void SetInventoryItem(UInv_InventoryItem* Item);
	// 获取关联的库存物品
	UInv_InventoryItem* GetInventoryItem() const { return InventoryItem.Get(); }
	// 设置槽位物品的图标画刷
	void SetImageBrush(const FSlateBrush& Brush) const;
	
	/**
	 * @brief 更新当前的叠加数量到UI上
	 * @param int32 StackCount 堆叠的数量
	 * @return void
	 */
	void UpdateStackCount(int32 StackCount);

	// 当这个物品被点击时
	FSlottedItemClicked OnSlottedItemClicked;
private:
	// 网格图片
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_Icon;
	// 堆叠的文本
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_StackCount;
	// 物品索引
	int32 GridIndex;
	// 网格大小
	FIntPoint GridDimensions;
	// 库存项目中的数据
	TWeakObjectPtr<UInv_InventoryItem> InventoryItem;
	// 是否可叠加
	bool bIsStackable{false};
};
