/**
 * Core math functions live inside the `Math::` namespace.
 * 
 * This lists just a few examples of commonly used math functions.
 */
void ExecuteExampleMath()
{
	float AbsoluteValue = Math::Abs(-1.f);
	ensure(AbsoluteValue == 1.f);

	float MinimumValue = Math::Min(0.1f, 1.f);
	ensure(MinimumValue == 0.1f);

	float MaximumValue = Math::Min(0.1f, 1.f);
	ensure(MaximumValue == 1.f);

	float ClampedValue = Math::Clamp(X = 2.f, Min = 0.f, Max = 0.5f);
	ensure(ClampedValue == 0.5f);

	// Create a sine wave based on the current game time
	float WaveValue = Math::Sin(System::GameTimeInSeconds * 2.f);

	// Generates a random float between two values
	float RandomValue = Math::RandRange(0.f, 10.f);
}