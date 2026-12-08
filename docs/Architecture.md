# Kirin architecture

`KirinEngine` is the only engine library consumed by Editor and Sandbox. Each engine
module is compiled as an OBJECT library and its objects are collected into the final static
library. No engine module includes application code.

The dependency flow is acyclic:

```text
Applications -> KirinEngine
Runtime -> Core, Platform, Renderer, Scene, UI
Platform -> Core, Events, Input, Math, SDL3 (private implementation only)
Core -> Events, Input
Events -> Input
Input -> Math
Scene -> ECS, Math, Renderer, nlohmann/json (private implementation only)
Renderer -> Math, Platform, SDL3 (private implementation only)
UI -> Events, Math, Renderer
ECS -> EnTT
Asset/Audio/Utils -> standard library only
```

SDL types are confined to the Platform and Renderer implementations. `Window`, input state, keys, and events are
engine-owned abstractions. Renderer interfaces are backend-neutral and deliberately have no SDL
dependency. Runtime services are explicitly owned; there are no singleton service locators.

`Renderer` is the high-level submission API. Calls such as `SubmitLine()` record commands without
drawing immediately; `EndFrame()` flushes each typed command batch to `RenderBackend`. The SDL3
backend submits batched geometry for sprites, thick lines, and UI. This command boundary can
later support a backend implemented with SDL GPU without changing scene systems. `RenderBackend` owns
texture creation, frame submission, and low-level drawing.

Scenes represent cameras as entities with `Transform2DComponent` and `Camera2DComponent`. The
primary camera's hierarchy-aware world position and rotation are combined with its zoom into a
plain `Camera2D` value before `BeginFrame()`. Renderer therefore remains independent from EnTT while camera state can be serialized, parented, and animated like other scene data. Scene
geometry uses world coordinates rather than absolute window pixels.
The default backend uses SDL3's 2D renderer. It acquires the SDL window through an internal
Platform function, owns the SDL renderer, and handles the camera transform, texture uploads,
and clipping. The application window is created without graphics API flags, and a future SDL GPU
backend can acquire the same window through that function.

Each module uses a deliberately flat layout: headers and implementation files live together under
`modules/<Module>`. Includes retain the module name (for example, `Runtime/Application.hpp`) to avoid
ambiguous filenames without adding separate `include`, `src`, or repeated namespace directories.

The executables receive their shared entry point from `modules/Runtime/EntryPoint.cpp`. Each
application supplies only its own `CreateApplication()` factory, keeping process startup and
exception handling in the engine without introducing a dependency on a concrete application.

`Runtime::Application` owns the window, renderer, and a cache of scenes. Startup loads every
`.kscene` listed in the application specification once, then starts only the named initial scene.
`ChangeScene()` queues a cached scene switch after the current frame, so an updating scene is never
stopped from inside its own update. Cached scenes retain their entity and component state when they
are inactive. Persistent state such as save data and settings still belongs outside scenes.

`Scene` owns an EnTT registry. Each scene entity receives name, local 2D transform, and
relationship components. Hierarchy is represented with parent, first/last child, and sibling
links; only `Scene` mutates those links so reparenting, cycle prevention, and recursive destruction
remain consistent. Components contain data while systems provide behavior.

Scene assets use the versioned `.kscene` JSON format. Entity UUIDs provide stable identity across
loads, and parent references are resolved in a second pass so file order does not affect the
hierarchy. `SceneLoader` handles only explicitly supported components; the JSON library remains a
private implementation detail and does not appear in public engine headers.

UI is a retained widget tree owned by a `UISurface`, not part of the gameplay ECS. Parents have
unique ownership of their children and widgets retain layout, interaction, and dirty state across
frames. Layout uses a constraints-down, desired-size-up measure pass followed by an arrange pass.
The surface performs hit testing and routes pointer or keyboard events through capture, target,
and bubble phases while owning focus, hover, and pointer capture state.

Widgets emit backend-independent UI draw commands. `UISurface` caches its draw list until layout
or paint is invalidated, then submits screen-space rectangles to the normal
Renderer command queue. Rectangle commands carry logical viewport and clip information so the
backend can convert clips to framebuffer pixels on high-DPI displays. Tree order defines paint
order; batching only combines adjacent commands without changing visual ordering.
