#include "Widgets/Inventory/Spatial/Inv_InventoryGrid.h"
#include "Widgets/Inventory/GridSlots/Inv_GridSlot.h"
#include "Components/CanvasPanel.h"
#include "Widgets/Utils/Inv_WidgetUtils.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanelSlot.h"
#include "InventoryManagement/Utils/Inv_InventoryStatics.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Types/Inv_GridTypes.h"
#include "Items/Fragments/Inv_FragmentTags.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Widgets/Inventory/SlottedItems/Inv_SlottedItem.h"
#include "Styling/SlateBrush.h"
#include "Components/WidgetComponent.h"
#include "Widgets/Inventory/HoverItem/Inv_HoverItem.h"
#include "Inventory.h"
#include "Widgets/ItemPopUp/Inv_ItemPopUp.h"


// 检查指定物品组件是否有足够空间放入背包
FInv_SlotAvailabilityResult UInv_InventoryGrid::HasRoomForItem(const UInv_ItemComponent* ItemComponent)
{
	// 通过物品组件获取物品清单，调用重载方法
	return HasRoomForItem(ItemComponent->GetItemManifest());
}

// 检查指定物品是否有足够空间放入背包
FInv_SlotAvailabilityResult UInv_InventoryGrid::HasRoomForItem(const UInv_InventoryItem* Item, const int32 StackAmountOverride)
{
	// 通过物品获取物品清单，调用重载方法
	return HasRoomForItem(Item->GetItemManifest(), StackAmountOverride);
}

// 检查指定物品清单（Manifest）是否有足够空间放入背包
FInv_SlotAvailabilityResult UInv_InventoryGrid::HasRoomForItem(const FInv_ItemManifest& Manifest, const int32 StackAmountOverride)
{
	FInv_SlotAvailabilityResult Result;

	// 判断物品是否可堆叠
	const FInv_StackableFragment* StackableFragment = Manifest.GetFragmentOfType<FInv_StackableFragment>();
	Result.bStackable = StackableFragment != nullptr;

	// 获取最大堆叠数量和待放入数量
	const int32 MaxStackSize = StackableFragment ? StackableFragment->GetMaxStackSize() : 1;
	int32 AmountToFill = StackableFragment ? StackableFragment->GetStackCount() : 1;
	if (StackAmountOverride != -1 && Result.bStackable)
	{
		AmountToFill = StackAmountOverride;
	}

	TSet<int32> CheckedIndices; // 已检查过的格子索引集合

	// 遍历所有格子，查找可用空间
	for (const auto& GridSlot : GridSlots)
	{
		// 如果已无剩余物品需要放入，提前退出
		if (AmountToFill == 0) break;

		// 跳过已被占用或已检查的格子
		if (InIndexClaimed(CheckedIndices, GridSlot->GetIndex())) continue;

		// 检查物品尺寸是否能放入当前格子起点
		if (!IsInGridBounds(GridSlot->GetIndex(), GetItemDimensions(Manifest))) continue;

		TSet<int32> TentativelyClaimed; // 临时占用的格子索引
		// 检查当前格子及其覆盖范围是否满足放置条件
		if (!HasRoomAtItem(GridSlot, GetItemDimensions(Manifest), CheckedIndices, TentativelyClaimed, Manifest.GetItemType(), MaxStackSize))
		{
			continue;
		}

		// 计算当前格子可放入的数量
		const int32 AmountToFillInSlot = DetermineFillAmountForSlot(Result.bStackable, MaxStackSize, AmountToFill, GridSlot);
		if (AmountToFillInSlot == 0) continue;

		// 标记已占用的格子
		CheckedIndices.Append(TentativelyClaimed);

		// 记录本次可用空间信息
		Result.TotalRoomToFill += AmountToFillInSlot;
		Result.SlotAvailabilities.Emplace(
			FInv_SlotAvailability{
				HasValidItem(GridSlot) ? GridSlot->GetUpperLeftIndex() : GridSlot->GetIndex(),
				Result.bStackable ? AmountToFillInSlot : 0,
				HasValidItem(GridSlot)
			}
		);

		// 更新剩余待放入数量
		AmountToFill -= AmountToFillInSlot;
		// 记录剩余待放入数量
		Result.Remainder = AmountToFill;
	}
	return Result;
}

// 检查指定格子及其覆盖范围是否有足够空间放置物品
bool UInv_InventoryGrid::HasRoomAtItem(const UInv_GridSlot* GridSlot,
	const FIntPoint& Dimensions,
	const TSet<int32>& CheckedIndices,
	TSet<int32>& OutTentativelyClaimed,
	const FGameplayTag& ItemType,
	const int32 MaxStackSize)
{
	bool bHasRoomAtIndex = true;

	// 遍历物品所占的所有格子
	UInv_InventoryStatics::ForEach2D(GridSlots, GridSlot->GetIndex(), Dimensions, Columns, [&](const UInv_GridSlot* SubGridSlot)
		{
			// 检查每个子格子的约束条件
			if (CheckSlotConstraints(GridSlot, SubGridSlot, CheckedIndices, OutTentativelyClaimed, ItemType, MaxStackSize))
			{
				OutTentativelyClaimed.Add(SubGridSlot->GetIndex());
			}
			else
			{
				bHasRoomAtIndex = false;
			}
		});

	return bHasRoomAtIndex;
}

// 检查单个格子是否满足放置物品的约束条件
bool UInv_InventoryGrid::CheckSlotConstraints(const UInv_GridSlot* GridSlot,
	const UInv_GridSlot* SubGridSlot,
	const TSet<int32>& CheckedIndices,
	TSet<int32>& OutTentativelyClaimed,
	const FGameplayTag& ItemType,
	const int32 MaxStackSize) const
{
	// 已被占用则不可用
	if (InIndexClaimed(CheckedIndices, SubGridSlot->GetIndex())) return false;

	// 如果格子为空，则可用
	if (!HasValidItem(SubGridSlot))
	{
		OutTentativelyClaimed.Add(SubGridSlot->GetIndex());
		return true;
	}

	// 仅允许堆叠到左上角格子
	if (!IsUpperLeftSlot(GridSlot, SubGridSlot)) return false;

	// 检查物品是否可堆叠
	const UInv_InventoryItem* SubItem = SubGridSlot->GetInventoryItem().Get();
	if (!SubItem->IsStackable()) return false;

	// 检查物品类型是否一致
	if (!DoesItemTypeMatch(SubItem, ItemType)) return false;

	// 检查堆叠数量是否已达上限
	if (GridSlot->GetStackCount() >= MaxStackSize) return false;

	return true;
}

// 获取物品在网格中的尺寸（占用格子数）
FIntPoint UInv_InventoryGrid::GetItemDimensions(const FInv_ItemManifest& Manifest) const
{
	const FInv_GridFragment* GridFragment = Manifest.GetFragmentOfType<FInv_GridFragment>();
	return GridFragment ? GridFragment->GetGridSize() : FIntPoint(1, 1);
}

// 检查格子中是否有有效物品
bool UInv_InventoryGrid::HasValidItem(const UInv_GridSlot* GridSlot) const
{
	return GridSlot->GetInventoryItem().IsValid();
}

// 检查物品类型是否完全匹配
bool UInv_InventoryGrid::DoesItemTypeMatch(const UInv_InventoryItem* SubItem, const FGameplayTag& ItemType) const
{
	return SubItem->GetItemManifest().GetItemType().MatchesTagExact(ItemType);
}

// 检查物品尺寸是否在网格范围内
bool UInv_InventoryGrid::IsInGridBounds(const int32 StartIndex, const FIntPoint& ItemDimensions) const
{
	if (StartIndex < 0 || StartIndex >= GridSlots.Num()) return false;
	const int32 EndColumn = (StartIndex % Columns) + ItemDimensions.X;
	const int32 EndRow = (StartIndex / Columns) + ItemDimensions.Y;
	return EndColumn <= Columns && EndRow <= Rows;
}

