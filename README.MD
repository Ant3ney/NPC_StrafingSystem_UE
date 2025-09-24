# NPC Strafing System (UE5)

A tiny UE5 plugin that adds a **Blueprint-spawnable `UActorComponent`** to make an NPC strafe left/right with a single call.

---

## Install
1. Copy the plugin into your project’s `Plugins/` folder.
2. Enable **NPCStrafingSystem** in **Edit → Plugins**.
3. Add **`UNPCStrafingComponent`** to your AI-driven pawn/character.

> Requires an AIController and valid nav data.
> Must place component in AI Controller class as actor component
> AI controller must be assigned to Character class
> Navmesh Runtime Generation must be set to Dynamic
Project Settings --> Navigation Mesh (Found in left hand column) --> Runtime Generation

---

## Public Methods

### `void StrafeNow(UStrafingComponentSettings* InStrafingComponentSettings = nullptr)`
Start strafing behavior.  
- **InStrafingComponentSettings** (optional): Pass a settings object to customize behavior; `nullptr` uses defaults.

### `void ExitStrafe()`
Stops/cleans up current strafing behavior.

---

## Settings Object (passed to `StrafeNow`)
`UCLASS(BlueprintType, Blueprintable) class UStrafingComponentSettings : public UObject`

All properties are `EditAnywhere, BlueprintReadWrite, meta=(ExposeOnSpawn=true)` so you can set them inline when constructing the object in Blueprints.

- `float HorizontalStrafeLength = 600` — Horizontal offset for each strafe leg.
- `float VerticalQueryForStrafePointLength = 500` — Vertical query extent when validating points.
- `float AcceptanceRadius = 75` — Move-to acceptance radius for each leg.

---

## Minimal Blueprint Usage

1. On your AIController, add **UNPCStrafingComponent**.
2. (Optional) Create settings on the fly:
   - **Construct Object from Class** → `UStrafingComponentSettings`
   - Set `HorizontalStrafeLength`, `VerticalQueryForStrafePointLength`, `AcceptanceRadius`
3. Call **`StrafeNow`** (pass the settings object or leave empty for defaults).
4. To stop, call **`ExitStrafe`**.

---

## Minimal C++ Usage

```cpp
#include "NPCStrafingComponent.h"

void AMyAIController::BeginPlay()
{
    Super::BeginPlay();

    if (UNPCStrafingComponent* SC = FindComponentByClass<UNPCStrafingComponent>())
    {
        // Optional custom settings
        UStrafingComponentSettings* Settings = NewObject<UStrafingComponentSettings>(this);
        Settings->HorizontalStrafeLength = 600.f;
        Settings->VerticalQueryForStrafePointLength = 500.f;
        Settings->AcceptanceRadius = 75.f;

        SC->StrafeNow(Settings);      // start strafing
        // ...
        // SC->ExitStrafe();           // stop when needed
    }
}

## Delegates (BlueprintAssignable Events)

The component exposes several delegates you can bind to in Blueprints or C++.
These let your AI Controller or other systems respond to the strafing lifecycle.

- **OnStrafeStarted**  
  Fires when strafing begins.

- **OnStrafeFinished**  
  Fires when strafing ends (either completed or aborted).

- **OnStrafedToPoint**  
  Fires when the NPC successfully reaches an intermediate strafe point.

- **OnStrafePathUpdatedAll**  
  Fires whenever the strafing path is updated, regardless of validity.

- **OnStrafePathUpdatedSuccessful**  
  Fires only when a path update results in the strafe being considered invalid.

