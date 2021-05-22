#include "AngelscriptManager.h"
#include "AngelscriptType.h"
#include "AngelscriptBinds.h"
#include "Misc/MessageDialog.h"

#include "GenericPlatform/GenericPlatformMisc.h"

FAngelscriptBinds::FBind Bind_FMessageDialog((int32)FAngelscriptBinds::EOrder::Late, []
{
	FAngelscriptBinds::FNamespace ns("FMessageDialog");
	FAngelscriptBinds::BindGlobalFunction("EAppReturnType Open(EAppMsgType MessageType, const FText& Message, FText OptionalTitle = FText())", 
		[](EAppMsgType::Type MessageType, const FText& Message, FText OptionalTitle) -> EAppReturnType::Type
		{
			return FMessageDialog::Open(MessageType, Message, &OptionalTitle);
		});
});
