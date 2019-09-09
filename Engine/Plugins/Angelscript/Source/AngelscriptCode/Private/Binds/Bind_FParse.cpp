#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "Engine/EngineTypes.h"

FAngelscriptBinds::FBind Bind_FParse(FAngelscriptBinds::EOrder::Late, []
{
	FAngelscriptBinds::FNamespace ns("FParse");

	FAngelscriptBinds::BindGlobalFunction("bool Value(const FString& Stream, const FString& Match, FString& Value)", [](const FString& Stream, const FString& Match, FString& Value)
	{
		return FParse::Value(*Stream, *Match, Value);
	});

	FAngelscriptBinds::BindGlobalFunction("bool Value(const FString& Stream, const FString& Match, float& Value)", [](const FString& Stream, const FString& Match, float& Value)
	{
		return FParse::Value(*Stream, *Match, Value);
	});

	FAngelscriptBinds::BindGlobalFunction("bool Value(const FString& Stream, const FString& Match, int& Value)", [](const FString& Stream, const FString& Match, int& Value)
	{
		return FParse::Value(*Stream, *Match, Value);
	});
});