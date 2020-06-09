#include "UnitTest.h"
#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "Testing/AngelscriptTest.h"

#include "Engine/Engine.h"
#include "Misc/AutomationTest.h"
#include "GenericPlatform/GenericPlatformMath.h"
#include "HAL/Platform.h"
#include "Templates/Models.h"

#include "StartAngelscriptHeaders.h"
#include "as_context.h"
#include "EndAngelscriptHeaders.h"

FAngelscriptBinds::FBind Bind_AngelscriptUnitTesting(FAngelscriptBinds::EOrder::Late, [] {
	FBindFlags BindFlags;
	BindFlags.bPOD = true;

	FAngelscriptBinds UnitTest =
		FAngelscriptBinds::ValueClass<FAngelscriptTest>("FUnitTest", BindFlags);

	FAngelscriptTest::BindAsserts(UnitTest);
});

bool RunOneUnitTest(FAngelscriptManager* AngelscriptManager, TSharedRef<FAngelscriptModuleDesc> Module, asIScriptFunction* TestFunction)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	FWorldContext& WorldContext = GEngine->CreateNewWorldContext(EWorldType::Game);
	WorldContext.SetCurrentWorld(World);

	FURL URL;
	World->InitializeActorsForPlay(URL);

	double TestStartTime = FPlatformTime::Seconds();
	FAngelscriptTest T(&(*Module), TestFunction, AngelscriptManager);

	FAngelscriptContext Context(World);

	T.StartTest(Context);

	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);

	double ElapsedSecs = FPlatformTime::Seconds() - TestStartTime;

	T.PrintResults(ElapsedSecs);
	return T.Succeeded();
}

// This is the entry point for running the scripts on hot reload.
bool RunAngelscriptUnitTests(
	const TArray<TSharedRef<FAngelscriptModuleDesc>>& ActiveModules,
	FAngelscriptManager* AngelscriptManager)
{
	bool bAllTestsPass = true;
#if WITH_EDITOR
	for (const TSharedRef<FAngelscriptModuleDesc> &Module : ActiveModules)
	{
		for (auto Element : Module->UnitTestFunctions)
		{
			bAllTestsPass &= RunOneUnitTest(AngelscriptManager, Module, Element.Value);
		}
	}
#endif  // WITH_EDITOR
	return bAllTestsPass;
}

#if WITH_DEV_AUTOMATION_TESTS

// This test exposes the tests to the Test Automation tool in the editor, so that
// devs can run the tests there as well.
IMPLEMENT_COMPLEX_AUTOMATION_TEST(
	FAngelscriptUnitTests, "Angelscript.UnitTests",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter);

// Finds one test. Fails if the module or test don't exist (in that case there
// is a bug in DiscoverTests.cpp).
bool LookupUnitTest(const FString& ModuleAndTestName, TSharedPtr<struct FAngelscriptModuleDesc>* OutModule, asIScriptFunction** OutTestFunction)
{
	FString ModuleName;
	FString TestFunctionName;
	if (!ModuleAndTestName.Split(".", &ModuleName, &TestFunctionName, ESearchCase::IgnoreCase, ESearchDir::FromEnd))
	{
		UE_LOG(Angelscript, Error, TEXT("Invalid module and test name: %s"), *ModuleAndTestName);
		return false;
	}

	FAngelscriptManager* AngelscriptManager = &FAngelscriptManager::Get();
	*OutModule = AngelscriptManager->GetModule(ModuleName);
	if (*OutModule == nullptr)
	{
		UE_LOG(Angelscript, Error, TEXT("Was asked to run module %s, but it does not exist"), *ModuleName);
		return false;
	}

	*OutTestFunction = (*OutModule)->GetUnitTestFunction(TestFunctionName);
	if (*OutTestFunction == nullptr)
	{
		UE_LOG(Angelscript, Error, TEXT("Was asked to run test %s, but it does not exist"), *ModuleAndTestName);
		return false;
	}

	return true;
}

// Runs one test listed by GetTests.
bool FAngelscriptUnitTests::RunTest(const FString& ModuleAndTestName)
{
	asIScriptFunction* TestFunction;
	TSharedPtr<struct FAngelscriptModuleDesc> Module;
	if (!LookupUnitTest(ModuleAndTestName, &Module, &TestFunction))
	{
		return false;
	}
	return RunOneUnitTest(&FAngelscriptManager::Get(), Module.ToSharedRef(), TestFunction);
}

// Returns the list of tests to execute independently.
void FAngelscriptUnitTests::GetTests(
	TArray<FString>& OutBeautifiedNames,
	TArray<FString>& OutTestCommands) const
{
	auto ActiveModules = FAngelscriptManager::Get().GetActiveModules();
	for (const TSharedRef<FAngelscriptModuleDesc> &Module : ActiveModules)
	{
		for (auto Element : Module->UnitTestFunctions)
		{
			FString ModuleAndTestName = Module->ModuleName + "." + Element.Key;
			OutBeautifiedNames.Add(ModuleAndTestName);
			OutTestCommands.Add(ModuleAndTestName);
		}
	}
}

#endif // WITH_DEV_AUTOMATION_TESTS
