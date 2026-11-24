/*
	MIT License

	Copyright (c) 2020 Oleksiy Ryabchun

	Permission is hereby granted, free of charge, to any person obtaining a copy
	of this software and associated documentation files (the "Software"), to deal
	in the Software without restriction, including without limitation the rights
	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
	copies of the Software, and to permit persons to whom the Software is
	furnished to do so, subject to the following conditions:

	The above copyright notice and this permission notice shall be included in all
	copies or substantial portions of the Software.

	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
	SOFTWARE.
*/

#pragma once

namespace Hooks
{
	struct LOCK {
		DWORD unk_0;
		DWORD unk_1;
		LONG flags;
		DWORD unk_3;
	};

	typedef DWORD*(__stdcall* BEGINLOCK)(LOCK*);
	typedef VOID(__thiscall* ENDLOCK)(LOCK*, DWORD);
	typedef BOOL(__stdcall* PRINTSTRING)(StringObject*, const CHAR*, CHAR*);
	typedef CHAR*(__thiscall* COPYSTRING)(StringObject*, const CHAR*, DWORD);

	//======================================================================= 

	#define BINKCOPYALL           0x80000000L
	#define BINKFILEHANDLE        0x00800000L
 
	#define BINKSURFACEP8 0
	#define BINKSURFACE24 1
	#define BINKSURFACE24R 2
	#define BINKSURFACE32 3
	#define BINKSURFACE32R 4
	#define BINKSURFACE32A 5
	#define BINKSURFACE32RA 6
	#define BINKSURFACE4444 7
	#define BINKSURFACE5551 8
	#define BINKSURFACE555 9
	#define BINKSURFACE565 10
	#define BINKSURFACE655 11
	#define BINKSURFACE664 12
	#define BINKSURFACEYUY2 13
	#define BINKSURFACEUYVY 14
	#define BINKSURFACEYV12 15
	#define BINKSURFACEMASK 15

	struct AddressSpaceV1 {
		VERSION version_major;
		VERSION version_minor;

		DWORD check;

		DWORD scroll_speed;
		DWORD scroll_nop;
		DWORD scroll_hook;
		DWORD scroll_key_hook;

		DWORD random_nop;

		DWORD res_mode_1;
		DWORD res_mode_2;
		DWORD res_linelist_hook;

		DWORD res_CreateDialog;
		DWORD res_CreateIsoDialog;

		DWORD res_LoadImage;
		DWORD res_StartDecodeImage;
		DWORD res_EndDecodeImage;

		DWORD dlg_Create;
		DWORD dlg_Delete;

		DWORD interlockFix;
		DWORD mouse_pos_fix;
		DWORD anim_create;
		DWORD anim_release;
		DWORD no_cd;

		DWORD async_mid;
		DWORD async_battle;
	};

	struct AddressSpaceV2 {
		VERSION version;
		VERSION version_major;
		VERSION version_minor;
		
		DWORD check;
		DWORD bitmaskFix;
		DWORD random_nop;

		DWORD memory_1;
		DWORD memory_2;
		DWORD memory_3;
		DWORD memory_4;
		DWORD memory_5;
		DWORD memory_6;

		DWORD pixel;
		DWORD fillColor;
		DWORD minimapGround;
		DWORD minimapObjects;
		DWORD clearGround;
		DWORD mapGround;

		DWORD waterBorders;
		DWORD symbol;
		DWORD faces;
		DWORD buildings;
		DWORD horLine;
		DWORD verLine;

		DWORD line_1;
		DWORD line_2;
		DWORD unknown_1;
		DWORD unknown_2;

		DWORD res_hook;
		DWORD res_back;
		DWORD border_nop;
		DWORD border_hook;

		DWORD blit_size;
		DWORD blit_patch_1;
		DWORD blit_patch_2;
		DWORD mini_rect_jmp;
		DWORD mini_rect_patch;
		DWORD right_curve;
		DWORD minimap_fill;

		DWORD maxSize_1;
		DWORD maxSize_2;
		DWORD maxSize_3;

		DWORD png_create_read_struct;
		DWORD png_create_info_struct;
		DWORD png_set_read_fn;
		DWORD png_destroy_read_struct;
		DWORD png_read_info;
		DWORD png_read_image;

		DWORD png_create_write_struct;
		DWORD png_set_write_fn;
		DWORD png_destroy_write_struct;
		DWORD png_write_info;
		DWORD png_write_image;
		DWORD png_write_end;
		DWORD png_set_filter;
		DWORD png_set_IHDR;

		DWORD trans_npc;
		DWORD trans_check;
		DWORD trans_out;
		DWORD trans_in;

		DWORD scroll_speed;
		DWORD scroll_check;
		DWORD scroll_nop_1;
		DWORD scroll_nop_2;
		DWORD scroll_hook;
		DWORD scroll_key_hook;

		DWORD dblclick_hook;

