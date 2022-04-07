#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"

#include "AngelscriptCode/Private/Binds/Helper_StructType.h"
#include "AngelscriptCode/Private/Binds/Helper_ToString.h"

#include "GameplayTagContainer.h"
#include "GameplayTagsManager.h"
#include "GameplayTagsSettings.h"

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

	const UGameplayTagsSettings* GameplayTagsSettings = GetDefault<UGameplayTagsSettings>();
	if (GameplayTagsSettings != nullptr && GameplayTagsSettings->ImportTagsFromConfig)
	{
		const TArray<FGameplayTagTableRow>& GameplayTagList = GameplayTagsSettings->GameplayTagList;

		// We must bind to permanent memory, hence this static TSet
		static TSet<FGameplayTag> AngelscriptGameplayTags;
		for (const auto& RowTag : GameplayTagList)
		{
			const FGameplayTag Tag = UGameplayTagsManager::Get().RequestGameplayTag(RowTag.Tag);

			if (Tag.IsValid())
			{
				AngelscriptGameplayTags.Add(Tag);
				for (auto& ParentTag : Tag.GetGameplayTagParents())
				{
					AngelscriptGameplayTags.Add(ParentTag);
				}
			}
		}

		FAngelscriptBinds::FNamespace ns("GameplayTags");

		for (const FGameplayTag& GameplayTag : AngelscriptGameplayTags)
		{
			FString TagAsString = GameplayTag.ToString();

			// Exchange dots in the tag for underscores
			for (int32 Index = TagAsString.Len() - 1; Index >= 0; --Index)
			{
				if (TagAsString[Index] == '.')
				{
					TagAsString[Index] = '_';
				}
			}

			const FString Declaration = TEXT("const FGameplayTag ") + TagAsString;
			FAngelscriptBinds::BindGlobalVariable(TCHAR_TO_ANSI(*Declaration), &GameplayTag);
		}
	}
});
