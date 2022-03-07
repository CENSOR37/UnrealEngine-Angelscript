// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"
#include "Engine/DeveloperSettings.h"
#include "AngelscriptTestSettings.generated.h"

UCLASS(config=Editor, defaultconfig, meta=(DisplayName="Angelscript Test Settings"))
class UAngelscriptTestSettings : public UDeveloperSettings
{
	GENERATED_UCLASS_BODY()

public:
	virtual FName GetContainerName() const override;
	virtual FName GetCategoryName() const override;
public:
	/** Where integration test maps are stored. */
	UPROPERTY(EditAnywhere, config, Category = IntegrationTests)
	FString IntegrationTestMapRoot;

	/** Whether tests on hot reload is enabled. */
	UPROPERTY(EditAnywhere, config, Category = UnitTests)
	bool bRunUnitTestsOnHotReload;

	/** When hot reloading, all tests depending on the newly recompiled files will be executed.
	 * Use this setting to limit the number of modules to be tested upon hot reload.
	 * Set to 0 to disable limit. */
	UPROPERTY(EditAnywhere, config, Category = UnitTests)
	int LimitNModulesToTestOnHotReload;

	/** Force garbage collection every N tests.
	 * This will also perform test execution in batches when hot reloading.
	 * All the tests of an AS module are added or not, so the number of test in a batch can
	 * be greater that this. Understand this setting as a minimum number of tests per batch but
	 * don't continue adding modules once this number has been reached.
	 * This allows the editor to refresh between batches and prevents a lock because of PhysX issues.
	 * Set to 0 to disable. 
	*/
	UPROPERTY(EditAnywhere, config, Category = UnitTests)
	int GarbageCollectEveryNTests;

	/** The game instance class to use for unit tests. */
	UPROPERTY(EditAnywhere, config, Category = UnitTests)
	const TSoftClassPtr<UGameInstance> UnitTestGameInstanceClass;

	/** Turn on code coverage measurements. Reports are written to Saved/CodeCoverage/.
	 *  Needs a restart to take effect.
	 */
	UPROPERTY(EditAnywhere, config, Category = CodeCoverage)
	bool bEnableCodeCoverage;

	/** Debug-break on ensures in tests. This is generally off in tests because ensures
	 * are intentionally triggered by tests all the time, which is really annoying.
	 */
	UPROPERTY(EditAnywhere, config, Category = Debugging)
	bool bEnableDebugBreaksInTests;

	/** Module names containing IntegrationTests must match the following regex pattern */
	UPROPERTY(EditAnywhere, config, Category = IntegrationTests)
	FString IntegrationTestNamingConventionRegex;

	/** Module names containing UnitTests must match the following regex pattern */
	UPROPERTY(EditAnywhere, config, Category = IntegrationTests)
	FString UnitTestNamingConventionRegex;

	/** Whether tests that use client/server should apply any network emulation. */
	UPROPERTY(EditAnywhere, config, Category = Tests)
	bool bEnableNetworkEmulation;

	/** The minimum latency of incoming packets. */
	UPROPERTY(EditAnywhere, config, Category = Tests)
	int InPacketsMinLatency;

	/** The maximum latency of incoming packets. */
	UPROPERTY(EditAnywhere, config, Category = Tests)
	int InPacketsMaxLatency;

	/** The packet loss percentage of incoming packets. */
	UPROPERTY(EditAnywhere, config, Category = Tests)
	int InPacketsPacketLossPercentage;
	
	/** The minimum latency of outgoing packets. */
	UPROPERTY(EditAnywhere, config, Category = Tests)
	int OutPacketsMinLatency;

	/** The maximum latency of outgoing packets. */
	UPROPERTY(EditAnywhere, config, Category = Tests)
	int OutPacketsMaxLatency;

	/** The packet loss percentage of outgoing packets. */
	UPROPERTY(EditAnywhere, config, Category = Tests)
	int OutPacketsPacketLossPercentage;
};