// 计算当前格子可放入的物品数量（堆叠或单个）
int32 UInv_InventoryGrid::DetermineFillAmountForSlot(const bool bStackable, const int32 MaxStackSize, const int32 AmountToFill, const UInv_GridSlot* GridSlot)const
{
	const int32 RoomInSlot = MaxStackSize - GetStackAmount(GridSlot);
	return bStackable ? FMath::Min(AmountToFill, RoomInSlot) : 1;
}

// 获取当前格子的堆叠数量（如果是多格物品则取左上角格子的数量）
int32 UInv_InventoryGrid::GetStackAmount(const UInv_GridSlot* GridSlot) const
{
	// 默认取当前格子的堆叠数量
	int32 CurrentSlotStackCount = GridSlot->GetStackCount();
	// 如果当前格子不是左上角，则取左上角格子的堆叠数量
	if (const int32 UpperLeftIndex = GridSlot->GetUpperLeftIndex(); UpperLeftIndex != INDEX_NONE)
	{
		// 获取左上角格子
		UInv_GridSlot* UpperLeftGridSlot = GridSlots[UpperLeftIndex];
		// 取左上角格子的堆叠数量
		CurrentSlotStackCount = UpperLeftGridSlot->GetStackCount();
	}
	// 返回最终的堆叠数量
	return CurrentSlotStackCount;
}

bool UInv_InventoryGrid::IsRightClick(const FPointerEvent& MouseEvent) const
{
	return MouseEvent.GetEffectingButton() == EKeys::RightMouseButton;
}

bool UInv_InventoryGrid::IsLeftClick(const FPointerEvent& MouseEvent) const
{
	return MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton;
}

void UInv_InventoryGrid::PickUp(UInv_InventoryItem* ClickedInventoryItem, const int32 GridIndex)
{
	// 分配悬停物品值
	AssignHoverItem(ClickedInventoryItem, GridIndex, GridIndex);
	// 从网格中移除被点击的物品
	RemoveItemFromGrid(ClickedInventoryItem, GridIndex);
}
void UInv_InventoryGrid::AssignHoverItem(UInv_InventoryItem* InventoryItem, const int32 GridIndex, const int32 PreviousGridIndex)
{
	// 这里面做的是,创建了一个悬停物品,并且把这个悬停物品的图片,大小,网格尺寸,物品等信息都赋值给了这个悬停物品
	AssignHoverItem(InventoryItem);

	// 记录上一个格子索引
	HoverItem->SetPreviousGridIndex(PreviousGridIndex);
	// 更新悬停物品的堆叠数量显示
	HoverItem->UpdateStackCount(InventoryItem->IsStackable() ? GridSlots[GridIndex]->GetStackCount() : 0);

}
void UInv_InventoryGrid::AssignHoverItem(UInv_InventoryItem* InventoryItem)
{
	// 如果悬停物品不存在,则创建悬停物品
	if (!IsValid(HoverItem))
	{
		// 创建悬停物品
		HoverItem = CreateWidget<UInv_HoverItem>(GetOwningPlayer(), HoverItemClass);
	}
	// 获取物品的网格和图像片段
	const FInv_GridFragment* GridFragment = GetFragment<FInv_GridFragment>(InventoryItem, FragmentTags::GridFragment);
	const FInv_ImageFragment* ImageFragment = GetFragment<FInv_ImageFragment>(InventoryItem, FragmentTags::IconFragment);
	if (!GridFragment || !ImageFragment) return;

	// 得到格子片段的大小
	const FVector2D DrawSize = GetDrawSize(GridFragment);

	FSlateBrush IconBrush;
	IconBrush.SetResourceObject(ImageFragment->GetIcon());
	IconBrush.DrawAs = ESlateBrushDrawType::Image;
	// 格子的大小 * 获取当前视口（Viewport）的缩放比例
	IconBrush.ImageSize = DrawSize * UWidgetLayoutLibrary::GetViewportScale(this);
	// 设置悬停物品的图像
	HoverItem->SetImageBrush(IconBrush);
	// 设置悬停物品的网格尺寸
	HoverItem->SetGridDimensions(GridFragment->GetGridSize());
	// 设置悬停物品的Item
	HoverItem->SetInventoryItem(InventoryItem);
	// 设置悬停物品的堆叠
	HoverItem->SetIsStackable(InventoryItem->IsStackable());

	// 将鼠标图片更改为这个悬停物品
	GetOwningPlayer()->SetMouseCursorWidget(EMouseCursor::Default, HoverItem);
}

void UInv_InventoryGrid::OnHide()
{
	PutHoverItemBack();
}

void UInv_InventoryGrid::RemoveItemFromGrid(UInv_InventoryItem* InventoryItem, const int32 GridIndex)
{
	const FInv_GridFragment* GridFragment = GetFragment<FInv_GridFragment>(InventoryItem, FragmentTags::GridFragment);
	if (!GridFragment) return;
	// 遍历物品所占的所有格子，清除物品和堆叠数量
	UInv_InventoryStatics::ForEach2D(GridSlots, GridIndex, GridFragment->GetGridSize(), Columns, [&](UInv_GridSlot* GridSlot)
		{
			// 移除物品控件
			GridSlot->SetInventoryItem(nullptr);
			// 设置左上角索引为无效
			GridSlot->SetUpperLeftIndex(INDEX_NONE);
			// 将格子状态设置为空闲
			GridSlot->SetUnoccupiedTexture();
			// 设置当前这个格子为可用
			GridSlot->SetAvailable(true);
			// 重置堆叠数量
			GridSlot->SetStackCount(0);
		}
	);
	// 检测 SlottedItems 是否包含了 GridIndex
	if (SlottedItems.Contains(GridIndex))
	{
		// 保存这个找到的物品
		TObjectPtr<UInv_SlottedItem> FoundSlottedItem;
		// 移除这个物品,并且把这个物品赋值给 FoundSlottedItem
		SlottedItems.RemoveAndCopyValue(GridIndex, FoundSlottedItem);
		FoundSlottedItem->RemoveFromParent();
	}
}

// 响应物品堆叠增加事件
// 当有物品堆叠数量发生变化时（如拾取、合并等），调用此方法处理背包格子的堆叠更新或新物品添加
void UInv_InventoryGrid::AddStacks(const FInv_SlotAvailabilityResult& Result)
{
	// 步骤1：判断物品是否属于当前背包分类（如武器、消耗品等），不属于则直接返回，不做任何处理
	if (!MatchesCategory(Result.Item.Get())) return;

	// 步骤2：遍历所有可用的槽位信息（Result.SlotAvailabilities 记录了本次堆叠操作涉及到的所有格子）
	for (const FInv_SlotAvailability& Availability : Result.SlotAvailabilities)
	{
		if (Availability.bItemAtIndex)
		{
			// 情况1：该索引已有物品（即为堆叠）
			// 1.1 获取目标格子和对应的物品控件
			UInv_GridSlot* GridSlot = GridSlots[Availability.Index];
			UInv_SlottedItem* SlottedItem = SlottedItems.FindChecked(Availability.Index);
			// 1.2 更新物品控件的堆叠数量显示（UI显示）
			SlottedItem->UpdateStackCount(GridSlot->GetStackCount() + Availability.AmountToFill);
			// 1.3 更新格子数据的堆叠数量（数据层）
			GridSlot->SetStackCount(GridSlot->GetStackCount() + Availability.AmountToFill);
		}
		else
		{
			// 情况2：该索引为空，需要新建物品控件并放入
			// 2.1 在指定索引处新建物品控件（UI）
			AddItemAtIndex(Result.Item.Get(), Availability.Index, Result.bStackable, Availability.AmountToFill);
			// 2.2 同步更新格子状态（如设置物品、堆叠数、占用状态等，数据层）
			UpdateGridSlots(Result.Item.Get(), Availability.Index, Result.bStackable, Availability.AmountToFill);
		}
	}
}

