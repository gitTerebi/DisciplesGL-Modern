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
#include "windows.h"
#include "GLib.h"

union VERSION
{
	DWORD value;
	struct {
		WORD low;
		WORD high;
	};
};

struct Rect {
	LONG x;
	LONG y;
	LONG width;
	LONG height;
};

struct VecSize {
	LONG width;
	LONG height;
};

struct TexSize {
	FLOAT width;
	FLOAT height;
};

struct Frame {
	GLuint id[2];
	Rect rect;
	POINT point;
	VecSize vSize;
	TexSize tSize;
};

struct Viewport {
	BOOL refresh;
	LONG width;
	LONG height;
	LONG offset;
	Rect rectangle;
	POINTFLOAT viewFactor;
	POINTFLOAT clipFactor;
};

enum RendererType
{
	RendererAuto = 0,
	RendererOpenGL1 = 1,
	RendererOpenGL2 = 2,
	RendererOpenGL3 = 3,
	RendererGDI = 4
};

enum ImageQuality
{
	QualityLow = 0,
	QualityNormal = 1,
	QualityHigh = 2,
	QualityVeryHigh = 3
};

enum InterpolationFilter : BYTE
{
	InterpolateNearest = 0,
	InterpolateLinear = 1,
	InterpolateHermite = 2,
	InterpolateCubic = 3,
	InterpolateLanczos = 4,
	InterpolateFsr = 5
};

enum UpscalingFilter : BYTE
{
	UpscaleNone = 0,
	UpscaleXBRZ = 1,
	UpscaleScaleHQ = 2,
	UpscaleXSal = 3,
	UpscaleEagle = 4,
	UpscaleScaleNx = 5
};

struct FilterState {
	InterpolationFilter interpolation;
	UpscalingFilter upscaling;
	BYTE value;
	BYTE flags;
};

struct Resolution {
	WORD width;
	WORD height;
};

struct Size {
	DWORD width;
	DWORD height;
};

struct SizeFloat {
	FLOAT width;
	FLOAT height;
};

struct DisplayMode {
	DWORD width;
	DWORD height;
	DWORD bpp;
};

union Levels
{
	struct {
		FLOAT rgb;
		FLOAT red;
		FLOAT green;
		FLOAT blue;
	};
	FLOAT chanel[4];
};

struct Adjustment {
	struct {
		FLOAT hueShift;
		FLOAT saturation;
	} satHue;
	struct {
		Levels left;
		Levels right;
	} input;
	Levels gamma;
	struct {
		Levels left;
		Levels right;
	} output;
};

enum ImageType
{
	ImageBMP = 0,
	ImagePNG
};

struct Level {
	FLOAT r;
	FLOAT g;
	FLOAT b;
};

enum BordersType
{
	BordersNone = 0,
	BordersClassic = 1,
	BordersAlternative = 2
};

enum UpdateMode
{
	UpdateNone = 0,
	UpdateSSE = 1,
	UpdateCPP = 2,
	UpdateASM = 3
};

enum SceneSort
{
	SceneByTitle = 0,
	SceneByFile = 1,
	SceneBySizeAsc = 2,
	SceneBySizeDesc = 3
};

enum ScrollDirection
{
	ScrollTop = 0,
	ScrollTopRight = 1,
	ScrollRight = 2,
	ScrollBottomRight = 3,
	ScrollBottom = 4,
	ScrollBottomLeft = 5,
	ScrollLeft = 6,
	ScrollTopLeft = 7,
	ScrollCenter = 8
};

enum ScrollState
{
	ScrollNone = 0,
	ScrollStarting,
	ScrollStarted,
	ScrollEnding,
	ScrollEnded
};

enum BindAction
{
	BindScrollUp = 0,
	BindScrollDown,
	BindScrollLeft,
	BindScrollRight,
	BindEndTurn,
	BindSpellBook,
	BindCapital,
	BindQuickSave,
	BindClosePopup,
	BindAutoBattle,
	BindDefend,
	BindRetreat,
	BindWait,
	BindBuildStructure,
	BindResearchSpells,
	BindParty,
	BindDiplomacy,
	BindExchange,
	BindGuard,
	BindNextLeader,
	BindWandScroll,
	BindDropRod,
	BindContinueMove,
	BindBanners,
	BindCenterStack,
	BindCenterTarget,
	BindQuestLog,
	BindReport,
	BindOptions,
	BindTopPalette,
	BindGrowCity,
	BindNextCity,
	BindPrevCity,
	BindKnownSpells,
	BindResourcePopup,
	BindHeal,
	BindRevive,
	BindDismiss,
	BindLevelToggle,
	BindUnitInfo,
	BindPickUpDrop,
	BindTraining,
	BindSpellLevel1,
	BindSpellLevel2,
	BindSpellLevel3,
	BindSpellLevel4,
	BindSpellLevel5,
	BindOtherParty,
	BindQuickLoad,
	BindBattleClose,
	BindBattleLoad,
	BindCastSpell,
	BindCount
};

