/*=============================================================================
	NativeTextFontsBundled.cpp: font resolution against the shipped font set.
=============================================================================*/
#include "Engine.h"
#include "NativeTextShared.h"
#include "NativeText.h"
#include "NativeTextFontSeam.h"

#include <ft2build.h>
#include FT_FREETYPE_H
#include <SDL.h>

#include <cctype>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <utility>

namespace Hp2NativeTextFontSeam
{
namespace
{
// Every Canvas text call resolves its font again, so the answers below are
// remembered: the font set does not change while the game runs, and opening
// files (or a FreeType face of the 8 MB CJK font) per call is what made each
// line of text cost milliseconds on the Switch.
std::mutex GResolveMutex;

bool FileExists(const std::string& Path)
{
	static std::map<std::string, bool> Cache;
	const auto Existing = Cache.find(Path);
	if (Existing != Cache.end())
		return Existing->second;
	const bool Exists = static_cast<bool>(std::ifstream(Path, std::ios::binary));
	Cache.emplace(Path, Exists);
	return Exists;
}

std::string FontPath(const char* Name)
{
#if defined(__SWITCH__)
	// devkitPro's SDL2 uses the dummy filesystem backend, so SDL_GetBasePath
	// is NULL. The NSP carries the fonts in RomFS; the NRO, which does not
	// mount RomFS, reads them from its SD folder.
	const std::string RomfsPath = std::string("romfs:/fonts/") + Name;
	if (FileExists(RomfsPath))
		return RomfsPath;
	return std::string("sdmc:/switch/hp2/fonts/") + Name;
#endif
	char* Base = SDL_GetBasePath();
	if (!Base)
		return std::string();
	std::string Path(Base);
	SDL_free(Base);
	while (!Path.empty() && (Path.back() == '/' || Path.back() == '\\'))
		Path.pop_back();
	return Path + "/fonts/" + Name;
}

bool Covers(const std::string& Path, std::uint32_t CodePoint)
{
	static std::map<std::pair<std::string, std::uint32_t>, bool> Answers;
	const auto Key = std::make_pair(Path, CodePoint);
	const auto Known = Answers.find(Key);
	if (Known != Answers.end())
		return Known->second;

	// One coverage face per file, opened on first use and kept.
	static FT_Library Library = nullptr;
	static std::map<std::string, FT_Face> Faces;
	if (!Library && FT_Init_FreeType(&Library) != 0)
		Library = nullptr;
	FT_Face Face = nullptr;
	const auto Open = Faces.find(Path);
	if (Open != Faces.end())
		Face = Open->second;
	else if (Library)
	{
		if (FT_New_Face(Library, Path.c_str(), 0, &Face) != 0)
			Face = nullptr;
		Faces.emplace(Path, Face);
	}
	const bool Result = Face && FT_Get_Char_Index(Face, static_cast<FT_ULong>(CodePoint)) != 0;
	Answers.emplace(Key, Result);
	return Result;
}

bool IsMonospace(const std::string& Family)
{
	std::string Lower = Family;
	for (char& Character : Lower)
		Character = static_cast<char>(std::tolower(static_cast<unsigned char>(Character)));
	return Lower.find("mono") != std::string::npos || Lower.find("courier") != std::string::npos;
}
}

bool ResolveFamilyFile(const std::string& Family, bool Bold, std::string& OutPath,
	std::uint32_t CodePoint, bool bCheckCoverage)
{
	std::lock_guard<std::mutex> Lock(GResolveMutex);
	const bool bFallback = bCheckCoverage && CodePoint > 0x7f;
	const std::string Candidate = FontPath(bFallback ? "NotoSansSC-Regular.otf" :
		(IsMonospace(Family) ? "LiberationMono-Regular.ttf" :
		(Bold ? "LiberationSans-Bold.ttf" : "LiberationSans-Regular.ttf")));

	if (!FileExists(Candidate))
		return false;
	if (bCheckCoverage && !Covers(Candidate, CodePoint))
	{
		if (bFallback)
			return false;
		const std::string Fallback = FontPath("NotoSansSC-Regular.otf");
		if (!FileExists(Fallback) || !Covers(Fallback, CodePoint))
			return false;
		OutPath = Fallback;
		return true;
	}
	OutPath = Candidate;
	return true;
}

bool FamilyHasCodePoint(const std::string& Family, std::uint32_t CodePoint)
{
	std::string Path;
	return ResolveFamilyFile(Family, false, Path, CodePoint, true);
}

bool LoadFontFile(const std::string&, std::vector<unsigned char>&)
{
	return false;
}

bool FontIsPresent()
{
	std::string Path;
	return ResolveFamilyFile("Liberation Sans", false, Path, 0, false);
}
}