// Widget 生命周期：构造函数
void UInv_InventoryGrid::NativeConstruct()
{
	Super::NativeConstruct();

	// 构造网格格子
	ContructGrid();
	// 获取背包组件
	InventoryComponent = UInv_InventoryStatics::GetInventoryComponent(GetOwningPlayer());
	// 绑定物品添加事件
	InventoryComponent->OnItemAdded.AddDynamic(this, &ThisClass::AddItem);
	// 绑定物品堆叠事件
	InventoryComponent->OnStackChanged.AddDynamic(this, &ThisClass::AddStacks);
	InventoryComponent->OnInventoryMenuToggled.AddDynamic(this, &ThisClass::OnInventoryMenuToggled);

}
void UInv_InventoryGrid::OnInventoryMenuToggled(bool bOpen)
{
	if (!bOpen)
	{
		// 把悬浮物品放回背包
		PutHoverItemBack();
	}
}
void UInv_InventoryGrid::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 画板的位置
	const FVector2D CanvasPosition = UInv_WidgetUtils::GetWidgetPosition(CanvasPanel);
	// 鼠标位置
	const FVector2D MousePosition = UWidgetLayoutLibrary::GetMousePositionOnViewport(GetOwningPlayer());

	// 检测鼠标是否在画布内(背包中)
	if (CursorExitedCanvas(CanvasPosition, UInv_WidgetUtils::GetWidgetSize(CanvasPanel), MousePosition))
	{
		return;
	}

	// 更新方框的参数
	UpdateTileParameters(CanvasPosition, MousePosition);
}

void UInv_InventoryGrid::UpdateTileParameters(const FVector2D& CanvasPosition, const FVector2D& MousePosition)
{
	// 如果鼠标不在画布上,则直接返回
	if (!bMouseWithInCanvas) return;

	/* 计算方框的象限 */
	const FIntPoint HoveredTileCoordintes = CalculateHoveredCoordinates(CanvasPosition, MousePosition);
	// 设置上一个方框坐标
	LastTileParameters = TileParameters;

	// 设置当前的方框坐标
	TileParameters.TileCoordinats = HoveredTileCoordintes;

	// 设置当前的方框索引
	TileParameters.TileIndex = UInv_WidgetUtils::GetIndexFromPosition(HoveredTileCoordintes, Columns);

	// 计算鼠标所在位置的象限
	TileParameters.TileQuadrant = CalculateTileQuadrent(CanvasPosition, MousePosition);
	/* 处理网格单元格的高亮/取消高亮 */
	OnTileParametersUpdated(TileParameters);
}

void UInv_InventoryGrid::OnPopUpMenuSplit(int32 SplitAmount, int32 Index)
{
	/* 处理被分割的对象的数量 */
	// 判断当前点击的这个物品是否有效
	UInv_InventoryItem* RightClickedItem = GridSlots[Index]->GetInventoryItem().Get();
	if (!IsValid(RightClickedItem))return;
	// 判断是否有堆叠
	if (!RightClickedItem->IsStackable())return;
	// 获取这个物品的左上角索引
	const int32 UpperLeftIndex = GridSlots[Index]->GetUpperLeftIndex();
	// 获得左上角索引的这个格子
	UInv_GridSlot* UpperLeftGridSlot = GridSlots[UpperLeftIndex];
	// 获得这个格子的堆叠数量
	const int32 StackCount = UpperLeftGridSlot->GetStackCount();
	// 用这个堆叠数量 减去 被分割的数量
	const int32 NewStackCount = StackCount - SplitAmount;
	// 设置这个格子的新数量
	UpperLeftGridSlot->SetStackCount(NewStackCount);
	// 更新UI
	SlottedItems.FindChecked(UpperLeftIndex)->UpdateStackCount(NewStackCount);

	// 分割完成后,要把分割的物品传给悬停组件上
	AssignHoverItem(RightClickedItem, UpperLeftIndex, UpperLeftIndex);
	// 更新悬停组件上的堆叠数量
	HoverItem->UpdateStackCount(SplitAmount);
}

void UInv_InventoryGrid::OnPopUpMenuDrop(int32 Index)
{
	// 确定这个右键点击的物品是有效的
	UInv_InventoryItem* RightClickedItem = GridSlots[Index]->GetInventoryItem().Get();
	if (!IsValid(RightClickedItem))return;

	// 先把这个物品赋给悬停物品(因为还有可能会拖动物品到背包外丢弃物品的操作)
	PickUp(RightClickedItem, Index);

	// 丢弃物品
	DropItem();
}

void UInv_InventoryGrid::OnPopUpMenuConsume(int32 Index)
{
	// 获得右键点击的物品
	UInv_InventoryItem* RightClickedItem = GridSlots[Index]->GetInventoryItem().Get();
	if (!IsValid(RightClickedItem))return;

	// 获得这个物品的左上角索引
	const int32 UpperLeftIndex = GridSlots[Index]->GetUpperLeftIndex();
	UInv_GridSlot* UpperLeftGridSlot = GridSlots[UpperLeftIndex];
	// 消耗物品
	const int32 NewStackCount = UpperLeftGridSlot->GetStackCount() - 1;
	// 更新格子堆叠数量
	UpperLeftGridSlot->SetStackCount(NewStackCount);
	// 更新UI
	SlottedItems.FindChecked(UpperLeftIndex)->UpdateStackCount(NewStackCount);

	// 告诉服务器我要消耗这个物品了
	InventoryComponent->Server_ConsumeItem(RightClickedItem);

	// 如果这个物品的堆叠数量为0,则从格子中移除这个物品
	if (NewStackCount <= 0)
	{
		RemoveItemFromGrid(RightClickedItem, Index);
	}
}

void UInv_InventoryGrid::OnTileParametersUpdated(const FInv_TileParameters& Parameters)
{
	// 当前这个悬停的东西不能为空
	if (!IsValid(HoverItem))return;

	// 获得悬浮物品的网格尺寸
	const FIntPoint Dimensions = HoverItem->GetGridDimensions();

	// 计算高亮的起始坐标
	const FIntPoint StartingCoordinate = CalculateStartingCoordinate(Parameters.TileCoordinats, Dimensions, Parameters.TileQuadrant);
	// 获得 用这个物品高亮的起始位置.和列数,计算出这个物品的要放置的格子索引
	// 比如说,这是一个3*3的背包,当拖住一个2*2的物品在里面,里面1的位置是物品占用的格子,而这个占用的格子的左上角,是这个物品要放置的索引位置
	//[0,0,0]   [0,1,1]
	//[0,0,0]	[0,1,1]
	//[0,0,0]	[0,0,0]
	ItemDropIndex = UInv_WidgetUtils::GetIndexFromPosition(StartingCoordinate, Columns);

	// 检查这个悬停位置的返回结果(该位置是否可用,左上角的索引是什么)
	CurrentQueryResult = CheckHoverPosition(StartingCoordinate, Dimensions);

	// 如果当前的查询结果中有空间,则高亮显示这些区域
	if (CurrentQueryResult.bHasSpace)
	{
		// 高亮显示这些区域
		HighlightSlots(ItemDropIndex, Dimensions);
		return;
	}
	// 取消高亮插槽
	UnHighlightSlots(LastHighlightedIndex, LastHighlightedDimensions);

	// 检查这个物品是否是有效的,并且这个物品的左上角索引是有效的
	if (CurrentQueryResult.ValidItem.IsValid() && GridSlots.IsValidIndex(CurrentQueryResult.UpperLeftIndex))
	{
		/* 这一段实现,当鼠标拖拽一个物品到另一个物品上,被悬停的物品变成灰色  */
		// 如果当前这个有效位置只有一个Item,我们可以堆叠,或者交换
		const FInv_GridFragment* GridFragment = GetFragment<FInv_GridFragment>(CurrentQueryResult.ValidItem.Get(), FragmentTags::GridFragment);
		// 如果获取片段失败则返回
		if (!GridFragment) return;
		// 设置为无法使用状态
		ChangeHoverType(CurrentQueryResult.UpperLeftIndex, GridFragment->GetGridSize(), EInv_GridSlotState::GrayedOut);

	}
}

