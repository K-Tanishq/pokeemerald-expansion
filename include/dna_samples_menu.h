#ifndef GUARD_DNA_SAMPLES_MENU_H
#define GUARD_DNA_SAMPLES_MENU_H

// DNA Samples collection screen: overall progress, Renown, the four Renown classes, the
// species list of a selected class and the details view of a discovered species. It only
// reads the existing DNA Samples and Renown data.
//
// Phase C opens it from the Start Menu after the usual fade and
// CleanupOverworldWindowsAndTilemaps():
//     SetMainCallback2(CB2_DnaSamplesMenu);
// B from species details returns to the same species list; B from a species list returns
// to the class list; B from the class list and START fade out and return with
// CB2_ReturnToFieldFadeFromBlack.
void CB2_DnaSamplesMenu(void);

#endif // GUARD_DNA_SAMPLES_MENU_H
