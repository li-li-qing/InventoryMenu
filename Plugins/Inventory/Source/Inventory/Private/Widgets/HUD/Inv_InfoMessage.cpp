#include "Widgets/HUD/Inv_InfoMessage.h"
// UTextBlock 文本块 
#include "Components/TextBlock.h" 

void UInv_InfoMessage::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	// 清空文本内容（使用FText的空值）
	Text_Message->SetText(FText::GetEmpty());
	// 初始状态设为隐藏
	MessageHide();
}

void UInv_InfoMessage::SetMessage(const FText& Message)
{
	// SetText() : 将 Text_Message 中的文本设置为 const FText& Message
	Text_Message->SetText(Message);

	// 判断 当前是否有信息在显示 
	// true : 已经显示在屏幕中了,等待定时器结束后将 bIsMessageActive 设置为 false
	// false : 当前没有在显示,则显示文本
	if (!bIsMessageActive)
	{
		// 显示文本
		MessageShow();
	}
	// 将当时 文本的活跃设置为 true;
	bIsMessageActive = true;

	GetWorld()->GetTimerManager().SetTimer(
		MessageTimer, // 定时器句柄（用于后续取消）
		[this]()	// Lambda 回调函数 // 定时器触发时执行：
		{
			MessageHide();	// 隐藏消息
			bIsMessageActive = false; // 更新状态标志
		}, 
		MessageLifetime, // 延迟时间（秒）（默认为3秒）
		false       // 是否循环（false表示单次触发）
	);
}
