# Changelog

Notable HolyScreen changes are documented here. The project follows Semantic
Versioning.

## [Unreleased]

- Added authenticated local-network transfer of a selected service playlist
  and its song/text presentations between HolyScreen computers. Media files
  stay local; imported Bible references do not include translation text.

## [1.4.0] - 2026-09-01

- Improved large media-library responsiveness with a persistent catalog cache,
  background folder indexing, a single traversal shared with filesystem
  watchers, lazy thumbnail cache lookups and per-media-type filtering.
- Added an explicit magnifier search button and Enter confirmation so expensive
  local and online searches are no longer restarted on every typed character.
- Ensured that double-clicking a playlist item starts its playback immediately,
  with a Qt Quick regression test for the interaction.
- Added discoverable Bible translation comparison and Bible-history controls;
  the history view lists previously presented passages and can present them again.

## [1.3.0] - 2026-08-30

- Improved media playback controls: pressing Play after Stop now restarts the
  playlist from its first item, the timeline shows elapsed and remaining time,
  changing or muting the volume displays its percentage, and inactive player
  buttons no longer retain a focus outline after mouse clicks.
- Added a dedicated lyrics panel in the operator workspace, with direct
  double-click presentation and quick navigation between lyrics and the Bible.
- Expanded favorites with media thumbnails and persistent Bible verse
  favorites that can be presented directly from the top bar.
- Added independent Bible and lyrics themes with background images, typography,
  alignment, spacing, margins, outline and shadow settings.
- Made Bible navigation use the full operator window and added side-by-side
  comparison of a passage across every imported translation, including direct
  presentation from the comparison window.
- Hardened update package verification by rejecting malformed SHA-256 digests
  before a downloaded installer can be accepted.

## [1.2.1] - 2026-08-29

- Added verified in-app installation for Windows updates. After downloading an
  official NSIS package, **Install now** rechecks its size and SHA-256, starts
  the installer silently, closes HolyScreen through its normal shutdown path
  and relaunches the updated application when installation finishes. **Show
  file** remains available as a recovery path.
- Fixed a Windows FFmpeg crash while generating media thumbnails by deferring
  player teardown until the frame and metadata callbacks have returned.

## [1.2.0] - 2026-08-28

- Added online lyrics search to the existing Library workflow. Saved local
  songs remain first and LRCLIB results appear below them after a debounced
  search, with direct background saving that does not change the current
  presentation.
- Added a dedicated online lyrics editor for reviewing title, artist and lyrics
  before saving. Lyrics with common section markers are preserved, while plain
  results are split into presentation-ready verses automatically.
- Added an optional Vagalume fallback when LRCLIB has no usable result. Its API
  key is kept in the operating system secret store, and provider requests use
  HTTPS, timeouts, response-size limits, rate-limit reporting and a short-lived
  cache. No lyrics website scraping is used.
- Rejected non-finite interface-scale and numeric profile values so malformed
  imported configuration cannot propagate `NaN` or infinity into the QML UI.

## [1.1.1] - 2026-08-25

- Added an accessible remove button to every media playlist row, with a visible
  × icon, localized tooltip and direct removal through the existing undoable
  playlist command.
- Added cached content thumbnails to the playlist and folder library: images
  render directly, videos use an asynchronously decoded frame, and audio/video
  artwork is used when embedded in the file.

## [1.1.0] - 2026-08-24

- Added downloading of the update package from inside the application. The
  checker already selected the platform asset and read the SHA-256 that GitHub
  publishes, but discarded both; the release is now carried whole, the package
  is streamed to the downloads folder and only handed over after its digest and
  size match. A package that does not match is deleted rather than offered.
- Added an opt-in automatic update check that runs at startup and once a day,
  and only reports. Nothing is downloaded or installed without an explicit
  click, so a service is never interrupted by an update. The preference is off
  by default, keeping the application offline unless the operator asks
  otherwise.

## [1.0.2] - 2026-08-24