		DWORD btlClass;
		DWORD btlCentrBack;
		DWORD btlCentrUnits;
		DWORD btlReverseGroup;
		DWORD btlMouseCheck;
		DWORD btlSwapGroup;
		DWORD btlGroupsActive;
		DWORD btlInitGroups1_1;
		DWORD btlInitGroups1_2;
		DWORD btlInitGroups1_3;
		DWORD btlInitGroups2_1;
		DWORD btlInitGroups2_2;
		DWORD btlInitGroups2_3;
		DWORD btlImgIndices;
		DWORD btnItemsUseFix;
		DWORD btlDialog_1;
		DWORD btlDialog_2;
		DWORD btlFileGetStr;

		DWORD btlLoadBack_1;
		DWORD btlLoadBack_2;
		DWORD btlLoadBack_3;

		DWORD pkg_size;
		DWORD pkg_load;
		DWORD pkg_sub;
		DWORD pkg_entry_load;
		DWORD pkg_entry_sub;

		DWORD waitClass;
		DWORD waitHook;
		DWORD waitLoadCursor;
		DWORD waitShowCursor;

		DWORD debugPosition;
		DWORD msgIconPosition;
		DWORD msgTextPosition;
		DWORD msgTimeHook;

		DWORD print_text;
		DWORD print_init;
		DWORD print_deinit;

		DWORD ai_list_hook_1;
		DWORD ai_list_hook_2;
		DWORD ai_list_get_type;

		DWORD summoner_fix;

		DWORD lock_begin;
		DWORD lock_end;
		DWORD lock_begin_2;
		DWORD lock_end_2;
		DWORD interlockFix;

		DWORD iso_view_interface;
		DWORD iso_view_info_interface;
		DWORD iso_view_events_interface;
		DWORD iso_view_map_interface;
		DWORD radio_objects_interface;
		DWORD radio_objects_create;

		DWORD mouse_mid_button;
		DWORD mouse_allow_flag;
		DWORD map_center_get;
		DWORD map_center_set;

		DWORD mouse_pos_fix;
		DWORD mouse_pos_nop_1;
		DWORD mouse_pos_nop_2;

		DWORD startAiTurn;
		DWORD endAiTurn;

		DWORD speed_anim;
		DWORD speed_map;

		DWORD async_spell;
		DWORD async_death;
		DWORD async_ruin;

		DWORD sphere_x;
		DWORD sphere_y;

		DWORD resources_set;
		DWORD resources_nop;
		DWORD resources_hook;

		DWORD banners_set;
		DWORD banners_nop;
		DWORD banners_hook;
		DWORD banners_owner_trigger;

		DWORD locale_fix_1;
		DWORD locale_fix_2;

		DWORD scene_sort_hook;
		DWORD scene_print_edit_hook;
		DWORD scene_print_delete_hook;

		DWORD str_copy;
		DWORD str_print;

		DWORD no_cd;
		DWORD clouds_hook;
		DWORD clouds_init;
		DWORD clouds_check;

		DWORD battle_save;
		DWORD battle_save_app;
		DWORD battle_save_app_net;
		DWORD battle_save_app_host;
		DWORD battle_save_phase;
		DWORD battle_save_phase_ready;
		DWORD battle_save_move;
		DWORD save_notice_jump;

		DWORD save_list_sort;
		DWORD load_list_sort;

		DWORD item_drop;
		DWORD item_msgbox;
		DWORD item_sell_handler;
		DWORD item_buy_handler;
		DWORD item_empty_id;
		DWORD item_ext_type;

		DWORD shift_send;
		DWORD shift_exchange;
		DWORD shift_inventory;

		DWORD trans_menu;
		DWORD trans_race_next;
		DWORD trans_race_prev;

		DWORD turn_center_capital;
		DWORD turn_center_stack;
		DWORD turn_center_object;
		DWORD turn_terrain_scroll;

		DWORD item_press;
		DWORD item_find_toggle;
		DWORD item_press_toggle;
		DWORD item_object_map;
		DWORD item_inventory;
		DWORD item_sell_name;
		DWORD item_sell_gold;

		DWORD sound_get;
		DWORD sound_play;
		DWORD sound_holder_free;
		DWORD sound_result_free;

		DWORD battle_load;
		DWORD battle_save_continue;

		DWORD volume_resize_fx;
		DWORD volume_resize_music;
		DWORD volume_resize_ackno;
		DWORD volume_items_fx;
		DWORD volume_items_music;
		DWORD volume_items_ackno;
		DWORD volume_range;

		DWORD trans_race_done;

		DWORD turn_order_viewer;
		DWORD turn_order_status;
		DWORD turn_order_attacker;
		DWORD turn_order_impl;
		DWORD turn_order_face;
		DWORD turn_order_layer_set;
		DWORD turn_order_layer_remove;
		DWORD turn_order_surface;
		DWORD turn_order_attack;
		DWORD turn_order_hp_max;

