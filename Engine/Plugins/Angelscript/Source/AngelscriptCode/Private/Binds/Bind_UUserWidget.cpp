#include "Components/SceneComponent.h"

#include "AngelscriptManager.h"
#include "AngelscriptType.h"
#include "AngelscriptBinds.h"

#include "Runtime/UMG/Public/Blueprint/WidgetTree.h"
#include "Runtime/UMG/Public/Blueprint/UserWidget.h"

FAngelscriptBinds::FBind Bind_UUserWidget((int32)FAngelscriptBinds::EOrder::Late, []
{
	auto UUserWidget_ = FAngelscriptBinds::ExistingClass("UUserWidget");

	UUserWidget_.Method("FText GetPaletteCategory()", [](UUserWidget* Widget)
	{
#if WITH_EDITORONLY_DATA
		return Widget->PaletteCategory;
#else
		return FText();
#endif
	});

	UUserWidget_.Method("void SetPaletteCategory(const FText& InPaletteCategory)", [](UUserWidget* Widget, const FText& InPaletteCategory)
	{
#if WITH_EDITORONLY_DATA
		Widget->PaletteCategory = InPaletteCategory;
#endif
	});

	UUserWidget_.Method("UWidget GetRootWidget() const", [](UUserWidget* Widget)
	{
		return Widget->GetRootWidget();
	});

	UUserWidget_.Method("void SetRootWidget(UWidget NewRootWidget)", [](UUserWidget* Widget, UWidget* NewRootWidget)
	{
		if (Widget->WidgetTree)
		{
			Widget->WidgetTree->RootWidget = NewRootWidget;
		}
	});

	UUserWidget_.Method("UWidget ConstructWidget(UClass WidgetClass, FName WidgetName = NAME_None)", [](UUserWidget* Widget, UClass* WidgetClass, FName WidgetName)
	{
		if (Widget->WidgetTree && ensureMsgf(WidgetClass && WidgetClass->IsChildOf(UWidget::StaticClass()), TEXT("Widget Class must be a subclass of UWidget! Right now AS won't let me use a TSubclassOf, very sad!")))
		{
			return Widget->WidgetTree->ConstructWidget<UWidget>(WidgetClass, WidgetName);
		}
		
		return (UWidget*)nullptr;
	});

	UUserWidget_.Method("bool RemoveWidget(UWidget WidgetToRemove)", [](UUserWidget* Widget, UWidget* WidgetToRemove)
	{
		if (Widget->WidgetTree)
		{
			return Widget->WidgetTree->RemoveWidget(WidgetToRemove);
		}

		return false;
	});
	
	UUserWidget_.Method("void GetAllWidgets(TArray<UWidget>& Widgets) const", [](UUserWidget* Widget, TArray<UWidget*>& Widgets)
	{
		if (Widget->WidgetTree)
		{
			Widget->WidgetTree->GetAllWidgets(Widgets);
		}
	});
});
