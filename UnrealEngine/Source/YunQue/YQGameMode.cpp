#include "YQGameMode.h"
#include "YQExplorer.h"

AYQGameMode::AYQGameMode()
{
    DefaultPawnClass=AYQExplorer::StaticClass();
    HUDClass=nullptr;
    bStartPlayersAsSpectators=false;
}