- Fixed a startup crash on macOS machines where CoreMIDI is unavailable. RtMidi
  6.0.0 declares both `getCoreMidiClientSingleton` overloads `throw()` yet calls
  an error handler that throws, so a failing `MIDIClientCreate` terminated the
  process with SIGABRT before any caller could react — the existing handling in
  `RtMidiTransport` never got the chance to run. The pinned dependency is now
  patched to drop that specification, and an unavailable MIDI backend degrades
  to a message instead of killing the application.
- Removed the development artifacts that the bundled dependencies were shipping
  inside every package. libgit2 and RtMidi declare unconditional install rules,
  so their headers, static libraries and CMake package files were landing next
  to the application: the macOS disk image opened onto `include`, `lib` and
  `share` folders alongside the app. The dependencies are now declared with
  `EXCLUDE_FROM_ALL`, which drops those rules without affecting the build.
- Moved the third-party notices into the macOS bundle, so the disk image now
  contains only the application and the Applications shortcut. The conventional
  `share/doc` path is kept on Windows and Linux.

## [1.0.1] - 2026-08-24

Corrective release. The 1.0.0 macOS disk image could not run at all.

- Fixed the macOS bundle signature. The linker signs the bundle ad hoc and Qt
  deployment then copies frameworks and plugins into it, so the signature no
  longer covered the bundle's resources. Gatekeeper reported the app as damaged
  and, on Apple Silicon, the kernel killed it with `SIGKILL (Code Signature
  Invalid)` before the first frame. Installation now re-signs the bundle ad hoc
  and verifies it, failing the package instead of publishing an app that cannot
  start. This is not Developer ID signing or notarization: downloaded copies
  still have to be authorized explicitly.
- Materialized the broken `qmldir` symlinks that Homebrew's Qt leaves inside the
  bundle, which the new signature verification would otherwise turn into a hard
  packaging failure on developer machines. No effect on the official Qt used by
  the release runners.
- Added a release gate that mounts the produced disk image and rejects it unless
  the bundle signature verifies, no symlink inside it is broken and the QtCore,
  QtQml, QtQuick and QtMultimedia QML modules are present. Verified against the
  broken 1.0.0 image, which it refuses.
- Reduced release packaging time by using Ninja and the GitHub Actions-backed
  sccache configuration already used by the main CI build on every platform.
- Published stable semantic-version tags as stable GitHub releases instead of
  restricting stable release handling to `v1.0.0`, and verified checksums for
  every published release.

## [1.0.0] - 2026-08-24

First stable release. HolyScreen presents text, Bible passages, images, audio
and video to up to five outputs with independent roles, drives them from an
authenticated local remote and a phone PWA, reacts to offline automations, and
talks to HTTP, WebSocket, OBS, MIDI and OSC systems — fully offline, on macOS
ARM64, Windows x64 and Linux x64.

Field validation — two-hour endurance, physical hot-plug, mixed DPI, real OBS
capture, phone PWA over Wi-Fi loss, packages installed on the three systems and
controlled operation in a real service — was deliberately deferred past this
release. The procedure and evidence form for every deferred gate is in
[`docs/POST_1.0_VALIDATION.md`](docs/POST_1.0_VALIDATION.md).

- Fixed a destruction-order defect surfaced by the first sanitizer run of the
  release flow: the integration engine cancels pending calls through its
  adapters and repository while being destroyed, so both must outlive it. The
  engine tests declared it first and read destroyed objects; the lifetime
  contract is now documented on `registerAdapter` and on the member ordering
  that enforces it.
- Scoped the release Trivy scan to the repository instead of the build
  directory, where FetchContent materializes auxiliary tooling that HolyScreen
  never compiles or ships. The dependencies that reach the binary stay pinned by
  SHA-256 checksum and inventoried in the release SBOM.
- Scoped a UndefinedBehaviorSanitizer ignore entry to the misaligned loads in
  libgit2's bundled sha1dc, so third-party design choices no longer fail the
  release while every other undefined behaviour, including in dependencies,
  still does.
- Documented the field validation deferred past 1.0, with a procedure and an
  evidence form for each gate, plus the open macOS Metal texture warning
  observed under aggressive output reconfiguration during playback.
- Added `tools/make-synthetic-media.sh` and `tools/make-synthetic-media.ps1`,
  which generate unprotected 1080p60, audio-dropout, alternate-codec, tone,
  image and unreadable-file fixtures for media validation without touching the
  operator library.
