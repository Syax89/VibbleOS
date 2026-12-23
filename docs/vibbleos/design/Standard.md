# VibbleOS · The PebbleOS canon
Graphic and interaction standard · visual baseline 2 · 23 December 2026 · reference `4611c7653`

**If a PebbleOS screen already works, keep it.** For a new function, start from the system screen that performs the same task. Carry over its colors, characters, text, controls and motion from entry to exit. Making things consistent means letting people recognize the same gesture across different apps. Each app's personality remains visible.

**How to read the standard.** Sections 1–4 set the visual reference. Section 5 distinguishes the expected behavior from the findings on the reference code. The seven decisions in section 5 take precedence over the general rules in their respective contexts. Observations about the code do not necessarily describe the state of later revisions.

![Comparison of the original references on Time 2 and 2 Duo](Confronti.png)

The two columns are reference images from the clone's tests, with sample data. They show how the same language changes between color and monochrome. For these four views the desired result matches the original. The test images may predate the current version. No live capture, build or hardware test.

## 1 · What to preserve and where to intervene

|Priority|Point of attention|Rule and intervention|
|---|---|---|
|High|Notifications. The neutral header removes the visual link between the preview and the message.|Keep the color assigned to the source, the time, the icon, the name and the animation that brings the icon and name back into the banner. On Flint keep the configured monochrome variant. Check long names with native scrolling.|
|High|Alarms. The generic star makes confirmation and deletion indistinguishable.|For deletion keep Result_shredded on the original green. For generic confirmations reuse the animated star only where intended. Let the gesture finish.|
|High|Generic warning icon. The Generic_warning 80 source has display="none" at the root and disappears in the SVG viewer.|Check the converter's output on the device before diagnosing an error. Preserve the original sequence. Also check the legibility of the symbol at critical battery.|
|Medium|Music. A cassette on its own loses the hand gesture and the instruction.|Keep the hand, cassette, background, uppercase text and red progress during playback. If the translation does not fit, adapt the lines to the language.|
|Medium|Launcher and Settings. An additional notch duplicates the native selection.|Keep the full row and its motion. For similar entries, avoid names that look identical after truncation. Show the name in the detail view.|
|Medium|Health and Weather. A dash can be mistaken for no activity.|Keep charts, symbols, bands and units. Distinguish missing data from zero with an explanation in the detail view, without altering the summary.|

![Sample of eight screens and six symbol families](Atlante.png)

## 2 · Screens and measurements

|Model / board / platform|Logical surface|Color|Status / actions px|Proposed margin / minimum row px|
|---|---|---|---|---|
|Time 2 · obelix · Emery|200 × 228 rectangular|64 opaque colors|20 / 34|10 / 50|
|Round 2 · getafix · Gabbro|260 × 260 circular|64 opaque colors|20 / 40|10 inside the chord / 50|
|2 Duo · asterix · Flint|144 × 168 rectangular|black and white|16 / 30|8 / 44|
|Time · snowy · Basalt|144 × 168 rectangular|64 opaque colors|16 / 30|8 / 44|

These are the firmware's four configurable platforms. The historical SDK-only profiles do not add models to this table. ARGB8 assigns two bits per channel, hence four levels per RGB component. The bar measurements are the standard constants: height for the status bar and width for the action bar. Use the native variants for large text. On Round, compute the usable width at both vertical ends of each row and take the smaller one. Center the selection, keep text away from the poles, and leave positioning to the native bar. Mirror the controls according to the configured handedness.

## 3 · Graphic rules

