from pathlib import Path
import ast
import json
import re
import subprocess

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
hud = read("Private/WorkshopHUDWidget.cpp")
upgrade_station = read("Private/WorkshopUpgradeStation.cpp")
job_board = read("Private/WorkshopJobBoard.cpp")
workbench_header = read("Public/WorkshopWorkbench.h")
job_board_header = read("Public/WorkshopJobBoard.h")
upgrade_station_header = read("Public/WorkshopUpgradeStation.h")
repair_item_header = read("Public/WorkshopRepairableItem.h")
save_header = read("Public/WorkshopSaveGame.h")
economy_header = read("Public/WorkshopEconomyComponent.h")

checks = {
    "save data records an explicit format version": "int32 SaveVersion = 0;" in save_header and "SaveObject->SaveVersion = CurrentSaveVersion;" in economy,
    "older builds preserve saves from newer versions": "SaveObject->SaveVersion < 0 || SaveObject->SaveVersion > CurrentSaveVersion" in economy and "bSaveLoadBlocked = true;" in economy and "if (!LoadProgress() && !bSaveLoadBlocked)" in economy and "if (bSaveLoadBlocked)" in economy and "CurrentSaveVersion = 1;" in economy_header,
    "unreadable existing saves block starter-progress overwrite": "if (!LoadedObject)" in economy and "bSaveLoadBlocked = true;" in economy and "Workshop save exists but could not be loaded" in economy and "unexpected save-game class" in economy and "Preserving the existing save without overwriting it" in economy,
    "save writes normalize progression ranges and active-job consistency": "if (bHasActiveJob && (ActiveJobItemId.IsNone() || ActiveJobTitle.IsEmpty() ||" in economy and "ActiveJobReward < 0 || CompletedRepairItemIds.Contains(ActiveJobItemId) ||" in economy and "RepairStep < 0 || RepairStep > 2 || RemovedFastenerMask < 0" in economy and "(RemovedFastenerMask & ~0x0F) != 0 || (RepairStep != 1 && RemovedFastenerMask != 0)))" in economy and "bPersistActiveJob = bHasActiveJob;" in economy and "Existing save data was not modified." in economy and "SaveObject->Balance = FMath::Max(0, Balance);" in economy and "SaveObject->ActiveJobReward = bPersistActiveJob ? FMath::Max(0, ActiveJobReward) : 0;" in economy and "SaveObject->RepairStep = bPersistActiveJob ? FMath::Clamp(RepairStep, 0, 2) : 0;" in economy and "SaveObject->RemovedFastenerMask = (bPersistActiveJob && SaveObject->RepairStep == 1) ? (RemovedFastenerMask & 0x0F) : 0;" in economy and "SaveObject->ToolQualityLevel = FMath::Clamp(ToolQualityLevel, 0, 3);" in economy and "SaveObject->WorkshopExpansionLevel = FMath::Clamp(WorkshopExpansionLevel, 0, 3);" in economy,
    "save writes remove empty and duplicate completed item IDs": "SaveObject->CompletedRepairItemIds.Reset();" in economy and "UniqueCompletedItemIds.Contains(CompletedItemId)" in economy and "UniqueCompletedItemIds.Add(CompletedItemId);" in economy and "SaveObject->CompletedRepairItemIds.Add(CompletedItemId);" in economy,
    "save loading rejects invalid fastener masks instead of masking negative values": "const int32 SavedFastenerMask = SaveObject->RemovedFastenerMask;" in economy and "SavedFastenerMask < 0 || (SavedFastenerMask & ~0x0F) != 0" in economy and "Discarding invalid saved fastener mask" in economy and "RemovedFastenerMask = SavedFastenerMask;" in economy,
    "save loading discards current-format orders with invalid repair stages": "SaveObject->SaveVersion > 0" in economy and "(SaveObject->RepairStep < 0 || SaveObject->RepairStep > 2)" in economy and "Discarding current-format workshop order with an invalid repair stage." in economy and "bHasActiveJob = false;" in economy[economy.index("Discarding current-format workshop order with an invalid repair stage."):economy.index("ActiveJobTitle = bHasActiveJob ? SaveObject->ActiveJobTitle")],
    "save loading discards current-format orders with negative rewards": "SaveObject->SaveVersion > 0 && SaveObject->ActiveJobReward < 0" in economy and "Discarding current-format workshop order with a negative reward." in economy and "bHasActiveJob = false;" in economy[economy.index("Discarding current-format workshop order with a negative reward."):economy.index("ActiveJobTitle = bHasActiveJob ? SaveObject->ActiveJobTitle")],
    "save validates active orders before allocating save objects": economy.index("if (bHasActiveJob && (ActiveJobItemId.IsNone()") < economy.index("CreateSaveGameObject(UWorkshopSaveGame::StaticClass())") and "active order is inconsistent. Existing save data was not modified." in economy,
    "save creation and disk-write failures are logged and returned": "failed to create the save-game object." in economy and "Failed to write workshop progress to save slot" in economy and "if (!UGameplayStatics::SaveGameToSlot(SaveObject, SaveSlotName, SaveUserIndex))" in economy,
    "fastener updates reject corrupted masks": "RemovedFastenerMask < 0" in economy and "(RemovedFastenerMask & ~0x0F) != 0" in economy and "fastener mask is invalid." in economy,
    "repair progression rejects out-of-range runtime stages": "RepairStep < 0 || RepairStep > 2" in economy and "active repair stage is invalid." in economy,
    "repair progression rejects fastener masks outside the replacement stage": "RemovedFastenerMask < 0" in economy[economy.index("bool UWorkshopEconomyComponent::PerformRepairStep"):economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob")] and "(RemovedFastenerMask & ~0x0F) != 0" in economy[economy.index("bool UWorkshopEconomyComponent::PerformRepairStep"):economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob")] and "(RepairStep != 1 && RemovedFastenerMask != 0)" in economy[economy.index("bool UWorkshopEconomyComponent::PerformRepairStep"):economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob")] and "fastener mask is invalid for the current stage." in economy,
    "upgrade purchases reject negative runtime levels": "if (*Level < 0 || *Level >= 3)" in economy and "current upgrade level is invalid or already maxed." in economy,
    "each removed fastener is persisted": "RemovedFastenerMask |= Bit;" in economy and "if (!SaveProgress())" in economy[economy.index("bool UWorkshopEconomyComponent::MarkFastenerRemoved"):economy.index("bool UWorkshopEconomyComponent::SelectRepairTool")],
    "failed fastener saves roll back in-memory progress": "if (!SaveProgress())" in economy[economy.index("bool UWorkshopEconomyComponent::MarkFastenerRemoved"):economy.index("bool UWorkshopEconomyComponent::SelectRepairTool")] and "RemovedFastenerMask = PreviousMask;" in economy,
    "job acceptance rolls back if saving fails": "if (!SaveProgress())" in economy[economy.index("bool UWorkshopEconomyComponent::AcceptJob"):economy.index("bool UWorkshopEconomyComponent::MarkFastenerRemoved")] and "bHasActiveJob = bPreviousActiveJob;" in economy,
    "repair stage changes roll back if saving fails": "else if (!SaveProgress())" in economy[economy.index("bool UWorkshopEconomyComponent::PerformRepairStep"):economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob")] and "RepairStep = PreviousStep;" in economy,
    "job completion rolls back payout if saving fails": "Balance = PreviousBalance;" in economy[economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob"):economy.index("bool UWorkshopEconomyComponent::PurchaseUpgrade")] and "EarnedAmount = 0;" in economy[economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob"):economy.index("bool UWorkshopEconomyComponent::PurchaseUpgrade")],
    "repair payout uses 64-bit intermediates and rejects balance overflow": "const int64 RewardWithQuality" in economy and "const int64 TotalReward" in economy and "TotalReward > static_cast<int64>(MAX_int32) - static_cast<int64>(Balance)" in economy and "Balance += EarnedAmount;" in economy,
    "overflowed repair payout does not complete the order": "CompletionFailed" in economy and "Could not complete the order. Check the balance limit or save availability." in economy and "EarnedAmount = 0;" in economy[economy.index("const int64 TotalReward"):economy.index("bHasActiveJob = false;", economy.index("const int64 TotalReward"))],
    "upgrade purchases roll back if saving fails": "if (!SaveProgress())" in economy[economy.index("bool UWorkshopEconomyComponent::PurchaseUpgrade"):economy.index("int32 UWorkshopEconomyComponent::GetUpgradeLevel")] and "*Level = PreviousLevel;" in economy,
    "upgrade purchases reject non-positive costs and insufficient funds before charging": "if (Cost <= 0 || Balance < Cost)" in economy and economy.index("if (Cost <= 0 || Balance < Cost)") < economy.index("Balance -= Cost;", economy.index("bool UWorkshopEconomyComponent::PurchaseUpgrade")),
    "upgrade purchases enforce valid levels before charging": "if (*Level < 0 || *Level >= 3)" in economy and economy.index("if (*Level < 0 || *Level >= 3)") < economy.index("Balance -= Cost;", economy.index("bool UWorkshopEconomyComponent::PurchaseUpgrade")),
    "replacement is blocked until all four fasteners are removed": "RemovedFastenerMask != 0x0F" in economy,
    "repair stages require the selected tool": "SelectedRepairTool != GetRequiredRepairTool()" in economy,
    "repair stage description mentions fastener removal": "Remove fasteners and replace the faulty component" in economy,
    "replacement animation must finish before testing can proceed": "if (bIsPlayingReplacementAnimation)" in repair_item and "ReplacementInProgressPrompt" in repair_item and "Installing replacement component — please wait" in repair_item,
    "job board reports order outcomes through player HUD": "ShowPlayerFeedback(Message, true)" in read("Private/WorkshopJobBoard.cpp") and "ShowPlayerFeedback(Message)" in read("Private/WorkshopJobBoard.cpp"),
    "upgrade station reports purchase outcomes through player HUD": "ShowPlayerFeedback(Message, true)" in upgrade_station and "ShowPlayerFeedback(Message)" in upgrade_station,
    "upgrade station prompt reflects maxed and unaffordable states": "UpgradeAlreadyMaxedPrompt" in upgrade_station and "UpgradeUnaffordablePrompt" in upgrade_station and "const int64 Shortfall = static_cast<int64>(UpgradeCost) - static_cast<int64>(Economy->GetBalance());" in upgrade_station,
    "upgrade station rejects invalid configured prices": "if (UpgradeCost <= 0)" in upgrade_station and "UpgradeInvalidCostPrompt" in upgrade_station and "UpgradeInvalidCost" in upgrade_station,
    "upgrade station computes affordability shortfall with 64-bit arithmetic": "const int64 Shortfall = static_cast<int64>(UpgradeCost) - static_cast<int64>(Economy->GetBalance());" in upgrade_station,
    "upgrade purchase feedback formats the resulting balance": "{0} purchased — level {1}, balance {2}" in upgrade_station,
    "HUD displays active order reward and live fastener progress": "GetActiveJobReward() const { return ActiveJobReward; }" in economy_header and "REWARD  $%d" in hud and "BOLTS  %d/4" in hud and "Economy->GetRemovedFastenerMask()" in hud,
    "HUD upgrade summary uses a real line break": "order reward\\nEXPANSION BONUS" in hud and "order reward\\\\nEXPANSION BONUS" not in hud,
    "HUD explains the actual value of both upgrade paths": "Tool kit: +15% order reward" in hud and "Expansion bonus: +$10/order" in hud and "ToolLevel * 15" in hud and "ExpansionLevel * 10" in hud,
    "HUD reports upgrade max levels, exact affordability shortfalls, and resulting benefits": all(token in hud for token in ("ToolUpgradeMaxed", "ExpansionUpgradeMaxed", "ToolUpgradeShortfall", "ExpansionUpgradeShortfall", "150LL - static_cast<int64>(Economy->GetBalance())", "300LL - static_cast<int64>(Economy->GetBalance())", "order reward bonus is now +{1}%", "+${1} per completed order")),
    "player exposes HUD feedback bridge": "void AWorkshopPlayerCharacter::ShowPlayerFeedback" in read("Private/WorkshopPlayerCharacter.cpp") and "void ShowPlayerFeedback(const FText& Message" in read("Public/WorkshopPlayerCharacter.h"),
    "active repair order stores and restores its item identity": "ActiveJobItemId" in save_header and "SaveObject->ActiveJobItemId = bPersistActiveJob ? ActiveJobItemId : NAME_None;" in economy and "ActiveJobItemId = bHasActiveJob ? SaveObject->ActiveJobItemId : NAME_None;" in economy,
    "completed repair item IDs persist independently": "CompletedRepairItemIds" in save_header and "SaveObject->CompletedRepairItemIds.Add(CompletedItemId);" in economy and "for (const FName& CompletedItemId : SaveObject->CompletedRepairItemIds)" in economy and "CompletedRepairItemIds.Add(CompletedItemId);" in economy,
    "loaded completed repair IDs discard empty and duplicate entries": "CompletedRepairItemIds.Reset();" in economy and "TSet<FName> UniqueCompletedItemIds;" in economy and "!CompletedItemId.IsNone()" in economy and "!UniqueCompletedItemIds.Contains(CompletedItemId)" in economy,
    "active repair jobs cannot restore the transient completion stage": "RepairStep = bHasActiveJob ? FMath::Clamp(SaveObject->RepairStep, 0, 2) : 0;" in economy and "Stage 3 is transient during completion" in economy,
    "incomplete active repair jobs are discarded on load": "SaveObject->bHasActiveJob && !SaveObject->ActiveJobTitle.IsEmpty()" in economy and "ActiveJobTitle = bHasActiveJob ? SaveObject->ActiveJobTitle : FText::GetEmpty();" in economy and "ActiveJobReward = bHasActiveJob ? FMath::Max(0, SaveObject->ActiveJobReward) : 0;" in economy,
    "missing repair item IDs migrate only from legacy save version": 'if (SaveObject->SaveVersion == 0)' in economy[economy.index("if (bHasActiveJob && ActiveJobItemId.IsNone())"):economy.index("if (bRepairItemCompleted") ] and 'ActiveJobItemId = FName(TEXT("Toolbox"));' in economy and "Discarding current-format workshop order with a missing repair item ID." in economy,
    "legacy completion flag migrates only from version-zero saves": "bRepairItemCompleted = SaveObject->SaveVersion == 0 && SaveObject->bRepairItemCompleted;" in economy and "if (bRepairItemCompleted && !CompletedRepairItemIds.Contains(FName(TEXT(\"Toolbox\"))))" in economy,
    "active orders for already completed repair targets are discarded": "if (bHasActiveJob && CompletedRepairItemIds.Contains(ActiveJobItemId))" in economy and "bHasActiveJob = false;" in economy[economy.index("if (bHasActiveJob && CompletedRepairItemIds.Contains(ActiveJobItemId))"):economy.index("ActiveJobTitle = bHasActiveJob ? SaveObject->ActiveJobTitle") ] and "ActiveJobItemId = NAME_None;" in economy[economy.index("if (bHasActiveJob && CompletedRepairItemIds.Contains(ActiveJobItemId))"):economy.index("ActiveJobTitle = bHasActiveJob ? SaveObject->ActiveJobTitle")],
    "repairable actors reject orders for a different item": "WrongRepairTarget" in repair_item and "HasActiveJobForItem(RepairItemId)" in repair_item,
    "job board offers the next incomplete repair item": "GetNextAvailableOffer" in read("Private/WorkshopJobBoard.cpp") and "AcceptRepairJob(Offer->RepairItemId, Offer->JobTitle, Offer->Reward)" in read("Private/WorkshopJobBoard.cpp") and "IsRepairItemIdCompleted(Offer.RepairItemId)" in read("Private/WorkshopJobBoard.cpp"),
    "completed job lists restart as repeatable cycles with save rollback": "StartNextOrderCycle()" in economy_header and "CompletedRepairItemIds.Reset();" in economy[economy.index("bool UWorkshopEconomyComponent::StartNextOrderCycle"):economy.index("bool UWorkshopEconomyComponent::MarkFastenerRemoved")] and "if (!SaveProgress())" in economy[economy.index("bool UWorkshopEconomyComponent::StartNextOrderCycle"):economy.index("bool UWorkshopEconomyComponent::MarkFastenerRemoved")] and "CompletedRepairItemIds = PreviousCompletedItems;" in economy[economy.index("bool UWorkshopEconomyComponent::StartNextOrderCycle"):economy.index("bool UWorkshopEconomyComponent::MarkFastenerRemoved")],
    "job board starts a new cycle only when valid offers exist": "HasAnyValidOffer()" in job_board and "Economy->StartNextOrderCycle()" in job_board and "All orders completed — interact to start another round" in job_board and "bStartedNewCycle" in job_board and "No valid workshop orders are configured" in job_board,
    "job board skips invalid and duplicate configured offers": "Offer.RepairItemId.IsNone()" in job_board and "Offer.JobTitle.IsEmpty()" in job_board and "Offer.Reward < 0" in job_board and "SeenRepairItemIds.Contains(Offer.RepairItemId)" in job_board and "SeenRepairItemIds.Add(Offer.RepairItemId);" in job_board,
    "job board warns when configured offers are invalid": "Skipping invalid or duplicate workshop job offer" in job_board,
    "fourth fastener advances repair to replacement stage": "if (AreAllFastenersRemoved())" in repair_item and "Economy->PerformRepairStep(StepDescription, bJobCompleted, EarnedAmount)" in repair_item and "StartReplacementAnimation();" in repair_item,
    "saved full-fastener state remains interactable through the item body for recovery": "FastenerMask != 0x0F ? ECR_Ignore : ECR_Block" in repair_item and "if (AreAllFastenersRemoved())" in repair_item[repair_item.index("void AWorkshopRepairableItem::RemoveTargetedFastener"):repair_item.index("bool AWorkshopRepairableItem::AreAllFastenersRemoved")] and repair_item.index("if (AreAllFastenersRemoved())", repair_item.index("void AWorkshopRepairableItem::RemoveTargetedFastener")) < repair_item.index("if (FastenerIndex == INDEX_NONE", repair_item.index("void AWorkshopRepairableItem::RemoveTargetedFastener")) and "Economy->PerformRepairStep(StepDescription, bJobCompleted, EarnedAmount)" in repair_item,
    "interaction trace forwards the actual hit component to repair recovery": "World->LineTraceSingleByChannel(Hit, ViewLocation, End, ECC_Visibility, Params)" in interaction and "*OutHitComponent = Hit.GetComponent();" in interaction and "Repairable->InteractWithComponent(Owner, HitComponent);" in interaction and "ItemMesh->SetCollisionResponseToChannel(" in repair_item and "FastenerMask != 0x0F ? ECR_Ignore : ECR_Block" in repair_item,
    "job completion requires exactly the final repair stage": "RepairStep != 3" in economy[economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob"):],
    "job completion initializes output parameters before any rejection": "CompletedJob = FText::GetEmpty();" in economy[economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob"):economy.index("// Refuse to pay out malformed")] and "EarnedAmount = 0;" in economy[economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob"):economy.index("// Refuse to pay out malformed")],
    "job completion rejects malformed and duplicate active orders": "ActiveJobItemId.IsNone()" in economy[economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob"):economy.index("bool UWorkshopEconomyComponent::PurchaseUpgrade")] and "ActiveJobTitle.IsEmpty()" in economy[economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob"):economy.index("bool UWorkshopEconomyComponent::PurchaseUpgrade")] and "ActiveJobReward < 0" in economy and "CompletedRepairItemIds.Contains(ActiveJobItemId)" in economy[economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob"):economy.index("bool UWorkshopEconomyComponent::PurchaseUpgrade")],
    "save data persists completed repair target state": "bRepairItemCompleted" in save_header and "bRepairItemCompleted" in economy,
    "new jobs reset completed repair target state": "bRepairItemCompleted = false;" in economy[economy.index("bool UWorkshopEconomyComponent::AcceptJob"):economy.index("bool UWorkshopEconomyComponent::MarkFastenerRemoved")],
    "job completion persists repaired target state transactionally": "bRepairItemCompleted = true;" in economy[economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob"):economy.index("bool UWorkshopEconomyComponent::PurchaseUpgrade")] and "bRepairItemCompleted = bPreviousRepairCompleted;" in economy[economy.index("bool UWorkshopEconomyComponent::CompleteActiveJob"):economy.index("bool UWorkshopEconomyComponent::PurchaseUpgrade")],
    "repair item binds to loaded player economy and restores visuals": "CachedEconomy = PlayerPawn->FindComponentByClass<UWorkshopEconomyComponent>();" in repair_item and "IsRepairItemIdCompleted(RepairItemId)" in repair_item and "bIsRepaired = bRepairCompleted;" in repair_item,
    "repair item refreshes visuals when job or repair stage changes": "bLastVisualHasActiveJob != bHasActiveJob" in repair_item and "bLastVisualRepairCompleted != bRepairCompleted" in repair_item and "LastVisualFastenerMask != FastenerMask" in repair_item and "UpdateVisualState();" in repair_item[repair_item.index("void AWorkshopRepairableItem::Tick("):repair_item.index("FText AWorkshopRepairableItem::GetInteractionPrompt_Implementation")],
    "fastener removal animation is not reset by the next visual-state tick": "LastVisualFastenerMask = Economy->GetRemovedFastenerMask();" in repair_item and "the next Tick does not rebuild" in repair_item,
    "fastener interactions do not reset earlier bolt animations": "if (!bHasVisualStateSnapshot" in repair_item[repair_item.index("void AWorkshopRepairableItem::RemoveTargetedFastener"):repair_item.index("bool AWorkshopRepairableItem::AreAllFastenersRemoved")] and "UpdateVisualState();" in repair_item[repair_item.index("void AWorkshopRepairableItem::RemoveTargetedFastener"):repair_item.index("bool AWorkshopRepairableItem::AreAllFastenersRemoved")],
    "save data contains the removed-fastener mask": "RemovedFastenerMask" in save_header,
    "repair item records fastener removal": "Economy->MarkFastenerRemoved(FastenerIndex)" in repair_item,
    "failed fastener saves give player feedback": "FastenerSaveFailed" in repair_item and "The fastener was not removed." in repair_item,
    "repair item restores persisted fastener state": "GetRemovedFastenerMask()" in repair_item,
    "interaction forwards the hit component": "Repairable->InteractWithComponent(Owner, HitComponent);" in interaction,
    "upgrade shortfall feedback formats the calculated currency amount": '"Tool kit upgrade needs ${0} more."' in hud and '"Expansion bonus needs ${0} more."' in hud,
    "HUD displays contextual interaction prompts": "InteractionPromptText->SetText(Prompt.IsEmpty()" in hud and "GetCurrentPrompt()" in hud,
    "pause HUD receives keyboard focus and handles Escape while paused": "SetIsFocusable(true);" in hud and "SetWidgetToFocus(TakeWidget());" in hud and "NativeOnKeyDown" in hud and "bPauseMenuOpen && InKeyEvent.GetKey() == EKeys::Escape" in hud and "ResumeGame();" in hud,
    "HUD exposes player-facing feedback": "FeedbackText->SetText(Message);" in hud and "void UWorkshopHUDWidget::ShowFeedback" in hud,
    "save failures are visible in HUD": "Save failed. Check available disk space and permissions." in hud and "Save failed. Resuming without a confirmed save." in hud,
    "upgrade failures are visible in HUD and orders are handled by the job board": "ToolUpgradeSaveFailed" in hud and "ExpansionUpgradeSaveFailed" in hud and "ToolUpgradeShortfall" in hud and "ExpansionUpgradeShortfall" in hud and "Accept starter order" not in hud and "AcceptStarterJob" not in hud,
    "repair prompts resolve player economy before first interaction": "PlayerController->GetPawn()" in repair_item and "GetNextRepairStepDescription()" in repair_item,
    "fasteners explicitly block the interaction visibility trace": "Fastener->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);" in repair_item and "Fastener->SetCollisionEnabled(ECollisionEnabled::QueryOnly);" in repair_item,
    "interaction trace uses player view and a bounded visibility ray": "Owner->GetActorEyesViewPoint(ViewLocation, ViewRotation);" in interaction and "ViewRotation.Vector() * TraceDistance" in interaction and "LineTraceSingleByChannel(Hit, ViewLocation, End, ECC_Visibility, Params)" in interaction and "TraceDistance = 300.0f;" in interaction,
    "interaction preserves the exact hit component for fastener targeting": "if (OutHitComponent)" in interaction and "*OutHitComponent = Hit.GetComponent();" in interaction and "Repairable->InteractWithComponent(Owner, HitComponent);" in interaction,
    "repair overlays and status text are collision-free while fasteners are query-only": "FaultyPartMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);" in repair_item and "ReplacementPartMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);" in repair_item and "RepairedPartMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);" in repair_item and "StatusText->SetCollisionEnabled(ECollisionEnabled::NoCollision);" in repair_item and "Fasteners[Index]->SetCollisionEnabled(bShouldBeVisible" in repair_item and "ECollisionEnabled::QueryOnly" in repair_item and "bHasActiveJob && Stage == 1 && FastenerMask != 0x0F ? ECR_Ignore : ECR_Block" in repair_item,
}

failed = [name for name, passed in checks.items() if not passed]
for name, passed in checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed:
    raise SystemExit("Source contract checks failed: " + "; ".join(failed))

input_config = ROOT / "Config" / "DefaultInput.ini"
input_source = input_config.read_text(encoding="utf-8")
player_input_source = read("Private/WorkshopPlayerCharacter.cpp")
input_checks = {
    "WASD movement axes are configured": all(token in input_source for token in ('AxisName="MoveForward",Scale=1.000000,Key=W', 'AxisName="MoveForward",Scale=-1.000000,Key=S', 'AxisName="MoveRight",Scale=1.000000,Key=D', 'AxisName="MoveRight",Scale=-1.000000,Key=A')),
    "mouse look axes are configured": 'AxisName="Turn",Scale=1.000000,Key=MouseX' in input_source and 'AxisName="LookUp",Scale=-1.000000,Key=MouseY' in input_source,
    "E interaction action is configured": 'ActionName="Interact"' in input_source and "Key=E" in input_source,
    "C++ movement bindings match configured movement axes": all(token in player_input_source for token in ('BindAxis(TEXT("MoveForward")', 'BindAxis(TEXT("MoveRight")')),
    "C++ mouse-look bindings use cursor-aware player handlers": all(token in player_input_source for token in ('BindAxis(TEXT("Turn"), this, &AWorkshopPlayerCharacter::Turn)', 'BindAxis(TEXT("LookUp"), this, &AWorkshopPlayerCharacter::LookUp)', 'void AWorkshopPlayerCharacter::Turn(float Value)', 'void AWorkshopPlayerCharacter::LookUp(float Value)')),
    "C++ interaction binding matches the configured E action": 'BindAction(TEXT("Interact")' in player_input_source and 'ActionName="Interact"' in input_source and "Key=E" in input_source,
"cursor UI mode suppresses gameplay movement, look, and world interaction": all(token in player_input_source for token in ("!IsCursorInteractionActive()", "bool AWorkshopPlayerCharacter::IsCursorInteractionActive() const", "return PC && PC->bShowMouseCursor;")) and "if (!IsCursorInteractionActive() && InteractionComponent)" in player_input_source,
    "pause and UI cursor shortcuts are bound in C++": all(token in player_input_source for token in ("BindKey(EKeys::Escape", "BindKey(EKeys::Tab")),
    "number keys 1-3 select the matching repair tools and refresh the held mesh": all(token in player_input_source for token in ("BindKey(EKeys::One", "BindKey(EKeys::Two", "BindKey(EKeys::Three", "SelectRepairTool(EWorkshopRepairTool::InspectionLight)", "SelectRepairTool(EWorkshopRepairTool::SocketWrench)", "SelectRepairTool(EWorkshopRepairTool::Multimeter", "RefreshHeldToolVisual();")),
}
failed_input = [name for name, passed in input_checks.items() if not passed]
for name, passed in input_checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed_input:
    raise SystemExit("Input configuration checks failed: " + "; ".join(failed_input))

generator = ROOT / "Content" / "Python" / "generate_starter_workshop.py"
generator_source = generator.read_text(encoding="utf-8")
ast.parse(generator_source, filename=str(generator))

# Keep the editor-generated repair targets and C++ job offers in sync.
generator_tree = ast.parse(generator_source, filename=str(generator))
repair_items_node = next(
    (
        node.value
        for node in ast.walk(generator_tree)
        if isinstance(node, ast.Assign)
        and any(isinstance(target, ast.Name) and target.id == "repair_items" for target in node.targets)
    ),
    None,
)
if repair_items_node is None:
    raise SystemExit("Starter generator is missing the repair_items definition")
try:
    generated_repair_items = ast.literal_eval(repair_items_node)
except (ValueError, TypeError) as exc:
    raise SystemExit("Starter generator repair_items must remain a literal list: " + str(exc))
generated_repair_ids = [record[0] for record in generated_repair_items if isinstance(record, (tuple, list)) and len(record) == 4]
if len(generated_repair_ids) != len(generated_repair_items):
    raise SystemExit("Every generated repair item must have a four-field record")
job_offer_ids = re.findall(r'FName\(TEXT\("([^"]+)"\)\)', job_board)
configured_offer_ids = job_offer_ids
generator_faults_match = re.search(r"fault_descriptions\s*=\s*\{([^}]+)\}", generator_source, re.DOTALL)
fault_ids = set(re.findall(r'"([^"]+)"\s*:', generator_faults_match.group(1))) if generator_faults_match else set()
target_contract_checks = {
    "generated repair item IDs are unique": len(generated_repair_ids) == len(set(generated_repair_ids)),
    "every generated repair target has exactly one job offer": (
        set(configured_offer_ids) == set(generated_repair_ids)
        and len(configured_offer_ids) == len(generated_repair_ids)
    ),
    "every generated repair target has a distinct fault description": fault_ids == set(generated_repair_ids),
}
failed_target_contracts = [name for name, passed in target_contract_checks.items() if not passed]
for name, passed in target_contract_checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed_target_contracts:
    raise SystemExit("Repair target/job offer contract checks failed: " + "; ".join(failed_target_contracts))

# Validate blockout placement using the basic-shape mesh dimensions (100 cm per axis).
workbench_top_z = 105.0 + 50.0 * 0.18
workbench_half_x = 50.0 * 7.2
workbench_half_y = 50.0 * 1.4
repair_target_z = 136.5
repair_target_half = 50.0 * 0.45
repair_target_x = (-250.0, -150.0, -50.0, 50.0, 150.0, 250.0)
repair_targets_rest_on_table = abs((repair_target_z - repair_target_half) - workbench_top_z) < 0.01
repair_targets_fit_table = (
    all(abs(x) + repair_target_half <= workbench_half_x for x in repair_target_x)
    and 160.0 + repair_target_half <= 160.0 + workbench_half_y
    and 160.0 - repair_target_half >= 160.0 - workbench_half_y
)
repair_targets_do_not_overlap = all(
    repair_target_x[index + 1] - repair_target_x[index] > 2.0 * repair_target_half
    for index in range(len(repair_target_x) - 1)
)
lamp_arm_bottom = 140.5 - 50.0 * 0.42
lamp_arm_top = 140.5 + 50.0 * 0.42
lamp_base_top = 116.75 + 50.0 * 0.055
lamp_shade_bottom = 166.5 - 50.0 * 0.13
lamp_base_bottom = 116.75 - 50.0 * 0.055
radio_antenna_bottom = 164.0 - 50.0 * 0.22
repair_detail_geometry_valid = (
    lamp_shade_bottom <= lamp_arm_top + 0.5
    and abs(lamp_arm_bottom - lamp_base_top) < 0.05
    and abs(lamp_base_bottom - workbench_top_z) < 0.05
    and -12.0 <= radio_antenna_bottom - (repair_target_z + repair_target_half) <= 0.1
)

workbench_leg_x = (-330.0, -110.0, 110.0, 330.0)
workbench_leg_half_x = 50.0 * 0.18
workbench_leg_half_y = 50.0 * 1.1
workbench_leg_half_z = 50.0 * 0.96
workbench_leg_center_z = 48.0
workbench_bottom_z = 105.0 - 50.0 * 0.18
workbench_legs_fit = (
    all(abs(x) + workbench_leg_half_x <= workbench_half_x for x in workbench_leg_x)
    and 160.0 + workbench_leg_half_y <= 160.0 + workbench_half_y
    and 160.0 - workbench_leg_half_y >= 160.0 - workbench_half_y
    and abs((workbench_leg_center_z - workbench_leg_half_z)) < 0.01
    and abs((workbench_leg_center_z + workbench_leg_half_z) - workbench_bottom_z) < 0.01
)
player_capsule_radius = 42.0
player_stand_y = 90.0 - player_capsule_radius
nearest_fastener_y = 160.0 - 62.0 * 0.45
nearest_fastener_z = 136.5 + 35.0 * 0.45
camera_eye_z = 160.0
repair_trace_horizontal_x = max(abs(x) for x in repair_target_x) + 35.0 * 0.45
repair_trace_vertical = max(
    abs((136.5 - 35.0 * 0.45) - camera_eye_z),
    abs((136.5 + 35.0 * 0.45) - camera_eye_z),
)
repair_trace_distance = (
    repair_trace_horizontal_x ** 2
    + (nearest_fastener_y - player_stand_y) ** 2
    + repair_trace_vertical ** 2
) ** 0.5
board_front_y = 180.0 - 50.0
station_front_y = 180.0 - 50.0
board_approach_y = board_front_y - player_capsule_radius
station_approach_y = station_front_y - player_capsule_radius
player_service_spots_fit_floor = all(abs(x) + player_capsule_radius <= 900.0 for x in (-620.0, 0.0, 620.0))
service_points_reachable = (
    repair_trace_distance <= 300.0
    and abs(board_approach_y - (board_front_y - player_capsule_radius)) < 0.01
    and abs(station_approach_y - (station_front_y - player_capsule_radius)) < 0.01
    and board_approach_y > player_stand_y
    and station_approach_y > player_stand_y
    and player_service_spots_fit_floor
)

generator_checks = {
    "starter level creates the configured workshop map": 'LEVEL_PATH = "/Game/Maps/Workshop"' in generator_source and "LEVEL_EDITOR.new_level(LEVEL_PATH)" in generator_source,
    "starter level spawns six individually identified repair targets": all(token in generator_source for token in ('("Toolbox", "Customer_Toolbox"', '("Radio", "Vintage_Radio"', '("DeskLamp", "Desk_Lamp"', '("CoffeeMaker", "Customer_Coffee_Maker"', '("GameController", "Game_Controller"', '("DeskFan", "Desk_Fan"', 'set_editor_property("repair_item_id", item_id)')),
    "six repair targets fit the expanded workbench": all(token in generator_source for token in ('("Toolbox", "Customer_Toolbox", -250, 160)', '("Radio", "Vintage_Radio", -150, 160)', '("DeskLamp", "Desk_Lamp", -50, 160)', '("CoffeeMaker", "Customer_Coffee_Maker", 50, 160)', '("GameController", "Game_Controller", 150, 160)', '("DeskFan", "Desk_Fan", 250, 160)')) and "unreal.Vector(7.2, 1.4, 0.18)" in generator_source,
    "repair target bodies sit on the tabletop and remain separated": repair_targets_rest_on_table and repair_targets_fit_table and repair_targets_do_not_overlap and "unreal.Vector(x_offset, bench_y, 136.5)" in generator_source,
    "lamp and radio details connect to their support surfaces": repair_detail_geometry_valid and "unreal.Vector(x_offset, bench_y, 116.75)" in generator_source and "unreal.Vector(x_offset, bench_y, 140.5)" in generator_source and "unreal.Vector(0.045, 0.045, 0.42)" in generator_source and "unreal.Vector(x_offset - 8, bench_y, 166.5)" in generator_source and "unreal.Vector(x_offset + 17, bench_y, 164.0)" in generator_source,
    "workbench legs support the tabletop without extending through the floor": workbench_legs_fit and "for x in (-330, -110, 110, 330)" in generator_source and "unreal.Vector(x, 160, 48)" in generator_source and "unreal.Vector(0.18, 1.1, 0.96)" in generator_source,
    "player approach positions and repair bolts fit interaction range": service_points_reachable and "unreal.Vector(0, -420, 110)" in generator_source and "unreal.Vector(-620, 180, 130)" in generator_source and "unreal.Vector(620, 180, 120)" in generator_source and "unreal.Vector(-35, -62, -35)" in generator_source,
    "starter level rejects duplicate repair target IDs": "len(repair_item_ids) != len(set(repair_item_ids))" in generator_source and "Repair targets must have unique repair item IDs" in generator_source,
    "required gameplay classes fail generation when missing": "Could not load required gameplay class" in generator_source and "Could not spawn required gameplay actor" in generator_source,
    "starter level requires a valid player start": "if not player_start:" in generator_source and "Could not spawn required PlayerStart" in generator_source,
    "repair item IDs are verified after assignment": 'get_editor_property("repair_item_id") != item_id' in generator_source,
    "six-target generator unpacks the four-field repair records safely": "repair_item_ids = [item_id for item_id, _, _, _ in repair_items]" in generator_source and "for item_id, label, x_offset, bench_y in repair_items:" in generator_source,
    "all six repair targets receive distinct suspected fault descriptions": all(token in generator_source for token in ('"Toolbox": "Bent latch', '"Radio": "Loose antenna connection', '"DeskLamp": "Failed lamp socket', '"CoffeeMaker": "Clogged water outlet', '"GameController": "Left stick drift', '"DeskFan": "Worn motor bearing', 'set_editor_property("fault_description", unreal.Text(fault_descriptions[item_id]))')),
    "repair prompts display item-specific fault diagnosis before inspection": "FaultDescription" in repair_item and "Inspect {0} — suspected fault: {1} | Select: {2}" in repair_item and "StateDamagedWithFault" in repair_item,
    "starter level includes ambient and key lighting": "unreal.SkyLight" in generator_source and "unreal.DirectionalLight" in generator_source,
    "workbench receives a focused task light": "unreal.PointLight" in generator_source and '"Workbench_Task_Light"' in generator_source,
    "decorative props use a dedicated non-blocking spawn helper": "def spawn_decoration(" in generator_source and 'component.set_collision_profile_name("NoCollision")' in generator_source and all(name in generator_source for name in ("Toolbox_Latch", "Toolbox_Handle", "Radio_Tuning_Knob", "Radio_Display", "Radio_Antenna", "DeskLamp_Base", "DeskLamp_Arm", "DeskLamp_Shade", "CoffeeMaker_Handle", "CoffeeMaker_Spout", "CoffeeMaker_Carafe", "Controller_Thumbstick", "Controller_FaceButton", "DeskFan_Base", "DeskFan_Stand", "DeskFan_Guard")),
    "structural workshop meshes retain default collision": "def spawn_mesh(" in generator_source and "def spawn_decoration(" in generator_source and 'set_collision_profile_name("NoCollision")' not in generator_source[generator_source.index("def spawn_mesh"):generator_source.index("def spawn_decoration")],
    "blockout mesh spawn failures stop generation": "if not actor:" in generator_source[generator_source.index("def spawn_mesh"):generator_source.index("def spawn_class")] and "Could not spawn required blockout mesh" in generator_source,
    "required gameplay mesh components fail generation when missing": "Required mesh component %s is missing" in generator_source and "Could not access required mesh component" in generator_source,
    "light configuration uses the UE 5.4 light setter methods": "component.set_intensity(intensity)" in generator_source and "component.set_attenuation_radius(radius)" in generator_source and 'set_editor_property("attenuation_radius"' not in generator_source,
    "required workshop lights fail generation when spawning fails": "Could not spawn required light" in generator_source and "Spawned light has no light component" in generator_source and "Could not configure required light" in generator_source,
    "repair targets use distinct primitive silhouettes": 'item_shape = CYLINDER if item_id in ("DeskLamp", "CoffeeMaker", "DeskFan") else CUBE' in generator_source and "SPHERE = unreal.load_object" in generator_source and "CONE = unreal.load_object" in generator_source,
    "toolbox and radio front details sit on the repair item face": "bench_y - 25" in generator_source and "bench_y - 23.8" in generator_source,
    "toolbox handle and controller controls align with repair targets": "unreal.Vector(x_offset, 160, 161.0)" in generator_source and "bench_y - 25, 143" in generator_source,
    "desk fan guard is positioned on the front of the fan": '"DeskFan_Guard"' in generator_source and "bench_y - 26, 165" in generator_source,
    "toolbox has recognizable handle and latches": all(token in generator_source for token in ('"Toolbox_Latch"', '"Toolbox_Handle"')),
    "radio has tuning knobs display and antenna": all(token in generator_source for token in ('"Radio_Tuning_Knob"', '"Radio_Display"', '"Radio_Antenna"')),
    "coffee maker has dedicated details": all(token in generator_source for token in ('"CoffeeMaker_Handle"', '"CoffeeMaker_Spout"', '"CoffeeMaker_Carafe"')) and "bench_y - 26, 118" in generator_source,
    "generator contains no deprecated EditorLevelLibrary calls": "unreal.EditorLevelLibrary" not in generator_source,
    "UE 5.4 level editor subsystem is used for map creation and saving": "unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)" in generator_source and "LEVEL_EDITOR.new_level(LEVEL_PATH)" in generator_source and "LEVEL_EDITOR.save_current_level()" in generator_source and "unreal.get_editor_subsystem(unreal.EditorActorSubsystem)" in generator_source and "ACTOR_EDITOR.spawn_actor_from_class" in generator_source,
    "generator validates all 48 spawned actors before saving": "ACTOR_EDITOR.get_all_level_actors()" in generator_source and "len(generated_actors) != 48" in generator_source and "expected 48" in generator_source and generator_source.index("len(generated_actors) != 48") < generator_source.index("LEVEL_EDITOR.save_current_level()"),
    "generated level save failure is reported": 'if not LEVEL_EDITOR.save_current_level()' in generator_source and "Could not save generated level" in generator_source,
}
# Keep Unreal Python property names aligned with reflected C++ UPROPERTY members.
# Unreal's Python API exposes these PascalCase C++ names in snake_case.
generator_property_checks = {
    "workbench Python mesh property exists in the C++ actor": '"workbench_mesh"' in generator_source and "WorkbenchMesh" in workbench_header,
    "job board Python mesh property exists in the C++ actor": '"board_mesh"' in generator_source and "BoardMesh" in job_board_header,
    "upgrade station Python mesh property exists in the C++ actor": '"station_mesh"' in generator_source and "StationMesh" in upgrade_station_header,
    "repair target identity and diagnosis properties exist in the C++ actor": all(
        token in generator_source for token in ('"repair_item_id"', '"item_name"', '"fault_description"')
    ) and all(token in repair_item_header for token in ("RepairItemId", "ItemName", "FaultDescription")),
    "repair target part and fastener properties exist in the C++ actor": all(
        token in generator_source for token in (
            '"item_mesh"', '"faulty_part_mesh"', '"replacement_part_mesh"',
            '"repaired_part_mesh"', '"fastener_one"', '"fastener_two"',
            '"fastener_three"', '"fastener_four"'
        )
    ) and all(token in repair_item_header for token in (
        "ItemMesh", "FaultyPartMesh", "ReplacementPartMesh", "RepairedPartMesh",
        "FastenerOne", "FastenerTwo", "FastenerThree", "FastenerFour"
    )),
}
failed_generator_properties = [name for name, passed in generator_property_checks.items() if not passed]
for name, passed in generator_property_checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed_generator_properties:
    raise SystemExit("Starter generator/C++ property checks failed: " + "; ".join(failed_generator_properties))

failed_generator = [name for name, passed in generator_checks.items() if not passed]
for name, passed in generator_checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed_generator:
    raise SystemExit("Starter generator checks failed: " + "; ".join(failed_generator))
print(f"PASS: starter workshop generator syntax and {len(generator_checks)} contracts")

game_target = ROOT / "Source" / "WorkshopTycoon.Target.cs"
if not game_target.is_file():
    raise SystemExit("Missing Unreal game target: " + str(game_target))
game_target_source = game_target.read_text(encoding="utf-8")
target_checks = {
    "game target uses TargetType.Game": "Type = TargetType.Game;" in game_target_source,
    "game target includes WorkshopTycoon module": 'ExtraModuleNames.Add("WorkshopTycoon");' in game_target_source,
    "game target uses Unreal 5.4 include order": "EngineIncludeOrderVersion.Unreal5_4" in game_target_source,
}
failed_targets = [name for name, passed in target_checks.items() if not passed]
for name, passed in target_checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed_targets:
    raise SystemExit("Unreal game target checks failed: " + "; ".join(failed_targets))

editor_target = ROOT / "Source" / "WorkshopTycoonEditor.Target.cs"
if not editor_target.is_file():
    raise SystemExit("Missing Unreal Editor target: " + str(editor_target))
editor_target_source = editor_target.read_text(encoding="utf-8")
editor_target_checks = {
    "editor target uses TargetType.Editor": "Type = TargetType.Editor;" in editor_target_source,
    "editor target includes WorkshopTycoon module": 'ExtraModuleNames.Add("WorkshopTycoon");' in editor_target_source,
    "editor target uses Unreal 5.4 include order": "EngineIncludeOrderVersion.Unreal5_4" in editor_target_source,
}
failed_editor_targets = [name for name, passed in editor_target_checks.items() if not passed]
for name, passed in editor_target_checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed_editor_targets:
    raise SystemExit("Unreal Editor target checks failed: " + "; ".join(failed_editor_targets))

build_script = ROOT / "Scripts" / "build_windows.ps1"
if not build_script.is_file():
    raise SystemExit("Missing Windows build script: " + str(build_script))
build_script_source = build_script.read_text(encoding="utf-8")
build_script_checks = {
    "Windows packaging configuration is restricted to supported Unreal build types": '[ValidateSet("Development", "Shipping", "Test")]' in build_script_source,
    "Windows packaging defaults to a debuggable Development build": '[string]$Configuration = "Development"' in build_script_source,
    "Windows build script verifies the Unreal Editor executable": '$UnrealEditor = Join-Path $UnrealEngineRoot "Engine\\Binaries\\Win64\\UnrealEditor.exe"' in build_script_source and 'if (!(Test-Path $UnrealEditor))' in build_script_source,
    "Windows build script rejects a project descriptor not associated with UE 5.4": all(token in build_script_source for token in ('ConvertFrom-Json', 'EngineAssociation -ne "5.4"', "Expected project EngineAssociation 5.4")),
    "Windows build script verifies the installed engine Build.version is exactly UE 5.4": all(token in build_script_source for token in ("Build.version", "MajorVersion -ne 5", "MinorVersion -ne 4", "Expected Unreal Engine 5.4")),
    "Windows build script compiles the editor module before generating and verifying the workshop map": build_script_source.index('Editor target build failed') < build_script_source.index('generate_workshop_map.ps1') < build_script_source.index('Packaging the project') if 'Packaging the project' in build_script_source else build_script_source.index('Editor target build failed') < build_script_source.index('generate_workshop_map.ps1') < build_script_source.index('BuildCookRun') and all(token in build_script_source for token in ('Workshop map is missing', 'Workshop map generation did not produce', 'Workshop map is unexpectedly small')),
    "Windows build script uses normal single-separator engine paths": all(token in build_script_source for token in ('"Engine\\Build\\Build.version"', '"Engine\\Build\\BatchFiles\\Build.bat"', '"Engine\\Build\\BatchFiles\\RunUAT.bat"', '"Engine\\Binaries\\Win64\\UnrealEditor.exe"')) and "Engine\\\\Build" not in build_script_source,
    "Windows build script checks both editor build and package exit codes": 'if ($LASTEXITCODE -ne 0)' in build_script_source and 'Editor target build failed' in build_script_source and 'Packaging failed' in build_script_source,
}
failed_build_script = [name for name, passed in build_script_checks.items() if not passed]
for name, passed in build_script_checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed_build_script:
    raise SystemExit("Windows build script checks failed: " + "; ".join(failed_build_script))


preflight_script = ROOT / "Scripts" / "check_windows_build_environment.ps1"
if not preflight_script.is_file():
    raise SystemExit("Missing Windows build environment preflight: " + str(preflight_script))
preflight_source = preflight_script.read_text(encoding="utf-8")
preflight_checks = {
    "Windows preflight checks the UE 5.4 editor and Unreal build tools": all(
        token in preflight_source for token in ("UnrealEditor.exe", "Build.bat", "RunUAT.bat")
    ),
    "Windows preflight accepts an existing map or the complete map-generation pipeline": all(token in preflight_source for token in ("Workshop.umap", "generate_workshop_map.ps1", "generate_starter_workshop.py", "Workshop map or generation pipeline")),
    "Windows preflight requires Python Editor plugins when it must generate the map": all(token in preflight_source for token in ("PythonScriptPlugin", "EditorScriptingUtilities", "missingMapPlugins", "mapExists -or ($mapScriptsExist -and $mapPluginsReady)")),
    "Windows preflight rejects Unreal Engine versions other than 5.4": all(token in preflight_source for token in ("Build.version", "MajorVersion -eq 5", "MinorVersion -eq 4", "Unreal Engine version is exactly 5.4")),
    "Windows preflight locates MSVC x64 compiler and Windows SDK": "Hostx64" in preflight_source and "cl" in preflight_source and ".exe" in preflight_source and "Windows Kits" in preflight_source,
    "Windows preflight writes a machine-readable report": "ConvertTo-Json -Depth 5" in preflight_source and "windows-build-preflight.json" in preflight_source,
    "Windows preflight refuses to build while any check fails": "if ($failed.Count -gt 0)" in preflight_source and "no build was started" in preflight_source and preflight_source.index("if ($failed.Count -gt 0)") < preflight_source.index("if ($RunBuild)"),
    "Windows preflight starts the build only when explicitly requested": "if ($RunBuild)" in preflight_source and "& $BuildScript -UnrealEngineRoot $UnrealEngineRoot -Configuration Development" in preflight_source,
}
failed_preflight = [name for name, passed in preflight_checks.items() if not passed]
for name, passed in preflight_checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed_preflight:
    raise SystemExit("Windows build preflight checks failed: " + "; ".join(failed_preflight))


player_source = read("Private/WorkshopPlayerCharacter.cpp")
if '#include "Math/RotationMatrix.h"' not in player_source:
    raise SystemExit("Player character must include Math/RotationMatrix.h explicitly")
print("PASS: player character includes the rotation matrix declaration")

interaction_source = read("Private/WorkshopInteractionComponent.cpp")
interaction_checks = {
    "interaction trace uses the visibility channel and ignores its owner": "ECC_Visibility" in interaction_source and "FCollisionQueryParams Params" in interaction_source and "false, Owner" in interaction_source,
    "interaction trace forwards the exact hit component to repair targets": "FindInteractable(&HitComponent)" in interaction_source and "InteractWithComponent(Owner, HitComponent)" in interaction_source,
    "non-repair interactables are invoked through the generated interface wrapper": "IWorkshopInteractable::Execute_Interact(Target, Owner)" in interaction_source,
}
failed_interaction = [name for name, passed in interaction_checks.items() if not passed]
for name, passed in interaction_checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed_interaction:
    raise SystemExit("Interaction trace contracts failed: " + "; ".join(failed_interaction))

repair_item_source = read("Private/WorkshopRepairableItem.cpp")
repair_item_checks = {
    "visual repair overlays cannot block interaction traces": all(
        token in repair_item_source for token in (
            "FaultyPartMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision)",
            "ReplacementPartMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision)",
            "RepairedPartMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision)",
        )
    ),
    "four fasteners are independently queryable on the visibility channel": all(
        token in repair_item_source for token in (
            "Fastener->SetCollisionEnabled(ECollisionEnabled::QueryOnly)",
            "Fastener->SetCollisionResponseToAllChannels(ECR_Ignore)",
            "Fastener->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block)",
        )
    ),
    "fastener progress is persisted before the local removed-state flag is set": (
        repair_item_source.index("Economy->MarkFastenerRemoved(FastenerIndex)")
        < repair_item_source.index("bFastenerRemoved[FastenerIndex] = true")
    ),
}
failed_repair_item = [name for name, passed in repair_item_checks.items() if not passed]
for name, passed in repair_item_checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed_repair_item:
    raise SystemExit("Repairable item contracts failed: " + "; ".join(failed_repair_item))
print(f"PASS: interaction and repair targeting ({len(interaction_checks) + len(repair_item_checks)} contracts)")

economy_source = read("Private/WorkshopEconomyComponent.cpp")
economy_header = read("Public/WorkshopEconomyComponent.h")
save_header = read("Public/WorkshopSaveGame.h")
economy_checks = {
    "save format has an explicit current version": "CurrentSaveVersion = 1" in economy_header and "int32 SaveVersion = 0;" in save_header,
    "save data includes balance, active order, stable item IDs, repair stage and fastener mask": all(
        token in save_header for token in (
            "int32 Balance", "bool bHasActiveJob", "FName ActiveJobItemId",
            "CompletedRepairItemIds", "int32 RepairStep", "int32 RemovedFastenerMask",
        )
    ),
    "save data includes both upgrade levels": "int32 ToolQualityLevel" in save_header and "int32 WorkshopExpansionLevel" in save_header,
    "unreadable or unsupported saves block starter-save overwrite": all(
        token in economy_source for token in (
            "bSaveLoadBlocked = true",
            "Preserving the existing save without writing starter progress",
            "if (bSaveLoadBlocked)",
        )
    ),
    "current-format active orders without item IDs are rejected": (
        "SaveObject->SaveVersion == 0" in economy_source
        and "Discarding current-format workshop order with a missing repair item ID." in economy_source
        and 'ActiveJobItemId = FName(TEXT("Toolbox"))' in economy_source
    ),
    "loaded fastener masks are range-checked before restoration": (
        "SavedFastenerMask < 0 || (SavedFastenerMask & ~0x0F) != 0" in economy_source
        and "RemovedFastenerMask = SavedFastenerMask;" in economy_source
    ),
    "fastener updates roll back when disk persistence fails": (
        "const int32 PreviousMask = RemovedFastenerMask;" in economy_source
        and "RemovedFastenerMask |= Bit;" in economy_source
        and "RemovedFastenerMask = PreviousMask;" in economy_source
    ),
    "order acceptance rolls back state when persistence fails": (
        "const FName PreviousItemId = ActiveJobItemId;" in economy_source
        and "ActiveJobItemId = PreviousItemId;" in economy_source
    ),
    "upgrade purchases roll back both balance and level when persistence fails": (
        "const int32 PreviousBalance = Balance;" in economy_source
        and "const int32 PreviousLevel = *Level;" in economy_source
        and "Balance = PreviousBalance;" in economy_source
        and "*Level = PreviousLevel;" in economy_source
    ),
    "completed jobs restore prior state if the completion save fails": (
        "const TArray<FName> PreviousCompletedItems = CompletedRepairItemIds;" in economy_source
        and "CompletedRepairItemIds = PreviousCompletedItems;" in economy_source
        and "EarnedAmount = 0;" in economy_source
    ),
}
failed_economy = [name for name, passed in economy_checks.items() if not passed]
for name, passed in economy_checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed_economy:
    raise SystemExit("Save and progression contracts failed: " + "; ".join(failed_economy))
print(f"PASS: save and progression integrity ({len(economy_checks)} contracts)")

engine_config = ROOT / "Config" / "DefaultEngine.ini"
if not engine_config.is_file():
    raise SystemExit("Missing Unreal engine configuration: " + str(engine_config))
engine_source = engine_config.read_text(encoding="utf-8")
engine_checks = {
    "Workshop is the editor startup map": "EditorStartupMap=/Game/Maps/Workshop" in engine_source,
    "Workshop is the game default map": "GameDefaultMap=/Game/Maps/Workshop" in engine_source,
    "WorkshopGameMode is the default game mode": "GlobalDefaultGameMode=/Script/WorkshopTycoon.WorkshopGameMode" in engine_source,
}
failed_engine = [name for name, passed in engine_checks.items() if not passed]
for name, passed in engine_checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed_engine:
    raise SystemExit("Unreal engine configuration checks failed: " + "; ".join(failed_engine))

project = ROOT / "WorkshopTycoon.uproject"
descriptor = json.loads(project.read_text(encoding="utf-8"))
assert descriptor.get("EngineAssociation") == "5.4"
assert any(module.get("Name") == "WorkshopTycoon" for module in descriptor.get("Modules", []))
print(f"PASS: Unreal project descriptor ({len(checks)} source contracts)")

# Cross-check the Unreal module descriptor, module rules, editor tooling, and map pipeline.
module_rules = ROOT / "Source" / "WorkshopTycoon" / "WorkshopTycoon.Build.cs"
if not module_rules.is_file():
    raise SystemExit("Missing Unreal module rules: " + str(module_rules))
module_rules_source = module_rules.read_text(encoding="utf-8")
module_checks = {
    "module rules declare the WorkshopTycoon module": "public class WorkshopTycoon : ModuleRules" in module_rules_source,
    "module rules include required Unreal runtime dependencies": all(
        '"' + dependency + '"' in module_rules_source
        for dependency in ("Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "UMG")
    ),
    "module rules include Slate dependencies used by native UI": '"Slate"' in module_rules_source and '"SlateCore"' in module_rules_source,
    "project descriptor enables the Python editor script plugin": any(
        plugin.get("Name") == "PythonScriptPlugin" and plugin.get("Enabled") is True
        for plugin in descriptor.get("Plugins", [])
    ),
    "project descriptor enables editor scripting utilities": any(
        plugin.get("Name") == "EditorScriptingUtilities" and plugin.get("Enabled") is True
        for plugin in descriptor.get("Plugins", [])
    ),
    "project descriptor and editor target agree on the runtime module": any(
        module.get("Name") == "WorkshopTycoon" and module.get("Type") == "Runtime"
        for module in descriptor.get("Modules", [])
    ) and 'ExtraModuleNames.Add("WorkshopTycoon");' in editor_target_source,
    "map generator output matches both configured startup maps": 'LEVEL_PATH = "/Game/Maps/Workshop"' in generator_source
        and "EditorStartupMap=/Game/Maps/Workshop" in engine_source
        and "GameDefaultMap=/Game/Maps/Workshop" in engine_source,
    "packaging preflight checks the exact generated workshop map asset path": "Workshop.umap" in build_script_source and "Content" in build_script_source and 'LEVEL_PATH = "/Game/Maps/Workshop"' in generator_source,
    "generated workshop map path matches the Windows packaging preflight": 'LEVEL_PATH = "/Game/Maps/Workshop"' in generator_source and "Workshop.umap" in build_script_source and "save_current_level()" in generator_source and "Could not save generated level" in generator_source,
}
failed_module = [name for name, passed in module_checks.items() if not passed]
for name, passed in module_checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed_module:
    raise SystemExit("Unreal module and map pipeline checks failed: " + "; ".join(failed_module))
print(f"PASS: Unreal module and map pipeline ({len(module_checks)} contracts)")

generator_folder_checks = {
    "map generator creates /Game/Maps before creating the level": (
        'map_directory = "/Game/Maps"' in generator_source
        and "EditorAssetLibrary.does_directory_exist(map_directory)" in generator_source
        and "EditorAssetLibrary.make_directory(map_directory)" in generator_source
    ),
    "mocked generator test covers map-folder creation": (
        "class EditorAssetLibrary:" in (ROOT / "Scripts" / "test_map_generator_mock.py").read_text(encoding="utf-8")
        and 'assert EditorAssetLibrary.directories == {"/Game/Maps"}' in (ROOT / "Scripts" / "test_map_generator_mock.py").read_text(encoding="utf-8")
    ),
}
failed_generator_folder = [name for name, passed in generator_folder_checks.items() if not passed]
for name, passed in generator_folder_checks.items():
    print("{}: {}".format("PASS" if passed else "FAIL", name))
if failed_generator_folder:
    raise SystemExit("Map generator folder checks failed: " + "; ".join(failed_generator_folder))
print(f"PASS: map generator folder preparation ({len(generator_folder_checks)} contracts)")

map_wrapper = ROOT / "Scripts" / "generate_workshop_map.ps1"
if not map_wrapper.is_file():
    raise SystemExit("Missing unattended Unreal map generation wrapper: " + str(map_wrapper))
map_wrapper_source = map_wrapper.read_text(encoding="utf-8")
map_wrapper_checks = {
    "map wrapper invokes the Unreal Editor Python commandlet": "-run=pythonscript" in map_wrapper_source and "-script=$generator" in map_wrapper_source,
    "map wrapper runs unattended without Perforce, audio, or rendering": all(token in map_wrapper_source for token in ("-unattended", "-nop4", "-NullRHI", "-NoSound", "-stdout", "-FullStdOutLogOutput")),
    "map wrapper verifies UE 5.4 and both required editor plugins": 'EngineAssociation -ne "5.4"' in map_wrapper_source and all(token in map_wrapper_source for token in ("PythonScriptPlugin", "EditorScriptingUtilities")),
    "map wrapper verifies the generated Workshop.umap exists and is non-trivial": "Workshop.umap" in map_wrapper_source and "Test-Path -LiteralPath $mapFile" in map_wrapper_source and "editorExitCode -ne 0" in map_wrapper_source and "$mapInfo.Length -lt 1024" in map_wrapper_source,
}
failed_map_wrapper = [name for name, passed in map_wrapper_checks.items() if not passed]
for name, passed in map_wrapper_checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed_map_wrapper:
    raise SystemExit("Unreal map generation wrapper checks failed: " + "; ".join(failed_map_wrapper))
print(f"PASS: unattended Unreal map generation wrapper ({len(map_wrapper_checks)} contracts)")

# Validate the Windows preflight so it cannot silently green-light an incompatible host.
preflight_path = ROOT / "Scripts" / "check_windows_build_environment.ps1"
if not preflight_path.is_file():
    raise SystemExit("Missing Windows build preflight script: " + str(preflight_path))
preflight_source = preflight_path.read_text(encoding="utf-8")
preflight_checks = {
    "preflight validates the installed engine's actual Build.version as UE 5.4": all(token in preflight_source for token in ("Build.version", "ConvertFrom-Json", "MajorVersion -eq 5", "MinorVersion -eq 4")),
    "preflight loads and validates the project descriptor before reading enabled plugins": all(token in preflight_source for token in ("$projectDescriptor = $null", "Project descriptor is valid JSON and targets UE 5.4", "Get-Content -LiteralPath $ProjectFile -Raw | ConvertFrom-Json", "if ($projectDescriptor)")) and preflight_source.index("$projectDescriptor = $null") < preflight_source.index("$enabledPlugins = @()"),
    "preflight requires Unreal editor, build, and packaging executables": all(token in preflight_source for token in ("UnrealEditor.exe", "Build.bat", "RunUAT.bat")),
    "preflight checks for a real MSVC x64 compiler and Windows SDK": all(token in preflight_source for token in ("vswhere.exe", "MSVC", "Hostx64", "Windows Kits")),
    "preflight accepts either a generated map or the complete map-generation pipeline": all(token in preflight_source for token in ("Workshop.umap", "generate_workshop_map.ps1", "generate_starter_workshop.py", "$mapPipelineReady")),
    "preflight enforces the recommended 50 GB free-space threshold": "free space (recommended >= 50 GB)" in preflight_source and "$freeGb -ge 50" in preflight_source,
    "preflight writes a machine-readable report before deciding readiness": all(token in preflight_source for token in ("ConvertTo-Json -Depth 5", "Ready = ($failed.Count -eq 0)", "Set-Content -Path $ReportPath")),
    "preflight never starts a build unless explicitly requested": "if ($RunBuild)" in preflight_source and "Environment checks passed. Re-run with -RunBuild" in preflight_source,
}
failed_preflight = [name for name, passed in preflight_checks.items() if not passed]
for name, passed in preflight_checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed_preflight:
    raise SystemExit("Windows build preflight contracts failed: " + "; ".join(failed_preflight))
print(f"PASS: Windows build preflight ({len(preflight_checks)} contracts)")


# Validate the cloud build connector configuration and report the remaining asset gate.
mcp_config_path = ROOT / ".mcp.json"
if not mcp_config_path.is_file():
    raise SystemExit("Missing MCP configuration: " + str(mcp_config_path))
mcp_config = json.loads(mcp_config_path.read_text(encoding="utf-8"))
mcp_servers = mcp_config.get("mcpServers", {})
buildpixel_config = mcp_servers.get("buildpixel", {})
buildpixel_args = buildpixel_config.get("args", [])
buildpixel_checks = {
    "Buildpixel MCP uses the official Streampixel CLI package": buildpixel_config.get("type") == "stdio"
        and buildpixel_config.get("command") == "npx"
        and "-y" in buildpixel_args
        and "@streampixel/cli" in buildpixel_args,
    "Buildpixel MCP exposes only account and build tools": (
        buildpixel_args[buildpixel_args.index("--tools") + 1] == "account,build"
        if "--tools" in buildpixel_args and buildpixel_args.index("--tools") + 1 < len(buildpixel_args)
        else False
    ),
    "Firecrawl MCP keeps its OAuth endpoint and keyless tool allowlist": (
        mcp_servers.get("firecrawl", {}).get("type") == "http"
        and mcp_servers.get("firecrawl", {}).get("url") == "https://mcp.firecrawl.dev/v2/mcp-oauth"
        and set(mcp_servers.get("firecrawl", {}).get("tools", [])) == {
            "firecrawl_search", "firecrawl_scrape", "firecrawl_parse"
        }
    ),
}
failed_buildpixel = [name for name, passed in buildpixel_checks.items() if not passed]
for name, passed in buildpixel_checks.items():
    print(f"{'PASS' if passed else 'FAIL'}: {name}")
if failed_buildpixel:
    raise SystemExit("Cloud connector configuration checks failed: " + "; ".join(failed_buildpixel))

gitignore_path = ROOT / ".gitignore"
if not gitignore_path.is_file():
    raise SystemExit("Missing project .gitignore: " + str(gitignore_path))
gitignore_source = gitignore_path.read_text(encoding="utf-8")
map_tracking_checks = {
    "generated Workshop.umap is explicitly re-included after the global Unreal map ignore": "!Content/Maps/Workshop.umap" in gitignore_source,
    "parent Content and Maps directories are re-included so Git can track the generated level": "!Content/" in gitignore_source and "!Content/Maps/" in gitignore_source,
}
failed_map_tracking = [name for name, passed in map_tracking_checks.items() if not passed]
for name, passed in map_tracking_checks.items():
    print("{}: {}".format("PASS" if passed else "FAIL", name))
if failed_map_tracking:
    raise SystemExit("Generated map source-control checks failed: " + "; ".join(failed_map_tracking))

# Check Git's actual ignore resolution, not just the presence of exception text.
git_ignore_check = subprocess.run(
    ["git", "check-ignore", "--no-index", "-q", "Content/Maps/Workshop.umap"],
    cwd=ROOT,
    capture_output=True,
    text=True,
)
if git_ignore_check.returncode == 0:
    raise SystemExit("Generated Workshop.umap is still ignored by Git")
if git_ignore_check.returncode != 1:
    raise SystemExit(
        "Could not verify generated map Git tracking: "
        + (git_ignore_check.stderr.strip() or "git check-ignore returned " + str(git_ignore_check.returncode))
    )
print("PASS: Git confirms the generated Workshop.umap path is not ignored")

workshop_map = ROOT / "Content" / "Maps" / "Workshop.umap"
if workshop_map.is_file() and workshop_map.stat().st_size >= 1024:
    print(f"PASS: generated Workshop.umap exists ({workshop_map.stat().st_size} bytes)")
else:
    print("BLOCKER: Content/Maps/Workshop.umap is absent or unexpectedly small;")
    print("         run Scripts/generate_workshop_map.ps1 in Unreal Engine 5.4 before any cook/package build.")
print(f"PASS: cloud connector configuration ({len(buildpixel_checks)} contracts)")
