#include "UnitTest.h"
#include "AngelscriptBinds.h"
#include "AngelscriptManager.h"

#include "Engine/Engine.h"
#include "HAL/Platform.h"
#include "Concepts/EqualityComparable.h"
#include "Templates/Models.h"
#include "Containers/UnrealString.h"

#include "StartAngelscriptHeaders.h"
#include "as_context.h"
#include "EndAngelscriptHeaders.h"

struct FAngelscriptUnitTesting
{
	int ErrorCount;
	FAngelscriptModuleDesc* Module;
	FString FunctionName;
	FAngelscriptManager* AngelscriptManager;
};

void ReportError(FAngelscriptUnitTesting& Testing, const FString& Message)
{
	int Column = 0;
	int Line = asGetActiveContext()->GetLineNumber(0, &Column);

	FAngelscriptManager::FDiagnostic Diagnostic;
	Diagnostic.Row = Line;
	Diagnostic.Column = Column;
	Diagnostic.bIsError = true;
	Diagnostic.bIsInfo = false;
	if (!Message.IsEmpty())
	{
		Diagnostic.Message = TEXT("Unit Test: ") + Testing.Module->ModuleName + TEXT(": ") + Message;
	}
	else
	{
		Diagnostic.Message = TEXT("Unit Test: ") + Testing.Module->ModuleName + TEXT(": ") + Testing.FunctionName;
	}


	Testing.AngelscriptManager->ScriptCompileError(Testing.Module->Code[0].AbsoluteFilename, Diagnostic);
	Testing.ErrorCount++;
}

// The TEnableIf enforces that our object types actually have operator!=.
template <typename T>
typename TEnableIf<TModels<CEqualityComparable, T>::Value, void>::Type ImplAssertEq(FAngelscriptBinds& Testing_, const char* AngelScriptType)
{
	const FString Signature = FString::Printf(TEXT("void AssertEquals(const %s Left, const %s Right, const FString& Message = \"\")"), *FString(AngelScriptType), *FString(AngelScriptType));
	Testing_.Method(Signature, [](FAngelscriptUnitTesting& Self, const T Left, const T Right, const FString& Message)
	{
#if WITH_EDITOR
		if (UNLIKELY(Left != Right))
		{
			FString ErrorMessage = FString::Printf(
				TEXT("Assertion failed (Left == Right)\n Left: `%s`\nRight: `%s`\nIn: %s"),
				*LexToString(Left),
				*LexToString(Right),
				*Self.FunctionName
			);

			if (!Message.IsEmpty())
			{
				ErrorMessage += "\n" + Message;
			}
			ReportError(Self, ErrorMessage);
		}
#endif
	});
}

// The TEnableIf enforces that our object types actually have operator==.
template <typename T>
typename TEnableIf<TModels<CEqualityComparable, T>::Value, void>::Type ImplAssertNotEq(FAngelscriptBinds& Testing_, const char* AngelScriptType)
{
	const FString Signature = FString::Printf(TEXT("void AssertNotEquals(const %s Left, const %s Right, const FString& Message = \"\")"),
	                                          *FString(AngelScriptType), *FString(AngelScriptType));
	Testing_.Method(Signature, [](FAngelscriptUnitTesting& Self, const T Left, const T Right, const FString& Message)
	{
#if WITH_EDITOR
		if (UNLIKELY(Left == Right))
		{
			FString ErrorMessage = FString::Printf(
				TEXT("Assertion failed (Left != Right)\n Left: `%s`\nRight: `%s`\nIn: %s"),
				*LexToString(Left),
				*LexToString(Right),
				*Self.FunctionName
			);

			if (!Message.IsEmpty())
			{
				ErrorMessage += "\n" + Message;
			}

			ReportError(Self, ErrorMessage);
		}
#endif
	});
}

