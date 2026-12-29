// The unit opens with a stub free function, called by game_root_80134C04 (a screen
// mode query: the caller compares the result with 0, 1 and 2). The rest of
// the unit is the standard game __sinit and its nine JASMemPool destructors,
// which come from game/GameAudio.h.
//
// G4SP01 (EU/PAL) returns 1 here instead of USA/JPN's 0 - a real PAL-vs-NTSC
// screen mode difference, not a porting artifact (confirmed via tools/fdiff.py:
// the only instruction difference is this function's `li r3, 0x1` vs `li r3, 0x0`).
//
// FSA_VERSION is always defined on the command line (configure.py), so it
// doesn't need an #include; this file can't include global.h for the named
// FSA_VERSION_PAL constant because it collides with an ARRAY_SIZE macro
// already defined via game/GameAudio.h's include chain. 2 is
// FSA_VERSION_PAL (global.h).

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
#if FSA_VERSION == 2  // FSA_VERSION_PAL
    return 1;
#else
    return 0;
#endif
}
