// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

struct ID3D11Device;

// Look of a plugin's ImGui window over the game (see Theme.cpp). Keep imgui.h out of this
// header: a plugin's settings page may include it next to SKSEMenuFramework.h, whose ImGui
// macros clash.
namespace Theme
{
	enum class Skin
	{
		kModern,   // dark panels in a palette's colours, nearly square frames after Edge UI (it began as Tailor 3.0's look)
		kVanilla,  // the game's own menus
		kNordic    // NORDIC UI
	};

	// A skin's colours, each 0xRRGGBBAA (AA: opacity, FF opaque). The defaults are the Modern
	// palette's, a dark grey; Palettes (Palettes.h) holds Vanilla's and Nordic's and reads the palette files.
	// Vanilla uses every colour but accentLight, Nordic neither accentLight nor selected.
	struct Palette
	{
		std::uint32_t window = 0x1A1B1CF0;       // the window
		std::uint32_t surface = 0x101314FA;      // popups, dropdown lists and tooltips
		std::uint32_t text = 0xE4E7E8FF;         // text
		std::uint32_t label = 0x989B9CFF;        // field and column labels, list headings, links, greyed text
		std::uint32_t emphasis = 0xF3ECBBFF;     // names inside a line of greyed text or a link, at 0.85 of this until the mouse lights them
		std::uint32_t accent = 0xA0A3A4FF;       // ticks, a selected row's rule, the dropdown arrow, a narrowing field's frame
		std::uint32_t accentLight = 0xD0D3D4FF;  // the text cursor, a scroll bar or slider held
		std::uint32_t rule = 0x4A4B4CFF;         // the rules and frames of the window, its fields and lists
		std::uint32_t hover = 0x4B4E4FFF;        // a hovered row
		std::uint32_t selected = 0x2A2D2EFF;     // a selected row, the selected tab, a narrowing field's fill
		std::uint32_t stripe = 0x00000020;       // every second outfit row, laid over it
		std::uint32_t error = 0xDF5D5DFF;        // error text and fields
		std::uint32_t positive = 0xB7DA7BFF;     // a condition that is met now
		std::uint32_t good = 0x57BE66FF;         // a mark that everything is in place
		std::uint32_t caution = 0xD0BC35FF;      // a mark that part of it is missing
	};

	// A row icon's PNG: a white image, tinted as it is drawn. The key names it to TickRow,
	// OutfitRow and the icon widgets: "skyui/icons_item_psychosteve/armor_head".
	struct IconFile
	{
		std::string           key;
		std::filesystem::path path;
	};

	// Contract: render thread, once, after ImGui::CreateContext and before the
	// first frame. Reads the skins' fonts from `fontFolder` (relative to the game folder).
	// The font data stays in memory for the whole process.
	void LoadFonts(const std::filesystem::path& fontFolder);

	// Contract: render thread, once, on the game's D3D11 device. Loads the Vanilla and
	// Nordic skins' textures from `textureFolder` (relative to the game folder) and the row
	// icons; an outfit row's key with no PNG draws `defaultIconKey`'s. They live as long as
	// the process.
	void LoadTextures(ID3D11Device* device, const std::filesystem::path& textureFolder, std::vector<IconFile> icons, std::string defaultIconKey);

	// Contract: render thread, before ImGui::NewFrame. Rebuilds the whole style
	// for the skin in `palette`'s colours and scales it to the back buffer
	// height in pixels.
	void Apply(Skin skin, const Palette& palette, float displayHeight);

	// The words the widgets below write themselves, English until SetTexts: an outfit row's
	// form mark tooltip (OutfitMarks) and SituationHeading's Edit.
	struct Texts
	{
		const char* currentOutfit = "Current Outfit";
		const char* defaultOutfit = "Default Outfit";
		const char* edit = "Edit";
	};

	// Contract: call once, before the first frame that draws those widgets (a plugin's
	// kDataLoaded, with its texts in the player's language); the texts must stay for the
	// whole game.
	void SetTexts(const Texts& texts);

	// The widgets below draw in the active skin, between Apply and Render; each one's comment
	// says what a skin draws in place of ImGui's own.

	// Call right after ImGui::Begin, or BeginPopupModal with `popup`: corner ornaments (Nordic);
	// Vanilla's frame, a 3px band of the rule colour inside its edge and a 4px band of the
	// window's glass outside it (a popup's own background), in place of ImGui's border.
	// A modal begins inside PushModalStyle, so it draws no border of its own under them.
	void DecorateWindow(bool popup = false);

	// One line in the heading font, then the subtitle (if any) greyed under it;
	// Nordic centres both over an ornamented rule.
	void HeadingText(const char* text, const char* subtitle = nullptr);

	// A page's heading made of text tabs in place of HeadingText: BeginHeadingTabs with every
	// label in order, then TextTab for each with HeadingTabSeparator between them, then
	// EndHeadingTabs. The tabs are in the heading font, a greyed "/" between them, on one line
	// where HeadingText puts its text (Nordic: centred, over its rule), with its gap below.
	// HeadingTabsWidth is the line's width.
	// Contract: always pair Begin and End; a tab's tooltip goes after EndHeadingTabs, or it is
	// drawn in the heading font.
	void  BeginHeadingTabs(std::span<const char* const> labels);
	void  HeadingTabSeparator();
	void  EndHeadingTabs();
	float HeadingTabsWidth(std::span<const char* const> labels);

	// Pixels at 1080p to pixels on the current back buffer.
	float Scale();

	// A field is a label (or none) and the control or list it names; a list's count line
	// under it belongs to the list's field. LabelText is a field label in the label font (the
	// small font; in Nordic 0.7 of the body font, 14px), in ASCII capitals, in a grey: the
	// palette's label colour. The help marks and
	// column labels on a label's line, and
	// list headings, take the same font. It
	// opens its field with SectionGap and sits a little closer to the control below it than the
	// item spacing would. `opensField` false, a count line under a list: a smaller gap above
	// it, 6px. CountText is LabelText with the text kept as written and in the small font in
	// every skin, for count lines; the links take the small font too. With `star`, the label
	// starts with the star of TabIcon::kSituations, a square of the label's line height in its
	// grey, and 6px.
	// Contract: every field label goes through LabelText, and every count line
	// ("2 of 5 item(s) selected", "12 outfit(s) in the wardrobe") through CountText.
	void LabelText(const char* text, bool opensField = true, bool star = false);
	void CountText(const char* text, bool opensField = true);

