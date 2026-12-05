// SPDX-License-Identifier: GPL-3.0-or-later
//
// FILE MAP
//   Constants  - font files per skin
//   Fonts      - default font, each skin's body/heading fonts, Windows fallback fonts
//   Styles     - one ImGuiStyle per skin, in its palette's colours, and its resolution scale
//   Textures   - NORDIC UI's corner knot, heading rope and MCM page arrow, SkyUI's
//                MCM header rule and the game's item card knot (white alpha masks), the game's and NORDIC UI's
//                equipped-item marks, the game's checkbox, dropdown arrow and scroll
//                arrow; the row hover glow, made in code; the row icons (IconFile),
//                each with its halvings
//   Ornaments  - Nordic's corner knots, heading rule and pointed button frame; Vanilla's
//                text buttons and window frame with its corner knots; the list headings' rule and the game's
//                scroll bar (Vanilla and Nordic) and every skin's scroll bar fade;
//                list rows (Modern's tick row, the SkyUI-style tick row of the
//                Vanilla and Nordic skins, the mark after a row's first cell) and their hover fill (Vanilla's and
//                Nordic's soft ellipse); the dropdown arrows; the game's
//                checkbox of the Vanilla and Nordic skins; the fainter field
//                border; the selected single-choice row's mark
//   Labels     - a field label's line spacing; the colour of clickable labels and their
//                click area (LinkButton); LabelLink's plus-in-square mark
//   Theme      - LoadFonts / LoadTextures / Apply, then the skinned widgets, the
//                lists between rules (BeginList / EndList) and their columns
//                (HeaderRow over multi-column tick rows), list headings (the
//                outfit lists' folding ones, the Situations page's situation headings)
//                and outfit rows with a drag grip
//
// The Modern skin began as a copy of Tailor 3.0 (GPL-3.0), src/ui/imgui/Theme.cpp and
// TailorScreen.cpp; its spacing, Windows font fallback and resolution curve are still
// Tailor's. Its colours come from a palette (Theme::Palette; the Modern one, a dark grey, by
// default) and its font is Jost, standing in for Edge UI's Futura. The Vanilla and
// Nordic skins approximate the game's menus and NORDIC UI, in their own palettes' colours
// (the game's art keeps its own: scroll bar, checkbox, equipped marks). Every skin's fonts ship with
// this plugin (OFL): Jost, Oswald and Sovngarde.
// Nordic's ornaments and equipped mark are NORDIC UI's own art (used with the
// author's open permission, see textures/NORDIC-UI-CREDITS.txt); Vanilla's
// equipped mark and corner knots and both skins' checkbox and scroll arrows are the game's own
// (textures/BETHESDA-CREDITS.txt), the track between them drawn in code after the game's; both skins' list heading rule is SkyUI's
// (textures/SKYUI-CREDITS.txt). A skin whose font files are missing draws
// with ImGui's default font; missing textures fall back to plain lines and
// triangles, the checkbox and the scroll bar to ImGui's own.
//
// Keyboard navigation: ImGui leaves an InvisibleButton out of it unless it is given
// ImGuiButtonFlags_EnableNav, so every clickable widget here passes it (all but the field
// pen, whose field is the stop), and a list's rows are reached as the window's own items
// (NavFlattened). A plugin turns navigation on with ImGuiConfigFlags_NavEnableKeyboard;
// without it the flags change nothing.
#include "PCH.h"

#include "sarrai/Theme.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <d3d11.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <imgui.h>
#include <imgui_internal.h>  // BeginComboPreview / EndComboPreview, RenderTextEllipsis, CalcWrapWidthForPos

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <format>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace
{
	// Extra room under the heading (under its rule in Nordic) beyond the item spacing (pixels at 1080p).
	constexpr float kHeadingGapExtra = 16.0f;
	// Extra room above each field (its label and control, or a control with no label) beyond
	// the item spacing: Modern's, then Vanilla's and Nordic's (pixels at 1080p).
	constexpr float kModernSectionGap = 6.0f;
	constexpr float kSquareSectionGap = 8.0f;
	// Extra room above a list's count line under it, part of the list's field (pixels at 1080p).
	constexpr float kCountLineGap = 6.0f;
	// The small font's size, of the body font's (Theme::PushSmallFont); the count lines and the
	// links use it too.
	constexpr float kSmallFontRatio = 0.85f;
	// Nordic's labels and list headings, of the body font's (PushLabelFont): 14px at 1080p.
	constexpr float kNordicLabelRatio = 0.7f;
	// A fold chevron, after which a Grip::kEdge row's grip starts (FoldTextInset): its box, of
	// the label font's size, and its stroke (pixels at 1080p).
	constexpr float kFoldChevronRatio = 0.5f;
	constexpr float kFoldChevronStroke = 1.5f;

	// Modern's tight lists, as Tailor 3.0's: the gap between rows, and the dropdown popup's
	// padding (pixels at 1080p).
	constexpr float  kModernListRowGap = 2.0f;
	constexpr ImVec2 kModernDropdownPadding{ 14.0f, 10.0f };
	// The dropdown popup's padding in Vanilla and Nordic, which would otherwise
	// take the window's (Nordic's is wider for its corner ornaments; pixels at 1080p).
	constexpr ImVec2 kSquareDropdownPadding{ 20.0f, 12.0f };
	// The Vanilla and Nordic windows' padding before each skin widens its main window's for
	// its corner ornaments; Vanilla's tooltips keep it (PushPopupPadding; pixels at 1080p).
	constexpr ImVec2 kSquareWindowPadding{ 20.0f, 16.0f };
	// Width of Modern's accent rule on a selected row's left edge (pixels at 1080p).
	constexpr float kAccentRuleWidth = 2.0f;
	// Clear room between that rule and the row's text (pixels at 1080p).
	constexpr float kAccentRuleGap = 8.0f;
	// Room above and below the text of a single-choice list row; its fill covers it (pixels at 1080p).
	constexpr float kSelectRowPadY = 4.0f;
	// The same for an outfit row (OutfitRow), a pixel more (pixels at 1080p).
	constexpr float kOutfitRowPadY = kSelectRowPadY + 1.0f;
	// A tab of the tab column, a square with its fill, and the room between the tabs and the
	// rule beside them (pixels at 1080p).
	constexpr float kTabSide = 34.0f;
	constexpr float kTabRuleGap = 2.0f;
	// The help mark a button, link or label carries for its tooltip.
	constexpr const char* kHelpMark = "(?)";
	// Between the tabs of a page heading made of tabs (BeginHeadingTabs).
	constexpr const char* kTabSeparator = "/";
	// Vanilla's buttons: the clear room on either side of each, which sets them further apart
	// (pixels at 1080p).
	constexpr float kVanillaButtonMargin = 2.0f;
	// Room between an outfit row's marks, and between them and the name (pixels at 1080p).
	constexpr float kOutfitMarkGap = 6.0f;
	// An outfit row's dot mark: the dot across, and the square it sits in, the clear room on
	// either side of it included, which takes the mouse too (pixels at 1080p).
	constexpr float kMarkDotSide = 7.0f;
	constexpr float kMarkDotRoom = kMarkDotSide + 7.0f * 2.0f;
	// The dice mark's left and right corners, in from its square's sides (of the side).
	constexpr float kDiceInset = 0.14f;
	// A situation heading's star and die: their square, short of the name's line height (pixels
	// at 1080p).
	constexpr float kHeadingIconShrink = 4.0f;
	// From the left edge of the Situation List's line for the Default's items to its text
	// (Grip::kLine), in every skin (pixels at 1080p).
	constexpr float kOutfitRowPadX = 22.0f;
	// From a situation heading's left edge to its name, and from a Situation List row's left
	// edge to its grip's dots, level with that name (pixels at 1080p).
	constexpr float kSituationNamePadX = 14.0f;
	// A draggable outfit row's grip (DrawGrip): the step between its dots' centres, then the
	// room from its dots to the row's name (pixels at 1080p).
	constexpr float kGripDotStep = 4.0f;
	constexpr float kGripTextGap = 12.0f;
	// Room between a list heading's text (or chevron) and the rule after it (pixels at 1080p).
	constexpr float kTextRuleGap = 12.0f;
	// A dragged row's or heading's see-through copy (OutfitDragGhost, SituationDragGhost): its
	// alpha, on top of the style's.
	constexpr float kGhostAlpha = 0.7f;
	// From a list heading's rule to the list's right end (pixels at 1080p).
	constexpr float kRuleEndPad = 4.0f;
	// A list's or dropdown's scroll bar shows on a wheel turn, the mouse over the bar or a drag
	// of its thumb, stays while the mouse is in the list, and hides once the mouse has been out
	// of it this long; its alpha takes these times to come and go (seconds; UpdateScrollbarFade).
	constexpr float kScrollbarHideDelay = 0.1f;
	constexpr float kScrollbarFadeIn = 0.2f;
	constexpr float kScrollbarFadeOut = 0.8f;
	// Extra room between a field and the label under it, beyond SectionGap (pixels at 1080p).
	constexpr float kAfterFieldGap = 4.0f;
	// Room between a right-aligned preview's text and the dropdown arrow (pixels at 1080p).
	constexpr float kAlignedArrowGap = 6.0f;
	// How far right of the list's indent a list row's text sits in Vanilla and
	// Nordic (pixels at 1080p); Modern clears its rule instead (RowTextShift).
	constexpr float kRowTextShift = 4.0f;
	// Room above and below an underlined field's text, between it and its rule (pixels at 1080p).
	constexpr float kUnderlinedPadY = 4.0f;
	// Width (and height) of a field's icon, of the font size.
	constexpr float kFieldIconRatio = 0.9f;
	// A tick row's icon (Theme::RowIcon): its side, of the row's height, and the gap between
	// it and the row's first column (pixels at 1080p).
	constexpr float kRowIconRatio = 0.8f;
	constexpr float kRowIconGap = 6.0f;
	// A tick row's marks after its first cell (Theme::RowMark): each one's side, of the font size.
	constexpr float kRowMarkRatio = 0.8f;
	constexpr float kHeadingIconSide = 18.0f;          // pixels at 1080p: a list heading's or a label's icon (HeadingIconDrawer)
	constexpr float kHeadingLineIconRatio = 1.2f;      // of the heading font's size: the chest's drawing, 0.585 of its square, comes out about the capitals' height
	constexpr float kHeadingLineIconLineWidth = 1.5f;  // pixels at 1080p, as the tabs'

	struct FontFile
	{
		const wchar_t* name;
		float          size;   // pixels at 1080p, before scaling
		const wchar_t* segoe;  // Segoe UI file of the closest weight, for letters the font lacks
	};

	struct SkinFonts
	{
		const char* skin;  // for the log
		FontFile    body;
		FontFile    heading;
		float       windowsRatio;  // the size of the letters Windows' fonts draw, of the font's own
	};

	// Windows' fonts look large beside Jost and Oswald, so they are drawn smaller; Oswald is
	// small for its size (hence Vanilla's larger sizes), so more so beside it.
	constexpr SkinFonts kModernFonts{ "Modern",
		{ L"Jost-400-Book.ttf", 20.0f, L"segoeui.ttf" },
		{ L"Jost-500-Medium.ttf", 26.0f, L"seguisb.ttf" },
		22.0f / 24.0f };
	constexpr SkinFonts kVanillaFonts{ "Vanilla",
		{ L"Oswald-Regular.ttf", 24.0f, L"segoeui.ttf" },
		{ L"Oswald-SemiBold.ttf", 30.0f, L"seguisb.ttf" },
		20.0f / 24.0f };
	constexpr SkinFonts kNordicFonts{ "Nordic",
		{ L"Sovngarde-Light.ttf", 20.0f, L"segoeuil.ttf" },
		{ L"Sovngarde-Bold.ttf", 26.0f, L"segoeuib.ttf" },
		1.0f };
	// The font size Vanilla's row icons are sized by (pixels at 1080p): its body font's before
	// it grew to 24px, so the icons stayed as they were (RowIconSide, OutfitIconSide).
	constexpr float kVanillaIconFontSize = 22.0f;

	// The light grey of the game's scroll bar (#cccccc): its track's inner lines, and in Vanilla and
	// Nordic the thumb's rim and its fill while held (DrawSkinScrollbar).
	constexpr ImU32 kScrollLight = IM_COL32(204, 204, 204, 255);
	// Its track's edge down each side, a dark and a light 1px line; the thumb fills the track
	// between them (whole pixels at any resolution).
	constexpr float kScrollTrackEdge = 2.0f;

	// A texture and the size it is drawn at, in pixels at 1080p before scaling
	// (the PNGs are rendered at six to eight times that from the UIs' vector art).
	struct Ornament
	{
		Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> view;
		ImVec2                                           size;

		ImTextureID Id() const { return reinterpret_cast<ImTextureID>(view.Get()); }
	};

	// A piece icon: its PNG and each halving of it down to 1 pixel, one view each. ImGui's
	// sampler reads only a view's top level, so drawing from the smallest level still as wide
	// as the icon on screen keeps a large PNG smooth when drawn small.
	struct IconTexture
	{
		std::vector<Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>> levels;        // [0] the PNG, each next one half as wide
		float                                                         width = 0.0f;  // pixels of level 0

		ImTextureID Id(float a_side) const
		{
			std::size_t level = 0;
			while (level + 1 < levels.size() && width / static_cast<float>(1u << (level + 1)) >= a_side) {
				++level;
			}
			return reinterpret_cast<ImTextureID>(levels[level].Get());
		}
	};

	struct LoadedFonts
	{
		ImFont* body = nullptr;     // nullptr when the file is missing
		ImFont* heading = nullptr;  // nullptr when the file is missing
	};

	// Render thread only.
	ImFont*     g_defaultFont = nullptr;
	LoadedFonts g_modernFonts;
	LoadedFonts g_vanillaFonts;
	LoadedFonts g_nordicFonts;
	// Set once by SetTexts before the first frame that reads them, so the render thread reads
	// them unchanged.
	Theme::Texts g_texts;
	std::string  g_currentAndDefault = "Current Outfit\nDefault Outfit";  // the form mark tooltip of both

	Theme::Skin g_skin = Theme::Skin::kModern;  // skin of the frame being built
	float       g_scale = 1.0f;                 // its resolution scale, for hand-drawn ornaments
	float       g_itemSpacingY = 0.0f;          // its item spacing on the back buffer, before any push
	ImVec2      g_listReach{};                  // how far the open BeginList list runs past the content, left and right
	Ornament    g_cornerKnot{ nullptr, ImVec2(25.0f, 25.0f) };
	Ornament    g_headingRope{ nullptr, ImVec2(169.0f, 7.0f) };
	Ornament    g_tabRope{ nullptr, ImVec2(7.0f, 48.0f) };           // one repeat of NORDIC UI's level-up rope, tiled down the tab rule
	Ornament    g_vanillaEquipped{ nullptr, ImVec2(20.0f, 20.0f) };  // the game's equipped mark, a white mask tinted on draw
	Ornament    g_nordicEquipped{ nullptr, ImVec2(23.0f, 23.0f) };   // NORDIC UI's, in its own two colours
	Ornament    g_checkBox{ nullptr, ImVec2(22.0f, 22.0f) };         // the game's checkbox, in its own colours
	Ornament    g_checkMark{ nullptr, ImVec2(16.5f, 16.5f) };        // its tick, centred on the box (the game's ratio)
	Ornament    g_dropdownArrow{ nullptr, ImVec2(13.0f, 16.0f) };    // the game's option stepper arrow, turned to point down
	Ornament    g_selectArrow{ nullptr, ImVec2(15.0f, 16.0f) };      // NORDIC UI's MCM page arrow, a white mask tinted on draw
	Ornament    g_headingKnot{ nullptr, ImVec2(339.0f, 22.0f) };     // SkyUI's MCM header rule, a white mask tinted on draw; sized by DrawTextRule
	Ornament    g_scrollArrow{ nullptr, ImVec2(18.0f, 25.5f) };      // the game's scroll arrow, pointing up, in its own colours; as wide as the bar
	Ornament    g_vanillaCorner{ nullptr, ImVec2(43.5f, 43.5f) };    // the game's item card knot, top left (29 of its units at 1.5), a white mask tinted on draw
	Ornament    g_hoverGlow{ nullptr, ImVec2(0.0f, 0.0f) };          // a white ellipse fading out to its edges (MakeHoverGlow), stretched over a hovered row

	// A list's or dropdown's scroll bar fade (UpdateScrollbarFade), by the ImGui ID its
	// BeginList or BeginCombo was given.
	struct ScrollbarFade
	{
		float  alpha = 0.0f;
		bool   shown = false;  // alpha heads for 1 while set, else for 0
		double keptAt = 0.0;   // ImGui time the bar was last asked for, or the mouse last in the list
	};
	std::map<ImGuiID, ScrollbarFade> g_scrollbarFades;
	ImGuiID                          g_listFadeId = 0;   // the open BeginList list's entry
	ImGuiID                          g_comboFadeId = 0;  // the open BeginCombo dropdown's entry
	ImGuiID                          g_areaFadeId = 0;   // the open BeginScrollArea area's entry

	// Modern's colours in the frame being built. Render thread only.
	Theme::Palette g_palette;

	// The row icons by IconFile key, and the key an outfit row draws for one with no PNG;
	// loaded once. Render thread only.
	std::map<std::string, IconTexture, std::less<>> g_rowIcons;
	std::string                                     g_defaultIconKey;

	// The index of the mark of the tick row laid out last that the mouse is over
	// (Theme::RowMarkHovered); -1 for none. Render thread only.
	int g_hoveredRowMark = -1;

	// The text cut short under the mouse on the row laid out last (Theme::RowClippedText), which
	// is the caller's string, and whether the mouse has rested there for ImGui's short hover
	// delay; nullptr for none. Render thread only.
	const char* g_rowClipped = nullptr;
	bool        g_rowClippedDue = false;
	// The name (a tick row's first cell, a label) the row laid out last shows cut short, hovered
	// or not (Theme::RowClippedName); nullptr for none. Render thread only.
	const char* g_rowClippedName = nullptr;

	// The tooltip of the icon the mouse is over (RowIcon::tooltip, SubtitleRun::iconTooltip) and
	// the frame it was noted in, for Theme::ShowIconTooltip; nullptr for none. Render thread only.
	const char* g_iconTooltip = nullptr;
	int         g_iconTooltipFrame = -1;

	const SkinFonts& FontFilesOf(Theme::Skin a_skin)
	{
		switch (a_skin) {
		case Theme::Skin::kVanilla:
			return kVanillaFonts;
		case Theme::Skin::kNordic:
			return kNordicFonts;
		default:
			return kModernFonts;
		}
	}

	LoadedFonts& LoadedFontsOf(Theme::Skin a_skin)
	{
		switch (a_skin) {
		case Theme::Skin::kVanilla:
			return g_vanillaFonts;
		case Theme::Skin::kNordic:
			return g_nordicFonts;
		default:
			return g_modernFonts;
		}
	}

	// --- Fonts ----------------------------------------------------------------

	// Contract: the atlas reads glyphs from this data as they are first drawn,
	// so it is read once and kept for the whole process. Empty when missing.
	std::vector<unsigned char>& ReadFont(const std::filesystem::path& a_path)
	{
		static std::map<std::filesystem::path, std::vector<unsigned char>> cache;
		if (const auto it = cache.find(a_path); it != cache.end()) {
			return it->second;
		}
		std::vector<unsigned char> data;
		if (std::ifstream in{ a_path, std::ios::binary }) {
			data.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
		}
		return cache.emplace(a_path, std::move(data)).first->second;
	}

	std::vector<unsigned char>& FirstFont(const std::filesystem::path& a_folder, std::initializer_list<const wchar_t*> a_files)
	{
		static std::vector<unsigned char> none;
		for (const auto* file : a_files) {
			if (auto& data = ReadFont(a_folder / file); !data.empty()) {
				return data;
			}
		}
		return none;
	}

	ImFont* AddFont(std::vector<unsigned char>& a_data, float a_size, bool a_merge)
	{
		if (a_data.empty()) {
			return nullptr;
		}
		ImFontConfig config;
		config.MergeMode = a_merge;
		config.FontDataOwnedByAtlas = false;  // ReadFont's cache owns it
		return ImGui::GetIO().Fonts->AddFontFromMemoryTTF(a_data.data(), static_cast<int>(a_data.size()), a_size, &config);
	}

	// Letters the last added font lacks come from Windows: Segoe UI at a close
	// weight (Cyrillic, Greek), then Chinese, Japanese and Korean with Windows'
	// display language first, since they draw shared characters differently.
	// Contract: a_size is in the last added font's pixels, 0 for that font's own size; ImGui
	// draws a merged font at its size over that font's, whatever size the text is pushed at.
	void MergeWindowsFonts(const wchar_t* a_segoe, float a_size)
	{
		wchar_t    windows[MAX_PATH]{};
		const auto length = ::GetWindowsDirectoryW(windows, MAX_PATH);
		if (length == 0 || length >= MAX_PATH) {
			return;
		}
		const auto folder = std::filesystem::path(windows) / L"Fonts";
		auto       merge = [&](std::initializer_list<const wchar_t*> a_files) { AddFont(FirstFont(folder, a_files), a_size, true); };

		merge({ a_segoe, L"segoeui.ttf" });
		using Files = std::initializer_list<const wchar_t*>;
		const Files          chinese{ L"msyh.ttc", L"simsun.ttc" };
		const Files          japanese{ L"YuGothR.ttc", L"meiryo.ttc", L"msgothic.ttc" };
		const Files          korean{ L"malgun.ttf" };
		std::array<Files, 3> order{ chinese, japanese, korean };
		switch (PRIMARYLANGID(::GetUserDefaultUILanguage())) {
		case LANG_JAPANESE:
			order = { japanese, chinese, korean };
			break;
		case LANG_KOREAN:
			order = { korean, chinese, japanese };
			break;
		default:
			break;
		}
		for (const auto& files : order) {
			merge(files);
		}
	}

	ImFont* LoadFont(const std::filesystem::path& a_folder, const FontFile& a_file, float a_windowsRatio)
	{
		auto* font = AddFont(ReadFont(a_folder / a_file.name), a_file.size, false);
		if (font) {
			MergeWindowsFonts(a_file.segoe, a_file.size * a_windowsRatio);
		}
		return font;
	}

	void LoadSkinFonts(Theme::Skin a_skin, const std::filesystem::path& a_fontFolder)
	{
		const auto& files = FontFilesOf(a_skin);
		auto&       loaded = LoadedFontsOf(a_skin);
		const auto  folder = std::filesystem::current_path() / a_fontFolder;
		loaded.body = LoadFont(folder, files.body, files.windowsRatio);
		loaded.heading = LoadFont(folder, files.heading, files.windowsRatio);
		if (loaded.body && loaded.heading) {
			logger::info("{} fonts loaded", files.skin);
		} else {
			logger::warn("{} fonts missing in {}; the skin uses the default font", files.skin, folder.string());
		}
	}

	// The size of field labels and list headings, of the body font's: kNordicLabelRatio in Nordic,
	// the small font's otherwise.
	float LabelFontRatio()
	{
		return g_skin == Theme::Skin::kNordic ? kNordicLabelRatio : kSmallFontRatio;
	}

	// The font of field labels, their help marks, column labels and list headings
	// (LabelFontRatio); count lines and the links take the small font. Pop with ImGui::PopFont.
	void PushLabelFont()
	{
		ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * LabelFontRatio());
	}

	// --- Textures -------------------------------------------------------------

	// Decodes a PNG with Windows Imaging Component into straight-alpha RGBA.
	// Contract: COM must be initialised on the calling thread.
	HRESULT DecodePng(IWICImagingFactory* a_wic, const wchar_t* a_path, UINT& a_width, UINT& a_height, std::vector<std::uint8_t>& a_pixels)
	{
		using Microsoft::WRL::ComPtr;
		ComPtr<IWICBitmapDecoder> decoder;
		if (const auto hr = a_wic->CreateDecoderFromFilename(a_path, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder); FAILED(hr)) {
			return hr;
		}
		ComPtr<IWICBitmapFrameDecode> frame;
		if (const auto hr = decoder->GetFrame(0, &frame); FAILED(hr)) {
			return hr;
		}
		ComPtr<IWICFormatConverter> converter;
		if (const auto hr = a_wic->CreateFormatConverter(&converter); FAILED(hr)) {
			return hr;
		}
		if (const auto hr = converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom); FAILED(hr)) {
			return hr;
		}
		if (const auto hr = converter->GetSize(&a_width, &a_height); FAILED(hr)) {
			return hr;
		}
		const UINT stride = a_width * 4;
		a_pixels.resize(static_cast<std::size_t>(stride) * a_height);
		return converter->CopyPixels(nullptr, stride, static_cast<UINT>(a_pixels.size()), a_pixels.data());
	}

	HRESULT CreateTexture(ID3D11Device* a_device, UINT a_width, UINT a_height, const std::uint8_t* a_pixels, ID3D11ShaderResourceView** a_view)
	{
		D3D11_TEXTURE2D_DESC desc{};
		desc.Width = a_width;
		desc.Height = a_height;
		desc.MipLevels = 1;
		desc.ArraySize = 1;
		desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		desc.SampleDesc.Count = 1;
		desc.Usage = D3D11_USAGE_IMMUTABLE;
		desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
		D3D11_SUBRESOURCE_DATA                  data{ a_pixels, a_width * 4, 0 };
		Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
		if (const auto hr = a_device->CreateTexture2D(&desc, &data, &texture); FAILED(hr)) {
			return hr;
		}
		return a_device->CreateShaderResourceView(texture.Get(), nullptr, a_view);
	}

	// Contract: render thread, on the game's D3D11 device; the view lives as
	// long as the process. Stays null (with a warning) when the file is missing.
	void LoadOrnament(ID3D11Device* a_device, IWICImagingFactory* a_wic, const std::filesystem::path& a_folder, const wchar_t* a_file, Ornament& a_out)
	{
		const auto                path = a_folder / a_file;
		UINT                      width = 0;
		UINT                      height = 0;
		std::vector<std::uint8_t> pixels;
		auto                      hr = DecodePng(a_wic, path.c_str(), width, height, pixels);
		if (SUCCEEDED(hr)) {
			hr = CreateTexture(a_device, width, height, pixels.data(), a_out.view.GetAddressOf());
		}
		if (FAILED(hr)) {
			a_out.view.Reset();
			logger::warn("Could not load {} (HRESULT {:#x}); the skin draws a plain stand-in instead", path.string(), static_cast<unsigned>(hr));
		}
	}

	// Straight-alpha RGBA at half the width and height (at least 1), each pixel the mean of a 2x2
	// block, its colour weighted by alpha so transparent pixels lend none.
	std::vector<std::uint8_t> HalveImage(const std::vector<std::uint8_t>& a_pixels, UINT a_width, UINT a_height)
	{
		const UINT                width = (std::max)(1u, a_width / 2);
		const UINT                height = (std::max)(1u, a_height / 2);
		std::vector<std::uint8_t> half(static_cast<std::size_t>(width) * height * 4);
		for (UINT y = 0; y < height; ++y) {
			for (UINT x = 0; x < width; ++x) {
				std::array<unsigned, 4> sum{};  // alpha-weighted red, green and blue, then alpha
				for (UINT dy = 0; dy < 2; ++dy) {
					for (UINT dx = 0; dx < 2; ++dx) {
						const UINT  sx = (std::min)(x * 2 + dx, a_width - 1);
						const UINT  sy = (std::min)(y * 2 + dy, a_height - 1);
						const auto* pixel = &a_pixels[(static_cast<std::size_t>(sy) * a_width + sx) * 4];
						for (int c = 0; c < 3; ++c) {
							sum[c] += pixel[c] * pixel[3];
						}
						sum[3] += pixel[3];
					}
				}
				auto* out = &half[(static_cast<std::size_t>(y) * width + x) * 4];
				for (int c = 0; c < 3; ++c) {
					out[c] = static_cast<std::uint8_t>(sum[3] > 0 ? sum[c] / sum[3] : 0);
				}
				out[3] = static_cast<std::uint8_t>((sum[3] + 2) / 4);
			}
		}
		return half;
	}

	// Contract: render thread, on the game's D3D11 device.
	HRESULT CreateIconTexture(ID3D11Device* a_device, UINT a_width, UINT a_height, std::vector<std::uint8_t> a_pixels, IconTexture& a_out)
	{
		std::vector<std::vector<std::uint8_t>> images;
		images.push_back(std::move(a_pixels));
		for (UINT width = a_width, height = a_height; width > 1 || height > 1; width = (std::max)(1u, width / 2), height = (std::max)(1u, height / 2)) {
			images.push_back(HalveImage(images.back(), width, height));
		}
		std::vector<D3D11_SUBRESOURCE_DATA> data;
		for (std::size_t level = 0; level < images.size(); ++level) {
			data.push_back({ images[level].data(), (std::max)(1u, a_width >> level) * 4, 0 });
		}
		D3D11_TEXTURE2D_DESC desc{};
		desc.Width = a_width;
		desc.Height = a_height;
		desc.MipLevels = static_cast<UINT>(images.size());
		desc.ArraySize = 1;
		desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		desc.SampleDesc.Count = 1;
		desc.Usage = D3D11_USAGE_IMMUTABLE;
		desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
		Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
		if (const auto hr = a_device->CreateTexture2D(&desc, data.data(), &texture); FAILED(hr)) {
			return hr;
		}
		for (UINT level = 0; level < desc.MipLevels; ++level) {
			D3D11_SHADER_RESOURCE_VIEW_DESC view{};
			view.Format = desc.Format;
			view.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
			view.Texture2D.MostDetailedMip = level;
			view.Texture2D.MipLevels = 1;
			Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> levelView;
			if (const auto hr = a_device->CreateShaderResourceView(texture.Get(), &view, &levelView); FAILED(hr)) {
				return hr;
			}
			a_out.levels.push_back(std::move(levelView));
		}
		a_out.width = static_cast<float>(a_width);
		return S_OK;
	}

	// Contract: render thread, once, on the game's D3D11 device; the textures live as long as
	// the process. A PNG that does not load is left out, with a warning.
	void LoadRowIcons(ID3D11Device* a_device, IWICImagingFactory* a_wic, std::vector<Theme::IconFile> a_icons)
	{
		for (auto& file : a_icons) {
			UINT                      width = 0;
			UINT                      height = 0;
			std::vector<std::uint8_t> pixels;
			IconTexture               texture;
			auto                      hr = DecodePng(a_wic, file.path.c_str(), width, height, pixels);
			if (SUCCEEDED(hr)) {
				hr = CreateIconTexture(a_device, width, height, std::move(pixels), texture);
			}
			if (FAILED(hr)) {
				logger::warn("Could not load the row icon {} (HRESULT {:#x}); its rows show none", file.key, static_cast<unsigned>(hr));
				continue;
			}
			g_rowIcons.insert_or_assign(std::move(file.key), std::move(texture));
		}
		logger::info("Loaded {} row icon(s)", g_rowIcons.size());
	}

	// A white ellipse filling the texture, opaque at its centre and fading to nothing at its
	// edges, made here rather than shipped: stretched over a hovered row, it lights the row
	// as SkyUI lights its MCM title bar.
	// Contract: render thread, on the game's D3D11 device; the view lives as long as the
	// process. Stays null (with a warning) when the device refuses it.
	void MakeHoverGlow(ID3D11Device* a_device)
	{
		constexpr UINT  kWidth = 128;  // texels; drawn stretched and filtered, so a small one stays smooth
		constexpr UINT  kHeight = 32;
		constexpr float kFalloff = 3.0f;  // of the Gaussian: how fast it fades from the centre

		const float               edge = std::exp(-kFalloff);  // the Gaussian at the ellipse's edge, taken off so it ends at 0
		std::vector<std::uint8_t> pixels(static_cast<std::size_t>(kWidth) * kHeight * 4);
		for (UINT y = 0; y < kHeight; ++y) {
			for (UINT x = 0; x < kWidth; ++x) {
				const float dx = (static_cast<float>(x) + 0.5f) / kWidth * 2.0f - 1.0f;
				const float dy = (static_cast<float>(y) + 0.5f) / kHeight * 2.0f - 1.0f;
				const float r2 = dx * dx + dy * dy;
				const float alpha = r2 < 1.0f ? (std::exp(-kFalloff * r2) - edge) / (1.0f - edge) : 0.0f;
				auto*       texel = &pixels[(static_cast<std::size_t>(y) * kWidth + x) * 4];
				texel[0] = texel[1] = texel[2] = 255;
				texel[3] = static_cast<std::uint8_t>(std::lround(alpha * 255.0f));
			}
		}
		if (const auto hr = CreateTexture(a_device, kWidth, kHeight, pixels.data(), g_hoverGlow.view.GetAddressOf()); FAILED(hr)) {
			g_hoverGlow.view.Reset();
			logger::warn("Could not make the row hover texture (HRESULT {:#x}); hovered rows get a flat tint instead", static_cast<unsigned>(hr));
		}
	}

	// --- Styles ---------------------------------------------------------------

	// Tailor 3.0's curve, shared by every skin: 1 up to 1080p, growing to 1.75
	// at 2160p.
	float ResolutionScale(float a_height)
	{
		if (a_height <= 1080.0f) {
			return 1.0f;
		}
		if (a_height <= 1440.0f) {
			return 1.0f + (a_height - 1080.0f) / 1080.0f;
		}
		return (std::min)(1.75f, 4.0f / 3.0f + (a_height - 1440.0f) * (1.75f - 4.0f / 3.0f) / 720.0f);
	}

	constexpr ImU32 WithAlpha(ImU32 a_color, unsigned a_alpha)
	{
		return (a_color & ~IM_COL32_A_MASK) | (a_alpha << IM_COL32_A_SHIFT);
	}

	// A palette colour, 0xRRGGBBAA, as ImGui packs one.
	constexpr ImU32 PaletteColor(std::uint32_t a_rgba)
	{
		return IM_COL32((a_rgba >> 24) & 0xFF, (a_rgba >> 16) & 0xFF, (a_rgba >> 8) & 0xFF, a_rgba & 0xFF);
	}

	// Field labels' grey: the palette's label colour.
	ImU32 LabelGrey()
	{
		return PaletteColor(g_palette.label);
	}

	// A name inside greyed text or a link: the palette's emphasis when `a_lit`, a little darker
	// otherwise, so it stands out of the grey without outshining the text. A colour for
	// GetColorU32 or PushStyleColor, which apply the style alpha.
	ImVec4 EmphasisColor(bool a_lit)
	{
		constexpr float kUnlit = 0.85f;  // of each of the red, green and blue, not of the opacity

		ImVec4 color = ImGui::ColorConvertU32ToFloat4(PaletteColor(g_palette.emphasis));
		if (!a_lit) {
			color.x *= kUnlit;
			color.y *= kUnlit;
			color.z *= kUnlit;
		}
		return color;
	}

	// The red of error text and fields: the palette's.
	ImU32 ErrorRed()
	{
		return PaletteColor(g_palette.error);
	}

	// Vanilla's and Nordic's ornaments and select arrow: the palette's accent.
	ImU32 OrnamentColor()
	{
		return PaletteColor(g_palette.accent);
	}

	// Modern: Tailor 3.0's spacing with Edge UI's nearly square frames, in the palette's colours.
	// The fills of fields, buttons and the scroll bar are the text colour, faint.
	void SetModernStyle(ImGuiStyle& a_style, const Theme::Palette& a_palette)
	{
		constexpr float kRounding = 2.0f;        // every frame's corners (pixels at 1080p)
		constexpr float kControlHeight = 36.0f;  // a field's or button's height (pixels at 1080p)
		// Alphas out of 255: of the text colour for the faint fills, of black for a list's
		// backdrop and the dimming behind a popup, of the accent for selected text.
		constexpr unsigned kFill1 = 8;
		constexpr unsigned kFill2 = 15;
		constexpr unsigned kFill3 = 26;
		constexpr unsigned kFrameFill = 10;
		constexpr unsigned kScrollGrab = 56;
		constexpr unsigned kListBackdrop = 64;
		constexpr unsigned kModalDim = 150;
		constexpr unsigned kTextSelection = 64;

		a_style.WindowRounding = 0.0f;
		a_style.ChildRounding = kRounding;
		a_style.FrameRounding = kRounding;
		a_style.PopupRounding = kRounding;
		a_style.GrabRounding = kRounding;
		a_style.ScrollbarRounding = kRounding;
		a_style.WindowBorderSize = 1.0f;
		a_style.ChildBorderSize = 1.0f;
		a_style.FrameBorderSize = 1.0f;
		a_style.PopupBorderSize = 1.0f;
		a_style.WindowPadding = ImVec2(24.0f, 20.0f);
		a_style.FramePadding = ImVec2(14.0f, (kControlHeight - kModernFonts.body.size) / 2.0f);
		a_style.ItemSpacing = ImVec2(10.0f, 10.0f);
		a_style.ItemInnerSpacing = ImVec2(8.0f, 6.0f);
		a_style.ScrollbarSize = 12.0f;
		a_style.ScrollbarPadding = 3.0f;
		a_style.GrabMinSize = 20.0f;
		a_style.DisabledAlpha = 0.45f;
		a_style.SelectableTextAlign = ImVec2(0.0f, 0.5f);

		const ImU32 text = PaletteColor(a_palette.text);
		const ImU32 accent = PaletteColor(a_palette.accent);
		const ImU32 accentLight = PaletteColor(a_palette.accentLight);
		const ImU32 rule = PaletteColor(a_palette.rule);
		auto        set = [&](ImGuiCol a_index, ImU32 a_color) { a_style.Colors[a_index] = ImGui::ColorConvertU32ToFloat4(a_color); };
		set(ImGuiCol_Text, text);
		set(ImGuiCol_TextDisabled, PaletteColor(a_palette.label));
		set(ImGuiCol_WindowBg, PaletteColor(a_palette.window));
		set(ImGuiCol_ChildBg, IM_COL32(0, 0, 0, kListBackdrop));
		set(ImGuiCol_PopupBg, PaletteColor(a_palette.surface));
		set(ImGuiCol_ModalWindowDimBg, IM_COL32(0, 0, 0, kModalDim));
		set(ImGuiCol_Border, rule);
		set(ImGuiCol_FrameBg, WithAlpha(text, kFrameFill));
		set(ImGuiCol_FrameBgHovered, WithAlpha(text, kFill2));
		set(ImGuiCol_FrameBgActive, WithAlpha(text, kFill2));
		set(ImGuiCol_Button, WithAlpha(text, kFill1));
		set(ImGuiCol_ButtonHovered, WithAlpha(text, kFill2));
		set(ImGuiCol_ButtonActive, WithAlpha(text, kFill3));
		set(ImGuiCol_Header, PaletteColor(a_palette.selected));
		set(ImGuiCol_HeaderHovered, PaletteColor(a_palette.hover));
		set(ImGuiCol_HeaderActive, WithAlpha(text, kFill3));
		set(ImGuiCol_CheckMark, accent);
		set(ImGuiCol_SliderGrab, accent);
		set(ImGuiCol_SliderGrabActive, accentLight);
		set(ImGuiCol_Separator, rule);
		set(ImGuiCol_SeparatorHovered, accent);
		set(ImGuiCol_NavCursor, accent);
		set(ImGuiCol_InputTextCursor, accentLight);
		set(ImGuiCol_ScrollbarBg, WithAlpha(text, kFill1));
		set(ImGuiCol_ScrollbarGrab, WithAlpha(text, kScrollGrab));
		set(ImGuiCol_ScrollbarGrabHovered, accent);
		set(ImGuiCol_ScrollbarGrabActive, accentLight);
		set(ImGuiCol_TextSelectedBg, WithAlpha(accent, kTextSelection));
	}

	// Shared shape of the Vanilla and Nordic skins: no rounding, one-pixel rules.
	void SetSquareFrames(ImGuiStyle& a_style)
	{
		a_style.WindowRounding = 0.0f;
		a_style.ChildRounding = 0.0f;
		a_style.FrameRounding = 0.0f;
		a_style.PopupRounding = 0.0f;
		a_style.GrabRounding = 0.0f;
		a_style.ScrollbarRounding = 0.0f;
		a_style.WindowBorderSize = 1.0f;
		a_style.ChildBorderSize = 1.0f;
		a_style.FrameBorderSize = 1.0f;
		a_style.PopupBorderSize = 1.0f;
		a_style.WindowPadding = kSquareWindowPadding;
		a_style.FramePadding = ImVec2(10.0f, 6.0f);
		a_style.ItemSpacing = ImVec2(10.0f, 8.0f);
		a_style.ItemInnerSpacing = ImVec2(8.0f, 6.0f);
		a_style.ScrollbarSize = 20.0f;  // the game's scroll bar art (DrawSkinScrollbar), 16px at 1080p, with its side margins
		a_style.GrabMinSize = 16.0f;
		a_style.DisabledAlpha = 0.45f;
	}

	// Vanilla's and Nordic's colours, from the palette: the text colour, faint, for the fills
	// of fields, buttons, rows and the scroll bar. Colours the palette of either skin has no
	// key for (the dimming behind a popup, the clear fills) stay fixed.
	void SetSquareColors(ImGuiStyle& a_style, const Theme::Palette& a_palette)
	{
		// Alphas of the text colour, out of 255.
		constexpr unsigned kTint1 = 15;
		constexpr unsigned kTint2 = 35;
		constexpr unsigned kTint3 = 60;

		const ImU32 text = PaletteColor(a_palette.text);
		const ImU32 rule = PaletteColor(a_palette.rule);
		auto        set = [&](ImGuiCol a_index, ImU32 a_color) { a_style.Colors[a_index] = ImGui::ColorConvertU32ToFloat4(a_color); };
		set(ImGuiCol_Text, text);
		set(ImGuiCol_TextDisabled, PaletteColor(a_palette.label));
		set(ImGuiCol_WindowBg, PaletteColor(a_palette.window));
		set(ImGuiCol_ChildBg, IM_COL32(0, 0, 0, 0));
		set(ImGuiCol_PopupBg, PaletteColor(a_palette.surface));
		set(ImGuiCol_ModalWindowDimBg, IM_COL32(0, 0, 0, 51));  // a faint black (0.2) behind a popup
		set(ImGuiCol_Border, rule);
		set(ImGuiCol_FrameBg, WithAlpha(text, kTint1));
		set(ImGuiCol_FrameBgHovered, WithAlpha(text, kTint2));
		set(ImGuiCol_FrameBgActive, WithAlpha(text, kTint3));
		set(ImGuiCol_Button, IM_COL32(0, 0, 0, 0));
		set(ImGuiCol_ButtonHovered, WithAlpha(text, kTint2));
		set(ImGuiCol_ButtonActive, WithAlpha(text, kTint3));
		set(ImGuiCol_Header, WithAlpha(text, kTint2));
		set(ImGuiCol_HeaderHovered, WithAlpha(text, kTint2));
		set(ImGuiCol_HeaderActive, WithAlpha(text, kTint3));
		set(ImGuiCol_CheckMark, PaletteColor(a_palette.accent));
		set(ImGuiCol_Separator, rule);
		set(ImGuiCol_NavCursor, text);
		set(ImGuiCol_InputTextCursor, text);
		set(ImGuiCol_ScrollbarBg, IM_COL32(0, 0, 0, 0));
		set(ImGuiCol_ScrollbarGrab, WithAlpha(text, kTint3));
		set(ImGuiCol_ScrollbarGrabHovered, rule);
		set(ImGuiCol_ScrollbarGrabActive, text);
		set(ImGuiCol_TextSelectedBg, WithAlpha(text, kTint3));
	}

	// The game's own menus: square black glass, white text, thin grey rules,
	// buttons that are only text until hovered.
	void SetVanillaStyle(ImGuiStyle& a_style, const Theme::Palette& a_palette)
	{
		SetSquareFrames(a_style);
		a_style.WindowBorderSize = 0.0f;               // DecorateWindow draws the main window's frame
		a_style.WindowPadding = ImVec2(36.0f, 24.0f);  // room beside the corner knots (DrawVanillaCorners); the tabs go below them (TabTopGap)
		SetSquareColors(a_style, a_palette);
	}

	// NORDIC UI: smoked black panel with no outline (corner ornaments instead), white text,
	// grey labels, grey highlights.
	void SetNordicStyle(ImGuiStyle& a_style, const Theme::Palette& a_palette)
	{
		SetSquareFrames(a_style);
		a_style.WindowBorderSize = 0.0f;
		a_style.WindowPadding = ImVec2(32.0f, 22.0f);  // room for the corner ornaments and the larger select arrow (SelectArrowSize)
		SetSquareColors(a_style, a_palette);
	}

	// --- Ornaments ------------------------------------------------------------

	// NORDIC UI's knotwork corner; the top-left texture is mirrored into the
	// other corners by drawing it from the corner inwards. Without the texture:
	// two nested L shapes and a small square. a_x / a_y (+1 or -1) point inwards.
	void DrawCornerKnot(ImDrawList* a_draw, ImVec2 a_corner, float a_x, float a_y)
	{
		if (g_cornerKnot.view) {
			const float  inset = 3.0f * g_scale;
			const ImVec2 start(a_corner.x + a_x * inset, a_corner.y + a_y * inset);
			const ImVec2 end(start.x + a_x * g_cornerKnot.size.x * g_scale, start.y + a_y * g_cornerKnot.size.y * g_scale);
			a_draw->AddImage(g_cornerKnot.Id(), start, end, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), ImGui::GetColorU32(OrnamentColor()));
			return;
		}
		const float inset = 6.0f * g_scale;
		const float outer = 16.0f * g_scale;
		const float inner = 9.0f * g_scale;
		const float gap = 4.0f * g_scale;
		const float box = 3.0f * g_scale;
		const float thick = (std::max)(1.0f, g_scale);
		const auto  color = ImGui::GetColorU32(OrnamentColor());
		const auto  at = [&](float a_dx, float a_dy) { return ImVec2(a_corner.x + a_x * a_dx, a_corner.y + a_y * a_dy); };

		const ImVec2 outerL[] = { at(inset + outer, inset), at(inset, inset), at(inset, inset + outer) };
		a_draw->AddPolyline(outerL, 3, color, ImDrawFlags_None, thick);
		const float  in = inset + gap;
		const ImVec2 innerL[] = { at(in + inner, in), at(in, in), at(in, in + inner) };
		a_draw->AddPolyline(innerL, 3, color, ImDrawFlags_None, thick);
		const ImVec2 a = at(in + gap, in + gap);
		const ImVec2 b = at(in + gap + box, in + gap + box);
		a_draw->AddRectFilled(ImVec2((std::min)(a.x, b.x), (std::min)(a.y, b.y)), ImVec2((std::max)(a.x, b.x), (std::max)(a.y, b.y)), color);
	}

	// NORDIC UI's rope under the heading. Without the texture: a thin rule
	// with a small diamond at its centre.
	void DrawHeadingRule()
	{
		const float half = ImGui::GetContentRegionAvail().x * 0.3f;
		const float diamond = 3.5f * g_scale;
		const float height = 8.0f * g_scale;
		const auto  origin = ImGui::GetCursorScreenPos();
		const float centreX = origin.x + ImGui::GetContentRegionAvail().x * 0.5f;
		const float y = origin.y + height * 0.5f;
		auto*       draw = ImGui::GetWindowDrawList();

		if (g_headingRope.view) {
			const ImVec2 halfSize(g_headingRope.size.x * g_scale * 0.5f, g_headingRope.size.y * g_scale * 0.5f);
			draw->AddImage(g_headingRope.Id(), ImVec2(centreX - halfSize.x, y - halfSize.y), ImVec2(centreX + halfSize.x, y + halfSize.y),
				ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), ImGui::GetColorU32(OrnamentColor()));
			ImGui::Dummy(ImVec2(0.0f, height));
			return;
		}

		draw->AddLine(ImVec2(centreX - half, y), ImVec2(centreX - diamond * 2.0f, y), ImGui::GetColorU32(ImGuiCol_Border));
		draw->AddLine(ImVec2(centreX + diamond * 2.0f, y), ImVec2(centreX + half, y), ImGui::GetColorU32(ImGuiCol_Border));
		draw->AddQuadFilled(ImVec2(centreX, y - diamond), ImVec2(centreX + diamond, y), ImVec2(centreX, y + diamond),
			ImVec2(centreX - diamond, y), ImGui::GetColorU32(OrnamentColor()));
		ImGui::Dummy(ImVec2(0.0f, height));
	}

	// The rule after a list heading's text, from `a_left` to `a_right` on `a_midY`. Vanilla and
	// Nordic with its texture: SkyUI's MCM header rule in the heading's grey, its knot at the left
	// end and its double line stretched to its closed right end. Otherwise, or `a_plain`, a 1px
	// line in the border colour.
	void DrawTextRule(ImDrawList* a_draw, float a_left, float a_right, float a_midY, bool a_plain = false)
	{
		constexpr float kKnotHeightRatio = 0.7f;  // the art's height, of the heading text's size (the MCM's to its header text)
		// Where the knot ends and where the line's closed end starts, of the art's width (its vector shape).
		constexpr float kKnotEnd = 23.0f / 226.25f;
		constexpr float kCapStart = 221.55f / 226.25f;

		if (a_right <= a_left) {
			return;
		}
		const float height = FontFilesOf(g_skin).body.size * LabelFontRatio() * kKnotHeightRatio * g_scale;
		const float aspect = g_headingKnot.size.x / g_headingKnot.size.y;
		const float knotWidth = height * aspect * kKnotEnd;
		const float capWidth = height * aspect * (1.0f - kCapStart);
		if (a_plain || g_skin == Theme::Skin::kModern || !g_headingKnot.view || a_right - a_left < knotWidth + capWidth) {
			const float y = std::floor(a_midY) + 0.5f;  // on a pixel's centre, so a 1px line stays sharp
			a_draw->AddLine(ImVec2(a_left, y), ImVec2(a_right, y), ImGui::GetColorU32(ImGuiCol_Border));
			return;
		}
		const float top = std::floor(a_midY - height * 0.5f);
		const float bottom = top + height;
		const ImU32 color = ImGui::GetColorU32(ImGuiCol_TextDisabled);
		a_draw->AddImage(g_headingKnot.Id(), ImVec2(a_left, top), ImVec2(a_left + knotWidth, bottom), ImVec2(0.0f, 0.0f), ImVec2(kKnotEnd, 1.0f), color);
		a_draw->AddImage(g_headingKnot.Id(), ImVec2(a_left + knotWidth, top), ImVec2(a_right - capWidth, bottom), ImVec2(kKnotEnd, 0.0f), ImVec2(kCapStart, 1.0f), color);
		a_draw->AddImage(g_headingKnot.Id(), ImVec2(a_right - capWidth, top), ImVec2(a_right, bottom), ImVec2(kCapStart, 0.0f), ImVec2(1.0f, 1.0f), color);
	}

	// Vanilla and Nordic draw the game's scroll bar when its arrow's texture loaded.
	bool HasSkinScrollbar()
	{
		return g_skin != Theme::Skin::kModern && g_scrollArrow.view;
	}

	// `a_color` with its alpha scaled by `a_alpha` (0 to 1), through the style alpha as
	// ImGui::GetColorU32 applies it.
	ImU32 FadedColor(ImU32 a_color, float a_alpha)
	{
		const auto alpha = static_cast<unsigned>(std::lround((a_color >> IM_COL32_A_SHIFT) * a_alpha));
		return ImGui::GetColorU32(WithAlpha(a_color, alpha));
	}

	// The game's scroll bar track from `a_min` to `a_max` (whole pixels), laid out as its art but
	// with every line 1px at any resolution: down each side a dark line, then a light one, and a
	// faint white between them; all at `a_alpha` of their colours.
	void DrawScrollTrack(ImDrawList* a_draw, ImVec2 a_min, ImVec2 a_max, float a_alpha)
	{
		constexpr ImU32 kDark = IM_COL32(51, 51, 51, 255);    // #333333
		constexpr ImU32 kFill = IM_COL32(255, 255, 255, 51);  // white at 0.2

		const ImU32 dark = FadedColor(kDark, a_alpha);
		const ImU32 light = FadedColor(kScrollLight, a_alpha);
		const float top = a_min.y;
		const float bottom = a_max.y;
		a_draw->AddRectFilled(ImVec2(a_min.x, top), ImVec2(a_min.x + 1.0f, bottom), dark);
		a_draw->AddRectFilled(ImVec2(a_min.x + 1.0f, top), ImVec2(a_min.x + kScrollTrackEdge, bottom), light);
		a_draw->AddRectFilled(ImVec2(a_min.x + kScrollTrackEdge, top), ImVec2(a_max.x - kScrollTrackEdge, bottom), FadedColor(kFill, a_alpha));
		a_draw->AddRectFilled(ImVec2(a_max.x - kScrollTrackEdge, top), ImVec2(a_max.x - 1.0f, bottom), light);
		a_draw->AddRectFilled(ImVec2(a_max.x - 1.0f, top), ImVec2(a_max.x, bottom), dark);
	}

	// Where the scroll bar fade of the list or dropdown `a_id` stands, 0 (hidden) to 1.
	float ScrollbarFadeAlpha(ImGuiID a_id)
	{
		const auto it = g_scrollbarFades.find(a_id);
		return it == g_scrollbarFades.end() ? 0.0f : it->second.alpha;
	}

	// Pushes the scroll bar colours for the window the next Begin opens: clear when the skin
	// draws its own bar over ImGui's (DrawSkinScrollbar), else ImGui's own at the fade of the
	// list or dropdown `a_id` (UpdateScrollbarFade). ImGui still handles the bar's clicks and
	// drags at any alpha, so the mouse over the hidden bar can bring it back. Returns how many
	// colours it pushed, for ImGui::PopStyleColor right after that Begin.
	int PushScrollbarColors(ImGuiID a_id)
	{
		constexpr ImGuiCol kColors[] = { ImGuiCol_ScrollbarBg, ImGuiCol_ScrollbarGrab, ImGuiCol_ScrollbarGrabHovered, ImGuiCol_ScrollbarGrabActive };

		const float alpha = HasSkinScrollbar() ? 0.0f : ScrollbarFadeAlpha(a_id);
		for (const ImGuiCol color : kColors) {
			ImVec4 faded = ImGui::GetStyleColorVec4(color);
			faded.w *= alpha;
			ImGui::PushStyleColor(color, faded);
		}
		return static_cast<int>(std::size(kColors));
	}

	// Moves the scroll bar fade of the current window, the list or dropdown `a_id`, one frame on
	// and returns its alpha. The bar is asked for by a wheel turn over the window, the mouse over
	// the bar or a drag of its thumb; once shown it stays while the mouse is in the window and
	// hides kScrollbarHideDelay after the mouse left, or at once when the window stops scrolling.
	// The window counts as under the mouse over a child of it too (a list in a scroll area), as
	// ImGui hands the wheel on from a child that does not scroll. A window appearing starts hidden.
	// Contract: inside the window, before its End; render thread. Modern's bar, ImGui's own,
	// takes the alpha at the window's next Begin (PushScrollbarColors), a frame later.
	float UpdateScrollbarFade(ImGuiID a_id)
	{
		const ImGuiContext& g = *ImGui::GetCurrentContext();
		ImGuiWindow*        window = ImGui::GetCurrentWindow();
		ScrollbarFade&      fade = g_scrollbarFades[a_id];
		if (window->Appearing) {
			fade = {};
		}
		const double now = ImGui::GetTime();
		// The mouse in the window or a child of it, no popup or other window over it.
		const bool hovered = g.HoveredWindow && ImGui::IsWindowChildOf(g.HoveredWindow, window, false);
		if (!window->ScrollbarY || window->ScrollMax.y <= 0.0f) {  // a bar kept while nothing scrolls (BeginScrollArea) stays hidden
			fade.shown = false;
		} else if ((hovered && (g.IO.MouseWheel != 0.0f || ImGui::GetWindowScrollbarRect(window, ImGuiAxis_Y).Contains(g.IO.MousePos))) ||
				   g.ActiveId == ImGui::GetWindowScrollbarID(window, ImGuiAxis_Y)) {
			fade.shown = true;
			fade.keptAt = now;
		} else if (fade.shown && hovered) {
			fade.keptAt = now;
		} else if (fade.shown && now - fade.keptAt >= kScrollbarHideDelay) {
			fade.shown = false;
		}
		const float target = fade.shown ? 1.0f : 0.0f;
		const float step = g.IO.DeltaTime / (fade.shown ? kScrollbarFadeIn : kScrollbarFadeOut);
		fade.alpha = fade.alpha < target ? (std::min)(target, fade.alpha + step) : (std::max)(target, fade.alpha - step);
		return fade.alpha;
	}

	// The game's scroll bar over the current window's vertical one, a margin in from its sides,
	// on whole pixels: an up arrow at its top, a down arrow (the same art flipped) at its bottom,
	// the track between them (DrawScrollTrack), and a thumb with a 1px rim in the track's light
	// grey, filled in the style's scroll bar grab colours, in that grey while held; the whole at
	// `a_alpha` (UpdateScrollbarFade), nothing at 0.
	// Contract: inside the window, before its End (EndChild, ImGui::EndCombo); render thread. It
	// mirrors ImGui 1.92.7's internals: GetWindowScrollbarRect for the bar, and ScrollbarEx's
	// grab arithmetic for the thumb, laid between the arrows, so near the ends the thumb drawn
	// sits up to an arrow's height off ImGui's unseen one.
	void DrawSkinScrollbar(float a_alpha)
	{
		constexpr float kSideMargin = 2.0f;  // left and right of the art, inside ImGui's bar (pixels at 1080p)

		ImGuiWindow* window = ImGui::GetCurrentWindow();
		if (!HasSkinScrollbar() || !window || !window->ScrollbarY || a_alpha <= 0.0f) {
			return;
		}
		const ImRect imguiBar = ImGui::GetWindowScrollbarRect(window, ImGuiAxis_Y);
		const ImRect bar(std::round(imguiBar.Min.x + kSideMargin * g_scale), std::round(imguiBar.Min.y), std::round(imguiBar.Max.x - kSideMargin * g_scale),
			std::round(imguiBar.Max.y));
		const float  width = bar.GetWidth();
		if (width <= 0.0f || bar.GetHeight() <= 0.0f) {
			return;
		}
		const float arrowHeight = std::round((std::min)(width * g_scrollArrow.size.y / g_scrollArrow.size.x, bar.GetHeight() * 0.25f));
		const float trackTop = bar.Min.y + arrowHeight;
		const float trackBottom = bar.Max.y - arrowHeight;
		auto*       draw = window->DrawList;
		draw->PushClipRect(window->OuterRectClipped.Min, window->OuterRectClipped.Max, false);  // the bar lies outside the content's clip
		DrawScrollTrack(draw, ImVec2(bar.Min.x, trackTop), ImVec2(bar.Max.x, trackBottom), a_alpha);
		const ImU32 tint = FadedColor(IM_COL32_WHITE, a_alpha);
		draw->AddImage(g_scrollArrow.Id(), bar.Min, ImVec2(bar.Max.x, trackTop), ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), tint);
		draw->AddImage(g_scrollArrow.Id(), ImVec2(bar.Min.x, trackBottom), bar.Max, ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f), tint);

		const ImGuiContext& g = *ImGui::GetCurrentContext();
		const float         visible = window->InnerRect.GetHeight();
		const float         contents = window->ContentSize.y + window->WindowPadding.y * 2.0f;
		const float         trackHeight = trackBottom - trackTop;
		if (trackHeight > 0.0f && contents > visible) {
			const float   thumbHeight = std::clamp(std::floor(trackHeight * visible / contents), (std::min)(trackHeight, g.Style.GrabMinSize), trackHeight);
			const float   ratio = std::clamp(window->Scroll.y / (std::max)(1.0f, contents - visible), 0.0f, 1.0f);
			const float   top = std::floor(trackTop + ratio * (trackHeight - thumbHeight));
			const ImGuiID id = ImGui::GetWindowScrollbarID(window, ImGuiAxis_Y);
			const ImU32   light = FadedColor(kScrollLight, a_alpha);
			ImU32         fill = ImGui::GetColorU32(ImGuiCol_ScrollbarGrab, a_alpha);
			if (g.ActiveId == id) {
				fill = light;
			} else if (g.HoveredId == id) {
				fill = ImGui::GetColorU32(ImGuiCol_ScrollbarGrabHovered, a_alpha);
			}
			const ImVec2 thumbMin(bar.Min.x + kScrollTrackEdge, top);
			const ImVec2 thumbMax(bar.Max.x - kScrollTrackEdge, top + thumbHeight);
			draw->AddRectFilled(thumbMin, thumbMax, fill);
			draw->AddRect(thumbMin, thumbMax, light, 0.0f, ImDrawFlags_None, 1.0f);
		}
		draw->PopClipRect();
	}

	// The skin's extra room above a field (pixels at 1080p).
	float SectionGapAt1080()
	{
		return g_skin == Theme::Skin::kModern ? kModernSectionGap : kSquareSectionGap;
	}

	// The item spacing to lay out a page heading's last element with, so the gap below the
	// heading comes out right: its extra gap, less the section gap the page's first field adds
	// (Theme::HeadingText's contract); `a_aboveRule`, Nordic's last line, a little room above
	// the rule that follows instead.
	ImVec2 HeadingGapSpacing(bool a_aboveRule)
	{
		constexpr float kRuleGapExtra = 4.0f;  // Nordic: extra room above the rule beyond the item spacing (pixels at 1080p)

		const ImVec2 spacing = ImGui::GetStyle().ItemSpacing;
		const float  extra = a_aboveRule ? kRuleGapExtra : kHeadingGapExtra - SectionGapAt1080();
		return ImVec2(spacing.x, spacing.y + extra * g_scale);
	}

	// Pushes the skin's heading font; pushes nothing and returns false when its file is missing.
	bool PushHeadingFont()
	{
		const auto& loaded = LoadedFontsOf(g_skin);
		if (!loaded.heading) {
			return false;
		}
		ImGui::PushFont(loaded.heading, FontFilesOf(g_skin).heading.size);
		return true;
	}

	void               DrawIconCentredOn(ImDrawList* a_draw, Theme::HeadingIcon a_icon, float a_left, float a_centreY, float a_side, ImU32 a_color, float a_thick);
	float              CapsMiddle();
	const IconTexture* OutfitIconTexture(std::string_view a_key);
	void               DrawOutfitIconAt(ImDrawList* a_draw, ImVec2 a_topLeft, float a_side, const Theme::RowIcon& a_icon);

	// The side of the outfit icon after a button's label (Theme::Button(label, icon)): LabelText's
	// icon square in whole pixels, so the PNG stays sharp; 0 with no icon or no PNG loaded.
	float AfterIconSide(const Theme::RowIcon* a_after)
	{
		return a_after && OutfitIconTexture(a_after->key) ? std::round(kHeadingIconSide * g_scale) : 0.0f;
	}

	// A button's text: `a_icon` (if any) and its gap, its label, then, when `a_help`, a space
	// and the greyed help mark, and with `a_after` the gap and that outfit icon (AfterIconSide).
	float ButtonTextWidth(const char* a_label, bool a_help, Theme::HeadingIcon a_icon = Theme::HeadingIcon::kNone, const Theme::RowIcon* a_after = nullptr)
	{
		const float icon = a_icon == Theme::HeadingIcon::kNone ? 0.0f : (kHeadingIconSide + kRowIconGap) * g_scale;
		const float afterSide = AfterIconSide(a_after);
		const float after = afterSide > 0.0f ? kRowIconGap * g_scale + afterSide : 0.0f;
		const float label = ImGui::CalcTextSize(a_label).x;
		return icon + after + (a_help ? label + ImGui::CalcTextSize(" ").x + ImGui::CalcTextSize(kHelpMark).x : label);
	}

	// That text centred in the button from `a_min` to `a_max` (screen pixels); the icon in the
	// text colour, so it lights and fades with the label, 1px lines at 1080p. The outfit icon
	// `a_after` in its own colour at `a_afterAlpha` of the style's opacity, its tooltip left to
	// the button's.
	void DrawButtonText(ImDrawList* a_draw, ImVec2 a_min, ImVec2 a_max, const char* a_label, bool a_help, Theme::HeadingIcon a_icon = Theme::HeadingIcon::kNone,
		const Theme::RowIcon* a_after = nullptr, float a_afterAlpha = 1.0f)
	{
		const float height = ImGui::GetTextLineHeight();
		const float width = ButtonTextWidth(a_label, a_help, a_icon, a_after);
		ImVec2      at(a_min.x + (a_max.x - a_min.x - width) * 0.5f, (a_min.y + a_max.y - height) * 0.5f);
		const float right = at.x + width;
		if (a_icon != Theme::HeadingIcon::kNone) {
			const float side = kHeadingIconSide * g_scale;
			DrawIconCentredOn(a_draw, a_icon, at.x, at.y + CapsMiddle(), side, ImGui::GetColorU32(ImGuiCol_Text), (std::max)(1.0f, g_scale));
			at.x += side + kRowIconGap * g_scale;
		}
		a_draw->AddText(at, ImGui::GetColorU32(ImGuiCol_Text), a_label);
		if (a_help) {
			const float markX = at.x + ImGui::CalcTextSize(a_label).x + ImGui::CalcTextSize(" ").x;
			a_draw->AddText(ImVec2(markX, at.y), ImGui::GetColorU32(ImGuiCol_TextDisabled), kHelpMark);
		}
		if (const float side = AfterIconSide(a_after); side > 0.0f) {
			Theme::RowIcon icon = *a_after;
			icon.tooltip = nullptr;
			ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * a_afterAlpha);
			DrawOutfitIconAt(a_draw, ImVec2(right - side, std::round(at.y + CapsMiddle() - side * 0.5f)), side, icon);
			ImGui::PopStyleVar();
		}
	}

	// NORDIC UI's main-menu button: a frame with pointed ends, grey at rest,
	// white with a grey fill when hovered, brighter while held. `a_help` puts the
	// help mark after the label, `a_icon` an icon before it, `a_after` an outfit icon after it,
	// inside the frame.
	float PointedButtonWidth(const char* a_label, bool a_help = false, Theme::HeadingIcon a_icon = Theme::HeadingIcon::kNone, const Theme::RowIcon* a_after = nullptr)
	{
		return ButtonTextWidth(a_label, a_help, a_icon, a_after) + ImGui::GetStyle().FramePadding.x * 2.0f + ImGui::GetFrameHeight();
	}

	bool PointedButton(const char* a_label, bool a_help = false, Theme::HeadingIcon a_icon = Theme::HeadingIcon::kNone, const Theme::RowIcon* a_after = nullptr)
	{
		const float  height = ImGui::GetFrameHeight();
		const ImVec2 size(PointedButtonWidth(a_label, a_help, a_icon, a_after), height);
		const ImVec2 topLeft = ImGui::GetCursorScreenPos();

		const bool pressed = ImGui::InvisibleButton(a_label, size, ImGuiButtonFlags_EnableNav);
		const bool hovered = ImGui::IsItemHovered();
		const bool held = ImGui::IsItemActive();

		const ImVec2 bottomRight(topLeft.x + size.x, topLeft.y + size.y);
		const float  midY = (topLeft.y + bottomRight.y) * 0.5f;
		const float  tip = height * 0.5f;
		const ImVec2 frame[] = { { topLeft.x, midY }, { topLeft.x + tip, topLeft.y }, { bottomRight.x - tip, topLeft.y }, { bottomRight.x, midY },
			{ bottomRight.x - tip, bottomRight.y }, { topLeft.x + tip, bottomRight.y } };
		auto*        draw = ImGui::GetWindowDrawList();
		if (hovered || held) {
			draw->AddConvexPolyFilled(frame, 6, ImGui::GetColorU32(WithAlpha(PaletteColor(g_palette.text), held ? 60 : 30)));
		}
		const float thick = (std::max)(1.0f, g_scale) * (hovered ? 1.5f : 1.0f);
		draw->AddPolyline(frame, 6, ImGui::GetColorU32(hovered ? PaletteColor(g_palette.text) : OrnamentColor()), ImDrawFlags_Closed, thick);
		DrawButtonText(draw, topLeft, bottomRight, a_label, a_help, a_icon, a_after);
		return pressed;
	}

	// Vanilla's buttons' font: the body font, a little larger. Pop with ImGui::PopFont.
	void PushVanillaButtonFont()
	{
		constexpr float kFontGrowth = 2.0f;  // pixels at 1080p, over the body font's size

		ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase + kFontGrowth);
	}

	// Vanilla's button: text only, in PushVanillaButtonFont, with kVanillaButtonMargin clear on
	// either side, outside the item, so buttons on a line stand further apart. `a_help` puts the help mark after the label, `a_icon` an icon before it,
	// `a_after` an outfit icon after it. VanillaButtonWidth is the room it takes, margins included.
	float VanillaButtonWidth(const char* a_label, bool a_help, Theme::HeadingIcon a_icon = Theme::HeadingIcon::kNone, const Theme::RowIcon* a_after = nullptr)
	{
		PushVanillaButtonFont();
		const float width = ButtonTextWidth(a_label, a_help, a_icon, a_after) + (ImGui::GetStyle().FramePadding.x + kVanillaButtonMargin * g_scale) * 2.0f;
		ImGui::PopFont();
		return width;
	}

	bool VanillaButton(const char* a_label, bool a_help, Theme::HeadingIcon a_icon = Theme::HeadingIcon::kNone, const Theme::RowIcon* a_after = nullptr)
	{
		constexpr float kUnlitIconAlpha = 0.6f;  // the outfit icon's opacity while the label is grey, of the style's

		PushVanillaButtonFont();
		const auto&  style = ImGui::GetStyle();
		const float  margin = kVanillaButtonMargin * g_scale;
		const ImVec2 pos = ImGui::GetCursorScreenPos();
		const ImVec2 size(ButtonTextWidth(a_label, a_help, a_icon, a_after) + style.FramePadding.x * 2.0f, ImGui::GetFrameHeight());
		const ImRect frame(ImVec2(pos.x + margin, pos.y), ImVec2(pos.x + margin + size.x, pos.y + size.y));
		ImGui::ItemSize(ImVec2(size.x + margin * 2.0f, size.y), style.FramePadding.y);
		const ImGuiID id = ImGui::GetID(a_label);
		bool          pressed = false;
		if (ImGui::ItemAdd(frame, id)) {
			bool hovered = false;
			bool held = false;
			pressed = ImGui::ButtonBehavior(frame, id, &hovered, &held);
			ImGui::RenderNavCursor(frame, id);  // the focus frame keyboard navigation draws round the other widgets
			// LabelText's grey, white while hovered or held, as the links light; no fill. A disabled
			// button's outfit icon takes the disabled opacity alone: hovering never lights it.
			const bool  lit = hovered || held;
			const bool  disabled = (ImGui::GetItemFlags() & ImGuiItemFlags_Disabled) != 0;
			const float afterAlpha = lit || disabled ? 1.0f : kUnlitIconAlpha;
			if (!lit) {
				ImGui::PushStyleColor(ImGuiCol_Text, LabelGrey());
			}
			DrawButtonText(ImGui::GetWindowDrawList(), frame.Min, frame.Max, a_label, a_help, a_icon, a_after, afterAlpha);
			if (!lit) {
				ImGui::PopStyleColor();
			}
		}
		ImGui::PopFont();
		return pressed;
	}

	// A frame `a_width` wide just inside the rectangle from `a_min` to `a_max`, of four
	// rectangles that never overlap, so a translucent colour stays even. `a_clear` leaves that
	// much of each side out at both ends, for corner ornaments that carry the frame there.
	void FillFrame(ImDrawList* a_draw, ImVec2 a_min, ImVec2 a_max, float a_width, ImU32 a_color, float a_clear = 0.0f)
	{
		const float top = a_min.y + (std::max)(a_width, a_clear);
		const float bottom = a_max.y - (std::max)(a_width, a_clear);
		a_draw->AddRectFilled(ImVec2(a_min.x + a_clear, a_min.y), ImVec2(a_max.x - a_clear, a_min.y + a_width), a_color);
		a_draw->AddRectFilled(ImVec2(a_min.x + a_clear, a_max.y - a_width), ImVec2(a_max.x - a_clear, a_max.y), a_color);
		a_draw->AddRectFilled(ImVec2(a_min.x, top), ImVec2(a_min.x + a_width, bottom), a_color);
		a_draw->AddRectFilled(ImVec2(a_max.x - a_width, top), ImVec2(a_max.x, bottom), a_color);
	}

	// The width of the band of the rule colour inside Vanilla's main window edge
	// (DrawVanillaFrame) on the back buffer, in whole pixels. The tab column centres its tabs
	// from it, its rule stops short of it, and the lists stop at it on the right.
	float VanillaBandWidth()
	{
		constexpr float kWidth = 3.0f;  // pixels at 1080p

		return (std::max)(1.0f, std::round(kWidth * g_scale));
	}

	// The game's item card knots at the window's four corners: the top-left one
	// (vanilla-corner.png), mirrored into the others by drawing it from the corner inwards, in
	// the band's colour, over a patch of the window's glass `a_glass` where it reaches past the outline
	// `a_outline` wide. Each knot carries the band's first stretch from its corner; returns how
	// far along each side that runs, where the band (translucent, never under a knot) starts.
	// Without the texture: draws nothing and returns 0.
	float DrawVanillaCorners(ImDrawList* a_draw, ImVec2 a_topLeft, ImVec2 a_bottomRight, float a_outline, ImU32 a_glass)
	{
		// Pixels at 1080p, the item card's own (its 1280x720 stage at 1.5): how far the knot's
		// outer corner sits outside the window's, and the glass from there along each side.
		constexpr float kReach = 9.0f;
		constexpr float kBacking = 30.0f;

		if (!g_vanillaCorner.view) {
			return 0.0f;
		}
		const float  reach = std::round(kReach * g_scale);
		const float  side = std::round(g_vanillaCorner.size.x * g_scale);
		const float  backing = std::round(kBacking * g_scale);
		const ImU32  band = ImGui::GetColorU32(ImGuiCol_Border);
		const ImVec2 corners[] = { a_topLeft, ImVec2(a_bottomRight.x, a_topLeft.y), ImVec2(a_topLeft.x, a_bottomRight.y), a_bottomRight };
		a_draw->PushClipRect(ImVec2(a_topLeft.x - reach, a_topLeft.y - reach), ImVec2(a_bottomRight.x + reach, a_bottomRight.y + reach), false);
		for (const ImVec2& corner : corners) {
			const float x = corner.x == a_topLeft.x ? 1.0f : -1.0f;  // inwards
			const float y = corner.y == a_topLeft.y ? 1.0f : -1.0f;
			const auto  at = [&](float a_dx, float a_dy) { return ImVec2(corner.x + x * a_dx, corner.y + y * a_dy); };
			const auto  fill = [&](ImVec2 a_a, ImVec2 a_b) {
				a_draw->AddRectFilled(ImVec2((std::min)(a_a.x, a_b.x), (std::min)(a_a.y, a_b.y)), ImVec2((std::max)(a_a.x, a_b.x), (std::max)(a_a.y, a_b.y)), a_glass);
			};
			// The glass beyond the outline: a strip along the top or bottom, then one down the
			// side, meeting the outline but never on it, so the translucent glass stays even.
			fill(at(-reach, -reach), at(backing - reach, -a_outline));
			fill(at(-reach, -a_outline), at(-a_outline, backing - reach));
			a_draw->AddImage(g_vanillaCorner.Id(), at(-reach, -reach), at(side - reach, side - reach), ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), band);
		}
		a_draw->PopClipRect();
		return side - reach;
	}

	// Vanilla's window frame: a band of the rule colour inside the window's edge, and
	// outside it a band of the window's own glass `a_glass` (WindowBg, or a popup's PopupBg), with the game's item card knots at the
	// corners (DrawVanillaCorners). The clip rect is the frame's own, so the outer band shows
	// past the window.
	void DrawVanillaFrame(ImU32 a_glass)
	{
		constexpr float kOutlineWidth = 4.0f;  // pixels at 1080p, the glass outside the band

		auto*        draw = ImGui::GetWindowDrawList();
		const ImVec2 topLeft = ImGui::GetWindowPos();
		const ImVec2 size = ImGui::GetWindowSize();
		const ImVec2 bottomRight(topLeft.x + size.x, topLeft.y + size.y);
		const float  band = VanillaBandWidth();
		const float  outline = (std::max)(1.0f, std::round(kOutlineWidth * g_scale));
		const ImVec2 outerTopLeft(topLeft.x - outline, topLeft.y - outline);
		const ImVec2 outerBottomRight(bottomRight.x + outline, bottomRight.y + outline);
		draw->PushClipRect(outerTopLeft, outerBottomRight, false);
		FillFrame(draw, outerTopLeft, outerBottomRight, outline, a_glass);
		const float clear = DrawVanillaCorners(draw, topLeft, bottomRight, outline, a_glass);
		FillFrame(draw, topLeft, bottomRight, band, ImGui::GetColorU32(ImGuiCol_Border), clear);
		draw->PopClipRect();
	}

	// How far right of the list's indent a list row's text sits: in Modern, clear
	// of the accent rule a selected row draws on its left edge.
	float RowTextShift()
	{
		return (g_skin == Theme::Skin::kModern ? kAccentRuleWidth + kAccentRuleGap : kRowTextShift) * g_scale;
	}

	// How far right of the list's indent a list heading starts: in Vanilla and Nordic on the
	// indent, in line with the label and the count line around the list, since a heading has no
	// fill to keep its text inside; in Modern clear of the accent rule, as its rows are.
	float ListHeadingShift()
	{
		return g_skin == Theme::Skin::kModern ? RowTextShift() : 0.0f;
	}

	// How far right of a list's indent a tick row's text starts: in Modern clear of
	// the accent rule, in Vanilla and Nordic past the equipped mark's column.
	float TickTextShift()
	{
		constexpr float kTickMarkGapTrim = 2.0f;  // pixels at 1080p, off the inner spacing after the mark

		if (g_skin == Theme::Skin::kModern) {
			return RowTextShift();
		}
		const Ornament& mark = g_skin == Theme::Skin::kNordic ? g_nordicEquipped : g_vanillaEquipped;
		return (mark.size.x - kTickMarkGapTrim) * g_scale + ImGui::GetStyle().ItemInnerSpacing.x;
	}

	// One row of a Theme::BeginList list, laid out as an invisible button that
	// runs edge to edge of the list; its fills span only the rules' width
	// (EndList). The text starts `inset` in, on the list's indent, so it lines
	// up with the content around the list.
	// Contract: the current window is a BeginList child (no horizontal padding).
	struct ListRow
	{
		ImVec2 min;  // screen rect of the click area, edge to edge
		ImVec2 max;
		ImVec2 fillMin;  // screen rect of the fills, between the rules' ends
		ImVec2 fillMax;
		float  inset;  // from min.x to where the text starts
		bool   pressed;
		bool   hovered;
	};

	// The right end of a list row's fills, given the list window's left edge and the row's right
	// end: the rules' end, as EndList draws them, kept clear of a scroll bar; in Vanilla and
	// Nordic a little short of a scroll bar that shows.
	// Contract: the current window is a BeginList child.
	float RowFillRight(float a_left, float a_right)
	{
		constexpr float kScrollbarGap = 6.0f;  // between the fills and a scroll bar (pixels at 1080p)

		const float fillRight = (std::min)(a_right, a_left + ImGui::GetWindowWidth() - g_listReach.y);
		if (g_skin == Theme::Skin::kModern || !ImGui::GetCurrentWindow()->ScrollbarY) {
			return fillRight;
		}
		return fillRight - kScrollbarGap * g_scale;
	}

	// `a_endRoom`: the click area stops that far short of the fills' right end, the rest left to
	// an item of the caller's (OutfitRow's chevron); a list may reach past them (BeginList).
	ListRow LayOutListRow(const char* a_label, float a_height, ImGuiButtonFlags a_flags = ImGuiButtonFlags_EnableNav, float a_endRoom = 0.0f)
	{
		const ImVec2 cursor = ImGui::GetCursorScreenPos();
		const float  left = ImGui::GetWindowPos().x;
		const float  right = cursor.x + ImGui::GetContentRegionAvail().x;
		const float  bottom = cursor.y + a_height;
		const float  fillLeft = left + g_listReach.x;
		const float  fillRight = RowFillRight(left, right);
		ImGui::SetCursorScreenPos(ImVec2(left, cursor.y));
		ListRow     row{ ImVec2(left, cursor.y), ImVec2(right, bottom), ImVec2(fillLeft, cursor.y), ImVec2(fillRight, bottom), cursor.x - left, false, false };
		const float buttonRight = a_endRoom > 0.0f ? fillRight - a_endRoom : right;
		row.pressed = ImGui::InvisibleButton(a_label, ImVec2((std::max)(1.0f, buttonRight - left), a_height), a_flags);
		row.hovered = ImGui::IsItemHovered();
		return row;
	}

	// NORDIC UI's list selection line (skyui/inventorylists.swf: ItemsListEntry's
	// selectIndicator, shape 1) along the bottom of the row from `a_min` to `a_max` (screen
	// pixels): a thin wedge, pointed at its left end, in the palette's hover colour (NORDIC UI's
	// #e5e5e5 at 0.4) at the left, fading to nothing at the right. The points are the shape's,
	// in the units of the 28-unit entry it underlines, which the frame height stands for here. Across, the shape stretches to the
	// row's width, as its scaling grid stretches it; its thickness stays.
	void DrawNordicLine(ImDrawList* a_draw, ImVec2 a_min, ImVec2 a_max)
	{
		constexpr float kEntryWidth = 526.8f;  // the entry the shape spans, in its units
		constexpr float kEntryHeight = 28.0f;
		constexpr float kTipX = 2.85f;  // the left point, on the line's bottom
		constexpr float kTipY = 26.55f;
		constexpr float kShoulderX = 51.9f;  // where the wedge reaches its full thickness
		constexpr float kShoulderTop = 23.65f;
		constexpr float kRightX = 525.5f;
		constexpr float kRightTop = 24.05f;
		constexpr float kBottom = 26.6f;

		const ImVec4 peak = ImGui::ColorConvertU32ToFloat4(PaletteColor(g_palette.hover));  // at the left end
		const float  unit = ImGui::GetFrameHeight() / kEntryHeight;
		const float  across = (a_max.x - a_min.x) / kEntryWidth;
		const float  top = a_max.y - kEntryHeight * unit;  // the entry's top, its bottom on the row's
		const ImVec2 uv = ImGui::GetFontTexUvWhitePixel();
		const auto   vertex = [&](float a_x, float a_y) {
			const float fade = std::clamp((a_x - kTipX) / (kRightX - kTipX), 0.0f, 1.0f);
			const ImU32 color = ImGui::GetColorU32(ImVec4(peak.x, peak.y, peak.z, peak.w * (1.0f - fade)));
			a_draw->PrimWriteVtx(ImVec2(a_min.x + a_x * across, top + a_y * unit), uv, color);
		};
		a_draw->PrimReserve(9, 5);
		const auto first = static_cast<ImDrawIdx>(a_draw->_VtxCurrentIdx);  // after PrimReserve, which may start a new vertex block
		vertex(kTipX, kTipY);                                               // 0
		vertex(kShoulderX, kShoulderTop);                                   // 1
		vertex(kRightX, kRightTop);                                         // 2
		vertex(kRightX, kBottom);                                           // 3
		vertex(kShoulderX, kBottom);                                        // 4
		for (const int index : { 0, 1, 4, 1, 2, 3, 1, 3, 4 }) {
			a_draw->PrimWriteIdx(static_cast<ImDrawIdx>(first + index));
		}
	}

	// Modern's fill of a selected or hovered row from `a_min` to `a_max` (screen pixels), in
	// `a_color`: full at the row's centre, 0.6 of it at its left end and fading to nothing at its
	// right end. Square-cornered: ImGui's gradient fill has no rounding.
	void DrawGradientFill(ImDrawList* a_draw, ImVec2 a_min, ImVec2 a_max, ImGuiCol a_color)
	{
		constexpr float kLeftAlpha = 0.6f;  // of the colour's alpha, at the left end

		const ImVec4 color = ImGui::GetStyleColorVec4(a_color);
		const ImU32  left = ImGui::GetColorU32(ImVec4(color.x, color.y, color.z, color.w * kLeftAlpha));
		const ImU32  centre = ImGui::GetColorU32(color);
		const ImU32  right = ImGui::GetColorU32(ImVec4(color.x, color.y, color.z, 0.0f));
		const float  midX = std::round((a_min.x + a_max.x) * 0.5f);
		a_draw->AddRectFilledMultiColor(a_min, ImVec2(midX, a_max.y), left, centre, centre, left);
		a_draw->AddRectFilledMultiColor(ImVec2(midX, a_min.y), a_max, centre, right, right, centre);
	}

	// The fill of a hovered row from `a_min` to `a_max` (screen pixels): Modern's hover
	// colour (DrawGradientFill); Vanilla's hover glow stretched over it, a soft ellipse in the
	// hover colour (a white at 64/255) brightest at the row's centre (a flat tint without the
	// texture); Nordic's selection line under it.
	void DrawRowHover(ImDrawList* a_draw, ImVec2 a_min, ImVec2 a_max, float a_rounding)
	{
		if (g_skin == Theme::Skin::kNordic) {
			DrawNordicLine(a_draw, a_min, a_max);
			return;
		}
		if (g_skin == Theme::Skin::kModern) {
			DrawGradientFill(a_draw, a_min, a_max, ImGuiCol_HeaderHovered);
			return;
		}
		if (!g_hoverGlow.view) {
			a_draw->AddRectFilled(a_min, a_max, ImGui::GetColorU32(ImGuiCol_HeaderHovered), a_rounding);
			return;
		}
		a_draw->AddImage(g_hoverGlow.Id(), a_min, a_max, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), ImGui::GetColorU32(PaletteColor(g_palette.hover)));
	}

	// Vanilla's selection bar: the selected colour (a white at 70/255) fading in from the left
	// edge to the right, as SkyUI's
	// inventory marks a row, its right end a point as NORDIC UI's inventory bar's.
	// One shape, so no seam shows where the point meets the bar: its vertices' alpha is then set by
	// their x, keeping the anti-aliased fringe's fade (as ImGui::ShadeVertsLinearColorGradientKeepAlpha
	// sets colours).
	void DrawSelectBar(ImDrawList* a_draw, ImVec2 a_min, ImVec2 a_max)
	{
		constexpr float kPointRatio = 0.4f;  // the point's length, of the bar's height

		const float  point = (std::min)((a_max.y - a_min.y) * kPointRatio, a_max.x - a_min.x);
		const float  base = a_max.x - point;
		const ImVec2 outline[] = { a_min, ImVec2(base, a_min.y), ImVec2(a_max.x, (a_min.y + a_max.y) * 0.5f), ImVec2(base, a_max.y),
			ImVec2(a_min.x, a_max.y) };  // clockwise on screen, as ImGui's anti-aliased fill needs
		const ImU32  selected = PaletteColor(g_palette.selected);
		const int    first = a_draw->VtxBuffer.Size;
		a_draw->AddConvexPolyFilled(outline, static_cast<int>(std::size(outline)), WithAlpha(selected, 255));  // opaque, so its alpha is the fringe's alone
		const float span = (std::max)(1.0f, base - a_min.x);
		const float alpha = ImGui::GetStyle().Alpha * static_cast<float>((selected >> IM_COL32_A_SHIFT) & 0xFF);  // the bar's right end, as GetColorU32 would fade it
		for (int i = first; i < a_draw->VtxBuffer.Size; ++i) {
			auto&       vertex = a_draw->VtxBuffer[i];
			const float fringe = static_cast<float>((vertex.col >> IM_COL32_A_SHIFT) & 0xFF) / 255.0f;  // 0 on the fringe's outer edge
			const float fade = std::clamp((vertex.pos.x - a_min.x) / span, 0.0f, 1.0f);
			vertex.col = (vertex.col & ~IM_COL32_A_MASK) | (static_cast<ImU32>(std::lround(alpha * fade * fringe)) << IM_COL32_A_SHIFT);
		}
	}

	// A row's fills from `a_min` to `a_max` (screen pixels). Selected: Modern's selected fill
	// (DrawGradientFill), Vanilla's selection bar, none in Nordic, whose arrow alone tells it.
	// Hovered: the hover fill over an unselected row, and Nordic's line under any row.
	void DrawRowFills(ImDrawList* a_draw, ImVec2 a_min, ImVec2 a_max, bool a_selected, bool a_hovered, float a_rounding)
	{
		if (a_selected && g_skin == Theme::Skin::kModern) {
			DrawGradientFill(a_draw, a_min, a_max, ImGuiCol_Header);
		} else if (a_selected && g_skin == Theme::Skin::kVanilla) {
			DrawSelectBar(a_draw, a_min, a_max);
		}
		if (a_hovered && (!a_selected || g_skin == Theme::Skin::kNordic)) {
			DrawRowHover(a_draw, a_min, a_max, a_rounding);
		}
	}

	// A ×'s two strokes centred on `a_centre` (screen pixels), as wide as the font size asks.
	void DrawCross(ImDrawList* a_draw, ImVec2 a_centre, ImU32 a_color)
	{
		constexpr float kCrossRatio = 0.22f;  // half the cross's width, of the font size
		constexpr float kLineWidth = 1.0f;    // pixels at 1080p, as the field icons'

		const float half = ImGui::GetFontSize() * kCrossRatio;
		const float thickness = (std::max)(1.0f, kLineWidth * g_scale);
		a_draw->AddLine(ImVec2(a_centre.x - half, a_centre.y - half), ImVec2(a_centre.x + half, a_centre.y + half), a_color, thickness);
		a_draw->AddLine(ImVec2(a_centre.x - half, a_centre.y + half), ImVec2(a_centre.x + half, a_centre.y - half), a_color, thickness);
	}

	// NORDIC UI's MCM page arrow, which marks a selected row in Vanilla and Nordic, at its size
	// on the back buffer: Nordic's is larger, as its window's padding is wider.
	ImVec2 SelectArrowSize()
	{
		constexpr float kNordicGrowth = 4.0f;  // pixels at 1080p, as much as Nordic's window padding grew

		const float grow = g_skin == Theme::Skin::kNordic ? kNordicGrowth : 0.0f;
		return ImVec2((g_selectArrow.size.x + grow) * g_scale, (g_selectArrow.size.y + grow) * g_scale);
	}

	// That arrow `a_size` pixels across (screen pixels), centred on `a_centre`; a small triangle
	// without the texture.
	void DrawSelectArrow(ImDrawList* a_draw, ImVec2 a_centre, ImVec2 a_size = SelectArrowSize())
	{
		const ImU32  tint = ImGui::GetColorU32(OrnamentColor());
		const ImVec2 size = a_size;
		const ImVec2 topLeft(a_centre.x - size.x * 0.5f, a_centre.y - size.y * 0.5f);
		if (g_selectArrow.view) {
			a_draw->AddImage(g_selectArrow.Id(), topLeft, ImVec2(topLeft.x + size.x, topLeft.y + size.y), ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), tint);
			return;
		}
		const float half = size.y * 0.3f;
		a_draw->AddTriangleFilled(ImVec2(a_centre.x - half * 0.6f, a_centre.y - half), ImVec2(a_centre.x + half * 0.8f, a_centre.y),
			ImVec2(a_centre.x - half * 0.6f, a_centre.y + half), tint);
	}

	// A tick row's mark's side on the back buffer (Theme::RowMark).
	float RowMarkSide()
	{
		return std::round(ImGui::GetFontSize() * kRowMarkRatio);
	}

	// From one tick row mark's left edge to the next one's, on the back buffer: a mark and the
	// gap before it (Theme::RowMark).
	float RowMarkStep()
	{
		return RowMarkSide() + kRowIconGap * g_scale;
	}

	// A tick row's marks (Theme::RowMark) in order after its first cell's text, which ends at
	// `a_textEnd` on the line whose top is `a_lineTop`, through the style alpha. Returns the
	// screen rect from the first mark's left edge to the last one's right edge.
	// Contract: `a_marks` is not empty.
	ImRect DrawRowMarks(ImDrawList* a_draw, float a_textEnd, float a_lineTop, std::span<const Theme::RowMark> a_marks)
	{
		const float side = RowMarkSide();
		const float left = std::round(a_textEnd + kRowIconGap * g_scale);
		const float centreY = a_lineTop + CapsMiddle();
		for (std::size_t i = 0; i < a_marks.size(); ++i) {
			const auto& mark = a_marks[i];
			const ImU32 color = ImGui::GetColorU32(IM_COL32((mark.rgb >> 16) & 0xFF, (mark.rgb >> 8) & 0xFF, mark.rgb & 0xFF, 255));
			DrawIconCentredOn(a_draw, mark.icon, std::round(left + static_cast<float>(i) * RowMarkStep()), centreY, side, color, (std::max)(1.0f, g_scale));
		}
		const float right = left + static_cast<float>(a_marks.size() - 1) * RowMarkStep() + side;
		return ImRect(left, centreY - side * 0.5f, right, centreY + side * 0.5f);
	}

	// Whether the last item takes a tooltip now: under the mouse, or holding the keyboard focus
	// while the focus mark shows, also inside BeginDisabled; and whether it has for ImGui's
	// short hover delay (ImGuiStyle::HoverDelayShort).
	struct TipHover
	{
		bool hovered = false;
		bool due = false;
	};
	TipHover LastItemTipHover()
	{
		TipHover hover;
		hover.hovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
		hover.due = hover.hovered && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled | ImGuiHoveredFlags_DelayShort);
		return hover;
	}

	// Whether the row's item shows the keyboard focus, so a row's tooltip goes by the focus and
	// not by where the mouse is.
	bool FocusShown()
	{
		const auto& g = *ImGui::GetCurrentContext();
		return g.NavHighlightItemUnderNav && g.NavCursorVisible;
	}

	// Notes for Theme::RowClippedText `a_text`, the text cut short on the row laid out last whose
	// item `a_hover` was read from (nullptr, or a row that takes no tooltip, clears it), and for
	// Theme::RowClippedName `a_name`, its name cut short.
	// Contract: both are the caller's strings, read right after the row.
	void NoteRowClipped(const char* a_text, const char* a_name, const TipHover& a_hover)
	{
		g_rowClipped = a_hover.hovered ? a_text : nullptr;
		g_rowClippedDue = g_rowClipped && a_hover.due;
		g_rowClippedName = a_name;
	}

	// A tick row's cells, each at its column (Theme::HeaderRow) from `a_textX`,
	// centred on `a_midY`; one too long for its column ends in an ellipsis. Marks follow the
	// first cell's text (DrawRowMarks), that cell cut short sooner to leave them room.
	// Returns the marks' rect, an empty one without marks. Notes for Theme::RowClippedText the
	// cell cut short whose column the mouse is in, the first one's from the row's left end; with
	// the keyboard focus shown, the first cell.
	// Contract: while the row's button (LayOutListRow) is the last item.
	ImRect DrawCells(ImDrawList* a_draw, float a_textX, float a_midY, float a_right, std::span<const char* const> a_cells,
		std::span<const float> a_columnX, std::span<const Theme::RowMark> a_marks)
	{
		const ImU32 color = ImGui::GetColorU32(ImGuiCol_Text);
		const bool  focus = FocusShown();
		const float mouseX = ImGui::GetIO().MousePos.x;
		const char* clipped = nullptr;
		const char* name = nullptr;
		ImRect      mark;
		for (std::size_t i = 0; i < a_cells.size(); ++i) {
			const bool   marked = i == 0 && !a_marks.empty();
			const bool   last = i + 1 == a_cells.size();
			const float  left = a_textX + a_columnX[i];
			const float  room = marked ? RowMarkStep() * static_cast<float>(a_marks.size()) : 0.0f;
			const float  end = (last ? a_right : a_textX + a_columnX[i + 1] - Theme::ColumnGap()) - room;
			const ImVec2 size = ImGui::CalcTextSize(a_cells[i]);
			const ImVec2 topLeft(left, a_midY - size.y * 0.5f);
			float        textEnd = left + size.x;
			if (left + size.x <= end) {
				a_draw->AddText(topLeft, color, a_cells[i]);
			} else {
				if (end > left) {
					ImGui::RenderTextEllipsis(a_draw, topLeft, ImVec2(end, topLeft.y + size.y), end, a_cells[i], nullptr, &size);
					textEnd = end;
				} else {
					textEnd = left;
				}
				const bool inColumn = (i == 0 || mouseX >= left) && (last || mouseX < a_textX + a_columnX[i + 1]);
				if (focus ? i == 0 : inColumn) {
					clipped = a_cells[i];
				}
				if (i == 0) {
					name = a_cells[i];
				}
			}
			if (marked) {
				mark = DrawRowMarks(a_draw, textEnd, topLeft.y, a_marks);
			}
		}
		NoteRowClipped(clipped, name, LastItemTipHover());
		return mark;
	}

	// Notes for Theme::RowMarkHovered which of `a_count` marks the mouse is over, laid out
	// RowMarkStep apart in `a_marks`, the rect DrawCells returned for the row laid out last,
	// also inside BeginDisabled; none over the gap between two. Over a mark, the row gives no
	// text cut short (Theme::RowClippedText): the mark's tooltip is the caller's alone.
	// Contract: while the row's button (LayOutListRow) is the last item, after DrawCells.
	void NoteRowMarks(const ImRect& a_marks, std::size_t a_count)
	{
		g_hoveredRowMark = -1;
		if (a_count == 0 || !ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) || !ImGui::IsMouseHoveringRect(a_marks.Min, a_marks.Max)) {
			return;
		}
		const float offset = ImGui::GetIO().MousePos.x - a_marks.Min.x;
		const int   index = static_cast<int>(offset / RowMarkStep());
		if (offset - static_cast<float>(index) * RowMarkStep() <= RowMarkSide()) {
			g_hoveredRowMark = index;
			NoteRowClipped(nullptr, g_rowClippedName, {});
		}
	}

	// A tick row's icon side on the back buffer: of the frame height, Vanilla's taken with
	// kVanillaIconFontSize in place of its font.
	float RowIconSide()
	{
		const float font = g_skin == Theme::Skin::kVanilla ? kVanillaIconFontSize * g_scale : ImGui::GetFontSize();
		return std::round((font + ImGui::GetStyle().FramePadding.y * 2.0f) * kRowIconRatio);
	}

	// A tick row's icon (Theme::RowIcon), `a_side` square, its left edge at `a_left` and
	// centred on `a_midY`, tinted (with the text colour for RowIcon::textColor) through the
	// style alpha; nothing for a key without a texture.
	void DrawRowIcon(ImDrawList* a_draw, float a_left, float a_midY, const Theme::RowIcon& a_icon, float a_side = RowIconSide())
	{
		const auto found = g_rowIcons.find(a_icon.key);
		if (found == g_rowIcons.end()) {
			return;
		}
		const ImVec2 topLeft(std::round(a_left), std::round(a_midY - a_side * 0.5f));
		const ImU32  tint = a_icon.textColor ? ImGui::GetColorU32(ImGuiCol_Text) :
		                                       ImGui::GetColorU32(IM_COL32((a_icon.rgb >> 16) & 0xFF, (a_icon.rgb >> 8) & 0xFF, a_icon.rgb & 0xFF, 255));
		a_draw->AddImage(found->second.Id(a_side), topLeft, ImVec2(topLeft.x + a_side, topLeft.y + a_side), ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), tint);
	}

	// Modern's tick row, marked as Tailor 3.0 marks a selected row: while ticked, the selected
	// fill (DrawGradientFill) with an accent rule down its left edge; the hover fill while
	// hovered. The text sits clear of the rule.
	bool ModernRow(std::span<const char* const> a_cells, std::span<const float> a_columnX, bool* a_ticked, const Theme::RowIcon& a_icon,
		std::span<const Theme::RowMark> a_marks)
	{
		const float   height = ImGui::GetFrameHeight();
		const ListRow row = LayOutListRow(a_cells[0], height);
		if (row.pressed) {
			*a_ticked = !*a_ticked;
		}

		auto* draw = ImGui::GetWindowDrawList();
		if (*a_ticked) {
			DrawGradientFill(draw, row.fillMin, row.fillMax, ImGuiCol_Header);
		}
		if (row.hovered) {
			DrawRowHover(draw, row.fillMin, row.fillMax, 0.0f);
		}
		if (*a_ticked) {
			draw->AddRectFilled(row.fillMin, ImVec2(row.fillMin.x + kAccentRuleWidth * g_scale, row.fillMax.y), ImGui::GetColorU32(ImGuiCol_CheckMark));
		}
		const float right = row.fillMax.x - ImGui::GetStyle().FramePadding.x;
		const float textX = row.min.x + row.inset + TickTextShift();
		const float midY = row.min.y + height * 0.5f;
		DrawRowIcon(draw, textX, midY, a_icon);
		NoteRowMarks(DrawCells(draw, textX, midY, right, a_cells, a_columnX, a_marks), a_marks.size());
		return row.pressed;
	}

	// The skin's equipped mark (Vanilla, Nordic) at its own size on the back buffer, a square.
	float EquippedMarkSide()
	{
		const Ornament& mark = g_skin == Theme::Skin::kNordic ? g_nordicEquipped : g_vanillaEquipped;
		return mark.size.x * g_scale;
	}

	// That mark `a_side` pixels across, centred on `a_centre` (screen pixels): the game's in its
	// #cccccc or NORDIC UI's in its own colours, or a small filled triangle without the texture.
	// Through the style alpha, so it fades inside BeginDisabled.
	void DrawEquippedMark(ImDrawList* a_draw, ImVec2 a_centre, float a_side)
	{
		constexpr ImU32 kVanillaMark = IM_COL32(204, 204, 204, 255);  // the game's #cccccc

		const bool      nordic = g_skin == Theme::Skin::kNordic;
		const Ornament& mark = nordic ? g_nordicEquipped : g_vanillaEquipped;
		if (mark.view) {
			const ImVec2 topLeft(a_centre.x - a_side * 0.5f, a_centre.y - a_side * 0.5f);
			a_draw->AddImage(mark.Id(), topLeft, ImVec2(topLeft.x + a_side, topLeft.y + a_side), ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f),
				ImGui::GetColorU32(nordic ? IM_COL32_WHITE : kVanillaMark));
			return;
		}
		const float half = a_side * 0.3f;
		a_draw->AddTriangleFilled(ImVec2(a_centre.x - half * 0.6f, a_centre.y - half), ImVec2(a_centre.x + half * 0.8f, a_centre.y),
			ImVec2(a_centre.x - half * 0.6f, a_centre.y + half), ImGui::GetColorU32(nordic ? OrnamentColor() : kVanillaMark));
	}

	// A SkyUI-style inventory row: while ticked, the skin's equipped mark at the left, and in
	// Vanilla its selection bar (Nordic marks it with the mark alone); the hover fill while
	// hovered. The mark's column stays on unticked rows so the names line up.
	bool InventoryRow(std::span<const char* const> a_cells, std::span<const float> a_columnX, bool* a_ticked, const Theme::RowIcon& a_icon,
		std::span<const Theme::RowMark> a_marks)
	{
		const auto&   style = ImGui::GetStyle();
		const float   height = ImGui::GetFrameHeight();
		const ListRow row = LayOutListRow(a_cells[0], height);
		if (row.pressed) {
			*a_ticked = !*a_ticked;
		}

		const ImVec2 topLeft = row.min;
		const ImVec2 bottomRight = row.max;
		const float  midY = (topLeft.y + bottomRight.y) * 0.5f;
		auto*        draw = ImGui::GetWindowDrawList();
		if (*a_ticked && g_skin == Theme::Skin::kVanilla) {
			DrawSelectBar(draw, row.fillMin, row.fillMax);
		}
		if (row.hovered) {
			DrawRowHover(draw, row.fillMin, row.fillMax, 0.0f);
		}

		if (*a_ticked) {
			const float side = EquippedMarkSide();
			DrawEquippedMark(draw, ImVec2(topLeft.x + row.inset + side * 0.5f, midY), side);
		}
		const float textX = topLeft.x + row.inset + TickTextShift();
		DrawRowIcon(draw, textX, midY, a_icon);
		NoteRowMarks(DrawCells(draw, textX, midY, row.fillMax.x - style.FramePadding.x, a_cells, a_columnX, a_marks), a_marks.size());
		return row.pressed;
	}

	// Modern draws a dropdown's arrow itself too: a small chevron in the accent.
	bool HasOwnDropdownArrow()
	{
		return g_skin == Theme::Skin::kModern;
	}

	// Width and height the dropdown arrow is drawn at.
	ImVec2 DropdownArrowSize()
	{
		if (HasOwnDropdownArrow()) {
			const float width = ImGui::GetFontSize() * 0.4f;
			return ImVec2(width, width * 0.6f);
		}
		return ImVec2(g_dropdownArrow.size.x * g_scale, g_dropdownArrow.size.y * g_scale);
	}

	// Modern's chevron, or the game's texture tinted grey, white while `a_lit` (the dropdown
	// hovered or open), through the style alpha.
	void DrawDropdownArrow(ImDrawList* a_draw, ImVec2 a_topLeft, ImVec2 a_size, bool a_lit)
	{
		if (HasOwnDropdownArrow()) {
			const ImVec2 points[] = { a_topLeft, { a_topLeft.x + a_size.x * 0.5f, a_topLeft.y + a_size.y }, { a_topLeft.x + a_size.x, a_topLeft.y } };
			a_draw->AddPolyline(points, 3, ImGui::GetColorU32(ImGuiCol_CheckMark), ImDrawFlags_None, (std::max)(1.0f, 1.5f * g_scale));
			return;
		}
		a_draw->AddImage(g_dropdownArrow.Id(), a_topLeft, ImVec2(a_topLeft.x + a_size.x, a_topLeft.y + a_size.y), ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f),
			ImGui::GetColorU32(a_lit ? ImGuiCol_Text : ImGuiCol_TextDisabled));
	}

	// Vanilla and Nordic draw the game's checkbox when both of its textures loaded.
	bool HasGameCheckbox()
	{
		return (g_skin == Theme::Skin::kVanilla || g_skin == Theme::Skin::kNordic) && g_checkBox.view && g_checkMark.view;
	}

	// Vanilla and Nordic draw the game's dropdown arrow when its texture loaded.
	bool HasGameDropdownArrow()
	{
		return (g_skin == Theme::Skin::kVanilla || g_skin == Theme::Skin::kNordic) && g_dropdownArrow.view;
	}

	// Whether this skin replaces ImGui's combo arrow (and so draws the preview itself).
	bool HasCustomDropdownArrow()
	{
		return HasOwnDropdownArrow() || HasGameDropdownArrow();
	}

	// --- Fields ---------------------------------------------------------------

	// The colour a field's frame or rule is drawn in: Vanilla and Nordic draw
	// a normal one fainter than the lists' and window's rules.
	ImVec4 FieldBorderColor(Theme::FieldLook a_look)
	{
		constexpr float kFieldBorderAlpha = 0.5f;  // of the skin's border colour

		switch (a_look) {
		case Theme::FieldLook::kHighlighted:
			return ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
		case Theme::FieldLook::kError:
			return ImGui::ColorConvertU32ToFloat4(ErrorRed());
		default:
			break;
		}
		ImVec4 color = ImGui::GetStyleColorVec4(ImGuiCol_Border);
		if (g_skin != Theme::Skin::kModern) {
			color.w *= kFieldBorderAlpha;
		}
		return color;
	}

	float FieldPadY(Theme::FieldShape a_shape)
	{
		switch (a_shape) {
		case Theme::FieldShape::kUnderlined:
			return kUnderlinedPadY * g_scale;
		case Theme::FieldShape::kBare:
			return 0.0f;
		default:
			return ImGui::GetStyle().FramePadding.y;
		}
	}

	// Whether a field keeps the frame padding at its left and right ends: a boxed one, and an
	// underlined one with a fill behind it (FieldStyle::filled), whose text and arrow would
	// touch the fill's edges.
	bool HasSidePadding(const Theme::FieldStyle& a_style)
	{
		return a_style.shape == Theme::FieldShape::kBoxed || (a_style.filled && a_style.shape == Theme::FieldShape::kUnderlined);
	}

	// Room between a field's left edge and its text: the frame padding of a field
	// that keeps it (HasSidePadding), then the icon and a gap after it.
	// Contract: called with the skin's frame padding in force (not PushFieldStyle's).
	float FieldTextInset(const Theme::FieldStyle& a_style)
	{
		const auto& style = ImGui::GetStyle();
		float       inset = HasSidePadding(a_style) ? style.FramePadding.x : 0.0f;
		if (a_style.icon != Theme::FieldIcon::kNone) {
			inset += ImGui::GetFontSize() * kFieldIconRatio + style.ItemInnerSpacing.x;
		}
		return inset;
	}

	struct PushedStyle
	{
		int colors = 0;
		int vars = 0;
	};

	// What a field of this style is laid out and drawn with; the border colour
	// is also the one its dropdown popup opens with. A field without a frame
	// has square corners and no fill, except the selected rows' fill while
	// highlighted and, underlined, the palette's stripe colour when the style
	// asks for it (FieldStyle::filled). Undo with PopFieldStyle.
	PushedStyle PushFieldStyle(const Theme::FieldStyle& a_style)
	{
		const bool  boxed = a_style.shape == Theme::FieldShape::kBoxed;
		PushedStyle pushed;
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(FieldTextInset(a_style), FieldPadY(a_style.shape)));
		ImGui::PushStyleColor(ImGuiCol_Border, FieldBorderColor(boxed ? a_style.look : Theme::FieldLook::kNormal));
		pushed = { 1, 1 };
		if (!boxed) {
			ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.0f);
			ImVec4 fill(0.0f, 0.0f, 0.0f, 0.0f);
			if (a_style.look == Theme::FieldLook::kHighlighted) {
				fill = ImGui::GetStyleColorVec4(ImGuiCol_Header);
			} else if (a_style.filled && a_style.shape == Theme::FieldShape::kUnderlined) {
				fill = ImGui::ColorConvertU32ToFloat4(PaletteColor(g_palette.stripe));
			}
			for (const auto col : { ImGuiCol_FrameBg, ImGuiCol_FrameBgHovered, ImGuiCol_FrameBgActive }) {
				ImGui::PushStyleColor(col, fill);
			}
			pushed.vars += 2;
			pushed.colors += 3;
		}
		if (a_style.look == Theme::FieldLook::kError) {
			ImGui::PushStyleColor(ImGuiCol_Text, ErrorRed());
			++pushed.colors;
		}
		return pushed;
	}

	void PopFieldStyle(PushedStyle a_pushed)
	{
		ImGui::PopStyleColor(a_pushed.colors);
		ImGui::PopStyleVar(a_pushed.vars);
	}

	// An underlined field's rule along the bottom of its rect (screen pixels).
	void DrawFieldRule(const Theme::FieldStyle& a_style, ImVec2 a_min, ImVec2 a_max)
	{
		if (a_style.shape != Theme::FieldShape::kUnderlined) {
			return;
		}
		const ImU32 color = ImGui::GetColorU32(FieldBorderColor(a_style.look));
		ImGui::GetWindowDrawList()->AddLine(ImVec2(a_min.x, a_max.y - 0.5f), ImVec2(a_max.x, a_max.y - 0.5f), color);
	}

	void DrawPlusSquare(ImDrawList* a_draw, ImVec2 a_topLeft, float a_side, ImU32 a_color);

	// The field's icon in grey, at the start of its text inset and centred on
	// its rect (screen pixels). The shapes are laid out in fractions of the
	// icon's size.
	// Contract: called with the skin's frame padding in force (not PushFieldStyle's).
	void DrawFieldIcon(const Theme::FieldStyle& a_style, ImVec2 a_min, ImVec2 a_max)
	{
		constexpr float kLineWidth = 1.0f;  // pixels at 1080p, as the clear button's cross

		if (a_style.icon == Theme::FieldIcon::kNone) {
			return;
		}
		const float size = ImGui::GetFontSize() * kFieldIconRatio;
		const float left = a_min.x + (HasSidePadding(a_style) ? ImGui::GetStyle().FramePadding.x : 0.0f);
		const float top = (a_min.y + a_max.y - size) * 0.5f;
		const auto  at = [&](float a_x, float a_y) { return ImVec2(left + size * a_x, top + size * a_y); };
		const ImU32 color = ImGui::GetColorU32(ImGuiCol_TextDisabled);
		const float thickness = (std::max)(1.0f, kLineWidth * g_scale);
		auto*       draw = ImGui::GetWindowDrawList();
		if (a_style.icon == Theme::FieldIcon::kAdd) {
			// LabelLink's plus mark, on whole pixels as its pieces need.
			DrawPlusSquare(draw, ImVec2(std::round(left), std::round(top)), std::round(size), color);
			return;
		}
		if (a_style.icon == Theme::FieldIcon::kSearch) {
			const ImVec2 centre = at(0.42f, 0.42f);
			const float  radius = size * 0.3f;
			const float  rim = radius * 0.7071f;  // the lens's rim towards the handle, at 45 degrees
			draw->AddCircle(centre, radius, color, 0, thickness);
			draw->AddLine(ImVec2(centre.x + rim, centre.y + rim), at(0.9f, 0.9f), color, thickness);
			return;
		}
		const ImVec2 funnel[] = { at(0.1f, 0.15f), at(0.9f, 0.15f), at(0.58f, 0.52f), at(0.58f, 0.85f), at(0.42f, 0.95f), at(0.42f, 0.52f) };
		draw->AddPolyline(funnel, 6, color, ImDrawFlags_Closed, thickness);
	}

	// The style a field is drawn in: Vanilla and Nordic underline a boxed one, as the game's
	// menus have no framed fields.
	Theme::FieldStyle SkinnedStyle(const Theme::FieldStyle& a_style)
	{
		auto style = a_style;
		if (g_skin != Theme::Skin::kModern && style.shape == Theme::FieldShape::kBoxed) {
			style.shape = Theme::FieldShape::kUnderlined;
		}
		return style;
	}

	// Room right of a text field for its pen (DrawFieldPen): the icon and a gap before it.
	float PenRoom()
	{
		return ImGui::GetFontSize() * kFieldIconRatio + ImGui::GetStyle().ItemInnerSpacing.x;
	}

	// A pencil pointing down to the left, in lines, in the square from `a_topLeft`, `a_side`
	// across. The points are fractions of the side: the blunted tip, the body's four corners,
	// the line where the tip's cone meets the body, and the band near the far end.
	void DrawPenIcon(ImDrawList* a_draw, ImVec2 a_topLeft, float a_side, ImU32 a_color)
	{
		constexpr float kLineWidth = 1.0f;  // pixels at 1080p, as the field icons'

		const auto  at = [&](float a_x, float a_y) { return ImVec2(a_topLeft.x + a_side * a_x, a_topLeft.y + a_side * a_y); };
		const float thickness = (std::max)(1.0f, kLineWidth * g_scale);
		// The tip is cut off square, a short flat end.
		const ImVec2 outline[] = { at(0.14f, 0.86f), at(0.18f, 0.72f), at(0.23f, 0.60f), at(0.74f, 0.09f), at(0.91f, 0.26f), at(0.40f, 0.77f), at(0.28f, 0.82f) };
		a_draw->AddPolyline(outline, 7, a_color, ImDrawFlags_Closed, thickness);
		a_draw->AddLine(at(0.40f, 0.77f), at(0.23f, 0.60f), a_color, thickness);
		a_draw->AddLine(at(0.79f, 0.38f), at(0.62f, 0.21f), a_color, thickness);
	}

	// Vanilla's and Nordic's pen on an underlined text field, in the room PenRoom left right
	// of the field just submitted: grey, white while the field or the pen is hovered or the
	// field is being typed in. A click on the pen starts typing in the field, so the click
	// area is the field's whole width, as before. Returns the pen's right edge.
	// Contract: right after the field's ImGui::InputText, which stays the last item for the
	// caller's IsItem* calls (DrawNameField's IsItemEdited and IsItemHovered).
	float DrawFieldPen(const char* a_id, ImVec2 a_fieldMin, ImVec2 a_fieldMax)
	{
		ImGuiContext&           g = *GImGui;
		const ImGuiLastItemData field = g.LastItemData;
		const bool              fieldLit = ImGui::IsItemHovered() || ImGui::IsItemActive();
		const float             room = PenRoom();
		const float             side = ImGui::GetFontSize() * kFieldIconRatio;
		ImGui::SameLine(0.0f, 0.0f);
		const ImVec2 topLeft = ImGui::GetCursorScreenPos();
		ImGui::PushID(a_id);
		const bool clicked = ImGui::InvisibleButton("##pen", ImVec2(room, (std::max)(1.0f, a_fieldMax.y - a_fieldMin.y)));
		const bool lit = fieldLit || ImGui::IsItemHovered();
		ImGui::PopID();
		if (clicked) {
			ImGui::ActivateItemByID(field.ID);
		}
		g.LastItemData = field;
		const ImVec2 iconTopLeft(topLeft.x + room - side, (a_fieldMin.y + a_fieldMax.y - side) * 0.5f);
		DrawPenIcon(ImGui::GetWindowDrawList(), iconTopLeft, side, ImGui::GetColorU32(lit ? ImGuiCol_Text : ImGuiCol_TextDisabled));
		return topLeft.x + room;
	}

	// A combo's preview, drawn for every skin (ImGuiComboFlags_CustomPreview):
	// the field's rule and icon, the text clipped short of the arrow's column
	// (greyed as a hint when the style says so), then the skin's own arrow, if
	// it has one, at the right edge, lit while the combo is hovered or `a_open`.
	// Contract: called right after the combo's BeginCombo / EndCombo block,
	// where the combo frame is still the last item (BeginComboPreview asserts it).
	void DrawComboPreview(const char* a_preview, const Theme::FieldStyle& a_style, bool a_open)
	{
		const auto&  style = ImGui::GetStyle();
		const ImVec2 frameMin = ImGui::GetItemRectMin();
		const ImVec2 frameMax = ImGui::GetItemRectMax();
		const bool   ownArrow = HasCustomDropdownArrow();
		const bool   lit = a_open || ImGui::IsItemHovered();
		const ImVec2 arrow = DropdownArrowSize();
		const float  arrowLeft = frameMax.x - (HasSidePadding(a_style) ? style.FramePadding.x : 0.0f) - arrow.x;
		// Without its own arrow, ImGui's arrow button already lies outside the preview's rect.
		const float textRight = ownArrow ? arrowLeft - style.ItemInnerSpacing.x : frameMax.x;
		DrawFieldRule(a_style, frameMin, frameMax);
		DrawFieldIcon(a_style, frameMin, frameMax);

		const auto pushed = PushFieldStyle(a_style);  // BeginComboPreview places the text by the frame padding
		if (a_style.previewIsHint) {
			ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
		}
		// Contract: ImGui's preview block restores the cursor but not the previous line's size, which
		// the preview's text leaves as its own height. Put back, so an item placed on the combo's line
		// (SameLine) is laid out against the frame's height.
		auto&        lineSize = ImGui::GetCurrentWindow()->DC.PrevLineSize;
		const ImVec2 frameLine = lineSize;
		if (ImGui::BeginComboPreview()) {
			// A right-aligned text ends kAlignedArrowGap short of the arrow, whatever the frame's
			// width, and is clipped there: the inner spacing's edge would cut its last pixels.
			const float end = a_style.alignRight && ownArrow ? arrowLeft - kAlignedArrowGap * g_scale : textRight;
			ImGui::PushClipRect(frameMin, ImVec2(end, frameMax.y), true);
			if (a_style.alignRight) {
				ImGui::SetCursorScreenPos(ImVec2((std::max)(ImGui::GetCursorScreenPos().x, end - ImGui::CalcTextSize(a_preview).x), ImGui::GetCursorScreenPos().y));
			}
			ImGui::TextUnformatted(a_preview);
			ImGui::PopClipRect();
			ImGui::EndComboPreview();
			lineSize = frameLine;
		}
		if (a_style.previewIsHint) {
			ImGui::PopStyleColor();
		}
		PopFieldStyle(pushed);

		if (ownArrow) {
			const float midY = (frameMin.y + frameMax.y) * 0.5f;
			DrawDropdownArrow(ImGui::GetWindowDrawList(), ImVec2(arrowLeft, midY - arrow.y * 0.5f), arrow, lit);
		}
	}

	// The game's diamond box with its top-left at a_topLeft, and the tick
	// centred on it when ticked. Untinted, but through the style alpha, so it
	// fades inside BeginDisabled.
	void DrawGameCheckbox(ImDrawList* a_draw, ImVec2 a_topLeft, bool a_ticked)
	{
		const ImU32  tint = ImGui::GetColorU32(IM_COL32_WHITE);
		const ImVec2 box(g_checkBox.size.x * g_scale, g_checkBox.size.y * g_scale);
		a_draw->AddImage(g_checkBox.Id(), a_topLeft, ImVec2(a_topLeft.x + box.x, a_topLeft.y + box.y), ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), tint);
		if (!a_ticked) {
			return;
		}
		const ImVec2 mark(g_checkMark.size.x * g_scale, g_checkMark.size.y * g_scale);
		const ImVec2 markTopLeft(a_topLeft.x + (box.x - mark.x) * 0.5f, a_topLeft.y + (box.y - mark.y) * 0.5f);
		a_draw->AddImage(g_checkMark.Id(), markTopLeft, ImVec2(markTopLeft.x + mark.x, markTopLeft.y + mark.y), ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), tint);
	}

	// The game's settings checkbox: the box, a faint diamond over it while
	// hovered, then the label; the box and label are one click target.
	// Returns true when pressed; the caller changes the value. Drawn as it
	// will be after the press: a checkbox turns over, a radio button turns on.
	// Like ImGui::Checkbox, it reports the label's baseline (frame padding below
	// the top), so text put on the same line lines up with the label.
	bool GameCheckbox(const char* a_label, bool a_ticked, bool a_radio)
	{
		const auto&  style = ImGui::GetStyle();
		const float  height = ImGui::GetFrameHeight();
		const ImVec2 box(g_checkBox.size.x * g_scale, g_checkBox.size.y * g_scale);
		const ImVec2 text = ImGui::CalcTextSize(a_label);
		const ImVec2 topLeft = ImGui::GetCursorScreenPos();

		ImGui::AlignTextToFramePadding();
		const bool pressed = ImGui::InvisibleButton(a_label, ImVec2(box.x + style.ItemInnerSpacing.x + text.x, height), ImGuiButtonFlags_EnableNav);
		const bool hovered = ImGui::IsItemHovered();
		const bool ticked = pressed ? (a_radio || !a_ticked) : a_ticked;

		auto*        draw = ImGui::GetWindowDrawList();
		const float  midY = topLeft.y + height * 0.5f;
		const ImVec2 boxTopLeft(topLeft.x, midY - box.y * 0.5f);
		DrawGameCheckbox(draw, boxTopLeft, ticked);
		if (hovered) {
			const float centreX = boxTopLeft.x + box.x * 0.5f;
			draw->AddQuadFilled(ImVec2(centreX, boxTopLeft.y), ImVec2(boxTopLeft.x + box.x, midY), ImVec2(centreX, boxTopLeft.y + box.y),
				ImVec2(boxTopLeft.x, midY), ImGui::GetColorU32(ImGuiCol_FrameBgHovered));
		}
		draw->AddText(ImVec2(boxTopLeft.x + box.x + style.ItemInnerSpacing.x, midY - text.y * 0.5f), ImGui::GetColorU32(ImGuiCol_Text), a_label);
		return pressed;
	}

	// Modern's checkbox, after the game's settings one: a square as tall as the text, a thin
	// light frame and a thin tick in the accent, then the label; the box and label are
	// one click target. Returns true when pressed; the caller changes the value. Drawn as it
	// will be after the press. No frame padding, so the item is as tall as the box.
	bool ModernCheckbox(const char* a_label, bool a_ticked)
	{
		constexpr float kBorderAlpha = 0.5f;  // of the text colour, the frame while not hovered
		// The tick's three points, as fractions of the box's side from its top-left corner.
		constexpr ImVec2 kTick[] = { { 0.25f, 0.50f }, { 0.44f, 0.76f }, { 0.78f, 0.24f } };

		const auto&  style = ImGui::GetStyle();
		const float  side = ImGui::GetFontSize();
		const ImVec2 text = ImGui::CalcTextSize(a_label);
		const ImVec2 topLeft = ImGui::GetCursorScreenPos();
		const float  height = (std::max)(side, text.y);

		const bool pressed = ImGui::InvisibleButton(a_label, ImVec2(side + style.ItemInnerSpacing.x + text.x, height), ImGuiButtonFlags_EnableNav);
		const bool hovered = ImGui::IsItemHovered();
		const bool held = ImGui::IsItemActive();
		const bool ticked = pressed ? !a_ticked : a_ticked;

		auto*          draw = ImGui::GetWindowDrawList();
		const float    midY = topLeft.y + height * 0.5f;
		const ImVec2   boxMin(topLeft.x, std::floor(midY - side * 0.5f));
		const ImVec2   boxMax(boxMin.x + side, boxMin.y + side);
		const ImGuiCol fill = held && hovered ? ImGuiCol_FrameBgActive : (hovered ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg);
		draw->AddRectFilled(boxMin, boxMax, ImGui::GetColorU32(fill), style.FrameRounding);
		draw->AddRect(boxMin, boxMax, ImGui::GetColorU32(ImGuiCol_Text, hovered ? 1.0f : kBorderAlpha), style.FrameRounding, ImDrawFlags_None,
			(std::max)(1.0f, g_scale));
		if (ticked) {
			ImVec2 points[std::size(kTick)];
			for (std::size_t i = 0; i < std::size(kTick); ++i) {
				points[i] = ImVec2(boxMin.x + side * kTick[i].x, boxMin.y + side * kTick[i].y);
			}
			draw->AddPolyline(points, static_cast<int>(std::size(points)), ImGui::GetColorU32(ImGuiCol_CheckMark), ImDrawFlags_None, (std::max)(1.0f, 1.5f * g_scale));
		}
		draw->AddText(ImVec2(boxMax.x + style.ItemInnerSpacing.x, midY - text.y * 0.5f), ImGui::GetColorU32(ImGuiCol_Text), a_label);
		return pressed;
	}

	// The mark left of a selected single-choice row's text: NORDIC UI's MCM
	// page arrow in Vanilla and Nordic (a small triangle without the texture),
	// Modern's accent rule on the fill's left edge.
	void DrawSelectMark(ImDrawList* a_draw, const ListRow& a_row, float a_textX)
	{
		if (g_skin == Theme::Skin::kModern) {
			a_draw->AddRectFilled(a_row.fillMin, ImVec2(a_row.fillMin.x + kAccentRuleWidth * g_scale, a_row.fillMax.y), ImGui::GetColorU32(ImGuiCol_CheckMark));
			return;
		}
		// Centred in the indent between the list's left edge and the text.
		DrawSelectArrow(a_draw, ImVec2((a_row.min.x + a_textX) * 0.5f, (a_row.min.y + a_row.max.y) * 0.5f));
	}

	// A label's text in ASCII capitals, as the field labels, list headings and column labels
	// are drawn, held on the stack: no allocation on the per-frame path. A text
	// longer than the buffer is cut at the last whole UTF-8 character that fits.
	class Caps
	{
	public:
		explicit Caps(const char* a_text)
		{
			const std::size_t full = std::strlen(a_text);
			std::size_t       length = (std::min)(full, _buffer.size() - 1);
			if (length < full) {
				while (length > 0 && (static_cast<unsigned char>(a_text[length]) & 0xC0) == 0x80) {
					--length;  // a continuation byte: cut before its character
				}
			}
			for (std::size_t i = 0; i < length; ++i) {
				const char c = a_text[i];
				_buffer[i] = c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
			}
			_buffer[length] = '\0';
		}

		const char* c_str() const { return _buffer.data(); }

	private:
		std::array<char, 256> _buffer{};
	};

	// The square a tab column icon is drawn in; its points are given as fractions of the side.
	struct IconFrame
	{
		ImVec2 min;
		float  side;

		ImVec2 At(float a_x, float a_y) const { return ImVec2(min.x + a_x * side, min.y + a_y * side); }

		// For a left-right symmetric icon: its centre column's middle and its top row on whole
		// pixels. Pixel() is a pixel's middle, as many whole pixels off the centre column to the
		// left as to the right, for what must stay crisp and mirrored at any side; Curve() is
		// the exact fraction from the same axis, for a curve's control points.
		// Contract: stroke them through the path API (StrokeLine, StrokeRect). AddLine shifts
		// its points by half a pixel and AddRect shrinks its rect by that, which takes them off
		// this axis.
		ImVec2 Pixel(float a_x, float a_y) const
		{
			return ImVec2(CentreColumn() + std::round((a_x - 0.5f) * side), std::round(min.y) + std::round(a_y * side) + 0.5f);
		}
		ImVec2 Curve(float a_x, float a_y) const { return ImVec2(CentreColumn() + (a_x - 0.5f) * side, std::round(min.y) + a_y * side + 0.5f); }

	private:
		float CentreColumn() const { return std::round(min.x + side * 0.5f) + 0.5f; }
	};

	// A straight line along exactly these points (IconFrame::Pixel).
	void StrokeLine(ImDrawList* a_draw, ImVec2 a_from, ImVec2 a_to, ImU32 a_color, float a_thick)
	{
		a_draw->PathLineTo(a_from);
		a_draw->PathLineTo(a_to);
		a_draw->PathStroke(a_color, ImDrawFlags_None, a_thick);
	}

	// A rounded rectangle whose outline runs along exactly these corners (IconFrame::Pixel).
	void StrokeRect(ImDrawList* a_draw, ImVec2 a_min, ImVec2 a_max, float a_rounding, ImU32 a_color, float a_thick)
	{
		a_draw->PathRect(a_min, a_max, a_rounding);
		a_draw->PathStroke(a_color, ImDrawFlags_Closed, a_thick);
	}

	// A backpack: its body with the flap's edge across it and a front pocket, a handle on top.
	void DrawBackpackIcon(ImDrawList* a_draw, const IconFrame& a_frame, ImU32 a_color, float a_thick)
	{
		const float s = a_frame.side;
		StrokeRect(a_draw, a_frame.Pixel(0.22f, 0.30f), a_frame.Pixel(0.78f, 0.88f), 0.10f * s, a_color, a_thick);
		a_draw->PathArcTo(a_frame.Curve(0.50f, 0.30f), 0.11f * s, IM_PI, 2.0f * IM_PI);
		a_draw->PathStroke(a_color, ImDrawFlags_None, a_thick);
		StrokeLine(a_draw, a_frame.Pixel(0.22f, 0.48f), a_frame.Pixel(0.78f, 0.48f), a_color, a_thick);
		StrokeRect(a_draw, a_frame.Pixel(0.34f, 0.62f), a_frame.Pixel(0.66f, 0.79f), 0.04f * s, a_color, a_thick);
	}

	// The stand's pole and two feet under a torso ending at `a_bottom` (of the side).
	void DrawStandFeet(ImDrawList* a_draw, const IconFrame& a_frame, ImU32 a_color, float a_thick, float a_bottom)
	{
		StrokeLine(a_draw, a_frame.Pixel(0.50f, a_bottom), a_frame.Pixel(0.50f, 0.86f), a_color, a_thick);
		StrokeLine(a_draw, a_frame.Pixel(0.50f, 0.86f), a_frame.Pixel(0.34f, 0.93f), a_color, a_thick);
		StrokeLine(a_draw, a_frame.Pixel(0.50f, 0.86f), a_frame.Pixel(0.66f, 0.93f), a_color, a_thick);
	}

	// A bare dress form: a torso with a short neck, round shoulders, a narrow waist and flared
	// hips, on a pole with two round-ended feet. Each half of the outline runs from the neck's
	// middle down to the bottom's, the right one the left mirrored, so the halves meet on the
	// level neck top and bottom. Those two lines end on whole pixels (Pixel) to stay crisp; the
	// rest is exact (Curve), its corners being under a pixel at small sides.
	void DrawDressFormIcon(ImDrawList* a_draw, const IconFrame& a_frame, ImU32 a_color, float a_thick)
	{
		constexpr float kNeckTop = 0.115f;
		constexpr float kBottom = 0.675f;  // the torso's bottom line, where the pole starts

		const auto half = [&](float a_mirror) {  // 1 draws the left half as written, -1 the right
			const auto x = [&](float a_x) { return 0.5f + (a_x - 0.5f) * a_mirror; };
			const auto pixel = [&](float a_x, float a_y) { return a_frame.Pixel(x(a_x), a_y); };
			const auto exact = [&](float a_x, float a_y) { return a_frame.Curve(x(a_x), a_y); };
			const auto to = [&](ImVec2 a_end) { a_draw->PathLineTo(a_end); };
			const auto curve = [&](ImVec2 a_c1, ImVec2 a_c2, ImVec2 a_end) { a_draw->PathBezierCubicCurveTo(a_c1, a_c2, a_end); };
			to(pixel(0.50f, kNeckTop));
			to(pixel(0.464f, kNeckTop));
			curve(exact(0.450f, kNeckTop), exact(0.438f, 0.125f), exact(0.436f, 0.139f));  // the neck's corner
			to(exact(0.433f, 0.158f));
			curve(exact(0.431f, 0.168f), exact(0.423f, 0.177f), exact(0.413f, 0.180f));  // the neck's base
			curve(exact(0.349f, 0.200f), exact(0.310f, 0.229f), exact(0.297f, 0.267f));  // the shoulder
			curve(exact(0.283f, 0.306f), exact(0.297f, 0.355f), exact(0.338f, 0.412f));  // down to the underarm
			to(exact(0.374f, 0.499f));
			curve(exact(0.378f, 0.509f), exact(0.377f, 0.520f), exact(0.371f, 0.530f));  // the waist
			to(exact(0.327f, 0.604f));
			curve(exact(0.323f, 0.611f), exact(0.322f, 0.620f), exact(0.324f, 0.627f));  // the hip
			to(exact(0.334f, 0.656f));
			curve(exact(0.338f, 0.667f), exact(0.348f, kBottom), pixel(0.361f, kBottom));  // the bottom's corner
			to(pixel(0.50f, kBottom));
			a_draw->PathStroke(a_color, ImDrawFlags_None, a_thick);
		};
		half(1.0f);
		half(-1.0f);
		DrawStandFeet(a_draw, a_frame, a_color, a_thick, kBottom);
		// ImGui's lines end square: the feet's free ends get the drawing's round caps.
		for (const float footX : { 0.34f, 0.66f }) {
			a_draw->AddCircleFilled(a_frame.Pixel(footX, 0.93f), a_thick * 0.5f, a_color);
		}
	}

	// A dressed form: a gown with a round collar, its waist seam and a flared skirt, the
	// neck's sides running down into the collar, on the stand.
	void DrawDressedFormIcon(ImDrawList* a_draw, const IconFrame& a_frame, ImU32 a_color, float a_thick)
	{
		const std::array<ImVec2, 4> neck{ a_frame.Pixel(0.44f, 0.22f), a_frame.Pixel(0.44f, 0.10f), a_frame.Pixel(0.56f, 0.10f), a_frame.Pixel(0.56f, 0.22f) };
		a_draw->AddPolyline(neck.data(), static_cast<int>(neck.size()), a_color, ImDrawFlags_None, a_thick);
		a_draw->PathLineTo(a_frame.Pixel(0.44f, 0.22f));
		a_draw->PathBezierQuadraticCurveTo(a_frame.Curve(0.50f, 0.31f), a_frame.Pixel(0.56f, 0.22f));
		a_draw->PathStroke(a_color, ImDrawFlags_None, a_thick);
		const std::array<ImVec2, 10> gown{ a_frame.Pixel(0.44f, 0.22f), a_frame.Pixel(0.38f, 0.22f), a_frame.Pixel(0.26f, 0.30f), a_frame.Pixel(0.30f, 0.50f),
			a_frame.Pixel(0.20f, 0.78f), a_frame.Pixel(0.80f, 0.78f), a_frame.Pixel(0.70f, 0.50f), a_frame.Pixel(0.74f, 0.30f), a_frame.Pixel(0.62f, 0.22f),
			a_frame.Pixel(0.56f, 0.22f) };
		a_draw->AddPolyline(gown.data(), static_cast<int>(gown.size()), a_color, ImDrawFlags_None, a_thick);
		StrokeLine(a_draw, a_frame.Pixel(0.30f, 0.50f), a_frame.Pixel(0.70f, 0.50f), a_color, a_thick);
		DrawStandFeet(a_draw, a_frame, a_color, a_thick, 0.78f);
	}

	// A five-pointed star, point down, split into five faces by lines from its centre to its
	// inner corners, the upper left face filled. Its points alternate tip and inner corner,
	// from the upper left tip.
	void DrawStarIcon(ImDrawList* a_draw, const IconFrame& a_frame, ImU32 a_color, float a_thick)
	{
		const std::array<ImVec2, 10> star{ a_frame.Pixel(0.25f, 0.12f), a_frame.Pixel(0.50f, 0.26f), a_frame.Pixel(0.75f, 0.12f), a_frame.Pixel(0.70f, 0.39f),
			a_frame.Pixel(0.90f, 0.59f), a_frame.Pixel(0.62f, 0.62f), a_frame.Pixel(0.50f, 0.88f), a_frame.Pixel(0.38f, 0.62f), a_frame.Pixel(0.10f, 0.59f),
			a_frame.Pixel(0.30f, 0.39f) };
		const ImVec2                 centre = a_frame.Pixel(0.50f, 0.46f);
		const std::array<ImVec2, 4>  face{ centre, star[9], star[0], star[1] };  // clockwise, as ImGui's anti-aliased fill needs
		a_draw->AddConvexPolyFilled(face.data(), static_cast<int>(face.size()), a_color);
		a_draw->AddPolyline(star.data(), static_cast<int>(star.size()), a_color, ImDrawFlags_Closed, a_thick);
		for (std::size_t i = 1; i < star.size(); i += 2) {
			StrokeLine(a_draw, centre, star[i], a_color, a_thick);
		}
	}

	// A lightning bolt, filled: from its top edge down to a step, across it, down to the tip
	// and back up. Its points run clockwise from the top edge's left end, as ImGui's
	// anti-aliased fill needs; it has no lines, so `a_thick` goes unused.
	void DrawLightningIcon(ImDrawList* a_draw, const IconFrame& a_frame, ImU32 a_color, float)
	{
		const std::array<ImVec2, 7> bolt{ a_frame.At(0.56f, 0.06f), a_frame.At(0.78f, 0.06f), a_frame.At(0.58f, 0.40f), a_frame.At(0.74f, 0.40f),
			a_frame.At(0.28f, 0.94f), a_frame.At(0.41f, 0.54f), a_frame.At(0.22f, 0.54f) };
		a_draw->AddConcavePolyFilled(bolt.data(), static_cast<int>(bolt.size()), a_color);
	}

	// A smith's hammer, filled: a block head across the top of a straight handle, the whole
	// leaning 45 degrees to the right, the head up and the drawing centred in the frame.
	void DrawHammerIcon(ImDrawList* a_draw, const IconFrame& a_frame, ImU32 a_color, float)
	{
		constexpr float kLean = 0.70710678f;  // the cosine and sine of 45 degrees
		constexpr float kPivotX = 0.45f;      // the point it leans about, of the side, which centres the leaning drawing
		constexpr float kPivotY = 0.55f;
		struct Point
		{
			float x, y;  // of the side, upright, from the point it leans about
		};
		// The head 0.44 by 0.22, the handle 0.12 wide and 0.60 long, clockwise from the head's top left.
		constexpr std::array<Point, 8> kUpright{ { { -0.22f, -0.40f }, { 0.22f, -0.40f }, { 0.22f, -0.18f }, { 0.06f, -0.18f }, { 0.06f, 0.42f },
			{ -0.06f, 0.42f }, { -0.06f, -0.18f }, { -0.22f, -0.18f } } };

		std::array<ImVec2, kUpright.size()> hammer;
		for (std::size_t i = 0; i < kUpright.size(); ++i) {
			const auto& p = kUpright[i];
			hammer[i] = a_frame.At(kPivotX + (p.x - p.y) * kLean, kPivotY + (p.x + p.y) * kLean);
		}
		a_draw->AddConcavePolyFilled(hammer.data(), static_cast<int>(hammer.size()), a_color);
	}

	// After "Color swatch" by Assetwave on Flaticon (Premium licence).
	// A swatch fan: three strips pinned at the lower left, an upright one in front, one leaning
	// to the upper right behind it and one lying to the right behind both, each with its far
	// end's corners rounded, the upright one's near end a half circle round the pin. Only what
	// a strip in front does not cover is drawn. Points are the source's 24 square, y down, on
	// the middle of its 1.5 wide stroke.
	void DrawChestIcon(ImDrawList* a_draw, const IconFrame& a_frame, ImU32 a_color, float a_thick)
	{
		constexpr float  kSource = 24.0f;    // the source's square
		constexpr float  kScale = 0.90f;     // about the middle, to the other icons' height
		constexpr float  kCorner = 2.0f;     // a far end's corner radius
		constexpr float  kHalfWidth = 4.0f;  // a strip's half width, the upright one's near-end radius
		constexpr ImVec2 kPin{ 6.75f, 17.25f };
		constexpr ImVec2 kDot{ 6.583f, 17.163f };  // the pin's head, where the source has it
		constexpr float  kDotRadius = 2.0f;
		constexpr float  kQuarter = IM_PI * 0.5f;  // a quarter turn, clockwise from the right as ImGui's arcs run
		constexpr float  kEighth = IM_PI * 0.25f;

		const float scale = kScale * a_frame.side / kSource;
		const auto  fraction = [&](float a_v) { return 0.5f + (a_v / kSource - 0.5f) * kScale; };
		const auto  at = [&](float a_x, float a_y) { return a_frame.Curve(fraction(a_x), fraction(a_y)); };
		const auto  arc = [&](ImVec2 a_centre, float a_radius, float a_from, float a_to) { a_draw->PathArcTo(at(a_centre.x, a_centre.y), a_radius * scale, a_from, a_to); };
		// ImGui's lines end square: an end that meets another line at an angle gets a round cap.
		const auto cap = [&](float a_x, float a_y) { a_draw->AddCircleFilled(at(a_x, a_y), a_thick * 0.5f, a_color); };

		// The upright strip, whole: the top corners, the right side, the half circle, the left side.
		arc({ kPin.x - kHalfWidth + kCorner, 4.75f }, kCorner, IM_PI, 3.0f * kQuarter);
		arc({ kPin.x + kHalfWidth - kCorner, 4.75f }, kCorner, 3.0f * kQuarter, 4.0f * kQuarter);
		a_draw->PathLineTo(at(kPin.x + kHalfWidth, kPin.y));
		arc(kPin, kHalfWidth, 0.0f, IM_PI);
		a_draw->PathStroke(a_color, ImDrawFlags_Closed, a_thick);

		// The leaning strip, out from behind the upright one's right side: its upper left side,
		// the far end's two corners, its lower right side down to the upright one's half circle.
		a_draw->PathLineTo(at(10.75f, 7.594f));
		arc({ 14.175f, 6.997f }, kCorner, -3.0f * kEighth, -kEighth);
		arc({ 17.003f, 9.825f }, kCorner, -kEighth, kEighth);
		a_draw->PathLineTo(at(9.578f, 20.078f));
		a_draw->PathStroke(a_color, ImDrawFlags_None, a_thick);
		cap(9.578f, 20.078f);

		// The lying strip, out from under the leaning one's lower right side: its top, the far
		// end's two corners, its bottom to the upright one's half circle, which it meets flush.
		a_draw->PathLineTo(at(16.407f, 13.25f));
		arc({ 19.25f, 15.25f }, kCorner, -kQuarter, 0.0f);
		arc({ 19.25f, 19.25f }, kCorner, 0.0f, kQuarter);
		a_draw->PathLineTo(at(kPin.x, kPin.y + kHalfWidth));
		a_draw->PathStroke(a_color, ImDrawFlags_None, a_thick);
		cap(16.407f, 13.25f);

		a_draw->AddCircleFilled(at(kDot.x, kDot.y), kDotRadius * scale, a_color);
	}

	// Two people, heads and shoulders: one in front at the left, and the head and right shoulder
	// of one behind at the right, the rest of them hidden by the first.
	void DrawPeopleIcon(ImDrawList* a_draw, const IconFrame& a_frame, ImU32 a_color, float a_thick)
	{
		const float s = a_frame.side;
		const auto  cap = [&](ImVec2 a_end) { a_draw->AddCircleFilled(a_end, a_thick * 0.5f, a_color); };  // ImGui's lines end square
		a_draw->AddCircle(a_frame.Curve(0.38f, 0.38f), 0.13f * s, a_color, 0, a_thick);
		a_draw->PathLineTo(a_frame.Pixel(0.14f, 0.86f));
		a_draw->PathBezierCubicCurveTo(a_frame.Curve(0.14f, 0.56f), a_frame.Curve(0.62f, 0.56f), a_frame.Pixel(0.62f, 0.86f));
		a_draw->PathStroke(a_color, ImDrawFlags_None, a_thick);
		a_draw->AddCircle(a_frame.Curve(0.64f, 0.28f), 0.11f * s, a_color, 0, a_thick);
		a_draw->PathLineTo(a_frame.Curve(0.64f, 0.535f));
		a_draw->PathBezierCubicCurveTo(a_frame.Curve(0.78f, 0.535f), a_frame.Curve(0.86f, 0.62f), a_frame.Pixel(0.86f, 0.76f));
		a_draw->PathStroke(a_color, ImDrawFlags_None, a_thick);
		for (const auto end : { a_frame.Pixel(0.14f, 0.86f), a_frame.Pixel(0.62f, 0.86f), a_frame.Curve(0.64f, 0.535f), a_frame.Pixel(0.86f, 0.76f) }) {
			cap(end);
		}
	}

	// Two diamonds, one over the other, in the layer badge's proportions (DrawIconBadge): the front
	// one whole, of the one behind what the front one leaves in view, its lower half and its upper
	// edges' ends up to where they pass under the front one's lower edges.
	void DrawLayersIcon(ImDrawList* a_draw, const IconFrame& a_frame, ImU32 a_color, float a_thick)
	{
		constexpr float kHalfWidth = 0.38f;                  // a diamond's tips from its centre, of the side
		constexpr float kHalfHeight = kHalfWidth * 0.6665f;  // the badge's diamond: 155.3 up to 233 across
		constexpr float kGap = kHalfWidth * 0.5352f;         // the centres apart: 124.69 to 233 in the badge
		constexpr float kFront = 0.5f - kGap * 0.5f;         // the centres, the pair about the frame's middle
		constexpr float kBack = 0.5f + kGap * 0.5f;
		constexpr float kLeft = 0.5f - kHalfWidth;
		constexpr float kRight = 0.5f + kHalfWidth;
		// The edges are parallel, so the back one's upper edges pass under the front one's lower
		// edges halfway between the centres, the frame's middle.
		constexpr float kHiddenX = kHalfWidth * (kGap * 0.5f) / kHalfHeight;

		const std::array<ImVec2, 4> front{ a_frame.Pixel(kLeft, kFront), a_frame.Pixel(0.5f, kFront - kHalfHeight), a_frame.Pixel(kRight, kFront),
			a_frame.Pixel(0.5f, kFront + kHalfHeight) };
		a_draw->AddPolyline(front.data(), static_cast<int>(front.size()), a_color, ImDrawFlags_Closed, a_thick);
		const std::array<ImVec2, 5> back{ a_frame.Pixel(kLeft + kHiddenX, 0.5f), a_frame.Pixel(kLeft, kBack), a_frame.Pixel(0.5f, kBack + kHalfHeight),
			a_frame.Pixel(kRight, kBack), a_frame.Pixel(kRight - kHiddenX, 0.5f) };
		a_draw->AddPolyline(back.data(), static_cast<int>(back.size()), a_color, ImDrawFlags_None, a_thick);
	}

	// After "Wardrobe" by Magnific on Flaticon (Premium licence).
	// A wardrobe: a cornice of two arches, the upper one running out past the body, over two
	// doors with upright handles either side of the seam, a drawer under a shelf, on two short
	// legs. Points are in the source's 512 square, y down.
	void DrawWardrobeIcon(ImDrawList* a_draw, const IconFrame& a_frame, ImU32 a_color, float a_thick)
	{
		constexpr float kSource = 512.0f;   // the source's square
		constexpr float kScale = 0.89f;     // about the middle, to the other icons' height
		constexpr float kArchRise = 30.0f;  // an arch's crest above its ends, in the source
		// An arch from its left end to its right, as cubic curves (control, control, end), y from
		// the line of its ends.
		constexpr std::array<ImVec2, 12> kArch{ { { 123.955f, 0.0f }, { 141.645f, -3.074f }, { 158.369f, -9.434f }, { 181.498f, -18.229f },
			{ 219.307f, -30.0f }, { 256.0f, -30.0f }, { 292.693f, -30.0f }, { 330.502f, -18.229f }, { 353.632f, -9.434f }, { 370.355f, -3.074f },
			{ 388.045f, 0.0f }, { 405.937f, 0.0f } } };

		// Shrunk, a crest rising less than a pixel reads as a flat line (18 px at 1080p), so such
		// a side draws the source at full size.
		const float scale = kArchRise / kSource * kScale * a_frame.side < 1.0f ? 1.0f : kScale;
		const auto  fraction = [&](float a_v) { return 0.5f + (a_v / kSource - 0.5f) * scale; };
		const auto  pixel = [&](float a_x, float a_y) { return a_frame.Pixel(fraction(a_x), fraction(a_y)); };
		const auto  curve = [&](float a_x, float a_y) { return a_frame.Curve(fraction(a_x), fraction(a_y)); };
		const auto  line = [&](float a_x0, float a_y0, float a_x1, float a_y1) { StrokeLine(a_draw, pixel(a_x0, a_y0), pixel(a_x1, a_y1), a_color, a_thick); };
		// ImGui's lines end square: a free end gets the source's round cap, without which a leg
		// is lost under the body's line at small sides.
		const auto cap = [&](float a_x, float a_y) { a_draw->AddCircleFilled(pixel(a_x, a_y), a_thick * 0.5f, a_color); };
		const auto arch = [&](float a_y) {
			a_draw->PathLineTo(pixel(106.063f, a_y));
			for (std::size_t i = 0; i < kArch.size(); i += 3) {
				const ImVec2& end = kArch[i + 2];
				a_draw->PathBezierCubicCurveTo(curve(kArch[i].x, a_y + kArch[i].y), curve(kArch[i + 1].x, a_y + kArch[i + 1].y),
					i + 3 == kArch.size() ? pixel(end.x, a_y + end.y) : curve(end.x, a_y + end.y));
			}
		};

		a_draw->PathLineTo(pixel(76.0f, 45.0f));
		arch(45.0f);
		a_draw->PathLineTo(pixel(436.0f, 45.0f));
		a_draw->PathStroke(a_color, ImDrawFlags_None, a_thick);
		arch(105.0f);
		a_draw->PathStroke(a_color, ImDrawFlags_None, a_thick);
		for (const auto& p : { ImVec2(106.0f, 45.0f), ImVec2(106.0f, 467.0f), ImVec2(406.0f, 467.0f), ImVec2(406.0f, 45.0f) }) {
			a_draw->PathLineTo(pixel(p.x, p.y));
		}
		a_draw->PathStroke(a_color, ImDrawFlags_None, a_thick);
		line(256.0f, 75.0f, 256.0f, 347.0f);   // the seam
		line(106.0f, 347.0f, 406.0f, 347.0f);  // the shelf
		line(226.0f, 407.0f, 286.0f, 407.0f);  // the drawer's handle
		cap(226.0f, 407.0f);
		cap(286.0f, 407.0f);
		for (const float x : { 196.0f, 316.0f }) {
			line(x, 195.0f, x, 256.0f);  // a door's handle
			cap(x, 195.0f);
			cap(x, 256.0f);
		}
		for (const float x : { 136.0f, 376.0f }) {
			line(x, 467.0f, x, 497.0f);  // a leg
			cap(x, 497.0f);
		}
		cap(76.0f, 45.0f);
		cap(436.0f, 45.0f);
	}

	// After "Reload" by shin_icons on Flaticon (Premium licence).
	// Two arrows following each other round a circle, clockwise: an arc over the top that ends
	// in the corner of an arrowhead at the upper right, its arms up and to the left, and the
	// same turned half round, under the bottom to the lower left. Points are in the source's 24
	// square, y down, on the middle of its 2 wide stroke.
	void DrawReloadIcon(ImDrawList* a_draw, const IconFrame& a_frame, ImU32 a_color, float a_thick)
	{
		constexpr float  kSource = 24.0f;         // the source's square
		constexpr float  kMiddle = 12.0f;         // the circle's centre, both ways
		constexpr float  kRadius = 9.0f;          // the circle
		constexpr float  kTail = 0.224f;          // an arc's free end, past the circle's side (radians)
		constexpr float  kHead = 0.340f;          // an arc's end at its arrowhead's corner, short of the other side (radians)
		constexpr ImVec2 kCorner{ 21.0f, 9.0f };  // the upper arrowhead's corner
		constexpr float  kArm = 4.0f;             // an arrowhead's arm

		const ImVec2 centre = a_frame.Curve(0.5f, 0.5f);
		const float  scale = a_frame.side / kSource;
		// ImGui's lines end square: a free end gets the source's round cap.
		const auto cap = [&](ImVec2 a_end) { a_draw->AddCircleFilled(a_end, a_thick * 0.5f, a_color); };
		// `turn` 1 draws the upper arrow, -1 the lower one: the upper one turned half round.
		for (const float turn : { 1.0f, -1.0f }) {
			const auto  at = [&](float a_x, float a_y) { return ImVec2(centre.x + (a_x - kMiddle) * scale * turn, centre.y + (a_y - kMiddle) * scale * turn); };
			const float from = (turn > 0.0f ? IM_PI : 0.0f) + kTail;  // clockwise from the right, as ImGui's arcs run
			a_draw->PathArcTo(centre, kRadius * scale, from, from + IM_PI - kTail - kHead);
			a_draw->PathStroke(a_color, ImDrawFlags_None, a_thick);
			cap(ImVec2(centre.x + std::cos(from) * kRadius * scale, centre.y + std::sin(from) * kRadius * scale));

			const std::array<ImVec2, 3> head{ at(kCorner.x, kCorner.y - kArm), at(kCorner.x, kCorner.y), at(kCorner.x - kArm, kCorner.y) };
			a_draw->AddPolyline(head.data(), static_cast<int>(head.size()), a_color, ImDrawFlags_None, a_thick);
			cap(head.front());
			cap(head.back());
		}
	}

	// What draws a Theme::HeadingIcon; nullptr for none.
	void DrawPaletteIcon(ImDrawList* a_draw, const IconFrame& a_frame, ImU32 a_color, float a_thick);

	using IconDrawer = void (*)(ImDrawList*, const IconFrame&, ImU32, float);
	IconDrawer HeadingIconDrawer(Theme::HeadingIcon a_icon)
	{
		switch (a_icon) {
		case Theme::HeadingIcon::kBackpack:
			return DrawBackpackIcon;
		case Theme::HeadingIcon::kDressedForm:
			return DrawDressedFormIcon;
		case Theme::HeadingIcon::kBareForm:
			return DrawDressFormIcon;
		case Theme::HeadingIcon::kWardrobe:
			return DrawWardrobeIcon;
		case Theme::HeadingIcon::kChest:
			return DrawChestIcon;
		case Theme::HeadingIcon::kStar:
			return DrawStarIcon;
		case Theme::HeadingIcon::kPalette:
			return DrawPaletteIcon;
		case Theme::HeadingIcon::kLightning:
			return DrawLightningIcon;
		case Theme::HeadingIcon::kHammer:
			return DrawHammerIcon;
		case Theme::HeadingIcon::kPeople:
			return DrawPeopleIcon;
		case Theme::HeadingIcon::kLayers:
			return DrawLayersIcon;
		case Theme::HeadingIcon::kReload:
			return DrawReloadIcon;
		case Theme::HeadingIcon::kNone:
			break;
		}
		return nullptr;
	}

	// Where a Theme::HeadingIcon's drawing is centred vertically, of its frame's side: halfway
	// between its topmost and lowest points, which the drawings above put off the frame's
	// middle (the backpack's handle is short of the top, the people's heads are).
	float HeadingIconCentre(Theme::HeadingIcon a_icon)
	{
		switch (a_icon) {
		case Theme::HeadingIcon::kBackpack:
			return 0.535f;  // the handle's top 0.19 to the body's bottom 0.88
		case Theme::HeadingIcon::kDressedForm:
			return 0.515f;  // the neck's top 0.10 to the feet 0.93
		case Theme::HeadingIcon::kBareForm:
			return 0.5225f;  // the neck's top 0.115 to the feet 0.93
		case Theme::HeadingIcon::kPeople:
			return 0.515f;  // the head behind's top 0.17 to the shoulders' bottom 0.86
		case Theme::HeadingIcon::kStar:
		case Theme::HeadingIcon::kWardrobe:   // the crest to the legs, the source's square about the middle
		case Theme::HeadingIcon::kChest:      // the swatch fan's source square about the middle
		case Theme::HeadingIcon::kPalette:    // the board, round about the frame's middle
		case Theme::HeadingIcon::kLightning:  // the top 0.06 to the tip 0.94
		case Theme::HeadingIcon::kHammer:     // the head's corner 0.11 to the handle's 0.89
		case Theme::HeadingIcon::kLayers:     // the pair about the frame's middle
		case Theme::HeadingIcon::kReload:     // the circle about the frame's middle
		case Theme::HeadingIcon::kNone:
			break;
		}
		return 0.5f;
	}

	// Draws `a_icon` as a square of `a_side` whose drawing is centred on screen Y `a_centreY`
	// (HeadingIconCentre), its left edge at `a_left`.
	void DrawIconCentredOn(ImDrawList* a_draw, Theme::HeadingIcon a_icon, float a_left, float a_centreY, float a_side, ImU32 a_color, float a_thick)
	{
		if (const auto icon = HeadingIconDrawer(a_icon)) {
			icon(a_draw, IconFrame{ ImVec2(a_left, a_centreY - HeadingIconCentre(a_icon) * a_side), a_side }, a_color, a_thick);
		}
	}

	// The middle of the current font's capitals, below the cursor's line top: halfway down the
	// capital E's glyph, in the font bound now.
	float CapsMiddle()
	{
		const auto* glyph = ImGui::GetFontBaked()->FindGlyph('E');
		return glyph ? (glyph->Y0 + glyph->Y1) * 0.5f : ImGui::GetTextLineHeight() * 0.5f;
	}

	// A painter's palette: a round board with a bite out of its lower right for the thumb, the
	// bite's two corners rounded, and three dabs of paint along the rim across from the bite,
	// smaller towards the upper right, each as far from the rim and from the next.
	void DrawPaletteIcon(ImDrawList* a_draw, const IconFrame& a_frame, ImU32 a_color, float a_thick)
	{
		constexpr float kRadius = 0.340f;                      // the board's, of the side
		constexpr float kBiteTop = 18.0f * IM_PI / 180.0f;     // where the bite leaves the rim, clockwise from the right
		constexpr float kBiteBottom = 82.0f * IM_PI / 180.0f;  // and where it meets it again
		constexpr float kRoundAngle = 14.0f * IM_PI / 180.0f;  // a rounded corner's reach along the rim
		constexpr float kRoundT = 0.22f;                       // and along the bite's curve, of its length
		constexpr int   kBiteSegments = 8;
		constexpr int   kRoundSegments = 8;
		struct Dab
		{
			float x, y, radius;  // of the side
		};
		constexpr std::array<Dab, 3> kDabs{ { { 0.333f, 0.597f, 0.079f }, { 0.342f, 0.378f, 0.072f }, { 0.529f, 0.295f, 0.064f } } };

		const ImVec2 centre = a_frame.At(0.50f, 0.50f);
		const float  radius = kRadius * a_frame.side;
		const auto   rim = [&](float a_angle) { return ImVec2(centre.x + std::cos(a_angle) * radius, centre.y + std::sin(a_angle) * radius); };
		const ImVec2 top = rim(kBiteTop);
		const ImVec2 bottom = rim(kBiteBottom);
		const ImVec2 control = a_frame.At(0.631f, 0.656f);
		const auto   bite = [&](float a_t) { return ImBezierQuadraticCalc(top, control, bottom, a_t); };
		const ImVec2 arcStart = rim(kBiteBottom + kRoundAngle);
		const ImVec2 arcEnd = rim(kBiteTop + 2.0f * IM_PI - kRoundAngle);
		const ImVec2 biteStart = bite(kRoundT);
		const ImVec2 biteEnd = bite(1.0f - kRoundT);
		// Round from the lower corner to the upper one, that corner's curve with the corner as its
		// control point, the bite, then the lower corner's curve, each without the point before it:
		// a point twice over would thicken the closed outline's join.
		a_draw->PathArcTo(centre, radius, kBiteBottom + kRoundAngle, kBiteTop + 2.0f * IM_PI - kRoundAngle);
		for (int i = 1; i <= kRoundSegments; ++i) {
			a_draw->PathLineTo(ImBezierQuadraticCalc(arcEnd, top, biteStart, static_cast<float>(i) / kRoundSegments));
		}
		for (int i = 1; i <= kBiteSegments; ++i) {
			a_draw->PathLineTo(bite(kRoundT + (1.0f - 2.0f * kRoundT) * static_cast<float>(i) / kBiteSegments));
		}
		for (int i = 1; i < kRoundSegments; ++i) {
			a_draw->PathLineTo(ImBezierQuadraticCalc(biteEnd, bottom, arcStart, static_cast<float>(i) / kRoundSegments));
		}
		a_draw->PathStroke(a_color, ImDrawFlags_Closed, a_thick);
		for (const auto& dab : kDabs) {
			a_draw->AddCircleFilled(a_frame.At(dab.x, dab.y), dab.radius * a_frame.side, a_color);
		}
	}

	// A die seen from above a corner: a hexagon, its corners kDiceInset in from the sides,
	// split into its three faces by lines from the centre; one pip on the top face, three on
	// the left one and two on the right one, each run of pips across its face's diagonal.
	void DrawDiceIcon(ImDrawList* a_draw, const IconFrame& a_frame, ImU32 a_color, float a_thick)
	{
		const float                 left = kDiceInset;
		const float                 right = 1.0f - kDiceInset;
		const std::array<ImVec2, 6> outline{ a_frame.At(0.50f, 0.08f), a_frame.At(right, 0.29f), a_frame.At(right, 0.71f), a_frame.At(0.50f, 0.92f),
			a_frame.At(left, 0.71f), a_frame.At(left, 0.29f) };
		a_draw->AddPolyline(outline.data(), static_cast<int>(outline.size()), a_color, ImDrawFlags_Closed, a_thick);
		const ImVec2 centre = a_frame.At(0.50f, 0.50f);
		for (const std::size_t corner : { std::size_t{ 1 }, std::size_t{ 3 }, std::size_t{ 5 } }) {
			a_draw->AddLine(centre, outline[corner], a_color, a_thick);
		}
		const float radius = (std::max)(1.0f, 0.05f * a_frame.side);
		for (const auto pip : { a_frame.At(0.50f, 0.29f), a_frame.At(0.26f, 0.50f), a_frame.At(0.32f, 0.605f), a_frame.At(0.38f, 0.71f),
				 a_frame.At(0.74f, 0.50f), a_frame.At(0.62f, 0.71f) }) {
			a_draw->AddCircleFilled(pip, radius, a_color);
		}
	}

	// After "Caution Sign" by smashingstocks on Flaticon (Premium licence).
	// A warning: a filled triangle, point up, its corners round, with an exclamation mark in it:
	// a bar narrowing downwards over a dot. A fill cannot have a hole, so the mark is drawn over
	// the triangle in the window's colour. Points are in the source's 30 square, y down, x from
	// its centre line; the left half mirrors the right one. The mark takes the background of the
	// window it is drawn in: a popup's or a tooltip's, else the window's.
	void DrawWarningIcon(ImDrawList* a_draw, const IconFrame& a_frame, ImU32 a_color, float)
	{
		constexpr float  kSource = 30.0f;  // the source's square
		constexpr ImVec2 kApex{ 0.0f, 3.855f };
		constexpr ImVec2 kSideTop{ 2.880f, 5.555f };  // the right side's straight run
		constexpr ImVec2 kSideBottom{ 11.583f, 21.245f };
		// The right half's corners as cubic curves: the apex's two control points, from the apex
		// to the side; the base corner's two curves (control, control, end), from the side round
		// to the base.
		constexpr std::array<ImVec2, 2> kApexCurve{ { { 1.220f, 3.855f }, { 2.290f, 4.495f } } };
		constexpr std::array<ImVec2, 6> kBaseCurve{ { { 12.153f, 22.275f }, { 12.143f, 23.495f }, { 11.543f, 24.515f }, { 10.943f, 25.535f },
			{ 9.873f, 26.145f }, { 8.693f, 26.145f } } };
		constexpr ImVec2                kBarShoulder{ 0.52f, 11.69f };  // the centre of the bar's upper right corner
		constexpr float                 kBarShoulderRadius = 1.45f;
		constexpr ImVec2                kBarFoot{ 0.0f, 16.85f };  // the centre of the bar's round lower end
		constexpr float                 kBarFootRadius = 1.36f;
		constexpr ImVec2                kDot{ 0.0f, 21.205f };
		constexpr float                 kDotRadius = 1.5f;

		const float unit = a_frame.side / kSource;
		const auto  at = [&](ImVec2 a_point, float a_half) { return a_frame.Curve(0.5f + a_half * a_point.x / kSource, a_point.y / kSource); };
		// Clockwise on screen, as ImGui's anti-aliased fill needs, from the right side's lower end
		// and back to its upper one: no point twice.
		a_draw->PathLineTo(at(kSideBottom, 1.0f));
		a_draw->PathBezierCubicCurveTo(at(kBaseCurve[0], 1.0f), at(kBaseCurve[1], 1.0f), at(kBaseCurve[2], 1.0f));
		a_draw->PathBezierCubicCurveTo(at(kBaseCurve[3], 1.0f), at(kBaseCurve[4], 1.0f), at(kBaseCurve[5], 1.0f));
		a_draw->PathLineTo(at(kBaseCurve[5], -1.0f));
		a_draw->PathBezierCubicCurveTo(at(kBaseCurve[4], -1.0f), at(kBaseCurve[3], -1.0f), at(kBaseCurve[2], -1.0f));
		a_draw->PathBezierCubicCurveTo(at(kBaseCurve[1], -1.0f), at(kBaseCurve[0], -1.0f), at(kSideBottom, -1.0f));
		a_draw->PathLineTo(at(kSideTop, -1.0f));
		a_draw->PathBezierCubicCurveTo(at(kApexCurve[1], -1.0f), at(kApexCurve[0], -1.0f), at(kApex, 1.0f));
		a_draw->PathBezierCubicCurveTo(at(kApexCurve[0], 1.0f), at(kApexCurve[1], 1.0f), at(kSideTop, 1.0f));
		a_draw->PathFillConvex(a_color);

		// The mark, as see-through as the triangle (a faded row's).
		const auto* root = ImGui::GetCurrentWindow()->RootWindow;
		const bool  popup = root && (root->Flags & (ImGuiWindowFlags_Popup | ImGuiWindowFlags_Tooltip)) != 0;
		const ImU32 mark = WithAlpha(ImGui::GetColorU32(popup ? ImGuiCol_PopupBg : ImGuiCol_WindowBg), (a_color >> IM_COL32_A_SHIFT) & 0xFF);
		a_draw->PathArcTo(at(kBarShoulder, 1.0f), kBarShoulderRadius * unit, -0.5f * IM_PI, 0.0f);
		a_draw->PathArcTo(at(kBarFoot, 1.0f), kBarFootRadius * unit, 0.0f, IM_PI);
		a_draw->PathArcTo(at(kBarShoulder, -1.0f), kBarShoulderRadius * unit, IM_PI, 1.5f * IM_PI);
		a_draw->PathFillConvex(mark);
		a_draw->AddCircleFilled(at(kDot, 1.0f), (std::max)(1.0f, kDotRadius * unit), mark);
	}

	// The radius of a drag grip's dots on the back buffer.
	float GripDotRadius()
	{
		constexpr float kRadius = 1.2f;  // pixels at 1080p

		return (std::max)(1.0f, kRadius * g_scale);
	}

	// A fold chevron's stroke on the back buffer.
	float FoldChevronThickness()
	{
		return (std::max)(1.0f, kFoldChevronStroke * g_scale);
	}

	// From a list row's left edge to a fold chevron (pixels on the back buffer): in Modern
	// kRuleEndPad, as much as the rule leaves at the right end, since the list's backdrop starts
	// at that edge; nothing in Vanilla and Nordic, whose rows run on past the content.
	float FoldChevronPad()
	{
		return g_skin == Theme::Skin::kModern ? kRuleEndPad * g_scale : 0.0f;
	}

	// From a list row's left edge to the text after a fold chevron (pixels on the back buffer):
	// the chevron's pad, half its stroke, its box and the inner spacing after it. Measured once
	// a frame: every draggable outfit row asks for it twice (DrawGrip, RowTextInset).
	// Contract: ImGui's thread, inside a frame.
	float FoldTextInset()
	{
		static int   measuredFrame = -1;
		static float inset = 0.0f;
		if (const int frame = ImGui::GetFrameCount(); frame != measuredFrame) {
			PushLabelFont();
			inset = FoldChevronPad() + FoldChevronThickness() * 0.5f + ImGui::GetFontSize() * kFoldChevronRatio + ImGui::GetStyle().ItemInnerSpacing.x;
			ImGui::PopFont();
			measuredFrame = frame;
		}
		return inset;
	}

	// From an outfit row's left edge to its grip's dots (pixels on the back buffer): with
	// Theme::Grip::kEdge where the fold headings' text starts (FoldTextInset), so the dots line
	// up with it.
	float GripPadX(Theme::Grip a_grip)
	{
		return a_grip == Theme::Grip::kEdge ? FoldTextInset() : kSituationNamePadX * g_scale;
	}

	// A drag grip placed by `a_grip` from a row's left edge `a_left`, its middle dots at `a_midY`
	// (screen pixels): two columns of three dots, in LabelText's grey at low alpha.
	void DrawGrip(ImDrawList* a_draw, float a_left, float a_midY, Theme::Grip a_grip)
	{
		constexpr unsigned kGreyAlpha = 110;  // of LabelText's grey, out of 255

		const ImU32 color = ImGui::GetColorU32(WithAlpha(LabelGrey(), kGreyAlpha));  // faded inside BeginDisabled
		const float radius = GripDotRadius();
		const float firstX = a_left + GripPadX(a_grip) + radius;  // the left column's centres
		const float step = kGripDotStep * g_scale;
		for (const float column : { 0.0f, 1.0f }) {
			for (const float row : { -1.0f, 0.0f, 1.0f }) {
				a_draw->AddCircleFilled(ImVec2(firstX + column * step, a_midY + row * step), radius, color);
			}
		}
	}

	// From an outfit row's left edge to its icon (pixels on the back buffer): where a tick
	// row's text starts (TickTextShift), kOutfitRowPadX for Grip::kLine, where a list heading's
	// text starts (ListHeadingShift) for Grip::kFlush, or on a draggable row
	// kGripTextGap past its grip's dots (DrawGrip).
	float RowTextInset(Theme::Grip a_grip)
	{
		switch (a_grip) {
		case Theme::Grip::kNone:
			return TickTextShift();
		case Theme::Grip::kLine:
			return kOutfitRowPadX * g_scale;
		case Theme::Grip::kFlush:
			return ListHeadingShift();
		case Theme::Grip::kEdge:
		case Theme::Grip::kName:
			break;
		}
		return GripPadX(a_grip) + (kGripDotStep + kGripTextGap) * g_scale + GripDotRadius() * 2.0f;
	}

	bool HasGrip(Theme::Grip a_grip)
	{
		return a_grip == Theme::Grip::kEdge || a_grip == Theme::Grip::kName;
	}

	// From a situation heading's left edge to its name (pixels on the back buffer), which leaves
	// the select mark its room; the grip dots under it (Theme::Grip::kName) line up with it.
	float SituationNameInset()
	{
		return kSituationNamePadX * g_scale;
	}

	// Whether an outfit row has its form mark: the dressed one of the current outfit, or the
	// bare one of the Default.
	bool HasFormMark(const Theme::OutfitMarks& a_marks)
	{
		return a_marks.current || a_marks.defaultOutfit;
	}

	// The form mark's tooltip (HasFormMark).
	const char* FormMarkTooltip(const Theme::OutfitMarks& a_marks)
	{
		if (!a_marks.current) {
			return g_texts.defaultOutfit;
		}
		return a_marks.defaultOutfit ? g_currentAndDefault.c_str() : g_texts.currentOutfit;
	}

	// One mark of an outfit row's name line: its square, centred on the line, `inset` in from
	// the line's right end to the square's right side, and its tooltip (null for none).
	struct OutfitMark
	{
		float       inset = 0.0f;
		float       side = 0.0f;
		const char* tooltip = nullptr;
	};

	// Where an outfit row's marks (Theme::OutfitMarks) sit, from the right end of its name line:
	// the star of an outfit chosen for a situation, then the form mark (HasFormMark), each a
	// square of the text height and kOutfitMarkGap after it; then the dot's square
	// (kMarkDotRoom), whose own room is its gap on either side, so the gap before it is dropped.
	struct OutfitMarkLayout
	{
		std::array<OutfitMark, 3> marks{};  // from the right
		int                       count = 0;
		float                     width = 0.0f;  // all the marks take at the line's right end, the gap to the name included
	};

	OutfitMarkLayout LayOutOutfitMarks(const Theme::OutfitMarks& a_marks)
	{
		const float      side = ImGui::GetTextLineHeight();
		const float      gap = kOutfitMarkGap * g_scale;
		OutfitMarkLayout layout;
		const auto       add = [&layout](float a_side, const char* a_tooltip) {
			layout.marks[static_cast<std::size_t>(layout.count++)] = OutfitMark{ layout.width, a_side, a_tooltip };
			layout.width += a_side;
		};
		if (a_marks.situations) {
			add(side, a_marks.situations);
			layout.width += gap;
		}
		if (HasFormMark(a_marks)) {
			add(side, FormMarkTooltip(a_marks));
			layout.width += gap;
		}
		if (a_marks.dot != Theme::MarkDot::kNone) {
			if (layout.count > 0) {
				layout.width -= gap;
			}
			add(kMarkDotRoom * g_scale, a_marks.dotTooltip);
		}
		return layout;
	}

	// The marks of `a_layout` at the right end `a_right` of an outfit row's name line (its x, and
	// the line's middle): the star and the form mark, dressed for the current outfit, bare for
	// the Default worn not now, in `a_color`; the dot in the palette's good or caution colour.
	void DrawOutfitMarks(ImDrawList* a_draw, ImVec2 a_right, const Theme::OutfitMarks& a_marks, const OutfitMarkLayout& a_layout, ImU32 a_color, float a_thick)
	{
		std::size_t next = 0;
		const auto  frame = [&]() {
			const auto& mark = a_layout.marks[next++];
			return IconFrame{ ImVec2(a_right.x - mark.inset - mark.side, a_right.y - mark.side * 0.5f), mark.side };
		};
		if (a_marks.situations) {
			DrawStarIcon(a_draw, frame(), a_color, a_thick);
		}
		if (HasFormMark(a_marks)) {
			(a_marks.current ? DrawDressedFormIcon : DrawDressFormIcon)(a_draw, frame(), a_color, a_thick);
		}
		if (a_marks.dot != Theme::MarkDot::kNone) {
			const ImU32 color = ImGui::GetColorU32(PaletteColor(a_marks.dot == Theme::MarkDot::kGood ? g_palette.good : g_palette.caution));
			a_draw->AddCircleFilled(frame().At(0.5f, 0.5f), kMarkDotSide * 0.5f * g_scale, color);
		}
	}

	// The texture of an outfit's icon: its key's, else the default key's (g_defaultIconKey);
	// nullptr when neither PNG is loaded.
	const IconTexture* OutfitIconTexture(std::string_view a_key)
	{
		auto found = g_rowIcons.find(a_key);
		if (found == g_rowIcons.end()) {
			found = g_rowIcons.find(g_defaultIconKey);
		}
		return found != g_rowIcons.end() ? &found->second : nullptr;
	}

	// The white icon of `a_key` tinted `a_tint`, `a_side` square from `a_topLeft`. Nothing when
	// OutfitIconTexture has none.
	void DrawTintedOutfitIcon(ImDrawList* a_draw, std::string_view a_key, ImVec2 a_topLeft, float a_side, ImU32 a_tint)
	{
		const auto* texture = OutfitIconTexture(a_key);
		if (!texture) {
			return;
		}
		const ImVec2 topLeft(std::round(a_topLeft.x), std::round(a_topLeft.y));
		a_draw->AddImage(texture->Id(a_side), topLeft, ImVec2(topLeft.x + a_side, topLeft.y + a_side), ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), a_tint);
	}

	// RowIcon::badge over an icon `a_side` square at `a_topLeft`, 0.6 of its side wide on its lower
	// right corner: two stacked diamonds, a light blue one over a dark blue one, each outlined in
	// near black, in fixed colours through the style alpha (a layers mark, drawn from its SVG).
	void DrawIconBadge(ImDrawList* a_draw, ImVec2 a_topLeft, float a_side)
	{
		constexpr float kBadgeRatio = 0.6f;     // the badge's width, of the icon's side
		constexpr float kOverhangRatio = 0.1f;  // how far it reaches past the icon's corner, of the icon's side
		// The SVG's units: its view box, its stroke width, the two diamonds' centres, and a diamond
		// with trimmed tips about its centre, clockwise on screen from the left tip, as ImGui's
		// anti-aliased fill needs.
		constexpr float                  kArtWidth = 519.89f;
		constexpr float                  kArtHeight = 486.3f;
		constexpr float                  kArtStroke = 43.0f;
		constexpr ImVec2                 kBackCentre{ 259.67f, 305.72f };
		constexpr ImVec2                 kFrontCentre{ 259.67f, 181.03f };
		constexpr std::array<ImVec2, 12> kDiamond{ ImVec2(-233.0f, 0.0f), ImVec2(-224.0f, -16.4f), ImVec2(-10.4f, -152.3f), ImVec2(0.0f, -155.3f),
			ImVec2(10.4f, -152.3f), ImVec2(224.0f, -16.4f), ImVec2(233.0f, 0.0f), ImVec2(224.0f, 16.4f), ImVec2(10.4f, 152.3f), ImVec2(0.0f, 155.3f),
			ImVec2(-10.4f, 152.3f), ImVec2(-224.0f, 16.4f) };

		const float  scale = std::round(a_side * kBadgeRatio) / kArtWidth;   // pixels per SVG unit
		const float  corner = a_side + std::round(a_side * kOverhangRatio);  // the badge's lower right corner, from the icon's top left
		const ImVec2 origin(std::round(a_topLeft.x + corner - kArtWidth * scale), std::round(a_topLeft.y + corner - kArtHeight * scale));
		const float  thick = (std::max)(1.0f, kArtStroke * scale);
		const ImU32  outline = ImGui::GetColorU32(IM_COL32(0x23, 0x1F, 0x20, 0xFF));
		const auto   diamond = [&](ImVec2 a_centre, ImU32 a_fill) {
			std::array<ImVec2, kDiamond.size()> points;
			for (std::size_t i = 0; i < kDiamond.size(); ++i) {
				points[i] = ImVec2(origin.x + (a_centre.x + kDiamond[i].x) * scale, origin.y + (a_centre.y + kDiamond[i].y) * scale);
			}
			a_draw->AddConvexPolyFilled(points.data(), static_cast<int>(points.size()), a_fill);
			a_draw->AddPolyline(points.data(), static_cast<int>(points.size()), outline, ImDrawFlags_Closed, thick);
		};
		diamond(kBackCentre, ImGui::GetColorU32(IM_COL32(0x29, 0x44, 0x7F, 0xFF)));
		diamond(kFrontCentre, ImGui::GetColorU32(IM_COL32(0x45, 0x76, 0xCE, 0xFF)));
	}

	// Notes `a_text` for ShowIconTooltip while the mouse is over the icon `a_side` square at
	// `a_topLeft`, in the current window as it can be reached: not under a popup and with no item
	// held (a drag's copy notes nothing). Nothing for a null `a_text`.
	void NoteIconTooltip(const char* a_text, ImVec2 a_topLeft, float a_side)
	{
		if (a_text && ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(a_topLeft, ImVec2(a_topLeft.x + a_side, a_topLeft.y + a_side))) {
			g_iconTooltip = a_text;
			g_iconTooltipFrame = ImGui::GetFrameCount();
		}
	}

	// The white icon `a_icon` tinted with its colour, through the style alpha, under its badge
	// if it has one; its tooltip noted while the mouse is over it.
	void DrawOutfitIconAt(ImDrawList* a_draw, ImVec2 a_topLeft, float a_side, const Theme::RowIcon& a_icon)
	{
		const ImU32 tint = ImGui::GetColorU32(IM_COL32((a_icon.rgb >> 16) & 0xFF, (a_icon.rgb >> 8) & 0xFF, a_icon.rgb & 0xFF, 255));
		DrawTintedOutfitIcon(a_draw, a_icon.key, a_topLeft, a_side, tint);
		if (a_icon.badge) {
			DrawIconBadge(a_draw, a_topLeft, a_side);
		}
		NoteIconTooltip(a_icon.tooltip, a_topLeft, a_side);
	}

	// A name's colour: `a_rgb` (0xRRGGBB; RowIcon::nameRgb, SubtitleRun::rgb), or `a_otherwise`
	// for 0. A style colour, so GetColorU32 and PushStyleColor bring the style alpha to it.
	ImVec4 NameColor(std::uint32_t a_rgb, const ImVec4& a_otherwise)
	{
		return a_rgb ? ImGui::ColorConvertU32ToFloat4(IM_COL32((a_rgb >> 16) & 0xFF, (a_rgb >> 8) & 0xFF, a_rgb & 0xFF, 0xFF)) : a_otherwise;
	}

	// An outfit row's icon: a square of the text height (kVanillaIconFontSize in Vanilla).
	float OutfitIconSide()
	{
		return std::round(g_skin == Theme::Skin::kVanilla ? kVanillaIconFontSize * g_scale : ImGui::GetTextLineHeight());
	}

	// The room an outfit row's icon takes before the name, the gap included; 0 when even the
	// default icon's PNG is missing, so the rows and the header's Name line up either way.
	float OutfitIconRoom()
	{
		return OutfitIconTexture(g_defaultIconKey) ? OutfitIconSide() + kRowIconGap * g_scale : 0.0f;
	}

	// The outfit's icon (`a_icon`; nullptr for none) before its name, its left edge at `a_left`
	// and centred on `a_midY`. Returns the room it takes before the name (OutfitIconRoom), 0
	// for none.
	float DrawOutfitIcon(ImDrawList* a_draw, float a_left, float a_midY, const Theme::RowIcon* a_icon)
	{
		if (!a_icon) {
			return 0.0f;
		}
		const float side = OutfitIconSide();
		if (a_icon->line != Theme::HeadingIcon::kNone) {
			// 1px lines at 1080p, through the style alpha.
			DrawIconCentredOn(a_draw, a_icon->line, a_left, a_midY, side, ImGui::GetColorU32(ImGuiCol_Text), (std::max)(1.0f, g_scale));
			return side + kRowIconGap * g_scale;
		}
		DrawOutfitIconAt(a_draw, ImVec2(a_left, a_midY - side * 0.5f), side, *a_icon);
		return OutfitIconRoom();
	}

	// An icon tile's or the icon field's fills: the hover colour while hovered, the selected colour with a rim while
	// selected, both with the frames' rounding, in every skin.
	void DrawTileFills(ImDrawList* a_draw, ImVec2 a_min, ImVec2 a_max, bool a_selected, bool a_hovered)
	{
		constexpr float kRimAlpha = 0.6f;  // of the text colour

		const float rounding = ImGui::GetStyle().FrameRounding;
		if (a_selected) {
			a_draw->AddRectFilled(a_min, a_max, ImGui::GetColorU32(ImGuiCol_Header), rounding);
			a_draw->AddRect(a_min, a_max, ImGui::GetColorU32(ImGuiCol_Text, kRimAlpha), rounding, 0, (std::max)(1.0f, g_scale));
		}
		if (a_hovered) {
			a_draw->AddRectFilled(a_min, a_max, ImGui::GetColorU32(ImGuiCol_HeaderHovered), rounding);
		}
	}

	// A list heading's icon (Theme::HeadingIcon), an 18px square in every skin, its left edge at
	// the text's start `a_topLeft` and centred on the text's line, in `a_color`. Returns the
	// room it takes before the text, a 6px gap included; 0 for none.
	// Contract: in the heading's font.
	float DrawHeadingIcon(ImDrawList* a_draw, ImVec2 a_topLeft, Theme::HeadingIcon a_icon, ImU32 a_color)
	{
		constexpr float kLineWidth = 1.0f;  // pixels at 1080p, as an outfit row's marks

		const auto icon = HeadingIconDrawer(a_icon);
		if (!icon) {
			return 0.0f;
		}
		const float side = kHeadingIconSide * g_scale;
		const float top = a_topLeft.y + (ImGui::GetTextLineHeight() - side) * 0.5f;
		icon(a_draw, IconFrame{ ImVec2(a_topLeft.x, top), side }, a_color, (std::max)(1.0f, kLineWidth * g_scale));
		return side + kRowIconGap * g_scale;
	}

	// The rule beside the tab column: Modern's 1px rule (Tailor 3.0's sidebar divider), Vanilla's
	// 2px rule, Nordic's rope, or 1px without its texture (pixels on the back buffer).
	float TabRuleWidth()
	{
		const float pixel = (std::max)(1.0f, std::floor(g_scale));
		if (g_skin == Theme::Skin::kNordic && g_tabRope.view) {
			return g_tabRope.size.x * g_scale;
		}
		return g_skin == Theme::Skin::kVanilla ? pixel * 2.0f : pixel;
	}

	// --- Labels ---------------------------------------------------------------

	// How much closer a field label's line sits to what follows it than the item spacing would
	// put it (pixels on the back buffer).
	float LabelGapTrim()
	{
		constexpr float kModernTrim = 2.0f;  // pixels at 1080p
		constexpr float kSquareTrim = 1.0f;  // Vanilla and Nordic, pixels at 1080p

		return (g_skin == Theme::Skin::kModern ? kModernTrim : kSquareTrim) * g_scale;
	}

	// Item spacing for a field label's line: a little tighter than the style's,
	// so the label sits closer to the control below it. Pop with PopStyleVar.
	void PushLabelSpacing()
	{
		const auto& spacing = ImGui::GetStyle().ItemSpacing;
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(spacing.x, (std::max)(0.0f, spacing.y - LabelGapTrim())));
	}

	constexpr float kLinkIconGap = 2.0f;  // pixels at 1080p, either side of a label link's icon, whose drawing keeps its own margin

	// A link's, column label's or tab icon's: LabelText's grey, or the lit colour while hovered,
	// the text colour in every skin.
	ImU32 LinkColor(bool a_hovered)
	{
		if (!a_hovered) {
			return ImGui::GetColorU32(LabelGrey());
		}
		return ImGui::GetColorU32(ImGuiCol_Text);
	}

	// A link's click area at the cursor, `a_size` (screen pixels, at least 1 each way), with
	// `a_label` at its top left, `a_indent` in from it, in LinkColor, lit while hovered. Returns
	// true when clicked; `a_hovered` (if any) says whether it is hovered.
	// Contract: in the font `a_size` was measured in; the label is the ImGui ID.
	bool LinkButton(const char* a_label, ImVec2 a_size, bool* a_hovered = nullptr, float a_indent = 0.0f)
	{
		const ImVec2 topLeft = ImGui::GetCursorScreenPos();
		const bool   clicked = ImGui::InvisibleButton(a_label, ImVec2((std::max)(1.0f, a_size.x), (std::max)(1.0f, a_size.y)), ImGuiButtonFlags_EnableNav);
		const bool   hovered = ImGui::IsItemHovered();
		ImGui::GetWindowDrawList()->AddText(ImVec2(topLeft.x + a_indent, topLeft.y), LinkColor(hovered), a_label);
		if (a_hovered) {
			*a_hovered = hovered;
		}
		return clicked;
	}

	// A filled square `a_side` pixels across, its corners rounded, with a plus
	// cut out of its middle so the window shows through. ImGui cannot cut a
	// hole, so four rotated copies of one piece are filled: a corner square and
	// the strip beyond one plus tip. They never overlap, so a translucent colour
	// stays even, and they meet on whole pixels, where ImGui's anti-aliasing
	// fringe (half a pixel each way) leaves no seam.
	void DrawPlusSquare(ImDrawList* a_draw, ImVec2 a_topLeft, float a_side, ImU32 a_color)
	{
		constexpr float kRounding = 4.0f;         // pixels at 1080p
		constexpr float kArmRatio = 0.12f;        // the plus's arm thickness, of the side
		constexpr float kTipMarginRatio = 0.22f;  // from the square's edge to the plus's tips, of the side
		constexpr int   kArcSegments = 6;

		const float s = std::floor(a_side);
		float       arm = (std::max)(2.0f, std::round(s * kArmRatio));
		if (std::fmod(s - arm, 2.0f) != 0.0f) {
			arm += 1.0f;  // whole-pixel arm edges, so the plus stays sharp
		}
		const float armLo = (s - arm) * 0.5f;  // the arms' edges
		const float armHi = (s + arm) * 0.5f;
		const float tip = std::round(s * kTipMarginRatio);
		const float r = (std::min)(kRounding * g_scale, armLo - 1.0f);  // short of the corner square's side, so no point repeats

		// The top-left piece, clockwise (ImGui's fill and fringe need it): the
		// rounded corner, along the top past the upper arm's tip strip, then
		// back left under the corner square.
		std::array<ImVec2, kArcSegments + 1 + 5> piece{};
		std::size_t                              n = 0;
		for (int i = 0; i <= kArcSegments; ++i) {
			const float a = IM_PI + IM_PI * 0.5f * static_cast<float>(i) / kArcSegments;
			piece[n++] = ImVec2(r + std::cos(a) * r, r + std::sin(a) * r);
		}
		for (const ImVec2 p : { ImVec2(armHi, 0.0f), ImVec2(armHi, tip), ImVec2(armLo, tip), ImVec2(armLo, armLo), ImVec2(0.0f, armLo) }) {
			piece[n++] = p;
		}

		const ImVec2 origin(std::floor(a_topLeft.x), std::floor(a_topLeft.y));
		for (int turn = 0; turn < 4; ++turn) {
			for (auto p : piece) {
				for (int k = 0; k < turn; ++k) {
					p = ImVec2(s - p.y, p.x);  // a quarter turn clockwise about the centre
				}
				a_draw->PathLineTo(ImVec2(origin.x + p.x, origin.y + p.y));
			}
			a_draw->PathFillConcave(a_color);
		}
	}
}

namespace Theme
{
	void LoadFonts(const std::filesystem::path& a_fontFolder)
	{
		// Same face ImGui picks by itself at this window's sizes; also stands in
		// for any skin whose font files are missing.
		g_defaultFont = ImGui::GetIO().Fonts->AddFontDefaultVector();
		MergeWindowsFonts(L"segoeui.ttf", 0.0f);

		LoadSkinFonts(Skin::kModern, a_fontFolder);
		LoadSkinFonts(Skin::kVanilla, a_fontFolder);
		LoadSkinFonts(Skin::kNordic, a_fontFolder);
	}

	void LoadTextures(ID3D11Device* a_device, const std::filesystem::path& a_textureFolder, std::vector<IconFile> a_icons, std::string a_defaultIconKey)
	{
		g_defaultIconKey = std::move(a_defaultIconKey);
		// The game's render thread already has COM; S_FALSE / RPC_E_CHANGED_MODE just mean that.
		const auto                                 init = ::CoInitializeEx(nullptr, COINIT_MULTITHREADED);
		Microsoft::WRL::ComPtr<IWICImagingFactory> wic;
		const auto                                 hr = ::CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic));
		if (FAILED(hr)) {
			logger::warn("WIC unavailable (HRESULT {:#x}); the skins draw plain stand-ins instead", static_cast<unsigned>(hr));
		} else {
			const auto folder = std::filesystem::current_path() / a_textureFolder;
			LoadOrnament(a_device, wic.Get(), folder, L"nordic-corner.png", g_cornerKnot);
			LoadOrnament(a_device, wic.Get(), folder, L"nordic-heading.png", g_headingRope);
			LoadOrnament(a_device, wic.Get(), folder, L"nordic-rope.png", g_tabRope);
			LoadOrnament(a_device, wic.Get(), folder, L"vanilla-equipped.png", g_vanillaEquipped);
			LoadOrnament(a_device, wic.Get(), folder, L"nordic-equipped.png", g_nordicEquipped);
			LoadOrnament(a_device, wic.Get(), folder, L"vanilla-checkbox.png", g_checkBox);
			LoadOrnament(a_device, wic.Get(), folder, L"vanilla-checkmark.png", g_checkMark);
			LoadOrnament(a_device, wic.Get(), folder, L"vanilla-dropdown.png", g_dropdownArrow);
			LoadOrnament(a_device, wic.Get(), folder, L"nordic-select-arrow.png", g_selectArrow);
			LoadOrnament(a_device, wic.Get(), folder, L"skyui-heading-rule.png", g_headingKnot);
			LoadOrnament(a_device, wic.Get(), folder, L"vanilla-scroll-arrow.png", g_scrollArrow);
			LoadOrnament(a_device, wic.Get(), folder, L"vanilla-corner.png", g_vanillaCorner);
			LoadRowIcons(a_device, wic.Get(), std::move(a_icons));
		}
		MakeHoverGlow(a_device);
		wic.Reset();
		if (SUCCEEDED(init)) {
			::CoUninitialize();
		}
	}

	void SetTexts(const Texts& a_texts)
	{
		g_texts = a_texts;
		g_currentAndDefault = std::string(a_texts.currentOutfit) + "\n" + a_texts.defaultOutfit;
	}

	void Apply(Skin a_skin, const Palette& a_palette, float a_displayHeight)
	{
		g_skin = a_skin;
		g_palette = a_palette;
		ImGuiStyle style;
		switch (a_skin) {
		case Skin::kVanilla:
			SetVanillaStyle(style, a_palette);
			break;
		case Skin::kNordic:
			SetNordicStyle(style, a_palette);
			break;
		default:
			SetModernStyle(style, a_palette);
			break;
		}

		const auto& loaded = LoadedFontsOf(a_skin);
		const float scale = ResolutionScale(a_displayHeight);
		g_scale = scale;
		style.FontSizeBase = FontFilesOf(a_skin).body.size;  // also sizes the default font when the skin's is missing
		style.WindowTitleAlign = ImVec2(0.5f, 0.5f);
		style.ScaleAllSizes(scale);
		// ImGui places a tooltip at the mouse plus (16, 10) times this scale; the software cursor it
		// would also scale is off (the game draws its own). Twice that keeps the tooltip clear of the
		// game's cursor, which is about 32px wide at 1080p.
		constexpr float kTooltipOffsetScale = 2.0f;
		style.MouseCursorScale = kTooltipOffsetScale * scale;
		style.FontScaleMain = scale;
		g_itemSpacingY = style.ItemSpacing.y;
		ImGui::GetStyle() = style;
		ImGui::GetIO().FontDefault = loaded.body ? loaded.body : g_defaultFont;
	}

	void DecorateWindow(bool a_popup)
	{
		if (g_skin == Skin::kVanilla) {
			DrawVanillaFrame(ImGui::GetColorU32(a_popup ? ImGuiCol_PopupBg : ImGuiCol_WindowBg));
			return;
		}
		if (g_skin != Skin::kNordic) {
			return;
		}
		auto*        draw = ImGui::GetWindowDrawList();
		const ImVec2 topLeft = ImGui::GetWindowPos();
		const ImVec2 size = ImGui::GetWindowSize();
		const ImVec2 bottomRight(topLeft.x + size.x, topLeft.y + size.y);
		DrawCornerKnot(draw, topLeft, 1.0f, 1.0f);
		DrawCornerKnot(draw, ImVec2(bottomRight.x, topLeft.y), -1.0f, 1.0f);
		DrawCornerKnot(draw, ImVec2(topLeft.x, bottomRight.y), 1.0f, -1.0f);
		DrawCornerKnot(draw, bottomRight, -1.0f, -1.0f);
	}

	namespace
	{
		// Moves the cursor so an item `a_width` wide is centred on what is left of the line.
		void CentreOnLine(float a_width)
		{
			ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (std::max)(0.0f, (ImGui::GetContentRegionAvail().x - a_width) * 0.5f));
		}

		// How a line of runs differs between a subtitle and a heading.
		struct RunLook
		{
			ImU32 plain;               // the parts that are no name
			float iconSide;            // a line icon's square, on the back buffer
			float iconThick;           // its lines
			bool  rowIconAsLine;       // a row icon sized and centred as the line icons (a subtitle's), else as an outfit row's
			bool  bodyLine = false;    // RunText: from the left in Nordic too, and its whole width claimed
			bool  namesPlain = false;  // the names and their icons in `plain` too, not the emphasis (RunText's `plainNames`)
		};

		// Whether a part is a name: it has an icon, or says so (SubtitleRun::isName).
		bool IsName(const SubtitleRun& a_run)
		{
			return a_run.icon != HeadingIcon::kNone || !a_run.rowIconKey.empty() || a_run.isName;
		}

		// The room a part's icon takes before its text, the gap included; a row icon's 0 when
		// even the default icon's PNG is missing (OutfitIconRoom).
		float RunIconRoom(const SubtitleRun& a_run, const RunLook& a_look)
		{
			if (a_run.icon != HeadingIcon::kNone) {
				return a_look.iconSide + kRowIconGap * g_scale;
			}
			if (a_run.rowIconKey.empty()) {
				return 0.0f;
			}
			if (!a_look.rowIconAsLine) {
				return OutfitIconRoom();
			}
			return OutfitIconTexture(g_defaultIconKey) ? a_look.iconSide + kRowIconGap * g_scale : 0.0f;
		}

		// A named part's icon, its room's left edge at `a_x` on the line whose top is `a_top`.
		void DrawRunIcon(ImDrawList* a_draw, const SubtitleRun& a_run, float a_x, float a_top, const RunLook& a_look, ImU32 a_color)
		{
			if (a_run.icon != HeadingIcon::kNone) {
				DrawIconCentredOn(a_draw, a_run.icon, a_x, a_top + CapsMiddle(), a_look.iconSide, a_color, a_look.iconThick);
			} else if (!a_run.rowIconKey.empty()) {
				// Whole pixels, so the PNG stays sharp.
				const float  side = a_look.rowIconAsLine ? a_look.iconSide : OutfitIconSide();
				const float  midY = a_look.rowIconAsLine ? CapsMiddle() : ImGui::GetTextLineHeight() * 0.5f;
				const ImVec2 topLeft(a_x, std::round(a_top + midY - side * 0.5f));
				DrawTintedOutfitIcon(a_draw, a_run.rowIconKey, topLeft, side, a_color);
				if (a_run.badge) {
					DrawIconBadge(a_draw, topLeft, side);
				}
				NoteIconTooltip(a_run.iconTooltip, topLeft, side);
			}
		}

		// The width of the parts on one line, their icons included.
		// Contract: in the font the line is laid out in.
		float RunsWidth(std::span<const SubtitleRun> a_runs, const RunLook& a_look)
		{
			float total = 0.0f;
			for (const auto& run : a_runs) {
				total += RunIconRoom(run, a_look) + ImGui::CalcTextSize(run.text).x;
			}
			return total;
		}

		// The parts drawn from `a_topLeft`, `a_total` (RunsWidth) wide, the names cut, the first
		// first, so they end within `a_avail`; the last name's cut leaves whatever still does not
		// fit to the window's clipping. Lays out nothing.
		// Contract: in the font the line is laid out in.
		void DrawRunsAt(ImDrawList* a_draw, std::span<const SubtitleRun> a_runs, const RunLook& a_look, ImVec2 a_topLeft, float a_total, float a_avail)
		{
			const ImVec4 emphasis = a_look.namesPlain ? ImGui::ColorConvertU32ToFloat4(a_look.plain) : EmphasisColor(false);  // the names' colour
			float        over = (std::max)(0.0f, a_total - a_avail);
			float        x = a_topLeft.x;
			for (const auto& run : a_runs) {
				const bool named = IsName(run);
				DrawRunIcon(a_draw, run, x, a_topLeft.y, a_look, ImGui::GetColorU32(emphasis));
				x += RunIconRoom(run, a_look);

				const ImVec2 size = ImGui::CalcTextSize(run.text);
				const float  cut = named ? (std::min)(over, (std::max)(0.0f, size.x - ImGui::CalcTextSize("...").x)) : 0.0f;
				const float  right = x + size.x - cut;
				const ImVec4 name = NameColor(run.rgb, emphasis);
				over -= cut;
				if (cut > 0.0f) {
					ImGui::PushStyleColor(ImGuiCol_Text, name);  // RenderTextEllipsis draws in the text colour
					ImGui::RenderTextEllipsis(a_draw, ImVec2(x, a_topLeft.y), ImVec2(right, a_topLeft.y + size.y), right, run.text, nullptr, &size);
					ImGui::PopStyleColor();
				} else {
					a_draw->AddText(ImVec2(x, a_topLeft.y), named ? ImGui::GetColorU32(name) : a_look.plain, run.text);
				}
				x = right;
			}
		}

		// The parts on one line, at the cursor (DrawRunsAt).
		// Contract: in the font the line is laid out in, with ItemSpacing the gap below it.
		void DrawRuns(std::span<const SubtitleRun> a_runs, const RunLook& a_look)
		{
			const float total = RunsWidth(a_runs, a_look);
			const float avail = ImGui::GetContentRegionAvail().x;
			if (g_skin == Skin::kNordic && !a_look.bodyLine) {
				CentreOnLine(total);
			}
			const ImVec2 topLeft = ImGui::GetCursorScreenPos();
			ImGui::Dummy(ImVec2(a_look.bodyLine ? total : (std::min)(total, avail), ImGui::GetTextLineHeight()));
			DrawRunsAt(ImGui::GetWindowDrawList(), a_runs, a_look, topLeft, total, avail);
		}

		// A line icon's square on the heading's own line, and its lines.
		// Contract: in the heading's font.
		float HeadingLineIconSide()
		{
			return std::round(ImGui::GetFontSize() * kHeadingLineIconRatio);
		}

		float HeadingLineIconThick()
		{
			return (std::max)(1.0f, kHeadingLineIconLineWidth * g_scale);
		}

		// How a heading's own line of runs is drawn (HeadingRunText, a heading dropdown's title).
		// Contract: in the heading's font.
		RunLook HeadingLineLook()
		{
			return { ImGui::GetColorU32(ImGuiCol_Text), HeadingLineIconSide(), HeadingLineIconThick(), false };
		}

		// A heading line of plain text after `a_icon` (if any), in the heading's font (DrawHeadingLines).
		void DrawHeadingLine(const char* a_text, HeadingIcon a_icon)
		{
			const bool  hasIcon = a_icon != HeadingIcon::kNone;
			const float side = hasIcon ? HeadingLineIconSide() : 0.0f;
			const float gap = hasIcon ? kRowIconGap * g_scale : 0.0f;
			if (g_skin == Skin::kNordic) {
				CentreOnLine(side + gap + ImGui::CalcTextSize(a_text).x);
			}
			if (hasIcon) {
				const ImVec2 topLeft = ImGui::GetCursorScreenPos();
				ImGui::Dummy(ImVec2(side, ImGui::GetTextLineHeight()));
				DrawIconCentredOn(ImGui::GetWindowDrawList(), a_icon, topLeft.x, topLeft.y + CapsMiddle(), side, ImGui::GetColorU32(ImGuiCol_Text), HeadingLineIconThick());
				ImGui::SameLine(0.0f, gap);
			}
			ImGui::TextUnformatted(a_text);
		}

		// A heading dropdown's line (BeginHeadingDropdown): `a_icon` as DrawHeadingLine draws it,
		// `a_title` as HeadingRunText draws its parts, names cut to keep the line in the window,
		// then the dropdown arrow, lit while hovered or `a_open`; all one button. Returns the
		// line's rect; `a_pressed` gets its click.
		// Contract: in the heading's font.
		ImRect DrawHeadingDropdownLine(const char* a_id, HeadingIcon a_icon, std::span<const SubtitleRun> a_title, bool a_open, bool& a_pressed)
		{
			const bool    hasIcon = a_icon != HeadingIcon::kNone;
			const float   side = hasIcon ? HeadingLineIconSide() : 0.0f;
			const float   gap = hasIcon ? kRowIconGap * g_scale : 0.0f;
			const RunLook look = HeadingLineLook();
			const float   titleWidth = RunsWidth(a_title, look);
			const ImVec2  arrow = DropdownArrowSize();
			const float   tail = ImGui::GetStyle().ItemInnerSpacing.x + arrow.x;
			const float   titleRoom = (std::max)(0.0f, ImGui::GetContentRegionAvail().x - side - gap - tail);
			const float   width = side + gap + (std::min)(titleWidth, titleRoom) + tail;
			if (g_skin == Skin::kNordic) {
				CentreOnLine(width);
			}
			const ImVec2 topLeft = ImGui::GetCursorScreenPos();
			const ImVec2 bottomRight(topLeft.x + width, topLeft.y + ImGui::GetTextLineHeight());
			a_pressed = ImGui::InvisibleButton(a_id, ImVec2(width, bottomRight.y - topLeft.y), ImGuiButtonFlags_EnableNav);
			const bool  lit = a_open || ImGui::IsItemHovered();
			auto*       draw = ImGui::GetWindowDrawList();
			const float capsMiddle = topLeft.y + CapsMiddle();
			if (hasIcon) {
				DrawIconCentredOn(draw, a_icon, topLeft.x, capsMiddle, side, ImGui::GetColorU32(ImGuiCol_Text), HeadingLineIconThick());
			}
			DrawRunsAt(draw, a_title, look, ImVec2(topLeft.x + side + gap, topLeft.y), titleWidth, titleRoom);
			DrawDropdownArrow(draw, ImVec2(bottomRight.x - arrow.x, capsMiddle - arrow.y * 0.5f), arrow, lit);
			return ImRect(topLeft, bottomRight);
		}

		// `a_drawLine`, the heading line, in the heading's font, then `a_drawSubtitle` when
		// `a_subtitled`, then Nordic's rule.
		template <class DrawLine, class DrawSubtitle>
		void DrawHeadingLines(DrawLine&& a_drawLine, bool a_subtitled, DrawSubtitle&& a_drawSubtitle)
		{
			const auto&     files = FontFilesOf(g_skin);
			const auto&     loaded = LoadedFontsOf(g_skin);
			const bool      ownFont = loaded.heading != nullptr;
			const bool      nordic = g_skin == Skin::kNordic;
			const bool      modern = g_skin == Skin::kModern;
			constexpr float kSubtitleGapAbove = 2.0f;         // every skin: extra room between the heading and its subtitle (pixels at 1080p)
			constexpr float kVanillaSubtitleGapBelow = 2.0f;  // Vanilla: extra room under the subtitle (pixels at 1080p)
			constexpr float kNordicSubtitleGapBelow = 4.0f;   // Nordic: extra room between the subtitle and the rule (pixels at 1080p)

			// The gap below an item comes from the item spacing in force while it is laid out:
			// the wider gap follows only the last element (the rule in Nordic), with a little
			// more after a subtitle in Vanilla and Nordic, and a little more above a subtitle.
			// Contract: every page's body opens with a LabelText, whose section gap
			// completes the heading's gap; the heading leaves that much out.
			const ImVec2 spacing = ImGui::GetStyle().ItemSpacing;
			const ImVec2 wider = HeadingGapSpacing(false);
			const ImVec2 aboveSubtitle(spacing.x, spacing.y + kSubtitleGapAbove * g_scale);
			const ImVec2 afterLast = HeadingGapSpacing(nordic);
			const float  gapBelow = modern ? 0.0f : (nordic ? kNordicSubtitleGapBelow : kVanillaSubtitleGapBelow);
			const ImVec2 belowSubtitle(afterLast.x, afterLast.y + gapBelow * g_scale);

			if (ownFont) {
				ImGui::PushFont(loaded.heading, files.heading.size);
			}
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, a_subtitled ? aboveSubtitle : afterLast);
			a_drawLine();
			ImGui::PopStyleVar();
			if (ownFont) {
				ImGui::PopFont();
			}

			if (a_subtitled) {
				ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, belowSubtitle);
				a_drawSubtitle();
				ImGui::PopStyleVar();
			}

			if (nordic) {
				ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, wider);
				DrawHeadingRule();
				ImGui::PopStyleVar();
			}
		}

		// The subtitle of HeadingText's plain-text form (DrawHeadingLines' a_drawSubtitle).
		void DrawPlainSubtitle(const char* a_subtitle)
		{
			ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
			// Nordic centres a subtitle that fits on one line; a longer one wraps from the left.
			const float width = ImGui::CalcTextSize(a_subtitle).x;
			if (g_skin == Skin::kNordic && width <= ImGui::GetContentRegionAvail().x) {
				CentreOnLine(width);
				ImGui::TextUnformatted(a_subtitle);
			} else {
				ImGui::TextWrapped("%s", a_subtitle);
			}
			ImGui::PopStyleColor();
		}

		// The subtitle of HeadingText's run form.
		void DrawRunSubtitle(std::span<const SubtitleRun> a_subtitle)
		{
			DrawRuns(a_subtitle, { ImGui::GetColorU32(ImGuiCol_TextDisabled), kHeadingIconSide * g_scale, (std::max)(1.0f, g_scale), true });  // 1px lines at 1080p
		}

		// BeginHeadingDropdown: the heading with its dropdown line, then the popup, opened as
		// ImGui::BeginCombo opens its own under the line, in Theme::BeginCombo's padding, field
		// style and scroll bar fade.
		template <class DrawSubtitle>
		bool BeginHeadingDropdownWith(const char* a_id, HeadingIcon a_icon, std::span<const SubtitleRun> a_title, float a_rowsWidth, bool a_subtitled, DrawSubtitle&& a_drawSubtitle)
		{
			const ImGuiID id = ImGui::GetID(a_id);
			const ImGuiID popup = ImHashStr("##ComboPopup", 0, id);  // ImGui::BeginCombo's name for its popup
			bool          open = ImGui::IsPopupOpen(popup, ImGuiPopupFlags_None);
			ImRect        line;
			DrawHeadingLines(
				[&] {
					bool pressed = false;
					line = DrawHeadingDropdownLine(a_id, a_icon, a_title, open, pressed);
					if (pressed && !open) {
						ImGui::OpenPopupEx(popup, ImGuiPopupFlags_None);
						open = true;
					}
				},
				a_subtitled, a_drawSubtitle);
			if (!open) {
				return false;
			}

			const auto   field = SkinnedStyle(FieldStyle{});
			const ImVec2 padding = g_skin == Skin::kModern ? kModernDropdownPadding : kSquareDropdownPadding;
			// The popup's sides are padded as DropdownWidth counts them; it ends at the screen's
			// bottom, scrolling past that.
			const float width = a_rowsWidth + (std::max)(padding.x * g_scale, FieldTextInset(field)) * 2.0f;
			const float height = ImGui::GetIO().DisplaySize.y - line.Max.y - ImGui::GetStyle().WindowPadding.y;
			ImGui::SetNextWindowSizeConstraints(ImVec2(width, 0.0f), ImVec2(FLT_MAX, (std::max)(height, ImGui::GetFrameHeightWithSpacing())));
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(padding.x * g_scale, padding.y * g_scale));
			const auto pushed = PushFieldStyle(field);
			g_comboFadeId = id;
			const int  colors = PushScrollbarColors(g_comboFadeId);
			const bool began = ImGui::BeginComboPopup(popup, line, ImGuiComboFlags_None);
			ImGui::PopStyleColor(colors);
			PopFieldStyle(pushed);
			ImGui::PopStyleVar();
			return began;
		}
	}

	void HeadingText(const char* a_text, const char* a_subtitle)
	{
		HeadingText(HeadingIcon::kNone, a_text, a_subtitle);
	}

	void HeadingText(const char* a_text, std::span<const SubtitleRun> a_subtitle)
	{
		HeadingText(HeadingIcon::kNone, a_text, a_subtitle);
	}

	void HeadingText(HeadingIcon a_icon, const char* a_text, const char* a_subtitle)
	{
		DrawHeadingLines([a_text, a_icon] { DrawHeadingLine(a_text, a_icon); }, a_subtitle && *a_subtitle, [a_subtitle] { DrawPlainSubtitle(a_subtitle); });
	}

	void HeadingText(HeadingIcon a_icon, const char* a_text, std::span<const SubtitleRun> a_subtitle)
	{
		DrawHeadingLines([a_text, a_icon] { DrawHeadingLine(a_text, a_icon); }, !a_subtitle.empty(), [a_subtitle] { DrawRunSubtitle(a_subtitle); });
	}

	bool BeginHeadingDropdown(const char* a_id, HeadingIcon a_icon, std::span<const SubtitleRun> a_title, const char* a_subtitle, float a_rowsWidth)
	{
		return BeginHeadingDropdownWith(a_id, a_icon, a_title, a_rowsWidth, a_subtitle && *a_subtitle, [a_subtitle] { DrawPlainSubtitle(a_subtitle); });
	}

	bool BeginHeadingDropdown(const char* a_id, HeadingIcon a_icon, std::span<const SubtitleRun> a_title, std::span<const SubtitleRun> a_subtitle, float a_rowsWidth)
	{
		return BeginHeadingDropdownWith(a_id, a_icon, a_title, a_rowsWidth, !a_subtitle.empty(), [a_subtitle] { DrawRunSubtitle(a_subtitle); });
	}

	bool BeginHeadingDropdown(const char* a_id, HeadingIcon a_icon, std::span<const SubtitleRun> a_title, std::span<const SubtitleRun> a_subtitle,
		std::span<const SubtitleRun> a_secondLine, float a_rowsWidth)
	{
		// The gap below an item is the item spacing in force as it is laid out: the first line
		// takes the style's own, read before the heading pushes its gaps, and the second keeps
		// the heading's gap below the subtitle (DrawHeadingLines).
		const ImVec2 spacing = ImGui::GetStyle().ItemSpacing;
		return BeginHeadingDropdownWith(a_id, a_icon, a_title, a_rowsWidth, true, [a_subtitle, a_secondLine, spacing] {
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, spacing);
			DrawRunSubtitle(a_subtitle);
			ImGui::PopStyleVar();
			DrawRunSubtitle(a_secondLine);
		});
	}

	void EndHeadingDropdown(bool a_open)
	{
		if (a_open) {
			DrawSkinScrollbar(UpdateScrollbarFade(g_comboFadeId));
			ImGui::EndCombo();
		}
	}

	void HeadingRunText(std::span<const SubtitleRun> a_title)
	{
		DrawHeadingLines([a_title] { DrawRuns(a_title, HeadingLineLook()); }, false, [] {});
	}

	void PopupTitle(const char* a_text)
	{
		const bool ownFont = PushHeadingFont();
		ImGui::TextUnformatted(a_text);
		if (ownFont) {
			ImGui::PopFont();
		}
	}

	void RunText(std::span<const SubtitleRun> a_parts, bool a_plainNames)
	{
		DrawRuns(a_parts, { ImGui::GetColorU32(ImGuiCol_Text), kHeadingIconSide * g_scale, (std::max)(1.0f, g_scale), true, true, a_plainNames });  // 1px lines at 1080p
	}

	namespace
	{
		// Chinese and Japanese have no spaces: a line of them may break after any character
		// (U+2E80 on: CJK, kana, fullwidth forms, Hangul), but not before a mark that may not
		// start a line nor after one that may not end it (the common kinsoku rules).
		bool IsCjk(unsigned int a_char)
		{
			return a_char >= 0x2E80;
		}

		// Closing brackets and punctuation, ASCII and fullwidth, small kana, the long vowel mark,
		// the iteration marks and the ellipsis: ) ] } . , ! ? : ; 、 。 ， ． ） 」 』 】 〕 〉 》
		// ！ ？ ： ； ー ・ ぁ ぃ ぅ ぇ ぉ っ ゃ ゅ ょ ゎ ァ ィ ゥ ェ ォ ッ ャ ュ ョ ヮ ヵ ヶ 々 〜 …
		bool MayNotStartLine(unsigned int a_char)
		{
			constexpr std::u32string_view kMarks =
				U")]}.,!?:;、。，．）」』】〕〉》！？：；ー・"
				U"ぁぃぅぇぉっゃゅょゎァィゥェォッャュョヮ"
				U"ヵヶ々〜…";
			return kMarks.find(static_cast<char32_t>(a_char)) != std::u32string_view::npos;
		}

		// Opening brackets: ( [ { （ 「 『 【 〔 〈 《
		bool MayNotEndLine(unsigned int a_char)
		{
			constexpr std::u32string_view kMarks = U"([{（「『【〔〈《";
			return kMarks.find(static_cast<char32_t>(a_char)) != std::u32string_view::npos;
		}

		// The first character of `a_text`; 0 for none.
		unsigned int FirstChar(std::string_view a_text)
		{
			unsigned int c = 0;
			if (!a_text.empty()) {
				ImTextCharFromUtf8(&c, a_text.data(), a_text.data() + a_text.size());
			}
			return c;
		}

		// Where the piece of a run's plain text `a_text` from `a_at` ends, and whether a line may
		// break there: after a space, or after a CJK character a line may break after, judged by
		// the next character, in `a_next` (the text after this part) past this part's end. With
		// no such place, at the end of `a_text` and no break, so the piece joins the next part's.
		std::pair<std::size_t, bool> PieceEnd(std::string_view a_text, std::size_t a_at, std::string_view a_next)
		{
			const char* begin = a_text.data();
			const char* end = begin + a_text.size();
			for (const char* s = begin + a_at; s < end;) {
				unsigned int c = 0;
				s += ImTextCharFromUtf8(&c, s, end);
				const auto at = static_cast<std::size_t>(s - begin);
				if (c == ' ') {
					return { at, true };
				}
				if (IsCjk(c) && !MayNotEndLine(c) && !MayNotStartLine(FirstChar(s < end ? a_text.substr(at) : a_next))) {
					return { at, true };
				}
			}
			return { a_text.size(), false };
		}
	}

	// Laid out twice: once to find the lines and the widest, so the item claims its size before
	// the drawing, and once to draw.
	void RunTextWrapped(std::span<const SubtitleRun> a_parts)
	{
		struct Piece
		{
			std::size_t      part;
			std::string_view text;
			float            iconRoom;    // a name's, on its piece
			float            width;       // the icon's room and the text's
			bool             breakAfter;  // a line may break after it (PieceEnd)
		};
		const RunLook look{ ImGui::GetColorU32(ImGuiCol_Text), kHeadingIconSide * g_scale, (std::max)(1.0f, g_scale), true, true };  // 1px lines at 1080p
		// A plain part's pieces end where a line may break (PieceEnd); a name is one piece.
		std::vector<Piece> pieces;
		for (std::size_t i = 0; i < a_parts.size(); ++i) {
			const auto&            part = a_parts[i];
			const std::string_view text = part.text;
			if (IsName(part)) {
				const float room = RunIconRoom(part, look);
				pieces.push_back({ i, text, room, room + ImGui::CalcTextSize(text.data(), text.data() + text.size()).x, false });
				continue;
			}
			const std::string_view next = i + 1 < a_parts.size() ? std::string_view(a_parts[i + 1].text) : std::string_view{};
			for (std::size_t at = 0; at < text.size();) {
				const auto [end, breaks] = PieceEnd(text, at, next);
				const auto piece = text.substr(at, end - at);
				pieces.push_back({ i, piece, 0.0f, ImGui::CalcTextSize(piece.data(), piece.data() + piece.size()).x, breaks });
				at = end;
			}
		}
		const ImVec2 origin = ImGui::GetCursorScreenPos();
		const float  wrap = ImGui::CalcWrapWidthForPos(origin, (std::max)(0.0f, ImGui::GetCurrentWindow()->DC.TextWrapPos));
		const float  lineHeight = ImGui::GetTextLineHeight();
		const float  spaceWidth = ImGui::CalcTextSize(" ").x;
		// Calls `a_place(piece, x, line)` for each piece; returns the lines and the widest. A
		// word, the pieces up to one a line may break after, goes to the next line when it would
		// pass the edge, its trailing space left hanging.
		const auto layOut = [&](auto&& a_place) {
			float x = 0.0f;
			float widest = 0.0f;
			int   line = 0;
			for (std::size_t p = 0; p < pieces.size();) {
				std::size_t end = p;
				float       width = 0.0f;
				do {
					width += pieces[end].width;
				} while (!pieces[end++].breakAfter && end < pieces.size());
				const float hanging = pieces[end - 1].text.ends_with(' ') ? spaceWidth : 0.0f;
				if (x > 0.0f && x + width - hanging > wrap) {
					++line;
					x = 0.0f;
				}
				for (; p < end; ++p) {
					a_place(pieces[p], x, line);
					x += pieces[p].width;
				}
				widest = (std::max)(widest, (std::min)(x - hanging, wrap));
			}
			return std::pair{ line + 1, widest };
		};
		const auto [lines, widest] = layOut([](const Piece&, float, int) {});
		ImGui::Dummy(ImVec2(widest, static_cast<float>(lines) * lineHeight));

		auto*       draw = ImGui::GetWindowDrawList();
		const ImU32 emphasis = ImGui::GetColorU32(EmphasisColor(false));
		const float right = origin.x + wrap;
		layOut([&](const Piece& a_piece, float a_x, int a_line) {
			const auto&  part = a_parts[a_piece.part];
			const bool   named = IsName(part);
			const ImVec2 at(origin.x + a_x, origin.y + static_cast<float>(a_line) * lineHeight);
			if (named) {
				DrawRunIcon(draw, part, at.x, at.y, look, emphasis);
			}
			const float  left = at.x + a_piece.iconRoom;
			const char*  begin = a_piece.text.data();
			const char*  end = begin + a_piece.text.size();
			const ImVec2 size = ImGui::CalcTextSize(begin, end);
			const ImVec4 name = NameColor(part.rgb, EmphasisColor(false));
			if (named && left + size.x > right) {
				ImGui::PushStyleColor(ImGuiCol_Text, name);  // RenderTextEllipsis draws in the text colour
				ImGui::RenderTextEllipsis(draw, ImVec2(left, at.y), ImVec2(right, at.y + size.y), right, begin, end, &size);
				ImGui::PopStyleColor();
			} else {
				draw->AddText(ImVec2(left, at.y), named ? ImGui::GetColorU32(name) : look.plain, begin, end);
			}
		});
	}

	namespace
	{
		// The square of a LinkRun's warning mark, and the room it takes before the run's text.
		float RunMarkSide()
		{
			return ImGui::GetTextLineHeight() - kHeadingIconShrink * g_scale;  // as SituationHeading's
		}

		float RunMarkRoom()
		{
			return RunMarkSide() + ImGui::GetStyle().ItemInnerSpacing.x;
		}

		// The room the warning marks of the runs starting in [`a_from`, `a_to`) of `a_text`
		// take (LinkRun::warning).
		float MarksWithin(std::span<const LinkRun> a_runs, const char* a_text, const char* a_from, const char* a_to)
		{
			float       room = 0.0f;
			const char* start = a_text;
			for (const auto& run : a_runs) {
				const std::size_t length = std::strlen(run.text);
				if (run.warning && length > 0 && start >= a_from && start < a_to) {
					room += RunMarkRoom();
				}
				start += length;
			}
			return room;
		}

		// `a_text`, the runs' texts joined, laid out wrapped to `a_wrapWidth` in the current
		// font as TextWrapped lays it out, a line narrowed by the room of the warning marks on
		// it: calls `a_piece(run, begin, end, offset, width, mark)` for each part of a run on
		// one line, `offset` its top left from the text's, `mark` the room of the run's warning
		// mark before its text there (0 for none), `width` that of the text alone. Returns the
		// number of lines.
		template <class Piece>
		int LayOutLinkRuns(std::span<const LinkRun> a_runs, std::string_view a_text, float a_wrapWidth, Piece&& a_piece)
		{
			auto*       font = ImGui::GetFont();
			const float size = ImGui::GetFontSize();
			const float lineHeight = ImGui::GetTextLineHeight();
			const char* begin = a_text.data();
			const char* end = begin + a_text.size();
			std::size_t run = 0;
			std::size_t runStart = 0;
			std::size_t runEnd = a_runs.empty() ? 0 : std::strlen(a_runs[0].text);
			int         lines = 0;
			for (const char* line = begin; line < end; ++lines) {
				// Narrowed by the marks on the line; narrower, the line may hold fewer, so again
				// until the room kept covers them.
				const char* lineEnd = nullptr;
				for (float kept = 0.0f;;) {
					lineEnd = font->CalcWordWrapPosition(size, line, end, (std::max)(1.0f, a_wrapWidth - kept));
					if (lineEnd <= line) {
						lineEnd = line + 1;  // ImGui puts at least a character on a line; never loop on none
					}
					const float marks = MarksWithin(a_runs, begin, line, lineEnd);
					if (marks <= kept) {
						break;
					}
					kept = marks;
				}
				float x = 0.0f;
				for (const char* at = line; at < lineEnd;) {
					while (begin + runEnd <= at) {  // empty runs too
						runStart = runEnd;
						runEnd += std::strlen(a_runs[++run].text);
					}
					const char* pieceEnd = (std::min)(lineEnd, begin + runEnd);
					const float width = font->CalcTextSizeA(size, FLT_MAX, 0.0f, at, pieceEnd).x;
					const float mark = a_runs[run].warning && at == begin + runStart ? RunMarkRoom() : 0.0f;
					a_piece(run, at, pieceEnd, ImVec2(x, static_cast<float>(lines) * lineHeight), width, mark);
					x += mark + width;
					at = pieceEnd;
				}
				line = ImTextCalcWordWrapNextLineStart(lineEnd, end);
			}
			return lines;
		}
	}

	// Laid out twice: once to find the run under the mouse, so the drawing knows which to
	// light, and once to draw.
	int RunLinks(std::span<const LinkRun> a_runs, bool a_lit, int* a_hovered)
	{
		std::string text;
		for (const auto& run : a_runs) {
			text += run.text;
		}
		const ImVec2 origin = ImGui::GetCursorScreenPos();
		// At the text wrap position pushed (a tooltip's), else the content width.
		const float  pushedWrap = ImGui::GetCurrentWindow()->DC.TextWrapPos;
		const float  wrapWidth = (std::max)(1.0f, pushedWrap >= 0.0f ? ImGui::CalcWrapWidthForPos(origin, pushedWrap) : ImGui::GetContentRegionAvail().x);
		const float  lineHeight = ImGui::GetTextLineHeight();
		const ImVec2 mouse = ImGui::GetIO().MousePos;
		int          under = -1;
		const int    lines = LayOutLinkRuns(a_runs, text, wrapWidth, [&](std::size_t a_run, const char*, const char*, ImVec2 a_offset, float a_width, float a_mark) {
			const ImVec2 topLeft(origin.x + a_offset.x, origin.y + a_offset.y);
			if (a_runs[a_run].link && ImRect(topLeft, ImVec2(topLeft.x + a_mark + a_width, topLeft.y + lineHeight)).Contains(mouse)) {
				under = static_cast<int>(a_run);
			}
		});
		const bool   pressed = ImGui::InvisibleButton("##RunLinks", ImVec2(wrapWidth, (std::max)(1.0f, static_cast<float>(lines) * lineHeight)));
		const int    hovered = ImGui::IsItemHovered() ? under : -1;
		if (a_hovered) {
			*a_hovered = hovered;
		}

		auto*       draw = ImGui::GetWindowDrawList();
		const ImU32 plain = ImGui::GetColorU32(ImGuiCol_Text);
		const ImU32 lit = LinkColor(true);
		const float underlineY = std::round(ImGui::GetFontBaked()->Ascent + g_scale);  // 1px under the baseline at 1080p
		const float thick = (std::max)(1.0f, std::round(g_scale));
		const float markSide = RunMarkSide();
		LayOutLinkRuns(a_runs, text, wrapWidth, [&](std::size_t a_run, const char* a_begin, const char* a_end, ImVec2 a_offset, float a_width, float a_mark) {
			const bool  on = a_lit && static_cast<int>(a_run) == hovered;
			const ImU32 own = a_runs[a_run].color != 0 ? ImGui::GetColorU32(a_runs[a_run].color) : plain;  // the style alpha applied, as to the text colour
			if (a_mark > 0.0f) {
				const IconFrame frame{ ImVec2(origin.x + a_offset.x, origin.y + a_offset.y + (lineHeight - markSide) * 0.5f), markSide };
				DrawWarningIcon(draw, frame, on ? lit : own, thick);
			}
			const ImVec2 at(origin.x + a_offset.x + a_mark, origin.y + a_offset.y);
			draw->AddText(at, on ? lit : own, a_begin, a_end);
			if (on) {
				draw->AddRectFilled(ImVec2(at.x, at.y + underlineY), ImVec2(at.x + a_width, at.y + underlineY + thick), lit);
			}
		});
		return pressed ? hovered : -1;
	}

	float HeadingTabsWidth(std::span<const char* const> a_labels)
	{
		const bool  ownFont = PushHeadingFont();
		const float separator = ImGui::CalcTextSize(kTabSeparator).x + ImGui::GetStyle().ItemSpacing.x * 2.0f;
		float       width = 0.0f;
		for (std::size_t i = 0; i < a_labels.size(); ++i) {
			width += ImGui::CalcTextSize(a_labels[i]).x + (i > 0 ? separator : 0.0f);
		}
		if (ownFont) {
			ImGui::PopFont();
		}
		return width;
	}

	// Every tab sits on the heading's one line, so each is laid out with the spacing of its
	// last line (HeadingText's).
	void BeginHeadingTabs(std::span<const char* const> a_labels)
	{
		const bool nordic = g_skin == Skin::kNordic;
		if (nordic) {
			const float width = HeadingTabsWidth(a_labels);
			ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (std::max)(0.0f, (ImGui::GetContentRegionAvail().x - width) * 0.5f));
		}
		PushHeadingFont();
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, HeadingGapSpacing(nordic));
	}

	void HeadingTabSeparator()
	{
		ImGui::SameLine();
		ImGui::TextDisabled("%s", kTabSeparator);
		ImGui::SameLine();
	}

	void EndHeadingTabs()
	{
		ImGui::PopStyleVar();
		if (LoadedFontsOf(g_skin).heading) {
			ImGui::PopFont();
		}
		if (g_skin == Skin::kNordic) {
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, HeadingGapSpacing(false));
			DrawHeadingRule();
			ImGui::PopStyleVar();
		}
	}

	float Scale()
	{
		return g_scale;
	}

	void SectionGap()
	{
		ImGui::SetCursorPosY(ImGui::GetCursorPosY() + SectionGapAt1080() * g_scale);
	}

	// LabelText's and CountText's line: the label font, or with `a_small` the small font; with
	// `a_icon` that icon first (LabelText).
	void FieldLineText(const char* a_text, bool a_opensField, bool a_small, Theme::HeadingIcon a_icon)
	{
		if (a_opensField) {
			SectionGap();
		} else {
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + kCountLineGap * g_scale);
		}
		// The gap below an item comes from the item spacing in force while it is laid out.
		PushLabelSpacing();
		ImGui::PushStyleColor(ImGuiCol_Text, LabelGrey());
		if (a_small) {
			PushSmallFont();
		} else {
			PushLabelFont();
		}
		if (a_icon != Theme::HeadingIcon::kNone) {
			// The icon's drawing centred on the capitals, which sit high on the line. The label's
			// grey through the style alpha, so it fades with the label; 1px lines at 1080p.
			const float  side = kHeadingIconSide * g_scale;
			const ImVec2 topLeft = ImGui::GetCursorScreenPos();
			ImGui::Dummy(ImVec2(side, ImGui::GetTextLineHeight()));
			DrawIconCentredOn(ImGui::GetWindowDrawList(), a_icon, topLeft.x, topLeft.y + CapsMiddle(), side, ImGui::GetColorU32(ImGuiCol_Text), (std::max)(1.0f, g_scale));
			ImGui::SameLine(0.0f, kRowIconGap * g_scale);
		}
		ImGui::TextUnformatted(a_text);
		ImGui::PopFont();
		ImGui::PopStyleColor();
		ImGui::PopStyleVar();
	}

	void LabelText(const char* a_text, bool a_opensField, bool a_star)
	{
		FieldLineText(Caps(a_text).c_str(), a_opensField, false, a_star ? HeadingIcon::kStar : HeadingIcon::kNone);
	}

	void LabelText(const char* a_text, HeadingIcon a_icon, bool a_opensField)
	{
		FieldLineText(Caps(a_text).c_str(), a_opensField, false, a_icon);
	}

	void CountText(const char* a_text, bool a_opensField)
	{
		FieldLineText(a_text, a_opensField, true, HeadingIcon::kNone);
	}

	namespace
	{
		float LabelLinkWidth(const char* a_label, HeadingIcon a_icon, const char* a_afterIcon)
		{
			PushSmallFont();
			const float side = ImGui::GetFontSize();
			float       width = side + ImGui::GetStyle().ItemInnerSpacing.x + ImGui::CalcTextSize(a_label).x;
			if (a_icon != HeadingIcon::kNone) {
				width += side + kLinkIconGap * 2.0f * g_scale;
			}
			if (a_afterIcon) {
				width += ImGui::CalcTextSize(a_afterIcon).x;
			}
			ImGui::PopFont();
			return width;
		}
	}

	bool LabelLink(const char* a_label, LinkLine a_line, HeadingIcon a_icon, const char* a_afterIcon)
	{
		constexpr float kNextLineGap = 4.0f;  // pixels at 1080p, on top of the item spacing

		const float width = LabelLinkWidth(a_label, a_icon, a_afterIcon);
		PushSmallFont();
		const auto&  style = ImGui::GetStyle();
		const float  side = ImGui::GetFontSize();
		const ImVec2 text = ImGui::CalcTextSize(a_label);

		const bool atLeft = a_line == LinkLine::kNextLeft;
		if (a_line == LinkLine::kSame) {
			ImGui::SameLine();
		} else {
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + kNextLineGap * g_scale);
		}
		if (!atLeft) {
			ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (std::max)(0.0f, ImGui::GetContentRegionAvail().x - width));
		}
		const ImVec2 topLeft = ImGui::GetCursorScreenPos();
		if (!atLeft) {
			PushLabelSpacing();  // the line's gap below stays LabelText's
		}
		const bool clicked = ImGui::InvisibleButton(a_afterIcon ? a_afterIcon : a_label, ImVec2(width, (std::max)(side, text.y)), ImGuiButtonFlags_EnableNav);
		if (!atLeft) {
			ImGui::PopStyleVar();
		}

		const bool  hovered = ImGui::IsItemHovered();
		const ImU32 color = LinkColor(hovered);
		const ImU32 emphasis = ImGui::GetColorU32(EmphasisColor(hovered));
		auto*       draw = ImGui::GetWindowDrawList();
		DrawPlusSquare(draw, topLeft, side, color);
		float x = topLeft.x + side + style.ItemInnerSpacing.x;
		draw->AddText(ImVec2(x, topLeft.y), color, a_label);
		x += text.x;
		if (a_icon != HeadingIcon::kNone) {
			const float gap = kLinkIconGap * g_scale;
			DrawIconCentredOn(draw, a_icon, x + gap, topLeft.y + CapsMiddle(), side, emphasis, (std::max)(1.0f, g_scale));  // 1px lines at 1080p
			x += side + gap * 2.0f;
		}
		if (a_afterIcon) {
			draw->AddText(ImVec2(x, topLeft.y), emphasis, a_afterIcon);
		}
		ImGui::PopFont();
		return clicked;
	}

	bool LabelHelpMark()
	{
		PushLabelFont();
		ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
		PushLabelSpacing();  // the line's gap below stays LabelText's
		ImGui::TextDisabled("%s", kHelpMark);
		const bool hovered = ImGui::IsItemHovered();
		ImGui::PopStyleVar();
		ImGui::PopFont();
		return hovered;
	}

	bool LabelWarningMark()
	{
		PushLabelFont();
		ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
		PushLabelSpacing();  // the line's gap below stays LabelText's
		// As FieldLineText draws a label's icon: its square centred on the capitals, which sit
		// high on the line, in the label's grey through the style alpha.
		const float  side = kHeadingIconSide * g_scale;
		const ImVec2 topLeft = ImGui::GetCursorScreenPos();
		ImGui::Dummy(ImVec2(side, ImGui::GetTextLineHeight()));
		const bool      hovered = ImGui::IsItemHovered();
		const IconFrame frame{ ImVec2(topLeft.x, topLeft.y + CapsMiddle() - side * 0.5f), side };
		const ImU32     grey = ImGui::GetColorU32(ImGui::ColorConvertU32ToFloat4(LabelGrey()));
		DrawWarningIcon(ImGui::GetWindowDrawList(), frame, grey, (std::max)(1.0f, g_scale));
		ImGui::PopStyleVar();
		ImGui::PopFont();
		return hovered;
	}

	// LabelLink's place and lighting with no plus mark, the help mark inside the click area:
	// on a label's line (`a_labelLine`) at its top, keeping its gap below; on a control's
	// line centred on the line's height, keeping the control's gap. At the line's right end, or
	// with `a_left` at its left end, where ImGui starts a line's first item, whatever the line
	// holds already. With `a_hovered` null, no help mark. `a_icon` comes before the label,
	// inside the click area: a square of the font's size with 1px lines at 1080p, in the
	// label's colour, its drawing centred on the capitals.
	bool LineEndHelpLink(const char* a_label, bool* a_hovered, bool a_labelLine, bool a_left = false, HeadingIcon a_icon = HeadingIcon::kNone)
	{
		constexpr float kIconGap = 4.0f;  // pixels at 1080p, between the icon and the label

		PushSmallFont();
		const ImVec2 text = ImGui::CalcTextSize(a_label);
		const bool   help = a_hovered != nullptr;
		const float  side = ImGui::GetFontSize();
		const float  iconRoom = a_icon != HeadingIcon::kNone ? side + kIconGap * g_scale : 0.0f;
		const float  markX = iconRoom + text.x + ImGui::CalcTextSize(" ").x;
		const float  width = help ? markX + ImGui::CalcTextSize(kHelpMark).x : iconRoom + text.x;

		ImGui::SameLine();
		if (a_left) {
			const auto* window = ImGui::GetCurrentWindow();
			ImGui::SetCursorScreenPos(ImVec2(std::floor(window->Pos.x + window->DC.Indent.x + window->DC.ColumnsOffset.x), window->DC.CursorPos.y));
		} else {
			ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (std::max)(0.0f, ImGui::GetContentRegionAvail().x - width));
		}
		if (!a_labelLine) {
			// After SameLine the current line's size is the size of what is on it so far.
			const float lineHeight = ImGui::GetCurrentWindow()->DC.CurrLineSize.y;
			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (std::max)(0.0f, (lineHeight - text.y) * 0.5f));
		}
		const ImVec2 topLeft = ImGui::GetCursorScreenPos();
		if (a_labelLine) {
			PushLabelSpacing();  // the line's gap below stays LabelText's
		}
		bool       hovered = false;
		const bool clicked = LinkButton(a_label, ImVec2(width, text.y), &hovered, iconRoom);
		if (a_labelLine) {
			ImGui::PopStyleVar();
		}
		if (help) {
			*a_hovered = hovered;
		}
		DrawIconCentredOn(ImGui::GetWindowDrawList(), a_icon, topLeft.x, topLeft.y + CapsMiddle(), side, LinkColor(hovered), (std::max)(1.0f, g_scale));
		if (help) {
			ImGui::GetWindowDrawList()->AddText(ImVec2(topLeft.x + markX, topLeft.y), ImGui::GetColorU32(ImGuiCol_TextDisabled), kHelpMark);
		}
		ImGui::PopFont();
		return clicked;
	}

	bool LabelHelpLink(const char* a_label, bool* a_hovered)
	{
		return LineEndHelpLink(a_label, a_hovered, true);
	}

	bool LineHelpLink(const char* a_label, bool* a_hovered)
	{
		return LineEndHelpLink(a_label, a_hovered, false);
	}

	bool LineLink(const char* a_label)
	{
		return LineEndHelpLink(a_label, nullptr, false);
	}

	bool LeftLineLink(const char* a_label)
	{
		return LineEndHelpLink(a_label, nullptr, false, true);
	}

	bool LeftLineLink(HeadingIcon a_icon, const char* a_label)
	{
		return LineEndHelpLink(a_label, nullptr, false, true, a_icon);
	}

	// Placed from the label's own top, never the line's height: what was laid out before the
	// label may have left the line taller than it (a combo's preview does), and the two fonts
	// differ in Nordic. Whole pixels, as text is drawn from one, so the two never part by a
	// pixel from line to line. The click area reaches down as far as a link at the label's top
	// would, so the line is as tall as with LineLink.
	bool LabelLineLink(const char* a_label)
	{
		PushLabelFont();
		const float labelCaps = CapsMiddle();
		ImGui::PopFont();
		PushSmallFont();
		const ImVec2 text = ImGui::CalcTextSize(a_label);
		const float  rise = (std::max)(0.0f, std::round(CapsMiddle() - labelCaps));  // the link's top above the label's

		ImGui::SameLine();
		ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (std::max)(0.0f, ImGui::GetContentRegionAvail().x - text.x));
		const ImVec2 lineTop = ImGui::GetCursorScreenPos();
		ImGui::SetCursorScreenPos(ImVec2(lineTop.x, std::floor(lineTop.y) - rise));
		const bool clicked = LinkButton(a_label, ImVec2(text.x, text.y + rise));
		ImGui::PopFont();
		return clicked;
	}

	float LineHelpLinkWidth(const char* a_label)
	{
		PushSmallFont();
		const float width = ImGui::CalcTextSize(a_label).x + ImGui::CalcTextSize(" ").x + ImGui::CalcTextSize(kHelpMark).x;
		ImGui::PopFont();
		return width;
	}

	bool Button(const char* a_label)
	{
		switch (g_skin) {
		case Skin::kNordic:
			return PointedButton(a_label);
		case Skin::kVanilla:
			return VanillaButton(a_label, false);
		default:
			return ImGui::Button(a_label);
		}
	}

	// Modern: ImGui's button with nothing in its label, sized for the text, which
	// DrawButtonText draws in two colours.
	bool HelpButton(const char* a_label, bool* a_hovered)
	{
		bool pressed = false;
		if (g_skin == Skin::kNordic) {
			pressed = PointedButton(a_label, true);
		} else if (g_skin == Skin::kVanilla) {
			pressed = VanillaButton(a_label, true);
		} else {
			const auto& style = ImGui::GetStyle();
			ImGui::PushID(a_label);
			pressed = ImGui::Button("##help", ImVec2(ButtonTextWidth(a_label, true) + style.FramePadding.x * 2.0f, ImGui::GetFrameHeight()));
			ImGui::PopID();
			DrawButtonText(ImGui::GetWindowDrawList(), ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), a_label, true);
		}
		*a_hovered = ImGui::IsItemHovered();
		return pressed;
	}

	float ButtonWidth(const char* a_label)
	{
		if (g_skin == Skin::kNordic) {
			return PointedButtonWidth(a_label);
		}
		if (g_skin == Skin::kVanilla) {
			return VanillaButtonWidth(a_label, false);
		}
		return ImGui::CalcTextSize(a_label).x + ImGui::GetStyle().FramePadding.x * 2.0f;
	}

	// Modern: as HelpButton, ImGui's button sized for what DrawButtonText draws.
	bool Button(HeadingIcon a_icon, const char* a_label)
	{
		if (a_icon == HeadingIcon::kNone) {
			return Button(a_label);
		}
		if (g_skin == Skin::kNordic) {
			return PointedButton(a_label, false, a_icon);
		}
		if (g_skin == Skin::kVanilla) {
			return VanillaButton(a_label, false, a_icon);
		}
		ImGui::PushID(a_label);
		const bool pressed = ImGui::Button("##icon", ImVec2(ButtonWidth(a_icon, a_label), ImGui::GetFrameHeight()));
		ImGui::PopID();
		DrawButtonText(ImGui::GetWindowDrawList(), ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), a_label, false, a_icon);
		return pressed;
	}

	float ButtonWidth(HeadingIcon a_icon, const char* a_label)
	{
		if (g_skin == Skin::kNordic) {
			return PointedButtonWidth(a_label, false, a_icon);
		}
		if (g_skin == Skin::kVanilla) {
			return VanillaButtonWidth(a_label, false, a_icon);
		}
		return ButtonTextWidth(a_label, false, a_icon) + ImGui::GetStyle().FramePadding.x * 2.0f;
	}

	// Modern: as Button(icon, label), ImGui's button sized for what DrawButtonText draws.
	bool Button(const char* a_label, const RowIcon& a_icon)
	{
		if (g_skin == Skin::kNordic) {
			return PointedButton(a_label, false, HeadingIcon::kNone, &a_icon);
		}
		if (g_skin == Skin::kVanilla) {
			return VanillaButton(a_label, false, HeadingIcon::kNone, &a_icon);
		}
		ImGui::PushID(a_label);
		const bool pressed = ImGui::Button("##outfitIcon", ImVec2(ButtonWidth(a_label, a_icon), ImGui::GetFrameHeight()));
		ImGui::PopID();
		DrawButtonText(ImGui::GetWindowDrawList(), ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), a_label, false, HeadingIcon::kNone, &a_icon);
		return pressed;
	}

	float ButtonWidth(const char* a_label, const RowIcon& a_icon)
	{
		if (g_skin == Skin::kNordic) {
			return PointedButtonWidth(a_label, false, HeadingIcon::kNone, &a_icon);
		}
		if (g_skin == Skin::kVanilla) {
			return VanillaButtonWidth(a_label, false, HeadingIcon::kNone, &a_icon);
		}
		return ButtonTextWidth(a_label, false, HeadingIcon::kNone, &a_icon) + ImGui::GetStyle().FramePadding.x * 2.0f;
	}

	float ButtonHeight()
	{
		if (g_skin != Skin::kVanilla) {
			return ImGui::GetFrameHeight();
		}
		PushVanillaButtonFont();
		const float height = ImGui::GetFrameHeight();
		ImGui::PopFont();
		return height;
	}

	float ColumnsWidth()
	{
		return (std::max)(0.0f, ImGui::GetContentRegionAvail().x - TickTextShift() - ImGui::GetStyle().FramePadding.x);
	}

	float ColumnGap()
	{
		constexpr float kColumnGap = 16.0f;  // pixels at 1080p
		return kColumnGap * g_scale;
	}

	int HeaderRow(std::span<const char* const> a_labels, std::span<const float> a_columnX, int a_sorted, bool a_descending, const char* a_unnamedTip)
	{
		constexpr float kArrowWidth = 8.0f;     // the sort arrow's width (pixels at 1080p), the same in every skin
		constexpr float kUnsortedAlpha = 0.5f;  // of an unnamed column's arrow pair while another column sorts
		constexpr float kPairGap = 2.0f;        // pixels at 1080p, between that pair's bases

		SectionGap();
		const float iconSide = OutfitIconSide();  // in the body font, as an outfit row's icon
		PushLabelSpacing();                       // the gap below is LabelText's
		PushLabelFont();
		const auto&  style = ImGui::GetStyle();
		const ImVec2 origin = ImGui::GetCursorScreenPos();
		const float  textX = origin.x + TickTextShift();
		const float  arrow = kArrowWidth * g_scale;
		const float  lineHeight = ImGui::GetTextLineHeight();
		auto*        draw = ImGui::GetWindowDrawList();
		int          clicked = -1;
		for (std::size_t i = 0; i < a_labels.size(); ++i) {
			const bool   sorted = static_cast<int>(i) == a_sorted;
			const bool   unnamed = std::string_view(a_labels[i]).starts_with("##");
			const Caps   label(unnamed ? "" : a_labels[i]);  // shown; the ImGui ID stays a_labels[i]
			const ImVec2 text = unnamed ? ImVec2(0.0f, lineHeight) : ImGui::CalcTextSize(label.c_str());
			// An unnamed column's click area is centred on its x and on the labels' line, an outfit
			// row icon's height, reaching on either side to where the next column starts (an icon's
			// square when it is the last); a label's starts there.
			const float  reach = i + 1 < a_labels.size() ? a_columnX[i + 1] - a_columnX[i] : iconSide * 0.5f;
			const ImVec2 area = unnamed ? ImVec2(reach * 2.0f, iconSide) : ImVec2(text.x + (sorted ? style.ItemInnerSpacing.x + arrow : 0.0f), text.y);
			if (i > 0) {
				ImGui::SameLine();
			}
			ImGui::SetCursorScreenPos(unnamed ? ImVec2(textX + a_columnX[i] - area.x * 0.5f, origin.y + (lineHeight - area.y) * 0.5f) : ImVec2(textX + a_columnX[i], origin.y));
			if (ImGui::InvisibleButton(a_labels[i], ImVec2((std::max)(1.0f, area.x), (std::max)(1.0f, area.y)), ImGuiButtonFlags_EnableNav)) {
				clicked = static_cast<int>(i);
			}
			const bool   hovered = ImGui::IsItemHovered();
			const ImU32  color = LinkColor(hovered);
			const ImVec2 pos = ImGui::GetItemRectMin();
			if (unnamed && hovered && a_unnamedTip) {
				Theme::Tooltip(a_unnamedTip);
			}
			if (!unnamed) {
				draw->AddText(pos, color, label.c_str());
			}
			const float left = unnamed ? pos.x + (area.x - arrow) * 0.5f : pos.x + text.x + style.ItemInnerSpacing.x;
			const float midY = origin.y + lineHeight * 0.5f;
			const float half = arrow * 0.5f;
			if (sorted) {
				const float  tip = a_descending ? half * 0.6f : -half * 0.6f;  // the point's offset from midY
				const ImVec2 baseL(left, midY - tip), baseR(left + arrow, midY - tip), point(left + half, midY + tip);
				// ImGui fills clockwise shapes only: a counter-clockwise one gets its anti-aliasing fringe
				// inward and looks a pixel smaller, so the up arrow lists its base the other way round.
				if (a_descending) {
					draw->AddTriangleFilled(baseL, baseR, point, color);
				} else {
					draw->AddTriangleFilled(baseR, baseL, point, color);
				}
			} else if (unnamed) {
				// The up arrow over the down one, each as the sorted one, kPairGap between their
				// bases, faded until hovered. Listed clockwise, as the sorted arrow's.
				const ImU32 pair = hovered ? color : ImGui::GetColorU32(LabelGrey(), kUnsortedAlpha);
				const float tall = half * 1.2f;  // each arrow's height, as the sorted one's
				const float upBase = midY - kPairGap * 0.5f * g_scale;
				const float downBase = midY + kPairGap * 0.5f * g_scale;
				draw->AddTriangleFilled(ImVec2(left + arrow, upBase), ImVec2(left, upBase), ImVec2(left + half, upBase - tall), pair);
				draw->AddTriangleFilled(ImVec2(left, downBase), ImVec2(left + arrow, downBase), ImVec2(left + half, downBase + tall), pair);
			}
		}
		// Below the labels' line, as before an unnamed column's taller click area: the list does not move.
		ImGui::SetCursorScreenPos(ImVec2(origin.x, origin.y + lineHeight + style.ItemSpacing.y));
		ImGui::PopFont();
		ImGui::PopStyleVar();
		return clicked;
	}

	std::array<float, 2> OutfitColumns(Grip a_grip)
	{
		const float iconLeft = RowTextInset(a_grip) - TickTextShift();  // from where HeaderRow's columns start
		return { iconLeft + OutfitIconSide() * 0.5f, iconLeft + OutfitIconRoom() };
	}

	bool TickRow(std::span<const char* const> a_cells, std::span<const float> a_columnX, bool* a_ticked, const RowIcon& a_icon, std::span<const RowMark> a_marks)
	{
		return g_skin == Skin::kModern ? ModernRow(a_cells, a_columnX, a_ticked, a_icon, a_marks) : InventoryRow(a_cells, a_columnX, a_ticked, a_icon, a_marks);
	}

	bool TickRow(std::span<const char* const> a_cells, std::span<const float> a_columnX, bool* a_ticked, const RowIcon& a_icon, const RowMark& a_mark)
	{
		const auto marks = a_mark.icon == HeadingIcon::kNone ? std::span<const RowMark>() : std::span(&a_mark, 1);
		return TickRow(a_cells, a_columnX, a_ticked, a_icon, marks);
	}

	bool RowMarkHovered(std::size_t a_mark)
	{
		return g_hoveredRowMark >= 0 && static_cast<std::size_t>(g_hoveredRowMark) == a_mark;
	}

	const char* RowClippedText(bool a_afterDelay)
	{
		return !a_afterDelay || g_rowClippedDue ? g_rowClipped : nullptr;
	}

	const char* RowClippedName()
	{
		return g_rowClippedName;
	}

	float RowIconRoom()
	{
		return g_rowIcons.empty() ? 0.0f : RowIconSide() + kRowIconGap * g_scale;
	}

	bool TextTab(const char* a_label, bool a_selected)
	{
		constexpr float kUnselectedAlpha = 0.5f;  // "half transparent" (docs/ui-redesign.md §4)

		const ImVec2 text = ImGui::CalcTextSize(a_label);
		const ImVec2 topLeft = ImGui::GetCursorScreenPos();
		const bool   clicked = ImGui::InvisibleButton(a_label, ImVec2((std::max)(1.0f, text.x), (std::max)(1.0f, text.y)), ImGuiButtonFlags_EnableNav);
		const float  alpha = a_selected || ImGui::IsItemHovered() ? 1.0f : kUnselectedAlpha;
		ImGui::GetWindowDrawList()->AddText(topLeft, ImGui::GetColorU32(ImGuiCol_Text, alpha), a_label);
		return clicked;
	}

	bool Tab(TabIcon a_icon, const char* a_name, bool a_selected)
	{
		constexpr float kIconInset = 0.12f;      // of the side, between the fill's edge and the icon
		constexpr float kLineWidth = 1.5f;       // pixels at 1080p
		constexpr float kSquareRounding = 2.0f;  // pixels at 1080p, the fill's corners in Vanilla and Nordic, whose frames are square

		const float  side = kTabSide * g_scale;
		const ImVec2 topLeft = ImGui::GetCursorScreenPos();
		const bool   clicked = ImGui::InvisibleButton(a_name, ImVec2(side, side), ImGuiButtonFlags_EnableNav);
		const bool   hovered = ImGui::IsItemHovered();
		auto*        draw = ImGui::GetWindowDrawList();
		ImU32        color = LinkColor(hovered);
		if (a_selected) {
			const float rounding = g_skin == Skin::kModern ? ImGui::GetStyle().FrameRounding : kSquareRounding * g_scale;
			draw->AddRectFilled(topLeft, ImVec2(topLeft.x + side, topLeft.y + side), ImGui::GetColorU32(ImGuiCol_Header), rounding);
			color = ImGui::GetColorU32(ImGuiCol_Text);
		}
		const float left = topLeft.x + side * kIconInset;
		const float iconSide = side * (1.0f - kIconInset * 2.0f);
		const float thick = (std::max)(1.0f, kLineWidth * g_scale);
		// The drawing's own middle (HeadingIconCentre) on the fill's, which its frame's is not.
		const auto drawCentred = [&](HeadingIcon a_drawing) {
			DrawIconCentredOn(draw, a_drawing, left, topLeft.y + side * 0.5f, iconSide, color, thick);
		};
		switch (a_icon) {
		case TabIcon::kDress:
			drawCentred(HeadingIcon::kBareForm);
			break;
		case TabIcon::kWardrobe:
			drawCentred(HeadingIcon::kWardrobe);
			break;
		case TabIcon::kSituations:
			drawCentred(HeadingIcon::kStar);
			break;
		case TabIcon::kGroups:
			drawCentred(HeadingIcon::kPeople);
			break;
		case TabIcon::kChests:
			drawCentred(HeadingIcon::kChest);
			break;
		case TabIcon::kAppearance:
			DrawPaletteIcon(draw, IconFrame{ ImVec2(left, topLeft.y + side * kIconInset), iconSide }, color, thick);
			break;
		}
		if (hovered) {
			Theme::Tooltip(a_name);
		}
		return clicked;
	}

	float TabColumnWidth()
	{
		return (kTabSide + kTabRuleGap) * g_scale + TabRuleWidth() + ImGui::GetStyle().WindowPadding.x;
	}

	// The tab's centre goes halfway between the window's left edge (the window's padding left
	// of the content) and the rule's middle (TabRule).
	float TabOffsetX()
	{
		const float ruleMiddle = (kTabSide + kTabRuleGap) * g_scale + TabRuleWidth() * 0.5f;
		const float band = g_skin == Skin::kVanilla ? VanillaBandWidth() : 0.0f;  // Vanilla: from the frame's band instead
		return (ruleMiddle - ImGui::GetStyle().WindowPadding.x + band) * 0.5f - kTabSide * g_scale * 0.5f;
	}

	float TabTopGap()
	{
		constexpr float kNordicTopGap = 8.0f;    // pixels at 1080p, below the corner knot
		constexpr float kVanillaTopGap = 12.0f;  // pixels at 1080p, below the item card knot

		switch (g_skin) {
		case Skin::kNordic:
			return kNordicTopGap * g_scale;
		case Skin::kVanilla:
			return kVanillaTopGap * g_scale;
		default:
			return 0.0f;
		}
	}

	// The rope is tiled from the top, its last repeat cut short at the bottom. The clip rect
	// is the rule's own, so it reaches the window's edges across its padding.
	void TabRule(float a_left, float a_top, float a_bottom)
	{
		if (g_skin == Skin::kVanilla) {
			constexpr float kBandGap = 2.0f;  // pixels at 1080p, between the rule's ends and the frame's band

			const float inset = VanillaBandWidth() + (std::max)(1.0f, std::round(kBandGap * g_scale));
			a_top += inset;
			a_bottom -= inset;
		}
		const float  x = a_left + (kTabSide + kTabRuleGap) * g_scale;
		const float  width = TabRuleWidth();
		const ImVec2 topLeft(x, a_top);
		const ImVec2 bottomRight(x + width, a_bottom);
		auto*        draw = ImGui::GetWindowDrawList();
		draw->PushClipRect(topLeft, bottomRight, false);
		if (g_skin == Skin::kNordic && g_tabRope.view) {
			const float tile = g_tabRope.size.y * g_scale;
			const ImU32 tint = ImGui::GetColorU32(OrnamentColor());
			for (float y = a_top; y < a_bottom; y += tile) {
				const float end = (std::min)(y + tile, a_bottom);
				draw->AddImage(g_tabRope.Id(), ImVec2(x, y), ImVec2(x + width, end), ImVec2(0.0f, 0.0f), ImVec2(1.0f, (end - y) / tile), tint);
			}
		} else {
			draw->AddRectFilled(topLeft, bottomRight, ImGui::GetColorU32(ImGuiCol_Border));
		}
		draw->PopClipRect();
	}

	void ColumnRule(float a_x, float a_top, float a_bottom)
	{
		constexpr float kInset = 4.0f;  // pixels at 1080p, off each end
		constexpr float kAlpha = 0.5f;  // of the rule colour's own

		if (g_skin == Skin::kModern) {
			return;
		}
		const float inset = kInset * g_scale;
		const float x = std::floor(a_x);
		if (a_bottom - a_top <= 2.0f * inset) {
			return;
		}
		ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(x, a_top + inset), ImVec2(x + 1.0f, a_bottom - inset), ImGui::GetColorU32(ImGuiCol_Border, kAlpha));
	}

	bool Checkbox(const char* a_label, bool* a_value)
	{
		bool pressed = false;
		if (HasGameCheckbox()) {
			pressed = GameCheckbox(a_label, *a_value, false);
		} else if (g_skin == Skin::kModern) {
			pressed = ModernCheckbox(a_label, *a_value);
		} else {
			return ImGui::Checkbox(a_label, a_value);
		}
		if (pressed) {
			*a_value = !*a_value;
		}
		return pressed;
	}

	bool RadioButton(const char* a_label, bool a_active)
	{
		if (HasGameCheckbox()) {
			return GameCheckbox(a_label, a_active, true);
		}
		if (g_skin != Skin::kModern) {
			return ImGui::RadioButton(a_label, a_active);
		}
		// Modern: ImGui's, its circle as wide as Modern's checkbox (the circle is the frame
		// height, so no vertical frame padding).
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, 0.0f));
		const bool pressed = ImGui::RadioButton(a_label, a_active);
		ImGui::PopStyleVar();
		return pressed;
	}

	float FieldHeight(const FieldStyle& a_style)
	{
		return ImGui::GetFontSize() + FieldPadY(SkinnedStyle(a_style).shape) * 2.0f;
	}

	// A boxed field that Vanilla and Nordic underline gets the pen (DrawFieldPen) in room taken
	// from its width; its rule runs under both.
	bool InputText(const char* a_id, char* a_buffer, std::size_t a_size, int a_flags, const char* a_hint, const FieldStyle& a_style)
	{
		const auto style = SkinnedStyle(a_style);
		const bool pen = style.shape != a_style.shape;
		if (pen) {
			ImGui::SetNextItemWidth((std::max)(1.0f, ImGui::CalcItemWidth() - PenRoom()));
		}
		const auto pushed = PushFieldStyle(style);
		const bool result = a_hint ? ImGui::InputTextWithHint(a_id, a_hint, a_buffer, a_size, a_flags) :
		                             ImGui::InputText(a_id, a_buffer, a_size, a_flags);
		PopFieldStyle(pushed);
		const ImVec2 min = ImGui::GetItemRectMin();
		ImVec2       max = ImGui::GetItemRectMax();
		DrawFieldIcon(style, min, max);
		if (pen) {
			max.x = DrawFieldPen(a_id, min, max);
		}
		DrawFieldRule(style, min, max);
		return result;
	}

	unsigned ErrorColor()
	{
		return ErrorRed();
	}

	unsigned PositiveColor()
	{
		return PaletteColor(g_palette.positive);
	}

	bool BeginCombo(const char* a_id, int a_flags, const FieldStyle& a_style)
	{
		// The popup takes the window padding and border colour in force as BeginCombo opens it.
		const ImVec2 padding = g_skin == Skin::kModern ? kModernDropdownPadding : kSquareDropdownPadding;
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(padding.x * g_scale, padding.y * g_scale));
		const auto pushed = PushFieldStyle(SkinnedStyle(a_style));
		// ImGui requires an empty preview with CustomPreview; EndCombo draws it.
		g_comboFadeId = ImGui::GetID(a_id);
		const int  flags = a_flags | ImGuiComboFlags_CustomPreview | (HasCustomDropdownArrow() ? ImGuiComboFlags_NoArrowButton : 0);
		const int  colors = PushScrollbarColors(g_comboFadeId);
		const bool open = ImGui::BeginCombo(a_id, "", flags);
		ImGui::PopStyleColor(colors);
		PopFieldStyle(pushed);
		ImGui::PopStyleVar();
		return open;
	}

	void EndCombo(bool a_open, const char* a_preview, const FieldStyle& a_style)
	{
		if (a_open) {
			DrawSkinScrollbar(UpdateScrollbarFade(g_comboFadeId));
			ImGui::EndCombo();
		}
		DrawComboPreview(a_preview, SkinnedStyle(a_style), a_open);
	}

	float ComboWidth(const char* a_preview, const FieldStyle& a_style)
	{
		const auto& style = ImGui::GetStyle();
		const auto  field = SkinnedStyle(a_style);
		const float text = FieldTextInset(field) + ImGui::CalcTextSize(a_preview).x;
		if (!HasCustomDropdownArrow()) {
			return text + FieldHeight(field);  // ImGui's square arrow button
		}
		const float right = HasSidePadding(field) ? style.FramePadding.x : 0.0f;
		return text + style.ItemInnerSpacing.x + DropdownArrowSize().x + right;
	}

	// The popup takes the field's width as its least (ImGui::BeginCombo), so a row wider than
	// that, as Nordic's with its select arrow, needs the field widened. ImGui pads the popup's
	// sides by the field's text inset, aligning the rows with the field's text
	// (ImGui::BeginComboPopup), which a field with an icon makes wider than the skin's padding.
	float DropdownWidth(const char* a_label, const FieldStyle& a_style)
	{
		const float skinPadding = (g_skin == Skin::kModern ? kModernDropdownPadding : kSquareDropdownPadding).x * g_scale;
		const float padding = (std::max)(skinPadding, FieldTextInset(SkinnedStyle(a_style)));
		return (std::max)(ComboWidth(a_label, a_style), DropdownRowWidth(a_label, false) + padding * 2.0f);
	}

	bool ClearButton(const char* a_id, float a_side)
	{
		const ImVec2 topLeft = ImGui::GetCursorScreenPos();
		const bool   clicked = ImGui::InvisibleButton(a_id, ImVec2(a_side, a_side), ImGuiButtonFlags_EnableNav);
		const ImU32  color = ImGui::GetColorU32(ImGui::IsItemHovered() ? ImGuiCol_Text : ImGuiCol_TextDisabled);
		DrawCross(ImGui::GetWindowDrawList(), ImVec2(topLeft.x + a_side * 0.5f, topLeft.y + a_side * 0.5f), color);
		return clicked;
	}

	void PushSmallFont()
	{
		ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * kSmallFontRatio);
	}

	void PopSmallFont()
	{
		ImGui::PopFont();
	}

	// The body font at its size. Contract: the size is the skin's, never style.FontSizeBase:
	// ImGui writes each pushed font's size back into it, so under PushLabelFont it is the label's.
	void PushTooltipFont()
	{
		ImGui::PushFont(ImGui::GetIO().FontDefault, FontFilesOf(g_skin).body.size);
	}

	// The font stack is ImGui's, not the window's: pushed before the tooltip begins, the body
	// font draws all of it. SetTooltip, as before: it replaces a tooltip asked for earlier in
	// the frame.
	void Tooltip(const char* a_text)
	{
		PushTooltipFont();
		PushPopupPadding();
		ImGui::SetTooltip("%s", a_text);
		PopPopupPadding();
		ImGui::PopFont();
	}

	void ShowIconTooltip()
	{
		if (g_iconTooltip && g_iconTooltipFrame == ImGui::GetFrameCount()) {
			Tooltip(g_iconTooltip);
		}
		g_iconTooltip = nullptr;
	}

	void BeginTooltip()
	{
		PushTooltipFont();
		PushPopupPadding();
		ImGui::BeginTooltip();
		PopPopupPadding();
	}

	void EndTooltip()
	{
		ImGui::EndTooltip();
		ImGui::PopFont();
	}

	// Always one push, the style's own padding outside Vanilla, so every push has its pop.
	// Scaled as ImGuiStyle::ScaleAllSizes scales the style's (truncated).
	void PushPopupPadding()
	{
		const ImVec2 padding = g_skin == Skin::kVanilla ? ImVec2(std::trunc(kSquareWindowPadding.x * g_scale), std::trunc(kSquareWindowPadding.y * g_scale)) : ImGui::GetStyle().WindowPadding;
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, padding);
	}

	void PopPopupPadding()
	{
		ImGui::PopStyleVar();
	}

	// Always one push, the style's own border in Modern, so every push has its pop. A modal
	// takes the style's window padding, the main window's, without a push.
	void PushModalStyle()
	{
		ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, g_skin == Skin::kModern ? ImGui::GetStyle().PopupBorderSize : 0.0f);
	}

	void PopModalStyle()
	{
		ImGui::PopStyleVar();
	}

	bool BeginScrollArea(const char* a_id, float a_maxHeight)
	{
		// The bar's room is always kept, past the content in the window's right padding, so the
		// content is as wide as the window's whether or not the bar shows.
		const float width = ImGui::GetContentRegionAvail().x + ImGui::GetStyle().ScrollbarSize;
		g_areaFadeId = ImGui::GetID(a_id);
		ImGui::SetNextWindowSizeConstraints(ImVec2(0.0f, 0.0f), ImVec2(FLT_MAX, a_maxHeight));
		const int  colors = PushScrollbarColors(g_areaFadeId);
		const bool visible = ImGui::BeginChild(a_id, ImVec2(width, 0.0f), ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_NavFlattened,
			ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_AlwaysVerticalScrollbar);
		ImGui::PopStyleColor(colors);
		return visible;
	}

	void EndScrollArea()
	{
		DrawSkinScrollbar(UpdateScrollbarFade(g_areaFadeId));
		ImGui::EndChild();
	}

	float ListPaddingY()
	{
		// The piece list's row gap, whatever item spacing a list's rows push.
		return ListRowGap(g_itemSpacingY);
	}

	float ListRowGap(float a_fallback)
	{
		return g_skin == Skin::kModern ? kModernListRowGap * g_scale : a_fallback;
	}

	bool BeginList(const char* a_id, float a_height, bool a_withinContent)
	{
		// Vanilla and Nordic: past the content across the window's padding to its
		// edges, Vanilla's right one only to its frame's band (DrawVanillaFrame), which a
		// scrollbar drawn after it would cover; in a table, only on the table's outer sides,
		// so the gap between columns stays clear. Modern, and any skin with `a_withinContent`:
		// within the content, as its fields are.
		const bool  within = g_skin == Skin::kModern || a_withinContent;
		const float padding = within ? 0.0f : ImGui::GetStyle().WindowPadding.x;
		const float band = g_skin == Skin::kVanilla && !within ? VanillaBandWidth() : 0.0f;
		float       left = padding;
		float       right = padding - band;
		if (ImGui::GetCurrentTable()) {
			const int column = ImGui::TableGetColumnIndex();
			left = column == 0 ? padding : 0.0f;
			right = column == ImGui::TableGetColumnCount() - 1 ? padding - band : 0.0f;
		}
		ImGui::SetCursorPosX(ImGui::GetCursorPosX() - left);
		const float width = ImGui::GetContentRegionAvail().x + right;
		g_listReach = ImVec2(left, right);

		// A child without a border drops its padding unless told to keep it.
		// Square corners: the rules and the first and last rows' fills are square.
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, ListPaddingY()));
		ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
		g_listFadeId = ImGui::GetID(a_id);
		const int  colors = PushScrollbarColors(g_listFadeId);
		const bool visible = ImGui::BeginChild(a_id, ImVec2(width, a_height), ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_NavFlattened);
		ImGui::PopStyleColor(colors);
		ImGui::PopStyleVar(2);
		if (visible && left > 0.0f) {
			ImGui::Indent(left);  // the rows' text lines up with the content around the list (0 would mean the default indent)
		}
		return visible;
	}

	void EndList()
	{
		DrawSkinScrollbar(UpdateScrollbarFade(g_listFadeId));
		ImGui::EndChild();
		// The rules span the content only, as the rows' fills do (LayOutListRow).
		const ImVec2 min = ImGui::GetItemRectMin();
		const ImVec2 max = ImGui::GetItemRectMax();
		const float  left = min.x + g_listReach.x;
		const float  right = max.x - g_listReach.y;
		auto*        draw = ImGui::GetWindowDrawList();
		const ImU32  color = ImGui::GetColorU32(ImGuiCol_Border);
		draw->AddLine(ImVec2(left, min.y + 0.5f), ImVec2(right, min.y + 0.5f), color);
		draw->AddLine(ImVec2(left, max.y - 0.5f), ImVec2(right, max.y - 0.5f), color);
	}

	float SelectRowHeight()
	{
		return ImGui::GetTextLineHeight() + kSelectRowPadY * 2.0f * g_scale;
	}

	bool SelectRow(const char* a_label, bool a_selected, const RowIcon* a_icon)
	{
		const float   height = SelectRowHeight();
		const ListRow row = LayOutListRow(a_label, height);
		float         textX = row.min.x + row.inset + RowTextShift();
		auto*         draw = ImGui::GetWindowDrawList();
		DrawRowFills(draw, row.fillMin, row.fillMax, a_selected, row.hovered, 0.0f);
		if (a_selected) {
			DrawSelectMark(draw, row, textX);
		}
		if (a_icon) {
			DrawRowIcon(draw, textX, row.min.y + height * 0.5f, *a_icon);
			textX += RowIconRoom();
		}
		draw->AddText(ImVec2(textX, row.min.y + kSelectRowPadY * g_scale), ImGui::GetColorU32(ImGuiCol_Text), a_label);
		// The text ends where the list's clip rect cuts it, with no ellipsis.
		const bool cut = textX + ImGui::CalcTextSize(a_label).x > draw->GetClipRectMax().x;
		NoteRowClipped(cut ? a_label : nullptr, cut ? a_label : nullptr, LastItemTipHover());
		return row.pressed;
	}

	void TextRow(const char* a_label, const RowIcon* a_icon)
	{
		const ImVec2 cursor = ImGui::GetCursorScreenPos();
		const float  height = SelectRowHeight();
		ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x, height));
		auto* draw = ImGui::GetWindowDrawList();
		float textX = cursor.x + RowTextShift();
		if (a_icon) {
			DrawRowIcon(draw, textX, cursor.y + height * 0.5f, *a_icon);
			textX += RowIconRoom();
		}
		draw->AddText(ImVec2(textX, cursor.y + kSelectRowPadY * g_scale), ImGui::GetColorU32(ImGuiCol_Text), a_label);
		// As SelectRow's: cut by the list's clip rect.
		const bool cut = textX + ImGui::CalcTextSize(a_label).x > draw->GetClipRectMax().x;
		NoteRowClipped(cut ? a_label : nullptr, cut ? a_label : nullptr, LastItemTipHover());
	}

	bool RemovableRow(const char* a_label, const RemovableRowLook& a_look, RemovableRowPart* a_hovered)
	{
		const float height = ImGui::GetFrameHeight();  // a tick row's, so its icon fits as on one
		// The row is no keyboard stop, and the × laid over its right end takes the mouse there.
		ImGui::SetNextItemAllowOverlap();
		const ListRow  row = LayOutListRow(a_label, height, ImGuiButtonFlags_None);
		const TipHover tip = LastItemTipHover();
		// Contract: the × is on the row's line and as tall as the row, so the next row starts
		// where it would without it.
		const ImVec2 crossMin(row.fillMax.x - height, row.min.y);
		ImGui::SameLine();
		ImGui::SetCursorScreenPos(crossMin);
		const bool removed = ImGui::InvisibleButton("##remove", ImVec2(height, height), ImGuiButtonFlags_EnableNav);
		const bool crossHovered = ImGui::IsItemHovered();
		const bool rowHovered = row.hovered && !crossHovered;

		auto* draw = ImGui::GetWindowDrawList();
		DrawRowFills(draw, row.fillMin, row.fillMax, false, rowHovered || crossHovered, 0.0f);
		if (a_look.greyed) {
			ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
		}
		float textX = row.min.x + row.inset + RowTextShift();
		if (a_look.icon) {
			DrawRowIcon(draw, textX, row.min.y + height * 0.5f, *a_look.icon);
			textX += RowIconRoom();
		}
		const ImVec2 textSize = ImGui::CalcTextSize(a_label);
		const float  textY = row.min.y + (height - textSize.y) * 0.5f;
		const bool   cut = textX + textSize.x > crossMin.x;
		NoteRowClipped(cut && !crossHovered ? a_label : nullptr, cut ? a_label : nullptr, tip);
		if (!cut) {
			draw->AddText(ImVec2(textX, textY), ImGui::GetColorU32(ImGuiCol_Text), a_label);
		} else if (crossMin.x > textX) {
			ImGui::RenderTextEllipsis(draw, ImVec2(textX, textY), ImVec2(crossMin.x, textY + textSize.y), crossMin.x, a_label, nullptr, &textSize);
		}
		if (a_look.greyed) {
			ImGui::PopStyleColor();
		}
		DrawCross(draw, ImVec2(crossMin.x + height * 0.5f, crossMin.y + height * 0.5f), ImGui::GetColorU32(crossHovered ? ImGuiCol_Text : ImGuiCol_TextDisabled));
		if (a_hovered) {
			*a_hovered = crossHovered ? RemovableRowPart::kRemove : rowHovered ? RemovableRowPart::kRow :
			                                                                     RemovableRowPart::kNone;
		}
		return removed;
	}

	void IconText(const char* a_text, const RowIcon& a_icon)
	{
		const float  side = OutfitIconSide();
		const float  room = g_rowIcons.empty() ? 0.0f : side + kRowIconGap * g_scale;
		const ImVec2 cursor = ImGui::GetCursorScreenPos();
		const ImVec2 text = ImGui::CalcTextSize(a_text);
		ImGui::Dummy(ImVec2(room + text.x, text.y));
		auto* draw = ImGui::GetWindowDrawList();
		DrawRowIcon(draw, cursor.x, cursor.y + text.y * 0.5f, a_icon, side);
		draw->AddText(ImVec2(cursor.x + room, cursor.y), ImGui::GetColorU32(ImGuiCol_Text), a_text);
	}

	// The rule after a ListHeading's text, kTextRuleGap past `a_textRight`, to kRuleEndPad short of
	// where the row's fills end (RowFillRight). `a_cursor` is the heading's cursor
	// before its Dummy, `a_width` the content width it took.
	void DrawListHeadingRule(ImDrawList* a_draw, ImVec2 a_cursor, float a_width, float a_textRight, float a_midY, bool a_plain = false)
	{
		const float fillRight = RowFillRight(ImGui::GetWindowPos().x, a_cursor.x + a_width);
		DrawTextRule(a_draw, a_textRight + kTextRuleGap * g_scale, fillRight - kRuleEndPad * g_scale, a_midY, a_plain);
	}

	// Laid out as TextRow lays out its text, the icon first, then the rule to the list's right end.
	void ListHeading(const char* a_text, HeadingIcon a_icon, bool a_plainRule)
	{
		PushLabelFont();
		const ImVec2 cursor = ImGui::GetCursorScreenPos();
		const float  width = ImGui::GetContentRegionAvail().x;
		ImGui::Dummy(ImVec2(width, SelectRowHeight()));
		const ImU32 grey = ImGui::GetColorU32(ImGuiCol_TextDisabled);
		auto*       draw = ImGui::GetWindowDrawList();
		ImVec2      text(cursor.x + ListHeadingShift(), cursor.y + kSelectRowPadY * g_scale);
		text.x += DrawHeadingIcon(draw, text, a_icon, grey);
		const Caps caps(a_text);
		draw->AddText(text, grey, caps.c_str());
		const ImVec2 size = ImGui::CalcTextSize(caps.c_str());
		DrawListHeadingRule(draw, cursor, width, text.x + size.x, text.y + size.y * 0.5f, a_plainRule);
		ImGui::PopFont();
	}

	// Click areas side by side, edge to edge of the list as LayOutListRow's: the name and its
	// count select, the chevron with its padding and the rule fold, the die with its padding,
	// Edit with its padding to the right end; with no chevron the name's area runs on to the
	// die's, with no die to Edit's. A die that is not a button does nothing when clicked. The
	// name's fills and mark are a selected SelectRow's.
	HeadingClick SituationHeading(const char* a_name, const SituationHeadingLook& a_look)
	{
		const char*     editText = g_texts.edit;
		constexpr float kChevronRatio = 0.5f;  // the chevron's box, of the small font's size
		constexpr float kPad = 4.0f;           // pixels at 1080p, around the chevron, the die and Edit
		constexpr float kLineWidth = 1.0f;     // pixels at 1080p, the star's, the die's and the chevron's

		const float  gap = ListPaddingY();  // the row gap the list leaves out, half above and half below
		const float  height = SituationHeadingHeight();
		const ImVec2 cursor = ImGui::GetCursorScreenPos();
		const float  left = ImGui::GetWindowPos().x;
		const float  right = cursor.x + ImGui::GetContentRegionAvail().x;
		const ImVec2 fillMin(left + g_listReach.x, cursor.y);
		const ImVec2 fillMax(RowFillRight(left, right), cursor.y + height);
		const float  starX = fillMin.x + SituationNameInset();
		const float  textY = cursor.y + gap * 0.5f + kSelectRowPadY * g_scale;
		const float  midY = textY + ImGui::GetTextLineHeight() * 0.5f;
		const float  pad = kPad * g_scale;
		const auto   count = a_look.count >= 0 ? std::format("({})", a_look.count) : std::string{};
		const float  iconSide = ImGui::GetTextLineHeight() - kHeadingIconShrink * g_scale;  // the star's and the die's square
		// With no icon, the name starts in its place.
		const float textX = a_look.icon != HeadingIcon::kNone ? starX + iconSide + kRowIconGap * g_scale : starX;

		PushSmallFont();
		const ImVec2 countSize = count.empty() ? ImVec2(0.0f, 0.0f) : ImGui::CalcTextSize(count.c_str());
		const ImVec2 editSize = ImGui::CalcTextSize(editText);
		const float  side = ImGui::GetFontSize() * kChevronRatio;
		PopSmallFont();
		const float nameRight = textX + ImGui::CalcTextSize(a_name).x;
		const float countX = nameRight + ImGui::GetStyle().ItemInnerSpacing.x;
		const float countRight = count.empty() ? nameRight : countX + countSize.x;
		const float warningX = countRight + ImGui::GetStyle().ItemInnerSpacing.x;
		const float textRight = a_look.warning ? warningX + iconSide : countRight;
		const float chevronX = textRight + pad * 2.0f;
		const float editX = fillMax.x - SituationNameInset() - editSize.x;  // as far in from the right end as the name from the left
		const float editLeft = editX - pad;
		// The die's square ends `pad` short of Edit's area; its own area is `pad` wider on each side.
		const float diceSide = iconSide;
		const float diceLeft = editLeft - pad - diceSide;                      // its square's
		const float diceAreaLeft = a_look.random ? diceLeft - pad : editLeft;  // with no die, Edit's area's
		const float foldLeft = a_look.foldable ? chevronX - pad : diceAreaLeft;

		// The part of the heading held now, if any: its ID and rect, for the caller's drag.
		ImGuiID    held = 0;
		ImRect     heldRect;
		const auto part = [&held, &heldRect](const char* a_id, float a_width, float a_height) {
			const bool clicked = ImGui::InvisibleButton(a_id, ImVec2((std::max)(1.0f, a_width), a_height), ImGuiButtonFlags_EnableNav);
			if (ImGui::IsItemActive()) {
				held = ImGui::GetItemID();
				heldRect = ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
			}
			return clicked;
		};
		ImGui::SetCursorScreenPos(ImVec2(left, cursor.y));
		bool       select = part("##select", foldLeft - left, height);
		const bool selectHovered = ImGui::IsItemHovered();
		// Hovered as the keyboard or controller focus, which has no point on the mark or the name.
		const auto& g = *ImGui::GetCurrentContext();
		const bool  selectFocused = selectHovered && g.NavHighlightItemUnderNav && g.NavCursorVisible;
		bool        fold = false;
		bool        foldHovered = false;
		if (a_look.foldable) {
			ImGui::SameLine(0.0f, 0.0f);
			fold = part("##fold", diceAreaLeft - foldLeft, height);
			foldHovered = ImGui::IsItemHovered();
		}
		bool dice = false;
		bool diceHovered = false;
		if (a_look.random) {
			ImGui::SameLine(0.0f, 0.0f);
			dice = part("##dice", editLeft - diceAreaLeft, height) && a_look.diceButton;
			diceHovered = ImGui::IsItemHovered();
		}
		ImGui::SameLine(0.0f, 0.0f);
		bool       edit = part("##edit", right - editLeft, height);
		const bool editHovered = ImGui::IsItemHovered();
		if (a_look.grip) {
			// A click that became a drag is the drag's alone.
			if (ImGui::IsMouseDragPastThreshold(ImGuiMouseButton_Left)) {
				select = fold = dice = edit = false;
			}
			// Contract: the part held is the last item, so the caller's BeginDragDropSource opens
			// the heading's drag on it, wherever it was grabbed.
			if (held != 0) {
				ImGui::SetLastItemData(held, ImGuiItemFlags_None, ImGuiItemStatusFlags_None, heldRect);
			}
		}

		auto* draw = ImGui::GetWindowDrawList();
		DrawRowFills(draw, fillMin, fillMax, a_look.selected, selectHovered, 0.0f);
		if (a_look.selected) {
			const ListRow nameLine{ ImVec2(left, cursor.y + gap * 0.5f), ImVec2(right, cursor.y + gap * 0.5f + SelectRowHeight()), fillMin, fillMax,
				starX - left, false, false };
			DrawSelectMark(draw, nameLine, starX);
		}
		const ImU32 grey = ImGui::GetColorU32(ImGuiCol_TextDisabled);
		ImU32       nameColor = a_look.dim ? grey : ImGui::GetColorU32(ImGuiCol_Text);
		if (a_look.alert) {
			nameColor = ErrorColor();
		} else if (a_look.nameColor != 0) {
			nameColor = ImGui::GetColorU32(a_look.nameColor);
		}
		const float thick = (std::max)(1.0f, kLineWidth * g_scale);
		if (a_look.grip && (selectHovered || foldHovered || diceHovered || editHovered || held != 0)) {
			DrawGrip(draw, fillMin.x, midY, Grip::kName);  // where the rows' dots under it are
		} else {
			DrawIconCentredOn(draw, a_look.icon, starX, midY, iconSide, nameColor, thick);
		}
		draw->AddText(ImVec2(textX, textY), nameColor, a_name);
		if (a_look.warning) {
			const IconFrame frame{ ImVec2(warningX, midY - iconSide * 0.5f), iconSide };
			DrawWarningIcon(draw, frame, ErrorColor(), thick);
			if (a_look.warningHovered) {
				*a_look.warningHovered = selectFocused || (selectHovered && ImGui::IsMouseHoveringRect(frame.At(0.0f, 0.0f), frame.At(1.0f, 1.0f)));
			}
		}
		if (a_look.random) {
			DrawDiceIcon(draw, IconFrame{ ImVec2(diceLeft, midY - diceSide * 0.5f), diceSide }, a_look.diceButton && diceHovered ? LinkColor(true) : grey, thick);
		}

		PushSmallFont();
		if (!count.empty()) {
			draw->AddText(ImVec2(countX, midY - countSize.y * 0.5f), grey, count.c_str());
		}
		const ImU32 chevron = foldHovered ? LinkColor(true) : grey;
		if (a_look.foldable && a_look.open) {
			const ImVec2 points[] = { { chevronX, midY - side * 0.25f }, { chevronX + side * 0.5f, midY + side * 0.25f }, { chevronX + side, midY - side * 0.25f } };
			draw->AddPolyline(points, 3, chevron, ImDrawFlags_None, thick);
		} else if (a_look.foldable) {
			const ImVec2 points[] = { { chevronX + side * 0.25f, midY - side * 0.5f }, { chevronX + side * 0.75f, midY }, { chevronX + side * 0.25f, midY + side * 0.5f } };
			draw->AddPolyline(points, 3, chevron, ImDrawFlags_None, thick);
		}
		draw->AddText(ImVec2(editX, midY - editSize.y * 0.5f), editHovered ? LinkColor(true) : grey, editText);
		PopSmallFont();
		const float ruleLeft = (a_look.foldable ? chevronX + side : textRight) + kTextRuleGap * g_scale;
		const float ruleEnd = a_look.random ? diceLeft + diceSide * kDiceInset : editX;  // the die's outline, or Edit's text
		DrawTextRule(draw, ruleLeft, ruleEnd - kTextRuleGap * g_scale, midY);
		const bool nameHovered = selectFocused ? !a_look.warning : selectHovered && ImGui::IsMouseHoveringRect(ImVec2(starX, cursor.y), ImVec2(nameRight, cursor.y + height));
		if (a_look.nameHovered) {
			*a_look.nameHovered = nameHovered && !(diceHovered && a_look.diceTip);
		}
		if (diceHovered && a_look.diceTip) {
			Tooltip(a_look.diceTip);
		} else if (a_look.nameTip && nameHovered) {
			Tooltip(a_look.nameTip);
		}
		if (dice) {
			return HeadingClick::kDice;
		}
		if (edit) {
			return HeadingClick::kEdit;
		}
		if (fold) {
			return HeadingClick::kFold;
		}
		return select ? HeadingClick::kSelect : HeadingClick::kNone;
	}

	void SituationDragGhost(const char* a_name)
	{
		const ImVec2 itemMin = ImGui::GetItemRectMin();  // the part of the heading held (SituationHeading)
		const ImVec2 mouse = ImGui::GetMousePos();
		const ImVec2 grab = ImGui::GetCurrentContext()->ActiveIdClickOffset;  // from that part's top-left
		const float  shiftX = mouse.x - grab.x - itemMin.x;                   // from the heading to its copy
		const float  shiftY = mouse.y - grab.y - itemMin.y;
		const float  left = ImGui::GetWindowPos().x;
		const float  right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
		const ImVec2 ghostMin(left + g_listReach.x + shiftX, itemMin.y + shiftY);
		const ImVec2 ghostMax(RowFillRight(left, right) + shiftX, itemMin.y + SituationHeadingHeight() + shiftY);
		const float  textY = ghostMin.y + ListPaddingY() * 0.5f + kSelectRowPadY * g_scale;
		const float  midY = textY + ImGui::GetTextLineHeight() * 0.5f;
		const float  iconSide = ImGui::GetTextLineHeight() - kHeadingIconShrink * g_scale;  // as SituationHeading's
		const float  textX = ghostMin.x + SituationNameInset() + iconSide + kRowIconGap * g_scale;
		const auto&  style = ImGui::GetStyle();
		auto*        draw = ImGui::GetForegroundDrawList();
		ImGui::PushStyleVar(ImGuiStyleVar_Alpha, style.Alpha * kGhostAlpha);
		draw->AddRectFilled(ghostMin, ghostMax, ImGui::GetColorU32(ImGuiCol_PopupBg), style.PopupRounding);
		if (style.PopupBorderSize > 0.0f) {
			draw->AddRect(ghostMin, ghostMax, ImGui::GetColorU32(ImGuiCol_Border), style.PopupRounding, 0, style.PopupBorderSize);
		}
		DrawGrip(draw, ghostMin.x, midY, Grip::kName);
		const float  nameRight = ghostMax.x - style.FramePadding.x;
		const ImVec2 nameSize = ImGui::CalcTextSize(a_name);
		if (textX + nameSize.x <= nameRight) {
			draw->AddText(ImVec2(textX, textY), ImGui::GetColorU32(ImGuiCol_Text), a_name);
		} else if (nameRight > textX) {
			ImGui::RenderTextEllipsis(draw, ImVec2(textX, textY), ImVec2(nameRight, textY + nameSize.y), nameRight, a_name, nullptr, &nameSize);
		}
		ImGui::PopStyleVar();
	}

	// Nordic's arrow column (not beside the game's box, which already shows the tick), then
	// the checkbox at the row's start (Vanilla and Nordic, the game's box) or the check mark
	// at its right end (Modern, or a missing texture), then the icon and the label.
	bool DropdownRow(const char* a_label, bool* a_ticked, bool a_checkbox, HeadingIcon a_icon)
	{
		constexpr float kCheckRatio = 0.25f;  // half the check mark's width, of the font size

		const auto&  style = ImGui::GetStyle();
		const float  halfGap = ListRowGap(style.ItemInnerSpacing.y) * 0.5f;
		const ImVec2 size(ImGui::GetContentRegionAvail().x, ImGui::GetFrameHeight() + halfGap * 2.0f);
		const ImVec2 hitTopLeft = ImGui::GetCursorScreenPos();
		const bool   clicked = ImGui::InvisibleButton(a_label, size, ImGuiButtonFlags_EnableNav);
		const bool   hovered = ImGui::IsItemHovered();
		if (clicked) {
			*a_ticked = !*a_ticked;  // drawn as it is after the click
		}
		const bool ticked = *a_ticked;

		const ImVec2 topLeft(hitTopLeft.x, hitTopLeft.y + halfGap);
		const ImVec2 bottomRight(hitTopLeft.x + size.x, hitTopLeft.y + size.y - halfGap);
		const float  midY = (topLeft.y + bottomRight.y) * 0.5f;
		auto*        draw = ImGui::GetWindowDrawList();
		DrawRowFills(draw, topLeft, bottomRight, ticked, hovered, style.FrameRounding);
		float      x = topLeft.x + style.FramePadding.x;
		const bool boxFirst = a_checkbox && HasGameCheckbox();
		if (g_skin == Skin::kNordic && !boxFirst) {
			const float arrow = SelectArrowSize().x;
			if (ticked) {
				DrawSelectArrow(draw, ImVec2(x + arrow * 0.5f, midY));
			}
			x += arrow + style.ItemInnerSpacing.x;
		}
		if (boxFirst) {
			const ImVec2 box(g_checkBox.size.x * g_scale, g_checkBox.size.y * g_scale);
			DrawGameCheckbox(draw, ImVec2(x, midY - box.y * 0.5f), ticked);
			x += box.x + style.ItemInnerSpacing.x;
		}
		const ImU32  textColour = ImGui::GetColorU32(ticked ? ImGuiCol_CheckMark : ImGuiCol_Text);
		const ImVec2 text = ImGui::CalcTextSize(a_label);
		const float  textTop = midY - text.y * 0.5f;
		if (a_icon != HeadingIcon::kNone) {
			const float side = kHeadingIconSide * g_scale;
			DrawIconCentredOn(draw, a_icon, x, textTop + CapsMiddle(), side, textColour, (std::max)(1.0f, g_scale));  // 1px lines at 1080p
			x += side + kRowIconGap * g_scale;
		}
		draw->AddText(ImVec2(x, textTop), textColour, a_label);
		if (a_checkbox && ticked && !boxFirst) {
			const float  right = bottomRight.x - style.FramePadding.x;
			const float  mark = ImGui::GetFontSize() * kCheckRatio;
			const ImVec2 points[] = { { right - mark * 2.0f, midY }, { right - mark * 1.2f, midY + mark * 0.8f }, { right, midY - mark * 0.8f } };
			draw->AddPolyline(points, 3, textColour, ImDrawFlags_None, (std::max)(1.0f, ImGui::GetFontSize() * 0.08f));
		}
		return clicked;
	}

	float DropdownRowWidth(const char* a_label, bool a_checkbox, HeadingIcon a_icon)
	{
		const auto& style = ImGui::GetStyle();
		float       width = ImGui::CalcTextSize(a_label).x + style.FramePadding.x * 2.0f;
		if (a_icon != HeadingIcon::kNone) {
			width += (kHeadingIconSide + kRowIconGap) * g_scale;
		}
		if (a_checkbox && HasGameCheckbox()) {
			width += g_checkBox.size.x * g_scale + style.ItemInnerSpacing.x;
		} else if (g_skin == Skin::kNordic) {
			width += SelectArrowSize().x + style.ItemInnerSpacing.x;
		}
		return width;
	}

	// Laid out as TextRow lays out its text, the icon first; the rule after the mark, to the
	// list's right end.
	bool ListHeadingHelp(const char* a_text, HeadingIcon a_icon)
	{
		PushLabelFont();
		const ImVec2 cursor = ImGui::GetCursorScreenPos();
		const float  width = ImGui::GetContentRegionAvail().x;
		ImGui::Dummy(ImVec2(width, SelectRowHeight()));
		const ImU32 grey = ImGui::GetColorU32(ImGuiCol_TextDisabled);
		auto*       draw = ImGui::GetWindowDrawList();
		ImVec2      text(cursor.x + ListHeadingShift(), cursor.y + kSelectRowPadY * g_scale);
		text.x += DrawHeadingIcon(draw, text, a_icon, grey);
		const Caps   caps(a_text);
		const float  markX = text.x + ImGui::CalcTextSize(caps.c_str()).x + ImGui::CalcTextSize(" ").x;
		const ImVec2 markSize = ImGui::CalcTextSize(kHelpMark);
		draw->AddText(text, grey, caps.c_str());
		draw->AddText(ImVec2(markX, text.y), grey, kHelpMark);
		DrawListHeadingRule(draw, cursor, width, markX + markSize.x, text.y + markSize.y * 0.5f);
		ImGui::PopFont();
		return ImGui::IsMouseHoveringRect(ImVec2(markX, text.y), ImVec2(markX + markSize.x, text.y + markSize.y));
	}

	// Laid out as ListHeading, the row split in two items side by side, so nothing moves the
	// cursor back: the heading up to the link, then the link's click area to the list's right end.
	bool ListHeadingLink(const char* a_text, HeadingIcon a_icon, const char* a_link, bool* a_hovered)
	{
		PushSmallFont();
		const ImVec2 link = ImGui::CalcTextSize(a_link);
		ImGui::PopFont();
		PushLabelFont();
		const ImVec2 cursor = ImGui::GetCursorScreenPos();
		const float  width = ImGui::GetContentRegionAvail().x;
		const float  height = SelectRowHeight();
		const float  linkRight = RowFillRight(ImGui::GetWindowPos().x, cursor.x + width) - kRuleEndPad * g_scale;
		const float  linkX = std::floor((std::max)(cursor.x, linkRight - link.x));
		const ImU32  grey = ImGui::GetColorU32(ImGuiCol_TextDisabled);
		auto*        draw = ImGui::GetWindowDrawList();
		ImVec2       text(cursor.x + ListHeadingShift(), cursor.y + kSelectRowPadY * g_scale);
		text.x += DrawHeadingIcon(draw, text, a_icon, grey);
		const Caps   caps(a_text);
		const ImVec2 size = ImGui::CalcTextSize(caps.c_str());
		const float  midY = text.y + size.y * 0.5f;
		draw->AddText(text, grey, caps.c_str());
		DrawTextRule(draw, text.x + size.x + kTextRuleGap * g_scale, linkX - kTextRuleGap * g_scale, midY, false);
		ImGui::PopFont();

		ImGui::Dummy(ImVec2((std::max)(1.0f, linkX - cursor.x), height));
		ImGui::SameLine(0.0f, 0.0f);
		const bool clicked = ImGui::InvisibleButton(a_link, ImVec2((std::max)(1.0f, cursor.x + width - linkX), height), ImGuiButtonFlags_EnableNav);
		const bool hovered = ImGui::IsItemHovered();
		PushSmallFont();
		draw->AddText(ImVec2(linkX, std::floor(midY - link.y * 0.5f)), LinkColor(hovered), a_link);
		ImGui::PopFont();
		if (a_hovered) {
			*a_hovered = hovered;
		}
		return clicked;
	}

	float ListHeadingHeight()
	{
		PushLabelFont();
		const float height = SelectRowHeight();
		ImGui::PopFont();
		return height;
	}

	void AfterFieldGap()
	{
		ImGui::SetCursorPosY(ImGui::GetCursorPosY() + kAfterFieldGap * g_scale);
	}

	float SituationHeadingHeight()
	{
		return SelectRowHeight() + ListPaddingY();
	}

	float OutfitRowHeight()
	{
		return ImGui::GetTextLineHeight() + kOutfitRowPadY * 2.0f * g_scale + ListPaddingY();
	}

	namespace
	{
		// Whether an outfit row's chevron was clicked, and is hovered.
		struct ChevronHit
		{
			bool pressed = false;
			bool hovered = false;
		};

		// OutfitMarks::chevron's click area, a square `a_side` across at the right end of the fills
		// of the outfit row laid out as `a_row`, and on to the row's end where the list reaches past
		// them (BeginList), right after the row's own item; then the one held, else the row's, is
		// left as the last item for both (OutfitRow's contract).
		ChevronHit RowChevronButton(const char* a_name, const ListRow& a_row, float a_side)
		{
			auto&                      g = *ImGui::GetCurrentContext();
			const ImGuiID              rowId = g.LastItemData.ID;
			const ImGuiItemFlags       rowFlags = g.LastItemData.ItemFlags;
			const ImGuiItemStatusFlags rowStatus = g.LastItemData.StatusFlags;
			const float                left = a_row.fillMax.x - a_side;
			ImGui::SetCursorScreenPos(ImVec2(left, a_row.min.y));
			ImGui::PushID(a_name);  // unique wherever the row's own ID is
			const bool pressed = ImGui::InvisibleButton("##chevron", ImVec2(a_row.max.x - left, a_row.max.y - a_row.min.y), ImGuiButtonFlags_EnableNav);
			ImGui::PopID();
			const ChevronHit hit{ pressed, ImGui::IsItemHovered() };
			const bool       held = ImGui::IsItemActive();
			const ImRect     rect(ImVec2(held ? left : a_row.min.x, a_row.min.y), a_row.max);
			ImGui::SetLastItemData(held ? g.LastItemData.ID : rowId, rowFlags, rowStatus | g.LastItemData.StatusFlags, rect);
			return hit;
		}

		// OutfitMarks::chevron's drawing, its box `a_side` across ending at `a_right`, centred on
		// `a_midY`, drawn as a situation heading's folded chevron (kLeft mirrored).
		void DrawRowChevron(ImDrawList* a_draw, RowChevron a_chevron, float a_right, float a_midY, float a_side, ImU32 a_color, float a_thick)
		{
			const float  ends = a_chevron == RowChevron::kLeft ? 0.75f : 0.25f;  // the open ends' x, of the box
			const float  x = a_right - a_side;
			const ImVec2 points[] = { { x + a_side * ends, a_midY - a_side * 0.5f }, { x + a_side * (1.0f - ends), a_midY }, { x + a_side * ends, a_midY + a_side * 0.5f } };
			a_draw->AddPolyline(points, 3, a_color, ImDrawFlags_None, a_thick);
		}
	}

	// SelectRow holding the row gap the list leaves out, half above the name and half below it.
	bool OutfitRow(const char* a_name, bool a_selected, const OutfitMarks& a_marks, bool a_striped, Grip a_grip, const RowIcon* a_icon)
	{
		constexpr float kMarkLineWidth = 1.0f;  // pixels at 1080p
		constexpr float kEdgeMarkPad = 2.0f;    // pixels at 1080p, clear on either side of the select mark in an edge grip's room

		const float height = OutfitRowHeight();
		const bool  chevron = a_marks.chevron == RowChevron::kRight || a_marks.chevron == RowChevron::kLeft;
		ListRow     row = LayOutListRow(a_name, height, ImGuiButtonFlags_EnableNav, chevron ? height : 0.0f);
		const bool  nameHovered = row.hovered;  // the row's own item, not the chevron's
		// No tooltip of the name while the row is held (a drag, which shows the row's copy).
		const TipHover tip = ImGui::IsItemActive() ? TipHover{} : LastItemTipHover();
		const auto     hit = chevron ? RowChevronButton(a_name, row, height) : ChevronHit{};
		row.hovered = nameHovered || hit.hovered;  // either fills the row
		if (a_marks.chevronClicked) {
			*a_marks.chevronClicked = hit.pressed;
		}
		const float gap = ListPaddingY();
		const float textX = row.fillMin.x + RowTextInset(a_grip);
		const float textY = row.min.y + gap * 0.5f + kOutfitRowPadY * g_scale;
		auto*       draw = ImGui::GetWindowDrawList();
		// The row's look faded by `alpha`, popped before its tooltips so they stay unfaded.
		ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * a_marks.alpha);
		if (a_striped) {
			draw->AddRectFilled(row.fillMin, row.fillMax, ImGui::GetColorU32(PaletteColor(g_palette.stripe)));
		}
		DrawRowFills(draw, row.fillMin, row.fillMax, a_selected, row.hovered, 0.0f);
		// Selected: Modern's rule on the row's edge (DrawSelectMark), which leaves the grip room;
		// Vanilla's equipped mark, as on a ticked piece, or Nordic's select arrow (its equipped
		// mark stays the inventory's), without a grip in the equipped mark's column, as on a
		// ticked piece, or centred left of the dots at the name's place; at the edge it takes the
		// dots' place, shrunk to fit.
		const float nameMidY = textY + ImGui::GetTextLineHeight() * 0.5f;
		const bool  modern = g_skin == Theme::Skin::kModern;
		const bool  markOnGrip = a_selected && !modern && a_grip == Grip::kEdge;
		if (a_selected && modern) {
			DrawSelectMark(draw, row, textX);
		} else if (a_selected) {
			const float  left = markOnGrip ? row.fillMin.x : row.min.x;
			const float  right = a_grip == Grip::kName ? row.fillMin.x + GripPadX(a_grip) : textX;
			const float  room = (std::max)(1.0f, right - left - kEdgeMarkPad * 2.0f * g_scale);  // across, at the edge
			const float  centreX = a_grip == Grip::kNone ? row.fillMin.x + EquippedMarkSide() * 0.5f : (left + right) * 0.5f;
			const ImVec2 centre(centreX, nameMidY);
			if (g_skin == Theme::Skin::kNordic) {
				ImVec2 size = SelectArrowSize();
				if (markOnGrip && size.x > room) {
					size = ImVec2(room, size.y * room / size.x);
				}
				DrawSelectArrow(draw, centre, size);
			} else {
				const float side = markOnGrip ? (std::min)(EquippedMarkSide(), room) : EquippedMarkSide();
				DrawEquippedMark(draw, centre, side);
			}
		}
		if (HasGrip(a_grip) && !markOnGrip) {
			DrawGrip(draw, row.fillMin.x, nameMidY, a_grip);
		}
		// The marks, right of the name on its line, in LabelText's grey, or the trailing text in
		// their place (in that grey too when dimmed); the name is cut short of them. Each mark names itself in a tooltip while
		// the mouse is over it. A chevron, or its room, comes after them.
		const float marksEnd = row.fillMax.x - ImGui::GetStyle().FramePadding.x;  // the chevron's right end, else the marks'
		float       chevronSide = 0.0f;
		if (a_marks.chevron != RowChevron::kNone) {
			PushSmallFont();
			chevronSide = ImGui::GetFontSize() * kFoldChevronRatio;  // as a situation heading's
			PopSmallFont();
		}
		const float            marksRight = chevronSide > 0.0f ? marksEnd - chevronSide - kOutfitMarkGap * g_scale : marksEnd;
		const OutfitMarkLayout layout = a_marks.trailing ? OutfitMarkLayout{} : LayOutOutfitMarks(a_marks);
		float                  nameRight = marksRight;
		if (a_marks.trailing) {
			const float width = ImGui::CalcTextSize(a_marks.trailing).x;
			draw->AddText(ImVec2(marksRight - width, textY), ImGui::GetColorU32(a_marks.trailingDim ? ImGuiCol_TextDisabled : ImGuiCol_Text), a_marks.trailing);
			nameRight -= width + kOutfitMarkGap * g_scale;
		} else {
			DrawOutfitMarks(draw, ImVec2(marksRight, nameMidY), a_marks, layout, ImGui::GetColorU32(ImGuiCol_TextDisabled), (std::max)(1.0f, kMarkLineWidth * g_scale));
			nameRight -= layout.width;
		}
		const float  nameX = textX + DrawOutfitIcon(draw, textX, nameMidY, a_icon);
		const ImVec2 nameSize = ImGui::CalcTextSize(a_name);
		ImGui::PushStyleColor(ImGuiCol_Text, NameColor(a_icon ? a_icon->nameRgb : 0, ImGui::GetStyleColorVec4(ImGuiCol_Text)));  // RenderTextEllipsis draws in the text colour
		const bool cut = nameX + nameSize.x > nameRight;
		if (!cut) {
			draw->AddText(ImVec2(nameX, textY), ImGui::GetColorU32(ImGuiCol_Text), a_name);
		} else if (nameRight > nameX) {
			ImGui::RenderTextEllipsis(draw, ImVec2(nameX, textY), ImVec2(nameRight, textY + nameSize.y), nameRight, a_name, nullptr, &nameSize);
		}
		ImGui::PopStyleColor();
		ImGui::PopStyleVar();
		if (chevron) {
			const ImU32 color = hit.hovered ? LinkColor(true) : ImGui::GetColorU32(ImGuiCol_TextDisabled);
			DrawRowChevron(draw, a_marks.chevron, marksEnd, nameMidY, chevronSide, color, (std::max)(1.0f, kMarkLineWidth * g_scale));
		}
		bool overMark = false;
		for (int i = 0; i < layout.count; ++i) {
			const auto& mark = layout.marks[static_cast<std::size_t>(i)];
			const float right = marksRight - mark.inset;
			const float half = mark.side * 0.5f;
			if (ImGui::IsMouseHoveringRect(ImVec2(right - mark.side, nameMidY - half), ImVec2(right, nameMidY + half))) {
				overMark = true;
				if (mark.tooltip) {
					Theme::Tooltip(mark.tooltip);
				}
			}
		}
		// The name cut short is given to the caller (RowClippedText), except over a mark, whose
		// tooltip stands alone, or with the row's tooltip, which then starts with the name.
		const bool withRowTooltip = a_marks.rowTooltip && nameHovered && !overMark;
		NoteRowClipped(cut && !overMark && !withRowTooltip ? a_name : nullptr, cut ? a_name : nullptr, tip);
		if (withRowTooltip && cut) {
			Theme::Tooltip((std::string(a_name) + "\n\n" + a_marks.rowTooltip).c_str());
		} else if (withRowTooltip) {
			Theme::Tooltip(a_marks.rowTooltip);
		}
		return row.pressed;
	}

	void HintRow(const char* a_text, Grip a_grip)
	{
		const ImVec2 cursor = ImGui::GetCursorScreenPos();
		ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x, OutfitRowHeight()));
		const float textX = ImGui::GetWindowPos().x + g_listReach.x + RowTextInset(a_grip);
		const float textY = cursor.y + ListPaddingY() * 0.5f + kOutfitRowPadY * g_scale;
		ImGui::GetWindowDrawList()->AddText(ImVec2(textX, textY), ImGui::GetColorU32(ImGuiCol_TextDisabled), a_text);
	}

	// Laid out as OutfitRow lays out its row: across the fills' span, the dots and the name on
	// the name's line. The grab point is ImGui's ActiveIdClickOffset, which the row's button set
	// when pressed and which holds while its drag is on (the drag keeps the row active).
	void OutfitDragGhost(const char* a_name, Grip a_grip, const RowIcon* a_icon)
	{
		const ImVec2 itemMin = ImGui::GetItemRectMin();
		const ImVec2 itemMax = ImGui::GetItemRectMax();
		const ImVec2 mouse = ImGui::GetMousePos();
		const ImVec2 grab = ImGui::GetCurrentContext()->ActiveIdClickOffset;  // from the row's top-left
		const float  shiftX = mouse.x - grab.x - itemMin.x;                   // from the row to its copy
		const float  shiftY = mouse.y - grab.y - itemMin.y;
		const float  left = ImGui::GetWindowPos().x;
		const ImVec2 ghostMin(left + g_listReach.x + shiftX, itemMin.y + shiftY);
		const ImVec2 ghostMax(RowFillRight(left, itemMax.x) + shiftX, itemMax.y + shiftY);
		const float  textX = ghostMin.x + RowTextInset(a_grip);
		const float  textY = ghostMin.y + ListPaddingY() * 0.5f + kOutfitRowPadY * g_scale;
		const auto&  style = ImGui::GetStyle();
		auto*        draw = ImGui::GetForegroundDrawList();
		ImGui::PushStyleVar(ImGuiStyleVar_Alpha, style.Alpha * kGhostAlpha);
		draw->AddRectFilled(ghostMin, ghostMax, ImGui::GetColorU32(ImGuiCol_PopupBg), style.PopupRounding);
		if (style.PopupBorderSize > 0.0f) {
			draw->AddRect(ghostMin, ghostMax, ImGui::GetColorU32(ImGuiCol_Border), style.PopupRounding, 0, style.PopupBorderSize);
		}
		const float midY = textY + ImGui::GetTextLineHeight() * 0.5f;
		if (HasGrip(a_grip)) {
			DrawGrip(draw, ghostMin.x, midY, a_grip);
		}
		const float  nameRight = ghostMax.x - style.FramePadding.x;
		const float  nameX = textX + DrawOutfitIcon(draw, textX, midY, a_icon);
		const ImVec2 nameSize = ImGui::CalcTextSize(a_name);
		ImGui::PushStyleColor(ImGuiCol_Text, NameColor(a_icon ? a_icon->nameRgb : 0, ImGui::GetStyleColorVec4(ImGuiCol_Text)));  // RenderTextEllipsis draws in the text colour
		if (nameX + nameSize.x <= nameRight) {
			draw->AddText(ImVec2(nameX, textY), ImGui::GetColorU32(ImGuiCol_Text), a_name);
		} else if (nameRight > nameX) {
			ImGui::RenderTextEllipsis(draw, ImVec2(nameX, textY), ImVec2(nameRight, textY + nameSize.y), nameRight, a_name, nullptr, &nameSize);
		}
		ImGui::PopStyleColor();
		ImGui::PopStyleVar();
	}

	bool HasOutfitIcon(std::string_view a_key)
	{
		return g_rowIcons.contains(a_key);
	}

	float IconFieldWidth()
	{
		constexpr float kPadX = 8.0f;  // pixels at 1080p, left and right of the icon

		return OutfitIconSide() + kPadX * 2.0f * g_scale;
	}

	void OutfitNameText(const char* a_name, const RowIcon& a_icon)
	{
		if (const float room = OutfitIconRoom(); room > 0.0f) {
			const float side = OutfitIconSide();
			DrawOutfitIconAt(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), side, a_icon);
			ImGui::Dummy(ImVec2(room, side));
			ImGui::SameLine(0.0f, 0.0f);  // TextWrapped starts its wrapped lines where its first starts
		}
		ImGui::PushStyleColor(ImGuiCol_Text, NameColor(a_icon.nameRgb, ImGui::GetStyleColorVec4(ImGuiCol_Text)));
		ImGui::TextWrapped("%s", a_name);
		ImGui::PopStyleColor();
	}

	bool IconField(const char* a_id, const RowIcon& a_icon, bool a_interactive)
	{
		const ImVec2 size(IconFieldWidth(), FieldHeight({}));
		bool         clicked = false;
		if (a_interactive) {
			clicked = ImGui::InvisibleButton(a_id, size, ImGuiButtonFlags_EnableNav);
		} else {
			ImGui::Dummy(size);
		}
		const ImVec2 min = ImGui::GetItemRectMin();
		const ImVec2 max = ImGui::GetItemRectMax();
		auto*        draw = ImGui::GetWindowDrawList();
		DrawTileFills(draw, min, max, false, a_interactive && ImGui::IsItemHovered());
		const float side = OutfitIconSide();
		DrawOutfitIconAt(draw, ImVec2((min.x + max.x - side) * 0.5f, (min.y + max.y - side) * 0.5f), side, a_icon);
		return clicked;
	}

	float IconTileSide()
	{
		constexpr float kPad = 6.0f;  // pixels at 1080p, around the icon

		return std::round(ImGui::GetFrameHeight()) + kPad * 2.0f * g_scale;
	}

	bool IconTile(const char* a_id, const RowIcon& a_icon, bool a_selected)
	{
		const float  side = IconTileSide();
		const bool   clicked = ImGui::InvisibleButton(a_id, ImVec2(side, side), ImGuiButtonFlags_EnableNav);
		const ImVec2 min = ImGui::GetItemRectMin();
		auto*        draw = ImGui::GetWindowDrawList();
		DrawTileFills(draw, min, ImGui::GetItemRectMax(), a_selected, ImGui::IsItemHovered());
		const float icon = std::round(ImGui::GetFrameHeight());
		DrawOutfitIconAt(draw, ImVec2(min.x + (side - icon) * 0.5f, min.y + (side - icon) * 0.5f), icon, a_icon);
		return clicked;
	}

	bool ColorSwatch(const char* a_id, std::uint32_t a_rgb, bool a_selected, float a_width, float a_height, float a_padding)
	{
		constexpr float kHoverRim = 1.0f;     // pixels at 1080p
		constexpr float kSelectedRim = 2.0f;  // pixels at 1080p

		// The button takes the padding too, so the mouse is over one swatch or the next with
		// no gap between them; the colour and its rim are drawn inside it.
		const bool   clicked = ImGui::InvisibleButton(a_id, ImVec2((std::max)(1.0f, a_width), (std::max)(1.0f, a_height)), ImGuiButtonFlags_EnableNav);
		const ImVec2 min = ImVec2(ImGui::GetItemRectMin().x + a_padding, ImGui::GetItemRectMin().y + a_padding);
		const ImVec2 max = ImVec2(ImGui::GetItemRectMax().x - a_padding, ImGui::GetItemRectMax().y - a_padding);
		const float  rounding = ImGui::GetStyle().FrameRounding;
		auto*        draw = ImGui::GetWindowDrawList();
		draw->AddRectFilled(min, max, ImGui::GetColorU32(IM_COL32((a_rgb >> 16) & 0xFF, (a_rgb >> 8) & 0xFF, a_rgb & 0xFF, 255)), rounding);
		const float rim = a_selected ? kSelectedRim : (ImGui::IsItemHovered() ? kHoverRim : 0.0f);
		if (rim > 0.0f) {
			const float width = (std::max)(1.0f, rim * g_scale);
			const float in = width * 0.5f;  // the stroke inside the swatch
			draw->AddRect(ImVec2(min.x + in, min.y + in), ImVec2(max.x - in, max.y - in), ImGui::GetColorU32(ImGuiCol_Text), rounding, 0, width);
		}
		return clicked;
	}
}
