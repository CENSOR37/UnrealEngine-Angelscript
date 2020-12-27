#include "UnitTest.h"
#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"
#include "Testing/AngelscriptTest.h"
#include "Testing/AngelscriptTestSettings.h"
#include "Testing/UnitTestGameState.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "GameMapsSettings.h"
#include "GenericPlatform/GenericPlatformMath.h"
#include "HAL/Platform.h"
#include "Misc/AutomationTest.h"
#include "Misc/FeedbackContext.h"
#include "Templates/Models.h"

#include "StartAngelscriptHeaders.h"
#include "as_context.h"
#include "EndAngelscriptHeaders.h"

void BindAdvanceTime(FAngelscriptBinds& T)
{
	T.Method("void AdvanceTime(float DeltaSecs)",
		[](FAngelscriptTest& Self, float DeltaSecs)
		{
			if (!WithEditor())
			{
				return;
			}
			UWorld* World = GEngine->GetWorldFromContextObject(FAngelscriptManager::CurrentWorldContext, EGetWorldErrorMode::ReturnNull);
			if (!World)
			{
				Self.Fail("Tried to advance time, but has no world");
				return;
			}

			GFrameCounter++;

			World->TimeSeconds += DeltaSecs;
			World->UnpausedTimeSeconds += DeltaSecs;
			World->RealTimeSeconds += DeltaSecs;
			World->AudioTimeSeconds += DeltaSecs;

			// Force pending timers to be added to the active timer queue
			World->GetTimerManager().Tick(0.f);

			// Advance time and trigger timers in the active timer queue
			GFrameCounter++;
			World->GetTimerManager().Tick(DeltaSecs);
		});
}

// This class picks up Angelscript errors that aren't coming through ReportError in FAngelscriptTest.
// Otherwise a test would fail in the Unreal test framework but not on hot reload if a test used, say, Error().
// We only need this for hot reload: if we run tests through Unreal it has its own similar output device.
class FUnitTestHotReloadFeedbackContext : public FFeedbackContext
{
public:
	FUnitTestHotReloadFeedbackContext() : NumErrors(0)
	{
	}

	// FOutputDevice interface.
	virtual void Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const class FName& Category) override
	{
		if (Verbosity == ELogVerbosity::Error)
		{
			// We just need to look for errors, the errors have already been printed to the log.
			NumErrors++;
		}
	}

	// Returns the number of errors in the log.
	int GetNumErrors() const
	{
		return NumErrors;
	}

private:
	int NumErrors;
};

FAngelscriptBinds::FBind Bind_AngelscriptUnitTesting(FAngelscriptBinds::EOrder::Late, [] {
	FBindFlags BindFlags;
	BindFlags.bPOD = false;

	FAngelscriptBinds T = FAngelscriptBinds::ValueClass<FAngelscriptTest>("FUnitTest", BindFlags);

	FAngelscriptTest::BindAsserts(T);

	BindAdvanceTime(T);
});

void ConfigureUnitTestWorld(UWorld* World)
{
	// No map is ever loaded in unit tests, so set an empty game state and game mode to save
	// some nullptrs. The UnitTest game mode is defined in DefaultEngine.ini.
	AUnitTestsGameState* TestGamestate = World->SpawnActor<AUnitTestsGameState>();
	UGameInstance* GameInstance = NewObject<UGameInstance>();
	World->SetGameState(TestGamestate);
	World->SetGameInstance(GameInstance);

	// Try to retrieve the UnitTest game mode alias. If it isn't set, this .uproject hasn't configured
	// it and we'll run without a game mode.
	FString GameModeName = GetDefault<UGameMapsSettings>()->GetGameModeForName("UnitTest");
	if (GameModeName == "UnitTest")
	{
		UE_LOG(Angelscript, Log, TEXT("Found no +GameModeClassAliases=(Name=\"UnitTest\"...) in any .ini, tests will run without a game mode."));
		return;
	}

	FURL URL(nullptr, TEXT("/Game/MapThatDoesntExist?game=UnitTest"), ETravelType::TRAVEL_Absolute);
	World->SetGameMode(URL);
}

bool RunOneUnitTest(FAngelscriptManager* AngelscriptManager, TSharedRef<FAngelscriptModuleDesc> Module, asIScriptFunction* TestFunction)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("UnitTestWorld"));

	FWorldContext& WorldContext = GEngine->CreateNewWorldContext(EWorldType::Game);
	WorldContext.SetCurrentWorld(World);

	FUnitTestHotReloadFeedbackContext LogDevice;
	GLog->AddOutputDevice(&LogDevice);

	ConfigureUnitTestWorld(World);

	FURL URL;
	World->InitializeActorsForPlay(URL);

	// Cache global frame counter so we can "tick" it internally in tests.
	const int GFrameCounterBefore = GFrameCounter;

	double TestStartTime = FPlatformTime::Seconds();
	FAngelscriptTest T(&(*Module), TestFunction, AngelscriptManager);
	UE_LOG(Angelscript, Log, TEXT("[RUN]    %s"), *T.QualifiedTestName());

	FAngelscriptContext Context(World);

	T.StartTest(Context);

	GLog->RemoveOutputDevice(&LogDevice);
	World->DestroyWorld(false);
	GEngine->DestroyWorldContext(World);

	double ElapsedSecs = FPlatformTime::Seconds() - TestStartTime;
	bool bFailed = LogDevice.GetNumErrors() > 0;
	if (bFailed)
	{
		UE_LOG(Angelscript, Log, TEXT("[FAILED] %s (%.4f ms)"), *T.QualifiedTestName(), ElapsedSecs * 1000.0);
	}
	else
	{
		UE_LOG(Angelscript, Log, TEXT("[OK]     %s (%.4f ms)"), *T.QualifiedTestName(), ElapsedSecs * 1000.0);
	}

	// Restore global frame counter
	GFrameCounter = GFrameCounterBefore;

	return !bFailed;
}

// This is the entry point for running the scripts on hot reload.
bool RunAngelscriptUnitTests(
	const TArray<TSharedRef<FAngelscriptModuleDesc>>& ActiveModules,
	FAngelscriptManager* AngelscriptManager)
{
	if (!GetDefault<UAngelscriptTestSettings>()->bRunUnitTestsOnHotReload) {
		UE_LOG(Angelscript, Log, TEXT("Skipping unit tests because bRunUnitTestsOnHotReload=false."));
		return true;
	}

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