- **Color by context.** In neutral menus use system_theme_get_bg_color and system_theme_get_fg_color for white #FFFFFF and black #000000, inverted in dark mode. Respect the selection preference with system_theme_get_highlight_color, default VividCerulean #00AAFF. Keep the apps' own colors. Examples from the references are JaegerGreen #00AA55 for Alarms, Folly #FF0055 in the notification shown, ChromeYellow #FFAA00 in the Weather band. The pink is an example, not a mandatory hue. Keep the solid backgrounds of outcome screens and the native monochrome graphics.
- **Lists.** A single full-width active row, inversion on Flint, animated highlight of the existing component. For a persistent state use the symbols or labels of the original menu. Keep the cursor and the set value distinct.
- **Typography.** system_theme_get_font with the TextStyleFont roles. For Large on Emery and Gabbro, title Gothic 28 Bold, body 28, header and menu entry 24 Bold, note and relative time 18. For Medium on Flint and Basalt, title and body 24 Bold, header 18 Bold, entry 24 Bold, note 14 and time 18. Values from the complete package. Respect the theme's preferred sizes and fallbacks. LECO only for numeric values where already intended. Keep the model's expressive capitalization, the short and direct tone, the time format and local units.
- **Spacing.** The first choice is always the geometry of the original component. For views with no precedent: base 2 px, inner padding 4, between icon and text 8, between sections 12. On small screens use 4, 6, 8. The margin and row measurements in the table are guidance for new views. With large text increase the height or scroll, preserving illustration, action, value and unit.
- **Icons and illustrations.** Start from TINY 25 for rows, SMALL 50 for compact states, LARGE 80 for scenes. Action bars use the control's symbols. Follow the black outline, solid fills and silhouette of the equivalent drawing at native size. Keep hands, expressions, metaphors and objects that move beyond the frame, such as the shredder strips. Never replace an animated drawing with just its initial pose.

## 4 · System motion

**Same gesture, same animation.** Use the component that owns the motion, keeping direction, curve, bounce, pauses and interruptions. A curve describes how speed changes. Moook is the name in the code for the motion with anticipation and settling. Keep the specific version of each component. Avoid adding a second transition on top of the system's.

![Four sequences drawn from the resource commands](Movimento.png)

Each row samples six instants of the original files. The drawings are vector reconstructions from the PDC coordinates, with a constant scale per row and a demonstration background. The last time indicates the start of the last frame. These examples use 35 ms per frame. [Sequenze.tsv](Sequenze.tsv) lists the 13 PDCS files with timings, encoded repeat count and paths. A sequence can also serve as a collection of images, as for the weather symbols. The view's code decides the playback.

### Notifications

![First notification on Time 2 with title available](Notifiche.png)

For the first notification with a name on Time 2, the 500 ms wait accompanies the window's entrance. The icon opens over 500 ms with the Unfold transformation and the title rises in parallel over 297 ms with Moook soft. On arrival, vibration and light are activated if configured. The name stays readable for a further 250 ms, then icon, name and card move back up together in 429 ms with Moook soft. Total nominal time 1,679 ms from the start of the timer. The window transition must not be added a second time.

On the round display the initial wait is 200 ms and the transition back into the banner takes 363 ms. For subsequent notifications the wait is 100 ms. With no title available, the code branch skips the pause dedicated to the name. Keep the existing variants, the transition to the message and the scrolling of a long sender name. In the plate the first three poses are indicative drawings; the last is the integration reference. It is not a recording.

### Firmware timings

Nominal values in milliseconds with design interval T = 33 ms, from pebble/Kconfig.platform and build/.config Emery. Timings that depend on T are recalculated per platform. The internal durations of PDC files are independent of T. The rows describe specific code paths. Not all variants are activated for every app.

|Path|Duration|Curve and use|
|---|---|---|
|Rectangular / round window|7T = 231 / 6T = 198|Moook with 3 steps in and 4 out / EaseInOut, accelerates and decelerates.|
|Launcher to app|13T = 429|Custom Moook. Initial offsets 0, 1, 2, 4, 12, 24, 48 and final offsets 12, 6, 3, 2, 1, 0.|
|Scroll to Timeline / return|3T = 99 / 7T = 231|Moook in_only / full Moook.|
|Dot transition / compositor preview|233 / 3T = 99|Dot with linear progress and internal EaseInOut phase. Linear three-step preview, distinct from the notification opening.|
|Shutter / round rotation / porthole|66 + 132 / 198 / 198|EaseIn then EaseOut, linear rotation, porthole with two-segment interpolation.|
|Rectangular modal window|310 entry / 800 exit|Linear progress of the graphic sequence when available. Keep the asymmetry.|
|Round modal on opening|8T = 264|Linear in the push branch.|
|Animated dialog icon|300|Segmented scaling with distance-based delay, squash effect 10, base EaseInOut thickness. The internal sequence has its own timing.|
|MenuLayer selection in the two-phase branch|100 + 250|Two EaseOut. First a 7 px shrink, then a return from a 10 px extension.|
|Center selection|7T = 231|EaseInOut. On repeated moves keep the shortened branch with delay and second half only.|
|Touch menu / return from overscroll|140–720 / 200|EaseOut settling. Free ScrollLayer scrolling with cubic deceleration, distinct from changing entry.|
|Long entry in the action menu|600 wait, 600 per line, 600 pause, 150 per line on return|Linear outward and EaseInOut return. Keep the reading time.|