enum BindScope
{
	ScopeMap = 0,
	ScopeBattle,
	ScopePopup,
	ScopeScreen,
	ScopeSpellCast,
	ScopeAny
};

struct BindInfo {
	const CHAR* key;
	BYTE native;
	BOOL ctrl;
	BYTE wasd;
	BindScope scope;
	BYTE fullNative;
	BYTE def;
};

struct KeyName {
	BYTE vk;
	const CHAR* name;
};

struct ConfigItems {
	struct {
		VERSION major;
		VERSION minor;
	} version;

	struct {
		BOOL sacred;
		BOOL editor;
	} type;

	BOOL windowedMode;
	BOOL maximizedWindow;
	BOOL skipIntro;

	struct {
		BOOL enabled;
		BOOL hooked;
	} skipTransitions;

	struct {
		BOOL enabled;
		BOOL hooked;
	} fasterEndTurn;

	struct {
		BOOL enabled;
		BOOL hooked;
	} skipTurnSummary;

	struct {
		BOOL enabled;
		BOOL hooked;
	} turnOrder;
	DisplayMode* mode;
	Resolution resolution;

	HCURSOR cursor;
	HMENU menu;
	HICON icon;
	HFONT font;
	UINT msgSnapshot;
	UINT msgMenu;
	RendererType renderer;
	BOOL hd;
	BOOL hiResText;
	BOOL bpp32Hooked;
	BOOL resHooked;
	BOOL alwaysActive;
	BOOL singleWindow;
	BOOL singleThread;
	BOOL editorCamp;
	struct {
		LONGLONG frequency;
		LONGLONG value;
		BOOL capped;
	} syncStep;
	POINT randPos;

	struct {
		BOOL cold;
		BOOL sse2;
	} cpu;

	BOOL drawEnabled;
	UpdateMode updateMode;

	struct {
		struct {
			BOOL hooked;
			SceneSort real;
			SceneSort value;
		} sort;
		BOOL all;
	} scene;

	FLOAT cloudsFactor;

	struct {
		DWORD* wrapper;
		DWORD* clouds;
	} packages;

	struct {
		BOOL fast;
		union
		{
			DWORD thinking;
			struct {
				BYTE timeout;
				BYTE turn;
			};
		};
		BOOL waiting;
	} ai;

	struct {
		struct {
			DWORD real;
			DWORD value;
		} version;
		struct {
			BOOL clampToEdge;
		} caps;
	} gl;

	struct {
		BOOL active;
		BOOL wide;
		BOOL zoomable;
		BOOL mirror;
		DWORD speedIndex;
		DWORD speedValue;
	} battle;

	struct {
		BOOL allowed;
		BOOL glallow;
		BOOL enabled;
		DWORD value;
		Size size;
		SizeFloat sizeFloat;
	} zoom;

	struct {
		BOOL allowed;
		DWORD value;
		FLOAT current;
	} mapZoom;

	struct {
		BOOL allowed;
		BordersType type;
		BOOL active;
	} borders;

	struct {
		BOOL allowed;
		BOOL enabled;
	} background;

	struct {
		BOOL real;
		BOOL mode;
	} borderless;

	struct {
		BOOL hooked;
		BOOL allowed;
	} wide;

	struct {
		struct {
			LCID id;
			DWORD oem;
			DWORD ansi;
		} current;
		HMENU menus[('Z' - 'A') + 1];
		DWORD count;
		LCID* list;
	} locales;

	struct {
		ImageType type;
		DWORD level;
	} snapshot;

	struct {
		DWORD index;
		DWORD value;
		BOOL enabled;
		BOOL hooked;
		DWORD frequency;
		DWORD multi;
	} speed;

	struct {
		BOOL aspect;
		BOOL vSync;
		DWORD frameLimit;
		InterpolationFilter interpolation;
		UpscalingFilter upscaling;
		BYTE value;
		BYTE sharpness;
	} image;

	struct {
		BYTE imageFilter;
		BYTE windowedMode;
		BYTE aspectRatio;
		BYTE vSync;
		BYTE zoomImage;
		BYTE speedToggle;
		BYTE snapshot;
	} keys;

	BYTE binds[BindCount];

