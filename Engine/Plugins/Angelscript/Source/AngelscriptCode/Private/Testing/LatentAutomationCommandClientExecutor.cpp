#include "LatentAutomationCommandClientExecutor.h"

#include "Engine/ActorChannel.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

//
// ALatentAutomationCommandClientExecutor Implementation
//
ALatentAutomationCommandClientExecutor::ALatentAutomationCommandClientExecutor()
{
	// Replication is needed in order to spawn the actor on all worlds (client/server)
	bReplicates = true;
	bAlwaysRelevant = true;

	// Some operation can only be performed after BeginPlay
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = false;

	// Execution data
	CurrentState = EClientExecutorState::SETUP;
	Description = FString();
	ClientComponent = nullptr;
	LatentCommand = nullptr;

	// Server-Client synchronization data
	bCanStartBefore = false;
	bCanStartUpdate = false;
	bCanStartAfter = false;
}

void ALatentAutomationCommandClientExecutor::SetTest(ULatentAutomationCommand* command)
{
	LatentCommand = command;
}

bool ALatentAutomationCommandClientExecutor::AllowsTimeout() const
{
	return LatentCommand->AllowsTimeout();
}

bool ALatentAutomationCommandClientExecutor::Before()
{
	if (ClientComponent != nullptr)
	{
		return ClientComponent->Observing();
	}
	else
	{
		return false;
	}
}

bool ALatentAutomationCommandClientExecutor::Update()
{
	if (ClientComponent != nullptr)
	{
		return ClientComponent->Checked();
	}
	else
	{
		return false;
	}
}

bool ALatentAutomationCommandClientExecutor::After()
{
	if (ClientComponent != nullptr)
	{
		return ClientComponent->Done();
	}
	else
	{
		return false;
	}
}

FString ALatentAutomationCommandClientExecutor::Describe() const
{
	if (ClientComponent != nullptr)
	{
		return ClientComponent->Describe();
	}
	else
	{
		return FString();
	}
}

void ALatentAutomationCommandClientExecutor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (CurrentState == EClientExecutorState::DONE)
	{
		return;
	}

	if (HasAuthority())
	{
		TickServer();
	}
	else
	{
		TickClient();
	}
}

void ALatentAutomationCommandClientExecutor::TickServer()
{
	// Injects a component into the Player Controller on the server to synchronize between client and server.
	// The component is injected into the Player Controller because we need to execute RPCs in an Actor that is
	// owned by the connection to execute an RPC that runs on Server.
	if (ClientComponentInjected())
	{
		CurrentState = EClientExecutorState::DONE;
	}
}

void ALatentAutomationCommandClientExecutor::TickClient()
{
	// This state machine executes the latent command in client world.
	// Communicates progress of the different phases of execution calling RPCs from the
	// injected component in the Player Controller.
	// Uses the replicated variables to synchronize the execution with server.
	if (LatentCommand != nullptr)
	{
		// Handle client description.
		FString NewDescription = LatentCommand->DescribeOnClient();
		if (ClientComponent != nullptr && Description != NewDescription)
		{
			ClientComponent->ServerLatentCommandDescribe(NewDescription);
		}

		switch (CurrentState)
		{
			case EClientExecutorState::SETUP:
				// Run until we find the client component.
				if (ClientComponentFound())
				{
					CurrentState = EClientExecutorState::READY;
				}
				break;

			case EClientExecutorState::READY:
				// Run until client-side Before() finishes.
				if (CanStartBefore() && LatentCommand->BeforeOnClient())
				{
					ClientComponent->ServerLatentCommandObserving();
					CurrentState = EClientExecutorState::OBSERVING;
				}
				break;

			case EClientExecutorState::OBSERVING:
				// Run until client-side Update() finishes.
				if (CanStartUpdate() && LatentCommand->UpdateOnClient())
				{
					ClientComponent->ServerLatentCommandChecked();
					CurrentState = EClientExecutorState::OBSERVED;
				}
				break;

			case EClientExecutorState::OBSERVED:
				// Run until client-side After() finishes.
				if (CanStartAfter() && LatentCommand->AfterOnClient())
				{
					ClientComponent->ServerLatentCommandDone();
					CurrentState = EClientExecutorState::DONE;
				}
				break;
		}
	}
}