**Confirmations.** The standard result time is 1,000 ms. The dialog extends its on-screen time for a longer finite animation if the timeout is also finite. Result_shredded lasts 39 × 35 = 1,365 ms, Generic_confirmation 42 × 35 = 1,470 ms and Sent 36 × 35 = 1,260 ms. Keep the intended repeats for calls and alarms. Do not impose a single duration, a freeze frame or an early cut. For new cases look first for the semantically equivalent dialog.

**Motion sources**, paths relative to pebble/. Intervals and curves in subsys/graphics/animation/{interpolate,timing}.c. Windows and menus in subsys/graphics/ui/{window_stack_animation_rect,window_stack_animation_round,menu_layer,scroll_layer,action_menu_layer}.c. Transitions in apps/common/services/compositor/default/compositor_*_transitions.c and the related headers in include/pebble/services/compositor/default/. Notification in apps/common/popups/notifications/notification_window.c lines 77–81, 467–618 and 685, apps/normal/system/timeline/peek_layer.c and include/pebble/apps/system/timeline/peek_layer.h. Dialogs in apps/common/ui/dialogs/private.c lines 119–168, apps/common/ui/kino/reel_pdcs.c, apps/common/ui/kino/reel/scale_segmented.c, include/pebble/ui/dialogs/dialog.h and apps/normal/system/alarms/alarms.c lines 116–125.

### Timings and animations to keep in the apps

The level change in ActionMenu uses 200 ms per phase. The content and the dots enter together (`subsys/graphics/ui/action_menu_window.c:16,158–214`, paths from pebble/). Also keep the Health printed card, the flight of the icons and the Weather globe, the Workout countdown and confetti, the Music track change and the Timeline day separator. Alternative inputs trigger the same animation.

|Outcome|Intended on-screen time before any extensions|Source from pebble/apps/|
|---|---|---|
|Reminder added, snooze set, workout ended|1,000 ms|common/ui/preferred_durations.c, normal/system/reminders/reminder.c:115–122, alarms/alarm_detail.c:61–71, workout/workout.c:167|
|Quick toggle without a confirmation prompt|1,800 ms base|common/ui/action_toggle.c:54–56|
|History cleared, alarm snoozed or stopped while ringing|2,000 ms|normal/system/notifications.c:421–422, common/popups/alarm_popup.c:43–78|

Deleting an alarm from the list instead follows the shredder rule described above. Do not confuse the duration of the window with that of the drawing.

## 5 · Use and interaction

### Buttons, lists and going back

|Area|Expected behavior|
|---|---|
|T · Physical buttons|Up and Down move through the entries in the visible order. Select opens the selection or executes the indicated command. Back goes up one level, and at the root exits. Keep the shortcuts, long presses and double presses already provided. Every primary action must remain reachable with the buttons.|
|M · Lists|Use MenuLayer for lists, OptionMenu to apply a value and close, ActionMenu for levels of actions, ScrollLayer for reading. A tap on a row of a simple list opens that row. Swiping left does not activate it. Restore selection and position on return. Respect wrap-around scrolling and vibration where provided.|
|N · Navigation|A dialog closes onto the screen underneath. In views with touch back, swiping right repeats Back with the same transition. Keep the specialized gestures documented below. No automatic exit with changes still unsaved.|
|G · Gestures|Prefer the native controls. A finger moving up advances the content like Down, moving down like Up. The recognizer assigns the gesture only once. During transitions, prevent a second event from reaching the next view.|
|C · Confirmations|State the effect in the question. The check mark confirms, the X cancels or declines. Back cancels before the start. If an operation is by now irreversible, show progress and prevent double execution. Do not use the window body or a swipe to confirm.|
|S · States|Keep the original illustration, text, vibration and tone. For new messages state the status, the established cause and a practical step. Show “Retry” only if it exists. Distinguish absence of data, waiting and error. Keep the last reliable data with its time, if available.|
|A · Motion|Apply section 4 to touch and shortcuts too. A change to the active areas leaves drawing, color, animation and reading time intact.|

**Touch zones.** On touch models the action bar is divided into three horizontal bands of equal height, from the top Up, Select, Down. For a sensitive command only the band of the icon present is valid. The touch zone check does not filter swipes. Check both paths and keep the intended physical control. Positive reference in music.c:1746–1747 for touch on the icons only.