- Added an isolated endurance mode to the executable, with `--endurance`,
  `--endurance-minutes`, `--endurance-report` and `--endurance-media`, a JSON
  report covering environment, CPU, resident memory, event-loop lag, failures
  and verdict, and automatic blockers for critical logs, rejected commands,
  output loss, playback stalls, automation loops, event-loop lag and memory
  growth.
- Reduced packaged runtime surface by excluding QML debugger plugins and every
  SQL driver except SQLite from non-macOS distributions.
- Added release-only CodeQL analysis, ASan/UBSan test execution, SPDX SBOM
  generation and Trivy vulnerability, secret and configuration scanning.
- Added RC resilience coverage for media removed before playback, unavailable
  codecs, corrupt databases, full-disk rollback, backup failure and upgrades
  from every supported 0.11-0.14 schema, plus labelled performance budgets.
- Aligned the generated QML module output directory with its URI, removing the
  Qt tooling warning without changing the public `ChurchPresenter` import.
- Hardened the release workflow so supported tags must resolve to `main` with a
  successful CI run, all six package formats are required, action revisions are
  pinned, and only `v1.0.0` is published as stable and verified after download.

## [0.14.0] - 2026-08-24

- Unified the distributed executable name as `holyscreen` on Windows and Linux
  while retaining the native `HolyScreen.app` bundle name on macOS.
- Added persisted 100%, 150% and 200% operator interface scaling, including
  secret-free profile import/export support and enlarged explicit UI fonts.
- Standardized the desktop on the customizable Fusion control style with an
  accessible dark palette, and made startup smoke tests reject unsupported
  native customization and QML binding loops.
- Documented the complete keyboard workflow in both operator manuals and added
  a persistence/conflict contract for editable shortcuts.
- Added visible keyboard focus to custom playback and media search controls,
  plus a source contract that rejects icon-only buttons without accessible
  names.
- Moved presentation, undo/redo, blackout, Bible, backup, update and window
  activation shortcuts into the reusable `OperatorShortcuts` component.
- Unified audio, video and image pickers with drag-and-drop classification in
  a `MediaImportFlow` connected directly to `MediaContext`.
- Connected `MaintenanceArea` to Settings and exposed backup restoration,
  diagnostic export, update checks and benchmark actions through dedicated
  `MaintenanceDialogs`.
- Extracted live messages, alerts, lower thirds and timers into
  `LiveCommunicationDialog`, and removed inaccessible duplicate dialogs from
  `MainWindow`.
- Consolidated translation selection, licensed Bible imports, source updates
  and reference search in a `BibleSettingsFlow` backed only by `BibleContext`.
- Extracted folder management, media catalog filtering and playlist insertion
  from `MainWindow` into a Media-context-backed `MediaLibraryDialog`.
- Extracted the operator preview, transport controls and per-screen media
  routing into `PlaybackPanel`, connected directly to Media and Output contexts.
- Extracted the reorderable media playlist and save dialog into
  `PlaylistPanel`, and promoted the transport button styling to the reusable
  `PlayerButton` component.
- Extracted the searchable lyrics, audio, video and image library from the
  Dashboard into a dedicated `LibraryPanel` connected only to `MediaContext`.
- Completed `MediaContext` coverage for lyrics and direct file imports, and
  migrated the remaining operator QML consumers from the temporary root media
  aliases.
- Extracted the Dashboard Bible browser into a dedicated `BiblePanel` component
  with encapsulated selection and search state, without changing the operator
  workflow.
- Completed the `BibleContext` facade for translation selection, search,
  imports and slide rendering, and migrated operator and output QML away from
  the temporary root-controller Bible aliases.
- Migrated QML screen routing, identification and blackout consumers to
  `OutputContext`, with a contract guard against temporary root aliases.
- Migrated every operator QML media consumer to `MediaContext` and added a
  contract guard that prevents new uses of the temporary root-controller media
  aliases.
- Added persistent audio-output selection with hot-plug fallback to the system
  default, profile import/export support and a truthful onboarding audio gate.
