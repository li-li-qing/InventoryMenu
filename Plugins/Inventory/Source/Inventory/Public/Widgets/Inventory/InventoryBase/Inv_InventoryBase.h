
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Types/Inv_GridTypes.h"
#include "Inv_InventoryBase.generated.h"


class UInv_ItemComponent;
class UInv_InventoryItem;
class UInv_HoverItem;
/**
 * 背包的基类
 */
UCLASS()
class INVENTORY_API UInv_InventoryBase : public UUserWidget
{
	GENERATED_BODY()
	
public:
    /**
	  * 检查是否有足够空间放入指定物品
	  * @param ItemComponent 要检查的物品组件
	  * @return FInv_SlotAvailabilityResult 包含空间信息的结构体
	  * 派生类必须重写此方法！
	  */
	virtual FInv_SlotAvailabilityResult HasRoomForItem(UInv_ItemComponent* ItemComponent)const { return FInv_SlotAvailabilityResult(); }

	/**
	 * @brief 当悬停在某个物品上时调用
	 * @param UInv_InventoryItem * Item
	 * @return void
	 */
	virtual void OnItemHovered(UInv_InventoryItem* Item) {}

	/**
	 * @brief 当鼠标离开某个物品时调用
	 * @return void
	 */
	virtual void OnItemUnhovered() {}


	/**
	 * @brief 检查当前鼠标是否有悬停的物品
	 * @return bool
	 */
	virtual bool HasHoverItem()const { return false; }

	/**
	 * @brief 获取当前悬停的物品
	 * @return UInv_HoverItem*
	 */
	virtual UInv_HoverItem* GetHoverItem()const { return nullptr; }

	
	/**
	 * @brief 获得每个格子的大小(单位:像素)
	 * @return float
	 */
	virtual float GetTileSize() const { return 0.f; }
};
