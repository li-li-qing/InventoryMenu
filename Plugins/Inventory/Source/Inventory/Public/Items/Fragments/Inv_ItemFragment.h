#pragma once

/*
==============================================================================
 文件：Inv_ItemFragment.h
 模块：Inventory 插件 - 物品片段系统
 说明：
   本文件定义了物品数据片段（Item Fragment）相关结构体，是实现模块化、可扩展物品系统的基础。
   主要用途如下：
   - 作为物品属性的原子单元，支持灵活组合与扩展（如网格、图片、堆叠等片段）
   - 支持数据驱动（可嵌入DataAsset），便于蓝图和编辑器可视化
   - 结构体设计，兼容UE4/UE5的序列化、网络同步、容器操作等
   - 支持多态派生，便于扩展自定义片段类型


 典型用法：
   - 定义新片段类型继承自FInv_ItemFragment
   - 在物品DataAsset中组合多个片段，实现复杂物品属性
   - 运行时通过接口访问和操作片段数据

==============================================================================
*/

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"	
#include "StructUtils/InstancedStruct.h"
#include "Inv_ItemFragment.generated.h"

class APlayerController;

/**
 * 物品数据片段基类（Item Fragment ）
 *
 * 设计用途：
 * - 作为模块化物品数据的原子单元
 * - 支持多态派生扩展（如武器片段、消耗品片段）
 * - 可嵌入DataAsset实现数据驱动
 *
 * 技术特性：
 * - 值类型结构体（非UCLASS）
 * - 支持蓝图类型识别（BlueprintType）
 * - 完整的拷贝/移动语义
 */
USTRUCT(BlueprintType)
struct FInv_ItemFragment
{
	GENERATED_BODY()

	/** 默认构造函数 */
	FInv_ItemFragment() {}

	/** 拷贝构造函数
  *  用途：确保结构体在容器操作（如TArray::Add）时正确复制
  *  触发场景：数据资产加载、网络同步复制
  */
	FInv_ItemFragment(const FInv_ItemFragment&) = default;

	/** 拷贝赋值运算符
  *  用途：支持结构体间的赋值操作
  *  典型场景：运行时动态修改Fragment数据
  */
	FInv_ItemFragment& operator =(const FInv_ItemFragment&) = default;

	/** 移动构造函数（C++11特性）
  *  用途：优化临时对象的资源转移
  *  性能影响：避免大内存结构的深拷贝
  *  触发场景：STL容器扩容、返回值优化（RVO）
  */
	FInv_ItemFragment(FInv_ItemFragment&&) = default;

	/** 移动赋值运算符
  *  用途：高效替换现有Fragment数据
  *  典型场景：热重载时更新数据资产
  */
	FInv_ItemFragment& operator =(FInv_ItemFragment&&) = default;

	/** 虚析构函数
  *  关键作用：
  *  1. 允许派生类安全扩展析构逻辑
  *  2. 通过多态确保派生类资源释放
  *  注意：UE智能指针（如TSharedPtr）依赖虚析构函数
  */
	virtual ~FInv_ItemFragment() {}

	/** 获取片段标签（FragmentTag） */
	FGameplayTag GetFragmentTag() const { return FragmentTag; }

	/** 设置片段标签（FragmentTag） */
	void SetFragmentTag(FGameplayTag Tag) { FragmentTag = Tag; }


	/**
	 * @brief 清单
	 * @return void
	 */
	virtual void Manifest() {}

private:
	/** 片段标签，用于标识片段类型或用途 */
	UPROPERTY(EditAnywhere, Category = "Inventory", meta = (Categories = "FragmentTags"))
	FGameplayTag FragmentTag = FGameplayTag::EmptyTag;
};

/**
 * 物品网格片段结构体
 * 继承自基础物品片段，添加网格布局相关属性
 * 用于定义物品在库存网格中的占用情况
 */
USTRUCT(BlueprintType)
struct FInv_GridFragment : public FInv_ItemFragment
{
	GENERATED_BODY()

public:
	/** 获取网格尺寸（占用格子数） */
	FIntPoint GetGridSize() const { return GridSize; }

	/** 设置网格尺寸 */
	void SetGridSize(const FIntPoint& Size) { GridSize = Size; }

	/** 获取网格间距 */
	float GetGridPadding() const { return GridPadding; }

	/** 设置网格间距 */
	void SetGridPadding(float Padding) { GridPadding = Padding; }

private:
	/** 物品网格尺寸（宽x高，单位：格） */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FIntPoint GridSize{ 1,1 };

	/** 物品网格间距（单位：像素或自定义单位） */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	float GridPadding{ 0.f };
};
class UInv_CompositeBase;
/**
 * @brief 专为嵌入到小部件中而设计的项目片段。
 * @details
 */
USTRUCT(BlueprintType)
struct FInv_InventoryItemFragment : public FInv_ItemFragment
{
	GENERATED_BODY()
public:

