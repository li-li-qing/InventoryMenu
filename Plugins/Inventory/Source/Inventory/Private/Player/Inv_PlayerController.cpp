#include "Player/Inv_PlayerController.h"
#include "Inventory.h"	 
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Widgets/HUD/Inv_HUDWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Interaction/Inv_HighLightable.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"


AInv_PlayerController::AInv_PlayerController()
{
    PrimaryActorTick.bCanEverTick = true;

    TraceLenth = 500.f;
    // 这里反正在引擎中覆盖,写什么都无所谓
    ItemTraceChannel = ECollisionChannel::ECC_GameTraceChannel1;
}

void AInv_PlayerController::BeginPlay()
{
	Super::BeginPlay();

    // 获取当前本地玩家（LocalPlayer）的增强输入子系统（Enhanced Input Subsystem ）
    //  - ULocalPlayer::GetSubsystem<T> 是获取特定子系统的模板方法
    //  - UEnhancedInputLocalPlayerSubsystem 负责管理玩家的输入映射上下文
    UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
    // 2. 检查子系统是否有效（避免空指针异常）
    if (IsValid(Subsystem))
    {
        // 添加默认的输入映射上下文（Input Mapping Context, IMC）到该子系统
        //  - DefaultIMC：预定义的输入映射上下文（如键盘/手柄绑定）
        //  - 参数 0：优先级（数值越大优先级越高，覆盖低优先级的输入）
        for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
        {
            Subsystem->AddMappingContext(CurrentContext, 0);
        }
    }

    // 获取到自身的 InventoryComponent
    InventoryComponent = FindComponentByClass<UInv_InventoryComponent>();

    // 创建 HUD Widget
    CreateHUDWidget();
}
void AInv_PlayerController::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    TraceForItem();

}

void AInv_PlayerController::ToggleInventory()
{
    if (!InventoryComponent.IsValid()) return;

    // 切换背包显示
    InventoryComponent->ToggleInventoryMenu();

    if (InventoryComponent->IsMenuOpen())
    {
        HUDWidget->SetVisibility(ESlateVisibility::Hidden);
    }
    else
    {
        HUDWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
}

void AInv_PlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    // 将InputComponent强制转换为UEnhancedInputComponent类型
    UEnhancedInputComponent* EnhanedInputComponent = CastChecked<UEnhancedInputComponent>(InputComponent);

    // 将 "PrimaryInteractAction" 输入动作绑定到控制器的交互函数
    EnhanedInputComponent->BindAction(
        PrimaryInteractAction,       // 输入动作资源
        ETriggerEvent::Started,     // 触发时机：按键按下时立即触发
        this,                       // 目标对象（当前玩家控制器实例）
        &AInv_PlayerController::PrimaryInteract  // 绑定的成员函数（处理交互逻辑）
    );

    EnhanedInputComponent->BindAction(
        ToggleInventoryAction,       // 输入动作资源
        ETriggerEvent::Started,     // 触发时机：按键按下时立即触发
        this,                       // 目标对象（当前玩家控制器实例）
        &AInv_PlayerController::ToggleInventory  // 绑定的成员函数（处理交互逻辑）
    );
}



void AInv_PlayerController::PrimaryInteract()
{
    /*尝试将物品组件添加到库存组件中*/


    if (!ThisActor.IsValid()) return;
    // 从目标Actor查找物品组件
    UInv_ItemComponent* ItemComponent = ThisActor->FindComponentByClass<UInv_ItemComponent>();
    // 双重安全检查：
      // 1. 检查物品组件是否有效
      // 2. 检查库存组件是否有效（InventoryComponent是已获取的弱指针）
    if (!IsValid(ItemComponent) || !InventoryComponent.IsValid()) return;

    // 调用库存组件的 尝试物品添加功能 : 里面逻辑1:当背包满了,广播背包满了的东西,添加提示框
    InventoryComponent->TryAddItem(ItemComponent);
 
    
}

void AInv_PlayerController::CreateHUDWidget()
{
    // 如果不是本地控制器调用的,则直接返回
    if (!IsLocalController()) return;

    // 动态创建一个HUD Widget 实例，并将其赋值给成员变量 HUDWidget
    HUDWidget = CreateWidget<UInv_HUDWidget>(this, HUDWidgetClass);
    if (IsValid(HUDWidget))
    {
        // 添加到视口
        HUDWidget->AddToViewport();
    }
}

void AInv_PlayerController::TraceForItem()
{
    // 制作射线追踪,用于拾取物品
    // 检查全局引擎对象(GEngine)及其游戏视口(GameViewport)是否有效
    // 如果无效（例如引擎未初始化或视口不存在），则直接返回，避免后续操作崩溃
    if (!IsValid(GEngine) || !IsValid(GEngine->GameViewport)) return;

    // 声明一个2D向量(ViewportSize)用于存储当前游戏视口的像素尺寸（宽度和高度）
    FVector2D ViewportSize;

    // 通过游戏视口获取当前视口的实际分辨率（单位：像素）
    // 例如：1920x1080 或 2560x1440
    GEngine->GameViewport->GetViewportSize(ViewportSize);

    // 获取中心点
    const FVector2D ViewportCenter = ViewportSize / 2.f;
    // 声明变量用于存储世界空间中的射线起点（TraceStart）和方向（Forward）
    FVector TraceStart;
    FVector Forward;

    if (!UGameplayStatics::DeprojectScreenToWorld(this, ViewportCenter, TraceStart, Forward)) return;
  
    // 获取射线的终点 : 用起点+方向 * 距离
    const FVector TraceEnd = TraceStart + Forward * TraceLenth;

    // 射线检测的返回值
    FHitResult HitResult;

    // 射线检测
    GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ItemTraceChannel);

    // 保存当前检测的Actor 放到 LastActor中
    LastActor = ThisActor;
    // 获取当前检测的Actor
    ThisActor = HitResult.GetActor();

    // 如果当前没有识别到可拾取的物品
    if (!ThisActor.IsValid())
    {
        // 判断HUDWidget是否有效
        if (IsValid(HUDWidget))
        {
            // 隐藏提示框字符串
            HUDWidget->HidePickupMessage();
        }
    }

    // 如果上一帧跟这一帧的Actor 一样,则不需要进行额外处理, 直接返回即可
    if (LastActor == ThisActor) return;

    

    
    // 如果当前的Actor有效,则说明检测到了 ItemTraceChannel 这种通道的类型
    if (ThisActor.IsValid())
    {
        // 获取到检测到的物品身上的接口
        if (UActorComponent* Highlightable = ThisActor->FindComponentByInterface(UInv_HighLightable::StaticClass()); IsValid(Highlightable))
        {
            // 调用高光显示的接口函数
            IInv_HighLightable::Execute_Highlight(Highlightable);
        }


        // 查找该Actor上附加的特定类型的组件 
        UInv_ItemComponent* ItemComponent = ThisActor->FindComponentByClass<UInv_ItemComponent>();
        if (!ItemComponent) return;

        // 显示 拾取提示框
        if (IsValid(HUDWidget)) HUDWidget->ShowPickupMessage(ItemComponent->GetPickupMessage());
       
    }

    if (LastActor.IsValid())
    {
        //UE_LOG(LogInventory, Warning, TEXT("Stopped tracing last Actor"));

        // 获取到检测到的物品身上的接口
        if (UActorComponent* Highlightable = LastActor->FindComponentByInterface(UInv_HighLightable::StaticClass()); IsValid(Highlightable))
        {
            // 调用隐藏高光显示的接口函数
            IInv_HighLightable::Execute_UnHighlight(Highlightable);
        }
    }



}