- Extracted the operator header and favorites into a dedicated component, and
  connected the previously inert Agenda action to the service-playlist editor
  with destructive-history confirmation.
- Removed the hidden legacy operator workspace that was still instantiated
  behind the active modular dashboard, together with its stale shortcuts and
  duplicate bindings.
- Localized operator-facing C++ status, validation, automation, integration,
  media, Bible, backup and remote-control messages, and formatted authorized
  executable timestamps using the selected locale.
- Extended the translation contract to every operator and external-output QML
  surface, including Audience, Stage, Broadcast, previews, overlays, clocks and
  presentation layers.
- Localized the main operator window in pt-BR/en-US, including dialogs, media
  library, live controls, legacy panels, dynamic player states and accessible
  names for icon-only actions; expanded the translation contract to titles and
  tooltips.
- Localized every Settings tab in pt-BR/en-US, including profiles, shortcuts,
  displays, media, background, clock, remote control, and development options;
  also removed the Settings shortcut delegate's QML lint warnings.
- Localized Dashboard library, player, display selection, playlist, Bible, and
  media context actions in pt-BR/en-US, with accessible transport names.
- Localized the complete Automations editor and authorized-process dialogs in
  pt-BR/en-US, including weekday labels and accessible action names.
- Localized the complete Integrations editor in pt-BR/en-US, including dynamic
  field labels, secret-storage warnings, actions, history, and confirmations.
- Localized Stage output labels, output-window titles, and Broadcast profile
  controls in pt-BR/en-US with translation-contract coverage.
- Localized Bible navigation and the keyboard-driven quick reference search in
  pt-BR/en-US, including validation feedback and accessible field names.
- Localized the guided onboarding checklist, status messages, and actions in
  pt-BR/en-US and added the screen to the QML translation contract.
- Added complete pt-BR/en-US catalogs and a persistent language selector to
  the offline web remote, including dynamic state messages and a contract test
  for keys, placeholders and service-worker cache replacement.
- Added complete operator manuals, quick service checklists and troubleshooting
  guides in pt-BR and en-US, covering displays, codecs, audio, remote control,
  OBS, Bible data, backups and safe shutdown.
- Added a shared `sccache` compiler cache and the Ninja generator to the
  Windows, macOS and Linux CI jobs while preserving clean configure, complete
  CTest and QML lint runs.
- The update checker now reads published releases directly from the official
  `sharkwedy/holyscreen` GitHub Releases API, including pre-releases. It
  rejects drafts and untrusted URLs, applies timeout and response-size limits,
  compares SemVer versions and only accepts platform assets with valid GitHub
  SHA-256 metadata. It never downloads or installs an update automatically.
- Added bounded Output, Media, Bible, Event, Integration, Automation and
  Maintenance QML facades while preserving the compatible
  `ApplicationController` aliases. Event, history, maintenance and primary
  operator controls now consume the new contexts incrementally.
- Added versioned operator profiles with full validation before application,
  a recursive secret-field denylist and a 1 MiB limit. Remote credentials,
  tokens and protected media are never exported or imported.
- Added the re-openable guided setup for screens, audio, media library, Bible,
  remote control and Broadcast, plus persisted operator locale, demo-mode and
  editable shortcut preferences.
- Persisted the operator window and splitter layout and added a Restore layout
  action.
- Extracted Events/History and Maintenance/Diagnostics from the monolithic
  operator window into focused QML areas with accessible control names.
- Added Qt Linguist catalogs for pt-BR and en-US, locale loading before QML,
  restart guidance and a unit contract that rejects missing, unfinished or
  placeholder-incompatible translations in migrated components.

## [0.13.0] - 2026-08-24

- Added the offline automation domain: triggers, declarative conditions with
  `all`/`any` grouping, ordered actions, and runs, with no scripting language.
- Added AutomationEngine with correlation propagation, reentrancy blocking,
  chain depth, action, concurrency, debounce and time-budget limits, automatic
  disabling after consecutive failures, a global switch, and a dry-run that
  never reaches the network, MIDI, OSC, OBS or a process.
