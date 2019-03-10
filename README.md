## Angelscript

## Getting Started
You can download a precompiled editor binary with angelscript from the Releases on github.
Alternatively, build the unreal editor using visual studio as usual.

Start UE4Editor.exe in the Engine/Binaries/Win64 folder and create a new project or open an existing one.
Add any angelscript '.as' files to your ProjectName/Script folder. They will be loaded automatically
by the editor as they are added.

Check the Script-Examples folder for examples of angelscript files.

Note that you will need to build from source yourself if you want to use any additional plugins.
This fork will not be compatible with any binary plugin distributions.

## Angelscript Features
### Overriding Functions
#### BlueprintNativeEvent / BlueprintImplementableEvent
Any UFUNCTION() declared as a blueprint event in C++ can be overridden by an angelscript subclass.

To do so, the function in angelscript must be declared as `UFUNCTION(BlueprintOverride)`, to indicate
that it wants to override a blueprint event.

The 'Receive', 'Received_', 'BP_' and 'K2_' prefixes are automatically stripped from event names as they are bound.
(For example, the C++ BlueprintImplementableEvent AActor::ReceiveBeginPlay should be overridden as just 'BeginPlay' in angelscript) 

#### Overriding Script Functions in Blueprint
Functions in angelscript can be declared as `UFUNCTION(BlueprintEvent)` to allow blueprint subclasses
of the angelscript class to override the function. This functions similarly to a BlueprintNativeEvent
in C++. You must always provide a base implementation in angelscript.

Example:

```
class AEventActor : AActor
{
	// Overrides the AActor::ReceiveTick() event declared BlueprintImplementableEvent in C++
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		// Call a function that might be overridden by a blueprint
		EnterBlueprint();
	}

	// Can be overridden by a blueprint that inherits from AEventActor
	UFUNCTION(BlueprintEvent)
	void EnterBlueprint()
	{
		Print("Blueprint did not override EnterBlueprint!");
	}
}
```

### Property Accessors
In angelscript, when accessing an 'Object.Property', it will automatically be rewritten
as a call to 'Object.GetProperty()' if appropriate.

Simalarly, attempting to set a property can automatically call the 'SetProperty()' function
(provided it only takes a single argument).

This works both for functions exposed to angelscript from C++ as well as functions declared
in angelscript classes.

Example:

```
class APropertyAccessorActor : AActor
{
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// The following two are equivalent, and both call the C++ function SetActorLocation()
		ActorLocation = FVector(0.f, 100.f, 0.f);
		SetActorLocation(FVector(0.f, 100.f, 0.f));

		// Will automatically call the GetActorValue() accessor declared below
		Print(" Actor "+Name+" = "+ActorValue);
	}

	FString GetActorValue()
	{
		// Automatically calls the C++ GetActorLocation() accessor
		return ActorLocation.ToString();
	}
}
```

### FName Literals
A lot of unreal systems use `FName` to efficiently pass around arbitrary
names without having to copy and compare strings a lot. The name struct itself
is just an index into a name table, and creating an `FName` from a string does
a table lookup or inserts a new entry into the table.

A common pattern in C++ is to declare a global/static property for an `FName`
constant to use, so that the name table lookup only happens once at startup.

In angelscript, this pattern is simplified by using name literals.
Any string that is declared as `n"NameLiteral"` marks a name literal, and
will automatically be initialized at angelscript compile time, removing
the nametable lookup from runtime.

Name literals have many uses. An example of using a name literal to bind
a delegate to a UFUNCTION() in angelscript:

Example:

```
delegate void FExampleDelegate();

class ANameLiteralActor : AActor
{
	void UseNameLiteral()
	{
		FExampleDelegate Delegate;
		Delegate.BindUFunction(this, n"FunctionBoundToDelegate");
		Delegate.ExecuteIfBound();

		// Due to the name literal, no string manipulation happens
		// in calls to UseNameLiteral() during runtime.
	}

	UFUNCTION()
	void FunctionBoundToDelegate()
	{
		Print("Delegate executed");
	}
}
```

### Unreal Network
Unreal networking features are supported to a similar extent as they are in blueprint.

UFUNCTION()s can be marked as `NetMulticast`, `Client`, `Server` and/or `BlueprintAuthorityOnly`
in their specifiers, functioning much the same as they do in C++. The function body will
automatically be used as an RPC, whether calling it from angelscript or blueprint.