	/**
	 * @brief 融合给定的Composite
	 * @param UInv_CompositeBase * Composite
	 * @return void
	 */
	virtual void Assimilate(UInv_CompositeBase* Composite) const;
protected:
	/**
	 * @brief 判断给定的Composite是否与当前Fragment的标签匹配
	 * @param const UInv_CompositeBase * Composite 要匹配的UInv_CompositeBase对象指针
	 * @return bool 如果标签完全匹配返回true，否则返回false
	 */
	bool MatchesWidgetTag(const UInv_CompositeBase* Composite)const;
};


/**
 * @brief  图片片段 鼠标悬停在物品上时显示的图片
 * @details 用于为物品提供图标资源及其尺寸信息
 */
USTRUCT(BlueprintType)
struct FInv_ImageFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()
public:
	/** 获取物品图标 */
	UTexture2D* GetIcon() const { return Icon; }

	/**
	 * @brief 融合给定的Composite
	 * @param UInv_CompositeBase * Composite 要应用Fragment的UI组件指针
	 * @return void
	 */
	virtual void Assimilate(UInv_CompositeBase* Composite) const override;
private:
	/** 物品图标资源 */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	TObjectPtr<UTexture2D> Icon{ nullptr };

	/** 图标显示尺寸（宽x高，单位：像素） */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FVector2D IconDimensions{ 44.f,44.f };
};
/**
 * @brief  文本片段 鼠标悬停在物品上时显示的文本
 * @details 用于为物品提供文本资源及其尺寸信息
 */
USTRUCT(BlueprintType)
struct FInv_TextFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()
public:
	FText GetText() const { return FragmentText; }
	void SetText(const FText& Text) { FragmentText = Text; }
	virtual void Assimilate(UInv_CompositeBase* Composite)const override;

private:

	UPROPERTY(EditAnywhere, Category = "Inventory")
	FText FragmentText;
};
/**
 * @brief  文本片段 鼠标悬停在物品上时显示的文本
 * @details 通常使用这个片段会使用成这种组合(售价:100)(所需等级:1)(护甲:100),前面一个标签后面跟随一个数值
 */
 // 带标签的数字片段结构定义
USTRUCT(BlueprintType)
struct FInv_LabeledNumberFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()
public:
	// 片段初始化方法
	virtual void Manifest() override;
	// 片段同化到UI组件的方法
	virtual void Assimilate(UInv_CompositeBase* Composite) const override;
	float GetValue()const { return Value; }

	// 是否在初始化时随机化数值
	bool bRandomizeOnManifest{ true };
private:
	// 标签文本（可在编辑器编辑）
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FText Text_Label{};
	// 当前数值（在编辑器可见但不可直接编辑）
	UPROPERTY(VisibleAnywhere, Category = "Inventory")
	float Value{ 0.f };
	// 数值范围（最小值）
	UPROPERTY(EditAnywhere, Category = "Inventory")
	float Min{ 0 };
	// 数值范围（最大值）
	UPROPERTY(EditAnywhere, Category = "Inventory")
	float Max{ 0 };
	// 是否折叠标签
	UPROPERTY(EditAnywhere, Category = "Inventory")
	bool bCollapseLabel{ false };
	// 是否折叠数值
	UPROPERTY(EditAnywhere, Category = "Inventory")
	bool bCollapseValue{ false };
	// 小数位数限制（最小）
	UPROPERTY(EditAnywhere, Category = "Inventory")
	int32 MinFractionalDigits{ 1 };
	// 小数位数限制（最大）
	UPROPERTY(EditAnywhere, Category = "Inventory")
	int32 MaxFractionalDigits{ 1 };
};

/**
 * @brief 可堆叠片段
 * @details 用于描述物品的堆叠属性（最大堆叠量、当前堆叠量）
 */
USTRUCT(BlueprintType)
struct FInv_StackableFragment : public FInv_ItemFragment
{
	GENERATED_BODY()
public:
	/** 获取最大堆叠量 */
	int32 GetMaxStackSize() const { return MaxStackSize; }

	/** 获取当前堆叠量 */
	int32 GetStackCount() const { return StackCount; }

	/** 设置当前堆叠量 */
	void SetStackCount(int32 Count) { StackCount = Count; }

private:
	/** 最大堆叠量（同类物品可叠加的最大数量） */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	int32 MaxStackSize{ 1 };

	/** 当前堆叠量（实际叠加数量） */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	int32 StackCount{ 1 };
};

/**
 * @brief 可消耗修饰片段
 * @details 用于描述物品的消耗属性的修饰符
 */
USTRUCT(BlueprintType)
struct FInv_ConsumeModifier : public FInv_LabeledNumberFragment
{
	GENERATED_BODY()
	// 消耗时应用的效果
	virtual void OnConsume(APlayerController* PlayerController) {}
};