FInv_SpaceQueryResult UInv_InventoryGrid::CheckHoverPosition(const FIntPoint& Position, const FIntPoint& Dimensions)
{
	FInv_SpaceQueryResult Result;

	// 检查物品尺寸是否在网格范围内
	// 使用UInv_WidgetUtils工具类将位置转换为索引，然后检查边界
	if (!IsInGridBounds(UInv_WidgetUtils::GetIndexFromPosition(Position, Columns), Dimensions)) return Result;
	// 设置这个格子为有效格子(这个是默认设置,后面会进行一些判断,如果出现了非法的,则需要将这个属性设置为false)
	Result.bHasSpace = true;

	// 用于存储所有被占用的物品左上角索引
	// 使用TSet自动去重，确保每个物品只记录一次
	TSet<int32> OccupiedUpperLeftIndices;

	// 使用静态工具类遍历指定区域内的所有格子
	UInv_InventoryStatics::ForEach2D(
		GridSlots,                              // 网格槽位数组
		UInv_WidgetUtils::GetIndexFromPosition(Position, Columns), // 起始索引
		Dimensions,                             // 遍历范围
		Columns,                                // 网格列数
		[&](const UInv_GridSlot* GridSlot)      // Lambda 回调函数，处理每个格子
		{
			// 检查当前格子中的物品是否有效
			if (GridSlot->GetInventoryItem().IsValid())
			{
				// 记录这个物品的左上角索引
				OccupiedUpperLeftIndices.Add(GridSlot->GetUpperLeftIndex());
				// 标记为没有可用空间
				Result.bHasSpace = false;
			}
		}
	);
	// 如果只发现一个物品占据了这个区域
	if (OccupiedUpperLeftIndices.Num() == 1)
	{
		// 获取这个物品的索引
		const int32 Index = *OccupiedUpperLeftIndices.CreateConstIterator();
		// 设置返回结果中的有效物品和其左上角索引
		// 这用于实现物品交换逻辑
		Result.ValidItem = GridSlots[Index]->GetInventoryItem();
		Result.UpperLeftIndex = GridSlots[Index]->GetUpperLeftIndex();
	}

	// 返回最终的查询结果
	return Result;
}

bool UInv_InventoryGrid::CursorExitedCanvas(const FVector2D& BoundaryPos, const FVector2D& BoundarySize, const FVector2D& Location)
{
	// 把当前这帧的鼠标位置赋值给上一帧
	bLastMouseWithInCanvas = bMouseWithInCanvas;
	// 检查鼠标是否在背包中
	bMouseWithInCanvas = UInv_WidgetUtils::IsWithInBounds(BoundaryPos, BoundarySize, Location);
	if (!bMouseWithInCanvas && bLastMouseWithInCanvas) // 上一帧在背包中,这一帧不在
	{
		// 取消高亮
		UnHighlightSlots(LastHighlightedIndex, LastHighlightedDimensions);
		return true;
	}

	return false;
}

void UInv_InventoryGrid::HighlightSlots(const int32 Index, const FIntPoint& Dimensions)
{
	// 检查鼠标是否在画布范围内，如果不在则直接返回
	if (!bMouseWithInCanvas) return;

	// 先取消之前高亮的格子（避免多重高亮）
	UnHighlightSlots(LastHighlightedIndex, LastHighlightedDimensions);

	// 使用静态工具类遍历指定区域内的所有格子
	UInv_InventoryStatics::ForEach2D(
		GridSlots,          // 格子数组
		Index,              // 起始索引
		Dimensions,         // 高亮区域尺寸
		Columns,            // 网格总列数
		[&](UInv_GridSlot* GridSlot)  // Lambda 回调函数
		{
			// 为每个格子设置被占用的纹理（高亮显示）
			GridSlot->SetOccupiedTexture();
		}
	);

	// 记录当前高亮的参数（用于后续取消高亮）
	LastHighlightedIndex = Index;
	LastHighlightedDimensions = Dimensions;

}

void UInv_InventoryGrid::UnHighlightSlots(const int32 Index, const FIntPoint& Dimensions)
{
	// 使用静态工具类遍历指定区域内的所有格子
	UInv_InventoryStatics::ForEach2D(
		GridSlots,          // 格子数组
		Index,              // 起始索引
		Dimensions,         // 区域尺寸
		Columns,            // 网格总列数
		[&](UInv_GridSlot* GridSlot)  // Lambda 回调函数
		{
			// 根据格子当前状态设置纹理
			if (GridSlot->IsAvailable())
			{
				// 如果格子可用，设置为未占用纹理（默认状态）
				GridSlot->SetUnoccupiedTexture();
			}
			else
			{
				// 如果格子已被占用，保持被占用纹理
				GridSlot->SetOccupiedTexture();
			}
		}
	);
}

void UInv_InventoryGrid::ChangeHoverType(const int32 Index, const FIntPoint& Dimensions, EInv_GridSlotState GridSlotState)
{
	// 1. 先取消之前高亮显示的格子
	// 使用上次记录的索引和尺寸来取消高亮
	UnHighlightSlots(LastHighlightedIndex, LastHighlightedDimensions);

	// 2. 遍历受影响的格子并设置新状态
	// 使用静态工具函数ForEach2D在2D网格上进行遍历
	UInv_InventoryStatics::ForEach2D(
		GridSlots,          // 网格槽数组
		Index,              // 起始索引
		Dimensions,         // 尺寸（宽x高）
		Columns,            // 网格总列数
		[state = GridSlotState](UInv_GridSlot* GridSlot)  // Lambda 函数，捕获当前状态
		{
			// 根据状态类型设置不同的纹理
			switch (state)
			{
			case EInv_GridSlotState::Unoccupied: // 未占用状态
				GridSlot->SetUnoccupiedTexture();  // 设置未占用纹理
				break;
			case EInv_GridSlotState::Occupied:    // 占用状态
				GridSlot->SetOccupiedTexture();   // 设置占用纹理
				break;
			case EInv_GridSlotState::Selected:    // 被选中状态
				GridSlot->SetSelectedTexture();   // 设置选中纹理
				break;
			case EInv_GridSlotState::GrayedOut:   // 无效状态（灰色显示）
				GridSlot->SetGrayedOutTexture();  // 设置灰色纹理
				break;
			default:
				break;  // 默认情况不做处理
			}
		}
	);

	// 3. 更新记录的最后高亮索引和尺寸
	// 用于下次取消高亮时使用
	LastHighlightedIndex = Index;
	LastHighlightedDimensions = Dimensions;
}

FIntPoint UInv_InventoryGrid::CalculateStartingCoordinate(const FIntPoint& Coordinate, const FIntPoint& Dimensions, const EInv_TileQuadrant Quadrant)
{
	// 获得 横向的格子是否为偶数还是奇数
	const int32 HasEvenWidth = Dimensions.X % 2 == 0 ? 1 : 0;
	// 获得纵向的格子是否为偶数还是奇数
	const int32 HasEvenHeight = Dimensions.Y % 2 == 0 ? 1 : 0;

	// 设置鼠标当前在哪个象限
	FIntPoint StartingCoord;
	switch (Quadrant)
	{
	case EInv_TileQuadrant::TopLeft:
		// 如果我们拖动物品的时候,在格子的左上角,则不移动高亮区域
		StartingCoord.X = Coordinate.X - FMath::FloorToInt(0.5f * Dimensions.X);
		StartingCoord.Y = Coordinate.Y - FMath::FloorToInt(0.5f * Dimensions.Y);
		break;
	case EInv_TileQuadrant::TopRight:
		// 如果我们拖动物品的时候,在格子的右上角,则高亮区域向右边移动一个单位
		StartingCoord.X = Coordinate.X - FMath::FloorToInt(0.5f * Dimensions.X) + HasEvenWidth;
		StartingCoord.Y = Coordinate.Y - FMath::FloorToInt(0.5f * Dimensions.Y);
		break;
	case EInv_TileQuadrant::BottomLeft:
		// 如果我们拖动物品的时候,在格子的左上角,则高亮区域向下边移动一个单位
		StartingCoord.X = Coordinate.X - FMath::FloorToInt(0.5f * Dimensions.X);
		StartingCoord.Y = Coordinate.Y - FMath::FloorToInt(0.5f * Dimensions.Y) + HasEvenWidth;
		break;
	case EInv_TileQuadrant::BottomRight:
		// 如果我们拖动物品的时候,在格子的右上角,则高亮区域向右边移动一个单位,然后再向下边移动一个单位
		StartingCoord.X = Coordinate.X - FMath::FloorToInt(0.5f * Dimensions.X) + HasEvenWidth;
		StartingCoord.Y = Coordinate.Y - FMath::FloorToInt(0.5f * Dimensions.Y) + HasEvenWidth;
		break;
	default: // 一般来说,根本不会走到这里
		UE_LOG(LogInventory, Error, TEXT("Inv_InventoryGrid in CalculateStartingCoordinate Invalid Quadrant"));
		return FIntPoint(-1, -1);
	}
	return StartingCoord;
}

