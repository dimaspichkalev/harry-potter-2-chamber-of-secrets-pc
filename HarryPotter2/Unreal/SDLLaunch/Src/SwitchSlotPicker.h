/*=============================================================================
	SwitchSlotPicker.h: save-slot screen shown before the engine starts.
=============================================================================*/
#pragma once

struct FSwitchSlotChoice
{
	int Slot = 0;
	// Load Save0.usa from the slot; otherwise start a new game in it.
	bool Continue = false;
	// The application is closing (HOME -> Close) while the screen was up.
	bool Quit = false;
};

// Shows NumSlots slots kept as <SaveRoot>/Slot<N> on the default window,
// using libnx's framebuffer, and releases the window before returning so
// SDL can create its GL surface on it. Starting a new game in a used slot
// moves that slot to Slot<N>.bak first. Returns false when the screen
// cannot be shown (no font, no framebuffer); the caller keeps its default.
bool SwitchRunSlotPicker( const char* SaveRoot, int NumSlots, FSwitchSlotChoice& Out );
