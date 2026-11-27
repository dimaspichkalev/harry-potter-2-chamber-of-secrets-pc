/*=============================================================================
	SwitchSlotPicker.cpp: save-slot screen shown before the engine starts.

	Drawn in software into libnx's framebuffer: SDL video is not up yet, and
	the window is handed back before the engine creates its EGL surface.
	Text uses FreeType with the bundled Liberation fonts (Cyrillic included),
	read from RomFS in the NSP or from the SD folder for the NRO.
=============================================================================*/
#if defined(__SWITCH__)

#include "SwitchSlotPicker.h"

#include <switch.h>
#include <ft2build.h>
#include FT_FREETYPE_H

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

extern "C" void SwitchLog( const char* Fmt, ... );
extern "C" void SwitchNotifyRunning( void );

namespace
{
constexpr int kWidth = 1280;
constexpr int kHeight = 720;
constexpr int kCardW = 760;
constexpr int kCardH = 112;
constexpr int kCardGap = 22;
constexpr int kCardX = (kWidth - kCardW) / 2;
constexpr int kCardY = 214;

struct FColor
{
	int R, G, B;
};

const FColor kBackgroundTop = { 11, 16, 32 };
const FColor kBackgroundBottom = { 30, 36, 66 };
const FColor kGold = { 232, 200, 114 };
const FColor kWhite = { 240, 242, 248 };
const FColor kSoft = { 176, 184, 206 };
const FColor kDim = { 120, 128, 152 };
const FColor kWarn = { 255, 172, 120 };
const FColor kCard = { 24, 31, 60 };
const FColor kCardBorder = { 52, 62, 100 };
const FColor kCardSelected = { 44, 56, 104 };

struct FCanvas
{
	std::vector<u32> Pixels;

	FCanvas() : Pixels( kWidth * kHeight ) {}

	static u32 Pack( const FColor& C )
	{
		return RGBA8_MAXALPHA( C.R, C.G, C.B );
	}

	void Blend( int X, int Y, const FColor& C, int Alpha )
	{
		if( X < 0 || Y < 0 || X >= kWidth || Y >= kHeight || Alpha <= 0 )
			return;
		u32& Dst = Pixels[Y * kWidth + X];
		if( Alpha >= 255 )
		{
			Dst = Pack( C );
			return;
		}
		const int R = Dst & 0xff, G = (Dst >> 8) & 0xff, B = (Dst >> 16) & 0xff;
		Dst = RGBA8_MAXALPHA(
			R + (C.R - R) * Alpha / 255,
			G + (C.G - G) * Alpha / 255,
			B + (C.B - B) * Alpha / 255 );
	}

	void FillRect( int X, int Y, int W, int H, const FColor& C )
	{
		const u32 Value = Pack( C );
		for( int Row = Y; Row < Y + H; ++Row )
		{
			if( Row < 0 || Row >= kHeight )
				continue;
			for( int Col = X; Col < X + W; ++Col )
				if( Col >= 0 && Col < kWidth )
					Pixels[Row * kWidth + Col] = Value;
		}
	}

	void Frame( int X, int Y, int W, int H, int T, const FColor& C )
	{
		FillRect( X, Y, W, T, C );
		FillRect( X, Y + H - T, W, T, C );
		FillRect( X, Y, T, H, C );
		FillRect( X + W - T, Y, T, H, C );
	}

	void Gradient( const FColor& Top, const FColor& Bottom )
	{
		for( int Row = 0; Row < kHeight; ++Row )
		{
			const FColor C = {
				Top.R + (Bottom.R - Top.R) * Row / (kHeight - 1),
				Top.G + (Bottom.G - Top.G) * Row / (kHeight - 1),
				Top.B + (Bottom.B - Top.B) * Row / (kHeight - 1) };
			FillRect( 0, Row, kWidth, 1, C );
		}
	}
};

// Next code point of a UTF-8 string; malformed bytes come back as U+FFFD.
u32 NextCodePoint( const char*& Text )
{
	const unsigned char* S = reinterpret_cast<const unsigned char*>( Text );
	u32 Cp = S[0];
	int Extra = 0;
	if( Cp >= 0xf0 )      { Cp &= 0x07; Extra = 3; }
	else if( Cp >= 0xe0 ) { Cp &= 0x0f; Extra = 2; }
	else if( Cp >= 0xc0 ) { Cp &= 0x1f; Extra = 1; }
	else if( Cp >= 0x80 ) { ++Text; return 0xfffd; }
	++Text;
	for( int I = 0; I < Extra; ++I )
	{
		const unsigned char Byte = static_cast<unsigned char>( *Text );
		if( (Byte & 0xc0) != 0x80 )
			return 0xfffd;
		Cp = (Cp << 6) | (Byte & 0x3f);
		++Text;
	}
	return Cp;
}

struct FFont
{
	FT_Face Face = nullptr;

