#include "Components/SkeletalMeshComponent.h"

#include "AngelscriptBinds.h"

FAngelscriptBinds::FBind Bind_USkeletalMeshComponent(FAngelscriptBinds::EOrder::Late, []
{
	FAngelscriptBinds USkeletalMeshComponent_ = FAngelscriptBinds::ExistingClass("USkeletalMeshComponent");
	USkeletalMeshComponent_.Method("const TArray<UAnimInstance>& GetLinkedAnimInstances() const", METHODPR_TRIVIAL(const TArray<UAnimInstance*>&, USkeletalMeshComponent, GetLinkedAnimInstances, () const));
});