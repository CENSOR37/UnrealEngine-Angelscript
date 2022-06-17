// This example shows you that you can move all of the
// input handling to its own Actor Components as opposed
// to putting it all in PlayerController/PlayerCharacter
// as seen in `Example_EI_PlayerController.as`

class UExample_EI_InputComponent : UEnhancedInputComponent
{
  UPROPERTY(Category = "Input Actions")
  UInputAction Action;

  UPROPERTY(Category = "Input Actions")
  UInputMappingContext Context;

  UFUNCTION(BlueprintOverride)
  void BeginPlay()
  {
    APlayerController PlayerController = Cast<APlayerController>(GetOwner());
    PlayerController.PushInputComponent(this);
    UEnhancedInputLocalPlayerSubsystem EnhancedInputSubsystem = UEnhancedInputLocalPlayerSubsystem::Get(PlayerController);
    EnhancedInputSubsystem.AddMappingContext(Context, 0, FModifyContextOptions());

    BindAction(Action, ETriggerEvent::Triggered, this, n"Input_Action");
  }

  // Depending on the Input action, the type of ActionValue
  // may change (i.e. bool, Vector2D, float, etc)
  UFUNCTION()
  void Input_Action(float ActionValue, float32 ElapsedTime, float32 TriggeredTime, UInputAction SourceAction)
  {
    Print("Hello world");
  }
}

class AExample_EI_PlayerController : APlayerController
{
  UPROPERTY(DefaultComponent)
  UExample_EI_InputComponent InputComponent;
}