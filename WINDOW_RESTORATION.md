# Window restoration

## 1. How it works

**Identify the window.** The decoration reads Qt properties from its parent,
the KWin window. A SHA-256 key combines the application's `desktopFileName`
(falling back to `resourceClass`) and Wayland tag. Window titles
and window roles are not used. Windows of the same application without distinct
tags share the same state.

**Save the state.** KConfig stores JSON in
`$XDG_STATE_HOME/material-window-staterc` (normally
`~/.local/state/material-window-staterc`). Each window key has separate entries
for display and virtual-desktop configurations. The configuration hash includes
screen identity, geometry and scale, plus desktop UUIDs and grid dimensions.
The current desktop and desktop names do not affect it.

State is written synchronously when a window closes and before configuration
changes relocate windows. Configuration snapshots collect all window states
before synchronizing the file once. Signals maintain the necessary information in memory;
there is no polling or disk write on every movement.

**Restore the state.** The controller reads the matching entry and calls the
Material KWin script (`material-tiling`) synchronously inside KWin's JavaScript engine.
When desktop restoration is enabled, membership is prepared before mapping.
Placement is restored when the window becomes ready for painting, before
rendering resumes. A controller attached to an already visible
window tracks its state without restoring or minimizing it. Disabling restoration
saves the current state before removing the controller. If the script is
unavailable when tracking an existing tiled window, its saved state is protected
until a new user placement permits saving it.
If the script is unavailable, bounded retries run for about five seconds.
Availability after the first frame can still cause a visible repositioning.
An App ID supplied late is handled at the first frame; identity changes do not
restart early preparation. After opening, the application/tag identity is treated
as stable.

When disabled, restoration controllers are not created. Disabling the feature
removes existing controllers after cancelling pending restoration. Topology
monitoring stops when no active controllers remain. Enabling **Remember Window
Positions** in KWin Scripts automatically suspends this feature, including existing
controllers, and disables its KCM controls. Detection uses
`kwinrc` → `Plugins` → `rememberwindowpositionsEnabled` and follows settings
changes without polling. The saved preference is preserved and takes effect again
when that script is disabled.

## 2. Current restoration policies

- **Eligibility:** experimental, enabled by default, and configurable in the KCM's
  Window Management tab. Requires the Material KWin script installed with the
  decoration. Applies
  to normal, non-transient Wayland windows that use this decoration; excludes
  X11/XWayland windows, dialogs and popups. On X11, the KCM tab is hidden and
  restoration initialization returns before accessing the decoration parent.
  Per-window exceptions can disable it
  through normal decoration settings updates; App ID changes are not monitored.
- **Restored data:** position. KWin tiling is never restored (MyGOterial has no
  tiling features; use a tiling script such as MouseTiler): a window closed while
  snapped reopens floating with its known normal size. Its position comes
  from KWin: normal-size recovery preserves the initial center where possible,
  rather than restoring the tile corner or applying our collision cascade.
  Position is adjusted to keep the center on the selected screen; oversized
  windows retain their size and may extend beyond the screen or work area.
  Screen and virtual-desktop preferences still apply. App-requested
  fullscreen, maximization and tiling still take precedence.
  The screen and desktop options are independent:
  **Remember the screen where the window was last closed** is on by default;
  when off, placement uses the screen KWin chose for the new window.
  **Remember the virtual desktop where the window was last closed** is off by
  default; when on, it restores membership (including all desktops), switches
  to a destination desktop and activates the window. Otherwise, membership and
  focus are left to KWin. For multiple saved desktops, the current one is used
  if included, otherwise the first available saved desktop. Sticky windows do
  not require a desktop switch.
- **Sizes and modes:** floating sizes belong to the application. For tiled
  windows, the known normal size remains saved as tile metadata, allowing
  reopening floating at that size. A new floating sibling can recover that size if
  its initial dimensions match a live tiled sibling and the normal size is
  unambiguous. App-requested maximization and fullscreen take precedence;
  maximized, fullscreen and minimized states are not persisted.
- **Placement:** positions are translated relative to the saved screen origin
  and constrained to the available work area. Oversized windows keep their size;
  placement may extend outside the work area to keep their center on the selected
  screen rather than transferring them to an adjacent screen. Floating window positions are
  considered overlapping when their horizontal and vertical offsets are both
  less than the title-bar height. Windows cascade by 1.25 times that height,
  with a 30-pixel height fallback when unavailable.
  Collision checks consider matching screen, desktop and activity contexts. The
  **Let KWin place additional windows of the same application** option (on by
  default) bypasses restoration when another normal, non-transient window of the
  same application is already open, including on another screen or desktop or
  when minimized. This comparison uses App ID (falling back to resource class),
  independently of Wayland tags. Position, screen, desktop and tiling are then
  left to KWin. Inherited tile sizes are still corrected using a matching live
  sibling's normal size, keeping KWin's position unless a small adjustment is
  needed to stay on the same screen. The first window still uses saved
  restoration. The additional window's placement is tracked and saved normally.
- **Disconnected screens:** automatic relocation to a remaining screen preserves
  the old configuration's placement. An interactive move or resize afterwards
  also updates the preceding configuration at closure or the next configuration
  change, provided the destination screen existed there. Reconnecting the
  original layout then uses that deliberate placement. Automatic geometry
  changes and activation alone do not count as user intervention.
- **Shared identity and failures:** normally, the last closed window supplies
  the shared state. A failed restoration protects pre-existing data, including
  a tile that could not be restored. Interactive movement/resizing cancels
  pending restoration and permits saving the user's placement.
- **Configuration changes during startup:** restoration reloads the matching
  state, using the current desktop as fallback.
- **Desktop identity:** deleted and recreated desktops receive new UUIDs and
  therefore form a different configuration, even with identical names.

When desktop restoration is enabled, a temporary minimization guard prevents
initial activation from moving an off-desktop window to the current desktop. Removing it can lose a concurrent
application minimize request; the accessible API cannot distinguish the two.
