#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"

#include "AngelscriptCode/Private/Binds/Helper_StructType.h"
#include "AngelscriptCode/Private/Binds/Helper_ToString.h"

#include "GameplayTagContainer.h"

FAngelscriptBinds::FBind Bind_FGameplayTagQuery(FAngelscriptBinds::EOrder::Late, [] {
	auto FGameplayTagQuery_ = FAngelscriptBinds::ExistingClass("FGameplayTagQuery");

	{
		FAngelscriptBinds::FNamespace ns("FGameplayTagQuery");
		FAngelscriptBinds::BindGlobalVariable("FGameplayTagQuery EmptyQuery", &FGameplayTagQuery::EmptyQuery);

		FAngelscriptBinds::BindGlobalFunction("FGameplayTagQuery MakeQuery_MatchAnyTags()", &FGameplayTagQuery::MakeQuery_MatchAnyTags);
		FAngelscriptBinds::BindGlobalFunction("FGameplayTagQuery MakeQuery_MatchAllTags()", &FGameplayTagQuery::MakeQuery_MatchAllTags);
		FAngelscriptBinds::BindGlobalFunction("FGameplayTagQuery MakeQuery_MatchNoTags()", &FGameplayTagQuery::MakeQuery_MatchNoTags);
		FAngelscriptBinds::BindGlobalFunction("FGameplayTagQuery MakeQuery_MatchTag()", &FGameplayTagQuery::MakeQuery_MatchTag);
	}
});

FAngelscriptBinds::FBind Bind_FGameplayTag(FAngelscriptBinds::EOrder::Late, [] {
	auto FGameplayTag_ = FAngelscriptBinds::ExistingClass("FGameplayTag");

	{
		FAngelscriptBinds::FNamespace ns("FGameplayTag");
		FAngelscriptBinds::BindGlobalFunction("FGameplayTag RequestGameplayTag(const FName& TagName, bool ErrorIfNotFound = true)", FUNC_TRIVIAL(FGameplayTag::RequestGameplayTag));
	}

	FGameplayTag_.Method("bool opEquals(const FGameplayTag& Other) const", METHODPR_TRIVIAL(bool, FGameplayTag, operator==, (FGameplayTag const& Other) const));
	FGameplayTag_.Method("FName GetTagName() const", METHOD_TRIVIAL(FGameplayTag, GetTagName));

	FToStringHelper::Register(TEXT("FGameplayTag"), [](void *Ptr, FString &Str) {
		Str += ((FGameplayTag *)Ptr)->ToString();
	});
});
