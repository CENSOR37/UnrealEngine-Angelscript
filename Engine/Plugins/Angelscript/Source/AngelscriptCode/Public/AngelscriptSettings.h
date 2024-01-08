#pragma once

#include "CoreMinimal.h"

#include "AngelscriptSettings.generated.h"

UENUM()
enum class EAngelscriptPropertyEditSpecifier : uint8
{
	EditAnywhere,
	EditInstanceOnly,
	EditDefaultsOnly,
	NotEditable,
};

UENUM()
enum class EAngelscriptPropertyBlueprintSpecifier : uint8
{
	BlueprintReadWrite,
	BlueprintReadOnly,
	BlueprintHidden,
};

UENUM()
enum class EAngelscriptMathNamespace : uint8
{
	// Use the Math:: namespace for math functions in angelscript
	Math UMETA(DisplayName = "Math::"),
	// Use the FMath:: namespace for math functions in angelscript
	FMath UMETA(DisplayName = "FMath::"),
};

UCLASS(Config=Engine, DefaultConfig)
class ANGELSCRIPTCODE_API UAngelscriptSettings : public UObject
{
	GENERATED_BODY()
public:
	// Additional preprocessor flags which will be defined when preprocessing angelscript files.
	// Add them e.g. to BaseEngine.ini:
	//   [/Script/AngelscriptCode.AngelscriptSettings]
	//   +PreprocessorFlags="FOO"
	//   +PreprocessorFlags="BAR"
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	TArray<FString> PreprocessorFlags;

	/* Whether to allow Asset() references to be used within script. (Requires editor restart) */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	bool bAllowScriptAssetReferences = false;

	/* Whether to allow any C++ function that starts with Get...() to be accessed as a property. (Requires editor restart) */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	bool bAllowImplicitPropertyAccessors = true;

	/* Whether to use the new automatic import system (explicit import statements no longer used) */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	bool bAutomaticImports = true;

	/* Emit warnings when import statements are used while automatic imports are turned on. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (EditCondition = "bAutomaticImports", EditConditionHides, ConfigRestartRequired = true))
	bool bWarnOnManualImportStatements = true;

	/* Namespace to use for math library functions in angelscript */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	EAngelscriptMathNamespace MathNamespace = EAngelscriptMathNamespace::Math;

	/* Whether UFUNCTION()s should be BlueprintCallable by default without explicit BlueprintCallable specifier. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	bool bDefaultFunctionBlueprintCallable = true;

	/* Default Edit access specifier for script UPROPERTY()s without explicit Edit specifier on classes. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	EAngelscriptPropertyEditSpecifier DefaultPropertyEditSpecifier = EAngelscriptPropertyEditSpecifier::EditAnywhere;

	/* Default Edit access specifier for script UPROPERTY()s without explicit Edit specifier on structs. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	EAngelscriptPropertyEditSpecifier DefaultPropertyEditSpecifierForStructs = EAngelscriptPropertyEditSpecifier::EditAnywhere;

	/* Default Blueprint access specifier for script UPROPERTY()s without explicit Blueprint specifier. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	EAngelscriptPropertyBlueprintSpecifier DefaultPropertyBlueprintSpecifier = EAngelscriptPropertyBlueprintSpecifier::BlueprintReadWrite;

	/* Some properties are implicitly treated as UPROPERTY:s to be seen correctly by the GC, if true this ensures such properties are marked as transient to avoid unintentional serialization */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	bool bMarkNonUpropertyPropertiesAsTransient = false;

	/* Whether we should use the ScriptName meta tag for namespaced binds if available. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	bool bUseScriptNameForBlueprintLibraryNamespaces = true;

	/**
	 * Whether any code that is placed within check() asserts, Print() statements and other development-only functions should only be allowed to call const methods.
	 * This is intended to help catch issues with side-effects being placed inside expressions that get compiled out in shipping builds.
	 */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	bool bForceConstWithinDevelopmentOnlyFunctions = true;

	/* Strip these prefixes from namespaced binds. For example, when stripping "Kismet": `UKismetSystemLibrary::IsStandalone()` becomes `SystemLibrary::IsStandalone()` */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	TArray<FString> BlueprintLibraryNamespacePrefixesToStrip = {
		"UKismet",
		"UBlueprint",
	};

	/* Strip these suffixes from namespaced binds. For example, when stripping "Library": `SystemLibrary::IsStandalone()` becomes `System::IsStandalone()` */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	TArray<FString> BlueprintLibraryNamespaceSuffixesToStrip = {
		"Statics",
		"Library",
		"BlueprintLibrary",
		"BlueprintFunctionLibrary",
		"FunctionLibrary",
	};

	/**
	 * Only in editor:
	 * If a script function takes longer than this time to execute, kill it with an exception.
	 * This allows the editor to recover from accidental infinite loops, but does not work in cooked games!
	 */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript")
	float EditorMaximumScriptExecutionTime = 1.f;

	/* In order to avoid confusion with blueprints, make the 'float' type in script resolve to 'float64'. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	bool bScriptFloatIsFloat64 = true;

	/* Deprecate usage of the 'double' type in script, in favor of 'float64' or just 'float' when bScriptFloatIsFloat64. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	bool bDeprecateDoubleType = false;

	/* Emit a warning when using a float constant (eg `0.f`) to initialize a double value. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	bool bWarnOnFloatConstantsForDoubleValues = false;

	/* Emit a warning for precision loss when integer division is used. */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript", Meta = (ConfigRestartRequired = true))
	bool bWarnIntegerDivision = true;

	/**
	 * Throw an exception when calling a function that requires a World Context to be set, but the current object is not in a world.
	 * Note: this error is only checked in editor for performance reasons.
	 */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript")
	bool bErrorWhenUsingInvalidWorldContext = true;

	/**
	 * Show a warning when the result of a const method is not used.
	 */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript")
	bool bWarnOnUnusedReturnValueForConstMethods = true;

	/**
	 * Show a warning when an implicit conversion between signed/unsigned integers can cause incorrect results.
	 */
	UPROPERTY(Config, EditDefaultsOnly, Category = "Angelscript")
	bool bWarnOnImplicitSignedUnsignedConversion = true;

	static UAngelscriptSettings& Get()
	{
		return *GetMutableDefault<UAngelscriptSettings>();
	}
};