/**
 * @brief 可消耗片段
 * @details 用于描述物品的消耗属性
 */
USTRUCT(BlueprintType)
struct FInv_ConsumableFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()

public:
	virtual void OnConsume(APlayerController* PlayerController);
	virtual void Assimilate(UInv_CompositeBase* Composite) const override;
	virtual void Manifest() override;

private:
	// 消耗时应用的修饰符列表
	UPROPERTY(EditAnywhere, Category = "Inventory", meta = (ExcludeBaseStruct))
	TArray<TInstancedStruct<FInv_ConsumeModifier>> ConsumeModifiers;
};

/**
 * @brief 血瓶 片段
 * @details 恢复血量
 */
USTRUCT(BlueprintType)
struct FInv_HealthPotionFragment : public FInv_ConsumeModifier
{
	GENERATED_BODY()
public:
	virtual void OnConsume(APlayerController* PlayerController) override;
};


/**
 * @brief 蓝瓶 片段
 * @details 恢复蓝量
 */
USTRUCT(BlueprintType)
struct FInv_ManaPotionFragment : public FInv_ConsumeModifier
{
	GENERATED_BODY()
public:

	virtual void OnConsume(APlayerController* PlayerController) override;

};

// 装备的修饰片段
USTRUCT(BlueprintType)
struct FInv_EquipmenModifier : public FInv_LabeledNumberFragment
{
	GENERATED_BODY()

	// 当装备的时候产生的效果
	virtual void OnEquip(APlayerController* PlayerController) {}
	// 当卸下的时候产生的效果
	virtual void OnUnEquip(APlayerController* PlayerController) {}
};
// 增加力量的修饰片段
USTRUCT(BlueprintType)
struct FInv_StrengModifier : public FInv_EquipmenModifier
{
	GENERATED_BODY()

	// 当装备的时候产生的效果
	virtual void OnEquip(APlayerController* PlayerController) override;
	// 当卸下的时候产生的效果
	virtual void OnUnEquip(APlayerController* PlayerController) override;
};
// 增加防御力的修饰片段
USTRUCT(BlueprintType)
struct FInv_ArmorModifier : public FInv_EquipmenModifier
{
	GENERATED_BODY()

	// 当装备的时候产生的效果
	virtual void OnEquip(APlayerController* PlayerController) override;
	// 当卸下的时候产生的效果
	virtual void OnUnEquip(APlayerController* PlayerController) override;
};
// 增加防御力的修饰片段
USTRUCT(BlueprintType)
struct FInv_AttackModifier : public FInv_EquipmenModifier
{
	GENERATED_BODY()

	// 当装备的时候产生的效果
	virtual void OnEquip(APlayerController* PlayerController) override;
	// 当卸下的时候产生的效果
	virtual void OnUnEquip(APlayerController* PlayerController) override;
};



class AInv_EquipActor;
// 装备片段
USTRUCT(BlueprintType)
struct FInv_EquipmentFragment : public FInv_InventoryItemFragment
{
	GENERATED_BODY()

	bool bEquipped{ false };
	void OnEquip(APlayerController* PlayerController);
	void OnUnEquip(APlayerController* PlayerController);
	// 吸收修饰片段
	virtual void Assimilate(UInv_CompositeBase* Composite) const override;
	/**
	 * @brief 初始化片段
	 */
	virtual void Manifest() override;
	/**
	 * @brief 生成并附加装备Actor到指定的骨骼网格组件上
	 * @param AttachMeshComponent 要附加到的骨骼网格组件
	 * @return  生成的装备Actor指针，如果生成失败则返回nullptr
	 */
	AInv_EquipActor* SpawnAttachedActor(USkeletalMeshComponent* AttachMeshComponent) const;
	/**
	 * @brief 销毁附加上去的装备
	 */
	void DestroyAttachedActor() const;

	FGameplayTag GetEquipmentType()const { return EquipmentType; }
	/**
	 * @brief 设置装备要生成的装备物品的类
	 * @param EquipActor 
	 */
	void SetEquippedActor(AInv_EquipActor* EquipActor);
private:
	// 存放所有的装备修饰片段
	UPROPERTY(EditAnywhere, Category = "Inventory")
	TArray<TInstancedStruct<FInv_EquipmenModifier>> EquipModifiers;

	// 这个装备要生成的装备物品的类
	UPROPERTY(EditAnywhere, Category = "Inventory")
	TSubclassOf<AInv_EquipActor> EquipActorClass = nullptr;

	// 实际在代码中使用的装备要生成的装备物品的类
	TWeakObjectPtr<AInv_EquipActor> EquippedActor = nullptr;

	// 装备要附加到的插槽名字
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FName SocketAttachPoint{NAME_None};

	// 装备的类型
	UPROPERTY(EditAnywhere, Category = "Inventory")
	FGameplayTag EquipmentType = FGameplayTag::EmptyTag;
};