	// A clickable label at the right end of the line just laid out (call it
	// right after CountText): a filled rounded square with a plus cut out of
	// it, then `label`, both in CountText's font and colour, lit while hovered
	// (the text colour). Returns true when clicked.
	// Inside BeginDisabled it is faded, never lit, and inert, like ImGui's widgets.
	// `line` kNext starts a line of its own under the item just laid out, 4px further down, for
	// a second link or one under a list; kNextLeft is that line with the link at its left end,
	// where the cursor is, and the item spacing below it, not a label's. `icon` (a
	// HeadingIcon, below) and `afterIcon` follow the label, for an icon inside the words:
	// "[+] Add from <icon> Wardrobe...", the icon a square of the plus's side, 1px lines at 1080p.
	// Those two are in the palette's emphasis, at 0.85 of it until hovered.
	// Contract: the labels are shown as they are and the last one is the ImGui ID, so it must
	// not use "##" IDs.
	enum class LinkLine
	{
		kSame,
		kNext,
		kNextLeft
	};
	enum class HeadingIcon;
	bool LabelLink(const char* label, LinkLine line = LinkLine::kSame, HeadingIcon icon = {}, const char* afterIcon = nullptr);

	// A greyed "(?)" right after the label just laid out (call it right after LabelText), in
	// LabelText's font, keeping its line's gap below. Returns true while hovered, for the
	// caller's tooltip.
	bool LabelHelpMark();

	// A warning mark right after the label just laid out (call it right after LabelText, or
	// after its LabelHelpMark): SituationHeadingLook's triangle at LabelText's icon size, in the
	// label's grey, centred on its capitals, keeping its line's gap below. Returns true while
	// hovered, for the caller's tooltip.
	bool LabelWarningMark();

	// LabelLink without the plus mark, `label` followed inside its click area by a greyed
	// "(?)": text only at the right end of the label line just laid out (call it right after
	// LabelText), in the small font, lit while hovered. `*hovered` tells the caller to show the help. Returns
	// true when clicked. Faded and inert inside BeginDisabled.
	// Contract: the label is shown as is and is the ImGui ID.
	bool LabelHelpLink(const char* label, bool* hovered);

	// LabelHelpLink on a control's line (call it right after the control and whatever sits
	// beside it): at the line's right end, its text centred on the line's height.
	// Contract: the label is shown as is and is the ImGui ID.
	bool LineHelpLink(const char* label, bool* hovered);

	// LineHelpLink without the "(?)": `label` alone at the line's right end, lit while hovered.
	// Contract: the label is shown as is and is the ImGui ID.
	bool LineLink(const char* label);

	// LineLink at the line's left end, where its first item would start, whatever the line holds
	// already: call it after the line's other items, as a centred button row's.
	// Contract: the label is shown as is and is the ImGui ID.
	bool LeftLineLink(const char* label);

	// LeftLineLink with `icon` (HeadingIcon, below) before its label, inside its click area: a
	// square of the link's font size with 1px lines at 1080p, 4px before the label, in the
	// label's colour and lit with it, its drawing centred on the capitals.
	// Contract: the label is shown as is and is the ImGui ID.
	bool LeftLineLink(HeadingIcon icon, const char* label);

	// LineLink on a label's line (call it right after LabelText or LabelHelpMark): `label` at
	// the line's right end, its capitals level with the label's in every skin; the line keeps
	// the item spacing below it.
	// Contract: the label is shown as is and is the ImGui ID.
	bool LabelLineLink(const char* label);

	// Width LineHelpLink(label) takes, so a caller can keep room for it beside a centred row.
	float LineHelpLinkWidth(const char* label);

	// Extra room above a field, on top of the item spacing: 6px in Modern, 8px in Vanilla and
	// Nordic. LabelText adds it itself, so call it only before a field that has no label.
	void SectionGap();

	// Returns true when pressed. Nordic draws a pointed-end frame; Vanilla its label alone, 2px
	// larger than the body font, in LabelText's grey and the text colour while hovered or held, with 2px
	// clear on either side.
	// Contract: the label is shown as is, so it must not use "##" IDs.
	bool Button(const char* label);

	// Width Button(label) will take, so a caller can centre a row of them.
	float ButtonWidth(const char* label);

	// Button with `icon` (HeadingIcon, below) before its label, inside its frame: LabelText's
	// 18px square and 1px lines at 1080p, 6px before the label, in the label's colour, its
	// drawing centred on the capitals. ButtonWidth(icon, label) is the room it takes.
	// Contract: the label is shown as is and is the ImGui ID.
	bool  Button(HeadingIcon icon, const char* label);
	float ButtonWidth(HeadingIcon icon, const char* label);

	// Button with an outfit's `icon` (RowIcon, below: its key, colour and badge) after its label,
	// inside its frame: LabelText's 18px square at 1080p in whole pixels, 6px after the label, in
	// the icon's colour, centred on the capitals; in Vanilla at 0.6 opacity while the label is
	// grey (neither hovered nor held), unless the button is disabled. No room for it when no icon
	// PNG is loaded. ButtonWidth(label, icon) is the room it takes.
	// Contract: the label is shown as is and is the ImGui ID.
	struct RowIcon;
	bool  Button(const char* label, const RowIcon& icon);
	float ButtonWidth(const char* label, const RowIcon& icon);

	// Height Button and HelpButton take: the frame height, in Vanilla in its larger font.
	float ButtonHeight();

	// Button with a greyed "(?)" after its label, inside its frame; `*hovered` tells the
	// caller to show the help. It is as wide as Button(label + " (?)").
	// Contract: the label is shown as is and is the ImGui ID.
	bool HelpButton(const char* label, bool* hovered);

	// A square-cornered list of rows between a rule above and a rule below. The rules and
	// the rows' fills span the content. In Modern the whole list keeps
	// to the content, its backdrop ending at the window's padding as the other
	// controls do; in Vanilla and Nordic the rows' click areas run on past the
	// window's padding to its edges (Vanilla's right one to its frame's band, so a
	// scrollbar stays off the band; in a table cell, only on the table's outer
	// sides, never into the gap between columns), and their text keeps that
	// padding as an indent. With `withinContent`, Vanilla's and Nordic's list keeps to the
	// content as Modern's does: for a list inside a box or a scroll area, short of the
	// window's edges. Used like
	// BeginChild / EndChild: always call EndList, before the next BeginList.
	// Rows go through TickRow, SelectRow, TextRow or RemovableRow. Vanilla and Nordic draw the game's scroll
	// bar (arrows at its ends, its track, a thumb in the style's grab colours) over ImGui's,
	// which still takes the clicks; without its textures, ImGui's own. In every skin the bar
	// is hidden until a wheel turn over the list, the mouse over the bar or a drag of its thumb
	// fades it in (0.2 s); it stays while the mouse is in the list and fades out (0.8 s) once
	// the mouse has been out of it for 0.1 s.
	// Contract: a table holding lists needs ImGuiTableFlags_NoClip, or its
	// columns clip the outer sides short of the window's edges (Vanilla, Nordic).
	bool BeginList(const char* id, float height, bool withinContent = false);
	void EndList();

