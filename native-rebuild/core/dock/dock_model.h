#pragma once
#include "core/organizer/organizer_model.h"
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace lume::dock {
// The control center at the Dock's right end (Kind::SystemTray), shown while
// Preferences::controlCenter is on. Paired with systemTrayAvailable in ui/dock.js.
inline constexpr bool SystemTrayAvailable = true;
inline constexpr std::size_t MaxPinned = 32, MaxAdded = 200, MaxOrder = 1000,
                                 MaxPreferencesBytes = 512 * 1024, MaxCollections = 32;
inline constexpr int Columns = 7, Rows = 3, PageSize = Columns * Rows;

// Paths are normalized UTF-8 local paths (organizer::NormalizeLocalPath).
// Appearance values are integer DIPs/percentages so the settings page can
// adjust them one unit at a time.
inline constexpr int MinIconScale = 50, MaxIconScale = 120, DefaultIconScale = 100;
inline constexpr int DefaultAnimationDurationMs = 400;
inline constexpr int DefaultReflectionRatio = 50, DefaultReflectionTransparency = 50;
inline constexpr int MinPosition = 0, MaxPosition = 100, DefaultPosition = 50;
inline constexpr int MinBottomOffset = 0, MaxBottomOffset = 160, DefaultBottomOffset = 0;
inline constexpr int MinIconSpacing = 4, MaxIconSpacing = 24, DefaultIconSpacing = 10;
inline constexpr int MinLaunchpadScale=60,MaxLaunchpadScale=140,DefaultLaunchpadScale=100;
inline constexpr int MinLaunchpadIconScale=50,MaxLaunchpadIconScale=120,DefaultLaunchpadIconScale=100;
inline constexpr int MinHoverMagnification=100,MaxHoverMagnification=150,DefaultHoverMagnification=150;
inline constexpr int MinHoverRange=100,MaxHoverRange=280,DefaultHoverRange=280;
inline constexpr const char* DefaultIconTheme="glyph";
inline constexpr const char* ClassicIconTheme="lume";
inline constexpr int MinRunningIndicatorSize=60,MaxRunningIndicatorSize=160,DefaultRunningIndicatorSize=100;
inline constexpr int MinRunningIndicatorOffset=0,MaxRunningIndicatorOffset=12,DefaultRunningIndicatorOffset=0;
inline constexpr int MinLabelFontSize=10,MaxLabelFontSize=18,DefaultLabelFontSize=12;
inline constexpr int MaxLabelColor=0xFFFFFF,DefaultLabelTextColor=0xFFFFFF,DefaultLabelBackgroundColor=0x1C1C1E;
inline constexpr int MinLabelBackgroundOpacity=0,MaxLabelBackgroundOpacity=100,DefaultLabelBackgroundOpacity=72;
inline constexpr int MinLabelCornerRadius=0,MaxLabelCornerRadius=16,DefaultLabelCornerRadius=8;
inline constexpr unsigned DefaultSummonShortcutCode=2093; // Win+Insert
inline constexpr int PositionCenter=0,PositionLeft=1,PositionRight=2;
enum class Edge { Bottom, Top, Left, Right };
enum class SummonMode { Shortcut, Edge };
enum class RunningIndicatorStyle { Dot, Pill, Glow };
enum class PerformanceMode { Quality, Balanced, PowerSaving };
constexpr const char* SummonModeName(SummonMode mode) {
    return mode == SummonMode::Edge ? "edge" : "shortcut";
}
constexpr const char* RunningIndicatorStyleName(RunningIndicatorStyle style) {
    return style == RunningIndicatorStyle::Pill ? "pill" : style == RunningIndicatorStyle::Glow ? "glow" : "dot";
}
constexpr const char* PerformanceModeName(PerformanceMode mode) {
    return mode == PerformanceMode::Balanced ? "balanced" : mode == PerformanceMode::PowerSaving ? "power-saving" : "quality";
}
constexpr bool Vertical(Edge edge) { return edge == Edge::Left || edge == Edge::Right; }
constexpr bool ValidEdge(Edge edge) { return edge >= Edge::Bottom && edge <= Edge::Right; }
inline constexpr const char* EdgeName(Edge edge) {
    switch (edge) {
    case Edge::Top: return "top";
    case Edge::Left: return "left";
    case Edge::Right: return "right";
    default: return "bottom";
    }
}
inline constexpr int MinPositionOffset=0,MaxPositionOffset=50,DefaultPositionOffset=0;
bool ValidPosition(int);
bool ValidPositionMode(int);
bool ValidPositionOffset(int);
bool ValidBottomOffset(int);
bool ValidIconSpacing(int);
bool ValidSummonShortcut(unsigned) noexcept;
bool ValidLumePosition(int, std::size_t pinnedCount);
struct Collection {
    std::string id, title;
    std::vector<std::string> paths;  // normalized local paths; hidden from the flat launchpad
};
struct Preferences {
    bool enabled = false;
    bool frosted = false;
    bool acrylic = false;
    bool transparent = false;  // no material: a fully transparent bar ("无")
    bool reflection = false;   // mirrored icons below the row
    int reflectionRatio = DefaultReflectionRatio;
    int reflectionTransparency = DefaultReflectionTransparency;
    bool systemTray = false;   // retired status strip; kept only so old files round-trip
    bool controlCenter = true; // Lume control center at the right edge
    bool showNotificationArea = true;
    bool showRunning = true;   // separate running-app section; pinned running state is retained
    bool runningPreview = false;
    bool showRunningIndicator = true;
    RunningIndicatorStyle runningIndicatorStyle = RunningIndicatorStyle::Dot;
    int runningIndicatorSize = DefaultRunningIndicatorSize;
    int runningIndicatorOffset = DefaultRunningIndicatorOffset;
    bool showLabels = true;
    int labelFontSize = DefaultLabelFontSize;
    int labelTextColor = DefaultLabelTextColor;
    int labelBackgroundColor = DefaultLabelBackgroundColor;
    int labelBackgroundOpacity = DefaultLabelBackgroundOpacity;
    int labelCornerRadius = DefaultLabelCornerRadius;
    bool animation = false, animateRestore = true, animateLaunch = true, animateClose = true;
    int animationDuration = DefaultAnimationDurationMs;
    bool doubleClickLaunch = false;
    bool fullContextMenu = false;
    PerformanceMode performanceMode = PerformanceMode::Quality;
    bool showStartMenu = true;
    bool launchpadEnabled = true;
    Edge edge = Edge::Bottom;
    int screen = -1;
    std::string screenIdentity;
    bool summonEnabled = false;
    SummonMode summonMode = SummonMode::Shortcut;
    unsigned summonShortcutCode = DefaultSummonShortcutCode;
    int iconScale = DefaultIconScale;
    int hoverMagnification = DefaultHoverMagnification; // peak icon scale in percent
    int hoverRange = DefaultHoverRange;                 // reach in percent of one icon slot
    std::string iconTheme = DefaultIconTheme;
    int position = DefaultPosition;  // horizontal percentage of available desktop space
    int positionMode = PositionCenter; // center, left or right
    int positionOffset = DefaultPositionOffset; // percentage of the half-width toward center
    int bottomOffset = DefaultBottomOffset;  // extra distance above the default bottom margin, in DIPs
    int iconSpacing = DefaultIconSpacing;  // DIPs before iconScale is applied
    int launchpadScale=DefaultLaunchpadScale;
    int launchpadIconScale=DefaultLaunchpadIconScale;
    bool launchpadMaximized = false;      // the launchpad fills the work area above the Dock
    bool launchpadReflowAnimation = true; // other tiles ease aside while dragging
    bool launchpadAutoClassify = true;    // sort unseen launchpad items into the user's existing collections
    bool lumeVisible = true;              // whether the Lume manager icon is shown
    int lumePosition = 0;                 // insertion slot among pinned items (0 = first)
    std::vector<std::string> pinned;  // Dock order around the optional Lume item.
    std::vector<std::string> added;   // Launchpad items besides the desktop.
    std::vector<std::string> order;   // Launchpad arrangement; unlisted items follow by name.
    std::vector<std::string> removed; // Desktop paths the user removed from the launchpad.
    std::vector<std::string> autoClassified; // paths already considered; manual removals are never re-added
    std::vector<Collection> collections;  // launchpad folders; their paths are hidden from the flat grid
    std::vector<std::string> dockCollections;  // collection ids, immediately after the launchpad
};
using TextKey = organizer::TextKey;
bool Valid(const Preferences&, const TextKey& pathKey);
bool Encode(const Preferences&, std::string& output);
bool Decode(const std::string& input, Preferences& output, const TextKey& pathKey);

struct Entry {
    std::string path, name;
    bool added = false;
    bool collection = false;
    std::string collectionId;
    std::vector<std::string> previewPaths;  // Display only: first four members in saved order.
};
std::string EntryName(std::string_view normalizedPath);
std::string CollectionKey(std::string_view id);
bool IsCollectionKey(std::string_view value);
const Collection* FindCollection(const Preferences&, std::string_view id);
// Desktop and user-added paths merged, de-duplicated by path key and ordered
// by display name; an added path that is also on the desktop stays "added".
// Paths contained in a collection are replaced by one collection entry.
std::vector<Entry> LaunchpadItems(const std::vector<std::string>& desktop, const std::vector<std::string>& added,
                                  const std::vector<std::string>& order, const TextKey& pathKey, const TextKey& searchKey,
                                  const std::vector<Collection>& collections = {},
                                  const std::vector<std::string>& removed = {});
// Current contents of one collection, in stored order.
std::vector<Entry> CollectionItems(const Collection&, const TextKey& pathKey);
// Add only launchpad items that have never been classified before. Existing
// manually curated collections are reused by title and never overwritten.
bool AutoClassify(Preferences&, const std::vector<std::string>& desktop, const TextKey& pathKey);
// The arrangement after moving items[from] to index `to` (paths, at most MaxOrder).
std::vector<std::string> Moved(const std::vector<Entry>& items, std::size_t from, std::size_t to);
// Every whitespace-separated term must occur in the name (NFKC lowercase keys).
std::vector<Entry> Filter(const std::vector<Entry>&, std::string_view query, const TextKey& searchKey);
int PageCount(std::size_t items);
std::vector<Entry> PageItems(const std::vector<Entry>&, int page);

enum class Kind { Launchpad, Lume, Pinned, Running, Separator, Collection, Window, SystemTray, StartMenu, NotificationArea };
struct RunningApp {
    std::string executable, name;
    bool asWindows = false;  // shown as its window thumbnails instead of a running icon
    std::uint64_t frontWindow = 0;
    std::vector<std::uint64_t> windows;
};
// A program window shown at the end of the Dock as a live thumbnail: every
// window of a program that is not pinned, and minimized windows of pinned ones.
struct ProgramWindow {
    std::string executable, title;
    std::uint64_t handle = 0;
    bool minimized = false;
};
struct Item {
    Kind kind = Kind::Pinned;
    std::string path, name;
    bool running = false;
    // Pinned items carry their index in Preferences::pinned. The Lume item
    // carries its insertion slot among those pinned items. This keeps
    // activation and drag commits independent of the visible item index.
    std::size_t orderIndex = static_cast<std::size_t>(-1);
    std::vector<std::string> previewPaths;
    std::uint64_t window = 0;  // Window item or representative window in running-app preview mode.
    std::string target;        // the program a pinned shortcut starts; empty when path is the program
    // Pinned: a running program from the pinned program's install folder that
    // stands for it (a launcher whose UI runs as another executable).
    std::string runningProgram;
    std::vector<std::uint64_t> animationWindows;
    std::vector<std::string> collectionPrograms;  // resolved targets, including apps that have not started yet
};
// Items the user can drag to a new place, and drag off the Dock to remove.
bool Movable(const Item&);
bool Removable(const Item&);
// Stable identity of an item across rebuilds, for its animation state.
// Several minimized windows can share one program.
std::string MotionKey(const Item&);
// Program windows follow everything else, after a separator, in the order given.
// Moves the control center back to the right end after windows were appended.
void KeepControlCenterLast(std::vector<Item>& items);
void AppendWindows(std::vector<Item>&, const std::vector<ProgramWindow>&);
// targets[i] is pinned[i] with a shortcut resolved to its program (or the
// pinned path itself). Running programs follow a separator in first-seen order
// when showRunning is on; pinned running dots and activation targets are always kept.
std::vector<Item> DockItems(const std::vector<std::string>& pinned, const std::vector<std::string>& targets,
                            const std::vector<RunningApp>& running, const TextKey& pathKey,
                            bool lumeVisible = true, int lumePosition = 0,
                            std::string_view lumePath = {}, bool systemTray = false, bool showRunning = true,
                            bool runningPreview = false);
std::vector<Item> DockItemsFor(const Preferences&, const std::vector<std::string>& targets,
                            const std::vector<RunningApp>& running, const TextKey& pathKey,
                            std::string_view lumePath = {}, bool managerOpen = false,
                            const std::map<std::string, std::vector<std::string>>& collectionTargets = {});

enum class Change { Invalid, Unchanged, Changed, Limit };
Change Pin(Preferences&, std::string_view path, const TextKey& pathKey);
Change Unpin(Preferences&, std::string_view path, const TextKey& pathKey);
bool IsPinned(const Preferences&, std::string_view path, const TextKey& pathKey);
Change Add(Preferences&, const std::vector<std::string>& paths, const TextKey& pathKey);
Change RemoveAdded(Preferences&, std::string_view path, const TextKey& pathKey);
// Removes an item from the flat launchpad: drops it from `added` and, when it
// is on the desktop, hides it there (the file itself is untouched). Adding the
// path again shows it once more.
Change RemoveFromLaunchpad(Preferences&, std::string_view path, const std::vector<std::string>& desktop,
                           const TextKey& pathKey);
Change MovePinned(Preferences&, std::size_t from, std::size_t to);
// Pins at `index` (clamped), or moves an already pinned path there.
Change PinAt(Preferences&, std::string_view path, std::size_t index, const TextKey& pathKey);
Change Arrange(Preferences&, std::vector<std::string> order, const TextKey& pathKey);
Change CreateCollection(Preferences&, std::string id, std::string title);
Change RenameCollection(Preferences&, std::string_view id, std::string_view title);
// Removes only the collection; its paths stay alive in `added` and become
// visible in the flat launchpad again.
Change DeleteCollection(Preferences&, std::string_view id);
Change AddToCollection(Preferences&, std::string_view id, const std::vector<std::string>& paths, const TextKey& pathKey);
Change RemoveFromCollection(Preferences&, std::string_view id, std::string_view path, const TextKey& pathKey);
Change ArrangeCollection(Preferences&, std::string_view id, std::vector<std::string> paths, const TextKey& pathKey);
Change PinCollection(Preferences&, std::string_view id, const TextKey& pathKey);
// Transactional moves: failure leaves both the group and pinned list intact.
Change MoveToDockCollection(Preferences&, std::string_view id, const std::vector<std::string>& paths, const TextKey& pathKey);
Change MoveFromDockCollection(Preferences&, std::string_view id, std::string_view path,
                              std::size_t slot, const TextKey& pathKey);
}  // namespace lume::dock