bool ALatentAutomationCommandClientExecutor::ClientComponentInjected()
{
	for (int i = 0; i < GetWorld()->GetNumControllers(); ++i)
	{
		APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), i);
		if (PlayerController != nullptr)
		{
			// The PlayerController that we are interested is of the type
			// selected in the GameMode in the Game World Settings
			AGameModeBase* GameMode = UGameplayStatics::GetGameMode(GetWorld());
			if (PlayerController->IsA(GameMode->PlayerControllerClass))
			{
				ClientComponent = NewObject<ULatentAutomationCommandClientComponent>(PlayerController);
				ClientComponent->SetIsReplicated(true);
				ClientComponent->RegisterComponentWithWorld(GetWorld());
				PlayerController->AddInstanceComponent(ClientComponent);
				return true;
			}
		}
	}

	return false;
}

bool ALatentAutomationCommandClientExecutor::ClientComponentFound()
{
	for (int i = 0; i < GetWorld()->GetNumControllers(); ++i)
	{
		APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), i);
		if (PlayerController != nullptr)
		{
			AGameStateBase* GameState = GetWorld()->GetGameState();
			ClientComponent = Cast<ULatentAutomationCommandClientComponent>(PlayerController->GetComponentByClass(ULatentAutomationCommandClientComponent::StaticClass()));
			if (ClientComponent != nullptr && GameState != nullptr)
			{
				ClientComponent->ServerLatentCommandReplicated();
				return true;
			}
		}
	}

	return false;
}

void ALatentAutomationCommandClientExecutor::StartBefore()
{
	bCanStartBefore = true;
}

void ALatentAutomationCommandClientExecutor::StartUpdate()
{
	bCanStartUpdate = true;
}

void ALatentAutomationCommandClientExecutor::StartAfter()
{
	bCanStartAfter = true;
}

bool ALatentAutomationCommandClientExecutor::CanStartBefore() const
{
	return bCanStartBefore;
}

bool ALatentAutomationCommandClientExecutor::CanStartUpdate() const
{
	return bCanStartUpdate;
}

bool ALatentAutomationCommandClientExecutor::CanStartAfter() const
{
	return bCanStartAfter;
}

bool ALatentAutomationCommandClientExecutor::IsSupportedForNetworking() const
{
	return true;
}

bool ALatentAutomationCommandClientExecutor::ReplicateSubobjects(UActorChannel* Channel, FOutBunch* Bunch, FReplicationFlags* RepFlags)
{
	bool bWroteSomething = Super::ReplicateSubobjects(Channel, Bunch, RepFlags);

	bWroteSomething |= Channel->ReplicateSubobject(LatentCommand, *Bunch, *RepFlags);

	return bWroteSomething;
}

void ALatentAutomationCommandClientExecutor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ALatentAutomationCommandClientExecutor, LatentCommand);
	DOREPLIFETIME(ALatentAutomationCommandClientExecutor, bCanStartBefore);
	DOREPLIFETIME(ALatentAutomationCommandClientExecutor, bCanStartUpdate);
	DOREPLIFETIME(ALatentAutomationCommandClientExecutor, bCanStartAfter);
}

//
// ULatentAutomationCommandClientComponent Implementation
//
ULatentAutomationCommandClientComponent::ULatentAutomationCommandClientComponent() :
	bReady(false), bObserving(false), bChecked(false), bDone(false), Description(FString())
{
	SetIsReplicatedByDefault(true);
}

void ULatentAutomationCommandClientComponent::ServerLatentCommandDescribe_Implementation(const FString& NewDescription)
{
	Description = NewDescription;
}

void ULatentAutomationCommandClientComponent::ServerLatentCommandReplicated_Implementation()
{
	bReady = true;
}

void ULatentAutomationCommandClientComponent::ServerLatentCommandObserving_Implementation()
{
	bObserving = true;
}

void ULatentAutomationCommandClientComponent::ServerLatentCommandChecked_Implementation()
{
	bChecked = true;
}

void ULatentAutomationCommandClientComponent::ServerLatentCommandDone_Implementation()
{
	bDone = true;
}

FString ULatentAutomationCommandClientComponent::Describe() const
{
	return Description;
}

bool ULatentAutomationCommandClientComponent::Ready() const
{
	return bReady;
}

bool ULatentAutomationCommandClientComponent::Observing() const
{
	return bObserving;
}

bool ULatentAutomationCommandClientComponent::Checked() const
{
	return bChecked;
}

bool ULatentAutomationCommandClientComponent::Done() const
{
	return bDone;
}