	// Pixels on the back buffer: the padding between a list's rules and its
	// rows, and the gap between rows. The padding is the piece list's row gap
	// in every list; the gap is Modern's tight one, or the given one otherwise.
	float ListPaddingY();
	float ListRowGap(float fallback);

	// Columns of a header row and the tick rows under it: each column's left edge
	// in pixels from where a tick row's text starts, the first at 0 (RowIconRoom when the
	// rows have icons), ascending. A
	// cell's text ends, with an ellipsis, ColumnGap() short of the next column, and
	// the last column's at the row's right end.
	//
	// Room for a tick row's columns, from where its text starts to the list's
	// right end. Contract: called outside BeginList, at the list's indent.
	float ColumnsWidth();

	// Pixels on the back buffer between the end of one column's text and the next column.
	float ColumnGap();

	// The column labels over a list, in LabelText's font, colour and capitals, each lit
	// while hovered (the text colour); the label of
	// column `sorted` has a small arrow after it, pointing up unless
	// `descending`. A label starting with "##" is an unnamed column: its arrow alone, centred
	// on its x, or while unsorted the up arrow over the down one, 2px between their bases,
	// faded until hovered, with `unnamedTip` (if any) as its tooltip; its click area, centred on
	// its x and on the labels' line, is an outfit row icon's height (the body text's), which the
	// line does not grow for, and reaches on either side to where the next column starts.
	// Opens a field as LabelText does.
	// Returns the index of the column clicked, or -1. Faded and inert inside BeginDisabled.
	// Contract: right above BeginList, one label per column; the labels are shown
	// as is and are ImGui IDs.
	int HeaderRow(std::span<const char* const> labels, std::span<const float> columnX, int sorted, bool descending, const char* unnamedTip = nullptr);

	// A row the user ticks on and off, one text per column; returns true when
	// toggled. While ticked, Modern fills it in the palette's selected colour, full at the
	// row's centre, 0.6 of it at the left end and fading to nothing at the right end, with an
	// accent rule on its left edge, as Tailor 3.0 marks a selected row; Vanilla and Nordic
	// draw it like a SkyUI inventory row: the skin's equipped mark, and in Vanilla a bar in the
	// selected colour fading in from the left. Hovered: Modern's hover colour, graded as the ticked fill, Vanilla's soft
	// ellipse and NORDIC UI's selection line under the row in the hover colour.
	// With `icon`, the icon's texture is drawn where the row's text starts, centred on the row,
	// tinted; a key with no texture draws nothing.
	// With `marks`, their drawings follow the first cell's text in order, each 6px after the
	// one before it (the first after the text), 0.8 of the font size square, centred on the
	// capitals, each in its colour; a first cell too long for its column is cut short sooner
	// to leave them room. RowMarkHovered then tells which one the mouse is over.
	// Contract: inside BeginList, one cell per column; the cells are shown as is
	// and the first is the row's ImGui ID, so PushID around rows whose first cells
	// may repeat. Rows with icons start their first column at RowIconRoom.
	struct RowIcon
	{
		std::string_view key;                // an IconFile's key; "" for none
		std::uint32_t    rgb = 0;            // the white icon's tint, 0xRRGGBB
		HeadingIcon      line = {};          // OutfitRow only: this line drawing in the text colour, in place of `key`
		bool             textColor = false;  // TickRow, SelectRow, TextRow, RemovableRow, IconText: tinted with the text colour, not `rgb`
		bool             badge = false;      // OutfitRow, OutfitDragGhost, OutfitNameText, IconField: a layers mark (two stacked diamonds) over the icon's lower right corner
		std::uint32_t    nameRgb = 0;        // OutfitRow, OutfitDragGhost, OutfitNameText: the name in this colour, 0xRRGGBB; 0 for the text colour
		const char*      tooltip = nullptr;  // OutfitRow, OutfitNameText, IconField: shown while the mouse is over the icon, over the frame's other tooltips (ShowIconTooltip)
	};
	struct RowMark
	{
		HeadingIcon   icon = {};  // kNone for none; a mark in `marks` has one
		std::uint32_t rgb = 0;    // its colour, 0xRRGGBB
	};
	bool TickRow(std::span<const char* const> cells, std::span<const float> columnX, bool* ticked, const RowIcon& icon, std::span<const RowMark> marks);
	// TickRow with `mark` alone, or no mark when its icon is kNone.
	bool TickRow(std::span<const char* const> cells, std::span<const float> columnX, bool* ticked, const RowIcon& icon = {}, const RowMark& mark = {});

	// Whether the mouse is over the mark at index `mark` of the TickRow laid out last, also on
	// a row inside BeginDisabled, for the caller's tooltip; false for a row without it or under
	// a popup.
	bool RowMarkHovered(std::size_t mark = 0);

	// The whole text of what the row laid out last shows cut short, for the caller's tooltip;
	// nullptr when nothing is cut, or the row takes no tooltip now. A TickRow gives the cell
	// cut short whose column the mouse is in (the first one's from the row's left end), and
	// nothing over a mark; SelectRow and TextRow their label, cut by the list's edge;
	// RemovableRow its label, not over the ×; OutfitRow its name, not over a mark, while the
	// row is held, or with `rowTooltip` shown, which then starts with the name. A row takes a
	// tooltip under the mouse, also inside BeginDisabled, or while it shows the keyboard
	// focus, when a TickRow gives its first cell. With `afterDelay`, only once that has lasted
	// ImGui's short hover delay (ImGuiStyle::HoverDelayShort), for a tooltip of the text alone.
	// Contract: right after the row; the text is the string the row was given.
	const char* RowClippedText(bool afterDelay = false);