**Reference thresholds.** In the system recognizer the tap limit is 10 px, dragging starts at 10 px and a swipe requires at least 30 px. The 16 px excluded strip is an input rule distinct from the graphic height of the status bar. At the 10 px boundary let the native recognizer decide. References in tap.c:23, pan.c:18, swipe.h:22 and touch_nav.h:29. Also check the duration and direction of the gesture.

### Seven interaction decisions

|No.|Context|Decided behavior|
|---|---|---|
|1|Incoming call|Touch only on the visible icons to answer, decline or send an SMS. Body, empty areas and all swipes remain inert. Buttons unchanged. The ringing alarm remains buttons-only.|
|2|Download in progress|No new prompt. Taps and swipes in any direction do not cancel the download. Physical Up, Select and Back keep their original behavior.|
|3|Single alarm or quiet time period|Immediate deletion from the menu, with no additional prompt. Keep the shredder where intended. Clearing the history keeps its separate confirmation.|
|4|Workout detected|Up confirms. Down shows the three dots and opens the manual choice. Back closes. Only the bottom icon of this window changes.|
|5|Workout pages|Horizontal swiping in both directions. Going back is done with the Back button. The countdown gesture remains distinct.|
|6|Quick toggles|Immediate change with vibration and native outcome, with no additional prompt.|
|7|Health|Keep the native circular carousel and the directional quick launch exception.|

**Resource for point 4.** Use `RESOURCE_ID_ACTION_BAR_ICON_MORE` (three horizontal dots, 18 × 4 px) from `pebble/apps/normal/resources/base/images/action_bar_icon_more.png`. Center it at native size in the Down zone of the action bar. The touch zone keeps its extent. Leave the X in the dialogs where it cancels or declines. In workout/workout.c:103–108 Down already opens the manual choice. Preserve the check mark, the background, the illustration and the motion.

### Exceptions and specific paths

The short paths that follow start from pebble/apps/normal/system/. The popups are in pebble/apps/common/popups/. The behaviors described derive from reading the code.

- **Notifications.** The list and the groups use the menu. The message window handles scrolling directly (notifications/notification_window.c:1598–1601). Keep header, actions and full-text reading. The confirmation for clearing the history is a separate window.
- **Ringing alarm.** Buttons only, to avoid accidental touches. Up or Back snoozes, Down stops (alarm_popup.c:302–321,381–382). This exception does not concern the editor.
- **Music.** Select controls playback or the menu depending on configuration. Up and Down act on track or volume. With no track, the hand with the cassette and the uppercase instruction remain. Back exits. No dummy playback control (music.c:869–958).
- **Timeline.** Beyond the first or last event the normal view exits, the full view alternates between past and future (timeline/timeline.c:581–614). Keep the boundary transition.
- **Health.** The cards scroll in a loop in normal launch. With directional quick launch an exit at the limit is provided (health/card_view.c:301–310,354). The detail view keeps pages and page dots.
- **Weather.** Up and Down move through the views. From the sunset card, Back returns to the forecast. From the forecast or the clock view, Back exits the app. On the globe, dragging rotates the scene. The report, the globe and the saved locations already have a dedicated touch back.
- **Workout.** In the session and in the summary both horizontal gestures change page or selection. In the countdown a right swipe cancels. A global back must not accidentally interrupt a session.
- **Settings, watchfaces and quick launch.** Reversible options apply and return. After the reset is confirmed, blocking Back prevents interruption (settings/factory_reset.c:42–65). Keep the watchfaces' graphics.
- **Reminders and messages.** The entry opens transcription or reply. If there are no contacts, say where to add them (send_text.c:364). Keep the temporary outcome screen after saving.

### Findings to compare with the implementation

The line references are for the revision indicated at the top. The touch risks require a test on a device or emulator. The findings describe the starting point. The decisions above indicate the expected result, still to be compared with the firmware.