FIntPoint UInv_InventoryGrid::CalculateHoveredCoordinates(const FVector2D& CanvasPosition, const FVector2D& MousePosition) const
{
	// 假设：
	// TileSize = 80.0f;  // 每个物品格子是 80x80 像素
	// CanvasPosition = FVector2D(100, 200);  // 网格起始位置
	// MousePosition = FVector2D(300, 400);   // 鼠标当前位置

	// 计算悬停的格子：
	// FIntPoint HoveredTile = CalculateHoveredCoordinates(CanvasPosition, MousePosition);
	// 结果：
	// X = Floor((300 - 100) / 80) = Floor(2.5) = 2
	// Y = Floor((400 - 200) / 80) = Floor(2.5) = 2
	// HoveredTile = (2, 2)
	//UE_LOG(LogTemp, Warning, TEXT("CanvasPosition: (%f, %f), MousePosition: (%f, %f)"), CanvasPosition.X, CanvasPosition.Y, MousePosition.X, MousePosition.Y);
	return FIntPoint{
		static_cast<int32>(FMath::FloorToInt((MousePosition.X - CanvasPosition.X) / TileSize)),
		static_cast<int32>(FMath::FloorToInt((MousePosition.Y - CanvasPosition.Y) / TileSize))
	};
}

EInv_TileQuadrant UInv_InventoryGrid::CalculateTileQuadrent(const FVector2D& CanvasPosition, const FVector2D& MousePosition) const
{
	// 计算当前方框的相对位置
	// ​MousePosition.X - CanvasPosition.X: 计算鼠标相对于网格左上角的X坐标
	const float TileLocalX = FMath::Fmod((MousePosition.X - CanvasPosition.X), TileSize);
	const float TileLocalY = FMath::Fmod((MousePosition.Y - CanvasPosition.Y), TileSize);

	// 确定鼠标所在的象限
	const bool bIsTop = TileLocalY < TileSize / 2.f; // 如果y在上半部分,则设为Top
	const bool bIsLeft = TileLocalX < TileSize / 2.f; // 如果x在左半部分,则设为Left

	EInv_TileQuadrant HoveredTileQuadrant{ EInv_TileQuadrant::None };
	if (bIsTop && bIsLeft)
	{
		HoveredTileQuadrant = EInv_TileQuadrant::TopLeft;
	}
	else if (bIsTop && !bIsLeft)
	{
		HoveredTileQuadrant = EInv_TileQuadrant::TopRight;
	}
	else if (!bIsTop && bIsLeft)
	{
		HoveredTileQuadrant = EInv_TileQuadrant::BottomLeft;
	}
	else // if(!bIsTop && !bIsLeft)
	{
		HoveredTileQuadrant = EInv_TileQuadrant::BottomRight;
	}

	return HoveredTileQuadrant;
}

// 添加物品到背包
void UInv_InventoryGrid::AddItem(UInv_InventoryItem* Item)
{
	// 检查物品是否符合分类要求
	if (!MatchesCategory(Item)) return;

	// 检查空间
	FInv_SlotAvailabilityResult Result = HasRoomForItem(Item);

	// 添加物品到可用位置
	AddItemToIndices(Result, Item);
}

void UInv_InventoryGrid::OnSlottedItemClicked(int32 GridIndex, const FPointerEvent& MouseEvent)
{
	// 当点击插槽的时候,隐藏信息描述
	UInv_InventoryStatics::ItemUnhovered(GetOwningPlayer());

	// 确保 这个格子中的 这个索引的有效的
	check(GridSlots.IsValidIndex(GridIndex));
	// 得到这个索引下的物品
	UInv_InventoryItem* ClickedInventoryItem = GridSlots[GridIndex]->GetInventoryItem().Get();

	// 创建悬停菜单,然后把这个物品的信息都传入到悬停菜单中
	// 只有在没有悬停菜单的时候,才创建悬停菜单.并且是左键点击的情况下
	if (!IsValid(HoverItem) && IsLeftClick(MouseEvent))
	{
		// 拾取 (实现背包中拖动物品,当鼠标点击物品,则物品会被拾取)
		PickUp(ClickedInventoryItem, GridIndex);
		return;
	}

	// 如果是右键点击的话,我们就要弹出PopUp的那个组件,里面有拆分、使用、丢弃等等功能
	if (IsRightClick(MouseEvent))
	{
		// 创建下拉菜单
		CreateItemPopUp(GridIndex);
		return;
	}

	// 检查当前悬停的物品是否与点击的物品是同一可堆叠类型
	if (IsSameStackable(ClickedInventoryItem))
	{
		// 获取被点击槽位当前的物品堆叠数量
		const int32 ClickedStackCount = GridSlots[GridIndex]->GetStackCount();
		// 从被点击物品的清单中获取可堆叠片段信息
		// 如果物品不可堆叠，StackableFragment将为nullptr
		const FInv_StackableFragment* StackableFragment =
			ClickedInventoryItem->GetItemManifest().GetFragmentOfType<FInv_StackableFragment>();
		// 获取该物品的最大堆叠数量，如果没有堆叠片段则默认为1（不可堆叠）
		const int32 MaxStackSize = StackableFragment ? StackableFragment->GetMaxStackSize() : 1;
		// 计算被点击槽位剩余可堆叠空间
		const int32 RoomInClickedSlot = MaxStackSize - ClickedStackCount;
		// 获取当前悬停物品的堆叠数量
		const int32 HoveredStackCount = HoverItem->GetStackCount();
		// 判断是否需要交换堆叠数量（而不是增加堆叠）
		// 条件：被点击槽位已满 && 悬停物品未达到最大堆叠
		if (ShouldSwapStackCounts(RoomInClickedSlot, HoveredStackCount, MaxStackSize))
		{
			// 执行堆叠数量交换：
			// 将被点击物品的数量设为悬停物品的数量
			// 将悬停物品的数量设为被点击物品的原数量
			SwapStackCounts(ClickedStackCount, HoveredStackCount, GridIndex);
			return;
		}

		// 判断是否应该完全消耗悬停物品的堆叠（将悬停物品全部放入目标槽位）
		if (ShouldConsumeHoverItemStacks(HoveredStackCount, RoomInClickedSlot))
		{
			// 消耗悬停物品的堆叠
			ConsumeHoverItemStacks(ClickedStackCount, HoveredStackCount, GridIndex);
			return;
		}
		// 判断是否无法完全消耗悬停物品的堆叠（将悬停物品放入目标槽位后,还会剩余几个物品）
		if (ShouldFillInStack(HoveredStackCount, RoomInClickedSlot))
		{
			// 执行部分堆叠填充：
			FillInStack(RoomInClickedSlot, HoveredStackCount - RoomInClickedSlot, GridIndex);
			return;
		}

		// 点击的插槽已经满了,不做任何操作
		if (RoomInClickedSlot == 0)
		{
			return;
		}

	}
	// 请确保我们能够用有效的物品进行交换。 
	if (CurrentQueryResult.ValidItem.IsValid())
	{
		// 交换物品
		SwapWithHoverIteam(ClickedInventoryItem, GridIndex);

	}
}
void UInv_InventoryGrid::CreateItemPopUp(const int32 GridIndex)
{
	// 获取右键点击的物品
	// GetEvenIfUnreachable() 获取指针即使对象可能不可达
	UInv_InventoryItem* RightClickedItem = GridSlots[GridIndex]->GetInventoryItem().GetEvenIfUnreachable();

	// 检查物品是否有效
	if (!IsValid(RightClickedItem)) return;
	// 如果已经有下拉菜单了,就直接返回
	if (IsValid(GridSlots[GridIndex]->GetItemPopUp())) return;


	// 创建弹出菜单控件
	// CreateWidget 是UE创建控件的标准方法：
	// 参数1: 指定拥有者(this表示当前InventoryGrid对象)
	// 参数2: 指定要创建的控件类(ItemPopUpClass)
	ItemPopUp = CreateWidget<UInv_ItemPopUp>(this, ItemPopUpClass);

	// 对这个小格子中设置有下拉菜单了
	GridSlots[GridIndex]->SetItemPopUp(ItemPopUp);

	// 将弹出菜单添加到画布面板中
	// OwningCanvasPanel 是持有当前网格的父级画布面板
	// AddChild 将控件添加到父容器的子项列表中
	OwningCanvasPanel->AddChild(ItemPopUp);

	// 获取弹出菜单的CanvasSlot（画布插槽）
	// UCanvasPanelSlot 是专门用于在CanvasPanel中定位控件的特殊Slot类
	// 它包含位置、大小、锚点等布局信息
	// UWidgetLayoutLibrary::SlotAsCanvasSlot 将普通Slot转换为CanvasPanelSlot
	UCanvasPanelSlot* CanvasSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(ItemPopUp);

	// 获取鼠标在视口的位置
	// UWidgetLayoutLibrary 是UE提供的控件布局工具库
	// GetMousePositionOnViewport 获取鼠标在游戏视口中的绝对位置（像素坐标）
	// GetOwningPlayer() 获取拥有此控件的玩家控制器
	const FVector2D MousePosition = UWidgetLayoutLibrary::GetMousePositionOnViewport(GetOwningPlayer());

	// 设置弹出菜单位置（跟随鼠标）
	// SetPosition 设置控件在CanvasPanel中的绝对位置
	CanvasSlot->SetPosition(MousePosition - ItemPopUpOffset);

	// 设置弹出菜单大小
	// GetSizeBoxSize() 可能是自定义方法，获取弹出菜单的理想大小
	// SetSize 设置控件的尺寸
	CanvasSlot->SetSize(ItemPopUp->GetSizeBoxSize());

	// 是否要显示分割的功能 (如果数量都不够2个,就不需要分割,如果大于2个,则设置最小值跟最大值)
	const int32 SliderMax = GridSlots[GridIndex]->GetStackCount() - 1;
	if (RightClickedItem->IsStackable() && SliderMax > 0)
	{
		// 绑定分割功能
		ItemPopUp->OnSplit.BindDynamic(this, &ThisClass::OnPopUpMenuSplit);
		// 设置最小值跟最大值
		ItemPopUp->SetSliderParams(SliderMax, FMath::Max(1, GridSlots[GridIndex]->GetStackCount()) / 2);
	}
	else
	{
		// 隐藏分割功能
		ItemPopUp->CollapseSplitButton();
	}
	// 绑定丢弃功能
	ItemPopUp->OnDrop.BindDynamic(this, &ThisClass::OnPopUpMenuDrop);
	// 先判断这个物品是否是消耗品,只有消耗品才需要消耗按钮
	if (RightClickedItem->IsConsumable())
	{
		// 绑定消耗功能
		ItemPopUp->OnConsume.BindDynamic(this, &ThisClass::OnPopUpMenuConsume);
	}
	else
	{
		// 隐藏消耗按钮
		ItemPopUp->CollapaseConsumeButton();
	}
}

