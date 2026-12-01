# Alice
Alice is a simple single-header library collection providing OS abstraction and various utility

Great for projects such as emulators, demos, or learning.

## Headers:

#### alice.h
- Basic window managment
- Drawing surfaces
- Keyboard and mouse input
- Text input and IME
- A software renderer with basic graphics API such as rect, circle, or line drawing
- Timing functions
- Clipboard
- File dialogs
- BMP saving and loading
- Portable, provides an easily extendable backending system to port it to new platforms

#### alice_audio.h
- Provides a software PCM audio buffer
- Includes a basic waveform synthesizer

#### alice_chroma.h
- Colour utility

#### alice_text.h
- Bitmap text renderer
- ASCII, UTF-8, and Shift-JIS
- Formatting and converters between formats
- Includes build-in 'Misaki Gothic' font (this can be disabled)

## Limitations
- Limited macOS support, it currently wraps SDL2 (which defeats the purpose of this library, but provides portability if need be)
- No hardware rendering support

## License
This library is under MIT License, you are free to do whatever you want with this including using it for commercial projects!