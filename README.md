# Dancing Donut

A 3D ASCII donut that dances to music! This program captures audio from your microphone and makes the donut react to the sound.

## Requirements

- C compiler (gcc/clang)
- PortAudio library
- Math library

## Install Dependencies

**macOS:**
```bash
brew install portaudio
```

**Ubuntu/Debian:**
```bash
sudo apt-get install libportaudio2 libportaudiocpp0 portaudio19-dev
```

## Compile & Run

```bash
gcc -o dancing_donut dancing_donut.c -lportaudio -lm
./dancing_donut
```

## Usage

1. Run the program
2. Play some music or make noise
3. Watch the donut dance!
4. Press Ctrl+C to exit

The donut will:
- Rotate faster with louder audio
- Pulse with bass frequencies
- Distort with high energy
- Display audio levels at the top