void UInv_InventoryGrid::PutHoverItemBack()
{
	// 1. 安全检查：确保当前存在有效的悬停物品
	if (!IsValid(HoverItem)) return;
	// 2. 检查背包是否有足够空间容纳该物品
	// 参数说明：
	// - HoverItem->GetInventoryItem(): 获取悬停物品的基础数据
	// - HoverItem->GetStackCount(): 获取当前堆叠数量
	FInv_SlotAvailabilityResult Result = HasRoomForItem(
		HoverItem->GetInventoryItem(),
		HoverItem->GetStackCount());
	// 将物品引用存入返回结果结构体
	Result.Item = HoverItem->GetInventoryItem();
	// 3. 执行实际添加操作（处理堆叠逻辑）
	AddStacks(Result);
	// 4. 清除当前悬停状态
	ClearHoverItem();
}



void UInv_InventoryGrid::DropItem()
{
	// 确定悬停物品有效
	if (!IsValid(HoverItem))return;
	if (!IsValid(HoverItem->GetInventoryItem()))return;

	// 调用服务器端的丢弃函数
	InventoryComponent->Server_DropItem(HoverItem->GetInventoryItem(), HoverItem->GetStackCount());

	// 清理悬停物品
	ClearHoverItem();
	// 显示鼠标
	ShowCursor();
}

bool UInv_InventoryGrid::HasHoverItem() const
{
	return IsValid(HoverItem);
}

UInv_HoverItem* UInv_InventoryGrid::GetHoverItem() const
{
	return HoverItem;
}

// 根据空间可用性结果，将物品添加到对应格子
void UInv_InventoryGrid::AddItemToIndices(const FInv_SlotAvailabilityResult& Result, UInv_InventoryItem* NewItem)
{
	// 遍历所有可用位置
	for (const auto& Availability : Result.SlotAvailabilities)
	{
		// 在指定索引处添加物品
		AddItemAtIndex(NewItem, Availability.Index, Result.bStackable, Availability.AmountToFill);
		// 更新格子显示
		UpdateGridSlots(NewItem, Availability.Index, Result.bStackable, Availability.AmountToFill);
	}
}

// 在指定索引处添加物品控件
void UInv_InventoryGrid::AddItemAtIndex(UInv_InventoryItem* Item, const int32 Index, const bool bStackable, const int32 StackAmount)
{
	// 获取物品的网格和图像片段
	const FInv_GridFragment* GridFragment = GetFragment<FInv_GridFragment>(Item, FragmentTags::GridFragment);
	const FInv_ImageFragment* ImageFragment = GetFragment<FInv_ImageFragment>(Item, FragmentTags::IconFragment);
	// 必须有网格和图像片段
	if (!GridFragment || !ImageFragment) return;

	// 创建物品控件
	UInv_SlottedItem* SlottedItem = CreateSlottedItem(Item, bStackable, StackAmount, GridFragment, ImageFragment, Index);

	// 添加到画布
	AddSlottedItemToCanvas(Index, GridFragment, SlottedItem);

	// 记录到SlottedItems映射
	SlottedItems.Add(Index, SlottedItem);
}

// 创建物品控件并配置属性
UInv_SlottedItem* UInv_InventoryGrid::CreateSlottedItem(UInv_InventoryItem* Item,
	const bool bStackable,
	const int32 StackAmount,
	const FInv_GridFragment* GridFragment,
	const FInv_ImageFragment* ImageFragment,
	const int32 Index
)
{
	// 创建控件
	UInv_SlottedItem* SlottedItem = CreateWidget<UInv_SlottedItem>(GetOwningPlayer(), SlottedItemClass);
	// 设置物品数据
	SlottedItem->SetInventoryItem(Item);
	// 设置图标和尺寸
	SetSlottedItemImage(SlottedItem, GridFragment, ImageFragment);
	// 设置网格索引
	SlottedItem->SetGridIndex(Index);
	// 设置堆叠属性
	SlottedItem->SetIsStackable(bStackable);
	// 更新堆叠数量（不可堆叠则为0）
	const int32 StackUpdateAmount = bStackable ? StackAmount : 0;
	// 更新堆叠数量显示
	SlottedItem->UpdateStackCount(StackUpdateAmount);
	// 绑定点击事件
	SlottedItem->OnSlottedItemClicked.AddDynamic(this, &ThisClass::OnSlottedItemClicked);
	return SlottedItem;
}

// 将物品控件添加到画布并设置位置和尺寸
void UInv_InventoryGrid::AddSlottedItemToCanvas(const int32 Index, const FInv_GridFragment* GridFragment, UInv_SlottedItem* SlottedItem) const
{
	// 添加到画布
	CanvasPanel->AddChild(SlottedItem);
	// 获取布局Slot
	UCanvasPanelSlot* CanvasSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(SlottedItem);
	// 设置控件尺寸
	CanvasSlot->SetSize(GetDrawSize(GridFragment));
	// 计算控件位置
	const FVector2D DrawPos = UInv_WidgetUtils::GetPositionFromIndex(Index, Columns) * TileSize;
	// 加上边距
	const FVector2D DrawPosWithPadding = DrawPos + FVector2D(GridFragment->GetGridPadding());
	// 设置最终位置
	CanvasSlot->SetPosition(DrawPosWithPadding);
}

