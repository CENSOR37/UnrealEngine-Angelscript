#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "Runtime/Engine/Classes/GameFramework/PlayerController.h"

FAngelscriptBinds::FBind Bind_APlayerController(FAngelscriptBinds::EOrder::Late, [] {
	auto APlayerController_ = FAngelscriptBinds::ExistingClass("APlayerController");

	APlayerController_.Method("void SetPlayer(UPlayer InPlayer)", METHOD_TRIVIAL(APlayerController, SetPlayer));
	APlayerController_.Method("ULocalPlayer GetLocalPlayer() const", METHOD_TRIVIAL(APlayerController, GetLocalPlayer));
});
