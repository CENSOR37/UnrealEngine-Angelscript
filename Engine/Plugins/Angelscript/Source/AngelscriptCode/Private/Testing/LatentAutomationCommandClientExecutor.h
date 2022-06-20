#include "LatentAutomationCommand.h"

#include "LatentAutomationCommandClientExecutor.generated.h"

// Contains the execution phases of the client latent command
enum class EClientExecutorState
{
	SETUP,
	READY,
	OBSERVING,
	OBSERVED,
	DONE
};

// ALatentAutomationCommandClientExecutor
//
// Executes a ULatentAutomationCommand on client.
// 
// This Actor replicates. The provided ULatentAutomationCommand will be replicated.
// When ticking, this Actor will inject a component into the player controller to be
// able to synchronize execution between client and server.
// This Actor executes the test on client.
//
// The executor will use the different replicated properties to communicate the
// different phases of execution from server to client.
UCLASS()
class ALatentAutomationCommandClientExecutor : public AActor
{
	GENERATED_BODY()
public:
	ALatentAutomationCommandClientExecutor();

	// Used by the Latent Command execution
	void SetTest(ULatentAutomationCommand* LatentCommand);
	bool AllowsTimeout() const;
	bool Before();
	bool Update();
	bool After();
	FString Describe() const;

	// Prepares client component on server for synchronization
	// and executes the test on client
	void Tick(float DeltaTime) override;
	void TickServer();
	void TickClient();
	bool ClientComponentInjected();
	bool ClientComponentFound();

	// Used by server to synchronize execution
	void StartBefore();
	void StartUpdate();
	void StartAfter();

	//
	// Used by client to synchronize execution
	//
	bool CanStartBefore() const;
	bool CanStartUpdate() const;
	bool CanStartAfter() const;

	// Allows replication for properties and subobjects
	bool IsSupportedForNetworking() const override;
	bool ReplicateSubobjects(UActorChannel* Channel, FOutBunch* Bunch, FReplicationFlags* RepFlags) override;
	void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	EClientExecutorState CurrentState;
	FString Description;

	ULatentAutomationCommandClientComponent* ClientComponent;

	UPROPERTY(Replicated)
	ULatentAutomationCommand* LatentCommand;

	// Server-Client synchronization data
	UPROPERTY(Replicated)
	bool bCanStartBefore;

	UPROPERTY(Replicated)
	bool bCanStartUpdate;

	UPROPERTY(Replicated)
	bool bCanStartAfter;
};

// ULatentAutomationCommandClientComponent
//
// Used for synchronizing the state of ALatentAutomationCommandClientExecutor.
// 
// The client executor will use the different RPC from this component to communicate the
// different phases of execution from client to server.
UCLASS()
class ULatentAutomationCommandClientComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	ULatentAutomationCommandClientComponent();

	bool Ready() const;
	bool Observing() const;
	bool Checked() const;
	bool Done() const;

	FString Describe() const;

	UFUNCTION(Server, Reliable)
	void ServerLatentCommandReplicated();

	UFUNCTION(Server, Reliable)
	void ServerLatentCommandObserving();

	UFUNCTION(Server, Reliable)
	void ServerLatentCommandChecked();

	UFUNCTION(Server, Reliable)
	void ServerLatentCommandDone();

	UFUNCTION(Server, Reliable)
	void ServerLatentCommandDescribe(const FString& NewDescription);

private:
	bool bReady;
	bool bObserving;
	bool bChecked;
	bool bDone;

	FString Description;
};