// 更新指定索引及其覆盖范围内的格子状态和显示
void UInv_InventoryGrid::UpdateGridSlots(UInv_InventoryItem* NewItem, const int32 Index, bool bStackableItem, const int32 StackAmount)
{
	check(GridSlots.IsValidIndex(Index));

	// 堆叠物品时，更新堆叠数量
	if (bStackableItem)
	{
		GridSlots[Index]->SetStackCount(StackAmount);
	}

	// 获取物品网格片段
	const FInv_GridFragment* GridFragment = GetFragment<FInv_GridFragment>(NewItem, FragmentTags::GridFragment);
	// 获取物品尺寸
	const FIntPoint Dimensions = GridFragment ? GridFragment->GetGridSize() : FIntPoint(1, 1);

	// 遍历所有受影响的格子，设置物品、左上角索引、占用状态等
	UInv_InventoryStatics::ForEach2D(
		GridSlots,
		Index,
		Dimensions,
		Columns,
		[&](UInv_GridSlot* GridSlot)
		{
			GridSlot->SetInventoryItem(NewItem);
			GridSlot->SetUpperLeftIndex(Index);
			GridSlot->SetOccupiedTexture();
			GridSlot->SetAvailable(false);
		}
	);
}

// 检查索引是否已被占用
bool UInv_InventoryGrid::InIndexClaimed(const TSet<int32>& CheckedIndices, const int32 Index) const
{
	return CheckedIndices.Contains(Index);
}

// 计算物品控件的实际绘制尺寸
FVector2D UInv_InventoryGrid::GetDrawSize(const FInv_GridFragment* GridFragment) const
{
	// 计算图标实际绘制尺寸
	const float IconTileWidth = TileSize - GridFragment->GetGridPadding() * 2;
	// 返回最终尺寸
	return GridFragment->GetGridSize() * IconTileWidth;
}

// 设置物品控件的图标和尺寸
void UInv_InventoryGrid::SetSlottedItemImage(const UInv_SlottedItem* SlottedItem, const FInv_GridFragment* GridFragment, const FInv_ImageFragment* ImageFragment) const
{
	FSlateBrush Brush;
	Brush.SetResourceObject(ImageFragment->GetIcon()); // 设置图标资源
	Brush.DrawAs = ESlateBrushDrawType::Image; // 设置为图片绘制模式
	Brush.ImageSize = GetDrawSize(GridFragment); // 计算实际绘制尺寸
	SlottedItem->SetImageBrush(Brush);
}

// 构造网格格子控件并布局到画布
void UInv_InventoryGrid::ContructGrid()
{
	// 预分配内存
	GridSlots.Reserve(Rows * Columns);

	for (int i = 0; i < Rows; i++)
	{
		for (int j = 0; j < Columns; j++)
		{
			// 创建格子控件
			UInv_GridSlot* GridSlot = CreateWidget<UInv_GridSlot>(this, GridSlotClass);

			// 添加到画布
			CanvasPanel->AddChildToCanvas(GridSlot);

			const FIntPoint TilePosition(j, i);

			// 设置线性索引
			GridSlot->SetTileIndex(UInv_WidgetUtils::GetIndexFromPosition(TilePosition, Columns));

			// 获取布局Slot
			UCanvasPanelSlot* GridCPS = UWidgetLayoutLibrary::SlotAsCanvasSlot(GridSlot);
			// 设置格子尺寸
			GridCPS->SetSize(FVector2D(TileSize));
			// 设置格子位置
			GridCPS->SetPosition(TilePosition * TileSize);

			// 添加到格子数组
			GridSlots.Add(GridSlot);
			// 对每个格子的插槽的点击事件、悬停事件、取消悬停事件的委托进行绑定
			GridSlot->GridSlotClicked.AddDynamic(this, &ThisClass::OnGridSlotClicked);
			GridSlot->GridSlotHovered.AddDynamic(this, &ThisClass::OnGridSlotHovered);
			GridSlot->GridSlotUnhovered.AddDynamic(this, &ThisClass::OnGridSlotUnhovered);
		}
	}
}
void UInv_InventoryGrid::OnGridSlotClicked(int32 GridIndex, const FPointerEvent& MouseEvent)
{
	// 当点击到这个格子的时候,如果现在不在悬停状态,也就是悬停物品没有东西,就直接返回 
	if (!IsValid(HoverItem))return;
	// 对这个有效的悬停物品进行处理

	// 检查这个格子索引是否有效
	if (!GridSlots.IsValidIndex(ItemDropIndex))return;

	// 如果当前的查询结果中有空间,则放置物品,并且这个查询的空间的左上角的索引是有效的
	if (CurrentQueryResult.ValidItem.IsValid() && GridSlots.IsValidIndex(CurrentQueryResult.UpperLeftIndex))
	{
		// 把当前查询的这个物品设置到悬停组件上
		OnSlottedItemClicked(CurrentQueryResult.UpperLeftIndex, MouseEvent);
		return;
	}

	// 如果物品没有放置到范围外面,就直接返回
	if (!IsInGridBounds(ItemDropIndex,HoverItem->GetGridDimensions())) return;
	
	UInv_GridSlot* GridSlot = GridSlots[ItemDropIndex];
	if (!GridSlot->GetInventoryItem().IsValid())
	{
		// 如果进入到了这里,说明当前这个格子是空的,并且我们拖动的物品可以放置到这个格子中
		PutDownOnIndex(ItemDropIndex);
	}

}

void UInv_InventoryGrid::PutDownOnIndex(const int32 Index)
{
	// 把悬停物品放下
	AddItemAtIndex(HoverItem->GetInventoryItem(), Index, HoverItem->IsStackable(), HoverItem->GetStackCount());

	// 更新格子的状态跟显示
	UpdateGridSlots(HoverItem->GetInventoryItem(), Index, HoverItem->IsStackable(), HoverItem->GetStackCount());
	// 清理悬停物品
	ClearHoverItem();
}

void UInv_InventoryGrid::ClearHoverItem()
{
	/* 清理悬停物品 */
	if (!IsValid(HoverItem)) return;
	// 设置悬停物品的各项属性为默认值
	HoverItem->SetInventoryItem(nullptr);
	HoverItem->SetIsStackable(false);
	HoverItem->SetPreviousGridIndex(INDEX_NONE);
	HoverItem->UpdateStackCount(0);
	HoverItem->SetImageBrush(FSlateNoResource());
	HoverItem->RemoveFromParent();
	HoverItem = nullptr;

	// 清理掉悬停物品后,要显示鼠标光标
	ShowCursor();
}

UUserWidget* UInv_InventoryGrid::GetVisibleCursorWidget()
{
	// 如果拥有这个组件的玩家无效,则直接返回空
	if (!IsValid(GetOwningPlayer())) return nullptr;
	// 如果可见光标组件无效,则创建一个
	if (!IsValid(VisibleCursorWidget))
	{
		VisibleCursorWidget = CreateWidget<UUserWidget>(GetOwningPlayer(), VisibleCursorWidgetClass);
	}
	// 返回可见光标组件
	return VisibleCursorWidget;
}

UUserWidget* UInv_InventoryGrid::GetHiddenCursorWidget()
{
	// 如果拥有这个组件的玩家无效,则直接返回空
	if (!IsValid(GetOwningPlayer())) return nullptr;
	// 如果隐藏光标组件无效,则创建一个
	if (!IsValid(HideCursorWidgetClass))
	{
		HideCursorWidget = CreateWidget<UUserWidget>(GetOwningPlayer(), HideCursorWidgetClass);
	}
	// 返回隐藏光标组件
	return HideCursorWidget;
}

