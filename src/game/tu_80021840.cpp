// The unit opens with a stub free function, called by game_root_80134C04 (a screen
// mode query: the caller compares the result with 0, 1 and 2). The rest of
// the unit is the standard game __sinit and its nine JASMemPool destructors,
// which come from game/GameAudio.h.

#include "game/GameAudio.h"
#include "JSystem/JAudio/JAUSectionHeap.h"
#include "JSystem/JAudio/System/JASAudioThread.h"
#include "JSystem/JAudio/System/JASBankTable.h"

// This object is linked first, so the linker kept its weak copies of the JAudio
// singletons' instance pointers (0x8053A280); the JAudio objects that define
// them have none left. JAUSectionHeap.h defines the first three this way. The
// original probably got the others from its sound header too.
createJASInstance(JAUSoundInfo);
createJASInstance(JAIStreamMgr);
createJASInstance(JAISoundInfo);
createJASInstance(JAISeqMgr);
createJASInstance(JAISeMgr);
createJASInstance(JAISoundStarter);
createJASInstance(JASDefaultBankTable);
createJASInstance(JASAudioThread);

s32 fn_80021840() {
    return 0;
}