|ID|Finding and source|Criterion for review|
|---|---|---|
|B1|Shutdown, clearing history and canceling a download can receive Select from the body or from a left swipe. settings/system.c:1333–1368, notifications.c:406–445, app_fetch_ui.c:228–242, pebble/subsys/graphics/ui/recognizer/touch_nav.c:186–204,371–388,444–456.|Test the two routes separately. No sensitive command outside its zone. During download also check the Up and Back mapping before and after completion.|
|B2|Call and alarm disable the translation of touches into buttons. phone_ui.c:239–248,857–912 and alarm_popup.c:381–382.|Check the call window and the SMS reply separately. Preserve the alarm's intentional protection.|
|I1|Swipe-right back is missing in Weather in forecast_list.c:3209–3257, expanded_view.c:1638–1709 and clock_face.c:2041–2076. In Workout it is already taken (workout/active.c:1249–1253, summary.c:267–270).|For Weather take weather_report.c:172–180 as the model. In Workout safeguard navigation between pages.|
|I2|Weather and Workout also use local thresholds of 20 px. Countdown uses 30 px (workout/countdown.c:216–219).|Compare taps and drags at the 10, 20 and 30 px limits. Avoid double events and keep the dedicated gestures.|
|I3|Quick toggles apply the change immediately. The prior-prompt branch remains unused (common/ui/action_toggle.c:148–190 from pebble/apps/).|Keep outcome and vibration. Do not show a question after the state has already been applied.|
|I4|Immediate deletion of alarm and quiet time period (alarms/alarm_detail.c:122–126, settings/quiet_time.c:278–282). The history requires confirmation.|Distinguish single and bulk deletion. Preserve the animated outcome after the actual deletion.|
|I5|The X in Workout detected opens the activity choice (workout/dialog.c:223–227, workout/workout.c:93–108).|Replace the X with the three dots of decision 4. Keep the background and the motion.|
|I6|Native durations differ between the components of section 4.|Check long texts, the complete icon and legibility before closing.|
|I7|Five causes of app fetch error converge into “Failed”. Back is registered twice (app_fetch_ui.c:105–135,237–242).|Distinguish phone, network, waiting and other known errors. Use cause and remedy as in settings/bluetooth.c:282–287. Check for a single close.|
|R1–R4|Vocabulary, Health card carousel, view boundaries and Music with no track.|Make new translatable texts consistent. Preserve expressive capitalization and the special behaviors indicated above.|

## 6 · Order of alignment

1. **Foundation and common paths.** Theme, menus, bars, dialogs, Launcher, Settings and their submenus, Notifications and history. Include battery warnings, app crash and destructive confirmations right away because of the risk of misreading.
2. **Interruptions and controls.** Alarms and editor, calls, Bluetooth pairing, text sending, reminders, Timeline, Music. First the actions tied to the buttons and the distinction between status and command.
3. **Data.** Weather if enabled, Health and Workout. Handle missing data, units, thresholds, charts and updating together.
4. **Secondary paths.** Watchface selector, empty quick launch, quick toggles, app fetch, progress screens, service windows and low-power mode. Keep the watchfaces' design. Third-party content, demos, factory production and recovery firmware are excluded.

### Capture comparison and testing

Compare light and dark screens, monochrome, maximum text size and long Italian strings on the four profiles. Check the entire sequence of warnings, theme change with a view open, return from a choice and failed connection. Check buttons and circular edges on the device. For each comparison state revision, model, text size, theme, language and initial action. Place images side by side at the same scale and distinguish intentional changes, content differences and regressions. Timings and motion require a timed sequence or a recording. Controls require an interactive test. A static screenshot documents only the appearance.

Test separately a tap in the center, an area without an icon, a drag, a swipe in each direction and a physical button. Check that a single action produces only one outcome. Use test data for destructive operations. Include the profile without touch and the available motion preferences.

## 7 · Traceability

- [Inventory](Inventario.tsv) with 1,336 paths of the clone. It includes 609 resources from normal (406 SVG, 140 PNG, 14 PDC, 46 PBF, 3 TTF), 28 integration references and 699 unit test images selected by family. The catalog includes variants and synthetic cases. The plates are a sample. [Origin of the 16 references](Fonti-tavole.txt).
- Hardware in docs/boards, pebble/apps/normal/boards/*.conf, pebble/Kconfig.platform and pebble/platforms/Kconfig.*. Colors in pebble/include/pebble/graphics/draw/gcolor_definitions.h. Bars in pebble/include/pebble/applib/ui/{status_bar_layer,action_bar_layer}.h.
- Theme in pebble/apps/common/shell/system_theme{,_style}.c and pebble/apps/normal/system/settings/themes.c. Resources in pebble/apps/normal/resources/base/resource_map.json, images and pbf. Apps in pebble/apps/normal/system and pebble/apps/common/popups. Exceptions in alarm_popup.c lines 303–305 and music.c lines 869–921.
