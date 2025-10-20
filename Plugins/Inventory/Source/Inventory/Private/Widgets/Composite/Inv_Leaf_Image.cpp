// Fill out your copyright notice in the Description page of Project Settings.


#include "Widgets/Composite/Inv_Leaf_Image.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
void UInv_Leaf_Image::SetImage(UTexture2D* NewImage)const
{
	Image_Icon->SetBrushFromTexture(NewImage);
}


void UInv_Leaf_Image::SetImageSize(FVector2D NewSize)const
{
	Image_Icon->SetDesiredSizeOverride(NewSize);
}

FVector2D UInv_Leaf_Image::GetImageSize()const
{
	return SizeBox_Icon->GetDesiredSize();
}

void UInv_Leaf_Image::SetBoxSize(FVector2D NewSize)const
{
	SizeBox_Icon->SetWidthOverride(NewSize.X);
	SizeBox_Icon->SetHeightOverride(NewSize.Y);
}
