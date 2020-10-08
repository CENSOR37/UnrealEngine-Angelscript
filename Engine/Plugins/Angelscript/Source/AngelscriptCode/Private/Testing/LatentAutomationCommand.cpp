#include "Testing/LatentAutomationCommand.h"

ULatentAutomationCommand::ULatentAutomationCommand() : World(nullptr), AssociatedTest(nullptr)
{
}

void ULatentAutomationCommand::Before_Implementation()
{
	/* Default: do nothing */
}

void ULatentAutomationCommand::After_Implementation()
{
	/* Default: do nothing */
}

UWorld* ULatentAutomationCommand::GetWorld() const
{
	return World;
}

void ULatentAutomationCommand::SetWorld(UWorld* InWorld)
{
	World = InWorld;
}

void ULatentAutomationCommand::SetAssociatedTest(TSharedPtr<FAngelscriptIntegrationTest> T)
{
	AssociatedTest = T;
}

TSharedPtr<FAngelscriptIntegrationTest> ULatentAutomationCommand::GetAssociatedTest()
{
	return AssociatedTest;
}

bool ULatentAutomationCommand::AllowsTimeout() const
{
	return bAllowTimeout;
}
