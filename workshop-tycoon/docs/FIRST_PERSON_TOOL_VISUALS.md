# First-Person Tool Visuals

## Arms and tool components

AWorkshopPlayerCharacter creates a FirstPersonArms skeletal-mesh component attached to FirstPersonCamera. It is configured for the owning player only, with collision and shadow casting disabled. Assign a compatible skeletal mesh through FirstPersonArmsAsset in a Blueprint child.

HeldToolMesh is a static-mesh component that is reattached whenever the selected repair tool changes. For each tool, configure a hand socket/bone name and a local offset/rotation:

- InspectionLightHandSocket, InspectionLightHandOffset, InspectionLightHandRotation
- SocketWrenchHandSocket, SocketWrenchHandOffset, SocketWrenchHandRotation
- MultimeterHandSocket, MultimeterHandOffset, MultimeterHandRotation

The default socket name is hand_r, a common right-hand bone name in Unreal character rigs. Your imported arms skeleton may use a different name. The code checks whether the selected socket exists; if it does, the tool attaches to the arms component at that socket. If the socket is missing or the arms mesh is not assigned, the tool falls back to its camera-relative prototype position. A warning is logged for a missing named socket.

## Editor setup

1. Create a Blueprint child of AWorkshopPlayerCharacter.
2. Assign a first-person arms skeletal mesh to FirstPersonArmsAsset.
3. In the skeletal mesh or skeleton editor, verify the intended right-hand socket/bone name. Create a socket if your rig needs a custom attachment point.
4. Assign suitable static meshes to InspectionLightMesh, SocketWrenchMesh, and MultimeterMesh.
5. Set each tool's socket name and adjust its local offset and rotation until the grip looks correct.
6. Test all three selections in Play In Editor. Check the tool position during the animation, not only in the idle pose.

The tool is now attached to the animated hand socket when available, rather than always floating at a fixed camera offset. A camera fallback remains for missing assets/sockets.

## Animation setup

Assign a montage compatible with the arms skeleton to FirstPersonRepairMontage. Optional per-tool montages can override it: InspectionLightRepairMontage, SocketWrenchRepairMontage, and MultimeterRepairMontage. Successful in-world workbench and repairable-item interactions call PlayRepairAnimation(), which chooses the montage matching the currently selected tool and plays it on the arms animation instance. If no arms montage is available, the code falls back to the optional RepairMontage on the character mesh.

The HUD's direct repair button currently advances gameplay state without invoking the animation hook. Use the in-world repair target/workbench interaction to exercise the hook.

## Limitations

This is a configurable integration point, not a finished animation system. No arms mesh, hand poses, animation sequences, montages, or tool assets are included. Socket offsets must be tuned for the selected rig and mesh pivots. The montage must be compatible with the assigned arms skeleton. Validate all imported asset licenses before shipping.