- Added the authorized executable allowlist: disabled by default, canonical
  paths that resolve symlinks, absolute paths only, list arguments, validated
  working directory, minimal environment, timeout and output caps, plus a
  process runner that never goes through a shell.
- Added migration 5 with `automations`, `automation_conditions`,
  `automation_actions`, `automation_runs` and `authorized_executables`, and the
  SQLite repository with ordered conditions and actions and run pruning.
- Documented the automation model in `docs/AUTOMATIONS.md`.
- Wired the automation engine into the application: domain events become
  triggers through `TriggerTranslator`, actions run through the CommandBus, the
  integration engine and the authorized process runner, and every run is
  recorded and pruned.
- Added the **Automações** operator area with the QUANDO → SE → ENTÃO editor,
  action reordering, inline validation, dry run, resume, confirmed deletion,
  run history, a global pause switch and the authorized executables list.
- Refused automations that reference commands outside the catalog, unknown
  integrations or unauthorized executables before saving them.
- Added a local-time scheduler with an injectable clock, one occurrence per
  local minute and trigger filters for `time` and `daysOfWeek`, including
  timezone-offset-aware daylight-saving transitions.
- Connected accepted remote commands and timer start/finish facts to the
  automation engine, including natural countdown expiration and correlation
  propagation; starting a song now emits both presentation and song triggers.
- Added versioned JSON automation import/export. Imports are fully validated,
  never overwrite existing IDs, contain no secrets and disable definitions
  that reference missing integrations or unauthorized executables.
- Added Qt Quick coverage for the automation editor and a cross-platform
  process helper covering execution, timeout, cancellation and output caps on
  Windows, macOS and Linux.

## [0.12.0] - 2026-08-23

- Added a shared `OutputRole` serialization covering `audience`, `stage`,
  `broadcast`, `confidence`, and `custom`, with a strict parser that no longer
  reduces every non-stage role to audience.
- Extracted output state, persistence, and view models from
  `ApplicationController` into `OutputStateModule`, keeping the controller as a
  compatible facade for QML.
- Split the output renderer per role: `OutputWindow.qml` is now only a host and
  visual router around `AudienceView`, `StageOutputView`, and `BroadcastView`.
- Moved the remote PWA to versioned resources in `src/remote/web/`, served
  byte for byte from the binary without touching the filesystem.
- Moved the QML files to the `presenter-ui` library and added a Qt Quick Test
  suite covering role routing and offscreen rendering of the output views.
- Removed every QML lint warning; the context property is now the single
  documented exception in `MainWindow.qml` and `OutputWindow.qml`.
- Fixed the identify overlay so it stays above video on every output.
- Added the Broadcast output: transparent or chroma background, 16:9 and 9:16
  composition presets, independent safe areas, per-overlay switches, and a
  preview in the operator, all persisted per output by migration 3
  (`output_broadcast_profiles`).
- Added the `output.broadcast-profile.set` command with partial updates,
  validation, and undo/redo.
- Warned in the settings when the platform cannot guarantee window
  transparency, instead of silently rendering a black background.
- Added the `presenter-integrations` library with the integration domain,
  ports, and an engine that selects the adapter by type, validates before
  persisting, applies timeouts and limited retries, cancels on shutdown, and
  publishes sanitized results.
- Added migration 4 with `integration_definitions` and
  `integration_call_history`, indexed by integration and date and pruned by a
  configurable retention.
- Added `ISecretStore` with the macOS Keychain, the Windows Credential Manager,
  and the Linux Secret Service, falling back to an in-memory store that
  declares itself non-persistent instead of writing plaintext.
- Documented the integration contracts in `docs/INTEGRATIONS.md`.
- Added the outbound HTTP adapter: `http`/`https` only, templated URL, headers
  and body, header secrets resolved from the vault, validated TLS, redirect,
  timeout and response-size limits, an allowlisted response metadata, and a
  `HEAD` connection test that never triggers the webhook.
- Added the WebSocket client adapter with `ws`/`wss`, templated text or JSON
  messages, limited backoff reconnection, observable state, and message and
  queue caps.
- Added the MIDI adapter over RtMidi 6.0.0 (pinned by checksum) with output
  port listing, Note On/Off, Control Change and Program Change, validated
  channel and values, and hot-plug handling without crashing.