	// The name the row laid out last shows cut short, wherever the mouse or the focus is: a
	// TickRow's first cell, the label of SelectRow, TextRow or RemovableRow, OutfitRow's name;
	// nullptr when it is shown whole. For a row the keyboard reaches through an item of the
	// caller's laid over it (a greyed or read-only one), whose focus the row cannot see.
	// Contract: right after the row; the text is the string the row was given.
	const char* RowClippedName();

	// Pixels on the back buffer a tick row's icon takes left of its first column: the icon,
	// 0.8 of the row's height square, and a 6px gap; 0 when no icon texture loaded.
	float RowIconRoom();

	// A row of a single-choice list, SelectRowHeight tall, its text a little right of the
	// list's indent; returns true when clicked. A selected row is marked left of its text:
	// NORDIC UI's MCM page arrow in Vanilla and Nordic, Modern's accent rule on its left edge;
	// Modern also fills it as a ticked row, Vanilla lays the tick row's bar over it,
	// Nordic shows the arrow alone. A hovered row gets the tick row's hover fill.
	// With `icon`, as TextRow draws it: before the text, which starts RowIconRoom later.
	// Lay rows out ListRowGap apart, as the tick rows.
	// Contract: inside BeginList; the label is shown as is and is the row's
	// ImGui ID, so PushID around rows whose labels may repeat.
	bool  SelectRow(const char* label, bool selected, const RowIcon* icon = nullptr);
	float SelectRowHeight();

	// A read-only row laid out as SelectRow lays out its text, with no fill or
	// click, so a plain list lines up with a single-choice one beside it. With `icon`, its
	// texture is drawn first as TickRow draws it and the text starts RowIconRoom later, also
	// for a key with no texture, so the rows' text lines up.
	// Lay rows out ListRowGap apart.
	// Contract: inside BeginList.
	void TextRow(const char* label, const RowIcon* icon = nullptr);

	// A row the user can only remove, as tall as a tick row (the frame height), its icon and
	// text centred on it as a tick row's, the text ending in an ellipsis short of a × at the
	// row's right end, in a square of the row's height: greyed, lit while hovered. Returns true
	// when the × is pressed; a click on the rest of the row does nothing, and only the × takes
	// the keyboard focus. The row gets the tick row's hover fill while the mouse is over any of
	// it; `hovered` (if any) is set to the part under the mouse, for the caller's tooltips.
	// Lay rows out ListRowGap apart, as the tick rows.
	// Contract: inside BeginList; the label is shown as is and is the row's ImGui ID, so PushID
	// around rows whose labels may repeat.
	struct RemovableRowLook
	{
		bool           greyed = false;  // the icon and the text in the greyed text's colour
		const RowIcon* icon = nullptr;
	};
	enum class RemovableRowPart
	{
		kNone,
		kRow,    // the row, left of the ×
		kRemove  // the ×
	};
	bool RemovableRow(const char* label, const RemovableRowLook& look = {}, RemovableRowPart* hovered = nullptr);

	// A line of text after `icon`, drawn the text's height square (as an outfit row's icon) and
	// 6px before it, outside a list; one item, the icon included. The text starts that far in
	// also for a key with no texture, so lines under each other line up; at the cursor when no
	// icon texture loaded.
	void IconText(const char* text, const RowIcon& icon);

	// A mark left of a list heading's text, an 18px square in its grey centred on the text's
	// line, which moves the text right.
	enum class HeadingIcon
	{
		kNone = 0,
		kBackpack,     // a backpack
		kDressedForm,  // an outfit row's mark of the outfit worn now
		kBareForm,     // an outfit row's mark of the Default, the Dress tab's form
		kWardrobe,     // the Wardrobe tab's wardrobe
		kChest,        // the Collections tab's swatch fan (the chests it stood for gave the name)
		kStar,         // the Situations tab's star
		kPalette,      // the Appearance tab's palette
		kLightning,    // a lightning bolt, filled
		kHammer,       // a smith's hammer, filled
		kPeople,       // the Groups tab's two people, one behind the other
		kLayers,       // a layer outfit's badge, two diamonds one over the other, outlined
		kReload        // two arrows following each other round a circle
	};

	// A part of HeadingText's run subtitle or of HeadingRunText's line. With `icon` (a square as LabelText draws it) or
	// `rowIconKey` (an IconFile's key: in a subtitle sized and centred as `icon`, on HeadingRunText's line
	// as OutfitRow draws it) and 6px before it, the text is
	// a name, it and its icon in the palette's emphasis at 0.85; without either it is greyed text,
	// unless `isName` makes it a name with no icon.
	struct SubtitleRun
	{
		const char*      text;
		HeadingIcon      icon = HeadingIcon::kNone;
		std::string_view rowIconKey;
		bool             badge = false;          // with `rowIconKey`: RowIcon::badge over it
		std::uint32_t    rgb = 0;                // a name's text in this colour, 0xRRGGBB, in place of the emphasis; 0 for that
		const char*      iconTooltip = nullptr;  // with `rowIconKey`: RowIcon::tooltip over its icon
		bool             isName = false;         // a name though it has no icon
	};

	// HeadingText whose subtitle is `subtitle`'s parts in order, on one line: names that do not
	// fit are cut with an ellipsis, the first name first. Nordic centres the line.
	// Contract: the texts are shown as they are.
	void HeadingText(const char* text, std::span<const SubtitleRun> subtitle);

	// HeadingText whose own line is `title`'s parts, as that subtitle lays them out, in the
	// heading font, with no subtitle: a line icon about as tall as the capitals, a row icon of
	// the heading's text height, the parts that are no name in the text colour.
	// Contract: the texts are shown as they are.
	void HeadingRunText(std::span<const SubtitleRun> title);

	// A popup's title: one line in the heading font and the text colour, from the left in every
	// skin, with no rule or ornament; the item spacing below it.
	// Contract: the text is shown as it is.
	void PopupTitle(const char* text);

	// A line of body text made of `parts`, laid out as HeadingText's subtitle lays them out
	// (names and their icons in the palette's emphasis at 0.85, icons at the subtitle's size),
	// the parts that are no name in the text colour, from the left in every skin; with
	// `plainNames`, the names and their icons in the text colour too. It claims its whole
	// width, so a popup that fits its content grows to it.
	// Contract: the texts are shown as they are.
	void RunText(std::span<const SubtitleRun> parts, bool plainNames = false);

