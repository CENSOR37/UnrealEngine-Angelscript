#pragma once

#include "AngelscriptManager.h"

class AssertFormatter;
struct FAngelscriptBinds;
class asIScriptFunction;

class FAngelscriptTest
{
public:
	/**
	 * @param Module 	The module where the test is defined.
	 * @param FunctionName 	The name of the test function.
	 * @param AngelscriptManager	The Angelscript manager.
	 */
	FAngelscriptTest(
        FAngelscriptModuleDesc* Module,
        asIScriptFunction* TestFunction,
        FAngelscriptManager* AngelscriptManager);
    ~FAngelscriptTest();

    /**
	 * Executes all the Angelscript in the test.
	 *
	 * The test is considered finished when PrintResults is called later.
	 * Normally this is done right after this method returns, but in
	 * integration tests we also have to wait for latent actions to finish.
	 *
	 * @param AngelscriptContext	The AS context to execute within. This contains
	 * 								the UWorld and AS environment.
	 */
    void StartTest(FAngelscriptContext& AngelscriptContext);

    /**
     * Prints results of the current test run to the Unreal log.
     * @param ElapsedSecs   Elapsed test time.
     */
	void PrintResults(double ElapsedSecs) const;

    /**
     * @return True if no errors were reported.
     */
	bool Succeeded() const
	{
		return ErrorCount == 0;
	}

	/**
	 * @return ModuleName.Testname.
	 */
	FString QualifiedTestName() const;

public:
	/**
	 * Exports the assert methods on this class as Angelscript methods.
	 *
	 * @param Binds The binding class to put the bindings on.
	 */
	static void BindAsserts(FAngelscriptBinds& Binds);

public:
    // These functions implement various asserts that ReportError if they fail.
	void Fail(const FString& Message);
	template <typename T>
	void AssertEquals(const T Expected, const T Actual, const FString& Message);
	template <typename T>
	void AssertNotEquals(const T Expected, const T Actual, const FString& Message);
	template <typename T>
	void AssertAlmostEquals(const T Expected, const T Actual, const T AbsError, const FString& Message);
	template <typename T>
	void AssertGreaterThan(const T Expected, const T Actual, const FString& Message);
	template <typename T>
	void AssertLessThan(const T Expected, const T Actual, const FString& Message);
	void AssertSame(const UObject* Expected, const UObject* Actual, const FString& Message);
	void AssertNotSame(const UObject* Expected, const UObject* Actual, const FString& Message);
	void AssertTrue(bool Expression, const FString& Message);
	void AssertFalse(bool Expression, const FString& Message);
	void AssertNull(const UObject* Object, const FString& Message);
	void AssertNotNull(const UObject* Object, const FString& Message);

public:
	/**
	 * Mark the test as failed.
	 *
	 * Only use this if you discover errors outside the test framework, and those errors
	 * are already in the log.
	 */
	void FailTest();

protected:
	/**
	 * Reports an error through the Angelscript manager.
	 *
	 * This error shows up in the Problems pane in VSCode in practice.
	 * It is also printed to the Unreal log as an error, which will
	 * report an error to the automation framework if this test is
	 * running within the Unreal automation framework.
     *
	 * @param Message: A description of the error.
	 * @param Line: The Angelscript line associated with the error.
	 * @param Column: The Angelscript column associated with the error.
	 */
	void ReportError(const FString& Message, int Line, int Column);

	/**
	 * Get the current Angelscript line and column.
	 *
	 * Can only be called while StartTest is running.
	 * @param Line Line to be filled in.
	 * @param Column Column to be filled in.
	 * @return False if we're outside StartTest.
	 */
	bool GetCurrentLineAndColumn(int& Line, int& Column) const;

private:
	// Reports error on the current Angelscript line. Can only be used while Angelscript is executing.
	void ReportErrorOnCurrentLine(const FString& Message);

private:
	int ErrorCount;
	FAngelscriptModuleDesc* Module;
	asIScriptFunction* TestFunction;
	FAngelscriptManager* AngelscriptManager;

	AssertFormatter* Formatter;
};

// Returns true if WITH_EDITOR is defined.
bool WithEditor();
