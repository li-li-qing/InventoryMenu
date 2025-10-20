/*
=============================================================================
  文件: Inv_InventoryGrid.h

  功能概述:
	- 本类 UInv_InventoryGrid 主要负责背包系统中网格（格子）UI的逻辑处理。
	- 支持拼图式物品（占用多个格子）、物品堆叠、物品类型分类、动态添加物品、空间检测等功能。
	- 提供与背包组件、物品组件、UI控件的交互接口。
	- 负责网格的构建、物品的布局、物品图像的设置、格子状态的更新等。
	- 适用于基于网格的背包/物品栏系统（如RPG、求生类游戏等）。

  主要功能:
	1. 网格的构建与初始化
	2. 检查网格空间是否足够放置指定物品
	3. 添加物品到网格指定位置
	4. 物品堆叠与类型匹配
	5. 物品控件（拼图式物品）的创建与显示
	6. 网格格子状态的更新与管理
	7. 支持蓝图扩展与UI绑定

  作者: 立立青
=============================================================================
*/

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Types/Inv_GridTypes.h"
#include "Inv_InventoryGrid.generated.h"

class UInv_GridSlot;
class UCanvasPanel;
class UInv_InventoryComponent;
class UInv_ItemComponent;
struct FInv_SlotAvailabilityResult;
struct FInv_ItemManifest;
class UInv_SlottedItem;
struct FInv_GridFragment;
struct FInv_ImageFragment;
struct FGameplayTag;
struct FInv_SpaceQueryResult;
class UInv_HoverItem;
enum class EInv_GridSlotState : uint8;
class UInv_ItemPopUp;

/**
 * UInv_InventoryGrid (我们当前有3个类别大格子,装备、可消耗品、可制作品3个大类)
 * 主要处理背包中方格的逻辑，负责网格UI的构建、物品的添加与空间检测等。
 */
UCLASS()
class INVENTORY_API UInv_InventoryGrid : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 获取当前网格的物品类型分类 */
	EInv_ItemCategory GetItemCategory() const { return ItemCategory; }

	/**
  * 检查库存网格是否有足够空间放置指定物品（通过物品组件）
  * @param ItemComponent 物品组件指针
  * @return 空间可用性检测结果
  */
	FInv_SlotAvailabilityResult HasRoomForItem(const UInv_ItemComponent* ItemComponent);

	/** 原生构造函数，初始化网格等 */
	virtual void NativeConstruct() override;

	// 每帧更新函数
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	// 显示光标
	void ShowCursor();
	// 隐藏光标
	void HideCursor();

	/**
	 * @brief 设置拥有的画布组件
	 * @param UCanvasPanel * OwningCanvas 画布
	 * @return void
	 */
	void SetOwningCanvas(UCanvasPanel* OwningCanvas);

	/**
	  * 添加物品到网格（蓝图可调用）
	  * @param Item 要添加的物品指针
	  */
	UFUNCTION()
	void AddItem(UInv_InventoryItem* Item);

	/**
	 * @brief 丢弃物品
	 * @return void
	 */
	void DropItem();


	/**
	 * @brief 检测是否有悬停物品
	 * @return bool
	 */
	bool HasHoverItem()const;

	/**
	 * @brief 获取悬停物品
	 * @return UInv_HoverItem*
	 */
	UInv_HoverItem* GetHoverItem()const;

	/**
	 * @brief 获取每个格子的大小(单位:像素)
	 * @return float
	 */
	float GetTileSize()const { return TileSize; }

	/**
	 * @brief 当我放下物品的时候,把悬停的物品清除掉
	 */
	void ClearHoverItem();
	
	/**
	 * @brief 创建悬浮物品UI,并且赋值
	 * @param UInv_InventoryItem * InventoryItem 要创建的悬浮物品
	 * @return void
	 */
	void AssignHoverItem(UInv_InventoryItem* InventoryItem);

	/**
	 * @brief 把悬浮的物品放回背包
	 * @return void
	 */
	void OnHide();