	bool Load( FT_Library Library, const char* Name )
	{
		const std::string Candidates[] = {
			std::string( "romfs:/fonts/" ) + Name,
			std::string( "sdmc:/switch/hp2/fonts/" ) + Name,
		};
		for( const std::string& Path : Candidates )
			if( FT_New_Face( Library, Path.c_str(), 0, &Face ) == 0 )
				return true;
		Face = nullptr;
		return false;
	}

	void Release()
	{
		if( Face )
			FT_Done_Face( Face );
		Face = nullptr;
	}

	int Measure( const char* Text, int Px )
	{
		FT_Set_Pixel_Sizes( Face, 0, Px );
		int Width = 0;
		while( *Text )
			if( FT_Load_Char( Face, NextCodePoint( Text ), FT_LOAD_DEFAULT ) == 0 )
				Width += Face->glyph->advance.x >> 6;
		return Width;
	}

	void Draw( FCanvas& Canvas, int X, int Baseline, const char* Text, int Px, const FColor& C )
	{
		FT_Set_Pixel_Sizes( Face, 0, Px );
		int Pen = X;
		while( *Text )
		{
			if( FT_Load_Char( Face, NextCodePoint( Text ), FT_LOAD_RENDER ) != 0 )
				continue;
			const FT_GlyphSlot Glyph = Face->glyph;
			const FT_Bitmap& Bitmap = Glyph->bitmap;
			const int Left = Pen + Glyph->bitmap_left;
			const int Top = Baseline - Glyph->bitmap_top;
			for( unsigned Row = 0; Row < Bitmap.rows; ++Row )
				for( unsigned Col = 0; Col < Bitmap.width; ++Col )
					Canvas.Blend( Left + static_cast<int>( Col ), Top + static_cast<int>( Row ), C,
						Bitmap.buffer[Row * Bitmap.pitch + Col] );
			Pen += Glyph->advance.x >> 6;
		}
	}

