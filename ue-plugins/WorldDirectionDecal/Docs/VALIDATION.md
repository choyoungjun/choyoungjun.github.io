# Validation

Completed in source-only authoring environment:
- Plugin descriptor JSON and both module Build.cs paths checked.
- All 14 declared Blueprint callable/pure component functions have definitions.
- All 6 runtime MID parameter names match the editor generator.
- Default material package path agrees between Runtime and Editor.
- Dedicated-server visual creation and ticking guards inspected.
- CPU numeric reference samples of the procedural mask checked (highlight direction, dim opposite ring, tip, transparency and opacity). This is not a shader compile.
- ZIP archive integrity and required source paths checked during delivery.

Not executed: UnrealBuildTool, UnrealHeaderTool, UE material compiler, Automation test runner or play-in-editor. The engine is not installed in the authoring workspace. Run the README test checklist in the target UE5.7 project.

The included UE Automation test checks local axes, cardinal directions, slope tangent, angular offset and degenerate direction. Actual decal UV-axis mapping, renderer support, projection depth, and appearance require PIE verification and possible Rotation Offset adjustment.
