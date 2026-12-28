# NVIDIA SimReady Asset Pipeline

Dataset: https://huggingface.co/datasets/nvidia/simready-assets

## Do not download everything
The dataset is large (approximately 506 GB as listed in the dataset description). Begin with a small, relevant subset only after checking available disk space and the current dataset files.

## Selection criteria
Prioritize assets that support the first workshop:
- Workbenches and tables.
- Hand tools and tool storage.
- Shelves and storage containers.
- Workshop lighting.
- Small industrial equipment.
- Doors and simple environmental props.

## Import workflow
1. Identify the exact asset and its source metadata.
2. Review license and attribution details for that asset and dataset version.
3. Download only the selected file(s).
4. Inspect the USD scene in a compatible USD viewer/tool.
5. Check scale, orientation, mesh complexity, materials, and texture references.
6. Import/convert into Unreal Engine using a supported USD workflow.
7. Create or verify collision meshes and interaction bounds.
8. Test materials and performance in the target level.
9. Record asset name, source URL, license, author/credit, modifications, and import date in an attribution register.

## License and provenance gate
The dataset page indicates CC BY 4.0, but this is not a substitute for checking asset-level notices, third-party components, and current terms. Preserve required attribution and indicate modifications where applicable. Do not redistribute raw assets as a standalone asset pack unless the relevant rights explicitly permit it.

## Optimization checklist
- Prefer appropriate LODs or create them where needed.
- Use simple collision for gameplay.
- Avoid unnecessarily large textures.
- Reuse materials where appropriate.
- Test draw calls and frame time in the actual level.
- Keep source USD files separate from optimized in-engine assets.

## Attribution register template
| Asset | Source | License | Creator/credit | Changes | Import date |
|---|---|---|---|---|---|
| TBD | TBD | TBD | TBD | TBD | TBD |