	// RunText wrapped as TextWrapped wraps (at the text wrap position pushed, else the content's
	// right edge), breaking only after a space or, in Chinese and Japanese, after a character
	// (kinsoku rules kept), so a name stays whole with its icon and the punctuation or particle
	// after it; a name wider than the line is cut with an ellipsis. It claims the
	// widest line's width.
	// Contract: the texts are shown as they are.
	void RunTextWrapped(std::span<const SubtitleRun> parts);

	// A part of RunLinks' text: a link, or what sits between links (a comma, a full stop); its
	// colour packed as ImGui's ImU32, 0 for the text colour. With `warning`, the run starts with
	// SituationHeadingLook's warning mark in the run's colour, which a line break never parts
	// from its text.
	struct LinkRun
	{
		const char* text;
		bool        link = true;
		unsigned    color = 0;
		bool        warning = false;
	};

	// Body text made of `runs`, wrapped at the text wrap position pushed, else to the content
	// width, as TextWrapped wraps it, each run
	// in its colour; a link run under the mouse is the one hovered, and with `lit` it is drawn
	// in LinkColor's lit colour and underlined. Returns the index of the link run clicked, or
	// -1; `hovered` (if any) gets the one hovered, or -1. Not reached by keyboard or
	// controller navigation, so whatever a click does needs another way in.
	// Contract: in the caller's ID scope (one per scope); the texts are shown as they are.
	int RunLinks(std::span<const LinkRun> runs, bool lit, int* hovered = nullptr);

	// HeadingText with `icon` before its own line, sized as HeadingRunText's line icons, in the
	// text colour, 6px before the text; Nordic centres the icon and the text together.
	void HeadingText(HeadingIcon icon, const char* text, const char* subtitle = nullptr);
	void HeadingText(HeadingIcon icon, const char* text, std::span<const SubtitleRun> subtitle);

	// HeadingText whose own line is a dropdown: `icon` as HeadingText draws it, `title`'s parts
	// as HeadingRunText draws them (names cut to keep the line in the window), then the skin's
	// dropdown arrow, lit while hovered or open; the line is one button,
	// reached by keyboard navigation too. The subtitle and Nordic's rule follow as HeadingText
	// draws them. Used like BeginCombo / EndCombo, always paired: fill the popup, which opens
	// under the line as a dropdown's, only when BeginHeadingDropdown returned true (DropdownRow,
	// each row given its own ID), then call EndHeadingDropdown with that result. The popup is
	// at least `rowsWidth` wide inside its padding (the widest DropdownRowWidth) and scrolls
	// rather than leave the screen.
	// Contract: the texts are shown as they are; `id` is the line's ImGui ID.
	bool BeginHeadingDropdown(const char* id, HeadingIcon icon, std::span<const SubtitleRun> title, const char* subtitle, float rowsWidth);
	bool BeginHeadingDropdown(const char* id, HeadingIcon icon, std::span<const SubtitleRun> title, std::span<const SubtitleRun> subtitle, float rowsWidth);
	// BeginHeadingDropdown whose subtitle is two lines, `secondLine` under `subtitle`, each laid
	// out as the one-line subtitle is. Both always take their room: an empty one is a blank
	// line, so what is under the heading stays where it is as a line comes and goes.
	bool BeginHeadingDropdown(const char* id, HeadingIcon icon, std::span<const SubtitleRun> title, std::span<const SubtitleRun> subtitle, std::span<const SubtitleRun> secondLine,
		float rowsWidth);
	void EndHeadingDropdown(bool open);

	// LabelText starting with `icon`, an 18px square in its grey, its drawing centred on the
	// capitals' height, and 6px.
	void LabelText(const char* text, HeadingIcon icon, bool opensField = true);

	// A heading inside a list: a TextRow in LabelText's font, greyed, in capitals (the piece
	// list's groups), with `icon` before the text and, 12px on, a list heading rule to 4px short
	// of the list's right end; with `plainRule`, a 1px line in the border colour in every skin,
	// for a caption that must not read as one of the list's own headings. ListHeadingHeight is
	// its height.
	// Contract: ListHeading inside BeginList.
	void  ListHeading(const char* text, HeadingIcon icon = HeadingIcon::kNone, bool plainRule = false);
	float ListHeadingHeight();

	// ListHeading (in capitals) with a greyed "(?)" after the text, the rule after the mark; returns
	// true while the mouse is over that mark alone, for the caller's tooltip.
	// Contract: inside BeginList.
	bool ListHeadingHelp(const char* text, HeadingIcon icon = HeadingIcon::kNone);

	// ListHeading with `link` at its right end, where the rule would end, in the small font and
	// LineLink's colours, centred on the heading's text; the rule stops 12px short of it. Its
	// click area runs from the link to the list's right end, the heading's height. Returns true
	// when clicked; `hovered` (if any) says whether it is hovered or has the keyboard focus.
	// ListHeadingHeight is its height too.
	// Contract: inside BeginList; `link` is shown as is and is the ImGui ID.
	bool ListHeadingLink(const char* text, HeadingIcon icon, const char* link, bool* hovered = nullptr);

	// Extra room under a field whose next line is a label (a dropdown, then a list's count
	// line), on top of the label's own SectionGap.
	void AfterFieldGap();

	// Where an outfit row's drag grip goes, if it has one: two columns of three dots, its name
	// 12px past them.
	enum class Grip
	{
		kNone,  // no grip, the icon where a tick row's text starts (the outfit lists)
		kLine,  // no grip, the text 22px in (the Situation List's line for the Default's items)
		kEdge,  // where the text after a fold chevron starts (Manage Situations' outfit list)
		kName,  // 14px in from the row's left edge (the Situation List, level with its headings' names)
		kFlush  // no grip, the icon where a list heading's text starts, no room for a select mark: for lists that never select a row
	};

	// A list heading rule (SituationHeading): in Vanilla and Nordic, SkyUI's MCM
	// header rule in ListHeading's grey, a knot at its left end and a double line on to its
	// closed right end, 0.7 times LabelText's font size tall; in Modern, or without its texture
	// or room for its two ends, a 1px line in the list's rule colour.

	// Which part of a SituationHeading was clicked.
	enum class HeadingClick
	{
		kNone,
		kSelect,  // left of the chevron
		kFold,    // the chevron, with its padding, to Edit
		kEdit,    // Edit, with its padding, to the list's right end
		kDice     // the die, with its padding, while it is a button (SituationHeadingLook::diceButton)
	};