template <typename T>
void ImplAssertSame(FAngelscriptBinds& Testing_, const char* AngelScriptType)
{
	static_assert(std::is_pointer<T>::value, "AssertSame only makes sense with pointers.");
	check(!FString(AngelScriptType).Contains("*"));  // AngelScript, however, only has references.

	const FString Signature = FString::Printf(TEXT("void AssertSame(const %s Left, const %s Right, const FString& Message = \"\")"),
	                                          *FString(AngelScriptType), *FString(AngelScriptType));
	Testing_.Method(Signature, [](FAngelscriptUnitTesting& Self, const T Left, const T Right, const FString& Message)
	{
#if WITH_EDITOR
		if (UNLIKELY(Left != Right))
		{
			FString ErrorMessage = FString::Printf(
				TEXT("Assertion failed (Left is same object as Right)\n Left: `%x`\nRight: `%x`\nIn: %s"),
				*LexToString(Left),
				*LexToString(Right),
				*Self.FunctionName
			);

			if (!Message.IsEmpty())
			{
				ErrorMessage += "\n" + Message;
			}
			ReportError(Self, ErrorMessage);
		}
#endif
	});
}

template <typename T>
void ImplAssertNotSame(FAngelscriptBinds& Testing_, const char* AngelScriptType)
{
	static_assert(std::is_pointer<T>::value, "AssertNotSame only makes sense with pointers.");
	check(!FString(AngelScriptType).Contains("*"));  // AngelScript, however, only has references.

	const FString Signature = FString::Printf(TEXT("void AssertNotSame(const %s Left, const %s Right, const FString& Message = \"\")"),
	                                          *FString(AngelScriptType), *FString(AngelScriptType));
	Testing_.Method(Signature, [](FAngelscriptUnitTesting& Self, const T Left, const T Right, const FString& Message)
	{
#if WITH_EDITOR
		if (UNLIKELY(Left == Right))
		{
			FString ErrorMessage = FString::Printf(
				TEXT("Assertion failed (Left is not the same object as Right)\n Left: `%x`\nRight: `%x`\nIn: %s"),
				*LexToString(Left),
				*LexToString(Right),
				*Self.FunctionName
			);

			if (!Message.IsEmpty())
			{
				ErrorMessage += "\n" + Message;
			}
			ReportError(Self, ErrorMessage);
		}
#endif
	});
}

FAngelscriptBinds::FBind Bind_AngelscriptUnitTesting(FAngelscriptBinds::EOrder::Late, []
{
	FBindFlags BindFlags;
	BindFlags.bPOD = true;
	auto Testing_ = FAngelscriptBinds::ValueClass<FAngelscriptUnitTesting>("FUnitTest", BindFlags);

	Testing_.Method("void Error(const FString& Message)",
	[](FAngelscriptUnitTesting& Self, const FString& Message)
	{
#if WITH_EDITOR
		ReportError(Self, Message);
#endif
	});

	Testing_.Method("void Assert(bool Expression, const FString& Message = \"\")",
	[](FAngelscriptUnitTesting& Self, bool Expression, const FString& Message)
	{
#if WITH_EDITOR
		if (UNLIKELY(!Expression))
		{
			ReportError(Self, Message);
		}
#endif
	});

	ImplAssertEq<int>(Testing_, "int");
	ImplAssertEq<float>(Testing_, "float");
	ImplAssertEq<bool>(Testing_, "bool");
	ImplAssertSame<UObject*>(Testing_, "UObject");

	ImplAssertNotEq<int>(Testing_, "int");
	ImplAssertNotEq<float>(Testing_, "float");
	ImplAssertNotEq<bool>(Testing_, "bool");
	ImplAssertNotSame<UObject*>(Testing_, "UObject");
});