	struct {
		BOOL popup;
		BOOL map;
		BOOL full;
		BOOL menu;
		BOOL mainMenu;
		BOOL strategic;
		BOOL buildStruct;
		BOOL offer;
		BOOL spellCast;
		BOOL textEntry;
		BOOL cancelPanel;
	} screen;

	struct {
		const Adjustment* current;
		Adjustment active;
	} colors;

	struct {
		BOOL banners;
		BOOL resources;
	} toogle;

	struct {
		DWORD speed;
		DWORD time;
		DWORD check;
		DWORD multi;
		FLOAT value;
		ScrollDirection dir;
		struct {
			DWORD value;
			FLOAT in;
			FLOAT out;
		} easy;
		ScrollState state;
		struct {
			BOOL left;
			BOOL middle;
			BOOL hooked;
		} buttons;
		struct {
			BOOL active;
			BOOL hooked;
		} edge;
		BOOL isWheel;
	} scroll;

	BOOL isExist;
	CHAR file[MAX_PATH];
};

enum SurfaceType
{
	SurfacePrimary,
	SurfaceSecondary,
	SurfaceOther
};

struct MenuItemData {
	HMENU hParent;
	HMENU hMenu;
	UINT index;
	UINT childId;
};

struct Stream {
	BYTE* data;
	DWORD size;
	DWORD position;
};

enum SnapshotType
{
	SnapshotNone = 0,
	SnapshotFile,
	SnapshotClipboard,
	SnapshotSurfaceFile,
	SnapshotSurfaceClipboard
};

enum MenuType
{
	MenuLocale,
	MenuAspect,
	MenuVSync,
	MenuInterpolate,
	MenuUpscale,
	MenuResolution,
	MenuSpeed,
	MenuBattleSpeed,
	MenuColors,
	MenuBorders,
	MenuBackground,
	MenuStretch,
	MenuWindowMode,
	MenuMaximizedWindow,
	MenuSkipIntro,
	MenuSkipTransitions,
	MenuFasterEndTurn,
	MenuSkipTurnSummary,
	MenuTurnOrder,
	MenuWindowType,
	MenuFastAI,
	MenuActive,
	MenuCpu,
	MenuBattle,
	MenuSnapshot,
	MenuRenderer,
	MenuSceneSort,
	MenuSceneAll,
	MenuEditorMode,
	MenuScroll,
	MenuScrollLMB,
	MenuScrollMMB,
	MenuScrollEdge
};

struct SpritePosition {
	POINT dstPos;
	Rect srcRect;
};

struct ImageIndices {
	Size size;
	const SpritePosition* lpIndices;
	DWORD count;
};

struct TimeScale {
	DWORD real;
	DWORD virt;
	DWORD lastReal;
	DWORD lastVirt;
	DWORD scale;
};

struct GdiObject {
	HBITMAP hBmp;
	VOID* data;
};

union LevelColors
{
	struct {
		DWORD red;
		DWORD green;
		DWORD blue;
	};
	DWORD chanel[3];
};

union LevelColorsFloat
{
	struct {
		FLOAT red;
		FLOAT green;
		FLOAT blue;
	};
	FLOAT chanel[3];
};

struct LevelsData {
	HDC hDc;
	HBITMAP hBmp;
	DWORD* data;
	DWORD bmpData[100 * 516];
	LevelColorsFloat colors[256];
	FLOAT delta;
	Adjustment values;
};

struct StringObject {
	DWORD length;
	DWORD size;
	CHAR* text;
	DWORD unknown;
};

struct SceneObject {
	StringObject fileName; // +0
	StringObject author; // +16
	BYTE isNotCuston; // +32
	BYTE unknown_0[3]; // +33
	DWORD unknown_1; // +36
	StringObject description; // +40
	StringObject title; // +56
	DWORD size; // +72
	DWORD unknown_2[3]; // +76
	DWORD isSaveGame; // +88
	DWORD unknown_3[2]; // +92
	DWORD races; // +100
	DWORD unknown_4[6]; // +104
};

struct CloudItem {
	POINT center;
	POINT offset;
	DWORD speed;
	union
	{
		struct {
			BYTE isValid;
			BYTE hasShadow;
			WORD reserved;
		};
		DWORD flags;
	};
};

struct CloudObject {
	CloudItem* list;
	INT count;
	union
	{
		struct {
			SIZE mapSize;
			SIZE boundsSize;
		};
		RECT boundsRect;
	};
};

class OpenDraw;
struct DialogParams {
	HWND hWnd;
	BOOL isGrayed;
	OpenDraw* ddraw;
	BOOL isFullscreen;
	ULONG_PTR cookie;
	RECT clip;
};