	struct SituationHeadingLook
	{
		int         count = -1;                 // shown as "(count)" after the name; -1 for none
		bool        random = false;             // a die between the name and the count: the outfit is picked at random
		bool        diceButton = false;         // with `random`: the die is a button of its own, lit while hovered
		const char* diceTip = nullptr;          // with `random`: shown while the die is hovered, a button or not; null for none
		bool        open = true;                // the chevron points down; folded, right
		bool        foldable = true;            // it has rows to fold: the chevron and its click area show
		bool        selected = false;           // marked and filled as a selected SelectRow
		bool        dim = false;                // the name greyed
		HeadingIcon icon = HeadingIcon::kStar;  // the mark before the name: the situation star, another drawing, or kNone for none
		// The heading can be dragged from anywhere on it: while it is hovered or held, a grip's
		// dots take `icon`'s place, where the rows' dots under it are (Grip::kName). A click that
		// became a drag does nothing.
		bool grip = false;
		bool alert = false;  // the name in ErrorColor
		// The name's and the icon's colour, packed as ImGui's ImU32 (the style alpha applied);
		// 0 for the text colour. `alert` wins over it, it over `dim`.
		unsigned nameColor = 0;
		// A warning mark after the name and its count, in ErrorColor: a filled triangle with an
		// exclamation mark, a square 4px short of the name's line height. Its tooltip is the caller's:
		// `warningHovered` (if any) is set to whether the mark is hovered, or the part left of the
		// chevron has the keyboard focus.
		bool  warning = false;
		bool* warningHovered = nullptr;
		// Shown while the mouse is over the icon or the name, the heading's height tall, or while the
		// part left of the chevron has the keyboard focus and no warning mark shows; null for none.
		const char* nameTip = nullptr;
		// `nameHovered` (if any) is set to whether `nameTip` would show now (the die's tip wins),
		// so the caller can draw a tooltip of its own in its place.
		bool* nameHovered = nullptr;
	};

	// A situation's heading in Manage Situations' Situation List, SituationHeadingHeight tall:
	// `icon`, by default the situation star (the Situations tab's), a square 4px short of the name's
	// line height in the name's colour, its drawing centred on the name's line (HeadingIconCentre),
	// 14px in from its left edge (with kNone, the name starts there), level with the rows' grip dots under it
	// (Grip::kName), the select mark left of it; `name` 6px after the icon; its count
	// ItemInnerSpacing.x after it in the small font, greyed, then, while foldable, a chevron, greyed and
	// lit while hovered, then, 12px on, a list heading rule; 12px on, with `random`, a die, a square 4px
	// short of the name's line height, greyed and lit while hovered as a button, its square ending 8px
	// short of `Edit`; and `Edit` at the list's right end, in the small font, greyed and lit while
	// hovered. A hovered one left of the chevron gets the row's hover fill. With `grip`, `alert`,
	// `warning` and `nameTip`, as SituationHeadingLook says.
	// Contract: inside BeginList, laid out with no item spacing; PushID around each heading. With
	// `grip`, while a part of the heading is held it is the last item, so the caller opens the
	// heading's drag right after it (ImGui::BeginDragDropSource).
	HeadingClick SituationHeading(const char* name, const SituationHeadingLook& look);
	float        SituationHeadingHeight();

	// A see-through copy of the situation heading just drawn (one with an icon), shown while it
	// is dragged, as OutfitDragGhost copies an outfit row: the popup background with the grip's
	// dots in the icon's place and the name, no fills, marks, chevron, die, Edit or rule, held
	// where the heading was grabbed and following the mouse above every window.
	// Contract: right after the SituationHeading it copies (with `grip`), inside the
	// BeginDragDropSource opened on it with ImGuiDragDropFlags_SourceNoPreviewTooltip.
	void SituationDragGhost(const char* name);

	// One row of a dropdown's popup, filled and hovered as SelectRow is; returns true when
	// clicked, having toggled `*ticked`. `checkbox` makes it a row of a multi-choice dropdown:
	// Vanilla and Nordic draw the game's checkbox at the row's start (Modern, or a missing
	// texture, a check mark at its right end while ticked). Nordic marks a ticked row with the
	// select arrow left of all that, except beside the game's checkbox. With `icon`, an 18px
	// square in the label's colour and 6px come before the label. DropdownRowWidth is the
	// width it needs for `label` and `icon`.
	// Contract: in the popup; the label is shown as is and is the row's ImGui ID.
	bool  DropdownRow(const char* label, bool* ticked, bool checkbox, HeadingIcon icon = HeadingIcon::kNone);
	float DropdownRowWidth(const char* label, bool checkbox, HeadingIcon icon = HeadingIcon::kNone);

	// The marks at the right end of an outfit row's name line, in LabelText's grey, each
	// with a tooltip while the mouse is over it: a dressed form for the outfit the actor
	// wears now (`Current outfit`, and `Default Outfit` on a second line when it is their
	// Default too), else a bare form for their Default (`Default Outfit`); a star for one
	// chosen for a situation (`situations` is its tooltip, `For Town, Warm`; null for none); a
	// filled dot nearest the name, 7px across in a 21px square that takes the mouse too, in the
	// palette's good or caution colour (`dot`; `dotTooltip` is its tooltip,
	// null for none). `trailing` (null for none) is a text drawn there in the text colour in
	// place of the marks, its right end where theirs would be; with `trailingDim`, in the marks' grey.
	// `rowTooltip` (null for none) shows while the mouse is over the row but over none of its marks,
	// after the name and a blank line when the name is cut short.
	// `alpha` fades the row, times the current alpha; its tooltips stay unfaded. `chevron` (RowChevron)
	// puts a chevron after the marks at the row's right end, in their grey, lit while hovered and
	// never faded, its click area a square of the row's height at that end, an item of its own (it
	// takes the keyboard and controller focus) whose click sets `*chevronClicked` (null for none).
	enum class MarkDot : std::uint8_t
	{
		kNone,
		kGood,
		kCaution,
	};
	enum class RowChevron : std::uint8_t
	{
		kNone,   // no chevron and no room for one
		kRoom,   // no chevron, the marks where they are on rows with one
		kRight,  // pointing right
		kLeft    // pointing left
	};
	struct OutfitMarks
	{
		bool        current = false;
		bool        defaultOutfit = false;  // the actor's Default holds it
		const char* situations = nullptr;
		MarkDot     dot = MarkDot::kNone;
		const char* dotTooltip = nullptr;
		const char* trailing = nullptr;
		bool        trailingDim = false;
		const char* rowTooltip = nullptr;
		float       alpha = 1.0f;
		RowChevron  chevron = RowChevron::kNone;
		bool*       chevronClicked = nullptr;
	};

