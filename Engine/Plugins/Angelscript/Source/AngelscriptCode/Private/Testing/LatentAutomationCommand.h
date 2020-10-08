#pragma once

#include "UObject/Object.h"

#include "LatentAutomationCommand.generated.h"

class FAngelscriptIntegrationTest;

UCLASS(Blueprintable)
class ULatentAutomationCommand : public UObject
{
	GENERATED_BODY()

public:
	ULatentAutomationCommand();

	UFUNCTION(BlueprintNativeEvent)
	void Before();

	UFUNCTION(BlueprintImplementableEvent)
	bool Update();

	UFUNCTION(BlueprintNativeEvent)
	void After();

	UFUNCTION(BlueprintImplementableEvent)
	FString Describe() const;

	UWorld* GetWorld() const override;

	void SetWorld(UWorld* InWorld);

	void SetAssociatedTest(TSharedPtr<FAngelscriptIntegrationTest> T);
	TSharedPtr<FAngelscriptIntegrationTest> GetAssociatedTest();

	bool AllowsTimeout() const;

private:
	UPROPERTY()
	UWorld* World;

	UPROPERTY(EditDefaultsOnly, Category=Settings)
	bool bAllowTimeout = false;

	// This type is outside the Unreal type system, so keep track of it using a smart
	// pointer. We can't use raw pointer since we don't control the copy constructor
	// of this class.
	TSharedPtr<FAngelscriptIntegrationTest> AssociatedTest;
};
