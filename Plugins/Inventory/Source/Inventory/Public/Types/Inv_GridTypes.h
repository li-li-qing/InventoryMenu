#pragma once

#include "Inv_GridTypes.generated.h"
class UInv_InventoryItem;

/**
 * @biref 物品分类枚举
 * 用途：区分不同类型的物品，决定其使用方式
 */
UENUM(BlueprintType)
enum class EInv_ItemCategory : uint8
{
	Equippable,// 可装备的
	Consumable, // 消耗品
	Craftable,// 可制作的类型
	None
};

/**
 * 单个物品槽位状态结构体
 * 用途：记录背包中单个格子的状态信息
 *
 * 示例用法：
 * FInv_SlotAvailability SlotData(3, 5, true);
 * 表示3号槽位可放入5个物品，且已有物品
 */
USTRUCT()
struct FInv_SlotAvailability
{
	GENERATED_BODY()
	// 默认构造函数
	FInv_SlotAvailability(){}
	// 带参构造函数（快速初始化）
	FInv_SlotAvailability(int32 ItemIdex,int32 Room,bool bHasItem):Index(ItemIdex),AmountToFill(Room), bItemAtIndex(bHasItem){}
	// 槽位索引（使用INDEX_NONE表示无效槽位）
	int32 Index{ INDEX_NONE };
	// 当前槽位可容纳的物品数量
	int32 AmountToFill{ 0 };
	// 该槽位是否已有物品
	bool bItemAtIndex{ false };

};


/**
 * 物品放置结果结构体（蓝图可访问）
 * 用途：综合返回物品放置检查结果
 */
USTRUCT(BlueprintType)
struct FInv_SlotAvailabilityResult
{
	GENERATED_BODY()
	
	FInv_SlotAvailabilityResult() {}
	// 物品弱引用（安全指针，不阻止物品被垃圾回收）
	// 用途：指向当前处理的物品对象
	TWeakObjectPtr<UInv_InventoryItem> Item;

	// 总的可填充空间（所有可用槽位的总和）
	int32 TotalRoomToFill{ 0 };

	// 剩余未放置的数量（当物品数量超过空格容量时）
	// 用途：处理部分放置后的剩余量
	int32 Remainder{ 0 };

	// 标记物品是否可堆叠
	// 用途：决定是否启用堆叠逻辑
	bool bStackable{ false };

	//----- 槽位详情 -----//
	// 每个可用槽位的具体数据
	TArray<FInv_SlotAvailability> SlotAvailabilities;
};


// 设置格子的象限
UENUM(BlueprintType)
enum class EInv_TileQuadrant : uint8
{
	TopLeft,
	TopRight,
	BottomLeft,
	BottomRight,
	None
};

/**
 * 格子参数结构体（蓝图可访问）
 * 用途：描述物品在背包格子中的位置信息
 *
 * 备注：当拖动物品时，用于显示物品将要放置的位置预览
 */
USTRUCT(BlueprintType)
struct FInv_TileParameters
{
	GENERATED_BODY()

	// 方框的坐标
	UPROPERTY(BlueprintReadWrite,EditAnywhere,Category = "Inventory")
	FIntPoint TileCoordinats{};
	// 方框的索引
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Inventory")
	int32 TileIndex{INDEX_NONE};
	// 方框的象限
	UPROPERTY(BlueprintReadWrite,EditAnywhere,Category = "Inventory")
	EInv_TileQuadrant TileQuadrant{ EInv_TileQuadrant::None };
};

// 重载比较运算符（用于FInv_TileParameters的比较）
inline bool operator==(const FInv_TileParameters& A, const FInv_TileParameters& B)
{
	return A.TileCoordinats == B.TileCoordinats && A.TileIndex == B.TileIndex && A.TileQuadrant == B.TileQuadrant;
}

/**
 * 空间查询结果结构体
 * 用途：返回格子空间检查结果
 */
USTRUCT()
struct FInv_SpaceQueryResult
{
	GENERATED_BODY()

	// 检查当前这个格子是否有空间
	bool bHasSpace{false};

	// 这会是一个单个的可以交换的物品
	TWeakObjectPtr<UInv_InventoryItem>ValidItem = nullptr;

	// 如果这个物品是有效的,那么我要获得该物品的左上角索引是多少
	int32 UpperLeftIndex{ INDEX_NONE };
};