Unlike C++, angelscript RPC functions default to being reliable. If you want an unreliable
RPC message, put the `Unreliable` specifier in the UFUNCTION() declaration.

UPROPERTY()s can be marked as `Replicated`. Optionally, you can set a condition for 
their replication as well, similar to the dropdown for blueprint properties. This can be
done with the `ReplicationCondition` specifier.

Similar to C++ and Blueprint networking, in order for RPCs and replicated properties to
work, the actor and component need to be set to replicate. In angelscript this can
be done using `default` statements.

Example:

```
class AReplicatedActor : AActor
{
	// Set the actor's replicates property to default to true,
	// so its declared replicated properties work.
	default bReplicates = true;

	// Will always be replicated when it changes
	UPROPERTY(Replicated)
	bool bReplicatedBool = true;

	// Only replicates to the owner
	UPROPERTY(Replicated, ReplicationCondition = OwnerOnly)
	int ReplicatedInt = 0;
}
```

Available conditions for `ReplicationCondition` match the ELifetimeCondition enum in C++, and are as follows:
* None
* InitialOnly
* OwnerOnly
* SkipOwner
* SimulatedOnly
* AutonomousOnly
* SimulatedOrPhysics
* InitialOrOwner
* Custom
* ReplayOrOwner
* ReplayOnly
* SimulatedOnlyNoReplay
* SimulatedOrPhysicsNoReplay
* SkipReplay


## C++ Usage and Bindings
### UFUNCTIONs and UPROPERTYs
Any UFUNCTION() that is declared BlueprintCallable/BlueprintPure is automatically bound to
be callable in angelscript. UFUNCTION()s can be declared with the new specifier 'ScriptCallable'
to allow them to be called from angelscript without being exposed to blueprint.

Any UPROPERTY() that is declared BlueprintReadOnly/BlueprintReadWrite or has a
any Edit flag such as EditDefaults/EditAnywhere, is automatically exposed to
angelscript. UPROPERTY()s in C++ can be declared with the new specifiers
'ScriptReadOnly' and 'ScriptReadWrite' to allow them to be accessed from
angelscript without being exposed to blueprint.

The K2_ and BP_ prefixes are automatically stripped from function names when they are bound.

### Static Namespace Simplification
Static UFUNCTION()s are exposed and callable as well. The name of the namespace is simplified
for nicer looking script code using a few simple rules.

For example, the function 'UKismetSystemLibrary::GetGameName()' is simplified to just 'System::GetGameName()' in script.

If the name of the class matches any of these patterns, it will be simplified:
* U...Statics
* U...Library
* U...FunctionLibrary
* UKismet...Library
* UKismet...FunctionLibrary
* UBlueprint...Library
* UBlueprint...FunctionLibrary

## Misc Notes
### Loading Order
The angelscript plugin will load after your game's module by default. This allows classes declared
in your C++ game module to be detected and usable in script.

If you need to use or access angelscript from your game module for whatever reason (by adding the 'AngelscriptCode'
module to your PulicDependencyModuleNames for example), make sure to call FAngelscriptCodeModule::InitializeAngelscript()
from your game module's StartupModule() manually, so the loading happens in the correct place.

### Garbage Collection
Everything in angelscript is fully integrated with the unreal garbage collector.

References to UObjects are automatically added to the GC, even if you do not mark them as UPROPERTY() in script, unlike in C++.

### Overview of Differences for C++ UE4 Developers
* Variables of UObject types are automatically references. Pointers do not exist, all methods/properties are accessed using dot syntax.
* UPROPERTY() variables are EditAnywhere and BlueprintReadWrite by default. This can be overridden by specifying NotBlueprintCallable or NotEditable.
* Use the 'default' keyword (see Example_MovingObject.as) to override property default values in subobjects. Do not use constructors as they interfere with hot reloading.
* Properties, even UObject or AActor references, will be correctly garbage collected even without adding them as UPROPERTY().

### Known Issues
* Changing a 'DefaultComponent' to a different class without changing the name of the variable can cause it to become uneditable in derived blueprints.
  Change the name of the component property when changing the class to work around this.
* Super::Function() calls only work for parent functions in angelscript. It is not possible to call the C++ super function when overriding a BlueprintNativeEvent.
* Unreal Interfaces (IInterface/UInterface) are not supported for use in angelscript at this time.