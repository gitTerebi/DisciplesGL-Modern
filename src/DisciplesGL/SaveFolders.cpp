#include "StdAfx.h"
#include "Config.h"
#include "PngLib.h"
#include "TurnArt.h"
#include "TextReplace.h"
#include "Twin.h"
#include "SaveFolders.h"

#define f(a) (a + baseOffset)

namespace SaveFolders
{
	#define FOLDER_LIMIT 256
	#define FOLDER_NAME 64
	#define FIELD_HEIGHT 26
	#define EDGE 4
	#define ARROW 18
	#define GAP 6
	#define VTABLE_SLOTS 64
	#define ROOT_LABEL "[Home]"
	#define ELLIPSIS "..."
	#define ART_RECORDS 1024
	#define ART_RECORD_TAG 0x4352514D
	#define ART_NAME_ENTRY 260

	enum ScreenKind { ScreenNone, ScreenSave, ScreenLoad, ScreenMenu };

	struct Surface {
		DWORD* imageVtbl;
		DWORD* textureVtbl;
		DWORD surface[6];
		POINT size;
		BYTE dirty;
	};

	struct ScreenHook {
		DWORD* original;
		DWORD vtbl[VTABLE_SLOTS + 1];
	};

	struct {
		TurnArt::Piece marble, top, bottom, side, down, up;
		BOOL tried, ready;
	} art;

	DWORD sub_GetFolder, sub_MakePathImport;
	DWORD sub_SaveCreate, sub_LoadCreate, sub_MenuRefill;
	DWORD sub_SaveBuild, sub_Assign, sub_Dialog, sub_MenuDialog, sub_FindButton, sub_FindEdit, sub_FindList, sub_EditSet, sub_ListCount, sub_ListIndex, sub_SaveSelect, sub_LoadSelect;
	DWORD sub_Alloc, sub_FileList, sub_FileWrap, sub_NetList, sub_NetWrap, sub_Combine;
	DWORD sub_App, sub_ObjectMap, sub_ScenarioInfo;
	DWORD sub_ImageSurface, sub_SurfaceDestructor, sub_FormattedText;
	DWORD surfaceImageVtbl[12], surfaceTextureVtbl[4];
	DWORD textPtr[2];
	DWORD* text;
	LONG lineHeight;

	CHAR saveRoot[MAX_PATH];
	BOOL rootTrail;
	CHAR folderPath[MAX_PATH];
	CHAR currentFolder[FOLDER_NAME];
	CHAR writeFolder[FOLDER_NAME];
	CHAR folders[FOLDER_LIMIT][FOLDER_NAME];
	LONG folderCount;

	DWORD* opening;
	ScreenKind openingKind;
	BOOL menuListed;

	struct {
		DWORD* screen;
		ScreenKind kind;
		RECT field;
		RECT list;
		LONG listBottom;
		LONG rows;
		LONG scroll;
		BOOL open;
		BOOL swallowUp;
		Surface* fieldImage;
		Surface* listImage;
	} active;

	LONG ItemCount()
	{
		return folderCount + 1;
	}

	const CHAR* ItemLabel(LONG item)
	{
		return item ? folders[item - 1] : ROOT_LABEL;
	}

	LONG CurrentItem()
	{
		for (LONG i = 0; i < folderCount; ++i)
			if (!StrCompareInsensitive(folders[i], currentFolder))
				return i + 1;

		return 0;
	}

	BOOL IsPinnedName(const CHAR* name)
	{
		return !StrCompareInsensitive(name, "AutoSave") || !StrCompareInsensitive(name, "QuickSave") || !StrCompareInsensitive(name, "BattleSave");
	}

	VOID SetRoot(const CHAR* root)
	{
		DWORD length = StrLength(root);
		if (!length || length >= MAX_PATH - FOLDER_NAME - 2)
			return;

		StrCopy(saveRoot, root);
		rootTrail = root[length - 1] == '\\' || root[length - 1] == '/';
		if (!rootTrail)
			StrCat(saveRoot, "\\");
	}

	BOOL FolderExists(const CHAR* name)
	{
		CHAR path[MAX_PATH];
		StrPrint(path, "%s%s", saveRoot, name);
		DWORD attributes = GetFileAttributes(path);
		return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
	}

	VOID AddFolder(const CHAR* name)
	{
		if (folderCount >= FOLDER_LIMIT || StrLength(name) >= FOLDER_NAME)
			return;

		LONG at = folderCount;
		while (at > 0 && StrCompareInsensitive(folders[at - 1], name) > 0)
		{
			StrCopy(folders[at], folders[at - 1]);
			--at;
		}

		StrCopy(folders[at], name);
		++folderCount;
	}