	void DrawCentered( FCanvas& Canvas, int Baseline, const char* Text, int Px, const FColor& C )
	{
		Draw( Canvas, (kWidth - Measure( Text, Px )) / 2, Baseline, Text, Px, C );
	}
};

struct FSlotInfo
{
	bool HasSave = false;
	time_t Saved = 0;
};

std::string SlotDir( const std::string& SaveRoot, int Slot )
{
	return SaveRoot + "/Slot" + std::to_string( Slot );
}

FSlotInfo ReadSlot( const std::string& SaveRoot, int Slot )
{
	FSlotInfo Info;
	struct stat St;
	const std::string Save = SlotDir( SaveRoot, Slot ) + "/Save0.usa";
	// Same test the launch path used: a real HP2 save is megabytes.
	if( stat( Save.c_str(), &St ) == 0 && St.st_size > 1024 )
	{
		Info.HasSave = true;
		Info.Saved = St.st_mtime;
	}
	return Info;
}

bool RemoveTree( const std::string& Path )
{
	struct stat St;
	if( stat( Path.c_str(), &St ) != 0 )
		return true;
	if( !S_ISDIR( St.st_mode ) )
		return unlink( Path.c_str() ) == 0;
	std::vector<std::string> Names;
	if( DIR* Dir = opendir( Path.c_str() ) )
	{
		while( dirent* Entry = readdir( Dir ) )
			if( std::strcmp( Entry->d_name, "." ) != 0 && std::strcmp( Entry->d_name, ".." ) != 0 )
				Names.push_back( Entry->d_name );
		closedir( Dir );
	}
	for( const std::string& Name : Names )
		RemoveTree( Path + "/" + Name );
	return rmdir( Path.c_str() ) == 0;
}

// A new game must not inherit the old run's per-level state in cache/, so
// the whole slot moves aside. The previous backup is dropped.
void BackUpSlot( const std::string& SaveRoot, int Slot )
{
	const std::string Dir = SlotDir( SaveRoot, Slot );
	const std::string Backup = Dir + ".bak";
	RemoveTree( Backup );
	if( rename( Dir.c_str(), Backup.c_str() ) == 0 )
	{
		SwitchLog( "[SWITCH SLOTS] Moved '%s' to '%s'\n", Dir.c_str(), Backup.c_str() );
		return;
	}
	SwitchLog( "[SWITCH SLOTS] Could not move '%s' aside; removing it for the new game\n", Dir.c_str() );
	RemoveTree( Dir );
}

int CardY( int Index )
{
	return kCardY + Index * (kCardH + kCardGap);
}

void Render( FCanvas& Canvas, FFont& Regular, FFont& Bold, const std::vector<FSlotInfo>& Slots,
	int Selected, bool Confirm )
{
	Canvas.Gradient( kBackgroundTop, kBackgroundBottom );
	Bold.DrawCentered( Canvas, 118, "Гарри Поттер и Тайная комната", 46, kGold );
	Regular.DrawCentered( Canvas, 166, "Выберите слот сохранения", 26, kSoft );

	for( int I = 0; I < static_cast<int>( Slots.size() ); ++I )
	{
		const int Y = CardY( I );
		const bool IsSelected = I == Selected;
		Canvas.FillRect( kCardX, Y, kCardW, kCardH, IsSelected ? kCardSelected : kCard );
		if( IsSelected )
			Canvas.Frame( kCardX, Y, kCardW, kCardH, 3, kGold );
		else
			Canvas.Frame( kCardX, Y, kCardW, kCardH, 1, kCardBorder );

		const std::string Title = "Слот " + std::to_string( I + 1 );
		Regular.Draw( Canvas, kCardX + 32, Y + 48, Title.c_str(), 34, kWhite );

		char Line[128];
		const FColor* LineColor = &kSoft;
		if( Confirm && IsSelected )
		{
			std::snprintf( Line, sizeof(Line), "Начать заново?  X — да,  B — нет" );
			LineColor = &kWarn;
		}
		else if( Slots[I].HasSave && Slots[I].Saved > 0 )
		{
			struct tm When;
			gmtime_r( &Slots[I].Saved, &When );
			std::snprintf( Line, sizeof(Line), "Сохранено %02d.%02d.%04d, %02d:%02d",
				When.tm_mday, When.tm_mon + 1, When.tm_year + 1900, When.tm_hour, When.tm_min );
		}
		else if( Slots[I].HasSave )
		{
			std::snprintf( Line, sizeof(Line), "Есть сохранение" );
		}
		else
		{
			std::snprintf( Line, sizeof(Line), "Пусто — новая игра" );
			LineColor = &kDim;
		}
		Regular.Draw( Canvas, kCardX + 32, Y + 90, Line, 24, *LineColor );
	}

	if( Confirm )
	{
		Regular.DrawCentered( Canvas, 676, "Старое сохранение останется в резервной копии на карте памяти", 22, kDim );
	}
	else
	{
		Regular.DrawCentered( Canvas, 676, "A — играть        X — новая игра        ↑ ↓ — выбор", 22, kDim );
	}
}

void Present( Framebuffer& Fb, const FCanvas& Canvas )
{
	u32 Stride = 0;
	u8* Dst = static_cast<u8*>( framebufferBegin( &Fb, &Stride ) );
	for( int Row = 0; Row < kHeight; ++Row )
		std::memcpy( Dst + Row * Stride, &Canvas.Pixels[Row * kWidth], kWidth * sizeof(u32) );
	framebufferEnd( &Fb );
}

int CardAt( int X, int Y, int NumSlots )
{
	for( int I = 0; I < NumSlots; ++I )
		if( X >= kCardX && X < kCardX + kCardW && Y >= CardY( I ) && Y < CardY( I ) + kCardH )
			return I;
	return -1;
}
}

