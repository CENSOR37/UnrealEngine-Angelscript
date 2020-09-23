#include "Engine/AssetManager.h"

#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"

#include "Helper_ToString.h"

FAngelscriptBinds::FBind Bind_PrimaryAssetType(FAngelscriptBinds::EOrder::Late, []
{
	auto FPrimaryAssetType_ = FAngelscriptBinds::ExistingClass("FPrimaryAssetType");

	FPrimaryAssetType_.Constructor("void f(FName InName)", [](FPrimaryAssetType* Address, FName InName)
	{
		new(Address) FPrimaryAssetType(InName);
	});
	SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR(FPrimaryAssetType_, "FPrimaryAssetType");

	FPrimaryAssetType_.Method("FName GetName() const", METHOD_TRIVIAL(FPrimaryAssetType, GetName));
	FPrimaryAssetType_.Method("bool IsValid() const", METHOD_TRIVIAL(FPrimaryAssetType, IsValid));

	FPrimaryAssetType_.Method("bool opEquals(const FPrimaryAssetType& Other) const", METHODPR_TRIVIAL(bool, FPrimaryAssetType, operator==, (const FPrimaryAssetType&) const));

	FToStringHelper::Register(TEXT("FPrimaryAssetType"), [](void* Ptr, FString& Str)
	{
		Str += ((FPrimaryAssetType*)Ptr)->ToString();
	});
});

FAngelscriptBinds::FBind Bind_PrimaryAssetId(FAngelscriptBinds::EOrder::Late, []
{
	auto FPrimaryAssetId_ = FAngelscriptBinds::ExistingClass("FPrimaryAssetId");

	FPrimaryAssetId_.Constructor("void f(const FString& InString)", [](FPrimaryAssetType* Address, const FString& InString)
	{
		new(Address) FPrimaryAssetId(InString);
	});
	SCRIPT_TRIVIAL_NATIVE_CONSTRUCTOR(FPrimaryAssetId_, "FPrimaryAssetId");

	FPrimaryAssetId_.Method("bool IsValid() const", METHOD_TRIVIAL(FPrimaryAssetId, IsValid));

	FPrimaryAssetId_.Method("bool opEquals(const FPrimaryAssetId& Other) const", METHODPR_TRIVIAL(bool, FPrimaryAssetId, operator==, (const FPrimaryAssetId&) const));

	FToStringHelper::Register(TEXT("FPrimaryAssetId"), [](void* Ptr, FString& Str)
	{
		Str += ((FPrimaryAssetId*)Ptr)->ToString();
	});
});

FAngelscriptBinds::FBind Bind_AssetManager(FAngelscriptBinds::EOrder::Late, []
{
	auto UAssetManager_ = FAngelscriptBinds::ExistingClass("UAssetManager");
	
	UAssetManager_.Method("FPrimaryAssetId GetPrimaryAssetIdForPath(const FSoftObjectPath& ObjectPath) const", METHODPR_TRIVIAL(FPrimaryAssetId, UAssetManager, GetPrimaryAssetIdForPath, (const FSoftObjectPath&) const));
	UAssetManager_.Method("FPrimaryAssetId GetPrimaryAssetIdForPath(FName ObjectPath) const", METHODPR_TRIVIAL(FPrimaryAssetId, UAssetManager, GetPrimaryAssetIdForPath, (FName ObjectPath) const));
	UAssetManager_.Method("FSoftObjectPath GetPrimaryAssetPath(const FPrimaryAssetId& PrimaryAssetId) const", METHOD_TRIVIAL(UAssetManager, GetPrimaryAssetPath));

	{
		FAngelscriptBinds::FNamespace ns("UAssetManager");
		FAngelscriptBinds::BindGlobalFunction("bool IsValid()", FUNC_TRIVIAL(UAssetManager::IsValid));
		FAngelscriptBinds::BindGlobalFunction("UAssetManager Get()", FUNC_TRIVIAL(UAssetManager::GetIfValid));
	}
});