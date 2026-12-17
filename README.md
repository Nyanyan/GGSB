# GGSB v0.6

[English](#english) | [日本語](#日本語)

## English

GGSB is an Othello GUI for GGS (Generic Game Server), built with Siv3D 0.6.16. It supports regular and synchro matches on 8×8 boards, with controls for playing, watching and reviewing game records in one interface.

![Watching a synchro match](docs/arena.png)

The screenshots show an offline demo. A simple bot generates the board positions and evaluations.

### Getting started

Run the built executable, `App/GGSB.exe`. The connection screen opens. Select a saved account, or enter the host, port, username and password, then click **Connect**. The default server is `skatgame.net:5000`. The app stays on the connection screen while connecting or after authentication fails, and opens the lobby once login succeeds.

![Connection screen at startup](docs/startup.png)

After connecting, the lobby lists current matches. Click **Watch** to open a board, or **Challenge** to configure a regular or synchro match, a random starting position and the clocks. Leave the opponent blank to send an open request. You can accept or decline incoming challenges from **Requests** in the lobby.

Match and request lists update when GGS sends notifications. **Refresh** fetches the lists again.

Unregistered accounts can watch matches. The app does not show an error just because the account is unregistered. Controls for sending or accepting challenges and changing playing settings appear when you log in with a registered account.

Display settings and the last server address are saved in `App/settings.ini`. You can select an ID and password from the accounts saved on the connection screen.

Light is the default theme. An existing theme preference takes priority. Select **Dark** or **Light** under **Theme** in Settings or on the connection screen. The change takes effect immediately and is remembered the next time you start the app.

Enable **Enlarge small text** in Settings to enlarge compact labels and supporting information by 30%. Player names, ratings and status labels in the player list are included. Body text, input fields and headings keep their current size. The setting takes effect immediately and is saved for the next launch.

The default display language is English. Switch languages using **English** or **日本語** on the connection screen, or the language field in Settings after login. Your choice is remembered on the next launch. The language pack sources are `assets/languages/en.json` and `assets/languages/ja.json`; setup copies them to `App/languages/`, and builds also deploy them beside the executable under `build/Debug/languages/` or `build/Release/languages/`. The app loads translations from the `languages/` folder beside its executable, including when started from Visual Studio. To change the wording, edit the values under `strings` while keeping the keys. Player names, chat messages and server responses are not translated.

Lists of players, matches, requests, saved accounts, tracking sessions, statistics, moves and chat messages have scrollbars. Use the mouse wheel over a list, drag its scrollbar, or click an empty part of the scrollbar track to move through it.

### Saving and selecting accounts

Enter the host, port, ID and password on the right side of the connection screen, then click **Save account**. You can give the account a label such as “Main” or “Spectator” to identify it. Saved accounts appear in the list on the left. Clicking one fills in its server address, ID and password; click **Connect** to log in with that account.

![Selecting a saved account on the connection screen](docs/accounts.png)

The accounts in the screenshot are samples for illustration.

Click **+ New** to add another account. To change a saved account's label or password, select it, edit the fields and click **Save changes**. **Delete** removes it from the saved list. You can save multiple servers and IDs, and scroll through the list.

GGSB selects the last saved account you used and fills in the form at startup. You stay offline until you click **Connect**. Pressing Enter or selecting a different account leaves you on the connection screen. To save an account and connect in one step, enable **Save ID and password when connecting** and click **Save and connect**.

Accounts are stored in `App/accounts.dat`, with the ID, password, label and server address encrypted together. Encryption uses Windows [DPAPI](https://learn.microsoft.com/en-us/windows/win32/api/dpapi/nf-dpapi-cryptprotectdata), so the file can normally be decrypted by the same Windows user on the same PC. When moving to another PC or Windows user, register the accounts again in that environment. Passwords are masked on screen and in the connection log during login.

If a file cannot be decrypted, the app leaves it untouched and shows an error. You can still connect by entering your credentials manually with saving disabled. The distribution ZIP excludes the saved account file.

### Playing and watching

- Click a legal square on your turn to send the move to GGS. The app waits for the server's response after sending it, preventing duplicate submissions.
- With placement sound enabled in Settings, a short sound plays when a disc is placed on a board shown in the match or multiple-match view. Passes and duplicate board updates do not play the sound.
- **Pass** appears below the board when a pass is required.
- Use the controls at the top to request an abort, resign or propose a score. Regular matches also support undo requests. The undo button is disabled for synchro matches because GGS does not support them.
- Synchro matches show two boards side by side, with disc counts, remaining time and whose turn it is on each board. While the two games have different move counts, the clock on the board that is ahead stops.
- After a match finishes, its overall winner appears at the top, in the lobby and in the multiple-match list. Matches without an official result, such as aborted matches, show **No result**.
- Switch between watched matches from the left sidebar. Finished matches show **Finished** and the overall winner's name there; draws and matches without a result are labeled separately. Use the **×** beside a watched match to stop watching it there. If the connection drops, the app reconnects automatically and resumes the matches you are still watching.
- **Multiple matches** displays up to four matches per page. Ongoing matches appear first, newest start notification first, followed by finished matches, newest finish first. Matches already in progress when first discovered have no start timestamp in the GGS response; these follow known starts in reverse discovery order. Finished matches show the local date and time when completion was received, and stay until you choose **Stop watching**, even if GGS reuses their match IDs. Each synchro match shows two boards and a combined evaluation graph. Add watched matches from the lobby; use the pages to view five or more matches. Click anywhere in a match's area to open its main view. **Stop watching** in each area removes that match without opening it. You cannot stop watching your own ongoing match.
- **Players** shows ratings for standard starts (`8`) and random starts (`8r`) side by side. Both ratings also appear near the IDs in the match view; values that have not arrived show “—”. Each player's ratings update as soon as match notifications, board updates, final rating updates or player-list replies arrive. The latest received value replaces the previous value for that player and rating type, including rounded values. Refreshing a list retains known ratings for players absent from the reply, so their match views continue to show the latest received values. You can also check whether a player is accepting challenges and send a challenge.
- **Profile** and **Statistics** open the selected player's details. Switch tabs to view their GGS profile or their results from `/os`. The statistics tab shows totals and a breakdown by match type. A draw counts as half a win. **Refresh** reloads the active tab. **Back to players** or Esc restores the filtered list at its previous scroll position.
- **Profile** combines `finger username` and `t /os finger username`. It shows the match limit, rated setting, adjourned games and the player's automatic challenge rules. For ordinary challenges, the server checks **Auto-decline** before **Auto-accept**. Tournament games are exempt. Hover over a condition in the original GGS expression to see its meaning. **Show explanations** switches to a readable list.

### GGS account settings

After signing in with a registered account, open **GGS account settings** from **Settings** or your own profile. The editor reads the current GGS and `/os` settings for your login.

- Enter GGS formulas under **Challenges**. For example, `!saved & (size!=8 | anti)` declines new challenges on other board sizes and new anti-Othello games. Click a condition in the preview to edit it. Clear a field to disable that rule.
- Set the match limit, rated mode and clock trust. A limit of zero closes challenges. Reducing the limit to the number of ongoing matches or below cancels pending requests.
- Edit notifications, player lists, the public profile and terminal bells. Removing `*` from `/os notify` limits live lobby updates. GGSB remembers this choice locally per account and server.
- **Apply changes** sends edits across all tabs and checks the results on the server. If the server rejects a formula, correct it in the editor. **Reload** discards pending edits.

![GGS account settings](docs/server-settings.png)

![Watching multiple matches](docs/multi.png)

### Player history and statistics by opponent

Select a player through **Records** in **Players**, then click **Start tracking**. You can also enter and select a name on the **Player records** screen. Multiple players can be tracked at the same time.

Once tracking starts, the app automatically watches that player's matches. Finish notifications save the opponent, match type and result. If the complete history from the starting position is available, a GGF game record is also saved to `App/records/auto/`. Use **Open** under **Match history** to replay a saved game.

![Statistics by opponent](docs/records.png)

Statistics by opponent use these calculations:

| Item | Calculation |
| --- | --- |
| Matches and results | A regular game counts as one match; both games of a synchro match count together as one match. A positive official match result is a win, zero is a draw, and a negative result is a loss. |
| Win rate | `(wins + 0.5 × draws) ÷ matches` |
| Mean disc margin | Average the official disc margin from the tracked player's perspective, weighted by the number of games. A synchro match contributes twice its mean margin per game; divide the accumulated margin by the total number of games. The displayed value is per game. |

The mean disc margin uses GGS's official result, including empty squares awarded to the winner and results from resignations or timeouts. Existing records are loaded as they are, and the mean disc margin is recalculated. `SYNC` beside the match count shows how many were synchro matches. Matches without a result, such as aborted matches, are excluded from the statistics.

Click **Start tracking** again to start a new session. Previous sessions remain on the left and can be selected for viewing. The session list and the statistics and history tables can be scrolled. **Stop tracking** stops adding results to that session. **Export records** writes the selected player's history and the selected session's statistics by opponent to CSV files.

Server history fetched when tracking starts provides a baseline, so matches from before the start are excluded from the new statistics. Finish notifications received while connected are added immediately. After reconnecting, newer match IDs still present in the server history are used to fill in missing results. The same ID is never counted twice. GGS limits the number of history entries it retains, so some matches during a long disconnection may be unavailable. Results may also be missing if the connection drops before the initial history fetch finishes.

**Fetch history** also saves the list of past results retained by the server. That list does not necessarily include game records; automatic GGF saving covers games GGSB was able to watch while connected.

Tracking sessions and results are saved automatically in `App/records/players.ggsb` and restored after restarting. The previous saved contents remain in a `.bak` file. Statistics are kept separately for each server host and port, and demo samples are kept separate from real records.

### Selecting and copying text

Drag across text and press **Ctrl+C**. Right-click a label, button or formula to copy the entire item, including text hidden by an ellipsis. With no selection, hover over a formula condition and press **Ctrl+C** to copy its explanation. Passwords are excluded. GGSB hides ratings for players marked as guests by GGS.

### Evaluation graphs and game records

The graph's horizontal axis is the number of empty squares in the position. It decreases from left to right, with a fixed range based on the starting position: 60→0 for the usual four starting discs, or 50→0 for 14 starting discs. A pass does not change the number of empty squares.

The vertical axis is the disc margin from the left player's perspective. It starts at −4 to +4 and expands when needed. When showing individual boards of a synchro match, both graphs use the same range based on the largest value across the two boards. Up favors the left player; down favors the right player. Arrows and player names indicate the directions. Each player's evaluation appears below their ID above the board.

The mint line shows evaluations sent by the left player. The blue line shows evaluations sent by the right player with their signs reversed. Regular matches use one game's values. Synchro matches align the two games by the number of placements, excluding passes, and add their values together.

Joining a game in progress also loads the move and evaluation history supplied by GGS, so the graph includes values from before you started watching. A timed move such as `H7//4.44` means evaluation zero and 4.44 seconds elapsed; it is displayed as zero immediately, even when that player has not sent any nonzero value. Moves containing only a coordinate remain unknown until the player supplies a known evaluation, at which point their earlier omitted values are restored as zero.

Near each board's IDs, numeric evaluations from Black and White are shown from each color's own perspective. These values also appear in the multiple-match view. For a synchro match, switch the graph between **Both**, **Board 1** and **Board 2**. When rewinding, the numbers below the IDs use the evaluation history up to the displayed move, including values from before you started watching and restored zeros. Values from later moves are excluded.

Lines appear once the required evaluations for each player are available. Positions requiring a pass or having only one legal move carry forward the previous value; finished games use the final disc margin. **Branch** marks the first point where the two histories differ at the same number of placements.

Click or drag the graph to review both games at the same number of placements, excluding passes. Moving the bar right to the latest position automatically returns to the live view. Moving it to the graph's right edge also returns to live. Clicking a move in the move list jumps to that position. The app does not send moves while you are reviewing history. **Live** returns to the current position, and the playback button steps through the history in order.

**Save game** saves a GGF game record and an evaluation CSV in `App/records/`. A synchro match produces two files, `_0.ggf` and `_1.ggf`. Put both in the same folder and open either one to load both boards and the combined graph. Open GGF files through **Open game record** in Settings or by dragging and dropping them onto the app.

During a game or after it ends, rewinding shows both players’ remaining time at the start of the selected position. The clocks stay still while you review. For moves played before you joined, GGSB estimates the times from the clock settings and the move durations reported by GGS.

GGF files contain the starting position, moves, player names, received evaluations and result. GGSB does not export clock history, so its GGF files use `TI[00:00]` and show `--:--` on replay.

**Copy moves** copies the selected board's full transcript as consecutive coordinates such as `d3c3`, omitting forced passes. For random or other nonstandard starts, the first line gives the starting board from a1 to h8 (`X` black, `O` white, `-` empty), a space and the side to move. The second line contains the moves. **Copy GGF** includes passes and available evaluations. In synchro matches, first select the board in the moves panel.

### Chat and console

Click **Chat** in **Players** to open a private conversation with that player. Enter a message and press Enter or click **Send**. The recipient's ID appears under **Chat** in the left sidebar; click an ID to switch conversations. Incoming private messages also add the sender automatically and show an unread count. Drafts and scroll positions are preserved when switching recipients. Scroll the sidebar list when there are many conversations.

Use **×** in the sidebar or **Close** in the conversation to close a private or service chat. Its history and draft remain available during the current connection when you reopen it from Players. A new private message reopens the sender's tab; routine service updates do not reopen a closed service tab. The `.chat` and `.tourney` channels stay in the sidebar, and **Close** returns from their conversation view to the lobby.

The public `.chat` channel is always in the left sidebar, and the app joins it automatically on login. Click it to open the public chat history and input field. Private conversations and public chat have separate histories and recipients. Long messages wrap to the available width, and the output supports text selection, copying and scrolling.

`.tourney` is also always in the left sidebar and is joined automatically on login and reconnection.

Enable **Play a sound for incoming chat** in Settings to hear chat notifications. This setting starts off. **Volume** adjusts both placement sounds and chat notifications from 0 to 100%; 0 mutes both. **Test notification sound** previews the selected volume.

Use **Sound** in each conversation to enable or mute that conversation's notifications. Match chat has its own **Sound** checkbox above its messages. Individual settings are saved in `App/settings.ini` separately for each server host and port, and survive closing a chat or restarting the app. The global chat sound setting must also be on. Service conversations such as `/os` start muted; routine board and list updates, sent messages and echoes of your own messages do not trigger notifications.

Service names beginning with a slash, such as `/os`, can also be chat recipients. For example, sending `help` from the `/os` tab shows the response in that tab. Boards and match lists continue to update while a service tab is open.

![Private chat](docs/private-chat.png)

In a match's chat field, choosing `/os` as the recipient sends the message to that match's players and spectators. Choosing `whisper` sends it only to spectators; choosing a username sends it to that player. Match chat is displayed separately for each match ID.

The console shows server responses and outgoing commands. For example, use `t /os history username` to fetch a player's history, `t /os stored` to list stored games, and `t /os continue .ID` to resume a stored game. Connection logs are saved in `App/logs/`.

In console and chat input fields, ↑ recalls an older sent input and ↓ moves to a newer one. Moving past the newest entry restores your draft and cursor position. Each field retains up to 100 sent inputs during the current connection, with separate histories for each chat recipient and each match/recipient pair. Consecutive identical inputs appear once; failed sends are excluded. The keys remain available for candidate selection during Japanese input.

The console output and input field use monospaced fonts. Drag the vertical and horizontal scrollbars to navigate. After clicking the output area, PageUp / PageDown moves one page at a time, and Home / End moves to the beginning or end. New responses do not change the scroll position while you are reading earlier output. **Latest** returns to the end.

Drag across the output to select text over multiple lines. Ctrl+C or **Copy** copies the selection, and Ctrl+A selects all output.

### Keyboard shortcuts

| Key | Action |
| --- | --- |
| ← / → | Go back / forward one move |
| Home / End | Starting position / latest position |
| Space | Start or stop game-record playback |
| F1 | Show licenses for Siv3D and bundled libraries |
| F11 | Toggle fullscreen |
| F12 | Save a screenshot in `App/Screenshot/` |
| Tab / Shift+Tab | Move between input fields |
| ↑ / ↓ in console or chat input | Recall older / newer sent input |
| Ctrl+A / C / V | Select all / copy / paste in an input field |
| Esc | Close a dialog |

### Building from source

You need Windows, Visual Studio with C++ development tools, MSVC v143 and the [Siv3D 0.6.16 SDK](https://siv3d.github.io/ja-jp/download/windows/). Set the `SIV3D_0_6_16` environment variable to the SDK folder.

```powershell
./tools/setup.ps1
./tools/build.ps1
```

`setup.ps1` deploys the resources under `App/` from an installed Siv3D project template. If it cannot find the template automatically, pass `-TemplateZip "Path to the template ZIP"`. `App/engine/` and `App/dll/` are excluded from Git tracking.

To build in Visual Studio, open `GGSB.sln` and select Release / x64. When using VS 2026 with v143, `build.ps1` also sets the compiler's DLL search path.

After building, diagnostic source paths embedded in the executable are reduced to filenames, and library build-environment paths are removed. Run `python tests/binary_privacy_tests.py` to verify that this preserves executable code, resources and file size.

Create the distribution ZIP at `build/GGSB-windows-x64.zip` with the following command. The ZIP excludes settings, passwords, connection logs and saved game records.

```powershell
./tools/package.ps1
```

To create an installer, install [Inno Setup 7](https://jrsoftware.org/isdl.php), then run:

```powershell
./tools/installer.ps1
```

This builds Release / x64, refreshes the distribution ZIP, and creates `build/GGSB-<version>-windows-x64-setup.exe` from the ZIP's contents. The default version is the date of the latest source commit, such as `2026.10.10`; override it with `-Version 1.0.0`. Use `-CompilerPath "Path to ISCC.exe"` if the compiler is not found, or `-SkipBuild` to package an already built Release executable.

The installer supports English and Japanese, installs for the current Windows user without requiring administrator rights, and defaults to `%LOCALAPPDATA%\Programs\GGSB`. It adds a Start menu shortcut and offers a desktop shortcut. Settings, accounts, logs and records are saved beside the installed executable, preserved during updates, and left in place after uninstalling. The ZIP remains available for portable use.

Run `python tests/installer_smoke.py build/GGSB-<version>-windows-x64-setup.exe` to verify installation, an offline app launch, updates and uninstalling in an isolated directory under `build/`. The test leaves your shortcuts untouched and refuses to run if GGSB is already installed for the current Windows user.

### Tests and screen previews

Run these commands in an environment with MinGW's `g++`:

```powershell
./tools/test.ps1
./tools/test.ps1 -Network
./tools/test.ps1 -ExistingLog "Path to a GGS_Stream connection log"
./tools/gui-smoke.ps1
./tools/gui-smoke.ps1 -CaptureThemes
./tools/gui-smoke.ps1 -CaptureThemes -TextSize large
```

Core tests cover the rules, passes, history reconstruction, synchro evaluations, shared graph ranges, winner detection, branching, GGF saving and loading, and command formats. They also verify move restrictions based on registration status, scrollbar limits and changes in list size, fractional wheel input, console selection and scrolling, scroll-position preservation during incoming responses, win rates, mean disc margins, tracking sessions, duplicate notifications, history recovery and record restoration. Account tests cover Windows DPAPI encryption and decryption, adding, updating and deleting accounts, reloading, protection of damaged files, and handling of write failures.

Network tests use a mock server at 127.0.0.1 to verify registered and unregistered login, registration detection, standard and random-start ratings, channel joins, fragmented input, disconnection, reconnection, authentication failure, password masking and shutdown. GUI tests run the actual Siv3D app to verify the startup connection screen, demos staying disabled, playing controls being restricted while disconnected, language switching and persistence, console selection and font loading, game-record export, loading two games, move restrictions during review, automatic record saving from finish notifications, statistics restoration, and saving, selecting, reloading and deleting accounts. Run `python tests/language_tests.py` to check both language packs for missing keys or translations.

GUI tests copy only the executable and runtime files into a dedicated folder under `build/`. They do not load your usual `App/settings.ini`, saved accounts or game records, and they check afterward that your connection settings have not changed.

The GUI smoke test also verifies closing and reopening chats, retaining drafts, stopping and restarting watching, and ignoring delayed updates to stopped watches. Audio checks measure placement and notification output, reduced volume, zero volume, per-conversation muting and the global chat setting. Restart checks verify that volume and conversation preferences are restored. Theme checks cover the light default, switching, persistence, invalid settings and text/button contrast. Add `-CaptureThemes` to save screen previews for both themes under `build/`. Use `--theme dark` / `light` to preview a theme without saving it.

With Python 3, run `python tests/gui_session_smoke.py` to check registered and unregistered login in the actual app. This test connects only to a local mock server and verifies the lobby after login, both ratings, the destinations of profile and game-statistics queries, private and public chat sending and receiving, visibility of playing controls, and the absence of playing-setting commands for unregistered accounts.

After a Release build, run `python tests/gui_language_smoke.py` to verify language files deployed beside the build output and connection labels switching from English to Japanese and back to English. Pass `--exe build/Debug/GGSB.exe` to check a Debug build. It runs in an isolated folder and saves connection-screen captures under `build/`.

Add `--lobby-events` to run a 64-second check of live match and request notifications, the absence of periodic lobby queries, and the 60-second keepalive.

Add `--input-history` to check console and chat history, draft restoration, recipient isolation, Japanese input protection and failed sends in the actual app.

Run `python tests/privacy_tests.py --history --git-objects --package build/GGSB-windows-x64.zip` to check published files, every branch's history, recovery refs, unreachable Git objects and the distribution ZIP for absolute paths or private network addresses. Detected values are not printed. Add `--forbid-file filename` to check that a file is absent from history and the ZIP as well.

Use the following startup options to preview a screen:

```powershell
cd App
./GGSB.exe --mute --screen lobby --capture Screenshot/ggsb-lobby.png --capture-at 2 --quit-after 3
```

`--screen` accepts `arena`, `lobby`, `requests`, `players`, `profile`, `stats`, `console`, `settings`, `multi`, `records`, `history`, `challenge`, `connect`, `chat`, `global-chat`, `tourney-chat` and `service-chat`. Other options include `--single`, `--empty`, `--review move-count` and `--load game-record-path`. `--language en` / `ja` selects the display language without saving the setting. Add `--demo` when a screen preview needs sample matches. Demos do not run at startup or during normal use.

`--console-preview` produces sample output for checking text selection and scrolling. `--graph-board 0` / `1` displays the graph for board 1 / board 2 of a synchro match.

`--demo-accounts` displays sample accounts for screen previews. Samples are saved under `records/gui_smoke/` and are kept separate from the real `accounts.dat`.

Enter your account to verify authentication and play on the live GGS server. Current validation uses the protocol described in the source, existing GGS_Stream logs and local mock servers. The GUI supports 8×8 boards; komi bidding, anti-Othello and other board sizes are outside its scope.

### Source layout

| File | Purpose |
| --- | --- |
| `Main.cpp` | Siv3D startup, screen loop and startup options |
| `src/application.hpp` | Connection, UI actions, saving and language selection |
| `src/screens.hpp` / `src/ui.hpp` | Drawing boards, graphs, the lobby, input fields and other controls |
| `src/notebook_screens.hpp` | Multiple-match and statistics-by-opponent screens |
| `src/console.hpp` / `src/console_screens.hpp` | Console text selection, scrolling and monospaced display |
| `src/input_history.hpp` | Sent input history and draft restoration |
| `src/chat_screens.hpp` | Private and public chat display and input |
| `src/sound_settings.hpp` | Audio volume and per-conversation notification preferences |
| `src/scroll.hpp` | List scroll positions, wheel input and dragging |
| `src/language.hpp` / `assets/languages/` | Japanese and English language packs |
| `src/tracking.hpp` / `src/tracking_application.hpp` | Tracking sessions, history, statistics, automatic watching and saving |
| `src/accounts.hpp` / `src/account_application.hpp` | Encrypted account storage and selection on the connection screen |
| `src/model.hpp` | Match state, evaluations, clocks, GGF and commands |
| `src/othello.hpp` | 8×8 Othello rules |
| `src/protocol.hpp` | GGS message framing and parsing |
| `src/network.hpp` | Networking thread, authentication, reconnection and logs |
| `src/demo.hpp` | Demo board generation and simple bots |
| `tests/` | Core and network tests that do not use Siv3D |

## 日本語

Siv3D 0.6.16で作った、GGS（Generic Game Server）用のオセロGUIです。8×8の通常戦とシンクロ戦に対応し、対局・観戦・棋譜の確認を一つの画面から操作できます。

![シンクロ戦の観戦画面](docs/arena.png)

画像はオフラインデモです。盤面と評価値を再現するための簡易ボットを使っています。

### 起動する

ビルド済みの `App/GGSB.exe` を起動してください。接続画面が開きます。保存済みアカウントを選ぶか、ホスト・ポート・ユーザー名・パスワードを入力して「接続する」を押してください。既定の接続先は `skatgame.net:5000` です。接続待ちや認証失敗時は接続画面に留まり、ログインが完了するとロビーに移ります。

![起動時の接続画面](docs/startup-ja.png)

接続するとロビーに対局一覧が表示されます。「観戦する」で盤を開くか、「対局を申し込む」で通常戦・シンクロ戦・ランダム開始局面と時計を設定してください。相手を空欄にすると公開募集になります。届いた申込は、ロビーの「対局募集」から受諾・辞退できます。

対局と募集の一覧は、GGSからの通知を受けて更新します。「更新」を押すと一覧を取得し直します。

未登録アカウントでも観戦できます。未登録であることを理由にエラーは表示しません。対局申込・受諾・対戦設定などの操作は、登録済みアカウントでログインしたときに表示します。

表示設定と前回の接続先は `App/settings.ini` に保存します。IDとパスワードは、接続画面で保存したアカウントから選べます。

初回起動時はライトテーマです。保存済みのテーマがあれば、その設定を優先します。設定画面または接続画面の「テーマ」で「ダーク」「ライト」を選ぶと、すぐに配色が切り替わります。選択は保存され、次回の起動にも引き継ぎます。

設定画面の「小さい文字を大きくする」をオンにすると、補助情報などの小さい文字だけを30%拡大します。プレイヤー一覧の名前・レーティング・状態表示も対象です。本文や入力欄、見出しのサイズはそのままです。設定はすぐに反映され、次回の起動にも引き継ぎます。

表示言語の既定は英語です。接続画面の「English」「日本語」、またはログイン後の設定画面の言語欄で切り替えられます。選択した言語は次回の起動にも引き継ぎます。言語パックのソースは `assets/languages/en.json` と `assets/languages/ja.json` です。セットアップ時は `App/languages/` へ、ビルド時はそこに加えて実行ファイルの横の `build/Debug/languages/` または `build/Release/languages/` へコピーします。アプリは実行ファイルの横の `languages/` から翻訳を読み込むため、Visual Studioから起動した場合も言語を切り替えられます。`strings` 内のキーを維持して値を編集すると、表示文言を変更できます。プレイヤー名・チャット本文・サーバーの応答は翻訳しません。

プレイヤー、対局・募集、保存アカウント、記録区間・成績、棋譜の手順、チャットなどの一覧にはスクロールバーがあります。一覧上のホイール、バーのドラッグ、バーの空いている部分のクリックで移動できます。

### アカウントを保存して選ぶ

接続画面の右側にホスト・ポート・ID・パスワードを入力し、「アカウントを保存」を押してください。保存名には「メイン」「観戦用」など、見分けやすい名前を付けられます。保存すると左側の一覧に表示され、クリックすると接続先とID・パスワードが入力されます。「接続する」でそのアカウントを使ってログインします。

![保存したアカウントを選ぶ接続画面](docs/accounts.png)

画像のアカウントは説明用のサンプルです。

別のアカウントを追加するときは「＋新規」を押します。保存済みアカウントの名前やパスワードを変えるときは、一覧から選んで入力を直し、「変更を保存」を押してください。「削除」でそのアカウントを保存一覧から取り除けます。複数のサーバー・IDを保存でき、一覧はスクロールできます。

起動時には前回使った保存済みアカウントを自動で選択し、接続先・ID・パスワードを入力した状態で待機します。別のアカウントを選んだり、Enterキーを押したりしても接続は始まりません。ログインするには「接続する」を押してください。「接続時にID・パスワードを保存」をオンにして「保存して接続する」を押すと、保存と接続を一度に行えます。

アカウントは `App/accounts.dat` に、ID・パスワード・保存名・接続先をまとめて暗号化して保存します。暗号化にはWindowsの[DPAPI](https://learn.microsoft.com/en-us/windows/win32/api/dpapi/nf-dpapi-cryptprotectdata)を使い、通常は同じPCの同じWindowsユーザーで復号できます。別のPCやWindowsユーザーへ移す場合は、その環境でアカウントを登録してください。パスワードは画面上で伏せ字にし、ログイン時の通信ログでも伏せ字にします。

復号できないファイルは上書きせず、画面にエラーを表示します。その場合も、保存をオフにして手入力で接続できます。配布用ZIPにはアカウントの保存ファイルを含めません。

### 対局と観戦

- 自分の手番で合法なマスをクリックすると、その着手をGGSに送ります。送信後はサーバーの応答を待ち、同じ着手の重複送信を防ぎます。
- 設定画面で「石を置く音」をオンにすると、対局画面や複数対局画面に表示中の盤に石が置かれたとき、短い音を鳴らします。パスや重複した盤面通知では鳴らしません。
- パスが必要な局面では盤の下に「パス」が表示されます。
- 画面上部から中断の申込・投了・スコアの提案を操作できます。通常戦では待ったの申込も使えます。シンクロ戦の待ったはGGS側が対応していないため、ボタンを無効にしています。
- シンクロ戦では2面を並べ、各盤の石数・持ち時間・手番を表示します。2局の手数がずれている間は、先行した盤の時計を止めます。
- 終局後は画面上部に対戦全体の勝者を表示し、ロビーと複数対局の一覧でも勝者を確認できます。中断など公式結果がない対局は「結果なし」と表示します。
- 観戦中の対局は左側から切り替えられます。終局した対局は、その一覧にも「終局」と対戦全体の勝者名を表示します。引き分けと結果のない対局は、それぞれ区別して表示します。各対局の横の「×」で、その場で観戦を終了できます。接続が切れると自動で再接続し、観戦を続けている対局を再開します。
- 「複数対局」では、1ページに4対戦まで同時表示できます。対局中のものを開始通知が新しい順に並べ、その後に終了済みのものを終了時刻が新しい順に並べます。初回取得時点で既に進行中の対局はGGSの応答に開始時刻がないため、開始通知を受信した対局の後に、初回取得が新しい順で並びます。終了済みの対局には、終了を受信した日時をPCの現地時刻で表示します。「観戦を終了」を押すまで残り、GGSで同じ対局IDが再利用されても保持します。シンクロ戦はそれぞれ2面と合算グラフを表示します。観戦する対局はロビーから追加でき、5対戦以上はページを切り替えて確認できます。対局エリア内をクリックすると、その対局画面を開きます。各エリアの「観戦を終了」では、対局画面を開かずに観戦を終了できます。自分の対局が進行中の場合、観戦は終了できません。
- 「プレイヤー」画面では通常開始の `8` とランダム開始の `8r` のレーティングを並べて表示します。対局画面のID付近にも2種類を表示し、未受信の値は「—」になります。対局通知・盤面更新・終局時のレート更新通知・プレイヤー一覧の応答を受信するたびに、そのプレイヤーの該当する種類のレートを更新します。丸め値を含め、最後に受信した値を表示します。一覧の再取得で応答に含まれなかった人のレートも保持するため、対局画面では引き続き取得済みの最新値を表示します。対局受付状態の確認や対局申込もできます。
- 「プロフィール」または「対局成績」を押すと、選んだプレイヤーの詳細画面が開きます。タブを切り替えると、GGSのプロフィールと `/os` の対局成績を確認できます。成績は全タイプの合計とタイプ別の内訳を表示し、勝率は引き分けを0.5勝として計算します。「更新」で表示中の情報を再取得できます。「一覧に戻る」または Esc で、検索条件とスクロール位置を保ったまま一覧に戻れます。
- 「プロフィール」では `finger ユーザー名` と `t /os finger ユーザー名` の結果をまとめて表示します。同時対局の上限、レーティング対局の設定、中断局数に加え、申込を自動で断る条件と受ける条件を確認できます。通常の申込では自動辞退（decline）を先に判定し、該当しなければ自動承諾（accept）を判定します。大会対局は対象外です。GGSの原式にマウスを合わせると、条件ごとの意味が表示されます。「説明を表示」で読みやすい一覧に切り替えられます。

### GGSアカウント設定

登録アカウントでログインし、「接続・設定」または自分のプロフィールから「GGSアカウント設定」を開きます。ログイン中の本人の設定をGGSと `/os` から取得します。

- 「対局条件」で自動辞退・自動承諾の式を入力できます。たとえば自動辞退を `!saved & (size!=8 | anti)` にすると、新規対局のうち8×8以外の盤面か逆オセロの申込を断ります。プレビューの条件をクリックすると、その位置から編集できます。空欄でその式を解除します。
- 同時対局数の上限、レーティング対局、時計の信頼設定を変更できます。上限を0にすると受付を停止します。対局中の数以下にすると保留中の申込も取り消されます。
- 通知、自動観戦、無視リスト、公開プロフィール、端末ベルなどを変更できます。`/os notify` から `*` を外すと、ロビーの自動更新の対象が限られます。この選択は接続先とアカウントごとにローカルに保存します。
- 「変更を適用」で全タブの変更分を送信し、サーバーから再取得して結果を確認します。式が拒否された場合はそのまま修正できます。「再読み込み」で編集中の内容を破棄します。

![GGSアカウント設定](docs/server-settings-ja.png)

![複数対局の観戦画面](docs/multi.png)

### プレイヤーの対局履歴と相手別の成績

「プレイヤー」の「記録・成績」から対象を選び、「この時点から記録」を押してください。「記録・相手別成績」画面で名前を入力して選ぶこともできます。複数のプレイヤーを同時に記録できます。

記録を開始すると、そのプレイヤーが参加する対局を自動で観戦します。終局通知から相手・種別・結果を保存し、開始局面からの履歴がそろっていれば `App/records/auto/` にGGF棋譜も保存します。「保存した対局履歴」の「開く」から棋譜を再生できます。

![相手別の成績画面](docs/records.png)

相手別の集計は次のように計算します。

| 項目 | 計算方法 |
| --- | --- |
| 対戦数・勝敗 | 通常戦は1局で1対戦、シンクロ戦は2局合わせて1対戦。公式の対戦結果が正なら勝ち、0なら引き分け、負なら負け |
| 勝率 | `(勝ち数 + 0.5 × 引き分け数) ÷ 対戦数` |
| 平均石差 | 自分の視点の公式石差を局数で重み付けして平均。シンクロ戦は2局の平均石差×2を加算し、総局数で割る。表示単位は1局あたり |

平均石差にはGGSの公式結果を使います。空きマスの勝者への加算や、投了・時間切れの結果も反映します。既存の記録はそのまま読み込み、平均石差を再計算します。対戦数の横の `SYNC` はシンクロ戦の内訳です。中断など、結果が付かない対戦は集計しません。

「この時点から記録」をもう一度押すと、新しい区間が始まります。前の区間は左側に残り、切り替えて閲覧できます。区間一覧と成績・履歴の表はスクロールできます。「記録を停止」でその区間への追加を止めます。「履歴・集計を保存」は対象プレイヤーの履歴と、選択した区間の相手別集計をCSVに書き出します。

記録開始時に取得したサーバー履歴を基準として、開始前の対局は新しい集計から除きます。接続中に受信した終局は直ちに追加します。再接続後は、基準より新しい対局IDがサーバー履歴に残っていれば結果を補います。同じIDは重複して数えません。GGSの履歴には保存件数の上限があるため、長く切断していた間の全対局を補えるとは限りません。最初の履歴取得を終える前に切断した場合も、その間の結果を補えないことがあります。

「サーバー履歴を取得」では、サーバーに残っている過去の結果一覧も保存します。この一覧に棋譜が含まれるとは限らず、GGSBが接続中に観戦できた棋譜を自動保存の対象としています。

記録区間と結果は `App/records/players.ggsb` に自動保存し、再起動後も引き継ぎます。前回の保存内容は `.bak` に残します。接続先のホスト・ポートごとに集計を分け、デモのサンプルは実際の記録に混ぜません。

### 文字の選択とコピー

文字をドラッグして **Ctrl+C** でコピーできます。ラベルやボタン、条件式を右クリックすると、省略された部分も含めて項目全体をコピーします。何も選択していない状態で条件にマウスを合わせ、**Ctrl+C** を押すと説明文をコピーできます。パスワードはコピーできません。GGSで未登録と判定されたプレイヤーのレートは非表示になります。

### 評価値グラフと棋譜

グラフの横軸は、その局面の空きマス数です。左から右へ減り、通常の4石からなら60→0、14石からなら50→0の範囲で固定します。パスでは空きマス数は変わりません。

縦軸は左側の選手の視点で見た石差です。初期範囲は−4～+4で、値が収まらなくなったら広がります。シンクロ戦で各盤を表示するときは、両盤の最大値から共通の範囲を決めます。上が左側の選手、下が右側の選手に有利で、矢印と選手名で方向を示します。各選手の評価値は盤面上のIDの下に表示します。

ミント色の線は左側の選手が送った評価値、青色の線は右側の選手が送った評価値を反転したものです。通常戦では1局、シンクロ戦ではパスを除いた着手数を揃えて2局の値を合算します。

対局の途中から観戦した場合も、GGSから届く着手・評価値の履歴を読み込み、観戦前の評価値をグラフに表示します。`H7//4.44` のように評価値欄が空で消費時間が付いた着手は、評価値0・消費時間4.44秒を意味します。その選手の0以外の評価値を受信したことがなくても、受信した時点で0として表示します。座標だけの着手は未受信として扱い、その選手から評価値を取得できた時点で、それ以前の省略値も0として復元します。

各盤のID付近には、黒番・白番がそれぞれ送った評価値を数値で表示します。この数値は各色の視点です。複数対局の画面でも各盤の数値を確認できます。シンクロ戦のグラフは「2局合算」「盤1」「盤2」で切り替えられます。巻き戻したときは、観戦前の履歴や復元した0評価も含め、表示中の手数までの履歴からID下の評価値を表示します。それより先の手の評価値は表示しません。

各選手の評価値がそろうまでは線を描きません。また、パスと合法手が1つしかない局面では直前の値を引き継ぎ、終局後は確定した石差を使います。2局の履歴が同じ着手数で初めて異なった地点には「分岐」を表示します。

グラフをクリック・ドラッグすると、2局をパスを除いた同じ着手数まで戻せます。バーを最新局面の位置まで右へ動かすと、自動でライブ表示に戻ります。グラフの右端まで動かした場合もライブ表示になります。棋譜欄の着手をクリックしても、その局面へ移動できます。履歴閲覧中は着手を送信しません。「最新へ」で現在の盤に戻り、再生ボタンで履歴を順番に確認できます。

「棋譜を保存」では、`App/records/` にGGF棋譜と評価値CSVを保存します。シンクロ戦の棋譜は `_0.ggf` と `_1.ggf` の2ファイルになります。その2ファイルを同じフォルダーに置き、どちらかを開くと2面と合算グラフで読み込めます。GGF棋譜は設定画面の「棋譜を開く」、またはドラッグ＆ドロップで開けます。

対局中も終局後も、巻き戻すとその局面が始まった時点での黒と白の残り時間を表示します。履歴を見ている間は表示中の時計は進みません。観戦開始前の局面では、GGSから受け取った時計設定と各手の消費時間から残り時間を推定します。

GGFには開始局面・着手・選手名・受信した評価値・結果を保存します。GGSBが保存するGGFには各手の時計履歴が含まれないため、時計設定は `TI[00:00]` となり、読み込み後の時計は `--:--` と表示されます。

「棋譜をコピー」で選択中の盤の着手列を `d3c3` のように連結してコピーします。パスは省略します。ランダム開始など初期配置が通常と異なる場合、1行目はa1からh8までの64マス（黒は `X`、白は `O`、空きは `-`）と半角スペース、手番の `X` または `O` です。2行目に着手列が続きます。「GGFをコピー」にはパスや取得済みの評価値も含まれます。シンクロ戦では棋譜欄の「盤1」「盤2」で対象を選びます。

### チャットとコンソール

「プレイヤー」画面の「チャット」を押すと、その人への個人チャットを開きます。メッセージを入力してEnterまたは「送信」で送れます。左側の「チャット」に相手のIDが追加され、クリックして会話を切り替えられます。個人チャットを受信した場合も相手を自動で追加し、未読件数を表示します。相手を切り替えても下書きと表示位置を保持します。相手が多いときは左側の一覧をスクロールしてください。

個人チャットやサービスのチャットは、左側の「×」か会話画面の「閉じる」で閉じられます。接続中は履歴と下書きを保持し、プレイヤー画面から開き直せます。新しい個人メッセージを受信すると相手のタブが再び開きますが、サービスの通常の更新通知では閉じたタブを開き直しません。`.chat` と `.tourney` は左側に残り、その会話画面で「閉じる」を押すとロビーへ戻ります。

全体チャットの `.chat` は左側に常設し、ログイン時に自動で参加します。クリックすると全体チャットの履歴と入力欄が開きます。個人チャットと全体チャットは、履歴も送信先も分けています。長いメッセージは画面幅で折り返し、出力の文字選択・コピー・スクロールも使えます。

`.tourney` も左側に常設し、ログイン時と再接続時に自動で参加します。

設定画面の「チャット受信時に音を鳴らす」をオンにすると、チャットの通知音が鳴ります。初期設定ではオフです。「音量」は着手音とチャット通知音の両方に反映し、0～100％で調整できます。0％では両方とも鳴りません。「通知音を試す」で、設定した音量を確認できます。

各会話画面の「通知音」で、その会話の通知音をオン・オフにできます。対局内のチャットも、メッセージの上にある「通知音」で個別に切り替えられます。個別設定は接続先のホスト・ポートごとに `App/settings.ini` に保存し、チャットを閉じたりアプリを再起動したりしても保持します。通知音を鳴らすには、設定画面のチャット通知音もオンにしてください。`/os` などのサービスの会話は、初期設定では個別にオフにしています。通常の盤面・一覧の更新、送信したメッセージ、自分の発言の反映では通知音を鳴らしません。

`/os` など、スラッシュで始まるサービス名もチャットの宛先にできます。たとえば `/os` のタブで `help` を送ると、その返答を同じタブに表示します。盤面や対局一覧の更新は、サービスのタブを開いている間も反映されます。

![個人チャットの画面](docs/private-chat.png)

対局画面のチャット欄では、宛先に `/os` を指定するとその対局の参加者と観戦者に送ります。`whisper` を指定すると観戦者だけに、ユーザー名を指定するとその人へ送ります。対局のチャットは対局IDごとに表示します。

コンソールにはサーバーの応答と送信コマンドが表示されます。たとえば `t /os history ユーザー名` で対局履歴、`t /os stored` で保存された対局、`t /os continue .ID` で保存対局の再開を操作できます。送受信ログは `App/logs/` に保存します。

コンソールとチャットの入力欄では、↑で以前に送信した入力、↓で新しい入力を呼び出せます。最新の入力より先に進むと、編集中の下書きとカーソル位置に戻ります。接続中は各入力欄に最大100件の履歴を保持し、チャットの宛先ごと、対局と宛先の組み合わせごとに分けます。連続した同じ入力は1件にまとめ、送信に失敗した入力は追加しません。日本語変換中の上下キーは、変換候補の選択に使えます。

コンソールの出力と入力欄は等幅フォントです。縦横のスクロールバーをドラッグして移動できます。出力欄をクリックしてから、PageUp / PageDownで1ページずつ、Home / Endで先頭・末尾へ移動できます。過去の出力を読んでいる間は、新しい応答を受信しても表示位置を維持します。「最新に戻る」で末尾の表示に戻ります。

出力をドラッグすると複数行の文字を選択できます。Ctrl+Cまたは「コピー」で選択部分をコピーし、Ctrl+Aで全出力を選択できます。

### キーボード操作

| キー | 操作 |
| --- | --- |
| ← / → | 1手戻る / 進む |
| Home / End | 開始局面 / 最新局面 |
| Space | 棋譜再生を開始・停止 |
| F1 | Siv3Dと同梱ライブラリーのライセンスを表示 |
| F11 | 全画面表示を切り替える |
| F12 | `App/Screenshot/` に画面を保存 |
| Tab / Shift+Tab | 入力欄を移動 |
| コンソール・チャット入力欄の↑ / ↓ | 以前 / 新しい送信済み入力を呼び出す |
| Ctrl+A / C / V | 入力欄の全選択・コピー・貼り付け |
| Esc | ダイアログを閉じる |

### ソースからビルドする

Windows、Visual StudioのC++開発環境、MSVC v143、[Siv3D 0.6.16 SDK](https://siv3d.github.io/ja-jp/download/windows/) が必要です。環境変数 `SIV3D_0_6_16` をSDKのフォルダーに設定してください。

```powershell
./tools/setup.ps1
./tools/build.ps1
```

`setup.ps1` はインストール済みのSiv3Dプロジェクトテンプレートから `App/` のリソースを配置します。自動で見つからない場合は `-TemplateZip "テンプレートZIPのパス"` を指定できます。`App/engine/` と `App/dll/` はGitの管理対象から外しています。

Visual Studioからは `GGSB.sln` を開き、Release / x64でビルドしてください。VS 2026とv143を併用する環境では、`build.ps1` がコンパイラーのDLL検索パスも設定します。

ビルド後、実行ファイルに埋め込まれた診断用ソースパスはファイル名だけを残し、ライブラリのビルド環境のパスも除去します。`python tests/binary_privacy_tests.py` で、コード・リソース・ファイルサイズを変えずに処理できることを確認できます。

配布用ZIPは次のコマンドで `build/GGSB-windows-x64.zip` に作れます。設定・パスワード・通信ログ・保存棋譜はZIPに含めません。

```powershell
./tools/package.ps1
```

インストーラも作る場合は、[Inno Setup 7](https://jrsoftware.org/isdl.php) を導入して次を実行してください。

```powershell
./tools/installer.ps1
```

Release / x64のビルドと配布用ZIPの更新を行い、そのZIPから `build/GGSB-<バージョン>-windows-x64-setup.exe` を作ります。バージョンは最新のソースコミットの日付（例：`2026.10.10`）です。`-Version 1.0.0` で指定もできます。コンパイラーが見つからない場合は `-CompilerPath "ISCC.exeのパス"`、ビルド済みのRelease版を使う場合は `-SkipBuild` を指定してください。

インストーラは英語と日本語に対応し、管理者権限なしで現在のWindowsユーザー用に導入します。標準の保存先は `%LOCALAPPDATA%\Programs\GGSB` です。スタートメニューにショートカットを追加し、デスクトップへの追加も選べます。設定・アカウント・ログ・棋譜は実行ファイルの隣に保存し、更新時に引き継ぎます。アンインストール後も保存データは残します。インストールせずに使いたい場合は配布用ZIPを利用できます。

`python tests/installer_smoke.py build/GGSB-<バージョン>-windows-x64-setup.exe` で、インストール・オフライン起動・更新・アンインストールを確認できます。テスト専用の保存先を `build/` 内に作り、ショートカットは変更しません。現在のWindowsユーザーにGGSBがインストール済みの場合は、テストを実行しません。

### テストと画面確認

MinGWの `g++` がある環境で実行できます。

```powershell
./tools/test.ps1
./tools/test.ps1 -Network
./tools/test.ps1 -ExistingLog "GGS_Streamの通信ログのパス"
./tools/gui-smoke.ps1
```

コアテストはルール・パス・履歴復元・シンクロ評価値・各盤の共通縦軸・勝者判定・分岐・GGFの保存と読込・コマンドの書式に加え、登録状態による着手制限、スクロールバーの先頭・末尾と件数変更、細かいホイール入力、コンソールの範囲選択・スクロール・受信中の表示位置維持、勝率・平均石差・集計区間・重複通知・履歴の補完・記録の復元を検証します。アカウント保存テストでは、Windows DPAPIでの暗号化・復号、追加・更新・削除、再読み込み、破損したファイルの保護、書き込み失敗時の処理を確認します。

通信テストは127.0.0.1の模擬サーバーを使い、登録済み・未登録のログイン、登録状態の判定、通常・ランダムのレーティングの受信、チャンネル参加、分割受信・切断・再接続・認証失敗・パスワードの伏せ字・終了処理を検証します。GUIテストは実際のSiv3Dアプリで、起動時の接続画面・デモの停止・未接続時の対戦操作の制限・言語の切り替えと保存・コンソールの範囲選択・フォントの読込、棋譜の書き出し・2局の読み込み・再生時の着手禁止・終局通知からの自動棋譜保存と集計の復元に加え、アカウントの保存・選択・再読み込み・削除を確認します。`python tests/language_tests.py` で両言語パックのキーと翻訳の不足を確認できます。

GUIテストは実行ファイルとランタイムだけを `build/` 内の専用フォルダーへコピーして実行します。普段使う `App/settings.ini`、保存済みアカウント、対局記録をテストに読み込まず、実行後にも接続設定が変わっていないことを確認します。

テーマのテストでは、ライトの初期設定、切り替えと保存、不正な設定値からの復帰、文字とボタンのコントラストを確認します。`./tools/gui-smoke.ps1 -CaptureThemes` で両テーマの画面画像を `build/` に保存できます。起動オプションの `--theme dark` / `light` は、設定を保存せずに配色を確認するときに使えます。

GUIの動作確認では、チャットを閉じて開き直す操作、下書きの保持、観戦の終了と再開も検証します。観戦終了後に遅れて届いた盤面通知で観戦が再開しないことも確認します。音の検証では、着手音と通知音の出力、音量を下げた場合と0％にした場合、会話ごとのミュートと全体のチャット通知設定を確認します。また、再起動後に音量と会話ごとの設定を復元できることも検証します。

Python 3が使える環境では、`python tests/gui_session_smoke.py` で登録済み・未登録のログインを実際のアプリで確認できます。このテストではローカルの模擬サーバーだけに接続し、ログイン後のロビー表示、2種類のレーティング、プロフィールと対局成績の問い合わせ先と詳細画面の表示内容、個人チャット・全体チャットの送受信、対戦操作の表示可否、未登録時に対戦設定コマンドを送らないことを検証します。

Releaseビルド後に `python tests/gui_language_smoke.py` を実行すると、ビルド先への翻訳ファイルの配置と、接続画面の英語→日本語→英語の切り替えを検証できます。Debug版は `--exe build/Debug/GGSB.exe` で指定します。専用フォルダーで実行し、画面画像を `build/` に保存します。

`--lobby-events` を付けると、64秒間のテストで対局・募集の通知による更新、定期的な一覧取得がないこと、60秒ごとの切断防止通信を確認できます。

`--input-history` を付けると、実際のアプリでコンソール・チャットの入力履歴、下書きの復元、宛先ごとの履歴、日本語変換中の操作、送信失敗時の処理を確認できます。

`python tests/privacy_tests.py --history --git-objects --package build/GGSB-windows-x64.zip` で、公開対象・全ブランチの履歴・復旧用参照・参照されていないGitオブジェクト・配布ZIPに絶対パスや内部ネットワークのアドレスが残っていないか確認できます。検出した値は出力しません。`--forbid-file ファイル名` を追加すると、そのファイルが履歴やZIPに残っていないかも確認できます。

画面確認用に、次の起動オプションを使えます。

```powershell
cd App
./GGSB.exe --mute --screen lobby --capture Screenshot/ggsb-lobby.png --capture-at 2 --quit-after 3
```

`--screen` は `arena`、`lobby`、`requests`、`players`、`profile`、`stats`、`console`、`settings`、`multi`、`records`、`history`、`challenge`、`connect`、`chat`、`global-chat`、`tourney-chat`、`service-chat` に対応します。そのほか、`--single`、`--empty`、`--review 手数`、`--load 棋譜パス` を指定できます。`--language en` / `ja` は設定を保存せずに表示言語を指定します。対局のサンプルが必要な画面確認では、先に `--demo` を付けてください。起動時や通常の画面操作ではデモを再生しません。

`--console-preview` は文字選択とスクロールの確認用出力を表示します。`--graph-board 0` / `1` はシンクロ戦の盤1 / 盤2のグラフを表示します。

`--demo-accounts` は画面確認用のサンプルアカウントを表示します。サンプルは `records/gui_smoke/` に保存し、実際の `accounts.dat` には混ぜません。

本番GGSでの認証・対局はアカウントを入力して確認してください。現在の検証はソースに記載された通信仕様、GGS_Streamの既存ログ、ローカルの模擬サーバーを使っています。盤サイズは8×8に対応し、コミ入札戦・アンチオセロ・その他の盤サイズはGUIの対象から外しています。

### ソース構成

| ファイル | 内容 |
| --- | --- |
| `Main.cpp` | Siv3Dの起動・画面ループ・起動オプション |
| `src/application.hpp` | 接続・画面操作・保存・言語選択 |
| `src/screens.hpp` / `src/ui.hpp` | 盤・グラフ・ロビー・入力欄などの描画 |
| `src/notebook_screens.hpp` | 複数対局と相手別成績の画面 |
| `src/console.hpp` / `src/console_screens.hpp` | コンソールの文字選択・スクロール・等幅表示 |
| `src/input_history.hpp` | 送信した入力の履歴・下書きの復元 |
| `src/chat_screens.hpp` | 個人チャット・全体チャットの表示と入力 |
| `src/sound_settings.hpp` | 音量と会話ごとの通知音設定 |
| `src/scroll.hpp` | 一覧のスクロール位置・ホイール・ドラッグ |
| `src/language.hpp` / `assets/languages/` | 日本語・英語の言語パック |
| `src/tracking.hpp` / `src/tracking_application.hpp` | 記録区間・履歴・統計・自動観戦・保存 |
| `src/accounts.hpp` / `src/account_application.hpp` | アカウントの暗号化保存と接続画面の選択操作 |
| `src/model.hpp` | 対局状態・評価値・時計・GGF・コマンド |
| `src/othello.hpp` | 8×8のオセロルール |
| `src/protocol.hpp` | GGSメッセージの区切りとパース |
| `src/network.hpp` | 通信スレッド・認証・再接続・ログ |
| `src/demo.hpp` | デモの盤面生成と簡易ボット |
| `tests/` | Siv3Dを使わないコア・通信テスト |
