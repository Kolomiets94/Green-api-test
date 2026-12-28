#include "WorkshopGameMode.h"
#include "WorkshopPlayerCharacter.h"

AWorkshopGameMode::AWorkshopGameMode()
{
    DefaultPawnClass = AWorkshopPlayerCharacter::StaticClass();
}
