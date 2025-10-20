/**
* @file Inv_ItemDescription.h
* @brief 当鼠标在背包中移动到某个物品上时，显示该物品的描述信息
* @details 当鼠标在背包中移动到某个物品上时，显示该物品的描述信息
* @mainpage 
* @author 立立青
* @date 2025年10月9日21:47:36
* @version 
*/

#pragma once

#include "CoreMinimal.h"
#include "Widgets/Composite/Inv_Composite.h"
#include "Inv_ItemDescription.generated.h"


class USizeBox;
/**
 * @brief 显示背包中物品的描述信息
 */
UCLASS()
class INVENTORY_API UInv_ItemDescription : public UInv_Composite
{
	GENERATED_BODY()
public:
	/**
	 * @brief 获得SizeBox的尺寸
	 * @return FVector2D 返回SizeBox的尺寸
	 */
	FVector2D GetBoxSize() const;
private:

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> SizeBox;
};
