#include "UObjectTickable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

UWorld* UObjectTickable::GetWorld() const
{
	return World;
}

void UObjectTickable::SetWorld(UWorld* InWorld)
{
	World = InWorld;
}

void UObjectTickable::SetWorldContext(UObject* WorldContext)
{
	World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull);
}

TStatId UObjectTickable::GetStatId() const
{
	return GetStatID();
}

void UObjectTickable::Tick(float DeltaTime)
{
	BP_Tick(DeltaTime);
}