	VOID ListFolders()
	{
		folderCount = 0;
		CHAR search[MAX_PATH];
		StrPrint(search, "%s*", saveRoot);

		WIN32_FIND_DATA find;
		HANDLE hFind = FindFirstFile(search, &find);
		if (hFind != INVALID_HANDLE_VALUE)
		{
			do
			{
				if ((find.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && StrCompare(find.cFileName, ".") && StrCompare(find.cFileName, ".."))
					AddFolder(find.cFileName);
			} while (FindNextFile(hFind, &find));
			FindClose(hFind);
		}

		if (currentFolder[0] && !CurrentItem())
			AddFolder(currentFolder);
	}

	BOOL MapFolder(CHAR* name)
	{
		BYTE* app = ((BYTE*(*)())sub_App)();
		BYTE* data = app ? *(BYTE**)(app + 8) : NULL;
		BYTE* client = data ? *(BYTE**)(data + 0x28) : NULL;
		DWORD objectMap = client ? ((DWORD(__thiscall*)(BYTE*))sub_ObjectMap)(client + 4) : 0;
		BYTE* info = objectMap ? ((BYTE*(__stdcall*)(DWORD))sub_ScenarioInfo)(objectMap) : NULL;
		if (!info)
			return FALSE;

		const CHAR* scenario = *(const CHAR**)(info + 8);
		name[0] = NULL;
		if (scenario)
		{
			DWORD length = min(StrLength(scenario), FOLDER_NAME - 1);
			MemoryCopy(name, scenario, length);
			name[length] = NULL;
			Hooks::SanitizeAutoSaveName(name);
		}

		if (!name[0])
			StrCopy(name, "AutoSave");

		return TRUE;
	}

	VOID Preselect(ScreenKind kind)
	{
		currentFolder[0] = NULL;
		CHAR name[FOLDER_NAME];
		if (MapFolder(name) && (kind == ScreenSave || FolderExists(name)))
			StrCopy(currentFolder, name);

		if (kind == ScreenSave)
			StrCopy(writeFolder, currentFolder);
	}

	CHAR* FolderPath(CHAR* root)
	{
		if (!currentFolder[0])
			return root;

		StrPrint(folderPath, "%s%s%s", saveRoot, currentFolder, rootTrail ? "\\" : "");
		return folderPath;
	}

	CHAR* __fastcall GetFolder(DWORD settings)
	{
		CHAR* root = ((CHAR*(__thiscall*)(DWORD))sub_GetFolder)(settings);
		SetRoot(root);

		if (opening)
		{
			Preselect(openingKind);
			opening = NULL;
		}

		return FolderPath(root);
	}

	CHAR* __fastcall GetMenuFolder(DWORD settings)
	{
		menuListed = TRUE;
		return GetFolder(settings);
	}

	VOID __cdecl MakeSavePath(CHAR* path, const CHAR* drive, const CHAR* dir, const CHAR* fname, const CHAR* ext)
	{
		typedef VOID(__cdecl* MAKEPATH)(CHAR*, const CHAR*, const CHAR*, const CHAR*, const CHAR*);
		MAKEPATH makePath = *(MAKEPATH*)sub_MakePathImport;

		DWORD length = dir ? StrLength(dir) : 0;
		if (writeFolder[0] && fname && !IsPinnedName(fname) && length && length + StrLength(writeFolder) + 2 < MAX_PATH)
		{
			CHAR folder[MAX_PATH];
			StrPrint(folder, dir[length - 1] == '\\' || dir[length - 1] == '/' ? "%s%s\\" : "%s\\%s\\", dir, writeFolder);
			CreateDirectory(folder, NULL);
			makePath(path, drive, folder, fname, ext);
		}
		else
			makePath(path, drive, dir, fname, ext);
	}

	BOOL ReadAt(HANDLE file, DWORD offset, VOID* buffer, DWORD size)
	{
		DWORD read;
		return SetFilePointer(file, offset, NULL, FILE_BEGIN) == offset && ReadFile(file, buffer, size, &read, NULL) && read == size;
	}

	BYTE* ReadArtPng(HANDLE file, const DWORD* records, DWORD count, const BYTE* names, DWORD entries, const CHAR* name, DWORD* size)
	{
		for (DWORD j = 0; j < entries; ++j)
		{
			const CHAR* entry = (const CHAR*)names + sizeof(DWORD) + j * ART_NAME_ENTRY;
			if (StrCompareInsensitive(entry, name))
				continue;

			DWORD id = *(DWORD*)(entry + ART_NAME_ENTRY - sizeof(DWORD));
			for (DWORD i = 0; i < count; ++i)
			{
				if (records[i * 3] != id)
					continue;

				BYTE* data = (BYTE*)MemoryAlloc(records[i * 3 + 2]);
				if (ReadAt(file, records[i * 3 + 1], data, records[i * 3 + 2]))
				{
					*size = records[i * 3 + 2];
					return data;
				}

				MemoryFree(data);
				return NULL;
			}
		}

		return NULL;
	}

	BOOL DecodeArt(BYTE* data, DWORD size, TurnArt::Piece* piece)
	{
		if (size < 33 || data[24] != 8 || data[25] != PNG_COLOR_TYPE_PALETTE || data[28])
			return FALSE;

		BOOL res = FALSE;
		Stream stream = { data, size, 0 };
		png_structp png_ptr = pnglib_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
		png_infop info_ptr = png_ptr ? pnglib_create_info_struct(png_ptr) : NULL;
		if (info_ptr)
		{
			pnglib_set_read_fn(png_ptr, &stream, PngLib::ReadDataFromInputStream);
			pnglib_read_info(png_ptr, info_ptr);

			LONG width = info_ptr->width;
			LONG height = info_ptr->height;
			BYTE* indices = (BYTE*)MemoryAlloc(height * info_ptr->rowbytes);
			BYTE** rows = (BYTE**)MemoryAlloc(height * sizeof(BYTE*));
			for (LONG i = 0; i < height; ++i)
				rows[i] = indices + i * info_ptr->rowbytes;

			pnglib_read_image(png_ptr, rows);
			MemoryFree(rows);

			COLORREF palette[256] = {};
			for (DWORD i = 0; i < (DWORD)info_ptr->num_palette && i < 256; ++i)
				palette[i] = RGB(info_ptr->palette[i].red, info_ptr->palette[i].green, info_ptr->palette[i].blue);

			*piece = { width, height, (COLORREF*)MemoryAlloc(width * height * sizeof(COLORREF)), (BYTE*)MemoryAlloc(width * height) };
			for (LONG y = 0; y < height; ++y)
				for (LONG x = 0; x < width; ++x)
				{
					COLORREF color = palette[indices[y * info_ptr->rowbytes + x]];
					piece->pixels[y * width + x] = color;
					piece->alpha[y * width + x] = !(GetRValue(color) > 200 && GetBValue(color) > 200 && GetGValue(color) < 60);
				}

			MemoryFree(indices);
			res = TRUE;
		}

		if (png_ptr)
			pnglib_destroy_read_struct(&png_ptr, info_ptr ? &info_ptr : NULL, NULL);

		return res;
	}

	BOOL LoadNamedArt(HANDLE file, const DWORD* records, DWORD count, const BYTE* names, DWORD entries, const CHAR* name, TurnArt::Piece* piece)
	{
		DWORD size = 0;
		BYTE* data = ReadArtPng(file, records, count, names, entries, name, &size);
		if (!data)
			return FALSE;

		BOOL res = DecodeArt(data, size, piece);
		MemoryFree(data);
		return res;
	}

	TurnArt::Piece Cut(const TurnArt::Piece* sheet, LONG left, LONG top, LONG width, LONG height)
	{
		TurnArt::Piece res = { width, height, (COLORREF*)MemoryAlloc(width * height * sizeof(COLORREF)), (BYTE*)MemoryAlloc(width * height) };
		for (LONG y = 0; y < height; ++y)
			for (LONG x = 0; x < width; ++x)
			{
				res.pixels[y * width + x] = sheet->pixels[(top + y) * sheet->width + left + x];
				res.alpha[y * width + x] = TRUE;
			}

		return res;
	}

	BOOL LoadArt()
	{
		if (art.tried)
			return art.ready;

		art.tried = TRUE;
		if (!pnglib_create_read_struct || !pnglib_read_image)
			return FALSE;

		CHAR path[MAX_PATH];
		if (!GetModuleFileNameA(NULL, path, MAX_PATH))
			return FALSE;

		CHAR* slash = StrLastChar(path, '\\');
		if (!slash || slash - path + 20 >= MAX_PATH)
			return FALSE;

		StrCopy(slash + 1, "Interf\\Interf.ff");
		HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
		if (file == INVALID_HANDLE_VALUE)
			return FALSE;

		DWORD fileSize = GetFileSize(file, NULL);
		DWORD* records = (DWORD*)MemoryAlloc(ART_RECORDS * 3 * sizeof(DWORD));
		DWORD count = 0;
		DWORD header[7];
		for (DWORD offset = sizeof(header); count < ART_RECORDS && offset + sizeof(header) <= fileSize; offset += sizeof(header) + header[3])
		{
			if (!ReadAt(file, offset, header, sizeof(header)) || header[0] != ART_RECORD_TAG)
				break;

			records[count * 3] = header[2];
			records[count * 3 + 1] = offset + sizeof(header);
			records[count * 3 + 2] = header[3];
			++count;
		}

		TurnArt::Piece sheet = {};
		for (DWORD i = 0; i < count && !art.ready; ++i)
		{
			DWORD entries, size = records[i * 3 + 2];
			if (size < sizeof(DWORD) || (size - sizeof(DWORD)) % ART_NAME_ENTRY
				|| !ReadAt(file, records[i * 3 + 1], &entries, sizeof(DWORD)) || sizeof(DWORD) + entries * ART_NAME_ENTRY != size)
				continue;

			BYTE* names = (BYTE*)MemoryAlloc(size);
			if (ReadAt(file, records[i * 3 + 1], names, size))
			{
				for (DWORD j = 0; j < entries; ++j)
					names[sizeof(DWORD) + j * ART_NAME_ENTRY + ART_NAME_ENTRY - sizeof(DWORD) - 1] = NULL;

				TurnArt::Piece down = {}, up = {};
				if (LoadNamedArt(file, records, count, names, entries, "DLG_SAVE_GAME.PNG", &sheet) && sheet.width >= 326 && sheet.height >= 406
					&& LoadNamedArt(file, records, count, names, entries, "_MENU_ARROW_DOWN_N.PNG", &down)
					&& LoadNamedArt(file, records, count, names, entries, "_MENU_ARROW_UP_N.PNG", &up))
				{
					art.marble = Cut(&sheet, 30, 130, 286, 262);
					art.top = Cut(&sheet, 30, 401, 286, EDGE);
					art.bottom = Cut(&sheet, 30, 397, 286, EDGE);
					art.side = Cut(&sheet, 19, 130, EDGE, 262);
					art.down = TurnArt::Resample(&down, ARROW, ARROW);
					art.up = TurnArt::Resample(&up, ARROW, ARROW);
					art.ready = TRUE;
				}

				TurnArt::Free(&sheet);
				TurnArt::Free(&down);
				TurnArt::Free(&up);
			}

			MemoryFree(names);
		}

		MemoryFree(records);
		CloseHandle(file);
		DebugLog("Save folder art %s", art.ready ? "loaded" : "missing");
		return art.ready;
	}

	LONG Mirror(LONG value, LONG size)
	{
		LONG pos = value % (size * 2);
		return pos < size ? pos : size * 2 - 1 - pos;
	}

	COLORREF Sample(const TurnArt::Piece* piece, LONG x, LONG y)
	{
		return piece->pixels[Mirror(y, piece->height) * piece->width + Mirror(x, piece->width)];
	}

	DWORD PixelColor(COLORREF color, BOOL isTrueColor, const DWORD* masks)
	{
		if (isTrueColor)
			return Hooks::Convert565toRGB(((GetRValue(color) >> 3) << 11) | ((GetGValue(color) >> 2) << 5) | (GetBValue(color) >> 3));

		BYTE channels[] = { GetRValue(color), GetGValue(color), GetBValue(color) };
		DWORD res = 0;
		for (DWORD i = 0; i < 3; ++i)
		{
			DWORD shift = 0, bits = 0;
			while (!(masks[i] >> shift & 1))
				++shift;
			while (masks[i] >> (shift + bits) & 1)
				++bits;

			res |= (DWORD)(channels[i] >> (8 - bits)) << shift;
		}

		return res;
	}

	VOID PutPixel(BYTE* row, LONG x, DWORD bpp, DWORD pix)
	{
		if (bpp == sizeof(DWORD))
			((DWORD*)row)[x] = pix;
		else
			((WORD*)row)[x] = (WORD)pix;
	}

	VOID PaintFrame(BYTE* surface, LONG pitch, LONG width, LONG height, DWORD bpp, BOOL isTrueColor, const DWORD* masks)
	{
		for (LONG y = 0; y < height; ++y)
		{
			BYTE* row = surface + y * pitch;
			for (LONG x = 0; x < width; ++x)
			{
				COLORREF color;
				if (x < EDGE)
					color = Sample(&art.side, x, y);
				else if (x >= width - EDGE)
					color = Sample(&art.side, width - 1 - x, y);
				else if (y < EDGE)
					color = Sample(&art.top, x - EDGE, y);
				else if (y >= height - EDGE)
					color = Sample(&art.bottom, x - EDGE, y - (height - EDGE));
				else
					color = Sample(&art.marble, x - EDGE, y - EDGE);

				PutPixel(row, x, bpp, PixelColor(color, isTrueColor, masks));
			}
		}
	}

	VOID PaintPiece(BYTE* surface, LONG pitch, LONG left, LONG top, const TurnArt::Piece* piece, DWORD bpp, BOOL isTrueColor, const DWORD* masks)
	{
		for (LONG y = 0; y < piece->height; ++y)
			for (LONG x = 0; x < piece->width; ++x)
				if (piece->alpha[y * piece->width + x])
					PutPixel(surface + (top + y) * pitch, left + x, bpp, PixelColor(piece->pixels[y * piece->width + x], isTrueColor, masks));
	}

	BOOL TextReady()
	{
		if (!text)
		{
			((DWORD*(__stdcall*)(DWORD*))sub_FormattedText)(textPtr);
			text = (DWORD*)textPtr[1];
		}

		return text != NULL;
	}

	POINT DrawMarkup(BYTE* data, const CHAR* markup, LONG left, LONG top, LONG right, LONG bottom)
	{
		RECT area = { left, top, right, bottom };
		POINT size = {};
		((POINT*(__thiscall*)(DWORD*, POINT*, BYTE*, const CHAR*, RECT*, DWORD))((DWORD*)*text)[2])(text, &size, data, markup, &area, 1);
		return size;
	}

	VOID DrawLabel(BYTE* data, const CHAR* label, LONG left, LONG top, LONG right, LONG bottom)
	{
		CHAR markup[FOLDER_NAME + 32];
		StrPrint(markup, "\\vC;%s", label);
		DrawMarkup(data, markup, left, top, right, bottom);
	}

	BOOL FitsLine(BYTE* data, const CHAR* label, LONG left, LONG right, LONG height)
	{
		POINT size = DrawMarkup(data, label, left, 0, right, height);
		return size.y <= lineHeight && size.x <= right;
	}

	VOID FitLabel(BYTE* data, const CHAR* label, LONG left, LONG right, LONG height, CHAR* fitted)
	{
		StrCopy(fitted, label);
		if (FitsLine(data, fitted, left, right, height))
			return;

		LONG low = 0, high = (LONG)StrLength(label) - 1;
		while (low < high)
		{
			LONG mid = (low + high + 1) / 2;
			StrPrint(fitted, "%.*s" ELLIPSIS, mid, label);
			if (FitsLine(data, fitted, left, right, height))
				low = mid;
			else
				high = mid - 1;
		}

		while (low && label[low - 1] == ' ')
			--low;
		StrPrint(fitted, "%.*s" ELLIPSIS, low, label);
	}

	VOID __stdcall SurfaceDraw(DWORD* texture, BYTE* data)
	{
		Surface* obj = (Surface*)(texture - 1);

		BOOL isTrueColor = config.bpp32Hooked;
		DWORD bpp = isTrueColor ? sizeof(DWORD) : sizeof(WORD);
		static const DWORD masks565[] = { 0xF800, 0x07E0, 0x001F, 0 };
		DWORD masks16[] = { *(DWORD*)(data + 0x420), *(DWORD*)(data + 0x424), *(DWORD*)(data + 0x428), 0 };
		const DWORD* masks = masks16[0] && masks16[1] && masks16[2] ? masks16 : masks565;

		RECT* area = (RECT*)(data + 0x8);
		LONG pitch = (*(LONG*)(data + 0x18) >> 1) * bpp;
		BYTE* surface = *(BYTE**)(data + 0x4) + area->top * pitch + area->left * bpp;
		LONG width = obj->size.x;
		LONG height = obj->size.y;

		BOOL isList = obj == active.listImage;
		LONG labelLeft = EDGE + 4;
		LONG labelRight = isList ? width - EDGE - (active.rows < ItemCount() ? ARROW + 2 : 4) : width - EDGE - ARROW - 2;
		LONG labels = isList ? active.rows : 1;
		static CHAR fitted[FOLDER_LIMIT + 1][FOLDER_NAME + sizeof(ELLIPSIS)];

		BOOL ready = TextReady();
		if (ready)
		{
			lineHeight = DrawMarkup(data, ROOT_LABEL, 0, 0, width, height).y;
			for (LONG i = 0; i < labels; ++i)
				FitLabel(data, ItemLabel(isList ? active.scroll + i : CurrentItem()), labelLeft, labelRight, height, fitted[i]);
		}

		PaintFrame(surface, pitch, width, height, bpp, isTrueColor, masks);
		if (isList)
		{
			LONG row = CurrentItem() - active.scroll;
			if (row >= 0 && row < active.rows)
			{
				DWORD white = PixelColor(RGB(255, 255, 255), isTrueColor, masks);
				for (LONG y = EDGE + row * lineHeight; y < EDGE + (row + 1) * lineHeight - 1; ++y)
					for (LONG x = EDGE + 2; x < labelRight + 2; ++x)
						PutPixel(surface + y * pitch, x, bpp, white);
			}

			if (active.scroll > 0)
				PaintPiece(surface, pitch, width - EDGE - ARROW, EDGE, &art.up, bpp, isTrueColor, masks);
			if (active.scroll + active.rows < ItemCount())
				PaintPiece(surface, pitch, width - EDGE - ARROW, EDGE + (active.rows - 1) * lineHeight, &art.down, bpp, isTrueColor, masks);
		}
		else
			PaintPiece(surface, pitch, width - EDGE - ARROW, EDGE, &art.down, bpp, isTrueColor, masks);

		if (isTrueColor)
		{
			Twin::OnMemory(surface, pitch / (LONG)bpp, width, height);
			Twin::OnWrite(surface, pitch / (LONG)bpp, width, height);
			RECT whole = { 0, 0, width, height };
			TextReplace::OnFillRect(surface, &whole);
		}

		if (ready)
		{
			if (isList)
				for (LONG i = 0; i < labels; ++i)
					DrawLabel(data, fitted[i], labelLeft, EDGE + i * lineHeight, labelRight, EDGE + (i + 1) * lineHeight);
			else
				DrawLabel(data, fitted[0], labelLeft, EDGE, labelRight, height - EDGE);
		}

		*(DWORD*)(data + 0x1C) = COLORKEY_CHECK_16;
		obj->dirty = FALSE;
	}

	VOID __fastcall SurfaceDestructor(Surface* obj, DWORD /*edx*/, BYTE flags)
	{
		((VOID(__thiscall*)(Surface*, BYTE))sub_SurfaceDestructor)(obj, flags & ~1);
		if (flags & 1)
			MemoryFree(obj);
	}

	Surface* CreateSurface(LONG width, LONG height)
	{
		Surface* obj = (Surface*)MemoryAlloc(sizeof(Surface));
		((Surface*(__thiscall*)(Surface*, DWORD, DWORD, DWORD, DWORD))sub_ImageSurface)(obj, width, height, 0, 0xFF);

		if (!sub_SurfaceDestructor)
		{
			MemoryCopy(surfaceImageVtbl, obj->imageVtbl, sizeof(surfaceImageVtbl));
			MemoryCopy(surfaceTextureVtbl, obj->textureVtbl, sizeof(surfaceTextureVtbl));
			sub_SurfaceDestructor = surfaceImageVtbl[0];
			surfaceImageVtbl[0] = (DWORD)SurfaceDestructor;
			surfaceTextureVtbl[1] = (DWORD)SurfaceDraw;
		}

		obj->imageVtbl = surfaceImageVtbl;
		obj->textureVtbl = surfaceTextureVtbl;
		obj->dirty = TRUE;
		return obj;
	}

	VOID FreeSurface(Surface** obj)
	{
		if (*obj)
			((VOID(__thiscall*)(Surface*, BYTE))(*obj)->imageVtbl[0])(*obj, 1);

		*obj = NULL;
	}

	VOID RenderSurface(Surface* obj, DWORD renderer, LONG x, LONG y)
	{
		POINT pos = { x, y };
		((VOID(__thiscall*)(Surface*, DWORD, POINT*, POINT*, POINT*, RECT*))obj->imageVtbl[5])(obj, renderer, &pos, NULL, NULL, NULL);
	}

	DWORD* Dialog(DWORD* screen, ScreenKind kind)
	{
		return ((DWORD*(__thiscall*)(DWORD*))(kind == ScreenMenu ? sub_MenuDialog : sub_Dialog))(screen);
	}

	DWORD* FindWidget(DWORD finder, DWORD* dialog, const CHAR* name)
	{
		return ((DWORD*(__stdcall*)(DWORD*, const CHAR*))finder)(dialog, name);
	}

	VOID EnableButton(DWORD* dialog, const CHAR* name, BOOL enabled)
	{
		DWORD* button = FindWidget(sub_FindButton, dialog, name);
		if (button)
			((VOID(__thiscall*)(DWORD*, BOOL))((DWORD*)*button)[0xA0 / 4])(button, enabled);
	}

	LONG ProviderCount(DWORD* holder)
	{
		DWORD* provider = *(DWORD**)holder;
		return ((LONG(__thiscall*)(DWORD*))((DWORD*)*provider)[1])(provider);
	}

	DWORD* Alloc(DWORD size)
	{
		return ((DWORD*(__cdecl*)(DWORD))sub_Alloc)(size);
	}

	VOID RefreshList(DWORD* screen, ScreenKind kind)
	{
		DWORD* dialog;
		LONG count;
		switch (kind)
		{
		case ScreenSave: {
			DWORD* holder = ((DWORD**)screen)[9];
			((VOID(__thiscall*)(DWORD*, DWORD))sub_Assign)(holder, ((DWORD(__cdecl*)())sub_SaveBuild)());
			count = ProviderCount(holder);
			dialog = Dialog(screen, kind);

			DWORD* edit = FindWidget(sub_FindEdit, dialog, "EDIT_SAVE_EDIT");
			DWORD* list = FindWidget(sub_FindList, dialog, "TLBOX_SAVE_LIST");
			((VOID(__thiscall*)(DWORD*, LONG))sub_ListCount)(list, count);
			if (count > 0)
			{
				((VOID(__thiscall*)(DWORD*, LONG))sub_ListIndex)(list, 0);
				((VOID(__thiscall*)(DWORD*, LONG))sub_SaveSelect)(screen, 0);
				((VOID(__thiscall*)(DWORD*, const CHAR*))sub_EditSet)(edit, "");
			}

			EnableButton(dialog, "BTN_DELETE_SLOT", count > 0);
			break;
		}

		case ScreenLoad: {
			CHAR* dir = FolderPath(saveRoot);
			DWORD* files = ((DWORD*(__thiscall*)(DWORD*, const CHAR*, const CHAR*, DWORD, DWORD))sub_FileList)(Alloc(0x18), "", dir, 0, 0);
			DWORD* filesWrap = ((DWORD*(__thiscall*)(DWORD*, DWORD*))sub_FileWrap)(Alloc(8), files);
			DWORD* net = ((DWORD*(__thiscall*)(DWORD*, const CHAR*, DWORD))sub_NetList)(Alloc(4), dir, 0);
			DWORD* netWrap = ((DWORD*(__thiscall*)(DWORD*, DWORD*))sub_NetWrap)(Alloc(8), net);
			DWORD* both = ((DWORD*(__thiscall*)(DWORD*, DWORD*, DWORD*))sub_Combine)(Alloc(8), filesWrap, netWrap);

			DWORD* holder = ((DWORD**)screen)[8];
			((VOID(__thiscall*)(DWORD*, DWORD*))sub_Assign)(holder, both);
			count = ProviderCount(holder);
			dialog = Dialog(screen, kind);
			EnableButton(dialog, "BTN_LOAD", count > 0);

			DWORD* list = FindWidget(sub_FindList, dialog, "TLBOX_GAME_LIST");
			((VOID(__thiscall*)(DWORD*, LONG))sub_ListCount)(list, count);
			if (count > 0)
			{
				((VOID(__thiscall*)(DWORD*, LONG))sub_ListIndex)(list, 0);
				((VOID(__thiscall*)(DWORD*, LONG))sub_LoadSelect)(screen, 0);
			}

			break;
		}

		default:
			((VOID(__fastcall*)(DWORD*))sub_MenuRefill)(screen);
			if (ProviderCount(((DWORD**)screen)[4]) > 0)
				EnableButton(Dialog(screen, kind), "BTN_LOAD", TRUE);
			break;
		}
	}

	VOID SetOpen(BOOL open)
	{
		active.open = open && lineHeight;
		if (!active.open)
			return;

		active.rows = min(ItemCount(), max(1, (active.listBottom - active.field.bottom - EDGE * 2) / lineHeight));
		active.scroll = max(0, min(CurrentItem() - active.rows / 2, ItemCount() - active.rows));
		LONG height = active.rows * lineHeight + EDGE * 2;
		SetRect(&active.list, active.field.left, active.field.bottom, active.field.right, active.field.bottom + height);

		if (!active.listImage || active.listImage->size.y != height)
		{
			FreeSurface(&active.listImage);
			active.listImage = CreateSurface(active.list.right - active.list.left, height);
		}

		active.listImage->dirty = TRUE;
	}

	VOID Scroll(LONG step)
	{
		LONG scroll = max(0, min(active.scroll + step, ItemCount() - active.rows));
		if (scroll != active.scroll)
		{
			active.scroll = scroll;
			active.listImage->dirty = TRUE;
		}
	}

	VOID PickItem(LONG item)
	{
		StrCopy(currentFolder, item ? folders[item - 1] : "");
		if (active.kind == ScreenSave)
			StrCopy(writeFolder, currentFolder);

		SetOpen(FALSE);
		active.fieldImage->dirty = TRUE;
		RefreshList(active.screen, active.kind);
	}

	VOID ClickList(POINT* point)
	{
		LONG row = (point->y - active.list.top - EDGE) / lineHeight;
		if (point->y < active.list.top + EDGE || row >= active.rows)
			return;

		if (active.rows < ItemCount() && point->x >= active.list.right - EDGE - ARROW)
		{
			if (!row && active.scroll > 0)
			{
				Scroll(-1);
				return;
			}

			if (row == active.rows - 1 && active.scroll + active.rows < ItemCount())
			{
				Scroll(1);
				return;
			}
		}

		PickItem(active.scroll + row);
	}

	ScreenHook* HookOf(DWORD* screen)
	{
		return (ScreenHook*)((BYTE*)*(DWORD**)screen - offsetof(ScreenHook, vtbl) - sizeof(DWORD));
	}

	VOID Deactivate()
	{
		FreeSurface(&active.fieldImage);
		FreeSurface(&active.listImage);
		active.screen = NULL;
		active.kind = ScreenNone;
		active.open = FALSE;
		active.swallowUp = FALSE;
	}

	VOID __stdcall ScreenDraw(DWORD* screen, DWORD renderer)
	{
		((VOID(__stdcall*)(DWORD*, DWORD))HookOf(screen)->original[1])(screen, renderer);

		if (screen == active.screen && active.fieldImage)
		{
			RenderSurface(active.fieldImage, renderer, active.field.left, active.field.top);
			if (active.open && active.listImage)
				RenderSurface(active.listImage, renderer, active.list.left, active.list.top);
		}
	}

	DWORD __fastcall ScreenMouse(DWORD* screen, DWORD /*edx*/, DWORD button, POINT* point)
	{
		if (screen == active.screen && active.fieldImage && point)
		{
			BOOL inField = PtInRect(&active.field, *point);
			BOOL inList = active.open && PtInRect(&active.list, *point);
			if (button == WM_LBUTTONDOWN)
			{
				active.swallowUp = inField || inList || active.open;
				if (inField)
					SetOpen(!active.open);
				else if (inList)
					ClickList(point);
				else if (active.open)
					SetOpen(FALSE);

				if (active.swallowUp)
					return TRUE;
			}
			else if (active.swallowUp || inField || inList)
			{
				if (button != WM_LBUTTONDBLCLK)
					active.swallowUp = FALSE;

				return TRUE;
			}
		}

		return ((DWORD(__thiscall*)(DWORD*, DWORD, POINT*))HookOf(screen)->original[3])(screen, button, point);
	}

	DWORD __fastcall ScreenKey(DWORD* screen, DWORD /*edx*/, DWORD key, DWORD code)
	{
		if (screen == active.screen && active.open && (key == VK_UP || key == VK_DOWN))
		{
			Scroll(key == VK_UP ? -1 : 1);
			return TRUE;
		}

		return ((DWORD(__thiscall*)(DWORD*, DWORD, DWORD))HookOf(screen)->original[4])(screen, key, code);
	}

	VOID* __fastcall ScreenDestructor(DWORD* screen, DWORD /*edx*/, BYTE flags)
	{
		ScreenHook* hook = HookOf(screen);
		if (screen == active.screen)
			Deactivate();

		*(DWORD**)screen = hook->original;
		VOID* res = ((VOID*(__thiscall*)(DWORD*, BYTE))hook->original[0])(screen, flags);
		MemoryFree(hook);
		return res;
	}

	VOID Activate(DWORD* screen, ScreenKind kind)
	{
		if (active.screen)
			Deactivate();

		if (!LoadArt())
			return;

		DWORD* dialog = Dialog(screen, kind);
		DWORD* list = dialog ? FindWidget(sub_FindList, dialog, kind == ScreenSave ? "TLBOX_SAVE_LIST" : kind == ScreenLoad ? "TLBOX_GAME_LIST" : "TLBOX_GAME_SLOT") : NULL;
		if (!list)
			return;

		RECT* area = ((RECT*(__thiscall*)(DWORD*))((DWORD*)*list)[12])(list);
		LONG top = max(0, area->top - GAP - FIELD_HEIGHT);
		SetRect(&active.field, area->left - GAP, top, area->right + GAP, top + FIELD_HEIGHT);
		active.listBottom = area->bottom;

		ScreenHook* hook = (ScreenHook*)MemoryAlloc(sizeof(ScreenHook));
		hook->original = *(DWORD**)screen;
		MemoryCopy(hook->vtbl, hook->original - 1, sizeof(hook->vtbl));
		hook->vtbl[1] = (DWORD)ScreenDestructor;
		hook->vtbl[2] = (DWORD)ScreenDraw;
		hook->vtbl[4] = (DWORD)ScreenMouse;
		hook->vtbl[5] = (DWORD)ScreenKey;
		*(DWORD**)screen = hook->vtbl + 1;

		active.screen = screen;
		active.kind = kind;
		ListFolders();
		active.fieldImage = CreateSurface(active.field.right - active.field.left, FIELD_HEIGHT);
	}

	DWORD* __fastcall SaveCreate(DWORD* mem, DWORD /*edx*/, DWORD a1, DWORD a2)
	{
		opening = mem;
		openingKind = ScreenSave;
		DWORD* screen = ((DWORD*(__thiscall*)(DWORD*, DWORD, DWORD))sub_SaveCreate)(mem, a1, a2);
		opening = NULL;

		if (screen)
			Activate(screen, ScreenSave);

		return screen;
	}

	DWORD* __fastcall LoadCreate(DWORD* mem, DWORD /*edx*/, DWORD a1, DWORD a2)
	{
		opening = mem;
		openingKind = ScreenLoad;
		DWORD* screen = ((DWORD*(__thiscall*)(DWORD*, DWORD, DWORD))sub_LoadCreate)(mem, a1, a2);
		opening = NULL;

		if (screen)
			Activate(screen, ScreenLoad);

		return screen;
	}

	VOID __fastcall MenuRefill(DWORD* menu)
	{
		BOOL known = menu == active.screen;
		if (!known)
			currentFolder[0] = NULL;

		menuListed = FALSE;
		((VOID(__fastcall*)(DWORD*))sub_MenuRefill)(menu);

		if (!known && menuListed)
			Activate(menu, ScreenMenu);
	}

	VOID Load(HOOKER hooker, const Hooks::AddressSpaceV2* hookSpace, DWORD baseOffset)
	{
		if (!(hookSpace->save_folder_get && hookSpace->battle_save_app &&hookSpace->turn_order_surface && hookSpace->turn_order_text
			&& ReadDWord(hooker, hookSpace->save_folder_make_path + 2, &sub_MakePathImport)))
			return;

		sub_GetFolder = f(hookSpace->save_folder_get);
		sub_MenuRefill = f(hookSpace->save_folder_menu_refill);
		sub_SaveBuild = f(hookSpace->save_folder_save_build);
		sub_Assign = f(hookSpace->save_folder_assign);
		sub_Dialog = f(hookSpace->save_folder_dialog);
		sub_MenuDialog = f(hookSpace->save_folder_menu_dialog);
		sub_FindButton = f(hookSpace->save_folder_find_button);
		sub_FindEdit = f(hookSpace->save_folder_find_edit);
		sub_FindList = f(hookSpace->save_folder_find_list);
		sub_EditSet = f(hookSpace->save_folder_edit_set);
		sub_ListCount = f(hookSpace->save_folder_list_count);
		sub_ListIndex = f(hookSpace->save_folder_list_index);
		sub_SaveSelect = f(hookSpace->save_folder_save_select);
		sub_LoadSelect = f(hookSpace->save_folder_load_select);
		sub_Alloc = f(hookSpace->save_folder_alloc);
		sub_FileList = f(hookSpace->save_folder_file_list);
		sub_FileWrap = f(hookSpace->save_folder_file_wrap);
		sub_NetList = f(hookSpace->save_folder_net_list);
		sub_NetWrap = f(hookSpace->save_folder_net_wrap);
		sub_Combine = f(hookSpace->save_folder_combine);
		sub_App = f(hookSpace->battle_save_app);
		sub_ObjectMap = f(hookSpace->save_folder_object_map);
		sub_ScenarioInfo = f(hookSpace->save_folder_scenario_info);
		sub_ImageSurface = f(hookSpace->turn_order_surface);
		sub_FormattedText = f(hookSpace->turn_order_text);

		RedirectCall(hooker, hookSpace->save_folder_save_list1, GetFolder);
		RedirectCall(hooker, hookSpace->save_folder_save_list2, GetFolder);
		RedirectCall(hooker, hookSpace->save_folder_save_exists, GetFolder);
		RedirectCall(hooker, hookSpace->save_folder_load_list1, GetFolder);
		RedirectCall(hooker, hookSpace->save_folder_load_list2, GetFolder);
		RedirectCall(hooker, hookSpace->save_folder_menu_list, GetMenuFolder);
		PatchCall(hooker, hookSpace->save_folder_make_path, MakeSavePath, 1);

		sub_SaveCreate = RedirectCall(hooker, hookSpace->save_folder_save_create, SaveCreate);
		sub_LoadCreate = RedirectCall(hooker, hookSpace->save_folder_load_create, LoadCreate);
		RedirectAllCalls(hooker, hookSpace->save_folder_menu_refill, MenuRefill, IMAGE_SCN_MEM_EXECUTE);
	}
}
