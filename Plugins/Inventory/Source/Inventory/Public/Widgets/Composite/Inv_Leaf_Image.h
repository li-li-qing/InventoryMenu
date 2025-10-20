// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/Composite/Inv_Leaf.h"
#include "Inv_Leaf_Image.generated.h"

class UImage;
class USizeBox;
/**
 * 当鼠标移动到物品图标上的时候,会显示物品的详细信息,物品中的详细信息中的图片由这个类来控制
 */
UCLASS()
class INVENTORY_API UInv_Leaf_Image : public UInv_Leaf
{
	GENERATED_BODY()
	
public:
	void SetImage(UTexture2D* NewImage) const;
	void SetImageSize(FVector2D NewSize)const;
	FVector2D GetImageSize()const;
	void SetBoxSize(FVector2D NewSize)const;
private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_Icon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> SizeBox_Icon;
};