private:

	/** 背包组件（弱引用） */
	TWeakObjectPtr<UInv_InventoryComponent> InventoryComponent;
	// 弱指针 防止循环引用
	TWeakObjectPtr<UCanvasPanel> OwningCanvasPanel;

	/** 构造网格格子 */
	void ContructGrid();

	/**
	  * 检查库存网格是否有足够空间放置指定物品（通过物品实例）
	  * @param Item 物品实例指针
	  * @param const int32 StackAmountOverride
	  * @return 空间可用性检测结果
	  */
	FInv_SlotAvailabilityResult HasRoomForItem(const UInv_InventoryItem* Item,const int32 StackAmountOverride = -1);

	/**
	  * 核心实现：检查库存网格是否有足够空间放置指定物品（通过物品清单）
	  * @param Manifest 物品清单
	  * @param const int32 StackAmountOverride
	  * @return 空间可用性检测结果
	  */
	FInv_SlotAvailabilityResult HasRoomForItem(const FInv_ItemManifest& Manifest, const int32 StackAmountOverride = -1);

	/**
  * 添加物品到指定网格位置
  * @param Result 空间检测结果（包含目标索引等信息）
  * @param NewItem 要添加的物品指针
  */
	void AddItemToIndices(const FInv_SlotAvailabilityResult& Result, UInv_InventoryItem* NewItem);

	/**
  * 检查物品类型是否与网格类型匹配
  * @param Item 物品指针
  * @return 是否匹配
  */
	bool MatchesCategory(const UInv_InventoryItem* Item) const;

	/**
  * 获取网格片段的绘制尺寸
  * @param GridFragment 网格片段数据
  * @return 绘制尺寸
  */
	FVector2D GetDrawSize(const FInv_GridFragment* GridFragment) const;

	/**
  * 设置槽位物品的显示图像
  * @param SlottedItem 要设置的槽位物品控件
  * @param GridFragment 网格定义数据
  * @param ImageFragment 图像资源数据
  */
	void SetSlottedItemImage(const UInv_SlottedItem* SlottedItem, const FInv_GridFragment* GridFragment, const FInv_ImageFragment* ImageFragment) const;

	/**
  * 在指定索引处添加物品
  * @param Item 要添加的物品指针
  * @param Index 目标网格索引
  * @param bStackable 是否可堆叠
  * @param StackAmount 初始堆叠数量
  */
	void AddItemAtIndex(UInv_InventoryItem* Item, const int32 Index, const bool bStackable, const int32 StackAmount);

	/**
  * 创建并配置一个新的槽位物品控件
  * @param Item 要放入槽位的库存物品指针
  * @param bStackable 该物品是否可堆叠
  * @param StackAmount 初始堆叠数量
  * @param GridFragment 物品的网格定义数据
  * @param ImageFragment 物品的图像资源数据
  * @param Index 物品在网格中的目标索引位置
  * @return 创建并配置好的槽位物品控件指针
  */
	UInv_SlottedItem* CreateSlottedItem(UInv_InventoryItem* Item, const bool bStackable, const int32 StackAmount, const FInv_GridFragment* GridFragment, const FInv_ImageFragment* ImageFragment, const int32 Index);

	/**
  * 将插槽项目添加到画布
  * @param Index 网格索引
  * @param GridFragment 网格片段数据
  * @param SlottedItem 槽位物品控件
  */
	void AddSlottedItemToCanvas(const int32 Index, const FInv_GridFragment* GridFragment, UInv_SlottedItem* SlottedItem) const;

	/**
  * 更新背包中的小格子状态
  * @param NewItem 新添加的物品
  * @param Index 目标索引
  * @param bStackableItem 是否可堆叠
  * @param StackAmount 堆叠数量
  */
	void UpdateGridSlots(UInv_InventoryItem* NewItem, const int32 Index, bool bStackableItem, const int32 StackAmount);

	/**
  * 检查指定索引是否已被占用
  * @param CheckedIndices 已检查的索引集合
  * @param Index 目标索引
  * @return 是否已被占用
  */
	bool InIndexClaimed(const TSet<int32>& CheckedIndices, const int32 Index) const;

	/**
  * 检查指定格子是否有空间放置物品
  * @param GridSlot 目标格子
  * @param Dimensions 物品尺寸（格子数）
  * @param CheckedIndices 已检查索引
  * @param OutTentativelyClaimed 临时占用索引
  * @param ItemType 物品类型标签
  * @param MaxStackSize 最大堆叠数
  * @return 是否有空间
  */
	bool HasRoomAtItem(const UInv_GridSlot* GridSlot,
		const FIntPoint& Dimensions,
		const TSet<int32>& CheckedIndices,
		TSet<int32>& OutTentativelyClaimed,
		const FGameplayTag& ItemType,
		const int32 MaxStackSize
	);

	/**
  * 检查格子约束条件（如类型、堆叠等）
  */
	bool CheckSlotConstraints(const UInv_GridSlot* GridSlot,
		const UInv_GridSlot* SubGridSlot,
		const TSet<int32>& CheckedIndices,
		TSet<int32>& OutTentativelyClaimed,
		const FGameplayTag& ItemType,
		const int32 MaxStackSize) const;

	/**
  * 获取物品的网格尺寸（占用格子数）
  * @param Manifest 物品清单
  * @return 尺寸
  */
	FIntPoint GetItemDimensions(const FInv_ItemManifest& Manifest) const;

	/**
  * 检查格子中是否有有效物品
  * @param GridSlot 目标格子
  * @return 是否有有效物品
  */
	bool HasValidItem(const UInv_GridSlot* GridSlot) const;

	/**
  * 判断是否为物品的左上角格子
  * @param GridSlot 当前格子
  * @param SubGridSlot 子格子
  * @return 是否为左上角
  */
	bool IsUpperLeftSlot(const UInv_GridSlot* GridSlot, const UInv_GridSlot* SubGridSlot) const;

	/**
  * 检查物品类型是否匹配
  * @param SubItem 子物品
  * @param ItemType 目标类型
  * @return 是否匹配
  */
	bool DoesItemTypeMatch(const UInv_InventoryItem* SubItem, const FGameplayTag& ItemType) const;

	/**
  * 检查物品放置是否在网格范围内
  * @param StartIndex 起始索引
  * @param ItemDimensions 物品尺寸
  * @return 是否在范围内
  */
	bool IsInGridBounds(const int32 StartIndex, const FIntPoint& ItemDimensions) const;

	/**
	  * 计算格子可填充的堆叠数量
	  * @param bStackable 是否可堆叠
	  * @param MaxStackSize 最大堆叠数
	  * @param AmountToFill 需要填充的数量
	  * @param GridSlot 目标格子
	  * @return 可填充数量
	  */
	int32 DetermineFillAmountForSlot(const bool bStackable, const int32 MaxStackSize, const int32 AmountToFill, const UInv_GridSlot* GridSlot) const;

	/**
	  * 获取格子的当前堆叠数量
	  * @param GridSlot 目标格子
	  * @return 堆叠数量
	  */
	int32 GetStackAmount(const UInv_GridSlot* GridSlot) const;

	// 检测是否是右键点击
	bool IsRightClick(const FPointerEvent& MouseEvent) const;

	// 检测是否是左键点击
	bool IsLeftClick(const FPointerEvent& MouseEvent) const;

	// 当睡鼠标左键拖动物品的时候调用的拾取函数
	// 参数1：被点击的物品
	// 参数2：物品所在的格子索引
	void PickUp(UInv_InventoryItem* ClickedInventoryItem, const int32 GridIndex);



	// 可以容纳更多信息的分配给悬停的物品组件
	void AssignHoverItem(UInv_InventoryItem* InventoryItem, const int32 GridIndex, const int32 PreviousGridIndex);

	// 当我拖动物品的时候,被拖动的物品要被移除
	void RemoveItemFromGrid(UInv_InventoryItem* InventoryItem, const int32 GridIndex);
	/**
	 * @brief 把Index放置下去
	 * @param Index 物品的索引
	 */
	void PutDownOnIndex(const int32 Index);
	/**
	 * @brief 获得可见的鼠标小组件
	 * @return UUserWidget*
	 */
	UUserWidget* GetVisibleCursorWidget();

	/**
	 * @brief 获得隐藏的鼠标小组件
	 * @return UUserWidget*
	 */
	UUserWidget* GetHiddenCursorWidget();


	/**
	 * @brief 检查当前悬停的物品是否与点击的物品是同一可堆叠类型
	 * @param const UInv_InventoryItem * ClickedInventoryItem 点击的这个物品
	 * @return bool 
	 */
	bool IsSameStackable(const UInv_InventoryItem* ClickedInventoryItem) const;

	/**
	 * @brief 交换物品
	 * @param UInv_InventoryItem * ClickedInventoryItem 被点击的物品
	 * @param const int32 GridIndex 格子的下标
	 * @return void
	 */
	void SwapWithHoverIteam(UInv_InventoryItem* ClickedInventoryItem, const int32 GridIndex);


	/**
	 * @brief 判断是否需要交换两个物品的堆叠数量（而不是增加堆叠） (如果被点击的物品的堆叠已经满了,那么就要实现交换,而不是增加堆叠)
	 * @param const int32 RoomInClickedSlot 被点击物品槽位剩余可堆叠空间（当前槽位还能放多少个）
	 * @param const int32 HoveredStackCount 悬停物品当前的堆叠数量
	 * @param const int32 MaxStackSize 该物品类型的最大堆叠数量
	 * @return bool 如果需要交换堆叠数量返回true，否则返回false
	 */
	bool ShouldSwapStackCounts(const int32 RoomInClickedSlot, const int32 HoveredStackCount, const int32 MaxStackSize)const;
	/**
	 * @brief 交换两个物品的堆叠数量
	 * @param const int32 ClickedStackCount 被点击物品当前的堆叠数量
	 * @param const int32 HoveredStackCount 悬停物品当前的堆叠数量 
	 * @param const int32 Index 被点击物品在网格中的索引位置
	 * @return void
	 */
	void SwapStackCounts(const int32 ClickedStackCount, const int32 HoveredStackCount, const int32 Index);

	/**
	 * @brief 判断是否应该完全消耗悬停物品的堆叠（将悬停物品全部放入目标槽位）
	 * @param const int32 HoveredStackCount 悬停物品当前的堆叠数量（玩家正在拖拽的物品数量）
	 * @param const int32 RoomInClickedSlot 目标槽位剩余的堆叠空间（还能放多少个）
	 * @return bool 如果目标槽位有足够空间容纳悬停物品的全部数量则返回true，否则返回false
	 */
	bool ShouldConsumeHoverItemStacks(const int32 HoveredStackCount, const int32 RoomInClickedSlot)const;

	/**
	 * @brief 消耗悬停物品的堆叠（将悬停物品全部放入目标槽位）
	 * @param const int32 ClickedStackCount 被点击物品当前的堆叠数量
	 * @param const int32 HoveredStackCount 悬停物品当前的堆叠数量 
	 * @param const int32 Index 被点击物品在网格中的索引位置
	 * @return void
	 */
	void ConsumeHoverItemStacks(const int32 ClickedStackCount, const int32 HoveredStackCount, const int32 Index);
	/**
	 * @brief 判断是否无法完全消耗悬停物品的堆叠（将悬停物品放入目标槽位后,还会剩余几个物品）
	 * @param const int32 HoveredStackCount 悬停物品当前的堆叠数量（玩家正在拖拽的物品数量）
	 * @param const int32 RoomInClickedSlot 目标槽位剩余的堆叠空间（还能放多少个）
	 * @return bool  如果目标槽位有没有空间容纳悬停物品的全部数量则返回true，否则返回false
	 */
	bool ShouldFillInStack(const int32 HoveredStackCount, const int32 RoomInClickedSlot)const;

	/**
	 * @brief 填充物品堆叠到目标槽位，并更新悬停物品的剩余数量
	 * @param const int32 FillAmount 要填充到目标槽位的物品数量
	 * @param const int32 Remainder 填充后悬停物品的剩余数量
	 * @param const int32 Index 目标槽位的网格索引
	 * @return void
	 */
	void FillInStack(const int32 FillAmount, const int32 Remainder, const int32 Index);
	/**
	 * @brief 创建下列表
	 * @param const int32 GridIndex 格子的下标索引
	 * @return void
	 */
	void CreateItemPopUp(const int32 GridIndex);

	/**
	 * @brief 将当前悬浮物品放回背包格子的函数
	 * @return void
	 */
	void PutHoverItemBack();


	/**
	 * @brief 绑定InventoryComponent中的切换背包的委托回调
	 * @param bool bOpen 打开的状态
	 * @return void
	 */
	UFUNCTION()
	void OnInventoryMenuToggled(bool bOpen);
	// 右键格子的下拉菜单
	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UInv_ItemPopUp> ItemPopUpClass;

	// 右键物品弹出的这个菜单
	UPROPERTY()
	TObjectPtr<UInv_ItemPopUp> ItemPopUp;
	// 从蓝图中获取到鼠标的光标类
	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UUserWidget> VisibleCursorWidgetClass;
	// 从蓝图中获取到鼠标的光标类
	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UUserWidget> HideCursorWidgetClass;
	// 真正在代码中使用的鼠标光标
	UPROPERTY()
	TObjectPtr<UUserWidget> VisibleCursorWidget;
	// 真正在代码中使用的鼠标光标
	UPROPERTY()
	TObjectPtr<UUserWidget> HideCursorWidget;
	// 增加物品堆叠（响应事件）
	UFUNCTION()
	void AddStacks(const FInv_SlotAvailabilityResult& Result);

	/**
	 * @brief 当点击插槽中的物品的时候,把这个物品设置到悬停上
	 * @param GridIndex 格子的索引
	 * @param MouseEvent 鼠标的事件
	 */
	UFUNCTION()
	void OnSlottedItemClicked(int32 GridIndex, const FPointerEvent& MouseEvent);

	/**
	 * @brief FGridSlotEvent 当网格槽被点击时 动态多播的回调
	 * @param GridIndex 网格的索引
	 * @param MouseEvent 鼠标事件
	 */
	UFUNCTION()
	void OnGridSlotClicked(int32 GridIndex, const FPointerEvent& MouseEvent);

	/**
	 * @brief FGridSlotEvent 当网格槽悬停 动态多播的回调
	 * @param GridIndex 网格的索引
	 * @param MouseEvent 鼠标事件
	 */
	UFUNCTION()
	void OnGridSlotHovered(int32 GridIndex, const FPointerEvent& MouseEvent);

	/**
	 * @brief FGridSlotEvent 当网格槽取消悬停 动态多播的回调
	 * @param GridIndex 网格的索引
	 * @param MouseEvent 鼠标事件
	 */
	UFUNCTION()
	void OnGridSlotUnhovered(int32 GridIndex, const FPointerEvent& MouseEvent);

	// 更新方框的参数
	void UpdateTileParameters(const FVector2D& CanvasPosition, const FVector2D& MousePosition);

	/* Begin 委托的回调实现 */
	/**
	 * @brief 当点击下拉菜单的分割按钮时调用 
	 * @param int32 SplitAmount
	 * @param int32 Index
	 * @return void
	 */
	UFUNCTION()
	void OnPopUpMenuSplit(int32 SplitAmount,int32 Index);
	/**
	 * @brief 当点击下拉菜单的丢弃按钮时调用
	 * @param int32 Index
	 * @return void
	 */
	UFUNCTION()
	void OnPopUpMenuDrop(int32 Index);
	/**
	 * @brief 当点击下拉菜单的使用按钮时调用
	 * @param int32 Index
	 * @return void
	 */
	UFUNCTION()
	void OnPopUpMenuConsume(int32 Index);
	/* End 委托的回调实现 */
	// 计算悬停坐标
	FIntPoint CalculateHoveredCoordinates(const FVector2D& CanvasPosition, const FVector2D& MousePosition)const;
	// 计算高亮的象限
	EInv_TileQuadrant CalculateTileQuadrent(const FVector2D& CanvasPosition, const FVector2D& MousePosition)const;
	/**
	 * @brief 当方框参数更新的时候
	 * @param FInv_TileParameters 瓦片的参数
	 * @return 空
	 * @note
	 * @warning
	 */
	void OnTileParametersUpdated(const FInv_TileParameters& Parameters);
	/**
	 * @brief 计算高亮的起始坐标
	 * @param const FIntPoint& Coordinate 鼠标的坐标
	 * @param const FIntPoint& Dimensions 这个网格的大小
	 * @param const EInv_TileQuadrant Quadrant  象限
	 * @return FIntPoint 返回起始坐标
	 * @note
	 * @warning
	 */
	FIntPoint CalculateStartingCoordinate(const FIntPoint& Coordinate, const FIntPoint& Dimensions, const EInv_TileQuadrant Quadrant);
	/**
	 * @brief 检查指定位置和尺寸的物品是否可以放置在网格中，并返回查询结果
	 * @param const FIntPoint& Position 要检查的位置坐标(FIntPoint类型)
	 * @param const FIntPoint& Dimensions 物品的尺寸(FIntPoint类型，表示宽高)
	 * @return FInv_SpaceQueryResult 这个格子的查询结果
	 */
	FInv_SpaceQueryResult CheckHoverPosition(const FIntPoint& Position, const FIntPoint& Dimensions);
	/**
	 * @brief 光标离开画布
	 * @param  const FVector2D & BoundaryPos 画布的边界
	 * @param  const FVector2D & BoundarySize 画布的边界大小
	 * @param  const FVector2D & Location 鼠标的位置
	 * @return bool 光标是否离开画布
	 */
	bool CursorExitedCanvas(const FVector2D& BoundaryPos, const FVector2D& BoundarySize, const FVector2D& Location);
	/**
	 * @brief 高亮这个插槽
	 * @param const int32 Index 要高亮的这个索引值
	 * @param const FIntPoint & Dimensions 大小
	 * @return void
	 */
	void HighlightSlots(const int32 Index, const FIntPoint& Dimensions);
	/**
	 * @brief 取消高亮这个插槽
	 * @param const int32 Index 要高亮的这个索引值
	 * @param const FIntPoint & Dimensions 大小
	 * @return void
	 */
	void UnHighlightSlots(const int32 Index, const FIntPoint& Dimensions);
	/**
	 * @brief 改变网格悬停状态类型
	 * @param const int32 Index 起始索引位置
	 * @param const FIntPoint& Dimensions 物品占用的格子尺寸（宽x高）
	 * @param EInv_GridSlotState GridSlotState 要设置的网格槽状态类型
	 */
	void ChangeHoverType(const int32 Index, const FIntPoint& Dimensions, EInv_GridSlotState GridSlotState);

	/**********************************************************/

	/** 物品的类型分类 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"), Category = "Inventory")
	EInv_ItemCategory ItemCategory;

	/** 小格子的类，用于创建Widget并添加到视口 */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UInv_GridSlot> GridSlotClass;

	/** 画板组件（用于放置格子和物品控件） */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> CanvasPanel;

	/** 拼图式物品控件类 */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UInv_SlottedItem> SlottedItemClass;

	/** 拼图式物品控件映射（索引->控件） */
	UPROPERTY()
	TMap<int32, TObjectPtr<UInv_SlottedItem>> SlottedItems;

	/** 网格格子容器 */
	UPROPERTY()
	TArray<TObjectPtr<UInv_GridSlot>> GridSlots;

	/** 网格行数 */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	int32 Rows;

	/** 网格列数 */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	int32 Columns;

	/** 单个格子的像素尺寸 */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	float TileSize;

	// 创建一个悬停组件的类,用来存放被拖拽的物品
	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<UInv_HoverItem> HoverItemClass;

	// 当设置完到这个悬停组件之后,要实际获取到这个组件,进行使用
	UPROPERTY()
	TObjectPtr<UInv_HoverItem> HoverItem;

	// 下拉菜单弹出的偏移量
	UPROPERTY(EditAnywhere,Category = "Inventory")
	FVector2D ItemPopUpOffset;


	// 方框参数
	FInv_TileParameters TileParameters;
	// 上一个方框参数
	FInv_TileParameters LastTileParameters;
	// 如果在网格上点击了一个有效的位置,那么该物品将会被放置ItemDropIndex这个的索引位置
	int32 ItemDropIndex{ INDEX_NONE };

	// 空间查询结果(当悬停鼠标到一个格子上,会判断这个格子是否是有效的,这个格子里面有没有东西,它的左上角索引是多少)
	FInv_SpaceQueryResult CurrentQueryResult;

	// 是否在画布中
	bool bMouseWithInCanvas;
	// 上一帧是否在画布中
	bool bLastMouseWithInCanvas;

	// 上一帧高亮的下标
	int32 LastHighlightedIndex;
	// 上一帧高亮的大小
	FIntPoint LastHighlightedDimensions;
};