- Added the OSC over UDP adapter with an OSC 1.0 encoder covered by known-byte
  tests, int32/float32/string/bool arguments, a datagram limit, and no listener
  opened by default.
- Added the OBS WebSocket v5 adapter with the challenge-response handshake,
  correlated request IDs, per-request timeouts, scene, recording, streaming and
  input operations, and a `GetVersion` connection test, covered by a fake
  conformance server.
- Added the **Integrações** operator area outside the settings dialog, with a
  searchable list, per-adapter editor, enable switch, duplication, confirmed
  deletion, connection test, non-modal status and sanitized history.
- Added the desktop-only `integration.test` and `integration.execute` commands;
  the remote catalog does not expose them.
- Added the integration summary and the secret store backend to the diagnostic
  export, without any configuration value.

## [0.11.0] - 2026-08-22

- Added canonical Bible folder/repository, public Git HTTPS, public ZIP, and
  legacy JSON imports with source/license/revision metadata, transactional
  idempotent updates, progress, cancellation, and license confirmation.
- Routed desktop and remote operations through shared CommandBus/EventBus
  modules, with a catalog allowlist and state revisions.
- Expanded undo/redo for blackout, overlays, output routing, themes, playlists,
  repeat mode, and presentation editing.
- Added transactional database migrations with backup/rollback coverage,
  autosave/recovery, and sanitized ZIP diagnostic exports.
- Replaced experimental remote routes with authenticated `/api/v1` HTTP and
  WebSocket contracts, an embedded responsive offline PWA, live state, QR
  access, and automatic reconnection.
- Added PBKDF2-HMAC-SHA256 credentials, hashed eight-hour sessions, revocation,
  same-origin checks, 64 KiB payload limits, brute-force blocking, and a rolling
  30-commands-per-second limit.
- Corrected the macOS bundle name, executable name, and application icon.
- Changed CI triggers to run on commits reaching `main`, or on an exact `CI`
  comment by an authorized collaborator in an open pull request.
- Expanded the local suite to 52 tests and added remote HTTP/WebSocket,
  authentication, QR, command bridge, diagnostics, and Bible import coverage.

## [0.10.3] - 2026-08-20

- Identified the repository used to publish release assets.

## [0.10.2] - 2026-08-20

- Aligned the Linux desktop icon name with the packaged application.

## [0.10.1] - 2026-08-20

- Removed unused Qt SQL drivers from Linux release packages.

## [0.10.0] - 2026-08-20

- Added the initial cross-platform preview and automated release packaging.

[Unreleased]: https://github.com/sharkwedy/holyscreen/compare/v1.2.0...HEAD
[1.2.0]: https://github.com/sharkwedy/holyscreen/releases/tag/v1.2.0
[1.1.1]: https://github.com/sharkwedy/holyscreen/releases/tag/v1.1.1
[1.1.0]: https://github.com/sharkwedy/holyscreen/releases/tag/v1.1.0
[1.0.2]: https://github.com/sharkwedy/holyscreen/releases/tag/v1.0.2
[1.0.1]: https://github.com/sharkwedy/holyscreen/releases/tag/v1.0.1
[1.0.0]: https://github.com/sharkwedy/holyscreen/releases/tag/v1.0.0
[0.14.0]: https://github.com/sharkwedy/holyscreen/releases/tag/v0.14.0
[0.13.0]: https://github.com/sharkwedy/holyscreen/releases/tag/v0.13.0
[0.12.0]: https://github.com/sharkwedy/holyscreen/releases/tag/v0.12.0
[0.11.0]: https://github.com/sharkwedy/holyscreen/releases/tag/v0.11.0
[0.10.3]: https://github.com/sharkwedy/holyscreen/releases/tag/v0.10.3
[0.10.2]: https://github.com/sharkwedy/holyscreen/releases/tag/v0.10.2
[0.10.1]: https://github.com/sharkwedy/holyscreen/releases/tag/v0.10.1
[0.10.0]: https://github.com/sharkwedy/holyscreen/releases/tag/v0.10.0
