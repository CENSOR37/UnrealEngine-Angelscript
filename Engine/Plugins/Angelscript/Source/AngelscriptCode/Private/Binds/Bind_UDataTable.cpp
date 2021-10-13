#include "Engine/DataTable.h"

#include "AngelscriptType.h"
#include "AngelscriptBinds.h"

static const UScriptStruct* GetStructType(const UDataTable* DataTable, int TypeId)
{
	const FAngelscriptTypeUsage Usage = FAngelscriptTypeUsage::FromTypeId(TypeId);
	const UStruct* StructDef = Usage.GetUnrealStruct();
	const UScriptStruct* StructType = DataTable->GetRowStruct();

	if (StructDef != nullptr && StructDef == StructType)
	{
		return StructType;
	}

	return nullptr;
}

static bool CopyStruct(const UDataTable* DataTable, FName RowName, void* Ptr, int TypeId)
{
	if (void* RowPtr = DataTable->FindRowUnchecked(RowName))
	{
		if (const UScriptStruct* StructType = GetStructType(DataTable, TypeId))
		{
			StructType->CopyScriptStruct(Ptr, RowPtr);
			return true;
		}
	}

	return false;
}

FAngelscriptBinds::FBind Bind_UDataTable(FAngelscriptBinds::EOrder::Late, []
{
	auto UDataTable_ = FAngelscriptBinds::ExistingClass("UDataTable");

	UDataTable_.Method("void EmptyTable()", METHOD_TRIVIAL(UDataTable, EmptyTable));
	UDataTable_.Method("TArray<FName> GetRowNames() const", METHOD_TRIVIAL(UDataTable, GetRowNames));
	UDataTable_.Method("void RemoveRow(FName RowName)", METHODPR_TRIVIAL(void, UDataTable, RemoveRow, (FName)));
	UDataTable_.Method("void AddRow(FName RowName, const ?&in InRow)", [](UDataTable* DataTable, FName RowName, void* InRowPtr, int InRowTypeId)
	{
		if (GetStructType(DataTable, InRowTypeId) != nullptr)
		{
			DataTable->AddRow(RowName, *reinterpret_cast<FTableRowBase*>(InRowPtr));
		}
	});
	UDataTable_.Method("bool FindRow(FName RowName, ?&out OutRow)", [](UDataTable* DataTable, FName RowName, void* OutRowPtr, int OutRowTypeId)
	{
		return CopyStruct(DataTable, RowName, OutRowPtr, OutRowTypeId);
	});

	auto FDataTableRowHandle_ = FAngelscriptBinds::ExistingClass("FDataTableRowHandle");

	FDataTableRowHandle_.Method("bool IsNull() const", METHOD_TRIVIAL(FDataTableRowHandle, IsNull));
	FDataTableRowHandle_.Method("bool opEquals(const FDataTableRowHandle& Other) const", METHODPR_TRIVIAL(bool, FDataTableRowHandle, operator==, (const FDataTableRowHandle&) const));
	FDataTableRowHandle_.Method("FString ToDebugString(bool bUseFullPath = false) const", METHODPR_TRIVIAL(FString, FDataTableRowHandle, ToDebugString, (bool) const));
	FDataTableRowHandle_.Method("bool GetRow(?&out OutRow) const", [](const FDataTableRowHandle* RowHandle, void* OutRowPtr, int OutRowTypeId)
	{
		if (RowHandle->DataTable != nullptr && RowHandle->RowName != NAME_None)
		{
			return CopyStruct(RowHandle->DataTable, RowHandle->RowName, OutRowPtr, OutRowTypeId);
		}

		return false;
	});

	auto FDataTableCategoryHandle_ = FAngelscriptBinds::ExistingClass("FDataTableCategoryHandle");

	FDataTableCategoryHandle_.Method("bool IsNull() const", METHOD_TRIVIAL(FDataTableCategoryHandle, IsNull));
	FDataTableCategoryHandle_.Method("bool opEquals(const FDataTableCategoryHandle& Other) const", METHODPR_TRIVIAL(bool, FDataTableCategoryHandle, operator==, (const FDataTableCategoryHandle&) const));
	FDataTableCategoryHandle_.Method("TArray<FName> GetRowNames() const", [](const FDataTableCategoryHandle* CategoryHandle)
	{
		TArray<FName> OutRows;

		if (CategoryHandle->DataTable != nullptr && CategoryHandle->ColumnName != NAME_None && CategoryHandle->RowContents != NAME_None)
		{
			if (FProperty* Property = CategoryHandle->DataTable->FindTableProperty(CategoryHandle->ColumnName))
			{
				uint8* RowContentsAsBinary = (uint8*)FMemory_Alloca(Property->GetSize());
				Property->InitializeValue(RowContentsAsBinary);

				if (Property->ImportText(*CategoryHandle->RowContents.ToString(), RowContentsAsBinary, PPF_None, nullptr))
				{
					for (auto RowIt = CategoryHandle->DataTable->GetRowMap().CreateConstIterator(); RowIt; ++RowIt)
					{
						uint8* RowData = RowIt.Value();
						if (Property->Identical(Property->ContainerPtrToValuePtr<void>(RowData, 0), RowContentsAsBinary, PPF_None))
						{
							OutRows.Add(RowIt.Key());
						}
					}
				}

				Property->DestroyValue(RowContentsAsBinary);
			}
		}

		return OutRows;
	});
	FDataTableCategoryHandle_.Method("bool GetRow(FName RowName, ?&out OutRow) const", [](const FDataTableCategoryHandle* CategoryHandle, FName RowName, void* OutRowPtr, int OutRowTypeId)
	{
		if (CategoryHandle->DataTable != nullptr && CategoryHandle->ColumnName != NAME_None && CategoryHandle->RowContents != NAME_None)
		{
			return CopyStruct(CategoryHandle->DataTable, RowName, OutRowPtr, OutRowTypeId);
		}

		return false;
	});
});
