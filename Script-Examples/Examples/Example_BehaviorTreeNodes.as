// An AI Behavior Tree Decorator written in Angelscript
UCLASS()
class UBTDecorator_ExampleDecorator : UBTDecorator_BlueprintBase
{
	default NodeName = "Example Decorator";

	// Changing this
	UPROPERTY(Category=ExampleDecorator)
	bool bShouldExecute = false;


	// Called whenever this decorator performs a condition check in the Behavior Tree
	UFUNCTION(BlueprintOverride)
	bool PerformConditionCheckAI(AAIController OwnerController, APawn ControlledPawn)
	{
		Print("Performing condition check!");
		return bShouldExecute;
	}

	// Called whenever this decorator is ticked by the Behavior Tree
	UFUNCTION(BlueprintOverride)
	void TickAI(AAIController OwnerController, APawn ControlledPawn, float DeltaSeconds)
	{
		Print("Ticking AI!");
	}
};


// An AI Behavior Tree Service written in Angelscript
UCLASS()
class UBTService_ExampleService : UBTService_BlueprintBase
{
	default NodeName = "Example Service";

	// Some value we want to expose to the graph
	UPROPERTY(Category=ExampleService)
	float SomeValue = 50.f;


	// Called whenever this service is activated by the Behavior Tree
	UFUNCTION(BlueprintOverride)
	void ActivationAI(AAIController OwnerController, APawn ControlledPawn)
	{
		Print("Activating example service!");
	}

	// Called whenever this service is ticked by the Behavior Tree
	UFUNCTION(BlueprintOverride)
	void TickAI(AAIController OwnerController, APawn ControlledPawn, float DeltaSeconds)
	{
		Print("Ticking example service!");
	}
};


// An AI Behavior Tree Task written in Angelscript
UCLASS()
class UBTTask_ExampleTask : UBTTask_BlueprintBase
{
	default NodeName = "Example Task";

	// Some value we want to expose to the graph
	UPROPERTY(Category=ExampleTask)
	float SomeValue = 50.f;


	// Called whenever this node is ticked by the Behavior Tree
	UFUNCTION(BlueprintOverride)
	void ExecuteAI(AAIController OwnerController, APawn ControlledPawn)
	{
		Print("Executing example task!");
		FinishExecute(true); // Pass false here if this node should inform the Behavior Tree that it failed
	}

	// Called whenever this node is ticked by the Behavior Tree
	UFUNCTION(BlueprintOverride)
	void TickAI(AAIController OwnerController, APawn ControlledPawn, float DeltaSeconds)
	{
		Print("Ticking example task!");
	}

	// Called when the Behavior Tree aborts this node's execution
	UFUNCTION(BlueprintOverride)
	void AbortAI(AAIController OwnerController, APawn ControlledPawn)
	{
		Print("Aborting example task!");
	}
};
