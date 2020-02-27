#include "Engine/Engine.h"
#include "Engine/World.h"

#include "AngelscriptManager.h"
#include "AngelscriptType.h"
#include "AngelscriptBinds.h"

FAngelscriptBinds::FBind Bind_WorldType((int32)FAngelscriptBinds::EOrder::Early, []
{
	auto WorldType_ = FAngelscriptBinds::Enum("EWorldType");
	WorldType_["None"]			= EWorldType::None;
	WorldType_["Game"]			= EWorldType::Game;
	WorldType_["Editor"]		= EWorldType::Editor;
	WorldType_["PIE"]			= EWorldType::PIE;
	WorldType_["EditorPreview"]	= EWorldType::EditorPreview;
	WorldType_["GamePreview"]	= EWorldType::GamePreview;
	WorldType_["GameRPC"]		= EWorldType::GameRPC;
	WorldType_["Inactive"]		= EWorldType::Inactive;
});

FAngelscriptBinds::FBind Bind_World((int32)FAngelscriptBinds::EOrder::Late, []
{
	FAngelscriptBinds::BindGlobalVariable("UObject WorldContext", &FAngelscriptManager::CurrentWorldContext);
	FAngelscriptBinds::BindGlobalFunction("UWorld GetCurrentWorld()",
	[]() -> UWorld*
	{
		return GEngine->GetWorldFromContextObject(FAngelscriptManager::CurrentWorldContext, EGetWorldErrorMode::ReturnNull);
	});

	auto UWorld_ = FAngelscriptBinds::ExistingClass("UWorld");
	UWorld_.Method("bool IsGameWorld()", METHOD_TRIVIAL(UWorld, IsGameWorld));
	UWorld_.Method("bool ServerTravel(const FString& FURL, bool bAbsolute, bool bShouldSkipGameNotify)", METHOD_TRIVIAL(UWorld, ServerTravel));
	
	UWorld_.Method("float GetTimeSeconds() const", METHOD_TRIVIAL(UWorld, GetTimeSeconds));
	UWorld_.Method("float GetUnpausedTimeSeconds() const", METHOD_TRIVIAL(UWorld, GetUnpausedTimeSeconds));
	UWorld_.Method("float GetRealTimeSeconds() const", METHOD_TRIVIAL(UWorld, GetRealTimeSeconds));
	UWorld_.Method("float GetAudioTimeSeconds() const", METHOD_TRIVIAL(UWorld, GetAudioTimeSeconds));
	UWorld_.Method("float GetDeltaSeconds() const", METHOD_TRIVIAL(UWorld, GetDeltaSeconds));
	UWorld_.Method("bool IsStartingUp() const", [](UWorld* World) -> bool
	{
		return World->bStartup;
	});

	UWorld_.Property("EWorldType WorldType", &UWorld::WorldType);

	FAngelscriptBinds::BindGlobalVariable("int GFrameNumber", &GFrameNumber);
});