	// A row with the outfit's name, ending in an ellipsis short of `marks`, after its `icon`
	// (none for nullptr) tinted with its colour, a square of the text height, and 6px; an icon
	// whose PNG is missing draws the default one (LoadTextures' defaultIconKey). The text has 5px above and
	// below it, and a `striped` row (every other one) has the palette's stripe colour under its
	// fills. Where the icon starts, and the grip (two columns of dots in LabelText's grey at low
	// alpha) with it, go by `grip`; with a grip the icon starts 12px past its dots. Selected,
	// Vanilla marks it with the equipped mark of a ticked piece and Nordic with the select
	// arrow: without a grip in the equipped mark's column, as on a ticked piece, centred left of
	// the dots with Grip::kName, with Grip::kEdge in the dots' place, the dots hidden, shrunk to
	// leave 2px on either side.
	// OutfitRowHeight is its height, which holds the row gap: lay rows out with
	// no item spacing, so the stripes meet.
	// Contract: OutfitRow inside BeginList; the name is shown as is and is the row's ImGui
	// ID, so PushID around rows whose names may repeat. With a chevron the row is two items: the
	// one held, else the name's, is left as the last item, from its left to the row's right end,
	// hovered while either is, so the caller's drag source and drop target take the whole row.
	bool  OutfitRow(const char* name, bool selected, const OutfitMarks& marks, bool striped, Grip grip, const RowIcon* icon);
	float OutfitRowHeight();

	// Where HeaderRow's columns go over outfit rows with `grip`: the unnamed icon column
	// centred over the rows' icons, then Name where their names start.
	std::array<float, 2> OutfitColumns(Grip grip);

	// A grey line in an outfit row's place, such as an empty list's hint: OutfitRowHeight tall,
	// the text where OutfitRow puts the icon with `grip`, with no fill or click.
	// Contract: inside BeginList, laid out with no item spacing, as the outfit rows are.
	void HintRow(const char* text, Grip grip = Grip::kNone);

	// A see-through copy of the outfit row just drawn, shown while it is dragged: the popup
	// background with the grip's dots, the icon (none for nullptr) and the name, no fills or
	// marks in any skin, held where the row was grabbed and following the mouse above every window.
	// Contract: right after the OutfitRow it copies, inside that row's BeginDragDropSource opened
	// with ImGuiDragDropFlags_SourceNoPreviewTooltip, so its list is still the current window.
	void OutfitDragGhost(const char* name, Grip grip, const RowIcon* icon);

	// Whether the PNG of the IconFile key `key` is loaded, so the icon picker can offer it.
	bool HasOutfitIcon(std::string_view key);

	// A read-only outfit name, wrapped, after its `icon` as OutfitRow draws it and 6px; its
	// wrapped lines start under the name's first, not under the icon.
	void OutfitNameText(const char* name, const RowIcon& icon);

	// Manage Wardrobe's icon field: the outfit's `icon` as OutfitRow draws it, IconFieldWidth
	// wide (8px on either side) and as tall as a field, the whole of it filled in the hover
	// colour while hovered. Returns true when clicked. `id` is its ImGui ID. Not
	// `interactive`, the icon alone, never filled; it returns false.
	bool  IconField(const char* id, const RowIcon& icon, bool interactive = true);
	float IconFieldWidth();

	// One icon of the icon picker, an IconTileSide square: the icon as tall as a frame with
	// 6px around it, filled in the hover colour while hovered, and in the selected colour with
	// a rim while `selected`. Returns true when clicked. `id` is its ImGui ID.
	bool  IconTile(const char* id, const RowIcon& icon, bool selected);
	float IconTileSide();

	// A rectangle of colour `rgb` (0xRRGGBB), `width` by `height` less `padding` pixels on
	// each side, with a 1px rim in the text colour while hovered and a 2px one while
	// `selected`. The padding is part of its button, so swatches laid edge to edge show a gap
	// of twice the padding yet leave none for the mouse. Returns true when clicked; the caller
	// asks ImGui whether it is hovered. `id` is its ImGui ID.
	bool ColorSwatch(const char* id, std::uint32_t rgb, bool selected, float width, float height, float padding = 0.0f);

	// A checkbox; returns true when toggled. Vanilla and Nordic draw the game's
	// settings checkbox (ImGui's own when its texture is missing), Modern a
	// square as tall as the text with a thin frame and tick. Faded and inert
	// inside BeginDisabled, like ImGui::Checkbox.
	// Contract: the label is shown as is, so it must not use "##" IDs.
	bool Checkbox(const char* label, bool* value);

	// A radio button; returns true when pressed, and the caller selects it.
	// Vanilla and Nordic draw it as their checkbox, Modern as ImGui's own the
	// size of its checkbox (a missing texture: ImGui's own).
	// Contract: the label is shown as is, so it must not use "##" IDs.
	bool RadioButton(const char* label, bool active);

	// How a field's frame or rule stands out: kHighlighted draws it in the
	// skin's accent (the tick's colour) while the field narrows a list; kError
	// draws it and the text in ErrorColor.
	enum class FieldLook
	{
		kNormal,
		kHighlighted,
		kError
	};

	enum class FieldShape
	{
		kBoxed,       // the skin's frame in Modern; Vanilla and Nordic draw it kUnderlined, a text field with a pen at its right end
		kUnderlined,  // no frame: one rule under the text, coloured as the frame would be; filled only while highlighted
		kBare         // no fill, frame or rule, and as tall as the text
	};

	// A mark drawn left of a field's text, which moves the text right.
	enum class FieldIcon
	{
		kNone,
		kSearch,  // a magnifying glass
		kFilter,  // a funnel
		kAdd      // LabelLink's plus in a filled square, for a dropdown that adds what is chosen
	};

	struct FieldStyle
	{
		FieldLook  look = FieldLook::kNormal;
		FieldShape shape = FieldShape::kBoxed;
		FieldIcon  icon = FieldIcon::kNone;
		bool       previewIsHint = false;  // dropdowns: the preview is greyed, as an empty text field's hint
		bool       alignRight = false;     // dropdowns: the preview's text ends 6px short of the arrow
		bool       filled = false;         // dropdowns: Vanilla's and Nordic's underlined field has the palette's stripe colour behind it, and the frame padding left of its text and right of its arrow
	};

	// Height of a field of this style in the current font (pixels on the back buffer).
	float FieldHeight(const FieldStyle& style);

