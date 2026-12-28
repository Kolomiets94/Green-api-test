from pathlib import Path
import json

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Source" / "WorkshopTycoon"

def read(relative: str) -> str:
    path = SOURCE / relative
    if not path.is_file():
        raise SystemExit(f"Missing source file: {path}")
    return path.read_text(encoding="utf-8")

economy = read("Private/WorkshopEconomyComponent.cpp")
repair_item = read("Private/WorkshopRepairableItem.cpp")
interaction = read("Private/WorkshopInteractionComponent.cpp")
save_header = read("Public/WorkshopSaveGame.h")

checks = {
    "each removed fastener is persisted": "RemovedFastenerMask |= Bit;" in economy and "SaveProgress();" in economy[economy.index("bool UWorkshopEconomyComponent::MarkFastenerRemoved"):economy.index("bool UWorkshopEconomyComponent::SelectRepairTool")],
    "failed fastener saves roll back in-memory progress": "if (!SaveProgress())" in economy[economy.index("bool UWorkshopEconomyComponent::MarkFastenerRemoved"):economy.index("bool UWorkshopEconomyComponent::SelectRepairTool")] and "RemovedFastenerMask = PreviousMask;" in economy,
    "job acceptance rolls back if saving fails": "if (!SaveProgress())" in economy[economy.index("bool UWorkshopEconomyComponent::AcceptJob"):economy.index("bool UWorkshopEconomyComponent::MarkFastenerRemoved")] and "bHasActiveJob = bPreviousActiveJob;" in economy,
    "repair stage changes roll back if saving fails": "else if (!SaveProgress())" in economy[economy.index("bool UWorkshopEconomyComponent::PerformRepairStep"):economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob")] and "RepairStep = PreviousStep;" in economy,
    "job completion rolls back payout if saving fails": "Balance = PreviousBalance;" in economy[economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob"):economy.index("bool UWorkshopEconomyComponent::PurchaseUpgrade")] and "EarnedAmount = 0;" in economy[economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob"):economy.index("bool UWorkshopEconomyComponent::PurchaseUpgrade")],
    "upgrade purchases roll back if saving fails": "if (!SaveProgress())" in economy[economy.index("bool UWorkshopEconomyComponent::PurchaseUpgrade"):economy.index("int32 UWorkshopEconomyComponent::GetUpgradeLevel")] and "*Level = PreviousLevel;" in economy,
    "replacement is blocked until all four fasteners are removed": "RemovedFastenerMask != 0x0F" in economy,
    "repair stages require the selected tool": "SelectedRepairTool != GetRequiredRepairTool()" in economy,
    "jobs cannot complete before the final repair stage": "RepairStep < 3" in economy[economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob"):],
    "save data contains the removed-fastener mask": "RemovedFastenerMask" in save_header,
    "repair item records fastener removal": "Economy->MarkFastenerRemoved(FastenerIndex)" in repair_item,
    "repair item restores persisted fastener state": "GetRemovedFastenerMask()" in repair_item,
    "interaction forwards the hit component": "Repairable->InteractWithComponent(Owner, HitComponent);" in interaction,
}

failed = [name for name, passed in checks.items() if not passed]
for name, passed in checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed:
    raise SystemExit("Source contract checks failed: " + "; ".join(failed))

project = ROOT / "WorkshopTycoon.uproject"
descriptor = json.loads(project.read_text(encoding="utf-8"))
assert descriptor.get("EngineAssociation") == "5.4"
assert any(module.get("Name") == "WorkshopTycoon" for module in descriptor.get("Modules", []))
print(f"PASS: Unreal project descriptor ({len(checks)} source contracts)")