bool RunAngelscriptUnitTests(const TArray<TSharedRef<FAngelscriptModuleDesc>>& ModulesToTest, FAngelscriptManager* AngelscriptManager)
{
	bool AllTestsPass = true;
#if WITH_EDITOR
	int UnitTestCount = 0;

	double UnitTestStartTime = FPlatformTime::Seconds();

	UWorld* World = nullptr;
	for (auto& Module : ModulesToTest)
	{
		if (Module->TestFunctions.Num() == 0)
		{
			continue;
		}

		if (!World)
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			FWorldContext& WorldContext = GEngine->CreateNewWorldContext(EWorldType::Game);
			WorldContext.SetCurrentWorld(World);

			FURL URL;
			World->InitializeActorsForPlay(URL);
			World->BeginPlay();
		}

		double TestStartTime = FPlatformTime::Seconds();
		FAngelscriptUnitTesting T;
		T.Module = &(*Module);
		T.ErrorCount = 0;
		T.AngelscriptManager = AngelscriptManager;
		for (auto F : Module->TestFunctions)
		{
			T.FunctionName = F->GetName();

			if (UnitTestCount++ == 0)
			{
				UE_LOG(Angelscript, Log, TEXT("== Running unit tests =="));
			}

			FAngelscriptContext Context(World);
			Context->Prepare(F);
			Context->SetArgObject(0, &T);
			switch (Context->Execute())
			{
			case asEXECUTION_EXCEPTION:
			case asEXECUTION_ERROR:
				T.ErrorCount++;
				break;
			default :
				break;
			};
		}

		auto ElapsedTestTime = FPlatformTime::Seconds() - TestStartTime;

		if (T.ErrorCount == 0)
		{
			UE_LOG(Angelscript, Log, TEXT("   Module: %20s %8.0f ms PASS"), *Module->ModuleName, ElapsedTestTime * 1000.0);
		}
		else
		{
			UE_LOG(Angelscript, Log, TEXT("   Module: %20s %8.0f ms FAIL(%d)"), *Module->ModuleName, ElapsedTestTime * 1000.0, T.ErrorCount);
		}

		AllTestsPass = AllTestsPass && (T.ErrorCount == 0);
	}

	if (World)
	{
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	}

	if (UnitTestCount > 0)
	{
		UE_LOG(Angelscript, Log, TEXT("== Running unit tests total time %8.3f s =="), FPlatformTime::Seconds() - UnitTestStartTime);
	}

#endif

	return AllTestsPass;
}


void SaveUnitTestFunctions(const FAngelscriptModuleDesc& Module, TArray<asIScriptFunction*>& TestFunctions)
{
#if WITH_EDITOR
	const asIScriptModule* ScriptModule = Module.ScriptModule;
	if (!ScriptModule)
	{
		// Compilation failed most likely.
		return;
	}

	// Find all 'void Test_<name>(FUnitTest& T)' functions declared in the module
	auto IsTestFunction = [](asIScriptFunction* F)
	{
		int TypeId;
		asDWORD Flags;
		int Result;
		asITypeInfo* Type;

		bool Match =
			(F->GetParamCount() == 1) &&
			(FCStringAnsi::Strncmp("Test_", F->GetName(), 5) == 0) &&
			((Result = F->GetParam(0, &TypeId, &Flags)) == asSUCCESS) &&
			((Flags & asTM_INOUTREF) == asTM_INOUTREF) &&
			((Flags & asTM_CONST) == 0) &&
			((Type = F->GetEngine()->GetTypeInfoById(TypeId)) != nullptr) &&
			(FCStringAnsi::Strcmp(Type->GetName(), "FUnitTest") == 0);

		return Match;
	};

	for (asUINT i = 0, iEnd = ScriptModule->GetFunctionCount(); i < iEnd; ++i)
	{
		auto Function = ScriptModule->GetFunctionByIndex(i);
		if (IsTestFunction(Function))
		{
			TestFunctions.Add(Function);
		}
	}

#endif
}


#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAngelscriptUnitTests, "Angelscript.UnitTests", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)


bool FAngelscriptUnitTests::RunTest(const FString& Parameters)
{
	auto ModulesToTest = FAngelscriptManager::Get().GetActiveModules();
	return RunAngelscriptUnitTests(ModulesToTest, &FAngelscriptManager::Get());
}

#endif