	// ImGui::InputText drawn in `style`. `flags` are ImGuiInputTextFlags.
	// `hint` is shown faded inside the empty field.
	bool InputText(const char* id, char* buffer, std::size_t size, int flags, const char* hint = nullptr, const FieldStyle& style = {});

	// The red of error text and fields, packed as ImGui's ImU32.
	unsigned ErrorColor();

	// The green of what is met now (a condition), packed as ImGui's ImU32.
	unsigned PositiveColor();

	// A dropdown, used like ImGui::BeginCombo / EndCombo but always paired:
	// fill the popup only when BeginCombo returned true, then call EndCombo
	// with that result, the preview and the same style; EndCombo draws the
	// preview. Every skin gives the popup its own padding. Modern replaces
	// ImGui's arrow with a small chevron in the accent; Vanilla and Nordic replace it
	// with the game's diamond stepper arrow, grey and white while hovered or open,
	// or keep ImGui's when its texture is missing, and draw the popup's border fainter.
	// The popup's scroll bar is BeginList's, with its fade. `flags` are ImGuiComboFlags.
	bool BeginCombo(const char* id, int flags, const FieldStyle& style = {});
	void EndCombo(bool open, const char* preview, const FieldStyle& style = {});

	// Width a dropdown of this style needs to show `preview` whole, in the current font.
	float ComboWidth(const char* preview, const FieldStyle& style);

	// Width a dropdown of this style needs to show `label` whole both as its preview and as a
	// single-choice row of its popup (DropdownRow, inside the popup's padding), in the current font.
	float DropdownWidth(const char* label, const FieldStyle& style);

	// A square button `side` pixels across drawn as a cross, grey until
	// hovered; returns true when clicked. Faded and inert inside BeginDisabled.
	// Lay it over the right end of a field submitted with
	// ImGui::SetNextItemAllowOverlap, or beside one, as tall as the field.
	bool ClearButton(const char* id, float side);

	// One tab of a row of text-only tabs: its label in the current font (the heading font
	// between BeginHeadingTabs and EndHeadingTabs), in full colour while selected or hovered and
	// half transparent otherwise. Returns true when clicked. Faded
	// and inert inside BeginDisabled.
	// Contract: the label is shown as is and is the ImGui ID.
	bool TextTab(const char* label, bool selected);

	// The tab column's icons, drawn in lines, so they scale with the resolution and take
	// the skin's colours.
	enum class TabIcon
	{
		kDress,       // a bare dress form: a padded torso on a stand
		kWardrobe,    // a wardrobe: a double arched cornice over two doors and a drawer, on short legs
		kSituations,  // the star, point down, that marks an outfit chosen for a situation (OutfitMarks)
		kGroups,      // two people, heads and shoulders, one behind the other
		kChests,      // a swatch fan: three strips pinned at the lower left, one upright, one leaning, one lying
		kAppearance   // a painter's palette
	};

	// One tab of the column at the window's left edge, a square: the icon in the text colour
	// on the selected row's fill while selected (its corners rounded 2px), else in LabelText's
	// grey and lit while hovered (the text colour), with
	// `name` as a tooltip. Returns true when clicked. Faded and
	// inert inside BeginDisabled.
	// Contract: `name` is the ImGui ID.
	bool Tab(TabIcon icon, const char* name, bool selected);

	// From the content's left edge, where the tabs start, to where the page beside them
	// starts: the tabs, a gap, the rule and the window's padding.
	float TabColumnWidth();

	// Where the tabs go, in pixels from the content's top-left corner: each tab's left edge,
	// so it is centred between the window's left edge (Vanilla: its frame's band) and the
	// rule (negative, into the window's padding), and the first tab's top (Nordic: below the
	// corner knot).
	float TabOffsetX();
	float TabTopGap();

	// The rule between the tab column, whose tabs start at `left`, and the page, from `top`
	// to `bottom` (screen pixels; Vanilla stops it 2px short of its frame's band at both
	// ends): Modern's 1px rule colour, Vanilla's 2px rule, NORDIC UI's level-up rope (1px of
	// its rule colour without the texture).
	void TabRule(float left, float top, float bottom);

	// A faint 1px vertical rule centred on `x` between two columns, 4px short of `top` and
	// `bottom` (screen pixels): the rule colour at half its alpha in Vanilla and Nordic; nothing
	// in Modern.
	void ColumnRule(float x, float top, float bottom);

	// The body font at a smaller size, for controls that sit beside others
	// (the outfit browser's). Pair them in the same window: ImGui checks that a
	// window ends with the font stack it began with.
	void PushSmallFont();
	void PopSmallFont();

	// The window's tooltips, in the body font at its size whatever font is pushed where they
	// are asked for: Tooltip shows `text` as is; BeginTooltip / EndTooltip wrap a tooltip the
	// caller fills.
	// Contract: every tooltip of the window goes through these, so they all look alike.
	void Tooltip(const char* text);
	void BeginTooltip();
	void EndTooltip();

	// The tooltip of the outfit icon the mouse is over this frame (RowIcon::tooltip,
	// SubtitleRun::iconTooltip), in place of every other tooltip of the frame; nothing when it is
	// over none.
	// Contract: once a frame, after everything that may ask for a tooltip; the noted text must
	// live until then.
	void ShowIconTooltip();

	// The padding of tooltips: Vanilla's keep the square skins' while its windows pad wider
	// for the corner knots, which tooltips do not draw; the other skins keep the style's. Push
	// just before a tooltip begins (ImGui reads the padding as it begins) and pop right after.
	// The tooltips above do this themselves.
	void PushPopupPadding();
	void PopPopupPadding();

	// A modal window as the main window looks: its padding, and in Vanilla and Nordic no ImGui
	// border, since DecorateWindow(true) draws the frame or the ornaments. Push just before
	// BeginPopupModal and pop right after.
	void PushModalStyle();
	void PopModalStyle();

	// A borderless area without a background, as tall as its content up to `maxHeight` (pixels
	// on the back buffer), scrolling past it with the skin's scroll bar, which fades as a list's
	// does (BeginList). Its content is as wide as the window's; the bar goes past it, into the
	// window's right padding, so an auto-resizing window around it needs its width fixed
	// (SetNextWindowSizeConstraints) or it grows by the bar at every frame. Used like
	// BeginChild / EndChild: always call EndScrollArea. Not nested.
	bool BeginScrollArea(const char* id, float maxHeight);
	void EndScrollArea();
}
