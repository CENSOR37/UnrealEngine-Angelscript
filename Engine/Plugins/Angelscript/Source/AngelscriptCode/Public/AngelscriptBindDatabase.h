/*
	The bind database is a cache file generated in the editor that is used in the cooked
	game to correctly bind all C++ symbols to angelscript without requiring full 
	editor metadata to be in the cooked game.
*/
#pragma once
#include "CoreMinimal.h"

struct FAngelscriptPropertyBind
{
	FString Declaration;
	FString UnrealPath;
	bool bCanWrite = false;
	bool bCanRead = false;
	bool bCanEdit = false;
	bool bGeneratedGetter = false;
	bool bGeneratedSetter = false;
	bool bGeneratedHandle = false;
	bool bGeneratedUnresolvedObject = false;
	FString GeneratedName;
	int32 Offset = 0;

	inline friend FArchive& operator<<(FArchive& Archive, FAngelscriptPropertyBind& Data)
	{
		Archive << Data.Declaration;
		Archive << Data.UnrealPath;
		Archive << Data.bCanWrite;
		Archive << Data.bCanRead;
		Archive << Data.bCanEdit;
		Archive << Data.bGeneratedGetter;
		Archive << Data.bGeneratedSetter;
		Archive << Data.GeneratedName;
		Archive << Data.bGeneratedHandle;
		Archive << Data.bGeneratedUnresolvedObject;
		Archive << Data.Offset;
		return Archive;
	}
};

struct FAngelscriptStructBind
{
	FString TypeName;
	FString UnrealPath;
	bool bPassAsInt = false;
	bool bPassAsFloat = false;
	bool bPassAsMemory = false;
	TArray<FAngelscriptPropertyBind> Properties;

	// * Temporary state
	class UScriptStruct* ResolvedStruct = nullptr;

	inline friend FArchive& operator<<(FArchive& Archive, FAngelscriptStructBind& Data)
	{
		Archive << Data.TypeName;
		Archive << Data.UnrealPath;
		Archive << Data.bPassAsInt;
		Archive << Data.bPassAsFloat;
		Archive << Data.bPassAsMemory;
		Archive << Data.Properties;
		return Archive;
	}
};

struct FAngelscriptMethodBind
{
	FString Declaration;
	FString UnrealPath;
	bool bStaticInUnreal = false;
	bool bStaticInScript = false;
	bool bGlobalScope = false;
	bool bNotAngelscriptProperty = false;
	int32 WorldContextArgument = -1;
	FString ClassName;
	FString ScriptName;

	// * Temporary state
	class UFunction* ResolvedFunction = nullptr;

	inline friend FArchive& operator<<(FArchive& Archive, FAngelscriptMethodBind& Data)
	{
		Archive << Data.Declaration;
		Archive << Data.UnrealPath;
		Archive << Data.bStaticInUnreal;
		Archive << Data.bStaticInScript;
		Archive << Data.bGlobalScope;
		Archive << Data.bNotAngelscriptProperty;
		Archive << Data.WorldContextArgument;
		Archive << Data.ClassName;
		Archive << Data.ScriptName;
		return Archive;
	}
};

struct FAngelscriptClassBind
{
	FString TypeName;
	FString UnrealPath;
	TArray<FAngelscriptMethodBind> Methods;
	TArray<FAngelscriptPropertyBind> Properties;

	// * Temporary state
	class UClass* ResolvedClass = nullptr;

	inline friend FArchive& operator<<(FArchive& Archive, FAngelscriptClassBind& Data)
	{
		Archive << Data.TypeName;
		Archive << Data.UnrealPath;
		Archive << Data.Methods;
		Archive << Data.Properties;
		return Archive;
	}
};

struct FAngelscriptClassHeader
{
	FString UnrealPath;
	FString Header;

	inline friend FArchive& operator<<(FArchive& Archive, FAngelscriptClassHeader& Data)
	{
		Archive << Data.UnrealPath;
		Archive << Data.Header;
		return Archive;
	}
};

class FAngelscriptBindDatabase
{
public:

	FORCEINLINE static FAngelscriptBindDatabase& Get()
	{
		return Instance;
	}
	
	void Save(const FString& Filename);
	void Load(const FString& Filename, bool bGeneratingPrecompiledData);
	void Clear();

	TArray<FAngelscriptStructBind> Structs;
	TArray<FAngelscriptClassBind> Classes;
	TArray<UEnum*> BoundEnums;
	TArray<UDelegateFunction*> BoundDelegateFunctions;

	TMap<UObject*, FString> HeaderLinks;

	static FString GetSourceHeader(UField* Field);

private:
	void Serialize(FArchive& Archive);

	static FAngelscriptBindDatabase Instance;
};