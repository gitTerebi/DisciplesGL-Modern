#include "StdAfx.h"
#include "Config.h"
#include "CancelPanel.h"

namespace CancelPanel
{
	DWORD sub_CreatePanel;

	VOID __stdcall SetPanel(CHAR* name)
	{
		config.screen.cancelPanel = name && (!StrCompare(name, "DLG_DROP_BAG") || !StrCompare(name, "DLG_STRAT_SPELL"));
	}

	// Discipl2.exe v3.01b 0x004885AD: the map side panel switch creates the named dialog, with the name at [esp+8] of this call
	VOID __declspec(naked) hook_CreatePanel()
	{
		__asm
		{
			push ecx
			push edx
			push dword ptr [esp+0x10]
			call SetPanel
			pop edx
			pop ecx
			jmp sub_CreatePanel
		}
	}

	VOID Load(HOOKER hooker, const Hooks::AddressSpaceV2* hookSpace, DWORD baseOffset)
	{
		if (hookSpace->map_panel_create)
			sub_CreatePanel = RedirectCall(hooker, hookSpace->map_panel_create, hook_CreatePanel);
	}
}
