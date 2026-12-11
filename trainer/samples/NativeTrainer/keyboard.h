/*
		THIS FILE IS A PART OF RDR 2 SCRIPT HOOK SDK
					http://dev-c.com
				(C) Alexander Blade 2019
*/

#pragma once

#include <windows.h>

void OnKeyboardMessage(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow);

bool IsKeyDown(DWORD key);
// Returns true once for each fresh key-down event (auto-repeat is ignored).
bool IsKeyJustDown(DWORD key, bool exclusive = true);
bool IsKeyDownLong(DWORD key);
bool IsKeyJustUp(DWORD key, bool exclusive = true);
void ResetKeyState(DWORD key);