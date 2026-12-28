# First-Person Tool Visuals

## Components and properties

AWorkshopPlayerCharacter creates a FirstPersonArms skeletal-mesh component attached to FirstPersonCamera. It is configured for the owning player only, with collision and shadow casting disabled. Assign a compatible skeletal mesh through FirstPersonArmsAsset in a Blueprint child.

HeldToolMesh is a static-mesh component attached to the camera. Three editable mesh properties map to the repair-tool enum: InspectionLightMesh, SocketWrenchMesh, and MultimeterMesh. The HUD selection buttons call RefreshHeldToolVisual() after updating the economy component. If a selected tool mesh is unset, the held-tool component remains hidden.

## Editor setup

1. Create a Blueprint child of AWorkshopPlayerCharacter.
2. Assign a first-person arms skeletal mesh to FirstPersonArmsAsset.
3. Assign suitable static meshes to the three tool properties.
4. Preview the camera-relative arms and tool meshes. Adjust their relative transforms for the assets' pivots and proportions.
5. If the character's full-body mesh is visible in the first-person view, keep bHideBodyMeshInFirstPerson enabled. Disable it if your character setup needs the body mesh visible.

The tool mesh is still attached to the camera, not to an animated hand socket. A hand-socket attachment and per-tool poses are a later refinement.

## Animation setup

Assign a montage compatible with the arms skeleton to FirstPersonRepairMontage. Successful in-world workbench and repairable-item interactions call PlayRepairAnimation(), which plays this montage on the arms animation instance. If no arms montage is available, the code falls back to the optional RepairMontage on the character mesh.

The HUD's direct repair button currently advances gameplay state without invoking the animation hook. Use the in-world repair target/workbench interaction to exercise the hook.

## Limitations

This is a configurable integration point, not a finished animation system. No arms mesh, hand poses, animation sequences, montages, or tool assets are included. Tool positions may require per-asset adjustment, and the camera-attached tool can appear to float until it is attached to a proper hand socket. Validate all imported asset licenses before shipping.
