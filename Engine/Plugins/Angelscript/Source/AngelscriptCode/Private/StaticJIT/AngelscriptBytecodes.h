#pragma once
#include "CoreMinimal.h"
#include "AngelscriptStaticJIT.h"

#if AS_CAN_GENERATE_JIT

enum EBytecodeUsageFlag
{
	BU_l_fp_write = 0x1,
	BU_l_valueRegister = 0x2,
	BU_l_objectRegister = 0x4,
};

struct FAngelscriptBytecode
{
	static TMap<asEBCInstr, FAngelscriptBytecode*>& GetBytecodeMap();
	static FAngelscriptBytecode& GetBytecode(asEBCInstr Instr);

	static FString GetInstrDebugString(asDWORD* BC);

	virtual ~FAngelscriptBytecode() {}

	virtual int32 AdditionalHash(FStaticJITContext& Context) const { return 0; }
	virtual void PrePass(FStaticJITContext& Context) const {}
	virtual bool Implement(FStaticJITContext& Context) const { return false; }

	virtual void WriteDebugComment(FStaticJITContext& Context) const {}
	virtual int32 GetUsageFlags(FStaticJITContext& Context) const { return GetUsageFlags(); };

protected:
	virtual int32 GetUsageFlags() const { return 0; };
};

template<typename T, asEBCInstr Instr>
struct FAngelscriptBytecodeImpl : FAngelscriptBytecode
{
	static bool Register()
	{
		T* Instance = new T();
		FAngelscriptBytecode::GetBytecodeMap().Add(Instr, Instance);
		return true;
	};
	static bool bRegistered;

	virtual void WriteDebugComment(FStaticJITContext& Context) const override
	{
		FString DebugStr = GetInstrDebugString(Context.BC);
		if(DebugStr.Len() != 0)
			Context.Line("// {0}", DebugStr);
	}

	virtual ~FAngelscriptBytecodeImpl()
	{
		bRegistered = false;
	}
};

template<typename T, asEBCInstr Instr>
bool FAngelscriptBytecodeImpl<T, Instr>::bRegistered = FAngelscriptBytecodeImpl<T, Instr>::Register();

#define IMPL_BYTECODE(Instr) struct FAngelscriptBytecode_ ## Instr : public FAngelscriptBytecodeImpl<FAngelscriptBytecode_ ## Instr, Instr>

#endif