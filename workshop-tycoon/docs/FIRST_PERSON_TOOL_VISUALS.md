# First-Person Tool Visuals

## Components and properties

AWorkshopPlayerCharacter creates a HeldToolMesh static-mesh component attached to FirstPersonCamera. It is collision-free and starts hidden. Three editable mesh properties map to the repair-tool enum: inspection light, socket wrench, and multimeter.

The HUD selection buttons call RefreshHeldToolVisual() after updating the economy component. If a mesh property is unset, the held-tool component remains hidden rather than showing an unrelated placeholder.

## Editor setup

1. Create a Blueprint child of AWorkshopPlayerCharacter.
2. Assign a suitable static mesh to each tool property in the Defaults panel.
3. Preview the camera-relative mesh and adjust the component's relative transform for a convincing first-person view.
4. Ensure the mesh pivot/orientation is suitable for the camera attachment. The prototype does not yet include a first-person hand/arms skeletal mesh.

## Animation setup

Assign a compatible UAnimMontage to RepairMontage on the character. Successful workbench and repairable-item interactions call PlayRepairAnimation(). The montage must be compatible with the character mesh's skeleton and animation setup. No animation assets are included in this repository.

The HUD's direct repair button currently advances gameplay state without invoking the animation hook. Use the in-world repair target/workbench interaction to exercise the hook.

## Limitations

This is a configurable integration point, not a finished animation system. No asset licensing has been validated for any imported tool mesh. Tool positions may require per-asset adjustment, and the camera-attached mesh can appear to float without a proper arms rig and hand poses.
