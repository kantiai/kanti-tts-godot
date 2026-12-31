# Kanti Tiny for Godot

A small English voice that speaks offline in your game, 254 KB.

**[Hear it](https://kantiai.com/?utm_source=godot&utm_medium=listing)**: type a sentence and listen in your browser.

Add one node, call `speak`, and your NPC talks. The voice runs on the player's own computer, so there is no server, no API key and no per-line cost. A `loudness` signal moves the mouth while the line plays.

![A character speaking a line, with the code that makes it talk](preview.png)

## Quick start

1. Copy `addons/kanti` into your project, or install **Kanti Tiny** from the AssetLib tab. Let Godot import it.
2. Give your character a `Mouth` child.
3. Add this script to the character:

```gdscript
func _ready():
	var voice = KantiSay.new()
	add_child(voice)
	voice.loudness.connect(func(v): $Mouth.scale.y = 1.0 + v * 4)
	voice.speak("The ferry leaves at six.")
```

Open `example/Npc.tscn` for a character that already talks.

## What you get

- Text to speech (TTS) for NPC dialogue, narration, menus and accessibility.
- 24 kHz sound through a normal `AudioStreamPlayer`, so your buses and effects work.
- Speech is made on a worker thread.
- Desktop builds for Windows x64, Linux x64 and macOS (Intel and Apple silicon). Godot 4.4 or later.
- English only.

## More control

- `await voice.say(text, seed)` returns signed 16-bit mono samples at 24000 Hz.
- `await voice.stream_samples(text, callback, seed)` sends blocks on the main thread as they are made.
- `voice.failed` fires with `ERR_INVALID_PARAMETER` when the text is blank.

Keep the node in the tree until the line ends.

## Building on a server

The first `godot --headless --import` can crash with any GDExtension that adds a class ([Godot issue 111645](https://github.com/godotengine/godot/issues/111645)). Run the import a second time and it finishes.

## A voice of your own

Want your own character's voice in this size? See [kantiai.com/for-products](https://kantiai.com/for-products/).

## Source and licence

The native library is built from the C99 source in [kanti-sdk](https://github.com/kantiai/kanti-sdk/tree/main/games/godot). Code and voice are [Apache-2.0](LICENSE). Keep [NOTICE](NOTICE) and [CMUDICT-LICENSE](CMUDICT-LICENSE) with the add-on.