bool UInv_InventoryGrid::IsSameStackable(const UInv_InventoryItem* ClickedInventoryItem) const
{
	// 检查点击的物品是否就是当前悬停的物品（指针比较）
	const bool bIsSameItem = ClickedInventoryItem == HoverItem->GetInventoryItem();
	// 检查点击的物品是否是可堆叠的
	const bool bIsStackable = ClickedInventoryItem->IsStackable();
	// 检查点击的物品类型是否与悬停物品类型完全匹配
	// MatchesTagExact确保标签完全匹配，包括父标签
	const bool bIsSameType = HoverItem->GetItemType().MatchesTagExact(ClickedInventoryItem->GetItemManifest().GetItemType());

	// 只有三个条件都满足时才返回true：
	// 1. 是同一个物品
	// 2. 物品可堆叠
	// 3. 物品类型完全匹配
	return bIsSameItem && bIsStackable && bIsSameType;
}

void UInv_InventoryGrid::SwapWithHoverIteam(UInv_InventoryItem* ClickedInventoryItem, const int32 GridIndex)
{
	if (!IsValid(HoverItem)) return;
	// 获得悬停物品的物品类型
	UInv_InventoryItem* TempInventoryItem = HoverItem->GetInventoryItem();
	// 获得悬停物品的堆叠数量
	const int32 TempStackCount = HoverItem->GetStackCount();
	// 获得是否可堆叠
	const bool bTempIsStackable = HoverItem->IsStackable();

	/* 保持之前的网格索引不变 */

	// 分配 ClickedInventoryItem 为悬停物品
	AssignHoverItem(ClickedInventoryItem, GridIndex, HoverItem->GetPreviousGridIndex());
	// 移除 ClickedInventoryItem 这个物品
	RemoveItemFromGrid(ClickedInventoryItem, GridIndex);

	// 把当前悬停的物品添加到网格中
	AddItemAtIndex(TempInventoryItem, ItemDropIndex, bTempIsStackable, TempStackCount);
	// 更新这个插槽的物品
	UpdateGridSlots(TempInventoryItem, ItemDropIndex, bTempIsStackable, TempStackCount);
}

bool UInv_InventoryGrid::ShouldSwapStackCounts(const int32 RoomInClickedSlot, const int32 HoveredStackCount, const int32 MaxStackSize) const
{
	// 判断条件：
	// 1. 被点击的物品槽位已满（没有剩余空间）
	// 2. 悬停物品的堆叠数量未达到最大值（还有可分割的空间）
	return RoomInClickedSlot == 0 && HoveredStackCount < MaxStackSize;
}

void UInv_InventoryGrid::SwapStackCounts(const int32 ClickedStackCount, const int32 HoveredStackCount, const int32 Index)
{
	// 1. 获取被点击的网格槽位
	UInv_GridSlot* GridSlot = GridSlots[Index];

	// 2. 更新网格槽位的堆叠数量为悬停物品的数量
	GridSlot->SetStackCount(HoveredStackCount);

	// 3. 获取被点击槽位对应的物品实例
	UInv_SlottedItem* ClickedSlottedItem = SlottedItems.FindChecked(Index);

	// 4. 更新被点击物品的堆叠数量为悬停物品的数量
	ClickedSlottedItem->UpdateStackCount(HoveredStackCount);

	// 5. 更新悬停物品的堆叠数量为被点击物品的数量
	HoverItem->UpdateStackCount(ClickedStackCount);
}

bool UInv_InventoryGrid::ShouldConsumeHoverItemStacks(const int32 HoveredStackCount, const int32 RoomInClickedSlot) const
{
	return RoomInClickedSlot >= HoveredStackCount;
}

void UInv_InventoryGrid::ConsumeHoverItemStacks(const int32 ClickedStackCount, const int32 HoveredStackCount, const int32 Index)
{
	// 要转移的数量（这里是全部悬停物品的数量）
	const int32 AmountToTransfer = HoveredStackCount;
	// 计算目标槽位新的堆叠数量（原数量 + 转移数量）
	const int32 NewClickedStackCount = ClickedStackCount + AmountToTransfer;
	// 更新网格槽位的UI显示
	GridSlots[Index]->SetStackCount(NewClickedStackCount);
	// 更新目标槽位物品的实际堆叠数量
	SlottedItems.FindChecked(Index)->UpdateStackCount(NewClickedStackCount);
	// 清除当前悬停的物品（因为已经全部转移）
	ClearHoverItem();
	// 显示鼠标光标（操作完成）
	ShowCursor();
	// 获得网格片段
	const FInv_GridFragment* GridFragment = GridSlots[Index]->GetInventoryItem()->GetItemManifest().GetFragmentOfType<FInv_GridFragment>();
	// 获得网格片段的大小
	const FIntPoint Dimensions = GridFragment ? GridFragment->GetGridSize() : FIntPoint(1, 1);
	// 高亮这个插槽
	HighlightSlots(Index, Dimensions);
}

bool UInv_InventoryGrid::ShouldFillInStack(const int32 HoveredStackCount, const int32 RoomInClickedSlot) const
{
	return RoomInClickedSlot < HoveredStackCount;
}

void UInv_InventoryGrid::FillInStack(const int32 FillAmount, const int32 Remainder, const int32 Index)
{
	// 1. 获取目标网格槽位
	UInv_GridSlot* GridSlot = GridSlots[Index];

	// 2. 计算目标槽位新的堆叠数量 = 当前数量 + 填充数量
	const int32 NewStackCount = GridSlot->GetStackCount() + FillAmount;

	// 3. 更新网格槽位的UI显示
	GridSlot->SetStackCount(NewStackCount);

	// 4. 获取目标槽位对应的物品实例
	UInv_SlottedItem* ClickedSlottedItem = SlottedItems.FindChecked(Index);

	// 5. 更新目标槽位物品的实际堆叠数量
	ClickedSlottedItem->UpdateStackCount(NewStackCount);

	// 6. 更新悬停物品的剩余数量
	HoverItem->UpdateStackCount(Remainder);
}



void UInv_InventoryGrid::ShowCursor()
{
	if (!IsValid(GetOwningPlayer()))return;
	// 获得玩家,然后设置这个玩家的鼠标光标
	GetOwningPlayer()->SetMouseCursorWidget(EMouseCursor::Default, GetVisibleCursorWidget());
}

void UInv_InventoryGrid::HideCursor()
{
	if (!IsValid(GetOwningPlayer()))return;
	// 获得玩家,然后设置这个玩家的鼠标光标
	GetOwningPlayer()->SetMouseCursorWidget(EMouseCursor::Default, GetHiddenCursorWidget());
}

void UInv_InventoryGrid::SetOwningCanvas(UCanvasPanel* OwningCanvas)
{
	OwningCanvasPanel = OwningCanvas;
}

void UInv_InventoryGrid::OnGridSlotHovered(int32 GridIndex, const FPointerEvent& MouseEvent)
{
	// 如果现在在悬停的状态,也就是悬停物品有东西,就不需要实现这个当鼠标移动到格子上,就高亮的这个功能
	if (IsValid(HoverItem)) return;

	UInv_GridSlot* GridSlot = GridSlots[GridIndex];
	if (GridSlot->IsAvailable())
	{
		// 设置为被占用纹理
		GridSlot->SetOccupiedTexture();
	}
}

void UInv_InventoryGrid::OnGridSlotUnhovered(int32 GridIndex, const FPointerEvent& MouseEvent)
{
	// 如果现在在悬停的状态,也就是悬停物品有东西,就不需要实现这个当鼠标移动到格子上,就高亮的这个功能
	if (IsValid(HoverItem)) return;

	UInv_GridSlot* GridSlot = GridSlots[GridIndex];
	if (GridSlot->IsAvailable())
	{
		// 设置为未占用纹理
		GridSlot->SetUnoccupiedTexture();
	}
}

// 检查物品是否属于当前背包分类
bool UInv_InventoryGrid::MatchesCategory(const UInv_InventoryItem* Item) const
{
	return Item->GetItemManifest().GetItemCategory() == ItemCategory;
}

// 检查子格子是否为指定格子的左上角（多格物品堆叠时用）
bool UInv_InventoryGrid::IsUpperLeftSlot(const UInv_GridSlot* GridSlot, const UInv_GridSlot* SubGridSlot) const
{
	return SubGridSlot->GetUpperLeftIndex() == GridSlot->GetIndex();
}
