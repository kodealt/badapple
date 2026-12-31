# BAD APPLE ON ESP32

## Introduction; problem
I have a very cheap esp32. It has only about 300kb of usable storage and 100kb of ram, so its an ambitious project. 
but, the 480p video of bad apple i downloaded was only ~8MB. 
Of course, if a 60fps video with sound can fit in 8MB, then what's to say that an oled screen cannot play bad apple at 128x64@24fps?
With no sound, of course.

As a disclaimer, in this project ZERO AI was used. How unfortunate that we have to say this.

<sub>[archaic](archaic) is the old files, before my code directory being wiped (curse you, rm). I wasn't aware I had a back up, hence
[avant-garde](avant-garde) exists. It is the newer revision.</sub>

## Hardware & Assumptions
As mentioned before, I have an esp32 with limited storage and RAM.
I am using a 128x64px oled screen, which has been seen to reach ~30fps unstable (+- 3 fps stutter).
Due to this, I am choosing to playback at 24fps, which is smooth enough for animations.
The source video is 420p@30fps, total of 6574 framess.
The esp32 has a clock speed of 240MHZ.
In each section, we will assume that with OpenCV has already turned the video to a grayscale 128x64 video (source fps).
At the initial state of this project, I will be using the Adafruit's GFX library to communicate with the OLED.
This may change in the future if I decide to create my own I2C abstraction, which may give me more performance.

## Naive approach
### Encoding (and decoding)
Using python, we can open the video file with OpenCV, which gives us the ability to open and modify elements of the video.
The simplest approach that I've seen people do is convert each frame into a raw bitmap.
While this does work, it doesnt exactly help with the fact that it bloats quickly in size.
If we give each pixel a character for on or off, thats 128*64 (8192) bytes per frame,
and a total of 8192 * 6574 = 53837824 bytes or 53.8 MB...
This is indeed a step back.
If we be a bit smarter, and allow each bit in a byte to be a pixel state, thats already a 8:1 compression, with us now at 6.72MB.
This works, and is also really easy to decode this format: we can just use the adafruit's `drawBitmap()` function.

an idea of what it should look like

```python
frame_orignal: list[list[int]] = [[...],...,[...]]
current_row: list[bytes] = None
encoded_frame: list[list[bytes]] = None

for row in frame_original:
    byte_remain = 7
    tmp_byte = 0b00000000
    for px in row:
        if px > 127:
            tmp_byte |= (1 << byte_remain)

        byte_remain -=  1

        if byte_remain < 0:
            current_row.append(tmp_byte)
            byte_remain = 7
```

## Indexing edges
### Encoding
I should say I am lucky that bad apple has blocks of black and white. This allows us to save some bytes.
Encoding can be done by going through each row and turning on a flag once we encounter an "on" pixel (luma >= 127), save it as the start
(which I will call alpha), and when we encounter either an "off" pixel (luma < 127) we save it as the end (whcih I will call beta).
This means that each silhouette is a group of [α, β).
We will also use a flag to denote end of row, which will be a byte > `0x7f` (128). For simplicity, `0xfa` for now. 
At worst case, we will have 129 bytes per row (alternating pixel states for the entire frame), which is 64 bytes per frame
more than our extremely naive approach.

We can improve this slightly by chosing to only include `0xfa` if α_current_row > β_last_row.
In our worst case, we should have the same amount of bytes in a frame as our extremely naive approach.
But on average, this will lower our bytes per frame.
With this, we are down to ~200 bytes per frame, or 1.1MB.

```python
frame_orignal: list[list[int]] = [[...],...,[...]]
current_row: list[bytes] = None
current_frame: list[list[bytes]] = None

beta = 0 # no need to keep track of α, it is assumed to be the current pixel.
for row in frame_original:
    i = 0
    started = false;
    for px in row:
        if px > 127:
            if not started:
                started = True
                current_row.append(i.to_bytes(1, "big"))
            else:
                started = False
                current_row.append(i.to_bytes(1, "big"))
                beta = i
                
            i += 1
```
### Decoding
Decoding finally takes computation power. We should still decode to a bitmap such that we can use `drawBitmap()`... or,
we can just decode on the fly.

The `drawPixel()` can help us do exactly this. As we know each row provides us the x coordinate of the edges (hence in pairs),
we just need keep track of a row variable.

```cpp

unsigned char frame[256]; // 256 byte buffer so we dont need to wrap i around.. for now
int row = 0;
for(int i = 0; i < sizeof(frame); ++i) {
    if (frame[i] == 0xfa) {
        ++row; 
        continue;
    }
    int alpha = frame[i++];
    int beta = frame[i];
    if (alpha >= beta) {
        ++row;
    }
    for(;alpha < beta;) {
        display.drawPixel(alpha++, row, 1);
    } 
}

```

## Special flags
### Encoding
As we have seen, the use of a special flag helps us with special cases (such as new row). Below, i have defined a few special bytes
with functions that will considerably increase encoding costs.

| Byte | Function |
|------|----------|
| `0xf0` | Invert last frame |
| `0xf1` | All pixels of frame off |
| `0xf2` | All pixels of frame on |
| `0xf3` | Repeat last frame by value of next byte |
| `0xf4` | Last frame (really useful if there are only a pair of frame) |
| `0xf5` | Invert last row | 
| `0xf6` | All pixels of row off |
| `0xf7` | All pixels of row on |
| `0xf8` | Repeast last row by value of next byte |
| `0xf9` | Last row (same nuance as `0xf4`) |
| `0xfa` | Enter next row (where α_current_row >= β_last_row) |
| `0xfb` | Current row = shift last row right by value of next byte |
| `0xfc` | Current row = shift last row left by value of next byte |

For `0xfb` and `0xfc` I could've made it an unsigned type and saved a check.. whatever
We have alot going on in here. I of course should've incrementally introduced these flags... but whatever
As you can see, there are a *few* flags, and I will explain my reaoning below:

First, we need atleast 5 varibles:

`β`, `current_row`, `current_original_row`, `last_row`, `current_frame`,  `last_frame`

We assume that `last_row` is the original (un-encoded). The following is the general encoding checks that will occur:

```
[ROWS]
< Current original row = Last? > ------> < flag check > ------------------------- > [copy_row = true if false, copies += 1] 
   ^        |                   (true)          |           
   |        |                                   | (invert = true)
   |        | (false)                           |
   |        v                                   --> [write 0xf5 & move to next row]
   |    < Current original row + shift [-64...64] = Last? >  -----> < flag check > ---------> [write 0xfb/fc + shift]
   |            |                                           (true)      |
   |            | (false after all)                                     | (invert = true)
   |            v                                                       V 
   |        < Invert current row >                                  [write 0xf5, write 0xfb/fc + shift]
   |                   |    |
   | {invert = true}   |    | (invert = true)
   |                   |    |
   |-------------------|    /
                           /
                       |---
                       |
                       v                (copy_row = true)
                < current row != Last > ------------------> [write 0xf8 + copies, move to next loop]
        
```

This looks more complex than intended... but it is simple, just a few checks.


### Decoding
Decoding is much simpler as we just follow instructions given above
