#include "AngelscriptTestSettings.h"
#include "UObject/UnrealType.h"

UAngelscriptTestSettings::UAngelscriptTestSettings(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

FName UAngelscriptTestSettings::GetContainerName() const
{
	static const FName ContainerName("Project");
	return ContainerName;
}

FName UAngelscriptTestSettings::GetCategoryName() const
{
	static const FName EditorCategoryName("Editor");
	return EditorCategoryName;
}