bool SwitchRunSlotPicker( const char* SaveRootArg, int NumSlots, FSwitchSlotChoice& Out )
{
	Out = FSwitchSlotChoice();
	if( !SaveRootArg || NumSlots <= 0 )
		return false;
	const std::string SaveRoot = SaveRootArg;

	FT_Library Library = nullptr;
	if( FT_Init_FreeType( &Library ) != 0 )
		return false;
	FFont Regular, Bold;
	if( !Regular.Load( Library, "LiberationSans-Regular.ttf" ) )
	{
		SwitchLog( "[SWITCH SLOTS] No font found; skipping the slot screen\n" );
		FT_Done_FreeType( Library );
		return false;
	}
	if( !Bold.Load( Library, "LiberationSans-Bold.ttf" ) )
		Bold.Load( Library, "LiberationSans-Regular.ttf" );

	mkdir( SaveRoot.c_str(), 0777 );
	std::vector<FSlotInfo> Slots;
	int Selected = 0;
	for( int I = 0; I < NumSlots; ++I )
	{
		Slots.push_back( ReadSlot( SaveRoot, I ) );
		if( Slots[I].HasSave && (!Slots[Selected].HasSave || Slots[I].Saved > Slots[Selected].Saved) )
			Selected = I;
	}

	Framebuffer Fb;
	if( R_FAILED( framebufferCreate( &Fb, nwindowGetDefault(), kWidth, kHeight, PIXEL_FORMAT_RGBA_8888, 2 ) ) )
	{
		SwitchLog( "[SWITCH SLOTS] framebufferCreate failed; skipping the slot screen\n" );
		Bold.Release();
		Regular.Release();
		FT_Done_FreeType( Library );
		return false;
	}
	framebufferMakeLinear( &Fb );
	// The NSP keeps the HOME-menu startup animation up until the game calls
	// appletNotifyRunning; release it now, or it would hide this screen.
	SwitchNotifyRunning();

	PadState Pad;
	padConfigureInput( 1, HidNpadStyleSet_NpadStandard );
	padInitializeDefault( &Pad );
	hidInitializeTouchScreen();

	FCanvas Canvas;
	bool Dirty = true;
	bool Confirm = false;
	bool Done = false;
	s32 PreviousTouches = 0;
	while( !Done )
	{
		if( !appletMainLoop() )
		{
			Out.Quit = true;
			break;
		}

		padUpdate( &Pad );
		const u64 Down = padGetButtonsDown( &Pad );
		int Activate = -1;
		bool StartNew = false;

		HidTouchScreenState Touch = {};
		if( hidGetTouchScreenStates( &Touch, 1 ) )
		{
			if( Touch.count > 0 && PreviousTouches == 0 )
			{
				const int Hit = CardAt( static_cast<int>( Touch.touches[0].x ),
					static_cast<int>( Touch.touches[0].y ), NumSlots );
				if( Confirm )
				{
					Confirm = false;
					Dirty = true;
				}
				else if( Hit >= 0 && Hit == Selected )
				{
					Activate = Hit;
				}
				else if( Hit >= 0 )
				{
					Selected = Hit;
					Dirty = true;
				}
			}
			PreviousTouches = Touch.count;
		}

		if( Confirm )
		{
			if( Down & HidNpadButton_X )
				StartNew = true;
			else if( Down & (HidNpadButton_B | HidNpadButton_A) )
			{
				Confirm = false;
				Dirty = true;
			}
		}
		else
		{
			if( Down & HidNpadButton_AnyUp )
			{
				Selected = (Selected + NumSlots - 1) % NumSlots;
				Dirty = true;
			}
			if( Down & HidNpadButton_AnyDown )
			{
				Selected = (Selected + 1) % NumSlots;
				Dirty = true;
			}
			if( Down & HidNpadButton_A )
				Activate = Selected;
			if( Down & HidNpadButton_X )
			{
				if( Slots[Selected].HasSave )
				{
					Confirm = true;
					Dirty = true;
				}
				else
					StartNew = true;
			}
		}

		if( StartNew )
		{
			if( Slots[Selected].HasSave )
				BackUpSlot( SaveRoot, Selected );
			Out.Slot = Selected;
			Out.Continue = false;
			Done = true;
		}
		else if( Activate >= 0 )
		{
			Out.Slot = Activate;
			Out.Continue = Slots[Activate].HasSave;
			Done = true;
		}

		if( Dirty && !Done )
		{
			Render( Canvas, Regular, Bold, Slots, Selected, Confirm );
			Present( Fb, Canvas );
			Dirty = false;
		}
		svcSleepThread( 16000000ULL );
	}

	// Leave a black frame rather than the menu while the engine loads.
	Canvas.FillRect( 0, 0, kWidth, kHeight, FColor{ 0, 0, 0 } );
	Present( Fb, Canvas );
	framebufferClose( &Fb );
	Bold.Release();
	Regular.Release();
	FT_Done_FreeType( Library );

	SwitchLog( "[SWITCH SLOTS] Slot %d, %s%s\n", Out.Slot, Out.Continue ? "continue" : "new game",
		Out.Quit ? " (quit)" : "" );
	return true;
}

#endif