		DWORD ai_move_view;
		DWORD ai_move_end_turn;
		DWORD ai_move_step;
		DWORD ai_move_scroll;
		DWORD ai_move_is_player;
		DWORD ai_move_walk_update;
		DWORD ai_move_walk_follow;
		DWORD ai_move_walk_end;
		DWORD ai_move_scroll_create;
		DWORD ai_move_scroll_start;
		DWORD ai_spell_task;
		DWORD ai_spell_caster;
		DWORD ai_spell_vtable;
		DWORD ai_opponent_app;
		DWORD ai_opponent_settings;
		DWORD ai_opponent_speed;
		DWORD ai_spell_task_target;

		DWORD shop_frame_draw;
		DWORD shop_frame_list;
		DWORD shop_frame_load_call;
		DWORD shop_frame_images;

		DWORD walk_step;

		DWORD battle_anim_dispatch;
		DWORD battle_animator;
		DWORD battle_idle_load;

		DWORD map_tile_to_world;

		DWORD ai_stack_task;
		DWORD ai_stack_vtable;
		DWORD ai_local_player;

		DWORD begin_turn_info_state;
		DWORD begin_turn_load_state;
		DWORD begin_turn_vtable;
		DWORD begin_turn_dialog_vtable;
		DWORD begin_turn_ok;

		DWORD income_text_view;
		DWORD income_text_popup;
		DWORD income_text_palette_new;
		DWORD income_text_popup_new;
		DWORD income_bank_gold;
		DWORD income_bank_orange;
		DWORD income_bank_blanc;
		DWORD income_bank_jaune;
		DWORD income_bank_rouge;
		DWORD income_find_text;
		DWORD income_set_text;
		DWORD income_names;
		DWORD income_dialog_name;
		DWORD income_view_capture;
		DWORD income_view_free;
		DWORD income_view_offset;
		DWORD income_popup;
		DWORD income_frame;
		DWORD income_bank_blue;

		DWORD turn_order_text;

		DWORD image_build_still;
		DWORD image_build_anim;
		DWORD image_render_slot;
		DWORD image_render;
		DWORD image_names_slot;
		DWORD image_names;
		DWORD image_store_load_slot;
		DWORD image_store_load;
		DWORD image_store_draw_slot;
		DWORD image_store_draw;
		DWORD image_store_free_slot;
		DWORD image_store_free;
		DWORD image_free_slot;
		DWORD image_free;
		DWORD ground_tile_factory;
		DWORD ground_border_factory;
		DWORD ground_race_code;
		DWORD ground_mask_slot;
		DWORD ground_mask;
		DWORD ground_update_slot;
		DWORD ground_update;
		DWORD face_load;
		DWORD map_key_add;
		DWORD map_key_change;
		DWORD map_trees_layer;
		DWORD map_stacks_layer;
		DWORD batch_texture_search;
		DWORD map_panel_create;
		DWORD save_folder_get;
		DWORD save_folder_save_list1;
		DWORD save_folder_save_list2;
		DWORD save_folder_save_exists;
		DWORD save_folder_load_list1;
		DWORD save_folder_load_list2;
		DWORD save_folder_menu_list;
		DWORD save_folder_make_path;
		DWORD save_folder_save_create;
		DWORD save_folder_load_create;
		DWORD save_folder_menu_refill;
		DWORD save_folder_save_build;
		DWORD save_folder_assign;
		DWORD save_folder_dialog;
		DWORD save_folder_menu_dialog;
		DWORD save_folder_find_button;
		DWORD save_folder_find_edit;
		DWORD save_folder_find_list;
		DWORD save_folder_edit_set;
		DWORD save_folder_list_count;
		DWORD save_folder_list_index;
		DWORD save_folder_save_select;
		DWORD save_folder_load_select;
		DWORD save_folder_alloc;
		DWORD save_folder_file_list;
		DWORD save_folder_file_wrap;
		DWORD save_folder_net_list;
		DWORD save_folder_net_wrap;
		DWORD save_folder_combine;
		DWORD save_folder_object_map;
		DWORD save_folder_scenario_info;
	};

	struct BlendData {
		DWORD* srcData;
		DWORD* dstData;
		DWORD length;
		BYTE* mskData;
	};

	struct BlitObject {
		BYTE isTrueColor;
		VOID* data;
		RECT rect;
		LONG pitch;
		DWORD color;
	};

	struct OffsetLength {
		LONG offset;
		LONG length;
	};

	struct PixObject {
		BYTE exists;
		DWORD color;
	};

	struct AutoSaveInfo
	{
		DWORD turn;
		CHAR scenario[64];
	};

	extern DWORD(__fastcall* Convert565toRGB)(DWORD);

	VOID SanitizeAutoSaveName(CHAR* name);
	BOOL ReadAutoSaveInfo(const CHAR* path, AutoSaveInfo* info);
	INT __stdcall MessageBoxHook(HWND, LPCSTR, LPCSTR, UINT);
	VOID PrintText(CHAR* str);
	VOID SetGameSpeed();
	BOOL ContinueGame(HWND hWnd, const CHAR* pattern);

	VOID Load();
}
