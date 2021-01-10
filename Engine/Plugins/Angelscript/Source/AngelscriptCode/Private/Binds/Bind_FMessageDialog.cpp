#include "AngelscriptManager.h"
#include "AngelscriptType.h"
#include "AngelscriptBinds.h"

#include "GenericPlatform/GenericPlatformMisc.h"

FAngelscriptBinds::FBind Bind_AppMsgType((int32)FAngelscriptBinds::EOrder::Early, []
{
	auto AppMsgType_ = FAngelscriptBinds::Enum("EAppMsgType");
	AppMsgType_["Ok"]						= EAppMsgType::Ok;
	AppMsgType_["YesNo"]					= EAppMsgType::YesNo;
	AppMsgType_["OkCancel"]					= EAppMsgType::OkCancel;
	AppMsgType_["YesNoCancel"]				= EAppMsgType::YesNoCancel;
	AppMsgType_["CancelRetryContinue"]		= EAppMsgType::CancelRetryContinue;
	AppMsgType_["YesNoYesAllNoAll"]			= EAppMsgType::YesNoYesAllNoAll;
	AppMsgType_["YesNoYesAllNoAllCancel"]	= EAppMsgType::YesNoYesAllNoAllCancel;
	AppMsgType_["YesNoYesAll"]				= EAppMsgType::YesNoYesAll;
});

FAngelscriptBinds::FBind Bind_AppReturnType((int32) FAngelscriptBinds::EOrder::Early, [] {
	auto AppReturnType_ = FAngelscriptBinds::Enum("EAppReturnType");
	AppReturnType_["No"]		= EAppReturnType::No;
	AppReturnType_["Yes"]		= EAppReturnType::Yes;
	AppReturnType_["YesAll"]	= EAppReturnType::YesAll;
	AppReturnType_["NoAll"]		= EAppReturnType::NoAll;
	AppReturnType_["Cancel"]	= EAppReturnType::Cancel;
	AppReturnType_["Ok"]		= EAppReturnType::Ok;
	AppReturnType_["Retry"]		= EAppReturnType::Retry;
	AppReturnType_["Continue"]	= EAppReturnType::Continue;
});

FAngelscriptBinds::FBind Bind_FMessageDialog((int32)FAngelscriptBinds::EOrder::Late, []
{
	FAngelscriptBinds::FNamespace ns("FMessageDialog");
	FAngelscriptBinds::BindGlobalFunction("EAppReturnType Open(EAppMsgType MessageType, const FText& Message, FText OptionalTitle = FText())", 
		[](EAppMsgType::Type MessageType, const FText& Message, FText OptionalTitle) -> EAppReturnType::Type
		{
			return FMessageDialog::Open(MessageType, Message, &OptionalTitle);
		});
});
